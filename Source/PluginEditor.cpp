#include "PluginEditor.h"
#include <cmath>

void AureliaLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPosProportional,
                                           float rotaryStartAngle,
                                           float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
                                                static_cast<float> (y),
                                                static_cast<float> (width),
                                                static_cast<float> (height)).reduced (6.0f);

    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const juce::Colour goldBright (0xFFD8B268);
    const juce::Colour goldDark   (0xFF7D612B);

    const bool isCenterSizeKnob = (slider.getComponentID() == "SIZE_KNOB");

    if (isCenterSizeKnob)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - radius + 3.0f, cy - radius + 5.0f, radius * 2.0f, radius * 2.0f);

        g.setColour (juce::Colour (0xFF151618));
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        g.setColour (goldDark);
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.5f);

        for (int tick = 0; tick <= 10; ++tick)
        {
            const float t = static_cast<float> (tick) / 10.0f;
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const bool isCenterTick = (tick == 5);
            const float rOuter = radius + (isCenterTick ? 9.0f : 6.0f);
            const float rInner = radius + 2.0f;

            g.setColour (isCenterTick ? goldBright : goldBright.withAlpha (0.45f));
            g.drawLine (cx + std::sin (a) * rInner,
                        cy - std::cos (a) * rInner,
                        cx + std::sin (a) * rOuter,
                        cy - std::cos (a) * rOuter,
                        isCenterTick ? 2.2f : 1.1f);
        }

        juce::Path pointerDiamond;
        const float tipLen   = radius * 0.94f;
        const float tailLen  = radius * 0.42f;
        const float sideSpan = radius * 0.48f;

        pointerDiamond.startNewSubPath (0.0f, -tipLen);
        pointerDiamond.lineTo (sideSpan, 0.0f);
        pointerDiamond.lineTo (0.0f, tailLen);
        pointerDiamond.lineTo (-sideSpan, 0.0f);
        pointerDiamond.closeSubPath();

        pointerDiamond.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));

        juce::ColourGradient ivoryGrad (juce::Colour (0xFFF7F1E1), cx - radius * 0.3f, cy - radius * 0.3f,
                                        juce::Colour (0xFFD8CEB8), cx + radius * 0.4f, cy + radius * 0.4f, false);
        g.setGradientFill (ivoryGrad);
        g.fillPath (pointerDiamond);

        g.setColour (goldBright);
        g.strokePath (pointerDiamond, juce::PathStrokeType (1.8f));

        juce::Path centerRidge;
        centerRidge.startNewSubPath (0.0f, -tipLen * 0.88f);
        centerRidge.lineTo (0.0f, tailLen * 0.72f);
        centerRidge.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
        g.setColour (goldDark);
        g.strokePath (centerRidge, juce::PathStrokeType (1.4f));

        const float capR = radius * 0.14f;
        g.setColour (goldBright);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    }
    else
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - radius + 2.0f, cy - radius + 4.0f, radius * 2.0f, radius * 2.0f);

        juce::ColourGradient rimGrad (goldBright, cx - radius, cy - radius,
                                      goldDark,   cx + radius, cy + radius, false);
        g.setGradientFill (rimGrad);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        const float innerR = radius - 3.2f;
        juce::ColourGradient bodyGrad (juce::Colour (0xFF26282C), cx - innerR * 0.4f, cy - innerR * 0.4f,
                                       juce::Colour (0xFF101113), cx + innerR * 0.5f, cy + innerR * 0.5f, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour (goldBright.withAlpha (0.35f));
        g.drawEllipse (cx - innerR + 1.5f, cy - innerR + 1.5f, (innerR - 1.5f) * 2.0f, (innerR - 1.5f) * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRoundedRectangle (-1.6f, -innerR + 3.0f, 3.2f, innerR * 0.46f, 1.4f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));

        g.setColour (goldBright);
        g.fillPath (pointer);
    }
}

