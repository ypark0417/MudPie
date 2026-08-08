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
- CPU usage at various buffer sizes
- Memory footprint
- Optimization attempts and results
- Profiling data (if available)

### CPU Usage
### Memory footprint
### Optimization
- 
### Profiling data

---

## Testing Strategy
- Unit tests implemented
- Audio quality verification methods
- Edge case handling
- Performance benchmarks

- Separate testing for each effect

### Test 6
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
**Test Executed:** This was a test with the entire chain, checking if all the parameter ranges were valid.
**Test Audio Results:** 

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