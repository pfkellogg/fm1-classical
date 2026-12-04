/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com). Built on fm1-base by Charles Vestal (MPL-2.0), from its
 * template. Piano: the Salamander Grand Piano (Alexander Holm, CC-BY 3.0); the other recorded instruments rendered
 * from GeneralUser GS (S. Christian Collins). The pieces are all in the public domain. */
/* BIG SCREEN CLASSICAL: the best classical sounds on the M-VAVE FM-1.
 *
 *   keys      play (velocity: pianissimo to fortissimo)     OCT- / OCT+  the octave
 *   PRESETS   the instrument (21)       ALGORITHM  the tuning (equal, Werckmeister, Kirnberger, Vallotti, meantone,
 *                                                  Pythagorean, just)
 *   SELECT    the piece (8)             PLAY       the FM-1 plays it          REC  LEARN it: the keys light the
 *                                                                                  next notes, the left hand follows you
 *   KNOB 1    how much of the room      KNOB 2     the room (dry, studio, chamber, concert hall, church, cathedral)
 *   KNOB 3    tone (dark .. bright)     KNOB 4     tempo (largo .. presto)
 *   FX        SOLO / DOUBLE / TRIPLE / QUADRUPLE tracking: one player, or a section
 *   ENV       the sustain pedal         LFO        vibrato        EDIT  a layer under it   SEL  the split's bass
 *   ARP       Alberti bass, arpeggio, harp       SEQ  the metronome
 *   GLO       the SOUND: the FM-1's own, or BIG SCREEN (every note to FM-1 Big Screen on the computer, tablet or TV,
 *             played there with its full-size instruments: no flash or processor to fit in). Held a second: concert
 *             pitch (440 .. Baroque 415)
 *   HOME      the controls              SAVE       keeps all this
 *   MIDI in   notes play, CC 64 is the sustain pedal, a program change picks the instrument
 *
 * Screen (best practice for FM-1 Big Screen): a grand staff on paper; flat colours; bands drawn only when they
 * change. */
#include "fastmath.h"
#include "engine.h"
#include "pieces.h"

/* ---------------------------------------------------------------- settings --- */
#define SET_MAGIC 0x434C5332u            /* "CLS2" */
typedef struct {
    uint32_t magic;
    eng_conf_t c;
    int8_t oct;                          /* -3 .. +3 */
    uint8_t piece;
    uint8_t rsv[2];
} settings_t;
static settings_t set;
static uint8_t set_dirty;

static void settings_defaults(void)
{
    uint32_t i;
    for (i = 0; i < sizeof set; i++)
        ((uint8_t *)&set)[i] = 0;
    set.magic = SET_MAGIC;
    set.c.preset = P_PIANO;
    set.c.room = R_HALL;
    set.c.verb = 9;
    set.c.tone = 10;
    set.c.tempo = 96;
}
/* ---------------------------------------------------- TAJ MAHAL IMPROVISATION --- */
/* The last piece is written by the FM-1 itself, new at every PLAY: a slow flute line in D dorian, after Paul Horn's
 * "Inside" (1968, played alone in the Taj Mahal). Phrases of 3 to 8 notes, mostly steps, a few quick turns, a leap now
 * and then; each phrase ends long on D, A or F and then rests 2 to 8 s so the dome answers. About a third of the
 * phrases echo the one before a fourth or a fifth away. The line climbs to its highest two thirds of the way in, then
 * settles on a long D. At 60 a sixteenth is a quarter of a second. */
static uint32_t im_rs;
static uint32_t im_rnd(uint32_t n)
{
    im_rs ^= im_rs << 13;
    im_rs ^= im_rs >> 17;
    im_rs ^= im_rs << 5;
    return im_rs % n;
}
static void improv_make(uint32_t seed)
{
    static const uint8_t SC[15] = {62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79, 81, 83, 84, 86};   /* D dorian, D4..D6 */
    static const int8_t HOME[7] = {0, 2, 4, 7, 9, 11, 14};       /* D F A D F A D: where a phrase comes to rest */
    int8_t prev[8];
    uint32_t n = 0, at = 4, pn = 0;
    int32_t d = 7;                       /* D5 */
    im_rs = seed * 2654435761u | 1u;
    while (n < IMPROV_N - 1u) {
        uint32_t prog = n * 100u / IMPROV_N, len = 3u + im_rnd(6), k;
        int32_t centre = prog < 65u ? 6 + (int32_t)(prog * 5u / 65u) : 11 - (int32_t)((prog - 65u) * 4u / 35u), shift = 0;
        int echo = pn >= 3u && im_rnd(100) < 32u;
        if (echo) {
            len = pn;
            shift = (im_rnd(2) ? 3 : 4) * (d < centre ? 1 : -1);
        }
        for (k = 0; k < len && n < IMPROV_N - 1u; k++) {
            int32_t g, h;
            uint32_t dur, vel = 70u + im_rnd(20);
            if (echo)
                g = prev[k] + shift;
            else if (k == 0u)
                g = d;
            else {
                uint32_t r = im_rnd(100);
                int32_t dir = d < centre ? 1 : d > centre ? -1 : (im_rnd(2) ? 1 : -1);
                if (im_rnd(100) < 30u)
                    dir = -dir;
                g = d + (r < 65u ? dir : r < 85u ? 2 * dir : (dir > 0 ? 4 : -3));
            }
            if (g < 0)
                g = -g;
            if (g > 14)
                g = 28 - g;
            if (k + 1u == len) {         /* the phrase comes to rest on the nearest D, F or A */
                int32_t best = HOME[0];
                for (h = 1; h < 7; h++)
                    if ((HOME[h] > g ? HOME[h] - g : g - HOME[h]) < (best > g ? best - g : g - best))
                        best = HOME[h];
                g = best;
                dur = 10u + im_rnd(11);
                vel = 62u + im_rnd(12);
            } else if (k == 0u)
                dur = 4u + im_rnd(5);
            else if (im_rnd(100) < 30u) {
                dur = 1u + im_rnd(2);    /* a quick turn */
                vel -= 8u;
            } else
                dur = 3u + im_rnd(4);
            IMPROV[n].at = (uint16_t)at;
            IMPROV[n].note = SC[g];
            IMPROV[n].len = (uint8_t)dur;
            IMPROV[n].part = 0;
            IMPROV[n].vel = (uint8_t)vel;
            n++;
            if (!echo && k < 8u)
                prev[k] = (int8_t)g;
            at += dur;
            d = g;
        }
        if (!echo)
            pn = len < 8u ? len : 8u;
        at += 8u + im_rnd(13) + (im_rnd(100) < 20u ? 12u : 0u);   /* the rest: the dome answers */
        d += (int32_t)im_rnd(3) - 1;
        if (d < 0)
            d = 0;
        if (d > 14)
            d = 14;
    }
    IMPROV[n].at = (uint16_t)at;         /* the end: a long D */
    IMPROV[n].note = 74;
    IMPROV[n].len = 32;
    IMPROV[n].part = 0;
    IMPROV[n].vel = 66;
}
/* the flute's dome: TAJ MAHAL FLUTE (and its improvisation) take the room with them */
static void taj_room(void)
{
    if (set.c.preset == P_TAJ && set.c.room != R_TAJ) {
        set.c.room = R_TAJ;
        if (set.c.verb < 14u)
            set.c.verb = 14;
    }
}

