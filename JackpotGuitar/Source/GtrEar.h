#pragma once
// ORECCHIO: la parte di un altro strumento (un MIDI trascinato o un altro plugin Jackpot collegato) letta e usata per comporre insieme.
// 1. LEGGERE: i MIDI dei plugin Jackpot portano dentro il giro esatto; negli altri si trovano tonalita', scala e accordi con le durate.
// 2. CAPIRE: dove cadono gli accenti, dove e' fitta, dove tace, che melodia canta, in che registro sta, quanto e' dietro o avanti.
// 3. RISPONDERE: INCASTRO (stessi accenti), RISPONDE (si dirada dove l'altro suona e nei vuoti riprende il suo motivo),
//    SOSTIENE (tappeto: solo i cambi). Sempre: stesso groove, stessa curva di dinamica, niente seconde che stridono, basso uno solo.
#include "GtrGen.h"
#include "GiroTl.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <set>

namespace gtr
{
enum EarKind { EK_ACCORDI, EK_BASSO, EK_MELODIA, EK_BATTERIA, EK_MISTO, kEarKinds };
inline const char* earKindName (int k) { static const char* n[kEarKinds] = { "ACCORDI", "BASSO", "MELODIA", "BATTERIA", "ACCORDI E MELODIA" }; return n[juce::jlimit (0, kEarKinds - 1, k)]; }
enum Rel { R_AUTO, R_INCASTRO, R_RISPONDE, R_SOSTIENE, kRels };
inline const char* relName (int r) { static const char* n[kRels] = { "AUTO", "INCASTRO", "RISPONDE", "SOSTIENE" }; return n[juce::jlimit (0, kRels - 1, r)]; }

struct RN { double beat, len; int note; float vel; int layer; };
// il giro che viaggia con la parte
struct GiroMeta
{
    bool ok = false, exact = false; int key = 9, scale = 0, genre = -1, mood = -1, bars = 2, perBar = 0, color = 0, half = 0; juce::String tl, chords;
    juce::var toVar() const { auto* o = new juce::DynamicObject(); o->setProperty ("key", key); o->setProperty ("scale", scale); o->setProperty ("genre", genre); o->setProperty ("mood", mood); o->setProperty ("bars", bars); o->setProperty ("perBar", perBar); o->setProperty ("color", color); o->setProperty ("half", half); o->setProperty ("tl", tl); o->setProperty ("chords", chords); return juce::var (o); }
    static GiroMeta from (const juce::var& v) { GiroMeta m; if (! v.isObject()) return m; m.key = juce::jlimit (0, 11, (int) v["key"]); m.scale = juce::jlimit (0, kScales - 1, (int) v["scale"]); m.genre = v["genre"]; m.mood = v["mood"]; m.bars = juce::jlimit (0, 4, (int) v["bars"]); m.perBar = juce::jlimit (0, 2, (int) v["perBar"]); m.color = juce::jlimit (0, 4, (int) v["color"]); m.half = v["half"]; m.tl = v["tl"].toString(); m.chords = v["chords"].toString(); m.ok = m.exact = ! parseTl (m.tl).empty(); return m; }
    juce::String sig() const { return juce::String (key) + "|" + juce::String (scale) + "|" + juce::String (genre) + "|" + juce::String (mood) + "|" + juce::String (bars) + "|" + juce::String (color) + "|" + juce::String (half) + "|" + tl; }
};

struct Ref
{
    std::vector<RN> n; double len = 16; int kind = EK_ACCORDI; juce::String name, id;
    // ricavati
    std::vector<float> acc; std::vector<double> off; std::vector<RN> top; std::vector<float> energy; int lowest = 127; bool hasBass = false; juce::String fp;
    static double wrap (double t, double L) { t = std::fmod (t, L); return t < 0 ? t + L : t; }
    int steps() const { return juce::jmax (1, (int) std::lround (len * 4.0)); }
    float strength (int k) const { return acc.empty() ? 0.0f : acc[(size_t) (((k % (int) acc.size()) + (int) acc.size()) % (int) acc.size())]; }
    void analyse()
    {
        std::stable_sort (n.begin(), n.end(), [] (const RN& a, const RN& b) { return a.beat < b.beat; });
        const int N = steps(); acc.assign ((size_t) N, 0.0f); off.assign (16, 0.0); std::vector<int> cnt (16, 0); energy.assign ((size_t) juce::jmax (1, (int) std::ceil (len / 4.0)), 0.0f); std::vector<int> ec (energy.size(), 0);
        lowest = 127; top.clear(); juce::int64 h = 1469598103934665603LL;
        for (auto& e : n)
        {
            const int k = (int) std::lround (e.beat * 4.0); float w = e.vel;
            if (kind == EK_BATTERIA) w *= e.note == 35 || e.note == 36 ? 1.3f : e.note == 38 || e.note == 40 || e.note == 39 ? 0.12f : 0.0f;   // comanda la cassa
            acc[(size_t) (k % N)] += w; const double d = e.beat - k * 0.25; if (std::abs (d) < 0.1) { off[(size_t) (k % 16)] += d; ++cnt[(size_t) (k % 16)]; }
            const size_t b = juce::jmin (energy.size() - 1, (size_t) (e.beat / 4.0)); energy[b] += e.vel; ++ec[b];
            if (kind != EK_BATTERIA) lowest = juce::jmin (lowest, e.note);
            h = (h ^ (juce::int64) (std::lround (e.beat * 480) * 131 + e.note * 7 + std::lround (e.vel * 100) + std::lround (e.len * 100) * 17)) * 1099511628211LL;
        }
        for (int k = 0; k < 16; ++k) if (cnt[(size_t) k]) off[(size_t) k] /= cnt[(size_t) k];
        for (size_t b = 0; b < energy.size(); ++b) if (ec[b]) energy[b] /= (float) ec[b];
        float mx = 0; for (float x : acc) mx = juce::jmax (mx, x); if (mx > 0) for (auto& x : acc) x = std::sqrt (x / mx);
        // melodia: la nota piu' alta di ogni attacco (nei misti solo se sta sopra gli accordi)
        for (size_t i = 0; i < n.size() && kind != EK_BATTERIA; )
        {
            size_t j = i; RN best = n[i]; while (j < n.size() && n[j].beat < n[i].beat + 0.09) { if (n[j].note > best.note) best = n[j]; ++j; }
            if (top.empty() || best.beat > top.back().beat + 0.09) top.push_back (best); i = j;
        }
        if (kind == EK_MISTO) { std::vector<RN> m; for (auto& e : n) if (e.layer == 2) { if (! m.empty() && e.beat < m.back().beat + 0.09) { if (e.note > m.back().note) m.back() = e; } else m.push_back (e); } if (m.size() >= 3) top = m; }
        hasBass = kind == EK_BASSO || (kind != EK_BATTERIA && lowest < 46);
        fp = juce::String::toHexString (h) + "k" + juce::String (kind);
    }
    int onsets (double a, double b) const { int c = 0; const auto& v = kind == EK_MELODIA || kind == EK_MISTO || kind == EK_BASSO ? top : top; double last = -9; for (auto& e : v) { if (e.beat >= a - 0.06 && e.beat < b - 0.06 && e.beat - last > 0.09) { ++c; last = e.beat; } } return c; }
    juce::String notesToString() const { juce::String s; for (auto& e : n) s << juce::String (e.beat, 4) << "," << juce::String (e.len, 4) << "," << e.note << "," << juce::roundToInt (e.vel * 127) << "," << e.layer << ";"; return s; }
    static std::vector<RN> notesFrom (const juce::String& s)
    {
        std::vector<RN> v; for (auto& t : juce::StringArray::fromTokens (s, ";", "")) { const auto q = juce::StringArray::fromTokens (t, ",", ""); if (q.size() < 5 || v.size() >= 4000) continue; RN e { q[0].getDoubleValue(), juce::jmax (0.02, q[1].getDoubleValue()), juce::jlimit (0, 127, q[2].getIntValue()), juce::jlimit (0.01f, 1.0f, (float) q[3].getIntValue() / 127.0f), q[4].getIntValue() }; if (e.beat >= 0 && e.beat < 256) v.push_back (e); }
        return v;
    }
};
inline int guessKind (const std::vector<RN>& n)
{
    if (n.empty()) return EK_ACCORDI;
    bool l2 = false, l1 = false; double av = 0, poly = 0; for (auto& e : n) { l2 |= e.layer == 2; l1 |= e.layer != 2; av += e.note; int s = 0; for (auto& f : n) if (f.beat <= e.beat + 0.05 && f.beat + f.len > e.beat + 0.06) ++s; poly += s; }
    av /= (double) n.size(); poly /= (double) n.size();
    if (l2 && l1) return EK_MISTO;
    if (poly < 1.45) return av < 52 ? EK_BASSO : EK_MELODIA;
    return EK_ACCORDI;
}

// ------------------------------------------------------------------------------------------------ TONALITA' E ACCORDI da un MIDI qualsiasi
inline GiroMeta findGiro (const std::vector<RN>& n, double len)
{
    GiroMeta m; if (n.size() < 3) return m;
    double H[12] {}, tot = 0; for (auto& e : n) { const double w = juce::jmin (2.0, e.len) * (0.4 + e.vel); H[e.note % 12] += w; tot += w; }
    // il basso di ogni battuta dice dove sta la tonica
    auto bassAt = [&] (double a, double b) { int best = -1; for (auto& e : n) if (e.beat < b - 0.05 && e.beat + e.len > a + 0.05 && (best < 0 || e.note < best)) best = e.note; return best < 0 ? -1 : best % 12; };
    const int b0 = bassAt (0, 1), bl = bassAt (len - 2, len);
    double bs = -1e9;
    for (int k = 0; k < 12; ++k) for (int s = 0; s < kScales; ++s)
    {
        const auto sc = scaleSet (k, s); double in = 0; for (int p = 0; p < 12; ++p) if (sc[(size_t) p]) in += H[p];
        const bool mi = isMinorScale (s); const int th = (k + (mi ? 3 : 4)) % 12, fi = (k + 7) % 12;
        double q = in / tot * 3.0 + 0.55 * H[k] / tot + 0.25 * H[fi] / tot + 0.2 * H[th] / tot + (b0 == k ? 0.14 : 0) + (bl == k ? 0.04 : 0) + (s == MINORE || s == MAGGIORE ? 0.035 : 0.0);
        // il modo si sceglie solo se la sua nota caratteristica suona davvero
        for (int p = 0; p < 12; ++p) if (sc[(size_t) p] && H[p] < tot * 0.004) q -= 0.02;
        if (q > bs) { bs = q; m.key = k; m.scale = s; }
    }
    // accordi: programmazione dinamica a ottavi, gradi della scala (e prestiti ammessi), cambi volentieri sul battere
    Settings gs; gs.key = m.key; gs.scale = m.scale; gs.color = 0;
    struct Cand { int code; Chord c; }; std::vector<Cand> cd; for (int d = 0; d < 7; ++d) cd.push_back ({ d, slotChord (gs, withCol (d, 0)) }); for (int d = 0; d < 7; ++d) if (canBorrow (m.scale, d)) cd.push_back ({ 10 + d, slotChord (gs, withCol (10 + d, 0)) });
    const int F = juce::jmax (1, (int) std::lround (len * 2.0)), C = (int) cd.size(); std::vector<std::vector<double>> best ((size_t) F, std::vector<double> ((size_t) C, -1e9)); std::vector<std::vector<int>> from ((size_t) F, std::vector<int> ((size_t) C, 0));
    std::vector<std::array<double, 12>> hist ((size_t) F);
    for (int f = 0; f < F; ++f)
    {
        const double a = f * 0.5, b = a + 0.5; auto& h = hist[(size_t) f]; h.fill (0); double t = 0; int att = 0, low = 128;
        for (auto& e : n) { const double ov = juce::jmin (b, e.beat + e.len) - juce::jmax (a, e.beat); const bool on = e.beat > a - 0.08 && e.beat < a + 0.12; if (on) ++att; if (ov <= 0.02) continue; const double w = ov * (0.4 + e.vel) * (on ? 1.5 : 1.0); h[(size_t) (e.note % 12)] += w; t += w; if (ov > 0.1) low = juce::jmin (low, e.note); }
        const double pen = f % 8 == 0 ? 0.25 : f % 4 == 0 ? 0.6 : (f % 2 == 0 ? 1.0 : 1.35); const double p2 = pen * (att >= 3 ? 0.55 : 1.0) + (att == 0 ? 1.0 : 0.0);
        for (int c = 0; c < C; ++c)
        {
            double e = 0; const auto& ch = cd[(size_t) c].c;
            if (t > 1e-6)
            {
                for (int p = 0; p < 12; ++p) { if (h[(size_t) p] <= 0) continue; double w = -0.75; if (p == ch.root) w = 1.0; else if (p == ch.third) w = 1.0; else if (p == ch.fifth) w = 0.75; else if (((p - ch.root) % 12 + 12) % 12 >= 10) w = -0.05; else if (((p - ch.root) % 12 + 12) % 12 == 2) w = -0.2; e += w * h[(size_t) p] / t; }
                if (low < 128) { const int lp = low % 12; e += lp == ch.root ? (low < 60 ? 0.55 : 0.2) : lp == ch.third || lp == ch.fifth ? 0.1 : -0.15; }
                if (ch.fifth >= 0 && ((ch.fifth - ch.root) % 12 + 12) % 12 != 7) e -= 0.3; if (cd[(size_t) c].code >= 10) e -= 0.25;
                e *= juce::jmin (1.0, t * 1.4);
            }
            if (f == 0) best[0][(size_t) c] = e + (c == 0 ? 0.05 : 0);
            else for (int q = 0; q < C; ++q) { const double v = best[(size_t) f - 1][(size_t) q] + e - (q == c ? 0 : p2); if (v > best[(size_t) f][(size_t) c]) { best[(size_t) f][(size_t) c] = v; from[(size_t) f][(size_t) c] = q; } }
        }
    }
    std::vector<int> path ((size_t) F); int c = 0; for (int q = 1; q < C; ++q) if (best[(size_t) F - 1][(size_t) q] > best[(size_t) F - 1][(size_t) c]) c = q;
    for (int f = F - 1; f >= 0; --f) { path[(size_t) f] = c; c = from[(size_t) f][(size_t) c]; }
    Cells cells;
    for (int f = 0; f < F; )
    {
        int g = f; std::array<double, 12> h {}; double t = 0; while (g < F && path[(size_t) g] == path[(size_t) f] && g - f < 32) { for (int p = 0; p < 12; ++p) { h[(size_t) p] += hist[(size_t) g][(size_t) p]; t += hist[(size_t) g][(size_t) p]; } ++g; }
        const auto& ch = cd[(size_t) path[(size_t) f]]; double sev = 0, nin = 0; for (int p = 0; p < 12; ++p) { const int iv = ((p - ch.c.root) % 12 + 12) % 12; if (iv == 10 || iv == 11) sev += h[(size_t) p]; if (iv == 2) nin += h[(size_t) p]; }
        const int col = t <= 0 ? -1 : sev > t * 0.13 ? (nin > t * 0.1 ? 2 : 1) : nin > t * 0.13 ? 6 : 0;
        cells.push_back ({ withCol (ch.code, col), (g - f) * 0.5, 0 }); f = g;
    }
    // un giro che si ripete si scrive una volta sola
    auto same = [] (const Cells& a, const Cells& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); ++i) if (codeDeg (a[i].code) != codeDeg (b[i].code) || std::abs (a[i].beats - b[i].beats) > 0.01) return false; return true; };
    for (int it = 0; it < 3; ++it) { const double L = cellsLen (cells); if (cells.size() % 2 || L < 7.9) break; Cells a (cells.begin(), cells.begin() + (long) cells.size() / 2), b (cells.begin() + (long) cells.size() / 2, cells.end()); if (std::abs (cellsLen (a) - L / 2) > 0.01 || ! same (a, b)) break; cells = a; }
    m.tl = writeTl (cells); m.ok = ! cells.empty(); return m;
}

