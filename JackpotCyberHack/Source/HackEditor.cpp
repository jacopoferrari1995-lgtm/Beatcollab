#include "HackEditor.h"

namespace jhack
{
using namespace ui;
juce::Colour ui::exColour (int e)
{
    static const juce::Colour c[kExploits] = { DIM, MAG, AMBER, CYAN, juce::Colour (0xffff5a3a), juce::Colour (0xff9c6bff), juce::Colour (0xffff3a5e), GREEN, juce::Colour (0xff4ab8ff) };
    return c[juce::jlimit (0, kExploits - 1, e)];
}
namespace
{
void text (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centred)
{ g.setFont (f); g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f); }
void glowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, float on, juce::Justification j = juce::Justification::centred)
{
    g.setFont (f);
    for (int i = 3; i >= 1 && on > 0.01f; --i) { g.setColour (c.withAlpha (0.09f * on)); for (int a = 0; a < 8; ++a) g.drawFittedText (t, r.translated (std::cos (a * 0.785f) * i * 1.3f, std::sin (a * 0.785f) * i * 1.3f).toNearestInt(), j, 1, 0.6f); }
    g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f);
}
const juce::Rectangle<float> SCREEN { 30, 80, 818, 612 }, LOG { 44, 424, 790, 140 }, PAL { 876, 64, 290, 642 };
juce::Rectangle<float> nodeRect (int i) { return { 44 + (i % 8) * 100.0f, 156 + (i / 8) * 128.0f, 92, 106 }; }
juce::Rectangle<float> exRect (int e) { return { PAL.getX() + 14, PAL.getY() + 52 + e * 40.0f, PAL.getWidth() - 28, 36 }; }
const juce::Rectangle<float> BRUTE { 44, 584, 300, 92 }, CLEAR { 356, 584, 150, 92 }, GRID { 518, 584, 150, 92 };
void icon (juce::Graphics& g, int e, juce::Point<float> c, float s, juce::Colour col)
{
    g.setColour (col); juce::Path p;
    switch (e)
    {
        case 1: for (int i = 0; i < 4; ++i) g.fillRect (c.x - s + i * s * 0.55f, c.y - s * 0.5f, s * 0.35f, s); break;
        case 2: p.addCentredArc (c.x, c.y, s * 0.8f, s * 0.8f, 0, 0.6f, 5.6f, true); g.strokePath (p, juce::PathStrokeType (2.0f)); g.fillEllipse (c.x + s * 0.4f - 3, c.y - s * 0.75f - 3, 6, 6); break;
        case 3: g.drawArrow ({ c.x + s, c.y, c.x - s, c.y }, 2.0f, 8, 8); break;
        case 4: for (int i = 0; i < 5; ++i) g.fillRect (c.x - s + i * s * 0.45f, c.y + s * 0.6f - (i % 2 ? s * 1.2f : s * 0.5f), s * 0.38f, (i % 2 ? s * 1.2f : s * 0.5f)); break;
        case 5: g.drawArrow ({ c.x, c.y - s, c.x, c.y + s }, 2.0f, 8, 8); break;
        case 6: p.startNewSubPath (c.x - s, c.y - s * 0.6f); p.quadraticTo (c.x, c.y - s * 0.6f, c.x + s, c.y + s * 0.8f); g.strokePath (p, juce::PathStrokeType (2.0f)); break;
        case 7: for (int i = 0; i < 4; ++i) g.fillRect (c.x - s + i * s * 0.5f, c.y - s * 0.6f, s * 0.25f, s * 1.2f); break;
        case 8: p.startNewSubPath (c.x - s, c.y - s * 0.4f); p.lineTo (c.x, c.y - s * 0.4f); p.quadraticTo (c.x + s * 0.4f, c.y - s * 0.4f, c.x + s, c.y + s * 0.8f); g.strokePath (p, juce::PathStrokeType (2.0f)); break;
        default: g.drawLine (c.x - s * 0.6f, c.y, c.x + s * 0.6f, c.y, 1.5f); break;
    }
}
}

