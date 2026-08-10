#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

/* Note:
    Applies simultaneous upward and downward compression around a single threshold:
        - content above the threshold gets pulled down
        - content below the threshold gets pulled up

    I have based my parameters on a real OTT compressor developed by Xfer Records:
        `timeAmount` is a macro knob that derives both the attack time and the release time at once
            - 0 = fast
            - 1 = slow

        `depthAmount` is a macro mix knob that blends between no processing and the full up+down gain change
            - 0 = bypassed
            - 1 = full up+down compression
 
        `downRatio` / `upRatio` control how hard downward/upward compression pulls toward the threshold
            - set in this class with literal ratio units, not as 0-1 macros
                - 1 = no effect, higher = more aggressive
            - the actual 0-1 upward/downward compression ratio knobs the user turns live one level up in `OttCompressor`

        `threshold` is in dB
            - content above it gets pulled down, content below it gets pulled up
            - not a macro or parameter; fixed internal default, shared by every band

    The envelope follower is `juce::dsp::BallisticsFilter` rather than a hand written one-pole smoother
    This keeps this class down to just the gain math that is specific to OTT (the up+down formula below)
*/

class UpDownBandCompressor {
private:
    // Envelope follower
    juce::dsp::BallisticsFilter<float> ballistics;
 
    // Internal defaults
    float threshold = -24.0f;   // dB; this does not need smoothing because it is fixed
    // Smoothed values
    juce::SmoothedValue<float> upRatioSmoothed { 3.0f };    // literal ratio unit
    juce::SmoothedValue<float> downRatioSmoothed { 6.0f };  // literal ratio unit
    juce::SmoothedValue<float> depthSmoothed { 0.5f };      // mix percentage

    // Linear Threshold
    float thresholdLinear = juce::Decibels::decibelsToGain(threshold);

    // Envelope floor to prevent divide by zero
    static constexpr float envelopeFloor = 0.00001f;     // -100 dB

    // Smoothing time
    static constexpr double ottSmoothingSeconds = 0.02;     // 20 ms glide

public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        ballistics.prepare(spec);
        ballistics.setLevelCalculationType(juce::dsp::BallisticsFilter<float>::LevelCalculationType::peak);

        depthSmoothed.reset(spec.sampleRate, ottSmoothingSeconds);
        downRatioSmoothed.reset(spec.sampleRate, ottSmoothingSeconds);
        upRatioSmoothed.reset(spec.sampleRate, ottSmoothingSeconds);

        reset();
    }

    void reset() { ballistics.reset(); }
 
    // timeAmount: 0 = fast envelope, 1 = slow envelope
    void setTimeAmount(float timeAmount) {
        // Verification: clamp to 0-1 macro range
        timeAmount = juce::jlimit(0.0f, 1.0f, timeAmount);
        // Map 0-1 to real attack/release times in ms
        ballistics.setAttackTime(juce::jmap(timeAmount, 1.0f,  30.0f));     // 1-30 ms
        ballistics.setReleaseTime(juce::jmap(timeAmount, 40.0f, 250.0f));   // 40-250 ms
    }
 
    // depth: 0 = bypassed, 1 = full up+down compression.
    void setDepthAmount(float depth) {
        // Verification: clamp to 0-1 macro range
        depthSmoothed = juce::jlimit(0.0f, 1.0f, depth);
    }

    // upRatio: 1 = minimum
    void setUpwardRatio(float ratio) {
        // Verification: ratio ≥ 1
        upRatioSmoothed = juce::jmax(1.0f, ratio);
    }

    // downRatio: 1 = minimum
    void setDownwardRatio(float ratio) {
        // Verification: ratio ≥ 1
        downRatioSmoothed = juce::jmax(1.0f, ratio);
    }

    // Linear threshold computed only here, not per sample
    void setLinearThreshold(float thresh) {
        threshold = thresh;
        thresholdLinear = juce::Decibels::decibelsToGain(threshold);
    }

    // process(): runs the up/down compression formula on every sample of the given audio block
    template <typename ProcessContext>
    void process(const ProcessContext& context) {
        const auto& inputBlock = context.getInputBlock();
        auto& outputBlock = context.getOutputBlock();
 
        auto numChannels = outputBlock.getNumChannels();
        auto numSamples  = outputBlock.getNumSamples();
 
        if (context.isBypassed) {
            if (context.usesSeparateInputAndOutputBlocks())
                outputBlock.copyFrom(inputBlock);
            return;
        }

        // Core loop
        for (size_t sample = 0; sample < numSamples; ++sample) {
            float currentDepth = depthSmoothed.getNextValue();
            float currentDownRatio = downRatioSmoothed.getNextValue();
            float currentUpRatio = upRatioSmoothed.getNextValue();

            for (size_t channel = 0; channel < numChannels; ++channel) {
                const auto* in = inputBlock.getChannelPointer(channel);
                auto* out = outputBlock.getChannelPointer(channel);

                float inputSample = in[sample];

                // Detect linear envelope level
                // BallisticsFilter does the rectify + attack/release smoothing
                float envelopeLinear = ballistics.processSample((int)channel, inputSample);
                // Avoid divide by zero
                float safeEnvelope = juce::jmax(envelopeLinear, envelopeFloor);

                // Compute up/down gain compared to threshold directly in linear domain
                // ratio and depth scaling folded into a single exponent so the whold gain computation is just one pow()
                float gainLinear = std::pow(
                    thresholdLinear / safeEnvelope, (safeEnvelope > thresholdLinear
                                                        ? (1.0f - 1.0f / currentDownRatio)
                                                        : (1.0f - 1.0f / currentUpRatio))
                    * currentDepth
                );

                // Apply gain
                out[sample] = inputSample * gainLinear;
            }
        }
    }
};
