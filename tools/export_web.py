"""export_web.py: the firmware's sampled instruments for the guide page's playable keyboard (site/): every zone decoded
from the firmware's own data (app/samples.c and app/res.bin) exactly as the FM-1 decodes it, as 16-bit PCM at
22,050 Hz in site/zones.wav (one long mono WAV: the page reads its data chunk), with site/zones.json: each instrument's zones (root, cents, start, length, loop)."""
import json, os, re, struct
HERE = os.path.dirname(os.path.abspath(__file__))
APP, SITE = os.path.join(HERE, '..', 'app'), os.path.join(HERE, '..', 'site')
STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
        118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876,
        963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
        5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086,
        29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]
src = open(os.path.join(APP, 'samples.c')).read()
code = bytes(int(v) for v in re.search(r'SMP_DATA\[\d+\] = \{(.*?)\};', src, re.S)[1].replace('\n', '').split(',') if v.strip())
res = open(os.path.join(APP, 'res.bin'), 'rb').read()
zones = [tuple(int(x.rstrip('u')) for x in m.split(', ')) for m in re.findall(r'\{(\d+u, \d+u, \d+u, \d+u, -?\d+, \d+u, \d+u, -?\d+, \d+u)\}', src)]
insts = re.findall(r'\{"([A-Z]+)", (\d+)u, (\d+)u, (\d+)u\}', src)
pcm, out = bytearray(), {}
for name, first, n, sus in insts:
    zl = []
    for off, ln, ls, le, pred0, idx0, root, cents, bank in zones[int(first):int(first) + int(n)]:
        d = res if bank else code
        pred, idx, s = 0, 0, []
        for i in range(ln):              # the firmware's decoder, sample by sample (engine.c ima())
            b = d[off + (i >> 1)]
            c = b >> 4 if i & 1 else b & 15
            st = STEP[idx]; diff = st >> 3
            if c & 4: diff += st
            if c & 2: diff += st >> 1
            if c & 1: diff += st >> 2
            pred = max(-32768, min(32767, pred - diff if c & 8 else pred + diff))
            idx = max(0, min(88, idx + IDX[c & 7]))
            s.append(pred)
        zl.append(dict(root=root, cents=cents, at=len(pcm) // 2, n=ln, ls=ls, le=le))
        pcm += struct.pack(f'<{ln}h', *s)
    out[name] = dict(zones=zl, sustain=int(sus))
hdr = struct.pack('<4sI4s4sIHHIIHH4sI', b'RIFF', 36 + len(pcm), b'WAVE', b'fmt ', 16, 1, 1, 22050, 44100, 2, 16, b'data', len(pcm))
open(os.path.join(SITE, 'zones.wav'), 'wb').write(hdr + pcm)
json.dump(dict(rate=22050, inst=out), open(os.path.join(SITE, 'zones.json'), 'w'))
print(f'{len(out)} instruments, {sum(len(v["zones"]) for v in out.values())} zones, {len(pcm) / 1e6:.2f} MB')
