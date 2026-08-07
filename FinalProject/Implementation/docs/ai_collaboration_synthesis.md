# AI Collaboration Synthesis

Create `docs/ai_collaboration_synthesis.md` with:

## Development Statistics**
- Total AI interactions: ___
- Code directly from AI: ___%
- Code inspired but modified: ___%
- Concepts learned through AI: [list]

---

## Critical Learning Moments
Document 3-5 instances where AI collaboration led to breakthrough understanding:

### Case 1: `const` vs. `constexpr`
#### Concept 
I wanted to understand the need of `constexpr`.

#### Initial Misunderstanding   
I knew that const and `constexpr` play a similar role: a safety net to prevent you from accidently modifying a variable that is intended to stay the same. But I did not know what exactly is the difference between the two, and why `constexpr` is sometimes preferred over `const`. 

#### AI Clarification
- const = cannot be modified
    - Its value does not have to be known until the program is running
- constexpr = cannot be modified, and its value is known at compile time
    - The variable must be initialized with a value that the compiler can determine during compilation
    - Useful because it can use it in places that require compile-time constants such as an array size
    - Since real-time audio can't allocate on the audio thread, using a fixed-size array avoids the heap allocation. `constexpr` allows values known at compile time to be used for those fixed sizes, letting the compiler determine memory requirements ahead of time.

#### Implementation Result
```cpp
static constexpr int maxOttDelayChains = 10;
```
The maximum number of effect chains must be fixed at compile time, because `std::array`'s size parameter has to be a compile-time constant:
```cpp
std::array<OttDelayChain, (size_t)maxOttDelayChains> chains;
```
Using `std::array` instead of `std::vector` avoids allocation at runtime. But this only works because `maxOttDelayChains` is `constexpr`, which lets the compiler fix the array's size ahead of time instead of computing it while the plugin is running. I assume `const` would still work, but `constexpr` is more expicit in fixing the exact value to the variable.

#### Verification Method 



---

## AI Limitations Discovered
- Where AI suggestions failed for audio programming
- Real-time constraints AI didn't consider
- Incorrect DSP mathematics or approaches

### Limitation 1: Incorrect DSP approach

#### Identified Failure
I prompted AI to produce code for the implementation of `OttDelayChain`, and I noticed an incorrect DSP approach. In my origianl code without the `OttDelayChain` implementation, the processing signal flow was Inupt Gain → OTT → Output Gain → Delay:
```cpp
// Process OTT Compressor
inputGainProcessor.process(context);
ottCompressor.process(context);
outputGainProcessor.process(context);

// Process Delay
... delay loop ...
```
`inputGainProcessor`, `outputGainProcessor` was meant to be part of the DSP of the OTT Compressor, but they did not need to be members of `OttCompressor` because this only had one compressor and one delay. 

The signal flow of the AI generated code was Input Gain → OTT → Delay → Output Gain.
```cpp
inputGainProcessor.process(context);

for (int i = 0; i < numActiveChains; ++i)
    chains[i].process(context);

outputGainProcessor.process(context);
```
This entirely changes the role of the gain parameters of the plugin. It was origianlly meant to be parameters of the OTT Compressor, but with this code, it is a global parameter for the entire chain.

#### Code Change
Now the Gain processors need to be members of `OTTDelayChain`.

Before:
```cpp
class OttDelayChain {
private:
    OttCompressor ottCompressor;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
    ...
public:
    ...
    template <typename ProcessContext>
    void process(const ProcessContext& context) {
        ottCompressor.process(context);
        ...
    }
    ...
}
```

After:
```cpp
class OttDelayChain {
private:
    juce::dsp::Gain<float> inputGainProcessor, outputGainProcessor;
    OttCompressor ottCompressor;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
    ...
public:
    ...
    template <typename ProcessContext>
    void process(const ProcessContext& context) {
        inputGainProcessor.process(context);
        ottCompressor.process(context);
        outputGainProcessor.process(context);
        ...
    }
    ...
}
```

#### What I learned
I pushed back about this to AI and at first it argued that there was nothing wrong. When I pushed back once agin with specific reasoning, it admitted to it. I learned that it is very important to understand your own desgin completely to be able to strongly push back on AI when working with it. Otherwise, your original intention can be easily broken.

---

## Learning Reflection
- How AI assistance evolved throughout project
- Balance achieved between assistance and understanding
- Recommendations for future students
    - Sometimes doesn't name variables logically
    - parameter values may not be appropriate
    - Can be completely wrong sometimes
        - Always verify, push back and doubt its response
    - ChatGPT
        - Better at explaining general concepts in a easier way
        - Less precise
    - Claude
        - Better at explaining concepts in more detail with more precise vocabulary, but this means it can be harder to understand
        - Better at coding in general, but it can over-program sometimes and make things more complicated than it actually is and confuse you