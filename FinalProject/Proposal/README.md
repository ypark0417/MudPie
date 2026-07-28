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
- Smart pointers (`std::unique_ptr`)

**DSP algorithms to implement**
- OTT-style compressor
- Feedback delay
- Limiter
- Basic waveform oscillator (stretch goal)


### Architecture Overview:

**Class hierarchy design**
- `PluginProcessor`
- `PluginEditor`
- `OTT`
- `Delay`
- `Limiter`
- `EffectChain` (OTT + Delay)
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
- Basic parameter controls
- Real-time processing of the host audio input

**BETTER:**
- Limiter at the end of the effect chain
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

### Knowledge Gaps:

**Concepts requiring additional research**
- OTT-style compressor implementation
    - Multi-band compressor
    - Upward compression
- Feedback delay implementation
- JUCE parameter management
- Thread-safe audio programming
- JUCE plugin configuration
- GUI development with JUCE

**Resources identified**
- Course materials
    - Compression
    - Delay
- JUCE example projects
    - [Valentine Compressor](https://github.com/tote-bag-labs/valentine)
- Open source JUCE libraries, plugins and utilities.
    - [awesome-juce](https://github.com/sudara/awesome-juce)
- Tutorials:
    - [3-Band Compressor](https://www.youtube.com/watch?v=Mo0Oco3Vimo)
    - [Delay Feedback](https://www.youtube.com/watch?v=eVg7EVmWBsE)

**Help-seeking strategy**
- Use office hours
- Email professor with questions
- Verify AI suggestions using official documentation