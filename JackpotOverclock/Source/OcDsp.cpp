#include "OcDsp.h"

namespace joc
{
namespace
{
constexpr double SR = 44100.0, TWO_PI = 6.283185307179586;
inline float envx (double t, double dec) { return (float) std::exp (-t * 4.6 / juce::jmax (0.004, dec)); }
inline float sqw (double ph) { return std::fmod (ph, 1.0) < 0.5 ? 1.0f : -1.0f; }
inline float crush (float x, float bits) { const float q = std::pow (2.0f, bits - 1); return std::round (x * q) / q; }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }

struct Out
{
    std::vector<float> L, R; explicit Out (double sec) : L ((size_t) (juce::jlimit (0.03, 6.0, sec) * SR), 0.0f), R (L.size(), 0.0f) {}
    int n() const { return (int) L.size(); }
    void put (int i, float v, float width = 0.0f, float side = 0.0f) { L[(size_t) i] = v + side * width; R[(size_t) i] = v - side * width; }
};
}

int variantCount (int t)
{
    static const int n[] = { 4, 4, 4, 3, 4, 4, 5, 5, 1 };
    return n[juce::jlimit (0, kTracks - 1, t)];
}
const char* variantName (int t, int v)
{
    static const char* n[kTracks][5] = {
        { "INDUSTRIAL", "FM PUNCH", "GLITCH KICK", "HARD TECHNO", "" },
        { "SUB 808", "RAGE 808", "REESE 808", "DIVE 808", "" },
        { "CHROME", "LASER", "CRUSHED", "METAL PIPE", "" },
        { "NEON CLAP", "DIGITAL CLAP", "CYBER SNAP", "", "" },
        { "FM HAT", "SQUARE HAT", "BIT HAT", "TICK", "" },
        { "FM OPEN", "SQUARE OPEN", "BIT OPEN", "SIZZLE", "" },
        { "ZAP", "BLIP", "METAL TOM", "GLITCH RIM", "CYBER BELL" },
        { "IMPACT", "RISER", "DOWNLIFTER", "GLITCH BURST", "SIRENA" },
        { "303", "", "", "", "" } };
    return n[juce::jlimit (0, kTracks - 1, t)][juce::jlimit (0, 4, v)];
}
juce::String descName (const CyDesc& d) { return juce::String (variantName (d.track, d.variant)) + " " + juce::String (d.seed % 100).paddedLeft ('0', 2); }
juce::String descToString (const CyDesc& d)
{
    juce::String s; s << "cy:" << d.track << ":" << d.variant << ":" << d.seed; for (auto v : d.p) s << ":" << juce::String (v, 4); return s;
}
bool descFromString (const juce::String& s, CyDesc& d)
{
    if (! s.startsWith ("cy:")) return false;
    auto t = juce::StringArray::fromTokens (s.substring (3), ":", ""); if (t.size() < 9) return false;
    d.track = t[0].getIntValue(); d.variant = t[1].getIntValue(); d.seed = t[2].getIntValue(); for (int i = 0; i < 6; ++i) d.p[i] = t[3 + i].getFloatValue();
    return true;
}
CyDesc randomDesc (int t, juce::Random& r)
{
    CyDesc d; d.track = t; d.variant = r.nextInt (variantCount (t)); d.seed = 1 + r.nextInt (9999);
    for (auto& v : d.p) v = 0.15f + r.nextFloat() * 0.7f;
    return d;
}
CyDesc defaultDesc (int t)
{
    CyDesc d; d.track = t; d.variant = 0; d.seed = 10 + t;
    return d;
}

