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
TF_ID(splitHz) TF_ID(sceneCount) TF_ID(sceneMode) TF_ID(sceneMacro) TF_ID(sceneGlide) TF_ID(levelMatch)
#undef TF_ID
}

inline juce::StringArray tableNames()
{
    juce::StringArray s;
    for (auto& d : tf::builtinTables()) s.add(d.name);
    s.add("Custom (imported)"); // index == tf::Engine::customTableIndex()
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

    fl(ids::punch, "Punch", -24, 36, 7, 0, "st"); // negative = swoop up into the note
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

    ch(ids::filterMode, "Filter Mode", { "Off", "Peak", "Comb", "Peak+Comb" }, 1);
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

    fl(ids::glue, "Glue", 0, 1, 0.3f);
    fl(ids::monoBelow, "Mono Below", 0, 300, 100, 0, "Hz");
    fl(ids::outGain, "Output", -24, 6, -3, 0, "dB");
    return l;
}

// Cached raw-value pointers for the audio thread.
struct ParamRefs
{
    std::atomic<float> *punch, *punchTime, *glide, *legato, *punchOnLegato, *subLevel, *subOct, *subDrive,
        *table, *toneLevel, *toneLowCut, *unison, *detune, *width, *bite, *biteTime, *filterMode, *filterQ,
        *filterGain, *combFb, *attack, *decay, *sustain, *release, *click, *velSens, *motionSpeed, *driftAmount,
        *morphOffset, *driveAmount, *filterOffset, *glue, *monoBelow, *outGain,
        *sceneCount, *sceneMode, *sceneMacro, *sceneGlide, *levelMatch, *splitHz;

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
    set(ids::outGain, -3.0f);
    set(ids::sceneCount, (float)(std::clamp(p.sceneCount, 1, tf::MaxScenes) - 1)); set(ids::sceneMode, (float)(int)p.sceneNoteMode);
    set(ids::sceneMacro, p.sceneMacro); set(ids::sceneGlide, p.sceneGlide * 1000); set(ids::levelMatch, p.levelMatch ? 1.f : 0.f);
    set(ids::splitHz, p.splitHz);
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
}
