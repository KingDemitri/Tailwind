// Headless test: drives the real processor + editor without a DAW.
#include "../source/PluginProcessor.h"
#include "../source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <chrono>
#if JUCE_LINUX
 #include <dlfcn.h>
// Headless X servers have no window manager, so some WM atoms JUCE expects don't exist yet.
// Create them up front (test-only) so opening a real window works under Xvfb.
static void createWindowManagerAtoms()
{
    void* x = dlopen("libX11.so.6", RTLD_NOW);
    if (x == nullptr) return;
    using OpenFn = void* (*)(const char*);
    using InternFn = unsigned long (*)(void*, const char*, int);
    using CloseFn = int (*)(void*);
    auto open = (OpenFn)dlsym(x, "XOpenDisplay");
    auto intern = (InternFn)dlsym(x, "XInternAtom");
    auto close = (CloseFn)dlsym(x, "XCloseDisplay");
    if (!open || !intern || !close) return;
    if (void* d = open(nullptr)) {
        for (auto* n : { "WM_PROTOCOLS", "WM_TAKE_FOCUS", "WM_DELETE_WINDOW", "_NET_WM_PING", "WM_CHANGE_STATE", "WM_STATE",
                         "_NET_WM_WINDOW_TYPE", "_NET_WM_STATE", "_NET_WM_STATE_HIDDEN", "_NET_WM_STATE_MAXIMIZED_HORZ",
                         "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_FULLSCREEN", "_NET_WM_MOVERESIZE", "_NET_FRAME_EXTENTS",
                         "_NET_WORKAREA", "_MOTIF_WM_HINTS", "_WIN_HINTS" })
            intern(d, n, 0);
        (void)close; // keep this connection open: Xvfb resets (dropping the atoms) when its last client disconnects
    }
}
#else
static void createWindowManagerAtoms() {}
#endif
#include <cstdio>

using namespace juce;

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); ++failures; } } while (0)

struct Ev { double t; int note; float vel; }; // vel 0 = off

static AudioBuffer<float> run(TailformProcessor& p, const std::vector<Ev>& evs, double seconds, int block, double& cpuSec)
{
    const double sr = 48000;
    const int total = (int)(seconds * sr);
    AudioBuffer<float> out(2, total), buf(2, block);
    cpuSec = 0;
    for (int pos = 0; pos < total; pos += block) {
        const int n = std::min(block, total - pos);
        buf.setSize(2, n, false, false, true);
        MidiBuffer midi;
        for (auto& e : evs) {
            const int s = (int)(e.t * sr);
            if (s >= pos && s < pos + n)
                midi.addEvent(e.vel > 0 ? MidiMessage::noteOn(1, e.note, e.vel) : MidiMessage::noteOff(1, e.note), s - pos);
        }
        const auto t0 = std::chrono::high_resolution_clock::now();
        p.processBlock(buf, midi);
        cpuSec += std::chrono::duration<double>(std::chrono::high_resolution_clock::now() - t0).count();
        for (int c = 0; c < 2; ++c) out.copyFrom(c, pos, buf, c, 0, n);
    }
    return out;
}

static void writeWav(const File& f, const AudioBuffer<float>& b)
{
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> w(wav.createWriterFor(new FileOutputStream(f), 48000, 2, 24, {}, 0));
    if (w) w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
}

