// Tailform — core voice engine (mono/legato 808-style). No JUCE dependency, no allocation in process().
//
// Signal path
//   sub (clean sine, phase-locked)  ------------------------------------------------+--> amp --> mono< --> glue --> out
//   body (wavetable unison, scene-morphed) --> low cut --+--> [texture] --> [analog] --> split --+-- low (clean) --+
//                                                                                              +-- high --> grit --> motion filter --+
#pragma once
#include "Wavetable.h"
#include "Lane.h"
#include "SVF.h"
#include "Texture.h"
#include "Fx.h"
#include "Chain.h"
#include "Grit.h"
#include "Amp.h"
#include "Layers.h"
#include "StereoHarmonics.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace tf {

struct Comb
{
    std::vector<float> buf; int w = 0;
    void init(int n) { buf.assign((size_t)n, 0.0f); w = 0; }
    void reset() { std::fill(buf.begin(), buf.end(), 0.0f); }
    float tick(float x, float delay, float fb)
    {
        const int n = (int)buf.size();
        if (!(delay >= 1.0f)) delay = 1.0f; // NaN-safe: a bad value must never become an index
        delay = std::clamp(delay, 1.0f, (float)(n - 2));
        float rp = (float)w - delay; if (rp < 0) rp += (float)n;
        int i0 = (int)rp; const float fr = rp - (float)i0;
        if (i0 >= n) i0 -= n;            // rp can round up to exactly n: never read past the end of the buffer
        const int i1 = (i0 + 1) % n;
        const float d = buf[(size_t)i0] + fr * (buf[(size_t)i1] - buf[(size_t)i0]);
        const float y = x + fb * d;
        buf[(size_t)w] = std::tanh(y); // soft-limit the feedback path
        w = (w + 1) % n;
        return y;
    }
};


// Linkwitz-Riley 8th-order split (Butterworth-4 squared): 48 dB/oct, low + high sums to an allpass.
// Steep on purpose: heavy grit on the high band would otherwise amplify what leaks in from below the split.
struct Crossover
{
    std::array<SVF, 4> lp, hp;
    void set(float fc, float sr)
    {
        const float q[4] = { 0.54119610f, 1.30656296f, 0.54119610f, 1.30656296f };
        for (int i = 0; i < 4; ++i) { lp[(size_t)i].set(fc, q[i], sr); hp[(size_t)i].copyCoefsFrom(lp[(size_t)i]); }
    }
    void tick(float x, float& lo, float& hi)
    {
        float l, b, h;
        lo = x; for (auto& f : lp) { f.tick(lo, l, b, h); lo = l; }
        hi = x; for (auto& f : hp) { f.tick(hi, l, b, h); hi = h; }
    }
    void reset() { for (auto& f : lp) f.reset(); for (auto& f : hp) f.reset(); }
};

enum class FilterMode { Off = 0, Peak, Comb, PeakComb, LowPass12, LowPass24, HighPass, BandPass, Notch, Acid, Ladder };
enum class NoiseColor { White = 0, Pink, Crackle, Metallic };
enum class OscBMode { Mix = 0, FM, Ring, Sync };
enum class WarpMode { Off = 0, BendPlus, BendMinus, PWM, Sync };

// phase warping (like Serum's warp modes): reshapes how a cycle is read, so any table gets new shapes.
// Also returns how much the warp brightens the wave, so the right band-limited copy is used.
inline double warpPhase(double ph, int mode, float amt, float& brighten)
{
    brighten = 1.0f;
    if (mode == 0 || amt <= 0.0005f) return ph;
    switch ((WarpMode)mode) {
        case WarpMode::BendPlus: case WarpMode::BendMinus: { // squeeze toward (+) or away from (-) the middle of the cycle
            const double k = mode == (int)WarpMode::BendPlus ? 1.0 + 4.0 * amt : 1.0 / (1.0 + 4.0 * amt);
            brighten = (float)std::max(k, 1.0 / k);
            return ph < 0.5 ? 0.5 * std::pow(2.0 * ph, k) : 1.0 - 0.5 * std::pow(2.0 - 2.0 * ph, k);
        }
        case WarpMode::PWM: { // the first half of the wave squeezed into a narrower slice: pulse-width on any table
            const double w = 0.5 - 0.47 * amt;
            brighten = (float)(0.5 / w);
            return ph < w ? ph * 0.5 / w : 0.5 + (ph - w) * 0.5 / (1.0 - w);
        }
        case WarpMode::Sync: { // hard sync to itself: the cycle restarts faster than the pitch
            const double r = 1.0 + 7.0 * amt;
            brighten = (float)r;
            const double x = ph * r; return x - std::floor(x);
        }
        case WarpMode::Off: break;
    }
    return ph;
}
enum class ModWheelDest { Morph = 0, Filter, Grit, PitchDrop, Scene, Off, Macro1, Macro2, Macro3, Macro4 };

// macro destinations: each macro knob moves up to three of these, by a bipolar amount
enum MacroDest { MD_None = 0, MD_Morph, MD_GritAmount, MD_Bite, MD_GritTone, MD_GritMix, MD_FilterOffset, MD_FilterQ, MD_CombFb,
                 MD_Detune, MD_Width, MD_BodyLevel, MD_TexLevel, MD_TexShift, MD_Scene, MD_Grit2Drive, MD_AmpGain, MD_NoiseLevel,
                 MD_PhaserMix, MD_ChorusMix, MD_DelayMix, MD_SpaceMix, MD_SubLevel, MD_Pitch, MD_MotionSpeed, MD_Accent, MD_QuickCutoff,
                 MD_OscBLevel, MD_OscBMorph, MD_OscBMod, MD_WarpA, MD_WarpB, MD_AmpDecay, MD_PunchTime, MD_Punch, MD_Wobble, MD_Movement,
                 MD_Count };
inline const char* macroDestName(int d)
{
    static const char* n[MD_Count] = { "-", "Morph", "Grit Amount", "Bite", "Grit Tone", "Grit Mix", "Filter Offset", "Filter Q", "Comb FB",
        "Detune", "Width", "Body Level", "Texture Level", "Texture Shift", "Scene", "Grit 2 Drive", "Amp Gain", "Noise Level",
        "Phaser Mix", "Chorus Mix", "Delay Mix", "Space Mix", "Sub Level", "Pitch", "Motion Speed", "Accent", "Quick Cutoff",
        "Osc B Level", "Osc B Morph", "Osc B Mod", "Warp A", "Warp B", "Amp Decay", "Punch Time", "Punch", "Wobble", "Movement" };
    return n[std::clamp(d, 0, MD_Count - 1)];
}
constexpr int NumMacros = 4, MacroSlots = 3;
struct MacroSlot { int dest = MD_None; float amount = 1.0f; };
enum class SceneNoteMode { Off = 0, Velocity, RoundRobin, Random };
enum class AnalogSat { Off = 0, Tape, Transformer, Tube, Console, Warm };

enum LaneId { LaneDrift = 0, LaneMorph, LaneDrive, LaneFilter, LaneScene, LaneAmp, NumLanes };

// ---------------- scenes ----------------
// A scene is the part of the sound that may change between "different basses": the body and its
// grit/filter treatment. Sub, pitch and amp are the shared foundation and never morph.
inline float smoothGate(float a, float b, float x) { const float t = std::clamp((x - a) / std::max(b - a, 1e-6f), 0.0f, 1.0f); return t * t * (3 - 2 * t); }

enum SceneField {
    SF_Table = 0, SF_ToneLevel, SF_MorphOffset, SF_ToneLowCut, SF_Unison, SF_Detune, SF_Width,
    SF_Bite, SF_DriveAmount, SF_FilterMode, SF_FilterOffset, SF_FilterQ, SF_FilterGain, SF_CombFb,
    SF_TexLevel, SF_TexSemi, SF_TexMorph, SF_TexShift, SF_TexRing, SF_TexRingRatio, SF_TexResoMix, SF_TexResoDecay,
    SF_TexFold, SF_TexCrush, SF_TexChop, SF_TexFxSend,
    SF_Chain, SF_GritType, SF_GritTone, SF_GritMix, SF_Grit2Drive,
    SF_OscBTable, SF_OscBLevel, SF_OscBMorph, SF_OscBMod, SF_WarpA, SF_WarpB,
    SF_MotionRate, SF_MotionChop, SF_MotionWobble, // per-scene rhythm: chop the whole voice / wobble the filter, locked to the beat
    SF_Count
};
enum class Interp { Linear, Log, Nearest };
struct SceneFieldInfo { const char* name; Interp interp; };
inline const SceneFieldInfo& sceneFieldInfo(int f)
{
    static const SceneFieldInfo info[SF_Count] = {
        { "table", Interp::Nearest }, { "toneLevel", Interp::Linear }, { "morphOffset", Interp::Linear },
        { "toneLowCut", Interp::Log }, { "unison", Interp::Nearest }, { "detune", Interp::Linear }, { "width", Interp::Linear },
        { "bite", Interp::Linear }, { "driveAmount", Interp::Linear }, { "filterMode", Interp::Nearest },
        { "filterOffset", Interp::Linear }, { "filterQ", Interp::Log }, { "filterGain", Interp::Linear }, { "combFb", Interp::Linear },
        { "texLevel", Interp::Linear }, { "texSemi", Interp::Linear }, { "texMorph", Interp::Linear }, { "texShift", Interp::Linear },
        { "texRing", Interp::Linear }, { "texRingRatio", Interp::Log }, { "texResoMix", Interp::Linear }, { "texResoDecay", Interp::Linear },
        { "texFold", Interp::Linear }, { "texCrush", Interp::Linear }, { "texChop", Interp::Linear }, { "texFxSend", Interp::Linear },
        { "chain", Interp::Nearest }, { "gritType", Interp::Nearest }, { "gritTone", Interp::Linear }, { "gritMix", Interp::Linear },
        { "grit2Drive", Interp::Linear },
        { "oscBTable", Interp::Nearest }, { "oscBLevel", Interp::Linear }, { "oscBMorph", Interp::Linear }, { "oscBMod", Interp::Linear },
        { "warpA", Interp::Linear }, { "warpB", Interp::Linear },
        { "motionRate", Interp::Nearest }, { "motionChop", Interp::Linear }, { "motionWobble", Interp::Linear },
    };
    return info[f];
}
struct ScenePatch
{
    std::array<float, SF_Count> v {};
    float& operator[](int i) { return v[(size_t)i]; }
    float operator[](int i) const { return v[(size_t)i]; }
};
constexpr int MaxScenes = 8;

