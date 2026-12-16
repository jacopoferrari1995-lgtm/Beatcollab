#pragma once
// FLUX: le parti suonate sopra il giro. Ogni famiglia di generi ha il suo modo di suonare accordi, chitarra, pad,
// arpeggio, melodia e contromelodia. La melodia nasce da un motivo di una battuta (ritmo + profilo) ripetuto come
// A A' B A'' (risposta, sviluppo, chiusura sulla tonica). Le melodie restano nella scala: gli accordi presi in prestito
// (il V maggiore in minore) suonano nell'armonia, la melodia usa le loro note che stanno in scala.
// Questo file e' incluso da FluxEngine.h dopo le definizioni di Snap e delle corsie.

// caratteri della melodia
enum MelChar { MC_CANTABILE = 0, MC_RITMICA, MC_SALTI, MC_SOSPESA, MC_OSTINATO, MC_BELL, MC_DOMANDA, kMelChars };
inline const char* melCharName (int c) { static const char* n[kMelChars] = { "CANTABILE", "RITMICA", "A SALTI", "SOSPESA", "RIFF", "CAMPANE TRAP", "DOMANDA E RISPOSTA" }; return c < 0 ? "AUTO" : n[juce::jlimit (0, kMelChars - 1, c)]; }
enum Fam { F_TRAP = 0, F_BOOM, F_RNB, F_DANCE, F_AFRO, F_AMB, F_POP, kFams };
inline const char* famName (int f) { static const char* n[kFams] = { "TRAP / DRILL", "BOOM BAP / LO-FI", "R&B / SOUL", "HOUSE / CLUB", "AFRO / LATIN", "AMBIENT / CYBER", "POP / INDIE" }; return n[juce::jlimit (0, kFams - 1, f)]; }
inline int famOf (const jpg::DStyle& D)
{
    const juce::String n (D.name), g (D.bankGenre);
    auto has = [&n] (std::initializer_list<const char*> v) { for (auto* s : v) if (n.containsIgnoreCase (s)) return true; return false; };
    if (g == "Drill" || g == "Phonk") return F_TRAP;
    if (has ({ "House", "Garage", "Jersey", "Electro", "Miami", "Breakbeat", "Drum &", "Footwork", "Baile" })) return F_DANCE;
    if (has ({ "Afro", "Amapiano", "Reggaeton", "Dancehall", "Bossa", "Latina" })) return F_AFRO;
    if (has ({ "Cyber", "Sperimentale", "Trip Hop", "Dream", "Cloud" })) return F_AMB;
    if (has ({ "Indie", "Hyperpop" })) return F_POP;
    if (g == "R&B" || has ({ "G-Funk", "Neo Soul" })) return F_RNB;
    if (g == "Boom Bap" || g == "Lo-fi") return F_BOOM;
    return F_TRAP;
}
inline int famOfGroove (int g) { const auto& D = jpg::dstyles(); return g < 0 || g >= (int) D.size() ? F_TRAP : famOf (D[(size_t) g]); }
// dove sta ogni corsia rispetto al tempo (battiti: + indietro, - avanti), per famiglia
inline float famFeel (int f, int l)
{
    if (l == KICK || l == BASS) return 0.0f;
    switch (f)
    {
        case F_BOOM: return l == SNARE ? 0.035f : l == HATS ? 0.02f : l == PERC ? 0.015f : 0.02f;
        case F_RNB:  return l == SNARE ? 0.025f : l == HATS ? 0.015f : l == CHORDS || l == GUITAR ? 0.02f : 0.012f;
        case F_AFRO: return l == HATS || l == PERC ? -0.01f : l == GUITAR ? -0.005f : 0.0f;
        case F_AMB:  return 0.01f;
        case F_TRAP: return l == SNARE ? 0.005f : 0.0f;
        default: return 0.0f;
    }
}
// i giri della banca adatti a ogni famiglia
inline bool giroFits (const jpg::ProgDef& P, const jpg::DStyle& D)
{
    const juce::String pg (P.genre); const int f = famOf (D);
    if (pg == D.bankGenre || (P.drum != nullptr && juce::String (P.drum) == D.name)) return true;
    static const char* fg[kFams][2] = { { "Trap", "Drill" }, { "Boom Bap", "Lo-fi" }, { "R&B", "" }, { "House", "Pop" }, { "Afro / Latin", "" }, { "Ambient", "Cyber" }, { "Pop", "" } };
    return pg == fg[f][0] || pg == fg[f][1];
}

