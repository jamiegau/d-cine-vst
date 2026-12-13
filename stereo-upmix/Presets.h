// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <string>
#include <vector>

namespace dcine {
// Editor thread only. Presets contain the profile and four mix controls.
// Audition, transport and bypass are deliberately outside the preset.
namespace fs = std::filesystem;
using Settings = std::array<double, 5>;
struct Preset {
    std::string name;
    Settings values;
    bool factory = false;
};
struct Presets {
    static fs::path folder() {
#if defined(_WIN32)
        auto *base = _wgetenv(L"APPDATA");
        if (base)
            return fs::path(base) / "D-Cine/Stereo Upmix/Presets";
#else
        auto *base = std::getenv("HOME");
        if (base)
            return fs::path(base) / "Library/Application Support/D-Cine/Stereo Upmix/Presets";
#endif
        return {};
    }
    fs::path dir;
    std::vector<Preset> items;
    explicit Presets(fs::path path = folder()) : dir(std::move(path)) { refresh(); }
    static std::string key(std::string name) {
        for (char &c : name)
            if (c >= 'A' && c <= 'Z')
                c += 'a' - 'A';
        return name;
    }
    static bool valid(const std::string &s) {
        return !s.empty() && s.size() <= 28 && s.front() != ' ' && s.back() != ' ' &&
               s.find_first_not_of(
                   "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_") ==
                   std::string::npos;
    }
    static fs::path file(const std::string &name) { return "mix-" + name + ".dcine"; }
    int find(const std::string &name) const {
        for (int i = 0; i < int(items.size()); ++i)
            if (key(items[i].name) == key(name))
                return i;
        return -1;
    }
    void refresh() {
        items.clear();
        for (auto name : {"Adverts", "Narrative", "Music", "Wide", "Full-band centre"})
            items.push_back({name, {items.size() / 4., 2. / 3, 2. / 3, 0, .75}, true});
        if (dir.empty())
            return;
        std::error_code ec;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            const auto &path = it->path();
            if (path.extension() != ".dcine" || !fs::is_regular_file(it->symlink_status(ec)))
                continue;
            auto stem = path.stem().u8string();
            if (stem.find("mix-") != 0)
                continue;
            auto name = stem.substr(4);
            if (!valid(name) || find(name) >= 0)
                continue;
            std::ifstream input(path);
            input.imbue(std::locale::classic());
            int version = 0;
            if (!(input >> version) || version != 1)
                continue;
            Settings v{};
            for (auto &x : v)
                input >> x;
            if (input && std::all_of(v.begin(), v.end(),
                                     [](double x) { return std::isfinite(x) && x >= 0 && x <= 1; }))
                items.push_back({name, v});
        }
        std::sort(items.begin() + 5, items.end(),
                  [](const auto &a, const auto &b) { return key(a.name) < key(b.name); });
    }
    bool save(std::string name, const Settings &v, bool replace) {
        if (!valid(name) || dir.empty())
            return false;
        refresh();
        int i = find(name);
        if (i >= 0) {
            if (!replace || items[i].factory)
                return false;
            name = items[i].name;
        }
        std::error_code ec;
        fs::create_directories(dir, ec);
        if (ec)
            return false;
        auto dest = dir / file(name);
        if (i < 0 && fs::exists(dest, ec))
            return false;
        auto tmp = dest;
        tmp += ".tmp";
        std::ofstream out(tmp);
        out.imbue(std::locale::classic());
        out << "1\n" << std::setprecision(17);
        for (double x : v)
            out << x << '\n';
        out.close();
        if (!out)
            return false;
        fs::rename(tmp, dest, ec);
        if (ec)
            return false;
        refresh();
        return find(name) >= 0;
    }
    bool erase(std::string name) {
        int i = find(name);
        if (dir.empty() || i < 0 || items[i].factory)
            return false;
        std::error_code ec;
        if (!fs::remove(dir / file(items[i].name), ec))
            return false;
        refresh();
        return true;
    }
};
} // namespace dcine
