// Tailform — the order of the processing blocks on the top (body + texture) path.
// The sub and the clean band under the split never go through these.
// ENV is the note's amp envelope: blocks before it work on the raw note (grit stays even as the note
// fades, tails get gated with the note); blocks after it get the enveloped sound and ring on after it.
#pragma once
#include <array>
#include <cstdint>

namespace tf {

enum Block : int { BlkGritA = 0, BlkFilter, BlkGritB, BlkEnv, BlkAmp, BlkPhaser, BlkChorus, BlkDelay, BlkSpace, NumBlocks };

inline const char* blockName(int b)
{
    static const char* n[NumBlocks] = { "GRIT", "FILTER", "GRIT 2", "ENV", "AMP", "PHASER", "CHORUS", "DELAY", "SPACE" };
    return n[b];
}

using ChainOrder = std::array<uint8_t, NumBlocks>;

inline ChainOrder defaultChain()
{
    ChainOrder o {};
    for (int i = 0; i < NumBlocks; ++i) o[(size_t)i] = (uint8_t)i;
    return o;
}

constexpr int factorial(int n) { return n <= 1 ? 1 : n * factorial(n - 1); }
constexpr int NumChainOrders = factorial(NumBlocks); // 362880: an order is stored as one integer (Lehmer code)

inline int encodeChain(const ChainOrder& o)
{
    int code = 0;
    for (int i = 0; i < NumBlocks; ++i) {
        int smaller = 0;
        for (int j = i + 1; j < NumBlocks; ++j) if (o[(size_t)j] < o[(size_t)i]) ++smaller;
        code += smaller * factorial(NumBlocks - 1 - i);
    }
    return code;
}

inline ChainOrder decodeChain(int code)
{
    if (code < 0 || code >= NumChainOrders) return defaultChain();
    std::array<bool, NumBlocks> used {};
    ChainOrder o {};
    for (int i = 0; i < NumBlocks; ++i) {
        const int f = factorial(NumBlocks - 1 - i);
        int k = code / f; code %= f;
        for (int b = 0; b < NumBlocks; ++b)
            if (!used[(size_t)b]) { if (k == 0) { o[(size_t)i] = (uint8_t)b; used[(size_t)b] = true; break; } --k; }
    }
    return o;
}

// move block b to position pos (0..NumBlocks-1), keeping the others in order
inline ChainOrder moveBlock(ChainOrder o, int b, int pos)
{
    int from = 0;
    for (int i = 0; i < NumBlocks; ++i) if (o[(size_t)i] == b) from = i;
    pos = pos < 0 ? 0 : pos >= NumBlocks ? NumBlocks - 1 : pos;
    if (from == pos) return o;
    const uint8_t v = o[(size_t)from];
    if (from < pos) for (int i = from; i < pos; ++i) o[(size_t)i] = o[(size_t)i + 1];
    else            for (int i = from; i > pos; --i) o[(size_t)i] = o[(size_t)i - 1];
    o[(size_t)pos] = v;
    return o;
}

} // namespace tf