// suoni consigliati per famiglia (indice del synth interno) per ACCORDI, CHITARRA, PAD, ARPEGGIO, MELODIA, CONTRO, CHOP
inline int famSynth (int f, int lane)
{
    static const int t[kFams][7] = { { 1, 0, 0, 0, 0, 0, 0 },   // trap: rhodes, nylon, pad caldo, pluck, campanello, archi
                                     { 1, 1, 1, 0, 3, 1, 1 },   // boom bap: rhodes, pulita, archi, keys
                                     { 1, 1, 0, 2, 3, 2, 1 },   // r&b: rhodes, pulita, pad, campanello, keys, voce
                                     { 0, 2, 0, 1, 1, 0, 0 },   // house: piano, stoppata, synth arp, lead
                                     { 1, 1, 0, 0, 2, 2, 2 },   // afro: rhodes, pulita, flauto, voce
                                     { 1, 0, 2, 2, 2, 2, 1 },   // ambient: coro, campanello, flauto, voce
                                     { 0, 0, 1, 0, 3, 0, 2 } };  // pop: piano, nylon, archi, keys
    return lane >= CHORDS && lane <= CHOP ? t[juce::jlimit (0, kFams - 1, f)][lane - CHORDS] : 0;
}

struct Composer
{
    Snap& S; int fam; bool half; juce::Random r; const Fixed* fx = nullptr;
    bool fixedHas (int l) const { return fx != nullptr && fx->has[(size_t) l]; }
    std::vector<jpg::Chd> giro;
    bool inSc[12] {};
    std::vector<int> ladder;              // tutte le note della scala, dal grave all'acuto

    Composer (Snap& s, int f, bool h, juce::uint32 seed, std::vector<jpg::Chd> ch) : S (s), fam (f), half (h), r ((juce::int64) seed * 104729 + 31), giro (std::move (ch))
    {
        static const int mn[7] = { 0, 2, 3, 5, 7, 8, 10 }, mj[7] = { 0, 2, 4, 5, 7, 9, 11 };
        (void) mn; (void) mj; const int* ms = modeSteps (S.minor, S.mode); for (int k = 0; k < 7; ++k) inSc[(S.key + ms[k]) % 12] = true;
        for (int n = 24; n <= 108; ++n) if (inSc[n % 12]) ladder.push_back (n);
        if (giro.empty()) giro = { { 0, S.minor ? 0 : 1 } };
    }
    // ---------------------------------------------------------------------------------------------------- utilita'
    jpg::Chd chordAt (int bar) const { return giro[(size_t) ((giro.size() == 2 ? bar / 2 : bar) % (int) giro.size())]; }
    int rootPc (int bar) const { return (S.key + chordAt (bar).root) % 12; }
    std::vector<int> ivs (int bar) const { std::vector<int> v; for (int x : jpg::qualIv (chordAt (bar).q)) v.push_back (x); return v; }
    std::vector<int> pcs (int bar) const { std::vector<int> v; for (int x : ivs (bar)) v.push_back ((rootPc (bar) + x) % 12); return v; }
    bool isCT (int bar, int n) const { const auto p = pcs (bar); return std::find (p.begin(), p.end(), ((n % 12) + 12) % 12) != p.end(); }
    bool hasIv (int bar, std::initializer_list<int> v) const { const auto x = ivs (bar); for (int a : v) if (std::find (x.begin(), x.end(), a) != x.end()) return true; return false; }
    int ladIdx (int note) const { int best = 0, bd = 1 << 30; for (int i = 0; i < (int) ladder.size(); ++i) { const int d = std::abs (ladder[(size_t) i] - note); if (d < bd) { bd = d; best = i; } } return best; }
    int ladAt (int i) const { return ladder[(size_t) juce::jlimit (0, (int) ladder.size() - 1, i)]; }
    // indice di scala piu' vicino che sia nota dell'accordo (in scala)
    int snapCT (int bar, int idx, int maxD = 3) const
    {
        for (int d = 0; d <= maxD; ++d) { if (isCT (bar, ladAt (idx + d))) return idx + d; if (isCT (bar, ladAt (idx - d))) return idx - d; }
        return idx;
    }
    // nota dell'accordo piu' vicina a target (anche fuori scala: per l'armonia)
    int nearCT (int bar, int target, bool preferScale = true) const
    {
        int best = target, bd = 1 << 30;
        for (int n = target - 7; n <= target + 7; ++n) { if (! isCT (bar, n)) continue; const int d = std::abs (n - target) * 2 + (preferScale && ! inSc[((n % 12) + 12) % 12] ? 5 : 0); if (d < bd) { bd = d; best = n; } }
        return best;
    }
    void add (int l, float t, float len, int n, int vel)
    {
        if (t < -1e-4f || t >= BARS * BPB - 1e-4f) return;
        len = juce::jmin (len, BARS * BPB - t - 0.02f);
        S.lane[(size_t) l].push_back ({ juce::jmax (0.0f, t), juce::jmax (0.03f, len), juce::jlimit (0, 127, n), juce::jlimit (1, 127, vel + r.nextInt ({ -4, 5 })) });
    }
    static float stepT (int b, int st) { return b * 4.0f + st * 0.25f; }
    std::vector<int> onsets (const juce::String& row) const { std::vector<int> o; for (int i = 0; i < 16 && i < row.length(); ++i) if (row[i] == 'x' || row[i] == 'X') o.push_back (i); return o; }
    juce::String halfRow (juce::String row) const { if (! half) return row; for (int i = 1; i < row.length(); i += 2) row = row.replaceSection (i, 1, "."); return row; }
    const char* pick (std::initializer_list<const char*> v) { const int n = (int) v.size(); return *(v.begin() + r.nextInt (n)); }

