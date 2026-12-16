// JACKPOT FLUX: vista unica.
// In alto la barra (anteprima, brano/loop, groove, giro, tonalita', CASUALE, NUOVA IDEA, idee, cronologia, esporta).
// Al centro la griglia STRUMENTI x SEZIONI DEL BRANO: ogni casella e' uno strumento in una parte del brano.
// clic = la apre sotto, casella vuota = la aggiunge, doppio clic = la rigenera, tasto destro = menu.
// In basso l'editor della casella (sequencer per la batteria, piano roll per gli altri) e a destra FALLO VIVERE.
// Sopra, quando servono: inizio, il file che hai portato, aggiungi strumento, scegli il suono, varianti, consigli.
#include "FluxEditor.h"

namespace flux
{
using namespace neo;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static void panel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour edge, bool display = false)
{
    if (skin::cur() != 3) { jlook::softShadow (g, r, 14); jlook::card (g, r, 14, edge, true, false, false); if (display) { g.setColour (K::lo.withAlpha (skin::light() ? 0.06f : 0.25f)); g.fillRoundedRectangle (r.reduced (6), 10); } return; }
    const float rad = 16;
    g.setColour (K::lo.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    juce::ColourGradient bgc (display ? K::disp0 : K::panel0, 0, r.getY(), display ? K::disp1 : K::panel1, 0, r.getBottom(), false); g.setGradientFill (bgc); g.fillRoundedRectangle (r, rad);
    juce::ColourGradient tint (edge.withAlpha (0.10f), 0, r.getY(), edge.withAlpha (0.0f), 0, r.getY() + juce::jmin (140.0f, r.getHeight()), false); g.setGradientFill (tint); g.fillRoundedRectangle (r, rad);
    g.setColour (K::hi.withAlpha (0.07f)); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static void padlock (juce::Graphics& g, juce::Rectangle<float> r, bool locked, juce::Colour c)
{
    const auto b = r.withSizeKeepingCentre (9, 7).translated (0, 2);
    g.setColour (locked ? c : K::faint.withAlpha (0.7f));
    if (locked) g.fillRoundedRectangle (b, 1.5f); else g.drawRoundedRectangle (b, 1.5f, 1.0f);
    juce::Path s; const float x0 = b.getX() + 2, x1 = b.getRight() - 2, top = b.getY() - 4.5f;
    s.startNewSubPath (x0, b.getY()); s.lineTo (x0, top + 2); s.quadraticTo (x0, top, (x0 + x1) * 0.5f, top); s.quadraticTo (x1, top, x1, top + 2); s.lineTo (x1, locked ? b.getY() : top + 3.5f);
    g.strokePath (s, juce::PathStrokeType (1.2f));
}
static void arrow (juce::Graphics& g, juce::Rectangle<float> ar, bool right, juce::Colour c, bool hov)
{
    g.setColour (c.withAlpha (hov ? 0.28f : 0.12f)); g.fillRoundedRectangle (ar, 3);
    juce::Path p; const float cx = ar.getCentreX(), cy = ar.getCentreY(), s = right ? 1.0f : -1.0f;
    p.startNewSubPath (cx - 2 * s, cy - 3); p.lineTo (cx + 2 * s, cy); p.lineTo (cx - 2 * s, cy + 3);
    g.setColour (hov ? K::ink : c); g.strokePath (p, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
static void dashedBox (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float rad = 5)
{
    juce::Path border; border.addRoundedRectangle (r, rad); juce::Path d; const float dl[2] = { 4, 3 };
    juce::PathStrokeType (1.0f).createDashedStroke (d, border, dl, 2); g.setColour (c); g.fillPath (d);
}
juce::Colour Editor::groupCol (int gr)
{
    static const juce::Colour* c[kGroups] = { &K::amber, &K::red, &K::violet, &K::cyan, &K::pink };
    return *c[juce::jlimit (0, kGroups - 1, gr)];
}
juce::Colour Editor::laneCol (int l)
{
    const int gr = groupOf (l); int first = 0; while (groupOf (first) != gr) ++first;
    return groupCol (gr).interpolatedWith (K::ink, 0.13f * (float) (l - first));
}
juce::Colour Editor::instrCol (int ins) { const int l = instruments()[(size_t) juce::jlimit (0, 8, ins)].lane; return l < 0 ? groupCol (G_DRUM) : laneCol (l); }
static const char* keyNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static bool inScaleOf (const Snap& S, int n) { const int pc = ((n - S.key) % 12 + 12) % 12; const int* ms = modeSteps (S.minor, S.mode); for (int k = 0; k < 7; ++k) if (ms[k] == pc) return true; return false; }
static int snapScale (const Snap& S, int n, int dir) { if (inScaleOf (S, n)) return n; for (int d = 1; d < 3; ++d) { if (inScaleOf (S, n + (dir >= 0 ? d : -d))) return n + (dir >= 0 ? d : -d); if (inScaleOf (S, n - (dir >= 0 ? d : -d))) return n - (dir >= 0 ? d : -d); } return n; }

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    skin::init ("flux", { 0xffe58aa0, 0xffb9a6e0, 0xffe9a260, 0xffa8bea0 }, 0xff3ee8ff);
    undoMark.p = &p; addMouseListener (&undoMark, true); setWantsKeyboardFocus (true); setLookAndFeel (&menuLook);
    const char* ids[4] = { "density", "energy", "movement", "space" };
    const char* labs[4] = { "DENSITY", "ENERGY", "MOVEMENT", "SPACE" };
    const char* tips[4] = { "Quante note: a sinistra toglie le meno importanti (gli accordi interi), a destra aggiunge ghost, hi-hat sui sedicesimi, ripetizioni.",
                            "Intensita': dinamica, accenti, roll piu' fitti, 808 che sale d'ottava.",
                            "Quanto cambia da una battuta all'altra: roll, spostamenti di cassa, ottave di melodia, contro e arpeggio, fill a fine frase.",
                            "Sottrazione: toglie corsie in ordine (perc, arpeggio, contro, chitarra, chop, hi-hat, accordi) e fa la pausa a fine frase." };
    const juce::Colour cs[4] = { K::cyan, K::amber, K::violet, K::mint };
    for (int i = 0; i < 4; ++i)
    {
        auto* prm = proc.apvts.getParameter (ids[i]); auto* k = knobs.add (new neo::Knob (prm, labs[i], cs[i], cs[i].interpolatedWith (juce::Colours::white, 0.3f)));
        k->text = [prm] { return juce::String (juce::roundToInt (prm->getValue() * 100)) + "%"; }; k->defV = prm->getDefaultValue(); k->setTooltip (U (tips[i])); addAndMakeVisible (k);
    }
    addAndMakeVisible (sizeChip);
    // la casella di partenza: l'hook, il primo strumento che c'e'
    { const auto sg = proc.song(); for (int i = 0; i < (int) sg->size(); ++i) if ((*sg)[(size_t) i].sec == proc.mainSec) { selPart = i; break; } if (selPart < 0 && ! sg->empty()) selPart = 0; }
    layoutGrid();
    if (rowsShown.empty() || (! proc.restored && ! proc.startShown)) overlay = OV_START; else selectCell (rowsShown[0], selPart);
    proc.startShown = true;
    scaler.setup();
    startTimerHz (30);
}
void Editor::resized()
{
    const float s = scaler.update();
    // barra in alto
    playR = { 156, 14, 96, 28 }; loopR = { 256, 14, 70, 28 };
    grooveR = { 336, 14, 150, 28 }; giroR = { 490, 14, 132, 28 }; keyR = { 626, 14, 76, 28 }; halfR = { 706, 14, 44, 28 };
    casR = { 760, 14, 88, 28 }; ideaR = { 852, 14, 96, 28 }; presetR = { 952, 14, 62, 28 }; prevR = { 1018, 14, 40, 28 }; nextR = { 1062, 14, 38, 28 };
    fmtR = { 1104, 14, 64, 28 }; dragAllR = { 1172, 14, 42, 28 }; exportR = { 1218, 14, 46, 28 };
    startR = { 24, 58, 80, 24 }; projR = { 108, 58, 84, 24 };
    // pannello in basso: intestazione
    pKitR = { 240, 440, 96, 22 }; pCharR = { 340, 440, 30, 22 }; pPadR = { 374, 440, 100, 22 }; pGrooveR = { 478, 440, 86, 22 }; pVariaR = { 568, 440, 76, 22 };
    for (int i = 0; i < 4; ++i) seqPageR[i] = { 252.0f + i * 96, 698, 92, 18 };
    for (int r = 0; r < kDR; ++r) { const float yy = seqGridR.getY() + r * seqPitch; seqNameR[r] = { 36, yy, 100, seqRowH }; seqRndR[r] = { 182, yy + 3, 18, 16 }; seqMuteR[r] = { 206, yy + 3, 34, 16 }; }
    // fallo vivere
    for (int i = 0; i < 4; ++i) knobs[i]->setBounds (juce::Rectangle<int> (1056 + (i % 2) * 100, 444 + (i / 2) * 96, 96, 94).expanded (Knob::pad));
    for (int i = 0; i < 4; ++i) secSlR[i] = { 1060, 654.0f + i * 16, 190, 13 };
    varR = { 1060, 722, 92, 22 }; abR = { 1158, 722, 92, 22 }; humR = { 1060, 750, 190, 18 }; tipsR = { 852, 782, 90, 15 }; capR = { 946, 782, 90, 15 };
    formR = { 1040, 782, 80, 15 }; themeR = { 1124, 782, 70, 15 };
    ovR = { 220, 96, 840, 600 }; ovCloseR = { ovR.getRight() - 40, ovR.getY() + 14, 26, 26 };
    sizeChip.setBounds (W - 76, H - 18, 58, 15);
    bg = {};
    jlook::scaleChildren (*this, s);
}
void Editor::paintStatic (juce::Graphics& g)
{
    if (skin::cur() != 3) { jlook::backdrop (g, { 0, 0, (float) W, (float) H }, K::cyan, K::violet); }
    else { juce::ColourGradient base (K::bg1, 0, 0, K::bg0, 0, (float) H, false); g.setGradientFill (base); g.fillAll(); }
    juce::Path w; for (int i = 0; i <= 24; ++i) { const float x = 22 + i, yy = 28 + std::sin (i * 0.42f) * 7 * std::sin (i * 0.12f + 0.4f); if (i == 0) w.startNewSubPath (x, yy); else w.lineTo (x, yy); }
    g.setColour (K::cyan); g.strokePath (w, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setFont (num (14.0f)); g.setColour (K::ink); g.drawText ("JACKPOT", juce::Rectangle<float> (54, 12, 90, 18), juce::Justification::centredLeft);
    g.setFont (big (14.0f)); g.setColour (K::sub); g.drawText ("FLUX", juce::Rectangle<float> (54, 28, 90, 16), juce::Justification::centredLeft);
    panel (g, { 12, 52, 1256, 374 }, K::violet);
    panel (g, panelR.withX (12).withWidth (1024), K::cyan, true);
    panel (g, { 1044, 432, 224, 344 }, K::amber);
}
// ---------------------------------------------------------------------------------------- griglia: dati
std::vector<int> Editor::lanesOf (int ins) const { const int l = laneOfInstr (ins); if (l < 0) return { KICK, SNARE, HATS, PERC }; return { l }; }
juce::String Editor::instrName (int ins) const
{
    if (laneOfInstr (ins) == CHOP && proc.fixedOn && proc.fixed.loopChop) return U ("IL TUO SAMPLE");
    return U (instruments()[(size_t) ins].name);
}
bool Editor::instrOn (int ins) const
{
    auto S = proc.snap();
    for (int l : lanesOf (ins)) { if (! S->lane[(size_t) l].empty()) return true; for (int s = 0; s < NSEC; ++s) if (proc.secHas[(size_t) s][(size_t) l] && ! proc.secOv[(size_t) s][(size_t) l].empty()) return true; }
    return false;
}
bool Editor::cellOn (int ins, int part) const
{
    const auto sg = proc.song(); if (part < 0 || part >= (int) sg->size()) return instrOn (ins);
    const int sec = (*sg)[(size_t) part].sec; auto S = proc.snapForSec (sec);
    for (int l : lanesOf (ins)) if (! proc.sections[(size_t) sec].mute[(size_t) l] && ! S->lane[(size_t) l].empty()) return true;
    return false;
}
int Editor::cellState (int ins, int part) const
{
    const auto sg = proc.song(); if (part < 0 || part >= (int) sg->size()) return instrOn (ins) ? 1 : 0;
    const int sec = (*sg)[(size_t) part].sec; auto S = proc.snapForSec (sec);
    bool content = false, plays = false;
    for (int l : lanesOf (ins)) if (! S->lane[(size_t) l].empty()) { content = true; plays |= ! proc.sections[(size_t) sec].mute[(size_t) l]; }
    return ! content ? 0 : plays ? 1 : 2;
}
void Editor::clearCell (int ins, int part)
{
    const auto sg = proc.song(); if (part < 0 || part >= (int) sg->size()) return;
    const int sec = (*sg)[(size_t) part].sec;
    proc.secDiff = true;
    for (int l : lanesOf (ins)) { proc.secOv[(size_t) sec][(size_t) l].clear(); proc.secHas[(size_t) sec][(size_t) l] = true; proc.sections[(size_t) sec].mute[(size_t) l] = false; }
    proc.rebuildSecSnaps(); proc.edit ([] (Snap&) {});
    info = instrName (ins) + U (" tolto da ") + secName (sec) + U (" (tutte le ") + secName (sec) + U (" del brano). + per rimetterlo.");
}
int Editor::selSec() const { const auto sg = proc.song(); return selPart >= 0 && selPart < (int) sg->size() ? (*sg)[(size_t) selPart].sec : proc.mainSec; }
std::shared_ptr<const Snap> Editor::viewSnap() const { return selPart >= 0 ? proc.snapForSec (selSec()) : proc.snap(); }
void Editor::editLanes (const std::vector<int>& lanes, const std::function<void (Snap&)>& fn)
{
    const int sec = selSec(); bool own = false; for (int l : lanes) own |= proc.secDiff && selPart >= 0 && proc.secHas[(size_t) sec][(size_t) l];
    if (! own) { proc.edit (fn); return; }
    Snap t = *viewSnap(); fn (t);
    for (int l : lanes) if (proc.secHas[(size_t) sec][(size_t) l]) proc.secOv[(size_t) sec][(size_t) l] = t.lane[(size_t) l];
    // le corsie senza parti proprie restano nel pattern principale
    std::vector<int> rest; for (int l : lanes) if (! proc.secHas[(size_t) sec][(size_t) l]) rest.push_back (l);
    if (! rest.empty()) proc.edit ([&t, rest] (Snap& s) { for (int l : rest) s.lane[(size_t) l] = t.lane[(size_t) l]; s.rowMute = t.rowMute; });
    else proc.edit ([] (Snap&) {});   // ricostruisce le sezioni
}
void Editor::setCell (int ins, int part, bool on)
{
    const auto sg = proc.song(); if (part < 0 || part >= (int) sg->size()) return;
    const int sec = (*sg)[(size_t) part].sec;
    if (on && ! instrOn (ins)) { regenCell (ins, -1); }
    if (on && cellState (ins, part) == 0)
    {   // la sezione era stata svuotata: torna al pattern principale, e se anche quello e' vuoto la scrivo qui
        bool any = false; for (int l : lanesOf (ins)) { if (proc.secHas[(size_t) sec][(size_t) l] && proc.secOv[(size_t) sec][(size_t) l].empty()) { proc.secHas[(size_t) sec][(size_t) l] = false; any = true; } }
        if (any) proc.rebuildSecSnaps();
        if (cellState (ins, part) == 0) regenCell (ins, part);
    }
    auto ls = lanesOf (ins);
    for (int l : ls) proc.sections[(size_t) sec].mute[(size_t) l] = ! on;
    const bool loopHere = proc.v ("song") < 0.5f && juce::roundToInt (proc.v ("section")) == sec;
    proc.edit ([ls, on, loopHere] (Snap& s) { if (loopHere) for (int l : ls) s.mute[(size_t) l] = ! on; });
}
void Editor::regenCell (int ins, int part)
{
    const auto sg = proc.song(); auto ls = lanesOf (ins);
    const int sec = part >= 0 && part < (int) sg->size() ? (*sg)[(size_t) part].sec : -1;
    if (sec < 0 || sec == proc.mainSec)
    {   // il pattern principale (l'hook): cambia ovunque non ci siano parti proprie
        if (laneOfInstr (ins) < 0) proc.rerollDrums(); else proc.rerollLane (ls[0]);
        info = instrName (ins) + U (": rigenerato (vale per tutte le sezioni senza parti proprie).");
        return;
    }
    proc.remember();
    auto S = proc.snap(); GenOpts o; o.melChar = proc.melCharSel; o.section = sec;
    const Snap A = makeFromGroove (proc.groove, proc.giro, S->key, S->minor, proc.half, (juce::uint32) proc.rng.nextInt() | 1u, proc.fx(), proc.withMode (o));
    proc.secDiff = true;
    for (int l : ls) { proc.secOv[(size_t) sec][(size_t) l] = A.lane[(size_t) l]; proc.secHas[(size_t) sec][(size_t) l] = true; }
    proc.rebuildSecSnaps(); proc.remember();
    info = instrName (ins) + U (" in ") + secName (sec) + U (": parte nuova solo per questa sezione.");
}
void Editor::removeInstr (int ins)
{
    auto ls = lanesOf (ins); proc.remember();
    for (int s = 0; s < NSEC; ++s) for (int l : ls) proc.secHas[(size_t) s][(size_t) l] = false;
    for (int l : ls) proc.lockLane[(size_t) l] = false;
    proc.edit ([ls] (Snap& s) { for (int l : ls) s.lane[(size_t) l].clear(); });
    proc.remember(); info = instrName (ins) + U (" tolto. + AGGIUNGI STRUMENTO per rimetterlo.");
}
void Editor::selectCell (int ins, int part)
{
    selInstr = ins; selPart = part; sel.clear(); edMode = 0;
    const auto sg = proc.song();
    if (part >= 0 && part < (int) sg->size() && proc.v ("song") < 0.5f) proc.selectSection ((*sg)[(size_t) part].sec);
    const int l = laneOfInstr (ins);
    if (l < 0) editLane = -1; else openEditor (l);
    repaint();
}
void Editor::layoutGrid()
{
    rowsShown.clear(); for (int i = 0; i < (int) instruments().size(); ++i) if (instrOn (i)) rowsShown.push_back (i);
    const auto sg = proc.song(); const int n = juce::jmax (1, (int) sg->size());
    const float x0 = 200, x1 = 1206, cw = (x1 - x0) / n;
    colR.clear(); for (int i = 0; i < n; ++i) colR.push_back ({ x0 + i * cw, 58, cw - 4, 24 });
    addSecR = { 1210, 58, 50, 24 };
    const int nr = (int) rowsShown.size(); const float rh = juce::jlimit (26.0f, 46.0f, nr > 0 ? 290.0f / nr : 46.0f);
    rowHeadR.clear(); rowNameR.clear(); rowSndPrevR.clear(); rowSndNextR.clear(); rowRegenR.clear(); rowSoloR.clear(); rowMuteR.clear(); rowDragR.clear(); rowMoreR.clear(); cellR.clear();
    float y = 88;
    for (int i = 0; i < nr; ++i)
    {
        const juce::Rectangle<float> h (24, y, 168, rh - 4); rowHeadR.push_back (h);
        const float by = h.getCentreY() - 7;
        rowNameR.push_back (h.withWidth (76));
        rowSndPrevR.push_back ({ 100, by, 13, 14 }); rowSndNextR.push_back ({ 115, by, 13, 14 });
        rowRegenR.push_back ({ 130, by, 14, 14 }); rowSoloR.push_back ({ 146, by, 14, 14 }); rowMuteR.push_back ({ 162, by, 14, 14 }); rowDragR.push_back ({ 178, by, 13, 14 });
        rowMoreR.push_back ({});
        std::vector<juce::Rectangle<float>> cr; for (int c = 0; c < n; ++c) cr.push_back ({ colR[(size_t) c].getX(), y, colR[(size_t) c].getWidth(), rh - 4 });
        cellR.push_back (cr); y += rh;
    }
    rowAddR = { 24, y + 2, 1236, 26 }; addInstrR = rowAddR;
    if (selInstr >= (int) instruments().size() || std::find (rowsShown.begin(), rowsShown.end(), selInstr) == rowsShown.end()) selInstr = rowsShown.empty() ? 0 : rowsShown[0];
    if (selPart >= (int) sg->size()) selPart = (int) sg->size() - 1;
    const int l = laneOfInstr (selInstr);
    if (l < 0 || rowsShown.empty()) editLane = -1;
    else if (editLane != l) { editLane = l; edNotes = viewSnap()->lane[(size_t) l]; sel.clear(); edMode = 0; edRange(); }
}
// ---------------------------------------------------------------------------------------- disegno
void Editor::refreshPartEv()
{
    const auto sg = proc.song(); auto S = proc.snap();
    juce::uint64 k = (juce::uint64) (size_t) S.get() * 1099511628211ull ^ (juce::uint64) (size_t) sg.get() ^ ((juce::uint64) proc.seed.load() << 20);
    const auto M = proc.macros(); k = k * 31 + (juce::uint64) (M.density * 1000) * 7 + (juce::uint64) (M.energy * 1000) * 13 + (juce::uint64) (M.movement * 1000) * 17 + (juce::uint64) (M.space * 1000) * 19;
    for (int s = 0; s < NSEC; ++s)
    {
        const auto& m = proc.sections[(size_t) s].m; k = k * 1000003u + (juce::uint64) (m.density * 997 + m.energy * 991 * 3 + m.movement * 983 * 5 + m.space * 977 * 7);
        for (int l = 0; l < NL; ++l) { k = k * 3 + (proc.sections[(size_t) s].mute[(size_t) l] ? 1 : 0) + (proc.secHas[(size_t) s][(size_t) l] ? 2 : 0); k ^= (juce::uint64) proc.secOv[(size_t) s][(size_t) l].size() << (l % 20); }
    }
    k ^= (juce::uint64) proc.secDiff << 63;
    if (k == partKey && partEv.size() == sg->size()) return;
    partKey = k; partEv.assign (sg->size(), {});
    auto be = std::make_unique<BarEvents>(); int bar0 = 0;
    for (int p = 0; p < (int) sg->size(); ++p)
    {
        const int nb = juce::jmin (8, (*sg)[(size_t) p].bars);
        for (int b = 0; b < nb; ++b)
        {
            Macros Mm; BarCtx bc; proc.barFor (bar0 + b, Mm, bc, true);
            bc.mute = proc.sections[(size_t) juce::jmax (0, bc.sec)].mute; bc.useMute = true;   // la griglia ignora il solo
            renderBar (*proc.snapForSec (bc.sec), Mm, proc.seed.load() + bc.seedAdd, bar0 + b, *be, &bc);
            for (int q = 0; q < be->n; ++q) { Ev e = be->ev[q]; e.t += b * BPB; partEv[(size_t) p].push_back (e); }
        }
        bar0 += (*sg)[(size_t) p].bars;
    }
}
Editor::UState Editor::capture() const
{
    UState u; u.s = proc.snap(); u.ov = proc.secOv; u.has = proc.secHas; u.sec = proc.sections; u.song = *proc.song();
    u.seed = proc.seed.load(); u.groove = proc.groove; u.giro = proc.giro; u.half = proc.half; u.secDiff = proc.secDiff; return u;
}
juce::uint64 Editor::stateHash (const UState& u) const
{
    juce::uint64 k = (juce::uint64) (size_t) u.s.get() ^ ((juce::uint64) u.seed << 17) ^ ((juce::uint64) (u.groove + 7) << 40) ^ ((juce::uint64) (u.giro + 3) << 50) ^ (u.half ? 1ull << 61 : 0) ^ (u.secDiff ? 1ull << 62 : 0);
    for (auto& p : u.song) k = k * 131 + (juce::uint64) (p.sec * 64 + p.bars);
    for (int s = 0; s < NSEC; ++s)
    {
        const auto& m = u.sec[(size_t) s].m; k = k * 1000003u + (juce::uint64) (m.density * 997 + m.energy * 991 * 3 + m.movement * 983 * 5 + m.space * 977 * 7);
        for (int l = 0; l < NL; ++l)
        {
            k = k * 3 + (u.sec[(size_t) s].mute[(size_t) l] ? 1 : 0) + (u.has[(size_t) s][(size_t) l] ? 2 : 0);
            for (auto& n : u.ov[(size_t) s][(size_t) l]) k = k * 31 + (juce::uint64) (n.t * 96) * 7 + (juce::uint64) n.note * 3 + (juce::uint64) (n.len * 96) + (juce::uint64) n.vel;
        }
    }
    return k;
}
void Editor::restore (const UState& u)
{
    proc.secOv = u.ov; proc.secHas = u.has; proc.sections = u.sec; proc.secDiff = u.secDiff;
    proc.seed = u.seed; proc.groove = u.groove; proc.giro = u.giro; proc.half = u.half;
    proc.setSong (u.song);
    auto s = u.s; proc.edit ([s] (Snap& x) { x = *s; });
    proc.rebuildSecSnaps();
}
void Editor::doUndo (bool redo)
{
    auto& from = redo ? redoSt : undoSt; auto& to = redo ? undoSt : redoSt;
    if (from.empty()) { info = redo ? U ("Niente da rifare.") : U ("Niente da annullare."); repaint(); return; }
    pendingU.reset();
    to.push_back (capture()); restore (from.back()); from.pop_back();
    edMode = 0; sel.clear(); if (editLane >= 0) edNotes = viewSnap()->lane[(size_t) editLane];
    info = redo ? U ("Rifatto.") : U ("Annullato (") + juce::String ((int) undoSt.size()) + U (" passi ancora indietro).");
    repaint();
}
void Editor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scaler.s));
    const float sc = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (bg.isNull() || std::abs (bgScale - sc) > 0.01f || bgTheme != skin::cur()) { bgTheme = skin::cur(); bgScale = sc; bg = juce::Image (juce::Image::RGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), false); juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (sc)); paintStatic (ig); }
    { g.saveState(); g.addTransform (juce::AffineTransform::scale (1.0f / sc)); g.drawImageAt (bg, 0, 0); g.restoreState(); }
    layoutGrid(); refreshPartEv();
    auto S = proc.snap();
    // ---------------- barra
    chip (g, playR, proc.v ("play") > 0.5f ? U ("\xe2\x96\xa0  ANTEPRIMA") : U ("\xe2\x96\xb6  ANTEPRIMA"), proc.v ("play") > 0.5f, K::mint, 7.5f);
    chip (g, loopR, proc.v ("song") > 0.5f ? "BRANO" : "LOOP", proc.v ("song") > 0.5f, K::mint, 7.5f);
    chip (g, grooveR, grooveName (proc.groove) + "  v", false, K::cyan, 7.5f);
    chip (g, giroR, (proc.fixedOn && ! proc.fixed.giro.empty() ? U ("GIRO DEL FILE") : proc.scaleMode > 0 ? U ("GIRO ") + juce::String (modeName (proc.scaleMode)).toUpperCase() + (proc.giro < 0 ? juce::String() : " " + juce::String (proc.giro % (int) modalGiri (proc.scaleMode).size() + 1)) : proc.giro < 0 ? juce::String ("GIRO AUTO") : giroName (proc.giro).toUpperCase()) + "  v", proc.giro >= 0 || proc.fixedOn, K::cyan, 6.5f);
    chip (g, keyR, juce::String (keyNames[S->key]) + (S->mode > 0 ? juce::String (modeShort (S->mode)) : S->minor ? juce::String (" min") : juce::String (" magg")), S->mode > 0, K::cyan, 7.0f);
    chip (g, halfR, "HALF", proc.half, K::cyan, 7.0f);
    chip (g, casR, "CASUALE", flash > 0, K::pink, 8.5f);
    chip (g, ideaR, "NUOVA IDEA", flashIdea > 0, K::pink, 8.0f);
    chip (g, presetR, "IDEE  v", proc.curPreset >= 0, K::pink, 7.0f);
    chip (g, prevR, U ("\xe2\x86\xb6"), false, K::pink, 10.0f); chip (g, nextR, U ("\xe2\x86\xb7"), false, K::pink, 10.0f);
    if (! undoSt.empty()) { g.setFont (num (5.5f)); g.setColour (K::sub); g.drawText (juce::String ((int) undoSt.size()), prevR.withTrimmedLeft (26).withTrimmedBottom (14), juce::Justification::centred); }
    chip (g, fmtR.withWidth (fmtR.getWidth() / 2 - 1), "MIDI", ! proc.fmtWav, K::mint, 6.5f);
    chip (g, fmtR.withTrimmedLeft (fmtR.getWidth() / 2 + 1), "WAV", proc.fmtWav, K::mint, 6.5f);
    chip (g, dragAllR, U ("8\xe2\x87\xa2"), dragging && dragLane == -1, K::mint, 7.5f);
    chip (g, exportR, U ("BRANO\xe2\x87\xa2"), dragging && dragLane == -3, K::mint, 6.0f);
    paintGrid (g);
    paintPanel (g);
    // ---------------- fallo vivere
    g.setFont (cap (7.0f)); g.setColour (K::amber); g.drawText (U ("FALLO VIVERE  (TUTTO IL BRANO)"), juce::Rectangle<float> (1060, 434, 190, 10), juce::Justification::centredLeft);
    {   // le macro della sezione scelta: spostano le manopole solo li'
        const int ss = selSec(); const Macros D0 {}; const auto& Sm = proc.sections[(size_t) ss].m;
        g.setFont (cap (6.0f)); g.setColour (K::sub); g.drawText (U ("SOLO IN ") + juce::String (secName (ss)).toUpperCase(), juce::Rectangle<float> (1060, 641, 190, 11), juce::Justification::centredLeft);
        const float vals[4] = { Sm.density - D0.density, Sm.energy - D0.energy, Sm.movement - D0.movement, Sm.space - D0.space };
        static const char* nm[4] = { "DENSITY", "ENERGY", "MOVEMENT", "SPACE" }; const juce::Colour cs[4] = { K::cyan, K::amber, K::violet, K::mint };
        for (int i = 0; i < 4; ++i)
        {
            const auto r = secSlR[i]; g.setColour (K::lo.withAlpha (0.5f)); g.fillRoundedRectangle (r, 4);
            const float cx = r.getX() + 70 + (r.getWidth() - 70) * 0.5f, w = (r.getWidth() - 70) * 0.5f * juce::jlimit (-1.0f, 1.0f, vals[i] * 2.0f);
            g.setColour (cs[i].withAlpha (0.55f)); g.fillRect (juce::Rectangle<float> (juce::jmin (cx, cx + w), r.getY() + 2, std::abs (w), r.getHeight() - 4));
            g.setColour (K::hi.withAlpha (0.25f)); g.fillRect (cx - 0.5f, r.getY() + 1, 1.0f, r.getHeight() - 2);
            g.setFont (cap (5.5f)); g.setColour (K::ink); g.drawText (nm[i], r.withWidth (66).withTrimmedLeft (5), juce::Justification::centredLeft);
            g.setFont (num (5.5f)); g.setColour (K::sub); g.drawText ((vals[i] >= 0 ? "+" : "") + juce::String (juce::roundToInt (vals[i] * 100)), r.withTrimmedRight (4), juce::Justification::centredRight);
        }
    }
    chip (g, varR, "VARIATE", flash > 0, K::amber, 7.0f);
    chip (g, abR, proc.abOriginal.load() ? "ORIGINALE" : "A / B", proc.abOriginal.load(), K::red, 6.5f);
    { g.setColour (K::lo.withAlpha (0.5f)); g.fillRoundedRectangle (humR, 6); g.setColour (K::amber.withAlpha (0.32f)); g.fillRoundedRectangle (humR.withWidth (humR.getWidth() * juce::jlimit (0.0f, 1.0f, proc.v ("human"))), 6);
      g.setFont (f (8.0f)); g.setColour (K::ink); g.drawText (U ("UMANITA' ") + juce::String (juce::roundToInt (proc.v ("human") * 100)) + "%", humR, juce::Justification::centred); }
    { const int nt = (int) proc.tips().size(); chip (g, tipsR, U ("CONSIGLI (") + juce::String (nt) + ")", tipsOpen, K::amber, 5.5f); }
    {
        const int cs = proc.capState.load(); const bool blink = (juce::Time::getMillisecondCounter() / 400) % 2 == 0;
        const juce::String t = cs == 1 ? U ("PRONTO: PREMI PLAY") : cs == 2 ? U ("ASCOLTO ") + juce::String (juce::jmin (8, (int) (proc.capPos.load() / 4) + 1)) + U ("/8") : U ("CATTURA IL MIDI");
        chip (g, capR, t, cs > 0 && (cs == 2 || blink), K::red, 5.0f);
    }
    // ---------------- piede
    g.setFont (f (8.0f)); g.setColour (info.isNotEmpty() ? K::ink : K::faint);
    g.drawText (info.isNotEmpty() ? info : U ("clic = apri sotto  |  + = aggiungi  |  doppio clic = rigenera  |  sulla casella: M = muta, \xc3\x97 = togli dalla sezione  |  S = solo"),
                juce::Rectangle<float> (24, 780, 820, 18), juce::Justification::centredLeft, true);
    chip (g, formR, U ("ALTRO  v"), false, K::sub, 6.0f);
    skin::chipDraw (g, themeR, false);
    // ---------------- finestre
    auto dim = [&g] { g.setColour (K::bg0.withAlpha (0.72f)); g.fillRect (0.0f, 0.0f, (float) W, (float) H); };
    if (proc.vars.open || tipsOpen)
    {
        dim(); g.saveState(); g.addTransform (juce::AffineTransform::translation (dlgOff));
        if (proc.vars.open) paintVariants (g); else paintTips (g);
        g.restoreState();
    }
    else if (overlay != OV_NONE)
    {
        dim(); g.setColour (K::bg0); g.fillRoundedRectangle (ovR, 16); panel (g, ovR, overlay == OV_FILE ? K::cyan : overlay == OV_ADD ? K::violet : overlay == OV_SOUND ? laneCol (juce::jmax (0, sndLane)) : K::pink, true);
        chip (g, ovCloseR, U ("\xc3\x97"), false, K::sub, 10.0f);
        if (overlay == OV_START) paintStart (g); else if (overlay == OV_FILE) paintFile (g); else if (overlay == OV_ADD) paintAdd (g); else paintSound (g);
    }
    if (dropHover) paintDrop (g);
}
void Editor::paintGrid (juce::Graphics& g)
{
    const auto sg = proc.song(); const bool songOn = proc.v ("song") > 0.5f; const int playPart = proc.uiPart.load(); const int loopSec = juce::roundToInt (proc.v ("section"));
    static const juce::Colour* scol[NSEC] = { &K::cyan, &K::violet, &K::pink, &K::amber, &K::cyan, &K::mint, &K::blue };
    chip (g, startR, U ("INIZIO"), false, K::cyan, 6.5f);
    chip (g, projR, U ("PROGETTO  v"), false, K::cyan, 6.0f);
    // intestazione: le parti del brano
    for (int c = 0; c < (int) colR.size() && c < (int) sg->size(); ++c)
    {
        const auto& P = (*sg)[(size_t) c]; const auto r = colR[(size_t) c]; const auto col = *scol[P.sec];
        const bool now = songOn ? (proc.uiPlaying.load() && c == playPart) : P.sec == loopSec;
        const bool selc = c == selPart;
        g.setColour (col.withAlpha (selc ? 0.32f : now ? 0.24f : 0.12f)); g.fillRoundedRectangle (r, 5);
        if (selc || now) { g.setColour (col.withAlpha (selc ? 1.0f : 0.6f)); g.drawRoundedRectangle (r.reduced (0.5f), 5, selc ? 1.4f : 1.0f); }
        bool own = false; for (bool b : proc.secHas[(size_t) P.sec]) own |= b && proc.secDiff;
        g.setFont (cap (r.getWidth() < 70 ? 6.0f : 7.0f)); g.setColour (K::ink); g.drawText (secShort (P.sec), r.withTrimmedRight (20).reduced (6, 0), juce::Justification::centredLeft, true);
        g.setFont (num (6.5f)); g.setColour (col); g.drawText (juce::String (P.bars) + (own ? "*" : ""), r.withTrimmedLeft (r.getWidth() - 24), juce::Justification::centred);
    }
    chip (g, addSecR, U ("+ SEZ."), false, K::sub, 6.0f);
    if (songOn && proc.uiPlaying.load() && playPart >= 0 && playPart < (int) colR.size())
    {   // dove sta suonando dentro la parte
        int b0 = 0; for (int i = 0; i < playPart; ++i) b0 += (*sg)[(size_t) i].bars;
        const double tot = juce::jmax (1, songBars (*sg)); const double b = std::fmod (proc.uiPpq.load() / BPB, tot) - b0;
        const auto r = colR[(size_t) playPart]; const float x = r.getX() + r.getWidth() * (float) juce::jlimit (0.0, 1.0, b / juce::jmax (1, (*sg)[(size_t) playPart].bars));
        g.setColour (K::ink.withAlpha (0.8f)); g.fillRect (x, r.getBottom() - 3, 2.0f, (rowAddR.getY() - r.getBottom()) + 3);
    }
    if (rowsShown.empty())
    {
        g.setFont (f (11.0f)); g.setColour (K::sub);
        g.drawText (U ("Nessuno strumento: + AGGIUNGI STRUMENTO, oppure NUOVO / DA UN FILE"), juce::Rectangle<float> (200, 120, 1000, 60), juce::Justification::centred);
    }
    const auto mp = getMouseXYRelative().toFloat() / scaler.s;
    for (int i = 0; i < (int) rowsShown.size(); ++i)
    {
        const int ins = rowsShown[(size_t) i]; const auto c = instrCol (ins); const auto h = rowHeadR[(size_t) i]; const int ln = laneOfInstr (ins);
        const bool selr = ins == selInstr;
        g.setColour (c.withAlpha (selr ? 0.16f : 0.07f)); g.fillRoundedRectangle (h, 6);
        g.setColour (c); g.fillRoundedRectangle (h.withWidth (3).reduced (0, 4), 1.5f);
        const bool two = h.getHeight() >= 30;
        g.setFont (cap (7.5f)); g.setColour (K::ink); g.drawText (instrName (ins), juce::Rectangle<float> (h.getX() + 10, two ? h.getY() + 4 : h.getY(), 66, two ? 14 : h.getHeight()), juce::Justification::centredLeft, true);
        if (two)
        {
            juce::String sl;
            if (ln >= 0) { const auto& ls = (*proc.sounds())[(size_t) ln]; sl = soundLabel (ln, ls); }
            else sl = U ("KIT  ") + (proc.drumPresetStyle >= 0 ? proc.drumPresetName : grooveName (proc.groove));
            g.setFont (f (7.0f)); g.setColour (c); g.drawText (sl.toUpperCase(), juce::Rectangle<float> (h.getX() + 10, h.getY() + 18, 66, 12), juce::Justification::centredLeft, true);
        }
        bool lk = false; for (int l : lanesOf (ins)) lk |= proc.lockLane[(size_t) l];
        if (lk) padlock (g, { h.getX() + 64, h.getY() + 2, 12, 12 }, true, K::cyan);
        arrow (g, rowSndPrevR[(size_t) i], false, c, rowSndPrevR[(size_t) i].contains (mp)); arrow (g, rowSndNextR[(size_t) i], true, c, rowSndNextR[(size_t) i].contains (mp));
        chip (g, rowRegenR[(size_t) i], U ("\xe2\x9f\xb3"), false, K::pink, 6.5f, rowRegenR[(size_t) i].contains (mp));
        bool allOff = true; for (int p = 0; p < (int) sg->size(); ++p) allOff &= ! cellOn (ins, p);
        chip (g, rowMuteR[(size_t) i], "M", allOff, K::red, 6.0f, rowMuteR[(size_t) i].contains (mp));
        chip (g, rowDragR[(size_t) i], U ("\xe2\x87\xa2"), dragging && dragLane == (ln < 0 ? -4 : ln), K::mint, 6.5f, rowDragR[(size_t) i].contains (mp));
        chip (g, rowSoloR[(size_t) i], "S", soloOn (ins), K::amber, 6.0f, rowSoloR[(size_t) i].contains (mp));
        for (int p = 0; p < (int) cellR[(size_t) i].size() && p < (int) sg->size(); ++p)
        {
            const auto r = cellR[(size_t) i][(size_t) p]; const int st = cellState (ins, p); const bool selc = selr && p == selPart; const bool hov = r.contains (mp) && overlay == OV_NONE;
            const int sec = (*sg)[(size_t) p].sec; const auto ls = lanesOf (ins);
            if (st == 0)
            {
                dashedBox (g, r.reduced (1), K::hi.withAlpha (hov ? 0.35f : 0.14f));
                g.setFont (f (hov ? 13.0f : 11.0f)); g.setColour (hov ? c : K::faint.withAlpha (0.6f)); g.drawText ("+", r, juce::Justification::centred);
                if (selc) { g.setColour (K::ink.withAlpha (0.8f)); g.drawRoundedRectangle (r, 5, 1.4f); }
                continue;
            }
            const bool muted = st == 2; const bool soloOut = proc.soloMask.load() != 0 && ! soloOn (ins);
            const auto inner = r.reduced (4, 4);
            if (muted)
            {   // muta: grigia e rigata, le note restano visibili
                g.setColour (K::hi.withAlpha (0.05f)); g.fillRoundedRectangle (r, 5);
                g.saveState(); g.reduceClipRegion (r.toNearestInt());
                g.setColour (K::hi.withAlpha (0.07f)); for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 7) g.drawLine (x, r.getBottom(), x + r.getHeight(), r.getY(), 1.0f);
                g.restoreState();
                g.setColour (K::faint.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (0.5f), 5, 1.0f);
            }
            else { g.setColour (c.withAlpha ((selc ? 0.30f : hov ? 0.22f : 0.15f) * (soloOut ? 0.4f : 1.0f))); g.fillRoundedRectangle (r, 5); }
            // le note: quello che suona davvero in questa parte (le prime 8 battute); se muta, il pattern in grigio
            g.saveState(); g.reduceClipRegion (inner.toNearestInt());
            const float span = (float) juce::jmin (8, (*sg)[(size_t) p].bars) * BPB;
            std::vector<Ev> evs;
            if (! muted && p < (int) partEv.size()) { for (auto& e : partEv[(size_t) p]) if (std::find (ls.begin(), ls.end(), e.lane) != ls.end()) evs.push_back (e); }
            else { auto Ss = proc.snapForSec (sec); for (int l : ls) for (auto& n : Ss->lane[(size_t) l]) if (n.t < span) evs.push_back ({ l, n.note, n.vel, n.t, n.len }); }
            const auto nc = [&] (int l) { return muted ? K::faint : soloOut ? (ln < 0 ? laneCol (l) : c).withMultipliedAlpha (0.35f) : (ln < 0 ? laneCol (l) : c); };
            if (ln < 0)
            {
                for (auto& e : evs)
                {
                    const int k = (int) (std::find (ls.begin(), ls.end(), e.lane) - ls.begin());
                    const float yy = inner.getY() + inner.getHeight() * (0.12f + 0.25f * (3 - k));
                    g.setColour (nc (e.lane).withAlpha ((muted ? 0.5f : 0.35f + 0.6f * e.vel / 127.0f))); g.fillRect (inner.getX() + inner.getWidth() * e.t / span, yy - 1, 1.6f, 2.5f);
                }
            }
            else
            {
                int lo = 127, hi = 0; for (auto& e : evs) { lo = juce::jmin (lo, e.note); hi = juce::jmax (hi, e.note); }
                for (auto& e : evs)
                {
                    const float yy = hi > lo ? inner.getBottom() - 2 - (inner.getHeight() - 3) * (e.note - lo) / (float) (hi - lo) : inner.getCentreY();
                    g.setColour (nc (ln).withAlpha (muted ? 0.5f : 0.4f + 0.55f * e.vel / 127.0f)); g.fillRect (inner.getX() + inner.getWidth() * e.t / span, yy - 1, juce::jmax (1.5f, inner.getWidth() * e.len / span - 0.5f), 2.2f);
                }
            }
            g.restoreState();
            if (muted) { g.setFont (cap (6.0f)); g.setColour (K::sub); g.drawText ("MUTO", r.reduced (5, 2), juce::Justification::bottomLeft); }
            bool own = false; for (int l : ls) own |= proc.secDiff && proc.secHas[(size_t) sec][(size_t) l];
            if (own && ! hov) { g.setColour (c); g.fillEllipse (r.getRight() - 7, r.getY() + 3, 4, 4); }
            if (hov && r.getWidth() > 44)
            {   // sulla casella: M = muta qui, x = togli da questa sezione
                chip (g, cellMuteR (r), "M", muted, K::red, 5.5f, cellMuteR (r).contains (mp));
                chip (g, cellDelR (r), U ("\xc3\x97"), false, K::sub, 6.5f, cellDelR (r).contains (mp));
            }
            if (selc) { g.setColour (K::ink); g.drawRoundedRectangle (r.reduced (0.5f), 5, 1.6f); }
        }
    }
    // aggiungi strumento
    { const bool hov = rowAddR.contains (mp) && overlay == OV_NONE; dashedBox (g, rowAddR, (hov ? K::violet : K::hi.withAlpha (0.2f)), 6);
      g.setFont (cap (7.5f)); g.setColour (hov ? K::ink : K::sub); g.drawText (U ("+  AGGIUNGI STRUMENTO"), rowAddR, juce::Justification::centred); }
    g.setFont (f (7.0f)); g.setColour (K::faint);
    g.drawText (U ("* = la sezione ha parti sue  |  clic sul nome di una sezione gia' scelta = tipo, lunghezza, sposta"), juce::Rectangle<float> (200, rowAddR.getBottom() + 1, 900, 11), juce::Justification::centredLeft);
}
void Editor::paintPanel (juce::Graphics& g)
{
    if (rowsShown.empty()) { g.setFont (f (11.0f)); g.setColour (K::sub); g.drawText (U ("Aggiungi uno strumento: qui sotto si apre il suo editor."), panelR.withWidth (1010), juce::Justification::centred); return; }
    const int ins = selInstr; const auto c = instrCol (ins); const int ln = laneOfInstr (ins);
    const auto sg = proc.song(); const int sec = selSec();
    g.setFont (cap (8.5f)); g.setColour (c);
    g.drawText (instrName (ins), juce::Rectangle<float> (36, 440, 200, 12), juce::Justification::centredLeft, true);
    bool own = false; for (int l : lanesOf (ins)) own |= proc.secDiff && proc.secHas[(size_t) sec][(size_t) l];
    g.setFont (f (7.5f)); g.setColour (K::sub);
    g.drawText (juce::String (secName (sec)) + (own ? U ("  (parte sua)") : sec == proc.mainSec ? U ("  (pattern principale)") : U ("  (come l'hook)")) + (cellOn (ins, selPart) ? juce::String() : U ("  -  SPENTO QUI")),
                juce::Rectangle<float> (36, 452, 200, 12), juce::Justification::centredLeft, true);
    if (ln < 0)
    {
        chip (g, pKitR, U ("KIT CASUALE"), false, K::mint, 6.5f);
        chip (g, pCharR, "v", false, K::mint, 6.5f);
        chip (g, pPadR, U ("PAD CASUALE"), false, rowCol (padSel), 6.5f);
        chip (g, pGrooveR, U ("GROOVE  v"), false, K::amber, 6.5f);
        chip (g, pVariaR, U ("VARIA  v"), proc.varHas, K::amber, 6.5f);
        pRegenR = { 648, 440, 92, 22 }; pVarR = { 744, 440, 80, 22 }; pDragR = { 900, 440, 126, 22 };
        chip (g, pRegenR, U ("\xe2\x9f\xb3 RIGENERA"), false, K::pink, 6.5f);
        chip (g, pVarR, U ("VARIANTI"), false, K::pink, 6.5f);
        chip (g, pDragR, proc.fmtWav ? U ("BATTERIA WAV \xe2\x87\xa2") : U ("BATTERIA MIDI \xe2\x87\xa2"), dragging && dragLane == -4, K::mint, 6.0f);
        paintSeq (g, nullptr, 0);
        return;
    }
    // altri strumenti: suono e piano roll
    if (edMode == 0) { edNotes = viewSnap()->lane[(size_t) ln]; sel.erase (std::remove_if (sel.begin(), sel.end(), [this] (int i) { return i >= (int) edNotes.size(); }), sel.end()); }
    const auto mp = getMouseXYRelative().toFloat() / scaler.s;
    pPrevR = { 240, 443, 16, 16 }; pKitR = { 260, 440, 150, 22 }; pNextR = { 414, 443, 16, 16 };
    pRegenR = { 440, 440, 88, 22 }; pVarR = { 532, 440, 76, 22 }; pOctDnR = { 612, 440, 54, 22 }; pOctUpR = { 670, 440, 54, 22 };
    pGridChipR = { 728, 440, 84, 22 }; pScaleR = { 816, 440, 66, 22 }; pDelR = { 886, 440, 66, 22 }; pDragR = { 956, 440, 70, 22 };
    arrow (g, pPrevR, false, c, pPrevR.contains (mp)); arrow (g, pNextR, true, c, pNextR.contains (mp));
    { const auto& ls = (*proc.sounds())[(size_t) ln]; chip (g, pKitR, soundLabel (ln, ls).toUpperCase() + U ("  \xe2\x96\xbe"), true, c, 6.5f); }
    chip (g, pRegenR, U ("\xe2\x9f\xb3 RIGENERA"), false, K::pink, 6.5f);
    chip (g, pVarR, U ("VARIANTI"), false, K::pink, 6.5f);
    chip (g, pOctDnR, U ("OTT. -"), false, c, 6.5f); chip (g, pOctUpR, U ("OTT. +"), false, c, 6.5f);
    chip (g, pGridChipR, edGrid > 0.4f ? "GRIGLIA 1/8" : edGrid > 0.2f ? "GRIGLIA 1/16" : edGrid > 0.15f ? "GRIGLIA 1/16T" : "GRIGLIA 1/32", false, K::sub, 6.0f);
    chip (g, pScaleR, edScale ? "IN SCALA" : "LIBERO", edScale, K::cyan, 6.5f);
    chip (g, pDelR, "CANCELLA", false, K::red, 6.5f);
    chip (g, pDragR, proc.fmtWav ? U ("WAV \xe2\x87\xa2") : U ("MIDI \xe2\x87\xa2"), dragging && dragLane == ln, K::mint, 6.5f);
    if (edNotes.empty()) { g.setFont (f (9.0f)); g.setColour (K::faint); g.drawText (U ("vuoto in questa sezione: doppio clic nella griglia per scrivere una nota, oppure \xe2\x9f\xb3 RIGENERA"), edGridR, juce::Justification::centred); }
    paintEditor (g);
}
// ---------------------------------------------------------------------------------------- sequencer della batteria (nel pannello)
void Editor::paintSeq (juce::Graphics& g, const BarEvents*, int)
{
    auto S = viewSnap(); auto ds = proc.drumSounds(); const int sec = selSec();
    const auto mp = getMouseXYRelative().toFloat() / scaler.s;
    for (int i = 0; i < 4; ++i) chip (g, seqPageR[i], U ("BATTUTE ") + juce::String (i * 2 + 1) + "-" + juce::String (i * 2 + 2), seqPage == i, K::amber, 6.0f);
    seqCopyR = { 640, 698, 110, 18 }; chip (g, seqCopyR, U ("COPIA SU TUTTE"), false, K::amber, 5.5f);
    if (proc.uiPlaying.load()) { const int pb = (int) std::floor (std::fmod (proc.uiPpq.load() / BPB, (double) BARS)) / 2; g.setColour (K::ink); g.fillEllipse (seqPageR[pb].getRight() - 7, seqPageR[pb].getY() + 3, 3, 3); }
    const float sw = seqGridR.getWidth() / 32.0f;
    const int curStep = (int) std::floor (std::fmod (proc.uiPpq.load(), (double) BARS * BPB) * 4);
    for (int r = 0; r < kDR; ++r)
    {
        const int l = rowLane (r); const bool laneOff = proc.sections[(size_t) sec].mute[(size_t) l], off = laneOff || S->rowMute[(size_t) r];
        const auto c = rowCol (r).withMultipliedAlpha (off ? 0.45f : 1.0f);
        const auto nr = seqNameR[r];
        g.setColour (c.withAlpha (r == padSel ? 0.22f : 0.08f)); g.fillRoundedRectangle (nr, 4);
        if (r == padSel) { g.setColour (c); g.drawRoundedRectangle (nr.reduced (0.5f), 4, 1.0f); }
        const auto& s = (*ds)[(size_t) r];
        g.setFont (cap (6.5f)); g.setColour (off ? K::faint : K::ink); g.drawText (rowName (r), nr.withTrimmedLeft (6).withHeight (12).translated (0, 1), juce::Justification::centredLeft);
        g.setFont (f (6.0f)); g.setColour (c);
        g.drawText (s.kind < 0 ? U ("come la corsia") : s.kind == 0 ? juce::String (synthName (rowSynthLane (r), s.synth)) : s.kind == 1 ? U ("cyber") : juce::File (s.path).getFileNameWithoutExtension(),
                    nr.withTrimmedLeft (6).withTrimmedTop (12), juce::Justification::centredLeft, true);
        arrow (g, seqPrevR (r), false, c, seqPrevR (r).contains (mp)); arrow (g, seqNextR (r), true, c, seqNextR (r).contains (mp));
        chip (g, seqRndR[r], "?", false, c, 6.5f, seqRndR[r].contains (mp));
        chip (g, seqMuteR[r], off ? "OFF" : "ON", ! off, K::mint, 5.5f);
        for (int i = 0; i < 32; ++i)
        {
            const int st = seqPage * 32 + i; const auto sr = seqStepR (r, i);
            const bool beat = (i / 4) % 2 == 0;
            g.setColour (K::hi.withAlpha (beat ? 0.06f : 0.035f)); g.fillRoundedRectangle (sr, 2.5f);
            const auto idx = stepNotes (*S, r, st);
            if (! idx.empty())
            {
                int vel = 0; for (int k : idx) vel = juce::jmax (vel, S->lane[(size_t) l][(size_t) k].vel);
                const float h = sr.getHeight() * (0.35f + 0.65f * vel / 127.0f);
                g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (sr, 2.5f);
                g.setColour (c.withAlpha (off ? 0.5f : 0.95f)); g.fillRoundedRectangle (sr.withTrimmedTop (sr.getHeight() - h), 2.5f);
                if (idx.size() > 1) for (int k = 0; k < (int) idx.size() && k < 4; ++k) { g.setColour (K::bg0); g.fillEllipse (sr.getX() + 2 + k * 4, sr.getY() + 2, 2.5f, 2.5f); }
            }
            if (proc.uiPlaying.load() && st == curStep) { g.setColour (K::ink.withAlpha (0.35f)); g.drawRoundedRectangle (sr.expanded (0.5f), 2.5f, 1.2f); }
        }
    }
    g.setColour (K::hi.withAlpha (0.18f)); g.fillRect (seqGridR.getX() + 16 * sw - 0.5f, seqGridR.getY(), 1.0f, seqGridR.getHeight());
    g.setFont (f (7.0f)); g.setColour (K::faint);
    g.drawText (U ("clic = passo  |  su/giu' = velocity  |  destro = roll  |  nome = scegli il pad (destro = suoni)  |  ? = suono a caso"), juce::Rectangle<float> (252, 720, 780, 14), juce::Justification::centredLeft);
}
void Editor::randomRow (int r)
{
    auto& P = proc; LaneSound s2 = (*P.drumSounds())[(size_t) r]; const int sl = rowSynthLane (r);
    const auto pool = P.rowPool (r); const int src = P.kitSource;
    if (src >= 1 && ! pool.empty() && (src >= 2 || P.rng.nextFloat() < 0.5f)) { for (int k = 0; k < 6; ++k) if (P.loadRowFile (r, pool[(size_t) P.rng.nextInt ((int) pool.size())])) break; }
    else if (cyTrack (sl) >= 0 && P.rng.nextFloat() < 0.5f)
    {
        s2.kind = 1; s2.desc = joc::randomDesc (cyTrack (sl), P.rng); s2.smp = joc::makeCyber (s2.desc);
        if (s2.smp) { const float pk = s2.smp->buf.getMagnitude (0, s2.smp->buf.getNumSamples()); if (pk > 1e-4f) s2.smp->buf.applyGain (0.5f / pk); }
        P.setDrumSound (r, s2);
    }
    else { s2.kind = 0; s2.synth = P.rng.nextInt (synthCount (sl)); s2.smp = nullptr; P.setDrumSound (r, s2); }
    const auto& s = (*P.drumSounds())[(size_t) r];
    info = juce::String (rowName (r)) + ": " + (s.kind == 0 ? juce::String (synthName (sl, s.synth)) : s.kind == 1 ? U ("cyber") : juce::File (s.path).getFileNameWithoutExtension());
}
void Editor::kitMenu()
{
    juce::PopupMenu m; m.addSectionHeader (U ("KIT CASUALE PESCA DA"));
    static const char* sn[] = { "synth e cyber", "misto", "solo i miei campioni", "dalla cartella del kit" };
    for (int s = 0; s < 4; ++s) m.addItem (10 + s, U (sn[s]), s < 3 || proc.kitFolder.isNotEmpty(), proc.kitSource == s);
    m.addItem (5, proc.kitFolder.isEmpty() ? U ("Scegli la cartella del kit...") : U ("Cartella del kit: ") + juce::File (proc.kitFolder).getFileName() + U ("  (cambia...)"));
    m.addSeparator(); m.addSectionHeader (U ("KIT SUBITO"));
    m.addItem (1, U ("Synth interni")); m.addItem (2, U ("Cyber (motore di Overclock)")); m.addItem (3, U ("Dalla tua libreria"));
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (K::mint), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        if (r >= 10) { sp->proc.kitSource = r - 10; return; }
        if (r == 5)
        {
            sp->chooser = std::make_unique<juce::FileChooser> (U ("Cartella del kit"), juce::File (sp->proc.kitFolder));
            sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [sp] (const juce::FileChooser& fc)
            { if (sp == nullptr || ! fc.getResult().isDirectory()) return; const int n = sp->proc.setKitFolder (fc.getResult()); sp->proc.kitSource = 3; sp->proc.drumKit (3); sp->info = U ("Kit dalla cartella: ") + juce::String (n) + U (" suoni divisi per tipo."); sp->repaint(); });
            return;
        }
        sp->proc.drumKit (r - 1); sp->repaint();
    });
}
bool Editor::seqMouseDown (const juce::MouseEvent& e, juce::Point<float> p)
{
    auto S = viewSnap(); const int sec = selSec();
    if (pKitR.contains (p)) { const int ks = proc.kitSource; proc.drumKit (ks == 0 ? proc.rng.nextInt (2) : ks == 1 ? proc.rng.nextInt (3) : ks); info = U ("Kit nuovo (le corsie bloccate restano)."); repaint(); return true; }
    if (pCharR.contains (p)) { kitMenu(); return true; }
    if (pPadR.contains (p)) { randomRow (padSel); repaint(); return true; }
    if (pRegenR.contains (p)) { regenCell (selInstr, selPart); repaint(); return true; }
    if (pVarR.contains (p)) { openVariants (-4); return true; }
    if (pDragR.contains (p)) return true;   // trascinamento
    for (int i = 0; i < 4; ++i) if (seqPageR[i].contains (p)) { seqPage = i; repaint(); return true; }
    if (seqCopyR.contains (p))
    {
        const int pg = seqPage; proc.remember();
        editLanes ({ KICK, SNARE, HATS, PERC }, [pg] (Snap& s)
        {
            for (int l = KICK; l <= PERC; ++l)
            {
                auto& v = s.lane[(size_t) l]; std::vector<Note> src; for (auto& n : v) if (n.t >= pg * 8.0f && n.t < pg * 8.0f + 8.0f) src.push_back (n);
                std::vector<Note> o; for (int q = 0; q < 4; ++q) for (auto n : src) { n.t += (q - pg) * 8.0f; o.push_back (n); }
                v = o;
            }
        });
        proc.remember(); info = U ("Battute ") + juce::String (pg * 2 + 1) + "-" + juce::String (pg * 2 + 2) + U (" copiate su tutto il pattern."); repaint(); return true;
    }
    if (pGrooveR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> fam; const auto& D = jpg::dstyles();
        m.addSectionHeader (U ("GROOVE DEL SEQUENCER DEL SAMPLER  (cambia batteria e 808)"));
        if (proc.drumPresetStyle >= 0) m.addItem (-1, U ("Adesso: ") + D[(size_t) proc.drumPresetStyle].name + "  " + proc.drumPresetName, false);
        for (int i = 0; i < (int) D.size(); ++i)
        {
            juce::PopupMenu st; const auto P = jps::presets (i);
            st.addItem ((i + 1) * 1000 + 999, U ("GENERA (casuale in questo stile)")); st.addItem ((i + 1) * 1000 + 998, U ("8 VARIANTI DA ASCOLTARE")); st.addSeparator();
            for (int k = 0; k < (int) P.size(); ++k) st.addItem ((i + 1) * 1000 + k, P[(size_t) k].name, true, proc.drumPresetStyle == i && proc.drumPresetName == P[(size_t) k].name);
            fam[famOf (D[(size_t) i])].addSubMenu (D[(size_t) i].name, st, true, nullptr, proc.drumPresetStyle == i);
        }
        for (auto& kv : fam) m.addSubMenu (famName (kv.first), kv.second);
        juce::Component::SafePointer<Editor> sp (this);
        m.showMenuAsync (menuOpts (K::amber), [sp] (int r)
        {
            if (sp == nullptr || r < 1000) return;
            const int st = r / 1000 - 1, k = r % 1000; const auto P = jps::presets (st);
            if (k == 998) { sp->tipsOpen = false; sp->proc.makeVariants (-4, 8, false, st); sp->proc.auditionVariant (0); sp->repaint(); return; }
            if (k == 999) sp->proc.loadDrumPreset (st, -1, (juce::uint32) sp->proc.rng.nextInt() | 1u, U ("generato"));
            else if (k < (int) P.size()) sp->proc.loadDrumPreset (st, P[(size_t) k].bank, P[(size_t) k].seed, P[(size_t) k].name);
            sp->info = U ("Batteria: ") + jpg::dstyles()[(size_t) st].name + "  " + sp->proc.drumPresetName + U (". L'808 segue la nuova cassa.");
            sp->repaint();
        });
        return true;
    }
    if (pVariaR.contains (p))
    {
        juce::PopupMenu m; m.addSectionHeader (U ("VARIA  (riparte sempre dalla batteria di base)"));
        static const char* wn[] = { "Fine frase (4a e 8a battuta)", "Seconda meta' (battute 5-8)", "Ovunque" };
        for (int w = 0; w < 3; ++w) { juce::PopupMenu sm; for (int a = 0; a < 4; ++a) sm.addItem (w * 10 + a + 1, juce::String ((a + 1) * 25) + "%"); m.addSubMenu (U (wn[w]), sm); }
        if (proc.varHas) { m.addSeparator(); m.addItem (99, U ("Torna alla batteria di base")); }
        juce::Component::SafePointer<Editor> sp (this);
        m.showMenuAsync (menuOpts (K::amber), [sp] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            if (r == 99)
            {
                auto base = sp->proc.varBase; sp->proc.remember();
                sp->proc.edit ([&base] (Snap& s) { for (int l = KICK; l <= PERC; ++l) s.lane[(size_t) l] = base[(size_t) l]; s.lane[BASS] = base[4]; });
                sp->proc.varHas = false; sp->proc.remember(); sp->info = U ("Batteria di base."); sp->repaint(); return;
            }
            const int w = (r - 1) / 10, a = (r - 1) % 10;
            sp->info = sp->proc.varyDrums ((a + 1) * 0.25f, w); sp->repaint();
        });
        return true;
    }
    for (int r = 0; r < kDR; ++r)
    {
        if (seqPrevR (r).contains (p) || seqNextR (r).contains (p))
        {
            proc.stepRowSound (r, seqNextR (r).contains (p) ? 1 : -1); padSel = r;
            const auto& s = (*proc.drumSounds())[(size_t) r];
            info = juce::String (rowName (r)) + ": " + (s.kind == 0 ? juce::String (synthName (rowSynthLane (r), s.synth)) : s.kind == 1 ? U ("cyber") : juce::File (s.path).getFileNameWithoutExtension());
            repaint(); return true;
        }
        if (seqRndR[r].contains (p)) { padSel = r; randomRow (r); repaint(); return true; }
        if (seqNameR[r].contains (p)) { padSel = r; if (e.mods.isPopupMenu() || e.getNumberOfClicks() > 1) rowSoundMenu (r); repaint(); return true; }
        if (seqMuteR[r].contains (p))
        {
            const int l = rowLane (r);
            if (proc.sections[(size_t) sec].mute[(size_t) l]) { const auto sg = proc.song(); for (int q = 0; q < (int) sg->size(); ++q) if ((*sg)[(size_t) q].sec == sec) { auto& m = proc.sections[(size_t) sec].mute; m[(size_t) l] = false; } proc.edit ([] (Snap&) {}); }
            else { proc.remember(); proc.edit ([r] (Snap& s) { s.rowMute[(size_t) r] = ! s.rowMute[(size_t) r]; }); proc.remember(); }
            repaint(); return true;
        }
    }
    if (! seqGridR.contains (p)) return false;
    const int r = juce::jlimit (0, kDR - 1, (int) ((p.y - seqGridR.getY()) / seqPitch));
    const int i = juce::jlimit (0, 31, (int) ((p.x - seqGridR.getX()) / (seqGridR.getWidth() / 32.0f)));
    const int st = seqPage * 32 + i; padSel = r;
    if (e.mods.isPopupMenu()) { stepMenu (r, st); return true; }
    const auto idx = stepNotes (*S, r, st);
    proc.remember(); seqChanged = false; seqRow = r; seqStepI = i; seqLast = i; seqDown = p;
    if (idx.empty()) { setStep (r, st, true, e.mods.isShiftDown() ? 55 : e.mods.isAltDown() ? 125 : 100); seqMode = 1; }
    else { int vel = 0; for (int k : idx) vel = juce::jmax (vel, S->lane[(size_t) rowLane (r)][(size_t) k].vel); seqStartVel = vel; seqMode = 2; }
    repaint(); return true;
}
// ---------------------------------------------------------------------------------------- mouse
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; dragging = false; downIns = downPart = downRow = -1; auto S = proc.snap();
    if (! prevR.contains (p) && ! nextR.contains (p)) { pendingU.reset(); markUndo(); }
    if (themeR.contains (p)) { skin::cycle(); bg = {}; std::function<void (juce::Component*)> all = [&all] (juce::Component* c) { c->repaint(); for (auto* q : c->getChildren()) all (q); }; all (this); return; }
    if (proc.vars.open) { const auto q = p - dlgOff; if (edR.contains (q)) varMouseDown (e, q); return; }
    if (tipsOpen) { const auto q = p - dlgOff; if (edR.contains (q)) tipsMouseDown (q); else { tipsOpen = false; repaint(); } return; }
    if (overlay != OV_NONE)
    {
        if (ovCloseR.contains (p) || ! ovR.contains (p)) { closeOverlay(); return; }
        if (overlay == OV_START) startMouseDown (p); else if (overlay == OV_FILE) fileMouseDown (p); else if (overlay == OV_ADD) addMouseDown (p); else soundMouseDown (p);
        repaint(); return;
    }
    juce::Component::SafePointer<Editor> sp0 (this);
    // ---------------- barra
    if (playR.contains (p)) { proc.setV ("play", proc.v ("play") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (loopR.contains (p))
    {
        const bool toLoop = proc.v ("song") > 0.5f; proc.setV ("song", toLoop ? 0.0f : 1.0f);
        if (toLoop) proc.selectSection (selSec());
        info = toLoop ? U ("LOOP: suona solo la sezione scelta (clic su una colonna per cambiarla).") : U ("BRANO: suona tutte le sezioni in fila.");
        repaint(); return;
    }
    if (presetR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub; const auto& P = fluxPresets();
        for (int i = 0; i < (int) P.size(); ++i) sub[famOfGroove (jpg::styleIndex (P[(size_t) i].groove))].addItem (1 + i, P[(size_t) i].name, true, proc.curPreset == i);
        m.addSectionHeader (U ("IDEE PRONTE  (groove, giro, macro e forma del brano)"));
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; sp0->proc.loadPreset (r - 1); sp0->repaint(); });
        return;
    }
    if (grooveR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub; const auto& D = jpg::dstyles();
        for (int i = 0; i < (int) D.size(); ++i) sub[famOf (D[(size_t) i])].addItem (1 + i, juce::String (D[(size_t) i].name), true, proc.groove == i);
        m.addSectionHeader (U ("GROOVE  (per famiglia: ognuna ha il suo arrangiamento)"));
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        m.addSeparator(); m.addItem (998, proc.lockGroove ? U ("Sblocca (CASUALE lo puo' cambiare)") : U ("Blocca (CASUALE non lo cambia)"), true, proc.lockGroove);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; if (r == 998) { sp0->proc.lockGroove = ! sp0->proc.lockGroove; return; } auto S2 = sp0->proc.snap(); sp0->proc.loadGroove (r - 1, -1, S2->key, S2->minor, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (giroR.contains (p))
    {
        if (proc.scaleMode > 0)
        {   // modo attivo: i giri del modo
            juce::PopupMenu mm; const auto& MG = modalGiri (proc.scaleMode); auto S2 = proc.snap();
            mm.addSectionHeader (U ("GIRI DEL MODO ") + juce::String (modeName (proc.scaleMode)).toUpperCase());
            mm.addItem (999, U ("AUTO"), true, proc.giro < 0);
            for (int i = 0; i < (int) MG.size(); ++i) { juce::StringArray cs; for (auto& c2 : MG[(size_t) i]) cs.add (chordName (S2->key, c2)); mm.addItem (1 + i, cs.joinIntoString (" - "), true, proc.giro == i); }
            mm.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; auto S3 = sp0->proc.snap(); sp0->proc.loadGroove (sp0->proc.groove, r == 999 ? -1 : r - 1, S3->key, S3->minor, sp0->proc.half); sp0->repaint(); });
            return;
        }
        juce::PopupMenu m, adatti; std::map<juce::String, juce::PopupMenu> sub; std::vector<juce::String> order;
        const auto& B = jpg::progBank(); const auto& D = jpg::dstyles();
        m.addItem (999, U ("AUTO (adatto al groove)"), true, proc.giro < 0);
        for (int i = 0; i < (int) B.size(); ++i)
        {
            const auto lab = juce::String (B[(size_t) i].name) + (B[(size_t) i].minor ? "  (min)" : "  (magg)");
            if (proc.groove >= 0 && proc.groove < (int) D.size() && giroFits (B[(size_t) i], D[(size_t) proc.groove])) adatti.addItem (1 + i, lab, true, proc.giro == i);
            const juce::String gn (B[(size_t) i].genre); if (! sub.count (gn)) order.push_back (gn); sub[gn].addItem (1 + i, lab, true, proc.giro == i);
        }
        m.addSubMenu (U ("Adatti a questo groove"), adatti); m.addSeparator(); m.addSectionHeader ("Tutti i giri");
        for (auto& gn : order) m.addSubMenu (gn, sub[gn]);
        m.addSeparator(); m.addItem (998, proc.lockGiro ? U ("Sblocca (CASUALE lo puo' cambiare)") : U ("Blocca (CASUALE non lo cambia)"), true, proc.lockGiro);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; if (r == 998) { sp0->proc.lockGiro = ! sp0->proc.lockGiro; return; } auto S2 = sp0->proc.snap(); const int gi = r == 999 ? -1 : r - 1;
            sp0->proc.scaleMode = 0; const bool mn = gi >= 0 ? jpg::progBank()[(size_t) gi].minor : S2->minor; sp0->proc.loadGroove (sp0->proc.groove, gi, S2->key, mn, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (keyR.contains (p))
    {
        juce::PopupMenu m, mn, mj; for (int k = 0; k < 12; ++k) { mn.addItem (1 + k, juce::String (keyNames[k]) + " minore", true, S->minor && S->key == k); mj.addItem (101 + k, juce::String (keyNames[k]) + " maggiore", true, ! S->minor && S->key == k); }
        m.addSectionHeader (U ("TONALITA' (stesso groove, parti nella nuova scala)")); m.addSubMenu ("Minore", mn); m.addSubMenu ("Maggiore", mj);
        m.addSeparator(); m.addSectionHeader (U ("SCALA / MODO (il giro e le melodie restano nel modo)"));
        for (int md = 0; md < kModes; ++md) m.addItem (2000 + md, md == 0 ? U ("Naturale (minore o maggiore)") : juce::String (modeName (md)).toUpperCase() + (md == MO_DORICA ? U ("  (minore con la 6a maggiore)") : md == MO_FRIGIA ? U ("  (minore con la 2a bassa)") : md == MO_LIDIA ? U ("  (maggiore con la 4a alta)") : md == MO_MISOLIDIA ? U ("  (maggiore con la 7a bassa)") : U ("  (minore con la 7a alta)")), true, proc.scaleMode == md);
        m.addSeparator(); m.addItem (998, proc.lockKey ? U ("Sblocca (CASUALE la puo' cambiare)") : U ("Blocca (CASUALE non la cambia)"), true, proc.lockKey);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; if (r == 998) { sp0->proc.lockKey = ! sp0->proc.lockKey; return; }
            if (r >= 2000) { auto S2 = sp0->proc.snap(); const int md = r - 2000; sp0->proc.scaleMode = md; sp0->proc.loadGroove (sp0->proc.groove, -1, S2->key, modeMinor (md, S2->minor), sp0->proc.half);
                sp0->info = md == 0 ? U ("Scala naturale.") : U ("Modo ") + modeName (md) + U (": giro e melodie nel modo. GIRO sceglie fra i giri tipici del modo."); sp0->repaint(); return; } sp0->proc.loadGroove (sp0->proc.groove, sp0->proc.giro, (r - 1) % 100, r < 100, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (halfR.contains (p)) { proc.loadGroove (proc.groove, proc.giro, S->key, S->minor, ! proc.half); repaint(); return; }
    if (casR.contains (p)) { proc.casuale (e.mods.isShiftDown()); flash = 8; repaint(); return; }
    if (ideaR.contains (p)) { proc.newIdea(); flashIdea = 8; repaint(); return; }
    if (prevR.contains (p)) { doUndo (false); return; }
    if (nextR.contains (p)) { doUndo (true); return; }
    if (fmtR.contains (p)) { proc.fmtWav = p.x > fmtR.getCentreX(); info = proc.fmtWav ? U ("Trascinando esce un WAV (48 kHz, 24 bit) con i suoni di Flux.") : U ("Trascinando esce un MIDI."); repaint(); return; }
    if (dragAllR.contains (p) || exportR.contains (p)) { info = U ("Trascina nella DAW: 8\xe2\x87\xa2 = le 8 battute che suonano, BRANO\xe2\x87\xa2 = tutto il brano."); repaint(); return; }
    // ---------------- fallo vivere, piede
    if (varR.contains (p)) { proc.variate(); flash = 8; repaint(); return; }
    if (abR.contains (p)) { proc.abOriginal = ! proc.abOriginal.load(); repaint(); return; }
    if (humR.contains (p)) { humStart = proc.v ("human"); if (e.getNumberOfClicks() > 1) proc.setV ("human", 0.5f); return; }
    for (int i = 0; i < 4; ++i) if (secSlR[i].contains (p))
    {
        auto& m = proc.sections[(size_t) selSec()].m; float* v[4] = { &m.density, &m.energy, &m.movement, &m.space };
        if (e.getNumberOfClicks() > 1) { const auto d = secMacros (selSec()); const float dv[4] = { d.density, d.energy, d.movement, d.space }; *v[i] = dv[i]; repaint(); return; }
        secSlDrag = i; secSlStart = *v[i]; return;
    }
    if (tipsR.contains (p)) { tipsOpen = true; tipList = proc.tips(); repaint(); return; }
    if (capR.contains (p))
    {
        const int cs = proc.capState.load();
        if (cs == 0) { proc.capState = 1; info = U ("Metti la clip MIDI sulla traccia di Flux (o MIDI To = Flux) e premi play: Flux ascolta 8 battute e poi la analizza."); }
        else if (cs == 1) { proc.capState = 0; info = {}; }
        else proc.capState = 3;
        repaint(); return;
    }
    if (formR.contains (p)) { moreMenu(); return; }
    // ---------------- griglia
    if (gridMouseDown (e, p)) return;
    // ---------------- pannello in basso
    if (rowsShown.empty()) return;
    if (laneOfInstr (selInstr) < 0) { seqMouseDown (e, p); return; }
    const int ln = laneOfInstr (selInstr);
    if (pPrevR.contains (p) || pNextR.contains (p)) { proc.stepSound (ln, pNextR.contains (p) ? 1 : -1); info = juce::String (laneName (ln)) + ": " + soundLabel (ln, (*proc.sounds())[(size_t) ln]); repaint(); return; }
    if (pKitR.contains (p)) { openSound (ln); return; }
    if (pRegenR.contains (p)) { regenCell (selInstr, selPart); edRange(); repaint(); return; }
    if (pVarR.contains (p)) { openVariants (ln); return; }
    if (pDragR.contains (p)) return;
    if (panelR.contains (p)) edMouseDown (e, p);
}
bool Editor::gridMouseDown (const juce::MouseEvent& e, juce::Point<float> p)
{
    const auto sg = proc.song();
    if (startR.contains (p)) { overlay = OV_START; repaint(); return true; }
    if (projR.contains (p)) { projectMenu(); return true; }
    if (addSecR.contains (p)) { auto s = *sg; if (s.size() < 24) s.push_back ({ S_STROFA, 8 }); proc.setSong (s); proc.songForm = -1; selPart = (int) s.size() - 1; repaint(); return true; }
    for (int c = 0; c < (int) colR.size() && c < (int) sg->size(); ++c) if (colR[(size_t) c].contains (p))
    {
        if (c == selPart || e.mods.isPopupMenu()) { partMenu (c); return true; }
        selectCell (selInstr, c); info = juce::String (secName ((*sg)[(size_t) c].sec)) + U (": scelta. Clic di nuovo sul nome per tipo, lunghezza, sposta, togli."); return true;
    }
    if (rowAddR.contains (p)) { openAdd(); return true; }
    for (int i = 0; i < (int) rowsShown.size(); ++i)
    {
        const int ins = rowsShown[(size_t) i]; const int ln = laneOfInstr (ins);
        if (rowSndPrevR[(size_t) i].contains (p) || rowSndNextR[(size_t) i].contains (p))
        {
            const int d = rowSndNextR[(size_t) i].contains (p) ? 1 : -1;
            if (ln < 0) { const int ks = proc.kitSource; proc.drumKit (ks == 0 ? proc.rng.nextInt (2) : ks == 1 ? proc.rng.nextInt (3) : ks); info = U ("Batteria: kit nuovo."); }
            else { proc.stepSound (ln, d); info = juce::String (laneName (ln)) + ": " + soundLabel (ln, (*proc.sounds())[(size_t) ln]); }
            repaint(); return true;
        }
        if (rowRegenR[(size_t) i].contains (p))
        {   // rigenera lo strumento ovunque: nuovo pattern principale, via le parti proprie delle sezioni
            for (int s = 0; s < NSEC; ++s) for (int l : lanesOf (ins)) proc.secHas[(size_t) s][(size_t) l] = false;
            regenCell (ins, -1); proc.rebuildSecSnaps(); info = instrName (ins) + U (": rigenerato in tutte le sezioni."); repaint(); return true;
        }
        if (rowMuteR[(size_t) i].contains (p))
        {
            bool any = false; for (int q = 0; q < (int) sg->size(); ++q) any |= cellOn (ins, q);
            for (int q = 0; q < (int) sg->size(); ++q) setCell (ins, q, ! any);
            info = instrName (ins) + (any ? U (": spento in tutto il brano.") : U (": acceso in tutto il brano.")); repaint(); return true;
        }
        if (rowDragR[(size_t) i].contains (p)) { downRow = i; return true; }
        if (rowSoloR[(size_t) i].contains (p))
        {
            juce::uint32 m = 0; for (int l : lanesOf (ins)) m |= 1u << l;
            const bool on = soloOn (ins); juce::uint32 cur = proc.soloMask.load();
            if (e.mods.isCommandDown() || e.mods.isShiftDown()) cur = on ? (cur & ~m) : (cur | m); else cur = on ? 0u : m;
            proc.soloMask = cur; info = cur == 0 ? U ("Solo spento.") : instrName (ins) + U (" in solo (shift = aggiungi altri al solo)."); repaint(); return true;
        }
        if (rowHeadR[(size_t) i].contains (p))
        {
            if (e.mods.isPopupMenu()) { rowMenu (ins); return true; }
            if (ln >= 0) { selectCell (ins, selPart); openSound (ln); } else selectCell (ins, selPart);
            return true;
        }
        for (int c = 0; c < (int) cellR[(size_t) i].size() && c < (int) sg->size(); ++c) if (cellR[(size_t) i][(size_t) c].contains (p))
        {
            const auto r = cellR[(size_t) i][(size_t) c]; const int st = cellState (ins, c);
            if (st != 0 && r.getWidth() > 44 && cellMuteR (r).contains (p))
            {
                setCell (ins, c, st == 2); info = instrName (ins) + (st == 2 ? U (": suona di nuovo in ") : U (": muto in ")) + secName ((*sg)[(size_t) c].sec) + U (" (le note restano)."); repaint(); return true;
            }
            if (st != 0 && r.getWidth() > 44 && cellDelR (r).contains (p)) { clearCell (ins, c); selectCell (ins, c); return true; }
            if (e.mods.isPopupMenu()) { selectCell (ins, c); cellMenu (ins, c); return true; }
            if (st == 0) { setCell (ins, c, true); info = instrName (ins) + U (" aggiunto in ") + secName ((*sg)[(size_t) c].sec) + U (" (vale per tutte le ") + secName ((*sg)[(size_t) c].sec) + U (" del brano)."); }
            selectCell (ins, c); downIns = ins; downPart = c;
            return true;
        }
    }
    return false;
}
void Editor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; if (overlay != OV_NONE || proc.vars.open || tipsOpen) return;
    const auto sg = proc.song();
    for (int i = 0; i < (int) rowsShown.size(); ++i)
        for (int c = 0; c < (int) cellR[(size_t) i].size() && c < (int) sg->size(); ++c) if (cellR[(size_t) i][(size_t) c].contains (p))
        { regenCell (rowsShown[(size_t) i], c); selectCell (rowsShown[(size_t) i], c); edRange(); repaint(); return; }
}
void Editor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = e.getMouseDownPosition().toFloat() / scaler.s;
    if (seqMode > 0) { seqMouseDrag (e.position / scaler.s); return; }
    if (proc.vars.open && varDragRow >= 0 && ! dragging && e.getDistanceFromDragStart() > 6)
    {   // trascina una variante nella DAW
        proc.auditionVariant (varDragRow); const int vl = proc.vars.lane;
        auto f = proc.fmtWav ? proc.exportWav (BARS, vl) : proc.exportMidi (BARS, vl); if (! f.existsAsFile()) return;
        dragging = true; juce::Component::SafePointer<Editor> sp (this);
        performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) { sp->dragging = false; sp->varDragRow = -1; sp->repaint(); } });
        return;
    }
    if (overlay != OV_NONE || proc.vars.open || tipsOpen) return;
    if (editLane >= 0 && edMode != 0) { edMouseDrag (e, e.position / scaler.s); return; }
    if (humR.contains (p)) { proc.setV ("human", juce::jlimit (0.0f, 1.0f, humStart + e.getDistanceFromDragStartX() / scaler.s / humR.getWidth())); repaint(); return; }
    if (secSlDrag >= 0)
    {
        auto& m = proc.sections[(size_t) selSec()].m; float* v[4] = { &m.density, &m.energy, &m.movement, &m.space };
        *v[secSlDrag] = juce::jlimit (0.0f, 1.0f, secSlStart + e.getDistanceFromDragStartX() / scaler.s / 120.0f); repaint(); return;
    }
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    int lane = -2; bool whole = false;
    if (dragAllR.contains (p)) lane = -1;
    else if (exportR.contains (p)) { lane = -1; whole = true; }
    else if (pDragR.contains (p) && ! rowsShown.empty()) lane = laneOfInstr (selInstr) < 0 ? -4 : laneOfInstr (selInstr);
    else if (downRow >= 0 && downRow < (int) rowsShown.size()) lane = laneOfInstr (rowsShown[(size_t) downRow]) < 0 ? -4 : laneOfInstr (rowsShown[(size_t) downRow]);
    else if (downIns >= 0) lane = laneOfInstr (downIns) < 0 ? -4 : laneOfInstr (downIns);
    if (lane == -2) return;
    auto f = proc.fmtWav ? proc.exportWav (BARS, lane, whole) : proc.exportMidi (BARS, lane, whole); if (! f.existsAsFile()) return;
    dragging = true; dragLane = whole ? -3 : lane; repaint();
    juce::Component::SafePointer<Editor> sp (this);
    performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) { sp->dragging = false; sp->dragLane = -2; sp->repaint(); } });
}
void Editor::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s;
    if (seqMode > 0) { seqMouseUp(); return; }
    if (editLane >= 0 && edMode != 0) { edMouseUp (p); return; }
    downIns = downPart = downRow = -1; secSlDrag = -1;
}
// ---------------------------------------------------------------------------------------- menu
void Editor::rowMenu (int ins)
{
    const int ln = laneOfInstr (ins);
    if (ln >= 0) { soundMenu (ln); return; }
    juce::PopupMenu m; bool lk = true, vr = true; auto S = proc.snap(); for (int l = KICK; l <= PERC; ++l) { lk &= proc.lockLane[(size_t) l]; vr &= S->var[(size_t) l]; }
    m.addSectionHeader (U ("BATTERIA"));
    m.addItem (1, U ("Rigenera in tutte le sezioni")); m.addItem (2, U ("Varianti da ascoltare...")); m.addItem (3, U ("Kit casuale"));
    m.addItem (4, lk ? U ("Sblocca (CASUALE e NUOVA IDEA la possono cambiare)") : U ("Blocca (CASUALE e NUOVA IDEA non la toccano)"), true, lk);
    m.addItem (5, U ("Variazioni da una battuta all'altra (V)"), true, vr);
    m.addItem (6, proc.v ("drum1") > 0.5f ? U ("Tutta sul canale MIDI 1") : U ("Ogni corsia sul suo canale MIDI"), true, proc.v ("drum1") > 0.5f);
    m.addSeparator(); m.addItem (9, U ("Togli la batteria dal beat"));
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (groupCol (G_DRUM)), [sp, ins, lk, vr] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc;
        if (r == 1) { for (int s = 0; s < NSEC; ++s) for (int l = KICK; l <= PERC; ++l) P.secHas[(size_t) s][(size_t) l] = false; sp->regenCell (ins, -1); P.rebuildSecSnaps(); }
        else if (r == 2) { sp->openVariants (-4); return; }
        else if (r == 3) P.drumKit (P.kitSource == 1 ? P.rng.nextInt (3) : P.kitSource);
        else if (r == 4) for (int l = KICK; l <= PERC; ++l) P.lockLane[(size_t) l] = ! lk;
        else if (r == 5) P.edit ([vr] (Snap& s) { for (int l = KICK; l <= PERC; ++l) s.var[(size_t) l] = ! vr; });
        else if (r == 6) P.setV ("drum1", P.v ("drum1") > 0.5f ? 0.0f : 1.0f);
        else if (r == 9) sp->removeInstr (ins);
        sp->repaint();
    });
}
void Editor::cellMenu (int ins, int part)
{
    const auto sg = proc.song(); if (part < 0 || part >= (int) sg->size()) return;
    const int sec = (*sg)[(size_t) part].sec; const bool on = cellOn (ins, part);
    bool own = false; for (int l : lanesOf (ins)) own |= proc.secDiff && proc.secHas[(size_t) sec][(size_t) l];
    juce::PopupMenu m; m.addSectionHeader (instrName (ins) + U ("  in  ") + secName (sec));
    m.addItem (1, on ? U ("Spegni in questa sezione") : U ("Accendi in questa sezione"));
    m.addItem (2, sec == proc.mainSec ? U ("Rigenera (pattern principale)") : U ("Rigenera solo qui (parte propria)"));
    if (own) m.addItem (3, U ("Torna come l'hook (togli la parte propria)"));
    m.addItem (4, U ("Varianti da ascoltare..."));
    m.addSeparator(); m.addItem (5, U ("Accendi in tutto il brano")); m.addItem (6, U ("Solo in questa sezione"));
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (instrCol (ins)), [sp, ins, part, sec, on] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; const auto s2 = P.song();
        if (r == 1) sp->setCell (ins, part, ! on);
        else if (r == 2) sp->regenCell (ins, part);
        else if (r == 3) { for (int l : sp->lanesOf (ins)) P.secHas[(size_t) sec][(size_t) l] = false; P.rebuildSecSnaps(); }
        else if (r == 4) { const int l = sp->laneOfInstr (ins); sp->openVariants (l < 0 ? -4 : l); return; }
        else if (r == 5) for (int q = 0; q < (int) s2->size(); ++q) sp->setCell (ins, q, true);
        else if (r == 6) for (int q = 0; q < (int) s2->size(); ++q) sp->setCell (ins, q, (*s2)[(size_t) q].sec == sec);
        sp->edRange(); sp->repaint();
    });
}
void Editor::partMenu (int i)
{
    auto sg = proc.song(); if (i < 0 || i >= (int) sg->size()) return;
    const auto P = (*sg)[(size_t) i];
    juce::PopupMenu m, ty, ln;
    for (int k = 0; k < NSEC; ++k) ty.addItem (1 + secAt (k), secName (secAt (k)), true, P.sec == secAt (k));
    for (int b : { 2, 4, 8, 12, 16 }) ln.addItem (100 + b, juce::String (b) + " battute", true, P.bars == b);
    m.addSectionHeader (juce::String (secName (P.sec)) + "  -  " + juce::String (P.bars) + " battute");
    m.addSubMenu ("Tipo", ty); m.addSubMenu ("Lunghezza", ln);
    m.addItem (201, U ("Duplica")); m.addItem (202, U ("Sposta a sinistra"), i > 0); m.addItem (203, U ("Sposta a destra"), i + 1 < (int) sg->size());
    m.addItem (204, U ("Togli"), sg->size() > 1);
    m.addSeparator();
    { bool own = false; for (bool b : proc.secHas[(size_t) P.sec]) own |= b;
      m.addItem (206, own ? U ("Rifai le parti proprie di questa sezione") : U ("Dai a questa sezione parti proprie"));
      m.addItem (207, U ("Usa il pattern principale (nessuna parte propria)"), own); }
    { juce::PopupMenu fm; const auto& F = songForms();
      for (int k = 0; k < (int) F.size(); ++k) { juce::StringArray d; for (auto& q : F[(size_t) k].parts) d.add (secShort (q.sec)); fm.addItem (300 + k, juce::String (F[(size_t) k].name) + "   " + d.joinIntoString (" "), true, proc.songForm == k); }
      m.addSubMenu (U ("Forma di tutto il brano"), fm); }
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts(), [sp, i] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto s = *sp->proc.song(); if (i >= (int) s.size()) return;
        if (r >= 300) { sp->proc.songForm = r - 300; sp->proc.setSong (songForms()[(size_t) (r - 300)].parts); sp->repaint(); return; }
        if (r <= NSEC) s[(size_t) i].sec = r - 1;
        else if (r >= 100 && r < 200) s[(size_t) i].bars = r - 100;
        else if (r == 201) s.insert (s.begin() + i + 1, s[(size_t) i]);
        else if (r == 202) { std::swap (s[(size_t) i], s[(size_t) i - 1]); sp->selPart = i - 1; }
        else if (r == 203) { std::swap (s[(size_t) i], s[(size_t) i + 1]); sp->selPart = i + 1; }
        else if (r == 204) s.erase (s.begin() + i);
        else if (r == 206) { auto& Q = sp->proc; const int sc = s[(size_t) i].sec; Q.secDiff = true; Q.rebuildSection (sc);
            bool own = false; for (bool b : Q.secHas[(size_t) sc]) own |= b;
            if (! own) { Q.secHas[(size_t) sc][MEL] = true; Q.secOv[(size_t) sc][MEL] = makeFromGroove (Q.groove, Q.giro, Q.snap()->key, Q.snap()->minor, Q.half, (juce::uint32) Q.rng.nextInt() | 1u, Q.fx(), Q.withMode ({ -1, sc })).lane[MEL]; }
            Q.rebuildSecSnaps(); sp->info = juce::String (secName (sc)) + U (": parti nuove."); sp->repaint(); return; }
        else if (r == 207) { sp->proc.clearSection (s[(size_t) i].sec); sp->repaint(); return; }
        sp->proc.setSong (s); sp->proc.songForm = -1; sp->repaint();
    });
}
void Editor::moreMenu()
{
    juce::PopupMenu m; auto S = proc.snap();
    { juce::PopupMenu fm; const auto& F = songForms();
      for (int k = 0; k < (int) F.size(); ++k) { juce::StringArray d; for (auto& q : F[(size_t) k].parts) d.add (secShort (q.sec)); fm.addItem (300 + k, juce::String (F[(size_t) k].name) + "   " + d.joinIntoString (" "), true, proc.songForm == k); }
      m.addSubMenu (U ("Forma del brano"), fm); }
    m.addItem (1, U ("Sezioni diverse (strofa, pre, bridge con parti loro)"), true, proc.secDiff);
    { juce::PopupMenu mr, ms; for (int k = 0; k < 8; ++k) { mr.addItem (20 + k, U ("Memoria ") + juce::String (k + 1), proc.mem[(size_t) k].used); ms.addItem (30 + k, U ("Memoria ") + juce::String (k + 1) + (proc.mem[(size_t) k].used ? U ("  (sovrascrivi)") : juce::String())); }
      m.addSubMenu (U ("Richiama dalla memoria"), mr); m.addSubMenu (U ("Salva in memoria"), ms); }
    {   // relazioni fra corsie
        juce::PopupMenu rm;
        for (size_t i = 0; i < S->rules.size() && i < 7; ++i)
        {
            const auto& rr = S->rules[i]; juce::PopupMenu one, from, to, ty; const int b = 1000 + (int) i * 100;
            one.addItem (b + 1, U ("Attiva"), true, rr.on);
            for (int l = 0; l < NL; ++l) { from.addItem (b + 10 + l, laneName (l), true, rr.from == l); to.addItem (b + 30 + l, laneName (l), true, rr.to == l); }
            for (int t = 0; t < kRuleTypes; ++t) ty.addItem (b + 60 + t, juce::String (ruleName (t)) + "  -  " + U (ruleDesc (t)), true, rr.type == t);
            one.addSubMenu (U ("Da"), from); one.addSubMenu ("A", to); one.addSubMenu ("Tipo", ty); one.addItem (b + 2, "Togli");
            rm.addSubMenu (juce::String (laneName (rr.from)) + " > " + laneName (rr.to) + "  " + ruleName (rr.type) + (rr.on ? "" : "  (spenta)"), one);
        }
        rm.addSeparator(); rm.addItem (40, U ("+ Aggiungi una regola"), S->rules.size() < 7);
        m.addSubMenu (U ("Relazioni fra corsie"), rm);
    }
    m.addSeparator();
    m.addItem (2, U ("Suono interno acceso"), true, proc.v ("sound") > 0.5f);
    { juce::PopupMenu vm, fx; for (int k = 0; k < 7; ++k) { const int db = -24 + k * 5; vm.addItem (50 + k, juce::String (db) + " dB", true, std::abs (proc.v ("vol") - db) < 2.5f); }
      for (int k = 0; k < 5; ++k) fx.addItem (60 + k, juce::String (k * 25) + "%", true, std::abs (proc.v ("fx") - k * 0.25f) < 0.12f);
      m.addSubMenu (U ("Volume (") + juce::String (proc.v ("vol"), 1) + " dB)", vm); m.addSubMenu (U ("Effetti"), fx); }
    m.addItem (3, U ("Segui la tastiera (trasporta con le note che suoni)"), true, proc.v ("follow") > 0.5f);
    m.addItem (4, U ("Batteria tutta sul canale MIDI 1"), true, proc.v ("drum1") > 0.5f);
    if (proc.fixedOn) m.addItem (5, U ("Non costruire piu' su: ") + proc.fixedName);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts(), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc;
        if (r >= 1000)
        {
            const size_t i = (size_t) (r - 1000) / 100; const int k = (r - 1000) % 100;
            P.edit ([i, k] (Snap& s) { if (i >= s.rules.size()) return; auto& rr = s.rules[i];
                if (k == 1) rr.on = ! rr.on; else if (k == 2) s.rules.erase (s.rules.begin() + (long) i);
                else if (k >= 10 && k < 10 + NL) rr.from = k - 10; else if (k >= 30 && k < 30 + NL) rr.to = k - 30; else if (k >= 60) rr.type = k - 60; });
        }
        else if (r >= 300) { P.songForm = r - 300; P.setSong (songForms()[(size_t) (r - 300)].parts); }
        else if (r == 1) { P.secDiff = ! P.secDiff; if (P.secDiff) P.buildSectionPatterns(); }
        else if (r >= 20 && r < 28) P.recallMem (r - 20);
        else if (r >= 30 && r < 38) P.storeMem (r - 30);
        else if (r == 40) P.edit ([] (Snap& s) { if (s.rules.size() < 7) s.rules.push_back ({ MEL, ARP, DIRADA, true }); });
        else if (r == 2) P.setV ("sound", P.v ("sound") > 0.5f ? 0.0f : 1.0f);
        else if (r >= 50 && r < 57) P.setV ("vol", (float) (-24 + (r - 50) * 5));
        else if (r >= 60 && r < 65) P.setV ("fx", (r - 60) * 0.25f);
        else if (r == 3) P.setV ("follow", P.v ("follow") > 0.5f ? 0.0f : 1.0f);
        else if (r == 4) P.setV ("drum1", P.v ("drum1") > 0.5f ? 0.0f : 1.0f);
        else if (r == 5) { P.clearFixed(); sp->info = U ("Flux non costruisce piu' sul tuo file (le parti restano finche' non generi di nuovo)."); }
        sp->repaint();
    });
}

