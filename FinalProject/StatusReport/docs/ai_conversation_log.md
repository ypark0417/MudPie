# AI Conversation Log

## Successful AI Assistance
- Code generation that worked after modification
- Algorithm explanations that clarified concepts
- Debugging suggestions that revealed issues

### Exchange 1: Understanding OTT DSP

**Prompt:** What is the dsp mechanism of an OTT compressor?  

**Response Summary:** An OTT compressor is essentially a multiband, upward + downward compressor.

#### What I Learned:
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


### Exchange 2: Understanding Feedback Delay DSP

**Prompt:** "Could you outline the dsp mechanism of a delay effect with feedback?"

**Response Summary:** The output of a feedback delay is essentially a mix of the original dry signal and the delayed signal, while a portion of the delayed signal is fed back into the delay buffer to create repeated echoes.

#### What I Learned:
#### Signal Flow
```
                    ┌──────── feedback ────────┐
                    │                          │
Input ──► + ──► Delay Buffer ──► Delayed Signal ──► Output
          ▲
          │
          └──── delayed signal × feedback

Output = dry input + wet delayed signal
```
The core mechanism is that each new value written into the delay line contains both the current input and a scaled version of the previous delayed output.

What goes back into delay buffer:
- buffer[n] = x[n] + d[n] * feedback
    - x[n] = current input sample
    - d[n] = delayed sample read from the delay buffer
    - d[n] gets multiplied by the feedback amount and written back into the delay buffer along with the new input

Final output:
- y[n] = dry * x[n] + wet * d[n]

#### Feedback

Suppose the original input has amplitude 1.0 feedback = 0.5.

Ignoring new input after the first sample:
```
Original:      1.0
1st repeat:    1.0 * 0.5       = 0.5
2nd repeat:    1.0 * 0.5^2     = 0.25
3rd repeat:    1.0 * 0.5^3     = 0.125
4th repeat:    1.0 * 0.5^4     = 0.0625
```
Each repeat's amplitude is the original amplitude multiplied by the feedback amount raised to the power of the repeat number:
- repeatAmplitude = originalAmplitude * decay^(repeat number)

For true feedback, it needs a persistent delay buffer rather than just reading earlier samples from inBuffer.

```cpp
float delayedSample = delayBuffer[channel][readPosition];

float writeSample = inputSample + delayedSample * feedback;

delayBuffer[channel][writePosition] = writeSample;

float outputSample = dry * inputSample + wet * delayedSample;
```

### Exchange 3: Resolving Misleading Error Message

**Prompt:** Why is this error here, when it successfully builds?
```text
'juce_audio_processors/juce_audio_processors.h' file not found
```

**Response Summary:** A VS Code extension's private understanding of your project falling out of sync with reality, not an actual build problem. The red squiggly is coming from the C/C++ extension (cpptools), which has its own separate IntelliSense engine for showing you errors/autocomplete as you type. It does not use your real CMake build to figure out where headers live. It maintains its own private list of include paths, and it's supposed to get that list automatically from CMake Tools. CMake Tools is what knows the true include paths, since JUCE's CMake integration adds `juce_audio_processors` and friends as proper include directories when it configures. When that hookup doesn't fire correctly, cpptools is left with a empty picture of your includes and flags real headers as "not found," even though the actual compiler invoked by CMake finds them just fine and builds successfully.

#### What I Learned:
Resolving misleading error messages due to disconnection between cpptools and CMakle Tools:
1. CMake: Configure -  to make sure a fresh configure has run
2. C/C++: Reset IntelliSense Database — this forces cpptools to throw out its stale cache and re-pull include paths
3. If that doesn't clear it, check `~/Documents/GitHub/MTEC-353_Assignments/.vscode/settings.json` for a line `"C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools"`
    1. If it's missing, add it (comma-separated alongside your existing `cmake.sourceDirectory` line) — this explicitly tells the C/C++ extension "get your include paths from CMake Tools," which is the intended integration
4. Developer: Reload Window


### Exchange 4: Resolving Failed Plugin Scan in DAW

**Prompt:** I have a working plugin in the JUCE AudioPluginHost, but it does not exist in DAWs (Ableton and Logic) even after rescanning. Why is this? Is there something wrong with my CMake Configuration? [Pasted the `CMakeLists.txt` content]

**Response Summary:** 
```cmake
PLUGIN_MANUFACTURER_CODE Juce
PLUGIN_CODE Dem0
```
`Juce` / `Dem0` are the exact literal default values from JUCE's own official CMake example project. This looks like boilerplate that never got changed to something unique. If something else with the identical `Juce` / `Dem0` pair was already registered on your system, the OS/host can end up treating your new build as "the same plugin, already known" rather than a new one.

**Prompt:** I deleted the original `MudPie.vst` and `MudPie.component` files in Finder, changed the code names, then rebuilt it. But now not only it is not appearing in the DAW, it is not in JUCE AuidoPluginHost, and the the `.vst` and `.componet` files are not found in Finder.

