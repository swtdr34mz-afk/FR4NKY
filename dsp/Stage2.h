/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* Stage 2: a drone that runs by itself (one of three donor engines, whole: DROHNE, SOLARIUM-23A's drones, FIKH-ST)
 * and SOLARIUM-23A's touch plates, which play its VCO A and B. Both go into the lab's effects with the voices. */
#pragma once
#include <atomic>
#include <memory>

namespace fk
{
class Stage2
{
public:
    Stage2();
    ~Stage2();
    void prepare(double sampleRate, int maxBlock);   /* not on the audio thread */
    /* the panel's parameters (FR4NKY's P[]), each block before render */
    void update(const float *P);
    /* adds the drone and the plates to L, R */
    /* the drone and the plates each into the bus their ROUTE picks: fx (L, R), direct (DL, DR) or the filter (FL, FR) */
    void render(float *L, float *R, float *DL, float *DR, float *FL, float *FR, int n);
    void plateNote(int note, float vel);             /* (audio thread) vel 0: off */
    void allOff();
    void tempo(double bpm, double ppq, bool playing);

    /* the panel's plates: pressed (bit per plate) and how hard (audio thread reads them) */
    std::atomic<unsigned> platesDown{0};
    std::atomic<unsigned> platesLatched{0};   /* (HOLD: which plates ring on, for the panel) */
    std::atomic<float> plateVel[12];
    float droneLevelShown() const { return shown.load(); }

private:
    struct Impl;
    std::unique_ptr<Impl> d;
    std::atomic<float> shown{0.0f};
};
} // namespace fk
