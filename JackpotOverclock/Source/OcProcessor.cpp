#include "OcProcessor.h"
#include "OcEditor.h"

namespace joc
{
juce::String tpId (int t, int p) { static const char* n[] = { "lvl", "pan", "tune", "dec", "cut", "drv", "snd", "shf", "mute", "solo" }; return "t" + juce::String (t) + n[p]; }

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto F = [&l] (const String& id, const String& name, NormalisableRange<float> r, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, d)); };
    auto C = [&l] (const String& id, const String& name, StringArray s, int d) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, s, d)); };
    auto B = [&l] (const String& id, const String& name, bool d) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    F ("energy", "Energia", { 0, 1 }, 0.5f); F ("density", "Densita'", { 0, 1 }, 0.5f); F ("chaos", "Caos", { 0, 1 }, 0.0f); F ("space", "Spazio", { 0, 1 }, 0.3f);
    StringArray gr; for (int i = 0; i < kGrooves; ++i) gr.add (grooveName (i));
    StringArray ge; for (int i = 0; i < genreCount(); ++i) ge.add (genName (i));
    StringArray mo; for (int i = 0; i < kMoods; ++i) mo.add (moodName (i));
    C ("groove", "Groove", gr, 3); F ("grooveAmt", "Quantita' groove", { 0, 1 }, 0.8f);
    C ("genre", "Genere", ge, 0); C ("mood", "Mood", mo, 0);
    C ("source", "Sorgente suoni", { "CYBER", "MISTO", "SOLO MIEI" }, 1);
    C ("slot", "Pattern", { "A", "B", "C", "D" }, 0);
    B ("forma", "Forma", true); B ("midiOut", "MIDI out", true); B ("internal", "Suoni interni", true);
    B ("half", "Half time", false);   // cassa, rullante, 808 e il resto a meta' tempo; hat e open hat alla loro velocita'
    StringArray gi; for (int i = 0; i < kGiri; ++i) gi.add (giroName (i));
    C ("giro", "Giro", gi, 0);         // 808 e ACID seguono un giro di accordi (gradi della scala), una battuta per accordo
    F ("master", "Volume", { -24, 6, 0.1f }, 0.0f);
    // acido
    C ("acWave", "Acid onda", { "SAW", "SQUARE" }, 0);
    F ("acCut", "Acid cutoff", { 0, 1 }, 0.35f); F ("acRes", "Acid risonanza", { 0, 1 }, 0.7f); F ("acEnv", "Acid env", { 0, 1 }, 0.6f);
    F ("acDec", "Acid decay", { 0, 1 }, 0.35f); F ("acAcc", "Acid accento", { 0, 1 }, 0.6f); F ("acDrv", "Acid drive", { 0, 1 }, 0.4f);
    StringArray keys; for (int k = 0; k < 12; ++k) keys.add (keyName (k));
    StringArray sc; for (int s = 0; s < kScales; ++s) sc.add (scaleName (s));
    C ("key", "Tonalita'", keys, 9); C ("scale", "Scala", sc, 0); C ("acOct", "Acid ottava", { "1", "2", "3" }, 1);
    for (int t = 0; t < kTracks; ++t)
    {
        const String n (trackName (t));
        F (tpId (t, TP_LEVEL), n + " volume", { -60, 6, 0.1f }, t == T_FX ? -6.0f : (t == T_OHAT || t == T_PERC ? -3.0f : 0.0f));
        F (tpId (t, TP_PAN), n + " pan", { -1, 1 }, t == T_HAT ? -0.12f : (t == T_OHAT ? 0.15f : (t == T_PERC ? 0.25f : 0.0f)));
        F (tpId (t, TP_TUNE), n + " tune", { -24, 24, 0.1f }, 0.0f);
        F (tpId (t, TP_DECAY), n + " decay", { 0, 1 }, 1.0f);
        F (tpId (t, TP_CUT), n + " filtro", { 0, 1 }, 1.0f);
        F (tpId (t, TP_DRIVE), n + " drive", { 0, 1 }, 0.0f);
        F (tpId (t, TP_SEND), n + " spazio", { 0, 1 }, t == T_SNARE || t == T_CLAP || t == T_PERC || t == T_FX ? 0.35f : (t == T_ACID ? 0.2f : 0.05f));
        F (tpId (t, TP_SHIFT), n + " spostamento", { -30, 30, 0.5f }, 0.0f);
        B (tpId (t, TP_MUTE), n + " mute", false); B (tpId (t, TP_SOLO), n + " solo", false);
    }
    return l;
}

Processor::Processor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "OC", layout())
{
    for (int t = 0; t < kTracks; ++t) for (int p = 0; p < kTParams; ++p) tpv[t][p] = apvts.getRawParameterValue (tpId (t, p));
    for (int t = 0; t < kTracks; ++t) { desc[t] = defaultDesc (t); if (t != T_ACID) snd[t] = makeCyber (desc[t]); }
    impact = makeImpact (44100);
    rng.setSeed (juce::Time::getMillisecondCounterHiRes());
    generate (0, 0, true);
    for (int k = 1; k < kPatterns; ++k) copySlot (0, k);
    forma[3] = EV_VEL; forma[7] = EV_IMPL;
}

void Processor::setP (const juce::String& id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }

// =============================================================================== pattern per genere
void Processor::clearTrack (int t) { const juce::SpinLock::ScopedLockType l (patLock); auto& T = pat[slot()].t[t]; T = TrackPat(); }
void Processor::copySlot (int from, int to) { { const juce::SpinLock::ScopedLockType l (patLock); pat[to] = pat[from]; } makeFill(); }

void Processor::generateTrack (int t, int g, int m)
{
    auto T = genTrack (t, g, m, rng);
    const juce::SpinLock::ScopedLockType l (patLock);
    pat[slot()].t[t] = T;
}

