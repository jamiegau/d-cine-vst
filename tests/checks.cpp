// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "cinema-light-budget/Render.h"
#include "loudness-meter/LeqM.h"
#include "stereo-upmix/Upmix.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                                 \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
constexpr double pi = 3.141592653589793;
void meter() {
    dcine::Meter m;
    double table[][2] = {{31, -35.5},   {63, -29.5},   {100, -25.4},   {200, -19.4},   {400, -13.4},
                         {800, -7.5},   {1000, -5.6},  {2000, 0},      {3150, 3.4},    {4000, 4.9},
                         {5000, 6.1},   {6300, 6.6},   {7100, 6.4},    {8000, 5.8},    {9000, 4.5},
                         {10000, 2.5},  {12500, -5.6}, {14000, -10.9}, {16000, -17.3}, {20000, -27.8},
                         {31500, -48.3}};
    double maximum = 0;
    for (int rate : {44100, 48000, 88200, 96000, 176400, 192000}) {
        m.prepare(rate);
        for (auto &point : table) {
            if (point[0] >= rate * .5)
                continue;
            m.reset();
            for (int i = 0; i < rate * 2; i++) {
                float v = float(.1 * std::sin(2 * pi * point[0] * i / rate));
                m.push(&v, 1);
            }
            double error = std::abs(m.rolling[dcine::History::oneSecond] - 85 - point[1]);
            maximum = std::max(maximum, error);
            CHECK(error < (point[0] == 6300 ? .0001 : .2));
        }
    }
    std::printf("Maximum steady-state tone error %.4f dB\n", maximum);
    m.prepare(48000);
    auto measure = [&](int channel) {
        m.reset();
        for (int i = 0; i < 48000; i++) {
            float f[8]{};
            f[channel] = .1f * std::sin(2 * pi * 2000 * i / 48000);
            m.push(f, 8);
        }
        return m.integrated();
    };
    double front = measure(0);
    CHECK(std::abs(measure(3) - front - 10) < 1e-6);
    CHECK(std::abs(measure(7) - front + 3) < 1e-6);
    measure(0);
    float zeros[8]{};
    for (int i = 0; i < 48000; i++)
        m.push(zeros, 8);
    CHECK(std::abs(m.integrated() - front + 3.01) < .01);
    m.reset();
    CHECK(m.seconds() == 0 && m.integrated() < 0);
}
void upmix() {
    dcine::Upmix u;
    dcine::Mix m;
    for (int sr : {44100, 48000, 96000, 192000}) {
        u.prepare(sr);
        for (int mode = 0; mode < 4; mode++) {
            u.reset();
            double centre = 0, front = 0, rear = 0;
            for (int i = 0; i < sr / 2; i++) {
                float x = .2 * std::sin(2 * pi * 1250 * i / sr), y = mode == 0 ? x : mode == 1 ? 0 : -x;
                m.bypass = mode == 3;
                auto out = u.push({x, y, 0, 0, 0, 0}, m);
                float delayed =
                    i < u.latency() ? 0 : .2 * std::sin(2 * pi * 1250 * (i - u.latency()) / sr);
                CHECK(std::abs(out[0] + out[2] * .707106781 - delayed) < 1e-6);
                CHECK(out[3] == 0);
                if (i < sr / 4)
                    continue;
                centre += out[2] * out[2];
                front += out[0] * out[0];
                rear += out[4] * out[4];
            }
            CHECK(u.voice() < .01f); // steady 1250 Hz tone
            if (mode == 0)
                CHECK(u.extracted() > .99f);
            if (mode == 1 || mode == 2)
                CHECK(u.extracted() < .001f);
            if (mode == 0)
                CHECK(centre > 10 && front < 1e-4 && rear < 1e-5);
            else
                CHECK(centre < 1e-5 && front > 10);
            if (mode == 2)
                CHECK(rear > .01);
            else
                CHECK(rear < 1e-5);
        }
    }
    u.prepare(48000);
    m.bypass = false;
    // A centred signal with changing spectral shape and high harmonics.
    for (int i = 0; i < 96000; ++i) {
        double t = 2 * pi * i / 48000;
        float v = .1f * (std::sin(190 * t) + std::sin((i / 4096 % 2 ? 800 : 2250) * t) +
                         .6 * std::sin(3100 * t));
        u.push({v, v}, m);
    }
    CHECK(u.extracted() > .99f && u.voice() > .15f && u.voice() <= u.extracted());
    u.reset();
    CHECK(u.extracted() == 0 && u.voice() == 0);
    m.bass = 1;
    std::mt19937 rng(45);
    std::uniform_real_distribution<float> noise(-.25, .25);
    for (int preset = 0; preset < 5; preset++) {
        m.preset = preset;
        double sub = 0;
        for (int i = 0; i < 48000; i++) {
            float bass = .1 * std::sin(2 * pi * 36 * i / 48000);
            auto v = u.push({bass + noise(rng), bass + noise(rng)}, m);
            for (auto a : v)
                CHECK(std::isfinite(a) && std::abs(a) < 2);
            sub += v[3] * v[3];
        }
        CHECK(sub > 1);
    }
}
void budget() {
    using namespace cinema;
    Decoder pq{Rec2020PQ, 100};
    for (double n : {.001, .005, 33., 48., 100.1, 299.6, 300., 1000., 10000.}) {
        float v = float(encode(n)), p[] = {v, v, v};
        CHECK(std::abs(pq.luminance(p) - n) < .0004 * n);
    }
    float white[] = {2524.f / 4095, 2546.f / 4095, 2583.f / 4095};
    Decoder xyz{XYZPQ, 100};
    CHECK(std::abs(xyz.luminance(white) - 299.64) < .01);
    Stats s{profiles[0]}, led{profiles[1]};
    for (int i = 0; i < 100; i++) {
        s.push(i < 10 ? 300 : 0);
        led.push(299.6);
    }
    CHECK(s.average() == 30 && std::abs(s.highlights() - 26.7) < .0001 && s.ratio() > 1);
    CHECK(led.ratio() < 1.0001);
    const int w = 1280, h = 720;
    std::vector<float> src(w * h * 4), dst(src.size(), -1);
    for (int i = 0; i < w * h; ++i) {
        float v = encode(i % w < w / 2 ? .0004 : 345.);
        for (int k = 0; k < 3; k++)
            src[4 * i + k] = v;
        src[4 * i + 3] = 1;
    }
    Image input{src.data(), {0, 0, w, h}, w * 16}, output{dst.data(), {0, 0, w, h}, w * 16};
    auto run = [&](int view) {
        processFrame(input, output, output.bounds, pq, profiles[0], 0, view, [] { return false; });
    };
    run(4);
    CHECK(dst == src);
    run(1);
    CHECK(dst[2] > dst[0] && dst[4 * w - 4] > dst[4 * w - 2]);
    for (int i = 0; i < w * h; i++)
        CHECK(dst[4 * i + 3] == 1);
    auto serial = dst;
    processFrame(
        input, output, output.bounds, pq, profiles[0], 0, 1, [] { return false; },
        [](auto &work) {
            for (int i = 6; i >= 0; i--)
                work(i, 7);
        });
    CHECK(dst == serial);
    auto *file = std::fopen("budget.ppm", "wb");
    CHECK(file);
    std::fprintf(file, "P6\n%d %d\n255\n", w, h);
    for (int j = h - 1; j >= 0; j--)
        for (int i = 0; i < w; i++)
            for (int k = 0; k < 3; k++)
                std::fputc(int(255 * std::clamp(output.pixel(i, j)[k] * 1.9f, 0.f, 1.f)), file);
    std::fclose(file);
    input.data = src.data() + 4 * w * (h - 1);
    input.stride = -w * 16;
    run(4);
    CHECK(dst == src);
}
int main() {
    meter();
    upmix();
    budget();
    std::puts("All checks passed");
}
