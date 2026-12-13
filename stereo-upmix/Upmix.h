// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>

namespace dcine {
struct Mix {
    int preset = 0;
    float focus = 1, ambience = 1, bass = 0, gain = 1;
    int monitor = 0;
    bool bypass = false;
};
struct Profile {
    float centre, selectivity, voice, surround;
};
constexpr Profile profiles[] = {
    {1.f, 1.35f, 1.f, .38f},   // Adverts
    {.94f, 1.05f, .70f, .58f}, // Narrative
    {.50f, 1.70f, .25f, .68f}, // Music
    {.72f, .95f, .20f, .87f},  // Wide
    {1.f, .8f, 0, 0}           // Full-band centre
};

class Upmix {
    using C = std::complex<float>;
    static constexpr float pi = 3.14159265358979323846f;
    struct Allpass {
        std::vector<float> memory;
        int index = 0;
        float push(float x, float g) {
            float y = memory[index] - x * g;
            memory[index] = x + g * y;
            if (++index == int(memory.size()))
                index = 0;
            return y;
        }
    };
    struct BassFilter {
        float a = 0, b = 0, c = 0, z1 = 0, z2 = 0;
        float push(float x) {
            float y = a * x + z1;
            z1 = 2 * a * x - b * y + z2;
            z2 = a * x - c * y;
            return y;
        }
    };
    struct Bin {
        float mid = 0, side = 0, pan = 0, mask = 0, room = 0;
    };
    int n = 0, hop = 0, head = 0;
    float rate = 0;
    std::vector<int> reversal;
    std::vector<float> window;
    std::vector<C> roots, spectrum, extract, ola;
    std::vector<std::array<float, 6>> delay;
    std::vector<Bin> stats;
    Allpass spread[4];
    BassFilter low[2];
    float gain = 1, bass = 0, follow = 0;
    bool fresh = true, firstFrame = true;
    void fft(std::vector<C> &data, bool inverse) {
        for (int i = 0; i < n; ++i)
            if (reversal[i] > i)
                std::swap(data[i], data[reversal[i]]);
        for (int h = 1; h < n; h *= 2) {
            for (int base = 0; base < n; base += 2 * h) {
                for (int j = 0; j < h; ++j) {
                    C r = roots[j * (n / (2 * h))];
                    C a = data[base + j], b = data[base + j + h] * (inverse ? std::conj(r) : r);
                    data[base + j] = a + b;
                    data[base + j + h] = a - b;
                }
            }
        }
    }
    static float smooth(float f) {
        f = std::clamp(f, 0.f, 1.f);
        return f * f * (3 - 2 * f);
    }
    // Metering only. Compare the masked centre energy with the whole stereo
    // input. Estimate voice activity from changing speech-band spectral shape,
    // rejecting single sustained tones, bass and steady broadband material.
    struct Detection {
        using Bands = std::array<float, 7>;
        Bands previous{};
        float general = 0, speech = 0, activity = 0, articulation = 0;
        void update(float total, float centre, Bands bands, float dt) {
            float speechPower = 0, largest = 0;
            for (float b : bands) {
                speechPower += b;
                largest = std::max(largest, b);
            }
            // Evidence of consonants and upper formants. Hold through vowels.
            float upper = (bands[5] + bands[6]) / (speechPower + 1e-18f);
            float presence = smooth((upper - .001f) / .02f);
            articulation += (presence > articulation ? .4f : .04f) * (presence - articulation);
            float change = 0;
            for (int i = 0; i < int(bands.size()); ++i) {
                float part = bands[i] / (speechPower + 1e-18f);
                change += std::abs(part - previous[i]);
                previous[i] += .14f * (part - previous[i]);
            }
            float spread = smooth((1 - largest / (speechPower + 1e-18f)) * 3.2f);
            float vocal = smooth((speechPower / (centre + 1e-18f) - .35f) * 2.f);
            float motion = smooth((change - .12f) * 2.f);
            activity += (motion > activity ? .32f : .055f) * (motion - activity);
            float fraction = total > 1e-9f ? std::min(1.f, centre / total) : 0;
            auto meter = [dt](float &current, float target) {
                current += (1 - std::exp(-dt / (target > current ? .055f : .18f))) * (target - current);
                if (current < .0001f)
                    current = 0;
            };
            meter(general, fraction);
            meter(speech, fraction * vocal * spread * activity * articulation);
        }
    } detection;
    void frame(const Mix &mix) {
        const auto &profile = profiles[mix.preset];
        Detection::Bands bands{};
        float total = 0, routed = 0;
        for (int i = 0; i < n; ++i) {
            auto &d = delay[(head + i) & (n - 1)];
            spectrum[i] = C(d[0], d[1]) * window[i];
        }
        fft(spectrum, false);
        // Unpack the two real transforms and track the short-time covariance.
        for (int k = 0; k <= n / 2; ++k) {
            C p = spectrum[k], q = std::conj(spectrum[(n - k) & (n - 1)]);
            C l = (p + q) * .5f, r = (p - q) * C(0, -.5f);
            C m = (l + r) * .5f, s = (l - r) * .5f;
            auto &t = stats[k];
            float mid = std::norm(m), side = std::norm(s);
            float alpha = (mid + side > t.mid + t.side) ? .66f : .28f;
            t.mid += alpha * (mid - t.mid);
            t.side += alpha * (side - t.side);
            t.pan += alpha * ((m.real() * s.real() + m.imag() * s.imag()) - t.pan);
            // Store positive bins of mid and side separately.
            spectrum[k] = m;
            extract[k] = s;
        }
        for (int k = 0; k <= n / 2; ++k) {
            float hz = k * rate / n;
            // Small local pools suppress isolated, rapidly flipping spectral holes.
            int width = std::min(8, 1 + k / 32);
            float m = 0, s = 0, pan = 0;
            for (int j = std::max(0, k - width); j <= std::min(n / 2, k + width); ++j) {
                float w = float(width + 1 - std::abs(k - j));
                m += w * stats[j].mid;
                s += w * stats[j].side;
                pan += w * stats[j].pan;
            }
            float energy = m + s + 1e-17f;
            float balance = std::min(1.f, 2 * std::abs(pan) / energy);
            float common = std::max(0.f, (m - s * profile.selectivity) / (m + .12f * s + 1e-17f));
            float centre = common * (1 - smooth((balance - .12f) / .76f));
            float speech = smooth((hz - 55) / 105) * (1 - smooth((hz - 6500) / 5200));
            float tilt = 1 - profile.voice * (1 - speech) * .93f;
            float target = std::min(1.f, mix.focus * profile.centre * centre * tilt);
            float diffuse = smooth(3 * s / energy) * (1 - smooth((balance - .28f) / .72f));
            float room = mix.ambience * profile.surround * diffuse * smooth((hz - 80) / 140) *
                         (1 - smooth((hz - 10500) / 6500));
            auto &t = stats[k];
            t.mask += (firstFrame ? 1.f : (target > t.mask ? .78f : .43f)) * (target - t.mask);
            t.room += (firstFrame ? 1.f : .48f) * (room - t.room);
            // One inverse complex transform returns common and diffuse signals.
            C a = spectrum[k] * t.mask, b = extract[k] * t.room;
            const float weight = (k == 0 || k == n / 2) ? .5f : 1.f;
            total += weight * (std::norm(spectrum[k]) + std::norm(extract[k]));
            float power = weight * std::norm(a);
            routed += power;
            if (hz >= 90 && hz < 6000) {
                int band = hz < 200    ? 0
                           : hz < 350  ? 1
                           : hz < 600  ? 2
                           : hz < 1000 ? 3
                           : hz < 1700 ? 4
                           : hz < 3000 ? 5
                                       : 6;
                bands[band] += power;
            }
            extract[k] = a + C(0, 1) * b;
            if (k > 0 && k < n / 2)
                extract[n - k] = std::conj(a) + C(0, 1) * std::conj(b);
        }
        detection.update(total, routed, bands, hop / rate);
        firstFrame = false;
        fft(extract, true);
        for (int i = 0; i < n; ++i)
            ola[(head + i) & (n - 1)] += extract[i] * (window[i] * .5f / n);
    }

