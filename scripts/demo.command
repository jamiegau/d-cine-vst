#!/bin/bash
# SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
# Local, repeatable demo with the installed Mac plugins. No playback or Resolve edits.
set -euo pipefail
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
root="$(cd "$(dirname "$0")/.." && pwd)"
if [[ $# -gt 0 && "$1" != /* ]]; then
    set -- "$PWD/$1"
fi
cd "$root"
out="$root/build/demo"
mkdir -p "$out"
if [[ ! -x build/mac/hostprobe || ! -x build/mac/ofxprobe ]]; then
    cmake -S . -B build/mac -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/mac --target hostprobe ofxprobe
fi
vst="$HOME/Library/Audio/Plug-Ins/VST3"
[[ ! -d /Library/Audio/Plug-Ins/VST3/DCineUpmix.vst3 ]] || vst=/Library/Audio/Plug-Ins/VST3
ofx="$HOME/Library/OFX/Plugins/DCineLightBudget.ofx.bundle/Contents/MacOS/DCineLightBudget.ofx"
[[ ! -f "${ofx#"$HOME"}" ]] || ofx="${ofx#"$HOME"}"
echo '1. Reference tone | 2 kHz, -20 dBFS, left only'
build/mac/hostprobe "$vst/DCineLeqM.vst3" 6 "$out/Reference.png"
echo
echo '2. Adverts | stereo to 5.1'
if [[ $# -gt 0 ]]; then
    scripts/demo-audio.sh "$1" "$out/audio"
else
    build/mac/hostprobe "$vst/DCineUpmix.vst3" 2 "$out/Upmix.png"
fi
echo
echo '3. Projection and LED | identical PQ input'
(
    cd "$out"
    "$root/build/mac/ofxprobe" "$ofx"
    for n in Lightsteering DCI-LED; do
        ffmpeg -v error -y -i "$n.ppm" "$n.png"
    done
)
wa="${WA_DCP_PLAYER:-$HOME/git/wa-dcp-player}"
if [[ -f "$wa/qa-output/leqm-fft-reference.json" && -f "$wa/.build/leqm-reference-48000.f32" ]]; then
    echo
    echo '4. Installed VST3 versus WA reference files | dB'
    python3 tests/compare_vst.py "$wa"
fi
echo
echo "Results saved in $out"
