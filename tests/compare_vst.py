# SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
"""Exercise the installed Mac meter with the six WA fixtures. No resampling."""
from array import array
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
wa = Path(sys.argv[1]).expanduser()
plugin = Path.home() / "Library/Audio/Plug-Ins/VST3/DCineLeqM.vst3"
if len(sys.argv) > 2:
    plugin = Path(sys.argv[2]).resolve()
elif Path("/Library/Audio/Plug-Ins/VST3/DCineLeqM.vst3").exists():
    plugin = Path("/Library/Audio/Plug-Ins/VST3/DCineLeqM.vst3")
manifest = json.loads((wa / "qa-output/leqm-fft-reference.json").read_text())
cases = manifest["cases"]
if len(cases) != 6:
    raise ValueError("Expected six reference files")
print("       Hz   WA WASM       VST3      Delta        FFT")
with tempfile.TemporaryDirectory() as tmp:
    for case in cases:
        rate = case["rate"]
        source = array("f")
        source.frombytes((wa / f".build/leqm-reference-{rate}.f32").read_bytes())
        if len(source) != case["frames"] * 4 or case["weights"] != [1, 10 ** (-3/10), 10, 0]:
            raise ValueError("Unexpected fixture layout")
        # The fourth fixture channel is an excluded auxiliary track.
        frame = array("f", [0]) * (6 * case["frames"])
        frame[0::6], frame[4::6], frame[3::6] = source[0::4], source[1::4], source[2::4]
        audio = Path(tmp) / "test.f32"
        audio.write_bytes(frame.tobytes())
        text = subprocess.check_output([root / "build/mac/hostprobe", plugin, "6",
                                        Path(tmp) / "meter.png", audio, "-", str(rate)], text=True)
        result = float(re.search(r"Leq\(m\) ([0-9.]+) dB", text)[1])
        delta = result - case["wasm"]
        print(f'{rate:9d}  {case["wasm"]:8.5f}   {result:8.5f}   {delta:+.5f}   {case["expected"]:8.5f}')
        if max(abs(delta), abs(result - case["expected"])) > manifest["toleranceDb"]:
            raise SystemExit("Out of tolerance")