inline ScenePatch lerpPatch(const ScenePatch& a, const ScenePatch& b, float w)
{
    ScenePatch r;
    for (int f = 0; f < SF_Count; ++f) {
        switch (sceneFieldInfo(f).interp) {
            case Interp::Linear:  r[f] = a[f] + (b[f] - a[f]) * w; break;
            case Interp::Log: {
                const float la = std::log(std::max(a[f], 1e-4f)), lb = std::log(std::max(b[f], 1e-4f));
                r[f] = std::exp(la + (lb - la) * w); break;
            }
            case Interp::Nearest: r[f] = w < 0.5f ? a[f] : b[f]; break;
        }
    }
    return r;
}

struct Params
{
    // pitch
    float punchSemis = 7.0f, punchTime = 0.04f, punchShape = 0.0f;   // 808 pitch drop (negative = swoop up): start offset + exp time constant
    Lane  drift { {0, 0} };                        // semitones over the note's life
    float glideTime = 0.06f; bool legato = true; bool punchOnLegato = false;
    float bendRange = 2.0f;                        // semitones, up to 48

    // sub (clean, mono, phase-locked)
    float subLevel = 1.0f; int subOct = 0; float subDrive = 0.0f;

    // body / tone layer (these are the edit scene's values; see scenes below)
    int   table = 0;
    float toneLevel = 0.5f;
    Lane  morph { {0, 0.3f} };
    float toneLowCut = 70.0f;
    int   unison = 3; float detuneCents = 8.0f; float width = 0.7f;

    // grit
    Lane  drive { {0, 0.2f} };                     // 0..1
    float bite = 0.5f, biteTime = 0.03f;          // extra drive burst at the attack
    GritType gritType = GritType::Classic; float gritTone = 0.5f, gritMix = 1.0f;
    // grit bands: split the grit into mids and highs at gritXover, each with its own drive (as a share of the grit
    // amount) and blend, so the mids can snarl while the top stays clean or fizzes on its own. The lows below SPLIT
    // stay clean as before.
    bool gritBands = false; float gritXover = 2500.0f, gritMidDrive = 1.0f, gritHighDrive = 0.5f, gritHighMix = 1.0f;
    float gritScale = 1.0f; // a global trim on every preset's grit (the logo menu), not saved with presets
    GritType grit2Type = GritType::OdLed; float grit2Drive = 0.5f, grit2Tone = 0.5f, grit2Mix = 1.0f;
    bool hq = false;                               // 4x oversampled grit + amp

    // second oscillator (its table / level / morph / mod depth are scene fields, like the body's)
    bool  oscBOn = false; int oscBTable = 6; float oscBLevel = 0.5f, oscBMorph = 0.5f, oscBFollow = 0.0f;
    float oscBSemi = 0.0f, oscBFine = 0.0f; int oscBUnison = 1; float oscBDetune = 10.0f;
    OscBMode oscBMode = OscBMode::Mix; float oscBMod = 0.3f;
    int warpAMode = 0, warpBMode = 0; float warpA = 0.0f, warpB = 0.0f;
    AmpParams amp;
    SHParams sh; // stereo harmonics on the bass band, after the chain

    // motion filter
    FilterMode filterMode = FilterMode::Peak;
    Lane  filterHz { {0, 400.0f} };
    float filterQ = 5.0f, filterGain = 2.0f, combFb = 0.6f;

    // amp
    float attack = 0.001f, decay = 2.5f, sustain = 0.6f, release = 0.12f;
    float click = 0.2f, velSens = 0.5f;
    Lane  ampLane { {0, 1.0f} };                   // volume over the note (whole voice, sub included): reverse swells, gates

    // filter extras: key tracking, the acid ladder's ping, accent, and a quick envelope instead of the FILTER curve
    float keyTrack = 0.0f;                         // 0..1: the filter (and comb) follow the note, 1 = fully
    float acidPing = 0.0f;                         // strike the resonant filter at each note start
    float accent = 0.0f, accentThreshold = 0.8f;   // notes at or above the threshold velocity get the accent
    bool  quickEnv = false;                        // filter from Cutoff / Env Mod / Decay instead of the FILTER curve
    float qeCutoff = 300.0f, qeEnvMod = 0.5f, qeDecay = 0.25f;

    // noise inside the body (goes through grit, filter, comb with everything else)
    float noiseLevel = 0.0f; NoiseColor noiseColor = NoiseColor::White; float noiseMorph = 0.0f;
    float noiseBurst = 0.0f, noiseBurstTime = 0.03f;
    float noiseLowCut = 20.0f, noiseHighCut = 20000.0f; // band the noise (20 Hz / 20 kHz = open)

    // transient layer: a one-shot at each note start
    bool  transOn = false; int transType = 0; float transLevel = 0.5f, transPitch = 0.0f, transDecay = 1.0f; bool transClean = true;

    // play
    ModWheelDest wheelDest = ModWheelDest::Morph;
    std::array<float, NumMacros> macro {};
    std::array<std::array<MacroSlot, MacroSlots>, NumMacros> macroSlots {};

    // macros (automatable offsets on top of the lanes)
    float motionSpeed = 1.0f, driftAmount = 1.0f, morphOffset = 0.0f, driveAmount = 1.0f, filterOffsetOct = 0.0f;

    // scenes
    Lane  sceneLane { {0, 0.0f} };                 // 0..1 across the used scenes
    int   sceneCount = 1;                          // 1 = scenes off
    int   editScene = 0;                           // the scene the knobs are showing; its values come from the fields above
    std::array<ScenePatch, MaxScenes> scenes {};
    std::array<float, MaxScenes> sceneGain { 1, 1, 1, 1, 1, 1, 1, 1 };
    SceneNoteMode sceneNoteMode = SceneNoteMode::Off;
    float sceneMacro = 0.0f, sceneGlide = 0.04f;
    bool  levelMatch = true;

    // texture layer (the industrial top layer)
    TextureParams tex;

    // FX page: phaser / chorus / space on body + texture, EQ on everything
    FxParams fx;

    // analog: per-note drift, and saturation on the body + texture (never the sub)
    float analogDrift = 0.0f;
    float movement = 1.0f; // scales every looping lane and the scene motion: 0 = still, 1 = as drawn, 2 = double
    AnalogSat analogSat = AnalogSat::Off; float analogAmount = 0.5f;
    float analogScale = 1.0f; // a global trim on every preset's analog amount (the logo menu), not saved with presets

    // crossover: grit + motion filter only above this (0 = whole band)
    float splitHz = 0.0f;

    // processing order of the top path (per scene) and each block's on/off dot
    ChainOrder chain = defaultChain();
    std::array<bool, NumBlocks> blockOn { true, true, false, true, false, true, true, true, true };

    // master
    float glue = 0.3f, outGain = 0.8f;
    // scene motion (also stored per scene): rate = 1/4 1/8 1/16 1/32 1/8T 1/16T
    int motionRate = 2; float motionChop = 0.0f, motionWobble = 0.0f;
    // weight: the bass leaning on itself. Squeeze = it compresses and breathes back per note; Pump = it ducks on the beat
    enum class WeightMode { Off = 0, Squeeze, Pump, Multiband }; // Multiband: OTT-style, every band pushed toward the same level
    WeightMode weightMode = WeightMode::Off; float weightAmount = 0.5f; int weightRate = 1; // Pump: 1/2 1/4 1/8
    float monoBelow = 100.0f; // Hz; side signal is high-passed here (0 = off)

    Lane& lane(int id)
    {
        switch (id) {
            case LaneDrift: return drift;
            case LaneMorph: return morph;
            case LaneDrive: return drive;
            case LaneFilter: return filterHz;
            case LaneAmp: return ampLane;
            default: return sceneLane;
        }
    }
    const Lane& lane(int id) const { return const_cast<Params*>(this)->lane(id); }
};

inline ScenePatch patchFromParams(const Params& p)
{
    ScenePatch s;
    s[SF_Table] = (float)p.table; s[SF_ToneLevel] = p.toneLevel; s[SF_MorphOffset] = p.morphOffset;
    s[SF_ToneLowCut] = p.toneLowCut; s[SF_Unison] = (float)p.unison; s[SF_Detune] = p.detuneCents; s[SF_Width] = p.width;
    s[SF_Bite] = p.bite; s[SF_DriveAmount] = p.driveAmount; s[SF_FilterMode] = (float)(int)p.filterMode;
    s[SF_FilterOffset] = p.filterOffsetOct; s[SF_FilterQ] = p.filterQ; s[SF_FilterGain] = p.filterGain; s[SF_CombFb] = p.combFb;
    const auto& t = p.tex;
    s[SF_TexLevel] = t.level; s[SF_TexSemi] = t.semi; s[SF_TexMorph] = t.morph; s[SF_TexShift] = t.shiftHz;
    s[SF_TexRing] = t.ring; s[SF_TexRingRatio] = t.ringRatio; s[SF_TexResoMix] = t.resoMix; s[SF_TexResoDecay] = t.resoDecay;
    s[SF_TexFold] = t.fold; s[SF_TexCrush] = t.crush; s[SF_TexChop] = t.chop; s[SF_TexFxSend] = t.fxSend;
    s[SF_Chain] = (float)encodeChain(p.chain);
    s[SF_GritType] = (float)(int)p.gritType; s[SF_GritTone] = p.gritTone; s[SF_GritMix] = p.gritMix; s[SF_Grit2Drive] = p.grit2Drive;
    s[SF_OscBTable] = (float)p.oscBTable; s[SF_OscBLevel] = p.oscBLevel; s[SF_OscBMorph] = p.oscBMorph; s[SF_OscBMod] = p.oscBMod;
    s[SF_WarpA] = p.warpA; s[SF_WarpB] = p.warpB;
    s[SF_MotionRate] = (float)p.motionRate; s[SF_MotionChop] = p.motionChop; s[SF_MotionWobble] = p.motionWobble;
    return s;
}

