#pragma once
// SIREN: strumento per i passaggi. Suoni una nota e parte un effetto intonato su quella nota e lungo quanto vuoi, a tempo col BPM:
// RISER, CADUTA, SIRENA, ALLARME, IMPATTO, SWEEP, REVERSE, DROP 808.
// Il riser arriva sulla nota che suoni, la caduta parte da li', l'impatto e il drop 808 sono intonati sulla nota.
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace jsir
{
constexpr int kTypes = 8, kVoices = 10, kActive = 6;
inline const char* typeName (int i) { static const char* n[] = { "RISER", "CADUTA", "SIRENA", "ALLARME", "IMPATTO", "SWEEP", "REVERSE", "DROP 808" }; return n[juce::jlimit (0, kTypes - 1, i)]; }
inline const char* typeLine (int i)
{
    static const char* n[] = { "sale e arriva sulla nota che suoni, alla fine della lunghezza", "parte dalla nota e cade, sfumando", "sirena che sale e scende a tempo",
                               "due toni alternati a tempo, come un allarme", "colpo grosso intonato: sub, rumore e coda", "rumore filtrato che sale (senza nota)",
                               "risucchio al contrario che esplode sulla fine", "808 che scende dalla nota per tutta la lunghezza" };
    return n[juce::jlimit (0, kTypes - 1, i)];
}
inline const char* lenName (int i) { static const char* n[] = { "1/2 BAT", "1 BAT", "2 BAT", "4 BAT", "8 BAT", "16 BAT" }; return n[juce::jlimit (0, 5, i)]; }
inline float lenBeats (int i) { static const float b[] = { 2, 4, 8, 16, 32, 64 }; return b[juce::jlimit (0, 5, i)]; }

struct Settings { int type = 0, len = 2; float range = 24, tone = 0.5f, noise = 0.3f, drive = 0.2f, width = 0.6f, echo = 0.0f, space = 0.3f, levelDb = 0; double bpm = 120; };

struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1.41f;
    void set (float fc, float sr, float q = 0.707f) { const float g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (15.0f, sr * 0.45f, fc) / sr); k = 1.0f / q; a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void tick (float x, float& l, float& b, float& h) { const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; l = v2; b = v1; h = x - k * v1 - v2; }
    float lp (float x) { float l, b, h; tick (x, l, b, h); return l; }
    float bp (float x) { float l, b, h; tick (x, l, b, h); return b; }
    float hp (float x) { float l, b, h; tick (x, l, b, h); return h; }
};

// la curva di un tipo: semitoni rispetto alla nota e volume, al punto p (0..1) della lunghezza. Serve anche al disegno.
inline void curve (int type, float p, float range, float beats, float& semi, float& amp)
{
    p = juce::jlimit (0.0f, 1.0f, p);
    const float tw = juce::MathConstants<float>::twoPi;
    switch (type)
    {
        case 0: semi = -range * std::pow (1 - p, 1.5f); amp = std::pow (p, 1.6f); break;
        case 1: semi = -range * std::pow (p, 0.7f); amp = std::pow (1 - p, 1.5f); break;
        case 2: { const float cyc = beats / 2.0f; semi = range * 0.5f * (0.5f - 0.5f * std::cos (tw * p * cyc)); amp = 1; break; }
        case 3: { const float steps = beats * 2.0f; semi = ((int) (p * steps) % 2 == 0) ? 0.0f : juce::jmax (3.0f, range / 3.0f); amp = 1; break; }
        case 4: semi = 0; amp = std::pow (1 - p, 3.0f); break;
        case 5: semi = 0; amp = std::pow (p, 1.3f); break;
        case 6: semi = -range * 0.25f * (1 - p); amp = std::pow (p, 3.0f); break;
        default: semi = -range * (1 - std::pow (1 - p, 2.2f)); amp = p < 0.97f ? 1.0f : (1 - p) / 0.03f; break;
    }
}

