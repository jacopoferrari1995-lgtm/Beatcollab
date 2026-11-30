#pragma once
// HOLOGRAM: prende un ad-lib e lo proietta in 3D intorno alla testa.
// Indizi che usa l'orecchio: ritardo tra le orecchie (ITD), ombra della testa sull'orecchio lontano (ILD + filtro),
// dietro = piu' opaco, sopra/sotto = tacca del padiglione che si sposta, lontano = piu' basso, piu' scuro, piu' stanza,
// e l'effetto doppler quando si muove. Sei modi di volo, a tempo col BPM.
// OLOGRAMMA a zero: l'audio passa identico.
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace jholo
{
constexpr int kModes = 6;
inline const char* modeName (int i) { static const char* n[] = { "FERMO", "ORBITA", "PASSAGGIO", "SALTO", "SPIRALE", "PENDOLO" }; return n[juce::jlimit (0, kModes - 1, i)]; }
inline const char* modeLine (int i)
{
    static const char* n[] = { "lo metti tu dove vuoi, e li' resta", "gira intorno alla testa, a tempo", "ti passa davanti da sinistra a destra, col doppler",
                               "a ogni ad-lib salta in un punto nuovo", "gira e intanto sale e scende", "oscilla da un lato all'altro" };
    return n[juce::jlimit (0, kModes - 1, i)];
}
inline const char* speedName (int i) { static const char* n[] = { "1/4", "1/2", "1 BAT", "2 BAT", "4 BAT", "8 BAT" }; return n[juce::jlimit (0, 5, i)]; }
inline float speedBeats (int i) { static const float b[] = { 1, 2, 4, 8, 16, 32 }; return b[juce::jlimit (0, 5, i)]; }

struct Settings { float amount = 0; int mode = 0; float azim = 0, elev = 0, dist = 0.3f, size = 0.7f; int speed = 2; float doppler = 0.3f, room = 0.3f, outDb = 0; double bpm = 120, ppq = 0; bool playing = false; };

struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1.41f;
    void set (float fc, float sr, float q = 0.707f) { const float g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (10.0f, sr * 0.45f, fc) / sr); k = 1.0f / q; a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void tick (float x, float& l, float& b, float& h) { const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; l = v2; b = v1; h = x - k * v1 - v2; }
    float lp (float x) { float l, b, h; tick (x, l, b, h); return l; }
    float notch (float x, float depth) { float l, b, h; tick (x, l, b, h); return x - depth * k * b; }
};

class Engine
{
public:
    void prepare (double s, int maxBlock)
    {
        sr = (float) s; mb = juce::jmax (32, maxBlock);
        line.assign (kLine, 0.0f); w = 0;
        for (auto* v : { &rL, &rR, &wl, &wr, &am, &og }) v->assign ((size_t) mb, 0.0f);
        rev.setSampleRate (s); rev.reset();
        for (auto& e : ear) e = {};
        first = true; phase = 0; env = 0; quiet = 1 << 20; jumps = 0; rng.setSeed (77); amt = 0;
    }
    // per l'interfaccia: dov'e' il suono adesso (gradi, gradi, 0..1) e quanto suona
    std::atomic<float> uiAz { 0 }, uiEl { 0 }, uiD { 0.3f }, uiLvl { 0 }; std::atomic<int> uiJumps { 0 };

    void process (float* L, float* R, int n, const Settings& S)
    {
        // sincronia: se il brano suona, la fase segue la posizione della DAW
        const float beats = speedBeats (S.speed);
        if (S.playing) { const double target = std::fmod (S.ppq / beats, 1.0); double d = target - phase; d -= std::round (d); if (std::abs (d) > 0.02) phase = target < 0 ? target + 1 : target; }
        for (int o = 0; o < n; o += mb) chunk (L + o, R + o, juce::jmin (mb, n - o), S);
    }
private:
    static constexpr int kLine = 1 << 15;
    struct Ear { Svf shadow, back, air, pinna; };
    float sr = 44100; int mb = 512; bool first = true;
    std::vector<float> line, rL, rR, wl, wr, am, og; int w = 0;
    std::array<Ear, 2> ear;
    juce::Reverb rev; juce::Random rng;
    double phase = 0; float env = 0; int quiet = 0, jumps = 0; float amt = 0, outG = 1;
    // posizione smussata
    float x = 0, y = 0, z = 1, jx = 0, jy = 0, jz = 1;
    float dlL = 0, dlR = 0;