void Processor::generate (int g, int m, bool all)
{
    patRemember();
    for (int t = 0; t < kTracks; ++t) if (all || ! locks[t]) generateTrack (t, g, m);
    makeFill(); patRemember();
}
void Processor::patRemember()
{
    PatSnap s; { const juce::SpinLock::ScopedLockType l (patLock); for (int i = 0; i < kPatterns; ++i) s.p[i] = pat[i]; }
    auto same = [] (const PatSnap& a, const PatSnap& b)
    {
        for (int i = 0; i < kPatterns; ++i) for (int t = 0; t < kTracks; ++t)
        {
            const auto& x = a.p[i].t[t]; const auto& y = b.p[i].t[t]; if (x.len != y.len) return false;
            for (int s = 0; s < kSteps; ++s) { const auto& u = x.s[s]; const auto& w = y.s[s];
                if (u.on != w.on || u.vel != w.vel || u.rat != w.rat || u.prob != w.prob || u.note != w.note || u.slide != w.slide || u.acc != w.acc) return false; }
        }
        return true;
    };
    if (patIdx >= 0 && patIdx < (int) patHist.size() && same (patHist[(size_t) patIdx], s)) return;
    patHist.erase (patHist.begin() + (patIdx + 1), patHist.end());
    patHist.push_back (s); if (patHist.size() > 40) patHist.erase (patHist.begin());
    patIdx = (int) patHist.size() - 1;
}
bool Processor::patStep (int dir)
{
    patRemember();
    const int to = patIdx + dir; if (to < 0 || to >= (int) patHist.size()) return false;
    patIdx = to; { const juce::SpinLock::ScopedLockType l (patLock); for (int i = 0; i < kPatterns; ++i) pat[i] = patHist[(size_t) to].p[i]; }
    makeFill(); return true;
}

void Processor::dice()
{
    int g = juce::roundToInt (value ("genre")), m = juce::roundToInt (value ("mood"));
    if (! genreLock) { int ng; do ng = rng.nextInt (genreCount()); while (ng == g && genreCount() > 1); g = ng; setP ("genre", (float) g); }
    if (! moodLock) { int nm; do nm = rng.nextInt (kMoods); while (nm == m && kMoods > 1); m = nm; setP ("mood", (float) m); }
    generate (g, m, false);
    setP ("groove", (float) genGroove (g));
}

void Processor::mutate()
{
    patRemember();
    { const juce::SpinLock::ScopedLockType l (patLock); for (int t = 0; t < kTracks; ++t) if (! locks[t]) mutateTrack (pat[slot()].t[t], t, rng, mutaAmt.load()); }
    makeFill(); patRemember();
}

void Processor::makeFill()
{
    Pattern P; { const juce::SpinLock::ScopedLockType l (patLock); P = pat[slot()]; }
    // il fill: ultima battuta che si chiude in rullata (rullante a raffiche che crescono), cassa raddoppiata, hat a terzine
    for (int s = 8; s < 16; ++s)
    {
        auto& sn = P.t[T_SNARE].s[s]; sn.on = s % 2 == 0 || s >= 12; sn.vel = 60 + (s - 8) * 8; sn.rat = s >= 14 ? 4 : (s >= 12 ? 2 : 1);
        P.t[T_HAT].s[s].on = true; P.t[T_HAT].s[s].rat = s >= 12 ? 3 : 2;
        P.t[T_PERC].s[s].on = s % 3 == 0; P.t[T_PERC].s[s].vel = 90;
    }
    P.t[T_KICK].s[14].on = true; P.t[T_KICK].s[15].on = true;
    P.t[T_FX].s[15].on = true;
    const juce::SpinLock::ScopedLockType l (patLock); fill = P;
}

