/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "Stage2.h"
#include "Params.h"
#include "dro/drohne.h"
#include "sol/solaris.h"
#include "fikh/FikhEngine.h"
#include "col/ColDrone.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace fk
{
namespace
{
inline float clamp01(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
/* SOLARIUM's classic drones: a semitone is this much of a TUNE knob (base * 2^(3.4 v)) */
constexpr float SOL_SEMI = 1.0f / (12.0f * 3.4f);
const int SOL_DRONE[4] = {sol::D1_T1, sol::D2_T1, sol::D4_T1, sol::D5_T1};
const int SOL_GATE[6] = {sol::D1_GATE, sol::D2_GATE, sol::D3_GATE, sol::D4_GATE, sol::D5_GATE, sol::D6_GATE};
const int SOL_TONE[4] = {sol::D1_TONE, sol::D2_TONE, sol::D4_TONE, sol::D5_TONE};
const int SOL_SWIRL[4] = {sol::D1_SWIRL, sol::D2_SWIRL, sol::D4_SWIRL, sol::D5_SWIRL};
/* how loud each donor comes out at its own volume: brought to about the voices' level */
constexpr float GAIN_DRO = 0.55f, GAIN_SOL = 0.6f, GAIN_FIKH = 0.8f, GAIN_COL = 0.5f, GAIN_PLATES = 0.6f;
} // namespace

struct Stage2::Impl {
    double sr = 48000.0;
    int maxBlock = 512;
    dro::Engine drohne;
    sol::Engine solDrone, plates;
    FikhEngine fikh;
    ColDrone col;
    double bpm = 120.0;
    std::vector<float> bl, br, cl, cr;   /* (cl/cr: THE BRIDE's second voice) */

    /* what the drone runs now */
    int src = -1, prog = -1;
    bool run = false;
    int fikhNote = -1;
    float base[512] = {};                /* the loaded program's values (the knobs move round them) */
    float level = 0.0f, levelSm = 0.0f, platesLevel = 0.0f, platesSm = 0.0f;
    int drRoute = 0, plRoute = 0;
    bool hold = false;
    bool latched[128] = {};   /* (HOLD: the notes a press left ringing) */
    /* the drone's low-pass: two state-variable stages (24 dB), a little resonance for the glassy edge drones like;
     * the cutoff glides (a slow sweep is the point with a drone), log from 30 Hz to fully open */
    float cut = 1.0f, cutSm = 1.0f, lp[2][2][2] = {};
    float pitch = 0.0f, tone = 0.5f, motion = 0.5f;
    unsigned platesHeld = 0;
    int platesOct = 3;
    int plateSounding[12];               /* the note each plate started (its octave may have moved since) */

    void loadDrone(int s, int p)
    {
        drohne.allNotesOff();
        solDrone.allNotesOff();
        fikh.allOff();
        fikhNote = -1;
        col.allOff();
        const int n = droneProgCount(s);
        const int k = ((p % n) + n) % n;
        if (s == DR_DROHNE || s == DR_BRIDE) {
            dro::presetValues(k, base);
            for (int i = 0; i < dro::NPARAMS; i++)
                drohne.set(i, base[i]);
            drohne.set(dro::BEND, 4.0f);     /* PITCH: twelve semitones either way */
            drohne.set(dro::KEYS, 0.0f);     /* each voice its own TUNE */
        } else if (s == DR_SOLARIUM) {
            sol::presetValues(k, base);
            for (int i = 0; i < sol::NPARAMS; i++)
                solDrone.set(i, base[i]);
            solDrone.set(sol::VA_VOL, 0.0f); /* the VCOs are the plates' */
            solDrone.set(sol::VB_VOL, 0.0f);
        } else if (s == DR_FIKH) {
            float pv[FK_NP];
            for (int i = 0; i < FK_NPA; i++)
                pv[i] = (float)FK_ALGOS[k].init[i] / 127.0f;
            for (int i = 0; i < FK_NPV; i++)
                pv[FK_NPA + i] = (float)FK_VERB_INIT[i] / 127.0f;
            std::copy(pv, pv + FK_NP, base);
            fikh.algo(k);
            fikh.params(pv);
        } else if (s == DR_COLLAPSE)
            col.program(k);
        if (s == DR_BRIDE)   /* (her drums: COLLAPSE's pattern of the same number) */
            col.program(k % ColDrone::count());
        src = s;
        prog = p;
        run = false;
    }

    /* the drone's own knobs, round the program's values */
    void steer()
    {
        const float t = (tone - 0.5f) * 0.9f, m = (motion - 0.5f) * 0.9f;
        if (src == DR_DROHNE || src == DR_BRIDE) {
            for (int v = 0; v < dro::NV; v++) {
                const int o = v * dro::VSTRIDE;
                const bool mod = base[dro::V1_MOD + o] >= 0.5f;
                drohne.set(dro::V1_DRONE + o, run && !mod && base[dro::V1_AMP + o] > 0.02f ? 1.0f : 0.0f);
            }
            drohne.set(dro::L_CUT, clamp01(base[dro::L_CUT] + t));
            drohne.set(dro::R_CUT, clamp01(base[dro::R_CUT] + t));
            drohne.set(dro::LFO1_RATE, clamp01(base[dro::LFO1_RATE] + m));
            drohne.set(dro::LFO2_RATE, clamp01(base[dro::LFO2_RATE] + m));
            drohne.bend(pitch / 12.0f);
        } else if (src == DR_SOLARIUM) {
            for (int g : SOL_GATE)
                solDrone.set(g, run ? 1.0f : 0.0f);
            for (int d = 0; d < 4; d++) {
                for (int k = 0; k < 5; k++)
                    solDrone.set(SOL_DRONE[d] + k, clamp01(base[SOL_DRONE[d] + k] + pitch * SOL_SEMI));
                solDrone.set(SOL_TONE[d], clamp01(base[SOL_TONE[d]] + t));
                solDrone.set(SOL_SWIRL[d], clamp01(base[SOL_SWIRL[d]] + m));
            }
            solDrone.set(sol::ORBIT_RATE, clamp01(base[sol::ORBIT_RATE] + m * 0.6f));
        } else if (src == DR_FIKH) {
            float pv[FK_NP];
            std::copy(base, base + FK_NP, pv);
            pv[P_MORPH] = clamp01(base[P_MORPH] + t);
            pv[P_WARP] = clamp01(base[P_WARP] + m);
            fikh.params(pv);
            fikh.hold(run);
            const int note = 48 + (int)std::lround(pitch);
            if (run && note != fikhNote) {
                fikh.noteOn(note, 100);
                if (fikhNote >= 0 && fikhNote != note)
                    fikh.noteOff(fikhNote);
                fikhNote = note;
            } else if (!run && fikhNote >= 0) {
                fikh.noteOff(fikhNote);
                fikhNote = -1;
            }
        } else if (src == DR_COLLAPSE)
            col.set(run, pitch, tone, motion, bpm);
        if (src == DR_BRIDE)
            col.set(run, pitch, tone, motion, bpm);
    }
};

Stage2::Stage2() : d(std::make_unique<Impl>())
{
    for (auto &v : plateVel)
        v.store(0.8f);
    for (auto &p : d->plateSounding)
        p = -1;
}
Stage2::~Stage2() = default;

void Stage2::prepare(double sampleRate, int maxBlock)
{
    d->sr = sampleRate;
    d->maxBlock = std::max(16, maxBlock);
    d->drohne.prepare(sampleRate);
    d->solDrone.prepare(sampleRate);
    d->plates.prepare(sampleRate);
    d->fikh.setSampleRate(sampleRate);
    d->fikh.reset();
    d->col.prepare(sampleRate);
    d->cl.assign((size_t)d->maxBlock, 0.0f);
    d->cr.assign((size_t)d->maxBlock, 0.0f);
    d->bl.assign((size_t)d->maxBlock, 0.0f);
    d->br.assign((size_t)d->maxBlock, 0.0f);
    /* the plates' engine: only its VCOs, played by the plates; every drone silent */
    for (int g : SOL_GATE)
        d->plates.set(g, 0.0f);
    for (int v : {sol::D1_VOL, sol::D2_VOL, sol::D3_VOL, sol::D4_VOL, sol::D5_VOL, sol::D6_VOL})
        d->plates.set(v, 0.0f);
    d->plates.set(sol::VA_A, 0.12f);
    d->plates.set(sol::VB_A, 0.12f);
    d->plates.set(sol::VA_VOL, 0.7f);
    d->plates.set(sol::VB_VOL, 0.6f);
    d->src = -1;
}

void Stage2::update(const float *P)
{
    const int s = (int)std::lround(P[DR_SRC]), p = (int)std::lround(P[DR_PROG]);
    if (s != d->src || (s != DR_EMPTY && p != d->prog))
        d->loadDrone(s, p);
    d->run = P[DR_RUN] >= 0.5f && s != DR_EMPTY;
    d->pitch = P[DR_PITCH];
    d->tone = P[DR_TONE];
    d->motion = P[DR_MOTION];
    d->level = s == DR_EMPTY ? 0.0f : P[DR_LEVEL] * P[DR_LEVEL];
    d->cut = P[DR_CUT];
    d->steer();

    d->plates.set(sol::VA_WAVE, P[PL_WAVE_A]);
    d->plates.set(sol::VB_WAVE, P[PL_WAVE_B]);
    d->plates.set(sol::VA_R, P[PL_REL]);
    d->plates.set(sol::VB_R, P[PL_REL]);
    d->platesLevel = P[PL_LEVEL] * P[PL_LEVEL];
    d->platesOct = (int)std::lround(P[PL_OCT]);
    d->drRoute = std::clamp((int)std::lround(P[DR_ROUTE]), 0, 2);
    d->plRoute = std::clamp((int)std::lround(P[PL_ROUTE]), 0, 2);
    const bool hold = P[PL_HOLD] >= 0.5f;
    if (d->hold && !hold)   /* (HOLD off: what it held lets go) */
        for (int k = 0; k < 128; k++)
            if (d->latched[k])
                d->plates.noteOff(k, true), d->latched[k] = false;
    d->hold = hold;

    /* the panel's plates: what changed since the last block */
    const unsigned now = platesDown.load();
    const unsigned diff = now ^ d->platesHeld;
    for (int i = 0; i < 12; i++) {
        if (!(diff & (1u << i)))
            continue;
        if (hold) {   /* HOLD: a press starts the note or stops it, letting go does nothing */
            if (now & (1u << i)) {
                const int note = std::clamp(12 * (d->platesOct + 1) + i, 0, 127);
                if (d->latched[note])
                    d->plates.noteOff(note, true), d->latched[note] = false;
                else
                    d->plates.noteOn(note, plateVel[i].load(), true), d->latched[note] = true;
            }
            continue;
        }
        if (now & (1u << i)) {
            const int note = 12 * (d->platesOct + 1) + i;
            d->plateSounding[i] = note;
            d->plates.noteOn(note, plateVel[i].load(), true);
        } else if (d->plateSounding[i] >= 0) {
            d->plates.noteOff(d->plateSounding[i], true);
            d->plateSounding[i] = -1;
        }
    }
    d->platesHeld = now;
    unsigned lit = 0;   /* (the panel lights the plates HOLD keeps ringing) */
    for (int i = 0; i < 12; i++)
        if (d->latched[std::clamp(12 * (d->platesOct + 1) + i, 0, 127)])
            lit |= 1u << i;
    platesLatched.store(lit);
}

void Stage2::plateNote(int note, float vel)
{
    if (d->hold && note >= 0 && note < 128) {   /* HOLD over MIDI too: a key starts or stops, the release does nothing */
        if (vel > 0.0f) {
            if (d->latched[note])
                d->plates.noteOff(note, true), d->latched[note] = false;
            else
                d->plates.noteOn(note, vel, true), d->latched[note] = true;
        }
        return;
    }
    if (vel > 0.0f)
        d->plates.noteOn(note, vel, true);
    else
        d->plates.noteOff(note, true);
}

void Stage2::allOff()
{
    d->drohne.allNotesOff();
    d->solDrone.allNotesOff();
    d->plates.allNotesOff();
    std::fill(std::begin(d->latched), std::end(d->latched), false);
    d->fikh.allOff();
    d->fikhNote = -1;
    d->col.allOff();
}

void Stage2::tempo(double bpm, double ppq, bool playing)
{
    d->drohne.tempo(bpm);
    d->drohne.position(ppq, playing);
    d->solDrone.tempo(bpm);
    d->solDrone.position(ppq, playing);
    if (bpm > 0.0)
        d->bpm = bpm;
}

void Stage2::render(float *L0, float *R0, float *DL, float *DR, float *FL, float *FR, int n)
{
    auto &x = *d;
    float *busL[3] = {L0, DL, FL}, *busR[3] = {R0, DR, FR};
    float peak = 0.0f;
    for (int o = 0; o < n; o += x.maxBlock) {
        const int m = std::min(x.maxBlock, n - o);
        /* the drone (only the one in the slot runs; the others cost nothing) */
        const float target = x.level;
        if (x.src != DR_EMPTY || x.levelSm > 1e-5f) {
            float *L = busL[x.drRoute], *R = busR[x.drRoute];
            std::fill(x.bl.begin(), x.bl.begin() + m, 0.0f);
            std::fill(x.br.begin(), x.br.begin() + m, 0.0f);
            float g = 0.0f;
            if (x.src == DR_DROHNE)
                x.drohne.render(x.bl.data(), x.br.data(), m), g = GAIN_DRO;
            else if (x.src == DR_SOLARIUM)
                x.solDrone.render(x.bl.data(), x.br.data(), m), g = GAIN_SOL;
            else if (x.src == DR_FIKH)
                x.fikh.render(x.bl.data(), x.br.data(), m), g = GAIN_FIKH;
            else if (x.src == DR_COLLAPSE)
                x.col.render(x.bl.data(), x.br.data(), m), g = GAIN_COL;
            else if (x.src == DR_BRIDE) {   /* (DROHNE's bed, COLLAPSE's drums over it) */
                x.drohne.render(x.bl.data(), x.br.data(), m);
                std::fill(x.cl.begin(), x.cl.begin() + m, 0.0f);
                std::fill(x.cr.begin(), x.cr.begin() + m, 0.0f);
                x.col.render(x.cl.data(), x.cr.data(), m);
                for (int s = 0; s < m; s++) {
                    x.bl[(size_t)s] = x.bl[(size_t)s] * (GAIN_DRO * 0.75f) + x.cl[(size_t)s] * (GAIN_COL * 0.75f);
                    x.br[(size_t)s] = x.br[(size_t)s] * (GAIN_DRO * 0.75f) + x.cr[(size_t)s] * (GAIN_COL * 0.75f);
                }
                g = 1.0f;
            }
            const float k = 1.0f - std::exp(-(float)m / (0.03f * (float)x.sr));
            const float kc = 1.0f - std::exp(-1.0f / (0.12f * (float)x.sr));   /* (the cutoff's glide: ~120 ms) */
            const float nyq = 0.45f * (float)x.sr;
            for (int s = 0; s < m; s++) {
                x.levelSm += (target - x.levelSm) * (k / (float)m);
                x.cutSm += (x.cut - x.cutSm) * kc;
                const float a = x.levelSm * g;
                float l = x.bl[(size_t)s] * a, r = x.br[(size_t)s] * a;
                if (x.cutSm < 0.995f || x.lp[0][0][0] != 0.0f) {
                    const float hz = std::min(nyq, 30.0f * std::pow(700.0f, x.cutSm));          /* 30 Hz .. 21 kHz */
                    const float gg = std::tan(3.14159265f * hz / (float)x.sr);
                    float io[2] = {l, r};
                    for (int st = 0; st < 2; st++) {
                        const float kq = st == 0 ? 1.1f : 1.55f;                                 /* (1/Q: a soft bump at the edge) */
                        const float a1 = 1.0f / (1.0f + gg * (gg + kq)), a2 = gg * a1, a3 = gg * a2;
                        for (int ch = 0; ch < 2; ch++) {
                            float *z = x.lp[st][ch];
                            const float v3 = io[ch] - z[1];
                            const float v1 = a1 * z[0] + a2 * v3, v2 = z[1] + a2 * z[0] + a3 * v3;
                            z[0] = 2.0f * v1 - z[0], z[1] = 2.0f * v2 - z[1];
                            io[ch] = v2;
                        }
                    }
                    if (x.cutSm >= 0.995f) {      /* (fully open again: blend back to the dry signal, the filter rests) */
                        for (auto &a4 : x.lp)
                            for (auto &b4 : a4)
                                b4[0] = b4[1] = 0.0f;
                    } else
                        l = io[0], r = io[1];
                }
                if (!std::isfinite(l) || !std::isfinite(r))
                    for (auto &a4 : x.lp)
                        for (auto &b4 : a4)
                            b4[0] = b4[1] = 0.0f;
                if (!std::isfinite(l) || !std::isfinite(r))
                    l = r = 0.0f;
                L[o + s] += l;
                R[o + s] += r;
                peak = std::max(peak, std::max(std::fabs(l), std::fabs(r)));
            }
        }
        /* the plates */
        std::fill(x.bl.begin(), x.bl.begin() + m, 0.0f);
        std::fill(x.br.begin(), x.br.begin() + m, 0.0f);
        x.plates.render(x.bl.data(), x.br.data(), m);
        float *L = busL[x.plRoute], *R = busR[x.plRoute];
        const float kp = 1.0f - std::exp(-(float)m / (0.03f * (float)x.sr));
        x.platesSm += (x.platesLevel - x.platesSm) * kp;
        const float a = x.platesSm * GAIN_PLATES;
        for (int s = 0; s < m; s++) {
            float l = x.bl[(size_t)s] * a, r = x.br[(size_t)s] * a;
            if (!std::isfinite(l) || !std::isfinite(r))
                l = r = 0.0f;
            L[o + s] += l;
            R[o + s] += r;
        }
    }
    shown.store(std::max(peak, shown.load() * 0.9f));
}
} // namespace fk
