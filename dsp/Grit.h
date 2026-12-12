// Tailform — grit types. Each is level-matched against Classic, so switching type changes character, not loudness.
//   Classic    the original Tailform grit (tanh, gain from the GRIT curve + Bite)
//   Overdrive  a Plumes-style op-amp overdrive with its three clipping voices:
//                L  symmetrical LED clipping     - crunch and compression
//                N  no clipping diodes (op-amp)  - wide open, nearly a clean boost
//                S  asymmetrical silicon diodes  - the classic Screamer voice, loose
//              tone: bass to the left, mids in the middle, treble to the right
//   Muff       two cascaded clipping stages and the scooped Muff tone stack
#pragma once
#include "Fx.h"
#include <array>

namespace tf {

enum class GritType { Classic = 0, OdLed, OdOpAmp, OdSilicon, Muff, SineFold, Count };
constexpr int NumGritTypes = (int)GritType::Count;

struct OnePole
{
    float z = 0, c = 1;
    void set(float fc, float sr) { c = 1.0f - std::exp(-2.0f * (float)M_PI * std::clamp(fc, 5.0f, 0.45f * sr) / sr); }
    float lp(float x) { z += c * (x - z); return z; }
    float hp(float x) { return x - lp(x); }
    void reset() { z = 0; }
};

struct DCBlock
{
    float x1 = 0, y1 = 0, R = 0.9995f;
    void set(float sr) { R = 1.0f - 2.0f * (float)M_PI * 6.0f / sr; }
    float tick(float x) { const float y = x - x1 + R * y1; x1 = x; y1 = y; return y; }
    void reset() { x1 = y1 = 0; }
};

// 2x oversampling around a waveshaper: zero-stuff, 8th-order Butterworth at 0.45 x the base rate, shape, filter, drop.
struct Os2
{
    std::array<Biquad, 4> up, down;
    void prepare(float baseSr)
    {
        static const float q[4] = { 0.50980f, 0.60134f, 0.89998f, 2.56292f };
        for (int i = 0; i < 4; ++i) { up[(size_t)i].set(3, 0.45f * baseSr, q[i], 0.0f, 2.0f * baseSr); down[(size_t)i] = up[(size_t)i]; }
        reset();
    }
    void reset() { for (auto& b : up) b.reset(); for (auto& b : down) b.reset(); }
    float filt(std::array<Biquad, 4>& c, float x) { for (auto& f : c) x = f.tick(x); return x; }
    template <typename F> float run(float x, F&& shape)
    {
        const float u0 = filt(up, 2.0f * x), u1 = filt(up, 0.0f);
        const float d0 = filt(down, shape(u0));
        (void)d0;
        return filt(down, shape(u1));
    }
};

// 4x: two 2x stages nested
struct Os4
{
    Os2 a, b;
    void prepare(float baseSr) { a.prepare(baseSr); b.prepare(2.0f * baseSr); }
    void reset() { a.reset(); b.reset(); }
    template <typename F> float run(float x, F&& shape) { return a.run(x, [&](float v) { return b.run(v, shape); }); }
};

class GritUnit
{
public:
    void prepare(float sampleRate)
    {
        trimTable(); // measure once, here (not on the audio thread)
        prepareFilters(sampleRate);
    }
    void prepareFilters(float sampleRate)
    {
        sr = sampleRate;
        for (auto& c : ch) {
            c.odHp.set(720.0f, sr); c.odLp.set(7000.0f, sr);
            c.muffHp.set(60.0f, sr); c.muffMid.set(4000.0f, sr); c.muffToneLp.set(720.0f, sr); c.muffToneHp.set(1600.0f, sr);
            c.classicTone.set(1500.0f, sr);
            c.dc.set(sr); c.dcOd.set(sr); c.dcMuff.set(sr);
            for (auto& o : c.os) o.prepare(sr);
        }
        reset();
    }
    void reset()
    {
        for (auto& c : ch) {
            c.odHp.reset(); c.odLp.reset(); c.muffHp.reset(); c.muffMid.reset(); c.muffToneLp.reset(); c.muffToneHp.reset();
            c.classicTone.reset(); c.dc.reset(); c.dcOd.reset(); c.dcMuff.reset();
            for (auto& b : c.tone) b.reset();
            for (auto& o : c.os) o.reset();
        }
        toneSet = -1.0f;
    }