inline void applyTexFields(const ScenePatch& s, TextureParams& t)
{
    t.level = s[SF_TexLevel]; t.semi = s[SF_TexSemi]; t.morph = s[SF_TexMorph]; t.shiftHz = s[SF_TexShift];
    t.ring = s[SF_TexRing]; t.ringRatio = s[SF_TexRingRatio]; t.resoMix = s[SF_TexResoMix]; t.resoDecay = s[SF_TexResoDecay];
    t.fold = s[SF_TexFold]; t.crush = s[SF_TexCrush]; t.chop = s[SF_TexChop]; t.fxSend = s[SF_TexFxSend];
}

inline void applyPatch(const ScenePatch& s, Params& p)
{
    p.table = (int)std::lround(s[SF_Table]); p.toneLevel = s[SF_ToneLevel]; p.morphOffset = s[SF_MorphOffset];
    p.toneLowCut = s[SF_ToneLowCut]; p.unison = (int)std::lround(s[SF_Unison]); p.detuneCents = s[SF_Detune]; p.width = s[SF_Width];
    p.bite = s[SF_Bite]; p.driveAmount = s[SF_DriveAmount]; p.filterMode = (FilterMode)(int)std::lround(s[SF_FilterMode]);
    p.filterOffsetOct = s[SF_FilterOffset]; p.filterQ = s[SF_FilterQ]; p.filterGain = s[SF_FilterGain]; p.combFb = s[SF_CombFb];
    applyTexFields(s, p.tex);
    p.chain = decodeChain((int)std::lround(s[SF_Chain]));
    p.gritType = (GritType)std::clamp((int)std::lround(s[SF_GritType]), 0, NumGritTypes - 1);
    p.gritTone = s[SF_GritTone]; p.gritMix = s[SF_GritMix]; p.grit2Drive = s[SF_Grit2Drive];
    p.oscBTable = (int)std::lround(s[SF_OscBTable]); p.oscBLevel = s[SF_OscBLevel]; p.oscBMorph = s[SF_OscBMorph]; p.oscBMod = s[SF_OscBMod];
    p.warpA = s[SF_WarpA]; p.warpB = s[SF_WarpB];
    p.motionRate = (int)std::lround(s[SF_MotionRate]); p.motionChop = s[SF_MotionChop]; p.motionWobble = s[SF_MotionWobble];
}

class Engine
{
public:
    Engine()
    {
        for (int i = 0; i < NumLanes; ++i) p.lane(i).pts.reserve(64);
        held.reserve(128);
    }

    Params p;

    // live values for the UI (written by the audio thread)
    std::atomic<float> uiNoteTime { -1.0f }, uiMorph { 0.0f }, uiEnv { 0.0f }, uiScenePos { 0.0f };
    std::array<std::atomic<float>, NumLanes> uiLaneTime {};   // each lane's own clock (s or beats), -1 = idle

    // host tempo / position, set once per block before process()
    void setTransport(double bpmIn, bool playing, double ppqAtBlockStart)
    {
        bpm = bpmIn > 1.0 ? bpmIn : 120.0; hostPlaying = playing; blockPpq = ppqAtBlockStart; transportSamples = 0;
    }

