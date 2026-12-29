#pragma once
// RIMESCOLA: il loop diventa una fila di pezzi tutti uguali (ottavi o sedicesimi) e i pezzi si scambiano di posto con criterio.
#include "DnaAnalysis.h"

namespace dna
{
enum Fx : juce::uint8 { FX_NONE = 0, FX_REV, FX_X2, FX_X3, FX_X4, FX_LOW, FX_MUTE };
enum IdeaStyle { I_SIMILI = 0, I_ACCORDI, I_FOLLE, kIdeaStyles };
struct Tile { int src = 0; juce::uint8 fx = FX_NONE; bool lock = false; };
struct Idea
{
    int n = 0, div = 2; double d = 0, first = 0; float bpm = 120;   // n pezzi lunghi d secondi, il primo comincia a first
    std::vector<Tile> t; std::vector<double> on;                    // on: di quanto il colpo di quel pezzo anticipa la griglia (secondi, <= 0)
    int changed() const { int c = 0; for (int i = 0; i < n; ++i) c += t[(size_t) i].src != i || t[(size_t) i].fx != FX_NONE; return c; }
    bool joined (int i) const { return i > 0 && i < n && t[(size_t) i].fx == FX_NONE && t[(size_t) i - 1].fx == FX_NONE && t[(size_t) i].src == t[(size_t) i - 1].src + 1; }
};
inline Idea makeIdea (const Analysis& A)
{
    Idea I; if (A.bpm <= 0 || A.frames < 8) return I; I.bpm = A.bpm; const double beat = 60.0 / A.bpm; I.first = A.loopFit ? 0.0 : juce::jmax (0.0, (double) A.firstBeat); const double len = A.dur - I.first; int beats = A.loopFit ? A.beats : (int) std::floor (len / beat + 0.05); beats = juce::jmin (32, beats); if (beats < 2) return I;
    I.div = beats <= 8 ? 4 : 2; I.n = beats * I.div; I.d = beat / I.div; I.t.resize ((size_t) I.n); I.on.assign ((size_t) I.n + 1, 0.0); for (int i = 0; i < I.n; ++i) I.t[(size_t) i].src = i;
    const double sr = A.sr; for (int i = 0; i <= I.n; ++i) { const double g = I.first + i * I.d; double best = 0; for (int s : A.onsetSmp) { const double o = s / sr - g; if (o < -0.002 && o > -juce::jmin (0.03, I.d * 0.3)) best = juce::jmin (best, o - 0.0015); } I.on[(size_t) i] = best; }
    return I;
}
// rimescola i pezzi liberi. SIMILI: scambia pezzi che si somigliano, nello stesso punto del tempo. ACCORDI: sposta mezze battute intere. FOLLE: tutto, con giri al contrario e ripetizioni.
inline void shuffle (Idea& I, const Analysis& A, int style, float amount, int seed)
{
    if (I.n == 0) return; juce::Random r ((juce::int64) seed * 7919 + 13); const int n = I.n, div = I.div; struct F { float e = -80, hit = 0; std::array<float, 12> c {}; }; std::vector<F> f ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        const double a = I.first + i * I.d, b = a + I.d; auto& q = f[(size_t) i]; const double fs = A.fSec (1) - A.fSec (0); double s = 0; int m = 0; for (int k = juce::jmax (0, (int) (a / fs)); k < juce::jmin (A.frames, (int) (b / fs) + 1); ++k) { s = juce::jmax (s, (double) A.wavePk[(size_t) k]); for (int c = 0; c < 12; ++c) q.c[(size_t) c] += A.chroma[(size_t) k][(size_t) c]; ++m; } juce::ignoreUnused (m);
        q.e = (float) (20 * std::log10 (s + 1e-4)); for (size_t k = 0; k < A.onsets.size(); ++k) if (std::abs (A.fSec (A.onsets[k]) - a) < I.d * 0.35) q.hit = juce::jmax (q.hit, A.onsetStr[k]);
    }
    for (int i = 0; i < n; ++i) if (! I.t[(size_t) i].lock) { I.t[(size_t) i].src = i; I.t[(size_t) i].fx = FX_NONE; }
    auto put = [&] (int i, int s) { if (i < n && ! I.t[(size_t) i].lock) { I.t[(size_t) i].src = s; I.t[(size_t) i].fx = FX_NONE; } };
    if (style == I_ACCORDI)
    {
        const int B = div * 2, m = n / B; if (m < 2) return; std::vector<int> o ((size_t) m); for (int i = 0; i < m; ++i) o[(size_t) i] = i; const int sw = juce::jmax (1, juce::roundToInt (amount * m * 0.8f));
        for (int k = 0; k < sw; ++k) { const int a = r.nextInt (m); int b = r.nextInt (m); if (a == b) b = (b + 1 + r.nextInt (m - 1)) % m; if (r.nextFloat() < 0.35f) o[(size_t) a] = o[(size_t) b]; else std::swap (o[(size_t) a], o[(size_t) b]); }
        bool same = true; for (int i = 0; i < m; ++i) same &= o[(size_t) i] == i; if (same) std::swap (o[0], o[(size_t) m - 1]);
        for (int i = 0; i < m; ++i) for (int k = 0; k < B; ++k) put (i * B + k, o[(size_t) i] * B + k); return;
    }
    const bool mad = style == I_FOLLE; int made = 0; const int bar = div * 4;
    for (int i = 0; i < n;)
    {
        static const int runs[] = { 1, 2, 2, 4, 4, 8 }; int L = mad ? runs[r.nextInt (4)] : runs[1 + r.nextInt (5)]; while (L > 1 && (i % L != 0 || i + L > n)) L /= 2; const bool must = made == 0 && i + L >= n;
        if (! must && r.nextFloat() > amount * (i % bar == 0 && ! mad ? 0.5f : 1.0f)) { i += L; continue; }
        float bc = 1e9f; int bs = i; const int grid = mad ? 1 : juce::jmin (div, juce::jmax (L, div / 2));
        for (int s = 0; s + L <= n; ++s)
        {
            if (s == i || s % grid != i % grid) continue; float c = r.nextFloat() * (mad ? 6.0f : 2.2f);
            for (int k = 0; k < L; ++k) { const auto& x = f[(size_t) (i + k)]; const auto& y = f[(size_t) (s + k)]; c += (std::abs (x.e - y.e) * 0.10f + std::abs (x.hit - y.hit) * 2.0f + (1 - cosSim (x.c, y.c)) * (mad ? 0.6f : 2.0f)) / L; }
            if (s % bar == i % bar) c += 0.35f; if (std::abs (s - i) < L) c += 0.8f; if (c < bc) { bc = c; bs = s; }
        }
        if (bs != i) { for (int k = 0; k < L; ++k) put (i + k, bs + k); ++made; } i += L;
    }
    if (mad) for (int i = 1; i < n; ++i) { auto& t = I.t[(size_t) i]; if (t.lock) continue; const float x = r.nextFloat(); if (x > 0.34f * amount + 0.04f) continue; const float y = r.nextFloat(); t.fx = y < 0.28f ? FX_REV : y < 0.55f ? FX_X2 : y < 0.68f ? FX_X3 : y < 0.80f ? FX_X4 : y < 0.92f ? FX_LOW : FX_MUTE; }
}
struct Src { const float* a[2]; int len; double sr; };
inline float herm4 (const float* a, int len, double pos) { const int p = juce::jlimit (1, len - 3, (int) pos); const float f = (float) (pos - p), xm = a[p - 1], x0 = a[p], x1 = a[p + 1], x2 = a[p + 2], c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1); return ((c3 * f + c2) * f + c1) * f + x0; }
// un campione del pezzo i, a tau secondi dal suo inizio; D = quanto dura il pezzo adesso (al tempo della canzone)
inline void playTile (const Idea& I, const Src& S, int i, double tau, double D, float& l, float& r)
{
    const auto& t = I.t[(size_t) i]; if (t.fx == FX_MUTE) return; const double d = I.d, st0 = I.first + t.src * d; const bool same = std::abs (D - d) < d * 0.0015, ji = same && I.joined (i), jo = same && I.joined (i + 1); const double pre = ji ? 0.0 : I.on[(size_t) t.src], next = jo ? 0.0 : I.on[(size_t) t.src + 1];
    double p, w = 1, len = d - pre + next; auto fade = [] (double x, double a, double L, double b) { return juce::jlimit (0.0, 1.0, juce::jmin (a > 0 ? x / a : 1.0, b > 0 ? (L - x) / b : 1.0)); };
    switch (t.fx)
    {
        case FX_REV: { const double L = juce::jmin (D, d); if (tau >= L) return; p = st0 + L - tau; w = fade (tau, 0.004, L, 0.002); break; }
        case FX_X2: case FX_X3: case FX_X4: { const double L = D / (t.fx == FX_X2 ? 2 : t.fx == FX_X3 ? 3 : 4), u = std::fmod (tau, L); p = st0 + I.on[(size_t) t.src] + u; w = fade (u, 0.0012, L, 0.004); break; }
        case FX_LOW: { const double L = juce::jmin (D, len * 2); if (tau >= L) return; p = st0 + pre + tau * 0.5; w = fade (tau, 0.0015, L, 0.005); break; }
        default: { const double L = juce::jmin (D, len); if (tau >= L && ! jo) return; p = st0 + pre + tau; w = fade (tau, ji ? 0.0 : 0.0012, L, jo ? 0.0 : 0.005); }
    }
    const double q = p * S.sr; if (q < 0 || q >= S.len - 2) return; l += (float) (w * herm4 (S.a[0], S.len, q)); r += (float) (w * herm4 (S.a[1], S.len, q));
}
inline juce::String ideaText (const Idea& I) { juce::String s; for (auto& t : I.t) s << t.src << (t.lock ? "L" : "") << "." << (int) t.fx << " "; return s.trim(); }
inline bool ideaFrom (Idea& I, const juce::String& s) { auto k = juce::StringArray::fromTokens (s, " ", ""); if (k.size() != I.n || I.n == 0) return false; for (int i = 0; i < I.n; ++i) { auto& t = I.t[(size_t) i]; t.lock = k[i].contains ("L"); t.src = juce::jlimit (0, I.n - 1, k[i].getIntValue()); t.fx = (juce::uint8) juce::jlimit (0, (int) FX_MUTE, k[i].fromFirstOccurrenceOf (".", false, false).getIntValue()); } return true; }
}
