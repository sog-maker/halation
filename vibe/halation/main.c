/* SPDX-License-Identifier: MPL-2.0 */
#include <stdint.h>
#include <stddef.h>
#include "vibe.h"
#include "vibe_gfx.h"

#define PLAT_HOST
#define APP_VIBE

VIBE_PARALLEL_AUDIO;
#define APP_BARRIER() __sync_synchronize()
int strcmp(const char *a, const char *b);
#include "plat.h"
#include "app.h"

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define C_BLACK 0x0000u
static uint16_t lcd[240 * 240], cv_px[240 * 80];
static uint32_t cv_w = 240, cv_h;
static int32_t cv_oy, cv_y0, cv_y1;
static inline uint16_t swap16(uint32_t c) { return (uint16_t)c; }
static void cv_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    uint32_t i;
    cv_w = w, cv_h = h, cv_oy = 0, cv_y0 = 0, cv_y1 = (int32_t)h;
    for (i = 0; i < w * h; i++)
        cv_px[i] = bg;
}
static void cv_pset(int32_t x, int32_t y, uint16_t c)
{
    y += cv_oy;
    if (x >= 0 && x < (int32_t)cv_w && y >= cv_y0 && y < cv_y1)
        cv_px[(uint32_t)y * cv_w + (uint32_t)x] = c;
}
static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            cv_pset(x + i, y + j, c);
}
static void cv_blit(uint32_t x, uint32_t y)
{
    uint32_t i, j;
    for (j = 0; j < cv_h && y + j < 240u; j++)
        for (i = 0; i < cv_w && x + i < 240u; i++)
            lcd[(y + j) * 240u + x + i] = cv_px[j * cv_w + i];
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            lcd[j * 240u + i] = c;
}

#include "app.c"

static uint32_t frames_44k;
static uint32_t btn_bits;
static float enc_acc[NE];
static uint32_t midi_q[64];
static volatile uint32_t midi_w, midi_r;
static uint32_t pad_held, led_keys, led_mid, led_low;

