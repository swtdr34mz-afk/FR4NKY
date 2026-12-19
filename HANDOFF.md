# FR4NKY – handoff

**State (8.12.2026):** test version, stage 1 done and building green (Windows, Linux; Mac with the label `mac`).
Sent to the supporters as a beta (PR `beta-1`, labels `beta` + `hold`): no release, no homepage card yet.

**In it:** synth voice with oscillators from SOLARIUM-23A, PROBLEM 6, TREEGONE, PIPAPO, KONSEQUENT 73, DURST, SCH1T;
filters from PROBLEM 6, TREEGONE, PIPAPO (pre/post drive), KONSEQUENT 73, DURST, SCH1T, F1VE (drive), ARIA (stereo);
PROBLEM 6 poly mod + pan spread; F1VE mod section; effects: DRUMFRUIT distortion, PIPAPO chorus/hall, F1VE lo-fi/plate,
ARIA diffusion delay, TIMEZONE, SOLARIUM-23A effector, HEXENKESSEL master (comp + DJ filter). 16 factory presets.

**Look (10.12.2026):** built on the first design after a reference image: dark brushed steel parts with their donor's glow, steel staples, neck bolts, kV meter, welds, patch, stickers, broken corners with animated sparks (SparkLayer), cobwebs. Beta label taken off while the look is being finished; put `beta` back on PR #1 to post beta2.

**Donor look (10.12.2026, evening):** every part shows its donor's real knobs (33-frame strips rendered from the donor plugin, `res/art/<ID>_k0..2.jpg`, `<ID>_big.jpg`) and its panel finish (`<ID>_surf.jpg`), worn by the lab (`grime.png`: dirt at the edges, scratches, rust); the lab's own parts (ENV, LFO, GLOBAL, header) use `LAB_surf.jpg` with PROBLEM 6 knobs. Code: `src/ui/DonorArt.*`; how the art was made and how to redo it: `tools/donor-art/README.md`. Waiting for feedback on the look; then `beta` back on PR #1.

