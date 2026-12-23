/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "SwtdMidiLearn.h"
#include "Loot.h"
#include "WindowSize.h"
#include "ui/DonorArt.h"

using namespace juce;
using namespace fk;
using rvui::Face;

namespace
{
using Panel = Fr4nkyPanel;

/* the host's own menu for a parameter (MIDI learn and the rest), on a right click */
bool hostMenu(Component &c, const MouseEvent &e, RangedAudioParameter *p)
{
    if (!e.mods.isPopupMenu())
        return false;
    if (p != nullptr)
        swtd::MidiLearn::showMenuFor(c, p);   /* MIDI Learn / Forget MIDI, then the host's menu */
    return true;
}

/* a control's place: its part, its centre in the part, its size; what it is; its label (or a function for one that
 * follows the part's donor) */
enum CKind { CK_KNOB, CK_BTN, CK_SEL, CK_READ };
struct CDef {
    int param, mod;
    float x, y, size;
    CKind kind;
    const char *label;
    float w = 0.0f;              /* (a selector's, a readout's width) */
    bool bipolar = false;
};

CDef CTRL[] = {   /* (as drawn here; spread over each part's whole plate once, at the first panel: spreadLayout) */
    /* OSCILLATORS */
    {O_WAVE_A, Panel::M_OSC, 80, 108, 72, CK_KNOB, "WAVE A"},
    {O_CHAR, Panel::M_OSC, 195, 108, 72, CK_KNOB, "CHARACTER"},
    {O_WAVE_B, Panel::M_OSC, 310, 108, 72, CK_KNOB, "WAVE B"},
    {O_WAVE_A, Panel::M_OSC, 80, 178, 22, CK_READ, "", 100},
    {O_CHAR, Panel::M_OSC, 195, 178, 22, CK_READ, "", 100},
    {O_WAVE_B, Panel::M_OSC, 310, 178, 22, CK_READ, "", 100},
    {O_TUNE_B, Panel::M_OSC, 420, 104, 56, CK_KNOB, "TUNE B", 0, true},
    {O_FINE_B, Panel::M_OSC, 510, 104, 56, CK_KNOB, "FINE B", 0, true},
    {O_OCT, Panel::M_OSC, 465, 186, 26, CK_SEL, "OCTAVE", 150},
    {O_MIX, Panel::M_OSC, 80, 270, 56, CK_KNOB, "MIX A/B", 0, true},
    {O_FM, Panel::M_OSC, 170, 270, 56, CK_KNOB, "FM A>B"},
    {O_SUB, Panel::M_OSC, 260, 270, 56, CK_KNOB, "SUB"},
    {O_NOISE, Panel::M_OSC, 350, 270, 56, CK_KNOB, "NOISE"},
    {O_SYNC, Panel::M_OSC, 440, 266, 30, CK_BTN, "SYNC B>A"},
    /* PROBLEM 6 */
    {PM_FENV, Panel::M_PM, 75, 108, 62, CK_KNOB, "FILT ENV", 0, true},
    {PM_OSCB, Panel::M_PM, 195, 108, 62, CK_KNOB, "OSC B", 0, true},
    {PM_FREQ, Panel::M_PM, 60, 206, 28, CK_BTN, "FREQ A"},
    {PM_WAVE, Panel::M_PM, 135, 206, 28, CK_BTN, "WAVE A"},
    {PM_FILT, Panel::M_PM, 210, 206, 28, CK_BTN, "FILTER"},
    {PM_SPREAD, Panel::M_PM, 135, 284, 56, CK_KNOB, "PAN SPREAD"},
    /* FILTER */
    /* (laid out by hand, symmetric: the big cutoff on the left over the patch plate, the rest in two even rows) */
    {F_TYPE, Panel::M_FLT, 450, 66, 28, CK_SEL, "TYPE", 170},
    {F_CUT, Panel::M_FLT, 114, 168, 104, CK_KNOB, "CUTOFF"},
    {F_RES, Panel::M_FLT, 285, 152, 66, CK_KNOB, "RESONANCE"},
    {F_ENV, Panel::M_FLT, 395, 152, 66, CK_KNOB, "ENV AMOUNT", 0, true},
    {F_KEY, Panel::M_FLT, 505, 152, 66, CK_KNOB, "KEY TRACK"},
    {F_VEL, Panel::M_FLT, 615, 152, 66, CK_KNOB, "VELOCITY"},
    {F_DRIVE, Panel::M_FLT, 395, 268, 58, CK_KNOB, "DRIVE"},
    {F_POST, Panel::M_FLT, 505, 268, 58, CK_KNOB, "POST DRIVE"},
    {F_SPREAD, Panel::M_FLT, 505, 268, 58, CK_KNOB, "STEREO", 0, true},
    /* ENVELOPES */
    {FE_A, Panel::M_ENV, 52, 118, 50, CK_KNOB, "ATTACK"},
    {FE_D, Panel::M_ENV, 118, 118, 50, CK_KNOB, "DECAY"},
    {FE_S, Panel::M_ENV, 184, 118, 50, CK_KNOB, "SUSTAIN"},
    {FE_R, Panel::M_ENV, 250, 118, 50, CK_KNOB, "RELEASE"},
    {AE_A, Panel::M_ENV, 338, 118, 50, CK_KNOB, "ATTACK"},
    {AE_D, Panel::M_ENV, 404, 118, 50, CK_KNOB, "DECAY"},
    {AE_S, Panel::M_ENV, 470, 118, 50, CK_KNOB, "SUSTAIN"},
    {AE_R, Panel::M_ENV, 536, 118, 50, CK_KNOB, "RELEASE"},
    {A_VEL, Panel::M_ENV, 596, 118, 44, CK_KNOB, "VELO"},
    /* LFO 1 */
    {L_RATE, Panel::M_LFO, 52, 94, 48, CK_KNOB, "RATE"},
    {L_SHAPE, Panel::M_LFO, 145, 82, 24, CK_SEL, "SHAPE", 94},
    {L_RETRIG, Panel::M_LFO, 145, 110, 16, CK_BTN, "RETRIG"},
    {L_PITCH, Panel::M_LFO, 40, 176, 36, CK_KNOB, "PITCH"},
    {L_FILT, Panel::M_LFO, 100, 176, 36, CK_KNOB, "FILTER"},
    {L_WAVE, Panel::M_LFO, 160, 176, 36, CK_KNOB, "WAVE"},
    /* F1VE's MOD */
    {L2_RATE, Panel::M_MOD, 52, 84, 44, CK_KNOB, "LFO 2 RATE"},
    {L2_RETRIG, Panel::M_MOD, 52, 134, 20, CK_BTN, "RETRIG"},
    {L2_SHAPE, Panel::M_MOD, 52, 182, 22, CK_SEL, "", 84},
    {M1_SRC, Panel::M_MOD, 175, 64, 24, CK_SEL, "", 120},
    {M1_DST, Panel::M_MOD, 320, 64, 24, CK_SEL, "", 120},
    {M1_AMT, Panel::M_MOD, 425, 64, 32, CK_KNOB, "", 0, true},
    {M2_SRC, Panel::M_MOD, 175, 102, 24, CK_SEL, "", 120},
    {M2_DST, Panel::M_MOD, 320, 102, 24, CK_SEL, "", 120},
    {M2_AMT, Panel::M_MOD, 425, 102, 32, CK_KNOB, "", 0, true},
    {M3_SRC, Panel::M_MOD, 175, 140, 24, CK_SEL, "", 120},
    {M3_DST, Panel::M_MOD, 320, 140, 24, CK_SEL, "", 120},
    {M3_AMT, Panel::M_MOD, 425, 140, 32, CK_KNOB, "", 0, true},
    {M4_SRC, Panel::M_MOD, 175, 178, 24, CK_SEL, "", 120},
    {M4_DST, Panel::M_MOD, 320, 178, 24, CK_SEL, "", 120},
    {M4_AMT, Panel::M_MOD, 425, 178, 32, CK_KNOB, "", 0, true},
    /* GLOBAL */
    {G_VOLUME, Panel::M_GLB, 50, 98, 56, CK_KNOB, "VOLUME"},
    {G_GLIDE, Panel::M_GLB, 50, 166, 36, CK_KNOB, "GLIDE"},
    {G_VINTAGE, Panel::M_GLB, 106, 166, 36, CK_KNOB, "VINTAGE"},
    {G_VOICES, Panel::M_GLB, 126, 104, 22, CK_SEL, "VOICES", 52},
    {G_UNISON, Panel::M_GLB, 192, 100, 24, CK_BTN, "UNISON"},
    {G_DETUNE, Panel::M_GLB, 162, 166, 36, CK_KNOB, "DETUNE"},
    {G_BEND, Panel::M_GLB, 218, 166, 36, CK_KNOB, "BEND"},
    /* LOW SPLIT, top right: -1 OCT, the split point, its level */
    {LS_OCT, Panel::M_GLB, 150, 38, 22, CK_BTN, "-1 OCT"},
    {LS_SPLIT, Panel::M_GLB, 196, 38, 26, CK_KNOB, "SPLIT"},
    {LS_LEVEL, Panel::M_GLB, 238, 38, 26, CK_KNOB, "LEVEL"},
    /* DISTORTION */
    {DS_AMT, Panel::M_DS, 70, 150, 66, CK_KNOB, "AMOUNT"},
    /* CHORUS */
    {CH_TYPE, Panel::M_CH, 62, 74, 22, CK_SEL, "", 90},
    {CH_MODE, Panel::M_CH, 172, 74, 22, CK_SEL, "", 104},
    {CH_RATE, Panel::M_CH, 52, 146, 48, CK_KNOB, "RATE"},
    {CH_DEPTH, Panel::M_CH, 120, 146, 48, CK_KNOB, "DEPTH"},
    {CH_FB, Panel::M_CH, 188, 146, 48, CK_KNOB, "FEEDBACK"},
    {CH_MIX, Panel::M_CH, 120, 220, 48, CK_KNOB, "LEVEL"},
    /* LO-FI */
    {LF_WOW, Panel::M_LF, 50, 118, 48, CK_KNOB, "WOW"},
    {LF_DEPTH, Panel::M_LF, 120, 118, 48, CK_KNOB, "DEPTH"},
    {LF_DRIVE, Panel::M_LF, 85, 206, 48, CK_KNOB, "DRIVE"},
    /* DELAY */
    {DL_TIME, Panel::M_DL, 52, 118, 52, CK_KNOB, "TIME"},
    {DL_FB, Panel::M_DL, 130, 118, 52, CK_KNOB, "FEEDBACK"},
    {DL_MIX, Panel::M_DL, 208, 118, 52, CK_KNOB, "MIX"},
    {DL_DIFF, Panel::M_DL, 52, 210, 44, CK_KNOB, "DIFFUSION"},
    {DL_CHAR, Panel::M_DL, 130, 210, 44, CK_KNOB, "CHARACTER", 0, true},
    {DL_MOD, Panel::M_DL, 208, 210, 44, CK_KNOB, "CHORUS"},
    /* REVERB */
    {RV_ERA, Panel::M_RV, 120, 72, 22, CK_SEL, "", 130},
    {RV_MIX, Panel::M_RV, 52, 140, 50, CK_KNOB, "MIX"},
    {RV_DECAY, Panel::M_RV, 120, 140, 50, CK_KNOB, "DECAY"},
    {RV_MORPH, Panel::M_RV, 188, 140, 50, CK_KNOB, "MORPH"},
    {RV_PRE, Panel::M_RV, 120, 218, 44, CK_KNOB, "PRE-DELAY"},
    /* SOLARIUM FX */
    {SX_L, Panel::M_SX, 66, 72, 22, CK_SEL, "", 112},
    {SX_R, Panel::M_SX, 186, 72, 22, CK_SEL, "", 112},
    {SX_X, Panel::M_SX, 55, 146, 48, CK_KNOB, "X"},
    {SX_Y, Panel::M_SX, 125, 146, 48, CK_KNOB, "Y"},
    {SX_Z, Panel::M_SX, 195, 146, 48, CK_KNOB, "Z"},
    {SX_MIX, Panel::M_SX, 125, 220, 44, CK_KNOB, "BLEND"},
    /* MASTER */
    {MS_THR, Panel::M_MS, 48, 112, 46, CK_KNOB, "THRESHOLD"},
    {MS_RATIO, Panel::M_MS, 120, 112, 46, CK_KNOB, "RATIO"},
    {MS_GAIN, Panel::M_MS, 192, 112, 46, CK_KNOB, "GAIN"},
    {MS_RESP, Panel::M_MS, 50, 204, 22, CK_SEL, "RESPONSE", 76},
    {MS_BLEND, Panel::M_MS, 120, 204, 40, CK_KNOB, "BLEND"},
    {MS_DJ, Panel::M_MS, 192, 200, 54, CK_KNOB, "DJ FILTER", 0, true},
    /* DRONE */
    {DR_PROG, Panel::M_DR, 160, 66, 28, CK_SEL, "PROGRAM", 240},
    {DR_RUN, Panel::M_DR, 340, 64, 30, CK_BTN, "RUN"},
    {DR_ROUTE, Panel::M_DR, 470, 66, 28, CK_SEL, "ROUTE", 120},
    {DR_PITCH, Panel::M_DR, 62, 158, 58, CK_KNOB, "PITCH", 0, true},
    {DR_TONE, Panel::M_DR, 170, 158, 58, CK_KNOB, "TONE", 0, true},
    {DR_MOTION, Panel::M_DR, 278, 158, 58, CK_KNOB, "MOTION", 0, true},
    {DR_CUT, Panel::M_DR, 392, 152, 70, CK_KNOB, "CUTOFF"},
    {DR_LEVEL, Panel::M_DR, 510, 152, 70, CK_KNOB, "LEVEL"},
    /* TOUCH PLATES */
    {PL_OCT, Panel::M_PL, 790, 52, 26, CK_SEL, "OCTAVE", 90},
    {PL_HOLD, Panel::M_PL, 790, 98, 22, CK_BTN, "HOLD"},
    {PL_ROUTE, Panel::M_PL, 790, 170, 26, CK_SEL, "ROUTE", 90},
    {PL_WAVE_A, Panel::M_PL, 870, 66, 46, CK_KNOB, "WAVE A"},
    {PL_WAVE_B, Panel::M_PL, 940, 66, 46, CK_KNOB, "WAVE B"},
    {PL_REL, Panel::M_PL, 870, 160, 46, CK_KNOB, "RELEASE"},
    {PL_LEVEL, Panel::M_PL, 940, 160, 46, CK_KNOB, "LEVEL"},
};
constexpr int NCTRL = (int)(sizeof CTRL / sizeof CTRL[0]);

/* ------------------------------------------------------------------------------------ the lab lamp ---
 * One lamp hangs over the bench, above the oscillators' top left: warm, with a green cast (the lab's own, no other
 * synth's). How much of it reaches a point of the panel (0..1): the knobs take a sheen by it, the metal a reflection. */
static const Point<float> LAMP_AT{430.0f, -330.0f};
static float labLampAt(Point<float> p)
{
    const float d = p.getDistanceFrom(LAMP_AT) / 820.0f;
    return jlimit(0.0f, 1.0f, 1.55f / (1.0f + d * d * 1.6f) - 0.12f);
}

/* the lamp in the metal: a soft warm-green wash where it falls, and its reflection broken by the worn surface (only
 * the crowns of the grain and the scratches catch it, in patches), strongest where the panel would mirror the lamp.
 * Drawn under the controls; light, never a veil. */
static Image labLampLayer(int w, int h, float sc)
{
    Image out(Image::ARGB, w, h, true);
    Image::BitmapData bd(out, Image::BitmapData::writeOnly);
    auto hsh = [](int x, int y, int s) {
        unsigned k = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
        k = (k ^ (k >> 13)) * 1274126177u;
        return (float)((k ^ (k >> 16)) & 0xffffff) / 16777215.0f;
    };
    auto vn = [&](float x, float y, int s) {
        const int ix = (int)std::floor(x), iy = (int)std::floor(y);
        const float fx = x - (float)ix, fy = y - (float)iy, ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
        const float a = hsh(ix, iy, s), b = hsh(ix + 1, iy, s), c = hsh(ix, iy + 1, s), d = hsh(ix + 1, iy + 1, s);
        return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
    };
    const Colour lc = dart::lampColour();
    const float lr = lc.getFloatRed(), lg = lc.getFloatGreen(), lb = lc.getFloatBlue();
    /* where the sheet would mirror the lamp (a long soft spot below it), and the light's direction for the grain */
    const Point<float> spot(LAMP_AT.x + 40.0f, 230.0f);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const float px = (float)x / sc, py = (float)y / sc;
            const float wash = labLampAt({px, py});
            /* the worn metal's micro-normals: fine grain, a brushed direction, old scratches */
            const float e = 1.0f;
            const float hC = vn(px * 0.9f, py * 0.9f, 3) * 0.6f + vn(px * 0.18f, py * 0.06f, 5) * 0.4f;
            const float nx = (vn((px + e) * 0.9f, py * 0.9f, 3) * 0.6f + vn((px + e) * 0.18f, py * 0.06f, 5) * 0.4f) - hC;
            const float ny = (vn(px * 0.9f, (py + e) * 0.9f, 3) * 0.6f + vn(px * 0.18f, (py + e) * 0.06f, 5) * 0.4f) - hC;
            /* light comes from up-left: grain facing it catches */
            const float facing = jlimit(0.0f, 1.0f, (-nx * 0.7f - ny * 0.7f) * 6.0f + 0.25f);
            /* the mirror spot, elongated and soft, broken into patches (the coat's crowns) */
            const float sx = (px - spot.x) / 700.0f, sy = (py - spot.y) / 330.0f, sd = sx * sx + sy * sy;
            const float mirror = std::exp(-sd * 2.2f);
            const float patch = jlimit(0.0f, 1.0f, (vn(px * 0.012f, py * 0.02f, 9) - 0.38f) * 2.4f);
            const float glint = hsh(x, y, 17) > 0.9975f ? hsh(x, y, 19) : 0.0f;
            float a = wash * 0.10f + mirror * patch * (0.3f + 0.7f * facing) * 0.42f + mirror * glint * 0.6f + wash * facing * 0.07f;
            a = jlimit(0.0f, 0.42f, a);
            bd.setPixelColour(x, y, Colour::fromFloatRGBA(lr, lg, lb, a));
        }
    return out;
}

/* whether the part's donor has this control (the others are hidden, names and all) */
static bool donorHas(const Fr4nkyProcessor &proc, const CDef &d)
{
    const int fsrc = fltSrc((int)proc.value(FLT_SRC));
    if (d.param == F_POST)
        return fsrc == S_PP;
    if (d.param == F_SPREAD)
        return fsrc == S_AR || fsrc == S_MT;
    if (d.param == RV_ERA)
        return (int)proc.value(RV_SRC) == 3;
    if (d.param == CH_TYPE || d.param == CH_MODE || d.param == CH_FB)   /* (PIPAPO's own; the others: rate, depth, level) */
        return (int)proc.value(CH_SRC) == 1;
    return true;
}

/* each part's plate (w, h) */
const float PLATE[Panel::NMODULE][2] = {{620, 340}, {280, 340}, {680, 340}, {640, 210}, {210, 210}, {470, 210}, {250, 210}, {140, 266},
                                        {240, 266}, {170, 266}, {260, 266}, {240, 266}, {250, 266}, {240, 266}, {600, 222}, {990, 222}};
/* the groups' names over the controls: part, x0, x1, y */
struct GDef {
    int mod;
    float x0, x1, y;
    const char *name;
};
const GDef GROUPS[] = {{Panel::M_ENV, 26, 276, 64, "FILTER ENVELOPE"}, {Panel::M_ENV, 312, 562, 64, "AMP ENVELOPE"},
                       {Panel::M_MOD, 115, 445, 44, "SOURCE  >  DESTINATION  >  AMOUNT"}, {Panel::M_PM, 30, 250, 176, "DESTINATIONS"},
                       {Panel::M_LFO, 16, 184, 150, "AMOUNT TO"}, {Panel::M_GLB, 130, 250, 14, "LOW SPLIT"}};
float GROUP_Y[sizeof GROUPS / sizeof GROUPS[0]];   /* (where each group's line ended up) */
/* how a part's layout was spread: x' = ax + (x - bx) * kx (and y), sizes * s */
struct Spread {
    float ax = 0, bx = 0, kx = 1, ay = 0, by = 0, ky = 1, s = 1;
    float X(float x) const { return ax + (x - bx) * kx; }
    float Y(float y) const { return ay + (y - by) * ky; }
} SPREAD[Panel::NMODULE];

/* the controls spread over the whole plate (below its title, above the effects' arrows), no empty band left: the
 * positions pulled apart as far as fits, the knobs a little bigger where there is room (never more than the
 * spacing grows, so nothing that was apart can touch) */
