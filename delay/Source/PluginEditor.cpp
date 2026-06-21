#include "PluginEditor.h"


NFPythonDelayAudioProcessorEditor::NFPythonDelayAudioProcessorEditor (NFPythonDelayAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      audioProcessor (processor)
{
    delayTimeSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    delayTimeSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 92, 24);
    delayTimeSlider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour::fromRGB (40, 192, 132));
    delayTimeSlider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromRGB (70, 78, 88));
    delayTimeSlider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    delayTimeSlider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    delayTimeSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (delayTimeSlider);

    delayTimeLabel.setText ("Delay Time", juce::dontSendNotification);
    delayTimeLabel.setJustificationType (juce::Justification::centred);
    delayTimeLabel.setColour (juce::Label::textColourId, juce::Colour::fromRGB (160, 170, 184));
    delayTimeLabel.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    addAndMakeVisible (delayTimeLabel);

    delayTimeAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "delayTime", delayTimeSlider);

    setSize (360, 300);
}

void NFPythonDelayAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (21, 23, 26));

    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient {
        juce::Colour::fromRGB (43, 49, 57), bounds.getCentreX(), 0.0f,
        juce::Colour::fromRGB (21, 23, 26), bounds.getCentreX(), bounds.getBottom(),
        false
    };
    g.setGradientFill (gradient);
    g.fillRect (bounds);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawFittedText ("NF Python Delay", 0, 22, getWidth(), 30, juce::Justification::centred, 1);

    g.setColour (juce::Colour::fromRGB (90, 100, 112));
    g.drawFittedText ("fixed feedback / wet mix", 0, 54, getWidth(), 20, juce::Justification::centred, 1);
}

void NFPythonDelayAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (30);
    area.removeFromTop (58);

    delayTimeSlider.setBounds (area.removeFromTop (178).withSizeKeepingCentre (190, 178));
    delayTimeLabel.setBounds (area.removeFromTop (28));
}

