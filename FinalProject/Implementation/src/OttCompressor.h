#pragma once
#include <juce_dsp/juce_dsp.h>

#include "UpDownBandCompressor.h"

/* Note:
    "Over The Top" compressor:
        1. Splits the incoming signal into three bands (low/mid/high) using Linkwitz-Riley crossovers
        2. Runs each band through an UpDownBandCompressor
        3. Sums the bands back together through per-band gains

    depthAmount, timeAmount, upwardAmount, downwardAmount are macro controls forwarded to all three bands at once
        - `upwardAmount` / `downwardAmount` are 0-1 knobs, mapped internally to compression ratios in the range 1-upward/downwardRatioMax
            - 0 = no effect, 1 = maximum ratio
        - This matches Xfer's OTT, whose only parameters are:
            - Depth, Time, In Gain, Out Gain, Low/Mid/High Gain, and global Upward/Downward Amount
 
    Crossover frequencies are intentionally not exposed as parameters here, to mirror that same 9-parameter set
        - They are fixed via `lowMidCrossover` / `midHighCrossover`
*/

class OttCompressor {
private:
    juce::dsp::LinkwitzRileyFilter<float> lowMidLP, lowMidHP, midHighLP, midHighHP;
    UpDownBandCompressor lowBand, midBand, highBand;
 
    juce::AudioBuffer<float> lowBuffer, midBuffer, highBuffer;
 
    juce::SmoothedValue<float> lowGainSmoothed { 1.0f };    // Starting gain = 1.0 (no change)
    juce::SmoothedValue<float> midGainSmoothed { 1.0f };
    juce::SmoothedValue<float> highGainSmoothed { 1.0f };
 
    // Filter crossovers
    float lowMidCrossover = 200.0f;     // 200 Hz
    float midHighCrossover = 2000.0f;   // 2k Hz
 
    // Max ratio for the two macro compression amounts
    static constexpr float upwardRatioMax = 10.0f;
    static constexpr float downwardRatioMax = 10.0f;

public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        juce::dsp::LinkwitzRileyFilter<float>* filters[] = { &lowMidLP, &lowMidHP, &midHighLP, &midHighHP };

        for (int i = 0; i < 4; ++i) {
            juce::dsp::LinkwitzRileyFilter<float>* filter = filters[i];
            filter->prepare (spec);
        }
 
        lowMidLP.setType(juce::dsp::LinkwitzRileyFilter<float>::Type::lowpass);
        lowMidHP.setType(juce::dsp::LinkwitzRileyFilter<float>::Type::highpass);
        midHighLP.setType(juce::dsp::LinkwitzRileyFilter<float>::Type::lowpass);
        midHighHP.setType(juce::dsp::LinkwitzRileyFilter<float>::Type::highpass);
 
        lowBand.prepare(spec);
        midBand.prepare(spec);
        highBand.prepare(spec);
 
        lowBuffer.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
        midBuffer.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
        highBuffer.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
 
        lowGainSmoothed.reset(spec.sampleRate, 0.02);   // ramp length = 20ms
        midGainSmoothed.reset(spec.sampleRate, 0.02);
        highGainSmoothed.reset(spec.sampleRate, 0.02);
 
        setCrossovers(lowMidCrossover, midHighCrossover);

