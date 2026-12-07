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
        { "PITCH DRIFT", -12.0f, 12.0f, 0.0f, false, "st" },
        { "MORPH",        0.0f,  1.0f,  0.3f, false, "" },
        { "GRIT",         0.0f,  1.0f,  0.2f, false, "" },
        { "FILTER",      20.0f, 5000.0f, 400.0f, true, "Hz" },
    };
    return info[i];
}

class TailformProcessor : public juce::AudioProcessor
{
public:
    TailformProcessor();
    ~TailformProcessor() override = default;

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
    double getTailLengthSeconds() const override { return 0.5; }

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

    // ---- custom wavetable (message thread)
    bool importWavetableFile(const juce::File& f, juce::String& message);
    void setCustomFrames(std::vector<std::vector<float>> frames, const juce::String& name);
    const tf::WaveTable* customTableForUI() const { return customTable.get(); }
    juce::String customName; // empty = nothing imported yet
    double hostBpm() const { return lastBpm.load(); }

    juce::String presetName { "Init" };
    int factoryIndex = -1;
    std::atomic<int> stateVersion { 0 }; // bumped whenever lanes/preset change outside the editor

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
    std::vector<std::vector<float>> customFrames;
    std::shared_ptr<tf::WaveTable> customTable;
    std::vector<std::shared_ptr<tf::WaveTable>> retiredTables; // kept alive a while after a swap
    std::atomic<double> lastBpm { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TailformProcessor)
};
