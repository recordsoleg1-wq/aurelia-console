#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class AureliaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AureliaLookAndFeel() = default;

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

private:
    void drawMainSizeArrow (juce::Graphics& g,
                            juce::Point<float> centre,
                            float radius,
                            float angle);
};

class AureliaConsoleAudioProcessorEditor : public juce::AudioProcessorEditor,
                                           private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit AureliaConsoleAudioProcessorEditor (AureliaConsoleAudioProcessor&);
    ~AureliaConsoleAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void updateModeButtonsFromState();
    void setMode (int newMode);

    AureliaConsoleAudioProcessor& audioProcessor;
    AureliaLookAndFeel customLookAndFeel;

    juce::Slider inSlider;
    juce::Slider sizeSlider;
    juce::Slider satSlider;
    juce::Slider outSlider;

    juce::TextButton seqButton { "SEQ" };
    juce::TextButton cubButton { "CUB" };

    int currentMode = 0; // 0 = Analog, 1 = Sequoia, 2 = Cubase

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> inAttachment;
    std::unique_ptr<SliderAttachment> sizeAttachment;
    std::unique_ptr<SliderAttachment> satAttachment;
    std::unique_ptr<SliderAttachment> outAttachment;

    void drawDiamondTexture (juce::Graphics& g, juce::Rectangle<float> area);
    void drawTripleGoldFrame (juce::Graphics& g, juce::Rectangle<float> area);
    void drawCornerScrew (juce::Graphics& g, float cx, float cy, float radius);
    void drawAureliaLogo (juce::Graphics& g, juce::Rectangle<float> area);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AureliaConsoleAudioProcessorEditor)
};
