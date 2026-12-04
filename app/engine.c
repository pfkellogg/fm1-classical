/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com). Built on fm1-base by Charles Vestal (MPL-2.0). */
/* BIG SCREEN CLASSICAL's sound engine.
 *   voices    a sampler for the recorded instruments (IMA ADPCM zones read in place from the flash, looped), resonators
 *             for the struck ones (celesta, glockenspiel, tubular bells, timpani, music box), an additive pipe organ
 *   tuning    concert pitch (A = 415 .. 466) and seven temperaments, from equal to just
 *   doubling  Double, Triple and Quadruple tracking: Abbey Road's ADT (FM-1 Big Screen's Double, src/double.rs), one,
 *             two or three copies a few milliseconds late, each wandering on its own, spread across the stage
 *   rooms     an 8-line feedback delay network: studio, chamber, concert hall, church, cathedral
 *   clock     the pieces, the arpeggios and the metronome, to 16 samples
 * The audio path runs from RAM (PLAT_RAM_CODE): no calls into the flash, no divisions in the sample loops. */
#include "engine.h"
#include "samples.h"
#include "plat.h"

#define AI __attribute__((always_inline))
static inline AI float fm_fabsf(float x);
static inline AI float fm_minf(float a, float b);
static inline AI float fm_maxf(float a, float b);
static inline AI float fm_clampf(float x, float lo, float hi);
static inline AI float fm_floorf(float x);
static inline AI float fm_exp2_nf(int32_t n, float f);
static inline AI float fm_exp2f(float x);
static inline AI float fm_expf(float x);
static inline AI float fm_log2f(float x);
static inline AI float fm_tanhf(float x);
static inline AI float fm_sin_pi(float x);
static inline AI float fm_wrap_pi(float x);
static inline AI float fm_sinf(float x);
static inline AI float fm_cosf(float x);
static inline AI float fm_sqrtf(float x);
#include "fastmath.h"

#define SR ENG_SR
#define CR 16u
#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

/* ------------------------------------------------------------------ names --- */
const char *const PRESET_NAME[NPRESET] = {
    "GRAND PIANO", "HARPSICHORD", "PIPE ORGAN", "STRINGS", "SOLO VIOLIN", "CELLO", "PIZZICATO", "HARP", "FLUTE",
    "FRENCH HORN", "CHOIR", "CELESTA", "GLOCKENSPIEL", "TUBULAR BELLS", "TIMPANI", "MUSIC BOX", "STRING ORCHESTRA",
    "PIANO & STRINGS", "CATHEDRAL CHOIR", "PASTORALE", "TUTTI", "TAJ MAHAL FLUTE"};
const char *const PRESET_FAMILY[NPRESET] = {
    "KEYBOARD", "KEYBOARD", "KEYBOARD", "STRINGS", "STRINGS", "STRINGS", "STRINGS", "STRINGS", "WOODWIND", "BRASS",
    "VOICES", "PERCUSSION", "PERCUSSION", "PERCUSSION", "PERCUSSION", "PERCUSSION", "ENSEMBLE", "ENSEMBLE", "ENSEMBLE",
    "ENSEMBLE", "ENSEMBLE", "WOODWIND"};
const uint16_t PRESET_INK[NPRESET] = {
    RGB(240, 200, 120), RGB(220, 170, 90), RGB(200, 160, 230), RGB(230, 120, 90), RGB(240, 140, 100), RGB(200, 100, 70),
    RGB(250, 160, 120), RGB(240, 210, 140), RGB(140, 210, 230), RGB(240, 190, 70), RGB(170, 200, 250), RGB(190, 230, 250),
    RGB(150, 220, 250), RGB(220, 220, 160), RGB(210, 130, 110), RGB(250, 190, 220), RGB(230, 120, 90), RGB(240, 200, 120),
    RGB(170, 200, 250), RGB(140, 210, 160), RGB(250, 200, 90), RGB(245, 240, 225)};
const char *const LAY_NAME[NLAY] = {"OFF", "+ STRINGS", "+ CHOIR", "+ ORGAN", "+ FLUTE 8VA"};
const char *const SPL_NAME[NSPL] = {"OFF", "CELLO BASS", "PIZZICATO BASS", "HARP BASS", "TIMPANI"};
const char *const TEMP_NAME[NTEMP] = {"EQUAL", "WERCKMEISTER III", "KIRNBERGER III", "VALLOTTI", "MEANTONE",
                                      "PYTHAGOREAN", "JUST (C)"};
const char *const TEMP_ABOUT[NTEMP] = {"today's piano", "Bach's day, 1691", "Bach's pupil, 1779", "Italy, 1750s",
                                       "Renaissance: pure thirds", "medieval: pure fifths", "pure chords in C"};
const char *const ROOM_NAME[NROOM] = {"DRY", "STUDIO", "CHAMBER", "CONCERT HALL", "CHURCH", "CATHEDRAL", "TAJ MAHAL"};
const char *const D_NAME[ND] = {"SOLO", "DOUBLE", "TRIPLE", "QUADRUPLE"};
const char *const ARP_NAME[NARP] = {"OFF", "ALBERTI", "ARPEGGIO", "HARP"};
const uint16_t CONCERT_A[NPITCH] = {440, 442, 443, 432, 430, 415, 466};

/* each temperament's offsets from equal temperament, in cents, C .. B, with A at 0 */
static const float TEMP_CENTS[NTEMP][12] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {11.7f, 1.9f, 3.9f, 5.8f, 1.9f, 9.7f, 0.0f, 7.8f, 3.9f, 0.0f, 7.8f, 3.9f},
    {10.3f, 0.5f, 3.5f, 4.4f, -3.4f, 8.3f, 0.5f, 6.9f, 2.5f, 0.0f, 6.4f, -1.4f},
    {5.9f, 0.0f, 2.0f, 3.9f, -2.0f, 7.8f, -2.0f, 3.9f, 2.0f, 0.0f, 5.9f, -3.9f},
    {10.3f, -13.7f, 3.5f, 27.4f, -3.4f, 13.7f, -10.2f, 6.9f, -17.1f, 0.0f, 24.0f, -6.8f},
    {-5.9f, 7.8f, -2.0f, -11.7f, 2.0f, -7.8f, 5.9f, -3.9f, 9.8f, 0.0f, -9.8f, 3.9f},
    {15.6f, 27.3f, 19.5f, 31.2f, 1.9f, 13.6f, 5.8f, 17.6f, 29.3f, 0.0f, 33.2f, 3.9f},
};

