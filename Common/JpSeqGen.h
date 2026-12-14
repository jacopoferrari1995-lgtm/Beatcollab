#pragma once
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include "JpGroove.h"
#include "JpPatternBank.h"

// Il generatore di batteria del sequencer del Sampler, per ruoli invece che per pad.
// Stessa logica di Jackpot Sampler (Generator.cpp): righe scelte una volta con le battute pari che variano,
// rulli di hat per stile, ghost, raddoppio clap+rullante, 12 tipi di fill, fill a meta' giro, stili sperimentali,
// allungamento a 8 battute con le variazioni di fine frase (4a e 8a), VARIA, half time, loop scritti a mano e preset numerati.
namespace jps
{
enum Role { R_KICK, R_SNARE, R_CLAP, R_RIM, R_HAT, R_OPEN, R_PERC, R_TOM, R_CYM, R_808, kRoles };
struct Ev { double tick; int role; int vel; };
constexpr double kBar = 384.0;   // 96 tick per battito

inline juce::int64 mix (juce::uint32 s)
{
    juce::uint64 z = (juce::uint64) s + 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; z ^= z >> 31;
    return (juce::int64) (z & 0x7fffffffffffull);
}
inline int velOf (char c) { return c == 'X' ? 118 : c == 'x' ? 96 : c == 'o' ? 62 : c == '-' ? 48 : 0; }

struct Kit { bool has[kRoles]; Kit() { for (auto& h : has) h = true; has[R_TOM] = false; } };

struct Ctx
{
    Kit kit; juce::Random r; std::vector<Ev> ev; int bars = 4;
    Ctx (juce::uint32 seed, Kit k = {}) : kit (k), r (mix (seed)) {}
    int pad (Role ro) const { return kit.has[ro] ? (int) ro : -1; }
    void hit (int p, double tick, int vel)
    {
        if (p < 0 || vel <= 0) return;
        vel = juce::jlimit (20, 127, vel + r.nextInt ({ -5, 6 }));
        ev.push_back ({ juce::jmax (0.0, tick), p, vel });
    }
    void lane (int p, const char* row, int bar, float vs = 1.0f, double shift = 0)
    {
        if (p < 0 || row == nullptr) return; const int n = (int) std::strlen (row);
        for (int i = 0; i < juce::jmin (16, n); ++i) if (const int v = velOf (row[i])) hit (p, bar * kBar + i * 24.0 + shift, (int) (v * vs));
    }
    template <class T> const T& pick (const std::vector<T>& v) { return v[(size_t) r.nextInt ((int) v.size())]; }
    void finish() { ev = dedupe (ev); }
    static std::vector<Ev> dedupe (const std::vector<Ev>& in)
    {   // un solo colpo per ruolo e per istante (tiene il piu' forte)
        std::map<std::pair<int, long long>, int> best;
        for (auto& e : in) { auto key = std::make_pair (e.role, (long long) std::llround (e.tick * 10)); auto it = best.find (key); if (it == best.end() || it->second < e.vel) best[key] = e.vel; }
        std::vector<Ev> out; for (auto& [k, v] : best) out.push_back ({ k.second / 10.0, k.first, v });
        std::sort (out.begin(), out.end(), [] (const Ev& a, const Ev& b) { return a.tick < b.tick; });
        return out;
    }
};

inline juce::String mutate (juce::Random& r, const juce::String& row, float amt)
{
    juce::String s = row.paddedRight ('.', 16);
    for (int i = 1; i < 16; ++i)
    {
        if (s[i] != '.' && r.nextFloat() < amt * 0.5f) s = s.replaceSection (i, 1, ".");
        else if (s[i] == '.' && i % 2 == 0 && r.nextFloat() < amt * 0.25f) s = s.replaceSection (i, 1, "x");
    }
    return s;
}

// ----------------------------------------------------------------------- il giro di base (di solito 4 battute)
inline void drums (Ctx& c, const jpg::DStyle& S)
{
    auto& r = c.r;
    const int kick = c.pad (R_KICK) >= 0 ? c.pad (R_KICK) : c.pad (R_808);
    const bool kickIs808 = c.pad (R_KICK) < 0;
    int back = -1, layerPad = -1;
    {
        const int sn = c.pad (R_SNARE), cl = c.pad (R_CLAP), rim = c.pad (R_RIM) >= 0 ? c.pad (R_RIM) : c.pad (R_PERC);
        if (S.backInst == 1) back = cl >= 0 ? cl : sn; else if (S.backInst == 2) back = rim >= 0 ? rim : sn; else back = sn >= 0 ? sn : cl;
        if (back < 0) back = rim;
        if (r.nextFloat() < S.layer && sn >= 0 && cl >= 0) layerPad = back == sn ? cl : sn;
    }
    const int hat = c.pad (R_HAT);
    const int open = c.pad (R_OPEN), perc = c.pad (R_PERC) != back ? c.pad (R_PERC) : c.pad (R_RIM), perc2 = c.pad (R_RIM) != back ? c.pad (R_RIM) : -1;
    const int p808 = (! kickIs808 && S.m808 > 0) ? c.pad (R_808) : -1;
    const juce::String kA = c.pick (S.kick), kB = r.nextBool() ? juce::String (c.pick (S.kick)) : mutate (r, kA, 0.5f);
    const char* bk = c.pick (S.back);
    const char* ht = S.hat.empty() ? nullptr : c.pick (S.hat);
    const char* op = S.open.empty() ? nullptr : c.pick (S.open);
    const char* pc = S.perc.empty() ? nullptr : c.pick (S.perc);
    const char* pc2 = S.perc.size() > 1 && perc2 >= 0 && r.nextBool() ? c.pick (S.perc) : nullptr;
    const char* o8 = S.b808.empty() ? nullptr : c.pick (S.b808);
    const bool fill = r.nextFloat() < 0.75f;
    int fillKind = r.nextInt (12);
    if (S.hatMode == 1 && r.nextFloat() < 0.5f) { static const int tf[] = { 2, 4, 5, 11, 8 }; fillKind = tf[r.nextInt (5)]; }
    if (S.hatMode == 2 && r.nextFloat() < 0.5f) { static const int df[] = { 4, 5, 6 }; fillKind = df[r.nextInt (3)]; }
    if (S.swing > 0 && r.nextFloat() < 0.5f) { static const int bf[] = { 0, 1, 3, 9, 10 }; fillKind = bf[r.nextInt (5)]; }
    for (int b = 0; b < c.bars; ++b)
    {
        const bool last = b == c.bars - 1 && fill;
        const juce::String kr = (b % 2 == 0) ? kA : kB;
        c.lane (kick, kr.toRawUTF8(), b);
        if (p808 >= 0)
        {
            if (S.m808 == 1) { for (int i = 0; i < 16; ++i) if (kr[i] != '.' && r.nextFloat() < 0.88f) c.hit (p808, b * kBar + i * 24.0, 112); if (r.nextFloat() < 0.4f) c.hit (p808, b * kBar + (r.nextBool() ? 14 : 7) * 24.0, 100); }
            else if (o8 != nullptr) c.lane (p808, (b % 2 == 1 && r.nextBool()) ? c.pick (S.b808) : o8, b, 0.95f);
        }
        c.lane (back, bk, b, 1.0f, S.late);
        if (layerPad >= 0) c.lane (layerPad, bk, b, 0.8f, S.late);
        const int sn = c.pad (R_SNARE);
        if (sn >= 0 && S.ghost > 0) for (int i : { 3, 7, 9, 10, 14, 15 }) if (r.nextFloat() < S.ghost * 0.35f) c.hit (sn, b * kBar + i * 24.0, 52);
        if (hat >= 0)
        {
            if (S.hatMode == 0 && ht != nullptr)
            {
                c.lane (hat, ht, b, 0.85f);
                if (S.roll > 0 && r.nextFloat() < S.roll * 0.5f)
                {
                    const int beat = r.nextInt (4); const bool trip = r.nextBool(); const double b0 = b * kBar + beat * 96.0 + (r.nextBool() ? 48.0 : 0.0);
                    for (int q = 0; q < (trip ? 3 : 4); ++q) c.hit (hat, b0 + q * (trip ? 16.0 : 12.0), 56 + q * 12);
                }
            }
            else if (S.hatMode == 1)
            {
                const bool sixteen = r.nextFloat() < 0.45f;
                std::set<int> rolled; for (int q = 0; q < 4; ++q) if (r.nextFloat() < S.roll * 0.35f) rolled.insert (q * 4 + 2 * r.nextInt (2));
                for (int i = 0; i < 16; ++i)
                {
                    if (rolled.count (i)) { const bool trip = r.nextBool(); const int nn = trip ? 3 : 4; const double sp = trip ? 16.0 : 12.0; for (int q = 0; q < nn; ++q) c.hit (hat, b * kBar + i * 24.0 + q * sp, 60 + q * 14); i += 1; continue; }
                    if (sixteen || i % 2 == 0) c.hit (hat, b * kBar + i * 24.0, i % 4 == 0 ? 100 : 78);
                }
            }
            else
            {
                static const char* dr[] = { "x..x..x.x..x..x.", "x..x..x.x..x.x.x", "x..x..x.x..x..xx" };
                c.lane (hat, dr[r.nextInt (3)], b, 0.85f);
                if (r.nextFloat() < S.roll * 0.5f) { const int st = 12 + r.nextInt (3); for (int q = 0; q < 3; ++q) c.hit (hat, b * kBar + st * 24.0 + q * 16.0, 64 + q * 12); }
            }
        }
        if (open >= 0 && op != nullptr) c.lane (open, op, b, 0.85f);
        if (perc >= 0 && pc != nullptr) c.lane (perc, pc, b, 0.8f);
        if (pc2 != nullptr) c.lane (perc2, pc2, b, 0.75f);
        if (last)
        {
            const double bar0 = b * kBar, t0 = bar0 + 12 * 24.0, t8 = bar0 + 8 * 24.0, bar1 = bar0 + kBar;
            const int tom = c.pad (R_TOM), cl = c.pad (R_CLAP);
            auto clear = [&] (double from, std::initializer_list<int> keep)
            {
                c.ev.erase (std::remove_if (c.ev.begin(), c.ev.end(), [&] (const Ev& e)
                {
                    if (e.tick < from || e.tick >= bar1) return false;
                    for (int k : keep) if (e.role == k) return false;
                    return true;
                }), c.ev.end());
            };
            switch (fillKind)
            {
                case 0: if (sn >= 0) for (int q = 0; q < 4; ++q) c.hit (sn, t0 + q * 24.0, 70 + q * 14); break;
                case 1: if (tom >= 0) { for (int q = 0; q < 4; ++q) c.hit (tom, t0 + q * 24.0, 100); break; } [[fallthrough]];
                case 2: if (hat >= 0) for (int q = 0; q < 8; ++q) c.hit (hat, t0 + q * 12.0, 56 + q * 8); break;
                case 3: if (kick >= 0) { c.hit (kick, t0 + 2 * 24.0, 100); c.hit (kick, t0 + 3 * 24.0, 90); } break;
                case 4: if (sn >= 0) for (int q = 0; q < 6; ++q) c.hit (sn, t8 + q * 32.0, 64 + q * 10); break;
                case 5: clear (t0, { back }); break;
                case 6: if (sn >= 0)
                        { for (int q = 0; q < 2; ++q) c.hit (sn, t8 + q * 48.0, 72); for (int q = 0; q < 4; ++q) c.hit (sn, t0 - 48 + q * 24.0, 80 + q * 6); for (int q = 0; q < 4; ++q) c.hit (sn, t0 + 48 + q * 12.0, 96 + q * 6); }
                        break;
                case 7: if (open >= 0) c.hit (open, t0 + 2 * 24.0, 110); if (c.pad (R_CYM) >= 0) c.hit (c.pad (R_CYM), t0 + 2 * 24.0, 100); break;
                case 8: { const int f = cl >= 0 ? cl : sn; if (f >= 0) for (int q : { 1, 2, 3 }) { c.hit (f, t0 + q * 24.0, 90); c.hit (f, t0 + q * 24.0 + 6, 70); } } break;
                case 9: clear (t8, { -1 }); if (kick >= 0 && sn >= 0) for (int q : { 0, 3, 6, 10, 12 }) { c.hit (kick, t8 + q * 24.0, 110); c.hit (sn, t8 + q * 24.0, 100); } break;
                case 10: if (sn >= 0) { for (int q = 0; q < 8; ++q) { const bool tq = tom >= 0 && q % 2; c.hit (tq ? tom : sn, t8 + q * 24.0, 70 + q * 6); } } break;
                default: if (hat >= 0) { for (int q = 0; q < 16; ++q) c.hit (hat, t0 + q * 6.0, 40 + q * 4); } break;
            }
        }
        if (c.bars >= 4 && b == 1 && r.nextFloat() < 0.35f)
        {
            const double t = b * kBar + 14 * 24.0;
            if (sn >= 0 && r.nextBool()) { c.hit (sn, t, 60); c.hit (sn, t + 24, 72); }
            else if (hat >= 0) for (int q = 0; q < 4; ++q) c.hit (hat, t + 24 + q * 6.0, 50 + q * 8);
        }
    }
    if (S.drop > 0 || S.drift > 0 || S.glitch > 0)
    {
        std::vector<Ev> out;
        for (auto e : c.ev)
        {
            const bool down = std::fmod (e.tick, kBar) < 1.0;
            const bool mainBack = e.role == back && e.vel >= 110;
            if (! down && ! mainBack && r.nextFloat() < S.drop) continue;
            if (! down && S.drift > 0) e.tick = juce::jmax (0.0, e.tick + r.nextInt ({ -(int) S.drift, (int) S.drift + 1 }));
            out.push_back (e);
        }
        c.ev = out;
        for (int b = 0; b < c.bars; ++b)
        {
            if (r.nextFloat() < S.glitch)
            {
                std::vector<Ev> cand; for (auto& e : c.ev) if (e.tick >= b * kBar && e.tick < (b + 1) * kBar && e.role != p808) cand.push_back (e);
                if (! cand.empty())
                {
                    const auto e = cand[(size_t) r.nextInt ((int) cand.size())]; const int nn = 3 + r.nextInt (4); const double sp = r.nextBool() ? 12.0 : 6.0; const bool up = r.nextBool();
                    for (int q = 1; q <= nn; ++q) c.hit (e.role, e.tick + q * sp, juce::jlimit (30, 120, up ? 50 + q * 12 : e.vel - q * 12));
                }
            }
            if (r.nextFloat() < S.glitch * 0.5f)
            {
                const double t0 = b * kBar + (1 + r.nextInt (3)) * 96.0;
                c.ev.erase (std::remove_if (c.ev.begin(), c.ev.end(), [&] (const Ev& e) { return e.tick >= t0 && e.tick < t0 + 96; }), c.ev.end());
            }
        }
    }
    if (c.pad (R_CYM) >= 0 && c.bars >= 4 && r.nextFloat() < 0.35f) c.hit (c.pad (R_CYM), 0, 96);
}

// ----------------------------------------------------------------------- allunga a newBars: le battute si ripetono e la 4a e l'8a cambiano
inline std::vector<Ev> extend (std::vector<Ev> ev, int cur, int newBars, juce::uint32 seed)
{
    if (ev.empty() || newBars <= cur) return ev;
    double last = 0; for (auto& e : ev) last = juce::jmax (last, e.tick);
    int have = juce::jlimit (1, 8, (int) std::floor (last / kBar) + 1);
    for (int b : { 1, 2, 4, 8 }) if (b >= have) { have = b; break; }
    if (have >= newBars) return ev;
    cur = juce::jmax (cur, have);
    ev.erase (std::remove_if (ev.begin(), ev.end(), [cur] (const Ev& e) { return e.tick >= cur * kBar; }), ev.end());
    juce::Random r ((juce::int64) seed);
    constexpr double st = kBar / 16.0;
    auto used = [&ev] (int p) { for (auto& e : ev) if (e.role == p) return true; return false; };
    const int snare = used (R_SNARE) ? R_SNARE : used (R_CLAP) ? R_CLAP : R_SNARE;
    const int hat = used (R_HAT) ? R_HAT : -1, kick = R_KICK, b808 = R_808, cym = R_CYM, tom = -1;
    std::vector<Ev> out;
    for (int b = 0; b < newBars; ++b)
        for (auto& e : ev) if ((int) (e.tick / kBar) == b % cur) out.push_back ({ e.tick + (b - b % cur) * kBar, e.role, e.vel });
    auto isDrum = [] (int p) { return p != R_808; };
    auto clear = [&out] (double t0, double t1, std::function<bool (int)> which) { out.erase (std::remove_if (out.begin(), out.end(), [&] (const Ev& e) { return e.tick >= t0 && e.tick < t1 && which (e.role); }), out.end()); };
    for (int b = 3; b < newBars; b += 4)
    {
        const bool big = b == newBars - 1 && newBars >= 8;
        const double t0 = b * kBar;
        int kind = r.nextInt (big ? 5 : 4);
        if (hat < 0 && kind == 1) kind = 2;
        switch (kind)
        {
            case 0:
            {
                const int from = big ? 8 : 12;
                clear (t0 + from * st, t0 + kBar, [&] (int p) { return p == snare || p == hat || p == tom; });
                for (int s = from; s < 16; ++s) if (big || s % 2 == 0 || s >= 14) out.push_back ({ t0 + s * st, snare, juce::jlimit (40, 127, 60 + (s - from) * 8) });
                break;
            }
            case 1:
                clear (t0 + 12 * st, t0 + kBar, [&] (int p) { return p == hat; });
                for (int k = 0; k < 8; ++k) out.push_back ({ t0 + 12 * st + k * st * 0.5, hat, 50 + k * 8 });
                break;
            case 2:
                clear (t0 + 12 * st, t0 + kBar, [&] (int p) { return isDrum (p) || p == b808; });
                out.push_back ({ t0 + 15 * st, snare, 96 });
                break;
            case 3:
            {
                clear (t0 + 8 * st, t0 + kBar, [&] (int p) { return p == kick || p == b808; });
                static const char* alt[] = { "X..X..X.", "X.X...X.", "..X.X..X", "X...X.X." };
                const juce::String a = alt[r.nextInt (4)];
                for (int s = 0; s < 8; ++s) if (a[s] == 'X') { out.push_back ({ t0 + (8 + s) * st, kick, 110 }); if (used (b808)) out.push_back ({ t0 + (8 + s) * st, b808, 104 }); }
                break;
            }
            default:
                clear (t0 + 8 * st, t0 + kBar, [&] (int p) { return p == kick || p == b808 || p == snare; });
                for (int s : { 12, 13, 14, 15 }) out.push_back ({ t0 + s * st, snare, 70 + (s - 12) * 15 });
                break;
        }
        if (b + 1 < newBars) out.push_back ({ (b + 1) * kBar, cym, 100 });
    }
    std::sort (out.begin(), out.end(), [] (const Ev& a, const Ev& b) { return a.tick < b.tick; });
    return out;
}

// ----------------------------------------------------------------------- VARIA (riparte sempre dal pattern che gli dai)
// where: 0 fine frase (4a e 8a), 1 seconda meta', 2 ovunque
inline std::vector<Ev> vary (std::vector<Ev> ev, int bars, float amt, int where, juce::uint32 seed, int* nChanges = nullptr)
{
    amt = juce::jlimit (0.01f, 1.0f, amt); bars = juce::jmax (1, bars);
    if (ev.empty()) return ev;
    juce::Random r (mix (seed));
    constexpr double st = kBar / 16.0;
    auto used = [&ev] (int p) { for (auto& e : ev) if (e.role == p) return true; return false; };
    const int snare = used (R_SNARE) ? R_SNARE : used (R_CLAP) ? R_CLAP : -1;
    const int ghostPad = R_SNARE;
    const int hat = used (R_HAT) ? R_HAT : -1, open = R_OPEN, kick = used (R_KICK) ? R_KICK : -1, b808 = R_808, tom = -1, cym = R_CYM;
    auto isDrum = [] (int p) { return p != R_808; };
    std::vector<int> target;
    for (int b = 0; b < bars; ++b)
    {
        const bool phraseEnd = b % 4 == 3 || b == bars - 1;
        if (where == 0 ? phraseEnd : where == 1 ? (bars == 1 || b >= bars / 2) : true) target.push_back (b);
    }
    auto inBar = [] (const Ev& e, int b) { return e.tick >= b * kBar && e.tick < (b + 1) * kBar; };
    auto has = [&ev] (int p, double t) { for (auto& e : ev) if (e.role == p && std::abs (e.tick - t) < 6) return true; return false; };
    auto clear = [&ev] (double t0, double t1, std::function<bool (int)> which) { ev.erase (std::remove_if (ev.begin(), ev.end(), [&] (const Ev& e) { return e.tick >= t0 && e.tick < t1 && which (e.role); }), ev.end()); };
    int changes = 0;
    for (int b : target)
    {
        const double t0 = b * kBar;
        for (auto& e : ev) if (inBar (e, b) && isDrum (e.role)) e.vel = juce::jlimit (25, 127, e.vel + r.nextInt ({ -(int) (3 + 12 * amt), (int) (3 + 8 * amt) + 1 }));
        {
            const size_t before = ev.size();
            ev.erase (std::remove_if (ev.begin(), ev.end(), [&] (const Ev& e) { return inBar (e, b) && e.role == ghostPad && e.vel < 66 && r.nextFloat() < amt * 0.45f; }), ev.end());
            changes += (int) (before - ev.size());
            for (int s : { 3, 6, 7, 9, 10, 13, 15 }) if (r.nextFloat() < amt * 0.22f && ! has (ghostPad, t0 + s * st)) { ev.push_back ({ t0 + s * st, ghostPad, 30 + r.nextInt (22) }); ++changes; }
        }
        if (hat >= 0)
        {
            if (r.nextFloat() < amt * 0.7f)
            {
                const int beat = 1 + r.nextInt (3); const double b0 = t0 + beat * 96.0 + (r.nextBool() ? 48.0 : 0.0); const bool trip = r.nextBool();
                clear (b0, b0 + 48, [hat] (int p) { return p == hat; });
                for (int q = 0; q < (trip ? 3 : 4); ++q) ev.push_back ({ b0 + q * (trip ? 16.0 : 12.0), hat, 52 + q * 12 });
                ++changes;
            }
            const size_t before = ev.size();
            ev.erase (std::remove_if (ev.begin(), ev.end(), [&] (const Ev& e) { return inBar (e, b) && e.role == hat && std::fmod (e.tick, 96.0) > 1 && r.nextFloat() < amt * 0.18f; }), ev.end());
            changes += (int) (before - ev.size());
            if (r.nextFloat() < amt * 0.3f && ! has (open, t0 + 14 * st)) { ev.push_back ({ t0 + 14 * st, open, 92 }); ++changes; }
        }
        if (kick >= 0)
        {
            std::vector<size_t> ks; for (size_t i = 0; i < ev.size(); ++i) if (ev[i].role == kick && inBar (ev[i], b) && ev[i].tick - t0 > 1) ks.push_back (i);
            auto follow = [&] (double from, double to) { for (auto& e : ev) if (e.role == b808 && std::abs (e.tick - from) < 6) e.tick = to; };
            if (! ks.empty() && r.nextFloat() < amt * 0.5f)
            {
                auto& e = ev[ks[(size_t) r.nextInt ((int) ks.size())]]; const double old = e.tick;
                const double nt = juce::jlimit (t0 + st, t0 + kBar - st, old + (r.nextBool() ? 1 : -1) * st * (1 + r.nextInt (2)));
                if (! has (kick, nt)) { e.tick = nt; follow (old, nt); ++changes; }
            }
            if (r.nextFloat() < amt * 0.35f)
            {
                const double t = t0 + (8 + r.nextInt (4) * 2) * st;
                if (! has (kick, t)) { ev.push_back ({ t, kick, 92 }); if (used (b808) && r.nextBool()) ev.push_back ({ t, b808, 96 }); ++changes; }
            }
            if (! ks.empty() && r.nextFloat() < amt * 0.25f)
            {
                const double t = ev[ks.back()].tick; ev.erase (std::remove_if (ev.begin(), ev.end(), [&] (const Ev& e) { return (e.role == kick || e.role == b808) && std::abs (e.tick - t) < 6; }), ev.end()); ++changes;
            }
        }
        const bool phraseEnd = b % 4 == 3 || b == bars - 1;
        if (phraseEnd && r.nextFloat() < 0.25f + amt * 0.75f)
        {
            const int from = amt > 0.66f ? 8 : amt > 0.33f ? 12 : 14;
            int kind = r.nextInt (amt > 0.5f ? 5 : 3);
            if (snare < 0 && (kind == 0 || kind == 4)) kind = 1;
            if (hat < 0 && kind == 1) kind = 2;
            switch (kind)
            {
                case 0: clear (t0 + from * st, t0 + kBar, [&] (int p) { return p == snare || p == hat; });
                        for (int s = from; s < 16; ++s) ev.push_back ({ t0 + s * st, (tom >= 0 && amt > 0.6f && s % 3 == 2) ? tom : snare, juce::jlimit (40, 127, 60 + (s - from) * 9) });
                        break;
                case 1: clear (t0 + juce::jmax (from, 12) * st, t0 + kBar, [hat] (int p) { return p == hat; });
                        for (int k = 0; k < (16 - juce::jmax (from, 12)) * 2; ++k) ev.push_back ({ t0 + juce::jmax (from, 12) * st + k * st * 0.5, hat, 48 + k * 6 });
                        break;
                case 2: clear (t0 + juce::jmax (from, 12) * st, t0 + kBar, [&] (int p) { return isDrum (p) || p == b808; });
                        if (snare >= 0) ev.push_back ({ t0 + 15 * st, snare, 96 });
                        break;
                case 3: clear (t0 + 8 * st, t0 + kBar, [&] (int p) { return p == kick || p == b808 || p == snare; });
                        if (snare >= 0) for (int s : { 12, 13, 14, 15 }) ev.push_back ({ t0 + s * st, snare, 70 + (s - 12) * 15 });
                        break;
                default: if (snare >= 0) for (int q = 0; q < 6; ++q) ev.push_back ({ t0 + 8 * st + q * 32.0, snare, 64 + q * 10 });
                        break;
            }
            if (b + 1 < bars && amt > 0.5f) ev.push_back ({ (b + 1) * kBar, cym, 96 });
            ++changes;
        }
    }
    std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.tick < b.tick || (a.tick == b.tick && a.role < b.role); });
    ev.erase (std::unique (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.role == b.role && std::abs (a.tick - b.tick) < 3; }), ev.end());
    if (nChanges != nullptr) *nChanges = changes;
    return ev;
}

