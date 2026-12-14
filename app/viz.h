/* SPDX-License-Identifier: MPL-2.0 */

#define NSTAR 60u
#define NFX 8u

enum { S_TUNNEL, S_SPIRAL, S_CORRIDOR, S_PLANES, S_FLOWER, S_VORTEX, S_WARP, S_RINGS, NSCENE };

enum { FX_RUSH, FX_COLOR, FX_WHIRL, FX_REVERSE, FX_PUMP, FX_MIRROR, FX_GLITCH, FX_TURN };
typedef struct {
    uint32_t type, sides, wall, arms, ramp;
    float star, twist, spin, bend, speed, hue, spread, swing;
} tun_t;
static tun_t tun, tun_old, tun_aim;
static struct { float dx, dy, r; char c; } star[NSTAR];
static float fx[NFX], fx_x, fx_y;
static uint32_t struck;
static uint32_t star_seed = 0x9E37u, jump_seed_state = 0x51EDu;
static uint32_t look;
enum { J_WARP, J_REVEAL, J_SWIRL, NJ };
static uint32_t jumping, jump_ms, jump_kind;
static struct {
    float t, p, open, warp, dim, fly, turn, cx, cy, bass, pad, lead, drone, drum, tint;
} fr;

static void tun_make(uint32_t seed)
{
    static const uint8_t SIDES[7] = {0, 0, 3, 4, 5, 6, 8};
    uint32_t s = seed * 2654435761u | 1u;
    rnd(&s), rnd(&s);
    tun.type = rnd(&s) % NSCENE;
    tun.sides = SIDES[rnd(&s) % 7u];
    tun.star = rnd(&s) % 4u ? 0.0f : rf(&s, 0.18f, 0.38f);
    tun.wall = rnd(&s) % 8u;
    tun.arms = 3u + rnd(&s) % 7u;
    tun.swing = rnd(&s) % 3u ? 0.0f : rf(&s, 25.0f, 70.0f);
    tun.twist = rf(&s, -1.2f, 1.2f);
    tun.spin = rf(&s, -0.4f, 0.4f);
    tun.bend = rf(&s, 0.08f, 0.38f);
    tun.speed = rf(&s, 0.8f, 1.5f);
    tun.hue = rf(&s, 0.0f, 360.0f);
    tun.spread = rf(&s, 10.0f, 60.0f) * (rnd(&s) & 1u ? 1.0f : -1.0f);
    tun.ramp = rnd(&s) % 5u;
    tun_aim = tun;
}

static void jump_to(uint32_t seed)
{
    tun_old = tun;
    tun_make(seed);
    if (tun.type == tun_old.type)
        tun.type = (tun.type + 1u) % NSCENE, tun_aim.type = tun.type;
    jumping = 1;
    jump_ms = plat_ms();
    jump_kind = (jump_kind + 1u + rnd(&jump_seed_state) % (NJ - 1u)) % NJ;
}

static void viz_drift(void)
{
    tun_aim.twist = rf(&jump_seed_state, -1.2f, 1.2f);
    tun_aim.spin = rf(&jump_seed_state, -0.4f, 0.4f);
    tun_aim.bend = rf(&jump_seed_state, 0.08f, 0.38f);
    tun_aim.hue = tun.hue + rf(&jump_seed_state, -70.0f, 70.0f);
    tun_aim.spread = -tun.spread;
}

static uint16_t hsl(float h, float l)
{
    float c = (1.0f - fm_fabsf(2.0f * l - 1.0f)) * 0.85f, k[3];
    uint32_t i;
    h = h / 360.0f;
    h -= fm_floorf(h);
    for (i = 0; i < 3u; i++) {
        float p = h + (i == 0u ? 1.0f / 3.0f : i == 1u ? 0.0f : 2.0f / 3.0f), x;
        p -= fm_floorf(p);
        x = fm_clampf(2.0f - fm_fabsf(6.0f * p - 3.0f), 0.0f, 1.0f);
        k[i] = fm_clampf(l + c * (x - 0.5f), 0.0f, 1.0f);
    }
    return RGB((uint32_t)(k[0] * 255.0f), (uint32_t)(k[1] * 255.0f), (uint32_t)(k[2] * 255.0f));
}

