#include "PluginEditor.h"
#include <cmath>

void AureliaLookAndFeel::drawMainSizeArrow (juce::Graphics& g,
                                            juce::Point<float> centre,
                                            float radius,
                                            float angle)
{
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

    const float scale = radius * 0.88f;

    const juce::Colour antiqueGold (0xff8E7322);
    const juce::Colour warmCream   (0xffF0D38C);
    const juce::Colour deepInk     (0xff14120E);

    // 1. Внешний обелиск (острый верхний шпиль + нижний ромбовидный хвостовик)
    juce::Path outerObelisk;
    outerObelisk.startNewSubPath (centre.x, centre.y - scale * 1.00f);
    outerObelisk.lineTo (centre.x + scale * 0.23f, centre.y + scale * 0.42f);
    outerObelisk.lineTo (centre.x, centre.y + scale * 0.88f);
    outerObelisk.lineTo (centre.x - scale * 0.23f, centre.y + scale * 0.42f);
    outerObelisk.closeSubPath();

    // Тень под стрелкой для объёма
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillPath (outerObelisk, juce::AffineTransform::translation (0.0f, 3.0f));

    g.setColour (antiqueGold);
    g.fillPath (outerObelisk);

    // Внутренняя светлая вставка обелиска
    juce::Path innerObelisk;
    innerObelisk.startNewSubPath (centre.x, centre.y - scale * 0.84f);
    innerObelisk.lineTo (centre.x + scale * 0.16f, centre.y + scale * 0.39f);
    innerObelisk.lineTo (centre.x, centre.y + scale * 0.74f);
    innerObelisk.lineTo (centre.x - scale * 0.16f, centre.y + scale * 0.39f);
    innerObelisk.closeSubPath();

    g.setColour (warmCream);
    g.fillPath (innerObelisk);

    g.setColour (deepInk);
    g.strokePath (innerObelisk, juce::PathStrokeType (1.4f));
    g.strokePath (outerObelisk, juce::PathStrokeType (1.8f));

    // 2. Центральное орбитальное кольцо
    const float ringCy = centre.y + scale * 0.06f;
    const float ringOuterR = scale * 0.34f;
    const float ringInnerR = scale * 0.22f;

    juce::Path ringBand;
    ringBand.addEllipse (centre.x - ringOuterR, ringCy - ringOuterR, ringOuterR * 2.0f, ringOuterR * 2.0f);
    ringBand.addEllipse (centre.x - ringInnerR, ringCy - ringInnerR, ringInnerR * 2.0f, ringInnerR * 2.0f);
    ringBand.setUsingNonZeroWinding (false);

    g.setColour (antiqueGold);
    g.fillPath (ringBand);

    g.setColour (deepInk);
    g.drawEllipse (centre.x - ringOuterR, ringCy - ringOuterR, ringOuterR * 2.0f, ringOuterR * 2.0f, 1.6f);
    g.drawEllipse (centre.x - ringInnerR, ringCy - ringInnerR, ringInnerR * 2.0f, ringInnerR * 2.0f, 1.5f);

    // Тонкое светлое золотое кольцо посередине обода
    const float ringMidR = (ringOuterR + ringInnerR) * 0.5f;
    g.setColour (warmCream);
    g.drawEllipse (centre.x - ringMidR, ringCy - ringMidR, ringMidR * 2.0f, ringMidR * 2.0f, 1.3f);

    // 3. Тонкая вертикальная осевая стрела-игла сквозь всю геометрию
    g.setColour (deepInk);
    g.drawLine (centre.x, centre.y - scale * 0.96f, centre.x, centre.y + scale * 0.84f, 1.5f);

    // Маленький наконечник-ромб на самой вершине оси
    juce::Path tipDiamond;
    tipDiamond.startNewSubPath (centre.x, centre.y - scale * 1.00f);
    tipDiamond.lineTo (centre.x + scale * 0.045f, centre.y - scale * 0.88f);
    tipDiamond.lineTo (centre.x, centre.y - scale * 0.83f);
    tipDiamond.lineTo (centre.x - scale * 0.045f, centre.y - scale * 0.88f);
    tipDiamond.closeSubPath();
    g.setColour (deepInk);
    g.fillPath (tipDiamond);
}

void AureliaLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPosProportional,
                                           float rotaryStartAngle,
                                           float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height));
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 4.0f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const bool isMainSizeKnob = (slider.getName() == "SIZE");

    if (isMainSizeKnob)
    {
        // Радиальные золотые риски вокруг главного регулятора SIZE
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (numTicks - 1);
            const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float innerTick = radius + 2.0f;
            const float outerTick = radius + (i == 5 ? 8.5f : 5.5f);

            const float x1 = centre.x + std::sin (tickAngle) * innerTick;
            const float y1 = centre.y - std::cos (tickAngle) * innerTick;
            const float x2 = centre.x + std::sin (tickAngle) * outerTick;
            const float y2 = centre.y - std::cos (tickAngle) * outerTick;

            g.setColour (juce::Colour (0xffD4AF37).withAlpha (i == 5 ? 0.95f : 0.65f));
            g.drawLine (x1, y1, x2, y2, i == 5 ? 2.0f : 1.3f);
        }

        // Тёмный циферблат под главной стрелкой
        juce::ColourGradient dialGrad (juce::Colour (0xff0B131E), centre.x, centre.y - radius,
                                       juce::Colour (0xff050910), centre.x, centre.y + radius, false);
        g.setGradientFill (dialGrad);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Двойной золотой обод циферблата
        g.setColour (juce::Colour (0xffC9A43B));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 2.2f);
        g.setColour (juce::Colour (0xffF0D38C).withAlpha (0.45f));
        g.drawEllipse (centre.x - radius + 3.0f, centre.y - radius + 3.0f, (radius - 3.0f) * 2.0f, (radius - 3.0f) * 2.0f, 0.9f);

        // Вращающаяся главная геометрическая стрелка
        drawMainSizeArrow (g, centre, radius, angle);
    }
    else
    {
        // Компактные ручки IN, SAT, OUT
        const float r = radius - 1.0f;

        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (centre.x - r, centre.y - r + 2.5f, r * 2.0f, r * 2.0f);

        juce::ColourGradient knobGrad (juce::Colour (0xff152232), centre.x - r * 0.4f, centre.y - r * 0.6f,
                                       juce::Colour (0xff070C14), centre.x + r * 0.5f, centre.y + r * 0.7f, false);
        g.setGradientFill (knobGrad);
        g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);

        // Золотой кант
        g.setColour (juce::Colour (0xffC9A43B));
        g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 2.0f);

        // Белая риска-указатель
        const float ptrInner = r * 0.32f;
        const float ptrOuter = r * 0.82f;
        const float px1 = centre.x + std::sin (angle) * ptrInner;
        const float py1 = centre.y - std::cos (angle) * ptrInner;
        const float px2 = centre.x + std::sin (angle) * ptrOuter;
        const float py2 = centre.y - std::cos (angle) * ptrOuter;

        g.setColour (juce::Colour (0xffF5F2E8));
        g.drawLine (px1, py1, px2, py2, 2.4f);
    }
}

AureliaConsoleAudioProcessorEditor::AureliaConsoleAudioProcessorEditor (AureliaConsoleAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&customLookAndFeel);

    auto configureKnob = [this] (juce::Slider& s, const juce::String& name)
    {
        s.setName (name);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
        addAndMakeVisible (s);
    };

    configureKnob (inSlider, "IN");
    configureKnob (sizeSlider, "SIZE");
    configureKnob (satSlider, "SAT");
    configureKnob (outSlider, "OUT");

    inSlider.setDoubleClickReturnValue (true, 0.0);
    sizeSlider.setDoubleClickReturnValue (true, 50.0);
    satSlider.setDoubleClickReturnValue (true, 0.0);
    outSlider.setDoubleClickReturnValue (true, 0.0);

    inAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "input_db", inSlider);
    sizeAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "size_pct", sizeSlider);
    satAttachment  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "sat_pct", satSlider);
    outAttachment  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "output_db", outSlider);

    addAndMakeVisible (seqButton);
    addAndMakeVisible (cubButton);

    seqButton.onClick = [this]
    {
        setMode (currentMode == 1 ? 0 : 1);
    };

    cubButton.onClick = [this]
    {
        setMode (currentMode == 2 ? 0 : 2);
    };

    audioProcessor.apvts.addParameterListener ("console_mode", this);
    updateModeButtonsFromState();

    setSize (680, 450);
}

