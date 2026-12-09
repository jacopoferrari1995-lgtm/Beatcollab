#include "MrProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "MrEditor.h"

namespace mr
{
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Modo", StringArray { "SENSORE", "RADAR" }, 0));
    StringArray roles; for (int r = 0; r < kRoles; ++r) roles.add (roleName (r));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "role", 1 }, "Ruolo", roles, OTHER));
    StringArray refs; for (int r = 0; r < kRefs; ++r) refs.add (refName (r));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ref", 1 }, "Riferimento", refs, R_TRAP));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "span", 1 }, "Media", StringArray { "ULTIMI SECONDI", "TUTTO IL BRANO" }, 1));
    StringArray so { "OFF" }; for (int f = 0; f < NF; ++f) so.add (fasciaName (f));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "solo", 1 }, "Ascolta fascia", so, 0));
    return l;
}
static juce::int64 newId() { static std::atomic<juce::int64> c { 1 }; return (juce::int64) juce::Time::currentTimeMillis() * 1000 + c.fetch_add (1); }
Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", layout()), myId (newId())
{
    for (int b = 0; b < NB; ++b) { mBands[b] = -120; sBands[b] = -120; }
    startTimerHz (20);
}
void Processor::prepareToPlay (double s, int maxBlock)
{
    sr = s; bank.prepare (sr); hop = (int) (sr * 0.021); hopN = 0;
    km.prepare (sr); tpk.prepare (juce::jmax (512, maxBlock)); punch.prepare (sr);
    scan.setRate (s); soloCur = 0; soloG = 0; dryG = 1; for (auto& c : sf) for (auto& b : c) b.reset();
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; midi.clear();
    const int N = buffer.getNumSamples(); const float* L = buffer.getReadPointer (0); const float* R = buffer.getReadPointer (1);
    const bool isRadar = radar();
    if (isRadar)
    {
        hub().radarStamp = nowMs();
        scan.push (L, R, N);
        if (punchReset.exchange (false)) { punch.prepare (sr); corrAcc = 0; corrN = 0; corrSong = 1; }
        const float tp = juce::Decibels::gainToDecibels (tpk.process (L, R, N) + 1e-9f);
        tpNow = juce::jmax (tp, tpNow.load() - 0.4f * N / 512.0f);
        if (auto* ph = getPlayHead()) if (auto p = ph->getPosition())
        {
            playing = p->getIsPlaying(); if (auto q = p->getPpqPosition()) ppq = *q; if (auto b = p->getBpm()) bpm = *b;
            if (auto ts = p->getTimeSignature()) beatsPerBar = juce::jmax (1, ts->numerator * 4 / juce::jmax (1, ts->denominator));
        }
    }
    else
    {
        if (slot < 0 || hub().s[slot].owner.load() != myId) { slot = claim (myId); if (slot >= 0 && trackName.isNotEmpty()) hub().s[slot].setName (trackName); }
    }
    const float a = 1.0f - std::exp (-6.2832f * 120.0f / (float) sr);
    for (int i = 0; i < N; ++i)
    {
        const float m = 0.5f * (L[i] + R[i]), s = 0.5f * (L[i] - R[i]);
        bank.push (m);
        lpM1 += a * (m - lpM1); lpM2 += a * (lpM1 - lpM2); lpS1 += a * (s - lpS1); lpS2 += a * (lpS1 - lpS2);
        eMid += (double) lpM2 * lpM2; eSide += (double) lpS2 * lpS2;
        pk = juce::jmax (pk, std::abs (L[i]), std::abs (R[i])); rms += (double) m * m;
        if (isRadar)
        {
            cLR += (double) L[i] * R[i]; cLL += (double) L[i] * L[i]; cRR += (double) R[i] * R[i];
            if (km.push (L[i], R[i]))
            {
                lufsM = km.lm; lufsS = km.ls;
                if (playing.load (std::memory_order_relaxed)) { hist.addM (km.lm); hist.addS (km.ls); }
                if (cLL + cRR > 1e-7 * km.blk)
                {   // in silenzio la correlazione non vuol dire niente: non si aggiorna
                    const float c = (float) (cLR / std::sqrt (cLL * cRR + 1e-12)); corr = c;
                    if (playing.load (std::memory_order_relaxed)) { corrAcc += c; ++corrN; corrSong = (float) (corrAcc / corrN); }
                }
                cLR = cLL = cRR = 0;
            }
            if (playing.load (std::memory_order_relaxed)) punch.push (m);
        }
        if (++hopN >= hop)
        {
            float bd[NB]; bank.take (bd);
            const float lvl = (float) (10 * std::log10 (rms / hopN + 1e-12)), pkDb = juce::Decibels::gainToDecibels (pk + 1e-9f);
            const float side = eMid > 1e-10 ? (float) (10 * std::log10 (eSide / eMid + 1e-12)) : -100.0f;
            crestS += 0.2f * ((pkDb - lvl) - crestS);
            if (isRadar)
            {
                double sub = 0, mid = 0; for (int b = 0; b < NB; ++b) { mBands[b] = mBands[b].load() * 0.6f + 0.4f * bd[b]; const double e = std::pow (10.0, bd[b] / 10); if (bandHz (b) < 100) sub += e; else if (bandHz (b) > 300 && bandHz (b) < 3000) mid += e; }
                if (lvl > -50) lowMid = lowMid.load() * 0.9f + 0.1f * (float) (10 * std::log10 ((sub + 1e-12) / (mid + 1e-12)));
                mPeak = juce::jmax (pkDb, mPeak.load() - 0.5f);
            }
            else if (slot >= 0)
            {
                auto& S = hub().s[slot];
                for (int b = 0; b < NB; ++b) { S.bands[b] = S.bands[b].load() * 0.5f + 0.5f * bd[b]; sBands[b] = S.bands[b].load(); }
                S.lvl = lvl; S.peak = juce::jmax (pkDb, S.peak.load() - 0.3f); S.sideLo = S.sideLo.load() * 0.9f + 0.1f * side; S.crest = crestS;
                S.role = juce::roundToInt (v ("role")); S.stamp = nowMs();
            }
            if (isRadar) songPeak = juce::jmax (songPeak.load(), pkDb);
            hopN = 0; rms = 0; pk = 0; eMid = eSide = 0;
        }
    }
    if (isRadar)
    {
        punchV = punch.value(); punchN = punch.cnt;
        if (playing.load()) { const float t = tpNow.load(); if (t > tpSong.load()) tpSong = t; }
        // A/B con la traccia di riferimento (allo stesso volume del mix) e ascolto in mono
        const bool ab = abOn.load(), mo = monoOn.load();
        if (ab || abG > 1e-4f || mo || monoG > 1e-4f)
        {
            float* W[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };
            const float k = 1.0f - std::exp (-1.0f / (0.015f * (float) sr));
            const juce::SpinLock::ScopedTryLockType tl (refAudioLock);
            const RefAudio* ra = tl.isLocked() && refAudio != nullptr && refAudio->buf.getNumSamples() > 4 ? refAudio.get() : nullptr;
            const float g = juce::Decibels::decibelsToGain (abGainDb.load()); const int len = ra ? ra->buf.getNumSamples() : 0; const double step = ra ? ra->sr / sr : 1.0;
            for (int i = 0; i < N; ++i)
            {
                abG += ((ab && ra ? 1.0f : 0.0f) - abG) * k; monoG += ((mo ? 1.0f : 0.0f) - monoG) * k;
                float l = W[0][i], r = W[1][i];
                if (ra && abG > 1e-4f)
                {
                    const juce::int64 i0 = (juce::int64) refPos; const float t = (float) (refPos - (double) i0);
                    auto at = [&] (int c, juce::int64 j) { j %= len; if (j < 0) j += len; return ra->buf.getSample (c, (int) j); };
                    auto herm = [&] (int c) { const float y0 = at (c, i0 - 1), y1 = at (c, i0), y2 = at (c, i0 + 1), y3 = at (c, i0 + 2);
                                              const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * t + c2) * t + c1) * t + y1; };
                    l += (herm (0) * g - l) * abG; r += (herm (1) * g - r) * abG;
                }
                if (ra && ab) { refPos += step; if (refPos >= len) refPos -= len; }
                if (monoG > 1e-4f) { const float mm = 0.5f * (l + r); l += (mm - l) * monoG; r += (mm - r) * monoG; }
                W[0][i] = l; W[1][i] = r;
            }
        }
    }
    // ASCOLTA FASCIA: sul master si sente solo quella zona (cambio con dissolvenza, mai uno scatto)
    const int want = isRadar ? soloNow() : 0;
    if (want != 0 || soloCur != 0 || soloG > 0)
    {
        float* W[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };
        const float k = 1.0f - std::exp (-1.0f / (0.012f * (float) sr));
        for (int i = 0; i < N; ++i)
        {
            if (want != soloCur)
            {
                if (soloCur == 0) { soloCur = want; setSoloFilters (want); }
                else if (soloG < 0.002f) { soloCur = want; if (want) setSoloFilters (want); }
            }
            const float gT = soloCur != 0 && want == soloCur ? 1.0f : 0.0f, dT = want == 0 ? 1.0f : 0.0f;
            soloG += (gT - soloG) * k; dryG += (dT - dryG) * k;
            for (int c = 0; c < 2; ++c)
            {
                const float x = W[c][i]; float y = 0;
                if (soloCur != 0) { y = x; for (auto& b : sf[c]) y = b.p (y); }
                W[c][i] = x * dryG + y * soloG;
            }
        }
        if (want == 0 && soloG < 1e-4f) { soloCur = 0; soloG = 0; dryG = 1; }
    }
}
void Processor::setSoloFilters (int f)
{   // fascia f (1..7): passa-alto al bordo basso, passa-basso al bordo alto, 24 dB/ott
    const int fa = f - 1; const double lo = fasciaEdge (fa), hi = fasciaEdge (fa + 1);
    auto make = [this] (BQ& b, bool high, double fc)
    {
        fc = juce::jlimit (10.0, sr * 0.45, fc); const double w = juce::MathConstants<double>::twoPi * fc / sr, c = std::cos (w), al = std::sin (w) / (2 * 0.70710678), a0 = 1 + al;
        if (high) { b.b0 = (float) ((1 + c) / 2 / a0); b.b1 = (float) (-(1 + c) / a0); } else { b.b0 = (float) ((1 - c) / 2 / a0); b.b1 = (float) ((1 - c) / a0); }
        b.b2 = b.b0; b.a1 = (float) (-2 * c / a0); b.a2 = (float) ((1 - al) / a0); b.reset();
    };
    auto pass = [] (BQ& b) { b = BQ(); };
    for (int c = 0; c < 2; ++c)
    {
        if (fa > 0) { make (sf[c][0], true, lo); make (sf[c][1], true, lo); } else { pass (sf[c][0]); pass (sf[c][1]); }
        if (fa < NF - 1) { make (sf[c][2], false, hi); make (sf[c][3], false, hi); } else { pass (sf[c][2]); pass (sf[c][3]); }
    }
}