static void settings_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.c.preset >= NPRESET || set.c.layer >= NLAY || set.c.split >= NSPL || set.c.temp >= NTEMP
        || set.c.room >= NROOM || set.c.dbl >= ND || set.c.arp >= NARP || set.c.pitch >= NPITCH || set.c.verb > 20u
        || set.c.tone > 20u || set.c.tempo < 40u || set.c.tempo > 208u || set.oct < -3 || set.oct > 3
        || set.piece >= NPIECE || set.c.out > 1u)
        settings_defaults();
    set.c.pedal = 0;
    set.c.metro = 0;
    if (eng_basic())
        set.c.out = 0;                   /* BASIC plays its own sound (a Rich's saved BIG SCREEN does not carry over) */
    improv_make(plat_ms() + 1u);
}

/* ------------------------------------------------------------------- play --- */
enum { M_FREE, M_PLAY, M_LEARN };
static uint8_t mode;
/* free play: the notes as you play them, written on the staff (the newest on the right) */
#define HIST 12u
static struct { uint8_t notes[6], n; uint32_t t; } hist[HIST];
static uint32_t hist_n;                  /* events so far */
static volatile uint32_t hist_seq;
static void hist_add(int32_t note)
{
    uint32_t now = plat_ms();
    if (note < 21 || note > 108)
        return;
    if (hist_n && now - hist[(hist_n - 1u) % HIST].t < 60u && hist[(hist_n - 1u) % HIST].n < 6u) {   /* a chord */
        hist[(hist_n - 1u) % HIST].notes[hist[(hist_n - 1u) % HIST].n++] = (uint8_t)note;
    } else {
        hist[hist_n % HIST].notes[0] = (uint8_t)note;
        hist[hist_n % HIST].n = 1;
        hist[hist_n % HIST].t = now;
        hist_n++;
    }
    hist_seq++;
}

/* LEARN: the melody's next notes wait for you; then the left hand plays what lies between */
static struct {
    uint32_t i;                          /* the next melody event */
    uint32_t tick;                       /* its time */
    uint8_t want[6], nwant, got;         /* its notes, how many you've played */
    uint32_t right, wrong;
} lrn;
#define LRN_SRC 40u                      /* the accompaniment's notes: sources 40 .. 43 */
static const piece_t *PC(void) { return &PIECES[set.piece]; }

static void learn_next(void)
{
    const piece_t *p = PC();
    uint32_t i = lrn.i, t;
    while (i < p->n && p->ev[i].part != 0u)
        i++;
    lrn.nwant = 0;
    lrn.got = 0;
    if (i >= p->n) {
        lrn.i = i;
        return;
    }
    t = p->ev[i].at;
    lrn.tick = t;
    for (; i < p->n && p->ev[i].at == t; i++)
        if (p->ev[i].part == 0u && lrn.nwant < 6u)
            lrn.want[lrn.nwant++] = p->ev[i].note;
    lrn.i = i;
}
static void learn_start(void)
{
    lrn.i = 0;
    lrn.right = lrn.wrong = 0;
    learn_next();
}
/* the melody's notes at this time all played: the left hand from here to the next melody note, then wait */
static void learn_advance(void)
{
    const piece_t *p = PC();
    uint32_t k, s = 0, from = lrn.tick, to;
    uint32_t i = lrn.i;
    while (i < p->n && p->ev[i].part != 0u)
        i++;
    to = i < p->n ? p->ev[i].at : 0xFFFFu;
    for (k = 0; k < 4u; k++)
        eng_note(LRN_SRC + k, 0, 0, 0);
    for (k = 0; k < p->n && s < 4u; k++)
        if (p->ev[k].part == 1u && p->ev[k].at >= from && p->ev[k].at < to)
            eng_note(LRN_SRC + s++, p->ev[k].note, p->ev[k].vel, 0);
    learn_next();
}
static uint32_t learn_lit(void)          /* the keys to light: the notes waiting, where the keys reach them */
{
    uint32_t k, lit = 0;
    for (k = 0; k < lrn.nwant; k++) {
        int32_t key = (int32_t)lrn.want[k] - 53 - 12 * set.oct;
        while (key < 0)
            key += 12;
        while (key >= (int32_t)NKEYS)
            key -= 12;
        if (!(lrn.got >> k & 1u))
            lit |= 1u << key;
    }
    return lit;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12) { PLAT_FAR(eng_render)(lr, n, master_q12); }
