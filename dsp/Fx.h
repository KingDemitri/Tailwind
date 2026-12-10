// Tailform — FX page: phaser, chorus, space (reverb with ducking), EQ.
// Phaser / chorus / space only ever see the body + texture (the sub bypasses them); the EQ shapes the final sum.
#pragma once
#include "SVF.h"
#include <array>
#include <vector>
#include <cstdint>

namespace tf {

enum class PhaserMode { Off = 0, Free, Synced, FilterCurve };

struct FxParams
{
    PhaserMode phaserMode = PhaserMode::Off;
    int   phaserStages = 1;          // 0: 4, 1: 8, 2: 12
    float phaserRateHz = 0.5f; int phaserSync = 3; // 1/1 1/2 1/4 1/8 1/16 1/8T 1/16T 2 bars 4 bars
    float phaserCenter = 800.0f, phaserDepth = 0.6f, phaserFeedback = 0.5f, phaserMix = 0.5f;
    float chorusMix = 0.0f, chorusRate = 0.6f, chorusDepth = 0.5f;
    float spaceMix = 0.0f, spaceSize = 0.6f, spaceDecay = 2.5f, spaceDamp = 0.5f, spacePreDelay = 0.02f, spaceDuck = 0.5f;
    float eqLowGain = 0, eqLowFreq = 120, eqMidGain = 0, eqMidFreq = 800, eqMidQ = 0.8f, eqHighGain = 0, eqHighFreq = 5000;
    float eqHighCut = 20000.0f;     // >= 19.5 kHz = off
    // delay
    float delayMix = 0.0f, delayFeedback = 0.35f, delayMs = 300.0f, delayLowCut = 150.0f, delayHighCut = 5000.0f, delayDuck = 0.5f;
    bool  delaySync = true, delayPingPong = true; int delayDiv = 3; // 1/8
};

// tempo-synced delay divisions (beats)
inline float delaySyncBeats(int i)
{
    static const float b[] = { 0.25f, 0.375f, 1.0f / 6.0f, 0.5f, 0.75f, 1.0f / 3.0f, 1.0f, 1.5f, 2.0f / 3.0f, 2.0f };
    return b[std::clamp(i, 0, 9)];
}

inline float phaserSyncBeats(int i)
{
    static const float b[] = { 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 1.0f / 3.0f, 1.0f / 6.0f, 8.0f, 16.0f };
    return b[std::clamp(i, 0, 8)];
}

// RBJ biquad
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
    void set(int type, float f, float q, float db, float sr) // 0 low shelf, 1 bell, 2 high shelf, 3 low-pass, 4 high-pass
    {
        f = std::clamp(f, 10.0f, 0.45f * sr);
        const float A = std::pow(10.0f, db / 40.0f), w = 2.0f * (float)M_PI * f / sr, cw = std::cos(w), sw = std::sin(w);
        float B0, B1, B2, A0, A1, A2;
        if (type == 1) {
            const float al = sw / (2 * q);
            B0 = 1 + al * A; B1 = -2 * cw; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * cw; A2 = 1 - al / A;
        } else if (type == 3) {
            const float al = sw / (2 * q);
            B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = (1 - cw) / 2; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al;
        } else if (type == 4) {
            const float al = sw / (2 * q);
            B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = (1 + cw) / 2; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al;
        } else {
            const float al = sw / 2 * std::sqrt(2.0f), sA = 2 * std::sqrt(A) * al;
            if (type == 0) {
                B0 = A * ((A + 1) - (A - 1) * cw + sA); B1 = 2 * A * ((A - 1) - (A + 1) * cw); B2 = A * ((A + 1) - (A - 1) * cw - sA);
                A0 = (A + 1) + (A - 1) * cw + sA; A1 = -2 * ((A - 1) + (A + 1) * cw); A2 = (A + 1) + (A - 1) * cw - sA;
            } else {
                B0 = A * ((A + 1) + (A - 1) * cw + sA); B1 = -2 * A * ((A - 1) + (A + 1) * cw); B2 = A * ((A + 1) + (A - 1) * cw - sA);
                A0 = (A + 1) - (A - 1) * cw + sA; A1 = 2 * ((A - 1) - (A + 1) * cw); A2 = (A + 1) - (A - 1) * cw - sA;
            }
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
};

struct DelayLine
{
    std::vector<float> buf; int w = 0;
    void init(int n) { buf.assign((size_t)std::max(n, 4), 0.0f); w = 0; }
    void reset() { std::fill(buf.begin(), buf.end(), 0.0f); }
    void push(float x) { buf[(size_t)w] = x; w = (w + 1) % (int)buf.size(); }
    float read(float delay) const // fractional, delay in samples (>= 1)
    {
        const int n = (int)buf.size();
        if (!(delay >= 1.0f)) delay = 1.0f; // NaN-safe
        delay = std::clamp(delay, 1.0f, (float)(n - 2));
        float rp = (float)w - delay; while (rp < 0) rp += (float)n;
        int i0 = (int)rp; const float fr = rp - (float)i0;
        if (i0 >= n) i0 -= n;            // rp can round up to exactly n (e.g. -1e-7 + n): never read past the end
        const int i1 = (i0 + 1) % n;
        return buf[(size_t)i0] + fr * (buf[(size_t)i1] - buf[(size_t)i0]);
    }
};

class Fx
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (auto& d : chorusDl) d.init((int)(0.05f * sr) + 4);
        for (auto& d : preDl) d.init((int)(0.3f * sr) + 4);
        for (auto& d : delayDl) d.init((int)(2.1f * sr) + 8);
        static const int lens[8] = { 1117, 1277, 1429, 1601, 1777, 1951, 2137, 2311 }; // mutually prime, ~23-48 ms at 48k
        for (int i = 0; i < 8; ++i) fdn[(size_t)i].init((int)(lens[i] * sr / 48000.0f * 2.2f) + 8);
        static const int ap[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) { diff[(size_t)i].init((int)(ap[i] * sr / 48000.0f) + 4); diffLen[(size_t)i] = (float)ap[i] * sr / 48000.0f; }
        reset();
    }

