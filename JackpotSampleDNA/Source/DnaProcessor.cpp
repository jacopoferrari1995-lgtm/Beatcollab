#include "DnaProcessor.h"
#include "DnaEditor.h"

namespace dna
{
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chop", 1 }, "Modo di taglio", StringArray { "SMART", "TRANSIENTI", "GRIGLIA", "ARMONIA" }, 0));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "count", 1 }, "Slice", 2, 32, 16));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sens", 1 }, "Sensibilita", NormalisableRange<float> (0, 1), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "pitch", 1 }, "Pitch", NormalisableRange<float> (-24, 24, 1), 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "att", 1 }, "Attacco", NormalisableRange<float> (0, 200, 0.1f, 0.5f), 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "rel", 1 }, "Rilascio", NormalisableRange<float> (5, 2000, 1, 0.4f), 30));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "play", 1 }, "Suona", StringArray { "ONE SHOT", "FINCHE' TIENI" }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "choke", 1 }, "Choke", true));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "gain", 1 }, "Volume", NormalisableRange<float> (-24, 12, 0.1f), 0));
    // DATAMOSH: una slice suona col "movimento" (inviluppo) di se stessa ma con il suono di un'altra, e ogni tanto si incanta. A zero non fa nulla.
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mosh", 1 }, "Datamosh", NormalisableRange<float> (0, 1), 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mgrain", 1 }, "Grana mosh", NormalisableRange<float> (0, 1), 0.35f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mchaos", 1 }, "Caos mosh", NormalisableRange<float> (0, 1), 0.5f));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "mseed", 1 }, "Combinazione mosh", 0, 9999, 1));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "ion", 1 }, "Idea segue Ableton", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "istyle", 1 }, "Rimescola", StringArray { "SIMILI", "ACCORDI", "FOLLE" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "iamt", 1 }, "Quanto cambia", NormalisableRange<float> (0.05f, 1), 0.45f));
    return l;
}
Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "PARAMS", layout())
{
    fm.registerBasicFormats();
    for (auto& p : playing) p = 0;
    for (auto id : { "chop", "count", "sens" }) apvts.addParameterListener (id, this);
    startTimer (500);
}
Processor::~Processor() { stopTimer(); cancelPendingUpdate(); for (auto id : { "chop", "count", "sens" }) apvts.removeParameterListener (id, this); while (busy.load()) juce::Thread::sleep (10); }
void Processor::prepareToPlay (double s, int) { sr = s; for (auto& v : voices) v.on = false; gainS = juce::Decibels::decibelsToGain (v ("gain")); }

bool Processor::loadFile (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); if (r == nullptr) { status = "Formato non letto"; return false; }
    const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 90.0));
    juce::AudioBuffer<float> b ((int) juce::jmax (1u, juce::jmin (2u, r->numChannels)), n); r->read (&b, 0, n, 0, true, b.getNumChannels() > 1);
    path = f.getFullPathName();
    loadBuffer (std::move (b), r->sampleRate, f.getFileNameWithoutExtension());
    return true;
}
void Processor::loadBuffer (juce::AudioBuffer<float>&& b, double fileSr, const juce::String& name)
{
    raw = std::make_shared<juce::AudioBuffer<float>> (std::move (b)); rawSr = fileSr; variant = 0;
    auto k = std::make_shared<Kit>(); k->audio.makeCopyOf (*raw); k->sr = fileSr; k->starts = { 0 }; k->name = name;
    publish (std::shared_ptr<const Kit> (k));
    reanalyse = true; rechop();
}
void Processor::rechop()
{
    if (raw == nullptr) return;
    if (reanalyse)
    {
        if (busy.exchange (true)) { triggerAsyncUpdate(); return; }
        reanalyse = false; status = "Analisi...";
        auto src = raw; const double s = rawSr; const float sens = v ("sens");
        juce::Thread::launch ([this, src, s, sens]
        {
            auto an = std::make_shared<Analysis> (analyse (*src, s, sens));
            std::atomic_store (&anPtr, std::shared_ptr<const Analysis> (an));
            busy = false; status = {};
            triggerAsyncUpdate();
        });
        return;
    }
    auto an = analysis(); auto old = kit(); if (an == nullptr || old == nullptr) return; freshIdea();
    auto k = std::make_shared<Kit>(); k->audio.makeCopyOf (*raw); k->sr = rawSr; k->name = old->name;
    k->starts = chop (*an, juce::roundToInt (v ("chop")), juce::roundToInt (v ("count")), variant.load(), *raw);
    publish (std::shared_ptr<const Kit> (k));
}
void Processor::halveBpm() { auto a = analysis(); if (a == nullptr) return; auto c = std::make_shared<Analysis> (*a); c->bpm *= 0.5f; std::atomic_store (&anPtr, std::shared_ptr<const Analysis> (c)); rechop(); }
void Processor::doubleBpm() { auto a = analysis(); if (a == nullptr) return; auto c = std::make_shared<Analysis> (*a); c->bpm *= 2.0f; std::atomic_store (&anPtr, std::shared_ptr<const Analysis> (c)); rechop(); }

