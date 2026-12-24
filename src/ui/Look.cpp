/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (TREEGONE) */
#include "Look.h"
#include "Render.h"
#include "../SectionZoom.h"
#include "BinaryData.h"
#include <map>
#include "../SwtdPicture.h"

namespace rvui
{
/* the fonts and the tag: plain pointers, made when first drawn and freed when the last editor closes. Never function
 * statics: those are freed while the host unloads the DLL, under Windows' loader lock (PROPHET 67's lesson) */
struct Store
{
    juce::Typeface::Ptr t[4];
    juce::Image tag;
    std::map<int, juce::Image> coat;     /* the powder coat's tile, per pixel density */
};
static Store *store = nullptr;
static Store &get()
{
    if (store == nullptr)
    {
        store = new Store();
        store->t[0] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
        store->t[1] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        store->t[2] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansExtraBold_ttf, BinaryData::FiraSansExtraBold_ttfSize);
        store->t[3] = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
        store->tag = swtd::soft(juce::ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize));
    }
    return *store;
}
UiResources::~UiResources()
{
    rvart::releaseRendered();
    /* (the last editor closed: the fonts, the coat and the tag let go here, on the message thread, never when the
     * host unloads the plugin: on Windows that runs under the loader's lock, and freeing fonts there hung FL Studio) */
    delete store;
    store = nullptr;
    juce::Typeface::clearTypefaceCache();
    juce::ImageCache::releaseUnusedImages();
}

juce::Font font(Face f, float height) { return juce::Font(juce::FontOptions(get().t[(int)f]).withHeight(height)); }

float textWidth(const juce::Font &f, const juce::String &t)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText(f, t, 0.0f, 0.0f);
    return ga.getBoundingBox(0, -1, true).getWidth();
}

Look::Look()
{
    using namespace juce;
    setColour(ResizableWindow::backgroundColourId, col::panelBottom);
    setColour(PopupMenu::backgroundColourId, Colour(0xff1d1e21));
    setColour(PopupMenu::textColourId, col::legend);
    setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xffb3241a));
    setColour(PopupMenu::highlightedTextColourId, Colours::white);
    setColour(PopupMenu::headerTextColourId, col::dim);
    setColour(AlertWindow::backgroundColourId, Colour(0xff1d1e21));
    setColour(AlertWindow::textColourId, col::legend);
    setColour(TextEditor::backgroundColourId, Colour(0xff0b0b0c));
    setColour(TextEditor::textColourId, col::legend);
    setColour(TextButton::buttonColourId, Colour(0xff2a2b2e));
}

juce::Typeface::Ptr Look::getTypefaceForFont(const juce::Font &) { return get().t[0]; }

void Look::drawPopupMenuBackground(juce::Graphics &g, int w, int h)
{
    g.fillAll(findColour(juce::PopupMenu::backgroundColourId));
    g.setColour(col::frame.withAlpha(0.6f));
    g.drawRect(0, 0, w, h, 1);
}

void setTheme(int t)
{
    using namespace juce;
    col::theme = t;
    if (t == 4) {        /* skinned: a late-90s media-player skin - grey bevels, a black readout, phosphor green */
        col::chassis = Colour(0xff2a2a3c); col::legend = Colour(0xffdcdcea); col::line = Colour(0xff6c6c88); col::ink = Colour(0xff10101a);
        col::accent = Colour(0xff00f040); col::accentDeep = Colour(0xff00961e); col::accentOff = Colour(0xff0a2410);
        col::capTop = Colour(0xff8a8aa2); col::capBottom = Colour(0xff4a4a60); col::skirt = Colour(0xff15151f);
    } else if (t == 3) { /* frontier: an 80s space-western cockpit - indigo metal, chrome lines, neon red light */
        col::chassis = Colour(0xff161c44); col::legend = Colour(0xfff6f1e2); col::line = Colour(0xffc9d2ee); col::ink = Colour(0xff0b0e22);
        col::accent = Colour(0xffff2e55); col::accentDeep = Colour(0xffb5102f); col::accentOff = Colour(0xff2c0a14);
        col::capTop = Colour(0xff56628c); col::capBottom = Colour(0xff283055); col::skirt = Colour(0xff0a0d1e);
    } else if (t == 1) { /* champagne: a light brushed anodising, dark print, amber light */
        col::chassis = Colour(0xffcdbf9f); col::legend = Colour(0xff26221c); col::line = Colour(0xff5a5140); col::ink = Colour(0xff1a1714);
        col::accent = Colour(0xffffa526); col::accentDeep = Colour(0xffd9780e); col::accentOff = Colour(0xff3a2c12);
        col::capTop = Colour(0xfff1ece2); col::capBottom = Colour(0xffbfb7a6); col::skirt = Colour(0xff17150f);
    } else if (t == 2) { /* midnight: a deep blue anodising, cream print, warm white light */
        col::chassis = Colour(0xff1d2b40); col::legend = Colour(0xffeee5d2); col::line = Colour(0xffa8b4c4); col::ink = Colour(0xff0f1724);
        col::accent = Colour(0xffffd9a0); col::accentDeep = Colour(0xffe0963a); col::accentOff = Colour(0xff2a2418);
        col::capTop = Colour(0xff55657c); col::capBottom = Colour(0xff2c3a4f); col::skirt = Colour(0xff0c121c);
    } else {             /* graphite: a dark grey brushed anodising, light print, ice-blue light */
        col::chassis = Colour(0xff2c2e31); col::legend = Colour(0xffe8e6e1); col::line = Colour(0xffaeb2b6); col::ink = Colour(0xff15171a);
        col::accent = Colour(0xff7fd6ff); col::accentDeep = Colour(0xff1f8fc4); col::accentOff = Colour(0xff0d2530);
        col::capTop = Colour(0xff5a5e64); col::capBottom = Colour(0xff34373b); col::skirt = Colour(0xff151618);
    }
}

/* ------------------------------------------------------------------------------- the knob --- */
/* PROPHET 67's knob, seen from above: white scale ticks around it, the black ribbed body, a chrome ring, a dark
 * spun-metal cap and its white line */
void drawKnobScale(juce::Graphics &g, juce::Rectangle<float> r, bool bipolar)
{
    using namespace juce;
    const float d = jmin(r.getWidth(), r.getHeight()), R = d * 0.5f;
    const Point<float> c = r.getCentre();
    const float a0 = -2.4f, a1 = 2.4f;
    {                                    /* the scale */
        g.setColour(col::legend);
        for (int i = 0; i <= 10; i++) {
            float a = a0 + (a1 - a0) * (float)i / 10.0f;
            g.drawLine(Line<float>(c.getPointOnCircumference(R * 0.83f, a), c.getPointOnCircumference(R * (i == 5 && bipolar ? 1.0f : 0.97f), a)),
                       jmax(1.4f, d * 0.042f));
        }
        if (bipolar) {
            g.setFont(font(Face::title, jmax(8.0f, d * 0.2f)));
            /* (beside the scale's ends, clear of the legend under the knob) */
            auto pm = c.translated(-R * 0.98f, R * 0.58f), pp = c.translated(R * 0.98f, R * 0.58f);
            g.drawText("-", Rectangle<float>(12.0f, 12.0f).withCentre(pm), Justification::centred, false);
            g.drawText("+", Rectangle<float>(12.0f, 12.0f).withCentre(pp), Justification::centred, false);
        }
    }
}

