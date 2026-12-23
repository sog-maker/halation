/* SPDX-License-Identifier: MPL-2.0 */
#include <stddef.h>
#include "fastmath.h"

#define SR 44100.0f
#define NT 5
#define HALF (APP_BLOCK / 2u)

enum { T_BASS, T_PAD, T_BELL, T_DRONE, T_DRUMS };
static const char *const T_NAME[NT] = {"BASS", "PAD", "BELLS", "STABS", "DRUMS"};

enum { P_CUT, P_COL, P_TIME, P_SPACE, NP };
static const char *const P_NAME[NT][NP] = {
    {"CUTOFF", "RESO", "ENV", "SPACE"}, {"CUTOFF", "DETUNE", "ATTACK", "SPACE"}, {"BRIGHT", "METAL", "DECAY", "SPACE"},
    {"CUTOFF", "MOTION", "SPRING", "SPACE"}, {"STYLE", "FILTER", "HATS", "CLAP"}};
typedef struct {
    uint32_t seed;
    int32_t p[NP];
    float dly, rev, lfo, ratio;
    uint32_t lead;
} preset_t;

static preset_t pre[NT], hist[NT][8];

enum { PG_NONE, PG_FX, PG_ENV, PG_LFO, PG_ARP, PG_SLOT, PG_EDIT, NPG = 4 };

static volatile uint8_t edit[4] = {0, 0, 0, 50};
static volatile uint32_t roll_due;
static volatile int8_t tk[NT][NPG][4];
static const int8_t TK0[NPG][4] = {{0, 0, 50, 50}, {50, 50, 50, 50}, {30, 0, 0, 0}, {0, 50, 0, 0}};

static const int8_t SUS0[4] = {85, 100, 80, 35};
static float lfo_ph[NT], lfo_m[NT] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
static float lfo_a[NT], lfo_p[NT] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f}, lfo_hold[NT];
static uint32_t lfo_rand = 0x7A31u;
static float env_att(uint32_t t) { return fm_exp2f((float)(50 - tk[t][PG_ENV - 1][0]) * 0.1f); }
static float env_rel(uint32_t t) { return fm_exp2f((float)(50 - tk[t][PG_ENV - 1][1]) * 0.1f); }
static float env_mul(uint32_t t, uint32_t i) { return fm_exp2f((float)(50 - tk[t][PG_ENV - 1][i]) * 0.1f); }
static float env_sus(uint32_t t) { return (float)tk[t][PG_ENV - 1][3] * 0.01f; }
static void tk_defaults(uint32_t t)
{
    uint32_t i;
    for (i = 0; i < NPG * 4u; i++)
        (&tk[t][0][0])[i] = (&TK0[0][0])[i];
    if (t == T_DRUMS) {
        tk[t][PG_FX - 1][0] = 15, tk[t][PG_FX - 1][2] = tk[t][PG_FX - 1][3] = 0;
        tk[t][PG_ARP - 1][0] = 50;
    } else {
        tk[t][PG_ENV - 1][3] = SUS0[t];
    }
}
static uint32_t nhist[NT], seed_state = 0x5C41u;

static uint32_t rnd(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *s = x;
}
static float rf(uint32_t *s, float lo, float hi) { return lo + (hi - lo) * (float)(rnd(s) >> 8) * (1.0f / 16777216.0f); }

static preset_t roll(uint32_t t, uint32_t seed)
{
    static const uint8_t LO[NT][NP] = {{15, 10, 15, 0}, {15, 20, 20, 30}, {10, 5, 20, 30}, {15, 20, 40, 20}, {0, 55, 35, 65}};
    static const uint8_t HI[NT][NP] = {{40, 75, 55, 25}, {50, 90, 85, 90}, {50, 55, 80, 90}, {55, 85, 90, 70}, {1, 100, 60, 85}};
    static const float RATIO[6] = {1.0f, 1.0f, 2.0f, 2.0f, 3.0f, 3.5f};
    preset_t p;
    uint32_t s = seed ? seed : 1u, i;
    p.seed = s;
    for (i = 0; i < NP; i++)
        p.p[i] = (int32_t)rf(&s, (float)LO[t][i], (float)HI[t][i]);
    p.dly = t == T_BASS ? 0.0f : rf(&s, 0.1f, t == T_BELL ? 0.6f : 0.3f);
    p.rev = t == T_BASS ? rf(&s, 0.0f, 0.15f) : rf(&s, 0.25f, 0.8f);
    p.lfo = rf(&s, 0.04f, 0.5f);
    p.ratio = RATIO[rnd(&s) % 6u];
    p.lead = t == T_BELL && rnd(&s) % 3u != 0u;
    return p;
}

typedef struct {
    uint8_t on, gate, note, gen;
    uint32_t age;
    float ph1, ph2, ph3, env, menv, z1, z2, z3, z4, pitch;
    int attacking;
} voice_t;
static voice_t vb[1], vp[4], vl[3], vd[1];
static voice_t *const VOICES[NT] = {vb, vp, vl, vd, vd};
static const uint8_t NV[NT] = {1, 4, 3, 1, 0};
static uint32_t age;
static float lead_last = 53.0f, bass_pitch = 29.0f, bass_lad[4], bass_fenv, bass_kick;

static float hat_env, clap_env, open_env;
static void note_on(uint32_t t, uint32_t note, uint32_t gen);
static void note_off(uint32_t t, uint32_t note, uint32_t gen);
static void drum_hit(uint32_t note, uint32_t on)
{
    uint32_t d = note % 4u;
    if (d == 0u)
        on ? note_on(T_BASS, 29u, 0) : note_off(T_BASS, 29u, 0);
    else if (on)
        *(d == 1u ? &clap_env : d == 2u ? &hat_env : &open_env) = 1.0f;
}

static void note_on(uint32_t t, uint32_t note, uint32_t gen)
{
    voice_t *v = VOICES[t], *pick = v;
    uint32_t i;
    if (t == T_DRUMS) {
        drum_hit(note, 1);
        return;
    }
    for (i = 0; i < NV[t]; i++) {
        if (v[i].on && v[i].note == note) {
            pick = &v[i];
            break;
        }
        if (!v[i].on ? pick->on : pick->on && v[i].age < pick->age)
            pick = &v[i];
    }
    pick->on = pick->gate = 1;
    pick->note = (uint8_t)note;
    pick->gen = (uint8_t)gen;
    pick->age = ++age;
    pick->attacking = 1;
    pick->menv = 1.0f;
    if (t == T_BELL) {
        pick->pitch = lead_last;
        lead_last = (float)note;
    }
    if (t == T_BASS)
        bass_fenv = bass_kick = 1.0f;
}
static void note_off(uint32_t t, uint32_t note, uint32_t gen)
{
    voice_t *v = VOICES[t];
    uint32_t i;
    if (t == T_DRUMS)
        drum_hit(note, 0);
    for (i = 0; i < NV[t]; i++)
        if (v[i].gate && v[i].note == note && v[i].gen == gen)
            v[i].gate = 0;
}
#define NARP 3u
static uint32_t held[NARP][4];
static volatile uint32_t var, var_keys;

enum { X_STUTTER, X_SCATTER, X_BASS, X_MOTIF, X_HATS, X_OCTAVES, X_FX, X_BACK };
static volatile uint32_t x_held, x_due;
static uint32_t track;
static struct { uint8_t on, t, k; int8_t was; } xfx;
static void fx_back(void)
{
    if (xfx.on)
        tk[xfx.t][PG_FX - 1][xfx.k] = xfx.was, xfx.on = 0;
}
static void fx_clear(void);
static void all_off(void)
{
    fx_clear();
    fx_back();
    x_held = x_due = 0;
    uint32_t t, i;
    for (t = 0; t < NT; t++)
        for (i = 0; i < NV[t]; i++)
            VOICES[t][i].gate = 0;
    __builtin_memset((void *)held, 0, sizeof held);
    var = var_keys = 0;
}

#ifndef APP_BARRIER
#define APP_BARRIER() __asm__ volatile("" ::: "memory")
#endif
static volatile uint32_t q_ev[16];
static volatile uint32_t q_w, q_r;
static void key_event(uint32_t t, uint32_t note, uint32_t on, uint32_t k)
{
    if (q_w - q_r >= 16u)
        return;
    q_ev[q_w % 16u] = note | t << 8 | on << 16 | k << 17;
    APP_BARRIER();
    q_w++;
}
static void send_note(uint32_t ch, uint32_t note, uint32_t on)
{
    plat_midi_send((on ? 0x09u | 0x90u << 8 : 0x08u | 0x80u << 8) | ch << 8 | note << 16 | (on ? 100u << 24 : 0u), TO_USB);
}

#define NSCALE 7u
static const uint8_t SCALES[NSCALE][7] = {{0, 1, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 11},
                                          {0, 1, 4, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 6, 8, 10},
                                          {0, 2, 4, 5, 7, 9, 11}};
static const char *const SCALE_NAME[NSCALE] = {"PHRYGIAN", "MINOR", "HARM MINOR", "PHRYG DOM", "DORIAN", "LOCRIAN", "MAJOR"};
static const char *const KEY_NAME[12] = {"F", "F#", "G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E"};
static volatile uint32_t key_idx, scale_idx, snap, key_due;

#define HOST_HOLD (3u * 44100u)
static volatile uint32_t host_left, host_key, host_scale;
static uint32_t cur_key(void) { return host_left ? host_key : key_idx; }
static uint32_t cur_scale(void)
{
    static const uint8_t MAP[8] = {0, 6, 1, 2, 6, 1, 4, 0};
    return host_left && host_scale ? MAP[host_scale] : scale_idx;
}
static uint32_t snap_mask(void)
{
    uint32_t i, m = 0;
    if (host_left && host_scale == 4u)
        return 0x295u;
    if (host_left && host_scale == 5u)
        return 0x4A9u;
    for (i = 0; i < 7u; i++)
        m |= 1u << SCALES[cur_scale()][i];
    return m;
}
static int32_t key_off(void) { return cur_key() <= 6u ? (int32_t)cur_key() : (int32_t)cur_key() - 12; }
static volatile uint32_t bpm = 140;
#define NBASS 12u
static const uint16_t BASS_PAT[2][NBASS] = {
    {0x0481, 0x4409, 0x0841, 0x2401, 0x4891, 0x0401, 0x8449, 0x1221, 0x4081, 0x0C09, 0x2105, 0x4901},
    {0x0401, 0x0405, 0x0C01, 0x0421, 0x2401, 0x0481, 0x8401, 0x0441, 0x2405, 0x0C05, 0x0409, 0x4421}};
static uint32_t bass_pat;
static int8_t motif[64];
static uint32_t hat_every, hat_left;

