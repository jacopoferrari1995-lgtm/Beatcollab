#pragma once
// Il suono di Jackpot Piano: otto pianoforti.
// GRAN CODA, VERTICALE, FELT e LO-FI: modello modale. Ogni nota e' una somma di parziali che partono da zero (la corda colpita),
// con l'inarmonicita' delle corde vere (le parziali alte sono un po' crescenti), tre corde leggermente scordate sulle prime
// parziali (battimenti e doppio decadimento: attacco che cala in fretta, poi la coda lunga), il punto di battuta del martelletto
// (qualche armonica manca), la velocity che apre il timbro, il colpo del martelletto e il tonfo della tavola armonica.
// Gli smorzatori fermano la nota quando la lasci (piu' lenti nei bassi, assenti nelle note piu' acute come sul piano vero).
// RHODES e WURLI: FM con la "voce" che si sporca se suoni forte e il tremolo. CARILLON: lamelle con parziali non armoniche.
// PLUGG KEYS: campana morbida tipica di plugg e trap. Sopra: corpo (risonanze della cassa, larghezza, tremolo), stanza (riverbero).
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <array>
#include <vector>

namespace pno
{
enum PSound { S_GRAN, S_VERTICALE, S_FELT, S_RHODES, S_WURLI, S_LOFI, S_CARILLON, S_PLUGG, kPSounds };
inline const char* psoundName (int s) { static const char* n[kPSounds] = { "GRAN CODA", "VERTICALE", "FELT", "RHODES", "WURLI", "LO-FI", "CARILLON", "PLUGG KEYS" }; return n[juce::jlimit (0, kPSounds - 1, s)]; }
inline bool acoustic (int s) { return s == S_GRAN || s == S_VERTICALE || s == S_FELT || s == S_LOFI; }

class PianoSynth
{
public:
    static constexpr int kMaxP = 56, kVoices = 48;
    int sound = S_GRAN; float tone = 0.5f, room = 0.25f, body = 0.5f, vol = 1.0f;

    void prepare (double s)
    {
        sr = s; for (auto& v : voices) v.on = false;
        juce::Reverb::Parameters rp; rp.roomSize = 0.62f; rp.damping = 0.45f; rp.wetLevel = 0.0f; rp.dryLevel = 1.0f; rp.width = 0.9f;
        verb.setSampleRate (sr); verb.setParameters (rp); verb.reset();
        const float bf[3] = { 96.0f, 235.0f, 690.0f }, bq[3] = { 2.5f, 3.0f, 3.5f };
        for (int k = 0; k < 3; ++k) { const float w = 6.2831853f * bf[k] / (float) sr, al = std::sin (w) / (2 * bq[k]); bb0[k] = al / (1 + al); ba1[k] = -2 * std::cos (w) / (1 + al); ba2[k] = (1 - al) / (1 + al); bz1[k] = bz2[k] = 0; }
        dly.assign ((size_t) (0.03 * sr) + 8, 0.0f); dly2 = dly; dw = 0;
        lpL1 = lpL2 = lpR1 = lpR2 = 0; dcxL = dcyL = dcxR = dcyR = 0; trem = 0; wow = 0; flut = 0; volS = vol;
    }
    void noteOn (int note, float vel)
    {
        note = juce::jlimit (12, 115, note); vel = juce::jlimit (0.02f, 1.0f, vel);
        // la stessa nota ribattuta: la vecchia si spegne in fretta (lo smorzatore la ferma, il martelletto la riprende)
        for (auto& v : voices) if (v.on && v.note == note && ! v.fading) startFade (v, 0.03f);
        Voice* tgt = nullptr;
        for (auto& v : voices) if (! v.on) { tgt = &v; break; }
        if (tgt == nullptr) { float best = 1e9f; for (auto& v : voices) { const float sc = v.level * (v.held ? 4.0f : 1.0f) + (v.fading ? -1.0f : 0.0f); if (sc < best) { best = sc; tgt = &v; } } }
        start (*tgt, note, vel);
    }
    void noteOff (int note)
    {
        for (auto& v : voices)
            if (v.on && v.note == note && v.held && ! v.fading) { v.held = false; if (pedalDown) v.sust = true; else release (v); }
    }
    void setPedal (bool d)
    {
        if (d == pedalDown) return; pedalDown = d;
        if (! d) for (auto& v : voices) if (v.on && v.sust && ! v.held) { v.sust = false; release (v); }
    }
    void allOff() { pedalDown = false; for (auto& v : voices) if (v.on) { v.held = false; v.sust = false; startFade (v, 0.05f); } }
    int active() const { int n = 0; for (auto& v : voices) n += v.on; return n; }

