#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "KeyChords.h"
#include "GtrGen.h"
#include "GtrSynth.h"
#include "JpLink.h"
#include "GtrListen.h"
#include "MoodSongs.h"
#include "Canzone.h"
#include "GtrDuo.h"

namespace gtr
{
struct GPreset { const char* name; const char* note; std::vector<std::pair<const char*, float>> p; std::vector<int> prog; const char* tl = ""; };
const std::vector<GPreset>& presets();
juce::File presetFolder();
inline int barsOf (int idx) { static const int b[5] = { 1, 2, 4, 8, 16 }; return b[juce::jlimit (0, 4, idx)]; }

class Processor : public juce::AudioProcessor, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener, private juce::ValueTree::Listener
{
public:
    Processor();
    ~Processor() override;
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Jackpot Guitar"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return (int) presets().size(); }
    int getCurrentProgram() override { return juce::jmax (0, curPreset); }
    void setCurrentProgram (int i) override { loadPreset (i); }
    const juce::String getProgramName (int i) override { return presets()[(size_t) juce::jlimit (0, (int) presets().size() - 1, i)].name; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::UndoManager undo { 400000, 80 };
    juce::AudioProcessorValueTreeState apvts;
    float v (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    int vi (const char* id) const { return juce::roundToInt (v (id)); }
    void setV (const char* id, float real) { if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (real)); p->endChangeGesture(); } }

    // giro e seme: stanno nello stato (con annulla / ripeti)
    std::vector<int> prog() const;
    // TIMELINE: il giro con durata e strum di ogni accordo; DUO: la parte che si ascolta
    Cells giro() const { return giroOf (*this); } void setGiro (const Cells& c) { writeGiro (*this, c); } bool hasTimeline() const { return apvts.state.getProperty ("tl").toString().isNotEmpty(); }
    double clipLen() const { return barsOf (vi ("bars")) * 4.0; }
    Duo<Processor> duo { *this, "GUITAR" };
    // GIRO BLOCCATO: A CASO, GENERA GIRO e i preset non toccano accordi, tonalita', scala, lunghezza, colore e prestiti
    bool lockOn() const { return (bool) apvts.state.getProperty ("lockProg", false); }
    bool progLocked() const { return lockOn() || duo.holdsGiro(); }
    void setProgLocked (bool b) { apvts.state.setProperty ("lockProg", b, nullptr); }
    struct ProgKeep { float key = 0, scale = 0, bars = 0, perBar = 0, color = 0, borrow = 0; juce::var prog, ov, off, tl; };
    ProgKeep keepProg() const; void putProg (const ProgKeep&);
    void setProg (const std::vector<int>& p);
    juce::uint32 seed() const { return (juce::uint32) (int) apvts.state.getProperty ("seed", 1); }
    void setSeed (juce::uint32 s) { apvts.state.setProperty ("seed", (int) (s & 0x7fffffff), &undo); }
    juce::uint32 seedOf (const char* k) const { return (juce::uint32) (int) apvts.state.getProperty (k, 1); }
    void vesti (juce::Random& R);
    void generaGiro();      // nuovo giro dal genere + nuovo seme
    void varia();           // stesso giro, nuova suonata
    void aCaso();           // A CASO: tutto nuovo tranne tonalita', scala, lunghezza e suono
    Settings settings() const;
    void regenerate();      // subito (thread dei messaggi o test)
    std::shared_ptr<const Part> part() const { return std::atomic_load (&partPtr); }   // quella che si vede: il rit o la sezione scelta
    // SEZIONI (Canzone.h): il rit, e quello che ne nasce
    std::shared_ptr<const Part> mainPart() const { return std::atomic_load (&mainPtr); }
    bool mainEdited() const { return apvts.state.getProperty ("edit").toString().isNotEmpty() && apvts.state.getProperty ("editKey").toString() == settingsKey(); }
    Part sezBase (const Cells& giro, int bars) const; void sezFeel (Part&) const; bool sezPlace (Ev&) const; bool sezCanto() const; int sezWho() const; void sezRange (int& lo, int& hi) const;
    juce::String testo (const Part&) const; void leggi (const juce::String&, Part&) const; juce::File exportCanzone (bool wav, int cosa = -1);
    juce::File exportMidi (int layer = -1);   // -1 tutto (in composizione: una traccia per strato), -2 composizione in una traccia sola
    juce::File exportWav (int layer = -1);    // la chitarra interna suonata offline (48 kHz, 24 bit); -1 tutto
    int soloLayer = -1; bool fmtWav = false;
    // modifiche fatte a mano nel piano roll: valgono finche' le impostazioni del giro restano quelle
    juce::String settingsKey() const;
    void commitEdit (const Part&);
    void clearEdit();
    bool edited() const { return canz.sez() == SZ_RIT ? mainEdited() : canz.corretta (canz.sez()); }
    void rerollLayer (int layer);
    // accordi del piano roll: cambiati o spostati solo in quello slot (il giro sopra resta il riferimento)
    std::map<int, int> slotMap (const char* id) const;
    void setSlotMap (const char* id, const std::map<int, int>& m);
    void setSlotChord (int slot, int code);      // -1 = torna come il giro
    void setSlotOffset (int slot, int sixteenths);
    void clearSlots();
    void applyArpStyle (int style) { const auto fr = arpStyle (style); setV ("arpFig", (float) fr.first); setV ("arpRit", (float) fr.second); setV ("arpRot", 0); }
    void setFigSeq (const juce::String& f) { apvts.state.setProperty ("figSeq", f, &undo); setV ("arpFig", (float) kFigLibera); }
    std::array<juce::uint16, 5> grid() const;
    void setGrid (const std::array<juce::uint16, 5>& g);
    juce::String clipName() const;

