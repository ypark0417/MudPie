### Part C: Design Document (DESIGN.md) Requirements 

Create technical documentation for developers:

#### Required Sections:

**1. Architecture Overview**
- System diagram showing component relationships
- Threading model (audio thread vs. GUI thread)
- Class hierarchy with UML or pseudocode
- Design patterns employed (observer, factory, etc.)

**2. DSP Implementation**
- Core algorithms with mathematical notation
- Block diagrams of signal flow
- Optimization techniques used
- Latency and buffer management strategies

**3. Key Technical Decisions**

```markdown
**Decision:** Used circular buffer for delay line
**Alternatives Considered:** Vector with modulo indexing
**Rationale:** O(1) read/write, cache-friendly access pattern
**Trade-offs:** Fixed maximum delay time
```

Include at least 5 significant decisions.

**4. Performance Analysis**
- CPU usage at various buffer sizes
- Memory footprint
- Optimization attempts and results
- Profiling data (if available)

**5. Testing Strategy**
- Unit tests implemented
- Audio quality verification methods
- Edge case handling
- Performance benchmarks

- Separate testing for each effect

#### Test 6
**Test Executed:** This was a test with only the limiter. Intentionally increase the input gain to +5.0 dB, so it was peaking at +4.99 dB, resulting in clipping artifacts. The audio before the limiter: `test_6_limiter_before.wav`
**Test Audio Results:** `test_6_limiter_after.wav` It was confirmed in the DAW that it was no longer peaking above 0 dB, and the clipping artifacts were no longer audible.

**6. Code Walkthrough**
Select 2-3 critical code sections and explain:
- Why this approach was chosen
- How it handles edge cases
- Performance considerations
- Potential improvements