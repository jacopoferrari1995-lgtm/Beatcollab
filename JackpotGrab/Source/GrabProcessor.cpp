#include "GrabProcessor.h"
#include "GrabEditor.h"

namespace jgrab
{
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> P = [] {
        std::vector<Preset> v { { "INIT", "Reverse da una battuta, tutto a meta'.", {} } };
        auto r = [&] (const char* n, const char* t, int len, float size, float tone, float smooth, float thr, float low) { v.push_back ({ n, t, { { "mode", 0 }, { "len", (float) len }, { "size", size }, { "tone", tone }, { "smooth", smooth }, { "thr", thr }, { "low", low } } }); };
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
        r ("REVERSE | Lungo e leggero", "Tre battute sottili, si sente appena.", 4, 0.7f, 0.65f, 0.8f, -40, 400);
        using PV = std::vector<std::pair<const char*, float>>;
        auto s = [&] (const char* n, const char* t, int rep, int rate, PV x) { PV q { { "mode", 1 }, { "rep", (float) rep }, { "rate", (float) rate } }; q.insert (q.end(), x.begin(), x.end()); v.push_back ({ n, t, q }); };
        s ("STUTTER | Quattro sedicesimi", "Il classico a inizio barra.", 4, 3, {});
        s ("STUTTER | Due e parte", "Due colpi da un ottavo, poi la frase.", 2, 1, { { "gate", 0.8f } });
        s ("STUTTER | Terzina trap", "Sei colpi in terzina di sedicesimi.", 6, 4, { { "gate", 0.85f } });
        s ("STUTTER | Mitraglia", "Sedici trentaduesimi che salgono di volume.", 16, 5, { { "fade", 0.55f } });
        s ("STUTTER | Rullo 1/64", "Quasi una nota: ronzio che entra nella parola.", 24, 7, { { "fade", 0.6f }, { "filt", 0.5f } });
        s ("STUTTER | Destra sinistra", "Rimbalza ai lati.", 8, 3, { { "pan", 0.85f }, { "gate", 0.7f } });
        s ("STUTTER | Attraversa", "Parte da un lato e arriva dall'altro.", 8, 3, { { "pan", 1 }, { "panMode", 1 }, { "fade", 0.3f } });
        s ("STUTTER | Sale di un'ottava", "Ogni colpo piu' alto.", 8, 3, { { "pitch", 12 }, { "fade", 0.2f } });
        s ("STUTTER | Cade", "Scende di una quinta e si chiude.", 6, 3, { { "pitch", -7 }, { "filt", -0.6f } });
        s ("STUTTER | Si apre il filtro", "Da ovattato a pieno, otto colpi.", 8, 3, { { "filt", 0.9f }, { "fade", 0.25f } });
        s ("EFFETTO | Telefono che chiama", "Quattro colpi al telefono, poi la voce vera.", 4, 3, { { "phOn", 1 }, { "phTone", 0.5f }, { "phMix", 1 } });
        s ("EFFETTO | Citofono", "Stretto e nasale, due colpi larghi.", 2, 1, { { "phOn", 1 }, { "phTone", 0.75f }, { "phMix", 0.9f }, { "gate", 0.6f } });
        s ("EFFETTO | Coro che balbetta", "Largo e morbido, per il ritornello.", 4, 1, { { "chOn", 1 }, { "chDepth", 0.6f }, { "chMix", 0.7f } });
        s ("EFFETTO | Fantasma", "Stutter dentro un riverbero al contrario.", 8, 3, { { "bvOn", 1 }, { "bvSize", 0.55f }, { "bvMix", 0.8f }, { "fade", 0.35f } });
        s ("EFFETTO | Drop", "Ottavi, coro, riverbero al contrario: entrata larga.", 8, 3, { { "chOn", 1 }, { "chDepth", 0.4f }, { "chMix", 0.5f }, { "bvOn", 1 }, { "bvSize", 0.45f }, { "bvMix", 0.5f }, { "fade", 0.4f }, { "pan", 0.5f } });
        s ("EFFETTO | Segnale perso", "Telefono che si spezza e gira ai lati.", 12, 5, { { "phOn", 1 }, { "phTone", 0.35f }, { "phMix", 1 }, { "pan", 0.7f }, { "gate", 0.55f }, { "pitch", -3 } });
        auto x2 = [&] (const char* n, const char* t, int mode, PV x, const char* env = "") { PV q { { "mode", (float) mode } }; if (mode == 2) q.push_back ({ "dAft", 0.0f }); q.insert (q.end(), x.begin(), x.end()); v.push_back ({ n, t, q, env }); };
        auto th = [&] (const char* n, const char* t, int rep, int rate, float fb, float dark, float ping, float low, PV x = {}) { PV q { { "mode", 2 }, { "dAft", 1 }, { "dRep", (float) rep }, { "dRate", (float) rate }, { "dFb", fb }, { "dDark", dark }, { "dPing", ping }, { "dLow", low } }; q.insert (q.end(), x.begin(), x.end()); v.push_back ({ n, t, q }); };
        th ("DELAY DOPO | Coda a ottavi", "La parola si ripete dietro, sempre piu' scura.", 6, 1, 0.68f, 0.4f, 0.5f, 220);
        th ("DELAY DOPO | Quarti larghi", "Il lancio classico a fine barra, da un lato all'altro.", 4, 0, 0.62f, 0.35f, 0.85f, 250);
        th ("DELAY DOPO | Puntato dub", "Ottavi puntati bui, per i vuoti.", 6, 10, 0.75f, 0.7f, 0.6f, 200);
        th ("DELAY DOPO | Telefono in fuga", "Solo gli echi passano dal telefono.", 5, 1, 0.75f, 0.1f, 0.4f, 300, { { "phOn", 1 }, { "phTone", 0.5f }, { "phMix", 1 } });
        th ("DELAY DOPO | Uno solo", "Un richiamo e basta.", 1, 0, 0.7f, 0.2f, 0, 250);
        th ("DELAY DOPO | Largo nel riverbero", "Echi col coro che si perdono.", 7, 1, 0.8f, 0.5f, 0.8f, 300, { { "chOn", 1 }, { "chDepth", 0.6f }, { "chMix", 0.6f }, { "bvOn", 1 }, { "bvSize", 0.5f }, { "bvMix", 0.4f } });
        x2 ("DELAY | Rincorsa", "Sei ottavi che arrivano sulla parola.", 2, {});
        x2 ("DELAY | Sedicesimi stretti", "Otto echi veloci, dal fondo in faccia.", 2, { { "dRep", 8 }, { "dRate", 3 }, { "dDark", 0.4f } });
        x2 ("DELAY | Terzina che rimbalza", "Terzine tutte ai lati.", 2, { { "dRep", 6 }, { "dRate", 2 }, { "dPing", 0.95f } });
        x2 ("DELAY | Puntato largo", "Ottavi puntati, il giro del dub al contrario.", 2, { { "dRep", 5 }, { "dRate", 10 }, { "dPing", 0.7f }, { "dDark", 0.5f }, { "bvOn", 1 }, { "bvSize", 0.4f }, { "bvMix", 0.35f } });
        x2 ("DELAY | Parole al contrario", "Ogni eco e' la parola girata.", 2, { { "dRev", 1 }, { "dRep", 4 }, { "dRate", 1 } });
        x2 ("DELAY | Dal telefono", "Gli echi arrivano da una chiamata, la voce e' vera.", 2, { { "phOn", 1 }, { "phTone", 0.45f }, { "phMix", 1 }, { "dRep", 4 }, { "dRate", 0 }, { "dDark", 0 } });
        x2 ("DELAY | Sciame", "Sedici echi fitti dentro un riverbero al contrario.", 2, { { "dRep", 16 }, { "dRate", 5 }, { "dFb", 0.9f }, { "bvOn", 1 }, { "bvSize", 0.6f }, { "bvMix", 0.6f }, { "chOn", 1 }, { "chMix", 0.4f } });
        x2 ("DELAY | Due e basta", "Due richiami da un quarto prima della frase.", 2, { { "dRep", 2 }, { "dRate", 0 }, { "dFb", 0.6f }, { "dPing", 0 } });
        x2 ("REVERSE | Tremolo a sedicesimi", "La salita batte a tempo.", 0, { { "len", 2 }, { "size", 0.6f }, { "smooth", 0.8f }, { "thr", -45 }, { "low", 200 }, { "trOn", 1 }, { "trRate", 3 }, { "trDepth", 0.9f } });
        x2 ("REVERSE | Elicottero", "Terzine profonde su due battute.", 0, { { "len", 3 }, { "size", 0.75f }, { "smooth", 1 }, { "thr", -45 }, { "low", 180 }, { "trOn", 1 }, { "trRate", 4 }, { "trDepth", 1 } });
        x2 ("REVERSE | Segnale lontano", "Riverbero al contrario passato dal telefono.", 0, { { "len", 2 }, { "size", 0.55f }, { "phOn", 1 }, { "phTone", 0.4f }, { "phMix", 1 }, { "low", 200 } });
        x2 ("REVERSE | Largo col coro", "Riempie i lati e lascia il centro alla voce.", 0, { { "len", 2 }, { "size", 0.6f }, { "smooth", 0.6f }, { "low", 300 }, { "chOn", 1 }, { "chDepth", 0.7f }, { "chMix", 0.8f } });
        x2 ("REVERSE | Sale e si ferma", "Cresce, poi un vuoto di un sedicesimo prima della parola.", 0, { { "len", 2 }, { "size", 0.65f }, { "smooth", 0.8f }, { "low", 180 } }, "0:1;0.93:1;0.94:0;1:0");
        x2 ("STUTTER | Onda", "Si allontana a meta' e torna.", 1, { { "rep", 16 }, { "rate", 3 }, { "gate", 0.8f } }, "0:1;0.5:0.25;1:1");
        s ("STUTTER | Coda che balbetta", "I colpi arrivano dopo la parola e si spengono.", 6, 3, { { "sAft", 1 }, { "gate", 0.85f } }); v.back().env = "0:1;0.6:0.7;1:0.3";
        s ("STUTTER | Dopo, in caduta", "La parola si incastra e scende.", 8, 3, { { "sAft", 1 }, { "pitch", -12 }, { "filt", -0.5f } });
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
    in ("dRep", "Delay: ripetizioni", 6, 1, 16); ch ("dRate", "Delay: rate", rt, 1); fl ("dFb", "Delay: feedback", 0.78f, 0.3f, 1); fl ("dDark", "Delay: scurisce", 0.3f); fl ("dPing", "Delay: ping pong", 0.5f); fl ("dLow", "Delay: low cut", 150, 20, 1500, 220); bo ("dRev", "Delay: echi al contrario", false); bo ("dAft", "Delay: dopo la parola", true); bo ("sAft", "Stutter: dopo la parola", false);
    bo ("trOn", "Tremolo", false); ch ("trRate", "Tremolo: rate", rt, 3); fl ("trDepth", "Tremolo: depth", 0.8f);
    bo ("inplace", "Suona nel pezzo", true); bo ("loop", "Anteprima in loop", false); fl ("out", "Output", 0, -24, 12);
    return l;
}
static const juce::StringArray& keepIds() { static const juce::StringArray k { "inplace", "loop" }; return k; }   // comandi del plugin, non del pezzo
static const std::vector<juce::String>& fxIds (juce::AudioProcessor* p = nullptr) { static const std::vector<juce::String> v = [p] { std::vector<juce::String> o; for (auto* q : p->getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q)) if (! keepIds().contains (r->paramID)) o.push_back (r->paramID); return o; }(); return v; }
Processor::Processor() : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)), juce::Thread ("JackpotGrab"), apvts (*this, nullptr, "GRAB", layout())
{ fxIds (this); recBuf.setSize (2, (int) (48000 * kMaxRec)); apvts.state.addListener (this); startThread (juce::Thread::Priority::low); }
Processor::~Processor() { apvts.state.removeListener (this); signalThreadShouldExit(); notify(); stopThread (4000); }
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet(); return i == o && (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()); }
void Processor::prepareToPlay (double s, int) { if (std::abs (s - sr) > 1) { rec = 0; recPos = 0; } sr = s; if (recBuf.getNumSamples() < (int) (s * kMaxRec)) recBuf.setSize (2, (int) (s * kMaxRec)); pl = 0; pg = 0; for (auto& l : live) { l.g = 0; l.last = -1e9; l.id = 0; } notify(); }