void spreadLayout()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    for (size_t gi = 0; gi < sizeof GROUPS / sizeof GROUPS[0]; gi++)
        GROUP_Y[gi] = GROUPS[gi].y;
    for (int m = 0; m < Panel::NMODULE; m++) {
        if (m == Panel::M_PL || m == Panel::M_FLT || m == Panel::M_CH || m == Panel::M_RV || m == Panel::M_LF || m == Panel::M_GLB)   /* (laid out by hand) */
            continue;
        std::vector<CDef *> cs;
        for (auto &d : CTRL)
            if (d.mod == m)
                cs.push_back(&d);
        if (cs.empty())
            continue;
        const bool fx = m >= Panel::M_DS && m <= Panel::M_SX;
        const float W = PLATE[m][0], H = PLATE[m][1];
        const float x0 = 14.0f, x1 = W - 14.0f, y0 = 46.0f, y1 = H - (fx ? 30.0f : 24.0f);
        float bx0 = 1e9f, bx1 = -1e9f, by0 = 1e9f, by1 = -1e9f;
        for (auto *d : cs)
            bx0 = jmin(bx0, d->x), bx1 = jmax(bx1, d->x), by0 = jmin(by0, d->y), by1 = jmax(by1, d->y);
        for (auto &gd : GROUPS)
            if (gd.mod == m)
                bx0 = jmin(bx0, gd.x0), bx1 = jmax(bx1, gd.x1), by0 = jmin(by0, gd.y), by1 = jmax(by1, gd.y);
        Spread sp;
        sp.bx = (bx0 + bx1) * 0.5f, sp.by = (by0 + by1) * 0.5f;
        sp.ax = (x0 + x1) * 0.5f, sp.ay = (y0 + y1) * 0.5f;
        /* every control's box (with its name) and every group line, for a pull k and a knob growth s */
        /* a group's line keeps its distance above the row it heads (the knobs' growth added) */
        auto groupY = [&](const GDef &gd, float ky, float sg) {
            float row = 1e9f;
            for (auto *d : cs)
                if (d->y > gd.y)
                    row = jmin(row, d->y);
            if (row > 1e8f)
                return sp.ay + (gd.y - sp.by) * ky;
            float up = 0.0f;                         /* (the tallest control on that row: how much it grew upwards) */
            for (auto *d : cs)
                if (std::abs(d->y - row) < 1.0f && (d->kind == CK_KNOB || d->kind == CK_BTN))
                    up = jmax(up, d->size * 0.5f * (sg - 1.0f));
            return sp.ay + (row - sp.by) * ky - (row - gd.y) - up;
        };
        auto boxes = [&](float kx, float ky, float sg) {
            std::vector<Rectangle<float>> b;           /* (a control's body and its name apart: names may share room) */
            for (auto *d : cs) {
                const float cx = sp.ax + (d->x - sp.bx) * kx, cy = sp.ay + (d->y - sp.by) * ky;
                const bool named = d->label[0] != 0;
                switch (d->kind) {
                case CK_KNOB: {
                    const float z = d->size * sg;
                    b.push_back(Rectangle<float>(z, z).withCentre({cx, cy}));
                    b.push_back(named ? Rectangle<float>(72.0f, 15.0f).withCentre({cx, cy + z * 0.5f + 7.0f}) : Rectangle<float>());
                    break;
                }
                case CK_BTN: {
                    const float z = d->size * sg;
                    b.push_back(Rectangle<float>(z * 1.5f, z + 10.0f).withCentre({cx, cy - 5.0f}));
                    b.push_back(Rectangle<float>(66.0f, 15.0f).withCentre({cx, cy + z * 0.5f + 9.0f}));
                    break;
                }
                default:
                    b.push_back(Rectangle<float>(d->w, d->size).withCentre({cx, cy}));
                    b.push_back(named ? Rectangle<float>(d->w, 15.0f).withCentre({cx, cy - d->size * 0.5f - 9.0f}) : Rectangle<float>());
                    break;
                }
            }
            for (auto &gd : GROUPS)
                if (gd.mod == m) {
                    const float cy = groupY(gd, ky, sg);
                    b.push_back({sp.ax + (gd.x0 - sp.bx) * kx, cy - 7.0f, (gd.x1 - gd.x0) * kx, 14.0f});
                }
            return b;
        };
        /* the room: the plate below its title, or what the layout already took if that was more */
        float rx0 = x0, rx1 = x1, ry0 = y0, ry1 = y1;
        {
            sp.ax = sp.bx, sp.ay = sp.by;            /* (as drawn) */
            float cx0 = 1e9f, cx1 = -1e9f, cy0 = 1e9f, cy1 = -1e9f;
            for (auto &b : boxes(1.0f, 1.0f, 1.0f))
                if (!b.isEmpty())
                    cx0 = jmin(cx0, b.getX()), cx1 = jmax(cx1, b.getRight()), cy0 = jmin(cy0, b.getY()), cy1 = jmax(cy1, b.getBottom());
            rx0 = jmin(rx0, cx0), rx1 = jmax(rx1, cx1), ry0 = jmin(ry0, cy0), ry1 = jmax(ry1, cy1);
            /* the layout spreads about the middle of its room */
            sp.ax = sp.bx + (rx0 + rx1 - cx0 - cx1) * 0.5f, sp.ay = sp.by + (ry0 + ry1 - cy0 - cy1) * 0.5f;
        }
        auto inside = [&](float kx, float ky, float sg) {
            for (auto &b : boxes(kx, ky, sg))
                if (!b.isEmpty() && (b.getX() < rx0 - 0.5f || b.getRight() > rx1 + 0.5f || b.getY() < ry0 - 0.5f || b.getBottom() > ry1 + 0.5f))
                    return false;
            return true;
        };
        auto apart = [&](float kx, float ky, float sg) {
            auto b = boxes(kx, ky, sg);
            auto a0 = boxes(1.0f, 1.0f, 1.0f);   /* (pairs that touched as drawn may still: a name under its group line) */
            for (size_t i = 0; i < b.size(); i++)
                for (size_t j = i + 1; j < b.size(); j++)
                    if (!b[i].isEmpty() && !b[j].isEmpty() && b[i].reduced(2.0f).intersects(b[j].reduced(2.0f)) &&
                        !(i % 2 == 1 && j % 2 == 1 && j < cs.size() * 2 && a0[i].reduced(2.0f).intersects(a0[j].reduced(2.0f))))
                        return false;
            return true;
        };
        auto search = [&](auto ok, float lo, float hi) {
            if (!ok(lo))
                return lo;
            for (int i = 0; i < 18; i++) {
                const float mid = (lo + hi) * 0.5f;
                (ok(mid) ? lo : hi) = mid;
            }
            return lo;
        };
        /* for a knob growth: the widest pull each way that still fits */
        auto pulls = [&](float sg, float &kx, float &ky) {
            kx = search([&](float k) { return k <= 1.0f || inside(k, 1.0f, sg); }, 1.0f, 1.8f);
            ky = search([&](float k) { return k <= 1.0f || inside(1.0f, k, sg); }, 1.0f, 1.8f);
            if (!inside(kx, 1.0f, sg))
                kx = 1.0f;
            if (!inside(1.0f, ky, sg))
                ky = 1.0f;
            return inside(kx, ky, sg) && apart(kx, ky, sg);
        };
        float kx = 1.0f, ky = 1.0f;
        /* the knobs as big as the room allows (up to a third bigger), the rest of the room between them */
        sp.s = search([&](float sg) { float a, b; return sg <= 1.0f || pulls(sg, a, b); }, 1.0f, 1.33f);
        pulls(sp.s, kx, ky);
        sp.kx = kx, sp.ky = ky;
        {
            /* the whole of it in the middle of its room (a pull that only moved one row off-centre is undone here) */
            float cx0 = 1e9f, cx1 = -1e9f, cy0 = 1e9f, cy1 = -1e9f;
            for (auto &b : boxes(kx, ky, sp.s))
                if (!b.isEmpty())
                    cx0 = jmin(cx0, b.getX()), cx1 = jmax(cx1, b.getRight()), cy0 = jmin(cy0, b.getY()), cy1 = jmax(cy1, b.getBottom());
            sp.ax += (rx0 + rx1 - cx0 - cx1) * 0.5f;
            sp.ay += (ry0 + ry1 - cy0 - cy1) * 0.5f - jmin(8.0f, (ry1 - ry0 - (cy1 - cy0)) * 0.3f);   /* (a hair above the middle) */
        }
        for (size_t gi = 0; gi < sizeof GROUPS / sizeof GROUPS[0]; gi++)
            if (GROUPS[gi].mod == m)
                GROUP_Y[gi] = groupY(GROUPS[gi], ky, sp.s);
        for (auto *d : cs) {
            d->x = sp.X(d->x), d->y = sp.Y(d->y);
            if (d->kind == CK_KNOB || d->kind == CK_BTN)
                d->size *= sp.s;
        }
        SPREAD[m] = sp;
    }
}

/* a control's label as the part's donor names it */
String labelOf(const Panel &pn, const CDef &c)
{
    const int osrc = oscSrc((int)pn.proc.value(OSC_SRC));
    if (c.param == O_CHAR && c.kind == CK_KNOB)
        return charLabel(osrc);
    if ((c.param == O_WAVE_A || c.param == O_WAVE_B) && c.kind == CK_KNOB) {
        String w = waveLabel(osrc);
        return w + (c.param == O_WAVE_A ? " A" : " B");
    }
    if (c.param == F_SPREAD && fltSrc((int)pn.proc.value(FLT_SRC)) == S_MT)
        return "SPACING";   /* (MATRATZE: how far its two ladders sit apart) */
    if ((c.param == DR_TONE || c.param == DR_MOTION) && (int)pn.proc.value(DR_SRC) == DR_COLLAPSE)
        return c.param == DR_TONE ? "MASS" : "MUTATE";   /* (COLLAPSE's own names) */
    if (c.param == RV_MORPH) {
        int rv = (int)pn.proc.value(RV_SRC);
        return rv == 1 ? "SIZE" : rv == 2 ? "BRIGHT" : rv == 4 ? "SHIMMER" : "MORPH";
    }
    if (c.param == SX_X || c.param == SX_Y || c.param == SX_Z)
        return String(solFxLabel((int)pn.proc.value(SX_L), c.param - SX_X)).toUpperCase();
    return c.label;
}

/* --------------------------------------------------------------------- a knob --- */
class Knob : public Component, public Panel::Live
{
public:
    Knob(Panel &p, const CDef &d) : pn(p), def(d) { setRepaintsOnMouseActivity(false); }
    static constexpr float BODY = 0.9f;   /* the donor knob's picture (its shadow in it) over the component */
    static Rectangle<float> capOf(Rectangle<float> r)
    {
        float s = jmin(r.getWidth(), r.getHeight()) * 0.8f;
        return r.withSizeKeepingCentre(s, s);
    }
    void paint(Graphics &g) override
    {
        const auto st = pn.styleOf(def.mod);
        const int h = getX() * 7 + getY() * 131;
        const float twist = ((float)((h * 37) % 41) / 41.0f - 0.5f) * 0.07f;
        auto body = getLocalBounds().toFloat();
        body = body.withSizeKeepingCentre(body.getWidth() * BODY, body.getWidth() * BODY);
        dart::lampOnNextKnob(labLampAt(getBounds().getCentre().toFloat()));
        const bool photo = dart::drawKnob(g, body, jlimit(0.0f, 1.0f, shown), st.art, h / 3, def.param == F_CUT || def.size >= 60.0f * SPREAD[def.mod].s, twist);   /* (by its size as drawn, before the spread) */
        if (photo) {                                 /* its own years: a little lighter or darker, grime in the skirt's low side */
            Random wr(h * 13 + 7);
            const auto cap = body.reduced(body.getWidth() * 0.08f);
            const float tone = (wr.nextFloat() - 0.5f) * 0.12f;
            g.setColour((tone > 0 ? Colours::white : Colours::black).withAlpha(std::abs(tone)));
            g.fillEllipse(cap);
            Path grime;
            const float a0 = 1.9f + wr.nextFloat() * 0.8f, a1 = a0 + 0.8f + wr.nextFloat() * 1.2f;
            grime.addCentredArc(cap.getCentreX(), cap.getCentreY(), cap.getWidth() * 0.47f, cap.getHeight() * 0.47f, 0.0f, a0, a1, true);
            g.setColour(Colour(0xff1a140c).withAlpha(0.18f + 0.15f * wr.nextFloat()));
            g.strokePath(grime, PathStrokeType(cap.getWidth() * 0.06f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        if (!photo)
            rvart::knobPointer(g, capOf(getLocalBounds().toFloat()), jlimit(0.0f, 1.0f, shown), 2.4f / MathConstants<float>::pi,
                               st.knob, 1 + h);
    }
    void poll() override
    {
        float v = param() ? param()->getValue() : 0.0f;
        if (v != shown) {
            shown = v;
            repaint();
        }
    }
    RangedAudioParameter *param() const { return pn.proc.param(def.param); }
    void mouseDown(const MouseEvent &e) override
    {
        right = e.mods.isPopupMenu();
        if (hostMenu(*this, e, param()))
            return;
        startY = e.position.y;
        startV = param()->getValue();
        swtd::gestureBegin(param());
        pn.touch(def.param, getBounds());
    }
    void mouseDrag(const MouseEvent &e) override
    {
        if (right)
            return;
        float dy = startY - e.position.y;
        float v = jlimit(0.0f, 1.0f, startV + dy / (e.mods.isShiftDown() ? 900.0f : 220.0f));
        if (auto *ip = dynamic_cast<AudioParameterInt *>(param())) {
            const int lo = ip->getRange().getStart(), hi = ip->getRange().getEnd();
            v = param()->convertTo0to1((float)jlimit(lo, hi, (int)std::lround(param()->convertFrom0to1(startV) + dy / 9.0f)));
        }
        param()->setValueNotifyingHost(v);
        pn.touch(def.param, getBounds());
    }
    void mouseUp(const MouseEvent &) override
    {
        if (right) {
            right = false;
            return;
        }
        swtd::gestureEnd(param());
    }
    void mouseDoubleClick(const MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        swtd::gestureBegin(param());
        param()->setValueNotifyingHost(param()->getDefaultValue());
        swtd::gestureEnd(param());
    }
    void mouseWheelMove(const MouseEvent &, const MouseWheelDetails &w) override
    {
        if (w.deltaY == 0.0f)
            return;
        float step = dynamic_cast<AudioParameterInt *>(param()) ? param()->convertTo0to1(param()->convertFrom0to1(param()->getValue()) + ((float) swtd::wheelSteps(this, w))) - param()->getValue() : (w.deltaY > 0 ? 0.01f : -0.01f);
        param()->setValueNotifyingHost(jlimit(0.0f, 1.0f, param()->getValue() + step));
        swtd::gestureTouch(this, param());
        pn.touch(def.param, getBounds());
    }

    Panel &pn;
    const CDef &def;

private:
    float shown = -1.0f, startY = 0.0f, startV = 0.0f;
    bool right = false;
};

/* ------------------------------------------------------------------- a button --- */
static constexpr float BTN_TOP = 14.0f;   /* (a button's body starts this far below its top: its LED above, with air between) */
class Btn : public Component, public Panel::Live
{
public:
    Btn(Panel &p, const CDef &d) : pn(p), def(d) {}
    static Rectangle<float> capOf(Rectangle<float> r) { return r.reduced(1.0f).withTrimmedTop(r.getHeight() * 0.0f); }
    void paint(Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        rvui::drawLed(g, {b.getCentreX(), 4.0f}, 6.0f, on ? 1.0f : 0.0f);
        if (down) {
            g.setColour(Colours::black.withAlpha(0.18f));
            g.fillRoundedRectangle(b.withTrimmedTop(BTN_TOP).reduced(2.0f), 3.0f);
        }
    }
    void poll() override
    {
        bool v = pn.proc.value(def.param) >= 0.5f;
        if (v != on) {
            on = v;
            repaint();
        }
    }
    void mouseDown(const MouseEvent &e) override
    {
        if (hostMenu(*this, e, pn.proc.param(def.param)))
            return;
        down = true;
        repaint();
        pn.proc.setValue(def.param, on ? 0.0f : 1.0f);
    }
    void mouseUp(const MouseEvent &) override
    {
        down = false;
        repaint();
    }
    Panel &pn;
    const CDef &def;

private:
    bool on = false, down = false;
};

/* ------------------------------------------- a selector: a little glass display, a click lists the choices --- */
/* a small screen that has seen the lab: phosphor glowing through dirty, scratched, sometimes cracked glass, the
 * scanlines showing, its corners burnt dark; each one wrecked its own way (`seed`) */
static void wreckedScreen(Graphics &g, Rectangle<float> b, Colour ink, const String &txt, Justification just, float fontH, int seed, bool arrow)
{
    Random r(seed * 7919 + 13);
    g.setColour(Colours::black.withAlpha(0.6f));
    g.fillRoundedRectangle(b, 3.5f);
    auto in = b.reduced(1.5f);
    g.setColour(Colour(0xff050605));
    g.fillRoundedRectangle(in, 2.5f);
    {
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(in.toNearestInt());
        /* the phosphor's haze behind the text */
        g.setGradientFill(ColourGradient(ink.withAlpha(0.26f), in.getCentreX(), in.getCentreY(), ink.withAlpha(0.03f), in.getX(), in.getY(), true));
        g.fillRect(in);
        /* the text: its bloom (soft copies round it), then the lit strokes, a hot core */
        const auto tr = in.reduced(6.0f, 0.0f).withTrimmedRight(arrow ? 9.0f : 0.0f).toNearestInt();
        g.setFont(rvui::font(Face::mono, fontH));
        {
            /* the bloom: the text blurred wide (drawn small and blown up), twice */
            const int bw = jmax(1, tr.getWidth()), bh = jmax(1, tr.getHeight());
            Image glow(Image::ARGB, jmax(1, bw / 3), jmax(1, bh / 3), true);
            {
                Graphics gg(glow);
                gg.addTransform(AffineTransform::scale(1.0f / 3.0f));
                gg.setFont(rvui::font(Face::mono, fontH));
                gg.setColour(ink);
                gg.drawFittedText(txt, Rectangle<int>(0, 0, bw, bh), just, 1, 0.8f);
            }
            g.setColour(Colours::black.withAlpha(0.9f));
            g.drawImage(glow, tr.toFloat().expanded(3.0f), RectanglePlacement::stretchToFit);
        }
        g.setColour(ink.brighter(0.35f));
        g.drawFittedText(txt, tr, just, 1, 0.8f);
        g.setColour(ink.interpolatedWith(Colours::white, 0.6f).withAlpha(0.2f));
        g.drawFittedText(txt, tr, just, 1, 0.8f);
        if (arrow) {
            Path tri;
            float cx = in.getRight() - 8.0f, cy = in.getCentreY();
            tri.addTriangle(cx - 3.5f, cy - 2.0f, cx + 3.5f, cy - 2.0f, cx, cy + 2.5f);
            g.setColour(ink.withAlpha(0.75f));
            g.fillPath(tri);
        }
        /* scanlines */
        g.setColour(Colours::black.withAlpha(0.15f));
        for (float y = in.getY() + 1.0f; y < in.getBottom(); y += 2.0f)
            g.drawHorizontalLine((int)y, in.getX(), in.getRight());
        /* a dead stripe now and then */
        if (r.nextFloat() < 0.35f) {
            const float x = in.getX() + in.getWidth() * (0.15f + 0.7f * r.nextFloat());
            g.setColour(Colours::black.withAlpha(0.3f));
            g.fillRect(x, in.getY(), 1.0f + r.nextFloat(), in.getHeight());
        }
        /* burnt corners */
        for (int k = 0; k < 2; k++) {
            const bool left = r.nextBool();
            const Point<float> c(left ? in.getX() : in.getRight(), r.nextBool() ? in.getY() : in.getBottom());
            const float rad = in.getHeight() * (0.5f + r.nextFloat() * 0.7f);
            g.setGradientFill(ColourGradient(Colour(0xff0a0603).withAlpha(0.55f), c.x, c.y, Colours::transparentBlack, c.x + rad, c.y, true));
            g.fillRect(in);
        }
        /* the glass: grime, scratches, sometimes a crack */
        for (int k = 0; k < 10; k++) {
            const float d = 0.6f + r.nextFloat() * 1.6f;
            g.setColour((r.nextBool() ? Colour(0xff8a8170) : Colour(0xff2a2218)).withAlpha(0.15f + 0.3f * r.nextFloat()));
            g.fillEllipse(in.getX() + r.nextFloat() * in.getWidth(), in.getY() + r.nextFloat() * in.getHeight(), d, d);
        }
        for (int k = 0; k < 3; k++) {
            const float x0 = in.getX() + r.nextFloat() * in.getWidth(), y0 = in.getY() + r.nextFloat() * in.getHeight();
            const float len = 8.0f + r.nextFloat() * in.getWidth() * 0.4f, a = -0.5f + r.nextFloat();
            g.setColour(Colours::white.withAlpha(0.06f + 0.08f * r.nextFloat()));
            g.drawLine(x0, y0, x0 + std::cos(a) * len, y0 + std::sin(a) * len, 0.5f);
        }
        if (r.nextFloat() < 0.45f) {
            Path crack;
            Point<float> p(r.nextBool() ? in.getX() : in.getRight(), in.getY() + r.nextFloat() * in.getHeight());
            crack.startNewSubPath(p);
            const float dir = p.x < in.getCentreX() ? 1.0f : -1.0f;
            for (int k = 0; k < 6; k++) {
                p += Point<float>(dir * (4.0f + r.nextFloat() * 9.0f), (r.nextFloat() - 0.5f) * 7.0f);
                crack.lineTo(p);
                if (r.nextFloat() < 0.3f) {
                    crack.startNewSubPath(p);
                    crack.lineTo(p + Point<float>(dir * (3.0f + r.nextFloat() * 6.0f), (r.nextFloat() - 0.5f) * 10.0f));
                    crack.startNewSubPath(p);
                }
            }
            g.setColour(Colours::black.withAlpha(0.55f));
            g.strokePath(crack, PathStrokeType(1.1f));
            g.setColour(Colours::white.withAlpha(0.42f));
            g.strokePath(crack, PathStrokeType(0.6f), AffineTransform::translation(0.4f, -0.4f));
        }
        /* the lit strokes shine through the dirt */
        g.setColour(ink.brighter(0.5f).withAlpha(0.55f));
        g.drawFittedText(txt, tr, just, 1, 0.8f);
        /* its reflection, soft */
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.07f), in.getX(), in.getY(), Colours::transparentWhite, in.getX(), in.getCentreY(), false));
        g.fillRect(in.withHeight(in.getHeight() * 0.5f));
    }
    g.setColour(Colours::black.withAlpha(0.8f));
    g.drawRoundedRectangle(in, 2.5f, 1.0f);
}

