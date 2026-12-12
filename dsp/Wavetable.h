// Tailform — wavetable generation + band-limited playback (no JUCE dependency)
#pragma once
#include <vector>
#include <complex>
#include <cmath>
#include <functional>
#include <algorithm>
#include <string>
#include <memory>

#ifndef M_PI
 #define M_PI 3.14159265358979323846 // MSVC does not define this by default
#endif

namespace tf {

inline void fft(std::vector<std::complex<double>>& a, bool inverse)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = 2.0 * M_PI / (double)len * (inverse ? 1.0 : -1.0);
        const std::complex<double> wl(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0);
            for (size_t j = 0; j < len / 2; ++j) {
                auto u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wl;
            }
        }
    }
    if (inverse) for (auto& x : a) x /= (double)n;
}

// A morphing wavetable: F frames, each stored as MIPS band-limited copies.
class WaveTable
{
public:
    static constexpr int N = 2048;      // samples per cycle
    static constexpr int MIPS = 11;     // mip m keeps harmonics <= MAXH >> m
    static constexpr int MAXH = 1000;
    static constexpr int GEN = 8192;    // oversampled generation size

    using Spectrum = std::vector<std::complex<double>>; // bins 0..MAXH

    // fn(x in [0,1), morph in [0,1]) -> sample
    void buildFromFunction(const std::function<double(double, double)>& fn, int nFrames)
    {
        std::vector<Spectrum> specs(nFrames);
        std::vector<std::complex<double>> buf(GEN);
        for (int f = 0; f < nFrames; ++f) {
            const double m = nFrames > 1 ? (double)f / (nFrames - 1) : 0.0;
            for (int i = 0; i < GEN; ++i) buf[i] = fn((double)i / GEN, m);
            fft(buf, false);
            specs[f].assign(buf.begin(), buf.begin() + MAXH + 1);
        }
        buildFromSpectra(specs);
    }

    void buildFromSpectra(std::vector<Spectrum> specs)
    {
        frames = (int)specs.size();
        data.assign((size_t)frames * MIPS * (N + 1), 0.0f);
        std::vector<std::complex<double>> buf(N);
        for (int f = 0; f < frames; ++f) {
            auto& s = specs[f];
            s[0] = 0.0; // no DC
            for (int m = 0; m < MIPS; ++m) {
                const int H = MAXH >> m;
                std::fill(buf.begin(), buf.end(), std::complex<double>(0.0));
                for (int h = 1; h <= H && h < (int)s.size() && h < N / 2; ++h) {
                    buf[h] = s[h];
                    buf[N - h] = std::conj(s[h]);
                }
                fft(buf, true);
                float* p = ptr(f, m);
                for (int i = 0; i < N; ++i) p[i] = (float)buf[i].real();
                p[N] = p[0];
            }
            // normalise frame so full-band peak == 1
            float pk = 1e-9f;
            const float* p0 = ptr(f, 0);
            for (int i = 0; i < N; ++i) pk = std::max(pk, std::abs(p0[i]));
            for (int m = 0; m < MIPS; ++m) {
                float* p = ptr(f, m);
                for (int i = 0; i <= N; ++i) p[i] /= pk;
            }
        }
    }

    // phase in [0,1), morph in [0,1], mipF = fractional mip level
    inline float read(double phase, float morph, float mipF) const
    {
        if (frames == 0) return 0.0f;
        if (!(morph >= 0.0f)) morph = 0.0f;               // NaN-safe: never index with a bad value
        if (!(mipF >= 0.0f)) mipF = 0.0f;
        if (!(phase >= 0.0 && phase < 1.0)) phase = 0.0;
        const float fpos = std::clamp(morph, 0.0f, 1.0f) * (frames - 1);
        const int f0 = (int)fpos;
        const int f1 = std::min(f0 + 1, frames - 1);
        const float ff = fpos - f0;
        const int m0 = std::clamp((int)mipF, 0, MIPS - 1);
        const int m1 = std::min(m0 + 1, MIPS - 1);
        const float mf = std::clamp(mipF - (float)m0, 0.0f, 1.0f);
        const double x = phase * N;
        const int i = (int)x;
        const float fr = (float)(x - i);
        auto rd = [&](int f, int m) {
            const float* p = ptr(f, m);
            return p[i] + fr * (p[i + 1] - p[i]);
        };
        const float a = rd(f0, m0) + mf * (rd(f0, m1) - rd(f0, m0));
        const float b = rd(f1, m0) + mf * (rd(f1, m1) - rd(f1, m0));
        return a + ff * (b - a);
    }

