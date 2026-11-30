#pragma once
// JACKPOT TAG FORGE (serie Cybernet): dalla frase registrata al tag del produttore.
// Il tag si "forgia" fuori dal tempo reale: ogni volta che cambia un comando la catena gira su tutta la frase
// (taglio, normalizza, nastro, pitch, robot, radio, drive, crush, stutter, swell al contrario, eco, riverbero, larghezza)
// e il risultato e' un buffer pronto che si suona con una nota MIDI o col tasto, si esporta o si trascina nella DAW.
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>
#include <memory>
#include <algorithm>
#include <functional>

namespace jtag
{
// analisi della frase (si fa una volta quando cambia la frase): attacchi delle sillabe e altezza nel tempo
struct Analysis
{
    std::vector<float> onsets;   // inizio delle sillabe, frazione della frase (0..1)
    std::vector<float> f0;       // altezza in Hz per ogni passo (0 = niente nota)
    double hop = 256;            // passo dell'altezza, in campioni della frase
    int length = 0;
};
struct Zone { int reps = 0; float pos = 0; int div = 1; };
// lunghezze della zona: 1/32, 1/16, 1/16T, 1/8, 1/8T, 1/4, sillaba
inline const char* zoneDivName (int d) { static const char* n[] = { "1/32", "1/16", "1/16T", "1/8", "1/8T", "1/4", "SILLABA" }; return n[juce::jlimit (0, 6, d)]; }
inline double zoneBeats (int d) { static const double b[] = { 0.125, 0.25, 1.0 / 6.0, 0.5, 1.0 / 3.0, 1.0, 0.25 }; return b[juce::jlimit (0, 6, d)]; }
constexpr int kZoneDivs = 7, kScales = 8, kFins = 6, kFinLens = 4;
inline const char* scaleName (int s) { static const char* n[] = { "MINORE", "MAGGIORE", "MIN. ARMONICA", "FRIGIA", "DORICA", "PENTA MIN.", "PENTA MAG.", "CROMATICA" }; return n[juce::jlimit (0, kScales - 1, s)]; }
inline const std::vector<int>& scaleSteps (int s)
{
    static const std::vector<int> v[] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 },
                                          { 0, 3, 5, 7, 10 }, { 0, 2, 4, 7, 9 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } };
    return v[juce::jlimit (0, kScales - 1, s)];
}
inline const char* keyName (int k) { static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return k < 0 ? "OFF" : n[k % 12]; }
inline const char* finName (int f) { static const char* n[] = { "NESSUNA", "TAPE STOP", "GLITCH", "ECO CHE SALE", "SPEGNIMENTO", "IMPATTO" }; return n[juce::jlimit (0, kFins - 1, f)]; }
inline const char* finLenName (int f) { static const char* n[] = { "1/8", "1/4", "1/2", "1 BAT" }; return n[juce::jlimit (0, kFinLens - 1, f)]; }
inline double finBeats (int f) { static const double b[] = { 0.5, 1.0, 2.0, 4.0 }; return b[juce::jlimit (0, kFinLens - 1, f)]; }

struct Settings
{
    float start = 0, end = 1;        // taglio della frase (0..1)
    float pitch = 0, tape = 0;       // semitoni: pitch mantiene la durata, nastro la cambia
    float robot = 0, radio = 0, drive = 0, crush = 0;
    Zone z[3];                       // stutter: fino a tre zone ripetute
    float stPitch = 0, stVol = 0, stAccel = 0, stFilter = 0, stGate = 0;   // movimento delle ripetizioni
    bool reverse = false; float swell = 0;
    float echo = 0, echoFb = 0.45f; int echoDiv = 2; // 0 1/8, 1 1/8., 2 1/4, 3 1/4., 4 1/2
    float verb = 0, size = 0.6f, width = 0;
    float stkLow = 0, stkHigh = 0, stkWhisper = 0, stkDist = 0;            // STACK: strati sotto la voce
    int key = -1, scale = 0; float tuneSpeed = 0.5f;                       // intonazione alla tonalita'
    int fin = 0, finLen = 1;                                               // firma finale
    double bpm = 140;
    std::shared_ptr<const Analysis> an;
    bool operator== (const Settings& o) const
    {
        for (int k = 0; k < 3; ++k) if (z[k].reps != o.z[k].reps || z[k].pos != o.z[k].pos || z[k].div != o.z[k].div) return false;
        return start == o.start && end == o.end && pitch == o.pitch && tape == o.tape && robot == o.robot && radio == o.radio && drive == o.drive && crush == o.crush
            && stPitch == o.stPitch && stVol == o.stVol && stAccel == o.stAccel && stFilter == o.stFilter && stGate == o.stGate
            && reverse == o.reverse && swell == o.swell && echo == o.echo && echoFb == o.echoFb && echoDiv == o.echoDiv
            && verb == o.verb && size == o.size && width == o.width && stkLow == o.stkLow && stkHigh == o.stkHigh && stkWhisper == o.stkWhisper && stkDist == o.stkDist
            && key == o.key && scale == o.scale && tuneSpeed == o.tuneSpeed && fin == o.fin && finLen == o.finLen && an == o.an && std::abs (bpm - o.bpm) < 0.01;
    }
    bool operator!= (const Settings& o) const { return ! (*this == o); }
};
inline const char* echoDivName (int d) { static const char* n[] = { "1/8", "1/8.", "1/4", "1/4.", "1/2" }; return n[juce::jlimit (0, 4, d)]; }
inline double echoBeats (int d) { static const double b[] = { 0.5, 0.75, 1.0, 1.5, 2.0 }; return b[juce::jlimit (0, 4, d)]; }

