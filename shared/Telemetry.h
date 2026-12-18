// SPDX-License-Identifier: MIT | D-Cine | https://github.com/jamiegau/d-cine-vst
#pragma once
#include <cstdint>
#include <string>

namespace dcine::telemetry {
// A version is numeric only. Never display server-supplied HTML or follow a supplied URL.
inline uint64_t version(const std::string &s) {
    uint64_t value = 0;
    size_t i = 0;
    for (int part = 0; part < 3; ++part) {
        if (part && (i == s.size() || s[i++] != '.'))
            return 0;
        size_t start = i;
        unsigned n = 0;
        while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
            if (i - start >= 5 || (i != start && s[start] == '0'))
                return 0;
            n = n * 10 + s[i++] - '0';
        }
        if (i == start)
            return 0;
        value = value * 100000 + n;
    }
    return i == s.size() ? value : 0;
}
inline const char *band(double seconds) {
    if (!(seconds > 0 && seconds < 86400 * 31))
        return "unknown";
    if (seconds <= 20)
        return "ad15";
    if (seconds <= 40)
        return "ad30";
    if (seconds <= 75)
        return "ad60";
    if (seconds <= 240)
        return "trailer";
    if (seconds <= 1200)
        return "short";
    if (seconds <= 2700)
        return "series";
    if (seconds <= 4500)
        return "documentary";
    return "feature";
}
void loaded(const char *plugin, double seconds = 0) noexcept;
uint64_t upgrade() noexcept;
} // namespace dcine::telemetry