class Engine
{
public:
    void prepare (double s, int maxBlock)
    {
        sr = (float) s; mb = juce::jmax (32, maxBlock);
        for (auto& v : vo) v = {};
        for (auto* b : { &bl, &br, &rl, &rr }) b->assign ((size_t) mb, 0.0f);
        for (auto& d : dl) d.assign (kDl, 0.0f); dw = 0;
        rev.setSampleRate (s); rev.reset(); lvl = 1; rng.setSeed (99);
        for (auto& f : dc) f.set (25.0f, sr);
    }
    void noteOn (int note, float vel, const Settings& S)
    {
        // troppe voci: la piu' vecchia si chiude in 6 ms (niente taglio secco), la nuova va in uno slot libero
        int playing = 0, oldestI = -1; double oldest = -1;
        for (int i = 0; i < kVoices; ++i) { auto& q = vo[(size_t) i]; if (q.on && q.t < q.T) { ++playing; if (q.t > oldest) { oldest = q.t; oldestI = i; } } }
        if (playing >= kActive && oldestI >= 0) { auto& q = vo[(size_t) oldestI]; q.heldP = (float) (q.t / q.T); q.T = (float) q.t; q.rel = 0.006f; q.held = true; }
        int slot = -1; float least = 2;
        for (int i = 0; i < kVoices; ++i) if (! vo[(size_t) i].on) { slot = i; break; }
        if (slot < 0) for (int i = 0; i < kVoices; ++i) if (vo[(size_t) i].relEnv < least) { least = vo[(size_t) i].relEnv; slot = i; }
        auto& v = vo[(size_t) slot];
        const bool steal = v.on;
        v = {}; v.on = true; v.note = note; v.vel = vel; v.type = S.type; v.range = S.range;
        v.T = (float) (lenBeats (S.len) * 60.0 / juce::jlimit (40.0, 300.0, S.bpm)); v.beats = lenBeats (S.len);
        v.rel = v.type == 4 ? 0.02f : 0.03f; v.fade = steal ? 0.0f : 1.0f; v.steal = steal ? 1.0f : 0.0f;
        for (int k = 0; k < 5; ++k) v.ph[(size_t) k] = rng.nextFloat();
        uiStart.store (uiStart.load() + 1); uiType.store (S.type); uiT.store (v.T);
    }
    void allOff() { for (auto& v : vo) if (v.on) v.t = juce::jmax (v.t, (double) v.T); }
    std::atomic<int> uiStart { 0 }, uiType { 0 }; std::atomic<float> uiT { 1 }, uiPos { -1 }, uiLvl { 0 };

    void render (float* L, float* R, int n, const Settings& S)
    {
        for (int o = 0; o < n; o += mb) chunk (L + o, R + o, juce::jmin (mb, n - o), S);
    }
private:
    static constexpr int kDl = 1 << 18;
    struct Voice
    {
        bool on = false; int note = 60, type = 0; float vel = 1, range = 24, T = 1, beats = 4, rel = 0.03f, fade = 1, steal = 0;
        double t = 0; std::array<double, 5> ph {}; double sub = 0; Svf f1, f2, n1, n2; float relEnv = 1, crk = 0; bool held = false; float heldP = 1;
    };
    float sr = 44100; int mb = 512;
    std::array<Voice, kVoices> vo;
    std::vector<float> bl, br, rl, rr; std::array<std::vector<float>, 2> dl; int dw = 0;
    juce::Reverb rev; juce::Random rng; float lvl = 1; std::array<Svf, 2> dc;