//==============================================================================
namespace
{
    void drawVintageLogoWithFlourishes (juce::Graphics& g, float cx, float cy)
    {
        const juce::Colour goldLight (0xFFF7E1A3);
        const juce::Colour goldMain  (0xFFD6AF61);
        const juce::Colour goldDeep  (0xFF7C5D24);

        auto buildFlourish = [] (float dir) -> juce::Path
        {
            juce::Path p;
            p.startNewSubPath (dir * 66.0f, 0.0f);
            p.cubicTo (dir * 82.0f, -9.0f,  dir * 102.0f, -11.0f, dir * 116.0f, -2.0f);
            p.cubicTo (dir * 126.0f, 5.0f,  dir * 118.0f,  13.0f, dir * 108.0f,  8.0f);
            p.cubicTo (dir * 101.0f, 4.0f,  dir * 106.0f,  -2.0f, dir * 112.0f,  1.0f);

            p.startNewSubPath (dir * 76.0f, -3.5f);
            p.cubicTo (dir * 86.0f, -13.0f, dir * 100.0f, -15.0f, dir * 106.0f, -9.0f);

            p.startNewSubPath (dir * 84.0f, 4.5f);
            p.cubicTo (dir * 62.0f, 11.0f, dir * 28.0f, 11.5f, 0.0f, 9.5f);

            return p;
        };

        juce::Path leftFlourish  = buildFlourish (-1.0f);
        juce::Path rightFlourish = buildFlourish (1.0f);

        leftFlourish.applyTransform  (juce::AffineTransform::translation (cx, cy));
        rightFlourish.applyTransform (juce::AffineTransform::translation (cx, cy));

        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.strokePath (leftFlourish,  juce::PathStrokeType (1.5f), juce::AffineTransform::translation (0.0f, 1.2f));
        g.strokePath (rightFlourish, juce::PathStrokeType (1.5f), juce::AffineTransform::translation (0.0f, 1.2f));

        juce::ColourGradient flourishGrad (goldLight, cx, cy - 10.0f, goldDeep, cx, cy + 12.0f, false);
        g.setGradientFill (flourishGrad);
        g.strokePath (leftFlourish,  juce::PathStrokeType (1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.strokePath (rightFlourish, juce::PathStrokeType (1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path centerGem;
        centerGem.startNewSubPath (cx, cy + 6.5f);
        centerGem.lineTo (cx + 3.5f, cy + 9.5f);
        centerGem.lineTo (cx, cy + 12.5f);
        centerGem.lineTo (cx - 3.5f, cy + 9.5f);
        centerGem.closeSubPath();
        g.setColour (goldLight);
        g.fillPath (centerGem);

        juce::Font scriptFont (juce::FontOptions ("Georgia", 19.0f, juce::Font::boldItalic));
        const juce::String titleText ("Aurelia Console");

        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (scriptFont, titleText, 0.0f, 0.0f);

        juce::Path textPath;
        glyphs.createPath (textPath);

        const auto textBounds = textPath.getBounds();
        auto transform = juce::AffineTransform::translation (-textBounds.getCentreX(), -textBounds.getCentreY())
                             .sheared (-0.16f, 0.0f)
                             .translated (cx, cy - 2.0f);
        textPath.applyTransform (transform);

        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillPath (textPath, juce::AffineTransform::translation (0.8f, 1.4f));

        juce::ColourGradient textGold (goldLight, cx, cy - 11.0f,
                                       goldMain,  cx, cy + 2.0f, false);
        textGold.addColour (0.85, goldDeep);
        g.setGradientFill (textGold);
        g.fillPath (textPath);
    }
}

//==============================================================================
AureliaConsoleAudioProcessorEditor::AureliaConsoleAudioProcessorEditor (AureliaConsoleAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (640, 380);
    setLookAndFeel (&customLookAndFeel);

    auto configureKnob = [] (juce::Slider& s, const juce::String& compID)
    {
        s.setComponentID (compID);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setPopupDisplayEnabled (true, true, nullptr);
    };

    configureKnob (inSlider,   "IN_KNOB");
    configureKnob (sizeSlider, "SIZE_KNOB");
    configureKnob (outSlider,  "OUT_KNOB");

    sizeSlider.setDoubleClickReturnValue (true, 50.0);
    inSlider.setDoubleClickReturnValue (true, 0.0);
    outSlider.setDoubleClickReturnValue (true, 0.0);

    addAndMakeVisible (inSlider);
    addAndMakeVisible (sizeSlider);
    addAndMakeVisible (outSlider);

    inAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "input_db",  inSlider);
    sizeAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "size_pct",  sizeSlider);
    outAttachment  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "output_db", outSlider);

    addAndMakeVisible (seqButton);
    addAndMakeVisible (cubButton);

    seqButton.onClick = [this]
    {
        setMode (currentMode == 1 ? 0 : 1);
Великолепно! Путь aurelia-console / Source / PluginEditor.h и все 58 строк встали 1-в-1.

Финальный шаг (Шаг 6) — создаём Source/PluginEditor.cpp (с золотой каллиграфической прописью и вензелями):

1. Нажми Commit changes... и подтверди сохранение PluginEditor.h.
2. Нажми Source (или + в левом дереве файлов) → Create new file.
3. В поле имени файла впиши:
PluginEditor.cpp (убедись, что сверху написано aurelia-console / Source / PluginEditor.cpp).
4. Нажми кнопку копирования в углу этого блока и вставь код:
cpp
#include "PluginEditor.h"
#include <cmath>

void AureliaLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPosProportional,
                                           float rotaryStartAngle,
                                           float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
                                                static_cast<float> (y),
                                                static_cast<float> (width),
                                                static_cast<float> (height)).reduced (6.0f);

    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const juce::Colour goldBright (0xFFD8B268);
    const juce::Colour goldDark   (0xFF7D612B);

    const bool isCenterSizeKnob = (slider.getComponentID() == "SIZE_KNOB");

    if (isCenterSizeKnob)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - radius + 3.0f, cy - radius + 5.0f, radius * 2.0f, radius * 2.0f);

