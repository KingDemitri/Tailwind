// Tailform — core voice engine (mono/legato 808-style). No JUCE dependency, no allocation in process().
#pragma once
#include "Wavetable.h"
#include "Lane.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace tf {

struct SVF // Cytomic/Simper ZDF state-variable filter
{
    float ic1 = 0, ic2 = 0, g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
    void set(float fc, float Q, float sr)
    {
        fc = std::clamp(fc, 10.0f, 0.45f * sr);
        g = std::tan((float)M_PI * fc / sr);
        k = 1.0f / std::max(Q, 0.05f);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick(float v0, float& lp, float& bp, float& hp)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

struct Comb
{
    std::vector<float> buf; int w = 0;
    void init(int n) { buf.assign((size_t)n, 0.0f); w = 0; }
    void reset() { std::fill(buf.begin(), buf.end(), 0.0f); }
    float tick(float x, float delay, float fb)
    {
        const int n = (int)buf.size();
        delay = std::clamp(delay, 1.0f, (float)(n - 2));
        float rp = (float)w - delay; if (rp < 0) rp += (float)n;
        const int i0 = (int)rp; const int i1 = (i0 + 1) % n; const float fr = rp - (float)i0;
        const float d = buf[(size_t)i0] + fr * (buf[(size_t)i1] - buf[(size_t)i0]);
        const float y = x + fb * d;
        buf[(size_t)w] = std::tanh(y); // soft-limit the feedback path
        w = (w + 1) % n;
        return y;
    }
};

struct DCBlock
{
    float x1 = 0, y1 = 0, R = 0.9995f;
    void set(float sr) { R = 1.0f - 2.0f * (float)M_PI * 6.0f / sr; }
    float tick(float x) { const float y = x - x1 + R * y1; x1 = x; y1 = y; return y; }
    void reset() { x1 = y1 = 0; }
};

enum class FilterMode { Off = 0, Peak, Comb, PeakComb };

enum LaneId { LaneDrift = 0, LaneMorph, LaneDrive, LaneFilter, NumLanes };

struct Params
{
    // pitch
    float punchSemis = 7.0f, punchTime = 0.04f;   // 808 pitch drop: start offset + exp time constant
    Lane  drift { {0, 0} };                        // semitones over the note's life
    float glideTime = 0.06f; bool legato = true; bool punchOnLegato = false;
    float bendRange = 2.0f;

    // sub (clean, mono, phase-locked)
    float subLevel = 1.0f; int subOct = 0; float subDrive = 0.0f;

    // tone layer
    int   table = 0;
    float toneLevel = 0.5f;
    Lane  morph { {0, 0.3f} };
    float toneLowCut = 70.0f;
    int   unison = 3; float detuneCents = 8.0f; float width = 0.7f;

    // grit
    Lane  drive { {0, 0.2f} };                     // 0..1
    float bite = 0.5f, biteTime = 0.03f;          // extra drive burst at the attack

    // motion filter (tone layer only)
    FilterMode filterMode = FilterMode::Peak;
    Lane  filterHz { {0, 400.0f} };
    float filterQ = 5.0f, filterGain = 2.0f, combFb = 0.6f;

    // amp
    float attack = 0.001f, decay = 2.5f, sustain = 0.6f, release = 0.12f;
    float click = 0.2f, velSens = 0.5f;

    // macros (automatable offsets on top of the lanes)
    float motionSpeed = 1.0f, driftAmount = 1.0f, morphOffset = 0.0f, driveAmount = 1.0f, filterOffsetOct = 0.0f;

    // master
    float glue = 0.3f, outGain = 0.8f;
    float monoBelow = 100.0f; // Hz; side signal is high-passed here (0 = off)

    Lane& lane(int id) { return id == LaneDrift ? drift : id == LaneMorph ? morph : id == LaneDrive ? drive : filterHz; }
    const Lane& lane(int id) const { return const_cast<Params*>(this)->lane(id); }
};

class Engine
{
public:
    Engine()
    {
        for (int i = 0; i < NumLanes; ++i) p.lane(i).pts.reserve(64);
        held.reserve(128);
    }

    Params p;

    // live values for the UI (written by the audio thread)
    std::atomic<float> uiNoteTime { -1.0f }, uiMorph { 0.0f }, uiEnv { 0.0f };
    std::array<std::atomic<float>, NumLanes> uiLaneTime {};   // each lane's own clock (s or beats), -1 = idle

    // host tempo / position, set once per block before process()
    void setTransport(double bpmIn, bool playing, double ppqAtBlockStart)
    {
        bpm = bpmIn > 1.0 ? bpmIn : 120.0; hostPlaying = playing; blockPpq = ppqAtBlockStart; transportSamples = 0;
    }

    // custom (imported) wavetable, swapped in by the message thread; owner keeps it alive
    std::atomic<const WaveTable*> customTable { nullptr };
    static int customTableIndex() { return TableBank::get().size(); }

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (auto& c : comb) c.init((int)(sr / 15.0f) + 4);
        for (auto& d : dcb) d.set(sr);
        reset();
    }

    void reset()
    {
        active = false; env = 0; held.clear();
        for (auto& f : hpf) f.reset();
        for (auto& f : pk) f.reset();
        for (auto& c : comb) c.reset();
        for (auto& d : dcb) d.reset();
        sideHp.reset();
    }

    void setPitchBend(float norm) { bend = std::clamp(norm, -1.0f, 1.0f); }   // -1..1
    void setModWheel(float v)     { modWheel = std::clamp(v, 0.0f, 1.0f); }

    void noteOn(int note, float velocity)
    {
        const bool wasHeld = !held.empty();
        if (held.size() < held.capacity()) held.push_back(note);
        target = (float)note;
        const float v = 1.0f - p.velSens * (1.0f - std::clamp(velocity, 0.0f, 1.0f));
        if (wasHeld && p.legato && active) {
            if (p.punchOnLegato) tPunch = 0;
            return; // glide, no retrigger
        }
        trigger(v);
    }

    void noteOff(int note)
    {
        held.erase(std::remove(held.begin(), held.end(), note), held.end());
        if (held.empty()) stage = Stage::Release;
        else target = (float)held.back();
    }

    void allNotesOff() { held.clear(); stage = Stage::Release; }

    void process(float* L, float* R, int n)
    {
        const auto& bank = TableBank::get();
        const WaveTable* custom = customTable.load(std::memory_order_acquire);
        const WaveTable& table = (p.table >= bank.size()) ? (custom != nullptr ? *custom : bank.table(0)) : bank.table(p.table);
        const float inv = 1.0f / sr;
        const float glideC = p.glideTime > 0 ? 1.0f - std::exp(-inv / p.glideTime) : 1.0f;
        // decay/release values are "time to fall 60 dB", which is what the knobs should mean
        const float decC = std::exp(-6.9078f * inv / std::max(p.decay, 1e-3f));
        const float relC = std::exp(-6.9078f * inv / std::max(p.release, 1e-3f));
        const int U = std::clamp(p.unison, 1, 7);
        const float speed = std::max(p.motionSpeed, 0.01f);
        const float filtMul = std::exp2(p.filterOffsetOct);
        float lastMorph = uiMorph.load(std::memory_order_relaxed);

        for (int s = 0; s < n; ++s) {
            float outL = 0, outR = 0;
            freeT += inv; ++transportSamples;
            if (active) {
                switch (stage) {
                    case Stage::Attack:
                        env += inv / std::max(p.attack, 1e-4f);
                        if (env >= 1) { env = 1; stage = Stage::Decay; }
                        break;
                    case Stage::Decay: env = p.sustain + (env - p.sustain) * decC; break;
                    case Stage::Release:
                        env *= relC;
                        if (env < 1e-5f) { active = false; env = 0; }
                        break;
                }
                cur += (target - cur) * glideC;
                const float pitch = cur + p.punchSemis * std::exp(-tPunch / std::max(p.punchTime, 1e-4f))
                                  + p.driftAmount * p.drift.eval(laneTime(LaneDrift, speed)) + bend * p.bendRange;
                const float f0 = 440.0f * std::exp2((pitch - 69.0f) / 12.0f);

                // ---- sub
                const float subF = f0 * std::exp2((float)p.subOct);
                subPhase += subF * inv; subPhase -= std::floor(subPhase);
                float sub = std::sin(2.0f * (float)M_PI * (float)subPhase);
                if (p.subDrive > 0) { const float g = 1 + p.subDrive * 4; sub = std::tanh(g * sub) / std::tanh(g); }

                // ---- tone layer (unison; centre voice phase-locked to sub)
                const float morph = std::clamp(p.morph.eval(laneTime(LaneMorph, speed)) + p.morphOffset + modWheel * 0.5f, 0.0f, 1.0f);
                lastMorph = morph;
                const float mip = WaveTable::mipFor(f0 * std::exp2(p.detuneCents / 1200.0f), sr);
                float tl = 0, tr = 0;
                for (int u = 0; u < U; ++u) {
                    const float pos = U > 1 ? (2.0f * (float)u / (float)(U - 1) - 1.0f) : 0.0f;
                    const float ratio = std::exp2(pos * p.detuneCents / 1200.0f);
                    double& ph = uPhase[(size_t)u];
                    ph += f0 * ratio * inv; ph -= std::floor(ph);
                    const float v = table.read(ph, morph, mip);
                    const float pan = pos * p.width;
                    tl += v * std::sqrt(0.5f * (1 - pan));
                    tr += v * std::sqrt(0.5f * (1 + pan));
                }
                const float uNorm = 1.0f / std::sqrt((float)U);
                tl *= uNorm; tr *= uNorm;

                float lp, bp, hp;
                if (p.toneLowCut > 15) {
                    if ((s & 15) == 0) { hpf[0].set(p.toneLowCut, 0.707f, sr); hpf[1] = copyCoefs(hpf[1], hpf[0]); }
                    hpf[0].tick(tl, lp, bp, hp); tl = hp;
                    hpf[1].tick(tr, lp, bp, hp); tr = hp;
                }

                // ---- grit (drive lane + attack bite)
                const float dv = std::clamp(p.driveAmount * p.drive.eval(laneTime(LaneDrive, speed))
                                            + p.bite * vel * std::exp(-t / std::max(p.biteTime, 1e-4f)), 0.0f, 1.5f);
                const float g = 1.0f + 40.0f * dv * dv;
                const float gn = 1.0f / std::tanh(g);
                tl = dcb[0].tick(std::tanh(g * tl) * gn); tr = dcb[1].tick(std::tanh(g * tr) * gn);

                // ---- motion filter
                const float fhz = std::clamp(p.filterHz.eval(laneTime(LaneFilter, speed)) * filtMul, 20.0f, 0.45f * sr);
                if (p.filterMode == FilterMode::Peak || p.filterMode == FilterMode::PeakComb) {
                    if ((s & 7) == 0) { pk[0].set(fhz, p.filterQ, sr); pk[1] = copyCoefs(pk[1], pk[0]); }
                    pk[0].tick(tl, lp, bp, hp); tl += p.filterGain * bp;
                    pk[1].tick(tr, lp, bp, hp); tr += p.filterGain * bp;
                    const float pn = 1.0f / (1.0f + 0.3f * p.filterGain);
                    tl *= pn; tr *= pn;
                }
                if (p.filterMode == FilterMode::Comb || p.filterMode == FilterMode::PeakComb) {
                    const float d = sr / std::max(fhz, 20.0f);
                    const float cn = 1.0f - 0.5f * std::abs(p.combFb);
                    tl = comb[0].tick(tl, d, p.combFb) * cn;
                    tr = comb[1].tick(tr, d * 1.003f, p.combFb) * cn; // tiny L/R offset = width
                }

                // ---- click
                float clk = 0;
                if (p.click > 0 && t < 0.03f) {
                    rng = rng * 1664525u + 1013904223u;
                    const float noise = (float)(rng >> 9) * (1.0f / 8388608.0f) * 2 - 1;
                    clk = p.click * vel * (std::sin(2 * (float)M_PI * 1500 * t) * std::exp(-t / 0.004f)
                                           + 0.5f * noise * std::exp(-t / 0.0015f));
                }

                const float a = env * vel;
                outL = a * (sub * p.subLevel + tl * p.toneLevel) + clk;
                outR = a * (sub * p.subLevel + tr * p.toneLevel) + clk;
                t += inv; tPunch += inv;
            }
            if (p.monoBelow > 0) {
                const float mid = 0.5f * (outL + outR), side = 0.5f * (outL - outR);
                float lp2, bp2, hp2;
                if ((s & 15) == 0) sideHp.set(p.monoBelow, 0.707f, sr);
                sideHp.tick(side, lp2, bp2, hp2);
                outL = mid + hp2; outR = mid - hp2;
            }
            if (p.glue > 0) {
                const float k = 1 + p.glue * 4, kn = 1.0f / std::tanh(k);
                outL = std::tanh(k * outL) * kn; outR = std::tanh(k * outR) * kn;
            }
            L[s] = outL * p.outGain; R[s] = outR * p.outGain;
        }
        uiNoteTime.store(active ? t * speed : -1.0f, std::memory_order_relaxed);
        for (int i = 0; i < NumLanes; ++i) uiLaneTime[(size_t)i].store(active ? laneTime(i, speed) : -1.0f, std::memory_order_relaxed);
        uiMorph.store(lastMorph, std::memory_order_relaxed);
        uiEnv.store(active ? env : 0.0f, std::memory_order_relaxed);
    }

    // a lane's clock: note time or free-running time, in seconds or beats, scaled by Motion Speed
    float laneTime(int i, float speed) const
    {
        const Lane& l = p.lane(i);
        double base;
        if (l.sync) {
            if (l.freeRun) base = hostPlaying ? blockPpq + (double)transportSamples * bpm / (60.0 * sr) : freeT * bpm / 60.0;
            else           base = (double)t * bpm / 60.0;
        } else base = l.freeRun ? freeT : (double)t;
        return (float)(base * speed);
    }

private:
    enum class Stage { Attack, Decay, Release };

    static SVF copyCoefs(SVF dst, const SVF& src) { dst.g = src.g; dst.k = src.k; dst.a1 = src.a1; dst.a2 = src.a2; dst.a3 = src.a3; return dst; }

    void trigger(float v)
    {
        vel = v;
        const bool silent = !active || env < 1e-3f;
        if (silent) {
            cur = target;
            subPhase = 0;
            const int U = std::clamp(p.unison, 1, 7);
            for (int u = 0; u < 7; ++u)
                uPhase[(size_t)u] = (U % 2 == 1 && u == U / 2) ? 0.0 : std::fmod(0.618034 * (u + 1), 1.0);
            for (auto& f : hpf) f.reset();
            for (auto& f : pk) f.reset();
            env = 0;
        } else if (p.glideTime <= 0) cur = target;
        t = 0; tPunch = 0; stage = Stage::Attack; active = true;
    }

    float sr = 48000;
    bool active = false; Stage stage = Stage::Release;
    float env = 0, vel = 1, t = 0, tPunch = 0, cur = 36, target = 36, bend = 0, modWheel = 0;
    double bpm = 120.0, blockPpq = 0.0, freeT = 0.0; bool hostPlaying = false; int64_t transportSamples = 0;
    double subPhase = 0; std::array<double, 7> uPhase {};
    std::array<SVF, 2> hpf, pk; std::array<Comb, 2> comb; std::array<DCBlock, 2> dcb; SVF sideHp;
    std::vector<int> held;
    uint32_t rng = 12345;
};

} // namespace tf
