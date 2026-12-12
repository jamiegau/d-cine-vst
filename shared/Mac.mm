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
    void trace(int x, int width, const int *ys, int count, int v) override {
        NSBezierPath *line = [NSBezierPath bezierPath];
        [line moveToPoint:NSMakePoint(x, ys[0])];
        for (int i = 1; i < count; ++i)
            [line lineToPoint:NSMakePoint(x + double(width) * i / (count - 1), ys[i])];
        [line setLineWidth:1.8];
        [line setLineJoinStyle:NSLineJoinStyleRound];
        [color(v) setStroke];
        [line stroke];
    }
    void text(int x, int y, int size, int v, const char *s, bool bold) override {
        NSFont *font = [NSFont systemFontOfSize:size
                                         weight:bold ? NSFontWeightSemibold : NSFontWeightRegular];
        [[NSString stringWithUTF8String:s]
               drawAtPoint:NSMakePoint(x, y)
            withAttributes:@{NSForegroundColorAttributeName : color(v), NSFontAttributeName : font}];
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
        editor->down(p.x, p.y);
    [self setNeedsDisplay:YES];
}
- (void)mouseDragged:(NSEvent *)event {
    if (editor)
        editor->move([self convertPoint:event.locationInWindow fromView:nil].x);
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
        field = [[NSTextField alloc] initWithFrame:NSMakeRect(72, 232, 496, 30)];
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