static uint16_t lut[64][32];
static uint16_t color(float hue, float l)
{
    return lut[(uint32_t)(int32_t)(hue * (64.0f / 360.0f)) & 63u][(uint32_t)(fm_clampf(l, 0.0f, 1.0f) * 31.0f)];
}

static float atan2_(float y, float x)
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = fm_minf(ax, ay) / (fm_maxf(ax, ay) + 1e-9f), s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = 3.14159274f - r;
    return y < 0.0f ? -r : r;
}

static float wave(float x) { return 0.5f + 0.5f * fm_sinf(x); }
static float line14(float x)
{
    float a = fm_fabsf(fm_cosf(x)), b = a * a, c = b * b, d = c * c;
    return d * c * b;
}
static float thin(float x)
{
    return fm_maxf(1.0f - fm_fabsf(x - fm_floorf(x + 0.5f)) * 4.0f, 0.0f);
}
static float hash(float n)
{
    float s = fm_sinf(n * 12.9898f) * 437.585f;
    return s - fm_floorf(s);
}

#define TURNS 0.15915494f

static float wall(const tun_t *T, float d, float a)
{
    float n = (float)T->arms, v, w;
    switch (T->wall) {
    case 0:
        v = wave(d * 9.0f);
        return v * v * v + 0.3f * wave(a * n);
    case 1:
        v = wave(a * n + d * 6.0f);
        return v * v;
    case 2:
        return fm_maxf(line14(d * 5.0f), line14(a * n * 0.5f));
    case 3:
        return (((int32_t)fm_floorf(d * 2.8647890f) + (int32_t)fm_floorf(a * n * 0.31830989f)) & 1) ? 0.85f : 0.22f;
    case 4:
        v = wave(a * n * 2.0f), w = wave(d * 4.0f);
        v *= v, w *= w, w *= w;
        return v * v * 0.7f + w * w;
    case 5:
        v = wave(d * 7.0f + 2.5f * fm_sinf(a * n));
        return v * v * v;
    case 6:
        v = wave(d * 9.0f) * wave(a * n * 2.0f);
        return v * v * 1.4f;
    default:
        v = wave(a * n + d * 5.0f), w = wave(a * n - d * 5.0f);
        return fm_maxf(v * v * v * v, w * w * w * w);
    }
}

static float fog(float r) { return fm_clampf((r - 0.08f) * 2.0f, 0.0f, 1.0f); }

