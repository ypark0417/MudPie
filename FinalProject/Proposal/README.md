# Final Project Proposal

## Project Overview

### Title: Mud Pie Effect

### Summary:
The Mud Pie Effect is an effect chain of an Over The Top (OTT) compressor and a delay, plus a limiter at the end. The OTT -> delay chain is multipliable in quantity through a simple user input. A limiter at the end ensures the signal does not clip since this chain can easily turn into a loud signal.

### Detailed Description:
I enjoy creating "mud pies" by stacking multiple OTT and delay effect chains for creative sound design. The process usually looks like this: (1) insert a MIDI note to generate a simple waveform from a synthesizer VST, (2) create multiple chains of (OTT + Delay) × n, (3) insert a limiter at the end, (4) adjust the parameters through live auditioning, (5) record the processed audio, and (6) sample the result using Simpler. Since this workflow requires creating and managing many individual plugin instances, it quickly becomes tedious and difficult to navigate. I wanted to simplify this process by creating a single plugin that handles the entire effect chain in one place. 

The Mud Pie Effect is a real-time audio plugin consisting of an OTT compressor, a delay, and a limiter. Users can multiply the OTT -> Delay chain through a parameter to create as many stages as desired while the limiter prevents clipping at the end of the chain. The plugin can process either the host's audio input or internally generated basic waveforms, allowing users to create and shape sounds within a single interface. It will feature a GUI for real-time parameter control, with MIDI support. By consolidating the workflow into a single plugin, the Mud Pie Effect aims to make this sound design technique more efficient and accessible for producers and sound designers.


## Technical Specification

### Core Technologies:

**JUCE modules required**
- `juce_audio_processors`
- `juce_dsp`
- `juce_gui_basics`
- `juce_audio_basics`

**C++ features utilized**
- Classes
- Inheritance
- Polymorphism
    - `AudioEffect` base class defines a common processing interface for all DSP effects
        - `OTT`, `Delay`, `Limiter` inherit from `AudioEffect` and override the same `process()` function with their own DSP implementation
    - `EffectChain` stores and processes different effects through `AudioEffect` pointers, allowing the effects to be handled uniformly
- Smart pointers (`std::unique_ptr`)
    - Manage lifetime of dynamically created `AudioEffect` and `EffectChain` objects


**DSP algorithms to implement**
#### OTT Compressor
Linkwitz-Riley crossover filters
- 3 bands (Low, Mid, High)
    - Low/Mid crossover: 200 Hz
    - Mid/High crossover: 2 kHz

Envelope
- Peak detection
- Attack range: 1–30 ms (default = 9.7 ms)
- Release range: 40–250 ms (default = 103 ms)

Compression
- Each frequency band uses both downward and upward compression

- **Downward compression:** Signals above the downward threshold are attenuated according to the compression ratio
    - L_out = T + (L_in - T) / R
    - G_dB = L_out - L_in
- **Upward compression:** Signals below the upward threshold are amplified toward the threshold, reducing the dynamic range from below, according to the compression ratio
    - L_out = T + R * (L_in - T), where 0 < R < 1
    - G_dB = L_out - L_in
- **Linear gain conversion:** The calculated dB gain is converted to linear gain before being applied to the audio.
    - g = 10^(G_dB / 20)
    - y[n] = g[n] * x[n]
- **Recombination:** The processed Low, Mid, and High bands are summed back together after compression.
    - y[n] = y_L[n] + y_M[n] + y_H[n]

#### Feedback Delay
Delay Buffer
- Circular buffer stores previous audio samples
- Delay time range: 1–1000 ms
- Delay time is converted from seconds to samples
    - D = delayTimeSeconds * sampleRate
- The delayed sample is read from an earlier position in the circular buffer
    - readPosition = writePosition - D

Feedback
- A portion of the delayed signal is fed back into the delay buffer to create repeating echoes
- Feedback range: 0–0.95 (default = 0.5)
- The current input is combined with the scaled delayed signal before being written into the buffer
    - buffer[n] = x[n] + feedback * d[n]
        - x[n] = current input sample
        - d[n] = delayed sample

