# Design Document

## Architecture Overview

### System diagram
`processBlock`:
```
InputBuffer -> [ OttDelayChain (repeats for numOttDelayChains) ] -> Limiter -> OutputBuffer
```

Inside each `OttDelayChain`:
```
InputGain -> OttCompressor -> OutputGain -> DelayLine (feedback + dry/wet mix)
```

Inside `OttCompressor`:
```
in ─┬─> LP 200Hz ─────────────────────────> lowBand  ─┐
    │                                                 │
    └─> HP 200Hz ─┬─> LP 2kHz ─> midBand  ────────────┼--[per-band gain, summed]--> out
                  │                                   │
                  └─> HP 2kHz ─> highBand ────────────┘
```

Inside `UpDownBandCompressor`:
```
in -> BallisticsFilter (envelope follower) -> up/down gain formula -> out
```

#### Threading Model
- **Audio thread:** The host calls `processBlock()` on a fixed schedule. Nothing on this path allocates memory or blocks, which is why all 7 `OttDelayChains` are preallocated in `prepareToPlay()` instead of created/destroyed when `numOttDelayChains` changes. `juce::SmoothedValue` and `juce::dsp::BallisticsFilter` ramp their value sample-by-sample to prevent zipper noise or clicks due to parameter changes.
- **GUI thread:** `AudioPluginAudioProcessorEditor` runs here. A slider drag fires `sliderValueChanged()`, which writes directly into the processor's public member variables.

#### Class Hierarchy
```cpp
class AudioPluginAudioProcessor : public juce::AudioProcessor {
    std::array<OttDelayChain, maxOttDelayChains>
    juce::dsp::Limiter<float> limiter;
};

class OttDelayChain {
    juce::dsp::Gain<float> inputGainProcessor, outputGainProcessor;
    OttCompressor ottCompressor;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
};

class OttCompressor {
    juce::dsp::LinkwitzRileyFilter<float> lowMidLP, lowMidHP, midHighLP, midHighHP;
    UpDownBandCompressor lowBand, midBand, highBand;
};

class UpDownBandCompressor {
    juce::dsp::BallisticsFilter<float> ballistics;
    juce::SmoothedValue<float> upRatioSmoothed, downRatioSmoothed, depthSmoothed;
};
```

#### Design Patterns
- **Observer:** `juce::Slider::Listener` / `sliderValueChanged()` Editor observes slider changes and pushes new values into the processor.
- **Object pool:** `std::array<OttDelayChain, maxOttDelayChains>` Preallocates every possible chain in `prepareToPlay()`. `numOttDelayChains` only changes a loop bound, never allocates on the audio thread.
- **Template:** Every DSP class implements the same prepare/reset/process<Context> shape without a shared base class, matching the convention used throughout `juce::dsp` so each processor can be used interchangeably with `ProcessContextReplacing`.
- **Factory:** `AudioPluginAudioProcessor::createEditor()` is a virtual function inherited from `juce::AudioProcessor` that the `AudioPluginAudioProcessor` overrides to control which editor gets built (`new AudioPluginAudioProcessorEditor(*this)`), returning it as the base type `juce::AudioProcessorEditor*`.
- **Facade:** `OttDelayChain::process()` hides input gain, OTT compression, and delay behind one call. `OttCompressor::process()` hides three-way band splitting, per-band compression, and recombination behind one call. `AudioPluginAudioProcessor` and `OttDelayChain` never touch the internals directly.

---

## DSP Implementation

### Core Algorithms
#### OTT Compressor
Linkwitz-Riley crossover filters
- 3 bands (Low, Mid, High)
    - Low/Mid crossover: 200 Hz
    - Mid/High crossover: 2 kHz

Envelope (shared by up/down compression, one per band)
- `juce::dsp::BallisticsFilter`
- Peak detection
- Attack range: 1–30 ms; Release range: 40-250
    - Controlled together with macro `timeAmount` (0-1)

Compression
- Single formula around one threshold, for all bands
    - Threshold fixed internally (-24 dB), not user-exposed
- The 0-1 `upwardAmount`/`downwardAmount` macro knobs map linearly to literal ratios (1-10)
- Let `e(n)` = peak envelope of input `x(n)`; `depth` = 0-1 macro mix
    - downRatio: if e(n) > T, pulled down
    - upRatio: if e(n) < T, pulled up
    - gain(n) = (T / e(n)) ^ [(1 − 1/ratio) * depth]
    - y(n) = x(n) * gain(n)

Recombination
- y(n) = lowGain * low(n) + midGain * mid(n) + highGain * high(n)
- Band gains converted from dB (g = 10^(dB/20)) and smoothed over 20 ms to avoid zipper noise

#### Feedback Delay
Delay Buffer
- `juce::dsp::DelayLine` with linear interpolation, circular buffer
- Delay time = 0–4000 ms

