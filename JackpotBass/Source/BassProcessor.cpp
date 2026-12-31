#include "MoodSongs.h"
#include "BassProcessor.h"
#include "BassEditor.h"

namespace bss
{
juce::File presetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Bass Preset");
    d.createDirectory(); return d;
}
static const char* kGenIds[] = { "key", "scale", "genre", "mood", "mode", "fig", "rit", "rot", "bars", "perBar", "color", "octave", "density", "dyn", "human", "swing", "rest", "len", "glide", "approach", "ghost", "borrow", "vary", "half", "rel", "relAmt" };

// preset: gruppo | nome. Lo stile imposta figura, ritmo, glide e lunghezza; il resto lo dice il preset
// i pezzi per mood (MoodSongs.h): stesso nome e stesso giro in Guitar, Bass e Piano
static void addSongs (std::vector<BPreset>& v)
{
    for (int si = 0; si < kSongs(); ++si)
    {
        const auto& s = songOf (si);
        auto p = songBase (s); const auto t = songTok (s.b); auto add = [&p] (const char* k, float x) { p.push_back ({ k, x }); };
        const int mode = t[0][0] == '8' ? B808 : t[0][0] == 'B' ? BASSO : SYNTH; add ("mode", (float) mode); add ("style", (float) (t[1].startsWithChar ('r') ? bstyleOfLine (mode, t[1].substring (1).getIntValue()) : t[1].getIntValue())); add ("dyn", 0.65f); add ("rest", 0.2f);
        if (mode == B808) { add ("decay", 0.75f); add ("drive", s.mood == TESO || s.mood == ENERGICO ? 0.55f : 0.35f); } else if (mode == BASSO) { add ("ghost", 0.15f); add ("tone", s.swing > 0.2f ? 0.35f : 0.5f); } else add ("tone", s.mood == SOGNANTE || s.mood == NOTTURNO ? 0.3f : 0.45f);
        v.push_back ({ s.name, s.note, p, {}, s.giro });
    }
}

