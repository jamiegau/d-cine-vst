// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "Hud.h"
#include "Scope.h"
namespace cinema {
// The host may split the image into independent bands. Only the final reduction
// draws the panel, so its numbers always describe the complete frame.
struct Serial {
    template <class Worker> void operator()(Worker &work) const { work(0, 1); }
};
template <class Abort, class Schedule = Serial>
Stats processFrame(Image src, Image dst, const int *area, Decoder decode, Limits l, int profile,
                   int view, Abort abortRender, Schedule schedule = {}, MapBuilder *map = nullptr) {
    Stats stats{l};
    float w = decode.input <= XYZPQ     ? float(encode(65))
              : decode.input == Gamma26 ? 1.f
                                        : float(65 / decode.white);
    auto &b = dst.bounds;
    std::array<Stats, 16> bands{};
    auto work = [&](unsigned index, unsigned count) {
        auto &part = bands[index];
        part = Stats{l};
        int height = b[3] - b[1];
        auto boundary = [&](unsigned i) {
            return b[1] + (map ? (height * (rows * int(i) / int(count)) + rows - 1) / rows
                               : height * int(i) / int(count));
        };
        int start = boundary(index), end = boundary(index + 1);
        for (int y = start; y < end; y++) {
            if ((y & 63) == 0 && abortRender())
                return;
            for (int x = b[0]; x < b[2]; x++) {
                const float empty[4]{};
                auto *p = src.contains(x, y) ? src.pixel(x, y) : empty;
                float Y = 0;
                bool invalid = false;
                if (view != 4 || map) {
                    Y = decode.luminance(p);
                    invalid = decode.invalid(p);
                    part.push(Y, invalid);
                    if (map)
                        map->add((x - b[0]) * columns / (b[2] - b[0]), (y - b[1]) * rows / height, Y, l);
                }
                if (x < area[0] || y < area[1] || x >= area[2] || y >= area[3])
                    continue;
                float *out = dst.pixel(x, y);
                if (out != p)
                    std::copy_n(p, 4, out);
                if (view == 0 || view == 4)
                    continue;
                auto mark = [&](float r, float g, float blue) {
                    out[0] = r * w;
                    out[1] = g * w;
                    out[2] = blue * w;
                };
                if (invalid)
                    mark(1, 0, 1);
                else if (Y > l.peak * 1.0001)
                    mark(1, .12, .12);
                else if (Y > 0 && Y < l.black * .9999)
                    mark(.12, .32, 1);
                else if (view == 2) {
                    if (Y > l.diffuse)
                        mark(1, .74, .16);
                    else if (Y > l.black * 4)
                        mark(.18, .7, .62);
                    else
                        mark(.1, .14, .17);
                }
            }
        }
    };
    schedule(work);
    for (auto &part : bands)
        stats.merge(part);
    if (view < 3 && stats.n && !abortRender()) {
        int scale = std::max(1, std::min((b[2] - b[0]) / 640, (b[3] - b[1]) / 320));
        const char *label = "CUSTOM";
        if (profile >= 0 && profile < 4) {
            auto p = profiles[profile];
            if (l.peak == p.peak && l.average == p.average && l.black == p.black &&
                l.diffuse == p.diffuse && l.highlights == p.highlights)
                label = names[profile];
        }
        Hud{dst, area, scale}.draw(stats, label, w);
    }
    return stats;
}
} // namespace cinema
