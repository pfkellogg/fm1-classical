"""build_samples.py: the sampled instruments of BIG SCREEN CLASSICAL, read in place from the FM-1's flash, in two
places: app/samples.c (compiled into the firmware's code area) and app/res.bin (the resource region: fm1.toml
resources; the package carries it, the update loader or tools/fm1_resources.py writes it).

Each instrument is a few notes ("zones"), each zone the note's start and a loop, coded as IMA ADPCM (4 bits a sample)
at 22,050 Hz. A decaying instrument (piano, harpsichord, harp, pizzicato, bells) keeps its first moments and loops a
few whole periods of its tail: the firmware's envelope lets it ring on and die away. A sustained one (strings, violin,
cello, flute, horn, organ, choir) loops a long stretch of its steady tone, crossfaded so the seam is not heard.

Every source file's pitch is measured (its name gives only the note's letter: the libraries number their octaves
differently), and its tuning in cents kept, so the firmware plays it in tune.

Sources (all free to use):
  piano        the Salamander Grand Piano (Alexander Holm, a Yamaha C5, CC-BY 3.0)
  strings, violin, cello, pizzicato, harp, flute, horn
               VSCO 2 Community Edition (Versilian Studios, CC0)
  harpsichord, pipe organ, tubular bells
               VCSL, the Versilian Community Sample Library (CC0; the organ sampled by Simon Dalzell of Ivy Audio)
  choir        rendered from GeneralUser GS (S. Christian Collins) by tools/render_gs.py
Usage: build_samples.py   (writes app/samples.c, app/samples.h, app/res.bin and prints the budget)"""
import glob, os, re, struct, sys
import numpy as np, soundfile as sf
from scipy.signal import resample_poly

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'samples', 'src')
VSCO, VCSL = SRC + '/VSCO-2-CE', SRC + '/VCSL'
RENDER = os.path.join(HERE, '..', 'samples', 'render')
PIANO = os.path.expanduser('~/Library/Application Support/FM-1 Big Screen Lab/sounds/piano')
APP = os.path.join(HERE, '..', 'app')
BASIC = '--basic' in sys.argv          # BASIC: a small download, everything in the code area (no resource region)
RATE = 16000 if BASIC else 22050
CODE_MAX = 436 * 1024                    # what the code area has room for, beside the firmware
RES_MAX = 282624 - 32 - 1024             # the resource region (0x97000 .. 0xDC000), less its header

# name, where the notes come from, the range to cover (MIDI), zones, seconds a zone, kind, loop seconds,
# 0 the code area / 1 the resource region
INST = [
    ('PIANO', ('salamander', PIANO, [43, 48, 53, 58, 63, 68, 73, 77]), None, 8, 1.50, 'decay', 0.16, 0),
    ('HARPSICHORD', ('files', [VCSL + '/Chordophones/Zithers/Harpsichord, Flemish/Sustains/Low/*.wav',
                             VCSL + '/Chordophones/Zithers/Harpsichord, Flemish/Sustains/High/*.wav'], ['rr1', 'rr2']),
     (36, 84), 6, 0.80, 'decay', 0.12, 1),
    ('STRINGS', ('files', [VSCO + '/Strings/Cello Section/susvib/*.wav', VSCO + '/Strings/Violin Section/susVib/*.wav'],
                 ['_v3', '_v2', '_v1']), (38, 88), 7, 1.00, 'sustain', 0.40, 0),
    ('VIOLIN', ('files', VSCO + '/Strings/Solo Violin/Arco Vib/*.wav', ['_f', '_p']), (55, 93), 6, 0.95, 'sustain',
     0.38, 0),
    ('CELLO', ('files', VSCO + '/Strings/Cello Section/susvib/*.wav', ['_v3', '_v1']), (36, 72), 6, 0.90, 'sustain',
     0.36, 0),
    ('HARP', ('files', VSCO + '/Strings/Harp/*.wav', ['_mf', '_f', '_mp']), (31, 96), 7, 0.62, 'decay', 0.12, 1),
    ('FLUTE', ('files', VSCO + '/Woodwinds/Flute/susvib/*.wav', ['_v1_1', '_v1']), (60, 96), 5, 0.85, 'sustain', 0.36,
     0),
    ('HORN', ('files', VSCO + '/Brass/F Horn/sus/*.wav', ['_v2', '_v3', '_v1']), (36, 77), 5, 0.85, 'sustain', 0.36, 0),
    ('CHOIR', ('render', RENDER + '/choir', [43, 50, 57, 64, 71, 77]), None, 6, 0.72, 'sustain', 0.36, 1),
    ('PIZZICATO', ('files', VSCO + '/Strings/Violin Section/Pizz/*.wav', ['_v2_rr1', '_v1_rr1']), (55, 96), 5, 0.32,
     'decay', 0.08, 1),
    ('ORGAN', ('files', VCSL + '/Aerophones/Edge-blown Aerophones/Pipe Organ/Loud/*.wav', ['']), (36, 96), 6, 0.70,
     'sustain', 0.32, 1),
    ('BELLS', ('files', VCSL + '/Idiophones/Struck Idiophones/Tubular Bells 1/*.wav', ['_ff_rr1', '_f_rr1', '_ff', '_f'], 12),
     (60, 77), 4, 1.10, 'decay', 0.20, 1),
]

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
        118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876,
        963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
        5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086,
        29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]
