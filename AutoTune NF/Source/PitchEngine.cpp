#include "PitchEngine.h"


namespace nf
{
namespace
{
constexpr float pi = juce::MathConstants<float>::pi;

float clamp01 (float v) noexcept
{
    return juce::jlimit (0.0f, 1.0f, v);
}

float fastTanh (float x) noexcept
{
    return std::tanh (x);
}
} // namespace

CpuPolicy CpuPolicy::detect (double sampleRate, int maxBlockSize, int channels)
{
    CpuPolicy policy;

    const auto hw = std::max (1u, std::thread::hardware_concurrency());
    policy.hardwareThreads = static_cast<int> (hw);

    const auto reservedForDaw = hw >= 12 ? 3u : (hw >= 6 ? 2u : 1u);
    const auto usable = hw > reservedForDaw ? hw - reservedForDaw : 1u;
    policy.workerThreads = static_cast<int> (std::max (1u, std::min (usable / 2u + usable % 2u, 8u)));

    if (sampleRate > 96000.0)
        policy.analysisHop = 1024;
    else if (maxBlockSize <= 128)
        policy.analysisHop = 384;
    else
        policy.analysisHop = 512;

    policy.allowParallelChannels = channels >= 4 && maxBlockSize >= 512 && policy.workerThreads > 1;
    return policy;
}

void YinPitchDetector::prepare (double newSampleRate, int newWindowSize)
{
    sampleRate = newSampleRate;
    windowSize = newWindowSize;
    const auto maxTau = juce::jlimit (64, windowSize - 2, static_cast<int> (sampleRate / 70.0));
    yin.assign (static_cast<size_t> (maxTau + 1), 0.0f);
}

PitchState YinPitchDetector::detect (const std::vector<float>& window, float a4) noexcept
{
    PitchState state;
    if (static_cast<int> (window.size()) < windowSize || yin.size() < 4)
        return state;

    const auto minTau = juce::jlimit (2, static_cast<int> (yin.size()) - 2, static_cast<int> (sampleRate / 950.0));
    const auto maxTau = juce::jlimit (minTau + 2, static_cast<int> (yin.size()) - 1, static_cast<int> (sampleRate / 70.0));
    const auto limit = juce::jmax (64, windowSize - maxTau - 1);

    float rms = 0.0f;
    for (int i = 0; i < windowSize; ++i)
        rms += window[static_cast<size_t> (i)] * window[static_cast<size_t> (i)];

    rms = std::sqrt (rms / static_cast<float> (windowSize));
    if (rms < 0.006f)
        return state;

    yin[0] = 1.0f;
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        float sum = 0.0f;
        for (int i = 0; i < limit; ++i)
        {
            const auto delta = window[static_cast<size_t> (i)] - window[static_cast<size_t> (i + tau)];
            sum += delta * delta;
        }
        yin[static_cast<size_t> (tau)] = sum;
    }

    float runningSum = 0.0f;
    int tauEstimate = -1;
    float bestValue = 1.0f;
    constexpr float threshold = 0.16f;

    for (int tau = 1; tau <= maxTau; ++tau)
    {
        runningSum += yin[static_cast<size_t> (tau)];
        const auto cmnd = runningSum > 0.0f
            ? yin[static_cast<size_t> (tau)] * static_cast<float> (tau) / runningSum
            : 1.0f;

        yin[static_cast<size_t> (tau)] = cmnd;

        if (tau >= minTau && cmnd < bestValue)
        {
            bestValue = cmnd;
            tauEstimate = tau;
        }

        if (tau >= minTau && cmnd < threshold)
        {
            tauEstimate = tau;
            while (tau + 1 <= maxTau && yin[static_cast<size_t> (tau + 1)] < yin[static_cast<size_t> (tau)])
                ++tau;
            tauEstimate = tau;
            bestValue = yin[static_cast<size_t> (tau)];
            break;
        }
    }

    if (tauEstimate <= 0 || bestValue > 0.62f)
        return state;