static SamplePtr finish (Out& o, const CyDesc& d, float targetDb)
{
    const int n = o.n(); float pk = 0; for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (o.L[(size_t) i]), std::abs (o.R[(size_t) i]));
    float k = pk > 1e-6f ? 0.92f / pk : 1.0f;
    {   // livello percepito (primi 300 ms) verso un bersaglio per tipo
        const int m = juce::jmin (n, (int) (SR * 0.3)); double e = 0; for (int i = 0; i < m; ++i) e += 0.5 * ((double) o.L[(size_t) i] * o.L[(size_t) i] + (double) o.R[(size_t) i] * o.R[(size_t) i]);
        const float rms = juce::Decibels::gainToDecibels ((float) std::sqrt (e / juce::jmax (1, m)) * k, -100.0f);
        k *= juce::Decibels::decibelsToGain (juce::jlimit (-12.0f, 8.0f, targetDb - rms));
    }
    auto soft = [] (float v) { const float a = std::abs (v); if (a <= 0.75f) return v; const float y = 0.75f + 0.22f * std::tanh ((a - 0.75f) / 0.22f); return v < 0 ? -y : y; };
    auto s = std::make_shared<SampleData>(); s->sr = SR; s->name = descName (d); s->path = descToString (d);
    s->buf.setSize (2, n);
    const int fo = juce::jmin (300, n / 4);
    for (int i = 0; i < n; ++i)
    {
        float l = soft (o.L[(size_t) i] * k), r = soft (o.R[(size_t) i] * k);
        if (i >= n - fo) { const float w = (float) (n - 1 - i) / fo; l *= w; r *= w; }
        s->buf.setSample (0, i, l); s->buf.setSample (1, i, r);
    }
    return s;
}

