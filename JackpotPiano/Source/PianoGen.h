#pragma once
// JACKPOT PIANO: parti di pianoforte sullo stesso giro di Guitar e Bass, suonate come le suona un pianista.
//
// 1. LINEA DI BASSO: con RIVOLTI la fondamentale lascia il posto alla terza o alla quinta quando cosi' il basso va per grado
//    (Do - Sol/Si - Lam invece di Do - Sol - Lam).
// 2. LINEA ALTA: una nota per accordo che canta (passi piccoli, note comuni tenute, curva del mood); i voicing della destra
//    si costruiscono sotto quella nota, cosi' il giro ha una melodia in cima che si riconosce.
// 3. VOICING: otto stili, sempre dentro la scala.
// 4. IDIOMI: ogni ritmo e' una battuta-tipo a due mani: X colpo pieno, x colpo, o ghost (note alte, piano e corte),
//    m la nota alta si muove di un grado (il gancio che ritorna), P l'accordo dopo arriva in anticipo, r accordo di passaggio gospel.
//    Sinistra: R basso, O ottava, 5 quinta, 8 ottava sopra, T decima, 3 terza, C accordo di mezzo (stride), a nota di passaggio
//    verso il basso dopo. La battuta-tipo si ripete uguale; cambiano la risposta (seconda battuta) e la chiusura (quarta).
// 5. FEEL: velocity da pianista, articolazione dello stile, pedale cambiato a ogni accordo, groove del genere.
// MELODIA usa il motore LEAD di Guitar (celle ritmiche, motivo che torna, note d'arrivo, appoggiature) nel registro della destra.
#include "GtrGen.h"
#include "PianoIdioms.h"
#include <map>
#include <set>

