#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "FactoryPresets.h"
#include "WavetableImport.h"

using LaneSet = std::array<tf::Lane, tf::NumLanes>;

struct LaneInfo { const char* name; float lo, hi, def; bool logScale; const char* unit; };
inline const LaneInfo& laneInfo(int i)
{
    static const LaneInfo info[tf::NumLanes] = {
        { "PITCH",  -12.0f, 12.0f, 0.0f, false, "st" },
        { "MORPH",    0.0f,  1.0f,  0.3f, false, "" },
        { "GRIT",     0.0f,  1.0f,  0.2f, false, "" },
        { "FILTER",  20.0f, 5000.0f, 400.0f, true, "Hz" },
        { "SCENE",    0.0f,  1.0f,  0.0f, false, "" },
        { "AMP",      0.0f,  1.0f,  1.0f, false, "" },
    };
    return info[i];
}

// options that apply to every instance (the logo menu), kept in Documents/Tailform/settings.xml
struct TailformSettings
{
    static juce::var get(const juce::String& key, const juce::var& def);
    static void set(const juce::String& key, const juce::var& value);
    static int initSubOct()      { return juce::jlimit(-2, 0, (int)get("initSubOct", 0)); }
    static int initBendRange()   { return juce::jlimit(0, 48, (int)get("initBendRange", 2)); }
    static bool presetToMain()   { return (bool)get("presetToMain", true); }
    static bool helpTips()       { return (bool)get("helpTips", true); }
    static float defaultScale()  { return juce::jlimit(0.6f, 1.6f, (float)(double)get("defaultScale", 1.0)); }
    static float analogScale()   { return juce::jlimit(0.0f, 1.0f, (float)(double)get("analogScale", 1.0)); }
    static std::atomic<float>& analogScaleLive() { static std::atomic<float> v { analogScale() }; return v; } // read by the audio thread
    static float gritScale()     { return juce::jlimit(0.0f, 1.0f, (float)(double)get("gritScale", 1.0)); }
    static std::atomic<float>& gritScaleLive() { static std::atomic<float> v { gritScale() }; return v; }
};

class TailformProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TailformProcessor();
    ~TailformProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Tailform"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override; // release + reverb decay, so hosts don't cut tails when rendering

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return presetName; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- lanes (message thread)
    LaneSet getLanes() const;
    void setLanes(const LaneSet& l);

    // ---- presets (message thread)
    const std::vector<tf::FactoryPreset>& factory() const { return factoryList; }
    void loadFactoryPreset(int index);
    void initPreset();
    bool saveUserPreset(const juce::File& f);
    bool loadUserPreset(const juce::File& f);
    static juce::File userPresetFolder();

    // ---- scenes (message thread). The knobs always show the edit scene.
    int getEditScene() const { return editScene.load(); }
    int getSceneCount() const;
    void selectEditScene(int index);
    void copyScene();
    void pasteScene();
    bool hasSceneClipboard() const { return clipboardValid; }
    tf::ScenePatch currentPatch() const;   // the knobs' current values as a scene

    // ---- texture layer (message thread)
    bool loadTextureSample(const juce::File& f, juce::String& message);
    juce::String textureSampleName; // empty = none
    bool hasTextureSample() const { return texSample != nullptr; }
    juce::String generateTexture();   // from the loaded sample's character; returns a short description
    void randomizeTexture();
    void nudgeTexture();
    // ---- MIDI learn for the four macros: the next CC that arrives while learning is linked to that macro.
    //      Saved with the project (not with presets, so a preset change keeps your controller).
    void learnMacro(int i) { learning.store(i); }
    void forgetMacro(int i) { if (i >= 0 && i < tf::NumMacros) macroCC[(size_t)i].store(-1); }
    int macroCCFor(int i) const { return i >= 0 && i < tf::NumMacros ? macroCC[(size_t)i].load() : -1; }
    int learningMacro() const { return learning.load(); }
    tf::Params currentParams();                 // knobs + curves as the engine would play them now
    void varySound(float amount = 1.0f); // small random steps on the sound's tone controls, loudness kept (one undo step)
    bool undoTexture() { return undo(); }       // the texture page's UNDO is the global one now
    bool canUndoTexture() const { return canUndo(); }

    // ---- undo / redo (message thread). Every edit gesture becomes one step; ~1000 steps are kept.
    std::atomic<int> presetLoads { 0 }; // the editor jumps back to MAIN when this changes
    bool undo();
    bool redo();
    bool canUndo() const { return historyPos > 0; }
    bool canRedo() const { return historyPos >= 0 && historyPos + 1 < (int)history.size(); }
    void noteUserActivity() { userTouched = true; }   // the editor calls this on every mouse press
    void checkpoint() { captureIfChanged(true); }     // record any pending change as its own step now
    int historySize() const { return (int)history.size(); }
    static constexpr int maxHistory = 1000;

    // ---- custom cabinet impulse response (message thread)
    bool loadCabIR(const juce::File& f, juce::String& message);
    juce::String cabIRName; // empty = none loaded

    // ---- transient layer one-shot (message thread)
    bool loadTransientSample(const juce::File& f, juce::String& message);
    juce::String transientName; // empty = built-in hits only

    // ---- resampling (message thread)
    juce::String resampleToWavetable();               // the current sound becomes the custom wavetable; returns a status line
    juce::File renderNoteToWav(int note, double seconds); // for dragging a note out into the DAW
    tf::Params snapshotParams();                      // everything the engine needs, as it stands now

    // ---- custom wavetable (message thread)
    bool importWavetableFile(const juce::File& f, juce::String& message);
    void setCustomFrames(std::vector<std::vector<float>> frames, const juce::String& name);
    const tf::WaveTable* customTableForUI() const { return customTable.get(); }
    juce::String customName; // empty = nothing imported yet
    double hostBpm() const { return lastBpm.load(); }

    juce::String presetName { "Init" };
    int factoryIndex = -1;
    std::atomic<int> stateVersion { 0 }; // bumped whenever lanes/preset change outside the editor
    std::atomic<float> editorScale { 1.0f }; // window size, saved with the project

    juce::AudioProcessorValueTreeState apvts;
    tf::Engine& engine() { return eng; }

