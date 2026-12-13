# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Reproduce the 100 to 48 nit correction for PQ-encoded SDR sources."""
from pathlib import Path

file = Path(__file__).resolve().parents[1] / 'lut/DCine-PQ-SDR-100-to-Cinema-48.cube'


def reencode(code):
    m1, m2 = 2610 / 16384, 2523 / 32
    c1, c2, c3 = 3424 / 4096, 2413 / 128, 2392 / 128
    if code <= 0:
        return 0.
    # ST 2084 decode to L^m1, scale in linear light and re-encode.
    v = code ** (1 / m2)
    p = max(v - c1, 0) / (c2 - c3 * v) * (.48 ** m1)
    return ((c1 + c2 * p) / (1 + c3 * p)) ** m2


if __name__ == '__main__':
    with file.open('w') as f:
        print('# D-Cine. Use on RCM 100 nit SDR cinema material after conversion to PQ only.\n'
              '# Per channel ST2084 decode, multiply linear light by 0.48 and re-encode ST2084.\n'
              'LUT_1D_SIZE 4096\nLUT_1D_INPUT_RANGE 0.0 1.0', file=f)
        for i in range(4096):
            print(' '.join([format(reencode(i / 4095), '.10f')] * 3), file=f)