Build log:
```log
[main] Building folder: /Users/ypark12/Documents/GitHub/MTEC-353_Assignments/build 
[build] Starting build
[proc] Executing command: /usr/local/bin/cmake --build /Users/ypark12/Documents/GitHub/MTEC-353_Assignments/build --config Debug --target MudPie_All -j 8 --
[build] [  1%] Building VST3 manifest helper for MudPie
[build] -- Configuring done (0.1s)
[build] -- Generating done (0.0s)
[build] -- Build files have been written to: /Users/ypark12/Documents/GitHub/MTEC-353_Assignments/build/vst3_helpers/MudPie
[build] make[4]: warning: jobserver unavailable: using -j1.  Add `+' to parent make rule.
[build] [ 40%] Built target MudPie
[build] [100%] Built target vst3_helper
[build] [ 59%] Built target MudPie_Standalone
[build] [ 59%] Built target MudPie_vst3_helper
[build] [ 80%] Built target MudPie_AU
[build] [100%] Built target MudPie_VST3
[build] [100%] Built target MudPie_All
[driver] Build completed: 00:00:01.645
[build] Build finished with exit code 0
```

**Response Summary:** 
Every line in the log says `Built target X` with no actual compile or link steps in between (no "Building CXX object...", no "Linking CXX shared module..."). The whole build finished in 1.6 seconds. That's Make telling you "nothing needed to be rebuilt, so I did nothing". In CMake Tools, use "Clean Rebuild" instead of plain "Build".

*This solved the issue and the plugin successfully loaded in DAWs.*

#### What I learned
- The problem was that I already had the "Distortion" plugin from class work with the same `PLUGIN_MANUFACTURER_CODE` and `PLUGIN_CODE` with my "MudPie" plugin. This causes the OS/host to bypass the newly added VST since it's cached under the same ID as the existing plugin. The solution is to change the code names to a unique one.
- When the build log does not show the specific steps between the "Built target X" log, it means it did not make any changes. The solution to this is to use "CMake: Clean Rebuild".




---


## Failed AI Attempts
- Suggestions that didn't compile or work
- Misunderstandings about real-time constraints
- Over-engineered solutions

Include at least 5 specific exchanges with code examples.

### Exchange 1: Failed Suggestion for CMake Configuration Error

**Prompt:** [Pasted the entire configuration fail output] Help me with this CMake configuration fail. Why is this happening?

<img src="screenshots/cmake-configuration-fail.png" width="800">

**Response Summary:** This is a local Android SDK configuration issue on the user's Mac. The error is straightforward: Gradle can't find the Android SDK because neither the `ANDROID_HOME` environment variable nor a `sdk.dir` entry in `local.properties` is set. The SDK isn't installed yet, so `ANDROID_HOME` would just point at nothing right now. Install Android Studio, let its Setup Wizard install a sensible default SDK, then let it auto-detect the exact missing pieces when it opens one of these projects.

*I thought is suggestion was suspicious because we never had to download Android Studio in class for CMake configuration.*

**Prompt:** Is the install absolutely necessary, because I never had to do this before? To be more precise, I configure and build with cmake tools extension, through command + shift + P. 

**Response Summary:** That clears it up a lot, and confirms the theory: CMake Tools and this Gradle error are two completely separate systems in VS Code that don't talk to each other. The CMake Tools extension only ever runs CMake. It has no code path that invokes Gradle, ever. So this Gradle/Android output almost certainly isn't coming from your CMake Tools "Configure" command at all. It's a separate background process (the Java extension's Gradle auto-import) that happens to be running/logging at the same time, landing in a different Output panel that you're currently looking at.

In VS Code, open the Output panel. There's a dropdown in the top-right of that panel, click it. You'll see multiple channels listed, likely including something like "CMake/Build," or "Gradle for Java". Select the CMake-named channel specifically (not the Gradle one) and look at what it says after you run "CMake: Configure" again.

*I noticed that I was in the "Gradle for Java" channel instead of "CMake/Build" in the Output panel.*

**Prompt:** In Cmake/Build, it says: `[main] Configuring project: MTEC-353_Assignments`.

**Response Summary:** That "MTEC-353_Assignments" project name is the real clue here, and it points at something different from an Android SDK problem entirely. Your whole class repo apparently has a separate JUCE copy inside every single week's assignment folder. If CMake Tools reports the project name as "MTEC-353_Assignments" rather than a specific project folder, that suggests VS Code currently has the entire repo root open as its workspace folder. CMake Tools is trying to configure a `CMakeLists.txt` at that top level and or getting confused about which one to use among many. In VS Code, Open exactly that `src` folder with the one containing `CMakeLists.txt` directly inside it, not `FinalProject` or the repo root.

**Prompt:** Is there a way that I can still configure properly in the repo root, because I have done it before.

**Response Summary:** 
1. Create/open the workspace settings file
    ```bash
    mkdir -p ~/Documents/GitHub/MTEC-353_Assignments/.vscode
    open -e ~/Documents/GitHub/MTEC-353_Assignments/.vscode/settings.json
    ```
    If that file already exists with content, this just opens it in TextEdit. Don't overwrite what's there, just add into the JSON object.

2. Add the `cmake.sourceDirectory` setting
    If the file is empty, paste this in:
    ```json
    {
    "cmake.sourceDirectory": "${workspaceFolder}/FinalProject/StatusReport/src"
    }
    ```
    If it already has other settings in it, just add the `"cmake.sourceDirectory": "${workspaceFolder}/FinalProject/src"` line as another entry inside the existing `{ }`, with a comma separating it from the line before it. Save and close.

3. Reload and reconfigure

*The last suggestion solved the configuration fail.*

#### What I Learned:
- The failed suggestion was partly my fault because my question was not specific enough. As soon as I specified my configuration method, it started to produce better answers.
- It is very impoartant to verify every suggestion from AI, and push back on its suggestion since it can be completely wrong.
- The real problem was that VS Code had the entire `MTEC-353_Assignments` repo open as its workspace, so CMake Tools defaulted to configuring the repo root instead of the actual project. Having every week's assignment each with its own bundled JUCE copy in scope caused VS Code's Java extension to spam unrelated "Android SDK not found" errors from JUCE's example projects. Adding `.vscode/settings.json` with `cmake.sourceDirectory` pointing at the correct subfolder fixed the issue by telling CMake Tools exactly which project to configure, regardless of what's open in the workspace.

