#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"


class AuroraTuneNFAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit AuroraTuneNFAudioProcessorEditor (AuroraTuneNFAudioProcessor&);
    ~AuroraTuneNFAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void addKnob (juce::Slider& slider, juce::Label& label, const juce::String& text);

    AuroraTuneNFAudioProcessor& audioProcessor;

    juce::ComboBox modeBox;
    juce::ComboBox keyBox;
    juce::ComboBox scaleBox;

    juce::Slider retuneSlider;
    juce::Slider amountSlider;
    juce::Slider snapSlider;
    juce::Slider humanizeSlider;
    juce::Slider formantSlider;
    juce::Slider polishSlider;
    juce::Slider inputSlider;
    juce::Slider outputSlider;

    juce::Label retuneLabel;
    juce::Label amountLabel;
    juce::Label snapLabel;
    juce::Label humanizeLabel;
    juce::Label formantLabel;
    juce::Label polishLabel;
    juce::Label inputLabel;
    juce::Label outputLabel;
    juce::Label statusLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboBoxAttachment> modeAttachment;
    std::unique_ptr<ComboBoxAttachment> keyAttachment;
    std::unique_ptr<ComboBoxAttachment> scaleAttachment;
    std::unique_ptr<SliderAttachment> retuneAttachment;
    std::unique_ptr<SliderAttachment> amountAttachment;
    std::unique_ptr<SliderAttachment> snapAttachment;
    std::unique_ptr<SliderAttachment> humanizeAttachment;
    std::unique_ptr<SliderAttachment> formantAttachment;
    std::unique_ptr<SliderAttachment> polishAttachment;
    std::unique_ptr<SliderAttachment> inputAttachment;
    std::unique_ptr<SliderAttachment> outputAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuroraTuneNFAudioProcessorEditor)
};

