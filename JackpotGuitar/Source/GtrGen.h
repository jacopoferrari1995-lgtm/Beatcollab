#pragma once
// Generatore: dal giro di accordi e dalle impostazioni a una parte suonabile (note con corda e tasto, curve di bend).
#include "GtrEngine.h"

#include <map>
namespace gtr
{
struct Rng
{
    juce::uint32 s;
    explicit Rng (juce::uint32 seed) : s (seed * 2654435761u + 0x9e3779b9u) { if (s == 0) s = 1; for (int i = 0; i < 4; ++i) next(); }
    juce::uint32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    int i (int n) { return n <= 0 ? 0 : (int) (next() % (juce::uint32) n); }
    float g() { return (f() + f() + f() + f() - 2.0f) * 1.7320508f; }   // circa normale, deviazione 1
    bool p (float pr) { return f() < pr; }
};

// accordo di uno slot: grado 0..6 diatonico, 10..16 preso in prestito
// codice dello slot: grado (0..6, +10 se preso in prestito) + 100 * (colore + 1) se il colore e' scelto per quell'accordo
inline int codeDeg (int code) { return code % 100; }
inline int codeCol (int code) { return code >= 100 ? code / 100 - 1 : -1; }
inline int withCol (int code, int col) { return codeDeg (code) + (col >= 0 ? 100 * (col + 1) : 0); }
inline Chord slotChord (const Settings& S, int code)
{
    int col = codeCol (code);
    if (col < 0) col = S.color < 0 ? genreColor (S.genre) : juce::jlimit (0, kColors - 1, (int) S.color);
    const int d = codeDeg (code);
    if (d >= 10) return borrowedChord (S.key, S.scale, d - 10, col);
    return diatonic (S.key, S.scale, juce::jlimit (0, 6, d), col);
}
// il prestito e' possibile su questo grado?
inline bool canBorrow (int scale, int deg)
{
    if (scale == ARMONICA) return false;
    if (isMinorScale (scale)) return deg == 4 || (scale == MINORE && deg == 3) || ((scale == MINORE || scale == DORICA) && deg == 1);
    return deg == 3 || (scale == MAGGIORE && (deg == 6 || deg == 5 || deg == 2));
}
// prestiti decisi dal giro stesso (non dal seme della suonata): lo stesso giro ha sempre gli stessi accordi
inline juce::uint32 borrowSeed (const std::vector<int>& prog, int slot) { juce::uint32 h = 2166136261u; for (int x : prog) h = (h ^ (juce::uint32) (x + 1)) * 16777619u; return h * 97u + 5u + (juce::uint32) slot * 7919u; }
inline std::array<bool, 12> scaleSet (int key, int scale) { std::array<bool, 12> a {}; for (int i = 0; i < 7; ++i) a[(size_t) ((key + scaleSteps (scale)[i]) % 12)] = true; return a; }
inline std::array<bool, 12> pentaSet (int key, int scale)
{
    std::array<bool, 12> a {}; const int* st = scaleSteps (scale);
    static const int mi[5] = { 0, 2, 3, 4, 6 }, ma[5] = { 0, 1, 2, 4, 5 };
    for (int i = 0; i < 5; ++i) a[(size_t) ((key + st[isMinorScale (scale) ? mi[i] : ma[i]]) % 12)] = true;
    return a;
}

struct Gen
{
    const Settings& S; Part& P; std::array<int, kStr> tun; Rng hr, mr; double slotLen = 4; int nSlots = 4;
    std::array<bool, 12> inScale {}, penta {};
    std::vector<std::array<bool, 12>> allow;   // note ammesse per ogni slot (scala, adattata all'accordo preso in prestito)
    int grpN = 0;
    MoodK mk; float dens = 0.5f, space = 0.3f, ring = 0.7f;   // manopole corrette dal mood
    Gen (const Settings& s, Part& p) : S (s), P (p), tun (tuning (s.tuning)), hr (s.seed ^ 0x51ed27u), mr (s.seed)
    {
        mk = moodK (S.mood == M_AUTO ? moodOfGenre (S.genre) : S.mood);
        dens = juce::jlimit (0.0f, 1.0f, S.density + mk.dens); space = juce::jlimit (0.0f, 1.0f, S.space + mk.space); ring = juce::jlimit (0.0f, 1.0f, S.ring + mk.ring);
    }
    // forma: ogni 4 battute una frase. 0 motivo, 1 risposta (variazione), 2 motivo ripetuto, 3 chiusura. Nel giro di 8 la seconda frase sale un po'
    int role (int b) const { if (P.bars == 1) return 0; if (P.bars == 2) return b == 0 ? 0 : 3; return b % 4; }
    bool lifted (int b) const { return P.bars >= 8 && (b / 4) % 2 == 1; }
    float barVel (int b) const { static const float v[4] = { 1.0f, 0.93f, 1.03f, 0.95f }; return v[b % 4] * (lifted (b) ? 1.0f + 0.05f * mk.lift : 1.0f); }
    double ms (double m) const { return m / 1000.0 * S.bpm / 60.0; }
    // inizio di ogni accordo: di solito sulla griglia del giro, ma un accordo si puo' spostare di qualche sedicesimo (anticipo o ritardo)
    std::vector<double> bnd; std::vector<int> cellStrum;   // strum scelto accordo per accordo
    int strumOf (int i) const { return i >= 0 && i < (int) cellStrum.size() ? cellStrum[(size_t) i] : 0; }
    // accordo messo a mano (spostato o con una durata sua): niente anticipi automatici
    bool fixedAt (int i) const { return S.slotOff.find (i) != S.slotOff.end() || (! S.tl.empty() && (std::fmod (slotStart (i), 2.0) > 0.01 || slotEnd (i) - slotStart (i) < 1.9 || slotStart (i) - slotStart (i - 1) < 1.9)); }
    void setBounds (const std::map<int, int>& off)
    {
        if (! S.tl.empty()) return;   // la timeline ha gia' messo i confini
        bnd.assign ((size_t) nSlots + 1, 0.0);
        for (int i = 0; i <= nSlots; ++i) bnd[(size_t) i] = i < nSlots ? i * slotLen : P.len();
        for (int i = 1; i < nSlots; ++i)
        {
            const auto it = off.find (i); if (it == off.end()) continue;
            bnd[(size_t) i] = juce::jlimit (bnd[(size_t) i - 1] + 0.25, (i + 1) * slotLen - 0.25, i * slotLen + it->second * 0.25);
        }
    }
    int slotAt (double t) const
    {
        if (bnd.size() < 2) return juce::jlimit (0, nSlots - 1, (int) std::floor (t / slotLen + 1e-9));
        int i = 0; while (i + 1 < nSlots && t + 1e-9 >= bnd[(size_t) i + 1]) ++i; return i;
    }
    double slotStart (int i) const { return bnd.size() > (size_t) i ? bnd[(size_t) i] : i * slotLen; }
    double slotEnd (int i) const { return bnd.size() > (size_t) i + 1 ? bnd[(size_t) i + 1] : (i + 1) * slotLen; }
    LeadFeel lf {};
    // swing sulle sedicesime (o sugli ottavi) in levare
    double sw (double t, double grid) const
    {
        if (S.swing <= 0.001f || grid < 0.2 || std::abs (grid - 1.0 / 3.0) < 0.01) return t;
        const double fr = t - std::floor (t / (grid * 2)) * grid * 2;
        return std::abs (fr - grid) < 1e-6 ? t + S.swing * grid / 3.0 : t;
    }
    double hum() { return (double) hr.g() * S.human * 0.016; }
    float hv() { return hr.g() * S.human * 0.07f; }
    float vAcc (bool acc) const { return acc ? 0.72f + 0.24f * S.dyn : 0.70f - 0.12f * S.dyn; }
    std::vector<int> sounding (int slot) const { std::vector<int> v; for (int s = 0; s < kStr; ++s) if (P.voic[(size_t) slot].fret[(size_t) s] >= 0) v.push_back (s); return v; }
    void add (double t, double len, int s, int fret, float vel, int slot, bool mute = false, bool pm = false, int art = 0)
    {
        Ev e; e.beat = t; e.len = len; e.str = s; e.fret = fret; e.note = tun[(size_t) s] + fret; e.vel = juce::jlimit (0.06f, 1.0f, vel); e.slot = slot; e.mute = mute; e.pm = pm; e.art = art; e.grp = grpN;
        P.ev.push_back (e);
    }
    // pennata: dir +1 giu' (dalla corda grave), -1 su (dalla corda acuta)
    void strum (double t, int slot, int dir, std::vector<int> strs, float vel, double len, int kind = 0)
    {
        if (strs.empty()) return;
        ++grpN;
        if (dir < 0) std::reverse (strs.begin(), strs.end());
        const int sm = kind == 0 && std::abs (t - slotStart (slot)) < 0.56 ? strumOf (slot) : 0; double own = -1;
        if (sm > 0)
        {   // la pennata scelta per questo accordo, solo quando arriva
            const bool dn = sm == ST_GIU || sm == ST_GIU_LENTO; if (dn != (dir < 0)) { std::reverse (strs.begin(), strs.end()); dir = dn ? -1 : 1; }
            own = sm == ST_INSIEME ? 0.0 : sm == ST_SU || sm == ST_GIU ? ms (14) : sm == ST_ARPEGGIATO ? 0.25 : ms (45); own = juce::jmin (own, juce::jmax (0.02, (slotEnd (slot) - t) * 0.7) / juce::jmax (1.0, (double) strs.size() - 1.0));
        }
        const double total = own >= 0 ? own * (double) (strs.size() - 1) : ms ((dir > 0 ? 7.0 + S.strum * 34.0 : 5.0 + S.strum * 22.0) * (strs.size() - 1) / 5.0) * (kind == 1 ? 0.6 : 1.0);
        const double step = strs.size() > 1 ? total / (double) (strs.size() - 1) : 0.0;
        double tt = t + hum(); const float gv = hv();
        for (size_t k = 0; k < strs.size(); ++k)
        {
            const int s = strs[k], f = P.voic[(size_t) slot].fret[(size_t) s]; if (f < 0) continue;
            float v = vel * (1.0f - 0.035f * (float) k) * (dir < 0 ? 0.84f : 1.0f) + gv + hr.g() * 0.025f;
            if (kind == 1) v *= 0.55f;
            add (juce::jmax (0.0, tt), len, s, f, v, slot, kind == 1, kind == 2);
            tt += own >= 0 ? step : step * (0.75 + 0.5 * hr.f());
        }
    }
    void pluck (double t, int slot, int s, float vel, double len, bool mute = false)
    {
        const int f = P.voic[(size_t) slot].fret[(size_t) s]; if (f < 0) return;
        ++grpN; add (juce::jmax (0.0, t + hum()), len, s, f, vel + hv(), slot, mute);
    }
    // ruoli delle corde nell'accordo: B basso, A basso alternato, 1-2-3 le tre corde acute (3 = la piu' alta), 4 la quarta dall'alto
    int roleStr (int slot, char r) const
    {
        const auto v = sounding (slot); const int n = (int) v.size(); if (n == 0) return -1;
        switch (r)
        {
            case 'B': return v[0];
            case 'A':
            {
                if (n < 2) return v[0];
                const auto& ch = P.chords[(size_t) slot];
                for (int i = 1; i < juce::jmin (3, n); ++i) { const int pc = (tun[(size_t) v[(size_t) i]] + P.voic[(size_t) slot].fret[(size_t) v[(size_t) i]]) % 12; if (pc == ch.fifth) return v[(size_t) i]; }
                return v[1];
            }
            case '3': return v[(size_t) (n - 1)];
            case '2': return v[(size_t) juce::jmax (0, n - 2)];
            case '1': return v[(size_t) juce::jmax (0, n - 3)];
            case '4': return v[(size_t) juce::jmax (0, n - 4)];
            default: return -1;
        }
    }
    bool ok (int slot, int midi) const { return allow[(size_t) slot][(size_t) (((midi % 12) + 12) % 12)]; }
    bool chordTone (int slot, int m) const { for (int t : P.chords[(size_t) slot].tones) if (t == ((m % 12) + 12) % 12) return true; return false; }
    bool tensionOk (int slot, int m) const { for (int t : P.chords[(size_t) slot].tones) if (((m - t) % 12 + 12) % 12 == 1) return false; return true; }
    int scaleNeighbor (int slot, int m, int dir) const { int n = m; for (int k = 0; k < 12; ++k) { n += dir; if (ok (slot, n)) return n; } return m; }
    // corda e tasto piu' comodi per una nota, vicino alla mano
    bool fretFor (int note, int near, int& str, int& fret) const { int bc = 999; for (int q = 0; q < kStr; ++q) { const int f = note - tun[(size_t) q]; if (f < 0 || f > 19) continue; const int c = std::abs (f - near) * 2 + (q < 2 ? 4 : 0); if (c < bc) { bc = c; str = q; fret = f; } } return bc < 999; }

    // --------------------------------------------------------------------------------------------- FRASI D'ARPEGGIO (Idioms.h)
    void frasi()
    {
        const auto& F = gfraseOf (S.arpFig - kFigs0); auto TA = juce::StringArray::fromTokens (F.a, " ", ""), TB = juce::StringArray::fromTokens (F.b, " ", ""); const int steps = TA.size(); const double st = 4.0 / steps; int last = -1; double until = -1; bool tension = false; const bool rada = S.arpFig - kFigs0 >= kGFrasi0, lib = libera (F); for (auto* t : { &TA, &TB }) for (auto& x : *t) if (x == "-") x = ".";
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (S.seed * 7919u + (juce::uint32) (b % 4) * 104729u + (b == P.bars - 1 ? 777u : 0u)); auto T = rl == 0 || rl == 2 ? TA : TB; double breath = 1e9;
            if (rl == 3 && P.bars > 1 && ! rada) { if (space > 0.35f && br.p (space + 0.1f)) breath = space > 0.7f ? 2.0 : 3.0; else if (S.vary > 0.3f && steps == 16 && br.p (S.vary)) { static const char* run[4] = { "3", "2", "1", "n" }; for (int k = 0; k < 4; ++k) T.set (12 + k, run[k]); } }
            for (int k = 0; k < steps; ++k)
            {
                const double pos = k * st; if (pos >= breath - 1e-6) break; const double tb = b * 4.0 + pos; const int i = slotAt (tb + 1e-6); const auto v = sounding (i); if (v.empty()) continue;
                const int imp = steps == 12 ? (k % 6 == 0 ? 4 : k % 3 == 0 ? 3 : 1) : steps == 32 ? (k % 16 == 0 ? 4 : k % 8 == 0 ? 3 : k % 4 == 0 ? 2 : 1) : k % 8 == 0 ? 4 : k % 4 == 0 ? 3 : k % 2 == 0 ? 2 : 1; juce::String tk = T[k] == "." ? juce::String() : T[k]; const bool fresh = i != last;
                if (! rada && dens < 0.3f && imp <= (dens < 0.15f ? 2 : 1) && ! tk.containsAnyOf ("Bnl")) tk = {}; if (! rada && dens > 0.78f && tk.isEmpty() && k % 2 == 0 && (pos < 3.0 || rl != 3)) tk = k % 4 == 0 ? "3" : "2";
                if (fresh && lib) { last = i; tension = false; } else if (fresh) { if (! tk.containsChar ('B')) tk = "B" + tk.removeCharacters ("A"); if (! tk.containsAnyOf ("1234nl") && slotEnd (i) - tb < 1.1) tk << "1"; last = i; } if (tk.isEmpty()) continue;
                const double t = sw (tb, steps == 12 ? 1.0 / 3.0 : 0.25), room = slotEnd (i) - tb;
                if (fresh && strumOf (i) > ST_INSIEME) { strum (t, i, 1, v, vAcc (true) * 0.9f, juce::jmin (room, 4.0 - pos)); until = tb + juce::jmin (1.0, room) - 1e-6; continue; } if (tb < until) continue;
                static const float arc[4] = { 0.0f, -0.03f, 0.05f, -0.04f }; const float sh = arc[rl] + (lifted (b) ? 0.05f : 0.0f); const double h = hum(); ++grpN;
                for (auto ch : tk)
                {
                    const int n = (int) v.size(); int s = -1; float base = 0.5f; int art = 0, fr = -1;
                    switch (ch)
                    {
                        case 'B': s = v[0]; base = fresh ? 0.76f : 0.68f; break; case 'A': s = roleStr (i, 'A'); base = 0.56f; break; case '1': case 'U': s = v[(size_t) (n - 1)]; base = tension ? 0.6f : imp >= 3 ? 0.76f : 0.68f; art = tension ? 1 : 0; tension = false; break;
                        case '2': s = v[(size_t) juce::jmax (0, n - 2)]; base = 0.54f; break; case '3': s = v[(size_t) juce::jmax (0, n - 3)]; base = 0.5f; break; case '4': s = v[(size_t) juce::jmax (0, n - 4)]; base = 0.48f; break;
                        case 'n': case 'l': { s = v[(size_t) (n - 1)]; const int f0 = P.voic[(size_t) i].fret[(size_t) s], n0 = tun[(size_t) s] + f0; fr = f0; for (int d : { ch == 'n' ? 1 : -1, ch == 'n' ? -1 : 1 }) { const int m = scaleNeighbor (i, n0, d), f = f0 + m - n0; if (f >= 0 && std::abs (m - n0) <= 3 && tensionOk (i, m)) { fr = f; break; } } base = 0.8f; tension = fr != f0; break; }
                        default: break;
                    }
                    if (s < 0) continue; if (fr < 0) fr = P.voic[(size_t) i].fret[(size_t) s]; if (fr < 0) continue; bool dup = false; for (size_t q = P.ev.size(); q-- > 0 && P.ev[q].grp == grpN; ) dup |= P.ev[q].str == s; if (dup) continue;
                    const float vv = 0.62f + (base + sh - 0.62f) * (0.45f + 1.0f * S.dyn) + hv() * 0.5f; add (juce::jmax (0.0, t + h), juce::jmax (0.2, room * (0.35 + 0.65 * ring) - 0.02), s, fr, vv, i, false, false, art);
                }
            }
        }
    }
    void hookLead();

