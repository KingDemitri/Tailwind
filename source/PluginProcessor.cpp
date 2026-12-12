#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstring>

namespace {
juce::CriticalSection settingsLock;
juce::PropertiesFile& settingsFile()
{
    static juce::PropertiesFile f(juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Tailform").getChildFile("settings.xml"),
                                  [] { juce::PropertiesFile::Options o; o.storageFormat = juce::PropertiesFile::storeAsXML; o.millisecondsBeforeSaving = 0; return o; }());
    return f;
}
}
juce::var TailformSettings::get(const juce::String& key, const juce::var& def)
{
    const juce::ScopedLock sl(settingsLock);
    auto& f = settingsFile();
    return f.containsKey(key) ? juce::var(f.getValue(key)) : def;
}
void TailformSettings::set(const juce::String& key, const juce::var& value)
{
    const juce::ScopedLock sl(settingsLock);
    auto& f = settingsFile();
    f.getFile().getParentDirectory().createDirectory();
    f.setValue(key, value); f.saveIfNeeded();
}

TailformProcessor::TailformProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TAILFORM", createLayout())
{
    refs.init(apvts);
    for (int i = 0; i < tf::NumMacros; ++i) macroParams[(size_t)i] = apvts.getParameter("macro" + juce::String(i + 1));
    tf::TableBank::get(); // build shared wavetables now, not on the audio thread
    factoryList = tf::factoryPresets();
    editorScale = TailformSettings::defaultScale(); // a saved project overrides this
    initPreset();
    startTimer(100);
}

TailformProcessor::~TailformProcessor()
{
    // hosts (pluginval) may delete us from another thread while the timer callback is mid-way on the message thread:
    // stop new callbacks, then wait for one in flight to finish before any member goes away
    shuttingDown = true;
    stopTimer();
    while (timerBusy.load() > 0) juce::Thread::sleep(1);
    const juce::ScopedLock sl(stateLock);
}

void TailformProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    eng.prepare((float)sampleRate);
    if (cabIRData) setCabIR(cabIRData, cabIRName); // resample the custom cabinet to the new rate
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
    eng.p.analogScale = TailformSettings::analogScaleLive().load(std::memory_order_relaxed);
    eng.p.gritScale = TailformSettings::gritScaleLive().load(std::memory_order_relaxed);

    double bpm = 120.0, ppq = 0.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    eng.setTransport(bpm, playing, ppq);
    lastBpm.store(bpm);

    if (lanesDirty.load() || scenesDirty.load()) {
        juce::SpinLock::ScopedTryLockType tl(laneLock);
        if (tl.isLocked() && scenesDirty.load()) {
            eng.p.scenes = sceneStore;
            eng.p.sceneGain = sceneGains;
            scenesDirty = false;
        }
        if (tl.isLocked() && lanesDirty.load()) {
            for (int i = 0; i < tf::NumLanes; ++i) {
                auto& dst = eng.p.lane(i); const auto& src = lanes[(size_t)i];
                dst.pts.assign(src.pts.begin(), src.pts.begin() + (long)std::min<size_t>(src.pts.size(), dst.pts.capacity()));
                dst.loop = src.loop; dst.loopStart = src.loopStart; dst.loopEnd = src.loopEnd;
                dst.sync = src.sync; dst.freeRun = src.freeRun;
            }
            lanesDirty = false;
        }
    }
    eng.p.editScene = editScene.load();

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
        if (m.isController() && ! m.isAllNotesOff() && ! m.isAllSoundOff()) {
            const int cc = m.getControllerNumber();
            if (const int l = learning.load(); l >= 0 && l < tf::NumMacros) {
                for (auto& c : macroCC) if (c.load() == cc) c.store(-1); // one CC drives one macro
                macroCC[(size_t)l].store(cc); learning.store(-1);
            }
            for (int i = 0; i < tf::NumMacros; ++i)
                if (macroCC[(size_t)i].load() == cc)
                    if (auto* prm = macroParams[(size_t)i]) prm->setValueNotifyingHost((float)m.getControllerValue() / 127.0f);
        }
        if (m.isControllerOfType(1)) eng.setModWheel((float)m.getControllerValue() / 127.0f);
        if (m.isAllNotesOff() || m.isAllSoundOff()) eng.allNotesOff();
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
        c.setProperty("sync", ls[(size_t)i].sync, nullptr);
        c.setProperty("free", ls[(size_t)i].freeRun, nullptr);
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
        l.sync = c.getProperty("sync", false);
        l.freeRun = c.getProperty("free", false);
        ls[(size_t)i] = l;
    }
    setLanes(ls);
}

// ---------------- state ----------------
juce::ValueTree TailformProcessor::stateTree(bool withBlobs)
{
    auto state = apvts.copyState();
    state.removeChild(state.getChildWithName("LANES"), nullptr);
    state.appendChild(lanesToTree(), nullptr);
    state.removeChild(state.getChildWithName("SCENES"), nullptr);
    state.appendChild(scenesToTree(), nullptr);
    state.setProperty("presetName", presetName, nullptr);
    state.setProperty("factoryIndex", factoryIndex, nullptr);
    state.setProperty("uiScale", editorScale.load(), nullptr);
    state.removeChild(state.getChildWithName("TEXSAMPLE"), nullptr);
    state.removeChild(state.getChildWithName("CUSTOMTABLE"), nullptr);
    state.removeChild(state.getChildWithName("CABIR"), nullptr);
    state.removeChild(state.getChildWithName("HITSAMPLE"), nullptr);
    if (!withBlobs) return state;
    if (texSample != nullptr) {
        juce::MemoryOutputStream raw;
        {
            juce::GZIPCompressorOutputStream gz(raw, 9);
            for (float v : texSample->data) gz.writeShort((short)juce::jlimit(-32767, 32767, juce::roundToInt(v * 32767.0f)));
        }
        juce::ValueTree ts("TEXSAMPLE");
        ts.setProperty("name", textureSampleName, nullptr);
        ts.setProperty("rate", texSample->rate, nullptr);
        ts.setProperty("root", texSample->rootNote, nullptr);
        ts.setProperty("length", (int)texSample->data.size(), nullptr);
        ts.setProperty("data", raw.getMemoryBlock().toBase64Encoding(), nullptr);
        state.appendChild(ts, nullptr);
    }
    if (hitSample != nullptr) {
        juce::MemoryOutputStream raw;
        {
            juce::GZIPCompressorOutputStream gz(raw, 9);
            for (float v : hitSample->data) gz.writeShort((short)juce::jlimit(-32767, 32767, juce::roundToInt(v * 32767.0f)));
        }
        juce::ValueTree hs("HITSAMPLE");
        hs.setProperty("name", transientName, nullptr);
        hs.setProperty("rate", hitSample->rate, nullptr);
        hs.setProperty("length", (int)hitSample->data.size(), nullptr);
        hs.setProperty("data", raw.getMemoryBlock().toBase64Encoding(), nullptr);
        state.appendChild(hs, nullptr);
    }
    if (cabIRData != nullptr) {
        juce::MemoryOutputStream raw;
        raw.write(cabIRData->data.data(), cabIRData->data.size() * sizeof(float));
        juce::ValueTree c("CABIR");
        c.setProperty("name", cabIRName, nullptr);
        c.setProperty("rate", cabIRData->rate, nullptr);
        c.setProperty("data", raw.getMemoryBlock().toBase64Encoding(), nullptr);
        state.appendChild(c, nullptr);
    }
    if (customFrames != nullptr && !customFrames->empty()) {
        juce::MemoryOutputStream raw;
        {
            juce::GZIPCompressorOutputStream gz(raw, 9);
            for (auto& f : *customFrames) gz.write(f.data(), f.size() * sizeof(float));
        }
        juce::ValueTree ct("CUSTOMTABLE");
        ct.setProperty("name", customName, nullptr);
        ct.setProperty("frames", (int)customFrames->size(), nullptr);
        ct.setProperty("data", raw.getMemoryBlock().toBase64Encoding(), nullptr);
        state.appendChild(ct, nullptr);
    }
    return state;
}

void TailformProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const juce::ScopedLock sl(stateLock);
    auto tree = stateTree(true);
    juce::String ccs; for (auto& c : macroCC) ccs << c.load() << " ";
    tree.setProperty("macroCC", ccs.trim(), nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary(*xml, destData);
}

void TailformProcessor::applyStateTree(juce::ValueTree tree)
{
    lanesFromTree(tree.getChildWithName("LANES"));
    presetName = tree.getProperty("presetName", "Init").toString();
    factoryIndex = tree.getProperty("factoryIndex", -1);
    const auto scenesTree = tree.getChildWithName("SCENES").createCopy();
    tree.removeChild(tree.getChildWithName("TEXSAMPLE"), nullptr);
    tree.removeChild(tree.getChildWithName("LANES"), nullptr);
    tree.removeChild(tree.getChildWithName("CUSTOMTABLE"), nullptr);
    tree.removeChild(tree.getChildWithName("CABIR"), nullptr);
    tree.removeChild(tree.getChildWithName("HITSAMPLE"), nullptr);
    tree.removeChild(tree.getChildWithName("SCENES"), nullptr);
    apvts.replaceState(tree);
    scenesFromTree(scenesTree); // after the knobs hold the saved edit scene
    ++stateVersion;
}

void TailformProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    const juce::ScopedLock sl(stateLock);
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        auto tree = juce::ValueTree::fromXml(*xml);
        if (!tree.hasType(apvts.state.getType())) return;
        editorScale = juce::jlimit(0.6f, 1.6f, (float)tree.getProperty("uiScale", 1.0f));
        {
            const auto t = juce::StringArray::fromTokens(tree.getProperty("macroCC", "").toString(), " ", "");
            for (int i = 0; i < tf::NumMacros; ++i) macroCC[(size_t)i].store(i < t.size() ? juce::jlimit(-1, 127, t[i].getIntValue()) : -1);
            tree.removeProperty("macroCC", nullptr);
        }
        if (auto ct = tree.getChildWithName("CUSTOMTABLE"); ct.isValid()) {
            juce::MemoryBlock packed;
            if (packed.fromBase64Encoding(ct.getProperty("data").toString())) {
                juce::MemoryInputStream in(packed, false);
                juce::GZIPDecompressorInputStream gz(in);
                juce::MemoryBlock rawData; gz.readIntoMemoryBlock(rawData);
                const int nFrames = ct.getProperty("frames", 0);
                const size_t per = (size_t)tf::WaveTable::N;
                if (nFrames > 0 && rawData.getSize() == (size_t)nFrames * per * sizeof(float)) {
                    std::vector<std::vector<float>> frames((size_t)nFrames, std::vector<float>(per));
                    auto* src = static_cast<const float*>(rawData.getData());
                    for (size_t f = 0; f < (size_t)nFrames; ++f) std::copy(src + f * per, src + (f + 1) * per, frames[f].begin());
                    setCustomFrames(std::move(frames), ct.getProperty("name").toString());
                }
            }
        }
        if (auto ts = tree.getChildWithName("TEXSAMPLE"); ts.isValid()) {
            juce::MemoryBlock packed;
            const int n = ts.getProperty("length", 0);
            if (n > 0 && packed.fromBase64Encoding(ts.getProperty("data").toString())) {
                juce::MemoryInputStream in(packed, false);
                juce::GZIPDecompressorInputStream gz(in);
                auto smp = std::make_shared<tf::TexSample>();
                smp->data.resize((size_t)n);
                for (auto& v : smp->data) v = (float)gz.readShort() / 32767.0f;
                smp->rate = (float)ts.getProperty("rate", 44100.0f);
                smp->rootNote = (float)ts.getProperty("root", 60.0f);
                setTextureSample(smp, ts.getProperty("name").toString());
            }
        }
        if (auto hs = tree.getChildWithName("HITSAMPLE"); hs.isValid()) {
            juce::MemoryBlock packed;
            const int n = hs.getProperty("length", 0);
            if (n > 0 && packed.fromBase64Encoding(hs.getProperty("data").toString())) {
                juce::MemoryInputStream in(packed, false);
                juce::GZIPDecompressorInputStream gz(in);
                auto smp = std::make_shared<tf::TexSample>();
                smp->data.resize((size_t)n);
                for (auto& v : smp->data) v = (float)gz.readShort() / 32767.0f;
                smp->rate = (float)hs.getProperty("rate", 44100.0f);
                setHitSample(smp, hs.getProperty("name").toString());
            }
        }
        if (auto cb = tree.getChildWithName("CABIR"); cb.isValid()) {
            juce::MemoryBlock raw;
            if (raw.fromBase64Encoding(cb.getProperty("data").toString()) && raw.getSize() >= sizeof(float)) {
                auto d = std::make_shared<CabIRData>();
                d->data.resize(raw.getSize() / sizeof(float));
                std::memcpy(d->data.data(), raw.getData(), d->data.size() * sizeof(float));
                d->rate = (double)cb.getProperty("rate", 48000.0);
                setCabIR(d, cb.getProperty("name").toString());
            }
        }
        applyStateTree(tree);
        if (!loadingUserPreset) historyResetPending = true; // a project load starts a fresh history
    }
}

