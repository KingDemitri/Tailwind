// Tailform — Texture layer: the industrial / metallic top layer that rides on the bass.
// Smooth and evolving by default (no hard gating); everything follows the same note and motion curves.
#pragma once
#include "Wavetable.h"
#include "SVF.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace tf {

enum class TexSource { Off = 0, Sine, Square, Saw, Noise, Wavetable, Sample };
enum class TexPitch  { Follow = 0, Fixed };
enum class ResoMode  { Off = 0, Octaves, Fifths, Minor, Metal, Tube, Plastic };
enum class TexEnv    { Sustain = 0, Hit };

// a loaded sample for grain playback (owned by the plugin, read-only here)
struct TexSample
{
    std::vector<float> data;  // mono
    float rate = 44100.0f;
    float rootNote = 60.0f;   // detected pitch (MIDI), used when the texture follows the note
};

struct TextureParams
{
    TexSource source = TexSource::Off;
    int   table = 0;                     // wavetable source
    TexPitch pitch = TexPitch::Follow;
    float root = 45.0f;                  // fixed pitch (MIDI note) when pitch == Fixed
    float level = 0.5f, semi = 0.0f, morph = 0.0f;
    float shiftHz = 0.0f, ring = 0.0f, ringRatio = 1.5f;
    ResoMode reso = ResoMode::Off; float resoMix = 0.6f, resoDecay = 0.5f;
    float fold = 0.0f, crush = 0.0f;
    float chop = 0.0f, chopSmooth = 0.6f; int chopRate = 2; // 1/4 1/8 1/16 1/32 1/8T 1/16T
    TexEnv env = TexEnv::Sustain; float decay = 0.3f;
    float width = 0.7f, fxSend = 1.0f;
    float grainSize = 0.08f, grainDensity = 30.0f, grainJitter = 0.3f;
};

inline float chopRateBeats(int i)
{
    static const float r[] = { 1.0f, 0.5f, 0.25f, 0.125f, 1.0f / 3.0f, 1.0f / 6.0f };
    return r[std::clamp(i, 0, 5)];
}

// Niemitalo's IIR Hilbert pair: two allpass chains 90 degrees apart (for frequency shifting)
struct Hilbert
{
    struct Sec { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    std::array<Sec, 4> s1 {}, s2 {};
    float delayed = 0;
    static float sec(Sec& s, float c, float x)
    {
        const float y = c * (x + s.y2) - s.x2;
        s.x2 = s.x1; s.x1 = x; s.y2 = s.y1; s.y1 = y;
        return y;
    }
    void tick(float x, float& i, float& q)
    {
        static const float c1[4] = { 0.6923878f * 0.6923878f, 0.9360654322959f * 0.9360654322959f,
                                     0.9882295226860f * 0.9882295226860f, 0.9987488452737f * 0.9987488452737f };
        static const float c2[4] = { 0.4021921162426f * 0.4021921162426f, 0.8561710882420f * 0.8561710882420f,
                                     0.9722909545651f * 0.9722909545651f, 0.9952884791278f * 0.9952884791278f };
        float a = x, b = x;
        for (int k = 0; k < 4; ++k) { a = sec(s1[(size_t)k], c1[k], a); b = sec(s2[(size_t)k], c2[k], b); }
        i = delayed; delayed = a; q = b;
    }
    void reset() { s1 = {}; s2 = {}; delayed = 0; }
};

class Texture
{
public:
    void prepare(float sampleRate) { sr = sampleRate; reset(); }
    void reset()
    {
        for (auto& h : hil) h.reset();
        for (auto& f : resL) f.reset();
        for (auto& f : resR) f.reset();
        for (auto& g : grains) g.on = false;
        holdL = holdR = 0; holdCount = 0;
    }

    std::atomic<const TexSample*> sample { nullptr };
    std::atomic<const WaveTable*> customTable { nullptr };

    void noteStart(bool fromSilence)
    {
        hitT = 0;
        if (fromSilence) { phase = 0; ringPhase = 0; shiftPhase = 0; spawnAcc = 1.0; }
    }

