// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "History.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>

namespace dcine {
// Matched-z BS.468 poles. A short symmetric FIR compensates the difference
// between analog and sampled responses, especially near Nyquist.
class Weight {
    static constexpr double pi = 3.141592653589793;
    using C = std::complex<double>;
    static constexpr int radius = 8;
    double a[3]{}, b[3]{}, taps[radius + 1]{};
    double u[3]{}, v[3]{}, history[2 * radius + 1]{};
    double correction(double hz, double sr) const {
        C z = std::polar(1., -2 * pi * hz / sr);
        C digital = 1. - z;
        for (int i = 0; i < 3; ++i)
            digital /= 1. + a[i] * z + b[i] * z * z;
        double f2 = hz * hz;
        double real =
            1 + f2 * (-1.363894795463638e-7 + f2 * (2.043828333606125e-15 - 4.737338981378384e-24 * f2));
        double imag =
            hz * (5.559488023498642e-4 + f2 * (-2.118150887518656e-11 + 1.306612257412824e-19 * f2));
        return hz / (std::hypot(real, imag) * std::abs(digital));
    }

  public:
    void prepare(double sr) {
        *this = {};
        double scale = 2 * pi / sr;
        C poles[] = {std::exp(C(-2983.15993789, 9940.84264571) * scale),
                     std::exp(C(-3758.52916301, 5790.04233661) * scale)};
        for (int i = 0; i < 2; ++i) {
            a[i] = -2 * poles[i].real();
            b[i] = std::norm(poles[i]);
        }
        double x = std::exp(-9975.06312393 * scale), y = std::exp(-4122.70206613 * scale);
        a[2] = -x - y;
        b[2] = x * y;
        for (int n = 0; n < 128; ++n) {
            double w = pi * (n + .5) / 128;
            double response = correction(sr * w / (2 * pi), sr);
            for (int i = 0; i <= radius; ++i)
                taps[i] += response * std::cos(i * w) / 128;
        }
        // Normalize at the specified 6.3 kHz insertion point.
        C z = std::polar(1., -scale * 6300), gain = 1. - z;
        for (int i = 0; i < 3; ++i)
            gain /= 1. + a[i] * z + b[i] * z * z;
        double fir = taps[0];
        for (int i = 1; i <= radius; i++)
            fir += 2 * taps[i] * std::cos(scale * 6300 * i);
        double k = std::pow(10., 6.6 / 20) / (fir * std::abs(gain));
        for (auto &t : taps)
            t *= k;
    }
    double push(double x) {
        double diff = x - history[0];
        history[0] = x;
        // The remaining history is a shift register for the filtered differences.
        for (int i = 0; i < 3; i++) {
            double s = diff - a[i] * u[i] - b[i] * v[i];
            v[i] = u[i];
            u[i] = s;
            diff = s;
        }
        double out = taps[radius] * diff;
        for (int i = 1; i <= 2 * radius; i++)
            out += taps[std::abs(radius - i)] * history[i];
        for (int i = 2 * radius; i > 1; i--)
            history[i] = history[i - 1];
        history[1] = diff;
        return out;
    }
};

struct Meter {
    Weight filters[8], initial;
    double rate = 48000, total = 0, sliceEnergy = 0, peak = 0, maxMomentary = -120;
    double instant = -120;
    History::Levels rolling{};
    uint64_t count = 0;
    // Fixed-duration energy slices. Refresh every 50 ms, even after hours of playback.
    History *history = nullptr;
    std::array<double, History::lengths.back()> slices{};
    int partial = 0, cursor = 0, sliceFrames = 2400;
    explicit Meter(History *h = nullptr) : history(h) {}
    void prepare(double sr) {
        rate = sr;
        sliceFrames = std::max(1, int(std::round(rate / History::hz)));
        initial.prepare(sr);
        reset();
    }
    void reset() {
        for (auto &f : filters)
            f = initial;
        total = sliceEnergy = peak = 0;
        count = 0;
        partial = cursor = 0;
        slices.fill(0);
        if (history)
            history->reset();
        rolling.fill(-120);
        instant = maxMomentary = -120;
    }
    // An amplitude 0.1 reference sine at 2 kHz in one front channel is 85 dB.
    static double level(double power) { return power > 1e-22 ? 105 + 10 * std::log10(2 * power) : -120; }
    double integrated() const { return count ? level(total / count) : -120; }
    double seconds() const { return count / rate; }
    void push(const float *samples, int channels, double lfePower = 10) {
        double energy = 0;
        for (int c = 0; c < channels; c++) {
            double x = std::isfinite(samples[c]) ? samples[c] : 0;
            peak = std::max(peak, std::abs(x));
            double y = filters[c].push(x);
            energy += y * y * (c == 3 ? lfePower : c >= 4 ? .5011872336272722 : 1.);
        }
        total += energy;
        sliceEnergy += energy;
        count++;
        if (++partial >= sliceFrames) {
            // One complete 50 ms slice, independent of the host's block size.
            instant = level(sliceEnergy / sliceFrames);
            slices[cursor] = sliceEnergy;
            // Walk newest to oldest once, reusing the energy at each boundary.
            // Until a window fills, use only samples measured since Reset.
            // Actual silence on the bus still contributes to the elapsed time.
            double sum = 0;
            int at = cursor, used = 0;
            for (int w = 0; w < History::windows; ++w) {
                const int length = History::lengths[w];
                while (used < length) {
                    sum += slices[at];
                    if (--at < 0)
                        at = int(slices.size()) - 1;
                    ++used;
                }
                const auto frames = std::min(count, uint64_t(length) * sliceFrames);
                rolling[w] = level(sum / frames);
            }
            if (++cursor == int(slices.size()))
                cursor = 0;
            maxMomentary = std::max(maxMomentary, rolling[0]);
            if (history)
                history->append(rolling);
            sliceEnergy = 0;
            partial = 0;
        }
    }
};
} // namespace dcine
