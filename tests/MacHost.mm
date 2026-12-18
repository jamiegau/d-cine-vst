// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
// A minimal native host for exercising the built VST3 bundle and its NSView.
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/common/memorystream.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#import <Cocoa/Cocoa.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                                 \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
// Drive the real plug-in using a looping project clock and VST parameter events.
// IDs 0-4 retain the meaning and normalised values saved by 0.6.1.
static void testTransport(IComponent *component, IAudioProcessor *processor, IEditController *editor,
                          ProcessData &d, ParameterChanges &readings) {
    ProcessContext clock{};
    clock.sampleRate = 48000;
    d.processContext = &clock;
    ParameterChanges changes(3);
    d.inputParameterChanges = &changes;
    auto set = [&](ParamID id, double v) {
        int32 idx = 0;
        auto q = changes.addParameterData(id, idx);
        CHECK(q && q->addPoint(0, v, idx) == kResultOk);
    };
    auto block = [&](int64 start, int size, bool play, int frames) {
        clock.projectTimeSamples = start;
        clock.state = play ? ProcessContext::kPlaying : 0;
        d.numSamples = size;
        readings.clearQueue();
        CHECK(processor->process(d) == kResultOk);
        changes.clearQueue();
        for (int i = 0; i < readings.getParameterCount(); ++i) {
            auto *q = readings.getParameterData(i);
            if (q->getParameterId() != 102)
                continue;
            int32 at;
            double v;
            CHECK(q->getPoint(0, at, v) == kResultOk);
            CHECK(std::abs(editor->normalizedParamToPlain(102, v) * 48000 - frames) < .001);
            return;
        }
        CHECK(false);
    };
    set(3, 1); // Reset
    block(0, 512, true, 512);
    block(512, 512, true, 1024);
    block(0, 512, true, 1536); // Follow keeps the loop
    block(512, 512, false, 1536);
    CHECK(processor->setProcessing(false) == kResultOk);
    CHECK(component->setActive(false) == kResultOk);
    ProcessSetup resumed{kRealtime, kSample32, 1024, 48000.};
    CHECK(processor->setupProcessing(resumed) == kResultOk);
    CHECK(component->setActive(true) == kResultOk);
    CHECK(processor->setProcessing(true) == kResultOk);
    block(0, 512, true, 2048);
    set(5, 1); // switch to 2 minutes without clearing Long Term
    block(512, 128, true, 2176);
    set(6, 1); // New pass
    block(640, 256, true, 2432);
    block(0, 512, true, 512);
    block(512, 128, false, 512);
    block(512, 128, true, 128);
    set(2, 1); // Hold
    block(640, 512, true, 128);
    set(2, .5); // Manual counts even when stopped
    block(1152, 128, false, 256);
    set(4, 1); // Excluding LFE clears the measurement
    block(1280, 128, true, 128);
    set(3, 0);
    block(1408, 256, true, 256);
    CHECK(processor->setProcessing(false) == kResultOk);
    MemoryStream saved;
    CHECK(component->getState(&saved) == kResultOk);
    // The old state was version 1 followed by five little-endian doubles.
    int32 version = 1;
    double oldValues[] = {0, .75, 0, 0, .5};
    MemoryStream old;
    CHECK(old.write(&version, sizeof(version), nullptr) == kResultOk);
    CHECK(old.write(oldValues, sizeof(oldValues), nullptr) == kResultOk);
    CHECK(old.seek(0, IBStream::kIBSeekSet, nullptr) == kResultOk);
    CHECK(component->setState(&old) == kResultOk);
    for (int i = 0; i < 5; ++i)
        CHECK(editor->getParamNormalized(i) == oldValues[i]);
    CHECK(std::abs(editor->getParamNormalized(5) - 4. / 7) < 1e-6 && editor->getParamNormalized(6) == 0);
    CHECK(saved.seek(0, IBStream::kIBSeekSet, nullptr) == kResultOk);
    CHECK(component->setState(&saved) == kResultOk);
    CHECK(editor->getParamNormalized(2) == .5 && editor->getParamNormalized(4) == 1);
    CHECK(editor->getParamNormalized(5) == 1 && editor->getParamNormalized(6) == 1);
    d.processContext = nullptr;
    d.inputParameterChanges = nullptr;
    std::puts("PASS Follow, New pass, Manual, Hold, Reset, LFE and state migration");
}
int main(int argc, char **argv) {
    @autoreleasepool {
        CHECK(argc == 4 || argc == 6 || argc == 7);
        bool fileMode = argc >= 6;
        const int rate = argc == 7 ? std::atoi(argv[6]) : 48000;
        CHECK(rate >= 44100 && rate <= 192000);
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
        CHECK(nc == 6 || (nc == 2 && mix));
        SpeakerArrangement in = nc == 2 ? SpeakerArr::kStereo : SpeakerArr::k51, out = SpeakerArr::k51;
        CHECK(p->setBusArrangements(&in, 1, &out, 1) == kResultOk);
        ProcessSetup setup{kRealtime, kSample32, 512, double(rate)};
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
        ParameterChanges readings(7);
        d.outputParameterChanges = &readings;
        double energy[6]{}, peaks[6]{};
        const int latency = p->getLatencySamples();
        int64_t frames = 48000 * 2;
        FILE *input = nullptr, *output = nullptr;
        if (fileMode) {
            input = std::fopen(argv[4], "rb");
            CHECK(input && std::fseek(input, 0, SEEK_END) == 0);
            long bytes = std::ftell(input);
            CHECK(bytes > 0 && bytes % (nc * sizeof(float)) == 0);
            frames = bytes / (nc * sizeof(float));
            std::rewind(input);
            if (mix) {
                output = std::fopen(argv[5], "wb");
                CHECK(output);
            }
        }
        std::printf("%s   %d -> 6 channels   %.3f s at %d Hz\n", info.name, nc, frames / double(rate),
                    rate);
        for (int64_t offset = 0; offset < frames + latency; offset += 512) {
            d.numSamples = int(std::min<int64_t>(512, frames + latency - offset));
            float block[512 * 6]{};
            if (input && offset < frames) {
                size_t samples = nc * std::min<int64_t>(512, frames - offset);
                CHECK(std::fread(block, sizeof(float), samples, input) == samples);
            }
            for (int i = 0; i < d.numSamples; i++) {
                if (input) {
                    for (int ch = 0; ch < nc; ch++)
                        a[ch][i] = block[nc * i + ch];
                } else {
                    double t = (offset + i) / 48000.;
                    float tone = .1 * std::sin(2 * 3.141592653589793 * 2000 * t);
                    float side = mix ? .045 * std::sin(2 * 3.141592653589793 * 660 * t) : 0;
                    a[0][i] = tone + side;
                    a[1][i] = mix ? tone - side : 0;
                }
            }
            readings.clearQueue();
            CHECK(p->process(d) == kResultOk);
            size_t count = 0;
            for (int i = 0; i < d.numSamples; i++) {
                if (offset + i < latency)
                    continue;
                for (int k = 0; k < 6; k++) {
                    double x = z[k][i];
                    CHECK(std::isfinite(x));
                    if (!mix)
                        CHECK(x == a[k][i]);
                    peaks[k] = std::max(peaks[k], std::abs(x));
                    energy[k] += x * x;
                    block[count++] = float(x);
                }
            }
            if (output)
                CHECK(std::fwrite(block, sizeof(float), count, output) == count);
        }
        if (input)
            std::fclose(input);
        if (output)
            CHECK(std::fclose(output) == 0);
        if (mix) {
            if (!fileMode) {
                CHECK(latency == 2048);
                CHECK(energy[2] > 100 && energy[4] > 1 && energy[5] > 1 && energy[3] == 0);
            }
            std::printf("  Adverts   latency compensated by %d samples\n", latency);
            const char *names[] = {"L", "R", "C", "LFE", "Ls", "Rs"};
            for (int k = 0; k < 6; k++) {
                std::printf("  %-4s", names[k]);
                if (peaks[k] == 0)
                    std::puts(" silent");
                else
                    std::printf(" %6.1f dBFS peak   %6.1f dBFS RMS\n", 20 * std::log10(peaks[k]),
                                10 * std::log10(energy[k] / frames));
            }
        } else {
            // Read actual VST3 output parameter events, independent of the UI.
            double results[7]{};
            // The command-line demo can also load a pre-0.8.3 installation.
            bool hasInstant = false;
            for (int i = 0; i < editor->getParameterCount(); ++i) {
                ParameterInfo param{};
                CHECK(editor->getParameterInfo(i, param) == kResultOk);
                if (param.id == 106) {
                    CHECK(param.flags & ParameterInfo::kIsReadOnly);
                    hasInstant = true;
                }
            }
            CHECK(readings.getParameterCount() == (hasInstant ? 7 : 6));
            for (int i = 0; i < readings.getParameterCount(); i++) {
                auto *q = readings.getParameterData(i);
                auto id = q->getParameterId();
                int32 at;
                double normalized;
                CHECK(id >= 100 && id <= (hasInstant ? 106 : 105) &&
                      q->getPoint(q->getPointCount() - 1, at, normalized) == kResultOk);
                results[id - 100] = editor->normalizedParamToPlain(id, normalized);
            }
            CHECK(std::abs(results[2] - frames / double(rate)) < 1e-5);
            if (!fileMode) {
                CHECK(std::abs(results[0] - 85) < .05 && std::abs(results[3] + 20) < .01);
                CHECK(std::abs(results[1] - results[0]) < .001);
                CHECK(std::abs(results[4] - 85) < .05 && results[5] >= results[4]);
                CHECK(!hasInstant || std::abs(results[6] - 85) < .05);
            }
            std::printf("  Leq(m) %.6f dB   sample peak %.2f dBFS   pass-through bit-identical\n",
                        results[0], results[3]);
            if (hasInstant)
                std::printf("  Instant %.2f   Momentary %.2f   Short Term %.2f dB (0 = meter floor)\n",
                            results[6], results[4], results[1]);
        }
        // Exercise the real NSView without ever accessing the user's preset library.
        char sandbox[] = "/tmp/dcine-editor-XXXXXX";
        if (!fileMode) {
            CHECK(mkdtemp(sandbox));
            CHECK(setenv("HOME", sandbox, 1) == 0);
        }
        auto *v = editor->createView(ViewType::kEditor);
        ViewRect r;
        CHECK(v && v->getSize(&r) == kResultOk);
        NSView *parent = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, r.getWidth(), r.getHeight())];
        CHECK(v->attached(parent, kPlatformTypeNSView) == kResultOk);
        auto *panel = parent.subviews.firstObject;
        CHECK(panel);
        auto capture = [&](NSString *name) {
            NSBitmapImageRep *rep = [panel bitmapImageRepForCachingDisplayInRect:panel.bounds];
            [panel cacheDisplayInRect:panel.bounds toBitmapImageRep:rep];
            CHECK([[rep representationUsingType:NSBitmapImageFileTypePNG
                                     properties:@{}] writeToFile:name atomically:YES]);
        };
        auto name = [NSString stringWithUTF8String:argv[3]];
        capture(name);
        if (!fileMode) {
            auto click = [&](int x, int y, int clicks = 1) {
                auto pos = [panel convertPoint:NSMakePoint(x, y) toView:nil];
                auto event = [NSEvent mouseEventWithType:NSEventTypeLeftMouseDown
                                                location:pos
                                           modifierFlags:0
                                               timestamp:0
                                            windowNumber:0
                                                 context:nil
                                             eventNumber:0
                                              clickCount:clicks
                                                pressure:1];
                [panel mouseDown:event];
                [panel mouseUp:event];
            };
            auto drag = [&](int x, int y, int delta, bool fine = false) {
                auto event = [&](int at, NSEventType kind) {
                    auto pos = [panel convertPoint:NSMakePoint(x, at) toView:nil];
                    return [NSEvent mouseEventWithType:kind
                                              location:pos
                                         modifierFlags:fine ? NSEventModifierFlagShift : 0
                                             timestamp:0
                                          windowNumber:0
                                               context:nil
                                           eventNumber:0
                                            clickCount:1
                                              pressure:1];
                };
                [panel mouseDown:event(y, NSEventTypeLeftMouseDown)];
                [panel mouseDragged:event(y - delta, NSEventTypeLeftMouseDragged)];
                [panel mouseUp:event(y - delta, NSEventTypeLeftMouseUp)];
            };
            auto extra = [&](NSString *suffix) {
                capture([name.stringByDeletingPathExtension stringByAppendingString:suffix]);
            };
            click(35, 24);
            CHECK(editor->getParamNormalized(0) == 1);
            click(35, 24);
            click(718, 24);
            extra(@"-help.png");
            click(718, 24);
            CHECK(editor->getParamNormalized(0) == 0);
            if (mix) {
                click(506, 71);
                CHECK(editor->getParamNormalized(1) == .25);
                click(472, 71);
                CHECK(editor->getParamNormalized(1) == 0);
                click(706, 71); // protected startup preset
                drag(160, 245, -60, true);
                CHECK(std::abs(editor->getParamNormalized(2) - .633333333) < .00001);
                click(160, 245, 2);
                CHECK(std::abs(editor->getParamNormalized(2) - 2. / 3) < .00001);
                drag(160, 245, -60);
                double focus = editor->getParamNormalized(2);
                CHECK(focus > .3 && focus < .4);
                click(600, 71);
                auto *field = (NSTextField *)panel.subviews.firstObject;
                CHECK(field);
                field.stringValue = @"Voice test";
                extra(@"-save.png");
                field.stringValue = @"ADVERTS";
                click(581, 352);
                CHECK(panel.subviews.count == 1);
                field.stringValue = @"Voice test";
                click(581, 352);
                CHECK(panel.subviews.count == 0);
                click(175, 71);
                extra(@"-presets.png");
                click(125, 127);
                CHECK(std::abs(editor->getParamNormalized(2) - 2. / 3) < 1e-6);
                click(276, 487);
                CHECK(editor->getParamNormalized(6) > 0);
                click(175, 71);
                click(125, 337);
                CHECK(editor->getParamNormalized(2) == focus && editor->getParamNormalized(6) == 0);
                drag(160, 245, 40);
                click(600, 71);
                click(581, 352);
                click(581, 352); // confirm overwrite
                click(175, 71);
                click(125, 127);
                click(175, 71);
                click(125, 337);
                CHECK(editor->getParamNormalized(2) > .5);
                click(706, 71);
                click(581, 352); // confirm delete
                auto folder = std::filesystem::path(sandbox) /
                              "Library/Application Support/D-Cine/Stereo Upmix/Presets";
                CHECK(std::filesystem::is_empty(folder));
            } else {
                drag(73, 457, 45);
                CHECK(editor->getParamNormalized(1) == .75);
                click(73, 457, 2);
                CHECK(editor->getParamNormalized(1) == .5);
                CHECK(std::abs(editor->getParamNormalized(5) - 4. / 7) < 1e-6);
                for (int i = 0; i < 8; ++i) {
                    click(282 + 63 * i, 454);
                    CHECK(std::abs(editor->getParamNormalized(5) - i / 7.) < 1e-6);
                }
                click(536, 454);
                click(402, 412);
                extra(@"-new-pass.png");
                CHECK(editor->getParamNormalized(6) == 1 && editor->getParamNormalized(2) == 0);
                click(300, 412);
                CHECK(editor->getParamNormalized(6) == 0 && editor->getParamNormalized(2) == 0);
                click(495, 412);
                CHECK(editor->getParamNormalized(2) == .5);
                click(580, 423);
                CHECK(editor->getParamNormalized(2) == 1);
                click(695, 423);
                CHECK(editor->getParamNormalized(3) == 1);
            }
            std::filesystem::remove_all(sandbox);
        }
        v->removed();
        v->release();
        [parent release];
        if (!mix && !fileMode)
            testTransport(c, p, editor, d, readings);
        else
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