    // one stereo sample of texture. notePitch = the bass's current pitch (MIDI, with bends), morphLane 0..1,
    // beats = position for the chop, active voice time t.
    void tick(const TextureParams& tp, float notePitch, float morphLane, double beats, float& outL, float& outR)
    {
        outL = outR = 0;
        if (tp.source == TexSource::Off) return;
        const float inv = 1.0f / sr;
        const float pitch = (tp.pitch == TexPitch::Follow ? notePitch : tp.root) + tp.semi;
        const float f = 440.0f * std::exp2((pitch - 69.0f) / 12.0f);
        const float dt = std::min(f * inv, 0.45f);

        // ---- source
        float l = 0, r = 0;
        switch (tp.source) {
            case TexSource::Sine:   l = r = std::sin(2.0f * (float)M_PI * (float)phase); break;
            case TexSource::Saw:    l = r = (float)(2.0 * phase - 1.0) - polyBlep(phase, dt); break;
            case TexSource::Square: {
                float v = phase < 0.5 ? 1.0f : -1.0f;
                v += polyBlep(phase, dt); v -= polyBlep(std::fmod(phase + 0.5, 1.0), dt);
                l = r = v; break;
            }
            case TexSource::Noise: { // gently darkened: flat-to-24k hiss has no business under a bass
                const float c = 1.0f - std::exp(-2.0f * (float)M_PI * 9000.0f / sr);
                nl1 += (noise() - nl1) * c; nl2 += (nl1 - nl2) * c;
                nr1 += (noise() - nr1) * c; nr2 += (nr1 - nr2) * c;
                l = nl2 * 1.6f; r = nr2 * 1.6f; break;
            }
            case TexSource::Wavetable: {
                const auto& bank = TableBank::get();
                const WaveTable* c = customTable.load(std::memory_order_acquire);
                const WaveTable& wt = TableBank::isCustom(tp.table) ? (c != nullptr ? *c : bank.table(0)) : bank.forMenu(tp.table);
                l = r = wt.read(phase, std::clamp(morphLane + tp.morph, 0.0f, 1.0f), WaveTable::mipFor(f, sr));
                break;
            }
            case TexSource::Sample: grainsTick(tp, f, std::clamp(morphLane + tp.morph, 0.0f, 1.0f), l, r); break;
            case TexSource::Off: break;
        }
        phase += dt; phase -= std::floor(phase);

        // ---- ring modulation at any ratio (non-integer = inharmonic, metallic)
        if (tp.ring > 0.001f) {
            ringPhase += std::min(f * tp.ringRatio * inv, 0.45f); ringPhase -= std::floor(ringPhase);
            const float m = std::sin(2.0f * (float)M_PI * (float)ringPhase);
            const float g = 1.0f - tp.ring + tp.ring * m;
            l *= g; r *= g;
        }
        // ---- frequency shift (moves every partial by the same Hz: breaks the harmonic series)
        if (std::abs(tp.shiftHz) > 0.5f) {
            shiftPhase += tp.shiftHz * inv; shiftPhase -= std::floor(shiftPhase);
            const float c = std::cos(2.0f * (float)M_PI * (float)shiftPhase), s = std::sin(2.0f * (float)M_PI * (float)shiftPhase);
            float i, q;
            hil[0].tick(l, i, q); l = i * c + q * s; // + : positive Hz shifts up
            hil[1].tick(r, i, q); r = i * c + q * s;
        }
        // ---- tuned resonators (follow the texture pitch: key-locked when the pitch is fixed)
        if (tp.reso != ResoMode::Off && tp.resoMix > 0.001f) {
            // Tube: a closed pipe (odd partials); Plastic: the modes measured in the SOPHIE percussion references (~1 : 1.65 : 2.66 : 3.9)
            static const float ratios[7][4] = { { 1, 1, 1, 1 }, { 1, 2, 4, 8 }, { 1, 1.5f, 2, 3 }, { 1, 1.18921f, 1.49831f, 2 }, { 1, 2.756f, 5.404f, 8.933f }, { 1, 3, 5, 7 }, { 1, 1.65f, 2.66f, 3.9f } };
            const float Q = 5.0f * std::pow(80.0f, std::clamp(tp.resoDecay, 0.0f, 1.0f));
            if (++resoCount >= 16) resoCount = 0;
            float rl = 0, rr = 0, lp, bp, hp;
            for (int k = 0; k < 4; ++k) {
                const float fk = f * ratios[(int)tp.reso][k];
                if (fk > 0.45f * sr) continue;
                if (resoCount == 0) { resL[(size_t)k].set(fk, Q, sr); resR[(size_t)k].set(fk * 1.003f, Q, sr); }
                resL[(size_t)k].tick(l, lp, bp, hp); rl += resL[(size_t)k].k * bp;
                resR[(size_t)k].tick(r, lp, bp, hp); rr += resR[(size_t)k].k * bp;
            }
            const float comp = 2.0f * std::sqrt(Q); // narrow bands carry little energy: make up for it, tanh caps the peaks
            rl = std::tanh(rl * comp); rr = std::tanh(rr * comp);
            l += (rl - l) * tp.resoMix; r += (rr - r) * tp.resoMix;
        }
        // ---- fold and crush
        if (tp.fold > 0.001f) {
            const float k = std::min(1.0f, tp.fold * 4.0f), gain = 1.0f + 6.0f * tp.fold;
            l += (std::sin((float)M_PI * 0.5f * l * gain) - l) * k;
            r += (std::sin((float)M_PI * 0.5f * r * gain) - r) * k;
        }
        if (tp.crush > 0.001f) {
            const int hold = 1 + (int)(tp.crush * tp.crush * 24.0f);
            if (++holdCount >= hold) { holdCount = 0; holdL = l; holdR = r; }
            const float q = std::exp2(16.0f - 13.0f * tp.crush);
            l = std::round(holdL * q) / q; r = std::round(holdR * q) / q;
        }
        // ---- soft chop, locked to the beat
        if (tp.chop > 0.001f) {
            const double ph = std::fmod(beats / (double)chopRateBeats(tp.chopRate), 1.0);
            const float sw = 0.02f + 0.23f * std::clamp(tp.chopSmooth, 0.0f, 1.0f);
            const float x = (float)(ph < 0 ? ph + 1 : ph);
            const float gate = smoothstep(0.0f, sw, x) * (1.0f - smoothstep(0.5f, 0.5f + sw, x));
            const float g = 1.0f - tp.chop + tp.chop * gate;
            l *= g; r *= g;
        }
        // ---- hit envelope
        if (tp.env == TexEnv::Hit) {
            const float e = std::exp(-hitT / std::max(tp.decay, 0.005f));
            l *= e; r *= e;
        }
        hitT += inv;
        // ---- width
        const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * tp.width;
        outL = (mid + side) * tp.level; outR = (mid - side) * tp.level;
    }

private:
    struct Grain { double pos = 0, inc = 0; int age = 0, len = 0; float gl = 0, gr = 0; bool on = false; };