**Stage 2 (10.12.2026, evening, on beta-1):** DRONE part (dsp/Stage2.*: whole donor engines vendored in dsp/dro, dsp/sol (now SOLARIUM's full dsp), dsp/fikh; params DR_*), TOUCH PLATES (SOLARIUM VCO A/B, MIDI ch 2, params PL_*), FX_ORDER (arrows under each effect, a permutation index). Open: the user's cable/lab photos for more Frankenstein details; SOLARIUM drone PITCH moves the classic drones' TUNE (chaos voices stay); drums (DRUMFRUIT, HEXENKESSEL) still to come.

**Next (stage 2):** drone segments (SOLARIUM-23A, FIKH-ST) + SOLARIUM touch plates; drums (DRUMFRUIT, HEXENKESSEL) as
their own sound source on MIDI notes; the winner of the Discord poll as a new donor; then ?-menu with tooltips, manual,
Mac installer check, homepage card, release. Later: Arcade extras (lightning lever, breeding, monster portrait), nerd
mode with patch cables.

**Build locally:** JUCE 8.0.9; in a container without X11 extension headers set
`CXXFLAGS="-DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRENDER=0 -DJUCE_ALSA=0 -DJUCE_JACK=0"`
before configuring; `-DFR4NKY_SNAPSHOT=ON` builds `Fr4nkyShot` (a PNG of the editor). Engine tests: `tests/`.

## Look aus der Vorlage (10.12.2026, Commit a5d83e3)
- Die Optik kommt jetzt aus dem Referenzbild (tools/donor-art/reference.png): `tools/donor-art/skins.py` schneidet daraus res/skin/M0..M15.jpg, HEADER.jpg, CHASSIS.jpg (2 px pro Pixel), Beschriftungen/Regler werden übermalt, unsere werden darübergezeichnet.
- `dart::skin()` lädt sie; `materialOf` nimmt pro Modul sein Stück (DS→DELAY-, LF→CHORUS-, DRONE→ENVELOPES-Platte, leere Slots → die leeren Slots des Bildes).
- Schweißnähte, Sticker, Spinnweben, eigene Klammern (außer bei umsortierten Effekten: Naht-Streifen aus dem Bild) sind aus.
- Offen: VU-Meter im Header (unser flaches kV-Meter liegt über dem gemalten VU), neue Vorlagen für Modul-Varianten, falls Tom welche liefert.

## Stand 10.12.2026 abends (PR #2, beta-1)
- PR #1 wurde um 21:04 gemergt (trotz hold); PR #2 trägt alles danach. Beta-Downloads >10 MB: Homepage tools/beta.py lädt sie als Pre-Release ins Homepage-Repo und verlinkt sie.
- Neu: DRONE CUTOFF, LFO-RETRIG, CHORUS-Slot mit PROBLEM 6 / F1VE, PIPAPO HALL neu (dsp/HqHall.h), LO-FI als Bandmaschine (dsp/f5/Fx.h lofi), YR-1998-Oszillatoren statt SCH1T (Engine.cpp case S_YR), SCH1T-Filter raus, CRUISE mit Moog-Knöpfen.
- Offen: YR-1998 hat noch SCH1T-Optik als Platzhalter (eigene Panel-Art/Knöpfe aus dem YR-Repo greifen); PIPAPO-Chorus ohne Stereo; VU-Meter im Header; Bride Choir nutzte TIMEZONE CHROM (Glitches = gewollt).
- tests: FR4NKY_PROBE="<Preset>" (+ FR4NKY_SET="i=v,...", FR4NKY_NOPLATES/ONLYPLATES) schreibt /tmp/probe.raw (Stereo, interleaved).

## Stand 11.12.2026 nachts (PR #2, beta-1, 5ca608e)
- Neu seit oben: Layouts von Hand (FILTER/CHORUS/PLATE/REVERB/LO-FI über geoOf), zerstörtes VU-Meter (Gauge in PluginEditor.cpp), 6 Presets gelöscht (10 übrig), VCM (dsp/swtd_vcm.h) + Analog-Ausgang mit EQ/Exciter (dsp/AnalogOut.h), Loot-System (src/Loot.h, Preise in PluginProcessor.cpp, Speicher userAppData/FR4NKY/lab.xml).
- Loot-Stufen: 3 Teile → DROHNE, 2 Presets → K37-Filter, 5 Presets → YR-1998, 5 min am Patch → TIMEZONE, 10 min → FIKH-ST.
- Beta-Post (Homepage beta.yml) zuletzt bei 05ae837; neue Stände brauchen einen grünen Lauf mit Mac (workflow_dispatch) – Mac/Linux nur auf Ansage starten.
- Offen: YR-1998-Optik, PIPAPO-Chorus-Stereo, evtl. weitere Loot-Preise (SOLARIUM, P6/F1VE-Chorus, Skin).
- Nächster Schritt: Tom testet den Windows-Build von 5ca608e; danach hold vom PR #2 nehmen, wenn er „raus“ sagt.

## Stand 11.12.2026 vormittags (PR #3)
- Dazu: Init Patch, P6-Chorus-Fix, CRUISE-Namen, Wertkasten-Redraw, Tooltips + ?-Knopf + Manual (homepage manuals/fr4nky, Worte in tools/manuals/content.py M['fr4nky']), ParamWatch, Strg-Klick-Werte, SHARE (Patch + 10 s WAV, oeffnet #user-patches), DRIVE/DL MIX/SX BLEND ohne Zipper, LOW SPLIT (GLOBAL oben rechts).
- SwtdHelp.h: lokale Aenderung viewportOf() statt getViewport() (JUCE 8.0.9 hat kein getViewport) - beim naechsten swtd-common-Sync beachten.
- Tests: FR4NKY_SWEEP / FR4NKY_SWEEP2 (jeder Regler tut etwas), FR4NKY_ZIP (jeder Regler ohne Zipper), FR4NKY_TIPS / FR4NKY_WATCH / FR4NKY_SHARE / FR4NKY_PERF im Shot-Tool.
- Loot neu (11.12.): Start = P6 OSC, K37 FILTER, P6 CHORUS, PIPAPO HALL, DRUMFRUIT DRIVE; 14 Stufen in PluginProcessor.cpp prize(); Datei lab2.xml. Offen: 2-3 weitere Module als Belohnung (Vorschlaege an Tom).
- Idee offen: COLLAPSE / MUTATE als DRONE-Spender.
- COLLAPSE als DRONE-Spender (dsp/col: Kopie aus COLLAPSE-VST, eigener Namespace colx; ColDrone.cpp). Stage2::tempo wird jetzt aus processBlock gefuettert.
- Neue Spender (11.12.): DR34MLESS-OSC (S_DR, Engine.cpp case S_DR + Ring), MATRATZE-Filter (S_MT, mzLadder), SCHALL&RAUM (dsp/sr, ShimmerRoom). Loot jetzt 17 Stufen.

## 12.12.2026: 0.1.3 (Plates wecken den Schlafmodus) ohne Dateien, weil der Release von einer Claude-Session ausgeloest wurde (Token ohne Release-Rechte). Releases nur ueber PR + Label automerge ausloesen, nie per direktem Push auf main.

## Stand 11.12.2026 abends: v0.1.0 RELEASED (21:20)
- PR #3 gemergt, auto-release.yml neu im Repo (Notizen unter ## Unreleased, VERSION setzt der Release), v0.1.0 mit allen Dateien (Win/Mac pkg/Linux).
- Homepage-Karte (Synths, oben), img/fr4nky.jpg, Manual online; Discord-Post lief automatisch (new -> vst) mit den Notizen aus
  Homepage announcements/release-notes/FR4NKY-v0.1.0.md (neue Regel in tools/update_releases.py: Datei <repo>-<tag>.md ersetzt die Release-Notizen auf der Seite).
- Vor dem Release noch: Regler-Alterung ueber Details, PROBLEM-6-Regler im REEVES-Stil, LED-Abstand, Schlafmodus bei Stille, Factory-Presets als Loot (INIT + 3 offen, je 2 Teile eins mehr).
- Offen: Welcome-Card nach Preset-Konzept, YR-1998-Optik, PIPAPO-Chorus Stereo, Schatten der P6-Regler rechts unten etwas hart. Lokal: git fetch origin main aktualisiert origin/main nicht (FETCH_HEAD nehmen).

## (erledigt) Release-Plan Sonntag 13.12.2026
- Tom macht vorher das HOLYMOLY-Video (anderer Chat). FR4NKY bleibt bis dahin auf hold (PR #3).
- Release-Ablauf: Windows-Build final, hold weg + Label mac, Mac gruen, mergen -> Auto-Release; Homepage-Karte (neu, Synths, 200-255 Zeichen, eigene Idee ohne "in the spirit of"), Manual-Knopf auf der Karte, gen_index.py fuer manuals/ (fr4nky schon in ORDER), Discord-Post (nur Neuheiten, kein Name).
- Offene Ideen: Welcome-Card + 3 SIGNATURE-Presets nach dem Preset-Konzept (noch nicht gemacht: aktuell Init + 10 alte Presets).

## COMMUNITY browser (19.12.2026, beta)
- `src/SwtdCommunity.h` (copy of swtd-common): window over the editor (Fr4nkyEditor::openCommunity, PresetBar COMMUNITY box), Preview in the processor (phrase notes in processBlock, demo clips mixed at the end), trial = Fr4nkyProcessor::audition/endTrial.
- Banks: homepage tools/community_presets.py (nightly, signed), schema presets/community/synths/FR4NKY.json. Shot: FR4NKY_COMMUNITY=1 Fr4nkyShot (banks from ~/.config/swtdr34mz/Community).
- Next: feedback from the beta, then the other synths (swtd-common rollout).
