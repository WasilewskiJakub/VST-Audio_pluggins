#pragma once

#include <JuceHeader.h>


class NFPythonDelayAudioProcessor final : public juce::AudioProcessor
{
public:
    NFPythonDelayAudioProcessor();
    ~NFPythonDelayAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void resizeDelayBuffer (int channels, double sampleRate);

    std::vector<std::vector<float>> delayBuffer;
    int delayBufferSamples = 0;
    int writePosition = 0;
    double currentSampleRate = 44100.0;

    static constexpr float fixedFeedback = 0.35f;
    static constexpr float fixedMix = 0.45f;
    static constexpr double maxDelaySeconds = 2.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NFPythonDelayAudioProcessor)
};