void Editor::soundMenu (int lane)
{
    auto snd = proc.sounds(); const auto& ls = (*snd)[(size_t) lane];
    juce::PopupMenu m, lv;
    m.addSectionHeader (juce::String (laneName (lane)) + U (": suono  (") + soundLabel (lane, ls) + ")");
    for (int v = 0; v < synthCount (lane); ++v) m.addItem (1 + v, U ("Synth: ") + synthName (lane, v), true, ls.kind == 0 && ls.synth == v);
    if (cyTrack (lane) >= 0) m.addItem (50, U ("Cyber casuale (motore di Overclock)"), true, ls.kind == 1);
    const auto pool = proc.userPool (lane);
    m.addItem (51, U ("Dai tuoi campioni, a caso  (") + juce::String ((int) pool.size()) + ")", ! pool.empty(), ls.kind == 2);
    m.addItem (52, U ("Scegli un file..."));
    m.addItem (53, U ("Casuale (synth, cyber o tuoi)"));
    m.addSeparator();
    for (int k = 0; k < 7; ++k) { const int db = -12 + k * 3; lv.addItem (60 + k, (db > 0 ? "+" : "") + juce::String (db) + " dB", true, std::abs (ls.gainDb - (float) db) < 0.5f); }
    m.addSubMenu ("Livello", lv);
    {
        juce::PopupMenu rv, dl; static const float am[4] = { 0.0f, 0.12f, 0.25f, 0.45f }; static const char* an[4] = { "spento", "poco", "medio", "tanto" };
        const float cr = sendRev (lane, ls), cd = sendDly (lane, ls);
        for (int k = 0; k < 4; ++k) { rv.addItem (90 + k, an[k], true, std::abs (cr - am[k]) < 0.02f); dl.addItem (95 + k, an[k], true, std::abs (cd - am[k]) < 0.02f); }
        rv.addItem (94, U ("quello della corsia"), true, ls.rev < 0); dl.addItem (99, U ("quello della corsia"), true, ls.dly < 0);
        m.addSubMenu ("Riverbero", rv); m.addSubMenu ("Delay (ottavo puntato)", dl);
    }
    m.addSeparator();
    m.addItem (54, U ("Scegli una cartella per questa corsia..."));
    if (ls.folder.isNotEmpty()) m.addItem (55, U ("Togli la cartella  (") + juce::File (ls.folder).getFileName() + ")");
    m.addSeparator();
    m.addItem (80, U ("Rifai questa parte"));
    m.addItem (84, U ("Salva questa parte"), ! proc.snap()->lane[(size_t) lane].empty());
    {
        juce::PopupMenu pm; const auto parts = proc.savedParts (lane);
        for (int i = 0; i < (int) parts.size(); ++i) pm.addItem (200 + i, parts[(size_t) i].getFileNameWithoutExtension());
        m.addSubMenu (U ("Carica una parte salvata"), pm, ! parts.empty());
    }
    m.addItem (85, proc.lockLane[(size_t) lane] ? U ("Sblocca (CASUALE e NUOVA IDEA la possono cambiare)") : U ("Blocca (CASUALE e NUOVA IDEA non la toccano)"), true, proc.lockLane[(size_t) lane]);
    m.addItem (81, U ("Modifica le note..."));
    if (! isDrum (lane)) { m.addItem (82, U ("Tutta un'ottava su")); m.addItem (83, U ("Tutta un'ottava giu'")); }
    m.addItem (86, U ("Varianti da ascoltare..."));
    m.addItem (87, U ("Variazioni da una battuta all'altra (V)"), true, proc.snap()->var[(size_t) lane]);
    m.addSeparator(); m.addItem (400, U ("Togli dal beat"));
    if (lane == MEL) { juce::PopupMenu cm; cm.addItem (300, "AUTO (dal genere)", true, proc.melCharSel < 0); for (int k = 0; k < kMelChars; ++k) cm.addItem (301 + k, melCharName (k), true, proc.melCharSel == k); m.addSubMenu (U ("Carattere della melodia"), cm); }
    juce::PopupMenu src; static const char* sn[] = { "synth e cyber", "misto", "solo i miei campioni", "dalla cartella del kit" };
    for (int s = 0; s < 4; ++s) src.addItem (70 + s, sn[s], s < 3 || proc.kitFolder.isNotEmpty(), proc.kitSource == s);
    src.addSeparator(); src.addItem (75, proc.kitFolder.isEmpty() ? U ("Scegli la cartella del kit...") : U ("Cartella del kit: ") + juce::File (proc.kitFolder).getFileName() + U ("  (cambia...)"));
    m.addSubMenu (U ("KIT CASUALE pesca da"), src);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (laneCol (lane)), [sp, lane] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; LaneSound s = (*P.sounds())[(size_t) lane];
        if (r <= 10) { s.kind = 0; s.synth = r - 1; s.smp = nullptr; P.setSound (lane, s); }
        else if (r == 50) { for (int k = 0; k < 20; ++k) { P.randomSound (lane, 0); if ((*P.sounds())[(size_t) lane].kind == 1) break; } }
        else if (r == 51) { auto pool = P.userPool (lane); for (int k = 0; k < 6 && ! pool.empty(); ++k) if (P.loadLaneFile (lane, pool[(size_t) P.rng.nextInt ((int) pool.size())])) break; }
        else if (r == 52)
        {
            sp->chooser = std::make_unique<juce::FileChooser> ("Suono per " + juce::String (laneName (lane)), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
            sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp, lane] (const juce::FileChooser& fc) { if (sp != nullptr && fc.getResult().existsAsFile()) { sp->proc.loadLaneFile (lane, fc.getResult()); sp->repaint(); } });
        }
        else if (r == 53) P.randomSound (lane, 1);
        else if (r >= 60 && r < 67) { s.gainDb = (float) (-12 + (r - 60) * 3); P.setSound (lane, s); }
        else if (r >= 70 && r < 74) P.kitSource = r - 70;
        else if (r == 54 || r == 75)
        {
            sp->chooser = std::make_unique<juce::FileChooser> (r == 54 ? U ("Cartella di suoni per ") + laneName (lane) : U ("Cartella del kit (Flux divide i suoni per tipo)"), juce::File (s.folder));
            sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [sp, lane, r] (const juce::FileChooser& fc)
            {
                if (sp == nullptr || ! fc.getResult().isDirectory()) return; auto& Q = sp->proc;
                if (r == 54)
                {
                    LaneSound s2 = (*Q.sounds())[(size_t) lane]; s2.folder = fc.getResult().getFullPathName(); Q.setSound (lane, s2);
                    const auto v = Q.folderFiles (lane); if (! v.empty()) Q.loadLaneFile (lane, v[0]);
                    sp->info = juce::String (laneName (lane)) + ": " + juce::String ((int) v.size()) + U (" suoni nella cartella. Le frecce accanto al nome li scorrono.");
                }
                else { const int n = Q.setKitFolder (fc.getResult()); Q.kitSource = 3; sp->info = U ("Cartella del kit: ") + juce::String (n) + U (" suoni divisi per tipo. KIT CASUALE ora pesca da li'."); }
                sp->repaint();
            });
            return;
        }
        else if (r == 55) { s.folder = {}; P.setSound (lane, s); }
        else if (r == 84) { const auto f2 = P.savePart (lane); sp->info = U ("Parte salvata: ") + f2.getFileNameWithoutExtension() + U ("  (Musica > Jackpot > Flux > Parti)"); }
        else if (r >= 200 && r < 260) { const auto parts = P.savedParts (lane); if (r - 200 < (int) parts.size()) { P.remember(); P.importLane (lane, parts[(size_t) (r - 200)]); P.remember(); sp->info = U ("Parte caricata in ") + laneName (lane) + "."; } }
        else if (r == 85) { P.lockLane[(size_t) lane] = ! P.lockLane[(size_t) lane]; }
        else if (r == 86) { sp->openVariants (lane); return; }
        else if (r == 87) P.edit ([lane] (Snap& s2) { s2.var[(size_t) lane] = ! s2.var[(size_t) lane]; });
        else if (r == 400) { for (int i = 0; i < (int) instruments().size(); ++i) if (instruments()[(size_t) i].lane == lane) sp->removeInstr (i); }
        else if (r >= 300 && r <= 300 + kMelChars) { P.melCharSel = r - 301; sp->openVariants (MEL); return; }
        else if (r == 80) P.rerollLane (lane);
        else if (r == 81) { for (int i = 0; i < (int) instruments().size(); ++i) if (instruments()[(size_t) i].lane == lane) sp->selectCell (i, sp->selPart); }
        else if (r == 82 || r == 83) P.octave (lane, r == 82 ? 1 : -1);
        else if (r >= 90 && r <= 99)
        {
            static const float am[4] = { 0.0f, 0.12f, 0.25f, 0.45f };
            if (r < 95) s.rev = r == 94 ? -1.0f : am[r - 90]; else s.dly = r == 99 ? -1.0f : am[r - 95];
            P.setSound (lane, s);
        }
        sp->repaint();
    });
}
// ---------------------------------------------------------------------------------------- progetti
void Editor::afterLoad()
{
    undoSt.clear(); redoSt.clear(); pendingU.reset(); partKey = 0; selPart = juce::jmin (selPart, (int) proc.song()->size() - 1); if (selPart < 0) selPart = 0;
    editLane = -1; layoutGrid(); if (! rowsShown.empty()) selectCell (rowsShown[0], selPart); overlay = OV_NONE; repaint();
}
void Editor::projectMenu()
{
    juce::PopupMenu m; m.addSectionHeader (U ("PROGETTO  (tutto: brano, sezioni, note, suoni, macro)"));
    m.addItem (1, U ("Salva progetto...")); m.addItem (2, U ("Apri progetto..."));
    auto files = projDir().findChildFiles (juce::File::findFiles, false, "*.flux");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
    if (! files.isEmpty()) { m.addSeparator(); m.addSectionHeader (U ("RECENTI")); for (int i = 0; i < juce::jmin (10, files.size()); ++i) m.addItem (100 + i, files[i].getFileNameWithoutExtension()); }
    m.addSeparator(); m.addItem (3, U ("Apri la cartella dei progetti"));
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts(), [sp, files] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; sp->projDir().createDirectory();
        auto loadF = [sp] (const juce::File& f)
        {
            juce::MemoryBlock mb; if (! f.loadFileAsData (mb) || mb.getSize() == 0) { sp->info = U ("Non riesco ad aprire ") + f.getFileName(); sp->repaint(); return; }
            sp->proc.setStateInformation (mb.getData(), (int) mb.getSize()); sp->afterLoad(); sp->info = U ("Progetto aperto: ") + f.getFileNameWithoutExtension(); sp->repaint();
        };
        if (r == 1)
        {
            sp->chooser = std::make_unique<juce::FileChooser> (U ("Salva il progetto di Flux"), sp->projDir().getChildFile (grooveName (P.groove) + " " + juce::Time::getCurrentTime().formatted ("%d-%m %H.%M") + ".flux"), "*.flux");
            sp->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [sp] (const juce::FileChooser& fc)
            {
                if (sp == nullptr || fc.getResult() == juce::File()) return; auto f = fc.getResult().withFileExtension ("flux");
                juce::MemoryBlock mb; sp->proc.getStateInformation (mb); const bool ok = f.replaceWithData (mb.getData(), mb.getSize());
                sp->info = ok ? U ("Progetto salvato: ") + f.getFileNameWithoutExtension() : U ("Non riesco a salvare in ") + f.getFullPathName(); sp->repaint();
            });
        }
        else if (r == 2)
        {
            sp->chooser = std::make_unique<juce::FileChooser> (U ("Apri un progetto di Flux"), sp->projDir(), "*.flux");
            sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp, loadF] (const juce::FileChooser& fc) { if (sp != nullptr && fc.getResult().existsAsFile()) loadF (fc.getResult()); });
        }
        else if (r == 3) sp->projDir().revealToUser();
        else if (r >= 100 && r - 100 < files.size()) loadF (files[r - 100]);
    });
}
// ---------------------------------------------------------------------------------------- finestre sopra
void Editor::closeOverlay()
{
    if (overlay == OV_FILE) proc.anOpen = false;
    overlay = OV_NONE; repaint();
}
static void bigCard (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, const juce::String& sub, juce::Colour c, bool hov)
{
    g.setColour (c.withAlpha (hov ? 0.16f : 0.07f)); g.fillRoundedRectangle (r, 12);
    g.setColour (c.withAlpha (hov ? 0.9f : 0.4f)); g.drawRoundedRectangle (r.reduced (0.5f), 12, 1.2f);
    g.setFont (cap (9.0f)); g.setColour (K::ink); g.drawText (t, r.withHeight (40).translated (0, 18).reduced (16, 0), juce::Justification::centredLeft);
    g.setFont (f (8.5f)); g.setColour (K::sub); g.drawFittedText (sub, r.withTrimmedTop (60).reduced (14, 0).toNearestInt(), juce::Justification::topLeft, 7);
}
void Editor::paintStart (juce::Graphics& g)
{
    const auto mp = getMouseXYRelative().toFloat() / scaler.s;
    g.setFont (big (18.0f)); g.setColour (K::ink); g.drawText (U ("Da dove parti?"), juce::Rectangle<float> (250, 116, 600, 30), juce::Justification::centredLeft);
    stFileR = { 250, 166, 188, 196 }; stCapR = { 447, 166, 188, 196 }; stGenreR = { 644, 166, 188, 196 }; stEmptyR = { 841, 166, 189, 196 };
    bigCard (g, stFileR, U ("UN TUO FILE"), U ("Un WAV o un MIDI: trascinalo sulla finestra o clicca qui. Lo ascolto, riconosco tonalita', giro, melodia, accenti di cassa e rullante, basso, e costruisco intorno."), K::cyan, stFileR.contains (mp));
    bigCard (g, stCapR, U ("SUONA O MANDA UN MIDI"), U ("Metti la clip (o suona) sulla traccia di Flux e premi play: ascolto 8 battute e poi te le faccio vedere come un file."), K::red, stCapR.contains (mp));
    bigCard (g, stGenreR, U ("DA UN GENERE"), U ("Scegli la famiglia qui sotto: tutto il beat, solo il giro di accordi, o gli strumenti che scegli tu."), K::pink, stGenreR.contains (mp));
    bigCard (g, stEmptyR, U ("EDITOR VUOTO"), U ("Apri la griglia senza niente: aggiungi tu gli strumenti uno alla volta con + AGGIUNGI STRUMENTO."), K::violet, stEmptyR.contains (mp));
    g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("GENERE"), juce::Rectangle<float> (250, 384, 200, 12), juce::Justification::centredLeft);
    stFamR.clear();
    for (int k = 0; k < kFams; ++k) { juce::Rectangle<float> r (250.0f + (k % 4) * 196, 402.0f + (k / 4) * 34, 190, 28); stFamR.push_back (r); chip (g, r, famName (k), stFam == k, K::pink, 7.0f); }
    stAllR = { 250, 500, 250, 40 }; stGiroR = { 506, 500, 250, 40 }; stPickR = { 762, 500, 268, 40 };
    chip (g, stAllR, U ("GENERA TUTTO IL BEAT"), true, K::mint, 8.0f);
    chip (g, stGiroR, U ("SOLO IL GIRO DI ACCORDI"), false, K::cyan, 8.0f);
    chip (g, stPickR, U ("SCELGO IO GLI STRUMENTI"), false, K::violet, 8.0f);
    g.setFont (f (8.0f)); g.setColour (K::faint);
    g.drawFittedText (U ("Tutto il beat: batteria, 808, armonia, melodia e le sezioni del brano. Solo il giro: gli accordi del genere, poi aggiungi tu il resto. Scelgo io: parto vuoto.\nPer portare un tuo WAV o MIDI: trascinalo sulla finestra di Flux in qualunque momento (anche dal browser di Ableton). CASUALE, NUOVA IDEA e IDEE restano sempre in alto."),
                      juce::Rectangle<int> (250, 556, 780, 56), juce::Justification::topLeft, 4);
}
bool Editor::startMouseDown (juce::Point<float> p)
{
    if (stFileR.contains (p))
    {
        chooser = std::make_unique<juce::FileChooser> (U ("Un MIDI o un audio da cui partire"), juce::File(), "*.mid;*.midi;*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        juce::Component::SafePointer<Editor> sp (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& fc) { if (sp != nullptr && fc.getResult().existsAsFile()) sp->openAnalysis (fc.getResult()); });
        return true;
    }
    if (stEmptyR.contains (p))
    {   // editor vuoto: niente strumenti, brano e sezioni pronti
        for (int s = 0; s < NSEC; ++s) proc.secHas[(size_t) s] = {};
        for (auto& sc : proc.sections) for (auto& m : sc.mute) m = false;
        proc.clearFixed(); proc.edit ([] (Snap& s) { for (auto& v : s.lane) v.clear(); for (auto& m : s.mute) m = false; }); proc.remember();
        overlay = OV_NONE; layoutGrid(); info = U ("Editor vuoto. + AGGIUNGI STRUMENTO, oppure trascina un WAV o un MIDI sulla finestra."); return true;
    }
    if (stCapR.contains (p)) { proc.capState = 1; overlay = OV_NONE; info = U ("PRONTO: metti la clip MIDI sulla traccia di Flux (o MIDI To = Flux) e premi play."); return true; }
    for (int k = 0; k < (int) stFamR.size(); ++k) if (stFamR[(size_t) k].contains (p)) { stFam = k; return true; }
    if (stAllR.contains (p) || stPickR.contains (p) || stGiroR.contains (p))
    {
        const auto& D = jpg::dstyles(); std::vector<int> pool; for (int i = 0; i < (int) D.size(); ++i) if (famOf (D[(size_t) i]) == stFam) pool.push_back (i);
        const int gsel = pool.empty() ? proc.groove : pool[(size_t) proc.rng.nextInt ((int) pool.size())];
        auto S = proc.snap(); proc.clearFixed(); proc.seed = (juce::uint32) proc.rng.nextInt() | 1u;
        proc.loadGroove (gsel, -1, S->key, S->minor, false);
        for (auto& sc : proc.sections) for (auto& m : sc.mute) m = false;
        proc.edit ([] (Snap& s) { for (auto& m : s.mute) m = false; });
        overlay = OV_NONE;
        if (stGiroR.contains (p))
        {   // solo gli accordi del genere
            for (int s = 0; s < NSEC; ++s) proc.secHas[(size_t) s] = {};
            proc.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) if (l != CHORDS) s.lane[(size_t) l].clear(); }); proc.remember();
            layoutGrid(); if (! rowsShown.empty()) selectCell (rowsShown[0], selPart);
            info = U ("Giro di ") + grooveName (gsel) + U (". GIRO in alto per cambiarlo, + AGGIUNGI STRUMENTO per il resto."); return true;
        }
        if (stPickR.contains (p))
        {
            for (int s = 0; s < NSEC; ++s) proc.secHas[(size_t) s] = {};
            proc.edit ([] (Snap& s) { for (auto& v : s.lane) v.clear(); }); proc.remember();
            openAdd(); info = U ("Genere: ") + grooveName (gsel) + U (". Scegli il primo strumento.");
        }
        else { layoutGrid(); if (! rowsShown.empty()) selectCell (rowsShown[0], selPart); info = U ("Beat nuovo: ") + grooveName (gsel) + U (". Doppio clic su una casella per rigenerarla."); }
        return true;
    }
    return true;
}
// il file: cosa ho sentito e come lo uso
bool Editor::midiPossible (juce::String& why) const
{
    const auto& A = proc.an;
    if (! A.audio) { why = U ("e' gia' un MIDI"); return false; }
    if (A.kind == AK_AUDIO_DRUMS) { why = U ("cassa, rullante, hat e perc diventano note (e i colpi del loop i loro suoni)"); return true; }
    if (! A.chords.empty()) { why = U ("il giro diventa accordi MIDI; la melodia del sample non la trascrivo: non sarebbe affidabile"); return true; }
    why = U ("non ci sono abbastanza note chiare da trascrivere"); return false;
}
void Editor::openAnalysis (const juce::File& fl)
{
    if (! proc.analyseFile (fl)) { info = U ("Non riesco a leggere ") + fl.getFileName() + ": " + proc.an.err; overlay = OV_NONE; repaint(); return; }
    anGroove = proc.an.groove >= 0 ? proc.an.groove : proc.groove >= 0 ? proc.groove : jpg::styleIndex ("Trap");
    fileAsIs = 1; fileBuildAll = 1; filePick.fill (false);
    overlay = OV_FILE; repaint();
}
void Editor::paintFile (juce::Graphics& g)
{
    const auto& A = proc.an; const float x0 = 250;
    g.setFont (cap (9.5f)); g.setColour (K::cyan); g.drawText (U ("HO SENTITO  //  ") + A.name.toUpperCase(), juce::Rectangle<float> (x0, 112, 700, 18), juce::Justification::centredLeft, true);
    float y = 140;
    auto row = [&g, &y, x0] (const juce::String& lab, const juce::String& val)
    {
        g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (lab, juce::Rectangle<float> (x0, y, 100, 22), juce::Justification::centredLeft);
        if (val.isNotEmpty()) { g.setFont (f (9.5f, 1)); g.setColour (K::ink); g.drawText (val, juce::Rectangle<float> (x0 + 104, y, 680, 22), juce::Justification::centredLeft, true); }
    };
    row ("TIPO", U (anKindName (A.kind))); y += 26;
    row ("TEMPO", A.bpm > 0 ? juce::String (A.bpm, 1) + " BPM" + (A.bpmSure ? U ("") : U ("  (stimato)")) + U ("   |   loop di ") + juce::String (juce::roundToInt (A.loopBeats / 4)) + U (" battute") : U ("non indicato nel file: usa quello di Ableton")); y += 26;
    anChordR.clear();
    if (! A.chords.empty())
    {
        row (U ("TONALITA'"), {}); fKeyR = { x0 + 104, y, 140, 22 };
        chip (g, fKeyR, keyNameIt (A.key, A.minor) + "  v", true, K::cyan, 7.5f);
        g.setFont (f (8.0f)); g.setColour (A.keyConf < 0.5f ? K::amber : K::sub);
        g.drawText (U ("sicurezza ") + juce::String (juce::roundToInt (A.keyConf * 100)) + "%" + (A.keyConf < 0.5f ? U ("  -  oppure ") + keyNameIt (A.key2, A.minor2) : juce::String()), juce::Rectangle<float> (x0 + 252, y, 400, 22), juce::Justification::centredLeft);
        y += 26; row ("GIRO", {});
        const float w = juce::jmin (84.0f, 660.0f / juce::jmax (1, (int) A.chords.size()) - 4);
        for (int i = 0; i < (int) A.chords.size(); ++i) { juce::Rectangle<float> r (x0 + 104 + i * (w + 4), y, w, 22); anChordR.push_back (r); chip (g, r, chordName (A.key, A.chords[(size_t) i]), true, K::violet, 7.5f); }
        y += 26;
    }
    else fKeyR = {};
    row ("GROOVE", {}); fGrooveR = { x0 + 104, y, 200, 22 };
    chip (g, fGrooveR, grooveName (anGroove) + "  v", true, K::amber, 7.5f);
    g.setFont (f (8.0f)); g.setColour (K::sub);
    g.drawText (A.groove >= 0 ? U ("somiglianza ") + juce::String (juce::roundToInt (A.grooveScore * 100)) + U ("%: batteria e arrangiamento vengono da qui") : U ("scegli il genere da mettere intorno"), juce::Rectangle<float> (x0 + 312, y, 480, 22), juce::Justification::centredLeft);
    y += 32;
    // la struttura riconosciuta: quello su cui si appoggia tutto il resto
    g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("STRUTTURA RICONOSCIUTA  (tutto quello che genero si appoggia qui)"), juce::Rectangle<float> (x0, y, 600, 14), juce::Justification::centredLeft); y += 16;
    struct St { const char* n; std::vector<int> ls; };
    const St sts[] = { { "MELODIA", { MEL, COUNTER } }, { "ACCORDI", { CHORDS, PAD, GUITAR } }, { "BASSO", { BASS } }, { "CASSA E RULLANTE", { KICK, SNARE } }, { "HAT E PERC", { HATS, PERC } }, { "IL LOOP", { CHOP } } };
    int shown = 0;
    for (auto& st : sts)
    {
        bool has = false; for (int l : st.ls) has |= A.has[(size_t) l]; if (! has || shown >= 4) continue; ++shown;
        const juce::Rectangle<float> r (x0 + 104, y, 676, 20);
        g.setFont (cap (6.5f)); g.setColour (K::sub); g.drawText (U (st.n), juce::Rectangle<float> (x0, y, 104, 20), juce::Justification::centredLeft);
        g.setColour (K::lo.withAlpha (0.35f)); g.fillRoundedRectangle (r, 4);
        int lo = 127, hi = 0; for (int l : st.ls) if (A.has[(size_t) l]) for (auto& n : A.lane[(size_t) l]) { lo = juce::jmin (lo, n.note); hi = juce::jmax (hi, n.note); }
        for (int l : st.ls) if (A.has[(size_t) l])
            for (auto& n : A.lane[(size_t) l])
            {
                const float xx = r.getX() + r.getWidth() * n.t / (BARS * BPB), ww = juce::jmax (1.5f, r.getWidth() * n.len / (BARS * BPB));
                const float yy = isDrum (l) ? r.getY() + (l == KICK || l == HATS ? 12.0f : 4.0f) : (hi > lo ? r.getBottom() - 4 - 12.0f * (n.note - lo) / (float) (hi - lo) : r.getCentreY());
                g.setColour (laneCol (l).withAlpha (0.4f + 0.55f * n.vel / 127.0f)); g.fillRect (xx, yy, ww, 2.5f);
            }
        for (int b = 1; b < BARS; ++b) { g.setColour (K::hi.withAlpha (0.08f)); g.fillRect (r.getX() + r.getWidth() * b / BARS, r.getY(), 1.0f, r.getHeight()); }
        y += 23;
    }
    if (shown == 0) { g.setFont (f (8.5f)); g.setColour (K::sub); g.drawText (U ("solo tonalita' e giro (nessuna parte da tenere)"), juce::Rectangle<float> (x0 + 104, y, 600, 20), juce::Justification::centredLeft); y += 23; }
    // come lo uso
    y = juce::jmax (y + 6, 440.0f);
    juce::String why; const bool canMidi = midiPossible (why);
    g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("COME LO USO"), juce::Rectangle<float> (x0, y, 300, 14), juce::Justification::centredLeft); y += 16;
    fAsIsR = { x0, y, 386, 30 }; fMidiR = { x0 + 394, y, 386, 30 };
    chip (g, fAsIsR, U ("COSI' COM'E'  (consigliato)"), fileAsIs || ! canMidi, K::cyan, 7.5f);
    chip (g, fMidiR, U ("TRASFORMALO IN MIDI"), ! fileAsIs && canMidi, K::cyan, 7.5f, false);
    if (! canMidi) { g.setColour (K::bg0.withAlpha (0.55f)); g.fillRoundedRectangle (fMidiR, 15); }
    y += 34;
    g.setFont (f (8.0f)); g.setColour (K::sub);
    const juce::String asIsTxt = A.kind == AK_AUDIO_MEL ? U ("Il sample suona intero e a tempo nel beat (riga IL TUO SAMPLE). Imposta Ableton a ") + juce::String (A.bpm, 1) + U (" BPM.")
                               : A.kind == AK_AUDIO_DRUMS ? U ("Il loop suona intero; uso cassa e rullante che ho sentito per far muovere 808 e il resto.")
                               : U ("Le tue parti restano identiche e bloccate; scrivo il resto sul tuo giro.");
    g.drawFittedText ((fileAsIs || ! canMidi ? asIsTxt : U ("MIDI: ") + why + ".") + (canMidi ? juce::String() : U ("   (MIDI: ") + why + ")"), juce::Rectangle<int> ((int) x0, (int) y, 780, 28), juce::Justification::topLeft, 2);
    y += 34;
    // cosa creo
    g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("COSA CREO"), juce::Rectangle<float> (x0, y, 300, 14), juce::Justification::centredLeft); y += 16;
    fAllR = { x0, y, 190, 28 }; fPickR = { x0 + 196, y, 190, 28 };
    chip (g, fAllR, U ("TUTTO IL BEAT"), fileBuildAll, K::mint, 7.5f); chip (g, fPickR, U ("SCELGO IO"), ! fileBuildAll, K::violet, 7.5f);
    fPickChipR.clear();
    if (! fileBuildAll)
    {
        y += 34;
        for (int i = 0; i < (int) instruments().size(); ++i)
        {
            juce::Rectangle<float> r (x0 + i * 87.0f, y, 83, 24); fPickChipR.push_back (r);
            bool from = false; for (int l : lanesOf (i)) from |= A.has[(size_t) l];
            chip (g, r, instrName (i), filePick[(size_t) i] || from, instrCol (i), 5.5f);
        }
    }
    fCreateR = { 830, 640, 200, 36 };
    chip (g, fCreateR, U ("CREA"), true, K::mint, 10.0f);
}
bool Editor::fileMouseDown (juce::Point<float> p)
{
    auto& A = proc.an; juce::Component::SafePointer<Editor> sp (this);
    juce::String why; const bool canMidi = midiPossible (why);
    if (fAsIsR.contains (p)) { fileAsIs = 1; return true; }
    if (fMidiR.contains (p)) { if (canMidi) fileAsIs = 0; else info = U ("Trasformare in MIDI: ") + why + "."; return true; }
    if (fAllR.contains (p)) { fileBuildAll = 1; return true; }
    if (fPickR.contains (p)) { fileBuildAll = 0; return true; }
    for (int i = 0; i < (int) fPickChipR.size(); ++i) if (fPickChipR[(size_t) i].contains (p)) { filePick[(size_t) i] = ! filePick[(size_t) i]; return true; }
    if (fCreateR.contains (p))
    {
        const bool asIs = fileAsIs || ! canMidi; int mode = 0;
        if (A.kind == AK_AUDIO_MEL && ! asIs) mode = 1;
        const bool drumLoop = A.kind == AK_AUDIO_DRUMS && asIs;
        if (drumLoop) { A.lane[CHOP] = loopTo32 ({ { 0.0f, A.loopBeats - 0.02f, 60, 100 } }, A.loopBeats); A.has[CHOP] = true; }
        const auto file = A.file; const auto has = A.has; const auto name = A.name;
        proc.applyAnalysis (mode, anGroove);
        for (auto& sc : proc.sections) for (auto& m : sc.mute) m = false;
        if (drumLoop)
        {
            proc.loadLaneFile (CHOP, file, 60); auto s = (*proc.sounds())[CHOP]; s.rev = 0; s.dly = 0; proc.setSound (CHOP, s);
            for (auto& sc : proc.sections) for (int l = KICK; l <= PERC; ++l) sc.mute[(size_t) l] = true;
        }
        proc.edit ([] (Snap& s) { for (auto& m : s.mute) m = false; });
        if (! fileBuildAll)
        {
            std::vector<int> drop;
            for (int i = 0; i < (int) instruments().size(); ++i)
            { bool from = false; for (int l : lanesOf (i)) from |= has[(size_t) l]; if (! filePick[(size_t) i] && ! from) for (int l : lanesOf (i)) drop.push_back (l); }
            for (int s = 0; s < NSEC; ++s) for (int l : drop) proc.secHas[(size_t) s][(size_t) l] = false;
            proc.edit ([drop] (Snap& s) { for (int l : drop) s.lane[(size_t) l].clear(); }); proc.remember();
        }
        overlay = OV_NONE; proc.anOpen = false; layoutGrid();
        if (! rowsShown.empty()) selectCell (rowsShown[0], selPart);
        info = (asIs ? U ("Costruito intorno a ") : U ("Dal MIDI di ")) + name + U (". Doppio clic su una casella per rigenerarla, + AGGIUNGI STRUMENTO per il resto.");
        return true;
    }
    if (fKeyR.contains (p))
    {
        juce::PopupMenu m, mn, mj;
        m.addItem (1000 + A.key + (A.minor ? 100 : 0), U ("Rilevata: ") + keyNameIt (A.key, A.minor), true, true);
        m.addItem (1000 + A.key2 + (A.minor2 ? 100 : 0), U ("Seconda ipotesi: ") + keyNameIt (A.key2, A.minor2));
        for (int k = 0; k < 12; ++k) { mn.addItem (1100 + k, keyNameIt (k, true)); mj.addItem (1000 + k, keyNameIt (k, false)); }
        m.addSubMenu ("Minore", mn); m.addSubMenu ("Maggiore", mj);
        m.showMenuAsync (menuOpts(), [sp] (int r)
        {
            if (sp == nullptr || r < 1000) return; auto& B = sp->proc.an; const int nk = (r - 1000) % 100; const bool nm = r >= 1100;
            for (auto& c2 : B.chords) c2.root = ((B.key + c2.root - nk) % 12 + 12) % 12;
            for (auto& al : B.alts) for (auto& c2 : al) c2.root = ((B.key + c2.root - nk) % 12 + 12) % 12;
            B.key = nk; B.minor = nm; B.giroMatch = matchGiro (B.chords, B.minor); adviseOn (B, sp->proc.groove); sp->repaint();
        });
        return true;
    }
    for (int i = 0; i < (int) anChordR.size(); ++i) if (anChordR[(size_t) i].contains (p))
    {
        juce::PopupMenu m, all; using namespace jpg::qnames; static const int qs[] = { Qm, QM, Qm7, QM7, Q7, Qdim, Qs4 };
        int id = 1; std::vector<jpg::Chd> opts;
        for (auto& c2 : A.alts[(size_t) i]) { opts.push_back (c2); m.addItem (id++, chordName (A.key, c2)); }
        for (int r0 = 0; r0 < 12; ++r0) { juce::PopupMenu sub; for (int q : qs) { const jpg::Chd c2 { ((r0 - A.key) % 12 + 12) % 12, q }; opts.push_back (c2); sub.addItem (id++, chordName (A.key, c2)); } all.addSubMenu (noteNameOf (r0), sub); }
        m.addSeparator(); m.addSubMenu ("Tutti gli accordi", all);
        m.showMenuAsync (menuOpts(), [sp, i, opts] (int r)
        { if (sp == nullptr || r <= 0 || r > (int) opts.size()) return; auto& B = sp->proc.an; B.chords[(size_t) i] = opts[(size_t) r - 1]; B.giroMatch = matchGiro (B.chords, B.minor); adviseOn (B, sp->proc.groove); sp->repaint(); });
        return true;
    }
    if (fGrooveR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub; const auto& D = jpg::dstyles();
        for (auto& ga : A.grooveAlts) m.addItem (1 + ga.first, juce::String (D[(size_t) ga.first].name) + "  (" + juce::String (juce::roundToInt (ga.second * 100)) + "%)", true, anGroove == ga.first);
        if (! A.grooveAlts.empty()) m.addSeparator();
        for (int i = 0; i < (int) D.size(); ++i) sub[famOf (D[(size_t) i])].addItem (1 + i, D[(size_t) i].name, true, anGroove == i);
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        m.showMenuAsync (menuOpts(), [sp] (int r) { if (sp == nullptr || r <= 0) return; sp->anGroove = r - 1; sp->repaint(); });
        return true;
    }
    return true;
}
// aggiungi uno strumento
void Editor::openAdd()
{
    addPick = -1; for (int i = 0; i < (int) instruments().size(); ++i) if (! instrOn (i)) { addPick = i; break; }
    const auto sg = proc.song(); addSecs.fill (false); for (auto& P : *sg) addSecs[(size_t) P.sec] = true;
    overlay = OV_ADD; repaint();
}
void Editor::paintAdd (juce::Graphics& g)
{
    const float x0 = 250; const auto mp = getMouseXYRelative().toFloat() / scaler.s;
    g.setFont (big (18.0f)); g.setColour (K::ink); g.drawText (U ("Aggiungi uno strumento"), juce::Rectangle<float> (x0, 116, 600, 30), juce::Justification::centredLeft);
    static const char* gl[] = { "RITMO", "BASSO", "ARMONIA", "MELODIA", "COLORE" };
    addTileR.clear();
    for (int i = 0; i < (int) instruments().size(); ++i)
    {
        juce::Rectangle<float> r (x0 + (i % 3) * 264.0f, 160.0f + (i / 3) * 70.0f, 256, 62); addTileR.push_back (r);
        const auto c = instrCol (i); const bool on = addPick == i, there = instrOn (i), hov = r.contains (mp);
        g.setColour (c.withAlpha (on ? 0.22f : hov ? 0.12f : 0.06f)); g.fillRoundedRectangle (r, 10);
        g.setColour (c.withAlpha (on ? 1.0f : 0.35f)); g.drawRoundedRectangle (r.reduced (0.5f), 10, on ? 1.6f : 1.0f);
        const int ln = laneOfInstr (i);
        g.setFont (cap (6.5f)); g.setColour (c); g.drawText (U (gl[ln < 0 ? 0 : groupOf (ln)]), r.reduced (14, 10).withHeight (12), juce::Justification::centredLeft);
        g.setFont (cap (9.0f)); g.setColour (K::ink); g.drawText (instrName (i), r.reduced (14, 0).withTrimmedTop (24).withHeight (22), juce::Justification::centredLeft);
        if (there) { const juce::Rectangle<float> t (r.getRight() - 72, r.getY() + 8, 62, 16); g.setColour (K::hi.withAlpha (0.08f)); g.fillRoundedRectangle (t, 8); g.setFont (cap (5.5f)); g.setColour (juce::Colour (0xff9aa1ab)); g.drawText (U ("C'E' GIA'"), t, juce::Justification::centred); }
    }
    float y = 384;
    g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("IN QUALI SEZIONI SUONA"), juce::Rectangle<float> (x0, y, 300, 14), juce::Justification::centredLeft); y += 18;
    addSecR2.clear(); const auto sg = proc.song(); std::array<bool, NSEC> inSong {}; for (auto& P : *sg) inSong[(size_t) P.sec] = true;
    float x = x0; for (int k = 0; k < NSEC; ++k) { const int s = secAt (k); if (! inSong[(size_t) s]) { addSecR2.push_back ({}); continue; } juce::Rectangle<float> r (x, y, 104, 26); addSecR2.push_back (r); chip (g, r, secName (s), addSecs[(size_t) s], K::amber, 7.0f); x += 110; }
    y += 40;
    addCharR.clear();
    if (addPick >= 0 && laneOfInstr (addPick) == MEL)
    {
        g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("CARATTERE DELLA MELODIA"), juce::Rectangle<float> (x0, y, 300, 14), juce::Justification::centredLeft); y += 18;
        for (int k = -1; k < kMelChars; ++k) { juce::Rectangle<float> r (x0 + (k + 1) % 6 * 130.0f, y + (k + 1) / 6 * 30.0f, 124, 24); addCharR.push_back (r); chip (g, r, k < 0 ? U ("AUTO") : U (melCharName (k)), proc.melCharSel == k, laneCol (MEL), 6.5f); }
    }
    addGoR = { 790, 640, 240, 36 };
    const bool there = addPick >= 0 && instrOn (addPick);
    chip (g, addGoR, addPick < 0 ? U ("SCEGLI UNO STRUMENTO") : there ? U ("RIGENERA E METTI QUI") : U ("AGGIUNGI E GENERA"), addPick >= 0, K::mint, 8.5f);
    g.setFont (f (8.0f)); g.setColour (K::faint);
    g.drawFittedText (U ("Lo scrivo sul giro, sulla tonalita' e sugli accenti della batteria che ci sono gia'. Se non suona: doppio clic sulla casella per rigenerarlo."), juce::Rectangle<int> ((int) x0, 640, 520, 36), juce::Justification::centredLeft, 2);
}
bool Editor::addMouseDown (juce::Point<float> p)
{
    for (int i = 0; i < (int) addTileR.size(); ++i) if (addTileR[(size_t) i].contains (p)) { addPick = i; return true; }
    for (int k = 0; k < (int) addSecR2.size(); ++k) if (addSecR2[(size_t) k].contains (p)) { const int s = secAt (k); addSecs[(size_t) s] = ! addSecs[(size_t) s]; return true; }
    for (int k = 0; k < (int) addCharR.size(); ++k) if (addCharR[(size_t) k].contains (p)) { proc.melCharSel = k - 1; return true; }
    if (addGoR.contains (p) && addPick >= 0)
    {
        const int ins = addPick; const auto ls = lanesOf (ins);
        for (int s = 0; s < NSEC; ++s) for (int l : ls) proc.secHas[(size_t) s][(size_t) l] = false;
        regenCell (ins, -1);
        for (int s = 0; s < NSEC; ++s) for (int l : ls) proc.sections[(size_t) s].mute[(size_t) l] = ! addSecs[(size_t) s];
        proc.edit ([ls] (Snap& s) { for (int l : ls) s.mute[(size_t) l] = false; });
        overlay = OV_NONE; layoutGrid();
        int first = selPart; const auto sg = proc.song(); for (int q = 0; q < (int) sg->size(); ++q) if (addSecs[(size_t) (*sg)[(size_t) q].sec]) { first = q; break; }
        selectCell (ins, first);
        info = instrName (ins) + U (" aggiunto. Doppio clic su una casella per rigenerarlo, ") + (laneOfInstr (ins) < 0 ? U ("KIT CASUALE per i suoni.") : U ("clic sul nome per il suono."));
        return true;
    }
    return true;
}
// scegli il suono (strumenti non di batteria)
void Editor::openSound (int lane)
{
    sndLane = lane; sndBefore = (*proc.sounds())[(size_t) lane]; sndPage = 0;
    sndSrc = sndBefore.kind == 1 ? 1 : sndBefore.kind == 2 ? (sndBefore.folder.isNotEmpty() ? 3 : 2) : 0;
    if (sndSrc == 1 && cyTrack (lane) < 0) sndSrc = 0;
    overlay = OV_SOUND; repaint();
}
void Editor::soundItems (std::vector<juce::String>& names, std::vector<bool>& cur)
{
    names.clear(); cur.clear(); const auto& ls = (*proc.sounds())[(size_t) sndLane];
    if (sndSrc == 0) for (int v = 0; v < synthCount (sndLane); ++v) { names.push_back (synthName (sndLane, v)); cur.push_back (ls.kind == 0 && ls.synth == v); }
    else if (sndSrc == 1) { names.push_back (U ("NUOVO CYBER CASUALE")); cur.push_back (false); if (ls.kind == 1) { names.push_back (U ("ADESSO: ") + joc::descName (ls.desc)); cur.push_back (true); } }
    else
    {
        sndFiles = sndSrc == 2 ? proc.userPool (sndLane) : proc.folderFiles (sndLane);
        if (sndSrc == 3 && sndFiles.empty()) { names.push_back (U ("SCEGLI UNA CARTELLA...")); cur.push_back (false); return; }
        if (sndFiles.empty()) { names.push_back (U ("nessun campione: aggiungi le cartelle nel Sampler (SCAN)")); cur.push_back (false); return; }
        for (auto& fl : sndFiles) { names.push_back (fl.getFileNameWithoutExtension()); cur.push_back (ls.kind == 2 && ls.path == fl.getFullPathName()); }
    }
}
void Editor::paintSound (juce::Graphics& g)
{
    const float x0 = 250; const auto c = laneCol (sndLane); const auto mp = getMouseXYRelative().toFloat() / scaler.s;
    const auto& ls = (*proc.sounds())[(size_t) sndLane];
    g.setFont (cap (9.5f)); g.setColour (c); g.drawText (U ("SUONO  //  ") + laneName (sndLane), juce::Rectangle<float> (x0, 112, 400, 18), juce::Justification::centredLeft);
    g.setFont (f (10.0f, 1)); g.setColour (K::ink); g.drawText (U ("adesso: ") + soundLabel (sndLane, ls), juce::Rectangle<float> (x0, 132, 600, 18), juce::Justification::centredLeft, true);
    static const char* sn[] = { "SYNTH INTERNI", "CYBER", "I TUOI CAMPIONI", "UNA CARTELLA" };
    sndSrcR.clear(); for (int k = 0; k < 4; ++k) { juce::Rectangle<float> r (x0 + k * 196.0f, 160, 190, 26); sndSrcR.push_back (r); chip (g, r, U (sn[k]), sndSrc == k, c, 7.0f); if (k == 1 && cyTrack (sndLane) < 0) { g.setColour (K::bg0.withAlpha (0.55f)); g.fillRoundedRectangle (r, 13); } }
    std::vector<juce::String> names; std::vector<bool> cur; soundItems (names, cur);
    const int per = 24, pages = juce::jmax (1, ((int) names.size() + per - 1) / per); sndPage = juce::jlimit (0, pages - 1, sndPage);
    sndTileR.clear();
    for (int k = 0; k < per; ++k)
    {
        const int i = sndPage * per + k; if (i >= (int) names.size()) break;
        juce::Rectangle<float> r (x0 + (k % 4) * 196.0f, 200.0f + (k / 4) * 54.0f, 190, 48); sndTileR.push_back (r);
        const bool on = cur[(size_t) i], hov = r.contains (mp);
        g.setColour (c.withAlpha (on ? 0.24f : hov ? 0.12f : 0.05f)); g.fillRoundedRectangle (r, 8);
        if (on) { g.setColour (c); g.drawRoundedRectangle (r.reduced (0.5f), 8, 1.4f); }
        g.setFont (f (8.5f, on ? 1 : 0)); g.setColour (on ? K::ink : K::sub); g.drawFittedText (names[(size_t) i], r.reduced (10, 4).toNearestInt(), juce::Justification::centredLeft, 2);
    }
    sndPrevPgR = { x0, 530, 30, 22 }; sndNextPgR = { x0 + 112, 530, 30, 22 };
    if (pages > 1) { chip (g, sndPrevPgR, "<", false, c, 8.0f); chip (g, sndNextPgR, ">", false, c, 8.0f); g.setFont (num (7.5f)); g.setColour (K::sub); g.drawText (juce::String (sndPage + 1) + "/" + juce::String (pages), juce::Rectangle<float> (x0 + 30, 530, 82, 22), juce::Justification::centred); }
    else sndPrevPgR = sndNextPgR = {};
    g.setFont (f (8.0f)); g.setColour (K::faint);
    g.drawText (U ("clic = lo metti subito (con ANTEPRIMA o play lo senti nel beat)  |  ANNULLA torna a quello di prima"), juce::Rectangle<float> (x0 + 150, 530, 640, 22), juce::Justification::centredLeft);
    sndRndR = { x0, 640, 150, 36 }; sndFolderR = { x0 + 156, 640, 220, 36 }; sndCancelR = { 676, 640, 120, 36 }; sndUseR = { 804, 640, 226, 36 };
    chip (g, sndRndR, U ("CASUALE"), false, K::pink, 8.5f);
    chip (g, sndFolderR, U ("LIVELLO, RIVERBERO, ALTRO  v"), false, c, 7.0f);
    chip (g, sndCancelR, U ("ANNULLA"), false, K::sub, 8.0f);
    chip (g, sndUseR, U ("USA QUESTO"), true, K::mint, 9.0f);
}
bool Editor::soundMouseDown (juce::Point<float> p)
{
    auto& P = proc; const int lane = sndLane;
    for (int k = 0; k < (int) sndSrcR.size(); ++k) if (sndSrcR[(size_t) k].contains (p)) { if (k == 1 && cyTrack (lane) < 0) return true; sndSrc = k; sndPage = 0; return true; }
    if (sndPrevPgR.contains (p)) { --sndPage; return true; }
    if (sndNextPgR.contains (p)) { ++sndPage; return true; }
    if (sndUseR.contains (p)) { overlay = OV_NONE; info = juce::String (laneName (lane)) + ": " + soundLabel (lane, (*P.sounds())[(size_t) lane]); return true; }
    if (sndCancelR.contains (p)) { P.setSound (lane, sndBefore); overlay = OV_NONE; return true; }
    if (sndRndR.contains (p)) { P.randomSound (lane, sndSrc == 0 ? 0 : sndSrc == 1 ? 0 : sndSrc == 2 ? 2 : 1); return true; }
    if (sndFolderR.contains (p)) { soundMenu (lane); return true; }
    for (int k = 0; k < (int) sndTileR.size(); ++k) if (sndTileR[(size_t) k].contains (p))
    {
        const int i = sndPage * 24 + k; LaneSound s = (*P.sounds())[(size_t) lane];
        if (sndSrc == 0) { s.kind = 0; s.synth = i; s.smp = nullptr; P.setSound (lane, s); }
        else if (sndSrc == 1) { if (i == 0) for (int t = 0; t < 20; ++t) { P.randomSound (lane, 0); if ((*P.sounds())[(size_t) lane].kind == 1) break; } }
        else if (i < (int) sndFiles.size()) P.loadLaneFile (lane, sndFiles[(size_t) i]);
        else if (sndSrc == 3)
        {
            chooser = std::make_unique<juce::FileChooser> (U ("Cartella di suoni per ") + laneName (lane), juce::File (s.folder));
            juce::Component::SafePointer<Editor> sp (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [sp, lane] (const juce::FileChooser& fc)
            {
                if (sp == nullptr || ! fc.getResult().isDirectory()) return; auto& Q = sp->proc;
                LaneSound s2 = (*Q.sounds())[(size_t) lane]; s2.folder = fc.getResult().getFullPathName(); Q.setSound (lane, s2);
                const auto v = Q.folderFiles (lane); if (! v.empty()) Q.loadLaneFile (lane, v[0]); sp->repaint();
            });
        }
        return true;
    }
    return true;
}
// ---------------------------------------------------------------------------------------- file trascinati, timer
void Editor::filesDropped (const juce::StringArray& files, int x, int y)
{
    dropHover = false; if (files.isEmpty()) return;
    const auto p = juce::Point<float> ((float) x, (float) y) / scaler.s; const juce::File fl (files[0]);
    if (overlay == OV_NONE && ! rowsShown.empty() && laneOfInstr (selInstr) < 0 && juce::Rectangle<float> (36, seqGridR.getY(), 1000, seqGridR.getHeight()).contains (p))
    {   // sul sequencer: audio = suono della riga, .mid = tutta la batteria
        const int row = juce::jlimit (0, kDR - 1, (int) ((p.y - seqGridR.getY()) / seqPitch));
        if (fl.hasFileExtension ("mid;midi"))
        {
            auto A = analyseMidi (fl);
            if (A.ok) { proc.remember(); editLanes ({ KICK, SNARE, HATS, PERC }, [&A] (Snap& s) { for (int l = KICK; l <= PERC; ++l) if (A.has[(size_t) l]) s.lane[(size_t) l] = A.lane[(size_t) l]; }); proc.remember(); info = U ("Batteria caricata da ") + fl.getFileName(); }
        }
        else if (proc.loadRowFile (row, fl)) info = juce::String (rowName (row)) + ": " + fl.getFileNameWithoutExtension();
        repaint(); return;
    }
    if (overlay == OV_NONE)
        for (int i = 0; i < (int) rowsShown.size(); ++i) if (rowHeadR[(size_t) i].contains (p))
        {   // sul nome di uno strumento: .mid = il suo pattern, audio = il suo suono
            const int ln = laneOfInstr (rowsShown[(size_t) i]); if (ln < 0) break;
            if (fl.hasFileExtension ("mid;midi")) { if (proc.importLane (ln, fl)) info = U ("Pattern caricato in ") + laneName (ln) + "."; }
            else if (proc.loadLaneFile (ln, fl)) info = U ("Suono caricato in ") + laneName (ln) + ".";
            repaint(); return;
        }
    openAnalysis (fl);
}
void Editor::paintDrop (juce::Graphics& g)
{
    const auto p = dropPos / scaler.s;
    if (overlay == OV_NONE && ! rowsShown.empty() && laneOfInstr (selInstr) < 0 && juce::Rectangle<float> (36, seqGridR.getY(), 1000, seqGridR.getHeight()).contains (p))
    {
        const int row = juce::jlimit (0, kDR - 1, (int) ((p.y - seqGridR.getY()) / seqPitch)); const auto r = seqRowR (row).withLeft (34).expanded (3, 2);
        g.setColour (rowCol (row).withAlpha (0.2f)); g.fillRoundedRectangle (r, 5); g.setColour (rowCol (row)); g.drawRoundedRectangle (r, 5, 2.0f);
        g.setFont (cap (7.5f)); g.setColour (K::ink); g.drawText (U ("RILASCIA: AUDIO = SUONO DI ") + rowName (row) + U ("  |  .MID = TUTTA LA BATTERIA"), r.withTrimmedLeft (230), juce::Justification::centred);
        return;
    }
    if (overlay == OV_NONE)
        for (int i = 0; i < (int) rowsShown.size(); ++i) if (rowHeadR[(size_t) i].contains (p) && laneOfInstr (rowsShown[(size_t) i]) >= 0)
        {
            const auto r = rowHeadR[(size_t) i].expanded (3); const auto c = instrCol (rowsShown[(size_t) i]);
            g.setColour (c.withAlpha (0.2f)); g.fillRoundedRectangle (r, 6); g.setColour (c); g.drawRoundedRectangle (r, 6, 2.0f);
            g.setFont (cap (7.5f)); g.setColour (K::ink); g.drawText (U ("RILASCIA: .MID = PATTERN  |  AUDIO = SUONO"), juce::Rectangle<float> (r.getRight() + 10, r.getY(), 400, r.getHeight()), juce::Justification::centredLeft);
            return;
        }
    const juce::Rectangle<float> r (200, 140, 880, 420);
    g.setColour (K::bg0.withAlpha (0.86f)); g.fillRoundedRectangle (r, 14);
    juce::Path border; border.addRoundedRectangle (r.reduced (10), 12); juce::Path dashed; const float dl[2] = { 10, 7 };
    juce::PathStrokeType (2.0f).createDashedStroke (dashed, border, dl, 2); g.setColour (K::cyan); g.fillPath (dashed);
    g.setFont (big (22.0f)); g.setColour (K::cyan); g.drawText (U ("RILASCIA QUI"), r.withTrimmedBottom (60), juce::Justification::centred);
    g.setFont (f (11.0f)); g.setColour (K::ink);
    g.drawText (U ("Ascolto il file (MIDI o audio): tonalita', tempo, giro, melodia, accenti. Poi scegli come usarlo."), r.withTrimmedTop (60), juce::Justification::centred);
    g.setFont (f (9.0f)); g.setColour (K::sub);
    g.drawText (U ("sul nome di uno strumento invece lo carica li' (pattern o suono)"), r.withTrimmedTop (110), juce::Justification::centred);
}
void Editor::timerCallback()
{
    if (bgTheme != skin::cur() && bgTheme >= 0) { skin::apply(); bg = {}; repaint(); }
    for (auto* k : knobs) if (k->animate()) k->repaint();
    if (flash > 0) --flash; if (flashIdea > 0) --flashIdea;
    if (pendingU && (pendingTicks -= 1) % 3 == 0)
    {   // qualcosa e' cambiato dall'ultimo clic: lo metto nella pila di ANNULLA
        if (stateHash (capture()) != stateHash (*pendingU)) { undoSt.push_back (std::move (*pendingU)); if (undoSt.size() > 80) undoSt.erase (undoSt.begin()); redoSt.clear(); pendingU.reset(); }
        else if (pendingTicks <= 0) pendingU.reset();
    }
    if (proc.anOpen && overlay != OV_FILE)
    {   // il MIDI catturato e' pronto
        anGroove = proc.an.groove >= 0 ? proc.an.groove : proc.groove >= 0 ? proc.groove : jpg::styleIndex ("Trap");
        fileAsIs = 1; fileBuildAll = 1; filePick.fill (false); overlay = OV_FILE; tipsOpen = false;
    }
    repaint();
}

