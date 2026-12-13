// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "../shared/Canvas.h"
#include "Scope.h"
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>

namespace cinema {
// UI owns the history. Render threads only enqueue completed frame measurements.
using FrameNo = long long;
struct History {
    std::map<FrameNo, Sample> samples;
    std::set<std::pair<double, FrameNo>> ranked[3];
    FrameNo latest = 0;
    size_t over = 0;
    void remove(FrameNo f) {
        auto it = samples.find(f);
        if (it == samples.end())
            return;
        for (int i = 0; i < 3; i++)
            ranked[i].erase({it->second.value(i), f});
        over -= it->second.stats.ratio() > 1.0001;
        samples.erase(it);
    }
    void add(Sample s) {
        if (!samples.empty() && !samples.begin()->second.compatible(s))
            *this = History{};
        latest = s.frame;
        remove(latest);
        if (samples.size() >= 250000)
            remove(samples.begin()->first);
        for (int i = 0; i < 3; i++)
            ranked[i].insert({s.value(i), latest});
        over += s.stats.ratio() > 1.0001;
        samples.emplace(latest, std::move(s));
    }
};
template <class... Args> std::string format(const char *fmt, Args... args) {
    char buf[256];
    std::snprintf(buf, sizeof(buf), fmt, args...);
    return buf;
}
// OFX time is a frame number. For fractional rates use nominal non-drop frame numbering.
inline std::string timeLabel(FrameNo f, double fps) {
    auto rate = std::max(1LL, std::llround(fps));
    if (f < 0)
        return format("%lld", f);
    auto seconds = f / rate;
    return format("%02lld:%02lld:%02lld:%02lld", seconds / 3600, seconds / 60 % 60, seconds % 60,
                  f % rate);
}
struct ScopeView {
    using Canvas = dcine::Canvas;
    using Point = dcine::Point;
    using Bitmap = std::function<void(int, int, int, int, const uint32_t *)>;
    std::shared_ptr<Feed> feed;
    History history;
    std::deque<std::pair<FrameNo, std::weak_ptr<TileMap>>> cache;
    explicit ScopeView(std::shared_ptr<Feed> f) : feed(std::move(f)) {}
    static constexpr int ink = 0xe5e7ea, dim = 0xaeb3ba, accent = 0xffb960, red = 0xff756f,
                         bg = 0x252629;
    static constexpr int colours[] = {0xffc174, 0x70d2ed, 0xa7d99e};
    int zoom = 0, left = 235, right = 0, rowHeight = 0;
    FrameNo cursor = 0, first = 0, last = 1;
    bool live = true, drag = false;
    bool refresh() {
        auto batch = feed->take();
        for (auto &s : batch) {
            if (!history.samples.empty() && !s.compatible(history.samples.begin()->second))
                live = true;
            cache.emplace_back(s.frame, s.map);
            if (cache.size() > 1200) {
                auto &old = cache.front();
                auto it = history.samples.find(old.first);
                if (it != history.samples.end() && old.second.lock() == it->second.map)
                    it->second.map.reset();
                cache.pop_front();
            }
            history.add(std::move(s));
            if (live)
                cursor = history.latest;
        }
        return !batch.empty();
    }
    void step(int d) {
        auto &m = history.samples;
        if (m.empty())
            return;
        if (d > 0) {
            auto it = m.upper_bound(cursor);
            if (it != m.end())
                cursor = it->first;
        } else {
            auto it = m.lower_bound(cursor);
            if (it != m.begin())
                cursor = std::prev(it)->first;
        }
        live = false;
    }
    void move(int x) {
        if (!drag)
            return;
        live = false;
        cursor =
            first + std::llround(std::clamp(double(x - left) / (right - left), 0., 1.) * (last - first));
    }
    void down(int x, int y) {
        drag = false;
        if (y >= 14 && y < 48) {
            if (x >= 214 && x < 289) {
                live = true;
                cursor = history.latest;
            }
            if (x >= 301 && x < 338)
                step(-1);
            if (x >= 342 && x < 379)
                step(1);
            if (x >= 400 && x < 640)
                zoom = (x - 400) / 80;
            if (x >= 656 && x < 733) {
                feed->take();
                history = History{};
                cache.clear();
                live = true;
            }
        } else if (!history.samples.empty() && y >= 68 && y < 68 + rowHeight * 3) {
            int i = (y - 68) / rowHeight;
            if (x >= left && x <= right) {
                drag = true;
                move(x);
            } else if (x >= 16 && x < 185 && y - 68 - i * rowHeight >= rowHeight - 66) {
                cursor = history.ranked[i].rbegin()->second;
                live = false;
            }
        }
    }
    void paint(Canvas &g, int w, int h, Bitmap bitmap) {
        g.box(0, 0, w, h, bg);
        g.box(0, 0, w, 60, 0x303136);
        g.box(0, 59, w, 1, 0x151619);
        for (int i = 0; i < 4; i++) {
            int bar = std::array<int, 4>{10, 23, 17, 8}[i];
            g.box(20 + i * 6, 42 - bar, 4, bar, accent);
        }
        g.text(56, 19, 17, ink, "Light Budget", true);
        auto button = [&](int x, int width, const char *s, bool on = false) {
            g.roundBox(x, 14, width, 33, 5, on ? 0x1a1b1e : 0x414349);
            g.label(x + width / 2, 22, 13, on ? accent : ink, s, true);
        };
        button(214, 75, "LIVE", live);
        button(301, 37, "<");
        button(342, 37, ">");
        for (int i = 0; i < 3; i++)
            button(400 + 80 * i, 78, i == 0 ? "All" : i == 1 ? "30 sec" : "5 sec", i == zoom);
        button(656, 77, "Clear");
        auto &m = history.samples;
        if (m.empty()) {
            g.label(w / 2, h / 2 - 30, 22, ink, "Waiting for a frame", true);
            g.label(w / 2, h / 2 + 7, 15, dim,
                    "Play or scrub the adjustment clip in Resolve. Cached frames may skip analysis.");
            return;
        }
        auto &ref = m.begin()->second;
        auto l = ref.stats.limits;
        auto found = m.find(cursor);
        const Sample *s = found == m.end() ? nullptr : &found->second;
        std::string name = "CUSTOM";
        for (int i = 0; i < 4; i++) {
            auto p = profiles[i];
            if (l.peak == p.peak && l.average == p.average && l.black == p.black &&
                l.diffuse == p.diffuse && l.highlights == p.highlights)
                name = names[i];
        }
        g.text(758, 22, 13, dim, name.c_str(), true);
        g.text(w - 213, 19, 17, live ? ink : accent,
               format("%s   %s", live ? "TC" : "Review", timeLabel(cursor, ref.fps).c_str()).c_str(),
               true);
        rowHeight = (h - 160) / 3;
        int mapW = std::min(w / 4, (rowHeight - 62) * 16 / 9), mapH = mapW * 9 / 16;
        int mx = w - mapW - 20;
        right = mx - 54;
        if (!drag) {
            first = m.begin()->first;
            last = std::max(first + 1, m.rbegin()->first);
            if (zoom) {
                auto n = std::max(1LL, std::llround(ref.fps * (zoom == 1 ? 30 : 5)) - 1);
                first = std::max(first, live ? cursor - n : cursor - n / 2);
                last = first + n;
            }
        }
        auto xpos = [&](FrameNo f) {
            return left + double(f - first) * (right - left) / (last - first);
        };
        const char *labels[] = {"PEAK LUMINANCE", "FRAME AVERAGE", "BUDGET USED"};
        const char *maps[] = {"LIGHT BUDGET MAP", "CLIPPING RISK", "SHADOW CRUSH RISK"};
        for (int i = 0; i < 3; i++) {
            int top = 68 + rowHeight * i, bottom = top + rowHeight - 35, plot = top + 16, c = colours[i];
            g.box(18, top - 1, w - 36, 1, 0x424449);
            double limit = i == 0 ? l.peak : i == 1 ? l.average : 100;
            auto maximum = *history.ranked[i].rbegin();
            double cap = i == 2 ? std::max(110., std::ceil(maximum.first / 10) * 10 + 10)
                                : std::max(1., maximum.first * 1.09);
            double unit = std::pow(10., std::floor(std::log10(cap / 5)));
            double tick = std::ceil(cap / 5 / unit) * unit;
            if (i == 2 && cap == 110)
                tick = 20;
            auto ypos = [&](double v) { return bottom - v / cap * (bottom - plot); };
            g.text(20, top + 19, 14, c, labels[i], true);
            g.text(19, top + 43, 31, s && s->value(i) > limit * 1.0001 ? red : ink,
                   s ? format(i == 2 ? "%.1f%%" : "%.2f", s->value(i)).c_str() : "--", true);
            g.text(20, top + 88, 13, dim,
                   format(i == 2 ? "Limit  %.0f%%" : "Limit  %.2f nits", limit).c_str());
            int by = top + rowHeight - 63;
            g.roundBox(18, by, 164, 50, 5, 0x34363b);
            g.text(28, by + 6, 13, c,
                   format(i == 2 ? "Max   %.1f%%" : "Max   %.2f nits", maximum.first).c_str(), true);
            g.text(28, by + 26, 12, ink,
                   format("Review   %s", timeLabel(maximum.second, ref.fps).c_str()).c_str());
            g.box(left, plot, right - left, bottom - plot, 0x181a1d);
            for (int k = 0; k * tick <= cap; k++) {
                int y = std::lround(ypos(k * tick));
                g.box(left, y, right - left, 1, 0x35383c);
                g.label(left - 26, y - 7, 12, dim, format("%.4g", k * tick).c_str());
            }
            int div = int(std::min<FrameNo>(last - first, std::max(2, (right - left) / 106)));
            for (int j = 0; j <= div; j++) {
                auto f = first + std::llround(double(last - first) * j / div);
                int x = std::lround(xpos(f));
                g.box(x, plot, 1, bottom - plot, 0x33363a);
                g.label(x, bottom + 8, 12, dim, timeLabel(f, ref.fps).c_str());
            }
            if (limit <= cap) {
                int y = std::lround(ypos(limit));
                for (int x = left; x < right - 5; x += 9)
                    g.box(x, y, 5, 1, red);
            }
            std::vector<Point> line;
            auto flush = [&] {
                if (line.empty())
                    return;
                if (line.size() == 1)
                    g.circle(int(line[0].x), int(line[0].y), 2, c);
                else {
                    auto n = int(line.size());
                    line.push_back({line.back().x, double(bottom)});
                    line.push_back({line.front().x, double(bottom)});
                    g.path(line.data(), n + 2,
                           i == 0   ? 0x42372b
                           : i == 1 ? 0x263d48
                                    : 0x2c4034,
                           1, true);
                    g.path(line.data(), n, c, 2);
                }
                line.clear();
            };
            FrameNo prev = first - 1;
            for (auto it = m.lower_bound(first); it != m.end() && it->first <= last; ++it) {
                auto f = it->first;
                if (f != prev + 1)
                    flush();
                prev = f;
                double x = xpos(f), v = it->second.value(i);
                line.push_back({x, ypos(v)});
                if (v > limit * 1.0001)
                    g.box(int(x), plot - 5, 2, 5, red);
            }
            flush();
            if (cursor >= first && cursor <= last) {
                int x = std::lround(xpos(cursor));
                g.box(x, plot - 4, 1, bottom - plot + 5, ink);
                if (s)
                    g.circle(x, std::lround(ypos(s->value(i))), 4, c);
            }
            int my = top + (rowHeight - mapH) / 2;
            g.text(mx, my - 24, 13, ink, maps[i], true);
            if (s && s->map) {
                TileMap image;
                for (size_t j = 0; j < image.size(); j++) {
                    auto v = (*s->map)[j], grey = std::min(168u, (v & 255) * 6 / 5),
                         hot = (v >> 8) & 255;
                    unsigned color = grey * 0x010101;
                    if (i == 0 && hot)
                        color = std::min(255u, grey + hot) * 65536 +
                                std::min(255u, grey + hot / 3) * 256 + grey / 2;
                    if (i == 1 && (v & 65536))
                        color = 0xff473c;
                    if (i == 2 && (v & 131072))
                        color = 0x40a5ff;
                    image[j] = color | 0xff000000;
                }
                bitmap(mx, my, mapW, mapH, image.data());
                auto &a = s->stats;
                std::string desc =
                    i == 0
                        ? (l.highlights > 0 ? format("Mean above %.4g   %.3f / %.4g nits", l.diffuse,
                                                     a.highlights(), l.highlights)
                                            : format("Mean   %.3f / %.4g nits", a.average(), l.average))
                        : format("%.4g%%  %s %.4g nits", 100. * (i == 1 ? a.hot : a.dark) / a.n,
                                 i == 1 ? "above" : "below", i == 1 ? l.peak : l.black);
                g.text(mx, my + mapH + 5, 12, i == 0 ? accent : i == 1 ? red : 0x71bcff, desc.c_str());
            } else {
                g.box(mx, my, mapW, mapH, 0x191a1c);
                g.label(mx + mapW / 2, my + mapH / 2, 13, dim,
                        s ? "Replay to refresh maps" : "Frame not analysed");
            }
        }
        g.roundBox(17, h - 85, w - 34, 43, 6, 0x1a1c1f);
        auto missing = m.rbegin()->first - m.begin()->first + 1 - FrameNo(m.size());
        std::string status = format("%zu frame%s analysed    /    %lld missing    /    %zu over limit",
                                    m.size(), m.size() == 1 ? "" : "s", missing, history.over);
        g.text(31, h - 72, 14, history.over ? red : ink, status.c_str(), true);
        if (s) {
            auto &a = s->stats;
            std::string shares = format("Peak %.1f%%     Average %.1f%%", 100 * a.maximum / l.peak,
                                        100 * a.average() / l.average);
            if (l.highlights > 0)
                shares += format("     Highlights %.1f%%", 100 * a.highlights() / l.highlights);
            if (a.ratio() > 1.0001)
                shares += format("     Trim %.2f stops", a.safeTrim());
            if (a.bad)
                shares += "     Invalid input";
            g.text(496, h - 72, 13, a.ratio() > 1.0001 || a.bad ? red : dim, shares.c_str());
        }
        g.text(20, h - 30, 13, dim,
               "Drag a graph to review. Live follows rendered frames. Clear after grading changes.");
        g.text(w - 362, h - 30, 13, dim,
               format("OFX %lld  /  %.5g fps NDF  /  %d x %d", cursor, ref.fps, ref.width, ref.height)
                   .c_str());
    }
};
} // namespace cinema