// ------------------------------------------------------------------------------------------------ MIDI: leggere e scrivere
struct Heard { bool ok = false; Ref ref; GiroMeta giro; juce::String error; };
inline Heard readMidi (const juce::File& f)
{
    Heard r; juce::FileInputStream in (f); juce::MidiFile mf; if (! in.openedOk() || ! mf.readFrom (in)) { r.error = "Non riesco a leggere questo MIDI"; return r; }
    const double T = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 960.0; bool drum = false; int nd = 0, nn = 0; double endMark = 0;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence s (*mf.getTrack (t)); s.updateMatchedPairs();
        for (int i = 0; i < s.getNumEvents(); ++i)
        {
            const auto* h = s.getEventPointer (i); const auto& m = h->message;
            if (m.isTextMetaEvent()) { const auto x = m.getTextFromTextMetaEvent(); if (x.startsWith ("JACKPOT:")) { const auto v = juce::JSON::parse (x.substring (8)); if (v.isObject()) { r.giro = GiroMeta::from (v["giro"]); r.ref.id = v["id"].toString(); r.ref.name = v["name"].toString(); r.ref.kind = juce::jlimit (0, kEarKinds - 1, (int) v["kind"]); r.ref.len = juce::jlimit (4.0, 64.0, (double) v["len"]); } } }
            if (m.isEndOfTrackMetaEvent()) endMark = juce::jmax (endMark, m.getTimeStamp() / T);
            if (! m.isNoteOn()) continue;
            const double on = m.getTimeStamp() / T, off = h->noteOffObject != nullptr ? h->noteOffObject->message.getTimeStamp() / T : on + 0.25;
            ++nn; if (m.getChannel() == 10) ++nd; if (r.ref.n.size() < 4000) r.ref.n.push_back ({ on, juce::jmax (0.02, off - on), m.getNoteNumber(), m.getFloatVelocity(), 1 });
        }
    }
    if (r.ref.n.empty()) { r.error = "In questo MIDI non ci sono note"; return r; }
    if (r.giro.ok) { r.ref.analyse(); r.ok = true; return r; }
    drum = nd * 2 > nn;
    if (! drum)
    {   // batterie sui pad (36-51), tutte note corte e poche altezze ripetute
        std::set<int> pc; int in3651 = 0, shorty = 0; for (auto& e : r.ref.n) { pc.insert (e.note); in3651 += e.note >= 35 && e.note <= 59; shorty += e.len <= 0.3; }
        drum = in3651 == nn && nn >= 12 && pc.size() <= 10 && pc.count (36) + pc.count (35) > 0 && (pc.count (38) || pc.count (40) || pc.count (39) || pc.count (37)) && shorty > nn * 0.85 && (pc.count (42) || pc.count (44) || pc.count (46));
    }
    double first = 1e9, last = 0; for (auto& e : r.ref.n) { first = juce::jmin (first, e.beat); last = juce::jmax (last, juce::jmax (e.beat + 0.1, e.beat + e.len - 0.12)); }
    const double shift = std::floor ((first + 0.13) / 4.0) * 4.0; for (auto& e : r.ref.n) e.beat = juce::jmax (0.0, e.beat - shift); last -= shift;
    int bars = juce::jmax (1, (int) std::ceil (last / 4.0 - 1e-6)); int b2 = 1, bi = 0; while (b2 < bars && b2 < 16) { b2 *= 2; ++bi; }
    r.ref.len = b2 == bars || bars > 16 ? b2 * 4.0 : bars * 4.0; if (bars > 16) r.ref.n.erase (std::remove_if (r.ref.n.begin(), r.ref.n.end(), [] (const RN& e) { return e.beat >= 64.0; }), r.ref.n.end());
    r.ref.name = f.getFileNameWithoutExtension(); r.ref.kind = drum ? EK_BATTERIA : guessKind (r.ref.n); r.ref.analyse();
    if (! drum) { r.giro = findGiro (r.ref.n, r.ref.len); }
    r.giro.bars = bi; r.ok = true; return r;
}
inline juce::MidiMessage metaMessage (const GiroMeta& g, const juce::String& id, const juce::String& name, int kind, double len)
{
    auto* o = new juce::DynamicObject(); o->setProperty ("v", 1); o->setProperty ("id", id); o->setProperty ("name", name); o->setProperty ("kind", kind); o->setProperty ("len", len); o->setProperty ("giro", g.toVar());
    return juce::MidiMessage::textMetaEvent (1, "JACKPOT:" + juce::JSON::toString (juce::var (o), true));
}
inline std::vector<RN> notesOf (const Part& P) { std::vector<RN> v; for (auto& e : P.ev) if (! e.mute) v.push_back ({ e.beat, e.len, e.note, e.vel, e.layer }); return v; }

