/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* SCHALL&RAUM's engine (see schallraum.h for the chain). */
#include "schallraum.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI_F 3.14159265f
#define NL 8                      /* the tank's lines */
#define NAP 4                     /* diffusers per side */
#define MAX_RATE 192000.0f

/* ------------------------------------------------------------------------------ the pieces --- */
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float smooth01(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
static float db2lin(float d) { return powf(10.0f, d / 20.0f); }

/* a state-variable filter (topology-preserving: stays calm when its frequency moves) */
typedef struct { float ic1, ic2; } svf_t;
typedef struct { float g, k, a1, a2, a3; } svfc_t;
static void svf_coef(svfc_t *c, float hz, float q, float rate)
{
    hz = clampf(hz, 5.0f, rate * 0.49f);
    c->g = tanf(PI_F * hz / rate);
    c->k = 1.0f / q;
    c->a1 = 1.0f / (1.0f + c->g * (c->g + c->k));
    c->a2 = c->g * c->a1;
    c->a3 = c->g * c->a2;
}
/* (lp, bp, hp of one sample) */
static void svf_run(svf_t *s, const svfc_t *c, float x, float *lp, float *bp, float *hp)
{
    float v3 = x - s->ic2;
    float v1 = c->a1 * s->ic1 + c->a2 * v3;
    float v2 = s->ic2 + c->a2 * s->ic1 + c->a3 * v3;
    s->ic1 = 2.0f * v1 - s->ic1;
    s->ic2 = 2.0f * v2 - s->ic2;
    if (lp) *lp = v2;
    if (bp) *bp = v1;
    if (hp) *hp = x - c->k * v1 - v2;
}

/* a delay line (power of two, read with a cubic between the samples) */
typedef struct { float *b; int mask, w; } dl_t;
static int dl_alloc(dl_t *d, int len)
{
    int n = 1;
    while (n < len + 4) n <<= 1;
    float *b = (float *)calloc((size_t)n, sizeof(float));
    if (!b) return 0;
    free(d->b);
    d->b = b; d->mask = n - 1; d->w = 0;
    return 1;
}
static void dl_clear(dl_t *d) { if (d->b) memset(d->b, 0, sizeof(float) * (size_t)(d->mask + 1)); }
static void dl_write(dl_t *d, float x) { d->b[d->w] = x; d->w = (d->w + 1) & d->mask; }
static float dl_tap(const dl_t *d, int k) { return d->b[(d->w - 1 - k) & d->mask]; }   /* (k samples back) */
static float dl_read(const dl_t *d, float delay)         /* (delay >= 1 sample; read before this sample's write) */
{
    if (delay < 1.0f) delay = 1.0f;
    float fi = floorf(delay);
    int i = (int)fi;
    float f = delay - fi;
    float xm1 = d->b[(d->w - i + 1) & d->mask], x0 = d->b[(d->w - i) & d->mask];
    float x1 = d->b[(d->w - i - 1) & d->mask], x2 = d->b[(d->w - i - 2) & d->mask];
    float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

/* a diffuser: a Schroeder allpass */
typedef struct { dl_t d; int len; float g; } ap_t;
static float ap_run(ap_t *a, float x)
{
    float z = dl_tap(&a->d, a->len - 1);
    float w = x - a->g * z;
    dl_write(&a->d, w);
    return z + a->g * w;
}

/* a pitch shifter: two taps sliding through a window, crossfaded */
typedef struct { dl_t d; float phase, win; } ps_t;
static float ps_run(ps_t *p, float x, float ratio)
{
    dl_write(&p->d, x);
    p->phase += (1.0f - ratio) / p->win;
    p->phase -= floorf(p->phase);
    float p2 = p->phase + 0.5f; p2 -= floorf(p2);
    float w1 = sinf(PI_F * p->phase), w2 = sinf(PI_F * p2);
    return dl_read(&p->d, 2.0f + p->phase * p->win) * w1 + dl_read(&p->d, 2.0f + p2 * p->win) * w2;   /* (sine windows: their powers add to one - the loop loses nothing to the seams) */
}

/* ------------------------------------------------------------------------------- the engine --- */
struct sr_s {
    float rate;
    float target[SR_NPARAM];      /* as the host set them */
    float cc74;                   /* -1..1 around POST HIGH CUT's knob */
    /* the smoothed values (per sample) */
    float s_prelo, s_prehi, s_pre, s_size, s_mod, s_shim, s_hold, s_postlo, s_posthi, s_width;
    float s_harm, s_focus, s_color, s_ring, s_comp, s_mix, s_out, s_rt, s_damp, s_byp;
    float smooth, slow;           /* the one-pole coefficients (20 ms, 200 ms) */
    int ctr;                      /* (coefficients every 16 samples) */
    /* pre */
    svf_t pre_lo[2], pre_hi[2];
    svfc_t c_prelo, c_prehi;
    dl_t predelay[2];
    /* the tank */
    ap_t ap[2][NAP];
    dl_t line[NL];
    float base[NL];               /* the lines' lengths at size 1 (samples) */
    float lfo[NL], lfo_inc[NL];
    float lp[NL], dc[NL];
    float gain[NL], damp_a, dc_a;
    ps_t shift[NL];               /* (one per line: what each carries, shifted - the loop keeps its energy) */
    float shim_hp[NL], shim_lp[NL];
    svf_t h_lp[2];
    svfc_t c_hlp;
    /* post */
    svf_t post_lo[2], post_hi[2];
    svfc_t c_postlo, c_posthi;
    /* harmonics */
    svf_t h_band[2], h_hp[2];
    svfc_t c_band, c_hhp;
    float h_env[2], h_dc[2], h_lev;
    ps_t hshift[2][4];
    dl_t comb[2];
    float comb_lp[2];
    /* the compressor */
    float env_db, gr_db, att, rel;
    /* meters */
    float m_in, m_out, m_tank, m_a;
};

static float lp1(float a, float s, float x) { return s + a * (x - s); }

void sr_reset(sr_t *e)
{
    for (int c = 0; c < 2; c++) {
        memset(&e->pre_lo[c], 0, sizeof(svf_t)); memset(&e->pre_hi[c], 0, sizeof(svf_t));
        memset(&e->post_lo[c], 0, sizeof(svf_t)); memset(&e->post_hi[c], 0, sizeof(svf_t));
        memset(&e->h_band[c], 0, sizeof(svf_t)); memset(&e->h_hp[c], 0, sizeof(svf_t));
        dl_clear(&e->predelay[c]); dl_clear(&e->comb[c]); memset(&e->h_lp[c], 0, sizeof(svf_t));
        for (int k = 0; k < 4; k++) dl_clear(&e->hshift[c][k].d);
        for (int k = 0; k < NAP; k++) dl_clear(&e->ap[c][k].d);
        e->h_env[c] = e->h_dc[c] = e->comb_lp[c] = 0;
    }
    for (int i = 0; i < NL; i++) { dl_clear(&e->line[i]); dl_clear(&e->shift[i].d); e->lp[i] = e->dc[i] = e->shim_hp[i] = e->shim_lp[i] = 0; }
    e->env_db = -120.0f; e->gr_db = 0;
    e->h_lev = e->m_in = e->m_out = e->m_tank = 0;
}

/* the targets as the smoothed values (no glide at the start) */
static void snap(sr_t *e)
{
    const float *t = e->target;
    e->s_prelo = t[P_PRE_LOW]; e->s_prehi = t[P_PRE_HIGH]; e->s_pre = sr_predelay_ms(t[P_PREDELAY]);
    e->s_size = sr_size(t[P_ROOM]); e->s_mod = t[P_MOD]; e->s_shim = t[P_SHIMMER]; e->s_hold = t[P_HOLD] > 0.5f;
    e->s_postlo = t[P_POST_LOW]; e->s_posthi = t[P_POST_HIGH]; e->s_width = t[P_WIDTH];
    e->s_harm = t[P_HARM]; e->s_focus = t[P_FOCUS]; e->s_color = t[P_COLOR]; e->s_ring = t[P_RING];
    e->s_comp = t[P_COMP]; e->s_mix = t[P_MIX]; e->s_out = db2lin(sr_output_db(t[P_OUTPUT]));
    e->s_rt = sr_decay_s(t[P_DECAY]); e->s_damp = t[P_DAMP]; e->s_byp = t[P_BYPASS] > 0.5f;
    e->ctr = 0;
}

void sr_set_rate(sr_t *e, float rate)
{
    if (rate < 8000.0f) rate = 8000.0f;
    if (rate > MAX_RATE) rate = MAX_RATE;
    e->rate = rate;
    float ms = rate / 1000.0f;
    for (int c = 0; c < 2; c++) {
        dl_alloc(&e->predelay[c], (int)(510.0f * ms));
        /* the diffusers: short, prime-ish, the two sides a little apart */
        static const float apms[2][NAP] = { { 4.71f, 3.59f, 12.73f, 9.31f }, { 5.13f, 3.17f, 11.87f, 8.63f } };
        for (int k = 0; k < NAP; k++) {
            e->ap[c][k].len = (int)(apms[c][k] * ms);
            e->ap[c][k].g = k < 2 ? 0.72f : 0.62f;
            dl_alloc(&e->ap[c][k].d, e->ap[c][k].len + 2);
        }
        dl_alloc(&e->comb[c], (int)(rate / 50.0f) + 8);
        for (int k = 0; k < 4; k++) {                               /* (long windows: smooth, no flutter to hear) */
            e->hshift[c][k].win = (0.09f + 0.011f * (float)k + 0.006f * (float)c) * rate;
            e->hshift[c][k].phase = 0.13f * (float)k + 0.3f * (float)c;
            dl_alloc(&e->hshift[c][k].d, (int)(e->hshift[c][k].win + 8.0f));
        }
    }
    /* the tank's lines: mutually prime-ish lengths, a hall at size 1 */
    static const float lms[NL] = { 29.71f, 37.13f, 41.11f, 43.73f, 53.29f, 59.91f, 67.13f, 73.31f };
    for (int i = 0; i < NL; i++) {
        e->base[i] = lms[i] * ms;
        dl_alloc(&e->line[i], (int)(e->base[i] * 1.85f + 2.5f * ms + 8.0f));
        e->shift[i].win = (0.05f + 0.004f * (float)i) * rate;      /* (each its own window: their seams never line up) */
        e->shift[i].phase = (float)i / (float)NL;
        dl_alloc(&e->shift[i].d, (int)(e->shift[i].win + 8.0f));
        e->lfo[i] = (float)i * 0.79f;
        e->lfo_inc[i] = 2.0f * PI_F * (0.11f + 0.137f * (float)i) / rate;
    }
    e->smooth = 1.0f - expf(-1.0f / (0.02f * rate));
    e->slow = 1.0f - expf(-1.0f / (0.2f * rate));
    e->dc_a = 1.0f - expf(-2.0f * PI_F * 8.0f / rate);
    e->m_a = 1.0f - expf(-1.0f / (0.3f * rate));
    sr_reset(e);
    snap(e);
}

sr_t *sr_new(float rate)
{
    sr_t *e = (sr_t *)calloc(1, sizeof(sr_t));
    if (!e) return 0;
    for (int p = 0; p < SR_NPARAM; p++) e->target[p] = sr_param_info(p)->def;
    sr_set_rate(e, rate);
    return e;
}

void sr_free(sr_t *e)
{
    if (!e) return;
    for (int c = 0; c < 2; c++) {
        free(e->predelay[c].b); free(e->comb[c].b);
        for (int k = 0; k < 4; k++) free(e->hshift[c][k].d.b);
        for (int k = 0; k < NAP; k++) free(e->ap[c][k].d.b);
    }
    for (int i = 0; i < NL; i++) { free(e->line[i].b); free(e->shift[i].d.b); }
    free(e);
}

void sr_param(sr_t *e, int p, float v)
{
    if (p < 0 || p >= SR_NPARAM) return;
    if (v != v) return;
    e->target[p] = clampf(v, 0.0f, sr_param_max(p));
}

void sr_cc(sr_t *e, int cc, float v)
{
    if (cc == 74) e->cc74 = clampf(v, 0.0f, 1.0f) * 2.0f - 1.0f;   /* (64: the knob as it is) */
}

float sr_gr_db(const sr_t *e) { return e->gr_db; }
float sr_harm_level(const sr_t *e) { return clampf(e->h_lev, 0.0f, 1.0f); }
float sr_in_level(const sr_t *e) { return e->m_in; }
float sr_out_level(const sr_t *e) { return e->m_out; }
float sr_tank_level(const sr_t *e) { return e->m_tank; }
float sr_hold_amount(const sr_t *e) { return e->s_hold; }

/* the coefficients (every 16 samples, from the smoothed values) */
static void coefs(sr_t *e)
{
    const float r = e->rate;
    svf_coef(&e->c_prelo, sr_cut_low_hz(e->s_prelo), 0.707f, r);
    svf_coef(&e->c_prehi, e->s_prehi > 0.995f ? r * 0.49f : sr_cut_high_hz(e->s_prehi), 0.707f, r);
    svf_coef(&e->c_postlo, sr_cut_low_hz(e->s_postlo), 0.707f, r);
    float ph = clampf(e->s_posthi + 0.35f * e->cc74, 0.0f, 1.0f);
    svf_coef(&e->c_posthi, ph > 0.995f ? r * 0.49f : sr_cut_high_hz(ph), 0.707f, r);
    float f = sr_focus_hz(e->s_focus);
    svf_coef(&e->c_band, f, 1.1f, r);
    svf_coef(&e->c_hhp, f * 1.45f, 0.707f, r);
    svf_coef(&e->c_hlp, fminf(f * 10.0f, r * 0.42f), 0.6f, r);
    /* the tank: each line loses 60 dB in DECAY (HOLD: nothing) */
    float hold = e->s_hold;
    for (int i = 0; i < NL; i++) {
        float d = e->base[i] * e->s_size;
        float g = expf(-6.9078f * d / (e->s_rt * 1.13f * r));   /* (1.13: the diffusers and the damping take some too) */
        e->gain[i] = g + (1.0f - g) * hold;
    }
    float dh = sr_damp_hz(e->s_damp);
    float a = 1.0f - expf(-2.0f * PI_F * dh / r);
    e->damp_a = a + (1.0f - a) * hold;
    /* the compressor's speed: attack 30 .. 0.5 ms, release 700 .. 50 ms */
    float sp = e->target[P_SPEED];
    float at = 0.03f * powf(1.0f / 60.0f, sp), rl = 0.7f * powf(1.0f / 14.0f, sp);
    e->att = 1.0f - expf(-1.0f / (at * r));
    e->rel = 1.0f - expf(-1.0f / (rl * r));
}

/* the tank's soft ceiling: transparent below 1, never above 3 */
static float soft(float x)
{
    float a = fabsf(x);
    if (a < 1.0f) return x;
    float y = 1.0f + 2.0f * tanhf((a - 1.0f) * 0.5f);
    return x < 0 ? -y : y;
}

void sr_process(sr_t *e, const float *inL, const float *inR, float *outL, float *outR, int n)
{
    const float *t = e->target;
    const float sm = e->smooth, sl = e->slow, ms = e->rate / 1000.0f;
    const float ratio = powf(2.0f, sr_shim_semis((int)lroundf(t[P_SHIM_PITCH])) / 12.0f);
    const float shimA = 1.0f - expf(-2.0f * PI_F * 9000.0f / e->rate), shimH = 1.0f - expf(-2.0f * PI_F * 180.0f / e->rate);
    const float fc = sr_focus_hz(e->s_focus);
    for (int s = 0; s < n; s++) {
        /* the smoothed values */
        e->s_prelo = lp1(sm, e->s_prelo, t[P_PRE_LOW]);
        e->s_prehi = lp1(sm, e->s_prehi, t[P_PRE_HIGH]);
        e->s_pre = lp1(sl, e->s_pre, sr_predelay_ms(t[P_PREDELAY]));
        e->s_size = lp1(sl, e->s_size, sr_size(t[P_ROOM]));
        e->s_rt = lp1(sm, e->s_rt, sr_decay_s(t[P_DECAY]));
        e->s_damp = lp1(sm, e->s_damp, t[P_DAMP]);
        e->s_mod = lp1(sm, e->s_mod, t[P_MOD]);
        e->s_shim = lp1(sm, e->s_shim, t[P_SHIMMER]);
        e->s_hold = lp1(sm * 0.5f, e->s_hold, t[P_HOLD] > 0.5f ? 1.0f : 0.0f);
        e->s_postlo = lp1(sm, e->s_postlo, t[P_POST_LOW]);
        e->s_posthi = lp1(sm, e->s_posthi, t[P_POST_HIGH]);
        e->s_width = lp1(sm, e->s_width, t[P_WIDTH]);
        e->s_harm = lp1(sm, e->s_harm, t[P_HARM]);
        e->s_focus = lp1(sm, e->s_focus, t[P_FOCUS]);
        e->s_color = lp1(sm, e->s_color, t[P_COLOR]);
        e->s_ring = lp1(sm, e->s_ring, t[P_RING]);
        e->s_comp = lp1(sm, e->s_comp, t[P_COMP]);
        e->s_mix = lp1(sm, e->s_mix, t[P_MIX]);
        e->s_out = lp1(sm, e->s_out, db2lin(sr_output_db(t[P_OUTPUT])));
        e->s_byp = lp1(sm, e->s_byp, t[P_BYPASS] > 0.5f ? 1.0f : 0.0f);
        if ((e->ctr++ & 15) == 0) coefs(e);

        float dry[2] = { inL[s], inR ? inR[s] : inL[s] };
        if (dry[0] != dry[0] || dry[1] != dry[1]) dry[0] = dry[1] = 0.0f;
        float in[2];
        /* PRE FILTER, PREDELAY, the diffusers */
        for (int c = 0; c < 2; c++) {
            float hp, lp;
            svf_run(&e->pre_lo[c], &e->c_prelo, dry[c], 0, 0, &hp);
            if (e->s_prelo < 0.003f) hp = dry[c];
            svf_run(&e->pre_hi[c], &e->c_prehi, hp, &lp, 0, 0);
            dl_write(&e->predelay[c], lp);
            float x = dl_read(&e->predelay[c], 1.0f + e->s_pre * ms);
            for (int k = 0; k < NAP; k++) x = ap_run(&e->ap[c][k], x);
            in[c] = x * (1.0f - e->s_hold) * (1.0f - e->s_byp);   /* (bypassed: nothing new goes in, the tail rings out) */
        }
        /* the tank: read (modulated), damp, lose, mix (Householder), feed */
        float o[NL], y[NL], sum = 0;
        float depth = e->s_mod * 1.6f * ms * (0.6f + 0.4f * e->s_size);
        for (int i = 0; i < NL; i++) {
            e->lfo[i] += e->lfo_inc[i] * (0.6f + 0.8f * e->s_mod);
            if (e->lfo[i] > 2.0f * PI_F) e->lfo[i] -= 2.0f * PI_F;
            float d = e->base[i] * e->s_size + depth * (1.0f + sinf(e->lfo[i]));
            o[i] = dl_read(&e->line[i], d);
            e->lp[i] = lp1(e->damp_a, e->lp[i], o[i]);
            y[i] = e->lp[i] * e->gain[i];
        }
        /* SHIMMER: in the feedback itself - each line's sound shifted, filtered, and crossfaded in for what it carried;
           the loop never gains, however much of it (held: a pure freeze - the shifter would lose a little each time) */
        float sh = e->s_shim * (1.0f - e->s_hold);
        if (sh > 0.0005f) {
            for (int i = 0; i < NL; i++) {
                float p = ps_run(&e->shift[i], y[i], ratio);
                e->shim_lp[i] = lp1(shimA, e->shim_lp[i], p);
                e->shim_hp[i] = lp1(shimH, e->shim_hp[i], e->shim_lp[i]);
                y[i] = (1.0f - sh) * y[i] + sh * (e->shim_lp[i] - e->shim_hp[i]);
            }
        } else {
            for (int i = 0; i < NL; i++) { dl_write(&e->shift[i].d, y[i]); e->shim_lp[i] *= 0.99f; e->shim_hp[i] *= 0.99f; }
        }
        for (int i = 0; i < NL; i++) sum += y[i];
        sum *= 2.0f / (float)NL;
        for (int i = 0; i < NL; i++) {
            float v = y[i] - sum + (i & 1 ? in[1] : in[0]) * ((i & 2) ? -0.5f : 0.5f);
            e->dc[i] = lp1(e->dc_a * (1.0f - e->s_hold * 0.9f), e->dc[i], v);
            v = soft(v - e->dc[i]);
            dl_write(&e->line[i], v);
        }
        float wl = 0.36f * (o[0] - o[2] + o[4] - o[6] + 0.6f * (o[1] - o[7])),
              wr = 0.36f * (o[1] - o[3] + o[5] - o[7] + 0.6f * (o[0] - o[6]));
        float wet[2] = { wl, wr };
        /* POST FILTER */
        for (int c = 0; c < 2; c++) {
            float hp, lp;
            svf_run(&e->post_lo[c], &e->c_postlo, wet[c], 0, 0, &hp);
            if (e->s_postlo < 0.003f) hp = wet[c];
            svf_run(&e->post_hi[c], &e->c_posthi, hp, &lp, 0, 0);
            wet[c] = lp;
        }
        /* HARMONICS: the band round FOCUS, its overtones added (shifted copies), the comb ringing */
        float hsum = 0;
        if (e->s_harm > 0.0005f) {
            float col = e->s_color, ring = e->s_ring;
            float period = e->rate / fc;
            float fb = 0.55f + 0.38f * ring;
            const float combA = 1.0f - expf(-2.0f * PI_F * fminf(fc * 12.0f, e->rate * 0.3f) / e->rate);
            /* (an overtone too near half the sample rate would fold back down as a crackle: faded out before) */
            const float ny = e->rate * 0.5f;
            float w2 = 1.0f - smooth01(0.55f, 0.8f, 2.0f * fc / ny), w3 = 1.0f - smooth01(0.55f, 0.8f, 3.0f * fc / ny);
            float w4 = 1.0f - smooth01(0.55f, 0.8f, 4.0f * fc / ny), w5 = 1.0f - smooth01(0.55f, 0.8f, 5.0f * fc / ny);
            for (int c = 0; c < 2; c++) {
                float bp;
                svf_run(&e->h_band[c], &e->c_band, wet[c], 0, &bp, 0);
                /* its own overtones, made by shifting the band up: x2 and x4 (an octave, two: even, warm), x3 and x5
                   (octave and fifth, two octaves and a third: odd, bright) - each partial of it moved to exactly its own
                   harmonic, so nothing is distorted and nothing crackles, however many notes are in the band */
                float h2 = ps_run(&e->hshift[c][0], bp, 2.0f), h3 = ps_run(&e->hshift[c][1], bp, 3.0f);
                float h4 = ps_run(&e->hshift[c][2], bp, 4.0f), h5 = ps_run(&e->hshift[c][3], bp, 5.0f);
                float even = 0.9f * h2 * w2 + 0.45f * h4 * w4, odd = 0.9f * h3 * w3 + 0.45f * h5 * w5;
                float ov = 1.3f * ((1.0f - col) * even + col * odd);
                float hp;
                svf_run(&e->h_hp[c], &e->c_hhp, ov, 0, 0, &hp);
                /* the comb: a period of FOCUS, positive feedback - peaks on its harmonic series, added */
                float z = dl_read(&e->comb[c], period - (1.0f - combA) / combA);   /* (less what the loop's lowpass delays it) */
                e->comb_lp[c] = lp1(combA, e->comb_lp[c], z);
                float cy = wet[c] + fb * e->comb_lp[c];
                dl_write(&e->comb[c], soft(cy));
                float rg = (cy - wet[c]) * (1.0f - fb) * 3.0f * ring;
                /* (all of it kept below its 10th harmonic: up there it would only buzz) */
                float add;
                svf_run(&e->h_lp[c], &e->c_hlp, (hp * 2.4f + rg) * e->s_harm, &add, 0, 0);
                e->h_dc[c] = lp1(e->dc_a, e->h_dc[c], add);
                add -= e->h_dc[c];
                wet[c] += add;
                hsum += fabsf(add);
            }
        } else {
            for (int c = 0; c < 2; c++) { dl_write(&e->comb[c], 0.0f); for (int k = 0; k < 4; k++) dl_write(&e->hshift[c][k].d, 0.0f); }
        }
        e->h_lev = lp1(e->m_a * 4.0f, e->h_lev, hsum * 3.0f);
        /* the COMPRESSOR: linked, a soft knee; the more COMPRESSION the lower the threshold and the higher the ratio */
        if (e->s_comp > 0.0005f) {
            float pk = fmaxf(fabsf(wet[0]), fabsf(wet[1]));
            float lv = 20.0f * log10f(pk + 1e-9f);
            e->env_db = lv > e->env_db ? e->env_db + e->att * (lv - e->env_db) : e->env_db + e->rel * (lv - e->env_db);
            float thr = -6.0f - 34.0f * e->s_comp, ratio_c = 1.5f + 8.5f * e->s_comp * e->s_comp, knee = 8.0f;
            float over = e->env_db - thr, gr = 0;
            if (over > knee * 0.5f) gr = over * (1.0f - 1.0f / ratio_c);
            else if (over > -knee * 0.5f) { float q = over + knee * 0.5f; gr = (1.0f - 1.0f / ratio_c) * q * q / (2.0f * knee); }
            e->gr_db = gr;
            float makeup = -thr * (1.0f - 1.0f / ratio_c) * 0.45f;
            float g = db2lin(makeup - gr);
            wet[0] *= g; wet[1] *= g;
        } else {
            e->gr_db *= 0.999f;
            e->env_db = -120.0f;
        }
        /* WIDTH, MIX, OUTPUT */
        float mid = 0.5f * (wet[0] + wet[1]), side = 0.5f * (wet[0] - wet[1]) * e->s_width * 2.0f;
        wet[0] = mid + side; wet[1] = mid - side;
        float mx = e->s_mix * 0.5f * PI_F;
        float gd = cosf(mx), gw = sinf(mx) * 1.25f;
        /* bypassed: the dry signal as it came in, the tail of what went in before over it (trails) */
        float b = e->s_byp, dg = (gd * e->s_out) * (1.0f - b) + b;
        float l = dry[0] * dg + wet[0] * gw * e->s_out, r = dry[1] * dg + wet[1] * gw * e->s_out;
        if (!(fabsf(l) < 1.0e6f) || !(fabsf(r) < 1.0e6f)) { sr_reset(e); l = r = 0.0f; }
        outL[s] = l;
        if (outR) outR[s] = r;
        /* meters */
        float ai = fmaxf(fabsf(dry[0]), fabsf(dry[1])), ao = fmaxf(fabsf(l), fabsf(r)), at = fmaxf(fabsf(wl), fabsf(wr));
        e->m_in = ai > e->m_in ? ai : e->m_in * (1.0f - e->m_a);
        e->m_out = ao > e->m_out ? ao : e->m_out * (1.0f - e->m_a);
        e->m_tank = at > e->m_tank ? at : e->m_tank * (1.0f - e->m_a);
    }
}