// ---------------- undo / redo ----------------
uint64_t TailformProcessor::fullHash() const
{
    uint64_t h = sceneHash();
    auto mix = [&h](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    mix((uint64_t)(uintptr_t)customTable.get()); mix((uint64_t)(uintptr_t)texSample.get()); mix((uint64_t)(uintptr_t)cabIRData.get()); mix((uint64_t)(uintptr_t)hitSample.get());
    mix((uint64_t)presetName.hashCode64());
    return h;
}

TailformProcessor::Snapshot TailformProcessor::makeSnapshot()
{
    Snapshot s;
    {
        juce::MemoryOutputStream raw(s.packed, false);
        juce::GZIPCompressorOutputStream gz(raw, 6);
        stateTree(false).writeToStream(gz);
    }
    s.table = customTable; s.frames = customFrames; s.tableName = customName;
    s.sample = texSample; s.sampleName = textureSampleName;
    s.cab = cabIRData; s.cabName = cabIRName;
    s.hit = hitSample; s.hitName = transientName;
    return s;
}

void TailformProcessor::applySnapshot(const Snapshot& s)
{
    juce::MemoryInputStream in(s.packed, false);
    juce::GZIPDecompressorInputStream gz(in);
    auto tree = juce::ValueTree::readFromStream(gz);
    if (!tree.isValid()) return;
    if (s.table != customTable) setCustomShared(s.table, s.frames, s.tableName);
    if (s.sample != texSample) setTextureSample(s.sample, s.sampleName);
    if (s.cab != cabIRData) setCabIR(s.cab, s.cabName);
    if (s.hit != hitSample) setHitSample(s.hit, s.hitName);
    applyStateTree(tree);
    baselineHash = pendingHash = fullHash(); pendingTicks = 0; userTouched = false;
}

void TailformProcessor::captureIfChanged(bool userEdit)
{
    const auto h = fullHash();
    if (historyPos >= 0 && h == baselineHash) return;
    if (historyPos < 0 || !userEdit) { // first state, or a change nobody made in the plugin (host automation): just track it
        if (historyPos < 0) { history.clear(); history.push_back(makeSnapshot()); historyPos = 0; }
        else history[(size_t)historyPos] = makeSnapshot();
    } else {
        history.erase(history.begin() + historyPos + 1, history.end());
        history.push_back(makeSnapshot());
        if ((int)history.size() > maxHistory) history.erase(history.begin());
        historyPos = (int)history.size() - 1;
    }
    baselineHash = pendingHash = fullHash(); pendingTicks = 0; // after the snapshot: saving folds the knobs into the edit scene
}

bool TailformProcessor::undo()
{
    captureIfChanged(true); // an edit still settling becomes its own step first
    if (!canUndo()) return false;
    applySnapshot(history[(size_t)--historyPos]);
    return true;
}

bool TailformProcessor::redo()
{
    captureIfChanged(true);
    if (!canRedo()) return false;
    applySnapshot(history[(size_t)++historyPos]);
    return true;
}

// ---------------- presets ----------------
void TailformProcessor::loadFactoryPreset(int index)
{
    if (index < 0 || index >= (int)factoryList.size()) return;
    captureIfChanged(true);
    const auto& fp = factoryList[(size_t)index];
    writeParamsToState(apvts, fp.p);
    LaneSet ls;
    for (int i = 0; i < tf::NumLanes; ++i) ls[(size_t)i] = fp.p.lane(i);
    setLanes(ls);
    // scenes: A is the preset's own sound; unused slots copy the last used scene
    tf::Params tmp = fp.p;
    const int n = std::clamp(fp.p.sceneCount, 1, tf::MaxScenes);
    tmp.scenes[0] = tf::patchFromParams(fp.p);
    for (int i = n; i < tf::MaxScenes; ++i) tmp.scenes[(size_t)i] = tmp.scenes[(size_t)n - 1];
    tmp.editScene = 0;
    if (n > 1) tf::computeSceneGains(tmp, getSampleRate() > 0 ? (float)getSampleRate() : 48000.0f, { customTable.get(), texSample.get(), cabConv.get() });
    else tmp.sceneGain.fill(1.0f);
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        sceneStore = tmp.scenes; sceneGains = tmp.sceneGain;
    }
    editScene = 0; scenesDirty = true; measuredHash = lastHash = 0;
    presetName = fp.name;
    factoryIndex = index;
    ++stateVersion; ++presetLoads;
    if (historyPos >= 0) captureIfChanged(true);
}

void TailformProcessor::initPreset()
{
    if (historyPos >= 0) captureIfChanged(true);
    tf::Params p; // engine defaults
    p.subOct = TailformSettings::initSubOct(); p.bendRange = (float)TailformSettings::initBendRange(); // from the logo menu
    p.drift = tf::Lane{ { 0, 0 } }; p.morph = tf::Lane{ { 0, 0.3f } };
    p.drive = tf::Lane{ { 0, 0.2f } }; p.filterHz = tf::Lane{ { 0, 400 } };
    writeParamsToState(apvts, p);
    LaneSet ls;
    for (int i = 0; i < tf::NumLanes; ++i) ls[(size_t)i] = p.lane(i);
    setLanes(ls);
    setAllScenes(tf::patchFromParams(p));
    editScene = 0;
    presetName = "Init";
    factoryIndex = -1;
    ++stateVersion; ++presetLoads;
    if (historyPos >= 0) captureIfChanged(true);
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
        captureIfChanged(true);
        juce::MemoryBlock mb; copyXmlToBinary(*xml, mb);
        loadingUserPreset = true;
        setStateInformation(mb.getData(), (int)mb.getSize());
        loadingUserPreset = false;
        presetName = file.getFileNameWithoutExtension();
        factoryIndex = -1;
        ++stateVersion; ++presetLoads;
        captureIfChanged(true);
        return true;
    }
    return false;
}

double TailformProcessor::getTailLengthSeconds() const
{
    const double release = apvts.getRawParameterValue(ids::release)->load() * 0.001;
    const double space = apvts.getRawParameterValue(ids::spaceMix)->load() > 0.0f ? apvts.getRawParameterValue(ids::spaceDecay)->load() : 0.0;
    double delay = 0.0;
    if (apvts.getRawParameterValue("delayMix")->load() > 0.0f) { // repeats until they've fallen 60 dB
        const bool synced = apvts.getRawParameterValue("delaySync")->load() > 0.5f;
        const double t = synced ? tf::delaySyncBeats((int)apvts.getRawParameterValue("delayDiv")->load()) * 60.0 / juce::jmax(20.0, lastBpm.load())
                                : apvts.getRawParameterValue("delayTime")->load() * 0.001;
        const double fb = juce::jlimit(0.01, 0.95, (double)apvts.getRawParameterValue("delayFeedback")->load());
        delay = juce::jmin(12.0, t * (1.0 + std::log(1e-3) / std::log(fb)));
    }
    return juce::jmax(0.5, release + space + delay + 0.2);
}

