#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "HackDSP.h"

namespace jhack
{
struct Preset { juce::String name, cat; std::vector<std::pair<juce::String, float>> v; juce::String note; };
const std::vector<Preset>& presets();

class Processor : public juce::AudioProcessor
{
public:
    Processor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Jackpot Cybernet Cyber Hack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return (int) presets().size(); }
    int getCurrentProgram() override { return juce::jmax (0, preset); }
    void setCurrentProgram (int i) override { loadPreset (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, (int) presets().size()) ? presets()[(size_t) i].name : ""; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadPreset (int i);
    static juce::File presetFolder() { auto f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Cyber Hack Preset"); f.createDirectory(); return f; }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& f);
    juce::String tempName;
    juce::String currentName() const { return tempName.isNotEmpty() ? tempName : userName.isNotEmpty() ? userName : (juce::isPositiveAndBelow (preset, (int) presets().size()) ? presets()[(size_t) preset].name : juce::String ("INIT")); }
    juce::String userName;
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    void setP (const juce::String& id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    Settings settings() const;
    static juce::StringArray allIds() { juce::StringArray a; for (int i = 0; i < kSteps; ++i) a.add ("s" + juce::String (i)); a.addArray ({ "mix", "bits", "grid", "density", "out" }); return a; }
    void bruteForce();   // pattern a caso con la densita' scelta

    juce::UndoManager undo { 200000, 60 };
    juce::AudioProcessorValueTreeState apvts;
    int preset = 0;
    Engine eng;
    std::atomic<float> uiIn { 0 }, uiOut { 0 }; double hostBpm = 120, hostPpq = 0; bool hostPlaying = false; juce::Random rng;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
};
}