Wet/Dry Mix
- The original input signal and delayed signal are mixed together at the output
- Wet range: 0–1 (default = 0.5)
- Dry range: 0–1 (default = 1.0)
    - y[n] = dry * x[n] + wet * d[n]

#### Limiter
Envelope
- Peak detection
- Attack range: 0.1–10 ms (default = 1 ms)
- Release range: 10–500 ms (default = 100 ms)

Limiting
- Signals above the threshold are attenuated so that the output does not exceed the target level
- Ratio: fixed at ∞:1
- When the detected input level exceeds the threshold:
    - L_out = T
    - G_dB = L_out - L_in
- Linear gain conversion
    - g = 10^(G_dB / 20)
- Apply the gain reduction to the signal:
    - y[n] = g[n] * x[n]

Gain Smoothing
- The calculated gain is smoothed using attack and release times rather than changing instantaneously
    - Attack controls how quickly gain reduction is applied when the signal exceeds the threshold
    -  Release controls how quickly the gain returns toward 1.0 after the signal falls below the threshold


### Architecture Overview:

**Class hierarchy design**
- `PluginProcessor`
- `PluginEditor`
- `AudioEffect`
    - `OTT`
    - `Delay`
    - `Limiter`
- `EffectChain`
    - Stores `AudioEffect` objects through base class pointers
    - Processes effects sequentially through their shared `process()` interface
        - ott.process(buffer)
        - delay.process(buffer)
- Multiple `EffectChain` objects managed dynamically
- `Oscillator` (stretch goal)

**Thread separation**
- Audio thread: real-time DSP (`processBlock()`)
- GUI thread: parameter updates and interface
- Avoid memory allocation inside the audio thread

**Data flow diagram**
```text
Host Audio Input / Internal Oscillator (stretch goal)
    ↓
EffectChain × n
(OTT → Delay)
    ↓
Limiter
    ↓
Output
```

### Performance Requirements:

**Target sample rates and buffer sizes**
- 44.1 kHz / 48 kHz
- Buffer sizes: 128–512 samples

**Maximum acceptable latency**
- No additional latency beyond the intended delay effect
- Operates within the host-provided buffer size

**CPU usage targets**
- Real-time playback without audio dropouts
- Stable performance with multiple OTT -> Delay chains


## Scope Management

**GOOD:**
- Working JUCE plugin
- OTT-style compressor (not a full multiband OTT, but a simplified OTT-style compressor)
- Delay with feedback control
- Limiter at the end of the effect chain
- Basic parameter controls
- Real-time processing of the host audio input

**BETTER:**
- User-configurable number of OTT → Delay chains
- GUI with parameter sliders
- Stable real-time processing with multiple effect chains

**BEST:**
- Built-in sine wave oscillator
- Real-time processing of the oscillator through the OTT -> Delay chains and limiter
- Option to switch between the host audio input and the internal oscillator
- MIDI control of plugin parameters


## Implementation Plan

### Week 1 Tasks:

**Specific coding goals**
- Create and configure the JUCE plugin project
- Implement a basic pass-through plugin
- Set up parameter management
- Implement the delay with feedback control
- Implement the OTT-style compressor

**JUCE project setup milestones**
- Configure CMake and required JUCE modules
- Verify that the plugin builds and loads in a DAW
- Confirm real-time processing of the host audio input

**Initial testing plans**
- Test audio pass-through
- Test the delay and compressor separately
- Verify parameter updates during real-time playback
- Debug each DSP component before integration

### Week 2 Tasks:

**Core feature implementation**
- Combine the OTT and delay into an `EffectChain`
- Add the limiter at the end of the processing chain
- Implement the user-configurable number of OTT -> Delay chains
- Add GUI parameter sliders
- Implement stretch goals if time permits

**Integration and optimization**
- Connect all DSP components
- Test sequential processing with multiple effect chains
- Optimize CPU usage
- Avoid audio dropouts and unstable output
- Limit the maximum chain count

**Documentation and presentation preparation**
- Complete code comments and project documentation
- Organize the AI interaction log
- Presentation Preparation


