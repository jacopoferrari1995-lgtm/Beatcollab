#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "GrabDsp.h"

namespace jgrab
{
struct Preset { const char* name; const char* note; std::vector<std::pair<const char*, float>> v; const char* env = ""; };   // "GRUPPO | Nome"
const std::vector<Preset>& presets();

// la registrazione (non cambia piu' una volta fatta): onda, sillabe, e dove stava nel pezzo
struct Source { Buf b; double sr = 48000; bool timed = false; double ppq = 0, bpm = 120; int num = 4; std::vector<Syl> syl; std::vector<float> lo, hi; float peak = 1; static constexpr int Q = 64; double secs() const { return b.getNumSamples() / sr; } void index(); };
using SourcePtr = std::shared_ptr<const Source>; using ClipPtr = std::shared_ptr<const Clip>;

class Processor : public juce::AudioProcessor, private juce::Thread, private juce::ValueTree::Listener
{
public:
    Processor(); ~Processor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (Buf&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Jackpot Grab"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return (int) presets().size(); } int getCurrentProgram() override { return juce::jmax (0, preset); } void setCurrentProgram (int i) override { loadPreset (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, (int) presets().size()) ? presets()[(size_t) i].name : ""; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    int vi (const char* id) const { return juce::roundToInt (value (id)); }
    void setP (const char* id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    void loadPreset (int i); bool savePresetFile (const juce::File&); bool loadPresetFile (const juce::File&);
    static juce::File folder() { auto f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Grab"); f.createDirectory(); return f; }
    static juce::File presetFolder() { auto f = folder().getChildFile ("Preset"); f.createDirectory(); return f; }
    juce::String presetName { "Init" }; int preset = 0;

    // registrazione: 0 ferma, 1 in attesa (parte col play della DAW o con la voce), 2 registra
    static constexpr double kMaxRec = 60.0;
    void recButton(); int recState() const { return rec.load(); } double recSecs() const { return recPos.load() / sr; } float recLevel() const { return inPk.load(); }
    bool loadFile (const juce::File&); void setSource (Buf&&, double rate, bool timed, double ppq, double bpm, int num);
    SourcePtr source() const { const juce::SpinLock::ScopedLockType l (lock); return src; }
    ClipPtr clip() const { const juce::ScopedLock l (regLock); const int c = cur.load(); return juce::isPositiveAndBelow (c, (int) regs.size()) ? regs[(size_t) c]->clip : nullptr; }
    // ---- PEZZI: ogni pezzo scelto nella stessa registrazione ha il suo effetto. I comandi mostrano quello scelto (cur); -1 = nessuno, i comandi preparano il prossimo
    static constexpr int kMaxPieces = 12;
    struct Piece { int id = 0; double a = 0, b = 0; bool on = true; std::vector<float> vals; Curve env[3]; juce::String preset; int pi = -1; ClipPtr clip; Settings done; bool ready = false; FxCache cache; };
    struct Shown { int id = 0; double a = 0, b = 0; bool on = true; int mode = 0; bool aft = false; ClipPtr clip; }; std::vector<Shown> pieces() const; int current() const { return cur.load(); } int count() const { const juce::ScopedLock l (regLock); return (int) regs.size(); }
    int addPiece (double a, double b, bool snapZero = true); void removePiece (int i); void choosePiece (int i); void setOn (int i, bool on);
    // bordi del pezzo scelto, in secondi dentro la registrazione
    std::atomic<double> selA { 0 }, selB { 0 }; void select (double a, double b, bool snapZero = true); bool hasSel() const { return cur.load() >= 0; }
    double viewA = 0, viewB = 0;   // zoom dell'interfaccia

    Settings settings() const; void renderNow(); std::atomic<int> gen { 0 };
    // curva del volume disegnata sull'onda, una per modo
    Curve curve (int m) const { const juce::SpinLock::ScopedLockType l (cvLock); return cv[juce::jlimit (0, 2, m)]; } void setCurve (int m, const Curve&);
    static Curve parseCurve (const juce::String&); static juce::String writeCurve (const Curve&);
    double bpm() const { return hostBpm.load(); }
    // ascolto a DAW ferma: 1 = solo l'effetto, 2 = il pezzo scelto com'e', 3 = la voce con dentro tutti gli effetti
    void play (int what) { playReq.store (what); } std::atomic<int> playing { 0 }; std::atomic<double> playPos { 0 }, songPos { -1e9 };   // secondi dall'inizio della registrazione; songPos: dove sta passando la DAW
    // il file da trascinare: which = un pezzo, oppure -1 = tutti insieme al loro posto. beat: dove comincia, in quarti dall'inizio della registrazione; ref: il punto da far combaciare
    struct Out { Buf b; double sr = 48000, beat = 0, ref = 0, bpm = 120; int n = 0; juce::String name; }; Out compose (int which) const;
    // ok: si sa in che battuta (da 1) va lasciato. Se no, il punto di riferimento cade "lead" quarti dopo l'inizio del file. pad: silenzio davanti in secondi (negativo: si taglia)
    struct Place { bool ok = false; int bar = 1, lead = 0; double pad = 0; }; Place place (double beat, double ref, double bpmNow) const; Place placeOf (int which) const;
    Buf exportBuffer (const Out&) const;   // col silenzio intorno: 4, 8, 16... quarti esatti, cosi' Ableton non cambia velocita'
    juce::File exportClip (int which); juce::File lastFile; std::atomic<bool> bpmSeen { false };
    // annulla e ripeti: fotografie di pezzi, comandi e registrazione, prese quando il mouse e' fermo
    void mark(); void undo(); void redo(); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); }
    juce::AudioProcessorValueTreeState apvts;
private:
    // pezzi (messaggi e lavoro; l'audio ha la sua copia)
    mutable juce::CriticalSection regLock; std::vector<std::shared_ptr<Piece>> regs; std::atomic<int> cur { -1 }; int nextId = 1; void capture(); void show (int i); Settings settingsOf (int i) const; void publish();
    juce::String piecesText() const; void readPieces (const juce::String&); struct Snap { juce::String t; SourcePtr s; }; std::vector<Snap> past, future; Snap last; bool hasLast = false; Snap snap(); void restore (const Snap&); void put (SourcePtr);
    struct Play { struct V { int id = 0; double a = 0, b = 0; bool on = true; ClipPtr c; }; std::vector<V> v; SourcePtr s; int cur = -1; }; std::shared_ptr<const Play> play_, aPlay; std::vector<std::shared_ptr<const Play>> keepP;
    struct Live { int id = 0; ClipPtr c; double last = -1e9; float g = 0; }; std::array<Live, kMaxPieces> live {}; double ctxA = 0, ctxB = 0;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout(); void run() override; void finishRec();
    double sr = 48000; std::atomic<double> hostBpm { 120 }; std::atomic<int> hostNum { 4 }, srcGen { 0 };
    mutable juce::SpinLock lock; SourcePtr src;   // aPlay e' la copia dell'audio, che cosi' non aspetta mai e non salta blocchi
    juce::CriticalSection keepLock; std::vector<SourcePtr> keepS; std::vector<ClipPtr> keepC; void prune();   // la memoria si libera sempre fuori dall'audio
    mutable juce::SpinLock cvLock; Curve cv[3]; void syncCurves(); void valueTreePropertyChanged (juce::ValueTree& t, const juce::Identifier&) override { if (t == apvts.state) syncCurves(); } void valueTreeRedirected (juce::ValueTree&) override { syncCurves(); } juce::CriticalSection renderLock;
    Buf recBuf; std::atomic<int> rec { 0 }, recPos { 0 }; std::atomic<bool> recEnd { false }; std::atomic<float> inPk { 0 }; bool recWithHost = false, recTimed = false; double recPpq = 0, recBpm = 120, recLast = 0; int recNum = 4;
    std::atomic<int> playReq { 0 }; int pl = 0; double pp = 0; float pg = 0; bool stopping = false; int nextPl = 0; 
    juce::CriticalSection blobLock; juce::String blob; int blobGen = -1; juce::String encode (const Source&, int g);
};
}
