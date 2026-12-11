/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* SCHALL&RAUM's engine: a stereo reverb with a fixed chain, every part of it a parameter (so the host can automate it):
 *
 *   in -> PRE FILTER (low cut, high cut) -> PREDELAY -> ROOM (size, decay, damping, modulation, SHIMMER, HOLD)
 *      -> POST FILTER (low cut, high cut, width) -> HARMONICS (amount, focus, colour, ring) -> COMPRESSOR -> MIX -> out
 *
 * ROOM: an 8-line feedback delay network behind four diffusers per side. SHIMMER: a pitch shifter in its feedback (the
 * tail climbs, or falls, by the chosen interval each time round). HOLD: the tank freezes - no input, no loss.
 * HARMONICS: added, not taken away - a band round FOCUS is split into its own overtones (2nd and 4th for even, 3rd and
 * 5th for odd: COLOR), and RING lets a comb tuned to FOCUS ring along on its harmonic series (a comb filter's peaks
 * added to the sound instead of its notches cut out of it).
 * One sr_t per instance; no globals; no allocation in sr_process. */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct sr_s sr_t;

enum {
    P_PRE_LOW, P_PRE_HIGH, P_PREDELAY,
    P_ROOM, P_DECAY, P_DAMP, P_MOD, P_SHIMMER, P_SHIM_PITCH, P_HOLD,
    P_POST_LOW, P_POST_HIGH, P_WIDTH,
    P_HARM, P_FOCUS, P_COLOR, P_RING,
    P_COMP, P_SPEED,
    P_MIX, P_OUTPUT,
    P_BYPASS,                     /* (the ON footswitch, the other way round: 1 = bypassed; the tail rings out) */
    SR_NPARAM
};

enum { PK_KNOB, PK_CHOICE, PK_SWITCH };
typedef struct {
    const char *name;
    uint8_t kind, count;
    float def;
    const char *const *choice;
} sr_param_t;

enum { SP_DOWN_OCT, SP_FIFTH, SP_OCT, SP_OCT_FIFTH, SP_TWO_OCT, SP_COUNT };

sr_t *sr_new(float rate);
void sr_free(sr_t *e);
void sr_set_rate(sr_t *e, float rate);        /* (allocates: not on the audio thread) */
void sr_reset(sr_t *e);                       /* the tank emptied */
void sr_param(sr_t *e, int p, float v);       /* knobs 0..1, choices their index, switches 0/1 */
void sr_cc(sr_t *e, int cc, float v);         /* MIDI CC (74: the post filter's high cut, around its knob) */
void sr_process(sr_t *e, const float *inL, const float *inR, float *outL, float *outR, int n);

/* for the panel */
float sr_gr_db(const sr_t *e);                /* the compressor's gain reduction (dB, >= 0) */
float sr_harm_level(const sr_t *e);           /* the harmonics added (0..1) */
float sr_in_level(const sr_t *e);             /* peak levels (linear) */
float sr_out_level(const sr_t *e);
float sr_tank_level(const sr_t *e);           /* the reverb's own level (linear) */
float sr_hold_amount(const sr_t *e);          /* 0..1, as HOLD fades in */

/* the parameters */
const sr_param_t *sr_param_info(int p);
float sr_param_max(int p);
void sr_value_text(int p, float v, char *out, int len);

/* the knobs' units */
float sr_cut_low_hz(float v);    /* the low cuts: 20 Hz .. 4 kHz */
float sr_cut_high_hz(float v);   /* the high cuts: 500 Hz .. 20 kHz */
float sr_predelay_ms(float v);   /* 0 .. 500 ms */
float sr_size(float v);          /* ROOM: 0.2 .. 1.8 (times the hall's lines) */
float sr_decay_s(float v);       /* 0.2 .. 40 s */
float sr_damp_hz(float v);       /* 20 kHz .. 1.25 kHz */
float sr_focus_hz(float v);      /* 60 Hz .. 8 kHz */
float sr_output_db(float v);     /* -24 .. +12 dB */
float sr_shim_semis(int choice);

#ifdef __cplusplus
}
#endif
