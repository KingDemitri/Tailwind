// Offline renderer: plays note sequences through the engine and writes WAVs.
#include "../dsp/FactoryPresets.h"
#include <cstdio>
#include <cstdint>
#include <string>
#include <map>

using namespace tf;

struct Note { float start, len; int note; float vel; };

static void writeWav(const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen(path.c_str(), "wb");
    const uint32_t n = (uint32_t)L.size(), dataBytes = n * 2 * 3;
    auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); w32(36 + dataBytes); std::fwrite("WAVEfmt ", 1, 8, f);
    w32(16); w16(1); w16(2); w32(sr); w32(sr * 6); w16(6); w16(24);
    std::fwrite("data", 1, 4, f); w32(dataBytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float v : { L[i], R[i] }) {
            int32_t s = (int32_t)std::lrint(std::clamp(v, -1.0f, 1.0f) * 8388607.0f);
            uint8_t b[3] = { (uint8_t)(s & 255), (uint8_t)((s >> 8) & 255), (uint8_t)((s >> 16) & 255) };
            std::fwrite(b, 1, 3, f);
        }
    std::fclose(f);
}

static std::vector<Note> patternRaw(const std::string& cat, const std::string& name);

// lines that live higher than an 808 (acid, psy, 80s, hyperpop) are written an octave up from the 808 register
static std::vector<Note> pattern(const std::string& cat, const std::string& name)
{
    auto s = patternRaw(cat, name);
    const bool sophieSub = name.find("SOPHIE") != std::string::npos && name.find("Plastic") == std::string::npos; // the subs sit low, like the references
    if (!sophieSub && (cat == "ACID" || cat == "PSY" || cat == "80s" || cat == "HYPERPOP")) for (auto& n : s) n.note += 12;
    return s;
}