// =============================================================================== suoni
std::vector<juce::File> Processor::userPool (int t) const
{
    std::vector<juce::File> out; if (t == T_ACID) return out;
    static const char* cats[kTracks][2] = { { "KICK", "" }, { "808", "" }, { "SNARE", "" }, { "CLAP / SNAP", "" }, { "HAT", "" }, { "OPEN HAT", "CYMBAL" }, { "PERC", "TOM" }, { "FX", "" }, { "", "" } };
    static const float maxDur[kTracks] = { 1.6f, 4.0f, 1.6f, 1.6f, 1.6f, 2.5f, 1.6f, 6.0f, 0 };
    const auto base = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot Sampler").getChildFile ("Samples");
    for (auto* c : cats[t])
    {
        const juce::String cat (c); if (cat.isEmpty()) continue;
        auto dir = base.getChildFile (juce::File::createLegalFileName (cat.replace (" / ", " e ")));
        if (dir.isDirectory()) for (auto& f : dir.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg")) out.push_back (f);
        for (auto& e : sampleIndex->entries (cat)) if (e.dur <= 0 || e.dur <= maxDur[t]) out.push_back (juce::File (e.path));
    }
    return out;
}

void Processor::randomSound (int t)
{
    if (t == T_ACID) return;
    const int src = juce::roundToInt (value ("source"));
    if (src > 0)
    {
        auto pool = userPool (t);
        if (! pool.empty() && (src == 2 || rng.nextFloat() < 0.6f))
            for (int k = 0; k < 6; ++k) if (loadSample (t, pool[(size_t) rng.nextInt ((int) pool.size())])) return;
    }
    desc[t] = randomDesc (t, rng); fromFile[t] = false; filePath[t] = {};
    setSnd (t, makeCyber (desc[t]));
}

void Processor::randomKit()
{
    // come nel Sampler: 70% classico, 15% variato (accordature diverse), 15% sperimentale (accordature, drive, filtro, decay)
    const float r0 = rng.nextFloat(); const int kind = r0 < 0.7f ? 0 : (r0 < 0.85f ? 1 : 2);
    for (int t = 0; t < T_ACID; ++t)
    {
        if (locks[t]) continue;
        randomSound (t);
        for (int pp : { TP_TUNE, TP_DECAY, TP_CUT, TP_DRIVE }) if (auto* q = apvts.getParameter (tpId (t, pp))) q->setValueNotifyingHost (q->getDefaultValue());
        if (kind >= 1 && t != T_KICK && t != T_808 && rng.nextFloat() < 0.4f) setP (tpId (t, TP_TUNE), (float) (rng.nextInt (5) - 2));
        if (kind == 2)
        {
            if (rng.nextFloat() < 0.35f) setP (tpId (t, TP_TUNE), (float) (rng.nextInt (15) - 7));
            if (rng.nextFloat() < 0.3f) setP (tpId (t, TP_DRIVE), 0.2f + rng.nextFloat() * 0.5f);
            if (rng.nextFloat() < 0.25f) setP (tpId (t, TP_CUT), 0.45f + rng.nextFloat() * 0.4f);
            if (t != T_808 && rng.nextFloat() < 0.25f) setP (tpId (t, TP_DECAY), 0.25f + rng.nextFloat() * 0.5f);
        }
    }
    static const char* a[] = { "NEON", "CHROME", "ACID", "VOID", "GHOST", "STEEL", "SIGNAL", "RAIN", "BLADE", "NULL", "RONIN", "PULSE" };
    static const char* b[] = { "TEMPLE", "DISTRICT", "PROTOCOL", "SHRINE", "GRID", "RIOT", "DOJO", "SECTOR", "SYNDICATE", "CIRCUIT" };
    static const char* src[] = { "CYBER", "MISTO", "SOLO MIEI" };
    kitName = juce::String (a[rng.nextInt (12)]) + " " + b[rng.nextInt (10)] + " // " + (kind == 0 ? "classico" : kind == 1 ? "variato" : "sperimentale") + " " + src[juce::jlimit (0, 2, juce::roundToInt (value ("source")))];
    if (! locks[T_ACID]) { setP ("acWave", (float) rng.nextInt (2)); setP ("acCut", 0.2f + rng.nextFloat() * 0.35f); setP ("acRes", 0.5f + rng.nextFloat() * 0.45f); setP ("acDrv", rng.nextFloat() * 0.7f); }
}
void Processor::setVariant (int t, int vv)
{
    if (t == T_ACID) return;
    desc[t].variant = juce::jlimit (0, variantCount (t) - 1, vv); fromFile[t] = false; filePath[t] = {};
    setSnd (t, makeCyber (desc[t]));
}
bool Processor::loadSample (int t, const juce::File& f)
{
    if (t == T_ACID) return false;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); if (r == nullptr) return false;
    const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 8));
    auto s = std::make_shared<SampleData>(); s->sr = r->sampleRate; s->name = f.getFileNameWithoutExtension(); s->path = f.getFullPathName();
    s->buf.setSize (2, n); r->read (&s->buf, 0, n, 0, true, true);
    if (r->numChannels == 1) s->buf.copyFrom (1, 0, s->buf, 0, 0, n);
    fromFile[t] = true; filePath[t] = f.getFullPathName();
    setSnd (t, s); return true;
}
juce::File Processor::userFolder()
{
    auto f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Overclock");
    f.createDirectory(); return f;
}
bool Processor::saveKit (const juce::File& f)
{
    juce::XmlElement x ("OCKIT"); x.setAttribute ("name", kitName);
    for (int t = 0; t < kTracks; ++t) { auto* e = x.createNewChildElement ("T"); e->setAttribute ("i", t); e->setAttribute ("desc", descToString (desc[t])); e->setAttribute ("file", fromFile[t] ? filePath[t] : juce::String()); }
    return x.writeTo (f);
}
bool Processor::loadKit (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("OCKIT")) return false;
    kitName = x->getStringAttribute ("name", f.getFileNameWithoutExtension());
    for (auto* e : x->getChildIterator())
    {
        const int t = e->getIntAttribute ("i", -1); if (t < 0 || t >= T_ACID) continue;
        const auto file = e->getStringAttribute ("file");
        if (file.isNotEmpty() && juce::File (file).existsAsFile()) { loadSample (t, juce::File (file)); continue; }
        CyDesc d; if (descFromString (e->getStringAttribute ("desc"), d)) { desc[t] = d; fromFile[t] = false; setSnd (t, makeCyber (d)); }
    }
    return true;
}

// =============================================================================== audio
void Processor::prepareToPlay (double s, int block)
{
    sr = s;
    for (auto& b : tb) b.setSize (2, block, false, false, true);
    sendBuf.setSize (2, block, false, false, true);
    verb.prepare (sr); vp.type = pfx::Verb::PLATE; vp.decay = 2.2f; vp.preMs = 12; vp.highHz = 9000; vp.lowHz = 180;
    rec.setSize (2, (int) (sr * 2.5)); rec.clear(); recW = 0;
    acid.prepare (sr);
    for (auto& vv : v) vv.track = -1;
    queue.clear(); queue.reserve (512); pendingOffs.clear();
    for (auto& f : tf) for (auto& x : f) x.reset();
    for (auto& m : mlp) m.reset();
}

