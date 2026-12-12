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
    // wave reeses matched against the tracks you sent. What they share: a mono sub, a sustained body centred ~500-750 Hz
    // that moves slowly (0.2-0.6 Hz: a two-bar sweep), slow detune phasing (0.2-1.6 Hz beats, so only a few cents),
    // and wide low mids and top (side within -1..-5 dB of mid above 250 Hz)
    auto slowLoop = [](Lane& l) { l.loop = true; l.sync = true; l.freeRun = true; };
    { Params p = base(); // Silk Road Assassins, Split Matter: everything moves together on one slow two-bar cycle
      p.table = 6; p.morph = Lane{ {0, 0.35f}, {4.0f, 0.65f, -1}, {8.0f, 0.35f, 1} }; slowLoop(p.morph);
      p.unison = 5; p.detuneCents = 6; p.width = 1.0f; p.toneLevel = 0.85f; p.punchSemis = 0; p.glideTime = 0.15f; p.legato = true;
      p.drive = Lane{ {0, 0.45f} }; p.gritType = GritType::OdSilicon; p.splitHz = 120;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 800}, {4.0f, 2600, -1}, {8.0f, 800, 1} }; slowLoop(p.filterHz); p.filterQ = 1.5f;
      p.analogSat = AnalogSat::Transformer; p.analogAmount = 0.4f; p.analogDrift = 0.3f; p.fx.chorusMix = 0.25f;
      p.monoBelow = 120; p.sustain = 1.0f; p.release = 0.4f; p.glue = 0.3f;
      add("WAVE", "Ruin Phase", p); }
    { Params p = base(); // Familiars: the same reese chopped in 1/16ths, the sub left whole
      p.table = 6; p.morph = Lane{ {0, 0.5f} }; p.unison = 5; p.detuneCents = 7; p.width = 1.0f; p.toneLevel = 0.7f; p.glideTime = 0.1f; p.legato = true;
      p.drive = Lane{ {0, 0.6f} }; p.gritType = GritType::Muff; p.gritTone = 0.65f; p.splitHz = 120;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 6000}, {0.2f, 300, -2}, {0.25f, 6000} }; slowLoop(p.filterHz); p.filterQ = 1.2f;
      p.analogSat = AnalogSat::Transformer; p.analogAmount = 0.4f; p.ampLane = Lane{ {0, 1.0f}, {0.18f, 0.35f, -2}, {0.25f, 1.0f} }; slowLoop(p.ampLane); // the chop; the floor keeps the sub rolling
      p.monoBelow = 120; p.sustain = 1.0f; p.release = 0.3f; p.glue = 0.3f;
      add("WAVE", "Ruin Gate", p); }
    { Params p = base(); // Vessel: brighter, in 1/8 triplets
      p.table = 6; p.morph = Lane{ {0, 0.85f} }; p.unison = 5; p.detuneCents = 8; p.width = 1.0f; p.toneLevel = 0.7f; p.glideTime = 0.1f; p.legato = true;
      p.drive = Lane{ {0, 0.65f} }; p.gritType = GritType::Muff; p.gritTone = 0.6f; p.splitHz = 120;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 6000}, {0.22f, 1200, -1}, {0.3f, 500, -1}, {1.0f / 3.0f, 6000} }; slowLoop(p.filterHz); p.filterQ = 1.3f;
      p.analogSat = AnalogSat::Tape; p.analogAmount = 0.4f; p.ampLane = Lane{ {0, 1.0f}, {0.25f, 0.4f, -2}, {1.0f / 3.0f, 1.0f} }; slowLoop(p.ampLane);
      p.monoBelow = 120; p.sustain = 1.0f; p.release = 0.3f; p.glue = 0.3f;
      add("WAVE", "Vessel Triplets", p); }
    { Params p = base(); // the airy ones (Klasey Jones, Sorsari, Social Sport): a big mono sub, a soft formant body drifting over two bars
      p.table = 6; p.morph = Lane{ {0, 0.35f}, {4.0f, 0.7f, -1}, {8.0f, 0.35f, 1} }; slowLoop(p.morph);
      p.oscBOn = true; p.oscBTable = 7; p.oscBMorph = 0.4f; p.oscBFollow = 1.0f; p.oscBLevel = 0.5f; p.oscBUnison = 3; p.oscBDetune = 9;
      p.drive = Lane{ {0, 0.3f} }; p.gritType = GritType::OdSilicon;
      p.unison = 7; p.detuneCents = 7; p.width = 1.0f; p.toneLevel = 0.6f; p.subLevel = 1.0f; p.glideTime = 0.15f; p.legato = true;
      p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 1800}, {4.0f, 4500, -1}, {8.0f, 1800, 1} }; slowLoop(p.filterHz); p.filterQ = 0.9f;
      p.fx.chorusMix = 0.5f; p.fx.spaceMix = 0.35f; p.fx.spaceDecay = 5; p.fx.spaceDuck = 0.8f;
      p.analogSat = AnalogSat::Warm; p.analogAmount = 0.3f; p.monoBelow = 130; p.splitHz = 120; p.sustain = 1.0f; p.release = 0.5f; p.glue = 0.25f;
      add("WAVE", "Air Wave", p); }
    { Params p = base(); // Lilac.exe: smooth and tonal (68% harmonic), the octave up blended in, heavy 60-250 Hz, a soft top
      p.table = 1; p.morph = Lane{ {0, 0.6f}, {1.0f, 0.85f, -1}, {2.0f, 0.6f, 1} };
      p.drive = Lane{ {0, 0.35f} }; p.gritType = GritType::OdSilicon; p.splitHz = 110; slowLoop(p.morph);
      p.unison = 3; p.detuneCents = 5; p.width = 0.7f; p.toneLevel = 0.7f; p.toneLowCut = 40; p.glideTime = 0.1f; p.legato = true;
      p.oscBOn = true; p.oscBTable = 1; p.oscBMorph = 0.5f; p.oscBSemi = 12; p.oscBLevel = 0.45f; p.oscBUnison = 1;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2000}, {1.0f, 4000, -1}, {2.0f, 2000, 1} }; slowLoop(p.filterHz); p.filterQ = 1.0f;
      p.analogSat = AnalogSat::Warm; p.analogAmount = 0.45f; p.fx.chorusMix = 0.2f;
      p.monoBelow = 110; p.sustain = 1.0f; p.release = 0.3f; p.glue = 0.3f;
      add("WAVE", "Lilac Glide", p); }

    // ---- GRIME & NEURO, matched against Slick (Divine VIP), Skee Mask (Reviver bootleg) and Sorza (Hiding in the Sea)
    { Params p = base(); // grime: sits an octave up (C2), the fundamental carries it, the pulse width drifts over two bars, wide mids
      p.table = 9; p.morph = Lane{ {0, 0.2f}, {4.0f, 0.7f, -1}, {8.0f, 0.2f, 1} }; slowLoop(p.morph);
      p.unison = 3; p.detuneCents = 8; p.width = 0.9f; p.toneLevel = 0.65f; p.subLevel = 0.45f; p.glideTime = 0.06f; p.legato = true;
      p.drive = Lane{ {0, 0.65f} }; p.gritType = GritType::Muff; p.gritTone = 0.55f; p.splitHz = 100;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2600} }; p.filterQ = 1.0f;
      p.analogSat = AnalogSat::Tube; p.analogAmount = 0.35f; p.monoBelow = 100; p.sustain = 1.0f; p.release = 0.15f; p.glue = 0.35f;
      add("GRIME & NEURO", "Divine Grime", p); }
    { Params p = base(); // Skee Mask-style neuro: dead-mono sub, the mids rearticulated in 1/16ths, a slow drift underneath
      p.table = 8; p.morph = Lane{ {0, 0.3f}, {4.0f, 0.6f, -1}, {8.0f, 0.3f, 1} }; slowLoop(p.morph);
      p.unison = 3; p.detuneCents = 6; p.width = 0.8f; p.toneLevel = 0.65f; p.glideTime = 0.05f; p.legato = true;
      p.drive = Lane{ {0, 0.6f} }; p.gritType = GritType::Muff; p.gritTone = 0.55f; p.splitHz = 150;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 3000}, {0.2f, 350, -2}, {0.25f, 3000} }; slowLoop(p.filterHz); p.filterQ = 2.0f;
      p.monoBelow = 150; p.sustain = 1.0f; p.release = 0.15f; p.glue = 0.4f;
      add("GRIME & NEURO", "Reviver Neuro", p); }
    { Params p = base(); // Sorza: a talking formant that opens and closes every two beats, wide
      p.table = 7; p.morph = Lane{ {0, 0.2f}, {1.0f, 0.8f, -1}, {2.0f, 0.2f, 1} }; slowLoop(p.morph);
      p.unison = 5; p.detuneCents = 7; p.width = 1.0f; p.toneLevel = 0.65f; p.glideTime = 0.08f; p.legato = true;
      p.drive = Lane{ {0, 0.5f} }; p.gritType = GritType::OdSilicon; p.splitHz = 120;
      p.filterMode = FilterMode::BandPass; p.filterHz = Lane{ {0, 450}, {1.0f, 1400, -1}, {2.0f, 450, 1} }; slowLoop(p.filterHz); p.filterQ = 1.2f;
      p.monoBelow = 120; p.sustain = 1.0f; p.release = 0.2f; p.glue = 0.35f;
      add("GRIME & NEURO", "Sea Neuro", p); }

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
    { Params p = base(); p.table = 2; p.morph = Lane{ {0, 0.5f} }; p.punchSemis = 5; p.punchTime = 0.03f; p.toneLevel = 0.5f; p.unison = 3; p.drive = Lane{ {0, 0.35f} };
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 700} }; p.filterQ = 2; p.splitHz = 140;
      p.tex.source = TexSource::Noise; p.tex.reso = ResoMode::Minor; p.tex.resoMix = 0.7f; p.tex.resoDecay = 0.4f; p.tex.fold = 0.3f; p.tex.crush = 0.3f; p.tex.semi = 36;
      p.tex.chop = 0.4f; p.tex.chopRate = 3; p.tex.chopSmooth = 0.6f; p.tex.level = 0.8f; p.tex.fxSend = 0.1f;
      add("TEXTURE", "Rust Engine", p); }

    // ================= update 2: acid, 80s, hyperpop, baile funk, psy, hardstyle, reverse, noise, amp & drive =================
    auto chainWith = [](std::initializer_list<int> order) { ChainOrder o {}; int i = 0; for (int b : order) o[(size_t)i++] = (uint8_t)b; return o; };
    const auto gritAfterEnv = chainWith({ BlkFilter, BlkEnv, BlkGritA, BlkGritB, BlkAmp, BlkPhaser, BlkChorus, BlkDelay, BlkSpace }); // pedal-style: distortion after the note's envelope
    const float SAW = 1.0f; // Reese Saw at full morph = a plain bright saw

    // ---- ACID
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, SAW} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.55f; p.subLevel = 0.5f; p.subOct = -1;
      p.filterMode = FilterMode::Acid; p.filterQ = 11; p.quickEnv = true; p.qeCutoff = 260; p.qeEnvMod = 0.65f; p.qeDecay = 0.2f; p.keyTrack = 0.5f;
      p.accent = 0.8f; p.accentThreshold = 0.8f; p.glideTime = 0.06f; p.legato = true; p.drive = Lane{ {0, 0.05f} }; p.bite = 0;
      p.blockOn[BlkGritB] = true; p.grit2Type = GritType::OdLed; p.grit2Drive = 0.6f; p.grit2Tone = 0.6f; p.chain = gritAfterEnv;
      p.fx.delayMix = 0.18f; p.fx.delayDiv = 4; p.fx.delayFeedback = 0.35f; p.sustain = 0.0f; p.decay = 0.5f; p.release = 0.05f; p.glue = 0.3f;
      add("ACID", "Acid Line", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, SAW} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.55f; p.subLevel = 0.4f; p.subOct = -1;
      p.filterMode = FilterMode::Acid; p.filterQ = 15; p.quickEnv = true; p.qeCutoff = 200; p.qeEnvMod = 0.75f; p.qeDecay = 0.16f; p.acidPing = 0.3f; p.keyTrack = 0.5f;
      p.accent = 1.0f; p.accentThreshold = 0.75f; p.glideTime = 0.07f; p.drive = Lane{ {0, 0.0f} }; p.bite = 0;
      p.blockOn[BlkGritB] = true; p.grit2Type = GritType::Muff; p.grit2Drive = 0.55f; p.grit2Tone = 0.45f; p.grit2Mix = 0.8f; p.chain = gritAfterEnv;
      p.sustain = 0.0f; p.decay = 0.45f; p.release = 0.05f; p.glue = 0.4f;
      add("ACID", "Acid Squelch", p); }
    { Params p = base(); p.table = 9; p.morph = Lane{ {0, 0.0f} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.5f; p.subLevel = 0.4f; p.subOct = -1;
      p.filterMode = FilterMode::Acid; p.filterQ = 10; p.quickEnv = true; p.qeCutoff = 320; p.qeEnvMod = 0.55f; p.qeDecay = 0.22f; p.keyTrack = 0.6f;
      p.accent = 0.7f; p.glideTime = 0.06f; p.drive = Lane{ {0, 0.1f} }; p.bite = 0; p.sustain = 0.0f; p.decay = 0.5f; p.release = 0.05f;
      add("ACID", "Acid Square", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, SAW} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.5f; p.subLevel = 0.6f; p.subOct = -1;
      p.filterMode = FilterMode::Acid; p.filterQ = 12; p.quickEnv = true; p.qeCutoff = 220; p.qeEnvMod = 0.6f; p.qeDecay = 0.3f; p.keyTrack = 0.5f; p.accent = 0.6f;
      p.fx.delayMix = 0.45f; p.fx.delayDiv = 4; p.fx.delayFeedback = 0.6f; p.fx.delayHighCut = 2500; p.fx.delayLowCut = 250;
      p.fx.spaceMix = 0.3f; p.fx.spaceDecay = 4; p.fx.spaceDuck = 0.7f; p.splitHz = 110; p.sustain = 0.0f; p.decay = 0.6f; p.release = 0.08f;
      add("ACID", "Dub Acid", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, SAW} }; p.unison = 1; p.punchSemis = -5; p.punchTime = 0.03f; p.toneLevel = 0.5f; p.subLevel = 0.5f;
      p.filterMode = FilterMode::Acid; p.filterQ = 18; p.acidPing = 0.6f; p.quickEnv = true; p.qeCutoff = 400; p.qeEnvMod = 0.5f; p.qeDecay = 0.12f; p.keyTrack = 1.0f;
      p.accent = 0.8f; p.glideTime = 0.05f; p.sustain = 0.0f; p.decay = 0.4f; p.release = 0.05f;
      add("ACID", "Acid Rubber", p); }

    // ---- 80s
    { Params p = base(); p.table = 9; p.morph = Lane{ {0, 0.1f}, {0.6f, 0.6f, -1}, {1.2f, 0.1f, 1} }; p.morph.loop = true; // PWM
      p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.55f; p.subLevel = 0.5f; p.subOct = -1;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 2; p.filterHz = Lane{ {0, 2500}, {0.25f, 600, -2} };
      p.fx.chorusMix = 0.7f; p.fx.chorusRate = 0.5f; p.fx.chorusDepth = 0.6f; p.analogDrift = 0.4f; p.sustain = 0.6f; p.decay = 1.0f;
      add("80s", "Poly Chorus Bass", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, SAW} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.6f; p.subLevel = 0.5f; p.subOct = -1;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 3; p.quickEnv = true; p.qeCutoff = 250; p.qeEnvMod = 0.55f; p.qeDecay = 0.18f; p.keyTrack = 0.5f;
      p.glideTime = 0.05f; p.analogDrift = 0.3f; p.analogSat = AnalogSat::Transformer; p.analogAmount = 0.4f; p.sustain = 0.25f; p.decay = 0.5f;
      add("80s", "Ladder Pluck", p); }
    { Params p = base(); p.table = 9; p.morph = Lane{ {0, 0.0f} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.45f; p.subLevel = 0.9f; p.subOct = -1;
      p.filterMode = FilterMode::LowPass12; p.filterQ = 1.5f; p.filterHz = Lane{ {0, 1200}, {0.3f, 350, -1} }; p.sustain = 0.7f; p.decay = 1.5f;
      add("80s", "Mono Square Sub", p); }
    { Params p = base(); p.table = 12; p.morph = Lane{ {0, 1.0f}, {0.35f, 0.15f, -3} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.6f; p.subLevel = 0.4f;
      p.filterMode = FilterMode::Off; p.fx.chorusMix = 0.25f; p.sustain = 0.5f; p.decay = 0.9f; p.velSens = 0.8f;
      add("80s", "FM Slap", p); }
    { Params p = base(); p.table = 13; p.morph = Lane{ {0, 0.9f}, {0.5f, 0.2f, -3} }; p.unison = 3; p.detuneCents = 4; p.punchSemis = 0; p.toneLevel = 0.6f; p.subLevel = 0.45f;
      p.filterMode = FilterMode::Off; p.fx.chorusMix = 0.45f; p.sustain = 0.6f; p.decay = 1.4f;
      add("80s", "FM Lately", p); }
    { Params p = base(); p.table = 11; p.morph = Lane{ {0, 0.7f}, {0.25f, 0.25f, -3} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.55f; p.subLevel = 0.6f;
      p.filterMode = FilterMode::Off; p.legato = false; p.sustain = 0.2f; p.decay = 0.5f; p.release = 0.06f;
      p.fx.delayMix = 0.15f; p.fx.delayDiv = 4;
      add("80s", "FM Octave Pluck", p); }

    // ---- HYPERPOP (clean, glossy, exaggerated)
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.15f} }; p.unison = 1; p.toneLevel = 0.5f; p.drive = Lane{ {0, 0.05f} }; p.bite = 0.1f;
      p.punchSemis = 24; p.punchTime = 0.025f;
      p.drift = Lane{ {0.0f, 0}, {0.03f, 3.0f}, {0.06f, -2.0f}, {0.09f, 1.0f}, {0.12f, 0.0f} }; // a springy wobble after the hit
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 1200}, {0.2f, 500, -2} }; p.filterQ = 4; p.filterGain = 2;
      p.glue = 0.25f; p.sustain = 0.8f; p.decay = 1.5f;
      add("HYPERPOP", "Latex Bounce", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.0f} }; p.unison = 1; p.toneLevel = 0.4f; p.drive = Lane{ {0, 0.0f} }; p.bite = 0;
      p.punchSemis = 12; p.punchTime = 0.02f;
      p.filterMode = FilterMode::Acid; p.filterQ = 19; p.acidPing = 1.0f; p.quickEnv = true; p.qeCutoff = 700; p.qeEnvMod = 0.3f; p.qeDecay = 0.08f; p.keyTrack = 1;
      p.sustain = 0.6f; p.decay = 0.8f;
      add("HYPERPOP", "Plastic Boing", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.35f} }; p.unison = 1; p.toneLevel = 0.5f; p.punchSemis = 30; p.punchTime = 0.018f;
      p.drive = Lane{ {0, 0.3f} }; p.gritType = GritType::OdOpAmp; p.click = 0.4f; p.transOn = true; p.transType = 1; p.transLevel = 0.35f;
      p.sustain = 0.85f; p.decay = 2.5f; p.glue = 0.35f;
      add("HYPERPOP", "Bubble 808", p); }
    { Params p = base(); p.table = 7; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 5; p.punchTime = 0.02f;
      p.morph = Lane{ {0, 0.1f}, {0.06f, 0.9f, -1}, {0.12f, 0.1f, 1} }; p.morph.loop = true; // vowel wobble at ~8 Hz
      p.filterMode = FilterMode::Off; p.fx.chorusMix = 0.3f; p.sustain = 0.9f;
      add("HYPERPOP", "Glossy Yoyo", p); }
    { Params p = base(); p.table = 11; p.morph = Lane{ {0, 0.9f}, {0.15f, 0.1f, -4} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 19; p.punchTime = 0.03f;
      p.drift = Lane{ {0.0f, 0}, {0.2f, 0}, {0.5f, -12.0f, 3.0f} }; // falls away at the end
      p.filterMode = FilterMode::Off; p.sustain = 0.7f; p.decay = 1.0f;
      add("HYPERPOP", "Squeak Drop", p); }
    // SOPHIE subs, matched against the 18 reference kick-subs: an almost pure sine (3rd harmonic -22..-31 dB, little else),
    // the pitch falls from ~200-250 Hz into the note within ~60 ms, then a flat hold; mono, nothing much above 300 Hz
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.0f} }; p.toneLevel = 0.0f; p.unison = 1; p.subLevel = 1.0f; p.subDrive = 0.05f; p.analogSat = AnalogSat::Tape; p.analogAmount = 0.08f;
      p.punchSemis = 29; p.punchTime = 0.024f; p.punchShape = 0.85f; p.legato = false; p.glideTime = 0.0f; p.width = 0; p.monoBelow = 400;
      p.filterMode = FilterMode::Off; p.click = 0.0f; p.transOn = true; p.transType = 1; p.transLevel = 0.15f;
      p.sustain = 1.0f; p.decay = 1.0f; p.release = 0.06f; p.glue = 0.0f; // any glue adds a 3rd harmonic the references don't have
      add("HYPERPOP", "SOPHIE Sub Kick", p); }
    // the plastic hits on top: a struck body with inharmonic modes (measured ~530/880/1420/2080 Hz, or odd partials 416/1242/2068),
    // gone by ~-20 dB in 0.2 s, wide (side -3 dB)
    auto sophieTop = [](Params& p, ResoMode mode, float rootNote, float level) {
        p.tex.source = TexSource::Noise; p.tex.reso = mode; p.tex.resoMix = 1.0f; p.tex.resoDecay = 0.7f;
        p.tex.pitch = TexPitch::Fixed; p.tex.root = rootNote; p.tex.env = TexEnv::Hit; p.tex.decay = 0.4f;
        p.tex.level = level; p.tex.width = 1.0f; p.tex.fxSend = 0.0f; };
    { Params p = base(); // the sub with a plastic knock on top
      p.table = 6; p.morph = Lane{ {0, 0.0f} }; p.toneLevel = 0.0f; p.unison = 1; p.subLevel = 1.0f; p.subDrive = 0.05f; p.analogSat = AnalogSat::Tape; p.analogAmount = 0.08f;
      p.punchSemis = 29; p.punchTime = 0.024f; p.punchShape = 0.85f; p.legato = false; p.width = 0; p.monoBelow = 150;
      sophieTop(p, ResoMode::Plastic, 72, 0.35f); p.subLevel = 0.7f;
      p.sustain = 1.0f; p.decay = 1.0f; p.release = 0.05f; p.glue = 0.0f;
      add("HYPERPOP", "SOPHIE Latex Kick", p); }
    { Params p = base(); // a hollow plastic tube knock that follows the note, the sub underneath
      p.table = 6; p.morph = Lane{ {0, 0.0f} }; p.toneLevel = 0.0f; p.unison = 1; p.subLevel = 0.9f; p.subDrive = 0.05f; p.analogSat = AnalogSat::Tape; p.analogAmount = 0.08f;
      p.punchSemis = 24; p.punchTime = 0.02f; p.punchShape = 0.85f; p.legato = false; p.width = 0; p.monoBelow = 150;
      sophieTop(p, ResoMode::Tube, 68, 0.35f); p.subLevel = 0.75f; p.tex.pitch = TexPitch::Follow; p.tex.semi = 39;
      p.sustain = 0.0f; p.decay = 0.6f; p.release = 0.05f; p.glue = 0.0f;
      add("HYPERPOP", "SOPHIE Tube Knock", p); }
    { Params p = base(); // just the plastic: a short, wide, pitched hit with no sub, to play as percussion or a lead stab
      p.table = 6; p.morph = Lane{ {0, 0.0f} }; p.toneLevel = 0.0f; p.subLevel = 0.0f; p.punchSemis = 0; p.legato = false; p.monoBelow = 0;
      sophieTop(p, ResoMode::Plastic, 60, 0.9f); p.tex.pitch = TexPitch::Follow; p.tex.semi = 24;
      p.sustain = 0.0f; p.decay = 0.9f; p.release = 0.05f; p.glue = 0.0f;
      add("HYPERPOP", "SOPHIE Plastic Hit", p); }

    // ---- BAILE FUNK
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.5f} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 12; p.punchTime = 0.04f;
      p.drive = Lane{ {0, 0.55f} }; p.bite = 0.5f; p.splitHz = 90; p.glideTime = 0.09f; p.punchOnLegato = true;
      p.filterMode = FilterMode::Off; p.glue = 0.7f; p.sustain = 0.85f; p.decay = 2.0f;
      add("BAILE FUNK", "Tamborzao 808", p); }
    { Params p = base(); p.table = 2; p.morph = Lane{ {0, 0.8f} }; p.unison = 1; p.toneLevel = 0.6f; p.punchSemis = 14; p.punchTime = 0.035f;
      p.drive = Lane{ {0, 0.8f} }; p.gritType = GritType::Muff; p.gritTone = 0.55f; p.bite = 0.6f; p.splitHz = 85;
      p.tex.source = TexSource::Noise; p.tex.crush = 0.5f; p.tex.fold = 0.3f; p.tex.level = 0.25f; p.tex.env = TexEnv::Hit; p.tex.decay = 0.15f; p.tex.fxSend = 0.5f;
      p.glue = 0.85f; p.sustain = 0.9f; p.decay = 2.0f; p.hq = true;
      add("BAILE FUNK", "Automotivo Blown", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.6f} }; p.unison = 1; p.toneLevel = 0.5f; p.punchSemis = 7; p.punchTime = 0.05f;
      p.drive = Lane{ {0, 0.45f} }; p.gritType = GritType::OdSilicon; p.splitHz = 95; p.glideTime = 0.25f; p.legato = true; p.punchOnLegato = false;
      p.filterMode = FilterMode::Off; p.glue = 0.65f; p.sustain = 0.9f; p.decay = 3.0f;
      add("BAILE FUNK", "Mandelao Slide", p); }
    { Params p = base(); p.table = 2; p.morph = Lane{ {0, 0.55f} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 10; p.punchTime = 0.03f;
      p.drive = Lane{ {0, 0.65f} }; p.gritType = GritType::OdLed; p.bite = 0.7f; p.splitHz = 100; p.transOn = true; p.transType = 2; p.transLevel = 0.3f;
      p.filterMode = FilterMode::Off; p.glue = 0.75f; p.sustain = 0.8f; p.decay = 1.6f;
      add("BAILE FUNK", "Funk Clip 808", p); }
    // matched against the two baile tracks you sent: octave-doubled 808s, very distorted (only ~23-35% tonal),
    // the top bright (1-4 kHz about level with 250-500 Hz) and fairly wide (side -2..-5 dB), the sub mono
    { Params p = base(); // Gasolina edit: short, clipped bursts with the octave on top
      p.table = 2; p.morph = Lane{ {0, 0.6f} }; p.unison = 1; p.toneLevel = 0.6f; p.punchSemis = 12; p.punchTime = 0.03f; p.legato = false;
      p.oscBOn = true; p.oscBTable = 2; p.oscBMorph = 0.6f; p.oscBSemi = 12; p.oscBLevel = 0.5f; p.oscBUnison = 3; p.oscBDetune = 12;
      p.drive = Lane{ {0, 0.9f} }; p.gritType = GritType::Classic; p.gritTone = 0.7f; p.splitHz = 110; p.toneLowCut = 160; // the reference leaves 120-250 Hz to the sub
      p.filterMode = FilterMode::Off; p.width = 0.7f; p.monoBelow = 110;
      p.sustain = 0.0f; p.decay = 0.5f; p.release = 0.04f; p.glue = 0.5f;
      add("BAILE FUNK", "Gasolina 808", p); }
    { Params p = base(); // the satononono remix: long, bright and buzzing, with a fast 1/16 wobble in the pitch
      p.table = 9; p.morph = Lane{ {0, 0.5f} }; p.unison = 3; p.detuneCents = 9; p.width = 0.8f; p.toneLevel = 0.65f; p.punchSemis = 10; p.punchTime = 0.03f; p.legato = false;
      p.drift = Lane{ {0, 0.0f}, {0.125f, 0.35f, -1}, {0.25f, 0.0f, 1} }; p.drift.loop = true; p.drift.sync = true; p.drift.freeRun = true;
      p.drive = Lane{ {0, 0.8f} }; p.gritType = GritType::Muff; p.gritTone = 0.8f; p.splitHz = 110;
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 2200} }; p.filterQ = 1.2f; p.filterGain = 1.5f;
      p.monoBelow = 110; p.sustain = 0.7f; p.decay = 2.0f; p.release = 0.08f; p.glue = 0.45f;
      add("BAILE FUNK", "Rebola Buzz", p); }

    // ---- PSY (short, identical plucks between the kicks)
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, SAW} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.6f; p.subLevel = 0.7f; p.subOct = -1;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 2.5f; p.quickEnv = true; p.qeCutoff = 180; p.qeEnvMod = 0.6f; p.qeDecay = 0.07f; p.keyTrack = 0.7f;
      p.legato = false; p.sustain = 0.0f; p.decay = 0.18f; p.release = 0.02f; p.click = 0.1f; p.glue = 0.5f;
      add("PSY", "Psy Roller", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, SAW} }; p.unison = 1; p.punchSemis = 2; p.punchTime = 0.01f; p.toneLevel = 0.6f; p.subLevel = 0.6f; p.subOct = -1;
      p.filterMode = FilterMode::Acid; p.filterQ = 6; p.quickEnv = true; p.qeCutoff = 220; p.qeEnvMod = 0.55f; p.qeDecay = 0.06f; p.keyTrack = 0.7f;
      p.accent = 0.6f; p.accentThreshold = 0.85f; p.legato = false; p.sustain = 0.0f; p.decay = 0.16f; p.release = 0.02f; p.glue = 0.55f;
      add("PSY", "Full-On Gallop", p); }
    { Params p = base(); p.table = 9; p.morph = Lane{ {0, 0.2f} }; p.unison = 1; p.punchSemis = 0; p.toneLevel = 0.5f; p.subLevel = 0.8f; p.subOct = -1;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 1.5f; p.quickEnv = true; p.qeCutoff = 150; p.qeEnvMod = 0.45f; p.qeDecay = 0.09f; p.keyTrack = 0.6f;
      p.ampLane = Lane{ {0, 1.0f}, {0.2f, 1.0f}, {0.25f, 0.0f} }; p.ampLane.sync = true; // exactly a 1/16 long
      p.legato = false; p.sustain = 0.5f; p.decay = 0.3f; p.release = 0.02f; p.glue = 0.45f;
      add("PSY", "Prog Psy 16ths", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.25f} }; p.unison = 1; p.punchSemis = 5; p.punchTime = 0.012f; p.toneLevel = 0.5f;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 1.2f; p.quickEnv = true; p.qeCutoff = 160; p.qeEnvMod = 0.5f; p.qeDecay = 0.05f;
      p.transOn = true; p.transType = 4; p.transLevel = 0.25f; p.legato = false; p.sustain = 0.0f; p.decay = 0.14f; p.release = 0.015f; p.glue = 0.5f;
      add("PSY", "Psy Tick Sub", p); }

    // ---- HARDSTYLE / RAWSTYLE (the kick is the bass)
    { Params p = base(); p.table = 2; p.morph = Lane{ {0, 0.7f} }; p.unison = 1; p.toneLevel = 0.6f; p.punchSemis = 24; p.punchTime = 0.03f;
      p.drift = Lane{ {0.0f, 0}, {0.15f, 0}, {0.45f, -2.0f, -1} };
      p.drive = Lane{ {0, 0.9f} }; p.gritType = GritType::Muff; p.gritTone = 0.6f; p.bite = 0.4f;
      p.blockOn[BlkGritB] = true; p.grit2Type = GritType::OdSilicon; p.grit2Drive = 0.8f; p.grit2Tone = 0.55f;
      p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 1500}, {0.3f, 700, 1} }; p.filterQ = 2; p.filterGain = 2; p.splitHz = 80;
      p.transOn = true; p.transType = 5; p.transLevel = 0.5f; p.legato = false; p.hq = true;
      p.sustain = 0.0f; p.decay = 0.45f; p.release = 0.03f; p.glue = 0.75f; p.fx.eqLowGain = -2; p.fx.eqHighCut = 9000;
      add("HARDSTYLE", "Raw Kick Tail", p); }
    { Params p = base(); p.table = 7; p.unison = 3; p.detuneCents = 6; p.toneLevel = 0.6f; p.punchSemis = 20; p.punchTime = 0.035f;
      p.morph = Lane{ {0, 0.2f}, {0.1f, 0.9f, -1}, {0.3f, 0.3f, 1} };
      p.drive = Lane{ {0, 0.8f} }; p.gritType = GritType::OdLed; p.splitHz = 90;
      p.filterMode = FilterMode::BandPass; p.filterHz = Lane{ {0, 900}, {0.12f, 2600, -1}, {0.35f, 1100, 1} }; p.filterQ = 2;
      p.fx.phaserMode = PhaserMode::FilterCurve; p.fx.phaserMix = 0.7f; p.fx.phaserFeedback = 0.6f;
      p.transOn = true; p.transType = 5; p.transLevel = 0.45f; p.legato = false; p.sustain = 0.0f; p.decay = 0.5f; p.release = 0.03f; p.glue = 0.7f;
      add("HARDSTYLE", "Screech Tail", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.5f} }; p.unison = 1; p.toneLevel = 0.6f; p.punchSemis = 0;
      p.drive = Lane{ {0, 0.6f} }; p.gritType = GritType::OdSilicon; p.splitHz = 90; p.legato = false;
      p.ampLane = Lane{ {0, 0.0f}, {0.48f, 1.0f, 4.0f}, {0.5f, 0.0f} }; p.ampLane.sync = true; // swells over an 1/8, cut dead
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 300}, {0.48f, 3500, 3.0f} }; p.filterHz.sync = true; p.filterQ = 1.5f;
      p.sustain = 1.0f; p.release = 0.01f; p.glue = 0.7f;
      add("HARDSTYLE", "Offbeat Reverse Bass", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.4f} }; p.unison = 3; p.detuneCents = 5; p.toneLevel = 0.55f; p.punchSemis = 22; p.punchTime = 0.03f;
      p.drive = Lane{ {0, 0.6f} }; p.gritType = GritType::OdOpAmp; p.splitHz = 80; p.legato = false;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 4000}, {0.4f, 900, -1} }; p.filterQ = 1.2f;
      p.transOn = true; p.transType = 0; p.transLevel = 0.5f; p.fx.spaceMix = 0.15f; p.fx.spaceDecay = 1.5f; p.fx.spaceDuck = 0.8f;
      p.sustain = 0.0f; p.decay = 0.6f; p.release = 0.04f; p.glue = 0.6f;
      add("HARDSTYLE", "Euphoric Kick Bass", p); }

    // ---- REVERSE
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.1f}, {0.9f, 0.6f, 3.0f} }; p.unison = 1; p.toneLevel = 0.5f; p.punchSemis = 0;
      p.drift = Lane{ {0, -5.0f}, {0.9f, 0.0f, 3.0f} }; // the 808's pitch drop, backwards
      p.ampLane = Lane{ {0, 0.0f}, {0.9f, 1.0f, 4.0f}, {0.905f, 0.0f} };
      p.drive = Lane{ {0, 0.3f} }; p.filterMode = FilterMode::Off; p.sustain = 1.0f; p.release = 0.02f;
      add("REVERSE", "Reverse 808", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.45f} }; p.unison = 7; p.detuneCents = 18; p.width = 1; p.toneLevel = 0.55f; p.punchSemis = 0;
      p.ampLane = Lane{ {0, 0.0f}, {2.0f, 1.0f, 4.0f}, {2.01f, 0.0f} }; p.ampLane.sync = true;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 300}, {2.0f, 2500, 3.0f} }; p.filterHz.sync = true; p.filterQ = 1.2f;
      p.fx.chorusMix = 0.5f; p.splitHz = 120; p.sustain = 1.0f; p.release = 0.02f;
      add("REVERSE", "Reverse Reese Half", p); }
    { Params p = base(); p.table = 3; p.morph = Lane{ {0, 0.5f} }; p.unison = 3; p.detuneCents = 8; p.toneLevel = 0.55f; p.punchSemis = 5; p.punchTime = 0.03f;
      p.ampLane = Lane{ {0, 1.0f}, {0.11f, 1.0f}, {0.125f, 0.0f}, {0.24f, 0.0f}, {0.25f, 1.0f} }; p.ampLane.loop = true; p.ampLane.sync = true; // 1/16 gate
      p.drive = Lane{ {0, 0.4f} }; p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 800} }; p.filterQ = 3; p.splitHz = 0; p.sustain = 0.9f;
      add("REVERSE", "Gated Stutter", p); }

    // ---- NOISE
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.2f} }; p.unison = 1; p.toneLevel = 0.15f; p.punchSemis = 5; p.punchTime = 0.03f;
      p.noiseLevel = 0.6f; p.noiseColor = NoiseColor::White; p.noiseLowCut = 60; p.noiseHighCut = 9000; p.filterMode = FilterMode::Comb; p.combFb = 0.92f; p.keyTrack = 1; p.filterHz = Lane{ {0, 65.4f} };
      p.drive = Lane{ {0, 0.3f} }; p.sustain = 0.85f; p.decay = 2.5f;
      add("NOISE", "Pitched Noise", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.4f} }; p.unison = 3; p.detuneCents = 10; p.toneLevel = 0.5f; p.punchSemis = 4; p.punchTime = 0.04f;
      p.noiseBurst = 0.8f; p.noiseBurstTime = 0.05f; p.noiseColor = NoiseColor::Pink; p.noiseLevel = 0.08f; p.noiseLowCut = 400; p.noiseHighCut = 9000; // breath above the body, not in it
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2500}, {0.4f, 700, -1} }; p.filterQ = 2; p.splitHz = 120; p.sustain = 0.8f;
      add("NOISE", "Breath Bass", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.3f} }; p.unison = 1; p.toneLevel = 0.4f; p.punchSemis = 7; p.punchTime = 0.04f;
      p.noiseLevel = 0.5f; p.noiseColor = NoiseColor::Metallic; p.noiseMorph = 0.6f; p.noiseLowCut = 1500; p.noiseHighCut = 12000; p.morph = Lane{ {0, 0.8f}, {1.0f, 0.2f, -1} };
      p.drive = Lane{ {0, 0.35f} }; p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 1200} }; p.filterQ = 2; p.splitHz = 130; p.sustain = 0.85f;
      add("NOISE", "Metal Hiss", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.15f} }; p.unison = 1; p.toneLevel = 0.45f; p.punchSemis = 8; p.punchTime = 0.05f;
      p.noiseLevel = 0.5f; p.noiseColor = NoiseColor::Crackle; p.noiseLowCut = 800; // crackle stays off the sub p.analogSat = AnalogSat::Tape; p.analogAmount = 0.6f; p.analogDrift = 0.4f;
      p.drive = Lane{ {0, 0.2f} }; p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 3500} }; p.filterQ = 0.8f; p.sustain = 0.85f; p.decay = 3;
      add("NOISE", "Crackle Sub", p); }

    // ---- AMP & DRIVE
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.5f} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 3; p.punchTime = 0.03f;
      p.blockOn[BlkAmp] = true; p.amp.type = AmpType::RockBass; p.amp.gain = 0.65f; p.amp.mid = 3; p.amp.cab = CabType::Bass8x10;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2200} }; p.filterQ = 1; p.drive = Lane{ {0, 0.1f} }; p.splitHz = 100; p.sustain = 0.85f;
      add("AMP & DRIVE", "SVT Grind", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.6f} }; p.unison = 3; p.detuneCents = 6; p.toneLevel = 0.55f; p.punchSemis = 4; p.punchTime = 0.03f;
      p.blockOn[BlkAmp] = true; p.amp.type = AmpType::BassDrive; p.amp.gain = 0.7f; p.amp.mid = 4; p.amp.treble = 2; p.amp.cab = CabType::Bright2x10;
      p.filterMode = FilterMode::Off; p.drive = Lane{ {0, 0.1f} }; p.sustain = 0.85f;
      add("AMP & DRIVE", "DI Growl", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.55f} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 2; p.punchTime = 0.03f;
      p.drive = Lane{ {0, 0.35f} }; p.gritType = GritType::OdLed; p.gritTone = 0.55f; p.gritMix = 0.85f; p.splitHz = 110; p.chain = gritAfterEnv;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 3000} }; p.filterQ = 1; p.sustain = 0.85f;
      add("AMP & DRIVE", "Pedal Push", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.5f} }; p.unison = 3; p.detuneCents = 8; p.toneLevel = 0.55f; p.punchSemis = 2; p.punchTime = 0.03f;
      p.drive = Lane{ {0, 0.7f} }; p.gritType = GritType::Muff; p.gritTone = 0.4f; p.splitHz = 100; p.chain = gritAfterEnv;
      p.filterMode = FilterMode::Off; p.sustain = 0.9f; p.release = 0.25f; p.fx.spaceMix = 0.15f; p.fx.spaceDuck = 0.8f;
      add("AMP & DRIVE", "Fuzz Wall", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.7f} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 2; p.punchTime = 0.02f;
      p.blockOn[BlkAmp] = true; p.amp.type = AmpType::HiGain; p.amp.gain = 0.6f; p.amp.bass = 2; p.amp.mid = -3; p.amp.treble = 3; p.amp.cab = CabType::Closed4x12;
      p.amp.gateDb = -45; p.amp.gateRelease = 0.04f;
      p.blockOn[BlkGritB] = true; p.grit2Type = GritType::OdSilicon; p.grit2Drive = 0.3f; p.grit2Tone = 0.6f; // the boost in front of the amp
      p.chain = chainWith({ BlkFilter, BlkEnv, BlkGritB, BlkAmp, BlkGritA, BlkPhaser, BlkChorus, BlkDelay, BlkSpace });
      p.blockOn[BlkGritA] = false; p.filterMode = FilterMode::Off; p.splitHz = 90; p.legato = false; p.sustain = 0.9f; p.release = 0.05f; p.hq = true;
      add("AMP & DRIVE", "Metal Chug Bass", p); }

    // ---- more for the original categories
    { Params p = base(); // grime-cinematic: a wide, dark, slow reese with long glides and a ducked room
      p.table = 6; p.morph = Lane{ {0, 0.55f} }; p.unison = 7; p.detuneCents = 22; p.width = 0.95f; p.toneLevel = 0.6f; p.punchSemis = 0;
      p.glideTime = 0.22f; p.legato = true; p.drive = Lane{ {0, 0.2f} }; p.bite = 0.1f;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 1.6f; p.filterHz = Lane{ {0, 500}, {4.0f, 1100, -1}, {8.0f, 500, 1} };
      p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = true;
      p.drift = Lane{ {0.0f, 0}, {1.5f, 0}, {4.0f, -0.6f, -1} };
      p.analogSat = AnalogSat::Transformer; p.analogAmount = 0.45f; p.analogDrift = 0.3f;
      p.fx.chorusMix = 0.3f; p.fx.spaceMix = 0.35f; p.fx.spaceSize = 0.95f; p.fx.spaceDecay = 6; p.fx.spaceDamp = 0.6f; p.fx.spaceDuck = 0.75f;
      p.splitHz = 120; p.monoBelow = 130; p.sustain = 1.0f; p.release = 0.6f; p.glue = 0.35f;
      add("ROLLERS & REESE", "Ruin Reese", p); }
    { Params p = base(); // neo-grime / wave reese, matched against a reference track: a heavy mono sub with a bright,
      // fully wide reese on top (flat from 120 Hz to 10 kHz, side about level with mid) that pumps in 1/8ths (depth ~0.6)
      p.table = 6; p.morph = Lane{ {0, 0.75f} }; p.unison = 7; p.detuneCents = 26; p.width = 1.0f; p.toneLevel = 0.95f; p.subLevel = 0.8f;
      p.punchSemis = 0; p.glideTime = 0.12f; p.legato = true;
      p.drive = Lane{ {0, 0.75f} }; p.gritType = GritType::Muff; p.gritTone = 0.9f; p.splitHz = 90;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 1.0f;
      p.filterHz = Lane{ {0, 16000}, {0.42f, 150, -2}, {0.5f, 16000} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = true;
      p.oscBOn = true; p.oscBTable = tableMenuIndex("Analog Saw"); p.oscBMorph = 0.8f; p.oscBLevel = 0.5f; p.oscBSemi = 12; p.oscBUnison = 5; p.oscBDetune = 20;
      p.analogSat = AnalogSat::Tape; p.analogAmount = 0.35f; p.analogDrift = 0.2f; p.fx.chorusMix = 0.2f; p.fx.eqHighGain = 5; p.fx.eqHighFreq = 4000;
      p.monoBelow = 120; p.sustain = 1.0f; p.release = 0.25f; p.glue = 0.3f;
      add("ROLLERS & REESE", "Neo-Grime Reese", p); }
    { Params p = base(); p.table = 6; p.morph = Lane{ {0, 0.5f} }; p.unison = 5; p.detuneCents = 16; p.width = 1; p.toneLevel = 0.6f; p.punchSemis = 0;
      p.glideTime = 0.3f; p.drive = Lane{ {0, 0.35f} }; p.gritType = GritType::OdLed; p.chain = gritAfterEnv;
      p.filterMode = FilterMode::LowPass24; p.filterQ = 2; p.filterHz = Lane{ {0, 700}, {0.5f, 1600, -1}, {1.0f, 700, 1} }; p.filterHz.loop = true; p.filterHz.sync = true;
      p.splitHz = 120; p.sustain = 1.0f;
      add("ROLLERS & REESE", "Glide Reese", p); }
    { Params p = base(); p.table = 0; p.morph = Lane{ {0, 0.4f} }; p.unison = 1; p.toneLevel = 0.5f; p.punchSemis = 9; p.punchTime = 0.05f;
      p.drive = Lane{ {0, 0.45f} }; p.gritType = GritType::OdSilicon; p.gritTone = 0.6f; p.splitHz = 90; p.click = 0.3f;
      p.transOn = true; p.transType = 0; p.transLevel = 0.35f; p.filterMode = FilterMode::Off; p.sustain = 0.85f; p.decay = 3;
      add("808", "Punch 808", p); }
    { Params p = base(); p.table = 1; p.morph = Lane{ {0, 0.3f} }; p.unison = 1; p.toneLevel = 0.45f; p.punchSemis = 12; p.punchTime = 0.06f;
      p.drift = Lane{ {0.0f, 0}, {0.5f, 0}, {2.5f, -12.0f, -2} }; // the long grime drop
      p.drive = Lane{ {0, 0.25f} }; p.filterMode = FilterMode::Off; p.sustain = 0.9f; p.decay = 4;
      add("808", "Long Drop 808", p); }
    { Params p = base(); // macros set up: 1 = filth (grit + morph + phaser), 2 = open (filter), 3 = space
      p.table = 8; p.morph = Lane{ {0, 0.3f} }; p.unison = 3; p.detuneCents = 7; p.toneLevel = 0.55f; p.punchSemis = 5; p.punchTime = 0.03f;
      p.drive = Lane{ {0, 0.25f} }; p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 600} }; p.filterQ = 3; p.splitHz = 130;
      p.fx.phaserMode = PhaserMode::FilterCurve; p.fx.phaserMix = 0.0f; p.fx.phaserFeedback = 0.6f;
      p.macroSlots[0] = { { { MD_GritAmount, 0.5f }, { MD_Morph, 0.5f }, { MD_PhaserMix, 0.8f } } };
      p.macroSlots[1] = { { { MD_FilterOffset, 0.6f }, { MD_FilterQ, 0.3f }, { MD_None, 1.0f } } };
      p.macroSlots[2] = { { { MD_SpaceMix, 0.5f }, { MD_DelayMix, 0.35f }, { MD_None, 1.0f } } };
      p.macro = { 0.3f, 0.3f, 0.0f, 0.0f }; p.wheelDest = ModWheelDest::Macro1; p.sustain = 0.9f;
      add("MOVEMENT", "Macro Morpher", p); }
    { Params p = base(); p.table = 8; p.unison = 3; p.detuneCents = 8; p.toneLevel = 0.6f; p.punchSemis = 5; p.punchTime = 0.03f;
      p.morph = Lane{ {0, 0.3f}, {0.125f, 0.8f, -2}, {0.25f, 0.3f, 2} }; p.morph.loop = true; p.morph.sync = true; p.morph.freeRun = true;
      p.drive = Lane{ {0, 0.55f} }; p.gritType = GritType::Muff; p.gritTone = 0.35f; p.splitHz = 140;
      p.blockOn[BlkAmp] = true; p.amp.type = AmpType::Crunch; p.amp.gain = 0.45f; p.amp.cab = CabType::Closed4x12; p.amp.cabMix = 0.6f;
      p.filterMode = FilterMode::Notch; p.filterHz = Lane{ {0, 500}, {0.25f, 2000, -1}, {0.5f, 500, 1} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = true; p.filterQ = 1.2f;
      p.sustain = 0.9f; p.glue = 0.6f; p.legato = false;
      add("NEURO", "Neuro Fuzz Cab", p); }

    // ---- modern 808s: UK underground (murky, distorted, sliding, jerk-bouncy, glossy digital) and an Atlanta buzz 808
    const int ODD_EVEN = tableMenuIndex("Odd to Even"), ANALOG_SAW = tableMenuIndex("Analog Saw");
    { Params p = base(); // abrasive and murky: fuzzed top, dark, the sub kept whole underneath
      p.table = 0; p.morph = Lane{ {0, 0.45f} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 9; p.punchTime = 0.05f;
      p.drive = Lane{ {0, 0.75f} }; p.gritType = GritType::Muff; p.gritTone = 0.3f; p.gritMix = 0.85f; p.bite = 0.3f; p.splitHz = 95;
      p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 2200}, {0.6f, 1200, -1} }; p.filterQ = 0.9f;
      p.analogSat = AnalogSat::Tape; p.analogAmount = 0.5f; p.subDrive = 0.25f;
      p.sh.mode = SHMode::Side; p.sh.type = SHType::EvenOdd; p.sh.amount = 0.35f; p.sh.freq = 120; p.sh.tone = 2000;
      p.glideTime = 0.12f; p.sustain = 0.85f; p.decay = 2.5f; p.release = 0.15f; p.glue = 0.6f;
      add("808", "UG Murk 808", p); }
    { Params p = base(); // the UK drill slide: round, slightly saturated, long glides that land on the next note
      p.table = 1; p.morph = Lane{ {0, 0.3f} }; p.unison = 1; p.toneLevel = 0.45f; p.punchSemis = 7; p.punchTime = 0.045f; p.punchOnLegato = false;
      p.drive = Lane{ {0, 0.3f} }; p.gritType = GritType::OdSilicon; p.gritTone = 0.45f; p.splitHz = 90;
      p.filterMode = FilterMode::Off; p.legato = true; p.glideTime = 0.16f;
      p.analogSat = AnalogSat::Warm; p.analogAmount = 0.35f;
      p.sh.mode = SHMode::Stereo; p.sh.type = SHType::SecondThird; p.sh.amount = 0.45f; p.sh.freq = 110;
      p.sustain = 1.0f; p.decay = 3.5f; p.release = 0.2f; p.glue = 0.15f; p.monoBelow = 100;
      add("808", "Drill Slide 808", p); }
    // drill 808s matched against the RKU one-shots: flat for ~3 s, a strong 2nd harmonic (-2..-20 dB), mono under 100 Hz, wide above
    { Params p = base(); // mafia / wet: bright up to ~3 kHz and wide
      p.table = 1; p.morph = Lane{ {0, 0.55f} }; p.unison = 3; p.detuneCents = 8; p.width = 1.0f; p.toneLevel = 0.85f; p.subLevel = 0.6f; p.subDrive = 0.2f;
      p.punchSemis = 5; p.punchTime = 0.03f; p.legato = true; p.glideTime = 0.12f;
      p.drive = Lane{ {0, 0.45f} }; p.gritType = GritType::OdSilicon; p.gritTone = 0.6f; p.splitHz = 100;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 9000} }; p.filterQ = 0.8f;
      p.sh.mode = SHMode::Side; p.sh.type = SHType::EvenOdd; p.sh.amount = 0.4f; p.sh.freq = 120;
      p.analogSat = AnalogSat::Tube; p.analogAmount = 0.4f;
      p.sustain = 1.0f; p.decay = 3.0f; p.release = 0.25f; p.glue = 0.15f; p.monoBelow = 100;
      add("808", "Drill Wide 808", p); }
    { Params p = base(); // crunch / decent: dense harmonics, the 2nd nearly as loud as the note
      p.table = 1; p.morph = Lane{ {0, 0.8f} }; p.unison = 1; p.toneLevel = 0.6f; p.subDrive = 0.5f;
      p.punchSemis = 4; p.punchTime = 0.03f; p.legato = true; p.glideTime = 0.12f;
      p.drive = Lane{ {0, 0.7f} }; p.gritType = GritType::Muff; p.gritTone = 0.45f; p.splitHz = 0;
      p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 1800} }; p.filterQ = 0.9f;
      p.analogSat = AnalogSat::Tube; p.analogAmount = 0.6f;
      p.sustain = 1.0f; p.decay = 3.0f; p.release = 0.25f; p.glue = 0.15f; p.monoBelow = 120;
      add("808", "Drill Crunch 808", p); }
    // jerk 808s, matched against the 19 OS JERK references (all C1): a saturated sine, odd harmonics only
    // (3rd -11..-15 dB, 5th -16..-25, 7th -25..-35), almost nothing above 300 Hz, fully mono; the pitch falls
    // from ~+17 st with a ~27 ms time constant; the level holds about a second, then falls away (-20 dB by ~1.5 s)
    auto jerk = [&](float drive, float lp) { Params p = base();
        p.table = 6; p.morph = Lane{ {0, 0.0f} }; p.toneLevel = 0.0f; p.unison = 1; p.subLevel = 1.0f; p.subDrive = drive;
        p.punchSemis = 17; p.punchTime = 0.027f; p.legato = false; p.glideTime = 0.0f; p.width = 0; p.monoBelow = 400;
        p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, lp} }; p.filterQ = 0.7f;
        p.analogSat = AnalogSat::Tube; p.analogAmount = 0.45f;
        p.sh.mode = SHMode::Mid; p.sh.type = SHType::SecondThird; p.sh.amount = 0.2f; p.sh.freq = 90; // the references carry a 2nd at about -30 dB
        p.ampLane = Lane{ {0, 1.0f}, {0.6f, 0.85f}, {1.0f, 0.5f}, {1.4f, 0.15f}, {1.8f, 0.0f} }; // holds, then falls away
        p.sustain = 1.0f; p.decay = 1.0f; p.release = 0.08f; p.glue = 0.3f; return p; };
    { Params p = jerk(0.35f, 900); // the grittier ones (storm, sandals, switch, snus)
      add("808", "Jerk Bounce 808", p); }
    { Params p = jerk(0.2f, 500); // the round, clean ones (nephew, sting, proper, straight)
      p.analogSat = AnalogSat::Warm; p.analogAmount = 0.35f;
      add("808", "Jerk Round 808", p); }
    { Params p = jerk(0.25f, 700); // the long ones (motion, subtle, suburban): holds longer
      p.ampLane = Lane{ {0, 1.0f}, {1.0f, 0.85f}, {1.4f, 0.5f}, {1.8f, 0.15f}, {2.2f, 0.0f} }; p.punchSemis = 15;
      add("808", "Jerk Long 808", p); }
    // Spinz 808s, matched against four Spinz references (C1): a fast drop (+18 st at 10 ms, the note by ~60 ms), a punchy
    // front that decays naturally (crest ~8 dB), mild saturation with some 2nd (2nd -27, 3rd -18, 5th -27), dark and mono
    { Params p = jerk(0.15f, 450);
      p.punchSemis = 22; p.punchTime = 0.026f; p.ampLane = Lane{ {0, 1.0f} }; p.sustain = 0.0f; p.decay = 2.0f; p.release = 0.08f; p.glue = 0.1f;
      p.sh.amount = 0.08f;
      add("808", "Spinz 808", p); }
    { Params p = jerk(0.45f, 1200); // the crunch one: richer (2nd -15, 3rd -11), holds longer
      p.punchSemis = 26; p.punchTime = 0.022f; p.ampLane = Lane{ {0, 1.0f} }; p.sustain = 0.0f; p.decay = 3.0f; p.release = 0.08f; p.glue = 0.1f;
      p.sh.amount = 0.4f; p.analogAmount = 0.7f;
      add("808", "Spinz Crunch 808", p); }
    { Params p = jerk(0.35f, 2500); // UK underground (stay stealing): a long C1 808 with a gritty, fairly wide top over a mono sub
      p.ampLane = Lane{ {0, 1.0f} }; p.sustain = 0.8f; p.decay = 2.5f; p.release = 0.12f; p.punchSemis = 14; p.punchTime = 0.03f;
      p.toneLevel = 0.85f; p.table = 1; p.morph = Lane{ {0, 0.7f} }; p.drive = Lane{ {0, 0.8f} }; p.gritType = GritType::Muff; p.gritTone = 0.6f; p.splitHz = 120;
      p.filterHz = Lane{ {0, 7000} };
      p.sh.mode = SHMode::Side; p.sh.type = SHType::EvenOdd; p.sh.amount = 0.45f; p.sh.freq = 120; p.monoBelow = 120; p.width = 0.6f;
      add("808", "Stealth UG 808", p); }
    { Params p = base(); // glossy and digital: clean sine with a soft square an octave up from osc B
      p.table = 0; p.morph = Lane{ {0, 0.1f} }; p.unison = 1; p.toneLevel = 0.4f; p.punchSemis = 12; p.punchTime = 0.03f;
      p.oscBOn = true; p.oscBTable = ODD_EVEN; p.oscBMorph = 0.0f; p.oscBSemi = 12; p.oscBLevel = 0.18f;
      p.drive = Lane{ {0, 0.15f} }; p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 3000}, {0.4f, 1500, -1} }; p.filterQ = 0.8f;
      p.analogSat = AnalogSat::Tube; p.analogAmount = 0.3f; p.fx.chorusMix = 0.15f;
      p.glideTime = 0.08f; p.sustain = 0.85f; p.decay = 2.5f; p.release = 0.15f; p.glue = 0.45f;
      add("808", "Digital Gloss 808", p); }
    { Params p = base(); // Atlanta buzz: big down-sweep at the front, aggressive and wheezy on top, still boomy underneath
      p.table = 2; p.morph = Lane{ {0, 0.4f} }; p.unison = 1; p.toneLevel = 0.55f; p.punchSemis = 12; p.punchTime = 0.06f;
      p.drive = Lane{ {0, 0.6f} }; p.gritType = GritType::OdLed; p.gritTone = 0.65f; p.bite = 0.6f; p.biteTime = 0.05f; p.splitHz = 80;
      p.oscBOn = true; p.oscBTable = ODD_EVEN; p.oscBMorph = 0.2f; p.oscBLevel = 0.2f; // a hollow buzz layered in
      p.filterMode = FilterMode::Off; p.analogSat = AnalogSat::Tube; p.analogAmount = 0.45f;
      p.sh.mode = SHMode::Stereo; p.sh.type = SHType::Crunchy; p.sh.amount = 0.3f; p.sh.midSide = 0.35f;
      p.glideTime = 0.07f; p.sustain = 0.7f; p.decay = 1.8f; p.release = 0.12f; p.glue = 0.7f;
      add("808", "ATL Buzz 808", p); }
    { Params p = base(); // hollow, nasal buzz: odd harmonics, pushed
      p.table = ODD_EVEN; p.morph = Lane{ {0, 0.15f}, {1.5f, 0.0f, -1} }; p.unison = 1; p.toneLevel = 0.45f; p.punchSemis = 10; p.punchTime = 0.05f;
      p.drive = Lane{ {0, 0.45f} }; p.gritType = GritType::OdSilicon; p.splitHz = 90;
      p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 1800} }; p.filterQ = 1.0f; p.analogSat = AnalogSat::Warm; p.analogAmount = 0.4f;
      p.glideTime = 0.1f; p.sustain = 0.8f; p.decay = 2.0f; p.release = 0.12f; p.glue = 0.55f;
      add("808", "Wheezy 808", p); }
    (void)ANALOG_SAW;

    // ---- KOAN SOUND: matched against the two reference passages by analysis
    //   Phantom Sight: tonal (70% harmonic in 300 Hz-3 kHz), even harmonics stronger than odd, a formant that drifts
    //                  between ~150 and ~400 Hz at 0.3-0.6 Hz, very wide even in the low mids (L/R correlation 0.25-0.4)
    //   Reflex Angle:  gritty (only 23% harmonic), notes swoop down ~11 semitones (9-20) with a ~0.12 s time constant,
    //                  short notes ending around G1-C2, low mids nearly mono (0.82), top wide (0.32), bright (~2 kHz centroid)
    {
        const int VOWEL = tableMenuIndex("Vowel Sweep"), ASAW = tableMenuIndex("Analog Saw");
        auto koanScene = [](const Params& base, auto change) { Params q = base; change(q); return patchFromParams(q); };
        { Params p = base(); // the Phantom bed: even-harmonic body, a vowel layer drifting, very wide
          p.table = 1; p.morph = Lane{ {0, 0.35f}, {4.0f, 0.65f, -1}, {8.0f, 0.35f, 1} }; p.morph.loop = true; p.morph.sync = true; p.morph.freeRun = true;
          p.unison = 3; p.detuneCents = 9; p.width = 0.9f; p.toneLevel = 0.7f; p.toneLowCut = 60; p.subLevel = 0.6f;
          p.oscBOn = true; p.oscBTable = VOWEL; p.oscBMorph = 0.15f; p.oscBFollow = 1.0f; p.oscBLevel = 0.75f; p.oscBUnison = 3; p.oscBDetune = 11;
          p.punchSemis = 5; p.punchTime = 0.08f; p.punchOnLegato = true; p.glideTime = 0.09f; p.legato = true;
          p.drive = Lane{ {0, 0.12f} }; p.bite = 0.15f; p.splitHz = 110;
          p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 180}, {4.0f, 420, -1}, {8.0f, 180, 1} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = true;
          p.filterQ = 2.5f; p.filterGain = 2.0f;
          p.analogSat = AnalogSat::Tube; p.analogAmount = 0.6f; p.fx.chorusMix = 0.15f; p.monoBelow = 90;
          p.sustain = 1.0f; p.decay = 3.0f; p.release = 0.2f; p.glue = 0.35f;
          add("KOAN SOUND", "Phantom Bed", p); }
        { Params p = base(); // Phantom, talking: four vowel positions, one per note, gliding into each other
          p.table = 1; p.morph = Lane{ {0, 0.45f} }; p.unison = 3; p.detuneCents = 9; p.width = 0.9f; p.toneLevel = 0.7f; p.toneLowCut = 60; p.subLevel = 0.6f;
          p.oscBOn = true; p.oscBTable = VOWEL; p.oscBMorph = 0.1f; p.oscBLevel = 0.75f; p.oscBUnison = 3; p.oscBDetune = 11;
          p.punchSemis = 6; p.punchTime = 0.07f; p.punchOnLegato = true; p.glideTime = 0.08f;
          p.drive = Lane{ {0, 0.15f} }; p.splitHz = 110;
          p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 220} }; p.filterQ = 2.5f; p.filterGain = 2.0f;
          p.analogSat = AnalogSat::Tube; p.analogAmount = 0.6f; p.monoBelow = 90;
          p.sceneCount = 4; p.sceneNoteMode = SceneNoteMode::RoundRobin; p.sceneGlide = 0.06f;
          p.scenes[1] = koanScene(p, [](Params& q) { q.oscBMorph = 0.35f; q.filterOffsetOct = 0.6f; });
          p.scenes[2] = koanScene(p, [](Params& q) { q.oscBMorph = 0.6f; q.filterOffsetOct = 0.9f; q.morphOffset = 0.15f; });
          p.scenes[3] = koanScene(p, [](Params& q) { q.oscBMorph = 0.22f; q.filterOffsetOct = 0.3f; q.table = 7; });
          p.sustain = 1.0f; p.decay = 3.0f; p.release = 0.18f; p.glue = 0.35f;
          add("KOAN SOUND", "Phantom Talk", p); }
        { Params p = base(); // the Reflex swoop: every note drops ~a octave into place; gritty on top, the sub and low mids tight
          p.table = 2; p.morph = Lane{ {0, 0.55f} }; p.unison = 1; p.toneLevel = 0.55f;
          p.oscBOn = true; p.oscBTable = ASAW; p.oscBMorph = 0.9f; p.oscBSemi = 12; p.oscBLevel = 0.35f; p.oscBUnison = 3; p.oscBDetune = 12;
          p.width = 0.75f; p.punchSemis = 11; p.punchTime = 0.11f; p.punchOnLegato = true; p.legato = false;
          p.drive = Lane{ {0, 0.85f} }; p.gritType = GritType::Muff; p.gritTone = 0.65f; p.bite = 0.4f; p.splitHz = 150;
          p.blockOn[BlkGritB] = true; p.grit2Type = GritType::OdLed; p.grit2Drive = 0.4f; p.grit2Mix = 0.6f;
          p.filterMode = FilterMode::BandPass; p.filterHz = Lane{ {0, 3400}, {0.25f, 1600, -1} }; p.filterQ = 0.8f;
          p.noiseBurst = 0.4f; p.noiseBurstTime = 0.04f; p.noiseColor = NoiseColor::Pink; p.noiseLowCut = 1500;
          p.analogSat = AnalogSat::Tape; p.analogAmount = 0.35f; p.monoBelow = 200; p.hq = true;
          p.sustain = 0.25f; p.decay = 0.35f; p.release = 0.06f; p.glue = 0.6f;
          add("KOAN SOUND", "Reflex Drop", p); }
        { Params p = base(); // the deep ones: an octave and a fifth, a little slower, with a hit at the front
          p.table = 0; p.morph = Lane{ {0, 0.6f} }; p.unison = 1; p.toneLevel = 0.55f;
          p.oscBOn = true; p.oscBTable = 2; p.oscBMorph = 0.6f; p.oscBSemi = 12; p.oscBLevel = 0.3f; p.oscBUnison = 3; p.oscBDetune = 18; p.width = 1.0f;
          p.punchSemis = 19; p.punchTime = 0.13f; p.punchOnLegato = true; p.legato = false;
          p.drive = Lane{ {0, 0.75f} }; p.gritType = GritType::OdSilicon; p.gritTone = 0.6f; p.splitHz = 140;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 8000}, {0.3f, 2600, -1} }; p.filterQ = 1.4f;
          p.transOn = true; p.transType = 0; p.transLevel = 0.3f; p.monoBelow = 200;
          p.sustain = 0.3f; p.decay = 0.45f; p.release = 0.06f; p.glue = 0.6f;
          add("KOAN SOUND", "Reflex Deep Drop", p); }
        { Params p = base(); // Reflex, three sounds taking turns, all swooping in
          p.table = 2; p.morph = Lane{ {0, 0.55f} }; p.unison = 3; p.detuneCents = 10; p.toneLevel = 0.55f;
          p.oscBOn = true; p.oscBTable = ASAW; p.oscBMorph = 0.9f; p.oscBSemi = 12; p.oscBLevel = 0.4f; p.oscBUnison = 5; p.oscBDetune = 16; p.width = 0.9f;
          p.punchSemis = 11; p.punchTime = 0.11f; p.punchOnLegato = true; p.legato = false;
          p.drive = Lane{ {0, 0.8f} }; p.gritType = GritType::Muff; p.gritTone = 0.6f; p.splitHz = 150;
          p.filterMode = FilterMode::BandPass; p.filterHz = Lane{ {0, 3200}, {0.25f, 1500, -1} }; p.filterQ = 0.8f;
          p.monoBelow = 200; p.sustain = 0.25f; p.decay = 0.35f; p.release = 0.06f; p.glue = 0.6f;
          p.sceneCount = 3; p.sceneNoteMode = SceneNoteMode::RoundRobin; p.sceneGlide = 0.02f;
          p.scenes[1] = koanScene(p, [](Params& q) { q.table = 8; q.morphOffset = 0.1f; q.filterMode = FilterMode::PeakComb; q.combFb = 0.5f; q.filterQ = 4; q.filterGain = 2.5f; q.oscBLevel = 0.35f; });
          p.scenes[2] = koanScene(p, [](Params& q) { q.table = 3; q.morphOffset = -0.15f; q.filterMode = FilterMode::Notch; q.filterQ = 1.2f; q.gritType = GritType::OdLed; q.oscBMorph = 0.5f; });
          add("KOAN SOUND", "Reflex Rotation", p); }
        { Params p = base(); // the two together: a wide tonal bed that swoops like Reflex on new notes
          p.table = 1; p.morph = Lane{ {0, 0.6f}, {0.3f, 0.45f, -1} }; p.unison = 3; p.detuneCents = 10; p.width = 0.9f; p.toneLevel = 0.7f; p.subLevel = 0.65f;
          p.oscBOn = true; p.oscBTable = VOWEL; p.oscBMorph = 0.3f; p.oscBLevel = 0.7f; p.oscBUnison = 3; p.oscBDetune = 11; p.oscBMode = OscBMode::Mix;
          p.punchSemis = 9; p.punchTime = 0.1f; p.punchOnLegato = true; p.glideTime = 0.07f;
          p.drive = Lane{ {0, 0.35f} }; p.gritType = GritType::OdSilicon; p.splitHz = 120;
          p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 600}, {0.3f, 260, -1} }; p.filterQ = 3; p.filterGain = 2.5f;
          p.analogSat = AnalogSat::Tube; p.analogAmount = 0.35f; p.monoBelow = 110;
          p.sustain = 0.8f; p.decay = 1.5f; p.release = 0.12f; p.glue = 0.45f;
          add("KOAN SOUND", "Phantom Swoop", p); }
    }

    // ---- HARDSTYLE & FRENCHCORE KICKS, matched against the reference kicks:
    //   pitch falls from ~550 Hz to the note in 40-60 ms, accelerating (a drop in Hz, so Punch Snap = 1, ~44 st);
    //   the body is clipped flat (crest 2.5-5 dB) with odd harmonics on top (3rd -10..-17 dB, 2nd -15..-38 dB);
    //   below 100 Hz mono, the mids and top wide (side -2..-10 dB); frenchcore keeps a long, bright, tonal tail.
    {
        auto kick = [&](float snapSemis, float snapTime) { Params p = base();
            p.punchSemis = snapSemis; p.punchTime = snapTime; p.punchShape = 1.0f; p.legato = false; p.glideTime = 0.0f;
            p.subLevel = 0.9f; p.subOct = 0; p.unison = 1; p.splitHz = 0; p.monoBelow = 120; p.hq = true;
            p.transOn = true; p.transType = 1; p.transLevel = 0.35f;
            p.analogSat = AnalogSat::Tube; p.analogAmount = 0.55f; // the reference kicks carry a 2nd harmonic ~-15..-20 dB
            p.sustain = 0.9f; p.decay = 1.2f; p.release = 0.03f; p.glue = 0.2f; return p; }; // more glue flattens the body past the references
        { Params p = kick(44, 0.036f); // clean euphoric hardstyle kick: clipped body, a little mid, mostly mono
          p.table = 1; p.morph = Lane{ {0, 0.35f} }; p.toneLevel = 0.45f; p.subDrive = 0.15f;
          p.drive = Lane{ {0, 0.8f} }; p.gritType = GritType::Classic; p.gritTone = 0.8f; p.splitHz = 120;
          p.filterMode = FilterMode::Off; p.fx.eqMidGain = 4; p.fx.eqMidFreq = 1500; p.fx.eqMidQ = 0.6f; p.fx.eqHighGain = 6; p.fx.eqHighFreq = 4000;
          p.unison = 3; p.detuneCents = 7; p.width = 0.3f;
          add("HARDCORE KICKS", "Hardstyle Kick", p); }
        { Params p = kick(14, 0.01f); // rawstyle (matched against six rawstyle kicks): the punch holds high (~500 Hz) for 30-60 ms
          // before it drops, then a crushed tail; mids about level with the top, wide but not fully (side -5..-14 dB)
          p.drift = Lane{ {0.0f, 40.0f}, {0.04f, 36.0f}, {0.1f, 0.0f, -1} };
          p.table = 3; p.morph = Lane{ {0, 0.4f}, {0.15f, 0.65f, -1} }; p.toneLevel = 0.6f; p.subDrive = 0.2f;
          p.drive = Lane{ {0, 0.85f} }; p.gritType = GritType::Muff; p.gritTone = 0.6f;
          p.blockOn[BlkGritB] = true; p.grit2Type = GritType::OdSilicon; p.grit2Drive = 0.7f; p.grit2Mix = 0.8f;
          p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 2400}, {0.1f, 1400, -1}, {0.4f, 1800, 1} }; p.filterQ = 2.0f; p.filterGain = 1.5f;
          p.fx.eqMidGain = -6; p.fx.eqMidFreq = 1100; p.fx.eqMidQ = 0.6f;
          p.unison = 5; p.detuneCents = 10; p.width = 0.6f;
          add("HARDCORE KICKS", "Rawstyle Crush", p); }
        { Params p = kick(40, 0.014f); // dirty and dark: almost all of it under 300 Hz, the grit stays low
          p.table = 0; p.morph = Lane{ {0, 0.3f} }; p.toneLevel = 0.35f; p.subDrive = 0.25f;
          p.drive = Lane{ {0, 0.7f} }; p.gritType = GritType::OdOpAmp; p.gritTone = 0.35f;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 4000}, {0.05f, 700, -1} }; p.filterQ = 1.2f;
          p.unison = 3; p.detuneCents = 10; p.width = 0.8f;
          add("HARDCORE KICKS", "Dirty Hardstyle Kick", p); }
        { Params p = kick(46, 0.04f); // frenchcore: long tonal tail you play as the melody, bright, rich harmonics
          p.table = 1; p.morph = Lane{ {0, 0.5f} }; p.toneLevel = 0.6f; p.subDrive = 0.2f;
          p.drive = Lane{ {0, 0.8f} }; p.gritType = GritType::OdLed; p.gritTone = 0.85f; p.splitHz = 110;
          p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 1200} }; p.filterQ = 1.5f; p.filterGain = 1.5f; p.fx.eqHighGain = 7; p.fx.eqHighFreq = 3500;
          p.unison = 3; p.detuneCents = 9; p.width = 0.8f; p.sustain = 1.0f; p.decay = 2.0f;
          add("HARDCORE KICKS", "Frenchcore Kick", p); }
        { Params p = kick(44, 0.04f); // euphoric frenchcore: tonal tail with a vowel-ish top and a short room
          p.table = 7; p.morph = Lane{ {0, 0.4f} }; p.toneLevel = 0.55f; p.subDrive = 0.15f;
          p.oscBOn = true; p.oscBTable = tableMenuIndex("Vowel Sweep"); p.oscBMorph = 0.35f; p.oscBLevel = 0.22f; p.oscBSemi = 12; p.oscBUnison = 3; p.oscBDetune = 10;
          p.drive = Lane{ {0, 0.7f} }; p.gritType = GritType::OdSilicon; p.gritTone = 0.6f;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 9000}, {0.1f, 4500, -1} }; p.filterQ = 1.0f;
          p.unison = 3; p.detuneCents = 8; p.width = 0.7f; p.sustain = 1.0f; p.decay = 2.0f;
          p.fx.spaceMix = 0.12f; p.fx.spaceDecay = 0.8f; p.fx.spaceDuck = 0.7f;
          add("HARDCORE KICKS", "Euphoric Frenchcore Kick", p); }
        { Params p = kick(48, 0.03f); // uptempo: shorter, harder, a punchier knock and the top crushed
          p.table = 1; p.morph = Lane{ {0, 0.6f} }; p.toneLevel = 0.6f; p.subDrive = 0.25f;
          p.drive = Lane{ {0, 0.85f} }; p.gritType = GritType::Classic; p.gritTone = 0.7f;
          p.blockOn[BlkGritB] = true; p.grit2Type = GritType::Muff; p.grit2Drive = 0.5f; p.grit2Mix = 0.5f;
          p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 2500}, {0.08f, 1400, -1} }; p.filterQ = 2.0f; p.filterGain = 2.0f; p.fx.eqHighGain = 6; p.fx.eqHighFreq = 3500;
          p.transType = 5; p.transLevel = 0.45f;
          p.unison = 3; p.detuneCents = 9; p.width = 0.8f; p.sustain = 0.7f; p.decay = 0.35f;
          add("HARDCORE KICKS", "Uptempo Kick", p); }
    }

    // ---- SCENE MORPHS: every note is a different bass. Each preset rotates through four scenes that differ a lot:
    // a plain bass, a modulated one (beat-locked filter wobble), a rolling/stuttering one (beat-locked chop),
    // and a long, smooth one. Play repeated notes to hear them take turns.
    {
        auto morphs = [](const Params& base, auto change) { Params q = base; change(q); return patchFromParams(q); };
        auto setup = [](Params& p) { p.sceneCount = 4; p.sceneNoteMode = SceneNoteMode::RoundRobin; p.sceneGlide = 0.03f; p.legato = false; };
        { Params p = base(); // reese: plain, then wobbling, then chopped in 1/16ths and crushed, then smooth and wide
          p.table = 6; p.morph = Lane{ {0, 0.5f} }; p.unison = 5; p.detuneCents = 12; p.width = 0.9f; p.toneLevel = 0.7f;
          p.drive = Lane{ {0, 0.35f} }; p.gritType = GritType::OdSilicon; p.splitHz = 110;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 900} }; p.filterQ = 1.2f; p.monoBelow = 110; p.sustain = 1; p.release = 0.15f;
          setup(p); p.scenes[0] = patchFromParams(p);
          p.scenes[1] = morphs(p, [](Params& q) { q.motionRate = 1; q.motionWobble = 2.5f; q.filterMode = FilterMode::Peak; q.filterQ = 4; q.filterGain = 2.5f; q.filterOffsetOct = 0.3f; });
          p.scenes[2] = morphs(p, [](Params& q) { q.motionRate = 2; q.motionChop = 0.95f; q.gritType = GritType::Muff; q.driveAmount = 1.8f; q.filterMode = FilterMode::PeakComb; q.combFb = 0.6f; q.filterQ = 3; q.filterOffsetOct = 1.0f; });
          p.scenes[3] = morphs(p, [](Params& q) { q.table = 7; q.morphOffset = 0.2f; q.unison = 7; q.detuneCents = 8; q.width = 1.0f; q.driveAmount = 0.4f; q.filterOffsetOct = 0.8f; q.motionRate = 0; q.motionWobble = 0.4f; });
          add("SCENE MORPHS", "Four Faces", p); }
        { Params p = base(); // 808 underneath all of it: plain, rolling triplets, a slow FM wobble, then a 1/32 stutter
          p.table = 0; p.morph = Lane{ {0, 0.4f} }; p.unison = 1; p.toneLevel = 0.6f; p.subLevel = 0.9f; p.punchSemis = 12; p.punchTime = 0.03f;
          p.drive = Lane{ {0, 0.4f} }; p.gritType = GritType::Classic; p.splitHz = 100;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2200} }; p.filterQ = 0.9f; p.monoBelow = 120; p.sustain = 0.9f; p.decay = 2.0f; p.release = 0.12f;
          p.oscBOn = true; p.oscBTable = 11; p.oscBLevel = 0.0f; p.oscBMode = OscBMode::FM; p.oscBSemi = 0;
          setup(p); p.scenes[0] = patchFromParams(p);
          p.scenes[1] = morphs(p, [](Params& q) { q.motionRate = 5; q.motionChop = 0.8f; q.driveAmount = 1.6f; q.filterOffsetOct = 0.5f; });
          p.scenes[2] = morphs(p, [](Params& q) { q.motionRate = 0; q.motionWobble = 2.0f; q.oscBLevel = 0.6f; q.oscBMod = 0.45f; q.filterOffsetOct = -0.5f; q.filterQ = 3; });
          p.scenes[3] = morphs(p, [](Params& q) { q.motionRate = 3; q.motionChop = 1.0f; q.gritType = GritType::Muff; q.driveAmount = 1.5f; q.table = 2; q.morphOffset = 0.3f; });
          add("SCENE MORPHS", "Roll Call 808", p); }
        { Params p = base(); // vowels: a low "oh", a wobbling "ah-ee", a chopped band-pass yap, then a wide comb hum
          p.table = 7; p.morph = Lane{ {0, 0.25f} }; p.unison = 3; p.detuneCents = 9; p.width = 0.8f; p.toneLevel = 0.7f;
          p.oscBOn = true; p.oscBTable = tableMenuIndex("Vowel Sweep"); p.oscBMorph = 0.2f; p.oscBLevel = 0.5f; p.oscBUnison = 3; p.oscBDetune = 10;
          p.drive = Lane{ {0, 0.4f} }; p.gritType = GritType::OdLed; p.splitHz = 110;
          p.filterMode = FilterMode::Peak; p.filterHz = Lane{ {0, 400} }; p.filterQ = 3; p.filterGain = 2; p.monoBelow = 110; p.sustain = 1; p.release = 0.15f;
          setup(p); p.scenes[0] = patchFromParams(p);
          p.scenes[1] = morphs(p, [](Params& q) { q.motionRate = 1; q.motionWobble = 2.0f; q.oscBMorph = 0.6f; q.morphOffset = 0.3f; });
          p.scenes[2] = morphs(p, [](Params& q) { q.motionRate = 4; q.motionChop = 0.9f; q.filterMode = FilterMode::BandPass; q.filterOffsetOct = 1.3f; q.filterQ = 2.5f; q.driveAmount = 1.5f; });
          p.scenes[3] = morphs(p, [](Params& q) { q.filterMode = FilterMode::PeakComb; q.combFb = 0.7f; q.filterOffsetOct = 0.6f; q.unison = 7; q.width = 1.0f; q.driveAmount = 0.3f; q.oscBMorph = 0.85f; });
          add("SCENE MORPHS", "Talk Shift", p); }
        { Params p = base(); // metal: clean FM, then ring-modulated and wobbling in 1/16ths, then folded and chopped, then a soft sine
          p.table = 8; p.morph = Lane{ {0, 0.3f} }; p.unison = 1; p.toneLevel = 0.7f;
          p.oscBOn = true; p.oscBTable = 12; p.oscBLevel = 0.0f; p.oscBMode = OscBMode::Ring; p.oscBSemi = 7;
          p.drive = Lane{ {0, 0.3f} }; p.gritType = GritType::OdOpAmp; p.splitHz = 110;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 1600} }; p.filterQ = 1.5f; p.monoBelow = 120; p.sustain = 1; p.release = 0.12f;
          setup(p); p.scenes[0] = patchFromParams(p);
          p.scenes[1] = morphs(p, [](Params& q) { q.oscBLevel = 0.7f; q.oscBMod = 0.6f; q.motionRate = 2; q.motionWobble = 1.8f; q.filterQ = 4; });
          p.scenes[2] = morphs(p, [](Params& q) { q.table = 3; q.morphOffset = 0.4f; q.driveAmount = 1.8f; q.gritType = GritType::Muff; q.motionRate = 2; q.motionChop = 0.85f; q.filterOffsetOct = 1.2f; });
          p.scenes[3] = morphs(p, [](Params& q) { q.table = 0; q.morphOffset = -0.3f; q.unison = 5; q.detuneCents = 7; q.width = 0.9f; q.driveAmount = 0.2f; q.filterOffsetOct = -0.4f; });
          add("SCENE MORPHS", "Metal Morph", p); }
        { Params p = base(); // neuro: a hard reese, a triplet notch wobble, a 1/32 comb stutter, then a talking formant
          p.table = 2; p.morph = Lane{ {0, 0.6f} }; p.unison = 3; p.detuneCents = 10; p.width = 0.8f; p.toneLevel = 0.7f;
          p.drive = Lane{ {0, 0.6f} }; p.gritType = GritType::Muff; p.gritTone = 0.6f; p.splitHz = 140;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 2400} }; p.filterQ = 1.3f; p.monoBelow = 140; p.sustain = 1; p.release = 0.1f;
          setup(p); p.scenes[0] = patchFromParams(p);
          p.scenes[1] = morphs(p, [](Params& q) { q.filterMode = FilterMode::Notch; q.filterQ = 1.5f; q.motionRate = 4; q.motionWobble = 2.5f; q.filterOffsetOct = -0.8f; });
          p.scenes[2] = morphs(p, [](Params& q) { q.filterMode = FilterMode::PeakComb; q.combFb = 0.75f; q.filterQ = 4; q.motionRate = 3; q.motionChop = 0.9f; q.driveAmount = 1.5f; });
          p.scenes[3] = morphs(p, [](Params& q) { q.table = 7; q.morphOffset = 0.0f; q.filterMode = FilterMode::BandPass; q.motionRate = 0; q.motionWobble = 1.4f; q.filterOffsetOct = -0.6f; });
          add("SCENE MORPHS", "Neuro Rotation", p); }
        { Params p = base(); // wave: airy, then a quarter-note chop that breathes, then a bright 1/16 wobble, then long and phasey
          p.table = 6; p.morph = Lane{ {0, 0.45f} }; p.unison = 7; p.detuneCents = 8; p.width = 1.0f; p.toneLevel = 0.6f;
          p.drive = Lane{ {0, 0.3f} }; p.gritType = GritType::OdSilicon; p.splitHz = 120;
          p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 1800} }; p.filterQ = 0.9f; p.monoBelow = 130; p.sustain = 1; p.release = 0.4f;
          p.fx.chorusMix = 0.4f; p.fx.spaceMix = 0.25f; p.fx.spaceDuck = 0.8f;
          setup(p); p.sceneGlide = 0.08f; p.scenes[0] = patchFromParams(p);
          p.scenes[1] = morphs(p, [](Params& q) { q.motionRate = 0; q.motionChop = 0.85f; q.filterOffsetOct = 0.4f; });
          p.scenes[2] = morphs(p, [](Params& q) { q.motionRate = 2; q.motionWobble = 1.5f; q.driveAmount = 1.5f; q.filterOffsetOct = 0.6f; q.filterQ = 2; });
          p.scenes[3] = morphs(p, [](Params& q) { q.table = 1; q.morphOffset = 0.2f; q.filterMode = FilterMode::PeakComb; q.combFb = 0.5f; q.filterQ = 2; q.motionRate = 0; q.motionWobble = 0.6f; });
          add("SCENE MORPHS", "Wave Faces", p); }
    }

    // ---- NEO-GRIME, built from the settings inside twelve of Pholo's Serum basses (read from the preset files).
    // What they share: plain shapes (sine / triangle / square / saw blends, not exotic tables), stacked 4-8 voices
    // wide, played two or three octaves down, a sub underneath, a 12 dB low-pass set low (~60-300 Hz) with some
    // resonance that an envelope opens, glide, and the grit AFTER the filter (Serum's diode distortion), then
    // chorus / dimension and a multiband compressor. The grit after a dark filter, then every band pushed to the same level,
    // is where the warm, thick, heavy sound comes from. No noise oscillator in any of them; mono with portamento.
    {
        const int BASIC = tableMenuIndex("Basic Shapes"), VOWEL = tableMenuIndex("Vowel Sweep");
        const auto postGrit = chainWith({ BlkFilter, BlkGritA, BlkGritB, BlkEnv, BlkAmp, BlkPhaser, BlkChorus, BlkDelay, BlkSpace });
        auto ng = [&](float shape, int voices, float detune, float cutHz, float reso, float drive) { Params p = base();
            p.table = BASIC; p.morph = Lane{ {0, shape} }; p.unison = voices; p.detuneCents = detune; p.width = 0.9f; p.toneLevel = 0.75f;
            p.subLevel = 0.7f; p.punchSemis = 0; p.glideTime = 0.08f; p.legato = true; p.splitHz = 0; p.monoBelow = 0; p.toneLowCut = 25; // stacks carry the lows, wide
            p.chain = postGrit; p.drive = Lane{ {0, 0.0f} }; p.bite = 0.0f;                      // nothing before the filter
            p.blockOn[BlkGritB] = true; p.grit2Type = GritType::OdSilicon; p.grit2Drive = drive; p.grit2Tone = 0.45f; p.grit2Mix = 1.0f;
            p.filterMode = FilterMode::LowPass12; p.filterQ = 0.7f + 4.0f * reso; p.keyTrack = 0.5f;
            p.filterHz = Lane{ {0, cutHz * 6.0f}, {0.35f, cutHz, -1} };                          // the envelope opens it, then it settles low
            p.fx.chorusMix = 0.35f; p.weightMode = Params::WeightMode::Multiband; p.weightAmount = 0.5f; // Serum's multiband compressor (OTT-style)
            p.analogSat = AnalogSat::Tape; p.analogAmount = 0.3f;
            p.sustain = 1.0f; p.decay = 1.0f; p.release = 0.12f; p.glue = 0.2f; p.outGain = 0.42f; return p; };
        { Params p = ng(0.35f, 4, 18, 150, 0.30f, 0.6f); // after "Security": between triangle and square, a sine an octave up, a slow swell
          p.warpAMode = (int)WarpMode::Sync; p.warpA = 0.12f;
          p.oscBOn = true; p.oscBTable = BASIC; p.oscBMorph = 0.0f; p.oscBSemi = 12; p.oscBLevel = 0.45f; p.oscBUnison = 1;
          p.filterHz = Lane{ {0, 150}, {0.05f, 600, -1}, {0.4f, 260, -1} }; p.glideTime = 0.15f; p.release = 0.4f;
          add("NEO-GRIME", "Grime Security", p); }
        { Params p = ng(0.4f, 8, 19, 300, 0.24f, 0.5f); // after "Smile": eight voices of basic shapes plus seven of triangle, asym grit after the filter, plate
          p.oscBOn = true; p.oscBTable = BASIC; p.oscBMorph = 0.41f; p.oscBLevel = 0.5f; p.oscBUnison = 7; p.oscBDetune = 17;
          p.oscBMorph = 0.33f; p.grit2Type = GritType::OdLed; p.grit2Tone = 0.3f; p.fx.spaceMix = 0.15f; p.fx.spaceDecay = 1.2f; p.fx.spaceDuck = 0.6f;
          p.sustain = 0.46f; p.decay = 2.0f; p.release = 0.1f; p.subLevel = 0.47f; p.attack = 0.037f;
          add("NEO-GRIME", "Grime Smile", p); }
        { Params p = ng(0.5f, 5, 21, 70, 0.32f, 0.55f); // after "Apple": a metallic single cycle over a basic shape, both pitch-dropped, a long filter fall
          p.table = 8; p.punchSemis = 12; p.punchTime = 0.09f; p.punchOnLegato = true;
          p.oscBOn = true; p.oscBTable = BASIC; p.oscBMorph = 0.42f; p.oscBLevel = 0.55f; p.oscBUnison = 5; p.oscBDetune = 20;
          p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, 1800}, {4.3f, 160, -1} }; p.sustain = 0.4f; p.decay = 1.35f; p.release = 3.0f; p.glideTime = 0.12f; p.subLevel = 0.0f;
          add("NEO-GRIME", "Grime Apple", p); }
        { Params p = ng(0.0f, 7, 17, 120, 0.03f, 0.55f); // after "Connect": a sine hard-synced half-way, seven wide, short and bouncy
          p.warpAMode = (int)WarpMode::Sync; p.warpA = 0.52f;
          p.sustain = 0.11f; p.decay = 1.0f; p.release = 0.6f; p.legato = false; p.glideTime = 0.0f; p.subLevel = 0.75f;
          // its FX: downsampled grit, a phaser on the beat, a plain compressor, a gentle low-pass at the end
          p.grit2Type = GritType::Classic; p.grit2Tone = 0.7f; p.fx.phaserMode = PhaserMode::Synced; p.fx.phaserSync = 1; p.fx.phaserMix = 0.45f;
          p.weightMode = Params::WeightMode::Squeeze; p.weightAmount = 0.45f; p.fx.chorusMix = 0.0f;
          add("NEO-GRIME", "Grime Connect", p); }
        { Params p = ng(1.0f, 2, 4, 100, 0.16f, 0.5f); // after "Envy": two voices of square and saw, the filter swells in slowly
          p.table = tableMenuIndex("Odd to Even"); p.morph = Lane{ {0, 0.0f} };
          p.oscBOn = true; p.oscBTable = BASIC; p.oscBMorph = 1.0f; p.oscBLevel = 0.55f; p.oscBUnison = 2; p.oscBDetune = 4;
          p.filterHz = Lane{ {0, 100}, {0.36f, 900, 1}, {1.4f, 250, -1} }; p.attack = 0.16f; p.release = 0.15f; p.subLevel = 0.52f;
          p.grit2Type = GritType::Classic; p.grit2Tone = 0.55f; p.weightMode = Params::WeightMode::Off; p.fx.chorusMix = 0.0f; // just soft clip, nothing else
          add("NEO-GRIME", "Grime Envy", p); }
        { Params p = ng(0.5f, 6, 15, 60, 0.10f, 0.45f); // after "Knock": a vocal-ish table, closed filter knocked open, short decay
          p.table = tableMenuIndex("Formant"); p.morph = Lane{ {0, 0.45f} };
          p.filterHz = Lane{ {0, 3000}, {0.25f, 60, -1} }; p.sustain = 0.39f; p.decay = 0.85f; p.release = 0.7f; p.legato = false; p.glideTime = 0.0f;
          // its FX: hyper/dimension, a free phaser, a ping-pong quarter-note delay through a band-pass (~2 kHz), no compressor
          p.fx.chorusMix = 0.4f; p.fx.phaserMode = PhaserMode::Free; p.fx.phaserRateHz = 0.4f; p.fx.phaserMix = 0.35f;
          p.fx.delayMix = 0.2f; p.fx.delaySync = true; p.fx.delayPingPong = true; p.fx.delayDiv = 6; p.fx.delayFeedback = 0.3f;
          p.fx.delayLowCut = 900; p.fx.delayHighCut = 4500; p.weightMode = Params::WeightMode::Off;
          add("NEO-GRIME", "Grime Knock", p); }
        { Params p = ng(0.6f, 3, 20, 130, 0.32f, 0.6f); // after "UMP": synced, a long fall, a fast filter pluck, a little glide
          p.warpAMode = (int)WarpMode::Sync; p.warpA = 0.37f;
          p.oscBOn = true; p.oscBTable = VOWEL; p.oscBMorph = 0.7f; p.oscBLevel = 0.3f; p.oscBUnison = 1;
          p.filterHz = Lane{ {0, 2200}, {0.34f, 130, -1} }; p.sustain = 0.0f; p.decay = 6.0f; p.release = 0.1f; p.glideTime = 0.16f;
          p.punchSemis = 7; p.punchTime = 0.09f; p.punchOnLegato = true; // Env 2 -> master tune: every note drops into place
          p.grit2Type = GritType::Muff; p.fx.spaceMix = 0.18f; p.fx.spaceDecay = 2.5f; p.fx.spaceDuck = 0.6f;
          p.weightMode = Params::WeightMode::Squeeze; p.weightAmount = 0.4f;
          add("NEO-GRIME", "Grime UMP", p); }
        { Params p = ng(0.66f, 5, 21, 300, 0.26f, 0.75f); // after "Hang": square-ish, both oscillators fall ~17 semitones over 0.4 s, hard clip after the filter
          p.oscBOn = true; p.oscBTable = BASIC; p.oscBMorph = 0.64f; p.oscBLevel = 0.55f; p.oscBUnison = 5; p.oscBDetune = 21;
          p.punchSemis = 17; p.punchTime = 0.12f; p.punchOnLegato = true; p.glideTime = 0.12f;
          p.grit2Type = GritType::Classic; p.grit2Tone = 0.6f; p.attack = 0.1f; p.release = 0.8f; p.subLevel = 0.46f;
          p.fx.chorusMix = 0.45f; p.weightMode = Params::WeightMode::Off;                       // hyper/dimension, hard clip and EQ: no compressor
          add("NEO-GRIME", "Grime Hang", p); }
        { Params p = ng(0.47f, 4, 22, 150, 0.24f, 0.6f); // after "Rain": a slow 440 ms swell, then a low-pass that rises and falls over each bar
          p.oscBOn = true; p.oscBTable = BASIC; p.oscBMorph = 0.66f; p.oscBSemi = 12; p.oscBLevel = 0.35f; p.oscBUnison = 1;
          p.attack = 0.44f; p.release = 0.05f; p.legato = false; p.glideTime = 0.0f; p.subLevel = 0.75f;
          p.filterHz = Lane{ {0, 180}, {0.8f, 1100, -1}, {3.0f, 1100}, {4.0f, 400, 1} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = false;
          p.fx.chorusMix = 0.4f; p.fx.spaceMix = 0.18f; p.fx.spaceDecay = 1.5f; p.fx.spaceDuck = 0.6f; // hyper/dimension, multiband, plate
          add("NEO-GRIME", "Grime Rain", p); }
        { Params p = ng(0.0f, 1, 0, 400, 0.10f, 0.7f); // after "Sport": one plain voice, asym grit after the filter darkened at ~330 Hz, multiband
          p.oscBOn = true; p.oscBTable = BASIC; p.oscBMorph = 1.0f; p.oscBLevel = 0.6f; p.oscBUnison = 1; p.oscBFine = 20;
          p.grit2Type = GritType::OdLed; p.grit2Tone = 0.25f; p.filterHz = Lane{ {0, 2400}, {0.35f, 650, -1} };
          p.fx.eqHighGain = -6; p.fx.eqHighFreq = 5000; p.fx.chorusMix = 0.35f; p.glideTime = 0.06f;
          add("NEO-GRIME", "Grime Sport", p); }
        { Params p = ng(0.08f, 7, 19, 3500, 0.26f, 0.45f); // after "TAKE": seven voices of an almost-sine, the filter mostly open, tape, a plain compressor
          p.grit2Type = GritType::OdSilicon; p.grit2Mix = 0.6f; p.analogSat = AnalogSat::Tape; p.analogAmount = 0.6f;
          p.filterHz = Lane{ {0, 3500} }; p.release = 1.3f; p.sustain = 0.68f; p.decay = 0.5f; p.glideTime = 0.12f; p.subLevel = 0.47f;
          p.weightMode = Params::WeightMode::Squeeze; p.weightAmount = 0.35f;
          add("NEO-GRIME", "Grime Take", p); }
        { Params p = ng(0.55f, 1, 0, 260, 0.27f, 0.75f); // after "Who": nothing sounds until a half-note pulse re-strikes it, opening the filter as it falls
          p.table = VOWEL; p.morph = Lane{ {0, 0.35f} }; p.subLevel = 0.0f;
          p.ampLane = Lane{ {0, 1.0f}, {2.0f, 0.06f, -3} }; p.ampLane.loop = true; p.ampLane.sync = true; p.ampLane.freeRun = false;
          p.filterHz = Lane{ {0, 2600}, {2.0f, 260, -3} }; p.filterHz.loop = true; p.filterHz.sync = true; p.filterHz.freeRun = false;
          p.warpAMode = (int)WarpMode::BendPlus; p.warpA = 0.15f; p.fx.spaceMix = 0.2f; p.fx.spaceDecay = 2.5f; p.fx.spaceDuck = 0.6f;
          p.weightMode = Params::WeightMode::Squeeze; p.weightAmount = 0.35f;
          add("NEO-GRIME", "Grime Who", p); }
        { Params p = base(); // after "Bass Kill" (play at C1): a two-voice sine with an 808 pitch knock, a dark driven low-pass
          // that the same envelope flicks open, then distortion (Serum's Sine Shaper) and a high shelf. No compressor.
          // Matched against a render of the original: harmonic profile, level over time and width all within a few dB
          // Macros as in the original: 1 shorten, 2 decay (of the knock), 3 dirt, 4 drive
          p.table = BASIC; p.morph = Lane{ {0, 0.02f} }; p.unison = 2; p.detuneCents = 8; p.width = 0.55f; p.toneLevel = 0.85f;
          p.subLevel = 0.0f; p.monoBelow = 0; p.toneLowCut = 20; // the oscillator carries the fundamental itself, wide all the way down (side -5 dB) p.legato = true; p.glideTime = 0.15f;
          p.punchSemis = 11; p.punchTime = 0.028f; p.punchShape = 0.0f; p.punchOnLegato = true;
          p.drive = Lane{ {0, 0.3f} }; p.gritType = GritType::OdSilicon; p.splitHz = 0; p.bite = 0.0f;   // the filter's own drive
          p.filterMode = FilterMode::LowPass12; p.filterHz = Lane{ {0, 16000}, {0.12f, 108, -2} }; p.filterQ = 1.0f; p.keyTrack = 0.0f;
          p.blockOn[BlkGritB] = true; p.grit2Type = GritType::Classic; p.grit2Drive = 1.2f; p.grit2Tone = 0.8f; p.grit2Mix = 0.25f; // measured: a hard clip blended in matches the original's shelf of odd harmonics
          p.fx.eqHighGain = 4; p.fx.eqHighFreq = 3000; // the buzz shelf
          p.analogSat = AnalogSat::Tape; p.analogAmount = 0.0f; p.weightMode = Params::WeightMode::Off; // no saturation (and keeps the warm default off)
          p.attack = 0.001f; p.sustain = 0.14f; p.decay = 10.0f; p.release = 1.5f; p.glue = 0.1f;
          p.macroSlots[0] = { { { MD_AmpDecay, -1.0f }, { MD_None, 1.0f }, { MD_None, 1.0f } } };
          p.macroSlots[1] = { { { MD_PunchTime, 1.0f }, { MD_None, 1.0f }, { MD_None, 1.0f } } };
          p.macroSlots[2] = { { { MD_GritAmount, 0.6f }, { MD_Grit2Drive, 0.3f }, { MD_None, 1.0f } } };
          p.macroSlots[3] = { { { MD_Grit2Drive, 0.62f }, { MD_None, 1.0f }, { MD_None, 1.0f } } };
          p.macro = { 0.5f, 0.0f, 0.0f, 0.25f };
          add("NEO-GRIME", "Grime Kill", p); }
    }

    // ---- FROM YOUR TRACKS: basses measured from the user's own bounces
    // Selene (The High Priestess): the solo bass bounce, F1 / F#1 with ~0.2 s glides. Measured: a saw body with a
    // little sub under it, 3 voices; the intro is dark (low-pass ~300 Hz) and wide all the way down; the drop opens to
    // ~1 kHz with light grit and chorus and keeps the sub mono (side -20 dB at 20-60 Hz). Within ~2.5-3.5 dB per harmonic.
    {
        auto selene = [&](bool drop) { Params p = base();
            p.table = tableMenuIndex("Analog Saw"); p.morph = Lane{ {0, drop ? 1.0f : 0.7f} }; p.unison = 3; p.detuneCents = 20; p.width = 1.0f;
            p.toneLevel = 0.8f; p.subLevel = drop ? 0.3f : 0.0f; p.punchSemis = 0; p.glideTime = 0.2f; p.legato = true;
            p.toneLowCut = 20; p.splitHz = 0; p.monoBelow = drop ? 100.0f : 0.0f;
            p.filterMode = FilterMode::LowPass24; p.filterHz = Lane{ {0, drop ? 1000.0f : 300.0f} }; p.filterQ = 0.7f; p.keyTrack = 0;
            p.drive = Lane{ {0, drop ? 0.2f : 0.1f} }; p.gritType = GritType::OdSilicon; p.gritMix = 0.7f;
            p.fx.chorusMix = drop ? 0.3f : 0.0f; p.analogSat = AnalogSat::Tape; p.analogAmount = 0.25f;
            if (! drop) { // the original had a phaser in the chain: low and slow, it gives the intro its near-full stereo
                p.fx.phaserMode = PhaserMode::Free; p.fx.phaserMix = 1.0f; p.fx.phaserRateHz = 0.5f; p.fx.phaserFeedback = 0.3f;
                p.fx.phaserStages = 0; p.fx.phaserCenter = 150.0f; p.fx.phaserDepth = 1.0f; }
            p.sustain = 1.0f; p.decay = 1.0f; p.release = 0.15f; p.glue = 0.2f; p.outGain = 0.6f;
            // macro 1 takes either one most of the way to the other: the filter, grit and chorus between intro and drop
            p.macroSlots[0] = { { { MD_FilterOffset, drop ? -0.43f : 0.43f }, { MD_GritAmount, drop ? -0.05f : 0.05f }, { MD_ChorusMix, drop ? -0.3f : 0.3f } } };
            p.scenes[0] = patchFromParams(p); return p; };
        add("FROM YOUR TRACKS", "Selene Intro", selene(false));
        add("FROM YOUR TRACKS", "Selene Drop", selene(true));
    }

    // ---- refresh of the older presets (the ones written before OSC B and Weight existed): a second oscillator where a
    // genre stacks two, and OTT-style multiband weight where a genre leans on it. Presets that already set either keep theirs.
    {
        auto has = [](const std::string& c, std::initializer_list<const char*> l) { for (auto* x : l) if (c == x) return true; return false; };
        for (auto& fp : v) {
            auto& p = fp.p; const auto& c = fp.category;
            if (c == "NEO-GRIME" || c == "KOAN SOUND" || fp.name.rfind("SOPHIE", 0) == 0) continue;
            bool changed = false;
            if (! p.oscBOn) {
                if (has(c, { "ROLLERS & REESE", "WAVE" })) {         // a second, slightly brighter stack of the same table
                    p.oscBOn = true; p.oscBTable = p.table; p.oscBMorph = std::min(1.0f, p.morph.eval(0) + 0.15f);
                    p.oscBLevel = 0.35f; p.oscBUnison = 3; p.oscBDetune = 12; changed = true;
                } else if (has(c, { "NEURO", "GRIT & INDUSTRIAL" })) { // fizz an octave up for the top end to bite on
                    p.oscBOn = true; p.oscBTable = tableMenuIndex("Analog Saw"); p.oscBMorph = 0.8f; p.oscBSemi = 12;
                    p.oscBLevel = 0.25f; p.oscBUnison = 3; p.oscBDetune = 14; changed = true;
                } else if (c == "80s") {                              // the classic second oscillator: a pulse, a few cents off
                    p.oscBOn = true; p.oscBTable = tableMenuIndex("Juno Pulse"); p.oscBMorph = 0.3f; p.oscBFine = 7;
                    p.oscBLevel = 0.3f; p.oscBUnison = 1; changed = true;
                } else if (c == "HYPERPOP") {                         // a glossy triangle an octave up
                    p.oscBOn = true; p.oscBTable = tableMenuIndex("Basic Shapes"); p.oscBMorph = 0.33f; p.oscBSemi = 12;
                    p.oscBLevel = 0.25f; p.oscBUnison = 1; changed = true;
                }
            }
            if (p.weightMode == Params::WeightMode::Off && p.sceneCount <= 1) { // scene presets keep their level-matched balance
                if (has(c, { "ROLLERS & REESE", "WAVE", "NEURO", "GRIME & NEURO", "HYPERPOP", "TAIL MOTION", "MOVEMENT",
                             "SLIDES & FORMANT", "SCENE MORPHS", "GRIT & INDUSTRIAL", "AMP & DRIVE", "TEXTURE" })) {
                    p.weightMode = Params::WeightMode::Multiband; p.weightAmount = c == "HYPERPOP" ? 0.5f : 0.35f; changed = true;
                }
            }
            if (changed) p.outGain *= has(c, { "HYPERPOP", "TEXTURE" }) ? 0.6f : 0.7f; // OSC B and the denser bands add level
        }
        // grit, re-voiced: in the references the distortion is blended under the clean tone and kept off the top
        // (Bass Kill matched with its clip at 25% mix), so in these genres the grit now blends (at most 75% wet) and
        // runs in bands: the mids snarl, the top above 2.5 kHz gets under half the drive and is partly left clean
        for (auto& fp : v) {
            auto& p = fp.p; const auto& c = fp.category;
            if (! has(c, { "ROLLERS & REESE", "WAVE", "NEURO", "GRIME & NEURO", "SLIDES & FORMANT", "TAIL MOTION", "MOVEMENT", "GRIT & INDUSTRIAL" })) continue;
            if (p.drive.eval(0) * p.driveAmount < 0.05f) continue;
            p.gritMix = std::min(p.gritMix, 0.75f);
            if (! p.gritBands) { p.gritBands = true; p.gritXover = 2500; p.gritMidDrive = 1.0f; p.gritHighDrive = 0.45f; p.gritHighMix = 0.7f; }
            if (c == "NEURO" || c == "GRIT & INDUSTRIAL") { p.gritHighDrive = 0.8f; p.gritHighMix = 0.85f; } // these want the fizz
        }
        // NEURO, measured against neurofunk references (Sonar loop, Black Octopus Machinery 4): theirs keep the sub mono
        // and on top, with everything from 300 Hz to 20 kHz sitting in a flat band 11-18 dB under it, bright and wide up top,
        // and the brightness moving with the filter. Ours were 8-25 dB too dark above 2 kHz because the filter came after
        // the grit: the grit now also runs after the filter (so the highs move with it), the top gets a shelf, the lows go mono.
        {
            const auto neuroPost = chainWith({ BlkFilter, BlkGritA, BlkGritB, BlkEnv, BlkAmp, BlkPhaser, BlkChorus, BlkDelay, BlkSpace });
            for (auto& fp : v) {
                if (fp.category != "NEURO") continue;
                auto& p = fp.p;
                if (std::abs(p.fx.eqHighGain) < 0.01f) { p.fx.eqHighGain = 8.0f; p.fx.eqHighFreq = 3000.0f; }
                p.monoBelow = std::max(p.monoBelow, 250.0f); p.gritHighDrive = std::max(p.gritHighDrive, 1.1f);
                if (fp.name == "Neuro Roller" || fp.name == "Neuro Talk" || fp.name == "Neuro Rip") {
                    p.chain = neuroPost; p.blockOn[BlkGritB] = true;
                    p.grit2Type = GritType::OdSilicon; p.grit2Drive = 0.6f; p.grit2Tone = 0.6f; p.grit2Mix = 0.8f;
                }
                // movement, re-shaped: the old loops ran one even up-down every 1/16 to 1/2 beat for as long as a note was held,
                // which reads as mechanical. In the references the tone jumps in uneven steps of an 1/8 or so and differs
                // note to note, so the loops are now two beats long, uneven, and start over with each note. The fast wobble
                // moved to the mod wheel (macro 1 = Wobble: a 1/16 filter wobble, none at rest)
                auto loopLane = [](Lane l) { l.loop = true; l.sync = true; l.freeRun = false; return l; };
                if (fp.name == "Neuro Rip") {
                    p.morph = loopLane(Lane{ {0, 0.3f}, {0.25f, 0.3f}, {0.75f, 0.8f, -2}, {1.25f, 0.5f}, {1.75f, 0.85f, -1}, {2.25f, 0.3f, 2} }); p.morph.loopStart = 1;
                    p.filterHz = loopLane(Lane{ {0, 500}, {0.5f, 1800, -1}, {0.75f, 700}, {1.25f, 2600, -1}, {1.5f, 900, 1}, {2.0f, 500} });
                } else if (fp.name == "Neuro Talk") {
                    p.morph = loopLane(Lane{ {0, 0.15f}, {0.5f, 0.85f, -1}, {0.75f, 0.35f}, {1.0f, 0.6f}, {1.5f, 0.9f, -1}, {2.0f, 0.15f, 1} });
                    p.filterHz = loopLane(Lane{ {0, 500}, {0.5f, 1400, -1}, {0.75f, 700}, {1.0f, 1000}, {1.5f, 1600, -1}, {2.0f, 500, 1} });
                } else if (fp.name == "Neuro Roller") {
                    p.filterHz = loopLane(Lane{ {0, 300}, {0.5f, 1800, -1}, {1.0f, 600, 1}, {1.25f, 2400, -1}, {1.5f, 900}, {2.0f, 300, 1} });
                } else if (fp.name == "Neuro Fuzz Cab") {
                    p.morph = loopLane(Lane{ {0, 0.3f}, {0.5f, 0.75f, -2}, {1.0f, 0.45f}, {1.5f, 0.85f, -1}, {2.0f, 0.3f, 2} });
                    p.filterHz = loopLane(Lane{ {0, 500}, {0.75f, 2000, -1}, {1.0f, 800}, {1.5f, 1600}, {2.0f, 500, 1} });
                }
                p.macroSlots[0] = { { { MD_Wobble, 1.0f }, { MD_None, 1.0f }, { MD_None, 1.0f } } };
                p.macro[0] = 0.0f; p.wheelDest = ModWheelDest::Macro1; p.motionRate = 2; // 1/16
                for (int k = 1; k < p.sceneCount; ++k) p.scenes[(size_t)k][SF_MotionRate] = 2.0f;
                p.scenes[0] = patchFromParams(p);
            }
        }
        // the rest of the older loops, same idea as NEURO: an even up-down every 1/16-1/8 read as mechanical, so these
        // run two beats with uneven steps. (Ruin Gate, Vessel Triplets, Reviver Neuro and Glossy Yoyo keep theirs: those
        // were measured from references or are the point of the preset.) Scene motion was set heavy in the SCENE MORPHS
        // showcase: wobble depth halved, chops softened, and nothing faster than 1/16 (1/32 -> 1/16, 1/16T -> 1/8T)
        for (auto& fp : v) {
            auto& p = fp.p; bool touched = false;
            auto loopLane = [](Lane l, int start = 0) { l.loop = true; l.sync = true; l.freeRun = false; l.loopStart = start; return l; };
            if (fp.name == "Fold Snarl") { p.morph = loopLane(Lane{ {0, 0.3f}, {0.25f, 0.3f}, {0.75f, 1.0f, -2}, {1.0f, 0.45f}, {1.5f, 0.85f, -1}, {2.25f, 0.3f, 2} }, 1); touched = true; }
            if (fp.name == "Neo-Grime Reese") { p.filterHz = loopLane(Lane{ {0, 16000}, {0.9f, 180, -2}, {1.0f, 16000}, {1.4f, 400, -2}, {1.5f, 16000}, {1.9f, 180, -2}, {2.0f, 16000} }); p.filterHz.freeRun = true; touched = true; }
            if (fp.name == "Glide Reese") { p.filterHz = loopLane(Lane{ {0, 700}, {0.5f, 1600, -1}, {0.75f, 900}, {1.25f, 1900, -1}, {2.0f, 700, 1} }); touched = true; }
            if (fp.category == "SCENE MORPHS") {
                for (int k = 0; k < std::max(1, p.sceneCount); ++k) {
                    auto& sc = p.scenes[(size_t)k];
                    sc[SF_MotionWobble] *= 0.5f; sc[SF_MotionChop] *= 0.75f;
                    if (std::lround(sc[SF_MotionRate]) == 3) sc[SF_MotionRate] = 2; else if (std::lround(sc[SF_MotionRate]) == 5) sc[SF_MotionRate] = 4;
                }
                p.motionWobble *= 0.5f; p.motionChop *= 0.75f; if (p.motionRate == 3) p.motionRate = 2; else if (p.motionRate == 5) p.motionRate = 4;
            }
            if (touched) p.scenes[0] = patchFromParams(p);
        }
        // the 80s basses were analog monosynths: their low-pass becomes the warm ladder (saturating, softening resonance)
        for (auto& fp : v) if (fp.category == "80s" && (fp.p.filterMode == FilterMode::LowPass24 || fp.p.filterMode == FilterMode::LowPass12)) fp.p.filterMode = FilterMode::Ladder;
        // low-end width matched per reference track (side level in the 20-120 Hz bands): Silk Road Assassins and Lilac.exe
        // are wide right down to the bottom (side -2..-8 dB), so there the stacks carry the lows instead of a centred sub;
        // Sorza and Slick are part-wide (-15 dB); the airy wave tracks are mono below ~60 Hz
        for (auto& fp : v) {
            struct W { const char* n; float mono, lowCut, subScale; };
            static const W ws[] = { { "Ruin Phase", 0, 25, 0.45f }, { "Ruin Gate", 0, 25, 0.45f }, { "Vessel Triplets", 50, 30, 0.7f },
                                    { "Ruin Reese", 0, 25, 0.5f }, { "Lilac Glide", 0, 25, 0.35f }, { "Phantom Bed", 0, 30, 0.5f },
                                    { "Phantom Talk", 0, 30, 0.5f }, { "Phantom Swoop", 0, 30, 0.5f },
                                    { "Air Wave", 60, 40, 1.0f }, { "Sea Neuro", 40, 35, 0.7f }, { "Divine Grime", 110, 35, 0.8f } };
            for (auto& w : ws) if (fp.name == w.n) { fp.p.monoBelow = w.mono; fp.p.toneLowCut = w.lowCut; fp.p.subLevel *= w.subScale; }
        }
        // a few that still peak over 0 dB on a hard-played phrase
        for (auto& fp : v) {
            static const std::pair<const char*, float> trims[] = { { "Round Robin Rider", 0.8f }, { "Foundry", 0.9f }, { "Koan Morph", 0.9f },
                                                                   { "Neuro FM Grind", 0.9f }, { "Fuzz Wall", 0.9f }, { "Bubble 808", 0.95f }, { "Shapeshifter", 0.88f } };
            for (auto& [n, g] : trims) if (fp.name == n) fp.p.outGain *= g;
        }
    }

    // a warm starting point: every preset that doesn't choose its own saturation gets a little tape
    for (auto& fp : v)
        if (fp.p.analogSat == AnalogSat::Off) { fp.p.analogSat = AnalogSat::Tape; fp.p.analogAmount = 0.25f; }
    return v;
}

} // namespace tf