## AI Collaboration Strategy

### Development Acceleration:

**Areas for AI assistance**
- Generate JUCE and C++ boilerplate
- Debug compilation and runtime errors
- Research DSP algorithms (OTT-style compressor, delay, limiter)
- Review class architecture and signal flow
- Suggest testing and optimization strategies

**Verification strategies**
- Read and understand all AI-generated code before using it
- Compare AI suggestions with JUCE documentation and course materials
- Test each feature individually before integration
- Verify behavior using audio examples and edge-case parameters

**Documentation plan**
- Record AI interactions throughout development
- Document key insights and code changes
- Document accepted, modified, and rejected AI suggestions

### Learning Enhancement:

**Ensuring understanding**
- Rewrite AI-generated code in my own implementation
- Explain DSP algorithms and code flow in my own words
- Predict code behavior before testing
- Ask follow-up questions until I understand the implementation

**DSP concepts to explore**
- OTT-style compression
- Feedback delay
- Limiter implementation
- Real-time audio processing
- Dynamic effect chain architecture

**Testing strategies**
- Test each DSP module independently
- Compare processed and unprocessed audio
- Test parameter edge cases
- Monitor CPU usage and real-time stability

## Risk Assessment

### Technical Challenges:

**Most difficult implementation aspects**
- Implementing the OTT-style compressor
- Managing multiple effect chains efficiently
- Maintaining real-time performance
- Integrating DSP processing with the GUI

**Potential performance bottlenecks**
- High CPU usage with multiple effect chains
- Dynamic memory allocation during audio processing
- Excessive feedback or clipping

**Fallback plans**
- Implement a simplified OTT-style compressor
- Limit the maximum number of effect chains
- Remove stretch goals if necessary
- Utilize pre-existing JUCE classes 

### Knowledge Gaps:

**Concepts requiring additional research**
- OTT-style compressor implementation
    - Multi-band compressor
    - Upward compression
    - Crossover filters
- Feedback delay implementation
- JUCE parameter management
- Thread-safe audio programming
- JUCE plugin configuration
- GUI development with JUCE

**Resources identified**
- Course materials
    - Compression.cpp
    - Delay.cpp
    - PluginDevelopment.pdf Lecture Slides
- JUCE classes
    - [JUCE Class Index](https://docs.juce.com/master/classes.html)
        - [juce::dsp::Compressor< SampleType >](https://docs.juce.com/master/classjuce_1_1dsp_1_1Compressor.html)
        - [juce::dsp::BallisticsFilter< SampleType >](https://docs.juce.com/develop/classjuce_1_1dsp_1_1BallisticsFilter.html)
        - [juce::dsp::DelayLine< SampleType, InterpolationType >](https://docs.juce.com/master/classjuce_1_1dsp_1_1DelayLine.html)
        - [juce::dsp::Limiter< SampleType >](https://docs.juce.com/master/classjuce_1_1dsp_1_1Limiter.html)
        - [juce::dsp::ProcessorChain< Processors >](https://docs.juce.com/master/classjuce_1_1dsp_1_1ProcessorChain.html)
        - [juce::dsp::Oscillator< SampleType >](https://docs.juce.com/master/classjuce_1_1dsp_1_1Oscillator.html)
- JUCE example projects
    - [Valentine Compressor](https://github.com/tote-bag-labs/valentine)
- Open source JUCE libraries, plugins and utilities
    - [awesome-juce](https://github.com/sudara/awesome-juce)
    - [juce::dsp::LinkwitzRileyFilter](https://docs.juce.com/develop/namespacejuce_1_1dsp.html#ab4c70b6b5b217331dc0f0faedae4c4d7)
- Tutorials
    - [JUCE Tutorials](https://juce.com/learn/tutorials/)
    - [3-Band Compressor](https://www.youtube.com/watch?v=Mo0Oco3Vimo)
    - [Delay Feedback](https://www.youtube.com/watch?v=eVg7EVmWBsE)

**Help-seeking strategy**
- Use office hours
- Email professor with questions
- Verify AI suggestions using official documentation