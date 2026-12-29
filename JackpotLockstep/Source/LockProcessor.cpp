#include "LockProcessor.h"
#include "LockEditor.h"

namespace lk
{
// le istanze si vedono fra loro: la principale presta quello che ha sentito alle doppie dello stesso gruppo
struct Hub { juce::CriticalSection lock; std::vector<Processor*> all; }; static Hub& hub() { static Hub h; return h; }

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce; AudioProcessorValueTreeState::ParameterLayout l; auto F = [&l] (const char* id, const char* n, float a, float b, float st, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, n, NormalisableRange<float> { a, b, st }, d)); };
    auto C = [&l] (const char* id, const char* n, StringArray s, int d) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, n, s, d)); };
    C ("role", "Ruolo", { "Segue", "Principale" }, 0); C ("group", "Gruppo", { "1", "2", "3", "4", "5", "6", "7", "8" }, 0);
    F ("align", "Quanto attaccata", 0, 1, 0, 0.9f); F ("max", "Spostamento massimo", 40, 400, 10, 250); F ("gap", "Silenzi", 0, 1, 0, 1); F ("breath", "Respiri", 0, 1, 0, 0.85f); F ("level", "Volume come la principale", 0, 1, 0, 0.3f); F ("sib", "S insieme", 0, 1, 0, 0.6f);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "before", 1 }, "Com'era", false)); return l;
}
Processor::Processor() : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)), juce::Thread ("Lockstep"), apvts (*this, &undo, "PARAMS", layout())
{
    for (auto& s : state) s = 0; { const juce::ScopedLock l (hub().lock); hub().all.push_back (this); } refill(); startThread (juce::Thread::Priority::low);
}
Processor::~Processor()
{
    { const juce::ScopedLock l (hub().lock); auto& a = hub().all; a.erase (std::remove (a.begin(), a.end(), this), a.end()); } stopThread (8000); for (auto& g : grave) delete g.first; while (auto* c = pop()) delete c;
}
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && (i == o || i == juce::AudioChannelSet::mono()); }
void Processor::prepareToPlay (double s, int block)
{
    if (s != sr) { const juce::ScopedLock l (takeLock); const bool had = captured > 0; sr = s; take.clear(); for (auto& x : state) x = 0; captured = 0; { const juce::SpinLock::ScopedLockType q (snapLock); snap.reset(); } aSnap.reset(); wrongRate = had; ++rev; if (readProp ("file").isNotEmpty()) loadReq = true; }
    dl.assign ((size_t) juce::jmax (block, 16), 0); dr = dl; mix = 0; nextPos = -1; wasPlaying = false; refill();
}
void Processor::refill() { while (pf.getFreeSpace() > 0) { int a, b, c, d; pf.prepareToWrite (1, a, b, c, d); if (b + d == 0) break; pool[(size_t) (b ? a : c)] = new Chunk(); pf.finishedWrite (1); } }
Chunk* Processor::pop() { int a, b, c, d; pf.prepareToRead (1, a, b, c, d); if (b + d == 0) return nullptr; auto* k = pool[(size_t) (b ? a : c)]; pf.finishedRead (1); return k; }
void Processor::capture (const float* L, const float* R, int n, juce::int64 p, bool& changed)
{   // ogni passaggio la traccia si riascolta: se e' quella di prima non succede niente, se e' cambiata si aggiorna da sola
    while (n > 0)
    {
        const int i = (int) (p >> CB), off = (int) (p & (CS - 1)), m = juce::jmin (n, CS - off); if (i >= MAXC) return; auto* k = take.at (i); float pk = 0; for (int x = 0; x < m; ++x) pk = juce::jmax (pk, std::abs (L[x]), std::abs (R[x]));
        if (! k && pk > 2e-5f) { k = isNonRealtime() ? new Chunk() : pop(); if (k) { take.put (i, k); ++captured; } else lost = true; }
        if (k)
        {
            double dE = 0, sE = 0; float* a = k->d[0] + off; float* b = k->d[1] + off; for (int x = 0; x < m; ++x) { const float u = L[x] - a[x], v = R[x] - b[x]; dE += u * u + v * v; sE += L[x] * L[x] + R[x] * R[x] + a[x] * a[x] + b[x] * b[x]; }
            if (dE > 2e-8 * m && dE > 0.004 * sE) { std::copy (L, L + m, a); std::copy (R, R + m, b); changed = true; state[(size_t) i] = 1; ++rev; capPause = pauses.load(); lastCap = juce::Time::getMillisecondCounterHiRes(); }
        }
        L += m; R += m; p += m; n -= m;
    }
}
void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd; const int N = b.getNumSamples(); if (N == 0) return; juce::int64 p = -1; bool on = false;
    if (auto* h = getPlayHead()) if (auto q = h->getPosition()) { on = q->getIsPlaying(); if (auto t = q->getTimeInSamples()) p = *t; else if (auto s = q->getTimeInSeconds()) p = (juce::int64) std::llround (*s * sr); }
    if (p < 0) on = false; if (wasPlaying && (! on || std::abs (p - nextPos) > 16)) ++pauses; wasPlaying = on; nextPos = p + N; playing = on; if (on) playPos = p;
    { const juce::SpinLock::ScopedTryLockType l (snapLock); if (l.isLocked()) aSnap = snap; }
    if (! on) { mix = 0; return; }
    float* L = b.getWritePointer (0); float* R = b.getWritePointer (b.getNumChannels() > 1 ? 1 : 0); bool changed = false; capture (L, R, N, p, changed);
    bool use = aSnap != nullptr && ! changed && value ("before") < 0.5f; for (int i = (int) (p >> CB); i <= (int) ((p + N - 1) >> CB) && use; ++i) if (i >= MAXC || state[(size_t) i] == 1) use = false;
    const float to = use ? 1.0f : 0.0f, st = (float) (1.0 / (0.006 * sr)); if (mix <= 0 && to <= 0) return; if (aSnap == nullptr) { mix = 0; return; } const auto& S = *aSnap; const int gn = (int) S.g.size(); const bool mono = L == R;
    for (int i = 0; i < N; ++i)
    {
        mix = to > mix ? juce::jmin (1.0f, mix + st) : juce::jmax (to, mix - st); const juce::int64 q = p + i; const double x = (double) (q - S.gStart) / S.hop; const int k = (int) std::floor (x); const float f = (float) (x - k), g = k >= 0 && k + 1 < gn ? S.g[(size_t) k] * (1 - f) + S.g[(size_t) k + 1] * f : 1.0f;
        const float a = (S.mv ? S.mv->get (q, 0) : L[i]) * g, c = (S.mv ? S.mv->get (q, 1) : R[i]) * g; const float l0 = L[i], r0 = R[i]; L[i] = l0 + ((mono ? 0.5f * (a + c) : a) - l0) * mix; if (! mono) R[i] = r0 + (c - r0) * mix;
    }
}
// ================================================================= lavoro fuori dall'audio
void Processor::run() { while (! threadShouldExit()) { refill(); work(); wait (40); } }
std::shared_ptr<const Heard> Processor::leadHeard (int& serial) const
{
    const int g = vi ("group"); const juce::ScopedLock l (hub().lock); for (auto* p : hub().all) if (p != this && p->vi ("group") == g && p->isLead()) { const juce::ScopedLock s (p->shareLock); if (p->shared) { serial = p->sharedSerial * 4096 + (int) (((size_t) p >> 4) & 4095); return p->shared; } } serial = 0; return nullptr;
}
void Processor::work()
{
    const double now = juce::Time::getMillisecondCounterHiRes(); { const juce::ScopedLock l (takeLock); for (size_t i = 0; i < grave.size();) if (now - grave[i].second > 1500) { delete grave[i].first; grave.erase (grave.begin() + (long) i); } else ++i; }
    { const juce::SpinLock::ScopedLockType q (snapLock); } keep.erase (std::remove_if (keep.begin(), keep.end(), [] (auto& s) { return s.use_count() == 1; }), keep.end());
    if (loadReq.load()) { busy = true; loadTake(); loadReq = false; }
    Want w; w.role = vi ("role"); w.group = vi ("group"); w.align = value ("align"); w.maxMs = value ("max"); w.g = { value ("gap"), value ("breath"), value ("level"), value ("sib") }; w.skip = readProp ("skip");
    const int r0 = rev.load(); const bool paused = pauses.load() != capPause.load(), fresh = r0 != doneRev.load(), late = now - lastCap.load() > 4000 || (now - lastCap.load() > 250 && ! playing.load()); const bool hear = fresh && (paused || late || first);
    int ls = 0; auto L = w.role == FOLLOW ? leadHeard (ls) : nullptr; if (fresh && ! hear) { busy = false; return; }
    if (! hear && ls == seenLead && w == last) { busy = false; return; }
    busy = true; first = false; const juce::ScopedLock tl (takeLock);
    if (hear) { heard = std::make_shared<Heard> (listen (take, sr)); { const juce::ScopedLock s (shareLock); shared = heard; ++sharedSerial; } }
    if (! heard) { last = w; seenLead = ls; busy = false; return; }
    const bool mt = hear || ls != seenLead || w.role != last.role || w.maxMs != last.maxMs || w.skip != last.skip, mp = mt || w.align != last.align;
    if (mt)
    {
        judged = *heard; if (L) match = compare (*heard, judged, *L, w.maxMs); else { Heard none; match = compare (*heard, judged, none, w.maxMs); }
        for (double s : skips()) for (int i = 0; i < (int) heard->ph.size(); ++i) if (std::abs (heard->secOf (heard->ph[(size_t) i].a) - s) < 0.12 && judged.ph[(size_t) i].matched) { judged.ph[(size_t) i].matched = false; --match.matched; for (auto& k : match.k) if (k.phrase == i) k.ok = false; }
    }
    if (mp) { map = L ? makeMap (*heard, match, w.align) : TimeMap(); if (map.flat()) { map = {}; moved.reset(); } else { auto m = move (take, *heard, map, [this] { return threadShouldExit(); }); if (! m) { busy = false; return; } moved = m; } }
    auto S = std::make_shared<Snap>(); S->mv = moved; S->hop = heard->hop; S->gStart = heard->start - (juce::int64) 200 * heard->hop; S->g = gains (*heard, L.get(), map, w.g);
    { const std::shared_ptr<const Snap> s (S); keep.push_back (s); const juce::SpinLock::ScopedLockType q (snapLock); snap = s; }
    auto V = std::make_shared<View>(); V->me = std::make_shared<Heard> (judged); V->lead = L; V->m = match; V->map = map; V->role = w.role; V->before = match.beforeMs; V->after = afterMs (match, moved.get(), map); { const juce::ScopedLock l (viewLock); vw = V; }
    if (rev.load() == r0) for (auto& s : state) { juce::uint8 one = 1; s.compare_exchange_strong (one, 2); }
    if (hear) saveTake(); doneRev = r0; last = w; seenLead = ls; ++gen; busy = false;
}
void Processor::forget()
{
    const juce::ScopedLock l (takeLock); const double now = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < MAXC; ++i) if (auto* c = take.at (i)) { take.put (i, nullptr); grave.push_back ({ c, now }); state[(size_t) i] = 0; } captured = 0; heard.reset(); moved.reset(); map = {}; match = {}; { const juce::ScopedLock s (shareLock); shared.reset(); ++sharedSerial; } { const juce::SpinLock::ScopedLockType q (snapLock); snap.reset(); } { const juce::ScopedLock v (viewLock); vw.reset(); } writeProp ("file", ""); writeProp ("skip", ""); doneRev = rev.load(); ++gen;
}
void Processor::setRole (int r) { const bool was = isLead(); setP ("role", (float) r); if (was == (r == LEAD)) return; if (r == LEAD && std::abs (value ("breath") - 0.85f) < 0.01f) setP ("breath", 0.35f); else if (r == FOLLOW && std::abs (value ("breath") - 0.35f) < 0.01f) setP ("breath", 0.85f); }
std::vector<double> Processor::skips() const { std::vector<double> v; for (auto& t : juce::StringArray::fromTokens (readProp ("skip"), ";", "")) if (t.isNotEmpty()) v.push_back (t.getDoubleValue()); return v; }
void Processor::toggleSkip (int i)
{
    auto V = view(); if (! V || ! juce::isPositiveAndBelow (i, (int) V->me->ph.size())) return; const double s = V->me->secOf (V->me->ph[(size_t) i].a); auto k = skips(); bool had = false; for (size_t q = 0; q < k.size();) if (std::abs (k[q] - s) < 0.12) { k.erase (k.begin() + (long) q); had = true; } else ++q; if (! had) k.push_back (s); juce::String t; for (double x : k) t << juce::String (x, 3) << ";"; writeProp ("skip", t);
}
std::vector<Processor::Mate> Processor::mates() const
{
    std::vector<Mate> v; const int g = vi ("group"); const juce::ScopedLock l (hub().lock); for (auto* p : hub().all) if (p != this && p->vi ("group") == g) { auto V = p->view(); Mate m { p->trackName(), p->vi ("role"), V ? V->before : 0, V ? V->after : 0, V ? V->m.matched : 0, V ? V->m.phrases : 0, V != nullptr && V->me->n > 0 }; v.push_back (m); } return v;
}
// ================================================================= progetto: la voce sta in un FLAC accanto ai file Jackpot
juce::String Processor::readProp (const char* k) const { const juce::ScopedLock l (propLock); auto it = props.find (k); return it == props.end() ? juce::String() : it->second; }
void Processor::writeProp (const char* k, const juce::var& v) { const juce::ScopedLock l (propLock); props[k] = v.toString(); }
void Processor::saveTake()
{
    const auto sp = take.span(); if (sp.isEmpty()) return; bool mono = true; for (int i = sp.getStart(); i < sp.getEnd() && mono; ++i) if (auto* c = take.at (i)) if (std::memcmp (c->d[0], c->d[1], sizeof (c->d[0])) != 0) mono = false;
    const auto f = folder().getChildFile (uid + ".flac"), t = f.getSiblingFile (uid + ".tmp"); t.deleteFile(); { auto os = std::make_unique<juce::FileOutputStream> (t); if (os->failedToOpen()) return; juce::FlacAudioFormat fl; std::unique_ptr<juce::AudioFormatWriter> w (fl.createWriterFor (os.get(), sr, mono ? 1 : 2, 24, {}, 3)); if (! w) return; os.release(); std::vector<float> z ((size_t) CS, 0.0f); for (int i = sp.getStart(); i < sp.getEnd(); ++i) { auto* c = take.at (i); const float* ch[2] = { c ? c->d[0] : z.data(), c ? c->d[1] : z.data() }; w->writeFromFloatArrays (ch, mono ? 1 : 2, CS); } }
    if (t.moveFileTo (f)) { writeProp ("file", f.getFullPathName()); writeProp ("start", sp.getStart()); }
}
void Processor::loadTake()
{
    const juce::File f (readProp ("file")); if (! f.existsAsFile()) return; juce::FlacAudioFormat fl; std::unique_ptr<juce::AudioFormatReader> r (fl.createReaderFor (new juce::FileInputStream (f), true)); if (! r) return; if (std::abs (r->sampleRate - sr) > 1) { wrongRate = true; return; } wrongRate = false;
    const juce::ScopedLock l (takeLock); const int s = readProp ("start").getIntValue(), n = (int) (r->lengthInSamples / CS); juce::AudioBuffer<float> b (2, CS); for (int i = 0; i < n && s + i < MAXC; ++i) { r->read (&b, 0, CS, (juce::int64) i * CS, true, true); if (b.getMagnitude (0, CS) < 1e-6f || take.at (s + i)) continue; auto* c = new Chunk(); std::memcpy (c->d[0], b.getReadPointer (0), sizeof (c->d[0])); std::memcpy (c->d[1], b.getReadPointer (1), sizeof (c->d[1])); take.put (s + i, c); state[(size_t) (s + i)] = 1; ++captured; } ++rev; first = true;
}
void Processor::getStateInformation (juce::MemoryBlock& d) { auto s = apvts.copyState(); for (auto* k : { "file", "start", "skip" }) s.setProperty (k, readProp (k), nullptr); if (auto x = s.createXml()) copyXmlToBinary (*x, d); }
void Processor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size)) { auto t = juce::ValueTree::fromXml (*x); if (! t.isValid()) return; const auto f = t.getProperty ("file", "").toString(); const bool other = f != readProp ("file"); if (other) forget(); for (auto* k : { "file", "start", "skip" }) writeProp (k, t.getProperty (k, "")); apvts.replaceState (t); undo.clearUndoHistory(); if (other && f.isNotEmpty()) { uid = juce::Uuid().toString(); loadReq = true; } }
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new lk::Processor(); }
