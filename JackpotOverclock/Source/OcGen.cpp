#include "OcGen.h"
#include "JpGroove.h"
#include <string>
#include <deque>

namespace joc
{
namespace
{
// scheletri: 16 caratteri. x colpo, X accento, g fantasma, r raffica x2, t x3, R x4, . pausa
struct Def
{
    const char* name; int bpm, groove, scale;
    std::vector<const char*> kick, snare, clap, hat, ohat, perc, b808;   // b808 vuoto: segue la cassa
    float roll;        // probabilita' di raffiche sugli hat
    int percLen;       // 0: 16, altrimenti lunghezza polimetrica tipica
};
// groove: 0 dritto 1 swing16 2 dilla 3 trap 4 drill 5 ukg 6 footwork 7 phonk 8 rage 9 boombap
const Def baseDefs[20] = {
    { "TRAP", 140, 3, 0, { "x.....x...x.....", "x..x......x.....", "x.....x.x.....x.", "x......x..x...x." }, { "........X......." }, { "........x.......", "................" },
      { "xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x.", "xxx.xxx.xxx.xx.x" }, { "......x.........", "................" }, { "...x.......x....", "..........x....x" }, {}, 0.6f, 0 },
    { "DRILL UK", 142, 4, 1, { "x......x.x......", "x.....x...x..x..", "x......x...x...." }, { "........X..x....", "........X......x" }, { "........x.......", "................" },
      { "x..x..x..x..x.x.", "x..x..x...x..x..", "x.xx..x.x.xx..x." }, { "................", "......x........." }, { "..x.......x.....", "....x........x.." }, {}, 0.35f, 0 },
    { "NY DRILL", 144, 4, 1, { "x.....x..x......", "x......x..x..x..", "x..x.......x...." }, { "........X..x....", "....x.......X..." }, { "........x..x....", "................" },
      { "x..x..x..x..x.x.", "x.xx..x..x.xx.x." }, { "................" }, { "...x......x..x..", "......x.....x..." }, { "x.....x..x....x.", "x......x.x...x.." }, 0.4f, 0 },
    { "RAGE", 160, 8, 1, { "x.......x.......", "x.....x...x.....", "x..x....x..x...." }, { "........X.......", "....X.......X..." }, { "........x.......", "....x.......x..." },
      { "xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x." }, { "................", "..x...x...x...x." }, { "x...x...x...x...", "................" }, { "x...............", "x.......x......." }, 0.75f, 0 },
    { "PHONK", 130, 7, 1, { "x.....x...x.....", "x...x...x...x...", "x..x..x...x..x.." }, { "....X.......X...", "........X......." }, { "....x.......x...", "................" },
      { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" }, { "..x...x...x...x.", "................" }, { "x.x.xx.x.x.xx.x.", "x..x.x..x.x..x.x" }, {}, 0.3f, 0 },
    { "MEMPHIS", 140, 7, 1, { "x..x..x...x..x..", "x..x......x....." }, { "....X.......X...", "........X......." }, { "....x.......x...", "................" },
      { "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx" }, { "................" }, { "x.x.xx.x.x.xx.x.", "..x...x...x...x." }, {}, 0.2f, 0 },
    { "BOOM BAP", 90, 9, 0, { "x......x.x......", "x.x.......x..x..", "x......xx.....x." }, { "....X.......X...", "....X..g....X..g" }, { "................", "....x.......x..." },
      { "x.x.x.x.x.x.x.x.", "x.xxx.x.x.xxx.x." }, { "......x.......x.", "..............x." }, { "...........x....", "................" }, {}, 0.0f, 0 },
    { "LO-FI", 80, 2, 3, { "x......x..x.....", "x.......x.x....." }, { "....X..g....X...", "....X.......X..g" }, { "................" },
      { "x.x.x.x.x.x.x.x.", "x...x.x.x...x.x." }, { "..............x." }, { "..........x.....", "................" }, {}, 0.0f, 0 },
    { "JERSEY CLUB", 140, 3, 0, { "x..x..x.x...x...", "x..x..x.x.x.x..." }, { "....X.......X...", "....x..x....x..x" }, { "....x..x.x..x...", "....X.......X.xx" },
      { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" }, { "..x...x...x...x." }, { "x..x..x.x..x..x.", "...x..x....x..x." }, {}, 0.2f, 0 },
    { "FOOTWORK", 160, 6, 4, { "x..x..x...x..x..", "x..x..x..x..x..x", "x.....x..x..x..." }, { "....X.......X...", "............X..." }, { "....x.......x..x", "..........x..x.." },
      { "x..x..x..x..x..x", "xx.xx.xx.xx.xx.x" }, { "................" }, { "x..x..x.x..x..x.", "..x..x..x..x..x." }, {}, 0.45f, 12 },
    { "UK GARAGE", 132, 5, 3, { "x.....x...x.....", "x......x.x......", "x.........x..x.." }, { "....X.......X...", "....X..g....X..." }, { "....x.......x...", "................" },
      { "..x...x...x...x.", "x.xxx.xxx.xxx.xx" }, { "..x.......x.....", "................" }, { "......x.......x.", "...x.......x...." }, {}, 0.1f, 0 },
    { "AFROBEATS", 105, 9, 5, { "x..x..x...x.....", "x...x...x...x...", "x..x...x.x......" }, { "...x..x....x..x.", "...x..x...x..x.." }, { "................", "....x.......x..." },
      { "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx" }, { "..x.......x....." }, { "x.x..x.x..x.x...", "..x..x..x.x..x.." }, {}, 0.0f, 0 },
    { "AMAPIANO", 113, 1, 3, { "x...x...x...x...", "x...x...x...x..x" }, { "....x.......x...", "...........x...." }, { "....x.......x...", "................" },
      { "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx" }, { "..x...x...x...x." }, { "...x..x.....x...", "x..x...x..x....." }, { "..x..x...x.x..x.", "x.x...x..x...x.x", "...x..x..x.x...." }, 0.0f, 0 },
    { "DEMBOW", 95, 0, 0, { "x...x...x...x...", "x..x....x..x...." }, { "...x..x....x..x.", "...x..x...x...x." }, { "................", "...x..x....x..x." },
      { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" }, { "................" }, { "..x...x...x...x.", "x..x..x...x..x.." }, {}, 0.1f, 0 },
    { "DRUM & BASS", 174, 0, 0, { "x.........x.....", "x.........xx....", "x......x..x....." }, { "....X.......X...", "....X..g.g..X..." }, { "................" },
      { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" }, { "..............x.", "......x........." }, { "...x.......x..x.", "................" }, { "x...............", "x.........x....." }, 0.15f, 0 },
    { "BREAKBEAT", 130, 1, 3, { "x.x.......xx....", "x.x.....x..x...." }, { "....X..x.x..X..x", "....X.......X..g" }, { "................" },
      { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" }, { "..........x....." }, { "......x.......x.", "................" }, {}, 0.1f, 0 },
    { "TECHNO INDUSTRIALE", 132, 0, 1, { "x...x...x...x...", "x...x...x...x..x" }, { "................", "....x.......x..." }, { "....x.......x...", "................" },
      { "xxxxxxxxxxxxxxxx", "..x...x...x...x." }, { "..x...x...x...x." }, { "x.xx.x.xx.x.x.xx", "x..x..x..x..x..." }, { "x...............", "................" }, 0.1f, 7 },
    { "HOUSE", 124, 1, 3, { "x...x...x...x..." }, { "................" }, { "....x.......x..." }, { "xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x." }, { "..x...x...x...x." },
      { "...x.......x....", "......x.......x." }, { "x..x......x.....", "................" }, 0.0f, 0 },
    { "HYPERPOP", 160, 3, 5, { "x.....x...x.....", "x..x..x...x..x.." }, { "....X.......X...", "........X......." }, { "....x.......x...", "........x......." },
      { "xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x." }, { "......x.......x." }, { "x..x..x..x..x..x", "...x.......x...x" }, {}, 0.7f, 0 },
    { "PLUGG", 150, 3, 5, { "x.........x.....", "x.....x...x....." }, { "........X......." }, { "........x.......", "................" },
      { "x.x.x.x.x.x.x.x.", "x...x.x.x...x.x." }, { "................" }, { "..x.......x.....", "......x.......x." }, { "x.....x...x..x..", "x..x......x...x." }, 0.15f, 0 },
};
// i groove del Sampler che Overclock non aveva: convertiti al suo formato (o = fantasma, hat trap e drill tradotti)
const std::vector<Def>& defs()
{
    static std::vector<Def> D = []
    {
        std::vector<Def> v (std::begin (baseDefs), std::end (baseDefs));
        static std::deque<std::string> store;   // deque: gli indirizzi delle righe restano fermi
        auto conv = [] (const std::vector<const char*>& rows) { std::vector<const char*> o; for (auto* r : rows)
            { std::string s (r); if (s.empty()) s = "................"; while (s.size() < 16) s += s; s.resize (16);
              for (auto& ch : s) ch = ch == 'o' ? 'g' : ch == '-' ? 'x' : ch; store.push_back (s); o.push_back (store.back().c_str()); } return o; };
        auto has = [&v] (const juce::String& n) { for (auto& d : v) if (juce::String (d.name).equalsIgnoreCase (n)) return true; return false; };
        for (const auto& S : jpg::dstyles())
        {
            juce::String nm = juce::String (S.name).toUpperCase();
            if (has (nm) || nm == "JERSEY") continue;
            store.push_back (nm.toStdString()); const char* name = store.back().c_str();
            const juce::String gg (S.bankGenre);
            Def d { name, 120, 0, 0, {}, {}, {}, {}, {}, {}, {}, S.roll, 0 };
            d.bpm = gg == "Trap" ? 140 : gg == "Drill" ? 142 : gg == "Boom Bap" ? 90 : gg == "Lo-fi" ? 82 : gg == "R&B" ? 95 : gg == "House" ? 124 : gg == "UK Garage" ? 132
                  : gg.startsWith ("Afro") ? 105 : gg == "Amapiano" ? 113 : gg == "Phonk" ? 130 : 120;
            d.groove = S.hatMode == 1 ? 3 : S.hatMode == 2 ? 4 : nm.contains ("DILLA") ? 2 : nm.contains ("GARAGE") ? 5 : S.swing > 56 ? 9 : 0;
            d.scale = nm.contains ("CYBER") || nm.contains ("SPERIMENTALE") || nm.contains ("GLITCH") ? 1 : gg == "R&B" ? 3 : 0;
            d.kick = conv (S.kick);
            const auto back = conv (S.back);
            if (S.backInst == 1) { d.clap = back; d.snare = S.layer > 0.3f ? back : conv ({ "" }); }
            else { d.snare = back; d.clap = S.layer > 0.3f ? back : conv ({ "" }); }
            if (S.hatMode == 1) d.hat = conv ({ "xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x.", "xxx.xxx.xxx.xx.x" });
            else if (S.hatMode == 2) d.hat = conv ({ "x..x..x..x..x.x.", "x.xx..x..x.xx.x." });
            else d.hat = conv (S.hat.empty() ? std::vector<const char*> { "x.x.x.x.x.x.x.x." } : S.hat);
            d.ohat = conv (S.open); d.perc = conv (S.perc);
            if (S.m808 == 2 && ! S.b808.empty()) d.b808 = conv (S.b808);
            v.push_back (d);
        }
        return v;
    }();
    return D;
}
const char* moods[kMoods] = { "SCURO", "AGGRESSIVO", "RIMBALZANTE", "MINIMAL", "IPNOTICO", "CAOTICO", "EPICO" };

void apply (TrackPat& T, const char* pat, int baseVel)
{
    for (int s = 0; s < 16; ++s)
    {
        auto& x = T.s[s]; x = Step(); const char c = pat[s];
        if (c == '.') continue;
        x.on = true; x.vel = baseVel;
        if (c == 'X') { x.acc = true; x.vel = juce::jmin (127, baseVel + 15); }
        if (c == 'g') x.vel = juce::jmax (20, baseVel - 55);
        if (c == 'r') x.rat = 2; if (c == 't') x.rat = 3; if (c == 'R') x.rat = 4;
    }
}
const char* pickOf (const std::vector<const char*>& v, juce::Random& r) { return v.empty() ? "................" : v[(size_t) r.nextInt ((int) v.size())]; }
void euclid (TrackPat& T, int len, int hits, int rot, int vel)
{
    T.len = len; for (auto& s : T.s) s = Step();
    for (int i = 0; i < len; ++i) { const bool on = ((i * hits) % len) < hits; const int p = (i + rot) % len; if (on) { T.s[p].on = true; T.s[p].vel = vel; } }
}
}

int genreCount() { return (int) defs().size(); }
const char* genName (int g) { return defs()[(size_t) juce::jlimit (0, genreCount() - 1, g)].name; }
int genBpm (int g) { return defs()[(size_t) juce::jlimit (0, genreCount() - 1, g)].bpm; }
int genGroove (int g) { return defs()[(size_t) juce::jlimit (0, genreCount() - 1, g)].groove; }
int genScale (int g) { return defs()[(size_t) juce::jlimit (0, genreCount() - 1, g)].scale; }
const char* giroName (int i)
{
    static const char* n[kGiri] = { "NESSUNO", "i  VI  III  VII", "i  VII  VI  VII", "i  iv  VI  v", "i  VI  iv  v", "i  v  VI  iv", "VI  VII  i  i", "i  i  VI  v",
                                    "i  III  VI  VII", "i  iv  VII  III", "i  ii  i  ii (frigia)", "i  iv  i  v" };
    return n[juce::jlimit (0, kGiri - 1, i)];
}
int giroDeg (int giro, int bar)
{
    static const int d[kGiri][4] = { { 0, 0, 0, 0 }, { 0, 5, 2, 6 }, { 0, 6, 5, 6 }, { 0, 3, 5, 4 }, { 0, 5, 3, 4 }, { 0, 4, 5, 3 }, { 5, 6, 0, 0 }, { 0, 0, 5, 4 },
                                     { 0, 2, 5, 6 }, { 0, 3, 6, 2 }, { 0, 1, 0, 1 }, { 0, 3, 0, 4 } };
    return d[juce::jlimit (0, kGiri - 1, giro)][((bar % 4) + 4) % 4];
}
const char* moodName (int m) { return moods[juce::jlimit (0, kMoods - 1, m)]; }

TrackPat genTrack (int t, int g, int m, juce::Random& r)
{
    const auto& D = defs()[(size_t) juce::jlimit (0, genreCount() - 1, g)];
    auto chance = [&r] (float p) { return r.nextFloat() < p; };
    TrackPat T; T.len = 16;
    switch (t)
    {
        case T_KICK: apply (T, pickOf (D.kick, r), 112); T.s[0].acc = true; break;
        case T_SNARE: apply (T, pickOf (D.snare, r), 108); break;
        case T_CLAP: apply (T, pickOf (D.clap, r), 100); break;
        case T_HAT:
        {
            apply (T, pickOf (D.hat, r), 96);
            for (int s = 0; s < 16; ++s) if (T.s[s].on) T.s[s].vel = s % 4 == 0 ? 104 : (s % 2 ? 66 : 84);
            const float roll = D.roll + (m == 1 ? 0.3f : 0.0f) + (m == 5 ? 0.25f : 0.0f) - (m == 3 ? 0.3f : 0.0f);
            for (int k = 0; k < 4; ++k) if (chance (roll * 0.6f)) { const int s = 2 + r.nextInt (14); if (T.s[s].on) T.s[s].rat = r.nextBool() ? 3 : (r.nextBool() ? 2 : 4); }
            break;
        }
        case T_OHAT: apply (T, pickOf (D.ohat, r), 90); break;
        case T_PERC:
        {
            apply (T, pickOf (D.perc, r), 92);
            if (D.percLen > 0 || m == 4) { const int L = D.percLen > 0 ? D.percLen : (r.nextBool() ? 7 : 5); euclid (T, L, juce::jmax (2, L / 2 - 1), r.nextInt (L), 92); }
            break;
        }
        case T_808:
        {
            if (! D.b808.empty()) apply (T, pickOf (D.b808, r), 108);
            else
            {   // segue la cassa (con qualche nota tolta o aggiunta)
                TrackPat K; apply (K, pickOf (D.kick, r), 108);
                for (int s = 0; s < 16; ++s) { T.s[s] = K.s[s]; T.s[s].acc = false; }
                if (chance (0.5f)) { const int s = 2 + r.nextInt (14); T.s[s].on = true; T.s[s].vel = 100; }
            }
            const int pool[] = { 0, 0, 0, 0, 3, 4, 7, 5, -2 };
            bool first = true;
            for (int s = 0; s < 16; ++s) if (T.s[s].on)
            {
                T.s[s].note = first ? 0 : juce::jmax (0, pool[r.nextInt (9)]); first = false;
                T.s[s].slide = chance (g == 0 || g == 2 || g == 1 || g == 3 || g == 19 ? 0.3f : 0.1f);
                if (m == 2 && chance (0.35f)) T.s[s].note = 7;   // rimbalzo d'ottava
            }
            break;
        }
        case T_FX:
            if (chance (0.5f)) { T.s[15].on = true; T.s[15].vel = 90; }
            if (m == 6 || chance (0.25f)) { T.s[0].on = true; T.s[0].vel = 100; }
            break;
        case T_ACID:
        {
            // linea: celle di 2-4 note ripetute (ipnotico) o frasi libere; registro e direzione dal mood
            const int dens = m == 3 ? 5 : (m == 4 ? 8 : (m == 5 ? 12 : 9));
            const int hi = m == 0 ? 4 : (m == 6 ? 11 : 9);
            int cell[4]; for (auto& c : cell) { const int p[] = { 0, 0, 0, 2, 3, 4, 6, 7, 9 }; c = juce::jmin (hi, p[r.nextInt (9)]); }
            for (int s = 0; s < 16; ++s)
            {
                if (! (s == 0 || chance (dens / 16.0f))) continue;
                auto& x = T.s[s]; x.on = true; x.vel = 100;
                x.note = m == 4 ? cell[s % 2] : cell[r.nextInt (4)];
                if (m == 6 && s >= 12) x.note = juce::jmin (14, x.note + 7);
                x.slide = chance (m == 0 ? 0.4f : 0.25f); x.acc = chance (m == 1 ? 0.5f : 0.28f);
            }
            break;
        }
        default: break;
    }
    // ---------------- il mood deforma lo scheletro
    if (t != T_ACID)
    {
        switch (m)
        {
            case 0: // scuro: meno hat, niente open hat, perc rade, velocita' piu' basse
                if (t == T_HAT) for (int s = 1; s < 16; s += 2) if (chance (0.4f)) T.s[s].on = false;
                if (t == T_OHAT) for (auto& s : T.s) s.on = false;
                if (t == T_PERC) for (auto& s : T.s) if (s.on && chance (0.5f)) s.on = false;
                for (auto& s : T.s) s.vel = (int) (s.vel * 0.85f);
                break;
            case 1: // aggressivo: accenti, cassa in piu', rullante che chiude a raffica
                for (auto& s : T.s) if (s.on && chance (0.4f)) { s.acc = true; s.vel = juce::jmin (127, s.vel + 15); }
                if (t == T_KICK) { const int s = 3 + 2 * r.nextInt (6); T.s[s].on = true; T.s[s].vel = 110; }
                if (t == T_SNARE && chance (0.6f)) { T.s[15].on = true; T.s[15].rat = 4; T.s[15].vel = 90; }
                break;
            case 2: // rimbalzante: controtempi
                if (t == T_KICK || t == T_PERC) { const int s = 3 + 4 * r.nextInt (3); T.s[s].on = true; T.s[s].vel = 95; }
                if (t == T_HAT) for (int s = 0; s < 16; ++s) if (T.s[s].on) T.s[s].vel = s % 2 ? 55 : 110;
                break;
            case 3: // minimal: via meta' dei colpi non accentati
                for (int s = 0; s < 16; ++s) if (T.s[s].on && ! T.s[s].acc && s != 0 && chance (t == T_HAT ? 0.5f : 0.35f)) T.s[s].on = false;
                if (t == T_PERC || t == T_OHAT || t == T_CLAP) for (auto& s : T.s) if (chance (0.6f)) s.on = false;
                break;
            case 4: // ipnotico: hat fermi, open hat in levare
                if (t == T_OHAT) { for (int s = 0; s < 16; ++s) { T.s[s] = Step(); if (s % 4 == 2) { T.s[s].on = true; T.s[s].vel = 85; } } }
                for (auto& s : T.s) s.rat = juce::jmin (s.rat, 2);
                break;
            case 5: // caotico: probabilita', polimetri, raffiche casuali
                for (auto& s : T.s) if (s.on && chance (0.3f)) s.prob = r.nextBool() ? 50 : 75;
                if ((t == T_HAT || t == T_PERC) && chance (0.6f)) { const int Ls[] = { 12, 13, 14, 15, 11 }; T.len = Ls[r.nextInt (5)]; }
                for (auto& s : T.s) if (s.on && chance (0.12f)) s.rat = 2 + r.nextInt (3);
                break;
            case 6: // epico: fx all'inizio, rullata finale che cresce
                if (t == T_SNARE) { for (int s = 12; s < 16; ++s) { T.s[s].on = true; T.s[s].vel = 70 + (s - 12) * 15; T.s[s].rat = s >= 14 ? 4 : 2; } }
                if (t == T_OHAT) { T.s[0].on = true; T.s[0].vel = 110; }
                if (t == T_FX) { T.s[0].on = true; T.s[0].vel = 110; }
                break;
            default: break;
        }
    }
    return T;
}

void mutateTrack (TrackPat& T, int t, juce::Random& r, float amount)
{
    amount = juce::jlimit (0.01f, 1.0f, amount);
    const int n = 1 + juce::roundToInt (amount * 7) + r.nextInt (2);
    // sopra meta': anche la fine della battuta cambia (rullata, stacco o raffica di hat)
    if (amount > 0.5f && r.nextFloat() < amount)
    {
        if (t == T_SNARE && r.nextFloat() < 0.6f) for (int s = 12; s < juce::jmin (16, T.len); ++s) { T.s[s].on = true; T.s[s].vel = 64 + (s - 12) * 14; T.s[s].rat = s >= 14 ? 2 : 1; }
        if (t == T_HAT && r.nextFloat() < 0.6f) { const int s = 8 + r.nextInt (juce::jmax (1, T.len - 8)); if (s < T.len) { T.s[s].on = true; T.s[s].rat = r.nextBool() ? 3 : 4; } }
        if ((t == T_KICK || t == T_808) && r.nextFloat() < 0.35f) for (int s = 14; s < juce::jmin (16, T.len); ++s) T.s[s].on = false;
    }
    for (int k = 0; k < n; ++k)
    {
        const int s = r.nextInt (T.len); auto& x = T.s[s];
        const int what = r.nextInt (4);
        if (what == 0) { if (x.on && s != 0) { const int to = juce::jlimit (0, T.len - 1, s + (r.nextBool() ? 1 : -1)); if (! T.s[to].on) { T.s[to] = x; x = Step(); } } }
        else if (what == 1) { if (! x.on) { x.on = true; x.vel = t == T_HAT || t == T_PERC ? 50 : 80; } }
        else if (what == 2) { if (x.on && (t == T_HAT || t == T_PERC || t == T_SNARE)) x.rat = x.rat == 1 ? (r.nextBool() ? 2 : 3) : 1; }
        else { if (x.on) { if (t == T_ACID || t == T_808) x.note = juce::jlimit (0, 11, x.note + (r.nextBool() ? 1 : -1) * (1 + r.nextInt (2))); else x.vel = juce::jlimit (30, 127, x.vel + r.nextInt (40) - 20); } }
    }
}
}