// ---------------- scenes ----------------
int TailformProcessor::getSceneCount() const
{
    return (int)std::lround(apvts.getRawParameterValue(ids::sceneCount)->load()) + 1;
}

tf::ScenePatch TailformProcessor::currentPatch() const
{
    tf::Params tmp; refs.read(tmp);
    return tf::patchFromParams(tmp);
}

void TailformProcessor::setAllScenes(const tf::ScenePatch& p)
{
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        sceneStore.fill(p); sceneGains.fill(1.0f);
    }
    scenesDirty = true;
}

void TailformProcessor::selectEditScene(int index)
{
    index = juce::jlimit(0, tf::MaxScenes - 1, index);
    const int old = editScene.load();
    if (index == old) return;
    tf::ScenePatch next;
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        sceneStore[(size_t)old] = currentPatch(); // keep what the knobs were showing
        next = sceneStore[(size_t)index];
    }
    editScene = index;
    writePatchToState(apvts, next);
    scenesDirty = true;
}

void TailformProcessor::copyScene() { clipboard = currentPatch(); clipboardValid = true; }
void TailformProcessor::pasteScene() { if (clipboardValid) writePatchToState(apvts, clipboard); }

juce::ValueTree TailformProcessor::scenesToTree()
{
    juce::ValueTree t("SCENES");
    const int edit = editScene.load();
    std::array<tf::ScenePatch, tf::MaxScenes> store; std::array<float, tf::MaxScenes> gains;
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        sceneStore[(size_t)edit] = currentPatch();
        store = sceneStore; gains = sceneGains;
    }
    t.setProperty("edit", edit, nullptr);
    juce::StringArray g;
    for (auto v : gains) g.add(juce::String(v, 5));
    t.setProperty("gains", g.joinIntoString(","), nullptr);
    for (int i = 0; i < tf::MaxScenes; ++i) {
        juce::String str;
        for (int f = 0; f < tf::SF_Count; ++f) str << tf::sceneFieldInfo(f).name << ":" << juce::String(store[(size_t)i][f], 5) << ";";
        juce::ValueTree c("S"); c.setProperty("i", i, nullptr); c.setProperty("v", str, nullptr);
        t.appendChild(c, nullptr);
    }
    return t;
}

void TailformProcessor::scenesFromTree(const juce::ValueTree& t)
{
    const auto base = currentPatch();
    if (!t.isValid()) { setAllScenes(base); editScene = 0; return; }
    std::array<tf::ScenePatch, tf::MaxScenes> store; store.fill(base); // fields missing from older saves keep the current values
    for (auto c : t) {
        const int i = c.getProperty("i", -1);
        if (i < 0 || i >= tf::MaxScenes) continue;
        for (auto& pair : juce::StringArray::fromTokens(c.getProperty("v").toString(), ";", "")) {
            const auto name = pair.upToFirstOccurrenceOf(":", false, false);
            for (int f = 0; f < tf::SF_Count; ++f)
                if (name == tf::sceneFieldInfo(f).name) store[(size_t)i][f] = pair.fromFirstOccurrenceOf(":", false, false).getFloatValue();
        }
    }
    std::array<float, tf::MaxScenes> gains; gains.fill(1.0f);
    const auto g = juce::StringArray::fromTokens(t.getProperty("gains").toString(), ",", "");
    for (int i = 0; i < juce::jmin(g.size(), tf::MaxScenes); ++i) gains[(size_t)i] = juce::jlimit(0.25f, 4.0f, g[i].getFloatValue());
    const int edit = juce::jlimit(0, tf::MaxScenes - 1, (int)t.getProperty("edit", 0));
    store[(size_t)edit] = base;
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        sceneStore = store; sceneGains = gains;
    }
    editScene = edit; scenesDirty = true; measuredHash = lastHash = 0;
}

uint64_t TailformProcessor::sceneHash() const
{
    uint64_t h = 1469598103934665603ull;
    auto mix = [&h](float v) { uint32_t b; std::memcpy(&b, &v, 4); h = (h ^ b) * 1099511628211ull; };
    for (auto* prm : getParameters()) mix(prm->getValue());
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        for (auto& sc : sceneStore) for (float v : sc.v) mix(v);
        for (auto& l : lanes) for (auto& pt : l.pts) { mix(pt.t); mix(pt.v); mix(pt.curve); }
    }
    mix((float)editScene.load());
    return h;
}

void TailformProcessor::timerCallback()
{
    ++timerBusy;
    struct Done { std::atomic<int>& b; ~Done() { --b; } } done { timerBusy };
    if (shuttingDown) return;
    const juce::ScopedTryLock tl(stateLock);
    if (!tl.isLocked()) return; // the host is saving or loading right now: try again next tick
    // ---- undo history: a change becomes a step once it has settled and no mouse button is held
    if (historyResetPending.exchange(false)) { history.clear(); historyPos = -1; captureIfChanged(false); }
    else {
        const auto h = fullHash();
        if (h != baselineHash && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) {
            if (h != pendingHash) { pendingHash = h; pendingTicks = 0; }
            else if (++pendingTicks >= 2) { captureIfChanged(userTouched); userTouched = false; }
        }
    }
    if (++tickCount % 4 != 0) return;
    // level matching: re-measure once edits have settled for one tick
    if (getSceneCount() <= 1 || apvts.getRawParameterValue(ids::levelMatch)->load() < 0.5f) return;
    const auto h = sceneHash();
    if (h != lastHash) { lastHash = h; return; }
    if (h == measuredHash) return;
    measuredHash = h;
    tf::Params tmp; refs.read(tmp);
    const auto ls = getLanes();
    for (int i = 0; i < tf::NumLanes; ++i) tmp.lane(i) = ls[(size_t)i];
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        tmp.scenes = sceneStore;
    }
    tmp.editScene = editScene.load();
    tf::computeSceneGains(tmp, getSampleRate() > 0 ? (float)getSampleRate() : 48000.0f, { customTable.get(), texSample.get(), cabConv.get() });
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        sceneGains = tmp.sceneGain;
    }
    scenesDirty = true;
}

// ---------------- resampling ----------------
tf::Params TailformProcessor::snapshotParams()
{
    tf::Params p; refs.read(p);
    const auto ls = getLanes();
    for (int i = 0; i < tf::NumLanes; ++i) p.lane(i) = ls[(size_t)i];
    {
        const juce::SpinLock::ScopedLockType sl(laneLock);
        p.scenes = sceneStore; p.sceneGain = sceneGains;
    }
    p.editScene = editScene.load();
    return p;
}

