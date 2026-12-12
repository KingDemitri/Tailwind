#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

namespace ids {
#define TF_ID(x) inline const juce::String x { #x };
TF_ID(punch) TF_ID(punchTime) TF_ID(glide) TF_ID(legato) TF_ID(punchOnLegato)
TF_ID(subLevel) TF_ID(subOct) TF_ID(subDrive)
TF_ID(table) TF_ID(toneLevel) TF_ID(toneLowCut) TF_ID(unison) TF_ID(detune) TF_ID(width)
TF_ID(bite) TF_ID(biteTime)
TF_ID(filterMode) TF_ID(filterQ) TF_ID(filterGain) TF_ID(combFb)
TF_ID(attack) TF_ID(decay) TF_ID(sustain) TF_ID(release) TF_ID(click) TF_ID(velSens)
TF_ID(motionSpeed) TF_ID(driftAmount) TF_ID(morphOffset) TF_ID(driveAmount) TF_ID(filterOffset)
TF_ID(glue) TF_ID(monoBelow) TF_ID(outGain)
TF_ID(splitHz) TF_ID(sceneCount) TF_ID(sceneMode)
TF_ID(texSource) TF_ID(texTable) TF_ID(texPitch) TF_ID(texRoot) TF_ID(texLevel) TF_ID(texSemi) TF_ID(texMorph)
TF_ID(texShift) TF_ID(texRing) TF_ID(texRingRatio) TF_ID(texReso) TF_ID(texResoMix) TF_ID(texResoDecay)
TF_ID(texFold) TF_ID(texCrush) TF_ID(texChop) TF_ID(texChopRate) TF_ID(texChopSmooth) TF_ID(texEnv) TF_ID(texDecay)
TF_ID(texWidth) TF_ID(texFxSend) TF_ID(texGrainSize) TF_ID(texGrainDensity) TF_ID(texGrainJitter)
TF_ID(analogDrift) TF_ID(analogSat) TF_ID(analogAmount)
TF_ID(phaserMode) TF_ID(phaserStages) TF_ID(phaserRate) TF_ID(phaserSync) TF_ID(phaserCenter) TF_ID(phaserDepth) TF_ID(phaserFeedback) TF_ID(phaserMix)
TF_ID(chorusMix) TF_ID(chorusRate) TF_ID(chorusDepth)
TF_ID(spaceMix) TF_ID(spaceSize) TF_ID(spaceDecay) TF_ID(spaceDamp) TF_ID(spacePreDelay) TF_ID(spaceDuck)
TF_ID(eqLowGain) TF_ID(eqLowFreq) TF_ID(eqMidGain) TF_ID(eqMidFreq) TF_ID(eqMidQ) TF_ID(eqHighGain) TF_ID(eqHighFreq) TF_ID(eqHighCut) TF_ID(sceneMacro) TF_ID(sceneGlide) TF_ID(levelMatch)
#undef TF_ID
}

// ---- newer parameters are declared once here: layout + engine binding in one place
struct ExtraParam
{
    enum Kind { Float, Choice, Bool, Int } kind;
    const char* id; const char* name;
    float lo, hi, def, centre; const char* unit;
    juce::StringArray choices; bool automatable;
    float (*get)(const tf::Params&);
    void  (*set)(tf::Params&, float);
};

inline juce::StringArray tableNames();
inline void l_int(std::vector<ExtraParam>& v, const char* id, const char* name, int lo, int hi, int def, const char* unit,
                  float (*g)(const tf::Params&), void (*st)(tf::Params&, float))
{
    v.push_back({ ExtraParam::Int, id, name, (float)lo, (float)hi, (float)def, 0, unit, {}, true, g, st });
}