typedef struct {
    uint16_t clap, hats;
    uint8_t rolls, open;
    float hdec, cdec;
} kit_t;
#define NKIT 12u
static const kit_t KIT[2][NKIT] = {
    {{0x0100, 0x5555, 2, 16, 0.9988f, 0.99965f}, {0x8100, 0xFFFF, 3, 16, 0.9978f, 0.9995f},
     {0x0100, 0x0000, 4, 14, 0.9985f, 0.99965f}, {0x0100, 0x1111, 1, 6, 0.999f, 0.9998f},
     {0x0900, 0x5555, 6, 16, 0.998f, 0.9996f},   {0x0100, 0xDDDD, 2, 16, 0.998f, 0.99965f},
     {0x0100, 0xB6DB, 3, 16, 0.9982f, 0.9996f},  {0x4100, 0x9249, 3, 10, 0.9988f, 0.9997f},
     {0x0100, 0x4444, 2, 16, 0.999f, 0.9997f},   {0x0180, 0x5D55, 5, 16, 0.9975f, 0.9995f},
     {0x0100, 0xF5F5, 1, 14, 0.9972f, 0.99965f}, {0x2100, 0x55D5, 7, 2, 0.998f, 0.9996f}},
    {{0x1010, 0x5555, 1, 16, 0.998f, 0.9994f},   {0x1010, 0xFFFF, 0, 16, 0.997f, 0.9993f},
     {0x1090, 0x5555, 1, 10, 0.998f, 0.9994f},   {0x9010, 0xFFFF, 1, 16, 0.9975f, 0.9993f},
     {0x1210, 0x5555, 2, 6, 0.998f, 0.9995f},    {0x1010, 0x4444, 0, 16, 0.9988f, 0.9995f},
     {0x1410, 0xDDDD, 1, 16, 0.9975f, 0.9993f},  {0x1010, 0xB5B5, 2, 14, 0.9978f, 0.9994f},
     {0x5010, 0x5757, 0, 16, 0.9972f, 0.9993f},  {0x1050, 0x1111, 3, 2, 0.999f, 0.9994f},
     {0x1010, 0x6DB6, 1, 16, 0.9976f, 0.9992f},  {0x3010, 0xF5F5, 2, 16, 0.9973f, 0.9993f}}};
static uint32_t hat_mask, ghost;
static uint32_t kit;
static volatile uint32_t kit_due;
static volatile uint32_t beat = 1;

static uint32_t g_root;
static uint32_t degree(uint32_t d, uint32_t base);
static uint32_t snap_note(uint32_t note)
{
    uint32_t m = snap_mask(), pc = (uint32_t)((int32_t)note - 29 - key_off() + 120) % 12u;
    while (!(m >> pc & 1u))
        pc--, note--;
    return note;
}

static uint32_t arp_note[NARP], arp_pos[NARP], arp_n;
static int32_t arp_dir[NARP];

static uint32_t walk(uint32_t *pos, int32_t *dir, uint32_t len, uint32_t mode)
{
    uint32_t p = *pos;
    if (mode == 3u)
        p = rnd(&lfo_rand) % len;
    else if (p >= len)
        p = mode == 1u ? len - 1u : 0u, *dir = 1;
    else if (mode == 0u)
        p = (p + 1u) % len;
    else if (mode == 1u)
        p = (p + len - 1u) % len;
    else {
        if ((*dir > 0 && p + 1u >= len) || (*dir < 0 && !p))
            *dir = -*dir;
        p = len > 1u ? (uint32_t)((int32_t)p + *dir) : 0u;
    }
    return *pos = p;
}
static int32_t arp_t[NARP];
static volatile uint32_t playing;

enum { V_NONE, V_STUTTER, V_REVERSE, V_HALF, V_OCTAVE, V_SCATTER, V_THROW, NVAR };
static const char *const VAR_NAME[NVAR] = {0, "STUTTER", "REVERSE", "HALF TIME", "OCTAVES", "SCATTER", "ECHO"};
static void play(uint32_t t, uint32_t note, uint32_t on)
{
    if (t == T_BELL) {
        if (on && playing) {
            var_keys++;
            var = 1u + (var + rnd(&seed_state) % (NVAR - 2u)) % (NVAR - 1u);
        } else if (!on && var_keys && !--var_keys) {
            var = V_NONE;
        }
    }
    if (t < NARP && note < 128u) {
        if (on && tk[t][PG_ARP - 1][0]) {
            held[t][note / 32u] |= 1u << note % 32u;
            return;
        }
        if (!on)
            held[t][note / 32u] &= ~(1u << note % 32u);
    }
    on ? note_on(t, note, 0) : note_off(t, note, 0);
}

enum { FX_PLAIN, FX_HOLD, FX_UP, FX_DOWN, FX_STUTTER, FX_ECHO, FX_FIFTH, FX_SHORT };
#define FX_N 64u
typedef struct { uint32_t when; uint8_t t, note, on, k; } fxev_t;
static fxev_t fxq[FX_N];
static uint32_t fxq_n;
static uint8_t fx_nn[NKEYS], fx_tr[NKEYS], fx_nt[NKEYS][4];
static void fx_clear(void)
{
    uint32_t k;
    fxq_n = 0;
    for (k = 0; k < NKEYS; k++)
        fx_nn[k] = 0;
}
static uint32_t fx_clip(int32_t v) { return v < 0 ? 0u : v > 127 ? 127u : (uint32_t)v; }
static uint32_t in_scale(uint32_t note, uint32_t m) { return m >> ((uint32_t)((int32_t)note - 29 - key_off() + 120) % 12u) & 1u; }
static uint32_t scale_up(uint32_t note, uint32_t n)
{
    uint32_t m = snap_mask();
    while (n && note < 127u)
        if (in_scale(++note, m))
            n--;
    return note;
}
static void fx_sched(uint32_t k, uint32_t t, uint32_t note, uint32_t on, uint32_t when)
{
    fxev_t e = {when, (uint8_t)t, (uint8_t)note, (uint8_t)on, (uint8_t)k};
    if (fxq_n < FX_N)
        fxq[fxq_n++] = e;
}
static void fx_run(uint32_t n)
{
    uint32_t i, m = 0;
    for (i = 0; i < fxq_n; i++) {
        fxev_t e = fxq[i];
        if (e.when > n) {
            e.when -= n;
            fxq[m++] = e;
        } else if (e.on)
            note_on(e.t, e.note, 0);
        else
            note_off(e.t, e.note, 0);
    }
    fxq_n = m;
}
static void fx_release(uint32_t k)
{
    uint32_t i, m = 0, j;
    for (i = 0; i < fxq_n; i++)
        if (fxq[i].k != k)
            fxq[m++] = fxq[i];
    fxq_n = m;
    if (fx_nn[k]) {
        play(fx_tr[k], fx_nt[k][0], 0);
        for (j = 1; j < fx_nn[k]; j++)
            note_off(fx_tr[k], fx_nt[k][j], 0);
        fx_nn[k] = 0;
    }
}
static void fx_start(uint32_t t, uint32_t note, uint32_t k)
{
    static const uint8_t ARP[2][4] = {{0, 1, 2, 3}, {0, 1, 2, 1}};
    uint32_t fx = k % 8u, var = k / 8u, st = 661500u / bpm, p = 2u * st, i, j, nb = 1, imm = 1;
    int32_t sh = fx == FX_UP ? 12 : fx == FX_DOWN ? -12 : fx == FX_FIFTH ? 7 : 0;
    uint32_t b[4];
    b[0] = fx_clip((int32_t)note + sh);
    if (t != T_DRUMS && var) {
        b[1] = fx_clip((int32_t)scale_up(note, 2u) + sh);
        b[2] = fx_clip((int32_t)scale_up(note, 4u) + sh);
        b[3] = fx_clip((int32_t)note + 12 + sh);
        nb = var == 1u ? 3u : 4u;
        imm = var == 1u ? 3u : 1u;
    }
    fx_tr[k] = (uint8_t)t;
    fx_nn[k] = (uint8_t)nb;
    for (i = 0; i < nb; i++)
        fx_nt[k][i] = (uint8_t)b[i];
    play(t, b[0], 1);
    for (i = 1; i < imm; i++)
        note_on(t, b[i], 0);
    if (t != T_DRUMS && var >= 2u) {
        for (j = 1; j < 12u; j++) {
            fx_sched(k, t, b[ARP[var - 2u][(j - 1u) % 4u]], 0, j * p);
            fx_sched(k, t, b[ARP[var - 2u][j % 4u]], 1, j * p);
        }
        fx_sched(k, t, b[ARP[var - 2u][3]], 0, 12u * p);
    }
    if (fx == FX_STUTTER)
        for (j = 1; j <= 8u; j++) {
            fx_sched(k, t, b[0], 1, j * st);
            fx_sched(k, t, b[0], 0, j * st + st / 2u);
        }
    if (fx == FX_ECHO)
        for (j = 1; j <= 4u; j++) {
            fx_sched(k, t, b[0], 1, 2u * j * st);
            fx_sched(k, t, b[0], 0, 2u * j * st + st / 2u);
        }
    if (fx == FX_SHORT)
        fx_sched(k, t, b[0], 0, st);
    if (t == T_DRUMS)
        for (j = 1; j <= var; j++)
            fx_sched(k, t, b[0], 1, j * p);
}
static void fx_key(uint32_t t, uint32_t note, uint32_t on, uint32_t k)
{
    if (!on) {
        if (k % 8u != FX_HOLD)
            fx_release(k);
        return;
    }
    if (fx_nn[k])
        fx_release(k);
    else
        fx_start(t, note, k);
}

static void arp_run(uint32_t n)
{
    uint32_t t, i;
    for (t = 0; t < NARP; t++) {
        const volatile int8_t *a = tk[t][PG_ARP - 1];
        int32_t step = (int32_t)(661500u / bpm) * (a[1] < 34 ? 2 : 1) / (a[1] > 66 ? 2 : 1);
        uint32_t any = held[t][0] | held[t][1] | held[t][2] | held[t][3];
        if (!a[0] && any)
            held[t][0] = held[t][1] = held[t][2] = held[t][3] = any = 0;
        arp_t[t] -= (int32_t)n;
        if (arp_note[t] && (!any || arp_t[t] < step / 2)) {
            note_off(t, arp_note[t], 2);
            arp_note[t] = 0;
        }
        if (!any) {
            arp_t[t] = 0;
            arp_pos[t] = 0xFFFFu;
            continue;
        }
        if (arp_t[t] > 0)
            continue;
        arp_t[t] += step;
        {
            uint8_t list[16];
            uint32_t cnt = 0, k;
            for (i = 0; i < 128u && cnt < 16u; i++)
                if (held[t][i / 32u] >> i % 32u & 1u)
                    list[cnt++] = (uint8_t)i;
            k = walk(&arp_pos[t], &arp_dir[t], cnt * (1u + (uint32_t)a[2] / 34u), (uint32_t)a[3]);
            arp_note[t] = list[k % cnt] + 12u * (k / cnt);
            note_on(t, arp_note[t], 2);
            arp_n++;
        }
    }
}