    // custom (imported) wavetable, swapped in by the message thread; owner keeps it alive
    std::atomic<const WaveTable*> customTable { nullptr };
    static int customTableIndex() { return TableBank::CustomIndex; }

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (auto& c : comb) c.init((int)(sr / 15.0f) + 4);
        gritUnitA.prepare(sr); gritUnitB.prepare(sr); gritUnitH.prepare(sr); gritXSet = -1; ampUnit->prepare(sr);
        noise.prepare(sr); transient.prepare(sr); stereoHarm.prepare(sr);
        texture.prepare(sr);
        fxUnit.prepare(sr);
        meterC = std::exp(-1.0f / (0.15f * sr));
        reset();
    }

    void reset()
    {
        active = false; env = 0; held.clear();
        for (auto& f : hpf) f.reset();
        nzHp.reset(); nzLp.reset();
        for (auto& f : pk) f.reset();
        for (auto& f : pk2) f.reset();
        for (auto& c : comb) c.reset();
        gritUnitA.reset(); gritUnitB.reset(); gritUnitH.reset(); for (auto& f : gritX) f.reset(); ampUnit->reset();
        noise.reset(); stereoHarm.reset(); wEnv = 0.0f; wGain = 1.0f; for (auto& f : wbLo) f.reset(); for (auto& f : wbHi) f.reset(); wbEnv = {}; wbGain = { 1.0f, 1.0f, 1.0f }; wbCount = 0; wbIn = wbOut = 0; wbNorm = 1; for (auto& c : ladder) c.fill(0.0f); for (auto& c : warm) c.fill(0.0f); edgeL = edgeR = 0; accentEnv = accentCharge = 0; pingLeft = 0;
        for (auto& x : split) x.reset();
        sideHp.reset();
        texture.reset();
        fxUnit.reset();
    }

    Texture texture; // public so the plugin can hand it samples / the custom table
    TransientLayer transient; // public: the plugin hands it the user's one-shot

    void setPitchBend(float norm) { bend = std::clamp(norm, -1.0f, 1.0f); }   // -1..1
    void setModWheel(float v)     { modWheel = std::clamp(v, 0.0f, 1.0f); }

    void noteOn(int note, float velocity)
    {
        const bool wasHeld = !held.empty();
        if (!active) { wEnv = 0.0f; wGain = 1.0f; wbEnv = {}; wbGain = { 1.0f, 1.0f, 1.0f }; wbIn = wbOut = 0; wbNorm = 1; } // weight starts fresh from silence
        if (held.size() < held.capacity()) held.push_back(note);
        target = (float)note;
        pickNoteScene(velocity);
        if (p.accent > 0.0f && velocity >= p.accentThreshold) { // 303-style: accents in a row stack up
            accentCharge += (1.0f - accentCharge) * 0.5f; accentEnv = 1.0f;
        } else accentEnv = 0.0f;
        const float v = 1.0f - p.velSens * (1.0f - std::clamp(velocity, 0.0f, 1.0f));
        if (wasHeld && p.legato && active) {
            if (p.punchOnLegato) tPunch = 0;
            texture.noteStart(false); // texture hits retrigger on every note, slides included
            return; // glide, no retrigger (the scene still moves on, morphing into the next sound)
        }
        trigger(v);
    }

    void noteOff(int note)
    {
        held.erase(std::remove(held.begin(), held.end(), note), held.end());
        if (held.empty()) stage = Stage::Release;
        else target = (float)held.back();
    }

    void allNotesOff() { held.clear(); stage = Stage::Release; }

    // a lane's clock: note time or free-running time, in seconds or beats, scaled by Motion Speed
    float laneTime(int i, float speed) const
    {
        const Lane& l = p.lane(i);
        double base;
        if (l.sync) {
            if (l.freeRun) base = hostPlaying ? blockPpq + (double)transportSamples * bpm / (60.0 * sr) : freeT * bpm / 60.0;
            else           base = (double)t * bpm / 60.0;
        } else base = l.freeRun ? freeT : (double)t;
        return (float)(base * speed);
    }

    void process(float* L, float* R, int n)
    {
        computeMacroOffsets();
        applyGlobalMacros(); // first: some macros move envelope times used just below
        const float inv = 1.0f / sr;
        const float glideC = p.glideTime > 0 ? 1.0f - std::exp(-inv / p.glideTime) : 1.0f;
        // decay/release values are "time to fall 60 dB", which is what the knobs should mean
        const float decC = std::exp(-6.9078f * inv / std::max(p.decay, 1e-3f));
        const float relC = std::exp(-6.9078f * inv / std::max(p.release, 1e-3f));
        const float sceneC = p.sceneGlide > 0 ? 1.0f - std::exp(-inv / p.sceneGlide) : 1.0f;
        const float speed = std::max(p.motionSpeed, 0.01f);
        const int nScenes = std::clamp(p.sceneCount, 1, MaxScenes);
        // the scene set for this block: stored scenes, with the edit scene taken live from the knobs
        work = p.scenes;
        const int edit = nScenes > 1 ? std::clamp(p.editScene, 0, nScenes - 1) : 0;
        work[(size_t)edit] = patchFromParams(p);
        if (std::abs(splitHz - p.splitHz) > 1e-3f) { splitHz = p.splitHz; if (splitHz > 0) for (auto& x : split) x.set(splitHz, sr); }

        float lastMorph = uiMorph.load(std::memory_order_relaxed);
        const float accentC = std::exp(-inv / 0.15f);
        accentCharge *= std::exp(-(float)n * inv / 0.6f); // the stack drains between accents
        uint32_t blockRan = 0;

        for (int s = 0; s < n; ++s) {
            float outL = 0, outR = 0;
            float tl = 0, tr = 0, lowL = 0, lowR = 0, texDryL = 0, texDryR = 0, A = 0, vca = 0, clk = 0, transTop = 0; // top = body + texture
            freeT += inv; ++transportSamples;
            const bool wasActive = active;
            if (active) {
                switch (stage) {
                    case Stage::Attack:
                        env += inv / std::max(p.attack, 1e-4f);
                        if (env >= 1) { env = 1; stage = Stage::Decay; }
                        break;
                    case Stage::Decay: env = p.sustain + (env - p.sustain) * decC; break;
                    case Stage::Release:
                        env *= relC;
                        if (env < 1e-5f) { active = false; env = 0; }
                        break;
                }

                // ---- scene position (control rate)
                if ((s & 7) == 0 || snapScene) {
                    const float wheelScene = p.wheelDest == ModWheelDest::Scene ? modWheel : 0.0f;
                    const float tgt = std::clamp(p.sceneLane.evalMoved(laneTime(LaneScene, speed), p.movement) + p.sceneMacro + noteSceneOffset + wheelScene
                                                 + macroOff[MD_Scene], 0.0f, 1.0f);
                    if (snapScene) { scenePos = tgt; snapScene = false; }
                    else scenePos += (tgt - scenePos) * std::min(1.0f, sceneC * 8.0f);
                    const float x = scenePos * (float)(nScenes - 1);
                    si0 = std::clamp((int)x, 0, nScenes - 1);
                    si1 = std::min(si0 + 1, nScenes - 1);
                    sw = x - (float)si0;
                    sp = nScenes > 1 ? lerpPatch(work[(size_t)si0], work[(size_t)si1], sw) : work[0];
                    applySceneMacros(sp);
                    sceneLevel = p.levelMatch && nScenes > 1
                               ? p.sceneGain[(size_t)si0] + (p.sceneGain[(size_t)si1] - p.sceneGain[(size_t)si0]) * sw : 1.0f;
                    tableA = &tableFor((int)std::lround(work[(size_t)si0][SF_Table]));
                    tableB = &tableFor((int)std::lround(work[(size_t)si1][SF_Table]));
                    curUnison = std::clamp((int)std::lround(sp[SF_Unison]), 1, 7);
                    if (phaseResetPending) { resetUnisonPhases(); phaseResetPending = false; } // needs this note's voice count
                    texNow = p.tex; applyTexFields(sp, texNow);
                }

                cur += (target - cur) * glideC;
                float analogCents = 0.0f;
                if (p.analogDrift > 0.0f) { // a slow random wander on top of this note's own offset
                    if (--wanderCount <= 0) { wanderCount = (int)(sr * 0.05f); wanderTarget = randBipolar(); }
                    wander += (wanderTarget - wander) * (inv / 0.35f);
                    analogCents = p.analogDrift * (noteDriftCents + 4.0f * wander);
                }
                const float wheelDrop = p.wheelDest == ModWheelDest::PitchDrop ? -36.0f * modWheel : 0.0f; // sub drops, up to 3 octaves
                const float pEnv = std::exp(-tPunch / std::max(p.punchTime, 1e-4f));
                float punchNow = p.punchSemis * pEnv;
                if (p.punchShape > 0.0f && pEnv > 1e-5f) // in Hz: falls fast through the top, then snaps into the note
                    punchNow += p.punchShape * (12.0f * std::log2(std::max(1e-6f, 1.0f + (std::exp2(p.punchSemis / 12.0f) - 1.0f) * pEnv)) - punchNow);
                const float pitch = cur + punchNow
                                  + p.driftAmount * p.drift.evalMoved(laneTime(LaneDrift, speed), p.movement) + bend * p.bendRange + analogCents * 0.01f + wheelDrop
                                  + 12.0f * macroOff[MD_Pitch];
                const float f0 = 440.0f * std::exp2((pitch - 69.0f) / 12.0f);

                // ---- sub
                const float subF = f0 * std::exp2((float)p.subOct);
                subPhase += subF * inv; subPhase -= std::floor(subPhase);
                float sub = std::sin(2.0f * (float)M_PI * (float)subPhase);
                if (p.subDrive > 0) { const float g = 1 + p.subDrive * 4; sub = std::tanh(g * sub) / std::tanh(g); }

                // ---- body (unison; centre voice phase-locked to sub; crossfades tables between scenes)
                const float morphLane = p.morph.evalMoved(laneTime(LaneMorph, speed), p.movement);
                const float wheelMorph = p.wheelDest == ModWheelDest::Morph ? modWheel * 0.5f : 0.0f;
                const float morph = std::clamp(morphLane + sp[SF_MorphOffset] + wheelMorph, 0.0f, 1.0f);
                lastMorph = morph;
                const float detune = sp[SF_Detune], width = sp[SF_Width];
                float warpBright = 1.0f;
                const bool warpOnA = p.warpAMode != 0 && sp[SF_WarpA] > 0.0005f;
                if (warpOnA) warpPhase(0.25, p.warpAMode, sp[SF_WarpA], warpBright);
                // ---- oscillator B first: it can be heard, and it can modulate A (FM / ring / sync)
                float bCentre = 0.0f, bL = 0.0f, bR = 0.0f; bool bWrapped = false;
                if (p.oscBOn) {
                    const float fB = f0 * std::exp2((p.oscBSemi + 0.01f * p.oscBFine) / 12.0f);
                    const float morphB = std::clamp(sp[SF_OscBMorph] + p.oscBFollow * morphLane, 0.0f, 1.0f);
                    const WaveTable& tB = tableFor((int)std::lround(sp[SF_OscBTable]));
                    const int UB = std::clamp(p.oscBUnison, 1, 7);
                    float brB = 1.0f; const bool warpOnB = p.warpBMode != 0 && sp[SF_WarpB] > 0.0005f;
                    if (warpOnB) warpPhase(0.25, p.warpBMode, sp[SF_WarpB], brB);
                    const float mipB = WaveTable::mipFor(fB * brB * std::exp2(p.oscBDetune / 1200.0f), sr);
                    for (int u = 0; u < UB; ++u) {
                        const float pos = UB > 1 ? (2.0f * (float)u / (float)(UB - 1) - 1.0f) : 0.0f;
                        double& ph = uPhaseB[(size_t)u];
                        const double prev = ph;
                        ph += fB * std::exp2(pos * p.oscBDetune / 1200.0f) * inv; ph -= std::floor(ph);
                        float dummy; const double rp = warpOnB ? warpPhase(ph, p.warpBMode, sp[SF_WarpB], dummy) : ph;
                        const float v = tB.read(rp, morphB, mipB);
                        if (u == UB / 2) { bCentre = v; bWrapped = ph < prev; }
                        const float pan = pos * width;
                        bL += v * std::sqrt(0.5f * (1 - pan)); bR += v * std::sqrt(0.5f * (1 + pan));
                    }
                    const float nB = 1.0f / std::sqrt((float)UB); bL *= nB; bR *= nB;
                }
                const auto modeB = p.oscBOn ? p.oscBMode : OscBMode::Mix;
                const float modDepth = sp[SF_OscBMod];
                if (modeB == OscBMode::Sync && bWrapped)  // A restarts with B's cycle
                    for (int u = 0; u < curUnison; ++u) uPhase[(size_t)u] = 0.0;
                const float fA = modeB == OscBMode::Sync ? f0 * std::exp2(2.0f * modDepth) : f0; // synced A rises up to 2 octaves
                const float fmIndex = modeB == OscBMode::FM ? 1.5f * modDepth : 0.0f;
                const float mip = WaveTable::mipFor(fA * warpBright * std::exp2(detune / 1200.0f) * (1.0f + 4.0f * fmIndex), sr);
                const bool twoTables = tableA != tableB && sw > 0.001f && sw < 0.999f;
                const WaveTable& tA = sw >= 0.999f ? *tableB : *tableA;
                const int U = curUnison;
                for (int u = 0; u < U; ++u) {
                    const float pos = U > 1 ? (2.0f * (float)u / (float)(U - 1) - 1.0f) : 0.0f;
                    const float ratio = std::exp2(pos * detune / 1200.0f);
                    double& ph = uPhase[(size_t)u];
                    ph += fA * ratio * inv; ph -= std::floor(ph);
                    double rp = ph;
                    if (fmIndex > 0.0f) { rp += (double)(fmIndex * bCentre); rp -= std::floor(rp); }
                    if (warpOnA) { float dummy; rp = warpPhase(rp, p.warpAMode, sp[SF_WarpA], dummy); }
                    float v = tA.read(rp, morph, mip);
                    if (twoTables) v += (tableB->read(rp, morph, mip) - v) * sw;
                    const float pan = pos * width;
                    tl += v * std::sqrt(0.5f * (1 - pan));
                    tr += v * std::sqrt(0.5f * (1 + pan));
                }
                const float uNorm = 1.0f / std::sqrt((float)U);
                tl *= uNorm; tr *= uNorm;
                if (p.oscBOn) {
                    if (modeB == OscBMode::Ring) { const float rm = 1.0f - modDepth + modDepth * 1.6f * bCentre; tl *= rm; tr *= rm; }
                    const float lvB = sp[SF_OscBLevel];
                    tl += lvB * bL; tr += lvB * bR;
                }

                // ---- noise inside the body (bursts at the note start, level can follow the MORPH curve)
                if (p.noiseLevel > 0.0f || p.noiseBurst > 0.0f) {
                    const float lvl = p.noiseLevel * (1.0f - p.noiseMorph + p.noiseMorph * morph)
                                    + p.noiseBurst * std::exp(-t / std::max(p.noiseBurstTime, 1e-3f));
                    float nz = noise.tick((int)p.noiseColor, f0) * lvl;
                    float nlp, nbp, nhp;
                    if (p.noiseLowCut > 25.0f) { if ((s & 15) == 0) nzHp.set(p.noiseLowCut, 0.707f, sr); nzHp.tick(nz, nlp, nbp, nhp); nz = nhp; }
                    if (p.noiseHighCut < 19000.0f) { if ((s & 15) == 0) nzLp.set(p.noiseHighCut, 0.707f, sr); nzLp.tick(nz, nlp, nbp, nhp); nz = nlp; }
                    tl += nz; tr += nz;
                }

                float lp, bp, hp;
                const float lowCut = sp[SF_ToneLowCut];
                if (lowCut > 15) {
                    if ((s & 15) == 0) { hpf[0].set(lowCut, 0.707f, sr); hpf[1].copyCoefsFrom(hpf[0]); }
                    hpf[0].tick(tl, lp, bp, hp); tl = hp;
                    hpf[1].tick(tr, lp, bp, hp); tr = hp;
                }
                // ---- analog oscillators don't have perfect edges: with Drift up, the corners round off a little
                //      (a gentle slope that starts around 16 kHz and comes down to about 7 kHz at full drift)
                if (p.analogDrift > 0.0f) {
                    const float fc = 16000.0f - 9000.0f * std::clamp(p.analogDrift, 0.0f, 1.0f);
                    const float a = 1.0f - std::exp(-2.0f * (float)M_PI * fc / sr);
                    edgeL += a * (tl - edgeL); edgeR += a * (tr - edgeR); tl = edgeL; tr = edgeR;
                }

                // ---- level: the body is scaled by its level at the very end (that keeps grit independent of it).
                //      A = that end gain, floored so a texture can still play with the body turned right down.
                const float toneAmt = sp[SF_ToneLevel] * sceneLevel;
                A = std::max(toneAmt, 0.05f);
                if (toneAmt < A) { const float bs = toneAmt / A; tl *= bs; tr *= bs; }

                // ---- texture layer: part through grit + motion filter (send), the rest joins after them
                if (p.tex.source != TexSource::Off) {
                    const double beats = hostPlaying ? blockPpq + (double)transportSamples * bpm / (60.0 * sr) : freeT * bpm / 60.0;
                    float xl, xr;
                    texture.tick(texNow, pitch, morphLane, beats, xl, xr);
                    const float k = sceneLevel / A, send = std::clamp(texNow.fxSend, 0.0f, 1.0f);
                    tl += xl * send * k; tr += xr * send * k;
                    texDryL = xl * (1 - send) * k; texDryR = xr * (1 - send) * k;
                }
                // ---- analog saturation (body + texture; the sub is never touched)
                if (p.analogSat != AnalogSat::Off && p.analogAmount * p.analogScale > 0.0f) saturate(tl, tr);

                // ---- crossover: below the split stays clean
                if (splitHz > 0) { split[0].tick(tl, lowL, tl); split[1].tick(tr, lowR, tr); }

                // ---- control values the blocks share
                gritDv = std::clamp(sp[SF_DriveAmount] * p.drive.evalMoved(laneTime(LaneDrive, speed), p.movement)
                                    + sp[SF_Bite] * vel * std::exp(-t / std::max(p.biteTime, 1e-4f))
                                    + (p.wheelDest == ModWheelDest::Grit ? 0.8f * modWheel : 0.0f), 0.0f, 1.5f);
                float fhz = p.quickEnv ? p.qeCutoff * std::exp2(6.0f * p.qeEnvMod * std::exp(-t / std::max(p.qeDecay, 0.005f)))
                                       : p.filterHz.evalMoved(laneTime(LaneFilter, speed), p.movement, true);
                // ---- scene motion: a beat-locked filter wobble and a chop of the whole voice
                float motionGain = 1.0f;
                if (sp[SF_MotionChop] > 0.001f || sp[SF_MotionWobble] > 0.001f) {
                    const double mb = hostPlaying ? blockPpq + (double)transportSamples * bpm / (60.0 * sr) : freeT * bpm / 60.0;
                    const double mph = std::fmod(mb / (double)chopRateBeats((int)std::lround(sp[SF_MotionRate])), 1.0);
                    const float x = (float)(mph < 0 ? mph + 1 : mph);
                    fhz *= std::exp2(p.movement * sp[SF_MotionWobble] * (0.5f - 0.5f * std::cos(2.0f * (float)M_PI * x)));
                    const float gate = smoothGate(0.0f, 0.04f, x) * (1.0f - smoothGate(0.55f, 0.62f, x));
                    const float chop = std::min(1.0f, p.movement * sp[SF_MotionChop]); motionGain = 1.0f - chop + chop * gate;
                }
                fhz *= std::exp2(sp[SF_FilterOffset] + p.keyTrack * (cur - 36.0f) / 12.0f
                                 + (p.wheelDest == ModWheelDest::Filter ? 3.0f * modWheel : 0.0f)
                                 + p.accent * accentEnv * (1.2f + 1.8f * accentCharge));
                if (p.analogDrift > 0.0f) fhz *= 1.0f + 0.12f * p.analogDrift * noteFilterVar;
                lastFilterHz = std::clamp(fhz, 20.0f, 0.45f * sr);

                // ---- click
                if (p.click > 0 && t < 0.03f) {
                    rng = rng * 1664525u + 1013904223u;
                    const float noise = (float)(rng >> 9) * (1.0f / 8388608.0f) * 2 - 1;
                    clk = p.click * vel * (std::sin(2 * (float)M_PI * 1500 * t) * std::exp(-t / 0.004f)
                                           + 0.5f * noise * std::exp(-t / 0.0015f));
                }
                accentEnv *= accentC;
                const float ampCurve = std::clamp(p.ampLane.evalMoved(laneTime(LaneAmp, speed), p.movement), 0.0f, 1.0f);
                vca = env * vel * ampCurve * motionGain * (1.0f + 0.5f * p.accent * accentEnv);
                clk *= ampCurve;
                if (p.transOn) {
                    const float hit = transient.tick(p.transType, p.transPitch, p.transDecay) * p.transLevel * vel;
                    if (p.transClean) clk += hit; else transTop = hit;
                }
                outL = vca * (sub * p.subLevel + lowL * A) + clk;
                outR = vca * (sub * p.subLevel + lowR * A) + clk;
                t += inv; tPunch += inv;
            }

            // ---- the top path, block by block in this scene's order. Blocks before ENV only run while a note sounds.
            if ((s & 7) == 0 || chainDirty) {
                const int code = (int)std::lround(sp[SF_Chain]);
                if (code != chainCode || chainDirty) { chainCode = code; chain = decodeChain(code); chainDirty = false; }
            }
            const double beatsNow = hostPlaying ? blockPpq + (double)transportSamples * bpm / (60.0 * sr) : freeT * bpm / 60.0;
            bool enveloped = false;
            for (int k = 0; k < NumBlocks; ++k) {
                const int blk = chain[(size_t)k];
                if (blk == BlkEnv) {
                    if (wasActive) { tl = vca * A * (tl + texDryL) + transTop; tr = vca * A * (tr + texDryR) + transTop; } else tl = tr = 0;
                    enveloped = true; continue;
                }
                if (!enveloped && !wasActive) continue;
                if (!p.blockOn[(size_t)blk]) continue;
                const float inL = tl, inR = tr;
                blockRan |= 1u << blk;
                switch (blk) {
                    case BlkGritA:  gritA(tl, tr); break;
                    case BlkFilter: motionFilter(tl, tr, s); break;
                    case BlkGritB:  gritB(tl, tr); break;
                    case BlkAmp:    ampUnit->process(p.amp, tl, tr, p.hq); break;
                    case BlkPhaser: fxUnit.processPhaser(p.fx, tl, tr, beatsNow, lastFilterHz); break;
                    case BlkChorus: fxUnit.processChorus(p.fx, tl, tr); break;
                    case BlkDelay:  fxUnit.processDelay(p.fx, tl, tr, bpm); break;
                    case BlkSpace:  fxUnit.processSpace(p.fx, tl, tr); break;
                    default: break;
                }
                // the glow shows what the block does to the sound, not just that sound passes through
                blockLevel[(size_t)blk] = std::max(blockLevel[(size_t)blk] * meterC, std::abs(tl - inL) + std::abs(tr - inR));
            }
            outL += tl; outR += tr;
            stereoHarm.process(p.sh, outL, outR, 440.0f * std::exp2((cur - 69.0f) / 12.0f));
            fxUnit.processEq(p.fx, outL, outR);
            if (p.monoBelow > 0) {
                const float mid = 0.5f * (outL + outR), side = 0.5f * (outL - outR);
                float lp2, bp2, hp2;
                if ((s & 15) == 0) sideHp.set(p.monoBelow, 0.707f, sr);
                sideHp.tick(side, lp2, bp2, hp2);
                outL = mid + hp2; outR = mid - hp2;
            }
            if (p.glue > 0) {
                const float k = 1 + p.glue * 4, kn = 1.0f / std::tanh(k);
                outL = std::tanh(k * outL) * kn; outR = std::tanh(k * outR) * kn;
            }
            if (p.weightMode != Params::WeightMode::Off && p.weightAmount > 0.0f) applyWeight(outL, outR);
            L[s] = outL * p.outGain; R[s] = outR * p.outGain;
            scope[(size_t)scopeW] = 0.5f * (L[s] + R[s]); scopeW = (scopeW + 1) & (ScopeSize - 1);
            peakL = std::max(peakL * meterC, std::abs(L[s])); peakR = std::max(peakR * meterC, std::abs(R[s]));
        }
        scopeWrite.store(scopeW, std::memory_order_release);
        uiPeakL.store(peakL, std::memory_order_relaxed); uiPeakR.store(peakR, std::memory_order_relaxed);
        uiFilterHz.store(lastFilterHz, std::memory_order_relaxed); uiFilterQ.store(sp[SF_FilterQ], std::memory_order_relaxed);
        uiFilterGain.store(sp[SF_FilterGain], std::memory_order_relaxed); uiCombFb.store(sp[SF_CombFb], std::memory_order_relaxed);
        uiFilterMode.store((int)std::lround(sp[SF_FilterMode]), std::memory_order_relaxed);
        uiPitchHz.store(440.0f * std::exp2((cur - 69.0f) / 12.0f), std::memory_order_relaxed);
        for (int b = 0; b < NumBlocks; ++b) {
            if (!p.blockOn[(size_t)b]) blockLevel[(size_t)b] = 0.0f;
            if (!(blockRan >> b & 1u)) blockLevel[(size_t)b] *= std::pow(meterC, (float)n); // fall back when a block is skipped
            uiBlockLevel[(size_t)b].store(blockLevel[(size_t)b], std::memory_order_relaxed);
        }
        // a non-finite value anywhere (an extreme automation combination) would stick in the filters: clear them
        bool finite = true;
        for (int i = 0; i < n; ++i) if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { finite = false; break; }
        if (!finite) {
            for (int i = 0; i < n; ++i) L[i] = R[i] = 0.0f;
            const bool wasOn = active; const auto st = stage; const float e = env;
            reset();
            active = wasOn; stage = st; env = std::isfinite(e) ? e : 0.0f;
        }
        uiNoteTime.store(active ? t * speed : -1.0f, std::memory_order_relaxed);
        for (int i = 0; i < NumLanes; ++i) uiLaneTime[(size_t)i].store(active ? laneTime(i, speed) : -1.0f, std::memory_order_relaxed);
        uiMorph.store(lastMorph, std::memory_order_relaxed);
        uiEnv.store(active ? env : 0.0f, std::memory_order_relaxed);
        uiScenePos.store(scenePos * (float)(nScenes - 1), std::memory_order_relaxed);
    }

    std::array<std::atomic<float>, NumBlocks> uiBlockLevel {}; // each block's output level, for the strip's glow
    // the filter display + scope
    std::atomic<float> uiFilterHz { 400.0f }, uiFilterQ { 5.0f }, uiFilterGain { 2.0f }, uiCombFb { 0.6f }, uiPitchHz { 65.4f };
    std::atomic<int> uiFilterMode { 1 };
    static constexpr int ScopeSize = 4096;
    std::array<float, ScopeSize> scope {}; std::atomic<int> scopeWrite { 0 }; // mono output ring (readers may see a torn frame: fine for a display)
    std::atomic<float> uiPeakL { 0.0f }, uiPeakR { 0.0f };

