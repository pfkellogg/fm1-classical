"""build_samples.py: the sampled instruments of BIG SCREEN CLASSICAL as one C file (app/samples.c), compiled into the
firmware's code area (the FM-1 reads them in place from its flash).

Each instrument is a few notes ("zones") recorded at their roots, each zone the note's start and a loop, coded as IMA
ADPCM (4 bits a sample) at 22,050 Hz. A decaying instrument (piano, harpsichord, harp, pizzicato) keeps its first
moments and loops a few whole periods of its tail: the firmware's envelope lets it ring on and die away. A sustained
one (strings, violin, cello, flute, horn, choir) loops a long stretch of its steady tone, crossfaded so the seam is
not heard.

Sources: the Salamander Grand Piano (Alexander Holm, a Yamaha C5, CC-BY 3.0), the notes FM-1 Big Screen's piano is
made of; the others rendered from GeneralUser GS (S. Christian Collins, free to use) by tools/render_gs.py.
Usage: build_samples.py   (writes app/samples.c and prints the budget)"""
import os, sys
import numpy as np, soundfile as sf
from scipy.signal import resample_poly

HERE = os.path.dirname(os.path.abspath(__file__))
RENDER = os.path.join(HERE, '..', 'samples', 'render')
PIANO = os.path.expanduser('~/Library/Application Support/FM-1 Big Screen Lab/sounds/piano')
OUT = os.path.join(HERE, '..', 'app', 'samples.c')
RATE = 22050

# name: (source dir, roots, seconds a zone, kind, loop seconds (sustain) or periods' time (decay), skip into the note)
INST = [
    ('PIANO',       PIANO,                        [43, 48, 53, 58, 63, 68, 73, 77], 1.00, 'decay',   0.16),
    ('HARPSICHORD', RENDER + '/harpsichord',      [41, 48, 55, 62, 69, 76],         0.70, 'decay',   0.12),
    ('STRINGS',     RENDER + '/strings',          [41, 48, 55, 62, 69, 76],         0.72, 'sustain', 0.36),
    ('VIOLIN',      RENDER + '/violin',           [55, 62, 69, 76, 83],             0.70, 'sustain', 0.34),
    ('CELLO',       RENDER + '/cello',            [36, 43, 50, 57, 64],             0.62, 'sustain', 0.30),
    ('HARP',        RENDER + '/harp',             [36, 43, 50, 57, 64, 71, 78],     0.50, 'decay',   0.12),
    ('FLUTE',       RENDER + '/flute',            [60, 67, 74, 81, 88],             0.60, 'sustain', 0.30),
    ('HORN',        RENDER + '/horn',             [41, 48, 55, 62, 69],             0.60, 'sustain', 0.30),
    ('CHOIR',       RENDER + '/choir',            [43, 50, 57, 64, 71, 77],         0.72, 'sustain', 0.36),
    ('PIZZICATO',   RENDER + '/pizz',             [36, 43, 50, 57, 64, 71, 78],     0.30, 'decay',   0.08),
]

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
        118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876,
        963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
        5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086,
        29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]


def ima_encode(s, mark):
    """IMA ADPCM, low nibble first; also the coder's state just before sample `mark` (the loop's start: the firmware
    starts decoding there again each time round)"""
    pred, idx, out, nib, st = 0, 0, bytearray(), None, (0, 0)
    for i, x in enumerate(s):
        if i == mark:
            st = (pred, idx)
        step = STEP[idx]
        d = int(x) - pred
        code = 8 if d < 0 else 0
        d = abs(d)
        diff = step >> 3
        if d >= step: code |= 4; d -= step; diff += step
        step >>= 1
        if d >= step: code |= 2; d -= step; diff += step
        step >>= 1
        if d >= step: code |= 1; diff += step
        pred = max(-32768, min(32767, pred - diff if code & 8 else pred + diff))
        idx = max(0, min(88, idx + IDX[code & 7]))
        if nib is None:
            nib = code
        else:
            out.append(nib | code << 4); nib = None
    if nib is not None:
        out.append(nib)
    return out, st


def read_note(d, root):
    for ext in ('flac', 'wav'):
        p = f'{d}/{root:03d}.{ext}'
        if os.path.exists(p):
            x, sr = sf.read(p)
            return (x.mean(1) if x.ndim > 1 else x), sr
    raise SystemExit(f'no {root} in {d}')


def cents_off(x, root):
    """how far the zone's tone is from its root, in cents: the strongest peak near the root (or its octave) in the
    steady part, interpolated between bins"""
    seg = x[int(len(x) * 0.35):]
    if len(seg) < 2048:
        return 0
    w = seg * np.hanning(len(seg))
    sp = np.abs(np.fft.rfft(w, 16 * len(w)))
    f = np.fft.rfftfreq(16 * len(w), 1 / RATE)
    f0 = 440 * 2 ** ((root - 69) / 12)
    band = (f > f0 * 0.94) & (f < f0 * 1.06)
    if not band.any():
        return 0
    fpk = f[band][np.argmax(sp[band])]
    return int(round(1200 * np.log2(fpk / f0)))