class Sel : public Component, public Panel::Live
{
public:
    Sel(Panel &p, const CDef &d) : pn(p), def(d) { setMouseCursor(MouseCursor::PointingHandCursor); }
    String text() const
    {
        const float v = pn.proc.value(def.param);
        if (def.param == F_TYPE)
            return filterTypeName(fltSrc((int)pn.proc.value(FLT_SRC)), (int)v);
        if (def.param == O_OCT)
            return (v > 0 ? "+" : "") + String((int)v) + " OCT";
        if (def.param == DR_PROG)
            return droneProgName((int)pn.proc.value(DR_SRC), (int)v);
        if (def.param == PL_OCT)
            return "C" + String((int)v);
        if (auto *c = dynamic_cast<AudioParameterChoice *>(pn.proc.param(def.param)))
            return c->getCurrentChoiceName();
        return String((int)v);
    }
    void paint(Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        auto st = pn.styleOf(def.mod);
        wreckedScreen(g, b, st.accent, text(), Justification::centredLeft, jmin(14.5f, b.getHeight() * 0.62f), def.param * 31 + def.mod, true);
    }
    void poll() override
    {
        String t = text();
        if (t != shown) {
            shown = t;
            repaint();
        }
    }
    void mouseDown(const MouseEvent &e) override
    {
        auto *p = pn.proc.param(def.param);
        if (hostMenu(*this, e, p))
            return;
        PopupMenu m;
        m.setLookAndFeel(&getLookAndFeel());
        const auto &i = info(def.param);
        const int cur = (int)pn.proc.value(def.param);
        int n = (int)(i.hi - i.lo) + 1;
        if (def.param == F_TYPE)
            n = filterTypeCount(fltSrc((int)pn.proc.value(FLT_SRC)));
        if (def.param == DR_PROG)
            n = droneProgCount((int)pn.proc.value(DR_SRC));
        for (int k = 0; k < n; k++) {
            int v = (int)i.lo + k;
            String name;
            if (def.param == F_TYPE)
                name = filterTypeName(fltSrc((int)pn.proc.value(FLT_SRC)), k);
            else if (def.param == O_OCT)
                name = (v > 0 ? "+" : "") + String(v);
            else if (def.param == DR_PROG)
                name = droneProgName((int)pn.proc.value(DR_SRC), k);
            else if (def.param == PL_OCT)
                name = "C" + String(v);
            else if (auto *c = dynamic_cast<AudioParameterChoice *>(p))
                name = c->choices[k];
            else
                name = String(v);
            m.addItem(k + 1, name, true, v == cur);
        }
        SafePointer<Sel> self(this);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [self, lo = (int)i.lo](int r) {
            if (self != nullptr && r > 0)
                self->pn.proc.setValue(self->def.param, (float)(lo + r - 1));
        });
    }
    void mouseWheelMove(const MouseEvent &, const MouseWheelDetails &w) override
    {
        const auto &i = info(def.param);
        int hi = (int)i.hi;
        if (def.param == F_TYPE)
            hi = filterTypeCount(fltSrc((int)pn.proc.value(FLT_SRC))) - 1;
        if (def.param == DR_PROG)
            hi = droneProgCount((int)pn.proc.value(DR_SRC)) - 1;
        int v = jlimit((int)i.lo, hi, (int)pn.proc.value(def.param) + (swtd::wheelSteps(this, w)));
        pn.proc.setValue(def.param, (float)v);
    }
    Panel &pn;
    const CDef &def;

private:
    String shown;
};


/* ------------------------------------------- SOLARIUM-23A's touch plates: twelve brass plates on its VCO A and B --- */
class TouchPlates : public Component, public Panel::Live
{
public:
    TouchPlates(Panel &p) : pn(p) { setMouseCursor(MouseCursor::PointingHandCursor); }
    /* the plates in a gentle wave, like on the SOLARIUM, room for their notes below */
    Rectangle<float> plate(int i) const
    {
        auto r = getLocalBounds().toFloat().reduced(6.0f, 4.0f).withTrimmedBottom(18.0f);
        const float w = r.getWidth() / 12.0f;
        static const float H[12] = {0.62f, 0.74f, 0.88f, 0.74f, 0.64f, 0.56f, 0.56f, 0.64f, 0.74f, 0.88f, 0.74f, 0.62f};
        auto p = Rectangle<float>(r.getX() + w * (float)i, r.getY(), w, r.getHeight()).reduced(w * 0.14f, 0.0f);
        const float h = r.getHeight() * H[i];
        return p.withHeight(h).withY(r.getBottom() - h - (r.getHeight() - h) * 0.5f);
    }
    int plateAt(Point<float> p) const
    {
        for (int i = 0; i < 12; i++)
            if (plate(i).expanded(3.0f, 6.0f).contains(p))
                return i;
        return -1;
    }
    void paint(Graphics &g) override
    {
        static const char *const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        const unsigned down = pn.proc.stage2().platesDown.load() | pn.proc.stage2().platesLatched.load();   /* (HOLD's ringing ones lit too) */
        const int oct = (int)pn.proc.value(PL_OCT);
        for (int i = 0; i < 12; i++) {
            auto p = plate(i);
            const bool lit = (down >> i) & 1u;
            /* its shadow in the panel, then the brass: darkened with age, rubbed bright where it is touched */
            g.setColour(Colours::black.withAlpha(0.55f));
            g.fillRoundedRectangle(p.expanded(1.5f).translated(0.8f, 2.0f), 2.0f);
            g.setGradientFill(ColourGradient(lit ? Colour(0xffe8c278) : Colour(0xffa98a4c), p.getX(), p.getY(),
                                             lit ? Colour(0xffa8803a) : Colour(0xff5e4a24), p.getRight(), p.getBottom(), false));
            g.fillRoundedRectangle(p, 1.5f);
            g.setColour(Colour(0xfff0d89a).withAlpha(0.45f));
            g.drawLine(p.getX() + 1.0f, p.getY() + 0.5f, p.getRight() - 1.0f, p.getY() + 0.5f, 0.8f);
            g.drawLine(p.getX() + 0.5f, p.getY() + 1.0f, p.getX() + 0.5f, p.getBottom() - 1.0f, 0.8f);
            g.setColour(Colour(0xff1c150a).withAlpha(0.8f));
            g.drawLine(p.getX() + 1.0f, p.getBottom() - 0.5f, p.getRight() - 1.0f, p.getBottom() - 0.5f, 0.8f);
            g.drawLine(p.getRight() - 0.5f, p.getY() + 1.0f, p.getRight() - 0.5f, p.getBottom() - 1.0f, 0.8f);
            /* the thumb's polish in the middle */
            g.setGradientFill(ColourGradient(Colours::white.withAlpha(lit ? 0.22f : 0.15f), p.getCentreX(), p.getCentreY(),
                                             Colours::transparentWhite, p.getCentreX() + p.getWidth() * 0.8f, p.getCentreY(), true));
            g.fillRect(p.reduced(1.0f));
            for (float y = p.getY() + 4.0f; y < p.getBottom() - 3.0f; y += 4.0f) {   /* its grooves */
                g.setColour(Colour(0xff1c150a).withAlpha(0.8f));
                g.fillRect(p.getX() + 3.0f, y, p.getWidth() - 6.0f, 1.3f);
                g.setColour(Colours::white.withAlpha(0.08f));
                g.fillRect(p.getX() + 3.0f, y + 1.3f, p.getWidth() - 6.0f, 0.6f);
            }
            Random rnd(i * 77 + 5);      /* verdigris and dirt, more at the edges */
            for (int k = 0; k < 14; k++) {
                const bool edge = rnd.nextFloat() < 0.6f;
                float x = p.getX() + (edge ? (rnd.nextBool() ? 1.0f : p.getWidth() - 5.0f) : rnd.nextFloat() * p.getWidth());
                float y = p.getY() + rnd.nextFloat() * p.getHeight();
                g.setColour((rnd.nextBool() ? Colour(0xff4f7a5c) : Colour(0xff20170c)).withAlpha(0.15f + 0.25f * rnd.nextFloat()));
                g.fillEllipse(x, y, 2.0f + rnd.nextFloat() * 3.5f, 2.0f + rnd.nextFloat() * 3.0f);
            }
            /* the note it plays, printed under it */
            g.setColour(pn.styleOf(Panel::M_PL).legend.withAlpha(0.8f));
            g.setFont(rvui::font(Face::label, 12.0f));
            g.drawFittedText(String(NOTE[i]) + String(oct), Rectangle<int>((int)p.getX() - 6, getHeight() - 17, (int)p.getWidth() + 12, 16),
                             Justification::centred, 1, 0.8f);
        }
    }
    void poll() override
    {
        const unsigned d = pn.proc.stage2().platesDown.load();
        const int oct = (int)pn.proc.value(PL_OCT);
        if (d != shownDown || oct != shownOct) {
            shownDown = d, shownOct = oct;
            repaint();
        }
    }
    void press(int i, const MouseEvent &e)
    {
        if (i == held)
            return;
        auto &s = pn.proc.stage2();
        if (held >= 0)
            s.platesDown.fetch_and(~(1u << held));
        held = i;
        if (i >= 0) {
            /* how hard: low on the plate is a firm press, the top a light one */
            const auto p = plate(i);
            s.plateVel[i].store(jlimit(0.3f, 1.0f, 0.4f + 0.6f * (e.position.y - p.getY()) / p.getHeight()));
            s.platesDown.fetch_or(1u << i);
        }
        repaint();
    }
    void mouseDown(const MouseEvent &e) override { press(plateAt(e.position), e); }
    void mouseDrag(const MouseEvent &e) override { press(plateAt(e.position), e); }   /* glide across them */
    void mouseUp(const MouseEvent &e) override { press(-1, e); }
    Panel &pn;

private:
    int held = -1, shownOct = -1;
    unsigned shownDown = 0;
};

/* ------------------------------------------- a readout: what the wave knobs mean with this donor --- */
class Readout : public Component, public Panel::Live
{
public:
    Readout(Panel &p, const CDef &d) : pn(p), def(d) { setInterceptsMouseClicks(false, false); }
    String text() const
    {
        char b[64];
        const int src = oscSrc((int)pn.proc.value(OSC_SRC));
        if (def.param == O_CHAR)
            charText(src, pn.proc.value(O_CHAR), b, 64);
        else
            waveText(src | (def.param == O_WAVE_B ? 0x100 : 0), pn.proc.value(def.param), b, 64);
        return b;
    }
    void paint(Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        auto st = pn.styleOf(def.mod);
        wreckedScreen(g, b, st.accent, text(), Justification::centred, 13.0f, def.param * 17 + 5, false);
    }
    void poll() override
    {
        String t = text();
        if (t != shown) {
            shown = t;
            repaint();
        }
    }
    Panel &pn;
    const CDef &def;

private:
    String shown;
};

/* ------------------------------------- a part's name plate: whose part it is; a click fits another --- */
class SlotPlate : public Component
{
public:
    SlotPlate(Panel &p, int m) : mod(m), pn(p)
    {
        setMouseCursor(MouseCursor::PointingHandCursor);
        setTitle("Donor");
    }
    void paint(Graphics &g) override
    {
        if (over) {
            g.setColour(Colours::white.withAlpha(0.10f));
            g.fillRoundedRectangle(getLocalBounds().toFloat(), 3.0f);
        }
    }
    void mouseEnter(const MouseEvent &) override { over = true; repaint(); }
    void mouseExit(const MouseEvent &) override { over = false; repaint(); }
    void mouseDown(const MouseEvent &e) override
    {
        const int sp = pn.slotParam(mod);
        auto *p = pn.proc.param(sp);
        if (hostMenu(*this, e, p))
            return;
        auto *c = dynamic_cast<AudioParameterChoice *>(p);
        if (c == nullptr)
            return;
        PopupMenu m;
        m.setLookAndFeel(&getLookAndFeel());
        m.addSectionHeader("FIT A PART FROM");
        juce::SharedResourcePointer<fk::Loot> loot;
        for (int k = 0; k < c->choices.size(); k++) {
            const int pz = loot->prizeOf(sp, k);
            if (pz >= 0 && !loot->has(pz))            /* (locked: how to earn it, how far along) */
                m.addItem(k + 1, (pz == fk::Loot::BRIDE ? String("???") : c->choices[k]) + "   - LOCKED: " + fk::Loot::prize(pz).how + " (" + loot->progress(pz) + ")", false, false);
            else
                m.addItem(k + 1, c->choices[k], true, k == c->getIndex());
        }
        SafePointer<SlotPlate> self(this);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [self, sp](int r) {
            if (self != nullptr && r > 0) {
                self->pn.proc.setValue(sp, (float)(r - 1));
                juce::SharedResourcePointer<fk::Loot> l;
                l->fitted(sp, r - 1);
            }
        });
    }

    int mod;

private:
    Panel &pn;
    bool over = false;
};

/* ------------------------------------------- the preset bar: back, next, the name (a list), SAVE --- */
class PresetBar : public Component, public Panel::Live
{
public:
    explicit PresetBar(Panel &p) : pn(p) {}
    Rectangle<float> prevBox() const { return {0, 0, 34, (float)getHeight()}; }
    Rectangle<float> nextBox() const { return {36, 0, 34, (float)getHeight()}; }
    Rectangle<float> saveBox() const { return {(float)getWidth() - 144, 0, 70, (float)getHeight()}; }
    Rectangle<float> shareBox() const { return {(float)getWidth() - 72, 0, 72, (float)getHeight()}; }
    Rectangle<float> communityBox() const { return {(float)getWidth() - 262, 0, 114, (float)getHeight()}; }
    Rectangle<float> nameBox() const { return {74, 0, (float)getWidth() - 340, (float)getHeight()}; }
    void paint(Graphics &g) override
    {
        auto glass = [&](Rectangle<float> r) {
            g.setColour(Colours::black.withAlpha(0.6f));
            g.fillRoundedRectangle(r, 4.0f);
            g.setGradientFill(ColourGradient(Colour(0xff0d1410), 0, r.getY(), Colour(0xff050806), 0, r.getBottom(), false));
            g.fillRoundedRectangle(r.reduced(1.5f), 3.0f);
            g.setColour(Colours::white.withAlpha(0.05f));
            g.fillRoundedRectangle(r.reduced(2.0f).withHeight(r.getHeight() * 0.4f), 2.5f);
        };
        const Colour green(0xff9dff6a);
        for (auto r : {prevBox(), nextBox(), saveBox(), shareBox(), communityBox()})
            glass(r);
        glass(nameBox());
        g.setColour(green.withAlpha(0.85f));
        auto arrow = [&](Rectangle<float> r, bool left) {
            Path p;
            float cx = r.getCentreX(), cy = r.getCentreY(), s = 6.0f;
            if (left)
                p.addTriangle(cx + s * 0.6f, cy - s, cx + s * 0.6f, cy + s, cx - s * 0.8f, cy);
            else
                p.addTriangle(cx - s * 0.6f, cy - s, cx - s * 0.6f, cy + s, cx + s * 0.8f, cy);
            g.fillPath(p);
        };
        arrow(prevBox(), true);
        arrow(nextBox(), false);
        g.setFont(rvui::font(Face::mono, 15.0f));
        g.drawText("SAVE", saveBox(), Justification::centred);
        g.drawText("SHARE", shareBox(), Justification::centred);
        g.setFont(rvui::font(Face::mono, 13.0f));
        g.drawText("COMMUNITY", communityBox(), Justification::centred);
        g.setColour(green);
        g.setFont(rvui::font(Face::mono, 19.0f));
        g.drawFittedText(pn.proc.presetName.toUpperCase(), nameBox().reduced(12, 0).toNearestInt(), Justification::centred, 1, 0.8f);
    }
    void poll() override
    {
        if (pn.proc.presetName != shown) {
            shown = pn.proc.presetName;
            repaint();
        }
    }
    void mouseDown(const MouseEvent &e) override
    {
        auto p = e.position;
        if (prevBox().contains(p))
            pn.proc.stepPreset(-1);
        else if (nextBox().contains(p))
            pn.proc.stepPreset(1);
        else if (saveBox().contains(p))
            save();
        else if (shareBox().contains(p))
            share();
        else if (communityBox().contains(p)) {
            if (auto *ed = findParentComponentOfClass<Fr4nkyEditor>())
                ed->openCommunity();
        } else
            list();
    }

    /* SHARE: what it is (the COMMUNITY browser's category), then the patch and its last 10 seconds into a folder,
       the folder and the forum opened, the post's text ready to paste */
    void share()
    {
        SafePointer<PresetBar> self(this);
        swtd::community::pickCategory(this, [self](String cat) {
            if (self != nullptr)
                self->shareAs(cat);
        });
    }

private:
    void shareAs(const String &cat)
    {
        File wav, patch;
        String why;
        if (!pn.proc.share(wav, patch, why, cat)) {
            AlertWindow::showMessageBoxAsync(MessageBoxIconType::NoIcon, "SHARE", why, "OK", this);
            return;
        }
        wav.revealToUser();
        URL("https://discord.com/channels/1575084208001523804/1581083936598138941").launchInDefaultBrowser();
        SystemClipboard::copyTextToClipboard(patch.getFileNameWithoutExtension() + (cat.isNotEmpty() ? "  #" + cat.toLowerCase() : String())
                                             + "  - one line on what it is");
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::NoIcon, "SHARE YOUR MONSTER",
                                         "Your patch and its last seconds are in the folder that just opened:\n\n" + patch.getFileName() + "\n"
                                             + wav.getFileName() + "\n\nDrag both into the FR4NKY post in #presets on Discord, paste the text "
                                             "that's ready (Ctrl/Cmd+V) and say what it is.",
                                         "OK", this);
    }
    void list()
    {
        PopupMenu m, f, u;
        m.setLookAndFeel(&getLookAndFeel());
        for (int i = 0; i < presetCount(); i++) {   /* (a monster built from parts still locked: locked too, and it says why) */
            const auto need = pn.proc.presetNeeds(i);
            f.addItem(1 + i, need.isEmpty() ? String(preset(i).name) : String(preset(i).name) + "   - LOCKED: " + need, need.isEmpty());
        }
        auto users = pn.proc.userPresets();
        for (int i = 0; i < users.size(); i++)
            u.addItem(1000 + i, users[i].getFileNameWithoutExtension());
        m.addSubMenu("FACTORY MONSTERS", f);
        m.addSubMenu("YOUR MONSTERS", u, users.size() > 0);
        m.addSeparator();
        m.addItem(5000, "Open presets folder");
        SafePointer<PresetBar> self(this);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [self, users](int r) {
            if (self == nullptr || r <= 0)
                return;
            if (r == 5000) {
                self->pn.proc.userPresetDir().createDirectory();
                self->pn.proc.userPresetDir().startAsProcess();
            } else if (r >= 1000)
                self->pn.proc.loadUser(users[r - 1000]);
            else
                self->pn.proc.loadFactory(r - 1);
        });
    }
    void save()
    {
        auto *w = new AlertWindow("SAVE MONSTER", "A name for your monster:", MessageBoxIconType::NoIcon, this);
        w->addTextEditor("name", pn.proc.presetName);
        w->addButton("SAVE", 1, KeyPress(KeyPress::returnKey));
        w->addButton("CANCEL", 0, KeyPress(KeyPress::escapeKey));
        SafePointer<PresetBar> self(this);
        w->enterModalState(true, ModalCallbackFunction::create([self, w](int r) {
            if (self != nullptr && r == 1)
                self->pn.proc.saveUser(w->getTextEditorContents("name"));
        }), true);
    }
    Panel &pn;
    String shown;
};
} // namespace

/* ================================================================== the parts' places and looks === */
juce::Rectangle<float> Fr4nkyPanel::moduleRect(int m) const
{
    static const float R[NMODULE][4] = {
        {20, 84, 620, 340},  {650, 84, 280, 340},  {940, 84, 680, 340},                             /* row 1 */
        {20, 434, 640, 210}, {670, 434, 210, 210}, {890, 434, 470, 210}, {1370, 434, 250, 210},    /* row 2 */
        {20, 654, 140, 266}, {170, 654, 240, 266}, {420, 654, 170, 266}, {600, 654, 260, 266},     /* row 3 */
        {870, 654, 240, 266}, {1120, 654, 250, 266}, {1380, 654, 240, 266},
        {20, 930, 600, 222}, {630, 930, 990, 222}};                                                  /* row 4 */
    if (m >= M_DS && m <= M_SX) {                    /* row 3: the effects in the order they run */
        int ord[NFXORDER];
        fxOrder((int)proc.value(FX_ORDER), ord);
        float x = 20.0f;
        for (int k = 0; k < NFXORDER; k++) {
            const int mm = M_DS + ord[k];
            if (mm == m)
                return {x, R[m][1], R[m][2], R[m][3]};
            x += R[mm][2] + 10.0f;
        }
    }
    return {R[m][0], R[m][1], R[m][2], R[m][3]};
}

int Fr4nkyPanel::slotParam(int m) const
{
    static const int S[NMODULE] = {OSC_SRC, PM_SRC, FLT_SRC, -1, -1, MOD_SRC, -1, DS_SRC, CH_SRC, LF_SRC, DL_SRC, RV_SRC, SX_SRC, MS_SRC, DR_SRC, -1};
    return S[m];
}

bool Fr4nkyPanel::isEmpty(int m) const
{
    const int sp = slotParam(m);
    return sp >= 0 && sp != OSC_SRC && sp != FLT_SRC && proc.value(sp) < 0.5f;
}