// =============================================================================================== manopole: ghiera a segmenti verdi
Knob::Knob (Editor& e, const juce::String& id, juce::String l, std::function<juce::String (float)> fm)
    : ed (e), prm (e.P (id)), label (std::move (l)), fmt (std::move (fm))
{ setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
void Knob::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), v = prm->getValue(), a0 = -2.35f, a1 = 2.35f, av = a0 + (a1 - a0) * v;
    const bool hov = isMouseOverOrDragging();
    const juce::String t = fmt ? fmt (prm->convertFrom0to1 (v)) : prm->getCurrentValueAsText();
    const float lh = 18, vh = 20, S = juce::jmin (w - 26, h - lh - vh - 12), cx = w * 0.5f, cy = lh + 6 + S * 0.5f, R = S * 0.5f;
    text (g, "[" + label + "]", { -10, 0, w + 20, lh }, vt (19.0f), hov ? INK : GREEN);
    for (int i = 0; i < 24; ++i)
    {
        const float f = i / 23.0f, a = a0 + (a1 - a0) * f; const bool lit = f <= v + 1e-4f;
        juce::Path seg; seg.addCentredArc (cx, cy, R + 4, R + 4, 0, a - 0.05f, a + 0.05f, true);
        if (lit) { g.setColour (GREEN.withAlpha (0.25f)); g.strokePath (seg, juce::PathStrokeType (9.0f)); }
        g.setColour (lit ? GREEN : juce::Colour (0xff0d2418)); g.strokePath (seg, juce::PathStrokeType (4.0f));
    }
    g.setColour (juce::Colour (0xff04110a)); g.fillEllipse (cx - R + 3, cy - R + 3, R * 2 - 6, R * 2 - 6);
    g.setColour (GREEN.withAlpha (0.35f)); g.drawEllipse (cx - R + 3, cy - R + 3, R * 2 - 6, R * 2 - 6, 1.0f);
    g.setColour (GREEN); g.drawLine (cx, cy, cx + std::sin (av) * (R - 6), cy - std::cos (av) * (R - 6), 2.2f);
    text (g, t, { -10, h - vh, w + 20, vh }, vt (20.0f), hov ? juce::Colours::white : GREEN);
}
void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isAltDown() || e.mods.isCommandDown()) { prm->setValueNotifyingHost (prm->getDefaultValue()); return; }
    start = prm->getValue(); drag = true; prm->beginChangeGesture();
}
void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! drag) return;
    float nv = start - e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 220.0f);
    if (steps > 1) nv = std::round (nv * (steps - 1)) / (steps - 1);
    prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, nv)); repaint();
}
void Knob::mouseUp (const juce::MouseEvent&) { if (drag) prm->endChangeGesture(); drag = false; }
void Knob::mouseDoubleClick (const juce::MouseEvent&) { prm->setValueNotifyingHost (prm->getDefaultValue()); }
void Knob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wd)
{
    const float dy = wd.isReversed ? -wd.deltaY : wd.deltaY;
    prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, prm->getValue() + juce::jlimit (-0.05f, 0.05f, dy * 0.08f)));
}

