#include <juce_audio_formats/juce_audio_formats.h>
#include "MixProcessor.h"
#include "MixEditor.h"

namespace jmx
{
const std::vector<Target>& targets()
{
    // LUFS short-term consigliati e picco massimo, sulla traccia singola dentro un mix (o sul master per gli ultimi)
    static const std::vector<Target> t = {
        { "VOCE LEAD", -18, -14, -6, "Voce principale a -18/-14 LUFS: lascia spazio al bus e al master." },
        { "VOCI DI SUPPORTO", -24, -19, -9, "Doppie, cori e ad-lib: 5-6 dB sotto la lead." },
        { "KICK", -16, -12, -4, "Cassa: picco a -4 lascia spazio all'808 sotto." },
        { "808 / BASSO", -16, -12, -4, "808 e basso: stessa zona della cassa, mai entrambi a picco insieme." },
        { "RULLANTE / CLAP", -18, -14, -5, "Rullante e clap poco sotto la cassa." },
        { "HI-HAT / PERC", -26, -20, -10, "Hat e percussioni: si sentono anche bassi." },
        { "DRUM BUS", -14, -10, -3, "Batteria intera sul bus." },
        { "CHITARRA", -22, -17, -8, "Chitarre: sotto la voce." },
        { "PIANO / KEYS", -22, -17, -8, "Piano, rhodes, organo." },
        { "SYNTH / PAD", -24, -18, -8, "Pad e synth di accompagnamento." },
        { "SAMPLE / LOOP", -20, -15, -6, "Il campione principale di un beat." },
        { "MIX BUS", -14, -10, -3, "Mix intero prima del master: niente sopra -3 dBFS." },
        { "MASTER STREAMING", -14, -10, -1, "Master per streaming: -14/-10 LUFS short-term, true peak sotto -1." },
        { "MASTER LOUD (TRAP/DRILL)", -9, -6, -1, "Master alto per trap e drill: -9/-6 LUFS, true peak sotto -1." } };
    return t;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto F = [&l] (const String& id, const String& n, NormalisableRange<float> r, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, n, r, d)); };
    auto B = [&l] (const String& id, const String& n, bool d) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, n, d)); };
    auto C = [&l] (const String& id, const String& n, StringArray s, int d) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, n, s, d)); };
    auto I = [&l] (const String& id, const String& n, int a, int b, int d) { l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, n, a, b, d)); };
    auto skew = [] (float a, float b, float c) { NormalisableRange<float> r (a, b); r.setSkewForCentre (c); return r; };
    F ("in", "Input", { -24, 24, 0.01f }, 0); F ("out", "Output", { -24, 24, 0.01f }, 0);
    B ("live", "Live (niente latenza spettrale)", false); B ("cmp", "Confronta a pari volume", false);
    StringArray tn; for (auto& t : targets()) tn.add (t.name); C ("target", "Target", tn, 0);
    I ("n", "Moduli nel rack", 0, kSlots, 0);
    B ("eq_on", "EQ on", true); I ("eq_pos", "Posizione EQ", 0, kSlots, 0);
    F ("eq_att", "EQ dinamica attacco", skew (0.5f, 100, 8), 8); F ("eq_rel", "EQ dinamica rilascio", skew (10, 1000, 120), 120);
    StringArray types; for (auto& m : mods()) types.add (m.name);
    for (int s = 0; s < kSlots; ++s)
    {
        const String n = "Slot " + String (s + 1);
        C (sid (s, "type"), n + " modulo", types, 0); B (sid (s, "byp"), n + " bypass", false); F (sid (s, "mix"), n + " mix", { 0, 1 }, 1);
        for (int i = 0; i < kP; ++i) F (sid (s, ("p" + String (i + 1)).toRawUTF8()), n + " comando " + String (i + 1), { 0, 1 }, 0);
    }
    const float defF[kBands] = { 80, 200, 400, 800, 1500, 2500, 4000, 6000, 9000, 12000, 30, 16000 };
    for (int b = 0; b < kBands; ++b)
    {
        const String n = "Banda " + String (b + 1);
        B (bid (b, "on"), n + " on", false); C (bid (b, "type"), n + " tipo", bandTypeNames(), 0);
        F (bid (b, "f"), n + " freq", skew (10, 22000, 1000), defF[b]); F (bid (b, "g"), n + " gain", { -30, 30, 0.01f }, 0); F (bid (b, "q"), n + " Q", skew (0.1f, 30, 1), 1);
        C (bid (b, "slope"), n + " pendenza", slopeNames(), 1); C (bid (b, "ch"), n + " canale", bandChNames(), 0);
        B (bid (b, "dyn"), n + " dinamica", false); F (bid (b, "thr"), n + " soglia", { -80, 0, 0.1f }, -30); F (bid (b, "range"), n + " range", { -30, 30, 0.01f }, -6);
        B (bid (b, "spec"), n + " spettrale", false); B (bid (b, "solo"), n + " solo", false);
    }
    F ("amt", "Quanto", { 0, 1 }, 1); C ("ezStyle", "Facile: tipo di voce", { "Rap", "Trap melodica", "Drill", "R&B / Pop", "Boom bap", "Parlato" }, 0); F ("ezCap", "Facile: correzione massima", { 1, 4, 0.5f }, 2);
    return l;
}
Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                                       .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, &undo, "PARAMS", layout())
{
    for (int s = 0; s < kSlots; ++s)
    {
        sp[s][0] = apvts.getRawParameterValue (sid (s, "type")); sp[s][1] = apvts.getRawParameterValue (sid (s, "byp")); sp[s][2] = apvts.getRawParameterValue (sid (s, "mix"));
        for (int i = 0; i < kP; ++i) sp[s][3 + i] = apvts.getRawParameterValue (sid (s, ("p" + juce::String (i + 1)).toRawUTF8()));
    }
    apvts.state.setProperty ("easy", true, nullptr); startTimerHz (20);   // un'istanza nuova si apre in FACILE; i progetti gia' fatti restano sul rack
}
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet();
    if (o != juce::AudioChannelSet::stereo() || ! (i == o || i == juce::AudioChannelSet::mono())) return false;
    if (l.inputBuses.size() > 1) { const auto sc = l.getChannelSet (true, 1); if (! (sc.isDisabled() || sc == juce::AudioChannelSet::stereo() || sc == juce::AudioChannelSet::mono())) return false; }
    return true;
}
void Processor::rebuild (int s)
{
    const int t = slotType (s);
    std::shared_ptr<Engine> e;
    if (t > 0)
    {
        e = std::shared_ptr<Engine> (makeEngine (t).release());
        if (e) e->prepare (sr, maxBlock);
    }
    { const juce::SpinLock::ScopedLockType l (engLock[s]); std::swap (eng[s], e); }
    if (irPath[s].isNotEmpty() && t > 0 && mod (t).kind == K_CONV) setUserIr (s, juce::File (irPath[s]));
}
void Processor::prepareToPlay (double s, int mb)
{
    sr = s; maxBlock = juce::jmax (64, mb);
    for (int k = 0; k < kSlots; ++k) { dryD[k].prepare (32768); { const juce::SpinLock::ScopedLockType l (engLock[k]); eng[k].reset(); } rebuild (k); }
    cmpD.prepare (1 << 17);
    dryL.assign ((size_t) maxBlock, 0); dryR = dryL; scL = dryL; scR = dryL; dL = dryL; dR = dryL; eqTL = dryL; eqTR = dryL;
    deltaD.prepare (1 << 17); dX = 0; dCur = -1; eqA = 1;
    eq.prepare (s, maxBlock); ana.setRate (s); amtS = value ("amt");
    loudOut.prepare (s); loudIn.prepare (s); for (auto& t : tpc) t.reset();
    lat = -1;
}
void Processor::timerCallback()
{
    easyTick();
    // un modulo che cambia si sostituisce solo dopo che il vecchio e' sfumato via (o se l'audio e' fermo)
    const double now = juce::Time::getMillisecondCounterHiRes();
    const bool audioIdle = now - lastAudioMs.load() > 250;
    for (int s = 0; s < kSlots; ++s)
    {
        const int t = slotType (s); const int have = eng[s] ? eng[s]->type : 0;
        if (t == have) { pendSince[s] = 0; continue; }
        if (pendSince[s] == 0) pendSince[s] = now;
        if (have == 0 || audioIdle || swapOk[s].exchange (false) || now - pendSince[s] > 400) { rebuild (s); pendSince[s] = 0; }
    }
}
EqSet Processor::eqSettings() const
{
    EqSet S; S.live = value ("live") > 0.5f; S.att = value ("eq_att"); S.rel = value ("eq_rel");
    for (int b = 0; b < kBands; ++b)
    {
        auto& B = S.b[b]; auto v = [this, b] (const char* w) { return valueS (bid (b, w)); };
        B.on = v ("on") > 0.5f; B.type = (int) v ("type"); B.f = v ("f"); B.g = v ("g"); B.q = v ("q"); B.slope = (int) v ("slope"); B.ch = (int) v ("ch");
        B.dyn = v ("dyn") > 0.5f; B.thr = v ("thr"); B.range = v ("range"); B.spec = v ("spec") > 0.5f; B.solo = v ("solo") > 0.5f;
    }
    return S;
}
void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int N = buffer.getNumSamples(); if (N == 0) return;
    auto main = getBusBuffer (buffer, true, 0);
    if (main.getNumChannels() == 1 || getTotalNumInputChannels() == 1) buffer.copyFrom (1, 0, buffer, 0, 0, N);
    float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (1);
    // sidechain esterno (se collegato nel DAW)
    const float* sc[2] = { nullptr, nullptr };
    if (getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        auto scb = getBusBuffer (buffer, true, 1);
        if (scb.getNumChannels() > 0) { sc[0] = scb.getReadPointer (0); sc[1] = scb.getReadPointer (scb.getNumChannels() > 1 ? 1 : 0); }
    }
    scConnected = sc[0] != nullptr;
    Ctx ctx;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) ctx.bpm = *b; if (auto q = pos->getPpqPosition()) ctx.ppq = *q; ctx.playing = pos->getIsPlaying(); }
    lastAudioMs = juce::Time::getMillisecondCounterHiRes();
    const float kS = (float) (1.0 - std::exp (-1.0 / (0.02 * sr))), step = 1.0f / (float) (0.02 * sr);
    {   // INPUT che scivola
        const float inG = juce::Decibels::decibelsToGain (value ("in"));
        if (inSm != 1.0f || inG != 1.0f) for (int i = 0; i < N; ++i) { inSm += (inG - inSm) * kS; if (std::abs (inG - inSm) < 1e-6f) inSm = inG; L[i] *= inSm; R[i] *= inSm; }
    }
    for (int i = 0; i < N; ++i) loudIn.push (L[i], R[i]);
    inS = loudIn.S;
    const bool cmp = value ("cmp") > 0.5f;
    const EqSet E = eqSettings();
    const int n = chainLen(), eqPos = juce::jlimit (0, n, juce::roundToInt (value ("eq_pos"))); const bool eqOn = value ("eq_on") > 0.5f;
    // latenza totale (per compensare il confronto e dirla al DAW)
    int total = 0; float vbuf[kSlots][kP];
    for (int s = 0; s < n; ++s) { for (int i = 0; i < kP; ++i) vbuf[s][i] = sp[s][3 + i]->load(); }
    int latS[kSlots] {};
    for (int s = 0; s < n; ++s) { const juce::SpinLock::ScopedTryLockType tl (engLock[s]); if (tl.isLocked() && eng[s] && eng[s]->type == slotType (s)) { latS[s] = eng[s]->latency (vbuf[s]); total += latS[s]; } }
    const int eqLat = eqOn ? eq.latency (E) : 0; total += eqLat;
    const int solo = soloSlot.load() < n ? soloSlot.load() : -1;
    {   // DELTA: si cambia modulo passando dal silenzio (dissolvenza), mai a meta'
        const int want = deltaSlot.load() < n ? deltaSlot.load() : -1;
        if (want != dCur && dX <= 0.0f) dCur = want;
    }
    const float dT = (dCur >= 0 && dCur == (deltaSlot.load() < n ? deltaSlot.load() : -1)) ? 1.0f : 0.0f;
    int latAfter = 0;
    if (dCur >= 0) { for (int s = dCur + 1; s < n; ++s) latAfter += latS[s]; if (eqPos > dCur) latAfter += eqLat; }
    if (total != lat) { lat = total; setLatencySamples (total); }
    for (int off = 0; off < N; off += maxBlock)
    {
        const int m = juce::jmin (maxBlock, N - off); float* l = L + off; float* r = R + off;
        // copia per il confronto, ritardata come la catena
        for (int i = 0; i < m; ++i) { float a = l[i], b = r[i]; cmpD.run (a, b, total); dryL[(size_t) i] = a; dryR[(size_t) i] = b; }
        pre.push (l, r, m);
        if (sc[0]) { ctx.scL = sc[0] + off; ctx.scR = sc[1] + off; } else { ctx.scL = ctx.scR = nullptr; }
        for (int k = 0; k <= n; ++k)
        {
            if (k == eqPos && eqOn)
            {   // in SOLO su un modulo l'EQ centrale esce sfumando (se non e' spettrale: li' la latenza resta e l'EQ pure)
                const float eT = (solo >= 0 && eqLat == 0) ? 0.0f : 1.0f;
                if (eqA >= 1.0f && eT >= 1.0f) eq.process (l, r, m, E);
                else
                {
                    std::copy (l, l + m, eqTL.begin()); std::copy (r, r + m, eqTR.begin()); eq.process (eqTL.data(), eqTR.data(), m, E);
                    for (int i = 0; i < m; ++i) { eqA = eT > eqA ? juce::jmin (1.0f, eqA + step) : juce::jmax (eT, eqA - step); l[i] += (eqTL[(size_t) i] - l[i]) * eqA; r[i] += (eqTR[(size_t) i] - r[i]) * eqA; }
                }
            }
            if (k == n) break;
            const int t = slotType (k);
            const juce::SpinLock::ScopedTryLockType tl (engLock[k]);
            if (! tl.isLocked() || ! eng[k]) { if (t == 0) actS[k] = 0; continue; }
            auto* e = eng[k].get(); const int et = e->type; const int Lk = e->latency (vbuf[k]);
            const bool byp = sp[k][1]->load() > 0.5f; const float mixT = sp[k][2]->load(); const bool send = mod (et).send;
            if (lastE[k] != e) { const bool fresh = lastE[k] == nullptr; lastE[k] = e; actS[k] = fresh ? (byp ? 0.0f : 1.0f) : 0.0f; mixS[k] = mixT; }   // modulo nuovo: entra sfumando
            const float aT = (! byp && et == t && (solo < 0 || solo == k)) ? 1.0f : 0.0f;
            if (actS[k] <= 0.0f && aT <= 0.0f)
            {   // spento, in bypass o in attesa di cambio: passa il pulito con la stessa latenza
                for (int i = 0; i < m; ++i) dryD[k].run (l[i], r[i], Lk);
                if (k == dCur) { std::fill (dL.begin(), dL.begin() + m, 0.0f); std::fill (dR.begin(), dR.begin() + m, 0.0f); }
                e->gr = 0; if (et != t) swapOk[k] = true; continue;
            }
            for (int i = 0; i < m; ++i) { float a = l[i], b = r[i]; dryD[k].run (a, b, Lk); scL[(size_t) i] = a; scR[(size_t) i] = b; }
            {   // i comandi continui scivolano (30 ms, aggiornati ogni 32 campioni); selettori e interruttori restano a scatti
                const auto& spec = mod (et).spec; const float k32 = (float) (1.0 - std::exp (-32.0 / (0.03 * sr)));
                if (! vInit[k] || lastE[k] != e) { for (int i = 0; i < kP; ++i) vS[k][i] = vbuf[k][i]; vInit[k] = true; }
                bool moving = false;
                for (int i = 0; i < kP; ++i) { if (i >= (int) spec.size()) { vS[k][i] = vbuf[k][i]; continue; } const auto& q = spec[(size_t) i]; if (q.fmt == F_ITEMS || q.fmt == F_BOOL || hidden (q)) vS[k][i] = vbuf[k][i]; else if (vS[k][i] != vbuf[k][i]) moving = true; }
                if (! moving) e->process (l, r, m, vS[k], ctx);
                else for (int o = 0, mm = 0; o < m; o += mm)
                {   // sotto-blocchi allineati al contatore libero vPh: lo scivolamento non dipende dal buffer
                    mm = juce::jmin ((int) (32u - ((vPh + (unsigned) o) & 31u)), m - o);
                    const float kk = mm == 32 ? k32 : (float) (1.0 - std::exp (-(double) mm / (0.03 * sr)));
                    for (int i = 0; i < kP; ++i) { const float t = vbuf[k][i]; float& x = vS[k][i]; if (x != t) { x += (t - x) * kk; if (std::abs (t - x) < 1e-5f) x = t; } }
                    Ctx c2 = ctx; if (c2.scL) { c2.scL += o; c2.scR += o; }
                    e->process (l + o, r + o, mm, vS[k], c2);
                }
            }
            const float wg = mod (et).wetGain; float a = actS[k], mx = mixS[k];
            for (int i = 0; i < m; ++i)
            {
                a = aT > a ? juce::jmin (1.0f, a + step) : aT < a ? juce::jmax (0.0f, a - step) : a;
                mx += (mixT - mx) * kS; if (std::abs (mixT - mx) < 1e-6f) mx = mixT;
                const float d0 = scL[(size_t) i], d1 = scR[(size_t) i];
                if (send) { const float g = wg * mx * a; l[i] = d0 + l[i] * g; r[i] = d1 + r[i] * g; }
                else { const float g = mx * a; if (g < 1.0f) { l[i] = d0 + (l[i] - d0) * g; r[i] = d1 + (r[i] - d1) * g; } }
            }
            actS[k] = a; mixS[k] = mx;
            if (k == dCur) for (int i = 0; i < m; ++i) { dL[(size_t) i] = l[i] - scL[(size_t) i]; dR[(size_t) i] = r[i] - scR[(size_t) i]; }   // quello che il modulo cambia
        }
        if (dCur >= 0 || dX > 0.0f)
        {   // DELTA: al posto dell'uscita, ritardato come il resto della catena dopo il modulo
            for (int i = 0; i < m; ++i)
            {
                float a = dCur >= 0 ? dL[(size_t) i] : 0.0f, b = dCur >= 0 ? dR[(size_t) i] : 0.0f; deltaD.run (a, b, latAfter);
                dX = dT > dX ? juce::jmin (1.0f, dX + step) : juce::jmax (0.0f, dX - step);
                l[i] += (a - l[i]) * dX; r[i] += (b - r[i]) * dX;
            }
        }
        vPh += (unsigned) m;
        const float og = juce::Decibels::decibelsToGain (value ("out"));
        if (outSm != 1.0f || og != 1.0f) for (int i = 0; i < m; ++i) { outSm += (og - outSm) * kS; if (std::abs (og - outSm) < 1e-6f) outSm = og; l[i] *= outSm; r[i] *= outSm; }
        {   // QUANTO: dosa tutto il lavoro contro il suono originale, in fase (il pulito e' ritardato come la catena)
            const float aT2 = value ("amt"); if (amtS < 1.0f || aT2 < 1.0f) for (int i = 0; i < m; ++i) { amtS += (aT2 - amtS) * kS; if (std::abs (aT2 - amtS) < 1e-5f) amtS = aT2; l[i] = dryL[(size_t) i] + (l[i] - dryL[(size_t) i]) * amtS; r[i] = dryR[(size_t) i] + (r[i] - dryR[(size_t) i]) * amtS; }
        }
        if (easy_.load (std::memory_order_relaxed) && ! cmp && cmpX <= 0 && solo < 0 && dCur < 0) { vx::Analyzer::Stamp st; st.playing = false; ana.push (l, r, m, st); }   // l'orecchio di FACILE sente quello che esce
        // confronto a pari volume: si sente il segnale originale portato allo stesso loudness (entra ed esce sfumando)
        if (cmp || cmpX > 0.0f)
        {
            const float t = (loudIn.S > -70 && lufsS.load() > -70) ? juce::Decibels::decibelsToGain (juce::jlimit (-24.0f, 24.0f, lufsS.load() - loudIn.S)) : 1.0f;
            const float xT = cmp ? 1.0f : 0.0f;
            for (int i = 0; i < m; ++i)
            {
                cmpG += (t - cmpG) * 0.0005f; cmpX = xT > cmpX ? juce::jmin (1.0f, cmpX + step) : juce::jmax (0.0f, cmpX - step);
                l[i] += (dryL[(size_t) i] * cmpG - l[i]) * cmpX; r[i] += (dryR[(size_t) i] * cmpG - r[i]) * cmpX;
            }
        }
        // meter in uscita
        if (resetMeter.exchange (false)) { loudOut.resetIntegrated(); tpHold = -100; }
        float tpk = 0, spk = 0;
        for (int i = 0; i < m; ++i)
        {
            if (! cmp) loudOut.push (l[i], r[i]);
            tpk = juce::jmax (tpk, tpc[0].push (l[i]), tpc[1].push (r[i])); spk = juce::jmax (spk, std::abs (l[i]), std::abs (r[i]));
        }
        const float tdb = juce::Decibels::gainToDecibels (tpk, -100.0f);
        tp = juce::jmax (tdb, tp.load() - 0.6f); tpHold = juce::jmax (tpHold.load(), tdb); pk = juce::jmax (juce::Decibels::gainToDecibels (spk, -100.0f), pk.load() - 0.6f);
        post.push (l, r, m);
        {   // imager: correlazione e larghezza
            double lr = 0, ll = 0, rr = 0, ms = 0, ss = 0;
            for (int i = 0; i < m; ++i) { lr += l[i] * r[i]; ll += l[i] * l[i]; rr += r[i] * r[i]; const float a = 0.5f * (l[i] + r[i]), b = 0.5f * (l[i] - r[i]); ms += a * a; ss += b * b; }
            const float c = ll * rr > 1e-12 ? (float) (lr / std::sqrt (ll * rr)) : 1.0f;
            corr = corr.load() * 0.9f + c * 0.1f; width = width.load() * 0.9f + (float) (ss / juce::jmax (1e-12, ms + ss)) * 0.1f;
        }
    }
    lufsM = loudOut.M; lufsS = loudOut.S; lufsI = loudOut.I;
}