    // --------------------------------------------------------------------------------------------- ACCORDI
    void accordi()
    {
        const int pat = S.pattern;
        for (int i = 0; i < nSlots; ++i)
        {
            double t0 = slotStart (i); const double L = slotEnd (i) - t0, end = slotEnd (i);
            // il genere che spinge: l'accordo nuovo arriva un ottavo prima (se non l'hai spostato tu)
            if (i > 0 && (pat == 0 || pat == 1 || pat == 4) && ! fixedAt (i))
            { Rng pr (S.seed * 131u + (juce::uint32) i * 7u); if (pr.p (lf.push * 0.55f) && (pat != 1 || L >= 4)) t0 -= (pat != 1 && pr.p (0.5f)) ? 0.5 : 0.25; }
            auto all = sounding (i); if (all.empty()) continue;
            auto top = [&] (int k) { std::vector<int> v; for (int j = juce::jmax (0, (int) all.size() - k); j < (int) all.size(); ++j) v.push_back (all[(size_t) j]); return v; };
            switch (pat)
            {
                case 0:   // TENUTI
                    strum (t0, i, 1, all, vAcc (true), L);
                    if (dens > 0.66f && L >= 2) strum (t0 + L / 2, i, 1, all, vAcc (false) * 0.85f, L / 2);
                    break;
                case 1:   // COLPI 1 E 3
                    for (double b = 0; b < L - 1e-6; b += 2)
                    {
                        strum (sw (t0 + b, 0.5), i, 1, all, vAcc (b == 0), 1.6);
                        if (dens > 0.45f && b + 1.5 < L) strum (sw (t0 + b + 1.5, 0.5), i, -1, top (3), vAcc (false), 0.45);
                    }
                    if (dens > 0.8f) P.chokes.push_back ({ t0 + L - 0.25 });
                    break;
                case 2:   // STAB R&B: colpi corti e sincopati, pizzicati insieme
                {
                    static const double pos[] = { 0, 0.75, 1.5, 2.5, 3.0, 3.75 }; static const float pr[] = { 1.0f, 0.5f, 0.8f, 0.6f, 0.35f, 0.5f };
                    for (int k = 0; k < 6; ++k)
                    {
                        if (pos[k] >= L - 1e-6) break;
                        if (k > 0 && ! mr.p (pr[k] * (0.35f + dens))) continue;
                        const double t = sw (t0 + pos[k], 0.25); ++grpN; const double h = hum(); const float gv = hv();
                        for (size_t q = 0; q < all.size(); ++q) add (juce::jmax (0.0, t + h + ms (1.5 * (double) q)), 0.32, all[q], P.voic[(size_t) i].fret[(size_t) all[q]], vAcc (k == 0) + gv, i);
                    }
                    break;
                }
                case 3:   // NEO SOUL: accordo sfogliato, la nota alta arriva con hammer-on o scivolata
                {
                    ++grpN; const double h = hum();
                    const int topS = all.back(), topF = P.voic[(size_t) i].fret[(size_t) topS];
                    int grace = -1;
                    if (topF >= 2 && mr.p (0.35f + S.emb * 0.6f)) for (int d : { 2, 1 }) if (ok (i, tun[(size_t) topS] + topF - d)) { grace = topF - d; break; }
                    for (size_t q = 0; q < all.size(); ++q)
                    {
                        const int s = all[q]; const double t = juce::jmax (0.0, t0 + h + ms (14.0 * (double) q));
                        if (s == topS && grace >= 0) { add (t, 0.14, s, grace, vAcc (false), i); add (t + 0.125, L, s, topF, vAcc (false) * 0.8f, i, false, false, 1); }
                        else add (t, L, s, P.voic[(size_t) i].fret[(size_t) s], vAcc (q == 0), i);
                    }
                    if (dens > 0.5f && L >= 4)
                    {   // risposta sulle due corde alte a meta' battuta, con scivolata se c'e' spazio
                        const double t = sw (t0 + 2.5, 0.5); const auto tp = top (2);
                        for (int s : tp)
                        {
                            const int f = P.voic[(size_t) i].fret[(size_t) s];
                            int gr = -1; if (s == topS && f >= 3 && S.emb > 0.3f) for (int d : { 2, 1 }) if (ok (i, tun[(size_t) s] + f - d)) { gr = f - d; break; }
                            if (gr >= 0 && mr.p (S.emb)) { add (t + hum(), 0.1, s, gr, vAcc (false) * 0.8f, i); add (t + 0.1, L - 2.6, s, f, vAcc (false) * 0.7f, i, false, false, 2); }
                            else add (t + hum(), L - 2.5, s, f, vAcc (false) * 0.8f, i);
                        }
                    }
                    break;
                }
                case 4:   // ROLL LENTO
                {
                    ++grpN; const double h = hum(); const double st = all.size() > 1 ? 0.25 / (double) (all.size() - 1) : 0.0;   // la corda alta arriva sul sedicesimo: sfogliato, ma a tempo
                    for (size_t q = 0; q < all.size(); ++q) add (juce::jmax (0.0, t0 + h + st * (double) q), L, all[q], P.voic[(size_t) i].fret[(size_t) all[q]], vAcc (q == 0) * (1.0f - 0.03f * (float) q), i);
                    if (dens > 0.6f && L >= 4) { ++grpN; for (size_t q = 0; q < all.size(); ++q) { const size_t r = all.size() - 1 - q; add (t0 + 2.5 + st * 0.7 * (double) q, L - 2.5, all[r], P.voic[(size_t) i].fret[(size_t) all[r]], vAcc (false) * 0.75f, i); } }
                    break;
                }
                case 6:   // PIZZICATI: accordo pizzicato tutto insieme (dita), ritmo trap 1 - 2.5(e) - 4
                {
                    static const double pos[] = { 0, 1.5, 3.0, 2.5, 3.75 }; static const float pr[] = { 1.0f, 0.9f, 0.7f, 0.4f, 0.3f };
                    for (int k = 0; k < 5; ++k)
                    {
                        if (pos[k] >= L - 1e-6) continue;
                        Rng kr (S.seed * 41u + (juce::uint32) k * 7u + (juce::uint32) (i % 2) * 3u);
                        if (k > 0 && ! kr.p (pr[k] * (0.4f + dens))) continue;
                        const double t = sw (t0 + pos[k], 0.25); ++grpN; const double h = hum(); const float gv = hv();
                        const auto use = k == 0 ? all : top (3);
                        for (size_t q = 0; q < use.size(); ++q) add (juce::jmax (0.0, t + h + ms (2.0 * (double) q)), k == 0 ? L : 1.2, use[q], P.voic[(size_t) i].fret[(size_t) use[q]], vAcc (k == 0) * (k == 0 ? 1.0f : 0.85f) + gv, i);
                    }
                    break;
                }
                case 7:   // SPINTA TRAP: accordo sull'uno, un richiamo corto delle corde alte nel levare del 2, il prossimo accordo anticipato di un sedicesimo
                {
                    const double ta = (i > 0 && ! fixedAt (i)) ? t0 - 0.25 : t0;
                    strum (ta, i, 1, all, vAcc (true), end - ta);
                    if (L >= 2) strum (sw (t0 + 1.5, 0.5), i, -1, top (3), vAcc (false) * 0.8f, 0.3);
                    if (L >= 4 && dens > 0.5f) strum (sw (t0 + 3.0, 0.5), i, 1, top (3), vAcc (false) * 0.7f, 0.5);
                    break;
                }
                case 8:   // SWELL: pennate leggere che crescono come un volume che sale, poi l'accordo pieno resta
                {
                    const double st = dens > 0.6f ? 0.25 : 0.5; const int n = juce::jmax (2, (int) std::floor (L * 0.75 / st));
                    for (int k = 0; k < n; ++k)
                    {
                        const float v = 0.18f + 0.6f * (float) k / (float) n;
                        strum (t0 + k * st, i, k % 2 ? -1 : 1, k % 2 ? top (3) : all, v, st * 1.5);
                    }
                    strum (t0 + n * st, i, 1, all, vAcc (true) * 0.9f, end - (t0 + n * st));
                    break;
                }
                case 9:   // GLITCH: l'accordo, poi raffiche a trentaduesimi sulle corde alte e silenzi improvvisi
                {
                    Rng gr (S.seed * 977u + (juce::uint32) i * 13u);
                    strum (t0, i, 1, all, vAcc (true), 1.0);
                    const int bursts = 1 + gr.i (2) + (dens > 0.6f ? 1 : 0);
                    std::vector<std::pair<double, double>> used { { t0, t0 + 1.0 } };
                    const bool tail = gr.p (0.5f) && L >= 2; if (tail) used.push_back ({ t0 + L - 0.75, t0 + L });
                    for (int k = 0; k < bursts; ++k)
                    {
                        const double t = t0 + (1 + gr.i (juce::jmax (1, (int) (L * 4) - 3))) * 0.25; if (t >= end - 0.25) continue;
                        const int nn = 3 + gr.i (4); const auto use = top (gr.p (0.5f) ? 2 : 3);
                        bool clash = false; for (auto& u : used) clash |= t < u.second + 0.05 && t + nn * 0.125 > u.first - 0.05;
                        if (clash) continue;
                        used.push_back ({ t, t + nn * 0.125 });
                        for (int q = 0; q < nn; ++q) { ++grpN; for (int s : use) add (t + q * 0.125, 0.1, s, P.voic[(size_t) i].fret[(size_t) s], (gr.p (0.5f) ? 0.35f + 0.1f * q : 0.85f - 0.1f * q), i); }
                        P.chokes.push_back ({ t + nn * 0.125 + 0.01 });
                    }
                    if (tail) strum (t0 + L - 0.75, i, -1, top (3), vAcc (false), 0.5);
                    break;
                }
                case 10:  // POLIRITMO 3/16: colpi ogni tre sedicesimi sopra il 4/4, accento sul primo
                {
                    int k = 0;
                    for (double b = 0; b < L - 0.1; b += 0.75, ++k)
                        strum (t0 + b, i, k % 2 ? -1 : 1, k % 2 ? top (3) : all, k == 0 ? vAcc (true) : vAcc (false) * (0.8f + 0.15f * (float) (k % 3 == 0)), 0.7);
                    break;
                }
                case 11:  // CAMPANE ALTE: le due corde alte pizzicate su punti sincopati, lasciate suonare (midwest, plugg)
                {
                    static const double pos[] = { 0, 0.75, 1.5, 2.5, 3.25 }; static const float pr[] = { 1.0f, 0.7f, 0.85f, 0.6f, 0.5f };
                    const auto tp = top (2);
                    for (int k = 0; k < 5; ++k)
                    {
                        if (pos[k] >= L - 0.1) break;
                        Rng kr (S.seed * 59u + (juce::uint32) k * 11u + (juce::uint32) (i % 2));
                        if (k > 0 && ! kr.p (pr[k] * (0.45f + dens))) continue;
                        ++grpN; const double h = hum();
                        for (size_t q = 0; q < tp.size(); ++q) add (juce::jmax (0.0, t0 + pos[k] + h + ms (9.0 * (double) q)), L - pos[k], tp[q], P.voic[(size_t) i].fret[(size_t) tp[q]], vAcc (k == 0) * (q == 0 ? 0.85f : 1.0f), i);
                    }
                    { const int bs = roleStr (i, 'B'); if (dens > 0.45f && bs >= 0 && std::find (tp.begin(), tp.end(), bs) == tp.end()) pluck (t0, i, bs, vAcc (true) * 0.8f, L); }
                    break;
                }
                default:  // SPINTE: l'accordo arriva un ottavo prima della battuta
                {
                    const double t = i == 0 ? 0.0 : t0 - 0.5;
                    strum (t, i, 1, all, vAcc (true), end - t);
                    if (dens > 0.35f && L >= 2) strum (sw (t0 + 1.5, 0.5), i, -1, top (3), vAcc (false), 0.5);
                    if (dens > 0.7f && L >= 4) strum (sw (t0 + 2.5, 0.5), i, 1, all, vAcc (false), 0.8);
                    break;
                }
            }
        }
    }

    // --------------------------------------------------------------------------------------------- RITMICA
    struct RPat { int steps; const char* v[3]; };
    static const RPat& rpat (int p)
    {
        static const RPat R[] = {
            { 16, { "D---D---D---D-U-", "D---D-U---U-D-U-", "D-u-D-U-g-U-D-U-" } },          // POP 8
            { 16, { "D-------D-------", "D-----U-D---D-U-", "D-u-D-U-d-u-D-U-" } },          // BALLATA
            { 16, { "----D.------D.--", "----D.--g---D.-u", "--U.--U.--U.--U." } },          // REGGAE
            { 16, { "D--U----D--U----", "D--U--D.D--U--D.", "D-gU-gD-D-gU-gD-" } },          // REGGAETON (dembow)
            { 16, { "D.g-g-g-D.g-g-g-", "D.ggggU.ggggD.gg", "D.gUggU.gUgDg.gU" } },          // FUNK 16
            { 16, { "p-p-p-p-p-p-p-p-", "p-p-p-p-D---p-p-", "p-ppp-ppp-ppD---" } },          // PALM MUTE
            { 16, { "D--U----D--U----", "D--U--U-D-U--U--", "D-gU-gU-D-UgdU-g" } },          // AFRO
            { 12, { "D-----D-----", "D--D-UD--D-U", "D-uDuUD-uDuU" } },                      // 6/8
            { 16, { "b---D---B---D---", "b---D-U-B---D-U-", "b---D-UuB-u-D-U-" } },          // FOLK
            { 16, { "D-------D-----u-", "D-----u--g-U----", "D--u--g-D-u-gU--" } },          // TRAP STRUM: pochi colpi, spazio, un levare
            { 16, { "D---d-u---u-d-u-", "D-uUd-u-D-u-d-uU", "D-uUd-uUD-uUd-uU" } } };        // R&B 16: sedicesimi leggeri
        return R[juce::jlimit (0, 10, p)];
    }
    void ritmica()
    {
        const auto& R = rpat (S.pattern); const double st = 4.0 / R.steps;
        const bool tripl = R.steps == 12;
        for (int b = 0; b < P.bars; ++b)
        {
            int var = dens < 0.34f ? 0 : dens < 0.67f ? 1 : 2;
            const int rl = role (b); Rng br (S.seed * 7919u + (juce::uint32) b * 104729u);
            const bool same = br.p (mk.repeat);
            if (rl == 1 && ! same) var = juce::jlimit (0, 2, var + (br.p (0.5f) ? 1 : -1));                 // risposta: un'altra versione del pattern
            if (lifted (b) && rl != 3 && br.p (mk.lift * 0.6f)) var = juce::jmin (2, var + 1);              // seconda frase del giro di 8: un po' piu' piena
            double breath = 1e9;                                                                             // fine frase: o si riempie o si respira
            if (rl == 3 && P.bars > 1 && ! br.p (mk.repeat - 0.4f)) { if (S.space > 0.35f && br.p (S.space)) breath = S.space > 0.7f ? 3.0 : 3.5; else var = juce::jmin (2, var + 1); }
            const char* pat = R.v[var];
            if (breath < 1e8) P.chokes.push_back ({ b * 4.0 + breath + ms (6) });
            for (int k = 0; k < R.steps; ++k)
            {
                const char c = pat[k]; if (c == '-') continue;
                if (k * st >= breath - 1e-6) continue;
                const double t = sw (b * 4.0 + k * st, tripl ? 1.0 / 3.0 : 0.25);
                const int i = slotAt (b * 4.0 + k * st + 1e-6); auto all = sounding (i); if (all.empty()) continue;
                const double rest = slotEnd (i) - t;
                const bool beat = (k * st) == std::floor (k * st);
                auto top = [&] (int n) { std::vector<int> v; for (int j = juce::jmax (0, (int) all.size() - n); j < (int) all.size(); ++j) v.push_back (all[(size_t) j]); return v; };
                auto low = [&] (int n) { std::vector<int> v; for (int j = 0; j < juce::jmin (n, (int) all.size()); ++j) v.push_back (all[(size_t) j]); return v; };
                switch (c)
                {
                    case 'D': strum (t, i, 1, all, vAcc (true), rest); break;
                    case 'd': strum (t, i, 1, all.size() >= 5 ? top ((int) all.size() - 1) : all, vAcc (beat) * 0.92f, rest); break;
                    case 'U': strum (t, i, -1, top (4), vAcc (true) * 0.95f, rest); break;
                    case 'u': strum (t, i, -1, top (3), vAcc (false), rest); break;
                    case 'g': { const bool down = (k % 2) == 0; strum (t, i, down ? 1 : -1, down ? all : top (4), vAcc (false), 0.06, 1); break; }
                    case 'p': strum (t, i, 1, low (S.vstyle == V_POWER ? 3 : 2), vAcc (beat) * 0.85f, 0.2, 2); break;
                    case 'b': pluck (t, i, roleStr (i, 'B'), vAcc (true), rest); break;
                    case 'B': pluck (t, i, roleStr (i, 'A'), vAcc (true) * 0.92f, rest); break;
                    case '.': P.chokes.push_back ({ t + ms (8) }); break;
                    default: break;
                }
            }
        }
    }

