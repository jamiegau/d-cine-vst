// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "../shared/WindowsCanvas.h"
#include "ScopeView.h"
#include <windows.h>
namespace cinema {
namespace {
// The floating panel has its own message loop. A message-only window on the
// Inspector thread samples the OFX timeline without calling Resolve from that loop.
std::mutex clockMutex;
std::map<HWND, std::weak_ptr<Feed>> clocks;
void CALLBACK tick(HWND hwnd, UINT, UINT_PTR, DWORD) {
    std::shared_ptr<Feed> feed;
    {
        std::lock_guard<std::mutex> lock(clockMutex);
        auto it = clocks.find(hwnd);
        if (it != clocks.end())
            feed = it->second.lock();
    }
    if (feed && feed->active)
        feed->pollClock();
}
void startClock(const std::shared_ptr<Feed> &feed) {
    if (!feed->readClock || feed->stopClock)
        return;
    auto hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                GetModuleHandleW(nullptr), nullptr);
    if (!hwnd || !SetTimer(hwnd, 1, 33, tick)) {
        if (hwnd)
            DestroyWindow(hwnd);
        feed->readClock = {};
        feed->pollClock();
        return;
    }
    {
        std::lock_guard<std::mutex> lock(clockMutex);
        clocks[hwnd] = feed;
    }
    feed->stopClock = [hwnd] {
        {
            std::lock_guard<std::mutex> lock(clockMutex);
            clocks.erase(hwnd);
        }
        KillTimer(hwnd, 1);
        if (!DestroyWindow(hwnd))
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
    };
}
LRESULT CALLBACK procedure(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    auto v = reinterpret_cast<ScopeView *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!v)
        return DefWindowProcW(window, msg, wp, lp);
    switch (msg) {
    case WM_TIMER:
        if (v->feed->dead) {
            DestroyWindow(window);
            return 0;
        }
        if (v->feed->raise.exchange(false)) {
            ShowWindow(window, SW_RESTORE);
            SetForegroundWindow(window);
        }
        if (v->refresh())
            InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        auto limits = reinterpret_cast<MINMAXINFO *>(lp);
        limits->ptMinTrackSize = {1210, 735};
        return 0;
    }
    case WM_LBUTTONDOWN:
        SetCapture(window);
        v->down(short(LOWORD(lp)), short(HIWORD(lp)));
        break;
    case WM_MOUSEMOVE:
        if (!(wp & MK_LBUTTON))
            return 0;
        v->move(short(LOWORD(lp)));
        break;
    case WM_KEYDOWN:
        if (wp != VK_LEFT && wp != VK_RIGHT)
            return DefWindowProcW(window, msg, wp, lp);
        v->step(wp == VK_LEFT ? -1 : 1);
        break;
    case WM_LBUTTONUP:
        ReleaseCapture();
        v->drag = false;
        break;
    case WM_CAPTURECHANGED:
        v->drag = false;
        break;
    case WM_PAINT: {
        RECT r;
        GetClientRect(window, &r);
        PAINTSTRUCT ps;
        HDC out = BeginPaint(window, &ps), mem = CreateCompatibleDC(out);
        auto bitmap = CreateCompatibleBitmap(out, r.right, r.bottom);
        auto old = SelectObject(mem, bitmap);
        dcine::WindowsCanvas g(mem);
        v->paint(g, r.right, r.bottom, [&](int x, int y, int w, int h, const uint32_t *pixels) {
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = columns;
            info.bmiHeader.biHeight = -rows;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            StretchDIBits(mem, x, y, w, h, 0, 0, columns, rows, pixels, &info, DIB_RGB_COLORS, SRCCOPY);
        });
        BitBlt(out, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bitmap);
        DeleteDC(mem);
        EndPaint(window, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window, msg, wp, lp);
    }
    InvalidateRect(window, nullptr, FALSE);
    return 0;
}
struct Start {
    std::shared_ptr<Feed> feed;
    HMODULE module;
    HWND owner;
};
void run(Start &start) {
    ScopeView view(start.feed);
    std::wstring name = L"DCineLightBudget" + std::to_wstring(GetCurrentThreadId());
    WNDCLASSW cls{};
    cls.hInstance = start.module;
    cls.lpszClassName = name.c_str();
    cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    cls.lpfnWndProc = procedure;
    cls.style = CS_HREDRAW | CS_VREDRAW;
    if (!RegisterClassW(&cls))
        return;
    MONITORINFO info{sizeof(MONITORINFO)};
    GetMonitorInfoW(MonitorFromWindow(start.owner, MONITOR_DEFAULTTOPRIMARY), &info);
    RECT r = info.rcWork;
    int w = std::min(1540L, r.right - r.left - 24), h = std::min(980L, r.bottom - r.top - 28);
    HWND hwnd = CreateWindowExW(0, name.c_str(), L"D-Cine Light Budget", WS_OVERLAPPEDWINDOW,
                                (r.right + r.left - w) / 2, (r.top + r.bottom - h) / 2, w, h,
                                start.owner, nullptr, start.module, nullptr);
    if (hwnd) {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&view));
        SetTimer(hwnd, 1, 33, nullptr);
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    UnregisterClassW(name.c_str(), start.module);
}
DWORD WINAPI launch(void *raw) {
    auto start = static_cast<Start *>(raw);
    HMODULE module = start->module;
    run(*start);
    start->feed->active = false;
    delete start;
    FreeLibraryAndExitThread(module, 0);
}
} // namespace
void openScope(std::shared_ptr<Feed> feed) {
    HMODULE module;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&launch),
                            &module)) {
        feed->active = false;
        return;
    }
    startClock(feed);
    auto start = new Start{feed, module, GetActiveWindow()};
    auto thread = CreateThread(nullptr, 0, launch, start, 0, nullptr);
    if (thread)
        CloseHandle(thread);
    else {
        delete start;
        FreeLibrary(module);
        feed->active = false;
    }
}
} // namespace cinema
