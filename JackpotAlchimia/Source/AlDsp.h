#pragma once
// JACKPOT ALCHIMIA: motori nuovi (warp, ritmo, filtri, risonanze, colore).
// Tutti lavorano su L/R in place con i comandi normalizzati 0..1 (convertiti con la loro scheda PSpec).
#include "MixModules.h"

namespace alc
{
using jpre::PSpec;
using jmx::Ctx;
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

class Fx
{
public:
    virtual ~Fx() = default;
    virtual void prepare (double sr, int maxBlock) = 0;
    virtual void process (float* L, float* R, int n, const float* v, const Ctx& c) = 0;
    virtual int latency (const float*) const { return 0; }
    const std::vector<PSpec>* spec = nullptr;
    float rv (const float* v, int i) const { return jpre::specReal ((*spec)[(size_t) i], v[i]); }
};

// anello stereo con lettura frazionaria (Hermite)
struct Ring
{
    std::vector<float> l, r; int size = 1, w = 0;
    void prepare (int n) { size = juce::nextPowerOfTwo (juce::jmax (16, n)); l.assign ((size_t) size, 0); r.assign ((size_t) size, 0); w = 0; }
    void clear() { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); }
    void push (float a, float b) { l[(size_t) w] = a; r[(size_t) w] = b; w = (w + 1) & (size - 1); }
    static float herm (const std::vector<float>& x, int sz, double pos)
    {
        const int i = (int) std::floor (pos); const float t = (float) (pos - i);
        auto at = [&] (int k) { return x[(size_t) (k & (sz - 1))]; };
        const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }
    // pos assoluta (in campioni scritti, puo' essere frazionaria e "indietro" rispetto a w)
    float rl (double pos) const { return herm (l, size, pos); }
    float rr (double pos) const { return herm (r, size, pos); }
};
struct Svf   // filtro di stato TPT
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    // modo: 0 LP, 1 BP, 2 HP, 3 NOTCH
    float run (float x, float g, float k, int mode)
    {
        const float a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        switch (mode) { case 0: return v2; case 1: return v1; case 2: return x - k * v1 - v2; default: return x - k * v1; }
    }
};
inline float onePole (float& z, float x, float a) { z += a * (x - z); return z; }
inline double divBeats (int i) { static const double d[] = { 0.125, 1.0 / 6, 0.25, 0.375, 1.0 / 3, 0.5, 0.75, 2.0 / 3, 1.0, 1.5, 2.0, 3.0, 4.0 }; return d[juce::jlimit (0, 12, i)]; }   // come jmx::divNames
struct Clock   // posizione in battiti: dal DAW se suona, altrimenti interna
{
    double beat = 0;
    double at (const Ctx& c, int i, double sr) const { return (c.playing ? c.ppq : beat) + i / sr * c.bpm / 60.0; }
    void advance (const Ctx& c, int n, double sr) { beat = (c.playing ? c.ppq : beat) + n / sr * c.bpm / 60.0; }
};

// ------------------------------------------------------------------ pitch shifter a due teste (grana regolabile)
struct Shifter
{
    Ring buf; double sr = 48000, ph = 0; float win = 2400;
    void prepare (double s) { sr = s; buf.prepare ((int) (s * 0.6)); ph = 0; }
    void clear() { buf.clear(); ph = 0; }
    // ratio: velocita' di lettura (0.5 = un'ottava sotto). grainMs: lunghezza della finestra
    void run (float inL, float inR, float& outL, float& outR, float ratio, float grainMs)
    {
        buf.push (inL, inR); win = juce::jlimit (256.0f, (float) (sr * 0.25), grainMs * 0.001f * (float) sr);
        ph += (1.0 - ratio) / win; ph -= std::floor (ph);
        float a = 0, b = 0;
        for (int h = 0; h < 2; ++h)
        {
            double p = ph + h * 0.5; p -= std::floor (p);
            const double d = 4 + p * win; const float g = std::sin ((float) p * juce::MathConstants<float>::pi);
            const double pos = buf.w - d; a += buf.rl (pos) * g * g; b += buf.rr (pos) * g * g;
        }
        outL = a; outR = b;
    }
};

