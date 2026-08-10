# AI Collaboration Synthesis

## Development Statistics
- Total AI interactions: 119
- Code directly from AI: 26%
- Code inspired but modified: 70%
- Concepts learned through AI:
    - OTT Compressor algorithm
    - Feedback Delay algorithm
    - Limiter algorithm
    - `juce::dsp::DelayLine`
    - `juce::dsp::LinkwitzRileyFilter`
    - `juce::dsp::BallisticsFilter`
    - `juce::SmoothedValue`
    - `juce::dsp::Gain`
    - `const` vs. `constexpr`
    - Relationship between GUI & Audio Thread
    - How to use Activity Monitor and XCode to test performance metrics
    - Optimization strategies
    - Ternary operator (`? :`)

---

## Critical Learning Moments

### Exchange 1: `const` vs. `constexpr`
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
I tested with a made up fuction below to verify if `const` and `constexpr` would compile with unknown value.
```cpp
void function(int runtimeValue) {
    static const int a(runtimeValue);
    static constexpr int b(runtimeValue);
}
```
There were one error message and one warning in total:
1. error: constexpr variable 'b' must be initialized by a constant expression
2. warning: no previous prototype for function 'function' [-Wmissing-prototypes]

The warning here is obvious because the function was defined without first declaring it, and it is unrelated to `const` or `constexpr`. The error shows `constexpr` variable `b` fails to compile because `runtimeValue` isn't known until runtime. There is no error message about `const` variable `a`. This indicates that it compiles fine since `const` does not need to know the value at compile time.


### Exchange 2: DelayLine Parameter Smoothing
#### Concept
I wanted to understand why the output of my plugin produced such harsh artifacts (`test_9_piano_mudpie_delayTimeAutomation1.wav`).

#### Initial Misunderstanding 
I thought `juce::dsp::DelayLine::setDelay()` automatically smoothed changes to the delay time parameter.

#### AI Clarification
The main reason behind the harsh artifacts: the delay read position jumps instantly, with no interpolation between old and new position.

```cpp
void setDelayTime(float newDelayTime)  {
    float maxDelayMs = (float)(maxDelayTimeSeconds * 1000.0);
    delayTime = juce::jlimit(0.0f, maxDelayMs, newDelayTime);
    delayLine.setDelay((float)(delayTime * 0.001 * currentSampleRate));
}
```
- `delayLine.setDelay()` immediately moves the read position to a new point in the circular buffer. It does not smoothly transition from the old position to the new one. This means the next sample can suddenly come from a completely different part of the audio, creating a sudden change in the waveform. This discontinuity can produce an audible click.

#### Implementation Result
Added smoothing:
```cpp
class OttDelayChain {
private:
    ...
    static constexpr double delaySmoothingSeconds = 0.02;   // 20ms glide
    juce::SmoothedValue<float> delayTimeSmoothed;
    ...
public:
    ...
    void setDelayTime(float newDelayTime)  {
        float maxDelayMs = (float)(maxDelayTimeSeconds * 1000.0);
        delayTime = juce::jlimit(0.0f, maxDelayMs, newDelayTime);
        // Set the new target in samples so the smoother moves toward it gradually
        delayTimeSmoothed.setTargetValue((float)(delayTime * 0.001 * currentSampleRate));
    }
    ...
};
```

#### Verification Method 
In the JUCE documentation, under "juce::dsp::DelayLine< SampleType, InterpolationType > Class Template Reference", it explicitly mentions: "If you intend to change the delay in real time, you may want to smooth changes to the delay systematically using either a ramp or a low-pass filter."

I have conducted a test (Test 10) with delay time smoothing implemented, and the output (`test_10_piano_mudpie_delayTimeAutomation_smoothed.wav`) was much cleaner without the artifacts.


### Exchange 3: Relationship between GUI & Audio Thread
#### Concept
I wanted to gain a more precise understanding of the relationship between the GUI thread and audio thread.

#### Initial Misunderstanding 
I initially thought the slider value flowed from the GUI thread to the audio thread as one continuous sequence as below:
1. [GUI] Sliders and Listner are initialized with processor's default values
2. [GUI] User drags a GUI knob
3. [GUI] Listener writes the slider value to the processor's public member variable
4. [Audio] The value is clamped through setters or is passed through
5. [Audio] The clamped value gets pushed to the DSP object 
6. [Audio] The DSP object processes the audio block

#### AI Clarification
The sequential processing is true within each thread, but they are two independent loops running concurrently on separate threads, at their own unrelated rates:
- The GUI thread only runs steps 1–3 when the user actually moves a knob. (Irregular)
- The audio thread runs steps 4–6 continuously, driven entirely by the host calling `processBlock()` every buffer. (Regular)

#### Implementation Result
The code stayed the same, but I gained a more precise understanding of how the two threads run concurrently and communicate with each other.

#### Verification Method
I set up a debug logging statment at the top of the `processBlock()` and another at the top of the `sliderValueChanged()`, as shown below:
```cpp
void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages) {
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    DBG("Audio thread: " << juce::String((juce::pointer_sized_int) juce::Thread::getCurrentThreadId()));
    ...
}
```
```cpp
void AudioPluginAudioProcessorEditor::sliderValueChanged (juce::Slider *slider) {
    juce::ignoreUnused(slider);

    DBG("GUI thread: " << juce::String((juce::pointer_sized_int) juce::Thread::getCurrentThreadId()));
    ...
}
```
Then I ran the debugger with CMake: Debug, and dragged the `delayTimeSlider`. The debug console showed:
```console
766 Audio thread: 123145317703680
10 GUI thread: 140704588484992
2 Audio thread: 123145317703680
325 Audio thread: 123145317703680
GUI thread: 140704588484992
...
```
The "Audio thread" and "GUI thread" lines print two different thread ID numbers (123145317703680 vs 140704588484992), confirming they run on two distinct threads. The Audio thread line repeats continuously throughout playback (766 times before any interaction), while the GUI thread is only fired when dragging the slider.

---

## AI Limitations Discovered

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

The way I used AI assistance changed as I became more familiar with using it and the material that I was using it for. At first, I asked a lot of conceptual questions about DSP algorithms because I needed to understand how they worked before I could imagine implementing them. In the middle of the project, I used AI more for debugging and figuring out why something was not working. Later, my questions were focused more on specific things I wanted to implement, such as parameter smoothing. I also started to doubt it and push back on its answers more after noticing its mistakes. I learned to be more specific about exactly what I was confused about or what was not working when prompting to increase efficiency. I also made a habit of reading through the code and understanding it before using it, and modify it to make it easier for me to understand instead of directly copying and pasting it. This helped me maintain a balance between AI assistance and understanding the code myself.

For future students, I would recommend asking specific questions and giving as much relevant context as possible, with clear intention. The more clearly you explain what you are trying to do and what you are confused about, the more useful the response tends to be. I also recommend not simply copying and pasting AI-generated code. Even typing the code yourself can make you slow down and think about what each part is doing. Most importantly, always verify the answers and question them. AI is weak in choosing readable variable names, giving appropriate parameter values, and understanding the audio part of things, it can even be completely wrong.

I found that ChatGPT (GPT-5.6 Luna) was better at explaining general concepts in an easier way, while Claude (Sonnet 5) was better at explaining concepts with more detailed and precise vocabulary, although that could sometimes make it harder to follow. Claude also seemed stronger at coding, but it sometimes over-programmed things and made simple solutions more complicated than they needed to be. I think AI can be very helpful if you use it wisely. Understanding its weakness and learning to question it is just as important as learning how to use it.
