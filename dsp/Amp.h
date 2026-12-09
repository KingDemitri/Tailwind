// Tailform — AMP block: noise gate -> preamp (per amp type) -> tone stack -> power amp with sag -> speaker cabinet.
// Bass amps and guitar amps both: a clean bass amp, a rock bass head, a bass DI drive, a crunchy British amp, high gain.
// Cabinets are impulse responses: five built in (made here from filter models), or any IR file.
#pragma once
#include "Grit.h"
#include "Convolver.h"

namespace tf {

enum class AmpType { CleanBass = 0, RockBass, BassDrive, Crunch, HiGain, Count };
constexpr int NumAmpTypes = (int)AmpType::Count;
enum class CabType { Off = 0, Bass1x15, Bass8x10, Closed4x12, Open1x12, Bright2x10, Custom, Count };

struct AmpParams
{
    AmpType type = AmpType::RockBass;
    float gain = 0.5f, bass = 0.0f, mid = 0.0f, treble = 0.0f; // tone in dB
    float sag = 0.3f, gateDb = -90.0f, gateRelease = 0.08f;    // gate threshold -90 = off
    CabType cab = CabType::Bass8x10; float cabMix = 1.0f;
};

// built-in cabinet IRs, generated from filter models (resonance, cone breakup, roll-off, a little back-wave)
inline std::vector<float> builtinCabIR(CabType c, float sr)
{
    struct Band { int type; float f, q, db; }; // Biquad types: 0 low shelf, 1 bell, 2 high shelf, 3 low-pass, 4 high-pass
    std::vector<Band> bands;
    float backDelayMs = 0.0f, backGain = 0.0f;
    switch (c) {
        case CabType::Bass1x15:   bands = { {4, 42, 0.9f, 0}, {1, 75, 1.2f, 4}, {1, 800, 1.0f, -4}, {3, 2600, 0.7f, 0}, {3, 3200, 0.6f, 0} }; break;
        case CabType::Bass8x10:   bands = { {4, 50, 0.8f, 0}, {1, 90, 1.0f, 3}, {1, 500, 1.2f, -3}, {1, 2500, 1.5f, 4}, {3, 5000, 0.7f, 0}, {3, 5500, 0.6f, 0} }; break;
        case CabType::Closed4x12: bands = { {4, 85, 1.1f, 0}, {1, 120, 1.4f, 4}, {1, 450, 1.0f, -3}, {1, 2600, 1.6f, 5}, {1, 6500, 4.0f, -8}, {3, 5200, 0.7f, 0}, {3, 5600, 0.6f, 0} };
                                  backDelayMs = 0.0f; break;
        case CabType::Open1x12:   bands = { {4, 70, 0.8f, 0}, {1, 110, 1.0f, 2}, {1, 1800, 1.2f, 3}, {3, 6000, 0.7f, 0}, {3, 6500, 0.6f, 0} };
                                  backDelayMs = 0.6f; backGain = -0.3f; break;
        case CabType::Bright2x10: bands = { {4, 60, 0.8f, 0}, {1, 3500, 1.2f, 4}, {3, 7000, 0.7f, 0}, {3, 7500, 0.6f, 0} }; break;
        default: return { 1.0f };
    }
    const int n = (int)(0.04f * sr); // 40 ms
    std::vector<float> ir((size_t)n, 0.0f);
    std::vector<Biquad> fs(bands.size());
    for (size_t i = 0; i < bands.size(); ++i) {
        auto& b = bands[i];
        if (b.type == 4) { // high-pass (RBJ)
            const float w = 2.0f * (float)M_PI * b.f / sr, cw = std::cos(w), al = std::sin(w) / (2 * b.q), a0 = 1 + al;
            fs[i].b0 = (1 + cw) / 2 / a0; fs[i].b1 = -(1 + cw) / a0; fs[i].b2 = (1 + cw) / 2 / a0; fs[i].a1 = -2 * cw / a0; fs[i].a2 = (1 - al) / a0;
        } else fs[i].set(b.type, b.f, b.q, b.db, sr);
    }
    const int back = (int)(backDelayMs * 0.001f * sr);
    for (int i = 0; i < n; ++i) {
        float x = i == 0 ? 1.0f : 0.0f;
        if (back > 0 && i == back) x += backGain;
        for (auto& f : fs) x = f.tick(x);
        ir[(size_t)i] = x * (i > n - 200 ? (float)(n - i) / 200.0f : 1.0f); // fade out the end
    }
    return ir;
}

// scale an IR so it keeps a bass sound's loudness (energy between 60 Hz and 4 kHz, log-weighted)
inline void normaliseCabIR(std::vector<float>& ir, float sr)
{
    double acc = 0; int cnt = 0;
    for (float f = 60.0f; f < 4000.0f; f *= 1.12f) {
        std::complex<double> h = 0;
        for (size_t i = 0; i < ir.size(); ++i) h += (double)ir[i] * std::polar(1.0, -2.0 * M_PI * f * (double)i / sr);
        acc += std::norm(h); ++cnt;
    }
    const double g = acc > 0 ? 1.0 / std::sqrt(acc / cnt) : 1.0;
    for (auto& v : ir) v = (float)(v * g);
}

class AmpUnit
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        trimTable();
        for (auto& c : ch) {
            c.in.set(30.0f, sr); c.tight.set(400.0f, sr); c.inter.set(6000.0f, sr); c.post.set(9000.0f, sr);
            for (auto& o : c.os) o.prepare(sr);
            c.dc.set(sr);
        }
        static const float cabTrimDb[(int)CabType::Custom] = { 0.0f, -2.5f, 0.2f, 2.3f, 1.8f, 1.0f }; // measured on a bass in the engine
        for (int t = 1; t < (int)CabType::Custom; ++t) {
            auto ir = builtinCabIR((CabType)t, sr); normaliseCabIR(ir, sr);
            for (auto& v : ir) v *= std::pow(10.0f, cabTrimDb[t] / 20.0f);
            builtin[(size_t)t] = ConvIR::make(ir);
        }
        toneKey = -1e9f;
        reset();
    }
    void reset()
    {
        for (auto& c : ch) {
            c.in.reset(); c.tight.reset(); c.inter.reset(); c.post.reset(); c.dc.reset();
            for (auto& b : c.tone) b.reset();
            for (auto& o : c.os) o.reset();
            c.conv.reset(); c.sag = 0;
        }
        gateEnv = 0; gateGain = 1;
    }

    std::atomic<const ConvIR*> customIR { nullptr }; // owner keeps it alive

    void process(const AmpParams& a, float& l, float& r, bool hq)
    {
        // gate: opens fast, closes over the release time (tight metal stops)
        if (a.gateDb > -89.0f) {
            const float lvl = std::max(std::abs(l), std::abs(r));
            gateEnv = lvl > gateEnv ? lvl : gateEnv + (lvl - gateEnv) * (1.0f - std::exp(-1.0f / (0.01f * sr)));
            const float open = gateEnv > std::pow(10.0f, a.gateDb / 20.0f) ? 1.0f : 0.0f;
            const float c = open > gateGain ? 1.0f - std::exp(-1.0f / (0.0005f * sr)) : 1.0f - std::exp(-1.0f / (std::max(a.gateRelease, 0.005f) * sr));
            gateGain += (open - gateGain) * c;
            l *= gateGain; r *= gateGain;
        }
        const float key = a.bass * 7.0f + a.mid * 131.0f + a.treble * 1777.0f + (float)(int)a.type * 31337.0f;
        if (key != toneKey) setTone(a);
        l = runChan(0, a, l, hq); r = runChan(1, a, r, hq);
    }