    float read (float d) const { const float rp = (float) w - d; const int i0 = (int) std::floor (rp); const float fr = rp - (float) i0; return line[(size_t) (i0 & (kLine - 1))] * (1 - fr) + line[(size_t) ((i0 + 1) & (kLine - 1))] * fr; }

    void target (const Settings& S, float& tx, float& ty, float& tz)
    {
        const float d2r = juce::MathConstants<float>::pi / 180.0f, tw = juce::MathConstants<float>::twoPi;
        float az = S.azim * d2r, el = S.elev * d2r, r = 0.35f + 0.65f * S.dist;
        const float ph = (float) phase;
        switch (S.mode)
        {
            case 1: az += S.size >= 0.98f ? tw * ph : std::sin (tw * ph) * S.size * juce::MathConstants<float>::pi; break;   // ampiezza piena = giro completo
            case 2: { const float L = 0.4f + 1.6f * S.size, xx = -L + 2 * L * ph, zz = 0.25f + 0.8f * S.dist; az = std::atan2 (xx, zz); r = juce::jlimit (0.2f, 1.6f, std::sqrt (xx * xx + zz * zz)); break; }
            case 3: { tx = jx; ty = jy; tz = jz; return; }
            case 4: az += tw * ph; el += std::sin (tw * ph * 2) * S.size * 0.7f; break;
            case 5: az += std::sin (tw * ph) * S.size * juce::MathConstants<float>::halfPi; break;
            default: break;
        }
        el = juce::jlimit (-0.8f, 1.5f, el);
        tx = std::sin (az) * std::cos (el) * r; ty = std::sin (el) * r; tz = std::cos (az) * std::cos (el) * r;
    }

