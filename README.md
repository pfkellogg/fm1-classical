# BIG SCREEN CLASSICAL

**The best classical sounds we could fit in an M-VAVE FM-1, and a way to play them that a pianist, a harpsichordist
or a student would recognise.** Real recorded instruments (a Yamaha grand, a Flemish harpsichord, a pipe organ, string
sections, a solo violin, a cello section, a concert harp, a flute, a French horn, a choir, tubular bells), seven
historical tunings, concert pitch from Baroque 415 to Venetian 466, rooms from a dry studio to a cathedral and the Taj Mahal, and our
Double tracking grown into Triple and Quadruple, so one violin becomes a section. Eight classics play by themselves or
wait for you to learn them, a ninth piece is improvised by the FM-1 itself (after Paul Horn's *Inside*, 1968), and the
notes appear on a grand staff in FM-1 Big Screen.

![The Prelude in C playing on a harpsichord](docs/img/screen-playing.png)

- **Video, step by step:** [youtu.be/n0A4yAGm9Ks](https://youtu.be/n0A4yAGm9Ks) (6:51, every control in turn)
- **The printable guide (PDF, 4 pages, large print):** [aikellogg.com/classical/big-screen-classical-guide.pdf](https://aikellogg.com/classical/big-screen-classical-guide.pdf)
  (source: `docs/guide/guide.html`, printed with Chrome)
- **Download page:** [aikellogg.com/classical](https://aikellogg.com/classical/), or the
  [v1.2.1 release](https://github.com/pfkellogg/fm1-classical/releases/tag/v1.2.1)
- **New in 1.2.1:** MEANTONE corrected: E flat and B flat were 6.8 cents sharp; now true quarter-comma meantone
  (E flat +20.5, B flat +17.1 cents from equal; the wolf fifth G sharp to E flat is 737.6 cents). Built with the open
  pi32v2 LLVM toolchain and tested on a real FM-1.
- **New in 1.2.0:** Inside the Taj Mahal, after Paul Horn's 1968 album recorded alone
  under its dome. KNOB 2 has a seventh room, **TAJ MAHAL** (a note hangs about 20 s); PRESETS has **TAJ MAHAL FLUTE**
  (one flute under the dome; choosing it takes you into that room); SELECT has a ninth piece, **TAJ MAHAL
  IMPROVISATION**, that the FM-1 writes itself, new at every PLAY (see [The Taj Mahal](#the-taj-mahal)).
- **New in 1.1.3:** the screen reader (FM-1 Big Screen, aikellogg.com/speak, Charles Vestal's FM-1 Screen Reader)
  says a repeated word once: STRINGS was spoken "strings strings".
- **New in 1.1.2:** FM-1 Big Screen's spyglass shows the instrument's name in both sounds (it was only sent in
  BIG SCREEN, and then every frame instead of every 3 seconds); the top row of keys (C#5 to G5 at octave 0) plays at
  the touch of your recent notes, since it has no velocity converter and read the keys as soft and dark; STRINGS uses
  the violin section from G3 up (the cello section's top notes, G4 and higher, sounded muffled).
- **The Firmware Hub:** submitted 2026-12-03, waiting for review. Identity `FM-1_434`.

## The controls, and why each one is there

| Control | What it does | Why |
|---|---|---|
| **Keys** | Play. A soft touch is pianissimo, a hard one fortissimo (the screen shows PP to FF). | The FM-1's keys sense velocity; a harder note is louder *and* brighter, as on a real instrument. The top seven keys (C#5 to G5 at octave 0) are on a row with no converter: they play at the touch of your recent notes on the others. |
| **OCT- / OCT+** | The octave, three each way. | The FM-1 has 27 keys; Bach needs more. |
| **PRESETS** | The instrument: 22 of them (below). | |
| **ALGORITHM** | The tuning: EQUAL, WERCKMEISTER III (Bach's day, 1691), KIRNBERGER III (1779), VALLOTTI (1750s), MEANTONE (Renaissance: pure thirds), PYTHAGOREAN (medieval: pure fifths), JUST (pure chords in C). | Bach did not play in equal temperament. In Werckmeister C major is sweet and F sharp major restless, and that difference is part of the music. You can hear it here. |
| **SELECT** | The piece: Ode to Joy, Für Elise, the Prelude in C, Canon in D, Eine kleine Nachtmusik, the Minuet in G, Brahms' Lullaby, Mozart's Twinkle theme, and TAJ MAHAL IMPROVISATION (made by the FM-1, new at every PLAY). Each brings its own instrument and tempo. | |
| **PLAY** | The FM-1 plays the piece, both hands, on the staff with a playhead. | Hear how it goes before you learn it. |
| **REC** | LEARN: the keys light the next notes of the melody in green; when you play them, the left hand plays its part and the piece waits for your next notes. At the end: BRAVO and how many you got right. | You learn at your own speed, with the accompaniment around you. |
| **KNOB 1** | How much of the room you hear. | |
| **KNOB 2** | The room: DRY, STUDIO, CHAMBER, CONCERT HALL, CHURCH, CATHEDRAL, TAJ MAHAL, each with its own size, decay (6.5 s in the cathedral, about 20 s under the Taj Mahal's dome), early delay and darkness, as on Erik37. | A harpsichord belongs in a chamber, an organ in a church. |
| **KNOB 3** | Tone, dark to bright. | |
| **KNOB 4** | Tempo, named as a musician would: LARGO, ADAGIO, ANDANTE, MODERATO, ALLEGRO, PRESTO. | |
| **FX** | Tracking: SOLO, DOUBLE, TRIPLE, QUADRUPLE. | Abbey Road's ADT (FM-1 Big Screen's Double) with one, two or three copies, each a few milliseconds late and wandering on its own, spread across the stage. A section is many players, never exactly together: this is what makes one player sound like many. |
| **ENV** | The sustain pedal (lit while it is down). A MIDI pedal (CC 64) works too. | |
| **LFO** | Vibrato on the bowed, sung and blown instruments, starting a moment into the note as a player's does. | |
| **EDIT** | A layer under every note: strings, choir, organ or a flute an octave up. | |
| **SEL** | The split: a bass below middle C (cello, pizzicato, harp or timpani) while you play the tune above. | |
| **ARP** | ALBERTI (the classical low-high-middle-high bass), ARPEGGIO, or HARP (sweeping up and down). Hold a chord. | The Alberti bass is half of Mozart. |
| **GLO** | The SOUND: the FM-1's own, or BIG SCREEN (below). Held a second: concert pitch, A = 440, 442, 443, 432, 430, 415 (Baroque), 466. | |
| **SEQ** | The metronome, a wood block on each beat, higher on the first of four. | |
| **HOME** | The controls, on two pages. | |
| **SAVE** | Keeps all of this. | |
| **MIDI in** | Notes play, CC 64 is the sustain pedal, a program change picks the instrument. | |

## BIG SCREEN sound: no limits

The FM-1's flash holds about 650 KB of sound: about a second of each instrument's notes, looped. **GLO** switches the
sound to **BIG SCREEN**: the FM-1's own engine goes quiet and every note (yours, the pieces', the arpeggios', LEARN's
left hand) goes over USB to FM-1 Big Screen on the computer, tablet or TV, with the instrument's name, and its
**Rich** sound plays it with its full-size instruments (GeneralUser GS, 32 MB). The sustain pedal is the firmware's: a
note let go while the pedal is down goes off when the pedal comes up. In FM-1 Big Screen, set **Sound** to **Rich**
(Auto). The tuning, rooms and tracking are the FM-1's own sound's; in BIG SCREEN the computer's instrument plays in
equal temperament with its own reverb. In both sounds the firmware tells FM-1 Big Screen the instrument's name
(when it changes, and every 3 seconds), so the spyglass shows what you are playing.

## The instruments

| Instrument | Made of | Where |
|---|---|---|
| GRAND PIANO | The Salamander Grand Piano (a Yamaha C5, Alexander Holm, CC-BY 3.0): 8 notes, 1.5 s each | code |
| HARPSICHORD | VCSL's Flemish harpsichord: 6 notes | resources |
| PIPE ORGAN | VCSL's pipe organ (Simon Dalzell, Ivy Audio): 6 notes | resources |
| STRINGS | VSCO 2's cello section below G3, its violin section from G3 up, with vibrato: 7 notes | code |
| SOLO VIOLIN | VSCO 2's solo violin, with vibrato: 6 notes | code |
| CELLO | VSCO 2's cello section: 6 notes | code |
| PIZZICATO | VSCO 2's violin section, plucked: 5 notes | resources |
| HARP | VSCO 2's concert harp: 7 notes | resources |
| FLUTE | VSCO 2's flute, with vibrato: 5 notes | code |
| TAJ MAHAL FLUTE | The flute, alone in the middle, softer start and longer release; takes you into the TAJ MAHAL room | code |
| FRENCH HORN | VSCO 2's F horn: 5 notes | code |
| CHOIR | Rendered from GeneralUser GS (S. Christian Collins): 6 notes | resources |
| TUBULAR BELLS | VCSL's tubular bells: 4 notes | resources |
| CELESTA, GLOCKENSPIEL, TIMPANI, MUSIC BOX | Synthesised: four tuned resonators each, struck | (none) |
| STRING ORCHESTRA, PIANO & STRINGS, CATHEDRAL CHOIR, PASTORALE, TUTTI | Two of the above together | |

VSCO 2 Community Edition and VCSL are Versilian Studios' libraries, released CC0. Every note's pitch was measured
from the recording (the libraries number their octaves differently) and its tuning corrected to the cent, and each
note is looped where its wave lines up, with a crossfade. In tune: every instrument within a few cents of A = 440
(measured in the simulator, tools in `tools/`).

**The resource region.** The code area holds the piano, strings, violin, cello, flute and horn; the harpsichord,
harp, organ, bells, pizzicato and choir live in the FM-1's resource region (0x97000..0xDBFFF), which the firmware
package carries. fm1-base's installer writes it after the firmware; after an install with M-Flasher, write it with
`python3 base/tools/fm1_resources.py app/build/big-screen-classical-res.bin`. Without it those six are silent and the
screen says so.

## The Taj Mahal

In April 1968 the flutist Paul Horn played alone, at night, inside the Taj Mahal; its marble dome held each note long
after he stopped, so his lines came back to him as chords (*Inside*, 1969). Three things here are after that sound:

- **TAJ MAHAL room** (KNOB 2, after CATHEDRAL): the largest room, a long early delay, and a decay of about 20 s with
  the highs fading first. It works with every instrument.
- **TAJ MAHAL FLUTE** (PRESETS, one step left of GRAND PIANO): the flute, centred, with a softer start and a longer
  release. Choosing it moves you into the TAJ MAHAL room with at least 70 % of it (KNOB 1). LFO adds vibrato.
- **TAJ MAHAL IMPROVISATION** (SELECT, the ninth piece, "after Paul Horn"): the FM-1 writes its own flute line every
  time you press PLAY (`improv_make` in `app/app.c`), about five minutes long, at Larghetto 60. D dorian from D4 to D6;
  phrases of three to eight notes, mostly steps with quick turns and an occasional leap; each phrase comes to rest on a
  long D, A or F and is followed by 2 to 8 s of rest so the dome answers; about a third of the phrases echo the one
  before a fourth or a fifth away; the line climbs to its highest two thirds of the way through and ends on a long D.
  REC (LEARN) works with it too: a new tune to follow every time.

No recording of Paul Horn is used or imitated note for note: the improvisations are the FM-1's own.

## Two editions: Basic and Rich

| | BASIC | RICH |
|---|---|---|
| Download | 617 KB, one file | 1.1 MB: the firmware (879 KB) and its instruments (`-res.bin`, 255 KB) |
| Recorded notes | 25: two or three per instrument, a third of a second each, 16 kHz | 71: four to eight per instrument, up to 1.5 s each, 22 kHz |
| Sound | good for learning; the highest and lowest notes thinner (each recording stretches further) | every note close to a real recording |
| GLO: BIG SCREEN sound | no: a flashing panel says it needs the Rich samples, and where to get them | yes |
| Screen title | BIG SCREEN CLASSICAL BASIC | BIG SCREEN CLASSICAL |

Everything else (22 instruments, tunings, rooms, tracking, pieces, LEARN) is the same. Both have the same identity,
so either installs over the other as an update and keeps the saved settings. **Basic to Rich:** with Basic on the
FM-1, open [Install RICH](https://aikellogg.com/classical/rich/install/) in Chrome or Edge and click Install: Basic
updates itself (no M-Flasher, no download mode) and the page writes the instruments right after. Tested on a real FM-1
2026-12-03: Rich 1.0 → Basic → Rich through the two pages, the harpsichord (from the instruments) playing after.

Building both: `tools/make_editions.sh 1.2.1` (dist/basic, dist/rich, and each one's installer page in dist/site/).
Basic's samples: `tools/build_samples.py --basic`.

## Installing

Back up what your FM-1 has first. The easy way: [aikellogg.com/classical](https://aikellogg.com/classical/), Install BASIC
or Install RICH, in Chrome or Edge (fm1-base's installer page: it writes Rich's instruments by itself). With M-Flasher:

    M-Flasher download-mode                       # (SLOOP and some others: hold OCT- and OCT+ for 5 seconds instead)
    M-Flasher backup ~/Documents/M-Flasher/backups
    M-Flasher firmware app/build/big-screen-classical.fwsc --yes --restart
    python3 base/tools/fm1_resources.py app/build/big-screen-classical-res.bin --port "CLASSICAL FM-1"
    M-Flasher download-mode && M-Flasher restart  # the firmware finds its resources at power-on

The FM-1 shows up as **CLASSICAL FM-1** (USB MIDI and USB audio). Tested on a real FM-1: the harpsichord (from the
resource region) and the grand piano (from the code area) both play A at 440.0 Hz. To go back, restore your backup
with M-Flasher.

## How much of the FM-1 it uses

Measured in Joakim Eriksson's [FM-1 emulator](https://joakimeriksson.github.io/fm1-emu) at the chip's real cycle
counts (`tools/cpu.py`): 20 voices (the layered PIANO & STRINGS, ten keys held, in the concert hall) use 67% of the
processor, with no breakups. The audio path runs from RAM.

## Building

    python3 tools/render_gs.py          # the choir, from GeneralUser GS (fluidsynth)
    python3 tools/build_samples.py      # app/samples.c and app/res.bin (needs VSCO-2-CE and VCSL in samples/src)
    python3 tools/make_pieces.py        # app/pieces.h
    python3 base/tools/build.py app     # app/build/big-screen-classical.fwsc (with its resources)
    python3 base/tools/build.py app --host && app/build/host/big-screen-classical_host app/tests/tour.txt OUT

## Credits

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal (MPL-2.0). Piano: the Salamander
Grand Piano by Alexander Holm (CC-BY 3.0). Strings, harp, flute, horn: VSCO 2 Community Edition; harpsichord, organ,
bells: VCSL; both by Versilian Studios (CC0), the organ sampled by Simon Dalzell of Ivy Audio. Choir: GeneralUser GS by
S. Christian Collins. The pieces are all in the public domain. Double tracking after Abbey Road's ADT (1966). Made by
Patrick Kellogg ([aikellogg.com](https://aikellogg.com)). MIT licence.
