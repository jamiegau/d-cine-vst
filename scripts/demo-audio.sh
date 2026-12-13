#!/bin/bash
# SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
# Run the installed Mac VST3s with a stereo video or audio file.
set -euo pipefail
input="${1:?Provide a local stereo video or audio file}"
root="$(cd "$(dirname "$0")/.." && pwd)"
out="${2:-$root/build/demo/audio}"
host="$root/build/mac/hostprobe"
vst="$HOME/Library/Audio/Plug-Ins/VST3"
[[ ! -d /Library/Audio/Plug-Ins/VST3/DCineUpmix.vst3 ]] || vst=/Library/Audio/Plug-Ins/VST3
if [[ $(ffprobe -v error -select_streams a:0 -show_entries stream=channels -of csv=p=0 "$input") != 2 ]]; then
    echo "The first audio stream must be stereo" >&2
    exit 1
fi
mkdir -p "$out"
for name in Centre.wav Upmix-5.1.wav; do
    if [[ "$input" -ef "$out/$name" ]]; then
        echo "Choose a separate output directory to preserve the original" >&2
        exit 1
    fi
done
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
ffmpeg -v error -i "$input" -map 0:a:0 -ar 48000 -f f32le "$scratch/in.raw"
"$host" "$vst/DCineUpmix.vst3" 2 "$out/Upmix.png" "$scratch/in.raw" "$scratch/out.raw"
"$host" "$vst/DCineLeqM.vst3" 6 "$out/Meter.png" "$scratch/out.raw" - | tee "$scratch/levels"
wa="${WA_DCP_PLAYER:-$HOME/git/wa-dcp-player}"
if [[ -f "$wa/static/wasm/loudness.mjs" ]] && command -v node >/dev/null; then
    reading=$(awk '$1 == "Leq(m)" {print $2}' "$scratch/levels")
    node "$root/tests/compare_mix.mjs" "$wa" "$scratch/out.raw" "$reading"
fi
ffmpeg -v error -y -f f32le -ar 48000 -ch_layout '5.1(side)' -i "$scratch/out.raw" \
    -c:a pcm_s24le "$out/Upmix-5.1.wav" -af 'pan=mono|c0=FC' -c:a pcm_s24le "$out/Centre.wav"
ffprobe -v error -show_entries stream=codec_name,channels,channel_layout,duration -of compact "$out/Upmix-5.1.wav"
echo "Saved to $out"
