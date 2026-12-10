/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "PluginEditor.h"
#include "WindowSize.h"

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
        if (auto *ed = c.findParentComponentOfClass<AudioProcessorEditor>())
            if (auto *ctx = ed->getHostContext())
                if (auto menu = ctx->getContextMenuForParameter(p))
                    menu->showNativeMenu(ed->getMouseXYRelative());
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

const CDef CTRL[] = {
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
    {F_TYPE, Panel::M_FLT, 120, 76, 28, CK_SEL, "TYPE", 150},
    {F_CUT, Panel::M_FLT, 120, 196, 92, CK_KNOB, "CUTOFF"},
    {F_RES, Panel::M_FLT, 260, 186, 66, CK_KNOB, "RESONANCE"},
    {F_ENV, Panel::M_FLT, 380, 186, 66, CK_KNOB, "ENV AMOUNT", 0, true},
    {F_KEY, Panel::M_FLT, 495, 186, 56, CK_KNOB, "KEY TRACK"},
    {F_VEL, Panel::M_FLT, 600, 186, 56, CK_KNOB, "VELOCITY"},
    {F_DRIVE, Panel::M_FLT, 260, 288, 52, CK_KNOB, "DRIVE"},
    {F_POST, Panel::M_FLT, 380, 288, 52, CK_KNOB, "POST DRIVE"},
    {F_SPREAD, Panel::M_FLT, 495, 288, 52, CK_KNOB, "STEREO", 0, true},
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
    {L_RATE, Panel::M_LFO, 55, 100, 54, CK_KNOB, "RATE"},
    {L_SHAPE, Panel::M_LFO, 145, 88, 24, CK_SEL, "SHAPE", 94},
    {L_PITCH, Panel::M_LFO, 40, 172, 38, CK_KNOB, "PITCH"},
    {L_FILT, Panel::M_LFO, 100, 172, 38, CK_KNOB, "FILTER"},
    {L_WAVE, Panel::M_LFO, 160, 172, 38, CK_KNOB, "WAVE"},
    /* F1VE's MOD */
    {L2_RATE, Panel::M_MOD, 52, 96, 50, CK_KNOB, "LFO 2 RATE"},
    {L2_SHAPE, Panel::M_MOD, 52, 172, 22, CK_SEL, "LFO 2", 84},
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
    {G_VOLUME, Panel::M_GLB, 58, 100, 62, CK_KNOB, "VOLUME"},
    {G_GLIDE, Panel::M_GLB, 148, 100, 48, CK_KNOB, "GLIDE"},
    {G_VINTAGE, Panel::M_GLB, 222, 100, 48, CK_KNOB, "VINTAGE"},
    {G_VOICES, Panel::M_GLB, 44, 176, 22, CK_SEL, "VOICES", 56},
    {G_UNISON, Panel::M_GLB, 106, 172, 26, CK_BTN, "UNISON"},
    {G_DETUNE, Panel::M_GLB, 160, 172, 36, CK_KNOB, "DETUNE"},
    {G_BEND, Panel::M_GLB, 210, 172, 36, CK_KNOB, "BEND"},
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
};
constexpr int NCTRL = (int)(sizeof CTRL / sizeof CTRL[0]);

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
    if (c.param == RV_MORPH) {
        int rv = (int)pn.proc.value(RV_SRC);
        return rv == 1 ? "SIZE" : rv == 2 ? "BRIGHT" : "MORPH";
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
    static Rectangle<float> capOf(Rectangle<float> r)
    {
        float s = jmin(r.getWidth(), r.getHeight()) * 0.8f;
        return r.withSizeKeepingCentre(s, s);
    }
    void paint(Graphics &g) override
    {
        rvart::knobPointer(g, capOf(getLocalBounds().toFloat()), jlimit(0.0f, 1.0f, shown), 2.4f / MathConstants<float>::pi,
                           pn.styleOf(def.mod).knob, 1 + getX() * 7 + getY() * 131);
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
        param()->beginChangeGesture();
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
        param()->endChangeGesture();
    }
    void mouseDoubleClick(const MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        param()->beginChangeGesture();
        param()->setValueNotifyingHost(param()->getDefaultValue());
        param()->endChangeGesture();
    }
    void mouseWheelMove(const MouseEvent &, const MouseWheelDetails &w) override
    {
        if (w.deltaY == 0.0f)
            return;
        float step = dynamic_cast<AudioParameterInt *>(param()) ? param()->convertTo0to1(param()->convertFrom0to1(param()->getValue()) + (w.deltaY > 0 ? 1.0f : -1.0f)) - param()->getValue() : (w.deltaY > 0 ? 0.01f : -0.01f);
        param()->beginChangeGesture();
        param()->setValueNotifyingHost(jlimit(0.0f, 1.0f, param()->getValue() + step));
        param()->endChangeGesture();
        pn.touch(def.param, getBounds());
    }

    Panel &pn;
    const CDef &def;

private:
    float shown = -1.0f, startY = 0.0f, startV = 0.0f;
    bool right = false;
};

