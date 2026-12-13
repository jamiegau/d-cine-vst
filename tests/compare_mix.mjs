// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
// Send the exact six-channel PCM consumed by hostprobe to the WA player.
import { createReadStream } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const [, , checkout, source, rawReading] = process.argv;
const reading = Number(rawReading);
if (!Number.isFinite(reading)) throw Error('Missing VST3 measurement');
const url = pathToFileURL(resolve(checkout, 'static/wasm/loudness.mjs'));
const { default: create } = await import(url);
const meter = await create();
if (!meter._leqm_init(6, 48000)) throw Error('WA meter initialisation failed');
const blockBytes = 4096 * 6 * 4;
const pointer = meter._malloc(blockBytes);
try {
    [1, 1, 1, 10, 10 ** (-3 / 10), 10 ** (-3 / 10)].forEach((w, i) => {
        if (meter._leqm_channel(i, w)) throw Error('Invalid channel weight');
    });
    for await (const chunk of createReadStream(source, { highWaterMark: blockBytes })) {
        if (chunk.length % 24) throw Error('Incomplete six-channel frame');
        meter.HEAPF32.set(new Float32Array(chunk.buffer, chunk.byteOffset, chunk.length / 4), pointer / 4);
        if (meter._leqm_add(pointer, chunk.length / 24)) throw Error('WA audio read failed');
    }
    const wa = meter._leqm_result();
    if (Number.isFinite(wa) && reading > 0) {
        console.log(`  WA WASM ${wa.toFixed(6)} dB   VST3 minus WA ${(reading-wa).toFixed(6)} dB`);
    } else {
        console.log('  Programme is silent or outside the VST3 meter display range');
    }
} finally {
    meter._free(pointer);
    meter._leqm_close();
}
