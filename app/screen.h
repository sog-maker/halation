/* SPDX-License-Identifier: MPL-2.0 */

#define STRIP_H 80u
#define NSTRIP (240u / STRIP_H)
#define JUMP_MS 1800u
#define IN_MS 300u
#define HOLD_MS 1400u
#define LIST_MS 4000u
#define TAIL_MS 1100u
#define TAP_MS 280u
#define BIG 0x80

static const uint8_t F5[68][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x08,0x2A,0x1C,0x2A,0x08},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
    {0x00,0x08,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0x41,0x22,0x14,0x08,0x00},{0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x01,0x01},{0x3E,0x41,0x41,0x51,0x32},
    {0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x04,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x7F,0x20,0x18,0x20,0x7F},
    {0x63,0x14,0x08,0x14,0x63},{0x03,0x04,0x78,0x04,0x03},{0x61,0x51,0x49,0x45,0x43},{0x00,0x00,0x7F,0x41,0x41},
    {0x02,0x04,0x08,0x10,0x20},{0x41,0x41,0x7F,0x00,0x00},{0x04,0x02,0x01,0x02,0x04},{0x40,0x40,0x40,0x40,0x40},
    {0x38,0x44,0x44,0x44,0x38},{0x44,0x28,0x10,0x28,0x44},{0x00,0x00,0x7F,0x00,0x00},{0x08,0x04,0x08,0x10,0x08}};

static void glyph5(int32_t x, int32_t y, uint32_t ch, uint16_t c)
{
    const uint8_t *g;
    int32_t i, j;
    ch = ch >= 32u && ch < 96u ? ch - 32u : ch == 'o' ? 64u : ch == 'x' ? 65u : ch == '|' ? 66u : ch == '~' ? 67u : 0u;
    g = F5[ch];
    y += cv_oy;
    if (x >= 0 && x + 5 <= (int32_t)cv_w && y >= cv_y0 && y + 7 <= cv_y1) {
        uint16_t *p = cv_px + (uint32_t)y * cv_w + (uint32_t)x, sc = swap16(c);
        for (i = 0; i < 5; i++)
            for (j = 0; j < 7; j++)
                if (g[i] >> j & 1u)
                    p[(uint32_t)j * cv_w + (uint32_t)i] = sc;
        return;
    }
    y -= cv_oy;
    for (i = 0; i < 5; i++)
        for (j = 0; j < 7; j++)
            if (g[i] >> j & 1u)
                cv_pset(x + i, y + j, c);
}