void app_panic(void) { eng_panic(); }

void app_init(void)
{
    eng_init();
    touch_on(1);
    settings_load();
    eng_set(&set.c);
}

/* ---------------------------------------------------------------------- UI --- */
enum { R_HEAD = 1, R_INFO = 2, R_STAFF = 4, R_KEYS = 8, R_FOOT = 16, R_ALL = 31 };
static struct {
    char msg[2][30];
    uint32_t msg_until;
    uint32_t keys, btn;
    uint8_t redraw, help, msg_shown;
    uint32_t seen_hist, seen_snd[4], staff_t, seen_lit;
    uint32_t glo_t;                      /* GLO went down (0: not held) */
    uint8_t glo_held;                    /* its hold already changed concert pitch */
    uint32_t need_until;                 /* BASIC: the "needs the Rich samples" panel, flashing until then */
    int32_t seen_pos;
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}
static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[64];
    for (i = 0; i < 29u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 29u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1600u;
    ui.redraw |= R_HEAD;
    if (ann_on()) {
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        for (i = 0; ui.msg[0][i] && ui.msg[0][i] == ui.msg[1][i]; i++)
            ;
        if (ui.msg[1][0] && (ui.msg[0][i] || ui.msg[1][i])) {   /* "STRINGS / STRINGS": say it once */
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}
void app_redraw(void) { ui.redraw = R_ALL; }

static void changed(uint8_t bands)
{
    set_dirty = 1;
    eng_set(&set.c);
    ui.redraw |= bands;
}
static const char *tempo_name(uint32_t bpm)
{
    return bpm < 60u ? "LARGO" : bpm < 66u ? "LARGHETTO" : bpm < 76u ? "ADAGIO" : bpm < 108u ? "ANDANTE"
         : bpm < 120u ? "MODERATO" : bpm < 168u ? "ALLEGRO" : "PRESTO";
}
static const char *dyn_name(uint32_t v)
{
    return v < 24u ? "PP" : v < 44u ? "P" : v < 64u ? "MP" : v < 84u ? "MF" : v < 104u ? "F" : "FF";
}
static void cycle(uint8_t *v, uint32_t n, const char *what, const char *const *names)
{
    *v = (uint8_t)((*v + 1u) % n);
    changed(R_INFO | R_FOOT);
    app_say(what, names[*v]);
}
static void stop_piece(void)
{
    uint32_t k;
    eng_play(0, 0, 0);
    for (k = 0; k < 4u; k++)
        eng_note(LRN_SRC + k, 0, 0, 0);
    mode = M_FREE;
    ui.redraw |= R_STAFF | R_FOOT | R_KEYS | R_HEAD;
}

/* BIG SCREEN: tell FM-1 Big Screen the instrument (its "Rich" sound picks one by this name) */
static void say_sound(void)
{
    uint8_t f[48];
    uint32_t n = 0, i;
    const char *s = PRESET_NAME[set.c.preset];   /* in both sounds: the spyglass shows it */
    f[n++] = 0xF0; f[n++] = 0x7D; f[n++] = 'F'; f[n++] = 'S'; f[n++] = 2;
    for (i = 0; s[i] && n < 46u; i++)
        f[n++] = (uint8_t)(s[i] & 0x7F);
    f[n++] = 0xF7;
    plat_sysex_send(f, n);
}

static uint32_t dyn_last;
static void key_note(uint32_t src, int32_t note, uint32_t vel)
{
    eng_note(src, note, vel, 1);
    hist_add(note);
    dyn_last = vel;
    if (mode == M_LEARN && lrn.nwant) {  /* LEARN: is it one of the notes waiting? (any octave the keys can't reach) */
        uint32_t k, hit = 0;
        for (k = 0; k < lrn.nwant; k++)
            if (lrn.want[k] == note || (lrn.want[k] % 12u == (uint32_t)note % 12u
                                        && ((int32_t)lrn.want[k] - 53 - 12 * set.oct < 0
                                            || (int32_t)lrn.want[k] - 53 - 12 * set.oct >= (int32_t)NKEYS))) {
                lrn.got |= (uint8_t)(1u << k);
                hit = 1;
            }
        if (hit)
            lrn.right++;
        else
            lrn.wrong++;
        if (lrn.got == (1u << lrn.nwant) - 1u) {
            learn_advance();
            if (!lrn.nwant) {            /* the end */
                char t[20];
                int_text((int32_t)(100u * lrn.right / (lrn.right + lrn.wrong ? lrn.right + lrn.wrong : 1u)), t);
                text_cat(t, "% RIGHT");
                app_say("BRAVO!", t);
                mode = M_FREE;
            }
        }
        ui.redraw |= R_STAFF | R_KEYS;
    }
}

static uint32_t vel_avg = 90u;           /* the analog keys' recent touch */
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        int32_t note = 53 + (int32_t)k + 12 * set.oct;
        if ((keys & bit) && !(ui.keys & bit)) {
            uint32_t v;
            if ((plat_analog_mask() >> k) & 1u) {   /* keys F3..C5 (the two analog rows): their own velocity */
                v = touch_vel(k);
                if (v)
                    vel_avg = (vel_avg * 3u + v + 2u) / 4u;
            } else                         /* the top row (C#5..G5) has no converter: its probe reads the key before
                                            * it has landed, so soft and dark (a muffled attack); it plays at the
                                            * touch the analog keys have had lately */
                v = vel_avg;
            key_note(k, note, v ? v : 90u);
            ui.redraw |= R_KEYS | R_FOOT;
        } else if (!(keys & bit) && (ui.keys & bit)) {
            eng_note(k, note, 0, 1);
            ui.redraw |= R_KEYS;
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        switch (k) {
        case B_OCTDN:
        case B_OCTUP: {
            char t[8];
            int32_t o = clamp(set.oct + (k == B_OCTUP ? 1 : -1), -3, 3);
            if (o != set.oct) {
                eng_all_off();
                set.oct = (int8_t)o;
                changed(R_FOOT | R_KEYS);
            }
            t[0] = set.oct < 0 ? '-' : '+';
            int_text(set.oct < 0 ? -set.oct : set.oct, t + 1);
            app_say("OCTAVE", t);
            break;
        }
        case B_FX: cycle(&set.c.dbl, ND, "TRACKING", D_NAME); break;
        case B_ENV:
            set.c.pedal = (uint8_t)!set.c.pedal;
            changed(R_FOOT);
            app_say("SUSTAIN PEDAL", set.c.pedal ? "DOWN" : "UP");
            break;
        case B_LFO:
            set.c.vibrato = (uint8_t)!set.c.vibrato;
            changed(R_FOOT);
            app_say("VIBRATO", set.c.vibrato ? "ON" : "OFF");
            break;
        case B_EDIT: cycle(&set.c.layer, NLAY, "LAYER", LAY_NAME); break;
        case B_SEL: cycle(&set.c.split, NSPL, "SPLIT BELOW C4", SPL_NAME); break;
        case B_ARP: cycle(&set.c.arp, NARP, "ARPEGGIO", ARP_NAME); break;
        case B_GLO:                      /* a tap: the sound (on release); held a second: concert pitch */
            ui.glo_t = plat_ms();
            ui.glo_held = 0;
            break;
        case B_SEQ:
            set.c.metro = (uint8_t)!set.c.metro;
            changed(R_FOOT);
            app_say("METRONOME", set.c.metro ? tempo_name(set.c.tempo) : "OFF");
            break;
        case B_PLAY:
            if (mode == M_PLAY) {
                stop_piece();
                app_say("STOPPED", PC()->name);
            } else {
                stop_piece();
                if (set.piece == PIECE_IMPROV)
                    improv_make(plat_ms());  /* a new one every time */
                eng_play(PC()->ev, PC()->n, 0);
                mode = M_PLAY;
                ui.staff_t = plat_ms();      /* (the engine starts it at its next block) */
                app_say(PC()->who, PC()->name);
            }
            break;
        case B_REC:
            if (mode == M_LEARN) {
                stop_piece();
                app_say("LEARN", "OFF");
            } else {
                stop_piece();
                if (set.piece == PIECE_IMPROV)
                    improv_make(plat_ms());
                mode = M_LEARN;
                learn_start();
                app_say("LEARN", "PLAY THE LIT KEYS");
            }
            ui.redraw |= R_STAFF | R_KEYS | R_FOOT;
            break;
        case B_HOME:
            ui.help = (uint8_t)((ui.help + 1u) % 3u);
            ui.redraw = R_ALL;
            break;
        case B_SAVE:
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "");
            } else
                app_say("SAVE", "FAILED");
            break;
        default:
            break;
        }
    }
    if (ui.glo_t) {
        if (btn >> B_GLO & 1u) {
            if (!ui.glo_held && plat_ms() - ui.glo_t >= 800u) {
                char t[12];
                ui.glo_held = 1;
                set.c.pitch = (uint8_t)((set.c.pitch + 1u) % NPITCH);
                changed(R_INFO);
                t[0] = 'A';
                t[1] = ' ';
                t[2] = '=';
                t[3] = ' ';
                int_text(CONCERT_A[set.c.pitch], t + 4);
                app_say("CONCERT PITCH", t);
            }
        } else {
            if (!ui.glo_held && eng_basic() && !set.c.out) {   /* BASIC: BIG SCREEN sound is Rich's */
                ui.need_until = plat_ms() + 6000u;
                ui.redraw |= R_STAFF;
                app_say("NEEDS RICH", "AIKELLOGG.COM/CLASSICAL");
            } else if (!ui.glo_held) {
                set.c.out = (uint8_t)!set.c.out;
                changed(R_INFO | R_FOOT);
                say_sound();
                app_say("SOUND", set.c.out ? "BIG SCREEN" : "FM-1");
            }
            ui.glo_t = 0;
        }
    }
    {                                    /* BIG SCREEN: the notes out */
        uint32_t pkt, k2 = 0;
        while (k2++ < 32u && plat_midi_out_room(TO_USB) && eng_out(&pkt))
            plat_midi_send(pkt, TO_USB);
    }
    for (k = 0; k < NE; k++) {
        char t[24];
        if ((e = plat_enc((int)k)) == 0)
            continue;
        switch (k) {
        case EN_PRESET:
            set.c.preset = (uint8_t)((set.c.preset + NPRESET + (e > 0 ? 1u : NPRESET - 1u)) % NPRESET);
            changed(R_INFO);
            taj_room();
            say_sound();
            app_say(PRESET_FAMILY[set.c.preset], PRESET_NAME[set.c.preset]);
            break;
        case EN_ALGO:
            set.c.temp = (uint8_t)((set.c.temp + NTEMP + (e > 0 ? 1u : NTEMP - 1u)) % NTEMP);
            changed(R_INFO);
            app_say(TEMP_NAME[set.c.temp], TEMP_ABOUT[set.c.temp]);
            break;
        case EN_SELECT:
            if (mode != M_FREE)
                stop_piece();
            set.piece = (uint8_t)((set.piece + NPIECE + (e > 0 ? 1u : NPIECE - 1u)) % NPIECE);
            set.c.preset = PC()->preset;     /* the piece's own instrument and tempo (change them after) */
            taj_room();
            if (set.piece == PIECE_IMPROV)
                improv_make(plat_ms());
            set.c.tempo = PC()->tempo;
            changed(R_INFO | R_FOOT | R_STAFF);
            say_sound();
            app_say(PC()->who, PC()->name);
            break;
        case EN_K1:
            set.c.verb = (uint8_t)clamp((int32_t)set.c.verb + e, 0, 20);
            changed(R_INFO);
            int_text((int32_t)set.c.verb * 5, t);
            text_cat(t, "%");
            app_say(ROOM_NAME[set.c.room], t);
            break;
        case EN_K2:
            set.c.room = (uint8_t)clamp((int32_t)set.c.room + (e > 0 ? 1 : -1), 0, (int32_t)NROOM - 1);
            changed(R_INFO);
            app_say("ROOM", ROOM_NAME[set.c.room]);
            break;
        case EN_K3:
            set.c.tone = (uint8_t)clamp((int32_t)set.c.tone + e, 0, 20);
            changed(R_INFO);
            app_say("TONE", set.c.tone < 7u ? "DARK" : set.c.tone > 13u ? "BRIGHT" : "AS RECORDED");
            break;
        case EN_K4:
            set.c.tempo = (uint8_t)clamp((int32_t)set.c.tempo + 2 * e, 40, 208);
            changed(R_FOOT);
            int_text((int32_t)set.c.tempo, t);
            app_say(tempo_name(set.c.tempo), t);
            break;
        default:
            break;
        }
    }
    {
        uint32_t pkt;
        int port;
        while (plat_midi_in(&pkt, &port)) {   /* MIDI in: notes play, CC 64 is the sustain pedal */
            uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24, src = 27u + d1 % 13u;
            if ((st & 0xF0u) == 0x90u && d2)
                key_note(src, (int32_t)d1, d2);
            else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u)
                eng_note(src, (int32_t)d1, 0, 1);
            else if ((st & 0xF0u) == 0xC0u) {   /* a program change: the instrument */
                set.c.preset = (uint8_t)(d1 % NPRESET);
                changed(R_INFO);
                say_sound();
            } else if ((st & 0xF0u) == 0xB0u && d1 == 64u) {
                set.c.pedal = d2 >= 64u;
                eng_set(&set.c);
                ui.redraw |= R_FOOT;
            }
        }
    }
    if (mode == M_PLAY && eng_play_pos() < 0 && plat_ms() - ui.staff_t > 300u) {   /* the piece ended */
        mode = M_FREE;
        ui.redraw |= R_STAFF | R_FOOT;
    }
    ui.keys = keys;
    ui.btn = btn;
    {
        uint32_t lit = (mode == M_PLAY ? 1u << B_PLAY : 0u) | (mode == M_LEARN ? 1u << B_REC : 0u)
            | (set_dirty ? 1u << B_SAVE : 0u) | (set.c.dbl ? 1u << B_FX : 0u) | (set.c.pedal ? 1u << B_ENV : 0u)
            | (set.c.vibrato ? 1u << B_LFO : 0u) | (set.c.layer ? 1u << B_EDIT : 0u) | (set.c.split ? 1u << B_SEL : 0u)
            | (set.c.arp ? 1u << B_ARP : 0u) | (set.c.out ? 1u << B_GLO : 0u) | (set.c.metro ? 1u << B_SEQ : 0u)
            | (ui.help ? 1u << B_HOME : 0u) | btn;
        plat_glow(1);
        plat_leds(lit, keys | (mode == M_LEARN ? learn_lit() : 0u));
    }
}
void app_input_only(void) { input(); }