AureliaConsoleAudioProcessorEditor::~AureliaConsoleAudioProcessorEditor()
{
    audioProcessor.apvts.removeParameterListener ("console_mode", this);
    setLookAndFeel (nullptr);
}

void AureliaConsoleAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float)
{
    if (parameterID == "console_mode")
    {
        juce::MessageManager::callAsync ([this]
        {
            updateModeButtonsFromState();
            repaint();
        });
    }
}

void AureliaConsoleAudioProcessorEditor::setMode (int newMode)
void AureliaConsoleAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float)
{
    if (parameterID == "console_mode")
    {
        juce::MessageManager::callAsync ([this]
        {
            updateModeButtonsFromState();
            repaint();
        });
    }
}

void AureliaConsoleAudioProcessorEditor::setMode (int newMode)
{
    if (auto* param = audioProcessor.apvts.getParameter ("console_mode"))
    {
        const float normValue = param->convertTo0to1 (static_cast<float> (newMode));
        param->setValueNotifyingHost (normValue);
    }
}

void AureliaConsoleAudioProcessorEditor::updateModeButtonsFromState()
{
    currentMode = static_cast<int> (audioProcessor.apvts.getRawParameterValue ("console_mode")->load());

    auto styleModeButton = [] (juce::TextButton& btn, bool isActive, juce::Colour activeGlow)
    {
        btn.setColour (juce::TextButton::buttonColourId,
                       isActive ? activeGlow : juce::Colour (0xff0B121D));
        btn.setColour (juce::TextButton::buttonOnColourId, activeGlow);
        btn.setColour (juce::TextButton::textColourOffId,
                       isActive ? juce::Colour (0xff080D14) : juce::Colour (0xffD8D2C0));
        btn.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff080D14));
    };

    styleModeButton (seqButton, currentMode == 1, juce::Colour (0xff4DE8FF));
    styleModeButton (cubButton, currentMode == 2, juce::Colour (0xffF5B841));

    seqButton.repaint();
    cubButton.repaint();
}

void AureliaConsoleAudioProcessorEditor::drawDiamondTexture (juce::Graphics& g, juce::Rectangle<float> area)
{
    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (area.toNearestInt());

    const float stepX = 18.0f;
    const float stepY = 12.0f;

    g.setColour (juce::Colour (0xff162436).withAlpha (0.28f));

    for (float y = area.getY(); y < area.getBottom() + stepY; y += stepY)
    {
        for (float x = area.getX(); x < area.getRight() + stepX; x += stepX)
        {
            juce::Path diamond;
            diamond.startNewSubPath (x, y - stepY * 0.45f);
            diamond.lineTo (x + stepX * 0.45f, y);
            diamond.lineTo (x, y + stepY * 0.45f);
            diamond.lineTo (x - stepX * 0.45f, y);
            diamond.closeSubPath();
            g.strokePath (diamond, juce::PathStrokeType (0.85f));
        }
    }
}

void AureliaConsoleAudioProcessorEditor::drawTripleGoldFrame (juce::Graphics& g, juce::Rectangle<float> area)
{
    // Чуть более широкая трёхполосная золотая рамка по периметру
    const float cornerRadius = 14.0f;

    const auto outerRect  = area.reduced (8.0f);
    const auto middleRect = area.reduced (13.5f);
    const auto innerRect  = area.reduced (18.5f);

    g.setColour (juce::Colour (0xff9E7B2F));
    g.drawRoundedRectangle (outerRect, cornerRadius, 1.8f);

    g.setColour (juce::Colour (0xffE5C365));
    g.drawRoundedRectangle (middleRect, cornerRadius - 3.0f, 2.2f);

    g.setColour (juce::Colour (0xff8C6D27));
    g.drawRoundedRectangle (innerRect, cornerRadius - 6.0f, 1.4f);
}

