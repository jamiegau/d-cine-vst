// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
// Minimal OpenFX host. The default and native window probes load the built bundle.
// TEST_TIMELINE links the effect to a headless scope for internal assertions.
#include "ofxImageEffect.h"
#ifdef TEST_NATIVE_SCOPE
void startApp();
void pumpScope();
bool captureScope(const char *name, double fraction);
#endif
#if defined(TEST_TIMELINE) || defined(TEST_NATIVE_SCOPE)
#include "ofxTimeLine.h"
#ifdef TEST_TIMELINE
#include "cinema-light-budget/ScopeView.h"
static std::unique_ptr<cinema::ScopeView> scope;
void cinema::openScope(std::shared_ptr<Feed> feed) {
    scope = std::make_unique<ScopeView>(feed);
}
extern "C" OfxPlugin *OfxGetPlugin(int);
#endif
static OfxTimeLineSuiteV1 clockSuite{};
static double playhead = 86400;
#endif
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#define REQUIRE(x)                                                                                      \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::fprintf(stderr, "Check failed, line %d: %s\n", __LINE__, #x);                          \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
#ifdef TEST_NATIVE_SCOPE
constexpr int w = 320, h = 180;
#else
constexpr int w = 1280, h = 720;
#endif
struct OfxPropertySetStruct {
    void *instance = nullptr;
    bool choice = false;
    double number = 0;
    std::map<std::string, std::string> strings;
    std::vector<float> pixels;
};
struct OfxParamStruct {
    OfxPropertySetStruct props;
};
struct OfxParamSetStruct {
    std::map<std::string, OfxParamStruct> params;
};
struct OfxImageClipStruct {
    OfxPropertySetStruct props;
};
struct OfxImageEffectStruct {
    OfxPropertySetStruct props;
    OfxParamSetStruct controls;
    std::map<std::string, OfxImageClipStruct> clips;
};
using Props = OfxPropertySetHandle;
using Param = OfxParamHandle;
using Effect = OfxImageEffectHandle;
OfxPropertySuiteV1 properties{};
OfxImageEffectSuiteV1 images{};
OfxParameterSuiteV1 params{};
const void *suites(Props, const char *name, int v) {
    if (v != 1)
        return nullptr;
#if defined(TEST_TIMELINE) || defined(TEST_NATIVE_SCOPE)
    if (!strcmp(name, kOfxTimeLineSuite))
        return &clockSuite;
#endif
    if (!strcmp(name, kOfxPropertySuite))
        return &properties;
    if (!strcmp(name, kOfxImageEffectSuite))
        return &images;
    if (!strcmp(name, kOfxParameterSuite))
        return &params;
    return nullptr;
}
void get(Param p, va_list a) {
    if (p->props.choice)
        *va_arg(a, int *) = int(p->props.number);
    else
        *va_arg(a, double *) = p->props.number;
}
int current(Param p, ...) {
    va_list a;
    va_start(a, p);
    get(p, a);
    va_end(a);
    return 0;
}
int atTime(Param p, double t, ...) {
    va_list a;
    va_start(a, t);
    get(p, a);
    va_end(a);
    return 0;
}
int set(Param p, ...) {
    va_list a;
    va_start(a, p);
    p->props.number = p->props.choice ? va_arg(a, int) : va_arg(a, double);
    va_end(a);
    return 0;
}
void setup() {
    images.getPropertySet = [](Effect e, Props *p) {
        *p = &e->props;
        return 0;
    };
    images.getParamSet = [](Effect e, OfxParamSetHandle *p) {
        *p = &e->controls;
        return 0;
    };
    images.clipDefine = [](Effect e, const char *n, Props *p) {
        *p = &e->clips[n].props;
        (*p)->pixels.resize(w * h * 4);
        (*p)->strings[kOfxImageEffectPropComponents] = kOfxImageComponentRGBA;
        (*p)->strings[kOfxImageEffectPropPixelDepth] = kOfxBitDepthFloat;
        return 0;
    };
    images.clipGetHandle = [](Effect e, const char *n, OfxImageClipHandle *c, Props *) {
        *c = &e->clips.at(n);
        return 0;
    };
    images.clipGetImage = [](OfxImageClipHandle c, double, const OfxRectD *, Props *p) {
        *p = &c->props;
        return 0;
    };
    images.clipReleaseImage = [](Props) { return 0; };
    images.abort = [](Effect) { return 0; };
    properties.propSetString = [](Props p, const char *key, int index, const char *val) {
        if (index == 0)
            p->strings[key] = val;
        return 0;
    };
    properties.propSetInt = [](Props p, const char *key, int, int v) {
        if (!strcmp(key, kOfxParamPropDefault))
            p->number = v;
        return 0;
    };
    properties.propSetDouble = [](Props p, const char *key, int, double v) {
        if (!strcmp(key, kOfxParamPropDefault))
            p->number = v;
        return 0;
    };
    properties.propGetString = [](Props p, const char *key, int, char **v) {
        *v = p->strings.at(key).data();
        return 0;
    };
    properties.propGetDouble = [](Props p, const char *key, int, double *v) {
        if (!strcmp(key, kOfxImageEffectPropFrameRate)) {
            *v = 24;
            return 0;
        }
        REQUIRE(!strcmp(key, kOfxPropTime));
        *v = p->number;
        return 0;
    };
    properties.propGetInt = [](Props, const char *key, int, int *v) {
        REQUIRE(!strcmp(key, kOfxImagePropRowBytes));
        *v = w * 4 * sizeof(float);
        return 0;
    };
    properties.propGetIntN = [](Props, const char *key, int count, int *v) {
        REQUIRE(count == 4 &&
                (!strcmp(key, kOfxImagePropBounds) || !strcmp(key, kOfxImageEffectPropRenderWindow)));
        v[0] = v[1] = 0;
        v[2] = w;
        v[3] = h;
        return 0;
    };
    properties.propGetPointer = [](Props p, const char *key, int, void **v) {
        if (!strcmp(key, kOfxPropInstanceData)) {
            *v = p->instance;
            return 0;
        }
        REQUIRE(!strcmp(key, kOfxImagePropData));
        *v = p->pixels.data();
        return 0;
    };
    properties.propSetPointer = [](Props p, const char *, int, void *v) {
        p->instance = v;
        return 0;
    };
    params.paramDefine = [](OfxParamSetHandle s, const char *type, const char *name, Props *p) {
        *p = &s->params[name].props;
        (*p)->choice = !strcmp(type, kOfxParamTypeChoice);
        return 0;
    };
    params.paramGetHandle = [](OfxParamSetHandle s, const char *name, Param *p, Props *) {
        *p = &s->params.at(name);
        return 0;
    };
    params.paramGetValue = current;
    params.paramGetValueAtTime = atTime;
    params.paramSetValue = set;
}
int main(int argc, char **argv) {
#ifdef TEST_NATIVE_SCOPE
    startApp();
#endif
#if defined(TEST_TIMELINE) || defined(TEST_NATIVE_SCOPE)
    clockSuite.getTimeBounds = [](void *, double *first, double *last) {
        *first = 86400;
#ifdef TEST_NATIVE_SCOPE
        *last = 86519;
#else
        *last = 87119;
#endif
        return kOfxStatOK;
    };
    clockSuite.getTime = [](void *, double *t) {
        *t = playhead;
        return kOfxStatOK;
    };
#endif
#ifdef TEST_TIMELINE
    auto *plug = OfxGetPlugin(0);
#else
    REQUIRE(argc == 2 || argc == 3);
    void *module = dlopen(argv[1], RTLD_LOCAL | RTLD_NOW);
    if (!module)
        std::fprintf(stderr, "%s\n", dlerror());
    REQUIRE(module);
    auto lookup = reinterpret_cast<OfxPlugin *(*)(int)>(dlsym(module, "OfxGetPlugin"));
    REQUIRE(lookup);
    auto *plug = lookup(0);
#endif
    REQUIRE(plug && !strcmp(plug->pluginIdentifier, "audio.dcine.lightbudget"));
    OfxImageEffectStruct e;
    OfxPropertySetStruct args;
    setup();
    OfxHost host{&e.props, suites};
    plug->setHost(&host);
    auto call = [&](const char *action) {
        REQUIRE(plug->mainEntry(action, &e, &args, nullptr) == kOfxStatOK);
    };
    call(kOfxActionLoad);
    call(kOfxActionDescribe);
    call(kOfxImageEffectActionDescribeInContext);
    REQUIRE(e.controls.params.size() == 11);
    for (auto name : {"scope", "scopeHelp", "profile", "encoding", "view", "peak", "mean", "floor",
                      "diffuse", "extra", "white"})
        REQUIRE(!e.controls.params.at(name).props.strings.at(kOfxPropLabel).empty());
    // Resolve requires explicit success for instance creation before any render.
    REQUIRE(plug->mainEntry(kOfxActionCreateInstance, &e, nullptr, nullptr) == kOfxStatOK);
    auto &src = e.clips.at("Source").props.pixels;
    auto &out = e.clips.at("Output").props.pixels;
#ifdef TEST_NATIVE_SCOPE
    args.strings[kOfxPropName] = "scope";
    args.strings[kOfxPropChangeReason] = kOfxChangeUserEdited;
    args.number = playhead;
    call(kOfxActionInstanceChanged);
    // Feed the native scope a tagged PQ signal matching the illustrated walkthrough.
    auto pq = [](double nits) {
        double v = std::pow(nits / 10000, 2610. / 16384.);
        return float(std::pow((3424. + 2413. * 32 * v) / (4096. + 2392. * 32 * v), 2523. / 32));
    };
    set(&e.controls.params.at("encoding"), 0);
    auto drawFrame = [&](int f) {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                auto p = &src[4 * (y * w + x)];
                double r = std::hypot(x - (60 + 1.6 * f), y - h / 2);
                p[0] = p[1] = p[2] =
                    pq(6 + (90 + 65 * std::sin(f * .11) + f * .9) * std::exp(-r * r / (900 + f * 8)));
                p[3] = 1;
            }
        }
        args.number = 86400 + f;
        call(kOfxImageEffectActionRender);
        REQUIRE(out == src);
    };
    for (int f = 0; f < 120; ++f)
        if (f < 48 || f >= 72)
            drawFrame(f);
    // Three playhead moves, zero renders. The middle one lands in an unanalysed gap.
    pumpScope(); // Let the asynchronous window creation register its timer.
    playhead = 86490;
    REQUIRE(captureScope("timeline-late.png", 90. / 119));
    playhead = 86460;
    REQUIRE(captureScope("timeline-gap.png", 60. / 119));
    playhead = 86421;
    REQUIRE(captureScope("timeline-early.png", 21. / 119));
    for (int f = 48; f < 72; ++f)
        drawFrame(f);
    playhead = 86490;
    REQUIRE(captureScope("scope.png", 90. / 119));
    if (argc == 3) {
        // Measure the same ten-percent white patch through the shipped 1D LUT.
        std::ifstream cube(argv[2]);
        std::string row;
        for (int i = 0; i < 4; ++i)
            REQUIRE(std::getline(cube, row));
        std::vector<double> lut;
        double red, green, blue;
        while (cube >> red >> green >> blue) {
            REQUIRE(red == green && red == blue);
            lut.push_back(red);
        }
        REQUIRE(lut.size() == 4096);
        auto code = pq(100);
        double index = code * 4095;
        auto lo = size_t(index);
        float mapped = lut[lo] + (index - lo) * (lut[lo + 1] - lut[lo]);
        REQUIRE(std::abs(mapped - pq(48)) < 0.00001);
        for (bool apply : {false, true}) {
            for (int i = 0; i < w * h; ++i)
                for (int c = 0; c < 3; ++c)
                    src[4 * i + c] = i % w < w / 10 ? (apply ? mapped : code) : 0;
            for (int i = 0; i < 120; ++i) {
                args.number = 86400 + i;
                call(kOfxImageEffectActionRender);
                REQUIRE(out == src);
            }
            REQUIRE(captureScope(apply ? "pq-48.png" : "pq-100.png", 90. / 119));
        }
    }
    // A large 100-nit end card can exceed the mean and highlight limits at modest peak.
    for (int i = 0; i < w * h; ++i)
        for (int c = 0; c < 3; ++c)
            src[4 * i + c] = i % w < w * 3 / 5 ? pq(100) : 0;
    for (int i = 75; i < 100; ++i) {
        args.number = 86400 + i;
        call(kOfxImageEffectActionRender);
        REQUIRE(out == src);
    }
    REQUIRE(captureScope("end-card.png", 90. / 119));
    set(&e.controls.params.at("view"), 2);
    args.strings[kOfxPropName] = "scopeHelp";
    call(kOfxActionInstanceChanged);
    REQUIRE(e.controls.params.at("view").props.number == 2);
    REQUIRE(captureScope("scope-help.png", -1));