/* ------------------------------------------------------------------ drawing --- */
#define C_NIGHT RGB(26, 20, 24)
#define C_WINE RGB(92, 22, 40)
#define C_GOLD RGB(232, 196, 120)
#define C_PAPER RGB(246, 239, 222)
#define C_INK RGB(40, 34, 30)
#define C_LINE RGB(120, 108, 96)
#define C_NOW RGB(170, 30, 50)
#define C_PAST RGB(110, 100, 92)
#define C_WANT RGB(30, 150, 70)
#define C_MUTE RGB(150, 140, 130)
#define C_CREAM RGB(240, 230, 210)

static void draw_head(void)
{
    uint32_t now = plat_ms();
    cv_begin(240, 24, C_WINE);
    if (now < ui.msg_until) {
        int32_t w = text_w(&FONT_XS, ui.msg[0]) + 6 + text_w(&FONT_XS, ui.msg[1]);
        int32_t x = (240 - w) / 2 > 2 ? (240 - w) / 2 : 2;
        x = cv_text(x, 4, &FONT_XS, ui.msg[0], C_GOLD);
        cv_text(x + 6, 4, &FONT_XS, ui.msg[1], C_CREAM);
    } else {
        const char *t = eng_basic() ? "BIG SCREEN CLASSICAL BASIC" : "BIG SCREEN CLASSICAL";
        cv_text((240 - text_w(&FONT_XS, t)) / 2, 4, &FONT_XS, t, C_GOLD);
    }
    cv_rect(0, 22, 240, 2, C_GOLD);
    cv_blit(0, 0);
}

