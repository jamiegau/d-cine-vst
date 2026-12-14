// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace cinema {
struct Limits {
    double peak, average, black, diffuse, highlights;
};
constexpr Limits profiles[] = {{300, 48, .001, 33, 15},
                               {299.64, 299.64, .005, 100.1, 0},
                               {48, 48, .024, 48, 0},
                               {108, 108, .005, 48, 0}};
constexpr const char *names[] = {"LIGHTSTEERING EST.", "DCI HDR LED", "SDR CINEMA", "108 NIT HDR"};
enum Encoding { Rec2020PQ, P3PQ, XYZPQ, Linear2020, LinearP3, Gamma26 };
inline double decode(double code) {
    double u = std::pow(code, 32. / 2523);
    return 10000 *
           std::pow(std::max(0., u - 3424. / 4096) / (2413. / 128 - 2392. / 128 * u), 16384. / 2610);
}
inline double encode(double nits) {
    double u = std::pow(nits / 10000, 2610. / 16384);
    return std::pow((3424. / 4096 + 2413. / 128 * u) / (1 + 2392. / 128 * u), 2523. / 32);
}
struct Decoder {
    int input;
    double white;
    static const float *pqTable() {
        static const auto lut = []() {
            std::array<float, 65537> t{};
            for (int i = 0; i <= 65536; i++)
                t[i] = float(decode(i / 65536.));
            return t;
        }();
        return lut.data();
    }
    static float pq(float v, const float *lut) {
        float x = std::clamp(v, 0.f, 1.f) * 65536;
        int i = std::min(65535, int(x));
        return lut[i] + (x - i) * (lut[i + 1] - lut[i]);
    }
    float luminance(const float *p) const { return luminance(p, input <= XYZPQ ? pqTable() : nullptr); }
    float luminance(const float *p, const float *lut) const {
        if (!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2]))
            return 0;
        if (input == XYZPQ)
            return pq(p[1], lut);
        auto channel = [&](float x) {
            if (input <= P3PQ)
                return pq(x, lut);
            if (input == Gamma26)
                return 48.f * std::pow(std::max(0.f, x), 2.6f);
            return float(white) * x;
        };
        float r = channel(p[0]), g = channel(p[1]), b = channel(p[2]);
        return std::max(0.f, (input == Rec2020PQ || input == Linear2020)
                                 ? .2627f * r + .678f * g + .0593f * b
                                 : .228975f * r + .691739f * g + .079286f * b);
    }
    bool invalid(const float *p) const {
        for (int i = 0; i < 3; i++)
            if (!std::isfinite(p[i]) || p[i] < 0 || (input <= XYZPQ && p[i] > 1))
                return true;
        return false;
    }
};
struct Stats {
    Limits limits;
    double sum = 0, extra = 0, maximum = 0;
    uint64_t n = 0, hot = 0, dark = 0, bad = 0;
    void merge(const Stats &other) {
        sum += other.sum;
        extra += other.extra;
        maximum = std::max(maximum, other.maximum);
        n += other.n;
        hot += other.hot;
        dark += other.dark;
        bad += other.bad;
    }
    void push(double y, bool invalid = false) {
        ++n;
        sum += y;
        extra += std::max(0., y - limits.diffuse);
        maximum = std::max(maximum, y);
        hot += y > limits.peak * 1.0001;
        dark += y > 0 && y < limits.black * .9999;
        bad += invalid;
    }
    double average() const { return sum / n; }
    double highlights() const { return extra / n; }
    double ratio() const {
        return std::max({maximum / limits.peak, average() / limits.average,
                         limits.highlights > 0 ? highlights() / limits.highlights : 0.});
    }
    double safeTrim() const { return -std::log2(std::max(1., ratio())); }
};
} // namespace cinema
