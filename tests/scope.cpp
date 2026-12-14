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
    // Match the full-frame path to the generic clipped render. Use odd
    // dimensions, non-uniform PQ and a single hot pixel to catch subsampling.
    for (size_t i = 0; i < a.size(); ++i)
        a[i] = float((i * 37) % 1000) / 2000;
    a[4 * (w * h - 2) + 1] = .95f;
    a[0] = -0.1f;
    Decoder pq{Rec2020PQ, 100};
    map = std::make_unique<MapBuilder>();
    other = std::make_unique<MapBuilder>();
    auto fast = processFrame(src, dst, src.bounds, pq, l, 0, 4, [] { return false; }, bands, map.get());
    EXPECT(a == b && fast.hot == 1 && fast.bad == 1);
    int crop[4] = {1, 0, w, h};
    auto ref = processFrame(src, dst, crop, pq, l, 0, 4, [] { return false; }, Serial{}, other.get());
    EXPECT(ref.n == fast.n && ref.maximum == fast.maximum && ref.bad == fast.bad);
    EXPECT(std::abs(ref.average() - fast.average()) < 1e-8);
    EXPECT(std::abs(ref.highlights() - fast.highlights()) < 1e-8);
    EXPECT(*map->finish(l) == *other->finish(l));
    auto feed = std::make_shared<Feed>();
    ScopeView view(feed);
    auto record = [&](Sample sample) {
        sample.request = feed->begin(sample.frame);
        feed->publish(std::move(sample));
    };
    Sample s{13, 24, w, h, Linear2020, 0, 100, stats, tiles};
    record(s);
    s.frame = 11;
    s.stats = Stats{l};
    s.stats.push(20, false);
    record(s);
    EXPECT(view.refresh() && view.history.samples.size() == 2 && view.history.over == 1);
    EXPECT(view.history.ranked[0].rbegin()->second == 13);
    view.step(1);
    EXPECT(view.cursor == 13 && !view.live);
    s.frame = 13;
    record(s);
    view.refresh();
    EXPECT(view.history.over == 0 && view.history.samples.size() == 2);
    EXPECT(view.history.ranked[0].rbegin()->first == 20);
    // Review stays pinned until Live is pressed.
    feed->active = true;
    feed->locate(11, Range{0, 999});
    std::optional<FrameNo> host = 12;
    feed->readClock = [&] { return host; };
    auto seek = [&](FrameNo frame) {
        host = frame;
        feed->pollClock();
        view.refresh();
    };
    seek(12);
    EXPECT(view.cursor == 13 && !view.live);
    view.down(238, 20);
    EXPECT(view.cursor == 12 && !view.history.samples.count(12));
    view.viewport(24);
    EXPECT(view.first == 0 && view.last == 999);
    for (auto f : {13, 12, 11, 650, 438, 11}) {
        seek(f);
        EXPECT(view.cursor == f && view.history.samples.size() == 2);
    }
    view.zoom = 2;
    seek(400);
    view.viewport(24);
    EXPECT(view.first == 341 && view.last == 460);
    seek(999);
    view.viewport(24);
    EXPECT(view.first == 880 && view.last == 999);
    seek(11);
    view.viewport(24);
    EXPECT(view.first == 0 && view.last == 119);
    // Revisit 13 twice. The older result arrives late and must not win.
    auto stale = s;
    stale.request = feed->begin(13);
    stale.stats.push(330);
    s.stats = Stats{l};
    s.stats.push(42);
    record(s);
    feed->publish(stale);
    view.refresh();
    EXPECT(view.cursor == 11 && view.history.over == 0);
    EXPECT(view.history.samples.at(11).value(0) == 20 && view.history.samples.at(13).value(0) == 42);
    EXPECT(view.history.ranked[0].size() == 2 && view.history.ranked[0].rbegin()->first == 42);
    // A host can supply source-relative bounds alongside absolute render frames.
    feed->locate(11, Range{0, 9});
    view.refresh();
    EXPECT(view.extent().first == 11 && view.extent().last == 13);
    // No timeline suite: preserve request order even with reversed completions.
    host.reset();
    feed->pollClock();
    s.frame = 100;
    s.request = feed->begin(100);
    // Rendering has started, but there is no measurement for 100 yet.
    view.refresh();
    EXPECT(view.cursor == 11 && view.history.samples.count(view.cursor));
    stale.frame = 99;
    stale.request = feed->begin(99);
    feed->publish(stale);
    feed->publish(s);
    view.refresh();
    EXPECT(view.cursor == 99 && !view.position.fromHost && view.history.over == 1);
    feed->seek(11);
    ScopeView reopened(feed);
    EXPECT(reopened.cursor == 11 && reopened.history.samples.size() == 4);
    EXPECT(reopened.history.samples.at(13).value(0) == 42);
    // Clear must also invalidate renders that are still running.
    s.request = feed->begin(s.frame);
    view.down(690, 20);
    feed->publish(s);
    view.refresh();
    EXPECT(view.history.samples.empty());
    // More than the old pending limit without a UI refresh. No silent holes.
    for (int i = 1500; i >= 1; --i) {
        s.frame = i;
        record(s);
    }
    view.refresh();
    EXPECT(view.cursor == 1 && view.history.samples.size() == 1500);
    EXPECT(view.history.maps.size() == 1200 && !view.history.samples.at(1500).map);
    EXPECT(view.history.samples.at(1).map && view.history.samples.at(1500).value(0) == 42);
    stale.request = feed->begin(99);
    s.stats.limits = profiles[1];
    record(s);
    view.refresh();
    feed->publish(stale);
    view.refresh();
    EXPECT(view.history.samples.size() == 1 && view.live && view.history.samples.count(1));
    // Navigation must never be triggered by a render, a host-clock update,
    // a zoom change or a local review gesture with LINK off.
    std::vector<FrameNo> requests;
    std::optional<bool> reply;
    view.startSeek = [&](FrameNo f, int) {
        requests.push_back(f);
        return true;
    };
    view.pollSeek = [&] { return reply; };
    view.first = 1;
    view.last = 101;
    view.right = view.left + 100;
    view.rowHeight = 200;
    view.down(view.left + 5, 120);
    view.refresh();
    EXPECT(requests == std::vector<FrameNo>{6});
    view.move(view.left + 10);
    view.refresh();
    view.move(view.left + 30);
    view.drag = false;
    reply = true;
    view.refresh();
    EXPECT(requests.size() == 2 && requests.back() == 31 && view.cursor == 31);
    view.refresh();
    view.refresh();
    EXPECT(view.live && view.cursor == 31 && requests.size() == 2);
    view.down(771, 26);
    view.down(view.left + 50, 301);
    view.drag = false;
    view.refresh();
    EXPECT(!view.linked && !view.live && view.cursor == 51 && requests.size() == 2);
    view.down(771, 26);
    view.down(88, 250);
    view.refresh();
    EXPECT(requests.size() == 3 && requests.back() == 1);
    reply = false;
    view.refresh();
    EXPECT(view.failed && !view.live && view.cursor == 1);
    view.down(237, 22);
    view.refresh();
    EXPECT(!view.failed && view.live && requests.size() == 3);
    view.step(-1);
    view.refresh();
    EXPECT(requests.size() == 4 && requests.back() == 1);
    view.refresh();
    int links = 0;
    view.openWebsite = [&] { ++links; };
    view.down(view.panelWidth - 50, 25);
    EXPECT(view.help);
    view.down(690, 20); // Modal Help blocks Clear, step and graph activation.
    view.step(1);
    view.down(view.left + 9, 100);
    EXPECT(view.help && !view.drag && !view.history.samples.empty() && !view.pendingSeek);
    view.down(view.panelWidth - 180, 25);
    EXPECT(links == 1);
    view.down(view.panelWidth - 50, 25);
    EXPECT(!view.help);
    feed->showHelp = true;
    EXPECT(view.refresh() && view.help);
    view.setHelp(false);
    view.down(690, 20);
    EXPECT(view.history.samples.empty());
}