    // dv = drive (0..1.5, the same scale as the GRIT curve), tone 0..1, mix 0..1.
    // typeB/blend: while scenes morph between two types both run and crossfade.
    void process(float& l, float& r, GritType typeA, GritType typeB, float blend, float dv, float tone, float mix, bool hq)
    {
        if (std::abs(tone - toneSet) > 1e-3f) setTone(tone);
        const float dl = l, dr = r;
        float yl = run(0, typeA, l, dv, tone, hq), yr = run(1, typeA, r, dv, tone, hq);
        if (typeB != typeA && blend > 0.0f) {
            const float bl = run(0, typeB, dl, dv, tone, hq), br = run(1, typeB, dr, dv, tone, hq);
            yl += (bl - yl) * blend; yr += (br - yr) * blend;
        }
        if (mix >= 0.999f) { l = yl; r = yr; }
        else { l = dl + (yl - dl) * mix; r = dr + (yr - dr) * mix; }
    }

private:
    struct Chan {
        OnePole odHp, odLp, muffHp, muffMid, muffToneLp, muffToneHp, classicTone;
        DCBlock dc, dcOd, dcMuff;
        std::array<Biquad, 3> tone; // overdrive tone: low shelf, mid bell, high shelf
        std::array<Os4, NumGritTypes> os;
    };

    static float ledClip(float x)  { const float a = std::abs(x); return x / std::pow(1.0f + std::pow(a, 2.5f), 0.4f); }
    static float siClip(float x)   { return x >= 0.0f ? std::tanh(x) : std::tanh(0.7f * x) / 0.7f; } // the negative side clips later: even harmonics
    static float opClip(float x)   { return 3.0f * std::tanh(x / 3.0f); }

    void setTone(float t)
    {
        toneSet = t;
        const float lowDb = 8.0f * (0.5f - t) - 1.0f, highDb = 12.0f * (t - 0.5f) - 1.0f;
        const float midDb = 4.0f * (1.0f - std::abs(2.0f * t - 1.0f));
        for (auto& c : ch) {
            c.tone[0].set(0, 220.0f, 0.707f, lowDb, sr);
            c.tone[1].set(1, 900.0f, 0.8f, midDb, sr);
            c.tone[2].set(2, 2800.0f, 0.707f, highDb, sr);
        }
    }

