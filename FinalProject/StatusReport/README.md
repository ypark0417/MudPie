# Status Report

## Current Implementation State

**Working Features:**
#### OTT Compressor
Description: Splits the signal into low, mid, and high bands and pushes quiet parts up and loud parts down toward a threshold in each band, then blends the bands back together. Referenced Xfer Record's OTT plugin. Depth controls how strong the effect is; time controls how fast it reacts.

How to Test
1. In `PluginProcessor.h`, set `ottDepth = 1.0f` and rebuild
2. Load MudPie in a DAW as an insert on a track
3. Play an audio file on the track
4. Listen for the sound getting denser: loud parts quieter, and quiet parts louder
5. Set `ottDepth = 0.0f`, rebuild, and confirm it sounds identical to the dry signal

Expected vs. Actual Behavior
- Expected: Depth near 1.0 should sound obviously "squashed," and depth 0 should bypass entirely
- Actual: Matches expectation

Audio Quality Assessment: As expected, the loud parts got quieter, and the quiet parts got louder.

#### Feedback Delay
Description: A classic feedback delay. The input repeats and fades out over time; delay time sets the gap between repeats, feedback sets how slowly they decay, and Mix sets the dry/wet balance.

How to Test
1. In `PluginProcessor.h`, set `delayTimeMs = 500.0f`, `delayFeedback = 0.5f`, `delayMix = 0.5f`, and rebuild
2. Load MudPie in a DAW as an insert on a track
3. Play a short, percussive sound
4. Listen for distinct repeats fading out after the original hit
5. Set `delayMix = 0.0f`, rebuild, and confirm the audio is fully dry

Expected vs. Actual Behavior
- Expected: Echoes repeat at the set time and decay smoothly, never growing louder or ringing forever
- Actual: Matches expectation

Audio Quality Assessment: As expected, clear repeats decaying over time. Echoes are clean without distortion or clicking on repeats, no audible artifacts at the delay times tested.

**Code Architecture Example:**
```cpp
class AudioPluginAudioProcessor : public juce::AudioProcessor {
   juce::dsp::Gain<float> inputGainProcessor;   // implemented
   juce::dsp::Gain<float> outputGainProcessor;  // implemented
   std::vector<OttDelayChain> ottDelayChain;    // planned
   juce::dsp::Limiter<float> limiter;           // planned

   // Current members, to be folded into OttDelayChain:
   OttCompressor ottCompressor;                 // implemented (planned: moving into OttDelayChain)
   juce::dsp::DelayLine<float, ...> delayLine;  // implemented (planned: moving into OttDelayChain)
};

// Links one OTT + one Delay together so N of them can be chained
class OttDelayChain {
   OttCompressor ottCompressor;                 // planned (reuses existing class)
   juce::dsp::DelayLine<float, ...> delayLine;  // planned (reuses existing class)
};

class OttCompressor {
   juce::dsp::LinkwitzRileyFilter<float> lowMidLP, lowMidHP, midHighLP, midHighHP;  // implemented
   UpDownBandCompressor lowBand, midBand, highBand;   // implemented
};
```

**Audio Processing Pipeline:**
- **Buffer acquisition:** The host hands `processBlock()` a `juce::AudioBuffer<float>` each callback, wrapped in a `juce::dsp::AudioBlock` for the JUCE `dsp` module to work with.
- **Processing stages implemented:**
   1. Clear any output channels with no matching input channel (silences unused outputs)
   2. Apply input gain (`inputGainProcessor`)
   3. Apply the OTT compressor
      1. 3-band split
      2. Up/down compression per band
      3. Recombine
   4. Apply output gain (`outputGainProcessor`)
   5. Run the feedback delay
      1. Read the delayed sample
      2. Write dry + feedback back into the delay line
      3. Blend dry/wet by mix
- **Output handling:** The same buffer is processed in place and handed back to the host.
- **Latency measurements:** None of my DSP algorithms require future samples, so they introduce no algorithmic latency.


## Development Progress Analysis

**Completed from Proposal:**
#### Week 1 Tasks:
- [x] Create and configure the JUCE plugin project
- [x] Implement a basic pass-through plugin
- [x] Set up parameter management
- [x] Implement the OTT-style compressor
- [x] Implement the delay with feedback control

