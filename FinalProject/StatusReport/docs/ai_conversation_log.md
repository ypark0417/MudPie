# AI Conversation Log

## Successful AI Assistance
- Code generation that worked after modification
- Algorithm explanations that clarified concepts
- Debugging suggestions that revealed issues

### Exchange 1: OTT DSP

**Q:** What is the dsp mechanism of an OTT compressor?  

**A:** An OTT compressor is essentially a multiband, upward + downward compressor.

#### Notes:
#### DSP Mental Model
```
Input
  │
  ▼
Crossover Filters
  │
  ├── Low Band ──► Upward + Downward Compression ──┐
  ├── Mid Band ──► Upward + Downward Compression ──┼──► Sum ──► Output
  └── High Band ─► Upward + Downward Compression ──┘
```
#### Algorithm Construction

1. Split the signal into frequency bands (Crossover filter)
    - input → low / mid / high
        - x[n] = x_L[n] + x_M[n] + x_H[n]


2. Envelope detection
    - each band → estimate its current level
        - e[n] = Envelope(|x[n]|)

3. Gain computer
    - envelope → upward/downward compression gain

    1. Downward compression
        1. Compute output level when L_in > T
            - L_out = T + (L_in - T / R)
        2. Compute total gain
            - G_dB = L_out − L_in
        3. Convert dB gain to linear gain
            - g = 10^(G_dB / 20)
        3. Apply gain
            - y[n] = g[n] * [n]
    2. Upward compression
        1. Compute output level when L_in < T
            - L_out = T + (L_in - T) * R
        2. Compute total gain
            - G_dB = L_out - L_in
        3. Convert dB gain to linear gain
            - g = 10^(G_dB / 20)
        4. Apply gain
            - y[n] = g[n] * x[n]

4. Gain application
    - Apply both gain curves to every band

    ```cpp
    float envelope = detector.processSample(std::abs(sample));

    float downwardGain = calculateDownwardGain(envelope);
    float upwardGain   = calculateUpwardGain(envelope);

    float gain = downwardGain * upwardGain;

    float output = sample * gain;
    ```

5. Recombine bands
    - y[n] = y_L[n] + y_M[n] + y_H[n]
   

## Failed AI Attempts
- Suggestions that didn't compile or work
- Misunderstandings about real-time constraints
- Over-engineered solutions

Include at least 5 specific exchanges with code examples.