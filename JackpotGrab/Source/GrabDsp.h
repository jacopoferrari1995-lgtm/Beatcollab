#pragma once
// JACKPOT GRAB: dal pezzo di voce scelto con i cursori alla clip pronta da trascinare.
// REVERSE: il riverbero al contrario che cresce e finisce esattamente dove entra la voce. STUTTER: ripetizioni a tempo con effetti.
// Tutto e' calcolato fuori dal tempo reale: si puo' usare un riverbero denso vero (convoluzione), senza costo di CPU mentre suona il pezzo.
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "JackpotKit.h"

namespace jgrab
{
using Buf = juce::AudioBuffer<float>;
enum Mode { REVERSE, STUTTER, DELAY };
constexpr int kLens = 6, kRates = 12;
inline const char* lenName (int i) { static const char* n[] = { "1/4", "1/2", "1", "2", "3", "4" }; return n[juce::jlimit (0, kLens - 1, i)]; }
inline double lenBars (int i) { static const double v[] = { 0.25, 0.5, 1, 2, 3, 4 }; return v[juce::jlimit (0, kLens - 1, i)]; }
inline const char* rateName (int i) { static const char* n[] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64", "1/2", "1/4.", "1/8.", "1/16." }; return n[juce::jlimit (0, kRates - 1, i)]; }
inline double rateBeats (int i) { static const double v[] = { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125, 1.0 / 12, 0.0625, 2, 1.5, 0.75, 0.375 }; return v[juce::jlimit (0, kRates - 1, i)]; }

using Curve = std::vector<std::pair<float, float>>;   // curva del volume: x lungo l'effetto (0..1), y altezza (0..1). Vuota = piatta
inline float curveAt (const Curve& c, float x)
{
    if (c.empty()) return 1.0f; if (x <= c.front().first) return c.front().second;
    for (size_t i = 1; i < c.size(); ++i) if (x <= c[i].first) { const float w = c[i].first - c[i - 1].first; return w < 1e-5f ? c[i].second : c[i - 1].second + (c[i].second - c[i - 1].second) * (x - c[i - 1].first) / w; }
    return c.back().second;
}
inline float curveGain (float y) { return y * y; }   // a meta' altezza -12 dB: la mano sente una scala regolare

struct Settings
{
    int mode = REVERSE, len = 2, rep = 4, rate = 3, panMode = 0; double bpm = 120; int num = 4; double selA = 0, selB = 0; int gen = 0;   // selezione in secondi, gen: quale registrazione
    float size = 0.5f, tone = 0.5f, smooth = 0.5f, thr = -60, low = 150;
    float fade = 0, pan = 0, gate = 1, pitch = 0, filt = 0;
    bool ch = false, ph = false, bv = false; float chDepth = 0.4f, chMix = 0.5f, phTone = 0.5f, phMix = 1, bvSize = 0.4f, bvMix = 0.5f;
    bool sAft = false, dAft = true; int dRep = 6, dRate = 1; float dFb = 0.78f, dDark = 0.3f, dPing = 0.5f, dLow = 150; bool dRev = false;
    bool tr = false; int trRate = 3; float trDepth = 0.8f;
    float out = 0; Curve env;
    auto tieFx() const { return std::tie (mode, len, rep, rate, panMode, bpm, num, selA, selB, gen, size, tone, smooth, thr, low, fade, pan, gate, pitch, filt, ch, ph, bv, chDepth, chMix, phTone, phMix, bvSize, bvMix, dRep, dRate, dFb, dDark, dPing, dLow, dRev, tr, trRate, trDepth, sAft, dAft); }
    auto tie() const { return std::tuple_cat (tieFx(), std::tie (env)); }
    bool operator== (const Settings& o) const { return tie() == o.tie() && out == o.out; }
    bool operator!= (const Settings& o) const { return ! (*this == o); }
    bool aft() const { return mode == STUTTER ? sAft : mode == DELAY && dAft; }   // l'effetto viene dopo la parola invece che prima
    double beats() const { return mode == REVERSE ? lenBars (len) * num : mode == DELAY ? dRep * rateBeats (dRate) : rep * rateBeats (rate); }   // quanto dura l'effetto prima della voce
};
struct Clip { Buf b; double sr = 48000; int anchor = 0, body = 0; Settings s; double from (double selA) const { return selA - anchor / sr; } double secs() const { return b.getNumSamples() / sr; } };   // anchor: il campione in cui entra la parola (negativo se l'effetto parte dopo); body: quanto e' lungo l'effetto senza la sfumata finale

inline float cubic (const float* s, int n, double pos)
{
    const int i = (int) std::floor (pos); const float t = (float) (pos - i); auto at = [&] (int k) { return s[juce::jlimit (0, n - 1, k)]; };
    const float a = at (i - 1), b = at (i), c = at (i + 1), d = at (i + 2);
    return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}
inline Buf resample (const Buf& in, double ratio)   // ratio = frequenza d'ingresso / d'uscita
{
    if (std::abs (ratio - 1) < 1e-6) return in;
    Buf o (in.getNumChannels(), juce::jmax (1, (int) std::lround (in.getNumSamples() / ratio)));
    Buf pre; const Buf* src = &in;
    if (ratio > 1.001) { pre.makeCopyOf (in); for (int c = 0; c < pre.getNumChannels(); ++c) { jkit::Bq f, h; f.lp (48000, 21600 / ratio, 0.54); h.lp (48000, 21600 / ratio, 1.31); float* d = pre.getWritePointer (c); for (int i = 0; i < pre.getNumSamples(); ++i) d[i] = h.p (f.p (d[i])); } src = &pre; }   // salendo d'intonazione niente aliasing
    for (int c = 0; c < o.getNumChannels(); ++c) { const float* s = src->getReadPointer (c); float* d = o.getWritePointer (c); for (int i = 0; i < o.getNumSamples(); ++i) d[i] = cubic (s, in.getNumSamples(), i * ratio); }
    return o;
}
inline void fadeEdges (Buf& b, int in, int out)
{
    const int n = b.getNumSamples(); in = juce::jmin (in, n / 2); out = juce::jmin (out, n / 2);
    for (int c = 0; c < b.getNumChannels(); ++c) { float* d = b.getWritePointer (c); for (int i = 0; i < in; ++i) d[i] *= 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * i / in); for (int i = 0; i < out; ++i) d[n - 1 - i] *= 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * i / out); }
}
// convoluzione con FFT
inline std::vector<float> convolve (const float* x, int nx, const std::vector<float>& h)
{
    const int need = nx + (int) h.size(); int order = 8; while ((1 << order) < need) ++order; const int N = 1 << order;
    juce::dsp::FFT fft (order); std::vector<float> A ((size_t) N * 2, 0.0f), B ((size_t) N * 2, 0.0f);
    std::copy (x, x + nx, A.begin()); std::copy (h.begin(), h.end(), B.begin());
    fft.performRealOnlyForwardTransform (A.data()); fft.performRealOnlyForwardTransform (B.data());
    for (int i = 0; i < N; ++i) { const float ar = A[(size_t) i * 2], ai = A[(size_t) i * 2 + 1], br = B[(size_t) i * 2], bi = B[(size_t) i * 2 + 1]; A[(size_t) i * 2] = ar * br - ai * bi; A[(size_t) i * 2 + 1] = ar * bi + ai * br; }
    fft.performRealOnlyInverseTransform (A.data()); A.resize ((size_t) need); return A;
}
// risposta di un riverbero denso: rumore diviso in quattro bande, le alte muoiono prima (come in una stanza vera), due canali diversi
inline std::vector<float> verbIR (double sr, double rt60, int len, int ch)
{
    std::vector<float> h ((size_t) juce::jmax (64, len)); juce::Random r (ch ? 9173 : 311), m (77);
    jkit::Bq l1, l2, l3; l1.lp (sr, 260); l2.lp (sr, 1300); l3.lp (sr, 4800);
    const double k[4] = { 1.1, 1.0, 0.82, 0.55 }; double g[4], q[4]; for (int b = 0; b < 4; ++b) { g[b] = 1; q[b] = std::pow (10.0, -3.0 / (rt60 * k[b] * sr)); }
    const int at = (int) (0.004 * sr);
    for (size_t i = 0; i < h.size(); ++i)
    {
        const float w = (float) ((r.nextDouble() * 2 - 1) * 0.94 + (m.nextDouble() * 2 - 1) * 0.34);
        const float a = l1.p (w), ab = l2.p (w), abc = l3.p (w); const float bands[4] = { a, ab - a, abc - ab, w - abc }; float y = 0;
        for (int b = 0; b < 4; ++b) { y += bands[b] * (float) g[b]; g[b] *= q[b]; }
        h[i] = y * juce::jmin (1.0f, (float) i / at);
    }
    return h;
}
inline float loudRms (const Buf& b, double sr)   // il livello dei punti forti (finestre di 40 ms)
{
    const int w = juce::jmax (16, (int) (0.04 * sr)), n = b.getNumSamples(); float m = 0;
    for (int i = 0; i < n; i += w / 2) { float e = 0; const int k = juce::jmin (w, n - i); for (int c = 0; c < b.getNumChannels(); ++c) e = juce::jmax (e, b.getRMSLevel (c, i, k)); m = juce::jmax (m, e * std::sqrt ((float) k / w)); }
    return m;
}
// quello che sta sotto la soglia (fiato, stanza, rientro del beat) non entra nell'effetto
inline void gateBelow (Buf& b, double sr, float thrDb)
{
    if (thrDb <= -59.5f) return;
    const float t = b.getMagnitude (0, b.getNumSamples()) * juce::Decibels::decibelsToGain (thrDb);   // sotto il picco del pezzo scelto: vale anche per una voce registrata piano
    float env = 0, g = 0; const float rel = std::exp (-1.0f / (0.03f * (float) sr)), kg = 1.0f - std::exp (-1.0f / (0.004f * (float) sr)); const int look = (int) (0.006 * sr), n = b.getNumSamples();
    std::vector<float> G ((size_t) n);
    for (int i = 0; i < n; ++i) { float x = 0; if (i + look < n) for (int c = 0; c < b.getNumChannels(); ++c) x = juce::jmax (x, std::abs (b.getSample (c, i + look))); env = juce::jmax (x, env * rel); g += kg * ((env > t ? 1.0f : 0.0f) - g); G[(size_t) i] = g; }
    for (int c = 0; c < b.getNumChannels(); ++c) { float* d = b.getWritePointer (c); for (int i = 0; i < n; ++i) d[i] *= G[(size_t) i]; }
}
inline void toneShape (Buf& b, double sr, float tone, float low)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        jkit::Bq h1, h2, l1, l2, sh; h1.hp (sr, low, 0.54); h2.hp (sr, low, 1.31);
        const double cut = tone < 0.5f ? 500.0 * std::pow (36.0, tone * 2.0) : 20000.0; l1.lp (sr, juce::jmin (cut, sr * 0.45), 0.54); l2.lp (sr, juce::jmin (cut, sr * 0.45), 1.31);
        if (tone > 0.5f) sh.highShelf (sr, 3500, (tone - 0.5f) * 2 * 12); const bool lp = tone < 0.495f, hp = low > 21; float* d = b.getWritePointer (c);
        for (int i = 0; i < b.getNumSamples(); ++i) { float x = d[i]; if (hp) x = h2.p (h1.p (x)); if (lp) x = l2.p (l1.p (x)); else x = sh.p (x); d[i] = x; }
    }
}
inline void reverseBuf (Buf& b) { for (int c = 0; c < b.getNumChannels(); ++c) std::reverse (b.getWritePointer (c), b.getWritePointer (c) + b.getNumSamples()); }

