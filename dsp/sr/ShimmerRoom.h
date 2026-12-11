/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* SCHALL&RAUM in FR4NKY's REVERB slot: its 8-line room with the shimmer in the feedback (dsp/sr, from SCHALL-RAUM).
 * The slot's knobs: DECAY, SHIMMER (in MORPH's place), PRE-DELAY; the wet signal comes out alone (the slot mixes it).
 * Its own file, so its parameter names stay away from TIMEZONE's. */
#pragma once

struct sr_s;

namespace fk
{
class ShimmerRoom
{
public:
    ShimmerRoom();
    ~ShimmerRoom();
    void prepare(double sampleRate);   /* (allocates: not on the audio thread) */
    void clear();
    void set(float decay, float shimmer, float pre);
    void process(const float *L, const float *R, float *wl, float *wr, int n);

private:
    sr_s *e = nullptr;
};
} // namespace fk
