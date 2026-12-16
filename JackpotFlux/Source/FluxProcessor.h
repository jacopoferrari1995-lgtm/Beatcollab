#pragma once
#include "FluxSound.h"
#include "FluxPresets.h"
#include "FluxAnalyze.h"
#include "SampleScan.h"

namespace flux
{
struct Mem { bool used = false; juce::uint32 seed = 1; Macros m; std::vector<Rule> rules; std::array<bool, NL> mute {}; };
struct Section { Macros m; std::array<bool, NL> mute {}; };

class Processor : public juce::AudioProcessor, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener, private juce::Timer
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
    const juce::String getName() const override { return "Jackpot Flux"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    float v (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setV (const char* id, float real) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (real)); }
    Macros macros() const { return { v ("density"), v ("energy"), v ("movement"), v ("space"), v ("human") }; }
    // brano: sequenza di sezioni; con "song" acceso la sezione la decide la posizione nella timeline
    std::shared_ptr<const Song> song() const { return std::atomic_load (&songPtr); }
    void setSong (Song s) { std::atomic_store (&songPtr, std::shared_ptr<const Song> (std::make_shared<Song> (std::move (s)))); }
    int songForm = 0;
    void barFor (int absBar, Macros& M, BarCtx& c, bool forceSong = false) const;
    Macros mixMacros (int sec) const;
    std::atomic<juce::uint32> soloMask { 0 };
    int scaleMode = 0;
    bool restored = false, startShown = false;   // istanza nuova: si apre la pagina d'inizio   // modo scelto (dorica, frigia, lidia, misolidia, armonica)
    GenOpts withMode (GenOpts o) const { o.mode = scaleMode; return o; }   // corsie in solo (solo ascolto, non salvato)
    void arrangeSections();                                              // macro e corsie di ogni sezione dal genere
    std::atomic<int> uiPart { -1 };
    // lucchetti: CASUALE e NUOVA IDEA non toccano quello che e' bloccato
    bool lockGroove = false, lockGiro = false, lockKey = false; std::array<bool, NL> lockLane {};
    void loadPreset (int i); int curPreset = -1;
    // la sezione che si sta guardando/ascoltando: quella che suona nel brano, altrimenti quella scelta
    int shownSection() const { const auto sg = song(); const int pp = uiPart.load(); if (v ("song") > 0.5f && pp >= 0 && sg != nullptr && pp < (int) sg->size()) return (*sg)[(size_t) pp].sec; return juce::roundToInt (v ("section")); }
    // corsia accesa o spenta: con il brano decide la sezione, altrimenti il pattern (e la sezione scelta lo ricorda)
    bool laneOff (int l) const { return v ("song") > 0.5f ? sections[(size_t) shownSection()].mute[(size_t) l] : snap()->mute[(size_t) l]; }
    void toggleLane (int l);
    void octave (int lane, int dir, const std::vector<int>* only = nullptr);

