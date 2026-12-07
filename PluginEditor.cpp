#include "PluginEditor.h"

//==============================================================================
// Рисуем крутилку: тонкая дуга, мягкий круг и палочка-указатель
void ForestLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                          juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (8.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const float lineW = 3.0f;
    const float arcR = radius - lineW;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (Forest::mossDim);
    g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (Forest::moss);
    g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float innerR = arcR * 0.72f;
    g.setColour (Forest::knobBg);
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (Forest::mossDim.withAlpha (0.7f));
    g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

    const juce::Point<float> dir (std::sin (angle), -std::cos (angle));
    const auto p1 = centre + dir * (innerR * 0.35f);
    const auto p2 = centre + dir * (innerR * 0.9f);
    g.setColour (Forest::cream);
    g.drawLine (juce::Line<float> (p1, p2), 2.5f);
}

//==============================================================================
MossCompEditor::MossCompEditor (MossCompProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setupKnob (knobs[0], "threshold", "THRESHOLD", [] (double v) { return juce::String (v, 1) + " dB"; });
    setupKnob (knobs[1], "ratio",     "RATIO",     [] (double v) { return juce::String (v, 1) + " : 1"; });
    setupKnob (knobs[2], "attack",    "ATTACK",    [] (double v)
               { return (v < 10.0 ? juce::String (v, 1) : juce::String (juce::roundToInt (v))) + " ms"; });
    setupKnob (knobs[3], "release",   "RELEASE",   [] (double v) { return juce::String (juce::roundToInt (v)) + " ms"; });
    setupKnob (knobs[4], "knee",      "KNEE",      [] (double v) { return juce::String (v, 1) + " dB"; });
    setupKnob (knobs[5], "makeup",    "MAKEUP",    [] (double v) { return "+" + juce::String (v, 1) + " dB"; });
    setupKnob (knobs[6], "mix",       "MIX",       [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; });

    setSize (760, 400);
    startTimerHz (30);
}

MossCompEditor::~MossCompEditor()
{
    for (auto& k : knobs)
        k.slider.setLookAndFeel (nullptr);
}

void MossCompEditor::setupKnob (Knob& k, const juce::String& paramId, const juce::String& name,
                                std::function<juce::String (double)> format)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
    k.slider.setLookAndFeel (&laf);
    k.slider.textFromValueFunction = std::move (format);
    k.slider.setColour (juce::Slider::textBoxTextColourId, Forest::cream);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);

    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::Font (juce::FontOptions (12.0f)));
    k.label.setColour (juce::Label::textColourId, Forest::fog);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.apvts, paramId, k.slider);
    k.slider.updateText();
}

//==============================================================================
static void drawTree (juce::Graphics& g, float cx, float baseY, float h, juce::Colour c)
{
    g.setColour (c);
    const float w = h * 0.45f;

    for (int t = 0; t < 3; ++t)
    {
        const float tierTop    = baseY - h + (float) t * h * 0.27f;
        const float tierBottom = tierTop + h * 0.45f;
        const float halfW      = w * (0.5f + 0.25f * (float) t);

        juce::Path tri;
        tri.addTriangle (cx, tierTop, cx - halfW, tierBottom, cx + halfW, tierBottom);
        g.fillPath (tri);
    }
}

void MossCompEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Фон: ночное небо над лесом
    g.setGradientFill (juce::ColourGradient (Forest::bgTop, 0.0f, 0.0f,
                                             Forest::bgBot, 0.0f, bounds.getHeight(), false));
    g.fillAll();

    // Светлячки
    for (int i = 0; i < 26; ++i)
    {
        const float fx = std::fmod ((float) i * 97.31f, bounds.getWidth());
        const float fy = 90.0f + std::fmod ((float) i * 53.7f, 230.0f);
        const float r  = 1.0f + (float) (i % 3) * 0.6f;
        g.setColour (Forest::moss.withAlpha (0.10f + 0.04f * (float) (i % 4)));
        g.fillEllipse (fx, fy, r, r);
    }

    // Лес внизу: задний ряд (светлее) и передний (темнее)
    const float baseY = bounds.getHeight();
    for (float x = -10.0f; x < bounds.getWidth() + 40.0f; x += 40.0f)
    {
        const float h = 85.0f + 22.0f * std::sin (x * 0.045f) + 12.0f * std::sin (x * 0.11f);
        drawTree (g, x, baseY - 8.0f, h, juce::Colour (0xff1a2f23));
    }
    for (float x = 12.0f; x < bounds.getWidth() + 40.0f; x += 58.0f)
    {
        const float h = 62.0f + 18.0f * std::sin (x * 0.07f + 1.3f) + 10.0f * std::sin (x * 0.19f);
        drawTree (g, x, baseY + 4.0f, h, juce::Colour (0xff0d1a13));
    }

    // Заголовок
    g.setColour (Forest::cream);
    g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
    g.drawText ("moss comp", 30, 22, 220, 30, juce::Justification::centredLeft);
    g.setColour (Forest::fog);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("compressor", 31, 48, 220, 18, juce::Justification::centredLeft);

    // Индикатор сжатия (GR)
    auto m = meterArea.toFloat();
    auto textArea = m.removeFromLeft (130.0f);
    g.setColour (Forest::fog);
    g.drawText ("GR  -" + juce::String (displayedGr, 1) + " dB",
                textArea.toNearestInt(), juce::Justification::centredRight);

    auto bar = m.withSizeKeepingCentre (m.getWidth() - 12.0f, 6.0f).withX (m.getX() + 12.0f);
    g.setColour (Forest::mossDim);
    g.fillRoundedRectangle (bar, 3.0f);

    const float fill = juce::jlimit (0.0f, 1.0f, displayedGr / 24.0f);
    auto filled = bar.withLeft (bar.getRight() - bar.getWidth() * fill);
    g.setColour (Forest::moss);
    g.fillRoundedRectangle (filled, 3.0f);
}

void MossCompEditor::resized()
{
    meterArea = { getWidth() - 30 - 380, 28, 380, 24 };

    auto area = getLocalBounds().reduced (30, 0);
    area.removeFromTop (100);
    area.removeFromBottom (110);

    const int colW = area.getWidth() / (int) knobs.size();
    for (auto& k : knobs)
    {
        auto col = area.removeFromLeft (colW);
        k.label.setBounds (col.removeFromTop (20));
        k.slider.setBounds (col);
    }
}

void MossCompEditor::timerCallback()
{
    const float target = proc.gainReductionDb.load();

    if (target > displayedGr)
        displayedGr = target;
    else
        displayedGr += (target - displayedGr) * 0.15f;

    repaint (meterArea);
}
