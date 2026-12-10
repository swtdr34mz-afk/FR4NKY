# FR4NKY – handoff

**State (8.12.2026):** test version, stage 1 done and building green (Windows, Linux; Mac with the label `mac`).
Sent to the supporters as a beta (PR `beta-1`, labels `beta` + `hold`): no release, no homepage card yet.

**In it:** synth voice with oscillators from SOLARIUM-23A, PROBLEM 6, TREEGONE, PIPAPO, KONSEQUENT 73, DURST, SCH1T;
filters from PROBLEM 6, TREEGONE, PIPAPO (pre/post drive), KONSEQUENT 73, DURST, SCH1T, F1VE (drive), ARIA (stereo);
PROBLEM 6 poly mod + pan spread; F1VE mod section; effects: DRUMFRUIT distortion, PIPAPO chorus/hall, F1VE lo-fi/plate,
ARIA diffusion delay, TIMEZONE, SOLARIUM-23A effector, HEXENKESSEL master (comp + DJ filter). 16 factory presets.

**Look (10.12.2026):** built on the first design after a reference image: dark brushed steel parts with their donor's glow, steel staples, neck bolts, kV meter, welds, patch, stickers, broken corners with animated sparks (SparkLayer), cobwebs. Beta label taken off while the look is being finished; put `beta` back on PR #1 to post beta2.

**Next (stage 2):** drone segments (SOLARIUM-23A, FIKH-ST) + SOLARIUM touch plates; drums (DRUMFRUIT, HEXENKESSEL) as
their own sound source on MIDI notes; the winner of the Discord poll as a new donor; then ?-menu with tooltips, manual,
Mac installer check, homepage card, release. Later: Arcade extras (lightning lever, breeding, monster portrait), nerd
mode with patch cables.

**Build locally:** JUCE 8.0.9; in a container without X11 extension headers set
`CXXFLAGS="-DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRENDER=0 -DJUCE_ALSA=0 -DJUCE_JACK=0"`
before configuring; `-DFR4NKY_SNAPSHOT=ON` builds `Fr4nkyShot` (a PNG of the editor). Engine tests: `tests/`.
