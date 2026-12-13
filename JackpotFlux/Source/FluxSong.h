#pragma once
// FLUX: il brano. Una sequenza di sezioni (intro, strofa, pre-hook, hook...) ciascuna con le sue battute.
// Ogni sezione ha le sue macro e le sue corsie accese, ricavate dall'arrangiamento del genere; fra una sezione e l'altra
// Flux fa il passaggio da solo: fill di rullante, salita prima dell'hook (con lo stop), arrivo pieno sull'uno.
#include "FluxEngine.h"

namespace flux
{
struct SongPart { int sec = S_STROFA, bars = 8; };
using Song = std::vector<SongPart>;
struct SongForm { const char* name; std::vector<SongPart> parts; };
inline const std::vector<SongForm>& songForms()
{
    static const std::vector<SongForm> F = {
        { "CLASSICA",   { { S_INTRO, 4 }, { S_STROFA, 8 }, { S_PRE, 4 }, { S_HOOK, 8 }, { S_STROFA, 8 }, { S_PRE, 4 }, { S_HOOK, 8 }, { S_BRIDGE, 8 }, { S_HOOK, 8 }, { S_OUTRO, 4 } } },
        { "HOOK PRIMA", { { S_INTRO, 4 }, { S_HOOK, 8 }, { S_STROFA, 8 }, { S_HOOK, 8 }, { S_STROFA, 8 }, { S_HOOK, 8 }, { S_OUTRO, 4 } } },
        { "CORTA",      { { S_INTRO, 4 }, { S_STROFA, 8 }, { S_HOOK, 8 }, { S_STROFA, 8 }, { S_HOOK, 8 }, { S_OUTRO, 4 } } },
        { "CON BREAK",  { { S_INTRO, 8 }, { S_STROFA, 8 }, { S_PRE, 4 }, { S_HOOK, 8 }, { S_BREAK, 4 }, { S_STROFA, 8 }, { S_PRE, 4 }, { S_HOOK, 8 }, { S_OUTRO, 8 } } },
        { "STROFA LUNGA", { { S_INTRO, 4 }, { S_STROFA, 16 }, { S_HOOK, 8 }, { S_STROFA, 16 }, { S_HOOK, 8 }, { S_BRIDGE, 8 }, { S_HOOK, 8 }, { S_OUTRO, 4 } } },
        { "BEAT TAPE",  { { S_INTRO, 4 }, { S_STROFA, 16 }, { S_BREAK, 4 }, { S_STROFA, 16 }, { S_OUTRO, 4 } } },
    };
    return F;
}
inline int songBars (const Song& s) { int n = 0; for (auto& p : s) n += juce::jmax (1, p.bars); return n; }
// dove sta una battuta del brano: parte, battuta dentro la parte (il brano si ripete)
inline void songAt (const Song& s, int absBar, int& part, int& inPart)
{
    part = 0; inPart = 0; if (s.empty()) return;
    const int tot = songBars (s); int b = ((absBar % tot) + tot) % tot;
    for (int i = 0; i < (int) s.size(); ++i) { const int n = juce::jmax (1, s[(size_t) i].bars); if (b < n) { part = i; inPart = b; return; } b -= n; }
}
inline int roleAt (const Song& s, int part, int inPart)
{
    if (s.empty()) return R_NORMAL;
    const auto& P = s[(size_t) part]; const int n = (int) s.size();
    const auto& next = s[(size_t) ((part + 1) % n)]; const auto& prev = s[(size_t) ((part - 1 + n) % n)];
    if (inPart == juce::jmax (1, P.bars) - 1 && n > 1)
    {
        if (next.sec == S_HOOK && P.sec != S_HOOK) return R_BUILD;
        if (next.sec != P.sec && next.sec != S_INTRO) return R_FILL;
    }
    if (inPart == 0 && P.sec == S_HOOK && prev.sec != S_HOOK) return R_DROP;
    return R_NORMAL;
}

// macro e corsie di ogni sezione, dall'arrangiamento del genere (base = corsie accese dal genere)
inline Macros secMacros (int s)
{
    switch (s)
    {
        case S_INTRO:  return { 0.40f, 0.35f, 0.20f, 0.20f };
        case S_STROFA: return { 0.50f, 0.50f, 0.30f, 0.10f };
        case S_PRE:    return { 0.55f, 0.65f, 0.40f, 0.15f };
        case S_HOOK:   return { 0.70f, 0.80f, 0.50f, 0.00f };
        case S_BRIDGE: return { 0.40f, 0.45f, 0.40f, 0.30f };
        case S_BREAK:  return { 0.35f, 0.40f, 0.20f, 0.45f };
        default:       return { 0.30f, 0.35f, 0.10f, 0.55f };
    }
}
inline std::array<bool, NL> secMute (int s, const std::array<bool, NL>& base, const Snap& S)
{
    std::array<bool, NL> m = base;   // true = muta
    auto off = [&m] (std::initializer_list<int> v) { for (int l : v) m[(size_t) l] = true; };
    auto on = [&m, &S] (std::initializer_list<int> v) { for (int l : v) if (! S.lane[(size_t) l].empty()) m[(size_t) l] = false; };
    switch (s)
    {
        case S_INTRO:  off ({ KICK, SNARE, PERC, BASS, COUNTER, CHOP }); if (S.fam != F_DANCE && S.fam != F_TRAP) off ({ HATS }); break;
        case S_STROFA: off ({ COUNTER, CHOP }); if (! base[MEL]) off ({ ARP }); break;
        case S_PRE:    off ({ PERC, CHOP }); on ({ ARP }); break;
        case S_HOOK:   on ({ COUNTER }); if (S.fam == F_TRAP || S.fam == F_AMB || S.fam == F_RNB) on ({ CHOP }); break;
        case S_BRIDGE: off ({ KICK, BASS, PERC, MEL }); on ({ PAD, COUNTER }); break;
        case S_BREAK:  off ({ KICK, SNARE, PERC, BASS, CHORDS, GUITAR }); on ({ PAD }); break;
        default:       off ({ KICK, SNARE, PERC, BASS, ARP, CHOP }); break;
    }
    if (S.chopLoop && ! base[CHOP]) m[CHOP] = false;   // il tuo sample suona in tutte le sezioni
    return m;
}
}