    // fractional mip for a fundamental at f0 Hz
    static inline float mipFor(float f0, float sr)
    {
        const float allowed = 0.45f * sr / std::max(f0, 1.0f); // harmonics allowed
        const float m = std::log2((float)MAXH / allowed);
        return std::clamp(m + 0.5f, 0.0f, (float)(MIPS - 1)); // bias toward safety
    }

    int numFrames() const { return frames; }

private:
    float* ptr(int f, int m) { return &data[((size_t)f * MIPS + m) * (N + 1)]; }
    const float* ptr(int f, int m) const { return &data[((size_t)f * MIPS + m) * (N + 1)]; }
    int frames = 0;
    std::vector<float> data;
};

// ---------- built-in table generators ----------
// A table is defined either in the time domain (fn) or directly as harmonic amplitudes (harm),
// which is much faster for additive shapes.
struct TableDef {
    const char* name;
    std::function<double(double, double)> fn;          // (x, morph) -> sample
    std::function<double(int, double)> harm = nullptr; // (harmonic n>=1, morph) -> sine amplitude
};

inline const std::vector<TableDef>& builtinTables()
{
    static const std::vector<TableDef> defs = {
        { "Grit 808", [](double x, double m) {
            const double s = std::sin(2 * M_PI * x), g = 1 + m * m * 30, b = 0.15 * m;
            return std::tanh(g * (s + b)) - std::tanh(g * b); } },
        { "Tube Even", [](double x, double m) {
            const double s = std::sin(2 * M_PI * x);
            return std::tanh((1 + 3 * m) * (s + m * 0.9 * (s * s - 0.5))); } },
        { "Hard Clip", [](double x, double m) {
            const double s = std::sin(2 * M_PI * x);
            return std::clamp(s * (1 + m * m * 40), -1.0, 1.0); } },
        { "Fold", [](double x, double m) {
            const double s = std::sin(2 * M_PI * x);
            return std::sin(M_PI / 2 * s * (1 + m * 8)); } },
        { "Phase Reso", [](double x, double m) {   // CZ-style windowed resonance
            return std::sin(2 * M_PI * x * (1 + m * 12)) * (1 - x); } },
        { "Sync", [](double x, double m) {
            return std::sin(2 * M_PI * x * (1 + m * 7)); } },
        { "Reese Saw", nullptr, [](int n, double m) {
            const double K = 1 + m * 200;
            return n > (int)std::ceil(K) ? 0.0 : std::min(1.0, K - (n - 1)) / n; } },
        { "Formant", nullptr, [](int n, double m) {
            if (n > 60) return 0.0;
            const double F1 = 3 + m * 9, F2 = 8 + m * 22;
            return 0.6 * std::exp(-0.5 * std::pow((n - F1) / 1.5, 2))
                 + 0.4 * std::exp(-0.5 * std::pow((n - F2) / 3.0, 2)) + (n == 1 ? 0.5 : 0.0); } },
        { "FM Metal", [](double x, double m) {
            const double p = 2 * M_PI * x;
            return std::sin(p + m * 6 * std::sin(3 * p) + m * m * 3 * std::sin(7 * p)); } },
        { "Square PWM", [](double x, double m) {  // pulse width narrows with morph
            const double w = 0.5 - 0.45 * m; return x < w ? 1.0 : -1.0; } },
        // ---- FM basses (after "Custom" in the menu, so older projects keep their table numbers).
        //      Morph is the FM index: sweep it down over the note for the classic bright-to-mellow decay.
        { "FM Bass", [](double x, double m) {
            const double p = 2 * M_PI * x; return std::sin(p + 5.0 * m * std::sin(p)); } },
        { "FM Slap", [](double x, double m) {
            const double p = 2 * M_PI * x; return std::sin(p + 6.0 * m * std::sin(2 * p) + 1.5 * m * std::sin(p)); } },
        { "FM Lately", [](double x, double m) {
            const double p = 2 * M_PI * x; return std::sin(p + 3.5 * m * std::sin(p) + 1.8 * m * m * std::sin(7 * p)); } },
        // ---- analog-style shapes
        { "303 Saw", [](double x, double m) { // a capacitor-curved ramp; morph turns it into the 303's rounded, shaped square
            const double a = 1.4, saw = 1.0 - 2.0 * (1.0 - std::exp(-a * x)) / (1.0 - std::exp(-a));
            const double sq = std::tanh(5.0 * (saw + 0.12)) / std::tanh(5.0);
            return saw + (sq - saw) * m; } },
        { "Analog Saw", nullptr, [](int n, double m) { // morph opens it like a filter: dark and round to bright
            const double rolloff = 4.0 + 120.0 * m * m;
            return (1.0 / n) * std::exp(-(double)n / rolloff) * (n % 2 == 0 ? 0.92 : 1.0); } },
        { "Juno Pulse", [](double x, double m) { // pulse with drooping (high-passed) flats; morph narrows it
            const double w = 0.5 - 0.4 * m;
            const double seg = x < w ? x / w : (x - w) / (1.0 - w);
            return (x < w ? 1.0 : -1.0) * (0.55 + 0.45 * std::exp(-2.5 * seg)); } },
        { "Vowel Sweep", nullptr, [](int n, double m) { // U - O - A - E - I as you sweep (formants at a 110 Hz note)
            static const double F1[5] = { 3.0, 4.1, 7.3, 3.6, 2.5 }, F2[5] = { 6.4, 7.3, 10.5, 15.5, 19.1 };
            const double pos = m * 4.0; const int i = std::min((int)pos, 3); const double f = pos - i;
            const double f1 = F1[i] + (F1[i + 1] - F1[i]) * f, f2 = F2[i] + (F2[i + 1] - F2[i]) * f;
            if (n > 60) return 0.0;
            return 0.25 / n + std::exp(-0.5 * std::pow((n - f1) / 1.1, 2)) + 0.6 * std::exp(-0.5 * std::pow((n - f2) / 1.8, 2)); } },
        { "Odd to Even", nullptr, [](int n, double m) { // hollow (odd harmonics, square-like) to full (saw)
            return n > 200 ? 0.0 : (n % 2 == 1 ? 1.0 : m) / n; } },
        { "Basic Shapes", nullptr, [](int n, double m) { // sine - triangle - square - saw, blended in between
            if (n > 400) return 0.0;
            auto shape = [n](int k) -> double {
                switch (k) {
                    case 0: return n == 1 ? 1.0 : 0.0;                                                    // sine
                    case 1: return n % 2 == 1 ? ((n / 2) % 2 == 0 ? 1.0 : -1.0) / ((double)n * n) : 0.0; // triangle
                    case 2: return n % 2 == 1 ? 1.0 / n : 0.0;                                            // square
                    default: return 1.0 / n;                                                              // saw
                }
            };
            const double pos = std::clamp(m, 0.0, 1.0) * 3.0; const int i = std::min((int)pos, 2); const double f = pos - i;
            return shape(i) * (1.0 - f) + shape(i + 1) * f; } },
    };
    return defs;
}