// =============================================================================================== sfondo
void Editor::drawStatic (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0a0b0d));
    juce::Random r (1337);
    // il monitor: cornice di plastica scura, vetro verde
    {
        auto bz = juce::Rectangle<float> (14, 64, 850, 642);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (bz.translated (4, 6), 18);
        juce::ColourGradient pg (juce::Colour (0xff2a2c2e), bz.getX(), bz.getY(), juce::Colour (0xff121315), bz.getX(), bz.getBottom(), false); g.setGradientFill (pg); g.fillRoundedRectangle (bz, 18);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawRoundedRectangle (bz, 18, 1.2f);
        juce::ColourGradient sc (juce::Colour (0xff04140b), SCREEN.getCentreX(), SCREEN.getCentreY(), juce::Colour (0xff010402), SCREEN.getX(), SCREEN.getY(), true); g.setGradientFill (sc); g.fillRoundedRectangle (SCREEN, 14);
        text (g, "CYBERNET TERMINAL  MK-II", { bz.getX() + 20, bz.getBottom() - 16, 300, 12 }, mono (10.0f), juce::Colours::white.withAlpha (0.25f), juce::Justification::centredLeft);
        g.setColour (GREEN.withAlpha (0.7f)); g.fillEllipse (bz.getRight() - 26, bz.getBottom() - 14, 6, 6);
    }
    g.saveState(); g.reduceClipRegion (SCREEN.toNearestInt());
    // intestazione del terminale
    text (g, "root@cybernet:~# ./hack --target=audio --nodi=16 --sync=bpm", { SCREEN.getX() + 14, SCREEN.getY() + 10, 700, 24 }, vt (22.0f), GREEN, juce::Justification::centredLeft);
    text (g, "connessione stabilita'. scegli un exploit e viola i nodi.", { SCREEN.getX() + 14, SCREEN.getY() + 30, 700, 20 }, vt (18.0f), GREEN2, juce::Justification::centredLeft);
    // cavi di rete tra i nodi
    for (int i = 0; i < kSteps - 1; ++i)
    {
        const auto a = nodeRect (i), b = nodeRect (i + 1);
        if (i == 7) { juce::Path p; p.startNewSubPath (a.getCentreX(), a.getBottom()); p.cubicTo (a.getCentreX(), a.getBottom() + 14, b.getCentreX(), a.getBottom() + 6, b.getCentreX(), b.getY()); g.setColour (GREEN2.withAlpha (0.5f)); juce::Path d; juce::PathStrokeType (1.0f).createDashedStroke (d, p, std::array<float, 2> { 4.0f, 4.0f }.data(), 2); g.fillPath (d); }
        else { g.setColour (GREEN2.withAlpha (0.6f)); g.drawLine (a.getRight(), a.getCentreY(), b.getX(), b.getCentreY(), 1.2f); }
    }
    for (int i = 0; i < 4; ++i) { const auto nr = nodeRect (i * 4); text (g, "BATTITO " + juce::String (i + 1), { nr.getX(), nr.getY() - 17, 120, 14 }, vt (16.0f), GREEN2, juce::Justification::centredLeft); }
    // finestra log
    g.setColour (GREEN.withAlpha (0.25f)); g.drawRect (LOG, 1.0f); text (g, " LOG ", { LOG.getX() + 10, LOG.getY() - 9, 50, 16 }, vt (17.0f), GREEN, juce::Justification::centred);
    g.restoreState();
    // pannello degli exploit
    {
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (PAL.translated (4, 6), 12);
        juce::ColourGradient pg (juce::Colour (0xff15171a), PAL.getX(), PAL.getY(), juce::Colour (0xff08090a), PAL.getX(), PAL.getBottom(), false); g.setGradientFill (pg); g.fillRoundedRectangle (PAL, 12);
        g.setColour (GREEN.withAlpha (0.3f)); g.drawRoundedRectangle (PAL, 12, 1.0f);
        text (g, "> EXPLOIT", { PAL.getX() + 14, PAL.getY() + 12, 200, 26 }, vt (26.0f), GREEN, juce::Justification::centredLeft);
        g.setColour (GREEN.withAlpha (0.3f)); g.drawHorizontalLine ((int) PAL.getY() + 44, PAL.getX() + 12, PAL.getRight() - 12);
        g.setColour (GREEN.withAlpha (0.3f)); g.drawHorizontalLine ((int) PAL.getY() + 422, PAL.getX() + 12, PAL.getRight() - 12);
    }
    // barra in alto
    g.setColour (juce::Colour (0xff030504)); g.fillRect (0, 0, W, 56); g.setColour (GREEN.withAlpha (0.8f)); g.fillRect (0.0f, 55.0f, (float) W, 1.5f);
    glowText (g, "CYBER_HACK", { 20, 2, 300, 40 }, vt (40.0f), GREEN, 0.7f, juce::Justification::centredLeft);
    text (g, "JACKPOT CYBERNET  //  NODI DA VIOLARE", { 22, 38, 320, 14 }, mono (11.0f), MAG, juce::Justification::centredLeft);
    { auto pb = hotR[H_NAME].expanded (44, 4); g.setColour (juce::Colour (0xff020804)); g.fillRect (pb); g.setColour (GREEN.withAlpha (0.45f)); g.drawRect (pb, 1.0f); }
}

