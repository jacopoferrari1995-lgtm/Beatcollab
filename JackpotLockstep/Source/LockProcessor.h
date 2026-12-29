#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "LockDsp.h"

namespace lk
{
enum { FOLLOW = 0, LEAD = 1 };
// quello che serve per suonare: la voce spostata e il volume, pronti
struct Snap { std::shared_ptr<const Moved> mv; std::vector<float> g; juce::int64 gStart = 0; int hop = 240; };
// quello che serve per disegnare
struct View { std::shared_ptr<const Heard> me, lead; Match m; TimeMap map; float before = 0, after = 0; int role = FOLLOW; };

class Processor : public juce::AudioProcessor, private juce::Thread
{
public:
    Processor(); ~Processor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Jackpot Lockstep"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    void updateTrackProperties (const TrackProperties& t) override { const juce::ScopedLock l (viewLock); if (t.name.isNotEmpty()) track = t.name; } juce::String trackName() const { const juce::ScopedLock l (viewLock); return track; }

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); } int vi (const char* id) const { return juce::roundToInt (value (id)); }
    void setP (const char* id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    void setRole (int r); bool isLead() const { return vi ("role") == LEAD; }
    std::shared_ptr<const View> view() const { const juce::ScopedLock l (viewLock); return vw; } std::atomic<int> gen { 0 };
    void forget(); void toggleSkip (int phrase);   // una frase: seguila / lasciala stare
    struct Mate { juce::String name; int role; float before, after; int matched, phrases; bool ready; }; std::vector<Mate> mates() const;   // chi c'e' nello stesso gruppo
    // stato: 0 mai sentita, 1 sta entrando, 2 pronta
    int status() const { return captured.load() == 0 ? 0 : busy.load() || rev.load() != doneRev.load() ? 1 : 2; } std::atomic<bool> busy { false }, wrongRate { false }, lost { false };
    std::atomic<juce::int64> playPos { -1 }; std::atomic<bool> playing { false }; double rate() const { return sr; }
    bool idle() const { return ! busy.load() && rev.load() == doneRev.load() && ! loadReq.load(); }   // per le prove
    static juce::File folder() { auto f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Lockstep").getChildFile ("Voci"); f.createDirectory(); return f; }
    juce::UndoManager undo { 30000, 40 }; juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout(); void run() override; void work(); void capture (const float* L, const float* R, int n, juce::int64 p, bool& changed);
    void saveTake(); void loadTake(); std::shared_ptr<const Heard> leadHeard (int& serial) const; std::vector<double> skips() const; juce::String readProp (const char*) const; void writeProp (const char*, const juce::var&);
    double sr = 48000; Take take; std::array<std::atomic<juce::uint8>, MAXC> state; std::atomic<int> rev { 0 }, doneRev { 0 }, captured { 0 }, pauses { 0 }; std::atomic<double> lastCap { 0 };
    // pezzi vuoti pronti per il thread audio: non alloca mai
    juce::AbstractFifo pf { 17 }; std::array<Chunk*, 17> pool {}; void refill(); Chunk* pop();
    std::vector<std::pair<Chunk*, double>> grave; juce::CriticalSection takeLock;
    mutable juce::SpinLock snapLock; std::shared_ptr<const Snap> snap, aSnap; std::vector<std::shared_ptr<const Snap>> keep; std::vector<float> dl, dr; float mix = 0; juce::int64 nextPos = -1; bool wasPlaying = false;
    // lavoro (thread a parte)
    std::shared_ptr<const Heard> heard; Heard judged; Match match; TimeMap map; std::shared_ptr<const Moved> moved; int heardSerial = 0, seenLead = -1; bool first = false; std::atomic<int> capPause { 0 };
    struct Want { int role = -1, group = -1; float align = -1, maxMs = -1; GainSet g; juce::String skip; bool operator== (const Want& o) const { return role == o.role && group == o.group && align == o.align && maxMs == o.maxMs && g == o.g && skip == o.skip; } } last;
    mutable juce::CriticalSection viewLock; std::shared_ptr<const View> vw; juce::String track, uid { juce::Uuid().toString() }; std::atomic<bool> loadReq { false }; mutable juce::CriticalSection propLock; std::map<juce::String, juce::String> props;
    mutable juce::CriticalSection shareLock; std::shared_ptr<const Heard> shared; int sharedSerial = 0;
};
}
