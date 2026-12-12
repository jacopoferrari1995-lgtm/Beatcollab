#pragma once
#include "JackpotLook.h"
#include "Neo.h"
#include "JackpotScale.h"
#include "PadProcessor.h"
#include "Skin.h"
#include "Library.h"
#include "PresetBrowser.h"
#include <set>
#include <map>

namespace jp
{
// colori: seguono il tema (scuro elegante / chiaro) come Master e FX
namespace Col
{
    inline juce::Colour bg { 0xff0a0b0e }, chassis1 { 0xff1c1f26 }, chassis2 { 0xff101217 }, inset { 0xff08090c };
    inline juce::Colour magenta { 0xffff2e88 }, cyan { 0xff19e3ff }, amber { 0xffffb000 }, red { 0xffff3b4e }, green { 0xff3dff8b };
    inline juce::Colour text { 0xffd9dde6 }, dim { 0xff7d8494 }, faint { 0xff4a505d };
    inline juce::Colour lcd1 { 0xff041619 }, lcd2 { 0xff020b0d }, phos { 0xff5ef2ff };
    inline int theme = 3;
    inline void sync()
    {
        skin::useTheme (theme >= 2 && theme <= 10 ? theme : 1); using namespace neo;
        bg = K::bg1; chassis1 = K::panel0; chassis2 = K::panel1; inset = K::panel1;
        magenta = K::pink; cyan = K::cyan; amber = K::amber; red = K::red; green = K::mint;
        text = K::ink; dim = K::sub; faint = K::faint; lcd1 = K::disp0; lcd2 = K::disp1; phos = K::accent;
    }
}
inline juce::Colour veil (float a) { return neo::K::lo.withAlpha (neo::light() ? a * 0.22f : a); }
inline juce::Colour glass (float a) { return neo::K::hi.withAlpha (neo::light() ? juce::jmin (1.0f, a * 1.3f) : a); }
juce::Colour padColour (int i);
juce::Font ft (float size, bool bold = false, bool mono = false);

class Editor;

class Knob : public juce::Component
{
public:
    Knob (juce::String l, juce::Colour c) : label (std::move (l)), col (c) {}
    std::function<float()> get;
    std::function<void (float)> set;
    std::function<juce::String()> text;
    std::function<void()> reset;
    std::function<void (bool)> gesture;   // inizio/fine del gesto per registrare le automazioni in Ableton
    std::function<void()> popup;          // tasto destro o clic sul nome: menu (effetto, MIDI learn)
    std::function<void()> released;       // mollata: per gli effetti che tornano a zero
    bool bipolar = false; float shown = -1.0f;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (popup && (e.mods.isPopupMenu() || e.position.y > getHeight() - 30)) { popup(); return; } if (! get) return; start = get(); dragging = true; if (gesture) gesture (true); if ((e.mods.isAltDown() || e.mods.isCommandDown()) && reset) { reset(); } }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; setMouseCursor (juce::MouseCursor::UpDownResizeCursor); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (dragging && released) released(); if (dragging && gesture) gesture (false); dragging = false; repaint(); juce::ignoreUnused (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! dragging || e.mods.isAltDown() || e.mods.isCommandDown()) return; if (set) set (juce::jlimit (0.0f, 1.0f, start - e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 800.0f : 170.0f))); repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (reset) reset(); repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (set) set (juce::jlimit (0.0f, 1.0f, get() + (w.deltaY > 0 ? 0.01f : -0.01f))); repaint(); }
    juce::String label; juce::Colour col; float start = 0; bool dragging = false, hover = false;
};

class Selector : public juce::Component
{
public:
    Selector (juce::String l) : label (std::move (l)) {}
    std::function<int()> get; std::function<void (int)> set; std::function<int()> count; std::function<juce::String (int)> name;
    void paint (juce::Graphics&) override; int shown = -1;
    std::function<void (Selector&)> menu; std::function<juce::String()> labelFn;   // se c'e, il click apre un menu invece di scorrere
    void mouseDown (const juce::MouseEvent& e) override { if (menu) { menu (*this); return; } const int n = count(); set ((get() + (e.mods.isPopupMenu() || e.mods.isShiftDown() ? n - 1 : 1)) % n); repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const int n = count(); set ((get() + (w.deltaY > 0 ? 1 : n - 1)) % n); repaint(); }
    juce::String label; juce::Colour col { Col::cyan };
};

