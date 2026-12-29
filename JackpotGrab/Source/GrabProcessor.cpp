#include "GrabProcessor.h"
#include "GrabEditor.h"

namespace jgrab
{
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> P = [] {
        std::vector<Preset> v { { "INIT", "Reverse da una battuta, tutto a meta'.", {} } };
        auto r = [&] (const char* n, const char* t, int len, float size, float tone, float smooth, float thr, float low, bool after = false) { v.push_back ({ n, t, { { "mode", 0 }, { "len", (float) len }, { "size", size }, { "tone", tone }, { "smooth", smooth }, { "thr", thr }, { "low", low }, { "after", after ? 1.0f : 0.0f } } }); };
        r ("REVERSE | Entrata classica", "Una battuta che cresce fino alla prima parola.", 2, 0.5f, 0.55f, 0.5f, -45, 180);
        r ("REVERSE | Due battute lunghe", "Sale piano da lontano: prima del ritornello.", 3, 0.6f, 0.5f, 0.7f, -45, 200);
        r ("REVERSE | Quattro battute, ponte", "Per l'intro o dopo un vuoto grande.", 5, 0.72f, 0.45f, 0.85f, -45, 220);
        r ("REVERSE | Risucchio corto", "Mezza battuta che tira dentro la barra.", 1, 0.35f, 0.6f, 0.35f, -42, 220);
        r ("REVERSE | Un quarto, secco", "Appena un respiro al contrario prima della parola.", 0, 0.3f, 0.6f, 0.2f, -40, 250);
        r ("REVERSE | Scuro e profondo", "Senza alte, resta sotto il beat.", 2, 0.65f, 0.22f, 0.6f, -45, 90);
        r ("REVERSE | Aria", "Solo brillantezza: si sente senza occupare i medi.", 2, 0.6f, 0.9f, 0.6f, -42, 700);
        r ("REVERSE | Sillabe vive", "Smooth a zero: dentro la salita si riconosce la voce.", 2, 0.45f, 0.55f, 0.0f, -42, 180);
        r ("REVERSE | Muro liscio", "Curva perfetta, come un riser fatto di voce.", 3, 0.85f, 0.6f, 1.0f, -48, 250);
        r ("REVERSE | Radio lontana", "Stretto sui medi, da intro.", 2, 0.5f, 0.3f, 0.5f, -42, 500);
        r ("REVERSE | Con la voce attaccata", "La salita e la parola in una clip sola.", 2, 0.5f, 0.55f, 0.5f, -45, 180, true);
        using PV = std::vector<std::pair<const char*, float>>;
        auto s = [&] (const char* n, const char* t, int rep, int rate, PV x) { PV q { { "mode", 1 }, { "rep", (float) rep }, { "rate", (float) rate } }; q.insert (q.end(), x.begin(), x.end()); v.push_back ({ n, t, q }); };
        s ("STUTTER | Quattro sedicesimi", "Il classico a inizio barra.", 4, 3, {});
        s ("STUTTER | Due e parte", "Due colpi da un ottavo, poi la frase.", 2, 1, { { "gate", 0.8f }, { "after", 1 } });
        s ("STUTTER | Terzina trap", "Sei colpi in terzina di sedicesimi.", 6, 4, { { "gate", 0.85f } });
        s ("STUTTER | Mitraglia", "Sedici trentaduesimi che salgono di volume.", 16, 5, { { "fade", 0.55f } });
        s ("STUTTER | Rullo 1/64", "Quasi una nota: ronzio che entra nella parola.", 24, 7, { { "fade", 0.6f }, { "filt", 0.5f } });
        s ("STUTTER | Destra sinistra", "Rimbalza ai lati.", 8, 3, { { "pan", 0.85f }, { "gate", 0.7f } });
        s ("STUTTER | Attraversa", "Parte da un lato e arriva dall'altro.", 8, 3, { { "pan", 1 }, { "panMode", 1 }, { "fade", 0.3f } });
        s ("STUTTER | Sale di un'ottava", "Ogni colpo piu' alto.", 8, 3, { { "pitch", 12 }, { "fade", 0.2f } });
        s ("STUTTER | Cade", "Scende di una quinta e si chiude.", 6, 3, { { "pitch", -7 }, { "filt", -0.6f } });
        s ("STUTTER | Si apre il filtro", "Da ovattato a pieno, otto colpi.", 8, 3, { { "filt", 0.9f }, { "fade", 0.25f } });
        s ("EFFETTO | Telefono che chiama", "Quattro colpi al telefono, poi la voce vera.", 4, 3, { { "phOn", 1 }, { "phTone", 0.5f }, { "phMix", 1 }, { "after", 1 } });
        s ("EFFETTO | Citofono", "Stretto e nasale, due colpi larghi.", 2, 1, { { "phOn", 1 }, { "phTone", 0.75f }, { "phMix", 0.9f }, { "gate", 0.6f } });
        s ("EFFETTO | Coro che balbetta", "Largo e morbido, per il ritornello.", 4, 1, { { "chOn", 1 }, { "chDepth", 0.6f }, { "chMix", 0.7f } });
        s ("EFFETTO | Fantasma", "Stutter dentro un riverbero al contrario.", 8, 3, { { "bvOn", 1 }, { "bvSize", 0.55f }, { "bvMix", 0.8f }, { "fade", 0.35f } });
        s ("EFFETTO | Drop", "Ottavi, coro, riverbero al contrario: entrata larga.", 8, 3, { { "chOn", 1 }, { "chDepth", 0.4f }, { "chMix", 0.5f }, { "bvOn", 1 }, { "bvSize", 0.45f }, { "bvMix", 0.5f }, { "fade", 0.4f }, { "pan", 0.5f } });
        s ("EFFETTO | Segnale perso", "Telefono che si spezza e gira ai lati.", 12, 5, { { "phOn", 1 }, { "phTone", 0.35f }, { "phMix", 1 }, { "pan", 0.7f }, { "gate", 0.55f }, { "pitch", -3 } });
        auto x2 = [&] (const char* n, const char* t, int mode, PV x, const char* env = "") { PV q { { "mode", (float) mode } }; q.insert (q.end(), x.begin(), x.end()); v.push_back ({ n, t, q, env }); };
        x2 ("DELAY | Rincorsa", "Sei ottavi che arrivano sulla parola.", 2, {});
        x2 ("DELAY | Sedicesimi stretti", "Otto echi veloci, dal fondo in faccia.", 2, { { "dRep", 8 }, { "dRate", 3 }, { "dDark", 0.4f } });
        x2 ("DELAY | Terzina che rimbalza", "Terzine tutte ai lati.", 2, { { "dRep", 6 }, { "dRate", 2 }, { "dPing", 0.95f } });
        x2 ("DELAY | Puntato largo", "Ottavi puntati, il giro del dub al contrario.", 2, { { "dRep", 5 }, { "dRate", 10 }, { "dPing", 0.7f }, { "dDark", 0.5f }, { "bvOn", 1 }, { "bvSize", 0.4f }, { "bvMix", 0.35f } });
        x2 ("DELAY | Parole al contrario", "Ogni eco e' la parola girata.", 2, { { "dRev", 1 }, { "dRep", 4 }, { "dRate", 1 } });
        x2 ("DELAY | Dal telefono", "Gli echi arrivano da una chiamata, la voce e' vera.", 2, { { "phOn", 1 }, { "phTone", 0.45f }, { "phMix", 1 }, { "dRep", 4 }, { "dRate", 0 }, { "dDark", 0 }, { "after", 1 } });
        x2 ("DELAY | Sciame", "Sedici echi fitti dentro un riverbero al contrario.", 2, { { "dRep", 16 }, { "dRate", 5 }, { "dFb", 0.9f }, { "bvOn", 1 }, { "bvSize", 0.6f }, { "bvMix", 0.6f }, { "chOn", 1 }, { "chMix", 0.4f } });
        x2 ("DELAY | Due e basta", "Due richiami da un quarto prima della frase.", 2, { { "dRep", 2 }, { "dRate", 0 }, { "dFb", 0.6f }, { "dPing", 0 } });
        x2 ("REVERSE | Tremolo a sedicesimi", "La salita batte a tempo.", 0, { { "len", 2 }, { "size", 0.6f }, { "smooth", 0.8f }, { "thr", -45 }, { "low", 200 }, { "trOn", 1 }, { "trRate", 3 }, { "trDepth", 0.9f } });
        x2 ("REVERSE | Elicottero", "Terzine profonde su due battute.", 0, { { "len", 3 }, { "size", 0.75f }, { "smooth", 1 }, { "thr", -45 }, { "low", 180 }, { "trOn", 1 }, { "trRate", 4 }, { "trDepth", 1 } });
        x2 ("REVERSE | Segnale lontano", "Riverbero al contrario passato dal telefono.", 0, { { "len", 2 }, { "size", 0.55f }, { "phOn", 1 }, { "phTone", 0.4f }, { "phMix", 1 }, { "low", 200 } });
        x2 ("REVERSE | Largo col coro", "Riempie i lati e lascia il centro alla voce.", 0, { { "len", 2 }, { "size", 0.6f }, { "smooth", 0.6f }, { "low", 300 }, { "chOn", 1 }, { "chDepth", 0.7f }, { "chMix", 0.8f } });
        x2 ("REVERSE | Sale e si ferma", "Cresce, poi un vuoto di un sedicesimo prima della parola.", 0, { { "len", 2 }, { "size", 0.65f }, { "smooth", 0.8f }, { "low", 180 } }, "0:1;0.93:1;0.94:0;1:0");
        x2 ("STUTTER | Onda", "Si allontana a meta' e torna.", 1, { { "rep", 16 }, { "rate", 3 }, { "gate", 0.8f } }, "0:1;0.5:0.25;1:1");
        return v; }();
    return P;
}
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto fl = [&] (const char* id, const char* n, float d, float a = 0, float b = 1, float skewMid = 0) { juce::NormalisableRange<float> r (a, b); if (skewMid > 0) r.setSkewForCentre (skewMid); l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID (id, 1), n, r, d)); };
    auto in = [&] (const char* id, const char* n, int d, int a, int b) { l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID (id, 1), n, a, b, d)); };
    auto ch = [&] (const char* id, const char* n, juce::StringArray c, int d) { l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID (id, 1), n, c, d)); };
    auto bo = [&] (const char* id, const char* n, bool d) { l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID (id, 1), n, d)); };
    ch ("mode", "Modo", { "REVERSE", "STUTTER", "DELAY" }, 0); juce::StringArray rt; for (int i = 0; i < kRates; ++i) rt.add (rateName (i));
    { juce::StringArray a; for (int i = 0; i < kLens; ++i) a.add (lenName (i)); ch ("len", "Reverse: durata", a, 2); }
    fl ("size", "Reverse: size", 0.5f); fl ("tone", "Reverse: tono", 0.5f); fl ("smooth", "Reverse: smooth", 0.5f); fl ("thr", "Reverse: threshold", -60, -60, 0); fl ("low", "Reverse: low cut", 150, 20, 1500, 220);
    in ("rep", "Stutter: ripetizioni", 4, 1, 32); ch ("rate", "Stutter: rate", rt, 3);
    fl ("fade", "Stutter: fade in", 0); fl ("pan", "Stutter: pan", 0, -1, 1); ch ("panMode", "Stutter: tipo di pan", { "ALTERNA", "VIAGGIA", "FISSO" }, 0); fl ("gate", "Stutter: gate", 1, 0.1f, 1); fl ("pitch", "Stutter: pitch", 0, -12, 12); fl ("filt", "Stutter: filtro", 0, -1, 1);
    bo ("chOn", "Coro", false); fl ("chDepth", "Coro: depth", 0.4f); fl ("chMix", "Coro: mix", 0.5f);
    bo ("phOn", "Telefono", false); fl ("phTone", "Telefono: tono", 0.5f); fl ("phMix", "Telefono: mix", 1);
    bo ("bvOn", "Reverse verb", false); fl ("bvSize", "Reverse verb: size", 0.4f); fl ("bvMix", "Reverse verb: mix", 0.5f);
    in ("dRep", "Delay: ripetizioni", 6, 1, 16); ch ("dRate", "Delay: rate", rt, 1); fl ("dFb", "Delay: feedback", 0.78f, 0.3f, 1); fl ("dDark", "Delay: scurisce", 0.3f); fl ("dPing", "Delay: ping pong", 0.5f); fl ("dLow", "Delay: low cut", 150, 20, 1500, 220); bo ("dRev", "Delay: echi al contrario", false);
    bo ("trOn", "Tremolo", false); ch ("trRate", "Tremolo: rate", rt, 3); fl ("trDepth", "Tremolo: depth", 0.8f);
    bo ("after", "Voce attaccata", false); bo ("inplace", "Ascolta nel pezzo", false); bo ("align", "Allinea alla battuta", true); bo ("loop", "Anteprima in loop", false); fl ("out", "Output", 0, -24, 12);
    return l;
}
Processor::Processor() : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)), juce::Thread ("JackpotGrab"), apvts (*this, &undo, "GRAB", layout())
{ recBuf.setSize (2, (int) (48000 * kMaxRec)); apvts.state.addListener (this); startThread (juce::Thread::Priority::low); }
Processor::~Processor() { apvts.state.removeListener (this); signalThreadShouldExit(); notify(); stopThread (4000); }
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet(); return i == o && (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()); }
void Processor::prepareToPlay (double s, int) { if (std::abs (s - sr) > 1) { rec = 0; recPos = 0; } sr = s; if (recBuf.getNumSamples() < (int) (s * kMaxRec)) recBuf.setSize (2, (int) (s * kMaxRec)); pl = 0; pg = 0; placeG = 0; lastPlace = -1; }