static void draw_info(void)
{
    char t[40], n[8];
    cv_begin(240, 40, C_NIGHT);
    cv_rect(0, 0, 5, 40, PRESET_INK[set.c.preset]);
    cv_text(10, 2, text_w(&FONT_B, PRESET_NAME[set.c.preset]) > 150 ? &FONT_XS : &FONT_B, PRESET_NAME[set.c.preset],
            PRESET_INK[set.c.preset]);
    t[0] = 0;
    text_cat(t, PRESET_FAMILY[set.c.preset]);
    if (set.c.layer) {
        text_cat(t, " ");
        text_cat(t, LAY_NAME[set.c.layer]);
    }
    cv_text(10, 22, &FONT_T, t, C_MUTE);
    if (set.c.out) {                     /* BIG SCREEN: played by the computer */
        cv_rect(10 + text_w(&FONT_T, t) + 6, 22, text_w(&FONT_T, "BIG SCREEN SOUND") + 6, 13, C_GOLD);
        cv_text(10 + text_w(&FONT_T, t) + 9, 22, &FONT_T, "BIG SCREEN SOUND", C_NIGHT);
    }
    /* the right: the tuning, concert pitch, the room */
    t[0] = 'A';
    t[1] = '=';
    int_text(CONCERT_A[set.c.pitch], t + 2);
    text_cat(t, " ");
    text_cat(t, TEMP_NAME[set.c.temp]);
    cv_text(236 - text_w(&FONT_T, t), 4, &FONT_T, t, C_CREAM);
    t[0] = 0;
    text_cat(t, ROOM_NAME[set.c.room]);
    if (set.c.room) {
        text_cat(t, " ");
        int_text((int32_t)set.c.verb * 5, n);
        text_cat(t, n);
        text_cat(t, "%");
    }
    cv_text(236 - text_w(&FONT_T, t), 18, &FONT_T, t, C_GOLD);
    cv_blit(0, 24);
}

