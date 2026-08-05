#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "OttCompressor.h"

//==============================================================================
class AudioPluginAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    AudioPluginAudioProcessor();
    ~AudioPluginAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Parameters
    // OTT
    float ottDepth = 0.5f;      // 0 = bypassed, 1 = full up+down compression
    float ottTime = 0.3f;       // 0 = fast envelope, 1 = slow envelope (for both attack/release)
    float ottUpward = 0.0f;     // 0 = no upward compression, 1 = strong
    float ottDownward = 0.5f;   // 0 = no downward compression, 1 = strong
    float lowGainDb = 0.0f;     // dB
    float midGainDb = 0.0f;     // dB
    float highGainDb = 0.0f;    // dB
    float inputGainDb = 0.0f;   // dB
    float outputGainDb = 0.0f;  // dB

    // Delay
    float delayTimeMs = 350.0f;     // ms; clamped in setDelayTime()
    float delayFeedback = 0.35f;    // 0-1; clamped in setFeedback()
    float delayMix = 0.3f;          // 0-1; clamped in setMix()

    // Limiter
    float limiterThresholdDb = -0.5f; // dB; ceiling
    float limiterReleaseMs = 50.0f;   // ms; release of the limiter's gain reduction
    
private:
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessor)
 
    //==============================================================================
    // Adding OTT compressor
    OttCompressor ottCompressor;
    juce::dsp::Gain<float> inputGainProcessor, outputGainProcessor;

    //==============================================================================
    // Delay parameters: defaults to this until setters are called
    float delayTime = 350.0f;   // ms
    float feedback = 0.35f;     // percentage (each repeat is 35% as loud as the one before it.)
    float mix = 0.3f;           // percentage
    double currentSampleRate = 48000.0;  // Hz

    // sec; capacity in samples is set in prepareToPlay(), once the real sample rate is known
    // reapplied every prepareToPlay() so the ceiling stays 4 seconds regardless of sample rate
    static constexpr double maxDelayTimeSeconds = 4.0; 

    // Adding delay as a member
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;

    // Delay setters
    void setDelayTime(float newDelayTime);
    void setFeedback(float newFeedback);
    void setMix(float newMix);

    //==============================================================================
    // Adding Limiter
    juce::dsp::Limiter<float> limiter;
};
