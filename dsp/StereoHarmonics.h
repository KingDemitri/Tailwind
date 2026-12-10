// Tailform — stereo harmonics (in the spirit of Basslane Pro's section of the same name).
// Harmonics are generated from the bass band (below FREQ) and placed in the middle, the sides, or split L/R,
// so the low end reads on small speakers and gets width, while the sub itself stays mono and untouched.
//   2nd/3rd   clean: the 2nd harmonic on one side, the 3rd on the other
//   Even/Odd  fuller: the even series on one side, the odd series on the other
//   Crunchy   dense and gritty: two different clippers
#pragma once
#include "Fx.h"

namespace tf {

enum class SHMode { Off = 0, Mid, Stereo, Side };
enum class SHType { SecondThird = 0, EvenOdd, Crunchy };

struct SHParams
{
    SHMode mode = SHMode::Off; SHType type = SHType::SecondThird;
    float amount = 0.5f, freq = 150.0f, midSide = 0.5f, tone = 3000.0f, compress = 0.3f, levelDb = 0.0f;
};

class StereoHarmonics
{
public:
    void prepare(float sampleRate) { sr = sampleRate; reset(); key = -1; }
    void reset()
    {
        for (auto& b : srcLp) b.reset();
        for (auto& b : postHp) b.reset();
        for (auto& b : postLp) b.reset();
        dcA = dcB = dcxA = dcxB = 0; env = 0; amp = 0;
    }

    // f0 = the note's pitch: the harmonics are high-passed between it and its 2nd harmonic, so the fundamental is never doubled or cancelled
    void process(const SHParams& s, float& l, float& r, float f0)
    {
        if (s.mode == SHMode::Off || s.amount <= 0.0f) return;
        const float hpHz = std::clamp(1.45f * f0, 30.0f, 2000.0f);
        const float k2 = s.freq * 3.0f + s.tone * 7.0f + std::round(hpHz) * 1e5f;
        if (k2 != key) { // filters only change with their knobs (or the note)
            key = k2;
            for (int i = 0; i < 2; ++i) srcLp[(size_t)i].set(3, s.freq, i == 0 ? 0.5412f : 1.3066f, 0.0f, sr);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 2; ++i) postHp[(size_t)(c * 2 + i)].set(4, hpHz, i == 0 ? 0.5412f : 1.3066f, 0.0f, sr);
            postLp[0].set(3, std::clamp(s.tone, 200.0f, 0.45f * sr), 0.707f, 0.0f, sr); postLp[1] = postLp[0];
        }
        // the bass band, mono
        float x = 0.5f * (l + r);
        for (auto& b : srcLp) x = b.tick(x);
        // normalise the band to unit amplitude so Chebyshev polynomials give clean, separate harmonics
        const float ax = std::abs(x);
        amp += (ax - amp) * (ax > amp ? 1.0f - std::exp(-1.0f / (0.001f * sr)) : 1.0f - std::exp(-1.0f / (0.06f * sr)));
        const float A = std::max(amp, 1e-4f), u = std::clamp(x / A, -1.0f, 1.0f);
        const float u2 = u * u, T2 = 2 * u2 - 1, T3 = (4 * u2 - 3) * u, T4 = 8 * u2 * u2 - 8 * u2 + 1, T5 = ((16 * u2 - 20) * u2 + 5) * u;
        const float T6 = 2 * u * T5 - T4, T7 = 2 * u * T6 - T5;
        float a = 0, b = 0;
        switch (s.type) {
            case SHType::SecondThird: a = T2; b = T3; break;                                                   // 2nd one side, 3rd the other
            case SHType::EvenOdd:     a = T2 + 0.5f * T4 + 0.25f * T6; b = T3 + 0.5f * T5 + 0.25f * T7; break; // even series / odd series
            case SHType::Crunchy:     a = std::tanh(2.5f * (T2 + 0.7f * T4 + 0.5f * T6)) * 0.6f;
                                      b = std::tanh(2.5f * (T3 + 0.7f * T5 + 0.5f * T7)) * 0.6f; break;     // dense and clipped
        }
        a *= A; b *= A; // back to the band's level
        // DC out of the even generators
        auto dcBlock = [this](float v, float& xm1, float& ym1) { const float y = v - xm1 + (1.0f - 30.0f / sr) * ym1; xm1 = v; ym1 = y; return y; };
        a = dcBlock(a, dcxA, dcA); b = dcBlock(b, dcxB, dcB);
        a = postHp[1].tick(postHp[0].tick(a)); b = postHp[3].tick(postHp[2].tick(b));
        a = postLp[0].tick(a); b = postLp[1].tick(b);
        // compress the harmonics so they sit evenly
        const float lvl = std::max(std::abs(a), std::abs(b));
        env += (lvl - env) * (lvl > env ? 1.0f - std::exp(-1.0f / (0.003f * sr)) : 1.0f - std::exp(-1.0f / (0.12f * sr)));
        const float thr = 0.2f, ratio = 1.0f + 9.0f * s.compress;
        const float gr = env > thr ? std::pow(env / thr, 1.0f / ratio - 1.0f) : 1.0f;
        const float g = gr * 1.6f * s.amount * std::pow(10.0f, s.levelDb / 20.0f);
        a *= g; b *= g;
        switch (s.mode) {
            case SHMode::Mid:  l += a + b; r += a + b; break;
            case SHMode::Side: l += a - b; r -= a - b; break;
            case SHMode::Stereo: {
                const float mid = 0.5f * (a + b), side = 0.5f * (a - b);
                const float mg = std::min(1.0f, 2.0f * (1.0f - s.midSide)), sg = std::min(1.0f, 2.0f * s.midSide);
                l += mg * mid + sg * side; r += mg * mid - sg * side;
                break;
            }
            case SHMode::Off: break;
        }
    }

private:
    float sr = 48000.0f, amp = 0, key = -1, dcA = 0, dcB = 0, dcxA = 0, dcxB = 0, env = 0;
    std::array<Biquad, 2> srcLp, postLp; std::array<Biquad, 4> postHp;
};

} // namespace tf
