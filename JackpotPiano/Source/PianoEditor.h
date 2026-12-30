#pragma once
#include "PianoProcessor.h"
#include "JackpotScale.h"
#include "Skin.h"
#include "JackpotKit.h"
#include "PresetBrowser.h"
#include "GtrDuoUi.h"

namespace pno
{
using namespace jkit;
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, public juce::FileDragAndDropTarget, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); removeMouseListener (&undoMark); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverSlot = -1; hoverId = -1; }
    bool keyPressed (const juce::KeyPress&) override;
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    static constexpr int W = 1180, H = 944;
    juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc;
    jlook::Scaler scaler { *this, "piano", W, H };
    jlook::SizeChip sizeChip { scaler };
    juce::OwnedArray<jkit::Knob> knobs;
    jbrowse::Browser browser;
    juce::Rectangle<float> keyR[12], scaleR[kScales], genreR, moodR, halfR, barsR[4], perBarR[3], stripR, durR[6], splitR, mergeR, delR, strumR, addR, remR, lockR, octR[3], kbR;
    juce::Rectangle<float> modeR[kPModes], styleR, voiceR, secR, secDiceR, ritR, ritDiceR, rotR, writeR, gridBtnR, rollR, dragR, spazioR[3], fmtR, handR[4], genR, varR, rndR, playR, liveR, midiR, keysR, snapR, resetEditR, listenR, followR, soundR[kPSounds];
    juce::Rectangle<float> presetR, prevR, nextR, undoR, redoR, themeR;
    int hoverSlot = -1, selSlot = 0, hoverId = -1, bgTheme = -1; bool dragging = false; juce::String info;
    juce::Image bg; float bgScale = 0; void paintStatic (juce::Graphics&);
    void setupBrowser(); void askPresetName(); void doUndo (bool redo); void slotMenu (int i, juce::Rectangle<float> at = {}); void repaintAll();
    void genreMenu(); void moodMenu(); void styleMenu(); void voiceMenu(); void figMenu(); void lhMenu(); void ritMenu(); void askFigure(); void randomFig();
    void drawKeys (juce::Graphics&, const Part&, int slot); void drawRoll (juce::Graphics&, const Part&); void drawGrid (juce::Graphics&);
    bool gridEdit = false; int gridPaint = -1; juce::Rectangle<float> gridCell (int row, int k) const;
    // piano roll modificabile
    Part edPart; bool editing = false; int editMode = 0; std::vector<int> sel; std::vector<Ev> orig; int hitIdx = -1;
    struct Sig { double beat; int note; }; std::vector<Sig> selSig;
    juce::Rectangle<float> marquee; int rollLo = 36, rollHi = 84; int snapIdx = 0;
    std::vector<std::pair<juce::Rectangle<float>, int>> chordLabels;   // sopra il piano roll: riquadro, cella del giro
    // trascinare gli accordi: nel giro e sopra il piano roll (kind 1 = inizio, 2 = bordo destro)
    struct ChordDrag { int kind = 0, cell = 0; bool moved = false; float ppb = 1, x0 = 0; double d = 0; Cells orig, prev; juce::Rectangle<float> at; } cd;
    juce::Rectangle<float> cellRect (const Cells& c, int k) const { const double L = juce::jmax (0.25, cellsLen (c)); const float x = stripR.getX() + (float) (cellStart (c, k) / L) * stripR.getWidth(); return { x, stripR.getY(), (float) (c[(size_t) k].beats / L) * stripR.getWidth(), stripR.getHeight() }; }
    int stripCell (juce::Point<float> p) const { if (! stripR.contains (p)) return -1; const auto c = proc.giro(); for (int k = 0; k < (int) c.size(); ++k) if (cellRect (c, k).contains (p)) return k; return -1; }
    EarBar<Editor> ear { *this }; SezBar<Editor> sezB { *this }; int who() const { return W_PIANO; }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return EarBar<Editor>::isMidi (f); }
    void fileDragEnter (const juce::StringArray&, int, int) override { ear.over = ! dragging; repaint(); } void fileDragExit (const juce::StringArray&) override { ear.over = false; repaint(); }
    void filesDropped (const juce::StringArray& f, int, int) override { ear.over = false; for (auto& x : f) if (x.endsWithIgnoreCase (".mid") || x.endsWithIgnoreCase (".midi")) { proc.duo.hearFile (juce::File (x)); break; } repaint(); }
    void commitCells (Cells c); void strumMenu(); void startChordDrag (juce::Point<float> p, int cell, juce::Rectangle<float> r, float ppb); void drawStrum (juce::Graphics&, juce::Rectangle<float>, int, juce::Colour);
    double grid() const { static const double g[4] = { 0.25, 0.5, 1.0 / 3.0, 0.0 }; return g[snapIdx]; }
    double snapB (double b) const { const double g = grid(); return g > 0 ? std::round (b / g) * g : b; }
    float bx (double b, double L) const { return rollR.getX() + (float) (b / L) * rollR.getWidth(); }
    double xb (float x, double L) const { return (x - rollR.getX()) / rollR.getWidth() * L; }
    float ny (int n) const { return rollR.getBottom() - (n - rollLo + 1) * rollR.getHeight() / (float) (rollHi - rollLo + 1); }
    int yn (float y) const { return rollLo - 1 + (int) std::ceil ((rollR.getBottom() - y) / (rollR.getHeight() / (float) (rollHi - rollLo + 1))); }
    juce::Rectangle<float> noteRect (const Ev& e, double L) const { const float x = bx (e.beat, L); return { x, ny (e.note), juce::jmax (3.0f, bx (e.beat + e.len, L) - x), juce::jmax (1.5f, rollR.getHeight() / (float) (rollHi - rollLo + 1) - 0.5f) }; }
    int hitNote (const Part& P, juce::Point<float> p) const { for (int i = (int) P.ev.size() - 1; i >= 0; --i) if (noteRect (P.ev[(size_t) i], P.len()).expanded (1, 1).contains (p)) return i; return -1; }
    void resolveSel (const Part& P); void storeSig (const Part& P); void commitEdit(); void deleteSelected();
    int scaleShift (int note, int steps) const; int stepsBetween (int a, int b) const; int snapScale (int n) const;
    struct UndoMark : juce::MouseListener
    {
        Processor* p = nullptr; double lastWheel = 0;
        void mouseDown (const juce::MouseEvent&) override { if (p) p->undo.beginNewTransaction(); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { const double t = juce::Time::getMillisecondCounterHiRes(); if (p && t - lastWheel > 600) p->undo.beginNewTransaction(); lastWheel = t; }
    } undoMark;
private:
    void timerCallback() override;
};
}
