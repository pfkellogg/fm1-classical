"""make_pieces.py: the pieces of BIG SCREEN CLASSICAL (all public domain) as app/pieces.h. Each is written here as
lines of (note, length in sixteenths) for the right hand (part 0) and the left (part 1), 'r' a rest, and a tuple of
notes a chord. Usage: make_pieces.py"""
import os, re
NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}

def midi(n):
    m = re.fullmatch(r'([A-G])(#|b)?(-?\d)', n)
    return 12 * (int(m[3]) + 1) + NAMES[m[1]] + (1 if m[2] == '#' else -1 if m[2] == 'b' else 0)

def line(text, part, start=0, vel=90):
    """'E4:4 E4:4 r:2 (C3 E3 G3):8' -> events"""
    out, t = [], start
    for tok in re.findall(r'\([^)]*\):\d+|\S+:\d+', text):
        what, ln = tok.rsplit(':', 1)
        ln = int(ln)
        if what != 'r':
            for n in what.strip('()').split():
                out.append((t, midi(n), ln, part, vel))
        t += ln
    return out, t

PIECES = []

def piece(name, who, preset, tempo, rh, lh, rh_at=0, lh_at=0):
    ev = line(rh, 0, rh_at, 96)[0] + line(lh, 1, lh_at, 72)[0]
    ev.sort(key=lambda e: (e[0], e[3]))
    PIECES.append((name, who, preset, tempo, ev))

# Beethoven, Symphony No. 9: Ode to Joy (in C)
piece('ODE TO JOY', 'BEETHOVEN', 'P_ORCHESTRA', 108,
      'E4:4 E4:4 F4:4 G4:4 G4:4 F4:4 E4:4 D4:4 C4:4 C4:4 D4:4 E4:4 E4:6 D4:2 D4:8 '
      'E4:4 E4:4 F4:4 G4:4 G4:4 F4:4 E4:4 D4:4 C4:4 C4:4 D4:4 E4:4 D4:6 C4:2 C4:8',
      '(C3 G3):8 (C3 E3):8 (G2 D3):8 (G2 B2):8 (C3 G3):8 (C3 E3):8 (G2 D3):8 (G2 B2):8 '
      '(C3 G3):8 (C3 E3):8 (G2 D3):8 (G2 B2):8 (C3 G3):8 (C3 E3):8 (G2 D3):8 (C3 E3):8')
# Beethoven, Fur Elise (the opening, 3/8)
piece('FUR ELISE', 'BEETHOVEN', 'P_PIANO', 72,
      'E5:1 D#5:1 E5:1 D#5:1 E5:1 B4:1 D5:1 C5:1 A4:3 C4:1 E4:1 A4:1 B4:3 E4:1 G#4:1 B4:1 C5:3 E4:1 E5:1 D#5:1 '
      'E5:1 D#5:1 E5:1 B4:1 D5:1 C5:1 A4:3 C4:1 E4:1 A4:1 B4:3 E4:1 C5:1 B4:1 A4:6',
      'r:8 A2:1 E3:1 A3:4 E2:1 E3:1 G#3:4 A2:1 E3:1 A3:4 r:6 A2:1 E3:1 A3:4 E2:1 E3:1 G#3:4 A2:1 E3:1 A3:4')
# J. S. Bach, Prelude in C major, BWV 846 (bars 1 to 11, and the close)
BARS = [('C4', 'E4', 'G4', 'C5', 'E5'), ('C4', 'D4', 'A4', 'D5', 'F5'), ('B3', 'D4', 'G4', 'D5', 'F5'),
        ('C4', 'E4', 'G4', 'C5', 'E5'), ('C4', 'E4', 'A4', 'E5', 'A5'), ('C4', 'D4', 'F#4', 'A4', 'D5'),
        ('B3', 'D4', 'G4', 'D5', 'G5'), ('B3', 'C4', 'E4', 'G4', 'C5'), ('A3', 'C4', 'E4', 'G4', 'C5'),
        ('D3', 'A3', 'D4', 'F#4', 'C5'), ('G3', 'B3', 'D4', 'G4', 'B4')]
# the prelude, exactly: each bar 16 sixteenths: the bass at 0 and 8 (part 1), its second note at 1 and 9 (part 1),
# the right hand's three notes twice at 2..7 and 10..15 (part 0)
ev = []
for k, b in enumerate(BARS):
    t = 16 * k
    for h in (0, 8):
        ev.append((t + h, midi(b[0]), 8, 1, 70))
        ev.append((t + h + 1, midi(b[1]), 7, 1, 70))
        for j, i in enumerate((2, 3, 4, 2, 3, 4)):
            ev.append((t + h + 2 + j, midi(b[i]), 1, 0, 90))
t = 16 * len(BARS)
ev += [(t, midi('C3'), 16, 1, 70)] + [(t, midi(n), 16, 0, 90) for n in ('C4', 'E4', 'G4', 'C5', 'E5')]
PIECES.append(('PRELUDE IN C', 'J. S. BACH', 'P_HARPSICHORD', 66, sorted(ev, key=lambda e: (e[0], e[3]))))
# Pachelbel, Canon in D: the ground bass under two of its voices
GROUND = 'D3:8 A2:8 B2:8 F#2:8 G2:8 D2:8 G2:8 A2:8 '
piece('CANON IN D', 'PACHELBEL', 'P_STRINGS', 60,
      'F#5:8 E5:8 D5:8 C#5:8 B4:8 A4:8 B4:8 C#5:8 D5:8 C#5:8 B4:8 A4:8 G4:8 F#4:8 G4:8 E4:8 (D4 F#4 A4 D5):16',
      GROUND * 3 + 'D2:16', 64, 0)
