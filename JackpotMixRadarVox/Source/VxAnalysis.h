#pragma once
// MIX RADAR VOCE: la voce al microscopio.
// Timbro per zone (rimbombo, corpo, scatola, nasale, presenza, sibilanti, aria) contro un riferimento per stile,
// risonanze, compressione (poca / giusta / troppa), respiri, sibilanti, plosive, clipping, rumore di fondo,
// intonazione (robotica / naturale / stonata, tonalita' stimata, note fuori scala), tempo (a griglia / naturale / fuori tempo).
// Il thread audio copia soltanto; tutto il resto gira sul thread dei messaggi.
#include <juce_dsp/juce_dsp.h>
#include <map>
#include <array>
#include <atomic>

namespace vx
{
constexpr int NZ = 7;
inline const char* zoneName (int i) { static const char* n[NZ] = { "RIMBOMBO", "CORPO", "SCATOLA", "NASALE", "PRESENZA", "SIBILANTI", "ARIA" }; return n[juce::jlimit (0, NZ - 1, i)]; }
inline float zoneEdge (int i) { static const float e[NZ + 1] = { 20, 90, 250, 600, 1500, 4500, 9000, 18000 }; return e[juce::jlimit (0, NZ, i)]; }
inline juce::String hzS (float f) { return f >= 1000 ? juce::String (f / 1000, f >= 10000 ? 0 : 1).replace (".0", "") + "k" : juce::String ((int) f); }
inline juce::String zoneRange (int i) { return hzS (zoneEdge (i)) + "-" + hzS (zoneEdge (i + 1)) + " Hz"; }
enum Style { S_RAP, S_TRAPMEL, S_DRILL, S_RNB, S_LOFI, S_PARLATO, kStyles };
inline const char* styleName (int s) { static const char* n[kStyles] = { "RAP", "TRAP MELODICA", "DRILL", "R&B / POP", "BOOM BAP", "PARLATO" }; return n[juce::jlimit (0, kStyles - 1, s)]; }
// energia per ottava rispetto alla zona NASALE (dB): curve indicative di voci finite nel genere
inline const float* styleCurve (int s)
{
    // ricalibrate (dic 2026) su voci rap italiane finite (separate dai mix): la presenza era troppo alta,
    // sibilanti e aria troppo basse, il corpo un po' alto
    static const float c[kStyles][NZ] = {
        { -14.0f, 0.5f, 3.0f, 0, -4.5f, -5.5f, -10.0f },   // rap
        { -15.0f, -0.5f, 2.5f, 0, -4.0f, -4.5f, -8.0f },   // trap melodica
        { -13.0f, 0.5f, 3.0f, 0, -4.5f, -5.5f, -9.5f },    // drill
        { -14.0f, 1.0f, 3.0f, 0, -4.5f, -5.0f, -8.0f },    // r&b / pop
        { -12.0f, 1.5f, 3.5f, 0, -5.5f, -7.5f, -13.0f },   // boom bap
        { -12.0f, 1.5f, 3.0f, 0, -5.5f, -6.5f, -12.0f } }; // parlato
    return c[juce::jlimit (0, kStyles - 1, s)];
}
inline float zoneTol (int i) { static const float t[NZ] = { 6.0f, 3.5f, 3.0f, 2.5f, 3.0f, 3.5f, 4.5f }; return t[juce::jlimit (0, NZ - 1, i)]; }
inline bool styleAutotune (int s) { return s == S_TRAPMEL; }
inline juce::String noteName (int midi) { static const char* n[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" }; return juce::String (n[((midi % 12) + 12) % 12]) + juce::String (midi / 12 - 1); }
inline juce::String keyName (int k) { static const char* n[12] = { "Do", "Do#", "Re", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" }; return juce::String (n[k % 12]) + (k >= 12 ? juce::String::fromUTF8 (" minore") : juce::String::fromUTF8 (" maggiore")); }
inline bool inKey (int key, int pc)   // maggiore o minore naturale (in minore anche la sensibile: armonica)
{
    static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 }, mnr[8] = { 0, 2, 3, 5, 7, 8, 10, 11 };
    const int d = ((pc - key % 12) % 12 + 12) % 12;
    if (key < 12) { for (int x : maj) if (x == d) return true; return false; }
    for (int x : mnr) if (x == d) return true; return false;
}
enum Flag { F_STONATA = 0, F_TEMPO, F_SIB, F_PLOS, F_CLIP, kFlags };
inline const char* flagName (int f) { static const char* n[kFlags] = { "STONATE", "FUORI TEMPO", "SIBILANTI", "PLOSIVE", "CLIP" }; return n[juce::jlimit (0, kFlags - 1, f)]; }

struct Biq
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float p (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set (double sr, double fc, int type, double q = 0.70710678)   // 0 passa-basso, 1 passa-alto, 2 passa-banda
    {
        fc = juce::jlimit (10.0, sr * 0.45, fc); const double w = juce::MathConstants<double>::twoPi * fc / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        if (type == 0) { b0 = (float) ((1 - c) / 2 / a0); b1 = (float) ((1 - c) / a0); b2 = b0; }
        else if (type == 1) { b0 = (float) ((1 + c) / 2 / a0); b1 = (float) (-(1 + c) / a0); b2 = b0; }
        else { b0 = (float) (al / a0); b1 = 0; b2 = -b0; }
        a1 = (float) (-2 * c / a0); a2 = (float) ((1 - al) / a0); z1 = z2 = 0;
    }
    void reset() { z1 = z2 = 0; }
};

struct Advice { float sev = 0; int zone = -1; juce::String title, text, fix; float hz = 0; juce::String key() const { return title.upToFirstOccurrenceOf ("  ", false, false); } };
struct Report
{
    bool ready = false; float seconds = 0; int style = 0;
    float dev[NZ] {}, tol[NZ] {};
    std::vector<float> dispHz, disp, recent, ref; std::vector<std::pair<float, float>> res;
    // dinamica
    float range = 0, crest = 0, comp = 0.5f, breath = -60, noise = -100, snr = 0, level = -100, peak = -120, side = 0, phraseStd = 0, dyn = 0.5f;
    int compState = 0;   // -1 poca, 0 giusta, 1 troppa
    float sib = -60, sibHz = 0; int plosives = 0, clips = 0, sibHits = 0;
    // intonazione
    bool sung = false; float held = 0, voiced = 0, f0lo = 0, f0hi = 0, tight = 0, tuneOff = 0, offRatio = 0, pitchPos = 0.5f, offCents = 0; int notes = 0, offNotes = 0, key = -1, outScale = 0; float keyConf = 0; bool keyAuto = true;
    // tempo
    int onsets = 0; float tAbs = 0, tMean = 0, tTight = 0, timePos = 0.5f;
    std::map<int, int> barFlags; int lastBar = 0;
    std::vector<Advice> advice; juce::String summary;
};

class Analyzer
{
public:
    static constexpr int RING = 1 << 18, ORD = 12, NFFT = 1 << ORD;
    struct Stamp { juce::int64 pos = -1; double ppq = 0, bpm = 120; int bpb = 4; bool playing = false; };
    // ---------------- thread audio
    void push (const float* L, const float* R, int n, const Stamp& st)
    {
        juce::int64 w = wr.load (std::memory_order_relaxed);
        const int si = stampW.load (std::memory_order_relaxed); auto s = st; s.pos = w; stamps[(size_t) (si & 1023)] = s; stampW.store (si + 1, std::memory_order_release);
        for (int i = 0; i < n; ++i, ++w)
        {
            const size_t k = (size_t) (w & (RING - 1));
            ringM[k] = 0.5f * (L[i] + R[i]); ringS[k] = 0.5f * (L[i] - R[i]); ringP[k] = juce::jmax (std::abs (L[i]), std::abs (R[i]));
        }
        wr.store (w, std::memory_order_release);
    }
    void requestReset() { resetReq = true; }
    void setRate (double s)
    {
        sr = s; hop5 = juce::jmax (1, (int) std::round (sr * 0.005)); dec = juce::jmax (1, (int) std::round (sr / 8000.0)); psr = sr / dec;
        for (auto* b : { &hf1, &hf2 }) b->set (sr, 4500, 1); for (auto* b : { &hf3, &hf4 }) b->set (sr, 10000, 0);
        for (auto* b : { &lf1, &lf2 }) b->set (sr, 100, 0); lf3.set (sr, 25, 1);
        for (auto* b : { &dl1, &dl2 }) b->set (sr, 1000, 0);
        resetReq = true;
    }
    Analyzer()
    {
        ringM.assign (RING, 0); ringS.assign (RING, 0); ringP.assign (RING, 0); dring.assign (4096, 0);
        win.resize (NFFT); for (int i = 0; i < NFFT; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / NFFT);
        fb.assign (NFFT * 2, 0); songP.assign (NFFT / 2, 0); recP.assign (NFFT / 2, 0); sibP.assign (NFFT / 2, 0);
        setRate (48000);
    }
    // ---------------- thread messaggi
    void pump()
    {
        if (resetReq.exchange (false)) clear();
        const juce::int64 w = wr.load (std::memory_order_acquire);
        if (w - rd > RING - 16384) { rd = w - 16384; fftPos = juce::jmax (fftPos, rd - NFFT); }
        while (rd < w)
        {
            const size_t k = (size_t) (rd & (RING - 1));
            const float m = ringM[k], s = ringS[k], p = ringP[k];
            const float h = hf4.p (hf3.p (hf2.p (hf1.p (m)))), l = lf3.p (lf2.p (lf1.p (m)));
            aM += (double) m * m; aS += (double) s * s; aH += (double) h * h; aL += (double) l * l; aP = juce::jmax (aP, p);
            if (++dc >= dec) { dc = 0; dring[(size_t) (dN & 4095)] = dl2.p (dl1.p (m)); ++dN; } else dl2.p (dl1.p (m));
            if (++n5 >= hop5)
            {
                Frame f; auto db = [this] (double e) { return (float) (10 * std::log10 (e / n5 + 1e-14)); };
                f.lvl = db (aM + aS); f.side = (float) (aS / (aM + aS + 1e-14)); f.hf = db (aH); f.lf = db (aL); f.pk = juce::Decibels::gainToDecibels (aP + 1e-9f);
                const Stamp st = stampAt (rd); f.bar = 0;
                if (st.playing) { const double ppq = st.ppq + (double) (rd - st.pos) / sr * st.bpm / 60.0; f.ppq = ppq; f.bpm = (float) st.bpm; f.bar = (int) std::floor (ppq / juce::jmax (1, st.bpb)) + 1; }
                if ((frames.size() & 3) == 0 && dN >= 1100) f.midi = yin(); else f.midi = -2;
                if (frames.size() < 220000) frames.push_back (f);
                aM = aS = aH = aL = 0; aP = 0; n5 = 0;
            }
            ++rd;
            if (rd - fftPos >= NFFT) fftFrame();
        }
    }
    double seconds() const { return frames.size() * hop5 / sr; }
    Report analyse (int style, int keyMode) const;
    std::atomic<juce::int64> wr { 0 };
private:
    struct Frame { float lvl = -140, side = 0, hf = -140, lf = -140, pk = -140, midi = -2, bpm = 120; double ppq = 0; int bar = 0; };
    double sr = 48000, psr = 8000; int hop5 = 240, dec = 6;
    std::vector<float> ringM, ringS, ringP, dring, win, fb; std::vector<double> songP, recP, sibP; double songN = 0, recW = 0, sibN = 0;
    juce::int64 rd = 0, dN = 0, fftPos = 0; int dc = 0, n5 = 0; double aM = 0, aS = 0, aH = 0, aL = 0; float aP = 0;
    Biq hf1, hf2, hf3, hf4, lf1, lf2, lf3, dl1, dl2;
    std::vector<Frame> frames; std::atomic<bool> resetReq { false };
    std::array<Stamp, 1024> stamps; std::atomic<int> stampW { 0 };
    juce::dsp::FFT fft { ORD };
    void clear()
    {
        frames.clear(); std::fill (songP.begin(), songP.end(), 0.0); std::fill (recP.begin(), recP.end(), 0.0); std::fill (sibP.begin(), sibP.end(), 0.0);
        songN = recW = sibN = 0; rd = wr.load(); fftPos = rd; dN = 0; dc = 0; n5 = 0; aM = aS = aH = aL = 0; aP = 0;
    }
    Stamp stampAt (juce::int64 pos) const
    {
        const int n = stampW.load (std::memory_order_acquire);
        for (int i = n - 1; i >= juce::jmax (0, n - 1024); --i) { const auto& s = stamps[(size_t) (i & 1023)]; if (s.pos >= 0 && s.pos <= pos) return s; }
        return {};
    }
    // altezza (YIN) sugli ultimi 64 ms a 8 kHz
    float yin()
    {
        constexpr int W = 512; const int tMin = juce::jmax (2, (int) (psr / 1100)), tMax = juce::jmin (W - 1, (int) (psr / 65));
        float x[W * 2]; double e = 0; for (int i = 0; i < W * 2; ++i) { x[i] = dring[(size_t) ((dN - W * 2 + i) & 4095)]; e += (double) x[i] * x[i]; }
        if (e / (W * 2) < 1e-7) return -1;
        static thread_local std::vector<float> d; d.assign ((size_t) tMax + 2, 0);
        for (int t = 1; t <= tMax + 1; ++t) { double s = 0; for (int i = 0; i < W; ++i) { const float q = x[i] - x[i + t]; s += q * q; } d[(size_t) t] = (float) s; }
        double run = 0; d[0] = 1; for (int t = 1; t <= tMax + 1; ++t) { run += d[(size_t) t]; d[(size_t) t] = (float) (d[(size_t) t] * t / (run + 1e-12)); }
        int best = -1; for (int t = tMin; t <= tMax; ++t) if (d[(size_t) t] < 0.15f) { while (t + 1 <= tMax && d[(size_t) t + 1] < d[(size_t) t]) ++t; best = t; break; }
        if (best < 0) return -1;
        const float a = d[(size_t) best - 1], b = d[(size_t) best], c = d[(size_t) best + 1]; const float den = a - 2 * b + c; const float sh = std::abs (den) > 1e-9f ? 0.5f * (a - c) / den : 0.0f;
        const double f0 = psr / (best + juce::jlimit (-0.5f, 0.5f, sh));
        return (float) (69 + 12 * std::log2 (f0 / 440.0));
    }
    void fftFrame()
    {
        double e = 0, eh = 0;
        for (int i = 0; i < NFFT; ++i) { const size_t k = (size_t) ((fftPos + i) & (RING - 1)); fb[(size_t) i] = (ringM[k] + ringS[k]) * win[(size_t) i]; fb[(size_t) (i + NFFT)] = 0; }
        // il side entra nella potenza: si fa una seconda passata sulla differenza
        std::vector<float> fs (NFFT * 2, 0.0f); for (int i = 0; i < NFFT; ++i) { const size_t k = (size_t) ((fftPos + i) & (RING - 1)); fs[(size_t) i] = (ringM[k] - ringS[k]) * win[(size_t) i]; }
        fftPos += NFFT / 2;
        fft.performFrequencyOnlyForwardTransform (fb.data()); fft.performFrequencyOnlyForwardTransform (fs.data());
        const double binHz = sr / NFFT; std::vector<double> pw (NFFT / 2);
        for (int k = 1; k < NFFT / 2; ++k) { pw[(size_t) k] = 0.5 * ((double) fb[(size_t) k] * fb[(size_t) k] + (double) fs[(size_t) k] * fs[(size_t) k]); e += pw[(size_t) k]; if (k * binHz > 4500 && k * binHz < 10000) eh += pw[(size_t) k]; }
        if (e < 1e-6) return;   // silenzio
        const double aR = std::exp (-1.0 / (4.0 * sr / (NFFT / 2)));
        for (int k = 1; k < NFFT / 2; ++k) { songP[(size_t) k] += pw[(size_t) k]; recP[(size_t) k] = recP[(size_t) k] * aR + pw[(size_t) k] * (1 - aR); }
        songN += 1; recW = recW * aR + (1 - aR);
        if (eh / e > 0.35) { for (int k = 1; k < NFFT / 2; ++k) sibP[(size_t) k] += pw[(size_t) k]; sibN += 1; }
    }
    double bandDb (const std::vector<double>& P, double norm, double lo, double hi) const
    {
        const double binHz = sr / NFFT; double e = 0; const int k0 = juce::jmax (1, (int) (lo / binHz)), k1 = juce::jmin (NFFT / 2 - 1, (int) (hi / binHz));
        for (int k = k0; k <= k1; ++k) e += P[(size_t) k]; if (k1 < k0) e = P[(size_t) k0];
        return 10 * std::log10 (e / juce::jmax (1e-9, norm) / std::log2 (hi / lo) + 1e-20);
    }
    static float pct (std::vector<float> v, float p) { if (v.empty()) return 0; const size_t i = (size_t) juce::jlimit (0.0f, (float) v.size() - 1, p * (v.size() - 1)); std::nth_element (v.begin(), v.begin() + (long) i, v.end()); return v[i]; }
    void advise (Report& R) const;
};

inline Report Analyzer::analyse (int style, int keyMode) const
{
    Report R; R.style = style; R.seconds = (float) seconds();
    if (songN < 20 || frames.size() < 400) return R;
    const float* rc = styleCurve (style);
    for (int z = 0; z < NZ; ++z) R.tol[z] = zoneTol (z);
    // ---------------- timbro
    double raw[NZ]; double off = 0;
    for (int z = 0; z < NZ; ++z) { raw[z] = bandDb (songP, songN, zoneEdge (z), zoneEdge (z + 1)) - rc[z]; if (z >= 2 && z <= 5) off += raw[z]; }
    off /= 4; for (int z = 0; z < NZ; ++z) R.dev[z] = (float) (raw[z] - off);
    for (double f = 40; f < 17000; f *= std::pow (2.0, 1.0 / 24))
    {
        R.dispHz.push_back ((float) f);
        R.disp.push_back ((float) (bandDb (songP, songN, f * std::pow (2.0, -1.0 / 12), f * std::pow (2.0, 1.0 / 12)) - off));
        R.recent.push_back (recW > 0.05 ? (float) (bandDb (recP, recW, f * std::pow (2.0, -1.0 / 12), f * std::pow (2.0, 1.0 / 12)) - off) : -100.0f);
        const float lf = std::log2 ((float) f); float x[NZ]; for (int i = 0; i < NZ; ++i) x[i] = std::log2 (std::sqrt (zoneEdge (i) * zoneEdge (i + 1)));
        float v = rc[NZ - 1]; if (lf <= x[0]) v = rc[0]; else for (int i = 0; i < NZ - 1; ++i) if (lf < x[i + 1]) { const float t = (lf - x[i]) / (x[i + 1] - x[i]), s = t * t * (3 - 2 * t); v = rc[i] + (rc[i + 1] - rc[i]) * s; break; }
        R.ref.push_back (v);
    }
    // ---------------- livelli, rumore, attivita'
    std::vector<float> all; for (auto& f : frames) if (f.lvl > -100) all.push_back (f.lvl);
    if (all.size() < 200) return R;
    const float top = pct (all, 0.98f); R.noise = pct (all, 0.05f);
    const float thr = juce::jmax (R.noise + 12, top - 40, -60.0f);
    std::vector<float> act, voicedL; for (auto& f : frames) if (f.lvl > thr) { act.push_back (f.lvl); if (f.midi > 0) voicedL.push_back (f.lvl); }
    if (act.size() < 100) return R;
    R.level = pct (act, 0.5f); R.snr = R.level - R.noise;
    { double sE = 0, n = 0; for (auto& f : frames) if (f.lvl > thr) { sE += f.side; ++n; } R.side = (float) (100 * sE / juce::jmax (1.0, n)); }
    for (auto& f : frames) R.peak = juce::jmax (R.peak, f.pk);
    // blocchi da 100 ms
    std::vector<float> blk; std::vector<char> blkAct;
    for (size_t i = 0; i + 20 <= frames.size(); i += 20) { double e = 0; for (size_t j = i; j < i + 20; ++j) e += std::pow (10.0, frames[j].lvl / 10); const float l = (float) (10 * std::log10 (e / 20 + 1e-14)); blk.push_back (l); blkAct.push_back (l > thr); }
    std::vector<float> ab; double eAct = 0; for (size_t i = 0; i < blk.size(); ++i) if (blkAct[i]) { ab.push_back (blk[i]); eAct += std::pow (10.0, blk[i] / 10); }
    if (ab.size() >= 10)
    {
        R.range = pct (ab, 0.95f) - pct (ab, 0.10f);
        std::vector<float> pks; for (auto& f : frames) if (f.lvl > thr) pks.push_back (f.pk);
        R.crest = pct (pks, 0.99f) - (float) (10 * std::log10 (eAct / ab.size()));
        const float rS = juce::jlimit (0.0f, 1.0f, (18.0f - R.range) / 14.0f), cS = juce::jlimit (0.0f, 1.0f, (22.0f - R.crest) / 14.0f);
        R.comp = 0.5f * (rS + cS); R.compState = R.comp < 0.33f ? -1 : R.comp > 0.72f ? 1 : 0;
        // respiri e rumori fra le frasi (pause brevi dentro una frase lunga)
        std::vector<float> gaps;
        for (size_t i = 1; i + 1 < blk.size(); ++i) if (! blkAct[i])
        {
            bool before = false, after = false; for (size_t j = (i > 8 ? i - 8 : 0); j < i; ++j) before |= blkAct[j] != 0; for (size_t j = i + 1; j < juce::jmin (blk.size(), i + 9); ++j) after |= blkAct[j] != 0;
            if (before && after && blk[i] > R.noise + 6) gaps.push_back (blk[i]);
        }
        if (gaps.size() >= 5) R.breath = pct (gaps, 0.6f) - pct (ab, 0.5f);
        // frasi: blocchi attivi separati da almeno 300 ms di pausa
        std::vector<float> ph; double pe = 0; int pn = 0, gap = 0;
        for (size_t i = 0; i < blk.size(); ++i)
        {
            if (blkAct[i]) { pe += std::pow (10.0, blk[i] / 10); ++pn; gap = 0; }
            else if (++gap == 3 && pn >= 5) { ph.push_back ((float) (10 * std::log10 (pe / pn))); pe = 0; pn = 0; }
            else if (gap >= 3) { pe = 0; pn = 0; }
        }
        if (pn >= 5) ph.push_back ((float) (10 * std::log10 (pe / pn)));
        if (ph.size() >= 4) { double m = 0; for (auto x : ph) m += x; m /= ph.size(); double v = 0; for (auto x : ph) v += (x - m) * (x - m); R.phraseStd = (float) std::sqrt (v / ph.size()); R.dyn = R.phraseStd < 2.5f ? R.phraseStd / 5.0f : juce::jmin (1.0f, 0.5f + (R.phraseStd - 2.5f) / 7.0f); }
    }
    const float vMed = voicedL.size() > 20 ? pct (voicedL, 0.5f) : R.level;
    // ---------------- sibilanti, plosive, clip
    {
        std::vector<float> sh; int run = 0; float runMax = -200; int runBar = 0;
        auto close = [&] { if (run >= 4) { sh.push_back (runMax); if (runMax > vMed + 1) { ++R.sibHits; if (runBar > 0) R.barFlags[runBar] |= 1 << F_SIB; } } run = 0; runMax = -200; };
        for (auto& f : frames)
        {
            if (f.lvl > thr - 6 && f.hf > f.lvl - 5 && f.midi < 0) { ++run; runMax = juce::jmax (runMax, f.hf); runBar = f.bar; } else close();
        }
        close();
        if (sh.size() >= 3) R.sib = pct (sh, 0.9f) - vMed;
        if (sibN > 3) { const double binHz = sr / NFFT; double bv = 0; for (int k = (int) (4500 / binHz); k < (int) (10000 / binHz) && k < NFFT / 2; ++k) { double s = 0; for (int j = -2; j <= 2; ++j) s += sibP[(size_t) juce::jlimit (1, NFFT / 2 - 1, k + j)]; if (s > bv) { bv = s; R.sibHz = (float) (k * binHz); } } }
        std::vector<float> lfa; for (auto& f : frames) if (f.lvl > thr) lfa.push_back (f.lf);
        const float lfMed = pct (lfa, 0.5f); int last = -1000;
        for (int i = 0; i < (int) frames.size(); ++i)
        {
            const auto& f = frames[(size_t) i];
            if (f.lf > lfMed + 15 && f.lf > f.lvl - 4 && f.lf > thr - 10 && i - last > 30) { ++R.plosives; last = i; if (f.bar > 0) R.barFlags[f.bar] |= 1 << F_PLOS; }
        }
        last = -1000;
        for (int i = 0; i < (int) frames.size(); ++i) if (frames[(size_t) i].pk > -0.05f && i - last > 20) { ++R.clips; last = i; if (frames[(size_t) i].bar > 0) R.barFlags[frames[(size_t) i].bar] |= 1 << F_CLIP; }
    }
    // ---------------- intonazione
    std::vector<int> topNotes;
    {
        std::vector<float> mids; std::vector<int> idx; int pitched = 0, pitchFrames = 0;
        for (int i = 0; i < (int) frames.size(); ++i) { const auto& f = frames[(size_t) i]; if (f.midi < -1.5f) continue; if (f.lvl > thr) { ++pitchFrames; if (f.midi > 30 && f.midi < 90) { mids.push_back (f.midi); idx.push_back (i); ++pitched; } } }
        R.voiced = pitchFrames ? (float) pitched / pitchFrames : 0;
        if (mids.size() >= 40)
        {
            R.f0lo = 440.0f * std::pow (2.0f, (pct (mids, 0.05f) - 69) / 12); R.f0hi = 440.0f * std::pow (2.0f, (pct (mids, 0.95f) - 69) / 12);
            double cx = 0, cy = 0; for (auto m : mids) { const double a = juce::MathConstants<double>::twoPi * (m - std::round (m)); cx += std::cos (a); cy += std::sin (a); }
            R.tuneOff = (float) (std::atan2 (cy, cx) / juce::MathConstants<double>::twoPi * 100.0);
            int tight = 0; for (auto m : mids) { const float c = m - R.tuneOff / 100; if (std::abs (c - std::round (c)) < 0.08f) ++tight; } R.tight = (float) tight / mids.size();
            // note tenute: almeno 100 ms entro 35 cent
            struct Note { float midi; int len, bar; }; std::vector<Note> nn;
            size_t s0 = 0;
            auto flush = [&] (size_t a, size_t b)
            {
                if (b - a < 5) return; double m = 0; for (size_t i = a; i < b; ++i) m += mids[i] - R.tuneOff / 100; m /= (b - a);
                nn.push_back ({ (float) m, (int) (b - a), frames[(size_t) idx[a]].bar });
            };
            for (size_t i = 1; i <= mids.size(); ++i)
            {
                bool brk = i == mids.size() || idx[i] - idx[i - 1] > 4;
                if (! brk) { double m = 0; for (size_t j = s0; j < i; ++j) m += mids[j]; m /= (i - s0); brk = std::abs (mids[i] - m) > 0.35; }
                if (brk) { flush (s0, i); s0 = i; }
            }
            int tot = 0; double offSum = 0; for (auto& n : nn) tot += n.len;
            R.notes = (int) nn.size();
            // nel rap le note tenute sono poche e corte: l'intonazione si giudica solo se si canta davvero
            const bool rapStyle = style == S_RAP || style == S_DRILL || style == S_LOFI || style == S_PARLATO;
            R.held = mids.empty() ? 0 : (float) tot / mids.size();
            R.sung = nn.size() >= 8 && R.held > (rapStyle ? 0.55f : 0.3f);
            std::array<double, 12> pcH {}; std::map<int, int> cnt;
            for (auto& n : nn)
            {
                const int r = (int) std::round (n.midi); const float d = (n.midi - r) * 100;
                pcH[(size_t) ((r % 12 + 12) % 12)] += n.len; cnt[r] += n.len;
                if (std::abs (d) > 25) { ++R.offNotes; offSum += std::abs (d); if (n.bar > 0) R.barFlags[n.bar] |= 1 << F_STONATA; }
            }
            R.offRatio = nn.empty() ? 0 : (float) R.offNotes / nn.size(); R.offCents = R.offNotes ? (float) (offSum / R.offNotes) : 0;
            std::vector<std::pair<int, int>> cv (cnt.begin(), cnt.end()); std::sort (cv.begin(), cv.end(), [] (auto& a, auto& b) { return a.second > b.second; });
            for (size_t i = 0; i < cv.size() && i < 4; ++i) topNotes.push_back (cv[i].first);
            // tonalita' (Krumhansl) o quella scelta
            if (keyMode > 0) { R.key = keyMode - 1; R.keyAuto = false; }
            else if (nn.size() >= 8)
            {
                static const double maj[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 }, mnr[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
                auto corr = [&] (const double* pr, int k) { double mx = 0, my = 0; for (int i = 0; i < 12; ++i) { mx += pcH[(size_t) ((i + k) % 12)]; my += pr[i]; } mx /= 12; my /= 12; double sxy = 0, sx = 0, sy = 0; for (int i = 0; i < 12; ++i) { const double a = pcH[(size_t) ((i + k) % 12)] - mx, b = pr[i] - my; sxy += a * b; sx += a * a; sy += b * b; } return sxy / std::sqrt (sx * sy + 1e-12); };
                double b1 = -2, b2 = -2; for (int k = 0; k < 24; ++k) { const double c = corr (k < 12 ? maj : mnr, k % 12); if (c > b1) { b2 = b1; b1 = c; R.key = k; } else if (c > b2) b2 = c; }
                R.keyConf = (float) (b1 - b2);
            }
            if (R.key >= 0) for (auto& n : nn) { const int r = (int) std::round (n.midi); if (! inKey (R.key, (r % 12 + 12) % 12) && n.len >= 8) ++R.outScale; }
            const float rob = juce::jlimit (0.0f, 1.0f, (R.tight - 0.5f) / 0.35f), offr = juce::jlimit (0.0f, 1.0f, R.offRatio / 0.3f);
            R.pitchPos = juce::jlimit (0.0f, 1.0f, 0.5f - 0.5f * rob + 0.5f * offr);
        }
    }
    // ---------------- risonanze (non le armoniche delle note piu' cantate)
    {
        std::vector<std::pair<float, float>> c;
        const double binHz = sr / NFFT;
        for (double f = 150; f < 8000; f *= std::pow (2.0, 1.0 / 48))
        {
            const double hw = juce::jmax (f * 0.0289, 1.6 * binHz); if (hw > f * 0.12) continue;
            const double ex = bandDb (songP, songN, f - hw, f + hw) - bandDb (songP, songN, f * std::pow (2.0, -0.25), f * std::pow (2.0, 0.25));
            if (ex < 4.5) continue;
            bool harm = false; for (int n : topNotes) { const double f0 = 440 * std::pow (2.0, (n - 69) / 12.0); for (int h = 1; h <= 12; ++h) if (std::abs (1200 * std::log2 (f / (f0 * h))) < 45) harm = true; }
            if (! harm) c.push_back ({ (float) f, (float) ex });
        }
        std::sort (c.begin(), c.end(), [] (auto& a, auto& b) { return a.second > b.second; });
        for (auto& x : c) { bool near = false; for (auto& y : R.res) if (std::abs (std::log2 (x.first / y.first)) < 0.25) near = true; if (! near) R.res.push_back (x); if (R.res.size() >= 4) break; }
    }
    // ---------------- tempo: attacchi delle sillabe contro la griglia (sedicesimi o terzine)
    {
        std::vector<float> ab2, sg; int tight = 0; int last = -100;
        for (int i = 6; i < (int) frames.size(); ++i)
        {
            const auto& f = frames[(size_t) i]; if (f.bar <= 0 || f.lvl < thr) continue;
            float mn = 1e9f; for (int j = i - 6; j < i; ++j) mn = juce::jmin (mn, frames[(size_t) j].lvl);
            if (f.lvl - mn < 9 || i - last < 16) continue;
            last = i; ++R.onsets;
            // istante dell'attacco: dove il livello passa la meta' della salita, fra i centri dei due fotogrammi
            const float pl = frames[(size_t) i - 1].lvl, cross = mn + 6; const float fr = f.lvl > pl ? juce::jlimit (0.0f, 1.0f, (cross - pl) / (f.lvl - pl)) : 1.0f;
            const double backMs = 1000.0 * hop5 / sr * (0.5 + (1.0 - fr)), ppqOn = f.ppq - backMs / 1000.0 * f.bpm / 60.0;
            const double ms16 = 60000.0 / juce::jmax (40.0f, f.bpm) / 4, a = ppqOn * 4 - std::round (ppqOn * 4), t = ppqOn * 6 - std::round (ppqOn * 6);
            const double o16 = a * ms16, oT = t * ms16 * 4 / 6; const double o = std::abs (o16) < std::abs (oT) ? o16 : oT;
            ab2.push_back ((float) std::abs (o)); sg.push_back ((float) o);
            if (std::abs (o) < 6) ++tight;
            if (std::abs (o) > juce::jmax (40.0, ms16 * 0.3)) R.barFlags[f.bar] |= 1 << F_TEMPO;
        }
        if (ab2.size() >= 12)
        {
            R.tAbs = pct (ab2, 0.5f); R.tTight = (float) tight / ab2.size();
            double m = 0; for (auto x : sg) m += x; R.tMean = sg.empty() ? 0 : (float) (m / sg.size());
            R.timePos = R.tAbs < 12 ? R.tAbs / 24.0f : juce::jmin (1.0f, 0.5f + (R.tAbs - 12) / 66.0f);
        }
        else R.onsets = (int) ab2.size();
    }
    for (auto& f : frames) R.lastBar = juce::jmax (R.lastBar, f.bar);
    R.ready = true;
    advise (R);
    return R;
}

inline void Analyzer::advise (Report& R) const
{
    auto U = [] (const char* s) { return juce::String::fromUTF8 (s); };
    auto add = [&R] (float sev, int z, const juce::String& t, const juce::String& x, const juce::String& fix, float hz = 0) { R.advice.push_back ({ sev, z, t, x, fix, hz }); };
    auto dbT = [] (float d) { return juce::String (std::abs (d), 1) + " dB"; };
    auto hzT = [] (float f) { return f >= 1000 ? juce::String (f / 1000, 1) + " kHz" : juce::String (juce::roundToInt (f / 5) * 5) + " Hz"; };
    auto bars = [&R] (int flag) { juce::StringArray a; for (auto& kv : R.barFlags) if (kv.second & (1 << flag)) { if (a.size() >= 6) { a.add ("..."); break; } a.add (juce::String (kv.first)); } return a.isEmpty() ? juce::String() : juce::String::fromUTF8 (" (battute ") + a.joinIntoString (", ") + ")"; };
    const juce::String sn = styleName (R.style);
    auto peakIn = [&R] (int z, bool up) { float best = std::sqrt (zoneEdge (z) * zoneEdge (z + 1)), bv = -1e9f; for (size_t i = 0; i < R.dispHz.size(); ++i) { const float hz = R.dispHz[i]; if (hz < zoneEdge (z) || hz >= zoneEdge (z + 1)) continue; const float d = (R.disp[i] - R.ref[i]) * (up ? 1 : -1); if (d > bv) { bv = d; best = hz; } } return best; };
    const float hpf = R.f0lo > 0 ? juce::jlimit (60.0f, 160.0f, R.f0lo * 0.75f) : 80.0f;
    // ---------------- timbro
    for (int z = 0; z < NZ; ++z)
    {
        const float d = R.dev[z], tol = R.tol[z]; if (std::abs (d) < tol) continue;
        const bool up = d > 0; if (z == 0 && ! up) continue;
        const float at = peakIn (z, up), amt = juce::jlimit (1.0f, 5.0f, (std::abs (d) - tol * 0.5f) * 0.6f);
        juce::String t, x, fix;
        switch (z)
        {
            case 0: t = U ("Rimbombo"); x = U ("Sotto i 90 Hz c'e' ") + dbT (d) + U (" in piu' del normale: rumble, colpi sull'asta, plosive. Non serve a niente e mangia spazio all'808.");
                    fix = U ("Passa-alto 18-24 dB/ott a ") + hzT (hpf) + (R.f0lo > 0 ? U (" (sotto la nota piu' bassa che canti, ") + hzT (R.f0lo) + ")" : juce::String()) + "."; break;
            case 1: t = up ? U ("Voce gonfia") : U ("Voce sottile");
                    x = up ? U ("Fra 90 e 250 Hz c'e' ") + dbT (d) + U (" in piu' (picco a ") + hzT (at) + U ("): rimbomba e si impasta con 808 e cassa.") : U ("Fra 90 e 250 Hz mancano ") + dbT (d) + U (": la voce non ha petto.");
                    fix = up ? U ("Campana -") + dbT (amt) + U (" a ") + hzT (at) + U (" con Q 1; se sei molto vicino al microfono e' effetto prossimita': passa-alto un po' piu' alto o 10 cm piu' lontano.") : U ("+") + dbT (amt) + U (" a 180 Hz con Q 0.8, o una saturazione calda (Tube Box)."); break;
            case 2: t = up ? U ("Suono scatolato") : U ("Voce vuota");
                    x = up ? U ("Fra 250 e 600 Hz c'e' ") + dbT (d) + U (" in piu' (picco a ") + hzT (at) + U ("): suona chiusa, da stanza piccola.") : U ("Fra 250 e 600 Hz mancano ") + dbT (d) + U (": manca il corpo delle vocali.");
                    fix = up ? U ("Taglio -") + dbT (amt) + U (" a ") + hzT (at) + U (" con Q 1.5; se e' la stanza aiutano pannelli o una coperta dietro di te.") : U ("+") + dbT (amt) + U (" a 400 Hz con Q 1."); break;
            case 3: t = up ? U ("Voce nasale") : U ("Medi scavati");
                    x = up ? U ("Fra 600 Hz e 1.5 kHz c'e' ") + dbT (d) + U (" in piu' (picco a ") + hzT (at) + U ("): suono nasale, da telefono.") : U ("Fra 600 Hz e 1.5 kHz mancano ") + dbT (d) + U (": sui telefoni la voce sparisce.");
                    fix = up ? U ("Campana -") + dbT (amt) + U (" a ") + hzT (at) + U (" con Q 2.") : U ("+") + dbT (amt) + U (" a 1 kHz con Q 0.7."); break;
            case 4: t = up ? U ("Voce dura") : U ("Poco presente");
                    x = up ? U ("Fra 1.5 e 4.5 kHz c'e' ") + dbT (d) + U (" in piu' (picco a ") + hzT (at) + U ("): stanca l'orecchio, soprattutto in cuffia.") : U ("Fra 1.5 e 4.5 kHz mancano ") + dbT (d) + U (": le parole non escono dal beat.");
                    fix = up ? U ("-") + dbT (amt) + U (" a ") + hzT (at) + U (" con Q 2, meglio con un EQ dinamico che scende solo sui picchi.") : U ("+") + dbT (amt) + U (" a 3 kHz con Q 1 o un exciter leggero (Tube Box); se e' il beat a coprirla: Vocal Radar."); break;
            case 5: t = up ? U ("Troppo brillante") : U ("Voce spenta");
                    x = up ? U ("Fra 4.5 e 9 kHz c'e' ") + dbT (d) + U (" in piu' (picco a ") + hzT (at) + U ("): S e T pungono.") : U ("Fra 4.5 e 9 kHz mancano ") + dbT (d) + U (": consonanti spente, voce chiusa.");
                    fix = up ? U ("De-esser a ") + hzT (R.sibHz > 0 ? R.sibHz : at) + U (" e shelf -1/-2 dB a 7 kHz.") : U ("Shelf +") + dbT (amt) + U (" a 8 kHz, dopo il de-esser."); break;
            default: t = up ? U ("Troppa aria") : U ("Poca aria");
                     x = up ? U ("Sopra i 9 kHz c'e' ") + dbT (d) + U (" in piu': soffio, sibili, suono digitale.") : U ("Sopra i 9 kHz mancano ") + dbT (d) + U (": la voce non respira in alto.");
                     fix = up ? U ("Shelf -") + dbT (amt) + U (" a 12 kHz o passa-basso dolce a 17 kHz.") : U ("Shelf +") + dbT (amt) + U (" a 12 kHz con un EQ pulito (Q basso).");
        }
        add (std::abs (d) / tol, z, t + "  " + zoneRange (z), x, fix, z == 0 ? hpf : at);
    }
    for (auto& rr : R.res)
        add (rr.second / 4.0f, -1, U ("Risonanza a ") + hzT (rr.first), U ("Una frequenza stretta sporge di ") + dbT (rr.second) + U (": suono metallico o fischio che torna su ogni parola. Di solito e' la stanza o il microfono."),
             U ("Taglio stretto -") + dbT (juce::jmin (6.0f, rr.second * 0.6f)) + U (" a ") + hzT (rr.first) + U (" con Q 6-10 (Mixology EQ). Clicca qui per ascoltarla da sola."), rr.first);
    // ---------------- dinamica
    if (R.range > 0)
    {
        if (R.compState == 1) add (1.0f + (R.comp - 0.72f) * 4, -1, U ("Troppo compressa"), U ("Fra parti piano e forti solo ") + dbT (R.range) + U (", picchi a ") + dbT (R.crest) + U (" sul corpo: voce schiacciata, respiri e rumori salgono e non c'e' piu' espressione."), U ("Alza la soglia o abbassa il ratio (Studio Comp): 4-6 dB di riduzione bastano; meglio due compressori leggeri in serie che uno forte."));
        else if (R.compState == -1) add (1.0f + (0.33f - R.comp) * 4, -1, U ("Poca compressione"), U ("La voce va da piano a forte in ") + dbT (R.range) + U (" e i picchi sporgono ") + dbT (R.crest) + U (": nel beat alcune parole spariscono e altre saltano fuori."), U ("Compressore veloce (FET 76) 4:1 con 5-8 dB sui picchi, poi uno lento (opto) 2-3 dB; prima ancora clip gain sulle parole fuori livello."));
        if (R.breath > -12 && R.breath > -100) add (R.compState == 1 ? 1.4f : 1.0f, -1, U ("Respiri e rumori alti"), U ("Nelle pause dentro le frasi il livello resta a ") + dbT (R.breath) + U (" dalla voce: respiri, bocca e stanza si sentono quasi quanto le parole."), U ("Abbassa i respiri a mano (clip gain -6/-10 dB) o un expander leggero prima del compressore."));
        if (R.phraseStd > 5.0f && R.compState != -1) add (1.0f, -1, U ("Frasi a volumi diversi"), U ("Fra una frase e l'altra il volume cambia di ") + dbT (R.phraseStd) + U (" in media."), U ("Clip gain frase per frase prima della compressione, o automazione del volume."));
    }
    if (R.sib > 0.5f) add (juce::jmin (2.5f, 1.0f + (R.sib - 0.5f) / 4), 5, U ("Sibilanti forti"), U ("Le S arrivano a ") + (R.sib >= 0 ? "+" : "-") + dbT (R.sib) + U (" rispetto alle vocali") + (R.sibHz > 0 ? U (" (picco a ") + hzT (R.sibHz) + ")" : juce::String()) + bars (F_SIB) + ".",
                             U ("De-esser a ") + hzT (R.sibHz > 0 ? R.sibHz : 6500) + U (" (Mixology DE-ESS), 3-6 dB solo sulle S; exciter e shelf alti vanno dopo il de-esser."), R.sibHz);
    if (R.plosives >= 2) add (juce::jmin (2.0f, 0.8f + R.plosives / 6.0f), 0, U ("Plosive (P, B)"), juce::String (R.plosives) + U (" colpi d'aria sotto i 100 Hz") + bars (F_PLOS) + ".", U ("Passa-alto a ") + hzT (hpf) + U (" e sui colpi peggiori abbassa i primi 50 ms nel clip; in ripresa pop filter e microfono un po' di lato."), 60);
    if (R.clips > 0) add (2.5f, -1, U ("Clipping"), U ("La voce tocca 0 dB in ") + juce::String (R.clips) + U (" punti") + bars (F_CLIP) + U (": se e' gia' nella registrazione, la distorsione resta."), U ("In ripresa tieni i picchi intorno a -6 dB; se succede dopo i plugin abbassa l'uscita della catena."));
    if (R.noise > -60 && R.snr < 36) add (juce::jmin (2.0f, 1.0f + (36 - R.snr) / 12), -1, U ("Rumore di fondo"), U ("Fra le frasi resta un fondo a ") + juce::String (juce::roundToInt (R.noise)) + U (" dB (la voce sta a ") + juce::String (juce::roundToInt (R.level)) + U ("): soffio, stanza, ventola del computer."), U ("Gate o expander leggero, oppure denoise; in ripresa piu' vicino al microfono e lontano dal computer."));
    if (R.side > 20) add (1.0f, -1, U ("Voce larga"), U ("Il ") + juce::String (juce::roundToInt (R.side)) + U ("% della voce e' side: una voce principale va al centro, in mono cambia."), U ("Voce principale mono; la larghezza mettila su doppie, ad-lib e riverbero (Space, Motion)."));
    // ---------------- intonazione
    if (R.sung)
    {
        const juce::String kn = R.key >= 0 ? keyName (R.key) : juce::String();
        if (styleAutotune (R.style) && R.tight < 0.5f) add (1.6f, -1, U ("L'autotune non aggancia"), U ("Solo il ") + juce::String (juce::roundToInt (R.tight * 100)) + U ("% del cantato sta sulla nota: per lo stile ") + sn + U (" ci si aspetta l'effetto agganciato."), U ("Controlla tonalita' e scala dell'autotune") + (kn.isNotEmpty() ? U (" (stimata: ") + kn + ")" : juce::String()) + U (" e retune veloce (0-10 ms)."));
        else if (! styleAutotune (R.style) && R.tight > 0.85f) add (1.2f, -1, U ("Intonazione robotica"), U ("Il ") + juce::String (juce::roundToInt (R.tight * 100)) + U ("% del cantato sta a meno di 8 cent dalla nota: suona corretto al computer."), U ("Se non e' l'effetto voluto: retune piu' lento (20-50 ms) e humanize sulle note lunghe."));
        if (R.offNotes >= 3 && R.offRatio > 0.1f) add (juce::jmin (2.5f, 1.0f + R.offRatio * 5), -1, U ("Note calanti o crescenti"), juce::String (R.offNotes) + U (" note tenute su ") + juce::String (R.notes) + U (" sono fuori di ") + juce::String (juce::roundToInt (R.offCents)) + U (" cent in media") + bars (F_STONATA) + ".", U ("Correggi solo quelle note (Melodyne o autotune su quella frase) o rifai le frasi; il resto lascialo naturale."));
        if (R.outScale >= 3 && R.key >= 0) add (0.8f, -1, U ("Note fuori scala"), juce::String (R.outScale) + U (" note tenute non sono in ") + kn + U (": possono essere volute (interscambio modale), ma controllale."), U ("Se non sono volute correggile, o imposta la scala giusta nell'autotune."));
    }
    // ---------------- tempo
    if (R.onsets >= 12)
    {
        if (R.tTight > 0.6f) add (1.0f, -1, U ("Timing a griglia"), U ("Il ") + juce::String (juce::roundToInt (R.tTight * 100)) + U ("% delle sillabe cade a meno di 6 ms dalla griglia: suona quantizzato."), U ("Lascia 10-20 ms di gioco: in tempo le sillabe accentate, libere le altre."));
        if (R.tAbs > 35) add (juce::jmin (2.5f, 1.0f + (R.tAbs - 35) / 20), -1, U ("Fuori tempo"), U ("Le sillabe sono in media a ") + juce::String (juce::roundToInt (R.tAbs)) + U (" ms dalla griglia") + bars (F_TEMPO) + ".", U ("Rifai o sposta a mano quelle frasi (warp sulle sillabe accentate): meglio un taglio per parola che quantizzare tutto."));
        if (R.tMean > 25) add (1.0f, -1, U ("Sempre in ritardo"), U ("In media ") + juce::String (juce::roundToInt (R.tMean)) + U (" ms dietro il beat: rilassato va bene, oltre i 30 ms sembra lento."), U ("Sposta tutta la traccia avanti di ") + juce::String (juce::roundToInt (R.tMean * 0.5f)) + U (" ms (ritardo negativo della traccia)."));
        else if (R.tMean < -20) add (1.0f, -1, U ("Sempre in anticipo"), U ("In media ") + juce::String (juce::roundToInt (-R.tMean)) + U (" ms davanti al beat: suona di corsa."), U ("Sposta tutta la traccia indietro di ") + juce::String (juce::roundToInt (-R.tMean * 0.5f)) + U (" ms."));
    }
    std::sort (R.advice.begin(), R.advice.end(), [] (const Advice& a, const Advice& b) { return a.sev > b.sev; });
    if (R.advice.empty()) R.summary = U ("Voce ") + sn + U (": niente di importante da sistemare.");
    else { juce::StringArray a; for (size_t i = 0; i < R.advice.size() && i < 3; ++i) { auto t = R.advice[i].key(); a.add (t.substring (0, 1).toLowerCase() + t.substring (1)); } R.summary = U ("Voce ") + sn + ": " + a.joinIntoString (", ") + "."; }
}
}