void drawKnob(juce::Graphics &g, juce::Rectangle<float> r, float pos, bool bipolar, bool endless, bool pointer)
{
    using namespace juce;
    const float d = jmin(r.getWidth(), r.getHeight()), R = d * 0.5f;
    const Point<float> c = r.getCentre();
    const float a0 = -2.4f, a1 = 2.4f;
    const float ang = endless ? pos * MathConstants<float>::twoPi : a0 + pos * (a1 - a0);
    const float rb = R * 0.70f;

    if (!endless) {                      /* the scale */
        g.setColour(col::legend);
        for (int i = 0; i <= 10; i++) {
            float a = a0 + (a1 - a0) * (float)i / 10.0f;
            g.drawLine(Line<float>(c.getPointOnCircumference(R * 0.84f, a), c.getPointOnCircumference(R * (i == 5 && bipolar ? 1.0f : 0.96f), a)),
                       jmax(1.0f, d * 0.03f));
        }
        if (bipolar) {
            g.setFont(font(Face::title, jmax(8.0f, d * 0.2f)));
            /* (beside the scale's ends, clear of the legend under the knob) */
            auto pm = c.translated(-R * 0.98f, R * 0.58f), pp = c.translated(R * 0.98f, R * 0.58f);
            g.drawText("-", Rectangle<float>(12.0f, 12.0f).withCentre(pm), Justification::centred, false);
            g.drawText("+", Rectangle<float>(12.0f, 12.0f).withCentre(pp), Justification::centred, false);
        }
    }
    /* TREEGONE's knob: a dark knurled skirt, a brushed aluminium cap, its shadow under it */
    const float bd = rb * 2.0f;
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.55f), c.x, c.y + bd * 0.1f, Colours::transparentBlack, c.x + bd * 0.62f, c.y + bd * 0.1f, true));
    g.fillEllipse(Rectangle<float>(bd, bd).withCentre(c).expanded(bd * 0.12f).translated(bd * 0.03f, bd * 0.08f));
    auto body = Rectangle<float>(bd, bd).withCentre(c);
    g.setColour(col::skirt);
    g.fillEllipse(body);
    for (int i = 0; i < 40; i++) {      /* the knurl */
        float a = MathConstants<float>::twoPi * (float)i / 40.0f;
        float lit = 0.5f + 0.5f * std::cos(a + 0.9f);
        g.setColour(Colours::white.withAlpha(0.05f + 0.14f * lit));
        g.drawLine(Line<float>(c.getPointOnCircumference(bd * 0.42f, a), c.getPointOnCircumference(bd * 0.497f, a)), jmax(0.7f, d * 0.016f));
    }
    auto cap = body.reduced(bd * 0.12f);
    if (col::theme == 4) {   /* (a skin's knob, made well: a spun grey-lilac metal cap, a bevelled rim, the lamp up left) */
        const float cr = cap.getWidth() * 0.5f;
        const float v = std::fmod(std::abs(c.x * 0.37f + c.y * 0.71f), 1.0f);   /* (no two quite alike: the sheen moves a little) */
        g.setGradientFill(ColourGradient(Colour(0xffd6d6e6), cap.getX(), cap.getY(), Colour(0xff3c3c52), cap.getRight(), cap.getBottom(), false));
        g.fillEllipse(cap);                                           /* (the rim: lit up left, in shadow down right) */
        auto top = cap.reduced(cr * 0.13f);
        ColourGradient face(Colour(0xffa6a6bc), top.getX() + top.getWidth() * (0.25f + 0.1f * v), top.getY() + top.getHeight() * 0.22f,
                            Colour(0xff4e4e66), top.getRight(), top.getBottom(), true);
        face.addColour(0.45, Colour(0xff7e7e96));
        g.setGradientFill(face);
        g.fillEllipse(top);
        for (int k = 1; k < 10; k++) {                                /* (spun: fine rings) */
            g.setColour((k % 2 ? Colours::white : Colours::black).withAlpha(0.045f));
            float rr = top.getWidth() * (float)k / 10.0f;
            g.drawEllipse(Rectangle<float>(rr, rr).withCentre(top.getCentre()), 0.6f);
        }
        Path clip;   /* (the lamp's light across the spun face: two soft wedges, as a turned surface catches it) */
        clip.addEllipse(top);
        {
            Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(clip);
            const float a = -2.3f + 0.25f * v, tr = top.getWidth() * 0.5f;
            for (float w : {0.0f, MathConstants<float>::pi}) {
                Path wedge;
                wedge.addPieSegment(top, a + w - 0.35f, a + w + 0.35f, 0.0f);
                g.setGradientFill(ColourGradient(Colours::white.withAlpha(w == 0.0f ? 0.30f : 0.10f), top.getCentreX(), top.getCentreY(),
                                                 Colours::white.withAlpha(0.0f), top.getCentreX() + tr, top.getCentreY(), true));
                g.fillPath(wedge);
            }
            /* a small bright glint where the lamp shows itself */
            auto gl = top.getCentre().translated(-tr * 0.42f, -tr * 0.48f);
            g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.75f), gl.x, gl.y, Colours::white.withAlpha(0.0f), gl.x + tr * 0.32f, gl.y, true));
            g.fillEllipse(Rectangle<float>(tr * 0.64f, tr * 0.64f).withCentre(gl));
        }
        g.setColour(Colours::black.withAlpha(0.55f));
        g.drawEllipse(top, 0.7f);
        g.setColour(Colours::black.withAlpha(0.8f));
        g.drawEllipse(cap, 1.0f);
        if (pointer)
            drawKnobPointer(g, r, pos, endless);
        return;
    }
    g.setGradientFill(ColourGradient(Colour(0xffe9e6df), cap.getX(), cap.getY(), Colour(0xff8d8a83), cap.getRight(), cap.getBottom(), false));
    g.fillEllipse(cap);
    {   /* brushed: fine circles, a sheen where the light falls */
        const float cr = cap.getWidth() * 0.5f;
        for (int k = 1; k < 9; k++) {
            g.setColour((k % 2 ? Colours::white : Colours::black).withAlpha(0.05f));
            g.drawEllipse(Rectangle<float>(cr * 2.0f * (float)k / 9.0f, cr * 2.0f * (float)k / 9.0f).withCentre(c), 0.6f);
        }
        ColourGradient sh(Colours::white.withAlpha(0.45f), c.x - cr * 0.45f, c.y - cr * 0.55f, Colours::white.withAlpha(0.0f), c.x + cr * 0.2f, c.y + cr * 0.1f, true);
        g.setGradientFill(sh);
        g.fillEllipse(cap);
    }
    g.setColour(Colours::black.withAlpha(0.45f));
    g.drawEllipse(cap, 0.8f);
    ignoreUnused(ang);
    if (pointer)
        drawKnobPointer(g, r, pos, endless);
}

void drawKnobPointer(juce::Graphics &g, juce::Rectangle<float> r, float pos, bool endless)
{
    using namespace juce;
    const float d = jmin(r.getWidth(), r.getHeight()), bd = d * 0.70f;   /* (the knob's diameter) */
    const Point<float> c = r.getCentre();
    const float ang = endless ? pos * MathConstants<float>::twoPi : -2.4f + pos * 4.8f;
    /* the line cut into the cap, filled dark green */
    g.setColour(col::ink);
    g.drawLine(Line<float>(c.getPointOnCircumference(bd * 0.08f, ang), c.getPointOnCircumference(bd * 0.37f, ang)), jmax(1.6f, d * 0.05f));
}

