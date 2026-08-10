# User Manual

## Overview

### MudPie
*Devour it!*

#### Description
MudPie is a real-time audio effect plugin designed to simplify the "mud pie" sound design technique, based on stacking multiple OTT compressors and delays. Instead of manually creating and managing many individual effect chains, users can build multiple stages of OTT -> Delay processing within a single plugin. The plugin also includes a limiter after the chain to prevent excessive output levels.

#### Key Features
- OTT: 3-band (Low/Mid/High) upward + downward compression per band, mirroring Xfer OTT's control set
- Feedback delay with wet/dry mix, per chain
- 1-7 chainable OTT -> Delay units in series
- Output limiter
- Real-time safe

#### Audio Processing Capabilities
- Mono or stereo
- Sample-rate adapts to whatever the host provides
- Zero reported latency
- 4-second reported tail length
- 32-bit float processing throughout

---

## Installation

### System requirements
- CMake ≥ 3.22
- JUCE as a subdirectory at `src/JUCE`
- A C++ compiler with C++17 support
- A DAW/host supporting AU, VST3, or Standalone app

### Build instructions
1. Make sure JUCE is present at `src/JUCE` relative to the project root.
2. Configure from project root `Implementation`
   ```bash
      cmake -B build
   ```
3. Build. This builds three targets: `MudPie_VST3`, `MudPie_AU`, `MudPie_Standalone`, plus the `AudioPluginHost`.
   ```bash
      cmake --build build
   ```

### Troubleshooting common build issues
- **`add_subdirectory(src/JUCE)` fails:** JUCE isn't present at `src/JUCE`. Create a symbolic link or clone under `src`.

---

## Usage Guide

### Quick start
1. Load the plugin on a track
2. Load an audio file on the track
3. Press play

### Parameters

<img src="docs/images/mudpie_gui.png" width=600>

#### Default Values
| Section | Parameter | Default |
|---|---|---|
| OTT | Depth | 1.0 |
| OTT | Time | 1.0 |
| OTT | Upward | 0.3 |
| OTT | Downward | 0.5 |
| OTT | Low/Mid/High Gain | 0 dB each |
| OTT | In/Out Gain | 0 dB each |
| Delay | Time | 350 ms |
| Delay | Feedback | 0.5 |
| Delay | Mix | 0.5 |
| Chain | Count | 3 |
| Limiter | Threshold | −1 dB |
| Limiter | Release | 50 ms |

#### Description
| Parameter | Range | Unit | Perceptual effect |
|---|---|---|---|
| Depth | 0-1 | macro | 0 = bypassed, 1 = full up/down compression strength |
| Time | 0-1 | macro | 0 = fast (1 ms attack / 40 ms release), 1 = slow (30 ms attack / 250 ms release) |
| Upward | 0-1 | macro | How hard quiet content gets pulled up toward threshold (maps to a 1-10 : 1 ratio) |
| Downward | 0-1 | macro | How hard loud content gets pulled down toward threshold (maps to a 1-10 : 1 ratio) |
| Low/Mid/High Gain | -24 to 24 | dB | Level of each band after compression, before recombination |
| In / Out Gain | -24 to 24 | dB | Gain staging before/after the OTT compressor, per chain |
| Delay Time | 0-4000 | ms | Spacing between echoes |
| Feedback | 0-0.9 | ratio | How many times an echo repeats before dying out |
| Mix | 0-1 | ratio | Blend between dry input and wet delayed signal |
| Chain Count | 1-7 | integer | How many OTT->Delay units run in series |
| Limiter Threshold | -24 to 0 | dB | Output ceiling |
| Limiter Release | 1-500 | ms | How fast gain reduction relaxes after a peak |

### Input/output specifications
- Mono or stereo
   - Input channel layout must match output layout
- Any sample rate
- Buffer size less than or equal to 32 might produce unwanted artifacts

### GUI navigation
- **Row 1 (top): OTT Compressor**
   - Depth, Time, Upward, Downward, Low Gain, Mid Gain, High Gain, In Gain, Out Gain
- **Row 2: Feedback Delay**
   - Delay Time, Feedback, Mix
- **Row 3: OTT -> Delay Chain**
   - Chain count
- **Row 4 (bottom): Limiter**
   - Threshold, Release

---

## Examples

### Basic Use Case
1. Used as sound enhancer: Load the plugin on any audio track with default settings, and change the chain count to 1, feedback to 0, with delay time less than 30 ms.
2. Used as mud pie maker: Load the plugin on any audio track with default settings, press play, slowly adjust the Delay Time knob.

### Advanced Features
- Play with the Upward / Downward knobs. Upward enhances the quieter sounds, Downward pushes down louder sounds.
- Play with the Low Gain / Mid Gain / High Gain knobs to control frequency content.
- Play with delay time and feedback amount to create interesting sounds.

### Audio demos
These demos all used the same [input audio file](../StatusReport/audio/input/piano.wav), and each was recorded live in a signle cue.
- [Used as sound enhancer](audio/demos/demo_1_soundEnhancer.wav)
- [Used as mud pie maker](audio/demos/demo_2_mudPie.wav)
- [Used creatively](audio/demos/demo_3_creative.wav)

---

## Known Limitations**

#### Limiter Behavior
- The limiter (`juce::dsp::Limiter`) has a fixed ratio and very fast, non-adjustable attack.
- `Threshold` acts as your ceiling and `Release` is your only shaping control.
- There's no lookahead, so it is not a true brickwall limiter. Since gain reduction is applied after level detection, very fast transients can briefly overshoot the threshold before the limiter catches up.

#### On/off Behavior
- Stopping and restarting the plugin doesn't clear the delay's feedback buffer, so old echoes keep ringing into the new playback instead of starting fresh.

#### UI Limitations
- Double-clicking a knob doesn't reset it to its default value.
- Sliders only show a value popup while dragging. There is no way to type an exact number.
- Can improve aesthetically.

#### No Smoothing on Chain Count
- Changing the chain count changes the active loop bound instantly, with no crossfade between the old and new chain set. This causes audible clicks or brief dropouts.

#### Performance
- CPU usage scales directly with chain count.
- CPU usage is very high when chain count is set to maximum (7).

### Future improvement areas
- Reset delay feedback state when plugin turns off.
- Allow double-click to default-value for sliders
- Allow typed value entry to sliders
- Smooth chain-count changes to remove clicks/dropouts
- Investigate how to lower CPU usage especially on high chain counts
- Custom design for more visually polished GUI
- Preset save/load system
- Enable MIDI control