const std::vector<BPreset>& presets()
{
    using V = std::vector<std::pair<const char*, float>>;
    static const std::vector<BPreset> P = [] { std::vector<BPreset> v {
        { "INIT | 808 base", "808 lungo sul giro i - VI - III - VII in La minore.", V {}, { 0, 5, 2, 6 } },
        { "808 | Trap lungo", "Una nota per accordo che tiene, qualche colpo in levare. Il classico.", V { { "mode", B808 }, { "style", 0 }, { "genre", TRAP }, { "key", 9 }, { "decay", 0.75f }, { "drive", 0.35f } }, { 0, 5, 2, 6 } },
        { "808 | Trap roll", "Colpi e ottave con glide, roll in terzine a fine frase.", V { { "mode", B808 }, { "style", 1 }, { "genre", TRAP }, { "key", 1 }, { "density", 0.6f }, { "bars", 3 }, { "drive", 0.45f } }, { 0, 5, 6, 4 } },
        { "808 | Drill slide", "808 che scivola su ottave e quinte, ritmo drill.", V { { "mode", B808 }, { "style", 2 }, { "genre", DRILL }, { "key", 6 }, { "scale", ARMONICA }, { "glide", 0.75f }, { "drive", 0.5f }, { "punch", 0.6f } }, { 0, 5, 4, 0 } },
        { "808 | Ottave", "Fondamentale e ottava sul 3+3+2.", V { { "mode", B808 }, { "style", 3 }, { "genre", TRAP }, { "key", 4 } }, { 0, 3, 5, 6 } },
        { "808 | Emo", "Minime lunghe, fondamentale e quinta, malinconico.", V { { "mode", B808 }, { "style", 4 }, { "genre", EMO }, { "key", 4 }, { "mood", MALINCONICO }, { "decay", 0.85f } }, { 5, 6, 0, 0 } },
        { "808 | Salto di quinta", "Scivola sulla quinta e torna, poi sotto di ottava.", V { { "mode", B808 }, { "style", 5 }, { "genre", DRILL }, { "key", 2 }, { "glide", 0.6f } }, { 0, 5, 0, 6 } },
        { "808 | Reggaeton", "808 corto sul dembow.", V { { "mode", B808 }, { "style", 6 }, { "genre", REGGAETON }, { "key", 9 }, { "decay", 0.35f } }, { 0, 5, 2, 6 } },
        { "BASSO | Pop ottavi", "Ottavi sulla fondamentale con passaggi verso l'accordo dopo.", V { { "mode", BASSO }, { "style", 0 }, { "genre", POP }, { "key", 7 }, { "scale", MAGGIORE }, { "approach", 0.5f }, { "ghost", 0.1f } }, { 0, 4, 5, 3 } },
        { "BASSO | Rock", "Fondamentale e ottava in ottavi, spinto.", V { { "mode", BASSO }, { "style", 1 }, { "genre", ROCK }, { "key", 4 }, { "drive", 0.5f }, { "ghost", 0.05f } }, { 0, 6, 3, 0 } },
        { "BASSO | Folk", "Fondamentale e quinta sui tempi.", V { { "mode", BASSO }, { "style", 2 }, { "genre", FOLK }, { "key", 2 }, { "scale", MAGGIORE }, { "ghost", 0.0f } }, { 0, 3, 0, 4 } },
        { "BASSO | R&B", "Linea sincopata con terze e passaggi, qualche ghost.", V { { "mode", BASSO }, { "style", 3 }, { "genre", RNB }, { "key", 5 }, { "scale", MAGGIORE }, { "color", 2 }, { "approach", 0.6f }, { "ghost", 0.3f }, { "swing", 0.2f } }, { 1, 4, 0, 0 } },
        { "BASSO | Walking", "Semiminime che camminano sugli accordi e arrivano per grado.", V { { "mode", BASSO }, { "style", 4 }, { "genre", BOOMBAP }, { "key", 10 }, { "scale", MAGGIORE }, { "approach", 0.8f }, { "swing", 0.35f }, { "ghost", 0.1f } }, { 1, 4, 0, 5 } },
        { "BASSO | Funk", "Sedicesimi con ottave, settime e ghost note.", V { { "mode", BASSO }, { "style", 5 }, { "genre", FUNK }, { "key", 4 }, { "scale", MISOLIDIA }, { "ghost", 0.6f }, { "tone", 0.7f } }, { 0, 3, 0, 3 } },
        { "BASSO | Afro", "Basso sincopato sulle terze, afrobeats.", V { { "mode", BASSO }, { "style", 7 }, { "genre", AFRO }, { "key", 0 }, { "scale", MAGGIORE }, { "swing", 0.15f } }, { 0, 3, 5, 4 } },
        { "SYNTH | Synthwave", "Ottavi che pompano, filtro mezzo aperto.", V { { "mode", SYNTH }, { "style", 0 }, { "genre", POP }, { "key", 9 }, { "tone", 0.45f }, { "punch", 0.3f } }, { 0, 5, 2, 6 } },
        { "SYNTH | Acid", "Sedicesimi con accenti e slide, risonanza alta.", V { { "mode", SYNTH }, { "style", 1 }, { "genre", FUNK }, { "key", 9 }, { "tone", 0.35f }, { "punch", 0.85f }, { "decay", 0.3f }, { "drive", 0.5f } }, { 0, 0, 5, 6 } },
        { "SYNTH | Reese", "Note lunghe, scure, per drill e dark.", V { { "mode", SYNTH }, { "style", 2 }, { "genre", DRILL }, { "key", 1 }, { "tone", 0.3f }, { "punch", 0.2f }, { "decay", 0.9f } }, { 0, 5, 4, 0 } },
        { "SYNTH | House ottave", "Ottave in levare, corte.", V { { "mode", SYNTH }, { "style", 3 }, { "genre", AFRO }, { "key", 5 }, { "tone", 0.5f }, { "punch", 0.45f } }, { 0, 5, 3, 4 } },
        { "SYNTH | Disco", "Quinta e ottava in ottavi.", V { { "mode", SYNTH }, { "style", 4 }, { "genre", FUNK }, { "key", 2 }, { "scale", DORICA }, { "tone", 0.55f } }, { 0, 3, 0, 3 } },
        { "SYNTH | Trap synth", "Ottave con glide al posto dell'808.", V { { "mode", SYNTH }, { "style", 5 }, { "genre", TRAP }, { "key", 7 }, { "tone", 0.25f }, { "decay", 0.8f } }, { 0, 5, 2, 6 } },
        { "BASSO | Pop cantato", "Una linea che canta: fondamentale sull'uno, poi gradi e terze, e porta sempre all'accordo dopo.", V { { "mode", BASSO }, { "style", 8 }, { "genre", POP }, { "key", 7 }, { "scale", MAGGIORE }, { "bars", 3 }, { "ghost", 0.1f } }, { 0, 4, 5, 3 } },
        { "BASSO | Hip hop", "Spezzata: ottave che saltano, settima, note morte e pause.", V { { "mode", BASSO }, { "style", 9 }, { "genre", BOOMBAP }, { "key", 2 }, { "scale", MINORE }, { "bars", 3 }, { "swing", 0.2f }, { "ghost", 0.35f } }, { 0, 3, 5, 4 } },
        { "BASSO | Boom bap", "Sincopata e asciutta sotto la cassa, con dead notes.", V { { "mode", BASSO }, { "style", 11 }, { "genre", BOOMBAP }, { "key", 9 }, { "scale", DORICA }, { "bars", 3 }, { "swing", 0.3f }, { "ghost", 0.4f }, { "tone", 0.4f } }, { 0, 3, 0, 4 } },
        { "BASSO | Lo-fi pigro", "Poche note lunghe e morbide, dietro il battito, che scivolano tra gli accordi.", V { { "mode", BASSO }, { "style", 10 }, { "genre", LOFI }, { "key", 5 }, { "scale", MAGGIORE }, { "bars", 3 }, { "swing", 0.3f }, { "color", 2 }, { "tone", 0.3f } }, { 1, 4, 0, 5 } },
        { "BASSO | R&B movimento", "Lento, sincopato, con passaggi e rivolti.", V { { "mode", BASSO }, { "style", 12 }, { "genre", RNB }, { "key", 3 }, { "scale", MAGGIORE }, { "bars", 3 }, { "color", 2 }, { "swing", 0.2f }, { "ghost", 0.25f } }, { 3, 2, 1, 0 } },
        { "BASSO | Gospel", "Corse verso l'accordo dopo, sedicesimi a fine battuta.", V { { "mode", BASSO }, { "style", 13 }, { "genre", GOSPEL }, { "key", 10 }, { "scale", MAGGIORE }, { "bars", 3 }, { "color", 2 } }, { 3, 4, 2, 5 } },
        { "808 | Cantato", "808 che fa una melodia sotto il beat, con glide sui salti.", V { { "mode", B808 }, { "style", 8 }, { "genre", TRAP }, { "key", 1 }, { "bars", 3 }, { "glide", 0.55f }, { "drive", 0.4f } }, { 0, 5, 2, 6 } },
        { "808 | Spezzato", "Ottave, quinta e settima a colpi corti, pause e ripartenze.", V { { "mode", B808 }, { "style", 9 }, { "genre", PHONK }, { "key", 6 }, { "bars", 3 }, { "drive", 0.5f } }, { 0, 0, 5, 4 } },
        { "SYNTH | Cantato", "Synth bass melodico con glide, per pop e r&b moderno.", V { { "mode", SYNTH }, { "style", 8 }, { "genre", POP }, { "key", 9 }, { "bars", 3 }, { "tone", 0.4f } }, { 0, 5, 2, 6 } },
        { "SCRITTE | Trap risposta", "808 lunga, richiamo sul tre, scivolata d'ottava nella risposta.", V { { "mode", B808 }, { "style", 11 }, { "genre", TRAP }, { "key", 1 }, { "bars", 3 }, { "human", 0.4f }, { "drive", 0.4f }, { "decay", 0.75f } }, { 0, 5, 2, 6 } },
        { "SCRITTE | Drill scivolo", "808 che sale di ottava scivolando e torna.", V { { "mode", B808 }, { "style", 13 }, { "genre", DRILL }, { "key", 6 }, { "scale", ARMONICA }, { "bars", 3 }, { "drive", 0.5f }, { "punch", 0.6f } }, { 0, 5, 4, 0 } },
        { "SCRITTE | R&B cantata", "Quinta, ottava, settima: una melodia sotto gli accordi.", V { { "mode", BASSO }, { "style", 15 }, { "genre", RNB }, { "key", 3 }, { "scale", MAGGIORE }, { "bars", 3 }, { "color", 2 }, { "swing", 0.2f }, { "human", 0.45f } }, { 3, 2, 1, 0 } },
        { "SCRITTE | Motown", "Sale e scende l'accordo cantando.", V { { "mode", BASSO }, { "style", 18 }, { "genre", POP }, { "key", 0 }, { "scale", MAGGIORE }, { "bars", 3 }, { "human", 0.45f }, { "ghost", 0.2f } }, { 0, 5, 3, 4 } },
        { "SCRITTE | House", "Corta, con l'ottava in levare.", V { { "mode", SYNTH }, { "style", 10 }, { "genre", HOUSE }, { "key", 9 }, { "bars", 3 }, { "tone", 0.5f } }, { 0, 3, 6, 2 } },
    }; addSongs (v); return v; }();
    return P;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto ch = [&] (const char* id, const char* nm, StringArray items, int def) { p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, nm, items, def)); };
    auto fl = [&] (const char* id, const char* nm, float def, float lo = 0, float hi = 1) { p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm, NormalisableRange<float> (lo, hi), def)); };
    auto bo = [&] (const char* id, const char* nm, bool def) { p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, nm, def)); };
    StringArray keys; for (int i = 0; i < 12; ++i) keys.add (noteName (i));
    StringArray sc; for (int i = 0; i < kScales; ++i) sc.add (scaleName (i));
    StringArray gn; for (int i = 0; i < kGenres; ++i) gn.add (genreName (i));
    StringArray mo; for (int i = 0; i < kMoods; ++i) mo.add (moodName (i));
    StringArray md; for (int i = 0; i < kBModes; ++i) md.add (bmodeName (i));
    StringArray fg; for (int i = 0; i < kBFigs; ++i) fg.add (bfigOf (i).name);
    StringArray rt; for (int i = 0; i < kBRits; ++i) rt.add (britOf (i).name);
    ch ("key", "Tonalita'", keys, 9); ch ("scale", "Scala", sc, MINORE); ch ("genre", "Genere", gn, TRAP); ch ("mood", "Mood", mo, 0); ch ("mode", "Modo", md, B808);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "style", 1 }, "Stile", 0, 63, 0));
    ch ("fig", "Figura", fg, 0); ch ("rit", "Ritmo", rt, 0);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "rot", 1 }, "Partenza", 0, 7, 0));
    ch ("rel", "Ascolto: relazione", { "AUTO", "INCASTRO", "RISPONDE", "SOSTIENE" }, 0); fl ("relAmt", "Ascolto: quanto", 0.7f); ch ("bars", "Battute", { "1", "2", "4", "8", "16" }, 2); ch ("perBar", "Accordi per battuta", { "1", "2", "1/2" }, 0);
    ch ("color", "Colore", { "AUTO", "TRIADI", "SETTIME", "NONE", "SUS / ADD9" }, 0);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Ottava", -1, 1, 0));
    fl ("density", "Densita'", 0.5f); fl ("dyn", "Dinamica", 0.6f); fl ("human", "Umano", 0.3f); fl ("swing", "Swing", 0.0f); fl ("rest", "Pause", 0.2f);
    fl ("len", "Lunghezza", 0.95f); fl ("glide", "Glide", 0.2f); fl ("approach", "Passaggi", 0.3f); fl ("ghost", "Ghost", 0.2f); fl ("borrow", "Interscambio", 0.0f); fl ("vary", "Variazione", 0.45f);
    fl ("tone", "Tono", 0.5f); fl ("drive", "Drive", 0.3f); fl ("decay", "Decay", 0.6f); fl ("punch", "Punch", 0.5f); fl ("vol", "Volume", 0.0f, -36.0f, 6.0f);
    bo ("half", "Half time", false);
    bo ("listen", "Suono acceso", true); bo ("live", "Giro in play", true); bo ("midiOut", "MIDI out", true); bo ("play", "Prova", false);
    return { p.begin(), p.end() };
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "PARAMS", layout())
{
    for (auto* id : kGenIds) apvts.addParameterListener (id, this);
    apvts.state.setProperty ("prog", "0,5,2,6", nullptr); apvts.state.setProperty ("seed", 1, nullptr); apvts.state.setProperty ("figSeq", "R 8 5 R", nullptr);
    apvts.state.addListener (this);
    regenerate();
}
Processor::~Processor() { cancelPendingUpdate(); apvts.state.removeListener (this); for (auto* id : kGenIds) apvts.removeParameterListener (id, this); }