/* ------------------------------------------------------------------- a button --- */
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
            g.fillRoundedRectangle(b.withTrimmedTop(9.0f).reduced(2.0f), 3.0f);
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
        if (auto *c = dynamic_cast<AudioParameterChoice *>(pn.proc.param(def.param)))
            return c->getCurrentChoiceName();
        return String((int)v);
    }
    void paint(Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        auto st = pn.styleOf(def.mod);
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(b, 3.5f);
        g.setGradientFill(ColourGradient(st.glass.darker(0.6f), 0, b.getY(), st.glass.darker(0.9f), 0, b.getBottom(), false));
        g.fillRoundedRectangle(b.reduced(1.5f), 2.5f);
        g.setColour(Colours::white.withAlpha(0.06f));
        g.fillRoundedRectangle(b.reduced(2.0f).withHeight(b.getHeight() * 0.42f), 2.0f);
        g.setColour(st.accent);
        g.setFont(rvui::font(Face::mono, jmin(14.5f, b.getHeight() * 0.62f)));
        g.drawFittedText(text(), getLocalBounds().reduced(7, 0).withTrimmedRight(8), Justification::centredLeft, 1, 0.8f);
        Path tri;   /* (it opens a list) */
        float cx = b.getRight() - 9.0f, cy = b.getCentreY();
        tri.addTriangle(cx - 3.5f, cy - 2.0f, cx + 3.5f, cy - 2.0f, cx, cy + 2.5f);
        g.setColour(st.accent.withAlpha(0.7f));
        g.fillPath(tri);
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
        for (int k = 0; k < n; k++) {
            int v = (int)i.lo + k;
            String name;
            if (def.param == F_TYPE)
                name = filterTypeName(fltSrc((int)pn.proc.value(FLT_SRC)), k);
            else if (def.param == O_OCT)
                name = (v > 0 ? "+" : "") + String(v);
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
        int v = jlimit((int)i.lo, hi, (int)pn.proc.value(def.param) + (w.deltaY > 0 ? 1 : w.deltaY < 0 ? -1 : 0));
        pn.proc.setValue(def.param, (float)v);
    }
    Panel &pn;
    const CDef &def;

private:
    String shown;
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
            waveText(src, pn.proc.value(def.param), b, 64);
        return b;
    }
    void paint(Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        auto st = pn.styleOf(def.mod);
        g.setColour(Colours::black.withAlpha(0.5f));
        g.fillRoundedRectangle(b, 3.0f);
        g.setColour(st.glass.darker(0.85f));
        g.fillRoundedRectangle(b.reduced(1.5f), 2.0f);
        g.setColour(st.accent);
        g.setFont(rvui::font(Face::mono, 13.0f));
        g.drawFittedText(text(), getLocalBounds().reduced(4, 0), Justification::centred, 1, 0.75f);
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
    SlotPlate(Panel &p, int m) : pn(p), mod(m)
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
        for (int k = 0; k < c->choices.size(); k++)
            m.addItem(k + 1, c->choices[k], true, k == c->getIndex());
        SafePointer<SlotPlate> self(this);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [self, sp](int r) {
            if (self != nullptr && r > 0)
                self->pn.proc.setValue(sp, (float)(r - 1));
        });
    }

private:
    Panel &pn;
    int mod;
    bool over = false;
};

/* ------------------------------------------- the preset bar: back, next, the name (a list), SAVE --- */
class PresetBar : public Component, public Panel::Live
{
public:
    explicit PresetBar(Panel &p) : pn(p) {}
    Rectangle<float> prevBox() const { return {0, 0, 34, (float)getHeight()}; }
    Rectangle<float> nextBox() const { return {36, 0, 34, (float)getHeight()}; }
    Rectangle<float> saveBox() const { return {(float)getWidth() - 70, 0, 70, (float)getHeight()}; }
    Rectangle<float> nameBox() const { return {74, 0, (float)getWidth() - 148, (float)getHeight()}; }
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
        for (auto r : {prevBox(), nextBox(), saveBox()})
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
        else
            list();
    }

private:
    void list()
    {
        PopupMenu m, f, u;
        m.setLookAndFeel(&getLookAndFeel());
        for (int i = 0; i < presetCount(); i++)
            f.addItem(1 + i, preset(i).name);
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
        {870, 654, 240, 266}, {1120, 654, 250, 266}, {1380, 654, 240, 266}};
    return {R[m][0], R[m][1], R[m][2], R[m][3]};
}