    auto betterTau = static_cast<float> (tauEstimate);
    if (tauEstimate > 1 && tauEstimate < maxTau)
    {
        const auto left = yin[static_cast<size_t> (tauEstimate - 1)];
        const auto center = yin[static_cast<size_t> (tauEstimate)];
        const auto right = yin[static_cast<size_t> (tauEstimate + 1)];
        const auto denom = left - 2.0f * center + right;
        if (std::abs (denom) > 1.0e-6f)
            betterTau += 0.5f * (left - right) / denom;
    }

    state.detectedHz = static_cast<float> (sampleRate) / betterTau;
    state.confidence = clamp01 (1.0f - bestValue);
    state.voiced = state.detectedHz >= 70.0f && state.detectedHz <= 950.0f && state.confidence > 0.38f;
    state.targetHz = state.detectedHz;
    state.correctionCents = 0.0f;

    if (a4 <= 0.0f)
        state.voiced = false;

    return state;
}

void DualGrainPitchShifter::prepare (double newSampleRate)
{
    grainSamples = juce::jlimit (384.0f, 1536.0f, static_cast<float> (newSampleRate * 0.018));
    minDelaySamples = juce::jlimit (24.0f, 96.0f, static_cast<float> (newSampleRate * 0.0015));
    bufferSize = static_cast<int> (std::ceil (grainSamples * 2.0f + minDelaySamples + 16.0f));
    buffer.assign (static_cast<size_t> (bufferSize), 0.0f);
    reset();
}

void DualGrainPitchShifter::reset()
{
    std::fill (buffer.begin(), buffer.end(), 0.0f);
    writePosition = 0;
    phase = 0.0f;
    smoothedRatio = 1.0f;
}

float DualGrainPitchShifter::readInterpolated (float delaySamples) const noexcept
{
    auto readPosition = static_cast<float> (writePosition) - delaySamples;
    while (readPosition < 0.0f)
        readPosition += static_cast<float> (bufferSize);

    const auto index0 = static_cast<int> (readPosition) % bufferSize;
    const auto index1 = (index0 + 1) % bufferSize;
    const auto frac = readPosition - std::floor (readPosition);

    return buffer[static_cast<size_t> (index0)]
        + (buffer[static_cast<size_t> (index1)] - buffer[static_cast<size_t> (index0)]) * frac;
}

float DualGrainPitchShifter::processSample (float input, float ratio) noexcept
{
    if (buffer.empty())
        return input;

    ratio = juce::jlimit (0.5f, 2.0f, ratio);
    smoothedRatio += (ratio - smoothedRatio) * 0.0025f;

    buffer[static_cast<size_t> (writePosition)] = input;

    if (std::abs (smoothedRatio - 1.0f) < 0.0008f)
    {
        writePosition = (writePosition + 1) % bufferSize;
        return input;
    }

    const auto delta = std::abs (smoothedRatio - 1.0f);
    phase += juce::jlimit (0.00002f, 0.08f, delta / grainSamples);
    if (phase >= 1.0f)
        phase -= 1.0f;

    auto readGrain = [&] (float p) noexcept
    {
        if (p >= 1.0f)
            p -= 1.0f;

        const auto delay = smoothedRatio >= 1.0f
            ? minDelaySamples + (1.0f - p) * grainSamples
            : minDelaySamples + p * grainSamples;

        const auto window = 0.5f - 0.5f * std::cos (2.0f * pi * p);
        return std::array<float, 2> { readInterpolated (delay), window };
    };

    const auto g1 = readGrain (phase);
    const auto g2 = readGrain (phase + 0.5f);
    const auto weight = juce::jmax (0.0001f, g1[1] + g2[1]);
    const auto shifted = (g1[0] * g1[1] + g2[0] * g2[1]) / weight;

    writePosition = (writePosition + 1) % bufferSize;
    return shifted;
}

void OnePoleLowpass::prepare (double sampleRate, float cutoffHz)
{
    const auto x = std::exp (-2.0f * pi * cutoffHz / static_cast<float> (sampleRate));
    a = juce::jlimit (0.0f, 0.9999f, x);
    reset();
}

float OnePoleLowpass::process (float x) noexcept
{
    z = x + a * (z - x);
    return z;
}

