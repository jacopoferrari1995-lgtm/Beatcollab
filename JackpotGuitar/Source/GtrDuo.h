#pragma once
// DUO: due generatori Jackpot che si seguono. Ogni plugin aperto pubblica giro e note in Musica/Jackpot/Link/parti/<id>.xml.
// Chi ne ascolta un altro lo rilegge quando cambia. Niente rimbalzi: un cambio fatto dalla persona ha hops = 0; chi risponde scrive
// hops = 1 e a quello nessuno risponde. Cosi' chi tocchi resta come l'hai fatto e gli altri si adattano.
#include "GtrEar.h"
#include <juce_events/juce_events.h>

namespace gtr
{
struct LivePart { juce::String id, kind, name, follows, piece, forma; int parte = -1, intro = 0; bool canzone = false;   // piece: il pezzo comune caricato ("TRAP | Palazzina")
    juce::int64 epoch = 0, stamp = 0; int hops = 0; GiroMeta giro; Ref ref; bool ok = false; };
inline juce::File& partsDir() { static juce::File d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Link").getChildFile ("parti"); return d; }
inline juce::File partFile (const juce::String& id) { return partsDir().getChildFile (juce::File::createLegalFileName (id) + ".xml"); }
inline LivePart readPart (const juce::File& f, bool notes = true)
{
    LivePart p; auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("PARTE")) return p;
    p.id = x->getStringAttribute ("id"); p.kind = x->getStringAttribute ("strumento"); p.name = x->getStringAttribute ("nome"); p.follows = x->getStringAttribute ("ascolta"); p.piece = x->getStringAttribute ("pezzo"); p.parte = x->getIntAttribute ("parte", -1); p.intro = x->getIntAttribute ("intro", 0); p.canzone = x->getBoolAttribute ("canzone"); p.forma = x->getStringAttribute ("forma");
    p.epoch = x->getStringAttribute ("epoca").getLargeIntValue(); p.hops = x->getIntAttribute ("salti"); p.stamp = f.getLastModificationTime().toMilliseconds();
    p.giro = GiroMeta::from (juce::JSON::parse (x->getStringAttribute ("giro"))); p.ref.kind = juce::jlimit (0, kEarKinds - 1, x->getIntAttribute ("tipo")); p.ref.len = juce::jlimit (4.0, 64.0, x->getDoubleAttribute ("durata", 16)); p.ref.id = p.id; p.ref.name = p.kind + ": " + p.name;
    if (notes) { p.ref.n = Ref::notesFrom (x->getStringAttribute ("note")); p.ref.analyse(); }
    p.ok = p.id.isNotEmpty() && p.giro.ok; return p;
}

template <class Pr> class Duo : private juce::Timer
{
public:
    Pr& p; const char* kind; std::shared_ptr<const Ref> ref; bool linkOut = true; juce::String status, waitingId, waitingName; double waitUntil = 0;
    Duo (Pr& pr, const char* k) : p (pr), kind (k) {}
    ~Duo() override { stopTimer(); auto& o = owners(); for (auto it = o.begin(); it != o.end();) it = it->second == this ? o.erase (it) : std::next (it); }
    void reloaded() { lastKey = {}; fileStamp = {}; if (live) { ensureId(); } }   // progetto riaperto: non e' un cambio fatto dalla persona
    juce::String prop (const char* k) const { return p.apvts.state.getProperty (k).toString(); }
    juce::String myId() const { return prop ("shareId"); }
    bool active() const { return ref != nullptr && ! ref->n.empty(); }
    bool linked() const { return active() && prop ("refId").isNotEmpty() && (bool) p.apvts.state.getProperty ("refLive", true); }
    bool mutual() const { return linked() && partnerFollowsMe; }
    // ascolto a senso unico: il giro lo decide l'altro
    bool holdsGiro() const { return active() && ! mutual() && ref->kind != EK_BATTERIA; }
    GiroMeta meta() const
    {
        GiroMeta m; m.key = p.vi ("key"); m.scale = p.vi ("scale"); m.genre = p.vi ("genre"); m.mood = p.vi ("mood"); m.bars = p.vi ("bars"); m.perBar = p.vi ("perBar"); m.color = p.vi ("color"); m.half = p.v ("half") > 0.5f; m.tl = writeTl (giroOf (p));
        if (auto P = p.mainPart()) { juce::StringArray c; for (size_t i = 0; i < P->chords.size() && i < 16; ++i) c.add (P->chords[i].name); m.chords = c.joinIntoString (" "); } m.ok = m.exact = true; return m;
    }
    juce::MidiMessage midiMeta() { ensureId(); auto P = p.mainPart(); const auto n = notesOf (*P); return metaMessage (meta(), myId(), juce::String (kind) + ": " + p.presetName, guessKind (n), P->len()); }
    // da chiamare quando l'editor si apre o si esporta: da qui il plugin si fa sentire dagli altri
    void open() { if (! linkOut) return; ensureId(); live = true; publish(); clean(); if (! isTimerRunning()) startTimer (600); }
    // dallo stato (progetto riaperto, annulla)
    void sync()
    {
        const auto s = prop ("refNotes"); if (s == loaded && (s.isEmpty() || (ref != nullptr && ref->kind == (int) p.apvts.state.getProperty ("refKind", 0)))) return;
        loaded = s; if (s.isEmpty()) { ref.reset(); return; }
        auto r = std::make_shared<Ref>(); r->n = Ref::notesFrom (s); r->len = juce::jlimit (4.0, 64.0, (double) p.apvts.state.getProperty ("refLen", 16.0)); r->kind = juce::jlimit (0, kEarKinds - 1, (int) p.apvts.state.getProperty ("refKind", 0)); r->name = prop ("refName"); r->id = prop ("refId"); r->analyse(); ref = r;
        if (linked() && linkOut) { live = true; ensureId(); if (! isTimerRunning()) startTimer (600); }   // progetto riaperto: il collegamento continua anche a finestra chiusa
    }
    juce::String key() const { return active() ? ref->fp + "|" + juce::String (p.vi ("rel")) + "|" + juce::String (juce::roundToInt (p.v ("relAmt") * 100)) + (samePiece() ? "|pezzo" : "") : juce::String(); }
    void drop() { p.undo.beginNewTransaction(); for (auto* k : { "refNotes", "refName", "refId" }) p.apvts.state.setProperty (k, "", &p.undo); seen = 0; partnerFollowsMe = false; sync(); touched = true; }
    bool hearFile (const juce::File& f)
    {
        auto h = readMidi (f); if (! h.ok) { say (h.error); return false; }
        if (h.ref.id.isNotEmpty() && h.ref.id == myId()) { say ("Questo MIDI viene da questo stesso plugin"); return false; }
        if (h.ref.id.isNotEmpty()) { auto lp = readPart (partFile (h.ref.id)); if (lp.ok) return hearLive (lp); }
        p.undo.beginNewTransaction(); if (h.giro.ok) adopt (h.giro); else if (h.ref.kind == EK_BATTERIA) p.setV ("bars", (float) juce::jmax (p.vi ("bars"), h.giro.bars));
        if (h.ref.id.isEmpty() || ! linkOut) h.ref.id = {}; store (h.ref); p.curPreset = -1;
        say (juce::String (earKindName (h.ref.kind)) + (h.giro.ok ? ": " + juce::String (noteName (h.giro.key)) + " " + scaleName (h.giro.scale) + ", " + juce::String (parseTl (h.giro.tl).size()) + (h.giro.exact ? " accordi (giro esatto)" : " accordi riconosciuti") : juce::String (": seguo il ritmo"))); return true;
    }
    bool hearLive (const LivePart& lp)
    {
        if (! lp.ok || lp.id == myId()) return false;
        p.undo.beginNewTransaction(); fileStamp = {}; pending.reset(); p.apvts.state.setProperty ("refLive", true, nullptr); const bool pz = takePiece (lp); segui (lp); adopt (lp.giro); store (lp.ref); seen = lp.epoch; giroSeen = lp.giro.sig(); partnerFollowsMe = lp.follows == myId() && lp.follows.isNotEmpty(); if (! pz) p.curPreset = -1; if (linkOut && ! isTimerRunning()) startTimer (600);
        say ("Ascolto " + lp.ref.name + (partnerFollowsMe ? " (e lui ascolta te)" : "")); return true;
    }
    // l'altro ha caricato un pezzo comune: io prendo la mia parte dello stesso pezzo (una volta sola: poi posso cambiarla come voglio)
    bool takePiece (const LivePart& lp)
    {
        if (lp.piece.isEmpty()) { pieceSeen = {}; return false; } if (lp.piece == pieceSeen) return false; pieceSeen = lp.piece; if (p.piece() == lp.piece) return true;
        quiet = true; const bool ok = p.loadPiece (lp.piece); quiet = false; return ok;
    }
    // stessa sezione, stessa forma: se uno va in strofa ci vanno tutti
    void segui (const LivePart& lp)
    {
        if (lp.parte < 0) return; quiet = true; if (lp.parte != p.canz.sez()) p.canz.vai (lp.parte); if (lp.intro != p.canz.var (SZ_INTRO)) p.canz.setVar (SZ_INTRO, lp.intro); if (lp.canzone != p.canz.suona()) p.canz.setSuona (lp.canzone); if (lp.forma.isNotEmpty() && lp.forma != scriviForma (p.canz.forma())) p.canz.put ("forma", lp.forma); quiet = false;
    }
    // le due parti dello stesso pezzo sono gia' scritte insieme: l'ascolto le ritocca appena
    bool samePiece() const { return linked() && pieceSeen.isNotEmpty() && p.piece() == pieceSeen; }
    void setLive (bool b) { p.apvts.state.setProperty ("refLive", b, nullptr); if (b) seen = 0; publish(); }
    static std::vector<LivePart> others (const juce::String& me)
    {
        std::vector<LivePart> v; const auto now = juce::Time::currentTimeMillis(); for (auto& f : partsDir().findChildFiles (juce::File::findFiles, false, "*.xml")) { if (now - f.getLastModificationTime().toMilliseconds() > 12 * 3600 * 1000LL) continue; auto lp = readPart (f, false); if (lp.ok && lp.id != me) v.push_back (lp); }
        std::sort (v.begin(), v.end(), [] (const LivePart& a, const LivePart& b) { return a.stamp > b.stamp; }); if (v.size() > 12) v.resize (12); return v;
    }
    // dopo ogni rigenerazione: se l'ha cambiata la persona e' un'epoca nuova, se rispondevo a un altro no
    void regenerated()
    {
        if (quiet) return;
        const auto k = p.settingsKey() + p.canz.linkKey() + (p.mainEdited() ? prop ("edit") : juce::String()); if (k == lastKey) return; const bool first = lastKey.isEmpty(); lastKey = k;
        if (answering) { hops = 1; epoch = seen; answering = false; } else if (! first)
        {
            hops = 0; epoch = juce::Time::currentTimeMillis();
            if (pending != nullptr && linked() && ! p.mainEdited()) { auto r = pending; pending.reset(); store (*r); }   // riparto dalla sua ultima risposta
        }
        publish();
    }
    void publish()
    {
        if (! linkOut || ! live || myId().isEmpty()) return; auto P = p.mainPart(); if (P == nullptr) return;
        const auto n = notesOf (*P); juce::XmlElement x ("PARTE"); Ref r; r.n = n;
        x.setAttribute ("id", myId()); x.setAttribute ("strumento", kind); x.setAttribute ("nome", p.presetName); x.setAttribute ("pezzo", p.piece()); x.setAttribute ("parte", p.canz.sez()); x.setAttribute ("intro", p.canz.var (SZ_INTRO)); x.setAttribute ("canzone", p.canz.suona()); x.setAttribute ("forma", scriviForma (p.canz.forma())); x.setAttribute ("ascolta", linked() ? prop ("refId") : juce::String()); x.setAttribute ("epoca", juce::String (epoch)); x.setAttribute ("salti", hops);
        x.setAttribute ("giro", juce::JSON::toString (meta().toVar(), true)); x.setAttribute ("tipo", guessKind (n)); x.setAttribute ("durata", P->len()); x.setAttribute ("note", r.notesToString());
        partsDir().createDirectory(); auto f = partFile (myId()), t = f.getSiblingFile (f.getFileNameWithoutExtension() + ".tmp"); if (x.writeTo (t)) t.moveFileTo (f);
    }
    // un giro di controllo (dal timer; nei test si chiama a mano)
    void tick()
    {
        if (! linkOut) return;
        if (linked())
        {
            const auto f = partFile (prop ("refId")); const auto st = headOf (f); if (st.isNotEmpty() && st != fileStamp)
            {
                fileStamp = st; const auto lp = readPart (f); if (lp.ok)
                {
                    const bool was = partnerFollowsMe; partnerFollowsMe = lp.follows == myId() && myId().isNotEmpty(); if (was != partnerFollowsMe) say (partnerFollowsMe ? lp.kind + " adesso ascolta te: vi seguite a vicenda" : lp.kind + " non ti ascolta piu'");
                    if (lp.hops > 0 && lp.ref.fp != ref->fp) pending = std::make_shared<Ref> (lp.ref);   // ha risposto a me: la usero' al mio prossimo cambio
                    if (lp.hops == 0 && lp.epoch > seen && lp.epoch > epoch)
                    {   // l'altro e' cambiato: prendo il giro (se e' nuovo) e le note, e riscrivo la mia parte
                        seen = lp.epoch; const auto before = p.settingsKey(); const bool pz = takePiece (lp); segui (lp); if (lp.giro.sig() != meta().sig()) adopt (lp.giro); store (lp.ref); if (! pz && p.piece() != lp.piece) p.curPreset = -1; answering = true; p.regenerate(); if (p.settingsKey() == before) answering = false; say (pz ? lp.kind + " ha caricato " + lp.name + ": ho preso la mia parte dello stesso pezzo" : lp.kind + " e' cambiato: mi sono adattato");
                    }
                }
            }
        }
        // qualcuno mi ascolta e io no: proposta di seguirsi a vicenda
        if (++scan % 3 == 0 && live) { waitingId = {}; if (! linked()) for (auto& o : others (myId())) if (o.follows == myId() && myId().isNotEmpty()) { waitingId = o.id; waitingName = o.kind; break; } }
    }
    void say (const juce::String& s) { status = s; waitUntil = juce::Time::getMillisecondCounterHiRes() + 9000; }
    juce::String message() const { return juce::Time::getMillisecondCounterHiRes() < waitUntil ? status : juce::String(); }
    void adopt (const GiroMeta& g)
    {
        if (! g.ok || (bool) p.apvts.state.getProperty ("lockProg", false)) return;
        p.setV ("key", (float) g.key); p.setV ("scale", (float) g.scale); p.setV ("bars", (float) g.bars); const bool nuovo = g.genre >= 0 && g.genre != p.vi ("genre"); if (g.genre >= 0) p.setV ("genre", (float) g.genre); if (nuovo) p.vestiGenere(); if (g.mood >= 0) p.setV ("mood", (float) g.mood);
        if (g.exact) { p.setV ("perBar", (float) g.perBar); p.setV ("color", (float) g.color); p.setV ("half", (float) g.half); } else p.setV ("half", 0);
        writeGiro (p, parseTl (g.tl));
    }
    // GENERA, A CASO e i preset: se il giro lo decide un altro (o e' bloccato) lo rimettono com'era
    struct Keep
    {
        Pr& p; bool on; std::vector<std::pair<const char*, float>> v; std::vector<std::pair<const char*, juce::var>> s;
        Keep (Pr& q, bool o) : p (q), on (o) { if (! on) return; for (auto* k : { "key", "scale", "genre", "mood", "bars", "perBar", "color", "half", "borrow", "rel", "relAmt" }) v.push_back ({ k, p.v (k) }); for (auto* k : { "prog", "slotOv", "slotOff", "tl" }) s.push_back ({ k, p.apvts.state.getProperty (k) }); }
        ~Keep() { if (! on) return; for (auto& x : v) p.setV (x.first, x.second); for (auto& x : s) p.apvts.state.setProperty (x.first, x.second.isVoid() ? juce::var ("") : x.second, &p.undo); }
    };
    juce::int64 epoch = 0, seen = 0; int hops = 1; bool partnerFollowsMe = false;
private:
    juce::String loaded, lastKey, giroSeen, pieceSeen; bool quiet = false, live = false, answering = false, touched = false; juce::String fileStamp; int scan = 0; std::shared_ptr<Ref> pending;
    static std::map<juce::String, const void*>& owners() { static std::map<juce::String, const void*> o; return o; }   // una traccia duplicata non deve usare lo stesso nome
    // l'inizio del file dice epoca, salti e chi ascolta: l'ora di modifica del disco ha la precisione di un secondo e non basta
    static juce::String headOf (const juce::File& f) { juce::FileInputStream in (f); if (! in.openedOk()) return {}; char b[900] {}; const int n = in.read (b, 899); return n > 40 ? juce::String (juce::CharPointer_UTF8 (b), (size_t) 0 + (size_t) juce::CharPointer_UTF8 (b).length()) : juce::String(); }
    void ensureId() { auto& o = owners(); const auto it = o.find (myId()); if (myId().isEmpty() || (it != o.end() && it->second != this)) p.apvts.state.setProperty ("shareId", juce::String (kind).toLowerCase() + "-" + juce::Uuid().toString().substring (0, 12), nullptr); o[myId()] = this; }
    void store (const Ref& r) { auto& s = p.apvts.state; s.setProperty ("refLen", r.len, &p.undo); s.setProperty ("refKind", r.kind, &p.undo); s.setProperty ("refName", r.name, &p.undo); s.setProperty ("refId", r.id, &p.undo); s.setProperty ("refNotes", r.notesToString(), &p.undo); sync(); publish(); }
    static void clean() { const auto now = juce::Time::currentTimeMillis(); for (auto& f : partsDir().findChildFiles (juce::File::findFiles, false, "*.xml")) if (now - f.getLastModificationTime().toMilliseconds() > 7 * 24 * 3600 * 1000LL) f.deleteFile(); }
    void timerCallback() override { tick(); }
};
}
