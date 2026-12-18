/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* FR4NKY's engine: one voice architecture whose parts come from other plugins, each slot filled by a donor.
 *
 *   OSCILLATORS  A and B (B tunable, synced to A), a square sub an octave under A, white noise. The donor decides
 *                what the waves are and what CHARACTER does:
 *                  PROBLEM 6      the continuous wave (triangle > saw > square > narrow pulse); SLOP: its drift
 *                  TREEGONE       triangle, saw and pulse, any of them at once; PULSE W
 *                  PIPAPO         PIPAPO's 60 wavetables (five waves each, POSITION between them); TABLE
 *                  KONSEQUENT 73  the continuous wave into its driven mixer; MIX DRIVE
 *                  DURST          DURST's 219 waves in 34 groups (SCAN through the group); GROUP
 *                  SCH1T          saw, square, pulse, triangle, sine, SUPER SAW; VARIATION (pulse width, the super
 *                                 saw's detune)
 *   POLY MOD     PROBLEM 6's: the filter envelope and osc B (each bipolar) to osc A's frequency, its wave, the filter
 *   FILTER       the donor's own filter, its own types (Params.cpp), run at twice the rate
 *   the lab's    two ADSR (filter, amplifier), an LFO (to pitch, filter, wave), glide, unison, vintage
 *   EFFECTS      PIPAPO's chorus, then TIMEZONE's reverb (each slot can stay empty)
 *
 * The bits that make each donor sound as it does are the donors' own code (dsp/tg, dsp/pk, dsp/hy, dsp/tz and the
 * filters ported line by line into Engine.cpp). All calls from the audio thread. */
#pragma once
#include "HqHall.h"
#include "sr/ShimmerRoom.h"
#include "AnalogOut.h"
#include "SwtdOutStage.h"
#include "swtd_vcm.h"
#include "Params.h"
#include "tg/Dsp.h"
#include "hy/Dsp.h"
#include "Donors.h"
#include "Stage2.h"
#include <memory>
#include <vector>

namespace pk { class Fx; }
namespace f5 { class Effect; class Plate; }
namespace sol { class EffectSlot; }
struct tz_s;

namespace fk
{
constexpr int MAXV = 16, CH = 16;

class Engine
{
public:
    Engine();
    ~Engine();
    void prepare(double sampleRate, int maxBlock);
    void setParam(int p, float v) { if (p >= 0 && p < NP) P[p] = v; }
    float param(int p) const { return P[p]; }
    void noteOn(int note, float vel);
    void noteOff(int note);
    void sustain(bool on);
    void bend(float v) { bendV = v; }               /* -1..1 */
    void modWheel(float v) { mwV = v; }             /* 0..1 */
    void cutoffCC(float v) { ccCut = (v - 0.5f) * 6.0f; }   /* CC 74, 0..1: octaves round the knob */
    void allOff();
    void panic();
    void render(float *L, float *R, int n);
    int voicesSounding() const;
    float voiceLevel(int v) const { return v >= 0 && v < MAXV && V[v].on ? V[v].ae : 0.0f; }
    float lfoShown() const { return lfoOut; }

private:
    struct Voice {
        bool on = false, gate = false, sus = false;
        int note = -1, id = -1;
        float vel = 0.0f, p = 60.0f, t = 60.0f, det = 0.0f, pan = 0.0f, ug = 1.0f;
        tg::Osc oa, ob, sub, ss[6];
        float pha = 0.0f, phb = 0.0f, phs[6] = {};
        float yr[7] = {}, yrHx = 0.0f, yrHy = 0.0f, yrT[3] = {}, yrN = 0.0f, yrN2 = 0.0f, yrNs[2] = {}, yrFl = 0.0f;   /* (YR-1998's oscillators) */
        float yrFb[4096] = {};                           /* (its FEEDBACK oscillator's line) */
        int yrFw = 0;
        float fe = 0.0f, ae = 0.0f;
        int fst = 0, ast = 0;
        float s[8] = {}, ty[4] = {}, ffb = 0.0f;
        float s2[4] = {}, ty2[4] = {}, ffb2 = 0.0f;   /* (ARIA's second ladder) */
        hy::Svf a, b;
        tg::HalfBand hb, hb2;
        float adu = 0.0f;                                /* (the anti-aliased drive stages' last input) */
        float emph = 0.0f, deemph = 0.0f;               /* (PIPAPO's POST DRIVE) */
        float l2ph = 0.0f, l2sh = 0.0f;                 /* (F1VE's LFO 2) */
        int slot = 0;
        float obLast = 0.0f;
        float vr[6] = {};
        float drift = 0.0f, driftT = 0.0f;
        uint32_t seed = 1, age = 0;
        float fade = 1.0f;
        bool pend = false;
        int pnote = -1, pid = -1;
        float pvel = 0.0f, pdet = 0.0f, ppan = 0.0f, pug = 1.0f;
        float cutPrev = 0.0f;
        bool cutOk = false;
        float resA = -1.0f, resB = 0.0f;   /* RESONANCE eased in two stages (12 ms each: no stairs, as the donors' knobs now) */
        float drvPrev = -1.0f, drvNow = 0.0f;   /* DRIVE as this voice hears it: ramped over each chunk (no zipper) */
        int fsrc = -1, ftype = -1;
    };
    void start(Voice &v, int note, float vel, float det, float pan, float ug, int id);
    void trigger(int note, float vel, float det, float pan, float ug, int id);
    void voiceRender(Voice &v, float *L, float *R, int n, const float *lfo);
    float filter(Voice &v, int src, int type, float x, float hz, float fs, float res);
    float ariaLadder(float *y, float *ty, float &fbz, float x, float g, float k, bool hp);
    void fxRender(float *L, float *R, int n);