static void renderEngine(tf::Engine& e, int note, double seconds, float sr, std::vector<float>& L, std::vector<float>& R)
{
    const int n = (int)(seconds * sr), noteLen = (int)((seconds - 0.4) * sr);
    L.assign((size_t)n, 0.0f); R.assign((size_t)n, 0.0f);
    e.noteOn(note, 1.0f);
    for (int pos = 0; pos < n; pos += 256) {
        if (pos <= noteLen && pos + 256 > noteLen) e.noteOff(note);
        e.process(L.data() + pos, R.data() + pos, std::min(256, n - pos));
    }
}

juce::String TailformProcessor::resampleToWavetable()
{
    // render the body as it sounds (grit, filter, texture, amp...) without the parts a single cycle can't hold:
    // the sub (it stays separate), unison detune, pitch movement, and time-based effects
    auto p = snapshotParams();
    p.subLevel = 0; p.transOn = false; p.click = 0; p.monoBelow = 0; p.punchSemis = 0; p.bendRange = 0;
    p.drift = tf::Lane{ { 0, 0 } }; p.analogDrift = 0;
    p.fx.delayMix = 0; p.fx.spaceMix = 0; p.fx.chorusMix = 0;
    for (auto& sc : p.scenes) { sc[tf::SF_Unison] = 1; sc[tf::SF_Detune] = 0; }
    p.unison = 1; p.detuneCents = 0;
    p.sustain = 1; p.release = 0.05f;
    tf::Engine e; giveAssets(e, { customTable.get(), texSample.get(), cabConv.get() });
    e.p = p; e.prepare(48000.0f); e.setTransport(lastBpm.load(), false, 0.0);
    std::vector<float> L, R; renderEngine(e, 36, 2.4, 48000.0f, L, R);
    std::vector<float> mono(L.size());
    for (size_t i = 0; i < L.size(); ++i) mono[i] = 0.5f * (L[i] + R[i]);
    mono.resize((size_t)(2.0 * 48000)); // the held part
    float pk = 0; for (float v : mono) pk = std::max(pk, std::abs(v));
    if (pk < 1e-4f) return "Nothing to resample: the body is silent";
    auto res = tf::importWavetable(std::move(mono), 48000.0, 0, 32);
    if (!res.ok()) return "Resample failed: " + juce::String(res.error);
    captureIfChanged(true);
    static int counter = 0;
    setCustomFrames(std::move(res.frames), "Resampled " + juce::String(++counter));
    setParam(ids::table, (float)tf::Engine::customTableIndex());
    ++stateVersion;
    return "Resampled into the custom table (" + juce::String(res.mode) + ")";
}

juce::File TailformProcessor::renderNoteToWav(int note, double seconds)
{
    auto p = snapshotParams();
    const float sr = getSampleRate() > 0 ? (float)getSampleRate() : 48000.0f;
    tf::Engine e; giveAssets(e, { customTable.get(), texSample.get(), cabConv.get() });
    e.p = p; e.prepare(sr); e.setTransport(lastBpm.load(), false, 0.0);
    e.transient.userSample.store(hitSample.get());
    std::vector<float> L, R; renderEngine(e, note, seconds + std::max(0.0, getTailLengthSeconds() - 0.2), sr, L, R);
    auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Tailform");
    dir.createDirectory();
    auto name = presetName.retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_").trim();
    if (name.isEmpty()) name = "Tailform";
    auto f = dir.getChildFile(name + " " + juce::MidiMessage::getMidiNoteName(note, true, true, 3) + ".wav");
    f.deleteFile();
    juce::AudioBuffer<float> b(2, (int)L.size());
    b.copyFrom(0, 0, L.data(), (int)L.size()); b.copyFrom(1, 0, R.data(), (int)R.size());
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::FileOutputStream>(f);
    if (auto w = wav.createWriterFor(os, juce::AudioFormatWriterOptions{}.withSampleRate(sr).withNumChannels(2).withBitsPerSample(24)))
        w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
    return f;
}

// ---------------- custom wavetables ----------------
// Serum writes the frame size into a 'clm ' chunk: "<!>2048 ..."
static int readClmFrameSize(const juce::File& f)
{
    if (!f.hasFileExtension("wav")) return 0;
    juce::FileInputStream in(f);
    if (!in.openedOk()) return 0;
    char hdr[12];
    if (in.read(hdr, 12) != 12 || std::memcmp(hdr, "RIFF", 4) != 0 || std::memcmp(hdr + 8, "WAVE", 4) != 0) return 0;
    while (!in.isExhausted()) {
        char id[4]; if (in.read(id, 4) != 4) break;
        const auto size = (juce::uint32)in.readInt();
        if (std::memcmp(id, "clm ", 4) == 0) {
            juce::MemoryBlock mb; in.readIntoMemoryBlock(mb, (int)std::min<juce::uint32>(size, 256));
            const auto txt = mb.toString();
            const int at = txt.indexOf("<!>");
            return at >= 0 ? txt.substring(at + 3).getIntValue() : 0;
        }
        if (!in.setPosition(in.getPosition() + size + (size & 1))) break;
    }
    return 0;
}

bool TailformProcessor::importWavetableFile(const juce::File& f, juce::String& message)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(f));
    if (r == nullptr) { message = "Couldn't read " + f.getFileName(); return false; }
    const int len = (int)std::min<juce::int64>(r->lengthInSamples, (juce::int64)(r->sampleRate * 60.0)); // first minute
    if (len <= 0) { message = f.getFileName() + " is empty"; return false; }
    juce::AudioBuffer<float> buf((int)r->numChannels, len);
    r->read(&buf, 0, len, 0, true, true);
    std::vector<float> mono((size_t)len, 0.0f);
    for (int c = 0; c < buf.getNumChannels(); ++c) {
        auto* d = buf.getReadPointer(c);
        for (int i = 0; i < len; ++i) mono[(size_t)i] += d[i] / (float)buf.getNumChannels();
    }
    auto res = tf::importWavetable(std::move(mono), r->sampleRate, readClmFrameSize(f));
    if (!res.ok()) { message = f.getFileName() + ": " + juce::String(res.error); return false; }
    captureIfChanged(true);
    setCustomFrames(std::move(res.frames), f.getFileNameWithoutExtension());
    if (auto* prm = apvts.getParameter(ids::table))
        prm->setValueNotifyingHost(prm->convertTo0to1((float)tf::Engine::customTableIndex()));
    message = f.getFileName() + "  -  " + juce::String(res.mode);
    ++stateVersion;
    return true;
}

