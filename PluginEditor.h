#pragma once

#include "PluginProcessor.h"
#include <array>

// Палитра "ночной лес"
namespace Forest
{
    inline const juce::Colour bgTop   { 0xff0b1511 };
    inline const juce::Colour bgBot   { 0xff13241b };
    inline const juce::Colour moss    { 0xff9cc27a };
    inline const juce::Colour mossDim { 0xff2c4636 };
    inline const juce::Colour cream   { 0xffe8e4d4 };
    inline const juce::Colour fog     { 0xff7f9486 };
    inline const juce::Colour knobBg  { 0xff16251c };
}

class ForestLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class MossCompEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit MossCompEditor (MossCompProcessor&);
    ~MossCompEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (Knob& k, const juce::String& paramId, const juce::String& name,
                    std::function<juce::String (double)> format);

    MossCompProcessor& proc;
    ForestLookAndFeel laf; // объявлен ДО крутилок, чтобы удаляться после них
    std::array<Knob, 7> knobs;

    juce::Rectangle<int> meterArea;
    float displayedGr = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MossCompEditor)
};
