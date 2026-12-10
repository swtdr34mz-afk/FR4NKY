/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "Presets.h"
#include <cstddef>
#include <initializer_list>
#include <utility>
#include <vector>

namespace fk
{
namespace
{
using Set = std::initializer_list<std::pair<int, float>>;
/* the OSC slot's choices: 0 P6, 1 TREEGONE, 2 PIPAPO, 3 K73, 4 DURST, 5 SCH1T, 6 SOLARIUM
 * the FILTER slot's: 0 P6, 1 TREEGONE, 2 PIPAPO, 3 K73, 4 DURST, 5 SCH1T, 6 F1VE, 7 ARIA
 * REVERB: 0 empty, 1 PIPAPO hall, 2 F1VE plate, 3 TIMEZONE */
struct Def {
    const char *name;
    Set set;
};
const Def DEFS[] = {
    {"Neckbolt Brass", {{G_VOLUME, 0.73f}, {OSC_SRC, 6}, {O_WAVE_A, 0.42f}, {O_WAVE_B, 0.42f}, {O_FINE_B, 9}, {FLT_SRC, 0}, {F_CUT, 0.42f},
                        {F_RES, 0.18f}, {F_ENV, 0.42f}, {FE_A, 0.18f}, {FE_D, 0.5f}, {FE_S, 0.35f}, {AE_A, 0.12f},
                        {AE_R, 0.42f}, {PM_SPREAD, 0.6f}, {RV_SRC, 2}, {RV_MIX, 0.14f}, {RV_DECAY, 0.4f}, {DL_SRC, 0}}},
    {"Stitched Pad", {{G_VOLUME, 0.84f}, {OSC_SRC, 2}, {O_CHAR, 0.31f}, {O_WAVE_A, 0.2f}, {O_WAVE_B, 0.7f}, {O_FINE_B, 12}, {FLT_SRC, 6},
                      {F_TYPE, 0}, {F_CUT, 0.5f}, {F_RES, 0.25f}, {F_SPREAD, 0.45f}, {F_ENV, 0.15f}, {AE_A, 0.62f},
                      {AE_R, 0.66f}, {FE_A, 0.6f}, {MOD_SRC, 1}, {M1_SRC, MS_LFO2}, {M1_DST, MD_WAVE_A}, {M1_AMT, 0.5f},
                      {L2_RATE, 0.2f}, {CH_MIX, 0.45f}, {RV_SRC, 3}, {RV_MIX, 0.24f}, {RV_DECAY, 0.6f}}},
    {"Igor Bass", {{G_VOLUME, 0.47f}, {OSC_SRC, 3}, {O_WAVE_A, 0.4f}, {O_WAVE_B, 0.55f}, {O_TUNE_B, -12}, {O_FINE_B, 4}, {O_CHAR, 0.55f},
                   {O_SUB, 0.6f}, {FLT_SRC, 3}, {F_TYPE, 3}, {F_CUT, 0.3f}, {F_RES, 0.3f}, {F_ENV, 0.5f}, {F_DRIVE, 0.35f},
                   {FE_D, 0.38f}, {FE_S, 0.1f}, {AE_R, 0.25f}, {G_GLIDE, 0.12f}, {CH_SRC, 0}, {DL_SRC, 0}, {RV_SRC, 0},
                   {DS_SRC, 1}, {DS_AMT, 0.25f}, {PM_SPREAD, 0.1f}}},
    {"Poly Mod Bells", {{G_VOLUME, 0.85f}, {OSC_SRC, 0}, {O_WAVE_A, 0.1f}, {O_WAVE_B, 0.0f}, {O_TUNE_B, 19}, {O_FINE_B, 0}, {O_MIX, 0.25f},
                        {FLT_SRC, 0}, {F_CUT, 0.6f}, {F_ENV, 0.3f}, {PM_OSCB, 0.55f}, {PM_FENV, 0.2f}, {PM_FREQ, 1},
                        {AE_D, 0.62f}, {AE_S, 0.0f}, {AE_R, 0.6f}, {FE_D, 0.55f}, {FE_S, 0.0f}, {DL_MIX, 0.18f},
                        {RV_SRC, 3}, {RV_MIX, 0.18f}, {RV_ERA, 3}}},
    {"Graveyard Keys", {{G_VOLUME, 0.62f}, {OSC_SRC, 1}, {O_WAVE_A, 0.25f}, {O_WAVE_B, 0.1f}, {O_FINE_B, 6}, {FLT_SRC, 1}, {F_TYPE, 0},
                        {F_CUT, 0.48f}, {F_RES, 0.12f}, {F_ENV, 0.35f}, {FE_D, 0.48f}, {FE_S, 0.2f}, {AE_D, 0.6f},
                        {AE_S, 0.4f}, {LF_SRC, 1}, {LF_WOW, 0.45f}, {LF_DEPTH, 0.35f}, {LF_DRIVE, 0.25f}, {DL_SRC, 0},
                        {RV_SRC, 2}, {RV_MIX, 0.12f}}},
    {"Voltage Lead", {{G_VOLUME, 0.45f}, {OSC_SRC, 5}, {O_WAVE_A, 0.95f}, {O_WAVE_B, 0.05f}, {O_CHAR, 0.45f}, {O_FINE_B, -8}, {O_MIX, 0.3f},
                      {FLT_SRC, 2}, {F_TYPE, 1}, {F_CUT, 0.56f}, {F_RES, 0.35f}, {F_ENV, 0.3f}, {F_DRIVE, 0.35f},
                      {F_POST, 0.3f}, {G_GLIDE, 0.18f}, {DL_MIX, 0.2f}, {DL_TIME, 0.7f}, {RV_SRC, 3}, {RV_MIX, 0.1f},
                      {L_PITCH, 0.08f}, {L_RATE, 0.55f}}},
    {"Bolted Strings", {{G_VOLUME, 0.83f}, {OSC_SRC, 6}, {O_WAVE_A, 0.4f}, {O_WAVE_B, 0.6f}, {O_FINE_B, 14}, {FLT_SRC, 5}, {F_CUT, 0.52f},
                        {F_RES, 0.1f}, {F_ENV, 0.12f}, {F_DRIVE, 0.2f}, {AE_A, 0.5f}, {AE_R, 0.6f}, {CH_TYPE, 2},
                        {CH_MIX, 0.55f}, {RV_SRC, 1}, {RV_MIX, 0.2f}, {RV_DECAY, 0.55f}, {G_UNISON, 1}, {G_DETUNE, 0.35f}}},
    {"Bride Choir", {{G_VOLUME, 0.55f}, {OSC_SRC, 4}, {O_CHAR, 0.6f}, {O_WAVE_A, 0.3f}, {O_WAVE_B, 0.6f}, {O_FINE_B, 10}, {FLT_SRC, 4},
                     {F_TYPE, 4}, {F_CUT, 0.55f}, {F_RES, 0.4f}, {F_ENV, 0.1f}, {AE_A, 0.55f}, {AE_R, 0.62f},
                     {MOD_SRC, 1}, {M1_SRC, MS_LFO2}, {M1_DST, MD_WAVE_A}, {M1_AMT, 0.4f}, {L2_RATE, 0.25f},
                     {RV_SRC, 3}, {RV_ERA, 1}, {RV_MIX, 0.26f}, {RV_DECAY, 0.65f}, {DL_SRC, 0}}},
    {"Thunder Pluck", {{G_VOLUME, 1.00f}, {OSC_SRC, 0}, {O_WAVE_A, 0.5f}, {O_WAVE_B, 0.33f}, {O_TUNE_B, 12}, {FLT_SRC, 0}, {F_CUT, 0.32f},
                       {F_RES, 0.35f}, {F_ENV, 0.6f}, {FE_D, 0.32f}, {FE_S, 0.0f}, {AE_D, 0.45f}, {AE_S, 0.0f},
                       {AE_R, 0.35f}, {DL_MIX, 0.22f}, {DL_FB, 0.45f}, {DL_TIME, 0.6f}, {RV_SRC, 0}, {PM_SPREAD, 0.8f}}},
    {"Monster Mash", {{G_VOLUME, 0.99f}, {OSC_SRC, 6}, {O_WAVE_A, 0.6f}, {O_WAVE_B, 0.3f}, {O_FM, 0.25f}, {O_TUNE_B, 7}, {FLT_SRC, 1},
                      {F_TYPE, 2}, {F_CUT, 0.45f}, {F_RES, 0.45f}, {F_ENV, 0.4f}, {MOD_SRC, 1}, {M1_SRC, MS_LFO2},
                      {M1_DST, MD_CUTOFF}, {M1_AMT, 0.35f}, {L2_RATE, 0.45f}, {L2_SHAPE, 4}, {SX_SRC, 1}, {SX_MIX, 0.3f},
                      {RV_SRC, 0}, {DL_MIX, 0.15f}}},
    {"Crypt Organ", {{G_VOLUME, 0.56f}, {OSC_SRC, 1}, {O_WAVE_A, 0.0f}, {O_WAVE_B, 0.0f}, {O_TUNE_B, 12}, {O_MIX, 0.45f}, {O_SUB, 0.4f},
                     {FLT_SRC, 1}, {F_TYPE, 0}, {F_CUT, 0.7f}, {F_ENV, 0.0f}, {AE_A, 0.02f}, {AE_S, 1.0f},
                     {AE_R, 0.3f}, {CH_TYPE, 2}, {CH_MIX, 0.5f}, {RV_SRC, 1}, {RV_MIX, 0.2f}}},
    {"Acid Lab Rat", {{G_VOLUME, 0.52f}, {OSC_SRC, 3}, {O_WAVE_A, 0.66f}, {O_MIX, 0.0f}, {FLT_SRC, 5}, {F_CUT, 0.28f}, {F_RES, 0.7f},
                      {F_ENV, 0.6f}, {F_DRIVE, 0.4f}, {FE_D, 0.3f}, {FE_S, 0.0f}, {AE_S, 0.9f}, {G_GLIDE, 0.1f},
                      {CH_SRC, 0}, {DS_SRC, 1}, {DS_AMT, 0.3f}, {DL_MIX, 0.15f}, {RV_SRC, 0}, {MS_BLEND, 0.5f}}},
    {"Wide Wavetable", {{G_VOLUME, 0.72f}, {OSC_SRC, 2}, {O_CHAR, 0.7f}, {O_WAVE_A, 0.5f}, {O_WAVE_B, 0.5f}, {O_FINE_B, 15}, {FLT_SRC, 6},
                        {F_TYPE, 0}, {F_SPREAD, 0.7f}, {F_CUT, 0.55f}, {F_RES, 0.3f}, {AE_A, 0.3f}, {AE_R, 0.5f},
                        {CH_MIX, 0.3f}, {DL_MIX, 0.16f}, {RV_SRC, 3}, {RV_MIX, 0.16f}}},
    {"Lo-Fi Hymn", {{G_VOLUME, 0.64f}, {OSC_SRC, 6}, {O_WAVE_A, 0.15f}, {O_WAVE_B, 0.2f}, {O_FINE_B, 5}, {FLT_SRC, 2}, {F_TYPE, 0},
                    {F_CUT, 0.5f}, {AE_A, 0.45f}, {AE_R, 0.6f}, {LF_SRC, 1}, {LF_WOW, 0.6f}, {LF_DEPTH, 0.5f},
                    {RV_SRC, 2}, {RV_MIX, 0.22f}, {RV_DECAY, 0.6f}}},
    {"Dungeon Sync", {{G_VOLUME, 0.72f}, {OSC_SRC, 0}, {O_WAVE_A, 0.33f}, {O_WAVE_B, 0.66f}, {O_TUNE_B, 7}, {O_SYNC, 1}, {O_MIX, 0.8f},
                      {FLT_SRC, 0}, {F_CUT, 0.55f}, {F_ENV, 0.25f}, {PM_FENV, 0.45f}, {PM_FREQ, 0}, {MOD_SRC, 1},
                      {M1_SRC, MS_FENV}, {M1_DST, MD_PITCH_B}, {M1_AMT, 0.5f}, {DL_MIX, 0.1f}, {RV_SRC, 0}}},
    {"Tape Ghost", {{F_CUT, 0.62f}, {G_VOLUME, 0.97f}, {OSC_SRC, 4}, {O_CHAR, 0.2f}, {O_WAVE_A, 0.4f}, {FLT_SRC, 5}, {F_ENV, 0.2f},
                    {AE_A, 0.25f}, {AE_R, 0.55f}, {LF_SRC, 1}, {LF_WOW, 0.7f}, {LF_DEPTH, 0.6f}, {LF_DRIVE, 0.3f},
                    {DL_MIX, 0.2f}, {DL_DIFF, 0.8f}, {RV_SRC, 1}, {RV_MIX, 0.15f}}},
};
constexpr int NDEFS = (int)(sizeof DEFS / sizeof DEFS[0]);

const std::vector<Preset> &table()
{
    static const std::vector<Preset> t = [] {
        std::vector<Preset> out((size_t)NDEFS);
        for (int i = 0; i < NDEFS; i++) {
            Preset &p = out[(size_t)i];
            p.name = DEFS[i].name;
            for (int k = 0; k < NP; k++)
                p.v[k] = info(k).def;
            for (auto &kv : DEFS[i].set)
                p.v[kv.first] = kv.second;
        }
        return out;
    }();
    return t;
}
} // namespace

int presetCount() { return NDEFS; }
const Preset &preset(int i)
{
    const auto &t = table();
    return t[(size_t)(i < 0 ? 0 : i >= NDEFS ? NDEFS - 1 : i)];
}
} // namespace fk