    void reset()
    {
        for (auto& d : delayDl) d.reset();
        dlyLpL = dlyLpR = dlyHpL = dlyHpR = 0; dlyDuckEnv = 0; dlySmooth = -1;
        for (auto& s : phL) s = 0;
        for (auto& s : phR) s = 0;
        phFbL = phFbR = 0;
        for (auto& d : chorusDl) d.reset();
        for (auto& d : preDl) d.reset();
        for (auto& d : fdn) d.reset();
        for (auto& d : diff) d.reset();
        for (auto& f : damp) f = 0;
        for (auto& b : eq) b.reset();
        duckEnv = 0;
    }

    // wet effects on the body+texture part, one block each (the chain decides the order).
    // filterHz = the motion filter's current frequency (FilterCurve mode)
    void processPhaser(const FxParams& fp, float& l, float& r, double beats, float filterHz)
    {
        const float inv = 1.0f / sr;
        if (fp.phaserMode != PhaserMode::Off && fp.phaserMix > 0.0f) {
            float centre = fp.phaserCenter, lfo = 0, lfoR = 0;
            if (fp.phaserMode == PhaserMode::Free) {
                phPhase += fp.phaserRateHz * inv; phPhase -= std::floor(phPhase);
                lfo = std::sin(2.0f * (float)M_PI * (float)phPhase);
                lfoR = std::sin(2.0f * (float)M_PI * (float)(phPhase + 0.25));
            } else if (fp.phaserMode == PhaserMode::Synced) {
                const double ph = beats / (double)phaserSyncBeats(fp.phaserSync);
                lfo = std::sin(2.0f * (float)M_PI * (float)(ph - std::floor(ph)));
                lfoR = std::sin(2.0f * (float)M_PI * (float)(ph + 0.25 - std::floor(ph + 0.25)));
            } else { centre = filterHz; lfo = lfoR = 0; } // rides the FILTER curve
            const float oct = 2.0f * fp.phaserDepth;
            const float fL = std::clamp(centre * std::exp2(oct * lfo), 30.0f, 0.4f * sr);
            const float fR = std::clamp(centre * std::exp2(oct * lfoR), 30.0f, 0.4f * sr);
            const int stages = fp.phaserStages <= 0 ? 4 : fp.phaserStages == 1 ? 8 : 12;
            const float aL = apCoef(fL), aR = apCoef(fR);
            float xl = l + fp.phaserFeedback * phFbL, xr = r + fp.phaserFeedback * phFbR;
            for (int i = 0; i < stages; ++i) { xl = allpass(xl, aL, phL[(size_t)i]); xr = allpass(xr, aR, phR[(size_t)i]); }
            phFbL = std::tanh(xl); phFbR = std::tanh(xr);
            l += 0.5f * (xl - l) * fp.phaserMix; // full mix = classic 50/50 dry + allpassed (the notches)
            r += 0.5f * (xr - r) * fp.phaserMix;
        }
    }

