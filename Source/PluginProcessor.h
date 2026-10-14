#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace ParamIDs
{
    inline constexpr auto inputGain  = "inputGain";
    inline constexpr auto drive      = "drive";
    inline constexpr auto outputGain = "outputGain";
    inline constexpr auto mix        = "mix";
}

/**
    DorculaFX: input gain -> 2x oversampled tanh saturation -> output gain, blended with the dry
    signal (latency compensated). All parameters are hosted in an AudioProcessorValueTreeState,
    so they are automatable and saved with the session.
*/
class DorculaFXAudioProcessor final : public juce::AudioProcessor
{
public:
    DorculaFXAudioProcessor();
    ~DorculaFXAudioProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==============================================================================
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==============================================================================
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Raw parameter pointers: read atomically on the audio thread, never looked up by string there.
    std::atomic<float>* inputGainParam  = nullptr;
    std::atomic<float>* driveParam      = nullptr;
    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* mixParam        = nullptr;

    // DSP. Everything here is allocated in prepareToPlay(), never in processBlock().
    juce::dsp::Gain<float> inputGain, outputGain;
    juce::dsp::Oversampling<float> oversampling { 2, 1,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::dsp::DryWetMixer<float> dryWet;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> driveSmoothed { 1.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DorculaFXAudioProcessor)
};