/* ---------------------------------------------------------------- the parts --- */
enum { K_NONE, K_SMP, K_ORGAN, K_MODAL };
enum { MS_CELESTA, MS_GLOCK, MS_BELLS, MS_TIMPANI, MS_TINE, NMS };
typedef struct {
    uint8_t kind, inst;                  /* K_*; SI_* or MS_* */
    int8_t oct;                          /* octaves up or down */
    float gain, att, rel;                /* level, attack (s), release (s) */
    float pan;                           /* its seat on the stage, -1 .. 1 */
} part_t;
#define PT(k, i, o, g, a, r, p) {k, i, o, g, a, r, p}
static const part_t PRESET_PART[NPRESET][2] = {
    {PT(K_SMP, SI_PIANO, 0, 1.0f, 0.002f, 0.30f, 0.0f)},
    {PT(K_SMP, SI_HARPSICHORD, 0, 0.9f, 0.002f, 0.12f, 0.0f)},
    {PT(K_SMP, SI_ORGAN, 0, 0.9f, 0.03f, 0.12f, 0.0f)},
    {PT(K_SMP, SI_STRINGS, 0, 1.0f, 0.09f, 0.40f, -0.1f)},
    {PT(K_SMP, SI_VIOLIN, 0, 1.0f, 0.05f, 0.25f, -0.3f)},
    {PT(K_SMP, SI_CELLO, 0, 1.0f, 0.06f, 0.30f, 0.3f)},
    {PT(K_SMP, SI_PIZZICATO, 0, 1.0f, 0.001f, 0.20f, 0.0f)},
    {PT(K_SMP, SI_HARP, 0, 1.0f, 0.001f, 4.0f, -0.2f)},
    {PT(K_SMP, SI_FLUTE, 0, 1.0f, 0.04f, 0.18f, -0.15f)},
    {PT(K_SMP, SI_HORN, 0, 1.0f, 0.06f, 0.30f, 0.25f)},
    {PT(K_SMP, SI_CHOIR, 0, 1.0f, 0.18f, 0.55f, 0.0f)},
    {PT(K_MODAL, MS_CELESTA, 1, 0.8f, 0.001f, 0.30f, 0.0f)},
    {PT(K_MODAL, MS_GLOCK, 1, 0.6f, 0.001f, 3.00f, 0.0f)},
    {PT(K_SMP, SI_BELLS, 0, 0.8f, 0.001f, 2.50f, 0.0f)},
    {PT(K_MODAL, MS_TIMPANI, -1, 0.3f, 0.001f, 1.20f, 0.0f)},
    {PT(K_MODAL, MS_TINE, 1, 1.0f, 0.001f, 2.50f, 0.0f)},
    {PT(K_SMP, SI_STRINGS, 0, 0.9f, 0.09f, 0.40f, -0.3f), PT(K_SMP, SI_CELLO, -1, 0.7f, 0.07f, 0.40f, 0.35f)},
    {PT(K_SMP, SI_PIANO, 0, 1.0f, 0.002f, 0.30f, 0.0f), PT(K_SMP, SI_STRINGS, 0, 0.45f, 0.25f, 0.60f, -0.2f)},
    {PT(K_SMP, SI_CHOIR, 0, 1.0f, 0.2f, 0.60f, 0.0f), PT(K_SMP, SI_ORGAN, -1, 0.35f, 0.06f, 0.15f, 0.0f)},
    {PT(K_SMP, SI_FLUTE, 1, 0.9f, 0.05f, 0.20f, -0.25f), PT(K_SMP, SI_STRINGS, 0, 0.55f, 0.15f, 0.45f, 0.2f)},
    {PT(K_SMP, SI_STRINGS, 0, 0.9f, 0.08f, 0.40f, -0.3f), PT(K_SMP, SI_HORN, 0, 0.6f, 0.07f, 0.35f, 0.3f)},
    {PT(K_SMP, SI_FLUTE, 0, 1.0f, 0.07f, 0.90f, 0.0f)},   /* one flute under the dome (TAJ MAHAL room) */
};
static const part_t LAYER_PART[NLAY] = {
    {K_NONE, 0, 0, 0, 0, 0, 0}, PT(K_SMP, SI_STRINGS, 0, 0.45f, 0.25f, 0.60f, -0.25f),
    PT(K_SMP, SI_CHOIR, 0, 0.45f, 0.25f, 0.60f, 0.0f), PT(K_SMP, SI_ORGAN, 0, 0.3f, 0.06f, 0.15f, 0.0f),
    PT(K_SMP, SI_FLUTE, 1, 0.45f, 0.05f, 0.20f, -0.2f)};
static const part_t SPLIT_PART[NSPL] = {
    {K_NONE, 0, 0, 0, 0, 0, 0}, PT(K_SMP, SI_CELLO, -1, 1.0f, 0.06f, 0.35f, 0.35f),
    PT(K_SMP, SI_PIZZICATO, -1, 1.0f, 0.001f, 0.20f, 0.3f), PT(K_SMP, SI_HARP, -1, 1.0f, 0.001f, 1.5f, 0.2f),
    PT(K_MODAL, MS_TIMPANI, -1, 0.5f, 0.001f, 1.2f, 0.2f)};
#define SPLIT_NOTE 60                    /* the split's bass: the keys below C4 */

/* the struck instruments: four partials each (frequency ratios, levels, how long each rings relative to the first),
 * the first's ring (s at C4), the mallet's noise */
static const float MS_F[NMS][4] = {{1.0f, 3.99f, 9.8f, 2.0f}, {1.0f, 2.76f, 5.40f, 8.93f}, {0.5f, 1.0f, 1.19f, 2.0f},
                                   {1.0f, 1.50f, 1.99f, 2.44f}, {1.0f, 5.93f, 11.6f, 17.3f}};
static const float MS_A[NMS][4] = {{1.0f, 0.22f, 0.07f, 0.10f}, {1.0f, 0.45f, 0.25f, 0.10f}, {0.45f, 1.0f, 0.5f, 0.35f},
                                   {1.0f, 0.55f, 0.40f, 0.25f}, {1.0f, 0.20f, 0.08f, 0.04f}};
static const float MS_T[NMS][4] = {{1.0f, 0.35f, 0.15f, 0.6f}, {1.0f, 0.70f, 0.45f, 0.30f}, {1.6f, 1.0f, 0.70f, 0.50f},
                                   {1.0f, 0.70f, 0.55f, 0.40f}, {1.0f, 0.30f, 0.15f, 0.10f}};
static const float MS_RING[NMS] = {1.8f, 2.8f, 6.0f, 2.2f, 2.4f};
static const float MS_NOISE[NMS] = {0.05f, 0.15f, 0.08f, 0.35f, 0.02f};

