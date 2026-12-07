// Tailform — shared filter building block
#pragma once
#include <algorithm>
#include <cmath>

#ifndef M_PI
 #define M_PI 3.14159265358979323846
#endif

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
    void copyCoefsFrom(const SVF& o) { g = o.g; k = o.k; a1 = o.a1; a2 = o.a2; a3 = o.a3; }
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

} // namespace tf