void TailformProcessor::setCustomFrames(std::vector<std::vector<float>> frames, const juce::String& name)
{
    auto wt = std::make_shared<tf::WaveTable>();
    tf::buildTableFromFrames(*wt, frames);
    setCustomShared(wt, std::make_shared<const std::vector<std::vector<float>>>(std::move(frames)), name);
}

void TailformProcessor::setCustomShared(std::shared_ptr<tf::WaveTable> wt, std::shared_ptr<const std::vector<std::vector<float>>> frames, const juce::String& name)
{
    customFrames = std::move(frames);
    customName = name;
    if (customTable) retiredTables.push_back(customTable);
    while (retiredTables.size() > 4) retiredTables.erase(retiredTables.begin()); // long unused by the audio thread
    customTable = wt;
    eng.customTable.store(wt.get(), std::memory_order_release);
    eng.texture.customTable.store(wt.get(), std::memory_order_release);
}

// ---------------- custom cabinet IR ----------------
void TailformProcessor::setCabIR(std::shared_ptr<const CabIRData> d, const juce::String& name)
{
    cabIRData = std::move(d);
    cabIRName = cabIRData ? name : juce::String();
    std::shared_ptr<tf::ConvIR> conv;
    if (cabIRData) {
        // resample to the running rate (linear is fine for a speaker's response), normalise like the built-in cabinets
        const double sr = getSampleRate() > 0 ? getSampleRate() : 48000.0, ratio = cabIRData->rate / sr;
        const int n = std::min(tf::ConvMaxTaps, (int)((double)cabIRData->data.size() / ratio));
        std::vector<float> ir((size_t)std::max(n, 1));
        for (int i = 0; i < n; ++i) {
            const double x = (double)i * ratio; const int i0 = (int)x; const float fr = (float)(x - i0);
            const float a = cabIRData->data[(size_t)std::min(i0, (int)cabIRData->data.size() - 1)];
            const float b = cabIRData->data[(size_t)std::min(i0 + 1, (int)cabIRData->data.size() - 1)];
            ir[(size_t)i] = a + (b - a) * fr;
        }
        const int fade = std::min(n / 4, 256); // fade out the cut
        for (int i = 0; i < fade; ++i) ir[(size_t)(n - 1 - i)] *= (float)i / (float)fade;
        tf::normaliseCabIR(ir, (float)sr);
        conv = tf::ConvIR::make(ir);
    }
    if (cabConv) retiredConvs.push_back(cabConv);
    while (retiredConvs.size() > 4) retiredConvs.erase(retiredConvs.begin()); // long unused by the audio thread
    cabConv = conv;
    eng.ampUnit->customIR.store(cabConv.get(), std::memory_order_release);
}

bool TailformProcessor::loadCabIR(const juce::File& f, juce::String& message)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(f));
    if (r == nullptr) { message = "Couldn't read " + f.getFileName(); return false; }
    const int len = (int)std::min<juce::int64>(r->lengthInSamples, (juce::int64)(r->sampleRate * 0.25)); // a cabinet: 250 ms is plenty
    if (len < 16) { message = f.getFileName() + " is too short"; return false; }
    juce::AudioBuffer<float> buf((int)r->numChannels, len);
    r->read(&buf, 0, len, 0, true, true);
    auto d = std::make_shared<CabIRData>();
    d->data.assign((size_t)len, 0.0f);
    for (int c = 0; c < buf.getNumChannels(); ++c)
        for (int i = 0; i < len; ++i) d->data[(size_t)i] += buf.getSample(c, i) / (float)buf.getNumChannels();
    float pk = 0; for (float v : d->data) pk = std::max(pk, std::abs(v));
    if (pk < 1e-6f) { message = f.getFileName() + " is silent"; return false; }
    d->rate = r->sampleRate;
    captureIfChanged(true);
    setCabIR(d, f.getFileNameWithoutExtension());
    setParam("cabType", (float)(int)tf::CabType::Custom);
    if (auto* on = apvts.getParameter("onAmp")) on->setValueNotifyingHost(1.0f);
    message = f.getFileName();
    ++stateVersion;
    return true;
}

// ---------------- transient layer ----------------
void TailformProcessor::setHitSample(std::shared_ptr<tf::TexSample> smp, const juce::String& name)
{
    if (hitSample) retiredSamples.push_back(hitSample);
    while (retiredSamples.size() > 6) retiredSamples.erase(retiredSamples.begin()); // long unused by the audio thread
    hitSample = std::move(smp);
    transientName = hitSample ? name : juce::String();
    eng.transient.userSample.store(hitSample.get(), std::memory_order_release);
}

bool TailformProcessor::loadTransientSample(const juce::File& f, juce::String& message)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(f));
    if (r == nullptr) { message = "Couldn't read " + f.getFileName(); return false; }
    const int len = (int)std::min<juce::int64>(r->lengthInSamples, (juce::int64)(r->sampleRate * 2.0)); // a one-shot: 2 s max
    if (len < 16) { message = f.getFileName() + " is too short"; return false; }
    juce::AudioBuffer<float> buf((int)r->numChannels, len);
    r->read(&buf, 0, len, 0, true, true);
    auto smp = std::make_shared<tf::TexSample>();
    smp->data.assign((size_t)len, 0.0f);
    for (int c = 0; c < buf.getNumChannels(); ++c)
        for (int i = 0; i < len; ++i) smp->data[(size_t)i] += buf.getSample(c, i) / (float)buf.getNumChannels();
    float pk = 0; for (float v : smp->data) pk = std::max(pk, std::abs(v));
    if (pk < 1e-5f) { message = f.getFileName() + " is silent"; return false; }
    for (auto& v : smp->data) v *= 0.9f / pk;
    smp->rate = (float)r->sampleRate;
    captureIfChanged(true);
    setHitSample(smp, f.getFileNameWithoutExtension());
    setParam("transType", (float)tf::NumBuiltinTransients);
    setParam("transOn", 1.0f);
    message = f.getFileName();
    ++stateVersion;
    return true;
}

// ---------------- texture layer ----------------
void TailformProcessor::setParam(const juce::String& id, float value)
{
    if (auto* prm = apvts.getParameter(id)) prm->setValueNotifyingHost(prm->convertTo0to1(value));
}

void TailformProcessor::setTextureSample(std::shared_ptr<tf::TexSample> s, const juce::String& name)
{
    if (texSample) retiredSamples.push_back(texSample);
    while (retiredSamples.size() > 4) retiredSamples.erase(retiredSamples.begin()); // long unused by the audio thread
    texSample = std::move(s);
    textureSampleName = name;
    eng.texture.sample.store(texSample.get(), std::memory_order_release);
}