namespace pno
{
using namespace gtr;

enum PMode { P_ACCORDI, P_ARPEGGIO, P_DUEMANI, P_MELODIA, P_COMPO, kPModes };
inline const char* pmodeName (int m) { static const char* n[kPModes] = { "ACCORDI", "ARPEGGIO", "DUE MANI", "MELODIA", "COMPOSIZIONE" }; return n[juce::jlimit (0, kPModes - 1, m)]; }

enum PVoice { PV_STRETTI, PV_POP, PV_APERTI, PV_NEOSOUL, PV_GOSPEL, PV_LOFI, PV_QUARTE, PV_CLUSTER, kPVoices };
inline const char* pvoiceName (int v) { static const char* n[kPVoices] = { "STRETTI", "POP", "APERTI", "NEO SOUL", "GOSPEL", "LO-FI", "QUARTE", "CLUSTER" }; return n[juce::jlimit (0, kPVoices - 1, v)]; }
inline const char* pvoiceNote (int v)
{
    static const char* n[kPVoices] = {
        "accordo stretto in destra, basso in sinistra",
        "triade in destra, basso e ottava in sinistra",
        "accordo largo: sinistra basso e decima (o quinta), destra rivolto aperto",
        "destra senza fondamentale (terza, settima, nona), sinistra basso e settima",
        "ottava in sinistra, destra piena con settima e nona e nota alta raddoppiata",
        "sinistra basso e settima, destra nona, terza e quinta vicine, morbide",
        "accordi per quarte sovrapposte (sound moderno, aperto)",
        "grappolo con la nona, sinistra quinta vuota (cinematico)" };
    return n[juce::jlimit (0, kPVoices - 1, v)];
}

enum PLeft { LH_RADICE, LH_OTTAVE, LH_QUINTA, LH_BALLATA, LH_PULSANTE, LH_STRIDE, LH_SINCOPATO, LH_ALBERTI, LH_WALKING, LH_NIENTE, kPLeft };
inline const char* pleftName (int l) { static const char* n[kPLeft] = { "RADICE LUNGA", "OTTAVE", "RADICE E QUINTA", "BALLATA", "PULSANTE", "STRIDE", "SINCOPATO", "ALBERTI", "WALKING", "NIENTE" }; return n[juce::jlimit (0, kPLeft - 1, l)]; }
inline const char* pleftNote (int l)
{
    static const char* n[kPLeft] = { "il basso tenuto per tutto l'accordo", "basso e ottava, ripresi a meta' e con la nota di passaggio verso l'accordo dopo",
        "basso sull'uno, quinta sul tre, passaggio verso l'accordo dopo", "ottavi che salgono e scendono: basso, quinta, ottava, decima",
        "ottavi ribattuti sul basso, l'ottava sul quattro (pop, rock, house)", "basso sull'uno e sul tre, accordo sul due e sul quattro",
        "basso sull'uno e sul due e mezzo, ottava sul quattro, passaggio", "basso, quinta, terza, quinta (classico)",
        "semiminime che camminano e arrivano per grado all'accordo dopo", "solo mano destra" };
    return n[juce::jlimit (0, kPLeft - 1, l)];
}
inline const char* lhPattern (int l)
{
    static const char* p[kPLeft] = { "R---------------", "O-------O-----a-", "R-------5-----a-", "R-5-8-T-8-5-8-a-", "R-R-R-R-R-R-8-R-",
                                     "R---C---5---C---", "R-----R-----8-a-", "R-5-3-5-R-5-3-5-", "", "" };
    return p[juce::jlimit (0, kPLeft - 1, l)];
}
inline bool lhBusy (int l) { return l == LH_BALLATA || l == LH_PULSANTE || l == LH_STRIDE || l == LH_ALBERTI || l == LH_WALKING; }

// battute-tipo degli accordi (destra e sinistra). art = quanto restano tenuti i colpi (1 legato, 0.25 staccato)
struct CRit { const char* name; const char* rh; const char* lh; float art; };
constexpr int kCRits = 19;
inline const CRit& critOf (int i)
{
    static const CRit R[kCRits] = {
        { "TENUTI",       "X---------------", "R---------------", 1.0f },
        { "BALLATA",      "X-------m-------", "R-------5-------", 0.95f },
        { "POP 3+3+2",    "X--x--x-X--x--x-", "R-------R-----a-", 0.6f },
        { "OTTAVI ROCK",  "x-o-X-o-x-o-X-o-", "O---O---O---O---", 0.45f },
        { "STAB R&B",     "X-----o--x----m-", "R---------R-----", 0.3f },
        { "NEO SOUL",     "X-------m-o---x-", "R---------------", 0.85f },
        { "GOSPEL",       "X-ox-o-xX-ox-or-", "O--5----O--5--a-", 0.5f },
        { "HOUSE",        "--X---x---X---x-", "R---R---R---R---", 0.25f },
        { "AMAPIANO",     "X--x--x---x-x---", "R-------R---a---", 0.35f },
        { "AFRO",         "x--X--x---x-X---", "R-------5-----a-", 0.35f },
        { "REGGAETON",    "---X--x----X--x-", "R-------R-------", 0.3f },
        { "TRAP SPARSO",  "X---------m--o-P", "R---------------", 0.9f },
        { "LO-FI PIGRO",  "X-----m---o-----", "R-------------a-", 0.85f },
        { "SPINTE",       "X-----x-------P-", "R-------------R-", 0.8f },
        { "CHARLESTON",   "X-----x---------", "R-------5-------", 0.4f },
        { "BOOM BAP",     "X------x--m-----", "R-------R-------", 0.5f },
        { "SEDICESIMI",   "XoxoXoxoXoxoXoxo", "R-------R-------", 0.3f },
        { "TERZINE 6/8",  "X--x-mX--x-m",     "R-----5-----",     0.6f },
        { "SWELL",        "X-------m---m---", "O---------------", 1.0f } };
    return R[juce::jlimit (0, kCRits - 1, i)];
}
// melodia: gli stili del LEAD di Guitar
constexpr int kMRits = 11;   // dopo questi vengono gli HOOK scritti
inline juce::String mritName (int i) { return patternNames (LEAD)[juce::jlimit (0, kMRits - 1, i)]; }
inline int ritCount (int mode) { return mode == P_ARPEGGIO ? kRits : mode == P_MELODIA ? kMRits + kHooks : mode == P_COMPO ? kHooks : kCRits; }
inline juce::String ritName (int mode, int r)
{
    if (mode == P_ARPEGGIO) return ritOf (juce::jlimit (0, kRits - 1, r)).name;
    if (mode == P_MELODIA) return r < kMRits ? mritName (r) : juce::String ("HOOK ") + hookOf (r - kMRits).name;
    if (mode == P_COMPO) return hookOf (r).name;
    return critOf (juce::jlimit (0, kCRits - 1, r)).name;
}

// figura dell'arpeggio: 1 = la nota piu' alta del voicing, 2 la seconda dall'alto, 3, 4; B il basso (sinistra), A il basso alternato
// (la seconda nota della sinistra, o la quinta sopra il basso), U = la nota alta un'ottava sopra. Due cifre insieme = suonate insieme.
struct PFig { const char* name; const char* seq; };
constexpr int kPFigs = 16 + kFrasi;
inline const PFig& pfigOf (int i)
{
    if (i >= 16) { static std::vector<std::string> seqs = [] { std::vector<std::string> v; for (int k = 0; k < kFrasi; ++k) v.push_back (std::string (fraseOf (k).a) + " | " + fraseOf (k).b); return v; }(); static std::vector<PFig> X = [] { std::vector<PFig> v; for (int k = 0; k < kFrasi; ++k) v.push_back ({ fraseOf (k).name, seqs[(size_t) k].c_str() }); return v; }(); return X[(size_t) juce::jmin (kFrasi - 1, i - 16)]; }
    static const PFig F[16] = {
        { "SALITA", "B 3 2 1" }, { "DISCESA", "1 2 3 B" }, { "SU E GIU'", "B 3 2 1 2 3" }, { "ALBERTI", "B 1 2 1" },
        { "BALLATA", "B A 3 2 1 2 3 A" }, { "ONDA LUNGA", "B A 3 2 1 U 1 2" }, { "PEDALE ALTO", "B 1 3 1 2 1 3 1" }, { "CASCATA", "U 1 2 3 4 B" },
        { "R&B SPEZZATO", "B 23 1 23" }, { "TERZE", "B 13 2 13" }, { "OTTAVE ALTE", "B 1 U 1" }, { "CLASSICO", "B A 3 1 2 3" },
        { "SALTI", "B 1 3 2" }, { "OSTINATO", "B 3 1 3 2 3 1 3" }, { "LIBERA", "" }, { "GRIGLIA", "" } };
    return F[juce::jlimit (0, 15, i)];
}
constexpr int kPFigLibera = 14, kPFigGrid = 15, kPFrase0 = 16;
inline bool pfigFrase (int i) { return i >= kPFrase0; }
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

// stili pronti per modo: voicing, ritmo, figura, sinistra, roll, pedale, abbellimenti, doppie, rivolti
struct PStyle { const char* name; int voicing, rit, fig, lh; float roll, pedal, emb, dbl, inv; };
inline const std::vector<PStyle>& pstyles (int mode)
{
    static const std::vector<PStyle> S[kPModes] = {
        {   { "TRAP MALINCONICO", PV_POP, 11, 0, LH_RADICE, 0.15f, 0.85f, 0.1f, 0, 0.2f }, { "BALLATA POP", PV_POP, 1, 0, LH_RADICE, 0.1f, 0.8f, 0.2f, 0, 0.6f },
            { "R&B STAB", PV_NEOSOUL, 4, 0, LH_RADICE, 0.05f, 0.1f, 0.3f, 0, 0.2f }, { "NEO SOUL", PV_NEOSOUL, 5, 0, LH_RADICE, 0.25f, 0.6f, 0.45f, 0, 0.3f },
            { "GOSPEL", PV_GOSPEL, 6, 0, LH_RADICE, 0.05f, 0.35f, 0.6f, 0, 0.5f }, { "LO-FI", PV_LOFI, 12, 0, LH_RADICE, 0.45f, 0.75f, 0.25f, 0, 0.3f },
            { "HOUSE", PV_STRETTI, 7, 0, LH_RADICE, 0.0f, 0.0f, 0.0f, 0, 0.0f }, { "AMAPIANO", PV_NEOSOUL, 8, 0, LH_RADICE, 0.05f, 0.1f, 0.1f, 0, 0.1f },
            { "REGGAETON", PV_POP, 10, 0, LH_RADICE, 0.0f, 0.0f, 0.0f, 0, 0.1f }, { "CINEMATICO", PV_CLUSTER, 18, 0, LH_RADICE, 0.3f, 1.0f, 0.1f, 0, 0.4f },
            { "BOOM BAP", PV_NEOSOUL, 15, 0, LH_RADICE, 0.15f, 0.4f, 0.25f, 0, 0.2f }, { "AFRO", PV_POP, 9, 0, LH_RADICE, 0.05f, 0.15f, 0.1f, 0, 0.1f },
            { "POP SPINTA", PV_POP, 2, 0, LH_RADICE, 0.05f, 0.5f, 0.15f, 0, 0.5f }, { "TENUTI APERTI", PV_APERTI, 0, 0, LH_RADICE, 0.25f, 1.0f, 0.1f, 0, 0.5f },
            { "QUARTE", PV_QUARTE, 14, 0, LH_RADICE, 0.1f, 0.4f, 0.2f, 0, 0.0f }, { "SPINTE", PV_APERTI, 13, 0, LH_RADICE, 0.15f, 0.7f, 0.2f, 0, 0.4f } },
        {   { "TRAP TRISTE", PV_POP, 1, 17, LH_RADICE, 0, 0.9f, 0.1f, 0, 0.2f }, { "EMO", PV_APERTI, 0, 21, LH_RADICE, 0, 0.75f, 0.1f, 0, 0.5f },
            { "BALLATA", PV_POP, 0, 16, LH_RADICE, 0, 1.0f, 0.1f, 0, 0.6f }, { "ALBERTI", PV_STRETTI, 0, 3, LH_RADICE, 0, 0.5f, 0, 0, 0.3f },
            { "R&B ROLL", PV_NEOSOUL, 6, 25, LH_RADICE, 0, 0.6f, 0.25f, 0, 0.2f }, { "PIOGGIA", PV_CLUSTER, 9, 18, LH_RADICE, 0, 1.0f, 0.05f, 0, 0.3f },
            { "6/8 CLASSICO", PV_POP, 4, 23, LH_RADICE, 0, 0.9f, 0.1f, 0, 0.5f }, { "MINIMALE", PV_POP, 10, 24, LH_RADICE, 0, 0.75f, 0, 0, 0.4f },
            { "DRILL", PV_POP, 5, 22, LH_RADICE, 0, 0.6f, 0, 0, 0.0f }, { "LO-FI", PV_LOFI, 3, 27, LH_RADICE, 0, 0.75f, 0.15f, 0, 0.3f },
            { "CARILLON", PV_POP, 1, 20, LH_RADICE, 0, 0.85f, 0, 0, 0.2f }, { "ONDE", PV_STRETTI, 2, 30, LH_RADICE, 0, 0.8f, 0, 0, 0.4f },
            { "SOSPESO", PV_POP, 0, 19, LH_RADICE, 0, 0.85f, 0.1f, 0, 0.4f }, { "ROTOLO", PV_POP, 0, 28, LH_RADICE, 0, 0.7f, 0, 0, 0.2f },
            { "SALITA E RESPIRO", PV_APERTI, 0, 29, LH_RADICE, 0, 1.0f, 0.1f, 0, 0.5f }, { "CONTROCANTO", PV_NEOSOUL, 0, 31, LH_RADICE, 0.2f, 0.8f, 0.2f, 0, 0.5f } },
        {   { "POP BALLATA", PV_POP, 1, 0, LH_BALLATA, 0.05f, 0.85f, 0.15f, 0, 0.6f }, { "PIANO ROCK", PV_POP, 3, 0, LH_PULSANTE, 0, 0.2f, 0.05f, 0, 0.2f },
            { "GOSPEL", PV_GOSPEL, 6, 0, LH_OTTAVE, 0.05f, 0.4f, 0.6f, 0, 0.5f }, { "STRIDE", PV_STRETTI, 14, 0, LH_STRIDE, 0, 0.15f, 0.3f, 0, 0.0f },
            { "R&B", PV_NEOSOUL, 4, 0, LH_RADICE, 0.1f, 0.4f, 0.35f, 0, 0.3f }, { "LO-FI", PV_LOFI, 12, 0, LH_SINCOPATO, 0.4f, 0.7f, 0.2f, 0, 0.3f },
            { "CINEMA", PV_CLUSTER, 18, 0, LH_OTTAVE, 0.3f, 1.0f, 0.1f, 0, 0.4f }, { "TRAP", PV_POP, 11, 0, LH_RADICE, 0.15f, 0.85f, 0.1f, 0, 0.2f },
            { "ALBERTI", PV_STRETTI, 0, 0, LH_ALBERTI, 0.05f, 0.5f, 0.05f, 0, 0.3f }, { "WALKING JAZZ", PV_NEOSOUL, 14, 0, LH_WALKING, 0.05f, 0.2f, 0.3f, 0, 0.0f },
            { "HOUSE", PV_STRETTI, 7, 0, LH_PULSANTE, 0, 0.0f, 0, 0, 0.0f }, { "RADICE E QUINTA", PV_POP, 2, 0, LH_QUINTA, 0.05f, 0.6f, 0.1f, 0, 0.5f } },
        {   { "CANTABILE", PV_POP, 0, 0, LH_RADICE, 0, 0.6f, 0.3f, 0.0f, 0.4f }, { "TRAP MELODIA", PV_POP, 1, 0, LH_RADICE, 0, 0.6f, 0.2f, 0.0f, 0.2f },
            { "R&B", PV_NEOSOUL, 3, 0, LH_RADICE, 0, 0.5f, 0.5f, 0.3f, 0.3f }, { "GOSPEL", PV_GOSPEL, 0, 0, LH_OTTAVE, 0, 0.5f, 0.5f, 0.6f, 0.5f },
            { "SPAZIO", PV_POP, 6, 0, LH_NIENTE, 0, 0.7f, 0.1f, 0.0f, 0.2f }, { "RIFF", PV_POP, 7, 0, LH_PULSANTE, 0, 0.3f, 0.15f, 0.0f, 0.0f },
            { "BALLATA", PV_APERTI, 10, 0, LH_BALLATA, 0, 0.9f, 0.2f, 0.5f, 0.6f }, { "DRILL", PV_POP, 2, 0, LH_NIENTE, 0, 0.4f, 0.1f, 0.0f, 0.0f },
            { "PLUGG", PV_POP, 9, 0, LH_NIENTE, 0, 0.5f, 0.2f, 0.0f, 0.0f }, { "BLUES", PV_STRETTI, 4, 0, LH_WALKING, 0, 0.3f, 0.4f, 0.0f, 0.0f },
            { "HOOK CANTO", PV_POP, 11, 0, LH_QUINTA, 0, 0.6f, 0.2f, 0.0f, 0.5f }, { "HOOK TRAP", PV_POP, 13, 0, LH_RADICE, 0, 0.6f, 0.1f, 0.0f, 0.2f },
            { "HOOK R&B", PV_NEOSOUL, 18, 0, LH_RADICE, 0, 0.5f, 0.4f, 0.3f, 0.3f } },
        {   { "BALLATA", PV_POP, 0, 0, LH_BALLATA, 0.05f, 0.9f, 0.15f, 0.2f, 0.6f }, { "TRAP TRISTE", PV_POP, 2, 0, LH_QUINTA, 0.15f, 0.85f, 0.1f, 0.0f, 0.3f },
            { "DRILL", PV_POP, 6, 0, LH_OTTAVE, 0.0f, 0.6f, 0.0f, 0.0f, 0.0f }, { "R&B", PV_NEOSOUL, 7, 0, LH_SINCOPATO, 0.15f, 0.55f, 0.4f, 0.3f, 0.4f },
            { "LO-FI", PV_LOFI, 11, 0, LH_RADICE, 0.4f, 0.75f, 0.2f, 0.0f, 0.3f }, { "GOSPEL", PV_GOSPEL, 13, 0, LH_OTTAVE, 0.05f, 0.5f, 0.5f, 0.6f, 0.5f },
            { "CINEMA", PV_CLUSTER, 3, 0, LH_BALLATA, 0.2f, 1.0f, 0.05f, 0.3f, 0.5f }, { "PLUGG", PV_POP, 12, 0, LH_RADICE, 0.1f, 0.7f, 0.0f, 0.0f, 0.1f },
            { "EMO", PV_APERTI, 5, 0, LH_BALLATA, 0.05f, 0.8f, 0.1f, 0.0f, 0.6f }, { "NINNA NANNA", PV_STRETTI, 8, 0, LH_ALBERTI, 0.0f, 0.6f, 0.1f, 0.0f, 0.4f },
            { "BOOM BAP", PV_NEOSOUL, 1, 0, LH_SINCOPATO, 0.15f, 0.5f, 0.3f, 0.0f, 0.2f }, { "HOUSE", PV_STRETTI, 4, 0, LH_PULSANTE, 0.0f, 0.2f, 0.0f, 0.2f, 0.0f } } };
    return S[juce::jlimit (0, kPModes - 1, mode)];
}

// una cella del giro: accordo, durata in battiti, come si suona. Il giro si ripete fino a riempire le battute
enum PStrum { ST_AUTO, ST_INSIEME, ST_SU, ST_SU_LENTO, ST_GIU, ST_GIU_LENTO, ST_ARPEGGIATO, kStrums };
inline const char* strumName (int s) { static const char* n[kStrums] = { "AUTO (ROLL)", "INSIEME", "SU VELOCE", "SU LENTO", "GIU' VELOCE", "GIU' LENTO", "UNA ALLA VOLTA" }; return n[juce::jlimit (0, kStrums - 1, s)]; }
struct PCell { int code = 0; double beats = 4; int strum = 0; };

struct PSettings
{
    int key = 9, scale = MINORE, genre = TRAP, mood = 0, mode = P_ACCORDI;
    int voicing = PV_POP, lh = LH_RADICE, rit = 11, fig = 0, rot = 0; juce::String figSeq { "B 3 2 1" };
    std::array<juce::uint16, 5> grid { 0x0000, 0x4444, 0x2222, 0x1010, 0x0101 };   // righe: U, 1, 2, 3, B; un bit per sedicesimo
    int bars = 4, perBar = 1; float color = -1; int octave = 0;
    float density = 0.5f, dyn = 0.6f, human = 0.3f, swing = 0.0f, space = 0.2f;
    float roll = 0.15f, pedal = 0.7f, emb = 0.2f, dbl = 0.0f, borrow = 0.0f, vary = 0.4f, inv = 0.3f;
    std::vector<int> prog; juce::uint32 seed = 1; double bpm = 120;
    bool half = false;
    std::map<int, int> slotOv, slotOff;
    std::vector<PCell> tl;   // il giro con le durate: se c'e' vince su prog e perBar
};
// colore effettivo: i voicing ricchi prendono le none in AUTO; altrimenti quello del mood, poi quello del genere
inline float effColor (const PSettings& S)
{
    if (S.color >= 0) return S.color;
    switch (S.voicing) { case PV_NEOSOUL: case PV_GOSPEL: case PV_LOFI: return 2.0f; case PV_CLUSTER: return 6.0f; default: break; }
    const auto mk = moodK (S.mood == M_AUTO ? moodOfGenre (S.genre) : S.mood);
    return mk.color >= 0 ? (float) mk.color : -1.0f;
}

struct PV { std::vector<int> lh, rh; int top() const { return rh.empty() ? (lh.empty() ? 60 : lh.back()) : rh.back(); } std::vector<int> all() const { auto a = lh; a.insert (a.end(), rh.begin(), rh.end()); std::sort (a.begin(), a.end()); return a; } };

struct PGen
{
    const PSettings& S; Part& P; Rng hr; MoodK mk; LeadFeel lf; float dens, space;
    int nSlots = 4; int grpN = 0; int nCells = 4; std::vector<int> strum;
    std::vector<double> bnd; std::vector<int> codes; std::vector<std::array<bool, 12>> allow; std::array<bool, 12> inScale {};
    std::vector<PV> vo; std::vector<int> bass, topLine; std::vector<double> push;
    int oct = 0, lhLo = 36, rhLo = 52, rhHi = 86, topT = 74;
    int hookDir = 1;
    PGen (const PSettings& s, Part& p) : S (s), P (p), hr (s.seed ^ 0x51ed27u)
    {
        mk = moodK (S.mood == M_AUTO ? moodOfGenre (S.genre) : S.mood); lf = leadFeel (S.genre);
        dens = juce::jlimit (0.0f, 1.0f, S.density + mk.dens * 0.6f); space = juce::jlimit (0.0f, 1.0f, S.space + mk.space * 0.5f);
        oct = 12 * juce::jlimit (-1, 1, S.octave);
        lhLo = 36 + oct; rhLo = 52 + oct; rhHi = 86 + oct;
        topT = 74 + oct + juce::jlimit (-3, 3, mk.reg);
        if (S.voicing == PV_LOFI) topT -= 3;
        if (S.voicing == PV_GOSPEL) { rhLo += 6; topT += 2; }
        if (S.mode == P_DUEMANI) { rhLo += 3; topT += 2; }
        hookDir = (S.seed % 3u) == 0 ? -1 : 1;
    }
    int role (int b) const { if (P.bars == 1) return 0; if (P.bars == 2) return b == 0 ? 0 : 3; return b % 4; }
    bool lifted (int b) const { return P.bars >= 8 && (b / 4) % 2 == 1; }
    // stesso caso per le battute uguali della frase: la seconda frase ripete la prima (il giro resta in testa)
    juce::uint32 barSeed (int b, juce::uint32 salt) const { return S.seed * 7919u + (juce::uint32) (b % 4) * 104729u + (b == P.bars - 1 ? 777u : 0u) + salt; }
    int slotAt (double t) const { int i = 0; while (i + 1 < nSlots && t + 1e-9 >= bnd[(size_t) i + 1]) ++i; return i; }
    double slotEnd (int i) const { return bnd[(size_t) juce::jlimit (0, nSlots, i + 1)]; }
    double sw (double t, double grid) const
    {
        if (S.swing <= 0.001f || std::abs (grid - 1.0 / 3.0) < 0.01) return t;
        const double fr = t - std::floor (t / (grid * 2)) * grid * 2;
        return std::abs (fr - grid) < 1e-6 ? t + S.swing * grid / 3.0 : t;
    }
    double hum() { return (double) hr.g() * S.human * 0.008; }
    float vs (float base) const { return juce::jlimit (0.08f, 1.0f, 0.64f + (base - 0.64f) * (0.35f + 1.15f * S.dyn)); }   // dinamica: quanto si allargano gli accenti
    bool ok (int slot, int m) const { return allow[(size_t) slot][(size_t) (((m % 12) + 12) % 12)]; }
    int scaleNeighbor (int slot, int m, int dir) const { int n = m; for (int k = 0; k < 12; ++k) { n += dir; if (ok (slot, n)) return n; } return m; }
    bool chordTone (int slot, int m) const { for (int t : P.chords[(size_t) slot].tones) if (t == ((m % 12) + 12) % 12) return true; return false; }
    bool tensionOk (int slot, int m) const { for (int t : P.chords[(size_t) slot].tones) if (((m - t) % 12 + 12) % 12 == 1) return false; return true; }
    static int importance (int k, int steps) { if (steps == 12) return k % 6 == 0 ? 4 : k % 3 == 0 ? 3 : 1; return k % 8 == 0 ? 4 : k % 4 == 0 ? 3 : k % 2 == 0 ? 2 : 1; }
    void add (double t, double len, int note, float vel, int slot, int layer, int grp)
    {
        while (note < 21) note += 12; while (note > 108) note -= 12;
        Ev e; e.beat = juce::jmax (0.0, t); e.len = juce::jmax (0.02, len); e.note = note; e.vel = juce::jlimit (0.06f, 1.0f, vel); e.slot = slot; e.layer = layer; e.grp = grp;
        P.ev.push_back (e);
    }
    // pedale: la nota suona fino al cambio d'accordo (dove il pianista cambia pedale)
    double pedLen (double tb, double len, float amt) const { const double end = slotEnd (slotAt (tb + 1e-6)) - 0.03; return len + (double) amt * juce::jmax (0.0, end - (tb + len)); }
    // accordo suonato: roll dal basso all'alto, nota alta che canta, quelle in mezzo piu' piano.
    // Se l'accordo ha il suo STRUM vince quello; before/after = note dell'altra mano che stanno sotto/sopra nello stesso strum
    void chordHit (double t, double len, const std::vector<int>& notes, float vel, int slot, int layer, float rollAmt, int before = 0, int after = 0)
    {
        if (notes.empty()) return;
        const int g = ++grpN, n = (int) notes.size(), tot = n + before + after; const int sm = strum[(size_t) slot]; const double ms = juce::jmax (40.0, S.bpm) / 60000.0;
        double step = (double) rollAmt * 0.035; bool down = false;
        switch (sm) { case ST_INSIEME: step = 0; break; case ST_SU: step = 14 * ms; break; case ST_SU_LENTO: step = 45 * ms; break; case ST_GIU: step = 14 * ms; down = true; break;
                      case ST_GIU_LENTO: step = 45 * ms; down = true; break; case ST_ARPEGGIATO: step = 0.25; break; default: before = after = 0; break; }
        if (sm > ST_INSIEME && tot > 1) step = juce::jmin (step, juce::jmax (0.02, (slotEnd (slot) - t) * 0.7) / (tot - 1));
        for (int k = 0; k < n; ++k)
        {
            const bool top = k + 1 == n && n > 1, low = k == 0;
            const int ord = down ? (n - 1 - k) + after : k + before;
            const double dt = step * ord;
            float bal = top ? 1.09f : low ? 0.94f : 0.84f;
            if (sm > ST_INSIEME && tot > 1) bal *= 0.9f + 0.14f * (float) ord / (float) (tot - 1);   // lo strum cresce verso l'ultima nota
            add (t + dt, juce::jmax (0.04, len - dt), notes[(size_t) k], vel * bal + hr.g() * S.human * 0.02f, slot, layer, g);
        }
    }