/* ---------------------------------------------------------------------------- the button --- */
void drawButton(juce::Graphics &g, juce::Rectangle<float> r, bool on, bool down, bool over)
{
    using namespace juce;
    if (on) {
        g.setGradientFill(ColourGradient(col::accent.withAlpha(0.45f), r.getCentreX(), r.getCentreY(), Colours::transparentBlack,
                                         r.getRight() + r.getWidth() * 0.45f, r.getCentreY(), true));
        g.fillEllipse(r.expanded(r.getWidth() * 0.5f, r.getHeight() * 1.1f));
    }
    if (col::theme == 4) {   /* (a square bevelled button: light top left, dark bottom right; pressed, the other way round) */
        auto b = r.reduced(0.5f);
        g.setColour(Colours::black);
        g.fillRect(b.expanded(1.0f));
        auto face = b.reduced(2.0f);
        if (on)
            g.setGradientFill(ColourGradient(col::accent.brighter(0.3f), face.getX(), face.getY(), col::accentDeep, face.getX(), face.getBottom(), false));
        else
            g.setGradientFill(ColourGradient(Colour(0xff8c8ca4), face.getX(), face.getY(), Colour(0xff5a5a72), face.getX(), face.getBottom(), false));
        g.fillRect(b);
        const bool in = down;
        g.setColour((in ? Colours::black : Colours::white).withAlpha(in ? 0.6f : 0.75f));
        g.fillRect(b.getX(), b.getY(), b.getWidth(), 1.5f);
        g.fillRect(b.getX(), b.getY(), 1.5f, b.getHeight());
        g.setColour((in ? Colours::white : Colours::black).withAlpha(in ? 0.5f : 0.7f));
        g.fillRect(b.getX(), b.getBottom() - 1.5f, b.getWidth(), 1.5f);
        g.fillRect(b.getRight() - 1.5f, b.getY(), 1.5f, b.getHeight());
        if (over && !down) {
            g.setColour(Colours::white.withAlpha(0.1f));
            g.fillRect(face);
        }
        return;
    }
    const float rr = r.getHeight() * 0.45f;   /* (TREEGONE's caps: well rounded) */
    g.setColour(Colours::black.withAlpha(0.6f));
    g.fillRoundedRectangle(r.translated(0.6f, 1.8f).expanded(0.6f), rr);
    g.setColour(Colour(0xff0e140f));
    g.fillRoundedRectangle(r, rr);
    auto face = r.reduced(1.8f).translated(0.0f, down ? 0.8f : 0.0f);
    if (on) {
        ColourGradient lit(col::accent.brighter(0.6f), face.getCentreX(), face.getCentreY(), col::accentDeep, face.getRight(), face.getBottom(), true);
        lit.addColour(0.5, col::accent);
        g.setGradientFill(lit);
    } else
        g.setGradientFill(ColourGradient(col::capTop, face.getX(), face.getY(), col::capBottom, face.getX(), face.getBottom(), false));
    const float fr = face.getHeight() * 0.45f;
    g.fillRoundedRectangle(face, fr);
    g.setColour(Colours::white.withAlpha(on ? 0.45f : 0.35f));   /* (the light on its upper edge) */
    g.drawLine(face.getX() + fr, face.getY() + 0.8f, face.getRight() - fr, face.getY() + 0.8f, 1.0f);
    g.setColour(Colours::black.withAlpha(0.25f));
    g.drawRoundedRectangle(face, fr, 0.8f);
    if (over && !down) {
        g.setColour(Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(face, fr);
    }
}

/* over a rendered dark cap: lit, the Rev2's red glowing through its fine grid (brightest in the middle), the glow
 * spilling on the panel round it; pressed a hair darker; under the mouse a faint sheen */
void drawButtonLight(juce::Graphics &g, juce::Rectangle<float> r, bool on, bool down, bool over)
{
    using namespace juce;
    auto face = r.reduced(1.6f).translated(0.0f, down ? 0.5f : 0.0f);
    if (on) {
        g.setGradientFill(ColourGradient(Colour(0xffff2a10).withAlpha(0.32f), r.getCentreX(), r.getCentreY(), Colours::transparentBlack,
                                         r.getRight() + r.getWidth() * 0.4f, r.getCentreY(), true));
        g.fillEllipse(r.expanded(r.getWidth() * 0.45f, r.getHeight() * 0.9f));
        ColourGradient lit(Colour(0xffffa070), face.getCentreX(), face.getCentreY() - face.getHeight() * 0.1f, Colour(0xffc81808),
                           face.getRight(), face.getBottom(), true);
        lit.addColour(0.45, Colour(0xffff4a1c));
        g.setGradientFill(lit);
        g.fillRoundedRectangle(face, 1.8f);
        g.setColour(Colour(0x40a00a00));
        for (float x = face.getX() + 2.0f; x < face.getRight() - 1.0f; x += 2.6f)
            g.drawVerticalLine((int)x, face.getY() + 1.5f, face.getBottom() - 1.5f);
        for (float y = face.getY() + 2.0f; y < face.getBottom() - 1.0f; y += 2.6f)
            g.drawHorizontalLine((int)y, face.getX() + 1.5f, face.getRight() - 1.5f);
        g.setColour(Colours::white.withAlpha(0.28f));
        g.drawLine(face.getX() + 2.0f, face.getY() + 0.7f, face.getRight() - 2.0f, face.getY() + 0.7f, 1.0f);
    }
    if (!on) {                           /* (unlit: the cap's moulded grid, its ridges catching the light) */
        auto gr = face.reduced(1.4f);
        for (float x = gr.getX() + 1.0f; x < gr.getRight() - 0.5f; x += 2.2f) {
            g.setColour(Colour(0x40000000));
            g.fillRect(x, gr.getY(), 0.9f, gr.getHeight());
            g.setColour(Colour(0x12ffffff));
            g.fillRect(x - 0.7f, gr.getY(), 0.6f, gr.getHeight());
        }
        for (float y = gr.getY() + 1.0f; y < gr.getBottom() - 0.5f; y += 2.2f) {
            g.setColour(Colour(0x40000000));
            g.fillRect(gr.getX(), y, gr.getWidth(), 0.9f);
            g.setColour(Colour(0x10ffffff));
            g.fillRect(gr.getX(), y - 0.7f, gr.getWidth(), 0.6f);
        }
    }
    if (down) {
        g.setColour(Colours::black.withAlpha(0.22f));
        g.fillRoundedRectangle(face, 1.8f);
    } else if (over) {
        g.setColour(Colours::white.withAlpha(0.04f));
        g.fillRoundedRectangle(face, 1.8f);
    }
}

void drawLed(juce::Graphics &g, juce::Point<float> c, float s, float level)
{
    s *= 1.15f;
    using namespace juce;
    level = jlimit(0.0f, 1.0f, level);
    auto body = Rectangle<float>(s * 1.5f, s).withCentre(c);
    if (level > 0.02f) {
        g.setGradientFill(ColourGradient(col::accent.withAlpha(0.6f * level), c.x, c.y, Colours::transparentBlack, c.x + s * 2.2f, c.y, true));
        g.fillEllipse(Rectangle<float>(s * 4.4f, s * 3.6f).withCentre(c));
    }
    g.setColour(Colours::black.withAlpha(0.9f));
    g.fillRect(body.expanded(1.0f));
    g.setGradientFill(ColourGradient(col::accentOff.brighter(0.2f).interpolatedWith(col::accent.brighter(0.5f), level), c.x, c.y,
                                     col::accentOff.interpolatedWith(col::accentDeep, level), body.getRight(), body.getBottom(), true));
    g.fillRect(body);
}

/* ------------------------------------------------------------------- sections and the face --- */
void drawLegend(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float size, juce::Justification j)
{
    g.setColour(col::legend);
    g.setFont(font(Face::title, size).withExtraKerningFactor(0.02f));
    g.drawFittedText(t, r.toNearestInt(), j, 2, 0.75f);
}

void drawSection(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &title, bool tabRight)
{
    /* TREEGONE's own: a fine line engraved into the plate (its dark cut, the light catching its lower lip), the name at
     * the upper left (right, tabRight) in a gap of the line */
    using namespace juce;
    auto f = font(Face::title, 15.0f).withExtraKerningFactor(0.18f);
    const float rad = 6.0f;
    float tw = textWidth(f, title);
    float gl = tabRight ? r.getRight() - 18.0f - tw - 8.0f : r.getX() + 14.0f, gr = gl + tw + 12.0f;
    auto name = Rectangle<float>(gl, r.getY() - 10.0f, gr - gl, 20.0f);
    if (title.isNotEmpty())   /* (the section zoom: its name is where a click shows the section large) */
        szoom::record(r, name);
    if (col::theme == 4) {
        /* a raised, bevelled frame, a title bar along its top: the name in the middle of grip stripes */
        auto bar = Rectangle<float>(r.getX(), r.getY() - 9.0f, r.getWidth(), 17.0f);
        auto body = r.withTop(bar.getY());
        g.setColour(Colours::black.withAlpha(0.18f));
        g.fillRect(body.withTrimmedTop(bar.getHeight()));
        auto bevel = [&](Rectangle<float> b, float a) {
            g.setColour(Colour(0xffa8a8c4).withAlpha(a));
            g.fillRect(b.getX(), b.getY(), b.getWidth(), 1.0f);
            g.fillRect(b.getX(), b.getY(), 1.0f, b.getHeight());
            g.setColour(Colours::black.withAlpha(a));
            g.fillRect(b.getX(), b.getBottom() - 1.0f, b.getWidth(), 1.0f);
            g.fillRect(b.getRight() - 1.0f, b.getY(), 1.0f, b.getHeight());
        };
        bevel(body, 0.9f);
        bevel(body.reduced(2.0f).withTrimmedTop(bar.getHeight() - 2.0f), 0.0f);
        g.setColour(Colours::black.withAlpha(0.55f));      /* (the inner well: sunk, the other way round) */
        auto well = body.reduced(3.0f).withTrimmedTop(bar.getHeight() - 1.0f);
        g.fillRect(well.getX(), well.getY(), well.getWidth(), 1.0f);
        g.fillRect(well.getX(), well.getY(), 1.0f, well.getHeight());
        g.setColour(Colour(0xff8a8aa6).withAlpha(0.5f));
        g.fillRect(well.getX(), well.getBottom() - 1.0f, well.getWidth(), 1.0f);
        g.fillRect(well.getRight() - 1.0f, well.getY(), 1.0f, well.getHeight());
        auto tb = bar.reduced(3.0f, 2.0f);
        g.setGradientFill(ColourGradient(Colour(0xff3c3c5a), tb.getX(), tb.getY(), Colour(0xff22223a), tb.getX(), tb.getBottom(), false));
        g.fillRect(tb);
        auto tf = font(Face::title, 12.5f).withExtraKerningFactor(0.22f);
        float w = textWidth(tf, title) + 16.0f;
        float tx = tabRight ? tb.getRight() - 30.0f - w : tb.getCentreX() - w * 0.5f;
        auto tr = Rectangle<float>(tx, tb.getY(), w, tb.getHeight());
        for (int k = 0; k < 3; k++) {   /* (the grip: gold-grey stripes either side of the name) */
            float y = tb.getY() + 3.0f + (float)k * 4.0f;
            for (auto seg : {Range<float>(tabRight ? jmax(tb.getX() + 4.0f, tr.getX() - 160.0f) : tb.getX() + 4.0f, tr.getX() - 2.0f), Range<float>(tr.getRight() + 2.0f, tb.getRight() - 4.0f)}) {
                if (seg.getLength() < 4.0f) continue;
                g.setColour(Colour(0xffb8a868).withAlpha(0.75f));
                g.fillRect(seg.getStart(), y, seg.getLength(), 1.0f);
                g.setColour(Colours::black.withAlpha(0.7f));
                g.fillRect(seg.getStart(), y + 1.0f, seg.getLength(), 1.0f);
            }
        }
        if (title.isNotEmpty()) {
            szoom::record(r, tr);
            g.setColour(col::legend);
            g.setFont(tf);
            g.drawText(title, tr, Justification::centred, false);
        }
        return;
    }
    Path p;
    if (title.isNotEmpty()) {
        p.startNewSubPath(gr, r.getY());
        p.lineTo(r.getRight() - rad, r.getY());
    } else
        p.startNewSubPath(r.getX() + rad, r.getY()), p.lineTo(r.getRight() - rad, r.getY());
    p.quadraticTo(r.getRight(), r.getY(), r.getRight(), r.getY() + rad);
    p.lineTo(r.getRight(), r.getBottom() - rad);
    p.quadraticTo(r.getRight(), r.getBottom(), r.getRight() - rad, r.getBottom());
    p.lineTo(r.getX() + rad, r.getBottom());
    p.quadraticTo(r.getX(), r.getBottom(), r.getX(), r.getBottom() - rad);
    p.lineTo(r.getX(), r.getY() + rad);
    p.quadraticTo(r.getX(), r.getY(), r.getX() + rad, r.getY());
    if (title.isNotEmpty())
        p.lineTo(gl, r.getY());
    else
        p.closeSubPath();
    const bool light = col::theme == 1;
    g.setColour((light ? Colours::white : Colours::white).withAlpha(light ? 0.55f : 0.10f));
    g.strokePath(p, PathStrokeType(1.0f), AffineTransform::translation(0.7f, 0.9f));
    g.setColour(col::line.withAlpha(light ? 0.75f : 0.55f));
    g.strokePath(p, PathStrokeType(1.1f));
    if (title.isNotEmpty()) {
        g.setColour(col::legend);
        g.setFont(f);
        if (col::theme == 3) {   /* (slanted, a racing hand) */
            Graphics::ScopedSaveState ss(g);
            g.addTransform(AffineTransform::shear(-0.22f, 0.0f).translated(0.22f * name.getCentreY(), 0.0f));
            g.drawText(title, name, Justification::centred, false);
        } else
            g.drawText(title, name, Justification::centred, false);
    }
}

/* ---------------------------------------------------------------------------------- the coat --- */
/* The panel's finish (SOLARIS-23's): a black textured powder coat on steel, a dense, even field of tiny round bumps,
 * each about a panel unit across and lit from the upper left (a bright crown, a dark foot), the pigment's own grain
 * between them: at arm's length a soft matte black metal, close up a fine pebbling. Made at the pixel density it is
 * shown at (an 8K screen gets its own), kept per density, tiling seamlessly. */
static juce::Image makeCoat(float sc)
{
    using namespace juce;
    const int T = 512;
    std::vector<float> h((size_t)(T * T), 0.0f);
    Random rnd(7719);
    const float spacing = jmax(1.6f, 1.05f * sc);
    const int n = (int)((float)T / spacing);
    const float cell = (float)T / (float)n;
    for (int gy = 0; gy < n; gy++)
        for (int gx = 0; gx < n; gx++) {
            float cx = ((float)gx + 0.2f + 0.6f * rnd.nextFloat()) * cell, cy = ((float)gy + 0.2f + 0.6f * rnd.nextFloat()) * cell;
            float rad = cell * (0.42f + 0.18f * rnd.nextFloat()), amp = 0.7f + 0.5f * rnd.nextFloat();
            int x0 = (int)std::floor(cx - rad * 1.8f), x1 = (int)std::ceil(cx + rad * 1.8f);
            int y0 = (int)std::floor(cy - rad * 1.8f), y1 = (int)std::ceil(cy + rad * 1.8f);
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    float dx = ((float)x - cx) / rad, dy = ((float)y - cy) / rad, e = dx * dx + dy * dy;
                    if (e < 3.2f)
                        h[(size_t)(((y % T + T) % T) * T + ((x % T + T) % T))] += amp * std::exp(-e);
                }
        }
    Image im = swtd::picture(Image::ARGB, T, T, true);
    Image::BitmapData bd(im, Image::BitmapData::writeOnly);
    const float LX = -0.55f, LY = -0.68f, LZ = 0.48f, ln = std::sqrt(LX * LX + LY * LY + LZ * LZ);
    const float lx = LX / ln, ly = LY / ln, lz = LZ / ln, k = 0.9f;
    const float soft = jlimit(0.55f, 1.0f, sc * 0.5f);   /* (at one pixel a unit the bumps are pixels: quieter) */
    for (int y = 0; y < T; y++)
        for (int x = 0; x < T; x++) {
            float dx = h[(size_t)(y * T + (x + 1) % T)] - h[(size_t)(y * T + (x + T - 1) % T)];
            float dy = h[(size_t)(((y + 1) % T) * T + x)] - h[(size_t)(((y + T - 1) % T) * T + x)];
            float nx = -dx * k, ny = -dy * k, nl = std::sqrt(nx * nx + ny * ny + 1.0f);
            float v = (nx * lx + ny * ly + lz) / nl - lz + (rnd.nextFloat() - 0.5f) * 0.05f;
            Colour c = v > 0.0f ? Colour(0xffe8e6e0).withAlpha(soft * jmin(0.045f, v * 0.13f)) : Colours::black.withAlpha(soft * jmin(0.45f, -v * 0.8f));
            bd.setPixelColour(x, y, c);
        }
    return im;
}