- [x] Configure CMake and required JUCE modules
- [x] Verify that the plugin builds and loads in a DAW
- [x] Confirm real-time processing of the host audio input

- [x] Test audio pass-through
- [x] Test the compressor and delay effect separately
- [ ] Verify parameter updates during real-time playback
      - I could not get to this because there is currently no mechanism for changing these parameters while audio is playing
- [x] Debug each DSP component before integration

**Achievement Assessment:**
- Currently at: GOOD
- Percentage complete: 66%
- Lines of code written: 530
- Hours invested so far: 4 Days (about 6 hours per day)

**Core Algorithm Implementation:**
- **Up/down compression** (`UpDownBandCompressor::process`)
   - Envelope tracked via `juce::dsp::BallisticsFilter` (peak detection with attack/release), converted to dB
   - Gain computed per sample, relative to a fixed threshold:
      - Above threshold (downward): `gainDb = (threshold − envelopeDb) * (1 − 1/downRatio)`
      - Below threshold (upward): `gainDb = (threshold − envelopeDb) * (1 − 1/upRatio)`
   - Result scaled by `depthAmount` (0 = bypass, 1 = full effect), then converted from dB to linear gain and multiplied onto the sample
      - gainDb *= depthAmount
      - out[sample] = inputSample * juce::Decibels::decibelsToGain(gainDb)

- **Feedback delay** (`processBlock`):
   - Per sample: `output = dry × (1 − mix) + delayed * mix`
   - Fed back into the delay line as: `dry + delayed * feedback`

- **Band splitting:** Two Linkwitz-Riley crossovers (`juce::dsp::LinkwitzRileyFilter`) split the signal into low/mid/high bands. Chosen because crossovers sum back to the exact original level when recombined. A plain low-pass/high-pass pair wouldn't.

- **Optimization attempts:**
   - Per-band output gain uses `juce::SmoothedValue` (20ms ramp) to avoiding zipper noise
   - Envelope detection reuses JUCE's built-in `BallisticsFilter` rather than a hand-rolled one-pole follower, avoiding reinvented math
   - Parameter values are only read and pushed into the DSP objects once per block, not once per sample

- **Performance metrics:** Not yet measured


## Problems and Solutions 

**Technical Challenges Encountered:**

#### Resolving Misleading Error Messages
**Problem:** `'juce_audio_processors/juce_audio_processors.h' file not found` despite the project building and running successfully    
**Investigation:** Found the error came from cpptools' own IntelliSense engine, disconnected from the real CMake build's include paths    
**Solution Attempted:** Ran CMake Configure, reset the IntelliSense database, and reloaded window    
**Result:** Editor errors disappeared with no change to actual code   
**Lesson Learned:** A red squiggly in the editor when everything builds fine happens because of a disconnection between cpptools and CMakle Tools   

#### Build fail: Plugin ID
**Problem:** A working, rebuilt plugin stopped appearing in AudioPluginHost, Ableton, and Logic entirely
**Investigation:** Traced the issue to `CMakeLists.txt`, where `PLUGIN_MANUFACTURER_CODE`/`PLUGIN_CODE` still uses JUCE's template defaults `Juce`/`Dem0`, colliding with another plugin's ID. Found the rebuild wasn't actually recompiling (build log showed no compile/link steps)   
**Solution Attempted:** Set unique plugin codes, then ran "CMake: Clean Rebuild" instead of a normal build   
**Result:** Plugin appeared correctly in all three hosts after rescanning   
**Lesson Learned:** Reused Plugin IDs can cause collisions. A fast "successful" build can mean nothing was actually rebuilt   

#### No Sound
**Problem:** Plugin built fine but produced total silence in Ableton   
**Investigation:** Confirmed it was a plugin-specific problem since audio returned when bypassed. Traced the issue to `juce::dsp::Gain`'s default state which is 0 linear gain   
**Solution Attempted:** Called `setGainDecibels(0.0f)` on `inputGainProcessor` and `outputGainProcessor` in `prepareToPlay()`   
**Result:** Audio output restored on rebuild   
**Lesson Learned:** `juce::dsp::Gain` defaults its internal linear gain to 0, not unity. Every gain object needs an explicit initial value.  