// ------------------------------------------------------------------------------------------------ il radar: chi crea il problema e dove
void Processor::addIssue (int type, const juce::String& key, const juce::String& who, const juce::String& what, const juce::String& fix, float hz, float sev, int bar)
{
    const juce::ScopedLock l (issueLock);
    auto& is = issues[juce::String (type) + "|" + key];
    is.type = type; is.who = who; is.what = what; is.fix = fix; is.hz = hz; is.sev = juce::jmax (is.sev, sev); ++is.count; is.last = nowMs();
    if (is.bars.empty() || is.bars.back() != bar) { if (is.bars.size() < 400) is.bars.push_back (bar); }
    barFlags[bar] |= 1 << type;
}
void Processor::evaluate()
{
    if (! radar() || ! playing.load()) return;
    const int bpb = beatsPerBar.load(); const double q = ppq.load(); const int bar = (int) std::floor (q / bpb) + 1, beatKey = (int) std::floor (q);
    lastBar = bar;
    auto& H = hub();
    struct T { int i; int role; juce::String name; float bands[NB]; float lvl, peak, side, crest; };
    std::vector<T> tr;
    for (int i = 0; i < MAXS; ++i)
    {
        auto& S = H.s[i]; if (! S.alive()) continue;
        T t; t.i = i; t.role = S.role.load(); t.name = S.getName(); if (t.name.isEmpty()) t.name = roleName (t.role);
        for (int b = 0; b < NB; ++b) t.bands[b] = S.bands[b].load(); t.lvl = S.lvl.load(); t.peak = S.peak.load(); t.side = S.sideLo.load(); t.crest = S.crest.load();
        tr.push_back (t);
    }
    auto once = [&] (int type) { if (lastBeatKey[type] == beatKey + 1) return false; lastBeatKey[type] = beatKey + 1; return true; };
    // 1) cassa e 808 / basso nella stessa banda bassa nello stesso momento
    for (auto& k : tr) if (k.role == KICK && k.lvl > -40)
        for (auto& bs : tr) if (bs.role == BASS && bs.lvl > -40)
        {
            int bestB = -1; float bestV = -200;
            for (int b = 0; b < NB && bandHz (b) < 150; ++b) { const float lo = juce::jmin (k.bands[b], bs.bands[b]); if (k.bands[b] > -36 && bs.bands[b] > -36 && std::abs (k.bands[b] - bs.bands[b]) < 8 && lo > bestV) { bestV = lo; bestB = b; } }
            if (bestB >= 0 && once (KICK808))
                addIssue (KICK808, k.name + "+" + bs.name, k.name + " e " + bs.name, "si coprono a " + juce::String (juce::roundToInt (bandHz (bestB))) + " Hz",
                          juce::String::fromUTF8 ("Ducking dell'808 sulla cassa (808 Studio, DUCKING 30-50%) oppure cassa e 808 su frequenze diverse."), bandHz (bestB), 2, bar);
        }
    // 2) voce coperta nella zona delle parole
    for (auto& vo : tr) if (vo.role == VOICE && vo.lvl > -40)
    {
        int hits = 0; float worst = 0; int culprit = -1; float cE = -200;
        for (int b = 0; b < NB; ++b)
        {
            const float hz = bandHz (b); if (hz < 1000 || hz > 5500) continue;
            double others = 0; for (auto& o : tr) if (o.role != VOICE) others += std::pow (10.0, o.bands[b] / 10);
            const float oDb = (float) (10 * std::log10 (others + 1e-12));
            if (oDb > vo.bands[b] - 3) { ++hits; worst = juce::jmax (worst, oDb - vo.bands[b] + 3); for (int j = 0; j < (int) tr.size(); ++j) if (tr[(size_t) j].role != VOICE && tr[(size_t) j].bands[b] > cE) { cE = tr[(size_t) j].bands[b]; culprit = j; } }
        }
        if (hits >= 2 && culprit >= 0 && once (VOICEMASK))
            addIssue (VOICEMASK, vo.name + "+" + tr[(size_t) culprit].name, tr[(size_t) culprit].name + juce::String::fromUTF8 (" copre ") + vo.name, juce::String::fromUTF8 ("nella zona delle parole (1-5 kHz)"),
                      juce::String::fromUTF8 ("Vocal Radar sul beat, oppure abbassa ") + tr[(size_t) culprit].name + " di 2-3 dB tra 2 e 4 kHz.", 2500, juce::jmin (3.0f, 1 + worst / 6), bar);
    }
    // 3) troppi bassi sul master
    // (solo con sensori: chi porta i bassi in eccesso rispetto al riferimento del genere; senza sensori ci pensa l'analisi del master)
    if (! tr.empty() && rep.ready && (rep.dev[0] > refTol (0) || rep.dev[1] > refTol (1)) && once (LOWEND))
    {
        juce::String who = "il mix"; float best = -200;
        for (auto& t : tr) { double e = 0; for (int b = 0; b < NB && bandHz (b) < 100; ++b) e += std::pow (10.0, t.bands[b] / 10); const float d = (float) (10 * std::log10 (e + 1e-12)); if (d > best) { best = d; who = t.name; } }
        addIssue (LOWEND, who, who, juce::String::fromUTF8 ("sotto i 100 Hz e' ") + juce::String (lowMid.load(), 1) + " dB sopra i medi", juce::String::fromUTF8 ("Abbassa i sub di ") + who + " di 2-3 dB o taglia sotto i 30 Hz.", 60, 1, bar);
    }
    // 4) bassi larghi in stereo
    for (auto& t : tr) if (t.lvl > -40 && t.side > -12 && (t.role == BASS || t.role == KICK || t.role == PAD || t.role == OTHER || t.role == MELODY))
        if (once (WIDELOW)) addIssue (WIDELOW, t.name, t.name, juce::String::fromUTF8 ("ha i bassi (sotto 120 Hz) larghi in stereo"), juce::String::fromUTF8 ("Mono sotto 120 Hz (808 Studio: MONO SUB) su ") + t.name + ".", 80, 1, bar);
    // 5) picchi
    for (auto& t : tr) if (t.peak > -1.0f && t.crest > 18 && once (PEAKS))
        addIssue (PEAKS, t.name, t.name, juce::String::fromUTF8 ("picchi a ") + juce::String (t.peak, 1) + " dB con transienti molto piu' alti del corpo", juce::String::fromUTF8 ("Clipper o compressore veloce su ") + t.name + juce::String::fromUTF8 (", oppure abbassa il volume del clip."), 0, 1, bar);
    if (mPeak.load() > -0.3f && once (PEAKS)) addIssue (PEAKS, "master", "Master", juce::String::fromUTF8 ("arriva a 0 dB: rischio clipping"), juce::String::fromUTF8 ("Abbassa il master di qualche dB o metti un limiter alla fine."), 0, 2, bar);
    // 6) loudness
    if (lufsS.load() > -6.5f && once (LOUD)) addIssue (LOUD, "alto", "Master", "LUFS breve a " + juce::String (lufsS.load(), 1) + juce::String::fromUTF8 (": molto schiacciato"), juce::String::fromUTF8 ("Per Spotify -14, per un beat da vendere -9/-8: oltre -7 perdi i colpi."), 0, 1, bar);
}
void Processor::timerCallback()
{
    evaluate();
    if (! radar()) return;
    scan.pump (ppq.load(), beatsPerBar.load(), playing.load(), bpm.load());
    if (playing.load())
    {   // loudness della battuta (la momentanea guarda 400 ms indietro: si arretra di 200 ms)
        const int bpb = juce::jmax (1, beatsPerBar.load()); const double q = ppq.load() - 0.2 * bpm.load() / 60.0;
        scan.addBarLoud ((int) std::floor (q / bpb) + 1, lufsM.load());
    }
    {   // A/B: il riferimento suona alla loudness del mix
        const float mixL = hist.count() > 30 ? hist.integrated() : (lufsS.load() > -60 ? lufsS.load() : -14.0f);
        float refL = -14; { const juce::SpinLock::ScopedLockType l (refAudioLock); if (refAudio) refL = refAudio->lufs; }
        abGainDb = juce::jlimit (-30.0f, 24.0f, mixL - refL);
    }
    if (++anaTick % 20 == 0)   // una volta al secondo un nuovo referto, e nel report resta tutto quello che si e' visto
    {
        rep = makeReport();
        if (rep.ready) log.merge (rep.advice, rep.seconds, playing.load() ? (int) std::floor (ppq.load() / juce::jmax (1, beatsPerBar.load())) + 1 : 0, [] (const Advice& a) { return a.fascia; });
    }
}
juce::String Processor::reportText() const
{
    auto U = [] (const char* x) { return juce::String::fromUTF8 (x); };
    const auto& R = rep; juce::String m;
    if (R.ready)
    {
        m << U ("Riferimento: ") << R.refLabel << "\n" << R.summary << "\n\n" << U ("FASCE (dB rispetto al riferimento, tolleranza tra parentesi, side %)") << "\n";
        for (int f = 0; f < NF; ++f) m << "  " << juce::String (fasciaName (f)).paddedRight (' ', 9) << (R.dev[f] >= 0 ? "+" : "") << juce::String (R.dev[f], 1) << "  (" << juce::String (R.tol[f], 1) << ")  side " << juce::roundToInt (R.side[f]) << "%  " << fasciaRange (f) << "\n";
        m << "\n";
        if (R.lufsI > -60) m << U ("Loudness brano: ") << juce::String (R.lufsI, 1) << U (" LUFS (riferimento ") << juce::String (R.refL, 1) << U (")  -  LRA ") << juce::String (R.lra, 1) << U (" LU  -  true peak ") << juce::String (R.peak, 1) << U (" dBTP  -  PLR ") << juce::String (R.plr, 1) << " dB\n";
        m << U ("Correlazione: ") << juce::String (R.corr, 2) << (R.punch > 0 ? U ("  -  punch dei bassi ") + juce::String (R.punch, 1) + " dB" : juce::String()) << "\n";
        for (auto& r : R.res) m << U ("Risonanza: ") << juce::roundToInt (r.first) << " Hz +" << juce::String (r.second, 1) << " dB\n";
    }
    return log.asText (U ("JACKPOT MIX RADAR - report del ") + juce::Time::getCurrentTime().formatted ("%d/%m/%Y %H:%M"), m);
}
Report Processor::makeReport()
{
    Extras X; X.corr = corrSong.load(); X.lufsI = hist.integrated(); X.lra = hist.lra(); X.tp = tpSong.load(); X.punch = punchV.load(); X.punchN = punchN.load();
    TrackRef tr; if (useTrack.load() && refState.load() == 2) { tr = trackCopy(); X.tr = &tr; }
    return scan.analyse (juce::roundToInt (v ("ref")), v ("span") > 0.5f, X);
}

