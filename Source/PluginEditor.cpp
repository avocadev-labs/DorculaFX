#include "PluginEditor.h"

//==============================================================================
const juce::Colour DorculaLookAndFeel::background { 0xff14151a };
const juce::Colour DorculaLookAndFeel::panel      { 0xff1d1f26 };
const juce::Colour DorculaLookAndFeel::track      { 0xff2c2f3a };
const juce::Colour DorculaLookAndFeel::accent     { 0xffff4f6d };
const juce::Colour DorculaLookAndFeel::accentDim  { 0xff8a2f40 };
const juce::Colour DorculaLookAndFeel::text       { 0xfff2f3f7 };
const juce::Colour DorculaLookAndFeel::textDim    { 0xff8d92a3 };

DorculaLookAndFeel::DorculaLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, accent.withAlpha (0.4f));
    setColour (juce::Label::textColourId, textDim);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::CaretComponent::caretColourId, accent);
}

void DorculaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto lineW  = juce::jmax (3.0f, radius * 0.12f);
    const auto arcR   = radius - lineW * 0.5f;

    // Background track
    juce::Path bg;
    bg.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (track);
    g.strokePath (bg, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Value arc
    if (sliderPos > 0.0f)
    {
        juce::Path val;
        val.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (slider.isEnabled() ? accent : accentDim);
        g.strokePath (val, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Knob body
    const auto bodyR = arcR - lineW * 1.6f;
    g.setColour (panel.brighter (0.08f));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (track);
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // Pointer
    juce::Path p;
    const auto pointerLen = bodyR * 0.55f;
    const auto pointerW   = juce::jmax (2.0f, bodyR * 0.08f);
    p.addRoundedRectangle (-pointerW * 0.5f, -bodyR + 4.0f, pointerW, pointerLen, pointerW * 0.5f);
    p.applyTransform (juce::AffineTransform::rotation (angle).translated (centre));
    g.setColour (text);
    g.fillPath (p);
}

juce::Label* DorculaLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setJustificationType (juce::Justification::centred);
    l->setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    l->setColour (juce::Label::textColourId, text);
    return l;
}

juce::Font DorculaLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (13.0f, juce::Font::bold));
}

//==============================================================================
DorculaFXAudioProcessorEditor::DorculaFXAudioProcessorEditor (DorculaFXAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);

    setupKnob (inputKnob,  ParamIDs::inputGain,  "INPUT");
    setupKnob (driveKnob,  ParamIDs::drive,      "DRIVE");
    setupKnob (outputKnob, ParamIDs::outputGain, "OUTPUT");
    setupKnob (mixKnob,    ParamIDs::mix,        "MIX");

    setResizable (true, true);
    setResizeLimits (420, 220, 1260, 660);
    getConstrainer()->setFixedAspectRatio (560.0 / 300.0);
    setSize (560, 300);
}

DorculaFXAudioProcessorEditor::~DorculaFXAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void DorculaFXAudioProcessorEditor::setupKnob (Knob& k, const juce::String& paramID, const juce::String& title)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                  juce::MathConstants<float>::pi * 2.75f, true);
    addAndMakeVisible (k.slider);

    k.label.setText (title, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.getAPVTS(), paramID, k.slider);

    // SliderAttachment sets the slider's range in parameter units; make double-click return the
    // real default (e.g. 0 dB, 25 %) rather than the normalised one.
    if (auto* param = processorRef.getAPVTS().getParameter (paramID))
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            k.slider.setDoubleClickReturnValue (true, ranged->convertFrom0to1 (ranged->getDefaultValue()));
}

void DorculaFXAudioProcessorEditor::paint (juce::Graphics& g)
{
    using LF = DorculaLookAndFeel;
    auto bounds = getLocalBounds().toFloat();

    g.fillAll (LF::background);

    // Header
    auto header = bounds.removeFromTop (bounds.getHeight() * 0.18f);
    g.setColour (LF::text);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (16.0f, header.getHeight() * 0.42f), juce::Font::bold)));
    g.drawText ("DORCULA", header.reduced (header.getHeight() * 0.5f, 0.0f), juce::Justification::centredLeft);

    const auto titleW = g.getCurrentFont().getStringWidthFloat ("DORCULA ");
    g.setColour (LF::accent);
    g.drawText ("FX", header.reduced (header.getHeight() * 0.5f, 0.0f).withTrimmedLeft (titleW),
                juce::Justification::centredLeft);

    g.setColour (LF::textDim);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (10.0f, header.getHeight() * 0.24f))));
    g.drawText ("SATURATOR", header.reduced (header.getHeight() * 0.5f, 0.0f), juce::Justification::centredRight);

    // Panel behind the knobs
    auto panel = bounds.reduced (bounds.getHeight() * 0.06f);
    g.setColour (LF::panel);
    g.fillRoundedRectangle (panel, 12.0f);
    g.setColour (LF::track);
    g.drawRoundedRectangle (panel, 12.0f, 1.0f);
}

void DorculaFXAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop (juce::roundToInt (bounds.getHeight() * 0.18f));
    auto panel = bounds.reduced (juce::roundToInt (bounds.getHeight() * 0.06f));
    panel = panel.reduced (juce::roundToInt (panel.getWidth() * 0.03f), juce::roundToInt (panel.getHeight() * 0.08f));

    Knob* knobs[] = { &inputKnob, &driveKnob, &outputKnob, &mixKnob };
    const auto cellW = panel.getWidth() / 4;

    for (auto* k : knobs)
    {
        auto cell = panel.removeFromLeft (cellW);
        k->label.setBounds (cell.removeFromTop (20));
        k->slider.setBounds (cell.reduced (4));
    }
}
