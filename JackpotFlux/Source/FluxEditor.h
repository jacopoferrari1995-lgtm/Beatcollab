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
// menu a tendina nello stile di Flux: pannello scuro arrotondato, voci larghe, la voce sotto il mouse con la barra colorata,
// segno di spunta, freccia dei sottomenu, titoli di sezione piccoli e spaziati
struct MenuLook : juce::LookAndFeel_V4
{
    juce::Colour accent { 0xff3ee8ff };
    juce::Font getPopupMenuFont() override { return neo::f (12.5f, 0); }
    int getPopupMenuBorderSizeWithOptions (const juce::PopupMenu::Options&) override { return 7; }
    int getPopupMenuBorderSize() override { return 7; }
    void getIdealPopupMenuItemSize (const juce::String& text, bool sep, int standardH, int& w, int& h) override
    {
        if (sep) { w = 50; h = 11; return; }
        h = standardH > 0 ? standardH : 28;
        w = juce::GlyphArrangement::getStringWidthInt (getPopupMenuFont(), text) + 70;
    }
    void drawPopupMenuBackgroundWithOptions (juce::Graphics& g, int w, int h, const juce::PopupMenu::Options&) override { drawPopupMenuBackground (g, w, h); }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
        g.fillAll (neo::K::bg0);
        juce::ColourGradient cg (neo::K::panel0.brighter (0.06f), 0, 0, neo::K::panel1, 0, (float) h, false); g.setGradientFill (cg); g.fillRect (r);
        g.setColour (accent.withAlpha (0.10f)); g.fillRect (r.withHeight (2.0f));
        g.setColour (neo::K::hi.withAlpha (0.10f)); g.drawRect (r, 1.0f);
    }
    void drawPopupMenuSectionHeaderWithOptions (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name, const juce::PopupMenu::Options&) override { drawPopupMenuSectionHeader (g, area, name); }
    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) override
    {
        g.setFont (neo::cap (8.0f)); g.setColour (accent.withAlpha (0.9f));
        g.drawFittedText (name.toUpperCase(), area.reduced (14, 0).withTrimmedTop (4), juce::Justification::bottomLeft, 1);
    }
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
                            const juce::String& text, const juce::String& shortcut, const juce::Drawable*, const juce::Colour*) override
    {
        auto r = area.toFloat();
        if (isSeparator) { g.setColour (neo::K::hi.withAlpha (0.08f)); g.fillRect (r.reduced (12, 0).withSizeKeepingCentre (r.getWidth() - 24, 1.0f)); return; }
        const auto hl = r.reduced (4, 1.5f);
        if (isHighlighted && isActive)
        {
            g.setColour (accent.withAlpha (0.16f)); g.fillRoundedRectangle (hl, 6);
            g.setColour (accent); g.fillRoundedRectangle (hl.withWidth (3.0f).reduced (0, 5), 1.5f);
        }
        // spunta: pallino pieno nel colore
        const auto tick = juce::Rectangle<float> (r.getX() + 12, r.getCentreY() - 3.5f, 7, 7);
        if (isTicked) { g.setColour (accent); g.fillEllipse (tick); }
        g.setFont (isTicked ? neo::f (12.5f, 1) : neo::f (12.5f, 0));
        g.setColour (! isActive ? neo::K::faint : isHighlighted ? neo::K::ink : isTicked ? accent.interpolatedWith (neo::K::ink, 0.35f) : neo::K::ink.withAlpha (0.88f));
        auto tr = r.withTrimmedLeft (28).withTrimmedRight (hasSubMenu ? 26 : 12);
        g.drawFittedText (text, tr.toNearestInt(), juce::Justification::centredLeft, 1);
        if (shortcut.isNotEmpty()) { g.setFont (neo::num (10.0f)); g.setColour (neo::K::faint); g.drawText (shortcut, tr, juce::Justification::centredRight); }
        if (hasSubMenu)
        {
            juce::Path p; const float x = r.getRight() - 16, y = r.getCentreY();
            p.startNewSubPath (x - 3, y - 4); p.lineTo (x + 1, y); p.lineTo (x - 3, y + 4);
            g.setColour (isHighlighted ? accent : neo::K::sub); g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    void drawPopupMenuUpDownArrow (juce::Graphics& g, int w, int h, bool isScrollUpArrow) override
    {
        juce::Path p; const float cx = w * 0.5f, cy = h * 0.5f; const float d = isScrollUpArrow ? -1.0f : 1.0f;
        p.startNewSubPath (cx - 5, cy - 2.5f * d); p.lineTo (cx, cy + 2.5f * d); p.lineTo (cx + 5, cy - 2.5f * d);
        g.setColour (neo::K::sub); g.strokePath (p, juce::PathStrokeType (1.5f));
    }
};

class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); removeMouseListener (&undoMark); setLookAndFeel (nullptr); }
    MenuLook menuLook;
    juce::PopupMenu::Options menuOpts (juce::Colour c = juce::Colour()) { menuLook.accent = c.isTransparent() ? neo::K::cyan : c; return juce::PopupMenu::Options().withTargetComponent (this).withStandardItemHeight (26).withMinimumWidth (220); }
    juce::Rectangle<float> prevSndR (int l) const { return nameR[l].withTrimmedLeft (nameR[l].getWidth() - 34).withWidth (16).reduced (0, 6); }
    juce::Rectangle<float> nextSndR (int l) const { return nameR[l].withTrimmedLeft (nameR[l].getWidth() - 17).withWidth (16).reduced (0, 6); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (proc.vars.open)
        {
            const int n = (int) proc.vars.v.size();
            if (k.getKeyCode() == juce::KeyPress::downKey) { proc.auditionVariant (juce::jmin (n - 1, proc.vars.cur + 1)); repaint(); return true; }
            if (k.getKeyCode() == juce::KeyPress::upKey) { proc.auditionVariant (proc.vars.cur - 1); repaint(); return true; }
            if (k == juce::KeyPress::returnKey) { proc.keepVariant(); repaint(); return true; }
            if (k == juce::KeyPress::escapeKey) { proc.cancelVariants(); repaint(); return true; }
        }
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
    // ---- sequencer della batteria (al posto delle 4 corsie di batteria)
    int seqPage = 0, seqMode = 0, seqRow = -1, seqStepI = -1, seqLast = -1, seqStartVel = 100; juce::Point<float> seqDown; bool seqChanged = false;
    juce::Rectangle<float> seqGridR { 290, 214, 600, 134 }, seqNameR[kDR], seqMuteR[kDR], seqPageR[4], seqCopyR, seqOnR, seqVarR, seqRifaiR, seqLockR, seqDragR;
    juce::Rectangle<float> seqRowR (int r) const { return { seqGridR.getX(), seqGridR.getY() + r * 17.0f, seqGridR.getWidth(), 15.0f }; }
    juce::Rectangle<float> seqStepR (int r, int i) const { const float sw = seqGridR.getWidth() / 32.0f; return { seqGridR.getX() + i * sw + 1, seqGridR.getY() + r * 17.0f, sw - 2, 15.0f }; }
    juce::Rectangle<float> seqPrevR (int r) const { return { 138, seqGridR.getY() + r * 17.0f, 15, 15 }; }
    juce::Rectangle<float> seqNextR (int r) const { return { 155, seqGridR.getY() + r * 17.0f, 15, 15 }; }
    static juce::Colour rowCol (int r);
    void paintSeq (juce::Graphics&, const BarEvents* be, int base);
    bool seqMouseDown (const juce::MouseEvent&, juce::Point<float>); void seqMouseDrag (juce::Point<float>); void seqMouseUp();
    std::vector<int> stepNotes (const Snap&, int row, int absStep) const;
    void setStep (int row, int absStep, bool on, int vel); void setStepVel (int row, int absStep, int vel);
    void stepMenu (int row, int absStep); void rowSoundMenu (int row);
    // ---- varianti (stile Spawn) e consigli
    juce::Rectangle<float> tipsR { 470, 160, 120, 18 }, secDiffR; bool tipsOpen = false; std::vector<Processor::Tip> tipList; std::vector<juce::Rectangle<float>> tipBtnR;
    std::vector<juce::Rectangle<float>> varRowR, charR; juce::Rectangle<float> varKeepR, varMoreR, varCancelR; int varDragRow = -1;
    void openVariants (int lane); void paintVariants (juce::Graphics&); bool varMouseDown (const juce::MouseEvent&, juce::Point<float>);
    void paintTips (juce::Graphics&); bool tipsMouseDown (juce::Point<float>);
    void openEditor (int lane); void closeEditor(); void edRange(); void edCommit(); bool editKey (const juce::KeyPress&);
    void paintEditor (juce::Graphics&);
    // ---- analisi di un file trascinato
    juce::Rectangle<float> openFileR { 990, 22, 154, 22 }, capR { 830, 22, 156, 22 }, seqGenR { 690, 195, 96, 15 }, seqGrooveR { 478, 195, 74, 15 }, seqVariaR { 556, 195, 62, 15 }, seqKitR { 198, 195, 88, 15 }, fixR { 600, 160, 290, 18 }, anKeyR, anGrooveR, anBuildR, anGiroR, anCloseR; std::vector<juce::Rectangle<float>> anChordR;
    int anGroove = -1; void openAnalysis (const juce::File&); void paintAnalysis (juce::Graphics&); bool anMouseDown (juce::Point<float>); void edMouseDown (const juce::MouseEvent&, juce::Point<float>); void edMouseDrag (const juce::MouseEvent&, juce::Point<float>); void edMouseUp (juce::Point<float>);
    float edX (float t) const { return edGridR.getX() + edGridR.getWidth() * t / (BARS * BPB); }
    float edRowH() const { return edGridR.getHeight() / (float) (edHi - edLo + 1); }
    float edY (int p) const { return edGridR.getBottom() - (p - edLo + 1) * edRowH(); }
    int edNoteAt (juce::Point<float> p, bool& edge) const;
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& x : f) if (juce::File (x).hasFileExtension ("mid;midi;wav;aif;aiff;flac;mp3;ogg")) return true; return false; }
    void filesDropped (const juce::StringArray& f, int x, int y) override;
    void fileDragEnter (const juce::StringArray&, int x, int y) override { dropHover = true; dropPos = { (float) x, (float) y }; repaint(); }
    void fileDragMove (const juce::StringArray&, int x, int y) override { dropPos = { (float) x, (float) y }; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }
    bool dropHover = false; juce::Point<float> dropPos; void paintDrop (juce::Graphics&);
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