// ------------------------------------------------------------------ GRANI: nuvola granulare
class Grains : public Fx
{
    Ring buf; double sr = 48000; juce::Random rnd { 11 }; int untilNext = 0; float fbL = 0, fbR = 0;
    struct G { bool on = false; double pos = 0, step = 1; int age = 0, len = 1; float pl = 1, pr = 1; } g[48];
public:
    void prepare (double s, int) override { sr = s; buf.prepare ((int) (s * 4.2)); for (auto& x : g) x.on = false; untilNext = 0; fbL = fbR = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        const float sizeMs = rv (v, 0), dens = rv (v, 1), semi = rv (v, 2), spray = rv (v, 3), rev = rv (v, 4), spread = rv (v, 6), fb = rv (v, 7), oct = rv (v, 8);
        const bool freeze = rv (v, 5) > 0.5f;
        const int len = juce::jmax (64, (int) (sizeMs * 0.001f * sr)); const double interval = sr / juce::jmax (0.5f, dens);
        for (int i = 0; i < n; ++i)
        {
            if (! freeze) buf.push (L[i] + fbL * fb, R[i] + fbR * fb);
            if (--untilNext <= 0)
            {
                untilNext = (int) (interval * (0.6 + 0.8 * rnd.nextFloat()));
                for (auto& x : g) if (! x.on)
                {
                    float st = semi; if (oct > 0 && rnd.nextFloat() < oct) st += rnd.nextBool() ? 12.0f : -12.0f;
                    const double r = std::pow (2.0, st / 12.0); const bool back = rnd.nextFloat() < rev;
                    const double look = len * juce::jmax (1.0, r) + 64 + spray * rnd.nextFloat() * sr * 1.5;
                    x.on = true; x.len = len; x.age = 0; x.step = back ? -r : r;
                    x.pos = buf.w - look + (back ? len * r : 0.0);
                    const float pan = 0.5f + (rnd.nextFloat() - 0.5f) * spread; x.pl = std::cos (pan * 1.5708f) * 1.41f; x.pr = std::sin (pan * 1.5708f) * 1.41f;
                    break;
                }
            }
            float a = 0, b = 0;
            for (auto& x : g) if (x.on)
            {
                const float t = (float) x.age / x.len, w = 0.5f - 0.5f * std::cos (kTwoPi * t);
                const float sl = buf.rl (x.pos), sr2 = buf.rr (x.pos);
                a += (sl * 0.7f + sr2 * 0.3f) * w * x.pl; b += (sr2 * 0.7f + sl * 0.3f) * w * x.pr;
                x.pos += x.step; if (++x.age >= x.len) x.on = false;
            }
            const float norm = 1.0f / std::sqrt (juce::jmax (1.0f, dens * sizeMs * 0.001f));
            a *= norm; b *= norm; fbL = a; fbR = b;
            L[i] = a; R[i] = b;
        }
    }
};

