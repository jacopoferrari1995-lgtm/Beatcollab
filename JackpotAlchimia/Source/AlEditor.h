#pragma once
#include "AlProcessor.h"
#include "JackpotScale.h"
#include "Neo.h"

namespace alc
{
class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    static constexpr int W = 1200, H = 780;
    juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc;
    jlook::Scaler scaler { *this, "alchimia", W, H };
    jlook::SizeChip sizeChip { scaler };
    int sel = 0, browserFor = -1, macroSel = 0, hoverMod = -1;
    bool showBrowser = false;
    // zone cliccabili
    juce::Rectangle<float> vialR[kSlots], parR[kSlots], lampR[kSlots], presetR, prevR, nextR, diceR, initR, inR, outR, mixR, macroR[kMacros], onR, slotMixR, sDiceR, changeR, removeR, dupR;
    struct KnobHit { juce::Rectangle<float> r; int param; }; std::vector<KnobHit> knobHits;
    struct LinkHit { juce::Rectangle<float> r; int idx; }; std::vector<LinkHit> linkHits;
    struct ModHit { juce::Rectangle<float> r; int type; }; std::vector<ModHit> modHits;
    // trascinamento
    enum Drag { D_NONE, D_KNOB, D_SLOTMIX, D_MACRO, D_IN, D_OUT, D_MIX, D_VIAL } drag = D_NONE;
    int dragParam = -1, dragFrom = -1, dropAt = -1; float dragStart = 0, dragY = 0, dragX = 0; bool dragMoved = false;
    float phase = 0; float bub[kSlots][6] {};
    juce::Image bg; float bgScale = 0;
private:
    void timerCallback() override;
    void paintStatic (juce::Graphics&);
    void paintVial (juce::Graphics&, int k);
    void paintLab (juce::Graphics&);
    void paintBrowser (juce::Graphics&);
    void paintMacros (juce::Graphics&);
    void knob (juce::Graphics&, juce::Rectangle<float> r, float v, const juce::String& label, const juce::String& val, juce::Colour c, bool linked, float base = -1);
    void presetMenu();
    void slotMenu (int k);
    void knobMenu (int param);
    float* dragTarget = nullptr;
};
}
