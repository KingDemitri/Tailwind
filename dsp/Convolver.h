// Tailform — zero-latency convolution for speaker cabinets.
// The first B taps run directly per sample; the rest of the IR runs as uniformly partitioned FFT convolution,
// computed one block ahead, so nothing is delayed and no latency has to be reported.
#pragma once
#include <array>
#include <cmath>
#include <complex>
#include <vector>
#include <memory>
#include <atomic>

#ifndef M_PI
 #define M_PI 3.14159265358979323846
#endif

namespace tf {

// fixed-size iterative complex FFT (float), twiddles precomputed
template <int N> struct FixedFFT
{
    std::array<std::complex<float>, N / 2> tw {};
    std::array<int, N> rev {};
    FixedFFT()
    {
        for (int i = 0; i < N / 2; ++i) tw[(size_t)i] = std::polar(1.0f, -2.0f * (float)M_PI * (float)i / (float)N);
        int bits = 0; while ((1 << bits) < N) ++bits;
        for (int i = 0; i < N; ++i) { int r = 0; for (int b = 0; b < bits; ++b) if (i >> b & 1) r |= 1 << (bits - 1 - b); rev[(size_t)i] = r; }
    }
    void run(std::complex<float>* a, bool inverse) const
    {
        for (int i = 0; i < N; ++i) if (i < rev[(size_t)i]) std::swap(a[i], a[rev[(size_t)i]]);
        for (int len = 2; len <= N; len <<= 1) {
            const int step = N / len;
            for (int i = 0; i < N; i += len)
                for (int j = 0; j < len / 2; ++j) {
                    auto w = tw[(size_t)(j * step)]; if (inverse) w = std::conj(w);
                    const auto u = a[i + j], v = a[i + j + len / 2] * w;
                    a[i + j] = u + v; a[i + j + len / 2] = u - v;
                }
        }
        if (inverse) { const float k = 1.0f / (float)N; for (int i = 0; i < N; ++i) a[i] *= k; }
    }
};

constexpr int ConvB = 128, ConvN = 2 * ConvB, ConvMaxTaps = 4096, ConvMaxParts = ConvMaxTaps / ConvB;

// an impulse response, prepared for the convolver (built off the audio thread, then swapped in)
struct ConvIR
{
    std::array<float, ConvB> head {};                               // taps 0..B-1, run directly
    std::vector<std::array<std::complex<float>, ConvN>> parts;      // spectra of taps B.., B at a time
    static const FixedFFT<ConvN>& fft() { static const FixedFFT<ConvN> f; return f; }
    static std::shared_ptr<ConvIR> make(const std::vector<float>& ir)
    {
        auto c = std::make_shared<ConvIR>();
        const int n = (int)std::min<size_t>(ir.size(), (size_t)ConvMaxTaps);
        for (int i = 0; i < std::min(n, ConvB); ++i) c->head[(size_t)i] = ir[(size_t)i];
        for (int start = ConvB; start < n; start += ConvB) {
            std::array<std::complex<float>, ConvN> s {};
            for (int i = 0; i < ConvB && start + i < n; ++i) s[(size_t)i] = ir[(size_t)(start + i)];
            fft().run(s.data(), false);
            c->parts.push_back(s);
        }
        return c;
    }
};

class Convolver
{
public:
    Convolver() : fdl((size_t)ConvMaxParts) {} // on the heap: engines are sometimes made on the stack
    void reset()
    {
        hist.fill(0.0f); hp = 0; pos = 0;
        cur.fill(0.0f); prevBlock.fill(0.0f); inBlock.fill(0.0f);
        for (auto& x : fdl) x.fill({});
        fdlHead = 0;
    }

    float tick(const ConvIR& ir, float x)
    {
        // direct head
        hist[(size_t)hp] = x;
        float y = 0.0f;
        int k = hp;
        for (int i = 0; i < ConvB; ++i) { y += ir.head[(size_t)i] * hist[(size_t)k]; k = k == 0 ? ConvB - 1 : k - 1; }
        hp = hp + 1 == ConvB ? 0 : hp + 1;
        // tail, prepared during the previous block
        y += cur[(size_t)pos];
        inBlock[(size_t)pos] = x;
        if (++pos == ConvB) { pos = 0; blockDone(ir); }
        return y;
    }

private:
    void blockDone(const ConvIR& ir)
    {
        // spectrum of [previous block, this block] (overlap-save) into the frequency-domain delay line
        fdlHead = fdlHead == 0 ? ConvMaxParts - 1 : fdlHead - 1;
        auto& X = fdl[(size_t)fdlHead];
        for (int i = 0; i < ConvB; ++i) { X[(size_t)i] = prevBlock[(size_t)i]; X[(size_t)(i + ConvB)] = inBlock[(size_t)i]; }
        ConvIR::fft().run(X.data(), false);
        prevBlock = inBlock;
        // the next block's tail: partition p (taps p*B..) meets the block p-1 blocks back
        std::array<std::complex<float>, ConvN> acc {};
        const int P = (int)ir.parts.size();
        for (int p = 0; p < P; ++p) {
            const auto& Xp = fdl[(size_t)((fdlHead + p) % ConvMaxParts)];
            const auto& H = ir.parts[(size_t)p];
            for (int i = 0; i < ConvN; ++i) acc[(size_t)i] += Xp[(size_t)i] * H[(size_t)i];
        }
        if (P > 0) ConvIR::fft().run(acc.data(), true);
        for (int i = 0; i < ConvB; ++i) cur[(size_t)i] = P > 0 ? acc[(size_t)(i + ConvB)].real() : 0.0f;
    }

    std::array<float, ConvB> hist {}, cur {}, prevBlock {}, inBlock {};
    std::vector<std::array<std::complex<float>, ConvN>> fdl;
    int hp = 0, pos = 0, fdlHead = 0;
};

} // namespace tf
