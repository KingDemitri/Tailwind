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

## The top bar

- **Undo / redo** arrows (or Ctrl+Z, Ctrl+Shift+Z / Ctrl+Y): every edit gesture is one step, about 1,000 kept. A project load starts a fresh history.
- **Preset name** opens the browser: search, categories, **favourites** (click the star), and your USER folder. Click to try, double-click to keep.
- **The signal-flow strip** under it shows the processing chain. **Click** a block to jump to its controls, **drag** it to reorder, click its **dot** to switch it on or off. A block **glows** when it is changing the sound. SUB, SPLIT and EQ stay put; **ENV** is the note's envelope: blocks before it work on the raw note (grit stays even as the note fades), blocks after it ring on after the note. The order is saved per scene.

## The top half

| | |
|---|---|
| **Motion curves** | **Pitch**, **Morph**, **Grit**, **Filter**, **Scene** and **Amp** (volume, sub included: reverse swells, gates), drawn over a note's life. Double-click to add or remove a point, drag the diamonds to bend a segment, right-click a point to loop from there. **SHAPE** offers ready-made shapes (rise, fall, reverse swell, decay, gate, wobble). **SYNC** times a curve in beats; **FREE** keeps it running across notes. Views go down to 50 ms for fast pitch wobbles. |
| **Wavetable** | Pick a built-in table (including three FM bass tables), **IMPORT** or drop any file, or **RESAMPLE** the current sound into the custom table and keep processing it. **FILTER** shows the filter's response live; **SCOPE** shows the output and a level meter. **DRAG WAV** drags a rendered note straight into FL. |
| **Scenes** | A scene = the BODY, GRIT, FILTER and TEXTURE settings plus the chain order. A-H choose which scene the knobs edit; the SCENE curve, the Scene macro or **Per note** decides where the sound sits. **Level match** evens out the loudness. |

## Pages

**MAIN:** Pitch + motion (**Punch** below zero swoops *up* into a note), Sub, Body, Grit (**Type**: Classic, **Overdrive L / N / S** in the style of a three-voice Screamer-type pedal, **Muff Fuzz**; plus Tone and Mix; **Split** keeps everything below that frequency clean), Motion filter (Peak, Comb, Low-pass 12/24, High-pass, Band-pass, Notch, **Acid**; **Key Track** makes the filter and comb follow the note), Amp.

**TEXTURE:** the industrial top layer: source (sine, square, saw, noise, wavetable, your sample as grains), fixed or following pitch, shift and ring mod, tuned resonators, fold / crush / soft chop, Generate / Randomize / Nudge.

**LAYERS:** **Noise** inside the body (white, pink, crackle, metallic; can follow the Morph curve; bursts at the note start) and the **Transient** layer: a one-shot punch or click at each note (six built in, or load your own), kept clean or sent through the effects.

**DRIVE:** Grit 2 (a second grit block, any type), Gate, Quality (**HQ** = 4x oversampled grit and amp), Analog, **Amp + Cabinet** (Clean Bass, Rock Bass, Bass Drive (DI), Crunch, High Gain; five cabinets or your own impulse response), and the EQ on everything.

**FX:** Phaser, Chorus, Master (glue, mono below, output), **Delay** (tempo-synced or free, ping-pong, filtered and ducked repeats), Space.

**PLAY:** **Quick filter** (Cutoff / Env Mod / Decay instead of the FILTER curve, for live tweaking), **Ping** (strikes the acid filter at each note), **Accent** (notes above the Accent velocity open the filter more and get louder; accents in a row stack up), **pitch bend range** (up to 48 semitones), the **mod wheel** destination (morph, filter, grit, pitch drop, scene, or a macro), and **four macros** that each move up to three things in either direction.

User presets are saved to `Documents/Tailform/Presets`. The window size is saved with the project.

## Build from source

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Tailform_VST3
```
CMake downloads JUCE 8.0.15 automatically. Add `-DTAILFORM_BUILD_TESTS=ON` to build:
- `TailformTest`: a headless test suite (every preset, saved state, scenes, level matching, import, texture, FX, crossover, instant create/destroy, editor automation, and a click storm across every page with an audio thread running).
- `TailformRender`: renders every factory preset to WAV files.

CI runs the test suite and pluginval (strictness 10, three seeds) on Windows and Linux for every push.
