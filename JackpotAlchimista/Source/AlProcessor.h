#pragma once
#include "AlCatalog.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace alc
{
struct Link { int slot = 0, param = -1; float from = 0, to = 1; };   // param -1 = MIX dell'elemento; from/to normalizzati
constexpr int kLinks = 8;
struct Macro { juce::String name; Link links[kLinks]; int n = 0; };
struct LinkSet { Link l[kLinks]; int n = 0; };
enum PCat { P_VOCE, P_BASSI, P_DRUM, P_MELO, P_PAD, P_TRANS, P_LOFI, P_ESTREMI, kPCats };
inline const char* pcatName (int c) { static const char* n[kPCats] = { "VOCE", "808 E BASSI", "BATTERIA", "MELODIE E SAMPLE", "PAD E SPAZI", "TRANSIZIONI E FX", "LO-FI E VINTAGE", "ESTREMI" }; return n[juce::jlimit (0, kPCats - 1, c)]; }
struct PSlot { const char* id; float mix = -1; std::vector<std::pair<const char*, float>> p; bool par = false; };
struct PLink { int slot; const char* label; float from, to; };   // valori reali (come scritti sui comandi); "MIX" per il mix
struct PMacro { const char* name; std::vector<PLink> links; };
struct Preset { const char* name; int cat; const char* desc; std::vector<PSlot> slots; std::vector<PMacro> macros; };
const std::vector<Preset>& presets();

class Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    Processor();
    ~Processor() override;
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o; }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Jackpot Alchimista"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    float pv (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    // ---- catena (le modifiche arrivano dal thread dei messaggi)
    struct Slot { std::atomic<int> type { 0 }; std::atomic<bool> on { true }, par { false }; std::atomic<float> mix { 1 }; std::atomic<float> p[kP]; std::atomic<int> xP { -1 }, yP { -1 }, chaosRate { 2 }; std::atomic<float> chaos { 0 }; };
    float chaosOff[kSlots][kP] {};   // per la grafica: quanto il CAOS sta spostando ogni comando
    Slot slots[kSlots];
    void setModule (int s, int type, bool resetParams = true);
    void setParam (int s, int i, float v01) { slots[s].p[i] = juce::jlimit (0.0f, 1.0f, v01); dirty = true; }
    void moveSlot (int from, int to);
    void clearSlot (int s) { setModule (s, 0); slots[s].par = false; removeLinksOf (s); }
    void duplicateSlot (int s);
    void randomizeSlot (int s);
    void randomChain();
    void loadPreset (int i);
    // preset dell'utente: file .alch in ~/Music/Jackpot Alchimista/Preset
    static juce::File userDir();
    juce::Array<juce::File> userPresets() const;
    bool saveUserPreset (const juce::String& name);
    void loadUserPreset (const juce::File&);
    juce::ValueTree chainTree();
    void applyChainTree (const juce::ValueTree& ch, const juce::ValueTree& ms);
    static const std::vector<int>& quickChains();
    void initChain();
    float effective (int s, int i) const;   // valore con le macro applicate (per la grafica)
    // ---- macro
    juce::SpinLock macroLock; Macro macros[kMacros];
    void setEff (int s, int i, float x);   // porta un comando (i = -1: MIX) proprio a x, anche se lo guida una macro: la macro si muove con lui
    int macroOf (int s, int i) const { int r = -1; for (int m = 0; m < kMacros; ++m) for (int j = 0; j < macros[m].n; ++j) if (macros[m].links[j].slot == s && macros[m].links[j].param == i) r = m; return r; }
    void addLink (int m, int s, int param, float from, float to);
    void removeLink (int m, int idx);
    void removeLinksOf (int s);
    // ---- per la grafica
    std::atomic<float> lvl[kSlots], inLvl { 0 }, outLvl { 0 }; std::atomic<int> scopeSlot { 0 };
    static constexpr int kScope = 2048; float scope[kScope] {}; std::atomic<int> scopeW { 0 };
    juce::String presetName { "INIT" }; int presetIndex = -1; std::atomic<bool> dirty { false };
    int latencyNow = 0;
    void timerCallbackForTest() { timerCallback(); }
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    void rebuildEngine (int s); void settleMacros();
    double sr = 48000; int maxB = 512;
    juce::SpinLock engLock[kSlots]; std::unique_ptr<Fx> eng[kSlots]; int engType[kSlots] {}; std::vector<std::unique_ptr<Fx>> trash;
    std::atomic<bool> needReset[kSlots];
    // audio
    struct Dly { std::vector<float> l, r; int w = 0; void prepare (int n) { l.assign ((size_t) juce::nextPowerOfTwo (n + 2), 0); r = l; w = 0; } void run (float& a, float& b, int d) { const int m = (int) l.size() - 1; l[(size_t) w] = a; r[(size_t) w] = b; if (d > 0) { a = l[(size_t) ((w - d) & m)]; b = r[(size_t) ((w - d) & m)]; } w = (w + 1) & m; } };
    Dly dryD[kSlots], padD[kSlots], globD;
    std::vector<float> gInL, gInR, accL, accR, wkL, wkR, dL, dR, glL, glR, monoR;
    float act[kSlots] {}, mixS[kSlots] {}, vS[kSlots][kP] {}; bool vInit[kSlots] {}; int lastType[kSlots] {};
    float gIn = 1, gOut = 1, gMix = 1; unsigned vPh = 0; double intBeat = 0; double chStep[kSlots] {}; float chT[kSlots][kP] {}; juce::Random chRnd { 77 };
    int latS[kSlots] {}; std::atomic<int> totalLat { 0 };
    LinkSet macroCopy[kMacros];
    void processChain (float* l, float* r, int n, const jmx::Ctx& ctx);
};
}