class Btn : public juce::Component
{
public:
    Btn (juce::String t, juce::Colour led) : label (std::move (t)), ledCol (led) {}
    std::function<bool()> lit; std::function<void()> click;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { down = false; repaint(); if (contains (e.getPosition()) && click) click(); }
    juce::String label; juce::Colour ledCol; bool down = false; int shown = -1;
};

class PadComp : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    PadComp (Editor& e, int p) : ed (e), pad (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    PadComp* padAt (const juce::MouseEvent&) const;
    bool swapDrag = false, noPlay = false; int swapTo = -1;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    juce::Rectangle<float> body() const { return getLocalBounds().toFloat().reduced (8); }
    juce::Rectangle<float> muteBox() const { auto b = body(); return { b.getRight() - 26, b.getBottom() - 24, 20, 15 }; }
    Editor& ed; int pad; bool held = false, dragOver = false; float glow = 0, flash = 0; juce::uint32 lastHit = 0; juce::Path dots;
};

enum Page { PG_KIT, PG_BROWSE, PG_MIX, PG_SAMPLE, PG_VEL, PG_EQ, PG_COMP, PG_FX, PG_MASTER, kNumPages };

// schermo a pagine
class Screen : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit Screen (Editor& e) : ed (e) { setupSearch(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { drag = nullptr; sDrag = 0; if (upFn) { upFn(); upFn = nullptr; } repaint(); }
    std::function<void()> upFn;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int, int) override;

    struct Hot
    {
        juce::Rectangle<float> r;
        std::function<void (const juce::MouseEvent&)> down;
        std::function<void (const juce::MouseEvent&)> drag;
        std::function<void (float)> wheel;
        std::function<void()> dbl;
        juce::String tip;
    };
    std::vector<Hot> hots;
    std::function<void (const juce::MouseEvent&)> drag;
    Editor& ed; int kitScroll = 0, randMode = 2; bool kitSmall = true; juce::Rectangle<float> waveR; float dragStart = 0;   // colonna dei kit ridotta: piu spazio al monitor
    // chop
    int chopMode = 0, chopDiv = 1; bool chopSnap = true; int dragMark = -1; float lastFx = 0;
    std::vector<float> marks, onsets; const SampleData* chopSmp = nullptr;
    void buildChop();
    float snapPos (float fx) const;
    std::vector<float> gridLines() const;
    juce::Rectangle<float> content() const { return getLocalBounds().toFloat().reduced (12).withTrimmedTop (56); }

private:
    void chip (juce::Graphics&, juce::Rectangle<float>, const juce::String& label, const juce::String& value, bool on, std::function<void (const juce::MouseEvent&)> click, juce::Colour c);
    void padHeader (juce::Graphics&, juce::Rectangle<float>);
    void pageKit (juce::Graphics&, juce::Rectangle<float>);
    void pageMix (juce::Graphics&, juce::Rectangle<float>);
    void pageSample (juce::Graphics&, juce::Rectangle<float>);
    void pageVel (juce::Graphics&, juce::Rectangle<float>);
    void pageEq (juce::Graphics&, juce::Rectangle<float>);
    void pageComp (juce::Graphics&, juce::Rectangle<float>);
    void pageFx (juce::Graphics&, juce::Rectangle<float>);
    void pageMaster (juce::Graphics&, juce::Rectangle<float>);
    void masterStrip (juce::Graphics&, juce::Rectangle<float>);
    void pageBrowse (juce::Graphics&, juce::Rectangle<float>);
public:
    int browseCat = 0, browseScroll = 0, browseGen = -1; bool browseDirty = true;
    std::vector<struct LibItem> browseItems;
    juce::TextEditor search;
    void setupSearch();
    void itemMenu (int i);
    juce::Image bgImg, ovImg; float imgScale = 0;   // fondo e vetro dello schermo in cache
    juce::uint64 sig = 0;
    int eqBand = 2; bool searchAll = false;
    juce::String hint;                 // spiegazione del controllo sotto il mouse
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { if (hint.isNotEmpty()) { hint.clear(); repaint(); } }
    void padSlider (juce::Graphics&, juce::Rectangle<float>&, const juce::String& label, int param, juce::Colour);
    juce::String pendKey;              // suono scelto nella banca: si sente subito, si carica al secondo clic
    // pagina SAMPLE: trascinamento (1 inizio, 2 fine, 3 volume sull'onda) e cache dei picchi
    int sDrag = 0; float sGain0 = 0;
    const SampleData* wfSmp = nullptr; int wfW = 0; std::vector<float> wfPk;
    void keyMenu();
};