  public:
    float extracted() const { return detection.general; }
    float voice() const { return detection.speech; }
    int latency() const { return n; }
    void prepare(double sr) {
        rate = float(sr);
        n = sr <= 50000 ? 2048 : sr <= 100000 ? 4096 : 8192;
        hop = n / 4;
        window.resize(n);
        roots.resize(n / 2);
        reversal.resize(n);
        delay.resize(n);
        spectrum.resize(n);
        extract.resize(n);
        ola.resize(n);
        stats.resize(n / 2 + 1);
        for (int i = 0; i < n; i++) {
            reversal[i] = (reversal[i >> 1] >> 1) | ((i & 1) ? n / 2 : 0);
            window[i] = std::sin(pi * (i + .5f) / n);
            if (i < n / 2)
                roots[i] = std::polar(1.f, -2 * pi * i / n);
        }
        float ms[] = {7.7f, 13.1f, 9.3f, 16.7f};
        for (int i = 0; i < 4; i++)
            spread[i].memory.resize(int(sr * ms[i] * .001) + 1);
        float k = std::tan(pi * 80 / rate), norm = 1 / (1 + 1.41421356f * k + k * k);
        for (auto &f : low)
            f = {k * k * norm, 2 * (k * k - 1) * norm, (1 - 1.41421356f * k + k * k) * norm};
        follow = 1 - std::exp(-1 / (.015f * rate));
        reset();
    }
    void reset() {
        head = 0;
        detection = {};
        fresh = firstFrame = true;
        std::fill(delay.begin(), delay.end(), std::array<float, 6>{});
        std::fill(ola.begin(), ola.end(), C{});
        std::fill(stats.begin(), stats.end(), Bin{});
        for (auto &d : spread) {
            std::fill(d.memory.begin(), d.memory.end(), 0);
            d.index = 0;
        }
        for (auto &f : low)
            f.z1 = f.z2 = 0;
    }
    std::array<float, 6> push(std::array<float, 6> in, const Mix &mix) {
        for (auto &x : in)
            if (!std::isfinite(x))
                x = 0;
        auto dry = delay[head];
        delay[head] = in;
        C signals = ola[head];
        ola[head] = {};
        head = (head + 1) & (n - 1);
        if (!(head & (hop - 1)))
            frame(mix);
        float c = signals.real(), s = signals.imag();
        float left = spread[1].push(spread[0].push(s, .59f), -.47f);
        float right = spread[3].push(spread[2].push(-s, -.51f), .62f);
        float sub = low[1].push(low[0].push((dry[0] + dry[1]) * .5f));
        gain += (fresh ? 1.f : follow) * (mix.gain - gain);
        bass += (fresh ? 1.f : follow) * (mix.bass - bass);
        fresh = false;
        if (mix.bypass)
            return dry;
        auto out = dry;
        out[0] -= c;
        out[1] -= c;
        out[2] += 1.41421356237f * c;
        out[3] += .31622777f * bass * sub;
        out[4] += left;
        out[5] += right;
        for (int i = 0; i < 6; i++) {
            bool audible = mix.monitor == 0 || (mix.monitor == 1 && i == 2) ||
                           (mix.monitor == 2 && i < 2) || (mix.monitor == 3 && i >= 4);
            out[i] = audible ? gain * out[i] : 0;
        }
        return out;
    }
};
} // namespace dcine
