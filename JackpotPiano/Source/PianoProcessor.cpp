#include "MoodSongs.h"
#include "PianoProcessor.h"
#include "PianoEditor.h"

namespace pno
{
using namespace gtr;
juce::File presetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Piano Preset");
    d.createDirectory(); return d;
}
static const char* kGenIds[] = { "key", "scale", "genre", "mood", "mode", "voicing", "lh", "fig", "rit", "rot", "bars", "perBar", "color", "octave",
                                 "density", "dyn", "human", "swing", "rest", "roll", "pedal", "emb", "dbl", "borrow", "vary", "inv", "half", "rel", "relAmt" };

// preset: gruppo | nome. Lo stile imposta voicing, ritmo, figura, sinistra, roll, pedale, abbellimenti e doppie; il resto lo dice il preset
// i pezzi per mood (MoodSongs.h): stesso nome e stesso giro in Guitar, Bass e Piano
static void addSongs (std::vector<PPreset>& v)
{
    for (int si = 0; si < kSongs(); ++si)
    {
        const auto& s = songOf (si);
        auto p = songBase (s); const auto t = songTok (s.p); auto add = [&p] (const char* k, float x) { p.push_back ({ k, x }); }; static const juce::String modes ("AFDMC"), sounds ("gvfrwlcp");
        add ("mode", (float) juce::jmax (0, modes.indexOfChar (t[0][0]))); add ("style", (float) t[0].substring (1).getIntValue()); add ("sound", (float) juce::jmax (0, sounds.indexOfChar (t[1][0]))); add ("dyn", 0.7f); add ("inv", 0.0f);   // fondamentale al basso: con Bass caricato non litigano
        add ("room", s.mood == SOGNANTE || s.mood == NOTTURNO || s.genre == CINEMA || s.genre == SHOEGAZE ? 0.45f : 0.28f);
        for (int i = 2; i < t.size(); ++i) for (auto* k : { "rit", "lh", "voicing", "octave", "roll" }) if (t[i].startsWith (juce::String (k) + "=")) add (k, t[i].fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        v.push_back ({ s.name, s.note, p, {}, s.giro });
    }
}

const std::vector<PPreset>& presets()
{
    using V = std::vector<std::pair<const char*, float>>;
    static const std::vector<PPreset> P = [] { std::vector<PPreset> v {
        { "INIT | Piano base", "Accordi sul giro i - VI - III - VII in La minore, gran coda.", V {}, { 0, 5, 2, 6 } },
        { "TRAP | Piano malinconico", "Triadi che si muovono poco, nota alta che canta, colpi radi e pedale lungo.", V { { "mode", P_ACCORDI }, { "style", 0 }, { "genre", TRAP }, { "key", 1 }, { "room", 0.3f } }, { 0, 5, 2, 6 } },
        { "TRAP | Arpeggio triste", "Frase 3+3+2: la nota alta si appoggia e risolve, tutto nel pedale.", V { { "mode", P_ARPEGGIO }, { "style", 0 }, { "genre", TRAP }, { "key", 9 }, { "room", 0.35f } }, { 5, 6, 0, 0 } },
        { "TRAP | Plugg keys", "L'ottava alta che gira, con il suono a campana del plugg.", V { { "mode", P_ARPEGGIO }, { "style", 10 }, { "genre", PLUGG }, { "key", 4 }, { "scale", MAGGIORE }, { "sound", S_PLUGG }, { "room", 0.35f } }, { 0, 5, 3, 4 } },
        { "DRILL | Piano armonica", "Note ribattute 3+3+2 sulla minore armonica, scuro.", V { { "mode", P_ARPEGGIO }, { "style", 8 }, { "genre", DRILL }, { "key", 6 }, { "scale", ARMONICA }, { "room", 0.25f } }, { 0, 5, 4, 0 } },
        { "DRILL | Melodia terzine", "Melodia in terzine che ritorna, senza sinistra (lascia spazio all'808).", V { { "mode", P_MELODIA }, { "style", 7 }, { "genre", DRILL }, { "key", 2 }, { "scale", ARMONICA } }, { 0, 5, 4, 0 } },
        { "EMO RAP | Arpeggio", "Sedicesimi che salgono e scendono, accordi aperti, verticale.", V { { "mode", P_ARPEGGIO }, { "style", 1 }, { "genre", EMO }, { "key", 4 }, { "sound", S_VERTICALE } }, { 5, 6, 0, 0 } },
        { "R&B | Neo soul", "Destra senza fondamentale con settime e none, rhodes con tremolo.", V { { "mode", P_ACCORDI }, { "style", 3 }, { "genre", NEOSOUL }, { "key", 5 }, { "scale", MAGGIORE }, { "sound", S_RHODES }, { "swing", 0.2f }, { "body", 0.45f } }, { 1, 4, 0, 5 } },
        { "R&B | Stab", "Colpi corti sincopati, rhodes asciutto.", V { { "mode", P_ACCORDI }, { "style", 2 }, { "genre", RNB }, { "key", 3 }, { "scale", MAGGIORE }, { "sound", S_RHODES }, { "body", 0.3f } }, { 3, 2, 1, 0 } },
        { "R&B | Melodia", "Melodia sincopata con terze sotto e acciaccature.", V { { "mode", P_MELODIA }, { "style", 2 }, { "genre", RNB }, { "key", 10 }, { "scale", MAGGIORE }, { "sound", S_RHODES } }, { 1, 4, 0, 0 } },
        { "GOSPEL | Accordi", "Voicing pieni con nota alta raddoppiata, acciaccature e corse a fine frase.", V { { "mode", P_ACCORDI }, { "style", 4 }, { "genre", GOSPEL }, { "key", 10 }, { "scale", MAGGIORE }, { "room", 0.3f } }, { 3, 4, 2, 5 } },
        { "GOSPEL | Due mani", "Ottave in sinistra, destra gospel in sedicesimi.", V { { "mode", P_DUEMANI }, { "style", 2 }, { "genre", GOSPEL }, { "key", 3 }, { "scale", MAGGIORE }, { "room", 0.3f } }, { 0, 5, 1, 4 } },
        { "LO-FI | Felt", "Piano felt intimo, accordi arpeggiati piano e pigri.", V { { "mode", P_ACCORDI }, { "style", 5 }, { "genre", LOFI }, { "key", 5 }, { "scale", MAGGIORE }, { "sound", S_FELT }, { "room", 0.4f }, { "swing", 0.25f } }, { 1, 4, 0, 5 } },
        { "LO-FI | Nastro", "Due mani sincopate su nastro che ondeggia.", V { { "mode", P_DUEMANI }, { "style", 5 }, { "genre", LOFI }, { "key", 2 }, { "scale", DORICA }, { "sound", S_LOFI }, { "body", 0.6f }, { "swing", 0.2f } }, { 0, 3, 0, 3 } },
        { "LO-FI | Arpeggio", "Bicordi pigri e una nota che cade, felt.", V { { "mode", P_ARPEGGIO }, { "style", 9 }, { "genre", LOFI }, { "key", 7 }, { "scale", MAGGIORE }, { "sound", S_FELT }, { "room", 0.35f } }, { 3, 2, 1, 0 } },
        { "BOOM BAP | Jazzy", "Accordi con settime e none, colpi dietro la cassa, rhodes.", V { { "mode", P_ACCORDI }, { "style", 10 }, { "genre", BOOMBAP }, { "key", 9 }, { "scale", DORICA }, { "sound", S_RHODES }, { "swing", 0.3f } }, { 0, 3, 0, 4 } },
        { "BOOM BAP | Walking", "Sinistra che cammina, destra charleston, piano verticale.", V { { "mode", P_DUEMANI }, { "style", 9 }, { "genre", BOOMBAP }, { "key", 10 }, { "scale", MAGGIORE }, { "sound", S_VERTICALE }, { "swing", 0.35f } }, { 1, 4, 0, 5 } },
        { "POP | Ballata due mani", "Sinistra in ottavi (radice, quinta, ottava), destra sui tempi.", V { { "mode", P_DUEMANI }, { "style", 0 }, { "genre", POP }, { "key", 0 }, { "scale", MAGGIORE }, { "room", 0.3f } }, { 0, 4, 5, 3 } },
        { "POP | Piano spinto", "Accordi sul 3+3+2, pop moderno.", V { { "mode", P_ACCORDI }, { "style", 12 }, { "genre", POP }, { "key", 7 }, { "scale", MAGGIORE } }, { 5, 3, 0, 4 } },
        { "POP | Melodia cantabile", "Melodia con motivo e risposta, fondamentale lunga sotto.", V { { "mode", P_MELODIA }, { "style", 0 }, { "genre", POP }, { "key", 2 }, { "scale", MAGGIORE } }, { 0, 4, 5, 3 } },
        { "ROCK | Piano rock", "Ottavi ribattuti in sinistra, accordi in ottavi.", V { { "mode", P_DUEMANI }, { "style", 1 }, { "genre", ROCK }, { "key", 4 }, { "scale", MAGGIORE }, { "sound", S_VERTICALE }, { "tone", 0.65f } }, { 0, 3, 4, 3 } },
        { "HOUSE | Stab anni 90", "Accordi stretti in levare, corti e brillanti.", V { { "mode", P_ACCORDI }, { "style", 6 }, { "genre", HOUSE }, { "key", 9 }, { "tone", 0.75f }, { "room", 0.2f } }, { 0, 3, 6, 2 } },
        { "HOUSE | Due mani", "Sinistra che pulsa, destra stab house.", V { { "mode", P_DUEMANI }, { "style", 10 }, { "genre", HOUSE }, { "key", 0 }, { "tone", 0.7f } }, { 0, 3 } },
        { "AMAPIANO | Keys", "Accordi jazzati sul ritmo amapiano, rhodes.", V { { "mode", P_ACCORDI }, { "style", 7 }, { "genre", AMAPIANO }, { "key", 9 }, { "sound", S_RHODES } }, { 0, 3, 5, 4 } },
        { "AFRO | Piano", "Accordi sincopati afrobeats, leggeri.", V { { "mode", P_ACCORDI }, { "style", 11 }, { "genre", AFRO }, { "key", 0 }, { "scale", MAGGIORE } }, { 0, 3, 5, 4 } },
        { "REGGAETON | Piano", "Colpi sul dembow, corti.", V { { "mode", P_ACCORDI }, { "style", 8 }, { "genre", REGGAETON }, { "key", 9 } }, { 0, 5, 2, 6 } },
        { "CINEMATICO | Cluster", "Grappoli con la nona tenuti, sinistra quinta vuota, stanza grande.", V { { "mode", P_ACCORDI }, { "style", 9 }, { "genre", CINEMA }, { "key", 2 }, { "room", 0.6f } }, { 0, 5, 2, 6 } },
        { "CINEMATICO | Due mani", "Ottave in sinistra, cluster tenuti in destra.", V { { "mode", P_DUEMANI }, { "style", 6 }, { "genre", CINEMA }, { "key", 7 }, { "room", 0.55f } }, { 0, 2, 6, 3 } },
        { "CINEMATICO | Cascata", "Piccole cascate di sedicesimi, carillon.", V { { "mode", P_ARPEGGIO }, { "style", 5 }, { "genre", CINEMA }, { "key", 4 }, { "sound", S_CARILLON }, { "room", 0.5f } }, { 0, 5, 3, 4 } },
        { "CLASSICO | Alberti", "Basso albertino in sinistra, accordi a minime.", V { { "mode", P_DUEMANI }, { "style", 8 }, { "genre", FOLK }, { "key", 0 }, { "scale", MAGGIORE }, { "room", 0.35f } }, { 0, 3, 4, 0 } },
        { "CLASSICO | Ballata 6/8", "Arpeggio largo in terzine.", V { { "mode", P_ARPEGGIO }, { "style", 6 }, { "genre", CINEMA }, { "key", 9 }, { "room", 0.4f } }, { 0, 3, 4, 0 } },
        { "NEO SOUL | Wurli", "Accordi neo soul sul wurlitzer con tremolo.", V { { "mode", P_ACCORDI }, { "style", 3 }, { "genre", NEOSOUL }, { "key", 8 }, { "scale", MAGGIORE }, { "sound", S_WURLI }, { "body", 0.5f } }, { 3, 2, 1, 0 } },
        { "SPERIMENTALE | Quarte", "Accordi per quarte sul charleston, wurli.", V { { "mode", P_ACCORDI }, { "style", 14 }, { "genre", SPERIMENTALE }, { "key", 1 }, { "scale", DORICA }, { "sound", S_WURLI } }, { 0, 1, 0, 1 } },
        { "PHONK | Carillon", "Arpeggio da carillon sulla frigia.", V { { "mode", P_ARPEGGIO }, { "style", 10 }, { "genre", PHONK }, { "key", 6 }, { "scale", FRIGIA }, { "sound", S_CARILLON }, { "room", 0.4f } }, { 0, 1, 0, 6 } },
        { "ARPEGGIO | Notturno", "Ottavi larghi in sinistra, la nota alta canta. Accordi in rivolto.", V { { "mode", P_ARPEGGIO }, { "style", 2 }, { "genre", POP }, { "key", 5 }, { "scale", MAGGIORE }, { "sound", S_FELT }, { "bars", 3 }, { "room", 0.35f }, { "human", 0.45f } }, { 0, 4, 5, 3 } },
        { "ARPEGGIO | Minimale", "Sedicesimi continui, si muove solo la voce alta.", V { { "mode", P_ARPEGGIO }, { "style", 7 }, { "genre", CINEMA }, { "key", 11 }, { "bars", 3 }, { "room", 0.4f }, { "human", 0.4f } }, { 0, 5, 2, 6 } },
        { "ARPEGGIO | Salita e respiro", "Una corsa dal basso all'alto, poi silenzio.", V { { "mode", P_ARPEGGIO }, { "style", 14 }, { "genre", EMO }, { "key", 2 }, { "bars", 3 }, { "room", 0.4f }, { "human", 0.45f } }, { 5, 3, 0, 4 } },
        { "GIRO | Neo soul con passaggi", "Accordi da mezza battuta e da un quarto, strum lento sugli arrivi, rhodes.", V { { "mode", P_ACCORDI }, { "style", 3 }, { "genre", NEOSOUL }, { "key", 3 }, { "scale", MAGGIORE }, { "sound", S_RHODES }, { "human", 0.5f }, { "swing", 0.15f } }, { 3, 2, 1, 0 }, "3:3:3;4:1:0;2:3.5:3;5:0.5:0;1:2:0;4:2:0;0:4:3" },
        { "GIRO | Pop anticipato", "Il secondo e il quarto accordo arrivano un ottavo prima.", V { { "mode", P_ACCORDI }, { "style", 1 }, { "genre", POP }, { "key", 9 }, { "scale", MAGGIORE }, { "human", 0.4f } }, { 0, 4, 5, 3 }, "0:3.5:0;4:4.5:0;5:3.5:0;3:4.5:2" },
        { "COMPOSIZIONE | Ballata", "Melodia, voci interne e sinistra in ottavi: otto battute che crescono.", V { { "mode", P_COMPO }, { "style", 0 }, { "genre", POP }, { "key", 0 }, { "scale", MAGGIORE }, { "bars", 3 }, { "room", 0.3f }, { "human", 0.45f } }, { 0, 4, 5, 3 } },
        { "COMPOSIZIONE | Trap triste", "Hook che torna su quattro accordi, sinistra larga.", V { { "mode", P_COMPO }, { "style", 1 }, { "genre", TRAP }, { "key", 6 }, { "bars", 3 }, { "room", 0.35f }, { "human", 0.4f } }, { 0, 5, 2, 6 } },
        { "COMPOSIZIONE | R&B", "Hook sincopato con le none sotto, rhodes.", V { { "mode", P_COMPO }, { "style", 3 }, { "genre", RNB }, { "key", 8 }, { "scale", MAGGIORE }, { "sound", S_RHODES }, { "bars", 3 }, { "human", 0.5f }, { "swing", 0.15f } }, { 3, 2, 1, 0 } },
        { "COMPOSIZIONE | Lo-fi", "Un'eco di tre note sugli accordi pigri, felt.", V { { "mode", P_COMPO }, { "style", 4 }, { "genre", LOFI }, { "key", 5 }, { "scale", MAGGIORE }, { "sound", S_FELT }, { "bars", 3 }, { "room", 0.4f }, { "human", 0.5f }, { "swing", 0.25f } }, { 1, 4, 0, 5 } },
        { "COMPOSIZIONE | Cinema", "Note lunghe che sospirano sopra gli arpeggi della sinistra.", V { { "mode", P_COMPO }, { "style", 6 }, { "genre", CINEMA }, { "key", 2 }, { "bars", 3 }, { "room", 0.55f }, { "human", 0.45f } }, { 0, 5, 2, 6 } },
        { "COMPOSIZIONE | Gospel", "Melodia raddoppiata, ottave in sinistra.", V { { "mode", P_COMPO }, { "style", 5 }, { "genre", GOSPEL }, { "key", 10 }, { "scale", MAGGIORE }, { "bars", 3 }, { "room", 0.3f }, { "human", 0.45f } }, { 3, 4, 2, 5 } },
        { "MELODIA | Sola", "Solo la melodia in destra, per scrivere la tua base sopra.", V { { "mode", P_MELODIA }, { "style", 8 }, { "genre", TRAP }, { "key", 11 } }, { 0, 5, 2, 6 } },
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
    StringArray md; for (int i = 0; i < kPModes; ++i) md.add (pmodeName (i));
    StringArray vc; for (int i = 0; i < kPVoices; ++i) vc.add (pvoiceName (i));
    StringArray lh; for (int i = 0; i < kPLeft; ++i) lh.add (pleftName (i));
    StringArray fg; for (int i = 0; i < kPFigs; ++i) fg.add (pfigOf (i).name);
    StringArray sn; for (int i = 0; i < kPSounds; ++i) sn.add (psoundName (i));
    ch ("key", "Tonalita'", keys, 9); ch ("scale", "Scala", sc, MINORE); ch ("genre", "Genere", gn, TRAP); ch ("mood", "Mood", mo, 0); ch ("mode", "Modo", md, P_ACCORDI);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "style", 1 }, "Stile", 0, 63, 0));
    ch ("voicing", "Voicing", vc, PV_POP); ch ("lh", "Sinistra", lh, LH_RADICE); ch ("fig", "Figura", fg, 0);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "rit", 1 }, "Ritmo", 0, 63, 12));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "rot", 1 }, "Partenza", 0, 7, 0));
    ch ("rel", "Ascolto: relazione", { "AUTO", "INCASTRO", "RISPONDE", "SOSTIENE" }, 0); fl ("relAmt", "Ascolto: quanto", 0.7f); ch ("bars", "Battute", { "1", "2", "4", "8", "16" }, 2); ch ("perBar", "Accordi per battuta", { "1", "2", "1/2" }, 0);
    ch ("color", "Colore", { "AUTO", "TRIADI", "SETTIME", "NONE", "SUS / ADD9" }, 0);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Ottava", -1, 1, 0));
    fl ("density", "Densita'", 0.5f); fl ("dyn", "Dinamica", 0.65f); fl ("human", "Umano", 0.4f); fl ("swing", "Swing", 0.0f); fl ("rest", "Pause", 0.2f);
    fl ("roll", "Roll", 0.15f); fl ("pedal", "Pedale", 0.85f); fl ("emb", "Abbellimenti", 0.1f); fl ("dbl", "Doppie", 0.0f); fl ("borrow", "Interscambio", 0.0f); fl ("vary", "Variazione", 0.4f); fl ("inv", "Rivolti", 0.3f);
    ch ("sound", "Suono", sn, S_GRAN);
    fl ("tone", "Tono", 0.5f); fl ("room", "Stanza", 0.25f); fl ("body", "Corpo", 0.5f); fl ("vol", "Volume", 0.0f, -36.0f, 6.0f);
    bo ("half", "Half time", false);
    bo ("listen", "Suono acceso", true); bo ("live", "Giro in play", true); bo ("midiOut", "MIDI out", true); bo ("play", "Prova", false); bo ("keys", "Tasti = accordi", false);
    return { p.begin(), p.end() };
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "PARAMS", layout())
{
    for (auto* id : kGenIds) apvts.addParameterListener (id, this);
    apvts.state.setProperty ("prog", "0,5,2,6", nullptr); apvts.state.setProperty ("seed", 1, nullptr); apvts.state.setProperty ("figSeq", "B 3 2 1", nullptr);
    apvts.state.addListener (this);
    for (auto& s : sounding) s = false;
    regenerate();
}
Processor::~Processor() { stopTimer(); cancelPendingUpdate(); apvts.state.removeListener (this); for (auto* id : kGenIds) apvts.removeParameterListener (id, this); }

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
    std::array<juce::uint16, 5> g { 0x0000, 0x4444, 0x2222, 0x1010, 0x0101 };
    const auto t = juce::StringArray::fromTokens (apvts.state.getProperty ("grid").toString(), ",", "");
    if (t.size() == 5) for (int i = 0; i < 5; ++i) g[(size_t) i] = (juce::uint16) t[i].getHexValue32();
    return g;
}
void Processor::setGrid (const std::array<juce::uint16, 5>& g) { juce::StringArray t; for (auto x : g) t.add (juce::String::toHexString ((int) x)); apvts.state.setProperty ("grid", t.joinIntoString (","), &undo); }

