#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    juce::ignoreUnused (processorRef);
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (600, 380);

    //==============================================================================
    // Ott Compressor

    // Depth Label
    ottDepthLabel.setText ("Depth", juce::dontSendNotification);
    ottDepthLabel.setJustificationType (juce::Justification::centred);
    ottDepthLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottDepthLabel.setBounds (20, 8, 50, 18);
    addAndMakeVisible (&ottDepthLabel);
    // Depth Slider
    ottDepthSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottDepthSlider.setRange (0.0, 1.0, 0.01);
    ottDepthSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottDepthSlider.setPopupDisplayEnabled (true, false, this);
    ottDepthSlider.setTextValueSuffix (" depth");
    ottDepthSlider.setValue (processorRef.ottDepth);
    ottDepthSlider.setBounds (20, 30, 50, 50);
    ottDepthSlider.addListener (this);
    addAndMakeVisible (&ottDepthSlider);

    // Time Label
    ottTimeLabel.setText ("Time", juce::dontSendNotification);
    ottTimeLabel.setJustificationType (juce::Justification::centred);
    ottTimeLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottTimeLabel.setBounds (80, 8, 50, 18);
    addAndMakeVisible (&ottTimeLabel);
    // Time Slider
    ottTimeSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottTimeSlider.setRange (0.0, 1.0, 0.01);
    ottTimeSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottTimeSlider.setPopupDisplayEnabled (true, false, this);
    ottTimeSlider.setTextValueSuffix (" time");
    ottTimeSlider.setValue (processorRef.ottTime);
    ottTimeSlider.setBounds (80, 30, 50, 50);
    ottTimeSlider.addListener (this);
    addAndMakeVisible (&ottTimeSlider);

    // Upward Label
    ottUpwardLabel.setText ("Upward", juce::dontSendNotification);
    ottUpwardLabel.setJustificationType (juce::Justification::centred);
    ottUpwardLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottUpwardLabel.setBounds (140, 8, 50, 18);
    addAndMakeVisible (&ottUpwardLabel);
    // Upward Slider
    ottUpwardSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottUpwardSlider.setRange (0.0, 1.0, 0.01);
    ottUpwardSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottUpwardSlider.setPopupDisplayEnabled (true, false, this);
    ottUpwardSlider.setTextValueSuffix (" upward");
    ottUpwardSlider.setValue (processorRef.ottUpward);
    ottUpwardSlider.setBounds (140, 30, 50, 50);
    ottUpwardSlider.addListener (this);
    addAndMakeVisible (&ottUpwardSlider);

    // Downward Label
    ottDownwardLabel.setText ("Downward", juce::dontSendNotification);
    ottDownwardLabel.setJustificationType (juce::Justification::centred);
    ottDownwardLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottDownwardLabel.setBounds (200, 8, 50, 18);
    addAndMakeVisible (&ottDownwardLabel);
    // Downward Slider
    ottDownwardSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottDownwardSlider.setRange (0.0, 1.0, 0.01);
    ottDownwardSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottDownwardSlider.setPopupDisplayEnabled (true, false, this);
    ottDownwardSlider.setTextValueSuffix (" downward");
    ottDownwardSlider.setValue (processorRef.ottDownward);
    ottDownwardSlider.setBounds (200, 30, 50, 50);
    ottDownwardSlider.addListener (this);
    addAndMakeVisible (&ottDownwardSlider);

    // Low Gain Label
    ottLowGainLabel.setText ("Low Gain", juce::dontSendNotification);
    ottLowGainLabel.setJustificationType (juce::Justification::centred);
    ottLowGainLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottLowGainLabel.setBounds (260, 8, 50, 18);
    addAndMakeVisible (&ottLowGainLabel);
    // Low Gain Slider
    ottLowGainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottLowGainSlider.setRange (-24.0, 24.0, 0.1);
    ottLowGainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottLowGainSlider.setPopupDisplayEnabled (true, false, this);
    ottLowGainSlider.setTextValueSuffix (" dB");
    ottLowGainSlider.setValue (processorRef.lowGainDb);
    ottLowGainSlider.setBounds (260, 30, 50, 50);
    ottLowGainSlider.addListener (this);
    addAndMakeVisible (&ottLowGainSlider);

    // Mid Gain Label
    ottMidGainLabel.setText ("Mid Gain", juce::dontSendNotification);
    ottMidGainLabel.setJustificationType (juce::Justification::centred);
    ottMidGainLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottMidGainLabel.setBounds (320, 8, 50, 18);
    addAndMakeVisible (&ottMidGainLabel);
    // Mid Gain Slider
    ottMidGainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottMidGainSlider.setRange (-24.0, 24.0, 0.1);
    ottMidGainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottMidGainSlider.setPopupDisplayEnabled (true, false, this);
    ottMidGainSlider.setTextValueSuffix (" dB");
    ottMidGainSlider.setValue (processorRef.midGainDb);
    ottMidGainSlider.setBounds (320, 30, 50, 50);
    ottMidGainSlider.addListener (this);
    addAndMakeVisible (&ottMidGainSlider);

    // High Gain Label
    ottHighGainLabel.setText ("High Gain", juce::dontSendNotification);
    ottHighGainLabel.setJustificationType (juce::Justification::centred);
    ottHighGainLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottHighGainLabel.setBounds (380, 8, 50, 18);
    addAndMakeVisible (&ottHighGainLabel);
    // High Gain Slider
    ottHighGainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottHighGainSlider.setRange (-24.0, 24.0, 0.1);
    ottHighGainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottHighGainSlider.setPopupDisplayEnabled (true, false, this);
    ottHighGainSlider.setTextValueSuffix (" dB");
    ottHighGainSlider.setValue (processorRef.highGainDb);
    ottHighGainSlider.setBounds (380, 30, 50, 50);
    ottHighGainSlider.addListener (this);
    addAndMakeVisible (&ottHighGainSlider);

    // Input Gain Label
    ottInGainLabel.setText ("In", juce::dontSendNotification);
    ottInGainLabel.setJustificationType (juce::Justification::centred);
    ottInGainLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottInGainLabel.setBounds (440, 8, 50, 18);
    addAndMakeVisible (&ottInGainLabel);
    // Input Gain Slider
    ottInGainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottInGainSlider.setRange (-24.0, 24.0, 0.1);
    ottInGainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottInGainSlider.setPopupDisplayEnabled (true, false, this);
    ottInGainSlider.setTextValueSuffix (" dB");
    ottInGainSlider.setValue (processorRef.inputGainDb);
    ottInGainSlider.setBounds (440, 30, 50, 50);
    ottInGainSlider.addListener (this);
    addAndMakeVisible (&ottInGainSlider);

    // Output Gain Label
    ottOutGainLabel.setText ("Out", juce::dontSendNotification);
    ottOutGainLabel.setJustificationType (juce::Justification::centred);
    ottOutGainLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    ottOutGainLabel.setBounds (500, 8, 50, 18);
    addAndMakeVisible (&ottOutGainLabel);
    // Output Gain Slider
    ottOutGainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ottOutGainSlider.setRange (-24.0, 24.0, 0.1);
    ottOutGainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    ottOutGainSlider.setPopupDisplayEnabled (true, false, this);
    ottOutGainSlider.setTextValueSuffix (" dB");
    ottOutGainSlider.setValue (processorRef.outputGainDb);
    ottOutGainSlider.setBounds (500, 30, 50, 50);
    ottOutGainSlider.addListener (this);
    addAndMakeVisible (&ottOutGainSlider);

    //==============================================================================
    // Feedback Delay (second row)

    // Delay Time Label
    delayTimeLabel.setText ("Delay Time", juce::dontSendNotification);
    delayTimeLabel.setJustificationType (juce::Justification::centred);
    delayTimeLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    delayTimeLabel.setBounds (20, 98, 50, 18);
    addAndMakeVisible (&delayTimeLabel);
    // Delay Time Slider
    delayTimeSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    delayTimeSlider.setRange (0.0, 4000.0, 1.0);
    delayTimeSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    delayTimeSlider.setPopupDisplayEnabled (true, false, this);
    delayTimeSlider.setTextValueSuffix (" ms");
    delayTimeSlider.setValue (processorRef.delayTimeMs);
    delayTimeSlider.setBounds (20, 130, 50, 50);
    delayTimeSlider.addListener (this);
    addAndMakeVisible (&delayTimeSlider);
 
    // Feedback Label
    delayFeedbackLabel.setText ("Feedback", juce::dontSendNotification);
    delayFeedbackLabel.setJustificationType (juce::Justification::centred);
    delayFeedbackLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    delayFeedbackLabel.setBounds (80, 98, 50, 18);
    addAndMakeVisible (&delayFeedbackLabel);
    // Feedback Slider
    delayFeedbackSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    delayFeedbackSlider.setRange (0.0, 0.9, 0.01);
    delayFeedbackSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    delayFeedbackSlider.setPopupDisplayEnabled (true, false, this);
    delayFeedbackSlider.setTextValueSuffix (" feedback");
    delayFeedbackSlider.setValue (processorRef.delayFeedback);
    delayFeedbackSlider.setBounds (80, 130, 50, 50);
    delayFeedbackSlider.addListener (this);
    addAndMakeVisible (&delayFeedbackSlider);
 
    // Mix Label
    delayMixLabel.setText ("Mix", juce::dontSendNotification);
    delayMixLabel.setJustificationType (juce::Justification::centred);
    delayMixLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    delayMixLabel.setBounds (140, 98, 50, 18);
    addAndMakeVisible (&delayMixLabel);
    // Mix Slider
    delayMixSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    delayMixSlider.setRange (0.0, 1.0, 0.01);
    delayMixSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    delayMixSlider.setPopupDisplayEnabled (true, false, this);
    delayMixSlider.setTextValueSuffix (" mix");
    delayMixSlider.setValue (processorRef.delayMix);
    delayMixSlider.setBounds (140, 130, 50, 50);
    delayMixSlider.addListener (this);
    addAndMakeVisible (&delayMixSlider);

    //==============================================================================
    // OttDelayChain (third row)

    // Chain Count Label
    numOttDelayChainsLabel.setText ("Chain", juce::dontSendNotification);
    numOttDelayChainsLabel.setJustificationType (juce::Justification::centred);
    numOttDelayChainsLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    numOttDelayChainsLabel.setBounds (20, 188, 50, 18);
    addAndMakeVisible (&numOttDelayChainsLabel);
    // Chain Count Slider
    numOttDelayChainsSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    numOttDelayChainsSlider.setRange (1.0, (double) AudioPluginAudioProcessor::maxOttDelayChains, 1.0);
    numOttDelayChainsSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    numOttDelayChainsSlider.setPopupDisplayEnabled (true, false, this);
    numOttDelayChainsSlider.setTextValueSuffix (" chains");
    numOttDelayChainsSlider.setValue (processorRef.numOttDelayChains);
    numOttDelayChainsSlider.setBounds (20, 210, 50, 50);
    numOttDelayChainsSlider.addListener (this);
    addAndMakeVisible (&numOttDelayChainsSlider);

    //==============================================================================
    // Limiter (fourth row)

    // Threshold Label
    limiterThresholdLabel.setText ("Threshold", juce::dontSendNotification);
    limiterThresholdLabel.setJustificationType (juce::Justification::centred);
    limiterThresholdLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    limiterThresholdLabel.setBounds (20, 278, 50, 18);
    addAndMakeVisible (&limiterThresholdLabel);
    // Threshold Label
    limiterThresholdSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    limiterThresholdSlider.setRange (-24.0, 0.0, 0.1);
    limiterThresholdSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    limiterThresholdSlider.setPopupDisplayEnabled (true, false, this);
    limiterThresholdSlider.setTextValueSuffix (" dB");
    limiterThresholdSlider.setValue (processorRef.limiterThresholdDb);
    limiterThresholdSlider.setBounds (20, 300, 50, 50);
    limiterThresholdSlider.addListener (this);
    addAndMakeVisible (&limiterThresholdSlider);

    // Release Label
    limiterReleaseLabel.setText ("Release", juce::dontSendNotification);
    limiterReleaseLabel.setJustificationType (juce::Justification::centred);
    limiterReleaseLabel.setFont (juce::Font(juce::FontOptions(12.0f)));
    limiterReleaseLabel.setBounds (80, 278, 50, 18);
    addAndMakeVisible (&limiterReleaseLabel);
    // Release Label
    limiterReleaseSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    limiterReleaseSlider.setRange (1.0, 500.0, 1.0);
    limiterReleaseSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 90, 0);
    limiterReleaseSlider.setPopupDisplayEnabled (true, false, this);
    limiterReleaseSlider.setTextValueSuffix (" ms");
    limiterReleaseSlider.setValue (processorRef.limiterReleaseMs);
    limiterReleaseSlider.setBounds (80, 300, 50, 50);
    limiterReleaseSlider.addListener (this);
    addAndMakeVisible (&limiterReleaseSlider);
}

