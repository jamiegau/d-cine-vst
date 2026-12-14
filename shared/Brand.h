// SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
#pragma once
#include "Canvas.h"
#ifdef __OBJC__
#import <Cocoa/Cocoa.h>
#elif defined(_WIN32)
#include <windows.h>

#include <shellapi.h>
#endif

namespace dcine {
constexpr char toolsURL[] = "https://tools.d-cine.net/s1/cine-post-prod-tools/intro/";
constexpr int brandWidth = 120;
inline void brand(Canvas &g, int x, int y) {
    g.roundBox(x, y, brandWidth, 28, 5, 0x1a1b1f);
    for (int i = 0; i < 4; ++i) {
        constexpr int heights[] = {7, 15, 11, 5};
        g.box(x + 9 + 4 * i, y + 21 - heights[i], 3, heights[i], 0xff9b55);
    }
    g.text(x + 31, y + 6, 12, 0xe5e7ea, "D-CINE.NET", true);
    Point arrow[] = {{x + 103., y + 17.},
                     {x + 110., y + 10.},
                     {x + 104., y + 10.},
                     {x + 110., y + 10.},
                     {x + 110., y + 16.}};
    g.path(arrow, 5, 0xffb960, 1, false);
}
#ifdef __OBJC__
inline void openTools() {
    [[NSWorkspace sharedWorkspace]
        openURL:[NSURL URLWithString:[NSString stringWithUTF8String:toolsURL]]];
}
#elif defined(_WIN32)
inline void openTools() {
    ShellExecuteA(nullptr, "open", toolsURL, nullptr, nullptr, SW_SHOWNORMAL);
}
#endif
} // namespace dcine