    float P[NP];
    Voice V[MAXV + 1];                              /* (the last: LOW SPLIT's bass) */
    float sr = 44100.0f;
    const float *tab = nullptr;
    uint32_t ageN = 0, noiseSeed = 0x2545F491u, lfoSeed = 0x9E3779B9u, idN = 0;
    float bendV = 0.0f, mwV = 0.0f, ccCut = 0.0f, bendS = 0.0f, mwS = 0.0f;
    bool susOn = false;
    float lfoPh = 0.0f, lfoSh = 0.0f, lfoOut = 0.0f;
    int lastNote = -1;
    std::unique_ptr<pk::Fx> chorus, hall;
    HqHall hqHall;                               /* (PIPAPO's hall, made anew) */
    AnalogOut analog;                            /* (the output stage) */
    swtdout::AnalogOut guard;                    /* (the high guard and the limiter at the end, as OBERBUERGERMEISTER's) */
    swtd_vcm_card_t vcm[MAXV] = {};
    float vcmAmt = -1.0f;
    std::unique_ptr<f5::Effect> lofi, chorusF5;
    /* PROBLEM 6's chorus (its FX A): two bucket brigades swept by one triangle a quarter apart, their highs dulled,
     * crossed into the other side */
    struct P6Chorus {
        std::vector<float> l, r;
        unsigned w = 0;
        float ph = 0.0f, lpl = 0.0f, lpr = 0.0f;
        void clear() { std::fill(l.begin(), l.end(), 0.0f), std::fill(r.begin(), r.end(), 0.0f), w = 0, lpl = lpr = 0.0f; }
    } chP6;
    std::unique_ptr<f5::Plate> plate;
    std::unique_ptr<sol::EffectSlot> solFx[2];
public:
    Stage2 stage2;                                  /* the drone and the touch plates */
private:
    dn::DrumDist dist;
    dn::DiffusionDelay delay;
    dn::Compressor comp;
    dn::DjFilter dj;
    tz_s *reverb = nullptr;
    ShimmerRoom shimmer;                            /* (SCHALL&RAUM in the REVERB slot) */
    float dlMixSm = 0.0f, sxMixSm = 0.0f;           /* (the mixes as heard: gliding to the knob) */
    int chWas = 0, rvWas = 0, rvEra = -1, lfWas = 0, dlWas = 0, sxWas = 0;
    std::vector<float> tL, tR;
    std::vector<float> dirL, dirR, fltL, fltR;      /* (the drone's and the plates' DIRECT and FILTER buses) */
    Voice routeV[2];                                /* (FILTER route: the filter's second copy, left and right) */
    float routeOct = 5.0f;
    void routeFilter(float *l, float *r, int m);
public:
    float compReduction() const { return comp.reductionDb(); }
};
} // namespace fk