// biquad semplice (RBJ)
struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (double sr, double f, double q, int type)   // 0 passa basso, 1 passa alto
    {
        const double w = juce::MathConstants<double>::twoPi * juce::jlimit (10.0, sr * 0.45, f) / sr, c = std::cos (w), s = std::sin (w), al = s / (2 * q), a0 = 1 + al;
        if (type == 0) { b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; } else { b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; }
        a1 = -2 * c / a0; a2 = (1 - al) / a0; z1 = z2 = 0;
    }
    float p (float x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; }
};

inline float cubic (const float* d, int n, double pos)
{
    const int i = (int) std::floor (pos); const float t = (float) (pos - i);
    auto at = [d, n] (int k) { return k >= 0 && k < n ? d[k] : 0.0f; };
    const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
    const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
}
inline void fade (juce::AudioBuffer<float>& b, int start, int len, bool in)
{
    len = juce::jmin (len, b.getNumSamples() - start); if (len <= 0) return;
    for (int c = 0; c < b.getNumChannels(); ++c) { auto* d = b.getWritePointer (c, start); for (int i = 0; i < len; ++i) { const float g = (float) i / len; d[i] *= in ? g : 1.0f - g; } }
}
inline float peak (const juce::AudioBuffer<float>& b) { float p = 0; for (int c = 0; c < b.getNumChannels(); ++c) p = juce::jmax (p, b.getMagnitude (c, 0, b.getNumSamples())); return p; }

// la frase vera dentro la registrazione: via il silenzio prima e dopo (con un po' di margine)
inline juce::Range<int> voiced (const juce::AudioBuffer<float>& b, double sr, float threshDb = -45.0f)
{
    const int n = b.getNumSamples(); if (n == 0) return {};
    const float pk = peak (b); if (pk < 1e-5f) return {};
    const float th = pk * juce::Decibels::decibelsToGain (threshDb + 6.0f);
    int a = -1, z = -1;
    for (int i = 0; i < n; ++i) { float m = 0; for (int c = 0; c < b.getNumChannels(); ++c) m = juce::jmax (m, std::abs (b.getSample (c, i))); if (m > th) { if (a < 0) a = i; z = i; } }
    if (a < 0) return {};
    return { juce::jmax (0, a - (int) (0.02 * sr)), juce::jmin (n, z + (int) (0.12 * sr)) };
}

// pitch che mantiene la durata: grani di ~43 ms sovrapposti a 4, letti alla velocita' del pitch.
// semisAt(campione) da' i semitoni in ogni punto: cosi' la stessa funzione fa pitch fisso e correzione d'intonazione
inline juce::AudioBuffer<float> pitchShiftCurve (const juce::AudioBuffer<float>& in, double sr, const std::function<float (int)>& semisAt)
{
    const int n = in.getNumSamples(), C = in.getNumChannels();
    juce::AudioBuffer<float> out (C, n); out.clear();
    const int G = juce::jmax (256, (int) (sr * 0.043)), hop = G / 4;
    std::vector<float> w ((size_t) G); for (int i = 0; i < G; ++i) w[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / G);
    for (int g0 = -G; g0 < n; g0 += hop)
    {
        const double r = std::pow (2.0, semisAt (juce::jlimit (0, juce::jmax (0, n - 1), g0 + G / 2)) / 12.0);
        const double src0 = g0 + G * 0.5 - G * 0.5 * r;   // il centro del grano resta al suo posto nel tempo
        for (int c = 0; c < C; ++c)
        {
            const float* s = in.getReadPointer (c); float* o = out.getWritePointer (c);
            for (int i = 0; i < G; ++i) { const int k = g0 + i; if (k < 0 || k >= n) continue; o[k] += w[(size_t) i] * cubic (s, n, src0 + i * r); }
        }
    }
    out.applyGain (0.5f);
    return out;
}
inline juce::AudioBuffer<float> pitchShift (const juce::AudioBuffer<float>& in, double sr, float semis) { return pitchShiftCurve (in, sr, [semis] (int) { return semis; }); }
// nastro: cambia velocita' e altezza insieme
inline juce::AudioBuffer<float> varispeed (const juce::AudioBuffer<float>& in, float semis)
{
    const double r = std::pow (2.0, semis / 12.0); const int n = in.getNumSamples(), m = juce::jmax (1, (int) (n / r));
    juce::AudioBuffer<float> out (in.getNumChannels(), m);
    for (int c = 0; c < in.getNumChannels(); ++c) { const float* s = in.getReadPointer (c); float* o = out.getWritePointer (c); for (int i = 0; i < m; ++i) o[i] = cubic (s, n, i * r); }
    return out;
}
inline void reverb (juce::AudioBuffer<float>& b, double sr, float size, float wet, float dry)
{
    juce::Reverb rv; juce::Reverb::Parameters p; p.roomSize = juce::jlimit (0.0f, 1.0f, 0.4f + size * 0.58f); p.damping = 0.35f; p.wetLevel = wet; p.dryLevel = dry; p.width = 1.0f;
    rv.setParameters (p); rv.setSampleRate (sr); rv.reset();
    if (b.getNumChannels() > 1) rv.processStereo (b.getWritePointer (0), b.getWritePointer (1), b.getNumSamples()); else rv.processMono (b.getWritePointer (0), b.getNumSamples());
}
inline juce::AudioBuffer<float> withTail (const juce::AudioBuffer<float>& b, int extra)
{
    juce::AudioBuffer<float> o (b.getNumChannels(), b.getNumSamples() + extra); o.clear();
    for (int c = 0; c < b.getNumChannels(); ++c) o.copyFrom (c, 0, b, c, 0, b.getNumSamples());
    return o;
}

