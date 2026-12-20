#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

class MoogProcessor;

class MoogEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MoogEditor (MoogProcessor& processor);
    ~MoogEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void setExtOpen (bool shouldOpen);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MoogEditor)
};