std::vector<int> Processor::prog() const
{
    std::vector<int> r; for (auto& t : juce::StringArray::fromTokens (apvts.state.getProperty ("prog", "0,5,2,6").toString(), ",", "")) if (t.trim().isNotEmpty()) r.push_back (juce::jlimit (0, 1299, t.getIntValue()));
    if (r.empty()) r = { 0, 5, 2, 6 };
    if (r.size() > 8) r.resize (8);
    return r;
}
void Processor::setProg (const std::vector<int>& p) { juce::StringArray s; for (int x : p) s.add (juce::String (x)); apvts.state.setProperty ("prog", s.joinIntoString (","), &undo); if (hasTimeline()) apvts.state.setProperty ("tl", "", &undo); }
std::array<juce::uint16, 5> Processor::grid() const
{
    std::array<juce::uint16, 5> g { 0x0010, 0x0400, 0, 0x8081, 0 };
    const auto t = juce::StringArray::fromTokens (apvts.state.getProperty ("grid").toString(), ",", "");
    if (t.size() == 5) for (int i = 0; i < 5; ++i) g[(size_t) i] = (juce::uint16) t[i].getHexValue32();
    return g;
}
void Processor::setGrid (const std::array<juce::uint16, 5>& g) { juce::StringArray t; for (auto x : g) t.add (juce::String::toHexString ((int) x)); apvts.state.setProperty ("grid", t.joinIntoString (","), &undo); }