Settings Processor::settings() const
{
    Settings S; S.mode = vi ("mode"); S.len = vi ("len"); S.size = value ("size"); S.tone = value ("tone"); S.smooth = value ("smooth"); S.thr = value ("thr"); S.low = value ("low");
    S.rep = vi ("rep"); S.rate = vi ("rate"); S.fade = value ("fade"); S.pan = value ("pan"); S.panMode = vi ("panMode"); S.gate = value ("gate"); S.pitch = value ("pitch"); S.filt = value ("filt");
    S.ch = vi ("chOn") > 0; S.chDepth = value ("chDepth"); S.chMix = value ("chMix"); S.ph = vi ("phOn") > 0; S.phTone = value ("phTone"); S.phMix = value ("phMix"); S.bv = vi ("bvOn") > 0; S.bvSize = value ("bvSize"); S.bvMix = value ("bvMix");
    S.after = vi ("after") > 0; S.out = value ("out"); S.bpm = std::round (hostBpm.load() * 100) / 100; S.num = hostNum.load(); S.selA = selA.load(); S.selB = selB.load(); S.gen = srcGen.load();
    S.dRep = vi ("dRep"); S.dRate = vi ("dRate"); S.dFb = value ("dFb"); S.dDark = value ("dDark"); S.dPing = value ("dPing"); S.dLow = value ("dLow"); S.dRev = vi ("dRev") > 0; S.tr = vi ("trOn") > 0; S.trRate = vi ("trRate"); S.trDepth = value ("trDepth"); S.env = curve (S.mode); return S;
}
Curve Processor::parseCurve (const juce::String& t)
{
    Curve c; for (auto& k : juce::StringArray::fromTokens (t, ";", "")) if (k.containsChar (':')) c.push_back ({ juce::jlimit (0.0f, 1.0f, k.upToFirstOccurrenceOf (":", false, false).getFloatValue()), juce::jlimit (0.0f, 1.0f, k.fromFirstOccurrenceOf (":", false, false).getFloatValue()) });
    std::stable_sort (c.begin(), c.end(), [] (auto& a, auto& b) { return a.first < b.first; }); if (c.size() < 2 || std::all_of (c.begin(), c.end(), [] (auto& p) { return p.second > 0.999f; })) c.clear(); return c;
}
juce::String Processor::writeCurve (const Curve& c) { juce::String s; for (auto& p : c) s << juce::String (p.first, 4) << ":" << juce::String (p.second, 4) << ";"; return s; }
void Processor::setCurve (int m, const Curve& c) { apvts.state.setProperty ("env" + juce::String (m), writeCurve (c), &undo); }
void Processor::syncCurves() { for (int m = 0; m < 3; ++m) { auto c = parseCurve (apvts.state.getProperty ("env" + juce::String (m), "").toString()); const juce::SpinLock::ScopedLockType l (cvLock); cv[m].swap (c); } notify(); }
void Processor::renderNow()
{
    const juce::ScopedLock rl (renderLock); const auto S = settings(); auto s = source(); auto c = std::make_shared<Clip>(); if (s != nullptr) *c = render (s->b, s->sr, sr, S, &cache);
    { const juce::ScopedLock k (keepLock); keepC.push_back (c); } { const juce::SpinLock::ScopedLockType l (lock); cl = c; } done = S; rendered = true; gen.fetch_add (1); prune();
}
void Processor::prune()
{
    const juce::ScopedLock k (keepLock); auto go = [] (auto& v) { v.erase (std::remove_if (v.begin(), v.end(), [] (const auto& p) { return p.use_count() == 1; }), v.end()); }; go (keepS); go (keepC);
}
void Processor::run()
{
    while (! threadShouldExit())
    {
        wait (30); if (threadShouldExit()) break;
        prune(); if (recEnd.exchange (false)) finishRec();
        if (source() != nullptr && (! rendered || settings() != done)) renderNow();
        if (auto s = source()) { const juce::ScopedLock l (blobLock); if (blobGen != srcGen.load()) { const int g = srcGen.load(); blob = encode (*s, g); blobGen = g; } }   // il salvataggio del progetto trova l'audio gia' pronto
    }
}
// ----------------------------------------------------------------------------------------------- registrazione
void Source::index()
{
    peak = b.getMagnitude (0, b.getNumSamples()); const int n = b.getNumSamples(), K = n / Q + 1; lo.assign ((size_t) K, 0); hi.assign ((size_t) K, 0);
    for (int k = 0; k < K; ++k) { const int a = k * Q, m = juce::jmin (Q, n - a); if (m <= 0) break; auto r = b.findMinMax (0, a, m); if (b.getNumChannels() > 1) r = r.getUnionWith (b.findMinMax (1, a, m)); lo[(size_t) k] = r.getStart(); hi[(size_t) k] = r.getEnd(); }
}
void Processor::setSource (Buf&& b, double rate, bool timed, double ppq, double bp, int num)
{
    auto s = std::make_shared<Source>(); s->b = std::move (b); s->sr = rate; s->timed = timed; s->ppq = ppq; s->bpm = bp; s->num = num; s->syl = syllables (s->b, rate); s->index();
    const double L = s->secs(); if (s->syl.empty()) { selA = 0; selB = L; viewA = 0; viewB = L; }
    else { selA = s->syl[0].a; selB = s->syl[0].b; viewA = juce::jmax (0.0, s->syl[0].a - 0.3); viewB = juce::jmin (L, viewA + 4.0, juce::jmax (viewA + 1.0, s->syl.back().b + 0.3)); }
    { const juce::ScopedLock k (keepLock); keepS.push_back (s); } { const juce::SpinLock::ScopedLockType l (lock); src = s; } prune(); srcGen.fetch_add (1); gen.fetch_add (1); notify();
}
void Processor::recButton()
{
    if (recEnd.load()) return;
    if (rec.load() == 0) { recPos = 0; recTimed = false; recWithHost = false; rec = 1; }
    else if (rec.load() == 1) rec = 0;
    else { rec = 0; recEnd = true; notify(); }
}
void Processor::finishRec()
{
    const int n = recPos.load(); if (n < (int) (0.05 * sr)) return;
    Buf b (2, n); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, recBuf, c, 0, n);
    setSource (std::move (b), sr, recTimed, recPpq, recBpm, recNum);
}
bool Processor::loadFile (const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); if (r == nullptr) return false;
    const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * kMaxRec)); if (n < 256) return false;
    Buf b (2, n); r->read (&b, 0, n, 0, true, true); if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, n); setSource (std::move (b), r->sampleRate, false, 0, hostBpm.load(), 4); return true;
}
void Processor::select (double a, double b, bool snapZero)
{
    auto s = source(); if (s == nullptr) return; if (b < a) std::swap (a, b); const double L = s->secs(); a = juce::jlimit (0.0, L, a); b = juce::jlimit (0.0, L, b); if (b - a < 0.005) b = juce::jmin (L, a + 0.005);
    if (snapZero)
    {   // al passaggio per lo zero piu' vicino (3 ms): niente click ai bordi
        auto z = [&] (double t) { const float* x = s->b.getReadPointer (0); const int n = s->b.getNumSamples(), c = (int) (t * s->sr), w = (int) (0.003 * s->sr); for (int i = 0; i < w; ++i) for (int d : { i, -i }) { const int p = c + d; if (p > 0 && p < n && (x[p - 1] <= 0) != (x[p] <= 0)) return p / s->sr; } return t; };
        const double a2 = z (a), b2 = z (b); if (b2 - a2 > 0.004) { a = a2; b = b2; }
    }
    selA = a; selB = b; notify();
}
// ----------------------------------------------------------------------------------------------- suono
void Processor::processBlock (Buf& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd; const int n = buffer.getNumSamples(), C = juce::jmin (2, buffer.getNumChannels()); if (n == 0 || C == 0) return;
    bool isPlaying = false, hasPpq = false; double ppq = 0, bp = hostBpm.load(); int num = hostNum.load();
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition())
    {
        if (auto b = pos->getBpm()) if (*b > 20 && *b < 500) { bp = *b; bpmSeen = true; } if (auto t = pos->getTimeSignature()) if (t->numerator > 0 && t->denominator > 0) num = juce::jmax (1, juce::roundToInt (t->numerator * 4.0 / t->denominator));
        isPlaying = pos->getIsPlaying(); if (auto p = pos->getPpqPosition()) { ppq = *p; hasPpq = true; }
    }
    hostBpm = bp; hostNum = num; const float pk = buffer.getMagnitude (0, n); inPk = juce::jmax (pk, inPk.load() * 0.9f);
    int st = rec.load();
    if (st == 1 && (isPlaying || pk > 0.006f)) { recWithHost = isPlaying; recTimed = isPlaying && hasPpq; recPpq = ppq; recBpm = bp; recNum = num; recLast = ppq; recPos = 0; int e = 1; if (rec.compare_exchange_strong (e, 2)) st = 2; }
    if (st == 2)
    {
        const bool jump = recTimed && hasPpq && (ppq < recLast - 0.01 || ppq > recLast + 1.0); recLast = ppq + n / sr * bp / 60;
        if ((recWithHost && ! isPlaying) || jump) { int e = 2; if (rec.compare_exchange_strong (e, 0)) recEnd = true; }   // la DAW si e' fermata o e' tornata indietro (loop): presa finita
        else
        {
            const int p = recPos.load(), k = juce::jmin (n, recBuf.getNumSamples() - p); for (int c = 0; c < 2; ++c) if (k > 0) recBuf.copyFrom (c, p, buffer, juce::jmin (c, C - 1), 0, k);
            recPos = p + k; if (k < n) { int e = 2; if (rec.compare_exchange_strong (e, 0)) recEnd = true; }
        }
    }
    // ascolto
    { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { if (aSrc != src) aSrc = src; if (aCl != cl) aCl = cl; } }
    if (const int q = playReq.exchange (0)) { if (pl == 0) { pl = q < 0 ? 0 : q; pp = 0; pg = 1; stopping = false; } else { stopping = true; nextPl = q < 0 ? 0 : q; } }
    const float kf = 1.0f / (float) (0.006 * sr); float* d[2] = { buffer.getWritePointer (0), buffer.getWritePointer (C - 1) };
    if (pl != 0)
    {
        const bool loop = vi ("loop") > 0; const Buf* B = nullptr; double step = 1, a = 0, z = 0;
        if (pl == 1 && aCl != nullptr) { B = &aCl->b; z = B->getNumSamples(); step = aCl->sr / sr; } else if (pl == 2 && aSrc != nullptr) { B = &aSrc->b; a = selA.load() * aSrc->sr; z = juce::jmin ((double) B->getNumSamples(), selB.load() * aSrc->sr); step = aSrc->sr / sr; }
        for (int i = 0; i < n && pl != 0; ++i)
        {
            if (B != nullptr && z > a && pp < z - a) { const double x = a + pp; const float e = pl == 2 ? juce::jmin (1.0f, (float) (pp + 1) / 64.0f, (float) (z - x) / 64.0f) : 1.0f; for (int c = 0; c < C; ++c) d[c][i] += cubic (B->getReadPointer (juce::jmin (c, B->getNumChannels() - 1)), B->getNumSamples(), x) * pg * e; pp += step; }
            else if (loop && ! stopping && z > a) pp = 0; else { pl = 0; if (stopping && nextPl) { pl = nextPl; pp = 0; pg = 1; stopping = false; nextPl = 0; } }
            if (stopping) { pg -= kf; if (pg <= 0) { pl = nextPl; nextPl = 0; pp = 0; pg = 1; stopping = false; } }
        }
        playPos = pp / (step * sr);
    }
    playing = pl;
    // NEL PEZZO: la clip suona al suo posto, seguendo il play della DAW
    const bool on = vi ("inplace") > 0 && isPlaying && hasPpq && rec.load() == 0 && aSrc != nullptr && aSrc->timed && aCl != nullptr && aCl->b.getNumSamples() > 0;
    if (on || placeG > 0)
    {
        if (aCl != nullptr && aSrc != nullptr && hasPpq)
        {
            const double entry = aSrc->ppq + aCl->s.selA * aSrc->bpm / 60, x0 = (ppq - entry) * 60 / bp * aCl->sr + aCl->anchor, step = aCl->sr / sr; const int N = aCl->s.after ? aCl->anchor : aCl->b.getNumSamples();   // la voce attaccata c'e' gia' nella traccia
            double x = std::abs (x0 - lastPlace) < 24 ? lastPlace : x0;   // il conto riparte solo se la DAW salta
            const float up = 1.0f / (float) (0.004 * sr); for (int i = 0; i < n; ++i, x += step) { placeG = juce::jlimit (0.0f, 1.0f, placeG + (on ? up : -up)); if (x >= 0 && x < N - 1) for (int c = 0; c < C; ++c) d[c][i] += cubic (aCl->b.getReadPointer (c), N, x) * placeG; }
            lastPlace = x;
        }
        else placeG = 0;
    }
    else lastPlace = -1e9;
}
// ----------------------------------------------------------------------------------------------- esportazione
Processor::Place Processor::place (const Clip& c) const
{
    Place p; auto s = source(); if (s == nullptr || ! s->timed || c.b.getNumSamples() == 0) return p;
    const double start = s->ppq + c.s.selA * s->bpm / 60 - c.anchor / c.sr * c.s.bpm / 60, bar = std::floor (start / s->num + 1e-3); if (bar < 0) return p;   // prima dell'inizio del pezzo non c'e' posto
    p.ok = true; p.bar = (int) bar + 1; p.pad = juce::jmax (0.0, (start - bar * s->num) * 60 / c.s.bpm); return p;
}
Buf Processor::exportBuffer (const Clip& c) const
{   // Ableton indovina la durata delle clip arrotondandola a una potenza di due di quarti: se il file e' gia' cosi', la velocita' resta quella vera
    const int n = c.b.getNumSamples(); const auto pl2 = place (c); const bool al = vi ("align") > 0 && pl2.ok; const double q = 60.0 / c.s.bpm * c.sr; int front = al ? (int) std::lround (pl2.pad * c.sr) : 0;
    double beats = 4; while (beats * q < front + n - 2) beats *= 2; const int total = juce::jmax (front + n, (int) std::lround (beats * q));
    if (! al && ! c.s.after) front = total - n;   // senza battuta di riferimento la fine del file resta il punto in cui entra la voce
    Buf b (2, total); b.clear(); for (int k = 0; k < 2; ++k) b.copyFrom (k, front, c.b, k, 0, n); return b;
}
juce::File Processor::exportClip()
{
    if (source() == nullptr) return {}; if (! rendered || settings() != done) renderNow(); auto c = clip(); if (c == nullptr || c->b.getNumSamples() == 0) return {};
    const auto pl2 = place (*c); const bool al = vi ("align") > 0 && pl2.ok; const Buf b = exportBuffer (*c);
    juce::String nm; if (c->s.mode == REVERSE) nm << "Reverse " << juce::String (lenName (c->s.len)).replace ("/", "-") << " batt"; else if (c->s.mode == DELAY) nm << "Delay " << c->s.dRep << "x" << juce::String (rateName (c->s.dRate)).replace ("/", "-"); else nm << "Stutter " << c->s.rep << "x" << juce::String (rateName (c->s.rate)).replace ("/", "-");
    nm << " " << juce::String (c->s.bpm, 1) << " bpm"; if (al) nm << " da batt " << pl2.bar; nm << " " << juce::Time::getCurrentTime().formatted ("%H.%M.%S");
    auto f = folder().getNonexistentChildFile (nm, ".wav"); juce::WavAudioFormat wav; std::unique_ptr<juce::OutputStream> os (f.createOutputStream()); if (os == nullptr) return {};
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), c->sr, 2, 24, {}, 0)); if (w == nullptr) return {}; os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); w.reset(); lastFile = f; return f;
}
// ----------------------------------------------------------------------------------------------- preset e stato
static const juce::StringArray& keepIds() { static const juce::StringArray k { "out", "inplace", "align", "loop" }; return k; }
void Processor::loadPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) presets().size())) return; undo.beginNewTransaction();
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) if (! keepIds().contains (r->paramID)) r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& kv : presets()[(size_t) i].v) setP (kv.first, kv.second); for (int m = 0; m < 3; ++m) setCurve (m, m == vi ("mode") ? parseCurve (presets()[(size_t) i].env) : Curve()); preset = i; const juce::String n (presets()[(size_t) i].name); presetName = n.contains (" | ") ? n.fromFirstOccurrenceOf (" | ", false, false) : n;
}
bool Processor::savePresetFile (const juce::File& f) { juce::XmlElement x ("GRABPRESET"); for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) if (! keepIds().contains (r->paramID)) x.setAttribute (r->paramID, r->convertFrom0to1 (r->getValue())); for (int m = 0; m < 3; ++m) x.setAttribute ("env" + juce::String (m), writeCurve (curve (m))); const bool ok = x.writeTo (f); if (ok) { presetName = f.getFileNameWithoutExtension(); preset = -1; } return ok; }
bool Processor::loadPresetFile (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("GRABPRESET")) return false; undo.beginNewTransaction();
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) if (x->hasAttribute (r->paramID) && ! keepIds().contains (r->paramID)) r->setValueNotifyingHost (r->convertTo0to1 ((float) x->getDoubleAttribute (r->paramID))); for (int m = 0; m < 3; ++m) setCurve (m, parseCurve (x->getStringAttribute ("env" + juce::String (m))));
    presetName = f.getFileNameWithoutExtension(); preset = -1; return true;
}
juce::String Processor::encode (const Source& s, int)
{   // la registrazione viaggia col progetto (FLAC senza perdita, un canale solo se la voce e' mono)
    bool mono = true; for (int i = 0; i < s.b.getNumSamples() && mono; ++i) mono = s.b.getSample (0, i) == s.b.getSample (1, i);
    juce::MemoryBlock mb; juce::FlacAudioFormat fl; if (std::unique_ptr<juce::AudioFormatWriter> w { fl.createWriterFor (new juce::MemoryOutputStream (mb, false), s.sr, mono ? 1 : 2, 24, {}, 0) }) w->writeFromAudioSampleBuffer (s.b, 0, s.b.getNumSamples());
    return mb.toBase64Encoding();
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto st = apvts.copyState(); std::unique_ptr<juce::XmlElement> x (st.createXml()); x->setAttribute ("preset", preset); x->setAttribute ("presetName", presetName);
    x->setAttribute ("selA", selA.load()); x->setAttribute ("selB", selB.load()); x->setAttribute ("viewA", viewA); x->setAttribute ("viewB", viewB); x->setAttribute ("bpm", hostBpm.load());
    if (auto s = source())
    {
        const juce::ScopedLock l (blobLock); if (blobGen != srcGen.load()) { const int g = srcGen.load(); blob = encode (*s, g); blobGen = g; }
        auto* e = x->createNewChildElement ("SRC"); e->setAttribute ("rate", s->sr); e->setAttribute ("timed", s->timed); e->setAttribute ("ppq", s->ppq); e->setAttribute ("bpm", s->bpm); e->setAttribute ("num", s->num); e->setAttribute ("data", blob);
    }
    copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> x (getXmlFromBinary (data, size)); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; Buf b; double rate = 48000, ppq = 0, bp = 120; bool timed = false; int num = 4;
    if (auto* e = x->getChildByName ("SRC"))
    {
        rate = e->getDoubleAttribute ("rate", 48000); timed = e->getBoolAttribute ("timed"); ppq = e->getDoubleAttribute ("ppq"); bp = e->getDoubleAttribute ("bpm", 120); num = e->getIntAttribute ("num", 4); juce::MemoryBlock mb; mb.fromBase64Encoding (e->getStringAttribute ("data")); juce::FlacAudioFormat fl;
        if (std::unique_ptr<juce::AudioFormatReader> r { fl.createReaderFor (new juce::MemoryInputStream (mb, true), true) }) { const int n = (int) r->lengthInSamples; b.setSize (2, n); r->read (&b, 0, n, 0, true, true); if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, n); }
        x->removeChildElement (e, true);
    }
    preset = x->getIntAttribute ("preset", 0); presetName = x->getStringAttribute ("presetName", "Init"); hostBpm = x->getDoubleAttribute ("bpm", 120); apvts.replaceState (juce::ValueTree::fromXml (*x)); syncCurves(); undo.clearUndoHistory();
    if (b.getNumSamples() > 0) { setSource (std::move (b), rate, timed, ppq, bp, num); selA = x->getDoubleAttribute ("selA"); selB = x->getDoubleAttribute ("selB"); viewA = x->getDoubleAttribute ("viewA"); viewB = x->getDoubleAttribute ("viewB"); renderNow(); }
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new jgrab::Processor(); }
