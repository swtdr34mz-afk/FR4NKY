# FR4NKY

**The monster synth lab** by swtdr34mz: one synth built from the parts of the others. Every part keeps its donor's
sound and its donor's look; a click on a part's name plate fits another donor's part (or leaves the slot empty).

| Slot | Donors |
|---|---|
| Oscillators | SOLARIUM-23A (VCO A/B), PROBLEM 6, TREEGONE, PIPAPO (wavetables), KONSEQUENT 73, DURST (219 waves), SCH1T (super saw) |
| Poly Mod + Pan Spread | PROBLEM 6 |
| Filter | PROBLEM 6, TREEGONE, PIPAPO (pre and post drive), KONSEQUENT 73, DURST, SCH1T, F1VE (with drive), ARIA (stereo) |
| Mod section | F1VE (LFO 2, four slots) |
| Effects | DRUMFRUIT distortion, PIPAPO chorus, F1VE lo-fi, ARIA diffusion delay, reverb (PIPAPO hall, F1VE plate or TIMEZONE), SOLARIUM-23A effector, HEXENKESSEL master (compressor, DJ filter) |

Test version: not released yet.

Formats: Windows VST3, Mac VST3/AU/Standalone, Linux VST3/LV2/Standalone.

Build: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.
Tests: `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`.

License: MPL-2.0.
