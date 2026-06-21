#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"


class NFPythonDelayAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit NFPythonDelayAudioProcessorEditor (NFPythonDelayAudioProcessor&);
    ~NFPythonDelayAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    NFPythonDelayAudioProcessor& audioProcessor;

    juce::Slider delayTimeSlider;
    juce::Label delayTimeLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> delayTimeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NFPythonDelayAudioProcessorEditor)
};