void Processor::applyStyle (int style)
{
    const auto& L = bstyles (vi ("mode")); const auto& s = L[(size_t) juce::jlimit (0, (int) L.size() - 1, style)];
    setV ("style", (float) style); setV ("fig", (float) s.fig); setV ("rit", (float) s.rit); setV ("glide", s.glide); setV ("len", s.len); setV ("rot", 0);
    if (vi ("mode") == BASSO) setV ("ghost", s.rit == 10 ? 0.6f : s.rit == 12 ? 0.3f : 0.1f);
}
// SEGUI GUITAR: il giro arriva dal file che Guitar aggiorna; la linea (stile, figura, ritmo) resta quella di Bass
void Processor::setFollow (bool on)
{
    apvts.state.setProperty ("follow", on, nullptr); lastLinkStamp = 0;
    if (on) { pullGuitar(); startTimer (700); } else stopTimer();
}
bool Processor::pullGuitar()
{
    jplink::Giro g; if (! jplink::read (g)) { linkStatus = "Nessun giro da Guitar: apri Guitar e cambia o genera un giro"; return false; }
    linkStatus = "Da Guitar: " + g.chords;
    if (g.stamp == lastLinkStamp) return false;
    lastLinkStamp = g.stamp;
    if (g.sig() == lastLinkSig) return false;
    lastLinkSig = g.sig();
    undo.beginNewTransaction();
    const bool pz = g.piece.isNotEmpty() && g.piece != linkPiece && loadPiece (g.piece); linkPiece = g.piece; const bool nuovo = ! pz && vi ("genre") != g.genre;
    setV ("key", (float) g.key); setV ("scale", (float) g.scale); setV ("genre", (float) g.genre); setV ("mood", (float) g.mood);
    if (nuovo) vestiGenere(); setV ("bars", (float) g.bars); setV ("perBar", (float) g.perBar); setV ("color", (float) g.color); setV ("half", (float) g.half);
    apvts.state.setProperty ("prog", g.prog, &undo); apvts.state.setProperty ("slotOv", g.slotOv, &undo); apvts.state.setProperty ("slotOff", g.slotOff, &undo); apvts.state.setProperty ("tl", g.tl, &undo);
    if (! pz) curPreset = -1;
    return true;
}
void Processor::timerCallback() { if (following()) pullGuitar(); }
void Processor::generaGiro()
{
    undo.beginNewTransaction(); Duo<Processor>::Keep hold (*this, duo.holdsGiro());
    const auto s = juce::Random::getSystemRandom().nextInt (0x7ffffff) | 1;
    const auto np = newProgression (vi ("genre"), vi ("mood"), vi ("scale"), barsOf (vi ("bars")), (juce::uint32) s);
    setProg (np.prog); setSeed ((juce::uint32) s); curPreset = -1; canz.azzera (false);
    apvts.state.setProperty ("slotOv", "", &undo); apvts.state.setProperty ("slotOff", "", &undo);
    setV ("perBar", np.perBar == 2 ? 1.0f : np.perBar == 0 ? 2.0f : 0.0f);
    { const auto hr = harmonicRhythm (np.prog, np.perBar, vi ("genre"), vi ("key"), vi ("scale"), (juce::uint32) s); if (! hr.empty() && cellsLen (hr) <= clipLen() + 1e-6) setGiro (hr); }
    juce::Random R ((juce::int64) s); vesti (R);
}
// quale basso si aspetta il genere, e con che suono
struct BDress { int mode; float decay, drive, tone, punch, swing; };
static const BDress& dressOf (int g)
{
    static const BDress D[kGenres] = { { B808, 0.75f, 0.35f, 0.5f, 0.5f, 0 }, { B808, 0.7f, 0.5f, 0.5f, 0.6f, 0 }, { B808, 0.85f, 0.25f, 0.45f, 0.4f, 0 }, { BASSO, 0.6f, 0.2f, 0.4f, 0.4f, 0.15f }, { BASSO, 0.6f, 0.25f, 0.5f, 0.5f, 0 },
        { B808, 0.35f, 0.35f, 0.5f, 0.6f, 0 }, { BASSO, 0.5f, 0.2f, 0.5f, 0.5f, 0.1f }, { BASSO, 0.6f, 0.3f, 0.35f, 0.5f, 0.28f }, { BASSO, 0.7f, 0.2f, 0.28f, 0.35f, 0.28f }, { BASSO, 0.6f, 0.5f, 0.6f, 0.6f, 0 }, { BASSO, 0.45f, 0.3f, 0.7f, 0.7f, 0.1f },
        { BASSO, 0.7f, 0.1f, 0.4f, 0.4f, 0 }, { BASSO, 0.55f, 0.2f, 0.45f, 0.5f, 0 }, { SYNTH, 0.35f, 0.3f, 0.45f, 0.5f, 0.05f }, { BASSO, 0.6f, 0.2f, 0.35f, 0.45f, 0.22f }, { B808, 0.7f, 0.25f, 0.5f, 0.4f, 0 }, { SYNTH, 0.4f, 0.4f, 0.35f, 0.8f, 0.12f },
        { B808, 0.6f, 0.7f, 0.6f, 0.7f, 0 }, { SYNTH, 0.4f, 0.35f, 0.4f, 0.55f, 0.2f }, { BASSO, 0.6f, 0.25f, 0.45f, 0.5f, 0.1f }, { SYNTH, 0.95f, 0.25f, 0.28f, 0.2f, 0 }, { SYNTH, 0.45f, 0.6f, 0.65f, 0.6f, 0 }, { BASSO, 0.8f, 0.45f, 0.35f, 0.4f, 0 },
        { BASSO, 0.6f, 0.2f, 0.55f, 0.5f, 0 }, { B808, 0.6f, 0.75f, 0.6f, 0.7f, 0 }, { SYNTH, 0.6f, 0.4f, 0.4f, 0.6f, 0 } };
    return D[juce::jlimit (0, kGenres - 1, g)];
}
void Processor::vestiGenere()
{ apvts.state.setProperty ("pezzo", "", &undo);   // cambia il genere (dal menu, o dal plugin che si ascolta): il basso si veste di conseguenza, il giro resta
    const int sp = spazio(); const auto& d = dressOf (vi ("genre")); setV ("mode", (float) d.mode); setV ("decay", d.decay); setV ("drive", d.drive); setV ("tone", d.tone); setV ("punch", d.punch); setV ("swing", d.swing);
    juce::Random R ((juce::int64) seed() * 7919 + vi ("genre")); if (sp > 0) setSpazio (sp); else vesti (R);
}
int Processor::spazio() const { const int k = vi ("fig") - kBFigs0; return k < kBRade || k >= kBScure ? 0 : k < kBRade + 5 ? 1 : 2; }
void Processor::setSpazio (int sp)
{
    if (sp <= 0) { juce::Random R ((juce::int64) seed() * 31 + juce::Random::getSystemRandom().nextInt (1000)); if (spazio() > 0) applyStyle (0); vesti (R); return; }
    const int lo = sp == 1 ? kBRade : kBRade + 5, n = sp == 1 ? 5 : kBScure - lo, now = vi ("fig") - kBFigs0; const int k = now >= lo && now < lo + n ? lo + (now - lo + 1 + juce::Random::getSystemRandom().nextInt (n - 1)) % n : lo + juce::Random::getSystemRandom().nextInt (n);
    applyStyle (bstyleOfLine (vi ("mode"), k)); if (sp == 2 && vi ("mode") == BASSO) setV ("ghost", 0.25f);
}
void Processor::vesti (juce::Random& R)
{
    if (const int sp = spazio(); sp > 0) { setSpazio (sp); return; }   // rada o ricamata resta tale anche col giro nuovo
    // stile adatto al genere per il modo scelto; a volte una combinazione nuova di figura e ritmo
    static const std::vector<int> G[kGenres][kBModes] = {
        /* TRAP */ { { 0, 1, 5, 8 }, { 0, 9 }, { 5, 2, 8 } }, /* DRILL */ { { 2, 5, 9 }, { 0, 9 }, { 5, 2 } }, /* EMO */ { { 4, 0, 8 }, { 0, 2, 8 }, { 2, 8 } },
        /* R&B */ { { 4, 0, 8 }, { 3, 4, 12, 8 }, { 2, 3, 8 } }, /* POP */ { { 0, 3, 8 }, { 8, 8, 0, 2 }, { 0, 4, 8 } }, /* REGGAETON */ { { 6 }, { 6 }, { 6 } },
        /* AFRO */ { { 7 }, { 7 }, { 3 } }, /* BOOM BAP */ { { 10, 0, 9 }, { 11, 9, 4, 3 }, { 2, 9 } }, /* LO-FI */ { { 10, 4, 8 }, { 10, 10, 3, 4 }, { 9, 2 } },
        /* ROCK */ { { 3 }, { 1, 0 }, { 0 } }, /* FUNK */ { { 3 }, { 5 }, { 4, 1 } }, /* FOLK */ { { 0 }, { 2, 8 }, { 0 } }, /* LATIN */ { { 6 }, { 6, 2 }, { 4 } },
        /* HOUSE */ { { 3 }, { 0, 5 }, { 3, 4, 6 } }, /* NEO SOUL */ { { 4, 0, 8 }, { 12, 3, 4 }, { 2, 8 } }, /* PLUGG */ { { 0, 4, 8 }, { 3, 8 }, { 5, 2, 8 } },
        /* AMAPIANO */ { { 5, 0 }, { 7, 3 }, { 2, 6 } }, /* PHONK */ { { 1, 3, 9 }, { 0, 9 }, { 5, 1 } }, /* UK GARAGE */ { { 3, 2 }, { 5, 3 }, { 3, 2 } },
        /* GOSPEL */ { { 4, 8 }, { 13, 3, 4 }, { 2, 8 } }, /* CINEMATICO */ { { 0, 4, 8 }, { 2, 8 }, { 2, 0, 8 } },
        /* HYPERPOP */ { { 1, 3 }, { 0, 1 }, { 0, 5, 6 } }, /* SHOEGAZE */ { { 4 }, { 0, 8 }, { 2, 8 } }, /* MIDWEST EMO */ { { 8, 4 }, { 8, 12 }, { 8 } },
        /* RAGE */ { { 1, 9, 3 }, { 0, 9 }, { 5, 1 } }, /* SPERIMENTALE */ { { 9, 5 }, { 9, 11 }, { 1, 9 } } };
    const auto& L = G[juce::jlimit (0, kGenres - 1, vi ("genre"))][juce::jlimit (0, kBModes - 1, vi ("mode"))];
    applyStyle (L[(size_t) R.nextInt ((int) L.size())]);
    // piu' spesso una linea scritta, quella del genere (indici negli stili)
    static const std::vector<int> W[kGenres][kBModes] = { { { 11, 12 }, { 14 }, { 12 } }, { { 13 }, { 14 }, { 12 } }, { { 12 }, { 19 }, { 11 } }, { { 12 }, { 15, 16 }, { 11 } }, { { 12 }, { 19, 18 }, { 11 } }, { { 6 }, { 21 }, { 10 } }, { { 7 }, { 22 }, { 10 } }, { { 10, 11 }, { 14 }, { 11 } }, { { 12 }, { 23, 16 }, { 9 } }, { { 12 }, { 19, 1 }, { 0 } }, { { 3 }, { 17 }, { 10 } }, { { 12 }, { 19, 2 }, { 11 } }, { { 7 }, { 22, 21 }, { 10 } }, { { 3 }, { 17 }, { 10 } }, { { 12 }, { 16, 15 }, { 11 } }, { { 11 }, { 19 }, { 12 } }, { { 12 }, { 22, 16 }, { 10 } }, { { 11 }, { 14 }, { 12 } }, { { 13 }, { 17 }, { 10 } }, { { 12 }, { 20, 18 }, { 11 } }, { { 4 }, { 23 }, { 2 } }, { { 11 }, { 19 }, { 12 } }, { { 4 }, { 19 }, { 2 } }, { { 12 }, { 18, 19 }, { 11 } }, { { 11, 13 }, { 14 }, { 12 } }, { { 13 }, { 16 }, { 11 } } };
    bool wrote = false; if (R.nextFloat() < 0.55f) { const auto& w = W[juce::jlimit (0, kGenres - 1, vi ("genre"))][juce::jlimit (0, kBModes - 1, vi ("mode"))]; applyStyle (w[(size_t) R.nextInt ((int) w.size())]); wrote = true; }
    if (! wrote && R.nextFloat() < 0.2f) { setV ("fig", (float) R.nextInt (kBLibera)); setV ("rit", (float) R.nextInt (kBRits)); }
    // ritmi tipici dei generi nuovi (basso in levare della house, log drum dell'amapiano, 2-step del garage)
    { const int g = vi ("genre");
      if (g == HOUSE && R.nextFloat() < 0.6f) setV ("rit", (float) kBRitHouse);
      if (g == AMAPIANO && R.nextFloat() < 0.6f) setV ("rit", (float) kBRitLog);
      if (g == GARAGE && R.nextFloat() < 0.6f) setV ("rit", (float) kBRit2Step); }
    // e le linee scritte nate per quel genere, qualunque sia il suono
    static const std::vector<int> X[kGenres] = { { 19 }, { 18 }, { 22 }, { 26 }, { 27 }, { 15 }, { 26 }, { 25 }, { 26 }, { 14 }, {}, { 27 }, { 15, 28 }, {}, { 26 }, { 19 }, { 17 }, { 18 }, { 16 }, { 25 }, { 24 }, { 21 }, { 22 }, { 23 }, { 20 }, { 23, 26 } };
    const auto& x = X[juce::jlimit (0, kGenres - 1, vi ("genre"))]; if (! x.empty() && R.nextFloat() < 0.45f) applyStyle (bstyleOfLine (vi ("mode"), x[(size_t) R.nextInt ((int) x.size())]));
}
void Processor::aCaso()
{ apvts.state.setProperty ("pezzo", "", &undo);
    auto& R = juce::Random::getSystemRandom(); undo.beginNewTransaction(); Duo<Processor>::Keep hold (*this, duo.holdsGiro());
    auto rr = [&R] (float a, float b) { return a + (b - a) * R.nextFloat(); };
    const int g = R.nextInt (kGenres); setV ("genre", (float) g); setV ("mood", (float) R.nextInt (kMoods));
    setV ("density", rr (0.3f, 0.75f)); setV ("dyn", rr (0.4f, 0.8f)); setV ("human", rr (0.2f, 0.5f));
    const bool swingy = g == RNB || g == LOFI || g == BOOMBAP || g == AFRO || g == FUNK || g == NEOSOUL || g == GOSPEL || g == GARAGE || g == AMAPIANO;
    setV ("swing", swingy ? rr (0.1f, 0.35f) : 0.0f); setV ("rest", rr (0.05f, 0.4f)); setV ("approach", rr (0.1f, 0.6f)); setV ("vary", rr (0.25f, 0.6f));
    setV ("borrow", R.nextFloat() < 0.2f ? rr (0.2f, 0.5f) : 0.0f); setV ("color", 0); setV ("rot", (float) R.nextInt (3));
    if (spazio() > 0) applyStyle (0); generaGiro(); if (R.nextFloat() < 0.22f) setSpazio (1 + R.nextInt (2));
    // dopo lo stile (che imposta glide, lunghezza e ghost) un po' di carattere a caso
    setV ("glide", juce::jlimit (0.0f, 1.0f, v ("glide") + rr (-0.15f, 0.25f))); setV ("ghost", vi ("mode") == BASSO ? rr (0.05f, 0.5f) : 0.0f);
    presetName = "A CASO";
}
void Processor::varia() { if (const int z = canz.sez(); z != SZ_RIT) { undo.beginNewTransaction(); canz.setVar (z, canz.var (z) + 1); return; }   // una sezione: un'altra lettura dello stesso rit
    undo.beginNewTransaction(); setSeed ((juce::uint32) (juce::Random::getSystemRandom().nextInt (0x7ffffff) | 1)); canz.setVar (SZ_RIT, canz.var (SZ_RIT) + 1); }