juce::String Fr4nkyPanel::moduleTitle(int m) const
{
    static const char *const T[NMODULE] = {"OSCILLATORS", "POLY MOD", "FILTER", "ENVELOPES", "LFO 1", "MOD", "GLOBAL",
                                           "DIST", "CHORUS", "LO-FI", "DELAY", "REVERB", "FX", "MASTER", "DRONE",
                                           "TOUCH PLATES"};
    if (m == M_RV) {
        int rv = (int)proc.value(RV_SRC);
        return rv == 1 ? "HALL" : rv == 2 ? "PLATE" : "REVERB";
    }
    return T[m];
}

juce::Rectangle<float> Fr4nkyPanel::plateOf(int m) const
{
    auto r = moduleRect(m);
    float w = slotParam(m) >= 0 ? jmin(r.getWidth() * 0.52f, 210.0f) : 0.0f;
    return {r.getRight() - w - 10.0f, r.getY() + 7.0f, w, 22.0f};
}

/* each donor's paint, legends, glass and knobs (from their own panels) */
Fr4nkyPanel::Style Fr4nkyPanel::styleOf(int m) const
{
    auto st = styleRaw(m);
    /* the print: dark on a pale part, pale on a dark one */
    {
        /* whichever print reads better on the part (WCAG contrast against its worn surface) */
        auto lum = [](Colour c) {
            auto ch = [](float v) { return v <= 0.03928f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); };
            return 0.2126f * ch(c.getFloatRed()) + 0.7152f * ch(c.getFloatGreen()) + 0.0722f * ch(c.getFloatBlue());
        };
        const Colour dark(0xff15140f), light(0xffe8e8e2);
        const int si = m == M_DS ? (int)M_DL : m == M_LF ? (int)M_CH : m == M_DR ? (int)M_ENV : m;   /* (as materialOf) */
        const float L = lum(dart::skinMean(si).withMultipliedBrightness(0.85f));
        const float cDark = (L + 0.05f) / (lum(dark) + 0.05f), cLight = (lum(light) + 0.05f) / (L + 0.05f);
        st.legend = cDark > cLight ? dark : light;
    }
    return st;
}

Fr4nkyPanel::Style Fr4nkyPanel::styleRaw(int m) const
{
    auto mk = [](uint32_t top, uint32_t bottom, uint32_t legend, uint32_t accent, uint32_t glass, rvart::Tone k, int mat,
                 const char *donor, int art = dart::LAB) {
        Style s;
        s.art = art;
        s.top = Colour(top);
        s.bottom = Colour(bottom);
        s.legend = Colour(legend);
        s.accent = Colour(accent);
        s.glass = Colour(glass);
        s.knob = k;
        s.material = mat;
        s.donor = donor;
        return s;
    };
    /* the lab's look: every part on the same dark brushed steel, its donor shown by its colour (the glow along its
     * edges, its displays, its name plate); SOLARIUM-23A's in its pale enamel, DRUMFRUIT's a lighter grey */
    const uint32_t steelT = 0xff303337, steelB = 0xff222427, legend = 0xffe6e6e1, glass = 0xff07090b;
    auto donor = [&](int src) {
        switch (src) {
        case S_P6: return mk(steelT, steelB, legend, 0xffff7a2a, glass, rvart::BLACK, 1, "PROBLEM 6", dart::P6);
        case S_TG: return mk(steelT, steelB, legend, 0xffffa526, glass, rvart::BLACK, 1, "TREEGONE", dart::TG);
        case S_PP: return mk(steelT, steelB, legend, 0xff4fc3ff, glass, rvart::BLACK, 1, "PIPAPO", dart::PP);
        case S_K37: return mk(steelT, steelB, legend, 0xffffb54a, glass, rvart::BLACK, 1, "KONSEQUENT 73", dart::K37);
        case S_DU: return mk(steelT, steelB, legend, 0xff5fffe6, glass, rvart::BLACK, 1, "DURST", dart::DU);
        case S_SC: return mk(steelT, steelB, legend, 0xff59a8ff, glass, rvart::BLACK, 1, "SCH1T", dart::SC);
        case S_YR: return mk(steelT, steelB, legend, 0xffff3b30, glass, rvart::BLACK, 1, "YR-1998", dart::SC);
        case S_SOL: return mk(0xffc9c4b8, 0xffaaa598, 0xff23211e, 0xffff9a2e, glass, rvart::BLACK, 2, "SOLARIUM-23A", dart::SOL);
        case S_F5: return mk(steelT, steelB, legend, 0xffff4b3a, glass, rvart::BLACK, 1, "F1VE", dart::F5);
        case S_DR: return mk(steelT, steelB, legend, 0xffe3b25c, glass, rvart::BLACK, 1, "DR34MLESS", dart::P6);
        case S_MT: return mk(steelT, steelB, legend, 0xffffc861, glass, rvart::BLACK, 1, "MATRATZE", dart::K37);
        default: return mk(steelT, steelB, legend, 0xff58c8ff, glass, rvart::BLACK, 1, "CRUISE", dart::AR);
        }
    };
    auto lab = mk(steelT, steelB, legend, 0xff9dff6a, glass, rvart::BLACK, 1, "FR4NKY LAB");
    lab.glow = false;
    switch (m) {
    case M_OSC: return donor(oscSrc((int)proc.value(OSC_SRC)));
    case M_FLT: return donor(fltSrc((int)proc.value(FLT_SRC)));
    case M_PM: return donor(S_P6);
    case M_MOD: return donor(S_F5);
    case M_LF: {
        auto s = donor(S_F5);
        s.accent = Colour(0xff4fc3ff);
        return s;
    }
    case M_CH: { const int c = (int)proc.value(CH_SRC); return donor(c == 2 ? S_P6 : c == 3 ? S_F5 : S_PP); }
    case M_DL: return donor(S_AR);
    case M_SX: {
        auto s = donor(S_SOL);
        s.art = dart::SOX;
        return s;
    }
    case M_DS: return mk(0xff4a4c50, 0xff393b3f, legend, 0xffff8a1f, glass, rvart::BLACK, 1, "DRUMFRUIT", dart::DF);
    case M_MS: return mk(steelT, steelB, legend, 0xff4fb0ff, glass, rvart::BLACK, 1, "HEXENKESSEL", dart::HK);
    case M_DR: {
        const int d = (int)proc.value(DR_SRC);
        if (d == DR_SOLARIUM)
            return donor(S_SOL);
        if (d == DR_FIKH)
            return mk(steelT, steelB, legend, 0xffff2a2a, glass, rvart::BLACK, 1, "FIKH-ST", dart::FK);
        if (d == DR_BRIDE)   /* (bone white on black) */
            return mk(0xff1d1c20, 0xff121114, legend, 0xffe8e2d0, glass, rvart::BLACK, 1, "THE BRIDE", dart::DRO);
        if (d == DR_COLLAPSE)   /* (its acid green on old metal) */
            return mk(0xff2a3330, 0xff1a201e, legend, 0xff7dff3a, glass, rvart::BLACK, 1, "COLLAPSE", dart::FK);
        return mk(steelT, steelB, legend, 0xff35e0ff, glass, rvart::BLACK, 1, "DROHNE", dart::DRO);
    }
    case M_PL: return donor(S_SOL);
    case M_RV: {
        int rv = (int)proc.value(RV_SRC);
        if (rv == 1)
            return donor(S_PP);
        if (rv == 2)
            return donor(S_F5);
        if (rv == 4)
            return mk(steelT, steelB, legend, 0xffd9a441, glass, rvart::BLACK, 1, "SCHALL&RAUM", dart::TZ);
        auto t = mk(steelT, steelB, legend, 0xff6fa8ff, glass, rvart::BLACK, 1, "TIMEZONE", dart::TZ);
        t.glow = false;
        return t;
    }
    default: return lab;
    }
}


/* ============================================================== the broken corners, the sparks === */
std::vector<Fr4nkyPanel::Broken> Fr4nkyPanel::brokenCorners() const
{
    auto r1 = moduleRect(M_ENV), r2 = moduleRect(M_FLT), r3 = moduleRect(M_MS);
    return {{{r1.getRight(), r1.getY()}, 52.0f, -1.0f, 1.0f},
            {{r2.getRight(), r2.getBottom()}, 56.0f, -1.0f, -1.0f},
            {{r3.getX(), r3.getBottom()}, 46.0f, 1.0f, -1.0f}};
}