private:
    enum class Stage { Attack, Decay, Release };

    // ---- blocks
    void gritA(float& tl, float& tr)
    {
        auto ty = [](float v) { return (GritType)std::clamp((int)std::lround(v), 0, NumGritTypes - 1); };
        const GritType ta = ty(work[(size_t)si0][SF_GritType]), tb = ty(work[(size_t)si1][SF_GritType]);
        const float dv = gritDv * p.gritScale;
        if (!p.gritBands) { gritUnitA.process(tl, tr, ta, tb, sw, dv, sp[SF_GritTone], sp[SF_GritMix], p.hq); return; }
        if (std::abs(gritXSet - p.gritXover) > 0.5f) { gritXSet = p.gritXover; for (auto& f : gritX) f.set(std::clamp(gritXSet, 300.0f, 12000.0f), 0.5f, sr); }
        float lo[2], hi[2]; const float in[2] = { tl, tr };
        for (int c = 0; c < 2; ++c) { float a, b, h; gritX[(size_t)c].tick(in[c], a, b, h); lo[c] = a; hi[c] = in[c] - a; } // rebuilds exactly
        gritUnitA.process(lo[0], lo[1], ta, tb, sw, dv * p.gritMidDrive, sp[SF_GritTone], sp[SF_GritMix], p.hq);
        gritUnitH.process(hi[0], hi[1], ta, tb, sw, dv * p.gritHighDrive, sp[SF_GritTone], p.gritHighMix, p.hq);
        tl = lo[0] + hi[0]; tr = lo[1] + hi[1];
    }

    void gritB(float& tl, float& tr)
    {
        const float d = std::clamp(sp[SF_Grit2Drive] * p.gritScale, 0.0f, 1.5f);
        gritUnitB.process(tl, tr, p.grit2Type, p.grit2Type, 0.0f, d, p.grit2Tone, p.grit2Mix, p.hq);
    }

    // ---- macros: offsets per destination (sum of every macro slot aimed at it), applied on top of the knobs
    void computeMacroOffsets()
    {
        macroOff.fill(0.0f);
        std::array<float, NumMacros> m = p.macro;
        const int wd = (int)p.wheelDest - (int)ModWheelDest::Macro1;
        if (wd >= 0 && wd < NumMacros) m[(size_t)wd] = std::clamp(m[(size_t)wd] + modWheel, 0.0f, 1.0f);
        for (int i = 0; i < NumMacros; ++i)
            for (auto& sl : p.macroSlots[(size_t)i])
                if (sl.dest > MD_None && sl.dest < MD_Count) macroOff[(size_t)sl.dest] += sl.amount * m[(size_t)i];
    }
    void applyGlobalMacros()
    {
        auto add01 = [](float& v, float o, float hi = 1.0f) { v = std::clamp(v + o * hi, 0.0f, hi); };
        add01(p.amp.gain, macroOff[MD_AmpGain]); add01(p.noiseLevel, macroOff[MD_NoiseLevel]);
        add01(p.fx.phaserMix, macroOff[MD_PhaserMix]); add01(p.fx.chorusMix, macroOff[MD_ChorusMix]);
        add01(p.fx.delayMix, macroOff[MD_DelayMix]); add01(p.fx.spaceMix, macroOff[MD_SpaceMix]);
        add01(p.subLevel, macroOff[MD_SubLevel]); add01(p.accent, macroOff[MD_Accent]);
        p.motionSpeed = std::clamp(p.motionSpeed * std::exp2(2.0f * macroOff[MD_MotionSpeed]), 0.1f, 8.0f);
        p.qeCutoff = std::clamp(p.qeCutoff * std::exp2(4.0f * macroOff[MD_QuickCutoff]), 20.0f, 12000.0f);
        // envelope times scale by up to 4x either way; punch depth moves by up to 24 semitones
        p.decay = std::clamp(p.decay * std::exp2(2.0f * macroOff[MD_AmpDecay]), 0.005f, 30.0f);
        p.punchTime = std::clamp(p.punchTime * std::exp2(2.0f * macroOff[MD_PunchTime]), 0.001f, 2.0f);
        p.punchSemis = std::clamp(p.punchSemis + 24.0f * macroOff[MD_Punch], -24.0f, 48.0f);
        p.movement = std::clamp(p.movement + macroOff[MD_Movement], 0.0f, 2.0f);
    }
    void applySceneMacros(ScenePatch& q) const
    {
        auto add = [&q](int f, float o, float lo, float hi) { q[f] = std::clamp(q[f] + o, lo, hi); };
        add(SF_MorphOffset, macroOff[MD_Morph], -1.0f, 1.0f);
        add(SF_DriveAmount, 2.0f * macroOff[MD_GritAmount], 0.0f, 2.0f);
        add(SF_Bite, macroOff[MD_Bite], 0.0f, 1.0f);
        add(SF_GritTone, macroOff[MD_GritTone], 0.0f, 1.0f);
        add(SF_GritMix, macroOff[MD_GritMix], 0.0f, 1.0f);
        add(SF_FilterOffset, 4.0f * macroOff[MD_FilterOffset], -4.0f, 4.0f);
        q[SF_FilterQ] = std::clamp(q[SF_FilterQ] * std::exp2(3.0f * macroOff[MD_FilterQ]), 0.5f, 20.0f);
        add(SF_CombFb, 0.95f * macroOff[MD_CombFb], -0.95f, 0.95f);
        add(SF_Detune, 30.0f * macroOff[MD_Detune], 0.0f, 60.0f);
        add(SF_Width, macroOff[MD_Width], 0.0f, 1.0f);
        add(SF_ToneLevel, 0.5f * macroOff[MD_BodyLevel], 0.0f, 1.0f);
        add(SF_TexLevel, 0.5f * macroOff[MD_TexLevel], 0.0f, 1.0f);
        add(SF_TexShift, 500.0f * macroOff[MD_TexShift], -1000.0f, 1000.0f);
        add(SF_Grit2Drive, 1.5f * macroOff[MD_Grit2Drive], 0.0f, 1.5f);
        add(SF_OscBLevel, macroOff[MD_OscBLevel], 0.0f, 1.0f); add(SF_OscBMorph, macroOff[MD_OscBMorph], 0.0f, 1.0f);
        add(SF_OscBMod, macroOff[MD_OscBMod], 0.0f, 1.0f); add(SF_WarpA, macroOff[MD_WarpA], 0.0f, 1.0f); add(SF_WarpB, macroOff[MD_WarpB], 0.0f, 1.0f);
        add(SF_MotionWobble, 2.0f * macroOff[MD_Wobble], 0.0f, 4.0f); // the scene's beat-locked filter wobble, up to 2 octaves deep
    }

    // acid: a four-pole ladder that saturates inside its feedback loop. Resonance thins the bass and squelches;
    // near the top it sings on its own, and a ping strikes it at each note start.
    void acidLadder(float& tl, float& tr, float fhz)
    {
        const float g = std::tan((float)M_PI * std::min(fhz, 0.42f * sr) / sr), G = g / (1.0f + g);
        const float k = std::clamp((sp[SF_FilterQ] - 0.5f) / 12.0f, 0.0f, 1.0f) * 3.95f;
        float ping = 0.0f;
        if (pingLeft > 0) { ping = p.acidPing * 2.0f * (float)pingLeft / (0.002f * sr); --pingLeft; }
        for (int c = 0; c < 2; ++c) {
            auto& st = ladder[(size_t)c];
            float& x = c == 0 ? tl : tr;
            const float S = (G * G * G * st[0] + G * G * st[1] + G * st[2] + st[3]) / (1.0f + g);
            float u = (x * (1.0f + 0.3f * k) + ping - k * std::tanh(S)) / (1.0f + k * G * G * G * G);
            u = std::tanh(u);
            float y = u;
            for (int i = 0; i < 4; ++i) { const float v = (y - st[(size_t)i]) * G; const float o = v + st[(size_t)i]; st[(size_t)i] = o + v; y = o; }
            x = y;
        }
    }

    // a warm 4-pole ladder, the analog way: every stage saturates a little, and the resonance feeds back through the
    // same soft clip, so pushing Q swells and softens instead of whistling and the low end thins as resonance rises
    void warmLadder(float& tl, float& tr, float fhz)
    {
        const float g = std::tan((float)M_PI * std::min(fhz, 0.42f * sr) / sr), G = g / (1.0f + g);
        const float k = std::clamp((sp[SF_FilterQ] - 0.5f) / 12.0f, 0.0f, 1.0f) * 3.8f;
        for (int c = 0; c < 2; ++c) {
            auto& st = warm[(size_t)c];
            float& x = c == 0 ? tl : tr;
            const float u = std::tanh(1.25f * x - k * std::tanh(st[4]));       // input drive and feedback, both through the clip
            float y = u;
            for (int i = 0; i < 4; ++i) {
                const float v = (std::tanh(y) - st[(size_t)i]) * G;          // each stage leans into its own soft clip
                const float o = v + st[(size_t)i]; st[(size_t)i] = o + v; y = o;
            }
            st[4] = y;
            x = y * 2.0f * (1.0f + 0.2f * k);                                    // level back (the clips shave it), a little of the lost body returned
        }
    }

    void motionFilter(float& tl, float& tr, int s)
    {
        float lp, bp, hp;
        const auto fmode = (FilterMode)(int)std::lround(sp[SF_FilterMode]);
        const float fhz = lastFilterHz;
        if (fmode == FilterMode::Peak || fmode == FilterMode::PeakComb) {
            const float fg = sp[SF_FilterGain];
            if ((s & 7) == 0) { pk[0].set(fhz, sp[SF_FilterQ], sr); pk[1].copyCoefsFrom(pk[0]); }
            pk[0].tick(tl, lp, bp, hp); tl += fg * bp;
            pk[1].tick(tr, lp, bp, hp); tr += fg * bp;
            const float pn = 1.0f / (1.0f + 0.3f * fg);
            tl *= pn; tr *= pn;
        }
        if (fmode == FilterMode::LowPass12 || fmode == FilterMode::LowPass24 || fmode == FilterMode::HighPass
            || fmode == FilterMode::BandPass || fmode == FilterMode::Notch) {
            const float q = sp[SF_FilterQ];
            if ((s & 7) == 0) {
                pk[0].set(fhz, fmode == FilterMode::LowPass24 ? 0.5412f : q, sr); pk[1].copyCoefsFrom(pk[0]);
                pk2[0].set(fhz, q, sr); pk2[1].copyCoefsFrom(pk2[0]);
            }
            for (int c = 0; c < 2; ++c) {
                float& x = c == 0 ? tl : tr;
                pk[(size_t)c].tick(x, lp, bp, hp);
                switch (fmode) {
                    case FilterMode::LowPass12: x = lp; break;
                    case FilterMode::LowPass24: { float l2, b2, h2; pk2[(size_t)c].tick(lp, l2, b2, h2); x = l2; break; }
                    case FilterMode::HighPass:  x = hp; break;
                    case FilterMode::BandPass:  x = pk[(size_t)c].k * bp; break;
                    case FilterMode::Notch:     x = x - pk[(size_t)c].k * bp; break;
                    case FilterMode::Off: case FilterMode::Peak: case FilterMode::Comb: case FilterMode::PeakComb: case FilterMode::Acid: case FilterMode::Ladder: break;
                }
            }
        }
        if (fmode == FilterMode::Acid) acidLadder(tl, tr, fhz);
        if (fmode == FilterMode::Ladder) warmLadder(tl, tr, fhz);
        if (fmode == FilterMode::Comb || fmode == FilterMode::PeakComb) {
            const float fb = sp[SF_CombFb];
            const float d = sr / std::max(fhz, 20.0f);
            const float cn = 1.0f - 0.5f * std::abs(fb);
            tl = comb[0].tick(tl, d, fb) * cn;
            tr = comb[1].tick(tr, d * 1.003f, fb) * cn; // tiny L/R offset = width
        }
    }

    const WaveTable& tableFor(int index) const
    {
        const auto& bank = TableBank::get();
        if (TableBank::isCustom(index)) {
            const WaveTable* c = customTable.load(std::memory_order_acquire);
            return c != nullptr ? *c : bank.table(0);
        }
        return bank.forMenu(index);
    }

    // centre unison voice starts in phase with the sub; the others are spread so they don't stack
    void resetUnisonPhases()
    {
        for (int u = 0; u < 7; ++u) {
            uPhase[(size_t)u] = (curUnison % 2 == 1 && u == curUnison / 2) ? 0.0 : std::fmod(0.618034 * (u + 1), 1.0);
            if (p.analogDrift > 0.0f) { uPhase[(size_t)u] += 0.5 * p.analogDrift * (double)randBipolar(); uPhase[(size_t)u] -= std::floor(uPhase[(size_t)u]); }
            const int UB = std::clamp(p.oscBUnison, 1, 7);
            uPhaseB[(size_t)u] = (UB % 2 == 1 && u == UB / 2) ? 0.0 : std::fmod(0.381966 * (u + 1), 1.0);
        }
    }

    float randBipolar() { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) * (2.0f / 16777216.0f) - 1.0f; }

    void saturate(float& l, float& r)
    {
        const float amt = std::clamp(p.analogAmount * p.analogScale, 0.0f, 1.0f);
        if (p.analogSat == AnalogSat::Tape) { // soft, slightly asymmetric, loses a little top end
            const float k = 1.0f + 4.0f * amt, b = 0.08f * amt, norm = 1.0f / std::tanh(k);
            l = (std::tanh(k * l + b) - std::tanh(b)) * norm;
            r = (std::tanh(k * r + b) - std::tanh(b)) * norm;
            const float c = 1.0f - std::exp(-2.0f * (float)M_PI * (16000.0f - 9000.0f * amt) / sr);
            tapeL += (l - tapeL) * c; tapeR += (r - tapeR) * c; l = tapeL; r = tapeR;
        } else if (p.analogSat == AnalogSat::Transformer) { // the low-mids saturate harder, thickening the body
            const float c = 1.0f - std::exp(-2.0f * (float)M_PI * 220.0f / sr);
            xfL += (l - xfL) * c; xfR += (r - xfR) * c;
            const float k = 1.0f + 5.0f * amt, norm = 1.0f / std::tanh(k);
            l = (l - xfL) + std::tanh(k * xfL + 0.1f * amt) * norm - std::tanh(0.1f * amt) * norm;
            r = (r - xfR) + std::tanh(k * xfR + 0.1f * amt) * norm - std::tanh(0.1f * amt) * norm;
        } else if (p.analogSat == AnalogSat::Tube) { // a triode stage: the two halves of the wave bend differently -> even harmonics, round and full
            auto tube = [amt](float x) {
                const float k = 1.0f + 3.0f * amt, bias = 0.25f * amt;
                const float y = x + bias;
                const float s = y >= 0.0f ? std::tanh(k * y) : std::tanh(0.6f * k * y) / 0.6f;
                const float s0 = std::tanh(k * bias);
                return (s - s0) / std::tanh(k);
            };
            l = tube(l); r = tube(r);
            const float c = 1.0f - std::exp(-2.0f * (float)M_PI * (18000.0f - 6000.0f * amt) / sr);
            tapeL += (l - tapeL) * c; tapeR += (r - tapeR) * c; l = tapeL; r = tapeR;
        } else if (p.analogSat == AnalogSat::Console) { // a mixing desk pushed: gentle, mostly odd harmonics, keeps the top
            auto desk = [amt](float x) {
                const float g = 1.0f + 2.5f * amt, y = std::clamp(g * x, -1.5f, 1.5f);
                return (y - y * y * y * (4.0f / 27.0f)) / (1.0f - 4.0f / 27.0f) / g * (1.0f + 0.4f * amt);
            };
            l = desk(l); r = desk(r);
        } else { // warm: a lift in the lows going in, soft clip, rolled-off top coming out (the "everything sounds better" setting)
            const float cl = 1.0f - std::exp(-2.0f * (float)M_PI * 250.0f / sr);
            xfL += (l - xfL) * cl; xfR += (r - xfR) * cl;
            const float lift = 0.6f * amt, k = 1.0f + 3.5f * amt, norm = 1.0f / std::tanh(k);
            l = std::tanh(k * (l + lift * xfL)) * norm / (1.0f + 0.5f * lift);
            r = std::tanh(k * (r + lift * xfR)) * norm / (1.0f + 0.5f * lift);
            const float c = 1.0f - std::exp(-2.0f * (float)M_PI * (12000.0f - 5000.0f * amt) / sr);
            tapeL += (l - tapeL) * c; tapeR += (r - tapeR) * c; l = tapeL; r = tapeR;
        }
    }

    void pickNoteScene(float velocity)
    {
        const int n = std::clamp(p.sceneCount, 1, MaxScenes);
        const float span = n > 1 ? 1.0f / (float)(n - 1) : 0.0f;
        switch (p.sceneNoteMode) {
            case SceneNoteMode::Off:        noteSceneOffset = 0; break;
            case SceneNoteMode::Velocity:   noteSceneOffset = std::clamp(velocity, 0.0f, 1.0f); break;
            case SceneNoteMode::RoundRobin: noteSceneOffset = (float)(rrIndex % n) * span; ++rrIndex; break;
            case SceneNoteMode::Random: {
                int k = lastRandom;
                for (int tries = 0; tries < 8 && (k == lastRandom || n < 2); ++tries) {
                    rng = rng * 1664525u + 1013904223u;
                    k = (int)((rng >> 8) % (uint32_t)n);
                    if (n < 2) break;
                }
                lastRandom = k; noteSceneOffset = (float)k * span; break;
            }
        }
    }

    void trigger(float v)
    {
        vel = v;
        const bool silent = !active || env < 1e-3f;
        if (silent) {
            cur = target;
            subPhase = 0;
            phaseResetPending = true; // done right after the scene (and so the voice count) for this note is known
            for (auto& f : hpf) f.reset();
            for (auto& f : pk) f.reset();
            for (auto& f : pk2) f.reset();
            for (auto& x : split) x.reset();
            env = 0;
            snapScene = true; // a note from silence starts on its scene; no morph sweep in from the last one
        } else if (p.glideTime <= 0) cur = target;
        texture.noteStart(silent);
        if (p.transOn) transient.trigger();
        if (p.acidPing > 0.0f) pingLeft = (int)(0.002f * sr);
        if (p.analogDrift > 0.0f) { noteDriftCents = 8.0f * randBipolar(); noteFilterVar = randBipolar(); }
        t = 0; tPunch = 0; stage = Stage::Attack; active = true;
    }

    float sr = 48000;
    bool active = false; Stage stage = Stage::Release;
    float env = 0, vel = 1, t = 0, tPunch = 0, cur = 36, target = 36, bend = 0, modWheel = 0;
    double bpm = 120.0, blockPpq = 0.0, freeT = 0.0; bool hostPlaying = false; int64_t transportSamples = 0;
    double subPhase = 0; std::array<double, 7> uPhase {}, uPhaseB {};
    std::array<SVF, 2> hpf, pk, pk2; SVF nzHp, nzLp; std::array<Comb, 2> comb; GritUnit gritUnitA, gritUnitB, gritUnitH; std::array<SVF, 2> gritX; float gritXSet = -1;
