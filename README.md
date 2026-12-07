# Tailform

An 808-style bass instrument (VST3 / AU) built around *motion over the life of a note*. A clean, mono, phase-locked sub carries the weight. On top of it, a wavetable tone layer changes over time: the pitch drifts, the wavetable morphs, the grit swells, and a filter sweeps, each on its own curve. The result can be strange and still hit like an 808.

## Install

Download the latest build from the **Actions** tab (open the newest green run, then scroll to *Artifacts*).

**Windows:** unzip `Tailform-Windows-VST3` and copy the `Tailform.vst3` folder to
`C:\Program Files\Common Files\VST3\`, then rescan plugins in your DAW.

**macOS:** unzip `Tailform-macOS` and copy:
- `Tailform.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
- `Tailform.component` → `~/Library/Audio/Plug-Ins/Components/`

The Mac build isn't notarized. If macOS blocks it, run this once in Terminal:
```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Tailform.vst3 ~/Library/Audio/Plug-Ins/Components/Tailform.component
```

## How it works

| Section | What it does |
|---|---|
| **Motion curves** | Four curves over the note's lifetime: **Pitch Drift**, **Morph** (wavetable position), **Grit** (drive), **Filter** (motion filter frequency). Double-click to add or remove points, drag the diamonds to bend segments, and right-click a point to loop from there. A looped curve gives rhythmic movement inside one held note. The other three curves show faintly behind the one you're editing, so you can line up their timing. |
| **Pitch + Motion** | **Punch** is the 808 pitch drop and **Punch Time** is how fast it falls. **Glide** and **Legato** handle slides. **Drift Amt** scales the pitch-drift curve. **Speed** stretches or squeezes all the curves in time. |
| **Sub** | A clean sine locked in phase to the tone layer. Octave can be 0, -1 or -2. Drive adds warmth. |
| **Tone Layer** | The wavetable layer. **Morph Off** shifts the morph curve. **Low Cut** stops it fighting the sub. **Unison**, **Detune** and **Width** set the spread. |
| **Grit** | **Bite** is a burst of drive right at the attack. **Grit Amt** scales the grit curve. |
| **Motion Filter** | A peak filter, a comb, or both, following the filter curve. **Offset** shifts the whole curve in octaves. |
| **Output** | **Glue** is a soft-clip on the sum. **Mono <** forces everything below that frequency to mono. |

The mod wheel pushes the morph position up, and pitch bend covers ±2 semitones. User presets are saved to `Documents/Tailform/Presets`.

## Build from source

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Tailform_VST3
```
CMake downloads JUCE 8.0.15 automatically. Add `-DTAILFORM_BUILD_TESTS=ON` to build:
- `TailformTest`: a headless test that renders every preset, checks the output, round-trips the saved state, and screenshots the UI.
- `TailformRender`: renders every factory preset to WAV files so you can audition sound changes without a DAW.
