#pragma once
#include <juce_dsp/juce_dsp.h>

#include "OttCompressor.h"

/* Note:
    OttDelayChain links one Ott Compressor with one Delay into a single reusable processing unit
        - signal -> OttCompressor -> Delay -> out

    This exists so PluginProcessor can run a user-configurable number of these in series
        - chain 1 -> chain 2 -> chain 3 -> ...

    Values of all macro parameters are shared every chain instance
        - ottDepth / ottTime / ottUpward / ottDownward / ottLowGain / ottMidGain / ottHighGain / inputGainDb / outputGainDb
        - delayTimeMs/delayFeedback/delayMix
*/

class OttDelayChain {
private:
    juce::dsp::Gain<float> inputGainProcessor, outputGainProcessor;
    OttCompressor ottCompressor;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;

    static constexpr double maxDelayTimeSeconds = 4.0;

    double currentSampleRate = 48000.0;

    // Default Delay Parameters
    float delayTime = 350.0f;   // ms
    float feedback = 0.35f;     // 0-1
    float mix = 0.3f;           // 0-1

public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        currentSampleRate = spec.sampleRate;

        // Prepare OTT compressor
        ottCompressor.prepare(spec);

        // Prepare Delay
        delayLine.setMaximumDelayInSamples((int)(maxDelayTimeSeconds * spec.sampleRate));
        delayLine.prepare(spec);
        delayLine.reset();

        // Set delay parameters
        setDelayTime(delayTime);   // re-applies the current delayTime in samples
    }

    void reset() {
        ottCompressor.reset();
        delayLine.reset();
    }

    // Gain setters
    void setInputGainDb(float gainDb) { inputGainProcessor.setGainDecibels(gainDb); }
    void setOutputGainDb(float gainDb) { outputGainProcessor.setGainDecibels(gainDb); }

    // OTT Pass-through Setters
    void setDepthAmount(float depth) { ottCompressor.setDepthAmount(depth); }
    void setTimeAmount(float timeAmount) { ottCompressor.setTimeAmount(timeAmount); }
    void setUpwardAmount(float upAmount) { ottCompressor.setUpwardAmount(upAmount); }
    void setDownwardAmount(float downAmount) { ottCompressor.setDownwardAmount(downAmount); }
    void setBandGainsDb(float lowGain, float midGain, float highGain) { ottCompressor.setBandGainsDb(lowGain, midGain, highGain); }

    // Delay setters
    void setDelayTime(float newDelayTime)  {
        // Convert maximum delay time to ms
        float maxDelayMs = (float)(maxDelayTimeSeconds * 1000.0);
        // Set clamping range
        delayTime = juce::jlimit(0.0f, maxDelayMs, newDelayTime);
        // Convert delayTime to samples
        delayLine.setDelay((float)(delayTime * 0.001 * currentSampleRate));
    }
    void setFeedback(float newFeedback) {
        feedback = juce::jlimit(0.0f, 0.9f, newFeedback);
    }
    void setMix(float newMix) {
        mix = juce::jlimit(0.0f, 1.0f, newMix);
    }

    // Process OTT -> Delay
    // DelayLine itself only stores/retrieves samples, so feedback and wet/dry mix are coded by hand
    template <typename ProcessContext>
    void process(const ProcessContext& context) {
        // Process OTT Compressor
        inputGainProcessor.process(context);
        ottCompressor.process(context);
        outputGainProcessor.process(context);

        auto& block = context.getOutputBlock();
        auto numChannels = block.getNumChannels();
        auto numSamples  = block.getNumSamples();
    
        // Process Delay
        for (int channel = 0; channel < (int)numChannels; ++channel) {
            auto* channelData = block.getChannelPointer((size_t)channel);
    
            for (int sample = 0; sample < (int)numSamples; ++sample) {
                auto dryInput = channelData[sample];
    
                // Read the sample sitting in the DelayLine private buffer from a set amount of samples ago
                auto delayedSample = delayLine.popSample(channel);
    
                // Write dry + echos into the same DelayLine buffer
                delayLine.pushSample(channel, dryInput + delayedSample * feedback);

                // Blend dry and wet signal by mix amount and write the sample value into the output buffer
                channelData[sample] = dryInput * (1.0f - mix) + delayedSample * mix;
            }
        }
    }
};