// ------------------------------------------------------------------------------------------------ RISPONDERE
enum Who { W_GUITAR, W_BASS, W_PIANO };
struct RelIn { int who = W_PIANO; int rel = R_AUTO; float amt = 0.7f; bool melodic = false; juce::uint32 seed = 1; int key = 0, scale = 0; int lo = 40, hi = 88; bool rado = false; };   // rado: la parte e' scritta con i vuoti, non si riempiono
inline int relAuto (const Ref& r, const RelIn& in)
{
    if (in.rel != R_AUTO) return in.rel;
    if (r.kind == EK_BATTERIA || r.kind == EK_BASSO) return R_INCASTRO;
    if (in.who == W_BASS) return r.kind == EK_MELODIA ? R_RISPONDE : R_INCASTRO;
    return R_RISPONDE;
}
template <class Place>   // Place (Ev&): mette la nota sullo strumento (corda e tasto); false = non si puo' suonare
void relate (Part& P, const Ref& R, const RelIn& in, Place place)
{
    if (R.n.empty() || in.amt < 0.01f || P.ev.empty()) return;
    const double L = P.len(), RL = juce::jmax (1.0, R.len); const float A = juce::jlimit (0.0f, 1.0f, in.amt); const int mode = relAuto (R, in); const auto ss = scaleSet (in.key, in.scale);
    auto slotAt = [&] (double t) { int i = 0; while (i + 1 < (int) P.chordAt.size() && t + 1e-6 >= P.chordAt[(size_t) i + 1]) ++i; return i; };
    auto isTone = [&] (int s, int m) { if (s >= (int) P.chords.size()) return false; for (int t : P.chords[(size_t) s].tones) if (t == ((m % 12) + 12) % 12) return true; return false; };
    auto okN = [&] (int s, int m) { return isTone (s, m) || (ss[(size_t) (((m % 12) + 12) % 12)] && ! (s < (int) P.chords.size() && P.chords[(size_t) s].borrowed)); };
    auto wr = [&] (double t) { return Ref::wrap (t, RL); };
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    // gruppi: le note che la mano suona insieme
    struct Cl { std::vector<int> e; double t = 0; int k = 0; bool change = false, dead = false; };
    std::vector<Cl> cl; std::map<int, int> gm;
    for (int i = 0; i < (int) P.ev.size(); ++i)
    {
        const auto& e = P.ev[(size_t) i]; int c = -1; if (e.grp > 0) { auto it = gm.find (e.grp); if (it != gm.end()) c = it->second; }
        if (c < 0) for (int q = (int) cl.size() - 1; q >= 0 && q > (int) cl.size() - 4; --q) if (std::abs (cl[(size_t) q].t - e.beat) < 0.06 && P.ev[(size_t) cl[(size_t) q].e[0]].layer == e.layer) { c = q; break; }
        if (c < 0) { c = (int) cl.size(); cl.push_back ({}); cl.back().t = e.beat; cl.back().k = (int) std::lround (e.beat * 4.0); }
        cl[(size_t) c].e.push_back (i); if (e.grp > 0) gm[e.grp] = c;
    }
    std::set<int> seen;
    for (auto& c : cl) for (size_t s = 0; s < P.chordAt.size(); ++s) if (c.t >= P.chordAt[s] - 0.56 && c.t < P.chordAt[s] + 0.3 && P.ev[(size_t) c.e[0]].slot == (int) s) { c.change = true; break; }
    auto imp = [] (int k) { return k % 8 == 0 ? 4 : k % 4 == 0 ? 3 : k % 2 == 0 ? 2 : 1; };
    // caso stabile: uguale nelle ripetizioni della parte ascoltata, cosi' anche la risposta si ripete
    auto rnd = [&] (int k, int salt) { Rng r (in.seed * 2654435u + (juce::uint32) (((k % R.steps()) + R.steps()) % R.steps()) * 911u + (juce::uint32) salt * 7919u); return r.f(); };
    std::set<int> occ; for (auto& c : cl) occ.insert (c.k);
    auto shift = [&] (Cl& c, double d) { for (int i : c.e) P.ev[(size_t) i].beat = juce::jlimit (0.0, L - 0.05, P.ev[(size_t) i].beat + d); c.t += d; };
    auto velMul = [&] (Cl& c, float m) { for (int i : c.e) P.ev[(size_t) i].vel = juce::jlimit (0.06f, 1.0f, P.ev[(size_t) i].vel * m); };
    std::vector<Ev> added;
    if (mode == R_INCASTRO)
    {
        float mean = 0; int nz = 0; for (float x : R.acc) if (x > 0.05f) { mean += x; ++nz; } mean = nz ? mean / (float) nz : 0.5f;
        for (auto& c : cl)
        {
            const float a = R.strength (c.k);
            if (c.change) { if (a > 0.05f) velMul (c, 1.0f + 0.12f * A); continue; }
            if (a > 0.05f) { velMul (c, 1.0f + (a - mean) * 0.5f * A); continue; }
            int to = 0; for (int d : { 1, -1 }) if (R.strength (c.k + d) > 0.3f && ! occ.count (c.k + d) && c.k + d > 0 && (c.k + d) * 0.25 < L - 0.1 && slotAt ((c.k + d) * 0.25) == slotAt (c.k * 0.25)) { to = d; break; }
            if (to != 0 && rnd (c.k, 1) < A) { occ.erase (c.k); shift (c, to * 0.25); c.k += to; occ.insert (c.k); }
            else if (in.rado) {}
            else if (imp (c.k) <= 2 && rnd (c.k, 2) < A * 0.7f) { c.dead = true; occ.erase (c.k); }
            else if (imp (c.k) == 3 && rnd (c.k, 2) < A * 0.3f) { c.dead = true; occ.erase (c.k); }
        }
        if (! in.melodic && ! in.rado)
        {   // sugli accenti dell'altro dove tacevo: riprendo l'ultimo gesto
            std::map<int, int> perBar;
            for (int k = 1; k * 0.25 < L - 0.12; ++k)
            {
                const float a = R.strength (k); if (occ.count (k) || a < juce::jmax (0.45f, mean) || perBar[k / 16] >= 3 || rnd (k, 3) > A * 0.85f) continue;
                if (occ.count (k - 1) && occ.count (k + 1)) continue;
                const Cl* src = nullptr; for (auto& c : cl) if (! c.dead && c.k < k && slotAt (c.k * 0.25 + 0.01) == slotAt (k * 0.25 + 0.01) && c.k >= k - 12 && (in.who == W_BASS || P.ev[(size_t) c.e[0]].layer <= 1)) if (src == nullptr || c.k > src->k || (c.k == src->k && c.e.size() > src->e.size())) src = &c;
                if (src == nullptr) continue;
                const double d = k * 0.25 - src->k * 0.25; const int g = 100000 + k; int cnt = 0; const int skip = in.who == W_BASS ? 0 : juce::jmax (0, (int) src->e.size() - 3);
                std::vector<int> es = src->e; std::sort (es.begin(), es.end(), [&] (int x, int y) { return P.ev[(size_t) x].note < P.ev[(size_t) y].note; });
                for (int i : es) { if (cnt++ < skip) continue; Ev e = P.ev[(size_t) i]; if (e.mute) continue; e.beat += d; e.len = in.who == W_BASS ? 0.4 : juce::jmin (e.len, 0.45); e.vel = juce::jlimit (0.1f, 1.0f, e.vel * (0.72f + 0.25f * a)); e.grp = g; e.art = 0; e.slot = slotAt (k * 0.25 + 0.01); if (e.beat < L - 0.1) added.push_back (e); }
                occ.insert (k); ++perBar[k / 16];
            }
        }
    }
    else
    {
        // quanto suona l'altro in ogni battito, e dove tace
        const int B = (int) std::ceil (RL); std::vector<int> act ((size_t) B, 0); double mean = 0; for (int b = 0; b < B; ++b) { act[(size_t) b] = R.onsets (b, b + 1); mean += act[(size_t) b]; } mean /= B;
        for (auto& c : cl)
        {
            if (c.change) { if (mode == R_SOSTIENE) velMul (c, 1.0f - 0.08f * A); continue; }
            const int a = act[(size_t) ((int) wr (c.t) % B)]; const bool busy = a >= 2 && a >= mean - 0.1;
            const float p = mode == R_SOSTIENE ? (imp (c.k) >= 4 ? 0.35f : 0.95f) : busy ? (imp (c.k) <= 2 ? 0.95f : 0.7f) : 0.0f;
            if (rnd (c.k, 4) < p * A) c.dead = true; else if (busy) velMul (c, 1.0f - 0.18f * A);
        }
        if (mode == R_SOSTIENE)
            for (size_t i = 0; i < cl.size(); ++i) if (! cl[i].dead) { double next = L; for (size_t j = 0; j < cl.size(); ++j) if (! cl[j].dead && cl[j].t > cl[i].t + 0.1) next = juce::jmin (next, cl[j].t); for (int q : cl[i].e) { auto& e = P.ev[(size_t) q]; if (e.mute) continue; const int s = e.slot; const double end = s + 1 < (int) P.chordAt.size() ? P.chordAt[(size_t) s + 1] : L; e.len = juce::jmax (e.len, (juce::jmin (next, end) - e.beat - 0.03) * (0.5 + 0.5 * A)); } }
        if (mode == R_RISPONDE && ! R.top.empty() && ! in.rado)
        {   // nei vuoti riprendo le ultime note che ha cantato, nel mio registro e sul mio accordo
            for (double base = 0; base < L - 0.5; base += RL)
                for (size_t i = 0; i < R.top.size(); ++i)
                {
                    const auto& a = R.top[i]; const double nx = i + 1 < R.top.size() ? R.top[i + 1].beat : RL + R.top[0].beat; const double gap = nx - a.beat; if (gap < 1.7) continue;
                    // motivo: fino a 4 note prima del vuoto, entro due battiti
                    size_t s = i; while (s > 0 && i - s < 3 && a.beat - R.top[s - 1].beat <= 2.05) --s; const int cnt = (int) (i - s) + 1; if (cnt < 2) continue;
                    if (rnd ((int) std::lround (a.beat * 4), 5) > A) continue;
                    const double t0m = std::round (R.top[s].beat * 4.0) / 4.0; double start = base + std::ceil ((a.beat + 0.7) * 2.0) / 2.0; const double room = base + nx - 0.2 - start; if (room < 0.45 || start >= L - 0.2) continue;
                    double av = 0; for (size_t q = s; q <= i; ++q) av += R.top[q].note; av /= cnt; const double centre = 0.5 * (in.lo + in.hi) + (in.who == W_BASS ? -2 : 2);
                    std::vector<Ev> ans; int prev = -1;
                    for (size_t q = s; q <= i; ++q)
                    {
                        const double rel = std::round (R.top[q].beat * 4.0) / 4.0 - t0m; if (rel > room) break; const double t = start + rel; if (t >= L - 0.15) break;
                        const int sl = slotAt (t + 0.01); int want = (int) std::lround (centre + (R.top[q].note - av) * (in.who == W_BASS ? 0.8 : 1.0)), best = -1, bc = 999; const bool last = q == i;
                        for (int m = juce::jmax (in.lo, want - 7); m <= juce::jmin (in.hi, want + 7); ++m) { if (! okN (sl, m)) continue; const bool ct = isTone (sl, m); if ((last || in.who == W_BASS) && ! ct) continue; const int cst = std::abs (m - want) * 2 + (ct ? 0 : 2) + (m == prev && R.top[q].note != R.top[q > s ? q - 1 : q].note ? 5 : 0); if (cst < bc) { bc = cst; best = m; } }
                        if (best < 0) continue; const double nd = q < i ? std::round (R.top[q + 1].beat * 4.0) / 4.0 - t0m - rel : juce::jmin (1.5, room - rel);
                        Ev e; e.beat = t; e.len = juce::jmax (0.15, nd * 0.92); e.note = best; e.vel = juce::jlimit (0.2f, 0.95f, R.top[q].vel * (0.82f + (last ? -0.05f : 0.03f * (float) (q - s)))); e.slot = sl; e.layer = in.who == W_BASS ? 0 : in.melodic && in.who == W_PIANO ? 2 : 1; e.grp = 0; prev = best; ans.push_back (e);
                    }
                    if (ans.size() < 2) continue;
                    const double e0 = ans.front().beat - 0.1, e1 = ans.back().beat + 0.35;
                    for (auto& c : cl) if (! c.change && c.t > e0 && c.t < e1 && (in.who == W_BASS || P.ev[(size_t) c.e[0]].layer >= 1 || in.who == W_GUITAR)) c.dead = true;
                    bool hit = false; if (in.who == W_BASS) for (auto& c : cl) if (c.change && ! c.dead) for (auto& e : ans) hit |= std::abs (c.t - e.beat) < 0.2;
                    if (hit) ans.erase (std::remove_if (ans.begin(), ans.end(), [&] (const Ev& e) { for (auto& c : cl) if (c.change && std::abs (c.t - e.beat) < 0.2) return true; return false; }), ans.end());
                    for (auto& e : ans) added.push_back (e);
                }
        }
    }
    if (added.empty()) { bool any = false; for (auto& c : cl) any |= ! c.dead; if (! any) for (auto& c : cl) c.dead = false; }   // chi suona gia' poco non sparisce
    std::vector<bool> dead (P.ev.size(), false); for (auto& c : cl) if (c.dead) for (int i : c.e) dead[(size_t) i] = true;
    // registro: il basso lo tiene uno solo; niente note sopra la melodia dell'altro; niente semitoni contro
    if (R.kind != EK_BATTERIA)
        for (auto& c : cl)
        {
            if (c.dead) continue; int alive = 0; for (int i : c.e) alive += ! dead[(size_t) i];
            for (int i : c.e)
            {
                auto& e = P.ev[(size_t) i]; if (dead[(size_t) i]) continue;
                if (in.who != W_BASS && R.kind == EK_BASSO && e.note < 48 && A > 0.25f) { if (alive > 1) { dead[(size_t) i] = true; --alive; continue; } if (in.who == W_PIANO) e.note += 12; }
                if (in.who == W_BASS) continue;
                const double t = wr (e.beat);
                for (auto& r : R.n)
                {
                    if (r.beat > t + juce::jmin (0.5, e.len) || r.beat + r.len < t + 0.12) continue; const int d = std::abs (r.note - e.note);
                    const bool topR = R.kind == EK_MELODIA || r.layer == 2;
                    if ((d == 1 || (d == 2 && topR && e.layer < 2 && ! in.melodic) || (topR && ! in.melodic && e.layer < 2 && e.note > r.note + 1 && r.note > 62)) && alive > 1 && A > 0.2f) { dead[(size_t) i] = true; --alive; break; }
                }
            }
        }
    std::vector<Ev> out; for (size_t i = 0; i < P.ev.size(); ++i) if (! dead[i]) out.push_back (P.ev[i]);
    for (auto& e : added) if (place (e)) out.push_back (e);
    // stesso groove e stessa curva di dinamica
    float em = 0; int en = 0; for (float x : R.energy) if (x > 0) { em += x; ++en; } em = en ? em / (float) en : 0;
    std::map<int, double> go;
    for (auto& e : out)
    {
        const int k = ((int) std::lround (e.beat * 4.0)) % 16; double d = R.off[(size_t) k] * A * 0.9; if (e.grp > 0) { auto it = go.find (e.grp); if (it != go.end()) d = it->second; else go[e.grp] = d; }
        e.beat = juce::jlimit (0.0, L - 0.05, e.beat + d); const float x = R.energy[(size_t) (wr (e.beat) / 4.0) % R.energy.size()]; if (x > 0 && ! e.mute) e.vel = juce::jlimit (0.06f, 1.0f, e.vel * (1.0f + juce::jlimit (-0.2f, 0.2f, x - em) * A));
        e.len = juce::jmin (e.len, L - e.beat - 0.003);
    }
    out.erase (std::remove_if (out.begin(), out.end(), [] (const Ev& e) { return e.len < 0.015; }), out.end());
    std::stable_sort (out.begin(), out.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; }); P.ev = std::move (out);
}
}
