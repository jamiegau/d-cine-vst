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

// Check every window against an independent sum of non-overlapping reference
// energies. Cross the two-minute ring boundary and then roll into silence.
static void windows() {
    using dcine::History;
    History graph;
    dcine::Meter meter(&graph);
    dcine::Weight reference;
    constexpr int rate = 44100, frames = rate / 20, ticks = 125 * 20;
    constexpr int lengths[] = {8, 20, 40, 60, 200, 600, 1200, 2400};
    std::array<double, ticks + 1> energy{};
    std::array<float, History::capacity> view{};
    meter.prepare(rate);
    reference.prepare(rate);
    double maxMomentary = -120;
    for (int t = 0; t < ticks; ++t) {
        double slice = 0;
        for (int i = 0; i < frames; ++i) {
            float x =
                t < 2402 ? float(.005 * (1 + t % 17) * std::sin(2 * 3.141592653589793 * 2000 * i / rate))
                         : 0;
            double y = reference.push(x);
            slice += y * y;
            meter.push(&x, 1);
        }
        energy[t + 1] = energy[t] + slice;
        CHECK(std::abs(meter.instant - dcine::Meter::level(slice / frames)) < 1e-6);
        if (t == 2403) {
            // Two silent slices clear the filter tail while both longer meters still show signal.
            CHECK(meter.instant == -120 && meter.rolling[0] > 0 &&
                  meter.rolling[History::defaultWindow] > 0);
        }
        for (int w = 0; w < 8; ++w) {
            const int length = lengths[w];
            double sum = energy[t + 1] - energy[std::max(0, t + 1 - length)];
            auto expected = dcine::Meter::level(sum / (std::min(t + 1, length) * frames));
            // WLM LM1 shows the same Short and Long Term until this window fills.
            if (t + 1 <= length)
                CHECK(std::abs(meter.rolling[w] - meter.integrated()) < 1e-6);
            CHECK(std::abs(meter.rolling[w] - expected) < 1e-5);
            if (!w)
                maxMomentary = std::max(maxMomentary, expected);
            if (t % 61 == 0 || t == ticks - 1) {
                int n = graph.read(view, w);
                CHECK(n == std::min(t + 1, History::capacity));
                CHECK(std::abs(view[n - 1] - expected) < 1e-4);
            }
        }
        CHECK(std::abs(meter.maxMomentary - maxMomentary) < 1e-5);
        CHECK(std::abs(meter.integrated() - dcine::Meter::level(energy[t + 1] / ((t + 1) * frames))) <
              1e-6);
    }
    meter.reset();
    CHECK(meter.instant == -120 && meter.maxMomentary == -120);
    for (int w = 0; w < 8; ++w)
        CHECK(meter.rolling[w] == -120 && graph.read(view, w) == 0);
}
int main() {
    windows();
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
        auto before = meter.rolling[dcine::History::oneSecond];
        bool low = (tick / 20) % 2;
        for (int i = 0; i < frames; ++i) {
            float sample = wave[i % 24] * (low ? .1f : 1.f);
            meter.push(&sample, 1);
        }
        CHECK(graph.published.load() == uint64_t(tick + 1));
        if (tick >= 20)
            CHECK(low ? meter.rolling[dcine::History::oneSecond] < before
                      : meter.rolling[dcine::History::oneSecond] > before);
        if ((tick + 1) % 20 == 0)
            CHECK(std::abs(meter.rolling[dcine::History::oneSecond] - expected[low]) < .001);
        if (tick % 37 == 0 || tick == ticks - 1) {
            int n = graph.read(view, dcine::History::oneSecond);
            CHECK(n == std::min(tick + 1, 600));
            CHECK(std::abs(view[n - 1] - meter.rolling[dcine::History::oneSecond]) < .0001);
            if (n == 600 && (tick + 1) % 20 == 0) {
                for (int i = 19; i < n; i += 20)
                    CHECK(std::abs(view[i] - expected[((tick - 599 + i) / 20) % 2]) < .001);
            }
        }
    }
    std::printf("%d seconds, %d consecutive updates, 600 history points, integrated %.4f dB, final "
                "second %.4f dB\n",
                duration, ticks, meter.integrated(), meter.rolling[dcine::History::oneSecond]);
    CHECK(meter.seconds() == duration && std::abs(meter.integrated() - 82.05) < .1);
    meter.reset();
    CHECK(graph.read(view, dcine::History::oneSecond) == 0 &&
          meter.rolling[dcine::History::oneSecond] == -120 && meter.count == 0);
}