// ----------------------------------------------------------------------- loop scritti a mano della banca, sui ruoli
inline std::vector<Ev> bankLoop (int index, int* barsOut = nullptr)
{
    const auto& bank = jpg::patternBank(); index = juce::jlimit (0, (int) bank.size() - 1, index);
    const auto& B = bank[(size_t) index];
    int len = 32; for (auto& [pd, str] : B.lanes) len = juce::jmax (len, (int) std::strlen (str));
    len = len > 32 ? 64 : 32;
    // disposizione dei kit di fabbrica -> ruolo (1 cassa, 2 rullante, 3 hat, 4 open, 5 clap, 6-7 perc, 8 piatto, 9 808)
    static const int lay[16] = { R_KICK, R_SNARE, R_HAT, R_OPEN, R_CLAP, R_PERC, R_RIM, R_CYM, R_808, -1, -1, -1, -1, -1, -1, -1 };
    std::vector<Ev> ev;
    for (auto [pd0, str] : B.lanes)
    {
        const int pd = jpg::bankPadRemap (B.genre, pd0); if (pd < 1 || pd > 16) continue;
        const int ro = lay[pd - 1]; if (ro < 0) continue;
        const int n = (int) std::strlen (str);
        for (int i = 0; i < juce::jmin (len, n); ++i)
        {
            const char ch = str[i]; const int v = ch == 'X' ? 127 : ch == 'x' ? 100 : ch == 'o' ? 72 : ch == '-' ? 48 : 0;
            if (v > 0) ev.push_back ({ i * 24.0, ro, v });
        }
    }
    if (barsOut != nullptr) *barsOut = len / 16;
    return Ctx::dedupe (ev);
}