BSettings Processor::settings() const
{
    BSettings S;
    S.key = vi ("key"); S.scale = vi ("scale"); S.genre = vi ("genre"); S.mood = vi ("mood"); S.mode = vi ("mode");
    S.fig = vi ("fig"); S.rit = vi ("rit"); S.rot = vi ("rot"); S.figSeq = apvts.state.getProperty ("figSeq", "R 8 5 R").toString(); S.grid = grid();
    S.bars = barsOf (vi ("bars")); { static const int pb[3] = { 1, 2, 0 }; S.perBar = pb[juce::jlimit (0, 2, vi ("perBar"))]; }
    S.color = (float) (vi ("color") - 1); S.octave = vi ("octave");
    S.density = v ("density"); S.dyn = v ("dyn"); S.human = v ("human"); S.swing = v ("swing"); S.space = v ("rest"); S.len = v ("len");
    S.glide = v ("glide"); S.approach = v ("approach"); S.ghost = v ("ghost"); S.borrow = v ("borrow"); S.vary = v ("vary");
    S.prog = prog(); S.seed = seed(); S.half = v ("half") > 0.5f;
    auto mapOf = [this] (const char* id) { std::map<int, int> m; for (auto& t : juce::StringArray::fromTokens (apvts.state.getProperty (id).toString(), ",", "")) if (t.contains (":")) m[t.upToFirstOccurrenceOf (":", false, false).getIntValue()] = t.fromFirstOccurrenceOf (":", false, false).getIntValue(); return m; };
    S.slotOv = mapOf ("slotOv"); S.slotOff = mapOf ("slotOff"); if (hasTimeline()) { S.tl = giro(); S.slotOv.clear(); S.slotOff.clear(); }
    S.ref = duo.ref; { const auto pz = apvts.state.getProperty ("pezzo").toString(); S.dritto = pz.isNotEmpty() ? ! pezzoTerzinato (pz) : S.ref != nullptr && terzine (S.ref->n) < 0; } S.rel = vi ("rel"); S.relAmt = v ("relAmt") * (duo.samePiece() ? 0.35f : 1.0f);
    return S;
}
juce::String Processor::settingsKey() const
{
    const auto S = settings(); juce::String k; auto f = [] (float x) { return juce::String (juce::roundToInt (x * 1000.0f)); };
    k << S.key << "|" << S.scale << "|" << S.genre << "|" << S.mood << "|" << S.mode << "|" << S.fig << "|" << S.rit << "|" << S.rot << "|" << S.figSeq << "|" << apvts.state.getProperty ("grid").toString()
      << "|" << S.bars << "|" << S.perBar << "|" << f (S.color) << "|" << S.octave << "|" << f (S.density) << "|" << f (S.dyn) << "|" << f (S.human) << "|" << f (S.swing) << "|" << f (S.space) << "|" << f (S.len)
      << "|" << f (S.glide) << "|" << f (S.approach) << "|" << f (S.ghost) << "|" << f (S.borrow) << "|" << f (S.vary) << "|" << (int) S.seed << "|" << apvts.state.getProperty ("prog").toString() << "|" << (int) S.half
      << "|" << apvts.state.getProperty ("slotOv").toString() << "|" << apvts.state.getProperty ("slotOff").toString() << "|" << apvts.state.getProperty ("tl").toString() << "|" << duo.key(); if (S.dritto) k << "|d";
    return k;
}
static juce::String serialize (const Part& P)
{
    juce::String s;
    for (auto& e : P.ev) s << "n" << e.beat << "," << e.len << "," << e.note << "," << e.vel << "," << e.str << "," << e.fret << "," << ((e.mute ? 1 : 0) | (e.art << 3)) << "," << e.slot << ";";
    return s;
}
static void deserialize (const juce::String& s, Part& P)
{
    P.ev.clear();
    for (auto& t : juce::StringArray::fromTokens (s, ";", ""))
    {
        if (t.isEmpty() || t[0] != 'n') continue;
        const auto v = juce::StringArray::fromTokens (t.substring (1), ",", ""); if (v.size() < 8) continue;
        Ev e; e.beat = v[0].getDoubleValue(); e.len = v[1].getDoubleValue(); e.note = v[2].getIntValue(); e.vel = v[3].getFloatValue(); e.str = v[4].getIntValue(); e.fret = v[5].getIntValue();
        const int fl = v[6].getIntValue(); e.mute = fl & 1; e.art = (fl >> 3) & 3; e.slot = v[7].getIntValue();
        if (e.len > 0 && e.beat >= 0) P.ev.push_back (e);
    }
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
}
void Processor::commitEdit (const Part& p)
{   // le note corrette a mano restano della sezione che si vede
    undo.beginNewTransaction();
    const int z = canz.sez(); const bool rit = z == SZ_RIT;
    apvts.state.setProperty (rit ? juce::String ("editKey") : canz.id ("editKey", z), rit ? settingsKey() : canz.key (z), &undo); apvts.state.setProperty (rit ? juce::String ("edit") : canz.id ("edit", z), serialize (p), &undo);
    auto np2 = std::make_shared<Part> (p); std::atomic_store (&partPtr, std::shared_ptr<const Part> (np2)); if (rit) std::atomic_store (&mainPtr, std::shared_ptr<const Part> (np2));
}
void Processor::clearEdit() { undo.beginNewTransaction(); const int z = canz.sez(); apvts.state.setProperty (z == SZ_RIT ? juce::String ("edit") : canz.id ("edit", z), "", &undo); }
juce::String Processor::testo (const Part& p) const { return serialize (p); }
void Processor::leggi (const juce::String& t, Part& p) const { deserialize (t, p); }
void Processor::regenerate()
{
    trimDb = (int) apvts.state.getProperty ("trim", 0) ? (vi ("mode") == B808 ? -7.0f : vi ("mode") == SYNTH ? -9.0f : -4.0f) : 0.0f;
    duo.sync();
    auto S = settings(); S.bpm = uiBpm.load();
    auto p = std::make_shared<Part> (generateBass (S));
    if (mainEdited()) deserialize (apvts.state.getProperty ("edit").toString(), *p);
    std::atomic_store (&mainPtr, std::shared_ptr<const Part> (p)); canz.prepara();
    if (canz.sez() == SZ_RIT && canz.var (SZ_RIT) == 0) std::atomic_store (&partPtr, std::shared_ptr<const Part> (p)); else std::atomic_store (&partPtr, std::shared_ptr<const Part> (std::make_shared<Part> (canz.sezione (canz.sez(), 0))));
    canz.costruisciTutta(); duo.regenerated();
}
void Processor::prepareToPlay (double s, int) { sr = s; syn.prepare (sr); acts.reserve (2048); np = 0; lastEnd = -1; ownPpq = 0; held = 0; }

