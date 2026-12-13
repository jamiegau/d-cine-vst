// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "../shared/MacCanvas.h"
#include "ScopeView.h"
#import <Cocoa/Cocoa.h>

using namespace cinema;
@interface DCineScopePanel : NSPanel
@end
@implementation DCineScopePanel
- (BOOL)canBecomeKeyWindow {
    return YES;
}
@end
@interface DCineScopeView : NSView <NSWindowDelegate> {
  @public
    std::unique_ptr<ScopeView> model;
    NSTimer *timer;
}
@end

static NSMutableSet<NSWindow *> *windows;
@implementation DCineScopeView
- (BOOL)isFlipped {
    return YES;
}
- (BOOL)acceptsFirstResponder {
    return YES;
}
- (void)windowWillClose:(NSNotification *)note {
    [timer invalidate];
    model->feed->active = false;
    [windows removeObject:note.object];
}
- (void)refresh:(NSTimer *)sender {
    if (model->feed->dead) {
        [self.window close];
        return;
    }
    if (model->feed->raise.exchange(false))
        [self.window makeKeyAndOrderFront:nil];
    model->feed->pollClock();
    if (model->refresh())
        self.needsDisplay = YES;
}
- (void)mouseDown:(NSEvent *)e {
    NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
    model->down(p.x, p.y);
    self.needsDisplay = YES;
}
- (void)mouseDragged:(NSEvent *)e {
    model->move([self convertPoint:e.locationInWindow fromView:nil].x);
    self.needsDisplay = YES;
}
- (void)mouseUp:(NSEvent *)e {
    model->drag = false;
    self.needsDisplay = YES;
}
- (void)keyDown:(NSEvent *)e {
    if (e.keyCode == 123 || e.keyCode == 124) {
        model->step(e.keyCode == 123 ? -1 : 1);
        self.needsDisplay = YES;
    } else
        [super keyDown:e];
}
- (void)drawRect:(NSRect)r {
    dcine::MacCanvas g;
    model->paint(g, self.bounds.size.width, self.bounds.size.height,
                 [](int x, int y, int w, int h, const uint32_t *pixels) {
                     auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
                     auto data = CFDataCreate(nullptr, (const UInt8 *)pixels, sizeof(TileMap));
                     auto provider = CGDataProviderCreateWithCFData(data);
                     auto image = CGImageCreate(columns, rows, 8, 32, columns * 4, space,
                                                kCGBitmapByteOrder32Little | kCGImageAlphaNoneSkipFirst,
                                                provider, nullptr, false, kCGRenderingIntentDefault);
                     auto dc = NSGraphicsContext.currentContext.CGContext;
                     CGContextSaveGState(dc);
                     CGContextTranslateCTM(dc, x, y + h);
                     CGContextScaleCTM(dc, 1, -1);
                     CGContextSetInterpolationQuality(dc, kCGInterpolationNone);
                     CGContextDrawImage(dc, CGRectMake(0, 0, w, h), image);
                     CGContextRestoreGState(dc);
                     CGImageRelease(image);
                     CGDataProviderRelease(provider);
                     CFRelease(data);
                     CGColorSpaceRelease(space);
                 });
}
@end
void cinema::openScope(std::shared_ptr<Feed> feed) {
    dispatch_async(dispatch_get_main_queue(), ^{
      if (feed->dead)
          return;
      if (!windows)
          windows = [NSMutableSet new];
      auto bounds = NSScreen.mainScreen.visibleFrame;
      CGFloat w = std::min(1540., bounds.size.width - 24), h = std::min(980., bounds.size.height - 28);
      auto panel = [[DCineScopePanel alloc]
          initWithContentRect:NSMakeRect(0, 0, w, h)
                    styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                              NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable
                      backing:NSBackingStoreBuffered
                        defer:NO];
      panel.releasedWhenClosed = NO;
      panel.floatingPanel = YES;
      panel.hidesOnDeactivate = YES;
      panel.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
      panel.title = @"D-Cine Light Budget";
      panel.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
      panel.contentMinSize = NSMakeSize(1190, 690);
      [panel setFrame:NSMakeRect(floor(NSMidX(bounds) - w / 2), floor(NSMidY(bounds) - h / 2), w, h)
              display:NO];
      auto view = [[DCineScopeView alloc] initWithFrame:panel.contentView.bounds];
      view->model = std::make_unique<ScopeView>(feed);
      panel.contentView = view;
      panel.delegate = view;
      view->timer = [NSTimer timerWithTimeInterval:1. / 30
                                            target:view
                                          selector:@selector(refresh:)
                                          userInfo:nil
                                           repeats:YES];
      [[NSRunLoop mainRunLoop] addTimer:view->timer forMode:NSRunLoopCommonModes];
      [windows addObject:panel];
      [panel orderFront:nil];
      [panel makeFirstResponder:view];
    });
}