// ---------------------------------------------------------------------------- analisi della frase
// attacchi delle sillabe (salti di energia) e altezza (YIN su una copia ridotta a ~12 kHz)
inline std::shared_ptr<const Analysis> analyse (const juce::AudioBuffer<float>& b, double sr)
{
    auto A = std::make_shared<Analysis>();
    const int n = b.getNumSamples(); A->length = n;
    if (n < 256 || sr < 8000) return A;
    std::vector<float> mono ((size_t) n);
    for (int i = 0; i < n; ++i) { float m = 0; for (int c = 0; c < b.getNumChannels(); ++c) m += b.getSample (c, i); mono[(size_t) i] = m / (float) b.getNumChannels(); }
    {   // energia a passi di 5 ms, finestra 10 ms
        const int st = juce::jmax (1, (int) (sr * 0.005)), win = st * 2, F = n / st;
        std::vector<float> e ((size_t) juce::jmax (1, F));
        float pk = 1e-9f;
        for (int f = 0; f < F; ++f) { double a = 0; const int s0 = f * st; for (int i = s0; i < juce::jmin (n, s0 + win); ++i) a += mono[(size_t) i] * mono[(size_t) i]; e[(size_t) f] = (float) std::sqrt (a / win); pk = juce::jmax (pk, e[(size_t) f]); }
        const float floorG = pk * 0.03f; int last = -1000; bool active = false;
        for (int f = 0; f < F; ++f)
        {
            const float v = e[(size_t) f];
            if (! active && v > floorG) { A->onsets.push_back ((float) (f * st) / n); last = f; active = true; continue; }
            if (v < floorG * 0.6f) { active = false; continue; }
            // salto di almeno 6 dB rispetto al minimo degli ultimi 60 ms, a distanza di almeno 90 ms dall'ultimo attacco
            float mn = v; for (int k = juce::jmax (0, f - 12); k < f; ++k) mn = juce::jmin (mn, e[(size_t) k]);
            if (v > mn * 2.0f && v > pk * 0.08f && (f - last) * 0.005 > 0.09) { A->onsets.push_back ((float) (f * st) / n); last = f; }
        }
    }
    {   // altezza
        const int D = juce::jmax (1, (int) std::round (sr / 12000.0)); const double ds = sr / D;
        Bq l1, l2; l1.set (sr, ds * 0.4, 0.707, 0); l2.set (sr, ds * 0.4, 0.707, 0);
        std::vector<float> x; x.reserve ((size_t) (n / D + 1));
        for (int i = 0; i < n; ++i) { const float y = l2.p (l1.p (mono[(size_t) i])); if (i % D == 0) x.push_back (y); }
        const int m = (int) x.size(), W = juce::jmax (64, (int) (ds * 0.022)), tmin = (int) (ds / 900.0), tmax = (int) (ds / 65.0), hop = juce::jmax (16, (int) (ds * 0.005));
        A->hop = (double) hop * D;
        float pk = 1e-9f; for (auto v : x) pk = juce::jmax (pk, std::abs (v));
        std::vector<float> d ((size_t) tmax + 2);
        for (int f0 = 0; f0 + W + tmax < m; f0 += hop)
        {
            double en = 0; for (int j = 0; j < W; ++j) en += x[(size_t) (f0 + j)] * x[(size_t) (f0 + j)];
            if (std::sqrt (en / W) < pk * 0.04f) { A->f0.push_back (0); continue; }
            d[0] = 1; double run = 0;
            for (int t = 1; t <= tmax; ++t)
            {
                double a = 0; for (int j = 0; j < W; ++j) { const float q = x[(size_t) (f0 + j)] - x[(size_t) (f0 + j + t)]; a += q * q; }
                run += a; d[(size_t) t] = (float) (run > 0 ? a * t / run : 1);
            }
            int best = -1;
            for (int t = juce::jmax (2, tmin); t < tmax; ++t) if (d[(size_t) t] < 0.15f && d[(size_t) t] <= d[(size_t) t + 1]) { best = t; break; }
            if (best < 0) { A->f0.push_back (0); continue; }
            const double a0 = d[(size_t) best - 1], a1 = d[(size_t) best], a2 = d[(size_t) best + 1], den = a0 - 2 * a1 + a2;
            const double tt = best + (std::abs (den) > 1e-9 ? 0.5 * (a0 - a2) / den : 0.0);
            A->f0.push_back ((float) (ds / tt));
        }
    }
    return A;
}

