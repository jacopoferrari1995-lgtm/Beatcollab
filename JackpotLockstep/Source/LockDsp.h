#pragma once
// Jackpot Lockstep: orecchio (frasi, sillabe, respiri, S), confronto con la voce principale, spostamento sillaba per sillaba.
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <memory>
#include <vector>
#include <cmath>

namespace lk
{
constexpr int CB = 15, CS = 1 << CB, MAXC = 2048;   // pezzi da 32768 campioni: oltre 20 minuti di canzone
constexpr int NB = 22;                              // bande per confrontare le sillabe
// la traccia com'e' arrivata, a pezzi sulla linea del tempo della canzone; il silenzio non occupa memoria
struct Chunk { float d[2][CS]; std::atomic<bool> used { false }; Chunk() { std::memset (d, 0, sizeof (d)); } };
class Take
{
public:
    Take() : c (new std::atomic<Chunk*>[MAXC]) { for (int i = 0; i < MAXC; ++i) c[(size_t) i] = nullptr; }
    ~Take() { clear(); }
    void clear() { for (int i = 0; i < MAXC; ++i) delete c[(size_t) i].exchange (nullptr); }
    Chunk* at (int i) const { return i >= 0 && i < MAXC ? c[(size_t) i].load (std::memory_order_acquire) : nullptr; }
    void put (int i, Chunk* k) { c[(size_t) i].store (k, std::memory_order_release); }
    float get (juce::int64 p, int ch) const { if (p < 0) return 0; const auto* k = at ((int) (p >> CB)); return k ? k->d[ch][p & (CS - 1)] : 0.0f; }
    void read (juce::int64 p, int n, int ch, float* o) const { while (n > 0) { const int off = (int) (p & (CS - 1)), m = juce::jmin (n, CS - off); const auto* k = p >= 0 ? at ((int) (p >> CB)) : nullptr; if (k) std::memcpy (o, k->d[ch] + off, sizeof (float) * (size_t) m); else std::fill (o, o + m, 0.0f); o += m; p += m; n -= m; } }
    void readMid (juce::int64 p, int n, float* o) const { while (n > 0) { const int off = (int) (p & (CS - 1)), m = juce::jmin (n, CS - off); const auto* k = p >= 0 ? at ((int) (p >> CB)) : nullptr; if (k) for (int i = 0; i < m; ++i) o[i] = 0.5f * (k->d[0][off + i] + k->d[1][off + i]); else std::fill (o, o + m, 0.0f); o += m; p += m; n -= m; } }
    juce::Range<int> span() const { int a = -1, b = 0; for (int i = 0; i < MAXC; ++i) if (at (i)) { if (a < 0) a = i; b = i + 1; } return { juce::jmax (0, a), b }; }
private:
    std::unique_ptr<std::atomic<Chunk*>[]> c;
};

struct Phrase { int a = 0, b = 0; bool matched = false; float cost = 0; };   // in fotogrammi da 5 ms
enum FrameKind : juce::uint8 { K_GAP = 0, K_VOICE = 1, K_BREATH = 2, K_S = 4 };
struct Heard
{   // quello che l'orecchio ha capito di una traccia
    double sr = 48000; int hop = 240, n = 0; juce::int64 start = 0;
    std::vector<float> lvl, flux; std::vector<std::array<float, NB>> mel; std::vector<juce::uint8> kind; std::vector<Phrase> ph; std::vector<int> onsets;
    std::vector<float> env;   // inviluppo a 1 ms per rifinire gli attacchi
    float top = -100, noise = -100, peak = 0; int breaths = 0;
    double secOf (int f) const { return (start + (juce::int64) f * hop) / sr; }
    int frameOf (juce::int64 p) const { return (int) ((p - start) / hop); }
};
struct HP { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; void set (double sr, double f) { const double w = juce::MathConstants<double>::twoPi * f / sr, c = std::cos (w), al = std::sin (w) / 1.41421356, a0 = 1 + al; b0 = (float) ((1 + c) / 2 / a0); b1 = (float) (-(1 + c) / a0); b2 = b0; a1 = (float) (-2 * c / a0); a2 = (float) ((1 - al) / a0); z1 = z2 = 0; } float p (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };

inline Heard listen (const Take& t, double sr)
{
    Heard H; H.sr = sr; H.hop = juce::jmax (32, (int) std::round (sr * 0.005)); const auto sp = t.span(); if (sp.isEmpty()) return H;
    H.start = (juce::int64) sp.getStart() << CB; const juce::int64 len = (juce::int64) sp.getLength() << CB; H.n = (int) (len / H.hop); const int N = H.n; if (N < 40) { H.n = 0; return H; }
    int ord = 10; while ((1 << ord) < sr * 0.021) ++ord; const int F = 1 << ord; juce::dsp::FFT fft (ord); std::vector<float> win ((size_t) F), buf ((size_t) F * 2), x ((size_t) F);
    for (int i = 0; i < F; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / F);
    int be[NB + 1]; for (int b = 0; b <= NB; ++b) be[b] = juce::jlimit (1, F / 2 - 1, (int) std::round (110.0 * std::pow (8500.0 / 110.0, b / (double) NB) * F / sr)); for (int b = 1; b <= NB; ++b) be[b] = juce::jmax (be[b], be[b - 1] + 1);
    H.lvl.assign ((size_t) N, -100); H.flux.assign ((size_t) N, 0); H.mel.resize ((size_t) N); H.kind.assign ((size_t) N, K_GAP); std::vector<float> hf ((size_t) N, -100), vo ((size_t) N, 0), cen ((size_t) N, 0);
    for (int f = 0; f < N; ++f)
    {
        const juce::int64 c = H.start + (juce::int64) f * H.hop; auto& M = H.mel[(size_t) f]; M.fill (-9); if (! t.at ((int) ((c) >> CB)) && ! t.at ((int) (juce::jmax ((juce::int64) 0, c - F / 2) >> CB))) continue;
        t.readMid (c - F / 2, F, x.data()); double e = 0; for (int i = F / 4; i < F * 3 / 4; ++i) e += (double) x[(size_t) i] * x[(size_t) i]; H.lvl[(size_t) f] = (float) (10 * std::log10 (e / (F / 2) + 1e-11)); if (H.lvl[(size_t) f] < -85) continue;
        for (int i = 0; i < F; ++i) buf[(size_t) i] = x[(size_t) i] * win[(size_t) i]; std::fill (buf.begin() + F, buf.end(), 0.0f); fft.performRealOnlyForwardTransform (buf.data(), true);
        double hi = 0, all = 1e-9, cs = 0; for (int k = 1; k < F / 2; ++k) { const float p = buf[(size_t) k * 2] * buf[(size_t) k * 2] + buf[(size_t) k * 2 + 1] * buf[(size_t) k * 2 + 1]; const double hz = k * sr / F; if (hz > 90) { all += p; cs += p * hz; } if (hz > 4300) hi += p; buf[(size_t) k] = p; }
        for (int b = 0; b < NB; ++b) { double s = 1e-7; for (int k = be[b]; k < be[b + 1]; ++k) s += buf[(size_t) k]; M[(size_t) b] = (float) std::log (s / (be[b + 1] - be[b])); }
        hf[(size_t) f] = (float) (10 * std::log10 (hi / all + 1e-9)); cen[(size_t) f] = (float) (cs / all);
        // sonora o soffio: somiglianza con se stessa a un periodo di distanza (80-400 Hz)
        double best = 0; const int st = juce::jmax (1, (int) (sr / 12000)); for (int lag = (int) (sr / 400); lag < (int) (sr / 80) && lag < F / 2; lag += st) { double a = 0, b1 = 1e-9, b2 = 1e-9; for (int i = 0; i + lag < F; i += st * 2) { const float u = x[(size_t) i], v = x[(size_t) (i + lag)]; a += u * v; b1 += u * u; b2 += v * v; } best = juce::jmax (best, a / std::sqrt (b1 * b2)); } vo[(size_t) f] = (float) best;
    }
    { std::vector<float> s; for (float v : H.lvl) if (v > -85) s.push_back (v); if (s.size() < 20) { H.n = 0; return H; } std::sort (s.begin(), s.end()); H.top = s[s.size() * 95 / 100]; H.noise = s[s.size() * 4 / 100]; }
    for (int f = 1; f < N; ++f) { float s = 0; for (int b = 0; b < NB; ++b) s += juce::jmax (0.0f, juce::jmax (H.mel[(size_t) f][(size_t) b], -6.0f) - juce::jmax (H.mel[(size_t) f - 1][(size_t) b], -6.0f)); H.flux[(size_t) f] = s / NB; }
    // ---------------- dove c'e' voce: soglia con isteresi, relativa alla voce stessa
    const float on = juce::jlimit (H.top - 42, H.top - 17, H.noise + 12), off = on - 6; std::vector<char> act ((size_t) N, 0); bool g = false;
    for (int f = 0; f < N; ++f) { if (H.lvl[(size_t) f] > on) { if (! g) for (int k = f; k > 0 && k > f - 16 && H.lvl[(size_t) k] > off; --k) act[(size_t) k] = 1; g = true; } else if (H.lvl[(size_t) f] < off) g = false; act[(size_t) f] = g; }
    auto runs = [&] (auto pred) { std::vector<std::pair<int, int>> r; for (int f = 0; f < N;) { if (! pred (f)) { ++f; continue; } int e = f; while (e < N && pred (e)) ++e; r.push_back ({ f, e }); f = e; } return r; };
    for (auto& r : runs ([&] (int f) { return act[(size_t) f] != 0; })) if (r.second - r.first < 7) for (int f = r.first; f < r.second; ++f) act[(size_t) f] = 0;
    for (int f = 0; f < N; ++f) if (act[(size_t) f]) H.kind[(size_t) f] = (juce::uint8) (K_VOICE | (hf[(size_t) f] > -3.5f && vo[(size_t) f] < 0.75f ? K_S : 0));
    // ---------------- respiri: soffio senza nota, piu' piano della voce, lungo, appoggiato al silenzio
    for (auto& r : runs ([&] (int f) { return act[(size_t) f] && vo[(size_t) f] < 0.62f && H.lvl[(size_t) f] < H.top - 11 && hf[(size_t) f] < -1.0f; }))
    {
        const int L = r.second - r.first; if (L < 28 || L > 260) continue; auto quiet = [&] (int a, int b) { int q = 0; for (int f = a; f < b; ++f) q += f < 0 || f >= N || ! act[(size_t) f]; return q; };
        const bool before = quiet (r.first - 24, r.first) > 7, after = quiet (r.second, r.second + 24) > 7; if (! before) continue; (void) after;
        for (int f = r.first; f < r.second; ++f) H.kind[(size_t) f] = K_BREATH; ++H.breaths;
    }
    // ---------------- frasi: voce senza buchi lunghi (i respiri stanno fuori)
    for (auto& r : runs ([&] (int f) { return (H.kind[(size_t) f] & K_VOICE) != 0; })) { if (! H.ph.empty() && r.first - H.ph.back().b < 36) H.ph.back().b = r.second; else H.ph.push_back ({ r.first, r.second }); }
    H.ph.erase (std::remove_if (H.ph.begin(), H.ph.end(), [] (auto& p) { return p.b - p.a < 14; }), H.ph.end());
    // ---------------- attacchi delle sillabe
    for (auto& p : H.ph)
    {
        std::vector<float> s; for (int f = p.a; f < p.b; ++f) s.push_back (H.flux[(size_t) f]); std::sort (s.begin(), s.end()); const float th = juce::jmax (0.12f, s[s.size() * 6 / 10] * 1.6f); int last = p.a; H.onsets.push_back (p.a);
        for (int f = p.a + 6; f < p.b - 8; ++f) { auto fl = [&] (int k) { return H.flux[(size_t) k]; }; const float v = fl (f - 1) + fl (f) + fl (f + 1); if (v < th * 3) continue; bool mx = true; for (int k = -8; k <= 8 && mx; ++k) if (k != 0 && f + k > 0 && f + k + 1 < N) { const float w = fl (f + k - 1) + fl (f + k) + fl (f + k + 1); if (w > v || (w == v && k < 0)) mx = false; } if (mx && f - last >= 14) { H.onsets.push_back (f); last = f; } }
    }
    {   // inviluppo a 1 ms (sopra i 200 Hz)
        const int h1 = juce::jmax (1, (int) std::round (sr / 1000)); const int n1 = (int) (len / h1); H.env.assign ((size_t) n1, 0); HP hp; hp.set (sr, 200); std::vector<float> b ((size_t) h1); float z = 0; const float k = 0.35f;
        for (int i = 0; i < n1; ++i) { t.readMid (H.start + (juce::int64) i * h1, h1, b.data()); double e = 0; for (float v : b) { const float y = hp.p (v); e += y * y; H.peak = juce::jmax (H.peak, std::abs (v)); } const float l = (float) std::log (e / h1 + 1e-8); z += (l - z) * k; H.env[(size_t) i] = z; }
    }
    return H;
}

// ---------------------------------------------------------------- confronto: dove cade ogni sillaba della voce principale
struct Knot { double t = 0, target = 0; bool ok = false; float conf = 0; int phrase = -1; };   // secondi: attacco nella doppia, stesso attacco nella principale
struct Match { std::vector<Knot> k; int matched = 0, phrases = 0; float beforeMs = 0; };
inline Match compare (const Heard& D, Heard& ph, const Heard& L, float maxMs)
{
    Match M; M.phrases = (int) D.ph.size(); if (D.n == 0 || L.n == 0) { for (size_t i = 0; i < D.ph.size(); ++i) M.k.push_back ({ D.secOf (D.ph[i].a), D.secOf (D.ph[i].a), false, 0, (int) i }); return M; }
    const int W = juce::jmax (8, (int) std::round (maxMs / 5.0f) + 6); const double fs = D.hop / D.sr; const int dOff = (int) std::lround ((double) (D.start - L.start) / D.hop);   // fotogramma della doppia -> della principale
    auto norm = [] (const Heard& H, int a, int b) { std::array<float, NB> m {}; int c = 0; for (int f = a; f < b; ++f) if (f >= 0 && f < H.n && (H.kind[(size_t) f] & K_VOICE)) { for (int k = 0; k < NB; ++k) m[(size_t) k] += H.mel[(size_t) f][(size_t) k]; ++c; } for (auto& v : m) v = c ? v / c : -4.0f; return m; };
    std::vector<float> before;
    for (int pi = 0; pi < (int) D.ph.size(); ++pi)
    {
        const auto P = D.ph[(size_t) pi]; const int n = P.b - P.a, B = 2 * W + 1; const auto mD = norm (D, P.a, P.b), mL = norm (L, P.a + dOff - W, P.b + dOff + W);
        std::vector<std::array<float, NB + 2>> A ((size_t) n), Y ((size_t) (n + 2 * W));
        auto feat = [] (const Heard& H, int f, const std::array<float, NB>& m) { std::array<float, NB + 2> v {}; if (f < 0 || f >= H.n || ! (H.kind[(size_t) f] & K_VOICE)) { v[NB] = -3.2f; return v; } float s = 0; for (int k = 0; k < NB; ++k) { v[(size_t) k] = juce::jlimit (-6.0f, 6.0f, H.mel[(size_t) f][(size_t) k] - m[(size_t) k]); s += v[(size_t) k] * v[(size_t) k]; } s = 1.0f / std::sqrt (s + 2.0f); for (int k = 0; k < NB; ++k) v[(size_t) k] *= s; v[NB] = juce::jlimit (-3.2f, 1.0f, (H.lvl[(size_t) f] - H.top) * 0.08f); v[NB + 1] = juce::jmin (1.0f, H.flux[(size_t) f] * 1.2f); return v; };
        for (int i = 0; i < n; ++i) A[(size_t) i] = feat (D, P.a + i, mD); for (int j = 0; j < n + 2 * W; ++j) Y[(size_t) j] = feat (L, P.a + dOff - W + j, mL);
        auto cost = [&] (int i, int b) { const auto& u = A[(size_t) i]; const auto& v = Y[(size_t) (i + b)]; float dot = 0; for (int k = 0; k < NB; ++k) dot += u[(size_t) k] * v[(size_t) k]; return (1 - dot) * 0.6f + 0.22f * std::abs (u[NB] - v[NB]) + 0.35f * std::abs (u[NB + 1] - v[NB + 1]) + 0.10f * std::abs (b - W) / (float) W; };
        // cammino migliore: passo 1:1, oppure uno piu' lungo o piu' corto pagando
        std::vector<float> c ((size_t) (n * B), 1e9f); std::vector<signed char> from ((size_t) (n * B), 0); auto I = [B] (int i, int b) { return (size_t) (i * B + b); };
        for (int b = 0; b < B; ++b) c[I (0, b)] = cost (0, b);
        for (int i = 1; i < n; ++i) for (int b = 0; b < B; ++b)
        {   // b fisso = stesso ritardo; b-1 -> b: la principale va avanti di due; b+1 -> b: la principale resta ferma
            float m = c[I (i - 1, b)]; signed char f = 0; if (b > 0 && c[I (i - 1, b - 1)] + 0.16f < m) { m = c[I (i - 1, b - 1)] + 0.16f; f = -1; } if (b + 1 < B && c[I (i - 1, b + 1)] + 0.16f < m) { m = c[I (i - 1, b + 1)] + 0.16f; f = 1; } c[I (i, b)] = m + cost (i, b); from[I (i, b)] = f;
        }
        int b = 0; for (int k = 1; k < B; ++k) if (c[I (n - 1, k)] < c[I (n - 1, b)]) b = k; const float avg = c[I (n - 1, b)] / n; std::vector<float> lc ((size_t) n + 1, 0); std::vector<int> d ((size_t) n); for (int i = n - 1; i >= 0; --i) { d[(size_t) i] = b - W; lc[(size_t) i] = cost (i, b); b += from[I (i, b)]; }
        int lead = 0; for (int i = 0; i < n; ++i) { const int f = P.a + i + dOff + d[(size_t) i]; lead += f >= 0 && f < L.n && (L.kind[(size_t) f] & K_VOICE); }
        const bool ok = avg < 0.47f && lead > n * 6 / 10; ph.ph[(size_t) pi].matched = ok; ph.ph[(size_t) pi].cost = avg; M.matched += ok;
        std::vector<int> on; for (int o : D.onsets) if (o >= P.a && o < P.b) on.push_back (o); on.push_back (P.b - 1);
        for (int o : on)
        {
            if (ok && o != P.a && o != P.b - 1) { float q = 0; int m = 0; for (int i = o - P.a - 24; i <= o - P.a + 24; ++i) if (i >= 0 && i < n) { q += lc[(size_t) i]; ++m; } if (q / m > 0.62f) continue; }   // una parola che la principale non dice: segue le vicine
            Knot K; K.phrase = pi; K.t = D.secOf (o); K.target = K.t; K.ok = ok; const bool end = o == P.b - 1;
            if (ok)
            {
                std::vector<int> s; for (int q = -3; q <= 4; ++q) { const int i = o - P.a + q; if (i >= 0 && i < n) s.push_back (d[(size_t) i]); } std::nth_element (s.begin(), s.begin() + (long) s.size() / 2, s.end()); double sh = s[s.size() / 2] * fs;
                // rifinitura a 1 ms sull'attacco: salita del volume contro salita del volume
                const int e0 = (int) std::lround ((K.t - D.start / D.sr) * 1000), l0 = (int) std::lround ((K.t + sh - L.start / L.sr) * 1000); const int R = 28, U0 = end ? -70 : -45, U1 = end ? 45 : 60; double bestC = -2; int bl = 0;
                for (int lag = -R; lag <= R; ++lag) { double sx = 0, sy = 0, xx = 0, yy = 0, xy = 0; int m = 0; for (int u = U0; u < U1; ++u) { const int p = e0 + u, q = l0 + u + lag; if (p < 1 || q < 1 || p >= (int) D.env.size() || q >= (int) L.env.size()) continue; const double x = juce::jmax (-14.0f, D.env[(size_t) p]), y = juce::jmax (-14.0f, L.env[(size_t) q]); sx += x; sy += y; xx += x * x; yy += y * y; xy += x * y; ++m; } if (m < 60) continue; const double r = (xy - sx * sy / m) / std::sqrt (juce::jmax (1e-6, (xx - sx * sx / m) * (yy - sy * sy / m))) - 0.0022 * std::abs (lag); if (r > bestC) { bestC = r; bl = lag; } }
                if (bestC > 0.6) sh += bl * 0.001; K.conf = (float) bestC; sh = juce::jlimit (-maxMs * 0.001, maxMs * 0.001, sh); K.target = K.t + sh; if (! end) before.push_back ((float) std::abs (sh) * 1000);
            }
            M.k.push_back (K);
        }
    }
    if (! before.empty()) { std::sort (before.begin(), before.end()); M.beforeMs = before[before.size() / 2]; }
    return M;
}

// ---------------------------------------------------------------- mappa del tempo e suono spostato
struct TimeMap
{   // punti (dove esce, da dove viene), secondi, crescenti in tutti e due
    std::vector<std::pair<double, double>> p;
    double src (double out) const { if (p.empty()) return out; auto it = std::upper_bound (p.begin(), p.end(), out, [] (double v, auto& q) { return v < q.first; }); if (it == p.begin()) return out - p.front().first + p.front().second; if (it == p.end()) return out - p.back().first + p.back().second; const auto a = *(it - 1), b = *it; return a.second + (b.second - a.second) * (out - a.first) / (b.first - a.first); }
    double out (double s) const { if (p.empty()) return s; auto it = std::upper_bound (p.begin(), p.end(), s, [] (double v, auto& q) { return v < q.second; }); if (it == p.begin()) return s - p.front().second + p.front().first; if (it == p.end()) return s - p.back().second + p.back().first; const auto a = *(it - 1), b = *it; return a.first + (b.first - a.first) * (s - a.second) / (b.second - a.second); }
    bool flat() const { for (auto& q : p) if (std::abs (q.first - q.second) > 0.0008) return false; return true; }
};
inline TimeMap makeMap (const Heard& D, const Match& M, float amt)
{
    TimeMap T; const size_t n = M.k.size(); if (n == 0) return T; std::vector<double> s (n), o (n);
    for (size_t i = 0; i < n; ++i) { s[i] = M.k[i].t; o[i] = s[i] + amt * (M.k[i].ok ? M.k[i].target - M.k[i].t : 0.0); }
    // dentro la frase una sillaba non si stringe sotto il 55 % ne' si allarga oltre il 185 %; fra le frasi basta non accavallarsi
    for (int it = 0; it < 60; ++it) { double worst = 0; for (size_t i = 1; i < n; ++i) { const bool same = M.k[i].phrase == M.k[i - 1].phrase; const double ds = s[i] - s[i - 1], lo = same ? ds * 0.55 : juce::jmin (ds, juce::jmax (0.012, ds * 0.12)), hi = same ? ds * 1.85 : 1e9, d = o[i] - o[i - 1]; const double e = d < lo ? lo - d : d > hi ? hi - d : 0.0; if (e != 0) { o[i] += e * 0.5; o[i - 1] -= e * 0.5; worst = juce::jmax (worst, std::abs (e)); } } if (worst < 1e-5) break; }
    auto add = [&T] (double out, double src) { if (! T.p.empty()) { if (out <= T.p.back().first + 1e-4 || src <= T.p.back().second + 1e-4) return; } T.p.push_back ({ out, src }); };
    for (size_t i = 0; i < n; ++i)
    {   // l'attacco resta com'e' (la consonante non si stira): si lavora sulla coda della sillaba
        const double next = i + 1 < n ? juce::jmin (s[i + 1] - s[i], o[i + 1] - o[i]) : 1.0, prev = i > 0 ? juce::jmin (s[i] - s[i - 1], o[i] - o[i - 1]) : 1.0; const bool end = i + 1 >= n || M.k[i + 1].phrase != M.k[i].phrase;
        const double pre = juce::jmin (0.012, prev * 0.2), post = end ? juce::jmin (0.05, next * 0.4) : juce::jmin (0.045, next * 0.35); add (o[i] - pre, s[i] - pre); add (o[i] + post, s[i] + post);
    }
    juce::ignoreUnused (D); return T;
}
struct Moved
{   // la doppia spostata, a pezzi come la traccia
    juce::int64 start = 0, len = 0; std::vector<std::unique_ptr<float[]>> c;   // due canali per pezzo
    std::vector<std::pair<double, double>> grains;                             // dove e' finito davvero ogni pezzetto (uscita, origine), secondi
    float get (juce::int64 p, int ch) const { p -= start; if (p < 0 || p >= len) return 0; const auto& k = c[(size_t) (p >> CB)]; return k ? k[(size_t) (ch * CS + (p & (CS - 1)))] : 0.0f; }
};
inline std::shared_ptr<Moved> move (const Take& t, const Heard& D, const TimeMap& T, const std::function<bool()>& stop)
{
    auto O = std::make_shared<Moved>(); const auto sp = t.span(); if (sp.isEmpty()) return O; const double sr = D.sr; const int hop = (int) std::round (sr * 0.014), win = hop * 2, sea = (int) std::round (sr * 0.009);
    O->start = juce::jmax ((juce::int64) 0, ((juce::int64) sp.getStart() - 1) << CB); O->len = (((juce::int64) sp.getEnd() + 1) << CB) - O->start; O->c.resize ((size_t) (O->len >> CB));
    std::vector<float> w ((size_t) win); for (int i = 0; i < win; ++i) w[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (i + 0.5f) / win);
    std::vector<float> ref ((size_t) win), cand ((size_t) (win + 2 * sea)), l ((size_t) win); double prev = -1e12; const juce::int64 end = O->start + O->len;
    for (juce::int64 o = O->start - hop; o < end; o += hop)
    {
        if (stop && (o / hop) % 512 == 0 && stop()) return nullptr;
        const juce::int64 mid = o + hop; const juce::int64 s = (juce::int64) std::llround (T.src (mid / sr) * sr) - hop; juce::int64 a = s;
        const juce::int64 cont = (juce::int64) prev + hop; const bool empty = ! t.at ((int) (juce::jmax ((juce::int64) 0, s) >> CB)) && ! t.at ((int) (juce::jmax ((juce::int64) 0, s + win) >> CB));
        if (prev < -1e11 || empty) a = s;
        else if (std::abs (cont - s) <= (juce::int64) (sr * 0.0012)) a = cont;   // gia' al posto giusto: si copia e basta
        else
        {
            t.readMid (cont, win, ref.data()); t.readMid (s - sea, win + 2 * sea, cand.data()); double er = 1e-9; for (int i = 0; i < win; i += 4) er += ref[(size_t) i] * ref[(size_t) i];
            auto score = [&] (int k, int st) { double xy = 0, yy = 1e-9; const float* c = cand.data() + k; for (int i = 0; i < win; i += st) { xy += ref[(size_t) i] * c[i]; yy += c[i] * c[i]; } return xy / std::sqrt (yy * er * 4.0 / st) - 0.12 * std::abs (k - sea) / sea; };
            if (er < 1e-7) a = s; else { int bk = sea; double bs = -9; for (int k = 0; k <= 2 * sea; k += 4) { const double v = score (k, 4); if (v > bs) { bs = v; bk = k; } } const int c0 = bk; bs = -9; for (int k = juce::jmax (0, c0 - 4); k <= juce::jmin (2 * sea, c0 + 4); ++k) { const double v = score (k, 2); if (v > bs) { bs = v; bk = k; } } a = s - sea + bk; }
        }
        prev = (double) a; if (empty) continue; O->grains.push_back ({ mid / sr, (a + hop) / sr });
        for (int ch = 0; ch < 2; ++ch) { t.read (a, win, ch, l.data()); for (int i = 0; i < win; ++i) { const juce::int64 q = o + i - O->start; if (q < 0 || q >= O->len || l[(size_t) i] == 0.0f) continue; auto& k = O->c[(size_t) (q >> CB)]; if (! k) { k.reset (new float[CS * 2]); std::fill (k.get(), k.get() + CS * 2, 0.0f); } k[(size_t) (ch * CS + (q & (CS - 1)))] += l[(size_t) i] * w[(size_t) i]; } }
    }
    return O;
}
// ---------------------------------------------------------------- volumi: silenzi, respiri, S, livello
struct GainSet { float gap = 1, breath = 1, level = 0, sib = 0; bool operator== (const GainSet& o) const { return gap == o.gap && breath == o.breath && level == o.level && sib == o.sib; } };
inline std::vector<float> gains (const Heard& D, const Heard* L, const TimeMap& T, const GainSet& G)
{   // un valore ogni 5 ms, nel tempo di uscita, a partire da D.start - 200 fotogrammi
    const int N = D.n + 400; std::vector<float> g ((size_t) N, 1.0f); if (D.n == 0) return g;
    const int pre = 4, post = 14; std::vector<char> near ((size_t) D.n, 0), br ((size_t) D.n, 0); for (int f = 0; f < D.n; ++f) if (D.kind[(size_t) f] & K_VOICE) for (int k = -pre; k <= post; ++k) if (f + k >= 0 && f + k < D.n) near[(size_t) (f + k)] = 1;
    for (int f = 0; f < D.n; ++f) if (D.kind[(size_t) f] == K_BREATH) for (int k = -4; k <= 8; ++k) if (f + k >= 0 && f + k < D.n && ! near[(size_t) (f + k)]) br[(size_t) (f + k)] = 1;
    const float gg = (1 - G.gap) * (1 - G.gap), gb = juce::jmax ((1 - G.breath) * (1 - G.breath), 0.0f); auto srcF = [&] (int i) { return (int) std::lround ((T.src ((D.start + (juce::int64) (i - 200) * D.hop) / D.sr) * D.sr - D.start) / D.hop); };
    std::vector<float> ld; if (L && L->n > 0 && G.level > 0.001f)
    {   // il volume della principale, mezzo secondo alla volta
        std::vector<float> a ((size_t) N, -100), b ((size_t) N, -100); for (int i = 0; i < N; ++i) { const int f = srcF (i); if (f >= 0 && f < D.n && (D.kind[(size_t) f] & K_VOICE)) a[(size_t) i] = D.lvl[(size_t) f]; const int q = (int) (((D.start + (juce::int64) (i - 200) * D.hop) - L->start) / D.hop); if (q >= 0 && q < L->n && (L->kind[(size_t) q] & K_VOICE)) b[(size_t) i] = L->lvl[(size_t) q]; }
        const int R = 45; std::vector<double> sa ((size_t) N + 1, 0), sb = sa, ca = sa; for (int i = 0; i < N; ++i) { const bool ok = a[(size_t) i] > -80 && b[(size_t) i] > -80; sa[(size_t) i + 1] = sa[(size_t) i] + (ok ? a[(size_t) i] : 0); sb[(size_t) i + 1] = sb[(size_t) i] + (ok ? b[(size_t) i] : 0); ca[(size_t) i + 1] = ca[(size_t) i] + ok; }
        const double mean = ca.back() > 0 ? (sb.back() - sa.back()) / ca.back() : 0; ld.assign ((size_t) N, 0); for (int i = 0; i < N; ++i) { const int u = juce::jmax (0, i - R), v = juce::jmin (N, i + R + 1); const double c = ca[(size_t) v] - ca[(size_t) u]; if (c > 12) ld[(size_t) i] = juce::jlimit (-6.0f, 6.0f, (float) ((sb[(size_t) v] - sb[(size_t) u] - sa[(size_t) v] + sa[(size_t) u]) / c - mean)); }
    }
    for (int i = 0; i < N; ++i)
    {
        const int f = srcF (i); float x = gg; if (f >= 0 && f < D.n) { if (near[(size_t) f]) x = 1; else if (br[(size_t) f]) x = juce::jmax (gg, gb);
            if (near[(size_t) f] && L && G.sib > 0 && (D.kind[(size_t) f] & K_S)) { const int q = (int) (((D.start + (juce::int64) (i - 200) * D.hop) - L->start) / D.hop); bool s = false; for (int k = -12; k <= 12; ++k) if (q + k >= 0 && q + k < L->n && (L->kind[(size_t) (q + k)] & K_S)) s = true; if (s) x *= juce::Decibels::decibelsToGain (-14.0f * G.sib); } }
        if (! ld.empty()) x *= juce::Decibels::decibelsToGain (ld[(size_t) i] * G.level); g[(size_t) i] = x;
    }
    std::vector<float> o (g); for (int i = 2; i < N - 2; ++i) o[(size_t) i] = 0.1f * g[(size_t) i - 2] + 0.2f * g[(size_t) i - 1] + 0.4f * g[(size_t) i] + 0.2f * g[(size_t) i + 1] + 0.1f * g[(size_t) i + 2]; return o;
}
inline float afterMs (const Match& M, const Moved* O, const TimeMap&)
{   // quanto resta fuori davvero, misurato sui pezzetti usciti
    std::vector<float> v; for (size_t i = 0; i < M.k.size(); ++i) { const auto& k = M.k[i]; if (! k.ok || (i + 1 < M.k.size() && M.k[i + 1].phrase != k.phrase) || i + 1 == M.k.size()) continue; double out = k.t; if (O && ! O->grains.empty()) { double bd = 1e9; for (auto it = std::lower_bound (O->grains.begin(), O->grains.end(), k.t - 0.6, [] (auto& a, double x) { return a.first < x; }); it != O->grains.end() && it->first < k.t + 0.6; ++it) { const double d = std::abs (it->second - k.t); if (d < bd) { bd = d; out = it->first + (k.t - it->second); } } } v.push_back ((float) std::abs (out - k.target) * 1000); } if (v.empty()) return 0; std::sort (v.begin(), v.end()); return v[v.size() / 2];
}
}
