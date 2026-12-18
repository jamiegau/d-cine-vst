// SPDX-License-Identifier: MIT | D-Cine | https://github.com/jamiegau/d-cine-vst
#include "Telemetry.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <crt_externs.h>
#include <mach-o/dyld.h>
#include <sys/sysctl.h>
#else
extern char **environ;
#endif
#endif

namespace dcine::telemetry {
namespace {
using namespace std::chrono_literals;
using Args = std::vector<std::string>;
std::atomic<uint64_t> newer{0};
std::atomic<bool> stopping{false};
constexpr auto endpoint = "https://tools.d-cine.net/api/dcns/cine-plugins/load/";
constexpr auto query =
    "local r=bmd.scriptapp('Resolve'); if not r then return end; "
    "local p=r:GetProjectManager():GetCurrentProject(); local t=p and p:GetCurrentTimeline(); "
    "if not t then return end; local fps=tonumber(t:GetSetting('timelineFrameRate')); "
    "if fps and fps>0 then print('DCINE_SECONDS='..((t:GetEndFrame()-t:GetStartFrame())/fps)) end";
#ifdef _WIN32
using Path = std::wstring;
constexpr auto platform = "Windows";
Path executable() {
    wchar_t s[32768];
    auto n = GetModuleFileNameW(nullptr, s, 32768);
    return n && n < 32768 ? Path(s, n) : Path();
}
Path curl() {
    wchar_t dir[MAX_PATH];
    auto n = GetSystemDirectoryW(dir, MAX_PATH);
    return n && n < MAX_PATH ? Path(dir) + L"\\curl.exe" : Path();
}
Path interpreter(const Path &app) {
    auto i = app.find_last_of(L"\\");
    if (i == Path::npos || _wcsicmp(app.c_str() + i + 1, L"Resolve.exe"))
        return {};
    for (auto file : {L"fuscript.exe", L"Fusion\\fuscript.exe"}) {
        auto path = app.substr(0, i + 1) + file;
        if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES)
            return path;
    }
    return {};
}
std::string osVersion() {
    OSVERSIONINFOW v{};
    v.dwOSVersionInfoSize = sizeof(v);
    auto get = reinterpret_cast<LONG(WINAPI *)(OSVERSIONINFOW *)>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
    if (!get || get(&v))
        return "unknown";
    return std::to_string(v.dwMajorVersion) + "." + std::to_string(v.dwMinorVersion) + "." +
           std::to_string(v.dwBuildNumber);
}
// Launch only fixed local tools. Restrict handle inheritance to this pipe and NUL.
std::string run(const Path &exe, const Args &args, int ms) {
    if (exe.empty())
        return {};
    Path command = L"\"" + exe + L"\"";
    for (auto &arg : args) {
        command += L" \"";
        for (auto c : arg) {
            if (c == '"')
                command += L'\\';
            command += wchar_t(c);
        }
        command += L'"';
    }
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE rd, wr;
    if (!CreatePipe(&rd, &wr, &sa, 4096))
        return {};
    HANDLE null = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              &sa, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOEXW start{};
    start.StartupInfo.cb = sizeof(start);
    start.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    start.StartupInfo.hStdOutput = wr;
    start.StartupInfo.hStdError = start.StartupInfo.hStdInput = null;
    PROCESS_INFORMATION pi{};
    SIZE_T bytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &bytes);
    start.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)HeapAlloc(GetProcessHeap(), 0, bytes);
    HANDLE handles[] = {wr, null};
    if (start.lpAttributeList &&
        InitializeProcThreadAttributeList(start.lpAttributeList, 1, 0, &bytes)) {
        if (UpdateProcThreadAttribute(start.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                      handles, sizeof(handles), nullptr, nullptr))
            CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE,
                           CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr,
                           &start.StartupInfo, &pi);
        DeleteProcThreadAttributeList(start.lpAttributeList);
    }
    if (start.lpAttributeList)
        HeapFree(GetProcessHeap(), 0, start.lpAttributeList);
    CloseHandle(wr);
    if (null != INVALID_HANDLE_VALUE)
        CloseHandle(null);
    char buffer[2048];
    DWORD n = 0, available = 0, code = 1;
    if (pi.hProcess) {
        if (WaitForSingleObject(pi.hProcess, ms) != WAIT_OBJECT_0)
            TerminateProcess(pi.hProcess, 1);
        else if (GetExitCodeProcess(pi.hProcess, &code) && !code &&
                 PeekNamedPipe(rd, nullptr, 0, nullptr, &available, nullptr) && available &&
                 available < sizeof(buffer))
            ReadFile(rd, buffer, available, &n, nullptr);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    CloseHandle(rd);
    return std::string(buffer, n);
}
#else
using Path = std::string;
#ifdef __APPLE__
constexpr auto platform = "macOS";
#else
constexpr auto platform = "Linux";
#endif
Path curl() {
    return "/usr/bin/curl";
}
Path executable() {
    char buf[4096];
#ifdef __APPLE__
    uint32_t n = sizeof(buf);
    return _NSGetExecutablePath(buf, &n) ? "" : buf;
#else
    auto n = readlink("/proc/self/exe", buf, sizeof(buf));
    return n > 0 ? Path(buf, n) : "";
#endif
}
Path interpreter(const Path &app) {
    auto i = app.find_last_of('/');
    if (i == Path::npos || (app.substr(i) != "/Resolve" && app.substr(i) != "/resolve"))
        return {};
#ifdef __APPLE__
    return app.substr(0, i) + "/../Libraries/Fusion/fuscript";
#else
    return app.substr(0, i) + "/fuscript";
#endif
}
std::string osVersion() {
    char value[256]{};
#ifdef __APPLE__
    size_t n = sizeof(value);
    if (sysctlbyname("kern.osproductversion", value, &n, nullptr, 0))
        return "unknown";
#else
    utsname u{};
    if (uname(&u))
        return "unknown";
    std::snprintf(value, sizeof(value), "%s", u.release);
#endif
    unsigned major = 0, minor = 0;
    if (std::sscanf(value, "%u.%u", &major, &minor) != 2)
        return "unknown";
    return std::to_string(major) + "." + std::to_string(minor);
}
std::string run(const Path &exe, const Args &args, int ms) {
    if (exe.empty())
        return {};
    std::vector<char *> argv{const_cast<char *>(exe.c_str())};
    for (auto &s : args)
        argv.push_back(const_cast<char *>(s.c_str()));
    argv.push_back(nullptr);
    int p[2];
    if (pipe(p))
        return {};
    for (auto fd : p)
        fcntl(fd, F_SETFD, FD_CLOEXEC);
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions)) {
        close(p[0]);
        close(p[1]);
        return {};
    }
    auto bad = posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0) ||
               posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0) ||
               posix_spawn_file_actions_adddup2(&actions, p[1], STDOUT_FILENO);