// la frase sorgente -> il tempo del tag (dopo taglio, contrario e nastro la frazione resta la stessa)
inline float srcToTag (const Settings& S, float f) { float u = (f - S.start) / juce::jmax (1e-4f, S.end - S.start); return S.reverse ? 1.0f - u : u; }
inline std::vector<float> tagOnsets (const Settings& S)
{
    std::vector<float> v; if (S.an == nullptr) return v;
    for (auto f : S.an->onsets) { const float u = srcToTag (S, f); if (u >= 0 && u < 1) v.push_back (u); }
    std::sort (v.begin(), v.end()); return v;
}
// correzione d'intonazione (in semitoni) per ogni campione del tag dopo il nastro
inline std::vector<float> tuneCurve (const Settings& S, int n, double sr)
{
    std::vector<float> c; if (S.key < 0 || S.an == nullptr || S.an->f0.empty() || n <= 0) return c;
    const auto& A = *S.an; const auto& steps = scaleSteps (S.scale);
    const double r = std::pow (2.0, S.tape / 12.0), shift = std::pow (2.0, (S.tape + S.pitch) / 12.0);
    const int a = (int) (S.start * A.length), z = (int) (S.end * A.length), len = juce::jmax (1, z - a);
    const int H = 128; const int steps_n = n / H + 2; c.assign ((size_t) n, 0.0f);
    const double tau = 0.002 + (1.0 - S.tuneSpeed) * 0.12, k = 1.0 - std::exp (-(H / sr) / tau);
    double cur = 0; int unv = 0; std::vector<float> per ((size_t) steps_n, 0.0f);
    for (int h = 0; h < steps_n; ++h)
    {
        const double j = juce::jmin ((double) len - 1, h * H * r);
        const double srcPos = a + (S.reverse ? (len - 1 - j) : j);
        const int fi = (int) (srcPos / A.hop);
        const float f = juce::isPositiveAndBelow (fi, (int) A.f0.size()) ? A.f0[(size_t) fi] : 0.0f;
        double target = cur;
        if (f > 40)
        {
            unv = 0;
            const double midi = 69 + 12 * std::log2 (f * shift / 440.0);
            double best = 0, bd = 99;
            for (int o = -1; o <= 1; ++o) for (int st : steps) { const double cand = std::floor (midi / 12.0) * 12 + o * 12 + ((S.key + st) % 12); const double dd = std::abs (cand - midi); if (dd < bd) { bd = dd; best = cand; } }
            target = best - midi;
        }
        else if (++unv > 12) target = 0;   // pausa lunga: la correzione torna a zero
        cur += (target - cur) * k; per[(size_t) h] = (float) cur;
    }
    for (int i = 0; i < n; ++i) c[(size_t) i] = per[(size_t) (i / H)];
    return c;
}

// ---------------------------------------------------------------------------- STACK: strati sotto la voce
inline void stack (juce::AudioBuffer<float>& b, double sr, const Settings& S, const std::vector<float>& tune)
{
    const int n = b.getNumSamples(); if (n == 0) return;
    juce::AudioBuffer<float> add (2, n); add.clear();
    auto shifted = [&] (float semis) { return pitchShiftCurve (b, sr, [&tune, semis] (int i) { return semis + (tune.empty() ? 0.0f : tune[(size_t) juce::jlimit (0, (int) tune.size() - 1, i)]); }); };
    if (S.stkLow > 0.001f)
    {   // un'ottava sotto, scura e un po' saturata, al centro
        auto lo = shifted (-12.0f);
        for (int c = 0; c < 2; ++c) { Bq f1, f2; f1.set (sr, 2600, 0.7, 0); f2.set (sr, 2600, 0.7, 0); auto* d = lo.getReadPointer (c); auto* o = add.getWritePointer (c); for (int i = 0; i < n; ++i) o[i] += std::tanh (f2.p (f1.p (d[i])) * 1.8f) * 0.75f * S.stkLow; }
    }
    if (S.stkHigh > 0.001f)
    {   // un'ottava sopra, sottile e larga
        auto hi = shifted (12.0f);
        const int dl = (int) (sr * 0.011), dr = (int) (sr * 0.019);
        for (int c = 0; c < 2; ++c)
        {
            Bq h1; h1.set (sr, 350, 0.7, 1); auto* d = hi.getReadPointer (c); auto* o = add.getWritePointer (c); const int D = c == 0 ? dl : dr;
            std::vector<float> tmp ((size_t) n); for (int i = 0; i < n; ++i) tmp[(size_t) i] = h1.p (d[i]);
            for (int i = D; i < n; ++i) o[i] += tmp[(size_t) (i - D)] * 0.5f * S.stkHigh;
        }
    }
    if (S.stkWhisper > 0.001f)
    {   // sussurro: rumore che segue la voce, solo sulle alte, largo
        juce::Random rL (11), rR (29);
        Bq hv1, hv2; hv1.set (sr, 2400, 0.7, 1); hv2.set (sr, 2400, 0.7, 1);
        Bq nl1, nl2, nr1, nr2; nl1.set (sr, 1800, 0.7, 1); nl2.set (sr, 8500, 0.7, 0); nr1.set (sr, 1800, 0.7, 1); nr2.set (sr, 8500, 0.7, 0);
        float env = 0; const float att = 1 - std::exp (-1.0f / (float) (0.003 * sr)), rel = 1 - std::exp (-1.0f / (float) (0.05 * sr));
        const int D = (int) (sr * 0.015);
        std::vector<float> wl ((size_t) n + D, 0.0f), wr ((size_t) n + D, 0.0f);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (b.getSample (0, i) + b.getSample (1, i)), hv = hv2.p (hv1.p (m));
            const float a = std::abs (m); env += (a - env) * (a > env ? att : rel);
            wl[(size_t) (i + D)] = nl2.p (nl1.p (rL.nextFloat() * 2 - 1)) * env * 1.6f + hv * 0.6f;
            wr[(size_t) (i + D)] = nr2.p (nr1.p (rR.nextFloat() * 2 - 1)) * env * 1.6f + hv * 0.6f;
        }
        for (int i = 0; i < n; ++i) { add.getWritePointer (0)[i] += wl[(size_t) i] * S.stkWhisper; add.getWritePointer (1)[i] += wr[(size_t) i] * S.stkWhisper; }
    }
    if (S.stkDist > 0.001f)
    {   // la copia distorta in parallelo, filtrata
        for (int c = 0; c < 2; ++c)
        {
            Bq h1, l1, l2; h1.set (sr, 350, 0.7, 1); l1.set (sr, 6500, 0.7, 0); l2.set (sr, 6500, 0.7, 0);
            auto* d = b.getReadPointer (c); auto* o = add.getWritePointer (c);
            for (int i = 0; i < n; ++i) o[i] += l2.p (l1.p (std::tanh (h1.p (d[i]) * 14.0f))) * 0.32f * S.stkDist;
        }
    }
    for (int c = 0; c < 2; ++c) b.addFrom (c, 0, add, c, 0, n);
}

