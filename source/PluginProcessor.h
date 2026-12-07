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
    };
    return info[i];
}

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
    bool undoTexture();
    bool canUndoTexture() const { return !texUndo.empty(); }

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
    std::vector<std::vector<float>> customFrames;
    std::shared_ptr<tf::WaveTable> customTable;
    std::vector<std::shared_ptr<tf::WaveTable>> retiredTables; // kept alive a while after a swap
    std::atomic<double> lastBpm { 120.0 };
    void setTextureSample(std::shared_ptr<tf::TexSample> s, const juce::String& name);
    void pushTextureUndo();
    void setTextureLevelByEar(float belowBodyDb);
    void setParam(const juce::String& id, float value);
    std::shared_ptr<tf::TexSample> texSample;
    std::vector<std::shared_ptr<tf::TexSample>> retiredSamples;
    std::vector<std::vector<float>> texUndo;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TailformProcessor)
};