void OnePoleHighpass::prepare (double sampleRate, float cutoffHz)
{
    lowpass.prepare (sampleRate, cutoffHz);
    reset();
}

float OnePoleHighpass::process (float x) noexcept
{
    low = lowpass.process (x);
    return x - low;
}

void TinyNeuralPolish::reset() noexcept
{
    envelope = 0.0f;
    highMemory = 0.0f;
}

float TinyNeuralPolish::process (float x, float amount) noexcept
{
    amount = clamp01 (amount);
    envelope += (std::abs (x) - envelope) * 0.0025f;
    const auto high = x - highMemory;
    highMemory += (x - highMemory) * 0.12f;

    const auto h0 = fastTanh (1.28f * x + 0.42f * high - 0.18f * envelope);
    const auto h1 = fastTanh (-0.72f * x + 0.84f * high + 0.31f * envelope);
    const auto h2 = fastTanh (0.22f * x - 0.35f * high + 0.86f * envelope);
    const auto color = 0.44f * h0 - 0.22f * h1 + 0.16f * h2;

    return x + amount * 0.10f * fastTanh (color);
}

void VocalPolish::prepare (double sampleRate)
{
    airHighpass.prepare (sampleRate, 5200.0f);
    reset();
}

void VocalPolish::reset()
{
    airHighpass.reset();
    neural.reset();
    envelope = 0.0f;
}

float VocalPolish::processSample (float x, float amount) noexcept
{
    amount = clamp01 (amount);
    if (amount <= 0.001f)
        return x;

    envelope += (std::abs (x) - envelope) * 0.004f;

    const auto threshold = 0.20f;
    auto gain = 1.0f;
    if (envelope > threshold)
    {
        const auto over = envelope / threshold;
        gain = std::pow (over, -0.32f * amount);
    }

    auto y = x * gain;
    const auto drive = 1.0f + amount * 1.8f;
    y = fastTanh (y * drive) / fastTanh (drive);

    const auto air = airHighpass.process (y);
    y += air * amount * 0.18f;
    y = neural.process (y, amount);

    return juce::jlimit (-1.5f, 1.5f, y);
}

void PitchCorrectionEngine::prepare (double sampleRate, int maxBlockSize, int channels)
{
    currentSampleRate = sampleRate;
    numChannels = juce::jmax (1, channels);
    cpuPolicy = CpuPolicy::detect (sampleRate, maxBlockSize, channels);

    analysisWindowSize = sampleRate > 96000.0 ? 4096 : 2048;
    analysisRing.assign (static_cast<size_t> (analysisWindowSize), 0.0f);
    analysisScratch.assign (static_cast<size_t> (analysisWindowSize), 0.0f);
    analysisWrite = 0;
    samplesUntilAnalysis = cpuPolicy.analysisHop;
    detector.prepare (sampleRate, analysisWindowSize);

    shifters.resize (static_cast<size_t> (numChannels));
    dryLowpasses.resize (static_cast<size_t> (numChannels));
    wetLowpasses.resize (static_cast<size_t> (numChannels));
    polishers.resize (static_cast<size_t> (numChannels));

    for (int channel = 0; channel < numChannels; ++channel)
    {
        shifters[static_cast<size_t> (channel)].prepare (sampleRate);
        dryLowpasses[static_cast<size_t> (channel)].prepare (sampleRate, 2400.0f);
        wetLowpasses[static_cast<size_t> (channel)].prepare (sampleRate, 2400.0f);
        polishers[static_cast<size_t> (channel)].prepare (sampleRate);
    }

    reset();
}

void PitchCorrectionEngine::reset()
{
    std::fill (analysisRing.begin(), analysisRing.end(), 0.0f);
    std::fill (analysisScratch.begin(), analysisScratch.end(), 0.0f);
    analysisWrite = 0;
    samplesUntilAnalysis = cpuPolicy.analysisHop;
    correctionRatio = 1.0f;
    pitchConfidence = 0.0f;
    pitchState = {};

    for (auto& shifter : shifters)
        shifter.reset();
    for (auto& filter : dryLowpasses)
        filter.reset();
    for (auto& filter : wetLowpasses)
        filter.reset();
    for (auto& polisher : polishers)
        polisher.reset();
}