// sequencer a passi: righe = pad (1-8 o 9-16), colonne = sedicesimi della battuta scelta
class PatternView : public juce::Component
{
public:
    explicit PatternView (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::Rectangle<float> grid() const { return getLocalBounds().toFloat().reduced (4).withTrimmedTop (54).withTrimmedLeft (70); }
    juce::Rectangle<float> mini() const { return getLocalBounds().toFloat().reduced (4, 0).withY (33).withHeight (17).withTrimmedLeft (70); }
    juce::Rectangle<float> labels() const { auto g = grid(); return { 4, g.getY(), 64, g.getHeight() }; }
    bool cellAt (juce::Point<float>, int& pad, int& step) const;
    Editor& ed; int bank = 0, barPage = 0; int paintMode = -1; int lastCell = -1; bool follow = true;
    juce::String info; juce::uint32 infoT = 0;   // messaggio del generatore, per qualche secondo
    std::vector<std::pair<juce::Rectangle<float>, std::function<void()>>> heads;
};

class DragMidi : public juce::Component
{
public:
    explicit DragMidi (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    Editor& ed; bool dragging = false;
};

// scheda dei kit (come quella dei preset del Master): i tuoi kit grandi e leggibili, kit casuale, salva / apri
class KitBrowser : public juce::Component
{
public:
    explicit KitBrowser (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void open() { scroll = 0; hov = -1; setVisible (true); toFront (true); }
    juce::Rectangle<float> box() const { return { 190, 70, (float) getWidth() - 380, (float) getHeight() - 120 }; }
    juce::Rectangle<float> act (int i) const { auto b = box(); return { b.getX() + 20, b.getY() + 64 + i * 46.0f, 210, 38 }; }
    juce::Rectangle<float> list() const { auto b = box(); return { b.getX() + 250, b.getY() + 64, b.getWidth() - 270, b.getHeight() - 84 }; }
    Editor& ed; int hov = -1; float scroll = 0;
};

class Root : public juce::Component
{
public:
    explicit Root (Editor& e) : ed (e) { setOpaque (true); }
    void mouseDown (const juce::MouseEvent&) override;
    int bgTheme = -1;
    void paint (juce::Graphics&) override;
    void paintStatic (juce::Graphics&);
    Editor& ed; juce::Image bg; float bgScale = 0; int bgLive = -1;
};

// editor del campione a tutto schermo: BPM, zoom, chop, assegnazione delle fette ai pad
class ChopView : public juce::Component
{
public:
    explicit ChopView (Editor& e) : ed (e) { setOpaque (true); }
    void open (int pad);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    Editor& ed; int src = 0; SamplePtr smp; int colour = 0; float gain = 0;
    float r0 = 0, r1 = 1, v0 = 0, v1 = 1, bpm = 0; int warp = 0;
    int mode = 0, div = 2, sens = 1; bool snap = true; int firstPad = 0, selSlice = -1, drag = 0, hovSlice = -1;   // drag: 0 nulla, 1+ marker, -1 inizio, -2 fine, -3 panoramica
    std::vector<float> marks, onsets, pkMin, pkMax; float lastFx = 0, dragOff = 0;
    std::map<int, int> assigned;   // pad -> fetta
    struct Hot { juce::Rectangle<float> r; std::function<void (const juce::MouseEvent&)> fn; std::function<void (float)> wheel; };
    std::vector<Hot> hots;
    juce::Rectangle<float> wave() const { return { 36, 156, 1168, 270 }; }
    juce::Rectangle<float> overview() const { return { 36, 436, 1168, 26 }; }
    float xOf (float fx) const { auto w = wave(); return w.getX() + (fx - v0) / (v1 - v0) * w.getWidth(); }
    float fxOf (float x) const { auto w = wave(); return v0 + (x - w.getX()) / w.getWidth() * (v1 - v0); }
    std::vector<float> points() const { std::vector<float> p { r0 }; for (float m : marks) if (m > r0 && m < r1) p.push_back (m); p.push_back (r1); return p; }
    std::vector<float> grid() const;
    void rebuild();
    float snapTo (float fx) const;
    void close();
    void paintChrome (juce::Graphics&);
    juce::Image chrome; float chromeScale = 0; bool chromeDirty = true;
    juce::Path wavePath; float pathV0 = -1, pathV1 = -1;
    // trascinamento: marker piu vicino, spostamento di una fetta intera, annulla locale
    int hovMark = 0; float dragStartFx = 0; std::vector<float> dragMarks0; float dragR00 = 0, dragR10 = 0; bool moved = false;
    struct Edit { std::vector<float> marks; float r0, r1; };
    std::vector<Edit> undoE, redoE;
    void pushUndo() { undoE.push_back ({ marks, r0, r1 }); if (undoE.size() > 60) undoE.erase (undoE.begin()); redoE.clear(); }
    int markAt (float x, float tol) const;
    juce::String posText (float fx) const;
    // pad di destinazione: si illuminano, si evidenziano al passaggio, ci si trascina sopra una fetta
    juce::Rectangle<float> padRect (int p) const { const float pw = 140, ph = 64; return { 34 + (p % 8) * (pw + 6) - (p % 8 >= 0 ? 0 : 0), 506.0f + (p / 8) * (ph + 6), pw - 0, ph }; }
    int padAt (juce::Point<float> pt) const { for (int p = 0; p < kPads; ++p) if (padRect (p).contains (pt)) return p; return -1; }
    void assignTo (int p);
    void tickPads();
    int hovPad = -1; bool toPad = false; juce::Point<float> dragPos; float pGlow[kPads] {}; juce::uint32 pHits[kPads] {};
};

// misure dal vivo nella striscia MASTER della pagina KIT: LUFS short-term, picco L/R, picco massimo.
// Componente a parte: si ridisegna solo lui, lo schermo intorno resta fermo.
class KitMonitor : public juce::Component
{
public:
    explicit KitMonitor (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick();
    Editor& ed;
private:
    float lastL = -200, lastP = -1; float pkS[2] {};
};
// testina sopra l'onda del pad: trasparente ai clic
class PlayheadView : public juce::Component
{
public:
    explicit PlayheadView (Editor& e) : ed (e) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    void tick();
    Editor& ed; float s0 = 0, s1 = 1; float last = -2;
};

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override { proc.loopOn = false; proc.requestPlay (false); setLookAndFeel (nullptr); }   // chiudi la finestra = si ferma anche il loop interno
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (Col::bg); }
    void parentHierarchyChanged() override { jlook::preferFastRenderer (*this); }
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool) override;
    void selectPad (int p);
    void setPage (int pg);
    void playPad (int p, int vel) { proc.uiNoteOn (p, vel); }
    void stopPad (int p) { proc.uiNoteOff (p); }
    static constexpr int W = 1400, H = 940, HL = 760;   // HL: altezza della vista LIVE (solo pad, manopole FX e sequencer)
    bool live = false; int curH() const { return live ? HL : H; }
    void toggleLive();
    void tickForTest() { timerCallback(); }

