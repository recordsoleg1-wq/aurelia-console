#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class AureliaConsoleAudioProcessor : public juce::AudioProcessor
{
public:
    AureliaConsoleAudioProcessor();
    ~AureliaConsoleAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

private:
    enum ConsoleMode
    {
        ModeAnalog = 0,
        ModeSequoia = 1,
        ModeCubase = 2
    };

    double currentSampleRate = 44100.0;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothInGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothOutGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothSize;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothSat;

    using IIRFilter = juce::dsp::IIR::Filter<float>;
    IIRFilter lowBodyFilter[2];
    IIRFilter roundnessBodyFilter[2];
    IIRFilter midPresenceFilter[2];
    IIRFilter airShelfFilter[2];
    IIRFilter crosstalkLPF[2];

    // 2^2 = 4x oversampling для чистого лампово-кранчевого сатуратора без алиасинга
    juce::dsp::Oversampling<float> satOversampling { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };

    float envState[2] = { 0.0f, 0.0f };
    float dcBlockerX[2] = { 0.0f, 0.0f };
    float dcBlockerY[2] = { 0.0f, 0.0f };

    int lastMode = -1;
    float lastSize = -1.0f;

    void updateFilters (int mode, float sizeNorm);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AureliaConsoleAudioProcessor)
};
