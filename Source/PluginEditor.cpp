/*
  ==============================================================================

    BBD Delay 2 | PluginEditor.cpp

  ==============================================================================
*/

#include "PluginEditor.h"

//==============================================================================
void BBDDelay2LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float startAngle, float endAngle,
                                       juce::Slider&)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle  = startAngle + sliderPos * (endAngle - startAngle);
    juce::ColourGradient grad (BBDDelay2Colours::knobEdge,  centre.x - radius * 0.4f, centre.y - radius * 0.4f,
                               BBDDelay2Colours::knobBody,  centre.x + radius * 0.4f, centre.y + radius * 0.4f,
                               false);
    g.setGradientFill (grad);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);
    juce::Path pointer;
    const float innerR = radius * 0.35f;
    const float outerR = radius * 0.92f;
    pointer.startNewSubPath (centre.x + innerR * std::sin (angle),
                             centre.y - innerR * std::cos (angle));
    pointer.lineTo (centre.x + outerR * std::sin (angle),
                    centre.y - outerR * std::cos (angle));
    g.setColour (BBDDelay2Colours::knobPointer);
    const float strokeWidth = juce::jmax (1.0f, radius * 0.12f);
    g.strokePath (pointer, juce::PathStrokeType (strokeWidth, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}
//==============================================================================
void LEDButton::paintButton (juce::Graphics& g, bool, bool)
{
    auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    auto d = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto circle = juce::Rectangle<float> (d, d).withCentre (bounds.getCentre());
    // ToggleState = "bypass aktiv" → LED aus
    const bool ledOn = ! getToggleState();
    const juce::Colour lit { 0xffff2020 };
    const juce::Colour dim { 0xff501010 };
    if (ledOn)
    {
        g.setColour (lit.withAlpha (0.35f));
        g.fillEllipse (circle.expanded (3.0f));
    }
    g.setColour (ledOn ? lit : dim);
    g.fillEllipse (circle);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (circle, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (ledOn ? 0.5f : 0.15f));
    g.fillEllipse (circle.getX() + circle.getWidth() * 0.25f,
                   circle.getY() + circle.getHeight() * 0.20f,
                   circle.getWidth() * 0.30f,
                   circle.getHeight() * 0.30f);
}
//==============================================================================
BBDDelay2Editor::BBDDelay2Editor (BBDDelay2Processor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    auto setup = [this] (juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (s);
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, BBDDelay2Colours::labelText);
        // Font size will be set proportionally in resized()
        addAndMakeVisible (l);
    };
    setup (rateSlider,      rateLabel,      "REPEAT RATE");
    setup (echoSlider,      echoLabel,      "ECHO");
    setup (intensitySlider, intensityLabel, "INTENSITY");
    rateAtt      = std::make_unique<SliderAttachment> (proc.apvts, "delayMs",  rateSlider);
    echoAtt      = std::make_unique<SliderAttachment> (proc.apvts, "feedback", echoSlider);
    intensityAtt = std::make_unique<SliderAttachment> (proc.apvts, "mix",      intensitySlider);
    titleLabel.setText ("BBD Delay 2", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setColour (juce::Label::textColourId, BBDDelay2Colours::labelText);
    // Font size will be set proportionally in resized()
    addAndMakeVisible (titleLabel);
    addAndMakeVisible (ledButton);
    bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, "bypass", ledButton);
    setResizable (true, true);
    setResizeLimits (300, 300, 2000, 2000);
    getConstrainer()->setFixedAspectRatio (designW / designH);
    setSize (static_cast<int> (designW), static_cast<int> (designH));
}
BBDDelay2Editor::~BBDDelay2Editor()
{
    setLookAndFeel (nullptr);
}
void BBDDelay2Editor::paint (juce::Graphics& g)
{
    juce::ColourGradient grad (BBDDelay2Colours::chassis.brighter (0.10f), 0.0f, 0.0f,
                               BBDDelay2Colours::chassisDark,            0.0f, (float) getHeight(),
                               false);
    g.setGradientFill (grad);
    g.fillAll();
    // Border thickness scales with window size
    const float scale = juce::jmin ((float) getWidth()  / designW,
                                    (float) getHeight() / designH);
    g.setColour (BBDDelay2Colours::chassisDark.darker (0.4f));
    g.drawRect (getLocalBounds(), juce::jmax (1, juce::roundToInt (2.0f * scale)));
}
void BBDDelay2Editor::resized()
{
    // Proportional scale factor (keep aspect ratio already enforced by constrainer)
    const float scale = juce::jmin ((float) getWidth()  / designW,
                                    (float) getHeight() / designH);
    auto area = getLocalBounds().reduced (juce::roundToInt (14.0f * scale));
    // Title
    const int titleH = juce::roundToInt (26.0f * scale);
    titleLabel.setBounds (area.removeFromTop (titleH));
    titleLabel.setFont (juce::Font (juce::FontOptions (20.0f * scale).withStyle ("Bold")));
    // LED
    const int ledRowH = juce::roundToInt (26.0f * scale);
    auto ledRow = area.removeFromTop (ledRowH);
    const int ledSize = juce::roundToInt (20.0f * scale);
    ledButton.setBounds (ledRow.withSizeKeepingCentre (ledSize, ledSize));
    area.removeFromTop (juce::roundToInt (8.0f * scale));
    // Top row: REPEAT RATE + INTENSITY
    auto topRow = area.removeFromTop (juce::roundToInt (110.0f * scale));
    const int halfW = topRow.getWidth() / 2;
    auto placeLabelBelow = [scale] (juce::Rectangle<int> r, juce::Slider& s, juce::Label& l)
    {
        const int labelH = juce::roundToInt (18.0f * scale);
        l.setBounds (r.removeFromBottom (labelH));
        l.setFont (juce::Font (juce::FontOptions (12.0f * scale).withStyle ("Bold")));

        const int padding = juce::roundToInt (6.0f * scale);
        auto knobArea = r.reduced (padding);
        const int size = juce::jmin (knobArea.getWidth(), knobArea.getHeight());
        s.setBounds (knobArea.withSizeKeepingCentre (size, size));
    };
    placeLabelBelow (topRow.removeFromLeft (halfW), rateSlider,      rateLabel);
    placeLabelBelow (topRow,                        intensitySlider, intensityLabel);
    area.removeFromTop (juce::roundToInt (10.0f * scale));
    // Bottom row: ECHO (centred)
    auto bottomRow = area.removeFromTop (juce::roundToInt (110.0f * scale));
    const int knobArea = juce::roundToInt (110.0f * scale);
    auto smallArea = bottomRow.withSizeKeepingCentre (knobArea, bottomRow.getHeight());
    const int labelH = juce::roundToInt (18.0f * scale);
    echoLabel.setBounds (smallArea.removeFromTop (labelH));
    echoLabel.setFont (juce::Font (juce::FontOptions (12.0f * scale).withStyle ("Bold")));
    echoSlider.setBounds (smallArea.reduced (juce::roundToInt (6.0f * scale)));
}