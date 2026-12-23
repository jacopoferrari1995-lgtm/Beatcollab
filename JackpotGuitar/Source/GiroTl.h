#pragma once
// Operazioni sulla timeline del giro (celle accordo + durata). La lunghezza totale resta la stessa: se un accordo si accorcia o si
// anticipa, il vicino prende il tempo che resta. L'ultimo confine e' l'inizio del giro dopo: anticiparlo fa arrivare prima il primo accordo.
#include "GtrGen.h"
#include <map>

namespace gtr
{
using Cells = std::vector<PCell>;
constexpr double kMinCell = 0.25;
inline double cellsLen (const Cells& c) { double t = 0; for (auto& x : c) t += x.beats; return t; }
inline double cellStart (const Cells& c, int k) { double t = 0; for (int i = 0; i < k && i < (int) c.size(); ++i) t += c[(size_t) i].beats; return t; }
// sposta l'inizio della cella k di d battiti (negativo = arriva prima). k = c.size() vale come k = 0 (il giro che ricomincia)
inline Cells moveStart (Cells c, int k, double d)
{
    const int n = (int) c.size(); if (n == 0 || std::abs (d) < 1e-9) return c;
    if (k <= 0 || k >= n)
    {
        if (d >= 0) return c;
        d = juce::jmax (d, -(c.back().beats - kMinCell)); if (d > -1e-9) return c;
        c.back().beats += d; c.push_back ({ c.front().code, -d, c.front().strum }); return c;
    }
    auto& a = c[(size_t) k - 1]; auto& b = c[(size_t) k];
    d = juce::jlimit (-(a.beats - kMinCell), b.beats - kMinCell, d); a.beats += d; b.beats -= d; return c;
}
inline Cells setDuration (Cells c, int k, double beats, double maxLen)
{
    if (k < 0 || k >= (int) c.size()) return c;
    double diff = beats - c[(size_t) k].beats;
    if (diff < 0) return moveStart (c, k + 1, diff);
    while (diff > 1e-6 && k + 1 < (int) c.size())
    {
        auto& nx = c[(size_t) k + 1]; const double take = juce::jmin (diff, nx.beats); c[(size_t) k].beats += take; diff -= take;
        if (nx.beats - take < kMinCell - 1e-6) { c[(size_t) k].beats += nx.beats - take; c.erase (c.begin() + k + 1); } else nx.beats -= take;
    }
    if (diff > 1e-6) c[(size_t) k].beats += juce::jmax (0.0, juce::jmin (diff, maxLen - cellsLen (c)));
    return c;
}
inline Cells splitCell (Cells c, int k)
{
    if (k < 0 || k >= (int) c.size() || c[(size_t) k].beats < 2 * kMinCell || c.size() >= 64) return c;
    const double b = c[(size_t) k].beats, h = juce::jmax (kMinCell, std::round (b * 2.0) / 4.0); auto x = c[(size_t) k];
    c[(size_t) k].beats = h; x.beats = b - h; c.insert (c.begin() + k + 1, x); return c;
}
inline Cells mergeCell (Cells c, int k) { if (k >= 0 && k + 1 < (int) c.size()) { c[(size_t) k].beats += c[(size_t) k + 1].beats; c.erase (c.begin() + k + 1); } return c; }
inline Cells removeCell (Cells c, int k)
{
    if (c.size() < 2 || k < 0 || k >= (int) c.size()) return c;
    const double b = c[(size_t) k].beats; c.erase (c.begin() + k); c[(size_t) juce::jmax (0, k - 1)].beats += b; return c;
}
// il giro scritto per esteso su tutto il clip: ogni ripetizione diventa indipendente
inline Cells expandCells (const Cells& c, double len)
{
    Cells o; double t = 0; if (c.empty()) return o;
    for (int i = 0; t < len - 1e-6 && o.size() < 64; ++i) { auto x = c[(size_t) (i % (int) c.size())]; x.beats = juce::jmin (x.beats, len - t); t += x.beats; o.push_back (x); }
    return o;
}
inline juce::String durName (double b)
{
    static const std::pair<double, const char*> n[] = { { 0.25, "1/16" }, { 0.5, "1/8" }, { 0.75, "3/16" }, { 1, "1/4" }, { 1.5, "3/8" }, { 2, "1/2" }, { 2.5, "5/8" }, { 3, "3/4" }, { 3.5, "7/8" }, { 4, "1" }, { 6, "1+1/2" }, { 8, "2" }, { 16, "4" } };
    for (auto& x : n) if (std::abs (x.first - b) < 0.01) return x.second;
    const int bars = (int) (b / 4.0), six = (int) std::lround (b * 4.0) - bars * 16;
    const int g = six % 8 == 0 ? 8 : six % 4 == 0 ? 4 : six % 2 == 0 ? 2 : 1; const juce::String f = six ? juce::String (six / g) + "/" + juce::String (16 / g) : juce::String();
    return bars > 0 ? juce::String (bars) + (six ? "+" + f : juce::String()) : f;
}

// RITMO ARMONICO: non sempre un accordo per battuta. Dal genere: accordi anticipati, lungo-corto, battuta di chiusura divisa con
// un accordo che porta al prossimo. Restituisce le celle; vuoto = durate uguali
inline std::vector<PCell> harmonicRhythm (const std::vector<int>& codes, int perBar, int genre, int key, int scale, juce::uint32 seed)
{
    Rng r (seed ^ 0x2468u); std::vector<PCell> c; const double u = perBar >= 2 ? 2.0 : perBar == 0 ? 8.0 : 4.0;
    for (int x : codes) c.push_back ({ x, u, 0 });
    const int n = (int) c.size(); if (n < 3 || u < 4.0 || r.p (0.35f)) return {};
    Settings gs; gs.key = key; gs.scale = scale; gs.genre = genre; gs.color = 0;
    // accordo di collegamento verso next: la sua dominante, il grado sotto o sopra; mai diminuito, mai uguale ai vicini
    auto conn = [&] (int cur, int next)
    {
        const int nd = codeDeg (next) % 10, cd = codeDeg (cur) % 10; const int cand[3] = { (nd + 4) % 7, (nd + 6) % 7, (nd + 1) % 7 }; const int st = r.p (0.55f) ? 0 : r.i (3);
        for (int k = 0; k < 3; ++k) { const int d = cand[(st + k) % 3]; if (d == nd || d == cd) continue; const auto ch = slotChord (gs, d); if (ch.fifth >= 0 && ((ch.fifth - ch.root) % 12 + 12) % 12 == 7) return withCol (d, codeCol (cur)); }
        return -1;
    };
    const bool synco = genre == RNB || genre == NEOSOUL || genre == GOSPEL || genre == AFRO || genre == AMAPIANO || genre == HOUSE || genre == GARAGE || genre == POP || genre == LATIN || genre == FUNK || genre == LOFI;
    const float x = r.f();
    if (synco && x < 0.45f) { for (int i = 0; i + 1 < n; i += 2) { c[(size_t) i].beats -= 0.5; c[(size_t) i + 1].beats += 0.5; } }   // il secondo accordo arriva un ottavo prima
    else if (x < 0.7f) { const int k = conn (codes.back(), codes.front()); if (k < 0) return {}; const double d = r.p (0.6f) ? 2.0 : 1.0; c.back().beats -= d; c.push_back ({ k, d, 0 }); }
    else if (x < 0.85f && n % 2 == 0) { for (int i = 0; i + 1 < n; i += 2) { c[(size_t) i].beats = u * 1.5; c[(size_t) i + 1].beats = u * 0.5; } }
    else { const int m = n / 2 - 1; const int k = conn (codes[(size_t) m], codes[(size_t) m + 1]); if (k < 0) return {}; c[(size_t) m].beats -= 1.0; c.insert (c.begin() + m + 1, PCell { k, 1.0, 0 }); }
    return c;
}

inline Cells parseTl (const juce::String& s)
{
    Cells c;
    for (auto& t : juce::StringArray::fromTokens (s, ";", "")) { const auto v = juce::StringArray::fromTokens (t, ":", ""); if (v.size() < 3 || c.size() >= 64) continue; c.push_back ({ juce::jlimit (0, 1299, v[0].getIntValue()), juce::jlimit (0.25, 64.0, v[1].getDoubleValue()), juce::jlimit (0, kStrums - 1, v[2].getIntValue()) }); }
    return c;
}
inline juce::String writeTl (const Cells& c) { juce::StringArray s; for (auto& x : c) s.add (juce::String (x.code) + ":" + juce::String (x.beats, 3) + ":" + juce::String (x.strum)); return s.joinIntoString (";"); }
inline std::map<int, int> parseMap (const juce::String& s) { std::map<int, int> m; for (auto& t : juce::StringArray::fromTokens (s, ",", "")) if (t.contains (":")) m[t.upToFirstOccurrenceOf (":", false, false).getIntValue()] = t.fromFirstOccurrenceOf (":", false, false).getIntValue(); return m; }
inline double unitOf (int perBarIdx) { static const double bl[3] = { 4.0, 2.0, 8.0 }; return bl[juce::jlimit (0, 2, perBarIdx)]; }
// giro a durate uguali, con gli eventuali accordi cambiati o spostati dei progetti vecchi (allora una cella per accordo su tutto il clip)
inline Cells cellsFrom (const std::vector<int>& prog, int perBarIdx, const juce::String& ov, const juce::String& off, double clip)
{
    Cells c; const double u = unitOf (perBarIdx);
    if (ov.isEmpty() && off.isEmpty()) { for (int x : prog) c.push_back ({ x, u, 0 }); return c; }
    auto mo = parseMap (ov), mf = parseMap (off); const int n = juce::jmax (1, (int) std::round (clip / u)); std::vector<double> st;
    for (int i = 0; i < n; ++i) st.push_back (i * u); st.push_back (clip);
    for (int i = 1; i < n; ++i) if (mf.count (i)) st[(size_t) i] = juce::jlimit (st[(size_t) i - 1] + 0.25, st[(size_t) i + 1] - 0.25, st[(size_t) i] + mf[i] * 0.25);
    for (int i = 0; i < n; ++i) c.push_back ({ mo.count (i) ? mo[i] : prog[(size_t) (i % (int) prog.size())], st[(size_t) i + 1] - st[(size_t) i], 0 });
    return c;
}
// il giro nello stato di un plugin (Guitar, Bass, Piano hanno gli stessi nomi)
template <class Pr> Cells giroOf (const Pr& p)
{
    auto c = parseTl (p.apvts.state.getProperty ("tl").toString()); if (! c.empty()) return c;
    return cellsFrom (p.prog(), p.vi ("perBar"), p.apvts.state.getProperty ("slotOv").toString(), p.apvts.state.getProperty ("slotOff").toString(), p.clipLen());
}
template <class Pr> void writeGiro (Pr& p, const Cells& c)
{
    if (c.empty()) return;
    const double u = unitOf (p.vi ("perBar")); bool plain = c.size() <= 8; for (auto& x : c) plain &= std::abs (x.beats - u) < 1e-6 && x.strum == ST_AUTO;
    juce::StringArray pr; for (auto& x : c) if (pr.size() < 8) pr.add (juce::String (x.code));
    auto& st = p.apvts.state;
    st.setProperty ("prog", pr.joinIntoString (","), &p.undo); st.setProperty ("slotOv", "", &p.undo); st.setProperty ("slotOff", "", &p.undo);
    st.setProperty ("tl", plain ? juce::String() : writeTl (c), &p.undo);
}
// le celle ripetute fino alla fine del clip: inizi, codici, strum
inline void layGiro (const Cells& tl, double len, std::vector<double>& bnd, std::vector<int>& codes, std::vector<int>& strum)
{
    bnd.clear(); codes.clear(); strum.clear(); if (tl.empty()) return;
    double t = 0; for (int i = 0; t < len - 0.05 && i < 512; ++i) { const auto& c = tl[(size_t) (i % (int) tl.size())]; bnd.push_back (t); codes.push_back (c.code); strum.push_back (juce::jlimit (0, kStrums - 1, c.strum)); t += juce::jmax (0.125, c.beats); }
    bnd.push_back (len);
}
}