void Processor::startVoice (int t, float vel, int offset, float tuneOff)
{
    auto s = getSnd (t); if (s == nullptr || s->buf.getNumSamples() == 0) return;
    if (t == T_HAT) for (auto& vv : v) if (vv.track == T_OHAT && vv.fadeStep == 0) vv.fadeStep = 1.0f / (float) (0.006 * sr);   // l'hat chiuso strozza l'aperto
    for (auto& vv : v) if (vv.track == t && vv.fadeStep == 0 && (t == T_808)) vv.fadeStep = 1.0f / (float) (0.004 * sr);   // 808 monofonico
    auto& vo = v[nextVoice]; nextVoice = (nextVoice + 1) % kVoices;
    vo.track = t; vo.s = s; vo.pos = -offset; vo.fade = 1; vo.fadeStep = 0;
    const float tune = tv (t, TP_TUNE) + tuneOff;
    vo.rate = std::pow (2.0, tune / 12.0) * s->sr / sr;
    const float pan = tv (t, TP_PAN), g = vel;
    vo.gL = g * std::sqrt (0.5f * (1 - pan)) * 1.414f; vo.gR = g * std::sqrt (0.5f * (1 + pan)) * 1.414f;
    const float dec = tv (t, TP_DECAY);
    vo.env = 1; vo.hold = (int) (0.01 * sr);
    vo.envMul = dec >= 0.999f ? 1.0f : (float) std::exp (-1.0 / ((0.02 + dec * dec * 1.5) * sr));
}

void Processor::scheduleStep (long long g, double stepPpq, const Pattern& P)
{
    const auto& G = groove (juce::roundToInt (value ("groove")));
    const float gAmt = value ("grooveAmt"), dens = value ("density"), chaos = value ("chaos");
    const double stepLen = 0.25;
    const int bar = (int) ((g / 16) % kBars), inBar = (int) (g % 16);
    const bool formaOn = value ("forma") > 0.5f;
    int ev = formaOn ? forma[bar] : 0;
    const bool vel = live[EV_VEL].load() || ev == EV_VEL, space = live[EV_SPAZIO].load() || (ev == EV_SPAZIO && inBar >= 8);
    const bool useFill = live[EV_FILL].load() || ev == EV_FILL;
    const Pattern& Q = useFill ? fill : P;
    bool anySolo = false; for (int t = 0; t < kTracks; ++t) if (tv (t, TP_SOLO) > 0.5f) anySolo = true;
    double implP = 0;
    if (ev == EV_IMPL) implP = inBar / 16.0;
    const bool halfOn = value ("half") > 0.5f; const int giro = juce::roundToInt (value ("giro"));
    for (int t = 0; t < kTracks; ++t)
    {
        // HALF TIME: tutto tranne gli hat va a meta' velocita' (un passo ogni due); il giro segue le battute vere
        const bool half = halfOn && t != T_HAT && t != T_OHAT;
        if (half && (g % 2) != 0) continue;
        const long long gg = half ? g / 2 : g;
        const auto& T = Q.t[t]; const int s = (int) (gg % T.len); const auto& st = T.s[s];
        bool on = st.on;
        if (tv (t, TP_MUTE) > 0.5f || (anySolo && tv (t, TP_SOLO) < 0.5f)) continue;
        if (space && t != T_FX) continue;
        if (ev == EV_IMPL && inBar == 15) continue;   // il vuoto prima dell'esplosione
        float velo = st.vel / 127.0f;
        if (! on)
        {   // DENSITA' sopra meta': colpi fantasma su hat e perc
            if ((t == T_HAT || t == T_PERC) && dens > 0.55f && rng.nextFloat() < (dens - 0.55f) * 0.9f) { on = true; velo = 0.35f + rng.nextFloat() * 0.2f; }
            else continue;
        }
        else if (dens < 0.45f && ! st.acc && ! (t == T_KICK && s == 0) && rng.nextFloat() < (0.45f - dens) * 1.6f) continue;
        if (st.prob < 100 && rng.nextInt (100) >= st.prob) continue;
        int rat = st.rat;
        if (vel && (t == T_HAT || t == T_PERC || t == T_OHAT))
        {
            if (ev == EV_VEL && ! live[EV_VEL].load()) rat = juce::jmax (rat, 1 + inBar / 4);   // accelera durante la battuta
            else rat = juce::jmax (rat * 2, chaos > 0.6f ? 4 : 2);
        }
        if (ev == EV_IMPL && (t == T_HAT || t == T_PERC)) rat = juce::jmax (rat, 1 + (int) (implP * 4));   // risucchio: tutto si stringe
        if (chaos > 0.3f && t == T_HAT && rng.nextFloat() < (chaos - 0.3f) * 0.3f) rat = 2 + rng.nextInt (3);
        if (t == T_HAT || t == T_OHAT) velo *= G.acc[inBar] * gAmt + (1 - gAmt);
        // tempo: groove del passo + spinta della traccia + millisecondi della traccia + caos
        double off = (G.off[inBar] + G.trackBias[t]) * gAmt * stepLen;
        const double ms = tv (t, TP_SHIFT) + (chaos > 0 ? (rng.nextFloat() * 2 - 1) * chaos * 14.0 : 0.0);
        off += ms / 1000.0 * (uiBpm.load() / 60.0);
        const float energy = value ("energy");
        velo = juce::jlimit (0.05f, 1.2f, velo * (0.75f + energy * 0.5f) * (st.acc ? 1.15f : 1.0f));
        Event e { stepPpq + off, t, velo, st.note, st.slide, st.acc, juce::jlimit (1, 8, rat), half ? stepLen * 2 : stepLen, giroDeg (giro, (int) (g / 16)) };
        if (t == T_ACID && st.slide && rat == 1) e.slide = true;
        queue.push_back (e);
    }
    // eventi della forma che partono sul passo
    if (ev == EV_ESPL && inBar == 0) explPendingAtBar = true;
    if (ev == EV_GLITCH && inBar >= 4 && inBar % 2 == 0 && rng.nextFloat() < 0.7f + chaos * 0.3f)
    {   // fetta ripetuta per un ottavo, presa da poco prima
        glitchOn = true; gLen = (int) (sr * 60.0 / uiBpm.load() / (chaos > 0.5f && rng.nextBool() ? 8.0 : 4.0)); gStart = (recW - gLen + rec.getNumSamples()) % rec.getNumSamples(); gPos = 0;
        glitchUntil = stepPpq + 0.5;
    }
}