void Editor::drawLive (juce::Graphics& g)
{
    g.saveState(); g.reduceClipRegion (SCREEN.toNearestInt());
    // nodi
    for (int i = 0; i < kSteps; ++i)
    {
        auto nr = nodeRect (i); const int e = node (i); const auto c = exColour (e); const bool cur = i == step, hv = root.hot == H_NODE0 + i;
        const float f = hitFlash[(size_t) i];
        g.setColour (e != 0 ? c.withAlpha (0.12f + 0.3f * f) : (cur ? GREEN.withAlpha (0.1f) : juce::Colour (0xff031008))); g.fillRect (nr);
        g.setColour (cur ? juce::Colours::white : (e != 0 ? c : (hv ? GREEN : GREEN2.withAlpha (0.6f)))); g.drawRect (nr, cur ? 2.0f : 1.0f);
        if (e != 0) { g.setColour (c.withAlpha (0.5f)); for (float y = nr.getY() + 2; y < nr.getBottom(); y += 4) g.drawHorizontalLine ((int) y, nr.getX() + 1, nr.getX() + 6); }
        text (g, "0x" + juce::String::toHexString (i).paddedLeft ('0', 2).toUpperCase(), { nr.getX() + 6, nr.getY() + 4, 60, 18 }, vt (18.0f), cur ? juce::Colours::white : GREEN2, juce::Justification::centredLeft);
        icon (g, e, { nr.getCentreX(), nr.getY() + 50 }, 14, e != 0 ? c : GREEN2.withAlpha (0.6f));
        glowText (g, e != 0 ? exploitName (e) : "LIBERO", { nr.getX(), nr.getBottom() - 34, nr.getWidth(), 24 }, vt (e != 0 ? 22.0f : 18.0f), e != 0 ? c : GREEN2, e != 0 ? 0.3f + f * 0.7f : 0.0f);
        if (e != 0) text (g, "VIOLATO", { nr.getX(), nr.getBottom() - 14, nr.getWidth(), 12 }, mono (9.0f), c.withAlpha (0.7f));
    }
    // cursore di scansione sotto il nodo attivo
    if (step >= 0) { auto nr = nodeRect (step); g.setColour (juce::Colours::white); g.fillRect (nr.getX(), nr.getBottom() + 4, nr.getWidth(), 3.0f); }
    // log: l'ultima riga si scrive lettera per lettera
    {
        const int N = lines.size();
        for (int k = 0; k < N; ++k)
        {
            juce::String s = lines[k]; const bool last = k == N - 1;
            if (last) s = s.substring (0, typed) + ((tick / 8) % 2 ? "_" : " ");
            text (g, s, { LOG.getX() + 12, LOG.getY() + 10 + k * 19.0f, LOG.getWidth() - 24, 20 }, vt (19.0f), last ? GREEN : GREEN2.withAlpha (0.5f + 0.5f * k / juce::jmax (1, N)), juce::Justification::centredLeft);
        }
    }
    // pulsanti
    auto button = [&] (juce::Rectangle<float> r, const juce::String& t, const juce::String& sub, juce::Colour c, bool hv)
    {
        g.setColour (c.withAlpha (hv ? 0.25f : 0.12f)); g.fillRect (r); g.setColour (c); g.drawRect (r, hv ? 2.0f : 1.2f);
        glowText (g, t, r.withTrimmedBottom (30), vt (34.0f), hv ? juce::Colours::white : c, 0.5f);
        text (g, sub, r.withTrimmedTop (r.getHeight() - 32).reduced (6, 0), vt (16.0f), c.withAlpha (0.8f));
    };
    button (BRUTE, "BRUTE FORCE", "viola nodi a caso (densita' qui accanto)", MAG, root.hot == H_BRUTE);
    button (CLEAR, "PULISCI", "libera tutti i nodi", GREEN, root.hot == H_CLEAR);
    button (GRID, juce::roundToInt (proc.value ("grid")) == 0 ? "1/16" : "1/8", juce::roundToInt (proc.value ("grid")) == 0 ? "16 nodi = 1 battuta" : "16 nodi = 2 battute", CYAN, root.hot == H_GRID);
    // scanline e bagliore
    for (float y = SCREEN.getY(); y < SCREEN.getBottom(); y += 3) { g.setColour (juce::Colours::black.withAlpha (0.22f)); g.drawHorizontalLine ((int) y, SCREEN.getX(), SCREEN.getRight()); }
    { juce::ColourGradient vg (juce::Colours::transparentBlack, SCREEN.getCentreX(), SCREEN.getCentreY(), juce::Colours::black.withAlpha (0.55f), SCREEN.getX(), SCREEN.getY(), true); g.setGradientFill (vg); g.fillRect (SCREEN); }
    g.restoreState();
    // palette degli exploit
    for (int e = 0; e < kExploits; ++e)
    {
        auto er = exRect (e); const bool sel = e == brush, hv = root.hot == H_EX0 + e; const auto c = exColour (e);
        if (sel) { g.setColour (c.withAlpha (0.18f)); g.fillRect (er); }
        g.setColour (sel ? c : (hv ? c.withAlpha (0.6f) : c.withAlpha (0.2f))); g.drawRect (er, sel ? 1.6f : 1.0f);
        icon (g, e, { er.getX() + 20, er.getCentreY() }, 9, c);
        text (g, e == 0 ? "CANCELLA" : exploitName (e), { er.getX() + 40, er.getY(), 110, er.getHeight() }, vt (24.0f), sel ? juce::Colours::white : c, juce::Justification::centredLeft);
        text (g, exploitLine (e), { er.getX() + 140, er.getY() + 2, er.getWidth() - 146, er.getHeight() - 4 }, mono (9.5f), c.withAlpha (sel ? 0.9f : 0.55f), juce::Justification::centredLeft);
    }
}