# Mozart, Eine kleine Nachtmusik (the opening: the strings in octaves)
NK = 'G4:3 r:3 D4:2 G4:3 r:3 D4:2 G4:2 D4:2 G4:2 B4:2 D5:8 C5:3 r:3 A4:2 C5:3 r:3 A4:2 C5:2 A4:2 F#4:2 A4:2 D4:8'
def octave_down(text):
    return re.sub(r'([A-G]#?)(\d)', lambda m: f'{m[1]}{int(m[2]) - 1}', text)
piece('EINE KLEINE NACHTMUSIK', 'MOZART', 'P_ORCHESTRA', 116, NK, octave_down(NK))
# Petzold (once thought Bach's), Minuet in G
piece('MINUET IN G', 'PETZOLD', 'P_HARPSICHORD', 104,
      'D5:4 G4:2 A4:2 B4:2 C5:2 D5:4 G4:4 G4:4 E5:4 C5:2 D5:2 E5:2 F#5:2 G5:4 G4:4 G4:4 '
      'C5:4 D5:2 C5:2 B4:2 A4:2 B4:4 C5:2 B4:2 A4:2 G4:2 F#4:4 G4:2 A4:2 B4:2 G4:2 A4:12',
      '(G3 B3):8 A3:4 B3:12 C4:12 B3:12 A3:12 G3:12 D4:8 B3:4 (D3 C4):12')
# Brahms, Lullaby (Wiegenlied)
piece('LULLABY', 'BRAHMS', 'P_MUSICBOX', 76,
      'E4:2 E4:2 G4:6 E4:2 E4:4 G4:8 E4:2 G4:2 C5:4 B4:6 A4:2 A4:4 G4:4 D4:2 E4:2 F4:4 D4:4 D4:2 E4:2 '
      'F4:8 D4:2 F4:2 B4:2 A4:2 G4:4 B4:4 C5:12',
      'r:4 (C3 G3):12 (C3 G3):12 (F3 A3):12 (C3 G3):12 (G2 F3):12 (G2 F3):12 (G2 F3):12 (C3 G3):12', 0, 0)
# Mozart, Twelve Variations on "Ah vous dirai-je, maman": the theme
piece('TWINKLE THEME', 'MOZART', 'P_PIANO', 100,
      'C4:4 C4:4 G4:4 G4:4 A4:4 A4:4 G4:8 F4:4 F4:4 E4:4 E4:4 D4:4 D4:4 C4:8 '
      'G4:4 G4:4 F4:4 F4:4 E4:4 E4:4 D4:8 G4:4 G4:4 F4:4 F4:4 E4:4 E4:4 D4:8 '
      'C4:4 C4:4 G4:4 G4:4 A4:4 A4:4 G4:8 F4:4 F4:4 E4:4 E4:4 D4:4 D4:4 C4:8',
      'C3:16 F3:8 C3:8 F3:8 C3:8 G2:8 C3:8 C3:8 F3:8 C3:8 G2:8 C3:8 F3:8 C3:8 G2:8 C3:16 F3:8 C3:8 F3:8 C3:8 G2:8 C3:8')

def emit():
    c = ['/* SPDX-License-Identifier: MIT', ' * Generated by tools/make_pieces.py. The pieces are all in the public domain. */',
         '#pragma once', '#include "engine.h"', '']
    for i, (name, who, preset, tempo, ev) in enumerate(PIECES):
        c.append(f'static const eng_ev_t PIECE{i}[{len(ev)}] = {{')
        c += [f'    {{{t}, {n}, {ln}, {p}, {v}}},' for (t, n, ln, p, v) in ev]
        c.append('};')
    c.append('typedef struct { const char *name, *who; uint8_t preset, tempo; const eng_ev_t *ev; uint16_t n; } piece_t;')
    # the last piece is made by the FM-1 itself, new every time (app.c improv_make): its notes are in RAM
    c.append('#define IMPROV_N 200u                    /* its notes (about four minutes) */')
    c.append('static eng_ev_t IMPROV[IMPROV_N];')
    c.append(f'#define NPIECE {len(PIECES) + 1}u')
    c.append(f'#define PIECE_IMPROV {len(PIECES)}u')
    c.append('static const piece_t PIECES[NPIECE] = {')
    c += [f'    {{"{name}", "{who}", {preset}, {tempo}, PIECE{i}, {len(ev)}}},' for i, (name, who, preset, tempo, ev) in enumerate(PIECES)]
    c.append('    {"TAJ MAHAL IMPROVISATION", "AFTER PAUL HORN", P_TAJ, 60, IMPROV, IMPROV_N},')
    c.append('};')
    open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'app', 'pieces.h'), 'w').write('\n'.join(c) + '\n')
    for name, who, preset, tempo, ev in PIECES:
        print(f'{name:24} {who:10} {len(ev):4} notes, {max(e[0] + e[2] for e in ev) / 4:.0f} beats')

emit()