    std::shared_ptr<const Snap> snap() const { return std::atomic_load (&snapPtr); }
    void edit (const std::function<void (Snap&)>& fn) { auto s = std::make_shared<Snap> (*snap()); fn (*s); publish (std::shared_ptr<const Snap> (s)); }
    juce::UndoManager undo { 100000, 60 };
    void loadStarter (int s, int key, bool minor);                       // compatibilita': TRAP, DRILL, BOOM BAP, VUOTO
    // groove (banca comune, -1 vuoto), giro (-1 automatico), tonalita', half time
    void loadGroove (int g, int giro, int key, bool minor, bool half, bool remember = true);
    int groove = 0, giro = -1; bool half = false;
    void casuale (bool sounds);
    void newIdea();                                                       // stesso groove, giro e tonalita': parti nuove
    void rerollLane (int lane);                                           // ridisegna una corsia sola                                          // groove, giro e seme nuovi (e suoni se richiesto)
    bool importLane (int lane, const juce::File& f);
    juce::File exportMidi (int bars = 8, int lane = -1, bool wholeSong = false);   // -1 tutte le corsie (una traccia per corsia)
    juce::File exportWav (int bars = 8, int lane = -1, bool wholeSong = false);    // con i suoni interni; -1 tutto il beat
    void variate() { remember(); seed = hsh (seed.load(), (juce::uint32) juce::Time::getMillisecondCounter()) | 1u; remember(); }
    // cronologia: ogni generazione, variazione, casuale e import si puo' riprendere
    struct Hist { std::shared_ptr<const Snap> s; juce::uint32 seed; int groove, giro; bool half; };
    std::vector<Hist> hist; int histIdx = -1;
    void remember(); bool histStep (int dir);
    // suoni per corsia
    std::shared_ptr<const Sounds> sounds() const { return eng.sounds(); }
    void setSound (int lane, const LaneSound& s) { auto n = std::make_shared<Sounds> (*eng.sounds()); (*n)[(size_t) lane] = s; eng.setSounds (n); }
    void randomSound (int lane, int source);                             // 0 synth/cyber, 1 misto, 2 solo i tuoi campioni
    void randomKit (int source) { for (int l = 0; l < NL; ++l) if (! lockLane[(size_t) l]) randomSound (l, source); }
    bool loadLaneFile (int lane, const juce::File&, int forceRoot = -1);
    // file trascinato: analisi e costruzione intorno
    Analysis an; bool anOpen = false;
    bool analyseFile (const juce::File&);
    void applyAnalysis (int mode, int grooveChoice);                      // 0 costruisci intorno, 1 solo il giro
    Fixed fixed; bool fixedOn = false; int fixedKey = 0; juce::String fixedName;
    const Fixed* fx() const { return fixedOn ? &fixed : nullptr; }
    void clearFixed();
    std::vector<juce::File> userPool (int lane) const;
    // cartelle: una per corsia (le frecce scorrono i file) e una per tutto il kit (i file divisi per tipo)
    std::vector<juce::File> folderFiles (int lane);
    std::array<std::vector<juce::File>, NL> folderCache; std::array<juce::String, NL> folderCacheKey;
    juce::String kitFolder; std::array<std::vector<juce::File>, NL> kitPool;
    int setKitFolder (const juce::File& dir);                            // restituisce quanti suoni ha trovato
    void stepSound (int lane, int dir);                                  // suono precedente / successivo
    // righe del sequencer di batteria: suono proprio (o quello della corsia)
    std::shared_ptr<const DrumSounds> drumSounds() const { return eng.drumSounds(); }
    void setDrumSound (int row, const LaneSound& s) { auto n = std::make_shared<DrumSounds> (*eng.drumSounds()); (*n)[(size_t) row] = s; eng.setDrumSounds (n); }
    bool loadRowFile (int row, const juce::File&);
    void stepRowSound (int row, int dir);
    std::vector<juce::File> rowPool (int row) const;
    void rerollDrums();                                                  // nuova batteria intera (cassa, rullante, hat, perc insieme)
    // parti salvate (MIDI) per corsia
    juce::File savePart (int lane);
    std::vector<juce::File> savedParts (int lane) const;
    static juce::File partsDir (int lane);
    juce::SharedResourcePointer<jp::SampleIndex> sampleIndex;
    int kitSource = 1; bool fmtWav = false; juce::Random rng;
    void storeMem (int i); void recallMem (int i);
    void selectSection (int s);              // dall'interfaccia: subito
    void renderKit (juce::AudioBuffer<float>&);
    std::atomic<juce::uint32> seed { 1 }; std::atomic<bool> abOriginal { false };
    std::array<Mem, 8> mem; std::array<Section, NSEC> sections; int starter = TRAP;
    std::atomic<double> uiPpq { 0 }; std::atomic<bool> uiPlaying { false }; std::atomic<double> uiBpm { 120 };
    std::atomic<int> uiHits[NL];

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleAsyncUpdate() override;
    void parameterChanged (const juce::String& id, float) override;
    std::shared_ptr<const Snap> snapPtr, audioSnap;
    std::shared_ptr<const Song> songPtr { std::make_shared<Song> (songForms()[0].parts) };
    void keepLocked (const std::shared_ptr<const Snap>& old, const std::shared_ptr<const Sounds>& oldSnd);
    // i pattern sostituiti restano qui finche' l'audio non li usa piu': la memoria non si libera mai nel thread audio
    std::vector<std::shared_ptr<const Snap>> retired; juce::CriticalSection retiredLock;
    std::atomic<juce::uint32> snapGen { 1 };
public:
    // ---- parti diverse per sezione (strofa, bridge... con la loro melodia, batteria, giro): il brano non ripete sempre le stesse 8 battute
    // il pattern principale e' l'idea dell'hook (quella che modifichi); strofa, pre-hook e bridge sostituiscono alcune corsie con parti loro
    bool secDiff = true; int mainSec = S_HOOK;
    std::array<std::array<std::vector<Note>, NL>, NSEC> secOv; std::array<std::array<bool, NL>, NSEC> secHas {};
    void rebuildSecSnaps();
    void clearSection (int s) { secHas[(size_t) s] = {}; rebuildSecSnaps(); }
    std::array<std::shared_ptr<const Snap>, NSEC> secSnaps, audioSec;
    std::atomic<juce::uint32> secGen { 1 };
    std::shared_ptr<const Snap> secSnap (int s) const { return std::atomic_load (&secSnaps[(size_t) s]); }
    void setSecSnap (int s, std::shared_ptr<const Snap> p) { ++secGen; auto old = std::atomic_exchange (&secSnaps[(size_t) s], std::move (p)); if (old != nullptr) { const juce::ScopedLock l (retiredLock); retired.push_back (std::move (old)); } }
    std::shared_ptr<const Snap> snapForSec (int s) const { if (! secDiff || s < 0) return snap(); auto p = secSnap (s); return p != nullptr ? p : snap(); }
    void rebuildSection (int s);
    void buildSectionPatterns();