        g.setColour (juce::Colour (0xFF151618));
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        g.setColour (goldDark);
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.5f);

        for (int tick = 0; tick <= 10; ++tick)
        {
            const float t = static_cast<float> (tick) / 10.0f;
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const bool isCenterTick = (tick == 5);
            const float rOuter = radius + (isCenterTick ? 9.0f : 6.0f);
            const float rInner = radius + 2.0f;

            g.setColour (isCenterTick ? goldBright : goldBright.withAlpha (0.45f));
            g.drawLine (cx + std::sin (a) * rInner,
                        cy - std::cos (a) * rInner,
                        cx + std::sin (a) * rOuter,
                        cy - std::cos (a) * rOuter,
                        isCenterTick ? 2.2f : 1.1f);
        }

        juce::Path pointerDiamond;
        const float tipLen   = radius * 0.94f;
        const float tailLen  = radius * 0.42f;
        const float sideSpan = radius * 0.48f;

        pointerDiamond.startNewSubPath (0.0f, -tipLen);
        pointerDiamond.lineTo (sideSpan, 0.0f);
        pointerDiamond.lineTo (0.0f, tailLen);
        pointerDiamond.lineTo (-sideSpan, 0.0f);
        pointerDiamond.closeSubPath();

        pointerDiamond.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));

        juce::ColourGradient ivoryGrad (juce::Colour (0xFFF7F1E1), cx - radius * 0.3f, cy - radius * 0.3f,
                                        juce::Colour (0xFFD8CEB8), cx + radius * 0.4f, cy + radius * 0.4f, false);
        g.setGradientFill (ivoryGrad);
        g.fillPath (pointerDiamond);

        g.setColour (goldBright);
        g.strokePath (pointerDiamond, juce::PathStrokeType (1.8f));

        juce::Path centerRidge;
        centerRidge.startNewSubPath (0.0f, -tipLen * 0.88f);
        centerRidge.lineTo (0.0f, tailLen * 0.72f);
        centerRidge.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
        g.setColour (goldDark);
        g.strokePath (centerRidge, juce::PathStrokeType (1.4f));

        const float capR = radius * 0.14f;
        g.setColour (goldBright);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    }
    else
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - radius + 2.0f, cy - radius + 4.0f, radius * 2.0f, radius * 2.0f);

        juce::ColourGradient rimGrad (goldBright, cx - radius, cy - radius,
                                      goldDark,   cx + radius, cy + radius, false);
        g.setGradientFill (rimGrad);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        const float innerR = radius - 3.2f;
        juce::ColourGradient bodyGrad (juce::Colour (0xFF26282C), cx - innerR * 0.4f, cy - innerR * 0.4f,
                                       juce::Colour (0xFF101113), cx + innerR * 0.5f, cy + innerR * 0.5f, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour (goldBright.withAlpha (0.35f));
        g.drawEllipse (cx - innerR + 1.5f, cy - innerR + 1.5f, (innerR - 1.5f) * 2.0f, (innerR - 1.5f) * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRoundedRectangle (-1.6f, -innerR + 3.0f, 3.2f, innerR * 0.46f, 1.4f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));

        g.setColour (goldBright);
        g.fillPath (pointer);
    }
}