bool TailformProcessor::loadTextureSample(const juce::File& f, juce::String& message)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(f));
    if (r == nullptr) { message = "Couldn't read " + f.getFileName(); return false; }
    const int len = (int)std::min<juce::int64>(r->lengthInSamples, (juce::int64)(r->sampleRate * 10.0)); // first 10 s
    if (len < 256) { message = f.getFileName() + " is too short"; return false; }
    juce::AudioBuffer<float> buf((int)r->numChannels, len);
    r->read(&buf, 0, len, 0, true, true);
    auto smp = std::make_shared<tf::TexSample>();
    smp->data.assign((size_t)len, 0.0f);
    for (int c = 0; c < buf.getNumChannels(); ++c) {
        auto* d = buf.getReadPointer(c);
        for (int i = 0; i < len; ++i) smp->data[(size_t)i] += d[i] / (float)buf.getNumChannels();
    }
    float peak = 0; for (float v : smp->data) peak = std::max(peak, std::abs(v));
    if (peak < 1e-5f) { message = f.getFileName() + " is silent"; return false; }
    for (auto& v : smp->data) v /= peak;
    smp->rate = (float)r->sampleRate;
    const double hz = tf::detectPitchHz(smp->data, r->sampleRate);
    smp->rootNote = hz > 0 ? (float)(69.0 + 12.0 * std::log2(hz / 440.0)) : 60.0f;
    captureIfChanged(true);
    setTextureSample(smp, f.getFileNameWithoutExtension());
    setParam(ids::texSource, (float)(int)tf::TexSource::Sample);
    message = f.getFileName() + (hz > 0 ? "  -  pitched, " + juce::MidiMessage::getMidiNoteName(juce::roundToInt(smp->rootNote), true, true, 3)
                                        : juce::String("  -  unpitched"));
    ++stateVersion;
    return true;
}

// set the texture level so it sits a given amount under the body, by rendering both (not by formula)
void TailformProcessor::setTextureLevelByEar(float belowBodyDb)
{
    tf::Params p; refs.read(p);
    const auto ls = getLanes();
    for (int i = 0; i < tf::NumLanes; ++i) p.lane(i) = ls[(size_t)i];
    const float sr = getSampleRate() > 0 ? (float)getSampleRate() : 48000.0f;
    tf::Params bodyOnly = p; bodyOnly.tex.source = tf::TexSource::Off;
    tf::Params texOnly = p; texOnly.toneLevel = 0; texOnly.tex.level = 0.5f;
    const tf::EngineAssets assets { customTable.get(), texSample.get(), cabConv.get() };
    // long renders: grains and ringing resonators are bursty, a short window misjudges them by several dB
    // measured with the effects and saturation as set: the body and the texture go through them differently
    // (saturation squeezes the louder body more, the room adds more to a sparse texture), and that is what is heard
    const float body = tf::measureVoiceRms(bodyOnly, sr, assets, 2.0f, true), tex = tf::measureVoiceRms(texOnly, sr, assets, 2.0f, true);
    if (tex < 1e-6f) return;
    const float target = (body > 1e-6f ? body : 0.2f) * juce::Decibels::decibelsToGain(-belowBodyDb);
    float level = juce::jlimit(0.03f, 1.0f, 0.5f * target / tex);
    // the texture isn't quite linear in its level (fold, resonators): check once and correct
    texOnly.tex.level = level;
    const float got = tf::measureVoiceRms(texOnly, sr, assets, 2.0f, true);
    if (got > 1e-6f) level = juce::jlimit(0.03f, 1.0f, level * target / got);
    setParam(ids::texLevel, level);
}

void TailformProcessor::randomizeTexture()
{
    captureIfChanged(true);
    auto& R = random;
    auto pick = [&R](std::initializer_list<float> v) { return *(v.begin() + R.nextInt((int)v.size())); };
    const bool sample = texSample != nullptr && R.nextFloat() < 0.5f;
    setParam(ids::texSource, sample ? 6.0f : pick({ 4, 5, 5, 3, 2 })); // noise, wavetable (x2), saw, square
    { int t = R.nextInt(tf::TableBank::get().size()); if (t >= tf::TableBank::CustomIndex) ++t; setParam(ids::texTable, (float)t); }
    const bool fixed = R.nextFloat() < 0.3f;
    setParam(ids::texPitch, fixed ? 1.0f : 0.0f);
    setParam(ids::texRoot, (float)(33 + R.nextInt(25)));
    setParam(ids::texSemi, pick({ 0, 0, 12, 7, -12, 19, 24 }));
    setParam(ids::texMorph, R.nextFloat() * 1.2f - 0.6f);
    setParam(ids::texShift, R.nextFloat() < 0.5f ? 0.0f : (R.nextFloat() * 2 - 1) * (20.0f + 260.0f * R.nextFloat()));
    setParam(ids::texRing, R.nextFloat() < 0.4f ? 0.2f + 0.6f * R.nextFloat() : 0.0f);
    setParam(ids::texRingRatio, pick({ 1.41f, 2.76f, 1.73f, 3.3f, 0.71f, 5.4f }));
    setParam(ids::texReso, R.nextFloat() < 0.75f ? pick({ 4, 4, 3, 2, 1 }) : 0.0f);
    setParam(ids::texResoMix, 0.3f + 0.6f * R.nextFloat());
    setParam(ids::texResoDecay, 0.2f + 0.7f * R.nextFloat());
    setParam(ids::texFold, R.nextFloat() < 0.5f ? 0.5f * R.nextFloat() : 0.0f);
    setParam(ids::texCrush, R.nextFloat() < 0.3f ? 0.15f + 0.4f * R.nextFloat() : 0.0f);
    setParam(ids::texChop, R.nextFloat() < 0.2f ? 0.2f + 0.3f * R.nextFloat() : 0.0f); // mostly smooth, unlike ShiverMill
    setParam(ids::texChopSmooth, 0.5f + 0.5f * R.nextFloat());
    setParam(ids::texEnv, R.nextFloat() < 0.4f ? 1.0f : 0.0f);
    setParam(ids::texDecay, 80.0f + 900.0f * R.nextFloat());
    setParam(ids::texWidth, 0.5f + 0.5f * R.nextFloat());
    setParam(ids::texFxSend, 0.3f + 0.7f * R.nextFloat());
    setParam(ids::texGrainSize, 30.0f + 170.0f * R.nextFloat());
    setParam(ids::texGrainDensity, 15.0f + 50.0f * R.nextFloat());
    setParam(ids::texGrainJitter, R.nextFloat());
    setTextureLevelByEar(4.0f + 6.0f * R.nextFloat());
}