    // ---- carattere della melodia (-1 automatico) e varianti da ascoltare una dopo l'altra
    int melCharSel = -1;
    struct Variants { int lane = -1; int style = -1; std::vector<std::array<std::vector<Note>, NL>> v; juce::StringArray label; std::array<std::vector<Note>, NL> orig; int cur = -1; bool open = false; };
    Variants vars;
    void makeVariants (int lane, int n = 8, bool append = false, int style = -1);   // lane -4 = tutta la batteria; style: groove della batteria
    void auditionVariant (int i); void keepVariant(); void cancelVariants();
    // ---- consigli
    struct Tip { juce::String text; int action = 0; juce::String button; };
    std::vector<Tip> tips(); void doTip (int action);
    // ---- cattura del MIDI in ingresso (la clip sulla traccia di Flux)
    std::atomic<int> capState { 0 };                                     // 0 spento, 1 pronto (aspetta il play), 2 ascolta, 3 finito
    struct CapEv { float t; int note, vel, ch; bool on; };
    std::array<CapEv, 4096> capBuf {}; std::atomic<int> capN { 0 }; std::atomic<float> capPos { 0 }; double capStart = 0;
    bool finishCapture();                                                // costruisce il MIDI e lo analizza (dal timer)
    // ---- batteria da uno stile scelto, kit dalla libreria
    int drumStyle = -1;
    // ---- batteria come nel sequencer del Sampler: preset dello stile (loop scritti a mano e numerati) e VARIA
    int drumPresetStyle = -1; juce::String drumPresetName;
    std::vector<jpg::Chd> currentGiro() const;
    void loadDrumPreset (int style, int bank, juce::uint32 dseed, const juce::String& name);   // cambia batteria e 808, il resto resta
    juce::String varyDrums (float amt, int where);                       // where: 0 fine frase, 1 seconda meta', 2 ovunque
    std::array<std::vector<Note>, 5> varBase, varOut; bool varHas = false;
    void drumKit (int source);                                           // 0 synth, 1 cyber, 2 tuoi campioni, 3 cartella del kit
private:
    void publish (std::shared_ptr<const Snap> s) { ++snapGen; auto old = std::atomic_exchange (&snapPtr, std::move (s)); if (old != nullptr) { const juce::ScopedLock l (retiredLock); retired.push_back (std::move (old)); } if (secDiff) rebuildSecSnaps(); }
    void timerCallback() override { if (capState.load() == 3) finishCapture(); const juce::ScopedLock l (retiredLock); retired.erase (std::remove_if (retired.begin(), retired.end(), [] (const std::shared_ptr<const Snap>& x) { return x.use_count() == 1; }), retired.end()); }
    double sr = 48000, ownPpq = 0, lastEnd = -1; int lastSection = -1; bool loadingSec = false;
    BarEvents cache[2]; int cacheBar[2] { -9999, -9999 }; juce::uint32 cacheKey[2] {};
    struct Pending { double end; int ch, note; }; Pending pend[512]; int np = 0;
    std::atomic<bool> allOff { false };
    Engine eng; struct Hit { int at, lane, note, vel; double len; }; Hit hits[1024]; int nh = 0;
    std::array<bool, 128> inDown {};
public:
    std::atomic<int> uiTrans { 0 }, uiFollowRoot { -1 };
};
}