int Fr4nkyPanel::slotParam(int m) const
{
    static const int S[NMODULE] = {OSC_SRC, PM_SRC, FLT_SRC, -1, -1, MOD_SRC, -1, DS_SRC, CH_SRC, LF_SRC, DL_SRC, RV_SRC, SX_SRC, MS_SRC};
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
                                           "DIST", "CHORUS", "LO-FI", "DELAY", "REVERB", "FX", "MASTER"};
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
    auto mk = [](uint32_t top, uint32_t bottom, uint32_t legend, uint32_t accent, uint32_t glass, rvart::Tone k, int mat,
                 const char *donor) {
        Style s;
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
        case S_P6: return mk(steelT, steelB, legend, 0xffff7a2a, glass, rvart::BLACK, 1, "PROBLEM 6");
        case S_TG: return mk(steelT, steelB, legend, 0xffffa526, glass, rvart::BLACK, 1, "TREEGONE");
        case S_PP: return mk(steelT, steelB, legend, 0xff4fc3ff, glass, rvart::BLACK, 1, "PIPAPO");
        case S_K37: return mk(steelT, steelB, legend, 0xffffb54a, glass, rvart::BLACK, 1, "KONSEQUENT 73");
        case S_DU: return mk(steelT, steelB, legend, 0xff5fffe6, glass, rvart::BLACK, 1, "DURST");
        case S_SC: return mk(steelT, steelB, legend, 0xff59a8ff, glass, rvart::BLACK, 1, "SCH1T");
        case S_SOL: return mk(0xffc9c4b8, 0xffaaa598, 0xff23211e, 0xffff9a2e, glass, rvart::BLACK, 2, "SOLARIUM-23A");
        case S_F5: return mk(steelT, steelB, legend, 0xffff4b3a, glass, rvart::BLACK, 1, "F1VE");
        default: return mk(steelT, steelB, legend, 0xff58c8ff, glass, rvart::BLACK, 1, "ARIA");
        }
    };
    auto lab = mk(steelT, steelB, legend, 0xff9dff6a, glass, rvart::BLACK, 1, "FR4NKY LAB");
    lab.glow = false;
    switch (m) {
    case M_OSC: return donor(oscSrc((int)proc.value(OSC_SRC)));
    case M_FLT: return donor(fltSrc((int)proc.value(FLT_SRC)));
    case M_PM: return donor(S_P6);
    case M_MOD: return donor(S_F5);
    case M_LF: return donor(S_PP).withDonor("F1VE", 0xff4fc3ff);
    case M_CH: return donor(S_PP);
    case M_DL: return donor(S_AR);
    case M_SX: return donor(S_SOL);
    case M_DS: return mk(0xff4a4c50, 0xff393b3f, legend, 0xffff8a1f, glass, rvart::BLACK, 1, "DRUMFRUIT");
    case M_MS: return mk(steelT, steelB, legend, 0xff4fb0ff, glass, rvart::BLACK, 1, "HEXENKESSEL");
    case M_RV: {
        int rv = (int)proc.value(RV_SRC);
        if (rv == 1)
            return donor(S_PP);
        if (rv == 2)
            return donor(S_F5);
        auto t = mk(steelT, steelB, legend, 0xff6fa8ff, glass, rvart::BLACK, 1, "TIMEZONE");
        t.glow = false;
        return t;
    }
    default: return lab;
    }
}

/* ======================================================================================= the panel === */
Fr4nkyPanel::Fr4nkyPanel(Fr4nkyProcessor &p) : proc(p)
{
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

void Fr4nkyPanel::layoutControls()
{
    for (int i = 0; i < NCTRL; i++) {
        const auto &d = CTRL[i];
        auto mr = moduleRect(d.mod);
        float cx = mr.getX() + d.x, cy = mr.getY() + d.y;
        std::unique_ptr<Component> c;
        Rectangle<float> b;
        switch (d.kind) {
        case CK_KNOB: c = std::make_unique<Knob>(*this, d); b = Rectangle<float>(d.size, d.size).withCentre({cx, cy}); break;
        case CK_BTN: c = std::make_unique<Btn>(*this, d); b = Rectangle<float>(d.size * 1.5f, d.size).withCentre({cx, cy}); break;
        case CK_SEL: c = std::make_unique<Sel>(*this, d); b = Rectangle<float>(d.w, d.size).withCentre({cx, cy}); break;
        default: c = std::make_unique<Readout>(*this, d); b = Rectangle<float>(d.w, d.size).withCentre({cx, cy}); break;
        }
        c->setBounds(b.toNearestInt());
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
    auto bar = std::make_unique<PresetBar>(*this);
    bar->setBounds(650, 20, 480, 44);
    live.push_back(bar.get());
    addAndMakeVisible(*bar);
    owned.push_back(std::move(bar));
}

void Fr4nkyPanel::timerCallback()
{
    /* a slot's donor changed (or a choice the drawing follows): the panel drawn again, the controls the part doesn't
     * have hidden */
    static const int WATCH[] = {OSC_SRC, FLT_SRC, PM_SRC, MOD_SRC, DS_SRC, CH_SRC, LF_SRC, DL_SRC, RV_SRC, SX_SRC, MS_SRC, SX_L};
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
            bool vis = !isEmpty(d->mod);
            if (d->param == F_POST)
                vis = vis && fsrc == S_PP;
            if (d->param == F_SPREAD)
                vis = vis && fsrc == S_AR;
            if (d->param == RV_ERA)
                vis = vis && (int)proc.value(RV_SRC) == 3;
            c->setVisible(vis);
            c->repaint();
        }
        redrawPanel();
    }
    for (auto *l : live)
        l->poll();
    if (shownParam >= 0 && Time::getMillisecondCounterHiRes() - shownAt > 1400.0) {
        shownParam = -1;
        repaint();
    }
}

