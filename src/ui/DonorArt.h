/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* Each part looks like the synth it came from: its knobs (rendered frame by frame from the donor plugin's own
 * panel, 33 positions, the step between two frames turned by hand) and its surface (the donor panel's grain), then
 * the lab's years on top of everything: grime that gathers at the edges, scratches, rust. */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace dart
{
/* keeps the loaded art alive while an editor is open (the art is shared between editors and freed with the last) */
struct Keep {
    Keep();
    ~Keep();
    std::shared_ptr<void> holder;
};

enum Id { P6, TG, PP, K37, DU, SC, SOL, F5, AR, DF, HK, TZ, LAB, SOX, DRO, FK, PCB, NART };   /* PCB: the lab's old circuit board (under the parts) */   /* SOX: SOLARIUM-23A's effector */

/* the knob of donor `id` at position v (0..1), its body filling `r`; `variant` picks one of the donor's knobs (each
 * worn its own way), `twist` turns it a hair (radians) so no two sit alike */
bool drawKnob(juce::Graphics &g, juce::Rectangle<float> r, float v, int id, int variant, bool big, float twist = 0.0f);
/* the lab lamp: its colour, and how much of it falls on the next knob drawn (0..1, by where the knob sits) */
juce::Colour lampColour();
void lampOnNextKnob(float k);
bool hasKnobs(int id);

/* the surface of a part at `r` on a panel of `panel` (the lamp's fall-off runs over the whole panel), `scale` device
 * pixels per logical one; `wear` 0 new .. 1.5 filthy */
juce::Image material(int id, juce::Rectangle<float> r, juce::Rectangle<float> panel, float scale, int seed, float wear);
/* its average colour, for the things drawn on it (legend contrast) */
juce::Colour meanColour(int id);
/* the lab's look, cut from the reference picture of the whole panel (res/skin, 2 px per logical one): part `idx`
 * (0..15 in the panel's module order), -1 the header, -2 the chassis; `src` the part of it to use (logical px, the
 * whole picture if empty), scaled to w x h */
juce::Image skin(int idx, juce::Rectangle<float> src, int w, int h, int donor = -1, float scale = 1.0f);
/* whether donor `id`'s plate keeps its own colour and texture inside the lab's frame (else the picture's plate) */
bool ownColour(int id);
juce::Colour skinMean(int idx);
} // namespace dart