// ------------------------------------------------------------------ PITCH, MEZZA VELOCITA', OTTAVE
class Pitch : public Fx
{
    Shifter sh; double sr = 48000;
public:
    void prepare (double s, int) override { sr = s; sh.prepare (s); }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        const float ratio = std::pow (2.0f, (rv (v, 0) + rv (v, 1) / 100.0f) / 12.0f), grain = rv (v, 2);
        for (int i = 0; i < n; ++i) sh.run (L[i], R[i], L[i], R[i], ratio, grain);
    }
};
class HalfSpeed : public Fx
{
    Shifter sh; double sr = 48000; float lpL = 0, lpR = 0; double wph = 0; Svf hpL, hpR;
public:
    void prepare (double s, int) override { sr = s; sh.prepare (s); lpL = lpR = 0; wph = 0; hpL.reset(); hpR.reset(); }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        const float speed = rv (v, 0), tone = rv (v, 1), wow = rv (v, 2), grain = rv (v, 3);
        const float a = 1 - std::exp (-kTwoPi * tone / (float) sr); const float g = std::tan (juce::MathConstants<float>::pi * 30.0f / (float) sr);
        for (int i = 0; i < n; ++i)
        {
            wph += (0.55 + 0.25 * std::sin (wph * 0.0001)) / sr; const float wv = 1 + wow * 0.012f * std::sin (kTwoPi * (float) wph);
            float a1, b1; sh.run (L[i], R[i], a1, b1, speed * wv, grain);
            a1 = onePole (lpL, a1, a); b1 = onePole (lpR, b1, a);
            L[i] = hpL.run (a1, g, 1.4f, 2); R[i] = hpR.run (b1, g, 1.4f, 2);
        }
    }
};
class Octaves : public Fx   // manda: solo le ottave aggiunte
{
    Shifter s1, s2, s3, s4; double sr = 48000; float lp[2] {};
public:
    void prepare (double s, int) override { sr = s; for (auto* x : { &s1, &s2, &s3, &s4 }) x->prepare (s); lp[0] = lp[1] = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        const float sub2 = rv (v, 0), sub = rv (v, 1), up = rv (v, 2), fifth = rv (v, 3), tone = rv (v, 4);
        const float a = 1 - std::exp (-kTwoPi * tone / (float) sr);
        for (int i = 0; i < n; ++i)
        {
            float a1, b1, a2, b2, a3, b3, a4, b4; const float x = L[i], y = R[i];
            s1.run (x, y, a1, b1, 0.25f, 90); s2.run (x, y, a2, b2, 0.5f, 70); s3.run (x, y, a3, b3, 2.0f, 45); s4.run (x, y, a4, b4, 1.4983f, 50);
            const float l = a1 * sub2 + a2 * sub + a3 * up + a4 * fifth, r = b1 * sub2 + b2 * sub + b3 * up + b4 * fifth;
            L[i] = onePole (lp[0], l, a); R[i] = onePole (lp[1], r, a);
        }
    }
};

