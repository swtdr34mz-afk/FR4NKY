/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "PluginProcessor.h"
#include "Loot.h"
#include "PluginEditor.h"

/* the lab's loot (src/Loot.h): what unlocks what */
const fk::Loot::Prize &fk::Loot::prize(int i)
{
    static const Prize P[N] = {{fk::DR_SRC, fk::DR_DROHNE, "DROHNE", "fit 5 different parts"},
                               {fk::FLT_SRC, 3, "KONSEQUENT 73 FILTER", "save 5 presets"},
                               {fk::OSC_SRC, 5, "YR-1998 OSCILLATORS", "save 10 presets"},
                               {fk::RV_SRC, 3, "TIMEZONE", "10 minutes on one patch"},
                               {fk::DR_SRC, fk::DR_FIKH, "FIKH-ST", "20 minutes in the lab"}};
    return P[juce::jlimit(0, N - 1, i)];
}

using namespace fk;

juce::AudioProcessorValueTreeState::ParameterLayout Fr4nkyProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NP; p++) {
        const auto &i = info(p);
        juce::ParameterID id{i.id, 1};
        switch (i.kind) {
        case K_CHOICE: {
            juce::StringArray c;
            for (int k = 0; k <= (int)i.hi; k++)
                c.add(i.choices ? i.choices[k] : juce::String(k + 1));
            l.add(std::make_unique<juce::AudioParameterChoice>(id, i.name, c, (int)i.def));
            break;
        }
        case K_SWITCH:   /* (a choice of two: its value comes back from the saved state exactly as it was) */
            l.add(std::make_unique<juce::AudioParameterChoice>(id, i.name, juce::StringArray{"OFF", "ON"}, i.def >= 0.5f ? 1 : 0));
            break;
        case K_INT:
            l.add(std::make_unique<juce::AudioParameterInt>(id, i.name, (int)i.lo, (int)i.hi, (int)i.def));
            break;
        default:
            l.add(std::make_unique<juce::AudioParameterFloat>(id, i.name, juce::NormalisableRange<float>(i.lo, i.hi), i.def));
            break;
        }
    }
    return l;
}

Fr4nkyProcessor::Fr4nkyProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "FR4NKY", layout())
{
    for (int p = 0; p < NP; p++) {
        params.push_back(apvts.getParameter(info(p).id));
        raw.push_back(apvts.getRawParameterValue(info(p).id));
    }
    loadFactory(0);
}

bool Fr4nkyProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Fr4nkyProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, juce::jmax(samplesPerBlock, 512));
}

void Fr4nkyProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd;
    for (int p = 0; p < NP; p++)
        engine.setParam(p, raw[(size_t)p]->load());
    const int n = buffer.getNumSamples();
    float *L = buffer.getWritePointer(0), *R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    std::vector<float> scratch;
    if (R == nullptr) {
        scratch.assign((size_t)n, 0.0f);
        R = scratch.data();
    }
    int pos = 0;
    auto renderTo = [&](int end) {
        while (pos < end) {
            int m = juce::jmin(end - pos, 512);
            engine.render(L + pos, R + pos, m);
            pos += m;
        }
    };
    for (const auto meta : midi) {
        const auto msg = meta.getMessage();
        renderTo(juce::jlimit(0, n, meta.samplePosition));
        if (msg.getChannel() == PLATES_CHANNEL && (msg.isNoteOn() || msg.isNoteOff()))   /* the touch plates' own channel */
            engine.stage2.plateNote(msg.getNoteNumber(), msg.isNoteOn() ? msg.getFloatVelocity() : 0.0f);
        else if (msg.isNoteOn())
            engine.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            engine.noteOff(msg.getNoteNumber());
        else if (msg.isPitchWheel())
            engine.bend((float)(msg.getPitchWheelValue() - 8192) / 8192.0f);
        else if (msg.isSustainPedalOn())
            engine.sustain(true);
        else if (msg.isSustainPedalOff())
            engine.sustain(false);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            engine.allOff();
        else if (msg.isController()) {
            if (msg.getControllerNumber() == 1)
                engine.modWheel((float)msg.getControllerValue() / 127.0f);
            else if (msg.getControllerNumber() == 74)   /* (round the CUTOFF knob: it never blocks it) */
                engine.cutoffCC((float)msg.getControllerValue() / 127.0f);
        }
    }
    renderTo(n);
    voicesOn = engine.voicesSounding();
    lfoNow = engine.lfoShown();
    compGr = engine.compReduction();
    outLevel = buffer.getMagnitude(0, 0, n);
}

