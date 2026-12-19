/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include "Loot.h"
#include "PluginEditor.h"

/* the lab's loot (src/Loot.h): what unlocks what */
const fk::Loot::Prize &fk::Loot::prize(int i)
{
    using L = fk::Loot;
    /* the order they come in (easy first); OSC/FILTER choices: 0 PROBLEM 6, 1 TREEGONE, 2 PIPAPO, 3 KONSEQUENT 73,
       4 DURST, 5 YR-1998 / F1VE, 6 SOLARIUM-23A / CRUISE, 7 DR34MLESS / MATRATZE */
    static const Prize P[N] = {
        {"POLY MOD + PROBLEM 6 FILTER", "change a part", L::SWAPS, 1, {{fk::PM_SRC, 1}, {fk::FLT_SRC, 0}, {-1, 0}}},
        {"F1VE LO-FI", "save a preset", L::SAVED, 1, {{fk::LF_SRC, 1}, {-1, 0}}},
        {"TREEGONE OSC + FILTER", "use every part you start with", L::STARTERS, 10, {{fk::OSC_SRC, 1}, {fk::FLT_SRC, 1}, {-1, 0}}},
        {"CRUISE DELAY", "share a patch (SHARE)", L::SHARED, 1, {{fk::DL_SRC, 1}, {-1, 0}}},
        {"DROHNE", "5 minutes in the lab", L::LAB_MIN, 5, {{fk::DR_SRC, fk::DR_DROHNE}, {-1, 0}}},
        {"PIPAPO FILTER + CHORUS", "save 3 presets", L::SAVED, 3, {{fk::FLT_SRC, 2}, {fk::CH_SRC, 1}, {-1, 0}}},
        {"F1VE MOD, FILTER, CHORUS + PLATE", "change parts 10 times", L::SWAPS, 10, {{fk::MOD_SRC, 1}, {fk::FLT_SRC, 5}, {fk::CH_SRC, 3}, {fk::RV_SRC, 2}}},
        {"TIMEZONE", "5 minutes on one patch", L::PATCH_MIN, 5, {{fk::RV_SRC, 3}, {-1, 0}}},
        {"KONSEQUENT 73 OSCILLATORS", "15 minutes in the lab", L::LAB_MIN, 15, {{fk::OSC_SRC, 3}, {-1, 0}}},
        {"YR-1998 OSCILLATORS", "save 5 presets", L::SAVED, 5, {{fk::OSC_SRC, 5}, {-1, 0}}},
        {"DURST OSC + FILTER", "30 minutes in the lab", L::LAB_MIN, 30, {{fk::OSC_SRC, 4}, {fk::FLT_SRC, 4}, {-1, 0}}},
        {"SOLARIUM FX + DRONE", "share 3 patches", L::SHARED, 3, {{fk::SX_SRC, 1}, {fk::DR_SRC, fk::DR_SOLARIUM}, {-1, 0}}},
        {"FIKH-ST + CRUISE FILTER", "45 minutes in the lab", L::LAB_MIN, 45, {{fk::DR_SRC, fk::DR_FIKH}, {fk::FLT_SRC, 6}, {-1, 0}}},
        {"MATRATZE FILTER", "change parts 25 times", L::SWAPS, 25, {{fk::FLT_SRC, 7}, {-1, 0}}},
        {"DR34MLESS OSCILLATORS", "60 minutes in the lab", L::LAB_MIN, 60, {{fk::OSC_SRC, 7}, {-1, 0}}},
        {"THE BRIDE", "a secret code", L::SECRET, 1, {{fk::DR_SRC, fk::DR_BRIDE}, {-1, 0}}}};
    return P[juce::jlimit(0, N - 1, i)];
}

const fk::Loot::Part &fk::Loot::starter(int i)
{
    static const Part S[NSTART] = {{fk::OSC_SRC, 0}, {fk::OSC_SRC, 2}, {fk::OSC_SRC, 6}, {fk::FLT_SRC, 3}, {fk::CH_SRC, 2},
                                   {fk::RV_SRC, 1}, {fk::RV_SRC, 4}, {fk::DS_SRC, 1}, {fk::MS_SRC, 1}, {fk::DR_SRC, fk::DR_COLLAPSE}};
    return S[juce::jlimit(0, NSTART - 1, i)];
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
    community.prepare(sampleRate);
    recRate = sampleRate;
    recL.assign((size_t)(sampleRate * SHARE_SECONDS) + 1, 0.0f);
    recR.assign(recL.size(), 0.0f);
    recW = 0;
}

