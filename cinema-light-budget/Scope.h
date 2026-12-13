// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "Budget.h"
#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <vector>

namespace cinema {
constexpr int columns = 128, rows = 72;
using TileMap = std::array<uint32_t, columns * rows>;
// Split on map-row boundaries. Each cell belongs to just one render worker.
struct MapBuilder {
    struct Cell {
        double sum = 0, excess = 0;
        unsigned n = 0, flags = 0;
    };
    std::array<Cell, columns * rows> cells{};
    void add(int x, int y, double v, Limits l) {
        auto &cell = cells[(rows - 1 - y) * columns + x];
        ++cell.n;
        cell.sum += v;
        cell.excess += std::max(0., v - l.diffuse);
        if (v > l.peak * 1.0001)
            cell.flags |= 1;
        if (v > 0 && v < l.black * .9999)
            cell.flags |= 2;
    }
    std::shared_ptr<TileMap> finish(Limits l) const {
        auto map = std::make_shared<TileMap>();
        auto intensity = [](double v) { return unsigned(255 * std::sqrt(std::clamp(v, 0., 1.)) + .5); };
        for (size_t i = 0; i < cells.size(); i++) {
            auto &c = cells[i];
            if (!c.n)
                continue;
            auto grey = intensity(c.sum / c.n / l.peak);
            auto demand = l.highlights > 0 ? intensity(c.excess / c.n / l.highlights)
                                           : intensity(c.sum / c.n / l.average);
            (*map)[i] = grey | demand << 8 | c.flags << 16;
        }
        return map;
    }
};
struct Sample {
    long long frame = 0;
    double fps = 24;
    int width = 0, height = 0, input = 0, profile = 0;
    double white = 0;
    Stats stats{};
    std::shared_ptr<TileMap> map;
    bool compatible(const Sample &b) const {
        auto a = stats.limits, l = b.stats.limits;
        return fps == b.fps && width == b.width && height == b.height && input == b.input &&
               white == b.white && a.peak == l.peak && a.average == l.average && a.black == l.black &&
               a.diffuse == l.diffuse && a.highlights == l.highlights;
    }
    double value(int i) const {
        return i == 0 ? stats.maximum : i == 1 ? stats.average() : stats.ratio() * 100;
    }
};
struct Feed {
    std::atomic<bool> active{false}, dead{false}, raise{false};
    std::mutex mutex;
    std::deque<Sample> pending;
    void publish(Sample sample) {
        std::lock_guard<std::mutex> lock(mutex);
        if (pending.size() >= 128)
            pending.pop_front();
        pending.push_back(std::move(sample));
    }
    std::deque<Sample> take() {
        std::deque<Sample> out;
        std::lock_guard<std::mutex> lock(mutex);
        pending.swap(out);
        return out;
    }
};
void openScope(std::shared_ptr<Feed> feed);
} // namespace cinema