void Processor::applyStyle (int style)
{
    const auto& L = pstyles (vi ("mode")); const auto& s = L[(size_t) juce::jlimit (0, (int) L.size() - 1, style)];
    setV ("style", (float) style); setV ("voicing", (float) s.voicing); setV ("rit", (float) s.rit); setV ("lh", (float) s.lh);
    if (vi ("mode") == P_ARPEGGIO) setV ("fig", (float) s.fig);
    setV ("roll", s.roll); setV ("pedal", s.pedal); setV ("emb", s.emb); setV ("dbl", s.dbl); setV ("inv", s.inv); setV ("rot", 0);
}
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

// stili adatti a ogni genere, per modo (indici negli stili di pstyles)
static const std::vector<int>& genreStyles (int genre, int mode)
{
    static const std::vector<int> T[kGenres][kPModes] = {
        /* TRAP */ { { 0, 15, 13 }, { 0, 5, 10, 13 }, { 7 }, { 1, 4, 11 }, { 1, 0 } },
        /* DRILL */ { { 0, 9 }, { 8 }, { 7, 6 }, { 7 }, { 2 } },
        /* EMO */ { { 0, 13, 1 }, { 1, 11, 12 }, { 0, 6 }, { 0, 6 }, { 8, 1 } },
        /* R&B */ { { 2, 3 }, { 4, 15 }, { 4 }, { 2, 12 }, { 3 } },
        /* POP */ { { 1, 12 }, { 2, 7, 12 }, { 0, 11 }, { 0, 10 }, { 0, 8 } },
        /* REGGAETON */ { { 8 }, { 13, 10 }, { 11 }, { 1 }, { 1, 11 } },
        /* AFRO */ { { 11 }, { 13, 7 }, { 11 }, { 1 }, { 3, 11 } },
        /* BOOM BAP */ { { 10, 3 }, { 9, 4, 15 }, { 9, 5 }, { 2, 4 }, { 10, 3 } },
        /* LO-FI */ { { 5, 3 }, { 9, 15 }, { 5 }, { 4, 2 }, { 4 } },
        /* ROCK */ { { 12, 1 }, { 11, 2 }, { 1 }, { 5 }, { 8, 11 } },
        /* FUNK */ { { 2, 6 }, { 4, 13 }, { 1, 3 }, { 5 }, { 10, 11 } },
        /* FOLK */ { { 1, 13 }, { 6, 3, 2 }, { 8, 11 }, { 0 }, { 9, 0 } },
        /* LATIN */ { { 11, 8 }, { 13, 7 }, { 11 }, { 1 }, { 11, 3 } },
        /* HOUSE */ { { 6 }, { 13, 7 }, { 10 }, { 1 }, { 11 } },
        /* NEO SOUL */ { { 3, 2 }, { 4, 15 }, { 4, 9 }, { 2, 12 }, { 3, 5 } },
        /* PLUGG */ { { 0, 13 }, { 10, 0, 13 }, { 7 }, { 4, 1 }, { 7, 1 } },
        /* AMAPIANO */ { { 7 }, { 4, 13 }, { 10 }, { 1, 12 }, { 3, 11 } },
        /* PHONK */ { { 0, 9 }, { 0, 10 }, { 7 }, { 8 }, { 1, 2 } },
        /* UK GARAGE */ { { 6, 2 }, { 13, 4 }, { 10 }, { 1 }, { 11, 3 } },
        /* GOSPEL */ { { 4 }, { 4, 2, 15 }, { 2 }, { 3 }, { 5 } },
        /* CINEMA */ { { 9, 13 }, { 7, 5, 2, 14 }, { 6 }, { 6 }, { 6, 9 } },
        /* HYPERPOP */ { { 12, 1 }, { 13, 5, 11 }, { 1 }, { 5 }, { 7, 8 } },
        /* SHOEGAZE */ { { 13, 9 }, { 5, 14, 2 }, { 6 }, { 6 }, { 6, 8 } },
        /* MIDWEST */ { { 15, 14 }, { 1, 11, 12 }, { 0 }, { 0 }, { 8, 0 } },
        /* RAGE */ { { 0, 15 }, { 8, 0 }, { 7 }, { 8 }, { 1, 2 } },
        /* SPERIM. */ { { 14, 9 }, { 5, 14, 7 }, { 3, 9 }, { 4 }, { 6, 10 } } };
    return T[juce::jlimit (0, kGenres - 1, genre)][juce::jlimit (0, kPModes - 1, mode)];
}
void Processor::generaGiro()
{
    undo.beginNewTransaction();
    const auto s = juce::Random::getSystemRandom().nextInt (0x7ffffff) | 1;
    if (! progLocked())
    {
        const auto np = newProgression (vi ("genre"), vi ("mood"), vi ("scale"), barsOf (vi ("bars")), (juce::uint32) s);
        setProg (np.prog);
        apvts.state.setProperty ("slotOv", "", &undo); apvts.state.setProperty ("slotOff", "", &undo);
        setV ("perBar", np.perBar == 2 ? 1.0f : np.perBar == 0 ? 2.0f : 0.0f);
        const auto hr = harmonicRhythm (np.prog, np.perBar, vi ("genre"), vi ("key"), vi ("scale"), (juce::uint32) s);
        double L = 0; for (auto& c : hr) L += c.beats; if (! hr.empty() && L <= clipLen() + 1e-6) setGiro (hr);
    }
    setSeed ((juce::uint32) s); curPreset = -1; canz.azzera (false);
    juce::Random R ((juce::int64) s);
    vesti (R);
}
int Processor::spazio() const
{
    const int m = vi ("mode"), r = vi ("rit"), f = vi ("fig"); if (m == P_ARPEGGIO) return f < kPFrase0 + kFrasi0 || f >= kPFrase0 + kFrasi0 + kRade ? 0 : f < kPFrase0 + kFrasi0 + 6 ? 1 : 2;
    if (m == P_MELODIA) return r < kMRits + kHooks0 || r >= kMRits + kHScuri ? 0 : r < kMRits + kHooks0 + 4 ? 1 : 2; if (m == P_COMPO) return r < kHooks0 || r >= kHScuri ? 0 : r < kHooks0 + 4 ? 1 : 2; return r < kCRits0 ? 0 : r == kCRits0 + 1 ? 2 : 1;
}
void Processor::setSpazio (int sp)
{   // stesso giro: parte piena, rada o ricamata
    auto& Q = juce::Random::getSystemRandom(); if (sp <= 0) { if (spazio() > 0) applyStyle (0); juce::Random R (Q.nextInt64()); vesti (R); return; }
    if (vi ("mode") == P_DUEMANI) setV ("mode", (float) (sp == 1 ? P_ACCORDI : P_ARPEGGIO)); if (vi ("mode") == P_ACCORDI && sp == 2 && spazio() == 2) setV ("mode", (float) P_ARPEGGIO);
    static const std::vector<int> T[2][kPModes] = { { { 16, 18, 19, 20 }, { 16, 17, 18, 19, 20, 21 }, {}, { 13, 14, 15, 16 }, { 12 } }, { { 17 }, { 22, 23, 24, 25, 26, 27, 28, 29 }, {}, { 17, 18, 19, 20 }, { 13 } } };
    const auto& L = T[sp == 1 ? 0 : 1][vi ("mode")]; int st = L[(size_t) Q.nextInt ((int) L.size())]; if (st == vi ("style") && L.size() > 1) st = L[(size_t) ((std::find (L.begin(), L.end(), st) - L.begin() + 1) % (int) L.size())]; applyStyle (st);
    if (vi ("mode") == P_COMPO) setV ("rit", (float) (kHooks0 + (sp == 1 ? 0 : 4) + Q.nextInt (4)));
}
void Processor::vestiGenere() { apvts.state.setProperty ("pezzo", "", &undo); juce::Random R ((juce::int64) seed() * 7919 + vi ("genre")); vesti (R); }
void Processor::vesti (juce::Random& R)
{
    if (const int sp = spazio(); sp > 0) { setSpazio (sp); return; }   // rada o ricamata resta tale anche col giro nuovo
    const auto& L = genreStyles (vi ("genre"), vi ("mode"));
    applyStyle (L[(size_t) R.nextInt ((int) L.size())]);
    // a volte un'altra combinazione: ritmo o figura nuovi sullo stesso voicing
    if (R.nextFloat() < 0.2f) setV ("rit", (float) R.nextInt (vi ("mode") == P_MELODIA ? kMRits + kHooks0 : vi ("mode") == P_COMPO ? kHooks0 : vi ("mode") == P_ARPEGGIO ? kRits : kCRits0));
    if (vi ("mode") == P_ARPEGGIO && R.nextFloat() < 0.2f) { int f; do f = R.nextInt (kPFrase0 + kFrasi0); while (pfigSpecial (f)); if (f < kPFrase0 && R.nextBool()) f = kPFrase0 + R.nextInt (kFrasi0); setV ("fig", (float) f); }
}
void Processor::aCaso()
{ apvts.state.setProperty ("pezzo", "", &undo);
    auto& R = juce::Random::getSystemRandom(); undo.beginNewTransaction();
    auto rr = [&R] (float a, float b) { return a + (b - a) * R.nextFloat(); };
    if (! progLocked()) { const int g = R.nextInt (kGenres); setV ("genre", (float) g); setV ("mood", (float) R.nextInt (kMoods)); }
    const int g = vi ("genre");
    setV ("density", rr (0.3f, 0.75f)); setV ("dyn", rr (0.4f, 0.8f)); setV ("human", rr (0.2f, 0.5f));
    const bool swingy = g == RNB || g == LOFI || g == BOOMBAP || g == AFRO || g == FUNK || g == NEOSOUL || g == GOSPEL || g == GARAGE || g == AMAPIANO;
    setV ("swing", swingy ? rr (0.1f, 0.35f) : 0.0f); setV ("rest", rr (0.05f, 0.4f)); setV ("vary", rr (0.25f, 0.6f));
    if (! progLocked()) { setV ("borrow", R.nextFloat() < 0.2f ? rr (0.2f, 0.5f) : 0.0f); setV ("color", 0); }
    if (spazio() > 0) applyStyle (0); generaGiro(); if (R.nextFloat() < 0.22f) setSpazio (1 + R.nextInt (2));
    setV ("roll", juce::jlimit (0.0f, 1.0f, v ("roll") + rr (-0.05f, 0.15f))); setV ("emb", juce::jlimit (0.0f, 1.0f, v ("emb") + rr (-0.1f, 0.2f)));
    presetName = "A CASO";
}
void Processor::varia() { if (const int z = canz.sez(); z != SZ_RIT) { undo.beginNewTransaction(); canz.setVar (z, canz.var (z) + 1); return; }   // una sezione: un'altra lettura dello stesso rit
    undo.beginNewTransaction(); setSeed ((juce::uint32) (juce::Random::getSystemRandom().nextInt (0x7ffffff) | 1)); canz.setVar (SZ_RIT, canz.var (SZ_RIT) + 1); }