void Fr4nkyPanel::touch(int p, Rectangle<int> at)
{
    shownParam = p;
    shownAt = Time::getMillisecondCounterHiRes();
    shownNear = at;
    repaint(at.expanded(90, 40));
}

juce::String Fr4nkyPanel::valueText(int p) const
{
    const float v = proc.value(p);
    char b[64];
    const int osrc = oscSrc((int)proc.value(OSC_SRC));
    if (p == O_WAVE_A || p == O_WAVE_B) {
        waveText(osrc, v, b, 64);
        return b;
    }
    if (p == O_CHAR) {
        charText(osrc, v, b, 64);
        return b;
    }
    const auto &i = info(p);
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

void Fr4nkyPanel::paintOverChildren(Graphics &g)
{
    if (shownParam < 0)
        return;
    String t = String(info(shownParam).name).toUpperCase() + "  " + valueText(shownParam);
    auto f = rvui::font(Face::label, 14.0f);
    float w = rvui::textWidth(f, t) + 20.0f;
    auto r = Rectangle<float>(w, 24.0f).withCentre({(float)shownNear.getCentreX(), (float)shownNear.getY() - 16.0f});
    r = r.withX(jlimit(4.0f, (float)W - w - 4.0f, r.getX())).withY(jmax(4.0f, r.getY()));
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
    Random rnd(seed);
    const float len = a.getDistanceFrom(b);
    const auto dir = (b - a) / jmax(1.0f, len);
    const Point<float> nrm(-dir.y, dir.x);
    g.setColour(Colour(0xff060607).withAlpha(0.9f));
    g.drawLine({a, b}, 3.0f);
    for (float t = 6.0f; t < len - 4.0f; t += 11.0f + rnd.nextFloat() * 1.2f) {
        auto c = a + dir * t;
        float half = 6.5f + rnd.nextFloat() * 0.8f, tilt = (rnd.nextFloat() - 0.5f) * 0.12f;
        auto d = nrm * half + dir * tilt * half;
        /* its holes, its shadow, the bent wire */
        g.setColour(Colours::black.withAlpha(0.8f));
        g.fillEllipse(Rectangle<float>(2.6f, 2.6f).withCentre(c - d));
        g.fillEllipse(Rectangle<float>(2.6f, 2.6f).withCentre(c + d));
        g.setColour(Colours::black.withAlpha(0.55f));
        g.drawLine({c - d + Point<float>(0.6f, 1.3f), c + d + Point<float>(0.6f, 1.3f)}, 2.6f);
        float lum = 0.75f + 0.25f * rnd.nextFloat();
        g.setGradientFill(ColourGradient(Colour(0xffb9bec4).withMultipliedBrightness(lum), (c - d).x, (c - d).y - 1.0f,
                                         Colour(0xff4c5156), (c - d).x, (c - d).y + 2.0f, false));
        g.drawLine({c - d, c + d}, 2.0f);
        g.setColour(Colours::white.withAlpha(0.25f * lum));
        g.drawLine({c - d * 0.6f - Point<float>(0, 0.6f), c + d * 0.2f - Point<float>(0, 0.6f)}, 0.6f);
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
    if (empty) {
        /* an empty slot: a hole in the chassis, its wires hanging loose */
        g.setGradientFill(ColourGradient(Colour(0xff050506), r.getCentreX(), r.getCentreY(), Colour(0xff17191b), r.getX(), r.getY(), true));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(Colours::black);
        g.drawRoundedRectangle(r.reduced(1.0f), 6.0f, 2.0f);
        static const uint32_t WIRE[] = {0xff8c1d18, 0xff1d4f8c, 0xffc9a227, 0xff2e7d32};
        for (int w = 0; w < 4; w++) {
            Path p;
            float x0 = r.getX() + 18.0f + w * 12.0f, y0 = r.getY() + 30.0f;
            p.startNewSubPath(x0, y0);
            p.cubicTo(x0 + 30.0f, r.getCentreY() + 40.0f + w * 6.0f, r.getRight() - 60.0f - w * 9.0f, r.getBottom() - 10.0f,
                      r.getRight() - 30.0f - w * 8.0f, r.getBottom() - 30.0f - w * 10.0f);
            g.setColour(Colours::black.withAlpha(0.6f));
            g.strokePath(p, PathStrokeType(3.6f), AffineTransform::translation(1.5f, 2.0f));
            g.setColour(Colour(WIRE[w]).withMultipliedBrightness(0.55f));
            g.strokePath(p, PathStrokeType(2.6f));
            g.setColour(Colour(0xffc08040));
            g.fillEllipse(Rectangle<float>(4.0f, 4.0f).withCentre(p.getPointAlongPath(p.getLength())));
        }
        g.setColour(Colour(0xffd9dccb).withAlpha(0.42f));
        g.setFont(rvui::font(Face::title, 15.0f));
        g.drawText("EMPTY SLOT", r.withTrimmedTop(40.0f).withHeight(24.0f).translated(0, r.getHeight() * 0.28f), Justification::centred);
        g.setFont(rvui::font(Face::label, 12.0f));
        g.drawText("click the plate to fit a part", r.withTrimmedTop(64.0f).withHeight(18.0f).translated(0, r.getHeight() * 0.28f),
                   Justification::centred);
    } else {
        g.setGradientFill(ColourGradient(st.top, r.getX(), r.getY(), st.bottom, r.getX() + r.getWidth() * 0.3f, r.getBottom(), false));
        g.fillRoundedRectangle(r, 6.0f);
        /* its material */
        Graphics::ScopedSaveState ss(g);
        Path clip;
        clip.addRoundedRectangle(r, 6.0f);
        g.reduceClipRegion(clip);
        if (st.material == 1) {                      /* brushed: fine horizontal lines, each its own */
            for (float y = r.getY(); y < r.getBottom(); y += 1.5f) {
                g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.012f + 0.02f * rnd.nextFloat()));
                g.drawHorizontalLine((int)y, r.getX(), r.getRight());
            }
        } else if (st.material == 2) {               /* enamel: a faint orange peel */
            for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 90.0f); i++) {
                float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
                g.setColour((rnd.nextBool() ? Colours::white : Colour(0xff6b5a3a)).withAlpha(0.05f * rnd.nextFloat()));
                g.fillEllipse(x, y, 2.2f, 2.2f);
            }
        } else {                                     /* paint: a fine stipple */
            for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 60.0f); i++) {
                float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
                g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.03f * rnd.nextFloat()));
                g.fillRect(x, y, 1.0f, 1.0f);
            }
        }
        if (st.material == 3) {                      /* wood: a walnut cheek on its left, as the donor's case */
            auto wood = r.withWidth(16.0f);
            rvui::drawWood(g, wood, m * 13 + 5);
            g.setColour(Colours::black.withAlpha(0.45f));
            g.drawVerticalLine((int)wood.getRight(), wood.getY(), wood.getBottom());
        }
        /* its donor's colour: a soft glow along its two edges, as from a strip of light behind the plate */
        if (st.glow) {
            for (int side = 0; side < 2; side++) {
                float x = side == 0 ? r.getX() : r.getRight();
                float dir = side == 0 ? 1.0f : -1.0f;
                g.setGradientFill(ColourGradient(st.accent.withAlpha(0.32f), x, 0, st.accent.withAlpha(0.0f), x + dir * 16.0f, 0, false));
                g.fillRect(side == 0 ? r.withWidth(16.0f) : r.withLeft(r.getRight() - 16.0f));
                g.setGradientFill(ColourGradient(st.accent.withAlpha(0.0f), 0, r.getY() + 6.0f, st.accent.withAlpha(0.0f), 0, r.getBottom() - 6.0f, false));
                ColourGradient line(st.accent.withAlpha(0.0f), 0, r.getY() + 6.0f, st.accent.withAlpha(0.0f), 0, r.getBottom() - 6.0f, false);
                line.addColour(0.2, st.accent.withAlpha(0.85f));
                line.addColour(0.8, st.accent.withAlpha(0.85f));
                g.setGradientFill(line);
                g.fillRect(Rectangle<float>(side == 0 ? x + 1.0f : x - 2.5f, r.getY() + 6.0f, 1.5f, r.getHeight() - 12.0f));
            }
        }
        /* the top's bevel, the bottom's shade */
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), 0, r.getY(), Colours::transparentWhite, 0, r.getY() + 14.0f, false));
        g.fillRect(r.withHeight(14.0f));
        g.setGradientFill(ColourGradient(Colours::transparentBlack, 0, r.getBottom() - 18.0f, Colours::black.withAlpha(0.22f), 0, r.getBottom(), false));
        g.fillRect(r.withTop(r.getBottom() - 18.0f));
    }
    g.setColour(Colours::black.withAlpha(0.7f));
    g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.2f);
    /* its title (the zoom's click) */
    const float left = 12.0f;
    auto title = Rectangle<float>(r.getX() + left, r.getY() + 7.0f, rvui::textWidth(rvui::font(Face::title, 17.0f), moduleTitle(m)) + 6.0f, 22.0f);
    if (!empty) {
        g.setColour(st.legend);
        g.setFont(rvui::font(Face::title, 17.0f));
        g.drawText(moduleTitle(m), title, Justification::centredLeft);
        g.setColour(st.legend.withAlpha(0.35f));
        g.drawHorizontalLine((int)(r.getY() + 36.0f), r.getX() + left, r.getRight() - 12.0f);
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
    /* its screws */
    for (auto c : {Point<float>(r.getX() + 8.0f, r.getY() + 8.0f), Point<float>(r.getRight() - 8.0f, r.getBottom() - 8.0f),
                   Point<float>(r.getX() + 8.0f, r.getBottom() - 8.0f)})
        if (!(st.material == 3 && c.x < r.getX() + 20.0f))
            rvui::drawScrew(g, c, 4.2f);
    /* its legends: under each control, the group names */
    g.setColour(st.legend);
    for (int i = 0; i < NCTRL; i++) {
        const auto &d = CTRL[i];
        if (d.mod != m)
            continue;
        auto lb = labelOf(*this, d);
        if (lb.isEmpty() || d.kind == CK_READ)
            continue;
        const int fsrc = fltSrc((int)proc.value(FLT_SRC));
        if ((d.param == F_POST && fsrc != S_PP) || (d.param == F_SPREAD && fsrc != S_AR) || (d.param == RV_ERA && (int)proc.value(RV_SRC) != 3))
            continue;
        float cx = r.getX() + d.x, cy = r.getY() + d.y;
        float fs = d.size >= 60 ? 13.5f : (d.size >= 44 ? 13.0f : 12.0f);
        g.setFont(rvui::font(Face::label, fs));
        Rectangle<float> lr;
        if (d.kind == CK_KNOB)
            lr = Rectangle<float>(110.0f, 16.0f).withCentre({cx, cy + d.size * 0.5f + 6.0f});
        else if (d.kind == CK_BTN)
            lr = Rectangle<float>(80.0f, 15.0f).withCentre({cx, cy + d.size * 0.5f + 9.0f});
        else
            lr = Rectangle<float>(d.w, 15.0f).withCentre({cx, cy - d.size * 0.5f - 9.0f});
        g.drawFittedText(lb, lr.toNearestInt(), Justification::centred, 1, 0.85f);
    }
    /* the groups' names */
    g.setFont(rvui::font(Face::label, 12.0f));
    g.setColour(st.legend.withAlpha(0.75f));
    auto group = [&](float x0, float x1, float y, const char *n) {
        float tw = rvui::textWidth(g.getCurrentFont(), n);
        float cx = r.getX() + (x0 + x1) * 0.5f, yy = r.getY() + y;
        g.drawText(n, Rectangle<float>(tw + 4.0f, 14.0f).withCentre({cx, yy}), Justification::centred);
        g.drawHorizontalLine((int)yy, r.getX() + x0, cx - tw * 0.5f - 6.0f);
        g.drawHorizontalLine((int)yy, cx + tw * 0.5f + 6.0f, r.getX() + x1);
    };
    if (m == M_ENV) {
        group(26, 276, 64, "FILTER ENVELOPE");
        group(312, 562, 64, "AMP ENVELOPE");
    } else if (m == M_MOD) {
        group(115, 445, 44, "SOURCE  >  DESTINATION  >  AMOUNT");
    } else if (m == M_PM) {
        group(30, 250, 176, "DESTINATIONS");
    } else if (m == M_LFO) {
        group(16, 184, 144, "AMOUNT TO");
    }
}

