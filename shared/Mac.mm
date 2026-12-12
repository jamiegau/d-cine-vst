#include "Editor.h"
#import <Cocoa/Cocoa.h>
#ifdef DCineUpmix
#define DCPanel DCineUpmixView
#else
#define DCPanel DCineLeqView
#endif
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
@interface DCPanel : NSView {
  @public
    dcine::Editor *editor;
}
@end
@implementation DCPanel
- (BOOL)isFlipped {
    return YES;
}
- (void)drawRect:(NSRect)rect {
    dcine::MacCanvas g;
    if (editor)
        editor->paint(g);
}
- (void)refresh:(NSTimer *)t {
    [self setNeedsDisplay:YES];
}
- (void)mouseDown:(NSEvent *)event {
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    if (editor)
        editor->down(p.x, p.y, event.clickCount == 2);
    [self setNeedsDisplay:YES];
}
- (void)mouseDragged:(NSEvent *)event {
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    if (editor)
        editor->move(p.x, p.y, (event.modifierFlags & NSEventModifierFlagShift) != 0);
    [self setNeedsDisplay:YES];
}
- (void)mouseUp:(NSEvent *)event {
    if (editor)
        editor->up();
}
@end
namespace dcine {
class MacEditor final : public Editor {
    DCPanel *view = nil;
    NSTimer *timer = nil;
#ifdef DCineUpmix
    NSTextField *field = nil;
    void beginName(const char *name) override {
        field = [[NSTextField alloc] initWithFrame:NSMakeRect(142, 232, 496, 30)];
        [field setFont:[NSFont systemFontOfSize:16]];
        [field setStringValue:[NSString stringWithUTF8String:name]];
        [field setPlaceholderString:@"Preset name"];
        [view addSubview:field];
        [view.window makeFirstResponder:field];
        [field selectText:nil];
    }
    std::string readName() override { return [[field stringValue] UTF8String]; }
    void endName() override {
        [field removeFromSuperview];
        [field release];
        field = nil;
    }
#endif

  public:
    using Editor::Editor;
    ~MacEditor() override { detach(); }
    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) override {
        return type && !std::strcmp(type, kPlatformTypeNSView) ? kResultTrue : kResultFalse;
    }
    tresult PLUGIN_API attached(void *parent, FIDString type) override {
        if (!parent || view || isPlatformTypeSupported(type) != kResultTrue)
            return kResultFalse;
        view = [[DCPanel alloc] initWithFrame:NSMakeRect(0, 0, W, H)];
        view->editor = this;
        [(NSView *)parent addSubview:view];
        timer = [[NSTimer timerWithTimeInterval:1. / 24
                                         target:view
                                       selector:@selector(refresh:)
                                       userInfo:nil
                                        repeats:YES] retain];
        [[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
        return Editor::attached(parent, type);
    }
    void detach() {
        if (!view)
            return;
        up();
#ifdef DCineUpmix
        endName();
#endif
        [timer invalidate];
        [timer release];
        timer = nil;
        view->editor = nullptr;
        [view removeFromSuperview];
        [view release];
        view = nil;
    }
    tresult PLUGIN_API removed() override {
        detach();
        return Editor::removed();
    }
};
IPlugView *makeEditor(EditController *c, Display &d) {
    return new MacEditor(c, d);
}
} // namespace dcine