static float scene_at(const tun_t *T, float x, float y, float *h)
{
    float r = fm_sqrtf(x * x + y * y), a = atan2_(y, x), d, v, u;
    *h = 0.0f;
    switch (T->type) {
    case S_SPIRAL:
        d = fm_logf(r + 0.05f);
        v = thin(a * (float)T->arms * TURNS + d * (1.6f + T->twist) - fr.turn * 2.0f * TURNS + fr.fly * TURNS * 4.0f);
        v *= 0.35f + 0.65f * wave(d * 11.0f + fr.fly * 9.0f);
        *h = r * T->spread * 4.0f;
        return v * fog(r * 1.3f);
    case S_CORRIDOR:
        u = fm_maxf(fm_fabsf(x), fm_fabsf(y));
        d = 0.5f / (u + 0.04f);
        v = wall(T, d + fr.fly, (fm_fabsf(x) > fm_fabsf(y) ? y : x) / (u + 0.001f) * 0.7853982f
                 + (fm_fabsf(x) > fm_fabsf(y) ? (x > 0.0f ? 0.0f : 3.1415927f) : (y > 0.0f ? 1.5707963f : -1.5707963f))
                 + d * T->twist * 0.3f);
        *h = d * T->spread;
        return v * fog(u);
    case S_PLANES:
        u = fm_fabsf(y) - 0.04f;
        if (u <= 0.02f)
            return 0.0f;
        d = 0.45f / u;
        u = x * d + fm_sinf(d * 0.8f + fr.turn * 3.0f) * T->twist * 0.5f;
        v = fm_maxf(thin(u * (0.8f + (float)T->arms * 0.12f)), thin((d + fr.fly) * (float)(3u + T->wall % 3u) * TURNS * 2.0f));
        *h = d * T->spread;
        return v * fm_clampf(1.5f - d * 0.32f, 0.0f, 1.0f);
    case S_FLOWER:
        r *= 1.0f + (0.2f + T->star * 0.5f) * fm_cosf(a * (float)(T->arms - 1u) + fr.turn * 4.0f);
        d = 0.5f / (r + 0.04f);
        v = thin((d + fr.fly) * 9.0f * TURNS + fm_sinf(a * (float)(T->arms - 1u)) * 0.3f);
        *h = d * T->spread * 1.5f + a * 57.29578f * T->swing * 0.02f;
        return v * fog(r);
    case S_VORTEX:
        d = 0.5f / (r + 0.06f);
        a += d * (1.6f + T->twist) + fr.turn * 3.0f;
        v = wave(a * (float)(2u + T->arms % 3u) + fr.fly * 5.0f + 2.0f * fm_sinf(d * 2.0f + fr.fly * 4.0f));
        *h = d * T->spread * 2.0f;
        return v * v * v * fog(r);
    case S_WARP:
        u = a * (float)(14u + T->arms * 3u) * TURNS;
        d = hash(fm_floorf(u + 0.5f));
        v = wave((0.35f / (r + 0.1f) + fr.fly) * 4.0f + d * 6.2831853f);
        *h = d * T->spread * 4.0f;
        return thin(u) * v * v * fm_clampf(r * 1.6f - 0.1f, 0.0f, 1.0f) * 1.3f;
    case S_RINGS:
        r *= 1.0f + 0.09f * fm_sinf(a * (float)T->arms + fr.turn * 5.0f) * (1.0f + T->twist);
        d = 0.5f / (r + 0.04f);
        u = (d + fr.fly) * (float)(1u + T->wall % 2u) * 5.0f * TURNS;
        v = thin(u);
        *h = fm_floorf(u + 0.5f) * T->spread;
        return v * fog(r);
    default: {
        float far_ = 1.0f - fm_minf(1.0f, r);
        x -= fr.cx * far_, y -= fr.cy * far_;
        r = fm_sqrtf(x * x + y * y);
        a = atan2_(y, x);
        if (T->sides) {
            float seg = 6.2831853f / (float)T->sides, m = (a + fr.turn) / seg;
            m -= fm_floorf(m);
            r *= fm_cosf(m * seg - seg * 0.5f) * 1.08f;
        }
        if (T->star > 0.0f)
            r *= 1.0f + T->star * fm_cosf(a * (float)T->arms + fr.turn * 3.0f);
        d = 0.5f / (r + 0.04f);
        v = wall(T, d + fr.fly, a + d * T->twist * (0.6f + fr.pad) + fr.turn) * fog(r);
        if (fm_fabsf(r - (0.15f + (1.0f - fr.bass) * 1.1f)) < 0.07f)
            v += fr.bass * 0.7f;
        *h = d * T->spread + T->swing * fm_sinf(a * 2.0f + fr.t);
        return v;
    }
    }
}

static const char *const RAMP[5] = {" .:-=+*#%@", " .,;!|/X#", " .-~+=oO8@", " .:;01", " '.*+x%&#"};
static const uint8_t RLEN[5] = {10, 9, 11, 6, 9};

static void cell(int32_t x, int32_t y, uint32_t ch, float v, uint16_t c)
{
    if (look) {
        int32_t side = 1 + (int32_t)(v * 4.0f);
        cv_rect(x * 6 + (6 - side) / 2, y * 6 + (6 - side) / 2, side, side, c);
    } else {
        glyph5(x * 6, y * 8, ch, c);
    }
}

static float field[40][40];

