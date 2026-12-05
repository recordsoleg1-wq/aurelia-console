#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

AureliaConsoleAudioProcessor::AureliaConsoleAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AureliaConsoleAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "input_db", 1 },
        "Input",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "size_pct", 1 },
        "Size",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        50.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output_db", 1 },
        "Output",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f));

    // 0 = Analog (обе отжаты), 1 = Sequoia, 2 = Cubase
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "console_mode", 1 },
        "Mode",
        juce::StringArray { "Analog", "Sequoia", "Cubase" },
        0));

    return { params.begin(), params.end() };
}

void AureliaConsoleAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = 1;

    for (int ch = 0; ch < 2; ++ch)
    {
        lowBodyFilter[ch].prepare (spec);
        midPresenceFilter[ch].prepare (spec);
        airShelfFilter[ch].prepare (spec);
        crosstalkLPF[ch].prepare (spec);

        lowBodyFilter[ch].reset();
        midPresenceFilter[ch].reset();
        airShelfFilter[ch].reset();
        crosstalkLPF[ch].reset();

        auto xtalkCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, 3200.0f);
        *crosstalkLPF[ch].coefficients = *xtalkCoeffs;

        envState[ch] = 0.0f;
        dcBlockerX[ch] = 0.0f;
        dcBlockerY[ch] = 0.0f;
    }

    smoothInGain.reset (currentSampleRate, 0.02);
    smoothOutGain.reset (currentSampleRate, 0.02);
    smoothSize.reset (currentSampleRate, 0.02);

    lastMode = -1;
    lastSize = -1.0f;
}

void AureliaConsoleAudioProcessor::releaseResources()
{
}

bool AureliaConsoleAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void AureliaConsoleAudioProcessor::updateFilters (int mode, float sizeNorm)
{
    // sizeDelta: -1.0 (влево 0%) .. 0.0 (центр 50%) .. +1.0 (вправо 100%)
    const float sizeDelta = (sizeNorm - 0.5f) * 2.0f;

    float lowGainDb = 0.0f;
    float lowFreq = 110.0f;
    float midGainDb = 0.0f;
    float midFreq = 1650.0f;
    float airGainDb = 0.0f;
    float airFreq = 9500.0f;

    if (mode == ModeAnalog)
    {
        // Плотный низ, гармоническая середина, бархатный воздух
        lowGainDb = 1.15f + (sizeDelta > 0.0f ? sizeDelta * 0.45f : sizeDelta * 0.25f);
        lowFreq   = 105.0f;
        midGainDb = 0.85f + sizeDelta * 0.75f;
        midFreq   = 1550.0f;
        airGainDb = 1.35f + (sizeDelta >= 0.0f ? sizeDelta * 3.8f : sizeDelta * 5.2f);
        airFreq   = 10200.0f;
    }
    else if (mode == ModeSequoia)
    {
        // Максимально прозрачный, хирургически сбалансированный диджитал
        lowGainDb = 0.0f;
        lowFreq   = 100.0f;
        midGainDb = sizeDelta * 0.55f;
        midFreq   = 2100.0f;
        airGainDb = (sizeDelta >= 0.0f ? sizeDelta * 3.1f : sizeDelta * 4.6f);
        airFreq   = 11000.0f;
    }
    else // ModeCubase
    {
        // Прозрачный диджитал, но более «большой», плотный и бархатистый
        lowGainDb = 1.45f + (sizeDelta > 0.0f ? sizeDelta * 0.5f : 0.0f);
        lowFreq   = 95.0f;
        midGainDb = -0.35f + sizeDelta * 0.6f; // лёгкая бархатистость нижней середины
        midFreq   = 420.0f;
        airGainDb = 0.65f + (sizeDelta >= 0.0f ? sizeDelta * 3.4f : sizeDelta * 4.8f);
        airFreq   = 9800.0f;
    }

    auto lowCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        currentSampleRate, lowFreq, 0.72f, juce::Decibels::decibelsToGain (lowGainDb));

    auto midCoeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        currentSampleRate, midFreq, 0.85f, juce::Decibels::decibelsToGain (midGainDb));

    auto airCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, airFreq, 0.68f, juce::Decibels::decibelsToGain (airGainDb));

    for (int ch = 0; ch < 2; ++ch)
    {
        *lowBodyFilter[ch].coefficients  = *lowCoeffs;
        *midPresenceFilter[ch].coefficients = *midCoeffs;
        *airShelfFilter[ch].coefficients = *airCoeffs;
    }
}

void AureliaConsoleAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    const float inDb   = apvts.getRawParameterValue ("input_db")->load();
    const float sizePct = apvts.getRawParameterValue ("size_pct")->load();
    const float outDb  = apvts.getRawParameterValue ("output_db")->load();
    const int mode     = static_cast<int> (apvts.getRawParameterValue ("console_mode")->load());

    const float sizeNorm = juce::jlimit (0.0f, 1.0f, sizePct * 0.01f);

    smoothInGain.setTargetValue (juce::Decibels::decibelsToGain (inDb));
    smoothOutGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    smoothSize.setTargetValue (sizeNorm);

    if (mode != lastMode || std::abs (sizeNorm - lastSize) > 0.001f)
    {
        updateFilters (mode, sizeNorm);
        lastMode = mode;
        lastSize = sizeNorm;
    }

    const float attackCoeff  = std::exp (-1.0f / (static_cast<float> (currentSampleRate) * 0.008f));
    const float releaseCoeff = std::exp (-1.0f / (static_cast<float> (currentSampleRate) * 0.095f));

    auto* leftData  = buffer.getWritePointer (0);
    auto* rightData = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inGain  = smoothInGain.getNextValue();
        const float outGain = smoothOutGain.getNextValue();
        const float sz      = smoothSize.getNextValue();
        const float szDelta = (sz - 0.5f) * 2.0f;

        float L = leftData[i] * inGain;
        float R = rightData != nullptr ? rightData[i] * inGain : L;

        // 1. Характер консольного тракта (Analog / Sequoia / Cubase)
        if (mode == ModeAnalog)
        {
            auto tapeShape = [] (float x) -> float
            {
                const float drive = 1.18f;
                const float xd = x * drive;
                const float even = 0.045f * xd * xd / (1.0f + std::abs (xd));
                const float odd  = std::tanh (xd) / drive;
                return odd + even;
            };

            L = tapeShape (L);
            R = tapeShape (R);
        }
        else if (mode == ModeSequoia)
        {
            const float thresh = 0.55f;
            for (int ch = 0; ch < 2; ++ch)
            {
                float& s = (ch == 0) ? L : R;
                const float absS = std::abs (s);
                envState[ch] = (absS > envState[ch])
                    ? attackCoeff * envState[ch] + (1.0f - attackCoeff) * absS
                    : releaseCoeff * envState[ch] + (1.0f - releaseCoeff) * absS;

                if (envState[ch] > thresh)
                {
                    const float over = envState[ch] - thresh;
                    const float compGain = 1.0f / (1.0f + over * 0.32f);
                    s *= compGain;
                }
            }
        }
        else // ModeCubase
        {
            auto velvetShape = [] (float x) -> float
            {
                const float clamped = juce::jlimit (-1.5f, 1.5f, x);
                return x - 0.022f * clamped * clamped * clamped;
            };

            L = velvetShape (L);
            R = velvetShape (R);
        }

        // 2. Психоакустическая эквализация
        L = lowBodyFilter[0].processSample (L);
        L = midPresenceFilter[0].processSample (L);
        L = airShelfFilter[0].processSample (L);

        R = lowBodyFilter[1].processSample (R);
        R = midPresenceFilter[1].processSample (R);
        R = airShelfFilter[1].processSample (R);

        // 3. При повороте SIZE вправо — мягкое поджатие транзиентов ("прямо в лицо")
        if (szDelta > 0.01f)
        {
            const float punchAmt = szDelta * 0.38f;
            for (int ch = 0; ch < 2; ++ch)
            {
                float& s = (ch == 0) ? L : R;
                const float absS = std::abs (s);
                envState[ch] = (absS > envState[ch])
                    ? attackCoeff * envState[ch] + (1.0f - attackCoeff) * absS
                    : releaseCoeff * envState[ch] + (1.0f - releaseCoeff) * absS;

                const float grip = 1.0f / (1.0f + envState[ch] * punchAmt);
                s *= grip * (1.0f + punchAmt * 0.28f);
            }
        }

        // 4. Сквозной Сумматор (Summing Engine): аналоговый/цифровой кроссток + стереобаза SIZE
        if (rightData != nullptr)
        {
Всё чётко, 72 строки Source/PluginProcessor.h встали идеально!

Шаг 4 — создаём Source/PluginProcessor.cpp:

1. Нажми Commit changes... и подтверди сохранение Source/PluginProcessor.h.
2. После сохранения ты окажешься внутри папки Source/ (или перейди в неё через aurelia-console → Source) → нажми Add file → Create new file.
3. В поле имени файла напиши:
	• Если ты уже внутри папки Source/: просто PluginProcessor.cpp
	• Если в корне репозитория: Source/PluginProcessor.cpp
4. Нажми кнопку копирования в правом верхнем углу этого блока и вставь весь код в окно редактора:
cpp
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

AureliaConsoleAudioProcessor::AureliaConsoleAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AureliaConsoleAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "input_db", 1 },
        "Input",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "size_pct", 1 },
        "Size",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        50.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output_db", 1 },
        "Output",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f));

    // 0 = Analog (обе отжаты), 1 = Sequoia, 2 = Cubase
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "console_mode", 1 },
        "Mode",
        juce::StringArray { "Analog", "Sequoia", "Cubase" },
        0));

    return { params.begin(), params.end() };
}

void AureliaConsoleAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = 1;

    for (int ch = 0; ch < 2; ++ch)
    {
        lowBodyFilter[ch].prepare (spec);
        midPresenceFilter[ch].prepare (spec);
        airShelfFilter[ch].prepare (spec);
        crosstalkLPF[ch].prepare (spec);

        lowBodyFilter[ch].reset();
        midPresenceFilter[ch].reset();
        airShelfFilter[ch].reset();
        crosstalkLPF[ch].reset();

        auto xtalkCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, 3200.0f);
        *crosstalkLPF[ch].coefficients = *xtalkCoeffs;

        envState[ch] = 0.0f;
        dcBlockerX[ch] = 0.0f;
        dcBlockerY[ch] = 0.0f;
    }

    smoothInGain.reset (currentSampleRate, 0.02);
    smoothOutGain.reset (currentSampleRate, 0.02);
    smoothSize.reset (currentSampleRate, 0.02);

    lastMode = -1;
    lastSize = -1.0f;
}

void AureliaConsoleAudioProcessor::releaseResources()
{
}

bool AureliaConsoleAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void AureliaConsoleAudioProcessor::updateFilters (int mode, float sizeNorm)
{
    // sizeDelta: -1.0 (влево 0%) .. 0.0 (центр 50%) .. +1.0 (вправо 100%)
    const float sizeDelta = (sizeNorm - 0.5f) * 2.0f;

    float lowGainDb = 0.0f;
    float lowFreq = 110.0f;
    float midGainDb = 0.0f;
    float midFreq = 1650.0f;
    float airGainDb = 0.0f;
    float airFreq = 9500.0f;

    if (mode == ModeAnalog)
    {
        // Плотный низ, гармоническая середина, бархатный воздух
        lowGainDb = 1.15f + (sizeDelta > 0.0f ? sizeDelta * 0.45f : sizeDelta * 0.25f);
        lowFreq   = 105.0f;
        midGainDb = 0.85f + sizeDelta * 0.75f;
        midFreq   = 1550.0f;
        airGainDb = 1.35f + (sizeDelta >= 0.0f ? sizeDelta * 3.8f : sizeDelta * 5.2f);
        airFreq   = 10200.0f;
    }
    else if (mode == ModeSequoia)
    {
        // Максимально прозрачный, хирургически сбалансированный диджитал
        lowGainDb = 0.0f;
        lowFreq   = 100.0f;
        midGainDb = sizeDelta * 0.55f;
        midFreq   = 2100.0f;
        airGainDb = (sizeDelta >= 0.0f ? sizeDelta * 3.1f : sizeDelta * 4.6f);
        airFreq   = 11000.0f;
    }
    else // ModeCubase
    {
        // Прозрачный диджитал, но более «большой», плотный и бархатистый
        lowGainDb = 1.45f + (sizeDelta > 0.0f ? sizeDelta * 0.5f : 0.0f);
        lowFreq   = 95.0f;
        midGainDb = -0.35f + sizeDelta * 0.6f; // лёгкая бархатистость нижней середины
        midFreq   = 420.0f;
        airGainDb = 0.65f + (sizeDelta >= 0.0f ? sizeDelta * 3.4f : sizeDelta * 4.8f);
        airFreq   = 9800.0f;
    }

    auto lowCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        currentSampleRate, lowFreq, 0.72f, juce::Decibels::decibelsToGain (lowGainDb));

    auto midCoeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        currentSampleRate, midFreq, 0.85f, juce::Decibels::decibelsToGain (midGainDb));

    auto airCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, airFreq, 0.68f, juce::Decibels::decibelsToGain (airGainDb));

    for (int ch = 0; ch < 2; ++ch)
    {
        *lowBodyFilter[ch].coefficients  = *lowCoeffs;
        *midPresenceFilter[ch].coefficients = *midCoeffs;
        *airShelfFilter[ch].coefficients = *airCoeffs;
    }
}

void AureliaConsoleAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    const float inDb   = apvts.getRawParameterValue ("input_db")->load();
    const float sizePct = apvts.getRawParameterValue ("size_pct")->load();
    const float outDb  = apvts.getRawParameterValue ("output_db")->load();
    const int mode     = static_cast<int> (apvts.getRawParameterValue ("console_mode")->load());

    const float sizeNorm = juce::jlimit (0.0f, 1.0f, sizePct * 0.01f);

    smoothInGain.setTargetValue (juce::Decibels::decibelsToGain (inDb));
    smoothOutGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    smoothSize.setTargetValue (sizeNorm);

    if (mode != lastMode || std::abs (sizeNorm - lastSize) > 0.001f)
    {
        updateFilters (mode, sizeNorm);
        lastMode = mode;
        lastSize = sizeNorm;
    }

    const float attackCoeff  = std::exp (-1.0f / (static_cast<float> (currentSampleRate) * 0.008f));
    const float releaseCoeff = std::exp (-1.0f / (static_cast<float> (currentSampleRate) * 0.095f));

    auto* leftData  = buffer.getWritePointer (0);
    auto* rightData = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inGain  = smoothInGain.getNextValue();
        const float outGain = smoothOutGain.getNextValue();
        const float sz      = smoothSize.getNextValue();
        const float szDelta = (sz - 0.5f) * 2.0f;

        float L = leftData[i] * inGain;
        float R = rightData != nullptr ? rightData[i] * inGain : L;

        // 1. Характер консольного тракта (Analog / Sequoia / Cubase)
        if (mode == ModeAnalog)
        {
            auto tapeShape = [] (float x) -> float
            {
                const float drive = 1.18f;
                const float xd = x * drive;
                const float even = 0.045f * xd * xd / (1.0f + std::abs (xd));
                const float odd  = std::tanh (xd) / drive;
                return odd + even;
            };

            L = tapeShape (L);
            R = tapeShape (R);
        }
        else if (mode == ModeSequoia)
        {
            const float thresh = 0.55f;
            for (int ch = 0; ch < 2; ++ch)
            {
                float& s = (ch == 0) ? L : R;
                const float absS = std::abs (s);
                envState[ch] = (absS > envState[ch])
                    ? attackCoeff * envState[ch] + (1.0f - attackCoeff) * absS
                    : releaseCoeff * envState[ch] + (1.0f - releaseCoeff) * absS;

                if (envState[ch] > thresh)
                {
                    const float over = envState[ch] - thresh;
                    const float compGain = 1.0f / (1.0f + over * 0.32f);
                    s *= compGain;
                }
            }
        }
        else // ModeCubase
        {
            auto velvetShape = [] (float x) -> float
            {
                const float clamped = juce::jlimit (-1.5f, 1.5f, x);
                return x - 0.022f * clamped * clamped * clamped;
            };

            L = velvetShape (L);
            R = velvetShape (R);
        }

        // 2. Психоакустическая эквализация
        L = lowBodyFilter[0].processSample (L);
        L = midPresenceFilter[0].processSample (L);
        L = airShelfFilter[0].processSample (L);

        R = lowBodyFilter[1].processSample (R);
        R = midPresenceFilter[1].processSample (R);
        R = airShelfFilter[1].processSample (R);

        // 3. При повороте SIZE вправо — мягкое поджатие транзиентов ("прямо в лицо")
        if (szDelta > 0.01f)
        {
            const float punchAmt = szDelta * 0.38f;
            for (int ch = 0; ch < 2; ++ch)
            {
                float& s = (ch == 0) ? L : R;
                const float absS = std::abs (s);
                envState[ch] = (absS > envState[ch])
                    ? attackCoeff * envState[ch] + (1.0f - attackCoeff) * absS
                    : releaseCoeff * envState[ch] + (1.0f - releaseCoeff) * absS;

                const float grip = 1.0f / (1.0f + envState[ch] * punchAmt);
                s *= grip * (1.0f + punchAmt * 0.28f);
            }
        }

        // 4. Сквозной Сумматор (Summing Engine): аналоговый/цифровой кроссток + стереобаза SIZE
        if (rightData != nullptr)
        {
Используйте код с осторожностью.
const float xtalkL = crosstalkLPF[0].processSample (R);
const float xtalkR = crosstalkLPF[1].processSample (L);
const float xtalkAmt = (mode == ModeAnalog) ? 0.016f : 0.006f;
L += xtalkL * xtalkAmt;
R += xtalkR * xtalkAmt;
const float mid  = 0.5f * (L + R);
const float side = 0.5f * (L - R);
const float width = 1.0f + szDelta * 0.28f;
L = mid + side * width;
R = mid - side * width;
}
// 5. DC-блокер
for (int ch = 0; ch < 2; ++ch)
{
float& s = (ch == 0) ? L : R;
const float y = s - dcBlockerX[ch] + 0.995f * dcBlockerY[ch];
dcBlockerX[ch] = s;
dcBlockerY[ch] = y;
s = y;
}
// 6. Выходной трим и прозрачный защитный софт-клиппер на -0.1 dBFS
L *= outGain;
R *= outGain;
auto softGuard = [] (float x) -> float
{
const float limit = 0.9885f;
if (std::abs (x) <= 0.85f)
return x;
return limit * std::tanh (x / limit);
};
leftData[i] = softGuard (L);
if (rightData != nullptr)
rightData[i] = softGuard (R);
}
}
juce::AudioProcessorEditor* AureliaConsoleAudioProcessor::createEditor()
{
return new AureliaConsoleAudioProcessorEditor (*this);
}
void AureliaConsoleAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
auto state = apvts.copyState();
std::unique_ptrjuce::XmlElement xml (state.createXml());
copyXmlToBinary (*xml, destData);
}
void AureliaConsoleAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
std::unique_ptrjuce::XmlElement xmlState (getXmlFromBinary (data, sizeInBytes));
if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
return new AureliaConsoleAudioProcessor();
}