void PitchCorrectionEngine::processBlock (juce::AudioBuffer<float>& buffer, const TuneParameters& params) noexcept
{
    const auto channels = juce::jmin (buffer.getNumChannels(), numChannels);
    const auto numSamples = buffer.getNumSamples();
    if (channels <= 0 || numSamples <= 0)
        return;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float mono = 0.0f;
        for (int channel = 0; channel < channels; ++channel)
            mono += buffer.getReadPointer (channel)[sample];

        mono /= static_cast<float> (channels);
        pushAnalysisSample (mono * params.inputGain, params);
    }

    const auto ratio = correctionRatio;
    processChannelRange (buffer, 0, channels, numSamples, ratio, params);
}

void PitchCorrectionEngine::processChannelRange (juce::AudioBuffer<float>& buffer, int startChannel, int endChannel, int numSamples, float ratio, const TuneParameters& params) noexcept
{
    const auto formant = clamp01 (params.formant);
    const auto polish = clamp01 (params.polish);

    for (int channel = startChannel; channel < endChannel; ++channel)
    {
        auto* data = buffer.getWritePointer (channel);
        auto& shifter = shifters[static_cast<size_t> (channel)];
        auto& dryLow = dryLowpasses[static_cast<size_t> (channel)];
        auto& wetLow = wetLowpasses[static_cast<size_t> (channel)];
        auto& polisher = polishers[static_cast<size_t> (channel)];

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto input = data[sample] * params.inputGain;
            auto shifted = shifter.processSample (input, ratio);

            const auto dryLowValue = dryLow.process (input);
            const auto wetLowValue = wetLow.process (shifted);
            const auto dryHigh = input - dryLowValue;

            shifted = shifted * (1.0f - formant * 0.38f)
                + (wetLowValue + dryHigh) * (formant * 0.38f);

            auto polished = polisher.processSample (shifted, polish);
            data[sample] = juce::jlimit (-1.0f, 1.0f, polished * params.outputGain);
        }
    }
}

void PitchCorrectionEngine::pushAnalysisSample (float sample, const TuneParameters& params) noexcept
{
    if (analysisRing.empty())
        return;

    analysisRing[static_cast<size_t> (analysisWrite)] = sample;
    analysisWrite = (analysisWrite + 1) % analysisWindowSize;

    if (--samplesUntilAnalysis > 0)
        return;

    samplesUntilAnalysis = cpuPolicy.analysisHop;

    for (int i = 0; i < analysisWindowSize; ++i)
    {
        const auto index = (analysisWrite + i) % analysisWindowSize;
        const auto window = 0.5f - 0.5f * std::cos (2.0f * pi * static_cast<float> (i) / static_cast<float> (analysisWindowSize - 1));
        analysisScratch[static_cast<size_t> (i)] = analysisRing[static_cast<size_t> (index)] * window;
    }

    auto detected = detector.detect (analysisScratch, params.a4);
    pitchConfidence = detected.confidence;

    if (detected.voiced)
    {
        const auto targetRatio = quantizeRatio (detected.detectedHz, params, detected.confidence);
        auto retune = juce::jlimit (0.0f, 160.0f, params.retuneMs);

        if (params.mode == TuneMode::trapHard)
            retune *= 0.35f;
        else if (params.mode == TuneMode::rapTight)
            retune *= 0.65f;
        else if (params.mode == TuneMode::natural)
            retune = juce::jmax (retune, 55.0f);

        retune += params.humanize * 70.0f * detected.confidence;

        const auto alpha = retune <= 1.0f
            ? 1.0f
            : 1.0f - std::exp (-static_cast<float> (cpuPolicy.analysisHop) / (retune * 0.001f * static_cast<float> (currentSampleRate)));

        correctionRatio += (targetRatio - correctionRatio) * juce::jlimit (0.02f, 1.0f, alpha);
        pitchState = detected;
        pitchState.targetHz = detected.detectedHz * targetRatio;
        pitchState.correctionCents = 1200.0f * std::log2 (targetRatio);
    }
    else
    {
        correctionRatio += (1.0f - correctionRatio) * 0.05f;
        pitchState = detected;
    }
}

