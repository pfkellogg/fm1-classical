"""render_gs.py: each instrument's root notes from GeneralUser GS (S. Christian Collins, free to use, credited), one
WAV per note, played with fluidsynth (no reverb, no chorus): samples/render/<inst>/<note>.wav. The notes are held
HOLD seconds and then let go (the release kept). Usage: render_gs.py [inst ...]"""
import os, struct, subprocess, sys
SF2 = os.path.expanduser('~/Library/Application Support/FM-1 Mirror/sounds/rich/GeneralUser-GS.sf2')
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'samples', 'render')
# instrument: (GM program, roots, hold seconds, velocity)
INST = {
    'harpsichord': (6, [41, 48, 55, 62, 69, 76], 2.0, 100),
    'strings':     (48, [41, 48, 55, 62, 69, 76], 2.5, 96),
    'violin':      (40, [55, 62, 69, 76, 83], 2.5, 100),
    'harp':        (46, [36, 43, 50, 57, 64, 71, 78], 2.5, 100),
    'flute':       (73, [60, 67, 74, 81, 88], 2.5, 96),
    'horn':        (60, [41, 48, 55, 62, 69], 2.5, 96),
    'choir':       (52, [43, 50, 57, 64, 71, 77], 2.5, 96),
    'cello':       (42, [36, 43, 50, 57, 64], 2.5, 100),
    'pizz':        (45, [36, 43, 50, 57, 64, 71, 78], 1.2, 110),
}

def vlq(n):
    b = [n & 0x7F]
    n >>= 7
    while n:
        b.insert(0, (n & 0x7F) | 0x80); n >>= 7
    return bytes(b)

def midi(prog, note, hold, vel):
    tpq = 480                                    # 120 bpm: 960 ticks a second
    ev = (b'\x00\xC0' + bytes([prog]) + b'\x00\xB0\x5B\x00' + b'\x00\xB0\x5D\x00'   # reverb, chorus sends 0
          + vlq(480) + bytes([0x90, note, vel]) + vlq(int(hold * 960)) + bytes([0x80, note, 0])
          + vlq(int(2.5 * 960)) + b'\xFF\x2F\x00')
    trk = b'MTrk' + struct.pack('>I', len(ev)) + ev
    return b'MThd' + struct.pack('>IHHH', 6, 0, 1, tpq) + trk

for name in (sys.argv[1:] or INST):
    prog, roots, hold, vel = INST[name]
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    for r in roots:
        m = os.path.join(d, f'{r:03d}.mid'); w = os.path.join(d, f'{r:03d}.wav')
        open(m, 'wb').write(midi(prog, r, hold, vel))
        subprocess.run(['fluidsynth', '-ni', '-q', '-R', '0', '-C', '0', '-g', '1.0', '-r', '44100', '-F', w, SF2, m],
                       check=True, capture_output=True)
        os.remove(m)
    print(name, len(roots), 'notes')