// ------------------------------------------------------------------------------------------------ traccia di riferimento
struct Processor::Loader : juce::Thread
{
    Processor& p; juce::File file;
    Loader (Processor& pp, const juce::File& f) : juce::Thread ("MixRadar reference"), p (pp), file (f) {}
    ~Loader() override { stopThread (6000); }
    void fail (const char* why) { p.refErr = juce::String::fromUTF8 (why); p.refState = 3; }
    void run() override
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (file));
        if (rd == nullptr) { fail ("file non leggibile (usa WAV, AIFF, FLAC o MP3)"); return; }
        const double fsr = rd->sampleRate; if (fsr < 8000) { fail ("file non leggibile"); return; }
        const juce::int64 total = std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (fsr * 600));
        if (total < fsr * 5) { fail ("traccia troppo corta (servono almeno 5 secondi)"); return; }
        const int keep = (int) std::min<juce::int64> (total, (juce::int64) (fsr * 300));   // per l'A/B bastano 5 minuti
        auto sc = std::make_unique<Scan>(); sc->setRate (fsr);
        KMeter k; k.prepare (fsr); auto h = std::make_unique<LoudHist>(); TruePeak tp; tp.prepare (16384); Punch pu; pu.prepare (fsr); float tpMax = 0;
        auto ra = std::make_unique<RefAudio>(); ra->buf.setSize (2, keep); ra->sr = fsr;
        juce::AudioBuffer<float> chunk (2, 16384);
        for (juce::int64 pos = 0; pos < total; pos += 16384)
        {
            if (threadShouldExit()) return;
            const int n = (int) std::min<juce::int64> (16384, total - pos);
            chunk.clear(); rd->read (&chunk, 0, n, pos, true, true); if (rd->numChannels == 1) chunk.copyFrom (1, 0, chunk, 0, 0, n);
            const float* L = chunk.getReadPointer (0); const float* R = chunk.getReadPointer (1);
            for (int i = 0; i < n; ++i) { if (k.push (L[i], R[i])) { h->addM (k.lm); h->addS (k.ls); } pu.push (0.5f * (L[i] + R[i])); }
            tpMax = juce::jmax (tpMax, tp.process (L, R, n));
            sc->push (L, R, n); sc->pump (0, 4, false);
            if (pos < keep) { const int c = (int) std::min<juce::int64> (n, keep - pos); ra->buf.copyFrom (0, (int) pos, chunk, 0, 0, c); ra->buf.copyFrom (1, (int) pos, chunk, 1, 0, c); }
        }
        if (sc->frames() < 40) { fail ("traccia muta"); return; }
        TrackRef T; sc->profile (T); T.name = file.getFileNameWithoutExtension(); T.seconds = (float) (total / fsr);
        T.lufsI = h->integrated(); T.lra = h->lra(); T.tp = juce::Decibels::gainToDecibels (tpMax + 1e-9f); T.plr = T.tp - T.lufsI; T.punch = pu.value(); T.ok = true;
        ra->lufs = T.lufsI;
        { const juce::ScopedLock l (p.trackLock); p.track = T; }
        { const juce::SpinLock::ScopedLockType l (p.refAudioLock); p.refAudio.swap (ra); p.refPos = 0; }
        p.refState = 2; p.useTrack = p.useTrackAfterLoad.exchange (true);
    }
};
void Processor::loadReference (const juce::File& f)
{
    loader.reset(); abOn = false; refPath = f.getFullPathName(); refErr = {}; refState = 1;
    loader = std::make_unique<Loader> (*this, f); loader->startThread();
}
void Processor::unloadReference()
{
    loader.reset(); abOn = false; useTrack = false; refState = 0; refPath = {};
    { const juce::ScopedLock l (trackLock); track = {}; }
    std::unique_ptr<RefAudio> old; { const juce::SpinLock::ScopedLockType l (refAudioLock); old.swap (refAudio); }
}

void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto st = apvts.copyState(); st.setProperty ("refPath", refPath, nullptr); st.setProperty ("useTrack", useTrack.load(), nullptr);
    if (auto x = st.createXml()) copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*x); if (! t.isValid()) return;
        const juce::String rp = t.getProperty ("refPath").toString(); const bool ut = t.getProperty ("useTrack", false);
        apvts.replaceState (t); setV ("solo", 0);
        if (rp.isNotEmpty() && juce::File (rp).existsAsFile()) { if (rp != refPath || refState.load() != 2) { useTrackAfterLoad = ut; loadReference (juce::File (rp)); } else useTrack = ut; }
    }
}
Processor::~Processor() { stopTimer(); loader.reset(); if (slot >= 0) { hub().s[slot].stamp = 0; hub().s[slot].owner = 0; } }
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new mr::Processor(); }