static void scene_strip(int32_t top, int32_t height)
{
    int32_t ch = look ? 6 : 8, w = 40, h = 240 / ch, x, y;
    float swirl = (jumping && jump_kind == J_SWIRL ? fm_sinf(3.1415927f * fr.p) * 4.0f : 0.0f) + fx[FX_WHIRL] * 3.5f;
    float edge = jumping && jump_kind == J_REVEAL ? fr.p * 1.7f : 0.0f;
    float zoom = 1.0f - 0.45f * fx[FX_PUMP], bx = fx_x * fx[FX_TURN], by = fx_y * fx[FX_TURN];
    for (y = top / ch; y < (top + height + ch - 1) / ch; y++) {
        float jolt = fx[FX_GLITCH] > 0.05f ? (hash((float)y * 3.0f + fm_floorf(fr.t * 18.0f)) - 0.5f) * fx[FX_GLITCH] * 0.7f : 0.0f;
        for (x = 0; x < w; x++) {
            float dx = ((float)x + 0.5f) * 2.0f / (float)w - 1.0f, dy = ((float)y + 0.5f) * 2.0f / (float)h - 1.0f;
            float rs = fm_sqrtf(dx * dx + dy * dy), sx, sy, hue, v, l, far_, gx, gy, m, sh;
            uint32_t g;
            const tun_t *T = &tun;
            if (jumping)
                T = jump_kind == J_REVEAL ? (rs < edge ? &tun : &tun_old) : fr.p < 0.5f ? &tun_old : &tun;
            if (rs > fr.open) {
                field[y][x] = 0.0f;
                continue;
            }
            far_ = 1.0f - fm_minf(rs, 1.0f);
            sx = dx * zoom + jolt - bx * far_, sy = dy * zoom - by * far_;
            if (fx[FX_MIRROR] > 0.05f)
                sx = fm_fabsf(sx) - 0.5f * fx[FX_MIRROR], sy = fm_fabsf(sy) - 0.5f * fx[FX_MIRROR];
            if (fx[FX_WHIRL] > 0.02f) {
                float g = 1.0f + 0.45f * fx[FX_WHIRL] * fm_sinf(5.0f * atan2_(sy, sx) + fr.t * 9.0f);
                sx *= g, sy *= g;
            }
            if (swirl > 0.02f) {
                float g = swirl * far_, co = fm_cosf(g), si = fm_sinf(g), t = sx * co - sy * si;
                sy = sx * si + sy * co, sx = t;
            }
            v = scene_at(T, sx, sy, &hue);
            if (edge > 0.0f && fm_fabsf(rs - edge) < 0.05f)
                v = 1.0f;
            v = fm_minf(v, 1.0f);
            gx = x ? (v - field[y][x - 1]) * 1.2f : 0.0f;
            gy = y ? (v - field[y - 1][x]) * 0.03f * (float)h : 0.0f;
            field[y][x] = v;
            if (v <= 0.06f)
                continue;
            hue += T->hue + fr.tint + fr.drone * 40.0f + fx[FX_COLOR] * 170.0f;

            m = fm_sqrtf(gx * gx + gy * gy);
            g = (uint8_t)RAMP[T->ramp][(uint32_t)(v * (float)RLEN[T->ramp] * 0.999f)];
            if (v <= 0.68f) {
                if (v > 0.22f && m > 0.02f)
                    g = (uint8_t)"-\\|/"[(int32_t)fm_floorf((atan2_(gy, gx) + 1.5708f) / 0.7854f + 0.5f) & 3];
                else
                    g = v > 0.6f ? '+' : '.';
            }
            sh = m > 0.001f ? (-gx - gy) * 0.707f / m * fm_minf(m * 3.0f, 1.0f) : 0.0f;
            v = fm_clampf(v * (0.8f + 0.6f * sh), 0.08f, 1.0f);
            l = (0.14f + v * 0.48f + fr.drum * 0.18f * v + fx[FX_COLOR] * 0.2f) * fr.dim;
            cell(x, y, g, v, color(hue - 35.0f * sh, l));
        }
    }
}