/* ----------------------------------------------------------------- tables --- */
#define SIN_N 512u
static float SIN_T[SIN_N + 1u];
#define ORG_N 1024u
static float ORG_T[ORG_N + 1u];
static inline AI float sin_t(float ph)
{
    float f = ph * (float)SIN_N;
    uint32_t i = (uint32_t)f;
    float fr = f - (float)i;
    i &= SIN_N - 1u;
    return SIN_T[i] + (SIN_T[i + 1u] - SIN_T[i]) * fr;
}
static uint32_t rs = 0x2545F491u;
static inline AI uint32_t urand(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static inline AI float nrand(void) { return (float)(int32_t)urand() * (1.0f / 2147483648.0f); }
static inline AI float decay_k(float secs) { return secs <= 0.0f ? 0.0f : fm_exp2f(-9.966f / (secs * SR)); }

static const int16_t IMA_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
    1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int8_t IMA_IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

/* ----------------------------------------------------------------- voices --- */
typedef struct {
    uint8_t on, held, src, kind, inst, decays;
    int16_t note;
    uint32_t delay;                      /* samples before it starts */
    float t, env, amp, att_inc, rel_k, dec_k, gain;
    float gl, gr;
    float lp, lpk;                       /* brightness */
    float vib;                           /* the vibrato's phase */
    float base_step;
    /* the sampler */
    const smp_zone_t *z;
    float pos, step, sa, sb;
    int32_t bi, di, pred, idx;
    /* the organ */
    float ph, inc, chiff;
    /* the resonators */
    float y1[4], y2[4], mc[4], mr2[4];
} voice_t;
static voice_t vo[ENG_NV];
static const uint8_t *res_base;          /* the resource region's samples (plat_res); 0: not installed */

static eng_conf_t conf_q, conf;
static volatile uint32_t conf_n, conf_seen;
static float tune_mul[12];               /* each pitch class's frequency multiplier: concert pitch and temperament */

typedef struct {
    uint8_t type, src, split_ok, vel;
    int16_t note;
} cmd_t;
enum { C_ON = 1, C_OFF, C_ALLOFF };
#define NCMD 64u
static cmd_t cq[NCMD];
static volatile uint32_t cq_w, cq_r;

void eng_note(uint32_t src, int32_t note, uint32_t vel, int split_ok)
{
    uint32_t w = cq_w;
    if (w - cq_r >= NCMD)
        return;
    cq[w & (NCMD - 1u)].type = vel ? C_ON : C_OFF;
    cq[w & (NCMD - 1u)].src = (uint8_t)src;
    cq[w & (NCMD - 1u)].note = (int16_t)note;
    cq[w & (NCMD - 1u)].vel = (uint8_t)vel;
    cq[w & (NCMD - 1u)].split_ok = (uint8_t)split_ok;
    __asm__ volatile("" ::: "memory");
    cq_w = w + 1u;
}
void eng_all_off(void)
{
    uint32_t w = cq_w;
    if (w - cq_r >= NCMD)
        return;
    cq[w & (NCMD - 1u)].type = C_ALLOFF;
    __asm__ volatile("" ::: "memory");
    cq_w = w + 1u;
}
void eng_set(const eng_conf_t *c)
{
    conf_q = *c;
    __asm__ volatile("" ::: "memory");
    conf_n++;
}

static PLAT_RAM_CODE voice_t *voice_free(void)
{
    uint32_t i, best = 0;
    float low = 1e9f;
    for (i = 0; i < ENG_NV; i++)
        if (!vo[i].on)
            return &vo[i];
    for (i = 0; i < ENG_NV; i++) {       /* all busy: the quietest released one, else the quietest */
        float e = vo[i].env * vo[i].gain + (vo[i].held ? 10.0f : 0.0f);
        if (e < low) {
            low = e;
            best = i;
        }
    }
    return &vo[best];
}

static PLAT_RAM_CODE void voice_start(const part_t *p, uint32_t src, int32_t note, uint32_t vel, uint32_t delay)
{
    voice_t *v;
    float hz, fv = (float)vel * (1.0f / 127.0f), bright, cut;
    int32_t n = note + 12 * p->oct;
    uint32_t m;
    if (p->kind == K_NONE)
        return;
    while (n < 21)
        n += 12;
    while (n > 108)
        n -= 12;
    v = voice_free();
    for (m = 0; m < sizeof *v / sizeof(uint32_t); m++)
        ((uint32_t *)v)[m] = 0u;
    v->on = 1;
    v->held = 1;
    v->src = (uint8_t)src;
    v->kind = p->kind;
    v->inst = p->inst;
    v->note = (int16_t)n;
    v->delay = delay;
    hz = 440.0f * fm_exp2f(((float)n - 69.0f) * (1.0f / 12.0f)) * tune_mul[n % 12];
    v->amp = (0.12f + 0.88f * fv * fv) * p->gain;
    v->gain = v->amp;
    v->att_inc = 1.0f / (p->att * SR + 1.0f);
    v->rel_k = decay_k(p->rel);
    v->dec_k = 1.0f;
    {                                    /* its seat, and a little spread by pitch */
        float pan = fm_clampf(p->pan + ((float)n - 60.0f) * (0.4f / 30.0f), -0.95f, 0.95f);
        v->gl = fm_sqrtf(0.5f * (1.0f - pan));
        v->gr = fm_sqrtf(0.5f * (1.0f + pan));
    }
    /* brightness: a harder key, a brighter note; TONE darker or brighter */
    bright = fm_exp2f(((float)conf.tone - 10.0f) * 0.12f);
    cut = (900.0f + 14000.0f * fv * fv) * bright;
    v->lpk = 1.0f - fm_expf(-6.2831853f * fm_clampf(cut, 300.0f, 19000.0f) * (1.0f / SR));
    if (p->kind == K_SMP && SMP_ZONES[SMP_INST[p->inst].first].bank && !res_base) {
        v->on = 0;                       /* (its sounds are in the resource region, not installed: silent) */
        return;
    }
    if (p->kind == K_SMP) {
        const smp_inst_t *in = &SMP_INST[p->inst];
        uint32_t z, best = in->first;
        int32_t d = 999;
        for (z = in->first; z < (uint32_t)in->first + in->n; z++) {   /* the zone with the nearest root */
            int32_t e = n - (int32_t)SMP_ZONES[z].root;
            e = e < 0 ? -e : e;
            if (e < d) {
                d = e;
                best = z;
            }
        }
        v->z = &SMP_ZONES[best];
        v->base_step = (float)SMP_RATE * (1.0f / SR) * hz
                       / (440.0f * fm_exp2f(((float)v->z->root - 69.0f + (float)v->z->cents * 0.01f) * (1.0f / 12.0f)));
        v->step = v->base_step;
        v->pos = 0.0f;
        v->bi = -1;
        v->di = 0;
        v->pred = 0;
        v->idx = 0;
        v->decays = !in->sustain;
        if (v->decays) {                 /* how long it rings: by instrument, shorter up high */
            float t60;
            if (p->inst == SI_PIANO)
                t60 = 16.0f * fm_exp2f(-((float)n - 36.0f) * (1.0f / 17.0f));
            else if (p->inst == SI_HARPSICHORD)
                t60 = 9.0f * fm_exp2f(-((float)n - 36.0f) * (1.0f / 24.0f));
            else if (p->inst == SI_HARP)
                t60 = 11.0f * fm_exp2f(-((float)n - 36.0f) * (1.0f / 22.0f));
            else if (p->inst == SI_BELLS)
                t60 = 9.0f * fm_exp2f(-((float)n - 60.0f) * (1.0f / 30.0f));
            else
                t60 = 1.1f;
            v->dec_k = decay_k(fm_clampf(t60, 0.6f, 22.0f));
        }
    } else if (p->kind == K_ORGAN) {
        v->inc = hz * (1.0f / SR);
        v->ph = (float)(urand() >> 9) * (1.0f / 8388608.0f);
        v->chiff = 0.35f * fv + 0.1f;
        v->lpk = 1.0f - fm_expf(-6.2831853f * fm_clampf(5000.0f * bright, 800.0f, 16000.0f) * (1.0f / SR));
    } else {                             /* the resonators: struck once */
        const uint32_t s = p->inst;
        float ring = MS_RING[s] * fm_exp2f(-((float)n - 60.0f) * (1.0f / 24.0f));
        for (m = 0; m < 4u; m++) {
            float f = hz * MS_F[s][m], ph = f * (1.0f / SR), r;
            if (f > 18000.0f)
                continue;
            r = decay_k(ring * MS_T[s][m]);
            v->mc[m] = 2.0f * r * fm_cosf(6.2831853f * ph);   /* (exact: a low note's pitch hangs on it) */
            v->mr2[m] = r * r;
            v->y1[m] = MS_A[s][m] * sin_t(ph);   /* the strike: the impulse response starts here */
        }
        v->chiff = MS_NOISE[s] * (0.4f + fv);
        v->env = 1.0f;
        v->att_inc = 0.0f;
        v->decays = 2;                   /* (done when it has rung out) */
    }
}

/* BIG SCREEN: the notes go out over USB (channel 1) to FM-1 Big Screen, which plays them with its own instruments
 * (picked by the sound's name: app.c sends it). The sustain pedal is the FM-1's: a note let go while the pedal is down
 * goes off when the pedal comes up */
static int8_t out_note[64];
static uint64_t out_pedal;               /* bit src: its note-off waits for the pedal */
#define OUTQ 128u                        /* the notes going out: queued here, sent by the main loop (eng_out) */
static uint32_t outq[OUTQ];
static volatile uint32_t outq_w, outq_r;
static inline AI void out_send(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint32_t w = outq_w;
    if (w - outq_r < OUTQ) {
        outq[w & (OUTQ - 1u)] = (st >> 4) | st << 8 | d1 << 16 | d2 << 24;
        __asm__ volatile("" ::: "memory");
        outq_w = w + 1u;
    }
}
int eng_out(uint32_t *pkt)
{
    if (outq_r == outq_w)
        return 0;
    *pkt = outq[outq_r & (OUTQ - 1u)];
    __asm__ volatile("" ::: "memory");
    outq_r++;
    return 1;
}
static PLAT_RAM_CODE void out_off(uint32_t src)
{
    if (src < 64u && out_note[src] >= 0) {
        out_send(0x80u, (uint32_t)out_note[src], 0u);
        out_note[src] = -1;
    }
    if (src < 64u)
        out_pedal &= ~((uint64_t)1u << src);
}
static PLAT_RAM_CODE void out_all_off(void)
{
    uint32_t s;
    for (s = 0; s < 64u; s++)
        out_off(s);
}

/* a key's note: the preset's parts, the layer, or the split's bass */
static PLAT_RAM_CODE void note_on(uint32_t src, int32_t note, uint32_t vel, int split_ok, uint32_t delay)
{
    if (conf.out) {                      /* BIG SCREEN: out over USB, the instrument's octave on it */
        int32_t n = note + 12 * PRESET_PART[conf.preset][0].oct;
        if (src >= 64u || n < 0 || n > 127)
            return;
        out_off(src);
        out_send(0x90u, (uint32_t)n, vel ? vel : 1u);
        out_note[src] = (int8_t)n;
        return;
    }
    if (split_ok && conf.split && note < SPLIT_NOTE) {
        voice_start(&SPLIT_PART[conf.split], src, note, vel, delay);
        return;
    }
    voice_start(&PRESET_PART[conf.preset][0], src, note, vel, delay);
    voice_start(&PRESET_PART[conf.preset][1], src, note, vel, delay);
    if (conf.layer)
        voice_start(&LAYER_PART[conf.layer], src, note, vel, delay);
}
static PLAT_RAM_CODE void note_off(uint32_t src)
{
    uint32_t i;
    if (src < 64u && out_note[src] >= 0) {
        if (conf.pedal)
            out_pedal |= (uint64_t)1u << src;
        else
            out_off(src);
    }
    for (i = 0; i < ENG_NV; i++)
        if (vo[i].on && vo[i].src == src)
            vo[i].held = 0;
}

/* ------------------------------------------------------- the voices' sound --- */
static inline AI int32_t ima(uint32_t code, int32_t *pred, int32_t *idx)
{
    int32_t step = IMA_STEP[*idx], diff = step >> 3, p;
    if (code & 4u) diff += step;
    if (code & 2u) diff += step >> 1;
    if (code & 1u) diff += step >> 2;
    p = *pred + ((code & 8u) ? -diff : diff);
    p = p > 32767 ? 32767 : p < -32768 ? -32768 : p;
    *pred = p;
    *idx += IMA_IDX[code & 7u];
    *idx = *idx < 0 ? 0 : *idx > 88 ? 88 : *idx;
    return p;
}

static PLAT_RAM_CODE int voice_run(voice_t *v, float *bl, float *br, uint32_t n, int pedal)
{
    float xb[CR];
    uint32_t i;
    float env = v->env, g, lp = v->lp, lpk = v->lpk;
    int gate = v->held || pedal;         /* the sustain pedal holds every note it catches */
    /* the vibrato: after a moment, on the bowed, sung and blown ones */
    if (conf.vibrato && v->kind == K_SMP && !v->decays) {
        float depth = fm_clampf((v->t - 0.3f) * 2.0f, 0.0f, 1.0f) * 0.0075f;   /* ~13 cents */
        v->vib += 5.3f * (float)n * (1.0f / SR);
        if (v->vib >= 1.0f)
            v->vib -= 1.0f;
        v->step = v->base_step * (1.0f + depth * sin_t(v->vib));
    } else if (v->kind == K_SMP)
        v->step = v->base_step;
    if (v->kind == K_SMP) {
        const smp_zone_t *z = v->z;
        const uint8_t *d = (z->bank ? res_base : SMP_DATA) + z->off;
        float pos = v->pos, step = v->step, a = v->sa, b = v->sb;
        int32_t bi = v->bi, di = v->di, pred = v->pred, idx = v->idx;
        int32_t ls = (int32_t)z->ls, le = (int32_t)z->le, span = le + 1 - ls;
        for (i = 0; i < n; i++) {
            int32_t need = (int32_t)pos + 1;
            float fr;
            while (bi < need) {          /* the next sample from the flash */
                uint32_t byte = d[(uint32_t)di >> 1];
                uint32_t code = (di & 1) ? byte >> 4 : byte & 15u;
                a = b;
                b = (float)ima(code, &pred, &idx) * (1.0f / 32768.0f);
                bi++;
                if (++di > le) {         /* the loop: back to its start, the coder as it was there */
                    di = ls;
                    pred = z->pred;
                    idx = z->idx;
                }
            }
            fr = pos - (float)(need - 1);
            xb[i] = a + (b - a) * fr;
            pos += step;
            if (pos >= (float)(le + 1)) {
                pos -= (float)span;
                bi -= span;
            }
        }
        v->pos = pos;
        v->sa = a;
        v->sb = b;
        v->bi = bi;
        v->di = di;
        v->pred = pred;
        v->idx = idx;
    } else if (v->kind == K_ORGAN) {
        float ph = v->ph, inc = v->inc, ch = v->chiff;
        for (i = 0; i < n; i++) {
            float f = ph * (float)ORG_N;
            uint32_t k = (uint32_t)f;
            xb[i] = ORG_T[k] + (ORG_T[k + 1u] - ORG_T[k]) * (f - (float)k) + nrand() * ch;
            ch *= 0.9985f;               /* the pipe's chiff */
            ph += inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
        }
        v->ph = ph;
        v->chiff = ch;
    } else {
        float y1a = v->y1[0], y1b = v->y1[1], y1c = v->y1[2], y1d = v->y1[3];
        float y2a = v->y2[0], y2b = v->y2[1], y2c = v->y2[2], y2d = v->y2[3], ch = v->chiff;
        for (i = 0; i < n; i++) {
            float x = nrand() * ch, y, s;
            ch *= 0.985f;                /* the mallet */
            y = v->mc[0] * y1a - v->mr2[0] * y2a + x; y2a = y1a; y1a = y; s = y;
            y = v->mc[1] * y1b - v->mr2[1] * y2b + x * 0.5f; y2b = y1b; y1b = y; s += y;
            y = v->mc[2] * y1c - v->mr2[2] * y2c + x * 0.3f; y2c = y1c; y1c = y; s += y;
            y = v->mc[3] * y1d - v->mr2[3] * y2d + x * 0.2f; y2d = y1d; y1d = y;
            xb[i] = (s + y) * 0.5f;
        }
        v->y1[0] = y1a; v->y1[1] = y1b; v->y1[2] = y1c; v->y1[3] = y1d;
        v->y2[0] = y2a; v->y2[1] = y2b; v->y2[2] = y2c; v->y2[3] = y2d;
        v->chiff = ch;
    }
    /* the envelope and the brightness, then into the mix */
    g = v->gain;
    for (i = 0; i < n; i++) {
        if (gate) {
            if (env < 1.0f && v->att_inc > 0.0f) {
                env += v->att_inc;
                if (env > 1.0f)
                    env = 1.0f;
            } else
                env *= v->dec_k;
        } else
            env *= v->decays == 1 ? fm_minf(v->rel_k, v->dec_k) : v->rel_k;   /* the damper, or the ring dies away */
        lp += (xb[i] - lp) * lpk;
        {
            float x = lp * env * g;
            bl[i] += x * v->gl;
            br[i] += x * v->gr;
        }
    }
    v->env = env;
    v->lp = lp;
    v->t += (float)n * (1.0f / SR);
    if (v->kind == K_MODAL) {            /* the resonators ring: done once they're quiet */
        float e = fm_fabsf(v->y1[0]) + fm_fabsf(v->y1[1]) + fm_fabsf(v->y1[2]);
        return !(v->t > 0.1f && (e * env < 0.00005f));
    }
    return !(env < 0.00005f && (!gate || v->decays));
}

/* ---------------------------------------------------------------- doubling --- */
#define ADT_N 4096u                      /* 93 ms */
static int16_t adt_buf[ADT_N] PLAT_POOL;
static uint32_t adt_w;
typedef struct { float base_ms, pan, rate, ph, walk; } copy_t;
static copy_t cp[3] = {{25.0f, 0.6f, 0.45f, 0.0f, 0.0f}, {19.0f, -0.7f, 0.37f, 0.3f, 0.0f}, {33.0f, 0.75f, 0.53f, 0.6f, 0.0f}};

/* ------------------------------------------------------------------- rooms --- */
#define FDN_N 8u
static const uint16_t FDN_BASE[FDN_N] = {1427, 1637, 1871, 2063, 2287, 2531, 2803, 3109};
#define FDN_MAXSZ 1.8f
#define FDN_TOTAL 32200u
static int16_t fdn_buf[FDN_TOTAL] PLAT_POOL;
static uint32_t fdn_off[FDN_N], fdn_cap[FDN_N], fdn_len[FDN_N], fdn_w[FDN_N];
static float fdn_g[FDN_N], fdn_lp[FDN_N], fdn_damp;
#define PRE_N 2400u
static int16_t pre_buf[PRE_N] PLAT_POOL;
static uint32_t pre_w, pre_d;
typedef struct { float size, rt60, damp, pre_ms; } room_t;
static const room_t ROOM[NROOM] = {{0.5f, 0.3f, 8000.0f, 1.0f}, {0.45f, 0.7f, 7000.0f, 6.0f}, {0.7f, 1.3f, 6000.0f, 12.0f},
                                   {1.1f, 2.3f, 5000.0f, 24.0f}, {1.45f, 3.8f, 3800.0f, 32.0f}, {1.8f, 6.5f, 3000.0f, 48.0f},
                                   {1.8f, 32.0f, 4200.0f, 52.0f}};   /* TAJ MAHAL: the marble dome, a note hangs ~20 s (the damping takes a third) */

static PLAT_RAM_CODE void room_apply(void)
{
    const room_t *r = &ROOM[conf.room < NROOM ? conf.room : 0];
    uint32_t i;
    for (i = 0; i < FDN_N; i++) {
        uint32_t len = (uint32_t)((float)FDN_BASE[i] * r->size);
        if (len >= fdn_cap[i])
            len = fdn_cap[i] - 1u;
        fdn_len[i] = len;
        fdn_g[i] = fm_exp2f(-9.966f * (float)len / (r->rt60 * SR));
    }
    fdn_damp = 1.0f - fm_expf(-6.2831853f * r->damp * (1.0f / SR));
    pre_d = (uint32_t)(r->pre_ms * SR * 0.001f) + 1u;
}
static PLAT_RAM_CODE void tune_apply(void)
{
    uint32_t i;
    float a = (float)CONCERT_A[conf.pitch < NPITCH ? conf.pitch : 0] * (1.0f / 440.0f);
    for (i = 0; i < 12u; i++)
        tune_mul[i] = a * fm_exp2f(TEMP_CENTS[conf.temp < NTEMP ? conf.temp : 0][i] * (1.0f / 1200.0f));
}

/* ------------------------------------------------- the clock: pieces, arps --- */
static const eng_ev_t *pc_q;
static uint32_t pc_qn, pc_qmode;
static volatile uint32_t pc_seq, pc_seen;
static const eng_ev_t *pc;
static uint32_t pc_n, pc_i, pc_mode, pc_end;
static volatile int32_t pc_tick = -1;
#define PC_SRC 48u                       /* the piece's notes: sources 48 .. 63 */
static uint16_t pc_off[16];              /* each slot's note-off tick (0: free) */
static float clk_pos;                    /* samples into the current sixteenth */
static uint32_t clk_tick;                /* sixteenths since the clock started */
/* the arpeggio: the keys held (from the keys' sources 0 .. 39) */
static int16_t arp_note[40];
static uint8_t arp_vel[40];
static uint32_t arp_step;
#define ARP_SRC 44u
static float click_env, click_ph, click_inc;

void eng_play(const eng_ev_t *ev, uint32_t n, int part1_only)
{
    pc_q = ev;
    pc_qn = ev ? n : 0u;
    pc_qmode = (uint32_t)part1_only;
    __asm__ volatile("" ::: "memory");
    pc_seq++;
}
int32_t eng_play_pos(void) { return pc_tick; }

static PLAT_RAM_CODE void clock_tick(uint32_t d)
{
    uint32_t i;
    /* the piece */
    if (pc) {
        int32_t t = (int32_t)clk_tick;
        for (i = 0; i < 16u; i++)        /* its notes due off */
            if (pc_off[i] && (int32_t)pc_off[i] - 1 <= t) {
                note_off(PC_SRC + i);
                pc_off[i] = 0;
            }
        while (pc_i < pc_n && (int32_t)pc[pc_i].at <= t) {
            const eng_ev_t *e = &pc[pc_i++];
            if (pc_mode && e->part == 0u)
                continue;
            for (i = 0; i < 16u && pc_off[i]; i++)
                ;
            if (i == 16u)
                i = 0;
            note_off(PC_SRC + i);
            pc_off[i] = (uint16_t)(e->at + e->len + 1u);
            note_on(PC_SRC + i, e->note, e->vel ? e->vel : 90u, 0, d);
        }
        pc_tick = t;
        if (pc_i >= pc_n && t >= (int32_t)pc_end) {
            pc = 0;
            pc_tick = -1;
        }
    }
    /* the arpeggio: one note a sixteenth (HARP: two) from the keys held, low to high */
    if (conf.arp) {
        int16_t ns[16];
        uint8_t vs[16];
        uint32_t k, m = 0, j;
        for (k = 0; k < 40u && m < 16u; k++)
            if (arp_note[k] >= 0) {
                int16_t x = arp_note[k];
                uint8_t vv = arp_vel[k];
                for (j = m; j > 0 && ns[j - 1u] > x; j--) {
                    ns[j] = ns[j - 1u];
                    vs[j] = vs[j - 1u];
                }
                ns[j] = x;
                vs[j] = vv;
                m++;
            }
        note_off(ARP_SRC);
        note_off(ARP_SRC + 1u);
        if (m) {
            uint32_t s = arp_step++, idx;
            if (conf.arp == A_ALBERTI) {     /* low, high, middle, high */
                static const uint8_t AL[4] = {0, 2, 1, 2};
                uint32_t q = AL[s & 3u];
                idx = m == 1u ? 0u : m == 2u ? (q ? 1u : 0u) : (q == 0u ? 0u : q == 2u ? m - 1u : m / 2u);
                note_on(ARP_SRC, ns[idx], vs[idx], 1, d);
            } else if (conf.arp == A_UP) {   /* up, and up an octave */
                uint32_t r = s % (2u * m);
                note_on(ARP_SRC, ns[r % m] + (r >= m ? 12 : 0), vs[r % m], 1, d);
            } else {                         /* the harp: up and down in thirty-seconds, two octaves */
                uint32_t r = (s * 2u) % (4u * m), half = 2u * m, k2;
                for (k2 = 0; k2 < 2u; k2++, r = (r + 1u) % (4u * m)) {
                    uint32_t q = r < half ? r : 4u * m - 1u - r;
                    note_on(ARP_SRC + k2, ns[q % m] + (q >= m ? 12 : 0), vs[q % m], 1,
                            d + (k2 ? (uint32_t)(SR * 60.0f / (float)conf.tempo * 0.125f) : 0u));   /* a 32nd later */
                }
            }
        } else
            arp_step = 0;
    }
    /* the metronome: a wood block on each beat, higher on the first of four */
    if (conf.metro && !(clk_tick & 3u)) {
        click_env = (clk_tick & 15u) ? 0.35f : 0.55f;
        click_inc = ((clk_tick & 15u) ? 1200.0f : 1800.0f) * (1.0f / SR);
        click_ph = 0.0f;
    }
}

static PLAT_RAM_CODE void clock_run(uint32_t n)
{
    float step_len;
    if (pc_seq != pc_seen) {             /* a piece to play, or stop */
        uint32_t i;
        pc_seen = pc_seq;
        for (i = 0; i < 16u; i++)
            if (pc_off[i]) {
                note_off(PC_SRC + i);
                pc_off[i] = 0;
            }
        pc = pc_q;
        pc_n = pc_qn;
        pc_mode = pc_qmode;
        pc_i = 0;
        pc_end = 0;
        for (i = 0; i < pc_n; i++)
            if ((uint32_t)pc[i].at + pc[i].len > pc_end)
                pc_end = (uint32_t)pc[i].at + pc[i].len;
        pc_end += 4u;
        if (pc && pc_n) {
            clk_tick = 0;
            clk_pos = 0.0f;
            clock_tick(0);
        } else {
            pc = 0;
            pc_tick = -1;
        }
    }
    if (!pc && !conf.arp && !conf.metro)
        return;
    step_len = SR * 60.0f / (float)(conf.tempo < 30u ? 30u : conf.tempo) * 0.25f;
    if (clk_pos + (float)n >= step_len) {
        uint32_t d = (uint32_t)(step_len - clk_pos);
        clk_pos -= step_len;
        clk_tick++;
        clock_tick(d);
    }
    clk_pos += (float)n;
}

/* -------------------------------------------------------------- the render --- */
static float bus_l[256], bus_r[256];
static float gain_now, level_pk;
static uint32_t level_out, nvoices;
static volatile uint32_t snd_bits[4];

static PLAT_RAM_CODE void take(void)
{
    while (cq_r != cq_w) {
        cmd_t *c = &cq[cq_r & (NCMD - 1u)];
        if (c->type == C_ON) {
            if (conf.arp && c->src < 40u) {      /* the arpeggio takes the keys */
                arp_note[c->src] = c->note;
                arp_vel[c->src] = c->vel;
            } else {
                note_off(c->src);
                note_on(c->src, c->note, c->vel, c->split_ok, 0);
            }
        } else if (c->type == C_OFF) {
            if (c->src < 40u)
                arp_note[c->src] = -1;
            note_off(c->src);
        } else if (c->type == C_ALLOFF) {
            uint32_t i;
            out_all_off();
            for (i = 0; i < ENG_NV; i++)
                vo[i].held = 0;
            for (i = 0; i < 40u; i++)
                arp_note[i] = -1;
        }
        __asm__ volatile("" ::: "memory");
        cq_r++;
    }
}

static inline AI int16_t s16(float x)
{
    int32_t v = (int32_t)(x * 8192.0f);
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

PLAT_RAM_CODE void eng_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, k, c0, nc;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f * 0.9f;
    float send, dmix, dnorm;
    uint32_t bits[4] = {0, 0, 0, 0};
    if (conf_n != conf_seen) {
        uint8_t room = conf.room, temp = conf.temp, pitch = conf.pitch, out = conf.out, pedal = conf.pedal;
        const volatile uint8_t *f = (const volatile uint8_t *)&conf_q;
        uint8_t *t = (uint8_t *)&conf;
        uint32_t b;
        conf_seen = conf_n;
        for (b = 0; b < sizeof conf; b++)
            t[b] = f[b];
        if (conf.preset >= NPRESET)
            conf.preset = 0;
        if (conf.room != room)
            room_apply();
        if (conf.temp != temp || conf.pitch != pitch)
            tune_apply();
        if (!conf.arp)
            note_off(ARP_SRC), note_off(ARP_SRC + 1u);
        if (pedal && !conf.pedal && out_pedal) {   /* the pedal up: the notes it held go off */
            uint32_t s;
            for (s = 0; s < 64u; s++)
                if (out_pedal >> s & 1u)
                    out_off(s);
        }
        if (out != conf.out) {           /* the sound moved: nothing left hanging on either side */
            uint32_t i;
            out_all_off();
            for (i = 0; i < ENG_NV; i++)
                vo[i].held = 0;
        }
    }
    if (n > 256u)
        n = 256u;
    take();
    clock_run(n);
    for (i = 0; i < n; i++)
        bus_l[i] = bus_r[i] = 0.0f;
    nvoices = 0;
    for (k = 0; k < ENG_NV; k++) {
        voice_t *v = &vo[k];
        if (!v->on)
            continue;
        nvoices++;
        for (c0 = 0; c0 < n; c0 += CR) {
            uint32_t m = n - c0 < CR ? n - c0 : CR;
            if (v->delay) {
                v->delay = v->delay > m ? v->delay - m : 0u;
                continue;
            }
            if (!voice_run(v, bus_l + c0, bus_r + c0, m, conf.pedal)) {
                v->on = 0;
                break;
            }
        }
        if (v->on && (v->held || v->env > 0.02f) && v->note >= 0 && v->note < 128)
            bits[(uint32_t)v->note >> 5] |= 1u << ((uint32_t)v->note & 31u);
    }
    snd_bits[0] = bits[0]; snd_bits[1] = bits[1]; snd_bits[2] = bits[2]; snd_bits[3] = bits[3];
    send = (float)conf.verb * (0.9f / 20.0f) * (conf.room ? 1.0f : 0.0f);
    nc = conf.dbl < ND ? conf.dbl : 0u;
    dmix = 0.72f;
    dnorm = 1.0f / fm_sqrtf(1.0f + (float)nc * dmix * dmix);
    /* the doubling: the copies' delays for this block, each wandering (a slow sine and a slower random walk) */
    {
        float dl[3] = {0, 0, 0};
        uint32_t c;
        for (c = 0; c < nc; c++) {
            copy_t *q = &cp[c];
            q->ph += q->rate * (float)n * (1.0f / SR);
            if (q->ph >= 1.0f)
                q->ph -= 1.0f;
            q->walk = fm_clampf(q->walk + nrand() * 0.02f, -0.5f, 0.5f) * 0.9995f;
            dl[c] = (q->base_ms + 2.5f * (0.7f * sin_t(q->ph) + 0.6f * q->walk)) * SR * 0.001f;
        }
        for (i = 0; i < n; i++) {
            float l = bus_l[i], r = bus_r[i], m = (l + r) * 0.5f, wl, wr;
            adt_buf[adt_w] = s16(m);
            if (nc) {
                float ol = 0.0f, orr = 0.0f;
                for (c = 0; c < nc; c++) {
                    float pos = (float)adt_w + (float)ADT_N - dl[c];
                    uint32_t ip = (uint32_t)pos;
                    float fr = pos - (float)ip, y;
                    y = ((float)adt_buf[ip & (ADT_N - 1u)] + ((float)adt_buf[(ip + 1u) & (ADT_N - 1u)] - (float)adt_buf[ip & (ADT_N - 1u)]) * fr) * (1.0f / 8192.0f);
                    ol += y * (0.5f - 0.5f * cp[c].pan);
                    orr += y * (0.5f + 0.5f * cp[c].pan);
                }
                l = (l + ol * dmix * 1.4f) * dnorm;
                r = (r + orr * dmix * 1.4f) * dnorm;
            }
            adt_w = (adt_w + 1u) & (ADT_N - 1u);
            /* the room */
            wl = wr = 0.0f;
            if (send > 0.0f) {
                float in, y[FDN_N], a0, a1, a2, a3, b0, b1, b2, b3;
                pre_buf[pre_w] = s16((l + r) * 0.5f * send);
                in = (float)pre_buf[pre_w >= pre_d ? pre_w - pre_d : pre_w + PRE_N - pre_d] * (1.0f / 8192.0f);
                for (k = 0; k < FDN_N; k++) {
                    uint32_t rd = fdn_w[k] >= fdn_len[k] ? fdn_w[k] - fdn_len[k] : fdn_w[k] + fdn_cap[k] - fdn_len[k];
                    float x = (float)fdn_buf[fdn_off[k] + rd] * (1.0f / 8192.0f);
                    fdn_lp[k] += (x - fdn_lp[k]) * fdn_damp;
                    y[k] = fdn_lp[k];
                }
                wl = (y[0] + y[2] + y[4] + y[6]) * 0.5f;
                wr = (y[1] + y[3] + y[5] + y[7]) * 0.5f;
                a0 = y[0] + y[1]; a1 = y[0] - y[1]; a2 = y[2] + y[3]; a3 = y[2] - y[3];
                b0 = y[4] + y[5]; b1 = y[4] - y[5]; b2 = y[6] + y[7]; b3 = y[6] - y[7];
                y[0] = a0 + a2; y[2] = a0 - a2; y[1] = a1 + a3; y[3] = a1 - a3;
                y[4] = b0 + b2; y[6] = b0 - b2; y[5] = b1 + b3; y[7] = b1 - b3;
                for (k = 0; k < 4u; k++) {
                    float p = y[k], q = y[k + 4u];
                    y[k] = (p + q) * 0.35355339f;
                    y[k + 4u] = (p - q) * 0.35355339f;
                }
                for (k = 0; k < FDN_N; k++) {
                    fdn_buf[fdn_off[k] + fdn_w[k]] = s16(y[k] * fdn_g[k] + in * ((k & 1u) ? -0.5f : 0.5f));
                    if (++fdn_w[k] >= fdn_cap[k])
                        fdn_w[k] = 0;
                }
            } else
                pre_buf[pre_w] = 0;
            if (++pre_w >= PRE_N)
                pre_w = 0;
            l += wl;
            r += wr;
            /* the metronome's click */
            if (click_env > 0.0005f) {
                float c2 = sin_t(click_ph) * click_env;
                click_ph += click_inc;
                if (click_ph >= 1.0f)
                    click_ph -= 1.0f;
                click_env *= 0.9965f;
                l += c2;
                r += c2;
            }
            /* a gentle limiter: never harsh */
            l = fm_tanhf(l * 3.2f) * 0.9f;
            r = fm_tanhf(r * 3.2f) * 0.9f;
            m = fm_fabsf(l) > fm_fabsf(r) ? fm_fabsf(l) : fm_fabsf(r);
            if (m > level_pk)
                level_pk = m;
            gain_now += (gain - gain_now) * 0.004f;
            lr[2 * i] = (int32_t)(l * gain_now);
            lr[2 * i + 1] = (int32_t)(r * gain_now);
        }
    }
    level_out = (uint32_t)(fm_clampf(level_pk, 0.0f, 1.0f) * 255.0f);
    level_pk *= 0.85f;
}

/* ---------------------------------------------------------------- the rest --- */
void eng_init(void)
{
    uint32_t i, off = 0, rl = 0;
#if SMP_RES_LEN > 0
    res_base = plat_res(&rl);            /* the resource region's samples: this build's, or none */
#else
    rl = 0;                              /* BASIC: no resource region */
#endif
    if (res_base && rl < SMP_RES_LEN)
        res_base = 0;
    for (i = 0; i <= SIN_N; i++)
        SIN_T[i] = fm_sinf(6.2831853f * (float)i / (float)SIN_N);
    {                                    /* the organ: principal 8', octave 4', twelfth, fifteenth 2', a mixture */
        static const float H[8] = {1.0f, 0.55f, 0.20f, 0.32f, 0.06f, 0.13f, 0.0f, 0.12f};
        float pk = 0.0f;
        for (i = 0; i <= ORG_N; i++) {
            uint32_t h;
            float s = 0.0f;
            for (h = 0; h < 8u; h++)
                s += H[h] * fm_sinf(6.2831853f * (float)((h + 1u) * i) / (float)ORG_N);
            ORG_T[i] = s;
            if (fm_fabsf(s) > pk)
                pk = fm_fabsf(s);
        }
        for (i = 0; i <= ORG_N; i++)
            ORG_T[i] /= pk;
    }
    for (i = 0; i < FDN_N; i++) {
        fdn_off[i] = off;
        fdn_cap[i] = (uint32_t)((float)FDN_BASE[i] * FDN_MAXSZ) + 2u;
        off += fdn_cap[i];
    }
    for (i = 0; i < 40u; i++)
        arp_note[i] = -1;
    for (i = 0; i < 64u; i++)
        out_note[i] = -1;
    conf.tone = 10;
    conf.tempo = 96;
    conf.verb = 8;
    conf.room = R_HALL;
    conf_q = conf;
    PLAT_FAR(room_apply)();
    PLAT_FAR(tune_apply)();
}
void eng_panic(void)
{
    uint32_t i;
    for (i = 0; i < ENG_NV; i++)
        vo[i].on = 0;
}
void eng_sounding(uint32_t out[4])
{
    out[0] = snd_bits[0];
    out[1] = snd_bits[1];
    out[2] = snd_bits[2];
    out[3] = snd_bits[3];
}
uint32_t eng_level(void) { return level_out; }
uint32_t eng_voices(void) { return nvoices; }
int eng_have_res(void) { return res_base != 0; }
int eng_needs_res(void) { return SMP_RES_LEN > 0u; }           /* RICH: its other instruments are in the resource region */
int eng_basic(void) { return SMP_EDITION[0] == 'B'; }           /* BASIC: the small download, every sound in the firmware */