// ----------------------------------------------------------------------- i preset di uno stile (come nel Sampler)
struct Preset { juce::String name; int bank; juce::uint32 seed; };
inline std::vector<Preset> presets (int style)
{
    std::vector<Preset> v; const auto& D = jpg::dstyles(); style = juce::jlimit (0, (int) D.size() - 1, style);
    const auto& ds = D[(size_t) style];
    bool firstOfGenre = true; for (int i = 0; i < style; ++i) if (juce::String (D[(size_t) i].bankGenre) == ds.bankGenre) firstOfGenre = false;
    if (firstOfGenre) for (int i = 0; i < (int) jpg::patternBank().size(); ++i) if (juce::String (jpg::patternBank()[(size_t) i].genre) == ds.bankGenre) v.push_back ({ juce::String ("Scritto | ") + jpg::patternBank()[(size_t) i].name, i, 0 });
    static const char* adj[] = { "Classico", "Rimbalzo", "Notte", "Spezzato", "Pieno", "Minimale", "Sporco", "Strada", "Fumo", "Pesante", "Leggero", "Nervoso", "Lento", "Caldo", "Freddo", "Ultimo giro",
                                 "Seconda strofa", "Ritornello", "Intro", "Bridge", "Dopo mezzanotte", "Cantina", "Tetto", "Periferia" };
    for (int k = 0; k < 24; ++k) v.push_back ({ juce::String (k + 1).paddedLeft ('0', 2) + "  " + adj[k], -1, (juce::uint32) (style * 7919 + k * 104729 + 17) });
    return v;
}