#else
    // A 280-nit patch occupies exactly 10 percent of a black PQ frame.
    double v = std::pow(.028, 2610. / 16384.);
    float code = std::pow((3424. / 4096 + 2413. / 128 * v) / (1 + 2392. / 128 * v), 2523. / 32);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float *p = &src[4 * (y * w + x)];
            p[0] = p[1] = p[2] = (x >= 800 && x < 1120 && y >= 216 && y < 504) ? code : 0;
            p[3] = 1;
        }
    std::printf("%s   10%% patch at 280 nits, mean 28 nits\n",
                e.props.strings.at(kOfxPropLabel).c_str());
#ifdef TEST_TIMELINE
    args.strings[kOfxPropName] = "scope";
    args.strings[kOfxPropChangeReason] = kOfxChangeUserEdited;
    args.number = playhead;
    call(kOfxActionInstanceChanged);
    REQUIRE(scope && scope->cursor == 86400);
    auto request = [&](int frame) {
        args.number = frame;
        call(kOfxImageEffectActionRender);
        REQUIRE(out == src);
        scope->refresh();
    };
    request(86400);
    request(86401);
    request(86700);
    scope->viewport(24);
    REQUIRE(scope->first == 86400 && scope->last == 87119 && scope->cursor == 86400);
    for (int t : {86700, 86402, 86401, 86400}) {
        playhead = t;
        scope->feed->pollClock();
        scope->refresh();
        REQUIRE(scope->cursor == t && scope->history.samples.size() == 3);
        std::printf("  %s   %s   %zu stored frames\n", cinema::timeLabel(t, 24).c_str(),
                    scope->history.samples.count(t) ? "measured" : "gap", scope->history.samples.size());
    }
    std::fill(src.begin(), src.end(), 0);
    request(86401);
    REQUIRE(scope->history.samples.at(86401).value(0) == 0);
    REQUIRE(scope->history.samples.at(86400).value(0) > 279);
    REQUIRE(scope->history.samples.at(86700).value(0) > 279);
    REQUIRE(scope->history.over == 2 && scope->cursor == 86400);
    scope->feed->active = false;
    scope.reset();
    call(kOfxActionInstanceChanged);
    REQUIRE(scope && scope->history.samples.size() == 3);