/* a rubber cable, round: its shadow, its colour, the light along it; cloth-braided ones show their weave */
static void cable(Graphics &g, const Path &p, Colour c, float w, bool braid, Random &rnd)
{
    g.setColour(Colours::black.withAlpha(0.6f));
    g.strokePath(p, PathStrokeType(w + 1.4f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(0.9f, 1.6f));
    g.setColour(c.withMultipliedBrightness(0.55f));
    g.strokePath(p, PathStrokeType(w + 0.6f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(c);
    g.strokePath(p, PathStrokeType(w * 0.8f, PathStrokeType::curved, PathStrokeType::rounded));
    if (braid) {
        Path dashed;
        const float dl[] = {1.2f, 1.6f};
        PathStrokeType(w * 0.75f).createDashedStroke(dashed, p, dl, 2);
        g.setColour(c.darker(0.6f).withAlpha(0.55f));
        g.fillPath(dashed);
    }
    g.setColour(Colours::white.withAlpha(0.28f + 0.15f * rnd.nextFloat()));
    g.strokePath(p, PathStrokeType(jmax(0.6f, w * 0.22f), PathStrokeType::curved, PathStrokeType::rounded),
                 AffineTransform::translation(-w * 0.18f, -w * 0.22f));
}

/* its torn end: the insulation cut off, the copper strands splayed */
static void frayed(Graphics &g, Point<float> e, Point<float> dir, float w, Random &rnd)
{
    const int n = 3 + rnd.nextInt(4);
    for (int i = 0; i < n; i++) {
        const float an = std::atan2(dir.y, dir.x) + (rnd.nextFloat() - 0.5f) * 1.4f, l = 2.0f + rnd.nextFloat() * 4.5f;
        g.setColour(Colour(0xffd08a4a).withMultipliedBrightness(0.8f + 0.4f * rnd.nextFloat()));
        g.drawLine(e.x, e.y, e.x + std::cos(an) * l, e.y + std::sin(an) * l, 0.6f);
    }
    g.setColour(Colour(0xffc8874a));
    g.fillEllipse(Rectangle<float>(w * 0.55f, w * 0.55f).withCentre(e));
}

void Fr4nkyPanel::brokenCorner(Graphics &g, const Broken &b)
{
    /* every break its own: how many teeth, how jagged, a crack running on, what hangs out of it, the colour of the
     * light under it */
    Random rnd((int)(b.corner.x * 7.0f + b.corner.y * 13.0f) + 1);
    const auto c = b.corner;
    const int n = 5 + rnd.nextInt(8);
    const float jag = 0.1f + 0.25f * rnd.nextFloat();
    const float bite = rnd.nextFloat() < 0.5f ? 0.25f + 0.2f * rnd.nextFloat() : 0.0f;   /* a bite out of it, or a clean cut */
    Path hole;
    hole.startNewSubPath(c.translated(b.dx * -3.0f, b.dy * -3.0f));
    hole.lineTo(c.x + b.dx * b.size * (0.85f + 0.3f * rnd.nextFloat()), c.y - b.dy * 3.0f);
    std::vector<Point<float>> edge;
    for (int i = 1; i < n; i++) {
        const float t = (float)i / (float)n;
        float along = b.size * (1.0f - t), across = b.size * t;
        const float bulge = bite * b.size * std::sin(t * 3.1416f);
        along += bulge, across += bulge;
        const float j = (rnd.nextFloat() - 0.5f) * b.size * jag;
        edge.push_back({c.x + b.dx * (along + j), c.y + b.dy * (across - j * 0.6f)});
    }
    for (auto &q : edge)
        hole.lineTo(q);
    hole.lineTo(c.x - b.dx * 3.0f, c.y + b.dy * b.size * (0.85f + 0.3f * rnd.nextFloat()));
    hole.closeSubPath();
    static const uint32_t GLOW[] = {0xff58c8ff, 0xff6aff9a, 0xffb27aff, 0xffff9a3a};
    const Colour glow(GLOW[rnd.nextInt(4)]);
    g.setColour(Colour(0xff050506));
    g.fillPath(hole);
    {                                               /* the board under it, in the dark */
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(hole);
        g.setOpacity(1.0f);
        g.drawImage(materialOf(-2, dart::PCB, bgScale, 1.2f), Rectangle<float>(0, 0, (float)W, (float)H), RectanglePlacement::stretchToFit);
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillPath(hole);
    }
    static const uint32_t WIRE[] = {0xffd8641e, 0xffd2498a, 0xff2fa7c9, 0xffd9b22a, 0xffa82a20, 0xff3f8f3a, 0xff262626, 0xff7a3fb0};
    const int wires = 2 + rnd.nextInt(4);
    std::vector<std::pair<Path, int>> out;      /* the cables that come out over the chassis */
    {
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(hole);
        g.setGradientFill(ColourGradient(glow.withAlpha(0.3f + 0.15f * rnd.nextFloat()), c.x + b.dx * b.size * 0.3f, c.y + b.dy * b.size * 0.3f,
                                         Colours::transparentBlack, c.x + b.dx * b.size * 0.95f, c.y + b.dy * b.size * 0.95f, true));
        g.fillPath(hole);
        for (int w = 0; w < wires; w++) {
            const float wd = 2.0f + rnd.nextFloat() * 2.6f;
            const Point<float> s0(c.x + b.dx * b.size * (0.08f + 0.5f * rnd.nextFloat()), c.y + b.dy * b.size * (0.08f + 0.5f * rnd.nextFloat()));
            const bool leaves = rnd.nextFloat() < 0.45f;
            Point<float> e = leaves ? Point<float>(c.x + b.dx * b.size * (0.9f + 0.6f * rnd.nextFloat()), c.y + b.dy * b.size * (0.9f + 0.6f * rnd.nextFloat()))
                                    : Point<float>(c.x + b.dx * b.size * (0.2f + 0.45f * rnd.nextFloat()), c.y + b.dy * b.size * (0.2f + 0.45f * rnd.nextFloat()));
            Path p;
            p.startNewSubPath(s0);
            const float loop = (rnd.nextFloat() - 0.3f) * b.size * 0.6f;
            p.cubicTo(s0.x + b.dx * loop, s0.y - b.dy * loop * 0.4f, e.x - b.dx * loop * 0.5f, e.y + b.dy * loop, e.x, e.y);
            const int col = rnd.nextInt(8);
            Random r2(w * 31 + (int)c.x);
            if (leaves)
                out.push_back({p, col * 16 + (int)wd});
            else {
                cable(g, p, Colour(WIRE[col]), wd, col % 3 == 0, r2);
                frayed(g, e, e - p.getPointAlongPath(jmax(0.0f, p.getLength() - 4.0f)), wd, r2);
            }
        }
    }
    /* the broken edge: bright where the paint chipped off the steel, dark below */
    Path brk;
    brk.startNewSubPath(edge.front());
    for (auto &q : edge)
        brk.lineTo(q);
    g.setColour(Colours::black.withAlpha(0.7f));
    g.strokePath(brk, PathStrokeType(2.0f + rnd.nextFloat()), AffineTransform::translation(b.dx * 1.2f, b.dy * 1.2f));
    g.setColour(Colour(0xffb8bcbf).withAlpha(0.6f + 0.3f * rnd.nextFloat()));
    g.strokePath(brk, PathStrokeType(0.8f + 0.6f * rnd.nextFloat()));
    for (auto &q : edge) {                          /* paint flaked off along the break */
        if (rnd.nextFloat() < 0.35f)
            continue;
        g.setColour(Colour(0xff8d9196).withAlpha(0.3f + 0.3f * rnd.nextFloat()));
        g.fillEllipse(Rectangle<float>(2.0f + rnd.nextFloat() * 4.0f, 1.5f + rnd.nextFloat() * 2.5f)
                          .withCentre(q.translated(-b.dx * (2.0f + rnd.nextFloat() * 4.0f), -b.dy * (2.0f + rnd.nextFloat() * 4.0f))));
    }
    if (rnd.nextFloat() < 0.6f) {                   /* a crack running on into the plate, forking */
        auto q = edge[(size_t)rnd.nextInt((int)edge.size())];
        float an = std::atan2(-b.dy, -b.dx) + (rnd.nextFloat() - 0.5f) * 1.2f;
        Path crack;
        crack.startNewSubPath(q);
        const int segs = 4 + rnd.nextInt(4);
        for (int k = 0; k < segs; k++) {
            an += (rnd.nextFloat() - 0.5f) * 0.9f;
            q += Point<float>(std::cos(an), std::sin(an)) * (4.0f + rnd.nextFloat() * 7.0f);
            crack.lineTo(q);
            if (rnd.nextFloat() < 0.25f) {
                Path f;
                f.startNewSubPath(q);
                f.lineTo(q + Point<float>(std::cos(an + 0.8f), std::sin(an + 0.8f)) * (3.0f + rnd.nextFloat() * 5.0f));
                g.setColour(Colours::black.withAlpha(0.6f));
                g.strokePath(f, PathStrokeType(0.7f));
            }
        }
        g.setColour(Colours::black.withAlpha(0.75f));
        g.strokePath(crack, PathStrokeType(1.0f));
        g.setColour(Colours::white.withAlpha(0.12f));
        g.strokePath(crack, PathStrokeType(0.5f), AffineTransform::translation(-0.6f, -0.6f));
    }
    for (auto &o : out) {                          /* the ones that hang out, over the edge */
        Random r2(o.second * 7 + 3);
        const float wd = (float)(o.second % 16);
        cable(g, o.first, Colour(WIRE[o.second / 16]), wd, (o.second / 16) % 3 == 0, r2);
        const float L = o.first.getLength();
        frayed(g, o.first.getPointAlongPath(L), o.first.getPointAlongPath(L) - o.first.getPointAlongPath(jmax(0.0f, L - 4.0f)), wd, r2);
    }
}

std::vector<juce::Point<float>> Fr4nkyPanel::sparkPoints() const
{
    std::vector<Point<float>> pts;
    for (const auto &b : brokenCorners())
        pts.push_back({b.corner.x + b.dx * b.size * 0.35f, b.corner.y + b.dy * b.size * 0.35f});
    auto mid = [&](int a, int b2, float f) {
        auto ra = moduleRect(a), rb = moduleRect(b2);
        return Point<float>((ra.getRight() + rb.getX()) * 0.5f, jmax(ra.getY(), rb.getY()) + (jmin(ra.getBottom(), rb.getBottom()) - jmax(ra.getY(), rb.getY())) * f);
    };
    pts.push_back(mid(M_OSC, M_PM, 0.82f));
    pts.push_back(mid(M_MOD, M_GLB, 0.3f));
    pts.push_back(mid(M_DL, M_RV, 0.7f));
    pts.push_back({moduleRect(M_SX).getCentreX(), moduleRect(M_SX).getY() - 5.0f});
    return pts;
}

namespace
{
/* the sparks: now and then a short arc flickers out from under a part (only where nothing is to be touched) */
class SparkLayer : public Component, private Timer
{
public:
    explicit SparkLayer(std::vector<Point<float>> p) : pts(std::move(p))
    {
        setInterceptsMouseClicks(false, false);
        startTimerHz(30);
    }
    void paint(Graphics &g) override
    {
        if (active < 0)
            return;
        auto c = pts[(size_t)active];
        Random r(seed);
        const int arcs = 1 + r.nextInt(2);
        g.setGradientFill(ColourGradient(Colour(0xff7fd8ff).withAlpha(0.28f * level), c.x, c.y, Colours::transparentBlack, c.x + 26.0f, c.y, true));
        g.fillEllipse(Rectangle<float>(52.0f, 52.0f).withCentre(c));
        for (int k = 0; k < arcs; k++) {
            Path p;
            p.startNewSubPath(c);
            float a = r.nextFloat() * 6.283f, len = 10.0f + r.nextFloat() * 14.0f;
            Point<float> q = c;
            for (int i = 1; i <= 5; i++) {
                float t = (float)i / 5.0f;
                q = c + Point<float>(std::cos(a), std::sin(a)) * len * t + Point<float>((r.nextFloat() - 0.5f) * 6.0f, (r.nextFloat() - 0.5f) * 6.0f);
                p.lineTo(q);
            }
            g.setColour(Colour(0xff9fe8ff).withAlpha(0.35f * level));
            g.strokePath(p, PathStrokeType(3.5f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour(Colours::white.withAlpha(0.9f * level));
            g.strokePath(p, PathStrokeType(1.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }

private:
    void timerCallback() override
    {
        Random &r = Random::getSystemRandom();
        if (active < 0) {
            if (r.nextFloat() < 0.04f) {                  /* (about every second, somewhere) */
                active = r.nextInt((int)pts.size());
                frames = 2 + r.nextInt(4);
                seed = r.nextInt();
                level = 0.6f + 0.4f * r.nextFloat();
                area();
            }
            return;
        }
        if (--frames <= 0) {
            area();
            active = -1;
            return;
        }
        seed = r.nextInt();                              /* (a flicker: a new arc each frame) */
        level = 0.5f + 0.5f * r.nextFloat();
        area();
    }
    void area()
    {
        auto c = pts[(size_t)jmax(0, active)];
        repaint(Rectangle<float>(64.0f, 64.0f).withCentre(c).getSmallestIntegerContainer());
    }
    std::vector<Point<float>> pts;
    int active = -1, frames = 0, seed = 1;
    float level = 1.0f;
};

/* the lab's meter: a moving-coil dial, its needle on the output */
/* the grille in the header: the light behind its ribs glows with what is played (embers that fade slowly), and
 * breathes faintly when nothing is */
class Grille : public Component, public Panel::Live
{
public:
    explicit Grille(Panel &p) : pn(p) { setInterceptsMouseClicks(false, false); }
    void paint(Graphics &g) override
    {
        build();
        const float heat = jlimit(0.0f, 1.0f, glow);
        const auto r = getLocalBounds().toFloat();
        /* the bloom over the grille, then the light through the slots: deep red, white-hot orange when loud */
        g.setGradientFill(ColourGradient(Colour(0xffff3a10).withAlpha(0.16f * heat), r.getCentreX(), r.getCentreY(),
                                         Colours::transparentBlack, r.getX(), r.getCentreY(), true));
        g.fillRect(r);
        g.setColour(Colours::black.withAlpha(jlimit(0.0f, 1.0f, heat)));    /* (an image takes the colour's alpha) */
        g.drawImage(red, r, RectanglePlacement::stretchToFit);
        g.setColour(Colours::black.withAlpha(jlimit(0.0f, 1.0f, heat * heat)));
        g.drawImage(hot, r, RectanglePlacement::stretchToFit);
    }
    void poll() override
    {
        const float lv = jlimit(0.0f, 1.0f, std::sqrt(pn.proc.outLevel.load()) * 1.3f);
        phase += 0.035f;                                 /* (about 6 s a breath at 30 frames a second) */
        const float idle = 0.05f + 0.12f * (0.5f + 0.5f * std::sin(phase));
        const float want = jmax(idle, lv);
        glow += (want - glow) * (want > glow ? 0.45f : 0.06f);   /* fires up at once, cools slowly */
        if (std::abs(glow - painted) > 0.004f) {
            painted = glow;
            repaint();
        }
    }

private:
    void build()
    {
        const int s = 2, w = getWidth() * s, h = getHeight() * s;
        if (red.isValid() && red.getWidth() == w)
            return;
        /* where the light comes through: the picture's slots (dark between the ribs, or red already) */
        auto src = dart::skin(-1, getBounds().toFloat().translated(-12.0f, -8.0f), w, h);   /* (the header's picture starts at 12, 8) */
        std::vector<float> m((size_t)(w * h)), t((size_t)(w * h));
        {
            Image::BitmapData sb(src, Image::BitmapData::readOnly);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    auto c = sb.getPixelColour(x, y);
                    const float R = c.getFloatRed(), G = c.getFloatGreen(), B = c.getFloatBlue();
                    /* lit already: strongly red and bright (rust on the ribs is darker and browner); or the dark inside */
                    const float redness = R > 0.42f ? jlimit(0.0f, 1.0f, ((R - jmax(G, B)) / R - 0.55f) * 4.0f) : 0.0f;
                    const float dark = jlimit(0.0f, 1.0f, (0.13f - (R + G + B) / 3.0f) * 10.0f);
                    m[(size_t)(y * w + x)] = jmax(redness, dark);
                }
        }
        /* softened (light spills a little over the ribs' edges): two box passes each way */
        for (int pass = 0; pass < 2; pass++) {
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    float a = 0;
                    for (int k = -2; k <= 2; k++)
                        a += m[(size_t)(y * w + jlimit(0, w - 1, x + k))];
                    t[(size_t)(y * w + x)] = a / 5.0f;
                }
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    float a = 0;
                    for (int k = -2; k <= 2; k++)
                        a += t[(size_t)(jlimit(0, h - 1, y + k) * w + x)];
                    m[(size_t)(y * w + x)] = a / 5.0f;
                }
        }
        red = Image(Image::ARGB, w, h, true);
        hot = Image(Image::ARGB, w, h, true);
        Image::BitmapData rb(red, Image::BitmapData::writeOnly), hb(hot, Image::BitmapData::writeOnly);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                const float v = m[(size_t)(y * w + x)], core = v * v * v;   /* the middle of a slot hottest */
                rb.setPixelColour(x, y, Colour::fromFloatRGBA(0.9f, 0.12f + 0.2f * core, 0.03f, v * 0.85f));
                hb.setPixelColour(x, y, Colour::fromFloatRGBA(1.0f, 0.62f + 0.3f * core, 0.25f + 0.4f * core, core * 0.9f));
            }
    }
    Panel &pn;
    Image red, hot;
    float glow = 0.1f, painted = -1.0f, phase = 0.0f;
};

/* --------------------------------- a part won: a small notice slides down at the top right, like a phone's, then
 * goes back up; several in a row wait their turn. It never takes a click (the panel stays playable under it). */
class UnlockBanner : public Component, private Timer
{
public:
    static constexpr int TW = 380, TH = 74;   /* (the notice; the component: its slide room) */
    UnlockBanner() { setInterceptsMouseClicks(false, false); setVisible(false); }
    void show(const String &part, const String &how, const String &head = "FR4NKY  -  PART UNLOCKED", const String &line = {})
    {
        queue.add({part, how, head, line});
        if (!isTimerRunning())
            next();
    }
    void paint(Graphics &g) override
    {
        const float t = (float)((Time::getMillisecondCounterHiRes() - born) / 1000.0);
        const float in = jlimit(0.0f, 1.0f, t / 0.28f), out = jlimit(0.0f, 1.0f, (t - (HOLD - 0.28f)) / 0.28f);
        auto ease = [](float x) { return 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - x); };
        const float y = -(float)TH - 4.0f + ((float)TH + 14.0f) * (ease(in) - ease(out));
        auto card = Rectangle<float>(4.0f, y, (float)TW - 8.0f, (float)TH);
        /* its shadow, the glass, a red edge */
        g.setColour(Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(card.translated(0.0f, 3.0f).expanded(2.0f), 12.0f);
        g.setColour(Colour(0xf0141416));
        g.fillRoundedRectangle(card, 11.0f);
        g.setColour(Colour(0xffff3b30).withAlpha(0.85f));
        g.drawRoundedRectangle(card.reduced(0.5f), 11.0f, 1.4f);
        /* the lightning mark, left */
        auto icon = card.removeFromLeft(54.0f).reduced(12.0f, 16.0f);
        Path bolt;
        bolt.startNewSubPath(icon.getX() + icon.getWidth() * 0.62f, icon.getY());
        bolt.lineTo(icon.getX() + icon.getWidth() * 0.12f, icon.getCentreY() + 2.0f);
        bolt.lineTo(icon.getCentreX(), icon.getCentreY() + 2.0f);
        bolt.lineTo(icon.getX() + icon.getWidth() * 0.38f, icon.getBottom());
        bolt.lineTo(icon.getRight() - icon.getWidth() * 0.1f, icon.getCentreY() - 3.0f);
        bolt.lineTo(icon.getCentreX(), icon.getCentreY() - 3.0f);
        bolt.closeSubPath();
        g.setColour(Colour(0xffff3b30));
        g.fillPath(bolt);
        /* the words: who it is, what was won (red), what for */
        card = card.reduced(4.0f, 9.0f);
        g.setColour(Colour(0xffa9b0b4));
        g.setFont(rvui::font(Face::label, 12.0f));
        g.drawText(cur.head, card.removeFromTop(15.0f), Justification::centredLeft);
        g.setColour(Colour(0xffff4b3e));
        g.setFont(rvui::font(Face::title, 21.0f));
        g.drawFittedText(cur.part, card.removeFromTop(26.0f).toNearestInt(), Justification::centredLeft, 1, 0.6f);
        g.setColour(Colour(0xffd9dccb).withAlpha(0.85f));
        g.setFont(rvui::font(Face::label, 12.0f));
        g.drawFittedText(cur.line.isNotEmpty() ? cur.line : "for: " + cur.how + "  -  in its slot's menu now", card.toNearestInt(), Justification::centredLeft, 1, 0.7f);
    }

    void settleForShot() { born -= 1000.0; }

private:
    static constexpr float HOLD = 4.2f;   /* (seconds on screen, the slides included) */
    struct Item {
        String part, how, head, line;
    };
    void next()
    {
        if (queue.isEmpty()) {
            stopTimer();
            setVisible(false);
            return;
        }
        cur = queue.removeAndReturn(0);
        born = Time::getMillisecondCounterHiRes();
        setVisible(true);
        toFront(false);
        startTimerHz(60);
    }
    void timerCallback() override
    {
        if (Time::getMillisecondCounterHiRes() - born > HOLD * 1000.0)
            next();
        repaint();
    }
    Array<Item> queue;
    Item cur;
    double born = 0.0;
};

class Gauge : public Component, public Panel::Live
{
public:
    explicit Gauge(Panel &p) : pn(p) { setInterceptsMouseClicks(false, false); }
    /* the lab's old meter: a rusty bezel with its screws, a yellowed face with stains and a printed scale, the needle,
     * scratched glass. The face is drawn once (per size), only the needle moves. */
    void paint(Graphics &g) override
    {
        const float sc = (float)g.getInternalContext().getPhysicalPixelScaleFactor();
        const int w = roundToInt((float)getWidth() * sc), h = roundToInt((float)getHeight() * sc);
        if (!face.isValid() || face.getWidth() != w) {
            face = Image(Image::ARGB, jmax(1, w), jmax(1, h), true);
            Graphics fg(face);
            fg.addTransform(AffineTransform::scale(sc));
            drawFace(fg);
        }
        g.drawImage(face, getLocalBounds().toFloat());
        const auto f = faceRect();
        const Point<float> piv(f.getCentreX(), f.getBottom() + f.getHeight() * 0.55f);
        const float rad = f.getHeight() * 1.42f;
        const float a = -0.74f + 1.48f * shown;
        const Point<float> d(std::sin(a), -std::cos(a));
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(f.toNearestInt());
        /* the needle: broken off, a stub left on its pivot (it still twitches with the sound) */
        const float stub = rad * 0.62f;
        g.setColour(Colours::black.withAlpha(0.28f));
        g.drawLine({piv.translated(1.6f, 1.2f), piv.translated(1.6f, 1.2f) + d * stub}, 1.6f);
        g.setColour(Colour(0xff151210));
        g.drawLine({piv, piv + d * stub}, 1.4f);
        /* the lamp behind the face: dead most of the time, flickering now and then */
        const float lit = jlimit(0.0f, 1.0f, light);
        g.setColour(Colour(0xff050403).withAlpha(0.88f * (1.0f - lit)));
        g.fillRect(f);
        if (lit > 0.05f) {
            g.setGradientFill(ColourGradient(Colour(0xffffb050).withAlpha(0.20f * lit), f.getCentreX(), f.getBottom(), Colours::transparentBlack, f.getCentreX(), f.getY() - 4.0f, true));
            g.fillRect(f);
        }
        /* the glass over it all: shattered */
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), f.getX(), f.getY(), Colours::transparentWhite, f.getX() + f.getWidth() * 0.45f, f.getY() + f.getHeight() * 0.7f, false));
        g.fillRect(f);
        g.drawImage(glass, f);
    }
    void resized() override { face = {}; makeGlass(); }
    void poll() override
    {
        float lv = juce::jlimit(0.0f, 1.0f, std::sqrt(pn.proc.outLevel.load()) * 1.1f);
        target += (lv - target) * 0.35f;
        float v = shown + (target - shown) * 0.25f;            /* (the stub's own inertia) */
        bool again = false;
        if (std::abs(v - shown) > 0.002f) {
            shown = v;
            again = true;
        }
        /* the lamp: off, then a burst of flicker (a few frames on, off, on), now and then a moment of steady light */
        float want = 0.0f;
        if (--wait <= 0) {
            if (burst <= 0) {
                burst = 6 + rnd.nextInt(26);
                steady = rnd.nextFloat() < 0.25f;
            }
            want = steady ? 0.75f + 0.1f * rnd.nextFloat() : (rnd.nextFloat() < 0.55f ? 0.5f + 0.5f * rnd.nextFloat() : 0.0f);
            if (--burst <= 0)
                wait = 60 + rnd.nextInt(200);        /* (2 .. 8 s dark) */
        }
        if (std::abs(want - light) > 0.01f) {
            light = want;
            again = true;
        }
        if (again)
            repaint();
    }

private:
    Rectangle<float> faceRect() const { return getLocalBounds().toFloat().reduced(9.0f, 7.0f); }
    void drawFace(Graphics &g)
    {
        auto b = getLocalBounds().toFloat();
        Random r(1998);
        /* the bezel: dark rusty steel, its edge caught by the lamp, four screws */
        g.setGradientFill(ColourGradient(Colour(0xff4a4136), b.getX(), b.getY(), Colour(0xff1c1915), b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle(b, 4.0f);
        for (int k = 0; k < 40; k++) {
            g.setColour((r.nextBool() ? Colour(0xff7a4a22) : Colour(0xff2e2016)).withAlpha(0.25f + 0.35f * r.nextFloat()));
            const float d = 1.0f + r.nextFloat() * 3.5f;
            g.fillEllipse(b.getX() + r.nextFloat() * b.getWidth(), b.getY() + r.nextFloat() * b.getHeight(), d, d * 0.7f);
        }
        g.setColour(Colours::white.withAlpha(0.18f));
        g.drawRoundedRectangle(b.reduced(0.6f), 4.0f, 0.8f);
        for (auto c : {Point<float>(b.getX() + 4.5f, b.getY() + 4.5f), Point<float>(b.getRight() - 4.5f, b.getY() + 4.5f),
                       Point<float>(b.getX() + 4.5f, b.getBottom() - 4.5f), Point<float>(b.getRight() - 4.5f, b.getBottom() - 4.5f)})
            rvui::drawScrew(g, c, 2.4f);
        /* the face: yellowed paper, darker to its edges, stains */
        const auto f = faceRect();
        g.setColour(Colours::black);
        g.fillRect(f.expanded(1.2f));
        g.setGradientFill(ColourGradient(Colour(0xffe8dcbc), f.getCentreX(), f.getY() + f.getHeight() * 0.35f, Colour(0xffa89670), f.getX(), f.getBottom(), true));
        g.fillRect(f);
        for (int k = 0; k < 9; k++) {
            const float d = 4.0f + r.nextFloat() * 14.0f;
            g.setColour(Colour(0xff7a5a2a).withAlpha(0.06f + 0.10f * r.nextFloat()));
            g.fillEllipse(f.getX() + r.nextFloat() * f.getWidth() - d * 0.5f, f.getY() + r.nextFloat() * f.getHeight() - d * 0.5f, d, d * 0.8f);
        }
        /* the scale: minor and major ticks, the red zone, its numbers, the name */
        const Point<float> piv(f.getCentreX(), f.getBottom() + f.getHeight() * 0.55f);
        const float rad = f.getHeight() * 1.42f;
        const Colour ink(0xff221c14), red(0xffa8261c);
        {
            Path arc;
            arc.addCentredArc(piv.x, piv.y, rad * 0.80f, rad * 0.80f, 0.0f, -0.74f, 0.38f, true);
            g.setColour(ink);
            g.strokePath(arc, PathStrokeType(0.8f));
            Path ra;
            ra.addCentredArc(piv.x, piv.y, rad * 0.815f, rad * 0.815f, 0.0f, 0.38f, 0.74f, true);
            g.setColour(red);
            g.strokePath(ra, PathStrokeType(2.6f));
        }
        for (int i = 0; i <= 20; i++) {
            const float a = -0.74f + 1.48f * (float)i / 20.0f;
            const Point<float> d(std::sin(a), -std::cos(a));
            const bool major = i % 4 == 0;
            g.setColour(a > 0.38f ? red : ink);
            g.drawLine({piv + d * (rad * 0.80f), piv + d * (rad * (major ? 0.88f : 0.85f))}, major ? 1.1f : 0.6f);
        }
        g.setFont(rvui::font(Face::label, 7.5f));
        static const char *const N[] = {"-20", "-10", "-5", "0", "+3"};
        for (int i = 0; i < 5; i++) {
            const float a = -0.74f + 1.48f * (float)(i == 4 ? 18 : i * 4) / 20.0f;
            const Point<float> d(std::sin(a), -std::cos(a));
            g.setColour(i == 4 ? red : ink);
            g.drawText(N[i], Rectangle<float>(18.0f, 9.0f).withCentre(piv + d * rad * 0.935f), Justification::centred);
        }
        g.setColour(ink);
        g.setFont(rvui::font(Face::title, 11.0f));
        g.drawText("kV", Rectangle<float>(30.0f, 12.0f).withCentre({f.getCentreX(), f.getBottom() - 9.0f}), Justification::centred);
        /* the needle comes up from under the face's lower edge: a dark slot there */
        g.setGradientFill(ColourGradient(Colour(0xff2a221a), piv.x, f.getBottom() - 4.0f, Colour(0xff0e0c0a), piv.x, f.getBottom(), false));
        g.fillRect(Rectangle<float>(f.getWidth() * 0.5f, 3.0f).withCentre({piv.x, f.getBottom() - 1.5f}));
        /* the needle's broken-off end, lying at the bottom of the case */
        {
            const Point<float> p0(f.getX() + f.getWidth() * 0.18f, f.getBottom() - 3.5f), p1(f.getX() + f.getWidth() * 0.47f, f.getBottom() - 6.5f);
            g.setColour(Colours::black.withAlpha(0.3f));
            g.drawLine({p0.translated(0.8f, 1.0f), p1.translated(0.8f, 1.0f)}, 1.5f);
            g.setColour(Colour(0xff151210));
            g.drawLine({p0, p1}, 1.2f);
            g.setColour(Colour(0xffb0221a));
            g.drawLine({p1 + (p0 - p1) * 0.2f, p1}, 1.3f);
        }
        /* inner shadow of the bezel on the face */
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.45f), f.getX(), f.getY(), Colours::transparentBlack, f.getX(), f.getY() + 6.0f, false));
        g.fillRect(f.withHeight(6.0f));
    }
    void makeGlass()
    {
        const auto f = faceRect();
        glass = Image(Image::ARGB, jmax(1, (int)f.getWidth() * 2), jmax(1, (int)f.getHeight() * 2), true);
        Graphics g(glass);
        g.addTransform(AffineTransform::scale(2.0f));
        Random r(66);
        for (int k = 0; k < 7; k++) {                                   /* scratches */
            const float x0 = r.nextFloat() * f.getWidth(), y0 = r.nextFloat() * f.getHeight(), l = 6.0f + r.nextFloat() * 30.0f, an = -0.6f + 1.2f * r.nextFloat();
            g.setColour(Colours::white.withAlpha(0.10f + 0.12f * r.nextFloat()));
            g.drawLine(x0, y0, x0 + std::cos(an) * l, y0 + std::sin(an) * l, 0.35f);
        }
        for (int k = 0; k < 22; k++) {                                  /* dust, more at the rim */
            const bool rim = r.nextFloat() < 0.6f;
            const float x = rim ? (r.nextBool() ? r.nextFloat() * 6.0f : f.getWidth() - r.nextFloat() * 6.0f) : r.nextFloat() * f.getWidth();
            g.setColour(Colour(0xffd8d0bc).withAlpha(0.25f + 0.3f * r.nextFloat()));
            g.fillEllipse(x, r.nextFloat() * f.getHeight(), 0.6f + r.nextFloat(), 0.6f + r.nextFloat());
        }
        {                                                               /* shattered: cracks running out from a blow */
            const Point<float> hit(f.getWidth() * 0.66f, f.getHeight() * 0.38f);
            Path c, ring;
            for (int k = 0; k < 11; k++) {
                const float an = (float)k / 11.0f * 6.2832f + r.nextFloat() * 0.4f;
                Point<float> p = hit;
                c.startNewSubPath(p);
                for (int st = 0; st < 9; st++) {
                    const float a2 = an + (r.nextFloat() - 0.5f) * 0.5f;
                    p += Point<float>(std::cos(a2), std::sin(a2)) * (4.0f + r.nextFloat() * 7.0f);
                    c.lineTo(p);
                }
            }
            for (float rr : {5.0f, 11.0f, 19.0f}) {                     /* the rings between the spokes, broken */
                for (int k = 0; k < 11; k++) {
                    if (r.nextFloat() < 0.4f)
                        continue;
                    const float a0 = (float)k / 11.0f * 6.2832f, a1 = a0 + 0.57f;
                    const float q = rr * (0.85f + 0.3f * r.nextFloat());
                    ring.startNewSubPath(hit + Point<float>(std::cos(a0), std::sin(a0)) * q);
                    ring.lineTo(hit + Point<float>(std::cos(a1), std::sin(a1)) * q * (0.9f + 0.2f * r.nextFloat()));
                }
            }
            /* a shard gone: the hole darker, its edges bright */
            Path hole;
            hole.startNewSubPath(hit);
            hole.lineTo(hit + Point<float>(4.0f, -5.0f));
            hole.lineTo(hit + Point<float>(11.0f, -3.5f));
            hole.lineTo(hit + Point<float>(13.0f, 2.0f));
            hole.lineTo(hit + Point<float>(8.5f, 4.0f));
            hole.lineTo(hit + Point<float>(5.0f, 9.0f));
            hole.lineTo(hit + Point<float>(2.0f, 3.0f));
            hole.closeSubPath();
            g.setColour(Colours::black.withAlpha(0.35f));
            g.fillPath(hole);
            g.setColour(Colours::black.withAlpha(0.5f));
            g.strokePath(c, PathStrokeType(0.9f));
            g.strokePath(ring, PathStrokeType(0.8f));
            g.setColour(Colours::white.withAlpha(0.32f));
            g.strokePath(c, PathStrokeType(0.4f), AffineTransform::translation(0.3f, -0.3f));
            g.setColour(Colours::white.withAlpha(0.24f));
            g.strokePath(ring, PathStrokeType(0.35f), AffineTransform::translation(0.3f, -0.3f));
            g.setColour(Colours::white.withAlpha(0.45f));
            g.strokePath(hole, PathStrokeType(0.5f));
            g.setColour(Colours::white.withAlpha(0.25f));
            g.fillEllipse(Rectangle<float>(3.0f, 3.0f).withCentre(hit));
        }
    }
    Panel &pn;
    Image face, glass;
    float shown = 0.0f, target = 0.0f, light = 0.0f;
    int wait = 40, burst = 0;
    bool steady = false;
    Random rnd {1313};
};
} // namespace

