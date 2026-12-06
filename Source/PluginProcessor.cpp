#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    inline float processConsoleSaturationSample (float x, float satNorm)
    {
        if (satNorm <= 0.0001f)
            return x;

        // 0.0 -> 0.55: мягкая ламповая асимметрия (2-я чётная гармоника, тепло и тело)
        // 0.55 -> 1.0: плавный переход в лёгкий музыкальный кранч (нечётные гармоники)
        const float tubeZone   = juce::jlimit (0.0f, 1.0f, satNorm / 0.55f);
        const float crunchZone = juce::jlimit (0.0f, 1.0f, (satNorm - 0.45f) / 0.55f);

        const float drive = 1.0f + tubeZone * 0.65f + crunchZone * 1.45f;
        const float bias  = 0.08f * tubeZone * (1.0f - 0.35f * crunchZone);

        const float inDriven = x * drive + bias;

        // Мягкий ламповый каскад (чётные + мягкие нечётные гармоники)
        const float tubeSat = std::tanh (inDriven) - std::tanh (bias);

        // Лёгкий консольный кранч на максимуме ручки
        const float crunchIn  = inDriven * (1.0f + crunchZone * 0.85f);
        const float crunchSat = (crunchIn / std::sqrt (1.0f + crunchIn * crunchIn)) - (bias / std::sqrt (1.0f + bias * bias));

        const float shaped = tubeSat * (1.0f - crunchZone * 0.55f) + crunchSat * (crunchZone * 0.55f);

        // Автокомпенсация уровня, чтобы при повороте ручки менялся только окрас и плотность
        const float autoGain = 1.0f / (1.0f + tubeZone * 0.42f + crunchZone * 0.68f);
        return shaped * autoGain;
    }
}

AureliaConsoleAudioProcessor::AureliaConsoleAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AureliaConsoleAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "input_db",
        "Input",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "size_pct",
        "Size",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        50.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "sat_pct",
        "Saturation",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "output_db",
        "Output",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "console_mode",
        "Mode",
        juce::StringArray { "Analog", "Sequoia", "Cubase" },
        0));

    return layout;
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
        roundnessBodyFilter[ch].prepare (spec);
        midPresenceFilter[ch].prepare (spec);
        airShelfFilter[ch].prepare (spec);
        crosstalkLPF[ch].prepare (spec);

        lowBodyFilter[ch].reset();
        roundnessBodyFilter[ch].reset();
        midPresenceFilter[ch].reset();
        airShelfFilter[ch].reset();
        crosstalkLPF[ch].reset();

        // Используем crosstalkLPF как кроссовер на 260 Гц для разделения моно-низа и широкого верха
        auto xtalkCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, 260.0f);
        *crosstalkLPF[ch].coefficients = *xtalkCoeffs;

        envState[ch] = 0.0f;
        dcBlockerX[ch] = 0.0f;
        dcBlockerY[ch] = 0.0f;
    }

    satOversampling.reset();
    satOversampling.initProcessing (static_cast<size_t> (samplesPerBlock));

    smoothInGain.reset (currentSampleRate, 0.02);
    smoothOutGain.reset (currentSampleRate, 0.02);
    smoothSize.reset (currentSampleRate, 0.02);
    smoothSat.reset (currentSampleRate, 0.02);

    lastMode = -1;
    lastSize = -1.0f;
}