PC = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def ima_encode(s, mark):
    """IMA ADPCM, low nibble first; also the coder's state just before sample `mark` (the loop's start)"""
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


def mono(path):
    x, sr = sf.read(path)
    return (x.mean(1) if x.ndim > 1 else x), sr


def onset(x):
    return int(np.argmax(np.abs(x) > 0.02 * np.abs(x).max()))


def pitch(x, sr, pc_name=None):
    """the note (MIDI) and its tuning (cents): the harmonic product spectrum of the steady part; the file's note
    letter, when given, settles the octave and harmonic"""
    a = onset(x)
    seg = x[a + int(0.12 * sr):a + int(0.12 * sr) + 32768]
    if len(seg) < 4096:
        seg = x[a:a + 32768]
    w = seg * np.hanning(len(seg))
    sp = np.abs(np.fft.rfft(w, 4 * len(w)))
    f = np.fft.rfftfreq(4 * len(w), 1 / sr)
    hps = sp.copy()
    for h in (2, 3):
        d = sp[::h]
        hps[:len(d)] *= d
    band = (f > 25) & (f < 2600)
    f0 = f[band][np.argmax(hps[band])]
    cands = [f0, f0 / 2, f0 * 2, f0 / 3, f0 * 3 / 2]
    best = None
    for c in cands:
        m = 69 + 12 * np.log2(c / 440)
        n = int(round(m))
        if pc_name is not None and n % 12 != pc_name:
            continue
        err = abs(m - n) + (0 if c == f0 else 0.2)
        if best is None or err < best[0]:
            best = (err, n)
    if best is None:
        n = int(round(69 + 12 * np.log2(f0 / 440)))
    else:
        n = best[1]
    # the tuning: the strongest peak near the note's fundamental or second harmonic, interpolated
    cents = []
    for h in (1, 2):
        fh = 440 * 2 ** ((n - 69) / 12) * h
        b = (f > fh * 0.96) & (f < fh * 1.04)
        if b.any():
            k = np.argmax(np.where(b, sp, 0))
            if 0 < k < len(sp) - 1:
                y0, y1, y2 = np.log(sp[k - 1:k + 2] + 1e-12)
                p = 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2)
                cents.append((sp[k], 1200 * np.log2((f[k] + p * (f[1] - f[0])) / fh)))
    c = max(cents)[1] if cents else 0.0
    return n, int(round(c)) if abs(c) <= 25 else 0


def name_midi(name):
    """the note the file's name says, in scientific numbering (C4 = 60); None if it says none"""
    m = re.search(r'_([A-G])([#b]?)(-?\d)(?=[_.])', os.path.basename(name))
    if not m:
        return None
    return 12 * (int(m[3]) + 1) + PC[m[1]] + (1 if m[2] == '#' else -1 if m[2] == 'b' else 0)


def note_of(name):
    n = name_midi(name)
    return None if n is None else n % 12