    // --------------------------------------------------------------------------------------------- ARPEGGIO
    // voce dell'accordo -> corda: 1 la piu' acuta, 2 la seconda dall'alto, 3, 4; B il basso, A il basso alternato
    int voiceStr (int slot, char c) const
    {
        const auto v = sounding (slot); const int n = (int) v.size(); if (n == 0) return -1;
        if (c == 'B') return v[0];
        if (c == 'A') return roleStr (slot, 'A');
        if (c >= '1' && c <= '4') { const int k = c - '0'; return v[(size_t) juce::jlimit (n > 1 ? 1 : 0, n - 1, n - k)]; }
        return -1;
    }
    // importanza di un passo: battere > ottavo > sedicesimo (per togliere o aggiungere note con la DENSITA')
    static int importance (int k, int steps) { if (steps == 12) return k % 6 == 0 ? 4 : k % 3 == 0 ? 3 : 1; return k % 8 == 0 ? 4 : k % 4 == 0 ? 3 : k % 2 == 0 ? 2 : 1; }
    // il ritmo con la densita': sotto il 50% toglie le note meno importanti, sopra aggiunge riempimenti (note fantasma) nei posti piu' importanti.
    // Ogni tacca della manopola cambia il numero di note. 0 = niente, 1 = nota, 2 = accento, 3 = aggiunta
    std::vector<int> rhythmMask (const char* pat, int steps, float d, juce::uint32 salt) const
    {
        std::vector<int> m ((size_t) steps, 0); int n0 = 0;
        for (int k = 0; k < steps; ++k) { m[(size_t) k] = pat[k] == 'X' ? 2 : pat[k] == 'x' ? 1 : 0; n0 += m[(size_t) k] > 0; }
        const float f = d < 0.5f ? 0.3f + 1.4f * d : 1.0f + 2.6f * (d - 0.5f);
        const int target = juce::jlimit (1, steps, (int) std::round ((float) n0 * f));
        Rng r (S.seed * 131u + salt);
        std::vector<std::pair<float, int>> rank;
        if (target < n0)
        {
            for (int k = 0; k < steps; ++k) if (m[(size_t) k] > 0 && k != 0) rank.push_back ({ (float) importance (k, steps) + (m[(size_t) k] == 2 ? 2.0f : 0.0f) + r.f() * 0.9f, k });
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
    void arpeggio()
    {
        const bool useGrid = S.arpFig == kFigGrid;
        const auto& R = ritOf (S.arpRit);
        const int steps = useGrid ? 16 : (int) std::strlen (R.steps);
        const double st = 4.0 / steps; const bool tripl = steps == 12;
        auto fig = juce::StringArray::fromTokens (S.arpFig == kFigLibera ? S.figSeq.toUpperCase() : juce::String (figOf (S.arpFig).seq), " ", "");
        for (auto& t : fig) t = t.retainCharacters ("1234BAT");
        fig.removeEmptyStrings();
        if (fig.isEmpty()) fig.add ("B");
        // la battuta-tipo: decisa una volta, poi ripetuta (il motivo si riconosce); la seconda frase del giro di 8 un po' piu' piena
        std::vector<int> base, lift;
        if (useGrid)
        {
            base.assign (16, 0); for (int k = 0; k < 16; ++k) for (int rr = 0; rr < 5; ++rr) if (S.grid[(size_t) rr] & (1 << k)) base[(size_t) k] = k % 4 == 0 ? 2 : 1;
            lift = base;
        }
        else { base = rhythmMask (R.steps, steps, S.density, 1); lift = rhythmMask (R.steps, steps, juce::jmin (1.0f, S.density + 0.12f * mk.lift), 2); }
        auto gridTok = [&] (int k) { juce::String t; static const char rc[5] = { '1', '2', '3', '4', 'B' }; for (int rr = 0; rr < 5; ++rr) if (S.grid[(size_t) rr] & (1 << k)) t += juce::String::charToString (rc[rr]); return t; };
        int lastSlot = -1, fi = 0;
        int nBase = 0; for (auto x : base) nBase += x > 0;
        const float npb = useGrid ? 0.0f : (float) nBase / 4.0f;   // note per battito: sopra 2 sono sedicesimi
        int lastPlan = -1;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b); Rng br (S.seed * 7919u + (juce::uint32) b * 104729u);
            // FRASEGGIO: un chitarrista vero non va avanti a sedicesimi senza tregua. Ogni battito della battuta e':
            // A suona, S una nota sola che resta a suonare, R vuoto (risuona quella prima), P ripresa (solo le ultime note, verso il battito dopo)
            std::vector<int> m = lifted (b) && rl != 3 ? lift : base;
            if (! useGrid)
            {
                enum { A, Sx, Rx, Px };
                static const int fast[4][3][4] = {
                    { { A, A, Sx, A }, { A, A, A, Sx }, { A, Sx, A, A } },        // proposta
                    { { A, Sx, A, Sx }, { Sx, A, A, Sx }, { A, A, Sx, Px } },     // risposta
                    { { A, A, Sx, A }, { A, A, A, Px }, { A, Sx, A, Px } },       // proposta che torna
                    { { A, Sx, Rx, Px }, { A, A, Sx, Rx }, { Sx, Rx, A, Px } } }; // chiusura: respiro e ripresa
                static const int mid[4][3][4] = {
                    { { A, A, A, A }, { A, A, A, A }, { A, A, Sx, A } },
                    { { A, A, A, Sx }, { A, Sx, A, A }, { A, A, A, A } },
                    { { A, A, A, A }, { A, A, Sx, A }, { A, A, A, Px } },
                    { { A, A, Sx, Rx }, { A, Sx, Rx, Px }, { A, A, A, Sx } } };
                const bool isFast = npb > 2.2f, isMid = npb > 1.4f && ! isFast;
                // in sedicesimi sempre (una battuta intera senza respiro non la suona nessuno); in ottavi dipende da PAUSE e mood
                const float pPlan = isFast ? 1.0f : juce::jlimit (0.0f, 1.0f, 0.3f + space * 0.75f + (rl == 3 ? 0.35f : 0.0f));
                if ((isFast || isMid) && br.p (pPlan))
                {
                    int pick = br.i (3); if (pick + rl * 3 == lastPlan) pick = (pick + 1) % 3; lastPlan = pick + rl * 3;
                    const int* plan = isFast ? fast[rl][pick] : mid[rl][pick];
                    for (int k = 0; k < steps; ++k)
                    {
                        const double pos = k * st; const int bt = juce::jlimit (0, 3, (int) std::floor (pos + 1e-6)); const double inB = pos - bt;
                        switch (plan[bt])
                        {
                            case Sx: m[(size_t) k] = inB < 1e-6 ? 2 : 0; break;
                            case Rx: m[(size_t) k] = 0; break;
                            case Px: m[(size_t) k] = inB >= 0.5 - 1e-6 ? juce::jmax (1, m[(size_t) k]) : 0; break;
                            default: break;
                        }
                    }
                }
            }
            const bool pedal = ! useGrid && rl == 2 && br.p (0.35f);   // la proposta che torna: nota alta ripetuta fra le altre (pedale)
            const bool same = br.p (mk.repeat);
            // la proposta che torna parte da un'altra nota della figura: stessa mano, battuta diversa
            const int rotB = S.arpRot + ((! useGrid && rl == 2 && ! same && fig.size() > 2 && br.p (0.5f)) ? 1 : 0);
            // nota alta che si muove (sospensione che risolve) e basso che cammina verso l'accordo dopo, dal genere
            const float pMove = (0.3f + lf.tension * 0.5f) * (rl == 1 || rl == 3 ? 1.0f : 0.45f) * (same ? 0.4f : 1.0f);
            const bool walker = S.genre == FOLK || S.genre == POP || S.genre == GOSPEL || S.genre == RNB || S.genre == BOOMBAP || S.genre == LOFI || S.genre == NEOSOUL || S.genre == MIDWEST || S.genre == EMO;
            const float pWalk = walker ? 0.5f : 0.15f;
            int topSlot = -1, bassN = 0, bassSlot = -1;
            const bool reverseHalf = ! useGrid && rl == 1 && ! same;              // risposta: la seconda meta' della battuta va al contrario
            const bool fill = ! useGrid && rl == 3 && P.bars > 1 && S.space <= 0.45f && dens > 0.3f && ! br.p (mk.repeat - 0.3f);   // fine frase: corsa dal basso all'acuto
            double breath = 1e9;
            if (rl == 3 && S.space > 0.45f && br.p ((S.space - 0.2f) * (1.0f - mk.repeat * 0.6f))) breath = S.space > 0.75f ? 2.0 : 3.0;
            int lastK = -1, fillIdx = 0; for (int k = 0; k < steps; ++k) if (m[(size_t) k] && k * st < breath - 1e-6) lastK = k;
            for (int k = 0; k < steps; ++k)
            {
                const double pos = k * st;
                const bool inFill = fill && pos >= 3.0 - 1e-6;
                if (! inFill && m[(size_t) k] == 0) continue;
                if (pos >= breath - 1e-6) continue;
                const double tb = b * 4.0 + pos, t = sw (tb, tripl ? 1.0 / 3.0 : 0.25);
                const int i = slotAt (tb + 1e-6);
                if (i != lastSlot) { fi = 0; lastSlot = i; }                       // la figura ricomincia al cambio d'accordo
                juce::String tk;
                if (useGrid) tk = gridTok (k);
                else if (inFill) { static const char* run[4] = { "B", "3", "2", "1" }; tk = run[juce::jmin (3, fillIdx++)]; }
                else
                {
                    const int n = fig.size(); int idx = (fi + rotB) % n; if (reverseHalf && pos >= 2.0) idx = n - 1 - idx;   // PARTENZA: da quale nota della figura si comincia
                    tk = pedal && (fi % 2 == 1) ? juce::String ("1") : fig[idx]; ++fi;
                }
                // distanza dalla nota dopo: le corde suonano fino a li' (piu' a lungo con RISUONA)
                int nk = k + 1; while (nk < steps && m[(size_t) nk] == 0 && ! (fill && nk * st >= 3.0)) ++nk;
                const double gap = (nk - k) * st;
                double len = gap * (0.9 + ring * 6.0);
                if (k == lastK && breath < 1e8) len = juce::jmax (len, 4.0 - pos);
                // dinamica: battere piu' forte, pollice sul basso, nota alta sui tempi, piccolo crescendo nella battuta, note aggiunte piu' leggere
                const int imp = importance (k, steps);
                float v = 0.55f + (imp >= 4 ? 0.15f : imp == 3 ? 0.10f : imp == 2 ? 0.05f : 0.0f) * (0.4f + S.dyn) + 0.05f * (float) (pos / 4.0) * S.dyn;
                if (m[(size_t) k] == 2) v += 0.05f * S.dyn;
                { int pk = k - 1; while (pk >= 0 && m[(size_t) pk] == 0) --pk; if (k - pk >= (steps == 16 ? 4 : 2)) v += 0.06f; }   // dopo un vuoto si riprende con piu' decisione
                if (m[(size_t) k] == 3 || inFill) v *= 0.78f;
                ++grpN; const double h = hum(); const float gv = hv();
                Rng er (S.seed * 2654435u + (juce::uint32) k * 97u + (juce::uint32) (lifted (b) ? 1 : 0) * 7919u + (juce::uint32) (reverseHalf ? 3 : 0));
                int q = 0;
                const auto snd = sounding (i);
                const int nextSlot = slotAt (b * 4.0 + nk * st + 1e-6);
                if (tk.containsChar ('T'))
                {   // T: tutto l'accordo arpeggiato a pennata, dal basso all'acuto (velocita' dalla PENNATA), corde che risuonano
                    const double spread = ms (10.0 + 30.0 * S.strum);
                    for (size_t z = 0; z < snd.size(); ++z)
                    {
                        const int s = snd[z]; const int f = P.voic[(size_t) i].fret[(size_t) s];
                        add (juce::jmax (0.0, t + h + spread * (double) z), juce::jmax (len, gap * 1.5), s, f, (v + gv) * (z == 0 ? 1.0f : 0.86f), i);
                    }
                    continue;
                }
                for (auto c : tk)
                {
                    if (c == 'B' && ! useGrid)
                    {   // basso che alterna: ogni tanto la seconda volta nello stesso accordo e' la quinta
                        if (bassSlot != i) { bassSlot = i; bassN = 0; }
                        if (bassN++ % 2 == 1 && er.p (0.35f)) c = 'A';
                    }
                    const int s = voiceStr (i, (char) c); if (s < 0) continue;
                    int f = P.voic[(size_t) i].fret[(size_t) s];
                    const bool bass = c == 'B' || c == 'A';
                    if (! useGrid && ! bass && ! snd.empty() && s == snd.back() && topSlot != i * 100 + b && f >= 1)
                    {   // nota alta: la prima volta nella battuta a volte arriva come sospensione (una nota della scala vicina), poi risolve
                        topSlot = i * 100 + b;
                        if (er.p (pMove))
                            for (int dd : { 2, -1, 1, -2 })
                            {
                                const int f2 = f + dd, m2 = tun[(size_t) s] + f2; if (f2 < 0 || f2 > kFrets || ! ok (i, m2)) continue;
                                bool ct = false, semi = false; for (int t : P.chords[(size_t) i].tones) { ct |= t == m2 % 12; semi |= ((m2 - t) % 12 + 12) % 12 == 1; }
                                if (ct || semi) continue;
                                f = f2; break;
                            }
                    }
                    if (bass && ! useGrid && nextSlot != i && gap >= 0.5 - 1e-6 && nextSlot < (int) P.voic.size() && er.p (pWalk))
                    {   // l'ultimo basso prima del cambio va per grado verso il basso dell'accordo dopo
                        const auto ns = sounding (nextSlot);
                        if (! ns.empty())
                        {
                            const int target = tun[(size_t) ns[0]] + P.voic[(size_t) nextSlot].fret[(size_t) ns[0]], cur = tun[(size_t) s] + f;
                            int best = -1, bc = 99;
                            for (int dm : { -2, -1, 1, 2 })
                            {
                                const int m2 = target + dm, f2 = m2 - tun[(size_t) s];
                                if (f2 < 0 || f2 > kFrets || ! ok (i, m2) || m2 == cur) continue;
                                if (std::abs (f2 - f) > 4) continue;
                                const int c2 = std::abs (m2 - cur); if (c2 < bc) { bc = c2; best = f2; }
                            }
                            if (best >= 0) f = best;
                        }
                    }
                    float vv = v + gv + (bass ? 0.07f : c == '1' && imp >= 3 ? 0.04f : 0.0f);
                    const double tt = juce::jmax (0.0, t + h + ms (4.0 * q++));   // pizzicate insieme: appena sfalsate
                    if (! bass && f >= 1 && S.emb > 0.01f && er.p (S.emb * 0.22f))
                    {   // abbellimento: hammer-on da una nota della scala sotto, sulla stessa corda
                        int g = -1; for (int dd : { 2, 1 }) if (f - dd >= 0 && ok (i, tun[(size_t) s] + f - dd)) { g = f - dd; break; }
                        if (g >= 0) { const double gl = juce::jmin (0.125, gap * 0.5); add (tt, gl + 0.02, s, g, vv * 0.95f, i); add (tt + gl, len, s, f, vv * 0.78f, i, false, false, 1); continue; }
                    }
                    add (tt, bass ? len * 1.5 : len, s, f, vv, i);
                }
            }
        }
        // generi che spingono: l'accordo nuovo dell'arpeggio arriva un sedicesimo prima
        if (! useGrid && lf.push > 0.01f)
            for (int i = 1; i < nSlots; ++i)
            {
                if (fixedAt (i)) continue;
                Rng pr (S.seed * 173u + (juce::uint32) i * 11u); if (! pr.p (lf.push * 0.5f)) continue;
                const double t0 = slotStart (i), nt = t0 - 0.25;
                bool busy = false; for (auto& e : P.ev) if (e.slot == i - 1 && e.beat > nt - 0.02 && e.beat < t0 - 0.02) busy = true;
                if (busy) continue;
                for (auto& e : P.ev) if (e.slot == i && std::abs (e.beat - t0) < 0.04) { e.beat -= 0.25; e.len += 0.25; }
            }
    }

