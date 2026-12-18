#pragma once
// JACKPOT PIANO: generatore di parti di pianoforte sullo stesso giro di Guitar e Bass.
// Tutto parte dal VOICING: per ogni accordo si cercano le note delle due mani come le metterebbe un pianista
// (mano sinistra in basso: fondamentale, ottava, quinta o decima; mano destra in mezzo: rivolto piu' vicino all'accordo prima,
// nota alta che canta, niente intervalli stretti in basso). Otto stili di voicing (stretti, pop, aperti, neo soul, gospel,
// lo-fi, quarte, cluster). Da li' quattro modi:
//   ACCORDI   la destra sul ritmo (comping), la sinistra sulla fondamentale
//   ARPEGGIO  figura + ritmo sulle note del voicing (B basso, 1 nota alta, U ottava sopra)
//   DUE MANI  sinistra con il suo pattern (ottave, ballata, stride, alberti, walking...) e destra sul ritmo
//   MELODIA   una melodia cantabile in destra (motivo e risposta) con la sinistra sotto
// Sopra: pedale, roll (accordo arpeggiato veloce), abbellimenti (acciaccature, corse gospel), doppie (terze, seste, ottave
// sotto la melodia). La scala dichiarata si rispetta sempre; gli accordi presi in prestito solo con INTERSCAMBIO.
#include "GtrGen.h"
#include <map>
#include <set>