private:
    struct Chan {
        OnePole in, tight, inter, post; DCBlock dc;
        std::array<Biquad, 3> tone;
        std::array<Os4, 3> os;
        Convolver conv; float sag = 0;
    };

    void setTone(const AmpParams& a)
    {
        toneKey = a.bass * 7.0f + a.mid * 131.0f + a.treble * 1777.0f + (float)(int)a.type * 31337.0f;
        static const float midHz[NumAmpTypes] = { 500, 700, 800, 650, 750 };
        for (auto& c : ch) {
            c.tone[0].set(0, 100.0f, 0.707f, a.bass, sr);
            c.tone[1].set(1, midHz[(int)a.type], 0.7f, a.mid, sr);
            c.tone[2].set(2, 3000.0f, 0.707f, a.treble, sr);
        }
    }

    template <typename F> float stage(Chan& c, int i, float x, bool hq, F&& f) { return hq ? c.os[(size_t)i].run(x, f) : f(x); }

    float runChan(int ci, const AmpParams& a, float x, bool hq)
    {
        Chan& c = ch[(size_t)ci];
        const float g = std::clamp(a.gain, 0.0f, 1.0f);
        float y = c.in.hp(x);
        switch (a.type) {
            case AmpType::CleanBass: { // one warm tube stage, lots of headroom
                const float k = 1.0f + 5.0f * g, n = 1.0f / std::tanh(k);
                y = stage(c, 0, y, hq, [k, n](float v) { return std::tanh(k * v + 0.1f) * n - std::tanh(0.1f) * n; });
                y = c.inter.lp(y);
                break;
            }
            case AmpType::RockBass: { // two stages, a mid push, grinds when pushed
                const float k1 = 1.0f + 12.0f * g, k2 = 1.0f + 6.0f * g;
                y = stage(c, 0, y, hq, [k1](float v) { return std::tanh(k1 * v) / std::tanh(k1); });
                y = c.inter.lp(y);
                y = stage(c, 1, y, hq, [k2](float v) { return (std::tanh(k2 * v + 0.15f) - std::tanh(0.15f)) / std::tanh(k2); });
                break;
            }
            case AmpType::BassDrive: { // DI-style: the lows stay clean underneath, the rest grinds (blend)
                const float lows = c.tight.lp(y), highs = y - lows;
                const float k = 1.0f + 40.0f * g * g, n = 1.0f / std::tanh(k);
                const float d = stage(c, 0, highs * 1.5f, hq, [k, n](float v) { return std::tanh(k * v) * n; });
                y = lows + 0.7f * c.inter.lp(d);
                break;
            }
            case AmpType::Crunch: { // British: tight low end into two stages
                const float h = c.tight.hp(y) + 0.4f * c.tight.z;
                const float k1 = 1.0f + 30.0f * g, k2 = 1.0f + 8.0f * g;
                y = stage(c, 0, h, hq, [k1](float v) { return std::tanh(k1 * v) / std::tanh(k1); });
                y = c.inter.lp(y);
                y = stage(c, 1, y, hq, [k2](float v) { return std::tanh(k2 * v) / std::tanh(k2); });
                break;
            }
            case AmpType::HiGain: { // boost-tightened, three stages: modern metal
                const float h = c.tight.hp(y) + 0.15f * c.tight.z;
                const float k1 = 4.0f + 40.0f * g, k2 = 3.0f + 20.0f * g, k3 = 2.0f + 6.0f * g;
                y = stage(c, 0, h, hq, [k1](float v) { return std::tanh(k1 * v) / std::tanh(k1); });
                y = c.inter.lp(y);
                y = stage(c, 1, y, hq, [k2](float v) { return (std::tanh(k2 * v + 0.2f) - std::tanh(0.2f)) / std::tanh(k2); });
                y = stage(c, 2, y, hq, [k3](float v) { return std::tanh(k3 * v) / std::tanh(k3); });
                break;
            }
            case AmpType::Count: break;
        }
        y = c.dc.tick(y);
        for (auto& b : c.tone) y = b.tick(y);
        // power amp: sag pulls the level down under load, then soft clipping
        const float lvl = std::abs(y);
        c.sag += (lvl - c.sag) * (lvl > c.sag ? 1.0f - std::exp(-1.0f / (0.005f * sr)) : 1.0f - std::exp(-1.0f / (0.12f * sr)));
        y = std::tanh(1.3f * y / (1.0f + a.sag * c.sag)) / std::tanh(1.3f);
        static const float typeTrimDb[NumAmpTypes] = { 1.7f, 1.9f, -2.3f, 1.2f, -1.6f }; // measured in the engine (see the test)
        y = c.post.lp(y) * trimFor(a.type, g) * (calibrating ? 1.0f : std::pow(10.0f, typeTrimDb[(int)a.type] / 20.0f));
        // cabinet
        const ConvIR* ir = a.cab == CabType::Custom ? customIR.load(std::memory_order_acquire)
                         : a.cab == CabType::Off ? nullptr : builtin[(size_t)a.cab].get();
        if (ir != nullptr && a.cabMix > 0.0f) {
            const float wet = c.conv.tick(*ir, y);
            y += (wet - y) * std::clamp(a.cabMix, 0.0f, 1.0f);
        }
        return y;
    }

    // loudness matching against the input level, across amp types and gain (measured once)
    static constexpr int TrimSteps = 11;
    using TrimTable = std::array<std::array<float, TrimSteps>, NumAmpTypes>;
    bool calibrating = false;
    float trimFor(AmpType t, float v) const
    {
        if (calibrating) return 1.0f;
        const auto& tab = trimTable();
        if (!(v >= 0.0f)) return 1.0f; // NaN-safe
        const float x = std::clamp(v, 0.0f, 1.0f) * 10.0f;
        const int i = std::min((int)x, TrimSteps - 2); const float f = x - (float)i;
        return tab[(size_t)t][(size_t)i] + (tab[(size_t)t][(size_t)i + 1] - tab[(size_t)t][(size_t)i]) * f;
    }