    // --------------------------------------------------------------------------------------------- LEAD
    // --- melodia cantabile: frasi di 4 battute (domanda e risposta), motivo che torna, note d'arrivo sugli accordi, passi e salti piccoli, respiri
    using Cell = std::vector<std::pair<double, double>>;   // (attacco, durata) in battiti dentro la battuta
    struct CellSet { std::vector<Cell> M, R, E; };
    static CellSet cellSet (int style)
    {
        const double t = 1.0 / 3.0;
        switch (style)
        {
            case 1: return { { { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 2 } }, { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 2.5 } }, { { 0, t }, { t, t }, { 2 * t, t }, { 1, 2 }, { 3, 1 } }, { { 0.5, 0.5 }, { 1, 1 }, { 2, 2 } } },
                             { { { 0, 3 } }, { { 0.5, 0.5 }, { 1, 2.5 } }, { { 0, 2 }, { 2, 0.5 }, { 2.5, 1 } } },
                             { { { 0, 3 } }, { { 0, 1 }, { 1, 2.5 } }, { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 2.5 } } } };                                      // TRAP SCURO
            case 2: return { { { { 0, 2 * t }, { 2 * t, 2 * t }, { 4 * t, 2 * t }, { 2, 1.5 } }, { { 0, t }, { t, t }, { 2 * t, t }, { 1, 1 }, { 2, 2 * t }, { 8 * t, 2 * t }, { 10 * t, 2 * t } }, { { 0, 1 }, { 1, 2 * t }, { 5 * t, t }, { 2, 2 } } },
                             { { { 0, 1 }, { 1, 2 * t }, { 5 * t, t }, { 2, 1.5 } }, { { 0, 2 }, { 8 * t, 2 * t }, { 10 * t, 2 * t } } },
                             { { { 0, 2 * t }, { 2 * t, 2 * t }, { 4 * t, 2.5 } }, { { 0, 3 } } } };                                                         // DRILL
            case 3: return { { { { 0, 1.5 }, { 1.5, 0.25 }, { 1.75, 0.25 }, { 2, 0.25 }, { 2.25, 0.25 }, { 2.5, 1.5 } }, { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.25 }, { 1.75, 0.25 }, { 2, 2 } } },
                             { { { 0, 2 }, { 2.5, 0.25 }, { 2.75, 0.25 }, { 3, 1 } }, { { 0, 1 }, { 1, 0.5 }, { 1.5, 2 } } },
                             { { { 0, 0.25 }, { 0.25, 0.25 }, { 0.5, 0.25 }, { 0.75, 0.25 }, { 1, 2.5 } }, { { 0, 3 } } } };                                   // R&B RUN
            case 4: return { { { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 1.5 }, { 2.5, 0.5 }, { 3, 1 } }, { { 0, t }, { t, t }, { 2 * t, t }, { 1, 1 }, { 2, 1.5 } } },
                             { { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 1.5 } }, { { 0, 3 } } },
                             { { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 2.5 } }, { { 0, 3 } } } };                                                                   // BLUES
            case 5: return { { { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 0.5 }, { 2, 0.75 }, { 2.75, 0.75 }, { 3.5, 0.5 } }, { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 1.5 } } },
                             { { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 2 } }, { { 0.5, 0.25 }, { 0.75, 0.75 }, { 1.5, 0.5 }, { 2, 1.5 } } },
                             { { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 2 } }, { { 0, 3 } } } };                                                                 // LATIN
            case 6: return { { { { 0, 3 }, { 3, 1 } }, { { 0, 1.5 }, { 1.5, 2.5 } }, { { 0.5, 3.5 } } },
                             { { { 1, 3 } }, { { 0, 2 }, { 2, 2 } }, { { 0.5, 1 }, { 1.5, 2.5 } } },
                             { { { 0, 4 } }, { { 0.5, 3.5 } } } };                                                                                        // SPAZIO
            case 7: return { { { { 0, 0.5 }, { 0.75, 0.25 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2.5, 0.5 }, { 3, 0.75 } }, { { 0, 0.25 }, { 0.25, 0.25 }, { 0.75, 0.5 }, { 1.5, 0.5 }, { 2, 0.25 }, { 2.5, 0.5 }, { 3.25, 0.5 } } },
                             { { { 0, 0.5 }, { 0.75, 0.25 }, { 1, 0.5 }, { 1.5, 1 }, { 3, 0.75 } }, { { 0.5, 0.25 }, { 0.75, 0.5 }, { 1.5, 0.5 }, { 2, 1.5 } } },
                             { { { 0, 0.5 }, { 0.75, 0.25 }, { 1, 0.5 }, { 1.5, 2 } }, { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 2 } } } };                         // RIFF
            case 8: return { { { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 0.75 }, { 2.25, 0.75 }, { 3, 0.5 }, { 3.5, 0.5 } }, { { 0, 1.25 }, { 1.25, 1.25 }, { 2.5, 1.5 } }, { { 0.25, 0.5 }, { 1, 0.25 }, { 1.75, 1 }, { 3, 1 } } },
                             { { { 0, 0.75 }, { 1.5, 0.75 }, { 2.25, 1.75 } }, { { 0.5, 0.25 }, { 0.75, 0.75 }, { 2, 2 } }, { { 0, 0.25 }, { 0.25, 1.25 }, { 2.75, 1.25 } } },
                             { { { 0, 1.25 }, { 1.25, 2.75 } }, { { 0, 0.75 }, { 0.75, 3.25 } } } };                                                         // SPERIMENTALE: gruppi di 3 e di 5
            case 9: return { { { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 1 }, { 3, 1 } }, { { 0, 1 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 0.5 }, { 2.5, 1.5 } } },
                             { { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 1 }, { 2, 2 } }, { { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 2 } } },
                             { { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 3 } }, { { 0, 1 }, { 1, 3 } } } };                                                           // PLUGG
            case 10: return { { { { 0, 1.5 }, { 1.5, 1 }, { 2.5, 1.5 } }, { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 2.5 } } },
                              { { { 0.5, 1 }, { 1.5, 0.5 }, { 2, 2 } }, { { 0, 1 }, { 1, 0.5 }, { 1.5, 2.5 } } },
                              { { { 0, 1 }, { 1, 3 } }, { { 0, 4 } } } };                                                                                     // EMO
            default: return { { { { 0, 1 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 1.5 } }, { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 1 }, { 2, 0.5 }, { 2.5, 0.5 }, { 3, 1 } },
                                { { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 1 }, { 2.5, 0.5 }, { 3, 1 } }, { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 0.5 }, { 2, 2 } } },
                              { { { 0, 2 }, { 2.5, 0.5 }, { 3, 1 } }, { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 1.5 } }, { { 0, 1 }, { 1, 1 }, { 2, 1.5 } }, { { 0.5, 0.5 }, { 1, 2.5 } } },
                              { { { 0, 1 }, { 1, 1 }, { 2, 1.5 } }, { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 2.5 } }, { { 0, 3 } }, { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 1.5 } } } };   // MELODIA
        }
    }
    // sceglie una cella: con il mood "note lunghe" alto vince quella con meno note
    Cell pickCell (const std::vector<Cell>& L, Rng& r) const
    {
        Cell a = L[(size_t) r.i ((int) L.size())], b = L[(size_t) r.i ((int) L.size())];
        if (mk.longN > 0.55f) return a.size() <= b.size() ? a : b;
        if (mk.longN < 0.35f) return a.size() >= b.size() ? a : b;
        return a;
    }
    // densita' e pause applicate alla cella (una volta: la cella ripetuta resta uguale)
    Cell shape (Cell c, Rng& r, bool isEnd) const
    {
        Cell d;
        for (size_t k = 0; k < c.size(); ++k)
        {
            auto n = c[k];
            if (k > 0 && dens < 0.4f && n.first != std::floor (n.first) && r.p ((0.4f - dens) * 1.6f)) { d.back().second += n.second; continue; }
            if (dens > 0.7f && n.second >= 1.0 && n.first + n.second < 3.9 && ! (isEnd && k + 1 == c.size()) && r.p ((dens - 0.7f) * 2.0f)) { d.push_back ({ n.first, n.second * 0.5 }); d.push_back ({ n.first + n.second * 0.5, n.second * 0.5 }); continue; }
            d.push_back (n);
        }
        if (isEnd) { d.back().second = juce::jmax (d.back().second, (space > 0.5f ? 3.0 : 3.5) - d.back().first); }   // l'ultima nota della frase dura
        else if (d.size() > 2 && space > 0.35f && r.p (space * 0.5f)) d.pop_back();                                       // un respiro in piu'
        return d;
    }
    // sincope: una nota che cadeva sul battito arriva un ottavo o un sedicesimo prima (e dura di piu'); entrata dopo l'uno
    Cell syncCell (Cell c, Rng& r, float sync, float rest1) const
    {
        for (size_t k = 1; k < c.size(); ++k)
        {
            const double on = c[k].first;
            if (std::abs (on - std::round (on)) > 1e-6 || c[k].second < 0.5 || ! r.p (sync)) continue;
            const double nn = on - (r.p (0.6f) ? 0.5 : 0.25);
            if (nn < c[k - 1].first + 0.25 - 1e-6) continue;
            c[k - 1].second = juce::jmin (c[k - 1].second, nn - c[k - 1].first);
            c[k].second += on - nn; c[k].first = nn;
        }
        if (c.size() > 2 && c[0].first < 1e-6 && r.p (rest1))
        {   // si entra dopo l'uno
            const double sh = r.p (0.5f) ? 0.5 : 0.25;
            if (c[0].second > sh + 0.2) { c[0].first = sh; c[0].second -= sh; } else c.erase (c.begin());
        }
        return c;
    }
    void lead()
    {
        const int style = S.pattern;
        LeadFeel F = lf;
        switch (style)
        {
            case 6: F.leap = juce::jmax (F.leap, 0.45f); F.sync *= 0.5f; F.rep = 0.1f; break;
            case 7: F.rep = juce::jmax (F.rep, 0.6f); F.sync = juce::jmax (F.sync, 0.5f); break;
            case 8: F.leap = 0.7f; F.tension = juce::jmax (F.tension, 0.6f); F.sync = juce::jmax (F.sync, 0.6f); F.rest1 = juce::jmax (F.rest1, 0.5f); break;
            case 9: F.rep = juce::jmax (F.rep, 0.45f); F.leap = juce::jmax (F.leap, 0.45f); break;
            case 10: F.leap = juce::jmax (F.leap, 0.55f); F.tension = juce::jmax (F.tension, 0.4f); break;
            default: break;
        }
        const int lp = juce::jlimit (0, kFrets - 5, S.pos + mk.reg);
        // estensione cantabile: poco piu' di un'ottava attorno alla corda di Sol nella posizione
        const int centre = tun[3] + lp + (style == 2 ? 0 : style == 9 ? 5 : 3);
        const int lo = centre - 7, hi = centre + 9;
        const bool pent = style == 1 || style == 4 || style == 2 || style == 7 || style == 9;
        auto poolFor = [&] (int slot, bool chordOnly)
        {
            std::vector<int> v; const auto& ch = P.chords[(size_t) slot];
            for (int m = lo; m <= hi; ++m)
            {
                const int pc = m % 12; if (! ok (slot, m)) continue;
                bool ct = false; for (int t : ch.tones) ct |= t == pc;
                if (chordOnly && ! ct) continue;
                if (! chordOnly && pent && ! penta[(size_t) pc] && ! ct) continue;
                v.push_back (m);
            }
            return v;
        };
        auto nearestIn = [] (const std::vector<int>& v, int m) { int best = v.empty() ? m : v.front(); for (int x : v) if (std::abs (x - m) < std::abs (best - m)) best = x; return best; };
        auto idxIn = [] (const std::vector<int>& v, int m) { int bi = 0; for (int q = 0; q < (int) v.size(); ++q) if (std::abs (v[(size_t) q] - m) < std::abs (v[(size_t) bi] - m)) bi = q; return bi; };

        // 1. ritmo: motivo M, risposta R, chiusura E (scelti una volta), ripetuti secondo la forma
        Rng cr (S.seed * 3u + 17u); const auto CS = cellSet (style);
        const Cell M = syncCell (shape (pickCell (CS.M, cr), cr, false), cr, F.sync, F.rest1 * 0.5f), R1 = syncCell (shape (pickCell (CS.R, cr), cr, false), cr, F.sync, F.rest1), R2 = syncCell (shape (pickCell (CS.R, cr), cr, false), cr, F.sync, F.rest1);
        const Cell E1 = syncCell (shape (pickCell (CS.E, cr), cr, true), cr, F.sync * 0.5f, F.rest1 * 0.5f), E2 = syncCell (shape (pickCell (CS.E, cr), cr, true), cr, F.sync * 0.5f, 0.0f);
        const bool hyp = mk.repeat > 0.85f || style == 7;
        struct LN { double t, d; int m; bool strong; int bar, k; double tH = 0; };
        std::vector<LN> notes;
        std::vector<int> barStart;
        for (int b = 0; b < P.bars; ++b)
        {
            const int rl = role (b);
            const Cell* c = &M;
            if (rl == 1) c = hyp ? &M : (lifted (b) ? &R2 : &R1);
            if (rl == 3) c = (b == P.bars - 1) ? &E2 : &E1;
            Cell cc = *c;
            if (hyp && rl == 3) { cc = M; while (cc.size() > 1 && cc.back().first > 2.01) cc.pop_back(); cc.back().second = 4.0 - cc.back().first - 0.5; }
            barStart.push_back ((int) notes.size());
            for (size_t k = 0; k < cc.size(); ++k)
            {
                const double on = cc[k].first;
                const bool strong = std::abs (on - std::round (on)) < 1e-6 && ((int) std::round (on) % 2 == 0);
                notes.push_back ({ b * 4.0 + on, cc[k].second, 0, strong, b, (int) k, b * 4.0 + on });
            }
        }
        if (notes.empty()) return;
        // anticipo: la prima nota della battuta arriva prima della stanghetta, con la nota del nuovo accordo
        { Rng pr (S.seed * 89u + 3u);
          for (int b = 1; b < P.bars; ++b)
          {
              const int i0 = barStart[(size_t) b]; if (i0 >= (int) notes.size() || i0 == 0) continue;
              auto& n = notes[(size_t) i0]; if (std::abs (n.t - b * 4.0) > 1e-6 || ! pr.p (F.push)) continue;
              const double sh = pr.p (0.6f) ? 0.5 : 0.25;
              if (notes[(size_t) i0 - 1].t > n.t - sh - 0.2) continue;
              n.t -= sh; n.d += sh;
          } }
        // 2. note d'arrivo: la prima di ogni battuta e' una nota dell'accordo che segue la curva della frase
        static const float C[4][4] = { { 0.45f, 0.65f, 0.8f, 0.3f }, { 0.75f, 0.6f, 0.5f, 0.25f }, { 0.35f, 0.5f, 0.7f, 0.55f }, { 0.5f, 0.55f, 0.5f, 0.45f } };
        auto curve = [&] (int b) { float v = C[juce::jlimit (0, 3, mk.contour)][role (b)]; if (lifted (b) && role (b) != 3) v += 0.15f * mk.lift; return juce::jlimit (0.05f, 1.0f, v); };
        int prevT = -1;
        std::vector<int> target ((size_t) P.bars, 0);
        for (int b = 0; b < P.bars; ++b)
        {
            const auto& first = notes[(size_t) barStart[(size_t) b]];
            const int slot = slotAt (first.tH + 1e-6); const auto ct = poolFor (slot, true);
            const int want = lo + juce::roundToInt (curve (b) * (float) (hi - lo));
            int best = nearestIn (ct, want);
            if (prevT >= 0)
            {   // dalla nota d'arrivo precedente: meglio entro una quarta, mai oltre la sesta
                float bc = 1e9f;
                for (int x : ct) { const int iv = std::abs (x - prevT); float c = (float) std::abs (x - want) * 0.6f + (iv > 9 ? 50.0f : iv > 5 ? (float) (iv - 5) * 1.5f : 0.0f) + (iv == 6 ? 6.0f : 0.0f) + (iv == 0 ? 1.2f : 0.0f); if (c < bc) { bc = c; best = x; } }
            }
            target[(size_t) b] = best; prevT = best;
        }
        // 3. le note di ogni battuta: il motivo ripetuto conserva la sua forma (gli intervalli), il resto va per gradi verso la nota d'arrivo successiva
        std::vector<int> motifShape;   // intervalli del motivo, in gradi della scala
        int prev = target[0];
        for (int b = 0; b < P.bars; ++b)
        {
            const int s0 = barStart[(size_t) b], s1 = b + 1 < P.bars ? barStart[(size_t) b + 1] : (int) notes.size();
            const int rl = role (b), nextT = b + 1 < P.bars ? target[(size_t) b + 1] : target[0];
            const bool isMotif = rl == 0 || rl == 2 || (hyp && rl == 1);
            const bool useShape = isMotif && ! motifShape.empty() && (b > 0);
            Rng nr (S.seed * 613u + (juce::uint32) b * 31u);
            int forced = -1;
            for (int q = s0; q < s1; ++q)
            {
                auto& n = notes[(size_t) q];
                const int slot = slotAt (n.tH + 1e-6); const auto pool = poolFor (slot, false), ct = poolFor (slot, true);
                // tensione ammessa: una nota della scala che non sta a un semitono sopra una nota dell'accordo (niente nona bemolle)
                auto tensionOk = [&] (int mm) { for (int t : P.chords[(size_t) slot].tones) if (((mm - t) % 12 + 12) % 12 == 1) return false; return true; };
                if (pool.empty()) { n.m = prev; continue; }
                int m;
                const bool last = q == s1 - 1;
                const bool cadence = rl == 3 && last;
                if (forced >= 0 && q == s0 + 1 && ! cadence) { m = forced; forced = -1; }
                else if (q == s0 && ! cadence)
                {
                    m = target[(size_t) b];
                    // appoggiatura: si arriva un grado sopra la nota dell'accordo e si scende sulla nota dopo
                    if (b > 0 && s1 - s0 >= 2 && nr.p (F.tension * 0.4f))
                    {
                        const int ai = idxIn (pool, m) + 1;
                        if (ai < (int) pool.size()) { const int a = pool[(size_t) ai]; bool isCt = false; for (int x : ct) isCt |= x == a; if (! isCt && a - m <= 2 && tensionOk (a)) { forced = m; m = a; } }
                    }
                }
                else if (cadence)
                {   // chiusura: prima frase "domanda" (quinta o terza), alla fine "risposta" (fondamentale)
                    const bool answer = b == P.bars - 1 || (b % 8) == 7 || P.bars <= 4;
                    const auto& ch = P.chords[(size_t) slot];
                    std::vector<int> cand; for (int x : ct) { const int pc = x % 12; if (answer ? pc == ch.root : (pc == ch.fifth || pc == ch.third)) cand.push_back (x); }
                    m = nearestIn (cand.empty() ? ct : cand, prev);
                    if (std::abs (m - prev) == 6)
                    {   // la fondamentale sarebbe a un tritono: si chiude sulla terza o sulla quinta, che arrivano per grado o salto piccolo
                        int bm = m, bc = 99; for (int x : ct) { const int iv = std::abs (x - prev); if (iv != 6 && iv <= 5 && iv < bc) { bc = iv; bm = x; } }
                        m = bm;
                    }
                }
                else if (useShape && q - s0 - 1 < (int) motifShape.size())
                {
                    m = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, idxIn (pool, prev) + motifShape[(size_t) (q - s0 - 1)])];
                    // nella seconda volta una nota cambia (variazione), se il mood non e' ipnotico
                    if (! hyp && rl == 2 && q == s0 + 1 + nr.i (juce::jmax (1, s1 - s0 - 1)) && nr.p (0.6f)) m = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, idxIn (pool, m) + (nr.p (0.5f) ? 1 : -1))];
                }
                else
                {   // cammino verso la prossima nota d'arrivo: gradi congiunti, ogni tanto una nota di volta, salti solo se serve
                    const int remaining = s1 - q;   // note che mancano (questa compresa) prima della battuta dopo
                    const int ci = idxIn (pool, prev), ti = idxIn (pool, nextT); const int d = ti - ci;
                    int stp;
                    if (remaining >= 2 && nr.p (F.leap * 0.5f))
                    {   // salto: una terza o una quarta (di solito verso la nota d'arrivo, a volte via e poi si torna)
                        stp = (d >= 0 ? 1 : -1) * (2 + nr.i (2)); if (nr.p (0.3f)) stp = -stp;
                    }
                    else if (nr.p (F.rep * 0.35f)) stp = 0;   // nota ribattuta (ritmo sulla stessa altezza)
                    else if (std::abs (d) > remaining + 1) stp = (d > 0 ? 1 : -1) * juce::jmin (3, (std::abs (d) + remaining) / (remaining + 1));
                    else if (std::abs (d) <= 1 && remaining >= 2) stp = nr.p (0.8f) ? (nr.p (0.5f) ? 1 : -1) : 0;   // nota di volta
                    else stp = d > 0 ? 1 : d < 0 ? -1 : 0;
                    if (stp == 0 && ! nr.p (F.rep) && nr.p (0.75f)) stp = ci + 1 < (int) pool.size() && (ci == 0 || nr.p (0.5f)) ? 1 : -1;
                    m = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, ci + stp)];
                }
                // tempo forte e nota lunga: nota dell'accordo (la piu' vicina)
                if (! cadence && q != s0 && n.strong && n.d >= 1.0 && ! ct.empty() && ! (nr.p (F.tension * 0.6f) && tensionOk (m))) { bool isCt = false; for (int x : ct) isCt |= x == m; if (! isCt) m = nearestIn (ct, m); }
                // niente tritono e niente salti oltre la sesta
                if (q > 0 && ! cadence)
                {
                    int iv = std::abs (m - prev);
                    if (iv > 9) { const int o = m > prev ? m - 12 : m + 12; if (o >= lo && o <= hi) m = o; iv = std::abs (m - prev); }
                    if (iv == 6 || iv > 9) m = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, idxIn (pool, m) + (m > prev ? -1 : 1))];
                }
                else if (q > 0 && cadence && std::abs (m - prev) > 9) { const int o = m > prev ? m - 12 : m + 12; if (o >= lo - 2 && o <= hi + 2) m = o; }
                // al massimo due note uguali di fila (fuori dal motivo ripetuto): la terza si muove di un grado
                if (! cadence && q >= 2 && m == prev && notes[(size_t) q - 2].m == prev && ! (useShape && ! hyp) && ! (F.rep > 0.4f && nr.p (F.rep))) m = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, idxIn (pool, m) + (m > centre ? -1 : 1))];
                if (b == 0 && q > s0) motifShape.push_back (idxIn (pool, m) - idxIn (pool, prev));
                n.m = m; prev = m;
            }
        }
        // durate: legato cantabile fino alla nota dopo, salvo le pause volute
        for (size_t k = 0; k < notes.size(); ++k)
        {
            const double nt = k + 1 < notes.size() ? notes[k + 1].t : P.len();
            if (nt - (notes[k].t + notes[k].d) < 0.26) notes[k].d = nt - notes[k].t;
        }
        // ogni frase di 4 battute respira: se le sincopi e gli anticipi hanno chiuso tutte le pause, la nota lunga piu' tarda si accorcia
        for (int ph = 0; ph * 16 < (int) P.len(); ++ph)
        {
            bool br = false; int pick = -1;
            for (size_t k = 0; k < notes.size(); ++k)
            {
                if (notes[k].t < ph * 16 || notes[k].t >= ph * 16 + 16) continue;
                const double nt = k + 1 < notes.size() ? notes[k + 1].t : P.len();
                if (nt - (notes[k].t + notes[k].d) >= 0.5 || notes[k].d >= 2.0) br = true;
                if (notes[k].d >= 1.0 || pick < 0 || notes[k].d > notes[(size_t) pick].d) pick = (int) k;
            }
            if (! br && pick >= 0 && notes[(size_t) pick].d > 0.75) notes[(size_t) pick].d -= 0.55;
        }
        // corde e tasti: la mano resta nel box e si sposta poco
        double hand = lp + 1.5; int lastS = -1;
        struct Pos { int s, f; }; std::vector<Pos> pos;
        for (auto& n : notes)
        {
            Pos best { -1, 0 }; double bc = 1e9;
            for (int s = 0; s < kStr; ++s)
            {
                const int f = n.m - tun[(size_t) s]; if (f < 0 || f > kFrets) continue;
                double c = std::abs (f - hand) * 1.0 + (f == 0 ? 1.5 : 0.0) + (lastS >= 0 ? std::abs (s - lastS) * 0.35 : 0.0);
                if (f < lp - 1 || f > lp + 4) c += 4.0;
                if (c < bc) { bc = c; best = { s, f }; }
            }
            pos.push_back (best); if (best.s >= 0) { hand += (best.f - hand) * 0.25; lastS = best.s; }
        }
        // tecniche
        const double bendT = 0.14;
        for (size_t k = 0; k < notes.size(); ++k)
        {
            auto n = notes[k]; auto ps = pos[k]; if (ps.s < 0) continue;
            const int slot = slotAt (n.tH + 1e-6); ++grpN;
            const double t = juce::jmax (0.0, n.t + hum()); const double nextT = k + 1 < notes.size() ? notes[k + 1].t : P.len();
            double len = juce::jmin (n.d, nextT - n.t) - 0.02;
            float v = (n.strong ? 0.74f : 0.62f) + 0.12f * S.dyn * (n.strong ? 1.0f : -0.5f) + hv();
            bool bent = false, legato = false;
            const float T = S.tech;
            // legato (hammer-on / pull-off) o scivolata fra note vicine sulla stessa corda
            if (k > 0 && pos[k - 1].s == ps.s && notes[k].t - (notes[k - 1].t + notes[k - 1].d) < 0.01)
            {
                const int iv = std::abs (n.m - notes[k - 1].m);
                const bool prevBent = std::any_of (P.bend.begin(), P.bend.end(), [&] (const Bend& b) { return b.beat > notes[k - 1].t && b.beat < n.t && b.semis != 0; });
                if (! prevBent && iv >= 1 && iv <= 3 && n.d <= 0.5 && mr.p (T * (style == 3 ? 0.8f : 0.45f))) legato = true;
                else if (! prevBent && iv >= 3 && iv <= 5 && mr.p (T * (style == 2 ? 0.5f : 0.2f))) legato = true;
            }
            // bend verso la nota (da una nota della scala sotto), solo sulle note lunghe e con la corda gia' premuta
            if (! legato && n.d >= 0.7 && T > 0.01f && mr.p (T * (style == 4 || style == 1 ? 0.6f : style == 0 ? 0.15f : 0.3f)))
            {
                for (int amt : { 2, 1 })
                {
                    const int from = n.m - amt, f = ps.f - amt;
                    if (f >= 1 && ok (slot, from))
                    {
                        if (style == 1 && mr.p (0.4f) && ok (slot, n.m + amt) && ps.f + amt <= kFrets && amt == 2) break;   // sotto: pre-bend e rilascio
                        add (t, len, ps.s, f, v, slot); P.ev.back().lead = true;
                        const double b0 = t + 0.03 + 0.03 * hr.f(), bl = bendT + 0.06 * hr.f();
                        for (int q = 0; q <= 8; ++q) { const double x = q / 8.0; P.bend.push_back ({ b0 + bl * x, (float) (amt * (0.5 - 0.5 * std::cos (x * juce::MathConstants<double>::pi))), ps.s }); }
                        if (n.d >= 1.0 && mr.p (0.4f + T * 0.5f)) vibrato (b0 + bl + 0.1, t + len - 0.05, (float) amt, ps.s, 0.35f);
                        P.bend.push_back ({ t + len + 0.005, 0.0f, ps.s });
                        bent = true; break;
                    }
                }
                if (! bent && style == 1 && ps.f + 2 <= kFrets && ok (slot, n.m + 2) && n.d >= 1.0)
                {   // pre-bend: si sente prima la nota sopra, poi scende sulla nota
                    add (t, len, ps.s, ps.f, v, slot); P.ev.back().lead = true;
                    P.bend.push_back ({ t - 0.01, 2.0f, ps.s });
                    const double b0 = t + 0.25, bl = 0.25;
                    for (int q = 1; q <= 8; ++q) { const double x = q / 8.0; P.bend.push_back ({ b0 + bl * x, (float) (2.0 * (0.5 + 0.5 * std::cos (x * juce::MathConstants<double>::pi))), ps.s }); }
                    P.bend.push_back ({ t + len + 0.005, 0.0f, ps.s });
                    bent = true;
                }
            }
            if (bent) continue;
            // scivolata d'entrata (dopo una pausa), con il pitch bend: si arriva da un tono sotto
            if (! legato && (k == 0 || n.t - (notes[k - 1].t + notes[k - 1].d) > 0.2) && ps.f >= 2 && mr.p (T * (style == 2 || style == 5 ? 0.45f : 0.15f)))
            {
                add (t, len, ps.s, ps.f, v, slot); P.ev.back().lead = true;
                P.bend.push_back ({ t - 0.005, -2.0f, ps.s });
                for (int q = 1; q <= 6; ++q) { const double x = q / 6.0; P.bend.push_back ({ t + 0.1 * x, (float) (-2.0 * (1.0 - x)), ps.s }); }
                if (n.d >= 1.0 && mr.p (T)) { vibrato (t + 0.35, t + len - 0.05, 0.0f, ps.s, 0.25f); P.bend.push_back ({ t + len + 0.005, 0.0f, ps.s }); }
                continue;
            }
            if (legato) { auto& pe = P.ev.back(); if (pe.lead && pe.str == ps.s) pe.len = (t - pe.beat) + 0.03; }
            add (t, len, ps.s, ps.f, legato ? v * 0.8f : v, slot, false, false, legato ? (std::abs (n.m - notes[k - 1].m) >= 3 ? 2 : 1) : 0); P.ev.back().lead = true;
            if (n.d >= 1.0 && mr.p (T * 0.8f + 0.1f)) { vibrato (t + n.d * 0.35, t + len - 0.05, 0.0f, ps.s, 0.22f); P.bend.push_back ({ t + len + 0.005, 0.0f, ps.s }); }
            // doppie note: BLUES quarta sopra sulla corda vicina, LATIN terza della scala sotto
            if ((style == 4 || style == 5) && n.d >= 0.5 && mr.p ((T + 0.2f) * 0.45f))
            {
                if (style == 4 && ps.s < kStr - 1)
                {
                    const int s2 = ps.s + 1; for (int f2 = ps.f - 1; f2 <= ps.f + 1; ++f2) { const int m2 = tun[(size_t) s2] + f2; if (f2 >= 0 && m2 - n.m >= 3 && m2 - n.m <= 5 && ok (slot, m2)) { add (t + ms (3), len, s2, f2, v * 0.85f, slot); P.ev.back().lead = true; break; } }
                }
                else if (style == 5 && ps.s > 0)
                {
                    const int s2 = ps.s - 1; for (int f2 = ps.f - 1; f2 <= ps.f + 3; ++f2) { const int m2 = tun[(size_t) s2] + f2; if (f2 >= 0 && n.m - m2 >= 3 && n.m - m2 <= 4 && ok (slot, m2)) { add (t + ms (2), len, s2, f2, v * 0.85f, slot); P.ev.back().lead = true; break; } }
                }
            }
        }
    }
    void vibrato (double a, double b, float centre, int s, float depth)
    {
        if (b - a < 0.15) return;
        const double per = S.bpm / 60.0 / 5.6;   // 5.6 Hz in battiti
        for (double x = a; x < b; x += per / 12.0)
        {
            const double env = juce::jmin (1.0, (x - a) / (per * 2.0));
            const double ph = juce::MathConstants<double>::twoPi * (x - a) / per;
            // sul bend la vibrazione scende dalla nota (si molla un po' la corda), altrimenti oscilla attorno alla nota
            const float off = centre > 0 ? -(float) (depth * env * (0.5 - 0.5 * std::cos (ph))) : (float) (depth * 0.6 * env * std::sin (ph));
            P.bend.push_back ({ x, centre + off, s });
        }
        P.bend.push_back ({ b, centre, s });
    }

    // --------------------------------------------------------------------------------------------- pulizia finale
    void finish()
    {
        const double L = P.len();
        for (auto& e : P.ev) e.vel = juce::jlimit (0.06f, 1.0f, e.vel * barVel ((int) (e.beat / 4.0)));   // dinamica della frase
        // inizio di ogni accordo (primo colpo dello slot): le note dell'accordo prima si chiudono li' (la mano cambia posizione)
        std::vector<double> first ((size_t) nSlots, 1e9);
        for (auto& e : P.ev) if (! e.lead) first[(size_t) e.slot] = juce::jmin (first[(size_t) e.slot], e.beat);
        for (auto& e : P.ev)
        {
            double end = e.beat + e.len;
            if (! e.lead)
                for (int j = e.slot + 1; j < nSlots; ++j)
                    if (first[(size_t) j] < 1e8) { end = juce::jmin (end, first[(size_t) j] - 0.01); break; }
            for (auto& c : P.chokes) if (c.beat > e.beat + 0.02 && c.beat < end) end = c.beat;
            end = juce::jmin (end, L - 0.005);
            e.len = juce::jmax (0.02, end - e.beat);
        }
        // una corda suona una nota alla volta: la nuova pizzicata ferma la precedente (il legato si sovrappone appena)
        std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
        for (int s = 0; s < kStr; ++s)
        {
            Ev* prev = nullptr;
            for (auto& e : P.ev)
            {
                if (e.str != s) continue;
                if (prev != nullptr && e.art != 0 && e.beat - (prev->beat + prev->len) < 0.15) prev->len = e.beat - prev->beat + 0.03;
                else if (prev != nullptr && prev->beat + prev->len > e.beat - 0.004) prev->len = juce::jmax (0.015, e.beat - prev->beat - 0.004);
                prev = &e;
            }
        }
        // la stessa altezza su due corde (unisono): nel MIDI e' la stessa nota, quindi la prima si chiude prima che parta la seconda
        { std::array<Ev*, 128> lastOf {}; for (auto& e : P.ev) { auto*& pv = lastOf[(size_t) juce::jlimit (0, 127, e.note)]; if (pv != nullptr && pv->beat + pv->len > e.beat - 0.004) pv->len = juce::jmax (0.01, e.beat - pv->beat - 0.004); pv = &e; } }
        P.ev.erase (std::remove_if (P.ev.begin(), P.ev.end(), [L] (const Ev& e) { return e.beat >= L || e.beat < 0; }), P.ev.end());
        std::stable_sort (P.bend.begin(), P.bend.end(), [] (const Bend& a, const Bend& b) { return a.beat < b.beat; });
        for (auto& b : P.bend) b.beat = juce::jlimit (0.0, L - 0.001, b.beat);
        if (! P.bend.empty() && P.bend.back().semis != 0) P.bend.push_back ({ L - 0.001, 0.0f, P.bend.back().str });
    }
};

