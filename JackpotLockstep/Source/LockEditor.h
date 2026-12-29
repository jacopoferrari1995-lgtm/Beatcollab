#pragma once
#include "LockProcessor.h"
#include "JackpotScale.h"
#include "Skin.h"
#include "JackpotKit.h"

namespace lk
{
class Editor;
// le due voci, una sopra l'altra, cucite sillaba per sillaba: filo dritto = insieme, filo storto = fuori
class Board : public juce::Component
{
public:
    explicit Board (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hov = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseMagnify (const juce::MouseEvent&, float) override; void mouseDoubleClick (const juce::MouseEvent&) override { fit(); }
    void fit(); void zoom (double at, double k); void clampView(); double a = 0, b = 10; bool fitted = false;
    float X (double t) const { return (float) ((t - a) / (b - a) * getWidth()); } double T (float x) const { return a + (b - a) * x / juce::jmax (1, getWidth()); }
    Editor& ed; int hov = -1; private: int phraseAt (juce::Point<float>) const; double a0 = 0, b0 = 0; bool moved = false, bar = false; void lane (juce::Graphics&, const Heard&, float yBase, float h, bool up, juce::Colour, const TimeMap*, bool cuts); void range (double&, double&) const;
};
// una striscia che si riempie: il nome a sinistra, cosa fa a destra
class Strip : public juce::Component
{
public:
    Strip (Editor& e, const char* pid, juce::String n, std::function<juce::String (float)> w, float fs) : ed (e), id (pid), name (std::move (n)), words (std::move (w)), size (fs) { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void set (float x); juce::RangedAudioParameter* par() const;
    Editor& ed; const char* id; juce::String name; std::function<juce::String (float)> words; float size;
};
class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&); ~Editor() override { stopTimer(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override; void resized() override; void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); } void timerCallback() override;
    static constexpr int W = 1180, H = 660;
    jlook::LnF lnf; juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts; Processor& proc; jlook::Scaler scaler { *this, "lockstep", W, H }; jlook::SizeChip sizeChip { scaler };
    Board board { *this }; std::vector<std::unique_ptr<Strip>> strips; std::shared_ptr<const View> v; void layoutRole();
private:
    juce::Rectangle<float> roleR, groupR, beforeR, forgetR, themeR { 1066, 20, 90, 26 }; jlook::StaticLayer bg; int seen = -2, tick = 0, role = -1; juce::String info() const; int hot = -1;
};
}
