// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#import <Cocoa/Cocoa.h>
#include "Canvas.h"
#include <cstring>
#include <vector>
namespace dcine {
struct MacCanvas : Canvas {
    NSColor *color(int v) {
        return [NSColor colorWithSRGBRed:((v >> 16) & 255) / 255.
                                   green:((v >> 8) & 255) / 255.
                                    blue:(v & 255) / 255.
                                   alpha:1];
    }
    void box(int x, int y, int w, int h, int v) override {
        [color(v) setFill];
        NSRectFill(NSMakeRect(x, y, w, h));
    }
    void roundBox(int x, int y, int w, int h, int r, int v) override {
        [color(v) setFill];
        [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, y, w, h) xRadius:r yRadius:r] fill];
    }
    void path(const Point *p, int count, int v, int thickness, bool fill) override {
        NSBezierPath *line = [NSBezierPath bezierPath];
        [line moveToPoint:NSMakePoint(p[0].x, p[0].y)];
        for (int i = 1; i < count; ++i)
            [line lineToPoint:NSMakePoint(p[i].x, p[i].y)];
        if (fill) {
            [color(v) setFill];
            [line fill];
            return;
        }
        [line setLineWidth:thickness];
        [line setLineJoinStyle:NSLineJoinStyleRound];
        [line setLineCapStyle:NSLineCapStyleRound];
        [color(v) setStroke];
        [line stroke];
    }
    void text(int x, int y, int size, int v, const char *s, bool bold, bool centre) override {
        NSFont *font = [NSFont systemFontOfSize:size
                                         weight:bold ? NSFontWeightSemibold : NSFontWeightRegular];
        NSString *str = [NSString stringWithUTF8String:s];
        NSDictionary *attrs = @{NSForegroundColorAttributeName : color(v), NSFontAttributeName : font};
        CGFloat left = centre ? std::round(x - [str sizeWithAttributes:attrs].width / 2) : x;
        [str drawAtPoint:NSMakePoint(left, y) withAttributes:attrs];
    }
};
} // namespace dcine
