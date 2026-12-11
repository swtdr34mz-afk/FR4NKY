/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* COLLAPSE in FR4NKY's DRONE slot: its physics drum machine (dsp/col, from COLLAPSE-VST) runs by itself, one of its
 * sixteen patterns, at the host's tempo; PITCH the bodies' time, TONE its MASS, MOTION its MUTATE (erode, morph,
 * entangle, ripple together). It runs at 44.1 kHz, its own resampler brings it to the host's rate. Kept in a namespace
 * of its own (its C names stay out of the rest). */
#pragma once
#include <memory>

namespace fk
{
class ColDrone
{
public:
    ColDrone();
    ~ColDrone();
    void prepare(double sampleRate);
    void program(int i);                 /* one of the 16 patterns */
    void set(bool run, float pitchSemis, float tone, float motion, double bpm);
    void render(float *L, float *R, int n);   /* writes (does not add) */
    void allOff();
    static int count();
    static const char *name(int i);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
} // namespace fk