static const char B3C[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789#/%-+";
static const uint16_t B3[] = {
    025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227, 011152, 055655, 044447, 057755, 065555,
    025552, 065644, 025563, 065655, 034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247, 075557, 026227,
    071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717, 057575, 011244, 051245, 000700, 002720};
_Static_assert(sizeof B3 / sizeof B3[0] == sizeof B3C - 1, "a big glyph for every character");

static uint32_t fr_ms, strip, bars_seen, hit_seen, fps, fps_n, fps_ms;
#include "viz.h"

enum { V_OFF, V_STATE, V_KNOB, V_CHAN, V_WORD, V_BPM };

enum { M_ZOOM, M_SPIN, M_GATHER, M_ROWS };
static uint8_t ov[2][30][40];
static uint32_t view, view_arg, view_ms, echo_ms, echo_on, words_n, motion, echo_motion;
static float chan_dir = 1.0f, echo_dir = 1.0f;
static const char *word[2];

static void txt(int32_t y, const char *s)
{
    int32_t n = 0, x, i;
    while (s[n])
        n++;
    x = 20 - n / 2;
    for (i = 0; i < n; i++)
        if (x + i >= 0 && x + i < 40)
            ov[0][y][x + i] = (uint8_t)s[i];
}

static void big(int32_t y, const char *s)
{
    int32_t n = 0, x, i, r, c;
    while (s[n])
        n++;
    x = 20 - (n * 4 - 1) / 2;
    for (r = -1; r <= 5; r++)
        for (c = x - 1; c < x + n * 4; c++)
            if (y + r >= 0 && y + r < 30 && c >= 0 && c < 40 && !ov[0][y + r][c])
                ov[0][y + r][c] = ' ';
    for (i = 0; i < n; i++, x += 4) {
        uint32_t g = 0;
        while (B3C[g] && B3C[g] != s[i])
            g++;
        if (!B3C[g])
            continue;
        for (r = 0; r < 5; r++)
            for (c = 0; c < 3; c++)
                if (B3[g] >> ((4 - r) * 3 + 2 - c) & 1u && x + c >= 0 && x + c < 40)
                    ov[0][y + r][x + c] = '#' | BIG;
    }
}

static char *put(char *p, const char *s, uint32_t width)
{
    uint32_t n = 0;
    while (*s)
        *p++ = *s++, n++;
    while (n++ < width)
        *p++ = ' ';
    *p = 0;
    return p;
}

static char *bar(char *p, int32_t v, int32_t n)
{
    int32_t i, full = (v * n + 50) / 100;
    *p++ = '[';
    for (i = 0; i < n; i++)
        *p++ = i < full ? '#' : '.';
    *p++ = ']';
    *p = 0;
    return p;
}

static void percent(int32_t v, char *b)
{
    num((uint32_t)v, b);
    while (*b)
        b++;
    b[0] = '%', b[1] = 0;
}

static const char *track_name(uint32_t t) { return t == T_BELL && pre[T_BELL].lead ? "LEAD" : T_NAME[t]; }

static int32_t knob_info(uint32_t k, const char **name, char *val)
{
    static const char *const LEAD_NAME[NP] = {"CUTOFF", "DETUNE", "RELEASE", "SPACE"};
    int32_t v;
    val[0] = 0;
    if (page && page != PG_SLOT) {
        *name = page_name(k);
        if (!*name)
            return -1;
        v = page_get(k);
        if (page_text(k)) {
            put(val, page_text(k), 0);
            return -1;
        }
    } else {
        *name = track == T_BELL && pre[T_BELL].lead ? LEAD_NAME[k] : P_NAME[track][k];
        v = pre[track].p[k];
        if (track == T_DRUMS && k == 0u) {
            put(val, v > 50 ? "DNB" : "TRAP", 0);
            return -1;
        }
    }
    percent(v, val);
    return v;
}

static void item(int32_t y, const char *label, int32_t v, const char *val)
{
    char l[48], *p = put(l, label, 8);
    uint32_t n = 0;
    *p++ = ' ';
    if (v >= 0)
        p = bar(p, v, 12);
    else
        p = put(p, "", 14);
    while (val[n])
        n++;
    while (n++ < 6u)
        *p++ = ' ';
    put(p, val, 0);
    txt(y, l);
}

static void pair(int32_t y, const char *label, const char *val)
{
    char l[48];
    put(put(l, label, 8), val, 12);
    txt(y, l);
}

static void num_item(char *p, const char *label, uint32_t v)
{
    p = put(p, label, 0);
    num(v, p);
}

static void build_state(void)
{
    char l[48], val[12], *p;
    uint32_t i;
    if (mixer) {
        big(1, "MIXER");
        for (i = 0; i < NT; i++) {
            percent(vol[i], val);
            item(8 + (int32_t)i * 2, track_name(i), vol[i], val);
        }
        num(bpm, val);
        item(19, "BPM", -1, val);
        num_item(l, "CPU ", load_avg / 16u);
        for (p = l; *p; p++)
            ;
        num_item(p, "  PEAK ", load_peak);
        txt(23, l);
        num_item(l, "LATE ", late);
        for (p = l; *p; p++)
            ;
        put(p, two_cores ? "  CORES 2" : "  CORES 1", 0);
        txt(25, l);
        num_item(l, "FPS ", fps);
        txt(27, l);
    } else if (scpage) {
        big(3, "SCALE");
        pair(12, "KEY", KEY_NAME[cur_key()]);
        pair(15, "SCALE", host_left && host_scale == 4u ? "MAJ PENTA" : host_left && host_scale == 5u ? "MIN PENTA" : SCALE_NAME[cur_scale()]);
        pair(18, "KEYS", snap ? "IN SCALE" : "ALL");
        if (host_left)
            txt(22, "FROM HOST");
    } else if (page == PG_SLOT) {
        big(1, "SLOTS");
        for (i = 0; i < NSLOT; i++) {
            p = put(l, i == slot ? "> " : "  ", 0);
            num(i + 1u, val);
            p = put(p, val, 4);
            if (bank.slot[i].magic)
                num(bank.slot[i].pre[T_PAD].seed % 100000u, val);
            else
                put(val, "-", 0);
            put(p, val, 6);
            txt(8 + (int32_t)i + (i >= 5u), l);
        }
        txt(22, "SAVE: STORE  K2: LOAD");
    }
}

static void build(void)
{
    char val[12], l[48];
    const char *name;
    int32_t v;
    __builtin_memset(ov[0], 0, sizeof ov[0]);
    switch (view) {
    case V_STATE:
#ifndef APP_VIBE
        build_state();
#endif
        break;
    case V_KNOB:
        v = knob_info(view_arg & 7u, &name, val);
        if (!name)
            break;
        big(7, name);
        big(15, val);
        if (v >= 0) {
            bar(l, v, 28);
            txt(23, l);
        }
        break;
    case V_CHAN:
        big(12, track_name(track));
        break;
    case V_BPM:
        num(bpm, val);
        big(12, val);
        break;
    case V_WORD:
        big(word[1] ? 8 : 12, word[0]);
        if (word[1])
            big(16, word[1]);
        break;
    default:
        break;
    }
}

static uint32_t hold_ms(void)
{
    if (view == V_STATE)
        return LIST_MS;
    return HOLD_MS;
}

static uint32_t motion_of(void)
{
    if (view == V_CHAN)
        return M_SPIN;
    if (view == V_WORD && word[0][0] == 'S' && word[0][1] == 'T')
        return M_GATHER;
    return view == V_STATE && scpage ? M_ROWS : M_ZOOM;
}

static void hide(void)
{
    if (view == V_OFF)
        return;
    __builtin_memcpy(ov[1], ov[0], sizeof ov[0]);
    echo_ms = plat_ms();
    echo_on = 1;
    echo_motion = motion, echo_dir = chan_dir;
    view = V_OFF;
}

static void show(uint32_t v, uint32_t arg)
{
    uint32_t now = plat_ms(), age = now - view_ms;
    if (view == v && view_arg == arg && age < IN_MS + hold_ms()) {
        if (age > IN_MS)
            view_ms = now - IN_MS;
    } else {
        hide();
        view = v, view_arg = arg, view_ms = now;
        motion = motion_of();
    }
    build();
}

static void show_state(void) { show(V_STATE, track | page << 4 | mixer << 8 | scpage << 9); }

static void say(const char *a, const char *b)
{
    word[0] = a, word[1] = b;
    show(V_WORD, ++words_n);
}

static void ov_draw(uint32_t layer, float s, float ang, float side, uint16_t c, uint32_t back)
{
    float co = fm_cosf(ang), si = fm_sinf(ang);
    int32_t x, y;
    for (y = 0; y < 30; y++)
        for (x = 0; x < 40; x++) {
            uint32_t ch = ov[layer][y][x];
            float px, py;
            int32_t gx, gy;
            if (!ch || (layer && !(ch & BIG)))
                continue;
            px = (float)(x - 20) * 6.0f, py = (float)(y - 15) * 8.0f;
            gx = (int32_t)fm_floorf(20.5f + (px * co - py * si) * s / 6.0f + (y & 1 ? side : -side));
            gy = (int32_t)fm_floorf(15.5f + (px * si + py * co) * s / 8.0f);
            if (gx < 0 || gx >= 40 || gy < 0 || gy >= 30)
                continue;
            if (back)
                cv_rect(gx * 6, gy * 8, 6, 8, C_BLACK);
            if ((ch & BIG) && look)
                cv_rect(gx * 6 + 1, gy * 8 + 1, 4, 6, c);
            else
                glyph5(gx * 6, gy * 8, ch & 0x7Fu, c);
        }
}

static void overlay_strip(void)
{
    int32_t k;
    if (echo_on)
        for (k = 3; k >= 0; k--) {
            int32_t a = (int32_t)(fr_ms - echo_ms) - k * (int32_t)TAP_MS;
            float age, spin;
            if (a < 0 || a >= (int32_t)TAIL_MS)
                continue;
            age = (float)a / (float)TAIL_MS;
            spin = echo_motion == M_SPIN ? -2.0f * echo_dir * age : 0.0f;
            ov_draw(1, 1.0f - age * 0.85f, spin, 0.0f,
                    hsl(tun.hue + (float)k * 25.0f, 0.62f * (1.0f - age) * (1.0f - (float)k * 0.18f) + 0.08f), 0);
        }
    if (view) {
        float p = fm_minf(1.0f, (float)(fr_ms - view_ms) / (float)IN_MS) - 1.0f;
        float e = 1.0f + 2.7f * p * p * p + 1.7f * p * p;
        float s = motion == M_GATHER ? 3.0f - 2.0f * e : motion == M_ROWS ? 1.0f : fm_maxf(e, 0.05f);
        ov_draw(0, s, motion == M_SPIN ? (1.0f - e) * 3.1415927f * chan_dir : 0.0f,
                motion == M_ROWS ? (1.0f - e) * 40.0f : 0.0f, hsl(tun.hue, 0.92f), 1);
    }
}

static float peak_env(const voice_t *v, uint32_t n, uint32_t t)
{
    float e = 0.0f;
    uint32_t i;
    for (i = 0; i < n; i++)
        e = fm_maxf(e, v[i].env);
    return fm_clampf(e * (float)vol[t] * 0.0125f, 0.0f, 1.0f);
}

static void frame_begin(void)
{
    uint32_t now = plat_ms(), bars = playing ? g_step / 128u : 0u, t;
    float dt = fm_minf((float)(now - fr_ms) * 0.001f, 0.1f), drums = fm_maxf(hat_env, fm_maxf(clap_env, open_env));
    fr_ms = now;
    fr.t = (float)(now % 3600000u) * 0.001f;
    if (bars != bars_seen) {
        if (bars)
            viz_drift();
        bars_seen = bars;
    }
    if (hit_w - hit_seen > 8u)
        hit_seen = hit_w - 8u;
    for (; hit_seen != hit_w; hit_seen++)
        strike(hit_q[hit_seen % 8u] >> 8, hit_q[hit_seen % 8u] & 0xFFu);
    fr.warp = 0.0f;
    fr.open = 9.0f;
    if (jumping) {
        t = now - jump_ms;
        if (t >= JUMP_MS) {
            jumping = 0;
        } else {
            fr.p = (float)t / (float)JUMP_MS;
            if (jump_kind == J_WARP)
                fr.open = 1.6f * fm_fabsf(1.0f - 2.0f * fr.p);
        }
    }
    fr.bass = fm_clampf(bass_fenv * (float)vol[T_BASS] * 0.0125f, 0.0f, 1.0f);
    fr.pad = peak_env(vp, 4, T_PAD);
    fr.lead = peak_env(vl, 3, T_BELL);
    fr.drone = peak_env(vd, 1, T_DRONE);
    fr.drum = fm_clampf(drums * (float)vol[T_DRUMS] * 0.0125f, 0.0f, 1.0f);

    viz_frame(dt, playing ? (float)g_root * 55.0f + (float)(g_note[T_BASS][0] % 12u) * 14.0f
                                        : (float)(last_note % 12u) * 30.0f);
    if (echo_on && now - echo_ms >= TAIL_MS + 3u * TAP_MS)
        echo_on = 0;
    if (view) {
        build();
        if (now - view_ms > IN_MS + hold_ms())
            hide();
    }
    fr.dim = view ? 1.0f - 0.78f * fm_minf(1.0f, (float)(now - view_ms) / (float)IN_MS) : 1.0f;
}

static void draw_strip(void)
{
    int32_t top = (int32_t)(strip * STRIP_H);
    cv_begin(240, STRIP_H, C_BLACK);
    cv_oy = -top;
    scene_strip(top, (int32_t)STRIP_H);
    if (!jumping)
        stars_draw();
    overlay_strip();
    cv_blit(0, (uint32_t)top);
    strip = (strip + 1u) % NSTRIP;
    if (!strip) {
        fps_n++;
        if (fr_ms - fps_ms >= 1000u) {
            fps = fps_n * 1000u / (fr_ms - fps_ms);
            fps_n = 0, fps_ms = fr_ms;
            if (mixer)
                plat_midi_send(0x0Bu | 0xBFu << 8 | 119u << 16 | (fps > 127u ? 127u : fps) << 24, TO_USB);
        }
    }
}

static void screen_init(void)
{
    viz_init(pre[T_PAD].seed);
    hit_seen = hit_w;
    strip = 0;
    fr_ms = plat_ms();
}