namespace pno
{
using namespace gtr;

enum PMode { P_ACCORDI, P_ARPEGGIO, P_DUEMANI, P_MELODIA, kPModes };
inline const char* pmodeName (int m) { static const char* n[kPModes] = { "ACCORDI", "ARPEGGIO", "DUE MANI", "MELODIA" }; return n[juce::jlimit (0, kPModes - 1, m)]; }

enum PVoice { PV_STRETTI, PV_POP, PV_APERTI, PV_NEOSOUL, PV_GOSPEL, PV_LOFI, PV_QUARTE, PV_CLUSTER, kPVoices };
inline const char* pvoiceName (int v) { static const char* n[kPVoices] = { "STRETTI", "POP", "APERTI", "NEO SOUL", "GOSPEL", "LO-FI", "QUARTE", "CLUSTER" }; return n[juce::jlimit (0, kPVoices - 1, v)]; }
inline const char* pvoiceNote (int v)
{
    static const char* n[kPVoices] = {
        "accordo stretto in destra, fondamentale in sinistra",
        "triade in destra, fondamentale e ottava in sinistra",
        "accordo largo: sinistra fondamentale e quinta (o decima), destra rivolto aperto",
        "destra senza fondamentale (terza, settima, nona), sinistra la fondamentale",
        "ottava in sinistra, destra piena con settima e nona e nota alta raddoppiata",
        "sinistra fondamentale e settima, destra nona, terza e quinta vicine, morbide",
        "accordi per quarte sovrapposte (sound moderno, aperto)",
        "grappolo con la nona, sinistra quinta vuota (cinematico)" };
    return n[juce::jlimit (0, kPVoices - 1, v)];
}

enum PLeft { LH_RADICE, LH_OTTAVE, LH_QUINTA, LH_BALLATA, LH_PULSANTE, LH_STRIDE, LH_SINCOPATO, LH_ALBERTI, LH_WALKING, LH_NIENTE, kPLeft };
inline const char* pleftName (int l) { static const char* n[kPLeft] = { "RADICE LUNGA", "OTTAVE", "RADICE E QUINTA", "BALLATA", "PULSANTE", "STRIDE", "SINCOPATO", "ALBERTI", "WALKING", "NIENTE" }; return n[juce::jlimit (0, kPLeft - 1, l)]; }
inline const char* pleftNote (int l)
{
    static const char* n[kPLeft] = { "la fondamentale tenuta per tutto l'accordo", "fondamentale e ottava insieme, ribattute sulle note lunghe",
        "fondamentale sull'uno, quinta sul tre", "ottavi che salgono e scendono: radice, quinta, ottava, decima",
        "ottavi ribattuti sulla fondamentale (pop, rock, house)", "basso sull'uno e sul tre, accordo sul due e sul quattro",
        "fondamentale sull'uno, sul due e mezzo e sul quattro", "basso, quinta, terza, quinta (classico)",
        "semiminime che camminano e arrivano per grado all'accordo dopo", "solo mano destra" };
    return n[juce::jlimit (0, kPLeft - 1, l)];
}

// ritmo degli accordi (comping): destra e sinistra separate. X accento, x colpo, - niente. 16 passi o 12 (terzine)
struct CRit { const char* name; const char* rh; const char* lh; float len; };
constexpr int kCRits = 19;
inline const CRit& critOf (int i)
{
    static const CRit R[kCRits] = {
        { "TENUTI",       "X---------------", "X---------------", 1.0f },
        { "MINIME",       "X-------X-------", "X-------X-------", 0.95f },
        { "BALLATA",      "X---x---X---x---", "X-------X-------", 0.9f },
        { "POP 3+3+2",    "X--x--x-X--x--x-", "X-------X-------", 0.7f },
        { "OTTAVI",       "X-x-x-x-X-x-x-x-", "X---x---X---x---", 0.55f },
        { "STAB R&B",     "X-----x--x----x-", "X---------x-----", 0.45f },
        { "NEO SOUL",     "X--x---x-x----x-", "X-------x-------", 0.6f },
        { "GOSPEL",       "X-xx-x-xX-x-xx-x", "X--x----X--x----", 0.5f },
        { "SPINTE",       "X-----x-------x-", "X-------------x-", 0.85f },
        { "HOUSE",        "X--x--x---x--x--", "X-------X-------", 0.35f },
        { "AMAPIANO",     "X---x--x-x--x---", "X-------x---x---", 0.4f },
        { "REGGAETON",    "---x--x----x--x-", "X-------X-------", 0.35f },
        { "TRAP SPARSO",  "X-------x--x----", "X---------------", 0.8f },
        { "LO-FI PIGRO",  "X-----x---x-----", "X-------------x-", 0.9f },
        { "SEDICESIMI",   "XxxxXxxxXxxxXxxx", "X-------X-------", 0.3f },
        { "TERZINE 6/8",  "XxxXxxXxxXxx",     "X-----X-----",     0.6f },
        { "CHARLESTON",   "X-----x---------", "X-------X-------", 0.5f },
        { "AFRO",         "X--x--x---x-x---", "X-------X-------", 0.4f },
        { "BOOM BAP",     "X------x--x-----", "X-------x-------", 0.55f } };
    return R[juce::jlimit (0, kCRits - 1, i)];
}
// ritmo della melodia
struct MRit { const char* name; const char* steps; };
constexpr int kMRits = 8;
inline const MRit& mritOf (int i)
{
    static const MRit R[kMRits] = {
        { "CANTABILE", "X---x-x-X---x---" }, { "SINCOPATA", "X--x--x---x-x---" }, { "RIBATTUTA", "X-x-x-x-X--x-x--" }, { "SPARSA", "X-------x--x----" },
        { "CORSA", "XxxxX-x-XxxxX---" }, { "LUNGA", "X-------X-------" }, { "R&B", "X--xx-x-X-x--x--" }, { "TERZINE", "X-xX-xX-xX--" } };
    return R[juce::jlimit (0, kMRits - 1, i)];
}
// i ritmi dipendono dal modo: accordi e due mani il comping, arpeggio i ritmi di Guitar, melodia i suoi
inline int ritCount (int mode) { return mode == P_ARPEGGIO ? kRits : mode == P_MELODIA ? kMRits : kCRits; }
inline juce::String ritName (int mode, int r)
{
    if (mode == P_ARPEGGIO) return ritOf (juce::jlimit (0, kRits - 1, r)).name;
    if (mode == P_MELODIA) return mritOf (juce::jlimit (0, kMRits - 1, r)).name;
    return critOf (juce::jlimit (0, kCRits - 1, r)).name;
}

// figura dell'arpeggio: 1 = la nota piu' alta del voicing, 2 la seconda dall'alto, 3, 4; B il basso (sinistra), A il basso alternato
// (la seconda nota della sinistra, o la quinta sopra il basso), U = la nota alta un'ottava sopra. Due cifre insieme = suonate insieme.
struct PFig { const char* name; const char* seq; };
constexpr int kPFigs = 16;
inline const PFig& pfigOf (int i)
{
    static const PFig F[kPFigs] = {
        { "SALITA", "B 3 2 1" }, { "DISCESA", "1 2 3 B" }, { "SU E GIU'", "B 3 2 1 2 3" }, { "ALBERTI", "B 1 2 1" },
        { "BALLATA", "B A 3 2 1 2 3 A" }, { "ONDA LUNGA", "B A 3 2 1 U 1 2" }, { "PEDALE ALTO", "B 1 3 1 2 1 3 1" }, { "CASCATA", "U 1 2 3 4 B" },
        { "R&B SPEZZATO", "B 23 1 23" }, { "TERZE", "B 13 2 13" }, { "OTTAVE ALTE", "B 1 U 1" }, { "CLASSICO", "B A 3 1 2 3" },
        { "SALTI", "B 1 3 2" }, { "OSTINATO", "B 3 1 3 2 3 1 3" }, { "LIBERA", "" }, { "GRIGLIA", "" } };
    return F[juce::jlimit (0, kPFigs - 1, i)];
}
constexpr int kPFigLibera = 14, kPFigGrid = 15;
inline bool pfigSpecial (int i) { return i == kPFigLibera || i == kPFigGrid; }
inline juce::String randomPianoFigure (juce::Random& r)
{
    static const char* v[7] = { "1", "2", "3", "4", "B", "A", "U" };
    const int n = 3 + r.nextInt (6); juce::StringArray t; t.add ("B"); juce::String prev = "B";
    for (int i = 1; i < n; ++i)
    {
        juce::String x; for (int g = 0; g < 20; ++g) { x = v[r.nextInt (7)]; if (x != prev && ! (x == "B" && i < 2)) break; }
        if (r.nextInt (7) == 0 && x.containsOnly ("1234")) x += juce::String (juce::jlimit (1, 4, x.getIntValue() + 1));
        t.add (x); prev = x;
    }
    return t.joinIntoString (" ");
}

// stili pronti per modo: voicing, ritmo, figura, sinistra, roll, pedale, abbellimenti, doppie
struct PStyle { const char* name; int voicing, rit, fig, lh; float roll, pedal, emb, dbl; };
inline const std::vector<PStyle>& pstyles (int mode)
{
    static const std::vector<PStyle> S[kPModes] = {
        {   { "TRAP MALINCONICO", PV_POP, 12, 0, LH_RADICE, 0.15f, 0.85f, 0.1f, 0 }, { "BALLATA POP", PV_POP, 2, 0, LH_RADICE, 0.1f, 0.75f, 0.15f, 0 },
            { "R&B STAB", PV_NEOSOUL, 5, 0, LH_RADICE, 0.05f, 0.25f, 0.3f, 0 }, { "NEO SOUL", PV_NEOSOUL, 6, 0, LH_RADICE, 0.2f, 0.5f, 0.4f, 0 },
            { "GOSPEL", PV_GOSPEL, 7, 0, LH_RADICE, 0.05f, 0.45f, 0.6f, 0 }, { "LO-FI", PV_LOFI, 13, 0, LH_RADICE, 0.45f, 0.75f, 0.2f, 0 },
            { "HOUSE", PV_STRETTI, 9, 0, LH_RADICE, 0.0f, 0.0f, 0.0f, 0 }, { "AMAPIANO", PV_NEOSOUL, 10, 0, LH_RADICE, 0.05f, 0.15f, 0.1f, 0 },
            { "REGGAETON", PV_POP, 11, 0, LH_RADICE, 0.0f, 0.1f, 0.0f, 0 }, { "CINEMATICO", PV_CLUSTER, 0, 0, LH_RADICE, 0.3f, 1.0f, 0.1f, 0 },
            { "BOOM BAP", PV_NEOSOUL, 18, 0, LH_RADICE, 0.15f, 0.4f, 0.25f, 0 }, { "AFRO", PV_POP, 17, 0, LH_RADICE, 0.05f, 0.2f, 0.1f, 0 },
            { "POP SPINTA", PV_POP, 3, 0, LH_RADICE, 0.05f, 0.5f, 0.1f, 0 }, { "TENUTI APERTI", PV_APERTI, 0, 0, LH_RADICE, 0.25f, 1.0f, 0.1f, 0 },
            { "QUARTE", PV_QUARTE, 16, 0, LH_RADICE, 0.1f, 0.4f, 0.2f, 0 }, { "SPINTE", PV_APERTI, 8, 0, LH_RADICE, 0.15f, 0.7f, 0.2f, 0 } },
        {   { "TRAP TRISTE", PV_POP, 8, 12, LH_RADICE, 0, 0.9f, 0.1f, 0 }, { "EMO", PV_APERTI, 1, 2, LH_RADICE, 0, 0.8f, 0.1f, 0 },
            { "BALLATA", PV_APERTI, 0, 4, LH_RADICE, 0, 1.0f, 0.1f, 0 }, { "ALBERTI", PV_STRETTI, 1, 3, LH_RADICE, 0, 0.5f, 0, 0 },
            { "R&B ROLL", PV_NEOSOUL, 5, 8, LH_RADICE, 0, 0.6f, 0.3f, 0 }, { "CASCATA", PV_CLUSTER, 1, 7, LH_RADICE, 0, 1.0f, 0.1f, 0 },
            { "6/8 CLASSICO", PV_APERTI, 4, 11, LH_RADICE, 0, 0.9f, 0.1f, 0 }, { "PEDALE ALTO", PV_POP, 1, 6, LH_RADICE, 0, 0.7f, 0, 0 },
            { "DRILL", PV_POP, 4, 13, LH_RADICE, 0, 0.6f, 0, 0 }, { "LO-FI", PV_LOFI, 9, 9, LH_RADICE, 0, 0.7f, 0.2f, 0 },
            { "OTTAVE ALTE", PV_POP, 8, 10, LH_RADICE, 0, 0.85f, 0.1f, 0 }, { "SU E GIU'", PV_STRETTI, 0, 2, LH_RADICE, 0, 0.7f, 0, 0 } },
        {   { "POP BALLATA", PV_POP, 2, 0, LH_BALLATA, 0.05f, 0.8f, 0.15f, 0 }, { "PIANO ROCK", PV_POP, 4, 0, LH_PULSANTE, 0, 0.3f, 0.05f, 0 },
            { "GOSPEL", PV_GOSPEL, 7, 0, LH_OTTAVE, 0.05f, 0.45f, 0.6f, 0 }, { "STRIDE", PV_STRETTI, 16, 0, LH_STRIDE, 0, 0.2f, 0.3f, 0 },
            { "R&B", PV_NEOSOUL, 5, 0, LH_RADICE, 0.1f, 0.4f, 0.35f, 0 }, { "LO-FI", PV_LOFI, 13, 0, LH_SINCOPATO, 0.4f, 0.7f, 0.2f, 0 },
            { "CINEMA", PV_CLUSTER, 0, 0, LH_OTTAVE, 0.3f, 1.0f, 0.1f, 0 }, { "TRAP", PV_POP, 12, 0, LH_RADICE, 0.15f, 0.85f, 0.1f, 0 },
            { "ALBERTI", PV_STRETTI, 1, 0, LH_ALBERTI, 0.05f, 0.5f, 0.05f, 0 }, { "WALKING JAZZ", PV_NEOSOUL, 16, 0, LH_WALKING, 0.05f, 0.2f, 0.3f, 0 },
            { "HOUSE", PV_STRETTI, 9, 0, LH_PULSANTE, 0, 0.0f, 0, 0 }, { "RADICE E QUINTA", PV_POP, 3, 0, LH_QUINTA, 0.05f, 0.6f, 0.1f, 0 } },
        {   { "CANTABILE", PV_POP, 0, 0, LH_RADICE, 0, 0.6f, 0.15f, 0.0f }, { "TRAP MELODIA", PV_POP, 2, 0, LH_RADICE, 0, 0.5f, 0.1f, 0.0f },
            { "R&B", PV_NEOSOUL, 6, 0, LH_RADICE, 0, 0.5f, 0.35f, 0.3f }, { "GOSPEL", PV_GOSPEL, 0, 0, LH_OTTAVE, 0, 0.5f, 0.45f, 0.6f },
            { "SPARSA", PV_POP, 3, 0, LH_NIENTE, 0, 0.7f, 0.1f, 0.0f }, { "CORSA", PV_POP, 4, 0, LH_BALLATA, 0, 0.6f, 0.15f, 0.0f },
            { "BALLATA", PV_APERTI, 5, 0, LH_BALLATA, 0, 0.9f, 0.1f, 0.5f }, { "TERZINE DRILL", PV_POP, 7, 0, LH_NIENTE, 0, 0.4f, 0.05f, 0.0f },
            { "SOLO MELODIA", PV_POP, 1, 0, LH_NIENTE, 0, 0.5f, 0.15f, 0.0f } } };
    return S[juce::jlimit (0, kPModes - 1, mode)];
}

struct PSettings
{
    int key = 9, scale = MINORE, genre = TRAP, mood = 0, mode = P_ACCORDI;
    int voicing = PV_POP, lh = LH_RADICE, rit = 12, fig = 0, rot = 0; juce::String figSeq { "B 3 2 1" };
    std::array<juce::uint16, 5> grid { 0x0000, 0x4444, 0x2222, 0x1010, 0x0101 };   // righe: U, 1, 2, 3, B; un bit per sedicesimo
    int bars = 4, perBar = 1; float color = -1; int octave = 0;
    float density = 0.5f, dyn = 0.6f, human = 0.3f, swing = 0.0f, space = 0.2f;
    float roll = 0.15f, pedal = 0.7f, emb = 0.2f, dbl = 0.0f, borrow = 0.0f, vary = 0.4f;
    std::vector<int> prog; juce::uint32 seed = 1; double bpm = 120;
    bool half = false;
    std::map<int, int> slotOv, slotOff;
};
// colore effettivo degli accordi: i voicing ricchi (neo soul, gospel, lo-fi) prendono le none quando il colore e' AUTO
inline float effColor (const PSettings& S)
{
    if (S.color >= 0) return S.color;
    switch (S.voicing) { case PV_NEOSOUL: case PV_GOSPEL: case PV_LOFI: return 2.0f; case PV_CLUSTER: return 6.0f; default: return -1.0f; }
}

struct PV { std::vector<int> lh, rh; int top() const { return rh.empty() ? (lh.empty() ? 60 : lh.back()) : rh.back(); } std::vector<int> all() const { auto a = lh; a.insert (a.end(), rh.begin(), rh.end()); std::sort (a.begin(), a.end()); return a; } };

struct PGen
{
    const PSettings& S; Part& P; Rng hr, mr; MoodK mk; float dens, space;
    double slotLen = 4; int nSlots = 4; int grpN = 0;
    std::vector<double> bnd; std::vector<std::array<bool, 12>> allow; std::array<bool, 12> inScale {};
    std::vector<PV> vo;
    int oct = 0, lhLo = 36, rhLo = 52, rhHi = 86, topT = 74;
    PGen (const PSettings& s, Part& p) : S (s), P (p), hr (s.seed ^ 0x51ed27u), mr (s.seed)
    {
        mk = moodK (S.mood == M_AUTO ? moodOfGenre (S.genre) : S.mood);
        dens = juce::jlimit (0.0f, 1.0f, S.density + mk.dens * 0.6f); space = juce::jlimit (0.0f, 1.0f, S.space + mk.space * 0.5f);
        oct = 12 * juce::jlimit (-1, 1, S.octave);
        lhLo = 36 + oct; rhLo = 52 + oct; rhHi = 86 + oct;
        topT = 74 + oct + juce::jlimit (-3, 3, mk.reg);
        if (S.voicing == PV_LOFI) topT -= 3;
        if (S.voicing == PV_GOSPEL) { rhLo += 6; topT += 2; }
        if (S.mode == P_DUEMANI) { rhLo += 3; topT += 2; }
    }
    int role (int b) const { if (P.bars == 1) return 0; if (P.bars == 2) return b == 0 ? 0 : 3; return b % 4; }
    bool lifted (int b) const { return P.bars >= 8 && (b / 4) % 2 == 1; }
    void setBounds (const std::map<int, int>& off)
    {
        bnd.assign ((size_t) nSlots + 1, 0.0);
        for (int i = 0; i <= nSlots; ++i) bnd[(size_t) i] = i < nSlots ? i * slotLen : P.len();
        for (int i = 1; i < nSlots; ++i) { const auto it = off.find (i); if (it != off.end()) bnd[(size_t) i] = juce::jlimit (bnd[(size_t) i - 1] + 0.25, (i + 1) * slotLen - 0.25, i * slotLen + it->second * 0.25); }
    }
    int slotAt (double t) const { int i = 0; while (i + 1 < nSlots && t + 1e-9 >= bnd[(size_t) i + 1]) ++i; return i; }
    double slotEnd (int i) const { return bnd[(size_t) juce::jlimit (0, nSlots, i + 1)]; }
    double sw (double t, double grid) const
    {
        if (S.swing <= 0.001f || std::abs (grid - 1.0 / 3.0) < 0.01) return t;
        const double fr = t - std::floor (t / (grid * 2)) * grid * 2;
        return std::abs (fr - grid) < 1e-6 ? t + S.swing * grid / 3.0 : t;
    }
    double hum() { return (double) hr.g() * S.human * 0.008; }
    bool ok (int slot, int m) const { return allow[(size_t) slot][(size_t) (((m % 12) + 12) % 12)]; }
    int scaleNeighbor (int slot, int m, int dir) const { int n = m; for (int k = 0; k < 12; ++k) { n += dir; if (ok (slot, n)) return n; } return m; }
    bool chordTone (int slot, int m) const { for (int t : P.chords[(size_t) slot].tones) if (t == ((m % 12) + 12) % 12) return true; return false; }
    static int importance (int k, int steps) { if (steps == 12) return k % 6 == 0 ? 4 : k % 3 == 0 ? 3 : 1; return k % 8 == 0 ? 4 : k % 4 == 0 ? 3 : k % 2 == 0 ? 2 : 1; }
    std::vector<int> rhythmMask (const char* pat, int steps, float d, juce::uint32 salt) const
    {
        std::vector<int> m ((size_t) steps, 0); int n0 = 0;
        for (int k = 0; k < steps; ++k) { m[(size_t) k] = pat[k] == 'X' ? 2 : pat[k] == 'x' ? 1 : 0; n0 += m[(size_t) k] > 0; }
        if (n0 == 0) return m;
        const float f = d < 0.5f ? 0.3f + 1.4f * d : 1.0f + 2.0f * (d - 0.5f);
        const int target = juce::jlimit (1, steps, (int) std::round ((float) n0 * f));
        Rng r (S.seed * 131u + salt); std::vector<std::pair<float, int>> rank;
        if (target < n0)
        {
            for (int k = 1; k < steps; ++k) if (m[(size_t) k] > 0) rank.push_back ({ (float) importance (k, steps) + (m[(size_t) k] == 2 ? 2.0f : 0.0f) + r.f() * 0.9f, k });
            std::sort (rank.begin(), rank.end());
            for (int q = 0; q < n0 - target && q < (int) rank.size(); ++q) m[(size_t) rank[(size_t) q].second] = 0;
        }
        else if (target > n0)
        {
            for (int k = 0; k < steps; ++k) if (m[(size_t) k] == 0) rank.push_back ({ -((float) importance (k, steps) + r.f() * 0.9f), k });
            std::sort (rank.begin(), rank.end());
            for (int q = 0; q < target - n0 && q < (int) rank.size(); ++q) m[(size_t) rank[(size_t) q].second] = 3;
        }
        return m;
    }
    void add (double t, double len, int note, float vel, int slot, int layer, int grp)
    {
        while (note < 21) note += 12; while (note > 108) note -= 12;
        Ev e; e.beat = juce::jmax (0.0, t); e.len = juce::jmax (0.02, len); e.note = note; e.vel = juce::jlimit (0.06f, 1.0f, vel); e.slot = slot; e.layer = layer; e.grp = grp;
        P.ev.push_back (e);
    }
    // accordo suonato: roll dal basso all'alto (la sinistra prima), nota alta un filo piu' forte (canta)
    void chordHit (double t, double len, const std::vector<int>& notes, float vel, int slot, int layer, float rollAmt)
    {
        if (notes.empty()) return;
        const int g = ++grpN; const double step = (double) rollAmt * 0.035;
        for (size_t k = 0; k < notes.size(); ++k)
        {
            const bool top = k + 1 == notes.size() && notes.size() > 1;
            const double dt = step * (double) k;
            add (t + dt, juce::jmax (0.04, len - dt), notes[k], vel * (top ? 1.06f : 0.97f) - (float) k * 0.004f + hr.g() * S.human * 0.02f, slot, layer, g);
        }
    }