    void chunk (float* L, float* R, int n, const Settings& S)
    {
        const float k = 1.0f - std::exp (-1.0f / (0.03f * sr));
        const float posK = 1.0f - std::exp (-1.0f / ((S.mode == 3 ? 0.03f : 0.06f) * sr));
        const float outT = juce::Decibels::decibelsToGain (S.outDb);
        const float beatsPerSec = (float) juce::jlimit (40.0, 300.0, S.bpm) / 60.0f;
        const double inc = beatsPerSec / (speedBeats (S.speed) * sr);
        if (first) { first = false; outG = outT; float a, b, c; Settings s2 = S; s2.mode = 0; target (s2, a, b, c); x = jx = a; y = jy = b; z = jz = c; }
        if (S.amount <= 0 && amt <= 1e-5f) { amt = 0; uiLvl.store (0); for (int i = 0; i < n; ++i) { line[(size_t) w] = 0.5f * (L[i] + R[i]); w = (w + 1) & (kLine - 1); } return; }
        const float thr = 0.018f; float pk = 0; const float dk = 1.0f - std::exp (-1.0f / (0.05f * sr));
        for (int i = 0; i < n; ++i)
        {
            amt += (S.amount - amt) * k; if (S.amount <= 0 && amt < 1e-5f) amt = 0;
            outG += (outT - outG) * k;
            am[(size_t) i] = amt; og[(size_t) i] = outG;
            phase += inc; if (phase >= 1) phase -= 1;
            const float m = 0.5f * (L[i] + R[i]);
            // SALTO: ad ogni attacco dopo una pausa, nuovo punto a caso
            const float a = std::abs (m); env += (a - env) * (a > env ? 0.2f : 0.0015f);
            if (env < thr * 0.5f) ++quiet;
            else if (env > thr && quiet > (int) (0.25f * sr))
            {
                quiet = 0; ++jumps;
                const float d2r = juce::MathConstants<float>::pi / 180.0f;
                const float az = (S.azim + (rng.nextFloat() * 2 - 1) * 180.0f * juce::jmax (0.15f, S.size)) * d2r, el = (S.elev + (rng.nextFloat() * 2 - 1) * 50.0f * S.size) * d2r;
                const float r = juce::jlimit (0.25f, 1.0f, 0.35f + 0.65f * S.dist + (rng.nextFloat() - 0.5f) * 0.4f * S.size);
                const float e2 = juce::jlimit (-0.8f, 1.4f, el);
                jx = std::sin (az) * std::cos (e2) * r; jy = std::sin (e2) * r; jz = std::cos (az) * std::cos (e2) * r;
            }
            else if (env > thr) quiet = 0;
            float tx, ty, tz; target (S, tx, ty, tz);
            x += (tx - x) * posK; y += (ty - y) * posK; z += (tz - z) * posK;
            const float r = std::sqrt (x * x + y * y + z * z) + 1e-6f;
            const float sAz = x / std::sqrt (x * x + z * z + 1e-9f), cAz = z / std::sqrt (x * x + z * z + 1e-9f), sEl = y / r, cEl = std::sqrt (juce::jmax (0.0f, 1 - sEl * sEl));
            const float dn = juce::jlimit (0.0f, 1.0f, (r - 0.35f) / 0.65f);   // 0 vicino, 1 lontano
            // ritardi: doppler (distanza / suono) + differenza tra le orecchie
            const float common = S.doppler * amt * (0.4f + r * 14.0f) / 343.0f * sr;   // a meta' ologramma i ritardi si accorciano: niente pettine col dritto
            const float itd = 0.00066f * sAz * cEl * sr * juce::jmin (1.0f, amt * 1.5f);
            const float tL = common + juce::jmax (0.0f, itd), tR = common + juce::jmax (0.0f, -itd);
            dlL += (tL - dlL) * dk; dlR += (tR - dlR) * dk;
            line[(size_t) w] = m;
            float e[2] = { read (dlL + 1.0f), read (dlR + 1.0f) };
            w = (w + 1) & (kLine - 1);
            if ((i & 15) == 0)
            {
                const float backAmt = juce::jmax (0.0f, -cAz) * cEl;
                for (int c = 0; c < 2; ++c)
                {
                    const float far = juce::jmax (0.0f, (c == 0 ? sAz : -sAz)) * cEl;
                    ear[(size_t) c].shadow.set (20000.0f * std::pow (2.0f, -3.6f * far), sr);
                    ear[(size_t) c].back.set (20000.0f * std::pow (2.0f, -2.0f * backAmt), sr);
                    ear[(size_t) c].air.set (20000.0f * std::pow (2.0f, -2.4f * dn), sr);
                    ear[(size_t) c].pinna.set (6500.0f * std::pow (2.0f, 0.6f * (sEl + 0.5f)), sr, 2.2f);
                }
            }
            const float gNear = 1.0f / (1.0f + 2.2f * dn);
            for (int c = 0; c < 2; ++c)
            {
                const float side = c == 0 ? -sAz : sAz;   // >0 = questo orecchio e' dal lato del suono
                auto& E = ear[(size_t) c];
                float v = E.shadow.lp (e[c]); v = E.back.lp (v); v = E.air.lp (v); v = E.pinna.notch (v, 0.35f + 0.25f * std::abs (sEl));
                v *= (1.0f + 0.25f * side * cEl) * gNear * 1.15f;
                (c == 0 ? wl : wr)[(size_t) i] = v;
            }
            rL[(size_t) i] = m * S.room * (0.25f + 0.9f * dn) * 0.5f;
            pk = juce::jmax (pk, a);
        }
        rR = rL;
        rev.setParameters ({ 0.55f + 0.4f * S.room, 0.45f, 1.0f, 0.0f, 1.0f, 0.0f });
        rev.processStereo (rL.data(), rR.data(), n);
        for (int i = 0; i < n; ++i)
        {
            const float a = am[(size_t) i], dG = std::cos (a * juce::MathConstants<float>::halfPi), wG = std::sin (a * juce::MathConstants<float>::halfPi);
            const float yl = (wl[(size_t) i] + rL[(size_t) i]) * og[(size_t) i], yr = (wr[(size_t) i] + rR[(size_t) i]) * og[(size_t) i];
            L[i] = L[i] * dG + yl * wG; R[i] = R[i] * dG + yr * wG;
        }
        const float r = std::sqrt (x * x + y * y + z * z) + 1e-6f;
        uiAz.store (std::atan2 (x, z) * 180.0f / juce::MathConstants<float>::pi); uiEl.store (std::asin (juce::jlimit (-1.0f, 1.0f, y / r)) * 180.0f / juce::MathConstants<float>::pi);
        uiD.store (juce::jlimit (0.0f, 1.0f, (r - 0.35f) / 0.65f)); uiLvl.store (juce::jmax (pk, uiLvl.load() * 0.8f)); uiJumps.store (jumps);
    }
};
}
