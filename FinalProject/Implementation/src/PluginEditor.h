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

    // OTT Parameters
    // Compression Macros
    juce::Slider ottDepthSlider;
    juce::Slider ottTimeSlider;
    juce::Slider ottUpwardSlider;
    juce::Slider ottDownwardSlider;
    // L/M/H Gain
    juce::Slider ottLowGainSlider;
    juce::Slider ottMidGainSlider;
    juce::Slider ottHighGainSlider;
    // In/Out Gain
    juce::Slider ottInGainSlider;
    juce::Slider ottOutGainSlider;

    // Delay Parameters
    juce::Slider delayTimeSlider;
    juce::Slider delayFeedbackSlider;
    juce::Slider delayMixSlider;

    // OttDelayChain Count
    juce::Slider numOttDelayChainsSlider;

    // Limiter Parameters

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessorEditor)
};