public:
    std::unique_ptr<AmpUnit> ampUnit { std::make_unique<AmpUnit>() }; // the plugin hands it custom cabinet IRs
private: std::array<Crossover, 2> split; SVF sideHp;
    float splitHz = -1.0f;
    std::vector<int> held;
    uint32_t rng = 12345;

    // scene state
    std::array<ScenePatch, MaxScenes> work {};
    ScenePatch sp {};
    float scenePos = 0, sw = 0, sceneLevel = 1, noteSceneOffset = 0;
    int si0 = 0, si1 = 0, curUnison = 3, rrIndex = 0, lastRandom = -1;
    bool snapScene = true, phaseResetPending = false;
    TextureParams texNow {};
    // ---- weight
    float wEnv = 0.0f, wGain = 1.0f;
    SVF wbLo[2], wbHi[2]; std::array<float, 3> wbEnv {}, wbGain { 1.0f, 1.0f, 1.0f }; unsigned wbCount = 0; float wbIn = 0, wbOut = 0, wbNorm = 1;
    void applyWeight(float& l, float& r)
    {
        const float a = std::clamp(p.weightAmount, 0.0f, 1.0f);
        float g = 1.0f;
        if (p.weightMode == Params::WeightMode::Squeeze) {
            // an RMS compressor slow enough to let each note's front through, then lean on the body and breathe back:
            // attack ~25 ms, release ~180 ms, ratio up to 8:1, level made back up so it feels heavier, not quieter
            const float x2 = 0.5f * (l * l + r * r);
            const float att = 1.0f - std::exp(-1.0f / (0.025f * sr)), rel = 1.0f - std::exp(-1.0f / (0.18f * sr));
            wEnv += (x2 > wEnv ? att : rel) * (x2 - wEnv);
            const float lvlDb = 10.0f * std::log10(wEnv + 1e-9f), thr = -10.0f - 16.0f * a, ratio = 1.0f + 7.0f * a;
            const float over = std::max(0.0f, lvlDb - thr), redDb = over * (1.0f - 1.0f / ratio);
            const float makeup = std::max(0.0f, -8.0f - thr) * (1.0f - 1.0f / ratio); // what a typical bass level (-8 dB RMS) loses
            g = std::pow(10.0f, (makeup - redDb) / 20.0f);
        } else if (p.weightMode == Params::WeightMode::Multiband) {
            // three bands (below 120 Hz, 120 Hz - 2.5 kHz, above): each is compressed down when loud and lifted when
            // quiet, toward one level, like Serum's multiband compressor / OTT. The bands are rebuilt by subtraction,
            // so with no gain change the signal passes untouched
            float lo[2], hi[2], md[2]; const float in[2] = { l, r };
            if ((wbCount++ & 63) == 0) for (int c = 0; c < 2; ++c) { wbLo[c].set(120.0f, 0.5f, sr); wbHi[c].set(2500.0f, 0.5f, sr); }
            for (int c = 0; c < 2; ++c) {
                float a1, b1, h1, a2, b2, h2;
                wbLo[c].tick(in[c], a1, b1, h1); lo[c] = a1;
                wbHi[c].tick(in[c], a2, b2, h2); hi[c] = h2;
                md[c] = in[c] - lo[c] - hi[c];
            }
            const float att = 1.0f - std::exp(-1.0f / (0.008f * sr)), rel = 1.0f - std::exp(-1.0f / (0.12f * sr));
            float* bands[3] = { lo, md, hi };
            float outB[2] = { 0, 0 };
            static const float targetDb[3] = { -12.0f, -16.0f, -18.0f }; // the top pulled up hardest: the OTT fizz
            for (int b = 0; b < 3; ++b) {
                const float x2 = 0.5f * (bands[b][0] * bands[b][0] + bands[b][1] * bands[b][1]);
                wbEnv[b] += (x2 > wbEnv[b] ? att : rel) * (x2 - wbEnv[b]);
                const float lvl = 10.0f * std::log10(wbEnv[b] + 1e-10f);
                float gDb = (targetDb[b] - lvl) * 0.75f * a;                  // down when above, up when below
                const float upMax = b == 0 || lvl < -75.0f ? 0.0f : 12.0f * a; // the lows are only ever pushed down; silence is left alone
                gDb = std::clamp(gDb, -24.0f, upMax);
                const float tg = std::pow(10.0f, gDb / 20.0f);
                wbGain[b] += (tg > wbGain[b] ? 0.0004f : 0.01f) * (tg - wbGain[b]); // lifts ease in (~50 ms), cuts are fast
                outB[0] += bands[b][0] * wbGain[b]; outB[1] += bands[b][1] * wbGain[b];
            }
            // loudness-neutral: a slow follower keeps the output at the input's level, so it gets denser, not louder
            const float slow = 1.0f - std::exp(-1.0f / (0.3f * sr));
            wbIn += slow * (0.5f * (l * l + r * r) - wbIn);
            wbOut += slow * (0.5f * (outB[0] * outB[0] + outB[1] * outB[1]) - wbOut);
            const float norm = std::clamp(std::sqrt((wbIn + 1e-9f) / (wbOut + 1e-9f)), 0.25f, 2.0f);
            if (wbIn > 1e-5f) wbNorm += 0.002f * (norm - wbNorm); // hold it through silence and tails, or the next note starts at the wrong level
            outB[0] *= wbNorm; outB[1] *= wbNorm;
            l = outB[0]; r = outB[1];
            return;
        } else {
            // a ghost kick on every beat (or half / eighth): the bass ducks hard at the start and swells back
            static const float rates[3] = { 2.0f, 1.0f, 0.5f };
            const double b = hostPlaying ? blockPpq + (double)transportSamples * bpm / (60.0 * sr) : freeT * bpm / 60.0;
            const double ph = std::fmod(b / (double)rates[std::clamp(p.weightRate, 0, 2)], 1.0);
            const float x = (float)(ph < 0 ? ph + 1 : ph);
            const float duck = std::pow(1.0f - std::min(1.0f, x / 0.6f), 2.0f); // 1 at the beat, back to 0 by 60% of it
            const float smoothIn = std::min(1.0f, x / 0.004f);                // a 4 ms ramp, so the duck doesn't click
            g = 1.0f - 0.85f * a * duck * smoothIn;
        }
        wGain += 0.02f * (g - wGain);
        l *= wGain; r *= wGain;
    }

    Fx fxUnit; float lastFilterHz = 400.0f;
    BodyNoise noise; StereoHarmonics stereoHarm; std::array<float, MD_Count> macroOff {};
    int scopeW = 0; float peakL = 0, peakR = 0;
    std::array<std::array<float, 4>, 2> ladder {}; std::array<std::array<float, 5>, 2> warm {}; float edgeL = 0, edgeR = 0; float accentEnv = 0, accentCharge = 0; int pingLeft = 0;
    float gritDv = 0; ChainOrder chain = defaultChain(); int chainCode = 0; bool chainDirty = true;
    std::array<float, NumBlocks> blockLevel {}; float meterC = 0.999f;
    // analog state
    float noteDriftCents = 0, noteFilterVar = 0, wander = 0, wanderTarget = 0; int wanderCount = 0;
    float tapeL = 0, tapeR = 0, xfL = 0, xfR = 0;
    const WaveTable* tableA = nullptr; const WaveTable* tableB = nullptr;
};