void Fr4nkyPanel::paintBackground(Graphics &g, float sc)
{
    const auto face = Rectangle<float>(0, 0, (float)W, (float)H);
    /* the chassis: gunmetal, bead-blasted, bolted */
    g.setGradientFill(ColourGradient(Colour(0xff2b2f33), 0, 0, Colour(0xff1a1c1f), 0, (float)H, false));
    g.fillRect(face);
    {
        Random rnd(77);
        for (int i = 0; i < W * H / 40; i++) {
            g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.025f * rnd.nextFloat()));
            g.fillRect(rnd.nextFloat() * W, rnd.nextFloat() * H, 1.0f, 1.0f);
        }
    }
    /* the header: one steel plate over the whole width, the name stamped big and polished, the presets in the
     * middle, a cooling grille at the right */
    {
        auto hp = Rectangle<float>(12, 8, (float)W - 24.0f, 68);
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(hp.translated(1.5f, 3.0f), 6.0f);
        g.setGradientFill(ColourGradient(Colour(0xff34373b), 0, hp.getY(), Colour(0xff1f2124), 0, hp.getBottom(), false));
        g.fillRoundedRectangle(hp, 6.0f);
        {
            Random rnd(9);
            for (float y = hp.getY(); y < hp.getBottom(); y += 1.5f) {
                g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.012f + 0.02f * rnd.nextFloat()));
                g.drawHorizontalLine((int)y, hp.getX() + 4.0f, hp.getRight() - 4.0f);
            }
        }
        g.setColour(Colours::white.withAlpha(0.08f));
        g.drawHorizontalLine((int)hp.getY() + 1, hp.getX() + 6.0f, hp.getRight() - 6.0f);
        g.setColour(Colours::black.withAlpha(0.7f));
        g.drawRoundedRectangle(hp.reduced(0.5f), 6.0f, 1.2f);
        for (auto c : {Point<float>(hp.getX() + 10.0f, hp.getY() + 10.0f), Point<float>(hp.getX() + 10.0f, hp.getBottom() - 10.0f),
                       Point<float>(hp.getRight() - 10.0f, hp.getY() + 10.0f), Point<float>(hp.getRight() - 10.0f, hp.getBottom() - 10.0f),
                       Point<float>(600.0f, hp.getY() + 10.0f), Point<float>(600.0f, hp.getBottom() - 10.0f)})
            rvui::drawScrew(g, c, 4.0f);
        /* the name: big letters, polished steel, a dark edge and their shadow on the plate */
        {
            GlyphArrangement ga;
            ga.addLineOfText(rvui::font(Face::logo, 58.0f), "FR4NKY", 52.0f, 63.0f);
            Path name;
            ga.createPath(name);
            g.setColour(Colours::black.withAlpha(0.6f));
            g.fillPath(name, AffineTransform::translation(1.5f, 2.5f));
            auto nb = name.getBounds();
            ColourGradient steel(Colour(0xffe9ebec), 0, nb.getY(), Colour(0xff7d8287), 0, nb.getBottom(), false);
            steel.addColour(0.45, Colour(0xffc3c7ca));
            steel.addColour(0.55, Colour(0xff8f9499));
            g.setGradientFill(steel);
            g.fillPath(name);
            g.setColour(Colours::black.withAlpha(0.55f));
            g.strokePath(name, PathStrokeType(1.0f));
            g.setColour(Colours::white.withAlpha(0.35f));
            g.strokePath(name, PathStrokeType(0.5f), AffineTransform::translation(-0.4f, -0.6f));
        }
        g.setFont(rvui::font(Face::label, 14.0f));
        g.setColour(Colour(0xffd9dccb).withAlpha(0.85f));
        g.drawText("THE MONSTER SYNTH LAB", Rectangle<float>(330, 26, 240, 18), Justification::centredLeft);
        g.setFont(rvui::font(Face::label, 11.0f));
        g.setColour(Colour(0xffd9dccb).withAlpha(0.55f));
        g.drawText("BUILT FROM SWTDR34MZ PARTS", Rectangle<float>(330, 45, 240, 16), Justification::centredLeft);
        /* a bolt of lightning, polished like the name */
        Path bolt;
        float bx = 565.0f, by = 20.0f;
        bolt.startNewSubPath(bx + 14, by);
        bolt.lineTo(bx, by + 25);
        bolt.lineTo(bx + 10, by + 25);
        bolt.lineTo(bx + 4, by + 46);
        bolt.lineTo(bx + 23, by + 17);
        bolt.lineTo(bx + 13, by + 17);
        bolt.lineTo(bx + 20, by);
        bolt.closeSubPath();
        g.setColour(Colours::black.withAlpha(0.6f));
        g.fillPath(bolt, AffineTransform::translation(1.2f, 2.0f));
        g.setGradientFill(ColourGradient(Colour(0xffe9ebec), bx, by, Colour(0xff7d8287), bx, by + 46.0f, false));
        g.fillPath(bolt);
        /* the grille: slanted slots punched through the plate, the dark behind them */
        for (int i = 0; i < 22; i++) {
            float x = 1215.0f + (float)i * 18.0f;
            Path slot;
            slot.startNewSubPath(x + 14.0f, 22.0f);
            slot.lineTo(x, 62.0f);
            g.setColour(Colours::white.withAlpha(0.10f));
            g.strokePath(slot, PathStrokeType(8.0f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(0.6f, 1.0f));
            g.setColour(Colour(0xff050506));
            g.strokePath(slot, PathStrokeType(7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }
    /* the voices' lamps beside the presets, the header's right: the lab's own small print */
    g.setFont(rvui::font(Face::label, 11.0f));
    g.setColour(Colour(0xffd9dccb).withAlpha(0.55f));

    /* the parts */
    for (int m = 0; m < NMODULE; m++)
        drawModule(g, m, sc);
    /* the sutures between them */
    int seed = 5;
    auto seamV = [&](int a, int b) {
        auto ra = moduleRect(a), rb = moduleRect(b);
        float x = (ra.getRight() + rb.getX()) * 0.5f, y0 = jmax(ra.getY(), rb.getY()) + 14.0f, y1 = jmin(ra.getBottom(), rb.getBottom()) - 14.0f;
        stitches(g, {x, y0}, {x, y1}, seed++);
    };
    seamV(M_OSC, M_PM);
    seamV(M_PM, M_FLT);
    seamV(M_ENV, M_LFO);
    seamV(M_LFO, M_MOD);
    seamV(M_MOD, M_GLB);
    for (int m = M_DS; m < M_MS; m++)
        seamV(m, m + 1);
    /* the chassis' rivets */
    for (float x : {8.0f, (float)W - 8.0f})
        for (float y : {429.0f, 649.0f, (float)H - 10.0f})
            rivet(g, {x, y}, 3.2f);
    /* the maker's tag, bottom right */
    rvui::drawTag(g, Rectangle<float>((float)W - 100.0f, (float)H - 19.0f, 80.0f, 18.0f));
    /* the lamp: its fall-off, a few years of use (between the controls, never on them), its broken reflection */
    std::vector<Rectangle<float>> keepOut;
    for (auto *c : getChildren())
        if (c->isVisible())
            keepOut.push_back(c->getBounds().toFloat().expanded(4.0f));
    rvart::lampFalloff(g, face);
    rvart::wear(g, face, 1.0f / sc, {moduleRect(M_FLT).getTopLeft() + Point<float>(120, 196), moduleRect(M_OSC).getTopLeft() + Point<float>(80, 108)}, keepOut);
    rvart::lampReflection(g, face, 1.0f / sc);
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
            g.setColour(st.legend.withAlpha(0.55f));
            const float rr = bb.getWidth() * 0.5f;
            for (int t = 0; t <= 10; t++) {
                float a = -2.4f + 4.8f * (float)t / 10.0f;
                Point<float> c0 = bb.getCentre() + Point<float>(std::sin(a), -std::cos(a)) * (rr * 0.88f),
                             c1 = bb.getCentre() + Point<float>(std::sin(a), -std::cos(a)) * (rr * (t % 5 == 0 ? 1.0f : 0.96f));
                g.drawLine({c0, c1}, t % 5 == 0 ? 1.3f : 0.8f);
            }
            if (kn->def.param == F_CUT) {            /* the big one: its donor's colour in a ring of light round it */
                auto cc = bb.getCentre();
                const float rr2 = bb.getWidth() * 0.5f;
                ColourGradient ring(st.accent.withAlpha(0.0f), cc.x, cc.y, st.accent.withAlpha(0.0f), cc.x + rr2 * 1.18f, cc.y, true);
                ring.addColour(0.62, st.accent.withAlpha(0.0f));
                ring.addColour(0.80, st.accent.withAlpha(0.55f));
                ring.addColour(0.88, st.accent.withAlpha(0.25f));
                g.setGradientFill(ring);
                g.fillEllipse(Rectangle<float>(rr2 * 2.36f, rr2 * 2.36f).withCentre(cc));
            }
            rvart::knobBody(g, Knob::capOf(bb), ks++, st.knob);
        } else if (auto *bt = dynamic_cast<Btn *>(c)) {
            rvart::buttonBody(g, bb.withTrimmedTop(9.0f).reduced(2.0f, 0.0f), 1, false, ks++);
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

/* ======================================================================================= the editor === */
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
}

Fr4nkyEditor::~Fr4nkyEditor() = default;

void Fr4nkyEditor::resized()
{
    float s = (float)getWidth() / (float)Fr4nkyPanel::W;
    zoom.resized();
    if (!sized)
        return;
    proc.uiScale = s;
    proc.uiScaleSet = true;
    winsize::remember("FR4NKY", (double)s);
}