#### Irregular Delay Time Maximum Capacity
**Problem:** A fixed sample-count ceiling on the delay buffer made the true max delay time change whenever the sample rate changed   
**Investigation:** Learned `processBlock()` can never allocate memory, so the delay buffer must be sized once, before real-time playback starts  
**Solution Attempted:** Fixed the ceiling in seconds instead of samples, converting via `setMaximumDelayInSamples()` inside `prepareToPlay()`  
**Result:** Max delay time now stays consistent (4 seconds) at any sample rate  
**Lesson Learned:** Units matter


## Testing Documentation

#### Test 1
**Test Executed:** This was a test with a basic compressor + feedback delay chain, with parameter values hardcoded.  
**Test Audio Results:** `test_1_piano_initial-comp-delay.wav` I could clearly hear both the compressor and delay, and confirm that the initial setupt was working. This meant that I could move on to building a more intricate design.

#### Test 2
**Test Executed:** This was a test with the OTT compressor implementation with default parameters and no parameter control, without the delay.   
**Test Audio Results:** `test_2_piano_ottcomp_default.wav`I could clearly hear how the downward compression reduced the peaks and the upwards compression brought up the details. This confirmed that the OTT implementation was successful, and I could move on to setting up parameter controls for real-time parameter updates.

#### Test 3
**Test Executed:** This was a test with the OTT compressor on full depth (1.0f), without the delay.   
**Test Audio Results:** `test_3_piano_ottcomp_depth1.wav` Compared to the default setting (0.5f) in the previous test, the compression is more obvious, as there are less dynamics and more details. This also confirms that the parameter setup in `PluginProcessor.h` works.

#### Test 4
**Test Executed:** This was a test with the OTT compressor on zero depth (0.0f), without the delay.   
**Test Audio Results:** `test_4_piano_ottcomp_depth0.wav` The output was the same as the input. This confirms that the depth parameter is working properly.

#### Test 5
**Test Executed:** This was a test with the feedback delay, without the OTT compressor. The settings were: delay time = 500.0f, feedback = 0.5, mix = 0.5. A percussive audio source was used to hear the echos clearly.   
**Test Audio Results:** `test_5_snare_delay_time500-feed0.5-mix0.5.wav` Echoes were clean without distortion or clicking on repeats. The audio output had multiple echos fading out over time. This confirmed that the effect works.


## 6. Remaining Work Plan

**Must Complete (for GOOD outcome):**
- [2h] Add the limiter at the end of the processing chain
- [1h] Complete and organize code comments
- [thruout dev time] Document tests and AI Conversation Log

**Hope to Complete (for BETTER outcome):**
- Add GUI parameter sliders
- Verify parameter updates during real-time playback
- Link the OTT and delay into `OttDelayChain`
- Implement the user-configurable number of OTT -> Delay chains
- Limit the maximum chain count
- Connect all DSP components
- Test sequential processing with multiple effect chains
- Test parameter ranges
- Avoid audio dropouts and unstable output
- Optimize CPU usage

**If Time Permits (BEST outcome):**
- Built-in sine wave oscillator
- Real-time processing of the oscillator through the OTT -> Delay chains and limiter
- Option to switch between the host audio input and the internal oscillator
- MIDI control of plugin parameters

**Updated Timeline:**
- Aug 4-6:
   - Add the limiter at the end of the processing chain
   - Complete and organize code comments
   - Document tests and AI Conversation Log
   - Add GUI parameter sliders
   - Verify parameter updates during real-time playback

- Aug 7-9:
   - Link the OTT and delay into `OttDelayChain`
   - Implement the user-configurable number of OTT -> Delay chains
   - Limit the maximum chain count
   - Connect all DSP components
   - Test sequential processing with multiple effect chains
   - Test parameter ranges
   - Avoid audio dropouts and unstable output
   - Optimize CPU usage

- Aug 10-11:
   - Presentation prep


---


### Dependencies
- **CMake:** 3.22 or later
- **JUCE framework:** expected as a subdirectory at `src/JUCE`
- **C++ compiler:** built and tested with Clang 12 on macOS

### Build Instructions
1. Configure from `src`
   ```bash
      cmake -B build
   ```
2. Build
   ```bash
      cmake --build build
   ```
This builds three targets: `MudPie_VST3`, `MudPie_AU`, `MudPie_Standalone`, plus the `AudioPluginHost`.