    // ---------------------------------------------------------------------------------------------------- voicing
    // accordi: 4 voci intorno al DO centrale, inversione piu' vicina alla precedente
    std::vector<std::vector<int>> chordVoicings (int lo, int hi)
    {
        std::vector<std::vector<int>> out; std::vector<int> prev;
        for (int b = 0; b < BARS; ++b)
        {
            std::vector<int> v; for (int x : ivs (b)) { int n = lo + ((rootPc (b) - lo % 12 + 12) % 12) + x; while (n > hi) n -= 12; v.push_back (n); }
            std::sort (v.begin(), v.end()); v.erase (std::unique (v.begin(), v.end()), v.end());
            if (! prev.empty())
            {
                int best = 0, bestD = 1 << 30;
                for (int sh = -12; sh <= 12; sh += 12) { int d = 0; for (size_t k = 0; k < v.size() && k < prev.size(); ++k) d += std::abs (v[k] + sh - prev[k]); if (v.front() + sh < lo - 5 || v.back() + sh > hi + 5) d += 100; if (d < bestD) { bestD = d; best = sh; } }
                for (auto& n : v) n += best;
            }
            out.push_back (v); prev = v;
        }
        return out;
    }
    // chitarra: fondamentale sul basso della chitarra, poi note dell'accordo aperte verso l'alto (max 6 corde)
    std::vector<int> guitarVoicing (int b) const
    {
        int g = 40 + ((rootPc (b) - 4 + 12) % 12); if (g < 40) g += 12;
        std::vector<int> v { g };
        const int fifth = hasIv (b, { 7 }) ? 7 : hasIv (b, { 6 }) ? 6 : 12;
        if (fifth != 12) v.push_back (g + fifth);
        v.push_back (g + 12);
        for (int x : ivs (b)) { const int pc = (rootPc (b) + x) % 12; int n = g + 12; while ((n % 12) != pc || n <= v.back()) ++n; if (n <= 76 && (int) v.size() < 6) v.push_back (n); }
        std::sort (v.begin(), v.end()); v.erase (std::unique (v.begin(), v.end()), v.end());
        return v;
    }

    // ---------------------------------------------------------------------------------------------------- ACCORDI
    void chords()
    {
        const auto V = chordVoicings (58, 74);
        const char* row = "X...............";
        switch (fam)
        {
            case F_TRAP: row = pick ({ "X...............", "X.......X......." }); break;
            case F_BOOM: row = pick ({ "X.....x...x.....", "X.......x..x....", "..x...x...x.....", "X..x......x....." }); break;
            case F_RNB: row = pick ({ "X.....x...x.....", "X..x......x.....", "X.......x.x....." }); break;
            case F_DANCE: row = pick ({ "..x...x...x...x.", "X..x..x...x..x..", "..x..x....x..x.." }); break;
            case F_AFRO: row = pick ({ "x..x..x...x.x...", "..x..x..x...x.x.", "x...x..x..x..x.." }); break;
            case F_AMB: row = "X..............."; break;
            default: row = pick ({ "X...X...X...X...", "X.....X...X.....", "X.......X...X..." }); break;
        }
        const auto on = onsets (halfRow (row));
        const bool shortStab = fam == F_BOOM || fam == F_DANCE || fam == F_AFRO;
        for (int b = 0; b < BARS; ++b)
            for (size_t k = 0; k < on.size(); ++k)
            {
                const float t = stepT (b, on[k]), nx = k + 1 < on.size() ? stepT (b, on[k + 1]) : b * 4.0f + 4.0f;
                const float len = shortStab ? juce::jmin (nx - t - 0.05f, fam == F_BOOM ? 0.9f : 0.35f) : nx - t - 0.04f;
                const int vel = k == 0 ? 92 : 80;
                for (size_t i = 0; i < V[(size_t) b].size(); ++i) add (CHORDS, t + (fam == F_RNB || fam == F_BOOM ? i * 0.008f : 0.0f), len, V[(size_t) b][i], vel - (int) i * 2);
            }
    }

