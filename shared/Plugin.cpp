// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#include "Panel.h"
#include "Telemetry.h"
#include "base/source/fstreamer.h"
#include "loudness-meter/LeqM.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "stereo-upmix/Upmix.h"

namespace dcine {
class Plugin final : public SingleComponentEffect {
    Display display;
    std::array<double, Count> values = defaults;
#ifdef DCineUpmix
    Upmix dsp;
#else
    Meter dsp{&display.history};
    int measuredChannels = 0;
    bool wasPlaying = false;
    int64 previousPosition = 0;
    bool clearRequested = false;
#endif
    void range(ParamID id, const TChar *name, const TChar *unit, double lo, double hi, double initial,
               int steps = 0, int flags = ParameterInfo::kCanAutomate) {
        auto *param = new RangeParameter(name, id, unit, lo, hi, initial, steps, flags);
        param->setPrecision(1);
        parameters.addParameter(param);
    }
    void list(ParamID id, const TChar *name, std::initializer_list<const TChar *> labels,
              double initial = 0) {
        auto *p = new StringListParameter(name, id);
        for (auto *label : labels)
            p->appendString(label);
        p->getInfo().defaultNormalizedValue = initial;
        p->setNormalized(initial);
        parameters.addParameter(p);
    }
    void update(ParamID id, double v) {
        if (id >= Count || !std::isfinite(v))
            return;
#ifndef DCineUpmix
        if ((id == Clear || id == LFE) && values[id] != v)
            clearRequested = true;
#endif
        values[id] = std::clamp(v, 0., 1.);
    }

