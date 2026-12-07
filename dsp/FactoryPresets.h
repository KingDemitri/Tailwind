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

    return v;
}

} // namespace tf