// ------------------------------------------------------------------------------------------------ VARIAZIONE
// Il pattern scelto si ripete uguale a ogni battuta: qui si fa vivere come lo suonerebbe un musicista.
// La prima battuta di ogni frase (4 battute) resta la "proposta"; le altre cambiano poco: un colpo debole che salta o si sposta
// di un sedicesimo, un'ottava (linee a una voce), una ripetuta in levare, dinamica che respira sulla frase,
// e a fine frase un'anacrusi per grado verso la battuta dopo. Solo note della scala o dell'accordo gia' presenti.
inline void varyPart (Part& P, float amt, juce::uint32 seed, const std::array<bool, 12>& scale, bool mono, int lo, int hi, const std::vector<int>& tun = {}, float breathe = 0.0f)
{
    if (amt <= 0.001f || P.ev.empty()) return;
    // chitarra: ogni nota cambiata deve stare su una corda vera (tasto 0..17, vicino a dove sta la mano)
    auto place = [&tun] (Ev& e, int note) { if (tun.empty()) { e.note = note; return true; } int bs = -1, bd = 99; for (int k = 0; k < (int) tun.size(); ++k) { const int f = note - tun[(size_t) k]; if (f < 0 || f > 17) continue; const int d = std::abs (f - e.fret) + (k == e.str ? 0 : 1); if (d < bd) { bd = d; bs = k; } } if (bs < 0) return false; e.note = note; e.str = bs; e.fret = note - tun[(size_t) bs]; return true; };
    Rng r (seed * 2246822519u + 0x5bd1e995u);
    const double L = P.len();
    auto barOf = [] (double t) { return (int) std::floor (t / 4.0 + 1e-6); };
    auto bentAt = [&P] (const Ev& e) { for (auto& b : P.bend) if (b.beat >= e.beat - 0.01 && b.beat <= e.beat + e.len + 0.01) return true; return false; };
    // colpi: note insieme (pennata) contano come uno
    struct Hit { std::vector<size_t> idx; double t; int layer; };
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    std::vector<Hit> hits;
    for (size_t i = 0; i < P.ev.size(); ++i)
    {
        const auto& e = P.ev[i]; bool joined = false;
        if (! mono) for (auto it = hits.rbegin(); it != hits.rend() && it->t > e.beat - 0.1; ++it) if (it->layer == e.layer && e.beat - it->t < 0.09) { it->idx.push_back (i); joined = true; break; }
        if (! joined) hits.push_back ({ { i }, e.beat, e.layer });
    }
    std::vector<bool> dead (P.ev.size(), false);
    auto weak = [] (double t) { const double f = t - std::floor (t + 1e-6); return f > 0.05 && std::abs (f - 0.5) > 0.05; };   // non su un battito ne' a meta'
    auto freeAt = [&] (double t, int layer) { for (auto& h : hits) if (h.layer == layer && std::abs (h.t - t) < 0.12) return false; return true; };
    std::vector<Ev> extra;
    for (int b = 0; b < P.bars; ++b)
    {
        const int ph = b % 4; std::vector<size_t> inBar;
        for (size_t h = 0; h < hits.size(); ++h) if (barOf (hits[h].t) == b) inBar.push_back (h);
        // dinamica della frase: la terza battuta spinge, la quarta respira
        static const float arc[4] = { 1.0f, 0.95f, 1.05f, 0.93f };
        const float bv = 1.0f + (arc[ph] - 1.0f) * (0.5f + amt) + r.g() * 0.02f * amt;
        for (auto h : inBar) for (auto i : hits[h].idx) P.ev[i].vel = juce::jlimit (0.06f, 1.0f, P.ev[i].vel * bv);
        if (ph == 0 || inBar.size() < 2) continue;   // la proposta resta com'e'
        if (breathe > 0.0f && (ph == 1 || ph == 3) && inBar.size() > 4 && r.p (breathe))
        {   // respiro: un battito si svuota e la nota sul battere resta a suonare (la risposta e la chiusura respirano)
            const int bt = ph == 3 ? 2 : (r.p (0.5f) ? 2 : 3); const double t0 = b * 4.0 + bt, t1 = t0 + 1.0; bool keepFirst = true;
            for (auto h : inBar)
            {
                auto& H = hits[h]; if (H.t < t0 - 0.06 || H.t >= t1 - 0.06) continue;
                bool art = false; for (auto i : H.idx) art |= P.ev[i].art != 0;
                if (keepFirst && std::abs (H.t - t0) < 0.08 && ! art) { keepFirst = false; for (auto i : H.idx) P.ev[i].len = juce::jmax (P.ev[i].len, 0.9); continue; }
                if (! art) for (auto i : H.idx) dead[i] = true;
            }
        }
        for (auto h : inBar)
        {
            auto& H = hits[h]; bool skip = false; for (auto i : H.idx) skip |= P.ev[i].art != 0 || bentAt (P.ev[i]);
            if (skip || ! weak (H.t)) continue;
            const float w = std::abs (H.t - std::floor (H.t) - 0.5) < 0.05 ? 0.55f : 1.0f;   // i levare di ottavo cambiano meno dei sedicesimi
            if (inBar.size() > 3 && r.p (amt * 0.3f * w)) { for (auto i : H.idx) dead[i] = true; continue; }       // salta
            if (r.p (amt * 0.3f * w))
            {   // si sposta di un sedicesimo (anticipo o ritardo), se il posto e' libero e resta nella battuta
                const double d = r.p (0.5f) ? 0.25 : -0.25, nt = H.t + d;
                if (nt >= b * 4.0 && nt <= b * 4.0 + 3.8 && freeAt (nt, H.layer)) { for (auto i : H.idx) { P.ev[i].beat += d; P.ev[i].len = juce::jmax (0.05, P.ev[i].len - (d > 0 ? d : 0.0)); } H.t = nt; }
            }
        }
        // un colpo in piu' nel vuoto dopo un colpo: pennata stoppata (accordi) o ripetuta leggera (note singole)
        if (r.p (amt * 0.6f))
        {
            const auto h = inBar[(size_t) r.i ((int) inBar.size())]; const auto& H = hits[h]; const double nt = H.t + (r.p (0.6f) ? 0.25 : 0.5);
            bool okH = nt <= b * 4.0 + 3.8 && freeAt (nt, H.layer); for (auto i : H.idx) okH &= P.ev[i].art == 0 && ! bentAt (P.ev[i]);
            if (okH) for (auto i : H.idx) { Ev x = P.ev[i]; x.beat = nt + (P.ev[i].beat - H.t); x.len = H.idx.size() > 1 ? 0.08 : 0.15; x.vel = P.ev[i].vel * 0.55f; x.mute = H.idx.size() > 1; extra.push_back (x); }
        }
        // note singole (arpeggi, lead, basso): ogni tanto un'ottava sopra o sotto
        for (auto h : inBar)
        {
            const auto& H = hits[h]; if (H.idx.size() != 1 || dead[H.idx[0]]) continue;
            auto& e = P.ev[H.idx[0]]; if (e.art != 0 || e.mute || bentAt (e) || std::abs (e.beat - b * 4.0) < 0.05) continue;
            if (r.p (amt * 0.12f)) { const int n = e.note + (r.p (0.5f) ? 12 : -12); if (n >= lo && n <= hi) place (e, n); }
        }
        if (mono)
        {
            if (ph == 3 && b + 1 < P.bars + 1 && r.p (amt * 0.55f))
            {   // anacrusi: l'ultimo battito diventa due o tre note per grado verso la prima nota della battuta dopo
                const double t0 = b * 4.0 + 3.0; int target = -1, layer = 0;
                for (auto& h : hits) if (h.t >= (b + 1) * 4.0 - 0.01) { target = P.ev[h.idx[0]].note; layer = h.layer; break; }
                if (target < 0) for (auto& h : hits) { target = P.ev[h.idx[0]].note; layer = h.layer; break; }   // giro che ricomincia
                bool clean = true; for (auto h : inBar) for (auto i : hits[h].idx) if (P.ev[i].beat >= t0 - 0.01 && (P.ev[i].art != 0 || bentAt (P.ev[i]))) clean = false;
                if (target >= 0 && clean)
                {
                    for (auto h : inBar) for (auto i : hits[h].idx) if (P.ev[i].beat >= t0 - 0.01 && P.ev[i].layer == layer) dead[i] = true;
                    const int n = r.p (0.5f) ? 2 : 3; const int dir = r.p (0.5f) ? 1 : -1; int note = target;
                    std::vector<int> run; for (int k = 0; k < n; ++k) { for (int z = 0; z < 12; ++z) { note += dir; if (scale[(size_t) (((note % 12) + 12) % 12)]) break; } run.push_back (note); }
                    std::reverse (run.begin(), run.end());
                    const double st = n == 2 ? 0.5 : 1.0 / 3.0; float v = 0.5f;
                    for (int k = 0; k < n; ++k) { int nn = run[(size_t) k]; while (nn < lo) nn += 12; while (nn > hi) nn -= 12; Ev x = P.ev[hits[inBar.back()].idx[0]]; x.beat = t0 + 0.5 * (n == 2) + k * (n == 2 ? 0.25 : st); x.len = 0.2; x.vel = v += 0.08f; x.layer = layer; x.art = 0; x.mute = false; x.pm = false; if (place (x, nn)) extra.push_back (x); }
                }
            }
        }
    }
    std::vector<Ev> out; out.reserve (P.ev.size() + extra.size());
    for (size_t i = 0; i < P.ev.size(); ++i) if (! dead[i]) out.push_back (P.ev[i]);
    for (auto& x : extra) if (x.beat >= 0 && x.beat < L) out.push_back (x);
    std::stable_sort (out.begin(), out.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    if (mono)
    {   // due note quasi insieme sullo stesso strato: resta la prima
        std::vector<Ev> k2; for (auto& e : out) { bool dup = false; for (auto it = k2.rbegin(); it != k2.rend() && e.beat - it->beat < 0.1; ++it) if (it->layer == e.layer && e.beat - it->beat < 0.06 && e.art != 2) { dup = true; break; } if (! dup) k2.push_back (e); }
        out = std::move (k2);
    }
    if (mono)
    {   // una voce per strato: ogni nota chiude quella prima
        for (size_t k = 0; k < out.size(); ++k) for (size_t j = k + 1; j < out.size(); ++j) if (out[j].layer == out[k].layer) { if (out[j].art != 2 && out[k].beat + out[k].len > out[j].beat - 0.004) out[k].len = juce::jmax (0.03, out[j].beat - out[k].beat - 0.004); break; }
    }
    if (! tun.empty())
    {   // chitarra: una corda suona una nota alla volta (anche dopo gli spostamenti)
        for (size_t k = 0; k < out.size(); ++k) for (size_t j = k + 1; j < out.size(); ++j)
            if (out[j].layer == out[k].layer && out[j].str == out[k].str && out[j].beat > out[k].beat + 1e-9) { if (out[k].beat + out[k].len > out[j].beat - 0.004) out[k].len = juce::jmax (0.02, out[j].beat - out[k].beat - 0.004); break; }
        out.erase (std::remove_if (out.begin(), out.end(), [] (const Ev& e) { return e.len < 0.025 && ! e.mute; }), out.end());
    }
    for (auto& e : out) e.len = juce::jmax (0.02, juce::jmin (e.len, L - 0.005 - e.beat));
    P.ev = std::move (out);
}
// HOOK: il motivo di due battute (Idioms.h) che ritorna: M, M con la fine cambiata, M, chiusura. Lo usano Guitar (LEAD: HOOK) e Piano.
// G e' il generatore: deve avere S, P, nSlots, inScale, dens, space, ok, chordTone, tensionOk, scaleNeighbor, slotAt, slotEnd
struct HookNote { double t, len; int note, slot; float v; };
template <class G> std::vector<HookNote> makeHook (const G& g, int idx, juce::uint32 seed, float vary, int topT)
{
    const auto H = parseHook (hookOf (idx).seq); std::vector<HookNote> out; Rng r (seed * 61u + 5u); const auto& P = g.P;
    auto keyStep = [&] (int n, int k) { const int d = k > 0 ? 1 : -1; for (int q = 0; q < std::abs (k); ++q) { do n += d; while (! g.inScale[(size_t) (((n % 12) + 12) % 12)]); } return n; };
    double mean = 0; for (auto& h : H) mean += h.st; mean /= (double) H.size();
    const int want = topT + 1 + r.i (5) - 2 - (int) std::lround (mean * 1.7);
    auto triad = [&] (int m) { const auto& c = P.chords[0]; const int pc = ((m % 12) + 12) % 12; return pc == c.root || pc == c.third || pc == c.fifth; };
    int A = want; for (int d = 0; d < 7; ++d) { if (triad (want + d)) { A = want + d; break; } if (triad (want - d)) { A = want - d; break; } }
    if (idx >= kHScuri)
    {   // gli hook scuri si appoggiano dove la scala ha il semitono sopra: 5-6b in minore, 1-2b in frigio
        for (int d = 0; d < 9; ++d) { bool ok = false; for (int q : { want - 3 + d, want - 3 - d }) if (triad (q) && g.inScale[(size_t) (((q + 1) % 12 + 12) % 12)]) { A = q; ok = true; break; } if (ok) break; }
    }
    const int endVar = r.i (3), lo = topT - 10, hi = topT + 13;
    for (int u = 0; u * 2 < P.bars; ++u)
    {
        const int um = P.bars <= 2 ? 0 : P.bars <= 4 ? (u % 2 == 0 ? 0 : 3) : u % 4; int prev = -1, carry = 0;   // carry: se una nota forte si sposta sull'accordo, le deboli la seguono
        for (size_t q = 0; q < H.size(); ++q)
        {
            auto h = H[q]; const double tb = u * 8.0 + h.pos; if (tb >= P.len() - 0.05) break; const bool strong = std::fmod (h.pos, 2.0) < 1e-6 || h.len >= 0.75;
            if (idx < kHooks0 && g.dens < 0.3f && ! strong && h.len < 0.4) continue; const bool second = h.pos >= 4.0; bool last = q + 1 == H.size();
            if (um == 1 && second && vary > 0.1f) h.st = endVar == 0 ? h.st - 1 : endVar == 1 ? -h.st : h.st + 1;
            if (um == 3 && second) { if (q > 0 && H[q - 1].pos >= 4.0) break; last = true; h.len = g.space > 0.5f ? 2.0 : 3.0; h.st = 0; }
            const int i = g.slotAt (tb + 1e-6); int n = h.st == 0 ? A : keyStep (A, h.st); const int raw = n; if (! strong && ! last && carry != 0) n = keyStep (n, carry);
            if ((strong || last) && ! g.chordTone (i, n) && (! g.tensionOk (i, n) || ! g.ok (i, n) || last || h.len >= 1.5))
            { int best = n, bc = 99; for (int d = -4; d <= 4; ++d) if (g.chordTone (i, n + d)) { const int c = std::abs (d) * 2 + (n + d == prev && ! last ? 7 : 0); if (c < bc) { bc = c; best = n + d; } } n = best; }
            if (strong || last) { carry = 0; for (int m = raw; m != n && std::abs (carry) < 4; ) { m += n > m ? 1 : -1; if (g.inScale[(size_t) (((m % 12) + 12) % 12)]) carry += n > raw ? 1 : -1; } }
            if (um == 3 && last) { const int t3 = P.chords[(size_t) i].root; for (int d = 0; d < 7; ++d) if (((n - d) % 12 + 12) % 12 == t3 && (i == g.nSlots - 1 || d < 5)) { n -= d; break; } }
            if (! g.ok (i, n)) n = g.scaleNeighbor (i, n, n > prev ? 1 : -1); while (n > hi) n -= 12; while (n < lo) n += 12;
            double len = juce::jmin (h.len * (h.len < 0.6 ? 0.92 : 0.96), P.len() - tb - 0.02); const int j = g.slotAt (tb + len - 0.05); if (j != i && (! g.ok (j, n) || ! g.tensionOk (j, n))) len = juce::jmax (0.2, g.slotEnd (i) - tb - 0.02);
            const float v = 0.7f + (std::fmod (h.pos, 4.0) < 1e-6 ? 0.06f : 0.0f) + (h.len >= 1.0 ? 0.04f : 0.0f) + (prev >= 0 ? juce::jlimit (-0.05f, 0.08f, 0.015f * (float) (n - prev)) : 0.0f) - (last ? 0.06f : 0.0f) + (um == 2 ? 0.03f : 0.0f);
            if (g.dens > 0.7f && prev >= 0 && ! out.empty() && strong && h.pos > 0.3 && tb - (out.back().t + out.back().len) > -0.1 && out.back().len >= 0.7 && std::abs (n - prev) >= 3)
            { const int pn = g.scaleNeighbor (i, n, n > prev ? -1 : 1); out.back().len = juce::jmax (0.2, tb - 0.25 - out.back().t - 0.02); const int pi = g.slotAt (tb - 0.25 + 1e-6); if (g.ok (pi, pn)) out.push_back ({ tb - 0.25, 0.22, pn, pi, v - 0.14f }); }
            out.push_back ({ tb, len, n, i, v }); prev = n; if (um == 3 && last) break;
        }
    }
    return out;
}
inline void Gen::hookLead()
{
    const int idx = S.pattern >= 14 ? kHScuri + juce::jmin (7, S.pattern - 14) : S.pattern == 12 ? kHooks0 + (int) (S.seed * 2654435761u >> 16) % 4 : S.pattern == 13 ? kHooks0 + 4 + (int) (S.seed * 2654435761u >> 16) % 4 : (int) (S.seed * 2654435761u >> 16) % kHooks0; int near = juce::jmax (3, S.pos + 3), prevStr = -1; double prevEnd = -1;
    for (auto& m : makeHook (*this, idx, S.seed, S.vary, 72 + mk.reg))
    {
        int s = 0, f = 0; if (! fretFor (m.note, near, s, f)) continue; ++grpN; const double t = juce::jmax (0.0, sw (m.t, 0.25) + hum()); const float v = 0.7f + (m.v - 0.7f) * (0.6f + S.dyn) + hv() * 0.5f;
        if (m.len >= 0.7 && f >= 2 && mr.p (S.emb * 0.35f)) { const int gn = scaleNeighbor (m.slot, m.note, -1), gf = f - (m.note - gn); if (gf >= 0 && m.note - gn <= 2) { add (juce::jmax (0.0, t - 0.09), 0.09, s, gf, v * 0.7f, m.slot); P.ev.back().lead = true; } }
        add (t, m.len, s, f, v, m.slot, false, false, s == prevStr && t - prevEnd < 0.06 && mr.p (S.tech * 0.4f) ? 1 : 0); P.ev.back().lead = true; near += (f - near) / 2; prevStr = s; prevEnd = t + m.len;
    }
}
inline Part generate (const Settings& S)
{
    Part P; P.bars = juce::jlimit (1, 16, S.bars);
    Gen G (S, P);
    G.slotLen = juce::jmin (P.len(), S.perBar >= 2 ? 2.0 : S.perBar == 0 ? 8.0 : 4.0); G.nSlots = juce::jmax (1, (int) std::round (P.len() / G.slotLen)); std::vector<int> tlCodes;
    if (! S.tl.empty()) { double t = 0; for (int i = 0; t < P.len() - 0.05 && i < 512; ++i) { const auto& c = S.tl[(size_t) (i % (int) S.tl.size())]; G.bnd.push_back (t); tlCodes.push_back (c.code); G.cellStrum.push_back (c.strum); t += juce::jmax (0.125, c.beats); } G.nSlots = (int) G.bnd.size(); G.bnd.push_back (P.len()); }
    G.inScale = scaleSet (S.key, S.scale); G.penta = pentaSet (S.key, S.scale);
    G.lf = leadFeel (S.genre); G.setBounds (S.slotOff);
    std::vector<int> prog = S.prog; if (prog.empty()) prog = progressions (S.genre).front();
    // accordo di ogni slot: quello del giro, o quello cambiato a mano nel piano roll per quello slot soltanto
    auto codeAt = [&] (int i) { if (! tlCodes.empty()) return tlCodes[(size_t) i]; const auto it = S.slotOv.find (i); return it != S.slotOv.end() ? it->second : prog[(size_t) (i % (int) prog.size())]; };
    juce::Random vr ((juce::int64) S.seed * 31 + 7);
    const auto tun = tuning (S.tuning);
    // colore dal mood quando COLORE e' AUTO
    Settings S2 = S; if (S2.color < 0 && G.mk.color >= 0) S2.color = (float) G.mk.color;
    // linea alta: una nota per accordo che canta (passi piccoli, note comuni tenute, curva della frase); i voicing la mettono in cima
    int topPrev = -1; Rng tr (S.seed * 5u + 99u);
    const int tLo = tun[4] + juce::jmax (0, S.pos + G.mk.reg), tHi = tun[5] + S.pos + G.mk.reg + 4;
    const bool useTop = S.mode != LEAD && S.vstyle != V_POWER;
    for (int i = 0; i < G.nSlots; ++i)
    {
        int code = codeAt (i);
        // interscambio automatico (solo se alzato): il V maggiore in minore, il iv minore in maggiore
        if (codeDeg (code) < 10 && S.borrow > 0.001f && canBorrow (S.scale, codeDeg (code)) && S.slotOv.find (i) == S.slotOv.end())
        {
            const int nxt = codeDeg (codeAt ((i + 1) % G.nSlots)) % 10;
            const float pr = S.borrow * (nxt == 0 ? 0.9f : 0.45f);
            Rng bq (borrowSeed (S.prog, i)); if (bq.p (pr)) code += 10;   // dipende solo dal giro: cambiare modo o VARIA non cambia gli accordi
        }
        Chord c = slotChord (S2, code);
        const Voicing* pv = i > 0 ? &P.voic.back() : nullptr;
        int top = -1;
        if (useTop)
        {
            const double x = (double) i / juce::jmax (1, G.nSlots - 1);
            static const float K[4][3] = { { 0.4f, 0.75f, 0.45f }, { 0.75f, 0.55f, 0.3f }, { 0.3f, 0.5f, 0.75f }, { 0.5f, 0.5f, 0.5f } };
            const auto& k = K[juce::jlimit (0, 3, G.mk.contour)];
            const double cv = x < 0.5 ? k[0] + (k[1] - k[0]) * x * 2 : k[1] + (k[2] - k[1]) * (x - 0.5) * 2;
            const int want = tLo + (int) std::round (cv * (tHi - tLo));
            float bc = 1e9f;
            for (int m = tLo; m <= tHi; ++m)
            {
                bool ct = false; for (int t : c.tones) ct |= t == m % 12; if (! ct) continue;
                float cost = (float) std::abs (m - want) * 0.35f;
                if (topPrev >= 0) { const int iv = std::abs (m - topPrev); cost += iv == 0 ? (tr.p (G.mk.pedal) ? -2.0f : 0.8f) : iv <= 2 ? 0.0f : iv <= 4 ? 0.6f : (float) iv * 0.5f; }
                cost += tr.f() * 0.6f;
                if (cost < bc) { bc = cost; top = m; }
            }
            topPrev = top;
        }
        Voicing v; bool reused = false;
        if (i > 0 && codeAt (i) == codeAt (i - 1) && ! c.borrowed && ! P.chords.back().borrowed) { v = P.voic.back(); reused = true; }   // stesso accordo: stessa forma
        // arpeggio e ritmica: lo stesso accordo torna sempre con la stessa forma, cosi' il pattern resta riconoscibile giro dopo giro
        if (! reused && (S.mode == ARPEGGIO || S.mode == RITMICA))
            for (size_t j = 0; j < P.chords.size(); ++j) if (P.chords[j].name == c.name && P.chords[j].borrowed == c.borrowed) { v = P.voic[j]; reused = true; break; }
        if (reused) {}
        else v = findVoicing (c, tun, S.vstyle, S.pos, pv, vr, 0.0f, top);
        if (v.score < -1e8) v = findVoicing (c, tun, V_JAZZ, S.pos, pv, vr);
        if (v.score < -1e8) { Chord t = c; t.tones.resize (3); v = findVoicing (t, tun, V_OPEN, S.pos, pv, vr); }
        if (v.score < -1e8) v = findVoicing (c, tun, V_POWER, S.pos, pv, vr);
        P.chords.push_back (c); P.voic.push_back (v); P.chordAt.push_back (G.slotStart (i));
        // note ammesse: la scala; sopra un accordo preso in prestito entrano le sue note e si tolgono quelle che ci stridono contro
        auto a = G.inScale;
        if (c.borrowed)
            for (int t : c.tones) if (! a[(size_t) t]) { a[(size_t) t] = true; a[(size_t) ((t + 11) % 12)] = false; a[(size_t) ((t + 1) % 12)] = a[(size_t) ((t + 1) % 12)] && [&] { for (int u : c.tones) if (u == (t + 1) % 12) return true; return false; }(); }
        for (int t : c.tones) a[(size_t) t] = true;
        G.allow.push_back (a);
    }
    switch (S.mode) { case ACCORDI: G.accordi(); break; case RITMICA: G.ritmica(); break; case ARPEGGIO: if (figFrase (S.arpFig)) G.frasi(); else G.arpeggio(); break; default: if (S.pattern >= 11) G.hookLead(); else G.lead(); break; }
    G.finish();
    return P;
}

// --------------------------------------------------------------------------------------------- COMPOSIZIONE
// tre chitarre sullo stesso giro: BASE (accordi o ritmica, a sinistra), ARPEGGIO (seconda chitarra in alto, a destra), LEAD (al centro).
// Si ascoltano fra loro: l'arpeggio sta sopra la base, si dirada quando il lead canta e lascia libere le note vicine alla melodia;
// la base si alleggerisce quando c'e' l'arpeggio.
inline Part generateComposition (const Settings& S)
{
    const bool hasB = S.lyBase >= 0, hasA = S.lyArp >= 0, hasL = S.lyLead >= 0;
    if (! hasB && ! hasA && ! hasL) { Settings a = S; a.mode = ARPEGGIO; return generate (a); }
    Part out; out.bars = juce::jlimit (1, 16, S.bars);
    Part pb, pa, pl;
    // l'armonia e' una sola per tutte e tre le chitarre: i prestiti si decidono qui, una volta
    Settings H = S;
    {
        const double slotLen = juce::jmin ((double) out.len(), S.perBar >= 2 ? 2.0 : S.perBar == 0 ? 8.0 : 4.0);
        const int n = juce::jmax (1, (int) std::round (out.len() / slotLen));
        std::vector<int> prog = S.prog; if (prog.empty()) prog = progressions (S.genre).front();
        auto codeAt = [&] (int i) { const auto it = S.slotOv.find (i); return it != S.slotOv.end() ? it->second : prog[(size_t) (i % (int) prog.size())]; };
        Rng br (S.seed * 97u + 5u); std::vector<int> res;
        for (int i = 0; i < n; ++i)
        {
            int code = codeAt (i);
            if (codeDeg (code) < 10 && S.borrow > 0.001f && canBorrow (S.scale, codeDeg (code)) && S.slotOv.find (i) == S.slotOv.end())
            {
                const int nxt = codeDeg (codeAt ((i + 1) % n)) % 10;
                Rng bq (borrowSeed (S.prog, i)); if (bq.p (S.borrow * (nxt == 0 ? 0.9f : 0.45f))) code += 10;
            }
            res.push_back (code);
        }
        H.prog = res; H.borrow = 0.0f; H.slotOv.clear();
    }
    if (! S.tl.empty())
    {   // durate libere: il giro steso su tutto il clip, con i prestiti gia' decisi
        H.tl.clear(); double t = 0; for (int i = 0; t < out.len() - 0.05 && i < 512; ++i) { auto c = S.tl[(size_t) (i % (int) S.tl.size())]; c.beats = juce::jmin (juce::jmax (0.125, c.beats), out.len() - t); t += c.beats; H.tl.push_back (c); }
        for (size_t i = 0; i < H.tl.size(); ++i) { int& code = H.tl[i].code; if (codeDeg (code) < 10 && S.borrow > 0.001f && canBorrow (S.scale, codeDeg (code))) { const int nxt = codeDeg (H.tl[(i + 1) % H.tl.size()].code) % 10; Rng bq (borrowSeed (S.prog, (int) i)); if (bq.p (S.borrow * (nxt == 0 ? 0.9f : 0.45f))) code += 10; } }
    }
    if (hasB)
    {
        Settings b = H; b.mode = S.lyBase >= 100 ? RITMICA : ACCORDI; b.pattern = S.lyBase >= 100 ? S.lyBase - 100 : S.lyBase;
        b.pattern = juce::jlimit (0, patternNames (b.mode).size() - 1, b.pattern);
        b.seed = S.seed * 7u + S.seedB * 13u; if (hasA) b.density = juce::jmax (0.0f, S.density - 0.2f);
        pb = generate (b);
    }
    if (hasA)
    {
        Settings a = H; a.mode = ARPEGGIO; a.pattern = juce::jlimit (0, patternNames (ARPEGGIO).size() - 1, S.lyArp);
        a.seed = S.seed * 11u + S.seedA * 17u;
        if (hasB) { a.vstyle = V_TRIAD; a.pos = juce::jmin (12, S.pos + 5); }   // doppia traccia: la seconda chitarra suona le triadi in alto
        pa = generate (a);
    }
    if (hasL)
    {
        Settings l = H; l.mode = LEAD; l.pattern = juce::jlimit (0, patternNames (LEAD).size() - 1, S.lyLead);
        l.seed = S.seed * 19u + S.seedL * 23u; l.pos = juce::jmin (12, S.pos + (hasA ? 6 : 4));   // la melodia sta sopra gli accordi
        pl = generate (l);
    }
    // l'arpeggio lascia spazio alla melodia
    if (hasA && hasL)
    {
        Rng r (S.seed * 29u + S.seedA);
        std::vector<Ev> keep;
        for (auto& e : pa.ev)
        {
            bool drop = false;
            const bool bass = e.str <= 1;
            for (auto& m : pl.ev)
            {
                const bool overlap = m.beat < e.beat + 0.25 && m.beat + m.len > e.beat;
                if (! overlap) continue;
                if (! bass && std::abs (m.note - e.note) <= 2 && m.note != e.note) { drop = true; break; }        // seconda contro la melodia
                if (! bass && e.note > m.note) { drop = true; break; }                                             // mai sopra la melodia
            }
            // dove il lead e' fitto (due attacchi nel battito) l'arpeggio si dirada
            if (! drop && ! bass)
            {
                int on = 0; for (auto& m : pl.ev) if (m.beat >= std::floor (e.beat) && m.beat < std::floor (e.beat) + 1) ++on;
                if (on >= 2 && r.p (0.55f)) drop = true;
            }
            if (! drop) keep.push_back (e);
        }
        pa.ev = keep;
    }
    auto addAll = [&] (Part& p, int layer, float vel)
    {
        for (auto e : p.ev) { e.layer = layer; e.vel = juce::jlimit (0.06f, 1.0f, e.vel * vel); out.ev.push_back (e); }
        for (auto c : p.chokes) out.chokes.push_back (c);
    };
    if (hasB) addAll (pb, 0, 0.88f);
    if (hasA) addAll (pa, 1, 0.82f);
    if (hasL) { addAll (pl, 2, 1.0f); out.bend = pl.bend; }
    const Part& ref = hasB ? pb : hasA ? pa : pl;
    out.chords = ref.chords; out.voic = ref.voic; out.chordAt = ref.chordAt;
    std::stable_sort (out.ev.begin(), out.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    return out;
}
// ------------------------------------------------------------------------------------------------ UMANITA'
// Il tempo e la dinamica di un musicista vero, sopra la mano (UMANO) gia' presente:
// - groove del genere: nei generi "dietro il battito" (r&b, neo soul, lo-fi, boom bap, gospel, afro...) le note in levare
//   arrivano qualche millisecondo dopo, nei generi che spingono (rock, funk, house, garage, drill) un filo prima
// - deriva lenta: il tempo respira come un'onda, non a caso nota per nota
// - accenti: l'uno e il tre piu' forti, i sedicesimi deboli piu' piano; la frase di 4 battute cresce verso la terza e si posa
// - le note di una pennata (stesso gruppo) si spostano insieme, cosi' la pennata resta intatta
inline void humanFeel (Part& P, int genre, float human, double bpm, juce::uint32 seed, bool bass = false)
{
    if (human <= 0.001f || P.ev.empty()) return;
    Rng r (seed ^ 0x7e11u);
    const int feel = genreFeel (genre); const double msB = juce::jmax (40.0, bpm) / 60000.0;
    const int nBeats = (int) std::ceil (P.len()) + 2; std::vector<double> drift ((size_t) nBeats, 0.0);
    double d = 0; for (auto& x : drift) { d = juce::jlimit (-6.0, 6.0, d * 0.85 + r.g() * 1.6); x = d * human; }
    std::map<int, double> grpOff;
    for (auto& e : P.ev)
    {
        const double inBar = std::fmod (e.beat, 4.0); const int bar = (int) std::floor (e.beat / 4.0);
        const double fr = inBar - std::floor (inBar + 1e-6);
        const bool onBeat = fr < 0.04 || fr > 0.96, off8 = std::abs (fr - 0.5) < 0.04, down = inBar < 0.04 || inBar > 3.96;
        double ms;
        if (e.grp > 0 && grpOff.count (e.grp)) ms = grpOff[e.grp];
        else
        {
            ms = drift[(size_t) juce::jlimit (0, nBeats - 1, (int) e.beat)];
            if (feel > 0) ms += (down ? 2.0 : onBeat ? 5.0 : off8 ? 15.0 : 9.0) * human;
            else if (feel < 0) ms += (onBeat ? 0.0 : -5.0) * human;
            if (bass && feel > 0) ms *= 0.6;   // il basso sta piu' sul battito della chitarra
            if (e.grp > 0) grpOff[e.grp] = ms;
        }
        e.beat = juce::jlimit (0.0, juce::jmax (0.0, P.len() - 0.02), e.beat + ms * msB);
        float acc = down ? 0.06f : std::abs (inBar - 2.0) < 0.04 ? 0.03f : onBeat ? 0.01f : off8 ? -0.03f : -0.07f;
        static const float phrase[4] = { 0.02f, 0.0f, 0.03f, -0.015f };
        acc += phrase[bar % 4];
        if (! e.mute) e.vel = juce::jlimit (0.05f, 1.0f, e.vel + acc * human * 1.3f + r.g() * 0.025f * human);
        if (! e.mute && e.len < 1.0) e.len = juce::jmax (0.04, e.len * (1.0 - human * 0.12 * r.f()));
        e.len = juce::jmax (0.01, juce::jmin (e.len, P.len() - e.beat));
    }
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    if (bass)   // linea a una voce: dopo lo spostamento nessuna nota deve finire dentro la successiva (tranne lo scivolo del glide)
        for (size_t i = 0; i + 1 < P.ev.size(); ++i)
        {
            auto& e = P.ev[i]; const auto& n = P.ev[i + 1];
            const double lim = n.beat - e.beat + (n.art == 2 ? 0.06 : -0.001);
            if (e.len > lim) e.len = juce::jmax (0.01, lim);
        }
}
// IL GROOVE DELLA MANO: ogni sedicesimo ha il suo piccolo ritardo e il suo peso, uguali da una battuta all'altra.
// E' l'imprecisione che si ripete a suonare umana, non il caso
inline void pocketGroove (Part& P, int genre, float human, double bpm, juce::uint32 seed, float k0 = 1.0f)
{
    if (human <= 0.001f) return; double off[16]; float w[16]; Rng r (seed * 17u + 3u); const int feel = genreFeel (genre); const double ms = juce::jmax (40.0, bpm) / 60000.0;
    for (int k = 0; k < 16; ++k) { const bool back = k == 4 || k == 12, lev = k % 4 == 2; off[k] = (r.g() * 2.5 + (feel > 0 ? (back ? 6.0 : lev ? 4.0 : 0.0) : lev ? -1.5 : 0.0)) * ms * 1.5 * human * k0; w[k] = r.g() * 0.05f * human * (k == 0 ? 0.2f : 1.0f); }
    std::map<int, int> gk;
    for (auto& e : P.ev) { int k = ((int) std::lround (std::fmod (e.beat, 4.0) * 4.0)) % 16; if (e.grp > 0) { auto it = gk.find (e.grp * 4 + e.layer); if (it != gk.end()) k = it->second; else gk[e.grp * 4 + e.layer] = k; } e.beat = juce::jlimit (0.0, juce::jmax (0.0, P.len() - 0.02), e.beat + off[k]); if (! e.mute) e.vel = juce::jlimit (0.06f, 1.0f, e.vel + w[k]); }
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
}
// HALF TIME: la parte generata a meta' delle battute e con gli accordi due volte piu' fitti, poi allungata del doppio.
// Le figure suonano a meta' velocita', il giro di accordi cambia come prima.
inline void stretchPart (Part& P, double f, int bars)
{
    for (auto& e : P.ev) { e.beat *= f; e.len *= f; }
    for (auto& b : P.bend) b.beat *= f;
    for (auto& c : P.chordAt) c *= f;
    for (auto& c : P.chokes) c.beat *= f;
    P.bars = bars;
    P.ev.erase (std::remove_if (P.ev.begin(), P.ev.end(), [&P] (const Ev& e) { return e.beat >= P.len() - 1e-6; }), P.ev.end());
    for (auto& e : P.ev) e.len = juce::jmin (e.len, P.len() - e.beat);
}
void listenTo (Part& P, const Settings& S);   // GtrListen.h: risponde alla parte ascoltata
inline void fixStrings (Part& P)
{
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    std::vector<bool> dead (P.ev.size(), false);
    for (size_t k = 0; k < P.ev.size(); ++k) for (size_t j = k + 1; j < P.ev.size(); ++j)
    {
        auto& a = P.ev[k]; auto& b = P.ev[j]; if (a.layer != b.layer || a.str != b.str) continue;
        if (b.beat - a.beat < 0.03) { dead[a.vel > b.vel ? j : k] = true; if (a.vel > b.vel) continue; break; }
        if (a.beat + a.len > b.beat - 0.004) a.len = juce::jmax (0.02, b.beat - a.beat - 0.004); break;
    }
    std::vector<Ev> o; for (size_t k = 0; k < P.ev.size(); ++k) if (! dead[k]) o.push_back (P.ev[k]); P.ev = o;
}
inline void guardScale (Part& P, int key, int scale)
{   // ultima rete: una nota fuori dalla scala che non e' dell'accordo in prestito va sul grado accanto, stessa corda
    const auto ss = scaleSet (key, scale); for (auto& e : P.ev) { if (ss[(size_t) (((e.note % 12) + 12) % 12)]) continue; bool okb = false; if (e.slot >= 0 && e.slot < (int) P.chords.size() && P.chords[(size_t) e.slot].borrowed) for (int t : P.chords[(size_t) e.slot].tones) okb |= t == e.note % 12; if (okb) continue; const int d = ss[(size_t) ((e.note + 11) % 12)] && e.fret > 0 ? -1 : 1; e.note += d; e.fret += d; }
}
// ------------------------------------------------------------------------------------------------ una griglia sola
// terzine contro puntati: due strumenti che cadono a 40 millesimi l'uno dall'altro sembrano fuori tempo. Quando il pezzo e' dritto le terzine
// diventano 3+3+2: 0 1/3 2/3 | 1 4/3 5/3 -> 0 .25 .75 | 1 1.5 1.75. Gli accordi sfogliati si spostano interi.
inline void raddrizza (Part& P, float swing)
{
    std::map<int, double> gs; bool ch = false; auto lev = [swing] (double x) { const double f = std::fmod (x, 0.5); return std::abs (f - 0.25) < 1e-6 ? x + swing * 0.25 / 3.0 : x; };
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    for (auto& e : P.ev)
    {
        if (e.grp > 0) if (auto it = gs.find (e.grp); it != gs.end()) { e.beat += it->second; continue; } const double b = std::floor (e.beat + 0.02), f = e.beat - b; const bool odd = ((int) b) % 2 != 0; double t = e.beat;
        if (std::abs (f - 1.0 / 3.0) < 0.04) t = b + (odd ? 0.5 : lev (0.25)); else if (std::abs (f - 2.0 / 3.0) < 0.04) t = b + lev (0.75); const double d = t - e.beat; if (e.grp > 0) gs[e.grp] = d; if (d != 0) { ch = true; for (auto& x : P.bend) if (x.str == e.str && x.beat >= e.beat - 0.01 && x.beat < e.beat + e.len) x.beat += d; } e.beat = t;
    }
    if (ch) { for (auto& e : P.ev) e.len = juce::jmax (0.05, juce::jmin (e.len, P.len() - e.beat - 0.005)); std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; }); std::stable_sort (P.bend.begin(), P.bend.end(), [] (const Bend& a, const Bend& b) { return a.beat < b.beat; }); }
}
// una parte e' in terzine o dritta? (-1 dritta, 1 terzine, 0 non si capisce)
template <class V> int terzine (const V& ev) { int t = 0, d = 0; for (auto& e : ev) { const double f = e.beat - std::floor (e.beat); t += std::abs (f - 1.0 / 3.0) < 0.035 || std::abs (f - 2.0 / 3.0) < 0.035; d += std::abs (f - 0.25) < 0.045 || std::abs (f - 0.76) < 0.045; } return t > d * 2 && t > 2 ? 1 : d > t && d > 1 ? -1 : 0; }
inline void guitarFeel (Part& P, const Settings& S) { if (S.dritto) raddrizza (P, S.swing); guardScale (P, S.key, S.scale); if (S.ref != nullptr) listenTo (P, S); pocketGroove (P, S.genre, S.human, S.bpm, S.seed, 0.8f); humanFeel (P, S.genre, S.human, S.bpm, S.seed); fixStrings (P); }
inline Part generateAny (const Settings& S, bool feel = true)
{
    if (S.half)
    {
        Settings S2 = S; S2.half = false; S2.dritto = false; S2.bars = juce::jmax (1, S.bars / 2); S2.bpm = S.bpm * 0.5; for (auto& c : S2.tl) c.beats *= 0.5;
        S2.perBar = S.perBar == 1 ? 2 : S.perBar == 0 ? 1 : 2;
        for (auto& kv : S2.slotOff) kv.second /= 2;   // a meta' tempo un sedicesimo vale il doppio
        Part P = generateAny (S2, false);
        if (P.error.isEmpty()) { stretchPart (P, 2.0, S.bars); if (feel) guitarFeel (P, S); else if (S.dritto) raddrizza (P, S.swing); }
        return P;
    }
    Part P = S.mode == COMPOSIZIONE ? generateComposition (S) : generate (S);
    if (P.error.isEmpty())
    {
        const auto tu = tuning (S.tuning); std::vector<int> tv (tu.begin(), tu.end());
        varyPart (P, (S.mode == ARPEGGIO && figFrase (S.arpFig)) || (S.mode == LEAD && S.pattern >= 11) ? S.vary * 0.15f : S.vary, S.seed ^ (S.seedA * 7u), scaleSet (S.key, S.scale), S.mode == LEAD, 40, 88, tv);
        if (S.octave != 0) for (auto& e : P.ev) { e.note = juce::jlimit (0, 127, e.note + 12 * S.octave); e.fret += 12 * S.octave; }
        if (feel) guitarFeel (P, S); else if (S.dritto) raddrizza (P, S.swing);
    }
    return P;
}