//==============================================================================
namespace
{
    void drawVintageLogoWithFlourishes (juce::Graphics& g, float cx, float cy)
    {
        const juce::Colour goldLight (0xFFF7E1A3);
        const juce::Colour goldMain  (0xFFD6AF61);
        const juce::Colour goldDeep  (0xFF7C5D24);

        auto buildFlourish = [] (float dir) -> juce::Path
        {
            juce::Path p;
            p.startNewSubPath (dir * 66.0f, 0.0f);
            p.cubicTo (dir * 82.0f, -9.0f,  dir * 102.0f, -11.0f, dir * 116.0f, -2.0f);
            p.cubicTo (dir * 126.0f, 5.0f,  dir * 118.0f,  13.0f, dir * 108.0f,  8.0f);
            p.cubicTo (dir * 101.0f, 4.0f,  dir * 106.0f,  -2.0f, dir * 112.0f,  1.0f);

            p.startNewSubPath (dir * 76.0f, -3.5f);
            p.cubicTo (dir * 86.0f, -13.0f, dir * 100.0f, -15.0f, dir * 106.0f, -9.0f);

            p.startNewSubPath (dir * 84.0f, 4.5f);
            p.cubicTo (dir * 62.0f, 11.0f, dir * 28.0f, 11.5f, 0.0f, 9.5f);

            return p;
        };

        juce::Path leftFlourish  = buildFlourish (-1.0f);
        juce::Path rightFlourish = buildFlourish (1.0f);

        leftFlourish.applyTransform  (juce::AffineTransform::translation (cx, cy));
        rightFlourish.applyTransform (juce::AffineTransform::translation (cx, cy));

        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.strokePath (leftFlourish,  juce::PathStrokeType (1.5f), juce::AffineTransform::translation (0.0f, 1.2f));
        g.strokePath (rightFlourish, juce::PathStrokeType (1.5f), juce::AffineTransform::translation (0.0f, 1.2f));

        juce::ColourGradient flourishGrad (goldLight, cx, cy - 10.0f, goldDeep, cx, cy + 12.0f, false);
        g.setGradientFill (flourishGrad);
        g.strokePath (leftFlourish,  juce::PathStrokeType (1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.strokePath (rightFlourish, juce::PathStrokeType (1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path centerGem;
        centerGem.startNewSubPath (cx, cy + 6.5f);
        centerGem.lineTo (cx + 3.5f, cy + 9.5f);
        centerGem.lineTo (cx, cy + 12.5f);
        centerGem.lineTo (cx - 3.5f, cy + 9.5f);
        centerGem.closeSubPath();
        g.setColour (goldLight);
        g.fillPath (centerGem);

        juce::Font scriptFont (juce::FontOptions ("Georgia", 19.0f, juce::Font::boldItalic));
        const juce::String titleText ("Aurelia Console");

        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (scriptFont, titleText, 0.0f, 0.0f);

        juce::Path textPath;
        glyphs.createPath (textPath);

        const auto textBounds = textPath.getBounds();
        auto transform = juce::AffineTransform::translation (-textBounds.getCentreX(), -textBounds.getCentreY())
                             .sheared (-0.16f, 0.0f)
                             .translated (cx, cy - 2.0f);
        textPath.applyTransform (transform);

        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillPath (textPath, juce::AffineTransform::translation (0.8f, 1.4f));

        juce::ColourGradient textGold (goldLight, cx, cy - 11.0f,
                                       goldMain,  cx, cy + 2.0f, false);
        textGold.addColour (0.85, goldDeep);
        g.setGradientFill (textGold);
        g.fillPath (textPath);
    }
}

//==============================================================================
AureliaConsoleAudioProcessorEditor::AureliaConsoleAudioProcessorEditor (AureliaConsoleAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (640, 380);
    setLookAndFeel (&customLookAndFeel);

    auto configureKnob = [] (juce::Slider& s, const juce::String& compID)
    {
        s.setComponentID (compID);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setPopupDisplayEnabled (true, true, nullptr);
    };

    configureKnob (inSlider,   "IN_KNOB");
    configureKnob (sizeSlider, "SIZE_KNOB");
    configureKnob (outSlider,  "OUT_KNOB");

    sizeSlider.setDoubleClickReturnValue (true, 50.0);
    inSlider.setDoubleClickReturnValue (true, 0.0);
    outSlider.setDoubleClickReturnValue (true, 0.0);

    addAndMakeVisible (inSlider);
    addAndMakeVisible (sizeSlider);
    addAndMakeVisible (outSlider);

    inAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "input_db",  inSlider);
    sizeAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "size_pct",  sizeSlider);
    outAttachment  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "output_db", outSlider);

    addAndMakeVisible (seqButton);
    addAndMakeVisible (cubButton);

    seqButton.onClick = [this]
    {
        setMode (currentMode == 1 ? 0 : 1);
Используйте код с осторожностью.
};
cubButton.onClick = [this]
{
setMode (currentMode == 2 ? 0 : 2);
};
audioProcessor.apvts.addParameterListener ("console_mode", this);
updateModeButtonsFromState();
}
AureliaConsoleAudioProcessorEditor::~AureliaConsoleAudioProcessorEditor()
{
audioProcessor.apvts.removeParameterListener ("console_mode", this);
setLookAndFeel (nullptr);
}
void AureliaConsoleAudioProcessorEditor::setMode (int newMode)
{
if (auto* param = audioProcessor.apvts.getParameter ("console_mode"))
{
const float norm = param->convertTo0to1 (static_cast (newMode));
param->setValueNotifyingHost (norm);
}
}
void AureliaConsoleAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float)
{
if (parameterID == "console_mode")
{
juce::MessageManager::callAsync ([this]
{
updateModeButtonsFromState();
});
}
}
void AureliaConsoleAudioProcessorEditor::updateModeButtonsFromState()
{
currentMode = static_cast (audioProcessor.apvts.getRawParameterValue ("console_mode")->load());
const juce::Colour darkIdleBg   (0xFF232529);
const juce::Colour darkIdleText (0xFF9EA3AC);
if (currentMode == 1)
{
seqButton.setColour (juce::TextButton::buttonColourId,   juce::Colour (0xFF28B8F5));
seqButton.setColour (juce::TextButton::textColourOffId,  juce::Colour (0xFF0A141C));
}
else
{
seqButton.setColour (juce::TextButton::buttonColourId,   darkIdleBg);
seqButton.setColour (juce::TextButton::textColourOffId,  darkIdleText);
}
if (currentMode == 2)
{
cubButton.setColour (juce::TextButton::buttonColourId,   juce::Colour (0xFF246BFD));
cubButton.setColour (juce::TextButton::textColourOffId,  juce::Colour (0xFFF2F6FF));
}
else
{
cubButton.setColour (juce::TextButton::buttonColourId,   darkIdleBg);
cubButton.setColour (juce::TextButton::textColourOffId,  darkIdleText);
}
repaint();
}
void AureliaConsoleAudioProcessorEditor::drawDiamondTexture (juce::Graphics& g, juce::Rectangle area)
{
g.setColour (juce::Colour (0xFF141517));
g.fillRoundedRectangle (area, 16.0f);
juce::Graphics::ScopedSaveState state (g);
juce::Path clipPath;
clipPath.addRoundedRectangle (area, 16.0f);
g.reduceClipRegion (clipPath);
const float step = 10.0f;
g.setColour (juce::Colour (0xFF1D1F23));
for (float y = area.getY() - step; y < area.getBottom() + step; y += step)
{
for (float x = area.getX() - step; x < area.getRight() + step; x += step)
{
juce::Path diamond;
diamond.startNewSubPath (x, y - step * 0.42f);
diamond.lineTo (x + step * 0.42f, y);
diamond.lineTo (x, y + step * 0.42f);
diamond.lineTo (x - step * 0.42f, y);
diamond.closeSubPath();
g.strokePath (diamond, juce::PathStrokeType (0.85f));
}
}
juce::ColourGradient vignette (juce::Colours::transparentBlack, area.getCentreX(), area.getCentreY(),
juce::Colours::black.withAlpha (0.48f), area.getX(), area.getY(), true);
g.setGradientFill (vignette);
g.fillRect (area);
}
void AureliaConsoleAudioProcessorEditor::drawTripleGoldFrame (juce::Graphics& g, juce::Rectangle area)
{
const juce::Colour goldOuter (0xFFD4AF63);
const juce::Colour goldMid   (0xFFF0D28A);
const juce::Colour goldInner (0xFF9E7B36);
g.setColour (goldOuter);
g.drawRoundedRectangle (area.reduced (6.0f), 13.0f, 1.4f);
g.setColour (goldMid);
g.drawRoundedRectangle (area.reduced (10.0f), 11.0f, 1.0f);
g.setColour (goldInner);
g.drawRoundedRectangle (area.reduced (13.5f), 9.0f, 1.2f);
}
void AureliaConsoleAudioProcessorEditor::drawCornerScrew (juce::Graphics& g, float cx, float cy, float radius)
{
g.setColour (juce::Colours::black.withAlpha (0.65f));
g.fillEllipse (cx - radius + 1.0f, cy - radius + 1.5f, radius * 2.0f, radius * 2.0f);
juce::ColourGradient screwGrad (juce::Colour (0xFFD4AF63), cx - radius, cy - radius,
juce::Colour (0xFF6E5320), cx + radius, cy + radius, false);
g.setGradientFill (screwGrad);
g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
g.setColour (juce::Colour (0xFF1A1814));
g.drawLine (cx - radius * 0.55f, cy - radius * 0.35f,
cx + radius * 0.55f, cy + radius * 0.35f, 1.5f);
}
void AureliaConsoleAudioProcessorEditor::paint (juce::Graphics& g)
{
const auto bounds = getLocalBounds().toFloat();
drawDiamondTexture (g, bounds);
drawTripleGoldFrame (g, bounds);
const float screwInset = 24.0f;
const float screwR = 6.5f;
drawCornerScrew (g, screwInset, screwInset, screwR);
drawCornerScrew (g, bounds.getWidth() - screwInset, screwInset, screwR);
drawCornerScrew (g, screwInset, bounds.getHeight() - screwInset, screwR);
drawCornerScrew (g, bounds.getWidth() - screwInset, bounds.getHeight() - screwInset, screwR);
const juce::Colour goldText (0xFFE2C178);
const float ledRadius = 8.5f;
const float ledCx = bounds.getCentreX();
const float ledCy = 46.0f;
const bool isAnalogActive = (currentMode == 0);
if (isAnalogActive)
{
g.setColour (juce::Colour (0xFFFF7A1A).withAlpha (0.35f));
g.fillEllipse (ledCx - ledRadius * 2.0f, ledCy - ledRadius * 2.0f, ledRadius * 4.0f, ledRadius * 4.0f);
g.setColour (juce::Colour (0xFFFF8811));
g.fillEllipse (ledCx - ledRadius, ledCy - ledRadius, ledRadius * 2.0f, ledRadius * 2.0f);
g.setColour (juce::Colour (0xFFFFD699));
g.fillEllipse (ledCx - ledRadius * 0.45f, ledCy - ledRadius * 0.45f, ledRadius * 0.7f, ledRadius * 0.7f);
}
else
{
g.setColour (juce::Colour (0xFF282A2F));
g.fillEllipse (ledCx - ledRadius, ledCy - ledRadius, ledRadius * 2.0f, ledRadius * 2.0f);
}
g.setColour (goldText.withAlpha (0.85f));
g.drawEllipse (ledCx - ledRadius, ledCy - ledRadius, ledRadius * 2.0f, ledRadius * 2.0f, 1.2f);
g.setColour (isAnalogActive ? juce::Colour (0xFFFF9B3D) : goldText.withAlpha (0.55f));
g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
g.drawText ("ANALOG", static_cast (ledCx - 40.0f), static_cast (ledCy + 11.0f), 80, 16, juce::Justification::centred);
g.setColour (goldText);
g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
g.drawText ("SIZE", static_cast (ledCx - 40.0f), 88, 80, 20, juce::Justification::centred);
g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
g.drawText ("IN",  inSlider.getX(),  inSlider.getBottom() + 2,  inSlider.getWidth(),  20, juce::Justification::centred);
g.drawText ("OUT", outSlider.getX(), outSlider.getBottom() + 2, outSlider.getWidth(), 20, juce::Justification::centred);
drawVintageLogoWithFlourishes (g, bounds.getCentreX(), 334.0f);
}
void AureliaConsoleAudioProcessorEditor::resized()
{
const int btnW = 74;
const int btnH = 34;
const int btnY = 44;
seqButton.setBounds (88, btnY, btnW, btnH);
cubButton.setBounds (getWidth() - 88 - btnW, btnY, btnW, btnH);
const int sideKnobSize = 94;
const int sideKnobY    = 222;
inSlider.setBounds  (76, sideKnobY, sideKnobSize, sideKnobSize);
outSlider.setBounds (getWidth() - 76 - sideKnobSize, sideKnobY, sideKnobSize, sideKnobSize);
const int centerKnobSize = 186;
sizeSlider.setBounds ((getWidth() - centerKnobSize) / 2, 112, centerKnobSize, centerKnobSize);
}