void AureliaConsoleAudioProcessorEditor::drawCornerScrew (juce::Graphics& g, float cx, float cy, float radius)
{
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (cx - radius, cy - radius + 1.5f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient screwGrad (juce::Colour (0xffE8C972), cx - radius * 0.5f, cy - radius * 0.5f,
                                    juce::Colour (0xff6E5319), cx + radius * 0.6f, cy + radius * 0.6f, false);
    g.setGradientFill (screwGrad);
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff2A200B));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    // Шлиц винта
    const float slot = radius * 0.58f;
    g.drawLine (cx - slot, cy - slot * 0.4f, cx + slot, cy + slot * 0.4f, 1.3f);
}

void AureliaConsoleAudioProcessorEditor::drawAureliaLogo (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto centre = area.getCentre();
    const juce::Colour antiqueGold (0xffA6831E);
    const juce::Colour brightGold  (0xffE5C365);
    const juce::Colour laurelBlue  (0xff133B5C);
    const juce::Colour laurelLight (0xff275C88);

    // 1. Надпись AURELIA CONSOL с благородными засечками
    const auto textArea = area.withHeight (area.getHeight() * 0.56f);
    juce::Font logoFont (juce::FontOptions ("Georgia", 23.0f, juce::Font::bold));
    g.setFont (logoFont);

    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawText ("AURELIA CONSOL", textArea.translated (0.0f, 1.5f), juce::Justification::centred, false);

    g.setColour (brightGold);
    g.drawText ("AURELIA CONSOL", textArea, juce::Justification::centred, false);

    // 2. Тёмно-синие лавровые ветви по бокам
    auto drawLaurelBranch = [&] (float sideSign)
    {
        const float startX = centre.x + sideSign * 124.0f;
        const float endX   = centre.x + sideSign * 172.0f;
        const float baseY  = textArea.getCentreY() + 6.0f;

        juce::Path stem;
        stem.startNewSubPath (startX, baseY + 6.0f);
        stem.quadraticTo (centre.x + sideSign * 152.0f, baseY + 2.0f, endX, baseY - 12.0f);

        g.setColour (laurelLight);
        g.strokePath (stem, juce::PathStrokeType (1.6f));

        for (int i = 0; i < 4; ++i)
        {
            const float t = 0.22f + static_cast<float> (i) * 0.22f;
            const float lx = startX + (endX - startX) * t;
            const float ly = baseY + 5.0f - t * 16.0f;

            for (int pair = -1; pair <= 1; pair += 2)
            {
                juce::Path leaf;
                const float leafAngle = (sideSign > 0 ? -0.55f : 0.55f) + pair * 0.52f;
                leaf.addEllipse (-2.4f, -6.5f, 4.8f, 13.0f);
                leaf.applyTransform (juce::AffineTransform::rotation (leafAngle).translated (lx, ly + pair * 3.0f));

                g.setColour (laurelBlue);
                g.fillPath (leaf);
                g.setColour (laurelLight);
                g.strokePath (leaf, juce::PathStrokeType (0.9f));
            }
        }
    };

    drawLaurelBranch (-1.0f);
    drawLaurelBranch (1.0f);

    // 3. Каллиграфический росчерк-бесконечность снизу под надписью
    const float flourishY = textArea.getBottom() + 7.0f;
    juce::Path flourish;
    flourish.startNewSubPath (centre.x - 108.0f, flourishY);
    flourish.cubicTo (centre.x - 42.0f, flourishY - 7.0f,
                      centre.x - 18.0f, flourishY + 11.0f,
                      centre.x, flourishY + 2.0f);
    flourish.cubicTo (centre.x + 18.0f, flourishY - 7.0f,
                      centre.x + 42.0f, flourishY + 11.0f,
                      centre.x + 108.0f, flourishY);

    g.setColour (antiqueGold);
    g.strokePath (flourish, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Центральная петля-узел росчерка
    juce::Path loop;
    loop.addEllipse (centre.x - 22.0f, flourishY - 4.5f, 44.0f, 10.0f);
    g.setColour (brightGold.withAlpha (0.85f));
    g.strokePath (loop, juce::PathStrokeType (1.3f));
}

void AureliaConsoleAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Глубокий консольный тёмно-синий градиент корпуса
    juce::ColourGradient bgGrad (juce::Colour (0xff0B131E), bounds.getCentreX(), 0.0f,
                                 juce::Colour (0xff050910), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    // Фактура ромбов внутри рамки
    drawDiamondTexture (g, bounds.reduced (19.0f));

    // Широкая тройная золотая рамка
    drawTripleGoldFrame (g, bounds);

    // Четыре угловых латунных винта
    drawCornerScrew (g, 28.0f, 28.0f, 6.0f);
    drawCornerScrew (g, bounds.getWidth() - 28.0f, 28.0f, 6.0f);
    drawCornerScrew (g, 28.0f, bounds.getHeight() - 28.0f, 6.0f);
    drawCornerScrew (g, bounds.getWidth() - 28.0f, bounds.getHeight() - 28.0f, 6.0f);

    // Верхний индикатор режима ANALOG по центру
    const float ledCx = bounds.getCentreX();
    const float ledCy = 40.0f;
    const bool isAnalogActive = (currentMode == 0);

    if (isAnalogActive)
    {
        g.setColour (juce::Colour (0xffF5C95D).withAlpha (0.35f));
        g.fillEllipse (ledCx - 12.0f, ledCy - 12.0f, 24.0f, 24.0f);
    }

    g.setColour (isAnalogActive ? juce::Colour (0xffFFE082) : juce::Colour (0xff233042));
    g.fillEllipse (ledCx - 6.5f, ledCy - 6.5f, 13.0f, 13.0f);
    g.setColour (juce::Colour (0xffC9A43B));
    g.drawEllipse (ledCx - 6.5f, ledCy - 6.5f, 13.0f, 13.0f, 1.4f);

    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.setColour (isAnalogActive ? juce::Colour (0xffF0D38C) : juce::Colour (0xff8C96A6));
    g.drawText ("ANALOG", static_cast<int> (ledCx - 45.0f), 50, 90, 16, juce::Justification::centred, false);

    // Подпись главного регулятора SIZE над центральной стрелкой
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffF5F2E8));
    g.drawText ("SIZE", static_cast<int> (ledCx - 40.0f), 72, 80, 18, juce::Justification::centred, false);

    // Гордый герб AURELIA CONSOL между большой стрелкой и нижним рядом ручек
    drawAureliaLogo (g, juce::Rectangle<float> (bounds.getCentreX() - 210.0f, 286.0f, 420.0f, 48.0f));

    // Подписи под нижними компактными ручками IN, SAT, OUT
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffE8E2D0));

    g.drawText ("IN",  inSlider.getX(),  inSlider.getBottom() + 2,  inSlider.getWidth(),  18, juce::Justification::centred, false);
    g.drawText ("SAT", satSlider.getX(), satSlider.getBottom() + 2, satSlider.getWidth(), 18, juce::Justification::centred, false);
    g.drawText ("OUT", outSlider.getX(), outSlider.getBottom() + 2, outSlider.getWidth(), 18, juce::Justification::centred, false);
}

void AureliaConsoleAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int cx = w / 2;

    // Верхние кнопки режимов SEQ и CUB
    seqButton.setBounds (74, 34, 88, 32);
    cubButton.setBounds (w - 74 - 88, 34, 88, 32);

    // Главная центральная ручка SIZE с большой геометрической стрелкой
    const int mainSizeDiameter = 192;
    sizeSlider.setBounds (cx - mainSizeDiameter / 2, 92, mainSizeDiameter, mainSizeDiameter);

    // Нижний ряд компактных ручек: IN (слева), SAT (между IN и OUT), OUT (справа)
    const int smallKnobSize = 66;
    const int bottomRowY = 342;

    inSlider.setBounds  (118 - smallKnobSize / 2, bottomRowY, smallKnobSize, smallKnobSize);
    satSlider.setBounds (cx - smallKnobSize / 2,  bottomRowY, smallKnobSize, smallKnobSize);
    outSlider.setBounds (w - 118 - smallKnobSize / 2, bottomRowY, smallKnobSize, smallKnobSize);
}