#ifdef __APPLE__
    auto env = *_NSGetEnviron();
#else
    auto env = environ;
#endif
    pid_t child;
    posix_spawnattr_t attr;
    bool ok = !posix_spawnattr_init(&attr);
#ifdef __APPLE__
    if (ok)
        bad |= posix_spawnattr_setflags(&attr, POSIX_SPAWN_CLOEXEC_DEFAULT) != 0;
#endif
    bool started = ok && !bad && !posix_spawn(&child, exe.c_str(), &actions, &attr, argv.data(), env);
    if (ok)
        posix_spawnattr_destroy(&attr);
    posix_spawn_file_actions_destroy(&actions);
    close(p[1]);
    char buf[2048];
    ssize_t n = 0;
    if (started) {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        for (;;) {
            int status = 0;
            auto result = waitpid(child, &status, WNOHANG);
            if (result == child) {
                if (WIFEXITED(status) && !WEXITSTATUS(status)) {
                    fcntl(p[0], F_SETFL, O_NONBLOCK);
                    n = read(p[0], buf, sizeof(buf));
                }
                break;
            }
            if (result < 0 && errno != EINTR)
                break;
            if (stopping || std::chrono::steady_clock::now() >= deadline) {
                kill(child, SIGKILL);
                while (waitpid(child, nullptr, 0) < 0 && errno == EINTR) {
                }
                break;
            }
            std::this_thread::sleep_for(20ms);
        }
    }
    close(p[0]);
    return n > 0 && n < ssize_t(sizeof(buf)) ? std::string(buf, n) : "";
}
#endif
struct Load {
    const char *plugin;
    double seconds;
};

