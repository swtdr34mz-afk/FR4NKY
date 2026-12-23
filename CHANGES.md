# Changes

## Unreleased
- New: COMMUNITY - the players' presets from the Discord forum #presets right inside FR4NKY. Filter by kind (pad, bass, pluck ...), search, TOP RATED; play one on trial with a short phrase (LOOP, click the bar to jump around), your own sound comes back when you close it. IMPORT keeps it in your presets (Community folder). Right-click a player to hide their presets, HIDDEN USERS brings them back. The presets are rebuilt from their knob values every night and signed, so nothing but knob values ever reaches the plugin.
- SHARE asks what your patch is first (pad, bass ...) and puts the post text in your clipboard.

## 1.4
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 1.3
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.1
- Parts brought up to date with their synths' latest sound:
- F1VE filter: re-voiced against a real Take 5 – bass holds with resonance, full resonance sings, DRIVE warms instead of choking, anti-aliased drive.
- KONSEQUENT 73 filter: the new zero-delay ladder tuned against a Sub 37 – resonance in tune at every cutoff, MULTIDRIVE anti-aliased.
- PROBLEM 6 filter: resonance as measured on a Prophet-6 – a full sine at the top, no sub-bass swell with the cutoff closed, the mixer a touch hot.
- PIPAPO OVERDRIVE and DURST drive: louder evenly and anti-aliased.
- RESONANCE glides now (no stepping when automated or turned fast).
- F1VE effects: switching the effect type while it is off no longer gets stuck on the old one.

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.2
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.1.13
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.1.12
- FILTER: the resonance gives out towards the very top, as in the donor synths now - no piercing whistle with CUTOFF and RESONANCE all the way up. Below 10 kHz as before. <!-- no-announce -->

## 0.1.11
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.1.10
- Sound: a new output stage keeps big chords clean - a limiter rides the level instead of clipping, shrill highs tamed, never past -3 dBFS. <!-- no-announce -->

## 0.1.9
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 0.1.8
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.1.7
- ROUTE for the DRONE and the TOUCH PLATES: through the effect slots (FX, as before), past them (DIRECT), or through the FILTER slot's filter first (FILTER)
- HOLD for the TOUCH PLATES: a click starts a plate, the next click stops it

## 0.1.6
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.1.5
- The ? menu has a new line: Enter code... Some say there is a part in the lab that no amount of work unlocks.

## 0.1.4
- The TOUCH PLATES fix of 0.1.3 with all its downloads (0.1.3 came out without files)

## 0.1.3
- Fixed: the TOUCH PLATES stayed silent when played with the mouse after a few quiet seconds (the lab had gone to sleep and they did not wake it)

## 0.1.2
- SHARE opens the new #presets forum on Discord (one post per instrument: reply in the FR4NKY one) instead of #user-patches

## 0.1.1
- Fixed: changing a part while its section is zoomed in kept the old part's labels and plate under the new knobs (e.g. the CHORUS from F1VE showed PIPAPO's knobs over RATE and DEPTH)