    void render (float* L, float* R, int n)
    {
        std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f);
        for (auto& v : voices) if (v.on) renderVoice (v, L, R, n);
        post (L, R, n);
    }

private:
    struct Voice
    {
        bool on = false, held = false, sust = false, fading = false, released = false;
        int note = 60, model = S_GRAN, np = 0; float vel = 0.7f, f0 = 261.6f, t = 0, gL = 0.7f, gR = 0.7f, level = 1;
        alignas (16) float zr[kMaxP] {}, zi[kMaxP] {}, cr[kMaxP] {}, ci[kMaxP] {};
        float atk = 0, atkK = 0.01f, fade = 1, fadeK = 1, dampT = 0.2f;
        float nz = 0, nzK = 0.99f, nb1 = 0, nb2 = 0, na1 = 0, na2 = 0, nb0 = 0, th = 0, thK = 0.99f, thPh = 0, thF = 90;
        float p1 = 0, p2 = 0, p3 = 0, env = 1, envK = 0.9999f, relK = 1, idx0 = 1, idx1 = 0, idxK = 0.999f, idx = 1, gain = 0.2f, bark = 0;
        int chk = 0;
    };
    std::array<Voice, kVoices> voices;
    double sr = 48000; bool pedalDown = false; juce::Random rnd;
    juce::Reverb verb;
    float bb0[3] {}, ba1[3] {}, ba2[3] {}, bz1[3] {}, bz2[3] {};
    std::vector<float> dly, dly2; int dw = 0;
    float lpL1 = 0, lpL2 = 0, lpR1 = 0, lpR2 = 0, dcxL = 0, dcyL = 0, dcxR = 0, dcyR = 0, trem = 0, wow = 0, flut = 0, volS = 1, roomS = 0.25f;