#else
    auto render = [&](const char *name, bool over) {
        call(kOfxImageEffectActionRender);
        // Validate the rendered panel's red/green status bar and the unchanged patch.
        auto *mark = &out[4 * ((h - 21) * w + 19)];
        REQUIRE((over ? mark[0] > mark[1] : mark[1] > mark[0]) && out[4 * (300 * w + 900)] == code);
        std::printf("  %-18s %s\n", name, over ? "OVER BUDGET" : "WITHIN LIMITS");
        FILE *f = std::fopen(name, "wb");
        REQUIRE(f);
        std::fprintf(f, "P6\n%d %d\n255\n", w, h);
        for (int y = h - 1; y >= 0; y--)
            for (int x = 0; x < w; x++)
                for (int k = 0; k < 3; k++)
                    std::fputc(int(255 * std::clamp(out[4 * (y * w + x) + k] * 1.85f, 0.f, 1.f)), f);
        REQUIRE(std::fclose(f) == 0);
    };
    REQUIRE(e.controls.params.at("view").props.number == 4);
    call(kOfxImageEffectActionRender);
    REQUIRE(out == src);
    set(&e.controls.params.at("view"), 0);
    render("Lightsteering.ppm", true);
    args.strings[kOfxPropName] = "profile";
    args.strings[kOfxPropChangeReason] = kOfxChangeUserEdited;
    set(&e.controls.params.at("profile"), 1);
    call(kOfxActionInstanceChanged);
    render("DCI-LED.ppm", false);
    set(&e.controls.params.at("view"), 4);
    call(kOfxImageEffectActionRender);
    REQUIRE(out == src);
    std::puts("  Pass-through identical");
#endif
#endif
    REQUIRE(plug->mainEntry(kOfxActionDestroyInstance, &e, nullptr, nullptr) == kOfxStatOK);
#ifdef TEST_NATIVE_SCOPE
    pumpScope();
#endif
    REQUIRE(plug->mainEntry(kOfxActionUnload, nullptr, nullptr, nullptr) == kOfxStatOK);
#ifdef TEST_TIMELINE
    REQUIRE(scope->feed->dead);
    scope.reset();
#else
    dlclose(module);
#endif
}