int main(int argc, char** argv)
{
    createWindowManagerAtoms();
    ScopedJuceInitialiser_GUI init;
    const File outDir(argc > 1 ? String(argv[1]) : File::getCurrentWorkingDirectory().getFullPathName());

    TailformProcessor p;
    p.prepareToPlay(48000, 512);

    // 1) every factory preset: render held notes + a slide, check output sanity and CPU
    const std::vector<Ev> seq = { {0.0, 26, 0.9f}, {2.5, 31, 1.0f}, {2.6, 26, 0}, {3.6, 31, 0}, {4.0, 24, 0.7f}, {5.0, 24, 0} };
    double totalCpu = 0, totalAudio = 0;
    for (int i = 0; i < (int)p.factory().size(); ++i) {
        p.loadFactoryPreset(i);
        double cpu = 0;
        // odd block size on purpose (hosts do this)
        auto out = run(p, seq, 6.0, 437, cpu);
        totalCpu += cpu; totalAudio += 6.0;
        float pk = 0; bool finite = true;
        for (int c = 0; c < 2; ++c) {
            auto* d = out.getReadPointer(c);
            for (int s = 0; s < out.getNumSamples(); ++s) { if (!std::isfinite(d[s])) finite = false; pk = std::max(pk, std::abs(d[s])); }
        }
        // tail must decay to silence after release
        float tail = 0; for (int s = out.getNumSamples() - 4800; s < out.getNumSamples(); ++s) tail = std::max(tail, std::abs(out.getSample(0, s)));
        std::printf("%-20s peak %.2f  tail %.5f  cpu %.1f%%\n", p.factory()[(size_t)i].name.c_str(), pk, tail, 100.0 * cpu / 6.0);
        CHECK(finite, "non-finite output");
        CHECK(pk > 0.1f && pk <= 1.0f, "peak out of range");
        CHECK(tail < 1e-3f, "note did not release");
        if (i == 0) writeWav(outDir.getChildFile("plugin_breathing_tail.wav"), out);
    }
    std::printf("average CPU (one core): %.2f%% of real time\n", 100.0 * totalCpu / totalAudio);

    // 2) state round trip (lanes + params)
    p.loadFactoryPreset(3);
    auto lanes = p.getLanes();
    lanes[tf::LaneMorph].pts.push_back({ 3.9f, 0.77f, 1.5f });
    p.setLanes(lanes);
    p.apvts.getParameter(ids::detune)->setValueNotifyingHost(0.5f);
    MemoryBlock mb; p.getStateInformation(mb);
    TailformProcessor q; q.setStateInformation(mb.getData(), (int)mb.getSize());
    auto ql = q.getLanes();
    CHECK(ql[tf::LaneMorph].pts.size() == lanes[tf::LaneMorph].pts.size(), "lane points lost in state");
    CHECK(std::abs(ql[tf::LaneMorph].pts.back().v - 0.77f) < 1e-3f, "lane value lost in state");
    CHECK(ql[tf::LaneMorph].loop == lanes[tf::LaneMorph].loop, "loop flag lost");
    CHECK(std::abs(q.apvts.getParameter(ids::detune)->getValue() - 0.5f) < 1e-3f, "param lost in state");
    CHECK(q.presetName == p.presetName, "preset name lost");

    // 3) user preset save / load
    auto pf = outDir.getChildFile("test.tfpreset");
    CHECK(p.saveUserPreset(pf), "save preset failed");
    q.initPreset();
    CHECK(q.loadUserPreset(pf), "load preset failed");
    CHECK(q.getLanes()[tf::LaneMorph].pts.size() == lanes[tf::LaneMorph].pts.size(), "preset lanes lost");
    pf.deleteFile();

    std::printf("state + preset tests done\n");

    // 6) wavetable import: every kind of file
    {
        auto writeWavF32 = [](const File& f, const std::vector<float>& x, int sr, int clm) {
            f.deleteFile();
            FileOutputStream os(f);
            MemoryOutputStream body;
            body.write("WAVE", 4);
            body.write("fmt ", 4); body.writeInt(16); body.writeShort(3); body.writeShort(1); body.writeInt(sr); body.writeInt(sr * 4); body.writeShort(4); body.writeShort(32);
            if (clm > 0) { String c = "<!>" + String(clm) + " 01000000 wavetable (www.xferrecords.com)"; if (c.length() % 2) c += " ";
                           body.write("clm ", 4); body.writeInt(c.length()); body.write(c.toRawUTF8(), (size_t)c.length()); }
            body.write("data", 4); body.writeInt((int)(x.size() * 4)); body.write(x.data(), x.size() * 4);
            os.write("RIFF", 4); os.writeInt((int)body.getDataSize()); os.write(body.getData(), body.getDataSize());
        };
        Random rng(7);
        auto check = [&](const char* label, const File& f, const char* expectMode, int expectFrames) {
            String msg;
            TailformProcessor ip; ip.prepareToPlay(48000, 512);
            const bool ok = ip.importWavetableFile(f, msg);
            std::printf("  import %-26s -> %s\n", label, msg.toRawUTF8());
            CHECK(ok, "import failed");
            CHECK(msg.contains(expectMode), "unexpected import mode");
            if (expectFrames > 0) CHECK(msg.contains(String(expectFrames) + " frames"), "unexpected frame count");
            CHECK((int)ip.apvts.getRawParameterValue(ids::table)->load() == tf::Engine::customTableIndex(), "custom table not selected");
            double c; auto out = run(ip, { {0.0, 36, 1.0f}, {1.0, 36, 0} }, 1.5, 512, c);
            float pk = 0; bool fin = true;
            for (int s = 0; s < out.getNumSamples(); ++s) { const float v = out.getSample(0, s); fin &= std::isfinite(v); pk = std::max(pk, std::abs(v)); }
            CHECK(fin && pk > 0.05f, "custom table renders badly");
            // survives save / reload
            MemoryBlock st; ip.getStateInformation(st);
            TailformProcessor rp; rp.setStateInformation(st.getData(), (int)st.getSize());
            CHECK(rp.customName == ip.customName && rp.customTableForUI() != nullptr, "custom table lost in state");
            return ip.customName;
        };
        const int sr = 44100;
        { std::vector<float> x; for (int fr = 0; fr < 8; ++fr) for (int i = 0; i < 2048; ++i) { float v = 0; for (int h = 1; h <= 1 + fr * 4; ++h) v += std::sin(2 * MathConstants<float>::pi * h * i / 2048.0f) / h; x.push_back(v * 0.5f); }
          auto f = outDir.getChildFile("wt_clm.wav"); writeWavF32(f, x, sr, 2048); check("Serum wavetable (clm)", f, "wavetable", 8); f.deleteFile(); }
        { std::vector<float> x; for (int fr = 0; fr < 16; ++fr) for (int i = 0; i < 2048; ++i) x.push_back(std::tanh((1 + fr) * std::sin(2 * MathConstants<float>::pi * i / 2048.0f)) * 0.7f);
          auto f = outDir.getChildFile("wt_noclm.wav"); writeWavF32(f, x, sr, 0); check("2048-frame table, no clm", f, "wavetable", 16); f.deleteFile(); }
        { std::vector<float> x(600); for (int i = 0; i < 600; ++i) x[(size_t)i] = i < 200 ? 0.8f : -0.4f;
          auto f = outDir.getChildFile("single.wav"); writeWavF32(f, x, sr, 0); check("single cycle", f, "single cycle", 0); f.deleteFile(); }
        { // 808-ish: 55 Hz with a pitch drop at the start and some harmonics
          std::vector<float> x((size_t)(sr * 3)); double ph = 0;
          for (size_t i = 0; i < x.size(); ++i) { const double t = (double)i / sr; const double hz = 55.0 * std::pow(2.0, 1.0 * std::exp(-t / 0.04)); ph += hz / sr;
            x[i] = (float)(0.8 * std::exp(-t / 2.5) * (std::sin(2 * M_PI * ph) + 0.3 * std::sin(4 * M_PI * ph) + 0.15 * std::sin(6 * M_PI * ph))); }
          auto f = outDir.getChildFile("eight_oh_eight.wav"); writeWavF32(f, x, sr, 0); check("pitched 808 sample", f, "pitched (55 Hz)", 0); f.deleteFile(); }
        { std::vector<float> x((size_t)(sr * 2)); float lp = 0; for (auto& v : x) { lp += 0.2f * (rng.nextFloat() * 2 - 1 - lp); v = lp; }
          auto f = outDir.getChildFile("noise.wav"); writeWavF32(f, x, sr, 0); check("noise", f, "unpitched", 0); f.deleteFile(); }
        { // a plain sample whose length happens to be a multiple of 2048 must not be mistaken for a wavetable
          std::vector<float> x(2048 * 32); for (auto& v : x) v = rng.nextFloat() * 2 - 1;
          auto f = outDir.getChildFile("trap.wav"); writeWavF32(f, x, sr, 0); check("noise, 32x2048 long", f, "unpitched", 0); f.deleteFile(); }
        { String msg; TailformProcessor ip; auto f = outDir.getChildFile("junk.wav"); f.replaceWithText("not audio");
          CHECK(!ip.importWavetableFile(f, msg), "junk file should fail"); std::printf("  import junk file -> %s\n", msg.toRawUTF8()); f.deleteFile(); }
    }

    // 7) tempo sync and free-running lanes
    {
        tf::Engine e; e.prepare(48000);
        e.p.morph = tf::Lane{ { 0, 0 }, { 4, 1 } }; e.p.morph.sync = true;
        std::vector<float> L(48000), R(48000);
        e.setTransport(120.0, false, 0.0); e.noteOn(36, 1.0f); e.process(L.data(), R.data(), 48000);
        const float beats = e.uiLaneTime[tf::LaneMorph].load();
        std::printf("  synced lane after 1 s at 120 BPM: %.3f beats (expect 2)\n", beats);
        CHECK(std::abs(beats - 2.0f) < 0.01f, "sync timing wrong");
        e.p.morph.freeRun = true;
        e.setTransport(174.0, true, 37.5); e.process(L.data(), R.data(), 480);
        const float ppq = e.uiLaneTime[tf::LaneMorph].load();
        std::printf("  free + synced lane while playing: %.3f (expect ~37.529, the song position)\n", ppq);
        CHECK(std::abs(ppq - (37.5f + 480.0f / 48000.0f * 174.0f / 60.0f)) < 0.01f, "free lane not locked to song position");
        // retriggering a free lane must not reset it
        e.noteOff(36); e.noteOn(38, 1.0f); e.setTransport(174.0, true, 40.0); e.process(L.data(), R.data(), 48);
        CHECK(e.uiLaneTime[tf::LaneMorph].load() > 39.9f, "free lane restarted on a new note");
    }
    // 4) editor snapshot mid-note
    p.loadFactoryPreset(0);
    { double c; run(p, { {0.0, 26, 1.0f} }, 1.3, 512, c); }
    {
        std::unique_ptr<AudioProcessorEditor> ed(p.createEditor());
        for (int k = 0; k < 5; ++k) MessageManager::getInstance()->runDispatchLoopUntil(40);
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        FileOutputStream os(outDir.getChildFile("ui.png")); os.setPosition(0); os.truncate();
        PNGImageFormat().writeImageToStream(img, os);
        ed->setSize(TailformEditor::W * 7 / 10, TailformEditor::H * 7 / 10);
        auto small = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        FileOutputStream os2(outDir.getChildFile("ui_small.png")); os2.setPosition(0); os2.truncate();
        PNGImageFormat().writeImageToStream(small, os2);
    }

    std::printf("snapshots done\n");

    // 8) optional demo: import any WAVs in <out>/demo_in, play them through "Breathing Tail"
    {
        auto files = outDir.getChildFile("demo_in").findChildFiles(File::findFiles, false, "*.wav");
        files.sort();
        for (auto& f : files) {
            TailformProcessor dp; dp.prepareToPlay(48000, 512);
            dp.loadFactoryPreset(0);
            String msg; dp.importWavetableFile(f, msg);
            std::printf("  demo import %s\n", msg.toRawUTF8());
            double c; auto out = run(dp, { {0.0, 26, 1.0f}, {3.4, 26, 0}, {4.3, 24, 1.0f}, {7.7, 24, 0}, {8.6, 22, 1.0f}, {12.0, 22, 0} }, 13.0, 512, c);
            out.applyGain(0.891f / std::max(0.001f, out.getMagnitude(0, out.getNumSamples())));
            writeWav(outDir.getChildFile("demo_" + f.getFileNameWithoutExtension() + ".wav"), out);
        }
        if (!files.isEmpty()) { // screenshot: custom table + a beat-synced looping lane
            TailformProcessor sp; sp.prepareToPlay(48000, 512);
            sp.loadFactoryPreset(3); // Looping Tail (synced lanes)
            String msg; sp.importWavetableFile(files[0], msg);
            double c; run(sp, { {0.0, 26, 1.0f} }, 1.7, 512, c);
            std::unique_ptr<AudioProcessorEditor> ed(sp.createEditor());
            for (int k = 0; k < 5; ++k) MessageManager::getInstance()->runDispatchLoopUntil(40);
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
            FileOutputStream os(outDir.getChildFile("ui_import_sync.png")); os.setPosition(0); os.truncate();
            PNGImageFormat().writeImageToStream(img, os);
        }
    }
    // 5) click storm: put the editor in a real window and send real mouse events everywhere
    {
        std::unique_ptr<AudioProcessorEditor> ed(p.createEditor());
        ed->addToDesktop(0); // plain window: headless X servers have no window manager
        ed->setVisible(true);
        auto* peer = ed->getPeer();
        CHECK(peer != nullptr, "no window peer");
        auto pump = [] { MessageManager::getInstance()->runDispatchLoopUntil(15); };
        const auto L = ModifierKeys::leftButtonModifier, R = ModifierKeys::rightButtonModifier;
        int64 tms = Time::currentTimeMillis();
        auto send = [&](Point<float> pos, ModifierKeys mods) {
            peer->handleMouseEvent(MouseInputSource::InputSourceType::mouse, pos, mods,
                                   MouseInputSource::defaultPressure, MouseInputSource::defaultOrientation, tms);
            tms += 30;
        };
        auto click = [&](Point<float> pos, ModifierKeys button) {
            send(pos, ModifierKeys()); send(pos, button); send(pos, ModifierKeys()); pump();
            PopupMenu::dismissAllActiveMenus(); pump();
        };
        int clicks = 0;
        for (int pass = 0; pass < 2; ++pass)   // at 100% and at 70% window size
        {
            const int w = ed->getWidth(), h = ed->getHeight();
            for (int y = 8; y < h; y += 23)
                for (int x = 8; x < w; x += 29) { click({ (float)x, (float)y }, L); ++clicks; }
            // drags (knobs, lane points) and double-clicks / right-clicks in the lane area
            for (int x = 40; x < w; x += 61) {
                const float y = (float)h * 0.7f;
                send({ (float)x, y }, ModifierKeys()); send({ (float)x, y }, L);
                for (int k = 1; k <= 6; ++k) send({ (float)x + k * 3.0f, y - k * 9.0f }, L);
                send({ (float)x + 18, y - 54 }, ModifierKeys()); pump();
            }
            for (int x = 80; x < w * 2 / 3; x += 47) {
                const Point<float> pos((float)x, (float)h * 0.3f);
                click(pos, L); click(pos, L);   // double-click: add / remove points
                click(pos, R);
            }
            ed->setSize(TailformEditor::W * 7 / 10, TailformEditor::H * 7 / 10); pump();
        }
        // preset browsing while the window is up
        for (int i = 0; i < (int)p.factory().size(); ++i) { p.loadFactoryPreset(i); pump(); }
        std::printf("click storm: %d clicks + drags, no crash\n", clicks);
        ed->removeFromDesktop();
    }

    std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
