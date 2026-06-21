#include "PluginEditor.h"


namespace
{
void styleCombo (juce::ComboBox& box)
{
    box.setColour (juce::ComboBox::backgroundColourId, juce::Colour::fromRGB (28, 32, 37));
    box.setColour (juce::ComboBox::outlineColourId, juce::Colour::fromRGB (76, 86, 98));
    box.setColour (juce::ComboBox::textColourId, juce::Colours::white);
    box.setColour (juce::ComboBox::arrowColourId, juce::Colour::fromRGB (47, 196, 141));
}
} // namespace

AuroraTuneNFAudioProcessorEditor::AuroraTuneNFAudioProcessorEditor (AuroraTuneNFAudioProcessor& processorRef)
    : AudioProcessorEditor (&processorRef),
      audioProcessor (processorRef)
{
    modeBox.addItemList ({ "Manual", "Trap Hard", "Rap Tight", "Latin Minor", "Natural" }, 1);
    keyBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleBox.addItemList ({ "Chromatic", "Major", "Natural Minor", "Harmonic Minor", "Minor Pentatonic" }, 1);

    for (auto* box : { &modeBox, &keyBox, &scaleBox })
    {
        styleCombo (*box);
        addAndMakeVisible (*box);
    }

    addKnob (retuneSlider, retuneLabel, "Retune");
    addKnob (amountSlider, amountLabel, "Amount");
    addKnob (snapSlider, snapLabel, "Snap");
    addKnob (humanizeSlider, humanizeLabel, "Humanize");
    addKnob (formantSlider, formantLabel, "Formant");
    addKnob (polishSlider, polishLabel, "Polish");
    addKnob (inputSlider, inputLabel, "Input");
    addKnob (outputSlider, outputLabel, "Output");

    statusLabel.setJustificationType (juce::Justification::centred);
    statusLabel.setColour (juce::Label::textColourId, juce::Colour::fromRGB (161, 172, 185));
    statusLabel.setFont (juce::FontOptions (13.0f));
    addAndMakeVisible (statusLabel);

    modeAttachment = std::make_unique<ComboBoxAttachment> (audioProcessor.parameters, "mode", modeBox);
    keyAttachment = std::make_unique<ComboBoxAttachment> (audioProcessor.parameters, "key", keyBox);
    scaleAttachment = std::make_unique<ComboBoxAttachment> (audioProcessor.parameters, "scale", scaleBox);
    retuneAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "retune", retuneSlider);
    amountAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "amount", amountSlider);
    snapAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "snap", snapSlider);
    humanizeAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "humanize", humanizeSlider);
    formantAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "formant", formantSlider);
    polishAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "polish", polishSlider);
    inputAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "inputGain", inputSlider);
    outputAttachment = std::make_unique<SliderAttachment> (audioProcessor.parameters, "outputGain", outputSlider);

    setSize (720, 420);
    startTimerHz (12);
}

void AuroraTuneNFAudioProcessorEditor::addKnob (juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 82, 22);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour::fromRGB (47, 196, 141));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromRGB (66, 74, 84));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colour::fromRGB (161, 172, 185));
    label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (label);
}

void AuroraTuneNFAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (16, 18, 21));

    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient {
        juce::Colour::fromRGB (38, 45, 52), bounds.getCentreX(), 0.0f,
        juce::Colour::fromRGB (16, 18, 21), bounds.getCentreX(), bounds.getBottom(),
        false
    };
    gradient.addColour (0.52, juce::Colour::fromRGB (21, 24, 29));
    g.setGradientFill (gradient);
    g.fillRect (bounds);

    g.setColour (juce::Colour::fromRGB (47, 196, 141));
    g.fillRoundedRectangle (24.0f, 24.0f, 5.0f, 42.0f, 2.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawFittedText ("AuroraTune NF", 42, 20, 300, 34, juce::Justification::centredLeft, 1);

    g.setColour (juce::Colour::fromRGB (161, 172, 185));
    g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText ("CPU vocal tuner / rap and latino trap chain", 44, 52, 360, 20, juce::Justification::centredLeft, 1);

    g.setColour (juce::Colour::fromRGB (42, 48, 56));
    g.drawLine (24.0f, 92.0f, static_cast<float> (getWidth() - 24), 92.0f, 1.0f);
}

void AuroraTuneNFAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (82);

    auto top = area.removeFromTop (48);
    modeBox.setBounds (top.removeFromLeft (220).reduced (0, 6));
    top.removeFromLeft (12);
    keyBox.setBounds (top.removeFromLeft (96).reduced (0, 6));
    top.removeFromLeft (12);
    scaleBox.setBounds (top.removeFromLeft (200).reduced (0, 6));

    area.removeFromTop (12);

    auto grid = area.removeFromTop (220);
    const auto knobWidth = grid.getWidth() / 4;
    const auto knobHeight = grid.getHeight() / 2;

    std::array<std::pair<juce::Slider*, juce::Label*>, 8> controls {{
        { &retuneSlider, &retuneLabel },
        { &amountSlider, &amountLabel },
        { &snapSlider, &snapLabel },
        { &humanizeSlider, &humanizeLabel },
        { &formantSlider, &formantLabel },
        { &polishSlider, &polishLabel },
        { &inputSlider, &inputLabel },
        { &outputSlider, &outputLabel },
    }};

    for (size_t i = 0; i < controls.size(); ++i)
    {
        const auto row = static_cast<int> (i / 4);
        const auto col = static_cast<int> (i % 4);
        auto cell = juce::Rectangle<int> (
            grid.getX() + col * knobWidth,
            grid.getY() + row * knobHeight,
            knobWidth,
            knobHeight).reduced (8);

        controls[i].first->setBounds (cell.removeFromTop (82).withSizeKeepingCentre (100, 82));
        controls[i].second->setBounds (cell.removeFromTop (24));
    }

    statusLabel.setBounds (area.removeFromBottom (32));
}

void AuroraTuneNFAudioProcessorEditor::timerCallback()
{
    const auto pitch = audioProcessor.getPitchState();
    const auto cpu = audioProcessor.getCpuPolicy();

    juce::String text;
    if (pitch.voiced)
    {
        text << "Pitch " << juce::String (pitch.detectedHz, 1) << " Hz"
             << "  ->  " << juce::String (pitch.targetHz, 1) << " Hz"
             << "  /  " << juce::String (pitch.correctionCents, 1) << " cents"
             << "  /  confidence " << juce::String (pitch.confidence * 100.0f, 0) << "%";
    }
    else
    {
        text << "Waiting for voiced vocal";
    }

    text << "  /  CPU " << cpu.workerThreads << " worker budget, hop " << cpu.analysisHop;
    statusLabel.setText (text, juce::dontSendNotification);
}

