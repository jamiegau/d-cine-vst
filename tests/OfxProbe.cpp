// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
// Minimal single-frame OpenFX host for the D-Cine effect. Uses the public
// plugin ABI only. No pixel analysis or drawing code is linked into this test.
#include "ofxImageEffect.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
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
constexpr int w = 1280, h = 720;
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
    properties.propGetDouble = [](Props, const char *key, int, double *v) {
        REQUIRE(!strcmp(key, kOfxPropTime));
        *v = 0;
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
    REQUIRE(argc == 2);
    void *module = dlopen(argv[1], RTLD_LOCAL | RTLD_NOW);
    if (!module)
        std::fprintf(stderr, "%s\n", dlerror());
    REQUIRE(module);
    auto lookup = reinterpret_cast<OfxPlugin *(*)(int)>(dlsym(module, "OfxGetPlugin"));
    REQUIRE(lookup);
    auto *plug = lookup(0);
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
    REQUIRE(e.controls.params.size() == 10);
    for (auto name :
         {"profile", "encoding", "view", "peak", "mean", "floor", "diffuse", "extra", "white"})
        REQUIRE(!e.controls.params.at(name).props.strings.at(kOfxPropLabel).empty());
    // Resolve requires explicit success for instance creation before any render.
    REQUIRE(plug->mainEntry(kOfxActionCreateInstance, &e, nullptr, nullptr) == kOfxStatOK);
    auto &src = e.clips.at("Source").props.pixels;
    auto &out = e.clips.at("Output").props.pixels;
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
    REQUIRE(plug->mainEntry(kOfxActionDestroyInstance, &e, nullptr, nullptr) == kOfxStatOK);
    REQUIRE(plug->mainEntry(kOfxActionUnload, nullptr, nullptr, nullptr) == kOfxStatOK);
    dlclose(module);
}
