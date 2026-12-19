/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* FR4NKY, the plugin: the engine (dsp/) behind the host's parameters (one per engine parameter), MIDI in (notes, the
 * wheels, sustain, CC 74 round the CUTOFF knob), the factory monsters as the host's programs and the user's own as
 * files (FR4NKY/Presets in the user's application data). */
#pragma once
#include "Engine.h"
#include "SwtdMidiLearn.h"
#include "SwtdCommunity.h"
#include "Presets.h"
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

/* MIDI notes on this channel play the touch plates (SOLARIUM's VCOs) instead of the voices */
constexpr int PLATES_CHANNEL = 2;

class Fr4nkyProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    Fr4nkyProcessor();
    ~Fr4nkyProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "FR4NKY"; }
    fk::Stage2 &stage2() { return engine.stage2; }   /* (the panel's touch plates) */
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return fk::presetCount(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override { return fk::preset(index).name; }
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the parameters */
    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int p) const { return params[(size_t)p]; }
    float value(int p) const { return raw[(size_t)p]->load(); }
    void setValue(int p, float plain);

    /* presets: the factory's and the user's own (files) */
    juce::String presetName{"Init Patch"};
    std::atomic<int> presetSerial{0};                 /* (the editor: a preset came in) */
    juce::File userPresetDir() const;
    juce::Array<juce::File> userPresets() const;
    void loadFactory(int i);
    juce::String presetNeeds(int i) const;
    static int presetPartsNeeded(int i);
    static constexpr int OPEN_PRESETS = 4;   /* (INIT and the first three)*/
    bool loadUser(const juce::File &f);
    bool saveUser(const juce::String &name);
    /* SHARE: the patch and the last 10 seconds of what it played, as two files in a folder of their own (for the
       Discord forum #presets); false and why, when there is nothing to share */
    bool share(juce::File &wav, juce::File &patch, juce::String &why, const juce::String &category = {});
    /* COMMUNITY (SwtdCommunity.h): a preset from the bank on trial, then back to the sound before (or kept) */
    swtd::community::Preview community;
    bool audition(const juce::String &xml, const juce::String &name);
    void endTrial(bool keep);
    static constexpr double SHARE_SECONDS = 10.0;
    void stepPreset(int d);                           /* the arrows: through the factory's, then the user's */

    /* the editor's size, kept with the project */
    std::atomic<float> uiScale{1.0f};
    bool uiScaleSet = false;
    /* for the panel */
    std::atomic<int> voicesOn{0};
    std::atomic<float> lfoNow{0.0f}, compGr{0.0f}, outLevel{0.0f};
    bool asleep = false, wasPlaying = false;   /* (audio thread only: the sleep when nothing sounds) */
    int quietSamples = 0;
    double lastSig = -1.0;
    std::vector<float> recL, recR;                  /* (the last 10 seconds out, round and round) */
    std::atomic<int> recW{0};
    double recRate = 48000.0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    fk::Engine engine;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    int currentProgram = 0;
    int userIndex = -1;
    juce::ValueTree trial;                            /* (the sound before a COMMUNITY trial) */
    juce::String trialName;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Fr4nkyProcessor)
};
