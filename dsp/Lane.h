// Tailform — motion lanes: breakpoint curves over the life of a note
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

namespace tf {

struct LanePoint { float t; float v; float curve = 0.0f; }; // curve shapes the segment ending at this point

class Lane
{
public:
    Lane() = default;
    Lane(std::initializer_list<LanePoint> p) : pts(p) {}

    std::vector<LanePoint> pts;
    bool loop = false;
    bool sync = false;    // times are in beats (quarter notes) instead of seconds
    bool freeRun = false; // keeps running across notes instead of restarting at each note-on
    int loopStart = 0, loopEnd = -1; // point indices; -1 = last
    float timeScale = 1.0f;          // stretch the whole lane (e.g. follow note length / tempo)

    float eval(float t) const
    {
        if (pts.empty()) return 0.0f;
        t /= std::max(timeScale, 1e-4f);
        const int le = loopEnd < 0 ? (int)pts.size() - 1 : loopEnd;
        if (loop && le > loopStart) {
            const float ts = pts[loopStart].t, te = pts[le].t;
            if (t > te && te > ts) t = ts + std::fmod(t - ts, te - ts);
        }
        if (t <= pts.front().t) return pts.front().v;
        if (t >= pts.back().t) return pts.back().v;
        // few points: linear scan is fine
        size_t i = 1;
        while (i < pts.size() && pts[i].t < t) ++i;
        const auto& a = pts[i - 1];
        const auto& b = pts[i];
        float u = (t - a.t) / std::max(b.t - a.t, 1e-6f);
        if (std::abs(b.curve) > 1e-3f) u = (std::exp(b.curve * u) - 1.0f) / (std::exp(b.curve) - 1.0f);
        return a.v + (b.v - a.v) * u;
    }
};

} // namespace tf