    // ---------------------------------------------------------------------------------------------------- CHITARRA
    void guitar()
    {
        int style = 0;   // 0 fingerpicking, 1 diadi jazz, 2 strum, 3 stoppate funk, 4 highlife
        switch (fam) { case F_TRAP: case F_AMB: style = 0; break; case F_BOOM: style = r.nextFloat() < 0.5f ? 1 : 0; break; case F_RNB: case F_POP: style = 2; break; case F_DANCE: style = 3; break; default: style = 4; break; }
        static const int pk[3][8] = { { 0, 3, 2, 4, 1, 3, 2, 5 }, { 0, 2, 4, 2, 1, 3, 5, 3 }, { 0, 4, 3, 2, 1, 4, 3, 5 } };
        const int pat = r.nextInt (3);
        for (int b = 0; b < BARS; ++b)
        {
            const auto v = guitarVoicing (b); const int n = (int) v.size();
            if (style == 0)
            {
                const int stp = half ? 2 : 1;
                for (int k = 0; k < 8; k += stp) add (GUITAR, b * 4.0f + k * 0.5f, 1.4f, v[(size_t) (pk[pat][k] % n)], k % 4 == 0 ? 92 : 74);
            }
            else if (style == 1)
            {
                const auto on = onsets (pick ({ "X.......x.......", "X.....x.....x...", "..x.....X......." }));
                for (int s : on) for (int i = juce::jmax (1, n - 3); i < n - 1; ++i) add (GUITAR, stepT (b, s) + (i - 1) * 0.01f, 1.3f, v[(size_t) i], 80);
            }
            else if (style == 2)
            {
                const auto on = onsets (halfRow (fam == F_POP ? "X.x.X.x.X.x.X.x." : "X..x..x...x.x..."));
                for (size_t k = 0; k < on.size(); ++k)
                {
                    const bool up = on[k] % 4 != 0; const float t = stepT (b, on[k]);
                    const float nx = k + 1 < on.size() ? stepT (b, on[k + 1]) : b * 4.0f + 4.0f;
                    const int from = up ? juce::jmax (0, n - 3) : 0;
                    for (int i = from; i < n; ++i) { const int j = up ? n - 1 - (i - from) : i; add (GUITAR, t + (i - from) * 0.014f, nx - t - 0.02f, v[(size_t) j], up ? 62 : 86); }
                }
            }
            else if (style == 3)
            {
                for (int s : onsets (pick ({ "..x.x...x.x...x.", "..x...x.x.x...x.", ".x.x..x..x.x..x." }))) for (int i = juce::jmax (0, n - 3); i < n; ++i) add (GUITAR, stepT (b, s) + (i - n + 3) * 0.008f, 0.12f, v[(size_t) i], 84);
            }
            else
            {
                int c = 0; for (int s : onsets (halfRow ("x.xx.x.x.xx.x.x."))) { add (GUITAR, stepT (b, s), 0.3f, v[(size_t) (n - 1 - (c % juce::jmin (3, n)))], s % 4 == 0 ? 90 : 72); ++c; }
            }
        }
    }

    // ---------------------------------------------------------------------------------------------------- PAD
    void pad()
    {
        for (int b = 0; b < BARS; ++b)
        {
            int len = 1; while (b + len < BARS && chordAt (b + len).root == chordAt (b).root && chordAt (b + len).q == chordAt (b).q) ++len;
            int root = 48 + ((rootPc (b) - 0 + 12) % 12); if (root > 55) root -= 12;
            std::vector<int> v { root };
            for (int x : ivs (b)) { if (x == 0) continue; int n = root + x; if (x == 3 || x == 4) n += 12; v.push_back (n); }
            for (int n : v) add (PAD, b * 4.0f, len * 4.0f - 0.05f, n, 66);
            b += len - 1;
        }
    }