static void star_new(uint32_t i, float r)
{
    float a = rf(&star_seed, 0.0f, 6.2831853f);
    star[i].dx = fm_cosf(a), star[i].dy = fm_sinf(a), star[i].r = r;
    star[i].c = "-\\|/"[(uint32_t)(a * 1.2732395f + 0.5f) & 3u];
}

static void stars_draw(void)
{
    int32_t hh = look ? 40 : 30;
    float tail = 0.03f + fr.warp * 0.55f + fr.lead * 0.08f;
    uint32_t i, k, n;
    for (i = 0; i < NSTAR; i++) {
        float s = star[i].r, head = fm_clampf((s - 0.3f) * 2.0f, 0.0f, 1.0f);
        n = 1u + (uint32_t)(tail * s * (float)hh);
        for (k = 0; k < n; k++) {
            float r = s * (1.0f - tail * (float)k / (float)n), v = (1.0f - (float)k / (float)n) * head;
            int32_t x = (int32_t)((0.5f + star[i].dx * r * 0.5f) * 40.0f);
            int32_t y = (int32_t)((0.5f + star[i].dy * r * 0.5f) * (float)hh);
            if (v > 0.06f && x >= 0 && x < 40 && y >= 0 && y < hh)
                cell(x, y, (uint8_t)(n > 2u ? star[i].c : '*'), v * 0.5f,
                     color(215.0f, (0.9f - (float)k / (float)n * 0.45f) * fr.dim));
        }
    }
}

static void strike(uint32_t effect, uint32_t note)
{
    float a = (float)(note % 12u) * 0.5235988f + (float)struck * 2.4f;
    effect %= NFX;
    struck++;
    fx[effect] = 1.0f;
    if (effect == FX_TURN)
        fx_x = fm_cosf(a) * 0.9f, fx_y = fm_sinf(a) * 0.9f;
}

static void viz_frame(float dt, float notes)
{
    float k = fm_minf(dt * 0.5f, 1.0f), go;
    uint32_t i;
    for (i = 0; i < NFX; i++)
        fx[i] = fm_maxf(fx[i] - dt * 1.5f, 0.0f);
    tun.twist += (tun_aim.twist - tun.twist) * k, tun.spin += (tun_aim.spin - tun.spin) * k;
    tun.bend += (tun_aim.bend - tun.bend) * k;
    tun.hue += (tun_aim.hue - tun.hue) * k, tun.spread += (tun_aim.spread - tun.spread) * k;
    notes -= fr.tint;
    notes -= fm_floorf(notes / 360.0f + 0.5f) * 360.0f;
    fr.tint += notes * fm_minf(dt * 5.0f, 1.0f);
    fr.warp = fm_maxf(fr.warp, fx[FX_RUSH]);
    go = tun.speed * (1.0f + fr.warp * 6.0f + fr.bass * 0.8f) * (1.0f - 4.0f * fx[FX_REVERSE]);
    fr.fly += dt * go;
    fr.fly -= fm_floorf(fr.fly * TURNS) * 6.2831853f;
    fr.turn += dt * tun.spin * (1.0f - 8.0f * fx[FX_REVERSE]);
    fr.turn -= fm_floorf(fr.turn * TURNS) * 6.2831853f;
    fr.cx = fm_sinf(fr.t * 0.6f) * tun.bend;
    fr.cy = fm_cosf(fr.t * 0.43f) * tun.bend;
    for (i = 0; i < NSTAR; i++) {
        star[i].r += dt * (0.05f + star[i].r) * (0.7f + fr.warp * 3.0f + fr.drum * 0.8f);
        if (star[i].r > 1.45f)
            star_new(i, 0.06f);
    }
}

static void viz_init(uint32_t seed)
{
    uint32_t i, k;
    for (i = 0; i < 64u; i++)
        for (k = 0; k < 32u; k++)
            lut[i][k] = hsl((float)i * (360.0f / 64.0f), (float)k / 31.0f);
    tun_make(seed);
    for (i = 0; i < NSTAR; i++)
        star_new(i, rf(&star_seed, 0.06f, 1.4f));
}
