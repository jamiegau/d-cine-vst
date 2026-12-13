# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Check the distributed 1D LUT by independently decoding its entries."""
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "lut/DCine-PQ-SDR-100-to-Cinema-48.cube"
lines = path.read_text().splitlines()
assert lines[2:4] == ["LUT_1D_SIZE 4096", "LUT_1D_INPUT_RANGE 0.0 1.0"]
entries = [list(map(float, line.split())) for line in lines[4:]]
assert len(entries) == 4096


def nits(code):
    p = code ** (1 / 78.84375)
    return 10000 * (max(0, p - 0.8359375) / (18.8515625 - 18.6875 * p)) ** (1 / 0.1593017578125)


last = -1
for i, (r, g, b) in enumerate(entries):
    assert r == g == b and last <= r <= 1
    last = r
    assert abs(nits(r) - .48 * nits(i / 4095)) < .00001
# Independently check interpolation at PQ code for 100 cd/m².
pos = 0.508078421517399 * 4095
y = entries[int(pos)][0] + (entries[int(pos) + 1][0] - entries[int(pos)][0]) * (pos % 1)
assert abs(nits(y) - 48) < 0.001
print(f'PASS 4096 points, 100 nits becomes {nits(y):.6f} nits')
