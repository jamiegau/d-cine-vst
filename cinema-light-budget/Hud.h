// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "Budget.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
namespace cinema {
struct Image {
    float *data = nullptr;
    int bounds[4]{}, stride = 0;
    float *pixel(int x, int y) const {
        return reinterpret_cast<float *>(reinterpret_cast<char *>(data) +
                                         std::ptrdiff_t(y - bounds[1]) * stride) +
               4 * (x - bounds[0]);
    }
    bool contains(int x, int y) const {
        return x >= bounds[0] && y >= bounds[1] && x < bounds[2] && y < bounds[3];
    }
};
// Five columns per glyph, least significant bit at the top.
inline const unsigned char *glyph(char c) {
    static constexpr const char *keys = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.-/%+:";
    static constexpr unsigned char font[][5] = {
        {62, 81, 73, 69, 62},   {0, 66, 127, 64, 0},   {98, 81, 73, 73, 70},  {34, 65, 73, 73, 54},
        {24, 20, 18, 127, 16},  {39, 69, 69, 69, 57},  {62, 73, 73, 73, 50},  {1, 113, 9, 5, 3},
        {54, 73, 73, 73, 54},   {38, 73, 73, 73, 62},  {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54},
        {62, 65, 65, 65, 34},   {127, 65, 65, 34, 28}, {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},
        {62, 65, 73, 73, 122},  {127, 8, 8, 8, 127},   {0, 65, 127, 65, 0},   {32, 64, 65, 63, 1},
        {127, 8, 20, 34, 65},   {127, 64, 64, 64, 64}, {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},
        {62, 65, 65, 65, 62},   {127, 9, 9, 9, 6},     {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},
        {38, 73, 73, 73, 50},   {1, 1, 127, 1, 1},     {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},
        {127, 32, 24, 32, 127}, {99, 20, 8, 20, 99},   {7, 8, 112, 8, 7},     {97, 81, 73, 69, 67},
        {0, 96, 96, 0, 0},      {8, 8, 8, 8, 8},       {96, 16, 8, 4, 3},     {99, 19, 8, 100, 99},
        {8, 8, 62, 8, 8},       {0, 54, 54, 0, 0}};
    auto *k = std::strchr(keys, c);
    return k ? font[k - keys] : nullptr;
}
using RGB = std::array<float, 3>;
struct Hud {
    Image dst;
    const int *area;
    int scale;
    void box(int x, int y, int w, int h, RGB rgb) const {
        int x0 = dst.bounds[0] + x * scale, y1 = dst.bounds[3] - y * scale;
        for (int j = std::max(area[1], y1 - h * scale); j < std::min(area[3], y1); j++)
            for (int i = std::max(area[0], x0); i < std::min(area[2], x0 + w * scale); i++)
                if (dst.contains(i, j))
                    std::copy(rgb.begin(), rgb.end(), dst.pixel(i, j));
    }
    void label(int x, int y, const char *s, RGB color) const {
        for (; *s; s++, x += 6)
            if (auto *bits = glyph(*s))
                for (int i = 0; i < 5; i++)
                    for (int j = 0; j < 7; j++)
                        if (bits[i] & (1 << j))
                            box(x + i, y + j, 1, 1, color);
    }
    void draw(const Stats &a, const char *name, float white) const {
        RGB ink{white, white, white}, dim{.69f * white, .75f * white, .78f * white},
            ok{.23f * white, .96f * white, .8f * white}, hot{white, .32f * white, .18f * white},
            warn{white, .78f * white, .24f * white};
        char buf[100];
        bool over = a.ratio() > 1.0001;
        box(9, 9, 292, 127, {.13f * white, .17f * white, .21f * white});
        box(9, 9, 2, 127, over ? hot : ok);
        label(18, 17, name, ink);
        label(195, 17,
              over    ? "OVER BUDGET"
              : a.bad ? "CHECK INPUT"
                      : "WITHIN LIMITS",
              over    ? hot
              : a.bad ? warn
                      : ok);
        auto row = [&](int y, const char *tag, double v, double limit) {
            auto col = v > limit * 1.0001 ? hot : v > limit * .9 ? warn : ok;
            label(18, y, tag, dim);
            std::snprintf(buf, sizeof(buf), "%6.1f / %5.1f", v, limit);
            label(87, y, buf, ink);
            box(195, y, 95, 7, {.32f * white, .37f * white, .42f * white});
            box(195, y, int(std::min(1., v / limit) * 95 + .5), 7, col);
        };
        row(34, "PEAK NITS", a.maximum, a.limits.peak);
        row(50, "MEAN NITS", a.average(), a.limits.average);
        if (a.limits.highlights > 0)
            row(66, "HIGHLIGHTS", a.highlights(), a.limits.highlights);
        else {
            std::snprintf(buf, sizeof(buf), "ACTIVE BLACK FLOOR   %.3f NITS", a.limits.black);
            label(18, 66, buf, dim);
        }
        std::snprintf(buf, sizeof(buf), "OVER %6.2f%%   BELOW FLOOR %6.2f%%", 100. * a.hot / a.n,
                      100. * a.dark / a.n);
        label(18, 85, buf, ink);
        std::snprintf(buf, sizeof(buf), "INPUT ERR %5.2f%%   SAFE TRIM %+.2f STOPS", 100. * a.bad / a.n,
                      over ? a.safeTrim() : 0.);
        label(18, 102, buf, a.bad ? warn : dim);
        label(18, 119, "D-CINE  /  FRAME QC     BYPASS FOR DELIVERY", dim);
    }
};
} // namespace cinema
