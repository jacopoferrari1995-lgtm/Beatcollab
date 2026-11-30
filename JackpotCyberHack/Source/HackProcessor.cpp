#include "HackProcessor.h"
#include "HackEditor.h"

namespace jhack
{
const std::vector<Preset>& presets()
{
    using V = std::vector<std::pair<juce::String, float>>;
    // pattern scritti come stringa di 16 caratteri: . nessuno, s stutter, r ripeti, v reverse, c crush, g giu', x stop, t gate, f filtro
    auto P = [] (const char* pat, int grid = 0, float bits = 0.6f, float mix = 1)
    {
        V v; const juce::String s (pat);
        for (int i = 0; i < kSteps; ++i)
        {
            const auto ch = s[i]; int e = 0;
            switch (ch) { case 's': e = 1; break; case 'r': e = 2; break; case 'v': e = 3; break; case 'c': e = 4; break; case 'g': e = 5; break; case 'x': e = 6; break; case 't': e = 7; break; case 'f': e = 8; break; default: e = 0; }
            v.push_back ({ "s" + juce::String (i), (float) e });
        }
        v.push_back ({ "grid", (float) grid }); v.push_back ({ "bits", bits }); v.push_back ({ "mix", mix });
        return v;
    };
    static const std::vector<Preset> p = {
        { "INIT", "BASE", {}, "Nessun nodo violato: l'audio passa identico. Scegli un exploit a destra e clicca i nodi, o lancia BRUTE FORCE." },
        { "FINE BATTUTA", "FILL", P ("............ssss"), "Stutter sull'ultimo quarto della battuta: il fill classico." },
        { "STOP FINALE", "FILL", P ("..............xx"), "Il nastro si ferma sugli ultimi due sedicesimi." },
        { "RIAVVOLGI", "FILL", P ("............vvvv"), "Ultimo quarto al contrario: risucchio prima della battuta dopo." },
        { "SCALINO GIU'", "FILL", P ("........gggggggg"), "Seconda meta' della battuta un'ottava sotto." },
        { "CHIUSURA", "FILL", P ("........ffffffff"), "Filtro che si chiude nella seconda meta'." },
        { "TRAP ROLL", "RITMO", P ("...s...s...s.sss"), "Stutter sparsi come i roll degli hi-hat." },
        { "DRILL STOP", "RITMO", P ("......x.......xx"), "Stop secchi sul terzo battito e alla fine: per la drill." },
        { "GATE A RAFFICA", "RITMO", P ("tttttttttttttttt"), "Tutto tagliato a 1/64: effetto trance su qualsiasi cosa." },
        { "MEZZO GATE", "RITMO", P ("....tttt....tttt"), "Gate sul secondo e quarto battito." },
        { "ECO DI SISTEMA", "RITMO", P ("....r.......r..."), "Ripete il nodo prima sul secondo e sul quarto battito." },
        { "CORRUZIONE", "GLITCH", P ("..c...c...c.cccc", 0, 0.75f), "Crush a sorpresa e in fondo alla battuta." },
        { "VIRUS", "GLITCH", P (".s.v..c..g.x.t.f", 0, 0.7f), "Un exploit diverso ogni due sedicesimi: caos controllato." },
        { "SISTEMA IN CRASH", "GLITCH", P ("ssvvccggxxttffrr", 0, 0.8f), "Tutto violato: per le transizioni pesanti." },
        { "FIREWALL ROTTO", "GLITCH", P ("....c.v.....s.x.", 1, 0.65f), "Su due battute (ottavi): glitch sparsi e lenti." },
        { "LENTO", "LUNGO", P ("........ggggxxxx", 1), "Su due battute: meta' velocita' e poi stop." },
        { "BACKDOOR", "LUNGO", P ("rrrrrrrrvvvvvvvv", 1, 0.6f, 0.7f), "Ripete e poi al contrario, mischiato al dritto." },
    };
    return p;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    StringArray ex; for (int i = 0; i < kExploits; ++i) ex.add (exploitName (i));
    for (int i = 0; i < kSteps; ++i) l.add (std::make_unique<AudioParameterChoice> (ParameterID { "s" + String (i), 1 }, "Nodo " + String (i + 1), ex, 0));   // nodi vuoti: passa identico
    auto F = [&l] (const char* id, const char* n, NormalisableRange<float> r, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, n, r, d)); };
    F ("mix", "Mix", { 0, 1 }, 1); F ("bits", "Crush", { 0, 1 }, 0.6f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "grid", 1 }, "Griglia", StringArray { "1/16 (1 BAT)", "1/8 (2 BAT)" }, 0));
    F ("density", "Densita'", { 0, 1 }, 0.4f); F ("out", "Uscita", { -18, 6, 0.01f }, 0);
    return l;
}
void Processor::bruteForce()
{
    // piu' probabile verso la fine della battuta (dove stanno i fill), exploit a coppie per suonare musicale
    undo.beginNewTransaction();
    const float d = value ("density");
    for (int i = 0; i < kSteps; ++i)
    {
        const float w = (i >= 12 ? 1.6f : (i % 4 == 3 ? 1.2f : 0.7f)) * d;
        int e = rng.nextFloat() < w ? 1 + rng.nextInt (kExploits - 1) : 0;
        if (i > 0 && e != 0 && rng.nextFloat() < 0.45f) { const int pe = juce::roundToInt (value ("s" + juce::String (i - 1))); if (pe != 0) e = pe; }
        setP ("s" + juce::String (i), (float) e);
    }
    preset = -1; userName.clear(); tempName = "BRUTE FORCE #" + juce::String::toHexString (rng.nextInt (0xffff)).toUpperCase();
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
    Settings S; for (int i = 0; i < kSteps; ++i) S.step[(size_t) i] = juce::roundToInt (value ("s" + juce::String (i)));
    S.mix = value ("mix"); S.bits = value ("bits"); S.outDb = value ("out"); S.grid = juce::roundToInt (value ("grid"));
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
    preset = i; userName.clear(); tempName.clear();
}
bool Processor::saveUserPreset (const juce::String& name)
{
    juce::XmlElement x ("HACKPRESET"); x.setAttribute ("name", name);
    for (auto& id : allIds()) x.setAttribute (id, value (id));
    const bool ok = x.writeTo (presetFolder().getChildFile (juce::File::createLegalFileName (name) + ".cyberhack"));
    if (ok) { userName = name; tempName.clear(); }
    return ok;
}
bool Processor::loadUserPreset (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("HACKPRESET")) return false;
    undo.beginNewTransaction();
    for (auto& id : allIds()) if (x->hasAttribute (id)) setP (id, (float) x->getDoubleAttribute (id));
    userName = x->getStringAttribute ("name", f.getFileNameWithoutExtension()); tempName.clear();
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
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new jhack::Processor(); }
