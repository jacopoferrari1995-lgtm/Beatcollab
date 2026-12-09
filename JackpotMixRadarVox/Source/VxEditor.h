#pragma once
#include "VxProcessor.h"
#include "Skin.h"
#include "JackpotScale.h"
#include "Neo.h"
#include "RadarLogView.h"

namespace vx
{
class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    radarlog::View lv;
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    static constexpr int W = 1180, H = 860;
    juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc;
    jlook::Scaler scaler { *this, "mixradarvoce", W, H };
    jlook::SizeChip sizeChip { scaler };
    juce::Rectangle<float> styleR[kStyles], clearR, themeR, zoneR[NZ], chartR, keyR, showR; bool hoverTheme = false, showHidden = false;
    struct AdvHit { juce::Rectangle<float> card, close; juce::String key; int zone; float hz; bool res; }; std::vector<AdvHit> advHits; juce::String selKey; float selHz = 0;
    std::vector<std::pair<juce::Rectangle<float>, float>> resHits;
    juce::Image bg; float bgScale = 0; int bgTheme = -1; void paintStatic (juce::Graphics&);
private:
    void timerCallback() override;
    void listenZone (int z); void listenHz (float hz);
};
}