// ------------------------------------------------------------------------------------------------ rimescola
void Processor::freshIdea()
{   // sample nuovo o tempo cambiato: fila nuova, nell'ordine giusto; quella salvata nel progetto si rimette al suo posto
    auto a = analysis(); if (a == nullptr) return; auto I = makeIdea (*a); auto o = idea(); if (o != nullptr && o->n == I.n && std::abs (o->d - I.d) < 1e-6 && std::abs (o->first - I.first) < 1e-6 && wantIdea.isEmpty()) return;
    if (wantIdea.isNotEmpty()) { ideaFrom (I, wantIdea); wantIdea = {}; } past.clear(); publishIdea (std::move (I));
}
void Processor::newIdea()
{
    auto a = analysis(); auto o = idea(); if (a == nullptr || o == nullptr || o->n == 0) return; past.push_back (ideaText (*o)); if (past.size() > 40) past.erase (past.begin()); const auto before = ideaText (*o);
    for (int tr = 0; tr < 12; ++tr) { Idea I = *o; shuffle (I, *a, juce::roundToInt (v ("istyle")), v ("iamt"), juce::Random::getSystemRandom().nextInt (1 << 30)); if (tr < 11 && (ideaText (I) == before || I.changed() == 0)) continue; publishIdea (std::move (I)); return; }
}
void Processor::backIdea() { auto o = idea(); if (past.empty() || o == nullptr) return; Idea I = *o; if (ideaFrom (I, past.back())) publishIdea (std::move (I)); past.pop_back(); }
void Processor::clearIdea() { auto o = idea(); if (o == nullptr || o->n == 0) return; past.push_back (ideaText (*o)); Idea I = *o; for (int i = 0; i < I.n; ++i) I.t[(size_t) i] = { i, FX_NONE, false }; publishIdea (std::move (I)); }
void Processor::toggleLock (int i) { auto o = idea(); if (o == nullptr || ! juce::isPositiveAndBelow (i, o->n)) return; Idea I = *o; I.t[(size_t) i].lock = ! I.t[(size_t) i].lock; publishIdea (std::move (I)); }
juce::File Processor::writeLoop()
{
    auto k = kit(); auto I = idea(); if (k == nullptr || I == nullptr || I->n == 0) return {}; const int n = (int) std::llround (I->n * I->d * k->sr); juce::AudioBuffer<float> b (2, n); b.clear(); const Src S { { k->audio.getReadPointer (0), k->audio.getReadPointer (juce::jmin (1, k->audio.getNumChannels() - 1)) }, k->audio.getNumSamples(), k->sr };
    for (int i = 0; i < n; ++i) { const double t = i / k->sr; const int st = juce::jmin (I->n - 1, (int) (t / I->d)); float l = 0, r = 0; playTile (*I, S, st, t - st * I->d, I->d, l, r); b.setSample (0, i, l); b.setSample (1, i, r); }
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Sample DNA").getChildFile ("Idee"); dir.createDirectory(); auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (k->name.substring (0, 40) + " idea " + juce::String (I->bpm, 1).replace (".0", "") + " bpm"), ".wav", false);
    juce::WavAudioFormat w; auto os = std::make_unique<juce::FileOutputStream> (f); if (os->failedToOpen()) return {}; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), k->sr, 2, 24, {}, 0)); if (wr == nullptr) return {}; os.release(); wr->writeFromAudioSampleBuffer (b, 0, n); return f;
}
juce::File Processor::writeMidi()
{
    auto k = kit(); auto a = analysis(); if (k == nullptr || a == nullptr || k->starts.empty()) return {};
    const double bpm = a->bpm > 0 ? a->bpm : 120.0, ppq = 960.0;
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpm)), 0);
    const int nS = (int) k->starts.size();
    for (int i = 0; i < nS && i < 32; ++i)
    {
        const double t0 = k->starts[(size_t) i] / k->sr, t1 = (i + 1 < nS ? k->starts[(size_t) i + 1] : k->audio.getNumSamples()) / k->sr;
        const double b0 = t0 * bpm / 60.0 * ppq, b1 = t1 * bpm / 60.0 * ppq;
        seq.addEvent (juce::MidiMessage::noteOn (1, 36 + i, (juce::uint8) 100), b0);
        seq.addEvent (juce::MidiMessage::noteOff (1, 36 + i), juce::jmax (b0 + 10, b1 - 5));
    }
    seq.updateMatchedPairs();
    juce::MidiFile mf; mf.setTicksPerQuarterNote ((int) ppq); mf.addTrack (seq);
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Sample DNA"); dir.createDirectory();
    auto f = dir.getChildFile (k->name + " - " + modeName (juce::roundToInt (v ("chop"))) + " " + juce::String (nS) + " slice.mid");
    f.deleteFile(); juce::FileOutputStream os (f); if (os.openedOk()) mf.writeTo (os);
    return f;
}

