// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "loudness-meter/History.h"
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
namespace dcine {
using namespace Steinberg;
using namespace Steinberg::Vst;
struct Display {
    std::atomic<float> meters[10]{};
#ifndef DCineUpmix
    History history;
#endif
    std::atomic<int> channels{0};
    std::atomic<bool> running{false};
};
#ifdef DCineUpmix
enum { Bypass, Program, Focus, Room, Bass, Trim, Monitor, Count };
constexpr std::array<double, Count> defaults = {0, 0, 2. / 3, 2. / 3, 0, .75, 0};
#else
enum {
    Bypass,
    Target,
    Mode,
    Clear,
    LFE,
    ShortTime,
    NewPass,
    Count,
    Integrated = 100,
    Recent,
    Duration,
    Peak,
    Momentary,
    MomentaryMax,
    Instant
};
constexpr std::array<double, Count> defaults = {0, .5, 0, 0, 0, History::defaultTime, 0};
#endif
IPlugView *makeEditor(EditController *, Display &);
} // namespace dcine