    // ------------------------------------------------------------------------------------------- VOICING
    int rootNear (int pc, int lo, int target) const
    {
        // la fondamentale della sinistra resta fra lo-2 e lo+12 (sotto diventa fango), il piu' vicino possibile a quella prima
        int best = lo + ((pc - lo) % 12 + 12) % 12;
        for (int m = best - 12; m <= best + 12; m += 12) if (m >= lo - 2 && m <= lo + 12 && std::abs (m - target) < std::abs (best - target)) best = m;
        return best;
    }
    // le note della destra per lo stile: classi di altezza in ordine di importanza
    std::vector<int> rhPcs (const Chord& c) const
    {
        auto iv = [&c] (int t) { return ((t - c.root) % 12 + 12) % 12; };
        int third = -1, fifth = -1, sev = -1, nine = -1, six = -1, sus = -1, eleven = -1;
        for (int t : c.tones)
        {
            const int i = iv (t);
            if (i == 3 || i == 4) third = t; else if (i == 6 || i == 7 || i == 8) fifth = t; else if (i == 10 || i == 11) sev = t;
            else if (i == 2) { if (c.third < 0 && sus < 0) sus = t; else nine = t; } else if (i == 9) six = t; else if (i == 5) { if (c.third < 0) sus = t; else eleven = t; }
        }
        if (c.third < 0 && sus < 0) for (int t : c.tones) if (t != c.root && t != c.fifth) sus = t;
        const int th = third >= 0 ? third : sus;
        std::vector<int> v;
        auto push = [&v] (int x) { if (x >= 0 && std::find (v.begin(), v.end(), x) == v.end()) v.push_back (x); };
        switch (S.voicing)
        {
            case PV_POP:      push (c.root); push (th); push (fifth); if (c.tones.size() >= 4) push (sev >= 0 ? sev : six); break;
            case PV_APERTI:   push (th); push (sev >= 0 ? sev : c.root); push (fifth); push (nine); break;
            case PV_NEOSOUL:  push (th); push (sev); push (nine); push (eleven); push (fifth); push (six); if (v.size() < 3) push (c.root); break;
            case PV_GOSPEL:   push (th); push (sev); push (nine); push (fifth); push (six); push (eleven); if (v.size() < 3) push (c.root); break;
            case PV_LOFI:     push (nine); push (th); push (eleven); push (fifth); push (six); if (v.size() < 3) push (c.root); break;
            case PV_CLUSTER:  push (c.root); push (nine >= 0 ? nine : (sus >= 0 && sus != th ? sus : -1)); push (th); push (fifth); break;
            default:          push (c.root); push (th); push (fifth); push (sev >= 0 ? sev : six); push (nine); break;
        }
        v.erase (std::remove (v.begin(), v.end(), -1), v.end());
        const size_t maxN = S.voicing == PV_POP ? 4 : S.voicing == PV_LOFI ? 3 : 4;
        if (v.size() > maxN) v.resize (maxN);
        if (v.size() < 2) { v.clear(); for (int t : c.tones) push (t); }
        return v;
    }
    float voicingCost (const std::vector<int>& n, const std::vector<int>* prev, int rootPc) const
    {
        if (n.empty()) return 1e9f;
        float c = std::abs ((float) (n.back() - topT)) * 0.35f;
        if (prev != nullptr && ! prev->empty()) for (int x : n) { int d = 99; for (int y : *prev) d = juce::jmin (d, std::abs (x - y)); c += (float) juce::jmin (d, 7) * 0.3f; }
        for (size_t k = 1; k < n.size(); ++k)
        {
            const int iv = n[k] - n[k - 1];
            if (n[k - 1] < 55 && iv < 3) c += 4.0f;
            if (n[k - 1] < 50 && iv < 5) c += 3.0f;
            if (iv == 1) c += S.voicing == PV_CLUSTER ? 0.3f : S.voicing == PV_NEOSOUL || S.voicing == PV_GOSPEL || S.voicing == PV_LOFI ? 1.2f : 3.0f;
            if (iv > 9 && S.voicing != PV_APERTI) c += 1.0f;
        }
        if (n.back() % 12 == rootPc && S.voicing != PV_POP && S.voicing != PV_STRETTI) c += 0.8f;
        if (n.front() < rhLo - 4 || n.back() > rhHi) c += 6.0f;
        return c;
    }
    std::vector<int> bestRH (const std::vector<int>& pcs, const std::vector<int>* prev, int rootPc, bool spread)
    {
        std::vector<std::vector<int>> cand;
        const int m = (int) pcs.size();
        for (int rot = 0; rot < m; ++rot)
            for (int base = rhLo - 6; base <= rhHi; ++base)
            {
                if (((base % 12) + 12) % 12 != pcs[(size_t) rot]) continue;
                std::vector<int> v { base }; int cur = base;
                for (int k = 1; k < m; ++k) { const int pc = pcs[(size_t) ((rot + k) % m)]; int nx = cur + 1; while (((nx % 12) + 12) % 12 != pc) ++nx; v.push_back (nx); cur = nx; }
                if (v.back() > rhHi + 2) continue;
                cand.push_back (v);
                if (spread && v.size() >= 3) { auto d = v; d[d.size() - 2] -= 12; std::sort (d.begin(), d.end()); if (d.front() >= rhLo - 8) cand.push_back (d); }
            }
        std::vector<int> best; float bc = 1e9f;
        for (auto& v : cand) { const float c = voicingCost (v, prev, rootPc) + mr.f() * 0.7f; if (c < bc) { bc = c; best = v; } }
        return best;
    }
    std::vector<int> quartal (int slot, const std::vector<int>* prev)
    {
        const auto& c = P.chords[(size_t) slot];
        std::vector<int> starts { c.third >= 0 ? c.third : c.root, c.fifth >= 0 ? c.fifth : c.root, c.root };
        std::vector<int> best; float bc = 1e9f;
        for (int pc : starts)
            for (int base = rhLo - 4; base <= rhHi - 12; ++base)
            {
                if (((base % 12) + 12) % 12 != pc) continue;
                std::vector<int> v { base }; int cur = base;
                for (int k = 0; k < 3; ++k) { int nx = cur + 5; if (! ok (slot, nx)) nx = cur + 6; if (! ok (slot, nx)) nx = cur + 4; if (! ok (slot, nx)) break; v.push_back (nx); cur = nx; }
                if (v.size() < 3) continue;
                const float cc = voicingCost (v, prev, c.root) + mr.f() * 0.7f;
                if (cc < bc) { bc = cc; best = v; }
            }
        if (best.empty()) best = bestRH (rhPcs (c), prev, c.root, false);
        return best;
    }
    PV voicingFor (int slot, const PV* prev)
    {
        const auto& c = P.chords[(size_t) slot]; PV v;
        const int prevRoot = prev != nullptr && ! prev->lh.empty() ? prev->lh.front() : lhLo + 5;
        const int R = rootNear (c.root, lhLo, prevRoot);
        auto iv = [&c] (int t) { return ((t - c.root) % 12 + 12) % 12; };
        int third = -1, sev = -1, sevPc = -1; for (int t : c.tones) { const int i = iv (t); if (i == 3 || i == 4) third = i; if (i == 10 || i == 11) { sev = i; sevPc = t; } }
        const int fifthIv = c.fifth >= 0 ? iv (c.fifth) : 7;   // quinta vera dell'accordo (diminuita o aumentata se serve)
        const bool sevLeft = sev >= 0 && (S.voicing == PV_LOFI || (S.voicing == PV_NEOSOUL && dens > 0.4f));
        auto pcs = rhPcs (c);
        if (sevLeft && pcs.size() > 2) { pcs.erase (std::remove (pcs.begin(), pcs.end(), sevPc), pcs.end()); if (pcs.size() < 3 && c.fifth >= 0 && std::find (pcs.begin(), pcs.end(), c.fifth) == pcs.end()) pcs.push_back (c.fifth); }
        v.rh = S.voicing == PV_QUARTE ? quartal (slot, prev != nullptr ? &prev->rh : nullptr) : bestRH (pcs, prev != nullptr ? &prev->rh : nullptr, c.root, S.voicing == PV_APERTI);
        v.lh = { R };
        const int rb = v.rh.empty() ? 127 : v.rh.front();
        auto addLh = [&v, rb] (int n) { if (n < rb - 1 && std::find (v.lh.begin(), v.lh.end(), n) == v.lh.end()) v.lh.push_back (n); };
        switch (S.voicing)
        {
            case PV_POP: if (dens > 0.45f) addLh (R + 12); break;
            case PV_GOSPEL: addLh (R + 12); break;
            case PV_APERTI: if (third >= 0 && R + 12 + third < rb - 1) addLh (R + 12 + third); else if (c.fifth >= 0) addLh (R + fifthIv); break;
            case PV_LOFI: if (sev >= 0) addLh (R + sev); else if (third >= 0) addLh (R + 12 + third); break;
            case PV_NEOSOUL: if (sev >= 0 && dens > 0.4f) addLh (R + sev); break;
            case PV_CLUSTER: if (c.fifth >= 0) addLh (R + fifthIv); addLh (R + 12); break;
            default: break;
        }
        std::sort (v.lh.begin(), v.lh.end());
        if (S.voicing == PV_GOSPEL && v.rh.size() >= 3)
        {   // nota alta raddoppiata un'ottava sotto, dentro la destra
            const int d = v.rh.back() - 12;
            if (d > v.rh.front() && std::find (v.rh.begin(), v.rh.end(), d) == v.rh.end()) { v.rh.push_back (d); std::sort (v.rh.begin(), v.rh.end()); }
        }
        return v;
    }