    neo::KeepFonts keepFonts; jlook::LnF lnf;
    Processor& proc;
    jlook::Scaler scaler { *this, "pad", W, H };
    jlook::SizeChip sizeChip { scaler };
    int seenKit = 0;
    int sel = 0, page = PG_KIT, octave = 1, kbVel = 100, genre = 0, undoTick = 0, genPreset = 0;
    void runGen (juce::uint32 seed);
    void doVary();
    void patNote (const juce::String& s);   // genera nello stile scelto e mostra cosa ha fatto
    bool fullLevel = false, kbOn = false, exportSwing = false;
    std::set<int> keysDown;
    std::unique_ptr<juce::FileChooser> chooser;
    void loadDialog (int p);
    void padMenu (int p);
    void saveKit (bool askName);
    void loadKitDialog();
    void kitChanged();
    void keyLockMenu();
    void openBrowser (int pad);
    void addToLibraryDialog();
    void scanMenu();
    void doUndo (bool redo);
    void bindQlinks();
    KitMonitor kitMon { *this };
    PlayheadView playhead { *this };

    // valori normalizzati dei parametri dei pad (per manopole e grafici)
    static float toNorm (int i, float v);
    static float fromNorm (int i, float n);
    void setPadParam (int i, float v);

    Root root { *this };
    Screen screen { *this };
    ChopView chop { *this };
    void openChop (int pad) { chop.open (pad); }
    PatternView pattern { *this };
    jbrowse::Browser kitBrowser;   // scheda dei kit come quella dei preset di Master (gruppi, descrizioni, salva / sovrascrivi / cartella)
    void setupKitBrowser();
    DragMidi drag { *this };
    juce::OwnedArray<PadComp> pads;
    juce::OwnedArray<Knob> qlinks, globalKnobs;
    juce::OwnedArray<Selector> selectors;
    juce::OwnedArray<Btn> btns;

private:
    void timerCallback() override;
    Knob* paramKnob (const char* id, const juce::String& label, juce::Colour c, std::function<juce::String (float)> fmt);
};
}