// ---------------------------------------------------------------------------- stutter a zone
inline void stutterZones (juce::AudioBuffer<float>& b, double sr, const Settings& S, const std::vector<float>& ons)
{
    struct Z { int reps, p, len; };
    std::vector<Z> zs; const int n = b.getNumSamples();
    const double beat = sr * 60.0 / juce::jmax (40.0, S.bpm);
    for (auto& z : S.z)
    {
        if (z.reps <= 0) continue;
        const float u = srcToTag (S, z.pos); if (u < -0.002f || u >= 0.995f) continue;
        const int p = juce::jlimit (0, n - 1, (int) (u * n)); int len = (int) (beat * zoneBeats (z.div));
        if (z.div == 6)
        {   // fino alla sillaba dopo
            int nx = n; for (auto o : ons) { const int q = (int) (o * n); if (q > p + (int) (0.03 * sr)) { nx = q; break; } }
            len = juce::jlimit ((int) (0.03 * sr), (int) (0.8 * sr), nx - p);
        }
        len = juce::jmin (len, n - p); if (len < (int) (0.01 * sr)) continue;
        zs.push_back ({ juce::jmin (16, z.reps), p, len });
    }
    if (zs.empty()) return;
    std::sort (zs.begin(), zs.end(), [] (const Z& a, const Z& c) { return a.p > c.p; });   // dall'ultima: le posizioni prima restano valide
    for (auto& z : zs)
    {
        const int N = z.reps, cur = b.getNumSamples();
        std::vector<int> slot ((size_t) N); int total = 0;
        for (int k = 0; k < N; ++k) { const double t = N > 1 ? (double) k / (N - 1) : 0.0; slot[(size_t) k] = juce::jmax ((int) (0.012 * sr), (int) (z.len * (1.0 - S.stAccel * 0.72 * t))); total += slot[(size_t) k]; }
        juce::AudioBuffer<float> o (2, cur + total); o.clear();
        for (int c = 0; c < 2; ++c) o.copyFrom (c, 0, b, c, 0, z.p);
        int w = z.p;
        for (int k = 0; k < N; ++k)
        {
            const double t = N > 1 ? (double) k / (N - 1) : 1.0, tp = (double) (k + 1) / N;
            const double rate = std::pow (2.0, S.stPitch * tp / 12.0);
            const float gdb = S.stVol >= 0 ? (float) (-18.0 * S.stVol * (1.0 - t)) : (float) (18.0 * S.stVol * t);
            const float g = juce::Decibels::decibelsToGain (gdb);
            const int L = slot[(size_t) k], play = juce::jmax ((int) (0.008 * sr), (int) (L * (1.0f - 0.8f * S.stGate)));
            const double lpF = S.stFilter > 0.001f ? 20000.0 * std::pow (0.03, S.stFilter * (1.0 - (double) k / N)) : 0.0;
            const int fi = juce::jmin ((int) (0.002 * sr), play / 4), fo = juce::jmin ((int) (0.005 * sr), play / 3);
            for (int c = 0; c < 2; ++c)
            {
                const float* s = b.getReadPointer (c, z.p); float* d = o.getWritePointer (c, w);
                Bq f1, f2; if (lpF > 0) { f1.set (sr, lpF, 0.7, 0); f2.set (sr, lpF, 0.7, 0); }
                for (int i = 0; i < play; ++i)
                {
                    const double rp = i * rate; float v = rp < z.len - 1 ? cubic (s, z.len, rp) : 0.0f;
                    if (lpF > 0) v = f2.p (f1.p (v));
                    float e = 1; if (i < fi) e = (float) i / fi; else if (i > play - fo) e = (float) (play - i) / fo;
                    d[i] = v * g * e;
                }
            }
            w += L;
        }
        for (int c = 0; c < 2; ++c) o.copyFrom (c, w, b, c, z.p, cur - z.p);
        fade (o, w, juce::jmin ((int) (0.002 * sr), cur - z.p), true);
        b = std::move (o);
    }
}

