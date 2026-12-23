#pragma once
// Operazioni sulla timeline del giro (celle accordo + durata). La lunghezza totale resta la stessa: se un accordo si accorcia o si
// anticipa, il vicino prende il tempo che resta. L'ultimo confine e' l'inizio del giro dopo: anticiparlo fa arrivare prima il primo accordo.
#include "PianoGen.h"

namespace pno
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
}