    static float smoothstep(float a, float b, float x) { const float t = std::clamp((x - a) / std::max(b - a, 1e-6f), 0.0f, 1.0f); return t * t * (3 - 2 * t); }
    static float polyBlep(double t, float dt)
    {
        if (t < dt) { const float x = (float)(t / dt); return x + x - x * x - 1.0f; }
        if (t > 1.0 - dt) { const float x = (float)((t - 1.0) / dt); return x * x + x + x + 1.0f; }
        return 0.0f;
    }
    float noise() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) * (2.0f / 16777216.0f) - 1.0f; }

    void grainsTick(const TextureParams& tp, float f, float position, float& l, float& r)
    {
        const TexSample* s = sample.load(std::memory_order_acquire);
        if (s == nullptr || s->data.size() < 64) return;
        const double n = (double)s->data.size();
        const double rate = (double)f / (440.0 * std::exp2(((double)s->rootNote - 69.0) / 12.0)) * (double)s->rate / (double)sr;
        const int len = std::max(16, (int)(tp.grainSize * sr));
        spawnAcc += (double)tp.grainDensity / (double)sr;
        while (spawnAcc >= 1.0) {
            spawnAcc -= 1.0;
            for (auto& g : grains) if (!g.on) {
                const double span = std::max(1.0, n - (double)len * rate - 2.0);
                const double jitter = (double)(noise() * 0.5f) * (double)tp.grainJitter * 0.25;
                g.pos = std::clamp((double)position + jitter, 0.0, 1.0) * span;
                g.inc = rate; g.len = len; g.age = 0; g.on = true;
                const float pan = noise() * tp.width;
                g.gl = std::sqrt(0.5f * (1 - pan)); g.gr = std::sqrt(0.5f * (1 + pan));
                break;
            }
        }
        const float norm = 1.0f / std::sqrt(std::max(1.0f, tp.grainDensity * tp.grainSize));
        for (auto& g : grains) {
            if (!g.on) continue;
            const size_t i0 = (size_t)g.pos;
            if (i0 + 1 >= s->data.size()) { g.on = false; continue; }
            const float fr = (float)(g.pos - (double)i0);
            const float v = s->data[i0] + fr * (s->data[i0 + 1] - s->data[i0]);
            const float w = 0.5f - 0.5f * std::cos(2.0f * (float)M_PI * (float)g.age / (float)g.len);
            l += v * w * g.gl * norm * 1.4f; r += v * w * g.gr * norm * 1.4f;
            g.pos += g.inc;
            if (++g.age >= g.len) g.on = false;
        }
    }

    float sr = 48000;
    double phase = 0, ringPhase = 0, shiftPhase = 0, spawnAcc = 1.0;
    float hitT = 0, holdL = 0, holdR = 0; int holdCount = 0, resoCount = 0;
    float nl1 = 0, nl2 = 0, nr1 = 0, nr2 = 0;
    uint32_t rng = 0x12345678u;
    std::array<Hilbert, 2> hil;
    std::array<SVF, 4> resL, resR;
    std::array<Grain, 32> grains {};
};

} // namespace tf