void Fr4nkyProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd;
    for (int p = 0; p < NP; p++)
        engine.setParam(p, raw[(size_t)p]->load());
    bool playing = false;
    if (auto *ph = getPlayHead())   /* (the host's tempo: the drones that run in time, COLLAPSE's pattern) */
        if (auto pos = ph->getPosition()) {
            playing = pos->getIsPlaying();
            engine.stage2.tempo(pos->getBpm().orFallback(120.0), pos->getPpqPosition().orFallback(0.0), playing);
        }
    const int n = buffer.getNumSamples();
    community.process(buffer, midi);   /* (COMMUNITY: a preset on trial plays its phrase) */
    /* asleep when nothing has sounded for a few seconds: no work at all until a note, a knob or the transport moves */
    double sig = 0.0;
    for (int p = 0; p < NP; p++)
        sig += (double)raw[(size_t)p]->load() * (double)(p + 1);
    const bool platesHeld = engine.stage2.platesDown.load() != 0;   /* (the touch plates played with the mouse: no MIDI, so they wake it themselves) */
    if (!midi.isEmpty() || sig != lastSig || playing != wasPlaying || platesHeld || community.playing()) {
        asleep = false;
        quietSamples = 0;
    }
    lastSig = sig, wasPlaying = playing;
    if (asleep) {
        buffer.clear();
        voicesOn = 0;
        outLevel = 0.0f;
        return;
    }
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
        if (midiLearn.handle(msg, *this, false))   /* a learned CC comes first */
            continue;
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
    community.mixDemo(buffer);   /* (COMMUNITY: another synth's demo clip) */
    voicesOn = engine.voicesSounding();
    lfoNow = engine.lfoShown();
    compGr = engine.compReduction();
    outLevel = buffer.getMagnitude(0, 0, n);
    if (outLevel < 1.0e-5f && voicesOn == 0 && !platesHeld) {
        quietSamples += n;
        if (quietSamples > (int)(getSampleRate() * 3.0))
            asleep = true;
    } else
        quietSamples = 0;
    if (const int size = (int)recL.size(); size > 0) {   /* (for SHARE) */
        int w = recW.load();
        for (int i = 0; i < n; i++) {
            recL[(size_t)w] = L[i];
            recR[(size_t)w] = R[i];
            if (++w >= size)
                w = 0;
        }
        recW.store(w);
    }
}