inline const std::vector<ExtraParam>& extraParams()
{
    using P = tf::Params;
    static const std::vector<ExtraParam> list = [] {
        std::vector<ExtraParam> v;
        auto fl = [&](const char* id, const char* name, float lo, float hi, float def, float centre, const char* unit,
                      float (*g)(const P&), void (*st)(P&, float)) { v.push_back({ ExtraParam::Float, id, name, lo, hi, def, centre, unit, {}, true, g, st }); };
        auto ch = [&](const char* id, const char* name, juce::StringArray opts, int def,
                      float (*g)(const P&), void (*st)(P&, float)) { v.push_back({ ExtraParam::Choice, id, name, 0, (float)opts.size() - 1, (float)def, 0, "", opts, true, g, st }); };
        auto bo = [&](const char* id, const char* name, bool def,
                      float (*g)(const P&), void (*st)(P&, float)) { v.push_back({ ExtraParam::Bool, id, name, 0, 1, def ? 1.0f : 0.0f, 0, "", { "Off", "On" }, true, g, st }); };
        const juce::StringArray gritTypes { "Classic", "Overdrive L", "Overdrive N", "Overdrive S", "Muff Fuzz", "Sine Fold" };
        ch("gritType", "Grit Type", gritTypes, 0, [](const P& p) { return (float)(int)p.gritType; }, [](P& p, float x) { p.gritType = (tf::GritType)(int)std::lround(x); });
        fl("gritTone", "Grit Tone", 0, 1, 0.5f, 0, "", [](const P& p) { return p.gritTone; }, [](P& p, float x) { p.gritTone = x; });
        fl("gritMix", "Grit Mix", 0, 1, 1, 0, "", [](const P& p) { return p.gritMix; }, [](P& p, float x) { p.gritMix = x; });
        ch("grit2Type", "Grit 2 Type", gritTypes, 1, [](const P& p) { return (float)(int)p.grit2Type; }, [](P& p, float x) { p.grit2Type = (tf::GritType)(int)std::lround(x); });
        fl("grit2Drive", "Grit 2 Drive", 0, 1.5f, 0.5f, 0, "", [](const P& p) { return p.grit2Drive; }, [](P& p, float x) { p.grit2Drive = x; });
        ch("gritBands", "Grit Bands", { "Off", "On" }, 0, [](const P& p) { return p.gritBands ? 1.0f : 0.0f; }, [](P& p, float x) { p.gritBands = x > 0.5f; });
        fl("movement", "Movement", 0, 2, 1, 1, "x", [](const P& p) { return p.movement; }, [](P& p, float x) { p.movement = x; });
        fl("gritXover", "Grit Band Split", 300, 12000, 2500, 2000, "Hz", [](const P& p) { return p.gritXover; }, [](P& p, float x) { p.gritXover = x; });
        fl("gritMidDrive", "Grit Mid Drive", 0, 1.5f, 1.0f, 0, "", [](const P& p) { return p.gritMidDrive; }, [](P& p, float x) { p.gritMidDrive = x; });
        fl("gritHighDrive", "Grit High Drive", 0, 1.5f, 0.5f, 0, "", [](const P& p) { return p.gritHighDrive; }, [](P& p, float x) { p.gritHighDrive = x; });
        fl("gritHighMix", "Grit High Mix", 0, 1, 1.0f, 0, "", [](const P& p) { return p.gritHighMix; }, [](P& p, float x) { p.gritHighMix = x; });
        fl("grit2Tone", "Grit 2 Tone", 0, 1, 0.5f, 0, "", [](const P& p) { return p.grit2Tone; }, [](P& p, float x) { p.grit2Tone = x; });
        fl("grit2Mix", "Grit 2 Mix", 0, 1, 1, 0, "", [](const P& p) { return p.grit2Mix; }, [](P& p, float x) { p.grit2Mix = x; });
        // ---- delay
        fl("delayMix", "Delay Mix", 0, 1, 0, 0, "", [](const P& p) { return p.fx.delayMix; }, [](P& p, float x) { p.fx.delayMix = x; });
        fl("delayFeedback", "Delay Feedback", 0, 0.95f, 0.35f, 0, "", [](const P& p) { return p.fx.delayFeedback; }, [](P& p, float x) { p.fx.delayFeedback = x; });
        ch("delaySync", "Delay Sync", { "Free", "Synced" }, 1, [](const P& p) { return p.fx.delaySync ? 1.0f : 0.0f; }, [](P& p, float x) { p.fx.delaySync = x > 0.5f; });
        ch("delayDiv", "Delay Time (synced)", { "1/16", "1/16D", "1/16T", "1/8", "1/8D", "1/8T", "1/4", "1/4D", "1/4T", "1/2" }, 3,
           [](const P& p) { return (float)p.fx.delayDiv; }, [](P& p, float x) { p.fx.delayDiv = (int)std::lround(x); });
        fl("delayTime", "Delay Time (free)", 5, 2000, 300, 300, "ms", [](const P& p) { return p.fx.delayMs; }, [](P& p, float x) { p.fx.delayMs = x; });
        bo("delayPingPong", "Delay Ping-Pong", true, [](const P& p) { return p.fx.delayPingPong ? 1.0f : 0.0f; }, [](P& p, float x) { p.fx.delayPingPong = x > 0.5f; });
        fl("delayLowCut", "Delay Low Cut", 20, 2000, 150, 200, "Hz", [](const P& p) { return p.fx.delayLowCut; }, [](P& p, float x) { p.fx.delayLowCut = x; });
        fl("delayHighCut", "Delay High Cut", 500, 20000, 5000, 4000, "Hz", [](const P& p) { return p.fx.delayHighCut; }, [](P& p, float x) { p.fx.delayHighCut = x; });
        fl("delayDuck", "Delay Duck", 0, 1, 0.5f, 0, "", [](const P& p) { return p.fx.delayDuck; }, [](P& p, float x) { p.fx.delayDuck = x; });
        // ---- amp, cabinet, gate
        ch("ampType", "Amp Type", { "Clean Bass", "Rock Bass", "Bass Drive (DI)", "Crunch", "High Gain" }, 1,
           [](const P& p) { return (float)(int)p.amp.type; }, [](P& p, float x) { p.amp.type = (tf::AmpType)(int)std::lround(x); });
        fl("ampGain", "Amp Gain", 0, 1, 0.5f, 0, "", [](const P& p) { return p.amp.gain; }, [](P& p, float x) { p.amp.gain = x; });
        fl("ampBass", "Amp Bass", -12, 12, 0, 0, "dB", [](const P& p) { return p.amp.bass; }, [](P& p, float x) { p.amp.bass = x; });
        fl("ampMid", "Amp Mid", -12, 12, 0, 0, "dB", [](const P& p) { return p.amp.mid; }, [](P& p, float x) { p.amp.mid = x; });
        fl("ampTreble", "Amp Treble", -12, 12, 0, 0, "dB", [](const P& p) { return p.amp.treble; }, [](P& p, float x) { p.amp.treble = x; });
        fl("ampSag", "Amp Sag", 0, 1, 0.3f, 0, "", [](const P& p) { return p.amp.sag; }, [](P& p, float x) { p.amp.sag = x; });
        ch("cabType", "Cabinet", { "Off", "1x15 Bass", "8x10 Bass", "4x12 Closed", "1x12 Open", "2x10 Bright", "Custom IR" }, 2,
           [](const P& p) { return (float)(int)p.amp.cab; }, [](P& p, float x) { p.amp.cab = (tf::CabType)(int)std::lround(x); });
        fl("cabMix", "Cabinet Mix", 0, 1, 1, 0, "", [](const P& p) { return p.amp.cabMix; }, [](P& p, float x) { p.amp.cabMix = x; });
        fl("gateThresh", "Gate Threshold", -90, 0, -90, -40, "dB", [](const P& p) { return p.amp.gateDb; }, [](P& p, float x) { p.amp.gateDb = x; });
        fl("gateRelease", "Gate Release", 5, 500, 80, 80, "ms", [](const P& p) { return p.amp.gateRelease * 1000.0f; }, [](P& p, float x) { p.amp.gateRelease = x * 0.001f; });
        // ---- filter extras + acid
        fl("keyTrack", "Key Track", 0, 1, 0, 0, "", [](const P& p) { return p.keyTrack; }, [](P& p, float x) { p.keyTrack = x; });
        fl("acidPing", "Filter Ping", 0, 1, 0, 0, "", [](const P& p) { return p.acidPing; }, [](P& p, float x) { p.acidPing = x; });
        fl("accent", "Accent", 0, 1, 0, 0, "", [](const P& p) { return p.accent; }, [](P& p, float x) { p.accent = x; });
        v.push_back({ ExtraParam::Int, "accentVel", "Accent Velocity", 1, 127, 100, 0, "vel", {}, true,
                      [](const P& p) { return std::round(p.accentThreshold * 127.0f); }, [](P& p, float x) { p.accentThreshold = x / 127.0f; } });
        ch("filterSource", "Filter Source", { "Curve", "Quick" }, 0, [](const P& p) { return p.quickEnv ? 1.0f : 0.0f; }, [](P& p, float x) { p.quickEnv = x > 0.5f; });
        fl("qeCutoff", "Quick Cutoff", 20, 5000, 300, 400, "Hz", [](const P& p) { return p.qeCutoff; }, [](P& p, float x) { p.qeCutoff = x; });
        fl("qeEnvMod", "Quick Env Mod", 0, 1, 0.5f, 0, "", [](const P& p) { return p.qeEnvMod; }, [](P& p, float x) { p.qeEnvMod = x; });
        fl("qeDecay", "Quick Decay", 5, 2000, 250, 250, "ms", [](const P& p) { return p.qeDecay * 1000.0f; }, [](P& p, float x) { p.qeDecay = x * 0.001f; });
        // ---- noise in the body
        fl("noiseLevel", "Noise Level", 0, 1, 0, 0, "", [](const P& p) { return p.noiseLevel; }, [](P& p, float x) { p.noiseLevel = x; });
        ch("noiseColor", "Noise Colour", { "White", "Pink", "Crackle", "Metallic" }, 0, [](const P& p) { return (float)(int)p.noiseColor; }, [](P& p, float x) { p.noiseColor = (tf::NoiseColor)(int)std::lround(x); });
        fl("noiseMorph", "Noise Follows Morph", 0, 1, 0, 0, "", [](const P& p) { return p.noiseMorph; }, [](P& p, float x) { p.noiseMorph = x; });
        fl("noiseBurst", "Noise Burst", 0, 1, 0, 0, "", [](const P& p) { return p.noiseBurst; }, [](P& p, float x) { p.noiseBurst = x; });
        fl("noiseBurstTime", "Noise Burst Time", 2, 300, 30, 40, "ms", [](const P& p) { return p.noiseBurstTime * 1000.0f; }, [](P& p, float x) { p.noiseBurstTime = x * 0.001f; });
        fl("noiseLowCut", "Noise Low Cut", 20, 2000, 20, 200, "Hz", [](const P& p) { return p.noiseLowCut; }, [](P& p, float x) { p.noiseLowCut = x; });
        fl("noiseHighCut", "Noise High Cut", 500, 20000, 20000, 4000, "Hz", [](const P& p) { return p.noiseHighCut; }, [](P& p, float x) { p.noiseHighCut = x; });
        // ---- scene motion (each scene keeps its own)
        ch("motionRate", "Scene Motion Rate", { "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" }, 2, [](const P& p) { return (float)p.motionRate; }, [](P& p, float x) { p.motionRate = (int)std::lround(x); });
        fl("motionChop", "Scene Motion Chop", 0, 1, 0, 0, "", [](const P& p) { return p.motionChop; }, [](P& p, float x) { p.motionChop = x; });
        fl("motionWobble", "Scene Motion Wobble", 0, 4, 0, 0, "oct", [](const P& p) { return p.motionWobble; }, [](P& p, float x) { p.motionWobble = x; });
        // ---- weight
        ch("weightMode", "Weight Mode", { "Off", "Squeeze", "Pump", "Multiband" }, 0, [](const P& p) { return (float)(int)p.weightMode; }, [](P& p, float x) { p.weightMode = (tf::Params::WeightMode)(int)std::lround(x); });
        fl("weightAmount", "Weight Amount", 0, 1, 0.5f, 0, "", [](const P& p) { return p.weightAmount; }, [](P& p, float x) { p.weightAmount = x; });
        ch("weightRate", "Weight Pump Rate", { "1/2", "1/4", "1/8" }, 1, [](const P& p) { return (float)p.weightRate; }, [](P& p, float x) { p.weightRate = (int)std::lround(x); });
        // ---- transient layer
        bo("transOn", "Transient On", false, [](const P& p) { return p.transOn ? 1.0f : 0.0f; }, [](P& p, float x) { p.transOn = x > 0.5f; });
        ch("transType", "Transient", { "Punch", "Click", "Snap", "Thump", "Tick", "Hard Punch", "Your sample" }, 0,
           [](const P& p) { return (float)p.transType; }, [](P& p, float x) { p.transType = (int)std::lround(x); });
        fl("transLevel", "Transient Level", 0, 1, 0.5f, 0, "", [](const P& p) { return p.transLevel; }, [](P& p, float x) { p.transLevel = x; });
        fl("transPitch", "Transient Pitch", -24, 24, 0, 0, "st", [](const P& p) { return p.transPitch; }, [](P& p, float x) { p.transPitch = x; });
        fl("transLength", "Transient Length", 0.05f, 1, 1, 0, "", [](const P& p) { return p.transDecay; }, [](P& p, float x) { p.transDecay = x; });
        ch("transRoute", "Transient Route", { "Clean", "Through FX" }, 0, [](const P& p) { return p.transClean ? 0.0f : 1.0f; }, [](P& p, float x) { p.transClean = x < 0.5f; });
        // ---- play
        v.push_back({ ExtraParam::Int, "bendRange", "Pitch Bend Range", 0, 48, 2, 0, "st", {}, true,
                      [](const P& p) { return p.bendRange; }, [](P& p, float x) { p.bendRange = x; } });
        ch("wheelDest", "Mod Wheel", { "Morph", "Filter", "Grit", "Pitch drop", "Scene", "Off", "Macro 1", "Macro 2", "Macro 3", "Macro 4" }, 0,
           [](const P& p) { return (float)(int)p.wheelDest; }, [](P& p, float x) { p.wheelDest = (tf::ModWheelDest)(int)std::lround(x); });
        // ---- macros: four knobs, each moving up to three destinations
        {
            juce::StringArray dests; for (int d = 0; d < tf::MD_Count; ++d) dests.add(tf::macroDestName(d));
#define TF_MACRO(i) \
            fl("macro" #i, "Macro " #i, 0, 1, 0, 0, "", [](const P& p) { return p.macro[i - 1]; }, [](P& p, float x) { p.macro[i - 1] = x; }); \
            TF_SLOT(i, 1) TF_SLOT(i, 2) TF_SLOT(i, 3)
#define TF_SLOT(i, k) \
            ch("macro" #i "Dest" #k, "Macro " #i " Target " #k, dests, 0, \
               [](const P& p) { return (float)p.macroSlots[i - 1][k - 1].dest; }, [](P& p, float x) { p.macroSlots[i - 1][k - 1].dest = (int)std::lround(x); }); \
            fl("macro" #i "Amt" #k, "Macro " #i " Amount " #k, -1, 1, 1, 0, "", \
               [](const P& p) { return p.macroSlots[i - 1][k - 1].amount; }, [](P& p, float x) { p.macroSlots[i - 1][k - 1].amount = x; });
            TF_MACRO(1) TF_MACRO(2) TF_MACRO(3) TF_MACRO(4)
#undef TF_SLOT
#undef TF_MACRO
        }
        // ---- oscillator B + warp
        bo("oscBOn", "Osc B On", false, [](const P& p) { return p.oscBOn ? 1.0f : 0.0f; }, [](P& p, float x) { p.oscBOn = x > 0.5f; });
        ch("oscBTable", "Osc B Wavetable", tableNames(), 6, [](const P& p) { return (float)p.oscBTable; }, [](P& p, float x) { p.oscBTable = (int)std::lround(x); });
        fl("oscBLevel", "Osc B Level", 0, 1, 0.5f, 0, "", [](const P& p) { return p.oscBLevel; }, [](P& p, float x) { p.oscBLevel = x; });
        fl("oscBMorph", "Osc B Morph", 0, 1, 0.5f, 0, "", [](const P& p) { return p.oscBMorph; }, [](P& p, float x) { p.oscBMorph = x; });
        bo("oscBFollow", "Osc B Follows Morph", false, [](const P& p) { return p.oscBFollow > 0.5f ? 1.0f : 0.0f; }, [](P& p, float x) { p.oscBFollow = x > 0.5f ? 1.0f : 0.0f; });
        l_int(v, "oscBSemi", "Osc B Semitones", -24, 24, 0, "st", [](const P& p) { return p.oscBSemi; }, [](P& p, float x) { p.oscBSemi = x; });
        fl("oscBFine", "Osc B Fine", -50, 50, 0, 0, "ct", [](const P& p) { return p.oscBFine; }, [](P& p, float x) { p.oscBFine = x; });
        l_int(v, "oscBUnison", "Osc B Unison", 1, 7, 1, "", [](const P& p) { return (float)p.oscBUnison; }, [](P& p, float x) { p.oscBUnison = (int)std::lround(x); });
        fl("oscBDetune", "Osc B Detune", 0, 60, 10, 0, "ct", [](const P& p) { return p.oscBDetune; }, [](P& p, float x) { p.oscBDetune = x; });
        ch("oscBMode", "Osc B Mode", { "Mix", "FM (B into A)", "Ring", "Sync (A to B)" }, 0,
           [](const P& p) { return (float)(int)p.oscBMode; }, [](P& p, float x) { p.oscBMode = (tf::OscBMode)(int)std::lround(x); });
        fl("oscBMod", "Osc B Mod Depth", 0, 1, 0.3f, 0, "", [](const P& p) { return p.oscBMod; }, [](P& p, float x) { p.oscBMod = x; });
        const juce::StringArray warps { "Off", "Bend +", "Bend -", "PWM", "Sync" };
        ch("warpAMode", "Warp A", warps, 0, [](const P& p) { return (float)p.warpAMode; }, [](P& p, float x) { p.warpAMode = (int)std::lround(x); });
        fl("warpA", "Warp A Amount", 0, 1, 0, 0, "", [](const P& p) { return p.warpA; }, [](P& p, float x) { p.warpA = x; });
        ch("warpBMode", "Warp B", warps, 0, [](const P& p) { return (float)p.warpBMode; }, [](P& p, float x) { p.warpBMode = (int)std::lround(x); });
        fl("warpB", "Warp B Amount", 0, 1, 0, 0, "", [](const P& p) { return p.warpB; }, [](P& p, float x) { p.warpB = x; });
        // ---- stereo harmonics
        ch("shMode", "Harmonics Mode", { "Off", "Mid", "Stereo", "Side" }, 0, [](const P& p) { return (float)(int)p.sh.mode; }, [](P& p, float x) { p.sh.mode = (tf::SHMode)(int)std::lround(x); });
        ch("shType", "Harmonics Type", { "2nd/3rd", "Even/Odd", "Crunchy" }, 0, [](const P& p) { return (float)(int)p.sh.type; }, [](P& p, float x) { p.sh.type = (tf::SHType)(int)std::lround(x); });
        fl("shAmount", "Harmonics Amount", 0, 1, 0.5f, 0, "", [](const P& p) { return p.sh.amount; }, [](P& p, float x) { p.sh.amount = x; });
        fl("shFreq", "Harmonics From Below", 40, 400, 150, 120, "Hz", [](const P& p) { return p.sh.freq; }, [](P& p, float x) { p.sh.freq = x; });
        fl("shMidSide", "Harmonics Mid/Side", 0, 1, 0.5f, 0, "", [](const P& p) { return p.sh.midSide; }, [](P& p, float x) { p.sh.midSide = x; });
        fl("shTone", "Harmonics Dampen", 200, 8000, 3000, 1500, "Hz", [](const P& p) { return p.sh.tone; }, [](P& p, float x) { p.sh.tone = x; });
        fl("shCompress", "Harmonics Compress", 0, 1, 0.3f, 0, "", [](const P& p) { return p.sh.compress; }, [](P& p, float x) { p.sh.compress = x; });
        fl("shLevel", "Harmonics Level", -20, 20, 0, 0, "dB", [](const P& p) { return p.sh.levelDb; }, [](P& p, float x) { p.sh.levelDb = x; });
        // ---- punch shape: 0 = the classic 808 drop (exponential in semitones), 1 = a kick drop (exponential in Hz: snaps into the body)
        fl("punchShape", "Punch Snap", 0, 1, 0, 0, "", [](const P& p) { return p.punchShape; }, [](P& p, float x) { p.punchShape = x; });
        ch("quality", "Quality", { "Normal", "HQ (4x)" }, 0, [](const P& p) { return p.hq ? 1.0f : 0.0f; }, [](P& p, float x) { p.hq = x > 0.5f; });

        // processing order (one integer per order) + each block's on/off dot
        v.push_back({ ExtraParam::Int, "chainOrder", "Processing Order", 0, (float)(tf::NumChainOrders - 1), 0, 0, "", {}, false,
                      [](const P& p) { return (float)tf::encodeChain(p.chain); },
                      [](P& p, float x) { p.chain = tf::decodeChain((int)std::lround(x)); } });
#define TF_BLOCK_ON(blk, idStr, label, def) \
        bo(idStr, label, def, [](const P& p) { return p.blockOn[(size_t)tf::blk] ? 1.0f : 0.0f; }, [](P& p, float x) { p.blockOn[(size_t)tf::blk] = x > 0.5f; });
        TF_BLOCK_ON(BlkGritA, "onGrit", "Grit On", true)
        TF_BLOCK_ON(BlkFilter, "onFilter", "Filter On", true)
        TF_BLOCK_ON(BlkGritB, "onGrit2", "Grit 2 On", false)
        TF_BLOCK_ON(BlkAmp, "onAmp", "Amp On", false)
        TF_BLOCK_ON(BlkPhaser, "onPhaser", "Phaser On", true)
        TF_BLOCK_ON(BlkChorus, "onChorus", "Chorus On", true)
        TF_BLOCK_ON(BlkDelay, "onDelay", "Delay On", true)
        TF_BLOCK_ON(BlkSpace, "onSpace", "Space On", true)
#undef TF_BLOCK_ON
        return v;
    }();
    return list;
}

inline juce::String blockOnId(int blk)
{
    static const char* idsOn[tf::NumBlocks] = { "onGrit", "onFilter", "onGrit2", "", "onAmp", "onPhaser", "onChorus", "onDelay", "onSpace" };
    return idsOn[blk];
}

inline juce::StringArray tableNames()
{
    juce::StringArray s;
    for (auto& d : tf::builtinTables()) s.add(d.name);
    s.insert(tf::TableBank::CustomIndex, "Custom (imported)"); // index == tf::Engine::customTableIndex()
    return s;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto fl = [&](const String& id, const String& name, float lo, float hi, float def, float centre = 0.0f, const String& unit = {}) {
        NormalisableRange<float> r(lo, hi);
        if (centre > lo && centre < hi) r.setSkewForCentre(centre);
        l.add(std::make_unique<AudioParameterFloat>(ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel(unit)));
    };
    auto ch = [&](const String& id, const String& name, StringArray opts, int def) {
        l.add(std::make_unique<AudioParameterChoice>(ParameterID { id, 1 }, name, opts, def));
    };
    // on/off as a 2-step choice, not AudioParameterBool: a bool keeps odd raw values from hosts
    // and then fails to restore from saved state (pluginval catches this). Stored values stay 0/1.
    auto bo = [&](const String& id, const String& name, bool def) {
        l.add(std::make_unique<AudioParameterChoice>(ParameterID { id, 1 }, name, StringArray { "Off", "On" }, def ? 1 : 0));
    };

    fl(ids::punch, "Punch", -24, 48, 7, 0, "st"); // negative = swoop up into the note
    fl(ids::punchTime, "Punch Time", 5, 400, 40, 60, "ms");
    fl(ids::glide, "Glide", 0, 1000, 60, 120, "ms");
    bo(ids::legato, "Legato", true);
    bo(ids::punchOnLegato, "Punch On Slide", false);

    fl(ids::subLevel, "Sub Level", 0, 1, 1);
    ch(ids::subOct, "Sub Octave", { "-2", "-1", "0" }, 2);
    fl(ids::subDrive, "Sub Drive", 0, 1, 0);

    ch(ids::table, "Wavetable", tableNames(), 0);
    fl(ids::toneLevel, "Tone Level", 0, 1, 0.5f);
    fl(ids::toneLowCut, "Tone Low Cut", 20, 500, 70, 100, "Hz");
    l.add(std::make_unique<AudioParameterInt>(ParameterID { ids::unison, 1 }, "Unison", 1, 7, 3));
    fl(ids::detune, "Detune", 0, 60, 8, 0, "ct");
    fl(ids::width, "Width", 0, 1, 0.7f);

    fl(ids::bite, "Bite", 0, 1, 0.5f);
    fl(ids::biteTime, "Bite Time", 5, 400, 30, 60, "ms");

    ch(ids::filterMode, "Filter Mode", { "Off", "Peak", "Comb", "Peak+Comb", "Low-pass 12", "Low-pass 24", "High-pass", "Band-pass", "Notch", "Acid", "Warm Ladder" }, 1);
    fl(ids::filterQ, "Filter Q", 0.5f, 20, 5, 4);
    fl(ids::filterGain, "Filter Gain", 0, 6, 2);
    fl(ids::combFb, "Comb Feedback", -0.95f, 0.95f, 0.6f);

    fl(ids::attack, "Attack", 0, 200, 1, 10, "ms");
    fl(ids::decay, "Decay", 0.05f, 10, 2.5f, 1.5f, "s");
    fl(ids::sustain, "Sustain", 0, 1, 0.6f);
    fl(ids::release, "Release", 5, 3000, 120, 200, "ms");
    fl(ids::click, "Click", 0, 1, 0.2f);
    fl(ids::velSens, "Velocity", 0, 1, 0.5f);

    fl(ids::motionSpeed, "Motion Speed", 0.25f, 4, 1, 1, "x");
    fl(ids::driftAmount, "Drift Amount", 0, 2, 1, 0, "x");
    fl(ids::morphOffset, "Morph Offset", -1, 1, 0);
    fl(ids::driveAmount, "Grit Amount", 0, 2, 1, 0, "x");
    fl(ids::splitHz, "Split", 0, 1000, 0, 200, "Hz"); // grit + motion filter only above this; 0 = whole body
    fl(ids::filterOffset, "Filter Offset", -4, 4, 0, 0, "oct");

    ch(ids::sceneCount, "Scenes", { "1", "2", "3", "4", "5", "6", "7", "8" }, 0);
    ch(ids::sceneMode, "Scene Per Note", { "Off", "Velocity", "Round Robin", "Random" }, 0);
    fl(ids::sceneMacro, "Scene", 0, 1, 0);
    fl(ids::sceneGlide, "Scene Glide", 0, 500, 40, 80, "ms");
    bo(ids::levelMatch, "Level Match", true);

    // ---- texture layer
    ch(ids::texSource, "Texture Source", { "Off", "Sine", "Square", "Saw", "Noise", "Wavetable", "Sample" }, 0);
    ch(ids::texTable, "Texture Table", tableNames(), 8);
    ch(ids::texPitch, "Texture Pitch", { "Follow note", "Fixed root" }, 0);
    l.add(std::make_unique<AudioParameterInt>(ParameterID { ids::texRoot, 1 }, "Texture Root", 24, 84, 45, AudioParameterIntAttributes().withLabel("note")));
    fl(ids::texLevel, "Texture Level", 0, 1, 0.5f);
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { ids::texSemi, 1 }, "Texture Semi", NormalisableRange<float>(-24, 24, 1), 0.0f, AudioParameterFloatAttributes().withLabel("st")));
    fl(ids::texMorph, "Texture Position", -1, 1, 0);
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { ids::texShift, 1 }, "Texture Shift", NormalisableRange<float>(-1000, 1000, 0, 0.35f, true), 0.0f, AudioParameterFloatAttributes().withLabel("Hz")));
    fl(ids::texRing, "Texture Ring", 0, 1, 0);
    fl(ids::texRingRatio, "Texture Ring Ratio", 0.25f, 8, 1.5f, 1.5f, "x");
    ch(ids::texReso, "Texture Resonators", { "Off", "Octaves", "Fifths", "Minor", "Metal", "Tube", "Plastic" }, 0);
    fl(ids::texResoMix, "Texture Reso Mix", 0, 1, 0.6f);
    fl(ids::texResoDecay, "Texture Reso Decay", 0, 1, 0.5f);
    fl(ids::texFold, "Texture Fold", 0, 1, 0);
    fl(ids::texCrush, "Texture Crush", 0, 1, 0);
    fl(ids::texChop, "Texture Chop", 0, 1, 0);
    ch(ids::texChopRate, "Texture Chop Rate", { "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" }, 2);
    fl(ids::texChopSmooth, "Texture Chop Smooth", 0, 1, 0.6f);
    ch(ids::texEnv, "Texture Envelope", { "Sustain", "Hit" }, 0);
    fl(ids::texDecay, "Texture Hit Decay", 20, 3000, 300, 300, "ms");
    fl(ids::texWidth, "Texture Width", 0, 1, 0.7f);
    fl(ids::texFxSend, "Texture FX Send", 0, 1, 1);
    fl(ids::texGrainSize, "Grain Size", 10, 400, 80, 80, "ms");
    fl(ids::texGrainDensity, "Grain Density", 2, 120, 30, 30, "/s");
    fl(ids::texGrainJitter, "Grain Jitter", 0, 1, 0.3f);

    // ---- analog
    fl(ids::analogDrift, "Analog Drift", 0, 1, 0);
    ch(ids::analogSat, "Saturation", { "Off", "Tape", "Transformer", "Tube", "Console", "Warm" }, 0);
    fl(ids::analogAmount, "Saturation Amount", 0, 1, 0.5f);
    // ---- FX page
    ch(ids::phaserMode, "Phaser", { "Off", "Free", "Synced", "Filter curve" }, 0);
    ch(ids::phaserStages, "Phaser Stages", { "4", "8", "12" }, 1);
    fl(ids::phaserRate, "Phaser Rate", 0.02f, 10, 0.5f, 0.5f, "Hz");
    ch(ids::phaserSync, "Phaser Sync", { "1/1", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T", "2 bars", "4 bars" }, 3);
    fl(ids::phaserCenter, "Phaser Centre", 60, 6000, 800, 700, "Hz");
    fl(ids::phaserDepth, "Phaser Depth", 0, 1, 0.6f);
    fl(ids::phaserFeedback, "Phaser Feedback", -0.95f, 0.95f, 0.5f);
    fl(ids::phaserMix, "Phaser Mix", 0, 1, 0.8f);
    fl(ids::chorusMix, "Chorus Mix", 0, 1, 0);
    fl(ids::chorusRate, "Chorus Rate", 0.05f, 5, 0.6f, 0.6f, "Hz");
    fl(ids::chorusDepth, "Chorus Depth", 0, 1, 0.5f);
    fl(ids::spaceMix, "Space Mix", 0, 1, 0);
    fl(ids::spaceSize, "Space Size", 0, 1, 0.6f);
    fl(ids::spaceDecay, "Space Decay", 0.2f, 15, 2.5f, 2.5f, "s");
    fl(ids::spaceDamp, "Space Damping", 0, 1, 0.5f);
    fl(ids::spacePreDelay, "Space Pre-delay", 0, 250, 20, 40, "ms");
    fl(ids::spaceDuck, "Space Duck", 0, 1, 0.5f);
    fl(ids::eqLowGain, "EQ Low", -12, 12, 0, 0, "dB");
    fl(ids::eqLowFreq, "EQ Low Freq", 30, 500, 120, 120, "Hz");
    fl(ids::eqMidGain, "EQ Mid", -12, 12, 0, 0, "dB");
    fl(ids::eqMidFreq, "EQ Mid Freq", 100, 8000, 800, 800, "Hz");
    fl(ids::eqMidQ, "EQ Mid Q", 0.3f, 6, 0.8f, 1);
    fl(ids::eqHighGain, "EQ High", -12, 12, 0, 0, "dB");
    fl(ids::eqHighFreq, "EQ High Freq", 1000, 16000, 5000, 5000, "Hz");
    fl(ids::eqHighCut, "EQ High Cut", 1000, 20000, 20000, 6000, "Hz");

    fl(ids::glue, "Glue", 0, 1, 0.3f);
    fl(ids::monoBelow, "Mono Below", 0, 300, 100, 0, "Hz");
    fl(ids::outGain, "Output", -24, 6, -3, 0, "dB");

    for (auto& e : extraParams()) {
        switch (e.kind) {
            case ExtraParam::Float: fl(e.id, e.name, e.lo, e.hi, e.def, e.centre, e.unit); break;
            case ExtraParam::Choice: ch(e.id, e.name, e.choices, (int)e.def); break;
            case ExtraParam::Bool: bo(e.id, e.name, e.def > 0.5f); break;
            case ExtraParam::Int:
                l.add(std::make_unique<AudioParameterInt>(ParameterID { e.id, 1 }, e.name, (int)e.lo, (int)e.hi, (int)e.def,
                                                          AudioParameterIntAttributes().withAutomatable(e.automatable).withLabel(e.unit)));
                break;
        }
    }
    return l;
}

// Cached raw-value pointers for the audio thread.
struct ParamRefs
{
    std::atomic<float> *punch, *punchTime, *glide, *legato, *punchOnLegato, *subLevel, *subOct, *subDrive,
        *table, *toneLevel, *toneLowCut, *unison, *detune, *width, *bite, *biteTime, *filterMode, *filterQ,
        *filterGain, *combFb, *attack, *decay, *sustain, *release, *click, *velSens, *motionSpeed, *driftAmount,
        *morphOffset, *driveAmount, *filterOffset, *glue, *monoBelow, *outGain,
        *sceneCount, *sceneMode, *sceneMacro, *sceneGlide, *levelMatch, *splitHz,
        *texSource, *texTable, *texPitch, *texRoot, *texLevel, *texSemi, *texMorph, *texShift, *texRing, *texRingRatio,
        *texReso, *texResoMix, *texResoDecay, *texFold, *texCrush, *texChop, *texChopRate, *texChopSmooth, *texEnv,
        *texDecay, *texWidth, *texFxSend, *texGrainSize, *texGrainDensity, *texGrainJitter,
        *analogDrift, *analogSat, *analogAmount, *phaserMode, *phaserStages, *phaserRate, *phaserSync, *phaserCenter,
        *phaserDepth, *phaserFeedback, *phaserMix, *chorusMix, *chorusRate, *chorusDepth, *spaceMix, *spaceSize, *spaceDecay,
        *spaceDamp, *spacePreDelay, *spaceDuck, *eqLowGain, *eqLowFreq, *eqMidGain, *eqMidFreq, *eqMidQ, *eqHighGain,
        *eqHighFreq, *eqHighCut;
    std::vector<std::atomic<float>*> extra; // same order as extraParams()

    void init(juce::AudioProcessorValueTreeState& s)
    {
        auto g = [&](const juce::String& id) { auto* p = s.getRawParameterValue(id); jassert(p); return p; };
        punch = g(ids::punch); punchTime = g(ids::punchTime); glide = g(ids::glide); legato = g(ids::legato);
        punchOnLegato = g(ids::punchOnLegato); subLevel = g(ids::subLevel); subOct = g(ids::subOct); subDrive = g(ids::subDrive);
        table = g(ids::table); toneLevel = g(ids::toneLevel); toneLowCut = g(ids::toneLowCut); unison = g(ids::unison);
        detune = g(ids::detune); width = g(ids::width); bite = g(ids::bite); biteTime = g(ids::biteTime);
        filterMode = g(ids::filterMode); filterQ = g(ids::filterQ); filterGain = g(ids::filterGain); combFb = g(ids::combFb);
        attack = g(ids::attack); decay = g(ids::decay); sustain = g(ids::sustain); release = g(ids::release);
        click = g(ids::click); velSens = g(ids::velSens); motionSpeed = g(ids::motionSpeed); driftAmount = g(ids::driftAmount);
        morphOffset = g(ids::morphOffset); driveAmount = g(ids::driveAmount); filterOffset = g(ids::filterOffset);
        glue = g(ids::glue); monoBelow = g(ids::monoBelow); outGain = g(ids::outGain);
        sceneCount = g(ids::sceneCount); sceneMode = g(ids::sceneMode); sceneMacro = g(ids::sceneMacro);
        sceneGlide = g(ids::sceneGlide); levelMatch = g(ids::levelMatch); splitHz = g(ids::splitHz);
        texSource = g(ids::texSource); texTable = g(ids::texTable); texPitch = g(ids::texPitch); texRoot = g(ids::texRoot);
        texLevel = g(ids::texLevel); texSemi = g(ids::texSemi); texMorph = g(ids::texMorph); texShift = g(ids::texShift);
        texRing = g(ids::texRing); texRingRatio = g(ids::texRingRatio); texReso = g(ids::texReso); texResoMix = g(ids::texResoMix);
        texResoDecay = g(ids::texResoDecay); texFold = g(ids::texFold); texCrush = g(ids::texCrush); texChop = g(ids::texChop);
        texChopRate = g(ids::texChopRate); texChopSmooth = g(ids::texChopSmooth); texEnv = g(ids::texEnv); texDecay = g(ids::texDecay);
        texWidth = g(ids::texWidth); texFxSend = g(ids::texFxSend); texGrainSize = g(ids::texGrainSize);
        texGrainDensity = g(ids::texGrainDensity); texGrainJitter = g(ids::texGrainJitter);
        analogDrift = g(ids::analogDrift); analogSat = g(ids::analogSat); analogAmount = g(ids::analogAmount);
        phaserMode = g(ids::phaserMode); phaserStages = g(ids::phaserStages); phaserRate = g(ids::phaserRate);
        phaserSync = g(ids::phaserSync); phaserCenter = g(ids::phaserCenter); phaserDepth = g(ids::phaserDepth);
        phaserFeedback = g(ids::phaserFeedback); phaserMix = g(ids::phaserMix); chorusMix = g(ids::chorusMix);
        chorusRate = g(ids::chorusRate); chorusDepth = g(ids::chorusDepth); spaceMix = g(ids::spaceMix); spaceSize = g(ids::spaceSize);
        spaceDecay = g(ids::spaceDecay); spaceDamp = g(ids::spaceDamp); spacePreDelay = g(ids::spacePreDelay); spaceDuck = g(ids::spaceDuck);
        eqLowGain = g(ids::eqLowGain); eqLowFreq = g(ids::eqLowFreq); eqMidGain = g(ids::eqMidGain); eqMidFreq = g(ids::eqMidFreq);
        eqMidQ = g(ids::eqMidQ); eqHighGain = g(ids::eqHighGain); eqHighFreq = g(ids::eqHighFreq); eqHighCut = g(ids::eqHighCut);
        for (auto& e : extraParams()) extra.push_back(g(e.id));
    }

    // audio thread: copy scalar values into the engine params (lanes are handled separately)
    void read(tf::Params& p) const
    {
        auto v = [](std::atomic<float>* a) { return a->load(std::memory_order_relaxed); };
        p.punchSemis = v(punch); p.punchTime = v(punchTime) * 0.001f; p.glideTime = v(glide) * 0.001f;
        p.legato = v(legato) > 0.5f; p.punchOnLegato = v(punchOnLegato) > 0.5f;
        p.subLevel = v(subLevel); p.subOct = (int)std::lround(v(subOct)) - 2; p.subDrive = v(subDrive);
        p.table = (int)std::lround(v(table)); p.toneLevel = v(toneLevel); p.toneLowCut = v(toneLowCut);
        p.unison = (int)std::lround(v(unison)); p.detuneCents = v(detune); p.width = v(width);
        p.bite = v(bite); p.biteTime = v(biteTime) * 0.001f;
        p.filterMode = (tf::FilterMode)(int)std::lround(v(filterMode)); p.filterQ = v(filterQ);
        p.filterGain = v(filterGain); p.combFb = v(combFb);
        p.attack = v(attack) * 0.001f; p.decay = v(decay); p.sustain = v(sustain); p.release = v(release) * 0.001f;
        p.click = v(click); p.velSens = v(velSens);
        p.motionSpeed = v(motionSpeed); p.driftAmount = v(driftAmount); p.morphOffset = v(morphOffset);
        p.driveAmount = v(driveAmount); p.filterOffsetOct = v(filterOffset);
        p.glue = v(glue); p.monoBelow = v(monoBelow); p.outGain = juce::Decibels::decibelsToGain(v(outGain), -60.0f);
        p.sceneCount = (int)std::lround(v(sceneCount)) + 1; p.sceneNoteMode = (tf::SceneNoteMode)(int)std::lround(v(sceneMode));
        p.sceneMacro = v(sceneMacro); p.sceneGlide = v(sceneGlide) * 0.001f; p.levelMatch = v(levelMatch) > 0.5f;
        p.splitHz = v(splitHz) < 20.0f ? 0.0f : v(splitHz);
        auto& t = p.tex;
        t.source = (tf::TexSource)(int)std::lround(v(texSource)); t.table = (int)std::lround(v(texTable));
        t.pitch = (tf::TexPitch)(int)std::lround(v(texPitch)); t.root = v(texRoot); t.level = v(texLevel); t.semi = v(texSemi);
        t.morph = v(texMorph); t.shiftHz = v(texShift); t.ring = v(texRing); t.ringRatio = v(texRingRatio);
        t.reso = (tf::ResoMode)(int)std::lround(v(texReso)); t.resoMix = v(texResoMix); t.resoDecay = v(texResoDecay);
        t.fold = v(texFold); t.crush = v(texCrush); t.chop = v(texChop); t.chopRate = (int)std::lround(v(texChopRate));
        t.chopSmooth = v(texChopSmooth); t.env = (tf::TexEnv)(int)std::lround(v(texEnv)); t.decay = v(texDecay) * 0.001f;
        t.width = v(texWidth); t.fxSend = v(texFxSend); t.grainSize = v(texGrainSize) * 0.001f;
        t.grainDensity = v(texGrainDensity); t.grainJitter = v(texGrainJitter);
        p.analogDrift = v(analogDrift); p.analogSat = (tf::AnalogSat)(int)std::lround(v(analogSat)); p.analogAmount = v(analogAmount);
        auto& f = p.fx;
        f.phaserMode = (tf::PhaserMode)(int)std::lround(v(phaserMode)); f.phaserStages = (int)std::lround(v(phaserStages));
        f.phaserRateHz = v(phaserRate); f.phaserSync = (int)std::lround(v(phaserSync)); f.phaserCenter = v(phaserCenter);
        f.phaserDepth = v(phaserDepth); f.phaserFeedback = v(phaserFeedback); f.phaserMix = v(phaserMix);
        f.chorusMix = v(chorusMix); f.chorusRate = v(chorusRate); f.chorusDepth = v(chorusDepth);
        f.spaceMix = v(spaceMix); f.spaceSize = v(spaceSize); f.spaceDecay = v(spaceDecay); f.spaceDamp = v(spaceDamp);
        f.spacePreDelay = v(spacePreDelay) * 0.001f; f.spaceDuck = v(spaceDuck);
        f.eqLowGain = v(eqLowGain); f.eqLowFreq = v(eqLowFreq); f.eqMidGain = v(eqMidGain); f.eqMidFreq = v(eqMidFreq);
        f.eqMidQ = v(eqMidQ); f.eqHighGain = v(eqHighGain); f.eqHighFreq = v(eqHighFreq); f.eqHighCut = v(eqHighCut);
        const auto& ex = extraParams();
        for (size_t i = 0; i < ex.size(); ++i) ex[i].set(p, v(extra[i]));
    }
};

// message thread: push an engine Params (e.g. factory preset) into the plugin parameters
inline void writeParamsToState(juce::AudioProcessorValueTreeState& s, const tf::Params& p)
{
    auto set = [&](const juce::String& id, float value) {
        if (auto* prm = s.getParameter(id)) prm->setValueNotifyingHost(prm->convertTo0to1(value));
    };
    set(ids::punch, p.punchSemis); set(ids::punchTime, p.punchTime * 1000); set(ids::glide, p.glideTime * 1000);
    set(ids::legato, p.legato ? 1.f : 0.f); set(ids::punchOnLegato, p.punchOnLegato ? 1.f : 0.f);
    set(ids::subLevel, p.subLevel); set(ids::subOct, (float)(p.subOct + 2)); set(ids::subDrive, p.subDrive);
    set(ids::table, (float)p.table); set(ids::toneLevel, p.toneLevel); set(ids::toneLowCut, p.toneLowCut);
    set(ids::unison, (float)p.unison); set(ids::detune, p.detuneCents); set(ids::width, p.width);
    set(ids::bite, p.bite); set(ids::biteTime, p.biteTime * 1000);
    set(ids::filterMode, (float)(int)p.filterMode); set(ids::filterQ, p.filterQ); set(ids::filterGain, p.filterGain);
    set(ids::combFb, p.combFb);
    set(ids::attack, p.attack * 1000); set(ids::decay, p.decay); set(ids::sustain, p.sustain);
    set(ids::release, p.release * 1000); set(ids::click, p.click); set(ids::velSens, p.velSens);
    set(ids::motionSpeed, p.motionSpeed); set(ids::driftAmount, p.driftAmount); set(ids::morphOffset, p.morphOffset);
    set(ids::driveAmount, p.driveAmount); set(ids::filterOffset, p.filterOffsetOct);
    set(ids::glue, p.glue); set(ids::monoBelow, p.monoBelow);
    // a preset's own level trim, relative to the engine's default (0.8 = the usual -3 dB on the Output knob)
    set(ids::outGain, juce::jlimit(-24.0f, 6.0f, -3.0f + juce::Decibels::gainToDecibels(std::max(p.outGain, 1e-4f) / 0.8f)));
    set(ids::sceneCount, (float)(std::clamp(p.sceneCount, 1, tf::MaxScenes) - 1)); set(ids::sceneMode, (float)(int)p.sceneNoteMode);
    set(ids::sceneMacro, p.sceneMacro); set(ids::sceneGlide, p.sceneGlide * 1000); set(ids::levelMatch, p.levelMatch ? 1.f : 0.f);
    set(ids::splitHz, p.splitHz);
    const auto& t = p.tex;
    set(ids::texSource, (float)(int)t.source); set(ids::texTable, (float)t.table); set(ids::texPitch, (float)(int)t.pitch);
    set(ids::texRoot, t.root); set(ids::texLevel, t.level); set(ids::texSemi, t.semi); set(ids::texMorph, t.morph);
    set(ids::texShift, t.shiftHz); set(ids::texRing, t.ring); set(ids::texRingRatio, t.ringRatio); set(ids::texReso, (float)(int)t.reso);
    set(ids::texResoMix, t.resoMix); set(ids::texResoDecay, t.resoDecay); set(ids::texFold, t.fold); set(ids::texCrush, t.crush);
    set(ids::texChop, t.chop); set(ids::texChopRate, (float)t.chopRate); set(ids::texChopSmooth, t.chopSmooth);
    set(ids::texEnv, (float)(int)t.env); set(ids::texDecay, t.decay * 1000); set(ids::texWidth, t.width); set(ids::texFxSend, t.fxSend);
    set(ids::texGrainSize, t.grainSize * 1000); set(ids::texGrainDensity, t.grainDensity); set(ids::texGrainJitter, t.grainJitter);
    set(ids::analogDrift, p.analogDrift); set(ids::analogSat, (float)(int)p.analogSat); set(ids::analogAmount, p.analogAmount);
    const auto& f = p.fx;
    set(ids::phaserMode, (float)(int)f.phaserMode); set(ids::phaserStages, (float)f.phaserStages); set(ids::phaserRate, f.phaserRateHz);
    set(ids::phaserSync, (float)f.phaserSync); set(ids::phaserCenter, f.phaserCenter); set(ids::phaserDepth, f.phaserDepth);
    set(ids::phaserFeedback, f.phaserFeedback); set(ids::phaserMix, f.phaserMix);
    set(ids::chorusMix, f.chorusMix); set(ids::chorusRate, f.chorusRate); set(ids::chorusDepth, f.chorusDepth);
    set(ids::spaceMix, f.spaceMix); set(ids::spaceSize, f.spaceSize); set(ids::spaceDecay, f.spaceDecay); set(ids::spaceDamp, f.spaceDamp);
    set(ids::spacePreDelay, f.spacePreDelay * 1000); set(ids::spaceDuck, f.spaceDuck);
    set(ids::eqLowGain, f.eqLowGain); set(ids::eqLowFreq, f.eqLowFreq); set(ids::eqMidGain, f.eqMidGain); set(ids::eqMidFreq, f.eqMidFreq);
    set(ids::eqMidQ, f.eqMidQ); set(ids::eqHighGain, f.eqHighGain); set(ids::eqHighFreq, f.eqHighFreq); set(ids::eqHighCut, f.eqHighCut);
    for (auto& e : extraParams()) set(e.id, e.get(p));
}

// message thread: push only the scene-able fields (one scene's sound) into the plugin parameters
inline void writePatchToState(juce::AudioProcessorValueTreeState& s, const tf::ScenePatch& sp)
{
    tf::Params tmp; tf::applyPatch(sp, tmp);
    auto set = [&](const juce::String& id, float value) {
        if (auto* prm = s.getParameter(id)) prm->setValueNotifyingHost(prm->convertTo0to1(value));
    };
    set(ids::table, (float)tmp.table); set(ids::toneLevel, tmp.toneLevel); set(ids::morphOffset, tmp.morphOffset);
    set(ids::toneLowCut, tmp.toneLowCut); set(ids::unison, (float)tmp.unison); set(ids::detune, tmp.detuneCents);
    set(ids::width, tmp.width); set(ids::bite, tmp.bite); set(ids::driveAmount, tmp.driveAmount);
    set(ids::filterMode, (float)(int)tmp.filterMode); set(ids::filterOffset, tmp.filterOffsetOct);
    set(ids::filterQ, tmp.filterQ); set(ids::filterGain, tmp.filterGain); set(ids::combFb, tmp.combFb);
    const auto& t = tmp.tex;
    set(ids::texLevel, t.level); set(ids::texSemi, t.semi); set(ids::texMorph, t.morph); set(ids::texShift, t.shiftHz);
    set(ids::texRing, t.ring); set(ids::texRingRatio, t.ringRatio); set(ids::texResoMix, t.resoMix); set(ids::texResoDecay, t.resoDecay);
    set(ids::texFold, t.fold); set(ids::texCrush, t.crush); set(ids::texChop, t.chop); set(ids::texFxSend, t.fxSend);
    set("chainOrder", (float)tf::encodeChain(tmp.chain));
    set("gritType", (float)(int)tmp.gritType); set("gritTone", tmp.gritTone); set("gritMix", tmp.gritMix); set("grit2Drive", tmp.grit2Drive);
    set("oscBTable", (float)tmp.oscBTable); set("oscBLevel", tmp.oscBLevel); set("oscBMorph", tmp.oscBMorph); set("oscBMod", tmp.oscBMod);
    set("warpA", tmp.warpA); set("warpB", tmp.warpB);
}

// the texture parameters (for Randomize / Nudge / Undo)
inline const juce::StringArray& textureParamIds()
{
    static const juce::StringArray a { ids::texSource, ids::texTable, ids::texPitch, ids::texRoot, ids::texLevel, ids::texSemi,
        ids::texMorph, ids::texShift, ids::texRing, ids::texRingRatio, ids::texReso, ids::texResoMix, ids::texResoDecay, ids::texFold,
        ids::texCrush, ids::texChop, ids::texChopRate, ids::texChopSmooth, ids::texEnv, ids::texDecay, ids::texWidth, ids::texFxSend,
        ids::texGrainSize, ids::texGrainDensity, ids::texGrainJitter };
    return a;
}
