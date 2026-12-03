/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* A picture of the editor (a PNG), without a window: for checking the panel's drawing.
 *   Fr4nkyShot out.png [scale] [preset] [param=value ...] */
#include "PluginEditor.h"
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
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, scale);
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat().writeImageToStream(img, os);
    std::printf("wrote %s (%dx%d)\n", out.toRawUTF8(), img.getWidth(), img.getHeight());
    return 0;
}