/* ---------------------------------------------------------- the grand staff --- */
#define ST_Y 64                          /* the staff band: rows 64 .. 183 */
#define ST_H 120
#define T_E4 46                          /* the treble staff's bottom line (E4), its top F5 = T_E4 - 28 */
#define B_G2 94                          /* the bass staff's bottom line (G2), its top A3 = B_G2 - 28 */
static const uint8_t DIA[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
static const uint8_t SHARP[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
static int32_t dia_of(int32_t n) { return (n / 12 - 1) * 7 + DIA[n % 12]; }
static int32_t note_y2(int32_t n)        /* twice the y, to keep the half steps (3.5 px) exact */
{
    int32_t d = dia_of(n);
    return n >= 60 ? 2 * T_E4 - (d - 30) * 7 : 2 * B_G2 - (d - 18) * 7;
}
/* a treble clef and a bass clef, drawn in the band's ink (1 = ink) */
static const char *const TREBLE[] = {
    "....##....", "...#..#...", "...#..#...", "...#.#....", "...##.....", "..##......", ".#.#......", "#..####...",
    "#.#.#..#..", "#.#.#...#.", ".#..#...#.", "..####.#..", "....#.#...", "....#.....", "..#.#.....", ".#.##.....",
    "..##......"};
static const char *const BASS[] = {".####...", "#....#.#", "##...#..", "##...#.#", ".....#..", "....#...", "...#....",
                                   ".##....."};
static void clef(const char *const *g, uint32_t rows, int32_t x, int32_t y, int32_t sc, uint16_t c)
{
    uint32_t r, k;
    for (r = 0; r < rows; r++)
        for (k = 0; g[r][k]; k++)
            if (g[r][k] == '#')
                cv_rect(x + (int32_t)k * sc, y + (int32_t)r * sc, sc, sc, c);
}
static void note_head(int32_t x, int32_t n, uint16_t c, int filled)
{
    int32_t y2 = note_y2(n), y = (y2 - 7) / 2, d = dia_of(n), k;
    /* ledger lines */
    if (n >= 60) {
        for (k = 28; k >= d && k >= 0; k -= 2)       /* below the treble staff: C4, A3 ... */
            if (k <= 28)
                cv_rect(x - 3, T_E4 + (30 - k) * 7 / 2, 15, 1, C_INK);
        for (k = 40; k <= d; k += 2)                 /* above: A5, C6 ... */
            cv_rect(x - 3, T_E4 - (k - 30) * 7 / 2, 15, 1, C_INK);
    } else {
        for (k = 28; k <= d; k += 2)                 /* above the bass staff: C4 */
            cv_rect(x - 3, B_G2 - (k - 18) * 7 / 2, 15, 1, C_INK);
        for (k = 16; k >= d; k -= 2)                 /* below: E2, C2 ... */
            cv_rect(x - 3, B_G2 + (18 - k) * 7 / 2, 15, 1, C_INK);
    }
    /* the head: an oval, open or filled */
    cv_rect(x + 2, y, 5, 1, c);
    cv_rect(x, y + 1, 9, 5, c);
    cv_rect(x + 2, y + 6, 5, 1, c);
    if (!filled)
        cv_rect(x + 2, y + 2, 5, 3, C_PAPER);
    if (SHARP[n % 12])
        cv_text(x - 9, y - 5, &FONT_T, "#", c);
}
static void staff_lines(void)
{
    int32_t i;
    for (i = 0; i < 5; i++) {
        cv_rect(4, T_E4 - 7 * i, 232, 1, C_LINE);
        cv_rect(4, B_G2 - 7 * i, 232, 1, C_LINE);
    }
    cv_rect(4, T_E4 - 28, 1, B_G2 - T_E4 + 29, C_INK);     /* the brace's line */
    clef(TREBLE, 17, 8, T_E4 - 34, 2, C_INK);
    clef(BASS, 8, 8, B_G2 - 28, 2, C_INK);
}
/* BASIC, GLO pressed: BIG SCREEN sound needs the Rich samples, and where to get them (flashing) */
static void draw_need_rich(void)
{
    static const char *const L[4] = {"BIG SCREEN SOUND", "NEEDS THE RICH SAMPLES", "DOWNLOAD RICH:", "AIKELLOGG.COM/CLASSICAL"};
    int on = (plat_ms() / 400u) & 1u;
    uint32_t i;
    cv_begin(240, ST_H, on ? C_GOLD : C_WINE);
    cv_rect(3, 3, 234, ST_H - 6, on ? C_WINE : C_GOLD);
    cv_rect(7, 7, 226, ST_H - 14, on ? C_GOLD : C_WINE);
    for (i = 0; i < 4u; i++) {
        const felucca_font_t *f = text_w(&FONT_B, L[i]) <= 216 ? &FONT_B : &FONT_S;
        cv_text((240 - text_w(f, L[i])) / 2, (int32_t)(ST_H / 2 - 52 + i * 26), f, L[i], on ? C_WINE : C_CREAM);
    }
    cv_blit(0, ST_Y);
}

static void draw_staff(void)
{
    uint32_t snd[4], k;
    if (plat_ms() < ui.need_until) {
        draw_need_rich();
        return;
    }
    cv_begin(240, ST_H, C_PAPER);
    staff_lines();
    if (mode != M_FREE) {                /* a piece: its notes ahead, the playhead (or LEARN's waiting notes) */
        const piece_t *p = PC();
        int32_t now = mode == M_PLAY ? eng_play_pos() : (int32_t)lrn.tick, x0 = 50;
        cv_rect(x0 - 3, 4, 2, ST_H - 8, mode == M_LEARN ? C_WANT : C_NOW);
        for (k = 0; k < p->n; k++) {
            int32_t dt = (int32_t)p->ev[k].at - now, x = x0 + dt * 8;
            if (dt < -2 || x > 228)
                continue;
            note_head(x, p->ev[k].note, dt <= 0 ? (mode == M_LEARN && p->ev[k].part == 0u ? C_WANT : C_NOW)
                                                : (p->ev[k].part ? C_PAST : C_INK), p->ev[k].len < 8u);
        }
        cv_text(160, ST_H - 14, &FONT_T, p->name, C_PAST);
    } else {                             /* free play: what you played, the newest on the right */
        uint32_t i, n = hist_n < HIST ? hist_n : HIST;
        for (i = 0; i < n; i++) {
            uint32_t e = (hist_n - 1u - i) % HIST, j;
            int32_t x = 214 - (int32_t)i * 16;
            if (x < 34)
                break;
            for (j = 0; j < hist[e].n; j++)
                note_head(x, hist[e].notes[j], i == 0u ? C_NOW : C_INK, 1);
        }
        if (!hist_n)
            cv_text(60, 50, &FONT_XS, "play: your notes appear here", C_PAST);
    }
    eng_sounding(snd);
    for (k = 0; k < 4u; k++)
        ui.seen_snd[k] = snd[k];
    ui.seen_hist = hist_seq;
    cv_blit(0, ST_Y);
}

/* the FM-1's keys: the ones sounding, and LEARN's next notes in green */
static void draw_keys(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
    uint32_t snd[4], k, w, lit = mode == M_LEARN ? learn_lit() : 0u;
    eng_sounding(snd);
    cv_begin(240, 28, C_NIGHT);
    for (w = 0; w < 16u; w++) {
        int32_t note = 53 + WHITE[w] + 12 * set.oct;
        int on = (snd[(uint32_t)note >> 5] >> ((uint32_t)note & 31u)) & 1u;
        cv_rect((int32_t)w * 15, 1, 14, 26, (lit >> WHITE[w] & 1u) ? C_WANT : on ? C_GOLD : C_CREAM);
    }
    for (k = 0, w = 0; k < NKEYS; k++) {
        int32_t note = 53 + (int32_t)k + 12 * set.oct;
        int on;
        if (w < 16u && WHITE[w] == k) {
            w++;
            continue;
        }
        on = (snd[(uint32_t)note >> 5] >> ((uint32_t)note & 31u)) & 1u;
        cv_rect((int32_t)w * 15 - 5, 1, 9, 15, (lit >> k & 1u) ? C_WANT : on ? C_GOLD : RGB(30, 26, 26));
    }
    ui.seen_lit = lit;
    cv_blit(0, 184);
}

static void chip(int32_t x, int32_t y, const char *s, int on)
{
    int32_t w = text_w(&FONT_T, s) + 6;
    cv_rect(x, y, w, 13, on ? C_GOLD : RGB(52, 44, 46));
    cv_text(x + 3, y, &FONT_T, s, on ? C_NIGHT : C_MUTE);
}
static void draw_foot(void)
{
    char t[48], n[8];
    int32_t x = 2;
    cv_begin(240, 28, C_NIGHT);
    chip(x, 1, set.c.pedal ? "PEDAL" : "PEDAL", set.c.pedal); x += 38;
    chip(x, 1, set.c.dbl ? D_NAME[set.c.dbl] : "SOLO", set.c.dbl != 0u); x += set.c.dbl == D_QUAD ? 66 : 48;
    chip(x, 1, "VIB", set.c.vibrato); x += 26;
    if (set.c.split) {
        chip(x, 1, "SPLIT", 1);
        x += 36;
    }
    if (set.c.arp) {
        chip(x, 1, ARP_NAME[set.c.arp], 1);
        x += text_w(&FONT_T, ARP_NAME[set.c.arp]) + 9;
    }
    if (set.c.metro)
        chip(x, 1, "METRO", 1);
    t[0] = 0;
    text_cat(t, tempo_name(set.c.tempo));
    text_cat(t, " ");
    int_text((int32_t)set.c.tempo, n);
    text_cat(t, n);
    text_cat(t, "  ");
    text_cat(t, mode == M_PLAY ? "PLAYING: " : mode == M_LEARN ? "LEARN: " : "");
    text_cat(t, PC()->name);
    cv_text(4, 15, &FONT_T, t, mode ? C_GOLD : C_MUTE);
    if (dyn_last && mode == M_FREE)
        cv_text(220, 15, &FONT_T, dyn_name(dyn_last), C_CREAM);
    cv_blit(0, 212);
}

/* HOME: the controls, two pages */
static void draw_help(void)
{
    static const char *const H[2][13] = {
        {"KEYS  play: soft to loud", "OCT- OCT+  the octave", "PRESETS  the instrument (21)",
         "ALGO  the tuning (7)", "SELECT  the piece (8)", "PLAY  the FM-1 plays it",
         "REC  LEARN it: play the lit keys", "K1 room amount  K2 the room", "K3 tone  K4 tempo",
         "FX  solo/double/triple/quad", "ENV  the sustain pedal", "LFO  vibrato", "HOME  more..."},
        {"EDIT  a layer under every note", "SEL  the split: a bass below C4", "ARP  Alberti / arpeggio / harp",
         "GLO  sound: FM-1 / BIG SCREEN", "GLO held  concert pitch 440..415", "SEQ  the metronome", "SAVE  keeps it all", "",
         "Piano: Salamander Grand (CC-BY)", "Others: GeneralUser GS", "Built on fm1-base", "Pieces: public domain",
         "HOME  back"}};
    uint32_t i;
    cv_begin(240, 144, C_NIGHT);
    for (i = 0; i < 12u; i++)
        cv_text(6, (int32_t)(i * 12u), &FONT_T, H[ui.help - 1u][i], i == 0u ? C_GOLD : C_CREAM);
    cv_blit(0, 24);
    cv_begin(240, 72, C_NIGHT);
    cv_text(6, 2, &FONT_T, H[ui.help - 1u][12], C_GOLD);
    cv_blit(0, 168);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_NIGHT);
    ui.redraw = R_ALL;
    if (eng_needs_res() && !eng_have_res())
        app_say("SOME SOUNDS MISSING", "INSTALL THE RESOURCES");
    else if (eng_basic())
        app_say("BASIC", "RICH: AIKELLOGG.COM/CLASSICAL");
    ui.seen_pos = -2;
}

void app_frame(void)
{
    uint32_t now = plat_ms(), snd[4], k;
    int32_t pos;
    static uint32_t named_t;
    input();
    if (now - named_t >= 3000u) {        /* BIG SCREEN: the sound's name again now and then (a computer plugged
                                          * in later, the app restarted: it always knows the instrument) */
        named_t = now;
        say_sound();
    }
    if (ann_on() && ann_where()) {
        char t[96];
        t[0] = 0;
        text_cat(t, eng_basic() ? "BIG SCREEN CLASSICAL BASIC. " : "BIG SCREEN CLASSICAL. ");
        text_cat(t, PRESET_NAME[set.c.preset]);
        text_cat(t, ". ");
        text_cat(t, TEMP_NAME[set.c.temp]);
        text_cat(t, ". ");
        text_cat(t, ROOM_NAME[set.c.room]);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(now);
    if (ui.msg_until && now >= ui.msg_until && ui.msg_shown) {
        ui.msg_shown = 0;
        ui.redraw |= R_HEAD;
    }
    if (now < ui.msg_until)
        ui.msg_shown = 1;
    pos = eng_play_pos();
    if (pos != ui.seen_pos) {
        ui.seen_pos = pos;
        ui.staff_t = now;
        ui.redraw |= R_STAFF;
    }
    if (hist_seq != ui.seen_hist)
        ui.redraw |= R_STAFF;
    eng_sounding(snd);
    for (k = 0; k < 4u; k++)
        if (snd[k] != ui.seen_snd[k])
            ui.redraw |= R_KEYS;
    if (ui.need_until) {                 /* the flashing panel: every 400 ms, then the staff back */
        static uint32_t blink;
        if (now >= ui.need_until) {
            ui.need_until = 0;
            ui.redraw |= R_STAFF;
        } else if (now / 400u != blink) {
            blink = now / 400u;
            ui.redraw |= R_STAFF;
        }
    }
    if (ui.redraw & R_HEAD)
        draw_head();
    if (ui.help) {
        if (ui.redraw & (R_INFO | R_STAFF | R_KEYS | R_FOOT))
            draw_help();
    } else {
        if (ui.redraw & R_INFO)
            draw_info();
        if (ui.redraw & R_STAFF)
            draw_staff();
        if (ui.redraw & R_KEYS) {
            draw_keys();
            for (k = 0; k < 4u; k++)
                ui.seen_snd[k] = snd[k];
        }
        if (ui.redraw & R_FOOT)
            draw_foot();
    }
    ui.redraw = 0;
}

int app_file_busy(void) { return mode != M_FREE; }
int app_backup_playing(void) { return mode != M_FREE; }
void app_backup_flush(void) {}
void app_backup_hold(int on) { (void)on; }
void app_backup_restored(void)
{
    settings_load();
    eng_set(&set.c);
    ui.redraw = R_ALL;
}
void app_file_changed(uint32_t obj)
{
    if (obj == OBJ_SETTINGS) {
        settings_load();
        eng_set(&set.c);
    }
    ui.redraw = R_ALL;
}

int app_expect(const char *what, int *got)
{
    static const char *const N[] = {"preset", "temp", "room", "dbl", "mode", "voices", "piece", "learn"};
    int v[8];
    uint32_t i;
    v[0] = set.c.preset;
    v[1] = set.c.temp;
    v[2] = set.c.room;
    v[3] = set.c.dbl;
    v[4] = mode;
    v[5] = (int)eng_voices();
    v[6] = set.piece;
    v[7] = (int)lrn.i;
    for (i = 0; i < 8u; i++) {
        const char *a = N[i], *b = what;
        while (*a && *a == *b)
            a++, b++;
        if (!*a && !*b) {
            *got = v[i];
            return 1;
        }
    }
    return 0;
}
