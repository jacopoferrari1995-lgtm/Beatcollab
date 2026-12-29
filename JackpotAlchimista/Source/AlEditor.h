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
    static constexpr int W = 1200, H = 812;
    juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc;
    jlook::Scaler scaler { *this, "alchimista", W, H };
    jlook::SizeChip sizeChip { scaler };
    int sel = 0, browserFor = -1, browserCat = 0, hoverMod = -1, hoverCard = -1;
    bool showBrowser = false;
    juce::Rectangle<float> cardR[kSlots], parR[kSlots], lampR[kSlots], presetR, prevR, nextR, diceR, initR, saveR, inR, outR, mixR,
                           macroR[kMacros], macroNameR[kMacros], onR, sDiceR, changeR, removeR, dupR, slotMixR, chaosR, chaosRateR, padR, xSelR, ySelR, quickR[8], catR[kCats], closeR;
    struct KnobHit { juce::Rectangle<float> r; int param; }; std::vector<KnobHit> knobHits;
    struct ModHit { juce::Rectangle<float> r; int type; }; std::vector<ModHit> modHits;
    enum Drag { D_NONE, D_KNOB, D_SLOTMIX, D_CHAOS, D_MACRO, D_IN, D_OUT, D_MIX, D_CARD, D_PAD, D_CARDMIX } drag = D_NONE;
    int dragParam = -1, dragFrom = -1, dropAt = -1; float dragStart = 0, dragY = 0, dragX = 0; bool dragMoved = false;
    float phase = 0; std::vector<juce::Point<float>> trail;
    juce::Image bg; float bgScale = 0;
private:
    void timerCallback() override;
    juce::Rectangle<float> cardMixR (int k) const { return { cardR[k].getX() + 8, cardR[k].getBottom() - 24, cardR[k].getWidth() - 16, 18 }; } juce::String helpAt (juce::Point<float>) const, help, linkText (int m) const; void doMix (int k, float x01);
    void paintStatic (juce::Graphics&);
    void paintCard (juce::Graphics&, int k);
    void paintFace (juce::Graphics&);
    void paintPad (juce::Graphics&);
    void paintBrowser (juce::Graphics&);
    void paintBottom (juce::Graphics&);
    void knob (juce::Graphics&, juce::Rectangle<float> r, float v, const juce::String& label, const juce::String& val, juce::Colour c, bool linked, float chaosOff = 0);
    void presetMenu();
    void cardMenu (int k);
    void knobMenu (int param);
    void axisMenu (bool x);
    void linksMenu (int m);
    void savePreset();
    void setPad (juce::Point<float> p);
    std::unique_ptr<juce::AlertWindow> askName;
};
}