// ------------------------------------------------------------------ RETRO: pezzi a tempo suonati al contrario
class Reverse : public Fx   // manda
{
    Ring buf; double sr = 48000; int len = 0, pos = 0; juce::int64 seg0 = 0; std::vector<float> fbk; float fbL = 0, fbR = 0; juce::int64 written = 0;
public:
    void prepare (double s, int) override { sr = s; buf.prepare ((int) (s * 8.5)); len = 0; pos = 0; written = 0; fbL = fbR = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override
    {
        static const double div[] = { 0.25, 0.5, 1.0, 2.0, 4.0 };
        const double beats = div[(int) rv (v, 0)]; const float fb = rv (v, 1), smooth = rv (v, 2);
        const int want = juce::jlimit (512, buf.size / 2 - 16, (int) (beats * 60.0 / juce::jmax (30.0, c.bpm) * sr));
        if (len == 0) { len = want; pos = 0; }
        const int fade = juce::jmax (32, (int) (len * (0.01f + 0.25f * smooth)));
        for (int i = 0; i < n; ++i)
        {
            buf.push (L[i] + fbL * fb, R[i] + fbR * fb); ++written;
            if (pos >= len) { pos = 0; len = want; }
            // si legge il segmento precedente (gia' registrato) dall'ultimo campione al primo
            const double rp = (double) (buf.w - 1 - pos) - pos - 1;   // fine del segmento precedente meno pos
            float g = 1; if (pos < fade) g = (float) pos / fade; else if (pos > len - fade) g = (float) (len - pos) / fade;
            float a = 0, b = 0; if (written > 2 * len) { a = buf.rl (rp) * g; b = buf.rr (rp) * g; }
            fbL = a; fbR = b; L[i] = a; R[i] = b; ++pos;
        }
    }
};

// ------------------------------------------------------------------ STUTTER: ripete il pezzo appena suonato a tempo
class Stutter : public Fx
{
    Ring buf; double sr = 48000; Clock clk; juce::Random rnd { 5 }; double lastStep = -1;
    bool rep = false; double phase = 0; int sliceLen = 1, t = 0, spanLen = 1, count = 0; juce::int64 start = 0; float rate = 1, gain = 1, mixG = 0;
public:
    void prepare (double s, int) override { sr = s; buf.prepare ((int) (s * 6)); rep = false; lastStep = -1; mixG = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override
    {
        static const double divs[] = { 1.0, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125, 1.0 / 16 };
        static const double spans[] = { 0.5, 1.0, 2.0, 4.0 };
        const double dv = divs[(int) rv (v, 0)]; const float prob = rv (v, 1); const double span = spans[(int) rv (v, 2)];
        const float ramp = rv (v, 3), decay = rv (v, 4), gate = rv (v, 5);
        const double spb = 60.0 / juce::jmax (30.0, c.bpm) * sr;
        for (int i = 0; i < n; ++i)
        {
            const double b = clk.at (c, i, sr);
            buf.push (L[i], R[i]);
            const double step = std::floor (b / span);   // si decide all'inizio di ogni blocco SPAN
            if (step != lastStep) { lastStep = step; if (rnd.nextFloat() < prob) { rep = true; start = buf.w - 1; sliceLen = juce::jmax (64, (int) (dv * spb)); spanLen = (int) (span * spb); t = 0; phase = 0; count = 0; gain = 1; rate = 1; } else rep = false; }
            float a = L[i], bb = R[i];
            const float want = rep && t >= sliceLen ? 1.0f : 0.0f; mixG += (want - mixG) * 0.02f;
            if (rep)
            {
                if (t >= sliceLen && t < spanLen)
                {
                    const double prog = (double) (t - sliceLen) / juce::jmax (1, spanLen - sliceLen);
                    rate = std::pow (2.0f, ramp * (float) prog / 12.0f);
                    const double ph = std::fmod (phase, (double) sliceLen); const int k = (int) (phase / sliceLen);
                    if (k != count) { count = k; gain *= (1 - decay * 0.5f); }
                    const double edge = juce::jmin (ph, sliceLen * (double) gate - ph); float w = (float) juce::jlimit (0.0, 1.0, edge / (0.002 * sr));
                    if (ph > sliceLen * gate) w = 0;
                    const double p = (double) start + ph; a = buf.rl (p) * w * gain; bb = buf.rr (p) * w * gain;
                    phase += rate;
                }
                if (++t >= spanLen) rep = false;
            }
            L[i] = L[i] + (a - L[i]) * mixG; R[i] = R[i] + (bb - R[i]) * mixG;
        }
        clk.advance (c, n, sr);
    }
};

// ------------------------------------------------------------------ STOP: frena il nastro (FRENO e' perfetto su una macro)
class TapeStop : public Fx
{
    Ring buf; double sr = 48000, rp = 0, rate = 1; Clock clk; float xf = 0; bool lagging = false; float lpL = 0, lpR = 0;
public:
    void prepare (double s, int) override { sr = s; buf.prepare ((int) (s * 8)); rp = 0; rate = 1; xf = 0; lagging = false; }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override
    {
        const float brake = rv (v, 0), curve = rv (v, 1); const int autoMode = (int) rv (v, 2); const float speedMs = rv (v, 3);
        static const double every[] = { 0, 1, 2, 4, 8 };
        const double k = 1.0 - std::exp (-1.0 / (speedMs * 0.001 * sr));
        for (int i = 0; i < n; ++i)
        {
            buf.push (L[i], R[i]);
            float target = brake;
            if (autoMode > 0) { const double bars = every[autoMode] * 4, b = std::fmod (clk.at (c, i, sr), bars); if (b > bars - 1) target = juce::jmax (target, (float) ((b - (bars - 1)))); }
            const double want = std::pow (1.0 - juce::jlimit (0.0f, 1.0f, target), 1.0 + curve * 2);
            rate += (want - rate) * k;
            if (rate < 0.999) { if (! lagging) { lagging = true; rp = buf.w - 1; } rp += rate; }
            else if (lagging) { rp += 1; xf += 1.0f / (0.03f * (float) sr); if (xf >= 1) { lagging = false; xf = 0; } }
            if (lagging)
            {
                const float a2 = 1 - std::exp (-kTwoPi * (float) (200 + 18000 * rate) / (float) sr);
                const float a = onePole (lpL, buf.rl (rp), a2), b = onePole (lpR, buf.rr (rp), a2);
                const float g = (float) juce::jmin (1.0, rate * 4 + 0.0);
                L[i] = (a * g) * (1 - xf) + L[i] * xf; R[i] = (b * g) * (1 - xf) + R[i] * xf;
            }
        }
        clk.advance (c, n, sr);
    }
};

// ------------------------------------------------------------------ GATE RITMICO e POMPA
class TranceGate : public Fx
{
    double sr = 48000; Clock clk; float env = 1;
public:
    static const juce::StringArray& patterns() { static const juce::StringArray p { "DRITTO", "OFFBEAT", "TERZINE", "GALOPPO", "TRAP 1", "TRAP 2", "SPEZZATO", "HOUSE", "STUTTER", "SINCOPE", "RARO", "TRENO" }; return p; }
    static juce::uint16 bits (int i) { static const juce::uint16 b[] = { 0xFFFF, 0xAAAA, 0xDB6D, 0xB6DB, 0x9249, 0xB5AD, 0x8C63, 0xEEEE, 0xF0F0, 0x4924, 0x8421, 0xFDFD }; return b[juce::jlimit (0, 11, i)]; }
    void prepare (double s, int) override { sr = s; env = 1; }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override
    {
        const int pat = (int) rv (v, 0); static const double divs[] = { 0.125, 0.25, 0.5 };
        const double dv = divs[(int) rv (v, 1)]; const float shape = rv (v, 2), depth = rv (v, 3), swing = rv (v, 4), width = rv (v, 5);
        const auto bitsV = bits (pat); const float k = 1 - std::exp (-1.0f / ((0.0008f + shape * 0.03f) * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            const double b = clk.at (c, i, sr) / dv; double st = std::floor (b), fr = b - st;
            if (((int) st & 1) && swing > 0) { fr = (fr - swing * 0.33) / (1 - swing * 0.33); }
            const int idx = ((int) st) & 15; const bool on = ((bitsV >> (15 - idx)) & 1) && fr >= 0 && fr < width;
            env += ((on ? 1.0f : 0.0f) - env) * k;
            const float g = 1 - depth * (1 - env); L[i] *= g; R[i] *= g;
        }
        clk.advance (c, n, sr);
    }
};
class Pump : public Fx
{
    double sr = 48000; Clock clk;
public:
    void prepare (double s, int) override { sr = s; }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override
    {
        static const double divs[] = { 0.5, 1.0, 2.0, 4.0 };
        const double dv = divs[(int) rv (v, 0)]; const float depth = rv (v, 1), curve = rv (v, 2), hold = rv (v, 3);
        for (int i = 0; i < n; ++i)
        {
            const double ph = std::fmod (clk.at (c, i, sr) / dv, 1.0);
            const double x = ph < hold * 0.3 ? 0.0 : (ph - hold * 0.3) / (1 - hold * 0.3);
            const float shapeV = (float) std::pow (x, 0.3 + curve * 2.2);
            const float g = 1 - depth * (1 - shapeV); L[i] *= g; R[i] *= g;
        }
        clk.advance (c, n, sr);
    }
};

// ------------------------------------------------------------------ FILTRO VIVO: filtro con LFO a tempo e inviluppo
class LiveFilter : public Fx
{
    double sr = 48000; Clock clk; Svf f[2][2]; float envF = 0, hold = 0; juce::Random rnd { 3 }; double lastSeg = -1; float rndV = 0, rndS = 0;
public:
    void prepare (double s, int) override { sr = s; for (auto& a : f) for (auto& b : a) b.reset(); envF = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override
    {
        const int mode = (int) rv (v, 0); const float freq = rv (v, 1), res = rv (v, 2); const int rate = (int) rv (v, 3); const float depth = rv (v, 4); const int shape = (int) rv (v, 5);
        const float envAmt = rv (v, 6), drive = rv (v, 7), stereo = rv (v, 8); const bool steep = rv (v, 9) > 0.5f;
        static const double rb[] = { 0, 16, 8, 4, 2, 1, 0.5, 0.25 };
        const float k = 2.0f - 1.96f * res; const float ea = 1 - std::exp (-1.0f / (0.005f * (float) sr)), er = 1 - std::exp (-1.0f / (0.15f * (float) sr));
        const float dg = 1 + drive * 6;
        for (int i = 0; i < n; ++i)
        {
            const float m = std::abs (0.5f * (L[i] + R[i])); envF += (m > envF ? ea : er) * (m - envF);
            float lfo[2] = { 0, 0 };
            if (rate > 0)
            {
                const double ph = clk.at (c, i, sr) / rb[rate];
                for (int ch = 0; ch < 2; ++ch)
                {
                    double p = ph + (ch ? stereo / 360.0 : 0.0); p -= std::floor (p); float x = 0;
                    switch (shape) { case 0: x = std::sin (kTwoPi * (float) p); break; case 1: x = (float) (4 * std::abs (p - 0.5) - 1); break; case 2: x = (float) (1 - 2 * p); break; case 3: x = p < 0.5 ? 1.0f : -1.0f; break;
                        default: { const double seg = std::floor (ph); if (seg != lastSeg) { lastSeg = seg; rndS = rndV; rndV = rnd.nextFloat() * 2 - 1; } x = rndS + (rndV - rndS) * (float) juce::jmin (1.0, p * 8); } }
                    lfo[ch] = x;
                }
            }
            const float envOct = envAmt * juce::jlimit (0.0f, 1.0f, envF * 4) * 4;
            for (int ch = 0; ch < 2; ++ch)
            {
                const float fc = juce::jlimit (25.0f, 0.45f * (float) sr, freq * std::pow (2.0f, lfo[ch] * depth * 4 + envOct));
                const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
                float x = (ch ? R[i] : L[i]); if (drive > 0) x = std::tanh (x * dg) / std::sqrt (dg);
                float y = f[ch][0].run (x, g, k, mode); if (steep) y = f[ch][1].run (y, g, 1.41f, mode);
                (ch ? R[i] : L[i]) = y;
            }
        }
        clk.advance (c, n, sr);
    }
};

// ------------------------------------------------------------------ BIT, VINILE, ANELLO
class Bits : public Fx
{
    double sr = 48000; float hl = 0, hr = 0, cnt = 0; juce::Random rnd { 9 }; float lp[2] {};
public:
    void prepare (double s, int) override { sr = s; cnt = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        const float bits = rv (v, 0), rate = rv (v, 1), jit = rv (v, 2), drive = rv (v, 3); const bool smooth = rv (v, 4) > 0.5f;
        const float q = std::pow (2.0f, bits - 1); const float step = rate / (float) sr; const float a = 1 - std::exp (-kTwoPi * rate * 0.45f / (float) sr); const float dg = 1 + drive * 8;
        for (int i = 0; i < n; ++i)
        {
            cnt += step * (1 + jit * (rnd.nextFloat() - 0.5f));
            if (cnt >= 1) { cnt -= std::floor (cnt); float x = L[i], y = R[i]; if (drive > 0) { x = std::tanh (x * dg); y = std::tanh (y * dg); } hl = std::round (x * q) / q; hr = std::round (y * q) / q; }
            L[i] = smooth ? onePole (lp[0], hl, a) : hl; R[i] = smooth ? onePole (lp[1], hr, a) : hr;
        }
    }
};
class Vinyl : public Fx
{
    double sr = 48000; juce::Random rnd { 21 }; Svf hp[2], lp[2]; double wph = 0; Ring buf; float crk = 0, crkEnv = 0, hiss[2] {};
public:
    void prepare (double s, int) override { sr = s; buf.prepare ((int) (s * 0.05)); for (auto& x : hp) x.reset(); for (auto& x : lp) x.reset(); }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        const float crackle = rv (v, 0), hissA = rv (v, 1), wow = rv (v, 2), age = rv (v, 3); const int rpm = (int) rv (v, 4);
        const float lo = 30 + age * 250, hi = 16000 - age * 12500; const float gh = std::tan (juce::MathConstants<float>::pi * lo / (float) sr), gl = std::tan (juce::MathConstants<float>::pi * hi / (float) sr);
        const float wowHz = rpm == 0 ? 0.55f : rpm == 1 ? 0.75f : 1.3f;
        for (int i = 0; i < n; ++i)
        {
            buf.push (L[i], R[i]); wph += wowHz / sr;
            const double d = 30 + wow * 0.0025 * sr * (1 + std::sin (kTwoPi * wph)) * 0.5;
            float a = wow > 0 ? buf.rl (buf.w - d) : L[i], b = wow > 0 ? buf.rr (buf.w - d) : R[i];
            a = lp[0].run (hp[0].run (a, gh, 1.4f, 2), gl, 1.2f, 0); b = lp[1].run (hp[1].run (b, gh, 1.4f, 2), gl, 1.2f, 0);
            if (rnd.nextFloat() < crackle * crackle * 0.0012f) crkEnv = 0.2f + rnd.nextFloat() * 0.8f;
            crk = crkEnv * (rnd.nextFloat() * 2 - 1); crkEnv *= 0.6f;
            for (auto& h : hiss) h += 0.25f * ((rnd.nextFloat() * 2 - 1) - h);
            a += crk * 0.35f + hiss[0] * hissA * 0.02f; b += crk * 0.3f + hiss[1] * hissA * 0.02f;
            L[i] = a; R[i] = b;
        }
    }
};
class RingShift : public Fx
{
    double sr = 48000, ph = 0; Clock clk;
    // trasformata di Hilbert con due catene di passa-tutto (coefficienti di Olli Niemitalo)
    struct AP { float a, x1 = 0, x2 = 0, y1 = 0, y2 = 0; float run (float x) { const float y = a * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } };
    struct Hil { AP i[4] { { 0.6923878f }, { 0.9360654322959f }, { 0.9882295226860f }, { 0.9987488452737f } }, q[4] { { 0.4021921162426f }, { 0.8561710882420f }, { 0.9722909545651f }, { 0.9952884791278f } }; float dly = 0;
        void run (float x, float& re, float& im) { float a = x, b = x; for (auto& f : i) a = f.run (a); for (auto& f : q) b = f.run (b); re = dly; dly = a; im = b; } } h[2];
public:
    void prepare (double s, int) override { sr = s; ph = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        const int mode = (int) rv (v, 0); const float fq = rv (v, 1), spread = rv (v, 2), lfoD = rv (v, 3), lfoR = rv (v, 4);
        for (int i = 0; i < n; ++i)
        {
            const float f = fq * std::pow (2.0f, lfoD * std::sin (kTwoPi * (float) std::fmod (clk.beat + i / sr * lfoR, 1.0)));
            ph += f / sr; ph -= std::floor (ph);
            for (int c = 0; c < 2; ++c)
            {
                const float p = kTwoPi * (float) ph + (c ? spread * 3.1416f : 0.0f); float& x = c ? R[i] : L[i];
                if (mode == 0) x *= std::sin (p);
                else { float re, im; h[c].run (x, re, im); x = re * std::cos (p) - im * std::sin (p) * (mode == 1 ? 1.0f : -1.0f); }
            }
        }
        clk.beat += n / sr * lfoR;
    }
};

// ------------------------------------------------------------------ RISUONATORE: pettini accordati nella tonalita'
class Resonator : public Fx   // manda
{
    double sr = 48000; Ring buf; float damp[6][2] {};
public:
    static const juce::StringArray& notes() { static const juce::StringArray n { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" }; return n; }
    static const juce::StringArray& chords() { static const juce::StringArray n { "NOTA", "QUINTA", "MINORE", "MAGGIORE", "MIN 7", "MAJ 7", "SUS 2", "OTTAVE" }; return n; }
    void prepare (double s, int) override { sr = s; buf.prepare ((int) (s * 0.1)); for (auto& d : damp) d[0] = d[1] = 0; }
    void process (float* L, float* R, int n, const float* v, const Ctx&) override
    {
        static const int ch[8][4] = { { 0, 12, 24, -1 }, { 0, 7, 12, 19 }, { 0, 3, 7, 12 }, { 0, 4, 7, 12 }, { 0, 3, 7, 10 }, { 0, 4, 7, 11 }, { 0, 2, 7, 12 }, { -12, 0, 12, 24 } };
        const int note = (int) rv (v, 0), chord = (int) rv (v, 1); const float decay = rv (v, 2), tone = rv (v, 3); const int oct = (int) rv (v, 4) - 1;
        const float a = 1 - std::exp (-kTwoPi * tone / (float) sr);
        double dly[4]; float fb[4]; int nv = 0;
        for (int k = 0; k < 4; ++k) { const int st = ch[chord][k]; if (st == -1) continue; const double f = 440.0 * std::pow (2.0, (48 + note + oct * 12 + st - 69) / 12.0); dly[nv] = sr / f; fb[nv] = std::pow (0.001f, (float) (1.0 / f) / (0.1f + decay * 4.0f)); ++nv; }
        // un pettine per voce: y = x + fb * lp(y[t - d])
        for (int i = 0; i < n; ++i)
        {
            float outL = 0, outR = 0;
            for (int k = 0; k < nv; ++k)
            {
                // ogni voce ha il suo anello (riuso dello stesso buffer con offset: si tiene un anello per voce)
                const float nrm = (1 - fb[k]) * 1.5f;   // il pettine alla risonanza guadagna 1/(1-fb)
                outL += combs[k].run (L[i], dly[k], fb[k], a, damp[k][0], 0) * nrm;
                outR += combs[k].run (R[i], dly[k] * 1.003, fb[k], a, damp[k][1], 1) * nrm;
            }
            const float vn = 1.0f / std::sqrt ((float) juce::jmax (1, nv)); L[i] = outL * vn; R[i] = outR * vn;
        }
    }
private:
    struct Comb { std::vector<float> b[2]; int w[2] { 0, 0 }; int sz = 8192;
        float run (float x, double d, float g, float a, float& z, int c)
        {
            if (b[c].empty()) b[c].assign ((size_t) sz, 0.0f);
            const double rp = w[c] - d; const int i0 = (int) std::floor (rp); const float t = (float) (rp - i0);
            const float y = b[c][(size_t) (i0 & (sz - 1))] * (1 - t) + b[c][(size_t) ((i0 + 1) & (sz - 1))] * t;
            z += a * (y - z); const float o = x + g * z; b[c][(size_t) w[c]] = juce::jlimit (-4.0f, 4.0f, o); w[c] = (w[c] + 1) & (sz - 1); return y; } } combs[4];
};

// ------------------------------------------------------------------ AUTOPAN
class AutoPan : public Fx
{
    double sr = 48000; Clock clk;
public:
    void prepare (double s, int) override { sr = s; }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override
    {
        static const double rb[] = { 8, 4, 2, 1, 0.5, 0.25, 0.125 };
        const double per = rb[(int) rv (v, 0)]; const float depth = rv (v, 1); const int shape = (int) rv (v, 2); const float dark = rv (v, 3);
        for (int i = 0; i < n; ++i)
        {
            double p = clk.at (c, i, sr) / per; p -= std::floor (p);
            float x = shape == 0 ? std::sin (kTwoPi * (float) p) : shape == 1 ? (float) (4 * std::abs (p - 0.5) - 1) : (p < 0.5 ? 1.0f : -1.0f);
            const float pan = 0.5f + 0.5f * x * depth; const float gl = std::cos (pan * 1.5708f) * 1.414f, gr = std::sin (pan * 1.5708f) * 1.414f;
            const float m = 0.5f * (L[i] + R[i]); const float l = L[i] * (1 - depth) + m * depth, r = R[i] * (1 - depth) + m * depth;
            L[i] = l * (1 - dark * (1 - gl) * 0.5f) * gl; R[i] = r * gr;
        }
        clk.advance (c, n, sr);
    }
};
}