void drawPanelFace(juce::Graphics &g, juce::Rectangle<float> r, float sc)
{
    /* TREEGONE's faceplate: brushed, anodised aluminium; a lamp above it to the left, its reflection seen only in a soft
     * patch; a little dust */
    using namespace juce;
    ignoreUnused(sc);
    const bool light = col::theme == 1;
    g.setGradientFill(ColourGradient(col::chassis.brighter(light ? 0.06f : 0.12f), r.getX(), r.getY(), col::chassis.darker(light ? 0.12f : 0.25f), r.getX(), r.getBottom(), false));
    g.fillRect(r);
    Random rnd(7319);
    if (col::theme == 4) {
        g.setGradientFill(ColourGradient(Colour(0xff32324a), r.getX(), r.getY(), Colour(0xff222234), r.getX(), r.getBottom(), false));
        g.fillRect(r);
        g.setColour(Colours::black.withAlpha(0.10f));      /* (a fine 2-pixel dither, as a 256-colour skin would show it) */
        for (float y = r.getY(); y < r.getBottom(); y += 2.0f)
            g.fillRect(r.getX(), y, r.getWidth(), 1.0f);
        /* the room's lamp, up left: its light falls on the face there, fading out across it */
        g.setGradientFill(ColourGradient(Colour(0xffe8e8ff).withAlpha(0.10f), r.getX() + r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.08f,
                                         Colour(0xffe8e8ff).withAlpha(0.0f), r.getX() + r.getWidth() * 0.62f, r.getY() + r.getHeight() * 0.7f, true));
        g.fillRect(r);
        for (int i = 0; i < 3; i++) {
            auto e = r.reduced((float)i);
            g.setColour(Colour(0xffb0b0cc).withAlpha(0.5f - 0.15f * (float)i));
            g.fillRect(e.getX(), e.getY(), e.getWidth(), 1.0f);
            g.fillRect(e.getX(), e.getY(), 1.0f, e.getHeight());
            g.setColour(Colours::black.withAlpha(0.8f - 0.2f * (float)i));
            g.fillRect(e.getX(), e.getBottom() - 1.0f, e.getWidth(), 1.0f);
            g.fillRect(e.getRight() - 1.0f, e.getY(), 1.0f, e.getHeight());
        }
        return;
    }
    if (col::theme == 3) {
        /* the night sky turning violet towards the bottom */
        g.setGradientFill(ColourGradient(Colour(0xff0d1236), r.getX(), r.getY(), Colour(0xff3a1550), r.getX(), r.getBottom(), false));
        g.fillRect(r);
        for (int i = 0; i < 260; i++) {   /* (stars) */
            float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight() * 0.85f, sz = 0.6f + rnd.nextFloat() * 1.3f;
            g.setColour(Colours::white.withAlpha(0.15f + rnd.nextFloat() * 0.45f));
            g.fillEllipse(x, y, sz, sz);
        }
        /* the horizon's grid, faint, along the bottom */
        float hz = r.getBottom() - r.getHeight() * 0.16f, cx = r.getCentreX();
        g.setGradientFill(ColourGradient(Colour(0xffff3a8a).withAlpha(0.0f), 0.0f, hz, Colour(0xffff3a8a).withAlpha(0.22f), 0.0f, r.getBottom(), false));
        for (int k = -24; k <= 24; k++)
            g.drawLine(cx + (float)k * 20.0f, hz, cx + (float)k * 110.0f, r.getBottom(), 1.0f);
        for (int k = 0; k < 7; k++) {
            float t = (float)k / 6.0f, y = hz + (r.getBottom() - hz) * t * t;
            g.drawLine(r.getX(), y, r.getRight(), y, 1.0f);
        }
        /* racing stripes, yellow, red, sky blue, across the lower right corner */
        const Colour st[3] = {Colour(0xffffc21f), Colour(0xffe5163a), Colour(0xff35a8ff)};
        for (int k = 0; k < 3; k++) {
            Path sp;
            float d = 112.0f - (float)k * 20.0f, x0 = r.getRight() - d, y0 = r.getBottom();
            sp.startNewSubPath(x0, y0);
            sp.lineTo(x0 + 13.0f, y0);
            sp.lineTo(r.getRight(), r.getBottom() - d + 13.0f);
            sp.lineTo(r.getRight(), r.getBottom() - d);
            sp.closeSubPath();
            g.setColour(st[k].withAlpha(0.85f));
            g.fillPath(sp);
        }
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.0f), r.getCentreX(), r.getCentreY(), Colours::black.withAlpha(0.35f), r.getX(), r.getY(), true));
        g.fillRect(r);
        return;
    }
    for (int i = 0; i < (int)(r.getHeight() * 7.0f); i++) {   /* (the brushing: fine horizontal strokes) */
        float y = r.getY() + rnd.nextFloat() * r.getHeight(), x = r.getX() + rnd.nextFloat() * r.getWidth() * 0.9f;
        float len = 60.0f + rnd.nextFloat() * r.getWidth() * 0.6f;
        g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(light ? 0.035f : 0.045f));
        g.fillRect(x, y, len, 0.6f);
    }
    {   /* the lamp's reflection, only where the plate faces it */
        float cx = r.getX() + r.getWidth() * 0.30f, cy = r.getY() + r.getHeight() * 0.08f;
        ColourGradient lamp(Colours::white.withAlpha(light ? 0.28f : 0.10f), cx, cy, Colours::white.withAlpha(0.0f), cx + r.getWidth() * 0.32f, cy + r.getHeight() * 0.3f, true);
        g.setGradientFill(lamp);
        g.fillRect(r);
    }
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.0f), r.getCentreX(), r.getCentreY(), Colours::black.withAlpha(light ? 0.16f : 0.30f),
                                     r.getX(), r.getY(), true));
    g.fillRect(r);
    for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 2600.0f); i++) {   /* (dust: a few motes, some catching the light) */
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        float sz = 0.5f + rnd.nextFloat() * 0.9f;
        g.setColour((light ? Colour(0xff6b6150) : Colours::white).withAlpha(0.10f + rnd.nextFloat() * 0.18f));
        g.fillEllipse(x, y, sz, sz);
    }
}