template <typename F> static Settings build (F v)
{
    auto i = [&] (const char* id) { return juce::roundToInt (v (id)); }; Settings S; S.mode = i ("mode"); S.len = i ("len"); S.size = v ("size"); S.tone = v ("tone"); S.smooth = v ("smooth"); S.thr = v ("thr"); S.low = v ("low");
    S.rep = i ("rep"); S.rate = i ("rate"); S.fade = v ("fade"); S.pan = v ("pan"); S.panMode = i ("panMode"); S.gate = v ("gate"); S.pitch = v ("pitch"); S.filt = v ("filt");
    S.ch = i ("chOn") > 0; S.chDepth = v ("chDepth"); S.chMix = v ("chMix"); S.ph = i ("phOn") > 0; S.phTone = v ("phTone"); S.phMix = v ("phMix"); S.bv = i ("bvOn") > 0; S.bvSize = v ("bvSize"); S.bvMix = v ("bvMix"); S.out = v ("out");
    S.dRep = i ("dRep"); S.dRate = i ("dRate"); S.dFb = v ("dFb"); S.dDark = v ("dDark"); S.dPing = v ("dPing"); S.dLow = v ("dLow"); S.dRev = i ("dRev") > 0; S.tr = i ("trOn") > 0; S.trRate = i ("trRate"); S.trDepth = v ("trDepth"); S.dAft = i ("dAft") > 0; S.sAft = i ("sAft") > 0; return S;
}
Settings Processor::settings() const
{
    auto S = build ([this] (const char* id) { return value (id); }); S.bpm = std::round (hostBpm.load() * 100) / 100; S.num = hostNum.load(); S.selA = selA.load(); S.selB = selB.load(); S.gen = srcGen.load(); S.env = curve (S.mode); return S;
}
Settings Processor::settingsOf (int i) const
{   // con regLock preso
    if (i == cur.load()) return settings(); const auto& p = *regs[(size_t) i]; const auto& ids = fxIds();
    auto S = build ([&] (const char* id) { for (size_t k = 0; k < ids.size() && k < p.vals.size(); ++k) if (ids[k] == id) return p.vals[k]; return value (id); }); S.bpm = std::round (hostBpm.load() * 100) / 100; S.num = hostNum.load(); S.selA = p.a; S.selB = p.b; S.gen = srcGen.load(); S.env = p.env[juce::jlimit (0, 2, S.mode)]; return S;
}
// ----------------------------------------------------------------------------------------------- pezzi
std::vector<Processor::Shown> Processor::pieces() const
{
    const juce::ScopedLock l (regLock); std::vector<Shown> o; const int c = cur.load(); for (int i = 0; i < (int) regs.size(); ++i) { const auto& p = *regs[(size_t) i]; const auto S = settingsOf (i); o.push_back ({ p.id, i == c ? selA.load() : p.a, i == c ? selB.load() : p.b, p.on, S.mode, S.aft(), p.clip }); } return o;
}
void Processor::capture()
{   // i comandi che si vedono tornano nel pezzo a cui appartengono
    const juce::ScopedLock l (regLock); const int c = cur.load(); if (! juce::isPositiveAndBelow (c, (int) regs.size())) return; auto& p = *regs[(size_t) c]; p.a = selA; p.b = selB; p.vals.clear(); for (auto& id : fxIds()) p.vals.push_back (value (id.toRawUTF8())); for (int m = 0; m < 3; ++m) p.env[m] = curve (m); p.preset = presetName; p.pi = preset;
}
void Processor::show (int i)
{
    const juce::ScopedLock l (regLock); if (! juce::isPositiveAndBelow (i, (int) regs.size())) { cur = -1; return; } const auto p = regs[(size_t) i]; const auto vals = p->vals; cur = -1; const auto& ids = fxIds();
    for (size_t k = 0; k < ids.size() && k < vals.size(); ++k) if (std::abs (value (ids[k].toRawUTF8()) - vals[k]) > 1e-7f) setP (ids[k].toRawUTF8(), vals[k]); for (int m = 0; m < 3; ++m) if (curve (m) != p->env[m]) setCurve (m, p->env[m]);
    selA = p->a; selB = p->b; presetName = p->preset; preset = p->pi; cur = i;
}
int Processor::addPiece (double a, double b, bool snapZero)
{
    if (source() == nullptr) return -1; { const juce::ScopedLock l (regLock); if ((int) regs.size() >= kMaxPieces) return -1; capture(); auto p = std::make_shared<Piece>(); p->id = nextId++; regs.push_back (p); selA = a; selB = b; cur = (int) regs.size() - 1; select (a, b, snapZero); capture(); } publish(); gen.fetch_add (1); notify(); return cur;
}
void Processor::removePiece (int i)
{
    { const juce::ScopedLock l (regLock); if (! juce::isPositiveAndBelow (i, (int) regs.size())) return; capture(); const int c = cur.load(); regs.erase (regs.begin() + i); if (c == i) cur = -1; else if (c > i) cur = c - 1; } publish(); gen.fetch_add (1); notify();
}
void Processor::choosePiece (int i) { { const juce::ScopedLock l (regLock); if (i == cur.load()) return; capture(); show (i); } publish(); gen.fetch_add (1); notify(); }
void Processor::setOn (int i, bool on) { { const juce::ScopedLock l (regLock); if (! juce::isPositiveAndBelow (i, (int) regs.size())) return; regs[(size_t) i]->on = on; } publish(); gen.fetch_add (1); }
void Processor::publish()
{   // quello che l'audio deve suonare
    auto p = std::make_shared<Play>(); { const juce::ScopedLock l (regLock); p->s = source(); p->cur = cur; const int c = cur.load(); for (int i = 0; i < (int) regs.size(); ++i) { const auto& q = *regs[(size_t) i]; if (q.clip != nullptr) p->v.push_back ({ q.id, i == c ? selA.load() : q.a, i == c ? selB.load() : q.b, q.on, q.clip }); else p->v.push_back ({ q.id, i == c ? selA.load() : q.a, i == c ? selB.load() : q.b, false, nullptr }); }
        { const juce::ScopedLock k (keepLock); keepP.push_back (p); } const juce::SpinLock::ScopedLockType s (lock); play_ = p; }
}
juce::String Processor::piecesText() const
{
    const juce::ScopedLock l (regLock); juce::XmlElement x ("REGS"); x.setAttribute ("cur", cur.load()); for (auto& r : regs) { auto* e = x.createNewChildElement ("P"); e->setAttribute ("id", r->id); e->setAttribute ("a", r->a); e->setAttribute ("b", r->b); e->setAttribute ("on", r->on); juce::StringArray v; for (auto f : r->vals) v.add (juce::String (f, 6)); e->setAttribute ("v", v.joinIntoString (" ")); for (int m = 0; m < 3; ++m) if (! r->env[m].empty()) e->setAttribute ("e" + juce::String (m), writeCurve (r->env[m])); e->setAttribute ("name", r->preset); e->setAttribute ("pi", r->pi); }
    return x.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}