PSettings Processor::settings() const
{
    PSettings S;
    S.key = vi ("key"); S.scale = vi ("scale"); S.genre = vi ("genre"); S.mood = vi ("mood"); S.mode = vi ("mode");
    S.voicing = vi ("voicing"); S.lh = vi ("lh"); S.fig = vi ("fig"); S.rit = juce::jlimit (0, ritCount (S.mode) - 1, vi ("rit")); S.rot = vi ("rot");
    S.figSeq = apvts.state.getProperty ("figSeq", "B 3 2 1").toString(); S.grid = grid();
    S.bars = barsOf (vi ("bars")); { static const int pb[3] = { 1, 2, 0 }; S.perBar = pb[juce::jlimit (0, 2, vi ("perBar"))]; }
    S.color = (float) (vi ("color") - 1); S.octave = vi ("octave");
    S.density = v ("density"); S.dyn = v ("dyn"); S.human = v ("human"); S.swing = v ("swing"); S.space = v ("rest");
    S.roll = v ("roll"); S.pedal = v ("pedal"); S.emb = v ("emb"); S.dbl = v ("dbl"); S.borrow = v ("borrow"); S.vary = v ("vary"); S.inv = v ("inv");
    S.prog = prog(); S.seed = seed(); S.half = v ("half") > 0.5f;
    auto mapOf = [this] (const char* id) { std::map<int, int> m; for (auto& t : juce::StringArray::fromTokens (apvts.state.getProperty (id).toString(), ",", "")) if (t.contains (":")) m[t.upToFirstOccurrenceOf (":", false, false).getIntValue()] = t.fromFirstOccurrenceOf (":", false, false).getIntValue(); return m; };
    S.slotOv = mapOf ("slotOv"); S.slotOff = mapOf ("slotOff");
    if (hasTimeline()) S.tl = giro(); S.ref = duo.ref; { const auto pz = apvts.state.getProperty ("pezzo").toString(); S.dritto = pz.isNotEmpty() ? ! pezzoTerzinato (pz) : S.ref != nullptr && terzine (S.ref->n) < 0; } S.rel = vi ("rel"); S.relAmt = v ("relAmt") * (duo.samePiece() ? 0.35f : 1.0f);
    return S;
}
juce::String Processor::settingsKey() const
{
    const auto S = settings(); juce::String k; auto f = [] (float x) { return juce::String (juce::roundToInt (x * 1000.0f)); };
    k << S.key << "|" << S.scale << "|" << S.genre << "|" << S.mood << "|" << S.mode << "|" << S.voicing << "|" << S.lh << "|" << S.fig << "|" << S.rit << "|" << S.rot << "|" << S.figSeq << "|" << apvts.state.getProperty ("grid").toString()
      << "|" << S.bars << "|" << S.perBar << "|" << f (S.color) << "|" << S.octave << "|" << f (S.density) << "|" << f (S.dyn) << "|" << f (S.human) << "|" << f (S.swing) << "|" << f (S.space)
      << "|" << f (S.roll) << "|" << f (S.pedal) << "|" << f (S.emb) << "|" << f (S.dbl) << "|" << f (S.borrow) << "|" << f (S.vary) << "|" << f (S.inv) << "|" << (int) S.seed << "|" << apvts.state.getProperty ("prog").toString() << "|" << (int) S.half
      << "|" << apvts.state.getProperty ("slotOv").toString() << "|" << apvts.state.getProperty ("slotOff").toString() << "|" << apvts.state.getProperty ("tl").toString() << "|" << duo.key(); if (S.dritto) k << "|d";
    return k;
}
static juce::String serialize (const Part& P)
{
    juce::String s;
    for (auto& e : P.ev) s << "n" << e.beat << "," << e.len << "," << e.note << "," << e.vel << "," << e.layer << "," << e.slot << ";";
    return s;
}
static void deserialize (const juce::String& s, Part& P)
{
    P.ev.clear();
    for (auto& t : juce::StringArray::fromTokens (s, ";", ""))
    {
        if (t.isEmpty() || t[0] != 'n') continue;
        const auto v = juce::StringArray::fromTokens (t.substring (1), ",", ""); if (v.size() < 6) continue;
        Ev e; e.beat = v[0].getDoubleValue(); e.len = v[1].getDoubleValue(); e.note = juce::jlimit (0, 127, v[2].getIntValue()); e.vel = v[3].getFloatValue(); e.layer = v[4].getIntValue(); e.slot = v[5].getIntValue();
        if (e.len > 0 && e.beat >= 0) P.ev.push_back (e);
    }
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
}
void Processor::commitEdit (const Part& p)
{   // le note corrette a mano restano della sezione che si vede
    undo.beginNewTransaction();
    Part q = p; fixSamePitch (q);
    const int z = canz.sez(); const bool rit = z == SZ_RIT;
    apvts.state.setProperty (rit ? juce::String ("editKey") : canz.id ("editKey", z), rit ? settingsKey() : canz.key (z), &undo); apvts.state.setProperty (rit ? juce::String ("edit") : canz.id ("edit", z), serialize (q), &undo);
    auto np2 = std::make_shared<Part> (q); std::atomic_store (&partPtr, std::shared_ptr<const Part> (np2)); if (rit) std::atomic_store (&mainPtr, std::shared_ptr<const Part> (np2));
}
void Processor::clearEdit() { undo.beginNewTransaction(); const int z = canz.sez(); apvts.state.setProperty (z == SZ_RIT ? juce::String ("edit") : canz.id ("edit", z), "", &undo); }
juce::String Processor::testo (const Part& p) const { return serialize (p); }
void Processor::leggi (const juce::String& t, Part& p) const { deserialize (t, p); }
void Processor::regenerate()
{
    duo.sync();
    auto S = settings(); S.bpm = uiBpm.load();
    auto p = std::make_shared<Part> (generatePiano (S));
    if (mainEdited()) deserialize (apvts.state.getProperty ("edit").toString(), *p);
    std::atomic_store (&mainPtr, std::shared_ptr<const Part> (p)); canz.prepara();
    if (canz.sez() == SZ_RIT && canz.var (SZ_RIT) == 0) std::atomic_store (&partPtr, std::shared_ptr<const Part> (p)); else std::atomic_store (&partPtr, std::shared_ptr<const Part> (std::make_shared<Part> (canz.sezione (canz.sez(), 0))));
    canz.costruisciTutta(); duo.regenerated();
}
void Processor::prepareToPlay (double s, int) { sr = s; syn.prepare (sr); acts.reserve (4096); np = 0; lastEnd = -1; ownPpq = 0; for (auto& x : sounding) x = false; }

