#pragma once
#include "PluginProcessor.h"

class LeccEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LeccEditor (LeccProcessor&);
    ~LeccEditor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawMeter (juce::Graphics&, juce::Rectangle<int>, float db, const juce::String&);

    LeccProcessor& proc;
    juce::Slider sens;
    juce::TextButton readButton, writeButton, resetButton { "RESET" }, bypassButton { "BYPASS" }, saveButton;
    std::unique_ptr<juce::FileChooser> chooser;
    int savedTicks = 0;
    juce::AudioProcessorValueTreeState::SliderAttachment sensAttach;
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LeccEditor)
};
