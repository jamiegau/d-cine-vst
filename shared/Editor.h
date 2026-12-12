#pragma once
#include "Panel.h"
namespace dcine {
constexpr int W = 640, H = 424;
struct Canvas {
    virtual void box(int x, int y, int w, int h, int color) = 0;
    virtual void text(int x, int y, int size, int color, const char *str, bool bold = false) = 0;
};
class Editor : public EditorView {
    Display &data;
    int drag = -1;
    static constexpr int bg = 0x10161c, card = 0x1b252d, dim = 0x98abb8, ink = 0xecf1f5, teal = 0x58e2c1,
                         orange = 0xffaa60, rail = 0x344653;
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
    void tabs(Canvas &g, int id, int y, int width, std::initializer_list<const char *> labels) {
        int i = 0, len = width / int(labels.size());
        int selected = int(std::round(value(id) * (labels.size() - 1)));
        for (auto label : labels) {
            bool on = i == selected;
            g.box(24 + i * len, y, len - 3, 34, on ? teal : card);
            g.text(35 + i * len, y + 9, 13, on ? bg : ink, label, true);
            ++i;
        }
    }
    bool tabHit(int x, int y, int id, int top, int width, int count) {
        if (y < top || y >= top + 34 || x < 24 || x >= 24 + width)
            return false;
        click(id, double(std::min(count - 1, (x - 24) / (width / count))) / (count - 1));
        return true;
    }

  public:
    Editor(EditController *c, Display &d) : EditorView(c), data(d) { setRect(ViewRect(0, 0, W, H)); }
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
        if (x >= 516 && x < 616 && y >= 16 && y < 50) {
            click(Bypass, value(Bypass) < .5);
            return;
        }
#ifdef DCineUpmix
        if (tabHit(x, y, Program, 71, 592, 5) || tabHit(x, y, Monitor, 365, 592, 4))
            return;
        if (y >= 117 && y < 269)
            drag = Focus + (y - 117) / 38;
#else
        if (tabHit(x, y, Mode, 311, 438, 3) || tabHit(x, y, LFE, 365, 438, 3))
            return;
        if (x >= 472 && x < 616 && y >= 311 && y < 345) {
            click(Clear, value(Clear) < .5);
            return;
        }
        if (y >= 253 && y < 294)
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
        bool bypass = value(Bypass) > .5;
        g.box(516, 16, 100, 34, bypass ? orange : card);
        g.text(535, 25, 13, bypass ? bg : dim, bypass ? "BYPASS" : "ACTIVE", true);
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
        g.text(124, 21, 18, dim, "Stereo Upmix    /    5.1");
        tabs(g, Program, 71, 592, {"Adverts", "Narrative", "Music", "Wide", "Full-band C"});
        slider(Focus, 127, "Centre extraction", 150, 0, "%");
        slider(Room, 165, "Surround level", 150, 0, "%");
        slider(Bass, 203, "LFE send   /   80 Hz", 100, 0, "%");
        slider(Trim, 241, "Output trim", 24, -24, "dB");
        const char *labels[] = {"L", "R", "C", "LFE", "Ls", "Rs"};
        for (int i = 0; i < 6; i++) {
            int x = 24 + i * 99;
            double db = 20 * std::log10(std::max(1e-5f, data.meters[i].load()));
            g.box(x, 285, 94, 56, card);
            g.text(x + 7, 295, 13, ink, labels[i], true);
            std::snprintf(buf, sizeof(buf), "%.1f", db);
            g.text(x + 39, 295, 12, db >= 0 ? orange : dim, db <= -99 ? "--" : buf);
            g.box(x + 7, 319, 80, 7, rail);
            g.box(x + 7, 319, int(80 * std::clamp(1 + db / 48, 0., 1.)), 7, db >= 0 ? orange : teal);
        }
        tabs(g, Monitor, 365, 592, {"Full mix", "Solo centre", "Solo front L/R", "Solo surrounds"});
#else
        g.text(124, 21, 18, dim, "Cinema loudness    /    Leq(m)");
        double target = value(Target) * 24 + 70;
        float level = data.meters[0], last = data.meters[1], seconds = data.meters[2],
              peak = data.meters[3];
        int color = level > target ? orange : teal;
        g.box(24, 70, 347, 165, card);
        g.text(41, 85, 12, dim, "INTEGRATED    /    dB", true);
        std::snprintf(buf, sizeof(buf), "%.1f", level);
        g.text(37, 102, 64, color, level <= -119 ? "--.-" : buf, true);
        if (level <= -119)
            std::snprintf(buf, sizeof(buf), "Waiting for signal");
        else
            std::snprintf(buf, sizeof(buf), "%+.1f dB from target", level - target);
        g.text(42, 201, 14, color, buf, true);
        g.box(42, 185, 308, 5, rail);
        g.box(42, 185, int(308 * std::clamp((level - 55.) / 50, 0., 1.)), 5, color);
        g.box(42 + int(308 * (target - 55) / 50), 180, 2, 15, ink);
        g.box(381, 70, 235, 165, card);
        auto readout = [&](int y, const char *label, const char *str, int col) {
            g.text(397, y, 13, dim, label);
            g.text(507, y, 14, col, str, true);
        };
        std::snprintf(buf, sizeof(buf), "%.1f dB", last);
        readout(87, "Last second", last <= -119 ? "--" : buf, ink);
        std::snprintf(buf, sizeof(buf), "%.1f dBFS", peak);
        readout(122, "Sample peak", peak <= -119 ? "--" : buf, peak >= 0 ? orange : ink);
        std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", int(seconds) / 3600, int(seconds) / 60 % 60,
                      int(seconds) % 60);
        readout(157, "Duration", buf, ink);
        std::snprintf(buf, sizeof(buf), "%d ch   /   %s", data.channels.load(),
                      data.running ? "Run" : "Hold");
        readout(192, "Input", buf, teal);
        slider(Target, 265, "Target   /   Leq(m)", 24, 70, "dB");
        tabs(g, Mode, 311, 438, {"Transport", "Manual run", "Hold"});
        g.box(472, 311, 144, 34, rail);
        g.text(521, 320, 13, ink, "Reset", true);
        tabs(g, LFE, 365, 438, {"LFE +10 dB", "LFE unity", "Exclude LFE"});
        g.text(482, 374, 13, dim, "Surrounds  -3 dB");
#endif
    }
};
} // namespace dcine
