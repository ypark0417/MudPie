#pragma once

#include "PluginProcessor.h"

//==============================================================================
class AudioPluginAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                              private juce::Slider::Listener {
public:
    explicit AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor&);
    ~AudioPluginAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void sliderValueChanged(juce::Slider *slider) override;
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    AudioPluginAudioProcessor& processorRef;

    //==============================================================================
    // OTT Parameters

    // Compression Macros
    juce::Label ottDepthLabel;
    juce::Slider ottDepthSlider;

    juce::Label ottTimeLabel;
    juce::Slider ottTimeSlider;

    juce::Label ottUpwardLabel;
    juce::Slider ottUpwardSlider;

    juce::Label ottDownwardLabel;
    juce::Slider ottDownwardSlider;

    // L/M/H Gain
    juce::Label ottLowGainLabel;
    juce::Slider ottLowGainSlider;

    juce::Label ottMidGainLabel;
    juce::Slider ottMidGainSlider;

    juce::Label ottHighGainLabel;
    juce::Slider ottHighGainSlider;

    // In/Out Gain
    juce::Label ottInGainLabel;
    juce::Slider ottInGainSlider;

    juce::Label ottOutGainLabel;
    juce::Slider ottOutGainSlider;

    //==============================================================================
    // Delay Parameters

    juce::Label delayTimeLabel;
    juce::Slider delayTimeSlider;

    juce::Label delayFeedbackLabel;
    juce::Slider delayFeedbackSlider;

    juce::Label delayMixLabel;
    juce::Slider delayMixSlider;

    //==============================================================================
    // OttDelayChain Count

    juce::Label numOttDelayChainsLabel;
    juce::Slider numOttDelayChainsSlider;

    //==============================================================================
    // Limiter Parameters

    juce::Label limiterThresholdLabel;
    juce::Slider limiterThresholdSlider;

    juce::Label limiterReleaseLabel;
    juce::Slider limiterReleaseSlider;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessorEditor)
};
