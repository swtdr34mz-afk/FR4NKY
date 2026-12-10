# Donor art: knobs and surfaces from the donor plugins

Each FR4NKY part shows its donor's knobs and panel finish. They are rendered from the donor plugin itself:

1. In the donor repo, add a `KnobGrab` console target next to its snapshot target (`patch.py CMakeLists.txt <ShotTarget>`,
   or `patch2.py` for repos with a `tools/render` project), with `knobgrab.cpp` instead of the snapshot source.
2. `KnobGrab f <scale> 33` writes `f_00..32.png` (the editor with every continuous parameter at 0, 1/32 … 1), `f_list.txt`
   (every component, its type and bounds) and `f_bare.png` (the panel with the controls hidden).
   Some donors need their photoreal skin switched on first (PROBLEM 6: `~/.config/PROBLEM-6/look.txt` with `og = 1`).
3. `S=<scale> [DY=<offset>] extract.py <dir> <ID> <big|k0|k1|k2> <knob index> <radius fraction> 33 <px>` cuts one
   knob into a 33-frame strip with a soft round edge (`res/art/<ID>_k0.png` …, `<ID>_big.png` for the cutoff).
4. `S=<scale> [BX=.. BY=..] surface.py <dir> <ID> [r,g,b]` finds a clean patch of the panel and grows it into a
   1024² seamless grain (`<ID>_surf.jpg`); `grime.py` makes the shared wear map, `lab.py` the lab's own steel.

`src/ui/DonorArt.cpp` draws the nearest frame, turned by the rest of the step, and builds each part's surface
(donor grain, the lamp over the whole panel, grime gathering at the edges, scratches, rust).

## Check before committing knob strips
Every strip must turn: the first and the last frame must differ (a strip cut from a knob whose parameter the grab
did not sweep stays still in the plugin). `python3 tools/donor-art/checkstrips.py res/art` lists any that don't.
