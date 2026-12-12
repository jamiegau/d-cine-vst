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
        timer = [[NSTimer scheduledTimerWithTimeInterval:1. / 24
                                                  target:view
                                                selector:@selector(refresh:)
                                                userInfo:nil
                                                 repeats:YES] retain];
        return Editor::attached(parent, type);
    }
    void detach() {
        if (!view)
            return;
        up();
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
