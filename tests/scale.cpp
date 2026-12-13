// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "shared/MeterScale.h"
#include <array>
#include <cstdio>
#include <cstdlib>
using namespace dcine::scale;
static_assert(color(-18.001) == 0x4cce36 && color(-18) == 0xf2cf3a);
static_assert(color(-6.001) == 0xf2cf3a && color(-6) == 0xef5959 && color(0) == 0xef5959);

int main() {
    for (int size : {217, 300}) {
        for (double db : {-120., -60., -44., -18.01, -18., -17., -6.01, -6., -5., 0., 3.}) {
            std::array<int, 300> view{};
            bands(db, size, [&](int offset, int length, int rgb) {
                if (offset < 0 || length <= 0 || offset + length > size)
                    std::abort();
                for (int i = 0; i < length; ++i)
                    view[offset + i] = rgb;
            });
            for (int i = 0; i < size; ++i) {
                double pixelDb = (i + .5) * 60 / size - 60;
                int expected = pixelDb > db    ? 0
                               : pixelDb < -18 ? 0x4cce36
                               : pixelDb < -6  ? 0xf2cf3a
                                               : 0xef5959;
                if (view[i] != expected)
                    std::abort();
            }
        }
    }
    std::puts("WA meter bands match both axes, including silence and over-range");
}