static uint8_t ext_note[4][128], ext_third[2];
static void ext(uint32_t t, uint32_t d1, uint32_t on)
{
    static const uint8_t BASE[4] = {29, 41, 53, 41};
    uint32_t note = d1, i;
    if (on) {
        if (d1 == 60u) {
            note = degree(g_root, BASE[t]);
        } else {
            while (t == T_BASS && note > 55u)
                note -= 12u;
            if (snap)
                note = snap_note(note);
        }
        if (t == T_DRONE && d1 == 60u && vd[0].gate && !vd[0].gen && vd[0].note == note) {
            note_off(t, note, 0);
            return;
        }
        ext_note[t][d1] = (uint8_t)note;
        play(t, note, 1);
        if (t == T_PAD && d1 == 60u) {
            ext_third[0] = (uint8_t)degree(g_root + 4u, BASE[t]);
            ext_third[1] = (uint8_t)degree(g_root + 9u, BASE[t]);
            for (i = 0; i < 2u; i++)
                play(t, ext_third[i], 1);
        }
    } else if ((note = ext_note[t][d1]) != 0u && !(t == T_DRONE && d1 == 60u)) {
        ext_note[t][d1] = 0;
        play(t, note, 0);
        if (t == T_PAD && d1 == 60u)
            for (i = 0; i < 2u; i++)
                play(t, ext_third[i], 0);
    }
}

static volatile uint16_t hit_q[8];
static volatile uint32_t hit_w;
static void hit_add(uint32_t t, uint32_t note)
{
    hit_q[hit_w % 8u] = (uint16_t)(note | t << 8);
    __asm__ volatile("" ::: "memory");
    hit_w++;
}

static void trick(uint32_t i, uint32_t on)
{
    static const uint8_t SEEN[8] = {6, 2, 4, 1, 5, 7, 0, 3};
    if (!on) {
        if (i == X_FX)
            fx_back();
        x_held &= ~(1u << i);
        return;
    }
    hit_add(SEEN[i], 60u);
    if (i == X_FX) {
        fx_back();
        xfx.t = (uint8_t)track, xfx.k = (uint8_t)(rnd(&lfo_rand) % 4u);
        xfx.was = tk[xfx.t][PG_FX - 1][xfx.k], xfx.on = 1;
        tk[xfx.t][PG_FX - 1][xfx.k] = 85;
    }
    if (i == X_BACK)
        fx_back(), x_held = 0;
    else
        x_held |= 1u << i;
    x_due |= 1u << i;
}

static void events_in(void)
{
    uint32_t pkt;
    int port;
    for (; q_r != q_w; q_r++) {
        APP_BARRIER();
        uint32_t e = q_ev[q_r % 16u];
        if (((e >> 8) & 0xFFu) == 15u)
            trick(e & 0xFFu, (e >> 16) & 1u);
        else
            fx_key((e >> 8) & 0xFFu, e & 0xFFu, (e >> 16) & 1u, (e >> 17) & 0x1Fu);
    }
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xF0u, ch = (pkt >> 8) & 0x0Fu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if (ch == 15u && st == 0xB0u && (d1 == 102u || d1 == 103u)) {
            uint32_t was = cur_key() | cur_scale() << 8;
            if (d1 == 102u)
                host_key = (d2 + 7u) % 12u;
            else
                host_scale = d2 < 8u ? d2 : 0u;
            host_left = HOST_HOLD;
            if (was != (cur_key() | cur_scale() << 8))
                key_due = 1;
            continue;
        }
        if (ch == 15u && (st == 0x90u || st == 0x80u) && d1 < 8u) {
            trick(d1, st == 0x90u && d2);
            continue;
        }
        if (ch >= 8u)
            continue;
        if (st == 0xB0u && d1 == 123u) {
            all_off();
            continue;
        }
        if (st != 0x90u && st != 0x80u)
            continue;
        if (st == 0x90u && d2)
            hit_add(ch, d1);
        if (ch > T_DRUMS)
            d1 = ch - T_DRUMS, ch = T_DRUMS;
        if (ch == T_DRUMS)
            st == 0x90u && d2 ? note_on(ch, d1, 0) : note_off(ch, d1, 0);
        else
            ext(ch, d1, st == 0x90u && d2);
    }
}

static uint32_t hat_alt;
static uint32_t style, step_len = 4725u;
static uint32_t g_t, g_step, g_rand = 0xD4A7u;
static uint8_t g_note[NT][4], g_n[NT];
static uint32_t degree(uint32_t d, uint32_t base) { return (uint32_t)((int32_t)base + key_off()) + SCALES[cur_scale()][d % 7u] + 12u * (d / 7u); }
static void gen_off(uint32_t t)
{
    uint32_t i;
    for (i = 0; i < g_n[t]; i++) {
        note_off(t, g_note[t][i], 1);
        send_note(8u + t, g_note[t][i], 0);
    }
    g_n[t] = 0;
}
static void gen_on(uint32_t t, uint32_t note)
{
    if (g_n[t] >= 4u)
        return;
    g_note[t][g_n[t]++] = (uint8_t)note;
    note_on(t, note, 1);
    send_note(8u + t, note, 1);
}
static const uint8_t MOTIF[4] = {0, 1, 2, 4};
static int8_t motif_step(uint32_t s) { return rnd(&g_rand) % 10u < (s % 2u ? 0u : 3u) ? (int8_t)MOTIF[rnd(&g_rand) % 4u] : -1; }

static void new_motif(void)
{
    uint32_t k;
    for (k = 0; k < 16u; k++)
        motif[k] = motif_step(k);
    for (k = 0; k < 16u; k++) {
        int8_t m = motif[k];
        motif[16u + k] = m;
        motif[32u + k] = m < 0 ? -1 : (int8_t)(m + 2);
        motif[48u + k] = k < 8u ? m : (rnd(&g_rand) % 2u ? (int8_t)MOTIF[rnd(&g_rand) % 4u] : -1);
    }
    for (k = 0; k < 3u; k++) {
        uint32_t i = 16u + rnd(&g_rand) % 16u, j = 32u + rnd(&g_rand) % 16u;
        motif[i] = motif_step(i);
        motif[j] = motif_step(j);
    }
}

static uint32_t density(uint32_t hit, uint32_t s, uint32_t d, uint32_t add)
{
    static const uint8_t R[16] = {0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15};
    if (d < 50u)
        return hit && R[s] * 50u < d * 16u;
    return hit || R[s] * 50u < (d - 50u) * add;
}
#define D_KICK ((uint32_t)tk[T_DRUMS][PG_ENV - 1][0])
#define D_CLAP ((uint32_t)tk[T_DRUMS][PG_ENV - 1][1])
#define D_HAT ((uint32_t)tk[T_DRUMS][PG_ARP - 1][0])
#define D_OPEN ((uint32_t)tk[T_DRUMS][PG_ENV - 1][3])
#ifdef PLAT_HOST
static uint32_t n_kick, n_clap, n_hat, n_open;
#define HIT(c) ((c)++)
#else
#define HIT(c) ((void)0)
#endif
static void style_sync(void)
{
    uint32_t want = pre[T_DRUMS].p[0] > 50;
    if (want == style)
        return;
    style = want;
    bpm = want ? 172u : 140u;
    kit_due = 1;
}