    // PEZZI COMUNI, GENERE e SPAZIO
    juce::String piece() const { return pieceName (presets(), curPreset); } bool loadPiece (const juce::String& n);
    void vestiGenere();                      // il genere e' cambiato: stile, suono e modo adatti (il giro resta)
    int spazio() const; void setSpazio (int s);   // 0 parte piena, 1 rada, 2 ricamata: stesso giro
    void loadPreset (int i);
    bool savePresetFile (const juce::File&); bool loadPresetFile (const juce::File&);
    juce::String presetName { "Init" }; int curPreset = 0;

    std::atomic<double> uiBeat { -1 }, uiBpm { 120 }; std::atomic<bool> uiPlaying { false };
    std::atomic<int> uiSlot { -1 };
    std::array<Strings, 3> syn;   // tre chitarre (in composizione: base a sinistra, arpeggio a destra, lead al centro)
    std::atomic<bool> allOffReq { false };
    Canzone<Processor> canz { *this };
    bool linkOut = true; juce::String lastLinkSig;   // il giro condiviso con Bass

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleAsyncUpdate() override { regenerate(); }
    void parameterChanged (const juce::String& id, float) override;
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override { triggerAsyncUpdate(); }
    std::shared_ptr<const Part> partPtr, mainPtr, expo; std::shared_ptr<const Part> outPart() const { return expo != nullptr ? expo : part(); }
    double sr = 48000, ownPpq = 0, lastEnd = -1, genBpm = 120; int maxBlock = 512;
    struct Pend { double end; int ch, note, str; };
    std::array<Pend, 256> pend {}; int np = 0;
    std::array<int, 128> inStr {};   // corda di ogni nota che arriva da fuori
    struct Act { int at; int type; Hit h; int ch; float bend; };   // 0 nota, 1 note-off, 2 bend
    std::vector<Act> acts;
    juce::MidiBuffer out; KeyQ kq;
    void keyPress (const Part&, int note, float vel, int at, bool comp);
public:
    std::atomic<int> uiKeySlot { -1 }; void setKeys (bool on) { undo.beginNewTransaction(); setV ("keys", on ? 1.0f : 0.0f); setV ("live", on ? 0.0f : 1.0f); }
};
}
