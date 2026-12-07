#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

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

    double bpm = 120.0, ppq = 0.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    eng.setTransport(bpm, playing, ppq);
    lastBpm.store(bpm);

    if (lanesDirty.load()) {
        juce::SpinLock::ScopedTryLockType tl(laneLock);
        if (tl.isLocked()) {
            for (int i = 0; i < tf::NumLanes; ++i) {
                auto& dst = eng.p.lane(i); const auto& src = lanes[(size_t)i];
                dst.pts.assign(src.pts.begin(), src.pts.begin() + (long)std::min<size_t>(src.pts.size(), dst.pts.capacity()));
                dst.loop = src.loop; dst.loopStart = src.loopStart; dst.loopEnd = src.loopEnd;
                dst.sync = src.sync; dst.freeRun = src.freeRun;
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
void TailformProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild(state.getChildWithName("LANES"), nullptr);
    state.appendChild(lanesToTree(), nullptr);
    state.setProperty("presetName", presetName, nullptr);
    state.removeChild(state.getChildWithName("CUSTOMTABLE"), nullptr);
    if (!customFrames.empty()) {
        juce::MemoryOutputStream raw;
        {
            juce::GZIPCompressorOutputStream gz(raw, 9);
            for (auto& f : customFrames) gz.write(f.data(), f.size() * sizeof(float));
        }
        juce::ValueTree ct("CUSTOMTABLE");
        ct.setProperty("name", customName, nullptr);
        ct.setProperty("frames", (int)customFrames.size(), nullptr);
        ct.setProperty("data", raw.getMemoryBlock().toBase64Encoding(), nullptr);
        state.appendChild(ct, nullptr);
    }
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, destData);
}

void TailformProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        auto tree = juce::ValueTree::fromXml(*xml);
        if (!tree.hasType(apvts.state.getType())) return;
        lanesFromTree(tree.getChildWithName("LANES"));
        presetName = tree.getProperty("presetName", "Init").toString();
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
        tree.removeChild(tree.getChildWithName("LANES"), nullptr);
        tree.removeChild(tree.getChildWithName("CUSTOMTABLE"), nullptr);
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
            juce::MemoryBlock mb; in.readIntoMemoryBlock(mb, (juce::ssize_t)std::min<juce::uint32>(size, 256));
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
    customFrames = std::move(frames);
    customName = name;
    if (customTable) retiredTables.push_back(customTable);
    while (retiredTables.size() > 4) retiredTables.erase(retiredTables.begin()); // long unused by the audio thread
    customTable = wt;
    eng.customTable.store(wt.get(), std::memory_order_release);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TailformProcessor(); }
