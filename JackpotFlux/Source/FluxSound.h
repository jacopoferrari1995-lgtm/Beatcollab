#pragma once
// FLUX: il motore dei suoni interni (come quello del Sampler: ogni corsia ha il suo suono, scelto o casuale).
// Ogni corsia puo' usare: un synth interno (piu' varianti per corsia), un suono CYBER di Overclock, o un tuo campione
// (cartelle del Sampler, SCAN, file trascinato). Livelli calibrati per corsia, somma con limitatore a -1 dBFS:
// niente saturazione nascosta, niente clip.
#include "FluxEngine.h"
#include "OcDsp.h"

namespace flux
{
// ------------------------------------------------------------------------------------------------ varianti dei synth
inline int synthCount (int lane) { static const int n[NL] = { 3, 3, 3, 3, 3, 8, 5, 6, 7, 8, 8, 5 }; return n[juce::jlimit (0, NL - 1, lane)]; }
inline const char* synthName (int lane, int v)
{
    static const char* n[NL][8] = { { "KICK 808", "KICK PUNCH", "KICK MORBIDA" }, { "RULLANTE", "CLAP", "RIM" }, { "HAT CHIUSO", "HAT METALLO", "SHAKER" },
                                    { "CLAP E RIM", "CONGA", "CLICK" }, { "808 GLIDE", "SUB", "REESE" },
                                    { "PIANO", "RHODES", "ORGANO", "WURLI", "SUPERSAW", "PAD SCURO", "CARILLON", "MARIMBA" },
                                    { "NYLON", "ELETTRICA PULITA", "STOPPATA", "MARIMBA", "PLUCK SYNTH" },
                                    { "PAD CALDO", "ARCHI", "CORO", "PAD SCURO", "PAD VETRO", "SUPERSAW" },
                                    { "PLUCK", "SYNTH ARP", "CAMPANELLO", "CARILLON", "MARIMBA", "QUADRA", "PLUGG" },
                                    { "CAMPANELLO", "LEAD", "FLAUTO", "KEYS", "PLUGG", "SINE", "QUADRA", "CARILLON" },
                                    { "ARCHI", "KEYS", "VOCE", "FLAUTO", "OTTONI", "SINE", "MARIMBA", "WURLI" },
                                    { "CAMPANA FM", "VOCE", "PLUCK", "CARILLON", "QUADRA" } };
    const char* r = n[juce::jlimit (0, NL - 1, lane)][juce::jlimit (0, 7, v)]; return r != nullptr ? r : "";
}
// corsia di Flux -> traccia di Overclock per i suoni cyber
inline int cyTrack (int lane) { static const int t[NL] = { joc::T_KICK, joc::T_SNARE, joc::T_HAT, joc::T_PERC, joc::T_808, -1, -1, -1, -1, -1, -1, joc::T_FX }; return t[juce::jlimit (0, NL - 1, lane)]; }
// correzione di livello per ogni synth interno (misurata: corsie bilanciate fra loro qualunque synth scegli)
inline float synthTrimDb (int lane, int v)
{
    static const float t[NL][8] = { { 0, 0, 0 }, { 0, 0, 0 }, { 3, 7, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
                                    { 0, -1.5f, -3, -1.5f, 9, 12, 0.5f, -0.5f }, { 8.5f, 8, 10, -3, 1 }, { -1.5f, 7, 6.5f, 12, 1, 10 }, { 5, 9, 1.5f, 2, -0.5f, 5.5f, 3 },
                                    { 3, 11, -5, 1, 5, 0, 6.5f, 3 }, { 8, 7, 7, 1, 9.5f, 1.5f, 5, 3 }, { 4, 2.5f, 10, 2.5f, 6 } };
    return t[juce::jlimit (0, NL - 1, lane)][juce::jlimit (0, 7, v)];
}
// i modelli dei synth melodici
enum Model { M_NONE = 0, M_BELL, M_KS, M_EPIANO, M_RHODES, M_ORGAN, M_LEAD, M_STRINGS, M_PAD, M_VOX, M_FMBELL, M_FLUTE, M_SYNARP,
             M_WURLI, M_SUPERSAW, M_DARKPAD, M_MUSICBOX, M_MARIMBA, M_GLASSPAD, M_SQUARE, M_PLUGG, M_SINE, M_BRASS };
inline int modelOf (int lane, int v)
{
    static const int m[NL][8] = { {}, {}, {}, {}, {},
                                  { M_EPIANO, M_RHODES, M_ORGAN, M_WURLI, M_SUPERSAW, M_DARKPAD, M_MUSICBOX, M_MARIMBA },
                                  { M_KS, M_KS, M_KS, M_MARIMBA, M_SYNARP },
                                  { M_PAD, M_STRINGS, M_VOX, M_DARKPAD, M_GLASSPAD, M_SUPERSAW },
                                  { M_KS, M_SYNARP, M_BELL, M_MUSICBOX, M_MARIMBA, M_SQUARE, M_PLUGG },
                                  { M_BELL, M_LEAD, M_FLUTE, M_EPIANO, M_PLUGG, M_SINE, M_SQUARE, M_MUSICBOX },
                                  { M_STRINGS, M_EPIANO, M_VOX, M_FLUTE, M_BRASS, M_SINE, M_MARIMBA, M_WURLI },
                                  { M_FMBELL, M_VOX, M_KS, M_MUSICBOX, M_SQUARE } };
    return m[juce::jlimit (0, NL - 1, lane)][juce::jlimit (0, 7, v)];
}

struct LaneSound
{
    int kind = 0;                 // 0 synth, 1 cyber, 2 campione
    int synth = 0; joc::CyDesc desc; juce::String path;
    joc::SamplePtr smp;           // per cyber e campione
    int root = 60;                // nota del campione (corsie melodiche)
    float gainDb = 0;
    float rev = -1, dly = -1;     // mandate a riverbero e delay (-1 = quelle della corsia)
    juce::String folder;          // cartella scelta per questa corsia: le frecce scorrono i suoi file
};
// mandate di partenza per corsia: spazio su pad, contro, chop e melodie, batteria e 808 asciutti
inline float defRev (int l) { static const float r[NL] = { 0, 0.08f, 0.03f, 0.05f, 0, 0.15f, 0.2f, 0.35f, 0.18f, 0.22f, 0.28f, 0.25f }; return r[juce::jlimit (0, NL - 1, l)]; }
inline float defDly (int l) { static const float d[NL] = { 0, 0, 0, 0, 0, 0, 0.05f, 0, 0.18f, 0.15f, 0.08f, 0.3f }; return d[juce::jlimit (0, NL - 1, l)]; }
using Sounds = std::array<LaneSound, NL>;
using DrumSounds = std::array<LaneSound, kDR>;   // kind -1 = usa il suono della corsia
inline DrumSounds defaultDrumSounds() { DrumSounds d; for (auto& x : d) x.kind = -1; return d; }
inline float sendRev (int l, const LaneSound& s) { return s.rev >= 0 ? s.rev : defRev (l); }
inline float sendDly (int l, const LaneSound& s) { return s.dly >= 0 ? s.dly : defDly (l); }
inline juce::String soundLabel (int lane, const LaneSound& s) { return s.kind == 0 ? juce::String (synthName (lane, s.synth)) : s.kind == 1 ? "CYBER " + joc::descName (s.desc) : (s.smp ? s.smp->name : juce::String ("-")); }

// livello base per corsia: un colpo a velocity piena arriva intorno a -10 dBFS, le corsie melodiche piu' basse (suonano accordi)
// (rifatto sul mix intero: 808 e cassa non coprono piu' tutto, hi-hat e melodie si sentono)
inline float laneBase (int lane) { static const float g[NL] = { 0.62f, 0.71f, 0.75f, 0.50f, 0.27f, 0.155f, 0.21f, 0.10f, 0.225f, 0.31f, 0.18f, 0.28f }; return g[juce::jlimit (0, NL - 1, lane)]; }
// campioni e suoni cyber (normalizzati a -6 dB di picco)
inline float sampleBase (int lane) { static const float g[NL] = { 1.0f, 0.9f, 0.45f, 0.55f, 0.8f, 0.35f, 0.4f, 0.3f, 0.35f, 0.45f, 0.35f, 0.45f }; return g[juce::jlimit (0, NL - 1, lane)]; }

class Engine
{
public:
    void prepare (double s)
    {
        sr = s; for (auto& v : vs) v = {}; m8 = {}; nz = 0x12345u; limG = 1; dcL = dcR = dxL = dxR = 0;
        rv.setSampleRate (s); juce::Reverb::Parameters p; p.roomSize = 0.72f; p.damping = 0.55f; p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.width = 1.0f; rv.setParameters (p); rv.reset();
        dlN = (int) (s * 3.0) + 8; dlL.assign ((size_t) dlN, 0.0f); dlR.assign ((size_t) dlN, 0.0f); dlW = 0; dlLp = 0; dlLpR = 0;
    }
    float bpm = 120, fx = 1.0f;   // tempo (delay in sincrono) e quantita' di effetti
    void setSounds (std::shared_ptr<const Sounds> s) { std::atomic_store (&snd, std::move (s)); }
    std::shared_ptr<const Sounds> sounds() const { return std::atomic_load (&snd); }
    float master = 0.5f; int solo = -1;   // solo: una corsia sola (export WAV di una corsia)

    void setDrumSounds (std::shared_ptr<const DrumSounds> d) { std::atomic_store (&dsnd, std::move (d)); }
    std::shared_ptr<const DrumSounds> drumSounds() const { return std::atomic_load (&dsnd); }
    void trigger (int lane, int note, int vel, double lenSamples)
    {
        if (solo == -4 ? lane > PERC : (solo >= 0 && lane != solo)) return;
        auto S = cur; if (S == nullptr) return;
        // batteria: la riga del sequencer puo' avere il suo suono; senza, clap e rim usano le varianti del rullante e hat aperto e crash quello dell'hat
        int synthLane = lane, synthVar = -1; bool rowOpen = false, rowCrash = false;
        LaneSound eff = (*S)[(size_t) lane];
        if (lane <= PERC)
        {
            const int row = drumRowOf (lane, note);
            auto D = curD;
            if (D != nullptr && row >= 0 && (*D)[(size_t) row].kind >= 0) eff = (*D)[(size_t) row];
            else if (row == DR_CLAP && eff.kind == 0) synthVar = 1;
            else if (row == DR_RIM && eff.kind == 0) synthVar = 2;
            else if (row == DR_OHAT || row == DR_CRASH) { eff = (*S)[HATS]; if (row == DR_CRASH && eff.kind == 0) synthVar = 1; }
            if (row >= 0) synthLane = rowSynthLane (row);
            rowOpen = row == DR_OHAT || row == DR_CRASH; rowCrash = row == DR_CRASH;
        }
        const auto& ls = eff; const float a = vel / 127.0f * laneBase (lane) * juce::Decibels::decibelsToGain (ls.gainDb);
        if (ls.kind != 0 && ls.smp != nullptr && ls.smp->buf.getNumSamples() > 0)
        {   // campione o cyber
            if (lane == HATS || (lane == PERC && note == 46)) for (auto& x : vs) if (x.on && x.lane == lane && x.smp) x.choke = true;   // l'hat chiude l'hat
            if (lane == BASS) for (auto& x : vs) if (x.on && x.lane == BASS) x.choke = true;                                         // 808 monofonico
            auto& v = grab(); v = Voice(); v.on = true; v.lane = lane; v.smp = ls.smp; v.pos = 0; v.a = vel / 127.0f * sampleBase (lane) * juce::Decibels::decibelsToGain (ls.gainDb);
            const bool pitched = lane >= BASS && lane != CHOP ? true : lane == CHOP;
            v.rate = ls.smp->sr / sr * (pitched ? std::pow (2.0, (note - ls.root) / 12.0) : 1.0);
            v.left = lane >= BASS ? lenSamples : 1e12; v.env = 1; v.pan = panOf (lane);
            return;
        }
        if (lane == BASS)
        {
            const bool slide = m8.on && m8.left > 0 && ls.synth == 0;
            m8.tgt = hz (note); if (! slide) { m8.f = m8.tgt; m8.ph = m8.ph2 = 0; m8.t = 0; }
            m8.amp = a; m8.on = true; m8.left = lenSamples; m8.rel = 1.0f; m8.slide = slide; m8.kind = ls.synth; m8.lp = 0;
            return;
        }
        const int var = synthVar >= 0 ? synthVar : ls.synth;
        // legato: se sulla stessa corsia melodica c'e' una nota ancora tenuta, la nuova scivola da quella (lead, flauto, archi, voce)
        float glideFrom = 0;
        if (lane == MEL || lane == COUNTER)
        {
            const int md = modelOf (lane, var);
            if (md == M_LEAD || md == M_FLUTE || md == M_STRINGS || md == M_VOX || md == M_SINE || md == M_SQUARE || md == M_BRASS)
                for (auto& x : vs) if (x.on && x.lane == lane && x.left > 0 && x.smp == nullptr) { glideFrom = x.f; x.left = 0; }
        }
        if (lane <= PERC) lane = synthLane;   // la riga si suona con il synth della sua famiglia (hat aperto e crash = hat)
        auto& v = grab(); v = Voice(); v.on = true; v.lane = lane; v.var = var; v.note = note; v.a = a * juce::Decibels::decibelsToGain (synthTrimDb (lane, var) + (rowCrash ? -3.0f : 0.0f)); v.left = lenSamples; v.f = hz (note); v.env = 1; v.pan = panOf (lane);
        v.velN = vel / 127.0f; if (glideFrom > 0) { v.fStart = glideFrom; v.glideT = 0.06f; }
        if (lane == HATS) { v.open = rowOpen || lenSamples > 0.2 * sr; v.crash = rowCrash; v.hp1.hp (sr, rowCrash ? 4500 : 7000, 0.7); v.hp2.hp (sr, rowCrash ? 6000 : 9000, 0.7); v.bp.bp (sr, 6500, 1.2); }
        if (lane == SNARE || lane == PERC) v.bp.bp (sr, lane == SNARE ? (var == 1 ? 1300 : 2200) : 1250, lane == SNARE ? 0.8 : 1.4);
        v.model = modelOf (lane, ls.synth);
        if (v.model == M_KS)
        {   // corde pizzicate: nylon morbida, elettrica brillante, stoppata corta, pluck
            v.ksA = 0.5f; v.ksDec = 0.996f; v.ksRel = 0.9988f;
            if (lane == GUITAR && ls.synth == 1) { v.ksA = 0.3f; v.ksDec = 0.998f; }
            if (lane == GUITAR && ls.synth == 2) { v.ksDec = 0.982f; v.ksRel = 0.995f; }
            if (lane == GUITAR && ls.synth == 0) v.ksDec = 0.9975f;
            ksInit (v);
        }
        if (v.model == M_VOX) { const float fm = (lane == PAD || lane == COUNTER) ? 1.0f : 1.15f; v.bp.bp (sr, 700 * fm, 4); v.hp1.bp (sr, 1150 * fm, 5); }
    }
    // da chiamare all'inizio di ogni blocco (una sola lettura del puntatore per blocco)
    void begin()
    {
        cur = sounds(); curD = drumSounds();
        if (cur != nullptr) for (int l = 0; l < NL; ++l) { sRev[l] = sendRev (l, (*cur)[(size_t) l]) * fx; sDly[l] = sendDly (l, (*cur)[(size_t) l]) * fx; }
    }
    void render (float* L, float* R, int n)
    {
        if (dlL.empty()) prepare (sr);
        // a pezzi: prima le voci (secco + mandate), poi riverbero e delay, poi limitatore
        while (n > 0)
        {
            const int m = juce::jmin (n, kChunk);
            for (int i = 0; i < m; ++i)
            {
                float l = 0, r = 0, sr2 = 0, sd = 0;
                for (auto& v : vs) if (v.on) { float pl = 0, pr = 0; tick (v, pl, pr); l += pl; r += pr; const float mono = (pl + pr) * 0.5f; sr2 += mono * sRev[v.lane]; sd += mono * sDly[v.lane]; }
                const float b = tick808(); l += b; r += b;
                bL[i] = l; bR[i] = r; rL[i] = sr2; rR[i] = sr2; dS[i] = sd;
            }
            rv.processStereo (rL, rR, m);
            const int dT = juce::jlimit (16, dlN - 2, (int) std::lround (0.75 * 60.0 / juce::jmax (40.0f, bpm) * sr));   // ottavo puntato
            for (int i = 0; i < m; ++i)
            {
                // delay ping-pong, ritorno filtrato
                const int rd = (dlW - dT + dlN) % dlN;
                const float oL = dlL[(size_t) rd], oR = dlR[(size_t) rd];
                dlLp += (oR - dlLp) * 0.35f; dlLpR += (oL - dlLpR) * 0.35f;
                dlL[(size_t) dlW] = dS[i] + dlLp * 0.38f; dlR[(size_t) dlW] = dlLpR * 0.38f; dlW = (dlW + 1) % dlN;
                float l = (bL[i] + rL[i] * 0.9f + oL) * master, r = (bR[i] + rR[i] * 0.9f + oR) * master;
                // DC e limitatore (picco istantaneo, rilascio 120 ms): l'uscita non supera mai -1 dBFS
                const float yl = l - dxL + 0.9995f * dcL; dxL = l; dcL = yl; const float yr = r - dxR + 0.9995f * dcR; dxR = r; dcR = yr;
                const float pk = juce::jmax (std::abs (yl), std::abs (yr)), thr = 0.89f;
                const float want = pk * limG > thr ? thr / juce::jmax (1e-9f, pk) : 1.0f;
                limG = want < limG ? want : limG + (1.0f - limG) * relK;
                float ol = yl * limG, orr = yr * limG;
                if (! std::isfinite (ol) || ! std::isfinite (orr)) { ol = orr = 0; for (auto& v : vs) v = {}; m8 = {}; limG = 1; dcL = dcR = dxL = dxR = 0; rv.reset(); std::fill (dlL.begin(), dlL.end(), 0.0f); std::fill (dlR.begin(), dlR.end(), 0.0f); }
                L[i] += ol; R[i] += orr;
            }
            L += m; R += m; n -= m;
        }
    }
    float gainReduction() const { return limG; }
private:
    struct BP { float a0 = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, z1 = 0, z2 = 0;
        void bp (double sr, double f, double q) { f = juce::jmin (f, sr * 0.45); const double w = juce::MathConstants<double>::twoPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0n = 1 + al; a0 = (float) (al / a0n); a1 = 0; a2 = (float) (-al / a0n); b1 = (float) (-2 * c / a0n); b2 = (float) ((1 - al) / a0n); z1 = z2 = 0; }
        void hp (double sr, double f, double q) { f = juce::jmin (f, sr * 0.45); const double w = juce::MathConstants<double>::twoPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0n = 1 + al; a0 = (float) ((1 + c) / 2 / a0n); a1 = (float) (-(1 + c) / a0n); a2 = a0; b1 = (float) (-2 * c / a0n); b2 = (float) ((1 - al) / a0n); z1 = z2 = 0; }
        float p (float x) { const float y = a0 * x + z1; z1 = a1 * x - b1 * y + z2; z2 = a2 * x - b2 * y; return y; } };
    struct Voice
    {
        bool on = false, open = false, choke = false; int lane = 0, note = 0, var = 0;
        bool crash = false; float velN = 0.8f, fStart = 0, glideT = 0.0f; float a = 0, f = 440, env = 0, ph = 0, ph2 = 0, ph3 = 0, px[5] = { 0, 0.21f, 0.47f, 0.63f, 0.88f }, t = 0, pan = 0, lp = 0, lp2 = 0, ksA = 0.5f, ksDec = 0.996f, ksRel = 0.9988f, nz2 = 0; int model = 0; double left = 0;
        BP bp, hp1, hp2;
        joc::SamplePtr smp; double pos = 0, rate = 1;
        std::vector<float> ks; int ksW = 0; float ksPrev = 0;
    };
    struct M8 { bool on = false, slide = false; int kind = 0; float f = 55, tgt = 55, ph = 0, ph2 = 0, t = 0, amp = 0, rel = 1, lp = 0; double left = 0; } m8;
    std::array<Voice, 72> vs; double sr = 48000; juce::uint32 nz = 0x12345u;
    std::shared_ptr<const Sounds> snd { std::make_shared<Sounds>() }, cur;
    std::shared_ptr<const DrumSounds> dsnd { std::make_shared<DrumSounds> (defaultDrumSounds()) }, curD;
    static constexpr int kChunk = 256;
    float bL[kChunk] {}, bR[kChunk] {}, rL[kChunk] {}, rR[kChunk] {}, dS[kChunk] {};
    float sRev[NL] {}, sDly[NL] {};
    juce::Reverb rv; std::vector<float> dlL, dlR; int dlN = 0, dlW = 0; float dlLp = 0, dlLpR = 0;
    float limG = 1, relK = 0.00012f, dcL = 0, dcR = 0, dxL = 0, dxR = 0;
    static float hz (int n) { return 440.0f * std::pow (2.0f, (n - 69) / 12.0f); }
    static float panOf (int l) { static const float p[NL] = { 0, -0.05f, 0.25f, -0.3f, 0, -0.15f, 0.35f, 0, -0.35f, -0.05f, 0.2f, 0.3f }; return p[juce::jlimit (0, NL - 1, l)]; }
    float noise() { nz ^= nz << 13; nz ^= nz >> 17; nz ^= nz << 5; return (float) (nz >> 8) * (2.0f / 16777216.0f) - 1.0f; }
    Voice& grab()
    {
        Voice* v = nullptr; float qd = 1e9f;
        for (auto& x : vs) { if (! x.on) return x; const float lv = x.env * x.a; if (lv < qd) { qd = lv; v = &x; } }
        return *v;
    }
    void ksInit (Voice& v)
    {
        const int n = juce::jlimit (8, 4000, (int) std::round (sr / juce::jmax (20.0f, v.f)));
        v.ks.assign ((size_t) n, 0.0f); for (auto& x : v.ks) x = noise() * 0.9f; v.ksW = 0; v.ksPrev = 0;
        // un po' di filtro sull'eccitazione: meno spigoloso
        float s = 0; for (auto& x : v.ks) { s = s * 0.5f + x * 0.5f; x = s; }
    }
    float tick808()
    {
        if (! m8.on) return 0;
        const float dt = 1.0f / (float) sr; m8.t += dt;
        m8.f += (m8.tgt - m8.f) * (m8.slide ? (float) (1.0 - std::exp (-1.0 / (0.06 * sr))) : 1.0f);
        float y;
        if (m8.kind == 2)
        {   // REESE: due seghe stonate filtrate
            m8.ph += m8.f * 1.006f * dt; if (m8.ph >= 1) m8.ph -= 1; m8.ph2 += m8.f * 0.994f * dt; if (m8.ph2 >= 1) m8.ph2 -= 1;
            const float x = (2 * m8.ph - 1) + (2 * m8.ph2 - 1); m8.lp += (x - m8.lp) * 0.045f; y = m8.lp * 0.55f;
        }
        else
        {
            const float punch = m8.slide || m8.kind == 1 ? 0.0f : 9.0f * std::exp (-m8.t / 0.025f);
            m8.ph += m8.f * std::pow (2.0f, punch / 12.0f) * dt; if (m8.ph >= 1) m8.ph -= 1;
            y = std::sin (juce::MathConstants<float>::twoPi * m8.ph);
            if (m8.kind == 0) y = std::tanh (y * 1.8f) * 0.85f;
        }
        const float env = (m8.kind == 2 ? 1.0f : std::exp (-m8.t / 1.8f)) * std::min (1.0f, m8.t * 600.0f);
        if (m8.left > 0) m8.left -= 1; else { m8.rel *= 0.9985f; if (m8.rel < 1e-4f) m8.on = false; }
        return y * env * m8.rel * m8.amp;
    }
    void tick (Voice& v, float& outL, float& outR)
    {
        const float dt = 1.0f / (float) sr; v.t += dt; float y = 0;
        const bool held = v.left > 0; if (held) v.left -= 1;
        const float tw = juce::MathConstants<float>::twoPi;
        if (v.smp != nullptr)
        {   // campione: lettura lineare, chiusura morbida (choke o fine nota sulle corsie melodiche)
            const auto& B = v.smp->buf; const int n = B.getNumSamples(); const int i0 = (int) v.pos;
            if (i0 + 1 >= n) { v.on = false; v.smp = nullptr; return; }
            const float fr = (float) (v.pos - i0);
            const float sl = B.getSample (0, i0) + (B.getSample (0, i0 + 1) - B.getSample (0, i0)) * fr;
            const float sr2 = B.getNumChannels() > 1 ? B.getSample (1, i0) + (B.getSample (1, i0 + 1) - B.getSample (1, i0)) * fr : sl;
            v.pos += v.rate;
            if (v.choke || ! held) { v.env *= v.choke ? 0.996f : 0.9993f; if (v.env < 1e-4f) { v.on = false; v.smp = nullptr; return; } }
            const float g = v.a * v.env;
            outL += sl * g * (1.0f - v.pan); outR += sr2 * g * (1.0f + v.pan); return;
        }
        switch (v.lane)
        {
            case KICK:
            {
                const float top = v.var == 1 ? 180.0f : v.var == 2 ? 70.0f : 110.0f, base = v.var == 2 ? 44.0f : 48.0f, dec = v.var == 1 ? 0.18f : v.var == 2 ? 0.45f : 0.32f;
                const float f = base + top * std::exp (-v.t / (v.var == 1 ? 0.018f : 0.03f)); v.ph += f * dt; if (v.ph >= 1) v.ph -= 1;
                v.env = std::exp (-v.t / dec); y = std::tanh (std::sin (tw * v.ph) * (v.var == 1 ? 2.2f : 1.4f)) * v.env;
                if (v.t < 0.002f) y += noise() * (v.var == 1 ? 0.7f : 0.3f) * (1 - v.t / 0.002f);
                break;
            }
            case SNARE:
                if (v.var == 2)
                {   // rim: due toni brevi
                    v.ph += 820.0f * dt; if (v.ph >= 1) v.ph -= 1; v.ph2 += 1690.0f * dt; if (v.ph2 >= 1) v.ph2 -= 1;
                    v.env = std::exp (-v.t / 0.03f); y = (std::sin (tw * v.ph) + 0.6f * std::sin (tw * v.ph2) + v.bp.p (noise()) * 0.6f) * v.env * 0.7f;
                }
                else if (v.var == 1) { const float t = v.t; v.env = (t < 0.011f ? std::exp (-std::fmod (t, 0.0045f) / 0.002f) : 0.0f) + std::exp (-juce::jmax (0.0f, t - 0.011f) / 0.14f) * (t >= 0.011f ? 1.0f : 0.0f); y = v.bp.p (noise()) * v.env * 1.9f; }
                else
                {
                    v.ph += 185.0f * dt; if (v.ph >= 1) v.ph -= 1;
                    const float tone = std::sin (tw * v.ph) * std::exp (-v.t / 0.07f) * 0.5f;
                    v.env = std::exp (-v.t / 0.13f); y = tone + v.bp.p (noise()) * 2.2f * v.env;
                }
                break;
            case HATS:
                if (v.var == 1)
                {   // metallo: quadre stonate
                    v.ph += 540.0f * dt; v.ph2 += 803.0f * dt; v.ph3 += 1171.0f * dt; v.ph -= std::floor (v.ph); v.ph2 -= std::floor (v.ph2); v.ph3 -= std::floor (v.ph3);
                    const float sq = (v.ph < 0.5f ? 1.0f : -1.0f) + (v.ph2 < 0.5f ? 1.0f : -1.0f) + (v.ph3 < 0.5f ? 1.0f : -1.0f);
                    v.env = std::exp (-v.t / (v.crash ? 1.3f : v.open ? 0.3f : 0.05f)); y = v.hp2.p (v.hp1.p (sq * 0.4f + noise() * 0.3f)) * v.env * 1.2f;
                }
                else if (v.var == 2) { v.env = std::min (1.0f, v.t * 300.0f) * std::exp (-v.t / (v.crash ? 1.0f : v.open ? 0.25f : 0.07f)); y = v.bp.p (noise()) * v.env * 1.6f; }
                else { v.env = std::exp (-v.t / (v.crash ? 1.2f : v.open ? 0.28f : 0.04f)); y = v.hp2.p (v.hp1.p (noise())) * v.env; }
                break;
            case PERC:
                if (v.note == 46) { v.env = std::exp (-v.t / 0.3f); y = v.hp2.p (v.hp1.p (noise())) * v.env * 0.9f; }
                else if (v.var == 1) { const float f = 190.0f * (1.0f + 0.4f * std::exp (-v.t / 0.01f)); v.ph += f * dt; v.ph -= std::floor (v.ph); v.env = std::exp (-v.t / 0.18f); y = std::sin (tw * v.ph) * v.env * 1.3f; }
                else if (v.var == 2 || v.note == 75 || v.note == 37) { v.ph += 1750.0f * dt; v.ph -= std::floor (v.ph); v.env = std::exp (-v.t / 0.025f); y = std::sin (tw * v.ph) * v.env * 1.1f; }
                else
                {
                    const float t = v.t; v.env = (t < 0.011f ? std::exp (-std::fmod (t, 0.0045f) / 0.002f) : 0.0f) + std::exp (-juce::jmax (0.0f, t - 0.011f) / 0.12f) * (t >= 0.011f ? 1.0f : 0.0f);
                    y = v.bp.p (noise()) * v.env * 2.2f;
                }
                break;
            case CHORDS: case GUITAR: case PAD: case ARP: case MEL: case COUNTER: case CHOP:
            {
                const int md = v.model;
                if (md == M_KS)
                {   // Karplus-Strong
                    const int n = (int) v.ks.size(); const float x = v.ks[(size_t) v.ksW]; const float nxt = v.ks[(size_t) ((v.ksW + 1) % n)];
                    v.ks[(size_t) v.ksW] = v.ksDec * ((1.0f - v.ksA) * x + v.ksA * nxt); v.ksW = (v.ksW + 1) % n;
                    v.env = held ? 1.0f : v.env * v.ksRel; y = x * v.env * 1.1f;
                    if (v.t > 6.0f || v.env < 1e-4f) v.on = false;
                    break;
                }
                // espressione: scivolata dalla nota precedente, vibrato che arriva sulle note lunghe, la velocity apre il timbro
                float fNow = v.f;
                if (v.glideT > 0) fNow = v.f + (v.fStart - v.f) * std::exp (-v.t / v.glideT);
                if ((md == M_LEAD || md == M_FLUTE || md == M_STRINGS || md == M_VOX || md == M_BELL || md == M_SINE || md == M_BRASS || md == M_SQUARE) && v.t > 0.28f)
                    fNow *= 1.0f + 0.0045f * std::min (1.0f, (v.t - 0.28f) * 2.5f) * std::sin (tw * 5.3f * v.t);
                const float bright = 0.55f + 0.9f * v.velN;
                const float fSave = v.f; v.f = fNow;
                const bool slow = md == M_PAD || md == M_STRINGS || md == M_DARKPAD || md == M_GLASSPAD || (md == M_SUPERSAW && v.lane == PAD) || md == M_BRASS || (md == M_VOX && (v.lane == PAD || v.lane == COUNTER));
                const float atkT = slow ? (v.lane == PAD ? 0.35f : md == M_BRASS ? 0.06f : 0.12f) : md == M_FLUTE ? 0.05f : md == M_SINE ? 0.01f : 0.003f;
                const float atk = std::min (1.0f, v.t / atkT);
                auto osc = [&] (float& p, float fr) { p += fr * dt; p -= std::floor (p); return p; };
                switch (md)
                {
                    case M_BELL:
                        osc (v.ph, v.f); osc (v.ph2, v.f * 2.0f);
                        y = std::sin (tw * v.ph) + 0.25f * bright * std::sin (tw * v.ph2) * std::exp (-v.t / 0.15f); v.env = atk * std::exp (-v.t / 0.7f); break;
                    case M_EPIANO:
                    {   // piano elettrico / piano: FM con un "martelletto" acuto all'attacco
                        osc (v.ph, v.f); osc (v.ph2, v.f); osc (v.ph3, v.f * 14.0f);
                        const float idx = 1.4f * bright * std::exp (-v.t / 0.35f);
                        y = std::sin (tw * v.ph + idx * std::sin (tw * v.ph2)) + 0.12f * bright * std::sin (tw * v.ph3) * std::exp (-v.t / 0.02f);
                        v.env = atk * std::exp (-v.t / 1.6f); break;
                    }
                    case M_RHODES:
                    {   // rhodes: FM morbido con tremolo
                        osc (v.ph, v.f); osc (v.ph2, v.f);
                        const float idx = 0.9f * bright * std::exp (-v.t / 0.5f) + 0.15f;
                        y = std::sin (tw * v.ph + idx * std::sin (tw * v.ph2)) * (1.0f + 0.18f * std::sin (tw * 4.8f * v.t));
                        v.env = atk * std::exp (-v.t / 2.4f); break;
                    }
                    case M_ORGAN:
                        osc (v.ph, v.f);
                        y = 0.6f * std::sin (tw * v.ph) + 0.35f * std::sin (tw * v.ph * 2) + 0.2f * std::sin (tw * v.ph * 3) + 0.12f * std::sin (tw * v.ph * 4);
                        if (v.t < 0.004f) y += noise() * 0.25f * (1.0f - v.t / 0.004f);
                        v.env = std::min (1.0f, v.t / 0.005f); y *= 0.8f; break;
                    case M_LEAD: case M_STRINGS: case M_VOX:
                    {
                        const float det = md == M_STRINGS ? 1.004f : md == M_LEAD ? 1.002f : 1.0f;
                        osc (v.ph, v.f * det); osc (v.ph2, v.f / det);
                        float x = (2 * v.ph - 1) + (md != M_VOX ? (2 * v.ph2 - 1) * 0.8f : 0.0f);
                        if (md == M_VOX) { x = v.bp.p (x) * 2.5f + v.hp1.p (x) * 1.8f; v.env = atk; }
                        else { const float cut = md == M_LEAD ? 0.06f + 0.25f * bright * std::exp (-v.t / 0.25f) : 0.04f + 0.02f * bright; v.lp += (x - v.lp) * cut; v.lp2 += (v.lp - v.lp2) * cut; x = v.lp2; v.env = atk * (md == M_LEAD ? std::exp (-v.t / 2.5f) : 1.0f); }
                        y = x * 0.6f; break;
                    }
                    case M_PAD:
                    {   // due seni stonati, stereo
                        osc (v.ph, v.f * 1.003f); osc (v.ph2, v.f * 0.997f); osc (v.ph3, v.f * 2.001f);
                        v.env = atk; const float g = v.a * v.env;
                        if (! held) { v.a *= 0.99975f; if (v.a < 1e-4f) v.on = false; }
                        const float o3 = 0.18f * std::sin (tw * v.ph3);
                        outL += (std::sin (tw * v.ph) + o3) * g; outR += (std::sin (tw * v.ph2) + o3) * g; v.f = fSave; return;
                    }
                    case M_FMBELL:
                    {
                        osc (v.ph, v.f); osc (v.ph2, v.f * 3.5f);
                        y = std::sin (tw * v.ph + 2.5f * std::exp (-v.t / 0.12f) * std::sin (tw * v.ph2)); v.env = std::exp (-v.t / 0.5f) * std::min (1.0f, v.t * 800.0f); break;
                    }
                    case M_FLUTE:
                    {   // seno con soffio e vibrato che arriva dopo
                        const float vib = 1.0f + 0.004f * std::min (1.0f, juce::jmax (0.0f, v.t - 0.25f) * 3.0f) * std::sin (tw * 5.2f * v.t);
                        osc (v.ph, v.f * vib);
                        v.nz2 += (noise() - v.nz2) * 0.08f;
                        y = std::sin (tw * v.ph) + 0.12f * std::sin (tw * v.ph * 2) + v.nz2 * 0.35f * (0.4f + 0.6f * std::exp (-v.t / 0.08f));
                        v.env = atk; y *= 0.8f; break;
                    }
                    case M_SYNARP:
                    {
                        osc (v.ph, v.f); osc (v.ph2, v.f * 1.005f);
                        const float x = (2 * v.ph - 1) + (2 * v.ph2 - 1);
                        const float cut = 0.04f + 0.4f * std::exp (-v.t / 0.08f); v.lp += (x - v.lp) * cut; v.lp2 += (v.lp - v.lp2) * cut;
                        y = v.lp2 * 0.6f; v.env = std::min (1.0f, v.t * 600.0f) * std::exp (-v.t / 0.35f); break;
                    }
                    case M_WURLI:
                    {   // wurlitzer: FM con armoniche dispari e un filo di saturazione
                        osc (v.ph, v.f); osc (v.ph2, v.f * 3.0f);
                        const float idx = 1.1f * bright * std::exp (-v.t / 0.3f) + 0.2f;
                        y = std::tanh (1.6f * std::sin (tw * v.ph + idx * std::sin (tw * v.ph2))) * 0.8f;
                        v.env = atk * std::exp (-v.t / 1.8f); break;
                    }
                    case M_SUPERSAW: case M_DARKPAD:
                    {   // cinque dente di sega stonate; scuro = filtro basso e chiuso
                        static const float dt5[5] = { 1.0f, 1.0061f, 0.9941f, 1.0118f, 0.9883f };
                        float x = 0; for (int k = 0; k < 5; ++k) { v.px[k] += v.f * dt5[k] * dt; v.px[k] -= std::floor (v.px[k]); x += (2 * v.px[k] - 1) * (k == 0 ? 0.5f : 0.3f); }
                        const float cut = md == M_DARKPAD ? 0.045f + 0.02f * bright : 0.1f + 0.15f * bright * std::exp (-v.t / 0.6f);
                        v.lp += (x - v.lp) * cut; v.lp2 += (v.lp - v.lp2) * cut; y = v.lp2 * 0.45f;
                        v.env = atk * (v.lane == PAD || md == M_DARKPAD ? 1.0f : std::exp (-v.t / 3.0f)); break;
                    }
                    case M_GLASSPAD:
                    {   // pad di vetro: FM leggero che respira
                        osc (v.ph, v.f * 1.002f); osc (v.ph2, v.f * 2.0f); osc (v.ph3, v.f * 0.998f);
                        const float idx = 0.6f + 0.35f * std::sin (tw * 0.4f * v.t);
                        y = 0.6f * std::sin (tw * v.ph + idx * std::sin (tw * v.ph2)) + 0.4f * std::sin (tw * v.ph3);
                        v.env = atk; break;
                    }
                    case M_MUSICBOX:
                    {   // carillon: parziali alte non armoniche, corto e cristallino
                        osc (v.ph, v.f); osc (v.ph2, v.f * 3.0f); osc (v.ph3, v.f * 6.27f);
                        y = std::sin (tw * v.ph) + 0.4f * std::sin (tw * v.ph2) * std::exp (-v.t / 0.3f) + 0.25f * bright * std::sin (tw * v.ph3) * std::exp (-v.t / 0.06f);
                        v.env = std::min (1.0f, v.t * 1500.0f) * std::exp (-v.t / 0.9f); y *= 0.7f; break;
                    }
                    case M_MARIMBA:
                    {   // marimba: legno, quarta parziale che sparisce subito
                        osc (v.ph, v.f); osc (v.ph2, v.f * 3.93f); osc (v.ph3, v.f * 9.2f);
                        y = std::sin (tw * v.ph) + 0.5f * bright * std::sin (tw * v.ph2) * std::exp (-v.t / 0.05f) + 0.15f * std::sin (tw * v.ph3) * std::exp (-v.t / 0.012f);
                        v.env = std::min (1.0f, v.t * 1200.0f) * std::exp (-v.t / 0.4f); break;
                    }
                    case M_SQUARE:
                    {   // onda quadra filtrata: lead da videogioco / plugg
                        osc (v.ph, v.f); const float pw = 0.5f - 0.15f * std::sin (tw * 0.7f * v.t);
                        const float x = v.ph < pw ? 0.7f : -0.7f; const float cut = 0.08f + 0.22f * bright;
                        v.lp += (x - v.lp) * cut; v.lp2 += (v.lp - v.lp2) * cut; y = v.lp2 * 0.55f;
                        v.env = std::min (1.0f, v.t * 400.0f) * std::exp (-v.t / 3.0f); break;
                    }
                    case M_PLUGG:
                    {   // campana plugg: triangolo con un colpo di pitch all'attacco
                        osc (v.ph, v.f * (1.0f + 0.03f * std::exp (-v.t / 0.015f)));
                        const float tri = 1.0f - 4.0f * std::abs (v.ph - 0.5f);
                        y = 0.75f * tri + 0.3f * std::sin (tw * v.ph * 2) * std::exp (-v.t / 0.2f);
                        v.env = std::min (1.0f, v.t * 1000.0f) * std::exp (-v.t / 0.6f); break;
                    }
                    case M_SINE:
                        osc (v.ph, v.f); y = std::sin (tw * v.ph) + 0.08f * std::sin (tw * v.ph * 3); v.env = atk; y *= 0.85f; break;
                    case M_BRASS:
                    {   // ottoni: sega con filtro che si apre lento
                        osc (v.ph, v.f); osc (v.ph2, v.f * 1.003f);
                        const float x = (2 * v.ph - 1) + 0.7f * (2 * v.ph2 - 1);
                        const float cut = 0.03f + 0.12f * bright * std::min (1.0f, v.t / 0.12f) * (0.6f + 0.4f * std::exp (-v.t / 0.5f));
                        v.lp += (x - v.lp) * cut; v.lp2 += (v.lp - v.lp2) * cut; y = v.lp2 * 0.55f; v.env = atk; break;
                    }
                    default: y = 0; v.on = false; break;
                }
                v.f = fSave;
                y *= v.env;
                if (! held) { v.a *= md == M_ORGAN ? 0.998f : slow ? 0.9997f : 0.9993f; if (v.a < 1e-4f) v.on = false; }
                break;
            }
            default: break;
        }
        y *= v.a;
        if (v.lane <= PERC && v.env < 1e-4f && v.t > 0.01f) v.on = false;
        if (v.t > 20.0f) v.on = false;
        outL += y * (1.0f - v.pan); outR += y * (1.0f + v.pan);
    }
};
}
