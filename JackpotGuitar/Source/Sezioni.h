#pragma once
// SEZIONI: intro, strofa, pre, bridge e outro ricavati dal rit (la parte principale del preset, anche corretta a mano).
// Niente si inventa da zero: il giro della sezione nasce dagli accordi del rit, e le note sono quelle del rit lavorate mezza battuta alla volta.
// Una riga di segni dice cosa fare, una lettera per mezza battuta:
//   f  com'e'            a  solo il primo colpo, tenuto     h  meta' delle note, le piu' importanti    c  solo la coda (le ultime due note)
//   .  silenzio          -  tiene quello che c'e'           p  solo l'ultima nota, verso dopo          v  lo stesso ritmo con le note al contrario
//   r  ricamo: tace, poi due-quattro note che portano al colpo dopo, con il profilo del motivo         q  il gesto di prima, un gradino piu' in la'
//   s  la prima meta' del gesto, due volte (sale)           S  il primo quarto del gesto, quattro volte (sale)                x  stacco
#include "GiroTl.h"
#include "GtrEar.h"
#include <set>

namespace gtr
{
enum Sez { SZ_INTRO, SZ_STROFA, SZ_PRE, SZ_RIT, SZ_BRIDGE, SZ_OUTRO, kSez };
inline const char* sezName (int s) { static const char* n[kSez] = { "INTRO", "STROFA", "PRE", "RIT", "BRIDGE", "OUTRO" }; return n[juce::jlimit (0, kSez - 1, s)]; }
inline int sezBars (int s, int ritBars) { static const int b[kSez] = { 4, 8, 4, 0, 8, 4 }; return s == SZ_RIT ? ritBars : b[juce::jlimit (0, kSez - 1, s)]; }
// famiglie di genere: come si costruisce un pezzo
enum Fam { F_TRAP, F_SOUL, F_DANCE, F_SONG, F_CINEMA, kFam };
inline int famOf (int g)
{
    switch (g) { case TRAP: case DRILL: case EMO: case PLUGG: case PHONK: case RAGE: return F_TRAP; case RNB: case NEOSOUL: case GOSPEL: case LOFI: case BOOMBAP: return F_SOUL;
                 case REGGAETON: case AFRO: case FUNK: case LATIN: case HOUSE: case AMAPIANO: case GARAGE: return F_DANCE; case CINEMA: case SPERIMENTALE: return F_CINEMA; default: return F_SONG; }
}
// ------------------------------------------------------------------------------------------------ il giro di ogni sezione
inline Cells giroSez (int sez, const Cells& main, int scale, int v)
{
    if (main.empty() || sez == SZ_RIT) return main; Cells m = expandCells (main, juce::jmax (4.0, cellsLen (main))); const int col = codeCol (m.front().code);
    auto dg = [] (int c) { return codeDeg (c) % 10; }; auto same = [] (int a, int b) { return codeDeg (a) == codeDeg (b); };
    std::vector<int> u; for (auto& c : m) { bool have = false; for (int x : u) have |= same (x, c.code); if (! have) u.push_back (c.code); }
    auto inMain = [&] (int d) { for (int x : u) if (dg (x) == d) return x; return -1; };
    // la casa e' la tonica, se il giro ce l'ha; se no il primo accordo
    const int first = m.front().code, home = inMain (0) >= 0 ? inMain (0) : first;
    // l'accordo che chiede di tornare: quello del giro (V, VII, o il semitono sopra nella frigia), se no quello tipico della scala
    int dom = -1; for (int d : { 4, 6 }) if (dom < 0) dom = inMain (d); if (scale == FRIGIA) dom = inMain (1) >= 0 ? inMain (1) : inMain (6) >= 0 ? inMain (6) : withCol (1, col);
    if (dom < 0) dom = withCol (scale == MAGGIORE || scale == ARMONICA ? 4 : 6, col);
    auto pick = [&] (std::initializer_list<int> pref, std::initializer_list<int> no) { for (int pass = 0; pass < 2; ++pass) for (int d : pref) { const int x = pass == 0 ? inMain (d) : withCol (d, col); if (x < 0) continue; bool bad = false; for (int y : no) bad |= y >= 0 && dg (y) == dg (x); if (! bad) return x; } return home; };
    const int mid = u.size() >= 3 ? u[(size_t) (u.size() / 2)] : u.back();
    const int far = pick ({ 5, 3, 1, 2 }, { home, dom, first }), other = pick ({ 3, 1, 5, 2 }, { home, dom, far, first }), pre1 = pick ({ 3, 5, 1 }, { dom, home }), pre2 = pick ({ 5, 1, 3, 2 }, { dom, home, pre1 });
    auto C = [] (std::initializer_list<std::pair<int, double>> l) { Cells c; for (auto& x : l) c.push_back ({ x.first, x.second, 0 }); return c; };
    switch (sez)
    {
        case SZ_INTRO:  return v % 2 == 0 ? C ({ { first, 8 }, { mid, 8 } }) : expandCells (main, 16);
        case SZ_STROFA: return v % 3 == 1 ? C ({ { first, 8 }, { mid, 8 }, { first, 8 }, { mid, 8 } }) : main;
        case SZ_PRE:    return v % 2 == 0 ? C ({ { pre1, 4 }, { pre2, 4 }, { dom, 8 } }) : C ({ { pre1, 8 }, { dom, 8 } });
        case SZ_BRIDGE: return v % 3 == 0 ? C ({ { far, 8 }, { other, 8 }, { home, 8 }, { dom, 8 } }) : v % 3 == 1 ? C ({ { far, 4 }, { other, 4 }, { home, 4 }, { dom, 4 }, { far, 4 }, { other, 4 }, { dom, 8 } }) : C ({ { other, 8 }, { far, 8 }, { other, 8 }, { dom, 8 } });
        case SZ_OUTRO:  return v % 2 == 0 ? C ({ { home, 8 }, { pre1, 4 }, { home, 4 } }) : C ({ { home, 16 } });
        default: return main;
    }
}
// ------------------------------------------------------------------------------------------------ chi fa cosa (Guitar, Bass, Piano)
inline const char* ruolo (int fam, int sez, int who, int v)
{
    // [famiglia][sezione senza il rit][strumento][variante]
    static const char* R[kFam][5][3][3] = {
        {   // TRAP: nella strofa si toglie, il centro e' della voce
            { { "f.a-f..r", "a-c-a-cr", "f...f..r" }, { "........", ".......p", "a---a--p" }, { "a---a---", "....c---", "a---c---" } },
            { { "f.a-f..cf.a-f..r", "a-c-a-crf.a-f..r", "h.h.a-c-h.h.a-.r" }, { "a-p-a-p-a-p-a-hp", "a---a-p-a---a-hp", "h-p-h-p-h-p-h-fp" }, { "......c.......cr", "a-------a------r", "....c.......c..r" } },
            { { "hhffssSx", "f.f.ssSx", "a-a-ffSx" }, { "a-a-ssSx", "a---a--x", "a-a-a-Sx" }, { "a-a-a-ax", "a---a-sx", "a-a-ssSx" } },
            { { "v-a-v-a-v-a-v-vr", "a---c---a---v--r", "v-v-v-v-f-q-f-qr" }, { "a---a---a---a--p", "................", "a---a---a-a-a-pp" }, { "c-c-c-c-f-c-f-fr", "f-f-f-q-f-f-f-qr", "a---a---c-c-f--r" } },
            { { "f.c-a---", "c.c.a---", "h-c-a---" }, { "a---a---", "a-------", "........" }, { "a---a---", "..c-a---", "h---a---" } } },
        {   // SOUL: il basso resta vivo, gli accordi si asciugano
            { { "...r...r", "a---c--r", "....f..r" }, { ".......p", "........", "a--pa--p" }, { "f-a-f-ar", "h-h-f--r", "a---a--r" } },
            { { "..c...c...c...cr", "a---..c-a---...r", "h...h...h...h..r" }, { "f-hpf-hpf-hpf-fp", "a-p-a-p-a-p-a-fp", "h-h-f-hph-h-f-fp" }, { "h-a-h-a-h-a-h--r", "a-c-a-c-a-c-a-cr", "h---h---h-a-h--r" } },
            { { "a-a-a-ar", "h-h-ffsx", "..c...sx" }, { "f-f-f-Sx", "a-a-ssSx", "f-f-f-ax" }, { "f-f-ssax", "a-a-ffSx", "f-f-f-ar" } },
            { { "v.a.v..rv.a.v.vr", "f-c-f-q-f-c-f-qr", "a---a---v-v-v--r" }, { "a---a-p-a---a-hp", "a---a---a-p-a-fp", "h-p-h-p-v-p-v-fp" }, { "a---a---v-a-v-ar", "c-c-c-c-f-f-f-fr", "v-a-v-a-f-q-f-qr" } },
            { { "...ra---", "c---a---", "h-c-a---" }, { "a-p-a---", "a---a---", "h-p-a---" }, { "h-c-a---", "a---a---", "f-a-a---" } } },
        {   // DANCE: il ritmo resta, si toglie l'armonia; nel bridge si ferma tutto
            { { "hhhhhhff", "f...f...", "hhhhffff" }, { "........", "....h.h.", "a-a-hhhh" }, { "a---a---", "....a---", "a---c--r" } },
            { { "f.f.f.f.f.f.f.fr", "h.h.h.h.h.h.h.hr", "f...f...f...f..r" }, { "ffffffffffffffff", "f.f.f.fff.f.f.ff", "hhffhhffhhffhhff" }, { "a-------a------r", "..c...c...c...cr", "h---....h------r" } },
            { { "ffffssSx", "hhffssSx", "f.f.ssSx" }, { "a-a-...x", "f.f.ssSx", "ffffffSx" }, { "a-a-ssSx", "ffffssSx", "a---a-sx" } },
            { { "a---c---v---v--r", "................", "f-..f-..f-v-f-vr" }, { "........a---a--p", "a---a---a---a--p", "........h-h-hhff" }, { "a---a---h-h-h-hr", "f-c-f-c-f-q-f-qr", "v---v---f-v-f-vr" } },
            { { "h.h.h.a-", "f.f.a---", "h...h---" }, { "ffffa---", "hhhha---", "a---a---" }, { "a---a---", "h---a---", "..c-a---" } } },
        {   // CANZONE (pop, rock, folk...): la figura tiene il pezzo, il resto entra un po' alla volta
            { { "f-h-f-fr", "a-c-a-cr", "h-h-f-fr" }, { "........", "a---a---", ".......p" }, { "....a---", "a---c--r", "........" } },
            { { "fhfhfhfhfhfhfhfr", "h-h-h-h-h-h-h-hr", "a-c-a-c-a-c-a-cr" }, { "a-a-a-aph-a-a-ap", "a---a---a-a-a-ap", "h-h-h-hph-h-h-hp" }, { "........a---a---", "a---a---a---a--r", "......c.......cr" } },
            { { "ffffssSx", "a-a-ffSx", "hhffffsx" }, { "a-a-ssSx", "ffffssSx", "a---a-Sx" }, { "a-a-ssax", "h-h-ffSx", "a---a-ax" } },
            { { "v-v-v-v-v-v-v-vr", "a---a---f-q-f-qr", "h-v-h-v-h-v-h-vr" }, { "a---a---a---a--p", "........a---a--p", "h-p-h-p-h-p-h-fp" }, { "c-c-f-frc-c-f-fr", "a---a---v-f-v-fr", "f-q-f-q-f-q-f-qr" } },
            { { "f-h-a---", "h-c-a---", "f-c-a---" }, { "a---a---", "a-------", "h---a---" }, { "h-a-a---", "a---a---", "..c-a---" } } },
        {   // CINEMA: nasce dal silenzio, cresce per strati
            { { "a-----.c", "....c---", "a---a--r" }, { "........", "a-------", "....a---" }, { "c---c---", "a---c--r", "f-..a---" } },
            { { "....r.......r..r", "a---c---a---c--r", "h---h---h---h--r" }, { "a---a---a---a--p", "a-------a-------", "h---h---h---h--p" }, { "h-h-h-h-h-h-h-hr", "f-..f-..f-c-f-cr", "a-c-a-c-a-c-a-cr" } },
            { { "a-a-ssax", "h-h-ffSx", "a---a-ax" }, { "a-a-a-a-", "a-a-ssSx", "a---a--x" }, { "ffffssSx", "h-h-ffSx", "a-a-ssax" } },
            { { "v-a-v-a-v-v-v-vr", "a---a---v-a-v-ar", "c---c---f-q-f-qr" }, { "a---a---a---a---", "a-a-a-a-a-a-a-ap", "................" }, { "f-v-f-vrf-v-f-vr", "c-c-c-c-f-f-f-fr", "f-q-f-q-v-q-v-qr" } },
            { { "c---a---", "a---a---", "..c-a---" }, { "a---a---", "a-------", "........" }, { "h-c-a---", "c-c-a---", "a---a---" } } } };
    const int s = sez > SZ_RIT ? sez - 1 : sez; return R[juce::jlimit (0, kFam - 1, fam)][juce::jlimit (0, 4, s)][juce::jlimit (0, 2, who)][((v % 3) + 3) % 3];
}
// RIT variato: le battute dispari restano (e' il ritornello), le risposte cambiano davvero
inline const char* ruoloRit (int who, int v)
{
    static const char* G[8] = { "ffffffvrffqfffvr", "fffvffffffqqfffr", "ffhfffvrffvfffqr", "fffqffvvfffqffsr", "ffvffffrffhfffqr", "ffsfffqrffsfffvr", "fhfvfhfrfhfvfqfr", "ffffffqqffvvfffr" };
    static const char* B[8] = { "fffffffpffffffvp", "fffvffffffffffhp", "ffhpfffpffhpfffp", "fffffffvfffpfffv", "ffffffhpffvffffp", "fffpffffffvffffp", "fhffffffffffffvv", "ffffffvpfffffffp" };
    const int k = ((v - 1) % 8 + 8) % 8; return who == W_BASS ? B[k] : who == W_PIANO ? G[(k + 3) % 8] : G[k];
}
// ------------------------------------------------------------------------------------------------ attrezzi
struct SzIn { int sez = SZ_STROFA, who = W_GUITAR, key = 0, scale = 0, lo = 40, hi = 88; juce::uint32 seed = 1; int rip = 0; std::vector<int> motivo; };   // motivo: le prime note alte del rit; rip: quante volte la sezione e' gia' passata
inline int slotIn (const Part& P, double t) { int i = 0; while (i + 1 < (int) P.chordAt.size() && t + 1e-6 >= P.chordAt[(size_t) i + 1]) ++i; return i; }
inline double slotFine (const Part& P, int i) { return i + 1 < (int) P.chordAt.size() ? P.chordAt[(size_t) i + 1] : P.len(); }
inline bool toneOf (const Part& P, int s, int m) { if (s < 0 || s >= (int) P.chords.size()) return false; for (int t : P.chords[(size_t) s].tones) if (((t % 12) + 12) % 12 == ((m % 12) + 12) % 12) return true; return false; }
inline bool okIn (const Part& P, const std::array<bool, 12>& ss, int s, int m) { return toneOf (P, s, m) || (ss[(size_t) (((m % 12) + 12) % 12)] && ! (s < (int) P.chords.size() && P.chords[(size_t) s].borrowed)); }
inline int passo (const Part& P, const std::array<bool, 12>& ss, int s, int m, int k) { const int d = k < 0 ? -1 : 1; for (int q = 0; q < std::abs (k); ++q) for (int g = 0; g < 5; ++g) { m += d; if (okIn (P, ss, s, m)) break; } return m; }
// gruppi di note suonate insieme
struct Gesto { std::vector<int> e; double t = 0, len = 0; int top = 0; float vel = 0, peso = 0; bool cambio = false; };
inline std::vector<Gesto> gesti (const Part& P)
{
    std::vector<Gesto> g; std::map<int, int> gm; for (int i = 0; i < (int) P.ev.size(); ++i) { const auto& e = P.ev[(size_t) i]; int c = -1; if (e.grp > 0) { auto it = gm.find (e.grp); if (it != gm.end() && e.beat - g[(size_t) it->second].t < 0.6) c = it->second; } if (c < 0 && ! g.empty() && e.beat - g.back().t < 0.07) c = (int) g.size() - 1; if (c < 0) { c = (int) g.size(); g.push_back ({}); g.back().t = e.beat; } auto& G = g[(size_t) c]; G.e.push_back (i); G.top = juce::jmax (G.top, e.mute ? 0 : e.note); G.vel = juce::jmax (G.vel, e.vel); G.len = juce::jmax (G.len, e.len); if (e.grp > 0) gm[e.grp] = c; }
    std::stable_sort (g.begin(), g.end(), [] (const Gesto& a, const Gesto& b) { return a.t < b.t; });
    for (size_t i = 0; i < g.size(); ++i)
    {
        auto& G = g[i]; const int k = (int) std::lround (G.t * 4.0); const double nx = i + 1 < g.size() ? g[i + 1].t : P.len(); for (double c : P.chordAt) G.cambio |= std::abs (G.t - c) < 0.12;
        G.peso = (k % 16 == 0 ? 4.0f : k % 8 == 0 ? 3.0f : k % 4 == 0 ? 2.0f : k % 2 == 0 ? 1.0f : 0.0f) + (G.cambio ? 3.0f : 0.0f) + (float) juce::jmin (2.0, nx - G.t) * 0.9f + (G.vel - 0.6f) * 3.0f; if (i > 0 && i + 1 < g.size() && G.top > g[i - 1].top && G.top >= g[i + 1].top) G.peso += 0.9f; if (P.ev[(size_t) G.e[0]].mute) G.peso -= 4.0f;
    }
    return g;
}
// il motivo: le prime note alte del rit, fino al primo respiro (due battute al massimo)
inline std::vector<int> motivoDi (const Part& rit)
{
    std::vector<int> m; double last = -1; for (auto& g : gesti (rit)) { if (g.t > 8 || m.size() >= 6 || g.top <= 0) { if (g.top <= 0) continue; break; } if (m.size() >= 3 && g.t - last > 1.4) break; m.push_back (g.top); last = g.t; } return m;
}
// lo stesso canto sugli accordi di un altro giro: stesso ritmo, ogni nota va su quella piu' vicina che ci sta
inline void rimetti (Ev& e, const Part& from, int sFrom, const Part& to, int sTo, const std::array<bool, 12>& ss)
{
    const bool ct = toneOf (from, sFrom, e.note); if (ct ? toneOf (to, sTo, e.note) : okIn (to, ss, sTo, e.note)) return; for (int d = 1; d < 8; ++d) for (int s : { 1, -1 }) { const int m = e.note + s * d; if (ct ? toneOf (to, sTo, m) : okIn (to, ss, sTo, m)) { e.note = m; return; } }
}
inline Part riarmonizza (const Part& rit, const Part& target, const std::array<bool, 12>& ss, bool basso)
{
    Part O = target; O.ev.clear(); O.bend.clear(); O.chokes.clear(); const double L = O.len(), R = rit.len(); int gg = 0;
    for (double off = 0; off < L - 0.01; off += R, ++gg)
        for (auto e : rit.ev)
        {
            const int a = slotIn (rit, juce::jmin (R - 0.01, e.beat + 0.05)); e.beat += off; if (e.beat >= L - 0.02) continue; const int b = slotIn (O, e.beat + 0.05); if (e.grp > 0) e.grp += gg * 5000;
            if ((basso || e.note < 55) && a < (int) rit.chords.size() && ((e.note - rit.chords[(size_t) a].root) % 12 + 12) % 12 == 0) { int d = ((O.chords[(size_t) b].root - e.note) % 12 + 12) % 12; if (d > 6) d -= 12; e.note += d; } else rimetti (e, rit, a, O, b, ss);
            e.slot = b; e.len = juce::jmin (e.len, juce::jmax (0.1, slotFine (O, b) - e.beat + 0.25)); O.ev.push_back (e);
        }
    return O;
}
// ripete (o taglia) una parte su un altro numero di battute
inline Part ripeti (const Part& p, int bars)
{
    Part O = p; O.bars = bars; O.ev.clear(); O.bend.clear(); O.chokes.clear(); O.chords.clear(); O.voic.clear(); O.chordAt.clear(); const double L = bars * 4.0, R = p.len(); int gg = 0, base = 0;
    for (double off = 0; off < L - 0.01; off += R, ++gg)
    {
        for (size_t i = 0; i < p.chordAt.size() && i < p.chords.size(); ++i) if (off + p.chordAt[i] < L - 0.01) { O.chordAt.push_back (off + p.chordAt[i]); O.chords.push_back (p.chords[i]); O.voic.push_back (i < p.voic.size() ? p.voic[i] : Voicing()); }
        for (auto e : p.ev) { e.beat += off; if (e.beat >= L - 0.02) continue; e.len = juce::jmin (e.len, L - e.beat - 0.005); e.slot += base; if (e.grp > 0) e.grp += gg * 5000; O.ev.push_back (e); }
        for (auto b : p.bend) { b.beat += off; if (b.beat < L) O.bend.push_back (b); } for (auto c : p.chokes) { c.beat += off; if (c.beat < L) O.chokes.push_back (c); } base = (int) O.chords.size();
    }
    return O;
}
// ------------------------------------------------------------------------------------------------ la lavorazione
template <class Place> Part lavora (const Part& B, const char* role, const SzIn& in, Place place)
{
    Part O = B; O.ev.clear(); O.bend.clear(); O.chokes.clear(); const auto ss = scaleSet (in.key, in.scale); const auto G = gesti (B); const int H = B.bars * 2, RL = (int) std::strlen (role); const double L = B.len(); int grp = 200000; Rng rng (in.seed * 2654435u + (juce::uint32) in.sez * 977u + (juce::uint32) in.who * 131u);
    std::vector<char> code ((size_t) H, 'f'); for (int h = 0; h < H; ++h) code[(size_t) h] = role[h % RL];
    // la seconda volta non e' uguale alla prima: qualche vuoto si riempie, un'altra risposta
    if (in.rip > 0) { int k = 0; for (int h = 1; h < H; ++h) if (code[(size_t) h] == '.' && ++k % 3 == (in.rip % 3) && in.sez == SZ_STROFA) code[(size_t) h] = in.who == W_BASS ? 'p' : 'c'; }
    std::vector<std::vector<int>> byH ((size_t) H); for (int i = 0; i < (int) G.size(); ++i) byH[(size_t) juce::jlimit (0, H - 1, (int) std::floor ((G[(size_t) i].t + 0.1) / 2.0))].push_back (i);
    const bool terz = [&] { int t = 0, n = 0; for (auto& g : G) { const double f = std::fmod (g.t, 1.0); ++n; t += std::abs (f - 1.0 / 3) < 0.05 || std::abs (f - 2.0 / 3) < 0.05; } return n > 0 && t * 4 > n; }();
    // energia della sezione
    auto forza = [&] (double t) { const float x = (float) (t / L); switch (in.sez) { case SZ_INTRO: return 0.8f + 0.12f * x; case SZ_STROFA: return in.rip > 0 ? 0.93f : 0.88f; case SZ_PRE: return 0.84f + 0.22f * x; case SZ_BRIDGE: return 0.84f + 0.12f * x; case SZ_OUTRO: return 0.92f - 0.32f * x; default: return 1.0f; } };
    auto put = [&] (int gi, double at, double len, float vm, bool soloAlta = false)
    {   // un gesto messo in un altro punto; len < 0: la sua lunghezza
        const auto& g = G[(size_t) gi]; ++grp; const int sl = slotIn (O, at + 0.05); for (int i : g.e) { auto e = B.ev[(size_t) i]; if (soloAlta && e.note != g.top) continue; const int s0 = e.slot; e.beat = juce::jmax (0.0, at + (e.beat - g.t)); if (e.beat >= L - 0.02) continue; if (len > 0) e.len = e.mute ? e.len : len; if (sl != s0) { const int n0 = e.note; rimetti (e, B, s0, O, sl, ss); if (e.note != n0 && ! place (e)) continue; } e.slot = sl; e.len = juce::jmin (e.len, L - e.beat - 0.005); e.vel = juce::jlimit (0.06f, 1.0f, e.vel * vm * forza (at)); if (g.e.size() > 1) e.grp = grp; O.ev.push_back (e); }
    };
    auto fineTenuta = [&] (int h) { int q = h + 1; while (q < H && code[(size_t) q] == '-') ++q; return q * 2.0; };
    for (int h = 0; h < H; ++h)
    {
        const auto& my = byH[(size_t) h]; const double t0 = h * 2.0; const char c = code[(size_t) h]; const int n = (int) my.size(); if (c == '.' || c == '-' || c == 'x' || c == 'r') continue;
        // un gesto che comincia a meta' di un altro accordo resta al suo posto: qui si sceglie solo quali tenere
        if (c == 'f') { for (int i : my) put (i, G[(size_t) i].t, -1, 1.0f); }
        else if (c == 'a')
        {   // se li' il rit tace, vale il gesto piu' vicino: ma solo se da un po' non si sente niente (la sezione non resta muta)
            int b = n > 0 ? my[0] : -1; if (n == 0) { double ult = -9; for (auto& e : O.ev) ult = juce::jmax (ult, e.beat + e.len); if (t0 - ult < 3.0 && in.sez != SZ_OUTRO) continue; double bd = 1e9; for (int i = 0; i < (int) G.size(); ++i) if (! B.ev[(size_t) G[(size_t) i].e[0]].mute) { const double d = std::abs (G[(size_t) i].t - t0) + (G[(size_t) i].t < t0 ? 1.0 : 0.0); if (d < bd) { bd = d; b = i; } } if (b < 0) continue; put (b, t0, juce::jmax (0.4, juce::jmin (fineTenuta (h), slotFine (O, slotIn (O, t0 + 0.05))) - t0 - 0.04), 1.0f); continue; }
             const double at = G[(size_t) b].t - t0 < 1.01 ? G[(size_t) b].t : t0; const double e1 = juce::jmin (fineTenuta (h), slotFine (O, slotIn (O, at + 0.05)) + (h + 1 < H && code[(size_t) h + 1] == '-' ? 0.0 : 0.0)); put (b, at, juce::jmax (0.4, e1 - at - 0.04), 1.0f); }
        else if (c == 'h') { std::vector<int> o = my; std::stable_sort (o.begin(), o.end(), [&] (int x, int y) { return G[(size_t) x].peso > G[(size_t) y].peso; }); o.resize ((size_t) juce::jmax (n > 0 ? 1 : 0, (n + 1) / 2)); std::sort (o.begin(), o.end()); for (size_t k = 0; k < o.size(); ++k) { const auto& g = G[(size_t) o[k]]; const double nx = k + 1 < o.size() ? G[(size_t) o[k + 1]].t : juce::jmin (fineTenuta (h), t0 + 2.0); put (o[k], g.t, juce::jmax (g.len, juce::jmin (nx - g.t - 0.03, g.len * 2.0)), 1.0f); } }
        else if (c == 'c') { std::vector<int> o; for (int i : my) if (! B.ev[(size_t) G[(size_t) i].e[0]].mute) o.push_back (i); const int k0 = juce::jmax (0, (int) o.size() - (o.size() > 3 ? 3 : 2)); for (int k = k0; k < (int) o.size(); ++k) { const bool last = k + 1 == (int) o.size(); const auto& g = G[(size_t) o[(size_t) k]]; put (o[(size_t) k], g.t, last ? juce::jmax (g.len, juce::jmin (1.8, fineTenuta (h) - g.t - 0.05)) : -1, last ? 0.92f : 1.0f, in.who != W_BASS && g.e.size() > 2); } }
        else if (c == 'p') { int b = -1; for (int i : my) if (! B.ev[(size_t) G[(size_t) i].e[0]].mute && G[(size_t) i].t >= t0 + 0.9) b = i; if (b >= 0) put (b, G[(size_t) b].t, -1, 0.95f); else if (n > 0 && in.who == W_BASS) put (my[0], t0 + 1.5, 0.45, 0.9f); }
        else if (c == 'v')
        {   // stesso ritmo, note al contrario; il basso dell'accordo resta dov'e'
            std::vector<int> o; for (int i : my) if (! B.ev[(size_t) G[(size_t) i].e[0]].mute) o.push_back (i); const int m = (int) o.size(); if (m < 3) { for (int i : my) put (i, G[(size_t) i].t, -1, 1.0f); continue; }
            const auto& g0 = G[(size_t) o[0]]; const bool fermo = in.who == W_BASS || g0.cambio || g0.e.size() > 1; int s = fermo ? 1 : 0; if (fermo) put (o[0], g0.t, -1, 1.0f);
            for (int k = s; k < m; ++k) { const auto& dst = G[(size_t) o[(size_t) k]]; put (o[(size_t) (m - 1 - (k - s))], dst.t, juce::jmax (0.1, dst.len), 1.0f); }
        }
        else if (c == 'q')
        {   // progressione: il gesto della mezza battuta prima, spostato di un gradino
            const auto& pr = byH[(size_t) juce::jmax (0, h - (h % 2 == 1 ? 1 : 2))]; const double d = h % 2 == 1 ? 2.0 : 4.0; const int dir = in.motivo.size() > 1 && in.motivo.back() > in.motivo.front() ? 1 : -1; if (pr.empty()) { for (int i : my) put (i, G[(size_t) i].t, -1, 1.0f); continue; }
            for (int i : pr) { const size_t a = O.ev.size(); put (i, G[(size_t) i].t + d, -1, 1.0f); if (G[(size_t) i].e.size() <= 2 && O.ev.size() > a && ! (in.who == W_BASS && G[(size_t) i].t < pr[0])) for (size_t z = a; z < O.ev.size(); ++z) { auto& e = O.ev[z]; if (e.mute || e.note != G[(size_t) i].top + (e.note - G[(size_t) i].top)) continue; if (e.note < 48 && in.who != W_BASS) continue; const int n0 = e.note, m = passo (O, ss, e.slot, e.note, dir); if (m >= in.lo - 2 && m <= in.hi + 2 && (e.len < 0.9 || toneOf (O, e.slot, m))) { e.note = m; if (! place (e)) e.note = n0; } } }
        }
        else if (c == 's' || c == 'S')
        {   // la cella iniziale che si ripete piu' stretta e cresce
            const double u = c == 's' ? 1.0 : 0.5; const int rep = c == 's' ? 2 : 4; std::vector<int> cell; for (int i : my) if (G[(size_t) i].t < t0 + u - 0.06 && ! B.ev[(size_t) G[(size_t) i].e[0]].mute) cell.push_back (i); if (cell.empty() && n > 0) cell.push_back (my[0]); if (cell.empty()) for (int q = h; q-- > 0 && cell.empty();) if (! byH[(size_t) q].empty()) cell.push_back (byH[(size_t) q][0]); if (cell.empty()) continue; const double b0 = cell.size() == 1 ? G[(size_t) cell[0]].t : std::floor ((G[(size_t) cell[0]].t + 0.06) / u) * u;
            for (int r = 0; r < rep; ++r) for (size_t k = 0; k < cell.size(); ++k) { const auto& g = G[(size_t) cell[k]]; const double at = t0 + r * u + (g.t - b0); put (cell[k], at, juce::jmin (g.len, u - (g.t - b0) - 0.02), 0.9f + 0.12f * (float) r / (float) rep); }
        }
    }
    // un rit molto rado puo' non avere niente dove la sezione vorrebbe suonare: un gesto tenuto c'e' comunque
    if (O.ev.empty() && ! G.empty()) for (int h = 0; h < H; ++h) if (std::strchr ("ahcfpv", code[(size_t) h]) != nullptr) { int b = 0; while (b + 1 < (int) G.size() && B.ev[(size_t) G[(size_t) b].e[0]].mute) ++b; put (b, h * 2.0, juce::jmax (1.5, juce::jmin (6.0, slotFine (O, slotIn (O, h * 2.0 + 0.05)) - h * 2.0 - 0.05)), 1.0f); break; }
    // stacco: tutto si ferma, anche quello che stava suonando
    for (int h = 0; h < H; ++h) if (code[(size_t) h] == 'x') for (auto& e : O.ev) if (e.beat < h * 2.0 && e.beat + e.len > h * 2.0) e.len = juce::jmax (0.05, h * 2.0 - e.beat - 0.01);
    // chi suona e poi trova silenzio respira: la coda non copre il vuoto per piu' di mezza battuta
    for (auto& e : O.ev) { const int h = juce::jlimit (0, H - 1, (int) (e.beat / 2.0)); if (code[(size_t) h] != 'a' && code[(size_t) h] != 'c' && h + 1 < H && (code[(size_t) h + 1] == '.' || code[(size_t) h + 1] == 'r')) e.len = juce::jmin (e.len, (h + 1) * 2.0 + 1.0 - e.beat); }
    // ricami: poche note che portano al colpo dopo. Il profilo e' quello del motivo del rit
    std::stable_sort (O.ev.begin(), O.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; }); std::vector<Ev> nuove;
    for (int h = 0; h < H; ++h)
    {
        if (code[(size_t) h] != 'r') continue; const double t1 = (h + 1) * 2.0, g = terz ? 1.0 / 3.0 : in.who == W_BASS && rng.p (0.5f) ? 0.5 : 0.25; auto next = [&] (double t) { double bt = 1e9; int m = -1; for (auto& e : O.ev) if (! e.mute && e.beat >= t - 0.05 && e.beat <= juce::jmin (bt + 0.12, t + 4.0)) { if (e.beat < bt - 0.12) { bt = e.beat; m = e.note; } else m = in.who == W_BASS ? juce::jmin (m, e.note) : juce::jmax (m, e.note); } return m; };
        int target = next (t1 >= L - 0.05 ? 0.0 : t1); if (target < 0 && ! in.motivo.empty()) target = in.motivo[0]; if (target < 0) continue; const int st = slotIn (O, juce::jmin (L - 0.01, t1 - 0.1));
        std::vector<int> run; const int kind = rng.i (4), n = in.who == W_BASS ? 2 + (g < 0.3 && rng.p (0.4f)) : 3 + (kind != 2 && g < 0.3 && rng.p (0.45f));
        if (kind == 0) for (int k = n; k >= 1; --k) run.push_back (passo (O, ss, st, target, -k)); else if (kind == 1) for (int k = n; k >= 1; --k) run.push_back (passo (O, ss, st, target, k));
        else if (kind == 2 || in.motivo.size() < 3) { run = { passo (O, ss, st, target, 1), okIn (O, ss, st, target) ? target : passo (O, ss, st, target, 2), passo (O, ss, st, target, -1) }; run.resize ((size_t) juce::jmin (n, 3)); }
        else { const int m0 = in.motivo[(size_t) juce::jmin ((int) in.motivo.size(), n) - 1]; for (int k = 0; k < n && k < (int) in.motivo.size(); ++k) { int d = in.motivo[(size_t) k] - m0; while (d > 7) d -= 12; while (d < -7) d += 12; int m = target + d; if (! okIn (O, ss, st, m)) m = passo (O, ss, st, m, d > 0 ? -1 : 1); run.push_back (m); } if (run.back() == target) run.back() = passo (O, ss, st, target, -1); }
        ++grp; const int N = (int) run.size(); for (int k = 0; k < N; ++k) { int m = run[(size_t) k]; while (m > in.hi) m -= 12; while (m < in.lo) m += 12; Ev e; e.beat = t1 - (N - k) * g; e.len = g * 0.95; e.note = m; e.vel = juce::jlimit (0.1f, 1.0f, (0.5f + 0.07f * (float) k) * juce::jmax (0.8f, forza (e.beat))); e.slot = slotIn (O, e.beat + 0.02); e.layer = in.who == W_PIANO ? 1 : 0; e.art = in.who == W_GUITAR && k > 0 ? 1 : 0; if (! okIn (O, ss, e.slot, m)) { e.note = passo (O, ss, e.slot, m, 1); } if (place (e)) nuove.push_back (e); }
    }
    for (auto& e : nuove) { if (in.who == W_BASS) for (auto& x : O.ev) if (x.beat < e.beat && x.beat + x.len > e.beat) x.len = juce::jmax (0.05, e.beat - x.beat - 0.01); O.ev.push_back (e); }
    // i bend e i colpi secchi restano solo dove la battuta e' intera
    for (auto& b : B.bend) if (code[(size_t) juce::jlimit (0, H - 1, (int) (b.beat / 2))] == 'f') O.bend.push_back (b); if (! O.bend.empty() && O.bend.back().semis != 0) O.bend.push_back ({ juce::jmin (L - 0.02, O.bend.back().beat + 0.2), 0.0f, O.bend.back().str });
    for (auto& k : B.chokes) if (code[(size_t) juce::jlimit (0, H - 1, (int) (k.beat / 2))] == 'f') O.chokes.push_back (k);
    std::stable_sort (O.ev.begin(), O.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; }); return O;
}
// ------------------------------------------------------------------------------------------------ la forma della canzone
using Forma = std::vector<std::pair<int, int>>;   // sezione, battute
inline Forma formaDi (int fam)
{
    switch (fam)
    {
        case F_TRAP:   return { { SZ_INTRO, 4 }, { SZ_STROFA, 16 }, { SZ_RIT, 8 }, { SZ_STROFA, 16 }, { SZ_PRE, 4 }, { SZ_RIT, 8 }, { SZ_BRIDGE, 8 }, { SZ_RIT, 8 }, { SZ_OUTRO, 4 } };
        case F_DANCE:  return { { SZ_INTRO, 8 }, { SZ_STROFA, 16 }, { SZ_PRE, 4 }, { SZ_RIT, 16 }, { SZ_BRIDGE, 8 }, { SZ_PRE, 4 }, { SZ_RIT, 16 }, { SZ_OUTRO, 4 } };
        case F_CINEMA: return { { SZ_INTRO, 4 }, { SZ_STROFA, 8 }, { SZ_PRE, 4 }, { SZ_RIT, 8 }, { SZ_BRIDGE, 8 }, { SZ_RIT, 8 }, { SZ_OUTRO, 4 } };
        default:       return { { SZ_INTRO, 4 }, { SZ_STROFA, 16 }, { SZ_PRE, 4 }, { SZ_RIT, 8 }, { SZ_STROFA, 8 }, { SZ_PRE, 4 }, { SZ_RIT, 8 }, { SZ_BRIDGE, 8 }, { SZ_RIT, 8 }, { SZ_OUTRO, 4 } };
    }
}
inline juce::String scriviForma (const Forma& f) { juce::StringArray s; for (auto& x : f) s.add (juce::String (x.first) + ":" + juce::String (x.second)); return s.joinIntoString (" "); }
inline Forma leggiForma (const juce::String& s) { Forma f; for (auto& t : juce::StringArray::fromTokens (s, " ", "")) if (t.containsChar (':') && f.size() < 24) f.push_back ({ juce::jlimit (0, kSez - 1, t.getIntValue()), juce::jlimit (1, 32, t.fromFirstOccurrenceOf (":", false, false).getIntValue()) }); return f; }
}