static const uint16_t STAB_PAT[6] = {0x0048, 0x4040, 0x0409, 0x4004, 0x0440, 0x2448};
static uint32_t stab_pat, stab_pos, stab_hits;
static int32_t stab_dir;
static volatile uint32_t stut_every, stut_left;
static float pump_env;
static void chord(uint32_t bar)
{
    static const uint8_t V[4][3] = {{0, 4, 9}, {0, 4, 8}, {2, 7, 11}, {0, 3, 7}};
    if (degree(g_root + 4u, 0u) != degree(g_root, 0u) + 7u)
        g_root = 0u;
    gen_off(T_PAD);
    gen_on(T_PAD, degree(g_root + V[bar][0], 41u));
    gen_on(T_PAD, degree(g_root + V[bar][1], 41u));
    gen_on(T_PAD, degree(g_root + V[bar][2], 41u));
}
static void generate(uint32_t n)
{
    static const uint8_t ROOTS[6] = {0, 1, 0, 6, 3, 0};
    static const uint8_t PROG[5][4] = {{0, 0, 0, 0}, {0, 1, 0, 6}, {0, 5, 2, 6}, {0, 3, 5, 3}, {0, 2, 3, 5}};
    static struct { uint32_t bass, stab, kit; int8_t motif[64]; } last;
    static uint32_t have_last;
    uint32_t s, k, step;
    if (!playing) {
        if (g_n[0] | g_n[1] | g_n[2] | g_n[3])
            for (k = 0; k < NT; k++)
                gen_off(k);
        g_t = g_step = hat_every = stut_every = 0;
        style_sync();
        kit_due = key_due = roll_due = 0;
        var = var_keys = x_due = 0;
        return;
    }
    if (g_t > n) {
        g_t -= n;
        return;
    }
    step = g_step++;
    s = step % 16u;
    if (s == 0u)
        style_sync();
    step_len = 661500u / bpm;
    g_t += step_len - n;
    {
        uint32_t sw = step_len * (uint32_t)tk[T_DRUMS][PG_ARP - 1][3] / 300u;
        g_t = s & 1u ? g_t - sw : g_t + sw;
    }
    {
        static uint32_t rolling;
        uint32_t stut = (uint32_t)tk[T_DRUMS][PG_ARP - 1][2], roll_k = (uint32_t)tk[T_DRUMS][PG_FX - 1][3];
        if (s == 0u)
            rolling = roll_k && rnd(&g_rand) % 100u < roll_k;
        stut_every = stut && rnd(&g_rand) % 100u < stut ? step_len / 4u : 0u;
        if (rolling && s >= 12u)
            stut_every = s < 14u ? step_len / 2u : step_len / 4u;
        if (x_held & 1u << X_STUTTER)
            stut_every = step_len / 2u;
        stut_left = 0;
        if (s % 4u == 0u)
            pump_env = 1.0f;
    }
    if (edit[1] && (step % 64u == 0u || (s == 0u && key_due)))
        g_root = PROG[edit[1] - 1u][step / 64u % 4u];
    if (step % 64u == 0u) {
        if (!edit[1])
            g_root = step ? ROOTS[rnd(&g_rand) % 6u] : 0u;
        if (!step || edit[3]) {
            kit = step ? (kit + 1u + rnd(&g_rand) % (NKIT - 1u)) % NKIT : 0u;
            bass_pat = BASS_PAT[style][rnd(&g_rand) % NBASS];
            new_motif();
            stab_pat = STAB_PAT[rnd(&g_rand) % 6u];
        }
        chord(0u);
    } else if (s == 0u) {
        uint32_t v = edit[3], steps = v >= 50u ? 1u + (v - 50u) / 7u : rnd(&g_rand) % 50u < v;
        if (kit_due) {
            kit = (kit + 1u + rnd(&g_rand) % (NKIT - 1u)) % NKIT;
            bass_pat = BASS_PAT[style][rnd(&g_rand) % NBASS];
        }
        chord(step / 16u % 4u);
        for (; steps; steps--) {
            k = step / 16u % 4u * 16u + rnd(&g_rand) % 16u;
            motif[k] = motif_step(k);
        }
        if (v > 75u && rnd(&g_rand) % 100u < v - 75u)
            bass_pat = BASS_PAT[style][rnd(&g_rand) % NBASS];
    }
    if (s == 0u && roll_due) {
        if (roll_due == 1u) {
            last.bass = bass_pat, last.stab = stab_pat, last.kit = kit, have_last = 1;
            __builtin_memcpy(last.motif, motif, sizeof motif);
            kit = (kit + 1u + rnd(&g_rand) % (NKIT - 1u)) % NKIT;
            bass_pat = BASS_PAT[style][rnd(&g_rand) % NBASS];
            stab_pat = STAB_PAT[rnd(&g_rand) % 6u];
            new_motif();
        } else if (have_last) {
            bass_pat = last.bass, stab_pat = last.stab, kit = last.kit, have_last = 0;
            __builtin_memcpy(motif, last.motif, sizeof motif);
        }
        roll_due = 0;
    }
    if (x_due) {
        static struct { uint32_t bass; int8_t motif[64]; } was;
        static uint32_t have_was;
        uint32_t due = x_due;
        x_due = 0;
        if (due & 1u << X_BACK) {
            if (have_was)
                bass_pat = was.bass, __builtin_memcpy(motif, was.motif, sizeof motif);
            have_was = hat_alt = 0;
            hat_mask = KIT[style][kit].hats;
        } else if (due & (1u << X_BASS | 1u << X_MOTIF | 1u << X_HATS)) {
            if (!have_was)
                was.bass = bass_pat, __builtin_memcpy(was.motif, motif, sizeof motif), have_was = 1;
            if (due & 1u << X_BASS) {
                uint32_t old = bass_pat;
                for (k = 0; k < 8u && bass_pat == old; k++)
                    bass_pat = BASS_PAT[style][rnd(&g_rand) % NBASS];
            }
            if (due & 1u << X_MOTIF)
                new_motif();
            if (due & 1u << X_HATS)
                hat_mask = hat_alt = (rnd(&g_rand) & 0xFFFFu) | 0x1111u;
        }
    }
    if (edit[0]) {
        bass_pat = BASS_PAT[style][(edit[0] - 1u) % NBASS];
        stab_pat = STAB_PAT[(edit[0] - 1u) % 6u];
        kit = (edit[0] - 1u) % NKIT;
    }
    if (s == 0u)
        kit_due = key_due = 0;
    uint32_t bar = step / 16u % 4u, kick = bass_pat;
    if (bar == 1u)
        kick ^= 1u << 14;
    else if (bar == 2u)
        kick = (kick & 0x00FFu) | (BASS_PAT[style][(kit + 5u) % NBASS] & 0xFF00u);
    else if (bar == 3u)
        kick |= 1u << 10 | 1u << 14;
    if (density(kick >> s & 1u, s, D_KICK, 6u)) {
        HIT(n_kick);
        gen_off(T_BASS);
        gen_on(T_BASS, degree(g_root + (s > 9u && rnd(&g_rand) % 3u == 0u ? 7u : 0u), 29u));
    }
    gen_off(T_DRONE);
    uint32_t stabs = stab_pat;
    if (bar >= 2u)
        stabs = ((stab_pat << 2 | stab_pat >> 14) & 0xFFFFu) | (bar == 3u ? stab_pat : 0u);
    if (stabs >> s & 1u && !(vd[0].gate && !vd[0].gen)) {
        const volatile int8_t *a = tk[T_DRONE][PG_ARP - 1];
        uint32_t deg = 0;
        if (a[0]) {
            static const uint8_t TONE[3] = {0, 2, 4};
            uint32_t len = 3u * (1u + (uint32_t)a[2] / 34u), every = a[1] < 34 ? 4u : a[1] > 66 ? 1u : 2u;
            if (stab_hits++ % every == 0u)
                walk(&stab_pos, &stab_dir, len, (uint32_t)a[3]);
            if (stab_pos >= len)
                stab_pos = 0;
            deg = TONE[stab_pos % 3u] + 7u * (stab_pos / 3u);
        }
        gen_on(T_DRONE, degree(g_root + deg, g_root > 4u ? 29u : 41u));
    }
    {
        uint32_t at = step % 64u, bar0 = at - s;
        int32_t m = motif[at];
        uint32_t up = 0, v = x_held & 1u << X_STUTTER ? V_STUTTER : x_held & 1u << X_SCATTER ? V_SCATTER
                             : x_held & 1u << X_OCTAVES ? V_OCTAVE : var;
        if (v == V_STUTTER) {
            for (k = 0; k < 15u && motif[bar0 + k] < 0; k++)
                ;
            m = motif[bar0 + k] < 0 ? 0 : motif[bar0 + k];
        } else if (v == V_REVERSE) {
            m = motif[bar0 + 15u - s];
        } else if (v == V_HALF) {
            m = s % 2u ? -1 : motif[step / 2u % 64u];
        } else if (v == V_OCTAVE) {
            up = rnd(&g_rand) % 2u ? 7u : 14u;
        } else if (v == V_SCATTER) {
            m = rnd(&g_rand) % 2u ? (int32_t)(MOTIF[rnd(&g_rand) % 4u] + 7u * (rnd(&g_rand) % 2u)) : -1;
        }
        if (v || m >= 0 || !pre[T_BELL].lead || s % 8u == 7u)
            gen_off(T_BELL);
        if (m >= 0)
            gen_on(T_BELL, degree(g_root + (uint32_t)m + up, 53u));
    }
    if (step % 64u >= 56u) {
        if (s % 4u == 0u) {
            hat_every = !D_HAT ? 0u : step % 64u >= 60u ? step_len / 3u : step_len / 2u;
            hat_left = 0;
        }
        if ((step % 64u == 62u || step % 64u == 63u) && D_CLAP)
            clap_env = 0.7f;
    } else {
        if (s == 0u) {
            hat_mask = hat_alt ? hat_alt : KIT[style][kit].hats;
            if (!hat_alt && bar == 2u)
                hat_mask = (hat_mask & 0x00FFu) | (KIT[style][(kit + 1u) % NKIT].hats & 0xFF00u);
            else if (!hat_alt && bar == 3u && hat_mask)
                hat_mask |= 0x5000u;
            if (hat_mask && step % 64u && edit[3])
                hat_mask ^= 1u << (1u + rnd(&g_rand) % 15u);
            ghost = rnd(&g_rand) % 3u ? 16u : (rnd(&g_rand) % 2u ? 3u : 14u);
        }
        if (s % 4u == 0u) {
            uint32_t r = rnd(&g_rand) % 10u, d = (uint32_t)tk[T_DRUMS][PG_ARP - 1][1];
            hat_every = !D_HAT ? 0u : r < KIT[style][kit].rolls * d / 50u + (d > 50u ? (d - 50u) / 10u : 0u) ? (r % 2u ? step_len * 2u / 3u : step_len / 2u)
                        : hat_mask ? 0u : step_len * 4u / 3u;
            hat_left = 0;
        }
        if (!hat_every && density(hat_mask >> s & 1u, s, D_HAT, 16u)) {
            hat_env = !(hat_mask >> s & 1u) ? 0.5f : s % 4u ? 0.7f : 1.0f;
            HIT(n_hat);
        }
        if (s == ghost && D_CLAP)
            clap_env = 0.3f;
    }
    {
        uint32_t c = KIT[style][kit].clap >> s & 1u;
        if (density(c || (bar == 3u && s == 14u), s, D_CLAP, 6u)) {
            clap_env = c ? s == 8u && !style ? 1.0f : style && (s == 4u || s == 12u) ? 1.0f : 0.45f : 0.35f;
            HIT(n_clap);
        }
        if (density(s == KIT[style][kit].open || (bar == 2u && s == 14u), (s + 2u) % 16u, D_OPEN, 4u)) {
            open_env = 1.0f;
            HIT(n_open);
        }
    }
}

static uint32_t noise = 0x2F6Eu;
static float hat_lp, hat_top, clap_lp, clap_hp, beat_gain;
static void render_beat(float *out, uint32_t n)
{
    float cdec = KIT[style][kit].cdec, hdec = KIT[style][kit].hdec, odec = 1.0f - 0.00012f;
    float hats = (float)pre[T_DRUMS].p[2] * 0.013f, claps = (float)pre[T_DRUMS].p[3] * 0.013f;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x = (float)(int32_t)rnd(&noise) * (1.0f / 2147483648.0f);
        if (hat_every && !hat_left--) {
            hat_left = hat_every - 1u;
            hat_env = 1.0f;
        }
        if (stut_every && !stut_left--) {
            stut_left = stut_every - 1u;
            hat_env = 1.0f;
            clap_env = fm_maxf(clap_env, 0.5f);
        }
        hat_lp += 0.35f * (x - hat_lp);
        hat_top += 0.4f * (x - hat_lp - hat_top);
        clap_lp += 0.13f * (x - clap_lp);
        clap_hp += 0.04f * (clap_lp - clap_hp);
        beat_gain += ((float)beat - beat_gain) * 0.005f;
        out[i] = (hat_top * (hat_env * 0.22f + open_env * 0.13f) * hats + (clap_lp - clap_hp) * clap_env * 0.9f * claps) * beat_gain;
        hat_env *= hdec;
        clap_env *= cdec;
        open_env *= odec;
    }
}