void TailformProcessor::nudgeTexture()
{
    captureIfChanged(true);
    for (auto& id : textureParamIds()) {
        auto* prm = apvts.getParameter(id);
        if (dynamic_cast<juce::AudioParameterChoice*>(prm) != nullptr || id == ids::texRoot || id == ids::texSemi) continue;
        if (id == ids::texLevel) continue;
        prm->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, prm->getValue() + (random.nextFloat() * 2 - 1) * 0.08f));
    }
}

// VARY: a close relative of the current sound. Only tone controls move (shape, filter, grit, width, the layers'
// colour); pitch, sub, envelope, glide and tempo stay put, so it still plays the same part. The loudness is measured
// before and after by rendering, and the output level corrects any change, so A/B-ing variations is fair.
tf::Params TailformProcessor::currentParams()
{
    tf::Params q; refs.read(q); const auto ls = getLanes(); for (int i = 0; i < tf::NumLanes; ++i) q.lane(i) = ls[(size_t)i]; return q;
}

void TailformProcessor::varySound(float amount)
{
    captureIfChanged(true);
    const float sr = getSampleRate() > 0 ? (float)getSampleRate() : 48000.0f;
    auto current = [this] { return currentParams(); };
    const tf::EngineAssets assets { customTable.get(), texSample.get(), cabConv.get() };
    const float before = tf::measureVoiceRms(current(), sr, assets, 1.0f, true);
    // step size in the knob's own 0..1 travel
    static const std::pair<const char*, float> steps[] = {
        { "morphOffset", 0.06f }, { "filterOffset", 0.05f }, { "filterQ", 0.05f }, { "driveAmount", 0.06f }, { "bite", 0.06f },
        { "gritTone", 0.08f }, { "gritMix", 0.06f }, { "grit2Drive", 0.06f }, { "detune", 0.06f }, { "width", 0.06f },
        { "oscBLevel", 0.06f }, { "oscBMorph", 0.08f }, { "texMorph", 0.06f }, { "texShift", 0.04f }, { "analogAmount", 0.06f },
        { "chorusMix", 0.06f }, { "phaserMix", 0.06f }, { "combFb", 0.04f }, { "warpA", 0.05f } };
    for (auto& [id, st] : steps) {
        auto* prm = apvts.getParameter(id);
        if (prm == nullptr || dynamic_cast<juce::AudioParameterChoice*>(prm) != nullptr) continue;
        const float v = prm->getValue();
        static const juce::StringArray keepOff { "oscBLevel", "chorusMix", "phaserMix", "gritMix", "warpA", "texShift", "grit2Drive", "driveAmount", "combFb", "bite" };
        if (keepOff.contains(id) && std::abs(prm->convertFrom0to1(v)) < 1e-3f) continue; // something that's off stays off
        prm->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v + (random.nextFloat() * 2.0f - 1.0f) * st * amount));
    }
    const float after = tf::measureVoiceRms(current(), sr, assets, 1.0f, true);
    if (before > 1e-6f && after > 1e-6f)
        if (auto* og = apvts.getParameter(ids::outGain)) {
            const float db = og->convertFrom0to1(og->getValue()) + juce::Decibels::gainToDecibels(before / after);
            og->setValueNotifyingHost(og->convertTo0to1(juce::jlimit(-24.0f, 6.0f, db)));
        }
}

juce::String TailformProcessor::generateTexture()
{
    if (texSample == nullptr) { randomizeTexture(); return "No sample loaded: randomised instead"; }
    captureIfChanged(true);
    float flat = 0, centroid = 1000;
    tf::spectralCharacter(texSample->data, texSample->rate, flat, centroid);
    const double hz = tf::detectPitchHz(texSample->data, texSample->rate);
    const bool pitched = hz > 0, noisy = flat > 0.25f, bright = centroid > 2500;
    auto& R = random;
    setParam(ids::texSource, (float)(int)tf::TexSource::Sample);
    setParam(ids::texPitch, pitched ? 0.0f : 1.0f);              // pitched: play it in key with the bass
    setParam(ids::texRoot, (float)(40 + R.nextInt(10)));         // unpitched: resonate at a fixed low root
    setParam(ids::texSemi, pitched ? (R.nextFloat() < 0.5f ? 12.0f : 0.0f) : 0.0f);
    setParam(ids::texGrainSize, noisy ? 30.0f + 40.0f * R.nextFloat() : 90.0f + 120.0f * R.nextFloat());
    setParam(ids::texGrainDensity, noisy ? 40.0f + 30.0f * R.nextFloat() : 18.0f + 15.0f * R.nextFloat());
    setParam(ids::texGrainJitter, noisy ? 0.6f : 0.25f);
    setParam(ids::texMorph, R.nextFloat() * 0.6f - 0.3f);
    if (noisy) { // noise gets tuned: metal or minor resonators, a little shift and fold
        setParam(ids::texReso, R.nextFloat() < 0.65f ? (float)(int)tf::ResoMode::Metal : (float)(int)tf::ResoMode::Minor);
        setParam(ids::texResoMix, 0.6f + 0.3f * R.nextFloat()); setParam(ids::texResoDecay, 0.45f + 0.35f * R.nextFloat());
        setParam(ids::texShift, (R.nextFloat() < 0.5f ? -1.0f : 1.0f) * (25.0f + 70.0f * R.nextFloat()));
        setParam(ids::texFold, 0.1f + 0.2f * R.nextFloat()); setParam(ids::texRing, 0.0f);
    } else {     // tonal material gets inharmonic colour instead
        setParam(ids::texReso, R.nextFloat() < 0.5f ? (float)(int)tf::ResoMode::Fifths : (float)(int)tf::ResoMode::Octaves);
        setParam(ids::texResoMix, 0.25f + 0.25f * R.nextFloat()); setParam(ids::texResoDecay, 0.3f + 0.3f * R.nextFloat());
        setParam(ids::texRing, 0.25f + 0.35f * R.nextFloat()); setParam(ids::texRingRatio, R.nextFloat() < 0.5f ? 1.41f : 2.76f);
        setParam(ids::texShift, 0.0f); setParam(ids::texFold, 0.2f * R.nextFloat());
    }
    setParam(ids::texCrush, 0.0f); setParam(ids::texChop, 0.0f);
    setParam(ids::texFxSend, bright ? 0.35f : 0.8f);              // keep very bright material out of the grit
    setParam(ids::texWidth, 0.7f + 0.3f * R.nextFloat());
    setParam(ids::texEnv, 0.0f);
    setTextureLevelByEar(6.0f);
    return juce::String(pitched ? "pitched" : "unpitched") + (noisy ? ", noisy" : ", tonal") + (bright ? ", bright" : ", dark");
}



juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TailformProcessor(); }
