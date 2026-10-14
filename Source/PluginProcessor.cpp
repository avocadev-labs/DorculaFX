#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

//==============================================================================
DorculaFXAudioProcessor::DorculaFXAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    inputGainParam  = apvts.getRawParameterValue (ParamIDs::inputGain);
    driveParam      = apvts.getRawParameterValue (ParamIDs::drive);
    outputGainParam = apvts.getRawParameterValue (ParamIDs::outputGain);
    mixParam        = apvts.getRawParameterValue (ParamIDs::mix);

    jassert (inputGainParam != nullptr && driveParam != nullptr
             && outputGainParam != nullptr && mixParam != nullptr);
}

juce::AudioProcessorValueTreeState::ParameterLayout DorculaFXAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto dB = [] (float v, int) { return String (v, 1) + " dB"; };
    auto pc = [] (float v, int) { return String (roundToInt (v)) + " %"; };

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::inputGain, 1 }, "Input",
        NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dB)));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::drive, 1 }, "Drive",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f,
        AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (pc)));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::outputGain, 1 }, "Output",
        NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dB)));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (pc)));

    return layout;
}

//==============================================================================
void DorculaFXAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto numChannels = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());
    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, numChannels };

    inputGain.prepare (spec);
    inputGain.setRampDurationSeconds (0.02);
    outputGain.prepare (spec);
    outputGain.setRampDurationSeconds (0.02);

    oversampling.reset();
    oversampling.initProcessing ((size_t) samplesPerBlock);

    dryWet.prepare (spec);
    dryWet.setMixingRule (juce::dsp::DryWetMixingRule::linear);
    dryWet.setWetLatency (oversampling.getLatencyInSamples());

    driveSmoothed.reset (sampleRate, 0.02);
    driveSmoothed.setCurrentAndTargetValue (1.0f);

    setLatencySamples (juce::roundToInt (oversampling.getLatencyInSamples()));
}

void DorculaFXAudioProcessor::releaseResources()
{
    oversampling.reset();
}

bool DorculaFXAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    if (in != out)
        return false;

    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

//==============================================================================
void DorculaFXAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numInputChannels  = getTotalNumInputChannels();
    const auto numOutputChannels = getTotalNumOutputChannels();
    const auto numSamples        = buffer.getNumSamples();

    for (int ch = numInputChannels; ch < numOutputChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    // Parameter reads: lock-free atomics, no string lookups on the audio thread.
    inputGain.setGainDecibels  (inputGainParam->load (std::memory_order_relaxed));
    outputGain.setGainDecibels (outputGainParam->load (std::memory_order_relaxed));
    dryWet.setWetMixProportion (mixParam->load (std::memory_order_relaxed) * 0.01f);

    // Drive 0..100 % -> 0..36 dB of pre-gain into the shaper.
    const auto driveDb = driveParam->load (std::memory_order_relaxed) * 0.36f;
    driveSmoothed.setTargetValue (juce::Decibels::decibelsToGain (driveDb));

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    dryWet.pushDrySamples (block);

    inputGain.process (ctx);

    // Saturate at 2x the sample rate to keep the harmonics below Nyquist.
    auto osBlock = oversampling.processSamplesUp (block);
    const auto osChannels = osBlock.getNumChannels();
    const auto osSamples  = osBlock.getNumSamples();

    // Drive is smoothed per sample. The level is partly compensated (1/sqrt(pre)) so that turning
    // drive up adds crunch without a big jump in loudness; small signals stay at unity gain.
    if (driveSmoothed.isSmoothing())
    {
        for (size_t i = 0; i < osSamples; ++i)
        {
            const auto pre  = driveSmoothed.getNextValue();
            const auto post = 1.0f / std::sqrt (pre);

            for (size_t ch = 0; ch < osChannels; ++ch)
            {
                auto* data = osBlock.getChannelPointer (ch);
                data[i] = std::tanh (data[i] * pre) * post;
            }
        }
    }
    else
    {
        const auto pre  = driveSmoothed.getTargetValue();
        const auto post = 1.0f / std::sqrt (pre);

        for (size_t ch = 0; ch < osChannels; ++ch)
        {
            auto* data = osBlock.getChannelPointer (ch);

            for (size_t i = 0; i < osSamples; ++i)
                data[i] = std::tanh (data[i] * pre) * post;
        }
    }

    oversampling.processSamplesDown (block);

    outputGain.process (ctx);

    dryWet.mixWetSamples (block);
}

//==============================================================================
juce::AudioProcessorEditor* DorculaFXAudioProcessor::createEditor()
{
    return new DorculaFXAudioProcessorEditor (*this);
}

//==============================================================================
void DorculaFXAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DorculaFXAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DorculaFXAudioProcessor();
}
