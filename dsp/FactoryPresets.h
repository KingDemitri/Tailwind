// Tailform — factory presets (shared by the plugin and the offline renderer)
#pragma once
#include "Engine.h"
#include <string>

namespace tf {

struct FactoryPreset { std::string category, name; Params p; };

inline std::vector<FactoryPreset> factoryPresets()
{
    std::vector<FactoryPreset> v;
    auto add = [&](const char* cat, const char* name, const Params& p) { v.push_back({ cat, name, p }); };

    // ---------------- TAIL MOTION ----------------
    {
        Params p;
        p.table = 0; p.punchSemis = 7; p.punchTime = 0.05f;
        p.drift = Lane{ {0.0f, 0}, {0.15f, 0}, {2.0f, -4.0f, -1.5f}, {3.6f, 0.0f, 1.5f} };
        p.morph = Lane{ {0.0f, 0.15f}, {1.5f, 0.75f, -1}, {3.6f, 0.25f, 1} };
        p.filterMode = FilterMode::Peak;
        p.filterHz = Lane{ {0.0f, 240}, {2.2f, 110, -1}, {3.6f, 280, 1} };
        p.filterQ = 6; p.filterGain = 3;
        p.drive = Lane{ {0, 0.25f} }; p.bite = 0.5f;
        p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 6; p.width = 0.6f;
        p.sustain = 0.75f; p.decay = 3.0f; p.release = 0.25f; p.glue = 0.35f;
        add("TAIL MOTION", "Breathing Tail", p);
    }
    {
        Params p;
        p.table = 4; p.punchSemis = 9; p.punchTime = 0.04f;
        p.drift = Lane{ {0.0f, 0}, {0.2f, 0}, {2.0f, -3.0f, -1.5f}, {3.6f, 0.0f, 1.5f} };
        p.morph = Lane{ {0.0f, 0.5f}, {3.6f, 0.2f} };
        p.filterMode = FilterMode::Comb; p.combFb = 0.7f;
        p.filterHz = Lane{ {0.0f, 160}, {1.8f, 70, -1}, {3.6f, 190, 1} };
        p.drive = Lane{ {0, 0.2f} }; p.bite = 0.4f;
        p.toneLevel = 0.5f; p.unison = 3; p.detuneCents = 5; p.width = 0.8f;
        p.sustain = 0.75f; p.decay = 3.0f; p.release = 0.25f; p.glue = 0.35f;
        add("TAIL MOTION", "Comb Breath", p);
    }
    {
        Params p;
        p.table = 3; p.punchSemis = 10; p.punchTime = 0.05f;
        p.drift = Lane{ {0.0f, 0}, {0.3f, 0}, {3.5f, -7.0f, -2.0f} };      // sinks and stays down
        p.morph = Lane{ {0.0f, 0.05f}, {3.0f, 0.9f, -1.5f} };               // folds open as it sinks
        p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 600}, {3.0f, 180, -1} };
        p.filterQ = 4; p.filterGain = 2;
        p.drive = Lane{ {0, 0.1f}, {3.0f, 0.4f} }; p.bite = 0.3f;
        p.toneLevel = 0.5f; p.unison = 3; p.detuneCents = 7; p.width = 0.7f;
        p.sustain = 0.8f; p.decay = 4.0f; p.release = 0.3f; p.glue = 0.4f;
        add("TAIL MOTION", "Sinking Fold", p);
    }
    {
        Params p; // looping lanes = rhythmic motion inside a held note
        p.table = 5; p.punchSemis = 6; p.punchTime = 0.04f;
        // beat-synced: holds for 1 beat, then an 1/8-note open/close that repeats, locked to the song
        p.morph = Lane{ {0.0f, 0.2f}, {1.0f, 0.2f}, {1.5f, 0.9f, -2}, {2.0f, 0.2f, 2} };
        p.morph.loop = true; p.morph.loopStart = 1; p.morph.sync = true;
        p.filterMode = FilterMode::Peak;
        p.filterHz = Lane{ {0.0f, 250}, {1.0f, 250}, {1.5f, 900, -2}, {2.0f, 250, 2} };
        p.filterHz.loop = true; p.filterHz.loopStart = 1; p.filterHz.sync = true;
        p.filterQ = 5; p.filterGain = 2.5f;
        p.drive = Lane{ {0, 0.35f} }; p.bite = 0.4f;
        p.toneLevel = 0.6f; p.unison = 3; p.detuneCents = 9; p.width = 0.8f;
        p.sustain = 0.85f; p.decay = 3.0f; p.release = 0.15f; p.glue = 0.45f;
        add("TAIL MOTION", "Looping Tail", p);
    }

    // ---------------- 808 ----------------
    {
        Params p;
        p.table = 0; p.morph = Lane{ {0, 0.6f} };
        p.punchSemis = 12; p.punchTime = 0.045f;
        p.bite = 1.0f; p.biteTime = 0.06f; p.drive = Lane{ {0, 0.05f} };
        p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 500} }; p.filterQ = 3; p.filterGain = 2;
        p.toneLevel = 0.45f; p.unison = 1;
        p.sustain = 0.45f; p.decay = 1.8f; p.release = 0.1f; p.glue = 0.3f; p.glideTime = 0.07f;
        add("808", "Bite 808", p);
    }
    {
        Params p;
        p.table = 0; p.morph = Lane{ {0, 0.3f} };
        p.punchSemis = 14; p.punchTime = 0.035f; p.bite = 0.25f; p.drive = Lane{ {0, 0.0f} };
        p.filterMode = FilterMode::Off; p.toneLevel = 0.15f; p.unison = 1;
        p.subDrive = 0.25f; p.sustain = 0.55f; p.decay = 2.2f; p.release = 0.12f; p.glue = 0.25f;
        add("808", "Clean Boom", p);
    }
    {
        Params p;
        p.table = 5; p.morph = Lane{ {0, 1.0f}, {0.3f, 0.0f, 2.0f} };       // sync sweeps shut on the hit
        p.punchSemis = 10; p.punchTime = 0.04f; p.bite = 0.5f; p.drive = Lane{ {0, 0.15f} };
        p.filterMode = FilterMode::Off; p.toneLevel = 0.5f; p.unison = 3; p.detuneCents = 5; p.width = 0.5f;
        p.sustain = 0.5f; p.decay = 2.0f; p.release = 0.1f; p.glue = 0.35f;
        add("808", "Sync Snap 808", p);
    }

    // ---------------- ROLLERS & REESE ----------------
    {
        Params p;
        p.table = 1; p.morph = Lane{ {0, 0.7f} };
        p.punchSemis = 2; p.punchTime = 0.02f; p.bite = 0.2f;
        p.drive = Lane{ {0, 0.35f} }; p.filterMode = FilterMode::Off;
        p.toneLevel = 0.7f; p.unison = 5; p.detuneCents = 12; p.width = 1.0f;
        p.sustain = 0.9f; p.decay = 1.0f; p.release = 0.06f; p.glue = 0.5f; p.legato = false;
        add("ROLLERS & REESE", "Tube Roller", p);
    }
    {
        Params p;
        p.table = 6; p.morph = Lane{ {0, 0.45f} };
        p.punchSemis = 3; p.punchTime = 0.03f; p.bite = 0.2f; p.drive = Lane{ {0, 0.2f} };
        p.filterMode = FilterMode::Peak;
        p.filterHz = Lane{ {0, 300}, {2.0f, 1200, -1}, {4.0f, 300, 1} }; p.filterHz.loop = true; p.filterHz.loopStart = 0;
        p.filterQ = 3; p.filterGain = 1.5f;
        p.toneLevel = 0.55f; p.unison = 7; p.detuneCents = 18; p.width = 1.0f;
        p.sustain = 0.9f; p.decay = 2.0f; p.release = 0.2f; p.glue = 0.4f; p.glideTime = 0.12f;
        add("ROLLERS & REESE", "Reese Tail", p);
    }

    // ---------------- GRIT & INDUSTRIAL ----------------
    {
        Params p;
        p.table = 2; p.morph = Lane{ {0, 0.5f}, {0.4f, 0.85f} };
        p.punchSemis = 5; p.punchTime = 0.03f; p.bite = 0.6f;
        p.drive = Lane{ {0, 0.5f} }; p.toneLowCut = 50;
        p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 900}, {0.3f, 350} }; p.filterQ = 2; p.filterGain = 1.5f;
        p.toneLevel = 0.8f; p.unison = 3; p.detuneCents = 4; p.width = 0.5f;
        p.sustain = 0.7f; p.decay = 1.2f; p.release = 0.05f; p.glue = 0.6f; p.legato = false;
        add("GRIT & INDUSTRIAL", "Square Grind", p);
    }
    {
        Params p;
        p.table = 8; p.morph = Lane{ {0, 0.2f}, {2.0f, 0.8f, -1} };
        p.punchSemis = 8; p.punchTime = 0.04f; p.bite = 0.5f;
        p.drift = Lane{ {0.0f, 0}, {0.2f, 0}, {2.5f, -3.0f, -1.5f} };
        p.drive = Lane{ {0, 0.4f} };
        p.filterMode = FilterMode::PeakComb; p.combFb = 0.55f;
        p.filterHz = Lane{ {0, 220}, {2.5f, 95, -1} }; p.filterQ = 5; p.filterGain = 2;
        p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 6; p.width = 0.7f;
        p.sustain = 0.75f; p.decay = 3.0f; p.release = 0.2f; p.glue = 0.5f;
        add("GRIT & INDUSTRIAL", "Metal Sag", p);
    }
    {
        Params p;
        p.table = 3; p.morph = Lane{ {0, 0.3f}, {0.25f, 0.3f}, {0.375f, 1.0f, -2}, {0.5f, 0.3f, 2} };
        p.morph.loop = true; p.morph.loopStart = 1; p.morph.sync = true; p.morph.freeRun = true; // 1/16 snarl locked to the song
        p.punchSemis = 6; p.punchTime = 0.03f; p.bite = 0.5f; p.drive = Lane{ {0, 0.45f} };
        p.filterMode = FilterMode::Off; p.toneLevel = 0.6f; p.unison = 3; p.detuneCents = 8; p.width = 0.8f;
        p.sustain = 0.85f; p.decay = 2.0f; p.release = 0.1f; p.glue = 0.55f;
        add("GRIT & INDUSTRIAL", "Fold Snarl", p);
    }

    // ---------------- SLIDES & FORMANT ----------------
    Params slide;
    slide.table = 7; slide.morph = Lane{ {0, 0.1f}, {1.6f, 1.0f, -1} };
    slide.punchSemis = 4; slide.punchTime = 0.04f; slide.bite = 0.3f;
    slide.drive = Lane{ {0, 0.25f} };
    slide.filterMode = FilterMode::Peak; slide.filterHz = Lane{ {0, 300}, {1.6f, 900, -1} };
    slide.filterQ = 4; slide.filterGain = 2;
    slide.toneLevel = 0.6f; slide.unison = 5; slide.detuneCents = 10; slide.width = 1.0f;
    slide.sustain = 0.8f; slide.decay = 2.5f; slide.release = 0.15f; slide.glue = 0.4f; slide.glideTime = 0.1f;
    add("SLIDES & FORMANT", "Slide Formant", slide);
    { Params q = slide; q.morph = Lane{ {0, 0.5f} }; q.filterMode = FilterMode::Off; add("SLIDES & FORMANT", "Slide Wide", q); }
    { Params q = slide; q.table = 0; q.morph = Lane{ {0, 0.2f}, {1.6f, 0.7f, -1} }; q.filterHz = Lane{ {0, 250}, {1.6f, 150, -1} };
      add("SLIDES & FORMANT", "Slide Grit", q); }

    // ---------------- MOVEMENT (scenes) ----------------
    // A scene changes the body + its grit/filter; the sub, pitch and amp stay the shared foundation.
    auto scene = [](const Params& base, auto change) { Params q = base; change(q); return patchFromParams(q); };
    {
        Params p; // four timbres, morphing continuously over 2 bars, locked to the song
        p.table = 0; p.morph = Lane{ {0, 0.45f} }; p.punchSemis = 7; p.punchTime = 0.06f;
        p.drive = Lane{ {0, 0.3f} }; p.bite = 0.4f; p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 7; p.width = 0.7f;
        p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 350} }; p.filterQ = 4; p.filterGain = 2;
        p.sustain = 0.85f; p.decay = 2.5f; p.release = 0.2f; p.glue = 0.4f;
        p.sceneCount = 4;
        p.scenes[1] = scene(p, [](Params& q) { q.table = 3; q.morphOffset = 0.25f; q.filterMode = FilterMode::Comb; q.combFb = 0.55f; q.filterOffsetOct = -0.8f; });
        p.scenes[2] = scene(p, [](Params& q) { q.table = 8; q.morphOffset = 0.3f; q.filterQ = 9; q.filterGain = 3.5f; q.filterOffsetOct = 1.2f; });
        p.scenes[3] = scene(p, [](Params& q) { q.table = 7; q.morphOffset = 0.4f; q.driveAmount = 0.6f; q.filterOffsetOct = 0.6f; });
        p.sceneLane = Lane{ {0, 0}, {4, 1, -1}, {8, 0, 1} }; p.sceneLane.loop = true; p.sceneLane.sync = true; p.sceneLane.freeRun = true;
        add("MOVEMENT", "Shapeshifter", p);
    }
    {
        Params p; // every note is the next sound; legato notes morph into it
        p.table = 5; p.morph = Lane{ {0, 0.6f}, {0.25f, 0.3f, 1} }; p.punchSemis = 7; p.punchTime = 0.12f;
        p.drive = Lane{ {0, 0.35f} }; p.bite = 0.5f; p.toneLevel = 0.6f; p.unison = 3; p.detuneCents = 9; p.width = 0.8f;
        p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 600}, {0.3f, 300, 1} }; p.filterQ = 3; p.filterGain = 2;
        p.sustain = 0.8f; p.decay = 1.5f; p.release = 0.08f; p.glue = 0.5f; p.glideTime = 0.05f;
        p.sceneCount = 4; p.sceneNoteMode = SceneNoteMode::RoundRobin; p.sceneGlide = 0.03f;
        p.scenes[1] = scene(p, [](Params& q) { q.table = 6; q.unison = 5; q.detuneCents = 16; q.width = 1; q.filterOffsetOct = 0.7f; });
        p.scenes[2] = scene(p, [](Params& q) { q.table = 2; q.morphOffset = 0.2f; q.driveAmount = 1.3f; q.filterMode = FilterMode::Comb; q.combFb = 0.5f; });
        p.scenes[3] = scene(p, [](Params& q) { q.table = 4; q.morphOffset = 0.2f; q.filterQ = 8; q.filterGain = 3; q.filterOffsetOct = -0.5f; });
        add("MOVEMENT", "Round Robin Rider", p);
    }
    {
        Params p; // Reflex-style: most notes swoop down ~7 semitones over ~125 ms; three sounds take turns
        p.table = 0; p.morph = Lane{ {0, 0.7f} }; p.punchSemis = 8; p.punchTime = 0.11f; p.punchOnLegato = true;
        p.drive = Lane{ {0, 0.25f} }; p.bite = 0.3f; p.toneLevel = 0.6f; p.unison = 1;
        p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 900}, {0.25f, 400, 1} }; p.filterQ = 3; p.filterGain = 2.5f;
        p.sustain = 0.75f; p.decay = 1.2f; p.release = 0.06f; p.glue = 0.55f; p.monoBelow = 150;
        p.sceneCount = 3; p.sceneNoteMode = SceneNoteMode::RoundRobin; p.sceneGlide = 0.02f;
        p.scenes[1] = scene(p, [](Params& q) { q.table = 1; q.unison = 3; q.detuneCents = 10; q.width = 0.9f; q.filterOffsetOct = 0.5f; });
        p.scenes[2] = scene(p, [](Params& q) { q.table = 8; q.morphOffset = -0.3f; q.filterMode = FilterMode::PeakComb; q.combFb = 0.4f; q.filterQ = 6; });
        add("MOVEMENT", "Reflex Swoops", p);
    }
    {
        Params p; // play softer for clean, harder for torn
        p.table = 0; p.morph = Lane{ {0, 0.2f} }; p.punchSemis = 9; p.punchTime = 0.05f; p.velSens = 0.3f;
        p.drive = Lane{ {0, 0.1f} }; p.bite = 0.3f; p.toneLevel = 0.5f; p.unison = 1; p.filterMode = FilterMode::Off;
        p.sustain = 0.7f; p.decay = 2.0f; p.release = 0.12f; p.glue = 0.35f;
        p.sceneCount = 3; p.sceneNoteMode = SceneNoteMode::Velocity;
        p.scenes[1] = scene(p, [](Params& q) { q.table = 1; q.morphOffset = 0.4f; q.driveAmount = 2; q.unison = 3; q.width = 0.6f; });
        p.scenes[2] = scene(p, [](Params& q) { q.table = 2; q.morphOffset = 0.6f; q.driveAmount = 2; q.bite = 1; q.unison = 3; q.width = 0.8f;
                                               q.filterMode = FilterMode::Peak; q.filterQ = 4; q.filterGain = 3; });
        p.filterHz = Lane{ {0, 700} };
        add("MOVEMENT", "Velocity Shifter", p);
    }
    {
        Params p; // swoops UP into notes
        p.table = 4; p.morph = Lane{ {0, 0.1f}, {0.3f, 0.6f, -1} }; p.punchSemis = -7; p.punchTime = 0.07f;
        p.drive = Lane{ {0, 0.3f} }; p.bite = 0.2f; p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 8; p.width = 0.8f;
        p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 250}, {0.3f, 800, -1} }; p.filterQ = 5; p.filterGain = 2.5f;
        p.sustain = 0.8f; p.decay = 2.0f; p.release = 0.1f; p.glue = 0.45f;
        p.sceneCount = 2; p.sceneNoteMode = SceneNoteMode::RoundRobin;
        p.scenes[1] = scene(p, [](Params& q) { q.table = 7; q.morphOffset = 0.3f; q.filterOffsetOct = 0.5f; });
        add("MOVEMENT", "Scoop Up", p);
    }

    // ================= expansion: every category, plus NEURO / WAVE / TEXTURE =================
    auto base = [] { Params p; p.sustain = 0.8f; p.decay = 2.0f; p.release = 0.15f; p.glue = 0.4f; return p; };

    // ---- TAIL MOTION
    { Params p = base(); // phaser riding the FILTER curve: the notches breathe with the tail
      p.table = 1; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 7; p.punchTime = 0.05f;
      p.drift = Lane{ {0.0f, 0}, {0.2f, 0}, {2.0f, -3.0f, -1.5f}, {3.6f, 0.0f, 1.5f} };
      p.filterMode = FilterMode::Off; p.filterHz = Lane{ {0, 300}, {1.8f, 1400, -1}, {3.6f, 300, 1} };
      p.drive = Lane{ {0, 0.25f} }; p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 6;
      p.fx.phaserMode = PhaserMode::FilterCurve; p.fx.phaserMix = 1; p.fx.phaserFeedback = 0.6f; p.fx.phaserStages = 2; p.fx.phaserDepth = 0.3f;
      p.splitHz = 140; p.sustain = 0.8f; p.decay = 3;
      add("TAIL MOTION", "Phaser Tail", p); }
    { Params p = base(); // analog: every note a little different, tape-warm, sinking
      p.table = 0; p.morph = Lane{ {0, 0.25f}, {3.0f, 0.6f, -1} }; p.punchSemis = 9; p.punchTime = 0.05f;
      p.drift = Lane{ {0.0f, 0}, {0.4f, 0}, {3.5f, -2.0f, -2.0f} };
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2400}, {3.0f, 500, -1} }; p.filterQ = 1.2f;
      p.analogDrift = 0.8f; p.analogSat = AnalogSat::Tape; p.analogAmount = 0.6f;
      p.toneLevel = 0.6f; p.unison = 3; p.detuneCents = 5; p.sustain = 0.85f; p.decay = 4;
      add("TAIL MOTION", "Drift Bloom", p); }
    { Params p = base(); // the breathing tail with a ducked room behind it
      p.table = 0; p.punchSemis = 7; p.punchTime = 0.05f;
      p.drift = Lane{ {0.0f, 0}, {0.15f, 0}, {2.0f, -4.0f, -1.5f}, {3.6f, 0.0f, 1.5f} };
      p.morph = Lane{ {0.0f, 0.15f}, {1.5f, 0.75f, -1}, {3.6f, 0.25f, 1} };
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0.0f, 240}, {2.2f, 110, -1}, {3.6f, 280, 1} }; p.filterQ = 6; p.filterGain = 3;
      p.drive = Lane{ {0, 0.25f} }; p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 6; p.width = 0.6f;
      p.fx.spaceMix = 0.45f; p.fx.spaceDecay = 3.5f; p.fx.spaceDuck = 0.8f; p.fx.spaceSize = 0.7f; p.sustain = 0.75f; p.decay = 3;
      add("TAIL MOTION", "Breathing Space", p); }

    // ---- 808
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.35f} }; p.punchSemis = 12; p.punchTime = 0.04f; p.toneLevel = 0.3f; p.unison = 1;
      p.analogSat = AnalogSat::Tape; p.analogAmount = 0.8f; p.subDrive = 0.2f; p.filterMode = FilterMode::Off; p.sustain = 0.55f; p.decay = 2.2f;
      add("808", "Tape 808", p); }
    { Params p = base(); p.table = 1; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = -5; p.punchTime = 0.06f; p.toneLevel = 0.45f; p.unison = 1;
      p.bite = 0.4f; p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 450} }; p.filterQ = 3; p.sustain = 0.5f; p.decay = 2;
      add("808", "Scoop 808", p); }
    { Params p = base(); // clean sub + lows, raging top
      p.table = 2; p.morph = Lane{ {0, 0.6f} }; p.punchSemis = 10; p.punchTime = 0.045f; p.drive = Lane{ {0, 0.8f} }; p.bite = 0.8f;
      p.splitHz = 160; p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 6; p.width = 0.7f;
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 1200}, {0.4f, 600, 1} }; p.filterQ = 2; p.sustain = 0.6f; p.decay = 1.8f;
      add("808", "Split Grit 808", p); }
    { Params p = base(); // a metallic hit on every note from the texture layer
      p.table = 0; p.morph = Lane{ {0, 0.4f} }; p.punchSemis = 12; p.punchTime = 0.04f; p.toneLevel = 0.35f; p.unison = 1; p.filterMode = FilterMode::Off;
      p.tex.source = TexSource::Noise; p.tex.reso = ResoMode::Metal; p.tex.resoMix = 0.9f; p.tex.resoDecay = 0.55f; p.tex.semi = 36;
      p.tex.env = TexEnv::Hit; p.tex.decay = 0.18f; p.tex.level = 0.6f; p.tex.fxSend = 0.0f; p.tex.width = 0.8f;
      p.sustain = 0.5f; p.decay = 2.0f;
      add("808", "Metal Hit 808", p); }

    // ---- ROLLERS & REESE
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.55f} }; p.punchSemis = 2; p.punchTime = 0.03f;
      p.drive = Lane{ {0, 0.3f} }; p.toneLevel = 0.55f; p.unison = 7; p.detuneCents = 16; p.width = 1;
      p.fx.phaserMode = PhaserMode::Synced; p.fx.phaserSync = 7; p.fx.phaserMix = 0.9f; p.fx.phaserFeedback = 0.55f; p.fx.phaserDepth = 0.7f; p.fx.phaserCenter = 600;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2500} }; p.filterQ = 0.8f; p.splitHz = 120; p.sustain = 0.9f;
      add("ROLLERS & REESE", "Phased Reese", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.4f} }; p.punchSemis = 2; p.punchTime = 0.03f; p.toneLevel = 0.6f;
      p.unison = 5; p.detuneCents = 12; p.width = 0.9f; p.analogDrift = 0.6f;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 700}, {2.0f, 1100, -1}, {4.0f, 700, 1} }; p.filterHz.loop = true; p.filterQ = 2;
      p.sustain = 0.9f; p.glideTime = 0.1f;
      add("ROLLERS & REESE", "Dark Reese", p); }

    // ---- GRIT & INDUSTRIAL
    { Params p = base(); // key-locked metal drone riding on the bass
      p.table = 0; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 8; p.punchTime = 0.05f; p.toneLevel = 0.45f; p.unison = 3;
      p.drive = Lane{ {0, 0.35f} }; p.filterMode = FilterMode::Off;
      p.tex.source = TexSource::Noise; p.tex.pitch = TexPitch::Fixed; p.tex.root = 45; p.tex.reso = ResoMode::Metal;
      p.tex.resoMix = 0.85f; p.tex.resoDecay = 0.8f; p.tex.fold = 0.25f; p.tex.level = 0.45f; p.tex.fxSend = 0.3f; p.tex.width = 0.9f;
      p.splitHz = 150; p.sustain = 0.85f; p.decay = 3;
      add("GRIT & INDUSTRIAL", "Foundry", p); }
    { Params p = base(); // a frequency-shifted, ring-modded top layer: no longer harmonic
      p.table = 1; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 6; p.punchTime = 0.04f; p.toneLevel = 0.5f; p.unison = 1;
      p.tex.source = TexSource::Saw; p.tex.semi = 12; p.tex.shiftHz = 47; p.tex.ring = 0.5f; p.tex.ringRatio = 2.76f;
      p.tex.level = 0.4f; p.tex.fxSend = 0.6f; p.tex.width = 0.8f; p.drive = Lane{ {0, 0.35f} };
      p.filterMode = FilterMode::BandPass; p.filterHz = Lane{ {0, 1800}, {1.5f, 700, 1} }; p.filterQ = 1.5f; p.splitHz = 180;
      add("GRIT & INDUSTRIAL", "Shifted Steel", p); }
    { Params p = base(); // crushed, softly chopped machine layer, locked to the beat
      p.table = 2; p.morph = Lane{ {0, 0.4f} }; p.punchSemis = 5; p.punchTime = 0.03f; p.toneLevel = 0.5f; p.unison = 3; p.detuneCents = 5;
      p.drive = Lane{ {0, 0.4f} }; p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 900} }; p.filterQ = 2;
      p.tex.source = TexSource::Wavetable; p.tex.table = 8; p.tex.morph = 0.5f; p.tex.crush = 0.45f; p.tex.chop = 0.5f; p.tex.chopRate = 2;
      p.tex.chopSmooth = 0.7f; p.tex.level = 0.5f; p.tex.semi = 12; p.tex.fxSend = 0.25f; p.splitHz = 130;
      add("GRIT & INDUSTRIAL", "Crushed Machine", p); }
    { Params p = base(); // tuned pipes droning in A whatever note you play
      p.table = 0; p.morph = Lane{ {0, 0.2f} }; p.punchSemis = 9; p.punchTime = 0.05f; p.toneLevel = 0.3f; p.unison = 1; p.filterMode = FilterMode::Off;
      p.tex.source = TexSource::Noise; p.tex.pitch = TexPitch::Fixed; p.tex.root = 57; p.tex.reso = ResoMode::Fifths; p.tex.resoMix = 1;
      p.tex.resoDecay = 0.9f; p.tex.level = 0.5f; p.tex.fxSend = 0; p.tex.width = 1;
      p.fx.spaceMix = 0.3f; p.fx.spaceDecay = 4; p.fx.spaceDuck = 0.3f; p.sustain = 0.9f; p.decay = 3;
      add("GRIT & INDUSTRIAL", "Pipe Drone", p); }

    // ---- SLIDES & FORMANT
    { Params p = base(); p.table = 7; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 4; p.punchTime = 0.04f; p.toneLevel = 0.6f;
      p.unison = 3; p.detuneCents = 8; p.width = 0.9f; p.glideTime = 0.12f; p.drive = Lane{ {0, 0.3f} };
      p.filterMode = FilterMode::BandPass; p.filterHz = Lane{ {0, 400}, {1.2f, 1600, -1} }; p.filterQ = 3; p.splitHz = 120;
      add("SLIDES & FORMANT", "Vowel Slide", p); }
    { Params p = base(); p.table = 5; p.morph = Lane{ {0, 0.3f}, {1.0f, 0.7f} }; p.punchSemis = 3; p.punchTime = 0.04f; p.toneLevel = 0.55f;
      p.unison = 3; p.detuneCents = 9; p.glideTime = 0.15f;
      p.fx.phaserMode = PhaserMode::Free; p.fx.phaserRateHz = 0.3f; p.fx.phaserMix = 0.8f; p.fx.phaserFeedback = 0.4f; p.filterMode = FilterMode::Off;
      add("SLIDES & FORMANT", "Bend Phaser", p); }

    // ---- MOVEMENT
    { Params p = base(); // KOAN-style: a steady foundation, the top swaps character every note, swoops in
      p.table = 0; p.morph = Lane{ {0, 0.6f} }; p.punchSemis = 7; p.punchTime = 0.12f; p.punchOnLegato = true;
      p.drive = Lane{ {0, 0.3f} }; p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 7; p.splitHz = 140;
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 900}, {0.3f, 450, 1} }; p.filterQ = 3; p.filterGain = 2.5f;
      p.tex.source = TexSource::Noise; p.tex.reso = ResoMode::Minor; p.tex.resoMix = 0.8f; p.tex.resoDecay = 0.5f; p.tex.level = 0.85f; p.tex.fxSend = 0.2f; p.tex.semi = 36;
      p.sceneCount = 4; p.sceneNoteMode = SceneNoteMode::RoundRobin; p.sceneGlide = 0.03f; p.glue = 0.5f; p.monoBelow = 140;
      p.scenes[1] = scene(p, [](Params& q) { q.table = 8; q.morphOffset = -0.2f; q.filterMode = FilterMode::Notch; q.filterQ = 1.5f; q.tex.level = 1.0f; q.tex.shiftHz = 60; });
      p.scenes[2] = scene(p, [](Params& q) { q.table = 3; q.morphOffset = -0.1f; q.filterMode = FilterMode::Comb; q.combFb = 0.5f; q.tex.level = 0.7f; q.tex.fold = 0.3f; });
      p.scenes[3] = scene(p, [](Params& q) { q.table = 6; q.unison = 5; q.detuneCents = 14; q.filterMode = FilterMode::LowPass24; q.filterQ = 2.5f; q.tex.level = 0.0f; });
      add("MOVEMENT", "Koan Morph", p); }
    { Params p = base(); // two wave sounds morphing slowly under a ducked room
      p.table = 6; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 2; p.punchTime = 0.04f; p.toneLevel = 0.55f; p.unison = 5; p.detuneCents = 12; p.width = 1;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 1600} }; p.filterQ = 1;
      p.fx.chorusMix = 0.6f; p.fx.spaceMix = 0.5f; p.fx.spaceDecay = 5; p.fx.spaceDuck = 0.85f; p.splitHz = 120;
      p.sceneCount = 2; p.sceneLane = Lane{ {0, 0}, {4, 1, -1}, {8, 0, 1} }; p.sceneLane.loop = true; p.sceneLane.sync = true; p.sceneLane.freeRun = true;
      p.scenes[1] = scene(p, [](Params& q) { q.table = 7; q.morphOffset = 0.3f; q.filterOffsetOct = 0.8f; q.unison = 3; });
      add("MOVEMENT", "Wave Shifter", p); }

    // ---- NEURO
    { Params p = base(); // notch sweep + phaser on a split, gritty top
      p.table = 8; p.morph = Lane{ {0, 0.3f}, {0.25f, 0.3f}, {0.5f, 0.8f, -2}, {0.75f, 0.3f, 2} }; p.morph.loop = true; p.morph.loopStart = 1; p.morph.sync = true; p.morph.freeRun = true;
      p.punchSemis = 5; p.punchTime = 0.03f; p.drive = Lane{ {0, 0.55f} }; p.bite = 0.5f; p.toneLevel = 0.6f; p.unison = 3; p.detuneCents = 7; p.width = 0.8f;
      p.filterMode = FilterMode::Notch; p.filterHz = Lane{ {0, 400}, {0.5f, 2400, -1}, {1.0f, 400, 1} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = true; p.filterQ = 1.2f;
      p.fx.phaserMode = PhaserMode::FilterCurve; p.fx.phaserMix = 0.8f; p.fx.phaserFeedback = 0.7f; p.fx.phaserStages = 2; p.fx.phaserDepth = 0.2f;
      p.splitHz = 150; p.glue = 0.6f; p.sustain = 0.9f; p.legato = false;
      add("NEURO", "Neuro Rip", p); }
    { Params p = base(); // talking: band-pass formants on a 1/16 morph
      p.table = 7; p.morph = Lane{ {0, 0.1f}, {0.125f, 0.9f, -1}, {0.25f, 0.1f, 1} }; p.morph.loop = true; p.morph.sync = true; p.morph.freeRun = true;
      p.punchSemis = 4; p.punchTime = 0.03f; p.drive = Lane{ {0, 0.5f} }; p.toneLevel = 0.6f; p.unison = 3; p.detuneCents = 6;
      p.filterMode = FilterMode::BandPass; p.filterHz = Lane{ {0, 500}, {0.125f, 1500, -1}, {0.25f, 500, 1} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = true; p.filterQ = 2.5f;
      p.splitHz = 140; p.glue = 0.55f; p.sustain = 0.9f;
      add("NEURO", "Neuro Talk", p); }
    { Params p = base(); // FM metal body + ring-modded texture, phaser free
      p.table = 8; p.morph = Lane{ {0, 0.7f}, {1.0f, 0.4f, 1} }; p.punchSemis = 6; p.punchTime = 0.035f; p.drive = Lane{ {0, 0.6f} }; p.bite = 0.6f;
      p.toneLevel = 0.55f; p.unison = 3; p.detuneCents = 8; p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 3500}, {0.6f, 1200, 1} }; p.filterQ = 3;
      p.tex.source = TexSource::Square; p.tex.semi = 36; p.tex.ring = 0.6f; p.tex.ringRatio = 1.41f; p.tex.level = 0.9f; p.tex.fxSend = 0.1f;
      p.fx.phaserMode = PhaserMode::Free; p.fx.phaserRateHz = 0.8f; p.fx.phaserMix = 0.6f; p.fx.phaserFeedback = 0.5f;
      p.splitHz = 150; p.glue = 0.6f;
      add("NEURO", "Neuro FM Grind", p); }
    { Params p = base(); // fold + comb snarl, scenes round-robin per note
      p.table = 3; p.morph = Lane{ {0, 0.4f}, {0.5f, 0.9f, -1} }; p.punchSemis = 5; p.punchTime = 0.03f; p.drive = Lane{ {0, 0.5f} };
      p.toneLevel = 0.6f; p.unison = 3; p.detuneCents = 8; p.filterMode = FilterMode::PeakComb; p.combFb = 0.6f; p.filterHz = Lane{ {0, 220}, {0.5f, 90, 1} };
      p.splitHz = 140; p.glue = 0.6f; p.legato = false;
      p.sceneCount = 3; p.sceneNoteMode = SceneNoteMode::RoundRobin; p.sceneGlide = 0.015f;
      p.scenes[1] = scene(p, [](Params& q) { q.table = 8; q.filterMode = FilterMode::Notch; q.filterQ = 1.0f; q.filterOffsetOct = 2.5f; });
      p.scenes[2] = scene(p, [](Params& q) { q.table = 5; q.morphOffset = 0.3f; q.filterMode = FilterMode::LowPass24; q.filterQ = 4; q.filterOffsetOct = 3; });
      add("NEURO", "Neuro Snarl", p); }
    { Params p = base(); // rolling: LP24 wobble locked to 1/8
      p.table = 6; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 3; p.punchTime = 0.03f; p.drive = Lane{ {0, 0.45f} }; p.toneLevel = 0.6f;
      p.unison = 5; p.detuneCents = 12; p.width = 0.9f;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 300}, {0.25f, 2200, -1}, {0.5f, 300, 1} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = true; p.filterQ = 4;
      p.splitHz = 130; p.glue = 0.55f; p.sustain = 0.9f;
      add("NEURO", "Neuro Roller", p); }

    // ---- WAVE
    { Params p = base(); // the og wave reese: detuned saw, chorus, a big room that ducks under the notes
      p.table = 6; p.morph = Lane{ {0, 0.45f} }; p.punchSemis = 2; p.punchTime = 0.04f; p.drive = Lane{ {0, 0.15f} }; p.bite = 0.1f;
      p.toneLevel = 0.6f; p.unison = 7; p.detuneCents = 18; p.width = 1; p.glideTime = 0.12f;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 900}, {3.0f, 1800, -1} }; p.filterQ = 1.2f;
      p.fx.chorusMix = 0.7f; p.fx.chorusDepth = 0.6f; p.fx.spaceMix = 0.6f; p.fx.spaceDecay = 6; p.fx.spaceSize = 0.9f; p.fx.spaceDuck = 0.9f; p.fx.spacePreDelay = 0.03f;
      p.splitHz = 120; p.sustain = 0.9f; p.release = 0.4f; p.glue = 0.3f;
      add("WAVE", "Wave Reese", p); }
    { Params p = base(); p.table = 7; p.morph = Lane{ {0, 0.3f}, {2.0f, 0.8f, -1} }; p.punchSemis = 3; p.punchTime = 0.05f; p.toneLevel = 0.55f;
      p.unison = 5; p.detuneCents = 10; p.width = 1; p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 900}, {2.0f, 2200, -1} }; p.filterQ = 3;
      p.fx.chorusMix = 0.8f; p.fx.spaceMix = 0.55f; p.fx.spaceDecay = 7; p.fx.spaceDuck = 0.85f; p.fx.spaceDamp = 0.3f; p.fx.eqHighGain = 3;
      p.splitHz = 120; p.sustain = 0.9f; p.release = 0.5f;
      add("WAVE", "Glass Wave", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.7f} }; p.punchSemis = 1; p.punchTime = 0.03f; p.toneLevel = 0.5f;
      p.unison = 7; p.detuneCents = 25; p.width = 1; p.analogDrift = 0.5f;
      p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 400}, {4.0f, 3000, -2} }; p.filterQ = 0.9f;
      p.fx.chorusMix = 0.5f; p.fx.spaceMix = 0.5f; p.fx.spaceDecay = 8; p.fx.spaceDuck = 0.7f; p.splitHz = 120; p.sustain = 0.95f; p.release = 0.6f;
      add("WAVE", "Wave Supersaw", p); }

    // ---- TEXTURE (the top layer on show; load your own sample into any of them)
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.3f} }; p.punchSemis = 9; p.punchTime = 0.05f; p.toneLevel = 0.35f; p.unison = 1; p.filterMode = FilterMode::Off;
      p.tex.source = TexSource::Noise; p.tex.reso = ResoMode::Metal; p.tex.resoMix = 1; p.tex.resoDecay = 0.65f; p.tex.semi = 36;
      p.tex.env = TexEnv::Hit; p.tex.decay = 0.5f; p.tex.level = 0.6f; p.tex.fxSend = 0; p.tex.width = 1;
      p.fx.spaceMix = 0.25f; p.fx.spaceDuck = 0.5f;
      add("TEXTURE", "Struck Bar", p); }
    { Params p = base(); p.table = 1; p.morph = Lane{ {0, 0.4f} }; p.punchSemis = 6; p.punchTime = 0.04f; p.toneLevel = 0.45f; p.unison = 3; p.filterMode = FilterMode::Off;
      p.tex.source = TexSource::Sine; p.tex.semi = 19; p.tex.ring = 0.8f; p.tex.ringRatio = 2.76f; p.tex.reso = ResoMode::Octaves; p.tex.resoMix = 0.3f;
      p.tex.level = 0.35f; p.tex.fxSend = 0.2f; p.tex.width = 0.9f; p.fx.chorusMix = 0.3f;
      add("TEXTURE", "Ring Bell Bass", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.2f} }; p.punchSemis = 8; p.punchTime = 0.05f; p.toneLevel = 0.3f; p.unison = 1; p.filterMode = FilterMode::Off;
      p.tex.source = TexSource::Wavetable; p.tex.table = 8; p.tex.pitch = TexPitch::Fixed; p.tex.root = 45; p.tex.morph = 0.3f;
      p.tex.shiftHz = -23; p.tex.reso = ResoMode::Fifths; p.tex.resoMix = 0.5f; p.tex.resoDecay = 0.7f; p.tex.level = 0.4f; p.tex.fxSend = 0.3f;
      p.fx.spaceMix = 0.3f; p.fx.spaceDecay = 5; p.sustain = 0.9f; p.decay = 3;
      add("TEXTURE", "Drone in A", p); }
    { Params p = base(); p.table = 2; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 5; p.punchTime = 0.03f; p.toneLevel = 0.5f; p.unison = 3; p.drive = Lane{ {0, 0.35f} };
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 700} }; p.filterQ = 2; p.splitHz = 140;
      p.tex.source = TexSource::Noise; p.tex.reso = ResoMode::Minor; p.tex.resoMix = 0.7f; p.tex.resoDecay = 0.4f; p.tex.fold = 0.3f; p.tex.crush = 0.3f; p.tex.semi = 36;
      p.tex.chop = 0.4f; p.tex.chopRate = 3; p.tex.chopSmooth = 0.6f; p.tex.level = 0.8f; p.tex.fxSend = 0.1f;
      add("TEXTURE", "Rust Engine", p); }

    return v;
}

} // namespace tf