// ----------------------------------------------------------------------------------------------- REVERSE
constexpr double kPost = 0.07;   // l'effetto non si tronca sull'attacco della parola: sfuma sotto di lei in 70 ms (prima il taglio netto si sentiva come un colpo)
inline void lastFade (Buf& b, int n) { n = juce::jmin (n, b.getNumSamples()); const int N = b.getNumSamples(); for (int c = 0; c < b.getNumChannels(); ++c) { float* d = b.getWritePointer (c) + N - n; for (int i = 0; i < n; ++i) { const float x = 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (i + 1) / n); d[i] *= x * x; } } }
inline Buf swell (Buf sel, double sr, int L, const Settings& S)
{
    const int P = (int) (kPost * sr);
    const float ref = loudRms (sel, sr);
    gateBelow (sel, sr, S.thr);
    const int feed = juce::jmin (sel.getNumSamples(), (int) (4.0 * sr)); Buf x (2, feed); for (int c = 0; c < 2; ++c) x.copyFrom (c, 0, sel, c, 0, feed);
    fadeEdges (x, 8, (int) (0.02 * sr)); reverseBuf (x);
    const double Ls = L / sr, rt = juce::jmax (0.12, Ls * 0.55 * std::pow (8.2, (double) S.size));   // SIZE e' relativa alla durata: ogni valore riempie bene la misura
    Buf o (2, L + P); o.clear();
    for (int c = 0; c < 2; ++c)
    {
        const auto h = verbIR (sr, rt, juce::jmin (feed + L, (int) (rt * 1.7 * sr)), c); const auto y = convolve (x.getReadPointer (c), feed, h);
        for (int i = -juce::jmin (P, feed - 1); i < L && feed + i < (int) y.size(); ++i) o.setSample (c, L - 1 - i, y[(size_t) (feed + i)]);   // la coda, girata: arriva dove entra la voce e ci sfuma sotto
    }
    toneShape (o, sr, S.tone, S.low);
    if (S.smooth > 0.001f)
    {   // SMOOTH: la salita segue una curva regolare invece delle sillabe
        const int hop = juce::jmax (1, (int) (0.01 * sr)), LL = L + P, K = LL / hop + 2, W = 6; std::vector<float> e ((size_t) K, 0.0f), s ((size_t) K), g ((size_t) K, 1.0f);
        for (int k = 0; k < K; ++k) { const int a = k * hop; if (a >= LL) { e[(size_t) k] = e[(size_t) k - 1]; continue; } const int m = juce::jmin (hop, LL - a); const float l = o.getRMSLevel (0, a, m), r = o.getRMSLevel (1, a, m); e[(size_t) k] = l * l + r * r; }
        float mx = 1e-9f; for (int k = 0; k < K; ++k) { float t = 0; int q = 0; for (int j = -W; j <= W; ++j) if (k + j >= 0 && k + j < K) { t += e[(size_t) (k + j)]; ++q; } s[(size_t) k] = std::sqrt (t / q); mx = juce::jmax (mx, s[(size_t) k]); }
        for (int k = 0; k < K; ++k) { const double left = juce::jmax (0.0, Ls - k * 0.01); const float want = mx * (float) std::pow (10.0, -3.0 * left / rt * 0.8); g[(size_t) k] = juce::jlimit (0.03f, 6.0f, std::pow (want / juce::jmax (s[(size_t) k], mx * 1e-4f), S.smooth)); }
        for (int c = 0; c < 2; ++c) { float* d = o.getWritePointer (c); for (int i = 0; i < LL; ++i) { const float p = (float) i / hop; const int k = (int) p; d[i] *= g[(size_t) k] + (p - k) * (g[(size_t) juce::jmin (K - 1, k + 1)] - g[(size_t) k]); } }
    }
    const float now = loudRms (o, sr); if (now > 1e-6f) o.applyGain (juce::jmin (200.0f, ref * 0.8f / now));   // arriva al livello della voce, poi decide OUTPUT
    fadeEdges (o, (int) (L * 0.04), 0); lastFade (o, P);
    return o;
}
// riverbero al contrario sopra una sequenza, senza cambiarne la durata
inline void backVerb (Buf& b, double sr, float size, float mix)
{
    const int n = b.getNumSamples(); if (n < 32 || mix <= 0.001f) return;
    const double rt = 0.25 * std::pow (16.0, (double) size); Buf x; x.makeCopyOf (b); reverseBuf (x); Buf w (2, n);
    for (int c = 0; c < 2; ++c) { const auto y = convolve (x.getReadPointer (c), n, verbIR (sr, rt, juce::jmin (n, (int) (rt * 1.7 * sr)), c)); for (int i = 0; i < n; ++i) w.setSample (c, n - 1 - i, y[(size_t) i]); }
    toneShape (w, sr, 0.5f, 180); const float a = loudRms (b, sr), k = loudRms (w, sr); if (k > 1e-6f) w.applyGain (a / k * mix);
    b.applyGain (1.0f - 0.35f * mix); for (int c = 0; c < 2; ++c) b.addFrom (c, 0, w, c, 0, n);
}
// ----------------------------------------------------------------------------------------------- effetti
inline void phone (Buf& b, double sr, float tone, float mix)
{
    const double f0 = 700 * std::pow (4.0, (double) tone); const float ref = loudRms (b, sr); Buf w; w.makeCopyOf (b);
    for (int i = 0; i < w.getNumSamples(); ++i) { const float m = 0.5f * (w.getSample (0, i) + w.getSample (1, i)); w.setSample (0, i, m); w.setSample (1, i, m); }   // il telefono e' mono
    for (int c = 0; c < 2; ++c) { jkit::Bq h1, h2, l1, l2, pk; h1.hp (sr, f0 * 0.42, 0.8); h2.hp (sr, f0 * 0.42, 0.8); l1.lp (sr, f0 * 2.3, 0.8); l2.lp (sr, f0 * 2.3, 0.8); pk.peak (sr, f0 * 1.25, 1.2, 7);
        float* d = w.getWritePointer (c); for (int i = 0; i < w.getNumSamples(); ++i) d[i] = l2.p (l1.p (std::tanh (3.0f * pk.p (h2.p (h1.p (d[i]))) / juce::jmax (0.05f, ref * 2.5f)))); }
    const float k = loudRms (w, sr); if (k > 1e-6f) w.applyGain (ref / k);
    for (int c = 0; c < 2; ++c) { b.applyGain (c, 0, b.getNumSamples(), 1 - mix); b.addFrom (c, 0, w, c, 0, b.getNumSamples(), mix); }
}
inline void chorus (Buf& b, double sr, float depth, float mix)
{
    Buf in; in.makeCopyOf (b); const int n = b.getNumSamples(); const double base[3] = { 0.011, 0.017, 0.023 }, hz[3] = { 0.63, 0.87, 1.13 };
    for (int c = 0; c < 2; ++c) { const float* s = in.getReadPointer (c); float* d = b.getWritePointer (c);
        for (int i = 0; i < n; ++i) { float w = 0; for (int v = 0; v < 3; ++v) { const double t = (base[v] + 0.0045 * depth * std::sin (juce::MathConstants<double>::twoPi * (hz[v] * i / sr + v / 3.0 + c * 0.25))) * sr; if (i - t > 1) w += cubic (s, n, i - t); }
            d[i] = s[i] * (1 - 0.3f * mix) + w * 0.5f * mix; } }
}
// ----------------------------------------------------------------------------------------------- STUTTER
inline Buf stutter (const Buf& sel, double sr, const Settings& S)
{
    const double step = rateBeats (S.rate) * 60.0 / S.bpm * sr; const int R = juce::jmax (1, S.rep), L0 = juce::jmax (32, (int) std::lround (step * R)), P = S.sAft ? juce::jlimit ((int) (kPost * sr), (int) sr, sel.getNumSamples() - (int) step) : (int) (kPost * sr), L = L0 + P; Buf o (2, L); o.clear();   // l'ultimo colpo non si tronca: sfuma sotto la parola, o finisce di dirla se viene dopo
    for (int k = 0; k < R; ++k)
    {
        const float t = R > 1 ? (float) k / (R - 1) : 1.0f; const int at = (int) std::lround (k * step), slot = juce::jmin (L0, (int) std::lround ((k + 1) * step)) - at;
        const double ratio = std::pow (2.0, S.pitch * t / 12.0); const int want = juce::jmax (24, (int) (slot * juce::jlimit (0.05f, 1.0f, S.gate))) + (k == R - 1 && S.gate > 0.98f ? P : 0), need = juce::jmin (sel.getNumSamples(), (int) (want * ratio) + 8);
        Buf p (2, need); for (int c = 0; c < 2; ++c) p.copyFrom (c, 0, sel, c, 0, need);
        p = resample (p, ratio); const int m = juce::jmin (want, p.getNumSamples()); Buf q (2, m); for (int c = 0; c < 2; ++c) q.copyFrom (c, 0, p, c, 0, m);
        if (std::abs (S.filt) > 0.01f)
        {   // FILTRO: a destra si apre ripetizione dopo ripetizione, a sinistra si chiude
            const float amt = std::abs (S.filt), pos = S.filt > 0 ? t : 1 - t; const double lo = 18000 * std::pow (350.0 / 18000.0, (double) amt), cut = juce::jmin (sr * 0.45, lo * std::pow (18000 / lo, (double) pos));
            if (cut < 17000) for (int c = 0; c < 2; ++c) { jkit::Bq a, b2; a.lp (sr, cut, 0.6); b2.lp (sr, cut, 1.2); float* d = q.getWritePointer (c); for (int i = 0; i < m; ++i) d[i] = b2.p (a.p (d[i])); }
        }
        fadeEdges (q, juce::jmin (m / 8, (int) (0.0015 * sr)), juce::jmin (m / 4, (int) (0.005 * sr)));
        const float g = std::pow (10.0f, -36.0f * S.fade * (1 - t) / 20.0f);
        float pn = S.panMode == 0 ? (k & 1 ? S.pan : -S.pan) : S.panMode == 1 ? S.pan * (2 * t - 1) : S.pan;   // alterna, viaggia da un lato all'altro, fisso
        const float a = (pn + 1) * juce::MathConstants<float>::pi / 4, gl = juce::jmin (1.0f, std::cos (a) * 1.41421f), gr = juce::jmin (1.0f, std::sin (a) * 1.41421f), spill = std::abs (pn) * 0.5f;
        for (int i = 0; i < m && at + i < L; ++i) { float l = q.getSample (0, i), r = q.getSample (1, i); const float mid = 0.5f * (l + r); l += spill * (mid - l); r += spill * (mid - r); o.addSample (0, at + i, l * g * gl); o.addSample (1, at + i, r * g * gr); }
    }
    if (S.ph) phone (o, sr, S.phTone, S.phMix);
    if (S.ch) chorus (o, sr, S.chDepth, S.chMix);
    if (S.bv) backVerb (o, sr, S.bvSize, S.bvMix);
    fadeEdges (o, 16, 0); lastFade (o, S.sAft ? (int) (0.05 * sr) : P);
    return o;
}
// ----------------------------------------------------------------------------------------------- DELAY al contrario
// gli echi arrivano PRIMA della parola: il piu' lontano e' il piu' piano e scuro, l'ultimo tocca l'attacco
inline Buf runUp (const Buf& sel, double sr, const Settings& S)
{
    const double step = rateBeats (S.dRate) * 60.0 / S.bpm * sr; const int R = juce::jmax (1, S.dRep), L0 = juce::jmax (32, (int) std::lround (step * R)), P = (int) (kPost * sr), L = L0 + P; Buf o (2, L); o.clear(); const float ref = loudRms (sel, sr);
    const int W = juce::jmin (sel.getNumSamples(), (int) (4.0 * sr));
    for (int k = R; k >= 1; --k)
    {
        const int at = L0 - (int) std::lround (k * step), m = juce::jmin (W, L - at); if (m < 16) continue; Buf q (2, m);
        for (int c = 0; c < 2; ++c) q.copyFrom (c, 0, sel, c, 0, m); if (S.dRev) reverseBuf (q);
        const double cut = 17000 * std::pow (0.45, S.dDark * (k - 1) * 0.9); if (cut < 16000) for (int c = 0; c < 2; ++c) { jkit::Bq a, b; a.lp (sr, juce::jmax (350.0, cut), 0.6); b.lp (sr, juce::jmax (350.0, cut), 1.0); float* d = q.getWritePointer (c); for (int i = 0; i < m; ++i) d[i] = b.p (a.p (d[i])); }
        fadeEdges (q, (int) (0.0015 * sr), juce::jmin (m / 3, (int) (0.02 * sr)));
        const float g = 0.9f * std::pow (S.dFb, (float) (k - 1)), pn = k & 1 ? S.dPing : -S.dPing, a = (pn + 1) * juce::MathConstants<float>::pi / 4, gl = g * juce::jmin (1.0f, std::cos (a) * 1.41421f), gr = g * juce::jmin (1.0f, std::sin (a) * 1.41421f);
        o.addFrom (0, at, q, 0, 0, m, gl); o.addFrom (1, at, q, 1, 0, m, gr);
    }
    toneShape (o, sr, 0.5f, S.dLow); const float now = loudRms (o, sr); if (now > ref * 1.05f) o.applyGain (ref * 1.05f / now);
    if (S.ph) phone (o, sr, S.phTone, S.phMix); if (S.ch) chorus (o, sr, S.chDepth, S.chMix); if (S.bv) backVerb (o, sr, S.bvSize, S.bvMix);
    fadeEdges (o, 16, 0); lastFade (o, P); return o;
}
// DELAY normale: la parola si ripete a tempo DOPO, sempre piu' piano e scura
inline Buf throwOut (const Buf& sel, double sr, const Settings& S)
{
    const double step = rateBeats (S.dRate) * 60.0 / S.bpm * sr; const int R = juce::jmax (1, S.dRep), W = juce::jmin (sel.getNumSamples(), (int) (4.0 * sr)), L = (int) std::lround (step * R) + W + 32; Buf o (2, L); o.clear(); const float ref = loudRms (sel, sr);
    Buf q (2, W); for (int c = 0; c < 2; ++c) q.copyFrom (c, 0, sel, c, 0, W); if (S.dRev) reverseBuf (q); fadeEdges (q, (int) (0.0015 * sr), juce::jmin (W / 3, (int) (0.03 * sr)));
    for (int k = 1; k <= R; ++k)
    {
        Buf e; e.makeCopyOf (q); const double cut = 17000 * std::pow (0.45, S.dDark * (k - 1) * 0.9); if (cut < 16000) for (int c = 0; c < 2; ++c) { jkit::Bq a, b; a.lp (sr, juce::jmax (350.0, cut), 0.6); b.lp (sr, juce::jmax (350.0, cut), 1.0); float* d = e.getWritePointer (c); for (int i = 0; i < W; ++i) d[i] = b.p (a.p (d[i])); }
        const int at = (int) std::lround (k * step), m = juce::jmin (W, L - at); const float g = 0.75f * std::pow (S.dFb, (float) (k - 1)), pn = k & 1 ? -S.dPing : S.dPing, a = (pn + 1) * juce::MathConstants<float>::pi / 4, gl = g * juce::jmin (1.0f, std::cos (a) * 1.41421f), gr = g * juce::jmin (1.0f, std::sin (a) * 1.41421f);
        o.addFrom (0, at, e, 0, 0, m, gl); o.addFrom (1, at, e, 1, 0, m, gr);
    }
    toneShape (o, sr, 0.5f, S.dLow); const float now = loudRms (o, sr); if (now > ref) o.applyGain (ref / now);
    if (S.ph) phone (o, sr, S.phTone, S.phMix); if (S.ch) chorus (o, sr, S.chDepth, S.chMix); if (S.bv) backVerb (o, sr, S.bvSize, S.bvMix);
    fadeEdges (o, 16, (int) (0.02 * sr)); return o;
}
inline void tremolo (Buf& b, double sr, const Settings& S, int body)   // conta all'indietro dalla voce: l'ultimo battito e' sempre pieno
{
    const int n = b.getNumSamples(); const double per = rateBeats (S.trRate) * 60.0 / S.bpm * sr;
    for (int i = 0; i < n; ++i) { const float p = (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * ((body - i) / per + 0.18))), g = 1.0f - S.trDepth * (1.0f - p * p * (3 - 2 * p)); for (int c = 0; c < 2; ++c) b.getWritePointer (c)[i] *= g; }
}
struct FxCache { bool ok = false; double sr = 0; Settings key; Buf fx, sel; };   // cosi' curva, output e voce attaccata si muovono senza rifare il riverbero
inline Clip render (const Buf& src, double srcRate, double sr, const Settings& S, FxCache* cache = nullptr)
{
    Clip C; C.sr = sr; C.s = S; const int a = juce::jlimit (0, src.getNumSamples(), (int) std::lround (S.selA * srcRate)), z = juce::jlimit (0, src.getNumSamples(), (int) std::lround (S.selB * srcRate));
    if (z - a < (int) (0.004 * srcRate)) return C;
    Buf sel, fx;
    if (cache != nullptr && cache->ok && cache->sr == sr && cache->key.tieFx() == S.tieFx()) { sel.makeCopyOf (cache->sel); fx.makeCopyOf (cache->fx); }
    else
    {
        sel.setSize (2, z - a); for (int c = 0; c < 2; ++c) sel.copyFrom (c, 0, src, juce::jmin (c, src.getNumChannels() - 1), a, z - a);
        sel = resample (sel, srcRate / sr);
        if (S.mode == REVERSE)
        {
            fx = swell (sel, sr, juce::jmax (64, (int) std::lround (S.beats() * 60.0 / S.bpm * sr)), S); if (S.ph) phone (fx, sr, S.phTone, S.phMix); if (S.ch) chorus (fx, sr, S.chDepth, S.chMix); if (S.ph || S.ch) { fadeEdges (fx, 16, 0); lastFade (fx, (int) (kPost * sr)); }
        }
        else fx = S.mode == DELAY ? (S.dAft ? throwOut (sel, sr, S) : runUp (sel, sr, S)) : stutter (sel, sr, S);
        if (S.tr) tremolo (fx, sr, S, S.aft() ? 0 : juce::jmax (64, (int) std::lround (S.beats() * 60.0 / S.bpm * sr)));
        if (cache != nullptr) { cache->ok = true; cache->sr = sr; cache->key = S; cache->fx.makeCopyOf (fx); cache->sel.makeCopyOf (sel); }
    }
    const int pre = juce::jmin (fx.getNumSamples(), juce::jmax (32, (int) std::lround (S.beats() * 60.0 / S.bpm * sr))); C.body = S.aft() ? fx.getNumSamples() : pre; C.anchor = ! S.aft() ? pre : S.mode == STUTTER ? -sel.getNumSamples() : 0;
    if (! S.env.empty()) { const int n = fx.getNumSamples(); float g = curveGain (curveAt (S.env, 0)); const float k = 1.0f - std::exp (-1.0f / (0.002f * (float) sr)); for (int i = 0; i < n; ++i) { g += k * (curveGain (curveAt (S.env, juce::jmin (1.0f, (float) i / C.body))) - g); for (int c = 0; c < 2; ++c) fx.getWritePointer (c)[i] *= g; } }
    C.b = std::move (fx);
    C.b.applyGain (juce::Decibels::decibelsToGain (S.out));
    const float pk = C.b.getMagnitude (0, C.b.getNumSamples()); if (pk > 0.98f) C.b.applyGain (0.98f / pk);   // il WAV non clippa mai
    return C;
}
// ----------------------------------------------------------------------------------------------- sillabe
struct Syl { double a, b; };
inline std::vector<Syl> syllables (const Buf& b, double sr)
{
    std::vector<Syl> R; const int n = b.getNumSamples(), H = juce::jmax (1, (int) (0.005 * sr)), K = n / H; if (K < 8) return R;
    std::vector<float> full ((size_t) K), hi ((size_t) K); jkit::Bq f1, f2; f1.hp (sr, 250); f2.hp (sr, 250); float mx = -120;
    for (int k = 0; k < K; ++k) { double e = 1e-12, h = 1e-12; for (int i = k * H; i < (k + 1) * H; ++i) { const float x = 0.5f * (b.getSample (0, i) + b.getSample (juce::jmin (1, b.getNumChannels() - 1), i)), y = f2.p (f1.p (x)); e += x * x; h += y * y; } full[(size_t) k] = (float) (10 * std::log10 (e / H)); hi[(size_t) k] = (float) (10 * std::log10 (h / H)); }
    auto sm = [K] (std::vector<float>& v) { auto o = v; for (int k = 0; k < K; ++k) { float t = 0; int q = 0; for (int j = -2; j <= 2; ++j) if (k + j >= 0 && k + j < K) { t += o[(size_t) (k + j)]; ++q; } v[(size_t) k] = t / q; } }; sm (full); sm (hi);
    for (auto v : full) mx = juce::jmax (mx, v); if (mx < -65) return R; const float thr = juce::jmax (mx - 38, -68.0f);
    std::vector<int> on; int last = -1000;
    for (int k = 1; k < K - 1; ++k)
    {
        if (full[(size_t) k] < thr) continue; float lo = 200; int kl = k; for (int j = juce::jmax (0, k - 14); j < k; ++j) if (hi[(size_t) j] < lo) { lo = hi[(size_t) j]; kl = j; }
        const bool start = kl < k && full[(size_t) juce::jmax (0, k - 1)] < thr;
        if (k - last > 14 && (start || hi[(size_t) k] - lo > 7.0f)) { on.push_back (juce::jmax (last + 1, start ? k - 1 : kl)); last = k; while (k + 1 < K && hi[(size_t) k + 1] > hi[(size_t) k] + 0.3f) ++k; }
    }
    auto zero = [&] (int s, int dir) { const float* x = b.getReadPointer (0); for (int i = 0; i < (int) (0.004 * sr); ++i) { const int p = s + dir * i; if (p < 1 || p >= n) break; if ((x[p - 1] <= 0) != (x[p] <= 0)) return p; } return juce::jlimit (0, n - 1, s); };
    for (size_t i = 0; i < on.size(); ++i)
    {
        const int lim = i + 1 < on.size() ? on[i + 1] : K; int e = on[i] + 3; int quiet = 0, endk = lim; for (; e < lim; ++e) { quiet = full[(size_t) e] < thr ? quiet + 1 : 0; if (quiet > 8) { endk = e - 6; break; } }
        const double a = zero (on[i] * H, -1) / sr, z = zero (juce::jmin (n - 1, endk * H), 1) / sr; if (z - a > 0.03) R.push_back ({ a, z });
    }
    return R;
}
}
