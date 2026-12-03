/* SPDX-License-Identifier: MIT
 * BIG SCREEN CLASSICAL: the sampled instruments (app/samples.c, app/res.bin; tools/build_samples.py) */
#pragma once
#include <stdint.h>
#define SMP_EDITION "RICH"
#define SMP_RATE 22050
#define SMP_NINST 12
#define SMP_RES_LEN 260860u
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
#define SI_ORGAN 10
#define SI_BELLS 11
typedef struct {
    uint32_t off, n, ls, le;   /* bytes into its bank; samples; the loop [ls, le] */
    int16_t pred;              /* the coder at the loop's start */
    uint8_t idx, root;
    int8_t cents;              /* how far the recording is from its root (measured): taken off when played */
    uint8_t bank;              /* 0 SMP_DATA (the code area), 1 the resource region (plat_res) */
} smp_zone_t;
typedef struct {
    const char *name;
    uint8_t first, n, sustain;
} smp_inst_t;
extern const uint8_t SMP_DATA[425593];
extern const smp_zone_t SMP_ZONES[71];
extern const smp_inst_t SMP_INST[SMP_NINST];