void Processor::startVoice (int slice, int note, float vel)
{
    auto k = kit(); if (k == nullptr || slice < 0 || slice >= (int) k->starts.size()) return;
    if (v ("choke") > 0.5f) for (auto& vv : voices) if (vv.on) vv.stage = 2;
    Voice* best = nullptr; for (auto& vv : voices) if (! vv.on) { best = &vv; break; }
    if (best == nullptr) { best = &voices[0]; for (auto& vv : voices) if (vv.env * vv.vel < best->env * best->vel) best = &vv; }   // si ruba la voce piu' bassa
    best->on = true; best->slice = slice; best->note = note; best->pos = k->starts[(size_t) slice];
    best->end = slice + 1 < (int) k->starts.size() ? k->starts[(size_t) slice + 1] : k->audio.getNumSamples();
    best->rate = k->sr / sr * std::pow (2.0, v ("pitch") / 12.0); best->env = 0; best->vel = vel; best->stage = 0;
    // datamosh: la scelta dipende solo da combinazione + slice, cosi' la stessa slice si "rompe" sempre nello stesso modo finche' non chiedi un NUOVO MOSH
    const int nS = (int) k->starts.size(); const int seed = juce::roundToInt (v ("mseed"));
    juce::Random h ((juce::int64) seed * 7919 + slice * 104729 + 17);
    const float roll = h.nextFloat();
    best->moshed = nS > 1 && roll < v ("mosh");
    if (best->moshed)
    {
        int d = h.nextInt (nS - 1); if (d >= slice) ++d;
        best->ds = k->starts[(size_t) d]; best->de = d + 1 < nS ? k->starts[(size_t) d + 1] : k->audio.getNumSamples();
        if (best->de - best->ds < 64) best->moshed = false;
        best->dpos = best->ds; best->eo = best->ed = 0; best->mg = 1; best->frz = 0; best->rng.setSeed ((juce::int64) seed * 31 + slice);
    }
}
void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; buffer.clear();
    audioKit = kit(); const Kit* k = audioKit.get(); const int N = buffer.getNumSamples();   // il kit vecchio lo libera il timer, non l'audio
    if (k == nullptr) return;
    const int pv = preview.exchange (-1); if (pv >= 0) startVoice (pv, -2, 0.85f);
    const float att = 1.0f / juce::jmax (1.0f, v ("att") * 0.001f * (float) sr), rel = std::exp (-1.0f / juce::jmax (1.0f, v ("rel") * 0.001f * (float) sr));
    const bool gate = v ("play") > 0.5f; const float gT = juce::Decibels::decibelsToGain (v ("gain")), gk = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));
    float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (1);
    const float* aL = k->audio.getReadPointer (0); const float* aR = k->audio.getReadPointer (juce::jmin (1, k->audio.getNumChannels() - 1));
    const int len = k->audio.getNumSamples();
    const float moshAmt = v ("mosh"), mGrain = v ("mgrain"), mChaos = v ("mchaos");
    const float envA = 1.0f - std::exp (-1.0f / (0.004f * (float) sr)), envR = 1.0f - std::exp (-1.0f / (0.04f * (float) sr));
    auto it = midi.begin();
    for (int i = 0; i < N; ++i)
    {
        for (; it != midi.end() && (*it).samplePosition <= i; ++it)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn()) startVoice (m.getNoteNumber() - 36, m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff() && gate) for (auto& vv : voices) if (vv.on && vv.note == m.getNoteNumber()) vv.stage = 2;
        }
        float l = 0, r = 0; gainS += (gT - gainS) * gk; const float g = gainS;
        for (auto& vv : voices)
        {
            if (! vv.on) continue;
            if (vv.stage == 0) { vv.env += att; if (vv.env >= 1) { vv.env = 1; vv.stage = 1; } }
            else if (vv.stage == 2) { vv.env *= rel; if (vv.env < 1e-4f) { vv.on = false; continue; } }
            const int p0 = (int) vv.pos; const float fr = (float) (vv.pos - p0);
            if (p0 + 2 >= len || vv.pos >= vv.end) { if (vv.stage != 2) vv.stage = 2; if (p0 + 2 >= len) { vv.on = false; continue; } }
            // fine della slice: piccola dissolvenza per non fare click
            const float tail = (float) juce::jlimit (0.0, 1.0, (vv.end - vv.pos) / (0.004 * k->sr));
            const float gg = vv.env * vv.vel * g * (vv.stage == 2 && vv.pos >= vv.end ? 0.0f : juce::jmin (1.0f, tail + (vv.pos >= vv.end ? 0.0f : 0.0f)));
            // interpolazione a 4 punti (Hermite): piu' pulita della lineare quando si traspone
            auto herm = [&] (const float* a) { const float xm = a[juce::jmax (0, p0 - 1)], x0 = a[p0], x1 = a[p0 + 1], x2 = a[p0 + 2];
                                               const float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1); return ((c3 * fr + c2) * fr + c1) * fr + x0; };
            float oL = herm (aL), oR = herm (aR);
            if (vv.moshed && moshAmt > 0)
            {
                // suono preso dalla slice "donatrice", col movimento (volume nel tempo) della slice suonata
                double rp = vv.dpos;
                if (vv.frz > 0) { rp = vv.fStart + std::fmod (vv.fPos, (double) vv.fLen); vv.fPos += vv.rate; --vv.frz; }
                else if (vv.rng.nextFloat() < mChaos * 6.0f / (float) sr) { vv.fLen = juce::jmax (32, (int) ((0.006 + mGrain * 0.09) * k->sr)); vv.fStart = juce::jmax ((double) vv.ds, vv.dpos - vv.fLen); vv.fPos = 0; vv.frz = (int) (vv.fLen / vv.rate * (2 + vv.rng.nextInt (5))); }
                const int q0 = juce::jlimit (1, len - 3, (int) rp); const float qf = (float) (rp - q0);
                auto hd = [&] (const float* a) { const float xm = a[q0 - 1], x0 = a[q0], x1 = a[q0 + 1], x2 = a[q0 + 2];
                                                 const float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1); return ((c3 * qf + c2) * qf + c1) * qf + x0; };
                float dL = hd (aL), dR = hd (aR);
                // finestra corta ai bordi del pezzo incantato (niente click quando ricomincia)
                if (vv.frz > 0) { const double fp = std::fmod (vv.fPos, (double) vv.fLen); const float w = (float) juce::jmin (1.0, juce::jmin (fp, vv.fLen - fp) / (0.002 * k->sr)); dL *= w; dR *= w; }
                const float ao = 0.5f * (std::abs (oL) + std::abs (oR)), ad = 0.5f * (std::abs (dL) + std::abs (dR));
                vv.eo += (ao - vv.eo) * (ao > vv.eo ? envA : envR); vv.ed += (ad - vv.ed) * (ad > vv.ed ? envA : envR);
                const float gt = juce::jlimit (0.0f, 2.5f, vv.eo / (vv.ed + 2e-3f)); vv.mg += (gt - vv.mg) * 0.003f;
                const float b = juce::jmin (1.0f, moshAmt * 1.6f);
                oL += (dL * vv.mg - oL) * b; oR += (dR * vv.mg - oR) * b;
                vv.dpos += vv.rate; if (vv.dpos >= vv.de - 3) vv.dpos = vv.ds + 1;
            }
            l += oL * gg; r += oR * gg;
            vv.pos += vv.rate;
        }
        L[i] = l; R[i] = r;
    }
    {   // l'idea: a tempo con Ableton (SEGUE ABLETON) o da sola al suo tempo (SUONA)
        aIdea = idea(); const Idea* I = aIdea.get(); double ppq = 0, bpm = I != nullptr ? I->bpm : 120; bool on = false; if (I != nullptr && I->n > 0)
        {
            if (v ("ion") > 0.5f) if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) if (p->getIsPlaying()) if (auto q = p->getPpqPosition()) { on = true; ppq = *q; if (auto b = p->getBpm()) bpm = *b; }
            const bool own = ! on && ideaPlay.load(); if (own) ppq = ideaPos; const bool run = on || own; const float st = 1.0f / (float) (0.004 * sr); const Src S { { aL, aR }, len, k->sr }; const double inc = bpm / 60.0 / sr, D = 60.0 / bpm / I->div;
            if (run) ideaListen = false; if (run || ideaMix > 0) for (int i = 0; i < N; ++i) { ideaMix = run ? juce::jmin (1.0f, ideaMix + st) : juce::jmax (0.0f, ideaMix - st); const double x = (run ? ppq + i * inc : ideaPos + i * inc) * I->div; const double fl = std::floor (x + 1e-9); const int s = (int) (((juce::int64) fl % I->n + I->n) % I->n); float l = 0, r = 0; playTile (*I, S, s, juce::jmax (0.0, x - fl) * D, D, l, r); L[i] += l * gainS * ideaMix; R[i] += r * gainS * ideaMix; if (i == 0) ideaStep = s; }
            ideaPos = (run ? ppq : ideaPos) + N * inc; if (own && ideaPos * I->div >= I->n * 64.0) ideaPos -= I->n * 64.0 / I->div; if (! run) { ideaStep = -1; if (ideaMix <= 0) ideaPos = 0; }
            const int tl = tileListen.exchange (-1); if (tl >= 0 && tl < I->n && ! run) { listenTile = tl; listenPos = 0; ideaListen = true; } if (ideaListen && listenTile < I->n) { for (int i = 0; i < N && listenPos < I->d; ++i, listenPos += 1.0 / sr) { float l = 0, r = 0; playTile (*I, S, listenTile, listenPos, I->d, l, r); L[i] += l * gainS; R[i] += r * gainS; } if (listenPos >= I->d) ideaListen = false; else ideaStep = listenTile; }
        }
    }
    for (int s = 0; s < 32; ++s) playing[s] = 0;
    float pp = -1; for (auto& vv : voices) if (vv.on) { if (vv.slice < 32) playing[vv.slice] = 1; pp = (float) vv.pos; }
    playPos = pp;
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto s = apvts.copyState(); s.setProperty ("path", path, nullptr); s.setProperty ("variant", variant.load(), nullptr); if (auto I = idea()) s.setProperty ("idea", ideaText (*I), nullptr);
    if (auto x = s.createXml()) copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*x); if (! t.isValid()) return;
        apvts.replaceState (t);
        const juce::String p = t.getProperty ("path", "").toString(); const int var = (int) t.getProperty ("variant", 0);
        if (p.isNotEmpty() && juce::File (p).existsAsFile()) { wantIdea = t.getProperty ("idea", "").toString(); loadFile (juce::File (p)); variant = var; }
    }
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new dna::Processor(); }
