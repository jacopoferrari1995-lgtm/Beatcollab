#pragma once
#include "OcDsp.h"
#include "OcGen.h"
#include "SampleScan.h"
#include "PerfVerb.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>

namespace joc
{

// parametri di ogni traccia (automatizzabili)
enum TParam { TP_LEVEL, TP_PAN, TP_TUNE, TP_DECAY, TP_CUT, TP_DRIVE, TP_SEND, TP_SHIFT, TP_MUTE, TP_SOLO, kTParams };
juce::String tpId (int t, int p);

class Processor : public juce::AudioProcessor
{
public:
    Processor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Jackpot Cybernet Overclock"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::UndoManager undo;
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    float tv (int t, int p) const { return tpv[t][p]->load(); }
    void setP (const juce::String& id, float v);

    // ---------------- pattern (modificati dall'interfaccia sotto lucchetto)
    juce::SpinLock patLock;
    Pattern pat[kPatterns], fill;
    int forma[kBars] { 0, 0, 0, 0, 0, 0, 0, 0 };
    bool locks[kTracks] {};
    Step getStep (int p, int t, int s) const { const juce::SpinLock::ScopedLockType l (patLock); return pat[p].t[t].s[s]; }
    void setStep (int p, int t, int s, const Step& st) { { const juce::SpinLock::ScopedLockType l (patLock); pat[p].t[t].s[s] = st; } makeFill(); }
    int getLen (int p, int t) const { const juce::SpinLock::ScopedLockType l (patLock); return pat[p].t[t].len; }
    void setLen (int p, int t, int len) { { const juce::SpinLock::ScopedLockType l (patLock); pat[p].t[t].len = juce::jlimit (1, kSteps, len); } makeFill(); }
    int slot() const { return juce::roundToInt (value ("slot")); }
    // dado: pattern nuovi; se genere e mood non sono bloccati ne sceglie di nuovi a ogni lancio. Le tracce col lucchetto restano
    void dice();
    void generate (int genre, int mood, bool all);
    void generateTrack (int t, int genre, int mood);
    void mutate();                                // variazione del pattern (quantita' MUTA)
    std::atomic<float> mutaAmt { 0.35f };         // MUTA 1-100%: trascina su/giu' sul tasto
    // cronologia dei pattern A-D: ogni dado, genere e MUTA si puo' riprendere
    struct PatSnap { Pattern p[kPatterns]; };
    std::vector<PatSnap> patHist; int patIdx = -1;
    void patRemember(); bool patStep (int dir);
    bool genreLock = false, moodLock = false;
    void clearTrack (int t);
    void copySlot (int from, int to);
    void makeFill();

    // ---------------- suoni
    SamplePtr getSnd (int t) const { const juce::SpinLock::ScopedLockType l (sLock); return snd[t]; }
    void setSnd (int t, SamplePtr s) { SamplePtr old; { const juce::SpinLock::ScopedLockType l (sLock); old = std::move (snd[t]); snd[t] = std::move (s); } trash.push_back (std::move (old)); }
    CyDesc desc[kTracks]; bool fromFile[kTracks] {}; juce::String filePath[kTracks];
    // kit casuale come nel Sampler: sorgente CYBER (fabbrica), MISTO (cyber + i tuoi), SOLO MIEI; classico, variato o sperimentale
    void randomKit();
    void randomSound (int t);
    std::vector<juce::File> userPool (int t) const;   // i tuoi suoni per la traccia: cartelle del Sampler + SCAN
    juce::SharedResourcePointer<jp::SampleIndex> sampleIndex;   // lo stesso indice SCAN del Sampler
    void setVariant (int t, int v);
    bool loadSample (int t, const juce::File&);
    static juce::File userFolder();
    bool saveKit (const juce::File&); bool loadKit (const juce::File&);
    juce::String kitName { "KIT CYBER" };

    // ---------------- eventi dal vivo (tieni premuto / lascia)
    std::atomic<bool> live[kEv] {};
    std::atomic<bool> runInternal { false }, userStop { false }, uiHostPlay { false };
    void togglePlay();
    void liveTrigger (int t, float vel) { pendingHit[t].store (vel); }

    // ---------------- per l'interfaccia
    struct Hit { int track; float vel; };
    juce::AbstractFifo hitFifo { 256 }; Hit hits[256];
    std::atomic<int> uiStep { -1 }, uiBar { 0 }; std::atomic<long long> uiG { -1 };
    std::atomic<float> uiImpl { 0 }, uiExpl { 0 }, uiGlitch { 0 }, uiSpeed { 0 }, uiSpace { 0 }, uiLevel { 0 }, uiAcid { 0 };
    std::atomic<double> uiBpm { 140 };
    float scope[256] {}; std::atomic<int> scopeW { 0 };
    int uiTrack = 0;   // traccia aperta nel pannello

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::atomic<float>* tpv[kTracks][kTParams] {};
    mutable juce::SpinLock sLock; SamplePtr snd[kTracks]; std::vector<SamplePtr> trash;
    SamplePtr impact;
    std::atomic<float> pendingHit[kTracks] {};
    double sr = 48000;
    // voci
    struct Voice { int track = -1; SamplePtr s; double pos = 0, rate = 1; float gL = 1, gR = 1, env = 1, envMul = 1, fade = 1, fadeStep = 0; int hold = 0; };
    static constexpr int kVoices = 40; Voice v[kVoices]; int nextVoice = 0;
    void startVoice (int t, float vel, int offset, float tuneOff);
    // sequencer
    struct Event { double ppq; int track; float vel; int note; bool slide, acc; int rat; double stepLen; int deg = 0; };
    std::vector<Event> queue; long long nextStep = 0; double lastPpq = -1; double freePpq = 0; bool wasRunning = false;
    juce::Random rng;
    void scheduleStep (long long g, double stepPpq, const Pattern& P);
    // tracce, bus, effetti
    juce::AudioBuffer<float> tb[kTracks], sendBuf;
    Svf tf[kTracks][2]; float lastCut[kTracks] {};
    Acid acid; int acidHold = 0;
    pfx::Verb verb; pfx::Verb::Params vp;
    Svf mlp[2]; double implStart = -1, implEnd = -1; float explEnv = 0, widthEnv = 0;
    // glitch: registrazione del master e ripetizione di una fetta
    juce::AudioBuffer<float> rec; int recW = 0; bool glitchOn = false; int gStart = 0, gLen = 0, gPos = 0; double glitchUntil = -1, nextGlitchPpq = -1;
    struct AcidEv { int off, note; bool slide, acc; float vel; }; std::vector<AcidEv> acidPending;
    std::vector<std::pair<int, int>> pendingOffs;   // note MIDI da spegnere: campioni mancanti, nota
    int lastBar = -1; bool explPendingAtBar = false; bool liveImplWas = false; double liveImplStart = 0;
};
}