float PitchCorrectionEngine::quantizeRatio (float detectedHz, const TuneParameters& params, float confidence) noexcept
{
    if (detectedHz <= 0.0f || ! std::isfinite (detectedHz))
        return 1.0f;

    auto scale = params.scale;
    auto key = params.key;
    auto amount = clamp01 (params.amount);
    auto snap = clamp01 (params.snap);
    auto humanize = clamp01 (params.humanize);

    if (params.mode == TuneMode::trapHard)
    {
        amount = juce::jmax (amount, 0.98f);
        snap = juce::jmax (snap, 0.92f);
        humanize *= 0.25f;
    }
    else if (params.mode == TuneMode::rapTight)
    {
        amount = juce::jmax (amount, 0.86f);
        snap = juce::jmax (snap, 0.78f);
    }
    else if (params.mode == TuneMode::latinMinor)
    {
        scale = ScaleType::harmonicMinor;
        amount = juce::jmax (amount, 0.88f);
        snap = juce::jmax (snap, 0.86f);
    }
    else if (params.mode == TuneMode::natural)
    {
        amount *= 0.72f;
        snap *= 0.58f;
        humanize = juce::jmax (humanize, 0.55f);
    }

    const auto midi = midiFromHz (detectedHz, params.a4);
    const auto targetMidi = nearestScaleMidi (midi, key, scale);
    auto deltaSemitones = targetMidi - midi;

    const auto absCents = std::abs (deltaSemitones * 100.0f);
    const auto snapWindow = 8.0f + snap * 42.0f;
    if (absCents < snapWindow)
        deltaSemitones *= snap;

    const auto naturalPreserve = humanize * confidence * 0.42f;
    deltaSemitones *= amount * (1.0f - naturalPreserve);

    return juce::jlimit (0.5f, 2.0f, std::pow (2.0f, deltaSemitones / 12.0f));
}

float PitchCorrectionEngine::midiFromHz (float hz, float a4) noexcept
{
    return 69.0f + 12.0f * std::log2 (hz / a4);
}

float PitchCorrectionEngine::hzFromMidi (float midi, float a4) noexcept
{
    return a4 * std::pow (2.0f, (midi - 69.0f) / 12.0f);
}

float PitchCorrectionEngine::nearestScaleMidi (float midi, int key, ScaleType scale) noexcept
{
    auto bestMidi = std::round (midi);
    auto bestDistance = 999.0f;
    const auto centerOctave = static_cast<int> (std::floor (midi / 12.0f));

    for (int octave = centerOctave - 1; octave <= centerOctave + 1; ++octave)
    {
        for (int semitone = 0; semitone < 12; ++semitone)
        {
            if (! noteInScale (semitone, key, scale))
                continue;

            const auto candidate = static_cast<float> (octave * 12 + semitone);
            const auto distance = std::abs (candidate - midi);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                bestMidi = candidate;
            }
        }
    }

    return bestMidi;
}

bool PitchCorrectionEngine::noteInScale (int semitone, int key, ScaleType scale) noexcept
{
    const auto relative = (semitone - key + 120) % 12;

    switch (scale)
    {
        case ScaleType::chromatic:
            return true;
        case ScaleType::major:
            return relative == 0 || relative == 2 || relative == 4 || relative == 5 || relative == 7 || relative == 9 || relative == 11;
        case ScaleType::naturalMinor:
            return relative == 0 || relative == 2 || relative == 3 || relative == 5 || relative == 7 || relative == 8 || relative == 10;
        case ScaleType::harmonicMinor:
            return relative == 0 || relative == 2 || relative == 3 || relative == 5 || relative == 7 || relative == 8 || relative == 11;
        case ScaleType::minorPentatonic:
            return relative == 0 || relative == 3 || relative == 5 || relative == 7 || relative == 10;
    }

    return true;
}

PitchState PitchCorrectionEngine::getPitchState() const noexcept
{
    return pitchState;
}
} // namespace nf