    static float soft (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f), x); }   // non supera mai 0 dB
    static float mtof (float m) { return 440.0f * std::pow (2.0f, (m - 69.0f) / 12.0f); }
    float noise() { return rng.nextFloat() * 2 - 1; }

    void chunk (float* L, float* R, int n, const Settings& S)
    {
        std::fill (bl.begin(), bl.begin() + n, 0.0f); std::fill (br.begin(), br.begin() + n, 0.0f);
        float pos = -1;
        for (auto& v : vo)
        {
            if (! v.on) continue;
            for (int i = 0; i < n; ++i)
            {
                float p = (float) (v.t / v.T);
                if (v.held) p = juce::jmin (p, v.heldP);
                float semi, amp; curve (v.type, p, v.range, v.beats, semi, amp);
                if (v.t >= v.T) { v.relEnv -= 1.0f / (v.rel * sr); if (v.relEnv <= 0) { v.on = false; break; } }
                const float atk = juce::jmin (1.0f, (float) v.t / 0.004f);
                if (v.steal > 0) v.steal = juce::jmax (0.0f, v.steal - 1.0f / (0.004f * sr));
                const float f = mtof ((float) v.note + semi);
                float a = 0, b = 0;
                const float bright = S.tone;
                if ((i & 15) == 0)
                {
                    float cut = 200.0f;
                    switch (v.type)
                    {
                        case 0: cut = 300.0f * std::pow (2.0f, p * (4.0f + 3.0f * bright)); break;
                        case 1: cut = 300.0f * std::pow (2.0f, (1 - p) * (4.0f + 3.0f * bright)); break;
                        case 2: case 3: cut = f * (2.0f + 3.0f * bright); break;
                        case 5: cut = 200.0f * std::pow (2.0f, p * (5.0f + 1.5f * bright)); break;
                        case 6: cut = 3000.0f + 6000.0f * bright; break;
                        default: cut = 2000.0f + 6000.0f * bright; break;
                    }
                    v.f1.set (cut, sr, v.type == 5 ? 4.0f : 1.1f); v.f2.set (cut, sr, v.type == 5 ? 4.0f : 1.1f);
                    v.n1.set (v.type == 4 ? 900.0f + 3000.0f * bright : 3000.0f + 5000.0f * bright, sr, 0.8f);
                }
                auto saw = [&] (int k, float fr) { v.ph[(size_t) k] += fr / sr; v.ph[(size_t) k] -= std::floor (v.ph[(size_t) k]); return (float) (v.ph[(size_t) k] * 2.0 - 1.0); };
                switch (v.type)
                {
                    case 0: case 1:
                    {   // supersaw che si allarga
                        const float det = 0.003f + 0.012f * (v.type == 0 ? p : 1 - p);
                        const float s0 = saw (0, f), s1 = saw (1, f * (1 + det)), s2 = saw (2, f * (1 - det)), s3 = saw (3, f * (1 + det * 2.1f)), s4 = saw (4, f * (1 - det * 1.9f));
                        a = (s0 + s1 * 0.8f + s3 * 0.6f) * 0.35f; b = (s0 + s2 * 0.8f + s4 * 0.6f) * 0.35f;
                        a = v.f1.lp (a); b = v.f2.lp (b);
                        const float nz = v.n1.hp (noise()) * S.noise * (v.type == 0 ? p * p : 1 - p);
                        a += nz * 0.5f; b += nz * 0.5f;
                        break;
                    }
                    case 2: case 3:
                    {   // corno: quadra + sinusoide, filtrata a banda
                        const float sq = saw (0, f) > 0 ? 0.6f : -0.6f;
                        const float si = std::sin ((float) (v.ph[1] = std::fmod (v.ph[1] + f / sr, 1.0)) * juce::MathConstants<float>::twoPi);
                        float x = sq * 0.6f + si * 0.6f; x = v.f1.bp (x) * 1.1f + si * 0.2f;
                        a = b = x + v.n1.hp (noise()) * S.noise * 0.08f;
                        break;
                    }
                    case 4:
                    {   // impatto: sub con picchiata, rumore e scrocchio iniziale
                        const float pf = f * (1.0f + 3.0f * std::exp (-(float) v.t / 0.035f));
                        v.sub += pf / sr; v.sub -= std::floor (v.sub);
                        const float s = std::sin ((float) v.sub * juce::MathConstants<float>::twoPi) * 0.85f;
                        const float nz = v.n1.lp (noise()) * std::exp (-(float) v.t / 0.12f) * (0.4f + S.noise);
                        const float click = std::exp (-(float) v.t / 0.004f) * 0.6f;
                        a = b = s + nz + click;
                        b = s + v.n2.lp (noise()) * std::exp (-(float) v.t / 0.12f) * (0.4f + S.noise) + click;
                        break;
                    }
                    case 5:
                    {   // sweep di rumore
                        a = v.f1.bp (noise()) * 0.7f; b = v.f2.bp (noise()) * 0.7f;
                        break;
                    }
                    case 6:
                    {   // reverse: rumore metallico + nota che cresce
                        const float s = std::sin ((float) (v.ph[0] = std::fmod (v.ph[0] + f / sr, 1.0)) * juce::MathConstants<float>::twoPi);
                        const float s2 = std::sin ((float) (v.ph[1] = std::fmod (v.ph[1] + f * 2.01f / sr, 1.0)) * juce::MathConstants<float>::twoPi);
                        const float nz = v.n1.hp (noise()) * (0.4f + S.noise);
                        a = s * 0.5f + s2 * 0.2f + nz * 0.5f; b = s * 0.5f + s2 * 0.2f + v.n2.hp (noise()) * (0.4f + S.noise) * 0.5f;
                        a = v.f1.lp (a); b = v.f2.lp (b);
                        break;
                    }
                    default:
                    {   // drop 808
                        v.sub += f / sr; v.sub -= std::floor (v.sub);
                        const float s = std::sin ((float) v.sub * juce::MathConstants<float>::twoPi);
                        a = b = s * 1.0f + std::exp (-(float) v.t / 0.003f) * 0.4f;
                        break;
                    }
                }
                const float g = amp * atk * v.relEnv * v.vel * (v.steal > 0 ? 1 - v.steal : 1.0f) * 0.36f;
                bl[(size_t) i] += a * g; br[(size_t) i] += b * g;
                v.t += 1.0 / sr;
            }
            if (v.on) pos = juce::jmax (pos, (float) (v.t / v.T));
        }
        uiPos.store (pos);
        // bus: drive, larghezza, eco a 1/8 puntato, stanza, volume
        const float lvT = juce::Decibels::decibelsToGain (S.levelDb);
        const float gd = 1.0f + S.drive * 12.0f, gn = 1.0f / std::tanh (gd * 0.6f) * 0.6f;
        const float dly = (float) (0.75 * 60.0 / juce::jlimit (40.0, 300.0, S.bpm)) * sr;
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float a = bl[(size_t) i], b = br[(size_t) i];
            if (S.drive > 0.001f) { a = std::tanh (a * gd) * gn; b = std::tanh (b * gd) * gn; }
            const float m = 0.5f * (a + b), sd = 0.5f * (a - b) * (S.width * 2.0f);
            a = m + sd; b = m - sd;
            // eco ping-pong
            const int rp = (int) (dw - dly) & (kDl - 1);
            const float eL = dl[0][(size_t) rp], eR = dl[1][(size_t) rp];
            dl[0][(size_t) dw] = m * S.echo + eR * 0.45f; dl[1][(size_t) dw] = eL * 0.45f; dw = (dw + 1) & (kDl - 1);
            a += eL * 0.6f; b += eR * 0.6f;
            bl[(size_t) i] = a; br[(size_t) i] = b; rl[(size_t) i] = (a + b) * 0.5f * S.space * 0.4f; rr[(size_t) i] = rl[(size_t) i];
        }
        rev.setParameters ({ 0.85f, 0.4f, 1.0f, 0.0f, 1.0f, 0.0f });
        rev.processStereo (rl.data(), rr.data(), n);
        for (int i = 0; i < n; ++i)
        {
            lvl += (lvT - lvl) * 0.002f;
            L[i] = soft (dc[0].hp (bl[(size_t) i] + rl[(size_t) i]) * lvl); R[i] = soft (dc[1].hp (br[(size_t) i] + rr[(size_t) i]) * lvl);
            pk = juce::jmax (pk, std::abs (L[i]), std::abs (R[i]));
        }
        uiLvl.store (juce::jmax (pk, uiLvl.load() * 0.85f));
    }
};
}