void AureliaConsoleAudioProcessor::releaseResources()
{
    satOversampling.reset();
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
    const float sizeDelta = (sizeNorm - 0.5f) * 2.0f;
    const float upBoost   = sizeDelta > 0.0f ? std::pow (sizeDelta, 1.1f) : 0.0f;

    float lowGainDb   = 0.0f;
    float lowFreq     = 110.0f;
    float roundGainDb = 0.70f;
    float midGainDb   = 0.0f;
    float midFreq     = 4200.0f;
    float airGainDb   = 0.0f;
    float airFreq     = 7500.0f;

    if (mode == ModeAnalog)
    {
        lowGainDb   = 1.15f + (sizeDelta > 0.0f ? sizeDelta * 0.45f : sizeDelta * 0.25f);
        lowFreq     = 105.0f;
        roundGainDb = 0.75f;
        // Широкий подъём 4–20 кГц (+3.0 дБ на максимуме) + ультра-воздух 30 ips
        midGainDb   = 0.45f + (sizeDelta >= 0.0f ? upBoost * 3.0f : sizeDelta * 1.8f);
        midFreq     = 4600.0f;
        airGainDb   = 1.65f + (sizeDelta >= 0.0f ? upBoost * 7.8f : sizeDelta * 5.8f);
        airFreq     = 8400.0f;
    }
    else if (mode == ModeSequoia)
    {
        lowGainDb   = 0.0f;
        lowFreq     = 100.0f;
        roundGainDb = 0.65f;
        midGainDb   = sizeDelta >= 0.0f ? upBoost * 3.0f : sizeDelta * 1.6f;
        midFreq     = 4800.0f;
        airGainDb   = 0.45f + (sizeDelta >= 0.0f ? upBoost * 7.4f : sizeDelta * 5.2f);
        airFreq     = 8800.0f;
    }
    else
    {
        lowGainDb   = 1.45f + (sizeDelta > 0.0f ? sizeDelta * 0.5f : 0.0f);
        lowFreq     = 95.0f;
        roundGainDb = 0.80f;
        midGainDb   = (sizeDelta >= 0.0f ? upBoost * 3.0f : -0.35f + sizeDelta * 0.6f);
        midFreq     = sizeDelta >= 0.0f ? 4500.0f : 420.0f;
        airGainDb   = 1.05f + (sizeDelta >= 0.0f ? upBoost * 7.6f : sizeDelta * 5.4f);
        airFreq     = 8600.0f;
    }

    auto lowCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        currentSampleRate, lowFreq, 0.72f, juce::Decibels::decibelsToGain (lowGainDb));

    // Деликатный трансформаторный фундамент для округлости звука на всех режимах (верх не трогаем)
    auto roundCoeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        currentSampleRate, 84.0f, 0.65f, juce::Decibels::decibelsToGain (roundGainDb));

    // Очень широкая музыкальная кривая Q = 0.48 для плавного охвата 4–20 кГц
    auto midCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, midFreq, 0.48f, juce::Decibels::decibelsToGain (midGainDb));

    auto airCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, airFreq, 0.52f, juce::Decibels::decibelsToGain (airGainDb));

    for (int ch = 0; ch < 2; ++ch)
    {
        *lowBodyFilter[ch].coefficients       = *lowCoeffs;
        *roundnessBodyFilter[ch].coefficients = *roundCoeffs;
        *midPresenceFilter[ch].coefficients   = *midCoeffs;
        *airShelfFilter[ch].coefficients      = *airCoeffs;
    }
}

void AureliaConsoleAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    const float inDb    = apvts.getRawParameterValue ("input_db")->load();
    const float sizePct = apvts.getRawParameterValue ("size_pct")->load();
    const float satPct  = apvts.getRawParameterValue ("sat_pct")->load();
    const float outDb   = apvts.getRawParameterValue ("output_db")->load();
    const int mode      = static_cast<int> (apvts.getRawParameterValue ("console_mode")->load());

    const float sizeNorm = juce::jlimit (0.0f, 1.0f, sizePct * 0.01f);
    const float satNorm  = juce::jlimit (0.0f, 1.0f, satPct * 0.01f);

    smoothInGain.setTargetValue (juce::Decibels::decibelsToGain (inDb));
    smoothOutGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    smoothSize.setTargetValue (sizeNorm);
    smoothSat.setTargetValue (satNorm);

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
        const float sz      = smoothSize.getNextValue();
        const float szDelta = (sz - 0.5f) * 2.0f;

        float L = leftData[i] * inGain;
        float R = rightData != nullptr ? rightData[i] * inGain : L;

        if (mode == ModeAnalog)
        {
            const float drive = 1.18f;
            const float xdL = L * drive;
            const float xdR = R * drive;
            L = (std::tanh (xdL) / drive) + (0.045f * xdL * xdL / (1.0f + std::abs (xdL)));
            R = (std::tanh (xdR) / drive) + (0.045f * xdR * xdR / (1.0f + std::abs (xdR)));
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
        else
        {
            const float cL = juce::jlimit (-1.5f, 1.5f, L);
            const float cR = juce::jlimit (-1.5f, 1.5f, R);
            L = L - 0.022f * cL * cL * cL;
            R = R - 0.022f * cR * cR * cR;
        }

        if (szDelta > 0.01f)
        {
            const float punchAmt = szDelta * 0.18f;
            for (int ch = 0; ch < 2; ++ch)
            {
                float& s = (ch == 0) ? L : R;
                const float absS = std::abs (s);
                envState[ch] = (absS > envState[ch])
                    ? attackCoeff * envState[ch] + (1.0f - attackCoeff) * absS
                    : releaseCoeff * envState[ch] + (1.0f - releaseCoeff) * absS;

                const float grip = 1.0f / (1.0f + envState[ch] * punchAmt);
                s *= grip * (1.0f + punchAmt * 0.22f);
            }
        }

        // Бобинный эквалайзер (Low Body + Округлость + 4–20 kHz Shelf + 30 ips Air)
        L = lowBodyFilter[0].processSample (L);
        L = roundnessBodyFilter[0].processSample (L);
        L = midPresenceFilter[0].processSample (L);
        L = airShelfFilter[0].processSample (L);

        R = lowBodyFilter[1].processSample (R);
        R = roundnessBodyFilter[1].processSample (R);
        R = midPresenceFilter[1].processSample (R);
        R = airShelfFilter[1].processSample (R);

        // Эффект рассыпчатого бобинного верха на высокой скорости (30 ips harmonic shimmer)
        if (szDelta > 0.01f)
        {
            const float hfL = L - dcBlockerX[0];
            const float hfR = R - dcBlockerX[1];
            const float shimmerAmt = szDelta * 0.065f;

            L += shimmerAmt * (hfL * std::abs (hfL)) / (1.0f + std::abs (hfL));
            R += shimmerAmt * (hfR * std::abs (hfR)) / (1.0f + std::abs (hfR));
        }

        // Фазово-безопасное расширение стереобазы без схлопывания в моно
        if (rightData != nullptr)
        {
            const float mid  = 0.5f * (L + R);
            const float side = 0.5f * (L - R);

            const float sideLow  = crosstalkLPF[0].processSample (side);
            const float sideHigh = side - sideLow;

            const float xtalkAmt = (mode == ModeAnalog) ? 0.014f : 0.005f;
            const float widthHigh = 1.0f + szDelta * 0.42f;
            const float widthLow  = 1.0f + (szDelta < 0.0f ? szDelta * 0.35f : 0.0f);

            const float midComp = (szDelta > 0.0f) ? (1.0f + szDelta * 0.045f) : 1.0f;

            const float newMid  = mid * midComp;
            const float newSide = sideLow * widthLow + sideHigh * widthHigh;

            L = newMid + newSide + R * xtalkAmt;
            R = newMid - newSide + L * xtalkAmt;
        }

        for (int ch = 0; ch < 2; ++ch)
        {
            float& s = (ch == 0) ? L : R;
            const float y = s - dcBlockerX[ch] + 0.995f * dcBlockerY[ch];
            dcBlockerX[ch] = s;
            dcBlockerY[ch] = y;
            s = y;
        }

        leftData[i] = L;
        if (rightData != nullptr)
            rightData[i] = R;
    }

    // Отдельная ручка сатурации перед самым выходом (4x Oversampling, от мягкой лампы до лёгкого кранча)
    if (satNorm > 0.0001f || smoothSat.isSmoothing())
    {
        juce::dsp::AudioBlock<float> block (buffer);
        auto oversampledBlock = satOversampling.processSamplesUp (block);
        const size_t osNumSamples = oversampledBlock.getNumSamples();
        const size_t osNumChannels = oversampledBlock.getNumChannels();

        for (size_t i = 0; i < osNumSamples; ++i)
        {
            // Продвигаем сглаживание 1 раз на каждые 4 передискретизированных сэмпла
            if ((i & 3) == 0)
                smoothSat.getNextValue();

            const float curSat = smoothSat.getCurrentValue();
            for (size_t ch = 0; ch < osNumChannels; ++ch)
            {
                float* chPtr = oversampledBlock.getChannelPointer (ch);
                chPtr[i] = processConsoleSaturationSample (chPtr[i], curSat);
            }
        }

        satOversampling.processSamplesDown (block);
    }

    // Выходной гейн и защитный лимитер
    for (int i = 0; i < numSamples; ++i)
    {
        const float outGain = smoothOutGain.getNextValue();
        float L = leftData[i] * outGain;
        float R = rightData != nullptr ? rightData[i] * outGain : L;

        const float limit = 0.9885f;
        leftData[i] = (std::abs (L) <= 0.85f) ? L : limit * std::tanh (L / limit);
        if (rightData != nullptr)
            rightData[i] = (std::abs (R) <= 0.85f) ? R : limit * std::tanh (R / limit);
    }
}

juce::AudioProcessorEditor* AureliaConsoleAudioProcessor::createEditor()
{
    return new AureliaConsoleAudioProcessorEditor (*this);
}

void AureliaConsoleAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AureliaConsoleAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AureliaConsoleAudioProcessor();
}
