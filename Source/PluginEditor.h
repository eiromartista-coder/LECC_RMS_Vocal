#pragma once
#include "PluginProcessor.h"

class LeccLook : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int height) override
    {
        return juce::Font (juce::FontOptions (height > 50 ? 19.0f : 13.0f, juce::Font::bold));
    }
};

class LeccEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LeccEditor (LeccProcessor&);
    ~LeccEditor() override { stopTimer(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawDial (juce::Graphics&, juce::Rectangle<float>, float db, const juce::String&);

    LeccLook look;
    LeccProcessor& proc;
    juce::Slider sens;
    juce::TextButton readButton, writeButton, resetButton { "RESET" }, bypassButton { "BYPASS" }, saveButton;
    std::unique_ptr<juce::FileChooser> chooser;
    int savedTicks = 0;
    juce::AudioProcessorValueTreeState::SliderAttachment sensAttach;
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LeccEditor)
};
