#include <functional>
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* A picture of the editor (a PNG), without a window: for checking the panel's drawing.
 *   Fr4nkyShot out.png [scale] [preset] [param=value ...] */
#include "PluginEditor.h"
#include "Loot.h"
#include "PluginProcessor.h"
#include <cstdlib>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "shot.png";
    float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
    Fr4nkyProcessor proc;
    proc.loadFactory(argc > 3 ? std::atoi(argv[3]) : 0);
    for (int i = 4; i < argc; i++) {          /* param=value (plain) */
        juce::String a(argv[i]);
        for (int p = 0; p < fk::NP; p++)
            if (a.upToFirstOccurrenceOf("=", false, false) == fk::info(p).id)
                proc.setValue(p, a.fromFirstOccurrenceOf("=", false, false).getFloatValue());
    }
    proc.setPlayConfigDetails(0, 2, 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);
    juce::AudioBuffer<float> buf(2, 512);
    float peak = 0.0f;
    for (int b = 0; b < 120; b++) {
        juce::MidiBuffer m;
        if (b == 2)
            for (int n : {48, 55, 60, 64})
                m.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8)100), 10);
        if (b == 90)
            for (int n : {48, 55, 60, 64})
                m.addEvent(juce::MidiMessage::noteOff(1, n), 0);
        buf.clear();
        proc.processBlock(buf, m);
        peak = juce::jmax(peak, buf.getMagnitude(0, 512));
    }
    if (std::getenv("FR4NKY_LOOT")) {   /* what a fresh lab offers, slot by slot, and the prizes in order */
        juce::SharedResourcePointer<fk::Loot> loot;
        for (int sp : {fk::OSC_SRC, fk::FLT_SRC, fk::PM_SRC, fk::MOD_SRC, fk::DS_SRC, fk::CH_SRC, fk::LF_SRC, fk::DL_SRC, fk::RV_SRC, fk::SX_SRC, fk::MS_SRC, fk::DR_SRC}) {
            const auto &in = fk::info(sp);
            std::printf("%-14s", in.name);
            for (int c = 0; c <= (int)in.hi; c++)
                std::printf(" %s%s", in.choices[c], loot->locked(sp, c) ? "(L)" : "");
            std::printf("\n");
        }
        for (int i = 0; i < fk::Loot::N; i++)
            std::printf("%2d %-40s %-28s %s\n", i, fk::Loot::prize(i).part, fk::Loot::prize(i).how, loot->progress(i).toRawUTF8());
        for (int i = 0; i < fk::presetCount(); i++)
            std::printf("preset %2d %-22s %s\n", i, fk::preset(i).name, proc.presetNeeds(i).toRawUTF8());
        return 0;
    }
    if (std::getenv("FR4NKY_SHARE")) {   /* SHARE's two files */
        juce::File w, pt;
        juce::String why;
        bool ok = proc.share(w, pt, why);
        std::printf("share %d %s | %s (%lld bytes) | %s\n", ok, why.toRawUTF8(), w.getFullPathName().toRawUTF8(), (long long)w.getSize(), pt.getFullPathName().toRawUTF8());
        proc.prepareToPlay(48000.0, 512);   /* (cleared: nothing played) */
        ok = proc.share(w, pt, why);
        std::printf("silent %d %s\n", ok, why.toRawUTF8());
        return 0;
    }
    juce::MemoryBlock st;
    proc.getStateInformation(st);
    proc.setStateInformation(st.getData(), (int)st.getSize());
    std::printf("processed: peak %.3f, state %d bytes\n", peak, (int)st.getSize());
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    ed->setSize(Fr4nkyPanel::W, Fr4nkyPanel::H);
    for (auto *c : ed->getChildren())
        if (auto *pn = dynamic_cast<Fr4nkyPanel *>(c)) {
            for (auto *l : pn->live)
                l->poll();
            pn->timerCallbackForShot();
        }
    if (const char *sw = std::getenv("FR4NKY_SWITCH")) {   /* a slot's donor changed with the panel open: "ch_src=3" */
        juce::String a(sw);
        for (int p = 0; p < fk::NP; p++)
            if (a.upToFirstOccurrenceOf("=", false, false) == fk::info(p).id)
                proc.param(p)->setValueNotifyingHost(proc.param(p)->convertTo0to1(a.fromFirstOccurrenceOf("=", false, false).getFloatValue()));
        for (auto *c : ed->getChildren())
            if (auto *pn = dynamic_cast<Fr4nkyPanel *>(c))
                pn->timerCallbackForShot();
    }
    if (std::getenv("FR4NKY_WATCH")) {   /* a knob moved by the host: its value box shows */
        for (auto *c : ed->getChildren())
            if (auto *pn = dynamic_cast<Fr4nkyPanel *>(c)) {
                proc.param(fk::F_CUT)->setValueNotifyingHost(0.2f);
                pn->timerCallbackForShot();
            }
    }
    if (std::getenv("FR4NKY_COMMUNITY")) {   /* the COMMUNITY window (the banks kept from last time, offline) */
        if (auto *fe = dynamic_cast<Fr4nkyEditor *>(ed.get()))
            fe->openCommunity();
        juce::MessageManager::getInstance()->runDispatchLoopUntil(3000);
    }
    if (std::getenv("FR4NKY_TIPS")) {   /* every control's tooltip: the manual's line, or what is missing */
        swtd::Tips *tp = nullptr;
        for (auto *c : ed->getChildren())
            if (auto *t = dynamic_cast<swtd::Tips *>(c)) tp = t;
        if (tp == nullptr) { std::printf("no tips\n"); return 1; }
        std::function<void(juce::Component &)> walk = [&](juce::Component &c) {
            for (auto *ch : c.getChildren()) {
                if (ch->isVisible() && ch != tp) {
                    auto t = tp->getTipFor(*ch);
                    if (t.isNotEmpty()) std::printf("%s\n", t.replace("\n", "  |  ").toRawUTF8());
                }
                walk(*ch);
            }
        };
        walk(*ed);
        return 0;
    }
    if (const char *bn = std::getenv("FR4NKY_BANNER")) {   /* the unlock banner, at full light */
        for (auto *c : ed->getChildren())
            if (auto *pn = dynamic_cast<Fr4nkyPanel *>(c))
                pn->showBannerForShot(fk::Loot::prize(std::atoi(bn)).part, fk::Loot::prize(std::atoi(bn)).how);
    }
    if (const char *cc = std::getenv("FR4NKY_CHEAT")) {   /* a code typed in the ? menu, its notice at full light */
        for (auto *c : ed->getChildren())
            if (auto *pn = dynamic_cast<Fr4nkyPanel *>(c)) {
                pn->cheat(cc);
                pn->showBannerForShot({}, {});
            }
    }
    if (std::getenv("FR4NKY_PERF")) {   /* what a frame costs: the whole panel, and the parts that move while playing */
        juce::Image im(juce::Image::RGB, (int)(Fr4nkyPanel::W * scale), (int)(Fr4nkyPanel::H * scale), true);
        auto run = [&](const char *name, juce::Rectangle<int> r) {
            for (int pass = 0; pass < 2; pass++) {
                double t0 = juce::Time::getMillisecondCounterHiRes();
                for (int i = 0; i < 20; i++) {
                    juce::Graphics g(im);
                    g.addTransform(juce::AffineTransform::scale(scale));
                    g.reduceClipRegion(r);
                    ed->paintEntireComponent(g, true);
                }
                if (pass)
                    std::printf("%-8s %4dx%-4d %.2f ms\n", name, r.getWidth(), r.getHeight(), (juce::Time::getMillisecondCounterHiRes() - t0) / 20);
            }
        };
        run("full", ed->getLocalBounds());
        run("gauge", {1150, 16, 120, 54});
        run("grille", {1282, 12, 316, 60});
        run("spark", {400, 400, 64, 64});
        return 0;
    }
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, scale);
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat().writeImageToStream(img, os);
    std::printf("wrote %s (%dx%d)\n", out.toRawUTF8(), img.getWidth(), img.getHeight());
    return 0;
}
