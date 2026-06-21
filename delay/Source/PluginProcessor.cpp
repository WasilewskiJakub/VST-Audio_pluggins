#include "PluginProcessor.h"
#include "PluginEditor.h"


NFPythonDelayAudioProcessor::NFPythonDelayAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout NFPythonDelayAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "delayTime", 1 },
        "Delay Time",
        juce::NormalisableRange<float> { 40.0f, 900.0f, 1.0f, 0.55f },
        320.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    return { params.begin(), params.end() };
}

const juce::String NFPythonDelayAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool NFPythonDelayAudioProcessor::acceptsMidi() const
{
    return false;
}

bool NFPythonDelayAudioProcessor::producesMidi() const
{
    return false;
}

bool NFPythonDelayAudioProcessor::isMidiEffect() const
{
    return false;
}

double NFPythonDelayAudioProcessor::getTailLengthSeconds() const
{
    return maxDelaySeconds;
}

int NFPythonDelayAudioProcessor::getNumPrograms()
{
    return 1;
}

int NFPythonDelayAudioProcessor::getCurrentProgram()
{
    return 0;
}

void NFPythonDelayAudioProcessor::setCurrentProgram (int)
{
}

const juce::String NFPythonDelayAudioProcessor::getProgramName (int)
{
    return {};
}

void NFPythonDelayAudioProcessor::changeProgramName (int, const juce::String&)
{
}

void NFPythonDelayAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    resizeDelayBuffer (juce::jmax (1, getTotalNumOutputChannels()), sampleRate);
}

void NFPythonDelayAudioProcessor::releaseResources()
{
}

bool NFPythonDelayAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    if (input != output)
        return false;

    return output == juce::AudioChannelSet::mono()
        || output == juce::AudioChannelSet::stereo();
}

void NFPythonDelayAudioProcessor::resizeDelayBuffer (int channels, double sampleRate)
{
    delayBufferSamples = juce::jmax (1, static_cast<int> (std::round (sampleRate * maxDelaySeconds)));
    delayBuffer.assign (static_cast<size_t> (channels), std::vector<float> (static_cast<size_t> (delayBufferSamples + 1), 0.0f));
    writePosition = 0;
}

void NFPythonDelayAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalInputChannels = getTotalNumInputChannels();
    const auto totalOutputChannels = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();

    for (auto channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear (channel, 0, numSamples);

    if (delayBuffer.empty() || delayBufferSamples <= 0 || static_cast<int> (delayBuffer.size()) < totalOutputChannels)
        resizeDelayBuffer (juce::jmax (1, totalOutputChannels), currentSampleRate);

    const auto* delayTimeParam = parameters.getRawParameterValue ("delayTime");
    const auto delayMs = delayTimeParam != nullptr ? delayTimeParam->load() : 320.0f;
    const auto delaySamples = juce::jlimit (1, delayBufferSamples, static_cast<int> (std::round ((delayMs / 1000.0f) * static_cast<float> (currentSampleRate))));

    constexpr auto feedback = fixedFeedback;
    constexpr auto wet = fixedMix;
    constexpr auto dry = 1.0f - fixedMix;
    const auto delayBufferLength = delayBufferSamples + 1;

    for (int channel = 0; channel < totalInputChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer (channel);
        auto& channelDelayBuffer = delayBuffer[static_cast<size_t> (channel)];
        auto localWritePosition = writePosition;

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto readPosition = (localWritePosition - delaySamples + delayBufferLength) % delayBufferLength;
            const auto delayed = channelDelayBuffer[static_cast<size_t> (readPosition)];
            const auto input = channelData[sample];

            channelDelayBuffer[static_cast<size_t> (localWritePosition)] = input + delayed * feedback;
            channelData[sample] = input * dry + delayed * wet;

            localWritePosition = (localWritePosition + 1) % delayBufferLength;
        }
    }

    writePosition = (writePosition + numSamples) % delayBufferLength;
}

bool NFPythonDelayAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* NFPythonDelayAudioProcessor::createEditor()
{
    return new NFPythonDelayAudioProcessorEditor (*this);
}

void NFPythonDelayAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void NFPythonDelayAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NFPythonDelayAudioProcessor();
}