// =============================================================================================== radice
void Root::paint (juce::Graphics& g)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (bg.isNull() || std::abs (bgScale - s) > 0.01f)
    {
        bgScale = s; bg = juce::Image (juce::Image::RGB, juce::jmax (1, juce::roundToInt (Editor::W * s)), juce::jmax (1, juce::roundToInt (Editor::H * s)), true);
        juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (s)); ed.drawStatic (ig);
    }
    g.drawImage (bg, getLocalBounds().toFloat());
    auto R = [this] (int h) { return ed.hotR[h]; };
    text (g, "<", R (Editor::H_PREV), vt (30.0f), hot == Editor::H_PREV ? juce::Colours::white : GREEN);
    text (g, ">", R (Editor::H_NEXT), vt (30.0f), hot == Editor::H_NEXT ? juce::Colours::white : GREEN);
    glowText (g, ed.proc.currentName().toUpperCase(), R (Editor::H_NAME), vt (28.0f), hot == Editor::H_NAME ? juce::Colours::white : GREEN, 0.5f);
    text (g, "SALVA", R (Editor::H_SAVE), vt (24.0f), hot == Editor::H_SAVE ? juce::Colours::white : MAG);
    text (g, "ANNULLA", R (Editor::H_UNDO), vt (22.0f), ed.proc.undo.canUndo() ? (hot == Editor::H_UNDO ? juce::Colours::white : INK) : DIM);
    text (g, "RIPETI", R (Editor::H_REDO), vt (22.0f), ed.proc.undo.canRedo() ? (hot == Editor::H_REDO ? juce::Colours::white : INK) : DIM);
    ed.drawLive (g);
}
void Root::mouseDown (const juce::MouseEvent& e)
{
    for (int h = 0; h < Editor::H_COUNT; ++h)
        if (ed.hotR[h].contains (e.position))
        {
            if (h >= Editor::H_NODE0)
            {
                const int n = h - Editor::H_NODE0;
                ed.proc.undo.beginNewTransaction();
                // stesso exploit gia' sul nodo (o clic destro) = libera; trascinando si dipinge con lo stesso valore
                painting = (e.mods.isPopupMenu() || ed.node (n) == ed.brush) ? 0 : ed.brush;
                ed.paintNode (n, painting);
                return;
            }
            ed.click (h); return;
        }
}
void Root::mouseDrag (const juce::MouseEvent& e)
{
    if (painting < 0) return;
    for (int i = 0; i < kSteps; ++i) if (ed.hotR[Editor::H_NODE0 + i].contains (e.position) && ed.node (i) != painting) ed.paintNode (i, painting);
}
void Root::mouseMove (const juce::MouseEvent& e)
{
    int h = -1; for (int i = 0; i < Editor::H_COUNT; ++i) if (ed.hotR[i].contains (e.position)) { h = i; break; }
    if (h != hot) { hot = h; repaint(); setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
}

// =============================================================================================== editor
Editor::Editor (Processor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setWantsKeyboardFocus (true);
    addAndMakeVisible (root);
    auto pct = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };
    struct K { const char* id; const char* l; std::function<juce::String (float)> f; const char* tip; };
    const K ks[] = {
        { "density", "DENSITA'", pct, "Quanti nodi viola BRUTE FORCE" },
        { "mix", "MIX", pct, "Quanto exploit rispetto al suono dritto" },
        { "bits", "CRUSH", pct, "Quanto spacca l'exploit CRUSH" },
        { "out", "USCITA", [] (float v) { return juce::String (v, 1) + " dB"; }, "Volume d'uscita" },
    };
    for (auto& k : ks)
    {
        auto kn = std::make_unique<Knob> (*this, k.id, k.l, k.f); kn->setTooltip (k.tip);
        root.addAndMakeVisible (*kn); knobs.push_back (std::move (kn));
    }
    knobs[0]->setBounds (690, 578, 140, 106);
    for (int j = 0; j < 3; ++j) knobs[(size_t) (1 + j)]->setBounds ((int) PAL.getX() + 6 + j * 94, 500, 92, 116);
    root.addAndMakeVisible (sizeChip);
    auto userFiles = [] { auto f = Processor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.cyberhack"); f.sort(); return f; };
    browser.entries = [userFiles]
    {
        std::vector<jcyber::Entry> v;
        for (int i = 0; i < (int) presets().size(); ++i) v.push_back ({ presets()[(size_t) i].cat, presets()[(size_t) i].name, presets()[(size_t) i].note, i, false });
        auto files = userFiles(); for (int i = 0; i < files.size(); ++i) v.push_back ({ "I MIEI", files[i].getFileNameWithoutExtension(), "attacco salvato da te", 1000 + i, true });
        return v;
    };
    browser.current = [this, userFiles] { if (proc.userName.isEmpty()) return proc.preset; auto files = userFiles(); for (int i = 0; i < files.size(); ++i) if (files[i].getFileNameWithoutExtension() == juce::File::createLegalFileName (proc.userName)) return 1000 + i; return -1; };
    browser.load = [this, userFiles] (const jcyber::Entry& e)
    {
        if (e.user) { auto files = userFiles(); if (juce::isPositiveAndBelow (e.id - 1000, files.size())) proc.loadUserPreset (files[e.id - 1000]); }
        else proc.loadPreset (e.id);
        log ("carico attacco: " + proc.currentName().toLowerCase());
        root.repaint();
    };
    browser.save = [this] { askSave(); };
    browser.canOverwrite = [this] { return proc.userName.isNotEmpty(); };
    browser.overwrite = [this] { proc.saveUserPreset (proc.userName); };
    browser.folder = [] { Processor::presetFolder().revealToUser(); };
    browser.remove = [userFiles] (const jcyber::Entry& e) { auto files = userFiles(); if (juce::isPositiveAndBelow (e.id - 1000, files.size())) files[e.id - 1000].moveToTrash(); };
    browser.onClose = [this] { root.repaint(); };
    browser.title = "CYBER_HACK // ATTACCHI"; browser.sub = "PATTERN SALVATI";
    browser.titleFont = vt (36.0f); browser.nameFont = vt (30.0f); browser.monoFont = mono (12.0f);
    browser.accent = GREEN; browser.accent2 = MAG; browser.ink = INK; browser.dim = DIM.brighter (0.4f);
    browser.bg0 = juce::Colour (0xf6010402); browser.bg1 = juce::Colour (0xf6071a0e);
    root.addChildComponent (browser);
    hotR[H_PREV] = { 420, 12, 30, 32 }; hotR[H_NEXT] = { 766, 12, 30, 32 }; hotR[H_NAME] = { 452, 10, 312, 36 };
    hotR[H_SAVE] = { 828, 16, 70, 24 }; hotR[H_UNDO] = { 904, 16, 84, 24 }; hotR[H_REDO] = { 990, 16, 74, 24 };
    hotR[H_BRUTE] = BRUTE; hotR[H_CLEAR] = CLEAR; hotR[H_GRID] = GRID;
    for (int e = 0; e < kExploits; ++e) hotR[H_EX0 + e] = exRect (e);
    for (int i = 0; i < kSteps; ++i) hotR[H_NODE0 + i] = nodeRect (i);
    sizeChip.setBounds (1104, 20, 58, 15);
    browser.setBounds (0, 0, W, H);
    log ("sistema pronto. 16 nodi in ascolto.");
    scaler.setup();
    startTimerHz (30);
}
void Editor::resized()
{
    const float s = scaler.update();
    root.setBounds (0, 0, W, H); root.setTransform (juce::AffineTransform::scale (s));
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z')) { if (k.getModifiers().isShiftDown()) proc.undo.redo(); else proc.undo.undo(); root.repaint(); return true; }
    return false;
}
void Editor::log (const juce::String& s)
{
    lines.add ("> " + s); while (lines.size() > 7) lines.remove (0);
    typed = 0;
}
void Editor::paintNode (int n, int e)
{
    proc.setP ("s" + juce::String (n), (float) e); proc.tempName.clear();
    log (e == 0 ? "nodo 0x" + juce::String::toHexString (n).paddedLeft ('0', 2).toUpperCase() + " liberato"
                : "exploit " + juce::String (exploitName (e)).toLowerCase() + " su nodo 0x" + juce::String::toHexString (n).paddedLeft ('0', 2).toUpperCase() + " ... accesso ok");
    root.repaint();
}
void Editor::click (int h)
{
    if (h >= H_EX0 && h < H_NODE0) { brush = h - H_EX0; log ("exploit selezionato: " + juce::String (brush == 0 ? "cancella" : juce::String (exploitName (brush)).toLowerCase())); root.repaint(); return; }
    switch (h)
    {
        case H_BRUTE: { proc.bruteForce(); int n = 0; for (int i = 0; i < kSteps; ++i) n += node (i) != 0; log ("brute force... " + juce::String (n) + " nodi violati [" + proc.tempName.fromFirstOccurrenceOf ("#", false, false) + "]"); break; }
        case H_CLEAR: proc.undo.beginNewTransaction(); for (int i = 0; i < kSteps; ++i) proc.setP ("s" + juce::String (i), 0); proc.tempName.clear(); log ("tutti i nodi liberati."); break;
        case H_GRID: proc.undo.beginNewTransaction(); proc.setP ("grid", juce::roundToInt (proc.value ("grid")) == 0 ? 1.0f : 0.0f); log (juce::roundToInt (proc.value ("grid")) == 0 ? "griglia: 1/16, una battuta" : "griglia: 1/8, due battute"); break;
        case H_PREV: case H_NEXT: { const int n = (int) presets().size(); proc.loadPreset ((juce::jmax (0, proc.preset) + (h == H_NEXT ? 1 : n - 1)) % n); log ("carico attacco: " + proc.currentName().toLowerCase()); break; }
        case H_NAME: browser.open(); break;
        case H_SAVE: askSave(); break;
        case H_UNDO: proc.undo.undo(); break;
        case H_REDO: proc.undo.redo(); break;
        default: break;
    }
    root.repaint(); for (auto& k : knobs) k->repaint();
}
void Editor::askSave()
{
    auto* w = new juce::AlertWindow ("SALVA L'ATTACCO", "Nome del preset", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("n", proc.currentName()); w->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Editor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe != nullptr && r == 1) { const auto n = w->getTextEditorContents ("n").trim(); if (n.isNotEmpty() && safe->proc.saveUserPreset (n)) safe->log ("attacco salvato: " + n.toLowerCase()); safe->root.repaint(); safe->browser.refresh(); }
    }), true);
}
void Editor::timerCallback()
{
    ++tick;
    const int st = proc.eng.uiStep.load();
    const int hits = proc.eng.uiHits.load();
    if (st != step) { step = st; if (st >= 0 && node (st) != 0) hitFlash[(size_t) st] = 1.0f; }
    for (auto& f : hitFlash) f *= 0.85f;
    if (hits != lastHits) lastHits = hits;
    if (lines.size() > 0 && typed < lines[lines.size() - 1].length()) typed = juce::jmin (lines[lines.size() - 1].length(), typed + 3);
    if (! browser.isVisible()) root.repaint (SCREEN.toNearestInt());
    if (proc.preset != lastPreset || proc.userName != lastUser) { lastPreset = proc.preset; lastUser = proc.userName; root.repaint(); }
    if (tick % 8 == 0) root.repaint (0, 0, W, 56);
    for (auto& k : knobs) { const float v = k->prm->getValue(); if (v != k->last) { k->last = v; k->repaint(); } }
}
}
