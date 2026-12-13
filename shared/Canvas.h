// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "MeterScale.h"
namespace dcine {
constexpr int W = 780, H = 526;
struct Point {
    double x, y;
};
struct Canvas {
    virtual void box(int x, int y, int w, int h, int color) = 0;
    virtual void roundBox(int x, int y, int w, int h, int radius, int color) = 0;
    virtual void path(const Point *points, int count, int color, int thickness, bool fill = false) = 0;
    virtual void text(int x, int y, int size, int color, const char *str, bool bold = false,
                      bool centre = false) = 0;
    void label(int x, int y, int size, int color, const char *str, bool bold = false) {
        text(x, y, size, color, str, bold, true);
    }
    void circle(int x, int y, int radius, int color) {
        roundBox(x - radius, y - radius, 2 * radius, 2 * radius, radius, color);
    }
    void arc(int x, int y, int radius, double amount, int color, int width) {
        if (amount <= 0)
            return;
        Point pts[97];
        int n = std::max(1, int(std::ceil(96 * amount)));
        for (int i = 0; i <= n; ++i)
            pts[i] = radial(x, y, radius, amount * i / n);
        path(pts, n + 1, color, width);
    }
    static Point radial(int x, int y, int r, double amount) {
        double angle = (.75 + amount * 1.5) * 3.141592653589793;
        return {x + r * std::cos(angle), y + r * std::sin(angle)};
    }
    void meter(int x, int y, int w, int h, double db, bool vertical) {
        if (db >= 0)
            roundBox(x - 3, y - 3, w + 6, h + 6, 3, scale::clip);
        roundBox(x - 2, y - 2, w + 4, h + 4, 2, 0x151519);
        box(x, y, w, h, 0x282f3a);
        scale::bands(db, vertical ? h : w, [&](int start, int length, int color) {
            if (vertical)
                box(x, y + h - start - length, w, length, color);
            else
                box(x + start, y, length, h, color);
        });
    }
};
} // namespace dcine