    // ------------------------------------------------------------------------------------------- ACCORDI / DUE MANI (destra)
    void comping (bool withLh)
    {
        const auto& R = critOf (S.rit);
        const int steps = (int) std::strlen (R.rh); const double st = 4.0 / steps; const bool tripl = steps == 12;
        const auto base = rhythmMask (R.rh, steps, dens, 1), lift = rhythmMask (R.rh, steps, juce::jmin (1.0f, dens + 0.12f * mk.lift), 2);
        const int lsteps = (int) std::strlen (R.lh); const double lst = 4.0 / lsteps;
        const auto lmask = rhythmMask (R.lh, lsteps, 0.5f + (dens - 0.5f) * 0.4f, 3);
        const bool runStyle = S.voicing == PV_GOSPEL || S.voicing == PV_NEOSOUL || S.voicing == PV_POP || S.voicing == PV_APERTI;
        int lastSlot = -1;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (S.seed * 7919u + (juce::uint32) b * 104729u);
            const auto& m = lifted (b) && rl != 3 ? lift : base;
            double breath = 1e9; if (rl == 3 && space > 0.45f && br.p (space - 0.15f)) breath = space > 0.75f ? 2.0 : 3.0;
            const bool fill = rl == 3 && P.bars > 1 && runStyle && S.emb > 0.35f && space <= 0.45f && breath > 1e8 && br.p (S.emb * 0.8f);
            std::vector<std::pair<double, int>> on;
            for (int k = 0; k < steps; ++k) { const double pos = k * st; if (pos >= breath - 1e-6 || (fill && pos >= 3.0 - 1e-6)) break; if (m[(size_t) k]) on.push_back ({ pos, m[(size_t) k] }); }
            // l'accordo nuovo si suona sempre quando arriva (anche a meta' battuta)
            for (int i = 0; i < nSlots; ++i)
            {
                const double t0 = bnd[(size_t) i] - b * 4.0; if (t0 < -1e-6 || t0 >= 4.0 - 1e-6 || t0 >= breath - 1e-6 || (fill && t0 >= 3.0 - 1e-6)) continue;
                bool have = false; for (auto& o : on) if (std::abs (o.first - t0) < st * 0.6) have = true;
                if (! have) on.push_back ({ t0, 2 });
            }
            std::sort (on.begin(), on.end());
            for (size_t q = 0; q < on.size(); ++q)
            {
                const double pos = on[q].first; const int type = on[q].second;
                const double tb = b * 4.0 + pos, t = sw (tb, tripl ? 1.0 / 3.0 : 0.25) + hum();
                const int i = slotAt (tb + 1e-6);
                const double nextOn = q + 1 < on.size() ? b * 4.0 + on[q + 1].first : juce::jmin (b * 4.0 + 4.0, juce::jmin (b * 4.0 + breath, slotEnd (i)));
                const double gap = juce::jmax (0.1, juce::jmin (nextOn, slotEnd (i) + (fill ? 0.0 : 0.0)) - tb);
                const double len = juce::jmax (0.08, gap * (0.2 + 0.8 * R.len));
                const int imp = importance ((int) std::round (pos / st), steps);
                float v = 0.6f + (imp >= 4 ? 0.12f : imp == 3 ? 0.07f : imp == 2 ? 0.03f : 0.0f) * (0.4f + S.dyn);
                if (type == 2) v += 0.05f * S.dyn; if (type == 3) v *= 0.86f;
                const bool change = i != lastSlot; lastSlot = i;
                if (change) v += 0.03f;
                const auto& rh = vo[(size_t) i].rh;
                // acciaccatura sulla nota alta (dalla nota della scala sotto) quando arriva l'accordo
                if (change && S.emb > 0.01f && rh.size() >= 2 && br.p (S.emb * 0.45f))
                {
                    const int top = rh.back(); const int gnote = scaleNeighbor (i, top, -1);
                    if (gnote != top && top - gnote <= 2) add (t - 0.09, 0.08, gnote, v * 0.62f, i, 1, 0);
                }
                chordHit (t, len, rh, v, i, 1, S.roll);
            }
            if (fill)
            {   // corsa gospel sull'ultimo tempo: note della scala che scendono dalla nota alta e arrivano sull'accordo dopo
                const int i = slotAt (b * 4.0 + 3.0 + 1e-6); const int n = dens > 0.6f ? 6 : 4;
                int note = vo[(size_t) i].top() + (br.p (0.5f) ? 2 : 0); if (! ok (i, note)) note = scaleNeighbor (i, note, -1);
                const int g = ++grpN; juce::ignoreUnused (g);
                for (int q = 0; q < n; ++q)
                {
                    const double tb = b * 4.0 + 3.0 + q * (1.0 / n);
                    add (sw (tb, 0.25) + hum(), 1.0 / n * 0.9, note, 0.55f + 0.03f * (float) q + hr.g() * 0.02f, i, 1, 0);
                    note = scaleNeighbor (i, note, -1);
                }
            }
            if (! withLh) continue;
            // sinistra del modo ACCORDI: il voicing della sinistra sui colpi del suo ritmo e sui cambi d'accordo
            std::vector<double> lon;
            for (int k = 0; k < lsteps; ++k) if (lmask[(size_t) k] && k * lst < breath - 1e-6) lon.push_back (k * lst);
            for (int i = 0; i < nSlots; ++i) { const double t0 = bnd[(size_t) i] - b * 4.0; if (t0 >= -1e-6 && t0 < 4.0 - 1e-6 && t0 < breath) { bool h = false; for (double x : lon) if (std::abs (x - t0) < 0.2) h = true; if (! h) lon.push_back (t0); } }
            std::sort (lon.begin(), lon.end());
            if (breath < 1e8 && lon.empty()) lon.push_back (0);
            for (size_t q = 0; q < lon.size(); ++q)
            {
                const double tb = b * 4.0 + lon[q], t = sw (tb, 0.25) + hum() - 0.012;
                const int i = slotAt (tb + 1e-6);
                const double nx = q + 1 < lon.size() ? b * 4.0 + lon[q + 1] : b * 4.0 + 4.0;
                const double len = juce::jmax (0.15, juce::jmin (nx, slotEnd (i)) - tb) * (breath < 1e8 && q + 1 == lon.size() ? 1.0 : 0.96);
                const float v = 0.56f + (std::abs (lon[q]) < 1e-6 ? 0.06f : 0.0f) * (0.4f + S.dyn);
                chordHit (t, len, vo[(size_t) i].lh, v, i, 0, S.roll * 0.5f);
            }
        }
    }