void drawPanelEdge(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    for (int i = 0; i < 4; i++) {        /* the sheet's folded edge: lit along the top, in shadow along the bottom */
        float a = 0.18f - 0.04f * (float)i;
        auto e = r.reduced((float)i + 0.5f);
        g.setColour(Colour(0xffdedcd6).withAlpha(a));
        g.drawLine(e.getX(), e.getY(), e.getRight(), e.getY(), 1.0f);
        g.setColour(Colours::black.withAlpha(a * 2.4f));
        g.drawLine(e.getX(), e.getBottom(), e.getRight(), e.getBottom(), 1.0f);
    }
}

/* A few years of use, over the print: the coat rubbed glossy round the knobs played most, light scuffs, fine
 * scratches (most along the hand's way across the panel), a few chips at the edges, the print worn thin in pin-holes.
 * Gentle: a cared-for instrument, not a relic. px: one screen pixel in panel units (hairlines a pixel wide). Fixed
 * seeds: the same panel every time. */
void drawWear(juce::Graphics &g, juce::Rectangle<float> r, float px, const std::vector<juce::Point<float>> &played)
{
    using namespace juce;
    Random rnd(4242);
    auto P = [&](float mx, float my) { return Point<float>(r.getX() + mx * r.getWidth(), r.getY() + my * r.getHeight()); };
    /* round the knobs played most: the coat polished in a ring, fine circular scratches from the fingers */
    for (auto c : played) {
        float rr = 30.0f + rnd.nextFloat() * 8.0f;
        ColourGradient cg(Colours::white.withAlpha(0.0f), c.x, c.y, Colours::white.withAlpha(0.0f), c.x + rr * 1.6f, c.y, true);
        cg.addColour(0.62, Colours::white.withAlpha(0.035f + 0.02f * rnd.nextFloat()));
        g.setGradientFill(cg);
        g.fillEllipse(Rectangle<float>(rr * 3.2f, rr * 3.2f).withCentre(c));
        for (int k = 0; k < 26; k++) {
            float a0 = rnd.nextFloat() * 6.283f, len = 0.3f + rnd.nextFloat() * 1.1f, rad = rr * (0.85f + rnd.nextFloat() * 0.6f);
            Path p;
            p.addCentredArc(c.x, c.y, rad, rad, 0.0f, a0, a0 + len, true);
            g.setColour(Colour(0xffcfccc4).withAlpha(0.05f + 0.07f * rnd.nextFloat()));
            g.strokePath(p, PathStrokeType(px));
        }
    }
    /* light scuffs */
    for (int i = 0; i < 9; i++) {
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        float w = 30.0f + rnd.nextFloat() * 120.0f, h = w * (0.2f + rnd.nextFloat() * 0.3f), ang = rnd.nextFloat() * 3.14f;
        Graphics::ScopedSaveState s(g);
        g.addTransform(AffineTransform::rotation(ang, c.x, c.y));
        float a = 0.025f + 0.04f * rnd.nextFloat();
        g.setGradientFill(ColourGradient(Colour(0xff8a8780).withAlpha(a), c.x, c.y, Colour(0xff8a8780).withAlpha(0.0f), c.x + w * 0.5f, c.y, true));
        g.fillEllipse(c.x - w * 0.5f, c.y - h * 0.5f, w, h);
        for (int k = 0; k < 10; k++) {
            float yy = c.y + (rnd.nextFloat() - 0.5f) * h * 0.8f, xx = c.x + (rnd.nextFloat() - 0.5f) * w * 0.6f;
            g.setColour(Colour(0xff9a968c).withAlpha(a * 0.9f));
            g.drawLine(xx - w * 0.2f, yy, xx + w * 0.2f, yy, px);
        }
    }
    /* fine scratches: a groove's shadow and its lit lip */
    for (int i = 0; i < 260; i++) {
        auto a = P(rnd.nextFloat(), rnd.nextFloat());
        float len = rnd.nextFloat() < 0.85f ? 4.0f + rnd.nextFloat() * 30.0f : 30.0f + rnd.nextFloat() * 120.0f;
        float ang = rnd.nextFloat() < 0.6f ? -0.3f + rnd.nextFloat() * 0.6f : rnd.nextFloat() * 3.14f;
        auto b = a + Point<float>(std::cos(ang), std::sin(ang)) * len;
        Path p;
        p.startNewSubPath(a);
        p.quadraticTo((a + b) * 0.5f + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * len * 0.15f, b);
        float w = px * (1.0f + rnd.nextFloat() * 0.6f);
        PathStrokeType st(w, PathStrokeType::curved, PathStrokeType::rounded);
        g.setColour(Colours::black.withAlpha(0.25f));
        g.strokePath(p, st, AffineTransform::translation(w * 0.7f, w * 0.7f));
        g.setColour(Colour(0xffc4c1b8).withAlpha(len > 50.0f ? 0.035f + 0.04f * rnd.nextFloat() : 0.05f + 0.1f * rnd.nextFloat()));
        g.strokePath(p, st);
    }
    /* a few chips at the edges, bare steel with a dark lip */
    for (int i = 0; i < 26; i++) {
        float t = rnd.nextFloat();
        int side = rnd.nextInt(2);
        Point<float> c = side == 0 ? P(t, 0.0f) : P(t, 1.0f);
        c.y += (side == 0 ? 1.0f : -1.0f) * rnd.nextFloat() * 3.0f;
        Path chip;
        int n = 7 + rnd.nextInt(4);
        float s = 0.8f + rnd.nextFloat() * rnd.nextFloat() * 3.5f;
        for (int k = 0; k < n; k++) {
            float a = (float)k / (float)n * 6.283f;
            auto q = c + Point<float>(std::cos(a), std::sin(a)) * s * (0.45f + rnd.nextFloat() * 0.7f);
            if (k)
                chip.lineTo(q);
            else
                chip.startNewSubPath(q);
        }
        chip.closeSubPath();
        g.setColour(Colours::black.withAlpha(0.5f));
        g.strokePath(chip, PathStrokeType(px * 1.4f));
        g.setGradientFill(ColourGradient(Colour(0xffc8c9c4), c.x - s, c.y - s, Colour(0xff626360), c.x + s, c.y + s, false));
        g.fillPath(chip);
    }
    /* the print worn: pin-holes of the coat over it */
    const int n = (int)(r.getWidth() * r.getHeight() * 0.0025f / jmax(0.25f, px));
    for (int i = 0; i < n; i++) {
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        float s = px * (0.8f + rnd.nextFloat() * 1.4f);
        g.setColour(Colour(0xff141416).withAlpha(0.5f + 0.5f * rnd.nextFloat()));
        g.fillEllipse(c.x, c.y, s, s * (0.6f + rnd.nextFloat() * 0.8f));
    }
}