private:
    struct CabIRData { std::vector<float> data; double rate = 48000.0; };
    void setCabIR(std::shared_ptr<const CabIRData> d, const juce::String& name);
    std::shared_ptr<const CabIRData> cabIRData;
    std::shared_ptr<tf::ConvIR> cabConv;
    std::vector<std::shared_ptr<tf::ConvIR>> retiredConvs;
    std::array<std::atomic<int>, tf::NumMacros> macroCC { { -1, -1, -1, -1 } };
    std::atomic<int> learning { -1 };
    std::array<juce::RangedAudioParameter*, tf::NumMacros> macroParams {};
    juce::ValueTree stateTree(bool withBlobs);
    void applyStateTree(juce::ValueTree tree);   // tree without the big blobs (those are set separately)
    struct Snapshot {
        juce::MemoryBlock packed;   // gzipped state tree (params, lanes, scenes, names)
        std::shared_ptr<tf::WaveTable> table; std::shared_ptr<const std::vector<std::vector<float>>> frames; juce::String tableName;
        std::shared_ptr<tf::TexSample> sample; juce::String sampleName;
        std::shared_ptr<const CabIRData> cab; juce::String cabName;
        std::shared_ptr<tf::TexSample> hit; juce::String hitName;
    };
    Snapshot makeSnapshot();
    void applySnapshot(const Snapshot& s);
    void captureIfChanged(bool userEdit);
    uint64_t fullHash() const;
    std::vector<Snapshot> history; int historyPos = -1;
    // hosts (and pluginval) may save / restore state from a non-message thread while the undo timer reads it
    juce::CriticalSection stateLock;
    std::atomic<bool> shuttingDown { false };
    std::atomic<int> timerBusy { 0 };
    uint64_t baselineHash = 0, pendingHash = 0; int pendingTicks = 0, tickCount = 0;
    bool userTouched = false;
    std::atomic<bool> historyResetPending { true };
    bool loadingUserPreset = false;
    juce::ValueTree lanesToTree() const;
    void lanesFromTree(const juce::ValueTree& t);
    void renderChunk(float* L, float* R, int n);

    tf::Engine eng;
    ParamRefs refs;
    std::vector<tf::FactoryPreset> factoryList;

    LaneSet lanes;
    mutable juce::SpinLock laneLock;
    std::atomic<bool> lanesDirty { true };
    std::vector<float> scratch;

    void timerCallback() override;       // re-measures scene levels after edits
    juce::ValueTree scenesToTree();
    void scenesFromTree(const juce::ValueTree& t);
    void setAllScenes(const tf::ScenePatch& p);
    uint64_t sceneHash() const;
    std::array<tf::ScenePatch, tf::MaxScenes> sceneStore {};
    std::array<float, tf::MaxScenes> sceneGains { 1, 1, 1, 1, 1, 1, 1, 1 };
    std::atomic<int> editScene { 0 };
    std::atomic<bool> scenesDirty { true };
    tf::ScenePatch clipboard {}; bool clipboardValid = false;
    uint64_t lastHash = 0, measuredHash = 0;
    std::shared_ptr<const std::vector<std::vector<float>>> customFrames;
    void setCustomShared(std::shared_ptr<tf::WaveTable> wt, std::shared_ptr<const std::vector<std::vector<float>>> frames, const juce::String& name);
    std::shared_ptr<tf::WaveTable> customTable;
    std::vector<std::shared_ptr<tf::WaveTable>> retiredTables; // kept alive a while after a swap
    std::atomic<double> lastBpm { 120.0 };
    void setTextureSample(std::shared_ptr<tf::TexSample> s, const juce::String& name);
    void setTextureLevelByEar(float belowBodyDb);
    void setParam(const juce::String& id, float value);
    std::shared_ptr<tf::TexSample> texSample, hitSample;
    void setHitSample(std::shared_ptr<tf::TexSample> s, const juce::String& name);
    std::vector<std::shared_ptr<tf::TexSample>> retiredSamples;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TailformProcessor)
};