// ======================================================================================== modifica delle note
void Editor::openEditor (int lane)
{
    editLane = lane; edNotes = viewSnap()->lane[(size_t) lane]; sel.clear(); edMode = 0; edChanged = false; edRange();
    if (isShowing()) grabKeyboardFocus();
}
void Editor::closeEditor() { sel.clear(); repaint(); }
void Editor::edRange()
{
    if (isDrum (editLane)) { edLo = 34; edHi = 52; return; }
    int lo = 127, hi = 0; for (auto& n : edNotes) { lo = juce::jmin (lo, n.note); hi = juce::jmax (hi, n.note); }
    if (lo > hi) { lo = editLane == BASS ? 28 : 55; hi = lo + 24; }
    lo -= 4; hi += 4; while (hi - lo < 24) { --lo; ++hi; }
    edLo = juce::jlimit (0, 100, lo); edHi = juce::jlimit (edLo + 12, 127, hi);
}
void Editor::edCommit()
{
    const int l = editLane; auto v = edNotes;
    editLanes ({ l }, [l, v] (Snap& s) { s.lane[(size_t) l] = v; });
    proc.remember(); edChanged = false;
}
int Editor::edNoteAt (juce::Point<float> p, bool& edge) const
{
    edge = false;
    for (int i = (int) edNotes.size() - 1; i >= 0; --i)
    {
        const auto& n = edNotes[(size_t) i];
        juce::Rectangle<float> r (edX (n.t), edY (n.note), juce::jmax (4.0f, edX (n.t + n.len) - edX (n.t)), edRowH());
        if (r.expanded (1, 1).contains (p)) { edge = p.x > r.getRight() - juce::jmin (6.0f, r.getWidth() * 0.4f); return i; }
    }
    return -1;
}
void Editor::paintEditor (juce::Graphics& g)
{
    auto S = viewSnap(); const auto c = laneCol (editLane); const float kx = edGridR.getX() - 44;
    const auto G = edGridR; const float rh = edRowH();
    // tastiera e righe
    for (int p = edLo; p <= edHi; ++p)
    {
        const float y = edY (p); const int pc = p % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        const bool sc = ! isDrum (editLane) && inScaleOf (*S, p);
        g.setColour (sc ? c.withAlpha (0.07f) : K::hi.withAlpha (black ? 0.0f : 0.02f)); g.fillRect (G.getX(), y, G.getWidth(), rh);
        g.setColour (black ? K::lo.withAlpha (0.6f) : K::hi.withAlpha (0.55f)); g.fillRect (kx, y + 0.5f, 40.0f, rh - 1);
        if (pc == 0 || rh > 11 || (isDrum (editLane) && (p == 36 || p == 38 || p == 42 || p == 46)))
        {
            static const char* nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            juce::String lab = isDrum (editLane) ? (p == 36 ? "KICK" : p == 38 ? "SNR" : p == 37 ? "RIM" : p == 39 ? "CLAP" : p == 42 ? "HAT" : p == 46 ? "OHAT" : p == 75 ? "CLV" : juce::String (p))
                                                 : juce::String (nn[pc]) + juce::String (p / 12 - 2);
            g.setFont (num (juce::jmin (8.0f, rh * 0.8f))); g.setColour (black ? K::sub : K::bg0); g.drawText (lab, juce::Rectangle<float> (kx + 2, y, 36, rh), juce::Justification::centredRight);
        }
    }
    for (int s = 0; s <= BARS * BPB * 4; ++s)
    {
        const float x = edX (s * 0.25f); const bool bar = s % 16 == 0, beat = s % 4 == 0;
        g.setColour (K::hi.withAlpha (bar ? 0.22f : beat ? 0.09f : 0.03f)); g.fillRect (x, G.getY(), bar ? 1.4f : 1.0f, G.getHeight());
        if (bar && s < BARS * BPB * 4) { g.setFont (num (8.0f)); g.setColour (K::faint); g.drawText (juce::String (s / 16 + 1), juce::Rectangle<float> (x + 3, G.getY() - 13, 30, 11), juce::Justification::centredLeft); }
    }
    // note
    for (int i = 0; i < (int) edNotes.size(); ++i)
    {
        const auto& n = edNotes[(size_t) i]; const bool s = std::find (sel.begin(), sel.end(), i) != sel.end();
        juce::Rectangle<float> r (edX (n.t), edY (n.note) + 1, juce::jmax (3.0f, edX (n.t + n.len) - edX (n.t) - 1), juce::jmax (2.0f, rh - 2));
        g.setColour (c.withAlpha (0.35f + 0.6f * n.vel / 127.0f)); g.fillRoundedRectangle (r, 2);
        if (s) { g.setColour (K::ink); g.drawRoundedRectangle (r.expanded (0.5f), 2, 1.4f); }
        const bool out = ! isDrum (editLane) && ! inScaleOf (*S, n.note);
        if (out) { g.setColour (K::red); g.fillRect (r.getX(), r.getY(), 2.0f, r.getHeight()); }
    }
    if (edMode == 3) { g.setColour (K::ink.withAlpha (0.12f)); g.fillRect (band); g.setColour (K::ink.withAlpha (0.5f)); g.drawRect (band, 1.0f); }
    if (proc.uiPlaying.load()) { const float x = edX ((float) std::fmod (proc.uiPpq.load(), (double) BARS * BPB)); g.setColour (K::ink.withAlpha (0.7f)); g.fillRect (x, G.getY(), 1.5f, G.getHeight()); }
    g.setFont (f (7.0f)); g.setColour (K::faint);
    g.drawText (U ("trascina = sposta  |  bordo destro = allunga  |  doppio clic = aggiungi  |  alt+clic = togli  |  shift = di ottava  |  cmd+A = tutte"),
                juce::Rectangle<float> (edGridR.getX(), edGridR.getBottom() + 2, 900, 12), juce::Justification::centredLeft);
}
void Editor::edMouseDown (const juce::MouseEvent& e, juce::Point<float> p)
{
    auto pick = [this] (std::function<void()> fn) { proc.remember(); fn(); edRange(); edCommit(); repaint(); };
    if (pOctDnR.contains (p) || pOctUpR.contains (p))
    {
        if (isDrum (editLane)) return;
        const int d = pOctUpR.contains (p) ? 12 : -12;
        pick ([this, d] { for (int i = 0; i < (int) edNotes.size(); ++i) if (sel.empty() || std::find (sel.begin(), sel.end(), i) != sel.end()) edNotes[(size_t) i].note = juce::jlimit (12, 115, edNotes[(size_t) i].note + d); });
        return;
    }
    if (pGridChipR.contains (p)) { edGrid = edGrid > 0.4f ? 0.25f : edGrid > 0.2f ? 1.0f / 6.0f : edGrid > 0.15f ? 0.125f : 0.5f; repaint(); return; }
    if (pScaleR.contains (p)) { edScale = ! edScale; repaint(); return; }
    if (pDelR.contains (p))
    {
        if (sel.empty()) return;
        pick ([this] { std::vector<Note> o; for (int i = 0; i < (int) edNotes.size(); ++i) if (std::find (sel.begin(), sel.end(), i) == sel.end()) o.push_back (edNotes[(size_t) i]); edNotes = o; sel.clear(); });
        return;
    }
    if (! edGridR.expanded (0, 2).contains (p)) return;
    bool edge = false; const int hit = edNoteAt (p, edge);
    const auto S = viewSnap();
    if (hit >= 0 && (e.mods.isAltDown() || e.mods.isPopupMenu()))
    {   // togli
        pick ([this, hit] { edNotes.erase (edNotes.begin() + hit); sel.clear(); });
        return;
    }
    if (hit < 0 && e.getNumberOfClicks() > 1)
    {   // aggiungi
        const float t = juce::jlimit (0.0f, BARS * BPB - edGrid, std::floor (((p.x - edGridR.getX()) / edGridR.getWidth() * BARS * BPB) / edGrid) * edGrid);
        int n = juce::jlimit (edLo, edHi, edLo + (int) std::floor ((edGridR.getBottom() - p.y) / edRowH()));
        if (edScale && ! isDrum (editLane)) n = snapScale (*S, n, 0);
        const float len = isDrum (editLane) ? 0.2f : juce::jmax (edGrid, 0.5f);
        pick ([this, t, len, n] { edNotes.push_back ({ t, len, n, 96 }); sel = { (int) edNotes.size() - 1 }; });
        return;
    }
    if (hit >= 0)
    {
        if (std::find (sel.begin(), sel.end(), hit) == sel.end()) { if (! e.mods.isShiftDown() && ! e.mods.isCommandDown()) sel.clear(); sel.push_back (hit); }
        edMode = edge ? 2 : 1; edHit = hit; edDown = p; edOrig = edNotes; proc.remember();
        // anteprima della nota
        repaint(); return;
    }
    // area vuota: selezione a rettangolo
    if (! e.mods.isShiftDown()) sel.clear();
    edMode = 3; edDown = p; band = { p, p }; repaint();
}
void Editor::edMouseDrag (const juce::MouseEvent& e, juce::Point<float> p)
{
    if (edMode == 3)
    {
        band = juce::Rectangle<float> (edDown, p);
        sel.clear();
        for (int i = 0; i < (int) edNotes.size(); ++i) { const auto& n = edNotes[(size_t) i]; juce::Rectangle<float> r (edX (n.t), edY (n.note), juce::jmax (3.0f, edX (n.t + n.len) - edX (n.t)), edRowH()); if (band.intersects (r)) sel.push_back (i); }
        repaint(); return;
    }
    if (edMode != 1 && edMode != 2) return;
    const auto S = viewSnap(); const float beatW = edGridR.getWidth() / (BARS * BPB);
    const float dt = std::round ((p.x - edDown.x) / beatW / edGrid) * edGrid;
    int dp = (int) std::round ((edDown.y - p.y) / edRowH());
    if (e.mods.isShiftDown() && ! isDrum (editLane)) dp = (int) std::round (dp / 12.0f) * 12;   // di ottava
    edNotes = edOrig;
    for (int i : sel)
    {
        if (i < 0 || i >= (int) edNotes.size()) continue;
        auto& n = edNotes[(size_t) i]; const auto& o = edOrig[(size_t) i];
        if (edMode == 1)
        {
            n.t = juce::jlimit (0.0f, BARS * BPB - 0.05f, o.t + dt);
            int np = juce::jlimit (0, 127, o.note + dp);
            if (edScale && ! isDrum (editLane) && ! e.mods.isShiftDown() && dp != 0) np = snapScale (*S, np, dp);
            n.note = np;
            n.len = juce::jmin (o.len, BARS * BPB - n.t);
        }
        else n.len = juce::jlimit (0.03f, BARS * BPB - o.t, o.len + dt);
    }
    edChanged = true; repaint();
}
void Editor::edMouseUp (juce::Point<float>)
{
    if ((edMode == 1 || edMode == 2) && edChanged) { edCommit(); edRange(); }
    edMode = 0; repaint();
}
bool Editor::editKey (const juce::KeyPress& k)
{
    const auto S = viewSnap();
    if (k == juce::KeyPress::escapeKey) { closeEditor(); return true; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'z' || k.getKeyCode() == 'Z'))
    { proc.histStep (k.getModifiers().isShiftDown() ? 1 : -1); edNotes = viewSnap()->lane[(size_t) editLane]; sel.clear(); edRange(); repaint(); return true; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'a' || k.getKeyCode() == 'A')) { sel.clear(); for (int i = 0; i < (int) edNotes.size(); ++i) sel.push_back (i); repaint(); return true; }
    if (sel.empty()) return false;
    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey)
    {
        proc.remember(); std::vector<Note> o; for (int i = 0; i < (int) edNotes.size(); ++i) if (std::find (sel.begin(), sel.end(), i) == sel.end()) o.push_back (edNotes[(size_t) i]);
        edNotes = o; sel.clear(); edCommit(); repaint(); return true;
    }
    if ((k.getKeyCode() == juce::KeyPress::upKey || k.getKeyCode() == juce::KeyPress::downKey) && ! isDrum (editLane))
    {
        const int dir = k.getKeyCode() == juce::KeyPress::upKey ? 1 : -1; proc.remember();
        for (int i : sel)
        {
            auto& n = edNotes[(size_t) i].note;
            if (k.getModifiers().isShiftDown()) n += 12 * dir;
            else if (edScale) { int m = n + dir; while (! inScaleOf (*S, m) && std::abs (m - n) < 3) m += dir; n = m; }
            else n += dir;
            n = juce::jlimit (0, 127, n);
        }
        edRange(); edCommit(); repaint(); return true;
    }
    if (k.getKeyCode() == juce::KeyPress::leftKey || k.getKeyCode() == juce::KeyPress::rightKey)
    {
        const float d = (k.getKeyCode() == juce::KeyPress::rightKey ? 1.0f : -1.0f) * edGrid; proc.remember();
        for (int i : sel) edNotes[(size_t) i].t = juce::jlimit (0.0f, BARS * BPB - 0.05f, edNotes[(size_t) i].t + d);
        edCommit(); repaint(); return true;
    }
    return false;
}
// ======================================================================================== sequencer: passi
juce::Colour Editor::rowCol (int r)
{
    static const juce::Colour* c[kDR] = { &K::amber, &K::red, &K::pink, &K::violet, &K::cyan, &K::blue, &K::mint, &K::sub };
    return *c[juce::jlimit (0, kDR - 1, r)];
}
std::vector<int> Editor::stepNotes (const Snap& S, int row, int st) const
{
    std::vector<int> o; const int l = rowLane (row); const float t0 = st * 0.25f;
    const auto& v = S.lane[(size_t) l];
    for (int i = 0; i < (int) v.size(); ++i) if (drumRowOf (l, v[(size_t) i].note) == row && v[(size_t) i].t >= t0 - 0.06f && v[(size_t) i].t < t0 + 0.19f) o.push_back (i);
    return o;
}
void Editor::setStep (int row, int st, bool on, int vel)
{
    const int l = rowLane (row), note = rowNote (row); const float t0 = st * 0.25f, len = juce::jmin (rowLen (row), BARS * BPB - t0 - 0.01f);
    editLanes ({ l }, [=] (Snap& s)
    {
        auto& v = s.lane[(size_t) l];
        v.erase (std::remove_if (v.begin(), v.end(), [&] (const Note& n) { return drumRowOf (l, n.note) == row && n.t >= t0 - 0.06f && n.t < t0 + 0.19f; }), v.end());
        if (on) v.push_back ({ t0, len, note, juce::jlimit (1, 127, vel) });
    });
    seqChanged = true;
}
void Editor::setStepVel (int row, int st, int vel)
{
    const int l = rowLane (row); const float t0 = st * 0.25f;
    editLanes ({ l }, [=] (Snap& s) { for (auto& n : s.lane[(size_t) l]) if (drumRowOf (l, n.note) == row && n.t >= t0 - 0.06f && n.t < t0 + 0.19f) n.vel = juce::jlimit (1, 127, vel); });
    seqChanged = true;
}
void Editor::seqMouseDrag (juce::Point<float> p)
{
    const int i = juce::jlimit (0, 31, (int) ((p.x - seqGridR.getX()) / (seqGridR.getWidth() / 32.0f)));
    if (seqMode == 2)
    {
        if (std::abs (p.y - seqDown.y) > 4 && i == seqStepI) seqMode = 3;
        else if (i != seqStepI) { setStep (seqRow, seqPage * 32 + seqStepI, false, 0); seqMode = 4; }
    }
    if (seqMode == 3) { const int vel = juce::jlimit (1, 127, seqStartVel + (int) ((seqDown.y - p.y) * 2.0f)); setStepVel (seqRow, seqPage * 32 + seqStepI, vel); info = U ("Velocity ") + juce::String (vel); }
    else if ((seqMode == 1 || seqMode == 4) && i != seqLast)
    {
        const int a = juce::jmin (i, seqLast), b = juce::jmax (i, seqLast);
        for (int k = a; k <= b; ++k) { const auto idx = stepNotes (*viewSnap(), seqRow, seqPage * 32 + k); if (seqMode == 1 && idx.empty()) setStep (seqRow, seqPage * 32 + k, true, 100); if (seqMode == 4 && ! idx.empty()) setStep (seqRow, seqPage * 32 + k, false, 0); }
        seqLast = i;
    }
    repaint();
}
void Editor::seqMouseUp()
{
    if (seqMode == 2) setStep (seqRow, seqPage * 32 + seqStepI, false, 0);
    if (seqChanged) proc.remember();
    seqMode = 0; seqRow = -1; repaint();
}
void Editor::stepMenu (int row, int st)
{
    juce::PopupMenu m; m.addSectionHeader (juce::String (rowName (row)) + U ("  -  battuta ") + juce::String (st / 16 + 1) + U (", passo ") + juce::String (st % 16 + 1));
    m.addItem (1, U ("Fantasma (piano)")); m.addItem (2, U ("Normale")); m.addItem (3, U ("Accento (forte)")); m.addSeparator();
    m.addItem (10, U ("Roll da 2 (1/32)")); m.addItem (11, U ("Roll da 3 (terzine)")); m.addItem (12, U ("Roll da 4 (1/64)")); m.addItem (13, U ("Roll da 6 (terzine veloci)")); m.addSeparator();
    m.addItem (20, U ("Togli"));
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (rowCol (row)), [sp, row, st] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; P.remember();
        if (r <= 3) { if (sp->stepNotes (*sp->viewSnap(), row, st).empty()) sp->setStep (row, st, true, 100); sp->setStepVel (row, st, r == 1 ? 50 : r == 2 ? 100 : 125); }
        else if (r >= 10 && r <= 13)
        {
            const int k = r == 10 ? 2 : r == 11 ? 3 : r == 12 ? 4 : 6; const int l = rowLane (row), note = rowNote (row); const float t0 = st * 0.25f;
            sp->setStep (row, st, false, 0);
            sp->editLanes ({ l }, [=] (Snap& s) { for (int j = 0; j < k; ++j) s.lane[(size_t) l].push_back ({ t0 + j * 0.25f / k, 0.2f / k, note, juce::jlimit (1, 127, 60 + j * (60 / k)) }); });
        }
        else if (r == 20) sp->setStep (row, st, false, 0);
        P.remember(); sp->repaint();
    });
}
void Editor::rowSoundMenu (int row)
{
    const auto ds = proc.drumSounds(); const auto& s = (*ds)[(size_t) row]; const int sl = rowSynthLane (row);
    juce::PopupMenu m, lv;
    m.addSectionHeader (juce::String (rowName (row)) + U (": suono"));
    m.addItem (30, U ("Suono della corsia ") + laneName (rowLane (row)) + U (" (come prima)"), true, s.kind < 0);
    for (int v = 0; v < synthCount (sl); ++v) m.addItem (1 + v, U ("Synth: ") + synthName (sl, v), true, s.kind == 0 && s.synth == v);
    if (cyTrack (sl) >= 0) m.addItem (31, U ("Cyber casuale (motore di Overclock)"), true, s.kind == 1);
    const auto pool = proc.rowPool (row);
    m.addItem (32, U ("Dai tuoi campioni, a caso  (") + juce::String ((int) pool.size()) + ")", ! pool.empty(), s.kind == 2 && s.folder.isEmpty());
    m.addItem (33, U ("Scegli un file..."));
    m.addItem (34, U ("Scegli una cartella per questa riga..."));
    if (s.folder.isNotEmpty()) m.addItem (35, U ("Togli la cartella  (") + juce::File (s.folder).getFileName() + ")");
    m.addSeparator();
    for (int k = 0; k < 7; ++k) { const int db = -12 + k * 3; lv.addItem (60 + k, (db > 0 ? "+" : "") + juce::String (db) + " dB", true, std::abs (s.gainDb - (float) db) < 0.5f); }
    m.addSubMenu ("Livello", lv);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (rowCol (row)), [sp, row] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; LaneSound s2 = (*P.drumSounds())[(size_t) row]; const int sl2 = rowSynthLane (row);
        if (r <= 10) { s2.kind = 0; s2.synth = r - 1; s2.smp = nullptr; P.setDrumSound (row, s2); }
        else if (r == 30) { s2.kind = -1; s2.smp = nullptr; s2.folder = {}; P.setDrumSound (row, s2); }
        else if (r == 31)
        {
            s2.kind = 1; s2.desc = joc::randomDesc (cyTrack (sl2), P.rng); s2.smp = joc::makeCyber (s2.desc);
            if (s2.smp) { const float pk = s2.smp->buf.getMagnitude (0, s2.smp->buf.getNumSamples()); if (pk > 1e-4f) s2.smp->buf.applyGain (0.5f / pk); }
            P.setDrumSound (row, s2);
        }
        else if (r == 32) { auto pool2 = P.rowPool (row); for (int k = 0; k < 6 && ! pool2.empty(); ++k) if (P.loadRowFile (row, pool2[(size_t) P.rng.nextInt ((int) pool2.size())])) break; }
        else if (r == 33 || r == 34)
        {
            sp->chooser = std::make_unique<juce::FileChooser> (juce::String (rowName (row)), juce::File (s2.folder), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
            const int flags = juce::FileBrowserComponent::openMode | (r == 33 ? juce::FileBrowserComponent::canSelectFiles : juce::FileBrowserComponent::canSelectDirectories);
            sp->chooser->launchAsync (flags, [sp, row, r] (const juce::FileChooser& fc)
            {
                if (sp == nullptr) return; auto& Q = sp->proc; const auto f = fc.getResult();
                if (r == 33 && f.existsAsFile()) Q.loadRowFile (row, f);
                if (r == 34 && f.isDirectory())
                {
                    LaneSound t = (*Q.drumSounds())[(size_t) row]; t.folder = f.getFullPathName(); Q.setDrumSound (row, t);
                    auto v = f.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
                    std::sort (v.begin(), v.end(), [] (const juce::File& a, const juce::File& b) { return a.getFullPathName().compareNatural (b.getFullPathName()) < 0; });
                    if (! v.isEmpty() && Q.loadRowFile (row, v[0])) { auto t2 = (*Q.drumSounds())[(size_t) row]; t2.folder = f.getFullPathName(); Q.setDrumSound (row, t2); }
                    sp->info = juce::String (rowName (row)) + ": " + juce::String (v.size()) + U (" suoni nella cartella, le frecce li scorrono.");
                }
                sp->repaint();
            });
            return;
        }
        else if (r == 35) { s2.folder = {}; P.setDrumSound (row, s2); }
        else if (r >= 60 && r < 67) { s2.gainDb = (float) (-12 + (r - 60) * 3); if (s2.kind < 0) { s2 = (*P.sounds())[(size_t) rowLane (row)]; s2.gainDb = (float) (-12 + (r - 60) * 3); } P.setDrumSound (row, s2); }
        sp->repaint();
    });
}