/* a panel screw: a dome of dull steel, its slot worn a little by screwdrivers */
/* An end cheek of bead-blasted, dark anodised aluminium (TREEGONE's own, no wood): a fine vertical brushing, the lamp's
 * soft sheen down it, a polished chamfer on the edge towards the panel and on the outer edge, two countersunk screws, a
 * few hairline marks. right: which side (the chamfers mirrored) */
void drawMetalCheek(juce::Graphics &g, juce::Rectangle<float> r, bool right, int seed)
{
    using namespace juce;
    Random rnd(seed * 811 + 5);
    ColourGradient base(Colour(0xff4a4b4f), r.getX(), r.getY(), Colour(0xff26272a), r.getX(), r.getBottom(), false);
    base.addColour(0.35, Colour(0xff3d3e42));
    g.setGradientFill(base);
    g.fillRect(r);
    /* the brushing: fine vertical streaks, lighter and darker */
    for (int i = 0; i < (int)(r.getWidth() * 3.0f); i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth();
        float y0 = r.getY() + rnd.nextFloat() * r.getHeight() * 0.6f, len = r.getHeight() * (0.2f + 0.8f * rnd.nextFloat());
        bool lite = rnd.nextBool();
        g.setColour((lite ? Colours::white : Colours::black).withAlpha(lite ? 0.025f + 0.04f * rnd.nextFloat() : 0.06f + 0.08f * rnd.nextFloat()));
        g.fillRect(x, y0, 0.6f + 0.6f * rnd.nextFloat(), len);
    }
    /* the lamp's sheen: a broad soft band across the upper part, brighter on the left cheek (the lamp is up-left) */
    ColourGradient sheen(Colours::white.withAlpha(0.0f), r.getX(), r.getY() + r.getHeight() * 0.05f, Colours::white.withAlpha(0.0f), r.getX(),
                         r.getY() + r.getHeight() * 0.55f, false);
    sheen.addColour(0.35, Colours::white.withAlpha(right ? 0.05f : 0.11f));
    g.setGradientFill(sheen);
    g.fillRect(r);
    /* the chamfers: a bright polished edge where it meets the panel and on the outside, a dark seam beyond */
    float inner = right ? r.getX() : r.getRight(), outer = right ? r.getRight() : r.getX(), dir = right ? 1.0f : -1.0f;
    for (int i = 0; i < 3; i++) {
        float a = 0.38f - 0.11f * (float)i;
        g.setColour(Colour(0xffe8e6e0).withAlpha(a * (right ? 0.7f : 1.0f)));
        g.fillRect(Rectangle<float>(inner + dir * (1.0f + (float)i) - (right ? 0.0f : 1.0f), r.getY(), 1.0f, r.getHeight()));
        g.setColour(Colour(0xffe8e6e0).withAlpha(a * 0.5f));
        g.fillRect(Rectangle<float>(outer - dir * (2.0f + (float)i) - (right ? 1.0f : 0.0f), r.getY(), 1.0f, r.getHeight()));
    }
    g.setColour(Colours::black.withAlpha(0.7f));
    g.fillRect(Rectangle<float>(right ? r.getX() : r.getRight() - 1.0f, r.getY(), 1.0f, r.getHeight()));
    g.fillRect(Rectangle<float>(right ? r.getRight() - 1.0f : r.getX(), r.getY(), 1.0f, r.getHeight()));
    /* the top and bottom ends a hair darker (the edges rounded off) */
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.35f), 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 10.0f, false));
    g.fillRect(r.withHeight(10.0f));
    g.setGradientFill(ColourGradient(Colours::transparentBlack, 0, r.getBottom() - 12.0f, Colours::black.withAlpha(0.45f), 0, r.getBottom(), false));
    g.fillRect(r.withTop(r.getBottom() - 12.0f));
    /* a few hairline marks of use */
    for (int i = 0; i < 4; i++) {
        float x = r.getX() + 6.0f + rnd.nextFloat() * (r.getWidth() - 12.0f), y = r.getY() + 30.0f + rnd.nextFloat() * (r.getHeight() - 60.0f);
        float ang = -0.4f + rnd.nextFloat() * 0.8f, len = 4.0f + rnd.nextFloat() * 12.0f;
        g.setColour(Colours::white.withAlpha(0.10f + 0.08f * rnd.nextFloat()));
        g.drawLine(x, y, x + std::sin(ang) * len, y + std::cos(ang) * len, 0.6f);
    }
    /* two countersunk screws */
    for (float fy : {0.12f, 0.88f})
        drawScrew(g, {r.getCentreX(), r.getY() + r.getHeight() * fy}, 5.0f);
}