/* ======================================================================================= the panel === */
Fr4nkyPanel::Fr4nkyPanel(Fr4nkyProcessor &p) : proc(p)
{
    spreadLayout();
    setLookAndFeel(&look);
    setOpaque(true);
    layoutControls();
    for (int i = 0; i < NP; i++)
        slotWas[i] = -999.0f;
    startTimerHz(30);
}

Fr4nkyPanel::~Fr4nkyPanel()
{
    stopTimer();
    for (auto &c : owned)
        c->setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

/* a control's place on its part where the donor changes the layout: FILTER's DRIVE in the middle when it is alone;
 * the CHORUS laid out for what its donor has (PROBLEM 6 and F1VE: three knobs, PIPAPO: two choices and four knobs) */
struct Geo {
    float x, y, size;
};
static Geo geoOf(const Panel &pn, const CDef &d)
{
    if (d.param == F_DRIVE) {
        const int f = fltSrc((int)pn.proc.value(FLT_SRC));
        if (f != S_PP && f != S_AR)
            return {450.0f, d.y, d.size};
    }
    if (d.mod == Panel::M_CH) {
        const int c = (int)pn.proc.value(CH_SRC);
        if (c == 2 || c == 3)
            switch (d.param) {
            case CH_RATE: return {72.0f, 104.0f, 64.0f};
            case CH_DEPTH: return {168.0f, 104.0f, 64.0f};
            case CH_MIX: return {120.0f, 196.0f, 64.0f};
            default: break;
            }
        switch (d.param) {                           /* PIPAPO's */
        case CH_TYPE: return {64.0f, 76.0f, 24.0f};
        case CH_MODE: return {172.0f, 76.0f, 24.0f};
        case CH_RATE: return {52.0f, 140.0f, 52.0f};
        case CH_DEPTH: return {120.0f, 140.0f, 52.0f};
        case CH_FB: return {188.0f, 140.0f, 52.0f};
        case CH_MIX: return {120.0f, 212.0f, 52.0f};
        default: break;
        }
    }
    if (d.mod == Panel::M_RV) {                      /* REVERB: four knobs in a square (TIMEZONE: its era above them) */
        const bool tz = (int)pn.proc.value(RV_SRC) == 3;
        const float y0 = tz ? 124.0f : 104.0f, y1 = tz ? 198.0f : 196.0f, z = tz ? 54.0f : 64.0f;
        switch (d.param) {
        case RV_ERA: return {120.0f, 66.0f, 24.0f};
        case RV_MIX: return {72.0f, y0, z};
        case RV_DECAY: return {168.0f, y0, z};
        case RV_MORPH: return {72.0f, y1, z};
        case RV_PRE: return {168.0f, y1, z};
        default: break;
        }
    }
    if (d.mod == Panel::M_LF)                        /* LO-FI: two above, one between them below */
        switch (d.param) {
        case LF_WOW: return {50.0f, 104.0f, 56.0f};
        case LF_DEPTH: return {120.0f, 104.0f, 56.0f};
        case LF_DRIVE: return {85.0f, 196.0f, 56.0f};
        default: break;
        }
    return {d.x, d.y, d.size};
}

static Rectangle<float> boundsOf(const Panel &pn, const CDef &d)
{
    auto mr = pn.moduleRect(d.mod);
    const auto gm = geoOf(pn, d);
    const float cx = mr.getX() + gm.x, cy = mr.getY() + gm.y;
    switch (d.kind) {
    case CK_KNOB: return Rectangle<float>(gm.size, gm.size).withCentre({cx, cy});
    case CK_BTN: return Rectangle<float>(gm.size * 1.5f, gm.size).withCentre({cx, cy}).withTop(cy - gm.size * 0.5f - (BTN_TOP - 9.0f));   /* (taller upward: air between the LED and the body) */
    default: return Rectangle<float>(d.w, gm.size).withCentre({cx, cy});
    }
}

/* ------------------------------------------- the arrows under an effect: it moves one place along the chain --- */
class FxArrow : public Component
{
public:
    FxArrow(Panel &p, int m, int d) : pn(p), mod(m), dir(d) { setMouseCursor(MouseCursor::PointingHandCursor); }
    void place()
    {
        auto r = pn.moduleRect(mod);
        setBounds(Rectangle<float>(26.0f, 16.0f).withCentre({dir < 0 ? r.getX() + 32.0f : r.getRight() - 32.0f, r.getBottom() - 13.0f}).toNearestInt());
        int ord[NFXORDER];
        fxOrder((int)pn.proc.value(FX_ORDER), ord);
        const int at = (int)(std::find(ord, ord + NFXORDER, mod - Panel::M_DS) - ord);
        setVisible(at + dir >= 0 && at + dir < NFXORDER);
    }
    void paint(Graphics &g) override
    {
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        /* a small steel tab, the arrow stamped in */
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(b.translated(0.6f, 1.0f), 3.0f);
        g.setGradientFill(ColourGradient(Colour(over ? 0xff8d9298 : 0xff6c7076), 0, b.getY(), Colour(0xff3b3e42), 0, b.getBottom(), false));
        g.fillRoundedRectangle(b, 3.0f);
        g.setColour(Colours::white.withAlpha(0.18f));
        g.drawHorizontalLine((int)b.getY() + 1, b.getX() + 3.0f, b.getRight() - 3.0f);
        Path t;
        const float cx = b.getCentreX(), cy = b.getCentreY();
        t.addTriangle(cx + 4.5f * (float)dir, cy, cx - 3.5f * (float)dir, cy - 4.0f, cx - 3.5f * (float)dir, cy + 4.0f);
        g.setColour(Colours::black.withAlpha(0.7f));
        g.fillPath(t, AffineTransform::translation(0.0f, 0.8f));
        g.setColour(Colour(0xffd8dbd2));
        g.fillPath(t);
    }
    void mouseEnter(const MouseEvent &) override { over = true, repaint(); }
    void mouseExit(const MouseEvent &) override { over = false, repaint(); }
    void mouseUp(const MouseEvent &e) override
    {
        if (!getLocalBounds().contains(e.getPosition()))
            return;
        int ord[NFXORDER];
        fxOrder((int)pn.proc.value(FX_ORDER), ord);
        const int at = (int)(std::find(ord, ord + NFXORDER, mod - Panel::M_DS) - ord);
        if (at + dir < 0 || at + dir >= NFXORDER)
            return;
        std::swap(ord[at], ord[at + dir]);
        pn.proc.setValue(FX_ORDER, (float)fxOrderIndex(ord));
    }

private:
    Panel &pn;
    int mod, dir;
    bool over = false;
};

void Fr4nkyPanel::layoutControls()
{
    for (int i = 0; i < NCTRL; i++) {
        const auto &d = CTRL[i];
        std::unique_ptr<Component> c;
        switch (d.kind) {
        case CK_KNOB: c = std::make_unique<Knob>(*this, d); break;
        case CK_BTN: c = std::make_unique<Btn>(*this, d); break;
        case CK_SEL: c = std::make_unique<Sel>(*this, d); break;
        default: c = std::make_unique<Readout>(*this, d); break;
        }
        c->setBounds(boundsOf(*this, d).toNearestInt());
        if (auto *l = dynamic_cast<Live *>(c.get()))
            live.push_back(l);
        addAndMakeVisible(*c);
        owned.push_back(std::move(c));
    }
    for (int m = 0; m < NMODULE; m++)
        if (slotParam(m) >= 0) {
            auto c = std::make_unique<SlotPlate>(*this, m);
            c->setBounds(plateOf(m).toNearestInt());
            addAndMakeVisible(*c);
            owned.push_back(std::move(c));
        }
    for (int m = M_DS; m <= M_SX; m++)
        for (int d : {-1, 1}) {
            auto a = std::make_unique<FxArrow>(*this, m, d);
            a->place();
            addAndMakeVisible(*a);
            a->place();
            owned.push_back(std::move(a));
        }
    {
        auto tp = std::make_unique<TouchPlates>(*this);
        auto r = moduleRect(M_PL);
        tp->setBounds(Rectangle<float>(r.getX() + 16.0f, r.getY() + 42.0f, 720.0f, r.getHeight() - 52.0f).toNearestInt());
        live.push_back(tp.get());
        addAndMakeVisible(*tp);
        owned.push_back(std::move(tp));
    }
    auto gauge = std::make_unique<Gauge>(*this);
    gauge->setBounds(1150, 16, 120, 54);
    live.push_back(gauge.get());
    addAndMakeVisible(*gauge);
    owned.push_back(std::move(gauge));
    auto grille = std::make_unique<Grille>(*this);
    grille->setBounds(1282, 12, 316, 60);
    live.push_back(grille.get());
    addAndMakeVisible(*grille);
    owned.push_back(std::move(grille));
    auto bar = std::make_unique<PresetBar>(*this);
    bar->setBounds(650, 20, 480, 44);
    live.push_back(bar.get());
    addAndMakeVisible(*bar);
    owned.push_back(std::move(bar));
    auto sparks = std::make_unique<SparkLayer>(sparkPoints());
    sparks->setBounds(0, 0, W, H);
    addAndMakeVisible(*sparks);
    owned.push_back(std::move(sparks));
    auto ub = std::make_unique<UnlockBanner>();
    ub->setBounds(W - UnlockBanner::TW - 12, 0, UnlockBanner::TW, UnlockBanner::TH + 20);   /* (top right: its slide room) */
    addChildComponent(*ub);
    banner = ub.get();
    owned.push_back(std::move(ub));
}

void Fr4nkyPanel::showBannerForShot(const String &part, const String &how)
{
    if (auto *b = dynamic_cast<UnlockBanner *>(banner)) {
        if (part.isNotEmpty())   /* (empty: only the one already showing, at full light) */
            b->show(part, how);
        b->settleForShot();
    }
}

void Fr4nkyPanel::timerCallback()
{
    /* the lab's loot: time in the lab and on this patch; a prize won shows its banner */
    {
        const double now = Time::getMillisecondCounterHiRes();
        if (lootSerial != proc.presetSerial.load()) {
            lootSerial = proc.presetSerial.load();
            onPatch = 0.0;
        }
        if (lootAt > 0.0 && now - lootAt >= 1000.0) {
            const double dt = jmin(5.0, (now - lootAt) / 1000.0);   /* (a long gap: the host stalled, not time spent) */
            onPatch += dt;
            loot->spent(dt, onPatch);
            for (int sp : {OSC_SRC, FLT_SRC, PM_SRC, MOD_SRC, DS_SRC, CH_SRC, LF_SRC, DL_SRC, RV_SRC, SX_SRC, MS_SRC, DR_SRC})
                if (const int c = (int)proc.value(sp); c > 0 || sp == OSC_SRC || sp == FLT_SRC)
                    loot->present(sp, c);   /* (a part in its slot: used) */
            lootAt = now;
        } else if (lootAt <= 0.0)
            lootAt = now;
        for (int i : loot->takeNew())
            if (auto *b = dynamic_cast<UnlockBanner *>(banner)) {
                String how = fk::Loot::prize(i).how;
                for (int p = Fr4nkyProcessor::OPEN_PRESETS; p < presetCount(); p++)   /* (it freed a factory monster too) */
                    if (Fr4nkyProcessor::presetPartsNeeded(p) == loot->wonCount())
                        how += "  +  preset " + String(preset(p).name).toUpperCase();
                b->show(fk::Loot::prize(i).part, how);
            }
    }
    /* a slot's donor changed (or a choice the drawing follows): the panel drawn again, the controls the part doesn't
     * have hidden */
    static const int WATCH[] = {OSC_SRC, FLT_SRC, PM_SRC, MOD_SRC, DS_SRC, CH_SRC, LF_SRC, DL_SRC, RV_SRC, SX_SRC, MS_SRC, SX_L, DR_SRC, FX_ORDER};
    bool changed = false;
    for (int p : WATCH)
        if (proc.value(p) != slotWas[p]) {
            slotWas[p] = proc.value(p);
            changed = true;
        }
    if (changed) {
        const int fsrc = fltSrc((int)proc.value(FLT_SRC));
        for (auto &c : owned) {
            const CDef *d = nullptr;
            if (auto *k = dynamic_cast<Knob *>(c.get())) d = &k->def;
            else if (auto *b = dynamic_cast<Btn *>(c.get())) d = &b->def;
            else if (auto *s = dynamic_cast<Sel *>(c.get())) d = &s->def;
            else if (auto *r = dynamic_cast<Readout *>(c.get())) d = &r->def;
            if (d == nullptr)
                continue;
            juce::ignoreUnused(fsrc);
            c->setVisible(!isEmpty(d->mod) && donorHas(proc, *d));
            c->setBounds(boundsOf(*this, *d).toNearestInt());   /* (the effects may have moved) */
            c->repaint();
        }
        for (auto &c : owned) {
            if (auto *a = dynamic_cast<FxArrow *>(c.get()))
                a->place();
            else if (auto *sp = dynamic_cast<SlotPlate *>(c.get()))
                sp->setBounds(plateOf(sp->mod).toNearestInt());
        }
        redrawPanel();
    }
    for (auto *l : live)
        l->poll();
    /* a knob moved outside the window (a controller's MIDI learn, the host's automation): shown like a turn */
    if (int i = watch.poll(proc); i >= 0 && i < proc.getParameters().size())
        for (auto &c : owned)
            if (auto *k = dynamic_cast<Knob *>(c.get()); k != nullptr && k->isVisible()
                                                         && (AudioProcessorParameter *)proc.param(k->def.param) == proc.getParameters()[i]) {
                touch(k->def.param, k->getBounds());
                break;
            }
    if (shownParam >= 0 && Time::getMillisecondCounterHiRes() - shownAt > 1400.0) {
        shownParam = -1;
        repaint(shownBox);   /* (only where the box was: the whole panel would be a long frame) */
    }
}

void Fr4nkyPanel::touch(int p, Rectangle<int> at)
{
    shownParam = p;
    shownAt = Time::getMillisecondCounterHiRes();
    shownNear = at;
    const auto box = valueBox().getSmallestIntegerContainer().expanded(2);
    if (!shownBox.isEmpty() && shownBox != box)
        repaint(shownBox);   /* (the old box goes, the new one comes: two small areas, not their union) */
    repaint(box);
    shownBox = box;
}

juce::String Fr4nkyPanel::valueText(int p) const
{
    const float v = proc.value(p);
    char b[64];
    const int osrc = oscSrc((int)proc.value(OSC_SRC));
    if (p == O_WAVE_A || p == O_WAVE_B) {
        waveText(osrc | (p == O_WAVE_B ? 0x100 : 0), v, b, 64);
        return b;
    }
    if (p == O_CHAR) {
        charText(osrc, v, b, 64);
        return b;
    }
    const auto &i = info(p);
    if (p == LS_SPLIT)   /* (a note: C3 is MIDI 60) */
        return MidiMessage::getMidiNoteName((int)v, true, true, 4);
    if (p == O_TUNE_B)
        return (v > 0 ? "+" : "") + String((int)v) + " st";
    if (p == O_FINE_B)
        return (v > 0 ? "+" : "") + String((int)std::lround(v)) + " ct";
    if (i.kind == K_INT)
        return String((int)v);
    if (i.lo < 0.0f)
        return (v > 0.005f ? "+" : "") + String((int)std::lround(v * 100.0f)) + " %";
    return String((int)std::lround((v - i.lo) / (i.hi - i.lo) * 100.0f)) + " %";
}

Rectangle<float> Fr4nkyPanel::valueBox() const
{
    String t = String(info(shownParam).name).toUpperCase() + "  " + valueText(shownParam);
    float w = rvui::textWidth(rvui::font(Face::label, 14.0f), t) + 20.0f;
    auto r = Rectangle<float>(w, 24.0f).withCentre({(float)shownNear.getCentreX(), (float)shownNear.getY() - 16.0f});
    return r.withX(jlimit(4.0f, (float)W - w - 4.0f, r.getX())).withY(jmax(4.0f, r.getY()));
}

void Fr4nkyPanel::paintOverChildren(Graphics &g)
{
    if (shownParam < 0)
        return;
    String t = String(info(shownParam).name).toUpperCase() + "  " + valueText(shownParam);
    auto f = rvui::font(Face::label, 14.0f);
    auto r = valueBox();
    g.setColour(Colours::black.withAlpha(0.82f));
    g.fillRoundedRectangle(r, 5.0f);
    g.setColour(Colour(0xff9dff6a).withAlpha(0.6f));
    g.drawRoundedRectangle(r, 5.0f, 1.0f);
    g.setColour(Colour(0xffe9ffe0));
    g.setFont(f);
    g.drawText(t, r, Justification::centred);
}

/* --------------------------------------------------------------------- the picture --- */
namespace
{
/* a seam between two parts: the gap closed by a row of steel staples, each set by hand (a little crooked) */
void stitches(Graphics &g, Point<float> a, Point<float> b, int seed)
{
    /* the seam: two plates pulled together by hand, each staple its own (size, angle, how deep it sits, galvanized,
     * bright, rusted or copper; one pulled out, holes left) */
    Random rnd(seed);
    const float len = a.getDistanceFrom(b);
    const auto dir = (b - a) / jmax(1.0f, len);
    const Point<float> nrm(-dir.y, dir.x);
    g.setColour(Colour(0xff060607).withAlpha(0.9f));
    g.drawLine({a, b}, 2.4f + rnd.nextFloat());
    static const uint32_t TOP[] = {0xffd9dde1, 0xffb4b8b2, 0xff9a8f80, 0xffc98f5a};   /* bright, galvanized, rusty, copper */
    static const uint32_t LOW[] = {0xff50555a, 0xff4c4f4a, 0xff4a3220, 0xff5a3218};
    for (float t = 6.0f + rnd.nextFloat() * 6.0f; t < len - 5.0f; t += 10.0f + rnd.nextFloat() * 12.0f) {
        auto c = a + dir * t + nrm * ((rnd.nextFloat() - 0.5f) * 2.5f);
        const float half = 6.0f + rnd.nextFloat() * 6.5f, tilt = (rnd.nextFloat() - 0.5f) * 0.7f;
        const float wid = 2.0f + rnd.nextFloat() * 1.6f;
        auto d = nrm * half + dir * tilt * half;
        const int kind = rnd.nextFloat() < 0.5f ? 0 : rnd.nextFloat() < 0.5f ? 1 : rnd.nextFloat() < 0.75f ? 2 : 3;
        /* its holes punched into both plates */
        g.setColour(Colours::black.withAlpha(0.85f));
        g.fillEllipse(Rectangle<float>(wid + 0.8f, wid + 0.8f).withCentre(c - d));
        g.fillEllipse(Rectangle<float>(wid + 0.8f, wid + 0.8f).withCentre(c + d));
        if (rnd.nextFloat() < 0.08f) {           /* pulled out: only its holes and a rust ring */
            g.setColour(Colour(0xff6a3a1a).withAlpha(0.45f));
            g.drawEllipse(Rectangle<float>(wid + 2.5f, wid + 2.5f).withCentre(c - d), 0.8f);
            g.drawEllipse(Rectangle<float>(wid + 2.5f, wid + 2.5f).withCentre(c + d), 0.8f);
            continue;
        }
        /* its shadow, the bent wire (sometimes kinked in the middle), the light along its top */
        Path wire;
        const auto kink = nrm * ((rnd.nextFloat() - 0.5f) * 1.5f) + dir * (rnd.nextFloat() < 0.3f ? (rnd.nextFloat() - 0.5f) * 3.0f : 0.0f);
        wire.startNewSubPath(c - d);
        wire.quadraticTo(c + kink, c + d);
        g.setColour(Colours::black.withAlpha(0.55f));
        g.strokePath(wire, PathStrokeType(wid + 0.6f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(0.8f, 1.7f));
        const float lum = 0.75f + 0.35f * rnd.nextFloat();
        g.setGradientFill(ColourGradient(Colour(TOP[kind]).withMultipliedBrightness(lum), c.x, c.y - wid * 0.6f, Colour(LOW[kind]), c.x,
                                         c.y + wid * 0.7f, false));
        g.strokePath(wire, PathStrokeType(wid, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(Colours::white.withAlpha((kind == 2 ? 0.2f : 0.5f) * lum));
        g.drawLine({c - d * (0.5f + 0.3f * rnd.nextFloat()) - Point<float>(0, wid * 0.3f), c + d * (0.1f + 0.3f * rnd.nextFloat()) - Point<float>(0, wid * 0.3f)},
                   0.7f);
        if (kind == 2 || rnd.nextFloat() < 0.4f) {   /* rust at its legs, a streak run down from it */
            g.setColour(Colour(0xff6a3a1a).withAlpha(0.3f + 0.3f * rnd.nextFloat()));
            g.fillEllipse(Rectangle<float>(wid + 0.6f, wid + 0.6f).withCentre(c + d * 0.95f));
            g.setGradientFill(ColourGradient(Colour(0xff5a2e12).withAlpha(0.35f), c.x, c.y + 2.0f, Colours::transparentBlack, c.x,
                                             c.y + 8.0f + rnd.nextFloat() * 10.0f, false));
            g.fillRect(Rectangle<float>(c.x - 0.8f, c.y + 2.0f, 1.6f, 6.0f + rnd.nextFloat() * 10.0f));
        }
    }
}

/* a rivet: domed steel, lit from the lamp's side */
void rivet(Graphics &g, Point<float> c, float r)
{
    g.setColour(Colours::black.withAlpha(0.45f));
    g.fillEllipse(Rectangle<float>(r * 2.2f, r * 2.2f).withCentre(c.translated(0.8f, 1.2f)));
    g.setGradientFill(ColourGradient(Colour(0xff9aa0a6), c.x - r * 0.5f, c.y - r * 0.6f, Colour(0xff2c3034), c.x + r, c.y + r, true));
    g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c));
    g.setColour(Colours::white.withAlpha(0.35f));
    g.fillEllipse(Rectangle<float>(r * 0.6f, r * 0.5f).withCentre(c.translated(-r * 0.35f, -r * 0.4f)));
}
} // namespace

namespace
{
/* the lab's details: the creature's neck bolts, a spark, welds, patched plates, warning stickers, cobwebs */
void neckBolt(Graphics &g, Point<float> c, float r)
{
    /* a thick steel bolt through the plate: its washer, the hexagon, the shaft's end with its thread */
    g.setColour(Colours::black.withAlpha(0.55f));
    g.fillEllipse(Rectangle<float>(r * 2.5f, r * 2.5f).withCentre(c.translated(1.5f, 2.5f)));
    g.setGradientFill(ColourGradient(Colour(0xff8d9297), c.x - r, c.y - r, Colour(0xff2a2d30), c.x + r, c.y + r, false));
    g.fillEllipse(Rectangle<float>(r * 2.4f, r * 2.4f).withCentre(c));
    Path hex;
    for (int i = 0; i < 6; i++) {
        float a = MathConstants<float>::pi / 3.0f * (float)i + 0.2f;
        Point<float> q(c.x + std::cos(a) * r * 0.95f, c.y + std::sin(a) * r * 0.95f);
        if (i == 0)
            hex.startNewSubPath(q);
        else
            hex.lineTo(q);
    }
    hex.closeSubPath();
    g.setGradientFill(ColourGradient(Colour(0xffb9bec3), c.x - r, c.y - r, Colour(0xff3a3e42), c.x + r * 0.8f, c.y + r, false));
    g.fillPath(hex);
    g.setColour(Colours::black.withAlpha(0.6f));
    g.strokePath(hex, PathStrokeType(1.0f));
    g.setGradientFill(ColourGradient(Colour(0xff6e7378), c.x - r * 0.5f, c.y, Colour(0xff2b2e31), c.x + r * 0.5f, c.y, false));
    g.fillEllipse(Rectangle<float>(r * 1.0f, r * 1.0f).withCentre(c));
    g.setColour(Colours::black.withAlpha(0.35f));
    for (float k = 0.2f; k < 0.5f; k += 0.1f)
        g.drawEllipse(Rectangle<float>(r * 2.0f * k, r * 2.0f * k).withCentre(c), 0.6f);
    /* a little rust where the plate meets it */
    Random rnd((int)(c.x * 7.0f));
    for (int i = 0; i < 14; i++) {
        float a = rnd.nextFloat() * 6.283f, d = r * (1.15f + rnd.nextFloat() * 0.25f);
        g.setColour(Colour(0xff7a4020).withAlpha(0.25f + 0.25f * rnd.nextFloat()));
        g.fillEllipse(Rectangle<float>(1.6f, 1.6f).withCentre({c.x + std::cos(a) * d, c.y + std::sin(a) * d}));
    }
}

void spark(Graphics &g, Point<float> a, Point<float> b, int seed)
{
    Random rnd(seed);
    Path p;
    p.startNewSubPath(a);
    const int n = 7;
    for (int i = 1; i < n; i++) {
        float t = (float)i / (float)n;
        auto q = a + (b - a) * t;
        p.lineTo(q.x + (rnd.nextFloat() - 0.5f) * 7.0f, q.y + (rnd.nextFloat() - 0.5f) * 7.0f);
    }
    p.lineTo(b);
    const Colour arc(0xff9fe8ff);
    for (auto w : {7.0f, 4.0f})
        g.setColour(arc.withAlpha(w > 5.0f ? 0.10f : 0.22f)), g.strokePath(p, PathStrokeType(w, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(Colours::white.withAlpha(0.95f));
    g.strokePath(p, PathStrokeType(1.2f, PathStrokeType::curved, PathStrokeType::rounded));
    /* its scorch on the plate */
    g.setGradientFill(ColourGradient(Colour(0xff1a1008).withAlpha(0.5f), b.x, b.y, Colours::transparentBlack, b.x + 9.0f, b.y, true));
    g.fillEllipse(Rectangle<float>(18.0f, 18.0f).withCentre(b));
}

/* a weld bead along an edge: overlapping ripples, heat tint beside it */
void weld(Graphics &g, Point<float> a, Point<float> b, int seed)
{
    Random rnd(seed);
    const float len = a.getDistanceFrom(b);
    const auto dir = (b - a) / jmax(1.0f, len);
    const Point<float> nrm(-dir.y, dir.x);
    g.setColour(Colour(0xff3b2a5a).withAlpha(0.18f));
    g.drawLine({a + nrm * 4.0f, b + nrm * 4.0f}, 4.0f);
    g.setColour(Colour(0xff8a5a20).withAlpha(0.18f));
    g.drawLine({a + nrm * 2.5f, b + nrm * 2.5f}, 3.0f);
    for (float t = 0.0f; t < len; t += 2.2f) {
        auto c = a + dir * t + nrm * ((rnd.nextFloat() - 0.5f) * 0.8f);
        float w = 5.0f + rnd.nextFloat() * 1.2f;
        g.setColour(Colours::black.withAlpha(0.35f));
        g.fillEllipse(Rectangle<float>(w, w * 0.8f).withCentre(c.translated(0.5f, 1.0f)));
        g.setGradientFill(ColourGradient(Colour(0xffa7a8a3), c.x - w * 0.3f, c.y - w * 0.3f, Colour(0xff45474a), c.x + w * 0.4f, c.y + w * 0.4f, true));
        g.fillEllipse(Rectangle<float>(w, w * 0.8f).withCentre(c));
    }
}

/* a patch: a dented plate riveted over a hole, a number stamped into it */
void patchPlate(Graphics &g, Rectangle<float> r, const String &stamp, int seed)
{
    Random rnd(seed);
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(r.translated(1.0f, 2.0f), 2.0f);
    g.setGradientFill(ColourGradient(Colour(0xff5d6266), r.getX(), r.getY(), Colour(0xff34383c), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 2.0f);
    for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 40.0f); i++) {
        g.setColour((rnd.nextBool() ? Colours::white : Colour(0xff6b3a1a)).withAlpha(0.05f * rnd.nextFloat()));
        g.fillEllipse(r.getX() + rnd.nextFloat() * r.getWidth(), r.getY() + rnd.nextFloat() * r.getHeight(), 2.0f, 2.0f);
    }
    g.setColour(Colours::black.withAlpha(0.6f));
    g.drawRoundedRectangle(r, 2.0f, 1.0f);
    for (float x : {r.getX() + 6.0f, r.getRight() - 6.0f})
        for (float y : {r.getY() + 6.0f, r.getBottom() - 6.0f}) {
            g.setGradientFill(ColourGradient(Colour(0xffa0a5aa), x - 1.5f, y - 1.5f, Colour(0xff2c2f32), x + 2.0f, y + 2.0f, true));
            g.fillEllipse(Rectangle<float>(5.0f, 5.0f).withCentre({x, y}));
        }
    /* stamped: dark in the dent, its lower edge catching the light */
    g.setFont(rvui::font(Face::mono, 15.0f));
    g.setColour(Colours::white.withAlpha(0.35f));
    g.drawText(stamp, r.translated(0.0f, 1.0f), Justification::centred);
    g.setColour(Colour(0xff0d0e10));
    g.drawText(stamp, r, Justification::centred);
}

/* a warning sticker: printed vinyl, a hair crooked, worn at the edges, one corner lifting */
void sticker(Graphics &g, Rectangle<float> r, int kind, float angle, int seed)
{
    Random rnd(seed);
    Graphics::ScopedSaveState ss(g);
    g.addTransform(AffineTransform::rotation(angle, r.getCentreX(), r.getCentreY()));
    const Colour paper = kind == 0 ? Colour(0xffd8b21e) : kind == 1 ? Colour(0xffd9d2bf) : Colour(0xffb82a22);
    const Colour ink = kind == 2 ? Colour(0xffeee6d6) : Colour(0xff17140f);
    g.setColour(Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(r.translated(0.6f, 1.2f), 2.5f);
    g.setColour(paper);
    g.fillRoundedRectangle(r, 2.5f);
    g.setColour(ink);
    if (kind == 0) {                                 /* HIGH VOLTAGE: the triangle, the bolt */
        auto t = r.withWidth(r.getHeight()).reduced(5.0f);
        Path tri;
        tri.addTriangle(t.getCentreX(), t.getY(), t.getRight(), t.getBottom(), t.getX(), t.getBottom());
        g.strokePath(tri, PathStrokeType(2.0f));
        Path bolt;
        float bx = t.getCentreX(), by = t.getY() + t.getHeight() * 0.35f, h = t.getHeight() * 0.55f;
        bolt.startNewSubPath(bx + 2.0f, by);
        bolt.lineTo(bx - 3.0f, by + h * 0.55f);
        bolt.lineTo(bx + 1.0f, by + h * 0.55f);
        bolt.lineTo(bx - 2.0f, by + h);
        bolt.lineTo(bx + 4.0f, by + h * 0.4f);
        bolt.lineTo(bx, by + h * 0.4f);
        bolt.closeSubPath();
        g.fillPath(bolt);
        g.setFont(rvui::font(Face::title, r.getHeight() * 0.34f));
        auto tr = r.withTrimmedLeft(r.getHeight() - 2.0f).reduced(2.0f, 3.0f);
        g.drawFittedText("HIGH\nVOLTAGE", tr.toNearestInt(), Justification::centredLeft, 2, 0.8f);
    } else if (kind == 1) {
        g.setFont(rvui::font(Face::title, r.getHeight() * 0.42f));
        g.drawFittedText("CAUTION:  CREATURE INSIDE", r.reduced(8.0f, 2.0f).toNearestInt(), Justification::centred, 1, 0.8f);
        g.setColour(ink.withAlpha(0.8f));
        g.drawRect(r.reduced(2.5f), 1.0f);
    } else {
        g.setFont(rvui::font(Face::title, r.getHeight() * 0.48f));
        g.drawFittedText("DANGER", r.reduced(6.0f, 2.0f).toNearestInt(), Justification::centred, 1, 0.85f);
    }
    /* wear: rubbed spots, scratches, dust on its edges */
    for (int i = 0; i < 26; i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        bool edge = rnd.nextFloat() < 0.6f;
        if (edge)
            y = rnd.nextBool() ? r.getY() + rnd.nextFloat() * 3.0f : r.getBottom() - rnd.nextFloat() * 3.0f;
        g.setColour((edge ? Colour(0xff2a2620) : paper.brighter(0.4f)).withAlpha(0.18f + 0.25f * rnd.nextFloat()));
        g.fillEllipse(x, y, 1.0f + rnd.nextFloat() * 2.5f, 1.0f + rnd.nextFloat() * 1.5f);
    }
    for (int i = 0; i < 3; i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        g.setColour(Colours::white.withAlpha(0.3f));
        g.drawLine(x, y, x + 6.0f + rnd.nextFloat() * 10.0f, y + (rnd.nextFloat() - 0.5f) * 3.0f, 0.5f);
    }
    /* its top right corner lifting off: the back of the vinyl, the shadow under it */
    Path c;
    float k = jmin(9.0f, r.getHeight() * 0.35f);
    c.addTriangle(r.getRight() - k, r.getY(), r.getRight(), r.getY(), r.getRight(), r.getY() + k);
    g.setColour(Colour(0xff2b2d30));
    g.fillPath(c);
    Path back;
    back.addTriangle(r.getRight() - k, r.getY(), r.getRight() - k * 0.15f, r.getY() + k * 0.85f, r.getRight() - k * 0.9f, r.getY() + k * 0.95f);
    g.setColour(Colour(0xffe8e4da));
    g.fillPath(back);
    g.setColour(Colours::black.withAlpha(0.3f));
    g.strokePath(back, PathStrokeType(0.6f));
}

/* what is left of a cobweb after a broom went over it: a few torn threads hanging off an edge, curling, and the
 * grey fluff caught in them */
void cobweb(Graphics &g, Point<float> corner, float size, float a0, float a1, int seed)
{
    Random rnd(seed);
    const int threads = 2 + rnd.nextInt(3);
    for (int i = 0; i < threads; i++) {
        const float an = a0 + (a1 - a0) * (0.15f + 0.7f * rnd.nextFloat());
        const float l = size * (0.25f + 0.45f * rnd.nextFloat());
        Point<float> p0 = corner + Point<float>(std::cos(an), std::sin(an)) * (size * 0.05f * rnd.nextFloat());
        Path p;
        p.startNewSubPath(p0);
        Point<float> q = p0;
        const int segs = 3 + rnd.nextInt(3);
        for (int k = 0; k < segs; k++) {          /* drifting: each bit a little down, a little curled */
            const float aa = an + (rnd.nextFloat() - 0.5f) * 1.2f;
            Point<float> nq = q + Point<float>(std::cos(aa), std::sin(aa) + 0.35f) * (l / (float)segs);
            p.quadraticTo(q + (nq - q) * 0.5f + Point<float>((rnd.nextFloat() - 0.5f) * 4.0f, (rnd.nextFloat() - 0.5f) * 4.0f), nq);
            q = nq;
        }
        g.setColour(Colour(0xffd8d2c4).withAlpha(0.16f + 0.12f * rnd.nextFloat()));
        g.strokePath(p, PathStrokeType(0.5f + 0.3f * rnd.nextFloat()));
        for (int k = 0; k < 2; k++) {             /* fluff on it */
            auto f = p.getPointAlongPath(p.getLength() * rnd.nextFloat());
            g.setColour(Colour(0xffbdb6a6).withAlpha(0.18f));
            g.fillEllipse(Rectangle<float>(1.5f + rnd.nextFloat() * 3.0f, 1.2f + rnd.nextFloat() * 2.0f).withCentre(f));
        }
    }
}
} // namespace

const Image &Fr4nkyPanel::materialOf(int m, int art, float sc, float wear)
{
    const float s = jlimit(0.5f, 6.0f, sc);
    auto key = String(m) + ":" + String(art) + ":" + String(s, 2) + ":" + String((int)(m >= 1000 ? moduleRect(m - 1000).getX() : m >= 0 ? moduleRect(m).getX() : 0));
    auto it = materials.find(key);
    if (it != materials.end())
        return it->second;
    if (materials.size() > 48)
        materials.clear();
    auto r = m >= 1000 ? moduleRect(m - 1000) : m >= 0 ? moduleRect(m) : (m == -1 ? Rectangle<float>(12, 8, (float)W - 24.0f, 68) : Rectangle<float>(0, 0, (float)W, (float)H));
    const int pw = roundToInt(r.getWidth() * s), ph = roundToInt(r.getHeight() * s);
    if (m == -2)                                     /* the lab's look: cut from the reference picture of the panel */
        return materials[key] = dart::skin(-2, {}, pw, ph);
    if (m == -1)
        return materials[key] = dart::skin(-1, {}, roundToInt(((float)W - 24.0f) * s), roundToInt(68.0f * s));
    {
        /* a part: its own piece of the picture; the parts the picture shows empty borrow a neighbour's plate, an
         * empty slot the picture's own empty ones (cables hanging out), each cut to its size */
        int idx = m >= 1000 ? m - 1000 : m;
        const bool empty = m >= 1000;
        if (empty)
            idx = r.getWidth() / r.getHeight() > 1.6f ? M_DR : (r.getWidth() < 155.0f ? M_DS : M_LF);
        else if (idx == M_DS)
            idx = M_DL;
        else if (idx == M_LF)
            idx = M_CH;
        else if (idx == M_DR)
            idx = M_ENV;
        static const float RW[NMODULE][2] = {{620, 340}, {280, 340}, {680, 340}, {640, 210}, {210, 210}, {470, 210}, {250, 210}, {140, 266},
                                             {240, 266}, {170, 266}, {260, 266}, {240, 266}, {250, 266}, {240, 266}, {600, 222}, {990, 222}};
        const float sw = RW[idx][0], sh = RW[idx][1];
        /* the largest piece of its aspect, from the middle (sides kept: the frame) */
        float cw = sw, ch = sw * r.getHeight() / r.getWidth();
        if (ch > sh)
            ch = sh, cw = sh * r.getWidth() / r.getHeight();
        auto src = Rectangle<float>(cw, ch).withCentre({sw * 0.5f, sh * 0.5f});
        juce::ignoreUnused(wear);
        return materials[key] = dart::skin(idx, src, pw, ph, !empty && dart::ownColour(art) && m != M_PL ? art : -1, s);
    }
}

void Fr4nkyPanel::drawModule(Graphics &g, int m, float sc)
{
    juce::ignoreUnused(sc);
    const auto r = moduleRect(m);
    const auto st = styleOf(m);
    const bool empty = isEmpty(m);
    Random rnd(1000 + m * 77);
    /* its shadow on the chassis, then the plate */
    g.setColour(Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(r.translated(2.0f, 4.0f).expanded(1.0f), 7.0f);
    if (!empty) {                                    /* the board it is built on: its green edge under the plate, copper at the cut */
        g.setColour(Colour(0xff26402c));
        g.fillRoundedRectangle(r.translated(1.6f, 2.6f), 6.0f);
        g.setColour(Colour(0xff9a6a3a).withAlpha(0.55f));
        g.drawRoundedRectangle(r.translated(1.6f, 2.6f).reduced(0.4f), 6.0f, 0.6f);
    }
    if (empty) {
        /* an empty slot: the part pulled out, the lab's cables hanging out of what it was plugged into */
        {
            Graphics::ScopedSaveState ss(g);
            Path clip;
            clip.addRoundedRectangle(r, 6.0f);
            g.reduceClipRegion(clip);
            g.setOpacity(1.0f);
            g.drawImage(materialOf(1000 + m, dart::PCB, sc, 1.2f), r, RectanglePlacement::stretchToFit);
        }
        /* its label: an old paper tag */
        {
            auto tag = Rectangle<float>(128.0f, 32.0f).withCentre({r.getCentreX(), r.getBottom() - 56.0f});
            if (tag.getWidth() > r.getWidth() - 26.0f)
                tag = tag.withSizeKeepingCentre(r.getWidth() - 26.0f, 32.0f);
            g.setColour(Colours::black.withAlpha(0.6f));
            g.fillRect(tag.translated(1.0f, 2.0f));
            g.setGradientFill(ColourGradient(Colour(0xffc9bf9f), tag.getX(), tag.getY(), Colour(0xffa39878), tag.getRight(), tag.getBottom(), false));
            g.fillRect(tag);
            Random tr(m * 53 + 9);                    /* stains, the paper's dirt */
            for (int k = 0; k < 14; k++) {
                g.setColour(Colour(0xff3a2e1c).withAlpha(0.05f + tr.nextFloat() * 0.12f));
                const float d = 2.0f + tr.nextFloat() * 9.0f;
                g.fillEllipse(tag.getX() + tr.nextFloat() * tag.getWidth() - d * 0.5f, tag.getY() + tr.nextFloat() * tag.getHeight() - d * 0.5f, d, d * 0.7f);
            }
            g.setColour(Colour(0xff2a241a).withAlpha(0.8f));
            g.drawRect(tag.reduced(2.0f), 1.0f);
            g.setColour(Colour(0xff1e1a12));
            g.setFont(rvui::font(Face::title, 14.0f));
            g.drawFittedText("EMPTY SLOT", tag.withHeight(18.0f).translated(0, 2.0f).toNearestInt(), Justification::centred, 1, 0.8f);
            g.setFont(rvui::font(Face::label, 10.0f));
            g.drawFittedText("click the plate to fit a part", tag.withTrimmedTop(16.0f).reduced(4.0f, 0).toNearestInt(), Justification::centred, 1, 0.8f);
        }
    } else {
        /* its material: the donor panel's own surface, lit by the lab's lamp, its years at the edges */
        Graphics::ScopedSaveState ss(g);
        Path clip;
        clip.addRoundedRectangle(r, 6.0f);
        g.reduceClipRegion(clip);
        g.setOpacity(1.0f);                          /* (an image takes the last colour's alpha: the plate is solid) */
        g.drawImage(materialOf(m, st.art, sc), r, RectanglePlacement::stretchToFit);
        if (m == M_FLT) {
            /* the patch plate's name, painted over in the lab's glowing green (the stamped letters were lost in the dark) */
            const auto t = Rectangle<float>(128.0f, 20.0f).withCentre({r.getX() + 117.0f, r.getY() + 299.0f});
            g.setGradientFill(ColourGradient(Colour(0xf01b1c1d), t.getCentreX(), t.getCentreY(), Colour(0x001b1c1d), t.getRight() + 6.0f, t.getCentreY(), true));
            g.fillRect(t.expanded(8.0f, 3.0f));
            GlyphArrangement ga;
            ga.addFittedText(rvui::font(Face::title, 17.0f), "SPECTRUM NC_23", t.getX(), t.getY(), t.getWidth(), t.getHeight(), Justification::centred, 1, 0.85f);
            Path tx;
            ga.createPath(tx);
            Image bl(Image::ARGB, 48, 10, true);   /* its glow: the letters small and blown up */
            {
                Graphics gg(bl);
                gg.addTransform(AffineTransform::translation(-t.getX(), -t.getY()).scaled(48.0f / t.getWidth(), 10.0f / t.getHeight()));
                gg.setColour(Colour(0xff7dff3a));
                gg.fillPath(tx);
            }
            g.setColour(Colours::black.withAlpha(0.6f));
            g.drawImage(bl, t.expanded(10.0f, 7.0f), RectanglePlacement::stretchToFit);
            g.setColour(Colours::black.withAlpha(0.6f));
            g.fillPath(tx, AffineTransform::translation(0.6f, 1.0f));
            g.setColour(Colour(0xff8dff4a));
            g.fillPath(tx);
            Random wr(23);                            /* worn: the paint chipped here and there */
            g.setColour(Colour(0xff1b1c1d).withAlpha(0.7f));
            for (int k = 0; k < 26; k++)
                g.fillEllipse(t.getX() + wr.nextFloat() * t.getWidth(), t.getY() + 2.0f + wr.nextFloat() * (t.getHeight() - 4.0f), 0.8f + wr.nextFloat() * 1.6f, 0.8f + wr.nextFloat() * 1.2f);
        }
    }
    /* its title (the zoom's click) */
    const float left = 12.0f;
    auto title = Rectangle<float>(r.getX() + left, r.getY() + 7.0f, rvui::textWidth(rvui::font(Face::title, 17.0f), moduleTitle(m)) + 6.0f, 22.0f);
    if (!empty) {
        g.setColour(st.legend);
        g.setFont(rvui::font(Face::title, 17.0f));
        g.drawText(moduleTitle(m), title, Justification::centredLeft);
    }
    szoom::record(r, title);
    /* its donor's name plate: engraved steel, the part's origin */
    auto pl = plateOf(m);
    if (!pl.isEmpty()) {
        g.setColour(Colours::black.withAlpha(0.5f));
        g.fillRoundedRectangle(pl.translated(0.6f, 1.0f), 3.0f);
        g.setGradientFill(ColourGradient(Colour(0xffc9ccc8), pl.getX(), pl.getY(), Colour(0xff7c817f), pl.getX(), pl.getBottom(), false));
        g.fillRoundedRectangle(pl, 3.0f);
        g.setColour(Colour(0xff1a1c1d));
        g.setFont(rvui::font(Face::label, 12.5f));
        String nm = empty ? String("EMPTY") : st.donor;
        g.drawFittedText(String::fromUTF8("▼  ") + nm, pl.reduced(8, 0).toNearestInt(), Justification::centredRight, 1, 0.8f);
        if (pl.getWidth() > 120.0f) {
            g.setColour(Colour(0xff2a2c2d).withAlpha(0.8f));
            g.setFont(rvui::font(Face::label, 10.0f));
            g.drawText("FROM", pl.withTrimmedLeft(6.0f), Justification::centredLeft);
        }
    }
    if (empty)
        return;
    /* its legends: under each control, the group names */
    g.setColour(st.legend);
    for (int i = 0; i < NCTRL; i++) {
        const auto &d = CTRL[i];
        if (d.mod != m || !donorHas(proc, d))
            continue;
        auto lb = labelOf(*this, d);
        if (lb.isEmpty() || d.kind == CK_READ)
            continue;
        const int fsrc = fltSrc((int)proc.value(FLT_SRC));
        if ((d.param == F_POST && fsrc != S_PP) || (d.param == F_SPREAD && fsrc != S_AR && fsrc != S_MT) || (d.param == RV_ERA && (int)proc.value(RV_SRC) != 3))
            continue;
        const auto gm = geoOf(*this, d);
        float cx = r.getX() + gm.x, cy = r.getY() + gm.y;
        float fs = gm.size >= 60 ? 13.5f : (gm.size >= 44 ? 13.0f : 12.0f);
        g.setFont(rvui::font(Face::label, fs));
        Rectangle<float> lr;
        if (d.kind == CK_KNOB)
            lr = Rectangle<float>(110.0f, 16.0f).withCentre({cx, cy + gm.size * 0.5f + 6.0f});
        else if (d.kind == CK_BTN)
            lr = Rectangle<float>(80.0f, 15.0f).withCentre({cx, cy + gm.size * 0.5f + 9.0f});
        else
            lr = Rectangle<float>(d.w, 15.0f).withCentre({cx, cy - gm.size * 0.5f - 9.0f});
        g.drawFittedText(lb, lr.toNearestInt(), Justification::centred, 1, 0.85f);
    }
    /* the groups' names */
    g.setFont(rvui::font(Face::label, 12.0f));
    g.setColour(st.legend.withAlpha(0.75f));
    auto group = [&](float x0, float x1, float y, const char *n) {
        float tw = rvui::textWidth(g.getCurrentFont(), n);
        const auto &sp = SPREAD[m];                  /* (moved with the controls) */
        x0 = sp.X(x0), x1 = sp.X(x1);
        float cx = r.getX() + (x0 + x1) * 0.5f, yy = r.getY() + y;
        g.drawText(n, Rectangle<float>(tw + 4.0f, 14.0f).withCentre({cx, yy}), Justification::centred);
        g.drawHorizontalLine((int)yy, r.getX() + x0, cx - tw * 0.5f - 6.0f);
        g.drawHorizontalLine((int)yy, cx + tw * 0.5f + 6.0f, r.getX() + x1);
    };
    for (size_t gi = 0; gi < sizeof GROUPS / sizeof GROUPS[0]; gi++)
        if (GROUPS[gi].mod == m)
            group(GROUPS[gi].x0, GROUPS[gi].x1, GROUP_Y[gi], GROUPS[gi].name);
}

void Fr4nkyPanel::paintBackground(Graphics &g, float sc)
{
    const auto face = Rectangle<float>(0, 0, (float)W, (float)H);
    /* the chassis: gunmetal, decades in the lab */
    g.setOpacity(1.0f);
    bgScale = sc;
    g.drawImage(materialOf(-2, dart::PCB, sc, 1.2f), face, RectanglePlacement::stretchToFit);
    /* the header: the picture's own (name, presets' bezel, the meter, the grille) */
    g.drawImage(materialOf(-1, dart::LAB, sc, 1.1f), Rectangle<float>(12.0f, 8.0f, (float)W - 24.0f, 68.0f), RectanglePlacement::stretchToFit);
    /* the voices' lamps beside the presets, the header's right: the lab's own small print */
    g.setFont(rvui::font(Face::label, 11.0f));
    g.setColour(Colour(0xffd9dccb).withAlpha(0.55f));

    /* the light under the parts: each one a board set into the chassis, its donor's colour leaking out evenly all
     * round it (drawn first, so no part's glow lies over its neighbour) */
    for (int m = 0; m < NMODULE; m++) {
        if (isEmpty(m))
            continue;
        const auto st = styleOf(m);
        if (!st.glow)
            continue;
        const auto r = moduleRect(m).toNearestInt();
        DropShadow(st.accent.withAlpha(0.35f), 9, {}).drawForRectangle(g, r);
    }
    /* the parts */
    for (int m = 0; m < NMODULE; m++)
        drawModule(g, m, sc);
    /* the sutures between them: the picture's own; between the effects (their order can change) each seam is one of
     * the picture's effect seams, cut from it and set where the gap is now */
    {
        static const float GAP[NFXORDER] = {165.0f, 415.0f, 595.0f, 865.0f, 1115.0f, 1375.0f};
        int ord[NFXORDER];                           /* (the effects in their order, MASTER after them) */
        fxOrder((int)proc.value(FX_ORDER), ord);
        const auto &ch = materialOf(-2, dart::PCB, sc, 1.2f);
        const float k2 = (float)ch.getWidth() / (float)W;
        for (int k = 0; k < NFXORDER; k++) {
            auto ra = moduleRect(M_DS + ord[k]), rb = moduleRect(k + 1 < NFXORDER ? M_DS + ord[k + 1] : M_MS);
            const float x = (ra.getRight() + rb.getX()) * 0.5f;
            if (std::abs(x - GAP[k]) < 0.5f)
                continue;
            const float hw = 8.0f, y0 = ra.getY() - 4.0f, hh = ra.getHeight() + 8.0f;
            g.setOpacity(1.0f);
            g.drawImage(ch, roundToInt(x - hw), roundToInt(y0), roundToInt(hw * 2), roundToInt(hh), roundToInt((GAP[k] - hw) * k2),
                        roundToInt(y0 * k2), roundToInt(hw * 2 * k2), roundToInt(hh * k2));
        }
    }
    /* the lab's scars: welds, a patch, warning stickers, parts broken off at a corner, old cobwebs */
    {
        auto R = [this](int m) { return moduleRect(m); };
        juce::ignoreUnused(R);                       /* (the picture has its own: welds, a broken corner, a patch) */
    }
    /* the maker's tag, bottom right */
    rvui::drawTag(g, Rectangle<float>((float)W - 100.0f, (float)H - 19.0f, 80.0f, 18.0f));
    /* the lamp: its fall-off, a few years of use (between the controls, never on them), its broken reflection */
    std::vector<Rectangle<float>> keepOut;
    for (auto *c : getChildren())
        if (c->isVisible() && dynamic_cast<SparkLayer *>(c) == nullptr)
            keepOut.push_back(c->getBounds().toFloat().expanded(4.0f));
    rvart::lampFalloff(g, face);
    rvart::wear(g, face, 1.0f / sc, {moduleRect(M_FLT).getTopLeft() + Point<float>(120, 196), moduleRect(M_OSC).getTopLeft() + Point<float>(80, 108)}, keepOut);
    {   /* the lab lamp in the metal (made once per size, drawn under the controls) */
        const float d = jmin(sc, 1.5f);
        const int lw = jmax(1, (int)(face.getWidth() * d)), lh = jmax(1, (int)(face.getHeight() * d));
        if (lampLayer.getWidth() != lw || lampLayer.getHeight() != lh)
            lampLayer = labLampLayer(lw, lh, d);
        g.drawImage(lampLayer, face, RectanglePlacement::stretchToFit);
    }
    /* the knobs and buttons, rendered with their shadows (each a little different); their lines and lights drawn by
     * themselves on top */
    int ks = 1;
    for (auto *c : getChildren()) {
        if (!c->isVisible())
            continue;
        auto bb = c->getBounds().toFloat();
        if (auto *kn = dynamic_cast<Knob *>(c)) {
            auto st = styleOf(kn->def.mod);
            /* the scale: its ticks round the knob, in the donor's legend colour */
            g.setColour(st.legend.withAlpha(st.art == dart::FK ? 0.0f : 0.55f));   /* (FIKH-ST's LED ring is its scale) */
            const float rr = bb.getWidth() * 0.5f;
            for (int t = 0; t <= 10; t++) {
                float a = -2.4f + 4.8f * (float)t / 10.0f;
                Point<float> c0 = bb.getCentre() + Point<float>(std::sin(a), -std::cos(a)) * (rr * 0.88f),
                             c1 = bb.getCentre() + Point<float>(std::sin(a), -std::cos(a)) * (rr * (t % 5 == 0 ? 1.0f : 0.96f));
                g.drawLine({c0, c1}, t % 5 == 0 ? 1.3f : 0.8f);
            }
            {                                        /* dust gathered round its foot on the panel */
                Random dr(ks * 71 + 9);
                const auto cc = bb.getCentre();
                for (int k = 0; k < 14; k++) {
                    const float an = dr.nextFloat() * 6.2832f, rad = rr * (0.86f + 0.2f * dr.nextFloat());
                    g.setColour(Colour(0xffc9c2b0).withAlpha(0.08f + 0.14f * dr.nextFloat()));
                    const float sz = 0.8f + dr.nextFloat() * 1.4f;
                    g.fillEllipse(Rectangle<float>(sz, sz).withCentre(cc + Point<float>(std::cos(an), std::sin(an)) * rad));
                }
            }
            if (!dart::hasKnobs(st.art))
                rvart::knobBody(g, Knob::capOf(bb), ks, st.knob);
            ks++;
        } else if (auto *bt = dynamic_cast<Btn *>(c)) {
            rvart::buttonBody(g, bb.withTrimmedTop(BTN_TOP).reduced(2.0f, 0.0f), 1, false, ks++);
            ignoreUnused(bt);
        }
    }
}

void Fr4nkyPanel::paint(Graphics &g)
{
    float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
    float full = sharp.full(sc);
    if (sharp.remake(background, backgroundScale, full)) {
        backgroundScale = full;
        background = Image(Image::RGB, jmax(1, (int)std::ceil(W * full)), jmax(1, (int)std::ceil(H * full)), true);
        Graphics bg(background);
        bg.addTransform(AffineTransform::scale(full));
        paintBackground(bg, full);
    }
    g.drawImage(background, getLocalBounds().toFloat(), RectanglePlacement::stretchToFit);
    sharp.draw(g, sc, backgroundScale, [this](Graphics &zg, float d) { paintBackground(zg, d); });
}

std::vector<szoom::Section> Fr4nkyPanel::zoomSections()
{
    return szoom::collect([this](Graphics &g) { paintBackground(g, 1.0f); });
}

namespace
{
/* the manual's words for a control: its part's name in front (the manual's sections), the envelopes by their own name */
String tipKey(const Fr4nkyPanel &pn, const CDef &d)
{
    static const char *const TAG[Fr4nkyPanel::NMODULE] = {"OSC", "POLY MOD", "FILTER", "", "LFO", "MOD", "GLOBAL", "DIST", "CHORUS",
                                                        "LO-FI", "DELAY", "REVERB", "FX", "MASTER", "DRONE", "PLATES"};
    if (d.mod == Fr4nkyPanel::M_ENV)
        return String(info(d.param).name);   /* ("Filter Env Attack", "Amp Env Release") */
    String l = d.param == O_CHAR ? String("CHARACTER") : d.param == O_WAVE_A ? String("WAVE A") : d.param == O_WAVE_B ? String("WAVE B")
                                                                                                          : labelOf(pn, d);
    if (l.isEmpty())
        l = info(d.param).name;
    const String tag = TAG[jlimit(0, Fr4nkyPanel::NMODULE - 1, d.mod)];
    if (l.startsWithIgnoreCase(tag) || l.startsWithIgnoreCase("SOLARIUM"))   /* ("Mod 1 Source", "Reverb Era": named already) */
        return l;
    return tag + " " + l;
}
} // namespace

/* ======================================================================================= the editor === */
/* the ? button: in the header between the lab's name and the lightning (fractions of the window) */
static constexpr float HELP_X = 547.0f / Fr4nkyPanel::W, HELP_Y = 42.0f / Fr4nkyPanel::H, HELP_D = 24.0f / Fr4nkyPanel::W;
Fr4nkyEditor::Fr4nkyEditor(Fr4nkyProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    addAndMakeVisible(panel);
    panel.setBounds(0, 0, Fr4nkyPanel::W, Fr4nkyPanel::H);
    zoom.setSections(panel.zoomSections());
    const double W = Fr4nkyPanel::W, H = Fr4nkyPanel::H;
    auto area = Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = Desktop::getInstance().getDisplays().getPrimaryDisplay())
        area = d->userArea;
    /* the first time: as large as the screen allows (90 % of its width, 85 % of its height); after that, its size */
    const double screenMax = jmin(area.getWidth() / W, area.getHeight() / H) * 0.98;
    double fit = jmin(1.0, area.getWidth() * 0.7 / W, area.getHeight() * 0.7 / H);
    fit = jmax(0.4, fit);
    const double keptScale = (double)proc.uiScale.load();
    const bool keptSet = proc.uiScaleSet;
    setResizable(true, true);
    setResizeLimits((int)(W * 0.4), (int)(H * 0.4), (int)(W * jmax(0.5, screenMax)), (int)(H * jmax(0.5, screenMax)));
    getConstrainer()->setFixedAspectRatio(W / H);
    double s = keptSet ? keptScale : winsize::last("FR4NKY", fit);
    s = jlimit(0.4, jmax(0.4, screenMax), s);
    sized = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    help.withManual(kManual, "FR4NKY");
    help.onCode = [this] {
        auto *w = new AlertWindow("ENTER CODE", {}, MessageBoxIconType::NoIcon, this);
        w->addTextEditor("code", {});
        w->addButton("OK", 1, KeyPress(KeyPress::returnKey));
        w->addButton("Cancel", 0, KeyPress(KeyPress::escapeKey));
        Component::SafePointer<Fr4nkyEditor> self(this);
        w->enterModalState(true, ModalCallbackFunction::create([self, w](int r) {
                               if (r == 1 && self != nullptr)
                                   self->panel.cheat(w->getTextEditorContents("code"));
                           }),
                           true);
    };
    addAndMakeVisible(help);
    help.kofiNear(-1.87f, 0.0f);   /* Ko-fi centred between the subtitle and the ? */
    help.place(HELP_X, HELP_Y, HELP_D);
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        swtd::Found f;
        const CDef *d = nullptr;
        if (auto *k = dynamic_cast<Knob *>(&c)) d = &k->def;
        else if (auto *b = dynamic_cast<Btn *>(&c)) d = &b->def;
        else if (auto *s = dynamic_cast<Sel *>(&c)) d = &s->def;
        else if (auto *r = dynamic_cast<Readout *>(&c)) d = &r->def;
        if (d != nullptr) {
            f.param = proc.param(d->param);
            f.label = tipKey(panel, *d);
        } else if (dynamic_cast<SlotPlate *>(&c) != nullptr) {
            f.label = "FROM";
        } else if (dynamic_cast<TouchPlates *>(&c) != nullptr)
            f.label = "TOUCH PLATES";
        else if (auto *bar = dynamic_cast<PresetBar *>(&c)) {
            const auto q = pt.toFloat();
            f.label = bar->shareBox().contains(q) ? "SHARE" : bar->saveBox().contains(q) ? "SAVE" : bar->communityBox().contains(q) ? "COMMUNITY" : String();
        }
        return f;
    });
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on, HiDPI included */
}


Fr4nkyEditor::~Fr4nkyEditor() = default;

/* COMMUNITY: the players' presets from Discord over the whole window (SwtdCommunity.h) */
void Fr4nkyEditor::openCommunity()
{
    swtd::community::Config c;
    c.slug = c.name = "FR4NKY";
    c.ext = "fr4nky";
    c.accent = Colour(0xff9dff6a);
    c.audition = [this](const String &xml, const String &name) { return proc.audition(xml, name); };
    c.restore = [this] { proc.endTrial(false); };
    c.keep = [this] { proc.endTrial(true); };
    c.share = [this] {
        for (auto &o : panel.owned)
            if (auto *bar = dynamic_cast<PresetBar *>(o.get()))
                bar->share();
    };
    community = std::make_unique<swtd::community::Browser>(c, proc.community);
    Component::SafePointer<Fr4nkyEditor> self(this);
    community->onClose = [self] {
        if (self != nullptr)
            MessageManager::callAsync([self] { if (self != nullptr) self->community.reset(); });
    };
    addAndMakeVisible(*community);
    community->setBounds(getLocalBounds());
    community->setWantsKeyboardFocus(true);
    community->grabKeyboardFocus();
}

void Fr4nkyEditor::resized()
{
    float s = (float)getWidth() / (float)Fr4nkyPanel::W;
    zoom.resized();
    if (community != nullptr)
        community->setBounds(getLocalBounds());
    help.place(HELP_X, HELP_Y, HELP_D);
    if (!sized)
        return;
    proc.uiScale = s;
    proc.uiScaleSet = true;
    winsize::remember("FR4NKY", (double)s);
}

/* the codes, typed in the ? menu (as in the old fighting games: nowhere written down, passed on) */
void Fr4nkyPanel::cheat(const String &typed)
{
    /* (kept as fingerprints, not as words: the source is public, the codes are passed on by word of mouth) */
    const auto code = typed.toUpperCase().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789").hashCode64();
    auto *b = dynamic_cast<UnlockBanner *>(banner);
    if (b == nullptr)
        return;
    juce::SharedResourcePointer<fk::Loot> loot;
    if (code == 69699310048160LL) {   /* every part and every preset (the secret one stays secret) */
        loot->unlockAll();
        b->show("ALL PARTS + PRESETS", {}, "KOMBAT KODE", "every part in its menu, every monster in the presets");
    } else if (code == 7574835965962406LL) {   /* a random monster from the parts you have */
        Random r;
        for (int p = 0; p < NP; p++) {
            const auto &i = info(p);
            const String id(i.id);
            if (id.endsWith("_src") && !(id.length() == 6 && id[0] == 'm' && CharacterFunctions::isDigit(id[1]))) {   /* (the slots, not the mod matrix) */
                Array<int> open;
                for (int c = (int)i.lo; c <= (int)i.hi; c++)
                    if (!loot->locked(p, c))
                        open.add(c);
                if (open.size() > 1 && open[0] == 0 && r.nextFloat() < 0.7f)
                    open.remove(0);   /* (mostly a part in every slot, now and then one left empty) */
                if (!open.isEmpty())
                    proc.setValue(p, (float)open[r.nextInt(open.size())]);
            } else if (i.kind == K_KNOB && (id.startsWith("o_") || id.startsWith("f_") || id.startsWith("fe_") || id.startsWith("ae_") ||
                                            id.startsWith("l_") || id.startsWith("l2_") || id.startsWith("pm_"))) {
                proc.setValue(p, i.lo + (i.hi - i.lo) * (0.15f + 0.7f * r.nextFloat()));   /* (never the far ends) */
            } else if (id.endsWith("_mix"))
                proc.setValue(p, i.lo + (i.hi - i.lo) * 0.45f * r.nextFloat());
        }
        b->show("FINISH HIM!", {}, "FR4NKY", "a random monster - SAVE it if it's a keeper");
    } else if (code == 7916634944355609LL) {   /* the secret part: THE BRIDE, in the DRONE slot */
        loot->unlockSecret();
        proc.setValue(DR_SRC, (float)DR_BRIDE);
        b->show("THE BRIDE", {}, "SECRET PART", "DROHNE and COLLAPSE in one - in the DRONE slot now");
    } else if (code == 891137038584LL)
        b->show("TOASTY!", {}, "???", " ");
    else
        b->show("NOTHING HAPPENS", {}, "FR4NKY", "that is not a code");
}
