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

    // a looping lane with its swing scaled around the loop's centre: 0 = still (holds the centre), 1 = as drawn,
    // 2 = twice the swing. One-shot lanes (no loop) are part of the sound's shape and are left alone. logDomain for Hz.
    float evalMoved(float t, float amount, bool logDomain = false) const
    {
        const float v = eval(t);
        if (! loop || std::abs(amount - 1.0f) < 1e-4f || pts.size() < 2) return v;
        const int le = loopEnd < 0 ? (int)pts.size() - 1 : loopEnd;
        if (le <= loopStart) return v;
        float c = 0; int n = 0;
        for (int i = loopStart; i <= le; ++i) { c += logDomain ? std::log2(std::max(pts[(size_t)i].v, 1.0f)) : pts[(size_t)i].v; ++n; }
        c /= (float)n;
        if (logDomain) return std::exp2(c + amount * (std::log2(std::max(v, 1.0f)) - c));
        return c + amount * (v - c);
    }
};

} // namespace tf