void drawScrew(juce::Graphics &g, juce::Point<float> c, float rr)
{
    using namespace juce;
    Random rnd((int64)(c.x * 13.0f + c.y * 7.0f));
    g.setColour(Colours::black.withAlpha(0.6f));
    g.fillEllipse(Rectangle<float>(rr * 2.3f, rr * 2.3f).withCentre(c.translated(0.4f, 0.7f)));
    ColourGradient hg(Colour(0xffd6d3cb), c.x - rr * 0.5f, c.y - rr * 0.6f, Colour(0xff3c3b38), c.x + rr, c.y + rr, true);
    hg.addColour(0.35, Colour(0xff95928a));
    g.setGradientFill(hg);
    g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c));
    float a = 0.4f + rnd.nextFloat();
    Path p;
    p.addRoundedRectangle(-rr * 0.75f, -rr * 0.13f, rr * 1.5f, rr * 0.26f, rr * 0.05f);
    g.setColour(Colour(0xff121212));
    g.fillPath(p, AffineTransform::rotation(a).translated(c));
    g.setColour(Colours::white.withAlpha(0.22f));
    g.strokePath(p, PathStrokeType(rr * 0.05f), AffineTransform::rotation(a).translated(c.translated(rr * 0.04f, rr * 0.06f)));
}

void drawWood(juce::Graphics &g, juce::Rectangle<float> r, int seed)
{
    using namespace juce;
    ColourGradient base(Colour(0xff4a2412), r.getX(), 0.0f, Colour(0xff3c1d0f), r.getRight(), 0.0f, false);
    base.addColour(0.35, Colour(0xff7a3e1f));
    base.addColour(0.7, Colour(0xff653319));
    g.setGradientFill(base);
    g.fillRect(r);
    Random rnd(seed);
    for (int i = 0; i < 34; i++) {
        float x0 = r.getX() + rnd.nextFloat() * r.getWidth(), amp = 1.0f + rnd.nextFloat() * 3.5f,
              f = 0.004f + rnd.nextFloat() * 0.01f, ph = rnd.nextFloat() * 6.28f;
        Path p;
        p.startNewSubPath(x0, r.getY());
        for (float y = r.getY(); y <= r.getBottom(); y += 12.0f)
            p.lineTo(x0 + amp * std::sin(y * f + ph) + 1.2f * std::sin(y * f * 3.7f + ph * 2.0f), y);
        bool dark = rnd.nextFloat() < 0.7f;
        g.setColour(dark ? Colour(0xff200d05).withAlpha(0.16f + 0.2f * rnd.nextFloat())
                         : Colour(0xffa86a40).withAlpha(0.10f + 0.12f * rnd.nextFloat()));
        g.strokePath(p, PathStrokeType(0.5f + rnd.nextFloat() * 1.6f));
    }
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), r.getX(), 0.0f, Colours::transparentWhite, r.getX() + r.getWidth() * 0.3f, 0.0f, false));
    g.fillRect(r);
}

