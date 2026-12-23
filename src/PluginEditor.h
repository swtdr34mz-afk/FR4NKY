/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* The editor: FR4NKY's lab. A dark gunmetal chassis, and bolted into it the parts taken from the other plugins, each
 * a plate in its donor's own colours (its paint, its legends, its knobs), sewn to its neighbours. Each part's name
 * plate says whose it is: a click on it puts another donor's part in the slot (or leaves the slot empty).
 *
 *   row 1   OSCILLATORS (the donor's), PROBLEM 6's POLY MOD and PAN SPREAD, the FILTER (the donor's)
 *   row 2   the lab's ENVELOPES and LFO 1, F1VE's MOD, the lab's GLOBAL
 *   row 3   the effects in their order: DISTORTION, CHORUS, LO-FI, DELAY, REVERB, SOLARIUM FX, MASTER
 *
 * 1640 x 1170, scaled to the window (drag the corner; the size is kept). A click on a part's title zooms it. */
#pragma once
#include <map>
#include "ui/DonorArt.h"
#include "PluginProcessor.h"
#include "Loot.h"
#include "SectionZoom.h"
#include "ui/Look.h"
#include "ui/Render.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "TipsText.h"
#include "ManualText.h"

class Fr4nkyPanel : public juce::Component, private juce::Timer
{
public:
    void cheat(const juce::String &code);   /* (the ? menu: Enter code...) */
    static constexpr int W = 1640, H = 1170;
    explicit Fr4nkyPanel(Fr4nkyProcessor &);
    ~Fr4nkyPanel() override;
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;
    void resized() override {}

    Fr4nkyProcessor &proc;
    szoom::Sharp sharp;
    std::vector<szoom::Section> zoomSections();
    void redrawPanel()
    {
        background = juce::Image();
        sharp.cache = juce::Image();   /* (the zoomed section's own sharp picture too: else a part changed under the zoom shows the old labels) */
        repaint();
    }
    /* what a knob shows while it turns */
    void touch(int p, juce::Rectangle<int> at);
    juce::String valueText(int p) const;

    struct Live {
        virtual ~Live() = default;
        virtual void poll() = 0;
    };
    std::vector<Live *> live;
    void timerCallbackForShot() { timerCallback(); }
    void showBannerForShot(const juce::String &part, const juce::String &how);

    /* the parts */
    enum Mod { M_OSC, M_PM, M_FLT, M_ENV, M_LFO, M_MOD, M_GLB, M_DS, M_CH, M_LF, M_DL, M_RV, M_SX, M_MS, M_DR, M_PL, NMODULE };
    struct Style {
        juce::Colour top, bottom, legend, accent, glass;
        rvart::Tone knob = rvart::BLACK;
        int material = 0;        /* 0 paint, 1 brushed metal, 2 cream enamel, 3 wood cheeks */
        juce::String donor;
        bool glow = true;        /* its donor's colour along its edges */
        int art = 12;            /* whose knobs and surface (dart::Id) */
        Style withDonor(const char *d, uint32_t accentColour) const
        {
            Style s = *this;
            s.donor = d;
            s.accent = juce::Colour(accentColour);
            return s;
        }
    };
    Style styleOf(int m) const;
    Style styleRaw(int m) const;
    int slotParam(int m) const;
    bool isEmpty(int m) const;
    juce::Rectangle<float> moduleRect(int m) const;
    juce::String moduleTitle(int m) const;
    juce::Rectangle<float> plateOf(int m) const;   /* its donor's name plate (the click) */
    /* the parts broken off at a corner: where, how big, which way the plate lies from there */
    struct Broken {
        juce::Point<float> corner;
        float size;
        float dx, dy;
    };
    std::vector<Broken> brokenCorners() const;
    void brokenCorner(juce::Graphics &, const Broken &);
    /* where it sparks from under the parts */
    std::vector<juce::Point<float>> sparkPoints() const;

private:
    void timerCallback() override;
    void paintBackground(juce::Graphics &, float sc);
    void drawModule(juce::Graphics &, int m, float sc);
    /* part m's surface (m = -1 the header, -2 the chassis) */
    const juce::Image &materialOf(int m, int art, float sc, float wear = 1.0f);
    void layoutControls();
    juce::SharedResourcePointer<rvui::UiResources> res;
    rvui::Look look;
    juce::Image background;
    dart::Keep art;
    juce::SharedResourcePointer<fk::Loot> loot;       /* (the lab's loot: kept alive while the panel is open) */
    double lootAt = 0.0, onPatch = 0.0;
    int lootSerial = -1;
    juce::Component *banner = nullptr;
    float bgScale = 1.0f;                              /* (the scale the panel is being drawn at) */                                    /* the donors' knobs and surfaces, loaded once */
    std::map<juce::String, juce::Image> materials;   /* each part's surface, per donor and scale */
    float backgroundScale = 0.0f;
    float slotWas[fk::NP] = {};
    int shownParam = -1;
    double shownAt = 0.0;
    juce::Rectangle<int> shownNear;
    juce::Rectangle<int> shownBox;   /* where the value box was last drawn (only that redrawn when it goes) */
    juce::Rectangle<float> valueBox() const;
    int serialWas = -1;
    swtd::ParamWatch watch;
    juce::Image lampLayer;                            /* (the lab lamp in the metal, kept per size) */                           /* (a knob moved by a controller or the host: its value shows) */
    std::vector<std::unique_ptr<juce::Component>> owned;
    friend class Fr4nkyEditor;
};

class Fr4nkyEditor : public juce::AudioProcessorEditor
{
public:
    explicit Fr4nkyEditor(Fr4nkyProcessor &);
    ~Fr4nkyEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff15171a)); }
    void openCommunity();   /* the COMMUNITY presets window (SwtdCommunity.h) */

private:
    Fr4nkyProcessor &proc;
    std::unique_ptr<swtd::community::Browser> community;
    Fr4nkyPanel panel;
    bool sized = false;
    szoom::Driver zoom{*this, panel, (float)Fr4nkyPanel::W, (float)Fr4nkyPanel::H, juce::Colour(0xffd9dccb), juce::Colour(0xffd9dccb), &panel.sharp};
    /* tooltips (the control under the mouse: its name and the manual's line), the ? button, typing a value (SwtdHelp.h) */
    swtd::Tips tips{this, "fr4nky", kTips};
    swtd::HelpButton help{"fr4nky"};
    swtd::ValueEntry values{this, tips};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Fr4nkyEditor)
};
