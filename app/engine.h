/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com) */
/* BIG SCREEN CLASSICAL's sound: the instruments, the tunings, the doubling (Double, Triple, Quadruple tracking), the
 * rooms, and a player for the pieces, the arpeggios and the metronome (clocked inside the render). engine.c, compiled
 * at -O2, its audio path in RAM. The main loop talks to it through eng_* calls that only queue; the audio interrupt
 * (eng_render) takes them at the start of its next block. */
#pragma once
#include <stdint.h>

#define ENG_SR 44100.0f
#define ENG_NV 20u                       /* voices: 20 held keep up on the FM-1 (measured, tools/cpu.py) */

/* the instruments (PRESETS) */
enum { P_PIANO, P_HARPSICHORD, P_ORGAN, P_STRINGS, P_VIOLIN, P_CELLO, P_PIZZ, P_HARP, P_FLUTE, P_HORN, P_CHOIR,
       P_CELESTA, P_GLOCK, P_BELLS, P_TIMPANI, P_MUSICBOX, P_ORCHESTRA, P_PIANO_STR, P_CATHEDRAL, P_PASTORALE,
       P_TUTTI, P_TAJ, NPRESET };
/* a layer under every note (EDIT) and the bass of the split (SEL: the keys below C4) */
enum { LAY_OFF, LAY_STRINGS, LAY_CHOIR, LAY_ORGAN, LAY_FLUTE8, NLAY };
enum { SPL_OFF, SPL_CELLO, SPL_PIZZ, SPL_HARP, SPL_TIMPANI, NSPL };
/* the tunings (ALGORITHM) */
enum { T_EQUAL, T_WERCKMEISTER, T_KIRNBERGER, T_VALLOTTI, T_MEANTONE, T_PYTHAGOREAN, T_JUST, NTEMP };
/* the rooms (KNOB 2) */
enum { R_DRY, R_STUDIO, R_CHAMBER, R_HALL, R_CHURCH, R_CATHEDRAL, R_TAJ, NROOM };
/* doubling (FX) */
enum { D_OFF, D_DOUBLE, D_TRIPLE, D_QUAD, ND };
/* arpeggios (ARP) */
enum { A_OFF, A_ALBERTI, A_UP, A_HARP, NARP };

extern const char *const PRESET_NAME[NPRESET];
extern const char *const PRESET_FAMILY[NPRESET];
extern const uint16_t PRESET_INK[NPRESET];
extern const char *const LAY_NAME[NLAY];
extern const char *const SPL_NAME[NSPL];
extern const char *const TEMP_NAME[NTEMP];
extern const char *const TEMP_ABOUT[NTEMP];
extern const char *const ROOM_NAME[NROOM];
extern const char *const D_NAME[ND];
extern const char *const ARP_NAME[NARP];
#define NPITCH 7u
extern const uint16_t CONCERT_A[NPITCH];

/* what the engine plays with (eng_set copies it; the render takes its own copy) */
typedef struct {
    uint8_t preset, layer, split, temp, room, dbl, arp;
    uint8_t pitch;                       /* CONCERT_A[pitch] */
    uint8_t verb;                        /* 0 .. 20: how much of the room */
    uint8_t tone;                        /* 0 .. 20: dark .. bright (10 as recorded) */
    uint8_t vibrato, pedal, metro;       /* on / off */
    uint8_t tempo;                       /* 40 .. 208 quarter notes a minute (the pieces, the arpeggios, the metronome) */
    uint8_t out;                         /* the sound: 0 the FM-1's own; 1 BIG SCREEN: every note goes out over USB to
                                          * FM-1 Big Screen, which plays it with its full-size instruments */
} eng_conf_t;

/* a piece: notes on a grid of sixteenths; part 0 the melody (the right hand), 1 the rest */
typedef struct {
    uint16_t at;                         /* sixteenths from the start */
    uint8_t note, len, part, vel;        /* len in sixteenths */
} eng_ev_t;

void eng_init(void);
void eng_set(const eng_conf_t *c);
/* a note from a key or MIDI: src pairs its on and off (0 .. 63); vel 0 = off; split_ok: the split's bass may take it */
void eng_note(uint32_t src, int32_t note, uint32_t vel, int split_ok);
void eng_all_off(void);
void eng_panic(void);
/* the piece player: play (both parts, at conf.tempo), or with only the accompaniment (part 1: the learner plays
 * part 0). eng_play(0, 0, 0) stops */
void eng_play(const eng_ev_t *ev, uint32_t n, int part1_only);
int32_t eng_play_pos(void);              /* sixteenths into the piece now, -1 stopped */
void eng_render(int32_t *lr, uint32_t n, uint32_t master_q12);
int eng_out(uint32_t *pkt);              /* BIG SCREEN: the next USB-MIDI packet to send (main loop); 0 none */

/* for the screen */
void eng_sounding(uint32_t out[4]);      /* the notes sounding now: bit n of 128 */
uint32_t eng_level(void);                /* 0 .. 255 */
uint32_t eng_voices(void);
int eng_have_res(void);
int eng_needs_res(void);
int eng_basic(void);                  /* the resource region's instruments are installed */
