#pragma once
#include "GrabProcessor.h"
#include "JackpotScale.h"
#include "Skin.h"
#include "JackpotKit.h"
#include "PresetBrowser.h"

namespace jgrab
{
class Editor;
struct Drawn { Processor::Shown p; std::vector<float> lo, hi; int lane = 0; double from = 0, to = 0; };   // un pezzo pronto da disegnare; from/to: dove cade l'effetto, in secondi dentro la registrazione

// la voce registrata: un clic su una parola ci mette l'effetto, sotto ci sono gli effetti messi, come clip
class WaveView : public juce::Component
{
public:
    explicit WaveView (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseMagnify (const juce::MouseEvent&, float) override;
    float X (double t) const; double T (float x) const; void zoom (double centre, double k); void pan (double dt); void clampView(); void range (double& lo, double& hi) const;
    Editor& ed; bool dragging = false; jlook::StaticLayer layer; int hovW = -1, hovB = -1; bool hovX = false;
    static constexpr float kTop = 22, kLane = 24, kBar = 20; static constexpr int kLanes = 3; float waveBot() const { return getHeight() - kBar - kLanes * (kLane + 3) - 16; } juce::Rectangle<float> block (int i) const; juce::Rectangle<float> cross (juce::Rectangle<float> b) const { return b.withLeft (b.getRight() - 22); }
private:
    enum { NONE, EDGE_A, EDGE_B, NEW, PAN, CURVE, BAR, BLOCK }; int what = NONE; bool moved = false; double t0 = 0, t1 = 0, va = 0, vb = 0; int pt = -1, blk = -1; Curve cv0;
    int blockAt (juce::Point<float>) const; int wordAt (double t) const; juce::Rectangle<float> fxArea() const; int pointAt (juce::Point<float>) const; juce::Point<float> ptPos (std::pair<float, float>) const; void menu (int i);
};
// una striscia che si riempie. on: il parametro che accende l'effetto (a zero e' spento)
class Strip : public juce::Component
{
public:
    enum Kind { FILL, SWITCH, CHOICE };
    Strip (Editor& e, const char* pid, juce::String n, juce::String h, std::function<juce::String (float)> w, Kind k = FILL, const char* onId = nullptr, float fs = 15) : ed (e), id (pid), onP (onId), name (std::move (n)), help (std::move (h)), words (std::move (w)), kind (k), size (fs) { setMouseCursor (k == FILL ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void set (float x); juce::RangedAudioParameter* par (const char* which) const; bool lit() const;
    Editor& ed; const char* id; const char* onP; const char* dep = nullptr; juce::String name, help; std::function<juce::String (float)> words; Kind kind; float size;
};
class Btn : public juce::Component
{
public:
    Btn (Editor& e, std::function<juce::String()> t, juce::String h, std::function<void()> k, std::function<bool()> l = {}, std::function<juce::Colour()> c = {}, float fs = 15) : ed (e), text (std::move (t)), help (std::move (h)), click (std::move (k)), lit (std::move (l)), col (std::move (c)), size (fs) { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override { if (isEnabled()) click(); repaint(); }
    Editor& ed; std::function<juce::String()> text; juce::String help; std::function<void()> click; std::function<bool()> lit; std::function<juce::Colour()> col; float size;
};
// il disegno dell'effetto: i colpi (o gli echi, o la salita) con l'onda vera della parola. Si trascina per averne di piu', si clicca la parola per spostarli prima o dopo
class Pattern : public juce::Component
{
public:
    explicit Pattern (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hov = -1; repaint(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    Editor& ed; juce::String help() const;
private:
    enum { MENO = 1000, PIU, PRIMA, DOPO, PAROLA, QUADRO }; juce::Rectangle<float> sign (int) const, side (int) const; int hov = -1; int n0 = 0; bool drag = false; double acc = 0;
    const char* countId() const; int count() const; void setCount (int n); juce::Rectangle<float> area() const; juce::Rectangle<float> cell (int rate) const; juce::Rectangle<float> wordR; int hit (juce::Point<float>) const; float wave (double secs) const;
};
class DragZone : public juce::Component
{
public:
    explicit DragZone (Editor& e) : ed (e) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; Editor& ed; juce::String shown;
};
class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&); ~Editor() override { stopTimer(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override; void resized() override; void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); }
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return ! wave.dragging && f.size() > 0 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a"); }
    void fileDragEnter (const juce::StringArray&, int, int) override { over = true; wave.repaint(); } void fileDragExit (const juce::StringArray&) override { over = false; wave.repaint(); }
    void filesDropped (const juce::StringArray& f, int, int) override { over = false; proc.loadFile (juce::File (f[0])); repaintAll(); }
    static constexpr int W = 1180, H = 900;
    jlook::LnF lnf; juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc; jlook::Scaler scaler { *this, "grab", W, H }; jlook::SizeChip sizeChip { scaler };
    WaveView wave { *this }; DragZone drag { *this }; Pattern pattern { *this }; jbrowse::Browser browser;
    juce::Colour acc() const { return modeCol (proc.vi ("mode")); } static juce::Colour modeCol (int m) { return m == REVERSE ? juce::Colour (0xffb9a2ff) : m == STUTTER ? juce::Colour (0xffffc35e) : juce::Colour (0xff72e0b6); }
    SourcePtr src; std::vector<Drawn> dr; int seen = -1; void pull(); std::vector<float> live; void repaintAll(); void fitAll(); void fitSel();
    bool curveOn = false; void setCurveOn (bool); void shape (int); bool over = false; float zoomY = 1; void say (const juce::String& s, int secs = 6) { note = s; noteTill = tick + secs * 30; repaint(); }
    bool sendOut (int which, juce::Component& from);   // trascina fuori un WAV
    void timerCallback() override; juce::String info() const; juce::String helpText() const; std::vector<std::unique_ptr<Strip>> strips; std::vector<std::unique_ptr<Btn>> btn; void layoutMode();
private:
    void setupBrowser(); void askName(); juce::RangedAudioParameter* P (const char* id) { return proc.apvts.getParameter (id); }
    struct Tok { juce::Rectangle<float> r; juce::String id; }; std::vector<Tok> toks; void tokMenu (const Tok&);
    juce::Rectangle<float> presetR { 0, 0, 0, 0 }, themeR { 1066, 20, 90, 26 }; int hot = -1, shownMode = -1, tick = 0, noteTill = 0, lastPieces = -1, lastRec = 0; juce::uint32 parSig = 0; juce::String note, lastHelp; jlook::StaticLayer bg;
};
}