def zone(x, sr, root, secs, kind, loop_s):
    a = int(np.argmax(np.abs(x) > 0.02 * np.abs(x).max()))
    x = resample_poly(x[max(0, a - 24):], RATE, sr)
    n = int(secs * RATE)
    x = x[:n].copy()
    period = RATE / (440 * 2 ** ((root - 69) / 12))
    le = len(x) - 1
    k = max(2, int(round(loop_s * RATE / period)))
    best, ls = 1e18, None
    w = 96
    for kk in range(max(1, k - 3), k + 4):          # the loop: whole periods back, where the wave best matches its end
        for d in range(-8, 9):
            s0 = int(round(le - kk * period)) + d
            if s0 - w < RATE * 0.05:
                continue
            err = np.sum((x[s0 - w:s0] - x[le - w:le]) ** 2)
            if err < best:
                best, ls = err, s0
    c = min(int((0.12 if kind == 'sustain' else 0.03) * RATE), ls - 1, (le - ls) // 2)
    f = np.linspace(0, 1, c) ** 0.5 if kind == 'sustain' else np.linspace(0, 1, c)
    g = (1 - np.linspace(0, 1, c)) ** 0.5 if kind == 'sustain' else 1 - f
    x[le - c + 1:le + 1] = x[le - c + 1:le + 1] * g + x[ls - c + 1:ls + 1] * f   # the end slides into the start's lead-in
    return x, ls, le


def main():
    lines = ['/* SPDX-License-Identifier: MIT', ' * Generated by tools/build_samples.py: do not edit. The piano is the Salamander Grand Piano',
             ' * (Alexander Holm, CC-BY 3.0); the other instruments are rendered from GeneralUser GS (S. Christian Collins). */',
             '#include "samples.h"', '']
    data, zones, insts, total_s = bytearray(), [], [], 0.0
    for name, d, roots, secs, kind, loop_s in INST:
        raw = [read_note(d, r) for r in roots]
        zs = [zone(x, sr, r, secs, kind, loop_s) for (x, sr), r in zip(raw, roots)]
        peak = max(np.abs(z[0]).max() for z in zs)
        first = len(zones)
        for (x, ls, le), r in zip(zs, roots):
            s = np.clip(np.round(x / peak * 0.89 * 32767), -32768, 32767).astype(np.int32)
            adp, (pred, idx) = ima_encode(s, ls)
            if len(data) & 1:
                data.append(0)
            c = cents_off(x, r)
            c = c if abs(c) <= 12 else 0           # (a bigger reading is vibrato or a formant, not the tuning)
            zones.append((len(data), len(s), ls, le, r, pred, idx, c))
            data += adp
            total_s += len(s) / RATE
        # each zone plays from halfway below its root to halfway to the next
        insts.append((name, first, len(roots), 1 if kind == 'sustain' else 0))
        print(f'{name:12} {len(roots)} zones x {secs:.2f} s, {kind:7}, '
              f'{sum(z[1] for z in zones[first:]) // 2 / 1024:6.1f} KB, cents {[z[7] for z in zones[first:]]}')
    lines.append(f'const uint8_t SMP_DATA[{len(data)}] = {{')
    for i in range(0, len(data), 24):
        lines.append(''.join(f'{b},' for b in data[i:i + 24]))
    lines.append('};')
    lines.append(f'const smp_zone_t SMP_ZONES[{len(zones)}] = {{')
    for off, n, ls, le, r, pred, idx, c in zones:
        lines.append(f'    {{{off}u, {n}u, {ls}u, {le}u, {pred}, {idx}u, {r}u, {c}}},')
    lines.append('};')
    lines.append(f'const smp_inst_t SMP_INST[SMP_NINST] = {{')
    for name, first, nz, sus in insts:
        lines.append(f'    {{"{name}", {first}u, {nz}u, {sus}u}},')
    lines.append('};')
    open(OUT, 'w').write('\n'.join(lines) + '\n')
    hdr = os.path.join(os.path.dirname(OUT), 'samples.h')
    open(hdr, 'w').write(
        '/* SPDX-License-Identifier: MIT\n * BIG SCREEN CLASSICAL: the sampled instruments (app/samples.c, tools/build_samples.py) */\n'
        '#pragma once\n#include <stdint.h>\n'
        f'#define SMP_RATE {RATE}\n#define SMP_NINST {len(insts)}\n'
        + ''.join(f'#define SI_{n} {i}\n' for i, (n, *_) in enumerate(insts)) +
        'typedef struct {\n    uint32_t off, n, ls, le;   /* bytes into SMP_DATA; samples; the loop [ls, le] */\n'
        '    int16_t pred;              /* the coder at the loop\'s start */\n    uint8_t idx, root;\n'
        '    int8_t cents;              /* how far the recording is from its root (measured): taken off when played */\n} smp_zone_t;\n'
        'typedef struct {\n    const char *name;\n    uint8_t first, n, sustain;\n} smp_inst_t;\n'
        f'extern const uint8_t SMP_DATA[{len(data)}];\nextern const smp_zone_t SMP_ZONES[{len(zones)}];\n'
        'extern const smp_inst_t SMP_INST[SMP_NINST];\n')
    print(f'total {len(data) / 1024:.1f} KB, {total_s:.1f} s of sound, {len(zones)} zones -> {OUT}')


if __name__ == '__main__':
    main()