    float run(int c, GritType type, float x, float dv, float tone, bool hq)
    {
        Chan& s = ch[(size_t)c];
        switch (type) {
            case GritType::Classic: {
                const float g = 1.0f + 40.0f * dv * dv, gn = 1.0f / std::tanh(g);
                auto shape = [g, gn](float v) { return std::tanh(g * v) * gn; };
                float y = s.dc.tick(hq ? s.os[0].run(x, shape) : shape(x));
                if (std::abs(tone - 0.5f) > 1e-4f) { // tilt: darker to the left, brighter to the right
                    const float lp = s.classicTone.lp(y);
                    y = tone < 0.5f ? y + (lp - y) * (0.5f - tone) * 2.0f : y + (y - lp) * (tone - 0.5f) * 2.0f;
                }
                return y;
            }
            case GritType::OdLed: case GritType::OdOpAmp: case GritType::OdSilicon: {
                // Screamer-style: the clipper mostly sees the mids; some bass leaks in (more than a TS: Plumes keeps its low end)
                const float hp = s.odHp.hp(x);
                const float in = hp + 0.35f * (x - hp);
                const float g = 1.0f + 60.0f * dv * dv;
                const int idx = (int)type;
                float y;
                if (type == GritType::OdLed) {
                    const float n = 1.0f / ledClip(g); auto sh = [g, n](float v) { return ledClip(g * v) * n; };
                    y = hq ? s.os[(size_t)idx].run(in, sh) : sh(in);
                } else if (type == GritType::OdOpAmp) {
                    const float n = 1.0f / opClip(g); auto sh = [g, n](float v) { return opClip(g * v) * n; };
                    y = hq ? s.os[(size_t)idx].run(in, sh) : sh(in);
                } else {
                    const float n = 1.0f / siClip(g); auto sh = [g, n](float v) { return siClip(g * v) * n; };
                    y = hq ? s.os[(size_t)idx].run(in, sh) : sh(in);
                }
                y = s.dcOd.tick(y);
                for (auto& b : s.tone) y = b.tick(y);
                return s.odLp.lp(y) * trimFor(type, dv);
            }
            case GritType::Muff: {
                const float in = s.muffHp.hp(x);
                const float g1 = 2.0f + 50.0f * dv * dv, n1 = 1.0f / std::tanh(g1);
                auto sh = [g1, n1](float v) {
                    const float a = std::tanh(g1 * v) * n1;          // stage 1: sustain into a diode pair
                    return std::tanh(6.0f * a) / std::tanh(6.0f);     // stage 2: always clipping, the Muff wall
                };
                float y = hq ? s.os[4].run(in, sh) : sh(in);
                y = s.muffMid.lp(s.dcMuff.tick(y));
                const float lo = s.muffToneLp.lp(y), hi = s.muffToneHp.hp(y);
                return (lo + (hi - lo) * tone) * trimFor(type, dv);  // the scoop lives between the two
            }
            case GritType::SineFold: {
                // a sine shaper (Serum's "Sine Shaper"): gentle warmth at first, then the wave folds back on itself
                // and grows new harmonics, even from a pure sine
                const float g = 0.6f + 6.0f * dv; // low settings only round the peaks; it folds over from about a third up
                auto sh = [g](float v) { return std::sin(1.5707963f * g * std::clamp(v, -3.0f, 3.0f)); };
                float y = hq ? s.os[5].run(x, sh) : sh(x);
                y = s.dc.tick(y);
                if (std::abs(tone - 0.5f) > 1e-4f) {
                    const float lp = s.classicTone.lp(y);
                    y = tone < 0.5f ? y + (lp - y) * (0.5f - tone) * 2.0f : y + (y - lp) * (tone - 0.5f) * 2.0f;
                }
                return y * trimFor(type, dv);
            }
            case GritType::Count: break;
        }
        return x;
    }

    float sr = 48000.0f, toneSet = -1.0f;
    std::array<Chan, 2> ch;
    // ---- loudness matching: every type is measured against Classic on a bass saw, across the drive range, once
    static constexpr int TrimSteps = 16; // drive 0, 0.1 .. 1.5
    using TrimTable = std::array<std::array<float, TrimSteps>, NumGritTypes>;
    bool calibrating = false;
    float trimFor(GritType t, float v) const
    {
        if (calibrating) return 1.0f;
        const auto& tab = trimTable();
        if (!(v >= 0.0f)) return 1.0f; // NaN-safe
        const float x = std::clamp(v, 0.0f, 1.5f) * 10.0f;
        const int i = std::min((int)x, TrimSteps - 2); const float f = x - (float)i;
        const auto& row = tab[(size_t)t];
        return row[(size_t)i] + (row[(size_t)i + 1] - row[(size_t)i]) * f;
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
                x[i] = 0.35f * v;
            }
            for (int k = 0; k < TrimSteps; ++k) {
                const float dv = 0.1f * (float)k;
                float ref = 0;
                for (int t = 0; t < NumGritTypes; ++t) {
                    GritUnit u; u.calibrating = true; u.prepareFilters(rate);
                    double acc = 0;
                    for (size_t i = 0; i < x.size(); ++i) {
                        float l = x[i], r = l;
                        u.process(l, r, (GritType)t, (GritType)t, 0.0f, dv, 0.5f, 1.0f, false);
                        if (i >= 2400) acc += (double)l * l;
                    }
                    const float rms = (float)std::sqrt(acc / (double)(x.size() - 2400));
                    if (t == 0) ref = rms;
                    tt[(size_t)t][(size_t)k] = t == 0 || rms < 1e-6f ? 1.0f : std::clamp(ref / rms, 0.25f, 4.0f);
                }
            }
            return tt;
        }();
        return table;
    }
};

} // namespace tf
