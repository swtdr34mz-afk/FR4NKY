/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* FR4NKY's parameters: the slots (which plugin each part comes from) and every knob. The engine works in their plain
 * values (lo..hi); the plugin's host parameters map onto them one to one. */
#pragma once
#include <cstdint>

namespace fk
{
/* the donors: the plugins a part can come from */
enum Src { S_P6, S_TG, S_PP, S_K37, S_DU, S_SC, S_SOL, S_F5, S_AR, S_YR, S_DR, S_MT, NSRC };
constexpr int NOSC_SRC = 8, NFLT_SRC = 8;
int oscSrc(int choice);              /* the OSC slot's choice > its donor */
int fltSrc(int choice);              /* the FILTER slot's */

/* F1VE's MOD section: its sources and destinations */
enum ModSrc { MS_OFF, MS_LFO1, MS_LFO2, MS_FENV, MS_AENV, MS_VEL, MS_WHEEL, MS_KEY, MS_OSCB, MS_NOISE, NMODSRC };
enum ModDst { MD_OFF, MD_PITCH, MD_PITCH_A, MD_PITCH_B, MD_WAVE_A, MD_WAVE_B, MD_CUTOFF, MD_RES, MD_MIX, MD_FM,
              MD_AMP, MD_PAN, NMODDST };
constexpr int NMODSLOT = 4;

enum Param {
    /* the slots */
    OSC_SRC, FLT_SRC, PM_SRC, MOD_SRC, DS_SRC, CH_SRC, LF_SRC, DL_SRC, RV_SRC, SX_SRC, MS_SRC,
    /* OSCILLATORS (A, B, the sub, the noise) */
    O_WAVE_A, O_WAVE_B, O_CHAR, O_TUNE_B, O_FINE_B, O_MIX, O_SYNC, O_FM, O_SUB, O_NOISE, O_OCT,
    /* FILTER */
    F_TYPE, F_CUT, F_RES, F_ENV, F_KEY, F_DRIVE, F_POST, F_SPREAD, F_VEL,
    /* the lab's own: the two envelopes, the amp's velocity, LFO 1 */
    FE_A, FE_D, FE_S, FE_R, AE_A, AE_D, AE_S, AE_R, A_VEL,
    L_RATE, L_SHAPE, L_PITCH, L_FILT, L_WAVE,
    /* PROBLEM 6: POLY MOD and PAN SPREAD */
    PM_FENV, PM_OSCB, PM_FREQ, PM_WAVE, PM_FILT, PM_SPREAD,
    /* F1VE's MOD: LFO 2 (per voice) and four slots */
    L2_RATE, L2_SHAPE,
    M1_SRC, M1_DST, M1_AMT, M2_SRC, M2_DST, M2_AMT, M3_SRC, M3_DST, M3_AMT, M4_SRC, M4_DST, M4_AMT,
    /* DRUMFRUIT's DISTORTION */
    DS_AMT,
    /* PIPAPO's CHORUS */
    CH_TYPE, CH_MODE, CH_RATE, CH_DEPTH, CH_FB, CH_MIX,
    /* F1VE's LO-FI */
    LF_WOW, LF_DEPTH, LF_DRIVE,
    /* ARIA's DIFFUSION DELAY */
    DL_TIME, DL_FB, DL_DIFF, DL_CHAR, DL_MOD, DL_MIX,
    /* REVERB: PIPAPO's hall, F1VE's plate or TIMEZONE */
    RV_ERA, RV_MIX, RV_DECAY, RV_MORPH, RV_PRE,
    /* SOLARIUM's FX (the dual effector) */
    SX_L, SX_R, SX_X, SX_Y, SX_Z, SX_MIX,
    /* HEXENKESSEL's MASTER: the compressor, the DJ filter */
    MS_THR, MS_RATIO, MS_RESP, MS_GAIN, MS_BLEND, MS_DJ,
    /* the whole */
    G_VOICES, G_GLIDE, G_UNISON, G_DETUNE, G_VINTAGE, G_BEND, G_VOLUME,
    /* stage 2: a drone that runs on its own (DROHNE, SOLARIUM-23A or FIKH-ST), SOLARIUM's touch plates on its VCOs */
    DR_SRC, DR_PROG, DR_RUN, DR_PITCH, DR_LEVEL, DR_TONE, DR_MOTION,
    PL_OCT, PL_WAVE_A, PL_WAVE_B, PL_REL, PL_LEVEL,
    FX_ORDER,                         /* the effects' order: a permutation of DIST..SOL FX (MASTER stays last) */
    DR_CUT,                           /* the drone's low-pass (added last: older projects keep their parameter numbers) */
    L_RETRIG, L2_RETRIG,              /* the LFOs start over with each key */
    LS_OCT, LS_SPLIT, LS_LEVEL,       /* LOW SPLIT: a mono bass voice under the split point (LEVEL 0: off) */
    DR_ROUTE, PL_ROUTE, PL_HOLD,      /* where the drone and the plates go (FX, DIRECT, FILTER); the plates latch */
    NP
};

enum Kind : uint8_t { K_KNOB, K_CHOICE, K_SWITCH, K_INT };

struct ParamInfo {
    const char *id, *name;
    float lo, hi, def;
    Kind kind;
    const char *const *choices;   /* (K_CHOICE: hi + 1 of them) */
};

const ParamInfo &info(int p);
const char *srcName(int s);           /* "PROBLEM 6" ... */
/* the filter's TYPE: what it means depends on whose filter sits in the slot */
int filterTypeCount(int src);
const char *filterTypeName(int src, int t);
/* the oscillators' WAVE and CHARACTER knobs: their names and what they show, by the slot's donor */
const char *waveLabel(int src);
const char *charLabel(int src);
void waveText(int src, float v, char *out, int len);   /* (src | 0x100: OSC B's wave) */
void charText(int src, float v, char *out, int len);
const char *duGroupName(int g);
const char *solFxName(int fx);        /* SOLARIUM's effector programs */
const char *solFxLabel(int fx, int k);
constexpr int NSOLFX = 24;
constexpr int NFXORDER = 6;           /* 0 DIST, 1 CHORUS, 2 LO-FI, 3 DELAY, 4 REVERB, 5 SOL FX */
void fxOrder(int index, int out[NFXORDER]);          /* the permutation's number -> the effects in order */
int fxOrderIndex(const int order[NFXORDER]);         /* and back */
enum Route { RT_FX, RT_DIRECT, RT_FILTER };
enum DroneSrc { DR_EMPTY, DR_DROHNE, DR_SOLARIUM, DR_FIKH, DR_COLLAPSE, DR_BRIDE, NDRONE };   /* (THE BRIDE: DROHNE and COLLAPSE together, a secret) */
int droneProgCount(int src);          /* the donor's programs (FIKH-ST: its algorithms) */
const char *droneProgName(int src, int prog);
} // namespace fk
