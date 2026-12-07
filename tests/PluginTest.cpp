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