void Processor::readPieces (const juce::String& t)
{
    auto x = juce::XmlDocument::parse (t); if (x == nullptr) return; const juce::ScopedLock l (regLock); auto old = regs; regs.clear(); cur = -1;
    for (auto* e : x->getChildIterator()) { if ((int) regs.size() >= kMaxPieces) break; const int id = e->getIntAttribute ("id", nextId); std::shared_ptr<Piece> p; for (auto& o : old) if (o->id == id) p = o; if (p == nullptr) p = std::make_shared<Piece>(); p->id = id; nextId = juce::jmax (nextId, id + 1); p->a = e->getDoubleAttribute ("a"); p->b = e->getDoubleAttribute ("b"); p->on = e->getBoolAttribute ("on", true); p->vals.clear(); for (auto& f : juce::StringArray::fromTokens (e->getStringAttribute ("v"), " ", "")) p->vals.push_back (f.getFloatValue()); for (int m = 0; m < 3; ++m) p->env[m] = parseCurve (e->getStringAttribute ("e" + juce::String (m))); p->preset = e->getStringAttribute ("name"); p->pi = e->getIntAttribute ("pi", -1); regs.push_back (p); }
    show (x->getIntAttribute ("cur", -1));
}
Processor::Snap Processor::snap() { capture(); Snap s { piecesText(), source() }; if (cur < 0) { juce::StringArray v; for (auto& id : fxIds()) v.add (juce::String (value (id.toRawUTF8()), 6)); s.t << "|" << v.joinIntoString (" "); } return s; }
void Processor::mark() { auto s = snap(); if (hasLast && s.t == last.t && s.s == last.s) return; if (hasLast) { past.push_back (last); if (past.size() > 60) past.erase (past.begin()); future.clear(); } last = s; hasLast = true; }
void Processor::restore (const Snap& s)
{
    if (s.s != source()) put (s.s); readPieces (s.t.upToLastOccurrenceOf ("|", false, false)); if (s.t.containsChar ('|')) { const auto v = juce::StringArray::fromTokens (s.t.fromLastOccurrenceOf ("|", false, false), " ", ""); const auto& ids = fxIds(); for (int k = 0; k < v.size() && k < (int) ids.size(); ++k) setP (ids[(size_t) k].toRawUTF8(), v[k].getFloatValue()); }
    publish(); gen.fetch_add (1); notify();
}
void Processor::undo() { mark(); if (past.empty()) return; future.push_back (last); last = past.back(); past.pop_back(); restore (last); }
void Processor::redo() { mark(); if (future.empty()) return; past.push_back (last); last = future.back(); future.pop_back(); restore (last); }
Curve Processor::parseCurve (const juce::String& t)
{
    Curve c; for (auto& k : juce::StringArray::fromTokens (t, ";", "")) if (k.containsChar (':')) c.push_back ({ juce::jlimit (0.0f, 1.0f, k.upToFirstOccurrenceOf (":", false, false).getFloatValue()), juce::jlimit (0.0f, 1.0f, k.fromFirstOccurrenceOf (":", false, false).getFloatValue()) });
    std::stable_sort (c.begin(), c.end(), [] (auto& a, auto& b) { return a.first < b.first; }); if (c.size() < 2 || std::all_of (c.begin(), c.end(), [] (auto& p) { return p.second > 0.999f; })) c.clear(); return c;
}
juce::String Processor::writeCurve (const Curve& c) { juce::String s; for (auto& p : c) s << juce::String (p.first, 4) << ":" << juce::String (p.second, 4) << ";"; return s; }
void Processor::setCurve (int m, const Curve& c) { apvts.state.setProperty ("env" + juce::String (m), writeCurve (c), nullptr); }
void Processor::syncCurves() { for (int m = 0; m < 3; ++m) { auto c = parseCurve (apvts.state.getProperty ("env" + juce::String (m), "").toString()); const juce::SpinLock::ScopedLockType l (cvLock); cv[m].swap (c); } notify(); }
void Processor::renderNow()
{
    const juce::ScopedLock rl (renderLock); auto s = source(); if (s == nullptr) return; bool any = false;
    for (int i = 0; i < kMaxPieces; ++i)
    {
        std::shared_ptr<Piece> p; Settings S; { const juce::ScopedLock l (regLock); if (i >= (int) regs.size()) break; p = regs[(size_t) i]; S = settingsOf (i); if (p->ready && p->done == S && p->clip != nullptr && p->clip->sr == sr) continue; }
        auto c = std::make_shared<Clip> (render (s->b, s->sr, sr, S, &p->cache)); { const juce::ScopedLock k (keepLock); keepC.push_back (c); } { const juce::ScopedLock l (regLock); p->clip = c; p->done = S; p->ready = true; } any = true;
    }
    if (any) { publish(); gen.fetch_add (1); } prune();
}
void Processor::prune()
{
    const juce::ScopedLock k (keepLock); auto go = [] (auto& v) { v.erase (std::remove_if (v.begin(), v.end(), [] (const auto& p) { return p.use_count() == 1; }), v.end()); }; go (keepP); go (keepS); go (keepC);
}
void Processor::run()
{
    while (! threadShouldExit())
    {
        wait (30); if (threadShouldExit()) break;
        prune(); if (recEnd.exchange (false)) finishRec(); renderNow();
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
    const double L = s->secs(); if (s->syl.empty()) { viewA = 0; viewB = L; } else { viewA = juce::jmax (0.0, s->syl[0].a - 0.5); viewB = juce::jmin (L, viewA + 8.0, juce::jmax (viewA + 1.0, s->syl.back().b + 0.5)); }
    {   // se si registra di nuovo lo stesso punto del pezzo, gli effetti restano sulle loro parole; gli altri se ne vanno (ANNULLA li riporta)
        const juce::ScopedLock l (regLock); capture(); auto o = source(); const bool same = o != nullptr && o->timed && s->timed && std::abs (o->bpm - s->bpm) < 0.01; const double d = same ? (o->ppq - s->ppq) * 60 / s->bpm : 0; const int c = cur.load(); std::shared_ptr<Piece> was = juce::isPositiveAndBelow (c, (int) regs.size()) ? regs[(size_t) c] : nullptr; cur = -1;
        std::vector<std::shared_ptr<Piece>> k; for (auto& p : regs) if (same && p->a + d >= 0 && p->b + d <= L) { p->a += d; p->b += d; k.push_back (p); } regs = k; put (s); for (int i = 0; i < (int) regs.size(); ++i) if (regs[(size_t) i] == was) show (i);
    }
    publish(); gen.fetch_add (1); notify();
}
void Processor::put (SourcePtr s)
{
    { const juce::ScopedLock k (keepLock); if (s != nullptr) keepS.push_back (s); } { const juce::SpinLock::ScopedLockType l (lock); src = s; } srcGen.fetch_add (1);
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
    selA = a; selB = b; publish(); notify();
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
    { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked() && aPlay != play_) aPlay = play_; }
    const Play* A = aPlay.get(); const Source* so = A != nullptr ? A->s.get() : nullptr; const float kf = 1.0f / (float) (0.006 * sr); float* d[2] = { buffer.getWritePointer (0), buffer.getWritePointer (C - 1) };
    // ascolto a DAW ferma
    if (const int q = playReq.exchange (0)) { if (pl == 0) { pl = q < 0 ? 0 : q; pp = 0; pg = 1; stopping = false; } else { stopping = true; nextPl = q < 0 ? 0 : q; } }
    if (pl != 0)
    {
        const Play::V* v = A != nullptr && juce::isPositiveAndBelow (A->cur, (int) A->v.size()) ? &A->v[(size_t) A->cur] : nullptr; if (v != nullptr && v->c == nullptr && pl == 1) v = nullptr;
        double a = 0, z = 0;   // secondi, contati dall'inizio della registrazione
        if (so != nullptr) { if (pl == 1 && v) { a = v->c->from (v->a); z = a + v->c->secs(); } else if (pl == 2 && v) { a = v->a; z = v->b; } else if (pl == 3) { a = 0; z = so->secs(); if (v && v->c) { a = juce::jmin (v->a, v->c->from (v->a)) - 0.35; z = juce::jmax (v->b + 0.5, v->c->from (v->a) + v->c->secs() + 0.2); } else for (auto& k : A->v) if (k.c) a = juce::jmin (a, k.c->from (k.a)); } }
        const bool loop = vi ("loop") > 0; const double dt = 1.0 / sr; ctxA = a;
        for (int i = 0; i < n && pl != 0; ++i)
        {
            const double t = a + pp;
            if (z > a && t < z)
            {
                float o[2] = { 0, 0 };
                if (pl == 2 || pl == 3) { const double x = t * so->sr; const int N = so->b.getNumSamples(); if (x >= 0 && x < N - 1) { const float e = juce::jmin (1.0f, (float) ((t - a) * sr + 1) / 64.0f, (float) ((z - t) * sr) / 64.0f); for (int c = 0; c < C; ++c) o[c] += cubic (so->b.getReadPointer (juce::jmin (c, so->b.getNumChannels() - 1)), N, x) * e; } }
                if (pl == 1 || pl == 3) for (auto& k : A->v) if (k.c && (pl == 1 ? &k == v : k.on || &k == v)) { const double x = (t - k.c->from (k.a)) * k.c->sr; const int N = k.c->b.getNumSamples(); const double rx = std::round (x), u = std::abs (x - rx) < 0.01 ? rx : x; if (u >= 0 && u < N) for (int c = 0; c < C; ++c) o[c] += cubic (k.c->b.getReadPointer (c), N, u); }
                for (int c = 0; c < C; ++c) d[c][i] += o[c] * pg; pp += dt;
            }
            else if (loop && ! stopping && z > a) pp = 0; else { pl = 0; if (stopping && nextPl) { pl = nextPl; pp = 0; pg = 1; stopping = false; nextPl = 0; } }
            if (stopping) { pg -= kf; if (pg <= 0) { pl = nextPl; nextPl = 0; pp = 0; pg = 1; stopping = false; } }
        }
        playPos = ctxA + pp;
    }
    playing = pl;
    // NEL PEZZO: ogni effetto suona al suo posto, seguendo la DAW. Il punto e' contato nello stesso modo in cui e' stato registrato, quindi cade sempre sulla sua parola
    const bool act = vi ("inplace") > 0 && isPlaying && hasPpq && rec.load() != 2 && so != nullptr && so->timed; songPos = isPlaying && hasPpq && so != nullptr && so->timed ? (ppq - so->ppq) * 60 / so->bpm : -1e9;
    for (auto& L : live) if (L.id != 0) { bool found = false; if (A != nullptr) for (auto& v : A->v) found |= v.id == L.id; if (! found && L.g <= 0) { L.id = 0; L.c = nullptr; L.last = -1e9; } }
    if (A != nullptr) for (auto& v : A->v) { bool have = false; for (auto& L : live) have |= L.id == v.id; if (! have && v.c != nullptr) for (auto& L : live) if (L.id == 0) { L.id = v.id; L.c = v.c; L.g = 0; L.last = -1e9; break; } }
    const float up = 1.0f / (float) (0.004 * sr);
    for (auto& L : live) if (L.id != 0)
    {
        const Play::V* v = nullptr; if (A != nullptr) for (auto& k : A->v) if (k.id == L.id) v = &k; if (v != nullptr && v->c != L.c && L.g <= 0) { L.c = v->c; L.last = -1e9; }
        const bool on = act && v != nullptr && v->on && L.c != nullptr && v->c == L.c; if ((! on && L.g <= 0) || L.c == nullptr) { L.last = -1e9; continue; }
        const int N = L.c->b.getNumSamples(); double x = L.last;
        if (on) { const double entry = so->ppq + v->a * so->bpm / 60, x0 = std::round ((ppq - entry) * 60 / bp * L.c->sr) + L.c->anchor; if (std::abs (x0 - L.last) > 24) { L.g = x0 <= 0 ? 1.0f : 0.0f; x = x0; } }   // il conto riparte solo se la DAW salta
        for (int i = 0; i < n; ++i, x += 1) { if (x >= 0 && x < N) { L.g = juce::jlimit (0.0f, 1.0f, L.g + (on ? up : -up)); for (int c = 0; c < C; ++c) d[c][i] += L.c->b.getSample (c, (int) x) * L.g; } } if (! on && (x >= N || x < 0)) L.g = 0;
        L.last = x;
    }
}
// ----------------------------------------------------------------------------------------------- esportazione
Processor::Place Processor::place (double beat, double ref, double bpmNow) const
{
    Place p; auto s = source(); if (s == nullptr) return p;
    if (s->timed) { const double start = s->ppq + beat, bar = juce::jmax (0.0, std::floor (start / s->num + 1e-3)); p.ok = true; p.bar = (int) bar + 1; p.pad = (start - bar * s->num) * 60 / bpmNow; return p; }
    const double d = ref - beat; p.lead = d <= 1e-3 ? 0 : 4 * (int) std::ceil (d / 4 - 1e-6); p.pad = (p.lead - d) * 60 / bpmNow; return p;
}
Processor::Place Processor::placeOf (int which) const
{   // senza comporre l'audio: per l'interfaccia
    auto s = source(); if (s == nullptr) return {}; const auto ps = pieces(); const double bp = std::round (hostBpm.load() * 100) / 100, sb = s->timed ? s->bpm : bp; double lo = 1e9, ref = 0; for (int i = 0; i < (int) ps.size(); ++i) { const auto& p = ps[(size_t) i]; if (p.clip == nullptr || p.clip->b.getNumSamples() == 0 || (which >= 0 ? i != which : ! p.on)) continue; lo = juce::jmin (lo, p.a * sb / 60 - p.clip->anchor / p.clip->sr * bp / 60); if (which >= 0) ref = p.a * sb / 60; }
    return lo > 1e8 ? Place() : place (lo, ref, bp);
}
Processor::Out Processor::compose (int which) const
{
    Out o; auto s = source(); if (s == nullptr) return o; const auto ps = pieces(); o.bpm = std::round (hostBpm.load() * 100) / 100; const double sb = s->timed ? s->bpm : o.bpm; o.sr = sr; std::vector<std::pair<double, ClipPtr>> v;   // inizio in quarti
    for (int i = 0; i < (int) ps.size(); ++i) { const auto& p = ps[(size_t) i]; if (p.clip == nullptr || p.clip->b.getNumSamples() == 0 || (which >= 0 ? i != which : ! p.on)) continue; v.push_back ({ p.a * sb / 60 - p.clip->anchor / p.clip->sr * o.bpm / 60, p.clip }); if (which >= 0) o.ref = p.a * sb / 60; }
    o.n = (int) v.size(); if (v.empty()) return o; double lo = 1e9, hi = -1e9; for (auto& q : v) { lo = juce::jmin (lo, q.first); hi = juce::jmax (hi, q.first * 60 / o.bpm + q.second->secs()); } o.beat = lo; const double t0 = lo * 60 / o.bpm; o.b.setSize (2, (int) std::ceil ((hi - t0) * o.sr) + 2); o.b.clear();
    for (auto& q : v) { const int at = (int) std::lround ((q.first * 60 / o.bpm - t0) * o.sr), n = juce::jmin (q.second->b.getNumSamples(), o.b.getNumSamples() - at); for (int c = 0; c < 2; ++c) o.b.addFrom (c, at, q.second->b, c, 0, n); }
    const float pk = o.b.getMagnitude (0, o.b.getNumSamples()); if (pk > 0.98f) o.b.applyGain (0.98f / pk);
    if (o.n == 1) { const auto& c = v[0].second->s; if (c.mode == REVERSE) o.name << "Reverse " << juce::String (lenName (c.len)).replace ("/", "-") << " batt"; else if (c.mode == DELAY) o.name << "Delay " << c.dRep << "x" << juce::String (rateName (c.dRate)).replace ("/", "-"); else o.name << "Stutter " << c.rep << "x" << juce::String (rateName (c.rate)).replace ("/", "-"); } else o.name << o.n << " effetti"; return o;
}
Buf Processor::exportBuffer (const Out& o) const
{   // Ableton indovina la durata delle clip arrotondandola a una potenza di due di quarti: se il file e' gia' cosi', la velocita' resta quella vera
    if (o.n == 0) return {}; const int n = o.b.getNumSamples(), front = (int) std::lround (place (o.beat, o.ref, o.bpm).pad * o.sr); const double q = 60.0 / o.bpm * o.sr; double beats = 4; while (std::lround (beats * q) < front + n) beats *= 2; const int total = (int) std::lround (beats * q);
    Buf b (2, total); b.clear(); const int skip = juce::jmax (0, -front), at = juce::jmax (0, front), m = juce::jmin (n - skip, total - at); if (m > 0) { for (int k = 0; k < 2; ++k) b.copyFrom (k, at, o.b, k, skip, m); if (skip > 0) b.applyGainRamp (0, juce::jmin (m, (int) (0.01 * o.sr)), 0, 1); } return b;
}
juce::File Processor::exportClip (int which)
{
    if (source() == nullptr) return {}; renderNow(); const auto o = compose (which); if (o.n == 0) return {}; const auto p = place (o.beat, o.ref, o.bpm); const Buf b = exportBuffer (o);
    juce::String nm = o.name; nm << " " << juce::String (o.bpm, 1) << " bpm"; if (p.ok) nm << " da batt " << p.bar; nm << " " << juce::Time::getCurrentTime().formatted ("%H.%M.%S");
    auto f = folder().getNonexistentChildFile (nm, ".wav"); juce::WavAudioFormat wav; std::unique_ptr<juce::OutputStream> os (f.createOutputStream()); if (os == nullptr) return {};
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), o.sr, 2, 24, {}, 0)); if (w == nullptr) return {}; os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); w.reset(); lastFile = f; return f;
}
// ----------------------------------------------------------------------------------------------- preset e stato
void Processor::loadPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) presets().size())) return;
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) if (! keepIds().contains (r->paramID) && r->paramID != "out") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& kv : presets()[(size_t) i].v) setP (kv.first, kv.second); for (int m = 0; m < 3; ++m) setCurve (m, m == vi ("mode") ? parseCurve (presets()[(size_t) i].env) : Curve()); preset = i; const juce::String n (presets()[(size_t) i].name); presetName = n.contains (" | ") ? n.fromFirstOccurrenceOf (" | ", false, false) : n;
}
bool Processor::savePresetFile (const juce::File& f) { juce::XmlElement x ("GRABPRESET"); for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) if (! keepIds().contains (r->paramID) && r->paramID != "out") x.setAttribute (r->paramID, r->convertFrom0to1 (r->getValue())); for (int m = 0; m < 3; ++m) x.setAttribute ("env" + juce::String (m), writeCurve (curve (m))); const bool ok = x.writeTo (f); if (ok) { presetName = f.getFileNameWithoutExtension(); preset = -1; } return ok; }
bool Processor::loadPresetFile (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("GRABPRESET")) return false;
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) if (x->hasAttribute (r->paramID) && ! keepIds().contains (r->paramID) && r->paramID != "out") r->setValueNotifyingHost (r->convertTo0to1 ((float) x->getDoubleAttribute (r->paramID))); for (int m = 0; m < 3; ++m) setCurve (m, parseCurve (x->getStringAttribute ("env" + juce::String (m))));
    if (! x->hasAttribute ("dAft")) setP ("dAft", 0);   // i preset di prima avevano il delay davanti alla parola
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
    capture(); auto st = apvts.copyState(); std::unique_ptr<juce::XmlElement> x (st.createXml()); x->setAttribute ("preset", preset); x->setAttribute ("presetName", presetName);
    x->setAttribute ("regs", piecesText()); x->setAttribute ("viewA", viewA); x->setAttribute ("viewB", viewB); x->setAttribute ("bpm", hostBpm.load());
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
    const bool old = ! x->hasAttribute ("regs"); { const juce::ScopedLock l (regLock); regs.clear(); cur = -1; } past.clear(); future.clear(); hasLast = false;
    preset = x->getIntAttribute ("preset", 0); presetName = x->getStringAttribute ("presetName", "Init"); hostBpm = x->getDoubleAttribute ("bpm", 120); apvts.replaceState (juce::ValueTree::fromXml (*x)); syncCurves(); if (old) setP ("dAft", 0);
    if (b.getNumSamples() == 0) { put (nullptr); publish(); gen.fetch_add (1); return; }
    setSource (std::move (b), rate, timed, ppq, bp, num); viewA = x->getDoubleAttribute ("viewA"); viewB = x->getDoubleAttribute ("viewB"); const int pr = preset; const auto pn = presetName;
    if (old) { addPiece (x->getDoubleAttribute ("selA"), x->getDoubleAttribute ("selB"), false); preset = pr; presetName = pn; capture(); } else readPieces (x->getStringAttribute ("regs"));   // un progetto di prima: il suo pezzo diventa il primo della lista
    renderNow(); publish();
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new jgrab::Processor(); }
