#include "PluginProcessor.h"
#include "PluginEditor.h"

TailformProcessor::TailformProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TAILFORM", createLayout())
{
    refs.init(apvts);
    tf::TableBank::get(); // build shared wavetables now, not on the audio thread
    factoryList = tf::factoryPresets();
    initPreset();
}

void TailformProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    eng.prepare((float)sampleRate);
    scratch.assign((size_t)std::max(samplesPerBlock, 4096), 0.0f);
    lanesDirty = true;
}

bool TailformProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void TailformProcessor::renderChunk(float* L, float* R, int n)
{
    if (R != nullptr) { eng.process(L, R, n); return; }
    while (n > 0) { // mono output: render right channel into scratch and fold down
        const int c = std::min(n, (int)scratch.size());
        eng.process(L, scratch.data(), c);
        for (int i = 0; i < c; ++i) L[i] = 0.5f * (L[i] + scratch[(size_t)i]);
        L += c; n -= c;
    }
}

void TailformProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    refs.read(eng.p);

    if (lanesDirty.load()) {
        juce::SpinLock::ScopedTryLockType tl(laneLock);
        if (tl.isLocked()) {
            for (int i = 0; i < tf::NumLanes; ++i) {
                auto& dst = eng.p.lane(i); const auto& src = lanes[(size_t)i];
                dst.pts.assign(src.pts.begin(), src.pts.begin() + (long)std::min<size_t>(src.pts.size(), dst.pts.capacity()));
                dst.loop = src.loop; dst.loopStart = src.loopStart; dst.loopEnd = src.loopEnd;
            }
            lanesDirty = false;
        }
    }

    const int n = buffer.getNumSamples();
    float* L = buffer.getWritePointer(0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    int pos = 0;
    for (const auto meta : midi) {
        const int smp = std::clamp(meta.samplePosition, 0, n);
        if (smp > pos) { renderChunk(L + pos, R ? R + pos : nullptr, smp - pos); pos = smp; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) eng.noteOn(m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) eng.noteOff(m.getNoteNumber());
        else if (m.isPitchWheel()) eng.setPitchBend((float)(m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isControllerOfType(1)) eng.setModWheel((float)m.getControllerValue() / 127.0f);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) eng.allNotesOff();
    }
    if (pos < n) renderChunk(L + pos, R ? R + pos : nullptr, n - pos);
}

// ---------------- lanes ----------------
LaneSet TailformProcessor::getLanes() const
{
    const juce::SpinLock::ScopedLockType sl(laneLock);
    return lanes;
}

void TailformProcessor::setLanes(const LaneSet& l)
{
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        lanes = l;
    }
    lanesDirty = true;
}

static juce::String lanePointsToString(const tf::Lane& l)
{
    juce::StringArray parts;
    for (auto& p : l.pts) parts.add(juce::String(p.t, 4) + "," + juce::String(p.v, 4) + "," + juce::String(p.curve, 3));
    return parts.joinIntoString(";");
}

static tf::Lane laneFromString(const juce::String& s, float def)
{
    tf::Lane l;
    for (auto& part : juce::StringArray::fromTokens(s, ";", "")) {
        auto f = juce::StringArray::fromTokens(part, ",", "");
        if (f.size() >= 2) l.pts.push_back({ f[0].getFloatValue(), f[1].getFloatValue(), f.size() > 2 ? f[2].getFloatValue() : 0.0f });
    }
    if (l.pts.empty()) l.pts.push_back({ 0.0f, def });
    return l;
}

juce::ValueTree TailformProcessor::lanesToTree() const
{
    juce::ValueTree t("LANES");
    const auto ls = getLanes();
    for (int i = 0; i < tf::NumLanes; ++i) {
        juce::ValueTree c("LANE");
        c.setProperty("id", i, nullptr);
        c.setProperty("pts", lanePointsToString(ls[(size_t)i]), nullptr);
        c.setProperty("loop", ls[(size_t)i].loop, nullptr);
        c.setProperty("loopStart", ls[(size_t)i].loopStart, nullptr);
        t.appendChild(c, nullptr);
    }
    return t;
}

void TailformProcessor::lanesFromTree(const juce::ValueTree& t)
{
    LaneSet ls;
    for (int i = 0; i < tf::NumLanes; ++i) ls[(size_t)i] = tf::Lane{ { 0.0f, laneInfo(i).def } };
    for (auto c : t) {
        const int i = c.getProperty("id", -1);
        if (i < 0 || i >= tf::NumLanes) continue;
        auto l = laneFromString(c.getProperty("pts").toString(), laneInfo(i).def);
        l.loop = c.getProperty("loop", false);
        l.loopStart = c.getProperty("loopStart", 0);
        ls[(size_t)i] = l;
    }
    setLanes(ls);
}

// ---------------- state ----------------
void TailformProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild(state.getChildWithName("LANES"), nullptr);
    state.appendChild(lanesToTree(), nullptr);
    state.setProperty("presetName", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, destData);
}

void TailformProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        auto tree = juce::ValueTree::fromXml(*xml);
        if (!tree.hasType(apvts.state.getType())) return;
        lanesFromTree(tree.getChildWithName("LANES"));
        presetName = tree.getProperty("presetName", "Init").toString();
        tree.removeChild(tree.getChildWithName("LANES"), nullptr);
        apvts.replaceState(tree);
        ++stateVersion;
    }
}

// ---------------- presets ----------------
void TailformProcessor::loadFactoryPreset(int index)
{
    if (index < 0 || index >= (int)factoryList.size()) return;
    const auto& fp = factoryList[(size_t)index];
    writeParamsToState(apvts, fp.p);
    LaneSet ls;
    for (int i = 0; i < tf::NumLanes; ++i) ls[(size_t)i] = fp.p.lane(i);
    setLanes(ls);
    presetName = fp.name;
    factoryIndex = index;
    ++stateVersion;
}

void TailformProcessor::initPreset()
{
    tf::Params p; // engine defaults
    p.drift = tf::Lane{ { 0, 0 } }; p.morph = tf::Lane{ { 0, 0.3f } };
    p.drive = tf::Lane{ { 0, 0.2f } }; p.filterHz = tf::Lane{ { 0, 400 } };
    writeParamsToState(apvts, p);
    LaneSet ls;
    for (int i = 0; i < tf::NumLanes; ++i) ls[(size_t)i] = p.lane(i);
    setLanes(ls);
    presetName = "Init";
    factoryIndex = -1;
    ++stateVersion;
}

juce::File TailformProcessor::userPresetFolder()
{
    auto f = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Tailform").getChildFile("Presets");
    f.createDirectory();
    return f;
}

bool TailformProcessor::saveUserPreset(const juce::File& file)
{
    presetName = file.getFileNameWithoutExtension();
    juce::MemoryBlock mb; getStateInformation(mb);
    if (auto xml = getXmlFromBinary(mb.getData(), (int)mb.getSize())) {
        factoryIndex = -1;
        return xml->writeTo(file);
    }
    return false;
}

bool TailformProcessor::loadUserPreset(const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse(file)) {
        juce::MemoryBlock mb; copyXmlToBinary(*xml, mb);
        setStateInformation(mb.getData(), (int)mb.getSize());
        presetName = file.getFileNameWithoutExtension();
        factoryIndex = -1;
        ++stateVersion;
        return true;
    }
    return false;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TailformProcessor(); }