Feedback
- buffer[n] = x(n) + feedback * y(n)
    - x(n) = dry input sample
    - y(n) = delayed read (output of popSample)
    - feedback = 0–0.9

Wet/Dry Mix
- Delay Mix: 0–1
- y(n) = (1 − mix) * x(n) + mix * y(n)

Delay time, feedback, and mix are each smoothed with a 20 ms glide (`SmoothedValue`) before use, same as the OTT band gains.

#### Limiter
Implemented via JUCE's built-in `juce::dsp::Limiter<float>` rather than custom DSP
— Only two parameters are exposed to the plugin:
    - Threshold: −24–0 dB
    - Release: 1–500 ms

Conceptually, when the detected level exceeds threshold `T`:
- L_out = T, G_dB = L_out − L_in
- g(n) = 10^(G_dB/20)
- y(n) = g(n)·x(n), with g(n) applied via JUCE's internal ballistics rather than instantaneously

### Block diagram of Signal Flow
```
Input -> { [ (InputGain) -> (OttCompressor) -> (OutputGain) -> (DelayLine) ] x N chains } -> [ Limiter ] -> Output
                ^               ^                 ^               ^              ^               ^
                |               |                 |               |              |               |
            inputGainDb   ottDepth, ottTime,  outputGainDb   delayTimeMs,   numOttDelayChains  limiterThresholdDb,
                          ottUpward,                         delayFeedback,                    limiterReleaseMs
                          ottDownward,                       delayMix
                          lowGainDb, midGainDb,
                          highGainDb
```

### Optimization Techniques
- **No virtual dispatch on the audio path:** Every DSP class exposes the same `process<ProcessContext>` template shape, instead of using polymorphism within the autio thread.
- **Single-formula up/down ratio:** Both directions share one envelope follower and one `pow()` formula, instead having separate compression stage and expandsion stage each with its own envelope follower.
- **Cheap crossover filters:** Linkwitz-Riley Filter has no transform, no block buffering.
- **Linear delay interpolation:** Cheapest option.

### Buffer Management Strategies
- **Fixed tail length:** `getTailLengthSeconds()` returns a hardcoded `4.0`, matching `OttDelayChain::maxDelayTimeSeconds`, so hosts don't cut off the delay's feedback decay when playback stops.
- **Maximum-sized delay buffer:** `delayLine.setMaximumDelayInSamples(maxDelayTimeSeconds * sampleRate)` allocates once in `prepareToPlay()` for the full 4-second range. Changing `delayTimeMs` at runtime never triggers a reallocation.
- **Preallocated per-band buffers:** `lowBuffer`, `midBuffer`, `highBuffer` in `OttCompressor` are sized once to `(numChannels, maximumBlockSize)` in `prepare()`.

---

## Key Technical Decisions

### Decision 1
**Decision:** Preallocate a fixed-size `std::array<OttDelayChain, 7>` in `prepareToPlay()` instead of a dynamically-sized container.   
**Alternatives Considered:** `std::vector<OttDelayChain>` resized whenever `numOttDelayChains` changes.   
**Rationale:** Avoids heap allocation on the real-time audio thread when the user changes chain count. `numOttDelayChains` only adjusts a loop bound.   
**Trade-offs:** Always reserves memory and calls `prepare()` for all 7 chains, even when only 1 is active.   

### Decision 2
**Decision:** Expose OTT compression as four 0-1 macro knobs (`ottDepth`, `ottTime`, `ottUpward`, `ottDownward`) mapped internally to real ratios/ms, mirroring Xfer's OTT.   
**Alternatives Considered:** Expose per-band parameters directly (attack, release, ratio, threshold per band).   
**Rationale:** The purpose of this effect is not to enable detailed dynamics control, but to simplify the mud pie sound design technique; thus fewer controls for the user to manage. Matches a well-known, simple 9 parameter interface.   
**Trade-offs:** Can't set independent timing or ratio per band. Threshold is fixed internally and not user-adjustable.   

### Decision 3
**Decision:** Split the signal into 3 bands using two `LinkwitzRileyFilter` stages (200 Hz, then 2 kHz on the remainder), rather than a single parallel 3-way split.   
**Alternatives Considered:** `juce::dsp::IIR::Filter`, `juce::dsp::StateVariableTPTFilter` 
**Rationale:** Linkwitz-Riley crossovers recombine signals to a flat response with no phase cancellation, and are cheap enough for real-time use.   
**Trade-offs:** Fixed filter order/slope. `LinkwitzRileyFilter` is a fixed 4th-order (24 dB/octave) design. `IIR::Filter` would let you dial in gentler or steeper slopes. Slightly more CPU per crossover than `StateVariableTPTFilter`.

### Decision 4
**Decision:** Use `juce::dsp::DelayLine<float, DelayLineInterpolationTypes::Linear>` for the delay stage.   
**Alternatives Considered:** Higher-order interpolation: `Lagrange3rd`, `Thiran` 
**Rationale:** Linear interpolation is cheaper.   
**Trade-offs:** Introduces slightly more high-frequency damping when the delay time is being modulated.   

