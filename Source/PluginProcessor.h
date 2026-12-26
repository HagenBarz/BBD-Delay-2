/*
  ==============================================================================

    BBD Delay 2 | PluginProcessor.h

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

//==============================================================================
class BBDLine
{
public:
    BBDLine() = default;

    void prepare (double sampleRate, int maxDelaySamples);
    void reset();

    float process (float input, float delaySamples, float clockHz);

private:
    double sr          = 44100.0;
    double bbdRate     = 20000.0;
    float  lastClockHz = -1.0f;
    float  dcState     = 0.0f;
    float  dcCoeff     = 0.995f;

    std::vector<float> buffer;
    int bufferSize = 1 << 15;
    int writePos   = 0;

    juce::dsp::StateVariableTPTFilter<float> preLpf1, preLpf2;
    juce::dsp::StateVariableTPTFilter<float> postLpf1, postLpf2;
};

//==============================================================================
class Compander
{
public:
    void prepare (double sampleRate);
    void reset();
    float process (float x, float ratio);

private:
    double sr  = 44100.0;
    float  env = 0.0f;
    float  atk = 0.99f;
    float  rel = 0.999f;
};

//==============================================================================
class BBDDelay2Processor : public juce::AudioProcessor
{
public:
    BBDDelay2Processor();
    ~BBDDelay2Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi()  const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int  getNumPrograms() override;
    int  getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override;

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::atomic<float>* delayMsParam  = nullptr;
    std::atomic<float>* feedbackParam = nullptr;
    std::atomic<float>* mixParam      = nullptr;
    std::atomic<float>* bypassParam   = nullptr;

    double currentSr = 44100.0;

    BBDLine   delayL, delayR;
    Compander compInL, compInR, compOutL, compOutR;

    float fbStateL = 0.0f, fbStateR = 0.0f;
    float fbDcL    = 0.0f, fbDcR    = 0.0f;
    float fbHpCoeff = 0.99f;

    float currentDelaySamples = 6615.0f;
    float delaySmoothCoeff    = 0.001f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedFeedback;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedBypassGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BBDDelay2Processor)
};