// giri per funzione armonica: catena di accordi con le mosse tipiche (tonica -> predominante -> dominante -> tonica),
// pesata dal genere; l'ultimo accordo deve tornare bene sul primo (il giro gira)
inline std::vector<int> markovProg (bool minor, int genre, int mood, int len, Rng& r)
{
    // pesi di passaggio fra i gradi 0..6 (righe: da, colonne: a)
    static const float MI[7][7] = {
        { 0.3f, 0.2f, 1.0f, 2.0f, 1.0f, 3.0f, 2.0f },   // i
        { 1.0f, 0.0f, 0.5f, 0.5f, 2.0f, 0.5f, 1.0f },   // ii dim
        { 1.0f, 0.0f, 0.0f, 1.5f, 0.5f, 2.0f, 3.0f },   // III
        { 2.0f, 0.3f, 0.5f, 0.0f, 1.5f, 1.5f, 2.0f },   // iv
        { 3.0f, 0.0f, 0.3f, 1.0f, 0.0f, 2.0f, 0.5f },   // v
        { 1.5f, 0.3f, 2.0f, 1.5f, 0.5f, 0.0f, 3.0f },   // VI
        { 3.0f, 0.0f, 2.0f, 0.5f, 0.5f, 1.5f, 0.0f } }; // VII
    static const float MA[7][7] = {
        { 0.3f, 1.0f, 0.7f, 2.5f, 2.5f, 2.0f, 0.0f },   // I
        { 0.5f, 0.0f, 0.5f, 1.0f, 3.0f, 0.5f, 0.0f },   // ii
        { 0.5f, 0.5f, 0.0f, 2.0f, 0.5f, 3.0f, 0.0f },   // iii
        { 2.5f, 1.0f, 0.5f, 0.0f, 2.5f, 1.0f, 0.0f },   // IV
        { 3.0f, 0.3f, 0.5f, 1.5f, 0.0f, 2.5f, 0.0f },   // V
        { 1.0f, 2.0f, 1.0f, 3.0f, 1.5f, 0.0f, 0.0f },   // vi
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } };
    // gradi preferiti dal genere (piu' peso in arrivo)
    auto fav = [&] (int d)
    {
        switch (genre)
        {
            case TRAP: case EMO: case DRILL: return d == 5 || d == 6 || d == 2 ? 1.4f : 1.0f;
            case RNB: case LOFI: case BOOMBAP: return d == 1 || d == 4 || d == 3 ? 1.5f : 1.0f;
            case POP: case FOLK: return d == 0 || d == 3 || d == 4 || d == 5 ? 1.3f : 1.0f;
            case AFRO: case REGGAETON: case LATIN: case AMAPIANO: return d == 3 || d == 4 || d == 5 ? 1.3f : 1.0f;
            case NEOSOUL: case GOSPEL: case GARAGE: return d == 1 || d == 2 || d == 4 || d == 5 ? 1.5f : 1.0f;   // ii, iii, V, vi: giri ii-V e catene di quinte
            case HOUSE: case PLUGG: return d == 3 || d == 5 ? 1.4f : 1.0f;
            case PHONK: case CINEMA: return d == 5 || d == 6 || d == 4 ? 1.4f : 1.0f;
            default: return 1.0f;
        }
    };
    const auto& T = minor ? MI : MA;
    std::vector<int> best;
    for (int attempt = 0; attempt < 40; ++attempt)
    {
        std::vector<int> p; int cur = r.p (0.7f) ? 0 : (minor ? (r.p (0.5f) ? 5 : 3) : (r.p (0.5f) ? 5 : 3));
        p.push_back (cur);
        for (int k = 1; k < len; ++k)
        {
            float w[7], sum = 0;
            for (int d = 0; d < 7; ++d) { w[d] = T[cur][d] * fav (d); if (mood == TESO && d == 1 && minor) w[d] *= 2.0f; if (k == len - 1) w[d] *= 0.3f + T[d][p[0]]; sum += w[d]; }
            float x = r.f() * sum; int nx = 0; for (int d = 0; d < 7; ++d) { x -= w[d]; if (x <= 0) { nx = d; break; } }
            p.push_back (nx); cur = nx;
        }
        if (T[(size_t) p.back()][(size_t) p[0]] >= 1.0f || p.back() == p[0]) return p;
        best = p;
    }
    return best;
}