Part Processor::sezBase (const Cells& g, int bars) const { auto S = settings(); S.ref = nullptr; S.bpm = uiBpm.load(); if (bars > 0) { S.tl = g; S.slotOv.clear(); S.slotOff.clear(); S.bars = bars; } return generatePiano (S, false); }
void Processor::sezFeel (Part& p) const { auto S = settings(); S.ref = nullptr; S.bpm = uiBpm.load(); fixSamePitch (p); pianoFeel (p, S); }
bool Processor::sezPlace (Ev&) const { return true; }
bool Processor::sezCanto() const { return vi ("mode") == P_MELODIA || vi ("mode") == P_COMPO; }
int Processor::sezWho() const { return W_PIANO; }
void Processor::sezRange (int& lo, int& hi) const { const int o = 12 * vi ("octave"); lo = 57 + o; hi = 91 + o; }
juce::String Processor::clipName() const
{
    const auto S = settings();
    const juce::String sz = expo != nullptr ? "CANZONE " : canz.sez() == SZ_RIT && canz.var (SZ_RIT) == 0 ? "" : juce::String (sezName (canz.sez())) + " "; return sz + juce::String ("Piano ") + juce::String (noteName (S.key)).replace ("#", " diesis") + (isMinorScale (S.scale) ? " min " : " ") + pmodeName (S.mode) + " " + genreName (S.genre) + " " + pvoiceName (S.voicing) + " " + (S.mode == P_ARPEGGIO && pfigFrase (S.fig) ? juce::String (pfigOf (S.fig).name) : ritName (S.mode, S.rit));
}
static bool handOk (const Ev& e, int hand) { return hand < 0 || (hand == 0 ? e.layer == 0 : hand == 2 ? e.layer == 2 : e.layer != 0); }
juce::File Processor::exportCanzone (bool wav, int cosa)
{
    canz.serve = true; canz.costruisciTutta(); const auto T = canz.tutta(); expo = T != nullptr ? std::shared_ptr<const Part> (T, &T->part) : nullptr;
    const auto f = expo == nullptr ? juce::File() : wav ? exportWav (cosa == -2 ? -1 : cosa) : exportMidi (cosa); expo.reset(); canz.serve = false; canz.costruisciTutta(); return f;
}
juce::File Processor::exportMidi (int hd)
{
    auto P = outPart(); const double T = 960;
    juce::MidiFile mf; mf.setTicksPerQuarterNote ((int) T);
    juce::MidiMessageSequence meta;
    meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (40.0, uiBpm.load()))), 0);
    meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0); meta.addEvent (duo.midiMeta(), 0); mf.addTrack (meta);
    static const char* hn[3] = { " SX", " DX", " MELODIA" };
    const juce::String nm = clipName() + (hd >= 0 ? juce::String (hn[hd]) : juce::String());
    juce::MidiMessageSequence seq; seq.addEvent (juce::MidiMessage::textMetaEvent (3, nm), 0);
    for (auto& e : P->ev)
    {
        if (! handOk (e, hd)) continue;
        seq.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (e.vel * 127))), e.beat * T);
        seq.addEvent (juce::MidiMessage::noteOff (1, e.note), juce::jmax (e.beat * T + 6, (e.beat + e.len) * T));
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), P->len() * T);
    seq.updateMatchedPairs(); seq.sort(); mf.addTrack (seq);
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Piano"); dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (nm + " " + juce::String ((int) (seed() % 1000)) + ".mid"));
    f.deleteFile(); juce::FileOutputStream os (f); if (os.openedOk()) { mf.writeTo (os); os.flush(); }
    return f;
}
juce::File Processor::exportWav (int hd)
{
    struct PH : juce::AudioPlayHead { double ppq = 0, bpm = 120; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (true); p.setPpqPosition (ppq); p.setBpm (bpm); return p; } };
    juce::MemoryBlock st; getStateInformation (st);
    Processor q; q.duo.linkOut = false; q.setStateInformation (st.getData(), (int) st.getSize()); q.stopTimer();
    q.apvts.state.setProperty ("canzone", false, nullptr); q.canz.costruisciTutta(); std::atomic_store (&q.partPtr, outPart()); q.soloHand = hd;
    for (auto id : { "listen", "live" }) if (auto* p = q.apvts.getParameter (id)) p->setValueNotifyingHost (1.0f); q.setV ("keys", 0);
    if (auto* p = q.apvts.getParameter ("midiOut")) p->setValueNotifyingHost (0.0f);
    const double wsr = 48000; const int blk = 1024; PH ph; ph.bpm = juce::jmax (40.0, uiBpm.load()); q.setPlayHead (&ph); q.prepareToPlay (wsr, blk);
    const double L = outPart()->len(); const int total = (int) (L * 60.0 / ph.bpm * wsr + wsr * 3.5);
    juce::AudioBuffer<float> outB (2, total); outB.clear(); juce::AudioBuffer<float> b (2, blk);
    for (int s = 0; s < total; s += blk)
    {
        const int n = juce::jmin (blk, total - s); ph.ppq = s / wsr * ph.bpm / 60.0;
        juce::AudioBuffer<float> bb (b.getArrayOfWritePointers(), 2, n); juce::MidiBuffer m;
        if (ph.ppq >= L) { ph.ppq = L - 1e-6; if (auto* p = q.apvts.getParameter ("live")) p->setValueNotifyingHost (0.0f); }
        q.processBlock (bb, m);
        for (int ch = 0; ch < 2; ++ch) outB.copyFrom (ch, s, bb, ch, 0, n);
    }
    q.setPlayHead (nullptr);
    const float pk = outB.getMagnitude (0, total); if (pk > 0.98f) outB.applyGain (0.98f / pk);
    static const char* hn[3] = { " SX", " DX", " MELODIA" };
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Piano"); dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (clipName() + (hd >= 0 ? juce::String (hn[hd]) : juce::String()) + " " + psoundName (vi ("sound")) + " " + juce::String (juce::roundToInt (ph.bpm)) + " bpm.wav"));
    f.deleteFile();
    juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
    if (os != nullptr) if (auto* w = wav.createWriterFor (os.get(), wsr, 2, 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> ww (w); ww->writeFromAudioSampleBuffer (outB, 0, total); }
    return f;
}

