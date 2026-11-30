#pragma once
// OVERCLOCK: suoni cyber sintetizzati (cassa, 808, rullante, clap, hat, perc, fx), filtri e synth acido stile 303
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <map>
#include <memory>
#include <vector>

namespace joc
{
constexpr int kTracks = 9, kSteps = 16, kPatterns = 4, kBars = 8;
enum Track { T_KICK, T_808, T_SNARE, T_CLAP, T_HAT, T_OHAT, T_PERC, T_FX, T_ACID };
inline const char* trackName (int t) { static const char* n[] = { "KICK", "808", "SNARE", "CLAP", "HAT", "OPEN HAT", "PERC", "FX", "ACID" }; return n[juce::jlimit (0, kTracks - 1, t)]; }

struct SampleData { juce::AudioBuffer<float> buf; double sr = 44100; juce::String name, path; };
using SamplePtr = std::shared_ptr<SampleData>;

// descrizione di un suono sintetico: variante (famiglia del suono), sei parametri 0..1, seme
struct CyDesc { int track = 0, variant = 0, seed = 1; float p[6] { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f }; };
int variantCount (int track);
const char* variantName (int track, int v);
juce::String descName (const CyDesc&);
juce::String descToString (const CyDesc&);
bool descFromString (const juce::String&, CyDesc&);
CyDesc randomDesc (int track, juce::Random&);
CyDesc defaultDesc (int track);
SamplePtr makeCyber (const CyDesc&);
SamplePtr makeImpact (double sr);     // il colpo dell'esplosione

// ------------------------------------------------------------------ filtri
struct Svf
{
    float g = 0, k = 1, ic1 = 0, ic2 = 0;
    void set (double sr, double fc, double q) { g = (float) std::tan (juce::MathConstants<double>::pi * juce::jlimit (10.0, sr * 0.45, fc) / sr); k = (float) (1.0 / juce::jmax (0.3, q)); }
    void reset() { ic1 = ic2 = 0; }
    inline void run (float x, float& lp, float& bp, float& hp) { const float v3 = x - ic2, v1 = (ic1 + g * v3) / (1 + g * (g + k)), v2 = ic2 + g * v1; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lp = v2; bp = v1; hp = x - k * v1 - v2; }
    inline float lp (float x) { float l, b, h; run (x, l, b, h); return l; }
    inline float bp (float x) { float l, b, h; run (x, l, b, h); return b; }
    inline float hp (float x) { float l, b, h; run (x, l, b, h); return h; }
};

// ------------------------------------------------------------------ synth acido: oscillatore, filtro risonante a 24 dB, accento, slide
struct Acid
{
    double sr = 48000, ph = 0, freq = 110, target = 110; float env = 0, aenv = 0, accEnv = 0, vel = 1; bool gate = false;
    Svf f1, f2; float fb = 0;
    void prepare (double s) { sr = s; f1.reset(); f2.reset(); }
    void noteOn (double hz, bool slide, bool accent, float v)
    {
        target = hz; if (! slide || ! gate) { freq = hz; env = 1; aenv = 1; } gate = true; vel = v;
        if (accent) accEnv = 1;
    }
    void noteOff() { gate = false; }
    // wave 0 saw, 1 square; cutoff 0..1, reso 0..1, envMod 0..1, decay 0..1, accent 0..1, drive 0..1
    inline float tick (int wave, float cutoff, float reso, float envMod, float decay, float accent, float drive)
    {
        freq += (target - freq) * (1.0 - std::exp (-1.0 / (0.055 * sr)));   // slide: 55 ms
        const double dt = freq / sr; ph += dt; if (ph >= 1) ph -= 1;
        float o;
        if (wave == 0) { o = (float) (2 * ph - 1); o -= blep (ph, dt); }
        else { o = ph < 0.5 ? 1.0f : -1.0f; o += blep (ph, dt); o -= blep (std::fmod (ph + 0.5, 1.0), dt); }
        const float dec = (float) std::exp (-1.0 / ((0.04 + decay * 0.9) * sr));
        env *= dec; accEnv *= (float) std::exp (-1.0 / (0.12 * sr));
        aenv = gate ? juce::jmin (1.0f, aenv + 0.02f) : aenv * (float) std::exp (-1.0 / (0.012 * sr));
        const float a = accEnv * accent;
        const double fc = 60.0 * std::pow (2.0, cutoff * 8.0 + (env * envMod * 5.0) + a * 2.5) ;
        const double q = 0.6 + reso * reso * 18.0 + a * 4.0;
        f1.set (sr, fc, q); f2.set (sr, fc, 0.7);
        float y = f2.lp (f1.lp (o - fb * reso * 0.15f)); fb = std::tanh (y); if (! std::isfinite (y)) { f1.reset(); f2.reset(); fb = 0; y = 0; }
        y = std::tanh (y * (1.0f + drive * 8.0f + a * 2.0f)) / std::tanh (1.0f + drive * 2.0f);
        return y * aenv * (0.55f + 0.45f * vel) * (1.0f + a * 0.5f) * 0.6f;
    }
    static inline float blep (double t, double dt)
    {
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }
};

// ------------------------------------------------------------------ groove: spostamenti per passo (in frazioni di sedicesimo) e accenti
constexpr int kGrooves = 10, kGenres = 8;
inline const char* grooveName (int g) { static const char* n[] = { "DRITTO", "SWING 16", "DILLA UBRIACO", "TRAP", "DRILL", "UK GARAGE", "FOOTWORK", "PHONK", "RAGE", "BOOM BAP" }; return n[juce::jlimit (0, kGrooves - 1, g)]; }
inline const char* genreName (int g) { static const char* n[] = { "TRAP", "DRILL", "RAGE", "PHONK", "BOOM BAP", "JERSEY", "FOOTWORK", "INDUSTRIAL" }; return n[juce::jlimit (0, kGenres - 1, g)]; }
inline int genreGroove (int g) { static const int m[] = { 3, 4, 8, 7, 9, 5, 6, 0 }; return m[juce::jlimit (0, kGenres - 1, g)]; }
inline int genreBpm (int g) { static const int m[] = { 140, 142, 160, 130, 90, 135, 160, 128 }; return m[juce::jlimit (0, kGenres - 1, g)]; }
struct Groove { float off[16]; float acc[16]; float trackBias[kTracks]; };
const Groove& groove (int g);

inline const char* evName (int e) { static const char* n[] = { "", "SPAZIO", "VELOCITA'", "IMPLOSIONE", "ESPLOSIONE", "GLITCH", "FILL" }; return n[juce::jlimit (0, 6, e)]; }
enum Ev { EV_NONE, EV_SPAZIO, EV_VEL, EV_IMPL, EV_ESPL, EV_GLITCH, EV_FILL, kEv };

// scale per l'acido
constexpr int kScales = 6;
inline const char* scaleName (int s) { static const char* n[] = { "MINORE", "FRIGIA", "MIN. ARMONICA", "DORICA", "PENTA MIN.", "MAGGIORE" }; return n[juce::jlimit (0, kScales - 1, s)]; }
inline const std::vector<int>& scaleSteps (int s)
{
    static const std::vector<int> v[] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 3, 5, 7, 10 }, { 0, 2, 4, 5, 7, 9, 11 } };
    return v[juce::jlimit (0, kScales - 1, s)];
}
inline const char* keyName (int k) { static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return n[((k % 12) + 12) % 12]; }
// grado della scala (0 = tonica, puo' superare l'ottava) -> semitoni dalla tonica
inline int degreeSemis (int scale, int deg) { const auto& st = scaleSteps (scale); const int n = (int) st.size(); const int o = (int) std::floor ((double) deg / n); const int i = deg - o * n; return st[(size_t) i] + 12 * o; }
}
