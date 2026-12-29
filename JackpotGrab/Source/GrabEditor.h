#pragma once
#include "GrabProcessor.h"
#include "JackpotScale.h"
#include "Skin.h"
#include "JackpotKit.h"
#include "PresetBrowser.h"

namespace jgrab
{
using namespace jkit;
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
class Editor;

// l'onda grande: cursori, zoom, sillabe, e davanti alla voce l'effetto disegnato dove cadra'
class WaveView : public juce::Component
{
public:
    explicit WaveView (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseMagnify (const juce::MouseEvent&, float) override;
    float X (double t) const; double T (float x) const; void zoom (double centre, double k); void pan (double dt); void clampView();
    Editor& ed; int edge = 0; bool moved = false; double t0 = 0, va = 0, vb = 0; int pt = -1; Curve cv0;   // pt: punto della curva che si sta muovendo
    juce::Rectangle<float> fxArea() const; int pointAt (juce::Point<float>) const; juce::Point<float> ptPos (std::pair<float, float>) const;
    jlook::StaticLayer layer; neo::Bloom bloom;
};
class Overview : public juce::Component   // tutta la registrazione, col riquadro di quello che si vede sopra
{
public:
    explicit Overview (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { go (e); } void mouseDrag (const juce::MouseEvent& e) override { go (e); } void go (const juce::MouseEvent&);
    Editor& ed; jlook::StaticLayer layer;
};
class DragZone : public juce::Component
{
public:
    explicit DragZone (Editor& e) : ed (e) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    Editor& ed; bool dragging = false; jlook::StaticLayer layer;
};
class Btn : public juce::Component
{
public:
    Btn (std::function<juce::String()> t, std::function<juce::Colour()> c, std::function<void()> k, std::function<bool()> l = {}, float fs = 11.5f) : text (std::move (t)), col (std::move (c)), click (std::move (k)), lit (std::move (l)), size (fs) { setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics& g) override { jlook::button (g, getLocalBounds().toFloat().reduced (1), col(), lit && lit(), isMouseOver(), text(), uf (size)); }
    void mouseDown (const juce::MouseEvent&) override { click(); repaint(); }
    std::function<juce::String()> text; std::function<juce::Colour()> col; std::function<void()> click; std::function<bool()> lit; float size;
};

class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&); ~Editor() override { stopTimer(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override; void resized() override; void mouseDown (const juce::MouseEvent&) override;
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return ! drag.dragging && f.size() > 0 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a"); }
    void fileDragEnter (const juce::StringArray&, int, int) override { over = true; wave.repaint(); } void fileDragExit (const juce::StringArray&) override { over = false; wave.repaint(); }
    void filesDropped (const juce::StringArray& f, int, int) override { over = false; proc.loadFile (juce::File (f[0])); repaintAll(); }
    static constexpr int W = 1180, H = 880;
    jlook::LnF lnf; juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc; jlook::Scaler scaler { *this, "grab", W, H }; jlook::SizeChip sizeChip { scaler };
    WaveView wave { *this }; Overview over1 { *this }; DragZone drag { *this }; jbrowse::Browser browser;
    juce::Colour acc() const { const int m = proc.vi ("mode"); return m == REVERSE ? C::violet : m == STUTTER ? C::amber : C::green; }
    juce::Colour fxCol() const { const int m = proc.vi ("mode"); return m == REVERSE ? C::phos : m == STUTTER ? C::red : C::phos; }
    // dati pronti per il disegno
    SourcePtr src; ClipPtr clip; std::vector<float> cLo, cHi; int seen = -1; void pull();
    std::vector<float> live;   // livello mentre registra
    int curSyl() const; void stepSyl (int d); void fitSel(); void fitAll(); void repaintAll();
    bool curveOn = false; void toggleCurve(); void shape (int);
    bool over = false; float zoomY = 1;   // onda sempre grande, anche se la voce e' registrata piano
private:
    void timerCallback() override; void setupBrowser(); void askName(); void drawStatic (juce::Graphics&); void layoutMode();
    juce::RangedAudioParameter* P (const char* id) { return proc.apvts.getParameter (id); }
    Knob* knob (const char* id, const char* label, int group, bool big = false, bool bip = false, std::function<juce::String (float)> f = {});
    struct K { std::unique_ptr<Knob> k; int group; juce::String id; }; std::vector<K> knobs;   // group: 0 reverse, 1 stutter, 2 sempre, 3 coro, 4 telefono, 5 reverse verb, 6 delay, 7 tremolo
    std::vector<std::unique_ptr<Btn>> btn; std::unique_ptr<Segs> segLen, segRate, segPan, segDRate; std::vector<std::unique_ptr<Switch>> sw;
    juce::Rectangle<int> prevR { 330, 22, 28, 32 }, presetR { 360, 22, 300, 32 }, nextR { 662, 22, 28, 32 }, undoR { 704, 22, 78, 32 }, redoR { 786, 22, 78, 32 }, themeR { 1066, 24, 90, 28 };
    jlook::StaticLayer bg; int shownMode = -1, tick = 0, lastTheme = -1; juce::uint32 parSig = 0;
};
}