    // ---------------------------------------------------------------------------------------------------- ARPEGGIO
    void arp()
    {
        const float stp = (fam == F_DANCE || fam == F_AMB || fam == F_AFRO ? 0.25f : 0.5f) * (half ? 2.0f : 1.0f);
        const int type = r.nextInt (4);   // su, su-giu', spezzato, passo libero
        for (int b = 0; b < BARS; ++b)
        {
            std::vector<int> v; for (int n = 64; n <= 86; ++n) if (isCT (b, n) && inSc[n % 12]) v.push_back (n);
            if (v.empty()) for (int n = 64; n <= 86; ++n) if (isCT (b, n)) v.push_back (n);
            if (v.size() > 6) v.resize (6);
            const int n = (int) v.size(), cnt = (int) std::round (4.0f / stp);
            int walk = 0;
            for (int k = 0; k < cnt; ++k)
            {
                int i = 0;
                if (type == 0) i = k % n;
                else if (type == 1) { const int p = juce::jmax (1, 2 * n - 2); const int q = k % p; i = q < n ? q : p - q; }
                else if (type == 2) { static const int br[4] = { 0, 2, 1, 3 }; i = (br[k % 4] + (k / 4)) % n; }
                else { walk = juce::jlimit (0, n - 1, walk + (r.nextFloat() < 0.5f ? 1 : -1)); i = walk; }
                const float t = b * 4.0f + k * stp; add (ARP, t, stp * 0.6f, v[(size_t) juce::jlimit (0, n - 1, i)], std::fmod (t, 1.0f) < 0.01f ? 92 : 70);
            }
        }
    }

