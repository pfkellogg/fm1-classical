/* SPDX-License-Identifier: MIT
 * BIG SCREEN CLASSICAL: the sampled instruments (app/samples.c, tools/build_samples.py) */
#pragma once
#include <stdint.h>
#define SMP_RATE 22050
#define SMP_NINST 10
#define SI_PIANO 0
#define SI_HARPSICHORD 1
#define SI_STRINGS 2
#define SI_VIOLIN 3
#define SI_CELLO 4
#define SI_HARP 5
#define SI_FLUTE 6
#define SI_HORN 7
#define SI_CHOIR 8
#define SI_PIZZICATO 9
typedef struct {
    uint32_t off, n, ls, le;   /* bytes into SMP_DATA; samples; the loop [ls, le] */
    int16_t pred;              /* the coder at the loop's start */
    uint8_t idx, root;
    int8_t cents;              /* how far the recording is from its root (measured): taken off when played */
} smp_zone_t;
typedef struct {
    const char *name;
    uint8_t first, n, sustain;
} smp_inst_t;
extern const uint8_t SMP_DATA[430456];
extern const smp_zone_t SMP_ZONES[60];
extern const smp_inst_t SMP_INST[SMP_NINST];