// ----------------------------------------------------------------------- GENERA come nel Sampler: giro di base, allungato a 'bars' con le variazioni, half time
// bank >= 0: un loop scritto a mano invece del generatore
inline std::vector<Ev> generate (int style, juce::uint32 seed, int bars, bool half, int bank = -1, Kit kit = {})
{
    const auto& D = jpg::dstyles(); if (D.empty()) return {};
    const auto& ds = D[(size_t) juce::jlimit (0, (int) D.size() - 1, style)];
    std::vector<Ev> ev; int got = 1;
    if (bank >= 0) ev = bankLoop (bank, &got);
    else
    {
        Ctx c (seed, kit); c.bars = juce::jlimit (1, juce::jmax (1, ds.bars), bars);
        drums (c, ds); c.finish(); ev = c.ev; got = c.bars;
    }
    if (bars > got) ev = extend (ev, got, bars, seed * 2654435761u + 7);
    ev.erase (std::remove_if (ev.begin(), ev.end(), [bars] (const Ev& e) { return e.tick >= bars * kBar; }), ev.end());
    if (half)
    {   // HALF TIME: la prima meta' allungata al doppio (il rullante passa sul 3), gli hat restano alla loro velocita'
        const double span = bars * kBar; std::vector<Ev> out;
        for (auto e : ev)
        {
            if (e.role == R_HAT || e.role == R_OPEN) { out.push_back (e); continue; }
            if (e.tick < span * 0.5) { e.tick *= 2.0; out.push_back (e); }
        }
        std::sort (out.begin(), out.end(), [] (const Ev& a, const Ev& b) { return a.tick < b.tick; });
        ev = out;
    }
    return ev;
}
}