inline void buildTable(WaveTable& wt, const TableDef& def, int nFrames = 32)
{
    if (def.harm) {
        std::vector<WaveTable::Spectrum> specs(nFrames, WaveTable::Spectrum(WaveTable::MAXH + 1));
        for (int f = 0; f < nFrames; ++f) {
            const double m = nFrames > 1 ? (double)f / (nFrames - 1) : 0.0;
            for (int n = 1; n <= WaveTable::MAXH; ++n)
                specs[f][n] = std::complex<double>(0.0, -def.harm(n, m)); // sine phase
        }
        wt.buildFromSpectra(std::move(specs));
    } else {
        wt.buildFromFunction(def.fn, nFrames);
    }
}

// All built-in tables, built once per process and shared read-only by every instance.
// the menu number of a built-in table, by name (menu numbers skip the Custom slot at 10)
inline int tableMenuIndex(const char* name)
{
    const auto& d = builtinTables();
    for (int i = 0; i < (int)d.size(); ++i) if (std::string(d[(size_t)i].name) == name) return i >= 10 ? i + 1 : i;
    return 0;
}

class TableBank
{
public:
    static const TableBank& get() { static TableBank bank; return bank; }
    const WaveTable& table(int i) const { return *tables[(size_t)std::clamp(i, 0, size() - 1)]; }
    int size() const { return (int)tables.size(); }
    // menu numbering: the imported table sits at 10 (where it always was); built-ins added later come after it
    static constexpr int CustomIndex = 10;
    static bool isCustom(int menuIndex) { return menuIndex == CustomIndex; }
    const WaveTable& forMenu(int menuIndex) const { return table(menuIndex > CustomIndex ? menuIndex - 1 : menuIndex); }
    int menuSize() const { return size() + 1; }
private:
    TableBank()
    {
        for (auto& d : builtinTables()) {
            tables.push_back(std::make_unique<WaveTable>());
            buildTable(*tables.back(), d);
        }
    }
    std::vector<std::unique_ptr<WaveTable>> tables;
};

} // namespace tf
