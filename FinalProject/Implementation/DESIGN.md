# Design Document

Create technical documentation for developers:

## Architecture Overview
- System diagram showing component relationships
- Threading model (audio thread vs. GUI thread)
- Class hierarchy with UML or pseudocode
- Design patterns employed (observer, factory, etc.)

---

## DSP Implementation
- Core algorithms with mathematical notation
- Block diagrams of signal flow
- Optimization techniques used
- Latency and buffer management strategies

---

## Key Technical Decisions

```markdown
**Decision:** Used circular buffer for delay line
**Alternatives Considered:** Vector with modulo indexing
**Rationale:** O(1) read/write, cache-friendly access pattern
**Trade-offs:** Fixed maximum delay time
```

Include at least 5 significant decisions.

---

## Performance Analysis

#### Test environment
- Processor 2.3 GHz Quad-Core Intel Core i5
- Graphics Intel Iris Plus Graphics 655 1536 MB
- Memory 16 GB 2133 MHz LPDDR3
- macOS Sequoia 15.7.7
- DAW: Ableton Live 12 Suite 12.3

#### Control Variables
- Only Visual Studio Code and Ableton opened
- MacBook plugged into AC power for all runs
- Only the track with audio input enabled
- Only one MudPie plugin loaded
- All parameters are in their default values defined in `PluginProcessor.h`, unless mentioned otherwise
- All plugin parameters left static during measurement
- Same fixed audio source for every run (StatusReport/audio/input/piano.wav)

### CPU Usage
- CPU reading source: Ableton's CPU meter
- Maximum (7) OttDelayChain chain count

#### Test result (min-max%)
- 512 samples: 39-46%
- 256 samples: 39-46%
- 128 samples: 42-48%
- 64 samples: 44-51%
- 32 samples: 49-53%
    - Has audible pops

### Memory footprint
- Memory footprint reading source: Activity Monitor

#### Test result
- MudPie unloaded: 991.0 MB
- MudPie loaded: 994.3 MB

- Playback with:
    - Chain count 1: 1015.0 MB
    - Chain count 2: 1015.0 MB
    - Chain count 3: 1014.9 MB
    - Chain count 4: 1012.8 MB
    - Chain count 5: 1015.0 MB
    - Chain count 6: 1016.3 MB
    - Chain count 7: 1020.9 MB

### Profiling data
- Profiling data reading source: Instruments (XCode)

#### Test Result (Heaviest Call Path)
- `JuceVST3Component::process` — Weight: 42.5% (4.95 s), Self Weight: 0 s
- `JuceVST3Component::processAudio<float>` — Weight: 42.5% (4.94 s), Self Weight: 4 ms
- `AudioPluginAudioProcessor::processBlock` — Weight: 42.0% (4.88 s), Self Weight: 2 ms
    - 186: `chains[(size_t)i].process(context);`
- `OttDelayChain::process` — Weight: 40.3% (4.68 s), Self Weight: 26 ms
    - 119: `ottCompressor.process(context);`
- `OttCompressor::process` — Weight: 34.4% (4.00 s), Self Weight: 103 ms
    - 182: `midHighLP.process(cntxt);`
- `UpDownBandCompressor::process` — Weight: 17.6% (2.05 s), Self Weight: 285 ms
    - 135: `out[sample] = inputSample * juce::Decibels::decibelsToGain(gainDb);`
- `Decibels::decibelsToGain<float>` — Weight: 5.1% (596 ms), Self Weight: 73 ms

#### Interpretation
`UpDownBandCompressor::process` has the largest self-weight. Its heaviest line calls `decibelsToGain`, which itself shows another 73 ms of self-weight. This indicates that the per-sample dB-to-linear conversion, which runs once per sample per channel per band per chain, would benefit from optimization.

### Optimization Attempt
The optimization target identified in the profiling data test originally computed in this flow:
```text
Convert envelope linear level to dB (log)
       ↓
Compute up/down gain
       ↓
Multiply gain value by depth
       ↓
Apply gain by converting dB to linear (pow)
```
The linear <-> dB conversion is redundant. We can instead do:
```text
Convert threshold to linear once (on setThreshold(), not per-sample)
       ↓
Compare envelope directly in linear domain (no log)
       ↓
Apply gain via one pow() call; ratio and depth folded into a single exponent (pow)
```
This drops the log calculation, and only calls one pow calculation.

