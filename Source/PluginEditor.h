#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

//==============================================================================
/** Dark, flat look with an arc-style rotary knob. */
class DorculaLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    DorculaLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getLabelFont (juce::Label&) override;

    static const juce::Colour background, panel, track, accent, accentDim, text, textDim;
};

//==============================================================================
class DorculaFXAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DorculaFXAudioProcessorEditor (DorculaFXAudioProcessor&);
    ~DorculaFXAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (Knob&, const juce::String& paramID, const juce::String& title);

    DorculaFXAudioProcessor& processorRef;
    DorculaLookAndFeel lookAndFeel;

    Knob inputKnob, driveKnob, outputKnob, mixKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DorculaFXAudioProcessorEditor)
};
