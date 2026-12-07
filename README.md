# Tailform

An 808-style bass instrument (VST3 / AU) built around *motion over the life of a note*. A clean, mono, phase-locked sub carries the weight. On top of it sit a wavetable **body** and an industrial **texture** layer, both moving on motion curves, and they can morph between up to eight **scenes**: different basses that sound like one, because the foundation never changes.

## Install

Download the latest build from the **Actions** tab (open the newest green run, then scroll to *Artifacts*).

**Windows:** unzip `Tailform-Windows-VST3` and copy the `Tailform.vst3` folder to
`C:\Program Files\Common Files\VST3\` (close FL Studio first), then rescan plugins.

**macOS:** the Mac build runs only on demand, to save Actions minutes: on GitHub open **Actions -> Build -> Run workflow**. Then unzip `Tailform-macOS` and copy:
- `Tailform.vst3` -> `~/Library/Audio/Plug-Ins/VST3/`
- `Tailform.component` -> `~/Library/Audio/Plug-Ins/Components/`

The Mac build isn't notarized. If macOS blocks it, run this once in Terminal:
```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Tailform.vst3 ~/Library/Audio/Plug-Ins/Components/Tailform.component
```

## The top half (always visible)

| | |
|---|---|
| **Motion curves** | **Pitch**, **Morph** (wavetable position), **Grit**, **Filter** and **Scene**, drawn over a note's life. Double-click to add or remove a point, drag the diamonds to bend a segment, and right-click a point to loop from there. **SYNC** times a curve in beats (bars.beats grid, 1/16 snap; hold Shift to place freely). **FREE** keeps a curve running across notes, locked to the song position while FL plays. |
| **Wavetable** | Pick a built-in table, or **IMPORT** (or drop) any file: Serum-style wavetables, single cycles, or any sample. A pitched sample is cut into cycles; a noisy one into its tone colour frame by frame. The table is saved inside the project. |
| **Scenes** | A scene = the BODY, GRIT, FILTER and TEXTURE settings. A-H choose which scene the knobs edit. The SCENE curve, the Scene macro, or **Per note** (velocity / round robin / random) decides where the sound sits; **Glide** smooths each change. **Level match** renders every scene and evens out the loudness. Sub, pitch and amp are shared by all scenes. |

## Pages

**MAIN:** Pitch + motion (**Punch** below zero swoops *up* into a note), Sub, Body, Grit (**Split** keeps everything below that frequency clean), Motion filter (Peak, Comb, Low-pass 12/24, High-pass, Band-pass, Notch), Amp, Output.

**TEXTURE:** the industrial top layer.
- **Source:** Sine, Square, Saw, Noise, Wavetable, or Sample. For Sample, load or drop a file; its pitch is detected and it plays as grains.
- **Pitch:** follows the note, or stays on a fixed root so it drones in key.
- **Inharmonic:** Shift moves every partial by the same number of Hz; Ring is ring modulation at any ratio.
- **Resonators:** octaves, fifths, minor, or the ring modes of a struck metal bar.
- **Destroy and chop:** fold, crush, and a soft beat-locked chop.
- **Envelope:** Sustain, or Hit for a strike on every note.
- **FX Send:** how much of the texture goes through the grit and motion filter.
- **Generate** builds a texture from the loaded sample's character. **Randomize**, **Nudge** and **Undo** let you explore; texture levels are set by rendering, not by formula.

**FX:** Analog (per-note drift, Tape or Transformer saturation on the body and texture), Phaser (free, synced, or following the FILTER curve), Chorus, Space (reverb with pre-delay and **ducking**, which blooms in the gaps between notes), and EQ (shelves, bell, high cut). Phaser, chorus and space never touch the sub.

The mod wheel pushes the morph position up, and pitch bend covers ±2 semitones. User presets are saved to `Documents/Tailform/Presets`. The window size is saved with the project.

## Build from source

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Tailform_VST3
```
CMake downloads JUCE 8.0.15 automatically. Add `-DTAILFORM_BUILD_TESTS=ON` to build:
- `TailformTest`: a headless test suite (every preset, saved state, scenes, level matching, import, texture, FX, crossover, instant create/destroy, editor automation, and a click storm across every page with an audio thread running).
- `TailformRender`: renders every factory preset to WAV files.

CI runs the test suite and pluginval (strictness 10, three seeds) on Windows and Linux for every push.