static float saw(float *p, float inc)
{
    float t = *p, s = 2.0f * t - 1.0f;
    if (t < inc) {
        float x = t / inc;
        s -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - inc) {
        float x = (t - 1.0f) / inc;
        s -= x * x + x + x + 1.0f;
    }
    t += inc;
    *p = t >= 1.0f ? t - 1.0f : t;
    return s;
}
static float soft(float x)
{
    x = fm_clampf(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}
static float note_inc(float note, float rate) { return 440.0f * fm_exp2f((note - 69.0f) / 12.0f) / rate; }

static void render_bass(float *out, uint32_t n)
{
    voice_t *v = vb;
    const preset_t *p = &pre[T_BASS];
    float inc, cut, res, g, am = env_att(T_BASS), rm = env_rel(T_BASS), dm = env_mul(T_BASS, 2), sus = env_sus(T_BASS);
    uint32_t i;
    bass_pitch += ((float)v->note - bass_pitch) * 0.12f;
    inc = note_inc(bass_pitch, SR) * (1.0f + 3.0f * bass_kick) * lfo_p[T_BASS];
    bass_kick *= 1.0f - 0.38f;
    res = (float)p->p[P_COL] * 0.035f;
    cut = 30.0f * fm_exp2f((float)p->p[P_CUT] * 0.08f);
    cut = fm_minf(cut * fm_exp2f((float)p->p[P_TIME] * 0.05f * bass_fenv) * lfo_m[T_BASS], 14000.0f);
    g = 1.0f - fm_expf(-6.2831853f * cut / SR);
    for (i = 0; i < n; i++) {
        float x;
        if (v->attacking && v->gate) {
            v->env += (1.2f - v->env) * 0.01f * am;
            if (v->env >= 1.0f)
                v->env = 1.0f, v->attacking = 0;
        } else {
            v->env += ((v->gate ? sus : 0.0f) - v->env) * (v->gate ? 0.0001f * dm : 0.0015f * rm);
        }
        bass_fenv *= 0.99985f;
        x = (saw(&v->ph1, inc) + saw(&v->ph2, inc * 1.0053f)) * 0.45f;
        v->z1 += inc * 0.5f;
        if (v->z1 >= 1.0f)
            v->z1 -= 1.0f;
        x += fm_sinf(v->z1 * 6.2831853f) * 0.35f;
        x = soft(x - res * (bass_lad[3] - 0.5f * x));
        bass_lad[0] += g * (x - bass_lad[0]);
        bass_lad[1] += g * (bass_lad[0] - bass_lad[1]);
        bass_lad[2] += g * (bass_lad[1] - bass_lad[2]);
        bass_lad[3] += g * (bass_lad[2] - bass_lad[3]);
        out[i] = soft(bass_lad[3] * v->env * 2.2f) * 0.55f;
    }
    v->on = v->gate || v->env > 0.001f;
}

static float pad_buf[2][HALF], pad_lfo, wow = 1.0f, wow_ph;
static void pad_job(uint32_t arg)
{
    const preset_t *p = &pre[T_PAD];
    float det = 1.0f + (float)p->p[P_COL] * 0.00016f;
    float att = 0.002f / (1.0f + (float)p->p[P_TIME] * 0.6f) * env_att(T_PAD);
    float relk = 0.00015f * env_rel(T_PAD), dk = 0.00005f * env_mul(T_PAD, 2), sus = env_sus(T_PAD);
    float cut;
    uint32_t i, k;
    (void)arg;
    pad_lfo += p->lfo * (float)HALF / 22050.0f;
    if (pad_lfo >= 1.0f)
        pad_lfo -= 1.0f;
    cut = 55.0f * fm_exp2f((float)p->p[P_CUT] * 0.05f + 0.5f * fm_sinf(pad_lfo * 6.2831853f));
    for (i = 0; i < HALF; i++)
        pad_buf[0][i] = pad_buf[1][i] = 0.0f;
    for (k = 0; k < NV[T_PAD]; k++) {
        voice_t *v = &vp[k];
        float inc, f;
        if (!v->on)
            continue;
        inc = note_inc((float)v->note, 22050.0f) * wow * lfo_p[T_PAD];

        f = 2.0f * fm_sinf(3.1415927f * fm_minf(cut * fm_exp2f(1.6f * v->env) * lfo_m[T_PAD], 3000.0f) / 22050.0f);
        for (i = 0; i < HALF; i++) {
            float mid = saw(&v->ph1, inc);
            float l = mid + 0.8f * saw(&v->ph2, inc * det), r = mid + 0.8f * saw(&v->ph3, inc / det);
            if (v->attacking && v->gate) {
                v->env += (1.0f - v->env) * att;
                if (v->env > 0.98f)
                    v->attacking = 0;
            } else {
                v->env += ((v->gate ? sus : 0.0f) - v->env) * (v->gate ? dk : relk);
            }
            v->z1 += f * v->z2;
            v->z2 += f * (l - v->z1 - 0.75f * v->z2);
            v->z3 += f * v->z4;
            v->z4 += f * (r - v->z3 - 0.75f * v->z4);
            pad_buf[0][i] += v->z1 * v->env * 0.13f;
            pad_buf[1][i] += v->z3 * v->env * 0.13f;
        }
        v->on = v->gate || v->env > 0.001f;
    }
}

#define SPRS 40u
static float drone_buf[HALF], spr_buf[2][HALF];
static float dph3, dlfo1, dlfo2, dlp, dbp, dhp;
static float sprd[2][1024] PLAT_POOL, spra[2][SPRS], sprlp[2], sprhp[2];
static const uint16_t SPRL[2] = {811, 953};
static uint32_t sprw[2];

static void drone_job(void)
{
    const preset_t *p = &pre[T_DRONE];
    voice_t *v = vd;
    float move = (float)p->p[P_COL] * 0.01f, amount = (float)p->p[P_TIME] * 0.01f;
    float inc, third, cut, f, am = 0.02f * env_att(T_DRONE), rm = 0.0008f * env_rel(T_DRONE);
    float dk = 0.0006f * env_mul(T_DRONE, 2), sus = env_sus(T_DRONE);
    uint32_t i, s, k;
    inc = note_inc((float)v->note, 22050.0f) * wow * lfo_p[T_DRONE];
    {
        uint32_t m = snap_mask(), pc = (uint32_t)((int32_t)v->note - 29 - key_off() + 120) % 12u, up = 0, found = 0;
        while (found < 2u)
            found += m >> (pc + ++up) % 12u & 1u;
        third = inc * fm_exp2f((float)up / 12.0f);
    }
    dlfo1 += 0.9f * (float)HALF / 22050.0f;
    dlfo2 += 2.3f * (float)HALF / 22050.0f;
    dlfo1 -= fm_floorf(dlfo1);
    dlfo2 -= fm_floorf(dlfo2);
    cut = 110.0f * fm_exp2f((float)p->p[P_CUT] * 0.045f + 2.5f * v->env +
                           move * (1.2f * fm_sinf(dlfo1 * 6.2831853f) + 0.7f * fm_sinf(dlfo2 * 6.2831853f))) * lfo_m[T_DRONE];
    f = 2.0f * fm_sinf(3.1415927f * fm_minf(cut, 4000.0f) / 22050.0f);
    for (i = 0; i < HALF; i++) {
        float x = 0.0f;
        if (v->on) {
            x = saw(&v->ph1, inc * 0.994f) + saw(&v->ph2, inc * 1.006f) + 0.6f * saw(&v->ph3, third) +
                0.5f * saw(&dph3, inc * 1.498f);
            x = soft(x * 0.6f);
            if (v->attacking && v->gate) {
                v->env += am;
                if (v->env >= 1.0f)
                    v->env = 1.0f, v->attacking = 0;
            } else {
                v->env += ((v->gate ? sus : 0.0f) - v->env) * (v->gate ? dk : rm);
            }
        }
        dlp += f * dbp;
        dbp += f * (x * v->env - dlp - 0.5f * dbp);
        dhp += 0.031f * (dlp - dhp);
        drone_buf[i] = (dlp - dhp) * 0.2f;
    }
    if (v->on)
        v->on = v->gate || v->env > 0.001f;
    for (s = 0; s < 2u; s++)
        for (i = 0; i < HALF; i++) {
            float y = sprd[s][sprw[s]], x;
            sprlp[s] += 0.45f * (y - sprlp[s]);
            sprhp[s] += 0.02f * (sprlp[s] - sprhp[s]);
            x = drone_buf[i] * amount * 0.35f + (sprlp[s] - sprhp[s]) * 0.72f;
            for (k = 0; k < SPRS; k++) {
                float o = -0.62f * x + spra[s][k];
                spra[s][k] = x + 0.62f * o;
                x = o;
            }
            sprd[s][sprw[s]] = x;
            if (++sprw[s] >= SPRL[s])
                sprw[s] = 0;
            spr_buf[s][i] = y;
        }
}
static void job2(uint32_t arg)
{
    pad_job(arg);
    drone_job();
}

static float vib_ph;
static void render_lead(float *out, uint32_t n)
{
    const preset_t *p = &pre[T_BELL];
    float det = 1.002f + (float)p->p[P_COL] * 0.0001f;
    float rel = 1.0f - env_rel(T_BELL) / (SR * (0.1f + (float)p->p[P_TIME] * 0.012f));
    float am = 0.004f * env_att(T_BELL), dk = 0.0001f * env_mul(T_BELL, 2), sus = env_sus(T_BELL);
    uint32_t i, k;
    vib_ph += 5.5f * (float)n / SR;
    vib_ph -= fm_floorf(vib_ph);
    for (i = 0; i < n; i++)
        out[i] = 0.0f;
    for (k = 0; k < NV[T_BELL]; k++) {
        voice_t *v = &vl[k];
        float inc, f;
        if (!v->on)
            continue;
        v->pitch += ((float)v->note - v->pitch) * 0.09f;
        v->menv *= 0.975f;
        inc = note_inc(v->pitch + 0.18f * (1.0f - v->menv) * fm_sinf(vib_ph * 6.2831853f), SR) * wow * lfo_p[T_BELL];
        f = 2.0f * fm_sinf(3.1415927f * fm_minf(140.0f * fm_exp2f((float)p->p[P_CUT] * 0.06f + 1.4f * v->menv) * lfo_m[T_BELL], 5000.0f) / SR);
        for (i = 0; i < n; i++) {
            float x = soft((saw(&v->ph1, inc) + saw(&v->ph2, inc * det)) * 0.9f);
            if (v->attacking) {
                v->env += am;
                if (v->env >= 1.0f)
                    v->env = 1.0f, v->attacking = 0;
            } else if (v->gate) {
                v->env += (sus - v->env) * dk;
            } else {
                v->env *= rel;
            }
            v->z1 += f * v->z2;
            v->z2 += f * (x - v->z1 - 0.6f * v->z2);
            out[i] += v->z1 * v->env * 0.24f;
        }
        v->on = v->gate || v->env > 0.001f;
    }
}

static void render_bells(float *out, uint32_t n)
{
    const preset_t *p = &pre[T_BELL];
    float depth = fm_minf((float)p->p[P_CUT] * 0.0045f * lfo_m[T_BELL], 1.0f);
    float am = 0.02f * env_att(T_BELL), rm = 1.0f - 0.0004f * env_rel(T_BELL);
    float ratio = p->p[P_COL] > 50 ? p->ratio * 1.414f : p->ratio;
    float dec = 1.0f - env_mul(T_BELL, 2) / (SR * (0.15f + (float)p->p[P_TIME] * 0.025f));
    float floor = fm_maxf(env_sus(T_BELL) - 0.8f, 0.0f) * 4.0f;
    uint32_t i, k;
    for (i = 0; i < n; i++)
        out[i] = 0.0f;
    for (k = 0; k < NV[T_BELL]; k++) {
        voice_t *v = &vl[k];
        float inc;
        if (!v->on)
            continue;
        inc = note_inc((float)v->note, SR) * wow * lfo_p[T_BELL];
        for (i = 0; i < n; i++) {
            float m;
            if (v->attacking) {
                v->env += am;
                if (v->env >= 1.0f)
                    v->env = 1.0f, v->attacking = 0;
            } else {
                v->env *= v->gate ? dec : rm;
                if (v->gate && v->env < floor)
                    v->env = floor;
            }
            v->menv *= 0.9998f;
            v->ph2 += inc * ratio;
            v->ph2 -= fm_floorf(v->ph2);
            m = fm_sinf(v->ph2 * 6.2831853f) * depth * v->menv;
            v->ph1 += inc;
            v->ph1 -= fm_floorf(v->ph1);
            out[i] += fm_sinf((v->ph1 + m) * 6.2831853f) * v->env * 0.3f;
        }
        v->on = v->env > 0.001f;
    }
}

#define DLY 14175u
static float dly[2][DLY] PLAT_POOL;
static float comb[4][1640] PLAT_POOL, ap[4][600] PLAT_POOL;
static const uint16_t CL[4] = {1557, 1617, 1491, 1422}, AL[4] = {556, 441, 579, 464};
static uint32_t dw, cw[4], aw[4];
static float clp[4], echo_lp;

static float allpass(uint32_t k, float x)
{
    float d = ap[k][aw[k]], y = d - x;
    ap[k][aw[k]] = x + d * 0.5f;
    if (++aw[k] >= AL[k])
        aw[k] = 0;
    return y;
}
static void sends(float xd, float xr, float *l, float *r)
{
    float dl = dly[0][dw], dr = dly[1][dw], a, b, hall = 0.0f;
    uint32_t k, i0;
    echo_lp += 0.25f * (dr - echo_lp);
    dly[0][dw] = xd + echo_lp * 0.45f;
    dly[1][dw] = dl * 0.9f;
    for (k = 3u; k > 1u && k * step_len > DLY; k--)
        ;
    if (++dw >= (k * step_len > DLY ? DLY : k * step_len))
        dw = 0;
    for (k = 0; k < 4u; k++) {
        i0 = cw[k];
        a = comb[k][i0];
        clp[k] += 0.22f * (a - clp[k]);
        comb[k][i0] = xr * 0.22f + clp[k] * 0.885f;
        cw[k] = i0 + 1u >= CL[k] ? 0u : i0 + 1u;
        hall += a;
    }
    a = allpass(1, allpass(0, hall));
    b = allpass(3, allpass(2, hall));
    *l += dl + a * 0.6f;
    *r += dr + b * 0.6f;
}

static volatile uint32_t load_avg, load_peak, late, two_cores;
static float tone_l, tone_r;
#ifdef PLAT_HOST
static float drive;
#endif
static volatile int32_t vol[NT] = {80, 80, 80, 80, 80};
static float drum_lp;

typedef struct {
    float drv, step, rate, held, at;
} dirt_t;
static dirt_t dirt[6];
static void dirt_set(dirt_t *d, int32_t drive_knob, int32_t crush_knob)
{
    float c = (float)crush_knob * 0.01f;
    d->drv = (float)drive_knob * 0.01f;
    d->step = fm_exp2f(3.0f + 9.0f * (1.0f - c));
    d->rate = 1.0f - 0.88f * c;
}
static float dirty(dirt_t *d, float x)
{
    if (d->drv > 0.0f)
        x += d->drv * (soft(x * (1.0f + 7.0f * d->drv) * 1.5f) * 0.55f - x);
    if (d->rate < 1.0f) {
        d->at += d->rate;
        if (d->at >= 1.0f) {
            d->at -= 1.0f;
            d->held = fm_floorf(x * d->step + 0.5f) / d->step;
        }
        x = d->held;
    }
    return x;
}
static float duck = 1.0f, gain_now, drone_last, spr_last[2], pad_last[2], out_bass[APP_BLOCK], out_bell[APP_BLOCK], out_beat[APP_BLOCK];

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t t0 = plat_ticks24(), i, pct;
    float gain = (float)master_q12 / 4096.0f * 8000000.0f;
    float sp[NT], mv[NT], dg, sd[NT], sr_[NT], bd[NT], br[NT], pump;
    int on2;
    events_in();
    fx_run(n);
    plat_usb_audio_full(plat_usb_audio_rec() ? 2 : 0);
    if (host_left) {
        host_left = host_left > n ? host_left - n : 0u;
        if (!host_left)
            key_due = 1;
    }
    generate(n);
    arp_run(n);
    wow_ph += 0.6f * (float)n / SR;
    if (wow_ph >= 1.0f)
        wow_ph -= 1.0f;
    wow = 1.0f + 0.007f * fm_sinf(wow_ph * 6.2831853f);
    for (i = 0; i < NT; i++)
        sp[i] = (float)pre[i].p[P_SPACE] * 0.01f;
    for (i = 0; i < NT; i++) {
        const volatile int8_t *f = tk[i][PG_FX - 1], *o = tk[i][PG_LFO - 1];
        lfo_ph[i] += 0.1f * fm_exp2f((float)o[0] * 0.07f) * (float)n / SR;
        if (lfo_ph[i] >= 1.0f) {
            lfo_ph[i] -= fm_floorf(lfo_ph[i]);
            lfo_hold[i] = (float)(rnd(&lfo_rand) % 201u) * 0.01f - 1.0f;
        }
        {
            float ph = lfo_ph[i], d = (float)o[1] * 0.01f;
            float w = o[2] == 1 ? 4.0f * fm_fabsf(ph - 0.5f) - 1.0f : o[2] == 2 ? (ph < 0.5f ? 1.0f : -1.0f)
                      : o[2] == 3 ? lfo_hold[i] : fm_sinf(ph * 6.2831853f);
            lfo_m[i] = o[3] == 0 ? fm_exp2f(d * 2.0f * w) : 1.0f;
            lfo_a[i] = o[3] == 1 ? 1.0f - d * (0.5f - 0.5f * w) : 1.0f;
            lfo_p[i] = o[3] == 2 ? fm_exp2f(d * w * (1.0f / 6.0f)) : 1.0f;
        }
        if (i == T_DRUMS && o[3] == 0)
            lfo_m[i] = fm_exp2f((float)o[1] * 0.03f * (((o[2] == 1 ? 4.0f * fm_fabsf(lfo_ph[i] - 0.5f) - 1.0f : o[2] == 2 ? (lfo_ph[i] < 0.5f ? 1.0f : -1.0f)
                          : o[2] == 3 ? lfo_hold[i] : fm_sinf(lfo_ph[i] * 6.2831853f))) - 1.0f));
        mv[i] = (float)vol[i] * 0.0125f * lfo_a[i];

        sd[i] = sp[i] * pre[i].dly * (float)f[2] * 0.02f;
        sr_[i] = sp[i] * pre[i].rev * (float)f[3] * 0.02f;
        bd[i] = f[2] > 50 ? (float)(f[2] - 50) * 0.006f : 0.0f;
        br[i] = f[3] > 50 ? (float)(f[3] - 50) * 0.006f : 0.0f;
        sd[i] += bd[i];
        sr_[i] += br[i];
    }
    pump = (float)tk[T_DRUMS][PG_FX - 1][2] * 0.0085f;
    if (var == V_THROW)
        sd[T_BELL] += 0.6f;
    dg = 1.0f - fm_expf(-6.2831853f *
                        fm_minf(200.0f * fm_exp2f((float)pre[T_DRUMS].p[1] * 0.065f) * lfo_m[T_DRUMS], 18000.0f) / SR);
    dirt_set(&dirt[0], tk[T_BASS][0][0], tk[T_BASS][0][1]);
    dirt_set(&dirt[1], tk[T_PAD][0][0], tk[T_PAD][0][1]);
    dirt_set(&dirt[2], tk[T_PAD][0][0], tk[T_PAD][0][1]);
    dirt_set(&dirt[3], tk[T_BELL][0][0], tk[T_BELL][0][1]);
    dirt_set(&dirt[4], tk[T_DRONE][0][0], tk[T_DRONE][0][1]);
    dirt_set(&dirt[5], tk[T_DRUMS][0][0], tk[T_DRUMS][0][1]);
    on2 = two_cores && plat_cpu2_run(job2, 0);
    render_bass(out_bass, n);
    if (pre[T_BELL].lead)
        render_lead(out_bell, n);
    else
        render_bells(out_bell, n);
    render_beat(out_beat, n);
    if (!on2 || plat_cpu2_wait() != 0)
        job2(0);
    for (i = 0; i < n; i++) {
        float nl = pad_buf[0][i / 2u], nr = pad_buf[1][i / 2u];
        float pl = dirty(&dirt[1], i & 1u ? nl : 0.5f * (pad_last[0] + nl)) * mv[T_PAD];
        float pr = dirty(&dirt[2], i & 1u ? nr : 0.5f * (pad_last[1] + nr)) * mv[T_PAD];
        float pad = 0.5f * (pl + pr);
        float bs = dirty(&dirt[0], out_bass[i]) * 0.8f * mv[T_BASS], be = dirty(&dirt[3], out_bell[i]) * 0.7f * mv[T_BELL], l, r;
        float dn = drone_buf[i / 2u], sl = spr_buf[0][i / 2u], sr = spr_buf[1][i / 2u];
        float dr = i & 1u ? dn : 0.5f * (drone_last + dn);
        float wl = i & 1u ? sl : 0.5f * (spr_last[0] + sl), wr = i & 1u ? sr : 0.5f * (spr_last[1] + sr);
        float drum;
        if (i & 1u)
            pad_last[0] = nl, pad_last[1] = nr, drone_last = dn, spr_last[0] = sl, spr_last[1] = sr;
        dr = dirty(&dirt[4], dr) * mv[T_DRONE], wl *= mv[T_DRONE], wr *= mv[T_DRONE];
        drum = dirty(&dirt[5], out_beat[i]) * (1.0f - pump * pump_env);
        pump_env *= 0.9998f;
        drum_lp += dg * (drum * mv[T_DRUMS] - drum_lp);
        drum = drum_lp;
        duck += (1.0f - 0.45f * bass_fenv - duck) * 0.004f;
        dr *= duck, wl *= duck, wr *= duck;
        l = bs + pl + be * 0.9f + drum + dr + wl * 0.9f;
        r = bs + pr + be * 1.1f + drum + dr + wr * 0.9f;
        sends(bs * sd[0] + pad * sd[1] + be * sd[2] + dr * sd[3], bs * sr_[0] + pad * sr_[1] + be * sr_[2] + dr * sr_[3], &l, &r);
        gain_now += (gain - gain_now) * 0.004f;
#ifdef PLAT_HOST
        drive = fm_maxf(drive, fm_maxf(fm_fabsf(l), fm_fabsf(r)) * 0.51f);
#endif
        tone_l += 0.32f * (soft(l * 0.51f) - tone_l);
        tone_r += 0.32f * (soft(r * 0.51f) - tone_r);
        lr[2 * i] = (int32_t)(tone_l * gain_now);
        lr[2 * i + 1] = (int32_t)(tone_r * gain_now);
    }
    pct = (plat_ticks24() - t0) / PLAT_TICKS_PER_US * 100u / (n * 1000000u / 44100u);
    load_avg = (load_avg * 31u + pct * 16u) / 32u;
    if (pct > load_peak)
        load_peak = pct;
    if (pct >= 100u)
        late++;
}

