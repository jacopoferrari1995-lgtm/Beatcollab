#pragma once
#include "VxAnalysis.h"
#include "RadarLog.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <set>

namespace vx
{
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
    const juce::String getName() const override { return "Jackpot Mix Radar Voce"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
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
    int soloNow() const { return juce::roundToInt (v ("solo")); }

    Analyzer ana; Report rep; std::set<juce::String> dismissed; radarlog::Log log;
    std::atomic<float> lvlNow { -120 }, pkNow { -120 }, soloHz { 0 }; std::atomic<bool> playing { false }; std::atomic<int> barNow { 0 };
    void clearAll() { ana.requestReset(); rep = {}; dismissed.clear(); log.clear(); }
    void logReport() { if (rep.ready) log.merge (rep.advice, rep.seconds, playing.load() ? barNow.load() : 0, [] (const Advice& a) { return a.zone; }); }
    juce::String reportText() const;
    Report makeReport() { ana.pump(); return ana.analyse (juce::roundToInt (v ("style")), juce::roundToInt (v ("key"))); }
    void timerCallbackForTest() { timerCallback(); }
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    double sr = 48000; int tick = 0;
    // ascolto di una zona (LR4) o di una risonanza (passa-banda stretto)
    Biq sf[2][4]; int soloCur = 0; float soloHzCur = 0, soloG = 0, dryG = 1; void setSolo (int z, float hz);
};
}