uint32_t plat_ms(void) { return (uint32_t)((uint64_t)frames_44k * 1000u / 44100u); }
uint32_t plat_ticks24(void) { return plat_ms() * 24000u; }
uint32_t plat_buttons(void) { return btn_bits; }
uint32_t plat_keys(void) { return 0; }
int32_t plat_enc(int role)
{
    int32_t d = (int32_t)enc_acc[role];
    enc_acc[role] -= (float)d;
    return d;
}
void plat_usb_audio_full(int on) { (void)on; }
int plat_usb_audio_rec(void) { return 0; }
int plat_cpu2_set(int on) { (void)on; return -1; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
int plat_cpu2_wait(void) { return 0; }

static void midi_push(uint32_t status, uint32_t d1, uint32_t d2)
{
    if (midi_w - midi_r < 64u) {
        midi_q[midi_w % 64u] = status << 8 | d1 << 16 | d2 << 24;
        VIBE_RELEASE();
        midi_w++;
    }
}
int plat_midi_in(uint32_t *pkt, int *port)
{
    if (midi_r == midi_w)
        return 0;
    VIBE_ACQUIRE();
    *pkt = midi_q[midi_r % 64u];
    VIBE_RELEASE();
    midi_r++;
    if (port)
        *port = 0;
    return 1;
}
void plat_midi_send(uint32_t pkt, uint32_t to)
{
    uint32_t st = (pkt >> 8) & 0xFFu;
    (void)to;
    if ((st & 0xE0u) == 0x80u)
        vibe_midi_send((uint8_t)st, (uint8_t)(pkt >> 16), (uint8_t)(pkt >> 24));
}

static const char *const STORE_NAME[OBJ_NOBJ] = {"settings", "panel", "ble"};
int plat_store_save(uint32_t obj, const void *src, uint32_t len) { return vibe_store_write(STORE_NAME[obj], src, (int)len); }
int plat_store_load(uint32_t obj, void *dst, uint32_t max) { return vibe_store_read(STORE_NAME[obj], dst, (int)max); }

static const uint32_t PAD_RGB[16] = {0xFF5030, 0x40A0FF, 0x50E080, 0xC060FF, 0xFFB020, 0xFFB020, 0xFFB020, 0xFFB020,
                                     0x20E0D0, 0x20E0D0, 0x20E0D0, 0x20E0D0, 0x20E0D0, 0x20E0D0, 0x20E0D0, 0xFF3060};
static void lights(void)
{
    uint32_t p, k;
    for (p = 0; p < 16u; p++) {
        float level = 0.18f;
        for (k = 0; k < NKEYS; k++)
            if (k * 16u / NKEYS == p)
                level = fm_maxf(level, led_keys >> k & 1u ? 1.0f : led_mid >> k & 1u ? 0.6f : led_low >> k & 1u ? 0.35f : 0.0f);
        vibe_led_pad((int)p, PAD_RGB[p], pad_held >> p & 1u ? 1.0f : level);
    }
}
void plat_lights(uint32_t buttons, uint32_t keys, uint32_t dim_buttons, uint32_t dim_keys, int glow)
{
    static const uint8_t AT[][2] = {{B_SEL, VB_F1}, {B_GLO, VB_F2}, {B_SAVE, VB_F3}, {B_SEQ, VB_F4}, {B_ENV, VB_K2},
                                    {B_LFO, VB_K3}, {B_ARP, VB_K4}, {B_FX, VB_K5}, {B_EDIT, VB_K6}};
    uint32_t i;
    (void)dim_buttons, (void)glow;
    for (i = 0; i < sizeof AT / sizeof AT[0]; i++)
        vibe_led_button(AT[i][1], 0xFFFFFF, buttons >> AT[i][0] & 1u ? 1.0f : 0.0f);
    vibe_led_button(VB_PLAY, 0x40FF60, playing ? 1.0f : 0.0f);
    led_keys = keys, led_low = dim_keys;
}
void plat_lights_mid(uint32_t buttons, uint32_t keys) { (void)buttons; led_mid = keys; lights(); }
void plat_glow(int on) { (void)on; }

static int32_t chunk[APP_BLOCK * 2u];
static uint32_t chunk_at = APP_BLOCK;
static float ratio = 44100.0f / 48000.0f, frac = 1.0f, s0[2], s1[2];

void vibe_on_audio(const float *in, float *out_l, float *out_r, int frames)
{
    int i;
    (void)in;
    for (i = 0; i < frames; i++) {
        while (frac >= 1.0f) {
            if (chunk_at == APP_BLOCK) {
                app_render(chunk, APP_BLOCK, 4096u);
                chunk_at = 0;
            }
            s0[0] = s1[0], s0[1] = s1[1];
            s1[0] = (float)chunk[2u * chunk_at] * (1.0f / 8388608.0f);
            s1[1] = (float)chunk[2u * chunk_at + 1u] * (1.0f / 8388608.0f);
            chunk_at++, frames_44k++;
            frac -= 1.0f;
        }
        out_l[i] = s0[0] + (s1[0] - s0[0]) * frac;
        out_r[i] = s0[1] + (s1[1] - s0[1]) * frac;
        frac += ratio;
    }
}

static void state(int write)
{
    save_t keep = bank.slot[slot];
    if (write) {
        save_slot();
        vibe_store_write("now", &bank.slot[slot], (int)sizeof keep);
        bank.slot[slot] = keep;
        plat_store_save(OBJ_SETTINGS, &bank, sizeof bank);
    } else {
        if (vibe_store_read("now", &bank.slot[slot], (int)sizeof keep) == (int)sizeof keep)
            load_slot();
        bank.slot[slot] = keep;
    }
}

static uint8_t held_as[128], held_on[128];
static uint32_t help;

static void note_event(const vibe_event *e)
{
    uint32_t n = e->id & 127u, on = e->down, ch = e->midi[0] & 15u, src = e->midi[1], t, note;
    if (src != VIBE_NOTE_KEYS && ch == 15u) {
        if (n < 8u)
            midi_push(on ? 0x9Fu : 0x8Fu, n, on ? 100u : 0u);
        return;
    }
    if (src != VIBE_NOTE_KEYS && ch > 4u)
        return;
    if (on) {
        t = src == VIBE_NOTE_KEYS || !ch ? track : ch;
        note = n;
        if (src == VIBE_NOTE_KEYS)
            note = t == T_BASS && n >= 24u ? n - 24u : t == T_DRONE && n >= 12u ? n - 12u : n;
        if (snap && t != T_DRUMS)
            note = snap_note(note);
        held_as[n] = (uint8_t)note, held_on[n] = (uint8_t)(t + 1u);
        last_note = note;
        hit_add(note % 8u, note);
    } else {
        if (!held_on[n])
            return;
        t = held_on[n] - 1u, note = held_as[n], held_on[n] = 0;
    }
    if (n >= 53u && n < 80u) {
        fx_key(t, note, on, n - 53u);
        return;
    }
    if (t == T_DRONE) {
        if (!on)
            return;
        on = !(vd[0].gate && !vd[0].gen && vd[0].note == note);
    }
    play(t, note, on);
}

static void button_event(uint32_t id, uint32_t down)
{
    static const uint8_t AT[][2] = {{VB_F1, B_SEL}, {VB_F2, B_GLO}, {VB_F3, B_SAVE}, {VB_F4, B_SEQ}, {VB_K2, B_ENV},
                                    {VB_K3, B_LFO}, {VB_K4, B_ARP}, {VB_K5, B_FX}, {VB_K6, B_EDIT}, {VB_PLAY, B_PLAY},
                                    {VB_REC, B_REC}, {VB_RETURN, B_HOME}};
    uint32_t i;
    if (down && help && id != VB_HOME) {
        help = 0;
        return;
    }
    if (id == VB_HOME && down)
        help = !help;
    if (id == VB_K1 && down)
        page = PG_NONE, mixer = scpage = 0, hide();
    if (id == VB_STOP && down && playing)
        playing = 0, say("STOP", 0);
    for (i = 0; i < sizeof AT / sizeof AT[0]; i++)
        if (AT[i][0] == id)
            btn_bits = down ? btn_bits | 1u << AT[i][1] : btn_bits & ~(1u << AT[i][1]);
}

void vibe_on_event(const vibe_event *e)
{
    static const uint8_t ENC[VE_COUNT] = {EN_K1, EN_K2, EN_K3, EN_K4, EN_ALGO, EN_PRESET, EN_SELECT};
    switch (e->type) {
    case VIBE_EV_NOTE:
        note_event(e);
        break;
    case VIBE_EV_PAD:
        if (e->id < 16u) {
            pad_held = e->down ? pad_held | 1u << e->id : pad_held & ~(1u << e->id);
            if (e->id < 8u)
                midi_push((e->down ? 0x90u : 0x80u) | e->id, 60u, e->down ? 100u : 0u);
            else
                midi_push(e->down ? 0x9Fu : 0x8Fu, e->id - 8u, e->down ? 100u : 0u);
            lights();
        }
        break;
    case VIBE_EV_BUTTON:
        button_event(e->id, e->down);
        break;
    case VIBE_EV_ENCODER:
        if (e->id < VE_COUNT)
            enc_acc[ENC[e->id]] += e->value;
        break;
    case VIBE_EV_TRANSPORT:
        if (e->id == VIBE_TRANSPORT_PLAY)
            playing = e->down;
        else if (e->value > 0.0f)
            bpm = (uint32_t)fm_clampf(e->value + 0.5f, 60.0f, 200.0f);
        break;
    case VIBE_EV_SAVE:
        state(1);
        return;
    default:
        return;
    }
    app_input_only();
}

static void row(int y, const char *name, const char *val, int bar)
{
    vg_text(name, 96, y, 1, 0x9AA4B2, 0);
    if (bar >= 0) {
        vg_rect(200, y + 4, 120, 8, 0x20262E);
        vg_rect(200, y + 4, bar * 120 / 100, 8, 0x50E0C0);
    }
    vg_text(val, 336, y, 1, 0xFFFFFF, 0);
}

static void lists(void)
{
    char v[16];
    uint32_t i;
    vg_rect_a(72, 12, 336, 296, 0x000000, 0.82f);
    if (mixer) {
        vg_text("MIXER", 240, 24, 2, 0xFFFFFF, 1);
        for (i = 0; i < NT; i++)
            row(72 + (int)i * 34, track_name(i), vg_itoa((int)vol[i], v), (int)vol[i]);
        row(72 + NT * 34, "BPM", vg_itoa((int)bpm, v), -1);
    } else if (scpage) {
        vg_text("SCALE", 240, 24, 2, 0xFFFFFF, 1);
        row(90, "KEY", KEY_NAME[cur_key()], -1);
        row(130, "SCALE", SCALE_NAME[cur_scale()], -1);
        row(170, "KEYS", snap ? "IN SCALE" : "ALL", -1);
    } else if (page == PG_SLOT) {
        vg_text("SLOTS", 240, 24, 2, 0xFFFFFF, 1);
        for (i = 0; i < NSLOT; i++) {
            const char *s = "-";
            if (bank.slot[i].magic)
                s = vg_itoa((int)(bank.slot[i].pre[T_PAD].seed % 100000u), v);
            char n[16];
            row(60 + (int)i * 22, i == slot ? "> SLOT" : "  SLOT", s, -1);
            vg_text(vg_itoa((int)i + 1, n), 168, 60 + (int)i * 22, 1, 0x9AA4B2, 0);
        }
        vg_text("F3: STORE   K2: LOAD", 240, 284, 1, 0x9AA4B2, 1);
    }
}

void vibe_on_draw(uint16_t *fb)
{
    static const char *const HELP[] = {
        "KEYS", "play the shown track", "PADS 1-8", "four synths, four drums",
        "PADS 9-16", "tricks on the machine", "ENC 1-4", "sound / page knobs",
        "A", "track", "B", "new sound", "DATA", "tempo", "PLAY", "the machine plays",
        "K1", "sound", "K2-K4", "env, lfo, arp", "K5", "fx", "K6", "pattern, chords",
        "F1 F2", "scale, mixer", "F3 F4", "slots, beat", "RETURN", "ascii / dots"};
    uint32_t x, y;
    app_frame();
    for (y = 0; y < 320u; y++) {
        const uint16_t *src = lcd + (40u + y / 2u) * 240u;
        for (x = 0; x < 480u; x++)
            fb[y * 480u + x] = src[x / 2u];
    }
    vg_begin(fb);
    if (view == V_STATE)
        lists();
    if (help)
        vg_controls("HALATION", HELP, sizeof HELP / sizeof HELP[0] / 2);
}

void vibe_on_init(float sample_rate)
{
    static const struct { uint8_t b; const char *t; } LABEL[] = {
        {VB_F1, "SCALE"}, {VB_F2, "MIXER"}, {VB_F3, "SLOTS"}, {VB_F4, "BEAT"}, {VB_K1, "SOUND"}, {VB_K2, "ENV"},
        {VB_K3, "LFO"}, {VB_K4, "ARP"}, {VB_K5, "FX"}, {VB_K6, "SEQ"}};
    uint32_t i;
    ratio = 44100.0f / sample_rate;
    vibe_notes(VIBE_NOTES);
    app_init();
    app_ui_init();
    state(0);
    for (i = 0; i < sizeof LABEL / sizeof LABEL[0]; i++)
        vibe_label(LABEL[i].b, LABEL[i].t);
}
