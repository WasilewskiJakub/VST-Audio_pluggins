#include "PluginProcessor.h"
#include "PluginEditor.h"


namespace
{
float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db / 20.0f);
}

int readChoice (const juce::AudioProcessorValueTreeState& state, const char* id) noexcept
{
    if (const auto* value = state.getRawParameterValue (id))
        return static_cast<int> (std::round (value->load()));

    return 0;
}

float readFloat (const juce::AudioProcessorValueTreeState& state, const char* id, float fallback) noexcept
{
    if (const auto* value = state.getRawParameterValue (id))
        return value->load();

    return fallback;
}
} // namespace

AuroraTuneNFAudioProcessor::AuroraTuneNFAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AuroraTuneNFAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "mode", 1 },
        "Mode",
        juce::StringArray { "Manual", "Trap Hard", "Rap Tight", "Latin Minor", "Natural" },
        1));

    params.push_back (std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "key", 1 },
        "Key",
        juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" },
        9));

    params.push_back (std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "scale", 1 },
        "Scale",
        juce::StringArray { "Chromatic", "Major", "Natural Minor", "Harmonic Minor", "Minor Pentatonic" },
        2));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "retune", 1 },
        "Retune Speed",
        juce::NormalisableRange<float> { 0.0f, 120.0f, 0.1f, 0.45f },
        8.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "amount", 1 },
        "Amount",
        juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
        96.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "snap", 1 },
        "Snap",
        juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
        88.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "humanize", 1 },
        "Humanize",
        juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
        12.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "formant", 1 },
        "Formant Keep",
        juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
        55.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "polish", 1 },
        "Vocal Polish",
        juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
        46.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "inputGain", 1 },
        "Input Gain",
        juce::NormalisableRange<float> { -18.0f, 18.0f, 0.1f },
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "outputGain", 1 },
        "Output Gain",
        juce::NormalisableRange<float> { -18.0f, 18.0f, 0.1f },
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "a4", 1 },
        "A4 Tuning",
        juce::NormalisableRange<float> { 430.0f, 450.0f, 0.1f },
        440.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    return { params.begin(), params.end() };
}

const juce::String AuroraTuneNFAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AuroraTuneNFAudioProcessor::acceptsMidi() const
{
    return false;
}

bool AuroraTuneNFAudioProcessor::producesMidi() const
{
    return false;
}

bool AuroraTuneNFAudioProcessor::isMidiEffect() const
{
    return false;
}

double AuroraTuneNFAudioProcessor::getTailLengthSeconds() const
{
    return 0.04;
}

int AuroraTuneNFAudioProcessor::getNumPrograms()
{
    return 1;
}

int AuroraTuneNFAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AuroraTuneNFAudioProcessor::setCurrentProgram (int)
{
}

const juce::String AuroraTuneNFAudioProcessor::getProgramName (int)
{
    return {};
}

void AuroraTuneNFAudioProcessor::changeProgramName (int, const juce::String&)
{
}

void AuroraTuneNFAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    pitchEngine.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

void AuroraTuneNFAudioProcessor::releaseResources()
{
}

bool AuroraTuneNFAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    if (input != output)
        return false;

    return output == juce::AudioChannelSet::mono()
        || output == juce::AudioChannelSet::stereo();
}

nf::TuneParameters AuroraTuneNFAudioProcessor::readParameters() const noexcept
{
    nf::TuneParameters p;
    p.mode = static_cast<nf::TuneMode> (juce::jlimit (0, 4, readChoice (parameters, "mode")));
    p.key = juce::jlimit (0, 11, readChoice (parameters, "key"));
    p.scale = static_cast<nf::ScaleType> (juce::jlimit (0, 4, readChoice (parameters, "scale")));
    p.retuneMs = readFloat (parameters, "retune", 8.0f);
    p.amount = readFloat (parameters, "amount", 96.0f) / 100.0f;
    p.snap = readFloat (parameters, "snap", 88.0f) / 100.0f;
    p.humanize = readFloat (parameters, "humanize", 12.0f) / 100.0f;
    p.formant = readFloat (parameters, "formant", 55.0f) / 100.0f;
    p.polish = readFloat (parameters, "polish", 46.0f) / 100.0f;
    p.inputGain = dbToGain (readFloat (parameters, "inputGain", 0.0f));
    p.outputGain = dbToGain (readFloat (parameters, "outputGain", 0.0f));
    p.a4 = readFloat (parameters, "a4", 440.0f);
    return p;
}

void AuroraTuneNFAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalInputChannels = getTotalNumInputChannels();
    const auto totalOutputChannels = getTotalNumOutputChannels();

    for (auto channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    pitchEngine.processBlock (buffer, readParameters());
}

bool AuroraTuneNFAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AuroraTuneNFAudioProcessor::createEditor()
{
    return new AuroraTuneNFAudioProcessorEditor (*this);
}

void AuroraTuneNFAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AuroraTuneNFAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AuroraTuneNFAudioProcessor();
}