// ---------------------------------------------------------------------------- firma finale
inline void signature (juce::AudioBuffer<float>& b, double sr, const Settings& S, int lastSyl)
{
    if (S.fin <= 0) return;
    const int n = b.getNumSamples(); if (n < 64) return;
    const int L = juce::jlimit ((int) (0.06 * sr), (int) (4 * sr), (int) (sr * 60.0 / juce::jmax (40.0, S.bpm) * finBeats (S.finLen)));
    switch (S.fin)
    {
        case 1:
        {   // tape stop sull'ultima parte: la velocita' scende a zero
            const int seg = juce::jmin (n, L); const int s0 = n - seg;
            juce::AudioBuffer<float> o (2, n); o.clear();
            for (int c = 0; c < 2; ++c) o.copyFrom (c, 0, b, c, 0, s0);
            for (int c = 0; c < 2; ++c)
            {
                const float* s = b.getReadPointer (c, s0); float* d = o.getWritePointer (c, s0); double pos = 0;
                for (int i = 0; i < seg; ++i) { const double t = (double) i / seg, v = (1 - t) * (1 - t); pos += v; d[i] = cubic (s, seg, pos) * (float) juce::jmin (1.0, (1 - t) * 4); }
            }
            b = std::move (o); break;
        }
        case 2:
        {   // glitch che si spegne: fette da 1/32 rimescolate, sempre piu' piano
            const int sl = juce::jmax (64, (int) (sr * 60.0 / juce::jmax (40.0, S.bpm) / 8.0)), cnt = juce::jmax (2, L / sl);
            juce::AudioBuffer<float> o = withTail (b, cnt * sl); juce::Random r (5);
            for (int k = 0; k < cnt; ++k)
            {
                const int from = juce::jmax (0, n - sl * (1 + r.nextInt (4))); const float g = 0.9f * (1.0f - (float) k / cnt);
                const bool crushIt = r.nextFloat() < 0.4f;
                for (int c = 0; c < 2; ++c)
                {
                    const float* s = b.getReadPointer (c, from); float* d = o.getWritePointer (c, n + k * sl);
                    for (int i = 0; i < sl && from + i < n; ++i) { float v = s[i]; if (crushIt) v = std::round (v * 8) / 8; float e = i < 40 ? i / 40.0f : (i > sl - 60 ? (sl - i) / 60.0f : 1.0f); d[i] += v * g * e; }
                }
            }
            b = std::move (o); break;
        }
        case 3:
        {   // l'ultima sillaba torna in eco a 1/8, ogni volta un tono piu' su
            const int syl = juce::jlimit ((int) (0.04 * sr), juce::jmin (n, (int) (0.5 * sr)), lastSyl);
            const int D = juce::jmax (64, (int) (sr * 60.0 / juce::jmax (40.0, S.bpm) / 2.0)), cnt = juce::jmax (2, L / D);
            juce::AudioBuffer<float> o = withTail (b, cnt * D + syl);
            for (int k = 1; k <= cnt; ++k)
            {
                const double rate = std::pow (2.0, 2.0 * k / 12.0); const float g = 0.75f * std::pow (0.72f, (float) (k - 1));
                for (int c = 0; c < 2; ++c)
                {
                    const float* s = b.getReadPointer (c, n - syl); float* d = o.getWritePointer (c, n - syl + k * D);
                    const int len = (int) (syl / rate);
                    for (int i = 0; i < len && n - syl + k * D + i < o.getNumSamples(); ++i) { float e = i < 64 ? i / 64.0f : (i > len - 128 ? (len - i) / 128.0f : 1.0f); d[i] += cubic (s, syl, i * rate) * g * e * (c == (k & 1) ? 1.0f : 0.6f); }
                }
            }
            b = std::move (o); break;
        }
        case 4:
        {   // spegnimento: bit e frequenza che crollano, alte che spariscono, fino al silenzio
            const int seg = juce::jmin (n, L), s0 = n - seg;
            for (int c = 0; c < 2; ++c)
            {
                float* d = b.getWritePointer (c, s0); float h = 0; Bq f; double fc = 18000;
                for (int i = 0; i < seg; ++i)
                {
                    const float t = (float) i / seg; const float bits = 14.0f - 11.0f * t; const float q = std::pow (2.0f, bits - 1); const int hold = 1 + (int) (20 * t * t);
                    if (i % 64 == 0) { fc = 18000 * std::pow (0.015, t); f.set (sr, fc, 0.9, 0); }
                    if (i % hold == 0) h = std::round (d[i] * q) / q;
                    d[i] = f.p (h) * (1.0f - t * t);
                }
            }
            b.setSize (2, n, true, true, true); break;
        }
        case 5:
        {   // impatto: colpo di sub che scende e soffio di rumore alla fine della voce
            const int len = juce::jmax (L, (int) (0.7 * sr));
            juce::AudioBuffer<float> o = withTail (b, len); juce::Random r (3); Bq lp; lp.set (sr, 1800, 0.7, 0);
            double ph = 0; const int at = juce::jmax (0, n - (int) (0.02 * sr));
            for (int i = 0; i < len && at + i < o.getNumSamples(); ++i)
            {
                const double t = (double) i / sr, f = 32 + 48 * std::exp (-t * 9.0); ph += juce::MathConstants<double>::twoPi * f / sr;
                const float boom = (float) (std::sin (ph) * std::exp (-t * 3.2) * 0.85), nz = lp.p (r.nextFloat() * 2 - 1) * (float) std::exp (-t * 7.0) * 0.5f;
                const float v = std::tanh (boom * 1.4f) + nz;
                o.getWritePointer (0)[at + i] += v; o.getWritePointer (1)[at + i] += v;
            }
            b = std::move (o); break;
        }
        default: break;
    }
}