void app_panic(void)
{
    uint32_t t, i;
    playing = hat_every = 0;
    hat_env = clap_env = open_env = 0.0f;
    q_r = q_w;
    __builtin_memset((void *)held, 0, sizeof held);
    for (t = 0; t < NT; t++)
        for (i = 0; i < NV[t]; i++)
            VOICES[t][i].on = VOICES[t][i].gate = 0, VOICES[t][i].env = 0.0f;
}

#define SAVE_MAGIC 0x37534D46u
#define SAVE_MAGIC6 0x36534D46u
#define SAVE_MAGIC5 0x35534D46u
#define SAVE_MAGIC4 0x34534D46u
#define SAVE_MAGIC3 0x33534D46u
#define SAVE_MAGIC2 0x32534D46u
#define BANK_MAGIC 0x31424D46u
#define NSLOT 10u
typedef struct {
    uint32_t magic, beat, bpm;
    int32_t vol[NT];
    preset_t pre[NT];
    uint32_t key, scale, snap;
    int8_t tk[NT][NPG][4];
} save_t;
static struct {
    uint32_t magic, last;
    save_t slot[NSLOT];
} bank;
_Static_assert(sizeof bank <= PLAT_STORE_MAX, "ten slots fit one store object");
static uint32_t slot;
static uint32_t saved_ok;