    // chorus: three modulated voices per side
    void processChorus(const FxParams& fp, float& l, float& r)
    {
        const float inv = 1.0f / sr;
        if (fp.chorusMix > 0.0f) {
            chorusDl[0].push(l); chorusDl[1].push(r);
            chPhase += fp.chorusRate * inv; chPhase -= std::floor(chPhase);
            float wl = 0, wr = 0;
            for (int v = 0; v < 3; ++v) {
                const float ph = 2.0f * (float)M_PI * ((float)chPhase + (float)v / 3.0f);
                const float dL = (0.007f + 0.008f * fp.chorusDepth * (0.5f + 0.5f * std::sin(ph))) * sr;
                const float dR = (0.007f + 0.008f * fp.chorusDepth * (0.5f + 0.5f * std::cos(ph))) * sr;
                wl += chorusDl[0].read(dL); wr += chorusDl[1].read(dR);
            }
            wl *= 0.4f; wr *= 0.4f;
            l += (wl - l) * fp.chorusMix * 0.5f; r += (wr - r) * fp.chorusMix * 0.5f;
        }
    }

    // space: pre-delay -> diffusion -> 8-line FDN with damping; wet ducked by the dry level
    void processSpace(const FxParams& fp, float& l, float& r)
    {
        const float inv = 1.0f / sr;
        if (fp.spaceMix > 0.0f) {
            const float in = 0.5f * (l + r);
            const float lvl = std::abs(l) + std::abs(r);
            duckEnv = lvl > duckEnv ? duckEnv + (lvl - duckEnv) * (1.0f - std::exp(-inv / 0.005f))
                                    : duckEnv + (lvl - duckEnv) * (1.0f - std::exp(-inv / 0.25f));
            preDl[0].push(in);
            float x = preDl[0].read(std::max(1.0f, fp.spacePreDelay * sr));
            for (int i = 0; i < 4; ++i) { // input diffusion
                const float d = diff[(size_t)i].read(diffLen[(size_t)i]);
                const float y = -0.6f * x + d;
                diff[(size_t)i].push(x + 0.6f * y);
                x = y;
            }
            const float size = 0.35f + 0.65f * std::clamp(fp.spaceSize, 0.0f, 1.0f);
            static const int lens[8] = { 1117, 1277, 1429, 1601, 1777, 1951, 2137, 2311 };
            std::array<float, 8> o {};
            float sum = 0;
            for (int i = 0; i < 8; ++i) {
                const float len = (float)lens[i] * sr / 48000.0f * 2.0f * size;
                o[(size_t)i] = fdn[(size_t)i].read(len);
                sum += o[(size_t)i];
            }
            const float dampC = std::exp(-2.0f * (float)M_PI * (1500.0f + 14000.0f * (1.0f - fp.spaceDamp)) / sr);
            for (int i = 0; i < 8; ++i) {
                const float len = (float)lens[i] * sr / 48000.0f * 2.0f * size;
                const float g = std::pow(10.0f, -3.0f * len / (sr * std::max(fp.spaceDecay, 0.1f))); // RT60
                float y = (o[(size_t)i] - 0.25f * sum) * g;                                          // Householder mix
                damp[(size_t)i] = y + (damp[(size_t)i] - y) * dampC;
                fdn[(size_t)i].push(damp[(size_t)i] + x * 0.35f);
            }
            float wl = (o[0] - o[2] + o[4] - o[6]) * 0.35f, wr = (o[1] - o[3] + o[5] - o[7]) * 0.35f;
            const float duck = 1.0f - std::clamp(fp.spaceDuck * duckEnv * 1.5f, 0.0f, 0.95f);
            l += wl * fp.spaceMix * duck; r += wr * fp.spaceMix * duck;
        }
    }

