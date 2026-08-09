Aug 4-6:
- [x] Add the limiter at the end of the processing chain
- [x] Link the OTT and delay into OttDelayChain
- [x] Implement the user-configurable number of OTT -> Delay chain
- [x] Limit the maximum chain count
- [x] Connect all DSP components

Aug
7-8
- [x] Add all GUI parameter sliders
- [x] Verify parameter updates during real-time playback
- [x] Test sequential processing with multiple effect chains
- [x] Add all parameter smoothing
- [x] Test parameter ranges
- [ ] Document tests and AI Conversation Log
9
- [ ] Performance Analysis
- [ ] Complete detailed code comments
- [ ] Record demos
- [ ] Complete all documentation
- [ ] Presentation prep

Note:
- Latency measurement: juce::Time (getUTCOffsetSeconds)
- AudioPluginHost for CPU measurement


# User Manual

Create a comprehensive user manual that assumes no prior knowledge of your project:

## Overview**
- Project name and tagline
- One-paragraph description for a general audience
- Key features list (bullet points)
- Audio processing capabilities

---

## Installation**
- System requirements (OS, dependencies)
- Build instructions (step-by-step)
- Pre-built binary location (if provided)
- Troubleshooting common build issues

---

## Usage Guide**
- Quick start (minimal steps to hear audio)
- Parameter descriptions (ranges, units, perceptual effects)
- Input/output specifications (formats, sample rates)
- GUI navigation (if applicable) with screenshots
- Keyboard shortcuts/MIDI mappings

---

## Examples**
- Basic use case walkthrough
- Advanced features demonstration
- Link to audio demos in `audio/demos/`
- Preset descriptions (if applicable)

---

## Known Limitations**
- Current bugs or quirks
- Performance constraints
- Platform-specific issues
- Future improvement areas

juce::dsp::Limiter:
- It's a fixed-ratio limiter with a very fast attack, so setThreshold is really your ceiling and setRelease is your only shaping control.
- It doesn't add lookahead, so it's a "brickwall-ish" limiter, not a true lookahead brickwall. The limiter detects the signal level, then applies gain reduction based on that detection: due to is tiny reaction time, may get occasional transient overshoot on very fast attacks.

On/Off
- When the plugin is turned off, then turned on again, the feedback is still going. You need to wait unit the feedback ends. I want to make it so that when you turn the plugin off then turn it on again, the feedback is stopped so that you can start fresh.

UI
- when the knobs are double clicked, I want the parameters to snap back to default values
- make it loot pretty
- enable typing in the values

No smoothing for chain count
- Has clicks and sometimes drops out when changing value


---
---


### Part F: Code Quality Standards

Final code must demonstrate:

**1. Professional Organization**
- Logical file structure
- Separation of concerns
- Header/implementation split
- Appropriate use of namespaces

**2. Comprehensive Documentation**

```cpp
/**
 * Applies algorithmic reverb using Schroeder architecture
 * @param input Input buffer (mono or stereo)
 * @param output Output buffer (same channel count as input)
 * @param numSamples Samples to process
 * Performance: O(n) with 12 comb filters, 4 all-pass filters
 * Latency: ~23ms at 44.1kHz
 */
void processReverb(AudioBuffer& input, AudioBuffer& output, int numSamples);
```

**3. Defensive Programming**
- Null checks where appropriate
- Buffer overflow prevention
- Exception handling (where real-time safe)
- Assertions for development

**4. Performance Consciousness**
- No allocations in audio callback
- Efficient algorithms for DSP
- Cache-friendly data structures
- Appropriate compiler optimizations

### Part G: Files Checklist

- [ ] Source code (all .h/.cpp files)
- [ ] Build configuration (CMakeLists.txt or equivalent)
- [ ] README.md (user manual)
- [ ] DESIGN.md (technical documentation)
- [ ] Presentation slides
- [ ] Demo audio files (minimum 3)
- [ ] AI collaboration synthesis


## Submission Guidelines

1. **Final Commit Requirements:**
   - Commit message: "Final Project Submission: [Project Name]"
   - Verify all files present on GitHub

2. **Presentation Logistics:**
   - Bring your own laptop for the demo
   - Test A/V connection before class
   - Have a backup presentation method
   - Submit slides to the repository

3. **Code Verification:**
   - Must compile on a clean clone
   - No absolute paths in the code
   - All dependencies documented


## Academic Integrity Reminder

All code sources must be attributed. Using open-source code is acceptable with proper citation. AI-generated code must be documented. Representing others' work as your own results in course failure.


## Important Notes

- **No Extensions:** Hard deadline due to semester end
- **Incomplete Projects:** Submit whatever works—partial credit better than zero
- **Version Control:** Git history demonstrates your development process
- **Ask for Help:** Office hours available until deadline
- **Focus on Audio:** Ensure audio processing works even if the GUI doesn't