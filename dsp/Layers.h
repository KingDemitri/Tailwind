// Tailform — the extra layers: noise inside the body, and the one-shot transient (kick punch / click).
#pragma once
#include "SVF.h"
#include "Texture.h"
#include <array>
#include <vector>
#include <cstdint>
#include <atomic>

namespace tf {

// noise in four colours; Metallic rings at inharmonic partials of the note (struck-bar ratios)
class BodyNoise
{
public:
    void prepare(float sampleRate) { sr = sampleRate; reset(); }
    void reset() { b0 = b1 = b2 = b3 = b4 = b5 = b6 = 0; crackleLp = 0; for (auto& f : bars) f.reset(); barHz = -1; }

    float tick(int color, float f0)
    {
        const float w = white();
        switch (color) {
            case 0: return w;
            case 1: { // pink (Paul Kellet's filter)
                b0 = 0.99886f * b0 + w * 0.0555179f; b1 = 0.99332f * b1 + w * 0.0750759f; b2 = 0.96900f * b2 + w * 0.1538520f;
                b3 = 0.86650f * b3 + w * 0.3104856f; b4 = 0.55000f * b4 + w * 0.5329522f; b5 = -0.7616f * b5 - w * 0.0168980f;
                const float pk = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362f; b6 = w * 0.115926f;
                return pk * 0.18f;
            }
            case 2: { // crackle: sparse random pops, a little rounded
                rng = rng * 1664525u + 1013904223u;
                const float u = (float)(rng >> 8) * (1.0f / 16777216.0f);
                const float pop = u < 600.0f / sr ? white() * 4.0f : 0.0f;
                crackleLp += (pop - crackleLp) * 0.35f;
                return crackleLp * 2.0f;
            }
            default: { // metallic: noise through four narrow resonators that follow the note
                if (std::abs(f0 - barHz) > 0.5f) {
                    barHz = f0;
                    static const float ratio[4] = { 2.756f, 5.404f, 8.933f, 13.344f };
                    for (int i = 0; i < 4; ++i) bars[(size_t)i].set(std::min(f0 * ratio[i], 0.45f * sr), 40.0f, sr);
                }
                float sum = 0, lp, bp, hp;
                for (int i = 0; i < 4; ++i) { bars[(size_t)i].tick(w, lp, bp, hp); sum += bp * (1.0f - 0.18f * (float)i); }
                return sum * 1.6f;
            }
        }
    }

private:
    float white() { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) * (2.0f / 16777216.0f) - 1.0f; }
    float sr = 48000.0f, b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0, crackleLp = 0, barHz = -1;
    uint32_t rng = 777;
    std::array<SVF, 4> bars;
};

// built-in transients, made at the running sample rate; or the user's one-shot
constexpr int NumBuiltinTransients = 6;
inline const char* transientName(int i)
{
    static const char* n[NumBuiltinTransients] = { "Punch", "Click", "Snap", "Thump", "Tick", "Hard Punch" };
    return n[std::clamp(i, 0, NumBuiltinTransients - 1)];
}

class TransientLayer
{
public:
    std::atomic<const TexSample*> userSample { nullptr }; // owner keeps it alive

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (int i = 0; i < NumBuiltinTransients; ++i) build(i);
        pos = 1e9;
    }
    void trigger() { pos = 0.0; }

    // one sample of the current hit (0 once it's over). type == NumBuiltinTransients = the user's sample
    float tick(int type, float semis, float length)
    {
        const TexSample* user = type >= NumBuiltinTransients ? userSample.load(std::memory_order_acquire) : nullptr;
        const std::vector<float>* buf = user != nullptr ? &user->data : &bank[(size_t)std::clamp(type, 0, NumBuiltinTransients - 1)];
        const double rate = std::exp2((double)semis / 12.0) * (user != nullptr ? (double)user->rate / sr : 1.0);
        const int n = (int)buf->size();
        if (pos >= (double)(n - 1) || n < 2) return 0.0f;
        const int i0 = (int)pos; const float fr = (float)(pos - i0);
        float y = (*buf)[(size_t)i0] + fr * ((*buf)[(size_t)i0 + 1] - (*buf)[(size_t)i0]);
        const float tt = (float)(pos / (double)sr / rate * rate); // seconds into the hit (source time)
        if (length < 0.999f) y *= std::exp(-tt / std::max(0.004f, 0.25f * length * length));
        pos += rate;
        return y;
    }

private:
    void build(int type)
    {
        const int n = (int)(0.3f * sr);
        std::vector<float> b((size_t)n, 0.0f);
        uint32_t r = 99 + (uint32_t)type;
        auto rnd = [&r] { r = r * 1664525u + 1013904223u; return (float)(r >> 8) * (2.0f / 16777216.0f) - 1.0f; };
        double ph = 0; SVF bp; float lp, bpo, hp;
        switch (type) {
            case 0: // Punch: a fast sine sweep 180 -> 50 Hz with a touch of click
                for (int i = 0; i < n; ++i) { const float t = (float)i / sr; const float f = 50.0f + 130.0f * std::exp(-t / 0.012f);
                    ph += f / sr; b[(size_t)i] = (float)std::sin(2 * M_PI * ph) * std::exp(-t / 0.06f) + 0.3f * rnd() * std::exp(-t / 0.0015f); }
                break;
            case 1: // Click: a short bright blip
                for (int i = 0; i < n; ++i) { const float t = (float)i / sr; ph += 3000.0 / sr;
                    b[(size_t)i] = (float)std::sin(2 * M_PI * ph) * std::exp(-t / 0.0025f) + 0.5f * rnd() * std::exp(-t / 0.001f); }
                break;
            case 2: // Snap: band-passed noise
                bp.set(2800.0f, 1.2f, sr);
                for (int i = 0; i < n; ++i) { const float t = (float)i / sr; bp.tick(rnd(), lp, bpo, hp); b[(size_t)i] = bpo * 2.5f * std::exp(-t / 0.03f); }
                break;
            case 3: // Thump: a round low knock
                for (int i = 0; i < n; ++i) { const float t = (float)i / sr; const float f = 65.0f + 25.0f * std::exp(-t / 0.02f);
                    ph += f / sr; b[(size_t)i] = (float)std::sin(2 * M_PI * ph) * std::exp(-t / 0.12f) * std::min(1.0f, t / 0.002f); }
                break;
            case 4: // Tick: an almost-impulse, high-passed
                bp.set(5000.0f, 0.7f, sr);
                for (int i = 0; i < n; ++i) { const float t = (float)i / sr; bp.tick(i < 3 ? 1.0f : 0.0f, lp, bpo, hp); b[(size_t)i] = hp * std::exp(-t / 0.003f); }
                break;
            default: // Hard Punch: a hardstyle kick's attack, swept and clipped
                for (int i = 0; i < n; ++i) { const float t = (float)i / sr; const float f = 60.0f + 260.0f * std::exp(-t / 0.018f);
                    ph += f / sr; b[(size_t)i] = std::tanh(4.0f * (float)std::sin(2 * M_PI * ph)) * std::exp(-t / 0.08f); }
                break;
        }
        float pk = 1e-6f; for (float v : b) pk = std::max(pk, std::abs(v));
        for (auto& v : b) v *= 0.9f / pk;
        bank[(size_t)type] = std::move(b);
    }

    float sr = 48000.0f;
    double pos = 1e9;
    std::array<std::vector<float>, NumBuiltinTransients> bank;
};

} // namespace tf