static void save_slot(void)
{
    save_t *s = &bank.slot[slot];
    uint32_t i;
    s->magic = SAVE_MAGIC;
    s->beat = beat;
    s->bpm = bpm;
    for (i = 0; i < NT; i++)
        s->vol[i] = vol[i];
    for (i = 0; i < NT; i++)
        s->pre[i] = pre[i];
    s->key = key_idx;
    s->scale = scale_idx;
    s->snap = (snap != 0) | (uint32_t)edit[0] << 8 | (uint32_t)edit[1] << 16 | (uint32_t)(edit[3] + 1u) << 24;
    __builtin_memcpy(s->tk, (const void *)tk, sizeof tk);
    bank.magic = BANK_MAGIC;
    bank.last = slot;
    saved_ok = plat_store_save(OBJ_SETTINGS, &bank, sizeof bank) == 0;
}

static int load_slot(void)
{
    const save_t *s = &bank.slot[slot];
    uint32_t i, k;
    if (s->magic != SAVE_MAGIC && s->magic != SAVE_MAGIC6 && s->magic != SAVE_MAGIC5 && s->magic != SAVE_MAGIC4 && s->magic != SAVE_MAGIC3 && s->magic != SAVE_MAGIC2)
        return 0;
    if (s->magic != SAVE_MAGIC2) {
        key_idx = s->key % 12u;
        scale_idx = s->scale % NSCALE;
        snap = s->snap & 1u;
    }
    edit[0] = (uint8_t)((s->snap >> 8 & 255u) % 13u);
    edit[1] = (uint8_t)((s->snap >> 16 & 255u) % 6u);
    edit[3] = (uint8_t)(s->snap >> 24 && s->snap >> 24 <= 101u ? (s->snap >> 24) - 1u : 50u);
    beat = s->beat != 0;
    bpm = s->bpm < 60u ? 60u : s->bpm > 200u ? 200u : s->bpm;
    for (i = 0; i < NT; i++)
        vol[i] = s->vol[i] < 0 ? 0 : s->vol[i] > 100 ? 100 : s->vol[i];
    for (i = 0; i < NT; i++) {
        pre[i] = s->pre[i];
        for (k = 0; k < NP; k++)
            pre[i].p[k] = pre[i].p[k] < 0 ? 0 : pre[i].p[k] > 100 ? 100 : pre[i].p[k];
    }
    for (i = 0; i < NT; i++) {
        tk_defaults(i);
        if (s->magic != SAVE_MAGIC3 && s->magic != SAVE_MAGIC2)
            for (k = 0; k < NPG * 4u; k++) {
                int32_t v = (&s->tk[i][0][0])[k];
                (&tk[i][0][0])[k] = (int8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
            }
        if (s->magic != SAVE_MAGIC && s->magic != SAVE_MAGIC6) {
            if (i == T_DRUMS) {
                tk[i][PG_ENV - 1][2] = tk[i][PG_ENV - 1][3] = tk[i][PG_ENV - 1][1];
                tk[i][PG_ENV - 1][0] = 50;
                tk[i][PG_FX - 1][2] = tk[i][PG_FX - 1][3] = 0;
                tk[i][PG_ARP - 1][0] = 50, tk[i][PG_ARP - 1][1] = 50, tk[i][PG_ARP - 1][2] = tk[i][PG_ARP - 1][3] = 0;
            } else {
                tk[i][PG_ENV - 1][2] = 50, tk[i][PG_ENV - 1][3] = SUS0[i];
                tk[i][PG_LFO - 1][2] = tk[i][PG_LFO - 1][3] = tk[i][PG_ARP - 1][3] = 0;
            }
        }
    }
    if (s->magic != SAVE_MAGIC && s->magic != SAVE_MAGIC6 && s->magic != SAVE_MAGIC5) {
        tk[T_DRUMS][0][0] = (int8_t)(s->magic == SAVE_MAGIC4 ? pre[T_DRUMS].p[2] : 15);
        tk[T_DRUMS][0][1] = (int8_t)(s->magic == SAVE_MAGIC4 ? pre[T_DRUMS].p[3] : 0);
        pre[T_DRUMS].p[2] = 50, pre[T_DRUMS].p[3] = 77;
    }
    if (s->magic != SAVE_MAGIC)
        tk[T_DRUMS][PG_ENV - 1][0] = tk[T_DRUMS][PG_ENV - 1][1] = tk[T_DRUMS][PG_ENV - 1][3] = 50;
    style = pre[T_DRUMS].p[0] > 50;
    kit_due = key_due = 1;
    return 1;
}

static void load_state(void)
{
    static uint8_t raw[sizeof bank];
    int got = plat_store_load(OBJ_SETTINGS, raw, sizeof raw);
    uint32_t magic = 0;
    __builtin_memset(&bank, 0, sizeof bank);
    if (got >= 4)
        __builtin_memcpy(&magic, raw, 4);
    if (got == (int)sizeof bank && magic == BANK_MAGIC) {
        __builtin_memcpy(&bank, raw, sizeof bank);
        slot = bank.last % NSLOT;
    } else if ((got == (int)offsetof(save_t, tk) && magic == SAVE_MAGIC3) ||
               (got == (int)offsetof(save_t, key) && magic == SAVE_MAGIC2)) {
        __builtin_memcpy(&bank.slot[0], raw, (size_t)got);
        slot = 0;
    }
    load_slot();
}

void app_init(void)
{
    uint32_t t;
    beat = 1;
    bpm = 140;
    key_idx = scale_idx = snap = 0;
    for (t = 0; t < NT; t++)
        vol[t] = 80;
    for (t = 0; t < NT; t++)
        pre[t] = roll(t, 0x1F3A7u + t * 977u);
    pre[T_BELL].lead = 1;
    pre[T_DRUMS].p[0] = 0;
    pre[T_DRUMS].p[1] = 100;
    pre[T_DRUMS].p[2] = 50;
    pre[T_DRUMS].p[3] = 77;
    for (t = 0; t < NT; t++)
        tk_defaults(t);
    style = 0;
    load_state();
    two_cores = plat_cpu2_set(1) == 0;
}

static uint32_t ui_keys, ui_btn, mixer, scpage, page, last_note;

static const char *page_name(uint32_t k)
{
    static const char *const N[NPG][4] = {{"DRIVE", "CRUSH", "DELAY", "REVERB"}, {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"},
                                          {"RATE", "DEPTH", "SHAPE", "TARGET"}, {"ARP", "RATE", "OCTAVES", "ORDER"}};
    static const char *const D[NPG][4] = {{"DRIVE", "CRUSH", "PUMP", "ROLL"}, {"KICK", "CLAP", "HAT", "OPEN HAT"},
                                          {"RATE", "DEPTH", "SHAPE", "TARGET"}, {"HAT DENS", "ROLLS", "STUTTER", "SWING"}};
    static const char *const E[4] = {"PATTERN", "CHORDS", "RANDOM", "VARIATION"};
    if (page == PG_EDIT)
        return E[k];
    return (track == T_DRUMS ? D : N)[page - 1u][k];
}
static uint32_t page_idx(uint32_t k)
{
    static const uint8_t ENV_AT[4] = {0, 2, 3, 1};
    return page == PG_ENV && track != T_DRUMS ? ENV_AT[k] : k;
}
static volatile int8_t *page_knob(uint32_t k)
{
    if (page == PG_ENV && track == T_DRUMS && k == 2u)
        return &tk[T_DRUMS][PG_ARP - 1][0];
    return &tk[track][page - 1u][page_idx(k)];
}
static int32_t page_get(uint32_t k) { return page == PG_EDIT ? edit[k] : *page_knob(k); }

static uint32_t page_choices(uint32_t k)
{
    if (page == PG_LFO && k > 1u)
        return k == 2u ? 4u : track == T_DRUMS ? 2u : 3u;
    return page == PG_ARP && track != T_DRUMS ? (k == 0u ? 2u : k == 3u ? 4u : 3u) : 0u;
}
static const char *page_text(uint32_t k)
{
    static const char *const SHAPE[4] = {"SINE", "TRI", "SQUARE", "RANDOM"};
    static const char *const TARGET[3] = {"FILTER", "VOLUME", "PITCH"};
    static const char *const ORDER[4] = {"UP", "DOWN", "UP-DOWN", "RANDOM"};
    static const char *const ARP3[3][3] = {{"1/8", "1/16", "1/32"}, {"SLOW", "MID", "FAST"}, {"1", "2", "3"}};
    static const char *const PATT[13] = {"AUTO", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L"};
    static const char *const CHORD[6] = {"AUTO", "HOLD", "DARK", "EPIC", "SAD", "RISE"};
    int32_t v = page_get(k);
    uint32_t three = v < 34 ? 0u : v > 66 ? 2u : 1u;
    if (page == PG_EDIT)
        return k == 0u ? PATT[v] : k == 1u ? CHORD[v] : k == 2u ? (v ? "BACK" : "NEW") : 0;
    if (!page_choices(k))
        return 0;
    if (page == PG_LFO)
        return k == 2u ? SHAPE[v & 3] : TARGET[v % 3];
    return k == 0u ? (v ? "ON" : "OFF") : k == 3u ? ORDER[v & 3] : ARP3[k == 2u ? 2 : track == T_DRONE][three];
}
static void page_turn(uint32_t k, int32_t e)
{
    int32_t v = page_get(k), d = e > 0 ? 1 : -1, n;
    if (page == PG_EDIT) {
        if (k == 2u) {
            roll_due = e > 0 ? 1u : 2u;
            edit[2] = e < 0;
            return;
        }
        n = k == 0u ? 12 : k == 1u ? 5 : 100;
        v += k == 3u ? e * 2 : d;
        edit[k] = (uint8_t)(v < 0 ? 0 : v > n ? n : v);
        if (k == 1u)
            key_due = 1;
        return;
    }
    n = (int32_t)page_choices(k);
    if (page == PG_ARP && track != T_DRUMS && k < 3u)
        v = k == 0u ? (e > 0 ? 100 : 0) : e > 0 ? (v < 50 ? 50 : 100) : (v > 50 ? 50 : 0);
    else if (n)
        v = v + d < 0 ? 0 : v + d >= n ? n - 1 : v + d;
    else
        v = v + e * 2 < 0 ? 0 : v + e * 2 > 100 ? 100 : v + e * 2;
    *page_knob(k) = (int8_t)v;
}
static uint8_t key_note[NKEYS], key_track[NKEYS];
static int32_t octave;

static void num(uint32_t v, char *b)
{
    char t[10];
    int n = 0;
    do
        t[n++] = (char)('0' + v % 10u);
    while ((v /= 10u) && n < 9);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

#include "screen.h"

void app_say(const char *a, const char *b) { (void)a; (void)b; }

static void select_turn(int32_t e)
{
    uint32_t i;
    if (e > 0) {
        if (nhist[track] == 8u)
            for (i = 1; i < 8u; i++)
                hist[track][i - 1u] = hist[track][i];
        else
            nhist[track]++;
        hist[track][nhist[track] - 1u] = pre[track];
        seed_state ^= plat_ms();
        {
            int32_t keep = pre[track].p[0];
            pre[track] = roll(track, rnd(&seed_state));
            if (track == T_DRUMS) {
                pre[track].p[0] = keep;
                pre[track].p[2] = hist[track][nhist[track] - 1u].p[2];
                pre[track].p[3] = hist[track][nhist[track] - 1u].p[3];
            }
        }
        kit_due = 1;
    } else if (nhist[track]) {
        pre[track] = hist[track][--nhist[track]];
        kit_due = 1;
    }
}

static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), k, down = btn & ~ui_btn;
    int32_t e;
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) == (ui_keys & bit))
            continue;
        {
            static const uint8_t XKEY[8] = {0, 2, 4, 6, 7, 9, 11, 12};
            static uint8_t key_x[NKEYS];
            uint32_t i;
            if (keys & bit && btn & (1u << B_REC))
                for (i = 0; i < 8u; i++)
                    if (XKEY[i] == k)
                        key_x[k] = (uint8_t)(i + 1u);
            if (key_x[k]) {
                key_event(15u, key_x[k] - 1u, !!(keys & bit), 0u);
                if (!(keys & bit))
                    key_x[k] = 0;
                continue;
            }
        }
        if (keys & bit) {
            static const uint8_t BASE[NT] = {29, 53, 53, 41, 36};
            key_track[k] = (uint8_t)track;
            key_note[k] = (uint8_t)(BASE[track] + k + 12 * octave);
            if (snap && track != T_DRUMS)
                key_note[k] = (uint8_t)snap_note(key_note[k]);
            last_note = key_note[k];
            hit_add(k % 8u, key_note[k]);
        }
        {
            uint32_t on = !!(keys & bit);
            key_event(key_track[k], key_note[k], on, k);
            send_note(key_track[k], key_note[k], on);
        }
    }
    if (down & (1u << B_OCTDN | 1u << B_OCTUP)) {
        if (down & (1u << B_OCTDN) && octave > -1)
            octave--;
        if (down & (1u << B_OCTUP) && octave < 2)
            octave++;
    }
    if (down & (1u << B_PLAY)) {
        playing = !playing;
        say(playing ? "PLAY" : "STOP", 0);
    }
    if (down & (1u << B_GLO))
        mixer = !mixer, scpage = page = 0;
    if (down & (1u << B_SEL))
        scpage = !scpage, mixer = page = 0;
    {
        static const uint8_t PB[NPG] = {B_FX, B_ENV, B_LFO, B_ARP};
        for (k = 0; k < NPG; k++)
            if (down & (1u << PB[k]))
                page = page == k + 1u ? PG_NONE : k + 1u, mixer = scpage = 0;
    }
    if (down & (1u << B_EDIT))
        page = page == PG_EDIT ? PG_NONE : PG_EDIT, mixer = scpage = 0;
    if (down & (1u << B_SAVE)) {
        if (page == PG_SLOT) {
            save_slot(), page = PG_NONE;
            say(saved_ok ? "SAVED" : "FAILED", 0);
        } else {
            page = PG_SLOT, mixer = scpage = 0;
            show_state();
        }
    } else if (down & (1u << B_GLO)) {
        if (mixer)
            show_state();
        else
            hide();
    } else if (down & (1u << B_SEL | 1u << B_FX | 1u << B_ENV | 1u << B_LFO | 1u << B_ARP | 1u << B_EDIT)) {
        hide();
    }
    if (down & (1u << B_HOME)) {
        look = !look;
    }
    if (down & (1u << B_SEQ)) {
        beat = !beat;
        say("BEAT", beat ? "ON" : "OFF");
    }
    if (down & (1u << B_REC))
        load_peak = late = 0;
    if ((e = plat_enc(EN_ALGO)) != 0) {
        track = (uint32_t)((int32_t)track + NT + (e > 0 ? 1 : -1)) % NT;
        chan_dir = e > 0 ? 1.0f : -1.0f;
        show(V_CHAN, track);
    }
    if ((e = plat_enc(EN_SELECT)) != 0) {
        if (mixer) {
            int32_t v = vol[T_DRUMS] + e * 2;
            vol[T_DRUMS] = v < 0 ? 0 : v > 100 ? 100 : v;
            show_state();
        } else {
            int32_t v = (int32_t)bpm + e;
            bpm = (uint32_t)(v < 60 ? 60 : v > 200 ? 200 : v);
            show(V_BPM, 0);
        }
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        if (mixer) {
            int32_t v = (int32_t)bpm + e;
            bpm = (uint32_t)(v < 60 ? 60 : v > 200 ? 200 : v);
            show_state();
        } else {
            uint32_t was = pre[track].seed;
            select_turn(e);
            if (pre[track].seed != was)
                jump_to(pre[track].seed);
        }
    }
    for (k = 0; k < NP; k++)
        if ((e = plat_enc(EN_K1 + (int)k)) != 0) {
            if (page == PG_SLOT) {
                if (k == 0u)
                    slot = (slot + NSLOT + (e > 0 ? 1u : NSLOT - 1u)) % NSLOT;
                if (k == 1u && e > 0 && load_slot()) {
                    page = PG_NONE;
                    hide();
                    jump_to(pre[T_PAD].seed);
                } else {
                    show_state();
                }
                continue;
            }
            if (page) {
                if (page_name(k)) {
                    page_turn(k, e);
                    show(V_KNOB, k | track << 4 | page << 8);
                    if (page == PG_EDIT && k == 2u && e > 0)
                        jump_to(rnd(&seed_state));
                }
                continue;
            }
            if (scpage) {
                int32_t d = e > 0 ? 1 : -1;
                if (k == 0u)
                    key_idx = (uint32_t)((int32_t)key_idx + 12 + d) % 12u, key_due = 1;
                else if (k == 1u)
                    scale_idx = (uint32_t)((int32_t)scale_idx + (int32_t)NSCALE + d) % NSCALE, key_due = 1;
                else if (k == 2u)
                    snap = d > 0;
                show_state();
                continue;
            }
            int32_t v = (mixer ? vol[k] : pre[track].p[k]) + e * 2;
            v = v < 0 ? 0 : v > 100 ? 100 : v;
            if (!mixer && track == T_DRUMS && k == 0u)
                v = e > 0 ? 100 : 0;
            if (mixer) {
                vol[k] = v;
                show_state();
            } else {
                pre[track].p[k] = v;
                show(V_KNOB, k | track << 4);
            }
        }
    ui_keys = keys;
    ui_btn = btn;
    plat_glow(1);
    uint32_t lit = keys, mid = 0, low = 0;
    if (playing && step_len) {
        uint32_t into = g_t < step_len ? (step_len - g_t) * 256u / step_len : 0u;
        uint32_t ph = (g_step ? g_step - 1u : 0u) * 256u + into;
        int32_t head = (int32_t)(ph % 8192u * (NKEYS + 20u) / 8192u) - 10;
        for (k = 0; k < NKEYS; k++) {
            int32_t d = head - (int32_t)k;
            d = d < 0 ? -d : d;
            if (d < 2)
                lit |= 1u << k;
            else if (d < 5)
                mid |= 1u << k;
            else if (d < 10)
                low |= 1u << k;
        }
    }
    {
        uint32_t play = 1u << B_PLAY, b = btn | (playing ? play : 0u) | (beat ? 1u << B_SEQ : 0u) | (mixer ? 1u << B_GLO : 0u) |
                 (scpage ? 1u << B_SEL : 0u) | (page == PG_FX ? 1u << B_FX : page == PG_ENV ? 1u << B_ENV : page == PG_LFO ? 1u << B_LFO :
                 page == PG_ARP ? 1u << B_ARP : page == PG_EDIT ? 1u << B_EDIT : page == PG_SLOT ? 1u << B_SAVE : 0u);
        uint32_t dim = ((1u << NB) - 1u) & ~b;
        if (b & play)
            b = (b & ~play) | LED_PLAY_GREEN;
        else
            dim = (dim & ~play) | LED_PLAY_GREEN;
        plat_lights(b, lit, dim, low, 2);
        plat_lights_mid(0, mid);
    }
}

