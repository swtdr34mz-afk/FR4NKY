/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* The parameters: names, kinds, defaults, units and value texts. */
#include "schallraum.h"
#include <math.h>
#include <stdio.h>

static const char *const C_PITCH[SP_COUNT] = { "-1 OCT", "+5TH", "+1 OCT", "+1 OCT +5TH", "+2 OCT" };

#define K(n, d) { n, PK_KNOB, 0, d, 0 }
#define C(n, c, d) { n, PK_CHOICE, (uint8_t)(sizeof(c) / sizeof(c[0])), d, c }
#define S(n, d) { n, PK_SWITCH, 0, d, 0 }

static const sr_param_t PARAMS[SR_NPARAM] = {
    K("PRE LOW CUT", 0.22f), K("PRE HIGH CUT", 0.86f), K("PREDELAY", 0.2f),
    K("ROOM", 0.62f), K("DECAY", 0.5f), K("DAMPING", 0.38f), K("MODULATION", 0.3f),
    K("SHIMMER", 0.0f), C("SHIMMER PITCH", C_PITCH, SP_OCT), S("HOLD", 0),
    K("POST LOW CUT", 0.0f), K("POST HIGH CUT", 0.92f), K("WIDTH", 0.5f),
    K("HARMONICS", 0.0f), K("FOCUS", 0.55f), K("COLOR", 0.35f), K("RING", 0.3f),
    K("COMPRESSION", 0.0f), K("COMP SPEED", 0.5f),
    K("MIX", 0.35f), K("OUTPUT", 0.6667f),
    S("BYPASS", 0),
};

const sr_param_t *sr_param_info(int p) { return p < 0 || p >= SR_NPARAM ? 0 : &PARAMS[p]; }

float sr_param_max(int p)
{
    const sr_param_t *i = sr_param_info(p);
    return i && i->kind == PK_CHOICE ? (float)(i->count - 1) : 1.0f;
}

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
float sr_cut_low_hz(float v) { return 20.0f * powf(200.0f, clamp01(v)); }
float sr_cut_high_hz(float v) { return 500.0f * powf(40.0f, clamp01(v)); }
float sr_predelay_ms(float v) { v = clamp01(v); return 500.0f * v * v; }
float sr_size(float v) { return 0.2f * powf(9.0f, clamp01(v)); }
float sr_decay_s(float v) { return 0.2f * powf(200.0f, clamp01(v)); }
float sr_damp_hz(float v) { return 20000.0f * powf(1.0f / 16.0f, clamp01(v)); }
float sr_focus_hz(float v) { return 60.0f * powf(8000.0f / 60.0f, clamp01(v)); }
float sr_output_db(float v) { return -24.0f + 36.0f * clamp01(v); }
float sr_shim_semis(int c)
{
    static const float s[SP_COUNT] = { -12.0f, 7.0f, 12.0f, 19.0f, 24.0f };
    return s[c < 0 ? 0 : c >= SP_COUNT ? SP_COUNT - 1 : c];
}

static void hz(char *out, int len, float f)
{
    if (f >= 1000.0f) snprintf(out, (size_t)len, "%.2f kHz", f / 1000.0f);
    else snprintf(out, (size_t)len, "%.0f Hz", f);
}

void sr_value_text(int p, float v, char *out, int len)
{
    const sr_param_t *d = sr_param_info(p);
    if (!d) { snprintf(out, (size_t)len, "?"); return; }
    if (d->kind == PK_CHOICE) {
        int k = (int)lroundf(v); k = k < 0 ? 0 : k >= d->count ? d->count - 1 : k;
        snprintf(out, (size_t)len, "%s", d->choice[k]);
        return;
    }
    if (d->kind == PK_SWITCH) { snprintf(out, (size_t)len, "%s", v > 0.5f ? "ON" : "OFF"); return; }
    switch (p) {
    case P_PRE_LOW: case P_POST_LOW:
        if (v < 0.005f) snprintf(out, (size_t)len, "OFF");
        else hz(out, len, sr_cut_low_hz(v));
        return;
    case P_PRE_HIGH: case P_POST_HIGH:
        if (v > 0.995f) snprintf(out, (size_t)len, "OFF");
        else hz(out, len, sr_cut_high_hz(v));
        return;
    case P_PREDELAY: snprintf(out, (size_t)len, "%.0f ms", sr_predelay_ms(v)); return;
    case P_ROOM: snprintf(out, (size_t)len, "%.0f m", 4.0f + 56.0f * (sr_size(v) - 0.2f) / 1.6f); return;
    case P_DECAY: {
        float s = sr_decay_s(v);
        snprintf(out, (size_t)len, s >= 10.0f ? "%.0f s" : "%.1f s", s);
        return;
    }
    case P_DAMP: hz(out, len, sr_damp_hz(v)); return;
    case P_FOCUS: hz(out, len, sr_focus_hz(v)); return;
    case P_COLOR:
        if (fabsf(v - 0.5f) < 0.02f) snprintf(out, (size_t)len, "EVEN + ODD");
        else snprintf(out, (size_t)len, "%s %.0f %%", v < 0.5f ? "EVEN" : "ODD", fabsf(v - 0.5f) * 200.0f);
        return;
    case P_WIDTH: snprintf(out, (size_t)len, "%.0f %%", v * 200.0f); return;
    case P_SPEED:
        snprintf(out, (size_t)len, v < 0.5f ? "SLOW %.0f" : "FAST %.0f", fabsf(v - 0.5f) * 200.0f);
        return;
    case P_OUTPUT: snprintf(out, (size_t)len, "%+.1f dB", sr_output_db(v)); return;
    default: break;
    }
    snprintf(out, (size_t)len, "%.0f %%", v * 100.0f);
}