  public:
    static FUnknown *create(void *) { return static_cast<IAudioProcessor *>(new Plugin); }
    tresult PLUGIN_API initialize(FUnknown *host) override {
        auto result = SingleComponentEffect::initialize(host);
        if (result != kResultOk)
            return result;
        addAudioInput(STR16("Input"), SpeakerArr::kStereo);
        range(Bypass, STR16("Bypass"), nullptr, 0, 1, 0, 1,
              ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass);
#ifdef DCineUpmix
        addAudioOutput(STR16("Cinema 5.1"), SpeakerArr::k51);
        list(Program, STR16("Profile"),
             {STR16("Adverts"), STR16("Narrative"), STR16("Music"), STR16("Wide"),
              STR16("Full-band centre")});
        range(Focus, STR16("Centre extraction"), STR16("%"), 0, 150, 100);
        range(Room, STR16("Surround level"), STR16("%"), 0, 150, 100);
        range(Bass, STR16("LFE send"), STR16("%"), 0, 100, 0);
        range(Trim, STR16("Output trim"), STR16("dB"), -24, 0, -6);
        list(Monitor, STR16("Monitor"),
             {STR16("Mix"), STR16("Centre"), STR16("Front L/R"), STR16("Surrounds")});
#else
        addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
        processContextRequirements.needTransportState();
        range(Target, STR16("Target"), STR16("dB"), 70, 94, 82);
        list(Mode, STR16("Measure"), {STR16("Follow transport"), STR16("Manual run"), STR16("Hold")});
        range(Clear, STR16("Reset on toggle"), nullptr, 0, 1, 0, 1);
        list(LFE, STR16("LFE calibration"), {STR16("+10 dB"), STR16("Unity"), STR16("Exclude")});
        list(ShortTime, STR16("Short Time"),
             {STR16("400 ms"), STR16("1 s"), STR16("2 s"), STR16("3 s"), STR16("10 s"), STR16("30 s"),
              STR16("1 min"), STR16("2 min")},
             defaults[ShortTime]);
        list(NewPass, STR16("On transport restart"), {STR16("Accumulate"), STR16("New pass")});
        range(Integrated, STR16("Long Term Leq(m)"), STR16("dB"), 0, 130, 0, 0,
              ParameterInfo::kIsReadOnly);
        range(Recent, STR16("Short Term Leq(m)"), STR16("dB"), 0, 130, 0, 0, ParameterInfo::kIsReadOnly);
        range(Duration, STR16("Duration"), STR16("s"), 0, 86400, 0, 0, ParameterInfo::kIsReadOnly);
        range(Peak, STR16("Sample peak"), STR16("dBFS"), -120, 12, -120, 0, ParameterInfo::kIsReadOnly);
        range(Momentary, STR16("Momentary Leq(m)"), STR16("dB"), 0, 130, 0, 0,
              ParameterInfo::kIsReadOnly);
        range(MomentaryMax, STR16("Max momentary Leq(m)"), STR16("dB"), 0, 130, 0, 0,
              ParameterInfo::kIsReadOnly);
        range(Instant, STR16("Instant Leq(m) 50 ms"), STR16("dB"), 0, 130, 0, 0,
              ParameterInfo::kIsReadOnly);
        for (int id = Integrated; id <= Instant; ++id)
            display.meters[id - Integrated] = id == Duration ? 0 : -120;
#endif
        dsp.prepare(48000);
#ifdef DCineUpmix
        telemetry::loaded("upmix");
#else
        telemetry::loaded("leqm");
#endif
        return kResultOk;
    }
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement *in, int32 ni, SpeakerArrangement *out,
                                          int32 no) override {
        if (ni != 1 || no != 1 || !in || !out)
            return kResultFalse;
        using namespace SpeakerArr;
#ifdef DCineUpmix
        if ((*in != kStereo && *in != k51) || *out != k51)
            return kResultFalse;
#else
        if (*in != *out || (*in != kMono && *in != kStereo && *in != k51 && *in != k71Music))
            return kResultFalse;
#endif
        return SingleComponentEffect::setBusArrangements(in, ni, out, no);
    }
    tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override {
        auto result = SingleComponentEffect::setupProcessing(setup);
#ifndef DCineUpmix
        // A host can renegotiate its buffer size on resume. Preserve the pass
        // when the sample clock is unchanged. initialize() prepared 48 kHz.
        if (dsp.rate == setup.sampleRate)
            return result;
#endif
        if (result == kResultOk)
            dsp.prepare(setup.sampleRate);
        return result;
    }
    tresult PLUGIN_API setProcessing(TBool active) override {
#ifdef DCineUpmix
        if (active)
            dsp.reset();
#else
        if (!active) {
            wasPlaying = false;
            display.running = false;
        }
#endif
        return kResultOk;
    }
#ifdef DCineUpmix
    uint32 PLUGIN_API getLatencySamples() override { return dsp.latency(); }
    uint32 PLUGIN_API getTailSamples() override {
        return dsp.latency() + uint32(processSetup.sampleRate * .5);
    }
#endif
#if defined(__APPLE__) || defined(_WIN32)
    IPlugView *PLUGIN_API createView(FIDString name) override {
        return name && std::strcmp(name, ViewType::kEditor) == 0 ? makeEditor(this, display) : nullptr;
    }
#endif
#ifdef DCineUpmix
    static constexpr int stateVersion = 1;
#else
    static constexpr int stateVersion = 2;
#endif
    tresult PLUGIN_API getState(IBStream *state) override {
        if (!state)
            return kInvalidArgument;
        IBStreamer stream(state, kLittleEndian);
        if (!stream.writeInt32(stateVersion))
            return kResultFalse;
        for (double v : values)
            if (!stream.writeDouble(v))
                return kResultFalse;
        return kResultOk;
    }
    tresult PLUGIN_API setState(IBStream *state) override {
        if (!state)
            return kInvalidArgument;
        IBStreamer stream(state, kLittleEndian);
        int32 version;
        auto next = defaults;
        if (!stream.readInt32(version) || version < 1 || version > stateVersion)
            return kResultFalse;
        int stored = Count;
#ifndef DCineUpmix
        // Version 1 ended at LFE. Retain its settings and default the new controls.
        if (version == 1)
            stored = ShortTime;
#endif
        for (int i = 0; i < stored; ++i)
            if (!stream.readDouble(next[i]) || !std::isfinite(next[i]))
                return kResultFalse;
        for (int i = 0; i < Count; i++) {
            update(i, next[i]);
            setParamNormalized(i, values[i]);
        }
        dsp.reset();
        return kResultOk;
    }
    tresult PLUGIN_API process(ProcessData &d) override {
        if (auto *changes = d.inputParameterChanges)
            for (int j = 0; j < changes->getParameterCount(); j++) {
                auto *q = changes->getParameterData(j);
                int32 offset;
                double value;
                if (q && q->getPointCount() > 0 &&
                    q->getPoint(q->getPointCount() - 1, offset, value) == kResultOk)
                    update(q->getParameterId(), value);
            }
        if (!d.numInputs || !d.numOutputs || !d.numSamples)
            return kResultOk;
        auto &in = d.inputs[0];
        auto &out = d.outputs[0];
        int nc = in.numChannels;
        if (!in.channelBuffers32 || !out.channelBuffers32 || nc < 1 || nc > 8)
            return kInvalidArgument;
        display.channels = nc;
#ifdef DCineUpmix
        if ((nc != 2 && nc != 6) || out.numChannels != 6)
            return kResultFalse;
        out.silenceFlags = 0;
        Mix mix{int(std::round(values[Program] * 4)),
                float(values[Focus] * 1.5),
                float(values[Room] * 1.5),
                float(values[Bass]),
                float(std::pow(10., (values[Trim] * 24 - 24) / 20)),
                int(std::round(values[Monitor] * 3)),
                values[Bypass] >= .5};
        float peaks[8]{};
        for (int i = 0; i < d.numSamples; i++) {
            std::array<float, 6> sample{};
            for (int c = 0; c < nc; c++)
                sample[c] = in.channelBuffers32[c][i];
            for (int c = 0; c < 2; ++c)
                peaks[6 + c] = std::max(peaks[6 + c], std::abs(sample[c]));
            auto result = dsp.push(sample, mix);
            for (int c = 0; c < 6; c++) {
                out.channelBuffers32[c][i] = result[c];
                peaks[c] = std::max(peaks[c], std::abs(result[c]));
            }
        }
        float decay = std::exp(-d.numSamples / (.42 * processSetup.sampleRate));
        for (int c = 0; c < 8; c++)
            display.meters[c] = std::max(peaks[c], display.meters[c].load() * decay);
        display.meters[8] = mix.bypass ? 0.f : dsp.extracted();
        display.meters[9] = mix.bypass ? 0.f : dsp.voice();
#else
        if (out.numChannels != nc)
            return kResultFalse;
        out.silenceFlags = in.silenceFlags;
        int mode = int(std::round(values[Mode] * 2));
        bool play = !d.processContext || (d.processContext->state & ProcessContext::kPlaying) ||
                    d.processMode == kOffline;
        bool run = values[Bypass] < .5 && (mode == 1 || (mode == 0 && play));
        // Compare block starts. Variable block sizes and a stationary clock must
        // not look like a loop. Follow keeps both histories through stops and loops.
        bool backwards = d.processContext && d.processContext->projectTimeSamples < previousPosition;
        if (clearRequested || nc != measuredChannels ||
            (mode == 0 && run && values[NewPass] >= .5 && (!wasPlaying || backwards)))
            dsp.reset();
        measuredChannels = nc;
        clearRequested = false;
        wasPlaying = mode == 0 && run;
        display.running = run;
        if (d.processContext)
            previousPosition = d.processContext->projectTimeSamples;
        double lfe = values[LFE] < .25 ? 10 : values[LFE] < .75 ? 1 : 0;
        for (int i = 0; i < d.numSamples; i++) {
            float samples[8];
            for (int c = 0; c < nc; c++)
                samples[c] = out.channelBuffers32[c][i] = in.channelBuffers32[c][i];
            if (run)
                dsp.push(samples, nc, lfe);
        }
        auto publish = [&](int id, double value, double lo, double hi) {
            display.meters[id - Integrated] = float(value);
            if (d.outputParameterChanges) {
                int32 index = 0;
                if (auto *q = d.outputParameterChanges->addParameterData(id, index))
                    q->addPoint(d.numSamples - 1, std::clamp((value - lo) / (hi - lo), 0., 1.), index);
            }
        };
        publish(Integrated, dsp.integrated(), 0, 130);
        publish(Recent, dsp.rolling[History::window(values[ShortTime])], 0, 130);
        publish(Momentary, dsp.rolling[0], 0, 130);
        publish(MomentaryMax, dsp.maxMomentary, 0, 130);
        publish(Instant, dsp.instant, 0, 130);
        publish(Duration, dsp.seconds(), 0, 86400);
        publish(Peak, 20 * std::log10(std::max(1e-6, dsp.peak)), -120, 12);
#endif
        return kResultOk;
    }
};
} // namespace dcine

using namespace Steinberg;
using namespace Steinberg::Vst;
BEGIN_FACTORY_DEF("D-Cine", "https://github.com/jamiegau/d-cine-vst", "")
#ifdef DCineUpmix
DEF_CLASS2(INLINE_UID(0x942CB4DF, 0xFC174F7A, 0x99DA5A9A, 0x8C344992), PClassInfo::kManyInstances,
           kVstAudioEffectClass, "D-Cine Stereo Upmix", 0, "Fx|Spatial", DCINE_VERSION,
           kVstVersionString, dcine::Plugin::create)
#else
DEF_CLASS2(INLINE_UID(0xABF61C9B, 0x655242D1, 0xA18C90DD, 0x302B4F99), PClassInfo::kManyInstances,
           kVstAudioEffectClass, "D-Cine Leq(m)", 0, "Fx|Analyzer", DCINE_VERSION, kVstVersionString,
           dcine::Plugin::create)
#endif
END_FACTORY
