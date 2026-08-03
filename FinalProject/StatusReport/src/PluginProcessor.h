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

private:
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessor)

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateOttParametersFromApvts();
 
    // Adding OTT compressor
    OttCompressor ottCompressor;
    juce::dsp::Gain<float> inputGainProcessor, outputGainProcessor; 

    // Adding the delay as a member
    // DelayLine only stores/retrieves samples; feedback and wet/dry mix are handled manually in processBlock()
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 192000 }; // max delay capacity in samples just for testing (96kHz * 2sec)
 
    // Delay parameters (hardcoded for now, just to hear it working)
    float delayTime = 350.0f;   // ms
    float feedback = 0.35f;     // percentage (each repeat is 35% as loud as the one before it.)
    float mix = 0.3f;           // percentage
    double currentSampleRate = 44100.0;  // Hz

};