void Processor::keyPress (const Part& P, int note, float vel, int at)
{   // le due mani come le ha scritte il giro: basso della sinistra e l'accordo della destra, senza la melodia
    gtr::KeyChords K; K.find (P); const bool black = gtr::KeyChords::white (note) < 0; int s = black ? kq.last : K.slotFor (note); if (black && s < 0 && K.n > 0) s = K.slot[0]; if (s < 0) return; kq.release (at); kq.held = note; kq.last = s; uiKeySlot = s;
    int lo = 999, lo2 = -1; bool R[128] {}; int nR = 0; double t0 = 1e9, tl = 1e9; auto inChord = [&] (int nn) { for (int pc : P.chords[(size_t) s].tones) if ((nn % 12) == ((pc % 12) + 12) % 12) return true; return false; };
    for (auto& e : P.ev) if (e.slot == s && e.layer == 0 && inChord (e.note) && (e.beat < tl - 0.05 || (e.beat < tl + 0.05 && e.note < lo))) { tl = juce::jmin (tl, e.beat); lo = e.note; } else if (e.slot == s && e.layer == 1) t0 = juce::jmin (t0, e.beat);
    for (auto& e : P.ev) if (e.slot == s && e.layer == 0 && e.note >= lo + 7 && e.note <= lo + 12 && inChord (e.note)) lo2 = juce::jmax (lo2, e.note);
    for (int pass = 0; pass < 2 && nR < 3; ++pass) for (auto& e : P.ev) if (e.slot == s && e.layer == 1 && (pass == 1 || e.beat < t0 + 0.12) && inChord (e.note) && ! R[juce::jlimit (0, 127, e.note)] && nR < 4) { bool pc = false; for (int q = 0; q < 128; ++q) pc |= R[q] && q % 12 == e.note % 12; if (pc) continue; R[juce::jlimit (0, 127, e.note)] = true; ++nR; }
    if (nR < 3) for (int pc : P.chords[(size_t) s].tones) { if (nR >= 4) break; int q = 60 + ((pc % 12) + 12) % 12; if (q > 67) q -= 12; bool has = false; for (int z = 0; z < 128; ++z) has |= R[z] && z % 12 == q % 12; if (! has) { R[q] = true; ++nR; } }
    if (lo == 999) { lo = 36 + ((P.chords[(size_t) s].root % 12) + 12) % 12; } int ns[8], m = 0; ns[m++] = lo; if (lo2 > lo && ! R[lo2]) ns[m++] = lo2; for (int q = 0; q < 128 && m < 8; ++q) if (R[q] && q != lo) ns[m++] = q;
    const float ms = black ? 62.0f - 22.0f * vel : 1.5f + 16.0f * v ("roll"); for (int i = 0; i < m; ++i) { const int in = at + (int) (ms * 0.001f * sr * i); kq.add (in, 0, ns[i], 0, juce::jlimit (0.05f, 1.0f, vel * (i == 0 ? 0.92f : i == m - 1 ? 1.0f : 0.84f))); if (kq.nr < (int) kq.ring.size()) { kq.ring[(size_t) kq.nr] = ns[i]; kq.ringStr[(size_t) kq.nr++] = 0; } }
}
void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear(); const int N = buffer.getNumSamples(); if (N <= 0) return;
    syn.sound = vi ("sound"); syn.tone = v ("tone"); syn.room = v ("room"); syn.body = v ("body");
    syn.vol = v ("listen") > 0.5f ? juce::Decibels::decibelsToGain (v ("vol"), -36.0f) : 0.0f;
    const bool midiOn = v ("midiOut") > 0.5f, live = v ("live") > 0.5f;
    acts.clear(); out.clear(); const bool keys = v ("keys") > 0.5f; if (! keys && kq.nr > 0) { kq.release (0); kq.held = -1; uiKeySlot = -1; } const auto kPart = keys ? part() : nullptr;
    // ingresso MIDI: il piano suona anche quello che arriva (con il pedale di sustain)
    for (const auto m : midi)
    {
        const auto& msg = m.getMessage(); const int at = juce::jlimit (0, N - 1, m.samplePosition);
        if (keys && kPart != nullptr && msg.isNoteOnOrOff()) { if (msg.isNoteOn()) keyPress (*kPart, msg.getNoteNumber(), msg.getFloatVelocity(), at); else if (msg.getNoteNumber() == kq.held) { kq.release (at); kq.held = -1; uiKeySlot = -1; } }
        else if (msg.isNoteOn()) acts.push_back ({ at, 0, msg.getNoteNumber(), msg.getFloatVelocity() });
        else if (msg.isNoteOff()) acts.push_back ({ at, 1, msg.getNoteNumber(), 0 });
        else if (msg.isSustainPedalOn()) acts.push_back ({ at, 2, 1, 0 });
        else if (msg.isSustainPedalOff()) acts.push_back ({ at, 2, 0, 0 });
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) acts.push_back ({ at, 3, 0, 0 });
        if (midiOn && (msg.isController())) out.addEvent (msg, at);
    }
    midi.clear();
    kq.run (N, [&] (gtr::KeyQ::E& x) { acts.push_back ({ x.in, x.type, x.note, x.vel }); if (x.type == 0) out.addEvent (juce::MidiMessage::noteOn (1, x.note, x.vel), x.in); else out.addEvent (juce::MidiMessage::noteOff (1, x.note), x.in); });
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
        np = 0; out.addEvent (juce::MidiMessage::allNotesOff (1), at); acts.push_back ({ at, 3, 0, 0 });
    };
    if (allOffReq.exchange (false)) flushAll (0);
    if (! ((playing || preview) && live)) { if (lastEnd >= 0) flushAll (0); lastEnd = -1; uiPlaying = false; uiBeat = -1; uiSlot = -1; }
    else
    {
        if (lastEnd >= 0 && (p0 < lastEnd - 0.01 || p0 > lastEnd + 0.25)) flushAll (0);
        lastEnd = p1;
        const auto TT = canz.attiva.load() ? canz.tutta() : nullptr; const bool cz = TT != nullptr && TT->part.bars > 0; auto P = cz ? std::shared_ptr<const Part> (TT, &TT->part) : part(); const double L = P->len();
        uiPlaying = true; uiBeat = std::fmod (juce::jmax (0.0, p0), L);
        { int sl = 0; for (int i = 0; i < (int) P->chordAt.size(); ++i) if (uiBeat.load() + 1e-6 >= P->chordAt[(size_t) i]) sl = i; uiSlot = P->chordAt.empty() ? -1 : sl; }
        const long k0 = cz ? 0 : (long) std::floor (p0 / L) - 1, k1 = cz ? 0 : (long) std::floor (p1 / L) + 1; canz.dove (TT.get(), juce::jmax (0.0, p0)); if (cz) { uiBeat = canz.uiSez.load() == canz.uiVista.load() ? canz.uiQui.load() : -1.0; uiSlot = -1; }
        for (int pass = 0; pass < 2; ++pass)
            for (long k = k0; k <= k1; ++k)
            {
                const double off = (double) k * L;
                for (auto& e : P->ev)
                {
                    if (! handOk (e, soloHand)) continue;
                    if (pass == 0)
                    {
                        const double t = off + e.beat + e.len; if (! inBlk (t)) continue;
                        for (int i = 0; i < np; ++i) if (pend[(size_t) i].note == e.note) { pend[(size_t) i] = pend[(size_t) --np]; break; }
                        out.addEvent (juce::MidiMessage::noteOff (1, e.note), atOf (t)); acts.push_back ({ atOf (t), 1, e.note, 0 });
                    }
                    else
                    {
                        const double t = off + e.beat; if (! inBlk (t)) continue;
                        out.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (e.vel * 127))), atOf (t));
                        acts.push_back ({ atOf (t), 0, e.note, e.vel });
                        if (np < (int) pend.size()) pend[(size_t) np++] = { t + e.len, e.note };
                    }
                }
            }
    }
    std::stable_sort (acts.begin(), acts.end(), [] (const Act& a, const Act& b) { static const int pr[4] = { 2, 0, 1, 1 }; return a.at != b.at ? a.at < b.at : pr[a.type] < pr[b.type]; });
    float* Lp = buffer.getWritePointer (0); float* Rp = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : Lp;
    int cur = 0;
    std::vector<float> tmpR; if (Rp == Lp) tmpR.resize ((size_t) N);
    float* Rr = Rp == Lp ? tmpR.data() : Rp;
    auto renderTo = [&] (int to) { if (to > cur) { syn.render (Lp + cur, Rr + cur, to - cur); cur = to; } };
    for (auto& a : acts)
    {
        renderTo (a.at);
        if (a.type == 0) { syn.noteOn (a.note, a.vel); sounding[(size_t) juce::jlimit (0, 127, a.note)] = true; }
        else if (a.type == 1) { syn.noteOff (a.note); sounding[(size_t) juce::jlimit (0, 127, a.note)] = false; }
        else if (a.type == 2) syn.setPedal (a.note != 0);
        else { syn.allOff(); for (auto& s : sounding) s = false; }
    }
    renderTo (N);
    if (Rp == Lp) for (int i = 0; i < N; ++i) Lp[i] = 0.5f * (Lp[i] + Rr[i]);
    if (midiOn) midi.swapWith (out);
}

