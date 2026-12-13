/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "Params.h"
#include "hy/Waves.h"
#include "pk/Wavetables.h"
#include "sol/solaris.h"
#include <cmath>
#include <cstdio>

namespace fk
{
namespace
{
const char *const SRC_NAMES[NSRC] = {"PROBLEM 6", "TREEGONE", "PIPAPO", "KONSEQUENT 73", "DURST", "SCH1T",
                                     "SOLARIUM-23A", "F1VE", "CRUISE", "YR-1998", "DR34MLESS", "MATRATZE"};
const int OSC_OF[NOSC_SRC] = {S_P6, S_TG, S_PP, S_K37, S_DU, S_YR, S_SOL, S_DR};   /* (YR-1998's oscillators in SCH1T's place) */
const int FLT_OF[NFLT_SRC] = {S_P6, S_TG, S_PP, S_K37, S_DU, S_F5, S_AR, S_MT};   /* (SCH1T's filter taken out)*/
const char *const C_OSC[] = {"PROBLEM 6", "TREEGONE", "PIPAPO", "KONSEQUENT 73", "DURST", "YR-1998", "SOLARIUM-23A", "DR34MLESS"};
const char *const C_FLT[] = {"PROBLEM 6", "TREEGONE", "PIPAPO", "KONSEQUENT 73", "DURST", "F1VE", "CRUISE", "MATRATZE"};
const char *const C_PM[] = {"EMPTY", "PROBLEM 6"};
const char *const C_MOD[] = {"EMPTY", "F1VE"};
const char *const C_DS[] = {"EMPTY", "DRUMFRUIT"};
const char *const C_CH[] = {"EMPTY", "PIPAPO", "PROBLEM 6", "F1VE"};
const char *const C_LF[] = {"EMPTY", "F1VE"};
const char *const C_DL[] = {"EMPTY", "CRUISE"};
const char *const C_RV[] = {"EMPTY", "PIPAPO HALL", "F1VE PLATE", "TIMEZONE", "SCHALL&RAUM"};
const char *const C_SX[] = {"EMPTY", "SOLARIUM-23A"};
const char *const C_MS[] = {"EMPTY", "HEXENKESSEL"};
const char *const C_ROUTE[] = {"FX", "DIRECT", "FILTER"};
const char *const C_DR[] = {"EMPTY", "DROHNE", "SOLARIUM-23A", "FIKH-ST", "COLLAPSE", "THE BRIDE"};
const char *const C_MSRC[] = {"OFF", "LFO 1", "LFO 2", "FILTER ENV", "AMP ENV", "VELOCITY", "MOD WHEEL", "KEY", "OSC B", "NOISE"};
const char *const C_MDST[] = {"OFF", "PITCH", "PITCH A", "PITCH B", "WAVE A", "WAVE B", "CUTOFF", "RESONANCE", "OSC MIX", "FM",
                              "AMP", "PAN"};
const char *const C_L2[] = {"TRIANGLE", "SAW", "REV SAW", "SQUARE", "S&H"};
const char *const C_RESP[] = {"FAST", "MEDIUM", "SLOW"};
const char *const *solNames();
const char *const C_TYPE[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
const char *const C_LFO[] = {"TRIANGLE", "SAW", "SQUARE", "S&H", "SINE"};
const char *const C_CHT[] = {"I", "II", "ENSEMBLE"};
const char *const C_CHM[] = {"CHORUS", "FLANGER", "PHLANGER"};
const char *const C_ERA[] = {"KLAR", "NEON", "KONFETTI", "CHROM", "STERNSTAUB"};
const char *const C_VOICES[] = {"8", "16"};

const ParamInfo P[NP] = {
    {"osc_src", "OSC Donor", 0, 7, 0, K_CHOICE, C_OSC},
    {"flt_src", "FILTER Donor", 0, 7, 3, K_CHOICE, C_FLT},
    {"pm_src", "POLY MOD Slot", 0, 1, 1, K_CHOICE, C_PM},
    {"mod_src", "MOD Slot", 0, 1, 1, K_CHOICE, C_MOD},
    {"ds_src", "DISTORTION Slot", 0, 1, 0, K_CHOICE, C_DS},
    {"ch_src", "CHORUS Slot", 0, 3, 2, K_CHOICE, C_CH},
    {"lf_src", "LO-FI Slot", 0, 1, 0, K_CHOICE, C_LF},
    {"dl_src", "DELAY Slot", 0, 1, 1, K_CHOICE, C_DL},
    {"rv_src", "REVERB Slot", 0, 4, 1, K_CHOICE, C_RV},
    {"sx_src", "SOLARIUM FX Slot", 0, 1, 0, K_CHOICE, C_SX},
    {"ms_src", "MASTER Slot", 0, 1, 1, K_CHOICE, C_MS},

    {"o_wave_a", "Osc A Wave", 0, 1, 0.33f, K_KNOB, nullptr},
    {"o_wave_b", "Osc B Wave", 0, 1, 0.66f, K_KNOB, nullptr},
    {"o_char", "Osc Character", 0, 1, 0.5f, K_KNOB, nullptr},
    {"o_tune_b", "Osc B Tune", -24, 24, 0, K_INT, nullptr},
    {"o_fine_b", "Osc B Fine", -50, 50, 7, K_KNOB, nullptr},
    {"o_mix", "Osc Mix A/B", 0, 1, 0.5f, K_KNOB, nullptr},
    {"o_sync", "Osc Sync", 0, 1, 0, K_SWITCH, nullptr},
    {"o_fm", "FM A > B", 0, 1, 0, K_KNOB, nullptr},
    {"o_sub", "Sub Level", 0, 1, 0, K_KNOB, nullptr},
    {"o_noise", "Noise Level", 0, 1, 0, K_KNOB, nullptr},
    {"o_oct", "Octave", -2, 2, 0, K_INT, nullptr},

    {"f_type", "Filter Type", 0, 7, 0, K_CHOICE, C_TYPE},
    {"f_cut", "Cutoff", 0, 1, 0.55f, K_KNOB, nullptr},
    {"f_res", "Resonance", 0, 1, 0.25f, K_KNOB, nullptr},
    {"f_env", "Filter Env Amount", -1, 1, 0.35f, K_KNOB, nullptr},
    {"f_key", "Key Track", 0, 1, 0.5f, K_KNOB, nullptr},
    {"f_drive", "Drive", 0, 1, 0.15f, K_KNOB, nullptr},
    {"f_post", "Post Drive", 0, 1, 0.0f, K_KNOB, nullptr},
    {"f_spread", "Stereo Spread", -1, 1, 0.25f, K_KNOB, nullptr},
    {"f_vel", "Filter Velocity", 0, 1, 0.3f, K_KNOB, nullptr},

    {"fe_a", "Filter Env Attack", 0, 1, 0.0f, K_KNOB, nullptr},
    {"fe_d", "Filter Env Decay", 0, 1, 0.45f, K_KNOB, nullptr},
    {"fe_s", "Filter Env Sustain", 0, 1, 0.3f, K_KNOB, nullptr},
    {"fe_r", "Filter Env Release", 0, 1, 0.4f, K_KNOB, nullptr},
    {"ae_a", "Amp Env Attack", 0, 1, 0.0f, K_KNOB, nullptr},
    {"ae_d", "Amp Env Decay", 0, 1, 0.5f, K_KNOB, nullptr},
    {"ae_s", "Amp Env Sustain", 0, 1, 0.8f, K_KNOB, nullptr},
    {"ae_r", "Amp Env Release", 0, 1, 0.4f, K_KNOB, nullptr},
    {"a_vel", "Amp Velocity", 0, 1, 0.5f, K_KNOB, nullptr},
    {"l_rate", "LFO Rate", 0, 1, 0.45f, K_KNOB, nullptr},
    {"l_shape", "LFO Shape", 0, 4, 0, K_CHOICE, C_LFO},
    {"l_pitch", "LFO > Pitch", 0, 1, 0, K_KNOB, nullptr},
    {"l_filt", "LFO > Filter", 0, 1, 0, K_KNOB, nullptr},
    {"l_wave", "LFO > Wave", 0, 1, 0, K_KNOB, nullptr},

    {"pm_fenv", "Poly Mod Filter Env", -1, 1, 0, K_KNOB, nullptr},
    {"pm_oscb", "Poly Mod Osc B", -1, 1, 0, K_KNOB, nullptr},
    {"pm_freq", "Poly Mod > Freq A", 0, 1, 1, K_SWITCH, nullptr},
    {"pm_wave", "Poly Mod > Wave A", 0, 1, 0, K_SWITCH, nullptr},
    {"pm_filt", "Poly Mod > Filter", 0, 1, 0, K_SWITCH, nullptr},
    {"pm_spread", "Pan Spread", 0, 1, 0.5f, K_KNOB, nullptr},

    {"l2_rate", "LFO 2 Rate", 0, 1, 0.5f, K_KNOB, nullptr},
    {"l2_shape", "LFO 2 Shape", 0, 4, 0, K_CHOICE, C_L2},
    {"m1_src", "Mod 1 Source", 0, NMODSRC - 1, MS_LFO2, K_CHOICE, C_MSRC},
    {"m1_dst", "Mod 1 Destination", 0, NMODDST - 1, MD_WAVE_A, K_CHOICE, C_MDST},
    {"m1_amt", "Mod 1 Amount", -1, 1, 0.0f, K_KNOB, nullptr},
    {"m2_src", "Mod 2 Source", 0, NMODSRC - 1, MS_VEL, K_CHOICE, C_MSRC},
    {"m2_dst", "Mod 2 Destination", 0, NMODDST - 1, MD_CUTOFF, K_CHOICE, C_MDST},
    {"m2_amt", "Mod 2 Amount", -1, 1, 0.0f, K_KNOB, nullptr},
    {"m3_src", "Mod 3 Source", 0, NMODSRC - 1, MS_WHEEL, K_CHOICE, C_MSRC},
    {"m3_dst", "Mod 3 Destination", 0, NMODDST - 1, MD_FM, K_CHOICE, C_MDST},
    {"m3_amt", "Mod 3 Amount", -1, 1, 0.0f, K_KNOB, nullptr},
    {"m4_src", "Mod 4 Source", 0, NMODSRC - 1, MS_OFF, K_CHOICE, C_MSRC},
    {"m4_dst", "Mod 4 Destination", 0, NMODDST - 1, MD_OFF, K_CHOICE, C_MDST},
    {"m4_amt", "Mod 4 Amount", -1, 1, 0.0f, K_KNOB, nullptr},

    {"ds_amt", "Distortion", 0, 1, 0.3f, K_KNOB, nullptr},

    {"ch_type", "Chorus Type", 0, 2, 1, K_CHOICE, C_CHT},
    {"ch_mode", "Chorus Mode", 0, 2, 0, K_CHOICE, C_CHM},
    {"ch_rate", "Chorus Rate", 0, 1, 0.35f, K_KNOB, nullptr},
    {"ch_depth", "Chorus Depth", 0, 1, 0.5f, K_KNOB, nullptr},
    {"ch_fb", "Chorus Feedback", 0, 1, 0.0f, K_KNOB, nullptr},
    {"ch_mix", "Chorus Level", 0, 1, 0.35f, K_KNOB, nullptr},

    {"lf_wow", "Lo-Fi Wow", 0, 1, 0.4f, K_KNOB, nullptr},
    {"lf_depth", "Lo-Fi Depth", 0, 1, 0.4f, K_KNOB, nullptr},
    {"lf_drive", "Lo-Fi Drive", 0, 1, 0.2f, K_KNOB, nullptr},

    {"dl_time", "Delay Time", 0, 1, 0.62f, K_KNOB, nullptr},
    {"dl_fb", "Delay Feedback", 0, 1, 0.35f, K_KNOB, nullptr},
    {"dl_diff", "Delay Diffusion", 0, 1, 0.5f, K_KNOB, nullptr},
    {"dl_char", "Delay Character", 0, 1, 0.42f, K_KNOB, nullptr},
    {"dl_mod", "Delay Chorus", 0, 1, 0.3f, K_KNOB, nullptr},
    {"dl_mix", "Delay Mix", 0, 1, 0.12f, K_KNOB, nullptr},

    {"rv_era", "Reverb Era", 0, 4, 0, K_CHOICE, C_ERA},
    {"rv_mix", "Reverb Mix", 0, 1, 0.18f, K_KNOB, nullptr},
    {"rv_decay", "Reverb Decay", 0, 1, 0.45f, K_KNOB, nullptr},
    {"rv_morph", "Reverb Morph", 0, 1, 0.4f, K_KNOB, nullptr},
    {"rv_pre", "Reverb Pre-Delay", 0, 1, 0.15f, K_KNOB, nullptr},

    {"sx_l", "Solarium FX Left", 0, NSOLFX - 1, 0, K_CHOICE, nullptr},
    {"sx_r", "Solarium FX Right", 0, NSOLFX - 1, 1, K_CHOICE, nullptr},
    {"sx_x", "Solarium FX X", 0, 1, 0.5f, K_KNOB, nullptr},
    {"sx_y", "Solarium FX Y", 0, 1, 0.5f, K_KNOB, nullptr},
    {"sx_z", "Solarium FX Z", 0, 1, 0.5f, K_KNOB, nullptr},
    {"sx_mix", "Solarium FX Blend", 0, 1, 0.35f, K_KNOB, nullptr},

    {"ms_thr", "Comp Threshold", 0, 1, 0.7f, K_KNOB, nullptr},
    {"ms_ratio", "Comp Ratio", 0, 1, 0.35f, K_KNOB, nullptr},
    {"ms_resp", "Comp Response", 0, 2, 1, K_CHOICE, C_RESP},
    {"ms_gain", "Comp Gain", 0, 1, 0.1f, K_KNOB, nullptr},
    {"ms_blend", "Comp Blend", 0, 1, 0.0f, K_KNOB, nullptr},
    {"ms_dj", "DJ Filter", 0, 1, 0.5f, K_KNOB, nullptr},

    {"g_voices", "Voices", 0, 1, 0, K_CHOICE, C_VOICES},
    {"g_glide", "Glide", 0, 1, 0, K_KNOB, nullptr},
    {"g_unison", "Unison", 0, 1, 0, K_SWITCH, nullptr},
    {"g_detune", "Unison Detune", 0, 1, 0.3f, K_KNOB, nullptr},
    {"g_vintage", "Vintage", 0, 1, 0.3f, K_KNOB, nullptr},
    {"g_bend", "Bend Range", 1, 12, 2, K_INT, nullptr},
    {"g_volume", "Volume", 0, 1, 0.7f, K_KNOB, nullptr},
    {"dr_src", "DRONE Slot", 0, 5, 0, K_CHOICE, C_DR},
    {"dr_prog", "Drone Program", 0, 63, 1, K_INT, nullptr},
    {"dr_run", "Drone Run", 0, 1, 1, K_SWITCH, nullptr},
    {"dr_pitch", "Drone Pitch", -12, 12, 0, K_INT, nullptr},
    {"dr_level", "Drone Level", 0, 1, 0.6f, K_KNOB, nullptr},
    {"dr_tone", "Drone Tone", 0, 1, 0.5f, K_KNOB, nullptr},
    {"dr_motion", "Drone Motion", 0, 1, 0.5f, K_KNOB, nullptr},
    {"pl_oct", "Plates Octave", 1, 6, 3, K_INT, nullptr},
    {"pl_wave_a", "Plates Wave A", 0, 1, 0.4f, K_KNOB, nullptr},
    {"pl_wave_b", "Plates Wave B", 0, 1, 0.55f, K_KNOB, nullptr},
    {"pl_rel", "Plates Release", 0, 1, 0.45f, K_KNOB, nullptr},
    {"pl_level", "Plates Level", 0, 1, 0.7f, K_KNOB, nullptr},
    {"fx_order", "FX Order", 0, 719, 0, K_INT, nullptr},
    {"dr_cut", "Drone Cutoff", 0, 1, 1.0f, K_KNOB, nullptr},
    {"l_retrig", "LFO Retrigger", 0, 1, 0, K_SWITCH, nullptr},
    {"l2_retrig", "LFO 2 Retrigger", 0, 1, 0, K_SWITCH, nullptr},
    {"ls_oct", "Low Split -1 Oct", 0, 1, 1, K_SWITCH, nullptr},
    {"ls_split", "Low Split Point", 24, 84, 60, K_INT, nullptr},
    {"ls_level", "Low Split Level", 0, 1, 0, K_KNOB, nullptr},
    {"dr_route", "Drone Route", 0, 2, 0, K_CHOICE, C_ROUTE},
    {"pl_route", "Plates Route", 0, 2, 0, K_CHOICE, C_ROUTE},
    {"pl_hold", "Plates Hold", 0, 1, 0, K_SWITCH, nullptr},
};

/* each donor's filter, as its own plugin offers it */
const char *const FT_P6[] = {"LP 4-POLE", "HP 2-POLE"};
const char *const FT_TG[] = {"LADDER 4P", "LADDER 2P", "OTA LP1", "SVF BAND"};
const char *const FT_PP[] = {"LP 12", "LP 24", "BP 12", "BP 24", "HP 12", "HP 24"};
const char *const FT_K37[] = {"6 dB", "12 dB", "18 dB", "24 dB"};
const char *const FT_DU[] = {"LADDER 24", "LADDER 12", "FAT 24", "3LER LP", "MS20 LP", "MS20 HP", "STN12 LP", "8-POLE"};
const char *const FT_SC[] = {"LPF -12", "LPF -24", "HPF -12", "HPF -24", "BPF", "PKG"};
const char *const FT_SOL[] = {"-"};
const char *const FT_F5[] = {"LP 4-POLE"};
const char *const FT_AR[] = {"STEREO", "STEREO HP/LP", "SERIAL", "PARALLEL"};
const char *const FT_MT[] = {"SERIES HP>LP", "STEREO", "PARALLEL"};   /* (MATRATZE's two ladders, as the Matriarch's modes) */
const char *const *const FT[NSRC] = {FT_P6, FT_TG, FT_PP, FT_K37, FT_DU, FT_SC, FT_SOL, FT_F5, FT_AR, FT_SOL, FT_SOL, FT_MT};
const int FT_N[NSRC] = {2, 4, 6, 4, 8, 6, 1, 1, 4, 1, 1, 3};

const char *const TG_WAVES[] = {"TRI", "SAW", "PULSE", "TRI+SAW", "SAW+PULSE", "TRI+PULSE", "ALL"};
const char *const SC_WAVES[] = {"SAW", "SQUARE", "PULSE", "TRI", "SINE", "SUPER SAW"};
} // namespace

const ParamInfo &info(int p)
{
    static const ParamInfo *T = [] {
        static ParamInfo t[NP];
        for (int i = 0; i < NP; i++) {
            t[i] = P[i];
            if (i == SX_L || i == SX_R)
                t[i].choices = solNames();
        }
        return t;
    }();
    return T[p < 0 ? 0 : p >= NP ? NP - 1 : p];
}
const char *srcName(int s) { return SRC_NAMES[s < 0 ? 0 : s >= NSRC ? NSRC - 1 : s]; }
int oscSrc(int c) { return OSC_OF[c < 0 ? 0 : c >= NOSC_SRC ? NOSC_SRC - 1 : c]; }
int fltSrc(int c) { return FLT_OF[c < 0 ? 0 : c >= NFLT_SRC ? NFLT_SRC - 1 : c]; }
const char *solFxName(int fx) { return sol::fxName(fx < 0 ? 0 : fx >= NSOLFX ? NSOLFX - 1 : fx); }
const char *solFxLabel(int fx, int k) { return sol::fxLabel(fx < 0 ? 0 : fx >= NSOLFX ? NSOLFX - 1 : fx, k); }
namespace
{
const char *const *solNames()
{
    static const char *n[NSOLFX];
    static bool done = false;
    if (!done) {
        for (int i = 0; i < NSOLFX; i++)
            n[i] = sol::fxName(i);
        done = true;
    }
    return n;
}
} // namespace
int filterTypeCount(int src) { return FT_N[src < 0 ? 0 : src >= NSRC ? NSRC - 1 : src]; }
const char *filterTypeName(int src, int t)
{
    src = src < 0 ? 0 : src >= NSRC ? NSRC - 1 : src;
    int n = FT_N[src];
    return FT[src][t < 0 ? 0 : t >= n ? n - 1 : t];
}
const char *duGroupName(int g) { return hy::WGROUP[g < 0 ? 0 : g >= hy::NWGROUP ? hy::NWGROUP - 1 : g].name; }

const char *waveLabel(int src)
{
    switch (src) {
    case S_PP: return "POSITION";
    case S_DU: return "SCAN";
    default: return "WAVE";
    }
}
const char *charLabel(int src)
{
    switch (src) {
    case S_P6: return "SLOP";
    case S_TG: return "PULSE W";
    case S_PP: return "TABLE";
    case S_K37: return "MIX DRIVE";
    case S_SOL: return "PULSE W";
    case S_DU: return "GROUP";
    case S_YR: return "DETUNE";
    case S_DR: return "RING MOD";
    default: return "VARIATION";
    }
}
static int stepOf(float v, int n)
{
    int i = (int)(v * (float)n);
    return i < 0 ? 0 : i >= n ? n - 1 : i;
}
void waveText(int src, float v, char *out, int len)
{
    const bool oscB = (src & 0x100) != 0;   /* (src | 0x100: OSC B's) */
    src &= 0xff;
    switch (src) {
    case S_DR: {      /* DR34MLESS: the CS-80's saw and square, the square narrowing (its PWM) */
        static const char *const N[] = {"SAW", "SAW+SQR", "SQUARE", "PULSE", "NARROW"};
        std::snprintf(out, (size_t)len, "%s", N[stepOf(v, 5)]);
        break;
    }
    case S_P6:
    case S_K37: {
        /* the continuous wave knob: triangle, saw, square, narrow pulse */
        static const char *const N[] = {"TRI", "TRI>SAW", "SAW", "SAW>SQR", "SQUARE", "PULSE", "NARROW"};
        std::snprintf(out, (size_t)len, "%s", N[stepOf(v, 7)]);
        break;
    }
    case S_TG: std::snprintf(out, (size_t)len, "%s", TG_WAVES[stepOf(v, 7)]); break;
    case S_SOL: {
        static const char *const N[] = {"SINE", "TRIANGLE", "SAW", "RAMP", "SQUARE", "PULSE"};
        std::snprintf(out, (size_t)len, "%s", N[stepOf(v, 6)]);
        break;
    }
    case S_SC: std::snprintf(out, (size_t)len, "%s", SC_WAVES[stepOf(v, 6)]); break;
    case S_YR: {      /* YR-1998: OSC 1's seven, OSC 2's four */
        static const char *const A[] = {"SUPER SAW", "TRI MOD", "NOISE", "FEEDBACK", "SQUARE", "SAW", "TRI"};
        static const char *const B[] = {"SQUARE", "SAW", "TRI", "NOISE"};
        std::snprintf(out, (size_t)len, "%s", oscB ? B[stepOf(v, 4)] : A[stepOf(v, 7)]);
        break;
    }
    default: std::snprintf(out, (size_t)len, "%d %%", (int)std::lround(v * 100.0f)); break;
    }
}
void charText(int src, float v, char *out, int len)
{
    switch (src) {
    case S_PP: std::snprintf(out, (size_t)len, "TABLE %d", stepOf(v, 60) + 1); break;
    case S_DU: std::snprintf(out, (size_t)len, "%s", duGroupName(stepOf(v, hy::NWGROUP))); break;
    default: std::snprintf(out, (size_t)len, "%d %%", (int)std::lround(v * 100.0f)); break;
    }
}
} // namespace fk

#include "dro/drohne.h"
#include "sol/solaris.h"
#include "fikh/fikh_core.h"
#include "col/ColDrone.h"
namespace fk
{
int droneProgCount(int src)
{
    switch (src) {
    case DR_DROHNE:
    case DR_BRIDE: return dro::numPresets();
    case DR_SOLARIUM: return sol::numPresets();
    case DR_FIKH: return FK_NALGO;
    case DR_COLLAPSE: return ColDrone::count();
    default: return 1;
    }
}
const char *droneProgName(int src, int prog)
{
    const int n = droneProgCount(src);
    const int k = ((prog % n) + n) % n;
    switch (src) {
    case DR_DROHNE:
    case DR_BRIDE: return dro::presetName(k);
    case DR_SOLARIUM: return sol::presetName(k);
    case DR_FIKH: return FK_ALGOS[k].name;
    case DR_COLLAPSE: return ColDrone::name(k);
    default: return "-";
    }
}
} // namespace fk

namespace fk
{
/* a permutation by its number (factorial base: 0 is DIST, CHORUS, LO-FI, DELAY, REVERB, SOL FX) */
void fxOrder(int index, int out[NFXORDER])
{
    int pool[NFXORDER] = {0, 1, 2, 3, 4, 5}, n = NFXORDER;
    int x = index < 0 ? 0 : index % 720;
    int f = 120;
    for (int k = 0; k < NFXORDER; k++) {
        const int q = x / f;
        x %= f;
        out[k] = pool[q];
        for (int j = q; j < n - 1; j++)
            pool[j] = pool[j + 1];
        n--;
        if (n > 0)
            f /= n;
    }
}
int fxOrderIndex(const int order[NFXORDER])
{
    int idx = 0, f = 120;
    bool used[NFXORDER] = {};
    for (int k = 0; k < NFXORDER; k++) {
        int r = 0;
        for (int j = 0; j < order[k]; j++)
            r += used[j] ? 0 : 1;
        used[order[k]] = true;
        idx += r * f;
        if (k < NFXORDER - 1)
            f /= (NFXORDER - 1 - k);
    }
    return idx;
}
} // namespace fk