void Fr4nkyProcessor::setValue(int p, float plain)
{
    if (auto *pr = param(p)) {
        swtd::gestureBegin(pr);
        pr->setValueNotifyingHost(pr->convertTo0to1(plain));
        swtd::gestureEnd(pr);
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
    auto a = userPresetDir().findChildFiles(juce::File::findFiles, true, "*.fr4nky");   /* (Community/ too) */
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

/* COMMUNITY: a preset from the bank on trial (only its knob values), the sound from before kept to go back to */
bool Fr4nkyProcessor::audition(const juce::String &text, const juce::String &name)
{
    auto xml = juce::XmlDocument::parse(text);
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
        return false;
    if (!trial.isValid()) {
        trial = apvts.copyState();
        trialName = presetName;
    }
    auto st = juce::ValueTree::fromXml(*xml);
    for (int p = 0; p < NP; p++) {
        auto child = st.getChildWithProperty("id", info(p).id);
        setValue(p, child.isValid() ? (float)child.getProperty("value") : info(p).def);
    }
    presetName = name;
    ++presetSerial;
    return true;
}

void Fr4nkyProcessor::endTrial(bool keep)
{
    if (!trial.isValid())
        return;
    if (!keep) {
        for (int p = 0; p < NP; p++) {
            auto child = trial.getChildWithProperty("id", info(p).id);
            if (child.isValid())
                setValue(p, (float)child.getProperty("value"));
        }
        presetName = trialName;
    }
    trial = {};
    ++presetSerial;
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

bool Fr4nkyProcessor::share(juce::File &wav, juce::File &patch, juce::String &why, const juce::String &category)
{
    const int size = (int)recL.size();
    if (size == 0) {
        why = "The audio isn't running yet.";
        return false;
    }
    /* the ring in order, oldest first; the silence before and after cut away */
    const int w = recW.load();
    juce::AudioBuffer<float> a(2, size);
    for (int i = 0; i < size; i++) {
        const int k = (w + i) % size;
        a.setSample(0, i, recL[(size_t)k]);
        a.setSample(1, i, recR[(size_t)k]);
    }
    auto loud = [&](int i) { return std::fabs(a.getSample(0, i)) > 3.0e-4f || std::fabs(a.getSample(1, i)) > 3.0e-4f; };
    int b = 0, e = size;
    while (b < e && !loud(b))
        b++;
    while (e > b && !loud(e - 1))
        e--;
    if (e - b < (int)(recRate * 0.3)) {
        why = "Nothing to hear yet: play your patch for a few seconds, then press SHARE.";
        return false;
    }
    const int fade = juce::jmin((int)(recRate * 0.01), (e - b) / 4);
    juce::AudioBuffer<float> out(2, e - b);
    for (int c = 0; c < 2; c++) {
        out.copyFrom(c, 0, a, c, b, e - b);
        out.applyGainRamp(c, 0, fade, 0.0f, 1.0f);
        out.applyGainRamp(c, e - b - fade, fade, 1.0f, 0.0f);
    }
    auto name = juce::File::createLegalFileName(presetName.trim());
    if (name.isEmpty())
        name = "My monster";
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("FR4NKY Shares")
                   .getChildFile(name + juce::Time::getCurrentTime().formatted(" %Y-%m-%d %H%M%S"));
    if (!dir.createDirectory()) {
        why = "Couldn't make the folder " + dir.getFullPathName();
        return false;
    }
    patch = dir.getChildFile(name + ".fr4nky");
    auto xml = apvts.copyState().createXml();
    if (xml != nullptr && category.isNotEmpty())
        xml->setAttribute("swtdCategory", category);   /* (the COMMUNITY browser's category) */
    if (xml == nullptr || !xml->writeTo(patch)) {
        why = "Couldn't write the patch.";
        return false;
    }
    wav = dir.getChildFile(name + ".wav");
    std::unique_ptr<juce::OutputStream> os(wav.createOutputStream());
    juce::WavAudioFormat fmt;
    std::unique_ptr<juce::AudioFormatWriter> wr;
    if (os != nullptr)
        wr.reset(fmt.createWriterFor(os.get(), recRate, 2, 24, {}, 0));
    if (wr == nullptr) {
        why = "Couldn't write the recording.";
        return false;
    }
    os.release();   /* (the writer owns the stream now) */
    wr->writeFromAudioSampleBuffer(out, 0, out.getNumSamples());
    juce::SharedResourcePointer<fk::Loot> loot;      /* (the lab's loot counts it) */
    loot->sharedPatch();
    return true;
}

/* the factory monsters: INIT and the first three open in a fresh lab, one more with every second part unlocked
   (empty: open; else what is still missing) */
int Fr4nkyProcessor::presetPartsNeeded(int i) { return i < OPEN_PRESETS ? 0 : (i - OPEN_PRESETS + 1) * 2; }
juce::String Fr4nkyProcessor::presetNeeds(int i) const
{
    juce::SharedResourcePointer<fk::Loot> loot;
    const int more = presetPartsNeeded(i) - loot->wonCount();
    return more <= 0 ? juce::String() : "unlock " + juce::String(more) + " more part" + (more > 1 ? "s" : "");
}

void Fr4nkyProcessor::stepPreset(int d)
{
    auto users = userPresets();
    const int nf = presetCount(), total = nf + users.size();
    int at = userIndex >= 0 ? nf + userIndex : currentProgram;
    for (int k = 0; k < total; k++) {   /* (past the locked ones) */
        at = ((at + d) % total + total) % total;
        if (at >= nf || presetNeeds(at).isEmpty())
            break;
    }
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
    midiLearn.save(st, *this);
    if (auto xml = st.createXml())
        copyXmlToBinary(*xml, destData);
}

void Fr4nkyProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
        return;
    auto st = juce::ValueTree::fromXml(*xml);
    midiLearn.load(st, *this);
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