void drawMaple(juce::Graphics &g, juce::Rectangle<float> r, int seed)
{
    using namespace juce;
    ColourGradient base(Colour(0xffc8a173), r.getX(), 0.0f, Colour(0xffb88f60), r.getRight(), 0.0f, false);
    base.addColour(0.4, Colour(0xffdcb98a));
    base.addColour(0.75, Colour(0xffcfa877));
    g.setGradientFill(base);
    g.fillRect(r);
    Random rnd(seed);
    for (int i = 0; i < 60; i++) {
        float x0 = r.getX() + rnd.nextFloat() * r.getWidth(), amp = 0.4f + rnd.nextFloat() * 1.2f, f = 0.002f + rnd.nextFloat() * 0.006f,
              ph = rnd.nextFloat() * 6.28f;
        Path p;
        p.startNewSubPath(x0, r.getY());
        for (float y = r.getY(); y <= r.getBottom(); y += 10.0f)
            p.lineTo(x0 + amp * std::sin(y * f + ph), y);
        bool dark = rnd.nextFloat() < 0.65f;
        g.setColour(dark ? Colour(0xff8a5e32).withAlpha(0.10f + 0.16f * rnd.nextFloat()) : Colour(0xfff2dcb4).withAlpha(0.10f + 0.12f * rnd.nextFloat()));
        g.strokePath(p, PathStrokeType(0.4f + rnd.nextFloat() * 1.2f));
    }
    /* the lacquer's sheen, the edges rounded off */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.22f), r.getX() + r.getWidth() * 0.3f, 0.0f, Colours::transparentWhite,
                                     r.getRight(), 0.0f, false));
    g.fillRect(r);
    g.setColour(Colours::black.withAlpha(0.35f));
    g.drawLine(r.getRight() - 0.5f, r.getY(), r.getRight() - 0.5f, r.getBottom(), 1.0f);
    g.drawLine(r.getX() + 0.5f, r.getY(), r.getX() + 0.5f, r.getBottom(), 1.0f);
}

/* the segments: a b c d e f g as bits 0..6 */
static int segOf(juce::juce_wchar ch)
{
    switch (juce::CharacterFunctions::toUpperCase(ch)) {
    case '0': case 'O': case 'D': return 0x3F;
    case '1': case 'I': return 0x06;
    case '2': case 'Z': return 0x5B;
    case '3': return 0x4F;
    case '4': return 0x66;
    case '5': case 'S': return 0x6D;
    case '6': case 'G': return 0x7D;
    case '7': return 0x07;
    case '8': case 'B': return 0x7F;
    case '9': return 0x6F;
    case 'A': return 0x77;
    case 'C': return 0x39;
    case 'E': return 0x79;
    case 'F': return 0x71;
    case 'H': case 'X': return 0x76;
    case 'J': return 0x1E;
    case 'K': return 0x75;
    case 'L': return 0x38;
    case 'M': case 'N': return 0x37;
    case 'P': return 0x73;
    case 'Q': return 0x67;
    case 'R': return 0x50;
    case 'T': return 0x78;
    case 'U': case 'V': case 'W': return 0x3E;
    case 'Y': return 0x6E;
    case '-': return 0x40;
    case '_': return 0x08;
    case '=': return 0x48;
    default: return 0;
    }
}

void drawSeg7(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &text, int n, float level)
{
    using namespace juce;
    g.setColour(Colour(0xff0b0303));
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(Colours::black);
    g.drawRoundedRectangle(r, 2.0f, 1.2f);
    /* the characters, right-aligned as the Trigon's */
    std::vector<int> segs;
    std::vector<bool> dots;
    for (int i = 0; i < text.length(); i++) {
        auto c = text[i];
        if (c == '.' && !segs.empty()) {
            dots.back() = true;
            continue;
        }
        segs.push_back(segOf(c));
        dots.push_back(false);
    }
    while ((int)segs.size() < n) {
        segs.insert(segs.begin(), 0);
        dots.insert(dots.begin(), false);
    }
    while ((int)segs.size() > n) {
        segs.pop_back();
        dots.pop_back();
    }
    auto in = r.reduced(r.getHeight() * 0.16f, r.getHeight() * 0.14f);
    float cw = in.getWidth() / (float)n, h = in.getHeight(), w = jmin(cw * 0.72f, h * 0.55f), t = jmax(1.6f, h * 0.11f);
    Colour on = col::accent, off = col::accentOff;
    for (int i = 0; i < n; i++) {
        float x = in.getX() + cw * (float)i + (cw - w) * 0.5f, y = in.getY(), sk = h * 0.08f;
        auto seg = [&](int k) {
            /* each segment a slanted bar (the display leans a little) */
            Point<float> a, b;
            float m = y + h * 0.5f;
            switch (k) {
            case 0: a = {x + t * 0.6f, y}; b = {x + w - t * 0.6f, y}; break;
            case 1: a = {x + w, y + t * 0.6f}; b = {x + w, m - t * 0.5f}; break;
            case 2: a = {x + w, m + t * 0.5f}; b = {x + w, y + h - t * 0.6f}; break;
            case 3: a = {x + t * 0.6f, y + h}; b = {x + w - t * 0.6f, y + h}; break;
            case 4: a = {x, m + t * 0.5f}; b = {x, y + h - t * 0.6f}; break;
            case 5: a = {x, y + t * 0.6f}; b = {x, m - t * 0.5f}; break;
            default: a = {x + t * 0.6f, m}; b = {x + w - t * 0.6f, m}; break;
            }
            auto lean = [&](Point<float> p) { return Point<float>(p.x + sk * (1.0f - (p.y - y) / h), p.y); };
            return Line<float>(lean(a), lean(b));
        };
        for (int k = 0; k < 7; k++) {
            bool lit = (segs[(size_t)i] >> k) & 1;
            auto ln = seg(k);
            if (lit && level > 0.0f) {
                g.setColour(on.withAlpha(0.22f * level));
                g.drawLine(ln, t * 2.6f);
                g.setColour(on.interpolatedWith(Colour(0xffffb090), 0.25f).withMultipliedAlpha(level));
                g.drawLine(ln, t);
            } else {
                g.setColour(off);
                g.drawLine(ln, t);
            }
        }
        if (dots[(size_t)i]) {
            g.setColour(on.withMultipliedAlpha(level));
            g.fillEllipse(x + w + t * 0.6f, y + h - t * 0.6f, t * 1.2f, t * 1.2f);
        }
    }
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.07f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(),
                                     r.getCentreY(), false));
    g.fillRoundedRectangle(r.reduced(1.0f), 2.0f);
}

void drawTag(juce::Graphics &g, juce::Rectangle<float> r)
{
    const juce::Image &tag = get().tag;
    if (tag.isNull())
        return;
    auto fit = juce::RectanglePlacement(juce::RectanglePlacement::centred).appliedTo(tag.getBounds().toFloat(), r);
    g.setColour(col::legend);
    g.drawImage(tag, fit, juce::RectanglePlacement::stretchToFit, true);
}
} // namespace rvui