// la catena intera: dalla frase registrata al tag pronto (stereo)
inline juce::AudioBuffer<float> forge (const juce::AudioBuffer<float>& src, double sr, const Settings& S)
{
    juce::AudioBuffer<float> b;
    const int N = src.getNumSamples(); if (N < 64 || sr < 8000) return b;
    const int a = juce::jlimit (0, N - 1, (int) (S.start * N)), z = juce::jlimit (a + 1, N, (int) (S.end * N));
    if (z - a < (int) (0.03 * sr)) return b;
    b.setSize (2, z - a);
    for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, src, juce::jmin (c, src.getNumChannels() - 1), a, z - a);
    fade (b, 0, (int) (0.004 * sr), true); fade (b, b.getNumSamples() - (int) (0.006 * sr), (int) (0.006 * sr), false);
    {   // normalizza a -1 dBFS (al massimo +24 dB)
        const float pk = peak (b); if (pk > 1e-6f) b.applyGain (juce::jmin (juce::Decibels::decibelsToGain (24.0f), 0.89f / pk));
    }
    if (S.reverse) for (int c = 0; c < 2; ++c) { auto* d = b.getWritePointer (c); std::reverse (d, d + b.getNumSamples()); }
    if (std::abs (S.tape) > 0.01f) b = varispeed (b, S.tape);
    const auto tune = tuneCurve (S, b.getNumSamples(), sr);
    if (std::abs (S.pitch) > 0.01f || ! tune.empty())
    {   // pitch e intonazione alla scala in un passaggio solo
        const float before = peak (b);
        const float P = S.pitch;
        b = pitchShiftCurve (b, sr, [&tune, P] (int i) { return P + (tune.empty() ? 0.0f : tune[(size_t) juce::jlimit (0, (int) tune.size() - 1, i)]); });
        const float after = peak (b); if (after > 1e-6f) b.applyGain (juce::jmin (2.5f, before / after));
    }
    if (S.stkLow > 0.001f || S.stkHigh > 0.001f || S.stkWhisper > 0.001f || S.stkDist > 0.001f)
    {
        // gli strati in ottava seguono la stessa intonazione (gia' corretta): solo ±12
        stack (b, sr, S, {});
        const float pk = peak (b); if (pk > 0.95f) b.applyGain (0.95f / pk);
    }
    const int n = b.getNumSamples();
    if (S.robot > 0.001f)
    {   // cyborg: modulazione ad anello (sulla tonica, se c'e' la tonalita') e un pettine metallico corto
        const float rf = S.key >= 0 ? 440.0f * std::pow (2.0f, (36 + S.key - 69) / 12.0f) : 110.0f;
        const int D = (int) (sr * 0.0063); std::vector<float> line ((size_t) D + 1, 0.0f);
        for (int c = 0; c < 2; ++c)
        {
            auto* d = b.getWritePointer (c); int wp = 0; std::fill (line.begin(), line.end(), 0.0f);
            for (int i = 0; i < n; ++i)
            {
                const float ring = d[i] * std::sin (juce::MathConstants<float>::twoPi * rf * i / (float) sr);
                const float x = d[i] * (1.0f - S.robot) + ring * S.robot * 1.6f;
                const float y = x + line[(size_t) wp] * 0.55f * S.robot; line[(size_t) wp] = y; wp = (wp + 1) % D;
                d[i] = y * (1.0f - 0.35f * S.robot);
            }
        }
    }
    if (S.radio > 0.001f)
    {   // radio / telefono: banda 400 Hz - 3 kHz, un po' saturata, e un filo di fruscio
        juce::Random rnd (7);
        for (int c = 0; c < 2; ++c)
        {
            Bq h1, h2, l1, l2; const double hp = 120 + 380 * S.radio, lp = 12000 - 9000 * S.radio;
            h1.set (sr, hp, 0.8, 1); h2.set (sr, hp, 0.8, 1); l1.set (sr, lp, 0.8, 0); l2.set (sr, lp, 0.8, 0);
            auto* d = b.getWritePointer (c);
            for (int i = 0; i < n; ++i) { const float y = std::tanh (l2.p (l1.p (h2.p (h1.p (d[i])))) * (1 + 2 * S.radio)) * 0.8f; d[i] = d[i] * (1 - S.radio) + (y + (rnd.nextFloat() - 0.5f) * 0.006f * S.radio) * S.radio; }
        }
    }
    if (S.drive > 0.001f)
    {
        const float g = 1.0f + S.drive * 18.0f, norm = 1.0f / std::tanh (g * 0.5f);
        for (int c = 0; c < 2; ++c) { auto* d = b.getWritePointer (c); for (int i = 0; i < n; ++i) d[i] = std::tanh (d[i] * g * 0.5f) * norm * 0.8f; }
    }
    if (S.crush > 0.001f)
    {   // bit e campionamento: da 16 bit a 4, tenuta fino a 1/12
        const float bits = 16.0f - 12.0f * S.crush, q = std::pow (2.0f, bits - 1); const int hold = 1 + (int) (11 * S.crush * S.crush);
        for (int c = 0; c < 2; ++c) { auto* d = b.getWritePointer (c); float h = 0; for (int i = 0; i < n; ++i) { if (i % hold == 0) h = std::round (d[i] * q) / q; d[i] = h; } }
    }
    const auto ons = tagOnsets (S);
    int lastSyl = (int) (0.25 * sr);
    if (! ons.empty()) { const float lo = ons.back(); lastSyl = juce::jmax ((int) (0.05 * sr), (int) ((1.0f - lo) * n)); }
    stutterZones (b, sr, S, ons);
    signature (b, sr, S, lastSyl);
    int lead = 0;
    if (S.swell > 0.001f)
    {   // riverbero al contrario che sale fino all'inizio del tag
        const int sw = (int) (sr * 1.3);
        juce::AudioBuffer<float> r = withTail (b, sw);
        reverb (r, sr, 0.85f, 1.0f, 0.0f);
        for (int c = 0; c < 2; ++c) { auto* d = r.getWritePointer (c); std::reverse (d, d + r.getNumSamples()); }
        juce::AudioBuffer<float> o (2, sw + b.getNumSamples()); o.clear();
        for (int c = 0; c < 2; ++c) o.addFrom (c, 0, r, c, 0, sw, S.swell * 1.4f);
        fade (o, 0, sw / 3, true);
        for (int c = 0; c < 2; ++c) o.addFrom (c, sw, b, c, 0, b.getNumSamples());
        b = o; lead = sw;
    }
    if (S.echo > 0.001f)
    {   // eco ping-pong a tempo: la coda continua finche' non si spegne
        const int D = juce::jmax (1, (int) (sr * 60.0 / juce::jmax (40.0, S.bpm) * echoBeats (S.echoDiv)));
        const float fb = juce::jlimit (0.0f, 0.92f, S.echoFb);
        int reps = 1; for (float g = fb; g > 0.003f && reps < 40; g *= fb) ++reps;
        const int len = b.getNumSamples();
        juce::AudioBuffer<float> o = withTail (b, juce::jmin ((int) (sr * 8), D * reps));
        std::vector<float> l ((size_t) D, 0.0f), r ((size_t) D, 0.0f); int wp = 0;
        Bq lpL, lpR; lpL.set (sr, 5500, 0.7, 0); lpR.set (sr, 5500, 0.7, 0);
        auto* L = o.getWritePointer (0); auto* R = o.getWritePointer (1);
        for (int i = 0; i < o.getNumSamples(); ++i)
        {
            const float inL = i < len ? b.getSample (0, i) : 0.0f, inR = i < len ? b.getSample (1, i) : 0.0f;
            const float dl = l[(size_t) wp], dr = r[(size_t) wp];
            l[(size_t) wp] = lpL.p (0.5f * (inL + inR) + dr * fb); r[(size_t) wp] = lpR.p (dl * fb);
            wp = (wp + 1) % D;
            L[i] += dl * S.echo * 1.2f; R[i] += dr * S.echo * 1.2f;
        }
        b = o;
    }
    if (S.verb > 0.001f)
    {
        juce::AudioBuffer<float> o = withTail (b, (int) (sr * (1.5 + 3.0 * S.size)));
        reverb (o, sr, S.size, S.verb * 0.9f, 1.0f);
        b = o;
    }
    if (S.width > 0.001f)
    {   // larghezza: il lato destro un po' in ritardo solo sulla parte "laterale"
        const int D = (int) (sr * 0.012 * S.width);
        juce::AudioBuffer<float> o = withTail (b, D);
        auto* L = o.getWritePointer (0); auto* R = o.getWritePointer (1);
        std::vector<float> side ((size_t) o.getNumSamples(), 0.0f);
        for (int i = 0; i < o.getNumSamples(); ++i) side[(size_t) i] = 0.5f * (L[i] - R[i]);
        for (int i = o.getNumSamples() - 1; i >= 0; --i)
        {
            const float m = 0.5f * (L[i] + R[i]), dm = i >= D ? 0.5f * (L[i - D] + R[i - D]) : 0.0f;
            const float s = side[(size_t) i] + (m - dm) * 0.45f * S.width;
            L[i] = m + s; R[i] = m - s;
        }
        b = o;
    }
    {   // coda: via il silenzio finale, dissolvenza breve, niente picchi oltre 0 dB
        int last = b.getNumSamples() - 1;
        const float th = juce::Decibels::decibelsToGain (-72.0f);
        while (last > lead + 32 && std::abs (b.getSample (0, last)) < th && std::abs (b.getSample (1, last)) < th) --last;
        b.setSize (2, last + 1, true, true, true);
        fade (b, b.getNumSamples() - juce::jmin (b.getNumSamples() / 4, (int) (0.01 * sr)), juce::jmin (b.getNumSamples() / 4, (int) (0.01 * sr)), false);
        const float pk = peak (b); if (pk > 0.97f) b.applyGain (0.97f / pk);
    }
    return b;
}
}
