#pragma once
// CYBER HACK: il suono e' diviso in 16 nodi (16 sedicesimi, o 16 ottavi) a tempo col brano.
// Su ogni nodo puoi lanciare un exploit: STUTTER, RIPETI, REVERSE, CRUSH, GIU' (meta' velocita'), STOP (tape stop), GATE, FILTRO.
// Tutto legge da una memoria dell'audio appena passato, quindi niente latenza; al cambio di nodo c'e' una dissolvenza corta (niente click).
// Nodi tutti vuoti: l'audio passa identico.
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace jhack
{
constexpr int kSteps = 16, kExploits = 9;
inline const char* exploitName (int i) { static const char* n[] = { "---", "STUTTER", "RIPETI", "REVERSE", "CRUSH", "GIU'", "STOP", "GATE", "FILTRO" }; return n[juce::jlimit (0, kExploits - 1, i)]; }
inline const char* exploitLine (int i)
{
    static const char* n[] = { "nodo libero: passa com'e'", "ripete il primo pezzetto del nodo", "ripete il nodo prima", "il nodo prima, al contrario", "bit e campioni spaccati",
                               "a meta' velocita': un'ottava sotto", "il nastro si ferma", "taglia a raffica", "filtro che si chiude" };
    return n[juce::jlimit (0, kExploits - 1, i)];
}
struct Settings { std::array<int, kSteps> step {}; float mix = 1, bits = 0.6f, outDb = 0; int grid = 0; double bpm = 120, ppq = 0; bool playing = false; };

class Engine
{
public:
    void prepare (double s, int)
    {
        sr = (float) s;
        for (auto& h : hist) h.assign (kHist, 0.0f);
        now = 0; freeBeat = 0; cur = prev = 0; curStep = -1; stepStart = 0; xf = 1; fx = {};
        mixS = 1; outS = 1; first = true;
    }
    std::atomic<int> uiStep { -1 }; std::atomic<int> uiHits { 0 }; std::atomic<float> uiLvl { 0 };

    void process (float* L, float* R, int n, const Settings& S)
    {
        const double beatLen = 60.0 / juce::jlimit (40.0, 300.0, S.bpm) * sr;           // campioni per beat
        const double stepBeats = S.grid == 0 ? 0.25 : 0.5;
        const double Ls = beatLen * stepBeats;
        // dove siamo: dalla DAW se suona, altrimenti orologio interno
        double beat = S.playing ? S.ppq : freeBeat;
        const float outT = juce::Decibels::decibelsToGain (S.outDb);
        if (first) { first = false; mixS = S.mix; outS = outT; }
        bool any = false; for (int e : S.step) any |= e != 0;
        const float k = 1.0f - std::exp (-1.0f / (0.02f * sr));
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            hist[0][(size_t) (now & (kHist - 1))] = L[i]; hist[1][(size_t) (now & (kHist - 1))] = R[i];
            const double stepPos = beat / stepBeats;
            const int abs = (int) std::floor (stepPos);
            const int st = ((abs % kSteps) + kSteps) % kSteps;
            if (abs != curStep)
            {
                // nuovo nodo: ricorda da dove parte e attacca la dissolvenza dal vecchio exploit
                prev = cur; prevStart = stepStart; prevT = (double) (now - stepStart); fx[1] = fx[0];
                cur = S.step[(size_t) st]; curStep = abs;
                stepStart = now - (int64_t) std::llround ((stepPos - abs) * Ls);
                xf = (prev == cur && cur == 0) ? 1.0f : 0.0f;
                if (cur != 0) uiHits.fetch_add (1);
                uiStep.store (st);
            }
            const double t = (double) (now - stepStart);
            float a, b; render (cur, stepStart, t, Ls, a, b, S, fx[0]);
            if (xf < 1.0f)
            {
                float pa, pb; render (prev, prevStart, prevT + t, Ls, pa, pb, S, fx[1]);
                const float w = xf * xf * (3 - 2 * xf);
                a = pa + (a - pa) * w; b = pb + (b - pb) * w;
                xf = juce::jmin (1.0f, xf + 1.0f / (0.004f * sr));
            }
            mixS += (S.mix - mixS) * k; outS += (outT - outS) * k;
            if (any || cur != 0 || xf < 1.0f || std::abs (mixS - S.mix) > 1e-6f || std::abs (outS - 1.0f) > 1e-6f)
            {
                const float dL = L[i], dR = R[i];
                L[i] = (dL + (a - dL) * mixS) * outS; R[i] = (dR + (b - dR) * mixS) * outS;
            }
            pk = juce::jmax (pk, std::abs (L[i]));
            ++now; beat += 1.0 / beatLen;
        }
        freeBeat = beat;
        uiLvl.store (juce::jmax (pk, uiLvl.load() * 0.8f));
    }
private:
    static constexpr int kHist = 1 << 18;
    float sr = 44100; bool first = true;
    std::array<std::vector<float>, 2> hist;
    int64_t now = 0, stepStart = 0, prevStart = 0; double prevT = 0, freeBeat = 0;
    int cur = 0, prev = 0, curStep = -1; float xf = 1;
    struct Lp { float s1 = 0, s2 = 0; };
    struct Fx { std::array<Lp, 2> flt; std::array<float, 2> hold {}; double holdPh = 0; };
    std::array<Fx, 2> fx;   // 0 = exploit del nodo attuale, 1 = quello che sta sfumando
    float mixS = 1, outS = 1;

    float rd (int c, double pos) const
    {
        pos = juce::jmin (pos, (double) now);
        const double f = std::floor (pos); const int64_t i0 = (int64_t) f; const float fr = (float) (pos - f);
        const auto& h = hist[(size_t) c];
        return h[(size_t) (i0 & (kHist - 1))] * (1 - fr) + h[(size_t) ((i0 + 1) & (kHist - 1))] * fr;
    }
    // un exploit = da dove leggere nella memoria + cosa fare al suono
    void render (int e, int64_t S0, double t, double Ls, float& a, float& b, const Settings& S, Fx& F)
    {
        const double s0 = (double) S0;
        double pos = (double) now; float g = 1;
        switch (e)
        {
            case 1: { const double q = Ls / 4; pos = s0 + std::fmod (t, q); g = edge (std::fmod (t, q), q); break; }
            case 2: pos = s0 - Ls + std::fmod (t, Ls); break;
            case 3: pos = s0 - 1 - std::fmod (t, Ls); break;
            case 5: pos = s0 + t * 0.5; break;
            case 6: { const double u = juce::jmin (t, Ls); pos = s0 + u - u * u / (2 * Ls); g = (float) juce::jlimit (0.0, 1.0, (Ls - t) / (0.25 * Ls) + 0.0); g = juce::jmin (1.0f, g * 1.0f); break; }
            case 7: { const double q = Ls / 4, ph = std::fmod (t, q) / q; g = ph < 0.5 ? 1.0f : 0.0f; const float r = 0.08f; g = ph < r ? (float) (ph / r) : (ph < 0.5 - r * 0.5 ? 1.0f : (ph < 0.5 ? (float) ((0.5 - ph) / (r * 0.5)) : 0.0f)); break; }
            default: break;
        }
        a = rd (0, pos) * g; b = rd (1, pos) * g;
        if (e == 4)
        {   // crush: campioni trattenuti e bit tagliati
            const float hz = 22000.0f * std::pow (2.0f, -5.0f * S.bits) ;
            F.holdPh += hz / sr; if (F.holdPh >= 1) { F.holdPh -= std::floor (F.holdPh); F.hold[0] = a; F.hold[1] = b; }
            const float q = std::pow (2.0f, 12.0f - 9.0f * S.bits);
            a = std::round (F.hold[0] * q) / q; b = std::round (F.hold[1] * q) / q;
        }
        else { F.hold[0] = a; F.hold[1] = b; }
        if (e == 8)
        {   // filtro passa basso che si chiude lungo il nodo
            const float p = (float) juce::jlimit (0.0, 1.0, t / Ls);
            const float fc = 9000.0f * std::pow (2.0f, -5.0f * p), w = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / sr);
            for (int c = 0; c < 2; ++c) { float& x = c == 0 ? a : b; auto& f = F.flt[(size_t) c]; f.s1 += (x - f.s1) * w; f.s2 += (f.s1 - f.s2) * w; x = f.s2; }
        }
        else for (int c = 0; c < 2; ++c) { auto& f = F.flt[(size_t) c]; f.s1 = c == 0 ? a : b; f.s2 = f.s1; }
    }
    float edge (double x, double len) const
    {   // piccola dissolvenza ai bordi di ogni ripetizione
        const double f = 0.0015 * sr;
        return (float) juce::jmin (1.0, juce::jmin (x / f, (len - x) / f) + (x < f ? 0.0 : 0.0));
    }
};
}
