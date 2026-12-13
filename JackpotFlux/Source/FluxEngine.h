#pragma once
// JACKPOT FLUX: motore di interazione musicale. 8 corsie MIDI (cassa, rullante, hi-hat, perc, 808, melodia, contro, chop).
// Ogni battuta viene "suonata" dal pattern base trasformato da: 4 macro (DENSITY, ENERGY, MOVEMENT, SPACE),
// regole fra corsie (DIRADA, RISPONDE, SEGUE, ROLL SUL CAMBIO), variazioni con seme salvabile (VARIATE), solo dove autorizzi.
// Tutto deterministico: stesso seme + stesse macro = stesso risultato.
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <array>
#include <memory>
#include <cmath>
#include <algorithm>
#include "JpGroove.h"

namespace flux
{
constexpr int NL = 8, BARS = 4, BPB = 4;   // corsie, battute del pattern, battiti per battuta
enum Lane { KICK = 0, SNARE, HATS, PERC, BASS, MEL, COUNTER, CHOP };
inline const char* laneName (int l) { static const char* n[NL] = { "CASSA", "RULLANTE", "HI-HAT", "PERC", "808", "MELODIA", "CONTRO", "CHOP" }; return n[juce::jlimit (0, NL - 1, l)]; }
inline bool isDrum (int l) { return l <= PERC || l == CHOP; }
enum RuleType { DIRADA = 0, RISPONDE, SEGUE, ROLL, kRuleTypes };
inline const char* ruleName (int r) { static const char* n[kRuleTypes] = { "DIRADA", "RISPONDE", "SEGUE ENERGIA", "ROLL SUL CAMBIO" }; return n[juce::jlimit (0, kRuleTypes - 1, r)]; }
inline const char* ruleDesc (int r)
{
    static const char* n[kRuleTypes] = { "quando suona la sorgente, la destinazione si toglie di mezzo",
                                         "la destinazione suona solo negli spazi lasciati dalla sorgente (botta e risposta)",
                                         "la destinazione suona piu' forte dove la sorgente e' piu' fitta",
                                         "quando la sorgente cambia nota, la destinazione fa un roll" };
    return n[juce::jlimit (0, kRuleTypes - 1, r)];
}
constexpr int NSEC = 5;
inline const char* secName (int s) { static const char* n[NSEC] = { "INTRO", "STROFA", "HOOK", "BRIDGE", "OUTRO" }; return n[juce::jlimit (0, NSEC - 1, s)]; }

struct Note { float t, len; int note; int vel; };          // t e len in battiti dall'inizio del pattern (0..16)
struct Rule { int from = BASS, to = MEL, type = DIRADA; bool on = true; };
struct Snap
{
    std::array<std::vector<Note>, NL> lane;
    std::vector<Rule> rules;
    std::array<bool, NL> var {}, mute {};
    int key = 9; bool minor = true;
};
struct Macros { float density = 0.5f, energy = 0.5f, movement = 0.3f, space = 0.0f; };
struct Ev { int lane, note, vel; float t, len; };            // t in battiti dentro la battuta
struct BarEvents { int n = 0; Ev ev[640]; void add (const Ev& e) { if (n < 640) ev[n++] = e; } };

// ------------------------------------------------------------------------------------------------ casualita' ripetibile
inline juce::uint32 hsh (juce::uint32 a, juce::uint32 b, juce::uint32 c = 0, juce::uint32 d = 0)
{ juce::uint32 h = 2166136261u; for (juce::uint32 x : { a, b, c, d }) { h ^= x + 0x9e3779b9u + (h << 6) + (h >> 2); h *= 16777619u; } return h; }
inline float rnd01 (juce::uint32 h) { return (float) (h & 0xffffff) / (float) 0x1000000; }

// ------------------------------------------------------------------------------------------------ scala
inline int scaleNote (int key, bool minor, int degree, int octave)
{
    static const int mn[7] = { 0, 2, 3, 5, 7, 8, 10 }, mj[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const int oct = (int) std::floor (degree / 7.0); const int d = degree - oct * 7;
    return 12 * (octave + 1 + oct) + key + (minor ? mn : mj)[d];
}

// ------------------------------------------------------------------------------------------------ starter
enum Starter { TRAP = 0, DRILL, BOOMBAP, EMPTY, kStarters };
inline const char* starterName (int s) { static const char* n[kStarters] = { "TRAP", "DRILL", "BOOM BAP", "VUOTO" }; return n[juce::jlimit (0, kStarters - 1, s)]; }
inline Snap makeStarter (int s, int key, bool minor)
{
    Snap S; S.key = key; S.minor = minor; for (auto& v : S.var) v = true; S.var[KICK] = false; S.var[SNARE] = false;
    if (s == EMPTY) return S;
    auto add = [&] (int l, float t, float len, int n, int v) { S.lane[(size_t) l].push_back ({ t, len, n, v }); };
    // progressione nella scala: minore i-VI-III-VII, maggiore I-V-vi-IV
    const int prog[4] = { 0, minor ? 5 : 4, minor ? 2 : 5, minor ? 6 : 3 };
    for (int bar = 0; bar < BARS; ++bar)
    {
        const float b0 = (float) bar * BPB; const int deg = prog[bar];
        if (s == TRAP)
        {
            static const int kicks[4][4] = { { 0, 6, 10, -1 }, { 0, 3, 10, 14 }, { 0, 6, 10, -1 }, { 0, 6, 8, 11 } };
            for (int k : kicks[bar]) if (k >= 0) add (KICK, b0 + k * 0.25f, 0.25f, 36, 110);
            add (SNARE, b0 + 2, 0.25f, 38, 112);
            for (int st = 0; st < 16; st += 2) add (HATS, b0 + st * 0.25f, 0.125f, 42, st % 4 == 0 ? 100 : 76);
            if (bar % 2) add (PERC, b0 + 3.5f, 0.25f, 39, 80);
            for (int k = 0; k < 4 && kicks[bar][k] >= 0; ++k)
            {
                const int nx = k + 1 < 4 && kicks[bar][k + 1] >= 0 ? kicks[bar][k + 1] : 16;
                add (BASS, b0 + kicks[bar][k] * 0.25f, (nx - kicks[bar][k]) * 0.25f - 0.05f, scaleNote (key, minor, deg, 1), 105);
            }
        }
        else if (s == DRILL)
        {
            static const float kicks[4][4] = { { 0, 2.75f, -1, -1 }, { 0.75f, 1.5f, 2.75f, -1 }, { 0, 2.75f, 3.5f, -1 }, { 0.75f, 1.5f, 3.25f, -1 } };
            for (float k : kicks[bar]) if (k >= 0) add (KICK, b0 + k, 0.25f, 36, 108);
            add (SNARE, b0 + 2, 0.25f, 38, 112); if (bar % 2) add (SNARE, b0 + 3.75f, 0.2f, 38, 70);
            // hi-hat a terzine con le pause tipiche
            for (int k = 0; k < 12; ++k) if (k % 6 != 4) add (HATS, b0 + k / 3.0f, 0.1f, 42, k % 3 == 0 ? 100 : 70);
            add (PERC, b0 + 1.25f, 0.25f, 75, 75);
            // 808 che scivola: note che si sovrappongono (glide)
            float last = -1; int ln = 0;
            for (float k : kicks[bar]) if (k >= 0)
            {
                const int n = scaleNote (key, minor, deg + (last >= 0 && ln % 2 ? 7 : 0), 1);
                add (BASS, b0 + k, 0.9f, n, 105); last = k; ++ln;
            }
        }
        else   // BOOM BAP
        {
            static const int kicks[4][3] = { { 0, 10, -1 }, { 0, 7, 10 }, { 0, 10, -1 }, { 0, 7, 9 } };
            for (int k : kicks[bar]) if (k >= 0) add (KICK, b0 + k * 0.25f, 0.25f, 36, 108);
            add (SNARE, b0 + 1, 0.25f, 38, 110); add (SNARE, b0 + 3, 0.25f, 38, 110);
            for (int st = 0; st < 16; st += 2) add (HATS, b0 + st * 0.25f + (st % 4 == 2 ? 0.06f : 0.0f), 0.125f, 42, st % 4 == 0 ? 95 : 70);
            add (PERC, b0 + 3.5f, 0.25f, 46, 70);
            for (int k = 0; k < 3 && kicks[bar][k] >= 0; ++k) add (BASS, b0 + kicks[bar][k] * 0.25f, 0.45f, scaleNote (key, minor, deg + (k == 2 ? 4 : 0), 1), 100);
        }
        // melodia: accordo arpeggiato sulla scala, contro-melodia lunga, chop
        const int tri[4] = { 0, 2, 4, 2 };
        for (int k = 0; k < 4; ++k) add (MEL, b0 + k, s == BOOMBAP ? 0.45f : 0.9f, scaleNote (key, minor, deg + tri[k], 4), k == 0 ? 100 : 84);
        if (s != BOOMBAP) add (MEL, b0 + 3.5f, 0.45f, scaleNote (key, minor, deg + 4, 4), 76);
        add (COUNTER, b0, 1.9f, scaleNote (key, minor, deg + 2, 5), 70); add (COUNTER, b0 + 2, 1.9f, scaleNote (key, minor, deg + (bar % 2 ? 1 : 4), 5), 66);
        if (bar % 2) add (CHOP, b0 + 3.25f, 0.25f, 60 + (bar == 3 ? 2 : 0), 90);
    }
    S.rules = { { BASS, MEL, DIRADA, false }, { SNARE, HATS, DIRADA, true }, { BASS, HATS, ROLL, true }, { COUNTER, CHOP, RISPONDE, true } };
    return S;
}

// ------------------------------------------------------------------------------------------------ dai groove e dai giri della banca comune
// Il groove (uno dei ~45 del Sampler) scrive cassa, rullante, hat e perc; il giro (progressione con accordi veri)
// scrive 808, melodia e contro. HALF TIME: cassa, rullante e perc a meta' tempo, hat come prima, accordi uno per battuta.
inline juce::String grooveName (int g) { const auto& S = jpg::dstyles(); return g < 0 || g >= (int) S.size() ? juce::String ("VUOTO") : juce::String (S[(size_t) g].name).toUpperCase(); }
inline juce::String giroName (int p) { const auto& B = jpg::progBank(); return p < 0 || p >= (int) B.size() ? juce::String ("AUTO") : juce::String (B[(size_t) p].name); }
// giro automatico per il groove: stesso genere (o la stessa batteria) e stesso modo, a caso col seme
inline int autoGiro (int g, bool minor, juce::uint32 seed)
{
    const auto& S = jpg::dstyles(); const auto& B = jpg::progBank(); if (g < 0 || g >= (int) S.size()) return -1;
    std::vector<int> c, any;
    for (int i = 0; i < (int) B.size(); ++i)
    {
        if (B[(size_t) i].minor != minor) continue; any.push_back (i);
        if (juce::String (B[(size_t) i].genre) == S[(size_t) g].bankGenre || (B[(size_t) i].drum != nullptr && juce::String (B[(size_t) i].drum) == S[(size_t) g].name)) c.push_back (i);
    }
    auto& v = c.empty() ? any : c; if (v.empty()) return -1;
    return v[(size_t) (seed % (juce::uint32) v.size())];
}
inline Snap makeFromGroove (int g, int giro, int key, bool minor, bool half, juce::uint32 seed)
{
    Snap S; S.key = key; S.minor = minor; for (auto& v : S.var) v = true; S.var[KICK] = false; S.var[SNARE] = false;
    const auto& DS = jpg::dstyles(); if (g < 0 || g >= (int) DS.size()) return S;
    const auto& D = DS[(size_t) g];
    juce::Random r ((juce::int64) seed * 7919 + 17);
    auto pick = [&r] (const std::vector<const char*>& v) -> const char* { return v.empty() ? "" : v[(size_t) r.nextInt ((int) v.size())]; };
    auto add = [&] (int l, float t, float len, int n, int vel) { if (t >= 0 && t < BARS * BPB) S.lane[(size_t) l].push_back ({ t, len, n, juce::jlimit (1, 127, vel + r.nextInt ({ -5, 6 })) }); };
    const float sw = D.swing > 50 ? (D.swing / 100.0f - 0.5f) * 0.5f : 0.0f;   // swing dei sedicesimi in battiti
    auto tOf = [&] (int bar, int st) { return bar * 4.0f + st * 0.25f + (st % 2 ? sw : 0.0f); };
    // giro
    const auto& PB = jpg::progBank(); int gi = giro >= 0 && giro < (int) PB.size() ? giro : autoGiro (g, minor, seed);
    std::vector<jpg::Chd> ch; if (gi >= 0) { ch = PB[(size_t) gi].ch; S.minor = PB[(size_t) gi].minor; } else ch = { { 0, minor ? 0 : 1 } };
    // ---- batteria
    const int dBars = half ? BARS / 2 : BARS;   // in half time si scrivono due battute e si allungano
    const char* kA = pick (D.kick); const char* kB = pick (D.kick); const char* bk = pick (D.back);
    const int snNote = D.backInst == 1 ? 39 : D.backInst == 2 ? 37 : 38;
    for (int b = 0; b < dBars; ++b)
    {
        const char* kr = (b % 2 == 0) ? kA : (r.nextFloat() < 0.5f ? kB : pick (D.kick));
        for (int st = 0; st < 16; ++st)
        {
            const char c = jpg::rowAt (kr, st); if (c != '.') add (KICK, tOf (b, st), 0.25f, 36, jpg::rowVel (c));
            const char s = jpg::rowAt (bk, st);
            if (s != '.') add (SNARE, tOf (b, st) + D.late / 96.0f, 0.25f, s == 'o' ? 38 : snNote, jpg::rowVel (s));
            else if (D.ghost > 0 && (st == 7 || st == 9 || st == 15) && r.nextFloat() < D.ghost * 0.35f) add (SNARE, tOf (b, st), 0.2f, 38, 40);
            const char pr = jpg::rowAt (pick (D.perc), st); if (pr != '.') add (PERC, tOf (b, st), 0.25f, 75, jpg::rowVel (pr) - 10);
        }
        // fine frase: piccolo fill di rullante
        if (b == dBars - 1 && r.nextFloat() < 0.6f) for (int st = 13; st < 16; ++st) if (r.nextFloat() < 0.6f) add (SNARE, tOf (b, st), 0.2f, 38, 60 + (st - 13) * 14);
    }
    if (half) for (int l : { KICK, SNARE, PERC }) for (auto& n : S.lane[(size_t) l]) { n.t *= 2; n.len *= 2; }
    // hat sempre a velocita' piena
    for (int b = 0; b < BARS; ++b)
    {
        if (D.hatMode == 2) { for (int k = 0; k < 12; ++k) if (k % 6 != 4 || r.nextFloat() < 0.3f) add (HATS, b * 4.0f + k / 3.0f, 0.1f, 42, k % 3 == 0 ? 100 : 70); }
        else if (D.hatMode == 1)
        {
            for (int st = 0; st < 16; st += 2) add (HATS, tOf (b, st), 0.12f, 42, st % 4 == 0 ? 100 : 78);
            if (r.nextFloat() < D.roll) { const float b0 = b * 4.0f + (1 + r.nextInt (3)) + (r.nextBool() ? 0.5f : 0.0f); const bool tr = r.nextBool(); for (int q = 0; q < (tr ? 3 : 4); ++q) add (HATS, b0 + q * (tr ? 1.0f / 6 : 0.125f), 0.08f, 42, 60 + q * 12); }
        }
        else { const char* hr = pick (D.hat); for (int st = 0; st < 16; ++st) { const char c = jpg::rowAt (hr, st); if (c != '.') add (HATS, tOf (b, st), 0.12f, 42, jpg::rowVel (c) - 8); } }
        const char* orow = pick (D.open); for (int st = 0; st < 16; ++st) if (jpg::rowAt (orow, st) != '.') add (PERC, tOf (b, st), 0.5f, 46, 80);
    }
    // sperimentali: fuori griglia e buchi
    if (D.drift > 0 || D.drop > 0)
        for (int l : { KICK, SNARE, HATS, PERC })
        {
            auto& v = S.lane[(size_t) l]; std::vector<Note> o;
            for (auto n : v) { const bool down = std::fmod (n.t, 4.0f) < 0.01f; if (! down && r.nextFloat() < D.drop) continue; if (! down) n.t = juce::jlimit (0.0f, 15.9f, n.t + (r.nextFloat() * 2 - 1) * D.drift / 96.0f); o.push_back (n); }
            v = o;
        }
    // ---- armonia: un accordo per battuta (giro da 2 accordi: due battute ciascuno se serve)
    auto chordAt = [&] (int bar) { return ch[(size_t) ((ch.size() == 2 ? bar / 2 : bar) % (int) ch.size())]; };
    auto rootNote = [&] (const jpg::Chd& c, int base) { int n = base + ((key + c.root) % 12); return n; };
    // 808: segue la cassa (o la sua riga), sulla fondamentale dell'accordo, a volte quinta o ottava
    {
        std::vector<Note> kk = S.lane[KICK];
        if (D.m808 == 2 && ! D.b808.empty() && ! half)
        {
            kk.clear(); const char* br = pick (D.b808);
            for (int b = 0; b < BARS; ++b) for (int st = 0; st < 16; ++st) if (jpg::rowAt (br, st) != '.') kk.push_back ({ tOf (b, st), 0.25f, 36, 100 });
        }
        std::sort (kk.begin(), kk.end(), [] (const Note& a, const Note& b2) { return a.t < b2.t; });
        for (size_t i = 0; i < kk.size(); ++i)
        {
            const int bar = (int) (kk[i].t / 4); const auto c = chordAt (bar); int n = rootNote (c, 24); if (n < 28) n += 12;
            const float nx = i + 1 < kk.size() ? kk[i + 1].t : (float) (BARS * BPB);
            const bool firstInBar = i == 0 || (int) (kk[i - 1].t / 4) != bar;
            if (! firstInBar && r.nextFloat() < 0.25f) { const auto& iv = jpg::qualIv (c.q); const bool dim5 = std::find (iv.begin(), iv.end(), 7) == iv.end(); n += r.nextBool() ? 12 : (dim5 ? 6 : 7); }
            const float len = D.hatMode == 2 ? juce::jmin (nx - kk[i].t + 0.08f, 2.0f) : juce::jmax (0.2f, nx - kk[i].t - 0.05f);
            S.lane[BASS].push_back ({ kk[i].t, len, n, 105 });
        }
    }
    // accordi: note dell'accordo nel registro medio, voicing vicino al precedente
    std::vector<std::vector<int>> voic;
    {
        std::vector<int> prev;
        for (int b = 0; b < BARS; ++b)
        {
            const auto c = chordAt (b); const auto& iv = jpg::qualIv (c.q); std::vector<int> v;
            for (int x : iv) { int n = 60 + ((key + c.root) % 12) + x; while (n > 74) n -= 12; v.push_back (n); }
            std::sort (v.begin(), v.end());
            if (! prev.empty())
            {   // inversione piu' vicina all'accordo prima
                int best = 0, bestD = 1 << 30;
                for (int sh = -12; sh <= 12; sh += 12) { int d = 0; for (size_t k = 0; k < v.size() && k < prev.size(); ++k) d += std::abs (v[k] + sh - prev[k]); if (d < bestD) { bestD = d; best = sh; } }
                for (auto& n : v) n += best;
            }
            voic.push_back (v); prev = v;
        }
    }
    // melodia: arpeggio o stab secondo il genere; contro: nota tenuta che si muove poco (la voce in alto)
    const juce::String gg (D.bankGenre);
    const bool stabs = gg == "Boom Bap" || gg == "Lo-fi" || gg == "R&B" || gg == "House" || gg == "UK Garage" || gg.startsWith ("Afro") || gg == "Amapiano";
    static const char* stabRows[] = { "X.....x...x.....", "X.......x..x....", "..x...x...x.....", "X..x......x....." };
    const char* sr = stabRows[r.nextInt (4)];
    int lastTop = -1;
    for (int b = 0; b < BARS; ++b)
    {
        const auto& v = voic[(size_t) b];
        if (stabs) { for (int st = 0; st < 16; ++st) { const char c = jpg::rowAt (sr, st); if (c != '.') for (int n : v) add (MEL, tOf (b, st), c == 'X' ? 0.9f : 0.45f, n, c == 'X' ? 92 : 78); } }
        else
        {
            const int stepN = half ? 4 : 8; const float stp = 4.0f / stepN;
            static const int pat[][8] = { { 0, 1, 2, 1, 0, 1, 2, 3 }, { 0, 2, 1, 2, 0, 2, 3, 2 }, { 2, 1, 0, 1, 2, 3, 2, 1 } };
            const int* pp = pat[(seed + (juce::uint32) b) % 3];
            for (int k = 0; k < stepN; ++k) add (MEL, b * 4.0f + k * stp, stp * 0.9f, v[(size_t) (pp[k] % (int) v.size())] + (k == stepN - 1 && r.nextFloat() < 0.3f ? 12 : 0), k == 0 ? 100 : 82);
        }
        // contro: la nota piu' alta dell'accordo (o la piu' vicina alla precedente), 2 battiti
        for (int h = 0; h < 2; ++h)
        {
            int best = v.back() + 12, bd = 99;
            for (int n0 : v) for (int o = 0; o <= 12; o += 12) { const int n = n0 + o; const int d = lastTop < 0 ? std::abs (n - 79) : std::abs (n - lastTop); if (d < bd) { bd = d; best = n; } }
            if (h == 1 && r.nextFloat() < 0.4f) { int alt = best; for (int n0 : v) for (int o = 0; o <= 12; o += 12) if (n0 + o != best && std::abs (n0 + o - best) <= 4) alt = n0 + o; best = alt; }
            add (COUNTER, b * 4.0f + h * 2.0f, 1.9f, best, 70 - h * 4); lastTop = best;
        }
        if (b % 2) add (CHOP, b * 4.0f + 3.25f, 0.25f, v[0] + 12, 88);
    }
    S.rules = { { BASS, MEL, DIRADA, false }, { SNARE, HATS, DIRADA, true }, { BASS, HATS, ROLL, false }, { COUNTER, CHOP, RISPONDE, true } };
    return S;
}

// ------------------------------------------------------------------------------------------------ una battuta suonata
inline float metricWeight (float tInBar)
{
    const float s = tInBar * 4; const bool on16 = std::abs (s - std::round (s)) < 0.05f; const int st = (int) std::round (s) % 16;
    if (! on16) return 0.25f; if (st == 0) return 1.0f; if (st % 4 == 0) return 0.85f; if (st % 2 == 0) return 0.6f; return 0.4f;
}
inline void renderBar (const Snap& S, const Macros& M, juce::uint32 seed, int absBar, BarEvents& out)
{
    out.n = 0;
    const int pb = ((absBar % BARS) + BARS) % BARS, phrase = ((absBar % 8) + 8) % 8; const float b0 = (float) pb * BPB;
    const bool phraseEnd = phrase == 7, barOdd = phrase % 2 == 1;
    BarEvents tmp; tmp.n = 0;
    static const float laneImp[NL] = { 0.35f, 0.4f, 0.0f, 0.0f, 0.3f, 0.15f, 0.0f, 0.0f };
    for (int l = 0; l < NL; ++l)
    {
        if (S.mute[(size_t) l]) continue;
        const bool canVar = S.var[(size_t) l];
        // SPACE: le corsie si tolgono in ordine
        const float sp = M.space;
        if ((l == PERC && sp > 0.2f) || (l == COUNTER && sp > 0.35f) || (l == CHOP && sp > 0.6f) || (l == HATS && sp > 0.5f && barOdd) || (l == HATS && sp > 0.8f)) continue;
        const auto& notes = S.lane[(size_t) l];
        for (size_t i = 0; i < notes.size(); ++i)
        {
            const auto& n = notes[i]; if (n.t < b0 - 1e-4f || n.t >= b0 + BPB - 1e-4f) continue;
            Ev e { l, n.note, n.vel, n.t - b0, n.len };
            const float imp = juce::jlimit (0.0f, 1.0f, metricWeight (e.t) * 0.7f + n.vel / 127.0f * 0.3f + laneImp[l]);
            // DENSITY sotto il centro: toglie le note meno importanti
            if (M.density < 0.5f) { const float keep = 1.0f - (0.5f - M.density) * 2.0f * (1.0f - imp) * 1.6f; if (rnd01 (hsh (seed, (juce::uint32) l, (juce::uint32) phrase, (juce::uint32) i)) > keep) continue; }
            if (sp > 0.7f && l == MEL && metricWeight (e.t) < 0.8f) continue;
            if (sp > 0.85f && l == KICK && metricWeight (e.t) < 0.8f) continue;
            // MOVEMENT: spostamenti, ottave
            if (canVar && M.movement > 0)
            {
                const float r = rnd01 (hsh (seed, 100u + (juce::uint32) l, (juce::uint32) phrase, (juce::uint32) i));
                if (l == KICK && metricWeight (e.t) < 0.8f && r < M.movement * 0.35f) e.t = juce::jlimit (0.0f, 3.75f, e.t + (r < M.movement * 0.17f ? -0.25f : 0.25f));
                if ((l == MEL || l == COUNTER) && r < M.movement * 0.25f) e.note += (r < M.movement * 0.12f ? 12 : -12);
                if (l == BASS && r < M.movement * 0.2f && M.energy > 0.6f) e.note += 12;
            }
            // ENERGY: dinamica e accenti
            const float acc = metricWeight (e.t) >= 0.85f ? 1.1f : 0.95f;
            e.vel = juce::jlimit (1, 127, (int) std::round (n.vel * (0.55f + 0.9f * M.energy) * acc));
            tmp.add (e);
        }
        // DENSITY sopra il centro: aggiunte (ghost, hi-hat sui sedicesimi, ripetizioni)
        if (M.density > 0.5f && canVar)
        {
            const float d = (M.density - 0.5f) * 2.0f;
            for (int st = 0; st < 16; ++st)
            {
                const float t = st * 0.25f; const float r = rnd01 (hsh (seed, 200u + (juce::uint32) l, (juce::uint32) phrase, (juce::uint32) st));
                bool occupied = false; for (int k = 0; k < tmp.n; ++k) if (tmp.ev[k].lane == l && std::abs (tmp.ev[k].t - t) < 0.12f) occupied = true;
                if (occupied) continue;
                if (l == HATS && st % 2 == 1 && r < d * 0.8f) tmp.add ({ HATS, 42, juce::jlimit (1, 127, (int) (60 * (0.6f + 0.6f * M.energy))), t, 0.1f });
                else if (l == KICK && st % 4 != 0 && r < d * 0.10f) tmp.add ({ KICK, 36, 70, t, 0.2f });
                else if (l == PERC && st % 2 == 0 && r < d * 0.25f) tmp.add ({ PERC, 39, 65, t, 0.2f });
            }
        }
        // MOVEMENT: roll di hi-hat in un battito a caso, fill a fine frase
        if (l == HATS && canVar && sp <= 0.8f)
        {
            const float r = rnd01 (hsh (seed, 300u, (juce::uint32) phrase));
            if (r < M.movement * 0.7f || (phraseEnd && M.movement > 0.15f))
            {
                const float beat = phraseEnd ? 3.0f : (float) (hsh (seed, 301u, (juce::uint32) phrase) % 4);
                const bool trip = rnd01 (hsh (seed, 302u, (juce::uint32) phrase)) < 0.5f; const float step = trip ? 1.0f / 6.0f : (M.energy > 0.7f ? 0.125f : 0.25f);
                int k = 0; for (int q = 0; q < tmp.n; ++q) if (! (tmp.ev[q].lane == HATS && tmp.ev[q].t >= beat - 1e-3f && tmp.ev[q].t < beat + 1)) tmp.ev[k++] = tmp.ev[q]; tmp.n = k;
                for (float t = beat; t < beat + 1 - 1e-3f; t += step) tmp.add ({ HATS, 42, juce::jlimit (1, 127, (int) (55 + 50 * (t - beat) * M.energy + 30 * M.energy)), t, step * 0.8f });
            }
        }
        if (l == PERC && canVar && phraseEnd && M.movement > 0.3f && sp <= 0.2f) for (float t = 3.0f; t < 4; t += 0.25f) tmp.add ({ PERC, 39, 70 + (int) ((t - 3) * 40), t, 0.2f });
    }
    // regole fra corsie
    for (const auto& R : S.rules)
    {
        if (! R.on || R.from == R.to) continue;
        auto src = [&] (float t, float before, float after) { for (int k = 0; k < tmp.n; ++k) if (tmp.ev[k].lane == R.from && tmp.ev[k].t >= t - before && tmp.ev[k].t <= t + after) return true; return false; };
        int k = 0;
        for (int q = 0; q < tmp.n; ++q)
        {
            Ev e = tmp.ev[q]; bool keep = true;
            if (e.lane == R.to)
            {
                if (R.type == DIRADA && src (e.t, 0.12f, 0.12f)) keep = false;
                if (R.type == RISPONDE && src (e.t, 0.5f, 0.1f)) keep = false;
                if (R.type == SEGUE)
                {
                    int c = 0; for (int z = 0; z < tmp.n; ++z) if (tmp.ev[z].lane == R.from && std::floor (tmp.ev[z].t) == std::floor (e.t)) ++c;
                    e.vel = juce::jlimit (1, 127, (int) (e.vel * (0.6f + 0.15f * juce::jmin (c, 4))));
                }
            }
            if (keep) tmp.ev[k++] = e;
        }
        tmp.n = k;
        if (R.type == ROLL)
        {
            int prev = -1; const int cnt = tmp.n;
            for (int q = 0; q < cnt; ++q) if (tmp.ev[q].lane == R.from)
            {
                if (prev >= 0 && tmp.ev[q].note != prev) { const float t0 = tmp.ev[q].t; for (int z = 0; z < 4; ++z) tmp.add ({ R.to, R.to == HATS ? 42 : 39, 60 + z * 12, t0 + z * 0.125f, 0.1f }); }
                prev = tmp.ev[q].note;
            }
        }
    }
    // SPACE alto: pausa sull'ultimo battito della frase (tutto si ferma tranne l'808)
    for (int q = 0; q < tmp.n; ++q)
    {
        const auto& e = tmp.ev[q];
        if (M.space > 0.4f && phraseEnd && e.t >= 3.0f && e.lane != BASS) continue;
        if (e.t < 0 || e.t >= BPB) continue;
        out.add (e);
    }
}
}
