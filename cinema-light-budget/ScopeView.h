// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "../shared/Brand.h"
#include "../shared/Canvas.h"
#include "Scope.h"
#include "ScopeHelp.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>

namespace cinema {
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
    dcine::UpgradeNotice notice{166, 40};
    using Canvas = dcine::Canvas;
    using Point = dcine::Point;
    using Bitmap = std::function<void(int, int, int, int, const uint32_t *)>;
    std::shared_ptr<Feed> feed;
    History &history;
    Feed::Position position;
    explicit ScopeView(std::shared_ptr<Feed> f) : feed(std::move(f)), history(feed->history) {
        refresh();
    }
    static constexpr int ink = 0xe5e7ea, dim = 0xaeb3ba, accent = 0xffb960, red = 0xff756f,
                         bg = 0x252629;
    static constexpr int colours[] = {0xffc174, 0x70d2ed, 0xa7d99e};
    int zoom = 0, left = 235, right = 0, rowHeight = 0;
    FrameNo cursor = 0, first = 0, last = 1;
    bool live = true, drag = false, help = false;
    int panelWidth = 1190;
    std::function<void()> openWebsite;
    void setHelp(bool visible) {
        help = visible;
        drag = false;
        cancelSeek();
    }
    // Keep only the newest destination when a drag outpaces Resolve.
    using Clock = std::chrono::steady_clock;
    std::function<bool(FrameNo, int)> startSeek;
    std::function<std::optional<bool>()> pollSeek;
    std::optional<FrameNo> pendingSeek, inFlight;
    Clock::time_point nextDrag{};
    bool linked = true, failed = false;
    void review(FrameNo f) {
        live = false;
        cursor = f;
        failed = false;
        if (linked && startSeek)
            pendingSeek = f;
    }
    void cancelSeek() {
        pendingSeek.reset();
        failed = false;
    }
    bool serviceSeek() {
        bool changed = false;
        if (inFlight) {
            auto result = pollSeek();
            if (!result)
                return false;
            if (!pendingSeek && linked && !live && cursor == *inFlight) {
                failed = !*result;
                live = *result;
                if (live)
                    feed->seek(cursor);
            }
            inFlight.reset();
            changed = true;
        }
        if (!pendingSeek || (drag && Clock::now() < nextDrag))
            return changed;
        auto target = *pendingSeek;
        pendingSeek.reset();
        if (!history.samples.empty() &&
            startSeek(target, int(std::lround(history.samples.begin()->second.fps)))) {
            inFlight = target;
            nextDrag = Clock::now() + std::chrono::milliseconds(150);
        } else
            failed = true;
        return true;
    }
    bool refresh() {
        bool requested = feed->showHelp.exchange(false);
        if (requested)
            setHelp(true);
        auto previous = cursor;
        auto source = position.fromHost;
        auto batch = feed->take(position);
        for (auto &s : batch) {
            auto generation = history.generation;
            history.add(std::move(s));
            if (history.generation != generation) {
                cancelSeek();
                live = true;
                drag = false;
            }
        }
        auto changed = serviceSeek();
        if (live && !changed)
            cursor = position.frame;
        return requested || changed || !batch.empty() || previous != cursor ||
               source != position.fromHost;
    }
    Range extent() const {
        auto &m = history.samples;
        Range r{m.begin()->first, m.rbegin()->first};
        // Some hosts return source-relative bounds alongside absolute render times.
        if (position.bounds && position.bounds->contains(r.first) && position.bounds->contains(r.last))
            r = *position.bounds;
        return r;
    }
    void viewport(double fps) {
        if (drag)
            return;
        auto r = extent();
        first = std::min(r.first, cursor);
        last = std::max({r.last, cursor, first + 1});
        if (zoom) {
            auto n = std::max(1LL, std::llround(fps * (zoom == 1 ? 30 : 5)) - 1);
            first = std::clamp(cursor - n / 2, first, std::max(first, last - n));
            last = first + n;
        }
    }
    void step(int d) {
        if (help)
            return;
        auto &m = history.samples;
        if (m.empty())
            return;
        if (d > 0) {
            auto it = m.upper_bound(cursor);
            if (it != m.end())
                review(it->first);
        } else {
            auto it = m.lower_bound(cursor);
            if (it != m.begin())
                review(std::prev(it)->first);
        }
    }
    void move(int x) {
        if (!drag)
            return;
        review(first +
               std::llround(std::clamp(double(x - left) / (right - left), 0., 1.) * (last - first)));
    }
    void down(int x, int y) {
        drag = false;
        if (y >= 14 && y < 47 && x >= panelWidth - 85 && x < panelWidth - 16) {
            setHelp(!help);
            return;
        }
        if (y >= 16 && y < 44 && x >= panelWidth - 217 && x < panelWidth - 97) {
            if (openWebsite)
                openWebsite();
            return;
        }
        if (help)
            return;
        if (y >= 14 && y < 48) {
            if (x >= 214 && x < 289) {
                cancelSeek();
                live = true;
                cursor = position.frame;
            }
            if (x >= 301 && x < 338)
                step(-1);
            if (x >= 342 && x < 379)
                step(1);
            if (x >= 400 && x < 640)
                zoom = (x - 400) / 80;
            if (x >= 656 && x < 733) {
                cancelSeek();
                feed->clear();
                cursor = position.frame;
                live = true;
            }
            if (startSeek && x >= 745 && x < 818) {
                cancelSeek();
                linked = !linked;
            }
        } else if (!history.samples.empty() && y >= 68 && y < 68 + rowHeight * 3) {
            int i = (y - 68) / rowHeight;
            if (x >= left && x <= right) {
                drag = true;
                move(x);
            } else if (x >= 16 && x < 185 && y - 68 - i * rowHeight >= rowHeight - 66) {
                review(history.ranked[i].rbegin()->second);
            }
        }
    }
    void paint(Canvas &g, int w, int h, Bitmap bitmap) {
        panelWidth = w;
        g.box(0, 0, w, h, bg);
        g.box(0, 0, w, 60, 0x303136);
        g.box(0, 59, w, 1, 0x151619);
        for (int i = 0; i < 4; i++) {
            int bar = std::array<int, 4>{10, 23, 17, 8}[i];
            g.box(20 + i * 6, 42 - bar, 4, bar, accent);
        }
        g.text(56, 9, 17, ink, "Light Budget", true);
        g.text(56, 32, 13, dim, "v" DCINE_VERSION, true);
        auto button = [&](int x, int width, const char *s, bool on = false) {
            g.roundBox(x, 14, width, 33, 5, on ? 0x1a1b1e : 0x414349);
            g.label(x + width / 2, 22, 13, on ? accent : ink, s, true);
        };
        button(214, 75, "LIVE", live);
        button(301, 37, "<");
        button(342, 37, ">");
        for (int i = 0; i < 3; i++)
            button(400 + 80 * i, 78, i == 0 ? "All" : i == 1 ? "30 sec" : "5 sec", i == zoom);
        button(656, 77, "Clear", false);
        if (startSeek)
            button(745, 73, "LINK", linked);
        dcine::brand(g, w - 217, 16);
        button(w - 85, 69, help ? "Close" : "Help", help);
        if (help) {
            paintHelp(g, w, h);
            return;
        }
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
        if (w >= 1430)
            g.text(833, 22, 12, dim, name.c_str(), true);
        g.text(w - 363, 22, 13, live ? ink : accent,
               format("%s   %s",
                      pendingSeek || inFlight ? "Seek"
                      : !live                 ? "Review"
                      : position.fromHost     ? "TC"
                                              : "Render",
                      timeLabel(cursor, ref.fps).c_str())
                   .c_str(),
               true);
        rowHeight = (h - 160) / 3;
        int mapW = std::min(w / 4, (rowHeight - 62) * 16 / 9), mapH = mapW * 9 / 16;
        int mx = w - mapW - 20;
        right = mx - 54;
        viewport(ref.fps);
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
        auto range = extent();
        auto missing = range.last - range.first + 1 - FrameNo(m.size());
        std::string status = format("%zu frame%s analysed    /    %lld missing    /    %zu over limit",
                                    m.size(), m.size() == 1 ? "" : "s", missing, history.over);
        g.text(31, h - 72, 14, history.over ? red : ink, status.c_str(), true);
        if (!s)
            g.text(496, h - 72, 13, accent, "Frame not analysed");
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
        g.text(20, h - 30, 13, failed ? accent : dim,
               failed ? "Review only. Check local scripting and the active Light Budget clip in Resolve."
               : pendingSeek || inFlight ? "Moving the Resolve playhead..."
               : !live                   ? "Review paused. Click LIVE to follow the timeline."
               : startSeek && linked ? "LINK on. Click a graph or maximum to move Resolve. Turn LINK "
                                       "off to review separately."
               : position.fromHost
                   ? "Following timeline. Drag to review. Blank frames have no measurement."
                   : "Following completed renders. Cached frames may skip the effect.");
        g.text(w - 362, h - 30, 13, dim,
               format("OFX %lld  /  %.5g fps NDF  /  %d x %d", cursor, ref.fps, ref.width, ref.height)
                   .c_str());
    }
};
} // namespace cinema