    // ---------------------------------------------------------------------------------------------------- MELODIA (motivo)
    std::vector<float> melOn[BARS];   // attacchi della melodia, per la contromelodia
    // ---------------------------------------------------------------------------------------------------- MELODIA
    // Carattere: decide ritmo, salti, registro, ripetizioni, abbellimenti e articolazione.
    // Forma su 8 battute: A A' B chiusura-aperta | A A' C chiusura-sulla-tonica (DOMANDA: risposta sulle battute pari, piu' in basso).
    int melChar = -1, secRole = -1;
    struct MelStyle { std::vector<std::vector<float>> cells; std::vector<int> steps; int lo, hi; float repeat, grace, legato, octPop, density; };
    MelStyle melStyle (int ch) const
    {
        MelStyle m;
        auto cellsF = [] (std::initializer_list<const char*> rows) { std::vector<std::vector<float>> o; for (auto* r : rows) { std::vector<float> v; for (int i = 0; i < 16; ++i) if (r[i] == 'x') v.push_back (i * 0.25f); o.push_back (v); } return o; };
        switch (ch)
        {
            case MC_RITMICA:  m.cells = cellsF ({ "x.xx.x.x..x.x...", "x..x.xx..x.x.x..", ".x.x.xx.x..x.x..", "x.x..x.x.xx..x.." }); m.steps = { 0, 0, 1, -1, 1, -1, 2, -2 }; m.lo = 64; m.hi = 79; m.repeat = 0.35f; m.grace = 0.05f; m.legato = 0.45f; m.octPop = 0.05f; break;
            case MC_SALTI:    m.cells = cellsF ({ "x.....x...x.....", "x...x.....x.x...", "..x.....x...x..." }); m.steps = { 3, -3, 4, -4, 2, -2, 7, -7, 1 }; m.lo = 62; m.hi = 86; m.repeat = 0.05f; m.grace = 0.15f; m.legato = 0.9f; m.octPop = 0.15f; break;
            case MC_SOSPESA:  m.cells = cellsF ({ "x...............", "x.......x.......", "......x.........", "x.........x....." }); m.steps = { 1, -1, 2, -2, 3, 0 }; m.lo = 69; m.hi = 88; m.repeat = 0.1f; m.grace = 0.2f; m.legato = 1.0f; m.octPop = 0.0f; break;
            case MC_OSTINATO: m.cells = cellsF ({ "x.x.x.x.x.x.x.x.", "x..x..x.x..x..x.", "x.xx.x.xx.xx.x.x" }); m.steps = { 1, -1, 2, -2, 0 }; m.lo = 66; m.hi = 82; m.repeat = 0.2f; m.grace = 0.0f; m.legato = 0.55f; m.octPop = 0.0f; break;
            case MC_BELL:
                m.cells = { { 0, 0.333f, 0.667f, 1.5f, 2, 2.333f, 2.667f, 3.5f }, { 0, 0.5f, 0.75f, 1.5f, 2, 2.5f, 3, 3.25f, 3.5f }, { 0, 0.75f, 1.5f, 2, 2.167f, 2.333f, 3 }, { 0.5f, 1, 1.333f, 1.667f, 2.5f, 3, 3.5f } };
                m.steps = { 0, 0, 1, -1, 2, -2, 0, 5, -5 }; m.lo = 72; m.hi = 91; m.repeat = 0.3f; m.grace = 0.0f; m.legato = 0.6f; m.octPop = 0.25f; break;
            case MC_DOMANDA:  m.cells = cellsF ({ "x..x..x.x.......", "x.x...x...x.....", "..x.x..x..x....." }); m.steps = { 1, -1, 2, -2, 1, -3, 3 }; m.lo = 64; m.hi = 83; m.repeat = 0.1f; m.grace = 0.1f; m.legato = 0.8f; m.octPop = 0.05f; break;
            default:          m.cells = cellsF ({ "x..x..x...x.....", "x.x...x.x..x....", "..x.x..x..x.....", "x...x..xx...x...", "x..x...x.x..x..." }); m.steps = { -2, -1, -1, 0, 1, 1, 2, 3, -3 }; m.lo = 65; m.hi = 83; m.repeat = 0.12f; m.grace = 0.1f; m.legato = 0.85f; m.octPop = 0.05f; break;
        }
        // registro della famiglia
        if (fam == F_TRAP || fam == F_AMB) { m.lo += 3; m.hi += 3; }
        if (fam == F_BOOM || fam == F_POP) { m.lo -= 2; m.hi -= 2; }
        return m;
    }
    int autoMelChar()
    {
        static const int pick[kFams][4] = { { MC_BELL, MC_SOSPESA, MC_OSTINATO, MC_CANTABILE }, { MC_CANTABILE, MC_RITMICA, MC_SALTI, MC_DOMANDA }, { MC_CANTABILE, MC_DOMANDA, MC_SALTI, MC_SOSPESA },
                                            { MC_OSTINATO, MC_RITMICA, MC_CANTABILE, MC_DOMANDA }, { MC_RITMICA, MC_DOMANDA, MC_OSTINATO, MC_CANTABILE }, { MC_SOSPESA, MC_SALTI, MC_BELL, MC_CANTABILE },
                                            { MC_CANTABILE, MC_DOMANDA, MC_RITMICA, MC_SALTI } };
        return pick[fam][r.nextInt (4)];
    }
    int usedMelChar = MC_CANTABILE;
    void melody()
    {
        if (fixedHas (MEL))
        {   // la melodia del file: la contromelodia le risponde
            S.lane[MEL] = fx->lane[MEL];
            for (auto& n : S.lane[MEL]) { const int b = juce::jlimit (0, BARS - 1, (int) (n.t / 4)); melOn[b].push_back (n.t - b * 4.0f); }
            return;
        }
        int ch = melChar >= 0 ? melChar : autoMelChar();
        if (secRole == S_STROFA && melChar < 0 && (ch == MC_BELL || ch == MC_OSTINATO)) ch = r.nextBool() ? MC_SOSPESA : MC_RITMICA;   // strofa: lascia spazio alla voce
        usedMelChar = ch;
        auto M = melStyle (ch); const int lo = M.lo, hi = M.hi;
        auto pickCell = [&] { return M.cells[(size_t) r.nextInt ((int) M.cells.size())]; };
        auto mutate = [&] (std::vector<float> v, int k)
        {   // toglie o aggiunge qualche attacco (sulla griglia dei sedicesimi)
            for (int i = 0; i < k; ++i)
            {
                const float t = (1 + r.nextInt (15)) * 0.25f; auto it = std::find_if (v.begin(), v.end(), [t] (float x) { return std::abs (x - t) < 0.01f; });
                if (it != v.end() && v.size() > 2) v.erase (it); else if (it == v.end()) v.push_back (t);
            }
            std::sort (v.begin(), v.end()); return v;
        };
        auto halfIt = [this] (std::vector<float> v) { if (! half) return v; std::vector<float> o; for (float t : v) if (std::fmod (t, 0.5f) < 0.01f) o.push_back (t); return o.empty() ? v : o; };
        const auto rA = halfIt (pickCell()), rB = halfIt (mutate (rA, 2)), rC = halfIt (ch == MC_OSTINATO ? mutate (rA, 1) : mutate (pickCell(), 2));
        std::vector<int> cont (24, 0); for (auto& x : cont) x = M.steps[(size_t) r.nextInt ((int) M.steps.size())];
        if (ch == MC_OSTINATO) cont[0] = 0;
        int idx = snapCT (0, ladIdx ((lo + hi) / 2), 3); int prevNote = -1;
        const int peakBar = r.nextBool() ? 2 : 6;
        for (int b = 0; b < BARS; ++b)
        {
            const int role = b % 4; const bool isB = role == 2, cad = role == 3, last = b == BARS - 1, second = b >= 4;
            const bool answer = ch == MC_DOMANDA && (b % 2 == 1);
            auto on = isB ? (second ? rC : rB) : rA;
            if (answer) { std::vector<float> o; for (float t : on) { const float t2 = t + 0.5f; if (t2 < 3.9f) o.push_back (t2); } on = o.empty() ? on : o; }
            if (cad) { std::vector<float> o2; for (float t : on) if (t <= 2.6f) o2.push_back (t); if (! o2.empty()) on = o2; }
            if (ch == MC_OSTINATO) idx = snapCT (b, ladIdx ((lo + hi) / 2), 3);     // il riff riparte dall'accordo di ogni battuta
            for (size_t k = 0; k < on.size(); ++k)
            {
                const float tb = on[k];
                int d = cont[k % cont.size()];
                if (b == 1 && k + 1 >= on.size()) d = -d;
                if (isB) d = (k < on.size() / 2) != second ? std::abs (d) : -std::abs (d);
                if (answer) d = -d;
                if (r.nextFloat() < M.repeat && k > 0) d = 0;                       // nota ribattuta
                if (k > 0 || b > 0) idx += d;
                if (k == 0) idx = snapCT (b, idx, 3);
                else if (std::fmod (tb, 1.0f) < 0.01f) idx = snapCT (b, idx, 2);
                while (ladAt (idx) > hi - (answer ? 4 : 0)) idx -= 7; while (ladAt (idx) < lo) idx += 7;
                if (cad && k + 1 == on.size())
                {
                    int best = idx, bd = 99;
                    for (int j = idx - 4; j <= idx + 4; ++j)
                    {
                        const int n = ladAt (j), pc = n % 12; if (! isCT (b, n)) continue;
                        const int iv = (pc - rootPc (b) + 12) % 12;
                        const int pen = last ? (pc == S.key ? 0 : iv == 0 ? 1 : 3) : (iv == 3 || iv == 4 || iv == 7 ? 0 : 2);
                        const int dd = std::abs (j - idx) + pen; if (dd < bd) { bd = dd; best = j; }
                    }
                    idx = best;
                }
                const float t = b * 4.0f + tb;
                const float nx = k + 1 < on.size() ? b * 4.0f + on[k + 1] : b * 4.0f + 4.0f;
                const float gap = nx - t;
                float len = cad && k + 1 == on.size() ? (b * 4.0f + 4.0f - t - 0.05f) : juce::jmax (0.08f, juce::jmin (gap * M.legato - 0.02f, ch == MC_SOSPESA ? 3.5f : 1.5f));
                int note = ladAt (idx);
                if (M.octPop > 0 && b == peakBar && r.nextFloat() < M.octPop * 2 && note + 12 <= hi + 7) note += 12;   // salto d'ottava sul punto piu' alto
                // dinamica: arco della frase (sale verso il punto piu' alto, scende sulla chiusura), tempi forti, note ribattute piu' leggere
                const bool strong = std::fmod (tb, 1.0f) < 0.01f, down = tb < 0.01f;
                int vel = down ? 104 : strong ? 94 : 80;
                vel += (b % 4 == 2 ? 8 : b % 4 == 3 ? -6 : 0) + (second ? 4 : 0);
                if (note == prevNote) vel -= 12;
                // abbellimento: nota di passaggio veloce prima dei tempi forti
                if (M.grace > 0 && strong && k > 0 && gap > 0.3f && r.nextFloat() < M.grace)
                {
                    const int gn = ladAt (idx + (r.nextBool() ? 1 : -1)); const float gt = t - 0.125f;
                    if (gt > b * 4.0f + on[k - 1] + 0.1f) add (MEL, gt, 0.1f, gn, 62);
                }
                add (MEL, t, len, note, vel);
                melOn[b].push_back (tb); prevNote = note;
            }
        }
    }