// RMS of the body alone for one scene, rendered through the real engine (for scene level matching)
// assets the measuring engine needs to sound like the real one (imported table, texture sample)
struct EngineAssets { const WaveTable* customTable = nullptr; const TexSample* texSample = nullptr; const ConvIR* cabIR = nullptr; };
inline void giveAssets(Engine& e, const EngineAssets& a)
{
    e.customTable.store(a.customTable); e.texture.customTable.store(a.customTable); e.texture.sample.store(a.texSample);
    e.ampUnit->customIR.store(a.cabIR);
}

inline float measureSceneLevel(const Params& base, const ScenePatch& scene, float sr = 48000.0f, const EngineAssets& assets = {})
{
    Engine e; giveAssets(e, assets);
    e.p = base;
    applyPatch(scene, e.p);
    e.p.sceneCount = 1; e.p.subLevel = 0; e.p.click = 0; e.p.glue = 0; e.p.monoBelow = 0; e.p.outGain = 1; e.p.transOn = false;
    e.p.attack = 0.001f; e.p.sustain = 1; e.p.decay = 1;
    e.p.fx.spaceMix = 0; e.p.fx.chorusMix = 0; e.p.fx.phaserMode = PhaserMode::Off;
    e.prepare(sr);
    e.setTransport(120.0, false, 0.0);
    e.noteOn(36, 1.0f);
    const int total = (int)(0.45f * sr), from = (int)(0.15f * sr);
    std::array<float, 256> l {}, r {};
    double acc = 0; int count = 0;
    for (int pos = 0; pos < total; pos += 256) {
        const int len = std::min(256, total - pos);
        e.process(l.data(), r.data(), len);
        for (int i = 0; i < len; ++i)
            if (pos + i >= from) { acc += (double)l[(size_t)i] * l[(size_t)i] + (double)r[(size_t)i] * r[(size_t)i]; count += 2; }
    }
    return (float)std::sqrt(acc / std::max(1, count));
}