void Processor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples(); buf.clear();
    for (auto& b : tb) { if (b.getNumSamples() < n) b.setSize (2, n, false, false, true); b.clear(0, n); }
    if (sendBuf.getNumSamples() < n) sendBuf.setSize (2, n, false, false, true);
    sendBuf.clear();
    // trasporto
    double bpm = 140, ppq = 0; bool hostPlay = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) bpm = *b; if (auto q = pos->getPpqPosition()) ppq = *q; hostPlay = pos->getIsPlaying(); }
    uiBpm.store (bpm);
    // play: segue Ableton; il tasto del plugin ferma anche quando Ableton suona (finche' Ableton non riparte)
    if (hostPlay && ! uiHostPlay.load()) { runInternal.store (false); userStop.store (false); }
    uiHostPlay.store (hostPlay);
    const bool running = hostPlay ? ! userStop.load() : runInternal.load();
    if (! hostPlay && runInternal.load()) ppq = freePpq;
    const double ppqPerSample = bpm / 60.0 / sr, ppqEnd = ppq + n * ppqPerSample;
    // MIDI in: le note 36..44 suonano le tracce dal vivo; note-off pendenti
    juce::MidiBuffer outMidi;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) { const int t = msg.getNoteNumber() - 36; if (t >= 0 && t < T_ACID) startVoice (t, msg.getFloatVelocity(), m.samplePosition, 0); }
    }
    for (int t = 0; t < kTracks; ++t) { const float pv = pendingHit[t].exchange (0); if (pv > 0 && t != T_ACID) { startVoice (t, pv, 0, 0); if (hitFifo.getFreeSpace() > 0) { auto w = hitFifo.write (1); if (w.blockSize1) hits[w.startIndex1] = { t, pv }; } } }

    if (running)
    {
        if (! wasRunning || lastPpq < 0 || ppq < lastPpq - 0.01 || ppq > lastPpq + 1.0)
        {   // partenza o salto: si riparte dal passo corrente
            queue.clear(); nextStep = (long long) std::ceil (ppq / 0.25 - 1e-6);
            if (std::abs (ppq - nextStep * 0.25) > 1e-4 && ppq > nextStep * 0.25 - 0.25) {}
        }
        const double look = 0.25;
        Pattern P; { const juce::SpinLock::ScopedLockType l (patLock); P = pat[slot()]; }
        while (nextStep * 0.25 < ppqEnd + look) { scheduleStep (nextStep, nextStep * 0.25, P); ++nextStep; }
        const long long cur = (long long) std::floor (ppq / 0.25);
        uiStep.store ((int) (cur % 16)); uiBar.store ((int) ((cur / 16) % kBars)); uiG.store (cur);
        // battuta: esplosione automatica dopo un'implosione
        const int bar = (int) ((cur / 16) % kBars);
        if (bar != lastBar)
        {
            const int prev = (bar + kBars - 1) % kBars;
            if (value ("forma") > 0.5f && forma[prev] == EV_IMPL && lastBar >= 0) explPendingAtBar = true;
            lastBar = bar;
        }
        // implosione dalla forma: avanzamento nella battuta
        float implP = 0;
        if (value ("forma") > 0.5f && forma[bar] == EV_IMPL) implP = (float) std::fmod (ppq / 4.0, 1.0);
        // implosione dal vivo: cresce finche' tieni, esplode quando lasci
        const bool li = live[EV_IMPL].load();
        if (li && ! liveImplWas) liveImplStart = ppq;
        if (li) implP = juce::jmax (implP, (float) juce::jmin (1.0, (ppq - liveImplStart) / 4.0));
        if (! li && liveImplWas) explPendingAtBar = true;
        liveImplWas = li;
        if (live[EV_ESPL].exchange (false)) explPendingAtBar = true;
        uiImpl.store (implP);
        // filtro del master che si chiude con l'implosione
        const double fc = 20000.0 * std::pow (0.015, implP * implP);
        for (auto& m : mlp) m.set (sr, fc, 0.9 + implP * 2.5);
        if (explPendingAtBar)
        {
            explPendingAtBar = false; explEnv = 1; widthEnv = 1;
            auto& vo = v[nextVoice]; nextVoice = (nextVoice + 1) % kVoices; vo.track = T_FX; vo.s = impact; vo.pos = 0; vo.rate = impact->sr / sr; vo.gL = vo.gR = 1.1f; vo.env = 1; vo.envMul = 1; vo.fade = 1; vo.fadeStep = 0; vo.hold = 0;
            if (hitFifo.getFreeSpace() > 0) { auto w = hitFifo.write (1); if (w.blockSize1) hits[w.startIndex1] = { -1, 1.0f }; }
        }
        // glitch dal vivo
        if (live[EV_GLITCH].load() && ! glitchOn)
        {
            glitchOn = true; gLen = (int) (sr * 60.0 / bpm / (value ("chaos") > 0.5f ? 8.0 : 4.0)); gStart = (recW - gLen + rec.getNumSamples()) % rec.getNumSamples(); gPos = 0; glitchUntil = 1e18;
        }
        if (! live[EV_GLITCH].load() && glitchUntil > 1e17) glitchOn = false, glitchUntil = -1;
        if (glitchOn && glitchUntil < 1e17 && ppq > glitchUntil) glitchOn = false;
        uiGlitch.store (glitchOn ? 1.0f : 0.0f);
        uiSpeed.store (live[EV_VEL].load() || (value ("forma") > 0.5f && forma[bar] == EV_VEL) ? 1.0f : 0.0f);
        uiSpace.store (live[EV_SPAZIO].load() || (value ("forma") > 0.5f && forma[bar] == EV_SPAZIO && (cur % 16) >= 8) ? 1.0f : 0.0f);

        // gli eventi del blocco diventano voci (e note MIDI)
        const bool internal = value ("internal") > 0.5f, mOut = value ("midiOut") > 0.5f;
        const int key = juce::roundToInt (value ("key")), sc = juce::roundToInt (value ("scale")), oct = juce::roundToInt (value ("acOct"));
        std::vector<Event> keep; keep.reserve (queue.size());
        for (auto& e : queue)
        {
            if (e.ppq >= ppqEnd) { keep.push_back (e); continue; }
            for (int k = 0; k < e.rat; ++k)
            {
                const double tp = e.ppq + k * e.stepLen / e.rat;
                if (tp >= ppqEnd) { Event r = e; r.ppq = tp; r.rat = 1; r.stepLen = e.stepLen / e.rat; r.vel *= 0.85f; keep.push_back (r); continue; }
                const int off = juce::jlimit (0, n - 1, (int) ((tp - ppq) / ppqPerSample));
                const float vel = e.vel * (k == 0 ? 1.0f : 0.78f + 0.15f * k / e.rat);
                if (e.track == T_ACID)
                {
                    const int midiNote = 24 + 12 * oct + key + degreeSemis (sc, e.note + e.deg) + 12;
                    if (internal) { acidPending.push_back ({ off, midiNote, e.slide && k == 0, e.acc, vel }); }
                    if (mOut) { outMidi.addEvent (juce::MidiMessage::noteOn (2, midiNote, (juce::uint8) juce::jlimit (1, 127, (int) (vel * 110))), off); pendingOffs.push_back ({ off + (int) (e.stepLen / e.rat / ppqPerSample * 0.9), 1000 + midiNote }); }
                }
                else
                {
                    float tuneOff = 0;
                    if (uiImpl.load() > 0) tuneOff = -12.0f * uiImpl.load() * uiImpl.load();
                    if (value ("chaos") > 0.4f && (e.track == T_PERC || e.track == T_FX)) tuneOff += (rng.nextFloat() * 2 - 1) * value ("chaos") * 5;
                    if (e.track == T_808) { const int dd = degreeSemis (sc, e.note + e.deg); tuneOff += (float) (dd > 7 ? dd - 12 : dd); }   // il giro resta nel registro basso
                    if (internal) startVoice (e.track, vel, off, tuneOff);
                    if (mOut) { const int nn = 36 + e.track; outMidi.addEvent (juce::MidiMessage::noteOn (1, nn, (juce::uint8) juce::jlimit (1, 127, (int) (vel * 110))), off); pendingOffs.push_back ({ off + (int) (0.1 * sr), nn }); }
                }
                if (hitFifo.getFreeSpace() > 0) { auto w = hitFifo.write (1); if (w.blockSize1) hits[w.startIndex1] = { e.track, vel }; }
            }
        }
        queue.swap (keep);
        if (runInternal.load() && ! hostPlay) freePpq = ppqEnd;
        lastPpq = ppqEnd;
    }
    else
    {
        lastPpq = -1; uiStep.store (-1); uiG.store (-1); queue.clear();
        if (wasRunning) { acid.noteOff(); glitchOn = false; glitchUntil = -1; explPendingAtBar = false; uiImpl.store (0); uiGlitch.store (0); uiSpeed.store (0); uiSpace.store (0); liveImplWas = false; for (auto& m : mlp) m.reset(); }
    }
    wasRunning = running;
    for (auto& po : pendingOffs) { if (po.first < n) outMidi.addEvent (juce::MidiMessage::noteOff (po.second >= 1000 ? 2 : 1, po.second % 1000), juce::jmax (0, po.first)); po.first -= n; }
    pendingOffs.erase (std::remove_if (pendingOffs.begin(), pendingOffs.end(), [] (auto& x) { return x.first < 0; }), pendingOffs.end());

    // ---------------- voci campionate nelle tracce
    for (auto& vo : v)
    {
        if (vo.track < 0 || vo.s == nullptr) continue;
        auto& out = tb[vo.track]; const auto& sb = vo.s->buf; const int len = sb.getNumSamples();
        const float* l = sb.getReadPointer (0); const float* r = sb.getReadPointer (sb.getNumChannels() > 1 ? 1 : 0);
        float* ol = out.getWritePointer (0); float* orr = out.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            if (vo.pos < 0) { vo.pos += 1; continue; }
            const int ip = (int) vo.pos; if (ip >= len - 1) { vo.track = -1; vo.s = nullptr; break; }
            const float fr = (float) (vo.pos - ip);
            const float sl = l[ip] + (l[ip + 1] - l[ip]) * fr, srr = r[ip] + (r[ip + 1] - r[ip]) * fr;
            if (vo.hold > 0) --vo.hold; else vo.env *= vo.envMul;
            if (vo.fadeStep > 0) { vo.fade -= vo.fadeStep; if (vo.fade <= 0) { vo.track = -1; vo.s = nullptr; break; } }
            const float a = vo.env * vo.fade;
            ol[i] += sl * vo.gL * a; orr[i] += srr * vo.gR * a;
            vo.pos += vo.rate;
            if (vo.env < 0.0005f) { vo.track = -1; vo.s = nullptr; break; }
        }
    }
    // ---------------- acido
    {
        const int wave = juce::roundToInt (value ("acWave")); const float cut = value ("acCut"), res = value ("acRes"), em = value ("acEnv"), dec = value ("acDec"), acc = value ("acAcc"), drv = value ("acDrv");
        float* ol = tb[T_ACID].getWritePointer (0); float* orr = tb[T_ACID].getWritePointer (1);
        size_t pi = 0; std::sort (acidPending.begin(), acidPending.end(), [] (auto& a, auto& b) { return a.off < b.off; });
        const float tuneA = tv (T_ACID, TP_TUNE);
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            while (pi < acidPending.size() && acidPending[pi].off <= i)
            {
                const auto& a = acidPending[pi++];
                acid.noteOn (440.0 * std::pow (2.0, (a.note + tuneA - 69) / 12.0), a.slide, a.acc, a.vel);
                acidHold = (int) (sr * 60.0 / uiBpm.load() / 4.0 * (a.slide ? 1.05 : 0.6));
            }
            if (acidHold > 0 && --acidHold == 0) acid.noteOff();
            const float y = acid.tick (wave, cut, res, em, dec, acc, drv);
            ol[i] = y; orr[i] = y; pk = juce::jmax (pk, std::abs (y));
            if ((i & 7) == 0) { const int w = scopeW.load(); scope[w & 255] = y; scopeW.store ((w + 1) & 255); }
        }
        acidPending.clear(); uiAcid.store (pk);
    }
    // ---------------- bus delle tracce: filtro, drive, volume, mandata
    bool anySolo = false; for (int t = 0; t < kTracks; ++t) if (tv (t, TP_SOLO) > 0.5f) anySolo = true;
    const float spaceMacro = value ("space");
    for (int t = 0; t < kTracks; ++t)
    {
        auto& b = tb[t];
        const float cut = tv (t, TP_CUT);
        if (cut < 0.999f) { if (std::abs (cut - lastCut[t]) > 1e-4f) { const double fc = 120.0 * std::pow (2.0, cut * 7.4); tf[t][0].set (sr, fc, 0.8); tf[t][1].set (sr, fc, 0.8); lastCut[t] = cut; }
            for (int c = 0; c < 2; ++c) { auto* d = b.getWritePointer (c); for (int i = 0; i < n; ++i) d[i] = tf[t][c].lp (d[i]); } }
        const float drv = tv (t, TP_DRIVE);
        if (drv > 0.001f) { const float k = 1 + drv * 12, norm = 1.0f / std::tanh (k * 0.5f); for (int c = 0; c < 2; ++c) { auto* d = b.getWritePointer (c); for (int i = 0; i < n; ++i) d[i] = std::tanh (d[i] * k * 0.5f) * norm * 0.85f; } }
        const bool mute = tv (t, TP_MUTE) > 0.5f || (anySolo && tv (t, TP_SOLO) < 0.5f);
        const float g = mute ? 0.0f : juce::Decibels::decibelsToGain (tv (t, TP_LEVEL), -59.9f);
        float pan = t == T_ACID ? tv (t, TP_PAN) : 0.0f;   // le voci hanno gia' il pan
        const float gl = g * (pan > 0 ? 1 - pan : 1.0f), gr = g * (pan < 0 ? 1 + pan : 1.0f);
        const float snd = tv (t, TP_SEND) * (0.4f + spaceMacro * 1.6f) * (1.0f + explEnv * 2.0f);
        buf.addFrom (0, 0, b, 0, 0, n, gl); buf.addFrom (1, 0, b, 1, 0, n, gr);
        if (snd > 0.001f) { sendBuf.addFrom (0, 0, b, 0, 0, n, gl * snd); sendBuf.addFrom (1, 0, b, 1, 0, n, gr * snd); }
    }
    buf.applyGain (0.5f); sendBuf.applyGain (0.5f);   // margine: nove tracce sommate
    // ---------------- riverbero
    {
        juce::AudioBuffer<float> wet (2, n);
        vp.decay = 1.6f + value ("space") * 2.6f + uiImpl.load() * 2.0f;
        verb.process (sendBuf.getReadPointer (0), sendBuf.getReadPointer (1), wet.getWritePointer (0), wet.getWritePointer (1), n, vp);
        buf.addFrom (0, 0, wet, 0, 0, n, 0.7f); buf.addFrom (1, 0, wet, 1, 0, n, 0.7f);
    }
    // ---------------- master: implosione, glitch, energia, esplosione, larghezza
    const float implP = uiImpl.load(), energy = value ("energy");
    for (int i = 0; i < n; ++i)
    {
        float l = buf.getSample (0, i), r = buf.getSample (1, i);
        if (implP > 0.001f) { l = mlp[0].lp (l) * (1.0f - implP * 0.35f); r = mlp[1].lp (r) * (1.0f - implP * 0.35f); }
        rec.setSample (0, recW, l); rec.setSample (1, recW, r); recW = (recW + 1) % rec.getNumSamples();
        if (glitchOn && gLen > 0)
        {
            const int rp = (gStart + gPos) % rec.getNumSamples();
            const float e = gPos < 64 ? gPos / 64.0f : (gPos > gLen - 64 ? (gLen - gPos) / 64.0f : 1.0f);
            l = rec.getSample (0, rp) * e; r = rec.getSample (1, rp) * e;
            l = std::round (l * 64) / 64; r = std::round (r * 64) / 64;
            if (++gPos >= gLen) gPos = 0;
        }
        // energia: piu' spinta e saturazione; esplosione: colpo di drive che scende
        const float drive = 1.0f + juce::jmax (0.0f, energy - 0.5f) * 5.0f + explEnv * 2.5f;
        if (drive > 1.01f) { const float nrm = 1.0f / std::tanh (drive * 0.6f); l = std::tanh (l * drive * 0.6f) * nrm * 0.9f; r = std::tanh (r * drive * 0.6f) * nrm * 0.9f; }
        if (energy < 0.5f) { const float k = 0.6f + energy * 0.8f; l *= k; r *= k; }
        if (widthEnv > 0.001f) { const float m = 0.5f * (l + r), s = 0.5f * (l - r) * (1.0f + widthEnv * 1.8f); l = m + s; r = m - s; }
        explEnv *= 0.99995f; widthEnv *= 0.99993f; if (explEnv < 1e-4f) explEnv = 0; if (widthEnv < 1e-4f) widthEnv = 0;
        buf.setSample (0, i, l); buf.setSample (1, i, r);
    }
    uiExpl.store (explEnv);
    buf.applyGain (juce::Decibels::decibelsToGain (value ("master")));
    float pk = 0;
    for (int c = 0; c < 2; ++c) { auto* d = buf.getWritePointer (c); for (int i = 0; i < n; ++i) { const float a = std::abs (d[i]); if (a > 0.9f) d[i] = (d[i] > 0 ? 1.0f : -1.0f) * (0.9f + 0.09f * std::tanh ((a - 0.9f) / 0.09f)); pk = juce::jmax (pk, std::abs (d[i])); } }
    uiLevel.store (juce::jmax (pk, uiLevel.load() * 0.85f));
    midi.swapWith (outMidi);
}