void Fr4nkyProcessor::setValue(int p, float plain)
{
    if (auto *pr = param(p)) {
        pr->beginChangeGesture();
        pr->setValueNotifyingHost(pr->convertTo0to1(plain));
        pr->endChangeGesture();
    }
}

/* ------------------------------------------------------------------ presets --- */
void Fr4nkyProcessor::loadFactory(int i)
{
    i = juce::jlimit(0, presetCount() - 1, i);
    const auto &pr = preset(i);
    for (int p = 0; p < NP; p++)
        setValue(p, pr.v[p]);
    currentProgram = i;
    userIndex = -1;
    presetName = pr.name;
    ++presetSerial;
}

void Fr4nkyProcessor::setCurrentProgram(int index) { loadFactory(index); }

juce::File Fr4nkyProcessor::userPresetDir() const
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("FR4NKY").getChildFile("Presets");
}

juce::Array<juce::File> Fr4nkyProcessor::userPresets() const
{
    auto a = userPresetDir().findChildFiles(juce::File::findFiles, false, "*.fr4nky");
    a.sort();
    return a;
}

bool Fr4nkyProcessor::loadUser(const juce::File &f)
{
    auto xml = juce::XmlDocument::parse(f);
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
        return false;
    auto st = juce::ValueTree::fromXml(*xml);
    for (int p = 0; p < NP; p++) {
        auto child = st.getChildWithProperty("id", info(p).id);
        setValue(p, child.isValid() ? (float)child.getProperty("value") : info(p).def);
    }
    presetName = f.getFileNameWithoutExtension();
    userIndex = userPresets().indexOf(f);
    ++presetSerial;
    return true;
}

bool Fr4nkyProcessor::saveUser(const juce::String &name)
{
    auto clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty())
        return false;
    userPresetDir().createDirectory();
    auto f = userPresetDir().getChildFile(clean + ".fr4nky");
    auto xml = apvts.copyState().createXml();
    if (xml == nullptr || !xml->writeTo(f))
        return false;
    presetName = clean;
    userIndex = userPresets().indexOf(f);
    ++presetSerial;
    juce::SharedResourcePointer<fk::Loot> loot;      /* (the lab's loot counts it) */
    loot->savedPreset();
    return true;
}

void Fr4nkyProcessor::stepPreset(int d)
{
    auto users = userPresets();
    const int nf = presetCount(), total = nf + users.size();
    int at = userIndex >= 0 ? nf + userIndex : currentProgram;
    at = ((at + d) % total + total) % total;
    if (at < nf)
        loadFactory(at);
    else
        loadUser(users[at - nf]);
}

/* -------------------------------------------------------------------- state --- */
void Fr4nkyProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto st = apvts.copyState();
    st.setProperty("uiScale", (double)uiScale.load(), nullptr);
    st.setProperty("uiScaleSet", uiScaleSet, nullptr);
    st.setProperty("presetName", presetName, nullptr);
    if (auto xml = st.createXml())
        copyXmlToBinary(*xml, destData);
}

void Fr4nkyProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
        return;
    auto st = juce::ValueTree::fromXml(*xml);
    apvts.replaceState(st);
    if (st.hasProperty("uiScale")) {
        uiScale = (float)(double)st.getProperty("uiScale");
        uiScaleSet = (bool)st.getProperty("uiScaleSet", false);
    }
    presetName = st.getProperty("presetName", presetName).toString();
    ++presetSerial;
}

juce::AudioProcessorEditor *Fr4nkyProcessor::createEditor() { return new Fr4nkyEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Fr4nkyProcessor(); }