## 0.1.0
- Factory monsters as loot: INIT and three presets open in a fresh lab, one more with every second part you unlock (the preset menu says how far).
- No work at all while nothing sounds: after a few silent seconds FR4NKY sleeps until a note, a knob or the transport moves.
- The lab lamp: a warm, green-cast light over the panel, its reflection broken by the worn metal; the knobs catch it too
- Every donor's knobs aged to the lab: dulled gloss, yellowed plastic, grime in the grooves, rust and verdigris specks, scratches, each knob its own years
- A part won shows as a small notice that slides down at the top right (like a phone's), not over the whole panel; the panel stays playable
- New parts: DR34MLESS oscillators (the CS-80's saw and narrowing square, RING MOD), MATRATZE's filter (two Matriarch ladders: series, stereo, parallel, SPACING), SCHALL&RAUM in the REVERB slot (its room with SHIMMER)
- A fresh lab starts with ten parts (PROBLEM 6, PIPAPO and SOLARIUM-23A oscillators, KONSEQUENT 73 filter, PROBLEM 6 chorus, PIPAPO hall, SCHALL&RAUM, DRUMFRUIT drive, HEXENKESSEL master, the COLLAPSE drone); every other part is earned in 15 steps: change a part, save a preset, use them all, share a patch, time in the lab, time on a patch
- Init Patch now uses KONSEQUENT 73's filter
- COLLAPSE in the DRONE slot: its physics drum machine runs by itself (16 patterns, at the host's tempo); TONE becomes MASS, MOTION becomes MUTATE
- LOW SPLIT in GLOBAL (top right): keys under the split point play one bass voice, -1 OCT and its own LEVEL (0: off)
- Fixed: turning the filter DRIVE crackled (most with the F1VE filter); the delay MIX and the SOLARIUM FX BLEND glide too now
- SHARE next to SAVE: the patch and its last 10 seconds (a WAV) go into a folder of their own, the folder opens and so does the Discord channel #user-patches: drag both in
- Tooltips: hover over a control for its name and a line from the manual
- The ? button in the header: the manual (built in, works offline, or online with pictures) and tooltips on / off
- Cmd-click (Ctrl-click) a knob to type its value
- A knob moved by a hardware controller (MIDI learn) or by automation shows its value, like a turn with the mouse
- Lighter on the graphics: the value box that shows while a knob turns now redraws only its own spot when it goes, not the whole panel (no more short stall about a second after a turn)
- Fixed: the PROBLEM 6 chorus crackled more and more the longer the plugin ran (its delay read lost precision after a minute)
- ARIA is called CRUISE in the slot menus (filter and delay)
- Init Patch: a plain starting point (one saw, the PROBLEM 6 filter, every effect slot empty), first in the list and loaded on a fresh start
- New: the lab's loot - some parts have to be earned: fit 3 different parts (DROHNE), save 2 presets (KONSEQUENT 73's filter), save 5 presets (YR-1998's oscillators), spend 5 minutes on one patch (TIMEZONE), spend 10 minutes in the lab (FIKH-ST). A locked part shows in its slot's menu how to earn it and how far along you are; presets and projects that already use it play as before
- New: VCM - every voice has its own small, fixed character (a few cents, its filter a little brighter or darker, its envelopes, its level), always a little, more with VINTAGE
- New: an analogue output stage at the end of the chain, always on: weight in the lows, presence, air, an exciter for the top's overtones and a console's gentle warmth
- Six presets taken out
- The kV meter is wrecked: shattered glass, the needle snapped off, its lamp only flickering now and then
- New OSCILLATORS donor YR-1998 in SCH1T's place: its seven OSC 1 waves with the real super saw (seven saws, the JP's detune and mix curves, glued), TRI MOD, NOISE, FEEDBACK; OSC 2's square, saw, triangle, noise
- New: DRONE has a low-pass CUTOFF made for drones (24 dB, a soft edge, a slow glide)
- New: RETRIG switches for LFO 1 and LFO 2: the LFO starts over with each key
- New: the CHORUS slot takes PROBLEM 6's chorus (wide, crossed bucket brigades) or F1VE's
- PIPAPO's hall made anew: a smooth, dense, modulated hall
- LO-FI ages the sound like an old tape machine: wow and flutter, the top worn away, a head bump, warm saturation, a little hiss, now and then a soft dropout - its level kept
- CRUISE's parts wear the fluted knobs too
- SCH1T's filter taken out of the FILTER slot
- New look for the whole lab: dark, heavy, rusty metal plates with bolted frames, stitched seams, a red TOUCH PLATES panel, green effects, an ochre MASTER and a glowing grille in the header; the empty slots show their cables hanging out
- The smaller knobs turn again (they had been cut from a knob that never moved)
- KONSEQUENT 73's parts wear the classic fluted black knobs with brushed aluminium caps
- The controls spread over each part's whole plate, the knobs bigger where there is room
- The small screens glow through scratched, dirty, sometimes cracked glass
- The filter's patch plate reads again: its name in glowing green
- The grille in the header glows with what you play (and smoulders slowly when you stop)
- Each part keeps its donor's own panel colour and texture, aged into the lab's rusty frame
- New DRONE part: a whole drone engine that runs by itself under what you play: DROHNE, SOLARIUM-23A's drones or FIKH-ST, each with all its programs (PROGRAM, RUN, PITCH, TONE, MOTION, LEVEL); it goes through the lab's effects with the voices
- The effects can change places: the arrows under each one move it along the chain (DIST before or after DELAY, and so on); the sound follows the order on the panel
- Empty slots show what the part was plugged into: the socket, the lab's old corroded circuit board, its cables hanging out; the same board shows between the parts and under the broken corners, and each part sits on its own board edge
- Each staple, each broken corner, each cobweb remnant its own; the donor's colour glows evenly from under each part; dust round every knob, every knob worn its own way
- New TOUCH PLATES part: SOLARIUM-23A's twelve brass plates play its VCO A and B (press low on a plate for a firm touch, slide across them); MIDI channel 2 plays them too
- First test version: oscillators, filters, poly mod, pan spread, the mod section and the whole effect chain from eleven swtdr34mz plugins in one lab
- New lab look: every part on dark brushed steel, its donor shown by the glow along its edges, steel staples between the parts, a polished name plate
- The window opens at a comfortable size (at most 100 % and 70 % of the screen) and never larger than the screen
- More lab: neck bolts, a kV meter on the output, welds, a riveted patch, warning stickers, parts broken off at a corner, sparks flickering from under some parts, old cobwebs, bigger steel staples
- Every part now looks like the synth it came from: its knobs are the donor plugin's own knobs (rendered from its panel at every position) and its surface is the donor panel's own finish, all of it worn by years in the lab (grime at the edges, scratches, rust)
- Fast again: the donor art is loaded once per session instead of on every redraw (opening, preset and part changes took seconds), and the worn surfaces are built on all cores
<!-- no-announce -->

