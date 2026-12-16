#pragma once
#include "FluxProcessor.h"
#include "Skin.h"
#include "JackpotScale.h"
#include "Neo.h"

namespace flux
{
// Interfaccia a vista unica: in alto la barra (play, tonalita', giro, CASUALE, NUOVA IDEA, esporta),
// al centro la griglia STRUMENTI x SEZIONI DEL BRANO (ogni casella e' uno strumento in una sezione: clic la apre sotto,
// casella vuota la aggiunge, doppio clic la rigenera), in basso l'editor della casella scelta (sequencer per la batteria,
// piano roll per gli altri). Sopra, quando servono: inizio, il file che hai portato, aggiungi strumento, scegli il suono.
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

// uno strumento della griglia: la batteria raccoglie le 4 corsie di batteria, gli altri sono una corsia
struct Instr { const char* name; int lane; };   // lane -4 = batteria
inline const std::array<Instr, 9>& instruments()
{
    static const std::array<Instr, 9> I { { { "BATTERIA", -4 }, { "808", BASS }, { "ACCORDI", CHORDS }, { "CHITARRA", GUITAR }, { "PAD", PAD },
                                           { "ARPEGGIO", ARP }, { "MELODIA", MEL }, { "CONTROMELODIA", COUNTER }, { "CHOP / SAMPLE", CHOP } } };
    return I;
}

class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer, private juce::Timer
{
    skin::Keep skinKeep;
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); removeMouseListener (&undoMark); setLookAndFeel (nullptr); }
    MenuLook menuLook;
    juce::PopupMenu::Options menuOpts (juce::Colour c = juce::Colour()) { menuLook.accent = c.isTransparent() ? neo::K::cyan : c; return juce::PopupMenu::Options().withTargetComponent (this).withStandardItemHeight (26).withMinimumWidth (220); }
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
        if (k == juce::KeyPress::escapeKey && overlay != OV_NONE) { closeOverlay(); return true; }
        if (editLane >= 0 && overlay == OV_NONE) { markUndo(); if (editKey (k)) return true; }
        if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z')) { doUndo (k.getModifiers().isShiftDown()); return true; }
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
    void mouseDoubleClick (const juce::MouseEvent&) override;

    // ---- griglia strumenti x sezioni
    int selInstr = 0, selPart = -1;                       // casella scelta (selPart -1 = il pattern principale)
    std::vector<int> rowsShown;                           // strumenti presenti, nell'ordine della griglia
    std::vector<juce::Rectangle<float>> rowHeadR, colR, rowSndPrevR, rowSndNextR, rowRegenR, rowMuteR, rowMoreR, rowDragR, rowNameR;
    std::vector<std::vector<juce::Rectangle<float>>> cellR;
    juce::Rectangle<float> gridR { 20, 72, 1240, 360 }, addInstrR, addSecR, formR, loopR;
    bool instrOn (int ins) const;                         // lo strumento c'e' nel beat
    bool cellOn (int ins, int part) const;                // suona in quella parte del brano
    void setCell (int ins, int part, bool on);
    void regenCell (int ins, int part);
    int laneOfInstr (int ins) const { return instruments()[(size_t) ins].lane; }
    int selSec() const;                                   // sezione della casella scelta
    void selectCell (int ins, int part);
    void cellMenu (int ins, int part);
    void rowMenu (int ins);
    void removeInstr (int ins);
    void layoutGrid();
    std::vector<int> lanesOf (int ins) const;
    juce::String instrName (int ins) const;
    int downIns = -1, downPart = -1, downRow = -1; float humStart = 0; int padSel = 0;
    juce::Rectangle<float> humR, abR, rowAddR;
    void randomRow (int r); void kitMenu(); void moreMenu(); void partMenu (int i);
    void paintGrid (juce::Graphics&); void paintPanel (juce::Graphics&); bool gridMouseDown (const juce::MouseEvent&, juce::Point<float>);
    // stato della casella: 0 vuota (niente in questa sezione), 1 suona, 2 muta (c'e' ma non suona)
    int cellState (int ins, int part) const;
    void clearCell (int ins, int part);       // toglie lo strumento solo da questa sezione
    juce::Rectangle<float> cellMuteR (juce::Rectangle<float> r) const { return { r.getRight() - 17, r.getY() + 2, 15, 13 }; }
    juce::Rectangle<float> cellDelR (juce::Rectangle<float> r) const { return { r.getRight() - 34, r.getY() + 2, 15, 13 }; }
    std::vector<juce::Rectangle<float>> rowSoloR;
    bool soloOn (int ins) const { juce::uint32 m = 0; for (int l : lanesOf (ins)) m |= 1u << l; return (proc.soloMask.load() & m) == m; }
    // quello che suona davvero in ogni parte del brano (macro, arrangiamento, passaggi): la griglia lo mostra
    std::vector<std::vector<Ev>> partEv; juce::uint64 partKey = 0; void refreshPartEv();
    // macro della sezione (spostano le manopole generali)
    juce::Rectangle<float> secSlR[4]; int secSlDrag = -1; float secSlStart = 0;
    // annulla / rifai di tutto (note, caselle, sezioni, idee)
    struct UState { std::shared_ptr<const Snap> s; std::array<std::array<std::vector<Note>, NL>, NSEC> ov; std::array<std::array<bool, NL>, NSEC> has; std::array<Section, NSEC> sec;
                    Song song; juce::uint32 seed = 0; int groove = 0, giro = -1; bool half = false, secDiff = false; };
    std::vector<UState> undoSt, redoSt; std::unique_ptr<UState> pendingU;
    UState capture() const; void restore (const UState&); juce::uint64 stateHash (const UState&) const;
    void doUndo (bool redo); int pendingTicks = 0;
    void markUndo() { if (! pendingU) pendingU = std::make_unique<UState> (capture()); pendingTicks = 300; }

    // ---- editor in basso: sequencer (batteria) o piano roll (gli altri)
    juce::Rectangle<float> panelR { 20, 444, 1240, 340 };
    juce::Rectangle<float> pKitR, pPadR, pGrooveR, pVariaR, pRegenR, pVarR, pPrevR, pNextR, pDragR, pOctDnR, pOctUpR, pGridChipR, pScaleR, pDelR, pCharR;
    // modifica delle note
    int editLane = -1; std::vector<Note> edNotes; std::vector<int> sel; float edGrid = 0.25f; bool edScale = true;
    int edMode = 0, edHit = -1, edLo = 48, edHi = 84; juce::Point<float> edDown; std::vector<Note> edOrig; juce::Rectangle<float> band; bool edChanged = false;
    juce::Rectangle<float> edGridR { 80, 484, 950, 270 };
    void openEditor (int lane); void closeEditor(); void edRange(); void edCommit(); bool editKey (const juce::KeyPress&);
    void paintEditor (juce::Graphics&);
    void edMouseDown (const juce::MouseEvent&, juce::Point<float>); void edMouseDrag (const juce::MouseEvent&, juce::Point<float>); void edMouseUp (juce::Point<float>);
    float edX (float t) const { return edGridR.getX() + edGridR.getWidth() * t / (BARS * BPB); }
    float edRowH() const { return edGridR.getHeight() / (float) (edHi - edLo + 1); }
    float edY (int p) const { return edGridR.getBottom() - (p - edLo + 1) * edRowH(); }
    int edNoteAt (juce::Point<float> p, bool& edge) const;
    std::shared_ptr<const Snap> viewSnap() const;          // quello che si vede in basso: la sezione scelta (o il pattern principale)
    void editLanes (const std::vector<int>& lanes, const std::function<void (Snap&)>& fn);   // scrive nella sezione scelta se ha parti sue
    // sequencer della batteria
    static constexpr float seqPitch = 26.0f, seqRowH = 22.0f;
    int seqPage = 0, seqMode = 0, seqRow = -1, seqStepI = -1, seqLast = -1, seqStartVel = 100; juce::Point<float> seqDown; bool seqChanged = false;
    juce::Rectangle<float> seqGridR { 252, 484, 778, 8 * 26 }, seqNameR[kDR], seqMuteR[kDR], seqRndR[kDR], seqPageR[4], seqCopyR;
    juce::Rectangle<float> seqRowR (int r) const { return { seqGridR.getX(), seqGridR.getY() + r * seqPitch, seqGridR.getWidth(), seqRowH }; }
    juce::Rectangle<float> seqStepR (int r, int i) const { const float sw = seqGridR.getWidth() / 32.0f; return { seqGridR.getX() + i * sw + 1, seqGridR.getY() + r * seqPitch, sw - 2, seqRowH }; }
    juce::Rectangle<float> seqPrevR (int r) const { return { seqNameR[r].getRight() + 4, seqGridR.getY() + r * seqPitch + 3, 16, 16 }; }
    juce::Rectangle<float> seqNextR (int r) const { return { seqNameR[r].getRight() + 22, seqGridR.getY() + r * seqPitch + 3, 16, 16 }; }
    static juce::Colour rowCol (int r);
    void paintSeq (juce::Graphics&, const BarEvents* be, int base);
    bool seqMouseDown (const juce::MouseEvent&, juce::Point<float>); void seqMouseDrag (juce::Point<float>); void seqMouseUp();
    std::vector<int> stepNotes (const Snap&, int row, int absStep) const;
    void setStep (int row, int absStep, bool on, int vel); void setStepVel (int row, int absStep, int vel);
    void stepMenu (int row, int absStep); void rowSoundMenu (int row);

    // ---- finestre sopra (una alla volta)
    enum Ov { OV_NONE, OV_START, OV_FILE, OV_ADD, OV_SOUND };
    int overlay = OV_NONE; void closeOverlay();
    juce::Rectangle<float> ovR, ovCloseR;
    // inizio
    juce::Rectangle<float> stFileR, stCapR, stGenreR, stAllR, stPickR, stEmptyR, stGiroR, projR;
    void projectMenu(); juce::File projDir() const { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Flux").getChildFile ("Progetti"); }
    void afterLoad(); std::vector<juce::Rectangle<float>> stFamR; int stFam = 0;
    void paintStart (juce::Graphics&); bool startMouseDown (juce::Point<float>);
    // il file che hai portato
    int fileAsIs = 1, fileBuildAll = 1, anGroove = -1; std::array<bool, 9> filePick {};
    juce::Rectangle<float> fAsIsR, fMidiR, fAllR, fPickR, fCreateR, fKeyR, fGrooveR; std::vector<juce::Rectangle<float>> fPickChipR, anChordR;
    bool midiPossible (juce::String& why) const;
    void openAnalysis (const juce::File&); void paintFile (juce::Graphics&); bool fileMouseDown (juce::Point<float>);
    // aggiungi strumento
    int addPick = -1; std::array<bool, NSEC> addSecs {}; std::vector<juce::Rectangle<float>> addTileR, addSecR2, addCharR; juce::Rectangle<float> addGoR;
    void openAdd(); void paintAdd (juce::Graphics&); bool addMouseDown (juce::Point<float>);
    // scegli il suono (strumenti non di batteria)
    int sndLane = -1, sndSrc = 0, sndPage = 0; LaneSound sndBefore; std::vector<juce::File> sndFiles;
    std::vector<juce::Rectangle<float>> sndSrcR, sndTileR; juce::Rectangle<float> sndPrevPgR, sndNextPgR, sndRndR, sndUseR, sndCancelR, sndFolderR;
    void openSound (int lane); void paintSound (juce::Graphics&); bool soundMouseDown (juce::Point<float>); void soundItems (std::vector<juce::String>& names, std::vector<bool>& cur);

    // ---- varianti e consigli (finestre al centro, disegnate nel loro riquadro)
    juce::Rectangle<float> edR { 24, 152, 880, 512 }; juce::Point<float> dlgOff { 176, -70 };
    bool tipsOpen = false; std::vector<Processor::Tip> tipList; std::vector<juce::Rectangle<float>> tipBtnR;
    std::vector<juce::Rectangle<float>> varRowR, charR; juce::Rectangle<float> varKeepR, varMoreR, varCancelR; int varDragRow = -1;
    void openVariants (int lane); void paintVariants (juce::Graphics&); bool varMouseDown (const juce::MouseEvent&, juce::Point<float>);
    void paintTips (juce::Graphics&); bool tipsMouseDown (juce::Point<float>);

    // ---- barra in alto
    juce::Rectangle<float> playR, bpmR, keyR, giroR, grooveR, halfR, casR, ideaR, presetR, prevR, nextR, startR, tipsR, exportR, dragAllR, fmtR, themeR, capR, varR;
    void soundMenu (int lane);
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& x : f) if (juce::File (x).hasFileExtension ("mid;midi;wav;aif;aiff;flac;mp3;ogg")) return true; return false; }
    void filesDropped (const juce::StringArray& f, int x, int y) override;
    void fileDragEnter (const juce::StringArray&, int x, int y) override { dropHover = true; dropPos = { (float) x, (float) y }; repaint(); }
    void fileDragMove (const juce::StringArray&, int x, int y) override { dropPos = { (float) x, (float) y }; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }
    bool dropHover = false; juce::Point<float> dropPos; void paintDrop (juce::Graphics&);
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    std::unique_ptr<juce::FileChooser> chooser;
    static constexpr int W = 1280, H = 800;
    juce::SharedResourcePointer<jlook::Resources> keepLook; neo::KeepFonts keepFonts;
    Processor& proc;
    jlook::Scaler scaler { *this, "flux3", W, H };
    jlook::SizeChip sizeChip { scaler };
    juce::OwnedArray<neo::Knob> knobs;
    bool dragging = false; int dragLane = -2, flash = 0, flashIdea = 0; juce::String info;
    static juce::Colour groupCol (int g);
    static juce::Colour laneCol (int l);
    static juce::Colour instrCol (int ins);
    juce::Image bg; float bgScale = 0; int bgTheme = -1; void paintStatic (juce::Graphics&);
private:
    void timerCallback() override;
};
}