#### Code Change
Before:
```cpp
// Detect linear envelope level
float envelopeLinear = ballistics.processSample((int)channel, inputSample);
// Convert envelope level to dB
float envelopeDb = juce::Decibels::gainToDecibels(envelopeLinear, -100.0f);

// Compute up/down gain compared to threshold
float gainDb;
if (envelopeDb > threshold) {
    // downward: pull loud content back toward the threshold
    gainDb = (threshold - envelopeDb) * (1.0f - 1.0f / currentDownRatio);
} else {
    // upward: pull quiet content up toward the threshold
    gainDb = (threshold - envelopeDb) * (1.0f - 1.0f / currentUpRatio);
}

// Scale gain value by depth
gainDb *= currentDepth;

// Apply gain
out[sample] = inputSample * juce::Decibels::decibelsToGain(gainDb);
```

After:
```cpp
// Detect linear envelope level
float envelopeLinear = ballistics.processSample((int)channel, inputSample);
// Avoid divide by zero
float safeEnvelope = juce::jmax(envelopeLinear, envelopeFloor);

// Compute up/down gain compared to threshold directly in linear domain
// ratio and depth scaling folded into a single exponent so the whold gain computation is just one pow()
float gainLinear = std::pow(
    thresholdLinear / safeEnvelope,
    (safeEnvelope > thresholdLinear
        ? (1.0f - 1.0f / currentDownRatio)
        : (1.0f - 1.0f / currentUpRatio))
    * currentDepth
);

// Apply gain
out[sample] = inputSample * gainLinear;
```

#### Test Result (Heaviest Call Path after optimization)
- `JuceVST3Component::process` — Weight: 38.5% (3.75 s), Self Weight: 0 s
- `JuceVST3Component::processAudio<float>` — Weight: 38.4% (3.75 s), Self Weight: 1 ms
- `AudioPluginAudioProcessor::processBlock` — Weight: 38.2% (3.72 s), Self Weight: 0 ms
- `OttDelayChain::process` — Weight: 36.3% (3.54 s), Self Weight: 32 ms
- `OttCompressor::process` — Weight: 30.5% (2.98 s), Self Weight: 57 ms
- `UpDownBandCompressor::process` — Weight: 15.4% (1.50 s), Self Weight: 214 ms

Interpretation:
- `UpDownBandCompressor::process`'s self weight droped from 285 ms to 214 ms (−71 ms)
- `Decibels::decibelsToGain`'s 73 ms self weight is gone entirely
- The functions above it also used less CPU. For example, `JuceVST3Component::process` dropped from 42.5% to 38.5%, which shows that the overall processing became more efficient.

---

## Testing Strategy

### Test 6 (Test number continues from StatusReport)
**Test Executed:** This was a test with only the limiter. Intentionally increased the input gain to +5.0 dB, so it was peaking at +4.99 dB, resulting in clipping artifacts. The audio before the limiter: `test_6_piano_limiter_before.wav`   
**Test Audio Results:** `test_6_piano_limiter_after.wav` It was confirmed in the DAW that it was no longer peaking above 0 dB, and the clipping artifacts were no longer audible.  

### Test 7
**Test Executed:** This was a test with `OttDelayChain` implemented with the limiter, to see if the effect chaining works. The parameters were:
```cpp
// OTT
float ottDepth = 1.0f;      // 0 = bypassed, 1 = full up+down compression
float ottTime = 1.0f;       // 0 = fast envelope, 1 = slow envelope (for both attack/release)
float ottUpward = 0.5f;     // 0 = no upward compression, 1 = strong
float ottDownward = 0.5f;   // 0 = no downward compression, 1 = strong
float lowGainDb = 0.0f;     // dB
float midGainDb = 0.0f;     // dB
float highGainDb = 0.0f;    // dB
float inputGainDb = 0.0f;   // dB
float outputGainDb = 0.0f;  // dB

// Delay
float delayTimeMs = 350.0f;     // ms; clamped in setDelayTime()
float delayFeedback = 0.5f;     // 0-1; clamped in setFeedback()
float delayMix = 0.5f;          // 0-1; clamped in setMix()

// Limiter
float limiterThresholdDb = -0.5f; // dB; ceiling
float limiterReleaseMs = 50.0f;   // ms; release of the limiter's gain reduction

// OttDelayChain
int numOttDelayChains = 2;
static constexpr int maxOttDelayChains = 10;
```
**Test Audio Results:** `test_7_piano_mudpie_2chains.wav` The output audio had an exaggerated sound, in which the quiet details of the input were brought up dramatically with longer delay tail. The highest peak did not exceed 0 dB. This confirmed that the OttDelayChain implementation worked.

### Test 8
**Test Executed:** This was a test with the same parameter setting as "Test 7", only with `float delayFeedback = 1.0f`. I wanted to see what happens.   
**Test Audio Results:** `test_8_piano_mudpie_delayTimeMax1.wav` The feedback never stopped. When I turned off the plugin and turned it on again, the feedback was keep going without restarting from the beginning. I learned that I should cap the maximum ceiling of `delayFeedback` to below 1.   
I again tested using `float delayFeedback = 0.9f`. The output `test_8_piano_mudpie_delayTimeMax1.wav` still had a long tail (about 1m 11sec), but it eventually ended. I decided to set the maximum to 0.9f.

