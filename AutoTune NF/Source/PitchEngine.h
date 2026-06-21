#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <cmath>
#include <memory>
#include <thread>
#include <vector>


namespace nf
{
enum class ScaleType
{
    chromatic = 0,
    major,
    naturalMinor,
    harmonicMinor,
    minorPentatonic
};

enum class TuneMode
{
    manual = 0,
    trapHard,
    rapTight,
    latinMinor,
    natural
};

struct TuneParameters
{
    int key = 0;
    ScaleType scale = ScaleType::naturalMinor;
    TuneMode mode = TuneMode::manual;
    float retuneMs = 12.0f;
    float amount = 1.0f;
    float snap = 1.0f;
    float humanize = 0.15f;
    float formant = 0.55f;
    float polish = 0.5f;
    float inputGain = 1.0f;
    float outputGain = 1.0f;
    float a4 = 440.0f;
};

struct PitchState
{
    float detectedHz = 0.0f;
    float targetHz = 0.0f;
    float correctionCents = 0.0f;
    float confidence = 0.0f;
    bool voiced = false;
};

struct CpuPolicy
{
    int hardwareThreads = 1;
    int workerThreads = 1;
    int analysisHop = 512;
    bool allowParallelChannels = false;

    static CpuPolicy detect (double sampleRate, int maxBlockSize, int channels);
};

class YinPitchDetector
{
public:
    void prepare (double newSampleRate, int newWindowSize);
    PitchState detect (const std::vector<float>& window, float a4) noexcept;

private:
    double sampleRate = 44100.0;
    int windowSize = 2048;
    std::vector<float> yin;
};

class DualGrainPitchShifter
{
public:
    void prepare (double newSampleRate);
    void reset();
    float processSample (float input, float ratio) noexcept;

private:
    float readInterpolated (float delaySamples) const noexcept;

    std::vector<float> buffer;
    int writePosition = 0;
    int bufferSize = 0;
    float phase = 0.0f;
    float smoothedRatio = 1.0f;
    float grainSamples = 960.0f;
    float minDelaySamples = 48.0f;
};

class OnePoleLowpass
{
public:
    void prepare (double sampleRate, float cutoffHz);
    void reset() noexcept { z = 0.0f; }
    float process (float x) noexcept;

private:
    float a = 0.0f;
    float z = 0.0f;
};

class OnePoleHighpass
{
public:
    void prepare (double sampleRate, float cutoffHz);
    void reset() noexcept
    {
        low = 0.0f;
    }
    float process (float x) noexcept;

private:
    OnePoleLowpass lowpass;
    float low = 0.0f;
};

class TinyNeuralPolish
{
public:
    void reset() noexcept;
    float process (float x, float amount) noexcept;

private:
    float envelope = 0.0f;
    float highMemory = 0.0f;
};

class VocalPolish
{
public:
    void prepare (double sampleRate);
    void reset();
    float processSample (float x, float amount) noexcept;

private:
    OnePoleHighpass airHighpass;
    TinyNeuralPolish neural;
    float envelope = 0.0f;
};

class PitchCorrectionEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize, int channels);
    void reset();

    void processBlock (juce::AudioBuffer<float>& buffer, const TuneParameters& params) noexcept;
    PitchState getPitchState() const noexcept;
    CpuPolicy getCpuPolicy() const noexcept { return cpuPolicy; }

private:
    float quantizeRatio (float detectedHz, const TuneParameters& params, float confidence) noexcept;
    void pushAnalysisSample (float sample, const TuneParameters& params) noexcept;
    static float midiFromHz (float hz, float a4) noexcept;
    static float hzFromMidi (float midi, float a4) noexcept;
    static float nearestScaleMidi (float midi, int key, ScaleType scale) noexcept;
    static bool noteInScale (int semitone, int key, ScaleType scale) noexcept;
    void processChannelRange (juce::AudioBuffer<float>& buffer, int startChannel, int endChannel, int numSamples, float ratio, const TuneParameters& params) noexcept;

    double currentSampleRate = 44100.0;
    int numChannels = 0;
    int analysisWindowSize = 2048;
    int analysisWrite = 0;
    int samplesUntilAnalysis = 0;

    CpuPolicy cpuPolicy;
    YinPitchDetector detector;
    std::vector<float> analysisRing;
    std::vector<float> analysisScratch;
    std::vector<DualGrainPitchShifter> shifters;
    std::vector<OnePoleLowpass> dryLowpasses;
    std::vector<OnePoleLowpass> wetLowpasses;
    std::vector<VocalPolish> polishers;

    float correctionRatio = 1.0f;
    float pitchConfidence = 0.0f;
    PitchState pitchState;
};
} // namespace nf

