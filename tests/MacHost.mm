// A minimal native host for exercising the built VST3 bundle and its NSView.
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#import <Cocoa/Cocoa.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                                 \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
int main(int argc, char **argv) {
    @autoreleasepool {
        CHECK(argc == 4);
        [NSApplication sharedApplication];
        auto path = [NSString stringWithUTF8String:argv[1]];
        CFBundleRef b = CFBundleCreate(nullptr, (CFURLRef)[NSURL fileURLWithPath:path]);
        CHECK(b && CFBundleLoadExecutable(b));
        auto load = (bool (*)(CFBundleRef))CFBundleGetFunctionPointerForName(b, CFSTR("bundleEntry"));
        auto factory =
            (IPluginFactory * (*)()) CFBundleGetFunctionPointerForName(b, CFSTR("GetPluginFactory"));
        auto unload = (bool (*)())CFBundleGetFunctionPointerForName(b, CFSTR("bundleExit"));
        CHECK(load && factory && unload && load(b));
        auto *f = factory();
        PClassInfo info{};
        CHECK(f && f->getClassInfo(0, &info) == kResultOk);
        IComponent *c = nullptr;
        CHECK(f->createInstance(info.cid, IComponent::iid, (void **)&c) == kResultOk);
        CHECK(c->initialize(nullptr) == kResultOk);
        IAudioProcessor *p = nullptr;
        IEditController *editor = nullptr;
        CHECK(c->queryInterface(IAudioProcessor::iid, (void **)&p) == kResultOk);
        CHECK(c->queryInterface(IEditController::iid, (void **)&editor) == kResultOk);
        bool mix = std::strstr(info.name, "Upmix");
        int nc = atoi(argv[2]);
        SpeakerArrangement in = nc == 2 ? SpeakerArr::kStereo : SpeakerArr::k51, out = SpeakerArr::k51;
        CHECK(p->setBusArrangements(&in, 1, &out, 1) == kResultOk);
        ProcessSetup setup{kRealtime, kSample32, 512, 48000};
        CHECK(p->setupProcessing(setup) == kResultOk);
        CHECK(c->setActive(1) == kResultOk);
        CHECK(p->setProcessing(1) == kResultOk);
        AudioBusBuffers src, dst;
        float a[6][512]{}, z[6][512]{}, *ap[6], *zp[6];
        for (int i = 0; i < 6; i++) {
            ap[i] = a[i];
            zp[i] = z[i];
        }
        src.numChannels = nc;
        src.channelBuffers32 = ap;
        dst.numChannels = 6;
        dst.channelBuffers32 = zp;
        ProcessData d;
        d.numInputs = d.numOutputs = 1;
        d.numSamples = 512;
        d.inputs = &src;
        d.outputs = &dst;
        double energy[6]{};
        for (int j = 0; j < 160; j++) {
            for (int i = 0; i < 512; i++) {
                double t = (512 * j + i) / 48000.;
                float tone = .1 * std::sin(2 * 3.141592653589793 * 2000 * t);
                float side = mix ? .045 * std::sin(2 * 3.141592653589793 * 660 * t) : 0;
                a[0][i] = tone + side;
                a[1][i] = mix ? tone - side : 0;
            }
            CHECK(p->process(d) == kResultOk);
            for (int k = 0; k < 6; k++)
                for (int i = 0; i < 512; i++) {
                    CHECK(std::isfinite(z[k][i]));
                    if (!mix)
                        CHECK(z[k][i] == a[k][i]);
                    energy[k] += z[k][i] * z[k][i];
                }
        }
        if (mix) {
            CHECK(p->getLatencySamples() == 2048);
            CHECK(energy[2] > 100 && energy[4] > 1 && energy[5] > 1 && energy[3] == 0);
        }
        std::printf("%s %d -> 6 energy", info.name, nc);
        for (auto v : energy)
            std::printf(" %.2f", v);
        std::puts("");
        auto *v = editor->createView(ViewType::kEditor);
        ViewRect r;
        CHECK(v && v->getSize(&r) == kResultOk);
        NSView *parent = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, r.getWidth(), r.getHeight())];
        CHECK(v->attached(parent, kPlatformTypeNSView) == kResultOk);
        auto *panel = parent.subviews.firstObject;
        CHECK(panel);
        NSBitmapImageRep *rep = [panel bitmapImageRepForCachingDisplayInRect:panel.bounds];
        [panel cacheDisplayInRect:panel.bounds toBitmapImageRep:rep];
        CHECK([[rep representationUsingType:NSBitmapImageFileTypePNG
                                 properties:@{}] writeToFile:[NSString stringWithUTF8String:argv[3]]
                                                  atomically:YES]);
        v->removed();
        v->release();
        [parent release];
        p->setProcessing(0);
        c->setActive(0);
        p->release();
        editor->release();
        c->terminate();
        c->release();
        f->release();
        CHECK(unload());
        CFRelease(b);
    }
}
