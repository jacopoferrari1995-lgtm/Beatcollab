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
    static constexpr double kMaxRec = 30.0;
    void recButton(); int recState() const { return rec.load(); } double recSecs() const { return recPos.load() / sr; } float recLevel() const { return inPk.load(); }
    bool loadFile (const juce::File&); void setSource (Buf&&, double rate, bool timed, double ppq, double bpm, int num);
    SourcePtr source() const { const juce::SpinLock::ScopedLockType l (lock); return src; }
    ClipPtr clip() const { const juce::SpinLock::ScopedLockType l (lock); return cl; }
    // selezione, in secondi dentro la registrazione
    std::atomic<double> selA { 0 }, selB { 0 }; void select (double a, double b, bool snapZero = true); bool hasSel() const { return selB.load() - selA.load() > 0.004; }
    double viewA = 0, viewB = 0;   // zoom dell'interfaccia

    Settings settings() const; void renderNow(); std::atomic<int> gen { 0 };
    // curva del volume disegnata sull'onda, una per modo
    Curve curve (int m) const { const juce::SpinLock::ScopedLockType l (cvLock); return cv[juce::jlimit (0, 2, m)]; } void setCurve (int m, const Curve&);
    static Curve parseCurve (const juce::String&); static juce::String writeCurve (const Curve&);
    double bpm() const { return hostBpm.load(); }
    // ascolto: 1 = la clip, 2 = il pezzo scelto com'e'
    void play (int what) { playReq.store (what); } std::atomic<int> playing { 0 }; std::atomic<double> playPos { 0 };   // secondi
    // dove va lasciata la clip: battuta (da 1) e silenzio da mettere davanti
    struct Place { bool ok = false; int bar = 1; double pad = 0; }; Place place (const Clip&) const;
    Buf exportBuffer (const Clip&) const;   // la clip col silenzio intorno: lunga 4, 8, 16 o 32 quarti esatti, cosi' il warp di Ableton non la stira
    juce::File exportClip(); juce::File lastFile; std::atomic<bool> bpmSeen { false };
    juce::UndoManager undo { 200000, 60 }; juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout(); void run() override; void finishRec();
    double sr = 48000; std::atomic<double> hostBpm { 120 }; std::atomic<int> hostNum { 4 }, srcGen { 0 };
    mutable juce::SpinLock lock; SourcePtr src, aSrc; ClipPtr cl, aCl;   // aSrc e aCl: le copie dell'audio, che cosi' non aspetta mai e non salta blocchi
    juce::CriticalSection keepLock; std::vector<SourcePtr> keepS; std::vector<ClipPtr> keepC; void prune();   // la memoria si libera sempre fuori dall'audio
    Settings done; FxCache cache; bool rendered = false; mutable juce::SpinLock cvLock; Curve cv[3]; void syncCurves(); void valueTreePropertyChanged (juce::ValueTree& t, const juce::Identifier&) override { if (t == apvts.state) syncCurves(); } void valueTreeRedirected (juce::ValueTree&) override { syncCurves(); } juce::CriticalSection renderLock;
    Buf recBuf; std::atomic<int> rec { 0 }, recPos { 0 }; std::atomic<bool> recEnd { false }; std::atomic<float> inPk { 0 }; bool recWithHost = false, recTimed = false; double recPpq = 0, recBpm = 120, recLast = 0; int recNum = 4;
    std::atomic<int> playReq { 0 }; int pl = 0; double pp = 0; float pg = 0; bool stopping = false; int nextPl = 0; double lastPlace = -1; float placeG = 0;
    juce::CriticalSection blobLock; juce::String blob; int blobGen = -1; juce::String encode (const Source&, int g);
};
}
