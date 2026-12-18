// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "Render.h"
#include "../shared/Telemetry.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include "ofxImageEffect.h"
#include "ofxTimeLine.h"
#ifdef DCINE_SCOPE
#include <thread>
#endif
namespace {
using namespace cinema;
using Effect = OfxImageEffectHandle;
using Props = OfxPropertySetHandle;
OfxHost *host;
OfxMultiThreadSuiteV1 *threads;
struct HostSchedule {
    template <class Worker> void operator()(Worker &work) const {
#ifdef _WIN32
        // Resolve may serialize OFX multiThread on Windows. Use bounded native
        // pool work for independent bands. No worker may call into the host.
        const auto lanes = std::min(12u, std::max(1u, std::thread::hardware_concurrency() / 2));
        if (lanes > 1) {
            struct Batch {
                Worker &fn;
                unsigned count;
                std::atomic<unsigned> next{0};
                void run() {
                    for (auto i = next.fetch_add(1); i < count; i = next.fetch_add(1))
                        fn(i, count);
                }
            } batch{work, lanes};
            auto run = [](PTP_CALLBACK_INSTANCE, void *p, PTP_WORK) { static_cast<Batch *>(p)->run(); };
            if (auto job = CreateThreadpoolWork(run, &batch, nullptr)) {
                for (unsigned i = 1; i < lanes; ++i)
                    SubmitThreadpoolWork(job);
                batch.run();
                WaitForThreadpoolWorkCallbacks(job, TRUE);
                CloseThreadpoolWork(job);
                return;
            }
        }
#else
        unsigned cpus = 1;
        if (threads && threads->multiThreadNumCPUs(&cpus) == kOfxStatOK && cpus > 1) {
            auto run = [](unsigned index, unsigned count, void *ptr) {
                (*static_cast<Worker *>(ptr))(index, count);
            };
            if (threads->multiThread(run, std::min(16u, cpus), &work) == kOfxStatOK)
                return;
        }
#endif
        work(0, 1);
    }
};
OfxImageEffectSuiteV1 *fx;
OfxPropertySuiteV1 *prop;
OfxParameterSuiteV1 *parameters;
void setHost(OfxHost *h) {
    host = h;
}
void check(OfxStatus s) {
    if (s != kOfxStatOK)
        throw s;
}
bool same(const char *a, const char *b) {
    return a && b && std::strcmp(a, b) == 0;
}
void describe(Effect e) {
    Props p;
    check(fx->getPropertySet(e, &p));
    prop->propSetString(p, kOfxPropLabel, 0, "D-Cine Light Budget");
    prop->propSetString(
        p, kOfxPropPluginDescription, 0,
        "D-Cine Light Budget v" DCINE_VERSION
        " · Independent guidance for HDR pre-show trims on DCI HDR projectors and direct-view LED screens. "
        "It does not replace the Barco HDR Lightbox LSB-430. Verify the grade in a cinema grading suite. "
        "Open source (MIT). https://github.com/jamiegau/d-cine-vst");
    prop->propSetString(p, kOfxImageEffectPluginPropGrouping, 0, "D-Cine");
    prop->propSetString(p, kOfxImageEffectPropSupportedContexts, 0, kOfxImageEffectContextFilter);
    prop->propSetString(p, kOfxImageEffectPropSupportedPixelDepths, 0, kOfxBitDepthFloat);
    prop->propSetString(p, kOfxImageEffectPluginRenderThreadSafety, 0, kOfxImageEffectRenderFullySafe);
    prop->propSetInt(p, kOfxImageEffectPluginPropHostFrameThreading, 0, 0);
    prop->propSetInt(p, kOfxImageEffectPropSupportsTiles, 0, 0);
    prop->propSetInt(p, kOfxImageEffectPropSupportsMultiResolution, 0, 0);
}
OfxParamSetHandle params(Effect e) {
    OfxParamSetHandle p;
    check(fx->getParamSet(e, &p));
    return p;
}
OfxParamHandle param(Effect e, const char *name) {
    OfxParamHandle p;
    check(parameters->paramGetHandle(params(e), name, &p, nullptr));
    return p;
}
template <class T> T value(Effect e, const char *key, double t) {
    T v;
    check(parameters->paramGetValueAtTime(param(e, key), t, &v));
    return v;
}
OfxTimeLineSuiteV1 *timeline;
bool validFrame(double t) {
    // Reject infinite OFX domains, sentinels and malformed host times before rounding.
    return std::isfinite(t) && std::abs(t) < 1e10;
}
bool bounds(Effect e, double &start, double &end) {
    return timeline && timeline->getTimeBounds && timeline->getTimeBounds(e, &start, &end) == kOfxStatOK &&
           validFrame(start) && validFrame(end) && end > start && end - start < 1e8;
}
double timelineSeconds(Effect e) {
    double first = 0, last = 0, fps = 0;
    Props props = nullptr;
    if (!bounds(e, first, last) || fx->getPropertySet(e, &props) != kOfxStatOK || !props ||
        prop->propGetDouble(props, kOfxImageEffectPropFrameRate, 0, &fps) != kOfxStatOK ||
        !(fps > 0 && fps < 1000))
        return 0;
    return (last - first + 1) / fps;
}
#ifdef DCINE_SCOPE
using Session = std::shared_ptr<Feed>;
void connectClock(Effect e, Props args, const Session &feed) {
    double t = 0, start = 0, end = 0;
    if (prop->propGetDouble(args, kOfxPropTime, 0, &t) != kOfxStatOK || !validFrame(t))
        t = 0;
    std::optional<Range> range;
    if (bounds(e, start, end))
        range = Range{std::llround(start), std::llround(end)};
    feed->locate(std::llround(t), range);
    if (timeline && timeline->getTime && !feed->readClock) {
        // Poll the read-only clock on the same
        // thread as the Inspector action, including when no render is requested.
        feed->readClock = [e, owner = std::this_thread::get_id()]() -> std::optional<FrameNo> {
            double now = 0;
            if (std::this_thread::get_id() != owner || timeline->getTime(e, &now) != kOfxStatOK ||
                !validFrame(now))
                return {};
            return std::llround(now);
        };
    }
    feed->pollClock();
}
Props propsOf(Effect e) {
    Props p;
    check(fx->getPropertySet(e, &p));
    return p;
}
Session *session(Effect e) {
    void *raw = nullptr;
    check(prop->propGetPointer(propsOf(e), kOfxPropInstanceData, 0, &raw));
    return static_cast<Session *>(raw);
}
#endif
void context(Effect e) {
    for (auto name : {"Source", "Output"}) {
        Props p;
        check(fx->clipDefine(e, name, &p));
        prop->propSetString(p, kOfxImageEffectPropSupportedComponents, 0, kOfxImageComponentRGBA);
        prop->propSetInt(p, kOfxImageEffectPropSupportsTiles, 0, 0);
    }
    auto define = [&](const char *type, const char *name, const char *title) {
        Props p;
        check(parameters->paramDefine(params(e), type, name, &p));
        prop->propSetString(p, kOfxPropLabel, 0, title);
        prop->propSetInt(p, kOfxParamPropAnimates, 0, 0);
        return p;
    };
    auto list = [&](const char *name, const char *title, std::initializer_list<const char *> options) {
        Props p = define(kOfxParamTypeChoice, name, title);
        int i = 0;
        for (auto item : options)
            prop->propSetString(p, kOfxParamPropChoiceOption, i++, item);
        int initial = 0;
#ifdef DCINE_SCOPE
        if (same(name, "view"))
            initial = 4;
#endif
        prop->propSetInt(p, kOfxParamPropDefault, 0, initial);
    };
#ifdef DCINE_SCOPE
    define(kOfxParamTypePushButton, "scope", "Open Light Budget Scope");
    define(kOfxParamTypePushButton, "scopeHelp", "Light Budget Help");
#endif
    list(
        "profile", "Load starting values",
        {"Barco Lightsteering (estimate)", "DCI HDR / LED 299.6", "SDR cinema 48", "HDR 108", "Custom"});
    list("encoding", "Input (full range)",
         {"PQ / Rec.2020", "PQ / P3-D65", "PQ / XYZ", "Linear / Rec.2020", "Linear / P3-D65",
          "Gamma 2.6 / P3-D65"});
    list("view", "Display",
         {"Budget panel", "Limits and panel", "False colour and panel", "Limits only", "Pass through"});
    auto number = [&](const char *name, const char *title, double initial, double lo, double hi,
                      int decimals = 1) {
        Props p = define(kOfxParamTypeDouble, name, title);
        prop->propSetDouble(p, kOfxParamPropDefault, 0, initial);
        for (auto key : {kOfxParamPropMin, kOfxParamPropDisplayMin})
            prop->propSetDouble(p, key, 0, lo);
        for (auto key : {kOfxParamPropMax, kOfxParamPropDisplayMax})
            prop->propSetDouble(p, key, 0, hi);
        prop->propSetInt(p, kOfxParamPropDigits, 0, decimals);
    };
    auto p = profiles[0];
    number("peak", "Peak (nits)", p.peak, 1, 10000, 2);
    number("mean", "Frame mean limit (nits)", p.average, 1, 10000, 2);
    number("floor", "Active black (nits)", p.black, 0, 1, 4);
    number("diffuse", "Diffuse white (nits)", p.diffuse, 0, 10000);
    number("extra", "Highlight budget (0 disables)", p.highlights, 0, 10000);
    number("white", "Linear 1.0 (nits)", 100, 1, 10000);
}
void changed(Effect e, Props args) {
    char *key = nullptr, *reason = nullptr;
    prop->propGetString(args, kOfxPropName, 0, &key);
    prop->propGetString(args, kOfxPropChangeReason, 0, &reason);
#ifdef DCINE_SCOPE
    if (same(reason, kOfxChangeTime)) {
        double t;
        if (prop->propGetDouble(args, kOfxPropTime, 0, &t) == kOfxStatOK && validFrame(t))
            (*session(e))->seek(std::llround(t));
        return;
    }
    bool help = same(key, "scopeHelp");
    if (same(reason, kOfxChangeUserEdited) && (same(key, "scope") || help)) {
        auto feed = *session(e);
        feed->showHelp = help;
        if (!feed->active.exchange(true)) {
            connectClock(e, args, feed);
            openScope(feed);
        } else
            feed->raise = true;
        if (!help)
            check(parameters->paramSetValue(param(e, "view"), 4));
        return;
    }
#endif
    if (!same(reason, kOfxChangeUserEdited) || !same(key, "profile"))
        return;
    int index;
    check(parameters->paramGetValue(param(e, "profile"), &index));
    if (index < 0 || index >= 4)
        return;
    auto p = profiles[index];
    parameters->paramSetValue(param(e, "peak"), p.peak);
    parameters->paramSetValue(param(e, "mean"), p.average);
    parameters->paramSetValue(param(e, "floor"), p.black);
    parameters->paramSetValue(param(e, "diffuse"), p.diffuse);
    parameters->paramSetValue(param(e, "extra"), p.highlights);
}
struct Frame : Image {
    Props handle = nullptr;
    ~Frame() {
        if (handle)
            fx->clipReleaseImage(handle);
    }
    void get(Effect e, const char *name, double t) {
        OfxImageClipHandle clip;
        check(fx->clipGetHandle(e, name, &clip, nullptr));
        check(fx->clipGetImage(clip, t, nullptr, &handle));
        void *addr;
        check(prop->propGetPointer(handle, kOfxImagePropData, 0, &addr));
        data = static_cast<float *>(addr);
        check(prop->propGetIntN(handle, kOfxImagePropBounds, 4, bounds));
        check(prop->propGetInt(handle, kOfxImagePropRowBytes, 0, &stride));
        char *depth, *components;
        check(prop->propGetString(handle, kOfxImageEffectPropPixelDepth, 0, &depth));
        check(prop->propGetString(handle, kOfxImageEffectPropComponents, 0, &components));
        if (!data || !same(depth, kOfxBitDepthFloat) || !same(components, kOfxImageComponentRGBA))
            throw OfxStatus(kOfxStatErrFormat);
    }
};
void render(Effect e, Props args) {
    double t;
    int area[4];
    check(prop->propGetDouble(args, kOfxPropTime, 0, &t));
    check(prop->propGetIntN(args, kOfxImageEffectPropRenderWindow, 4, area));
#ifdef DCINE_SCOPE
    auto feed = *session(e);
    if (!validFrame(t))
        throw OfxStatus(kOfxStatErrValue);
    const auto frame = std::llround(t);
    const auto request = feed->active ? feed->begin(frame) : 0;
#endif
    Frame src, dst;
    src.get(e, "Source", t);
    dst.get(e, "Output", t);
    auto val = [&](const char *key) { return value<double>(e, key, t); };
    int view = value<int>(e, "view", t), profile = value<int>(e, "profile", t);
    Decoder decode{value<int>(e, "encoding", t), val("white")};
    Limits l{val("peak"), val("mean"), val("floor"), val("diffuse"), val("extra")};
    std::unique_ptr<MapBuilder> map;
#ifdef DCINE_SCOPE
    if (request)
        map = std::make_unique<MapBuilder>();
#endif
#ifdef _WIN32
    if (fx->abort(e))
        return;
    auto stop = [] { return false; };
#else
    auto stop = [e] { return fx->abort(e); };
#endif
    auto stats = processFrame(src, dst, area, decode, l, profile, view, stop, HostSchedule{}, map.get());
#ifdef DCINE_SCOPE
    int w = dst.bounds[2] - dst.bounds[0], h = dst.bounds[3] - dst.bounds[1];
    if (map && stats.n && stats.n == uint64_t(w) * h && !fx->abort(e)) {
        double fps = 24;
        prop->propGetDouble(propsOf(e), kOfxImageEffectPropFrameRate, 0, &fps);
        if (!(fps > 0 && fps < 1000))
            fps = 24;
        feed->publish(
            {frame, fps, w, h, decode.input, profile, decode.white, stats, map->finish(l), request});
    }
#endif
}
OfxStatus entry(const char *action, const void *handle, Props args, Props) {
    try {
        Effect e = (Effect)handle;
        if (same(action, kOfxActionLoad)) {
            timeline = (OfxTimeLineSuiteV1 *)host->fetchSuite(host->host, kOfxTimeLineSuite, 1);
            threads = (OfxMultiThreadSuiteV1 *)host->fetchSuite(host->host, kOfxMultiThreadSuite, 1);
            fx = (OfxImageEffectSuiteV1 *)host->fetchSuite(host->host, kOfxImageEffectSuite, 1);
            prop = (OfxPropertySuiteV1 *)host->fetchSuite(host->host, kOfxPropertySuite, 1);
            parameters = (OfxParameterSuiteV1 *)host->fetchSuite(host->host, kOfxParameterSuite, 1);
            if (!fx || !prop || !parameters)
                return kOfxStatErrMissingHostFeature;
        } else if (same(action, kOfxActionDescribe))
            describe(e);
        else if (same(action, kOfxImageEffectActionDescribeInContext))
            context(e);
        else if (same(action, kOfxActionCreateInstance) || same(action, kOfxActionDestroyInstance) ||
                 same(action, kOfxActionUnload)) {
#ifdef DCINE_SCOPE
            if (same(action, kOfxActionCreateInstance)) {
                auto slot = std::make_unique<Session>(std::make_shared<Feed>());
                check(prop->propSetPointer(propsOf(e), kOfxPropInstanceData, 0, slot.get()));
                slot.release();
            } else if (same(action, kOfxActionDestroyInstance)) {
                std::unique_ptr<Session> slot(session(e));
                if (slot)
                    (*slot)->disconnect();
                prop->propSetPointer(propsOf(e), kOfxPropInstanceData, 0, nullptr);
            }
#endif
            if (same(action, kOfxActionCreateInstance))
                dcine::telemetry::loaded("light-budget", timelineSeconds(e));
            return kOfxStatOK;
        } else if (same(action, kOfxActionInstanceChanged))
            changed(e, args);
        else if (same(action, kOfxImageEffectActionRender))
            render(e, args);
        else
            return kOfxStatReplyDefault;
        return kOfxStatOK;
    } catch (OfxStatus s) {
        return s;
    } catch (...) {
        return kOfxStatFailed;
    }
}
OfxPlugin plugin{kOfxImageEffectPluginApi, 1, "audio.dcine.lightbudget", 1, 7, setHost, entry};
} // namespace
extern "C" {
OfxExport int OfxGetNumberOfPlugins() {
    return 1;
}
OfxExport OfxPlugin *OfxGetPlugin(int i) {
    return i == 0 ? &plugin : nullptr;
}
}