// RMS of the whole voice minus the sub/click/glue (used to balance the texture against the body)
// keepFx: measure what is heard (room, chorus, saturation as set), for balancing one layer against another;
// otherwise just the voice, for matching scenes
inline float measureVoiceRms(Params p, float sr = 48000.0f, const EngineAssets& assets = {}, float seconds = 0.6f, bool keepFx = false)
{
    p.sceneCount = 1; p.subLevel = 0; p.click = 0; p.glue = 0; p.monoBelow = 0; p.outGain = 1; p.transOn = false;
    p.attack = 0.001f; p.sustain = 1; p.decay = 1;
    if (! keepFx) { p.fx.spaceMix = 0; p.fx.chorusMix = 0; p.fx.phaserMode = PhaserMode::Off; } // measure the voice, not the room
    Engine e; giveAssets(e, assets); e.p = p; e.prepare(sr); e.setTransport(120.0, false, 0.0); e.noteOn(36, 1.0f);
    const int total = (int)(seconds * sr), from = (int)(0.1f * sr);
    std::array<float, 256> l {}, r {};
    double acc = 0; int count = 0;
    for (int pos = 0; pos < total; pos += 256) {
        const int len = std::min(256, total - pos);
        e.process(l.data(), r.data(), len);
        for (int i = 0; i < len; ++i)
            if (pos + i >= from) { acc += (double)l[(size_t)i] * l[(size_t)i] + (double)r[(size_t)i] * r[(size_t)i]; count += 2; }
    }
    return (float)std::sqrt(acc / std::max(1, count));
}

// fills p.sceneGain so every scene's body sits at scene A's loudness
inline void computeSceneGains(Params& p, float sr = 48000.0f, const EngineAssets& assets = {})
{
    const int n = std::clamp(p.sceneCount, 1, MaxScenes);
    auto scenes = p.scenes;
    scenes[(size_t)std::clamp(p.editScene, 0, n - 1)] = patchFromParams(p);
    std::array<float, MaxScenes> rms {};
    for (int i = 0; i < n; ++i) rms[(size_t)i] = measureSceneLevel(p, scenes[(size_t)i], sr, assets); // at the real rate: bright scenes live up top
    float ref = rms[0];
    if (ref < 1e-4f) { std::array<float, MaxScenes> sorted = rms; std::sort(sorted.begin(), sorted.begin() + n); ref = sorted[(size_t)n / 2]; }
    for (int i = 0; i < MaxScenes; ++i)
        p.sceneGain[(size_t)i] = (i < n && rms[(size_t)i] > 1e-5f && ref > 1e-5f) ? std::clamp(ref / rms[(size_t)i], 0.25f, 4.0f) : 1.0f;
}

} // namespace tf
