#pragma once
#include "Panel.h"
#ifdef DCineUpmix
#include "stereo-upmix/Presets.h"
#endif
namespace dcine {
constexpr int W = 640, H = 560;
struct Canvas {
    virtual void box(int x, int y, int w, int h, int color) = 0;
    virtual void text(int x, int y, int size, int color, const char *str, bool bold = false) = 0;
    virtual void trace(int x, int width, const int *ys, int count, int color) = 0;
};
class Editor : public EditorView {
    Display &data;
    int drag = -1;
    enum Dialog { None, Help, Browse, Naming, Overwrite, Deleting } dialog = None;
    static constexpr int bg = 0x10161c, card = 0x1b252d, dim = 0xa4b6c2, ink = 0xecf1f5, teal = 0x58e2c1,
                         orange = 0xffaa60, rail = 0x344653, muted = 0x768997, blue = 0x83bcff;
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
        g.box(x, y, width, 34, fill);
        g.text(x + (width - int(std::strlen(label)) * 7) / 2, y + 9, 13, fg, label, true);
    }
    void tabs(Canvas &g, int id, int y, int width, std::initializer_list<const char *> labels) {
        int i = 0, len = width / int(labels.size());
        int selected = int(std::round(value(id) * (labels.size() - 1)));
        for (auto label : labels) {
            bool on = i == selected;
            button(g, 24 + i * len, y, len - 3, label, on ? bg : ink, on ? teal : card);
            ++i;
        }
    }
    bool tabHit(int x, int y, int id, int top, int width, int count) {
        if (y < top || y >= top + 34 || x < 24 || x >= 24 + width)
            return false;
        click(id, double(std::min(count - 1, (x - 24) / (width / count))) / (count - 1));
        return true;
    }
    void help(Canvas &g) {
        g.box(24, 65, 592, 470, card);
        int y = 82;
        auto row = [&](const char *label, const char *a, const char *b = nullptr) {
            g.text(40, y, 13, teal, label, true);
            g.text(183, y, 13, ink, a);
            if (b) {
                y += 18;
                g.text(183, y, 13, ink, b);
            }
            y += 31;
        };
#ifdef DCineUpmix
        row("Preset", "Click a name to recall a mix. Adverts is the startup preset.",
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
        row("Active / Bypass", "Toggles processing. Bypass preserves the audio delay.");
#else
        row("Integrated", "Leq(m) across the whole measurement, including silence.",
            "Use this value to check the finished spot against target.");
        row("Last second", "Rolling one-second Leq(m), refreshed every 50 ms.",
            "The graph shows the last 30 measured seconds.");
        row("Sample peak", "Highest sample since reset, in dBFS. Check for clipping.");
        row("Target", "Drag to set the reference level and orange graph line.",
            "The difference is integrated loudness minus the target.");
        row("Transport", "Starts a new measurement on play or a backward seek.",
            "Without host transport data, all supplied audio counts.");
        row("Manual run", "Accumulates all incoming audio until Hold or Reset.");
        row("Hold", "Freezes the reading and graph. Manual run resumes.");
        row("Reset", "Clears all readings and history on the next audio block.");
        row("LFE +10 dB", "Cinema calibration. Surrounds always count at -3 dB.");
        row("Unity / Exclude", "Count LFE at unity or leave it out of the measurement.",
            "Changing calibration clears the current measurement.");
        row("Active / Bypass", "Bypass pauses measurement. Audio always passes through.");
#endif
    }
#ifdef DCineUpmix
#include "PresetUI.h"
    void audioMeters(Canvas &g) {
        char buf[48];
        g.box(24, 305, 592, 97, card);
        g.box(278, 318, 1, 71, rail);
        g.text(38, 316, 12, dim, "INPUT    /    dBFS", true);
        g.text(298, 316, 12, dim, "CENTRE ANALYSIS", true);
        auto bar = [&](int x, int y, int w, float amount, int color) {
            g.box(x, y, w, 7, rail);
            g.box(x, y, int(w * std::clamp(amount, 0.f, 1.f)), 7, color);
        };
        auto peak = [&](int id, int x, int y, int width, const char *label, bool input) {
            float db = 20 * std::log10(std::max(1e-6f, data.meters[id].load()));
            int col = db >= 0 ? orange : input ? blue : teal;
            std::snprintf(buf, sizeof(buf), "%.1f", db);
            g.text(x, y, 13, ink, label, true);
            g.text(x + width - 41, y, 12, db >= 0 ? orange : dim, db <= -99 ? "--" : buf);
            if (input)
                bar(x + 21, y + 5, width - 72, 1 + db / 60, col);
            else
                bar(x, y + 23, width, 1 + db / 60, col);
        };
        for (int i = 0; i < 2; ++i) {
            int y = 340 + i * 26;
            peak(6 + i, 38, y, 226, i ? "R" : "L", true);
            float fraction = data.meters[8 + i];
            g.text(298, y, 13, ink, i ? "Voice est." : "General", true);
            int col = i ? blue : teal;
            bar(376, y + 5, 170, fraction, col);
            std::snprintf(buf, sizeof(buf), "%.0f%%", 100 * fraction);
            g.text(557, y, 12, col, buf, true);
        }
        const char *labels[] = {"L", "R", "C", "LFE", "Ls", "Rs"};
        g.text(24, 414, 12, dim, "5.1 OUTPUT    /    dBFS", true);
        for (int i = 0; i < 6; ++i) {
            int x = 24 + 99 * i;
            g.box(x, 436, 96, 50, card);
            peak(i, x + 8, 445, 80, labels[i], false);
        }
    }
#else
    void graph(Canvas &g, double target) {
        g.box(24, 227, 592, 166, card);
        g.text(40, 237, 12, dim, "LAST SECOND    /    Leq(m) dB", true);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Target  %.1f dB", target);
        g.box(471, 244, 18, 2, orange);
        g.text(498, 237, 12, orange, buf, true);
        auto height = [](double db) { return 362 - int(96 * std::clamp((db - 40) / 60, 0., 1.)); };
        constexpr int left = 70, width = 526;
        for (int db = 40; db <= 100; db += 20) {
            int y = height(db);
            std::snprintf(buf, sizeof(buf), "%d", db);
            g.text(38, y - 7, 11, dim, buf);
            g.box(left, y, width, 1, rail);
        }
        for (int i = 0; i <= 6; ++i) {
            int x = left + i * width / 6;
            g.box(x, 266, 1, 97, rail);
            std::snprintf(buf, sizeof(buf), "-%d s", 30 - 5 * i);
            g.text(x - 13, 370, 11, dim, i == 6 ? "Now" : buf);
        }
        g.box(left, height(target), width, 1, orange);
        std::array<float, History::capacity> readings;
        int n = data.history.read(readings);
        if (n == 0)
            return;
        std::array<int, History::capacity> ys;
        for (int i = 0; i < n; ++i)
            ys[i] = height(readings[i]);
        int span = (n - 1) * width / (History::capacity - 1);
        if (n > 1)
            g.trace(left + width - span, span, ys.data(), n, teal);
        g.box(left + width - 2, ys[n - 1] - 2, 5, 5, teal);
    }
    void loudness(Canvas &g, double target) {
        float level = data.meters[0], last = data.meters[1], seconds = data.meters[2],
              peak = data.meters[3];
        char buf[72];
        auto number = [&](int x, float db, const char *label, bool live) {
            int col = db > target ? orange : live ? teal : ink;
            g.box(x, 65, 292, 116, card);
            g.text(x + 15, 77, 12, dim, label, true);
            std::snprintf(buf, sizeof(buf), "%.2f", db);
            g.text(x + 12, 92, 44, col, db <= -119 ? "--.--" : buf, true);
            g.text(x + 177, 118, 14, dim, "dB");
            if (live) {
                g.box(x + 15, 159, 260, 6, rail);
                g.box(x + 15, 159, int(260 * std::clamp((db - 40) / 60, 0.f, 1.f)), 6, col);
                g.box(x + 15 + int(260 * (target - 40) / 60), 155, 2, 14, ink);
            } else {
                std::snprintf(buf, sizeof(buf), "%+.2f dB from target", db - target);
                g.text(x + 16, 150, 13, db > target ? orange : teal,
                       db <= -119 ? "Waiting for signal" : buf, true);
            }
        };
        number(24, level, "INTEGRATED", false);
        number(324, last, "LAST SECOND", true);
        int t = int(seconds * 10);
        std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d.%d", t / 36000, t / 600 % 60, t / 10 % 60,
                      t % 10);
        g.text(24, 196, 13, dim, "Duration");
        g.text(90, 196, 13, ink, buf, true);
        std::snprintf(buf, sizeof(buf), "%.1f dBFS", peak);
        g.text(218, 196, 13, dim, "Sample peak");
        g.text(310, 196, 13, peak >= 0 ? orange : ink, peak <= -119 ? "--" : buf, true);
        std::snprintf(buf, sizeof(buf), "%d ch   /   %s", data.channels.load(),
                      data.running ? "Running" : "Held");
        g.text(488, 196, 13, teal, buf, true);
        graph(g, target);
    }
#endif