    // ------------------------------------------------------------------------------------------- ARPEGGIO
    std::vector<int> tokNotes (int slot, const juce::String& tk) const
    {
        const auto all = vo[(size_t) slot].all(); std::vector<int> out; if (all.empty()) return out;
        const auto& lh = vo[(size_t) slot].lh;
        for (auto ch : tk)
        {
            if (ch == 'B') out.push_back (lh.empty() ? all.front() : lh.front());
            else if (ch == 'A') { if (lh.size() > 1) out.push_back (lh[1]); else { const int b = lh.empty() ? all.front() : lh.front(); out.push_back (ok (slot, b + 7) ? b + 7 : b + 12); } }
            else if (ch == 'U') out.push_back (all.back() + 12 <= 100 ? all.back() + 12 : all.back());
            else if (ch >= '1' && ch <= '6') { const auto& rh = vo[(size_t) slot].rh; const auto& src = rh.size() >= 2 ? rh : all; const int k = (int) (ch - '1'); out.push_back (src[(size_t) juce::jmax (0, (int) src.size() - 1 - juce::jmin (k, (int) src.size() - 1))]); }
        }
        std::sort (out.begin(), out.end()); out.erase (std::unique (out.begin(), out.end()), out.end());
        return out;
    }
    void arpeggio()
    {
        const bool useGrid = S.fig == kPFigGrid;
        const auto& R = ritOf (juce::jlimit (0, kRits - 1, S.rit));
        const int steps = useGrid ? 16 : (int) std::strlen (R.steps); const double st = 4.0 / steps; const bool tripl = steps == 12;
        auto fig = juce::StringArray::fromTokens (S.fig == kPFigLibera ? S.figSeq.toUpperCase() : juce::String (pfigOf (S.fig).seq), " ", "");
        for (auto& t : fig) t = t.retainCharacters ("BAU123456");
        fig.removeEmptyStrings(); if (fig.isEmpty()) fig.add ("1");
        std::vector<int> base, lift;
        if (useGrid) { base.assign (16, 0); for (int k = 0; k < 16; ++k) for (int rr = 0; rr < 5; ++rr) if (S.grid[(size_t) rr] & (1 << k)) base[(size_t) k] = k % 4 == 0 ? 2 : 1; lift = base; }
        else { base = rhythmMask (R.steps, steps, dens, 1); lift = rhythmMask (R.steps, steps, juce::jmin (1.0f, dens + 0.12f * mk.lift), 2); }
        auto gridTok = [&] (int k) { static const char* rc[5] = { "U", "1", "2", "3", "B" }; juce::String s; for (int rr = 0; rr < 5; ++rr) if (S.grid[(size_t) rr] & (1 << k)) s += rc[rr]; return s.isEmpty() ? juce::String ("1") : s; };
        int lastSlot = -1, fi = 0;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (S.seed * 7919u + (juce::uint32) b * 104729u);
            const auto& m = lifted (b) && rl != 3 ? lift : base;
            double breath = 1e9; if (rl == 3 && space > 0.45f && br.p (space - 0.15f)) breath = space > 0.75f ? 2.0 : 3.0;
            const bool reverseHalf = ! useGrid && rl == 1 && ! br.p (mk.repeat) && fig.size() > 2;
            std::vector<double> on;
            for (int k = 0; k < steps; ++k) { const double pos = k * st; if (pos >= breath - 1e-6) break; if (m[(size_t) k]) on.push_back (pos); }
            for (int i = 0; i < nSlots; ++i) { const double t0 = bnd[(size_t) i] - b * 4.0; if (t0 > 1e-6 && t0 < 4.0 - 1e-6 && t0 < breath) { bool h = false; for (double x : on) if (std::abs (x - t0) < st * 0.6) h = true; if (! h) on.push_back (t0); } }
            std::sort (on.begin(), on.end());
            for (size_t q = 0; q < on.size(); ++q)
            {
                const double pos = on[q], tb = b * 4.0 + pos, t = sw (tb, tripl ? 1.0 / 3.0 : 0.25) + hum();
                const int i = slotAt (tb + 1e-6);
                if (i != lastSlot) { fi = 0; lastSlot = i; }
                juce::String tk;
                if (useGrid) tk = gridTok ((int) std::round (pos / st));
                else { const int n = fig.size(); int idx = (fi + S.rot) % n; if (reverseHalf && pos >= 2.0) idx = n - 1 - idx; tk = fig[idx]; ++fi; }
                const auto notes = tokNotes (i, tk);
                const double nextOn = q + 1 < on.size() ? b * 4.0 + on[q + 1] : b * 4.0 + juce::jmin (4.0, breath);
                double len = juce::jmax (0.08, (nextOn - tb) * 0.95);
                if (breath < 1e8 && q + 1 == on.size()) len = juce::jmax (len, b * 4.0 + 4.0 - tb);
                const int imp = importance ((int) std::round (pos / st), steps);
                float v = 0.58f + (imp >= 4 ? 0.12f : imp == 3 ? 0.07f : imp == 2 ? 0.03f : 0.0f) * (0.4f + S.dyn);
                if (tk.contains ("B")) v += 0.03f; if (tk.contains ("1") || tk.contains ("U")) v += 0.03f;
                const int g = notes.size() > 1 ? ++grpN : 0;
                for (int n : notes) add (t, len, n, v + hr.g() * S.human * 0.03f, i, n < (vo[(size_t) i].rh.empty() ? 60 : vo[(size_t) i].rh.front()) ? 0 : 1, g);
            }
        }
    }

    // ------------------------------------------------------------------------------------------- SINISTRA (due mani, melodia)
    void leftHand()
    {
        if (S.lh == LH_NIENTE) return;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (S.seed * 6151u + (juce::uint32) b * 7883u);
            double breath = 1e9; if (rl == 3 && space > 0.5f && br.p (space - 0.2f)) breath = space > 0.8f ? 2.0 : 3.0;
            // segmenti della battuta con lo stesso accordo
            std::vector<std::pair<double, double>> seg; double a = b * 4.0;
            while (a < b * 4.0 + 4.0 - 1e-6) { const int i = slotAt (a + 1e-6); const double e = juce::jmin (b * 4.0 + 4.0, slotEnd (i)); seg.push_back ({ a, e }); a = e; }
            for (auto& sg : seg)
            {
                const double s0 = sg.first, s1 = juce::jmin (sg.second, b * 4.0 + breath); if (s1 - s0 < 0.2) continue;
                const int i = slotAt (s0 + 1e-6); const auto& c = P.chords[(size_t) i];
                const int R = vo[(size_t) i].lh.empty() ? rootNear (c.root, lhLo, lhLo + 5) : vo[(size_t) i].lh.front();
                auto ivUp = [&] (int pc) { return R + ((pc - R) % 12 + 12) % 12; };
                const int F = c.fifth >= 0 ? ivUp (c.fifth) : R + 7, T = c.third >= 0 ? ivUp (c.third) : (c.tones.size() > 1 ? ivUp (c.tones[1]) : R + 4);
                const double segLen = s1 - s0; const float v0 = 0.56f + 0.05f * S.dyn;
                auto note = [&] (double t, double len, int n, float v, bool grp = false) { add (sw (t, 0.25) + hum() - 0.01, len, n, v, i, 0, grp ? grpN : 0); };
                switch (S.lh)
                {
                    case LH_RADICE: note (s0, segLen * 0.98, R, v0 + 0.05f); break;
                    case LH_OTTAVE:
                    {
                        const double h = segLen >= 3.99 && dens > 0.55f ? 2.0 : segLen;
                        for (double t = s0; t < s1 - 0.1; t += h) { ++grpN; note (t, juce::jmin (h, s1 - t) * 0.97, R, v0 + (t == s0 ? 0.06f : 0.0f), true); note (t, juce::jmin (h, s1 - t) * 0.97, R + 12, v0 - 0.04f, true); }
                        break;
                    }
                    case LH_QUINTA: note (s0, juce::jmin (2.0, segLen) * 0.97, R, v0 + 0.05f); if (segLen >= 3.0) note (s0 + 2.0, (segLen - 2.0) * 0.97, F, v0 - 0.03f); break;
                    case LH_BALLATA:
                    {
                        const std::array<int, 6> seq { R, F, R + 12, T + 12, R + 12, F };
                        const int n = (int) std::round (segLen * 2.0);
                        for (int k = 0; k < n; ++k)
                        {
                            if (dens < 0.35f && k % 2 == 1) continue;
                            const int x = dens > 0.6f ? seq[(size_t) (k % 6)] : (k % 4 == 0 ? R : k % 4 == 2 ? R + 12 : F);
                            note (s0 + k * 0.5, 0.5 * 0.95, x, v0 + (k == 0 ? 0.07f : k % 2 == 0 ? 0.02f : -0.03f));
                        }
                        break;
                    }
                    case LH_PULSANTE:
                    {
                        const double stp = dens < 0.4f ? 1.0 : 0.5; const int n = (int) std::round (segLen / stp);
                        for (int k = 0; k < n; ++k) note (s0 + k * stp, stp * 0.55, R + (dens > 0.75f && k % 2 == 1 ? 12 : 0), v0 + (std::fmod (s0 + k * stp, 1.0) < 1e-6 ? 0.05f : -0.03f));
                        break;
                    }
                    case LH_STRIDE:
                    {
                        // chord in mezzo: le note dell'accordo tra Do3 e Sol3 (shell)
                        std::vector<int> mid; for (int t : c.tones) { int m = 50 + oct + ((t - (50 + oct)) % 12 + 12) % 12; if (t != c.root || c.tones.size() < 3) mid.push_back (m); }
                        std::sort (mid.begin(), mid.end()); if (mid.size() > 3) mid.resize (3);
                        for (double t = s0; t < s1 - 0.1; t += 1.0)
                        {
                            const int beat = (int) std::round (std::fmod (t, 4.0));
                            if (beat % 2 == 0) note (t, 0.5, beat == 0 ? (R - 12 >= 28 ? R - 12 : R) : F - 12 >= 28 ? F - 12 : R, v0 + 0.06f);
                            else { ++grpN; for (int x : mid) note (t, 0.45, x, v0 - 0.05f, true); }
                        }
                        break;
                    }
                    case LH_SINCOPATO:
                    {
                        static const double pos[3] = { 0.0, 1.5, 3.0 };
                        for (double p : pos) { const double t = b * 4.0 + p; if (t < s0 - 1e-6 || t >= s1 - 0.05) continue; note (t, juce::jmin (1.5, s1 - t) * 0.95, p == 3.0 && dens > 0.5f ? R + 12 : R, v0 + (p == 0 ? 0.06f : 0.0f)); }
                        if (s0 > b * 4.0 + 1e-6) note (s0, juce::jmin (1.5, segLen) * 0.95, R, v0 + 0.04f);
                        break;
                    }
                    case LH_ALBERTI:
                    {
                        const std::array<int, 4> seq { R, F, T, F }; const int n = (int) std::round (segLen * 2.0);
                        for (int k = 0; k < n; ++k) note (s0 + k * 0.5, 0.48, seq[(size_t) (k % 4)], v0 + (k == 0 ? 0.06f : k % 2 == 0 ? 0.0f : -0.05f));
                        break;
                    }
                    case LH_WALKING:
                    {
                        const int n = (int) std::round (segLen); const int ni = (i + 1) % nSlots;
                        const int nextR = vo[(size_t) ni].lh.empty() ? R : vo[(size_t) ni].lh.front();
                        int cur = R;
                        for (int k = 0; k < n; ++k)
                        {
                            int x;
                            if (k == 0) x = R;
                            else if (k == n - 1) x = scaleNeighbor (i, nextR, nextR >= cur ? -1 : 1);
                            else if (k % 2 == 1) x = br.p (0.5f) ? T : F;
                            else x = scaleNeighbor (i, cur, br.p (0.5f) ? 1 : -1);
                            while (x > lhLo + 16) x -= 12; while (x < lhLo - 6) x += 12;
                            note (s0 + k, 0.9, x, v0 + (k == 0 ? 0.06f : 0.0f)); cur = x;
                        }
                        break;
                    }
                    default: break;
                }
            }
        }
    }

    // ------------------------------------------------------------------------------------------- MELODIA
    void melody()
    {
        const auto& R = mritOf (juce::jlimit (0, kMRits - 1, S.rit));
        const int steps = (int) std::strlen (R.steps); const double st = 4.0 / steps; const bool tripl = steps == 12;
        const auto base = rhythmMask (R.steps, steps, dens, 1), lift = rhythmMask (R.steps, steps, juce::jmin (1.0f, dens + 0.12f * mk.lift), 2);
        const auto lf = leadFeel (S.genre);
        const int lo = 62 + oct + juce::jlimit (-3, 3, mk.reg), hi = lo + 19, centre = (lo + hi) / 2;
        auto pool = [&] (int slot, bool ct) { std::vector<int> v; for (int m = lo - 2; m <= hi + 2; ++m) if (ok (slot, m) && (! ct || chordTone (slot, m))) v.push_back (m); return v; };
        auto nearest = [] (const std::vector<int>& v, int m) { int b = v.empty() ? m : v.front(); for (int x : v) if (std::abs (x - m) < std::abs (b - m)) b = x; return b; };
        // motivo: posizioni e passi della scala rispetto alla prima nota, preso dalla prima battuta di ogni frase
        struct MN { double pos; int steps; };
        std::vector<MN> motif; int prev = -1; int dir = mk.contour == 1 ? -1 : 1;
        auto stepsFrom = [&] (int slot, int a, int b) { int k = 0; const int d = b > a ? 1 : -1; for (int n = a; n != b; n += d) if (ok (slot, n + d)) k += d; return k; };
        auto shift = [&] (int slot, int a, int k) { int n = a; for (int q = 0; q < std::abs (k); ++q) n = scaleNeighbor (slot, n, k > 0 ? 1 : -1); return n; };
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (S.seed * 7919u + (juce::uint32) b * 104729u);
            const auto& m = lifted (b) && rl != 3 ? lift : base;
            const bool last = b == P.bars - 1;
            double breath = 1e9; if (rl == 3 && space > 0.35f && br.p (space)) breath = space > 0.7f ? 2.0 : 3.0;
            std::vector<double> on;
            for (int k = 0; k < steps; ++k) { const double pos = k * st; if (pos >= breath - 1e-6) break; if (m[(size_t) k]) on.push_back (pos); }
            if (on.empty()) continue;
            const bool useMotif = (rl == 2 || (rl == 1 && br.p (mk.repeat * 0.6f))) && ! motif.empty();
            if (rl == 0) motif.clear();
            int first = -1;
            for (size_t q = 0; q < on.size(); ++q)
            {
                const double pos = on[q], tb = b * 4.0 + pos, t = sw (tb, tripl ? 1.0 / 3.0 : 0.25) + hum();
                const int i = slotAt (tb + 1e-6);
                const auto ct = pool (i, true), sc = pool (i, false);
                const int imp = importance ((int) std::round (pos / st), steps);
                int n;
                if (useMotif)
                {
                    // motivo che torna: stessi passi della scala dalla nota d'inizio (che si appoggia sull'accordo)
                    const MN* mm = nullptr; for (auto& x : motif) if (std::abs (x.pos - pos) < 1e-6) mm = &x;
                    if (q == 0 || first < 0) { const int startRef = prev >= 0 ? prev : centre; n = nearest (ct, startRef + (rl == 2 ? 0 : -2)); first = n; }
                    else if (mm != nullptr) n = shift (i, first, mm->steps);
                    else n = scaleNeighbor (i, prev, dir);
                    if (imp >= 3 && ! chordTone (i, n) && ! br.p (lf.tension)) n = nearest (ct, n);
                }
                else if (prev < 0)
                {
                    const int start = mk.contour == 1 ? hi - 4 : mk.contour == 2 ? lo + 2 : centre;
                    n = nearest (ct, start); first = n;
                }
                else
                {
                    const float x = br.f();
                    if (x < lf.rep * 0.45f) n = prev;
                    else if (x < lf.rep * 0.45f + lf.leap * 0.45f) { std::vector<int> c2; for (int y : ct) if (std::abs (y - prev) >= 3 && std::abs (y - prev) <= 7) c2.push_back (y); n = c2.empty() ? nearest (ct, prev + dir * 4) : c2[(size_t) br.i ((int) c2.size())]; }
                    else n = scaleNeighbor (i, prev, dir);
                    if (imp >= 3 && ! chordTone (i, n) && ! br.p (lf.tension * 0.7f)) n = nearest (ct, n);
                    if (q == 0) first = n;
                }
                // contorno: rimbalza sui bordi, l'arco sale nella prima meta' della frase e scende nella seconda
                if (n >= hi - 1) dir = -1; else if (n <= lo + 1) dir = 1;
                if (mk.contour == 0) dir = (rl <= 1) == (q < on.size() / 2) ? 1 : -1;
                if (mk.contour == 3 && std::abs (n - centre) > 5) dir = n > centre ? -1 : 1;
                while (n > hi) n -= 12; while (n < lo - 2) n += 12;
                if (! ok (i, n)) n = nearest (sc, n);
                // fine frase: nota lunga sull'accordo (radice alla fine del giro, terza o quinta altrimenti)
                const bool cadence = rl == 3 && q + 1 == on.size();
                if (cadence) { const auto& c = P.chords[(size_t) i]; const int tgt = last ? c.root : (c.third >= 0 ? c.third : c.fifth); std::vector<int> c2; for (int y : ct) if (((y % 12) + 12) % 12 == tgt) c2.push_back (y); if (! c2.empty()) n = nearest (c2, n); }
                if (rl == 0 && first >= 0) motif.push_back ({ pos, stepsFrom (i, first, n) });
                const double nextOn = q + 1 < on.size() ? b * 4.0 + on[q + 1] : b * 4.0 + juce::jmin (4.0, breath);
                double len = juce::jmax (0.1, (nextOn - tb) * (0.55 + 0.4 * mk.longN));
                if (cadence) len = juce::jmax (len, b * 4.0 + 4.0 - tb - 0.05);
                const float arc = 0.06f * std::sin (juce::MathConstants<float>::pi * (float) ((b % 4) * 4.0 + pos) / 16.0f);
                float v = 0.62f + arc + (imp >= 4 ? 0.08f : imp == 3 ? 0.05f : 0.0f) * (0.4f + S.dyn) + hr.g() * S.human * 0.03f;
                // abbellimento: nota della scala sopra (o sotto) un attimo prima delle note importanti
                if (S.emb > 0.01f && imp >= 3 && len >= 0.4 && br.p (S.emb * 0.35f))
                { const int gn = scaleNeighbor (i, n, br.p (0.6f) ? 1 : -1); if (gn != n && std::abs (gn - n) <= 2) add (t - 0.07, 0.07, gn, v * 0.65f, i, 2, 0); }
                const int g = ++grpN;
                add (t, len, n, v, i, 2, g);
                // doppie: terza o sesta sotto (della scala, meglio se nota dell'accordo), o ottava sotto
                if (S.dbl > 0.01f && (imp >= 3 || len >= 0.75) && br.p (S.dbl))
                {
                    int d;
                    if (S.dbl > 0.7f && br.p (0.35f)) d = n - 12;
                    else { d = shift (i, n, -2); if (! chordTone (i, d)) { const int d6 = shift (i, n, -5); if (chordTone (i, d6)) d = d6; } }
                    if (d >= 50 + oct && ok (i, d)) add (t, len, d, v * 0.82f, i, 2, g);
                }
                prev = n;
            }
        }
    }

    void finish()
    {
        const double L = P.len();
        // pedale: le note suonano fino al cambio d'accordo (la melodia meno)
        for (auto& e : P.ev)
        {
            const int i = slotAt (e.beat + 1e-6); const double end = slotEnd (i) - 0.02;
            const double ped = e.layer == 2 ? S.pedal * 0.4 : S.pedal;
            if (e.beat + e.len < end && e.len > 0.06) e.len += ped * (end - (e.beat + e.len));
        }
        for (auto& e : P.ev) { e.len = juce::jmin (e.len, L - 0.005 - e.beat); e.len = juce::jmax (0.02, e.len); while (e.note < 21) e.note += 12; while (e.note > 108) e.note -= 12; }
        P.ev.erase (std::remove_if (P.ev.begin(), P.ev.end(), [L] (const Ev& e) { return e.beat >= L - 0.01 || e.beat < 0; }), P.ev.end());
    }
};

