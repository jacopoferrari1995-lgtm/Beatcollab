#pragma once
#include "FluxProcessor.h"
#include "Skin.h"
#include "JackpotScale.h"
#include "Neo.h"

namespace flux
{
// Interfaccia in quattro passi da sinistra a destra, dall'alto in basso:
// 1 PARTI DA (groove, giro, tonalita', half)  2 GENERA (casuale, nuova idea, cronologia)  3 PORTA FUORI (anteprima, formato, trascina)
// le corsie divise per gruppo (batteria, basso, armonia, melodia, fx), a destra 4 FALLO VIVERE (macro, sezioni, memoria) e le relazioni,
// sotto il suono interno.
class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); removeMouseListener (&undoMark); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (editLane >= 0 && editKey (k)) return true;
        if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z')) { proc.undo.beginNewTransaction(); if (k.getModifiers().isShiftDown()) proc.undo.redo(); else proc.undo.undo(); repaint(); return true; }
        return false;
    }
    struct UndoMark : juce::MouseListener
    {
        Processor* p = nullptr; double lastWheel = 0;
        void mouseDown (const juce::MouseEvent&) override { if (p) p->undo.beginNewTransaction(); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { const double t = juce::Time::getMillisecondCounterHiRes(); if (p && t - lastWheel > 600) p->undo.beginNewTransaction(); lastWheel = t; }
    } undoMark;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    // ---- modifica delle note (si apre con un clic sul rullo di una corsia)
    int editLane = -1, downLane = -1; std::vector<Note> edNotes; std::vector<int> sel; float edGrid = 0.25f; bool edScale = true;
    int edMode = 0, edHit = -1, edLo = 48, edHi = 84; juce::Point<float> edDown; std::vector<Note> edOrig; juce::Rectangle<float> band; bool edChanged = false;
    juce::Rectangle<float> edR { 24, 152, 880, 512 }, edGridR { 84, 196, 808, 444 }, edDnR, edUpR, edGridChipR, edScaleR, edDelR, edAllR, edDoneR;
    void openEditor (int lane); void closeEditor(); void edRange(); void edCommit(); bool editKey (const juce::KeyPress&);
    void paintEditor (juce::Graphics&);
    // ---- analisi di un file trascinato
    juce::Rectangle<float> openFileR { 990, 22, 154, 22 }, fixR { 600, 160, 290, 18 }, anKeyR, anGrooveR, anBuildR, anGiroR, anCloseR; std::vector<juce::Rectangle<float>> anChordR;
    int anGroove = -1; void openAnalysis (const juce::File&); void paintAnalysis (juce::Graphics&); bool anMouseDown (juce::Point<float>); void edMouseDown (const juce::MouseEvent&, juce::Point<float>); void edMouseDrag (const juce::MouseEvent&, juce::Point<float>); void edMouseUp (juce::Point<float>);
    float edX (float t) const { return edGridR.getX() + edGridR.getWidth() * t / (BARS * BPB); }
    float edRowH() const { return edGridR.getHeight() / (float) (edHi - edLo + 1); }
    float edY (int p) const { return edGridR.getBottom() - (p - edLo + 1) * edRowH(); }
    int edNoteAt (juce::Point<float> p, bool& edge) const;
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& x : f) if (juce::File (x).hasFileExtension ("mid;midi;wav;aif;aiff;flac;mp3;ogg")) return true; return false; }
    void filesDropped (const juce::StringArray& f, int x, int y) override;
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    void soundMenu (int lane);
    std::unique_ptr<juce::FileChooser> chooser;
    static constexpr int W = 1280, H = 800;
    juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc;
    jlook::Scaler scaler { *this, "flux2", W, H };
    jlook::SizeChip sizeChip { scaler };
    juce::OwnedArray<neo::Knob> knobs;
    // 1 parti da
    juce::Rectangle<float> grooveR, giroR, keyR, halfR;
    // 2 genera
    juce::Rectangle<float> casR, ideaR, presetR, prevR, nextR, varR, abR, humR;
    // 3 porta fuori
    juce::Rectangle<float> playR, fmtR, midiR;
    // corsie
    juce::Rectangle<float> laneR[NL], nameR[NL], muteR[NL], varLR[NL], diceR[NL], lockR[NL], groupR[kGroups];
    // 5 brano
    juce::Rectangle<float> songOnR, formR, addPartR, songDragR, timelineR; std::vector<juce::Rectangle<float>> partR;
    void partMenu (int i);
    juce::Rectangle<float> lockOf (juce::Rectangle<float> r) const { return r.removeFromRight (20); }
    // fallo vivere, suono
    juce::Rectangle<float> secR[NSEC], memR[8], addR, drumR, soundR, volR, fxR, followR, kitR, themeR; float volStart = 0, humStart = 0, fxStart = 0;
    struct RuleUI { juce::Rectangle<float> on, from, to, type, del; }; std::vector<RuleUI> ruleUI;
    bool dragging = false; int dragLane = -2, flash = 0, flashIdea = 0; juce::String info;
    static juce::Colour groupCol (int g);
    static juce::Colour laneCol (int l);
    juce::Image bg; float bgScale = 0; int bgTheme = -1; void paintStatic (juce::Graphics&);
private:
    void timerCallback() override;
};
}