// =============================================================================== stato
void Processor::getStateInformation (juce::MemoryBlock& mb)
{
    auto st = apvts.copyState(); std::unique_ptr<juce::XmlElement> x (st.createXml());
    auto* k = x->createNewChildElement ("OCDATA");
    k->setAttribute ("kit", kitName);
    { juce::String f; for (int b = 0; b < kBars; ++b) f << forma[b] << ","; k->setAttribute ("forma", f); }
    { juce::String l; for (auto b : locks) l << (b ? "1" : "0"); k->setAttribute ("locks", l); }
    k->setAttribute ("glock", genreLock); k->setAttribute ("mlock", moodLock); k->setAttribute ("mutaAmt", (double) mutaAmt.load());
    for (int t = 0; t < kTracks; ++t) { auto* e = k->createNewChildElement ("SND"); e->setAttribute ("i", t); e->setAttribute ("desc", descToString (desc[t])); e->setAttribute ("file", fromFile[t] ? filePath[t] : juce::String()); }
    const juce::SpinLock::ScopedLockType l (patLock);
    for (int p = 0; p < kPatterns; ++p)
        for (int t = 0; t < kTracks; ++t)
        {
            auto* e = k->createNewChildElement ("TP"); e->setAttribute ("p", p); e->setAttribute ("t", t); e->setAttribute ("len", pat[p].t[t].len);
            juce::String s; for (auto& z : pat[p].t[t].s) s << (z.on ? 1 : 0) << "." << z.vel << "." << z.rat << "." << z.prob << "." << z.note << "." << (z.slide ? 1 : 0) << "." << (z.acc ? 1 : 0) << ";";
            e->setAttribute ("s", s);
        }
    copyXmlToBinary (*x, mb);
}
void Processor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (x == nullptr) return;
    if (auto* k = x->getChildByName ("OCDATA"))
    {
        kitName = k->getStringAttribute ("kit", kitName);
        { auto f = juce::StringArray::fromTokens (k->getStringAttribute ("forma"), ",", ""); for (int b = 0; b < kBars && b < f.size(); ++b) forma[b] = juce::jlimit (0, kEv - 1, f[b].getIntValue()); }
        { const auto l = k->getStringAttribute ("locks"); for (int t = 0; t < kTracks && t < l.length(); ++t) locks[t] = l[t] == '1'; }
        genreLock = k->getBoolAttribute ("glock"); moodLock = k->getBoolAttribute ("mlock"); mutaAmt = (float) juce::jlimit (0.01, 1.0, k->getDoubleAttribute ("mutaAmt", 0.35));
        for (auto* e : k->getChildWithTagNameIterator ("SND"))
        {
            const int t = e->getIntAttribute ("i", -1); if (t < 0 || t >= kTracks) continue;
            CyDesc d; if (descFromString (e->getStringAttribute ("desc"), d)) desc[t] = d;
            const auto f = e->getStringAttribute ("file");
            if (t != T_ACID) { if (f.isNotEmpty() && juce::File (f).existsAsFile()) loadSample (t, juce::File (f)); else { fromFile[t] = false; setSnd (t, makeCyber (desc[t])); } }
        }
        {
            const juce::SpinLock::ScopedLockType l (patLock);
            for (auto* e : k->getChildWithTagNameIterator ("TP"))
            {
                const int p = e->getIntAttribute ("p"), t = e->getIntAttribute ("t"); if (p < 0 || p >= kPatterns || t < 0 || t >= kTracks) continue;
                pat[p].t[t].len = juce::jlimit (1, kSteps, e->getIntAttribute ("len", 16));
                auto ss = juce::StringArray::fromTokens (e->getStringAttribute ("s"), ";", "");
                for (int s = 0; s < kSteps && s < ss.size(); ++s)
                {
                    auto f = juce::StringArray::fromTokens (ss[s], ".", ""); if (f.size() < 7) continue;
                    auto& z = pat[p].t[t].s[s]; z.on = f[0] == "1"; z.vel = f[1].getIntValue(); z.rat = juce::jlimit (1, 8, f[2].getIntValue()); z.prob = f[3].getIntValue(); z.note = f[4].getIntValue(); z.slide = f[5] == "1"; z.acc = f[6] == "1";
                }
            }
        }
        x->removeChildElement (k, true);
    }
    apvts.replaceState (juce::ValueTree::fromXml (*x));
    makeFill();
}

void Processor::togglePlay()
{
    if (uiHostPlay.load()) userStop.store (! userStop.load());
    else runInternal.store (! runInternal.load());
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new joc::Processor(); }