// stessa altezza: una nota finisce prima che la stessa ricominci (il MIDI non sovrappone la stessa nota); doppioni via
inline void fixSamePitch (Part& P)
{
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    std::vector<bool> dead (P.ev.size(), false); std::map<int, int> last;
    for (int k = 0; k < (int) P.ev.size(); ++k)
    {
        auto& e = P.ev[(size_t) k]; auto it = last.find (e.note);
        if (it != last.end())
        {
            auto& p = P.ev[(size_t) it->second];
            if (e.beat - p.beat < 0.03) { if (e.vel > p.vel) p.vel = e.vel; p.len = juce::jmax (p.len, e.len); dead[(size_t) k] = true; continue; }
            if (p.beat + p.len > e.beat - 0.004) p.len = juce::jmax (0.02, e.beat - p.beat - 0.004);
        }
        last[e.note] = k;
    }
    std::vector<Ev> keep; for (size_t k = 0; k < P.ev.size(); ++k) if (! dead[k]) keep.push_back (P.ev[k]);
    P.ev = keep;
    for (auto& e : P.ev) e.len = juce::jmax (0.02, juce::jmin (e.len, P.len() - e.beat - 0.002));
}

inline Part generatePiano (const PSettings& S, bool feel = true)
{
    if (S.half)
    {
        PSettings S2 = S; S2.half = false; S2.bars = juce::jmax (1, S.bars / 2); S2.bpm = S.bpm * 0.5;
        S2.perBar = S.perBar == 1 ? 2 : S.perBar == 0 ? 1 : 2;
        for (auto& kv : S2.slotOff) kv.second /= 2;
        Part P = generatePiano (S2, false);
        stretchPart (P, 2.0, juce::jlimit (1, 16, S.bars));
        if (feel) humanFeel (P, S.genre, S.human, S.bpm, S.seed, false);
        fixSamePitch (P);
        return P;
    }
    Part P; P.bars = juce::jlimit (1, 16, S.bars);
    PGen G (S, P);
    G.slotLen = juce::jmin (P.len(), S.perBar >= 2 ? 2.0 : S.perBar == 0 ? 8.0 : 4.0); G.nSlots = juce::jmax (1, (int) std::round (P.len() / G.slotLen));
    G.inScale = scaleSet (S.key, S.scale);
    std::vector<int> prog = S.prog; if (prog.empty()) prog = progressions (S.genre).front();
    Settings gs; gs.key = S.key; gs.scale = S.scale; gs.genre = S.genre; gs.color = effColor (S);
    G.setBounds (S.slotOff);
    auto codeAt = [&] (int i) { const auto it = S.slotOv.find (i); return it != S.slotOv.end() ? it->second : prog[(size_t) (i % (int) prog.size())]; };
    for (int i = 0; i < G.nSlots; ++i)
    {
        int code = codeAt (i);
        if (codeDeg (code) < 10 && S.borrow > 0.001f && canBorrow (S.scale, codeDeg (code)) && S.slotOv.find (i) == S.slotOv.end())
        {
            const int nxt = codeDeg (codeAt ((i + 1) % G.nSlots)) % 10;
            Rng br (borrowSeed (prog, i));
            if (br.p (S.borrow * (nxt == 0 ? 0.9f : 0.45f))) code += 10;
        }
        const Chord c = slotChord (gs, code);
        P.chords.push_back (c); P.voic.push_back ({}); P.chordAt.push_back (G.bnd[(size_t) i]);
        auto a = G.inScale;
        if (c.borrowed) for (int t : c.tones) if (! a[(size_t) t]) { a[(size_t) t] = true; a[(size_t) ((t + 11) % 12)] = false; }
        for (int t : c.tones) a[(size_t) t] = true;
        G.allow.push_back (a);
    }
    for (int i = 0; i < G.nSlots; ++i) G.vo.push_back (G.voicingFor (i, i > 0 ? &G.vo[(size_t) i - 1] : nullptr));
    switch (S.mode)
    {
        case P_ARPEGGIO: G.arpeggio(); break;
        case P_DUEMANI:  G.leftHand(); G.comping (false); break;
        case P_MELODIA:  G.leftHand(); G.melody(); break;
        default:         G.comping (true); break;
    }
    varyPart (P, S.vary, S.seed, G.inScale, false, 21 + G.oct, 108, {}, 0.0f);
    G.finish();
    fixSamePitch (P);
    if (feel) { humanFeel (P, S.genre, S.human, S.bpm, S.seed, false); fixSamePitch (P); }
    return P;
}
}
