/*
  ==============================================================================

    BBD Delay 2 | PluginEditor.h

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

//==============================================================================
namespace BBDDelay2Colours
{
    const juce::Colour chassis     { 0xffd6495c };
    const juce::Colour chassisDark { 0xffa83548 };
    const juce::Colour knobBody    { 0xff1a1a1a };
    const juce::Colour knobEdge    { 0xff333333 };
    const juce::Colour knobPointer { 0xfff0f0f0 };
    const juce::Colour labelText   { 0xff000000 };
}
//==============================================================================
class BBDDelay2LookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;
};
//==============================================================================
class LEDButton : public juce::Button
{
public:
    LEDButton() : juce::Button ("bypass")
    {
        setClickingTogglesState (true);
        setToggleState (false, juce::dontSendNotification);
    }
    void paintButton (juce::Graphics& g, bool, bool) override;
};
//==============================================================================
class BBDDelay2Editor : public juce::AudioProcessorEditor
{
public:
    explicit BBDDelay2Editor (BBDDelay2Processor&);
    ~BBDDelay2Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    BBDDelay2Processor& proc;
    BBDDelay2LookAndFeel     lnf;
    juce::Slider rateSlider, echoSlider, intensitySlider;
    juce::Label  rateLabel,  echoLabel,  intensityLabel;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> rateAtt, echoAtt, intensityAtt;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ButtonAttachment> bypassAtt;
    juce::Label titleLabel;
    LEDButton   ledButton;
    // Reference design size used for proportional scaling
    static constexpr float designW = 300.0f;
    static constexpr float designH = 300.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BBDDelay2Editor)
};