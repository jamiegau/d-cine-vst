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
    // Resolve delivers full RGBA frames in the common pass-through case.
    // Fetch the PQ table once, never inside the RGB loop. Each worker owns
    // entire map rows and accumulates into private memory until the reduction.
    const float *lut = decode.input <= XYZPQ && (view != 4 || map) ? Decoder::pqTable() : nullptr;
    const bool full = (view == 4 || view == 0) && src.contains(b[0], b[1]) &&
                      src.contains(b[2] - 1, b[3] - 1) && area[0] <= b[0] && area[1] <= b[1] &&
                      area[2] >= b[2] && area[3] >= b[3];
    const int width = b[2] - b[0];
    std::array<int, columns + 1> edges{};
    if (full && map)
        for (int i = 0; i <= columns; ++i)
            edges[i] = (width * i + columns - 1) / columns;
    std::array<Stats, 16> bands{};
    auto work = [&](unsigned index, unsigned count) {
        Stats part{l};
        int height = b[3] - b[1];
        auto boundary = [&](unsigned i) {
            return b[1] + (map ? (height * (rows * int(i) / int(count)) + rows - 1) / rows
                               : height * int(i) / int(count));
        };
        int start = boundary(index), end = boundary(index + 1);
        for (int y = start; y < end; y++) {
            if ((y & 63) == 0 && abortRender())
                return;
            if (full) {
                auto *in = src.pixel(b[0], y);
                auto *out = dst.pixel(b[0], y);
                if (out != in)
                    std::memcpy(out, in, size_t(width) * 4 * sizeof(float));
                if (view == 4 && !map)
                    continue;
                // Group pixels by destination tile to avoid two integer divides
                // per pixel. Still measure every sample, including single hot pixels.
                int row = (y - b[1]) * rows / height;
                for (int c = 0; c < (map ? columns : 1); ++c) {
                    int endX = map ? edges[c + 1] : width;
                    for (int x = edges[c]; x < endX; ++x, in += 4) {
                        float Y = decode.luminance(in, lut);
                        part.push(Y, decode.invalid(in));
                        if (map)
                            map->add(c, row, Y, l);
                    }
                }
                continue;
            }
            for (int x = b[0]; x < b[2]; x++) {
                const float empty[4]{};
                auto *p = src.contains(x, y) ? src.pixel(x, y) : empty;
                float Y = 0;
                bool invalid = false;
                if (view != 4 || map) {
                    Y = decode.luminance(p, lut);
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
        bands[index] = part;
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
