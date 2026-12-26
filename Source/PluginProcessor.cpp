/*
  ==============================================================================

    BBD Delay 2 | PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// BBDLine
//==============================================================================
void BBDLine::prepare (double sampleRate, int maxDelaySamples)
{
    sr = sampleRate;

    bufferSize = juce::nextPowerOfTwo (maxDelaySamples + 8);
    buffer.assign ((size_t) bufferSize, 0.0f);
    writePos = 0;

    // ~30 Hz DC blocker inside BBD stage for asymmetrical MOSFET bias
    dcCoeff = std::exp (-juce::MathConstants<float>::twoPi * 30.0f / (float) sr);

    juce::dsp::ProcessSpec spec { sr, 1, 1 };
    preLpf1.prepare  (spec); preLpf2.prepare  (spec);
    postLpf1.prepare (spec); postLpf2.prepare (spec);

    preLpf1.setType  (juce::dsp::StateVariableTPTFilterType::lowpass);
    preLpf2.setType  (juce::dsp::StateVariableTPTFilterType::lowpass);
    postLpf1.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    postLpf2.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

    // 4th-order Sallen-Key / Butterworth Q staging to avoid passband droop
    preLpf1.setResonance  (0.54f);
    preLpf2.setResonance  (0.95f);
    postLpf1.setResonance (0.54f);
    postLpf2.setResonance (0.95f);

    reset();
}

void BBDLine::reset()
{
    std::fill (buffer.begin(), buffer.end(), 0.0f);
    writePos    = 0;
    lastClockHz = -1.0f;
    dcState     = 0.0f;
    preLpf1.reset();  preLpf2.reset();
    postLpf1.reset(); postLpf2.reset();
}

float BBDLine::process (float input, float delaySamples, float clockHz)
{
    // Update filter cutoffs only when the BBD clock frequency changes noticeably
    if (std::abs (clockHz - lastClockHz) > 0.5f)
    {
        lastClockHz = clockHz;

        bbdRate = juce::jlimit (500.0, sr * 0.48, (double) clockHz * 0.5);

        // Boss DM-2 uses fixed ~3.2 kHz Sallen-Key anti-aliasing & reconstruction filters,
        // combined with BBD charge-transfer roll-off at lower clock frequencies (200-300 ms).
        const float maxCut  = (float) (sr * 0.45);
        const float preCut  = juce::jlimit (1500.0f, juce::jmin (3400.0f, maxCut), (float) bbdRate * 0.85f);
        const float postCut = juce::jlimit (1300.0f, juce::jmin (3100.0f, maxCut), (float) bbdRate * 0.75f);

        preLpf1.setCutoffFrequency  (preCut);
        preLpf2.setCutoffFrequency  (preCut);
        postLpf1.setCutoffFrequency (postCut);
        postLpf2.setCutoffFrequency (postCut);
    }

    // 1. Pre-LPF (Anti-Aliasing before BBD input)
    float in = preLpf1.processSample (0, input);
    in       = preLpf2.processSample (0, in);

    // 2. BBD internal headroom & subtle asymmetrical MOSFET bucket saturation
    //    (sits inside the compander loop between 2:1 compressor and 1:2 expander)
    const float shaped = std::tanh (in + 0.08f * in * in);
    const float bbdIn  = shaped - dcState;
    dcState = shaped - bbdIn * dcCoeff;

    // 3. Write to circular delay buffer
    const int mask = bufferSize - 1;
    buffer[(size_t) writePos] = bbdIn;

    // 4. Read with 4-point cubic Hermite interpolation (smooth pitch glides, no linear HF loss)
    double readPos = (double) writePos - (double) delaySamples;
    while (readPos < 0.0)                  readPos += (double) bufferSize;
    while (readPos >= (double) bufferSize) readPos -= (double) bufferSize;

    const int   i1 = (int) readPos;
    const float f  = (float) (readPos - (double) i1);

    const int i0 = (i1 - 1) & mask;
    const int i2 = (i1 + 1) & mask;
    const int i3 = (i1 + 2) & mask;

    const float y0 = buffer[(size_t) i0];
    const float y1 = buffer[(size_t) i1];
    const float y2 = buffer[(size_t) i2];
    const float y3 = buffer[(size_t) i3];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    float out = ((c3 * f + c2) * f + c1) * f + c0;

    writePos = (writePos + 1) & mask;

    // 5. Post-LPF (Reconstruction filter after BBD output)
    out = postLpf1.processSample (0, out);
    out = postLpf2.processSample (0, out);

    return out;
}

//==============================================================================
// Compander (NE570 / SA571 style syllabic compander)
//==============================================================================
void Compander::prepare (double sampleRate)
{
    sr  = sampleRate;
    env = 0.0f;
    // NE570 rectifier time constants in Boss DM-2 (~7 ms attack, ~65 ms release)
    atk = std::exp (-1.0f / (float) (0.007 * sr));
    rel = std::exp (-1.0f / (float) (0.065 * sr));
}

void Compander::reset()
{
    env = 0.0f;
}

float Compander::process (float x, float ratio)
{
    const float a     = std::abs (x);
    const float coeff = (a > env ? atk : rel);

    env = coeff * env + (1.0f - coeff) * a;

    // Reference level (-10 dBFS ≈ 0.316) where compressor and expander have unity gain (0 dB)
    constexpr float refLevel = 0.316227766f;
    const float normEnv = (env + 1e-6f) / refLevel;

    // ratio = 2.0f -> 2:1 Compressor (gain = normEnv^-0.5)
    // ratio = 0.5f -> 1:2 Expander   (gain = normEnv^+1.0)
    float gain = 1.0f;
    if (ratio > 1.0f)
        gain = juce::jlimit (0.15f, 8.0f, 1.0f / std::sqrt (normEnv));
    else if (ratio < 1.0f)
        gain = juce::jlimit (0.02f, 4.0f, normEnv);

    return x * gain;
}

//==============================================================================
// Processor
//==============================================================================
BBDDelay2Processor::BBDDelay2Processor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    delayMsParam  = apvts.getRawParameterValue ("delayMs");
    feedbackParam = apvts.getRawParameterValue ("feedback");
    mixParam      = apvts.getRawParameterValue ("mix");
    bypassParam   = apvts.getRawParameterValue ("bypass");
}

BBDDelay2Processor::~BBDDelay2Processor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
BBDDelay2Processor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "delayMs", "Repeat Rate",
        juce::NormalisableRange<float> (20.0f, 300.0f, 0.1f), 150.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "feedback", "Echo",
        juce::NormalisableRange<float> (1.0f, 12.0f, 0.1f), 4.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Intensity",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 5.0f));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        "bypass", "Bypass", false));

    return layout;
}

juce::AudioProcessorParameter* BBDDelay2Processor::getBypassParameter() const
{
    return apvts.getParameter ("bypass");
}

void BBDDelay2Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSr = sampleRate;

    const int maxDelay = (int) (sampleRate * 0.4) + 8;
    delayL.prepare (sampleRate, maxDelay);
    delayR.prepare (sampleRate, maxDelay);

    compInL.prepare  (sampleRate);
    compInR.prepare  (sampleRate);
    compOutL.prepare (sampleRate);
    compOutR.prepare (sampleRate);

    fbStateL = fbStateR = 0.0f;
    fbDcL    = fbDcR    = 0.0f;

    // ~90 Hz high-pass in feedback path (prevents low-end buildup / mud on repeats)
    fbHpCoeff = std::exp (-juce::MathConstants<float>::twoPi * 90.0f / (float) sampleRate);

    // 1-pole RC smoothing (~35 ms time constant) for analog BBD clock pitch-glide
    delaySmoothCoeff = 1.0f - std::exp (-1.0f / (float) (0.035 * sampleRate));

    smoothedFeedback.reset   (sampleRate, 0.015);
    smoothedMix.reset        (sampleRate, 0.015);
    smoothedBypassGain.reset (sampleRate, 0.010);

    currentDelaySamples = juce::jlimit (1.0f,
                                        (float) (currentSr * 0.38),
                                        delayMsParam->load() * 0.001f * (float) currentSr);
    const float normEcho = juce::jlimit (0.0f, 1.0f, (feedbackParam->load() - 1.0f) / 11.0f);
    const float initFb   = normEcho * 1.12f;

    smoothedFeedback.setCurrentAndTargetValue   (initFb);
    smoothedMix.setCurrentAndTargetValue        (mixParam->load() * 0.1f);
    smoothedBypassGain.setCurrentAndTargetValue (bypassParam->load() > 0.5f ? 0.0f : 1.0f);
}

void BBDDelay2Processor::releaseResources() {}

bool BBDDelay2Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BBDDelay2Processor::processBlock (juce::AudioBuffer<float>& buffer,
                                      juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    const float delayMs = delayMsParam->load();
    const float repeats = feedbackParam->load();
    const float mix     = mixParam->load() * 0.1f;
    const bool  bypass  = bypassParam->load() > 0.5f;

    // Map Echo (1.0 .. 12.0) to 0.0 (single slapback) .. 1.12 (DM-2 self-oscillation)
    const float normEcho       = juce::jlimit (0.0f, 1.0f, (repeats - 1.0f) / 11.0f);
    const float targetFeedback = normEcho * 1.12f;

    const float targetDelaySamples = juce::jlimit (1.0f,
                                                   (float) (currentSr * 0.38),
                                                   delayMs * 0.001f * (float) currentSr);

    smoothedFeedback.setTargetValue   (targetFeedback);
    smoothedMix.setTargetValue        (mix);
    smoothedBypassGain.setTargetValue (bypass ? 0.0f : 1.0f);

    auto* inL  = buffer.getReadPointer  (0);
    auto* inR  = buffer.getReadPointer  (1);
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getWritePointer (1);

    const float invSr = 1.0f / (float) currentSr;

    for (int n = 0; n < numSamples; ++n)
    {
        currentDelaySamples += delaySmoothCoeff * (targetDelaySamples - currentDelaySamples);
        const float curDelaySamples = currentDelaySamples;
        const float curFeedback     = smoothedFeedback.getNextValue();
        const float curMix          = smoothedMix.getNextValue();
        const float activeGain      = smoothedBypassGain.getNextValue();

        // DM-2: 4096 stages (MN3005), f_clock = N / (2 * t_delay)
        const float clockHz = juce::jlimit (5000.0f, 200000.0f,
                                            4096.0f / (2.0f * curDelaySamples * invSr));

        const float dryL = inL[n];
        const float dryR = inR[n];

        // ~90 Hz high-pass filter in feedback path (coupling capacitors)
        const float hpL = fbStateL - fbDcL;
        fbDcL = fbStateL - hpL * fbHpCoeff;
        const float hpR = fbStateR - fbDcR;
        fbDcR = fbStateR - hpR * fbHpCoeff;

        // Input + Feedback -> NE570 Compander Send (2:1 Compressor)
        const float xL = compInL.process (dryL * activeGain + hpL * curFeedback, 2.0f);
        const float xR = compInR.process (dryR * activeGain + hpR * curFeedback, 2.0f);

        // MN3005 BBD Line (Pre-LPF -> BBD Saturation -> Delay -> Post-LPF)
        const float dL = delayL.process (xL, curDelaySamples, clockHz);
        const float dR = delayR.process (xR, curDelaySamples, clockHz);

        // NE570 Compander Return (1:2 Expander)
        const float yL = compOutL.process (dL, 0.5f);
        const float yR = compOutR.process (dR, 0.5f);

        // Soft op-amp rail limit in feedback loop
        fbStateL = 1.5f * std::tanh (yL * 0.6667f);
        fbStateR = 1.5f * std::tanh (yR * 0.6667f);

        outL[n] = dryL + yL * (curMix * activeGain);
        outR[n] = dryR + yR * (curMix * activeGain);
    }
}

juce::AudioProcessorEditor* BBDDelay2Processor::createEditor()
{
    return new BBDDelay2Editor (*this);
}

bool BBDDelay2Processor::hasEditor() const { return true; }

const juce::String BBDDelay2Processor::getName() const { return "BBD Delay 2 Delay"; }
bool   BBDDelay2Processor::acceptsMidi()  const { return false; }
bool   BBDDelay2Processor::producesMidi() const { return false; }
bool   BBDDelay2Processor::isMidiEffect() const { return false; }
double BBDDelay2Processor::getTailLengthSeconds() const { return 1.0; }

int  BBDDelay2Processor::getNumPrograms()                    { return 1; }
int  BBDDelay2Processor::getCurrentProgram()                 { return 0; }
void BBDDelay2Processor::setCurrentProgram (int)             {}
const juce::String BBDDelay2Processor::getProgramName (int)  { return "Default"; }
void BBDDelay2Processor::changeProgramName (int, const juce::String&) {}

void BBDDelay2Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void BBDDelay2Processor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BBDDelay2Processor();
}