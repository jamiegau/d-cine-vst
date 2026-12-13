// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include <windows.h>
#include "Canvas.h"
#include <cstring>
#include <vector>
namespace dcine {
struct WindowsCanvas : Canvas {
    HDC dc;
    explicit WindowsCanvas(HDC d) : dc(d) { SetBkMode(dc, TRANSPARENT); }
    COLORREF color(int v) { return RGB(v >> 16, v >> 8, v); }
    void box(int x, int y, int w, int h, int v) override {
        RECT rect{x, y, x + w, y + h};
        SetDCBrushColor(dc, color(v));
        FillRect(dc, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
    }
    void roundBox(int x, int y, int w, int h, int r, int v) override {
        auto old = SelectObject(dc, GetStockObject(DC_BRUSH));
        auto pen = SelectObject(dc, GetStockObject(NULL_PEN));
        SetDCBrushColor(dc, color(v));
        RoundRect(dc, x, y, x + w, y + h, 2 * r, 2 * r);
        SelectObject(dc, old);
        SelectObject(dc, pen);
    }
    void path(const Point *p, int count, int v, int thickness, bool fill) override {
        std::vector<POINT> points(count);
        for (int i = 0; i < count; ++i)
            points[i] = {std::lround(p[i].x), std::lround(p[i].y)};
        HPEN pen = CreatePen(PS_SOLID, thickness, color(v));
        auto previous = SelectObject(dc, pen);
        if (fill) {
            auto brush = SelectObject(dc, GetStockObject(DC_BRUSH));
            SetDCBrushColor(dc, color(v));
            Polygon(dc, points.data(), count);
            SelectObject(dc, brush);
        } else
            Polyline(dc, points.data(), count);
        SelectObject(dc, previous);
        DeleteObject(pen);
    }
    void text(int x, int y, int size, int v, const char *str, bool bold, bool centre) override {
        HFONT font = CreateFontA(-size, 0, 0, 0, bold ? 600 : 400, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
        auto old = SelectObject(dc, font);
        SetTextColor(dc, color(v));
        SetTextAlign(dc, centre ? TA_CENTER : TA_LEFT);
        TextOutA(dc, x, y, str, int(std::strlen(str)));
        SelectObject(dc, old);
        DeleteObject(font);
    }
};
} // namespace dcine