AudioPluginAudioProcessorEditor::~AudioPluginAudioProcessorEditor() {}

//==============================================================================
void AudioPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    // g.setColour (juce::Colours::white);
    // g.setFont (15.0f);
    // g.drawFittedText ("Hello World!", getLocalBounds(), juce::Justification::centred, 1);
}

void AudioPluginAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
}

void AudioPluginAudioProcessorEditor::sliderValueChanged (juce::Slider *slider)
{
    juce::ignoreUnused(slider);

    // OTT
    processorRef.ottDepth = static_cast<float> (ottDepthSlider.getValue());
    processorRef.ottTime = static_cast<float> (ottTimeSlider.getValue());
    processorRef.ottUpward = static_cast<float> (ottUpwardSlider.getValue());
    processorRef.ottDownward = static_cast<float> (ottDownwardSlider.getValue());

    processorRef.lowGainDb = static_cast<float> (ottLowGainSlider.getValue());
    processorRef.midGainDb = static_cast<float> (ottMidGainSlider.getValue());
    processorRef.highGainDb = static_cast<float> (ottHighGainSlider.getValue());

    processorRef.inputGainDb = static_cast<float> (ottInGainSlider.getValue());
    processorRef.outputGainDb = static_cast<float> (ottOutGainSlider.getValue());

    // Delay
    processorRef.delayTimeMs = static_cast<float> (delayTimeSlider.getValue());
    processorRef.delayFeedback = static_cast<float> (delayFeedbackSlider.getValue());
    processorRef.delayMix = static_cast<float> (delayMixSlider.getValue());

    // OttDelayChain
    processorRef.numOttDelayChains = static_cast<int> (numOttDelayChainsSlider.getValue());

    // Limiter
    processorRef.limiterThresholdDb = static_cast<int> (limiterThresholdSlider.getValue());
    processorRef.limiterReleaseMs = static_cast<int> (limiterReleaseSlider.getValue());
}