#pragma once
// FLUX: ascolta un file trascinato (MIDI o audio) e capisce cosa c'e' dentro: tipo di parte, tempo, tonalita',
// accordi battuta per battuta, groove della batteria. Poi Flux puo' costruire il resto intorno.
// Affidabile: MIDI (melodia, accordi, batteria), loop di batteria puliti. A meta': loop melodici audio
// (tonalita', tempo e giro si, le singole note no).
#include "FluxEngine.h"
#include "SampleScan.h"
#include <set>
#include <complex>

namespace flux
{
// FFT semplice (radix 2): restituisce il modulo nelle prime n/2 posizioni di d (d lungo 2n come in juce::dsp)
struct MagFFT
{
    int n; std::vector<std::complex<float>> a, tw; std::vector<int> rev;
    explicit MagFFT (int order) : n (1 << order), a ((size_t) n), tw ((size_t) n / 2), rev ((size_t) n)
    {
        for (int i = 0; i < n / 2; ++i) tw[(size_t) i] = std::polar (1.0f, -juce::MathConstants<float>::twoPi * i / n);
        for (int i = 0, j = 0; i < n; ++i) { rev[(size_t) i] = j; int bit = n >> 1; while (j & bit) { j ^= bit; bit >>= 1; } j |= bit; }
    }
    void performFrequencyOnlyForwardTransform (float* d)
    {
        for (int i = 0; i < n; ++i) a[(size_t) rev[(size_t) i]] = { d[i], 0.0f };
        for (int len = 2; len <= n; len <<= 1)
            for (int i = 0; i < n; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const auto w = tw[(size_t) (k * (n / len))]; const auto u = a[(size_t) (i + k)], v = a[(size_t) (i + k + len / 2)] * w;
                    a[(size_t) (i + k)] = u + v; a[(size_t) (i + k + len / 2)] = u - v;
                }
        for (int i = 0; i < n; ++i) d[i] = std::abs (a[(size_t) i]);
    }
};
enum AnKind { AK_MEL = 0, AK_CHORDS, AK_DRUMS, AK_FULL, AK_AUDIO_MEL, AK_AUDIO_DRUMS };
inline const char* anKindName (int k) { static const char* n[] = { "MELODIA (MIDI)", "ACCORDI (MIDI)", "BATTERIA (MIDI)", "BRANO MIDI (piu' parti)", "LOOP MELODICO (audio)", "LOOP DI BATTERIA (audio)" }; return n[juce::jlimit (0, 5, k)]; }
inline const char* noteNameOf (int pc) { static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return n[((pc % 12) + 12) % 12]; }
inline const char* noteNameIt (int pc) { static const char* n[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" }; return n[((pc % 12) + 12) % 12]; }
inline juce::String keyNameIt (int key, bool minor) { return juce::String (noteNameIt (key)) + (minor ? " minore" : " maggiore"); }
inline juce::String chordName (int key, const jpg::Chd& c) { return juce::String (noteNameOf (key + c.root)) + jpg::qualName (c.q); }

struct Analysis
{
    bool ok = false; juce::String err, name; bool audio = false; int kind = AK_MEL;
    double bpm = 0; bool bpmSure = false; float loopBeats = 0;                 // lunghezza del loop in battiti
    int key = 9; bool minor = true; float keyConf = 0; int key2 = 0; bool minor2 = false;
    std::vector<jpg::Chd> chords;                                               // uno per battuta, relativi alla tonalita'
    std::vector<std::vector<jpg::Chd>> alts;                                    // alternative per battuta
    int giroMatch = -1;
    std::array<std::vector<Note>, NL> lane; std::array<bool, NL> has {};       // parti da tenere (8 battute)
    int groove = -1; float grooveScore = 0; std::vector<std::pair<int, float>> grooveAlts;
    int outScale = 0, lo = 127, hi = 0; float perBar = 0;
    juce::StringArray advice;
    juce::File file; juce::String slices[NL];                                    // audio: fette dei colpi da usare come suoni
};

// ---------------------------------------------------------------------------------------------------- tonalita' (Krumhansl-Kessler)
inline void findKey (const float pc[12], int& key, bool& minor, float& conf, int& key2, bool& minor2)
{
    static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float mnr[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    auto corr = [&pc] (const float* p, int k)
    {
        float mx = 0, mp = 0; for (int i = 0; i < 12; ++i) { mx += pc[i]; mp += p[i]; } mx /= 12; mp /= 12;
        float n = 0, dx = 0, dp = 0; for (int i = 0; i < 12; ++i) { const float a = pc[(i + k) % 12] - mx, b = p[i] - mp; n += a * b; dx += a * a; dp += b * b; }
        return n / std::sqrt (juce::jmax (1e-9f, dx * dp));
    };
    float best = -2, second = -2; key = 0; minor = false; key2 = 0; minor2 = false;
    for (int m = 0; m < 2; ++m) for (int k = 0; k < 12; ++k)
    {
        const float c = corr (m ? mnr : maj, k);
        if (c > best) { second = best; key2 = key; minor2 = minor; best = c; key = k; minor = m == 1; }
        else if (c > second) { second = c; key2 = k; minor2 = m == 1; }
    }
    conf = juce::jlimit (0.0f, 1.0f, (best - second) * 4.0f + juce::jmax (0.0f, best - 0.5f));
}
inline void keyCorr (const float pc[12], float out[24])   // 0..11 maggiori, 12..23 minori
{
    static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float mnr[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    for (int m = 0; m < 2; ++m) for (int k = 0; k < 12; ++k)
    {
        const float* p = m ? mnr : maj; float mx = 0, mp = 0; for (int i = 0; i < 12; ++i) { mx += pc[i]; mp += p[i]; } mx /= 12; mp /= 12;
        float n = 0, dx = 0, dp = 0; for (int i = 0; i < 12; ++i) { const float a = pc[(i + k) % 12] - mx, b = p[i] - mp; n += a * b; dx += a * a; dp += b * b; }
        out[m * 12 + k] = n / std::sqrt (juce::jmax (1e-9f, dx * dp));
    }
}
inline bool inScaleKey (int key, bool minor, int n) { static const int mn[7] = { 0, 2, 3, 5, 7, 8, 10 }, mj[7] = { 0, 2, 4, 5, 7, 9, 11 }; const int pc = ((n - key) % 12 + 12) % 12; for (int x : minor ? mn : mj) if (x == pc) return true; return false; }

// ---------------------------------------------------------------------------------------------------- accordi
// w: peso di ogni classe di altezza nella battuta, bass: peso della nota piu' bassa. Restituisce i candidati in ordine.
inline std::vector<std::pair<jpg::Chd, float>> chordCandidates (const float w[12], const float bass[12], int key, bool minor, bool diatOnly = false)
{
    using namespace jpg::qnames;
    static const int Qs[] = { Qm, QM, Qm7, QM7, Q7, Qdim, Qs4 };
    float tot = 0; for (int i = 0; i < 12; ++i) tot += w[i]; tot = juce::jmax (1e-6f, tot);
    float btot = 0; for (int i = 0; i < 12; ++i) btot += bass[i];
    std::vector<std::pair<jpg::Chd, float>> out;
    for (int r = 0; r < 12; ++r) for (int q : Qs)
    {
        const auto& iv = jpg::qualIv (q); float in = 0; bool diat = true;
        for (int x : iv) { const int pc = (r + x) % 12; in += w[pc]; if (key >= 0) diat &= inScaleKey (key, minor, pc); }
        const bool dominantV = key >= 0 && minor && (r - key + 12) % 12 == 7 && (q == QM || q == Q7);   // V maggiore in minore
        if (diatOnly && key >= 0 && ! diat && ! dominantV) continue;
        if (key < 0) diat = false;
        float s = (in - 0.45f * (tot - in)) / tot;
        if (iv.size() > 3) { const float sev = w[(r + iv[3]) % 12]; if (sev < 0.12f * tot) s -= 0.08f; }     // settima solo se c'e' davvero
        if (q == Qs4 || q == Qdim) s -= 0.05f;
        if (diat) s += 0.06f;
        if (btot > 0) s += 0.25f * bass[r] / btot;                                    // il basso sulla fondamentale
        if (w[r] < 0.05f * tot) s -= 0.15f;                                             // la fondamentale deve esserci
        out.push_back ({ { ((r - juce::jmax (0, key)) % 12 + 12) % 12, q }, s });
    }
    std::sort (out.begin(), out.end(), [] (const auto& a, const auto& b) { return a.second > b.second; });
    return out;
}
// giro della banca uguale (stessi gradi e stesso tipo maggiore/minore, anche ruotato)
inline int matchGiro (const std::vector<jpg::Chd>& ch, bool minor)
{
    if (ch.empty()) return -1;
    auto isMin = [] (int q) { const auto& iv = jpg::qualIv (q); return std::find (iv.begin(), iv.end(), 3) != iv.end(); };
    std::vector<jpg::Chd> c = ch; if (c.size() == 8) { bool rep = true; for (int i = 0; i < 4; ++i) rep &= c[(size_t) i].root == c[(size_t) i + 4].root; if (rep) c.resize (4); }
    const auto& B = jpg::progBank();
    for (int i = 0; i < (int) B.size(); ++i)
    {
        if (B[(size_t) i].minor != minor || B[(size_t) i].ch.size() != c.size()) continue;
        for (size_t rot = 0; rot < 1; ++rot)
        {
            bool ok = true;
            for (size_t k = 0; k < c.size() && ok; ++k) { const auto& a = c[k]; const auto& b = B[(size_t) i].ch[(k + rot) % c.size()]; ok = a.root == b.root && isMin (a.q) == isMin (b.q); }
            if (ok) return i;
        }
    }
    return -1;
}

// ---------------------------------------------------------------------------------------------------- groove della batteria
inline void matchGroove (Analysis& A)
{
    const auto& D = jpg::dstyles(); A.grooveAlts.clear();
    auto rowOf = [] (const std::vector<Note>& v, int bar, bool* out) { for (int s = 0; s < 16; ++s) out[s] = false; for (auto& n : v) { if ((int) (n.t / 4) != bar) continue; const int s = (int) std::lround (std::fmod (n.t, 4.0f) * 4) % 16; out[s] = true; } };
    auto jac = [] (const bool* a, const char* row) { int i = 0, u = 0; for (int s = 0; s < 16; ++s) { const bool b = jpg::rowAt (row, s) != '.'; i += a[s] && b; u += a[s] || b; } return u ? (float) i / u : 1.0f; };
    int hats = 0; for (auto& n : A.lane[HATS]) hats += n.t < 16; const float hd = hats / 4.0f;   // hi-hat per battuta
    for (int g = 0; g < (int) D.size(); ++g)
    {
        float sk = 0, sb = 0; int nb = 0;
        for (int b = 0; b < 4; ++b)
        {
            bool k[16], s[16]; rowOf (A.lane[KICK], b, k); rowOf (A.lane[SNARE], b, s);
            float bk = 0, bs = 0; for (auto* r : D[(size_t) g].kick) bk = juce::jmax (bk, jac (k, r)); for (auto* r : D[(size_t) g].back) bs = juce::jmax (bs, jac (s, r));
            sk += bk; sb += bs; ++nb;
        }
        const int hm = D[(size_t) g].hatMode; const float expect = hm == 2 ? 11.0f : hm == 1 ? 9.0f : 8.0f;
        const float hs = 1.0f - juce::jmin (1.0f, std::abs (hd - expect) / 10.0f);
        const float score = 0.5f * sk / nb + 0.38f * sb / nb + 0.12f * hs;
        A.grooveAlts.push_back ({ g, score });
    }
    std::sort (A.grooveAlts.begin(), A.grooveAlts.end(), [] (const auto& a, const auto& b) { return a.second > b.second; });
    if (A.grooveAlts.size() > 5) A.grooveAlts.resize (5);
    if (! A.grooveAlts.empty()) { A.groove = A.grooveAlts[0].first; A.grooveScore = A.grooveAlts[0].second; }
}
inline int drumLaneOf (int note) { if (note == 35 || note == 36) return KICK; if (note == 38 || note == 40 || note == 39) return SNARE; if (note == 42 || note == 44) return HATS; return PERC; }
inline int drumNoteOf (int lane, int note) { if (lane == KICK) return 36; if (lane == SNARE) return note == 39 ? 39 : 38; if (lane == HATS) return 42; return note == 46 ? 46 : note == 37 ? 37 : 75; }

// ---------------------------------------------------------------------------------------------------- armonia da note (MIDI)
// tonalita' decisa insieme: profilo delle note + accordi che ci stanno + accordo di tonica all'inizio o alla fine + prima/ultima nota
inline void decideKey (Analysis& A, const float pc[12], const std::vector<jpg::Chd>& absCh, int firstPc, int lastPc)
{
    float kc[24]; keyCorr (pc, kc);
    auto isMin = [] (int q) { const auto& iv = jpg::qualIv (q); return std::find (iv.begin(), iv.end(), 3) != iv.end(); };
    float best = -9, second = -9; int bk = 0, sk = 0;
    for (int i = 0; i < 24; ++i)
    {
        const int k = i % 12; const bool mn = i >= 12; float s = kc[i];
        if (! absCh.empty())
        {
            int diat = 0; for (auto& c : absCh) { bool d = true; for (int x : jpg::qualIv (c.q)) d &= inScaleKey (k, mn, c.root + x); const bool V = mn && (c.root - k + 12) % 12 == 7 && ! isMin (c.q); diat += d || V; }
            s += 0.8f * diat / (float) absCh.size();
            auto tonic = [&] (const jpg::Chd& c) { return c.root % 12 == k && isMin (c.q) == mn && c.q != jpg::qnames::Qs4 && c.q != jpg::qnames::Qs2 && c.q != jpg::qnames::Qdim; };
            if (tonic (absCh.front())) s += 0.4f; if (tonic (absCh.back())) s += 0.25f;
            int tc = 0; for (auto& c : absCh) tc += tonic (c); s += 0.15f * tc / (float) absCh.size();
        }
        if (lastPc == k) s += 0.12f; if (firstPc == k) s += 0.06f;
        if (s > best) { second = best; sk = bk; best = s; bk = i; } else if (s > second) { second = s; sk = i; }
    }
    A.key = bk % 12; A.minor = bk >= 12; A.key2 = sk % 12; A.minor2 = sk >= 12;
    A.keyConf = juce::jlimit (0.0f, 1.0f, (best - second) * 3.0f + 0.3f);
}
// melodia sola: cerca nella banca il giro (e la tonalita') in cui la melodia sta meglio, battuta per battuta
inline bool harmonizeMelody (Analysis& A, const std::vector<Note>& mel)
{
    if (mel.empty()) return false;
    float pc[12] {}; for (auto& n : mel) pc[n.note % 12] += n.len; float kc[24]; keyCorr (pc, kc);
    const auto& B = jpg::progBank(); float best = -1e9f; int bk = 0, bg = -1; bool bm = false;
    float keyBest[24]; for (auto& x : keyBest) x = -1e9f;
    for (int i = 0; i < 24; ++i)
    {
        const int k = i % 12; const bool mn = i >= 12;
        for (int g = 0; g < (int) B.size(); ++g)
        {
            if (B[(size_t) g].minor != mn) continue; const auto& ch = B[(size_t) g].ch;
            float s = 0, tot = 0;
            for (auto& n : mel)
            {
                const int bar = (int) (n.t / 4); const auto& c = ch[(size_t) ((ch.size() == 2 ? bar / 2 : bar) % (int) ch.size())];
                const float ph = std::fmod (n.t, 4.0f); const float w = n.len * (ph < 0.01f ? 3.0f : std::fmod (ph, 1.0f) < 0.01f ? 2.0f : 1.0f);
                bool ct = false; for (int x : jpg::qualIv (c.q)) ct |= (k + c.root + x) % 12 == n.note % 12;
                s += w * (ct ? 1.0f : inScaleKey (k, mn, n.note) ? 0.1f : -1.0f); tot += w;
            }
            s = s / juce::jmax (1e-6f, tot) + 0.6f * kc[i];
            keyBest[i] = juce::jmax (keyBest[i], s);
            if (s > best) { best = s; bk = k; bm = mn; bg = g; }
        }
    }
    if (bg < 0) return false;
    float second = -1e9f; for (int i = 0; i < 24; ++i) if (i != bk + (bm ? 12 : 0)) second = juce::jmax (second, keyBest[i]);
    A.key = bk; A.minor = bm; A.giroMatch = bg; A.keyConf = juce::jlimit (0.0f, 1.0f, (best - second) * 3.0f + 0.25f);
    // la seconda ipotesi: la relativa
    A.key2 = bm ? (bk + 3) % 12 : (bk + 9) % 12; A.minor2 = ! bm;
    const auto& ch = B[(size_t) bg].ch; const int bars = juce::jlimit (1, 8, (int) std::ceil (A.loopBeats / 4 - 0.01f));
    A.chords.clear(); A.alts.clear();
    for (int b = 0; b < bars; ++b) { A.chords.push_back (ch[(size_t) ((ch.size() == 2 ? b / 2 : b) % (int) ch.size())]); A.alts.push_back ({}); }
    return true;
}
inline void harmonyFromNotes (Analysis& A, const std::vector<Note>& all, float lenBeats, bool melodic)
{
    if (melodic) { A.loopBeats = lenBeats; if (harmonizeMelody (A, all)) return; }
    const int bars = juce::jlimit (1, 8, (int) std::ceil (lenBeats / 4 - 0.01f));
    // peso: durata e posizione nella battuta (sull'uno conta di piu')
    auto wOf = [] (const Note& n, float s, float e) { const float ph = std::fmod (n.t, 4.0f); const float m = ph < 0.01f ? 3.0f : std::fmod (ph, 1.0f) < 0.01f ? 2.0f : std::fmod (ph, 0.5f) < 0.01f ? 1.2f : 0.8f; return (e - s) * m; };
    std::vector<std::array<float, 12>> W ((size_t) bars), Bs ((size_t) bars); float pc[12] {};
    for (int b = 0; b < bars; ++b)
    {
        W[(size_t) b].fill (0); Bs[(size_t) b].fill (0); int lowest = 128;
        for (auto& n : all) { const float s = juce::jmax (n.t, b * 4.0f), e = juce::jmin (n.t + (melodic ? juce::jmax (n.len, 0.5f) : n.len), b * 4.0f + 4); if (e > s) { W[(size_t) b][(size_t) (n.note % 12)] += wOf (n, s, e); if (n.note < lowest) lowest = n.note; } }
        if (lowest < 128 && ! melodic) Bs[(size_t) b][(size_t) (lowest % 12)] = 1.0f;
    }
    for (auto& n : all) pc[n.note % 12] += n.len * (0.5f + n.vel / 254.0f);
    // primo passo: accordi senza tonalita', per decidere la tonalita'
    std::vector<jpg::Chd> absCh;
    for (int b = 0; b < bars; ++b) { auto c = chordCandidates (W[(size_t) b].data(), Bs[(size_t) b].data(), -1, false); absCh.push_back (c[0].first); }
    const Note* fn = nullptr; const Note* ln = nullptr; for (auto& n : all) { if (fn == nullptr || n.t < fn->t) fn = &n; if (ln == nullptr || n.t > ln->t) ln = &n; }
    decideKey (A, pc, melodic ? std::vector<jpg::Chd>() : absCh, fn ? fn->note % 12 : -1, ln ? ln->note % 12 : -1);
    // secondo passo: accordi nella tonalita' (dalla sola melodia: solo accordi della scala)
    A.chords.clear(); A.alts.clear();
    for (int b = 0; b < bars; ++b)
    {
        float tot = 0; for (float x : W[(size_t) b]) tot += x;
        if (tot <= 0 && ! A.chords.empty()) { A.chords.push_back (A.chords.back()); A.alts.push_back (A.alts.back()); continue; }
        auto c = chordCandidates (W[(size_t) b].data(), Bs[(size_t) b].data(), A.key, A.minor, melodic);
        if (c.empty()) c = chordCandidates (W[(size_t) b].data(), Bs[(size_t) b].data(), A.key, A.minor, false);
        A.chords.push_back (c[0].first); std::vector<jpg::Chd> al; for (size_t i = 1; i < 4 && i < c.size(); ++i) al.push_back (c[i].first); A.alts.push_back (al);
    }
    A.giroMatch = matchGiro (A.chords, A.minor);
}

// ---------------------------------------------------------------------------------------------------- MIDI
inline Analysis analyseMidi (const juce::File& f)
{
    Analysis A; A.file = f; A.name = f.getFileNameWithoutExtension();
    juce::MidiFile mf; { juce::FileInputStream is (f); if (! is.openedOk() || ! mf.readFrom (is)) { A.err = "file MIDI non leggibile"; return A; } }
    const double tpq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 960;
    // tempo
    { juce::MidiMessageSequence tempos; mf.findAllTempoEvents (tempos); if (tempos.getNumEvents() > 0) { A.bpm = 60.0 / tempos.getEventPointer (0)->message.getTempoSecondsPerQuarterNote(); A.bpmSure = true; } }
    std::vector<Note> mel, drum;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*mf.getTrack (t)); seq.updateMatchedPairs();
        std::vector<Note> tn; int ch10 = 0; juce::String tname;
        for (int i = 0; i < seq.getNumEvents(); ++i)
        {
            auto* ev = seq.getEventPointer (i); const auto& m = ev->message;
            if (m.isTrackNameEvent()) tname = m.getTextFromTextMetaEvent();
            if (! m.isNoteOn()) continue;
            const double t0 = m.getTimeStamp() / tpq; double t1 = t0 + 0.25; if (ev->noteOffObject != nullptr) t1 = ev->noteOffObject->message.getTimeStamp() / tpq;
            tn.push_back ({ (float) t0, (float) juce::jmax (0.03, t1 - t0), m.getNoteNumber(), m.getVelocity() }); ch10 += m.getChannel() == 10;
        }
        if (tn.empty()) continue;
        // batteria: canale 10, nome della traccia, oppure note tipiche della batteria con poche altezze diverse
        std::set<int> pitches; int gm = 0; for (auto& n : tn) { pitches.insert (n.note); gm += (n.note >= 35 && n.note <= 59); }
        const bool isDrum = ch10 > (int) tn.size() / 2 || tname.containsIgnoreCase ("drum") || tname.containsIgnoreCase ("batter") || tname.containsIgnoreCase ("kick") || tname.containsIgnoreCase ("cassa")
                            || tname.containsIgnoreCase ("hat") || tname.containsIgnoreCase ("snare") || tname.containsIgnoreCase ("rullante") || tname.containsIgnoreCase ("clap") || tname.containsIgnoreCase ("perc") || (gm > (int) tn.size() * 0.9 && (int) pitches.size() <= 8 && pitches.count (36) + pitches.count (35) + pitches.count (42) + pitches.count (38) >= 2);
        (isDrum ? drum : mel).insert ((isDrum ? drum : mel).end(), tn.begin(), tn.end());
    }
    if (mel.empty() && drum.empty()) { A.err = "nessuna nota nel file"; return A; }
    // lunghezza del loop: battute intere (1, 2, 4, 8)
    float end = 0; for (auto* v : { &mel, &drum }) for (auto& n : *v) end = juce::jmax (end, n.t + juce::jmin (n.len, 4.0f));
    float first = 1e9f; for (auto* v : { &mel, &drum }) for (auto& n : *v) first = juce::jmin (first, n.t);
    const float startBar = std::floor (first / 4) * 4;   // se il file parte dopo qualche battuta vuota
    for (auto* v : { &mel, &drum }) for (auto& n : *v) n.t -= startBar;
    end -= startBar;
    int bars = (int) std::ceil (end / 4 - 0.05f); bars = bars <= 1 ? 1 : bars <= 2 ? 2 : bars <= 4 ? 4 : 8;
    A.loopBeats = bars * 4.0f;
    for (auto* v : { &mel, &drum }) v->erase (std::remove_if (v->begin(), v->end(), [] (const Note& n) { return n.t >= 32.0f; }), v->end());
    // melodia o accordi: quante note insieme in media
    if (! mel.empty())
    {
        int poly = 0, on = 0; for (size_t i = 0; i < mel.size(); ++i) { int c = 0; for (auto& o : mel) c += std::abs (o.t - mel[i].t) < 0.06f; poly += c; ++on; }
        const float avg = (float) poly / juce::jmax (1, on);
        harmonyFromNotes (A, mel, A.loopBeats, avg <= 1.6f);
        int lo = 127, hi = 0, out = 0; for (auto& n : mel) { lo = juce::jmin (lo, n.note); hi = juce::jmax (hi, n.note); out += ! inScaleKey (A.key, A.minor, n.note); }
        A.lo = lo; A.hi = hi; A.outScale = out; A.perBar = (float) mel.size() / bars / (avg > 1.6f ? avg : 1.0f);
        const int L = avg > 1.6f ? CHORDS : (hi < 52 ? BASS : MEL);
        A.lane[(size_t) L] = loopTo32 (mel, A.loopBeats); A.has[(size_t) L] = true;
        A.kind = avg > 1.6f ? AK_CHORDS : AK_MEL;
    }
    if (! drum.empty())
    {
        for (auto& n : drum) { const int l = drumLaneOf (n.note); A.lane[(size_t) l].push_back ({ n.t, juce::jmin (n.len, 0.5f), drumNoteOf (l, n.note), n.vel }); A.has[(size_t) l] = true; }
        for (int l = KICK; l <= PERC; ++l) { A.lane[(size_t) l] = loopTo32 (A.lane[(size_t) l], A.loopBeats); A.has[(size_t) l] = true; }
        matchGroove (A);
        A.kind = mel.empty() ? AK_DRUMS : AK_FULL;
    }
    A.ok = true; return A;
}

// ---------------------------------------------------------------------------------------------------- audio
inline Analysis analyseAudio (const juce::File& f, const juce::File& sliceDir)
{
    Analysis A; A.file = f; A.name = f.getFileNameWithoutExtension(); A.audio = true;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f)); if (rd == nullptr) { A.err = "file audio non leggibile"; return A; }
    const double sr = rd->sampleRate; const int N = (int) juce::jmin<juce::int64> (rd->lengthInSamples, (juce::int64) (sr * 60));
    if (N < sr * 0.5) { A.err = "file troppo corto"; return A; }
    juce::AudioBuffer<float> buf ((int) rd->numChannels, N); rd->read (&buf, 0, N, 0, true, true);
    std::vector<float> x ((size_t) N, 0.0f); for (int c = 0; c < buf.getNumChannels(); ++c) for (int i = 0; i < N; ++i) x[(size_t) i] += buf.getSample (c, i) / buf.getNumChannels();
    // ---- inizio del suono (salta il silenzio iniziale)
    // il loop parte dall'inizio della battuta: si salta solo un silenzio quasi totale (file con spazio davanti)
    int s0 = 0; { float pk = 0; for (float v : x) pk = juce::jmax (pk, std::abs (v)); while (s0 < N - 1 && std::abs (x[(size_t) s0]) < pk * 0.001f) ++s0; s0 = juce::jmax (0, s0 - (int) (sr * 0.002)); if (s0 < (int) (sr * 0.05)) s0 = 0; }
    // ---- envelope degli attacchi (flusso spettrale)
    const int order = 10, nfft = 1 << order, hop = 256; MagFFT fft (order); std::vector<float> win ((size_t) nfft), prev ((size_t) nfft / 2, 0.0f), fb ((size_t) nfft * 2);
    for (int i = 0; i < nfft; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / nfft);
    std::vector<float> flux; for (int p = s0; p + nfft < N; p += hop)
    {
        std::fill (fb.begin(), fb.end(), 0.0f); for (int i = 0; i < nfft; ++i) fb[(size_t) i] = x[(size_t) (p + i)] * win[(size_t) i];
        fft.performFrequencyOnlyForwardTransform (fb.data());
        float fl = 0; for (int k = 1; k < nfft / 2; ++k) { const float m = std::log1p (fb[(size_t) k] * 10); fl += juce::jmax (0.0f, m - prev[(size_t) k]); prev[(size_t) k] = m; }
        flux.push_back (fl);
    }
    if (! flux.empty()) flux[0] = 0;   // il primo frame parte dal silenzio: non e' un attacco vero
    { // tetto robusto: niente singolo picco enorme che alza la soglia di tutti
      std::vector<float> srt = flux; std::sort (srt.begin(), srt.end()); const float p99 = srt.empty() ? 1.0f : srt[(size_t) (srt.size() * 0.99)];
      for (auto& v : flux) v = juce::jmin (v, p99 * 1.5f); }
    const double fps = sr / hop;
    // ---- tempo: BPM nel nome, altrimenti autocorrelazione degli attacchi, poi aggiustato perche' il loop sia di battute intere
    double bpm = 0;
    { auto toks = juce::StringArray::fromTokens (A.name.toLowerCase().replace ("bpm", " bpm "), " _-.()[]", "");
      for (int i = 0; i < toks.size(); ++i) { const int v = toks[i].getIntValue(); if (toks[i].containsOnly ("0123456789") && v >= 60 && v <= 200 && (toks[i + 1] == "bpm" || (i > 0 && toks[i - 1] == "bpm") || toks.contains ("bpm"))) { bpm = v; A.bpmSure = true; break; } } }
    const double lenSec = (N - s0) / sr;
    if (bpm <= 0)
    {
        // punteggio di un tempo: autocorrelazione degli attacchi a 1, 2 e 4 battiti, con una preferenza per i tempi comuni
        auto score = [&] (double b)
        {
            const double lag = fps * 60.0 / b; double acc = 0; int n = 0;
            for (size_t i = 0; i + (size_t) (lag * 4) + 1 < flux.size(); ++i)
            { auto at = [&] (double l) { const double p = i + l; const size_t a = (size_t) p; const double fr = p - a; return flux[a] * (1 - fr) + flux[a + 1] * fr; };
              acc += flux[i] * (at (lag) + 0.6 * at (lag * 2) + 0.4 * at (lag * 4)); ++n; }
            return (n ? acc / n : 0.0) * std::exp (-0.5 * std::pow (std::log2 (b / 110.0) / 0.9, 2.0));
        };
        double best = 0, bb = 120; for (double b = 60; b <= 190; b += 0.5) { const double s = score (b); if (s > best) { best = s; bb = b; } }
        bpm = bb;
        // i loop durano battute intere: fra i tempi che lo rendono esatto, il migliore se vale quasi quanto il migliore libero
        double bl = 0, bs = 0;
        for (int bars : { 1, 2, 4, 8, 16 }) { const double b2 = bars * 4 * 60.0 / lenSec; if (b2 < 60 || b2 > 190) continue; const double s = score (b2) * (bars >= 2 && bars <= 8 ? 1.0 : 0.85); if (s > bs) { bs = s; bl = b2; } }
        if (bl > 0 && bs >= best * 0.72) { bpm = bl; A.bpmSure = true; }
    }
    A.bpm = std::round (bpm * 10) / 10;
    const double spb = 60.0 / A.bpm;   // secondi per battito
    { const double beats = lenSec / spb; const int bars = juce::jlimit (1, 8, 1 << juce::jlimit (0, 3, (int) std::round (std::log2 (juce::jmax (1.0, beats / 4))))); A.loopBeats = bars * 4.0f; }
    // ---- attacchi (picchi del flusso)
    std::vector<int> onF; { float mx = 0; for (float v : flux) mx = juce::jmax (mx, v);
      for (size_t i = 1; i + 1 < flux.size(); ++i)
      {
          float loc = 0; for (size_t k = i > 8 ? i - 8 : 0; k < juce::jmin (flux.size(), i + 8); ++k) loc += flux[k]; loc /= 16;
          if (flux[i] > flux[i - 1] && flux[i] >= flux[i + 1] && flux[i] > loc * 1.5f + mx * 0.06f && (onF.empty() || (int) i - onF.back() > (int) (fps * 0.06))) onF.push_back ((int) i);
      } }
    // ---- batteria o melodico: classifica le fette fra un attacco e l'altro con l'analisi del Sampler
    struct Hit { double sec; int lane, note, vel; float str; int smp0, smp1; };
    std::vector<Hit> hits; int drumish = 0, tonal = 0, backbeat = 0; float maxStr = 0; for (int i : onF) maxStr = juce::jmax (maxStr, flux[(size_t) i]);
    for (size_t k = 0; k < onF.size(); ++k)
    {
        const int a = s0 + onF[k] * hop, b = juce::jmin (N, k + 1 < onF.size() ? s0 + onF[k + 1] * hop : N, a + (int) (sr * 0.35));
        if (b - a < (int) (sr * 0.02)) continue;
        juce::AudioBuffer<float> sl (1, b - a); sl.copyFrom (0, 0, x.data() + a, b - a);
        const auto F = jp::SampleIndex::analyseBuffer (sl, sr); const juce::String cat = jp::SampleIndex::classifySound (F, true, false);
        int lane = PERC, note = 75;
        const bool tonalHit = F.tonal > 0.55f && F.dur > 0.2f;
        if (cat == "808" || (cat == "KICK" && tonalHit)) { ++tonal; lane = -1; }
        else if (cat == "KICK") { lane = KICK; note = 36; } else if (cat == "SNARE") { lane = SNARE; note = 38; } else if (cat.startsWith ("CLAP")) { lane = SNARE; note = 39; }
        else if (cat == "HAT") { lane = HATS; note = 42; } else if (cat == "OPEN HAT") { lane = PERC; note = 46; } else if (cat == "PERC") { lane = PERC; note = 75; }
        else { ++tonal; lane = -1; }
        if (lane >= 0) ++drumish; if (lane == SNARE || lane == HATS || (lane == PERC && note == 46)) ++backbeat;
        hits.push_back ({ (a - s0) / sr, lane, note, juce::jlimit (40, 127, (int) (50 + 77 * flux[(size_t) onF[k]] / juce::jmax (1e-6f, maxStr))), flux[(size_t) onF[k]], a, b });
        if (lane < 0 && (cat == "808" || cat == "KICK")) { hits.back().note = 36; hits.back().lane = -2; }   // basso o cassa: dipende dal resto
    }
    const bool drums = drumish >= 3 && backbeat >= 2 && drumish > (drumish + tonal) * 0.6;
    if (drums)
    {
        A.kind = AK_AUDIO_DRUMS;
        for (auto& h : hits) if (h.lane == -2) h.lane = KICK;   // in un loop di batteria l'808 corto e' la cassa
        for (auto& h : hits) if (h.lane >= 0)
        {
            const float t = (float) (std::round (h.sec / spb * 4) / 4); if (t >= A.loopBeats - 0.01f) continue;
            A.lane[(size_t) h.lane].push_back ({ t, h.lane == PERC && h.note == 46 ? 0.5f : 0.2f, h.note, h.vel }); A.has[(size_t) h.lane] = true;
        }
        for (int l = KICK; l <= PERC; ++l) { A.lane[(size_t) l] = loopTo32 (A.lane[(size_t) l], A.loopBeats); A.has[(size_t) l] = true; }
        matchGroove (A);
        // il colpo piu' forte di ogni tipo diventa il suono della corsia
        sliceDir.createDirectory();
        for (int l = KICK; l <= PERC; ++l)
        {
            const Hit* best = nullptr; for (auto& h : hits) if (h.lane == l && (best == nullptr || h.str > best->str)) best = &h;
            if (best == nullptr) continue;
            juce::AudioBuffer<float> sl (buf.getNumChannels(), best->smp1 - best->smp0); for (int c = 0; c < sl.getNumChannels(); ++c) sl.copyFrom (c, 0, buf, c, best->smp0, sl.getNumSamples());
            const int fadeN = juce::jmin (sl.getNumSamples() / 4, (int) (sr * 0.01)); for (int c = 0; c < sl.getNumChannels(); ++c) sl.applyGainRamp (c, sl.getNumSamples() - fadeN, fadeN, 1.0f, 0.0f);
            auto out = sliceDir.getChildFile (juce::File::createLegalFileName (A.name + " " + laneName (l) + ".wav")); out.deleteFile();
            juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (out.createOutputStream());
            if (os != nullptr) if (auto* w = wav.createWriterFor (os.get(), sr, (unsigned int) sl.getNumChannels(), 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> ww (w); ww->writeFromAudioSampleBuffer (sl, 0, sl.getNumSamples()); A.slices[l] = out.getFullPathName(); }
        }
    }
    else
    {
        // ---- loop melodico: cromagramma battuta per battuta (tonalita' e accordi), basso dalle frequenze basse
        A.kind = AK_AUDIO_MEL;
        const int o2 = 13, n2 = 1 << o2, hop2 = n2 / 4; MagFFT f2 (o2); std::vector<float> w2 ((size_t) n2), b2 ((size_t) n2 * 2);
        for (int i = 0; i < n2; ++i) w2[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / n2);
        const int bars = (int) (A.loopBeats / 4);
        std::vector<std::array<float, 12>> chroma ((size_t) bars), bass ((size_t) bars); float tot[12] {};
        for (auto& c : chroma) c.fill (0); for (auto& c : bass) c.fill (0);
        for (int p = s0; p + n2 < N; p += hop2)
        {
            const double sec = (p + n2 / 2 - s0) / sr; const int bar = (int) (sec / spb / 4); if (bar < 0) continue; const int bi = bar % juce::jmax (1, bars);
            std::fill (b2.begin(), b2.end(), 0.0f); for (int i = 0; i < n2; ++i) b2[(size_t) i] = x[(size_t) (p + i)] * w2[(size_t) i];
            f2.performFrequencyOnlyForwardTransform (b2.data());
            for (int k = 2; k < n2 / 2; ++k)
            {
                const double fr = k * sr / n2; if (fr < 40 || fr > 2200) continue;
                const double midi = 69 + 12 * std::log2 (fr / 440.0); const int pc = ((int) std::lround (midi) % 12 + 12) % 12;
                if (std::abs (midi - std::round (midi)) > 0.35) continue;   // solo vicino a una nota
                const float m = std::sqrt (b2[(size_t) k]);
                if (fr >= 65) { chroma[(size_t) bi][(size_t) pc] += m; tot[pc] += m; }
                if (fr < 180) bass[(size_t) bi][(size_t) pc] += m;
            }
        }
        std::vector<std::array<float, 12>> only ((size_t) bars);
        std::vector<jpg::Chd> absCh;
        for (int b = 0; b < bars; ++b)
        {
            only[(size_t) b].fill (0); int bm = 0; for (int i = 1; i < 12; ++i) if (bass[(size_t) b][(size_t) i] > bass[(size_t) b][(size_t) bm]) bm = i; if (bass[(size_t) b][(size_t) bm] > 0) only[(size_t) b][(size_t) bm] = 1;
            auto c = chordCandidates (chroma[(size_t) b].data(), only[(size_t) b].data(), -1, false); absCh.push_back (c[0].first);
        }
        decideKey (A, tot, absCh, -1, -1);
        for (int b = 0; b < bars; ++b)
        {
            auto c = chordCandidates (chroma[(size_t) b].data(), only[(size_t) b].data(), A.key, A.minor);
            A.chords.push_back (c[0].first); std::vector<jpg::Chd> al; for (int i = 1; i < 4; ++i) al.push_back (c[(size_t) i].first); A.alts.push_back (al);
        }
        A.giroMatch = matchGiro (A.chords, A.minor);
        // il loop suona nella corsia CHOP, a tempo con Flux
        A.lane[CHOP] = loopTo32 ({ { 0.0f, A.loopBeats - 0.02f, 60, 100 } }, A.loopBeats); A.has[CHOP] = true;
    }
    A.ok = true; return A;
}

// ---------------------------------------------------------------------------------------------------- consigli
inline void adviseOn (Analysis& A, int curGroove)
{
    auto& a = A.advice; a.clear();
    const bool harm = ! A.chords.empty();
    if (harm)
    {
        a.add (juce::String::fromUTF8 ("Tonalita': ") + keyNameIt (A.key, A.minor) + " (sicurezza " + juce::String (juce::roundToInt (A.keyConf * 100)) + "%)"
               + (A.keyConf < 0.5f ? juce::String::fromUTF8 (", seconda ipotesi ") + keyNameIt (A.key2, A.minor2) + juce::String::fromUTF8 (": controlla") : juce::String()));
        juce::StringArray cs; for (auto& c : A.chords) cs.add (chordName (A.key, c));
        a.add ("Giro: " + cs.joinIntoString ("  ") + (A.giroMatch >= 0 ? juce::String::fromUTF8 ("  (uguale a \"") + jpg::progBank()[(size_t) A.giroMatch].name + "\" della banca)" : juce::String()));
        if (A.kind == AK_MEL) a.add (juce::String::fromUTF8 ("Gli accordi vengono dalla sola melodia: sono una proposta, cliccali per cambiarli."));
    }
    if (A.outScale > 0) a.add (juce::String (A.outScale) + juce::String::fromUTF8 (" note fuori scala: se sono la sensibile (un semitono sotto la tonica) e' il colore della minore armonica, Flux usera' il V maggiore."));
    if (A.kind == AK_MEL || A.kind == AK_FULL)
    {
        if (A.perBar > 6) a.add (juce::String::fromUTF8 ("Melodia fitta (") + juce::String (A.perBar, 1) + juce::String::fromUTF8 (" note a battuta): contromelodia a note lunghe, arpeggio spento."));
        else if (A.perBar < 2.5f) a.add (juce::String::fromUTF8 ("Melodia rada: c'e' spazio per un arpeggio o una contromelodia che risponde."));
        if (A.hi > 0) a.add (juce::String::fromUTF8 ("Registro ") + noteNameOf (A.lo) + juce::String (A.lo / 12 - 2) + "-" + noteNameOf (A.hi) + juce::String (A.hi / 12 - 2)
                             + (A.lo < 60 ? juce::String::fromUTF8 (": scende in basso, accordi e pad stanno sotto, attento al fango con l'808.") : juce::String::fromUTF8 (": accordi e pad sotto la melodia.")));
    }
    if (A.bpm > 0)
    {
        const double b = A.bpm; juce::String g;
        if (b >= 130 && b <= 165) g = juce::String::fromUTF8 ("trap e drill (o half time a ") + juce::String (juce::roundToInt (b / 2)) + ")";
        else if (b >= 65 && b < 82) g = juce::String::fromUTF8 ("trap in half time, R&B lento, lo-fi");
        else if (b >= 82 && b < 100) g = "boom bap, lo-fi, R&B";
        else if (b >= 100 && b < 115) g = "afrobeats, reggaeton, dancehall, amapiano";
        else if (b >= 115 && b < 130) g = "house, UK garage, pop";
        else g = "drum & bass, footwork";
        a.add ("Tempo " + juce::String (b, 1) + " BPM" + (A.bpmSure ? juce::String() : juce::String::fromUTF8 (" (stimato)")) + ": adatto a " + g + juce::String::fromUTF8 (". Imposta Ableton a questo tempo."));
    }
    if (A.groove >= 0 && (A.kind == AK_DRUMS || A.kind == AK_FULL || A.kind == AK_AUDIO_DRUMS))
        a.add (juce::String::fromUTF8 ("La batteria somiglia a ") + jpg::dstyles()[(size_t) A.groove].name + " (" + juce::String (juce::roundToInt (A.grooveScore * 100)) + "%): Flux usa l'arrangiamento e i giri di quel genere.");
    if (A.kind == AK_AUDIO_MEL) a.add (juce::String::fromUTF8 ("Il loop suona nella corsia CHOP, a tempo. Le note singole di un loop audio non le trascrivo: ne prendo tonalita', tempo e giro."));
    if (A.kind == AK_AUDIO_DRUMS) a.add (juce::String::fromUTF8 ("I colpi del loop diventano i suoni di cassa, rullante, hi-hat e perc."));
    (void) curGroove;
}
}