    static float hz (int n) { return 440.0f * std::pow (2.0f, (n - 69) / 12.0f); }
    void startFade (Voice& v, float sec) { v.fading = true; v.fadeK = std::exp (-1.0f / (sec * (float) sr)); }
    void release (Voice& v)
    {
        v.released = true;
        if (v.model == S_CARILLON || v.model == S_PLUGG) { v.relK = std::exp (-6.9f / (0.9f * (float) sr)); return; }   // campane: la coda resta
        if (v.dampT <= 0) return;                                                                                       // note acute senza smorzatore
        const float dm = std::exp (-6.9f / (v.dampT * (float) sr));
        if (acoustic (v.model)) for (int k = 0; k < v.np; ++k) { v.cr[k] *= dm; v.ci[k] *= dm; }
        else v.relK = dm;
    }
    void start (Voice& v, int note, float vel)
    {
        v = Voice(); v.on = true; v.held = true; v.note = note; v.vel = vel; v.model = sound; v.f0 = hz (note);
        const float fs = (float) sr, w0 = 6.2831853f / fs;
        // stereo: i bassi a sinistra, gli acuti a destra (come dal seggiolino), piu' largo con CORPO
        const float pan = juce::jlimit (-1.0f, 1.0f, (note - 64) / 40.0f) * (0.25f + 0.45f * body);
        v.gL = std::cos ((pan + 1) * 0.7853982f) * 1.4142f; v.gR = std::sin ((pan + 1) * 0.7853982f) * 1.4142f;
        v.dampT = note < 40 ? 0.45f : note < 64 ? 0.24f : note < 89 ? 0.13f : -1.0f;
        // livelli calibrati: un accordo di 5 note a velocity 0.7 sta a circa -22 dB RMS con tutti i suoni
        static const float trimDb[kPSounds] = { -11.0f, -9.2f, -10.6f, -10.6f, -6.3f, -11.7f, -4.0f, -3.7f };
        const float vg = (0.1f + 0.9f * std::pow (vel, 1.5f)) * std::pow (10.0f, trimDb[juce::jlimit (0, kPSounds - 1, sound)] / 20.0f);
        if (acoustic (sound))
        {
            float Bm = 1, det = 0.5f, Tm = 1, x0 = 0.12f, hard = 1, nzm = 0.5f, thm = 0.6f, atkMs = 1.0f;
            if (sound == S_VERTICALE) { Bm = 1.8f; det = 1.9f; Tm = 0.62f; x0 = 0.14f; hard = 0.92f; nzm = 0.75f; thm = 1.0f; }
            if (sound == S_FELT) { det = 0.7f; Tm = 0.7f; hard = 0.36f; nzm = 1.3f; thm = 0.45f; atkMs = 5.0f; }
            if (sound == S_LOFI) { hard = 0.75f; Tm = 0.85f; det = 0.9f; }
            const float B = juce::jlimit (4e-5f, 6e-3f, 1.1e-4f * std::pow (2.0f, (note - 60) / 15.0f) * Bm);
            const float T0 = juce::jlimit (0.8f, 24.0f, 24.0f * std::pow (2.0f, -(note - 21) / 22.0f)) * Tm;
            const int kmax = note < 40 ? 48 : note < 60 ? 38 : note < 76 ? 26 : note < 90 ? 14 : 8;
            const float kc = (1.6f + 13.0f * std::pow (vel, 1.3f)) * hard * (0.55f + 0.9f * tone) * (note > 76 ? 0.8f : 1.0f);
            const float fmax = juce::jmin (0.45f * fs, 16000.0f);
            float amps[kMaxP] {}, freqs[kMaxP] {}, decs[kMaxP] {}; int np = 0; float e2 = 0;
            for (int k = 1; k <= kmax && np < kMaxP - 1; ++k)
            {
                const float fk = (float) k * v.f0 * std::sqrt (1.0f + B * (float) (k * k));
                if (fk > fmax) break;
                float a = (0.22f + std::abs (std::sin (3.14159265f * (float) k * x0))) / std::pow ((float) k, 0.62f);
                a /= 1.0f + std::pow ((float) k / kc, 3.0f);
                const float Tk = T0 / (1.0f + 1.1f * std::pow (juce::jmax (0.0f, (float) (k - 1)) * v.f0 / 700.0f, 0.8f));
                if (k <= 6)
                {   // due corde scordate: una che cala in fretta, una con la coda lunga
                    const float d = det * (0.6f + 0.8f * rnd.nextFloat()) / 1200.0f;
                    freqs[np] = fk * std::pow (2.0f, -d * 0.5f); amps[np] = a * 0.62f; decs[np] = Tk * 0.32f; ++np;
                    freqs[np] = fk * std::pow (2.0f, d * 0.5f);  amps[np] = a * 0.38f; decs[np] = Tk * 1.35f; ++np;
                }
                else { freqs[np] = fk; amps[np] = a; decs[np] = Tk * 0.55f; ++np; }
                e2 += a * a;
            }
            const float g = vg * 0.26f / std::sqrt (juce::jmax (1e-6f, e2)) * (note < 48 ? 0.85f : 1.0f);
            v.np = (np + 3) & ~3;
            for (int k = 0; k < v.np; ++k)
            {
                if (k >= np) { v.cr[k] = v.ci[k] = v.zr[k] = v.zi[k] = 0; continue; }
                const float r = std::exp (-6.9078f / (decs[k] * fs)), w = w0 * freqs[k];
                v.cr[k] = r * std::cos (w); v.ci[k] = r * std::sin (w);
                const float ph = rnd.nextFloat() * 0.3f;   // la corda parte da ferma: tutte le parziali vicino allo zero
                v.zr[k] = amps[k] * g * std::cos (ph); v.zi[k] = amps[k] * g * std::sin (ph);
            }
            v.atkK = 1.0f / juce::jmax (1.0f, atkMs * 0.001f * fs);
            // colpo del martelletto (rumore filtrato) e tonfo della tavola armonica
            const float nf = sound == S_FELT ? 350.0f + 500.0f * vel : (700.0f + 3200.0f * vel) * hard;
            const float wq = 6.2831853f * juce::jmin (nf, 0.4f * fs) / fs, al = std::sin (wq) / 1.4f;
            v.nb0 = al / (1 + al); v.na1 = -2 * std::cos (wq) / (1 + al); v.na2 = (1 - al) / (1 + al);
            v.nz = 0.05f * nzm * vg * (note < 72 ? 1.0f : 0.7f); v.nzK = std::exp (-1.0f / ((sound == S_FELT ? 0.012f : 0.004f) * fs));
            v.th = 0.035f * thm * vg * (note < 60 ? 1.0f : 0.45f); v.thK = std::exp (-1.0f / (0.03f * fs)); v.thF = 70.0f + 30.0f * rnd.nextFloat();
        }
        else
        {
            v.atkK = 1.0f / juce::jmax (1.0f, 0.0015f * fs);
            float T = 2.0f;
            switch (sound)
            {
                case S_RHODES:   T = juce::jlimit (1.2f, 9.0f, 9.0f * std::pow (2.0f, -(note - 36) / 24.0f)); v.idx0 = 0.25f + 2.4f * std::pow (vel, 1.7f) * (0.5f + tone); v.idx1 = 0.15f; v.idxK = std::exp (-1.0f / (0.35f * fs)); v.gain = 0.22f * vg; v.bark = vel * vel; break;
                case S_WURLI:    T = juce::jlimit (0.9f, 5.0f, 5.0f * std::pow (2.0f, -(note - 36) / 24.0f)); v.idx0 = (0.5f + 1.8f * vel) * (0.6f + 0.8f * tone); v.idx1 = 0.3f; v.idxK = std::exp (-1.0f / (0.25f * fs)); v.gain = 0.2f * vg; break;
                case S_PLUGG:    T = juce::jlimit (0.7f, 3.0f, 3.0f * std::pow (2.0f, -(note - 48) / 30.0f)); v.idx0 = 1.3f * (0.5f + tone); v.idx1 = 0.0f; v.idxK = std::exp (-1.0f / (0.12f * fs)); v.gain = 0.2f * vg; break;
                default:         T = juce::jlimit (0.5f, 2.5f, 2.2f * std::pow (2.0f, -(note - 72) / 30.0f)); v.gain = 0.2f * vg; break;   // carillon
            }
            v.idx = v.idx0; v.envK = std::exp (-6.9f / (T * fs));
            v.dampT = sound == S_RHODES ? 0.12f : sound == S_WURLI ? 0.09f : 0.6f;
        }
    }
    void renderVoice (Voice& v, float* L, float* R, int n)
    {
        const float fs = (float) sr, dt = 1.0f / fs;
        float peak = 0;
        if (acoustic (v.model))
        {
            const int nc = v.np / 4;
            for (int i = 0; i < n; ++i)
            {
                float acc[4] = { 0, 0, 0, 0 };
                for (int c = 0; c < nc; ++c)
                {
                    float* zr = v.zr + 4 * c; float* zi = v.zi + 4 * c; const float* cr = v.cr + 4 * c; const float* ci = v.ci + 4 * c;
                    for (int j = 0; j < 4; ++j) { const float a = zr[j], b = zi[j]; const float nr = a * cr[j] - b * ci[j], ni = a * ci[j] + b * cr[j]; zr[j] = nr; zi[j] = ni; acc[j] += ni; }
                }
                float y = (acc[0] + acc[1]) + (acc[2] + acc[3]);
                if (v.atk < 1.0f) { v.atk = juce::jmin (1.0f, v.atk + v.atkK); y *= v.atk; }
                if (v.nz > 1e-6f)
                {   // martelletto: rumore in banda, poi tonfo basso
                    const float x = (rnd.nextFloat() * 2 - 1) * v.nz; v.nz *= v.nzK;
                    // passa-banda biquad (forma diretta II)
                    const float w = x - v.na1 * v.nb1 - v.na2 * v.nb2; const float out = v.nb0 * (w - v.nb2); v.nb2 = v.nb1; v.nb1 = w;
                    y += out;
                }
                if (v.th > 1e-6f) { v.thPh += v.thF * dt; if (v.thPh > 1) v.thPh -= 1; y += std::sin (6.2831853f * v.thPh) * v.th; v.th *= v.thK; }
                if (v.fading) { v.fade *= v.fadeK; y *= v.fade; }
                L[i] += y * v.gL; R[i] += y * v.gR; peak = juce::jmax (peak, std::abs (y));
            }
            // le parziali alte muoiono prima: quando l'ultimo gruppo di quattro e' sparito non si calcola piu'
            if (v.np > 8)
            {
                const int c = v.np - 4; float e = 0; for (int j = 0; j < 4; ++j) e += v.zr[c + j] * v.zr[c + j] + v.zi[c + j] * v.zi[c + j];
                if (e < 1e-14f) v.np -= 4;
            }
        }
        else
        {
            const float f = v.f0;
            for (int i = 0; i < n; ++i)
            {
                float y = 0;
                auto adv = [dt] (float& p, float fr) { p += fr * dt; p -= std::floor (p); };
                switch (v.model)
                {
                    case S_RHODES:
                    {
                        adv (v.p1, f); adv (v.p3, f * 7.03f);
                        v.idx = v.idx1 + (v.idx - v.idx1) * v.idxK;
                        y = std::sin (6.2831853f * v.p1 + v.idx * std::sin (6.2831853f * v.p1));
                        y += 0.09f * v.vel * std::sin (6.2831853f * v.p3) * std::exp (-v.t / 0.05f);
                        const float k = 1.0f + 2.2f * v.bark, b = 0.18f * v.bark;
                        y = (std::tanh (k * y + b) - std::tanh (b)) / std::tanh (k);
                        break;
                    }
                    case S_WURLI:
                    {
                        adv (v.p1, f); adv (v.p2, f * 3.0f);
                        v.idx = v.idx1 + (v.idx - v.idx1) * v.idxK;
                        y = std::tanh (1.7f * std::sin (6.2831853f * v.p1 + v.idx * std::sin (6.2831853f * v.p2))) * 0.85f;
                        break;
                    }
                    case S_PLUGG:
                    {
                        adv (v.p1, f); adv (v.p2, f * 3.5f); adv (v.p3, f * 2.004f);
                        v.idx *= v.idxK;
                        y = 0.75f * std::sin (6.2831853f * v.p1 + v.idx * std::sin (6.2831853f * v.p2)) + 0.25f * std::sin (6.2831853f * v.p3) * std::exp (-v.t / 0.6f);
                        break;
                    }
                    default:
                    {
                        adv (v.p1, f); adv (v.p2, f * 6.27f); adv (v.p3, f * 17.55f);
                        y = std::sin (6.2831853f * v.p1) + 0.35f * std::exp (-v.t / 0.25f) * std::sin (6.2831853f * v.p2) + 0.12f * std::exp (-v.t / 0.05f) * std::sin (6.2831853f * v.p3);
                        y *= 0.8f; break;
                    }
                }
                if (v.atk < 1.0f) v.atk = juce::jmin (1.0f, v.atk + v.atkK);
                v.env *= v.envK; if (v.released) v.env *= v.relK;
                y *= v.env * v.atk * v.gain;
                if (v.fading) { v.fade *= v.fadeK; y *= v.fade; }
                v.t += dt;
                L[i] += y * v.gL; R[i] += y * v.gR; peak = juce::jmax (peak, std::abs (y));
            }
        }
        if (acoustic (v.model)) v.t += (float) n * dt;
        v.level = peak;
        if (v.t > 0.05f && peak < 2e-5f) v.on = false;
        if (v.fading && v.fade < 1e-4f) v.on = false;
    }
    void post (float* L, float* R, int n)
    {
        const float fs = (float) sr;
        const bool ac = acoustic (sound);
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            if (ac && body > 0.01f)
            {   // cassa armonica: tre risonanze morbide sul mono
                const float m = 0.5f * (l + r); float b = 0;
                for (int k = 0; k < 3; ++k) { const float w = m - ba1[k] * bz1[k] - ba2[k] * bz2[k]; const float o = bb0[k] * (w - bz2[k]); bz2[k] = bz1[k]; bz1[k] = w; b += o; }
                l += b * 0.9f * body; r += b * 0.9f * body;
            }
            if (sound == S_RHODES || sound == S_WURLI)
            {   // rhodes: tremolo stereo (va da una cassa all'altra); wurli: tremolo d'ampiezza
                trem += (sound == S_RHODES ? 4.6f : 5.6f) / fs; if (trem > 1) trem -= 1;
                const float s = std::sin (6.2831853f * trem) * body;
                if (sound == S_RHODES) { l *= 1.0f - 0.45f * s; r *= 1.0f + 0.45f * s; }
                else { const float g = 1.0f - 0.3f * (0.5f + 0.5f * s) * body; l *= g; r *= g; }
            }
            if (sound == S_LOFI)
            {   // nastro: filtro, saturazione, wow e flutter, fruscio
                const float c = 1.0f - std::exp (-6.2831853f * (2600.0f + 4000.0f * tone) / fs);
                lpL1 += c * (l - lpL1); lpL2 += c * (lpL1 - lpL2); lpR1 += c * (r - lpR1); lpR2 += c * (lpR1 - lpR2);
                l = std::tanh (lpL2 * 1.6f) / 1.3f; r = std::tanh (lpR2 * 1.6f) / 1.3f;
                wow += 0.55f / fs; if (wow > 1) wow -= 1; flut += 6.5f / fs; if (flut > 1) flut -= 1;
                const float d = (0.0035f + 0.0025f * std::sin (6.2831853f * wow) * (0.4f + body) + 0.00012f * std::sin (6.2831853f * flut)) * fs;
                const int N = (int) dly.size(); dly[(size_t) dw] = l; dly2[(size_t) dw] = r;
                float rp = (float) dw - d; while (rp < 0) rp += (float) N; const int i0 = (int) rp; const float fr = rp - (float) i0; const int i1 = (i0 + 1) % N;
                l = dly[(size_t) i0] + fr * (dly[(size_t) i1] - dly[(size_t) i0]); r = dly2[(size_t) i0] + fr * (dly2[(size_t) i1] - dly2[(size_t) i0]);
                dw = (dw + 1) % N;
                const float hiss = (rnd.nextFloat() * 2 - 1) * 0.0012f * (0.4f + body);
                l += hiss; r += hiss;
                if (rnd.nextInt (9000) == 0) { const float cr = (rnd.nextFloat() * 2 - 1) * 0.02f * body; l += cr; r += cr; }
            }
            // via la continua (la voce del rhodes e la saturazione la spostano)
            dcyL = l - dcxL + 0.9995f * dcyL; dcxL = l; dcyR = r - dcxR + 0.9995f * dcyR; dcxR = r;
            L[i] = dcyL; R[i] = dcyR;
        }
        roomS += 0.05f * (room - roomS);
        if (roomS > 0.005f)
        {
            juce::Reverb::Parameters rp; rp.roomSize = 0.55f + 0.25f * roomS; rp.damping = 0.5f; rp.wetLevel = 0.33f * roomS; rp.dryLevel = 1.0f - 0.25f * roomS; rp.width = 0.9f;
            verb.setParameters (rp); verb.processStereo (L, R, n);
        }
        for (int i = 0; i < n; ++i)
        {
            volS += 0.002f * (vol - volS);
            float l = L[i] * volS, r = R[i] * volS;
            if (! std::isfinite (l) || ! std::isfinite (r)) { l = r = 0; for (auto& v : voices) v.on = false; }
            auto soft = [] (float x) { const float t = 0.89f, ax = std::abs (x); return ax > t ? std::copysign (t + (1.0f - t) * std::tanh ((ax - t) / (1.0f - t)), x) : x; };
            L[i] = soft (l); R[i] = soft (r);
        }
    }
};
}