### Test 9
**Test Executed:** This was a test with the entire chain, with basic GUI implemented. I wanted to test if the plugin could produce the mud pie sound that I was looking for. I started with these defalut parameter values below, and adjusted `delayTimeSlider` during real-time playback.   
```cpp
// OTT
float ottDepth = 1.0f;      // 0 = bypassed, 1 = full up+down compression
float ottTime = 1.0f;       // 0 = fast envelope, 1 = slow envelope (for both attack/release)
float ottUpward = 0.5f;     // 0 = no upward compression, 1 = strong
float ottDownward = 0.3f;   // 0 = no downward compression, 1 = strong
float lowGainDb = 0.0f;     // dB
float midGainDb = 0.0f;     // dB
float highGainDb = 0.0f;    // dB
float inputGainDb = 0.0f;   // dB
float outputGainDb = 0.0f;  // dB

// Delay
float delayTimeMs = 350.0f;     // ms; clamped in setDelayTime()
float delayFeedback = 0.5f;     // 0-1; clamped in setFeedback()
float delayMix = 0.5f;          // 0-1; clamped in setMix()

// Limiter
float limiterThresholdDb = -0.5f; // dB; ceiling
float limiterReleaseMs = 50.0f;   // ms; release of the limiter's gain reduction

// OttDelayChain
int numOttDelayChains = 3;
static constexpr int maxOttDelayChains = 10;
```

**Test Audio Results:** `test_9_piano_mudpie_delayTimeAutomation.wav` The mechanism itself seemed to work: the sound produced unique timbre and rhythm as I turned the `delayTimeSlider`. However, it had harsh zipper noises and what sounded like clipping artifacts, even though the audio was not techniquely clipping. The output should not have these harsh noises and sound smoother.

### Test 10
**Test Executed:** This was a test with the entire chain, with delay parameter smoothing implemented. Starting with the same default parameters from "Test 9", I adjusted `delayTimeSlider` during real-time playback.   
**Test Audio Results:** `test_10_piano_mudpie_delayTimeAutomation_smoothed.wav` Now there are no audible artifacts, and it is much cleaner and pleasant to listen to.

### Test 11
**Test Executed:** This was a test with the entire chain. I auditioned all 15 GUI parameters by sweeping each slider from minimum to maximum during real-time playback, listening for whether each end of the range sounds valid or musically useful.   
**Test Audio Results:** `test_11_piano_mudpie_parameterRange.wav`   
OTT
- ottDepth: Audibly meaningful difference from mininum to maxinum
- ottTime: A bit hard to tell the difference from minimum to maximum, but still audible
- ottUpward: Audibly meaningful difference from mininum to maxinum
- ottDownward: Audibly meaningful difference from mininum to maxinum
- lowGainDb: Audibly meaningful difference from mininum to maxinum
- midGainDb: Audibly meaningful difference from mininum to maxinum
- highGainDb: Audibly meaningful difference from mininum to maxinum
- inputGainDb: Audibly meaningful difference from mininum to maxinum
- outputGainDb: Audibly meaningful difference from mininum to maxinum. Can still hear the output at minimum. Would it be better to have no sound when minimum? 

Delay
- delayTimeMs: Audibly meaningful difference from mininum to maxinum
- delayFeedback: Audibly meaningful difference from mininum to maxinum
- delayMix: Audibly meaningful difference from mininum to maxinum

Limiter
- limiterThresholdDb: Audibly meaningful difference from mininum to maxinum
- limiterReleaseMs: Audibly meaningful difference from mininum to maxinum. Harsh artifacts when release is shorter, but this was expected and I want to leave it as is and let users have this option.

OttDelayChain
- numOttDelayChains: Audio drops out when changing value. Harder to tell the difference above 5.

Based on the test, I have decided to change the range of `numOttDelayChains`to 1 ~ 7. It is not until 5 because you can still hear a slight difference until 7, and above that is much harder to tell.

For `outputGainDb`, I think this gain knob does not need to reach silence at minimum since its job is to simply control gain after each chain's OTT processing. For total silence, it would be better to have a macro output gain knob at the very end of the entire process, after the limiter.

I have also identified a remaining problem to solve: audio dropouts when changing `numOttDelayChains` value.

---

## Code Walkthrough

Select 2-3 critical code sections and explain:
- Why this approach was chosen
- How it handles edge cases
- Performance considerations
- Potential improvements

### Section 1: `std::array` for OttDelayChain
- Why this approach was chosen
- How it handles edge cases
- Performance considerations
- Potential improvements

### Section 2: Maximum Delay Time
- Why this approach was chosen
- How it handles edge cases
- Performance considerations
- Potential improvements