Part Processor::sezBase (const Cells& g, int bars) const { auto S = settings(); S.ref = nullptr; S.bpm = uiBpm.load(); if (bars > 0) { S.tl = g; S.slotOv.clear(); S.slotOff.clear(); S.bars = bars; } return generateBass (S, false); }
void Processor::sezFeel (Part& p) const { auto S = settings(); S.ref = nullptr; S.bpm = uiBpm.load(); bassMono (p); bassFeel (p, S); }
bool Processor::sezPlace (Ev&) const { return true; }
bool Processor::sezCanto() const { return false; }
int Processor::sezWho() const { return W_BASS; }
void Processor::sezRange (int& lo, int& hi) const { lo = regLo (settings()); hi = lo + 19; }
juce::String Processor::clipName() const
{
    const auto S = settings();
    const juce::String sz = expo != nullptr ? "CANZONE " : canz.sez() == SZ_RIT && canz.var (SZ_RIT) == 0 ? "" : juce::String (sezName (canz.sez())) + " "; return sz + juce::String ("Bass ") + juce::String (noteName (S.key)).replace ("#", " diesis") + (isMinorScale (S.scale) ? " min " : " ") + bmodeName (S.mode) + " " + genreName (S.genre) + " " + (S.fig == kBLibera ? juce::String ("LIBERA") : juce::String (bfigOf (S.fig).name)) + " " + (bfigScritta (S.fig) ? "" : britOf (S.rit).name);
}
juce::File Processor::exportCanzone (bool, int)
{
    canz.serve = true; canz.costruisciTutta(); const auto T = canz.tutta(); expo = T != nullptr ? std::shared_ptr<const Part> (T, &T->part) : nullptr;
    const auto f = expo == nullptr ? juce::File() : exportMidi(); expo.reset(); canz.serve = false; canz.costruisciTutta(); return f;
}
juce::File Processor::exportMidi()
{
    auto P = outPart(); const double T = 960;
    juce::MidiFile mf; mf.setTicksPerQuarterNote ((int) T);
    juce::MidiMessageSequence meta;
    meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (40.0, uiBpm.load()))), 0);
    meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0); meta.addEvent (duo.midiMeta(), 0); mf.addTrack (meta);
    juce::MidiMessageSequence seq; seq.addEvent (juce::MidiMessage::textMetaEvent (3, clipName()), 0);
    for (auto& e : P->ev)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (e.vel * 127))), e.beat * T);
        seq.addEvent (juce::MidiMessage::noteOff (1, e.note), juce::jmax (e.beat * T + 6, (e.beat + e.len) * T));
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), P->len() * T);
    seq.updateMatchedPairs(); seq.sort(); mf.addTrack (seq);
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Bass"); dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (clipName() + " " + juce::String ((int) (seed() % 1000)) + ".mid"));
    f.deleteFile(); juce::FileOutputStream os (f); if (os.openedOk()) { mf.writeTo (os); os.flush(); }
    return f;
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear(); const int N = buffer.getNumSamples(); if (N <= 0) return;
    syn.m.mode = vi ("mode"); syn.m.tone = v ("tone"); syn.m.drive = v ("drive"); syn.m.decay = v ("decay"); syn.m.punch = v ("punch");
    syn.vol = v ("listen") > 0.5f ? juce::Decibels::decibelsToGain (v ("vol"), -36.0f) * juce::Decibels::decibelsToGain (trimDb.load()) : 0.0f;
    const bool midiOn = v ("midiOut") > 0.5f, live = v ("live") > 0.5f;
    acts.clear(); out.clear();
    // ingresso MIDI: il basso suona anche le note che arrivano (legato se c'e' gia' una nota tenuta = glide)
    for (const auto m : midi)
    {
        const auto& msg = m.getMessage(); const int at = juce::jlimit (0, N - 1, m.samplePosition);
        if (msg.isNoteOn()) { acts.push_back ({ at, 0, msg.getNoteNumber(), msg.getFloatVelocity(), held > 0, false }); ++held; }
        else if (msg.isNoteOff()) { acts.push_back ({ at, 1, msg.getNoteNumber(), 0, false, false }); held = juce::jmax (0, held - 1); }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { acts.push_back ({ at, 3, 0, 0, false, false }); held = 0; }
    }
    midi.clear();
    double p0 = 0, bpm = 120; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto ps = ph->getPosition()) { playing = ps->getIsPlaying(); if (auto b = ps->getBpm()) bpm = *b; if (auto q = ps->getPpqPosition()) p0 = *q; }
    const bool preview = ! playing && v ("play") > 0.5f;
    if (preview) { p0 = ownPpq; ownPpq += N * bpm / 60.0 / sr; } else if (! playing) ownPpq = 0;
    uiBpm = bpm;
    const double spp = sr * 60.0 / bpm, p1 = p0 + N / spp;
    const juce::int64 s0 = (juce::int64) std::llround (p0 * spp);
    auto smp = [&] (double t) { return (juce::int64) std::llround (t * spp); };
    auto inBlk = [&] (double t) { const auto a = smp (t); return a >= s0 && a < s0 + N; };
    auto atOf = [&] (double t) { return (int) juce::jlimit ((juce::int64) 0, (juce::int64) N - 1, smp (t) - s0); };
    auto flushAll = [&] (int at)
    {
        for (int i = 0; i < np; ++i) out.addEvent (juce::MidiMessage::noteOff (1, pend[(size_t) i].note), at);
        np = 0; out.addEvent (juce::MidiMessage::allNotesOff (1), at); acts.push_back ({ at, 3, 0, 0, false, false });
    };
    if (allOffReq.exchange (false)) flushAll (0);
    if (! ((playing || preview) && live)) { if (lastEnd >= 0) flushAll (0); lastEnd = -1; uiPlaying = false; uiBeat = -1; uiSlot = -1; }
    else
    {
        if (lastEnd >= 0 && (p0 < lastEnd - 0.01 || p0 > lastEnd + 0.25)) flushAll (0);
        lastEnd = p1;
        const auto TT = canz.attiva.load() ? canz.tutta() : nullptr; const bool cz = TT != nullptr && TT->part.bars > 0; auto P = cz ? std::shared_ptr<const Part> (TT, &TT->part) : part(); const double L = P->len();
        uiPlaying = true; uiBeat = std::fmod (juce::jmax (0.0, p0), L);
        uiSlot = P->chordAt.empty() ? -1 : juce::jlimit (0, (int) P->chordAt.size() - 1, (int) std::floor (uiBeat.load() / (L / (double) P->chordAt.size())));
        const long k0 = cz ? 0 : (long) std::floor (p0 / L) - 1, k1 = cz ? 0 : (long) std::floor (p1 / L) + 1; canz.dove (TT.get(), juce::jmax (0.0, p0)); if (cz) { uiBeat = canz.uiSez.load() == canz.uiVista.load() ? canz.uiQui.load() : -1.0; uiSlot = -1; }
        for (int pass = 0; pass < 2; ++pass)
            for (long k = k0; k <= k1; ++k)
            {
                const double off = (double) k * L;
                for (auto& e : P->ev)
                {
                    if (pass == 0)
                    {
                        const double t = off + e.beat + e.len; if (! inBlk (t)) continue;
                        out.addEvent (juce::MidiMessage::noteOff (1, e.note), atOf (t)); acts.push_back ({ atOf (t), 1, e.note, 0, false, false });
                        for (int i = 0; i < np; ++i) if (pend[(size_t) i].note == e.note) { pend[(size_t) i] = pend[(size_t) --np]; break; }
                    }
                    else
                    {
                        const double t = off + e.beat; if (! inBlk (t)) continue;
                        out.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (e.vel * 127))), atOf (t));
                        acts.push_back ({ atOf (t), 0, e.note, e.vel, e.art == 2, e.mute });
                        if (np < (int) pend.size()) pend[(size_t) np++] = { t + e.len, e.note };
                    }
                }
            }
    }
    std::stable_sort (acts.begin(), acts.end(), [] (const Act& a, const Act& b) { static const int pr[4] = { 2, 0, 1, 1 }; return a.at != b.at ? a.at < b.at : pr[a.type] < pr[b.type]; });
    float* L = buffer.getWritePointer (0); float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    int cur = 0;
    auto renderTo = [&] (int to) { if (to > cur) { syn.render (L + cur, R + cur, to - cur); cur = to; } };
    for (auto& a : acts)
    {
        renderTo (a.at);
        if (a.type == 0) syn.hit (a.note, a.vel, a.legato, a.mute);
        else if (a.type == 1) syn.m.noteOff (a.note);
        else syn.m.allOff();
    }
    renderTo (N);
    if (buffer.getNumChannels() > 1 && R == L) {}
    if (midiOn) midi.swapWith (out);
}

