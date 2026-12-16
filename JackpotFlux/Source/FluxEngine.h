#pragma once
// JACKPOT FLUX: motore di interazione musicale. 12 corsie MIDI in 5 gruppi: batteria (cassa, rullante, hi-hat, perc),
// basso (808), armonia (accordi, chitarra, pad), melodia (arpeggio, melodia, contro), fx (chop).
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
#include "JpSeqGen.h"

namespace flux
{
constexpr int NL = 12, BARS = 8, BPB = 4;   // corsie, battute del pattern, battiti per battuta
enum Lane { KICK = 0, SNARE, HATS, PERC, BASS, CHORDS, GUITAR, PAD, ARP, MEL, COUNTER, CHOP };
inline const char* laneName (int l) { static const char* n[NL] = { "CASSA", "RULLANTE", "HI-HAT", "PERC", "808", "ACCORDI", "CHITARRA", "PAD", "ARPEGGIO", "MELODIA", "CONTRO", "CHOP" }; return n[juce::jlimit (0, NL - 1, l)]; }
inline bool isDrum (int l) { return l <= PERC; }
inline bool isPoly (int l) { return l == CHORDS || l == GUITAR || l == PAD; }
enum Group { G_DRUM = 0, G_LOW, G_HARM, G_MEL, G_FX, kGroups };
inline int groupOf (int l) { return l <= PERC ? G_DRUM : l == BASS ? G_LOW : l <= PAD ? G_HARM : l <= COUNTER ? G_MEL : G_FX; }
inline const char* groupName (int g) { static const char* n[kGroups] = { "BATTERIA", "BASSO", "ARMONIA", "MELODIA", "FX" }; return n[juce::jlimit (0, kGroups - 1, g)]; }
// ---- righe del sequencer di batteria: ogni riga e' (corsia, nota) e puo' avere il suo suono
constexpr int kDR = 8;
enum DRow { DR_KICK = 0, DR_SNARE, DR_CLAP, DR_RIM, DR_HAT, DR_OHAT, DR_PERC, DR_CRASH };
inline const char* rowName (int r) { static const char* n[kDR] = { "CASSA", "RULLANTE", "CLAP", "RIM", "HAT", "HAT APERTO", "PERC", "CRASH" }; return n[juce::jlimit (0, kDR - 1, r)]; }
inline int rowLane (int r) { static const int l[kDR] = { KICK, SNARE, SNARE, SNARE, HATS, PERC, PERC, PERC }; return l[juce::jlimit (0, kDR - 1, r)]; }
inline int rowNote (int r) { static const int n[kDR] = { 36, 38, 39, 37, 42, 46, 75, 49 }; return n[juce::jlimit (0, kDR - 1, r)]; }
inline int rowSynthLane (int r) { static const int l[kDR] = { KICK, SNARE, SNARE, SNARE, HATS, HATS, PERC, HATS }; return l[juce::jlimit (0, kDR - 1, r)]; }
inline float rowLen (int r) { static const float l[kDR] = { 0.25f, 0.2f, 0.2f, 0.15f, 0.12f, 0.5f, 0.2f, 2.0f }; return l[juce::jlimit (0, kDR - 1, r)]; }
inline int drumRowOf (int lane, int note)
{
    if (lane == KICK) return DR_KICK;
    if (lane == SNARE) return note == 39 ? DR_CLAP : note == 37 ? DR_RIM : DR_SNARE;
    if (lane == HATS) return DR_HAT;
    if (lane == PERC) return note == 46 ? DR_OHAT : note == 49 || note == 57 || note == 51 ? DR_CRASH : note == 37 ? DR_RIM : DR_PERC;
    return -1;
}
// sessioni salvate con le vecchie 8 corsie (cassa, rullante, hat, perc, 808, melodia, contro, chop)
inline int fromOldLane (int l8) { static const int m[8] = { KICK, SNARE, HATS, PERC, BASS, MEL, COUNTER, CHOP }; return m[juce::jlimit (0, 7, l8)]; }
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
// sezioni (l'ordine dei numeri resta quello delle versioni con 5 sezioni, per l'automazione salvata)
constexpr int NSEC = 7;
enum Sec { S_INTRO = 0, S_STROFA, S_HOOK, S_BRIDGE, S_OUTRO, S_PRE, S_BREAK };
inline const char* secName (int s) { static const char* n[NSEC] = { "INTRO", "STROFA", "HOOK", "BRIDGE", "OUTRO", "PRE-HOOK", "BREAK" }; return n[juce::jlimit (0, NSEC - 1, s)]; }
inline const char* secShort (int s) { static const char* n[NSEC] = { "INTRO", "STROFA", "HOOK", "BRIDGE", "OUTRO", "PRE", "BREAK" }; return n[juce::jlimit (0, NSEC - 1, s)]; }
inline int secAt (int i) { static const int o[NSEC] = { S_INTRO, S_STROFA, S_PRE, S_HOOK, S_BRIDGE, S_BREAK, S_OUTRO }; return o[juce::jlimit (0, NSEC - 1, i)]; }   // ordine musicale

// ---- modi (scale): naturale, dorica, frigia, lidia, misolidia, armonica
enum ScaleMode { MO_NAT = 0, MO_DORICA, MO_FRIGIA, MO_LIDIA, MO_MISOLIDIA, MO_ARMONICA, kModes };
inline const char* modeName (int m) { static const char* n[kModes] = { "naturale", "dorica", "frigia", "lidia", "misolidia", "armonica" }; return n[juce::jlimit (0, kModes - 1, m)]; }
inline const char* modeShort (int m) { static const char* n[kModes] = { "", " dor", " frig", " lid", " mixo", " arm" }; return n[juce::jlimit (0, kModes - 1, m)]; }
inline bool modeMinor (int m, bool minorIfNat) { return m == MO_NAT ? minorIfNat : (m == MO_DORICA || m == MO_FRIGIA || m == MO_ARMONICA); }
inline const int* modeSteps (bool minor, int m)
{
    static const int st[kModes + 1][7] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 4, 5, 7, 9, 11 } };
    return m == MO_NAT ? st[minor ? 0 : kModes] : st[juce::jlimit (1, kModes - 1, m)];
}
// giri tipici di ogni modo (fondamentale in semitoni dalla tonica + qualita'): tutte note del modo, con la nota caratteristica in evidenza
inline const std::vector<std::vector<jpg::Chd>>& modalGiri (int m)
{
    using namespace jpg::qnames;
    static const std::vector<std::vector<jpg::Chd>> G[kModes] = {
        {},
        { { { 0, Qm }, { 5, QM } }, { { 0, Qm }, { 2, Qm }, { 3, QM }, { 5, QM } }, { { 0, Qm }, { 10, QM }, { 5, QM }, { 0, Qm } }, { { 0, Qm7 }, { 5, Q7 } } },                 // dorica: il IV maggiore
        { { { 0, Qm }, { 1, QM } }, { { 0, Qm }, { 1, QM }, { 3, QM }, { 1, QM } }, { { 0, Qm }, { 10, Qm }, { 8, QM }, { 1, QM } }, { { 0, Qm }, { 1, QM }, { 0, Qm }, { 8, QM } } }, // frigia: il bII
        { { { 0, QM }, { 2, QM } }, { { 0, QM }, { 2, QM }, { 4, Qm }, { 2, QM } }, { { 0, QM7 }, { 2, QM }, { 9, Qm }, { 7, QM } }, { { 0, QM }, { 7, QM }, { 2, QM }, { 0, QM } } },     // lidia: il II maggiore
        { { { 0, QM }, { 10, QM }, { 5, QM }, { 0, QM } }, { { 0, QM }, { 10, QM } }, { { 0, QM }, { 7, Qm }, { 10, QM }, { 5, QM } }, { { 0, Q7 }, { 5, QM } } },                     // misolidia: il bVII
        { { { 0, Qm }, { 5, Qm }, { 7, QM }, { 0, Qm } }, { { 0, Qm }, { 8, QM }, { 7, QM }, { 7, QM } }, { { 0, Qm }, { 2, Qdim }, { 7, QM }, { 0, Qm } }, { { 0, Qm }, { 8, QM }, { 5, Qm }, { 7, Q7 } } } }; // armonica: il V maggiore
    return G[juce::jlimit (0, kModes - 1, m)];
}
struct Note { float t, len; int note; int vel; bool operator== (const Note& o) const { return t == o.t && len == o.len && note == o.note && vel == o.vel; } };          // t e len in battiti dall'inizio del pattern (0..32)
struct Rule { int from = BASS, to = MEL, type = DIRADA; bool on = true; };
struct Snap
{
    std::array<std::vector<Note>, NL> lane;
    std::vector<Rule> rules;
    std::array<bool, NL> var {}, mute {};
    int key = 9; bool minor = true; int fam = 0;
    int mode = 0;                        // modo: 0 naturale (minore o maggiore), poi DORICA, FRIGIA, LIDIA, MISOLIDIA, ARMONICA
    std::array<bool, kDR> rowMute {};   // righe del sequencer di batteria spente
    int melChar = 0;                     // carattere con cui e' stata scritta la melodia
    bool chopLoop = false;               // la corsia CHOP e' il tuo sample: suona intero, a tempo, senza effetti di macro e regole
};
struct Macros { float density = 0.5f, energy = 0.5f, movement = 0.3f, space = 0.0f, human = 0.5f; };
// contesto di una battuta nel brano: mute della sezione e ruolo della battuta
enum BarRole { R_NORMAL = 0, R_FILL, R_BUILD, R_DROP };
struct BarCtx { std::array<bool, NL> mute {}; int role = R_NORMAL; bool useMute = false; int sec = -1; juce::uint32 seedAdd = 0; };
// parti che vengono da un file dell'utente (MIDI o audio analizzato): restano come sono, Flux costruisce il resto intorno
struct Fixed { std::array<std::vector<Note>, NL> lane; std::array<bool, NL> has {}; std::vector<jpg::Chd> giro; bool loopChop = false; bool any() const { for (bool b : has) if (b) return true; return ! giro.empty(); } };
// porta una parte lunga N battiti a 8 battute (ripetuta o tagliata)
inline std::vector<Note> loopTo32 (const std::vector<Note>& v, float lenBeats)
{
    std::vector<Note> o; if (v.empty() || lenBeats <= 0.01f) return o;
    for (float off = 0; off < 32.0f - 1e-3f; off += lenBeats) for (auto n : v) { n.t += off; if (n.t < 32.0f - 1e-3f) { n.len = juce::jmin (n.len, 32.0f - n.t); o.push_back (n); } }
    return o;
}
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
#include "FluxCompose.h"
// giro automatico per il groove: stesso genere (o la stessa batteria) e stesso modo, a caso col seme
inline int autoGiro (int g, bool minor, juce::uint32 seed)
{
    const auto& S = jpg::dstyles(); const auto& B = jpg::progBank(); if (g < 0 || g >= (int) S.size()) return -1;
    std::vector<int> c, any;
    for (int i = 0; i < (int) B.size(); ++i)
    {
        if (B[(size_t) i].minor != minor) continue; any.push_back (i);
        if (giroFits (B[(size_t) i], S[(size_t) g])) c.push_back (i);
    }
    auto& v = c.empty() ? any : c; if (v.empty()) return -1;
    return v[(size_t) (seed % (juce::uint32) v.size())];
}
struct GenOpts { int melChar = -1; int section = -1; int drumBank = -1; juce::uint32 drumSeed = 0; int mode = 0; };
inline Snap makeFromGroove (int g, int giro, int key, bool minor, bool half, juce::uint32 seed, const Fixed* fx = nullptr, GenOpts opt = {})
{
    Snap S; S.key = key; S.minor = minor; for (auto& v : S.var) v = true; S.var[KICK] = false; S.var[SNARE] = false;
    const auto& DS = jpg::dstyles(); if (g < 0 || g >= (int) DS.size()) return S;
    const auto& D = DS[(size_t) g];
    juce::Random r ((juce::int64) seed * 7919 + 17);
    auto add = [&] (int l, float t, float len, int n, int vel) { if (t >= 0 && t < BARS * BPB) S.lane[(size_t) l].push_back ({ t, len, n, juce::jlimit (1, 127, vel + r.nextInt ({ -5, 6 })) }); };
    const float sw = D.swing > 50 ? (D.swing / 100.0f - 0.5f) * 0.5f : 0.0f;   // swing dei sedicesimi in battiti
    // giro
    const auto& PB = jpg::progBank(); int gi = giro >= 0 && giro < (int) PB.size() ? giro : autoGiro (g, minor, seed);
    std::vector<jpg::Chd> ch; if (gi >= 0) { ch = PB[(size_t) gi].ch; S.minor = PB[(size_t) gi].minor; } else ch = { { 0, minor ? 0 : 1 } };
    if (opt.mode > 0)
    {   // modo scelto: il giro viene dai giri del modo (il numero del giro sceglie quale, AUTO lo pesca dal seme)
        const auto& MG = modalGiri (opt.mode); ch = MG[(size_t) ((giro >= 0 ? giro : (int) (seed % 97u)) % (int) MG.size())];
        S.minor = modeMinor (opt.mode, minor); S.mode = opt.mode;
    }
    if (fx != nullptr && ! fx->giro.empty()) { ch = fx->giro; S.minor = minor; S.mode = 0; }
    // ---- batteria: il generatore del sequencer del Sampler (stessa logica, sui ruoli), 8 battute con le variazioni di fine frase
    std::vector<Note> drum808;
    {
        const juce::uint32 dseed = opt.drumSeed != 0 ? opt.drumSeed : seed * 2246822519u + 3266489917u;
        const auto ev = jps::generate (g, dseed, BARS, half, opt.drumBank);
        static const int laneOf[jps::kRoles] = { KICK, SNARE, SNARE, SNARE, HATS, PERC, PERC, -1, PERC, -1 };
        static const int noteOf[jps::kRoles] = { 36, 38, 39, 37, 42, 46, 75, 0, 49, 36 };
        static const int rowOf[jps::kRoles]  = { 0, 1, 2, 3, 4, 5, 6, -1, 7, -1 };
        for (auto& e : ev)
        {
            float t = (float) (e.tick / 96.0);
            const double in8 = std::fmod (e.tick, 48.0); if (in8 > 23.0 && in8 < 25.0) t += sw;   // swing dello stile sui sedicesimi in levare
            if (t < 0 || t >= BARS * BPB) continue;
            if (e.role == jps::R_808) { drum808.push_back ({ t, 0.25f, 36, e.vel }); continue; }
            const int l = laneOf[e.role]; if (l < 0) continue;
            S.lane[(size_t) l].push_back ({ t, rowLen (rowOf[e.role]), noteOf[e.role], juce::jlimit (1, 127, e.vel) });
        }
        for (int l = KICK; l <= PERC; ++l) std::sort (S.lane[(size_t) l].begin(), S.lane[(size_t) l].end(), [] (const Note& x, const Note& y) { return x.t < y.t; });
    }
    // batteria del file: sostituisce quella del groove (l'808 poi segue la cassa del file)
    if (fx != nullptr && (fx->has[KICK] || fx->has[SNARE] || fx->has[HATS] || fx->has[PERC])) for (int l = KICK; l <= PERC; ++l) S.lane[(size_t) l] = fx->lane[(size_t) l];
    // ---- armonia: un accordo per battuta (giro da 2 accordi: due battute ciascuno se serve)
    auto chordAt = [&] (int bar) { return ch[(size_t) ((ch.size() == 2 ? bar / 2 : bar) % (int) ch.size())]; };
    auto rootNote = [&] (const jpg::Chd& c, int base) { int n = base + ((key + c.root) % 12); return n; };
    // 808: segue la cassa (o la sua riga), sulla fondamentale dell'accordo, a volte quinta o ottava
    {
        // l'808 suona dove lo mette il generatore (segue la cassa o ha la sua riga); con la batteria di un file segue la sua cassa
        const bool fileKick = fx != nullptr && fx->has[KICK];
        std::vector<Note> kk = ! fileKick && ! drum808.empty() ? drum808 : S.lane[KICK];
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
    // armonia, chitarra, pad, arpeggio, melodia a motivo, contro, chop: dalla famiglia del groove
    S.fam = famOf (D);
    { Composer C (S, S.fam, half, seed, ch); C.fx = fx; C.melChar = opt.melChar; C.secRole = opt.section; C.all(); S.melChar = C.usedMelChar; }
    if (fx != nullptr && fx->loopChop)
    {   // il sample e' la parte principale: armonia e melodia di Flux si fanno da parte (le riaccendi se vuoi)
        S.chopLoop = true;
        for (int l : { CHORDS, GUITAR, PAD, ARP, MEL, COUNTER }) S.mute[(size_t) l] = true;
        S.mute[CHOP] = false;
    }
    S.rules = { { BASS, MEL, DIRADA, false }, { SNARE, HATS, DIRADA, true }, { BASS, HATS, ROLL, false }, { MEL, COUNTER, RISPONDE, false }, { MEL, ARP, DIRADA, false } };
    return S;
}

// ------------------------------------------------------------------------------------------------ una battuta suonata
inline float metricWeight (float tInBar)
{
    const float s = tInBar * 4; const bool on16 = std::abs (s - std::round (s)) < 0.05f; const int st = (int) std::round (s) % 16;
    if (! on16) return 0.25f; if (st == 0) return 1.0f; if (st % 4 == 0) return 0.85f; if (st % 2 == 0) return 0.6f; return 0.4f;
}
inline void renderBar (const Snap& S, const Macros& M, juce::uint32 seed, int absBar, BarEvents& out, const BarCtx* ctx = nullptr)
{
    out.n = 0;
    const auto& mute = ctx != nullptr && ctx->useMute ? ctx->mute : S.mute; const int role = ctx != nullptr ? ctx->role : R_NORMAL;
    const int pb = ((absBar % BARS) + BARS) % BARS, phrase = ((absBar % 8) + 8) % 8; const float b0 = (float) pb * BPB;
    const bool phraseEnd = phrase == 7, barOdd = phrase % 2 == 1;
    BarEvents tmp; tmp.n = 0;
    static const float laneImp[NL] = { 0.35f, 0.4f, 0.0f, 0.0f, 0.3f, 0.2f, 0.1f, 0.35f, 0.0f, 0.15f, 0.0f, 0.0f };
    for (int l = 0; l < NL; ++l)
    {
        if (mute[(size_t) l]) continue;
        if (S.lane[(size_t) l].empty()) continue;   // corsia vuota in questa sezione: niente ghost, roll o fill
        if (l == CHOP && S.chopLoop)
        {   // il sample dell'utente: le note cosi' come sono (niente spazio, densita', umanita')
            for (auto& n : S.lane[CHOP]) { const float t = n.t - pb * BPB; if (t >= -1e-3f && t < BPB) tmp.add ({ CHOP, n.note, n.vel, juce::jmax (0.0f, t), n.len }); }
            continue;
        }
        const bool canVar = S.var[(size_t) l];
        // SPACE: le corsie si tolgono in ordine
        const float sp = M.space;
        if ((l == PERC && sp > 0.2f) || (l == ARP && sp > 0.3f) || (l == COUNTER && sp > 0.35f) || (l == GUITAR && sp > 0.45f) || (l == CHOP && sp > 0.6f)
            || (l == CHORDS && sp > 0.7f && ! mute[PAD]) || (l == HATS && sp > 0.5f && barOdd) || (l == HATS && sp > 0.8f)) continue;
        const auto& notes = S.lane[(size_t) l]; const int first = tmp.n;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            const auto& n = notes[i]; if (n.t < b0 - 1e-4f || n.t >= b0 + BPB - 1e-4f) continue;
            Ev e { l, n.note, n.vel, n.t - b0, n.len };
            const float imp = juce::jlimit (0.0f, 1.0f, metricWeight (e.t) * 0.7f + n.vel / 127.0f * 0.3f + laneImp[l]);
            // DENSITY sotto il centro: toglie le note meno importanti
            // (accordi e chitarra: si toglie l'accordo intero, non le singole voci)
            const juce::uint32 nid = isPoly (l) ? (juce::uint32) std::lround (n.t * 96) : (juce::uint32) i;
            if (M.density < 0.5f && l != PAD) { const float keep = 1.0f - (0.5f - M.density) * 2.0f * (1.0f - imp) * 1.6f; if (rnd01 (hsh (seed, (juce::uint32) l, (juce::uint32) phrase, nid)) > keep) continue; }
            if (sp > 0.7f && l == MEL && metricWeight (e.t) < 0.8f) continue;
            if (sp > 0.85f && l == KICK && metricWeight (e.t) < 0.8f) continue;
            // MOVEMENT: spostamenti, ottave
            if (canVar && M.movement > 0)
            {
                const float r = rnd01 (hsh (seed, 100u + (juce::uint32) l, (juce::uint32) phrase, (juce::uint32) i));
                if (l == KICK && metricWeight (e.t) < 0.8f && r < M.movement * 0.35f) e.t = juce::jlimit (0.0f, 3.75f, e.t + (r < M.movement * 0.17f ? -0.25f : 0.25f));
                if ((l == MEL || l == COUNTER) && r < M.movement * 0.25f) e.note += (r < M.movement * 0.12f ? 12 : -12);
                if (l == ARP && rnd01 (hsh (seed, 150u, (juce::uint32) phrase)) < M.movement * 0.5f) e.note += 12;   // arpeggio un'ottava su per tutta la battuta
                if (l == BASS && r < M.movement * (M.energy > 0.6f ? 0.2f : 0.1f)) e.note += 12;
            }
            // ENERGY: dinamica e accenti
            const float acc = metricWeight (e.t) >= 0.85f ? 1.1f : 0.95f;
            e.vel = juce::jlimit (1, 127, (int) std::round (n.vel * (0.55f + 0.9f * M.energy) * acc));
            tmp.add (e);
        }
        // MACRO SULLE PARTI MELODICHE (accordi, chitarra, arpeggio, melodie, 808): non solo batteria
        if (canVar && ! isDrum (l) && l != PAD && ! (l == CHOP && S.chopLoop) && tmp.n > first)
        {
            const float d = (M.density - 0.5f) * 2.0f; const int last = tmp.n;
            auto R = [&] (juce::uint32 a, juce::uint32 b) { return rnd01 (hsh (seed, 500u + (juce::uint32) l * 17u + a, (juce::uint32) phrase, b)); };
            auto nextOn = [&] (float t) { float nx = BPB; for (int q = first; q < last; ++q) if (tmp.ev[q].t > t + 0.05f) nx = juce::jmin (nx, tmp.ev[q].t); return nx; };
            if (d > 0)
            {   // DENSITY su: ripetizioni dove le note sono lunghe
                for (int q = first; q < last; ++q)
                {
                    Ev& e = tmp.ev[q]; const juce::uint32 id = (juce::uint32) std::lround (e.t * 96);
                    if ((l == ARP || l == CHOP) && R (1, id * 131u + (juce::uint32) e.note) < d * 0.8f)
                    {   // nel buco prima della nota dopo: una ripetizione (a volte all'ottava)
                        const float nx = nextOn (e.t), gap = nx - e.t;
                        if (gap >= 0.5f - 1e-3f) { const float at = e.t + (gap >= 1.0f ? 0.5f : 0.25f); if (at < BPB - 0.05f) { e.len = juce::jmin (e.len, at - e.t); tmp.add ({ l, e.note + (l == ARP && R (2, id) < 0.3f ? 12 : 0), juce::jmax (1, (int) (e.vel * 0.8f)), at, juce::jmin (0.25f, nx - at) }); } }
                    }
                    else if ((l == CHORDS || l == GUITAR) && e.len >= 0.5f && R (3, id) < d * 0.7f)
                    {   // l'accordo si ribatte (stesso dado per tutte le voci: si ribatte intero)
                        const float at = e.t + (e.len >= 1.0f ? (R (4, id) < 0.5f ? 0.5f : 0.75f) : 0.25f); if (at >= BPB - 0.05f || at >= e.t + e.len - 0.1f) continue;
                        const float tail = e.t + e.len - at; e.len = at - e.t; tmp.add ({ l, e.note, juce::jmax (1, (int) (e.vel * 0.72f)), at, juce::jmax (0.2f, tail) });
                    }
                    else if ((l == MEL || l == COUNTER) && e.len >= 0.75f && R (5, id) < d * 0.5f)
                    { const float h = std::round (e.len * 2.0f) * 0.25f; if (h <= 0.1f || e.t + h >= BPB) continue; tmp.add ({ l, e.note, juce::jmax (1, (int) (e.vel * 0.85f)), e.t + h, e.len - h }); e.len = h; }
                    else if (l == BASS && R (6, id) < d * 0.45f)
                    {   // 808: una nota di passaggio nel buco
                        const float nx = nextOn (e.t), gap = nx - (e.t + juce::jmin (e.len, 0.5f));
                        if (gap >= 0.75f) { const float at = std::round ((e.t + juce::jmin (e.len, 0.5f) + gap * 0.5f) * 4.0f) / 4.0f; if (at < BPB) { e.len = juce::jmin (e.len, at - e.t); tmp.add ({ l, e.note + (R (7, id) < 0.5f ? 12 : 0), juce::jmax (1, (int) (e.vel * 0.75f)), at, 0.25f }); } }
                    }
                }
            }
            for (int q = first; q < tmp.n; ++q)
            {   // ENERGY: piano = legato e lungo, forte = staccato e raddoppio d'ottava sopra gli accordi
                Ev& e = tmp.ev[q];
                if (M.energy < 0.35f && l != BASS) e.len = juce::jmin (e.len * (1.0f + (0.35f - M.energy) * 1.5f), BPB - e.t);
                if (M.energy > 0.7f && (l == CHORDS || l == GUITAR || l == ARP)) e.len = juce::jmax (0.12f, e.len * (1.0f - (M.energy - 0.7f) * 1.2f));
            }
            if (M.energy > 0.75f && (l == CHORDS || l == GUITAR))
            {
                const int n0 = tmp.n;
                for (int q = first; q < n0; ++q)
                {   // la voce piu' alta di ogni accordo raddoppiata un'ottava sopra
                    const Ev e = tmp.ev[q]; bool top = true; for (int z = first; z < n0; ++z) if (z != q && std::abs (tmp.ev[z].t - e.t) < 0.02f && tmp.ev[z].note > e.note) top = false;
                    if (top && R (8, (juce::uint32) std::lround (e.t * 96)) < (M.energy - 0.75f) * 3.0f) tmp.add ({ l, e.note + 12, juce::jmax (1, (int) (e.vel * 0.6f)), e.t, e.len });
                }
            }
            if (M.movement > 0)
            {   // MOVEMENT: rivolti degli accordi, arpeggio al contrario, melodia spostata in levare
                if ((l == CHORDS || l == GUITAR) && barOdd && R (9, 0) < M.movement * 0.6f)
                    for (int q = first; q < tmp.n; ++q)
                    {
                        Ev& e = tmp.ev[q]; bool low = true; for (int z = first; z < tmp.n; ++z) if (z != q && std::abs (tmp.ev[z].t - e.t) < 0.02f && tmp.ev[z].note < e.note) low = false;
                        if (low) { int cnt = 0; for (int z = first; z < tmp.n; ++z) cnt += std::abs (tmp.ev[z].t - e.t) < 0.02f; if (cnt >= 3) e.note += 12; }
                    }
                if (l == ARP && barOdd && R (10, 0) < M.movement * 0.5f)
                {
                    std::vector<int> idx; for (int q = first; q < tmp.n; ++q) idx.push_back (q);
                    std::vector<int> ps; for (int q : idx) ps.push_back (tmp.ev[q].note); std::reverse (ps.begin(), ps.end());
                    for (size_t k = 0; k < idx.size(); ++k) tmp.ev[idx[k]].note = ps[k];
                }
                if (l == MEL || l == COUNTER)
                    for (int q = first; q < tmp.n; ++q)
                    {
                        Ev& e = tmp.ev[q]; if (metricWeight (e.t) >= 0.8f || e.len < 0.5f) continue;
                        if (R (11, (juce::uint32) q) < M.movement * 0.2f && e.t + 0.25f < BPB - 0.1f) { e.t += 0.25f; e.len = juce::jmax (0.2f, e.len - 0.25f); }
                    }
            }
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
        if (R.type == ROLL && ! mute[(size_t) R.to] && ! S.lane[(size_t) R.to].empty())
        {
            int prev = -1; const int cnt = tmp.n;
            for (int q = 0; q < cnt; ++q) if (tmp.ev[q].lane == R.from)
            {
                if (prev >= 0 && tmp.ev[q].note != prev) { const float t0 = tmp.ev[q].t; for (int z = 0; z < 4; ++z) tmp.add ({ R.to, R.to == HATS ? 42 : 39, 60 + z * 12, t0 + z * 0.125f, 0.1f }); }
                prev = tmp.ev[q].note;
            }
        }
    }
    // passaggi fra le sezioni del brano
    auto drop = [&tmp] (auto pred) { int k = 0; for (int q = 0; q < tmp.n; ++q) if (! pred (tmp.ev[q])) tmp.ev[k++] = tmp.ev[q]; tmp.n = k; };
    auto plays = [&] (int l) { return ! mute[(size_t) l] && ! S.lane[(size_t) l].empty(); };   // i passaggi non fanno suonare una corsia muta o vuota
    if (role == R_FILL && plays (SNARE))
    {   // fill: l'ultimo battito diventa un giro di rullante che cresce, la cassa si ferma
        drop ([] (const Ev& e) { return e.t >= 3.0f && (e.lane == SNARE || e.lane == PERC || (e.lane == KICK && e.t >= 3.25f)); });
        const bool trip = (hsh (seed, 400u, (juce::uint32) absBar) & 1) != 0; const float st = trip ? 1.0f / 6.0f : 0.25f;
        int k = 0; for (float t = 3.0f; t < 4.0f - 1e-3f; t += st, ++k) tmp.add ({ SNARE, 38, juce::jlimit (1, 127, 62 + k * 12), t, st * 0.8f });
    }
    else if (role == R_BUILD)
    {   // salita verso l'hook: rullante a ottavi poi sedicesimi in crescendo, cassa solo sull'uno, tutto si ferma sull'ultimo mezzo battito
        drop ([] (const Ev& e) { return e.lane == SNARE || e.lane == PERC || (e.lane == KICK && e.t > 0.01f); });
        if (plays (SNARE)) { int k = 0; for (float t = 0; t < 3.5f - 1e-3f; t += (t < 2.0f ? 0.5f : 0.25f), ++k) tmp.add ({ SNARE, 38, juce::jlimit (1, 127, 50 + k * 5), t, 0.2f }); }
        drop ([] (const Ev& e) { return e.t >= 3.5f; });
    }
    else if (role == R_DROP)
    {   // arrivo: cassa e 808 sull'uno, pieni
        bool k0 = false; for (int q = 0; q < tmp.n; ++q) if (tmp.ev[q].lane == KICK && tmp.ev[q].t < 0.05f) { k0 = true; tmp.ev[q].vel = 124; }
        if (! k0 && plays (KICK)) tmp.add ({ KICK, 36, 124, 0.0f, 0.25f });
        for (int q = 0; q < tmp.n; ++q) if (tmp.ev[q].lane == BASS && tmp.ev[q].t < 0.05f) tmp.ev[q].vel = 124;
        if (plays (PERC)) tmp.add ({ PERC, 49, 108, 0.0f, 2.0f });   // crash sull'arrivo
    }
    // umanita': ogni genere ha il suo modo di stare sul tempo (la cassa resta il riferimento), piu' piccole oscillazioni
    if (M.human > 0.001f)
        for (int q = 0; q < tmp.n; ++q)
        {
            auto& e = tmp.ev[q]; if (e.lane == KICK || (e.lane == CHOP && S.chopLoop)) continue;
            const juce::uint32 h = hsh (seed ^ 0x5bd1e995u, (juce::uint32) e.lane, (juce::uint32) absBar, (juce::uint32) std::lround (e.t * 96) * 131u + (juce::uint32) e.note);
            const float jit = (rnd01 (h) - 0.5f) * 2.0f * (isPoly (e.lane) ? 0.006f : 0.012f);
            e.t = juce::jlimit (0.0f, 3.98f, e.t + (famFeel (S.fam, e.lane) * 2.0f + jit) * M.human);
            const float vj = (rnd01 (h * 2654435761u) - 0.5f) * 0.18f * M.human;
            e.vel = juce::jlimit (1, 127, (int) std::round (e.vel * (1.0f + vj)));
        }
    // SPACE alto: pausa sull'ultimo battito della frase (tutto si ferma tranne l'808)
    for (int q = 0; q < tmp.n; ++q)
    {
        const auto& e = tmp.ev[q];
        if (e.lane <= PERC) { const int row = drumRowOf (e.lane, e.note); if (row >= 0 && S.rowMute[(size_t) row]) continue; }
        if (M.space > 0.4f && phraseEnd && e.t >= 3.0f && e.lane != BASS) continue;
        if (e.t < 0 || e.t >= BPB) continue;
        out.add (e);
    }
}
}