static SamplePtr makeRaw (const CyDesc& d)
{
    juce::Random rng (d.seed * 7919 + d.variant * 31 + d.track);
    auto nz = [&rng] { return rng.nextFloat() * 2.0f - 1.0f; };
    const float* p = d.p;
    switch (d.track)
    {
        case T_KICK:
        {
            const double dec = 0.18 + p[2] * 0.6; Out o (dec * 1.5 + 0.05); Svf hp; hp.set (SR, 2500, 0.7); double ph = 0, ph2 = 0;
            const double f0 = 42 + p[0] * 22, f1 = 150 + p[1] * 260, drop = 22 + p[1] * 30;
            for (int i = 0; i < o.n(); ++i)
            {
                const double t = i / SR; const double fr = f0 + (f1 - f0) * std::exp (-t * drop);
                float x = 0;
                switch (d.variant)
                {
                    case 0: ph += fr / SR; x = (float) std::sin (TWO_PI * ph) * envx (t, dec); x = std::tanh (x * (2.0f + p[3] * 6)); if (t < 0.01) x += hp.hp (nz()) * (float) (1 - t / 0.01) * 0.7f; break;
                    case 1: { ph2 += fr * 2.0 / SR; const double m = std::sin (TWO_PI * ph2) * (2.5 * p[4] + 0.5) * std::exp (-t * 30); ph += fr / SR; x = (float) std::sin (TWO_PI * ph + m) * envx (t, dec); x = std::tanh (x * (1.5f + p[3] * 4)); break; }
                    case 2: ph += fr / SR; x = (float) std::sin (TWO_PI * ph) * envx (t, dec); x = crush (std::tanh (x * 3), 4.0f + p[4] * 5); if (t < 0.03 && (int) (t * 600) % 2) x *= 0.3f; break;
                    default: ph += fr / SR; ph2 += (fr * 3.17) / SR; x = (float) (std::sin (TWO_PI * ph) + 0.25 * sqw (ph2) * std::exp (-t * 12)) * envx (t, dec * 1.2); x = std::tanh (x * (3 + p[3] * 5)); break;
                }
                o.put (i, x);
            }
            return finish (o, d, -9.5f);
        }
        case T_808:
        {
            const double dec = 0.5 + p[2] * 1.4; Out o (dec * 1.3 + 0.05); double ph = 0, ph2 = 0, ph3 = 0;
            const double f = 43.65 * std::pow (2.0, (p[0] - 0.5) * 0.5);   // vicino a F1, poi il TUNE della traccia lo porta dove serve
            Svf lp; lp.set (SR, 300 + p[5] * 1200, 0.9);
            for (int i = 0; i < o.n(); ++i)
            {
                const double t = i / SR; float x = 0;
                const float a = juce::jmin (1.0f, (float) (t / 0.003)) * envx (t, dec);
                switch (d.variant)
                {
                    case 0: { const double fr = f * (1 + 0.9 * p[1] * std::exp (-t * 40)); ph += fr / SR; x = (float) std::sin (TWO_PI * ph) * a; x = std::tanh (x * (1.2f + p[3] * 2.5f)); break; }
                    case 1: { const double fr = f * (1 + 1.4 * p[1] * std::exp (-t * 35)); ph += fr / SR; x = (float) std::sin (TWO_PI * ph) * a; x = std::tanh (x * (6.0f + p[3] * 14)) * 0.85f; break; }
                    case 2: { ph += f / SR; ph2 += f * 1.007 / SR; ph3 += f * 0.993 / SR; const float s = (float) ((2 * std::fmod (ph2, 1.0) - 1) + (2 * std::fmod (ph3, 1.0) - 1)) * 0.3f; x = lp.lp ((float) std::sin (TWO_PI * ph) + s) * a; x = std::tanh (x * (2 + p[3] * 4)); break; }
                    default: { const double fr = f * std::pow (2.0, (1.0 - juce::jmin (1.0, t / (0.25 + p[1] * 0.6))) * (0.5 + p[4])); ph += fr / SR; x = (float) std::sin (TWO_PI * ph) * a; x = std::tanh (x * (2 + p[3] * 5)); break; }
                }
                if (t < 0.008) x += (float) std::sin (TWO_PI * 1900 * t) * 0.25f * p[5] * (float) (1 - t / 0.008);
                o.put (i, x);
            }
            return finish (o, d, -10.0f);
        }
        case T_SNARE: case T_CLAP:
        {
            const bool clap = d.track == T_CLAP; const double dec = 0.08 + p[2] * 0.3; Out o (dec * 2.2 + 0.12);
            Svf b1, b2, h1; b1.set (SR, 1200 + p[0] * 3500, 1.1); b2.set (SR, 6000 + p[1] * 5000, 0.8); h1.set (SR, 400, 0.7); double ph = 0, ph2 = 0;
            const double body = 170 + p[0] * 120;
            for (int i = 0; i < o.n(); ++i)
            {
                const double t = i / SR; float x = 0; const float n = nz();
                if (! clap)
                {
                    switch (d.variant)
                    {
                        case 0: { ph += body * (1 + 0.3 * std::exp (-t * 50)) / SR; ph2 += body * 2.71 / SR; const float ring = (float) (std::sin (TWO_PI * ph) * std::sin (TWO_PI * ph2)); x = ring * envx (t, dec * 0.6) * 0.8f + h1.hp (b2.lp (n)) * envx (t, dec); break; }
                        case 1: { const double fr = 2400 * std::exp (-t * 38) + body; ph += fr / SR; x = (float) std::sin (TWO_PI * ph) * envx (t, dec * 0.8) * 0.9f + b1.bp (n) * envx (t, dec) * 1.2f; break; }
                        case 2: x = crush (h1.hp (n) * envx (t, dec) + (float) std::sin (TWO_PI * body * t) * envx (t, 0.05f), 3.0f + p[4] * 4); break;
                        default: { ph += body * 1.0 / SR; ph2 += body * 3.47 / SR; const double m = std::sin (TWO_PI * ph2) * (2 + 4 * p[4]); x = (float) std::sin (TWO_PI * ph + m) * envx (t, dec * 1.4) + b2.lp (n) * 0.3f * envx (t, dec * 0.5); break; }
                    }
                }
                else
                {
                    const double sp = 0.008 + p[3] * 0.008; float e = 0;
                    for (int k = 0; k < 4; ++k) { const double tk = t - k * sp; if (tk >= 0 && tk < sp) e = juce::jmax (e, (float) std::exp (-tk * 200)); }
                    if (t >= 4 * sp) e = juce::jmax (e, envx (t - 4 * sp, dec));
                    switch (d.variant)
                    {
                        case 0: x = b1.bp (n) * e * 2.2f; if (t > 0.03) x += b2.lp (n) * 0.15f * envx (t - 0.03, 0.25 + p[5] * 0.4) * (t < 0.03 + 0.15 + p[5] * 0.2 ? 1.0f : 0.0f); break;   // coda con gate
                        case 1: x = crush (b1.bp (n) * e * 2.0f, 3.5f + p[4] * 4); break;
                        default: { ph += 1800 * std::exp (-t * 60) / SR; x = b1.bp (n) * (float) std::exp (-t * 120) * 2.5f + (float) std::sin (TWO_PI * ph) * (float) std::exp (-t * 70) * 0.6f; break; }
                    }
                }
                o.put (i, std::tanh (x * 1.4f), 0.0f);
            }
            return finish (o, d, clap ? -12.5f : -12.0f);
        }
        case T_HAT: case T_OHAT:
        {
            const bool open = d.track == T_OHAT; const double dec = open ? 0.18 + p[2] * 0.6 : 0.025 + p[2] * 0.08; Out o (dec * 1.8 + 0.02);
            static const double ratios[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
            double ph[6] {}, pc = 0, pm = 0; Svf h1, l1; h1.set (SR, 6500 + p[0] * 3000, 0.7); l1.set (SR, 15000, 0.7);
            const double scale = 1.4 + p[1] * 1.2;
            for (int i = 0; i < o.n(); ++i)
            {
                const double t = i / SR; float x = 0;
                const float a = juce::jmin (1.0f, (float) (t / 0.0006)) * envx (t, dec);
                switch (d.variant)
                {
                    case 0: { pm += 7300 * (0.8 + p[1] * 0.6) / SR; pc += 5400 * (0.8 + p[0] * 0.5) / SR; x = (float) std::sin (TWO_PI * pc + 3.5 * std::sin (TWO_PI * pm)) + nz() * 0.25f; break; }
                    case 1: { float m = 0; for (int k = 0; k < 6; ++k) { ph[k] += ratios[k] * scale / SR; m += sqw (ph[k]); } x = m / 6 + nz() * 0.15f; break; }
                    case 2: x = crush (nz(), 2.5f + p[4] * 3); break;
                    default: { pm += 9100 / SR; x = (float) std::sin (TWO_PI * pm) * (t < 0.004 ? 1.0f : 0.3f) + nz() * 0.6f; break; }
                }
                x = l1.lp (h1.hp (x)) * a;
                o.put (i, x * 1.4f);
            }
            return finish (o, d, open ? -14.0f : -14.5f);
        }
        case T_PERC:
        {
            const double dec = 0.06 + p[2] * 0.35; Out o (dec * 1.8 + 0.04); double ph = 0, ph2 = 0; Svf b1; b1.set (SR, 900 + p[0] * 2500, 3.0);
            const double f0 = 300 + p[0] * 900;
            for (int i = 0; i < o.n(); ++i)
            {
                const double t = i / SR; float x = 0;
                switch (d.variant)
                {
                    case 0: { const double fr = f0 * 3 * std::exp (-t * (20 + p[1] * 40)) + 60; ph += fr / SR; x = sqw (ph) * envx (t, dec) * 0.7f; break; }                 // zap laser
                    case 1: { ph2 += f0 * 2.01 / SR; ph += f0 / SR; x = (float) std::sin (TWO_PI * ph + 3 * std::sin (TWO_PI * ph2) * std::exp (-t * 25)) * envx (t, dec * 0.6); break; }
                    case 2: { const double fr = (90 + p[0] * 140) * (1 + 0.6 * std::exp (-t * 18)); ph += fr / SR; ph2 += fr * 2.76 / SR; x = (float) (std::sin (TWO_PI * ph) + 0.35 * std::sin (TWO_PI * ph2)) * envx (t, dec * 1.5); break; }
                    case 3: { ph += (f0 * 1.3) / SR; x = crush ((float) std::sin (TWO_PI * ph) * envx (t, 0.03) + b1.bp (nz()) * envx (t, 0.05), 3.0f + p[4] * 3); break; }
                    default: { ph += f0 * 1.5 / SR; ph2 += f0 * 1.5 * 3.53 / SR; x = (float) std::sin (TWO_PI * ph + 2.2 * std::sin (TWO_PI * ph2)) * (envx (t, 0.02) * 0.4f + envx (t, dec * 2) * 0.6f); break; }
                }
                o.put (i, std::tanh (x * 1.3f), 0.0f);
            }
            return finish (o, d, -13.0f);
        }
        case T_FX:
        {
            double len = 0.6 + p[2] * 1.2; if (d.variant == 1) len = 1.0 + p[2] * 1.5; Out o (len);
            Svf f1, f2; double ph = 0;
            for (int i = 0; i < o.n(); ++i)
            {
                const double t = i / SR, u = t / len; float x = 0, side = 0;
                switch (d.variant)
                {
                    case 0: { const double fr = 30 + 70 * std::exp (-t * 7); ph += fr / SR; f1.set (SR, 1600, 0.7); x = (float) std::sin (TWO_PI * ph) * (float) std::exp (-t * 2.6) + f1.lp (nz()) * (float) std::exp (-t * 6) * 0.6f; x = std::tanh (x * 1.6f); break; }
                    case 1: { f1.set (SR, 400 + u * u * 9000, 4.0); x = f1.bp (nz()) * (float) (u * u) * 1.6f; ph += (200 + 1800 * u * u) / SR; x += sqw (ph) * 0.12f * (float) u; side = f2.hp (nz()) * 0.2f * (float) u; break; }
                    case 2: { f1.set (SR, 9000 * std::pow (0.03, u), 3.0); x = f1.bp (nz()) * (float) (1 - u) * 1.8f; ph += (1800 * std::pow (0.05, u) + 40) / SR; x += (float) std::sin (TWO_PI * ph) * 0.3f * (float) (1 - u); break; }
                    case 3: { const int seg = (int) (t * (14 + p[0] * 20)); juce::Random r2 ((juce::int64) seg * 7919 + d.seed * 104729 + 17); r2.nextInt(); const float lv = r2.nextFloat(); const double fr = 200 + r2.nextFloat() * 3000; ph += fr / SR; x = (lv > 0.35f ? crush (sqw (ph) * lv, 3) : 0.0f) * (float) (1 - u); side = x * (r2.nextBool() ? 0.6f : -0.6f); break; }
                    default: { const double fr = 600 + 400 * std::sin (TWO_PI * (2 + p[0] * 4) * t); ph += fr / SR; x = (float) (2 * std::fmod (ph, 1.0) - 1) * 0.5f * (float) std::sin (juce::MathConstants<double>::pi * u); f1.set (SR, 3000, 0.8); x = f1.lp (x); break; }
                }
                o.put (i, x, 1.0f, side);
            }
            return finish (o, d, -15.0f);
        }
        default: break;
    }
    Out o (0.1); return finish (o, d, -20);
}

SamplePtr makeCyber (const CyDesc& d)
{
    static juce::CriticalSection lock; static std::map<juce::String, SamplePtr> cache;
    const auto key = descToString (d);
    { const juce::ScopedLock sl (lock); auto it = cache.find (key); if (it != cache.end()) return it->second; }
    auto s = makeRaw (d);
    { const juce::ScopedLock sl (lock); if (cache.size() > 400) cache.clear(); cache[key] = s; }
    return s;
}

SamplePtr makeImpact (double)
{
    CyDesc d; d.track = T_FX; d.variant = 0; d.seed = 777; d.p[2] = 0.7f;
    return makeCyber (d);
}

const Groove& groove (int g)
{
    static Groove G[kGrooves];
    static bool init = false;
    if (! init)
    {
        init = true;
        for (auto& x : G) { for (int i = 0; i < 16; ++i) { x.off[i] = 0; x.acc[i] = 1; } for (auto& b : x.trackBias) b = 0; }
        auto sw = [] (Groove& x, float a) { for (int i = 1; i < 16; i += 2) x.off[i] = a; };
        sw (G[1], 0.18f);
        {   // dilla: tutto spostato in modo diverso, cassa avanti, rullante indietro, hat trascinati
            const float o[16] = { 0, .30f, .05f, .26f, -.04f, .34f, .02f, .22f, .03f, .31f, -.02f, .27f, .05f, .36f, 0, .24f };
            for (int i = 0; i < 16; ++i) G[2].off[i] = o[i];
            const float a[16] = { 1, .55f, .8f, .5f, .95f, .6f, .75f, .45f, 1, .5f, .85f, .55f, .9f, .6f, .7f, .5f }; for (int i = 0; i < 16; ++i) G[2].acc[i] = a[i];
            G[2].trackBias[T_KICK] = -.06f; G[2].trackBias[T_SNARE] = .12f; G[2].trackBias[T_CLAP] = .14f; G[2].trackBias[T_PERC] = .05f;
        }
        {   // trap: dritto, accenti sugli hat, rullante un filo dietro
            const float a[16] = { 1, .5f, .78f, .48f, 1, .52f, .8f, .5f, 1, .5f, .78f, .48f, 1, .55f, .82f, .5f }; for (int i = 0; i < 16; ++i) G[3].acc[i] = a[i];
            G[3].trackBias[T_SNARE] = .03f; G[3].trackBias[T_CLAP] = .04f;
        }
        {   // drill: controtempo spinto, rullante indietro
            sw (G[4], 0.12f); const float a[16] = { 1, .6f, .5f, .9f, .6f, .5f, .95f, .55f, 1, .6f, .5f, .9f, .6f, .5f, .95f, .55f }; for (int i = 0; i < 16; ++i) G[4].acc[i] = a[i];
            G[4].trackBias[T_SNARE] = .1f; G[4].trackBias[T_CLAP] = .1f;
        }
        sw (G[5], 0.36f);   // uk garage: shuffle pesante
        {   // footwork: terzine sporche
            const float o[16] = { 0, .1f, -.08f, .12f, 0, .1f, -.08f, .12f, 0, .1f, -.08f, .12f, 0, .1f, -.08f, .12f }; for (int i = 0; i < 16; ++i) G[6].off[i] = o[i];
            const float a[16] = { 1, .5f, .5f, 1, .5f, .5f, 1, .5f, 1, .5f, .5f, 1, .5f, .5f, 1, .5f }; for (int i = 0; i < 16; ++i) G[6].acc[i] = a[i];
        }
        sw (G[7], 0.22f);   // phonk
        {   // rage: dritto e duro, accenti forti
            const float a[16] = { 1, .4f, .85f, .4f, 1, .4f, .85f, .4f, 1, .4f, .85f, .4f, 1, .4f, .9f, .45f }; for (int i = 0; i < 16; ++i) G[8].acc[i] = a[i];
        }
        {   // boom bap: swing largo, rullante dietro, cassa avanti
            sw (G[9], 0.26f); G[9].trackBias[T_SNARE] = .08f; G[9].trackBias[T_KICK] = -.03f;
            const float a[16] = { 1, .5f, .8f, .5f, 1, .55f, .8f, .5f, 1, .5f, .8f, .5f, 1, .55f, .8f, .5f }; for (int i = 0; i < 16; ++i) G[9].acc[i] = a[i];
        }
    }
    return G[juce::jlimit (0, kGrooves - 1, g)];
}
}
