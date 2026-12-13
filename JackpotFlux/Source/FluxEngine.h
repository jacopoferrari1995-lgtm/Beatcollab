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

struct Note { float t, len; int note; int vel; bool operator== (const Note& o) const { return t == o.t && len == o.len && note == o.note && vel == o.vel; } };          // t e len in battiti dall'inizio del pattern (0..32)
struct Rule { int from = BASS, to = MEL, type = DIRADA; bool on = true; };
struct Snap
{
    std::array<std::vector<Note>, NL> lane;
    std::vector<Rule> rules;
    std::array<bool, NL> var {}, mute {};
    int key = 9; bool minor = true; int fam = 0;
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
struct GenOpts { int melChar = -1; int section = -1; };
inline Snap makeFromGroove (int g, int giro, int key, bool minor, bool half, juce::uint32 seed, const Fixed* fx = nullptr, GenOpts opt = {})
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
    if (fx != nullptr && ! fx->giro.empty()) { ch = fx->giro; S.minor = minor; }
    // ---- batteria
    const int dBars = half ? BARS / 2 : BARS;   // in half time si scrivono due battute e si allungano
    const char* kA = pick (D.kick); const char* kB = pick (D.kick); const char* bk = pick (D.back);
    const int snNote = D.backInst == 1 ? 39 : D.backInst == 2 ? 37 : 38;
    std::vector<const char*> kRow;
    for (int b = 0; b < dBars; ++b)
    {
        // seconda meta' = prima meta' (stessa frase), tranne l'ultima battuta che cambia
        const char* kr = b >= dBars / 2 && b < dBars - 1 && dBars >= 4 ? kRow[(size_t) (b - dBars / 2)] : (b % 2 == 0) ? kA : (r.nextFloat() < 0.5f ? kB : pick (D.kick));
        kRow.push_back (kr);
        for (int st = 0; st < 16; ++st)
        {
            const char c = jpg::rowAt (kr, st); if (c != '.') add (KICK, tOf (b, st), 0.25f, 36, jpg::rowVel (c));
            const char s = jpg::rowAt (bk, st);
            if (s != '.') add (SNARE, tOf (b, st) + D.late / 96.0f, 0.25f, s == 'o' ? 38 : snNote, jpg::rowVel (s));
            else if (D.ghost > 0 && (st == 7 || st == 9 || st == 15) && r.nextFloat() < D.ghost * 0.35f) add (SNARE, tOf (b, st), 0.2f, 38, 40);
            const char pr = jpg::rowAt (pick (D.perc), st); if (pr != '.') add (PERC, tOf (b, st), 0.25f, 75, jpg::rowVel (pr) - 10);
        }
        // fine frase: piccolo fill di rullante
        if ((b == dBars - 1 && r.nextFloat() < 0.6f) || (b == dBars / 2 - 1 && dBars >= 4 && r.nextFloat() < 0.25f)) for (int st = 13; st < 16; ++st) if (r.nextFloat() < 0.6f) add (SNARE, tOf (b, st), 0.2f, 38, 60 + (st - 13) * 14);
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
            for (auto n : v) { const bool down = std::fmod (n.t, 4.0f) < 0.01f; if (! down && r.nextFloat() < D.drop) continue; if (! down) n.t = juce::jlimit (0.0f, BARS * BPB - 0.1f, n.t + (r.nextFloat() * 2 - 1) * D.drift / 96.0f); o.push_back (n); }
            v = o;
        }
    // batteria del file: sostituisce quella del groove (l'808 poi segue la cassa del file)
    if (fx != nullptr && (fx->has[KICK] || fx->has[SNARE] || fx->has[HATS] || fx->has[PERC])) for (int l = KICK; l <= PERC; ++l) S.lane[(size_t) l] = fx->lane[(size_t) l];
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
        const auto& notes = S.lane[(size_t) l];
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
    // passaggi fra le sezioni del brano
    auto drop = [&tmp] (auto pred) { int k = 0; for (int q = 0; q < tmp.n; ++q) if (! pred (tmp.ev[q])) tmp.ev[k++] = tmp.ev[q]; tmp.n = k; };
    if (role == R_FILL && ! mute[SNARE])
    {   // fill: l'ultimo battito diventa un giro di rullante che cresce, la cassa si ferma
        drop ([] (const Ev& e) { return e.t >= 3.0f && (e.lane == SNARE || e.lane == PERC || (e.lane == KICK && e.t >= 3.25f)); });
        const bool trip = (hsh (seed, 400u, (juce::uint32) absBar) & 1) != 0; const float st = trip ? 1.0f / 6.0f : 0.25f;
        int k = 0; for (float t = 3.0f; t < 4.0f - 1e-3f; t += st, ++k) tmp.add ({ SNARE, 38, juce::jlimit (1, 127, 62 + k * 12), t, st * 0.8f });
    }
    else if (role == R_BUILD)
    {   // salita verso l'hook: rullante a ottavi poi sedicesimi in crescendo, cassa solo sull'uno, tutto si ferma sull'ultimo mezzo battito
        drop ([] (const Ev& e) { return e.lane == SNARE || e.lane == PERC || (e.lane == KICK && e.t > 0.01f); });
        if (! mute[SNARE] || ! mute[KICK]) { int k = 0; for (float t = 0; t < 3.5f - 1e-3f; t += (t < 2.0f ? 0.5f : 0.25f), ++k) tmp.add ({ SNARE, 38, juce::jlimit (1, 127, 50 + k * 5), t, 0.2f }); }
        drop ([] (const Ev& e) { return e.t >= 3.5f; });
    }
    else if (role == R_DROP)
    {   // arrivo: cassa e 808 sull'uno, pieni
        bool k0 = false; for (int q = 0; q < tmp.n; ++q) if (tmp.ev[q].lane == KICK && tmp.ev[q].t < 0.05f) { k0 = true; tmp.ev[q].vel = 124; }
        if (! k0 && ! mute[KICK]) tmp.add ({ KICK, 36, 124, 0.0f, 0.25f });
        for (int q = 0; q < tmp.n; ++q) if (tmp.ev[q].lane == BASS && tmp.ev[q].t < 0.05f) tmp.ev[q].vel = 124;
        if (! mute[PERC]) tmp.add ({ PERC, 49, 108, 0.0f, 2.0f });   // crash sull'arrivo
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
