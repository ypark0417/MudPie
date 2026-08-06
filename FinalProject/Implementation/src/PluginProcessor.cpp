#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
{
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

//==============================================================================
const juce::String AudioPluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginAudioProcessor::getTailLengthSeconds() const
{
    // The delay's feedback loop means audio keeps ringing out after the input stops. Give it a few seconds so hosts don't cut it off right away.
    return 5.0;
}

int AudioPluginAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AudioPluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
    spec.numChannels = (juce::uint32)getTotalNumOutputChannels();
  
    inputGainProcessor.prepare(spec);
    outputGainProcessor.prepare(spec);
    inputGainProcessor.setRampDurationSeconds(0.02);
    outputGainProcessor.setRampDurationSeconds(0.02);

    // Prepare Limiter (last stage in the chain)
    limiter.prepare(spec);
    limiter.reset();

    // Prepare OttDelayChain
    for (size_t i = 0; i < chains.size(); ++i) {
        OttDelayChain& chain = chains[i];
        
        chain.prepare(spec);
        applyChainParams(chain);
    }
    
    // Set Gain Parameters
    inputGainProcessor.setGainDecibels(inputGainDb);
    outputGainProcessor.setGainDecibels(outputGainDb);

    // Set Limiter Parameters
    limiter.setThreshold(limiterThresholdDb);
    limiter.setRelease(limiterReleaseMs);
}

void AudioPluginAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any spare memory, etc.
    for (size_t i = 0; i < chains.size(); ++i) {
        OttDelayChain& chain = chains[i];

        chain.reset();
    }

    limiter.reset();
}

// Returns numOttDelayChains clamped to 1-maxOttDelayChains
int AudioPluginAudioProcessor::getNumActiveChains() const
{

}

// Copies all of PluginProcessor's current Ott/Delay parameters' values into one chain
void AudioPluginAudioProcessor::applyChainParams(OttDelayChain& chain)
{

}

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clears any output channels that didn't contain input data
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    //==============================================================================
    // Pull the latest slider-set values

    // OTT
    ottCompressor.setDepthAmount(ottDepth);
    ottCompressor.setTimeAmount(ottTime);
    ottCompressor.setUpwardAmount(ottUpward);
    ottCompressor.setDownwardAmount(ottDownward);
    ottCompressor.setBandGainsDb(lowGainDb, midGainDb, highGainDb);
    inputGainProcessor.setGainDecibels(inputGainDb);
    outputGainProcessor.setGainDecibels(outputGainDb);

    // Delay
    setDelayTime(delayTimeMs);
    setFeedback(delayFeedback);
    setMix(delayMix);

    // Limiter
    limiter.setThreshold(limiterThresholdDb);
    limiter.setRelease(limiterReleaseMs);
    
    //==============================================================================
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    // Process OTT Compressor
    inputGainProcessor.process(context);
    ottCompressor.process(context);
    outputGainProcessor.process(context);

    // Process Limiter
    limiter.process(context);
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor (*this);
}

//==============================================================================
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    juce::ignoreUnused(destData);
}

void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    juce::ignoreUnused(data, sizeInBytes);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}