static std::vector<Note> patternRaw(const std::string& cat, const std::string& name)
{
    if (name == "Tube Roller") {
        std::vector<Note> s; int pat[] = { 26, 26, 38, 26, 29, 26, 24, 26 };
        for (int bar = 0; bar < 4; ++bar) for (int i = 0; i < 8; ++i)
            s.push_back({ bar * 4 + i * 0.5f, 0.42f, pat[i] + (bar == 2 ? -2 : 0), i % 2 ? 0.8f : 1.0f });
        return s;
    }
    if (cat == "GRIT & INDUSTRIAL" && name == "Square Grind") {
        std::vector<Note> s;
        float pat[][3] = { {0,0.7f,24},{0.75f,0.2f,24},{1,0.2f,24},{1.5f,0.9f,24},{2.5f,0.2f,32},{2.75f,0.2f,32},{3,0.9f,31},
                           {4,0.7f,24},{4.75f,0.2f,24},{5,0.2f,24},{5.25f,0.2f,24},{5.5f,1.2f,25},{7,0.2f,36},{7.25f,0.2f,36},{7.5f,0.4f,31} };
        for (int rep = 0; rep < 2; ++rep) for (auto& n : pat) s.push_back({ rep * 8 + n[0], n[1], (int)n[2], 1 });
        return s;
    }
    if (cat == "808")
        return { {0, 1.5f, 26, 1}, {1.5f, 1.5f, 26, 0.9f}, {3, 0.5f, 26, 1}, {3.5f, 2.5f, 31, 1}, {5.5f, 2.5f, 26, 1},
                 {8, 1.5f, 26, 1}, {9.5f, 1.5f, 29, 0.9f}, {11, 1, 24, 1}, {12, 4, 26, 1} };
    if (cat == "SLIDES & FORMANT")
        return { {0, 2.2f, 24, 1}, {2, 2, 36, 1}, {4, 1.2f, 31, 1}, {5, 3, 34, 1},
                 {8, 2.2f, 24, 1}, {10, 1.2f, 29, 1}, {11, 1, 31, 1}, {11.9f, 4, 36, 1} };
    if (cat == "MOVEMENT" && name == "Shapeshifter")
        return { {0, 4, 26, 1}, {4, 4, 26, 1}, {8, 2, 29, 1}, {10, 6, 24, 1} };
    if (cat == "MOVEMENT") { // varied velocities, some legato overlaps
        std::vector<Note> s;
        float pat[][4] = { {0,0.9f,26,1.0f},{1,0.4f,26,0.5f},{1.5f,0.9f,29,0.8f},{2.5f,1.1f,26,1.0f},{3.5f,0.6f,31,0.6f},
                           {4,0.9f,24,0.9f},{5,0.4f,24,0.4f},{5.5f,1.0f,26,1.0f},{6.4f,1.6f,29,0.7f} };
        for (int rep = 0; rep < 2; ++rep) for (auto& n : pat) s.push_back({ rep * 8 + n[0], n[1], (int)n[2], n[3] });
        return s;
    }
    if (cat == "NEURO") { // 1/8-1/16 rhythm with a slide
        std::vector<Note> s;
        float pat[][4] = { {0,0.45f,26,1},{0.5f,0.2f,26,0.8f},{0.75f,0.7f,29,1},{1.5f,0.2f,26,0.7f},{1.75f,1.2f,24,1},
                           {3,0.45f,26,1},{3.5f,0.4f,31,0.9f},{4,0.2f,26,0.8f},{4.25f,0.2f,26,0.8f},{4.5f,1.4f,22,1},{6,1.9f,26,1} };
        for (int rep = 0; rep < 2; ++rep) for (auto& n : pat) s.push_back({ rep * 8 + n[0], n[1], (int)n[2], n[3] });
        return s;
    }
    if (cat == "WAVE") // long notes with gaps so the ducked room blooms
        return { {0, 3, 26, 1}, {4, 3, 24, 1}, {8, 2, 29, 1}, {10.5f, 1, 31, 1}, {12, 3.5f, 26, 1} };
    if (cat == "TEXTURE" || cat == "808")
        return cat == "808" ? std::vector<Note>{ {0, 1.5f, 26, 1}, {1.5f, 1.5f, 26, 0.9f}, {3, 0.5f, 26, 1}, {3.5f, 2.5f, 31, 1}, {5.5f, 2.5f, 26, 1},
                                                 {8, 1.5f, 26, 1}, {9.5f, 1.5f, 29, 0.9f}, {11, 1, 24, 1}, {12, 4, 26, 1} }
                            : std::vector<Note>{ {0, 3, 26, 1}, {4, 1, 26, 0.9f}, {5, 1, 29, 1}, {6, 2, 24, 1}, {8, 4, 22, 1} };
    if (cat == "ACID") { // 16ths with slides (overlaps) and accents (velocity 1)
        std::vector<Note> s;
        const int notes[16] = { 24, 24, 36, 24, 27, 24, 31, 36, 24, 24, 34, 24, 29, 31, 24, 36 };
        const bool slide[16] = { 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0 };
        const bool acc[16]   = { 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0 };
        for (int rep = 0; rep < 4; ++rep) for (int i = 0; i < 16; ++i)
            s.push_back({ rep * 4 + i * 0.25f, slide[i] ? 0.3f : 0.18f, notes[i], acc[i] ? 1.0f : 0.6f });
        return s;
    }
    if (cat == "PSY") { // kick - bass - bass - bass
        std::vector<Note> s;
        for (int beat = 0; beat < 16; ++beat) for (int k = 1; k < 4; ++k)
            s.push_back({ beat + k * 0.25f, 0.2f, beat % 8 >= 6 ? 26 : 24, k == 1 ? 0.95f : 0.7f });
        return s;
    }
    if (cat == "KOAN SOUND") { // matches the reference clips' register and rhythm
        std::vector<Note> s;
        if (name.find("Reflex") != std::string::npos) { const int nn[8] = { 31, 31, 34, 31, 29, 31, 36, 31 };
            for (int i = 0; i < 20; ++i) s.push_back({ i * 0.8f, 0.45f, nn[i % 8], 1 }); return s; }
        const int nn[8] = { 33, 33, 36, 31, 33, 38, 36, 31 };
        for (int i = 0; i < 8; ++i) s.push_back({ i * 2.0f, 2.3f, nn[i], 1 }); // overlapping: legato slides
        return s;
    }
    if (cat == "HARDCORE KICKS") { // four on the floor; frenchcore kicks carry the melody
        std::vector<Note> s;
        const bool fc = name.find("Frenchcore") != std::string::npos || name.find("Uptempo") != std::string::npos;
        const int mel[8] = { 29, 29, 29, 32, 31, 31, 27, 26 };
        for (int b = 0; b < 16; ++b) s.push_back({ (float)b, fc ? 0.85f : 0.7f, fc ? mel[b % 8] : 29, 1 });
        return s;
    }
    if (cat == "NEO-GRIME") { // grime phrasing: short notes and held ones, a slide, around C2 (the presets sit two octaves down)
        std::vector<Note> s; const float t[8] = { 0, 0.75f, 1.5f, 2, 4, 4.75f, 5.5f, 6 }; const float len[8] = { 0.5f, 0.5f, 0.4f, 1.8f, 0.5f, 0.5f, 0.4f, 1.9f };
        const int nn[8] = { 38, 38, 41, 36, 38, 38, 43, 41 };
        for (int i = 0; i < 8; ++i) s.push_back({ t[i], len[i], nn[i], 1 });
        return s;
    }
    if (cat == "SCENE MORPHS") { // the same note over and over, so every scene gets its turn (twice)
        std::vector<Note> s; const int nn[8] = { 29, 29, 29, 29, 32, 32, 27, 27 };
        for (int b = 0; b < 8; ++b) s.push_back({ b * 2.0f, 1.9f, nn[b], 1 });
        return s;
    }
    if (cat == "GRIME & NEURO") { // two-bar notes so the slow movement shows, one 1/8 bar for articulation
        std::vector<Note> s; const int nn[4] = { 29, 29, 32, 27 };
        for (int b = 0; b < 4; ++b) s.push_back({ b * 4.0f, 3.9f, nn[b] + (name.find("Grime") != std::string::npos ? 7 : 0), 1 });
        return s;
    }
    if (cat == "HARDSTYLE") {
        std::vector<Note> s;
        if (name.find("Reverse") != std::string::npos) { for (int b = 0; b < 16; ++b) s.push_back({ b + 0.5f, 0.5f, b % 8 < 4 ? 26 : 29, 1 }); return s; }
        const int mel[8] = { 26, 26, 26, 29, 31, 31, 29, 24 };
        for (int b = 0; b < 16; ++b) s.push_back({ (float)b, 0.6f, mel[b % 8], 1 });
        return s;
    }
    if (cat == "BAILE FUNK") { // tamborzao-style accents
        std::vector<Note> s;
        const float hits[] = { 0, 0.75f, 1.5f, 2.0f, 2.75f, 3.5f };
        const int nn[] = { 26, 26, 29, 26, 24, 31 };
        for (int bar = 0; bar < 4; ++bar) for (int i = 0; i < 6; ++i) s.push_back({ bar * 4 + hits[i], i == 5 ? 0.9f : 0.5f, nn[i], 1 });
        return s;
    }
    if (cat == "80s") { // eighth-note octave line
        std::vector<Note> s; const int root[4] = { 24, 24, 20, 22 };
        for (int bar = 0; bar < 4; ++bar) for (int i = 0; i < 8; ++i) s.push_back({ bar * 4 + i * 0.5f, 0.38f, root[bar] + (i % 2 ? 12 : 0), 0.85f });
        return s;
    }
    if (cat == "HYPERPOP")
        return { {0, 0.7f, 29, 1}, {1, 0.4f, 29, 1}, {1.5f, 0.9f, 34, 1}, {3, 0.5f, 31, 1}, {4, 0.7f, 29, 1}, {5, 0.4f, 36, 1}, {5.5f, 1.2f, 24, 1},
                 {8, 0.7f, 29, 1}, {9, 0.4f, 29, 1}, {9.5f, 0.9f, 34, 1}, {11, 0.5f, 31, 1}, {12, 3, 24, 1} };
    if (cat == "REVERSE")
        return { {0, 1.8f, 26, 1}, {2, 1.8f, 26, 1}, {4, 1.8f, 29, 1}, {6, 1.8f, 24, 1}, {8, 0.5f, 26, 1}, {8.5f, 0.5f, 26, 1}, {9, 3, 26, 1} };
    if (cat == "NOISE" || cat == "AMP & DRIVE" || cat == "ROLLERS & REESE") {
        std::vector<Note> s;
        float pat[][4] = { {0,0.9f,26,1},{1,0.4f,26,0.8f},{1.5f,0.9f,29,1},{2.5f,1.4f,24,1},{4,0.9f,26,1},{5,0.4f,31,0.8f},{5.5f,2.4f,22,1} };
        for (int rep = 0; rep < 2; ++rep) for (auto& n : pat) s.push_back({ rep * 8 + n[0], n[1], (int)n[2], n[3] });
        return s;
    }
    // long held notes for everything tail-oriented
    return { {0, 8, 26, 1}, {10, 8, 24, 1}, {20, 4, 22, 1}, {24, 4, 29, 1} };
}

