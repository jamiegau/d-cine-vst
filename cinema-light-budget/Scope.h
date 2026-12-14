// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "Budget.h"
#include <atomic>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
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
using FrameNo = long long;
struct Range {
    FrameNo first, last;
    bool contains(FrameNo f) const { return first <= f && f <= last; }
};
struct Sample {
    long long frame = 0;
    double fps = 24;
    int width = 0, height = 0, input = 0, profile = 0;
    double white = 0;
    Stats stats{};
    std::shared_ptr<TileMap> map;
    uint64_t request = 0;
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
// The effect owns the timeline. Only its scope UI touches this index.
struct History {
    static constexpr size_t capacity = 250000, mapCapacity = 1200;
    std::map<FrameNo, Sample> samples;
    std::set<std::pair<double, FrameNo>> ranked[3];
    std::set<std::pair<uint64_t, FrameNo>> age, maps;
    size_t over = 0;
    uint64_t generation = 0;
    void remove(FrameNo f) {
        auto it = samples.find(f);
        if (it == samples.end())
            return;
        const auto &s = it->second;
        for (int i = 0; i < 3; i++)
            ranked[i].erase({s.value(i), f});
        over -= s.stats.ratio() > 1.0001;
        age.erase({s.request, f});
        maps.erase({s.request, f});
        samples.erase(it);
    }
    bool add(Sample s) {
        const auto f = s.frame;
        if (s.request < generation)
            return false;
        if (!samples.empty() && !samples.begin()->second.compatible(s)) {
            // A straggler from the previous setup must not wipe a newer pass.
            if (s.request < age.rbegin()->first)
                return false;
            *this = History{};
            generation = s.request;
        }
        auto old = samples.find(f);
        if (old != samples.end() && old->second.request >= s.request)
            return false;
        remove(f);
        for (int i = 0; i < 3; i++)
            ranked[i].insert({s.value(i), f});
        age.insert({s.request, f});
        if (s.map)
            maps.insert({s.request, f});
        over += s.stats.ratio() > 1.0001;
        samples.emplace(f, std::move(s));
        // Evict by use, never by position: reverse playback must work at capacity.
        if (samples.size() > capacity)
            remove(age.begin()->second);
        if (maps.size() > mapCapacity) {
            samples.at(maps.begin()->second).map.reset();
            maps.erase(maps.begin());
        }
        return true;
    }
};

struct Feed {
    std::atomic<bool> active{false}, dead{false}, raise{false}, showHelp{false};
    History history;
    std::mutex mutex;
    std::deque<Sample> pending;
    uint64_t serial = 0, clearedThrough = 0;
    // Position and coverage are deliberately independent of render completion.
    struct Position {
        FrameNo frame = 0;
        std::optional<Range> bounds;
        bool fromHost = false;
    };
    std::optional<Range> range;
    std::optional<FrameNo> playhead;
    FrameNo fallback = 0;
    uint64_t shownThrough = 0;
    std::recursive_mutex lifetime;
    std::function<std::optional<FrameNo>()> readClock;
    std::function<void()> stopClock;

    // Called on the host UI thread, never by a worker rendering a frame.
    void pollClock() {
        std::lock_guard<std::recursive_mutex> guard(lifetime);
        if (dead || !active)
            return;
        auto now = readClock ? readClock() : std::optional<FrameNo>{};
        std::lock_guard<std::mutex> lock(mutex);
        playhead = now;
    }
    void disconnect() {
        std::lock_guard<std::recursive_mutex> guard(lifetime);
        dead = true;
        if (stopClock)
            stopClock();
    }
    void seek(FrameNo f) {
        std::lock_guard<std::mutex> lock(mutex);
        fallback = f;
        shownThrough = serial;
    }
    void locate(FrameNo f, std::optional<Range> bounds = {}) {
        std::lock_guard<std::mutex> lock(mutex);
        fallback = f;
        shownThrough = serial;
        range = bounds;
        playhead.reset();
    }
    uint64_t begin(FrameNo) {
        std::lock_guard<std::mutex> lock(mutex);
        return ++serial;
    }
    void publish(Sample sample) {
        std::lock_guard<std::mutex> lock(mutex);
        if (sample.request <= clearedThrough)
            return;
        // Without a host clock, the most recently requested frame may still
        // be rendering. Advance to a completed measurement, never to a hole.
        // A late completion cannot undo a newer result or an explicit seek.
        if (sample.request > shownThrough) {
            fallback = sample.frame;
            shownThrough = sample.request;
        }
        // Keep scalar results even if drawing stalls during a fast render.
        if (pending.size() >= History::capacity)
            pending.pop_front();
        if (pending.size() >= History::mapCapacity)
            pending[pending.size() - History::mapCapacity].map.reset();
        pending.push_back(std::move(sample));
    }
    std::deque<Sample> take(Position &result) {
        std::deque<Sample> out;
        std::lock_guard<std::mutex> lock(mutex);
        pending.swap(out);
        result = {playhead.value_or(fallback), range, playhead.has_value()};
        return out;
    }
    void clear() {
        std::lock_guard<std::mutex> lock(mutex);
        clearedThrough = serial;
        pending.clear();
        history = History{};
    }
};
void openScope(std::shared_ptr<Feed> feed);
} // namespace cinema
