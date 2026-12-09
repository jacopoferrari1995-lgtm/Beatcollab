#pragma once
#include "MrProcessor.h"
#include "Skin.h"
#include "JackpotScale.h"
#include "Neo.h"
#include "RadarLogView.h"

namespace mr
{
class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    static constexpr int W = 1180, H = 860;
    juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc;
    jlook::Scaler scaler { *this, "mixradar", W, H };
    jlook::SizeChip sizeChip { scaler };
    juce::Rectangle<float> modeR[2], roleR[kRoles], clearR, themeR, viewR[2], refR[kRefs], spanR[2], fasciaR[NF], chartR; bool hoverTheme = false;
    int view = 0;   // radar: 0 analisi del master, 1 tracce (sensori)
    juce::Rectangle<float> trackR, loadR, abR, monoR, timeR, showR; int hoverBar = -1; bool dragOver = false, showHidden = false;
    struct AdvHit { juce::Rectangle<float> card, close; juce::String key; int fascia; float hz; }; std::vector<AdvHit> advHits; juce::String selKey; float selHz = 0;
    std::unique_ptr<juce::FileChooser> chooser; void chooseReference();
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hoverBar = -1; }
    void paintMaster (juce::Graphics&);
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    radarlog::View lv;
    float smB[MAXS][NB] {}; float smM[NB] {};
    static juce::Colour roleCol (int r);
    juce::Image bg; float bgScale = 0; int bgMode = -1, bgTheme = -1; void paintStatic (juce::Graphics&);
    void paintRadar (juce::Graphics&); void paintSensor (juce::Graphics&);
private:
    void timerCallback() override;
};
}