int main(int argc, char** argv)
{
    const std::string outDir = argc > 1 ? argv[1] : ".";
    const int sr = 48000;
    int idx = 0;
    for (auto& fp : factoryPresets()) {
        ++idx;
        const auto seq = pattern(fp.category, fp.name);
        Params prm = fp.p;
        prm.scenes[0] = patchFromParams(fp.p); prm.editScene = 0;
        if (prm.sceneCount > 1) computeSceneGains(prm);
        Engine e; e.p = prm; e.prepare((float)sr); e.setTransport(140.0, false, 0.0);
        const float spb = 60.0f / 140.0f;
        float endT = 0; for (auto& n : seq) endT = std::max(endT, (n.start + n.len) * spb);
        const int total = (int)((endT + 1.5f) * sr);
        // event list
        std::multimap<int, std::pair<int, float>> ev; // sample -> (note, vel) ; vel<0 => off
        for (auto& n : seq) {
            ev.insert({ (int)(n.start * spb * sr), { n.note, n.vel } });
            ev.insert({ (int)((n.start + n.len) * spb * sr) - 1, { n.note, -1.0f } });
        }
        std::vector<float> L(total), R(total);
        int pos = 0; auto it = ev.begin();
        while (pos < total) {
            int next = total;
            if (it != ev.end()) next = std::min(next, it->first);
            const int len = std::min(next - pos, 64);
            if (len > 0) { e.process(&L[pos], &R[pos], len); pos += len; continue; }
            // offs before ons at the same sample are handled by insertion order (-1 shifts offs earlier)
            if (it->second.second < 0) e.noteOff(it->second.first); else e.noteOn(it->second.first, it->second.second);
            ++it;
        }
        float pk = 1e-9f; for (int i = 0; i < total; ++i) pk = std::max({ pk, std::abs(L[i]), std::abs(R[i]) });
        const float g = 0.891f / pk; // normalise to -1 dBFS
        for (int i = 0; i < total; ++i) { L[i] *= g; R[i] *= g; }
        std::string fname = fp.name; for (auto& c : fname) if (c == ' ' || c == '/' || c == '&') c = '_';
        char num[16]; std::snprintf(num, sizeof num, "%02d_", idx);
        writeWav(outDir + "/" + num + fname + ".wav", L, R, sr);
        std::printf("%-22s %.1fs  raw peak %.2f\n", fp.name.c_str(), total / (float)sr, pk);
    }
}