### Decision 5
**Decision:** Compute `UpDownBandCompressor`'s up/down gain directly in linear domain with a single `std::pow()` call, rather than converting the envelope to dB, computing gain, applying depth, then converting back to linear.   
**Alternatives Considered:** Keep the original dB domain path (`gainToDecibels` -> gain math -> `decibelsToGain`). Drop the `gainToDecibels` `log()` call but keep the ratio and depth scaling as two separate `pow()` calls.   
**Rationale:** Time Profiler identified `UpDownBandCompressor::process` as the largest self-weight contributor. Having only one `pow()` call dropped the weight.   
**Trade-offs:** The folded `pow()` expression is less readable at a glance than the original step by step dB math.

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
- `UpDownBandCompressor::process`'s self weight dropped from 285 ms to 214 ms (−71 ms)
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

### 1. Single `pow()` calculation to handle both upward and downward gain
```cpp
// UpDownBandCompressor::process()
for (size_t sample = 0; sample < numSamples; ++sample) {
float currentDepth = depthSmoothed.getNextValue();
float currentDownRatio = downRatioSmoothed.getNextValue();
float currentUpRatio = upRatioSmoothed.getNextValue();

for (size_t channel = 0; channel < numChannels; ++channel) {
    const auto* in = inputBlock.getChannelPointer(channel);
    auto* out = outputBlock.getChannelPointer(channel);

    float inputSample = in[sample];

    // Detect linear envelope level
    // BallisticsFilter does the rectify + attack/release smoothing
    float envelopeLinear = ballistics.processSample((int)channel, inputSample);
    // Avoid divide by zero
    float safeEnvelope = juce::jmax(envelopeLinear, envelopeFloor);

    // Compute up/down gain compared to threshold directly in linear domain
    // ratio and depth scaling folded into a single exponent so the whold gain computation is just one pow()
    float gainLinear = std::pow(
        thresholdLinear / safeEnvelope, (safeEnvelope > thresholdLinear
                                            ? (1.0f - 1.0f / currentDownRatio)
                                            : (1.0f - 1.0f / currentUpRatio))
        * currentDepth
    );

    // Apply gain
    out[sample] = inputSample * gainLinear;
}
```

**Why this approach was chosen:** Both upward and downward compression are driven by one shared `BallisticsFilter` envelope and one threshold, computed with a single `pow()` call, instead of chaining separate compression stage and expansion stage each with their own envelope followers. This avoids the two directions' timing drifting apart, and increases computing efficiency.

**How it handles edge cases:**
- `envelopeFloor = 0.00001f` and `safeEnvelope = juce::jmax(envelopeLinear, envelopeFloor)` guards against divide by zero, preventing `pow()` from blowing up
- `setUpwardRatio`, `setDownwardRatio` clamp with `juce::jmax(1.0f, ratio)`, so ratio can never drop below 1 and flip the compression direction
- `depthSmoothed` is clamped to 0-1 in `setDepthAmount()`, so `depth = 0` always collapses the exponent to 0 and forces `gain = 1`, regardless of ratio settings.

**Performance considerations:** One `pow()` per sample per channel replaces the older dB domain version (`gainToDecibels` → gain math → `decibelsToGain`), reducing CPU usage.

**Potential improvements:** `upRatioSmoothed`, `downRatioSmoothed`, `depthSmoothed` are recomputed via `getNextValue()` every sample even when the GUI hasn't moved, which is correct but slightly wasteful. It could skip smoothing entirely when current == target.

### 2. Preallocated Object Pool `std::array<OttDelayChain, maxOttDelayChains> chains`
```cpp
// PluginProcessor.h
std::array<OttDelayChain, (size_t)maxOttDelayChains> chains;

// PluginProcessor.cpp
// prepareToPlay()
for (size_t i = 0; i < chains.size(); ++i) {
    OttDelayChain& chain = chains[i];
    chain.prepare(spec);
    applyChainParams(chain);
}
// processBlock()
int numActiveChains = getNumActiveChains();
...
for (int i = 0; i < numActiveChains; ++i) {
    chains[(size_t)i].process(context);
}
```

**Why this approach was chosen:** The audio thread must never allocate or free memory. All 7 possible chains are constructed and `prepare()`d once, up front, so changing `numOttDelayChains` at runtime only changes a loop bound rather than resizing a container.

**How it handles edge cases:** `getNumActiveChains()` calls `juce::jlimit(1, maxOttDelayChains, numOttDelayChains)`, so the chain count does not exceed the maximum.

**Performance considerations:**  This trades memory and startup cost for runtime safety. Memory is cheap and paid once in `prepareToPlay()`, while an allocation glitch on the audio thread can cause an audible dropout.

**Potential improvements:** All 7 chains reserve their full internal state even if the user only ever runs 1. Will there be a middle ground for this trade-off?