  public:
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
    void move(int x) {
        if (drag >= 0)
            change(drag, std::clamp((x - 189) / 334., 0., 1.));
    }
    void down(int x, int y) {
        up();
        if (dialog == Help) {
            if (y >= 16 && y < 50 && x >= 516 && x < 616)
                dialog = None;
            return;
        }
#ifdef DCineUpmix
        if (presetClick(x, y))
            return;
#endif
        if (x >= 430 && x < 506 && y >= 16 && y < 50) {
            dialog = Help;
            return;
        }
        if (x >= 516 && x < 616 && y >= 16 && y < 50) {
            click(Bypass, value(Bypass) < .5);
            return;
        }
#ifdef DCineUpmix
        if (tabHit(x, y, Program, 113, 592, 5)) {
            int i = library.find(selected);
            if (i < 0 || library.items[i].factory)
                selected = library.items[int(std::round(value(Program) * 4))].name;
            return;
        }
        if (tabHit(x, y, Monitor, 502, 592, 4))
            return;
        if (y >= 151 && y < 295)
            drag = Focus + (y - 151) / 36;
#else
        if (tabHit(x, y, Mode, 451, 438, 3) || tabHit(x, y, LFE, 502, 438, 3))
            return;
        if (x >= 472 && x < 616 && y >= 451 && y < 485) {
            click(Clear, value(Clear) < .5);
            return;
        }
        if (y >= 401 && y < 442)
            drag = Target;
#endif
        if (x < 174 || x > 538)
            drag = -1;
        if (drag >= 0) {
            controller->beginEdit(drag);
            move(x);
        }
    }
    void paint(Canvas &g) {
        char buf[96];
        g.box(0, 0, W, H, bg);
        g.box(24, 21, 4, 24, teal);
        g.text(38, 21, 18, ink, "D-CINE", true);
#ifdef DCineUpmix
        g.text(124, 21, 18, dim, "Stereo Upmix    /    5.1");
#else
        g.text(124, 21, 18, dim, "Cinema loudness    /    Leq(m)");
#endif
        if (dialog == Help) {
            button(g, 516, 16, 100, "Close", bg, teal);
            help(g);
            return;
        }
#ifdef DCineUpmix
        if (dialog != None) {
            paintPresets(g);
            return;
        }
#endif
        bool bypass = value(Bypass) > .5;
        button(g, 430, 16, 76, "Help", ink, rail);
        button(g, 516, 16, 100, bypass ? "BYPASS" : "ACTIVE", bypass ? bg : teal,
               bypass ? orange : card);
        auto slider = [&](int id, int y, const char *label, double scale, double offset,
                          const char *unit) {
            double v = value(id);
            g.text(24, y, 14, ink, label);
            g.box(189, y + 7, 334, 4, rail);
            g.box(189, y + 7, int(334 * v), 4, teal);
            g.box(185 + int(334 * v), y, 8, 18, ink);
            std::snprintf(buf, sizeof(buf), "%.1f %s", v * scale + offset, unit);
            g.text(540, y, 13, teal, buf, true);
        };
#ifdef DCineUpmix
        presetBar(g);
        tabs(g, Program, 113, 592, {"Adverts", "Narrative", "Music", "Wide", "Full-band C"});
        slider(Focus, 160, "Centre extraction", 150, 0, "%");
        slider(Room, 196, "Surround level", 150, 0, "%");
        slider(Bass, 232, "LFE send   /   80 Hz", 100, 0, "%");
        slider(Trim, 268, "Output trim", 24, -24, "dB");
        audioMeters(g);
        tabs(g, Monitor, 502, 592, {"Full mix", "Solo centre", "Solo front L/R", "Solo surrounds"});
#else
        loudness(g, value(Target) * 24 + 70);
        slider(Target, 412, "Target   /   Leq(m)", 24, 70, "dB");
        tabs(g, Mode, 451, 438, {"Transport", "Manual run", "Hold"});
        button(g, 472, 451, 144, "Reset", ink, rail);
        tabs(g, LFE, 502, 438, {"LFE +10 dB", "LFE unity", "Exclude LFE"});
        g.text(482, 511, 13, dim, "Surrounds  -3 dB");
#endif
    }
};
} // namespace dcine