public:
    static const TrimTable& trimTable()
    {
        static const TrimTable table = [] {
            TrimTable tt {};
            const float rate = 48000.0f;
            std::vector<float> x(9600);
            for (size_t i = 0; i < x.size(); ++i) {
                float v = 0; for (int h = 1; h < 40; ++h) v += std::sin(2.0f * (float)M_PI * 110.0f * (float)h * (float)i / rate) / (float)h;
                x[i] = 0.2f * v; // about the level the top path runs at after the note envelope
            }
            double inAcc = 0; for (size_t i = 2400; i < x.size(); ++i) inAcc += (double)x[i] * x[i];
            const float inRms = (float)std::sqrt(inAcc / (double)(x.size() - 2400));
            for (int t = 0; t < NumAmpTypes; ++t)
                for (int k = 0; k < TrimSteps; ++k) {
                    AmpUnit u; u.calibrating = true; u.sr = rate;
                    for (auto& c : u.ch) { c.in.set(30.0f, rate); c.tight.set(400.0f, rate); c.inter.set(6000.0f, rate); c.post.set(9000.0f, rate); c.dc.set(rate); }
                    AmpParams a; a.type = (AmpType)t; a.gain = 0.1f * (float)k; a.cab = CabType::Off;
                    double acc = 0;
                    for (size_t i = 0; i < x.size(); ++i) {
                        float l = x[i], r = l; u.process(a, l, r, false);
                        if (i >= 2400) acc += (double)l * l;
                    }
                    const float rms = (float)std::sqrt(acc / (double)(x.size() - 2400));
                    tt[(size_t)t][(size_t)k] = rms > 1e-6f ? std::clamp(inRms / rms, 0.1f, 10.0f) : 1.0f;
                }
            return tt;
        }();
        return table;
    }
private:
    float sr = 48000.0f, toneKey = -1e9f, gateEnv = 0, gateGain = 1;
    std::array<Chan, 2> ch;
    std::array<std::shared_ptr<ConvIR>, (size_t)CabType::Count> builtin {};
};

} // namespace tf
