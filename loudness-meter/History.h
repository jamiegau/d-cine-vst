// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace dcine {
// One audio-thread writer. A closed or slow editor never stalls measurement.
struct History {
    static constexpr int hz = 20, capacity = 30 * hz;
    std::array<std::atomic<float>, capacity> points{};
    std::atomic<uint64_t> published{0};
    void reset() { published.store(0, std::memory_order_release); }
    void append(float db) {
        auto index = published.load(std::memory_order_relaxed);
        points[index % capacity].store(db, std::memory_order_relaxed);
        published.store(index + 1, std::memory_order_release);
    }
    int read(std::array<float, capacity> &out) const {
        auto end = published.load(std::memory_order_acquire);
        int n = end < capacity ? int(end) : capacity;
        for (int i = 0; i < n; ++i)
            out[i] = points[(end - n + i) % capacity].load(std::memory_order_relaxed);
        return n;
    }
};
} // namespace dcine
