#pragma once

#include <JuceHeader.h>
#include "PitchEngine.h"


class AuroraTuneNFAudioProcessor final : public juce::AudioProcessor
{
public:
    AuroraTuneNFAudioProcessor();
    ~AuroraTuneNFAudioProcessor() override = default;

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

    nf::PitchState getPitchState() const noexcept { return pitchEngine.getPitchState(); }
    nf::CpuPolicy getCpuPolicy() const noexcept { return pitchEngine.getCpuPolicy(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    nf::TuneParameters readParameters() const noexcept;

    nf::PitchCorrectionEngine pitchEngine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuroraTuneNFAudioProcessor)
};

