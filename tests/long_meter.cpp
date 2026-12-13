// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "loudness-meter/LeqM.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                                 \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)

int main() {
    dcine::History graph;
    dcine::Meter meter(&graph);
    constexpr int rate = 48000, frames = rate / dcine::History::hz;
    meter.prepare(rate);
    // Repeated 2 kHz sine. Switch level every second so the 1 s rolling
    // measurement should continue to change on every tick, even at the end.
    float wave[24];
    for (int i = 0; i < 24; ++i)
        wave[i] = .1f * std::sin(2 * 3.141592653589793 * i / 24);
    // Independent contiguous one-second sums, preserving filter tails at level changes.
    dcine::Weight reference;
    reference.prepare(rate);
    double expected[2]{};
    for (int block = 0; block < 2; ++block) {
        double sum = 0;
        for (int i = 0; i < rate; ++i) {
            double y = reference.push(wave[i % 24] * (block ? .1f : 1.f));
            sum += y * y;
        }
        expected[block] = dcine::Meter::level(sum / rate);
    }
    std::array<float, dcine::History::capacity> view{};
    int duration = std::getenv("DCINE_LONG_TEST") ? 3600 : 65;
    int ticks = duration * dcine::History::hz;
    for (int tick = 0; tick < ticks; ++tick) {
        auto before = meter.last;
        bool low = (tick / 20) % 2;
        for (int i = 0; i < frames; ++i) {
            float sample = wave[i % 24] * (low ? .1f : 1.f);
            meter.push(&sample, 1);
        }
        CHECK(graph.published.load() == uint64_t(tick + 1));
        if (tick >= 20)
            CHECK(low ? meter.last < before : meter.last > before);
        if ((tick + 1) % 20 == 0)
            CHECK(std::abs(meter.last - expected[low]) < .001);
        if (tick % 37 == 0 || tick == ticks - 1) {
            int n = graph.read(view);
            CHECK(n == std::min(tick + 1, 600));
            CHECK(std::abs(view[n - 1] - meter.last) < .0001);
            if (n == 600 && (tick + 1) % 20 == 0) {
                for (int i = 19; i < n; i += 20)
                    CHECK(std::abs(view[i] - expected[((tick - 599 + i) / 20) % 2]) < .001);
            }
        }
    }
    std::printf("%d seconds, %d consecutive updates, 600 history points, integrated %.4f dB, final "
                "second %.4f dB\n",
                duration, ticks, meter.integrated(), meter.last);
    CHECK(meter.seconds() == duration && std::abs(meter.integrated() - 82.05) < .1);
    meter.reset();
    CHECK(graph.read(view) == 0 && meter.last == -120 && meter.count == 0);
}
