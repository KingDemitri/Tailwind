// Headless test: drives the real processor + editor without a DAW.
#include "../source/PluginProcessor.h"
#include "../source/PluginEditor.h"
#include "../source/HelpText.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <chrono>
#include <thread>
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
    std::unique_ptr<OutputStream> os = std::make_unique<FileOutputStream>(f);
    auto w = wav.createWriterFor(os, AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(2).withBitsPerSample(24));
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
    const bool quick = std::getenv("TF_QUICK") != nullptr; // local layout checks: skip the long preset sweep
    for (int i = 0; i < (quick ? 0 : (int)p.factory().size()); ++i) {
        p.loadFactoryPreset(i);
        double cpu = 0;
        // odd block size on purpose (hosts do this); long enough for the reported tail (reverb) to finish
        const double len = 5.0 + std::max(1.0, p.getTailLengthSeconds() * 1.3);
        auto out = run(p, seq, len, 437, cpu);
        totalCpu += cpu; totalAudio += len;
        float pk = 0; bool finite = true;
        for (int c = 0; c < 2; ++c) {
            auto* d = out.getReadPointer(c);
            for (int s = 0; s < out.getNumSamples(); ++s) { if (!std::isfinite(d[s])) finite = false; pk = std::max(pk, std::abs(d[s])); }
        }
        // tail must decay to silence after release
        float tail = 0; for (int s = out.getNumSamples() - 4800; s < out.getNumSamples(); ++s) tail = std::max(tail, std::abs(out.getSample(0, s)));
        std::printf("%-20s peak %.2f  tail %.5f  cpu %.1f%%\n", p.factory()[(size_t)i].name.c_str(), pk, tail, 100.0 * cpu / len);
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

    // 17) processing order: encoding, moving blocks, and that the order really changes the sound
    {
        Random rr(7);
        bool roundTrip = true;
        for (int i = 0; i < 2000; ++i) { const int c = rr.nextInt(tf::NumChainOrders); if (tf::encodeChain(tf::decodeChain(c)) != c) roundTrip = false; }
        CHECK(roundTrip, "chain order does not survive encode/decode");
        CHECK(tf::encodeChain(tf::defaultChain()) == 0, "default chain is not code 0");
        auto o = tf::moveBlock(tf::defaultChain(), tf::BlkPhaser, 0);
        CHECK(o[0] == tf::BlkPhaser && o[1] == tf::BlkGritA, "moveBlock to the front failed");
        auto renderOrder = [](const tf::ChainOrder& ord) {
            tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
            e.p.chain = ord; e.p.fx.phaserMode = tf::PhaserMode::Free; e.p.fx.phaserMix = 1; e.p.drive = tf::Lane{ { 0, 0.8f } };
            e.p.fx.spaceMix = 0.5f;
            e.noteOn(36, 1); std::vector<float> L(48000), R(48000);
            e.process(L.data(), R.data(), 24000); e.noteOff(36); e.process(L.data() + 24000, R.data() + 24000, 24000);
            return L;
        };
        const auto a = renderOrder(tf::defaultChain());
        const auto b = renderOrder(tf::moveBlock(tf::defaultChain(), tf::BlkPhaser, 0));      // phaser into the grit
        const auto c = renderOrder(tf::moveBlock(tf::defaultChain(), tf::BlkEnv, tf::NumBlocks - 1)); // reverb gated with the note
        double dab = 0, tailA = 0, tailC = 0;
        for (size_t i = 0; i < a.size(); ++i) dab = std::max(dab, (double)std::abs(a[i] - b[i]));
        for (size_t i = 40000; i < a.size(); ++i) { tailA += a[i] * a[i]; tailC += c[i] * c[i]; }
        std::printf("order: phaser-first differs by %.3f; reverb tail %.4f (normal) vs %.6f (gated)\n", dab, std::sqrt(tailA), std::sqrt(tailC));
        CHECK(dab > 0.01, "moving the phaser did not change the sound");
        CHECK(tailC < tailA * 0.05, "space before ENV should be gated with the note");
    }

    // 18) grit types: level-matched, actually different, and HQ cuts aliasing
    {
        auto renderGrit = [](tf::GritType type, float drive, bool hq, int note, std::vector<float>* spec = nullptr) {
            tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
            e.p.subLevel = 0; e.p.click = 0; e.p.glue = 0; e.p.monoBelow = 0; e.p.punchSemis = 0; e.p.sustain = 1; e.p.bite = 0;
            e.p.filterMode = tf::FilterMode::Off; e.p.drive = tf::Lane{ { 0, drive } }; e.p.gritType = type; e.p.hq = hq; e.p.unison = 1;
            e.p.toneLowCut = 20; e.p.morph = tf::Lane{ { 0, 0.0f } }; e.p.table = 6; // Reese saw
            e.noteOn(note, 1.0f);
            std::vector<float> L(48000), R(48000); e.process(L.data(), R.data(), 48000);
            double acc = 0; for (size_t i = 12000; i < L.size(); ++i) acc += L[i] * L[i];
            if (spec) *spec = std::vector<float>(L.begin() + 12000, L.begin() + 12000 + 32768);
            return 10.0 * std::log10(acc / (double)(L.size() - 12000));
        };
        const char* names[] = { "Classic", "OD L", "OD N", "OD S", "Muff", "Sine Fold" };
        static_assert(sizeof(names) / sizeof(names[0]) == (size_t)tf::NumGritTypes, "name every grit type");
        for (float drive : { 0.3f, 0.8f }) {
            const double ref = renderGrit(tf::GritType::Classic, drive, false, 36);
            std::printf("grit types at drive %.1f:", drive);
            for (int t = 1; t < tf::NumGritTypes; ++t) {
                const double db = renderGrit((tf::GritType)t, drive, false, 36) - ref;
                std::printf("  %s %+.1f dB", names[t], db);
                CHECK(std::abs(db) < 2.0, "grit type is not level-matched");
            }
            std::printf("\n");
        }
        // aliasing on a high note: energy away from the harmonics
        auto aliasDb = [&](bool hq) {
            std::vector<float> x; renderGrit(tf::GritType::Classic, 1.0f, hq, 91, &x); // G6
            std::vector<std::complex<double>> b(32768);
            for (size_t i = 0; i < b.size(); ++i) b[i] = x[i] * (0.5 - 0.5 * std::cos(2 * M_PI * (double)i / 32767));
            tf::fft(b, false);
            const double f0 = 440.0 * std::pow(2.0, (91 - 69) / 12.0);
            double harm = 0, alias = 0;
            for (size_t k = 1; k < b.size() / 2; ++k) {
                const double hz = (double)k * 48000 / 32768, near = std::round(hz / f0) * f0;
                (std::abs(hz - near) < 20 && near > 0 ? harm : alias) += std::norm(b[k]);
            }
            return 10 * std::log10(harm / alias);
        };
        const double aN = aliasDb(false), aH = aliasDb(true);
        std::printf("aliasing below harmonics: normal %.1f dB, HQ %.1f dB\n", aN, aH);
        CHECK(aH > aN + 10, "HQ does not reduce aliasing");
    }

    // 19) delay timing, amp loudness, custom cabinet IR (state + undo)
    {
        tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
        e.p.subLevel = 0; e.p.click = 0; e.p.glue = 0; e.p.monoBelow = 0; e.p.attack = 0.0005f; e.p.decay = 0.03f; e.p.sustain = 0; e.p.release = 0.01f;
        e.p.fx.delayMix = 1; e.p.fx.delayFeedback = 0.5f; e.p.fx.delaySync = true; e.p.fx.delayDiv = 3; e.p.fx.delayDuck = 0; e.p.fx.delayPingPong = true;
        e.p.fx.delayHighCut = 20000; e.p.fx.delayLowCut = 20;
        e.noteOn(48, 1); std::vector<float> L(48000), R(48000);
        e.process(L.data(), R.data(), 2400); e.noteOff(48); e.process(L.data() + 2400, R.data() + 2400, 48000 - 2400);
        auto peakAt = [](const std::vector<float>& x, int a, int b) { int best = a; for (int i = a; i < b; ++i) if (std::abs(x[(size_t)i]) > std::abs(x[(size_t)best])) best = i; return std::make_pair(best, std::abs(x[(size_t)best])); };
        const auto e1L = peakAt(L, 9000, 18000), e1R = peakAt(R, 9000, 18000), e2R = peakAt(R, 21000, 30000);
        std::printf("delay 1/8 at 120 bpm: first echo L %.3f s (%.2f) R %.2f; second echo R %.3f s (%.2f)\n",
                    e1L.first / 48000.0, e1L.second, e1R.second, e2R.first / 48000.0, e2R.second);
        CHECK(e1L.second > 0.05f && e1R.second < e1L.second * 0.3f, "first ping-pong echo is not on the left");
        CHECK(e2R.second > 0.03f, "second ping-pong echo is not on the right");

        auto ampDb = [](int type, int cab, float gain) {
            tf::Engine a; a.prepare(48000); a.setTransport(120, false, 0);
            a.p.subLevel = 0; a.p.click = 0; a.p.glue = 0; a.p.monoBelow = 0; a.p.sustain = 1; a.p.punchSemis = 0;
            if (type >= 0) { a.p.blockOn[tf::BlkAmp] = true; a.p.amp.type = (tf::AmpType)type; a.p.amp.cab = (tf::CabType)cab; a.p.amp.gain = gain; }
            a.noteOn(36, 1); std::vector<float> l(48000), r(48000); a.process(l.data(), r.data(), 48000);
            double acc = 0; for (size_t i = 9600; i < l.size(); ++i) acc += l[i] * l[i] + r[i] * r[i];
            return 10 * std::log10(acc / (2.0 * (double)(l.size() - 9600)));
        };
        const double ref = ampDb(-1, 0, 0);
        double worst = 0;
        for (int t = 0; t < tf::NumAmpTypes; ++t) for (int c : { 0, 2, 3 }) worst = std::max(worst, std::abs(ampDb(t, c, 0.6f) - ref));
        std::printf("amp types x cabinets: loudness within %.1f dB of the dry sound\n", worst);
        CHECK(worst < 4.0, "amp / cabinet not level-matched"); // amps genuinely reshape the spectrum; within a few dB is the goal

        // custom IR file: load, survives state, undo removes it
        TailformProcessor cp2; cp2.prepareToPlay(48000, 256);
        auto irf = outDir.getChildFile("test_cab.wav");
        {
            AudioBuffer<float> b(1, 2400); b.clear();
            for (int i = 0; i < 2400; ++i) b.setSample(0, i, (float)(std::exp(-i / 300.0) * std::sin(i * 0.3)));
            irf.deleteFile(); WavAudioFormat wav; std::unique_ptr<OutputStream> os = std::make_unique<FileOutputStream>(irf);
            auto w = wav.createWriterFor(os, AudioFormatWriterOptions{}.withSampleRate(44100).withNumChannels(1).withBitsPerSample(24));
            if (w) w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
        }
        cp2.checkpoint();
        String msg; CHECK(cp2.loadCabIR(irf, msg), "cabinet IR failed to load");
        CHECK((int)cp2.apvts.getRawParameterValue("cabType")->load() == (int)tf::CabType::Custom, "loading an IR did not select it");
        { double c; auto out = run(cp2, { {0.0, 36, 1.0f}, {0.5, 36, 0} }, 1.0, 256, c); CHECK(out.getMagnitude(0, out.getNumSamples()) > 0.05f, "custom cabinet silent"); }
        MemoryBlock st; cp2.getStateInformation(st);
        TailformProcessor cq; cq.setStateInformation(st.getData(), (int)st.getSize());
        CHECK(cq.cabIRName == cp2.cabIRName && cq.cabIRName.isNotEmpty(), "cabinet IR lost in state");
        CHECK(cp2.undo() && cp2.cabIRName.isEmpty(), "undo did not remove the cabinet IR");
        irf.deleteFile();
    }

    // 20) acid, key track, accent, AMP curve, noise, transient, bend, wheel
    {
        auto eng = [](std::function<void(tf::Params&)> setup) {
            auto e = std::make_unique<tf::Engine>(); e->prepare(48000); e->setTransport(120, false, 0);
            auto& q = e->p; q.subLevel = 0; q.click = 0; q.glue = 0; q.monoBelow = 0; q.punchSemis = 0; q.sustain = 1; q.bite = 0;
            q.drive = tf::Lane{ { 0, 0.0f } }; q.unison = 1; q.toneLowCut = 20;
            setup(q); return e;
        };
        auto play = [](tf::Engine& e, int note, float vel, double secs) {
            e.noteOn(note, vel); std::vector<float> L((size_t)(48000 * secs)), R(L.size());
            e.process(L.data(), R.data(), (int)L.size()); e.noteOff(note); return L;
        };
        auto spec = [](const std::vector<float>& x, size_t from) {
            std::vector<std::complex<double>> b(16384);
            for (size_t i = 0; i < b.size(); ++i) b[i] = from + i < x.size() ? x[from + i] * (0.5 - 0.5 * std::cos(2 * M_PI * (double)i / 16383)) : 0.0;
            tf::fft(b, false); return b;
        };
        auto bandDb = [&](const std::vector<float>& x, size_t from, double lo, double hi) {
            auto b = spec(x, from); double acc = 1e-20;
            for (size_t k = 1; k < b.size() / 2; ++k) { const double hz = (double)k * 48000 / 16384; if (hz >= lo && hz < hi) acc += std::norm(b[k]); }
            return 10 * std::log10(acc);
        };
        // acid: high resonance makes a peak at the cutoff and thins the bass
        auto acid = [&](float q) { auto e = eng([q](tf::Params& p) { p.filterMode = tf::FilterMode::Acid; p.filterHz = tf::Lane{ { 0, 800 } }; p.filterQ = q; p.table = 6; p.morph = tf::Lane{ { 0, 1.0f } }; });
                                   return play(*e, 36, 1, 0.6); };
        const auto a0 = acid(0.5f), a1 = acid(11.0f);
        const double peakGain = (bandDb(a1, 9600, 700, 900) - bandDb(a1, 9600, 60, 140)) - (bandDb(a0, 9600, 700, 900) - bandDb(a0, 9600, 60, 140));
        std::printf("acid: resonance lifts the cutoff band %.1f dB relative to the bass\n", peakGain);
        CHECK(peakGain > 12, "acid resonance has no squelch");
        // key track: filter follows the note
        auto kt = [&](float track, int note) { auto e = eng([track](tf::Params& p) { p.filterMode = tf::FilterMode::LowPass24; p.filterHz = tf::Lane{ { 0, 300 } };
                                   p.filterQ = 0.7f; p.keyTrack = track; p.table = 6; p.morph = tf::Lane{ { 0, 1.0f } }; }); return play(*e, note, 1, 0.5); };
        const double off = bandDb(kt(0, 60), 4800, 1000, 4000) - bandDb(kt(0, 36), 4800, 1000, 4000);
        const double on = bandDb(kt(1, 60), 4800, 1000, 4000) - bandDb(kt(1, 36), 4800, 1000, 4000);
        std::printf("key track: two octaves up gives %+.1f dB of highs without, %+.1f dB with key track\n", off, on);
        CHECK(on > off + 10, "key track does not open the filter for higher notes");
        // accent: a high-velocity note is brighter
        auto acc = [&](float vel) { auto e = eng([](tf::Params& p) { p.filterMode = tf::FilterMode::Acid; p.filterHz = tf::Lane{ { 0, 400 } }; p.filterQ = 6;
                                   p.accent = 1; p.accentThreshold = 0.8f; p.velSens = 0; p.table = 6; p.morph = tf::Lane{ { 0, 1.0f } }; }); return play(*e, 36, vel, 0.3); };
        const double accDiff = bandDb(acc(1.0f), 0, 1500, 6000) - bandDb(acc(0.6f), 0, 1500, 6000);
        std::printf("accent: accented note %+.1f dB brighter\n", accDiff);
        CHECK(accDiff > 6, "accent does not open the filter");
        // AMP curve: a reverse swell is quiet at the start and loud at the end
        {
            auto e = eng([](tf::Params& p) { p.ampLane = tf::Lane{ { 0, 0.0f }, { 0.5f, 1.0f, 4.0f } }; p.subLevel = 1; });
            const auto x = play(*e, 36, 1, 0.5);
            double early = 0, late = 0; for (size_t i = 0; i < 4800; ++i) { early += x[i + 2400] * x[i + 2400]; late += x[i + 18000] * x[i + 18000]; }
            std::printf("AMP curve reverse swell: %.1f dB louder at the end\n", 10 * std::log10(late / std::max(early, 1e-12)));
            CHECK(late > early * 30, "AMP curve does not shape the volume");
        }
        // metallic noise through a key-tracked comb: pitched
        {
            auto e = eng([](tf::Params& p) { p.toneLevel = 0.001f; p.noiseLevel = 1; p.noiseColor = tf::NoiseColor::White; p.filterMode = tf::FilterMode::Comb;
                                             p.combFb = 0.9f; p.filterHz = tf::Lane{ { 0, 65.4f } }; p.keyTrack = 1; });
            const auto x = play(*e, 48, 1, 0.6); // comb at C2 * 2^(12/12) = 130.8 Hz
            auto b = spec(x, 9600); double best = 0, bestHz = 0;
            for (size_t k = 20; k < 400; ++k) if (std::norm(b[k]) > best) { best = std::norm(b[k]); bestHz = (double)k * 48000 / 16384; }
            std::printf("noise through the key-tracked comb peaks at %.0f Hz (note C3 = 130.8)\n", bestHz);
            CHECK(std::abs(bestHz - 130.8) < 8 || std::abs(bestHz - 261.6) < 8, "pitched noise is not at the note");
        }
        // transient: there is a hit at the note start, then it's gone
        {
            auto e = eng([](tf::Params& p) { p.toneLevel = 0; p.transOn = true; p.transType = 0; p.transLevel = 1; });
            const auto x = play(*e, 36, 1, 0.6);
            float early = 0, late = 0; for (size_t i = 0; i < 2400; ++i) early = std::max(early, std::abs(x[i])); for (size_t i = 24000; i < x.size(); ++i) late = std::max(late, std::abs(x[i]));
            CHECK(early > 0.2f && late < 0.01f, "transient layer missing or not a one-shot");
        }
        // pitch bend range and mod-wheel pitch drop
        {
            auto pitchOf = [&](float bendNorm, float bendRange, float wheel) {
                auto e = eng([bendRange](tf::Params& p) { p.toneLevel = 0; p.subLevel = 1; p.bendRange = bendRange; p.wheelDest = tf::ModWheelDest::PitchDrop; });
                e->setPitchBend(bendNorm); e->setModWheel(wheel);
                const auto x = play(*e, 48, 1, 0.5); int zc = 0; for (size_t i = 4801; i < x.size(); ++i) if (x[i - 1] < 0 && x[i] >= 0) ++zc;
                return zc / ((x.size() - 4801) / 48000.0);
            };
            const double up = pitchOf(1, 24, 0), drop = pitchOf(0, 2, 1);
            std::printf("bend +24 st: %.0f Hz (C5 523); wheel drop 3 oct: %.1f Hz (C0 16.4)\n", up, drop);
            CHECK(std::abs(up - 523.3) < 8, "bend range not applied");
            CHECK(std::abs(drop - 16.35) < 2, "mod wheel pitch drop not applied");
        }
    }

    // 21) macros, resample, render-to-WAV, preset browser
    {
        tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
        e.p.subLevel = 0; e.p.click = 0; e.p.glue = 0; e.p.monoBelow = 0; e.p.sustain = 1; e.p.punchSemis = 0;
        e.p.macroSlots[0][0] = { tf::MD_Pitch, 1.0f }; e.p.macro[0] = 1.0f; e.p.toneLevel = 0; e.p.subLevel = 1;
        e.noteOn(36, 1); std::vector<float> L(24000), R(24000); e.process(L.data(), R.data(), 24000);
        int zc = 0; for (size_t i = 4801; i < L.size(); ++i) if (L[i - 1] < 0 && L[i] >= 0) ++zc;
        const double hz = zc / ((L.size() - 4801) / 48000.0);
        std::printf("macro 1 -> pitch +100%%: sub at %.1f Hz (C3 130.8)\n", hz);
        CHECK(std::abs(hz - 130.8) < 4, "macro did not move its target");

        TailformProcessor rp; rp.prepareToPlay(48000, 256);
        rp.loadFactoryPreset(3);
        const auto msg = rp.resampleToWavetable();
        std::printf("resample: %s\n", msg.toRawUTF8());
        CHECK(rp.customTableForUI() != nullptr && (int)rp.apvts.getRawParameterValue(ids::table)->load() == tf::Engine::customTableIndex(), "resample did not make a custom table");
        CHECK(rp.undo() && (int)rp.apvts.getRawParameterValue(ids::table)->load() != tf::Engine::customTableIndex(), "undo did not take the resample back");
        const auto wavF = rp.renderNoteToWav(36, 1.0);
        CHECK(wavF.existsAsFile() && wavF.getSize() > 48000 * 2 * 3, "render to WAV failed");
        wavF.deleteFile();

        PresetBrowser br(rp);
        br.setSize(1200, 400);
        const int all = (int)br.shown().size();
        CHECK(all >= (int)rp.factory().size(), "browser does not list every preset");
        for (auto* c : br.getChildren()) if (auto* te = dynamic_cast<TextEditor*>(c)) te->setText("neuro", true);
        br.refresh(); // the editor reports text changes asynchronously
        bool allMatch = !br.shown().empty();
        for (auto& it : br.shown()) allMatch &= (it.name + it.category).toLowerCase().contains("neuro");
        std::printf("browser: %d presets, %d match \"neuro\"\n", all, (int)br.shown().size());
        CHECK(allMatch, "browser search does not filter");
        br.loadRow(0);
        CHECK(rp.presetName == br.shown()[0].name, "browser click did not load the preset");
    }

    // 22) oscillator B (mix / FM / ring / sync), warp, the new tables
    {
        auto render = [](std::function<void(tf::Params&)> setup, int note = 45) {
            tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
            auto& q = e.p; q.subLevel = 0; q.click = 0; q.glue = 0; q.monoBelow = 0; q.punchSemis = 0; q.sustain = 1; q.bite = 0;
            q.drive = tf::Lane{ { 0, 0.0f } }; q.unison = 1; q.toneLowCut = 20; q.filterMode = tf::FilterMode::Off; q.table = 0; q.morph = tf::Lane{ { 0, 0.0f } };
            setup(q);
            e.noteOn(note, 1); std::vector<float> L(48000), R(48000); e.process(L.data(), R.data(), 48000); return L;
        };
        auto mag = [](const std::vector<float>& x, double hz) { // level of one frequency (Goertzel-style)
            std::complex<double> acc = 0; const size_t a = 12000, n = 32768;
            for (size_t i = 0; i < n; ++i) acc += (double)x[a + i] * (0.5 - 0.5 * std::cos(2 * M_PI * i / (n - 1))) * std::polar(1.0, -2 * M_PI * hz * (double)i / 48000);
            return 20 * std::log10(std::abs(acc) / (n / 4) + 1e-12);
        };
        const double a2 = 110.0, e3 = 110.0 * std::pow(2.0, 7.0 / 12.0);
        const auto off = render([](tf::Params&) {});
        const auto mix = render([](tf::Params& q) { q.oscBOn = true; q.oscBSemi = 7; q.oscBLevel = 1; q.oscBTable = 0; q.oscBMorph = 0; });
        std::printf("osc B +7 st: the fifth (%.0f Hz) is %.1f dB without, %.1f dB with B\n", e3, mag(off, e3), mag(mix, e3));
        CHECK(mag(mix, e3) > mag(off, e3) + 30, "osc B is not heard at its pitch");
        const auto fm = render([](tf::Params& q) { q.oscBOn = true; q.oscBLevel = 0; q.oscBMode = tf::OscBMode::FM; q.oscBMod = 0.6f; q.oscBTable = 0; q.oscBMorph = 0; });
        std::printf("FM B into A: 2nd harmonic %.1f dB -> %.1f dB\n", mag(off, 2 * a2), mag(fm, 2 * a2));
        CHECK(mag(fm, 2 * a2) > mag(off, 2 * a2) + 30, "FM does not add sidebands");
        const auto ring = render([](tf::Params& q) { q.oscBOn = true; q.oscBLevel = 0; q.oscBSemi = 7; q.oscBMode = tf::OscBMode::Ring; q.oscBMod = 1; q.oscBTable = 0; q.oscBMorph = 0; });
        std::printf("ring A x B: sum tone %.0f Hz at %.1f dB\n", a2 + e3, mag(ring, a2 + e3));
        CHECK(mag(ring, a2 + e3) > -40, "ring mod has no sum tone");
        const auto sync = render([](tf::Params& q) { q.oscBOn = true; q.oscBLevel = 0; q.oscBMode = tf::OscBMode::Sync; q.oscBMod = 0.3f; q.table = 6; q.morph = tf::Lane{ { 0, 1.0f } }; });
        std::printf("sync: the note's fundamental stays at %.1f dB\n", mag(sync, a2));
        CHECK(mag(sync, a2) > -40, "synced A lost the B pitch");
        const auto pwm = render([](tf::Params& q) { q.table = 6; q.morph = tf::Lane{ { 0, 0.0f } }; q.warpAMode = (int)tf::WarpMode::PWM; q.warpA = 0.8f; });
        std::printf("PWM warp on a sine: 2nd harmonic %.1f dB -> %.1f dB\n", mag(off, 2 * a2), mag(pwm, 2 * a2));
        CHECK(mag(pwm, 2 * a2) > mag(off, 2 * a2) + 20, "warp does nothing");
        // the new tables exist and are band-limited: a very high note has nothing between its harmonics
        const int t303 = (int)tableNames().indexOf("303 Saw");
        CHECK(t303 > tf::TableBank::CustomIndex, "new tables must come after Custom");
        const auto hi = render([t303](tf::Params& q) { q.table = t303; q.morph = tf::Lane{ { 0, 0.0f } }; }, 96);
        const double f0 = 440.0 * std::pow(2.0, 27.0 / 12.0);
        std::printf("303 Saw at C7: fundamental %.1f dB, between harmonics %.1f dB\n", mag(hi, f0), mag(hi, 1.5 * f0));
        CHECK(mag(hi, f0) - mag(hi, 1.5 * f0) > 40, "new table aliases");
    }

    // 23) stereo harmonics: Side mode puts harmonics only in the sides, the fundamental is untouched; every saturation mode is sane
    {
        auto run = [](std::function<void(tf::Params&)> setup, std::vector<float>& L, std::vector<float>& R) {
            tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
            auto& q = e.p; q.subLevel = 0; q.click = 0; q.glue = 0; q.monoBelow = 0; q.punchSemis = 0; q.sustain = 1; q.bite = 0; q.width = 0;
            q.drive = tf::Lane{ { 0, 0.0f } }; q.unison = 1; q.toneLowCut = 20; q.filterMode = tf::FilterMode::Off; q.table = 6; q.morph = tf::Lane{ { 0, 0.0f } };
            q.analogSat = tf::AnalogSat::Off;
            setup(q);
            e.noteOn(33, 1); L.assign(48000, 0); R.assign(48000, 0); e.process(L.data(), R.data(), 48000);
        };
        auto rms = [](const std::vector<float>& x) { double s = 0; for (size_t i = 12000; i < x.size(); ++i) s += (double)x[i] * x[i]; return std::sqrt(s / (double)(x.size() - 12000)); };
        std::vector<float> L, R;
        run([](tf::Params&) {}, L, R);
        std::vector<float> side(L.size()); for (size_t i = 0; i < L.size(); ++i) side[i] = 0.5f * (L[i] - R[i]);
        const double dry = rms(L), drySide = rms(side);
        run([](tf::Params& q) { q.sh.mode = tf::SHMode::Side; q.sh.amount = 0.8f; }, L, R);
        std::vector<float> mid(L.size()); for (size_t i = 0; i < L.size(); ++i) { side[i] = 0.5f * (L[i] - R[i]); mid[i] = 0.5f * (L[i] + R[i]); }
        std::printf("stereo harmonics (Side): side %.1f dB rel. sub (was %.1f), mid change %.2f dB\n",
                    20 * std::log10(rms(side) / dry + 1e-12), 20 * std::log10(drySide / dry + 1e-12), 20 * std::log10(rms(mid) / dry));
        CHECK(rms(side) > dry * 0.05 && drySide < dry * 0.01, "stereo harmonics added nothing to the sides");
        CHECK(std::abs(20 * std::log10(rms(mid) / dry)) < 1.0, "stereo harmonics changed the fundamental");
        for (auto m : { tf::AnalogSat::Tape, tf::AnalogSat::Transformer, tf::AnalogSat::Tube, tf::AnalogSat::Console, tf::AnalogSat::Warm }) {
            run([m](tf::Params& q) { q.analogSat = m; q.analogAmount = 1.0f; }, L, R);
            const double db = 20 * std::log10(rms(L) / dry);
            bool finite = true; for (float v : L) finite &= std::isfinite(v);
            std::printf("saturation mode %d at full: %+.1f dB\n", (int)m, db);
            CHECK(finite && db > -3 && db < 8, "a saturation mode is broken or far too loud");
        }
    }

    // 24) scene motion (beat-locked chop and wobble, kept per scene) and weight (squeeze / pump)
    {
        auto run = [](std::function<void(tf::Params&)> setup) {
            tf::Engine e; auto& q = e.p; q.table = 6; q.morph = tf::Lane{ { 0, 0.5f } }; q.filterMode = tf::FilterMode::LowPass24;
            q.filterHz = tf::Lane{ { 0, 600 } }; q.punchSemis = 0; q.glue = 0; setup(q); q.scenes[0] = tf::patchFromParams(q);
            e.prepare(48000); e.setTransport(120, true, 0); std::vector<float> L(96000), R(96000); e.noteOn(36, 1); e.process(L.data(), R.data(), 96000); return L; };
        auto db = [](const std::vector<float>& x, int a, int b) { double s = 0; for (int i = a; i < b; ++i) s += (double)x[(size_t)i] * x[(size_t)i]; return 10 * std::log10(s / (b - a) + 1e-12); };
        // 1/16 at 120 bpm: 125 ms steps, open for the first ~55%
        auto c = run([](tf::Params& q) { q.motionChop = 1; q.motionRate = 2; });
        const double on = db(c, 48000 + 300, 48000 + 3000), off = db(c, 48000 + 4000, 48000 + 5900);
        std::printf("scene motion chop 1/16: open %.1f dB, closed %.1f dB\n", on, off);
        CHECK(on - off > 15, "scene motion chop does not chop");
        // per scene: a patch with chop, applied, carries it
        { tf::Params a; a.motionChop = 0.7f; a.motionRate = 4; tf::Params b; tf::applyPatch(tf::patchFromParams(a), b);
          CHECK(std::abs(b.motionChop - 0.7f) < 1e-6f && b.motionRate == 4, "scene motion is not stored per scene"); }
        auto dry = run([](tf::Params&) {});
        auto sq = run([](tf::Params& q) { q.weightMode = tf::Params::WeightMode::Squeeze; q.weightAmount = 1; });
        const double front = db(sq, 0, 960) - db(dry, 0, 960), body = db(sq, 24000, 96000) - db(dry, 24000, 96000);
        std::printf("weight squeeze: front %+.1f dB, body %+.1f dB (the front leads, the body leans)\n", front, body);
        CHECK(front - body > 2 && body > -6, "weight squeeze does not shape the note");
        auto pu = run([](tf::Params& q) { q.weightMode = tf::Params::WeightMode::Pump; q.weightAmount = 1; q.weightRate = 1; });
        const double duck = db(pu, 48000 + 500, 48000 + 2400), back = db(pu, 48000 + 18000, 48000 + 23000);
        std::printf("weight pump: %.1f dB just after the beat, %.1f dB late in it\n", duck, back);
        CHECK(back - duck > 6, "weight pump does not duck on the beat");
        // multiband: a dark, loud bass gets its quiet top lifted and its loud low end held back
        auto band = [](const std::vector<float>& x, double lo, double hi) {
            const int n = 32768; std::vector<double> re(x.begin() + 40000, x.begin() + 40000 + n); double e = 0;
            for (int k = (int)(lo * n / 48000); k < (int)(hi * n / 48000); ++k) { double c = 0, sn = 0;
                for (int i = 0; i < n; i += 4) { const double ph = 2 * M_PI * k * i / n; c += re[(size_t)i] * std::cos(ph); sn += re[(size_t)i] * std::sin(ph); }
                e += c * c + sn * sn; }
            return 10 * std::log10(e + 1e-12); };
        auto bright = run([](tf::Params& q) { q.filterHz = tf::Lane{ { 0, 2500 } }; });
        auto mb = run([](tf::Params& q) { q.filterHz = tf::Lane{ { 0, 2500 } }; q.weightMode = tf::Params::WeightMode::Multiband; q.weightAmount = 1; });
        const double tilt = (band(mb, 3000, 6000) - band(mb, 40, 100)) - (band(bright, 3000, 6000) - band(bright, 40, 100));
        std::printf("weight multiband: the top rose %.1f dB against the lows\n", tilt);
        CHECK(tilt > 4, "weight multiband does not even out the bands");
    }

    // 25) warm ladder: resonance lifts the cutoff region and thins the lows, stays finite; grit bands and the global
    //     trims do what they say
    {
        auto run = [](std::function<void(tf::Params&)> setup) {
            tf::Engine e; auto& q = e.p; q.table = 6; q.morph = tf::Lane{ { 0, 1.0f } }; q.filterHz = tf::Lane{ { 0, 400 } }; q.punchSemis = 0;
            q.glue = 0; q.subLevel = 0; q.drive = tf::Lane{ { 0, 0.0f } }; q.keyTrack = 0; q.toneLowCut = 20; setup(q); q.scenes[0] = tf::patchFromParams(q);
            e.prepare(48000); std::vector<float> L(48000), R(48000); e.noteOn(36, 1); e.process(L.data(), R.data(), 48000); return L; };
        auto band = [](const std::vector<float>& x, double lo, double hi) { const int n = 16384; double e = 0;
            for (int k = (int)(lo * n / 48000); k < (int)(hi * n / 48000); ++k) { double c = 0, sn = 0;
                for (int i = 0; i < n; i += 2) { const double ph = 2 * M_PI * k * i / n; c += x[(size_t)(20000 + i)] * std::cos(ph); sn += x[(size_t)(20000 + i)] * std::sin(ph); }
                e += c * c + sn * sn; }
            return 10 * std::log10(e + 1e-12); };
        auto lowQ = run([](tf::Params& q) { q.filterMode = tf::FilterMode::Ladder; q.filterQ = 0.7f; });
        auto hiQ = run([](tf::Params& q) { q.filterMode = tf::FilterMode::Ladder; q.filterQ = 12; });
        bool finite = true; for (float v : hiQ) finite &= std::isfinite(v);
        const double lift = (band(hiQ, 300, 500) - band(hiQ, 50, 100)) - (band(lowQ, 300, 500) - band(lowQ, 50, 100));
        const double thin = band(hiQ, 50, 100) - band(lowQ, 50, 100);
        std::printf("warm ladder: resonance lifts 300-500 Hz by %.1f dB against the lows; the lows move %+.1f dB\n", lift, thin);
        CHECK(finite && lift > 10 && thin < -1, "warm ladder resonance does not behave like a ladder");
        auto dry = run([](tf::Params& q) { q.filterMode = tf::FilterMode::Off; q.drive = tf::Lane{ { 0, 0.9f } }; q.gritType = tf::GritType::Muff; });
        auto trim = run([](tf::Params& q) { q.filterMode = tf::FilterMode::Off; q.drive = tf::Lane{ { 0, 0.9f } }; q.gritType = tf::GritType::Muff; q.gritScale = 0.3f; });
        const double gTop = band(dry, 3000, 8000) - band(trim, 3000, 8000);
        std::printf("global grit trim at 30%%: %.1f dB less 3-8 kHz\n", gTop);
        CHECK(gTop > 2, "global grit trim does nothing");
        auto bands = run([](tf::Params& q) { q.filterMode = tf::FilterMode::Off; q.drive = tf::Lane{ { 0, 0.9f } }; q.gritType = tf::GritType::Muff;
                                             q.gritBands = true; q.gritHighDrive = 1.5f; });
        CHECK(band(bands, 3000, 8000) - band(dry, 3000, 8000) > 2, "grit bands: high drive does not reach the top");
    }

    // 26) movement amount, vary, MIDI learn
    {
        // movement 0 holds a looping filter still; 2 swings it wider than drawn
        auto swing = [](float mv) {
            tf::Engine e; auto& q = e.p; q.table = 6; q.morph = tf::Lane{ { 0, 0.8f } }; q.subLevel = 0; q.punchSemis = 0; q.glue = 0; q.drive = tf::Lane{ { 0, 0.0f } };
            q.filterMode = tf::FilterMode::LowPass24; q.filterQ = 0.7f; q.keyTrack = 0; q.movement = mv; q.unison = 1; q.analogDrift = 0; // one voice: unison beating would read as movement
            q.filterHz = tf::Lane{ { 0, 300 }, { 0.5f, 2400 }, { 1.0f, 300 } }; q.filterHz.loop = true; q.filterHz.sync = true;
            q.scenes[0] = tf::patchFromParams(q); e.prepare(48000); e.setTransport(120, true, 0);
            std::vector<float> L(96000), R(96000); e.noteOn(36, 1); e.process(L.data(), R.data(), 96000);
            std::vector<float> lv; for (int i = 24000; i + 2936 <= 96000; i += 1468) { double s = 0; for (int k = 0; k < 2936; ++k) { const float d = L[(size_t)(i + k)] - L[(size_t)(i + k - 1)]; s += d * d; } lv.push_back((float)(10 * std::log10(s / 2936 + 1e-12))); }
            return *std::max_element(lv.begin(), lv.end()) - *std::min_element(lv.begin(), lv.end()); };
        const float s0 = swing(0), s1 = swing(1), s2 = swing(2);
        std::printf("movement: brightness swing %.1f dB still, %.1f dB as drawn, %.1f dB doubled\n", s0, s1, s2);
        CHECK(s0 < 2.0f && s1 > 5.0f && s2 > s1 + 3.0f, "movement amount does not scale the loops");

        // vary: something changes, the loudness stays, one undo brings it back
        TailformProcessor v; v.prepareToPlay(48000, 512);
        for (int i = 0; i < (int)v.factory().size(); ++i) if (v.factory()[(size_t)i].name == "Neuro Roller") { v.loadFactoryPreset(i); break; }
        v.checkpoint();
        auto rms = [&v] { const auto q = v.currentParams();
                          return tf::measureVoiceRms(q, 48000.0f, {}, 1.0f, true) * q.outGain; };
        const float before = rms(); const float m0 = v.apvts.getParameter("morphOffset")->getValue();
        const juce::StringArray watch { "morphOffset", "filterOffset", "detune", "width" };
        std::vector<float> was; for (auto& id : watch) was.push_back(v.apvts.getParameter(id)->getValue());
        int moved = 0; float worst = 0;
        for (int k = 0; k < 5; ++k) { v.varySound(1.0f); worst = std::max(worst, std::abs(juce::Decibels::gainToDecibels(rms() / before))); }
        for (int k = 0; k < watch.size(); ++k) moved += std::abs(v.apvts.getParameter(watch[k])->getValue() - was[(size_t)k]) > 1e-4f;
        std::printf("vary: after 5 steps the loudness is within %.2f dB\n", worst);
        CHECK(moved > 0 && worst < 1.0f, "vary does not keep the loudness");
        for (int k = 0; k < 5; ++k) v.undo();
        CHECK(std::abs(v.apvts.getParameter("morphOffset")->getValue() - m0) < 1e-4f, "vary cannot be undone");

        // MIDI learn: the next CC is linked, drives the macro, and comes back with the project
        v.learnMacro(1);
        juce::AudioBuffer<float> buf(2, 512); juce::MidiBuffer mb; mb.addEvent(juce::MidiMessage::controllerEvent(1, 21, 0), 0);
        v.processBlock(buf, mb);
        mb.clear(); mb.addEvent(juce::MidiMessage::controllerEvent(1, 21, 100), 0); v.processBlock(buf, mb);
        const float mv = v.apvts.getParameter("macro2")->getValue();
        juce::MemoryBlock st; v.getStateInformation(st);
        TailformProcessor w; w.setStateInformation(st.getData(), (int)st.getSize());
        std::printf("midi learn: CC21 -> macro 2 at %.2f; restored link CC%d\n", mv, w.macroCCFor(1));
        CHECK(v.macroCCFor(1) == 21 && std::abs(mv - 100.0f / 127.0f) < 0.01f && w.macroCCFor(1) == 21 && w.macroCCFor(0) == -1, "macro MIDI learn failed");
    }

    // 27) every control on every page has a help tip
    {
        TailformProcessor hp;
        int missing = 0; juce::StringArray miss;
        for (auto* prm : hp.getParameters())
            if (auto* wp = dynamic_cast<juce::AudioProcessorParameterWithID*>(prm))
                if (tfhelp::helpFor(wp->paramID).isEmpty()) { ++missing; miss.add(wp->paramID); }
        std::printf("help tips: %d parameters without one %s\n", missing, miss.joinIntoString(" ").toRawUTF8());
        CHECK(missing == 0, "some controls have no help tip");
    }

    // 16) undo / redo: knobs, curves, presets, a custom table, and the history cap
    {
        TailformProcessor u;
        u.checkpoint();
        auto val = [&](const String& id) { return u.apvts.getParameter(id)->getValue(); };
        const float d0 = val(ids::detune);
        u.apvts.getParameter(ids::detune)->setValueNotifyingHost(0.9f); u.checkpoint();
        auto ls = u.getLanes(); ls[tf::LaneFilter].pts.push_back({ 0.5f, 3000.0f, 0.0f }); u.setLanes(ls); u.checkpoint();
        u.loadFactoryPreset(5);
        const String presetAfter = u.presetName;
        CHECK(u.undo() && u.presetName == "Init", "undo did not undo the preset load");
        CHECK(u.getLanes()[tf::LaneFilter].pts.size() == ls[tf::LaneFilter].pts.size(), "undo lost the curve edit");
        CHECK(u.undo() && u.getLanes()[tf::LaneFilter].pts.size() + 1 == ls[tf::LaneFilter].pts.size(), "undo did not undo the curve edit");
        CHECK(u.undo() && std::abs(val(ids::detune) - d0) < 1e-4f, "undo did not restore the knob");
        CHECK(!u.undo(), "undo went past the start");
        CHECK(u.redo() && std::abs(val(ids::detune) - 0.9f) < 1e-4f, "redo did not reapply the knob");
        CHECK(u.redo() && u.redo() && u.presetName == presetAfter, "redo did not reach the preset");
        CHECK(!u.redo(), "redo went past the end");
        u.undo(); u.apvts.getParameter(ids::width)->setValueNotifyingHost(0.1f); u.checkpoint();
        CHECK(!u.canRedo(), "a new edit must clear the redo steps");
        // custom wavetable comes back too
        std::vector<std::vector<float>> frames(4, std::vector<float>((size_t)tf::WaveTable::N));
        for (size_t f = 0; f < 4; ++f) for (size_t i = 0; i < frames[f].size(); ++i) frames[f][i] = std::sin(6.2831853f * (float)i / (float)frames[f].size() * (float)(f + 1));
        u.checkpoint(); const auto* before = u.customTableForUI();
        u.setCustomFrames(frames, "steps"); u.checkpoint();
        CHECK(u.undo() && u.customTableForUI() == before, "undo did not remove the imported table");
        CHECK(u.redo() && u.customTableForUI() != nullptr && u.customName == "steps", "redo did not bring the table back");
        for (int i = 0; i < TailformProcessor::maxHistory + 50; ++i) { u.apvts.getParameter(ids::detune)->setValueNotifyingHost((float)(i % 97) / 97.0f); u.checkpoint(); }
        CHECK(u.historySize() == TailformProcessor::maxHistory, "history is not capped");
        int steps = 0; while (u.undo()) ++steps;
        CHECK(steps == TailformProcessor::maxHistory - 1, "could not walk the whole history");
        std::printf("undo / redo: %d steps kept\n", u.historySize());
    }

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
        // the other pages
        std::function<void(Component*)> findTabs; std::vector<TextButton*> pages;
        findTabs = [&](Component* c) { if (auto* b = dynamic_cast<TextButton*>(c); b != nullptr && b->getRadioGroupId() == 88) pages.push_back(b); for (auto* ch : c->getChildren()) findTabs(ch); };
        findTabs(ed.get());
        for (auto* b : pages) {
            if (b->getButtonText() == "MAIN" || !b->isVisible()) continue;
            b->triggerClick(); MessageManager::getInstance()->runDispatchLoopUntil(50);
            auto pimg = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
            FileOutputStream pos(outDir.getChildFile("ui_" + b->getButtonText().toLowerCase() + ".png")); pos.setPosition(0); pos.truncate();
            PNGImageFormat().writeImageToStream(pimg, pos);
        }
        if (!pages.empty()) { pages[0]->triggerClick(); MessageManager::getInstance()->runDispatchLoopUntil(30); }
        { // the preset browser, open
            std::function<void(Component*)> findName; TextButton* nameButton = nullptr;
            findName = [&](Component* c) { if (auto* b = dynamic_cast<TextButton*>(c); b != nullptr && b->getButtonText().contains("/")) nameButton = b; for (auto* ch : c->getChildren()) findName(ch); };
            findName(ed.get());
            if (nameButton != nullptr) {
                nameButton->triggerClick(); MessageManager::getInstance()->runDispatchLoopUntil(50);
                auto bimg = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
                FileOutputStream bos(outDir.getChildFile("ui_browser.png")); bos.setPosition(0); bos.truncate();
                PNGImageFormat().writeImageToStream(bimg, bos);
                nameButton->triggerClick(); MessageManager::getInstance()->runDispatchLoopUntil(30);
            }
        }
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
    auto presetIndex = [](TailformProcessor& pr, const char* name) {
        for (int i = 0; i < (int)pr.factory().size(); ++i) if (pr.factory()[(size_t)i].name == name) return i;
        return 0;
    };

    // 9) scenes
    {
        { // every scene field must survive the trip through the plugin's knobs
            TailformProcessor dp; const int pi = presetIndex(dp, "Shapeshifter"); dp.loadFactoryPreset(pi);
            const auto want = tf::patchFromParams(dp.factory()[(size_t)pi].p), got = dp.currentPatch();
            for (int f = 0; f < tf::SF_Count; ++f)
                if (std::abs(want[f] - got[f]) > 1e-3f * std::max(1.0f, std::abs(want[f])))
                    std::printf("    knob mismatch %s: preset %.4f, knob %.4f\n", tf::sceneFieldInfo(f).name, want[f], got[f]);
        }
        TailformProcessor sp; sp.prepareToPlay(48000, 512);
        sp.loadFactoryPreset(presetIndex(sp, "Round Robin Rider"));
        // round robin: each new note moves to the next scene
        std::vector<float> positions;
        for (int k = 0; k < 5; ++k) {
            double c; run(sp, { {0.0, 36 + k, 0.9f}, {0.3, 36 + k, 0} }, 0.35, 256, c);
            positions.push_back(sp.engine().uiScenePos.load());
        }
        std::printf("  round robin scene per note: %.2f %.2f %.2f %.2f %.2f (expect 0 1 2 3 0)\n", positions[0], positions[1], positions[2], positions[3], positions[4]);
        const float expect[] = { 0, 1, 2, 3, 0 };
        for (int k = 0; k < 5; ++k) CHECK(std::abs(positions[(size_t)k] - expect[k]) < 0.05f, "round robin did not step through scenes");
        // the knobs follow the edit scene
        const int tableA = (int)sp.apvts.getRawParameterValue(ids::table)->load();
        sp.selectEditScene(1);
        const int tableB = (int)sp.apvts.getRawParameterValue(ids::table)->load();
        sp.apvts.getParameter(ids::detune)->setValueNotifyingHost(sp.apvts.getParameter(ids::detune)->convertTo0to1(33.0f));
        sp.selectEditScene(0);
        CHECK((int)sp.apvts.getRawParameterValue(ids::table)->load() == tableA, "scene A knobs not restored");
        sp.selectEditScene(1);
        CHECK(std::abs(sp.apvts.getRawParameterValue(ids::detune)->load() - 33.0f) < 0.1f, "edit to scene B lost after switching");
        CHECK(tableA != tableB, "scenes A and B should differ in this preset");
        // saved and reloaded with the project
        MemoryBlock st; sp.getStateInformation(st);
        TailformProcessor rp; rp.setStateInformation(st.getData(), (int)st.getSize());
        CHECK(rp.getEditScene() == 1, "edit scene lost in state");
        CHECK(std::abs(rp.apvts.getRawParameterValue(ids::detune)->load() - 33.0f) < 0.1f, "scene B value lost in state");
        rp.selectEditScene(0);
        CHECK((int)rp.apvts.getRawParameterValue(ids::table)->load() == tableA, "scene A lost in state");

        // level match, verified through the real chain: hold a note on each scene and measure the body
        auto spread = [&](bool matchOn) {
            TailformProcessor lp; lp.prepareToPlay(48000, 512);
            lp.loadFactoryPreset(presetIndex(lp, "Shapeshifter"));
            auto lanes = lp.getLanes(); lanes[tf::LaneScene] = tf::Lane{ { 0, 0 } }; lp.setLanes(lanes);
            auto set = [&](const String& id, float v) { auto* q = lp.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); };
            set(ids::subLevel, 0); set(ids::click, 0); set(ids::glue, 0); set(ids::levelMatch, matchOn ? 1.f : 0.f);
            const int n = lp.getSceneCount();
            float lo = 1e9f, hi = -1e9f;
            for (int k = 0; k < n; ++k) {
                set(ids::sceneMacro, (float)k / (float)(n - 1));
                double c; auto out = run(lp, { {0.0, 36, 1.0f}, {0.46, 36, 0} }, 0.8, 256, c); // a fresh note per scene
                // both channels, same window the level matcher uses (one channel alone swings with slow unison beating)
                const float l = out.getRMSLevel(0, (int)(0.15 * 48000), (int)(0.3 * 48000)), r = out.getRMSLevel(1, (int)(0.15 * 48000), (int)(0.3 * 48000));
                const float db = Decibels::gainToDecibels(std::sqrt(0.5f * (l * l + r * r)));
                std::printf("    scene %c (match %s): %.2f dB\n", 'A' + k, matchOn ? "on" : "off", db);
                lo = std::min(lo, db); hi = std::max(hi, db);
            }
            return hi - lo;
        };
        const float off = spread(false), on = spread(true);
        std::printf("  scene loudness spread: %.1f dB without level match, %.1f dB with it\n", off, on);
        CHECK(on < 1.5f, "level match does not even out scene loudness");
    }

    // 12) crossover
    {
        // the split itself must be transparent: low + high = the input, delayed in phase only
        tf::Crossover xo; xo.set(200.0f, 48000.0f);
        double ein = 0, eout = 0;
        for (int i = 0; i < 96000; ++i) {
            float x = 0; for (int h = 1; h <= 40; ++h) x += std::sin(2.0f * MathConstants<float>::pi * 55.0f * h * i / 48000.0f) / h;
            float lo, hi; xo.tick(x, lo, hi);
            if (i >= 24000) { ein += (double)x * x; eout += (double)(lo + hi) * (lo + hi); }
        }
        std::printf("  crossover alone (saw through low+high): %.3f dB\n", 10 * std::log10(eout / ein));
        CHECK(std::abs(10 * std::log10(eout / ein)) < 0.1, "the split is not transparent");

        // a pure sine 1.6 octaves under a 200 Hz split must stay clean under maximum grit
        auto render = [](float split, float drive) {
            tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
            e.p.subLevel = 0; e.p.click = 0; e.p.glue = 0; e.p.monoBelow = 0; e.p.bite = 0; e.p.unison = 1;
            e.p.table = 5; e.p.morph = tf::Lane{ { 0, 0.0f } }; e.p.toneLowCut = 0; e.p.filterMode = tf::FilterMode::Off; // Sync at 0 = sine
            e.p.drive = tf::Lane{ { 0, drive } }; e.p.splitHz = split; e.p.punchSemis = 0; e.p.sustain = 1;
            e.noteOn(36, 1.0f);
            std::vector<float> L(48000), R(48000); e.process(L.data(), R.data(), 48000);
            auto bin = [&](double f) { double re = 0, im = 0;
                for (int i = 12000; i < 48000; ++i) { re += L[(size_t)i] * std::cos(2 * M_PI * f * i / 48000); im += L[(size_t)i] * std::sin(2 * M_PI * f * i / 48000); }
                return std::sqrt(re * re + im * im) / 18000; };
            const double f0 = 440.0 * std::pow(2.0, (36 - 69) / 12.0);
            return std::make_pair(bin(f0), bin(3 * f0)); // fundamental, 3rd harmonic
        };
        const auto clean = render(0, 0), noSplit = render(0, 1.0f), withSplit = render(200, 1.0f);
        auto db = [](double v) { return 20 * std::log10(v + 1e-12); };
        std::printf("  sine under max grit: 3rd harmonic %.0f dB below the fundamental without split, %.0f dB with a 200 Hz split\n",
                    db(noSplit.first) - db(noSplit.second), db(withSplit.first) - db(withSplit.second));
        std::printf("  fundamental vs clean: %.1f dB without split, %.1f dB with split\n", db(noSplit.first) - db(clean.first), db(withSplit.first) - db(clean.first));
        CHECK(db(withSplit.first) - db(withSplit.second) > 40, "split did not keep the low end clean under grit");
    }

    // 10) instant destroy: hosts create, load and delete instances within milliseconds
    {
        TailformProcessor src; src.loadFactoryPreset(presetIndex(src, "Shapeshifter"));
        MemoryBlock st; src.getStateInformation(st);
        const double rates[] = { 44100, 48000, 88200, 96000 };
        for (int i = 0; i < 20; ++i) {
            auto inst = std::make_unique<TailformProcessor>();
            inst->setStateInformation(st.getData(), (int)st.getSize());
            inst->prepareToPlay(rates[i % 4], 64 << (i % 4));
            if (i % 3 == 0) { std::unique_ptr<AudioProcessorEditor> e(inst->createEditor()); }
        }
        MessageManager::getInstance()->runDispatchLoopUntil(300);
        std::printf("  20 instant create/load/destroy cycles: ok\n");
    }

    // 11) the window opens at its saved size
    {
        TailformProcessor wp;
        {
            std::unique_ptr<AudioProcessorEditor> e(wp.createEditor());
            CHECK(e->getWidth() == TailformEditor::W, "editor should open at 100% by default");
            e->setSize(TailformEditor::W * 8 / 10, TailformEditor::H * 8 / 10);
        }
        MemoryBlock st; wp.getStateInformation(st);
        TailformProcessor wq; wq.setStateInformation(st.getData(), (int)st.getSize());
        std::unique_ptr<AudioProcessorEditor> e(wq.createEditor());
        std::printf("  window reopened at %d x %d (saved at 80%%: %d)\n", e->getWidth(), e->getHeight(), TailformEditor::W * 8 / 10);
        CHECK(std::abs(e->getWidth() - TailformEditor::W * 8 / 10) <= 2, "window size not restored");
    }

    // 14) texture layer
    {
        auto renderTex = [](std::function<void(tf::Params&)> setup, int note, double seconds = 1.0) {
            tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
            e.p.subLevel = 0; e.p.click = 0; e.p.glue = 0; e.p.monoBelow = 0; e.p.toneLevel = 0; e.p.bite = 0;
            e.p.drive = tf::Lane{ { 0, 0.0f } }; e.p.filterMode = tf::FilterMode::Off; e.p.punchSemis = 0; e.p.sustain = 1;
            e.p.tex.level = 0.5f; e.p.tex.fxSend = 0;
            setup(e.p);
            e.noteOn(note, 1.0f);
            std::vector<float> L((size_t)(48000 * seconds)), R(L.size()); e.process(L.data(), R.data(), (int)L.size());
            return L;
        };
        auto peakHz = [](const std::vector<float>& x, double lo, double hi) {
            std::vector<std::complex<double>> b(32768);
            for (size_t i = 0; i < b.size(); ++i) b[i] = i + 8000 < x.size() ? x[i + 8000] * (0.5 - 0.5 * std::cos(2 * M_PI * (double)i / 32767)) : 0.0;
            tf::fft(b, false);
            double best = 0, bestHz = 0;
            for (size_t k = 1; k < b.size() / 2; ++k) { const double hz = (double)k * 48000 / 32768; if (hz < lo || hz > hi) continue;
                if (std::abs(b[k]) > best) { best = std::abs(b[k]); bestHz = hz; } }
            return bestHz;
        };
        auto bandDb = [](const std::vector<float>& x, double lo, double hi) {
            std::vector<std::complex<double>> b(32768);
            for (size_t i = 0; i < b.size(); ++i) b[i] = i + 8000 < x.size() ? x[i + 8000] * (0.5 - 0.5 * std::cos(2 * M_PI * (double)i / 32767)) : 0.0;
            tf::fft(b, false); double acc = 0; int n = 0;
            for (size_t k = 1; k < b.size() / 2; ++k) { const double hz = (double)k * 48000 / 32768; if (hz >= lo && hz <= hi) { acc += std::norm(b[k]); ++n; } }
            return 10 * std::log10(acc / std::max(1, n) + 1e-30);
        };
        const char* names[] = { "", "sine", "square", "saw", "noise", "wavetable" };
        for (int src = 1; src <= 5; ++src) {
            auto x = renderTex([src](tf::Params& p) { p.tex.source = (tf::TexSource)src; }, 45);
            float pk = 0; bool fin = true; for (float v : x) { fin &= std::isfinite(v); pk = std::max(pk, std::abs(v)); }
            std::printf("  texture source %-9s peak %.2f\n", names[src], pk);
            CHECK(fin && pk > 0.05f && pk < 2.0f, "texture source renders badly");
        }
        const double plain = peakHz(renderTex([](tf::Params& p) { p.tex.source = tf::TexSource::Sine; }, 45), 50, 400);
        const double shifted = peakHz(renderTex([](tf::Params& p) { p.tex.source = tf::TexSource::Sine; p.tex.shiftHz = 37; }, 45), 50, 400);
        std::printf("  frequency shift: sine at %.1f Hz -> %.1f Hz with +37 Hz shift\n", plain, shifted);
        CHECK(std::abs(plain - 110) < 2 && std::abs((shifted - plain) - 37) < 3, "frequency shifter not moving partials up by Hz");
        const double fixedA = peakHz(renderTex([](tf::Params& p) { p.tex.source = tf::TexSource::Sine; p.tex.pitch = tf::TexPitch::Fixed; p.tex.root = 57; }, 40), 50, 1000);
        const double fixedB = peakHz(renderTex([](tf::Params& p) { p.tex.source = tf::TexSource::Sine; p.tex.pitch = tf::TexPitch::Fixed; p.tex.root = 57; }, 47), 50, 1000);
        std::printf("  fixed pitch (A3) under two different notes: %.1f Hz, %.1f Hz\n", fixedA, fixedB);
        CHECK(std::abs(fixedA - 220) < 2 && std::abs(fixedB - 220) < 2, "fixed-root texture followed the note");
        auto metal = renderTex([](tf::Params& p) { p.tex.source = tf::TexSource::Noise; p.tex.pitch = tf::TexPitch::Fixed; p.tex.root = 45;
                                                  p.tex.reso = tf::ResoMode::Metal; p.tex.resoMix = 1; p.tex.resoDecay = 0.8f; }, 36, 1.5);
        const double m1 = peakHz(metal, 80, 160), m2 = peakHz(metal, 250, 350), m3 = peakHz(metal, 520, 670);
        std::printf("  metal resonators on noise at A2: %.0f, %.0f, %.0f Hz (bar modes 110, 303, 594)\n", m1, m2, m3);
        CHECK(std::abs(m1 - 110) < 4 && std::abs(m2 - 303) < 6 && std::abs(m3 - 594) < 10, "metal resonators not at bar-mode ratios");
        auto lp = renderTex([](tf::Params& p) { p.tex.source = tf::TexSource::Noise; p.tex.fxSend = 1;
                                               p.filterMode = tf::FilterMode::LowPass24; p.filterHz = tf::Lane{ { 0, 400 } }; p.filterQ = 0.7f; p.toneLevel = 0.001f; }, 36);
        const double below = bandDb(lp, 100, 300), above = bandDb(lp, 3000, 6000);
        std::printf("  low-pass 24 at 400 Hz on noise: %.0f dB less above 3 kHz than below 300 Hz\n", below - above);
        CHECK(below - above > 50, "low-pass 24 is not filtering");

        // plugin side: sample load, generate (level by ear), undo, state
        TailformProcessor tp; tp.prepareToPlay(48000, 256);
        auto f = outDir.getChildFile("tex_noise.wav");
        {
            std::vector<float> x(48000 * 2); Random r(3); float lpz = 0; for (auto& v : x) { lpz += 0.3f * (r.nextFloat() * 2 - 1 - lpz); v = lpz; }
            AudioBuffer<float> b(1, (int)x.size()); b.copyFrom(0, 0, x.data(), (int)x.size());
            f.deleteFile(); WavAudioFormat wav; std::unique_ptr<OutputStream> os = std::make_unique<FileOutputStream>(f);
            auto w = wav.createWriterFor(os, AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(1).withBitsPerSample(24));
            if (w) w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
        }
        String msg; CHECK(tp.loadTextureSample(f, msg), "texture sample failed to load"); std::printf("  texture sample: %s\n", msg.toRawUTF8());
        const auto desc = tp.generateTexture();
        std::printf("  generate: %s, resonators=%d\n", desc.toRawUTF8(), (int)tp.apvts.getRawParameterValue(ids::texReso)->load());
        {
            auto set = [&](const String& id, float v) { auto* q = tp.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); };
            set(ids::subLevel, 0); set(ids::click, 0); set(ids::glue, 0);
            const float texLevel = tp.apvts.getRawParameterValue(ids::texLevel)->load();
            auto level = [&](bool texOn, bool bodyOn) {
                set(ids::texLevel, texOn ? texLevel : 0.0f); set(ids::toneLevel, bodyOn ? 0.5f : 0.0f);
                double c; auto out = run(tp, { {0.0, 36, 1.0f}, {2.0, 36, 0} }, 2.2, 256, c);
                const float l = out.getRMSLevel(0, 4800, 91200), r = out.getRMSLevel(1, 4800, 91200);
                return Decibels::gainToDecibels(std::sqrt(0.5f * (l * l + r * r)));
            };
            set(ids::toneLevel, 0.5f);
            const float bodyDb = level(false, true), texDb = level(true, false);
            std::printf("  generated texture sits %.1f dB under the body (target 6)\n", bodyDb - texDb);
            CHECK(std::abs((bodyDb - texDb) - 6.0f) < 2.0f, "generate did not set a sensible texture level");
            set(ids::texLevel, texLevel);
        }
        const float before = tp.apvts.getRawParameterValue(ids::texShift)->load();
        tp.randomizeTexture();
        tp.undoTexture();
        CHECK(std::abs(tp.apvts.getRawParameterValue(ids::texShift)->load() - before) < 1e-3f, "undo did not restore the texture");
        MemoryBlock st; tp.getStateInformation(st);
        TailformProcessor tq; tq.setStateInformation(st.getData(), (int)st.getSize());
        CHECK(tq.hasTextureSample() && tq.textureSampleName == tp.textureSampleName, "texture sample lost in state");
        f.deleteFile();
    }

    // 15) analog + FX
    {
        auto render = [](std::function<void(tf::Params&)> setup, double offAt, double seconds, int note = 36) {
            tf::Engine e; e.prepare(48000); e.setTransport(120, false, 0);
            e.p.click = 0; e.p.glue = 0; e.p.monoBelow = 0; e.p.punchSemis = 0; e.p.sustain = 1; e.p.release = 0.05f;
            setup(e.p);
            e.noteOn(note, 1.0f);
            std::vector<float> L((size_t)(48000 * seconds)), R(L.size());
            const int off = (int)(offAt * 48000);
            e.process(L.data(), R.data(), off); e.noteOff(note);
            e.process(L.data() + off, R.data() + off, (int)L.size() - off);
            return std::make_pair(L, R);
        };
        auto rms = [](const std::vector<float>& x, double a, double b) { double acc = 0; int n = 0;
            for (size_t i = (size_t)(a * 48000); i < (size_t)(b * 48000) && i < x.size(); ++i) { acc += (double)x[i] * x[i]; ++n; }
            return 10 * std::log10(acc / std::max(1, n) + 1e-30); };
        auto allFx = [](tf::Params& p) {
            p.fx.phaserMode = tf::PhaserMode::Free; p.fx.phaserMix = 1; p.fx.phaserFeedback = 0.8f;
            p.fx.chorusMix = 1; p.fx.spaceMix = 1; p.fx.spaceDecay = 6;
            p.analogSat = tf::AnalogSat::Tape; p.analogAmount = 1;
        };
        // the sub never goes through saturation / phaser / chorus / space
        const auto dry = render([](tf::Params& p) { p.toneLevel = 0; }, 0.8, 2.0);
        const auto wet = render([&](tf::Params& p) { p.toneLevel = 0; allFx(p); }, 0.8, 2.0);
        double d = 0, e = 0; for (size_t i = 0; i < dry.first.size(); ++i) { d += std::pow(dry.first[i] - wet.first[i], 2); e += std::pow(dry.first[i], 2); }
        std::printf("  sub with every FX + saturation on vs off: %.0f dB difference\n", 10 * std::log10(d / e + 1e-30));
        CHECK(10 * std::log10(d / e + 1e-30) < -100, "FX or saturation touched the sub");
        // space leaves a tail; ducking keeps it down under the note
        const auto noSpace = render([](tf::Params& p) { p.subLevel = 0; }, 0.8, 2.5);
        const auto space = render([](tf::Params& p) { p.subLevel = 0; p.fx.spaceMix = 1; p.fx.spaceDecay = 4; p.fx.spaceDuck = 1; }, 0.8, 2.5);
        std::printf("  space tail 0.5 s after release: %.0f dB (dry: %.0f dB)\n", rms(space.first, 1.3, 1.6), rms(noSpace.first, 1.3, 1.6));
        CHECK(rms(space.first, 1.3, 1.6) > rms(noSpace.first, 1.3, 1.6) + 40, "space has no tail");
        auto wetOnly = [&](const std::pair<std::vector<float>, std::vector<float>>& a, const std::pair<std::vector<float>, std::vector<float>>& b, double t0, double t1) {
            std::vector<float> x(a.first.size()); for (size_t i = 0; i < x.size(); ++i) x[i] = a.first[i] - b.first[i]; return rms(x, t0, t1); };
        const auto ducked = render([](tf::Params& p) { p.subLevel = 0; p.fx.spaceMix = 1; p.fx.spaceDecay = 4; p.fx.spaceDuck = 1; }, 0.8, 1.2);
        const auto unducked = render([](tf::Params& p) { p.subLevel = 0; p.fx.spaceMix = 1; p.fx.spaceDecay = 4; p.fx.spaceDuck = 0; }, 0.8, 1.2);
        std::printf("  reverb under the held note: %.1f dB with duck, %.1f dB without\n", wetOnly(ducked, noSpace, 0.4, 0.75), wetOnly(unducked, noSpace, 0.4, 0.75));
        CHECK(wetOnly(ducked, noSpace, 0.4, 0.75) < wetOnly(unducked, noSpace, 0.4, 0.75) - 6, "ducking does not hold the reverb down");
        // drift: two notes land on slightly different pitches
        auto pitchOf = [](const std::vector<float>& x) { double zc = 0; int n = 0; double last = -1;
            for (size_t i = 24000; i + 1 < 48000 && i + 1 < x.size(); ++i) if (x[i] <= 0 && x[i + 1] > 0) { const double t = (double)i + x[i] / (x[i] - x[i + 1]); if (last >= 0) { zc += t - last; ++n; } last = t; }
            return n ? 48000.0 / (zc / n) : 0.0; };
        const auto a1 = render([](tf::Params& p) { p.toneLevel = 0; p.analogDrift = 1; }, 1.0, 1.0);
        tf::Engine dummy; (void)dummy;
        const double f1 = pitchOf(a1.first), f0 = pitchOf(render([](tf::Params& p) { p.toneLevel = 0; }, 1.0, 1.0).first);
        std::printf("  analog drift: note at %.2f Hz vs %.2f Hz without drift (%.1f cents)\n", f1, f0, 1200 * std::log2(f1 / f0));
        CHECK(std::abs(1200 * std::log2(f1 / f0)) > 0.1 && std::abs(1200 * std::log2(f1 / f0)) < 15, "drift out of range");
        // EQ
        const auto eqOff = render([](tf::Params& p) { (void)p; }, 1.0, 1.0);
        const auto eqLow = render([](tf::Params& p) { p.fx.eqLowGain = 12; p.fx.eqLowFreq = 200; }, 1.0, 1.0);
        std::printf("  EQ +12 dB low shelf: %.1f dB louder\n", rms(eqLow.first, 0.3, 0.9) - rms(eqOff.first, 0.3, 0.9));
        CHECK(rms(eqLow.first, 0.3, 0.9) - rms(eqOff.first, 0.3, 0.9) > 8, "EQ low shelf does nothing");
        // everything at once stays finite
        const auto all = render([&](tf::Params& p) { allFx(p); p.analogDrift = 1; p.fx.eqHighCut = 1000; p.fx.eqMidGain = 12; p.fx.phaserFeedback = -0.95f; }, 1.0, 3.0);
        bool fin = true; float pk = 0; for (float v : all.first) { fin &= std::isfinite(v); pk = std::max(pk, std::abs(v)); }
        CHECK(fin && pk < 8, "FX blew up at extreme settings");
    }

    // 13) editor automation (like pluginval): random values for every parameter from another thread
    //     while the editor is open, the message loop runs, and audio is processed
    {
        TailformProcessor ap; ap.prepareToPlay(48000, 128);
        ap.loadFactoryPreset(presetIndex(ap, "Shapeshifter"));
        std::unique_ptr<AudioProcessorEditor> ed(ap.createEditor());
        ed->addToDesktop(0); ed->setVisible(true);
        std::atomic<bool> stop { false };
        std::thread automator([&] {
            Random r(1234);
            auto& params = ap.getParameters();
            AudioBuffer<float> buf(2, 128); MidiBuffer m; int k = 0;
            while (!stop) {
                for (int i = 0; i < 8; ++i) params[r.nextInt(params.size())]->setValueNotifyingHost(r.nextFloat());
                m.clear();
                if (k % 20 == 0) m.addEvent(MidiMessage::noteOn(1, 30 + r.nextInt(30), r.nextFloat()), 0);
                if (k % 20 == 15) m.addEvent(MidiMessage::allNotesOff(1), 0);
                ap.processBlock(buf, m); ++k;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });
        for (int i = 0; i < 150; ++i) MessageManager::getInstance()->runDispatchLoopUntil(20);
        stop = true; automator.join();
        MessageManager::getInstance()->runDispatchLoopUntil(100);
        ed->removeFromDesktop();
        std::printf("  editor automation (random parameter changes from another thread for 3 s): no crash\n");
    }

    // 5) click storm, with a fake DAW audio thread calling processBlock the whole time
    {
        TailformProcessor cp; cp.prepareToPlay(48000, 256);
        cp.loadFactoryPreset(presetIndex(cp, "Shapeshifter"));
        std::atomic<bool> stop { false };
        std::thread audio([&] {
            AudioBuffer<float> buf(2, 256); MidiBuffer m; int k = 0;
            while (!stop) {
                m.clear();
                if (k % 40 == 0) m.addEvent(MidiMessage::noteOn(1, 36 + (k / 40) % 5, 0.9f), 0);
                if (k % 40 == 30) m.addEvent(MidiMessage::noteOff(1, 36 + (k / 40) % 5), 0);
                cp.processBlock(buf, m); ++k;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        });
        std::unique_ptr<AudioProcessorEditor> ed(cp.createEditor());
        ed->addToDesktop(0); // plain window: headless X servers have no window manager
        ed->setVisible(true);
        auto pump = [] { MessageManager::getInstance()->runDispatchLoopUntil(15); };
        const auto LB = ModifierKeys::leftButtonModifier, RB = ModifierKeys::rightButtonModifier;
        int64 tms = Time::currentTimeMillis();
        auto send = [&](ComponentPeer* pr, Point<float> pos, ModifierKeys mods) {
            pr->handleMouseEvent(MouseInputSource::InputSourceType::mouse, pos, mods,
                                 MouseInputSource::defaultPressure, MouseInputSource::defaultOrientation, tms);
            tms += 30;
        };
        int popupClicks = 0;
        auto handlePopups = [&](int before) {
            pump();
            auto& d = Desktop::getInstance();
            if (d.getNumComponents() > before) {
                if (auto* pop = d.getComponent(d.getNumComponents() - 1); pop != nullptr && pop->getPeer() != nullptr) {
                    const auto c = pop->getLocalBounds().getCentre().toFloat();
                    send(pop->getPeer(), c, ModifierKeys()); send(pop->getPeer(), c, LB); send(pop->getPeer(), c, ModifierKeys());
                    ++popupClicks; pump();
                }
            }
            PopupMenu::dismissAllActiveMenus(); pump();
        };
        auto click = [&](Point<float> pos, ModifierKeys button) {
            auto* peer = ed->getPeer();
            const int before = Desktop::getInstance().getNumComponents();
            send(peer, pos, ModifierKeys()); send(peer, pos, button); send(peer, pos, ModifierKeys());
            handlePopups(before);
        };
        // find controls by what they show
        std::function<void(Component*, std::function<void(Component*)>)> walk = [&](Component* c, std::function<void(Component*)> fn) {
            fn(c); for (auto* ch : c->getChildren()) walk(ch, fn);
        };
        auto rectOf = [&](Component* c) { return ed->getLocalArea(c, c->getLocalBounds()).toFloat(); };
        FlowStrip* strip = nullptr;
        TextButton* gritTab = nullptr; Slider* punch = nullptr; ComboBox* modeBox = nullptr; std::vector<TextButton*> pageTabs;
        std::vector<Rectangle<float>> skip, tabs;
        walk(ed.get(), [&](Component* c) {
            if (auto* b = dynamic_cast<TextButton*>(c)) {
                const auto t = b->getButtonText();
                if (t == "GRIT" && b->getRadioGroupId() == 77) gritTab = b;
                if (b->getRadioGroupId() == 77 || b->getRadioGroupId() == 88) tabs.push_back(rectOf(b));
                if (b->getRadioGroupId() == 88 && b->isVisible()) pageTabs.push_back(b);
                if (t == "IMPORT" || t == "SAVE" || t.startsWith("LOAD")) skip.push_back(rectOf(b).expanded(2)); // open OS file dialogs
            }
            if (auto* fs = dynamic_cast<FlowStrip*>(c)) strip = fs;
            if (auto* k = dynamic_cast<Knob*>(c)) if (k->name.getText() == "PUNCH" && punch == nullptr) punch = &k->slider;
            if (auto* cb = dynamic_cast<ChoiceBox*>(c)) if (cb->name.getText() == "MODE" && modeBox == nullptr && cb->isShowing()) modeBox = &cb->box;
        });
        CHECK(gritTab && punch && modeBox, "could not find controls to test");
        if (gritTab && punch && modeBox) {
            // prove that clicks actually land
            click(rectOf(gritTab).getCentre(), LB);
            CHECK(gritTab->getToggleState(), "click on the GRIT tab did not switch it");
            const float before = cp.apvts.getRawParameterValue(ids::punch)->load();
            const auto pc = rectOf(punch).getCentre();
            send(ed->getPeer(), pc, ModifierKeys()); send(ed->getPeer(), pc, LB);
            for (int k = 1; k <= 8; ++k) send(ed->getPeer(), pc.translated(0, -8.0f * k), LB);
            send(ed->getPeer(), pc.translated(0, -64), ModifierKeys()); pump();
            CHECK(std::abs(cp.apvts.getRawParameterValue(ids::punch)->load() - before) > 0.5f, "dragging the Punch knob did not change it");
            const int popupsBefore = popupClicks;
            click(rectOf(modeBox).getCentre(), LB);
            CHECK(popupClicks > popupsBefore, "clicking a dropdown did not open its menu");
        }
        CHECK(strip != nullptr, "flow strip not found");
        if (strip != nullptr) {
            // the strip: drag PHASER to the front, toggle GRIT's dot, click SPACE to jump to its page
            auto at = [&](int id, float dx = 0.0f) { auto r = strip->itemBounds(id); return ed->getLocalPoint(strip, r.getCentre().translated(dx, 0.0f)); };
            const auto from = at(tf::BlkPhaser), to = ed->getLocalPoint(strip, strip->itemBounds(tf::BlkGritA).getPosition().translated(4.0f, 10.0f));
            send(ed->getPeer(), from, ModifierKeys()); send(ed->getPeer(), from, LB);
            for (int k = 1; k <= 12; ++k) send(ed->getPeer(), from + (to - from) * ((float)k / 12.0f), LB);
            send(ed->getPeer(), to, ModifierKeys()); pump();
            const auto ord = tf::decodeChain((int)std::lround(cp.apvts.getRawParameterValue("chainOrder")->load()));
            CHECK(ord[0] == tf::BlkPhaser, "dragging PHASER to the front did not reorder the chain");
            const float gritOn = cp.apvts.getRawParameterValue("onGrit")->load();
            const auto dot = ed->getLocalPoint(strip, strip->itemBounds(tf::BlkGritA).getPosition().translated(11.0f, strip->itemBounds(tf::BlkGritA).getHeight() * 0.5f));
            click(dot, LB);
            CHECK(std::abs(cp.apvts.getRawParameterValue("onGrit")->load() - gritOn) > 0.5f, "clicking GRIT's dot did not switch it");
            click(dot, LB);
            click(at(tf::BlkSpace), LB);
            bool onFx = false; for (auto* t : pageTabs) if (t->getButtonText() == "FX") onFx = t->getToggleState();
            CHECK(onFx, "clicking SPACE did not jump to the FX page");
            if (auto* prm = cp.apvts.getParameter("chainOrder")) prm->setValueNotifyingHost(0.0f);
            std::printf("strip: drag reorders, dot toggles, click jumps\n");
        }
        int clicks = 0;
        CHECK(pageTabs.size() >= 2, "page tabs not found");
        for (int pass = 0; pass < 2 * (int)pageTabs.size(); ++pass) {   // every page, at 100% and at 70% window size
            if (!pageTabs.empty()) { pageTabs[(size_t)pass % pageTabs.size()]->triggerClick(); pump(); }
            const float sc = (float)ed->getWidth() / (float)TailformEditor::W;
            auto scaled = [&](Rectangle<float> r) { return r; };
            std::vector<Point<float>> deferred;
            const int w = ed->getWidth(), h = ed->getHeight();
            for (int y = 8; y < h; y += 23)
                for (int x = 8; x < w; x += 29) {
                    const Point<float> pt((float)x, (float)y);
                    bool skipIt = false; for (auto& r : skip) skipIt |= scaled(r).contains(pt);
                    if (skipIt) continue;
                    bool isTab = false; for (auto& r : tabs) isTab |= r.contains(pt);
                    if (isTab) { deferred.push_back(pt); continue; } // tabs last, or the sweep skips other pages
                    click(pt, LB); ++clicks;
                }
            for (int x = 40; x < w; x += 61) {          // drags across knobs and curves
                const float y = (float)h * 0.72f;
                send(ed->getPeer(), { (float)x, y }, ModifierKeys()); send(ed->getPeer(), { (float)x, y }, LB);
                for (int k = 1; k <= 6; ++k) send(ed->getPeer(), { (float)x + k * 3.0f, y - k * 9.0f }, LB);
                send(ed->getPeer(), { (float)x + 18, y - 54 }, ModifierKeys()); pump();
            }
            for (int x = 80; x < w * 2 / 3; x += 47) {  // double-clicks and right-clicks in the curve editor
                const Point<float> pos((float)x, (float)h * 0.28f);
                click(pos, LB); click(pos, LB); click(pos, RB);
            }
            for (auto& pt : deferred) { click(pt, LB); ++clicks; }
            if (pass + 1 != (int)pageTabs.size()) continue; // resize once every page has been swept at full size
            ed->setSize(TailformEditor::W * 7 / 10, TailformEditor::H * 7 / 10); pump();
            // rects were measured at the old size: rescale them for the next pass
            const float k = (float)ed->getWidth() / ((float)TailformEditor::W * sc);
            for (auto& r : skip) r = r.transformedBy(AffineTransform::scale(k));
            for (auto& r : tabs) r = r.transformedBy(AffineTransform::scale(k));
        }
        for (int i = 0; i < (int)cp.factory().size(); ++i) { cp.loadFactoryPreset(i); pump(); }
        stop = true; audio.join();
        std::printf("click storm: %d clicks + drags, %d clicks inside opened menus, audio thread running, no crash\n", clicks, popupClicks);
        CHECK(popupClicks > 3, "menus never opened during the storm");
        ed->removeFromDesktop();
    }

    std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
