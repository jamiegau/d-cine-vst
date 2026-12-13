// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "cinema-light-budget/Render.h"
#include "cinema-light-budget/ScopeView.h"
#include <cstdlib>
#include <iostream>
using namespace cinema;
#define EXPECT(x)                                                                                       \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::cerr << "Scope check failed at " << __LINE__ << std::endl;                             \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
int main() {
    EXPECT(timeLabel(86841, 24) == "01:00:18:09");
    EXPECT(timeLabel(90000, 25) == "01:00:00:00");
    int w = 257, h = 173;
    std::vector<float> a(w * h * 4, 0), b(a.size(), -1);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float v = y == 0 ? .000001f : y == h - 1 ? 4.f : .48f;
            std::fill_n(a.data() + 4 * (y * w + x), 3, v);
        }
    Image src{a.data(), {0, 0, w, h}, w * 16}, dst{b.data(), {0, 0, w, h}, w * 16};
    auto map = std::make_unique<MapBuilder>();
    auto bands = [](auto &fn) {
        for (int i = 0; i < 11; i++)
            fn(i, 11);
    };
    auto l = profiles[0];
    auto stats = processFrame(
        src, dst, src.bounds, Decoder{Linear2020, 100}, l, 0, 4, [] { return false; }, bands, map.get());
    EXPECT(a == b);
    EXPECT(stats.n == w * h && stats.hot == w && stats.dark == w);
    auto tiles = map->finish(l);
    EXPECT((tiles->front() & 65536) && (tiles->back() & 131072));
    auto other = std::make_unique<MapBuilder>();
    processFrame(
        src, dst, src.bounds, Decoder{Linear2020, 100}, l, 0, 4, [] { return false; }, Serial{},
        other.get());
    EXPECT(*tiles == *other->finish(l));
    auto feed = std::make_shared<Feed>();
    ScopeView view(feed);
    Sample s{13, 24, w, h, Linear2020, 0, 100, stats, tiles};
    feed->publish(s);
    s.frame = 11;
    s.stats = Stats{l};
    s.stats.push(20, false);
    feed->publish(s);
    EXPECT(view.refresh() && view.history.samples.size() == 2 && view.history.over == 1);
    EXPECT(view.history.ranked[0].rbegin()->second == 13);
    view.step(1);
    EXPECT(view.cursor == 13 && !view.live);
    s.frame = 13;
    feed->publish(s);
    view.refresh();
    EXPECT(view.history.over == 0 && view.history.samples.size() == 2);
    EXPECT(view.history.ranked[0].rbegin()->first == 20);
    s.stats.limits = profiles[1];
    feed->publish(s);
    view.refresh();
    EXPECT(view.history.samples.size() == 1 && view.live);
    view.down(690, 20);
    EXPECT(view.history.samples.empty());
}