def pick_files(patterns, prefer, rng, nz, octave=None):
    """the instrument's notes: each file's note from its name, the library's octave numbering settled by measuring
    them all (a vote: a single short or bell-like note can read an octave off), its tuning measured; the preferred
    dynamic kept for each note, then nz notes spread over the range"""
    groups = [patterns] if isinstance(patterns, str) else patterns
    by_note = {}
    for gi, pat in enumerate(groups):    # (each folder its own numbering; where two overlap, the later one's notes:
                                         #  STRINGS' violins from their lowest note up, the cellos only below them)
        files = [p for p in sorted(glob.glob(pat)) if name_midi(p) is not None]
        meas = {}
        for path in files:
            x, sr = mono(path)
            meas[path] = pitch(x, sr, note_of(path))
        if octave is None:
            votes = [round((meas[p][0] - name_midi(p)) / 12) * 12 for p in files]
            off = max(set(votes), key=votes.count) if votes else 0
        else:
            off = octave
        for path in files:
            n = name_midi(path) + off
            c = meas[path][1] if meas[path][0] == n else 0
            rank = next((i for i, t in enumerate(prefer) if t in os.path.basename(path)), len(prefer))
            key = (-gi, rank)
            if rng[0] - 6 <= n <= rng[1] + 6 and (n not in by_note or key < by_note[n][0]):
                by_note[n] = (key, path, c)
    lows = {}                            # each folder's lowest note: an earlier folder only below a later one's
    for n, (key, path, c) in by_note.items():
        lows[-key[0]] = min(lows.get(-key[0], 999), n)
    by_note = {n: v for n, v in by_note.items()
               if all(n < lo for g, lo in lows.items() if g > -v[0][0])}
    notes = sorted(by_note)
    chosen = []
    gap = max(3, int((rng[1] - rng[0]) / nz * 0.6))   # (no two zones close together: each covers its own notes)
    for t in np.linspace(rng[0] + 3, rng[1] - 3, nz):
        n = min((n for n in notes if all(abs(n - c) >= gap for c in chosen)), key=lambda n: abs(n - t), default=None)
        if n is not None:
            chosen.append(n)
    return [(n, by_note[n][1], by_note[n][2]) for n in sorted(chosen)]


def zone(x, sr, root, secs, kind, loop_s):
    a = onset(x)
    x = resample_poly(x[max(0, a - 24):], RATE, sr)
    x = x[:int(secs * RATE)].copy()
    period = RATE / (440 * 2 ** ((root - 69) / 12))
    le = len(x) - 1
    k = max(2, int(round(loop_s * RATE / period)))
    best, ls = 1e18, None
    w = 96
    for kk in range(max(1, k - 3), k + 4):       # the loop: whole periods back, where the wave best matches its end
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


