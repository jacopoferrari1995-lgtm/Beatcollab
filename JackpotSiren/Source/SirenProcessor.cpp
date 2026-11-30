#include "SirenProcessor.h"
#include "SirenEditor.h"

namespace jsir
{
const std::vector<Preset>& presets()
{
    using V = std::vector<std::pair<juce::String, float>>;
    auto P = [] (int type, int len, float range, float tone, float noise, float drive, float width, float echo, float space) {
        return V { { "type", (float) type }, { "len", (float) len }, { "range", range }, { "tone", tone }, { "noise", noise }, { "drive", drive }, { "width", width }, { "echo", echo }, { "space", space } }; };
    static const std::vector<Preset> p = {
        { "INIT", "BASE", {}, "Riser di 2 battute. Suona una nota: il riser arriva su quella nota alla fine." },
        { "RISER 4 BATTUTE", "RISER", P (0, 3, 24, 0.6f, 0.4f, 0.2f, 0.8f, 0.0f, 0.35f), "Sale di due ottave in 4 battute con rumore che cresce: prima del drop." },
        { "RISER CORTO", "RISER", P (0, 1, 12, 0.7f, 0.3f, 0.25f, 0.7f, 0.0f, 0.2f), "Un'ottava in una battuta: per i piccoli passaggi." },
        { "RISER ACIDO", "RISER", P (0, 2, 36, 0.9f, 0.2f, 0.6f, 0.6f, 0.2f, 0.25f), "Tre ottave, distorto e brillante: tensione cyber." },
        { "CADUTA", "CADUTA", P (1, 2, 24, 0.5f, 0.4f, 0.2f, 0.8f, 0.1f, 0.45f), "Dopo il drop: scende di due ottave in 2 battute." },
        { "CADUTA LUNGA", "CADUTA", P (1, 3, 36, 0.4f, 0.5f, 0.1f, 1.0f, 0.2f, 0.6f), "Discesa lunghissima e larga: per gli outro." },
        { "SIRENA", "SIRENA", P (2, 2, 14, 0.6f, 0.1f, 0.35f, 0.5f, 0.1f, 0.35f), "Sirena che sale e scende a tempo." },
        { "SIRENA DRILL", "SIRENA", P (2, 3, 10, 0.4f, 0.0f, 0.55f, 0.4f, 0.3f, 0.4f), "Sirena scura e saturata con eco: la classica drill." },
        { "ALLARME", "ALLARME", P (3, 2, 21, 0.7f, 0.0f, 0.3f, 0.3f, 0.0f, 0.25f), "Due toni alternati a 1/8: allarme del sistema." },
        { "ALLARME LONTANO", "ALLARME", P (3, 3, 15, 0.3f, 0.1f, 0.1f, 0.8f, 0.4f, 0.75f), "L'allarme che suona dall'altra parte della citta'." },
        { "IMPATTO", "IMPATTO", P (4, 1, 24, 0.5f, 0.5f, 0.3f, 0.7f, 0.0f, 0.55f), "Colpo intonato con coda: sul primo battito del drop." },
        { "IMPATTO SECCO", "IMPATTO", P (4, 0, 24, 0.7f, 0.6f, 0.5f, 0.5f, 0.0f, 0.15f), "Colpo corto e duro, poca coda." },
        { "BOOM CINEMA", "IMPATTO", P (4, 3, 24, 0.3f, 0.7f, 0.2f, 1.0f, 0.2f, 0.85f), "Boom enorme con una coda che non finisce: per le intro." },
        { "SWEEP", "SWEEP", P (5, 2, 24, 0.6f, 1.0f, 0.0f, 1.0f, 0.0f, 0.35f), "Rumore che sale in 2 battute: il classico white noise riser." },
        { "SWEEP CORTO", "SWEEP", P (5, 0, 24, 0.8f, 1.0f, 0.1f, 1.0f, 0.15f, 0.2f), "Mezza battuta di rumore che sale: prima di ogni ritornello." },
        { "REVERSE", "REVERSE", P (6, 1, 24, 0.6f, 0.5f, 0.1f, 0.9f, 0.0f, 0.4f), "Risucchio al contrario che arriva sulla fine della battuta." },
        { "REVERSE LUNGO", "REVERSE", P (6, 2, 24, 0.4f, 0.7f, 0.1f, 1.0f, 0.2f, 0.6f), "Risucchio di due battute, largo e lungo." },
        { "DROP 808", "DROP 808", P (7, 1, 24, 0.5f, 0.0f, 0.35f, 0.0f, 0.0f, 0.0f), "808 che cade di due ottave in una battuta: per i cambi." },
        { "DROP 808 LUNGO", "DROP 808", P (7, 2, 12, 0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 0.1f), "808 che scende di un'ottava in 2 battute, saturo." },
    };
    return p;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    StringArray tn; for (int i = 0; i < kTypes; ++i) tn.add (typeName (i));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "type", 1 }, "Tipo", tn, 0));
    StringArray ln; for (int i = 0; i < 6; ++i) ln.add (lenName (i));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "len", 1 }, "Lunghezza", ln, 2));
    auto F = [&l] (const char* id, const char* n, NormalisableRange<float> r, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, n, r, d)); };
    F ("range", "Escursione", { 0, 36, 1 }, 24); F ("tone", "Tono", { 0, 1 }, 0.5f); F ("noise", "Rumore", { 0, 1 }, 0.3f); F ("drive", "Drive", { 0, 1 }, 0.2f);
    F ("width", "Larghezza", { 0, 1 }, 0.6f); F ("echo", "Eco", { 0, 1 }, 0); F ("space", "Spazio", { 0, 1 }, 0.3f); F ("level", "Volume", { -24, 6, 0.01f }, 0);
    StringArray kn; for (auto* n : { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" }) kn.add (n);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Nota di prova", kn, 0));
    return l;
}
Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "PARAMS", layout()) {}
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
void Processor::prepareToPlay (double s, int mb) { eng.prepare (s, juce::jmax (mb, 32)); }
Settings Processor::settings() const
{
    Settings S; S.type = juce::roundToInt (value ("type")); S.len = juce::roundToInt (value ("len")); S.range = value ("range"); S.tone = value ("tone");
    S.noise = value ("noise"); S.drive = value ("drive"); S.width = value ("width"); S.echo = value ("echo"); S.space = value ("space"); S.levelDb = value ("level"); S.bpm = hostBpm;
    return S;
}
void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = b.getNumSamples(); if (n == 0) return;
    b.clear();
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto bpm = pos->getBpm()) if (*bpm > 20 && *bpm < 400) hostBpm = *bpm;
    const auto S = settings();
    if (const int pv = preview.exchange (-1); pv >= 0) eng.noteOn (pv, 0.9f, S);
    int last = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage(); const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > last) { eng.render (b.getWritePointer (0, last), b.getWritePointer (1, last), at - last, S); last = at; }
        if (m.isNoteOn()) eng.noteOn (m.getNoteNumber(), 0.35f + 0.65f * m.getFloatVelocity(), S);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) eng.allOff();
    }
    if (n > last) eng.render (b.getWritePointer (0, last), b.getWritePointer (1, last), n - last, S);
    uiOut.store (juce::jmax (b.getMagnitude (0, 0, n), uiOut.load() * 0.8f));
}
void Processor::loadPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) presets().size())) return;
    undo.beginNewTransaction();
    for (auto& id : allIds()) if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue());
    for (auto& kv : presets()[(size_t) i].v) setP (kv.first, kv.second);
    preset = i; userName.clear();
}
bool Processor::saveUserPreset (const juce::String& name)
{
    juce::XmlElement x ("SIRENPRESET"); x.setAttribute ("name", name);
    for (auto& id : allIds()) x.setAttribute (id, value (id));
    const bool ok = x.writeTo (presetFolder().getChildFile (juce::File::createLegalFileName (name) + ".siren"));
    if (ok) userName = name;
    return ok;
}
bool Processor::loadUserPreset (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("SIRENPRESET")) return false;
    undo.beginNewTransaction();
    for (auto& id : allIds()) if (x->hasAttribute (id)) setP (id, (float) x->getDoubleAttribute (id));
    userName = x->getStringAttribute ("name", f.getFileNameWithoutExtension());
    return true;
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto st = apvts.copyState(); std::unique_ptr<juce::XmlElement> x (st.createXml());
    x->setAttribute ("preset", preset); x->setAttribute ("user", userName); copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> x (getXmlFromBinary (data, size));
    if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return;
    preset = x->getIntAttribute ("preset", 0); userName = x->getStringAttribute ("user");
    apvts.replaceState (juce::ValueTree::fromXml (*x));
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new jsir::Processor(); }
