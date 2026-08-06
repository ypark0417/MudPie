# AI Collaboration Synthesis

Create `docs/ai_collaboration_synthesis.md` with:

## Development Statistics**
- Total AI interactions: ___
- Code directly from AI: ___%
- Code inspired but modified: ___%
- Concepts learned through AI: [list]

## Critical Learning Moments**
Document 3-5 instances where AI collaboration led to breakthrough understanding:

### `const` vs. `constexpr`
**Concept:**   
The need for `constexpr`

**Initial Misunderstanding:**   
I knew that const and `constexpr` play a similar role: a safety net to prevent you from accidently modifying a variable that is intended to stay the same. But I did not know what exactly is the difference between the two, and why `constexpr` is sometimes preferred over `const`. 

**AI Clarification:**   
- const = cannot be modified
    - Its value does not have to be known until the program is running
- constexpr = cannot be modified, and its value is known at compile time
    - The variable must be initialized with a value that the compiler can determine during compilation
    - Useful because it can use it in places that require compile-time constants such as an array size
    - Since real-time audio can't allocate on the audio thread, using a fixed-size array avoids the heap allocation. `constexpr` allows values known at compile time to be used for those fixed sizes, letting the compiler determine memory requirements ahead of time.

**Implementation Result:**
```cpp
static constexpr int maxOttDelayChains = 10;
```
The maximum number of effect chains must be fixed at compile time, because `std::array`'s size parameter has to be a compile-time constant:
```cpp
std::array<OttDelayChain, (size_t)maxOttDelayChains> chains;
```
Using `std::array` instead of `std::vector` avoids allocation at runtime. But this only works because `maxOttDelayChains` is `constexpr`, which lets the compiler fix the array's size ahead of time instead of computing it while the plugin is running. I assume `const` would still work, but `constexpr` is more expicit in fixing the exact value to the variable.

**Verification Method:**   




## AI Limitations Discovered**
- Where AI suggestions failed for audio programming
- Real-time constraints AI didn't consider
- Incorrect DSP mathematics or approaches

## Learning Reflection**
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