def notes_for(spec, rng, nz):
    kind = spec[0]
    if kind in ('salamander', 'render'):
        out = []
        notes = spec[2]
        if len(notes) > nz:              # BASIC: nz of them, spread over the range
            notes = [notes[round(i * (len(notes) - 1) / (nz - 1))] for i in range(nz)] if nz > 1 else [notes[len(notes) // 2]]
        for r in notes:
            for ext in ('flac', 'wav'):
                p = f'{spec[1]}/{r:03d}.{ext}'
                if os.path.exists(p):
                    x, sr = mono(p)
                    n, c = pitch(x, sr, r % 12)
                    out.append((r, p, c if n == r and kind == 'salamander' else 0))   # (a choir's reading: its vowels)
                    break
        return out
    return pick_files(spec[1], spec[2], rng, nz, spec[3] if len(spec) > 3 else None)


def main():
    banks, zones, insts, report = [bytearray(), bytearray()], [], [], []
    for name, spec, rng, nz, secs, kind, loop_s, bank in INST:
        if BASIC:                        # fewer, shorter notes, all in the code area
            nz = 3 if name == 'PIANO' else 2
            secs = min(secs, 0.42 if kind == 'sustain' else 0.34)
            loop_s = min(loop_s, secs * 0.45)
            bank = 0
        picked = notes_for(spec, rng, nz)
        raw = [(n, mono(p), c) for n, p, c in picked]
        zs = [(n, zone(x, sr, n, secs, kind, loop_s), c) for n, (x, sr), c in raw]
        first = len(zones)
        for n, (x, ls, le), c in zs:     # each zone to the same peak (the takes differ; the player's touch sets the level)
            s = np.clip(np.round(x / np.abs(x).max() * 0.89 * 32767), -32768, 32767).astype(np.int32)
            adp, (pred, idx) = ima_encode(s, ls)
            data = banks[bank]
            if len(data) & 1:
                data.append(0)
            zones.append((len(data), len(s), ls, le, n, pred, idx, c, bank))
            data += adp
        insts.append((name, first, len(zs), 1 if kind == 'sustain' else 0))
        kb = sum(z[1] for z in zones[first:]) / 2 / 1024
        report.append(f'{name:12} {len(zs)} zones {[z[4] for z in zones[first:]]} cents {[z[7] for z in zones[first:]]} '
                      f'{secs:.2f} s, {kind}, {kb:.1f} KB in the {"resources" if bank else "code"}')
        print(report[-1], flush=True)
    assert len(banks[0]) <= CODE_MAX, f'the code area: {len(banks[0])} > {CODE_MAX}'
    assert len(banks[1]) <= RES_MAX, f'the resource region: {len(banks[1])} > {RES_MAX}'
    lines = ['/* SPDX-License-Identifier: MIT', ' * Generated by tools/build_samples.py: do not edit. Sources and their licences: that file. */',
             '#include "samples.h"', '']
    lines.append(f'const uint8_t SMP_DATA[{len(banks[0])}] = {{')
    for i in range(0, len(banks[0]), 24):
        lines.append(''.join(f'{b},' for b in banks[0][i:i + 24]))
    lines.append('};')
    lines.append(f'const smp_zone_t SMP_ZONES[{len(zones)}] = {{')
    for off, n, ls, le, r, pred, idx, c, bank in zones:
        lines.append(f'    {{{off}u, {n}u, {ls}u, {le}u, {pred}, {idx}u, {r}u, {c}, {bank}u}},')
    lines.append('};')
    lines.append('const smp_inst_t SMP_INST[SMP_NINST] = {')
    for name, first, nz, sus in insts:
        lines.append(f'    {{"{name}", {first}u, {nz}u, {sus}u}},')
    lines.append('};')
    open(os.path.join(APP, 'samples.c'), 'w').write('\n'.join(lines) + '\n')
    open(os.path.join(APP, 'samples.h'), 'w').write(
        '/* SPDX-License-Identifier: MIT\n * BIG SCREEN CLASSICAL: the sampled instruments (app/samples.c, app/res.bin; tools/build_samples.py) */\n'
        '#pragma once\n#include <stdint.h>\n'
        f'#define SMP_EDITION "{"BASIC" if BASIC else "RICH"}"\n#define SMP_RATE {RATE}\n#define SMP_NINST {len(insts)}\n#define SMP_RES_LEN {len(banks[1])}u\n'
        + ''.join(f'#define SI_{n} {i}\n' for i, (n, *_) in enumerate(insts)) +
        'typedef struct {\n    uint32_t off, n, ls, le;   /* bytes into its bank; samples; the loop [ls, le] */\n'
        '    int16_t pred;              /* the coder at the loop\'s start */\n    uint8_t idx, root;\n'
        '    int8_t cents;              /* how far the recording is from its root (measured): taken off when played */\n'
        '    uint8_t bank;              /* 0 SMP_DATA (the code area), 1 the resource region (plat_res) */\n} smp_zone_t;\n'
        'typedef struct {\n    const char *name;\n    uint8_t first, n, sustain;\n} smp_inst_t;\n'
        f'extern const uint8_t SMP_DATA[{len(banks[0])}];\nextern const smp_zone_t SMP_ZONES[{len(zones)}];\n'
        'extern const smp_inst_t SMP_INST[SMP_NINST];\n')
    if BASIC:
        if os.path.exists(os.path.join(APP, 'res.bin')): os.remove(os.path.join(APP, 'res.bin'))
    else:
        open(os.path.join(APP, 'res.bin'), 'wb').write(bytes(banks[1]))
    print(f'code area {len(banks[0]) / 1024:.1f} KB, resource region {len(banks[1]) / 1024:.1f} KB, {len(zones)} zones')


if __name__ == '__main__':
    main()