    void plainHit (double t, double len, const std::vector<int>& notes, float vel, int slot, int layer, float rollAmt)
    {
        const int keep = strum[(size_t) slot]; strum[(size_t) slot] = keep == ST_INSIEME ? ST_INSIEME : ST_AUTO; chordHit (t, len, notes, vel, slot, layer, rollAmt); strum[(size_t) slot] = keep;
    }

    // ------------------------------------------------------------------------------------------- BASSO, NOTA ALTA, VOICING
    int nearPc (int pc, int lo, int target) const
    {
        int best = lo + ((pc - lo) % 12 + 12) % 12;
        for (int m = best - 12; m <= best + 12; m += 12) if (m >= lo - 3 && m <= lo + 11 && std::abs (m - target) < std::abs (best - target)) best = m;
        return best;
    }
    // la ripetizione del giro usa le stesse posizioni della prima volta: si riconosce
    bool twin (int i) const { return i >= nCells && nCells > 0 && P.chords[(size_t) i].tones == P.chords[(size_t) (i - nCells)].tones && P.chords[(size_t) i].root == P.chords[(size_t) (i - nCells)].root; }
    void bassLine()
    {
        bass.assign ((size_t) nSlots, 0);
        int prev = -1;
        for (int i = 0; i < nSlots; ++i)
        {
            const auto& c = P.chords[(size_t) i];
            if (twin (i)) { bass[(size_t) i] = prev = bass[(size_t) (i - nCells)]; P.chords[(size_t) i].name = P.chords[(size_t) (i - nCells)].name; continue; }
            const int R = nearPc (c.root, lhLo, prev < 0 ? lhLo + 5 : prev);
            int best = R;
            if (prev >= 0 && S.inv > 0.01f && i > 0)
            {
                const int nextRoot = nearPc (P.chords[(size_t) ((i + 1) % nSlots)].root, lhLo, R);
                float bc = (float) std::abs (R - prev) + 0.3f * (float) std::abs (nextRoot - R);
                auto tryPc = [&] (int pc, float pen)
                {
                    if (pc < 0) return;
                    const int m = nearPc (pc, lhLo, prev); const int step = std::abs (m - prev);
                    if (step == 0 || step > 2) return;   // solo se il basso va per grado
                    const float cst = (float) step + pen + 0.3f * (float) std::abs (nextRoot - m);
                    if (cst < bc) { bc = cst; best = m; }
                };
                tryPc (c.third, 2.6f * (1.0f - S.inv) + 0.2f);
                tryPc (c.fifth, 4.5f * (1.0f - S.inv) + 0.9f);
            }
            bass[(size_t) i] = best; prev = best;
            if (((best - c.root) % 12 + 12) % 12 != 0) { const bool fl = prefersFlats (S.key, S.scale); P.chords[(size_t) i].name << "/" << spell (((best % 12) + 12) % 12, fl); }
        }
    }
    // la nota alta di ogni accordo: una linea che canta (passi piccoli, note comuni tenute, curva del mood)
    void topLineCalc()
    {
        topLine.assign ((size_t) nSlots, topT);
        static const float K[4][3] = { { 0.4f, 0.75f, 0.45f }, { 0.75f, 0.55f, 0.3f }, { 0.3f, 0.5f, 0.75f }, { 0.5f, 0.5f, 0.5f } };
        const auto& k = K[juce::jlimit (0, 3, mk.contour)];
        const int tLo = topT - 5, tHi = topT + 5; int prev = -1; Rng tr (S.seed * 5u + 99u);
        for (int i = 0; i < nSlots; ++i)
        {
            if (twin (i)) { topLine[(size_t) i] = prev = topLine[(size_t) (i - nCells)]; continue; }
            const double x = (double) i / juce::jmax (1, juce::jmin (nCells, nSlots) - 1);
            const double cv = x < 0.5 ? k[0] + (k[1] - k[0]) * x * 2 : k[1] + (k[2] - k[1]) * (x - 0.5) * 2;
            const int want = tLo + (int) std::round (cv * (tHi - tLo));
            float bc = 1e9f; int best = topT;
            for (int m = tLo - 2; m <= tHi + 2; ++m)
            {
                if (! chordTone (i, m)) continue;
                float cost = (float) std::abs (m - want) * 0.35f + tr.f() * 0.6f;
                if (prev >= 0) { const int d = std::abs (m - prev); cost += d > 4 ? (float) (d - 4) * 1.0f : 0.0f; if (d == 0) cost -= 0.8f * mk.pedal + 0.3f; }
                if (((m % 12) + 12) % 12 == P.chords[(size_t) i].root && S.voicing != PV_POP && S.voicing != PV_STRETTI) cost += 0.5f;
                if (cost < bc) { bc = cost; best = m; }
            }
            topLine[(size_t) i] = best; prev = best;
        }
    }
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
        const size_t maxN = S.voicing == PV_LOFI ? 3 : 4;
        if (v.size() > maxN) v.resize (maxN);
        if (v.size() < 2) { v.clear(); for (int t : c.tones) push (t); }
        return v;
    }
    float voicingCost (const std::vector<int>& n, const std::vector<int>* prev, int topWant) const
    {
        if (n.empty()) return 1e9f;
        float c = std::abs ((float) (n.back() - topWant)) * (n.back() == topWant ? 0.0f : 2.0f);
        if (prev != nullptr && ! prev->empty()) for (int x : n) { int d = 99; for (int y : *prev) d = juce::jmin (d, std::abs (x - y)); c += (float) juce::jmin (d, 7) * 0.3f; }
        for (size_t k = 1; k < n.size(); ++k)
        {
            const int iv = n[k] - n[k - 1];
            if (n[k - 1] < 55 && iv < 3) c += 4.0f;
            if (n[k - 1] < 50 && iv < 5) c += 3.0f;
            if (iv == 1) c += S.voicing == PV_CLUSTER ? 0.3f : S.voicing == PV_NEOSOUL || S.voicing == PV_GOSPEL || S.voicing == PV_LOFI ? 1.2f : 3.0f;
            if (iv > 9 && S.voicing != PV_APERTI) c += 1.0f;
        }
        if (n.front() < rhLo - 4 || n.back() > rhHi) c += 6.0f;
        return c;
    }
    std::vector<int> bestRH (const std::vector<int>& pcs, const std::vector<int>* prev, bool spread, int topWant)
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
        std::vector<int> best; float bc = 1e9f; Rng jr (S.seed * 13u + (juce::uint32) topWant);
        for (auto& v : cand) { const float c = voicingCost (v, prev, topWant) + jr.f() * 0.4f; if (c < bc) { bc = c; best = v; } }
        return best;
    }
    std::vector<int> quartal (int slot, const std::vector<int>* prev, int topWant)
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
                const float cc = voicingCost (v, prev, topWant) * 0.5f + std::abs ((float) (v.back() - topWant)) * 0.3f;
                if (cc < bc) { bc = cc; best = v; }
            }
        if (best.empty()) best = bestRH (rhPcs (c), prev, false, topWant);
        return best;
    }
    PV voicingFor (int slot, const PV* prev)
    {
        const auto& c = P.chords[(size_t) slot]; PV v;
        const int B = bass[(size_t) slot]; const bool inverted = ((B - c.root) % 12 + 12) % 12 != 0;
        auto iv = [&c] (int t) { return ((t - c.root) % 12 + 12) % 12; };
        int third = -1, sev = -1, sevPc = -1; for (int t : c.tones) { const int i = iv (t); if (i == 3 || i == 4) third = i; if (i == 10 || i == 11) { sev = i; sevPc = t; } }
        const int fifthIv = c.fifth >= 0 ? iv (c.fifth) : 7;
        const bool sevLeft = ! inverted && sev >= 0 && (S.voicing == PV_LOFI || (S.voicing == PV_NEOSOUL && dens > 0.4f));
        auto pcs = rhPcs (c);
        if (sevLeft && pcs.size() > 2) { pcs.erase (std::remove (pcs.begin(), pcs.end(), sevPc), pcs.end()); if (pcs.size() < 3 && c.fifth >= 0 && std::find (pcs.begin(), pcs.end(), c.fifth) == pcs.end()) pcs.push_back (c.fifth); }
        // rivolto: la nota del basso non si raddoppia in destra
        if (inverted && pcs.size() > 2) pcs.erase (std::remove (pcs.begin(), pcs.end(), ((B % 12) + 12) % 12), pcs.end());
        if (pcs.size() < 2) pcs = rhPcs (c);
        const int tw = topLine[(size_t) slot];
        v.rh = S.voicing == PV_QUARTE ? quartal (slot, prev != nullptr ? &prev->rh : nullptr, tw) : bestRH (pcs, prev != nullptr ? &prev->rh : nullptr, S.voicing == PV_APERTI, tw);
        v.lh = { B };
        const int rb = v.rh.empty() ? 127 : v.rh.front();
        auto addLh = [&v, rb] (int n) { if (n < rb - 1 && std::find (v.lh.begin(), v.lh.end(), n) == v.lh.end()) v.lh.push_back (n); };
        if (! inverted)
            switch (S.voicing)
            {
                case PV_POP: if (dens > 0.45f) addLh (B + 12); break;
                case PV_GOSPEL: addLh (B + 12); break;
                case PV_APERTI: if (third >= 0 && B + 12 + third < rb - 1) addLh (B + 12 + third); else if (c.fifth >= 0) addLh (B + fifthIv); break;
                case PV_LOFI: if (sev >= 0) addLh (B + sev); else if (third >= 0) addLh (B + 12 + third); break;
                case PV_NEOSOUL: if (sev >= 0 && dens > 0.4f) addLh (B + sev); break;
                case PV_CLUSTER: if (c.fifth >= 0) addLh (B + fifthIv); addLh (B + 12); break;
                default: break;
            }
        else if (S.voicing == PV_GOSPEL || S.voicing == PV_CLUSTER) addLh (B + 12);
        std::sort (v.lh.begin(), v.lh.end());
        if (S.voicing == PV_GOSPEL && v.rh.size() >= 3)
        {
            const int d = v.rh.back() - 12;
            if (d > v.rh.front() && std::find (v.rh.begin(), v.rh.end(), d) == v.rh.end()) { v.rh.push_back (d); std::sort (v.rh.begin(), v.rh.end()); }
        }
        return v;
    }
    // l'accordo nuovo arriva prima della stanghetta: dal genere
    void planPushes (float pushable)
    {
        push.assign ((size_t) nSlots, 0.0);
        if (pushable <= 0.0f) return;
        for (int i = 1; i < nSlots; ++i)
        {
            if (S.slotOff.find (i) != S.slotOff.end()) continue;
            if (bnd[(size_t) i] - bnd[(size_t) i - 1] < 1.9) continue;
            Rng pr (S.seed * 131u + (juce::uint32) std::lround (std::fmod (bnd[(size_t) i], 16.0) * 4.0) * 7u);   // la seconda frase spinge negli stessi punti della prima
            if (pr.p (lf.push * 0.55f * pushable)) push[(size_t) i] = pr.p (0.5f) ? 0.5 : 0.25;
        }
    }

    // ------------------------------------------------------------------------------------------- DESTRA: BATTUTA-TIPO
    struct Hit { double pos; char c; int slot; };
    void rightComp (bool withLh, bool busyLeft)
    {
        const auto& R = critOf (S.rit);
        const int steps = (int) std::strlen (R.rh); const double st = 4.0 / steps; const bool tripl = steps == 12;
        const bool hasP = std::strchr (R.rh, 'P') != nullptr;
        planPushes (R.art >= 0.5f && ! hasP ? 1.0f : 0.0f);
        const bool runStyle = S.voicing == PV_GOSPEL || S.voicing == PV_NEOSOUL || S.voicing == PV_POP || S.voicing == PV_APERTI || S.voicing == PV_LOFI;
        const float pedAmt = S.pedal * juce::jlimit (0.0f, 1.0f, (R.art - 0.25f) / 0.6f);
        std::set<int> covered;   // accordi gia' suonati in anticipo
        int lastSlot = -1;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (barSeed (b, 1));
            const float d = juce::jlimit (0.0f, 1.0f, dens - (busyLeft ? 0.15f : 0.0f));
            // la battuta-tipo, sfoltita o arricchita dalla densita' sempre negli stessi punti
            std::vector<Hit> hs;
            for (int k = 0; k < steps; ++k)
            {
                char c = R.rh[k];
                if (c == 'o' && (d < 0.4f || busyLeft)) continue;
                if (c == 'm' && d < 0.25f) continue;
                if (c == 'r' && d < 0.3f) continue;
                if (c == 'x' && d < 0.2f && importance (k, steps) < 3) continue;
                if (c == '-' && d > 0.72f && ! busyLeft && (steps == 16 ? k % 4 == 2 : k % 3 == 2) && (k == 0 || R.rh[k - 1] == '-') && (k + 1 >= steps || R.rh[k + 1] == '-')) c = 'o';
                if (c == '-') continue;
                hs.push_back ({ k * st, c, -1 });
            }
            // chiusura della frase: corsa, respiro o risposta, dalla VARIAZIONE e dalle PAUSE
            bool fill = false; double breath = 1e9;
            if (rl == 3 && P.bars > 1)
            {
                if (runStyle && S.emb > 0.3f && space <= 0.5f && br.p (0.3f + S.vary * 0.6f)) fill = true;
                else if (space > 0.35f && br.p (space)) breath = space > 0.7f ? 2.0 : 3.0;
            }
            if (rl == 1 && S.vary > 0.2f && hs.size() > 2 && br.p (S.vary * 0.5f)) hs.pop_back();   // la risposta respira prima
            hs.erase (std::remove_if (hs.begin(), hs.end(), [&] (const Hit& h) { return h.pos >= breath - 1e-6 || (fill && h.pos >= 3.0 - 1e-6); }), hs.end());
            // ogni accordo nuovo si suona quando arriva (o e' gia' arrivato in anticipo)
            for (int i = 0; i < nSlots; ++i)
            {
                const double t0 = bnd[(size_t) i] - b * 4.0; if (t0 < -1e-6 || t0 >= 4.0 - 1e-6) continue;
                if (covered.count (i)) { hs.erase (std::remove_if (hs.begin(), hs.end(), [&] (const Hit& h) { return std::abs (h.pos - t0) < 1e-6; }), hs.end()); continue; }
                if (t0 >= breath - 1e-6 || (fill && t0 >= 3.0 - 1e-6)) continue;
                bool have = false; for (auto& h : hs) if (std::abs (h.pos - t0) < 1e-6) have = true;
                if (! have) hs.push_back ({ t0, 'X', -1 });
            }
            // spinte del genere verso l'accordo che arriva
            for (int i = 1; i < nSlots; ++i)
            {
                if (push[(size_t) i] <= 0) continue;
                const double tb = bnd[(size_t) i] - push[(size_t) i] - b * 4.0;
                if (tb < -1e-6 || tb >= 4.0 - 1e-6 || tb >= breath - 1e-6 || (fill && tb >= 3.0)) continue;
                hs.erase (std::remove_if (hs.begin(), hs.end(), [&] (const Hit& h) { return h.pos > tb - 1e-6 && h.pos < tb + push[(size_t) i] - 1e-6; }), hs.end());
                hs.push_back ({ tb, 'P', i });
            }
            std::sort (hs.begin(), hs.end(), [] (const Hit& a, const Hit& b2) { return a.pos < b2.pos; });
            for (size_t q = 0; q < hs.size(); ++q)
            {
                auto h = hs[q];
                const double tb = b * 4.0 + h.pos; double t = sw (tb, tripl ? 1.0 / 3.0 : 0.25) + hum();
                int i = slotAt (tb + 1e-6);
                if (h.c == 'P' || h.c == 'r')
                {   // P e r guardano l'accordo che sta per arrivare (entro due passi)
                    const int ns = h.slot >= 0 ? h.slot : slotAt (tb + 2.0 * st + 1e-6);
                    if (h.slot < 0 && (ns == i || bnd[(size_t) ns] < 1e-6)) h.c = h.c == 'P' ? 'm' : 'o';
                    else if (h.c == 'P') { i = ns; covered.insert (ns); }
                }
                if (h.c != 'X' && h.c != 'P' && h.c != 'r' && strum[(size_t) i] > ST_INSIEME)
                {   // mentre l'accordo si apre con lo strum la mano non ribatte
                    const double w = strum[(size_t) i] == ST_ARPEGGIATO ? 0.25 * (double) (vo[(size_t) i].lh.size() + vo[(size_t) i].rh.size()) + 0.24 : 0.5;
                    if (tb < bnd[(size_t) i] + w) continue;
                }
                const double nextT = q + 1 < hs.size() ? b * 4.0 + hs[q + 1].pos : b * 4.0 + juce::jmin (4.0, breath);
                double len = juce::jmax (0.1, juce::jmin (nextT, slotEnd (i)) - tb) * R.art;
                if (h.c == 'P') len = juce::jmax (0.1, juce::jmin (nextT, slotEnd (i)) - tb) * juce::jmax (0.6f, R.art);
                if (breath < 1e8 && q + 1 == hs.size()) len = juce::jmax (len, b * 4.0 + 4.0 - tb - 0.05);
                const auto& rh = vo[(size_t) i].rh; if (rh.empty()) continue;
                std::vector<int> notes; float v; float rollA = S.roll;
                switch (h.c)
                {
                    case 'X': notes = rh; v = 0.82f; break;
                    case 'x': notes = rh; v = 0.66f; break;
                    case 'o': notes.assign (rh.end() - juce::jmin ((int) rh.size(), d > 0.6f ? 3 : 2), rh.end()); v = 0.42f; len = juce::jmin (len, 0.3); rollA *= 0.3f; break;
                    case 'm':
                    {   // la nota alta si muove di un grado: il gancio della battuta (la risposta va dall'altra parte)
                        const int dir = hookDir * (rl == 1 ? -1 : 1); const int top = rh.back();
                        int nb = scaleNeighbor (i, top, dir);
                        if (! tensionOk (i, nb) || (rh.size() > 1 && nb <= rh[rh.size() - 2])) nb = scaleNeighbor (i, top, -dir);
                        if (! tensionOk (i, nb) || (rh.size() > 1 && nb <= rh[rh.size() - 2])) nb = top;
                        notes.assign (rh.begin() + (rh.size() > 3 ? 1 : 0), rh.end() - 1); notes.push_back (nb);
                        if (nb != top) for (auto& e : P.ev) if (e.layer == 1 && e.note == top && e.beat < t && e.beat + e.len > t) e.len = juce::jmax (0.05, t - e.beat - 0.01);
                        v = 0.6f; break;
                    }
                    case 'P': notes = rh; v = 0.8f; break;
                    case 'r':
                    {   // accordo di passaggio: l'accordo dopo spostato di un grado sopra, un attimo prima che arrivi
                        const int ns = slotAt (tb + 2.0 * st + 1e-6); for (int n : vo[(size_t) ns].rh) notes.push_back (scaleNeighbor (ns, n, 1));
                        std::sort (notes.begin(), notes.end()); notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
                        v = 0.58f; len = juce::jmin (len, 0.25); i = ns; break;
                    }
                    default: notes = rh; v = 0.62f; break;
                }
                const bool change = i != lastSlot && h.c != 'o'; if (h.c != 'o' && h.c != 'r') lastSlot = i;
                static const float arc[4] = { 0.0f, -0.02f, 0.04f, -0.03f };
                v += arc[rl] + (lifted (b) ? 0.03f : 0.0f) + (change ? 0.02f : 0.0f);
                v = vs (v) + hr.g() * S.human * 0.025f;
                if (h.c != 'o' && h.c != 'r') len = pedLen (tb, len, pedAmt);
                if (change && S.emb > 0.01f && notes.size() >= 2 && (h.c == 'X' || h.c == 'P') && br.p (S.emb * 0.45f))
                {   // acciaccatura sulla nota alta, dalla nota della scala sotto
                    const int top = notes.back(); const int gnote = scaleNeighbor (i, top, -1);
                    if (gnote != top && top - gnote <= 2) add (t - 0.08, 0.08, gnote, v * 0.6f, i, 1, 0);
                }
                // lo strum scelto per l'accordo vale quando l'accordo arriva, con le due mani in fila; i colpi dopo restano nel ritmo
                const int lhN = change && h.c == 'X' && std::abs (tb - bnd[(size_t) i]) < 1e-6 ? (int) vo[(size_t) i].lh.size() : 0;
                if (h.c == 'o' || h.c == 'r' || h.c == 'm') plainHit (t, len, notes, v, i, 1, rollA); else chordHit (t, len, notes, v, i, 1, rollA, lhN, 0);
            }
            if (fill)
            {   // corsa sull'ultimo tempo: note della scala che scendono dalla nota alta verso l'accordo dopo
                const int i = slotAt (b * 4.0 + 3.0 + 1e-6); const int n = d > 0.6f ? 6 : 4;
                int note = vo[(size_t) i].top() + 2; if (! ok (i, note)) note = scaleNeighbor (i, note, -1);
                for (int q = 0; q < n; ++q)
                {
                    const double tb = b * 4.0 + 3.0 + q * (1.0 / n);
                    add (sw (tb, 0.25) + hum(), 1.0 / n * 0.9, note, vs (0.56f + 0.035f * (float) q), i, 1, 0);
                    note = scaleNeighbor (i, note, -1);
                }
            }
            if (withLh) leftBar (b, R.lh, R.art, breath);
        }
    }

    // ------------------------------------------------------------------------------------------- SINISTRA
    int toneAbove (int slot, int from, int minIv, int maxIv) const
    {
        for (int m = from + minIv; m <= from + maxIv; ++m) if (chordTone (slot, m)) return m;
        return from + 12;
    }
    // nota di passaggio verso il basso dell'accordo dopo: un grado della scala accanto, dal lato da cui si arriva
    int approach (int slot, int from, int target) const
    {
        while (target - from > 7) target -= 12; while (from - target > 7) target += 12;
        int n = target > from ? scaleNeighbor (slot, target, -1) : scaleNeighbor (slot, target, 1);
        if (n == from || n == target) n = target > from ? scaleNeighbor (slot, target, 1) : scaleNeighbor (slot, target, -1);
        return n == target ? from : n;
    }
    void leftBar (int b, const char* pat, float art, double breath)
    {
        if (pat == nullptr || *pat == 0) return;
        const int steps = (int) std::strlen (pat); const double st = 4.0 / steps;
        struct LH { double pos; char c; };
        std::vector<LH> hs;
        for (int k = 0; k < steps; ++k)
        {
            const char c = pat[k]; if (c == '-') continue;
            if (dens < 0.35f && importance (k, steps) < 3 && k != 0) continue;
            if (c == 'a' && dens < 0.4f) continue;
            if (k * st >= breath - 1e-6) continue;
            hs.push_back ({ k * st, c });
        }
        for (int i = 0; i < nSlots; ++i)
        {
            const double t0 = bnd[(size_t) i] - b * 4.0; if (t0 < -1e-6 || t0 >= 4.0 - 1e-6 || t0 >= breath) continue;
            bool h = false; for (auto& x : hs) if (std::abs (x.pos - t0) < st * 0.6) { h = true; if (x.c != 'R' && x.c != 'O') x.c = 'R'; }
            if (! h) hs.push_back ({ t0, 'R' });
        }
        std::sort (hs.begin(), hs.end(), [] (const LH& a, const LH& c) { return a.pos < c.pos; });
        const bool shortLh = (S.lh == LH_PULSANTE || S.lh == LH_STRIDE) && S.mode != P_ACCORDI;
        const float pedAmt = shortLh ? S.pedal * 0.2f : S.pedal;
        for (size_t q = 0; q < hs.size(); ++q)
        {
            char c = hs[q].c; const double tb = b * 4.0 + hs[q].pos; const double t = sw (tb, 0.25) + hum() - 0.008;
            const int i = slotAt (tb + 1e-6); const int B = bass[(size_t) i];
            const double nx = q + 1 < hs.size() ? b * 4.0 + hs[q + 1].pos : b * 4.0 + 4.0;
            if (c == 'a')
            {   // nota di passaggio: se l'accordo cambia entro un battito, un grado sopra o sotto il basso che arriva
                const int ns = slotAt (tb + 1.0 + 1e-6);
                if (ns == i || bnd[(size_t) ns] <= tb) c = '5';
                else
                {
                    const int n = approach (i, B, bass[(size_t) ns]);
                    const double len = juce::jmax (0.1, juce::jmin (nx, slotEnd (i)) - tb) * 0.9;
                    add (t, len, n, vs (0.56f) + hr.g() * S.human * 0.02f, i, 0, 0);
                    continue;
                }
            }
            std::vector<int> notes;
            switch (c)
            {
                case 'R': notes = vo[(size_t) i].lh; break;
                case 'O': notes = { B, B + 12 }; break;
                case '5': notes = { toneAbove (i, B, 5, 8) }; break;
                case '8': notes = { B + 12 }; break;
                case 'T': { const int n = toneAbove (i, B + 12, 3, 4); notes = { n == B + 24 ? B + 12 : n }; break; }
                case '3': notes = { toneAbove (i, B, 3, 9) }; break;
                case 'C': { for (int m = B + 8; m <= B + 20 && notes.size() < 3; ++m) if (chordTone (i, m) && ((m - B) % 12 != 0)) notes.push_back (m); break; }
                default: notes = { B }; break;
            }
            if (notes.empty()) continue;
            // la sinistra non deve salire dentro la destra
            const int rb = vo[(size_t) i].rh.empty() ? 127 : vo[(size_t) i].rh.front();
            for (auto& n : notes) while (n >= rb && n - 12 > B) n -= 12;
            std::sort (notes.begin(), notes.end()); notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
            const bool down = std::abs (std::fmod (hs[q].pos, 2.0)) < 1e-6;
            const double inB = std::fmod (hs[q].pos, 1.0);
            float v = c == 'R' || c == 'O' ? (down ? 0.76f : 0.66f) : c == 'C' ? 0.5f : 0.58f + (inB < 1e-6 ? 0.03f : -0.02f) + 0.02f * (float) (hs[q].pos / 4.0);
            if (std::abs (tb - bnd[(size_t) i]) < 1e-6) v += 0.03f;
            double len = juce::jmax (0.1, juce::jmin (nx, slotEnd (i)) - tb) * juce::jmax (0.85f, art);
            if (c == 'C' || shortLh) len = juce::jmin (len, 0.4);
            if (breath < 1e8 && q + 1 == hs.size()) len = juce::jmax (len, b * 4.0 + 4.0 - tb - 0.05);
            len = pedLen (tb, len, pedAmt);
            if (std::abs (tb - bnd[(size_t) i]) < 1e-6) chordHit (t, len, notes, vs (v), i, 0, S.roll * 0.4f, 0, S.mode == P_ACCORDI || S.mode == P_DUEMANI ? (int) vo[(size_t) i].rh.size() : 0);
            else plainHit (t, len, notes, vs (v), i, 0, S.roll * 0.4f);
        }
    }
    void walking()
    {
        for (int b = 0; b < P.bars; ++b)
        {
            Rng br (barSeed (b, 3));
            for (int k = 0; k < 4; ++k)
            {
                const double tb = b * 4.0 + k; const int i = slotAt (tb + 1e-6); const int B = bass[(size_t) i];
                const bool chordStart = std::abs (tb - bnd[(size_t) i]) < 1e-6;
                const int ns = slotAt (tb + 1.0 + 1e-6); const bool before = ns != i;
                int x;
                if (chordStart) x = B;
                else if (before) x = approach (i, B, bass[(size_t) ns]);
                else x = br.p (0.5f) ? toneAbove (i, B, 3, 8) : scaleNeighbor (i, B + (k % 2 ? 2 : 0), 1);
                while (x > lhLo + 16) x -= 12; while (x < lhLo - 6) x += 12;
                add (sw (tb, 0.25) + hum() - 0.008, 0.88, x, vs (chordStart ? 0.74f : k % 2 ? 0.6f : 0.66f), i, 0, 0);
            }
        }
    }
    void leftHand()
    {
        if (S.lh == LH_NIENTE) return;
        if (S.lh == LH_WALKING) { walking(); return; }
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (barSeed (b, 4));
            double breath = 1e9; if (rl == 3 && space > 0.5f && br.p (space - 0.2f)) breath = space > 0.8f ? 2.0 : 3.0;
            leftBar (b, lhPattern (S.lh), 0.95f, breath);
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
            else if (ch == 'A') { if (lh.size() > 1) out.push_back (lh[1]); else { const int b = lh.empty() ? all.front() : lh.front(); out.push_back (toneAbove (slot, b, 5, 8)); } }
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
        // battuta-tipo dal ritmo: densita' sempre negli stessi punti
        std::vector<int> base ((size_t) steps, 0);
        if (useGrid) { for (int k = 0; k < 16; ++k) for (int rr = 0; rr < 5; ++rr) if (S.grid[(size_t) rr] & (1 << k)) base[(size_t) k] = k % 4 == 0 ? 2 : 1; }
        else
        {
            for (int k = 0; k < steps; ++k) base[(size_t) k] = R.steps[k] == 'X' ? 2 : R.steps[k] == 'x' ? 1 : 0;
            for (int k = 0; k < steps; ++k)
            {
                const int imp = importance (k, steps);
                if (base[(size_t) k] == 1 && dens < 0.3f && imp < 3) base[(size_t) k] = 0;
                if (base[(size_t) k] == 0 && dens > 0.75f && imp == 2) base[(size_t) k] = 3;
            }
        }
        int nBase = 0; for (auto x : base) nBase += x > 0;
        const float npb = useGrid ? 0.0f : (float) nBase / 4.0f;
        auto gridTok = [&] (int k) { static const char* rc[5] = { "U", "1", "2", "3", "B" }; juce::String s; for (int rr = 0; rr < 5; ++rr) if (S.grid[(size_t) rr] & (1 << k)) s += rc[rr]; return s.isEmpty() ? juce::String ("1") : s; };
        const bool walker = S.genre == FOLK || S.genre == POP || S.genre == GOSPEL || S.genre == RNB || S.genre == BOOMBAP || S.genre == LOFI || S.genre == NEOSOUL || S.genre == MIDWEST || S.genre == EMO;
        const float pWalk = walker ? 0.55f : 0.2f;
        planPushes (useGrid ? 0.0f : 0.8f);
        int lastSlot = -1, fi = 0;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (barSeed (b, 5));
            fi = 0;   // la figura riparte a ogni battuta: si riconosce
            std::vector<int> m = base;
                        if (! useGrid)
            {   // fraseggio (come Guitar): A suona, S una nota sola che resta, R vuoto, P ripresa verso il battito dopo
                enum { A, Sx, Rx, Px };
                static const int fast[4][3][4] = {
                    { { A, A, Sx, A }, { A, A, A, Sx }, { A, Sx, A, A } }, { { A, Sx, A, Sx }, { Sx, A, A, Sx }, { A, A, Sx, Px } },
                    { { A, A, Sx, A }, { A, A, A, Px }, { A, Sx, A, Px } }, { { A, Sx, Rx, Px }, { A, A, Sx, Rx }, { Sx, Rx, A, Px } } };
                static const int mid[4][3][4] = {
                    { { A, A, A, A }, { A, A, A, A }, { A, A, Sx, A } }, { { A, A, A, Sx }, { A, Sx, A, A }, { A, A, A, A } },
                    { { A, A, A, A }, { A, A, Sx, A }, { A, A, A, Px } }, { { A, A, Sx, Rx }, { A, Sx, Rx, Px }, { A, A, A, Sx } } };
                const bool isFast = npb > 2.2f, isMid = npb > 1.4f && ! isFast;
                const float pPlan = isFast ? 1.0f : juce::jlimit (0.0f, 1.0f, 0.3f + space * 0.75f + (rl == 3 ? 0.35f : 0.0f));
                if ((isFast || isMid) && br.p (pPlan))
                {
                    const int pick = br.i (3);
                    const int* plan = isFast ? fast[rl][pick] : mid[rl][pick];
                    for (int k = 0; k < steps; ++k)
                    {
                        const double pos = k * st; const int bt = juce::jlimit (0, 3, (int) std::floor (pos + 1e-6)); const double inB = pos - bt;
                        switch (plan[bt]) { case Sx: m[(size_t) k] = inB < 1e-6 ? 2 : 0; break; case Rx: m[(size_t) k] = 0; break; case Px: m[(size_t) k] = inB >= 0.5 - 1e-6 ? juce::jmax (1, m[(size_t) k]) : 0; break; default: break; }
                    }
                }
            }
            const bool same = br.p (mk.repeat);
            const bool pedalTop = ! useGrid && rl == 2 && br.p (0.35f);
            const int rotB = S.rot + ((! useGrid && rl == 2 && ! same && fig.size() > 2 && br.p (0.5f)) ? 1 : 0);
            const bool reverseHalf = ! useGrid && rl == 1 && ! same && fig.size() > 2;
            const float pMove = (0.3f + lf.tension * 0.5f) * (rl == 1 || rl == 3 ? 1.0f : 0.45f) * (same ? 0.4f : 1.0f);
            const bool fill = ! useGrid && rl == 3 && P.bars > 1 && space <= 0.45f && dens > 0.3f && ! br.p (mk.repeat - 0.3f);
            double breath = 1e9; if (rl == 3 && space > 0.45f && br.p ((space - 0.2f) * (1.0f - mk.repeat * 0.6f))) breath = space > 0.75f ? 2.0 : 3.0;
            int lastK = -1; for (int k = 0; k < steps; ++k) if (m[(size_t) k] && k * st < breath - 1e-6) lastK = k;
            int topBar = -1, fillIdx = 0, bassSlot = -1, bassN = 0;
            for (int k = 0; k < steps; ++k)
            {
                const double pos = k * st; const bool inFill = fill && pos >= 3.0 - 1e-6 && (steps == 12 ? k % 1 == 0 : k % 2 == 0 || dens > 0.6f);
                if (! inFill && m[(size_t) k] == 0) continue;
                if (fill && pos >= 3.0 - 1e-6 && ! inFill) continue;
                if (pos >= breath - 1e-6) continue;
                double tb = b * 4.0 + pos;
                int i = slotAt (tb + 1e-6);
                // spinta: il colpo appena prima del cambio prende gia' l'accordo dopo
                { const int ns = slotAt (tb + 0.5 + 1e-6); if (ns != i && push[(size_t) ns] > 0 && bnd[(size_t) ns] - tb <= push[(size_t) ns] + 1e-6 && bnd[(size_t) ns] - tb > 1e-6) i = ns; }
                const double t = sw (tb, tripl ? 1.0 / 3.0 : 0.25) + hum();
                if (i != lastSlot) { fi = 0; lastSlot = i; }
                juce::String tk;
                if (useGrid) tk = gridTok (k);
                else if (inFill) { static const char* run[4] = { "B", "3", "2", "1" }; tk = run[juce::jmin (3, fillIdx++)]; }
                else { const int n = fig.size(); int idx = (fi + rotB) % n; if (reverseHalf && pos >= 2.0) idx = n - 1 - idx; tk = pedalTop && (fi % 2 == 1) ? juce::String ("1") : fig[idx]; ++fi; }
                auto notes = tokNotes (i, tk);
                int nk = k + 1; while (nk < steps && m[(size_t) nk] == 0 && ! (fill && nk * st >= 3.0)) ++nk;
                const double gap = (nk - k) * st;
                double len = gap * 0.95;
                if (k == lastK && breath < 1e8) len = juce::jmax (len, 4.0 - pos);
                const int imp = importance (k, steps);
                float v = 0.56f + (imp >= 4 ? 0.15f : imp == 3 ? 0.10f : imp == 2 ? 0.05f : 0.0f) + 0.05f * (float) (pos / 4.0);
                if (m[(size_t) k] == 2) v += 0.04f;
                { int pk = k - 1; while (pk >= 0 && m[(size_t) pk] == 0) --pk; if (k - pk >= (steps == 16 ? 4 : 2)) v += 0.06f; }
                if (m[(size_t) k] == 3 || inFill) v *= 0.85f;
                static const float arc[4] = { 0.0f, -0.02f, 0.04f, -0.03f }; v += arc[rl];
                Rng er (barSeed (b, 50u + (juce::uint32) k));
                const int nextSlot = slotAt (b * 4.0 + nk * st + 1e-6);
                const int g = notes.size() > 1 ? ++grpN : 0;
                const int rb = vo[(size_t) i].rh.empty() ? 60 : vo[(size_t) i].rh.front();
                for (int n : notes)
                {
                    const bool isBass = n < rb && (tk.contains ("B") || tk.contains ("A"));
                    int note = n; double ln = len;
                    if (isBass)
                    {
                        if (bassSlot != i) { bassSlot = i; bassN = 0; }
                        ++bassN;
                        ln = juce::jmax (len, slotEnd (i) - tb - 0.03);   // il basso resta sotto l'arpeggio
                        if (nextSlot != i && gap >= 0.5 - 1e-6 && bassN > 1 && er.p (pWalk))
                        {   // l'ultimo basso prima del cambio va per grado verso il basso dell'accordo dopo
                            int target = bass[(size_t) nextSlot]; while (target - n > 7) target -= 12; while (n - target > 7) target += 12;
                            const int w = target > n ? scaleNeighbor (i, target, -1) : scaleNeighbor (i, target, 1);
                            if (w != n) { note = w; ln = len; }
                        }
                    }
                    else if (n == vo[(size_t) i].top() && topBar != i * 100 + b && er.p (pMove))
                    {   // nota alta: la prima volta nella battuta arriva come sospensione (grado vicino), poi risolve
                        topBar = i * 100 + b;
                        for (int dd : { 1, -1 }) { const int m2 = scaleNeighbor (i, n, dd); if (! chordTone (i, m2) && tensionOk (i, m2)) { note = m2; break; } }
                    }
                    float vv = vs (v + (isBass ? 0.05f : n == notes.back() && imp >= 3 ? 0.04f : 0.0f)) + hr.g() * S.human * 0.025f;
                    if (! isBass && S.emb > 0.01f && er.p (S.emb * 0.18f) && imp >= 3)
                    {   // abbellimento: nota della scala sotto un attimo prima
                        const int gn = scaleNeighbor (i, note, -1); if (gn != note && note - gn <= 2) add (t - 0.07, 0.07, gn, vv * 0.65f, i, 1, 0);
                    }
                    add (t, pedLen (tb, ln, S.pedal), note, vv, i, isBass ? 0 : 1, g);
                }
            }
        }
    }

    // ------------------------------------------------------------------------------------------- MELODIA (motore LEAD di Guitar)
    void melody()
    {
        Settings g; g.key = S.key; g.scale = S.scale; g.genre = S.genre; g.mood = S.mood; g.mode = LEAD; g.pattern = juce::jlimit (0, kMRits - 1, S.rit);
        g.bars = P.bars; g.perBar = S.perBar; g.density = S.density; g.color = effColor (S); g.pos = 3; g.human = 0; g.swing = S.swing; g.dyn = S.dyn;
        g.borrow = S.borrow; g.emb = S.emb; g.tech = 0.0f; g.space = S.space; g.prog = S.prog; g.seed = S.seed; g.vary = S.vary;
        g.slotOv = S.slotOv; g.slotOff = S.slotOff;
        if (! S.tl.empty())
        {
            bool uni = true; for (auto& c : S.tl) uni &= std::abs (c.beats - S.tl[0].beats) < 1e-6; const double b0 = S.tl[0].beats;
            g.prog.clear(); g.slotOv.clear(); g.slotOff.clear();
            if (uni && (b0 == 2.0 || b0 == 4.0 || b0 == 8.0)) { for (auto& c : S.tl) g.prog.push_back (c.code); g.perBar = b0 == 2.0 ? 2 : b0 == 4.0 ? 1 : 0; }
            else { g.perBar = 2; for (double t = 0; t < P.len() - 1e-6; t += 2.0) g.prog.push_back (codes[(size_t) slotAt (t + 1e-6)]); }
        }
        Part L = generate (g);
        if (! L.error.isEmpty() || L.ev.empty()) return;
        int lo = 127, hi = 0; for (auto& e : L.ev) { lo = juce::jmin (lo, e.note); hi = juce::jmax (hi, e.note); }
        const int shift = 12 * (int) std::round ((76.0 + oct + mk.reg - 0.5 * (lo + hi)) / 12.0);
        Rng dr (S.seed * 433u + 7u);
        for (auto& e : L.ev)
        {
            if (e.mute) continue;
            int n = e.note + shift; const int i = slotAt (e.beat + 1e-6);
            if (! ok (i, n)) n = scaleNeighbor (i, n, -1);
            if (e.len >= 0.7 && ! tensionOk (i, n)) n = scaleNeighbor (i, n, -1);
            const float v = vs (e.vel + 0.04f);
            const int gg = ++grpN;
            add (e.beat, pedLen (e.beat, e.len, S.pedal * 0.3f), n, v, i, 2, gg);
            // doppie: terza o sesta sotto (nella scala, meglio se nota dell'accordo), o ottava sotto
            const double on = std::fmod (e.beat, 1.0);
            if (S.dbl > 0.01f && (on < 0.05 || e.len >= 0.75) && dr.p (S.dbl))
            {
                auto shiftSc = [&] (int a, int k) { int x = a; for (int q = 0; q < std::abs (k); ++q) x = scaleNeighbor (i, x, k > 0 ? 1 : -1); return x; };
                int d;
                if (S.dbl > 0.7f && dr.p (0.35f)) d = n - 12;
                else { d = shiftSc (n, -2); if (! chordTone (i, d)) { const int d6 = shiftSc (n, -5); if (chordTone (i, d6)) d = d6; } }
                if (d >= 50 + oct && ok (i, d)) add (e.beat, pedLen (e.beat, e.len, S.pedal * 0.3f), d, v * 0.8f, i, 2, gg);
            }
        }
    }

    // ------------------------------------------------------------------------------------------- ARPEGGIO A FRASI
    // le due battute scritte (PianoIdioms.h) sugli accordi del giro: a b a b', la nota alta canta sopra le interne
    int neighborTop (int i, int dir) const
    {
        const auto& rh = vo[(size_t) i].rh; const int top = rh.back(), under = rh.size() > 1 ? rh[rh.size() - 2] : 0;
        for (int d : { dir, -dir }) { const int m = scaleNeighbor (i, top, d); if (tensionOk (i, m) && m > under && std::abs (m - top) <= 3) return m; }
        return top;
    }
    void ringCut (int note, double t) { for (auto& e : P.ev) if (e.layer >= 1 && e.note == note && e.beat < t - 0.02 && e.beat + e.len > t) e.len = juce::jmax (0.05, t - e.beat - 0.01); }
    void frasi()
    {
        const auto& F = fraseOf (S.fig - kPFrase0);
        auto A = juce::StringArray::fromTokens (F.a, " ", ""), B = juce::StringArray::fromTokens (F.b, " ", "");
        const int steps = A.size(); const double st = 4.0 / steps;
        planPushes (0.0f);
        int lastSlot = -1, lastNeighbor = -1; double strumUntil = -1; int nT = 0;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (barSeed (b, 9));
            auto T = rl == 0 || rl == 2 ? A : B;
            double breath = 1e9;
            if (rl == 3 && P.bars > 1)
            {   // chiusura: respiro oppure una corsa che risale verso l'inizio del giro
                if (space > 0.3f && br.p (space + 0.15f)) breath = space > 0.7f ? 2.0 : 3.0;
                else if (S.vary > 0.25f && br.p (S.vary) && steps == 16) { static const char* run[4] = { "3", "2", "1", "n" }; for (int k = 0; k < 4; ++k) T.set (12 + k, run[k]); }
            }
            if (rl == 2 && S.vary > 0.55f && br.p (S.vary - 0.3f)) for (int k = steps / 2; k < steps; ++k) T.set (k, B[k]);
            for (int k = 0; k < steps; ++k)
            {
                const double pos = k * st; if (pos >= breath - 1e-6) break;
                const double tb = b * 4.0 + pos; const int i = slotAt (tb + 1e-6); const int imp = importance (k, steps);
                juce::String tk = T[k] == "." ? juce::String() : T[k];
                const bool fresh = i != lastSlot;
                if (dens < 0.3f && imp <= (dens < 0.15f ? 2 : 1) && ! tk.containsAnyOf ("Bnl")) tk = {};
                if (dens > 0.75f && tk.isEmpty() && k % 2 == 0 && (pos < 3.0 || rl != 3)) tk = k % 4 == 0 ? "3" : "2";
                if (fresh) { if (! tk.containsChar ('B')) tk = "B" + tk.removeCharacters ("AOT"); if (! tk.containsAnyOf ("1234Unl") && slotEnd (i) - tb < 1.1) tk << "1"; lastSlot = i; }
                if (tk.isEmpty()) continue;
                const double t = sw (tb, steps == 12 ? 1.0 / 3.0 : 0.25) + hum();
                const auto& rh = vo[(size_t) i].rh; if (rh.empty()) continue;
                const int Bn = bass[(size_t) i];
                if (fresh && strum[(size_t) i] > ST_INSIEME)
                {   // l'accordo con lo strum: tutte e due le mani in fila, poi la figura riprende
                    const double L = juce::jmin (1.0, slotEnd (i) - tb);
                    chordHit (t, pedLen (tb, L, S.pedal), vo[(size_t) i].lh, vs (0.7f), i, 0, 0, 0, (int) rh.size());
                    chordHit (t, pedLen (tb, L, S.pedal), rh, vs (0.66f), i, 1, 0, (int) vo[(size_t) i].lh.size(), 0);
                    strumUntil = tb + L - 1e-6; continue;
                }
                if (tb < strumUntil) continue;
                // quanto manca al prossimo colpo in alto (per tenere la nota che canta)
                double nextTop = 4.0 - pos, next = 4.0 - pos; bool gotN = false;
                for (int q = k + 1; q < steps; ++q) { if (T[q] == ".") continue; if (! gotN) { next = (q - k) * st; gotN = true; } if (T[q].containsAnyOf ("1Unl")) { nextTop = (q - k) * st; break; } }
                const double room = slotEnd (i) - tb;
                static const float arc[4] = { 0.0f, -0.03f, 0.05f, -0.04f };
                const float shape = arc[rl] + 0.05f * (float) std::sin (3.14159 * pos / 4.0) + (lifted (b) ? 0.05f : 0.0f);
                const int g = tk.length() > 1 ? ++grpN : 0;
                auto put = [&] (int n, double len, float v, int layer, bool ped)
                {
                    len = juce::jmin (len, room - 0.02); if (ped) len = pedLen (tb, len, S.pedal);
                    add (t + (layer ? 0.0 : -0.006), len, n, vs (v + shape) + hr.g() * S.human * 0.02f, i, layer, g);
                };
                auto lowRh = [&] (int n) { while (n > Bn + 2 && (n >= rh.front() || ! chordTone (i, n))) --n; return n; };   // la sinistra resta sotto la destra, senza saltare indietro
                for (auto ch : tk)
                {
                    switch (ch)
                    {
                        case 'B': put (Bn, juce::jmin (room, 4.0 - pos), fresh ? 0.74f : 0.66f, 0, true); break;
                        case 'A': put (lowRh (toneAbove (i, Bn, 5, 8)), next, 0.5f, 0, true); break;
                        case 'O': put (lowRh (Bn + 12), next, 0.52f, 0, true); break;
                        case 'T': put (lowRh (toneAbove (i, Bn + 12, 3, 4)), next, 0.54f, 0, true); break;
                        case '1': case 'U':
                        {
                            const int n = ch == 'U' ? juce::jmin (100, rh.back() + (rh.back() + 12 <= 100 ? 12 : 0)) : rh.back();
                            const bool res = lastNeighbor >= 0; lastNeighbor = -1;   // dopo la tensione la risoluzione e' piu' piano
                            const float v = (ch == 'U' ? 0.62f : imp >= 3 ? 0.78f : 0.7f) - (res ? 0.1f : 0.0f); ++nT;
                            put (n, nextTop * 0.98, v, 1, true);
                            if (lifted (b) && ch == '1' && imp >= 3 && mk.lift > 0.3f && n + 12 <= 98 && tk.length() < 3) put (n + 12, nextTop * 0.9, v - 0.16f, 1, false);
                            if (S.emb > 0.01f && ! res && imp >= 3 && br.p (S.emb * 0.3f)) { const int gn = scaleNeighbor (i, n, -1); if (n - gn <= 2) add (t - 0.07, 0.07, gn, vs (0.5f), i, 1, 0); }
                            break;
                        }
                        case 'n': case 'l':
                        {   // la tensione: la nota alta si sposta di un grado, senza pedale sopra la nota vecchia
                            const int n = neighborTop (i, ch == 'n' ? 1 : -1); ringCut (rh.back(), t); if (lastNeighbor >= 0) ringCut (lastNeighbor, t);
                            put (n, nextTop * 0.96, 0.8f, 1, n == rh.back()); lastNeighbor = n == rh.back() ? -1 : n; break;
                        }
                        default: { const int q = (int) (ch - '1'); if (q >= 1 && q < 6) put (rh[(size_t) juce::jmax (0, (int) rh.size() - 1 - q)], next * 0.98, q == 1 ? 0.52f : 0.48f, 1, true); break; }
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------------------------------------- HOOK E COMPOSIZIONE
    struct MN { double t, len; int note, slot; float v; };
    int keyStep (int n, int k) const { const int d = k > 0 ? 1 : -1; for (int q = 0; q < std::abs (k); ++q) { do n += d; while (! inScale[(size_t) (((n % 12) + 12) % 12)]); } return n; }
    // il motivo di due battute, ripetuto: M, M con la fine cambiata, M, chiusura. Le altezze restano quelle: gli accordi sotto cambiano
    std::vector<MN> hook (int idx)
    {
        const auto H = parseHook (hookOf (idx).seq); std::vector<MN> out; Rng r (S.seed * 61u + 5u);
        double mean = 0; for (auto& h : H) mean += h.st; mean /= (double) H.size();
        const int want = topT + 1 + r.i (5) - 2 - (int) std::lround (mean * 1.7);
        auto triad = [&] (int m) { const auto& c = P.chords[0]; const int pc = ((m % 12) + 12) % 12; return pc == c.root || pc == c.third || pc == c.fifth; };
        int A = want; for (int d = 0; d < 7; ++d) { if (triad (want + d)) { A = want + d; break; } if (triad (want - d)) { A = want - d; break; } }
        const int endVar = r.i (3); const int lo = topT - 10, hi = topT + 13;
        for (int u = 0; u * 2 < P.bars; ++u)
        {
            const int um = P.bars <= 2 ? 0 : P.bars <= 4 ? (u % 2 == 0 ? 0 : 3) : u % 4;
            int prev = -1, carry = 0;   // carry: se una nota forte si e' spostata sull'accordo, le deboli dopo la seguono e il disegno resta
            for (size_t q = 0; q < H.size(); ++q)
            {
                auto h = H[q]; const double tb = u * 8.0 + h.pos; if (tb >= P.len() - 0.05) break;
                const bool strong = std::fmod (h.pos, 2.0) < 1e-6 || h.len >= 0.75;
                if (dens < 0.3f && ! strong && h.len < 0.4) continue;
                const bool second = h.pos >= 4.0; bool last = q + 1 == H.size();
                if (um == 1 && second && S.vary > 0.1f) h.st = endVar == 0 ? h.st - 1 : endVar == 1 ? -h.st : h.st + 1;
                if (um == 3 && second)
                {   // chiusura: una nota lunga che risolve
                    if (q > 0 && H[q - 1].pos >= 4.0) break;
                    last = true; h.len = space > 0.5f ? 2.0 : 3.0; h.st = 0;
                }
                const int i = slotAt (tb + 1e-6); int n = keyStep (A, h.st);
                if (h.st == 0) n = A;
                const int raw = n; if (! strong && ! last && carry != 0) n = keyStep (n, carry);
                if (strong || last)
                {   // sui tempi forti e sulle note lunghe: nota dell'accordo piu' vicina (o la tensione, se non stride)
                    if (! chordTone (i, n) && (! tensionOk (i, n) || ! ok (i, n) || last || h.len >= 1.5))
                    { int best = n, bc = 99; for (int d = -4; d <= 4; ++d) if (chordTone (i, n + d)) { const int c = std::abs (d) * 2 + (n + d == prev && ! last ? 7 : 0); if (c < bc) { bc = c; best = n + d; } } n = best; }
                }
                if (strong || last) { carry = 0; for (int m = raw; m != n && std::abs (carry) < 4; ) { m += n > m ? 1 : -1; if (inScale[(size_t) (((m % 12) + 12) % 12)]) carry += n > raw ? 1 : -1; } }
                if (um == 3 && last) { const int t3 = P.chords[(size_t) i].root; for (int d = 0; d < 7; ++d) { if (((n - d) % 12 + 12) % 12 == t3 && (i == nSlots - 1 || d < 5)) { n -= d; break; } } }
                if (! ok (i, n)) n = scaleNeighbor (i, n, n > prev ? 1 : -1);
                while (n > hi) n -= 12; while (n < lo) n += 12;
                double len = juce::jmin (h.len * (h.len < 0.6 ? 0.92 : 0.96), P.len() - tb - 0.02);
                // se l'accordo cambia sotto una nota lunga e stride, la nota si ferma li'
                const int j = slotAt (tb + len - 0.05); if (j != i && (! ok (j, n) || ! tensionOk (j, n))) len = juce::jmax (0.2, slotEnd (i) - tb - 0.02);
                float v = 0.7f + (std::fmod (h.pos, 4.0) < 1e-6 ? 0.06f : 0.0f) + (h.len >= 1.0 ? 0.04f : 0.0f) + (prev >= 0 ? juce::jlimit (-0.05f, 0.08f, 0.015f * (float) (n - prev)) : 0.0f) - (last ? 0.06f : 0.0f) + (um == 2 ? 0.03f : 0.0f);
                if (dens > 0.7f && prev >= 0 && ! out.empty() && strong && h.pos > 0.3 && tb - (out.back().t + out.back().len) > -0.1 && out.back().len >= 0.7 && std::abs (n - prev) >= 3)
                {   // nota di passaggio prima della nota forte
                    const int pn = scaleNeighbor (i, n, n > prev ? -1 : 1); out.back().len = juce::jmax (0.2, tb - 0.25 - out.back().t - 0.02);
                    const int pi = slotAt (tb - 0.25 + 1e-6); if (ok (pi, pn)) out.push_back ({ tb - 0.25, 0.22, pn, pi, v - 0.14f });
                }
                out.push_back ({ tb, len, n, i, v }); prev = n;
                if (um == 3 && last) break;
            }
        }
        return out;
    }
    void putMelody (const std::vector<MN>& M, bool lift)
    {
        Rng dr (S.seed * 433u + 7u);
        for (auto& m : M)
        {
            const int b = (int) (m.t / 4.0); const double t = sw (m.t, 0.25) + hum() + 0.01 * S.human; const int g = ++grpN; const float v = vs (m.v + (lifted (b) ? 0.05f : 0.0f));
            Rng er (barSeed (b, 200u + (juce::uint32) std::lround (std::fmod (m.t, 4.0) * 4.0)));
            if (S.emb > 0.01f && m.len >= 0.6 && er.p (S.emb * 0.35f)) { const int gn = scaleNeighbor (m.slot, m.note, -1); if (m.note - gn <= 2) add (t - 0.08, 0.08, gn, v * 0.62f, m.slot, 2, 0); }
            add (t, m.len, m.note, v, m.slot, 2, g);
            const bool on = std::fmod (m.t, 1.0) < 0.05 || m.len >= 0.75;
            const float dp = juce::jlimit (0.0f, 1.0f, S.dbl + (lift && lifted (b) ? 0.35f : 0.0f));
            if (on && dp > 0.01f && dr.p (dp))
            {
                int d = lifted (b) && lift ? m.note - 12 : m.note;
                if (d == m.note) { for (int c = 3; c <= 9; ++c) if (chordTone (m.slot, m.note - c)) { d = m.note - c; break; } }
                if (d < m.note && d >= 52 + oct && ok (m.slot, d)) add (t, m.len, d, v * 0.76f, m.slot, 2, g);
            }
        }
    }
    void composizione()
    {
        const auto M = hook (S.rit); putMelody (M, true);
        auto melAt = [&] (double a, double b) { int lo = 999; for (auto& m : M) if (m.t < b - 0.01 && m.t + m.len > a + 0.01) lo = juce::jmin (lo, m.note); return lo; };
        // voci interne: due note guida sotto la melodia quando arriva l'accordo, una risposta piano dove la melodia tace
        auto inner = [&] (double tb, double len, int i, float v, int maxN)
        {
            const int top = juce::jmin (melAt (tb, tb + juce::jmin (len, 1.0)), topLine[(size_t) i] + 3); std::vector<int> c;
            const auto& ch = P.chords[(size_t) i];
            for (int pass = 0; pass < 2 && (int) c.size() < maxN; ++pass)
                for (int n = top - 3; n >= juce::jmax (52 + oct, top - 13) && (int) c.size() < maxN; --n)
                {
                    const int pc = ((n % 12) + 12) % 12; if (! chordTone (i, n) || (pass == 0 && (pc == ch.root || pc == ch.fifth))) continue;
                    bool far = true; for (int x : c) far &= std::abs (x - n) >= 3; if (far) c.push_back (n);
                }
            std::sort (c.begin(), c.end());
            if (! c.empty()) chordHit (sw (tb, 0.25) + hum(), pedLen (tb, len, S.pedal), c, vs (v), i, 1, S.roll, tb == bnd[(size_t) i] ? (int) vo[(size_t) i].lh.size() : 0, 0);
        };
        const int maxN = dens > 0.6f ? 3 : 2;
        for (int i = 0; i < nSlots; ++i) { const double L = slotEnd (i) - bnd[(size_t) i]; inner (bnd[(size_t) i], juce::jmin (L * 0.95, 2.0), i, lifted ((int) (bnd[(size_t) i] / 4)) ? 0.54f : 0.48f, maxN); }
        if (dens > 0.3f)
        {   // le risposte nei vuoti: sempre negli stessi punti, perche' la melodia si ripete
            double end = 0;
            auto gap = [&] (double a, double b)
            {
                if (b - a < 0.9) return; double t = std::ceil (a * 2.0 - 1e-6) / 2.0 + 0.5; if (std::fmod (t, 1.0) < 0.01) t += 0.5;
                for (int k = 0; k < (dens > 0.55f ? 2 : 1) && t < b - 0.3; ++k, t += 1.0) { const int i = slotAt (t + 1e-6); if (t - bnd[(size_t) i] > 0.4) inner (t, 0.4, i, 0.42f, 2); }
            };
            for (auto& m : M) { gap (end, m.t); end = juce::jmax (end, m.t + m.len); } gap (end, P.len());
        }
        // la sinistra: la prima frase piu' semplice, la seconda con il pattern pieno
        if (S.lh != LH_NIENTE)
        {
            if (S.lh == LH_WALKING) walking();
            else for (int b = 0; b < P.bars; ++b)
            {
                const bool easy = P.bars >= 8 && ! lifted (b) && lhBusy (S.lh) && S.vary > 0.25f && b % 4 < 2;
                const bool close = role (b) == 3 && space > 0.35f && b == P.bars - 1;
                leftBar (b, lhPattern (easy ? (int) LH_QUINTA : S.lh), 0.95f, close ? 3.0 : 1e9);
            }
        }
        // dinamica della frase: ogni quattro battute cresce fino alla terza e si posa
        for (auto& e : P.ev) { const double x = std::fmod (e.beat, 16.0) / 16.0; e.vel = juce::jlimit (0.06f, 1.0f, e.vel + (float) (0.07 * std::sin (3.14159 * juce::jmin (1.0, x * 1.15)) - 0.03) * (0.4f + S.dyn)); }
    }
    // il groove della mano: ogni sedicesimo ha il suo piccolo ritardo e il suo peso, sempre uguali da una battuta all'altra.
    // E' la ripetizione dell'imprecisione a suonare umana, non il caso
    void pocket()
    {
        if (S.human <= 0.001f) return;
        double off[16]; float w[16]; Rng r (S.seed * 17u + 3u); const int feel = genreFeel (S.genre); const double ms = juce::jmax (40.0, S.bpm) / 60000.0;
        for (int k = 0; k < 16; ++k) { const bool back = k == 4 || k == 12, lev = k % 4 == 2; off[k] = (r.g() * 3.0 + (feel > 0 ? (back ? 7.0 : lev ? 5.0 : 0.0) : lev ? -2.0 : 0.0)) * ms * 1.6 * S.human; w[k] = r.g() * 0.05f * S.human * (k == 0 ? 0.2f : 1.0f); }
        std::map<int, int> gk;
        for (auto& e : P.ev)
        {
            if (e.layer == 0) continue;
            int k = ((int) std::lround (std::fmod (e.beat, 4.0) * 4.0)) % 16; if (e.grp > 0) { auto it = gk.find (e.grp); if (it != gk.end()) k = it->second; else gk[e.grp] = k; }
            e.beat = juce::jmax (0.0, e.beat + off[k]); e.vel = juce::jlimit (0.06f, 1.0f, e.vel + w[k]);
        }
    }

    void finish()
    {
        pocket();
        const double L = P.len();
        for (auto& e : P.ev) { e.len = juce::jmin (e.len, L - 0.005 - e.beat); e.len = juce::jmax (0.02, e.len); while (e.note < 21) e.note += 12; while (e.note > 108) e.note -= 12; }
        P.ev.erase (std::remove_if (P.ev.begin(), P.ev.end(), [L] (const Ev& e) { return e.beat >= L - 0.01 || e.beat < 0; }), P.ev.end());
    }
};

// stessa altezza: una nota finisce prima che la stessa ricominci; doppioni via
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
        PSettings S2 = S; S2.half = false; for (auto& c : S2.tl) c.beats *= 0.5; S2.bars = juce::jmax (1, S.bars / 2); S2.bpm = S.bpm * 0.5;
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
    G.inScale = scaleSet (S.key, S.scale);
    std::vector<int> prog = S.prog; if (prog.empty()) prog = progressions (S.genre).front();
    Settings gs; gs.key = S.key; gs.scale = S.scale; gs.genre = S.genre; gs.color = effColor (S);
    {   // il giro (celle con la loro durata) ripetuto fino alla fine
        std::vector<PCell> tl = S.tl;
        if (tl.empty()) for (int c : prog) tl.push_back ({ c, S.perBar >= 2 ? 2.0 : S.perBar == 0 ? 8.0 : 4.0, 0 });
        double t = 0; for (int i = 0; t < P.len() - 0.05 && i < 512; ++i)
        {
            const auto& c = tl[(size_t) (i % (int) tl.size())]; const auto it = S.slotOv.find (i);
            G.bnd.push_back (t); G.codes.push_back (S.tl.empty() && it != S.slotOv.end() ? it->second : c.code); G.strum.push_back (juce::jlimit (0, kStrums - 1, c.strum));
            t += juce::jmax (0.125, c.beats);
        }
        G.nSlots = (int) G.bnd.size(); G.nCells = (int) tl.size(); G.bnd.push_back (P.len());
        if (S.tl.empty()) for (int i = 1; i < G.nSlots; ++i) { const auto it = S.slotOff.find (i); if (it != S.slotOff.end()) G.bnd[(size_t) i] = juce::jlimit (G.bnd[(size_t) i - 1] + 0.25, G.bnd[(size_t) i + 1] - 0.25, G.bnd[(size_t) i] + it->second * 0.25); }
    }
    for (int i = 0; i < G.nSlots; ++i)
    {
        int code = G.codes[(size_t) i];
        if (codeDeg (code) < 10 && S.borrow > 0.001f && canBorrow (S.scale, codeDeg (code)) && S.slotOv.find (i) == S.slotOv.end())
        {
            const int nxt = codeDeg (G.codes[(size_t) ((i + 1) % G.nSlots)]) % 10;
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
    G.bassLine(); G.topLineCalc();
    for (int i = 0; i < G.nSlots; ++i) { if (G.twin (i)) { auto v = G.vo[(size_t) (i - G.nCells)]; G.vo.push_back (v); } else { auto v = G.voicingFor (i, i > 0 ? &G.vo[(size_t) i - 1] : nullptr); G.vo.push_back (v); } }
    switch (S.mode)
    {
        case P_ARPEGGIO: if (pfigFrase (S.fig)) G.frasi(); else G.arpeggio(); break;
        case P_COMPO:    G.composizione(); break;
        case P_DUEMANI:  G.leftHand(); G.rightComp (false, lhBusy (S.lh)); break;
        case P_MELODIA:  G.leftHand(); if (S.rit >= kMRits) G.putMelody (G.hook (S.rit - kMRits), false); else G.melody(); break;
        default:         G.rightComp (true, false); break;
    }
    G.finish();
    fixSamePitch (P);
    if (feel) { humanFeel (P, S.genre, S.human, S.bpm, S.seed, false); fixSamePitch (P); }
    return P;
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
}