// nuova progressione: dal genere o dal mood, sempre dentro la scala; nel giro di 8 a volte la seconda meta' cambia la chiusura
struct NewProg { std::vector<int> prog; int perBar = 1; };
inline NewProg newProgression (int genre, int mood, int scale, int bars, juce::uint32 seed)
{
    Rng r (seed ^ 0xabcdu); NewProg out;
    const int md = mood == M_AUTO ? moodOfGenre (genre) : mood;
    using L = std::vector<std::vector<int>>;
    static const L mi[kMoods] = { {},
        { { 0, 5, 2, 6 }, { 0, 3, 5, 6 }, { 5, 6, 0, 0 }, { 0, 2, 5, 6 }, { 0, 5, 3, 4 } },     // MALINCONICO
        { { 2, 6, 5, 0 }, { 0, 6, 5, 6 }, { 5, 2, 6, 0 }, { 2, 6, 0, 0 } },                    // APERTO
        { { 0, 5 }, { 0, 0, 5, 5 }, { 0, 3 }, { 0, 6 }, { 0, 0, 0, 6 } },                       // IPNOTICO
        { { 5, 3, 0, 0 }, { 0, 5 }, { 3, 6, 2, 5 }, { 5, 2, 3, 0 } },                          // SOGNANTE
        { { 0, 5, 0, 4 }, { 0, 0, 5, 4 }, { 0, 6, 5, 4 }, { 0, 1, 0, 6 } },                    // TESO
        { { 3, 6, 2, 5 }, { 0, 3, 6, 2 }, { 1, 4, 0, 0 } },                                    // CALDO
        { { 0, 6, 5, 6 }, { 0, 5, 6, 0 }, { 0, 2, 6, 5 } },                                    // ENERGICO
        { { 0, 0, 5, 5 }, { 0, 3 }, { 0, 5, 3, 3 }, { 0, 1, 0, 0 } },                          // NOTTURNO
        { { 0, 5, 2, 6 }, { 5, 6, 0, 0 }, { 0, 2, 6, 5 }, { 5, 3, 0, 6 } } };                  // EPICO
    static const L ma[kMoods] = { {},
        { { 5, 3, 0, 4 }, { 5, 4, 3, 3 }, { 0, 2, 5, 3 } },
        { { 0, 4, 5, 3 }, { 3, 0, 4, 4 }, { 0, 3, 0, 4 }, { 0, 4, 3, 3 } },
        { { 0, 3 }, { 0, 4 }, { 5, 3 }, { 0, 0, 3, 3 } },
        { { 3, 2, 1, 0 }, { 0, 2, 3, 3 }, { 3, 4, 2, 5 } },
        { { 5, 4, 5, 4 }, { 1, 4, 5, 5 } },
        { { 1, 4, 0, 5 }, { 3, 2, 1, 0 }, { 0, 5, 1, 4 } },
        { { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 0, 3, 4, 4 } },
        { { 0, 5 }, { 3, 0 }, { 0, 2, 5, 5 } },
        { { 3, 4, 5, 5 }, { 0, 4, 5, 3 }, { 5, 3, 0, 4 } } };
    const bool minor = isMinorScale (scale);
    const auto& ML = minor ? mi[md] : ma[md];
    const auto& GL = progressions (genre);
    const float pick = r.f();
    std::vector<int> p;
    if (pick < 0.3f && ! ML.empty()) p = ML[(size_t) r.i ((int) ML.size())];
    else if (pick < 0.6f) p = GL[(size_t) r.i ((int) GL.size())];
    else p = markovProg (minor, genre, md, md == IPNOTICO ? (r.p (0.5f) ? 2 : 4) : 4, r);
    static const int sub[7] = { 5, 3, 4, 1, 2, 0, 4 };   // sostituto con la stessa funzione
    if (r.p (0.25f) && p.size() >= 4) { const int k = 1 + r.i ((int) p.size() - 1); if (sub[p[(size_t) k]] != p[(size_t) k - 1]) p[(size_t) k] = sub[p[(size_t) k]]; }
    // gradi scomodi nelle scale speciali: III aumentato e vii diminuito dell'armonica, v diminuito della frigia, vii diminuito del maggiore
    for (auto& x : p)
    {
        if (scale == ARMONICA && x == 2) x = 5;
        if (scale == ARMONICA && x == 6) x = 4;
        if (scale == FRIGIA && x == 4) x = 6;
        if (! minor && x == 6) x = 4;
    }
    // ritmo armonico: ipnotico e sognante a volte un accordo ogni 2 battute; teso ed energico a volte due per battuta
    out.perBar = 1;
    if ((md == IPNOTICO || md == SOGNANTE || md == MALINCONICO || md == NOTTURNO) && bars >= 8 && p.size() >= 4 && r.p (0.45f)) out.perBar = 0;
    else if ((md == ENERGICO || md == TESO) && p.size() == 2 && bars >= 2 && r.p (0.3f)) out.perBar = 2;
    // giro di 8 con 4 accordi: la seconda volta cambia la chiusura (turnaround)
    if (bars >= 8 && out.perBar == 1 && p.size() == 4 && md != IPNOTICO && r.p (0.5f))
    {
        auto q = p; const int k = 3; int nv = sub[q[(size_t) k]];
        if (scale == ARMONICA && (nv == 2 || nv == 6)) nv = 4;
        if (! minor && nv == 6) nv = 4;
        if (nv != q[2]) q[(size_t) k] = nv;
        p.insert (p.end(), q.begin(), q.end());
    }
    out.prog = p;
    return out;
}
inline juce::String degreeRoman (int code, int scale, int key)
{
    static const char* R[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    code = codeDeg (code);
    const auto c = code >= 10 ? borrowedChord (key, scale, code - 10, 0) : diatonic (key, scale, code, 0);
    juce::String s (R[code % 10]); const int i3 = c.third >= 0 ? (c.third - c.root + 12) % 12 : 4;
    if (code >= 10)
    {   // preso in prestito: b o # rispetto alla scala maggiore (bII, bIII, bVI, bVII)
        static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 }; const int d = ((c.root - key) % 12 + 12) % 12 - maj[code % 10];
        if (d == -1 || d == 11) s = "b" + s; else if (d == 1) s = "#" + s;
    }
    if (i3 == 3) s = s.toLowerCase();
    if (c.name.endsWith ("dim")) s += juce::String::fromUTF8 ("\xc2\xb0");
    return s;
}

}