double duration(const std::string &reply) {
    auto i = reply.find("DCINE_SECONDS=");
    return i == std::string::npos ? 0 : std::strtod(reply.c_str() + i + 14, nullptr);
}
std::string payload(Load job, const std::string &os) {
    return std::string("{\"plugin\":\"") + job.plugin +
           "\",\"version\":\"" DCINE_VERSION "\",\"os\":\"" + platform + "\",\"os_version\":\"" + os +
           "\",\"duration_band\":\"" + band(job.seconds) + "\"}";
}
void accept(const std::string &answer) {
    auto n = version(answer);
    if (n)
        newer = n > version(DCINE_VERSION) ? n : 0;
}

bool offline() {
#ifdef _WIN32
    auto home = _wgetenv(L"USERPROFILE");
    return home &&
           GetFileAttributesW((Path(home) + L"\\.dcine-offline").c_str()) != INVALID_FILE_ATTRIBUTES;
#else
    auto home = std::getenv("HOME");
    return home && access((Path(home) + "/.dcine-offline").c_str(), F_OK) == 0;
#endif
}

void report(Load job) {
    if (offline())
        return;
    auto app = executable();
    auto name = app.substr(app.find_last_of(
#ifdef _WIN32
                               L"\\"
#else
                               "/"
#endif
                               ) +
                           1);
    std::string host(name.begin(), name.end());
    for (auto &c : host)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    if (host.size() > 4 && host.substr(host.size() - 4) == ".exe")
        host.resize(host.size() - 4);
    if (host == "hostprobe" || host == "ofxprobe" || host == "scopehost" || host == "timelineprobe" ||
        host.find("validator") != std::string::npos || host.find("scanner") != std::string::npos)
        return;
    if (!job.seconds) {
        auto tool = interpreter(app);
        if (!tool.empty())
            job.seconds = duration(run(tool, {"-l", "lua", "-x", query}, 1800));
    }
    if (stopping)
        return;
    // No shell, redirects, cookies, user curl configuration, downloads or retries.
    auto answer =
        run(curl(),
            {"-q", "--silent", "--fail", "--proto", "=https", "--connect-timeout", "2", "--max-time",
             "6", "--max-filesize", "32", "-A", "D-Cine", "-H", "Content-Type: application/json",
             "--data-binary", payload(job, osVersion()), endpoint},
            6500);
    accept(answer);
}

// One bounded queue per module. No references to plugin instances or host objects.
struct Queue {
    std::mutex lock;
    std::vector<Load> pending;
    bool running = false;
#ifndef _WIN32
    std::thread worker;
    ~Queue() {
        stopping = true;
        if (worker.joinable())
            worker.join();
    }
#endif
    void drain() {
        for (;;) {
            Load job;
            {
                std::lock_guard<std::mutex> guard(lock);
                if (stopping || pending.empty()) {
                    running = false;
                    return;
                }
                job = pending.front();
                pending.erase(pending.begin());
            }
            try {
                report(job);
            } catch (...) {
            }
        }
    }
    void push(Load job);
};
Queue &queue() {
    static Queue q;
    return q;
}
#ifdef _WIN32
DWORD WINAPI drainModule(void *module) {
    queue().drain();
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}
#endif
void Queue::push(Load job) {
    std::lock_guard<std::mutex> guard(lock);
    if (pending.size() >= 64)
        return;
    pending.push_back(job);
    if (running)
        return;
#ifdef _WIN32
    // A DLL must never join a worker while holding the Windows loader lock.
    HMODULE module;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                            reinterpret_cast<LPCWSTR>(&drainModule), &module))
        return;
    HANDLE thread = CreateThread(nullptr, 0, drainModule, module, 0, nullptr);
    if (!thread) {
        FreeLibrary(module);
        return;
    }
    CloseHandle(thread);
#else
    if (worker.joinable())
        worker.join();
    worker = std::thread([this] { drain(); });
#endif
    running = true;
}
} // namespace
void loaded(const char *plugin, double seconds) noexcept {
    try {
        if (!std::getenv("DCINE_OFFLINE"))
            queue().push({plugin, seconds});
    } catch (...) {
    }
}
uint64_t upgrade() noexcept {
    return newer.load();
}
} // namespace dcine::telemetry