        reset();
    }
 
    void reset() {
        juce::dsp::LinkwitzRileyFilter<float>* filters[] = { &lowMidLP, &lowMidHP, &midHighLP, &midHighHP };

        for (int i = 0; i < 4; ++i){
            juce::dsp::LinkwitzRileyFilter<float>* filter = filters[i];
            filter->reset();
        }
 
        lowBand.reset();
        midBand.reset();
        highBand.reset();
    }
 
    void setCrossovers(float lowMidFreq, float midHighFreq) {
        lowMidCrossover  = lowMidFreq;
        midHighCrossover = juce::jmax(midHighFreq, lowMidFreq + 20.0f);
 
        lowMidLP.setCutoffFrequency(lowMidCrossover);
        lowMidHP.setCutoffFrequency(lowMidCrossover);
        midHighLP.setCutoffFrequency(midHighCrossover);
        midHighHP.setCutoffFrequency(midHighCrossover);
    }
 
    // 0 = bypassed, 1 = full up+down compression, forwarded to all 3 bands
    void setDepthAmount(float depth) {
        UpDownBandCompressor* bands[] = { &lowBand, &midBand, &highBand };

        for (int i = 0; i < 3; ++i) {
            UpDownBandCompressor* band = bands[i];
            band->setDepthAmount(depth);
        }      
    }
 
    // 0 = fast envelope, 1 = slow envelope, forwarded to all 3 bands
    void setTimeAmount(float timeAmount) {
        UpDownBandCompressor* bands[] = { &lowBand, &midBand, &highBand };

        for (int i = 0; i < 3; ++i) {
            UpDownBandCompressor* band = bands[i];
            band->setTimeAmount(timeAmount);
        }
    }
 
    // 0 = no upward compression, 1 = strong upward compression, forwarded to all 3 bands
    void setUpwardAmount(float upAmount) {
        float ratio = juce::jmap(
            // Verification: setting value between 0-1
            juce::jlimit(0.0f, 1.0f, upAmount),
            // Map that 0-1 value to the literal ratio range 1-max
            1.0f, upwardRatioMax);

        UpDownBandCompressor* bands[] = { &lowBand, &midBand, &highBand };

        for (int i = 0; i < 3; ++i) {
            UpDownBandCompressor* band = bands[i];
            band->setUpwardRatio(ratio);
        }
    }
 
    // 0 = no downward compression, 1 = strong downward compression, forwarded to all 3 bands
    void setDownwardAmount(float downAmount) {
        float ratio = juce::jmap(
            // Verification: setting value between 0-1
            juce::jlimit(0.0f, 1.0f, downAmount),
            // Map that 0-1 value to the literal ratio range 1-max
            1.0f, downwardRatioMax);

        UpDownBandCompressor* bands[] = { &lowBand, &midBand, &highBand };

        for (int i = 0; i < 3; ++i) {
            UpDownBandCompressor* band = bands[i];
            band->setDownwardRatio(ratio);
        }
    }
 
    // Convert dB to linear gain
    void setBandGainsDb(float lowGain, float midGain, float highGain) {
        lowGainSmoothed.setTargetValue(juce::Decibels::decibelsToGain(lowGain));
        midGainSmoothed.setTargetValue(juce::Decibels::decibelsToGain(midGain));
        highGainSmoothed.setTargetValue(juce::Decibels::decibelsToGain(highGain));
    }
 
    // process(): splits the block into 3 bands, runs each through up/down compression, then sums them back together with smoothed per-band gain
    template <typename ProcessContext>
    void process(const ProcessContext& processContext) {
        auto& block = processContext.getOutputBlock();
 
        if (processContext.isBypassed) { return; }
 
        auto numChannels = block.getNumChannels();
        auto numSamples = block.getNumSamples();
 
        auto lowBlock = juce::dsp::AudioBlock<float> (lowBuffer).getSubBlock(0, numSamples);
        auto midBlock = juce::dsp::AudioBlock<float> (midBuffer).getSubBlock(0, numSamples);
        auto highBlock = juce::dsp::AudioBlock<float> (highBuffer).getSubBlock(0, numSamples);

        // Split into 3 bands (low, then mid/high from the remainder)        
        lowBlock.copyFrom(block);
        midBlock.copyFrom(block);
        {   // low band 
            juce::dsp::ProcessContextReplacing<float> cntxt(lowBlock);
            lowMidLP.process(cntxt);
        }
        {   // mid+high combined, for now
            juce::dsp::ProcessContextReplacing<float> cntxt(midBlock);
            lowMidHP.process(cntxt);
        }
        highBlock.copyFrom(midBlock);
        {   // mid band only
            juce::dsp::ProcessContextReplacing<float> cntxt(midBlock);
            midHighLP.process(cntxt);
        }
        {   // high band only
            juce::dsp::ProcessContextReplacing<float> cntxt(highBlock);
            midHighHP.process(cntxt);
        }
 
        // Per-band up/down compression
        {
            juce::dsp::ProcessContextReplacing<float> cntxt(lowBlock);
            lowBand.process(cntxt);
        }
        {
            juce::dsp::ProcessContextReplacing<float> cntxt(midBlock);
            midBand.process(cntxt);
        }
        {
            juce::dsp::ProcessContextReplacing<float> cntxt(highBlock);
            highBand.process(cntxt);
        }
 
        // Recombine with per-band gain smoothed to avoid zipper noise
        for (size_t sample = 0; sample < numSamples; ++sample) {
            float lowGain = lowGainSmoothed.getNextValue();
            float midGain = midGainSmoothed.getNextValue();
            float highGain = highGainSmoothed.getNextValue();
 
            for (size_t channel = 0; channel < numChannels; ++channel) {
                auto* outPtr = block.getChannelPointer(channel);
                auto* lowPtr = lowBlock.getChannelPointer(channel);
                auto* midPtr = midBlock.getChannelPointer(channel);
                auto* highPtr = highBlock.getChannelPointer(channel);
 
                outPtr[sample] = lowPtr[sample] * lowGain + midPtr[sample] * midGain + highPtr[sample] * highGain;
            }
        }
    }
};