void app_input_only(void) { input(); }

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    screen_init();
}

void app_frame(void)
{
    uint32_t k;
    input();
    for (k = 0; k < NSTRIP; k++) {
        if (!strip)
            frame_begin();
        draw_strip();
        input();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    uint32_t t, i, v = 0;
    for (t = 0; t < NT; t++)
        for (i = 0; i < NV[t]; i++)
            v += VOICES[t][i].gate;
    if (!strcmp(what, "kicks"))
        *got = (int)n_kick, n_kick = 0;
    else if (!strcmp(what, "claps"))
        *got = (int)n_clap, n_clap = 0;
    else if (!strcmp(what, "hats"))
        *got = (int)n_hat, n_hat = 0;
    else if (!strcmp(what, "opens"))
        *got = (int)n_open, n_open = 0;
    else if (!strcmp(what, "gates"))
        *got = (int)v;
    else if (!strcmp(what, "track"))
        *got = (int)track;
    else if (!strcmp(what, "seed"))
        *got = (int)(pre[track].seed % 100000u);
    else if (!strcmp(what, "drive"))
        *got = (int)(drive * 100.0f), drive = 0.0f;
    else if (!strcmp(what, "mix"))
        *got = (int)(vol[0] + vol[1] + vol[2] + vol[3] + vol[4]);
    else if (!strcmp(what, "kit"))
        *got = (int)kit;
    else if (!strcmp(what, "key"))
        *got = (int)cur_key();
    else if (!strcmp(what, "scale"))
        *got = (int)cur_scale();
    else if (!strcmp(what, "note"))
        *got = (int)last_note;
    else if (!strcmp(what, "style"))
        *got = (int)style;
    else if (!strcmp(what, "bpm"))
        *got = (int)bpm;
    else if (!strcmp(what, "due"))
        *got = (int)kit_due;
    else if (!strcmp(what, "beat"))
        *got = (int)beat;
    else if (!strcmp(what, "page"))
        *got = (int)page;
    else if (!strcmp(what, "knobs"))
        *got = page ? page_get(0) + page_get(1) + page_get(2) + page_get(3) : -1;
    else if (!strcmp(what, "pattern"))
        *got = (int)edit[0];
    else if (!strcmp(what, "chords"))
        *got = (int)edit[1];
    else if (!strcmp(what, "variation"))
        *got = (int)edit[3];
    else if (!strcmp(what, "root"))
        *got = (int)g_root;
    else if (!strcmp(what, "var"))
        *got = (int)var;
    else if (!strcmp(what, "slot"))
        *got = (int)slot + 1;
    else if (!strcmp(what, "arps"))
        *got = (int)arp_n;
    else if (!strcmp(what, "playing"))
        *got = (int)playing;
    else if (!strcmp(what, "look"))
        *got = (int)look;
    else if (!strcmp(what, "scene"))
        *got = (int)tun.type;
    else if (!strcmp(what, "tricks"))
        *got = (int)x_held;
    else if (!strcmp(what, "struck"))
        *got = (int)struck;
    else if (!strcmp(what, "view"))
        *got = (int)view;
    else
        return 0;
    return 1;
}
#endif