    // ---------------------------------------------------------------------------------------------------- CONTRO
    void counter()
    {
        const bool guide = fam == F_TRAP || fam == F_RNB || fam == F_AMB || fam == F_POP;
        int prev = -1;
        for (int b = 0; b < BARS; ++b)
        {
            if (guide)
            {   // note guida: terza e settima dell'accordo, si muovono di grado, sotto la melodia
                for (int h = 0; h < 2; ++h)
                {
                    int best = -1, bd = 1 << 30;
                    for (int n = 55; n <= 70; ++n)
                    {
                        if (! isCT (b, n) || ! inSc[n % 12]) continue;
                        const int iv = ((n % 12) - rootPc (b) + 12) % 12;
                        const int d = (prev < 0 ? std::abs (n - 62) : std::abs (n - prev)) * 2 + (iv == 3 || iv == 4 || iv == 10 || iv == 11 ? 0 : 3) + (n == prev && h == 1 ? 2 : 0);
                        if (d < bd) { bd = d; best = n; }
                    }
                    if (best < 0) best = nearCT (b, prev < 0 ? 62 : prev);
                    if (h == 1 && best == prev) continue;
                    add (COUNTER, b * 4.0f + h * 2.0f, (h == 0 ? 2.0f : 2.0f) - 0.06f, best, 68 - h * 4); prev = best;
                }
            }
            else
            {   // risposta: 2-3 note nello spazio piu' lungo lasciato dalla melodia, scendendo verso una nota dell'accordo
                std::vector<float> m = melOn[b]; m.push_back (4.0f); std::sort (m.begin(), m.end());
                float gs = 0, gl = 0, last = 0; for (float t : m) { if (t - last > gl) { gl = t - last; gs = last; } last = t; }
                if (gl < 1.0f) continue;
                const float t0 = gs + 0.5f; const int cnt = gl >= 2.0f ? 3 : 2;
                int idx = ladIdx (prev < 0 ? 74 : prev + 2);
                for (int k = 0; k < cnt; ++k)
                {
                    if (k == cnt - 1) idx = snapCT (b, idx, 2);
                    while (ladAt (idx) > 79) idx -= 7; while (ladAt (idx) < 62) idx += 7;
                    add (COUNTER, b * 4.0f + t0 + k * 0.5f, k == cnt - 1 ? 0.9f : 0.42f, ladAt (idx), 76 - k * 4); prev = ladAt (idx); --idx;
                }
            }
        }
    }