    // delay: tempo-synced or free, ping-pong, filtered repeats, ducked under the dry sound
    void processDelay(const FxParams& fp, float& l, float& r, double bpm)
    {
        if (fp.delayMix <= 0.0f) { dlySmooth = -1; return; }
        const float inv = 1.0f / sr;
        float target = fp.delaySync ? delaySyncBeats(fp.delayDiv) * 60.0f / (float)std::max(bpm, 20.0) : fp.delayMs * 0.001f;
        target = std::clamp(target, 0.005f, 2.0f) * sr;
        dlySmooth = dlySmooth < 0 ? target : dlySmooth + (target - dlySmooth) * (1.0f - std::exp(-inv / 0.08f)); // glide, no zipper
        const float wl = delayDl[0].read(dlySmooth), wr = delayDl[1].read(dlySmooth);
        // feedback path filters (one-pole high + low cut), so repeats get thinner / darker
        const float cl = 1.0f - std::exp(-2.0f * (float)M_PI * std::clamp(fp.delayHighCut, 200.0f, 0.45f * sr) * inv);
        const float ch = 1.0f - std::exp(-2.0f * (float)M_PI * std::clamp(fp.delayLowCut, 20.0f, 2000.0f) * inv);
        dlyLpL += (wl - dlyLpL) * cl; dlyLpR += (wr - dlyLpR) * cl;
        dlyHpL += (dlyLpL - dlyHpL) * ch; dlyHpR += (dlyLpR - dlyHpR) * ch;
        const float fl = dlyLpL - dlyHpL, fr = dlyLpR - dlyHpR;
        const float fb = std::clamp(fp.delayFeedback, 0.0f, 0.95f);
        if (fp.delayPingPong) { // the input enters on the left, repeats bounce across
            delayDl[0].push(std::tanh(0.5f * (l + r) + fb * fr));
            delayDl[1].push(std::tanh(fb * fl));
        } else {
            delayDl[0].push(std::tanh(l + fb * fl));
            delayDl[1].push(std::tanh(r + fb * fr));
        }
        const float lvl = std::abs(l) + std::abs(r);
        dlyDuckEnv = lvl > dlyDuckEnv ? dlyDuckEnv + (lvl - dlyDuckEnv) * (1.0f - std::exp(-inv / 0.005f))
                                      : dlyDuckEnv + (lvl - dlyDuckEnv) * (1.0f - std::exp(-inv / 0.2f));
        const float duck = 1.0f - std::clamp(fp.delayDuck * dlyDuckEnv * 1.5f, 0.0f, 0.95f);
        l += fl * fp.delayMix * duck; r += fr * fp.delayMix * duck;
    }

    // final EQ on everything (sub included)
    void processEq(const FxParams& fp, float& l, float& r)
    {
        const bool cut = fp.eqHighCut < 19500.0f;
        const bool any = std::abs(fp.eqLowGain) > 0.01f || std::abs(fp.eqMidGain) > 0.01f || std::abs(fp.eqHighGain) > 0.01f || cut;
        if (!any) return;
        if (++eqCount >= 32 || eqDirty) {
            eqCount = 0; eqDirty = false;
            for (int c = 0; c < 2; ++c) {
                eq[(size_t)(c * 4 + 0)].set(0, fp.eqLowFreq, 0.707f, fp.eqLowGain, sr);
                eq[(size_t)(c * 4 + 1)].set(1, fp.eqMidFreq, fp.eqMidQ, fp.eqMidGain, sr);
                eq[(size_t)(c * 4 + 2)].set(2, fp.eqHighFreq, 0.707f, fp.eqHighGain, sr);
                eq[(size_t)(c * 4 + 3)].set(3, fp.eqHighCut, 0.707f, 0.0f, sr);
            }
        }
        for (int c = 0; c < 2; ++c) {
            float& x = c == 0 ? l : r;
            if (std::abs(fp.eqLowGain) > 0.01f) x = eq[(size_t)(c * 4 + 0)].tick(x);
            if (std::abs(fp.eqMidGain) > 0.01f) x = eq[(size_t)(c * 4 + 1)].tick(x);
            if (std::abs(fp.eqHighGain) > 0.01f) x = eq[(size_t)(c * 4 + 2)].tick(x);
            if (cut) x = eq[(size_t)(c * 4 + 3)].tick(x);
        }
    }

private:
    float apCoef(float f) const { const float t = std::tan((float)M_PI * f / sr); return (t - 1.0f) / (t + 1.0f); }
    static float allpass(float x, float a, float& z) { const float y = a * x + z; z = x - a * y; return y; }

    float sr = 48000;
    std::array<float, 12> phL {}, phR {};
    float phFbL = 0, phFbR = 0; double phPhase = 0, chPhase = 0;
    std::array<DelayLine, 2> chorusDl, preDl, delayDl;
    float dlyLpL = 0, dlyLpR = 0, dlyHpL = 0, dlyHpR = 0, dlyDuckEnv = 0, dlySmooth = -1;
    std::array<DelayLine, 8> fdn;
    std::array<DelayLine, 4> diff; std::array<float, 4> diffLen {};
    std::array<float, 8> damp {};
    float duckEnv = 0;
    std::array<Biquad, 8> eq; int eqCount = 0; bool eqDirty = true;
};

} // namespace tf
