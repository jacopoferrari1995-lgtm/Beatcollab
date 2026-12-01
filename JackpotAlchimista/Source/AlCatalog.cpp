#include "AlCatalog.h"

namespace alc
{
using namespace jpre;
namespace
{
PSpec S (const char* l, float lo, float hi, float def, int fmt, juce::StringArray it = {}) { PSpec s; s.label = l; s.lo = lo; s.hi = hi; s.def = def; s.fmt = fmt; s.items = std::move (it); return s; }
template <class T> std::function<std::unique_ptr<Fx>()> mk() { return [] { return std::unique_ptr<Fx> (new T()); }; }
// un motore gia' collaudato di Mixology dentro un elemento di Alchimia
class JmxFx : public Fx
{
public:
    explicit JmxFx (int t) : e (jmx::makeEngine (t)) {}
    void prepare (double s, int mb) override { if (e) e->prepare (s, mb); }
    void process (float* L, float* R, int n, const float* v, const Ctx& c) override { if (e) e->process (L, R, n, v, c); }
    int latency (const float* v) const override { return e ? e->latency (v) : 0; }
    std::unique_ptr<jmx::Engine> e;
};
}

const std::vector<AMod>& mods()
{
    static std::vector<AMod> v = []
    {
        std::vector<AMod> m;
        auto own = [&m] (const char* id, const char* name, int cat, const char* desc, std::vector<PSpec> spec, std::function<std::unique_ptr<Fx>()> make, bool send = false, float mix = 1, std::function<juce::String (int, float)> custom = {})
        { AMod a; a.id = id; a.name = juce::String::fromUTF8 (name); a.cat = cat; a.desc = juce::String::fromUTF8 (desc); a.spec = std::move (spec); a.spec.resize (kP); a.make = std::move (make); a.send = send; a.defMix = mix; a.custom = std::move (custom); m.push_back (a); };
        auto mix = [&m] (const char* id, const char* name, int cat, const char* desc, const char* jmxName, float defMix = -1, std::vector<int> hide = {})
        {
            const int t = jmx::findMod (jmxName); if (t < 0) return;
            const auto& d = jmx::mod (t); AMod a; a.id = id; a.name = juce::String::fromUTF8 (name); a.cat = cat; a.desc = juce::String::fromUTF8 (desc);
            a.spec = d.spec; a.spec.resize (kP); for (int h : hide) a.spec[(size_t) h].label = nullptr;
            a.jmxType = t; a.send = d.send; a.defMix = defMix >= 0 ? defMix : d.defMix; a.custom = d.custom;
            a.make = [t] { return std::unique_ptr<Fx> (new JmxFx (t)); }; m.push_back (a);
        };
        { AMod e; e.id = "vuoto"; e.name = "VUOTO"; e.desc = "Scegli un elemento."; e.spec.resize (kP); m.push_back (e); }
        // ---------------------------------------------------------------- SPAZIO
        mix ("lastra", "LASTRA", C_SPAZIO, "Lastra metallica morbida e modulata: coda densa che respira. Voci, rullanti, synth.", "LUSH PLATE");
        mix ("sala", "SALA", C_SPAZIO, "Sala grande digitale: coda larga, bassi lunghi, il riverbero dei dischi anni 80-90.", "HALL 480");
        mix ("stanza", "STANZA", C_SPAZIO, "Stanza vera e corta: mette il suono in uno spazio senza allontanarlo.", "ROOM");
        mix ("abisso", "ABISSO", C_SPAZIO, "Spazio enorme che non finisce, con lo SHIMMER un'ottava sopra: pad, transizioni, voci eteree.", "BLACKHOLE", 0.35f);
        mix ("molla", "MOLLA", C_SPAZIO, "Molla d'acciaio: il boing gocciolante del dub e del boom bap sporco.", "SPRING");
        // ---------------------------------------------------------------- ECO
        mix ("nastro_eco", "ECO A NASTRO", C_ECO, "Eco a nastro: ripetizioni che si scuriscono, saturano e ondeggiano.", "TAPE ECHO");
        mix ("pingpong", "PING PONG", C_ECO, "Le ripetizioni rimbalzano fra sinistra e destra: allarga lasciando libero il centro.", "PING PONG");
        mix ("dub", "DUB", C_ECO, "Feedback alto e ripetizioni sempre piu' strette: oltre il 100% autoscilla.", "DUB DELAY");
        mix ("digitale", "ECO DIGITALE", C_ECO, "Eco pulita e precisa: ripetizioni identiche a tempo.", "DIGITAL 2290");
        // ---------------------------------------------------------------- WARP
        own ("grani", "GRANI", C_WARP, "Fa a pezzetti il suono e lo risparge in una nuvola: GRANA, DENSITA', PITCH e FREEZE per congelarlo.",
             { S ("GRANA", 10, 500, 120, F_MS), S ("DENSITA'", 1, 60, 14, F_NUM), S ("PITCH", -24, 24, 0, F_NUM), S ("SPARGI", 0, 1, 0.3f, F_PCT), S ("AL CONTRARIO", 0, 1, 0.2f, F_PCT),
               S ("FREEZE", 0, 1, 0, F_BOOL), S ("STEREO", 0, 1, 0.7f, F_PCT), S ("FEEDBACK", 0, 0.9f, 0.2f, F_PCT), S ("OTTAVE", 0, 1, 0, F_PCT) }, mk<Grains>(), true, 0.5f,
             [] (int i, float x) -> juce::String { if (i == 2) { const int st = juce::roundToInt (-24 + x * 48); return (st > 0 ? "+" : "") + juce::String (st) + " st"; } return {}; });
        own ("pitch", "PITCH", C_WARP, "Sposta l'intonazione fino a due ottave su o giu' senza cambiare il tempo.",
             { S ("SEMITONI", -24, 24, 0, F_NUM), S ("CENT", -100, 100, 0, F_NUM), S ("GRANA", 20, 150, 60, F_MS) }, mk<Pitch>(), false, 1,
             [] (int i, float x) -> juce::String { if (i == 0) { const int st = juce::roundToInt (-24 + x * 48); return (st > 0 ? "+" : "") + juce::String (st) + " st"; } return {}; });
        own ("mezza", "MEZZA VELOCITA'", C_WARP, "Il nastro rallenta: tutto piu' grave, scuro e pesante come a meta' velocita'.",
             { S ("VELOCITA'", 0.25f, 1, 0.5f, F_CUSTOM), S ("TONO", 1000, 20000, 9000, F_HZ), S ("WOW", 0, 1, 0.3f, F_PCT), S ("GRANA", 40, 200, 120, F_MS) }, mk<HalfSpeed>(), false, 1,
             [] (int i, float x) -> juce::String { if (i == 0) return "x" + juce::String (0.25f + x * 0.75f, 2); return {}; });
        own ("ottave", "OTTAVE", C_WARP, "Aggiunge ottave sotto e sopra (e la quinta) al suono originale: bassi enormi o brillantezza.",
             { S ("-2 OTTAVE", 0, 1, 0, F_PCT), S ("-1 OTTAVA", 0, 1, 0.6f, F_PCT), S ("+1 OTTAVA", 0, 1, 0.3f, F_PCT), S ("QUINTA", 0, 1, 0, F_PCT), S ("TONO", 500, 20000, 12000, F_HZ) }, mk<Octaves>(), true, 0.6f);
        own ("retro", "RETRO", C_WARP, "Suona al contrario pezzi a tempo appena passati: il reverse senza tagliare la clip.",
             { S ("LUNGHEZZA", 0, 4, 2, F_ITEMS, { "1/16", "1/8", "1/4", "1/2", "1 BAT" }), S ("FEEDBACK", 0, 0.8f, 0, F_PCT), S ("MORBIDO", 0, 1, 0.3f, F_PCT) }, mk<Reverse>(), true, 0.5f);
        // ---------------------------------------------------------------- RITMO
        own ("stutter", "STUTTER", C_RITMO, "Ripete a tempo il pezzo appena suonato, con rampa di pitch e coda: rulli, glitch, ripetizioni.",
             { S ("PEZZO", 0, 6, 3, F_ITEMS, { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64" }), S ("PROBABILITA'", 0, 1, 0.35f, F_PCT), S ("OGNI", 0, 3, 1, F_ITEMS, { "1/8", "1/4", "1/2", "1 BAT" }),
               S ("RAMPA", -12, 12, 0, F_NUM), S ("CODA", 0, 1, 0.3f, F_PCT), S ("GATE", 0.2f, 1, 0.9f, F_PCT) }, mk<Stutter>(), false, 1);
        own ("gate", "GATE RITMICO", C_RITMO, "Apre e chiude il suono a tempo su un ritmo: trance gate, trap, house.",
             { S ("RITMO", 0, 11, 1, F_ITEMS, TranceGate::patterns()), S ("PASSO", 0, 2, 1, F_ITEMS, { "1/32", "1/16", "1/8" }), S ("FORMA", 0, 1, 0.3f, F_PCT), S ("PROFONDITA'", 0, 1, 1, F_PCT),
               S ("SWING", 0, 1, 0, F_PCT), S ("DURATA", 0.1f, 1, 0.6f, F_PCT) }, mk<TranceGate>());
        own ("pompa", "POMPA", C_RITMO, "Abbassa e rialza il volume a tempo come un sidechain sulla cassa, senza sidechain.",
             { S ("OGNI", 0, 3, 1, F_ITEMS, { "1/8", "1/4", "1/2", "1 BAT" }), S ("PROFONDITA'", 0, 1, 0.7f, F_PCT), S ("CURVA", 0, 1, 0.4f, F_PCT), S ("TENUTA", 0, 1, 0.1f, F_PCT) }, mk<Pump>());
        own ("stop", "FRENO", C_RITMO, "Il nastro che si ferma: FRENO su una macro per tape stop a mano, AUTO lo fa da solo sull'ultimo battito.",
             { S ("FRENO", 0, 1, 0, F_PCT), S ("CURVA", 0, 1, 0.5f, F_PCT), S ("AUTO", 0, 4, 0, F_ITEMS, { "OFF", "OGNI BAT", "2 BAT", "4 BAT", "8 BAT" }), S ("RISPOSTA", 10, 800, 150, F_MS) }, mk<TapeStop>());
        own ("pan", "AUTOPAN", C_RITMO, "Sposta il suono fra sinistra e destra a tempo.",
             { S ("VELOCITA'", 0, 6, 3, F_ITEMS, { "2 BAT", "1 BAT", "1/2", "1/4", "1/8", "1/16", "1/32" }), S ("PROFONDITA'", 0, 1, 0.7f, F_PCT), S ("FORMA", 0, 2, 0, F_ITEMS, { "SENO", "TRIANGOLO", "QUADRA" }), S ("OMBRA", 0, 1, 0.3f, F_PCT) }, mk<AutoPan>());
        // ---------------------------------------------------------------- FUOCO
        mix ("valvola", "VALVOLA", C_FUOCO, "Valvole calde: densita', armoniche e aria, da tocco leggero a spinto.", "TUBE BOX");
        mix ("satura", "SATURA", C_FUOCO, "Saturazione analogica a cinque caratteri, con PUNISH per spingere tutto.", "DECAP");
        mix ("multisat", "MULTI SAT", C_FUOCO, "Saturazione su tre bande separate: bassi pieni, medi grintosi, alti morbidi.", "MB SAT");
        mix ("fuzz", "FUZZ", C_FUOCO, "Fuzz a transistor: squadrato, sporco, enorme.", "FUZZ FACE");
        mix ("piega", "PIEGA", C_FUOCO, "Ripiega l'onda su se stessa: armoniche metalliche e digitali.", "WAVEFOLDER");
        mix ("radio", "RADIO", C_FUOCO, "Radiolina, megafono, telefono: banda stretta e distorta.", "RADIO");
        mix ("clip", "CLIP", C_FUOCO, "Clipper a nove curve: taglia i picchi e da' volume e grinta.", "CLASSIC CLIP");
        own ("bit", "BIT", C_FUOCO, "Riduce bit e campionamento: dal 12 bit dei vecchi sampler al digitale distrutto.",
             { S ("BIT", 1, 16, 8, F_NUM), S ("CAMPIONAMENTO", 500, 48000, 11025, F_HZ), S ("JITTER", 0, 1, 0, F_PCT), S ("DRIVE", 0, 1, 0, F_PCT), S ("MORBIDO", 0, 1, 0, F_BOOL) }, mk<Bits>());
        own ("vinile", "VINILE", C_FUOCO, "Il disco: crackle, fruscio, oscillazione dei giri e banda che invecchia.",
             { S ("CRACKLE", 0, 1, 0.4f, F_PCT), S ("FRUSCIO", 0, 1, 0.3f, F_PCT), S ("WOW", 0, 1, 0.3f, F_PCT), S ("ETA'", 0, 1, 0.4f, F_PCT), S ("GIRI", 0, 2, 0, F_ITEMS, { "33", "45", "78" }) }, mk<Vinyl>());
        mix ("nastro", "NASTRO", C_FUOCO, "Registratore a bobine: compressione morbida, bassi pieni, alti arrotondati.", "TAPE MACHINE");
        // ---------------------------------------------------------------- MOTO
        mix ("coro", "CORO", C_MOTO, "Chorus analogico: il suono si sdoppia e ondeggia.", "CHORUS CE-1");
        mix ("dimensione", "DIMENSIONE", C_MOTO, "Allarga e da' profondita' senza che si senta l'ondeggiare.", "DIMENSION D");
        mix ("flanger", "FLANGER", C_MOTO, "Il jet che passa: pettine che sale e scende.", "FLANGER");
        mix ("phaser", "PHASER", C_MOTO, "Fasi che girano: movimento liquido e psichedelico.", "PHASER 90");
        own ("anello", "ANELLO", C_MOTO, "Modulatore ad anello e frequency shifter: metallo, robot, campane disarmoniche.",
             { S ("MODO", 0, 2, 0, F_ITEMS, { "RING", "SHIFT SU", "SHIFT GIU'" }), S ("FREQ", 0.5f, 4000, 120, F_HZ), S ("STEREO", 0, 1, 0, F_PCT), S ("LFO", 0, 2, 0, F_NUM), S ("VELOCITA' LFO", 0.05f, 8, 0.5f, F_HZ) }, mk<RingShift>());
        // ---------------------------------------------------------------- FILTRI
        own ("filtro", "FILTRO VIVO", C_FILTRI, "Filtro che si muove da solo: LFO a tempo, inviluppo, risonanza e drive.",
             { S ("TIPO", 0, 3, 0, F_ITEMS, { "PASSA-BASSO", "PASSA-BANDA", "PASSA-ALTO", "NOTCH" }), S ("FREQ", 30, 18000, 1200, F_HZ), S ("RISONANZA", 0, 1, 0.3f, F_PCT),
               S ("LFO", 0, 7, 0, F_ITEMS, { "OFF", "4 BAT", "2 BAT", "1 BAT", "1/2", "1/4", "1/8", "1/16" }), S ("LFO OTTAVE", 0, 1, 0.4f, F_PCT), S ("FORMA", 0, 4, 0, F_ITEMS, { "SENO", "TRIANGOLO", "DENTE", "QUADRA", "CASUALE" }),
               S ("INVILUPPO", -1, 1, 0, F_BIP), S ("DRIVE", 0, 1, 0, F_PCT), S ("STEREO", 0, 180, 0, F_NUM), S ("24 dB", 0, 1, 0, F_BOOL) }, mk<LiveFilter>());
        own ("risuona", "RISUONATORE", C_FILTRI, "Corde invisibili accordate su una nota o un accordo: qualsiasi suono canta nella tua tonalita'.",
             { S ("NOTA", 0, 11, 9, F_ITEMS, Resonator::notes()), S ("ACCORDO", 0, 7, 2, F_ITEMS, Resonator::chords()), S ("CODA", 0, 1, 0.4f, F_PCT), S ("TONO", 500, 16000, 6000, F_HZ),
               S ("OTTAVA", 0, 2, 1, F_ITEMS, { "-1", "0", "+1" }) }, mk<Resonator>(), true, 0.4f);
        // ---------------------------------------------------------------- FORMA
        mix ("iper", "IPER", C_FORMA, "Compressione su tre bande verso l'alto e verso il basso: tutto davanti, ogni dettaglio in faccia.", "OTT", 0.5f, { 7 });
        mix ("distruggi", "SCHIACCIA", C_FORMA, "Compressore che va da invisibile a distruttivo: colore e distorsione regolabili.", "DISTRESS", -1, { 7 });
        mix ("colpo", "COLPO", C_FORMA, "Attacco e coda dei colpi: piu' punch o piu' corpo, senza soglia.", "TRANSIENT");
        mix ("largo", "LARGO", C_FORMA, "Allarga lo stereo, con i bassi che restano al centro.", "WIDER");
        return m;
    }();
    return v;
}
int findMod (const juce::String& id) { const auto& m = mods(); for (int i = 0; i < (int) m.size(); ++i) if (m[(size_t) i].id == id) return i; return -1; }
int paramIndex (int type, const juce::String& label)
{
    const auto& s = mod (type).spec;
    for (int i = 0; i < (int) s.size(); ++i) if (s[(size_t) i].label != nullptr && juce::String::fromUTF8 (s[(size_t) i].label) == label) return i;
    return -1;
}
juce::String paramText (int t, int i, float v)
{
    const auto& d = mod (t); if (i < 0 || i >= (int) d.spec.size()) return {};
    const auto& s = d.spec[(size_t) i];
    if (d.custom) { auto x = d.custom (i, v); if (x.isNotEmpty()) return x; }
    const float r = specReal (s, v);
    switch (s.fmt)
    {
        case F_DB: return (r > 0 ? "+" : "") + juce::String (r, 1) + " dB";
        case F_PCT: return juce::String (juce::roundToInt (r * 100)) + "%";
        case F_BOOL: return r > 0.5f ? "ON" : "OFF";
        case F_ITEMS: return s.items[juce::jlimit (0, s.items.size() - 1, (int) r)];
        case F_HZ: return r >= 1000 ? juce::String (r / 1000, r >= 10000 ? 1 : 2) + " kHz" : juce::String (r, r < 10 ? 2 : 0) + " Hz";
        case F_MS: return r >= 1000 ? juce::String (r / 1000, 2) + " s" : juce::String (juce::roundToInt (r)) + " ms";
        case F_BIP: return (r > 0 ? "+" : "") + juce::String (juce::roundToInt (r * 100));
        default: return std::abs (r) >= 10 || s.hi - s.lo > 20 ? juce::String (juce::roundToInt (r)) : juce::String (r, 2);
    }
}
std::unique_ptr<Fx> makeFx (int type)
{
    const auto& d = mod (type); if (! d.make) return nullptr;
    auto f = d.make(); f->spec = &d.spec; return f;
}
}