    // ---------------------------------------------------------------------------------------------------- CHOP
    void chop()
    {
        const auto on = onsets (pick ({ "......x.x.....x.", "..........x.x...", "......x.....x.x." }));
        for (int b = 1; b < BARS; b += 2)
        {
            int k = 0;
            for (int s : on) { int n = nearCT (b, k % 2 == 0 ? 76 : 79); if (! inSc[n % 12]) n = nearCT (b, n + 2); add (CHOP, stepT (b, s), 0.22f, n, 90 - k * 6); ++k; }
        }
    }

    // ---------------------------------------------------------------------------------------------------- arrangiamento
    void arrange()
    {
        std::array<bool, NL> on {}; for (int l = 0; l <= BASS; ++l) on[(size_t) l] = true;
        auto p = [this] (float x) { return r.nextFloat() < x; };
        switch (fam)
        {
            case F_TRAP: on[MEL] = true; on[PAD] = true; on[COUNTER] = p (0.6f); on[CHOP] = p (0.4f); if (p (0.3f)) { on[GUITAR] = true; on[PAD] = false; } on[ARP] = p (0.3f); break;
            case F_BOOM: on[CHORDS] = true; on[MEL] = p (0.6f); on[GUITAR] = p (0.3f); on[CHOP] = p (0.3f); on[COUNTER] = ! on[MEL] && p (0.5f); break;
            case F_RNB: on[CHORDS] = true; on[PAD] = true; on[GUITAR] = p (0.6f); on[MEL] = p (0.5f); on[COUNTER] = p (0.4f); break;
            case F_DANCE: on[CHORDS] = true; on[ARP] = true; on[PAD] = p (0.5f); on[MEL] = p (0.4f); break;
            case F_AFRO: on[GUITAR] = true; on[CHORDS] = true; on[ARP] = p (0.4f); on[MEL] = p (0.6f); on[COUNTER] = p (0.3f); break;
            case F_AMB: on[PAD] = true; on[ARP] = true; on[MEL] = p (0.6f); on[COUNTER] = p (0.5f); on[CHOP] = p (0.5f); break;
            default: on[CHORDS] = true; on[GUITAR] = p (0.6f); on[MEL] = true; on[PAD] = p (0.4f); break;
        }
        for (int l = 0; l < NL; ++l) S.mute[(size_t) l] = ! on[(size_t) l];
    }

    void all()
    {
        chords(); guitar(); pad(); arp(); melody(); counter(); chop(); arrange();
        if (fx != nullptr) for (int l = CHORDS; l <= CHOP; ++l) if (fx->has[(size_t) l]) { S.lane[(size_t) l] = fx->lane[(size_t) l]; S.mute[(size_t) l] = false; }
        if (fx != nullptr) for (int l = KICK; l <= PERC; ++l) if (fx->has[(size_t) l]) S.mute[(size_t) l] = false;
    }
};
