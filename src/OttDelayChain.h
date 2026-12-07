#pragma once
#include <juce_dsp/juce_dsp.h>

#include "OttCompressor.h"

/* Note:
    OttDelayChain links one Ott Compressor with one Delay into a single reusable processing unit
        - signal -> OttCompressor -> Delay -> out

    This exists so PluginProcessor can run a user-configurable number of these in series
        - chain 1 -> chain 2 -> chain 3 -> ...

    Values of all parameters are shared every chain instance
        - ottDepth / ottTime / ottUpward / ottDownward / ottLowGain / ottMidGain / ottHighGain / inputGainDb / outputGainDb
        - delayTimeMs / delayFeedback / delayMix
*/

class OttDelayChain {
private:
    juce::dsp::Gain<float> inputGainProcessor, outputGainProcessor;
    OttCompressor ottCompressor;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;

    double currentSampleRate = 48000.0;

    static constexpr double maxDelayTimeSeconds = 4.0;
    static constexpr double delaySmoothingSeconds = 0.02;   // 20 ms glide

    // Delay smoothed values
    juce::SmoothedValue<float> delayTimeSmoothed;
    juce::SmoothedValue<float> feedbackSmoothed;
    juce::SmoothedValue<float> mixSmoothed;

    // Delay Default Parameters
    float delayTime = 350.0f;   // ms
    float feedback = 0.35f;     // 0-1
    float mix = 0.3f;           // 0-1

public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        currentSampleRate = spec.sampleRate;

        // Prepare Gain
        inputGainProcessor.prepare(spec);
        outputGainProcessor.prepare(spec);
        inputGainProcessor.setRampDurationSeconds(0.02);
        outputGainProcessor.setRampDurationSeconds(0.02);
        
        // Prepare OTT compressor
        ottCompressor.prepare(spec);

        // Prepare Delay
        delayLine.setMaximumDelayInSamples((int)(maxDelayTimeSeconds * spec.sampleRate));
        delayLine.prepare(spec);
        delayLine.reset();

        // Set Initial delayTime
        // Start delay smoother at the current delay time without ramping
        delayTimeSmoothed.reset(spec.sampleRate, delaySmoothingSeconds);
        delayTimeSmoothed.setCurrentAndTargetValue((float)(delayTime * 0.001 * currentSampleRate));
        delayLine.setDelay(delayTimeSmoothed.getCurrentValue());

        // Set the initial feedback value
        feedbackSmoothed.reset(spec.sampleRate, delaySmoothingSeconds);
        feedbackSmoothed.setCurrentAndTargetValue(feedback);

        // Set the initial mix value
        mixSmoothed.reset(spec.sampleRate, delaySmoothingSeconds);
        mixSmoothed.setCurrentAndTargetValue(mix);
    }

    void reset() {
        ottCompressor.reset();
        delayLine.reset();

        // Stop delay smoothing and make the current value equal to the target value
        delayTimeSmoothed.setCurrentAndTargetValue(delayTimeSmoothed.getTargetValue());
        feedbackSmoothed.setCurrentAndTargetValue(feedbackSmoothed.getTargetValue());
        mixSmoothed.setCurrentAndTargetValue(mixSmoothed.getTargetValue());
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
        // Set the new target in samples so the smoother moves toward it gradually
        delayTimeSmoothed.setTargetValue((float)(delayTime * 0.001 * currentSampleRate));
    }
    void setFeedback(float newFeedback) {
        feedback = juce::jlimit(0.0f, 0.9f, newFeedback);
        // Set the new target so the smoother moves toward it gradually
        feedbackSmoothed.setTargetValue(feedback);
    }
    void setMix(float newMix) {
        mix = juce::jlimit(0.0f, 1.0f, newMix);
        // Set the new target so the smoother moves toward it gradually
        mixSmoothed.setTargetValue(mix);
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
        for (int sample = 0; sample < (int)numSamples; ++sample) {
            // Get the next smoothed delay time
            delayLine.setDelay(delayTimeSmoothed.getNextValue());

            // Get the next smoothed feedback amount
            float currentFeedback = feedbackSmoothed.getNextValue();

            // Get the next smoothed mix amount
            float currentMix = mixSmoothed.getNextValue();
 
            for (int channel = 0; channel < (int)numChannels; ++channel) {
                auto* channelData = block.getChannelPointer((size_t)channel);

                auto dryInput = channelData[sample];
    
                // Read the sample sitting in the DelayLine private buffer from a set amount of samples ago
                auto delayedSample = delayLine.popSample(channel);
    
                // Write dry + echos into the same DelayLine buffer
                delayLine.pushSample(channel, dryInput + delayedSample * currentFeedback);

                // Blend dry and wet signal by mix amount and write the sample value into the output buffer
                channelData[sample] = dryInput * (1.0f - currentMix) + delayedSample * currentMix;
            }
        }
    }
};