bool Processor::loadPiece (const juce::String& n) { const int i = pieceIndex (presets(), n); if (i < 0) return false; loadPreset (i); return true; }
void Processor::loadPreset (int i)
{
    const auto& P = presets(); i = juce::jlimit (0, (int) P.size() - 1, i);
    undo.beginNewTransaction(); auto hold = std::make_unique<Duo<Processor>::Keep> (*this, duo.holdsGiro());
    static const juce::StringArray keep { "vol", "listen", "live", "midiOut", "play", "rel", "relAmt" };
    for (auto* prm : getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm)) if (! keep.contains (rp->getParameterID())) rp->setValueNotifyingHost (rp->getDefaultValue());
    float style = 0;
    for (auto& kv : P[(size_t) i].p) { if (juce::String (kv.first) == "style") style = kv.second; if (auto* rp = apvts.getParameter (kv.first)) rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second)); }
    applyStyle ((int) style);
    for (auto& kv : P[(size_t) i].p) { const juce::String k (kv.first); if (k == "glide" || k == "len" || k == "ghost") setV (kv.first, kv.second); }   // il preset vince sullo stile
    if (! P[(size_t) i].prog.empty()) setProg (P[(size_t) i].prog); if (*P[(size_t) i].tl) setGiro (P[(size_t) i].prog.empty() ? songCells (P[(size_t) i].tl) : parseTl (P[(size_t) i].tl)); setSeed (P[(size_t) i].prog.empty() ? i * 37 + 11 : 1); apvts.state.setProperty ("slotOv", "", &undo); apvts.state.setProperty ("slotOff", "", &undo); hold.reset();
    apvts.state.setProperty ("trim", P[(size_t) i].prog.empty() ? 1 : 0, &undo);
    canz.azzera (true); curPreset = i; apvts.state.setProperty ("pezzo", pieceName (P, i), &undo); presetName = juce::String (P[(size_t) i].name).fromFirstOccurrenceOf (" | ", false, false);
    regenerate();
}
bool Processor::savePresetFile (const juce::File& f)
{
    auto s = apvts.copyState();
    if (auto x = s.createXml()) { const bool ok = x->writeTo (f); if (ok) { presetName = f.getFileNameWithoutExtension(); curPreset = -1; } return ok; }
    return false;
}
bool Processor::loadPresetFile (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr) return false;
    auto t = juce::ValueTree::fromXml (*x); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return false;
    undo.beginNewTransaction();
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            if (rp->getParameterID() == "vol" || rp->getParameterID() == "play") continue;
            for (auto c : t) if (c.getProperty ("id").toString() == rp->getParameterID()) rp->setValueNotifyingHost (rp->convertTo0to1 ((float) c.getProperty ("value")));
        }
    for (auto* k : { "prog", "seed", "figSeq", "grid", "slotOv", "slotOff", "tl" }) if (t.hasProperty (k) || juce::String (k) == "tl") apvts.state.setProperty (k, t.getProperty (k), &undo);
    apvts.state.setProperty ("trim", t.getProperty ("trim", 0), &undo); presetName = f.getFileNameWithoutExtension(); curPreset = -1; regenerate();
    return true;
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto st = apvts.copyState(); st.setProperty ("presetName", presetName, nullptr); st.setProperty ("curPreset", curPreset, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (! x) return;
    auto t = juce::ValueTree::fromXml (*x); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return;
    apvts.state.removeListener (this);
    apvts.replaceState (t);
    if (! apvts.state.hasProperty ("prog")) apvts.state.setProperty ("prog", "0,5,2,6", nullptr);
    if (! apvts.state.hasProperty ("seed")) apvts.state.setProperty ("seed", 1, nullptr);
    presetName = apvts.state.getProperty ("presetName", "Init").toString(); curPreset = apvts.state.getProperty ("curPreset", -1);
    apvts.state.addListener (this);
    undo.clearUndoHistory(); duo.reloaded(); regenerate();
    if (following()) startTimer (700);
}
juce::AudioProcessorEditor* Processor::createEditor() { duo.open(); return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new bss::Processor(); }