bool Processor::loadPiece (const juce::String& n) { const int i = pieceIndex (presets(), n); if (i < 0) return false; loadPreset (i); return true; }
void Processor::loadPreset (int i)
{
    const auto& P = presets(); i = juce::jlimit (0, (int) P.size() - 1, i);
    undo.beginNewTransaction(); const bool lk = lockOn(); auto hold = std::make_unique<Duo<Processor>::Keep> (*this, progLocked());
    static const juce::StringArray keep { "vol", "listen", "live", "keys", "midiOut", "play", "rel", "relAmt" };
    for (auto* prm : getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm)) if (! keep.contains (rp->getParameterID())) rp->setValueNotifyingHost (rp->getDefaultValue());
    float style = 0;
    for (auto& kv : P[(size_t) i].p) { if (juce::String (kv.first) == "style") style = kv.second; if (auto* rp = apvts.getParameter (kv.first)) rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second)); }
    applyStyle ((int) style);
    static const juce::StringArray over { "voicing", "rit", "fig", "lh", "roll", "pedal", "emb", "dbl", "inv" };   // il preset vince sullo stile
    for (auto& kv : P[(size_t) i].p) if (over.contains (kv.first)) setV (kv.first, kv.second);
    if (! P[(size_t) i].prog.empty()) setProg (P[(size_t) i].prog); if (*P[(size_t) i].tl) setGiro (P[(size_t) i].prog.empty() ? songCells (P[(size_t) i].tl) : parseTl (P[(size_t) i].tl)); setSeed (P[(size_t) i].prog.empty() ? i * 37 + 11 : 1); setProgLocked (lk);
    apvts.state.setProperty ("slotOv", "", &undo); apvts.state.setProperty ("slotOff", "", &undo); hold.reset();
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
    presetName = f.getFileNameWithoutExtension(); curPreset = -1; regenerate();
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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new pno::Processor(); }
