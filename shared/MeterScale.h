// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include <algorithm>
#include <cmath>

namespace dcine::scale {
// WA player's src/lib/player/meter-scale.ts and AudioLevelMeter.svelte.
// Electrical peaks only. Neither Leq(m) nor extraction percentages use these limits.
constexpr int green = 0x4cce36, yellow = 0xf2cf3a, red = 0xef5959, clip = 0xff9292;
constexpr double floorDb = -60, yellowDb = -18, redDb = -6, ceilingDb = 0;
constexpr int color(double db) {
    return db >= redDb ? red : db >= yellowDb ? yellow : green;
}
inline int pixels(double db, int size) {
    return int(std::lround(size * std::clamp((db - floorDb) / (ceilingDb - floorDb), 0., 1.)));
}
template <class Draw> void bands(double db, int size, Draw draw) {
    // Clip at the current level, keeping the two transitions at fixed positions.
    int end = pixels(db, size), a = pixels(yellowDb, size), b = pixels(redDb, size);
    if (end > 0)
        draw(0, std::min(a, end), green);
    if (end > a)
        draw(a, std::min(b, end) - a, yellow);
    if (end > b)
        draw(b, end - b, red);
}
} // namespace dcine::scale
