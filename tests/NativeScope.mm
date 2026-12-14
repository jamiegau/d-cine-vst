// SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
// This host owns its NSApplication. Inspect the plugin's real view via AppKit.
#import <Cocoa/Cocoa.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

void startApp() {
    [NSApplication sharedApplication];
}
void pumpScope() {
    @autoreleasepool {
        NSDate *end = [NSDate dateWithTimeIntervalSinceNow:0.12];
        while ([end timeIntervalSinceNow] > 0)
            [[NSRunLoop mainRunLoop] runMode:NSDefaultRunLoopMode beforeDate:end];
    }
}
bool captureScope(const char *name, double fraction) {
    @autoreleasepool {
        pumpScope();
        for (NSWindow *window in NSApp.windows) {
            if (![window.title isEqualToString:@"D-Cine Light Budget"])
                continue;
            NSView *view = window.contentView;
            NSBitmapImageRep *rep = [view bitmapImageRepForCachingDisplayInRect:view.bounds];
            [view cacheDisplayInRect:view.bounds toBitmapImageRep:rep];
            NSData *data = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
            if (![data writeToFile:[NSString stringWithUTF8String:name] atomically:YES])
                return false;
            if (fraction < 0)
                return true;
            auto width = view.bounds.size.width, height = view.bounds.size.height;
            int row = (int(height) - 160) / 3;
            int right = int(width) - std::min(int(width) / 4, (row - 62) * 16 / 9) - 74;
            int x = std::lround(235 + fraction * (right - 235));
            // A vertical white cursor crosses all three plots, even in a gap.
            double scale = rep.pixelsWide / width;
            for (int i = 0; i < 3; ++i) {
                auto color = [[rep colorAtX:std::lround(x * scale)
                                          y:std::lround((110 + row * i) * scale)]
                    colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
                if (!color || color.redComponent < .8 || color.greenComponent < .8 ||
                    color.blueComponent < .8)
                    return false;
            }
            std::printf("  %s: playhead x=%d verified across three graphs\n", name, x);
            return true;
        }
        return false;
    }
}
