// Tailform — turn any audio into wavetable frames (no JUCE dependency, so it can be unit-tested)
//  - Serum-style wavetables (frame size from a 'clm ' chunk, or 2048-sample frames that loop cleanly)
//  - single-cycle waveforms
//  - any other sample: pitched -> one cycle per frame, following the pitch and phase-aligned;
//                      unpitched -> the spectral colour of each slice
#pragma once
#include "Wavetable.h"
#include <string>

namespace tf {

struct ImportResult
{
    std::vector<std::vector<float>> frames; // each WaveTable::N samples
    std::string mode, error;
    double detectedHz = 0;
    bool ok() const { return error.empty() && !frames.empty(); }
};

namespace detail {

inline float cubicAt(const std::vector<float>& x, double pos)
{
    const long n = (long)x.size();
    const long i = (long)std::floor(pos);
    const float f = (float)(pos - (double)i);
    auto at = [&](long k) { return x[(size_t)std::clamp(k, 0L, n - 1)]; };
    const float y0 = at(i - 1), y1 = at(i), y2 = at(i + 1), y3 = at(i + 2);
    return y1 + 0.5f * f * (y2 - y0 + f * (2 * y0 - 5 * y1 + 4 * y2 - y3 + f * (3 * (y1 - y2) + y3 - y0)));
}

// one cycle of length `len` starting at `start`, resampled to N points
inline std::vector<float> cycle(const std::vector<float>& x, double start, double len)
{
    std::vector<float> out(WaveTable::N);
    for (int i = 0; i < WaveTable::N; ++i) out[(size_t)i] = cubicAt(x, start + len * i / WaveTable::N);
    return out;
}

// rotate the cycle in time so its fundamental starts at sine phase (stops morphs from sounding phasey)
inline void alignPhase(std::vector<float>& frame)
{
    const int N = WaveTable::N;
    std::vector<std::complex<double>> b(N);
    for (int i = 0; i < N; ++i) b[(size_t)i] = frame[(size_t)i];
    fft(b, false);
    if (std::abs(b[1]) < 1e-6 * N) return;
    const double delta = std::arg(b[1]) + M_PI / 2; // sine has phase -pi/2
    for (int h = 1; h < N / 2; ++h) {
        const auto r = std::polar(1.0, -delta * h);
        b[(size_t)h] *= r; b[(size_t)(N - h)] = std::conj(b[(size_t)h]);
    }
    b[N / 2] = 0;
    fft(b, true);
    for (int i = 0; i < N; ++i) frame[(size_t)i] = (float)b[(size_t)i].real();
}

// normalised autocorrelation pitch detector (McLeod-style first strong peak). returns period in samples or 0.
inline double detectPeriod(const std::vector<float>& x, size_t pos, size_t win, double minP, double maxP, double& clarity)
{
    clarity = 0;
    const long lo = std::max(2L, (long)std::floor(minP)), hi = (long)std::ceil(maxP);
    if (hi <= lo || pos + win + (size_t)hi + 2 >= x.size()) return 0;
    std::vector<double> r((size_t)(hi + 2), 1.0);
    for (long lag = 1; lag <= hi + 1; ++lag) {
        double ac = 0, e1 = 0, e2 = 0;
        for (size_t i = pos; i < pos + win; ++i) {
            const double a = x[i], b = x[i + (size_t)lag];
            ac += a * b; e1 += a * a; e2 += b * b;
        }
        r[(size_t)lag] = (e1 > 1e-12 && e2 > 1e-12) ? ac / std::sqrt(e1 * e2) : 0.0;
    }
    // ignore the trivial peak around lag 0: only look after the correlation first drops below zero
    long start = 1;
    while (start <= hi && r[(size_t)start] > 0.0) ++start;
    if (start > hi) return 0;
    start = std::max(start, lo);
    double best = 0;
    for (long lag = start; lag <= hi; ++lag)
        if (r[(size_t)lag] > r[(size_t)lag - 1] && r[(size_t)lag] >= r[(size_t)lag + 1]) best = std::max(best, r[(size_t)lag]);
    if (best <= 0) return 0;
    for (long lag = start; lag <= hi; ++lag) {
        if (r[(size_t)lag] >= 0.85 * best && r[(size_t)lag] > r[(size_t)lag - 1] && r[(size_t)lag] >= r[(size_t)lag + 1]) {
            const double a = r[(size_t)lag - 1], b = r[(size_t)lag], c = r[(size_t)lag + 1];
            const double den = a - 2 * b + c;
            const double off = std::abs(den) > 1e-12 ? 0.5 * (a - c) / den : 0.0;
            clarity = b;
            return (double)lag + std::clamp(off, -0.5, 0.5);
        }
    }
    return 0;
}

inline std::vector<float> spectralFrame(const std::vector<float>& x, size_t pos)
{
    const int N = WaveTable::N;
    std::vector<std::complex<double>> b(N);
    for (int i = 0; i < N; ++i) {
        const double w = 0.5 - 0.5 * std::cos(2 * M_PI * i / (N - 1));
        b[(size_t)i] = pos + (size_t)i < x.size() ? x[pos + (size_t)i] * w : 0.0;
    }
    fft(b, false);
    // keep each bin's magnitude, give it a fixed phase so consecutive frames morph smoothly
    uint32_t seed = 0x9E3779B9u;
    for (int h = 1; h < N / 2; ++h) {
        seed = seed * 1664525u + 1013904223u;
        const double ph = (double)(seed >> 8) / 16777216.0 * 2 * M_PI;
        b[(size_t)h] = std::polar(std::abs(b[(size_t)h]), ph);
        b[(size_t)(N - h)] = std::conj(b[(size_t)h]);
    }
    b[0] = 0; b[N / 2] = 0;
    fft(b, true);
    std::vector<float> out((size_t)N);
    for (int i = 0; i < N; ++i) out[(size_t)i] = (float)b[(size_t)i].real();
    return out;
}

inline void thin(std::vector<std::vector<float>>& frames, int maxFrames)
{
    if ((int)frames.size() <= maxFrames) return;
    std::vector<std::vector<float>> out;
    for (int i = 0; i < maxFrames; ++i)
        out.push_back(frames[(size_t)std::lround((double)i * (frames.size() - 1) / (maxFrames - 1))]);
    frames.swap(out);
}

} // namespace detail

// mono: the audio; sr: its sample rate; clmFrameSize: from a Serum 'clm ' chunk, or 0
inline ImportResult importWavetable(std::vector<float> mono, double sr, int clmFrameSize = 0, int maxFrames = 64)
{
    using namespace detail;
    ImportResult res;
    const size_t n = mono.size();
    if (n < 16) { res.error = "The file is too short."; return res; }
    double mean = 0; for (float v : mono) mean += v; mean /= (double)n;
    float peak = 0; for (auto& v : mono) { v -= (float)mean; peak = std::max(peak, std::abs(v)); }
    if (peak < 1e-5f) { res.error = "The file is silent."; return res; }

    const int N = WaveTable::N;
    auto loopsCleanly = [&](size_t frame) {
        // in a real wavetable every frame is one cycle, so its end runs smoothly back into its start
        double rms = 0; for (float v : mono) rms += (double)v * v; rms = std::sqrt(rms / (double)n) + 1e-9;
        std::vector<double> gaps;
        for (size_t f = 0; f + 1 <= n / frame; ++f) {
            const size_t a = f * frame, b = a + frame - 1;
            const double predicted = mono[b] + (mono[b] - mono[b - 1]); // extrapolate one step
            gaps.push_back(std::abs(predicted - mono[a]) / rms);
        }
        std::nth_element(gaps.begin(), gaps.begin() + (long)gaps.size() / 2, gaps.end());
        return gaps[gaps.size() / 2] < 0.25;
    };

    if (clmFrameSize >= 16 && n >= (size_t)clmFrameSize) {
        for (size_t f = 0; f < n / (size_t)clmFrameSize; ++f)
            res.frames.push_back(cycle(mono, (double)f * clmFrameSize, clmFrameSize));
        res.mode = "wavetable (" + std::to_string(res.frames.size()) + " frames)";
    } else if (n % (size_t)N == 0 && n / (size_t)N >= 2 && n / (size_t)N <= 256 && loopsCleanly((size_t)N)) {
        for (size_t f = 0; f < n / (size_t)N; ++f)
            res.frames.emplace_back(mono.begin() + (long)(f * (size_t)N), mono.begin() + (long)((f + 1) * (size_t)N));
        res.mode = "wavetable (" + std::to_string(res.frames.size()) + " frames)";
    } else if (n <= 4096) {
        res.frames.push_back(cycle(mono, 0, (double)n));
        res.mode = "single cycle";
    } else {
        // long sample: is it pitched?
        const double minP = sr / 2000.0, maxP = sr / 20.0;
        const size_t win = (size_t)std::min<double>((double)n / 3, std::max(2048.0, 2.5 * maxP));
        std::vector<double> periods;
        for (int k = 0; k < 9; ++k) {
            const size_t pos = (size_t)((double)k / 9 * (double)(n > win + (size_t)maxP + 4 ? n - win - (size_t)maxP - 4 : 0));
            double cl; const double P = detectPeriod(mono, pos, win, minP, std::min(maxP, (double)(n - pos - win - 3)), cl);
            if (P > 0 && cl > 0.75) periods.push_back(P);
        }
        if (periods.size() >= 3) {
            std::sort(periods.begin(), periods.end());
            const double P = periods[periods.size() / 2];
            res.detectedHz = sr / P;
            const int F = (int)std::clamp((double)(n - (size_t)(3 * P)) / P, 1.0, (double)maxFrames);
            for (int f = 0; f < F; ++f) {
                const double pos = F > 1 ? (double)f / (F - 1) * ((double)n - 3 * P) : 0.0;
                double cl; const size_t lw = (size_t)std::max(1024.0, 2 * P);
                double lp = detectPeriod(mono, (size_t)pos, lw, 0.8 * P, 1.25 * P, cl);
                if (lp <= 0 || cl < 0.5) lp = P; // keep the global period where the local one is unclear
                auto c = cycle(mono, pos, lp);
                alignPhase(c);
                res.frames.push_back(std::move(c));
            }
            char hz[32]; std::snprintf(hz, sizeof hz, "%.0f Hz", res.detectedHz);
            res.mode = std::string("resynthesised, pitched (") + hz + ")";
        } else {
            const int F = (int)std::clamp((double)n / N, 4.0, (double)maxFrames);
            for (int f = 0; f < F; ++f)
                res.frames.push_back(spectralFrame(mono, (size_t)((double)f / std::max(1, F - 1) * (double)(n > (size_t)N ? n - (size_t)N : 0))));
            res.mode = "resynthesised, unpitched (spectral)";
        }
    }
    thin(res.frames, maxFrames);
    return res;
}

// pitch of a sample in Hz (0 if it has no clear pitch), from several windows
inline double detectPitchHz(const std::vector<float>& x, double sr)
{
    using namespace detail;
    const size_t n = x.size();
    const double minP = sr / 2000.0, maxP = sr / 20.0;
    const size_t win = (size_t)std::min<double>((double)n / 3, std::max(2048.0, 2.5 * maxP));
    if (n < win + (size_t)maxP + 8) return 0;
    std::vector<double> periods;
    for (int k = 0; k < 7; ++k) {
        const size_t pos = (size_t)((double)k / 7 * (double)(n - win - (size_t)maxP - 4));
        double cl; const double P = detectPeriod(x, pos, win, minP, maxP, cl);
        if (P > 0 && cl > 0.75) periods.push_back(P);
    }
    if (periods.size() < 3) return 0;
    std::sort(periods.begin(), periods.end());
    return sr / periods[periods.size() / 2];
}

// how noisy (0 = pure tone .. 1 = white noise) and how bright (spectral centroid, Hz) a sample is
inline void spectralCharacter(const std::vector<float>& x, double sr, float& flatness, float& centroidHz)
{
    const int N = 2048;
    double flatAcc = 0, cenAcc = 0; int frames = 0;
    std::vector<std::complex<double>> b(N);
    for (size_t pos = 0; pos + (size_t)N <= x.size() && frames < 40; pos += std::max<size_t>((size_t)N, x.size() / 40)) {
        for (int i = 0; i < N; ++i) b[(size_t)i] = x[pos + (size_t)i] * (0.5 - 0.5 * std::cos(2 * M_PI * i / (N - 1)));
        fft(b, false);
        double lg = 0, ar = 0, num = 0, den = 0;
        for (int k = 1; k < N / 2; ++k) {
            const double pw = std::norm(b[(size_t)k]) + 1e-12;
            lg += std::log(pw); ar += pw; num += pw * k * sr / N; den += pw;
        }
        const int K = N / 2 - 1;
        if (ar / K < 1e-10) continue;
        flatAcc += std::exp(lg / K) / (ar / K); cenAcc += num / den; ++frames;
    }
    flatness = frames ? (float)(flatAcc / frames) : 0.0f;
    centroidHz = frames ? (float)(cenAcc / frames) : 1000.0f;
}

// frames -> band-limited morphing WaveTable
inline void buildTableFromFrames(WaveTable& wt, const std::vector<std::vector<float>>& frames)
{
    std::vector<WaveTable::Spectrum> specs;
    std::vector<std::complex<double>> b(WaveTable::N);
    for (auto& fr : frames) {
        for (int i = 0; i < WaveTable::N; ++i) b[(size_t)i] = i < (int)fr.size() ? fr[(size_t)i] : 0.0f;
        fft(b, false);
        specs.emplace_back(b.begin(), b.begin() + WaveTable::MAXH + 1);
    }
    if (specs.empty()) specs.emplace_back(WaveTable::MAXH + 1);
    wt.buildFromSpectra(std::move(specs));
}

} // namespace tf
