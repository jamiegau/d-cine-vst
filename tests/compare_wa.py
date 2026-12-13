# SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
"""Compare the six existing wa-dcp-player noise fixtures without modifying that checkout."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
wa = Path(sys.argv[1]).expanduser()
cases = json.loads((wa / "qa-output/leqm-fft-reference.json").read_text())["cases"]
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "compare"
    subprocess.run(["c++", "-std=c++17", "-O2", "-I", str(root), "-x", "c++", "-", "-o", str(binary)],
                   check=True, input=b"""
#include "loudness-meter/LeqM.h"
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv) {
    dcine::Meter meter;
    meter.prepare(std::atoi(argv[1]));
    float f[4];
    while (std::fread(f,sizeof(float),4,stdin)==4) {
        // Fixture order is screen, surround, LFE, excluded auxiliary.
        float frame[]={f[0],0,0,f[2],f[1],0};
        meter.push(frame,6);
    }
    std::printf("%.10f", meter.integrated());
}
""")
    if len(cases) != 6:
        raise ValueError("Expected all six sample rates")
    for case in cases:
        rate = case["rate"]
        with (wa / f".build/leqm-reference-{rate}.f32").open("rb") as source:
            level = float(subprocess.check_output([str(binary), str(rate)], stdin=source))
        delta = level - case["native"]
        print(f"{rate:6d} Hz   {level:.5f} dB   difference {delta:+.5f} dB")
        if abs(delta) > 0.03:
            raise SystemExit("Reference mismatch")
