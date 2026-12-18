// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "Brand.h"
#include "Panel.h"
#ifdef DCineUpmix
#include "stereo-upmix/Presets.h"
#endif
namespace dcine {
class Editor : public EditorView {
    Display &data;
    int drag = -1, lastX = 0, lastY = 0;
    double position = 0;
    enum Dialog { None, Help, Browse, Naming, Overwrite, Deleting } dialog = None;
    static constexpr int bg = 0x2b2c32, card = 0x35363d, header = 0x24252a, field = 0x1d1e22,
                         edge = 0x17181c, rail = 0x44464d, muted = 0x85868e, dim = 0xb7b9c1,
                         ink = 0xf0f0f2, orange = 0xff7752, teal = 0x63d9d4, blue = 0x84bafa,
                         purple = 0xc494fc;
    double value(int id) { return controller->getParamNormalized(id); }
    void change(int id, double v) {
        controller->setParamNormalized(id, v);
        controller->performEdit(id, v);
    }
    void click(int id, double v) {
        controller->beginEdit(id);
        change(id, v);
        controller->endEdit(id);
    }
    void button(Canvas &g, int x, int y, int width, const char *label, int fg, int fill) {
        g.roundBox(x, y + 3, width, 28, 5, edge);
        g.roundBox(x + 1, y + 4, width - 2, 26, 4, fill);
        g.label(x + width / 2, y + 9, 13, fg, label, true);
    }
    void tabs(Canvas &g, int id, int x, int y, int width, std::initializer_list<const char *> labels) {
        drawTabs(g, int(std::round(value(id) * (labels.size() - 1))), x, y, width, labels);
    }
    void drawTabs(Canvas &g, int selected, int x, int y, int width,
                  std::initializer_list<const char *> labels) {
        int i = 0, n = int(labels.size());
        g.roundBox(x, y + 2, width, 30, 7, edge);
        g.roundBox(x + 1, y + 3, width - 2, 28, 6, rail);
        for (auto label : labels) {
            int a = x + i * width / n, b = x + (i + 1) * width / n;
            bool on = i == selected;
            if (on)
                g.roundBox(a + 1, y + 3, b - a - 2, 28, 6, field);
            else if (i > 0 && i != selected + 1)
                g.box(a, y + 5, 1, 24, bg);
            g.label((a + b) / 2, y + 9, 12, on ? orange : ink, label, on);
            ++i;
        }
    }
    bool tabHit(int x, int y, int id, int left, int top, int width, int count) {
        if (y < top || y >= top + 34 || x < left || x >= left + width)
            return false;
        click(id, double(((x - left + 1) * count - 1) / width) / (count - 1));
        return true;
    }
    void dial(Canvas &g, int id, int x, int y, const char *caption, double scale, double offset,
              const char *unit, int color, int r = 33) {
        double v = value(id);
        g.label(x, y - r - 31, 12, ink, caption, true);
        g.circle(x, y + 2, r - 2, edge);
        g.circle(x, y, r - 2, 0x191a1d);
        g.arc(x, y, r, 1, 0x1c1d22, 4);
        g.arc(x, y, r, v, color, 3);
        g.circle(x, y + 1, r - 7, 0x797b81);
        g.circle(x, y - 1, r - 8, 0xbcbec2);
        g.circle(x, y, r - 9, 0xa6a8ad);
        Point marker[] = {g.radial(x, y, r - 20, v), g.radial(x, y, r - 6, v)};
        g.path(marker, 2, edge, 3);
        char buf[48];
        std::snprintf(buf, sizeof(buf), "%.1f %s", scale * v + offset, unit);
        g.roundBox(x - 38, y + r + 4, 76, 23, 4, drag == id ? color : edge);
        g.roundBox(x - 37, y + r + 5, 74, 21, 3, field);
        g.label(x, y + r + 8, 12, ink, buf, true);
    }
    void title(Canvas &g) {
        g.box(0, 0, W, H, bg);
        g.box(0, 0, W, 48, header);
        g.box(0, 47, W, 1, edge);
        bool bypass = value(Bypass) > .5;
        g.roundBox(19, 16, 30, 16, 8, 0x121316);
        g.circle(bypass ? 27 : 41, 24, 5, bypass ? muted : 0xff5935);
#ifdef DCineUpmix
        g.text(60, 14, 15, ink, "Stereo Upmix", true);
        g.text(174, 15, 13, dim, "5.1");
#else
        g.text(60, 14, 15, ink, "Cinema Loudness", true);
        g.text(201, 15, 13, dim, "Leq(m)");
#endif
        if (bypass)
            g.text(274, 16, 12, orange, "Bypassed", true);
        g.label(506, 15, 13, dim, "v" DCINE_VERSION, true);
        brand(g, 553, 10);
        if (dialog == None || dialog == Help)
            button(g, 689, 7, 72, dialog == Help ? "Close" : "Help", ink, card);
    }
    void help(Canvas &g) {
        g.box(20, 60, 740, 453, card);
        int y = 72;
        auto row = [&](const char *label, const char *a, const char *b = nullptr) {
            g.box(40, y - 6, 700, 1, rail);
            g.text(40, y, 13, ink, label, true);
            g.text(220, y, 13, dim, a);
            if (b) {
                y += 18;
                g.text(220, y, 13, dim, b);
            }
            y += 27;
        };
#ifdef DCineUpmix
        row("Preset", "Select a name or use the arrows. New instances start on Adverts.",
            "An asterisk marks edits. Recall returns to Full mix.");
        row("Save as / Delete", "Name a copy or confirm replacement of a user preset.",
            "Delete removes a user preset. Factory presets are protected.");
        row("Profile", "Adverts favours voice. Narrative adds more room.",
            "Music keeps a wider front. Wide adds more ambience.");
        row("Full-band C", "Extracts common sound across the band with no surrounds.");
        row("Centre extraction", "Moves shared sound from L/R into C. Reduce for music.");
        row("Surround level", "Sets the amount of stereo ambience sent to Ls and Rs.");
        row("LFE send", "Feeds bass below 80 Hz to LFE. Fronts stay full range.");
        row("Output trim", "Adjusts all outputs. Watch the peaks to avoid clipping.");
        row("Centre analysis", "General estimates the input energy routed to C. Voice is",
            "the speech-like portion. Centred music can register too.");
        row("Full mix / Solo", "Listen to all channels, C, front L/R or surrounds only.",
            "Switch back to Full mix before rendering.");
        row("Enable switch", "Toggles processing. Bypass preserves the audio delay.");
        row("Dial controls",
            "Drag up or right to increase. Hold Shift for fine control. Double-click to reset.");
#else
        row("Instant", "Latest 50 ms of weighted sound. The white tick marks your target.",
            "Played silence clears the bar. Stopping in Follow holds the last reading.");
        row("Short Term", "Blue trace. Rolling Leq(m) over the selected time, 10 s by default.");
        row("Long Term", "All measured audio since Reset, including pauses in the mix.",
            "Use one complete pass to check the advert against target.");
        row("Momentary / Max", "Teal trace and bar. Latest 400 ms and highest 400 ms since Reset.");
        row("History", "Last 30 measured seconds. Changing Short Time keeps the data.");
        row("Follow", "Counts playback across starts, stops, seeks and loops.",
            "Press Reset before each comparison. Stopped time is skipped.");
        row("New pass", "Starts over on each play or backward jump, including loops.");
        row("Manual / Hold", "Manual counts all buffers. Hold freezes all readings.",
            "Without transport data, Follow also counts all buffers.");
        row("Reset / Bypass", "Reset clears readings on the next block. Bypass pauses metering.");
        row("Target", "Drag to set the reference. Shift adjusts finely. Double-click for 82 dB.");
        row("LFE", "Use +10 dB, unity or exclude. Changing this resets all readings.",
            "Surrounds count at -3 dB. Output audio is unchanged.");
        row("Sample peak", "Highest digital sample in dBFS. Intersample peaks can be higher.");
#endif
        row("Peak colour", "Green below -18 dBFS, yellow from -18, red from -6. A border marks 0 dBFS.");
    }
#ifdef DCineUpmix
#include "PresetUI.h"
    void bank(Canvas &g, int x, int count, int first, const char *title, const char **names) {
        constexpr int top = 168, height = 300;
        int width = 40 + count * 32;
        g.label(x + width / 2, 109, 13, ink, title, true);
        g.text(x + 8, 140, 10, dim, "dBFS");
        char buf[32];
        for (int i = 0; i < count; ++i) {
            int cx = x + 52 + i * 32;
            float db = 20 * std::log10(std::max(1e-6f, data.meters[first + i].load()));
            g.label(cx, 139, 12, dim, names[i], true);
            g.meter(cx - 8, top, 16, height, db, true);
            std::snprintf(buf, sizeof(buf), "%.1f", db);
            g.label(cx, 482, 10, db <= -99 ? dim : scale::color(db), db <= -99 ? "--" : buf, true);
        }
        for (int db = 0; db >= -60; db -= 3) {
            int y = top + height - scale::pixels(db, height);
            bool major = (db % 6) == 0;
            if (major) {
                std::snprintf(buf, sizeof(buf), "%d", db);
                g.label(x + 18, y - 7, 10, dim, buf);
            }
            for (int i = 0; i < count; ++i)
                g.box(x + 40 + i * 32 - (major ? 7 : 4), y, major ? 7 : 4, 1, major ? muted : rail);
        }
    }
    void upmix(Canvas &g) {
        presetBar(g);
        const char *names[] = {"L", "R", "C", "LFE", "Ls", "Rs"};
        bank(g, 0, 2, 6, "Input", names);
        bank(g, 552, 6, 0, "Output", names);
        g.box(104, 94, 448, 432, edge);
        g.box(105, 95, 446, 430, card);
        g.text(121, 109, 13, ink, "Profile", true);
        tabs(g, Program, 120, 132, 416, {"Adverts", "Narrative", "Music", "Wide", "Full-band C"});
        for (int x = 216; x <= 440; x += 112)
            g.box(x, 184, 1, 127, bg);
        dial(g, Focus, 160, 246, "Centre", 150, 0, "%", purple);
        dial(g, Room, 272, 246, "Surround", 150, 0, "%", purple);
        dial(g, Bass, 384, 246, "LFE  80 Hz", 100, 0, "%", teal);
        dial(g, Trim, 496, 246, "Output trim", 24, -24, "dB", teal);
        g.box(105, 327, 446, 1, edge);
        g.text(121, 339, 13, ink, "Centre analysis", true);
        char buf[32];
        for (int i = 0; i < 2; ++i) {
            int y = 367 + 29 * i;
            float f = std::clamp(data.meters[8 + i].load(), 0.f, 1.f);
            g.text(121, y, 12, dim, i ? "Voice estimate" : "General");
            int col = i ? purple : teal;
            g.roundBox(223, y + 2, 260, 11, 2, field);
            if (f > 0)
                g.box(225, y + 4, int(256 * f), 7, col);
            std::snprintf(buf, sizeof(buf), "%.0f%%", 100 * f);
            g.label(510, y, 12, ink, buf, true);
        }
        g.box(105, 432, 446, 1, edge);
        g.text(121, 445, 13, ink, "Monitor", true);
        tabs(g, Monitor, 120, 471, 416, {"Full mix", "Solo centre", "Solo front L/R", "Solo surrounds"});
    }
#else
    static constexpr const char *timeLabels[] = {"400 ms", "1 s",  "2 s",   "3 s",
                                                 "10 s",   "30 s", "1 min", "2 min"};
    // Same 40–100 dB scale as the history plot. The target is a programme
    // reference, so crossing it on a fast reading only colours the excess.
    void levelBar(Canvas &g, int x, int y, int width, int h, double db, double target, int colour) {
        auto pos = [width](double level) {
            return int(std::lround(width * std::clamp((level - 40) / 60, 0., 1.)));
        };
        int end = pos(db), mark = pos(target);
        g.roundBox(x - 1, y - 1, width + 2, h + 2, 2, field);
        if (end > 0)
            g.box(x, y, std::min(end, mark), h, colour);
        if (end > mark)
            g.box(x + mark, y, end - mark, h, orange);
        g.box(x + mark - 1, y - 3, 2, h + 6, ink);
    }
    void graph(Canvas &g, double target, int window,
               const std::array<float, History::capacity> &readings, int n) {
        g.roundBox(18, 186, 744, 188, 4, edge);
        g.roundBox(19, 187, 742, 186, 3, header);
        g.text(33, 196, 12, ink, "Leq(m) history", true);
        char buf[56];
        g.box(153, 203, 16, 2, blue);
        std::snprintf(buf, sizeof(buf), "Short %s", timeLabels[window]);
        g.text(176, 196, 12, blue, buf, true);
        g.box(253, 203, 16, 2, teal);
        auto indicator = [&](float db, int x, const char *label) {
            if (db <= -119)
                std::snprintf(buf, sizeof(buf), "%s  --.-", label);
            else
                std::snprintf(buf, sizeof(buf), "%s  %.1f", label, db);
            g.text(x, 196, 12, teal, buf, true);
        };
        float momentary = data.meters[Momentary - Integrated];
        indicator(momentary, 276, "Momentary");
        levelBar(g, 393, 201, 103, 5, momentary, target, teal);
        indicator(data.meters[MomentaryMax - Integrated], 517, "Max");

        std::snprintf(buf, sizeof(buf), "Target  %.1f dB", target);
        g.box(614, 203, 19, 2, orange);
        g.text(643, 196, 12, orange, buf, true);
        constexpr int left = 67, width = 668, bottom = 344;
        auto height = [](double db) { return 344 - std::clamp((db - 40) * 2, 0., 120.); };
        std::array<Point, History::capacity + 2> pts;
        for (int i = 0; i < n; ++i)
            pts[i] = {left + width - width * double(n - 1 - i) / (History::capacity - 1),
                      height(readings[i])};
        if (n > 1) {
            pts[n] = {left + width, bottom};
            pts[n + 1] = {pts[0].x, bottom};
            g.path(pts.data(), n + 2, 0x303c4e, 1, true);
        }
        for (int db = 40; db <= 100; db += 10) {
            int y = int(height(db));
            std::snprintf(buf, sizeof(buf), "%d", db);
            g.label(43, y - 7, 11, dim, buf);
            g.box(left, y, width, 1, 0x41434a);
        }
        for (int i = 0; i <= 6; ++i) {
            int x = left + i * width / 6;
            g.box(x, 224, 1, 121, 0x41434a);
            std::snprintf(buf, sizeof(buf), "-%d s", 30 - 5 * i);
            g.label(x, 351, 11, dim, i == 6 ? "Now" : buf);
        }
        for (int x = left; x < left + width; x += 10)
            g.box(x, int(height(target)), 6, 1, orange);
        if (window != 0) {
            std::array<float, History::capacity> fast;
            int count = data.history.read(fast, 0);
            std::array<Point, History::capacity> trace;
            for (int i = 0; i < count; ++i)
                trace[i] = {left + width - width * double(count - 1 - i) / (History::capacity - 1),
                            height(fast[i])};
            if (count > 1)
                g.path(trace.data(), count, 0x4e999a, 1);
        }
        if (n > 1)
            g.path(pts.data(), n, blue, 2);
        if (n)
            g.circle(left + width, int(pts[n - 1].y), 3, blue);
    }
    void loudness(Canvas &g) {
        double target = value(Target) * 24 + 70;
        int window = History::window(value(ShortTime));
        std::array<float, History::capacity> readings;
        int n = data.history.read(readings, window);
        float instant = data.meters[Instant - Integrated], recent = n ? readings[n - 1] : -120;
        float level = data.meters[0], seconds = data.meters[2], peak = data.meters[3];
        char buf[72];
        g.box(18, 61, 744, 114, edge);
        constexpr int step = 186;
        auto reading = [&](int x, const char *title, float db, const char *time, int colour) {
            g.box(x, 62, step - 1, 112, card);
            g.text(x + 12, 72, 13, dim, title, true);
            std::snprintf(buf, sizeof(buf), "%.1f", db);
            g.text(x + 10, 91, 37, !time && db > target ? orange : ink, db <= -119 ? "--.-" : buf, true);
            g.text(x + 145, 110, 13, dim, "dB");
            if (time) {
                g.label(x + 149, 72, 12, colour, time, true);
                levelBar(g, x + 13, 149, step - 27, 9, db, target, colour);
            }
        };
        reading(19, "Instant", instant, "50 ms", purple);
        reading(19 + step, "Short Term", recent, timeLabels[window], blue);
        reading(19 + 2 * step, "Long Term", level, nullptr, ink);
        if (std::abs(level - target) < .05)
            std::snprintf(buf, sizeof(buf), "0.0 dB from target");
        else
            std::snprintf(buf, sizeof(buf), "%+.1f dB from target", level - target);
        g.text(31 + 2 * step, 145, 12, level > target ? orange : dim,
               level <= -119 ? "Waiting for signal" : buf);

        constexpr int stats = 19 + 3 * step;
        g.box(stats, 62, step - 2, 112, card);
        g.text(stats + 12, 72, 12, dim, "Sample peak", true);
        std::snprintf(buf, sizeof(buf), "%.1f dBFS", peak);
        g.label(stats + 134, 72, 12, peak <= -119 ? dim : scale::color(peak), peak <= -119 ? "--" : buf, true);
        g.meter(stats + 14, 98, step - 30, 9, peak, false);
        g.text(stats + 12, 120, 12, dim, "Duration");
        int t = int(seconds * 10);
        std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d.%d", t / 36000, t / 600 % 60, t / 10 % 60,
                      t % 10);
        g.label(stats + 132, 120, 12, ink, buf, true);
        std::snprintf(buf, sizeof(buf), "%d channels", data.channels.load());
        g.text(stats + 12, 144, 12, dim, buf);
        g.circle(stats + 104, 152, 4, data.running ? teal : muted);
        g.text(stats + 115, 144, 12, ink, data.running ? "Running" : "Held", true);
        graph(g, target, window, readings, n);
        g.box(0, 386, W, 1, edge);
        g.box(0, 387, W, 139, card);
        g.box(147, 387, 1, 139, edge);
        dial(g, Target, 73, 457, "Target", 24, 70, "dB", blue, 28);
        g.text(163, 405, 13, dim, "Measure", true);
        g.text(163, 448, 13, dim, "Short Time", true);
        g.text(163, 491, 13, dim, "LFE", true);
        // Keep the original Measure parameter and its automation positions.
        // Follow and New pass differ only in the separate restart policy.
        int mode = int(std::round(value(Mode) * 2));
        int selected = mode ? mode + 1 : int(value(NewPass) >= .5);
        drawTabs(g, selected, 252, 396, 392, {"Follow", "New pass", "Manual", "Hold"});
        button(g, 654, 396, 106, "Reset", ink, rail);
        tabs(g, ShortTime, 252, 439, 508,
             {timeLabels[0], timeLabels[1], timeLabels[2], timeLabels[3], timeLabels[4], timeLabels[5],
              timeLabels[6], timeLabels[7]});
        tabs(g, LFE, 252, 482, 392, {"LFE +10 dB", "LFE unity", "Exclude LFE"});
        g.label(707, 484, 11, dim, "Surrounds");
        g.label(707, 499, 12, ink, "-3 dB", true);
    }
#endif
  public:
    UpgradeNotice notice{456, 24};
    Editor(EditController *c, Display &d) : EditorView(c), data(d) {
        setRect(ViewRect(0, 0, W, H));
#ifdef DCineUpmix
        matchPreset();
#endif
    }
    void up() {
        if (drag >= 0) {
            controller->endEdit(drag);
            drag = -1;
        }
    }
    void move(int x, int y, bool fine) {
        if (drag < 0)
            return;
        position = std::clamp(position + (x - lastX + lastY - y) / (fine ? 1800. : 180.), 0., 1.);
        lastX = x;
        lastY = y;
        change(drag, position);
    }
    void down(int x, int y, bool reset) {
        up();
        if (x >= 553 && x < 553 + brandWidth && y >= 10 && y < 38) {
            if (!reset)
                openTools();
            return;
        }
        if (y >= 7 && y < 41 && x >= 689 && x < 761 && (dialog == None || dialog == Help)) {
            dialog = dialog == Help ? None : Help;
            return;
        }
        if (dialog == Help)
            return;
#ifdef DCineUpmix
        if (presetClick(x, y))
            return;
#endif
        if (x >= 12 && x < 56 && y >= 7 && y < 41) {
            click(Bypass, value(Bypass) < .5);
            return;
        }
        int id = -1;
#ifdef DCineUpmix
        if (tabHit(x, y, Program, 120, 132, 416, 5)) {
            int i = library.find(selected);
            if (i < 0 || library.items[i].factory)
                selected = library.items[int(std::round(value(Program) * 4))].name;
            return;
        }
        if (tabHit(x, y, Monitor, 120, 471, 416, 4))
            return;
        if (x >= 104 && x < 552 && y >= 200 && y <= 308)
            id = Focus + (x - 104) / 112;
#else
        if (x >= 252 && x < 644 && y >= 396 && y < 430) {
            int tab = (x - 252) / 98;
            if (tab < 2 && value(NewPass) != tab)
                click(NewPass, tab);
            double mode = tab < 2 ? 0 : (tab - 1) * .5;
            if (value(Mode) != mode)
                click(Mode, mode);
            return;
        }
        if (tabHit(x, y, ShortTime, 252, 439, 508, History::windows) ||
            tabHit(x, y, LFE, 252, 482, 392, 3))
            return;
        if (x >= 654 && x < 760 && y >= 396 && y < 430) {
            click(Clear, value(Clear) < .5);
            return;
        }
        if (x >= 25 && x < 122 && y >= 419 && y <= 512)
            id = Target;
#endif
        if (id < 0)
            return;
        if (reset) {
            click(id, defaults[id]);
            return;
        }
        drag = id;
        position = value(id);
        lastX = x;
        lastY = y;
        controller->beginEdit(drag);
    }
    void paint(Canvas &g) {
        title(g);
        if (dialog == Help) {
            help(g);
            return;
        }
#ifdef DCineUpmix
        if (dialog != None)
            paintPresets(g);
        else
            upmix(g);
#else
        loudness(g);
#endif
    }
};
} // namespace dcine