// ======================================================================= rack
static juce::StringArray slotIds() { juce::StringArray a { "type", "byp", "mix" }; for (int i = 0; i < kP; ++i) a.add ("p" + juce::String (i + 1)); return a; }
void Processor::moveRaw (int from, int to)
{
    for (auto& w : slotIds()) { auto* a = apvts.getParameter (sid (from, w.toRawUTF8())); auto* b = apvts.getParameter (sid (to, w.toRawUTF8())); b->setValueNotifyingHost (a->getValue()); }
    { const juce::SpinLock::ScopedLockType la (engLock[juce::jmin (from, to)]); const juce::SpinLock::ScopedLockType lb (engLock[juce::jmax (from, to)]); eng[to] = eng[from]; }
    irPath[to] = irPath[from];
}
void Processor::setModule (int s, int type)
{
    const auto& d = mod (type);
    setP (sid (s, "type"), (float) type); setP (sid (s, "byp"), 0); setP (sid (s, "mix"), d.defMix);
    for (int i = 0; i < kP; ++i) { const auto& sp0 = d.spec[(size_t) i]; setP (sid (s, ("p" + juce::String (i + 1)).toRawUTF8()), hidden (sp0) ? 0.0f : specNorm (sp0, sp0.def)); }
    irPath[s] = {};
    // con l'audio che gira il cambio lo fa il timer, dopo che il vecchio modulo e' sfumato via
    if (! eng[s] || juce::Time::getMillisecondCounterHiRes() - lastAudioMs.load() > 250) rebuild (s);
}
void Processor::insertModule (int pos, int type)
{
    clearListen();
    const int n = chainLen(); if (n >= kSlots) return;
    pos = juce::jlimit (0, n, pos);
    for (int s = n; s > pos; --s) moveRaw (s - 1, s);
    { const juce::SpinLock::ScopedLockType l (engLock[pos]); eng[pos].reset(); }
    setModule (pos, type);
    setP ("n", (float) (n + 1));
    const int ep = juce::roundToInt (value ("eq_pos")); if (ep > pos) setP ("eq_pos", (float) (ep + 1));
}
void Processor::removeSlot (int s)
{
    clearListen();
    const int n = chainLen(); if (s < 0 || s >= n) return;
    for (int k = s; k < n - 1; ++k) moveRaw (k + 1, k);
    { const juce::SpinLock::ScopedLockType l (engLock[n - 1]); eng[n - 1].reset(); }
    setP (sid (n - 1, "type"), 0); irPath[n - 1] = {};
    setP ("n", (float) (n - 1));
    const int ep = juce::roundToInt (value ("eq_pos")); if (ep > s) setP ("eq_pos", (float) (ep - 1));
}
void Processor::moveSlot (int from, int to)
{
    clearListen();
    const int n = chainLen(); if (from == to || from < 0 || to < 0 || from >= n || to >= n) return;
    // salva il modulo, fai scorrere gli altri, rimettilo al posto nuovo
    std::vector<float> keep; for (auto& w : slotIds()) keep.push_back (apvts.getParameter (sid (from, w.toRawUTF8()))->getValue());
    std::shared_ptr<Engine> e; { const juce::SpinLock::ScopedLockType l (engLock[from]); e = eng[from]; } const auto ip = irPath[from];
    if (from < to) for (int k = from; k < to; ++k) moveRaw (k + 1, k); else for (int k = from; k > to; --k) moveRaw (k - 1, k);
    int i = 0; for (auto& w : slotIds()) apvts.getParameter (sid (to, w.toRawUTF8()))->setValueNotifyingHost (keep[(size_t) i++]);
    { const juce::SpinLock::ScopedLockType l (engLock[to]); eng[to] = e; } irPath[to] = ip;
}
void Processor::copySlot (int s)
{
    clip.type = slotType (s); int i = 0; for (auto& w : slotIds()) clip.v[juce::jmin (kP, i++)] = apvts.getParameter (sid (s, w.toRawUTF8()))->getValue();
    clip.v[0] = valueS (sid (s, "mix"));
    for (int k = 0; k < kP; ++k) clip.v[1 + k] = valueS (sid (s, ("p" + juce::String (k + 1)).toRawUTF8()));
}
bool Processor::pasteSlot (int s)
{
    if (clip.type <= 0) return false;
    if (s >= chainLen()) { insertModule (chainLen(), clip.type); s = chainLen() - 1; } else setModule (s, clip.type);
    setP (sid (s, "mix"), clip.v[0]); for (int k = 0; k < kP; ++k) setP (sid (s, ("p" + juce::String (k + 1)).toRawUTF8()), clip.v[1 + k]);
    return true;
}
void Processor::setUserIr (int s, const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f)); if (! rd) return;
    const int len = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 12));
    juce::AudioBuffer<float> b (2, len); rd->read (&b, 0, len, 0, true, true);
    irPath[s] = f.getFullPathName();
    const juce::SpinLock::ScopedLockType l (engLock[s]);
    if (eng[s]) eng[s]->setUserIr (std::move (b), rd->sampleRate);
}
void Processor::loadPreset (int i)
{
    clearListen();
    if (! juce::isPositiveAndBelow (i, (int) factoryPresets().size())) return;
    const auto& P = factoryPresets()[(size_t) i]; preset = i; presetName = P.cat + " | " + P.name;
    for (auto* pp : getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (pp)) if (rp->paramID != "in" && rp->paramID != "out" && rp->paramID != "live" && rp->paramID != "amt" && rp->paramID != "ezStyle" && rp->paramID != "ezCap") rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& s : irPath) s = {}; setFixes ({}); calOn = false; ana.requestReset();
    setP ("target", (float) P.target);
    for (auto& [id, v] : P.v) setP (id, v);
    for (int s = 0; s < kSlots; ++s) rebuild (s);
    resetMeter = true;
}
juce::File Processor::userPresetDir() { auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot Mixology").getChildFile ("Preset"); d.createDirectory(); return d; }
void Processor::saveUserPreset (const juce::String& name)
{
    juce::MemoryBlock mb; getStateInformation (mb);
    if (auto x = getXmlFromBinary (mb.getData(), (int) mb.getSize())) { x->setAttribute ("presetName", name); x->writeTo (userPresetDir().getChildFile (juce::File::createLegalFileName (name) + ".xml")); }
    presetName = "MIO | " + name;
}
void Processor::loadUserPreset (const juce::File& f)
{
    if (auto x = juce::XmlDocument::parse (f)) { juce::MemoryBlock mb; copyXmlToBinary (*x, mb); const bool ez = easy(); setStateInformation (mb.getData(), (int) mb.getSize()); setEasy (ez); presetName = "MIO | " + f.getFileNameWithoutExtension(); }
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto s = apvts.copyState(); s.setProperty ("preset", preset, nullptr); s.setProperty ("presetName", presetName, nullptr);
    for (int k = 0; k < kSlots; ++k) s.setProperty ("ir" + juce::String (k), irPath[k], nullptr);
    if (auto x = s.createXml()) copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*x); if (! t.isValid()) return;
        preset = t.getProperty ("preset", 0); presetName = t.getProperty ("presetName", "Init").toString();
        for (int k = 0; k < kSlots; ++k) irPath[k] = t.getProperty ("ir" + juce::String (k), "").toString();
        if (! t.hasProperty ("easy")) t.setProperty ("easy", false, nullptr); apvts.replaceState (t); calOn = false; ana.requestReset(); undo.clearUndoHistory(); clearListen();
        for (int s = 0; s < kSlots; ++s) rebuild (s);
    }
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new jmx::Processor(); }
