#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Dsp/MoogEngine.h"

class MoogProcessor : public juce::AudioProcessor
{
public:
    MoogProcessor();
    ~MoogProcessor() override = default;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MINIMOOG D"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.8; }

    int getNumPrograms() override { return 32; }
    int getCurrentProgram() override { return currentPatch.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- UI / preset API ----
    moog::Params readParams() const;
    void writeParams (const moog::Params& p);
    void loadPatch (int idx);
    void writePatch();
    void setManual (bool m);
    bool isManual() const { return manual.load(); }
    int  getCurrentPatchIndex() const { return currentPatch.load(); }
    const juce::String& getPatchName (int idx) const { return patchNames[(size_t) idx]; }
    bool isPatchUser (int idx) const { return userPatch[(size_t) idx]; }
    moog::Engine& getEngine() { return engine; }
    float uiKeyEnv (int note) const { return engine.keyEnvValue (note); }
    float uiModMeter() const { return engine.modMeterValue(); }
    int   uiActiveNote() const { return engine.activeNoteValue(); }
    float uiAmpLevel() const { return engine.ampLevel(); }
    float uiOverload() const { return engine.overloadLevel(); }

    void uiNoteOn (int note);
    void uiNoteOff (int note);
    void uiAllNotesOff();
    void uiSetPitchBend (float normalised);
    void uiSetModWheel (float normalised);
    float uiPitchBend() const { return pitchBendNorm.load(); }
    float uiModWheel() const { return modWheelNorm.load(); }

    moog::Engine engine;
    juce::AudioProcessorValueTreeState apvts;
    double fs = 48000.0;

private:
    void pushParams();
    void refreshPatchTable();

    std::array<moog::Params, 32> memory;
    std::array<bool, 32> userPatch {};
    std::array<juce::String, 32> patchNames;

    std::atomic<int>  currentPatch { 0 };
    std::atomic<bool> manual { false };
    std::atomic<float> pitchBendNorm { 0.0f };
    std::atomic<float> modWheelNorm { 0.0f };

    juce::SpinLock uiLock;
    juce::MidiBuffer uiMidi;
    juce::AudioBuffer<float> monoScratch;
    juce::AudioBuffer<float> extScratch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MoogProcessor)
};