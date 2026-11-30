#include "HoloProcessor.h"
#include "HoloEditor.h"

namespace jholo
{
const std::vector<Preset>& presets()
{
    using V = std::vector<std::pair<juce::String, float>>;
    auto P = [] (float amount, int mode, float az, float el, float dist, float size, int speed, float dop, float room) {
        return V { { "amount", amount }, { "mode", (float) mode }, { "azim", az }, { "elev", el }, { "dist", dist }, { "size", size }, { "speed", (float) speed }, { "doppler", dop }, { "room", room } }; };
    static const std::vector<Preset> p = {
        { "INIT", "BASE", {}, "Proiettore spento: l'audio passa identico. Alza OLOGRAMMA per mandarlo nello spazio." },
        // fermi
        { "DIETRO LA SPALLA", "FERMO", P (1, 0, 140, 5, 0.15f, 0.5f, 2, 0.2f, 0.15f), "L'ad-lib ti sussurra da dietro, a destra." },
        { "SOPRA LA TESTA", "FERMO", P (1, 0, 0, 70, 0.3f, 0.5f, 2, 0.2f, 0.25f), "Arriva dall'alto: per le voci 'divine'." },
        { "ALL'ORECCHIO", "FERMO", P (1, 0, -85, 0, 0.0f, 0.5f, 2, 0.1f, 0.05f), "Vicinissimo all'orecchio sinistro: intimo e strano in cuffia." },
        { "IN FONDO ALLA SALA", "FERMO", P (1, 0, 10, 10, 0.9f, 0.5f, 2, 0.3f, 0.6f), "Lontano davanti a te, con la sala: l'ad-lib dal pubblico." },
        // movimento
        { "ORBITA LENTA", "ORBITA", P (1, 1, 0, 10, 0.3f, 1.0f, 4, 0.3f, 0.25f), "Gira intorno alla testa ogni 4 battute." },
        { "ORBITA TRAP", "ORBITA", P (1, 1, 0, 0, 0.2f, 1.0f, 2, 0.35f, 0.2f), "Un giro a battuta: l'ad-lib ti gira intorno a tempo." },
        { "SEMICERCHIO", "ORBITA", P (1, 1, 0, 15, 0.35f, 0.5f, 3, 0.25f, 0.3f), "Va avanti e indietro su mezzo cerchio davanti a te." },
        { "PASSAGGIO VELOCE", "PASSAGGIO", P (1, 2, 0, 0, 0.1f, 0.6f, 1, 0.8f, 0.15f), "Ti sfreccia davanti ogni mezza battuta, col doppler." },
        { "MOTO IN STRADA", "PASSAGGIO", P (1, 2, 0, -10, 0.5f, 1.0f, 3, 1.0f, 0.35f), "Passa da sinistra a destra in due battute, doppler pieno." },
        { "SALTI", "SALTO", P (1, 3, 0, 10, 0.3f, 0.8f, 2, 0.2f, 0.25f), "Ogni ad-lib arriva da un punto diverso." },
        { "SALTI DIETRO", "SALTO", P (1, 3, 180, 0, 0.35f, 0.5f, 2, 0.2f, 0.3f), "Ogni ad-lib salta, ma sempre dietro di te." },
        { "SPIRALE", "SPIRALE", P (1, 4, 0, 10, 0.35f, 0.8f, 3, 0.3f, 0.3f), "Gira e sale, poi scende: vortice." },
        { "VORTICE STRETTO", "SPIRALE", P (1, 4, 0, 0, 0.0f, 1.0f, 1, 0.4f, 0.1f), "Spirale veloce vicinissima alla testa." },
        { "PENDOLO", "PENDOLO", P (1, 5, 0, 0, 0.25f, 1.0f, 2, 0.2f, 0.2f), "Da destra a sinistra e ritorno, a battuta." },
        { "PENDOLO LARGO", "PENDOLO", P (1, 5, 0, 20, 0.6f, 1.0f, 4, 0.3f, 0.45f), "Pendolo lento e lontano, con la stanza." },
        { "OLOGRAMMA LEGGERO", "MIX", P (0.5f, 1, 0, 10, 0.25f, 0.4f, 3, 0.15f, 0.2f), "Meta' ologramma: l'ad-lib si muove poco intorno al centro." },
    };
    return p;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto F = [&l] (const char* id, const char* n, NormalisableRange<float> r, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, n, r, d)); };
    F ("amount", "Ologramma", { 0, 1 }, 0);   // a zero l'audio passa identico
    StringArray mn; for (int i = 0; i < kModes; ++i) mn.add (modeName (i));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Modo", mn, 0));
    F ("azim", "Azimut", { -180, 180, 0.1f }, 0); F ("elev", "Elevazione", { -45, 90, 0.1f }, 0); F ("dist", "Distanza", { 0, 1 }, 0.3f); F ("size", "Ampiezza", { 0, 1 }, 0.7f);
    StringArray sp; for (int i = 0; i < 6; ++i) sp.add (speedName (i));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "speed", 1 }, "Velocita'", sp, 2));
    F ("doppler", "Doppler", { 0, 1 }, 0.3f); F ("room", "Stanza", { 0, 1 }, 0.3f); F ("out", "Uscita", { -18, 6, 0.01f }, 0);
    return l;
}
Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "PARAMS", layout()) {}
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet();
    return o == juce::AudioChannelSet::stereo() && (i == o || i == juce::AudioChannelSet::mono());
}
void Processor::prepareToPlay (double s, int mb) { eng.prepare (s, juce::jmax (mb, 32)); }
Settings Processor::settings() const
{
    Settings S; S.amount = value ("amount"); S.mode = juce::roundToInt (value ("mode")); S.azim = value ("azim"); S.elev = value ("elev"); S.dist = value ("dist");
    S.size = value ("size"); S.speed = juce::roundToInt (value ("speed")); S.doppler = value ("doppler"); S.room = value ("room"); S.outDb = value ("out");
    S.bpm = hostBpm; S.ppq = hostPpq; S.playing = hostPlaying;
    return S;
}
void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = b.getNumSamples(); if (n == 0) return;
    if (getTotalNumInputChannels() == 1) b.copyFrom (1, 0, b, 0, 0, n);
    uiIn.store (juce::jmax (b.getMagnitude (0, 0, n), uiIn.load() * 0.8f));
    hostPlaying = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition())
    {
        if (auto bpm = pos->getBpm()) if (*bpm > 20 && *bpm < 400) hostBpm = *bpm;
        if (auto q = pos->getPpqPosition()) { hostPpq = *q; hostPlaying = pos->getIsPlaying(); }
    }
    eng.process (b.getWritePointer (0), b.getWritePointer (1), n, settings());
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
    juce::XmlElement x ("HOLOPRESET"); x.setAttribute ("name", name);
    for (auto& id : allIds()) x.setAttribute (id, value (id));
    const bool ok = x.writeTo (presetFolder().getChildFile (juce::File::createLegalFileName (name) + ".hologram"));
    if (ok) userName = name;
    return ok;
}
bool Processor::loadUserPreset (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("HOLOPRESET")) return false;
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
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new jholo::Processor(); }