// ======================================================================================== varianti (ascolta, scegli, trascina) e consigli
void Editor::openVariants (int lane)
{
    tipsOpen = false; overlay = OV_NONE;
    proc.makeVariants (lane, 8); proc.auditionVariant (0);
    info = {}; repaint();
}
void Editor::paintVariants (juce::Graphics& g)
{
    auto& V = proc.vars; const int lane = V.lane; const auto c = lane == -4 ? groupCol (G_DRUM) : laneCol (lane);
    g.setColour (K::bg0); g.fillRoundedRectangle (edR, 14); panel (g, edR, c, true);
    g.setFont (cap (9.5f)); g.setColour (c);
    g.drawText (U ("VARIANTI  //  ") + (lane == -4 ? U ("BATTERIA") : juce::String (laneName (lane))), juce::Rectangle<float> (42, 164, 300, 18), juce::Justification::centredLeft);
    g.setFont (f (8.0f)); g.setColour (K::sub);
    g.drawText (U ("clic = ascolta (suona subito nel beat)  |  frecce su/giu' = la prossima  |  trascina una riga = nella DAW  |  invio = tieni"), juce::Rectangle<float> (300, 164, 590, 18), juce::Justification::centredRight);
    // carattere della melodia
    charR.clear(); float y = 190;
    if (lane == MEL)
    {
        g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("CARATTERE"), juce::Rectangle<float> (42, y, 70, 20), juce::Justification::centredLeft);
        for (int k = -1; k < kMelChars; ++k) { juce::Rectangle<float> r (112 + (k + 1) * 97.0f, y, 93, 20); charR.push_back (r); chip (g, r, melCharName (k), proc.melCharSel == k, c, 6.5f); }
        y += 28;
    }
    // righe: originale + varianti
    varRowR.clear(); const int n = (int) V.v.size(); const float rh = juce::jmin (40.0f, (604.0f - y) / (n + 1));
    auto drawRow = [&] (int i, juce::Rectangle<float> r)
    {
        const bool cur = V.cur == i; const auto& lanes = i < 0 ? V.orig : V.v[(size_t) i];
        g.setColour (cur ? c.withAlpha (0.18f) : K::hi.withAlpha (0.035f)); g.fillRoundedRectangle (r, 6);
        if (cur) { g.setColour (c); g.fillRoundedRectangle (r.withWidth (3).reduced (0, 4), 1.5f); }
        g.setFont (num (9.0f)); g.setColour (cur ? K::ink : K::sub); g.drawText (i < 0 ? U ("0") : juce::String (i + 1), r.withWidth (30), juce::Justification::centred);
        g.setFont (f (9.0f, cur ? 1 : 0)); g.setColour (cur ? K::ink : K::sub);
        g.drawText (i < 0 ? U ("ORIGINALE") : V.label[i], juce::Rectangle<float> (r.getX() + 32, r.getY(), 200, r.getHeight()), juce::Justification::centredLeft, true);
        // anteprima delle note
        const auto pr = juce::Rectangle<float> (r.getX() + 240, r.getY() + 4, r.getWidth() - 250, r.getHeight() - 8);
        g.setColour (K::lo.withAlpha (0.35f)); g.fillRoundedRectangle (pr, 4);
        int lo = 127, hi = 0; for (int l = 0; l < NL; ++l) if (lane == -4 ? l <= PERC : l == lane) for (auto& x : lanes[(size_t) l]) { lo = juce::jmin (lo, x.note); hi = juce::jmax (hi, x.note); }
        for (int l = 0; l < NL; ++l) if (lane == -4 ? l <= PERC : l == lane)
            for (auto& x : lanes[(size_t) l])
            {
                const float xx = pr.getX() + pr.getWidth() * x.t / (BARS * BPB), w = juce::jmax (1.5f, pr.getWidth() * x.len / (BARS * BPB));
                const float yy = lane == -4 ? pr.getY() + (pr.getHeight() - 3) * (1.0f - (PERC - l) / 3.0f) : (hi > lo ? pr.getBottom() - 3 - (pr.getHeight() - 5) * (x.note - lo) / (float) (hi - lo) : pr.getCentreY());
                g.setColour ((lane == -4 ? laneCol (l) : c).withAlpha (0.35f + 0.6f * x.vel / 127.0f)); g.fillRect (xx, yy, w, 2.5f);
            }
        for (int b = 1; b < BARS; ++b) { g.setColour (K::hi.withAlpha (b % 4 == 0 ? 0.16f : 0.06f)); g.fillRect (pr.getX() + pr.getWidth() * b / BARS, pr.getY(), 1.0f, pr.getHeight()); }
    };
    for (int i = -1; i < n; ++i) { juce::Rectangle<float> r (42, y, 846, rh - 3); varRowR.push_back (r); drawRow (i, r); y += rh; }
    varKeepR = { 42, 622, 180, 30 }; varMoreR = { 228, 622, 150, 30 }; varCancelR = { 790, 622, 100, 30 };
    chip (g, varKeepR, U ("TIENI QUESTA"), true, K::mint, 9.0f);
    chip (g, varMoreR, U ("ALTRE 8"), false, c, 8.5f);
    chip (g, varCancelR, U ("ANNULLA"), false, K::sub, 8.5f);
}
bool Editor::varMouseDown (const juce::MouseEvent&, juce::Point<float> p)
{
    auto& V = proc.vars; varDragRow = -1;
    if (varKeepR.contains (p)) { proc.keepVariant(); info = U ("Variante tenuta (< per tornare indietro)."); repaint(); return true; }
    if (varCancelR.contains (p)) { proc.cancelVariants(); repaint(); return true; }
    if (varMoreR.contains (p)) { const int lane = V.lane; proc.makeVariants (lane, 8, false); proc.auditionVariant (0); repaint(); return true; }
    for (int k = 0; k < (int) charR.size(); ++k) if (charR[(size_t) k].contains (p)) { proc.melCharSel = k - 1; proc.makeVariants (MEL, 8, false); proc.auditionVariant (0); repaint(); return true; }
    for (int i = 0; i < (int) varRowR.size(); ++i) if (varRowR[(size_t) i].contains (p)) { proc.auditionVariant (i - 1); varDragRow = i - 1; repaint(); return true; }
    return true;
}
void Editor::paintTips (juce::Graphics& g)
{
    g.setColour (K::bg0); g.fillRoundedRectangle (edR, 14); panel (g, edR, K::amber, true);
    g.setFont (cap (9.5f)); g.setColour (K::amber); g.drawText (U ("CONSIGLI  //  su quello che sta suonando"), juce::Rectangle<float> (42, 164, 500, 18), juce::Justification::centredLeft);
    tipBtnR.clear(); float y = 196;
    if (tipList.empty()) { g.setFont (f (10.0f)); g.setColour (K::sub); g.drawText (U ("Niente da segnalare: suona equilibrato."), juce::Rectangle<float> (42, y, 800, 24), juce::Justification::centredLeft); }
    for (auto& t : tipList)
    {
        if (y > 600) break;
        juce::Rectangle<float> r (42, y, 846, 38);
        g.setColour (K::hi.withAlpha (0.04f)); g.fillRoundedRectangle (r, 6);
        g.setColour (K::amber); g.fillEllipse (r.getX() + 10, r.getCentreY() - 3, 6, 6);
        g.setFont (f (9.5f)); g.setColour (K::ink); g.drawFittedText (t.text, juce::Rectangle<int> ((int) r.getX() + 26, (int) r.getY(), 620, (int) r.getHeight()), juce::Justification::centredLeft, 2);
        juce::Rectangle<float> b (r.getRight() - 196, r.getY() + 6, 188, 26);
        if (t.action != 0) chip (g, b, t.button, false, K::amber, 7.5f);
        tipBtnR.push_back (t.action != 0 ? b : juce::Rectangle<float>());
        y += 44;
    }
    varCancelR = { 790, 622, 100, 30 }; chip (g, varCancelR, "CHIUDI", false, K::sub, 8.5f);
}
bool Editor::tipsMouseDown (juce::Point<float> p)
{
    if (varCancelR.contains (p)) { tipsOpen = false; repaint(); return true; }
    for (int i = 0; i < (int) tipBtnR.size() && i < (int) tipList.size(); ++i)
        if (tipBtnR[(size_t) i].contains (p))
        {
            const int a = tipList[(size_t) i].action;
            if (a == 6) { tipsOpen = false; openVariants (MEL); return true; }
            proc.doTip (a); tipList = proc.tips(); repaint(); return true;
        }
    return true;
}
}
