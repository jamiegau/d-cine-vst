// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace dcine {
// One audio-thread writer. A closed or slow editor never stalls measurement.
struct History {
    static constexpr int hz = 20, capacity = 30 * hz;
    // Window lengths in 50 ms slices. Store all traces so changing Short Time
    // immediately recalls the selected history, including when held.
    static constexpr std::array<int, 8> lengths = {8,       hz,      2 * hz,  3 * hz,
                                                   10 * hz, 30 * hz, 60 * hz, 120 * hz};
    static constexpr int windows = int(lengths.size()), defaultWindow = 4, oneSecond = 1;
    static constexpr double defaultTime = double(defaultWindow) / (windows - 1);
    static int window(double v) { return int(std::round(v * (windows - 1))); }
    using Levels = std::array<double, windows>;
    std::array<std::array<std::atomic<float>, capacity>, windows> points{};
    std::atomic<uint64_t> published{0};
    void reset() { published.store(0, std::memory_order_release); }
    void append(const Levels &db) {
        auto index = published.load(std::memory_order_relaxed);
        for (int w = 0; w < windows; ++w)
            points[w][index % capacity].store(float(db[w]), std::memory_order_relaxed);
        published.store(index + 1, std::memory_order_release);
    }
    int read(std::array<float, capacity> &out, int windowIndex) const {
        auto end = published.load(std::memory_order_acquire);
        int n = end < capacity ? int(end) : capacity;
        for (int i = 0; i < n; ++i)
            out[i] = points[windowIndex][(end - n + i) % capacity].load(std::memory_order_relaxed);
        return n;
    }
};
} // namespace dcine
