// JACKPOT ALCHIMIA: il laboratorio.
// In alto le ampolle (gli elementi della catena, da sinistra a destra), in mezzo il banco di lavoro dell'elemento scelto,
// in basso le quattro macro. Il liquido nell'ampolla e' quanto l'elemento entra nel suono (MIX), le bolle seguono l'audio.
#include "AlEditor.h"

namespace alc
{
namespace col
{
    const juce::Colour bg0 (0xff060908), bg1 (0xff0f1614), panel (0xff111917), panel2 (0xff0b1110), brass (0xffcaa66a), brassD (0xff6b5531), brassL (0xffeed9a8),
                       ink (0xfff1eadb), sub (0xffa79e8a), faint (0xff615b4f), glass (0x2effffff);
}
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static juce::Font fT (float s) { return juce::Font (juce::FontOptions (neo::tf (2)).withHeight (s)).withExtraKerningFactor (0.06f); }    // titoli sottili
static juce::Font fN (float s) { return juce::Font (juce::FontOptions (neo::tf (3)).withHeight (s)); }                                   // numeri
static juce::Font fL (float s) { return juce::Font (juce::FontOptions (neo::tf (1)).withHeight (s)).withExtraKerningFactor (0.12f); }    // etichette
static juce::Font fB (float s) { return juce::Font (juce::FontOptions (neo::tf (0)).withHeight (s)); }                                   // testo
static void plate (juce::Graphics& g, juce::Rectangle<float> r, float rad = 6)
{   // targhetta d'ottone
    juce::ColourGradient gr (col::brassL, r.getX(), r.getY(), col::brassD, r.getX(), r.getBottom(), false); gr.addColour (0.45, col::brass);
    g.setGradientFill (gr); g.fillRoundedRectangle (r, rad);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.drawLine (r.getX() + rad, r.getY() + 1.2f, r.getRight() - rad, r.getY() + 1.2f, 0.8f);
}
static void pill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, juce::Colour c)
{
    g.setColour (on ? c.withAlpha (0.22f) : juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r, r.getHeight() / 2);
    g.setColour (on ? c : col::brassD.brighter (0.2f)); g.drawRoundedRectangle (r.reduced (0.5f), r.getHeight() / 2, 1.0f);
    g.setFont (fL (9.5f)); g.setColour (on ? col::ink : col::sub); g.drawText (t, r, juce::Justification::centred);
}

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    addAndMakeVisible (sizeChip);
    scaler.setup();
    juce::Random r (3); for (auto& b : bub) for (auto& x : b) x = r.nextFloat();
    startTimerHz (30);
}
void Editor::resized()
{
    const float s = scaler.update();
    for (int k = 0; k < kSlots; ++k)
    {
        const float x0 = 36.0f + k * 143;
        vialR[k] = { x0, 84, 128, 226 }; lampR[k] = { x0 + 52, 84, 24, 18 }; parR[k] = { x0 - 13, 166, 20, 34 };
    }
    prevR = { 400, 20, 30, 32 }; presetR = { 434, 20, 330, 32 }; nextR = { 768, 20, 30, 32 }; diceR = { 808, 20, 70, 32 }; initR = { 884, 20, 54, 32 };
    inR = { 966, 12, 46, 46 }; mixR = { 1030, 12, 46, 46 }; outR = { 1094, 12, 46, 46 };
    for (int m = 0; m < kMacros; ++m) macroR[m] = { 46.0f + m * 140, 652, 100, 108 };
    onR = { 40, 470, 60, 24 }; sDiceR = { 106, 470, 64, 24 }; dupR = { 176, 470, 80, 24 }; changeR = { 40, 500, 100, 24 }; removeR = { 146, 500, 70, 24 };
    slotMixR = { 40, 530, 220, 70 };
    sizeChip.setBounds (W - 76, H - 18, 58, 15);
    bg = {};
    jlook::scaleChildren (*this, s);
}
// ------------------------------------------------------------------------------------------------ sfondo fisso
void Editor::paintStatic (juce::Graphics& g)
{
    juce::ColourGradient base (col::bg1, W * 0.5f, 200, col::bg0, W * 0.5f, (float) H + 200, true); g.setGradientFill (base); g.fillAll();
    // incisioni: cerchi e assi da tavola alchemica, appena visibili
    g.setColour (col::brass.withAlpha (0.045f));
    for (int i = 0; i < 6; ++i) { const float r = 120.0f + i * 70; g.drawEllipse (W * 0.5f - r, 200 - r, r * 2, r * 2, 1.0f); }
    for (int i = 0; i < 12; ++i) { const float a = i * juce::MathConstants<float>::pi / 6; g.drawLine (W * 0.5f, 200, W * 0.5f + std::cos (a) * 560, 200 + std::sin (a) * 560, 0.7f); }
    juce::Path tri; for (int i = 0; i < 3; ++i) { const float a = -1.5708f + i * 2.0944f; const float x = W * 0.5f + std::cos (a) * 330, y = 200 + std::sin (a) * 330; if (i == 0) tri.startNewSubPath (x, y); else tri.lineTo (x, y); } tri.closeSubPath();
    g.strokePath (tri, juce::PathStrokeType (1.0f));
    // rumore leggero (carta scura)
    juce::Random r (17); for (int i = 0; i < 2600; ++i) { g.setColour (juce::Colours::white.withAlpha (r.nextFloat() * 0.025f)); g.fillRect (r.nextFloat() * W, r.nextFloat() * H, 1.0f, 1.0f); }
    // testata
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (0.0f, 0.0f, (float) W, 70.0f);
    g.setColour (col::brass.withAlpha (0.35f)); g.fillRect (0.0f, 70.0f, (float) W, 1.0f);
    {   // sigillo: cerchio, triangolo, punto
        const float cx = 42, cy = 36;
        g.setColour (col::brass); g.drawEllipse (cx - 20, cy - 20, 40, 40, 1.6f); g.drawEllipse (cx - 14, cy - 14, 28, 28, 0.8f);
        juce::Path t; for (int i = 0; i < 3; ++i) { const float a = -1.5708f + i * 2.0944f; if (i == 0) t.startNewSubPath (cx + std::cos (a) * 17, cy + std::sin (a) * 17); else t.lineTo (cx + std::cos (a) * 17, cy + std::sin (a) * 17); } t.closeSubPath();
        g.strokePath (t, juce::PathStrokeType (1.3f)); g.fillEllipse (cx - 3, cy - 1, 6, 6);
        g.setFont (fL (9.0f)); g.setColour (col::sub); g.drawText ("JACKPOT", juce::Rectangle<float> (74, 15, 200, 12), juce::Justification::centredLeft);
        g.setFont (fT (27.0f)); g.setColour (col::ink); g.drawText ("ALCHIMIA", juce::Rectangle<float> (72, 27, 300, 30), juce::Justification::centredLeft);
    }
    // mensola delle ampolle
    {
        auto sh = juce::Rectangle<float> (20, 318, (float) W - 40, 8);
        juce::ColourGradient gr (col::brass, 0, sh.getY(), col::brassD.darker (0.4f), 0, sh.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (sh, 3);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRect (sh.getX() + 6, sh.getBottom(), sh.getWidth() - 12, 6.0f);
    }
    // banco di lavoro e macro
    auto frame = [&g] (juce::Rectangle<float> r)
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r.translated (0, 4), 14);
        juce::ColourGradient gr (col::panel, 0, r.getY(), col::panel2, 0, r.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (r, 14);
        g.setColour (col::brass.withAlpha (0.55f)); g.drawRoundedRectangle (r.reduced (0.5f), 14, 1.2f);
        g.setColour (col::brass.withAlpha (0.18f)); g.drawRoundedRectangle (r.reduced (5), 10, 0.8f);
        for (auto p : { r.getTopLeft() + juce::Point<float> (12, 12), r.getTopRight() + juce::Point<float> (-12, 12), r.getBottomLeft() + juce::Point<float> (12, -12), r.getBottomRight() + juce::Point<float> (-12, -12) })
        { g.setColour (col::brassD); g.fillEllipse (p.x - 3, p.y - 3, 6, 6); g.setColour (col::brassL.withAlpha (0.6f)); g.drawLine (p.x - 2, p.y - 2, p.x + 2, p.y + 2, 0.8f); }
    };
    frame ({ 20, 334, (float) W - 40, 278 });
    frame ({ 20, 622, (float) W - 40, 146 });
    g.setFont (fL (8.5f)); g.setColour (col::brass.withAlpha (0.8f));
    g.drawText ("MACRO", juce::Rectangle<float> (40, 630, 200, 14), juce::Justification::centredLeft);
}
// ------------------------------------------------------------------------------------------------ manopola
void Editor::knob (juce::Graphics& g, juce::Rectangle<float> r, float v, const juce::String& label, const juce::String& val, juce::Colour c, bool linked, float base)
{
    const float d = juce::jmin (r.getWidth(), r.getHeight() - 34); const float cx = r.getCentreX(), cy = r.getY() + 16 + d / 2, rad = d / 2;
    g.setFont (fL (8.0f)); g.setColour (col::sub); g.drawText (label, juce::Rectangle<float> (r.getX() - 6, r.getY(), r.getWidth() + 12, 12), juce::Justification::centred);
    const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, av = a0 + (a1 - a0) * juce::jlimit (0.0f, 1.0f, v);
    juce::Path tr; tr.addCentredArc (cx, cy, rad + 4, rad + 4, 0, a0, a1, true); g.setColour (juce::Colours::black.withAlpha (0.55f)); g.strokePath (tr, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path ar; ar.addCentredArc (cx, cy, rad + 4, rad + 4, 0, a0, av, true); g.setColour (c); g.strokePath (ar, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (base >= 0 && linked) { const float ab = a0 + (a1 - a0) * base; g.setColour (col::ink.withAlpha (0.6f)); g.fillEllipse (cx + std::cos (ab - 1.5708f) * (rad + 4) - 2, cy + std::sin (ab - 1.5708f) * (rad + 4) - 2, 4, 4); }
    juce::ColourGradient body (col::brassL, cx - rad * 0.6f, cy - rad * 0.7f, col::brassD.darker (0.5f), cx + rad * 0.5f, cy + rad, true);
    g.setGradientFill (body); g.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2);
    g.setColour (col::bg0.withAlpha (0.85f)); g.fillEllipse (cx - rad * 0.72f, cy - rad * 0.72f, rad * 1.44f, rad * 1.44f);
    g.setColour (col::brass.withAlpha (0.4f)); g.drawEllipse (cx - rad * 0.72f, cy - rad * 0.72f, rad * 1.44f, rad * 1.44f, 0.8f);
    g.setColour (linked ? juce::Colour (0xffffd34a) : col::ink); g.drawLine (cx + std::cos (av - 1.5708f) * rad * 0.2f, cy + std::sin (av - 1.5708f) * rad * 0.2f, cx + std::cos (av - 1.5708f) * rad * 0.66f, cy + std::sin (av - 1.5708f) * rad * 0.66f, 2.2f);
    g.setFont (fN (10.0f)); g.setColour (col::ink); g.drawText (val, juce::Rectangle<float> (r.getX() - 10, cy + rad + 6, r.getWidth() + 20, 13), juce::Justification::centred);
}
// ------------------------------------------------------------------------------------------------ ampolla
void Editor::paintVial (juce::Graphics& g, int k)
{
    const auto vr = vialR[k]; const float cx = vr.getCentreX();
    const int t = proc.slots[k].type.load(); const bool empty = t <= 0; const bool on = proc.slots[k].on.load();
    const auto c = empty ? col::faint : catColour (mod (t).cat);
    auto body = juce::Rectangle<float> (cx - 34, 106, 68, 160);
    const bool isSel = k == sel;
    if (drag == D_VIAL && dragMoved && dragFrom == k) g.setOpacity (0.35f);
    if (isSel) { juce::ColourGradient hg (c.withAlpha (0.16f), cx, body.getCentreY(), c.withAlpha (0.0f), cx + 64, body.getCentreY(), true); g.setGradientFill (hg); g.fillRect (body.expanded (30, 20)); }
    // collo e tappo (la lampada e' l'acceso/spento)
    g.setColour (col::glass); g.fillRect (cx - 12, 98.0f, 24.0f, 12.0f);
    plate (g, { cx - 18, 86, 36, 14 }, 3);
    g.setColour (empty ? col::faint : (on ? c : juce::Colour (0xff2a2a2a))); g.fillEllipse (cx - 4, 89, 8, 8);
    if (on && ! empty) { g.setColour (c.withAlpha (0.35f)); g.fillEllipse (cx - 9, 84, 18, 18); }
    // vetro
    juce::Path tube; tube.addRoundedRectangle (body.getX(), body.getY(), body.getWidth(), body.getHeight(), 30, 30, false, false, true, true);
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillPath (tube);
    if (! empty)
    {
        // liquido: livello = quanto l'elemento entra (MIX, con le macro)
        const float mixE = proc.effective (k, -1); const float level = on ? 0.1f + 0.82f * mixE : 0.08f;
        const float top = body.getBottom() - body.getHeight() * level; const float lv = juce::jlimit (0.0f, 1.0f, proc.lvl[k].load() * 4);
        juce::Path liq; liq.startNewSubPath (body.getX(), top);
        for (float x = body.getX(); x <= body.getRight(); x += 3) liq.lineTo (x, top + std::sin (phase * 2.2f + x * 0.11f + k) * (1.5f + lv * 3));
        liq.lineTo (body.getRight(), body.getBottom()); liq.lineTo (body.getX(), body.getBottom()); liq.closeSubPath();
        g.saveState(); g.reduceClipRegion (tube);
        juce::ColourGradient lg (c.withAlpha (on ? 0.85f : 0.3f), body.getX(), top, c.darker (0.8f).withAlpha (on ? 0.95f : 0.35f), body.getX(), body.getBottom(), false);
        g.setGradientFill (lg); g.fillPath (liq);
        g.setColour (c.brighter (0.6f).withAlpha (0.5f)); g.strokePath (liq, juce::PathStrokeType (1.0f));
        // bolle
        if (on) for (int i = 0; i < 6; ++i)
        {
            const float yy = body.getBottom() - std::fmod (bub[k][i] * (body.getBottom() - top), body.getBottom() - top + 1);
            const float xx = body.getX() + 12 + i * 9 + std::sin (phase * 3 + i) * 3; const float rr = 1.5f + (i % 3);
            g.setColour (juce::Colours::white.withAlpha (0.25f + lv * 0.4f)); g.drawEllipse (xx - rr, yy - rr, rr * 2, rr * 2, 0.8f);
        }
        g.restoreState();
    }
    else
    {
        g.setColour (col::brass.withAlpha (0.4f)); g.setFont (fT (34.0f)); g.drawText ("+", body, juce::Justification::centred);
    }
    // riflessi del vetro
    g.setColour (col::glass.withAlpha (0.25f)); g.strokePath (tube, juce::PathStrokeType (1.4f));
    g.setColour (juce::Colours::white.withAlpha (0.13f)); g.fillRoundedRectangle (body.getX() + 8, body.getY() + 8, 6, body.getHeight() - 44, 3);
    g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (body.getRight() - 14, body.getY() + 20, 4, body.getHeight() - 70, 2);
    if (isSel) { g.setColour (c.withAlpha (0.9f)); g.strokePath (tube, juce::PathStrokeType (1.6f)); }
    // targhetta
    auto pl = juce::Rectangle<float> (vr.getX() + 6, 274, vr.getWidth() - 12, 20); plate (g, pl, 4);
    g.setFont (fL (empty ? 8.0f : 9.0f)); g.setColour (juce::Colour (0xff221a0e)); g.drawFittedText (empty ? U ("AGGIUNGI") : mod (t).name, pl.toNearestInt(), juce::Justification::centred, 1, 0.7f);
    g.setFont (fL (7.0f)); g.setColour (empty ? col::faint : c.withAlpha (0.85f)); g.drawText (empty ? juce::String (k + 1) : juce::String (k + 1) + "  " + catName (mod (t).cat), juce::Rectangle<float> (vr.getX(), 296, vr.getWidth(), 12), juce::Justification::centred);
    // parallelo: il tubo che scavalca l'ampolla precedente
    if (k > 0)
    {
        const bool par = proc.slots[k].par.load() && ! empty;
        auto pr = parR[k];
        if (par)
        {
            const float x0 = vialR[k - 1].getCentreX(), x1 = cx;
            juce::Path p; p.startNewSubPath (x0, 84); p.cubicTo (x0, 70, x1, 70, x1, 84);
            g.setColour (col::brass); g.strokePath (p, juce::PathStrokeType (3.0f)); g.setColour (col::brassL.withAlpha (0.6f)); g.strokePath (p, juce::PathStrokeType (1.0f));
        }
        g.setColour (par ? col::brass.withAlpha (0.25f) : juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (pr, 5);
        g.setColour (par ? col::brassL : col::brassD); g.drawRoundedRectangle (pr.reduced (0.5f), 5, 1.0f);
        g.fillRect (pr.getCentreX() - 4, pr.getY() + 9, 1.6f, 16.0f); g.fillRect (pr.getCentreX() + 2.4f, pr.getY() + 9, 1.6f, 16.0f);
    }
    if (drag == D_VIAL && dragMoved && dropAt == k && dragFrom != k) { g.setColour (col::brassL); g.fillRoundedRectangle (vr.getX() + (dropAt > dragFrom ? vr.getWidth() + 4 : -6), 100, 3, 180, 1.5f); }
    g.setOpacity (1.0f);
}
// ------------------------------------------------------------------------------------------------ banco di lavoro
void Editor::paintLab (juce::Graphics& g)
{
    knobHits.clear();
    const int t = proc.slots[sel].type.load();
    if (t <= 0)
    {
        g.setFont (fT (22.0f)); g.setColour (col::sub); g.drawText (U ("Ampolla ") + juce::String (sel + 1) + U (" vuota"), juce::Rectangle<float> (40, 420, 1120, 30), juce::Justification::centred);
        g.setFont (fB (12.0f)); g.setColour (col::faint); g.drawText (U ("Clicca l'ampolla per scegliere un elemento, oppure carica un preset o tira il DADO."), juce::Rectangle<float> (40, 452, 1120, 20), juce::Justification::centred);
        return;
    }
    const auto& d = mod (t); const auto c = catColour (d.cat);
    g.setFont (fL (8.5f)); g.setColour (c); g.drawText (juce::String (catName (d.cat)) + "  -  " + catDesc (d.cat), juce::Rectangle<float> (40, 346, 270, 12), juce::Justification::centredLeft);
    g.setFont (fT (24.0f)); g.setColour (col::ink); g.drawFittedText (d.name, juce::Rectangle<int> (38, 360, 272, 30), juce::Justification::centredLeft, 1);
    g.setFont (fB (11.0f)); g.setColour (col::sub); g.drawFittedText (d.desc, juce::Rectangle<int> (40, 394, 260, 72), juce::Justification::topLeft, 5);
    pill (g, onR, proc.slots[sel].on.load() ? U ("ACCESO") : U ("SPENTO"), proc.slots[sel].on.load(), c);
    pill (g, sDiceR, U ("DADO"), false, c); pill (g, dupR, U ("DUPLICA"), false, c); pill (g, changeR, U ("CAMBIA"), false, c); pill (g, removeR, U ("TOGLI"), false, juce::Colour (0xffff6a3d));
    {   // MIX dell'elemento: barra orizzontale (e' anche il livello del liquido)
        const float mb = proc.slots[sel].mix.load(), me = proc.effective (sel, -1);
        g.setFont (fL (8.0f)); g.setColour (col::sub); g.drawText (d.send ? U ("QUANTO EFFETTO (MANDATA)") : U ("MIX DELL'ELEMENTO"), juce::Rectangle<float> (40, 534, 220, 12), juce::Justification::centredLeft);
        auto bar = juce::Rectangle<float> (40, 552, 220, 14);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (bar, 7);
        g.setColour (c.withAlpha (0.85f)); g.fillRoundedRectangle (bar.withWidth (juce::jmax (14.0f, bar.getWidth() * me)), 7);
        if (std::abs (mb - me) > 0.01f) { g.setColour (col::ink); g.fillRect (bar.getX() + bar.getWidth() * mb - 1, bar.getY() - 2, 2.0f, bar.getHeight() + 4); }
        g.setFont (fN (12.0f)); g.setColour (col::ink); g.drawText (juce::String (juce::roundToInt (me * 100)) + "%", juce::Rectangle<float> (40, 570, 220, 16), juce::Justification::centredLeft);
        g.setFont (fB (9.5f)); g.setColour (col::faint); g.drawText (U ("tasto destro: collega a una macro"), juce::Rectangle<float> (40, 586, 220, 14), juce::Justification::centredLeft);
    }
    // comandi
    const auto vis = visibleParams (t); const int nv = (int) vis.size();
    const int perRow = nv <= 6 ? nv : (nv + 1) / 2; const float cw = juce::jmin (96.0f, 570.0f / juce::jmax (1, perRow));
    for (int q = 0; q < nv; ++q)
    {
        const int row = nv <= 6 ? 0 : q / perRow, colI = nv <= 6 ? q : q % perRow; const int inRow = nv <= 6 ? nv : (row == 0 ? perRow : nv - perRow);
        const float x0 = 320 + (570 - inRow * cw) / 2 + colI * cw; const float y0 = nv <= 6 ? 400.0f : 346.0f + row * 128;
        auto r = juce::Rectangle<float> (x0 + 8, y0, cw - 16, 108);
        const int i = vis[(size_t) q]; const float vb = proc.slots[sel].p[i].load(), ve = proc.effective (sel, i);
        bool linked = false; for (int m = 0; m < kMacros; ++m) for (int j = 0; j < proc.macros[m].n; ++j) if (proc.macros[m].links[j].slot == sel && proc.macros[m].links[j].param == i) linked = true;
        knob (g, r, ve, juce::String::fromUTF8 (d.spec[(size_t) i].label), paramText (t, i, ve), c, linked, vb);
        knobHits.push_back ({ r, i });
    }
    // crogiolo: l'uscita dell'elemento disegnata in cerchio
    {
        const float cx = 1040, cy = 470, R0 = 92;
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (cx - R0 - 14, cy - R0 - 14, (R0 + 14) * 2, (R0 + 14) * 2);
        g.setColour (col::brass.withAlpha (0.5f)); g.drawEllipse (cx - R0 - 14, cy - R0 - 14, (R0 + 14) * 2, (R0 + 14) * 2, 1.4f);
        for (int i = 0; i < 24; ++i) { const float a = i * juce::MathConstants<float>::twoPi / 24; g.setColour (col::brass.withAlpha (i % 6 == 0 ? 0.6f : 0.2f)); g.drawLine (cx + std::cos (a) * (R0 + 8), cy + std::sin (a) * (R0 + 8), cx + std::cos (a) * (R0 + 13), cy + std::sin (a) * (R0 + 13), 1.0f); }
        const int w = proc.scopeW.load(); juce::Path p; float pk = 0;
        for (int i = 0; i < 256; ++i) pk = juce::jmax (pk, std::abs (proc.scope[(w - 1 - i * 4) & (Processor::kScope - 1)]));
        const float gain = 0.75f / juce::jmax (0.05f, pk);
        for (int i = 0; i <= 256; ++i)
        {
            const float s = proc.scope[(w - 1024 + i * 4) & (Processor::kScope - 1)] * gain; const float a = i * juce::MathConstants<float>::twoPi / 256 - 1.5708f;
            const float rr = R0 * 0.62f + s * R0 * 0.36f; const float x = cx + std::cos (a) * rr, y = cy + std::sin (a) * rr;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        p.closeSubPath();
        g.setColour (c.withAlpha (0.12f)); g.fillPath (p); g.setColour (c.withAlpha (0.9f)); g.strokePath (p, juce::PathStrokeType (1.4f));
        g.setColour (col::brass.withAlpha (0.3f)); g.drawEllipse (cx - R0 * 0.62f, cy - R0 * 0.62f, R0 * 1.24f, R0 * 1.24f, 0.7f);
        g.setFont (fL (7.5f)); g.setColour (col::faint); g.drawText (U ("USCITA DELL'ELEMENTO"), juce::Rectangle<float> (cx - 100, cy + R0 + 18, 200, 12), juce::Justification::centred);
    }
}
// ------------------------------------------------------------------------------------------------ scelta dell'elemento
void Editor::paintBrowser (juce::Graphics& g)
{
    modHits.clear();
    g.setColour (col::panel2.withAlpha (0.97f)); g.fillRoundedRectangle (24, 338, (float) W - 48, 270, 12);
    g.setFont (fL (8.5f)); g.setColour (col::brass); g.drawText (U ("SCEGLI L'ELEMENTO PER L'AMPOLLA ") + juce::String (browserFor + 1), juce::Rectangle<float> (40, 344, 500, 14), juce::Justification::centredLeft);
    g.setFont (fL (8.5f)); g.setColour (col::sub); g.drawText (U ("CHIUDI  X"), juce::Rectangle<float> (W - 140.0f, 344, 100, 14), juce::Justification::centredRight);
    const float cw = (W - 80.0f) / kCats;
    for (int c = 0; c < kCats; ++c)
    {
        const float x = 40 + c * cw; const auto cc = catColour (c);
        g.setFont (fL (9.5f)); g.setColour (cc); g.drawText (catName (c), juce::Rectangle<float> (x, 364, cw - 8, 14), juce::Justification::centredLeft);
        g.setColour (cc.withAlpha (0.5f)); g.fillRect (x, 380.0f, cw - 12, 1.0f);
        float y = 386;
        for (int t = 1; t < (int) mods().size(); ++t)
        {
            if (mod (t).cat != c) continue;
            auto r = juce::Rectangle<float> (x, y, cw - 12, 20); const bool h = t == hoverMod, cur = t == proc.slots[browserFor].type.load();
            g.setColour (h ? cc.withAlpha (0.25f) : cur ? cc.withAlpha (0.12f) : juce::Colours::transparentBlack); g.fillRoundedRectangle (r, 4);
            g.setFont (fB (11.0f)); g.setColour (h || cur ? col::ink : col::sub); g.drawFittedText (mod (t).name, r.reduced (6, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            modHits.push_back ({ r, t }); y += 21;
        }
    }
    if (hoverMod > 0) { g.setFont (fB (11.0f)); g.setColour (col::ink); g.drawFittedText (mod (hoverMod).name + "  -  " + mod (hoverMod).desc, juce::Rectangle<int> (40, 588, W - 80, 16), juce::Justification::centredLeft, 1); }
}
// ------------------------------------------------------------------------------------------------ macro
void Editor::paintMacros (juce::Graphics& g)
{
    linkHits.clear();
    for (int m = 0; m < kMacros; ++m)
    {
        const auto r = macroR[m]; const float v = proc.pv (m == 0 ? "m1" : m == 1 ? "m2" : m == 2 ? "m3" : "m4");
        const bool s = m == macroSel; const auto c = juce::Colour (0xffffd34a);
        if (s) { g.setColour (c.withAlpha (0.08f)); g.fillRoundedRectangle (r.expanded (6, 2), 10); g.setColour (c.withAlpha (0.4f)); g.drawRoundedRectangle (r.expanded (6, 2), 10, 1.0f); }
        knob (g, r.withTrimmedBottom (4), v, proc.macros[m].name, juce::String (proc.macros[m].n) + U (" legami"), c, false);
    }
    // legami della macro scelta
    const int m = macroSel; const float x0 = 620;
    g.setFont (fL (8.5f)); g.setColour (col::brass); g.drawText (U ("LA MACRO ") + juce::String (m + 1) + U (" (") + proc.macros[m].name + U (") MUOVE:"), juce::Rectangle<float> (x0, 636, 540, 14), juce::Justification::centredLeft);
    if (proc.macros[m].n == 0) { g.setFont (fB (11.0f)); g.setColour (col::faint); g.drawFittedText (U ("Niente. Tasto destro su una manopola del banco (o sulla barra MIX) e scegli questa macro: da li' parte, la macro la porta all'altro estremo."), juce::Rectangle<int> ((int) x0, 658, 530, 40), juce::Justification::topLeft, 3); }
    for (int i = 0; i < proc.macros[m].n; ++i)
    {
        const auto& L = proc.macros[m].links[i]; const int t = proc.slots[L.slot].type.load();
        const float y = 656.0f + (i % 4) * 26, x = x0 + (i / 4) * 272;
        auto r = juce::Rectangle<float> (x, y, 262, 22);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r, 5);
        const auto c = t > 0 ? catColour (mod (t).cat) : col::faint; g.setColour (c); g.fillRect (r.getX(), r.getY(), 3.0f, r.getHeight());
        const juce::String pn = L.param < 0 ? U ("MIX") : (t > 0 ? juce::String::fromUTF8 (mod (t).spec[(size_t) L.param].label) : juce::String());
        const juce::String a = L.param < 0 ? juce::String (juce::roundToInt (L.from * 100)) + "%" : paramText (t, L.param, L.from), b = L.param < 0 ? juce::String (juce::roundToInt (L.to * 100)) + "%" : paramText (t, L.param, L.to);
        g.setFont (fB (10.0f)); g.setColour (col::ink); g.drawFittedText (juce::String (L.slot + 1) + " " + (t > 0 ? mod (t).name : juce::String ("--")) + "  " + pn + "   " + a + U (" \xe2\x86\x92 ") + b, r.reduced (10, 0).withTrimmedRight (18).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
        auto xr = juce::Rectangle<float> (r.getRight() - 20, r.getY() + 3, 16, 16); g.setColour (col::sub); g.drawText ("x", xr, juce::Justification::centred);
        linkHits.push_back ({ xr, i });
    }
}
// ------------------------------------------------------------------------------------------------ disegno
void Editor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scaler.s));
    const float sc = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (bg.isNull() || std::abs (bgScale - sc) > 0.01f)
    { bgScale = sc; bg = juce::Image (juce::Image::RGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), false); juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (sc)); paintStatic (ig); }
    { g.saveState(); g.addTransform (juce::AffineTransform::scale (1.0f / sc)); g.drawImageAt (bg, 0, 0); g.restoreState(); }
    // testata: preset, dado, ingresso / mix / uscita
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (presetR, 8); g.setColour (col::brass.withAlpha (0.6f)); g.drawRoundedRectangle (presetR.reduced (0.5f), 8, 1.0f);
        const int pi = proc.presetIndex; const juce::String cat = pi >= 0 ? juce::String (pcatName (presets()[(size_t) pi].cat)) : juce::String ("PRESET");
        g.setFont (fL (7.5f)); g.setColour (col::brass); g.drawText (cat, presetR.withTrimmedLeft (14).withHeight (14).translated (0, 3), juce::Justification::centredLeft);
        g.setFont (fT (15.0f)); g.setColour (col::ink); g.drawText (proc.presetName, presetR.withTrimmedLeft (14).withTrimmedTop (12), juce::Justification::centredLeft);
        g.setColour (col::sub); g.setFont (fB (11.0f)); g.drawText (U ("\xe2\x96\xbe"), presetR.withTrimmedRight (12), juce::Justification::centredRight);
        for (auto* r : { &prevR, &nextR }) { g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (*r, 8); g.setColour (col::brass.withAlpha (0.6f)); g.drawRoundedRectangle (r->reduced (0.5f), 8, 1.0f); }
        g.setColour (col::ink); g.setFont (fB (13.0f)); g.drawText ("<", prevR, juce::Justification::centred); g.drawText (">", nextR, juce::Justification::centred);
        pill (g, diceR, U ("DADO"), false, juce::Colour (0xffffd34a)); pill (g, initR, U ("INIT"), false, col::brass);
        auto mini = [&] (juce::Rectangle<float> r, const char* lab, float v01, const juce::String& val)
        {
            const float cx = r.getCentreX(), cy = r.getY() + 18, rad = 13; const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, av = a0 + (a1 - a0) * v01;
            juce::Path ar; ar.addCentredArc (cx, cy, rad + 3, rad + 3, 0, a0, av, true); g.setColour (col::brass); g.strokePath (ar, juce::PathStrokeType (2.0f));
            juce::ColourGradient body (col::brassL, cx - 6, cy - 8, col::brassD.darker (0.5f), cx + 6, cy + 10, true); g.setGradientFill (body); g.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2);
            g.setColour (col::bg0); g.drawLine (cx, cy, cx + std::cos (av - 1.5708f) * rad * 0.8f, cy + std::sin (av - 1.5708f) * rad * 0.8f, 2.0f);
            g.setFont (fL (7.0f)); g.setColour (col::sub); g.drawText (lab, juce::Rectangle<float> (r.getX() - 34, cy - 5, 22, 10), juce::Justification::centredRight);
            g.setFont (fN (8.5f)); g.setColour (col::ink); g.drawText (val, juce::Rectangle<float> (r.getX() - 10, cy + rad + 4, r.getWidth() + 20, 11), juce::Justification::centred);
        };
        const float vi = proc.pv ("in"), vo = proc.pv ("out"), vm = proc.pv ("mix");
        mini (inR, "IN", (vi + 24) / 48, (vi > 0 ? "+" : "") + juce::String (vi, 1)); mini (mixR, "MIX", vm, juce::String (juce::roundToInt (vm * 100)) + "%"); mini (outR, "OUT", (vo + 24) / 48, (vo > 0 ? "+" : "") + juce::String (vo, 1));
        const float ol = juce::Decibels::gainToDecibels (proc.outLvl.load() * 1.414f + 1e-6f); const float t = juce::jlimit (0.0f, 1.0f, (ol + 48) / 48);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (1152, 14, 6, 44, 3); g.setColour (ol > -1 ? juce::Colour (0xffff6a3d) : juce::Colour (0xff8fe36a)); g.fillRoundedRectangle (1152, 14 + 44 * (1 - t), 6, 44 * t, 3);
    }
    // flusso del segnale lungo la mensola
    {
        g.setColour (col::brass.withAlpha (0.35f)); g.fillRect (20.0f, 250.0f, (float) W - 40, 1.0f);
        for (int i = 0; i < 40; ++i) { const float x = 20 + std::fmod (i * 31.0f + phase * 40, (float) W - 40); g.setColour (col::brassL.withAlpha (0.35f)); g.fillEllipse (x - 1.5f, 248.5f, 3, 3); }
        g.setFont (fL (7.0f)); g.setColour (col::faint); g.drawText (U ("INGRESSO"), juce::Rectangle<float> (4, 312, 80, 9), juce::Justification::centredLeft);
        g.drawText (U ("USCITA"), juce::Rectangle<float> (W - 84.0f, 312, 80, 9), juce::Justification::centredRight);
    }
    for (int k = 0; k < kSlots; ++k) paintVial (g, k);
    if (showBrowser && browserFor >= 0) paintBrowser (g); else paintLab (g);
    paintMacros (g);
    if (proc.latencyNow > 0) { g.setFont (fB (9.0f)); g.setColour (col::faint); g.drawText (U ("latenza ") + juce::String (proc.latencyNow) + U (" campioni"), juce::Rectangle<float> (W - 300.0f, H - 18.0f, 216, 12), juce::Justification::centredRight); }
}
// ------------------------------------------------------------------------------------------------ menu
void Editor::presetMenu()
{
    juce::PopupMenu m; juce::PopupMenu sub[kPCats];
    const auto& P = presets(); for (int i = 0; i < (int) P.size(); ++i) sub[P[(size_t) i].cat].addItem (i + 1, juce::String::fromUTF8 (P[(size_t) i].name), true, i == proc.presetIndex);
    for (int c = 0; c < kPCats; ++c) m.addSubMenu (pcatName (c), sub[c]);
    m.addSeparator(); m.addItem (10000, U ("INIT (catena vuota)")); m.addItem (10001, U ("DADO: catena casuale"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal ((presetR * scaler.s).toNearestInt())), [this] (int r)
    { if (r == 10000) proc.initChain(); else if (r == 10001) proc.randomChain(); else if (r > 0) proc.loadPreset (r - 1); showBrowser = false; repaint(); });
}
void Editor::slotMenu (int k)
{
    juce::PopupMenu m; const bool empty = proc.slots[k].type.load() <= 0;
    m.addItem (1, U ("Scegli / cambia elemento")); m.addItem (2, U ("Dado su questo elemento"), ! empty); m.addItem (3, U ("Duplica"), ! empty); m.addItem (4, U ("Acceso"), ! empty, proc.slots[k].on.load());
    m.addItem (5, U ("In parallelo con la precedente"), k > 0 && ! empty, proc.slots[k].par.load()); m.addSeparator(); m.addItem (6, U ("Togli"), ! empty);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, k] (int r)
    {
        if (r == 1) { browserFor = k; showBrowser = true; } else if (r == 2) proc.randomizeSlot (k); else if (r == 3) proc.duplicateSlot (k);
        else if (r == 4) proc.slots[k].on = ! proc.slots[k].on.load(); else if (r == 5) proc.slots[k].par = ! proc.slots[k].par.load(); else if (r == 6) proc.clearSlot (k);
        repaint();
    });
}
void Editor::knobMenu (int param)
{
    juce::PopupMenu m; const int s = sel;
    for (int q = 0; q < kMacros; ++q) m.addItem (1 + q, U ("Collega alla MACRO ") + juce::String (q + 1) + " (" + proc.macros[q].name + ")");
    m.addItem (9, U ("Scollega dalle macro")); m.addSeparator(); m.addItem (10, U ("Valore iniziale"), param >= 0);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, s, param] (int r)
    {
        if (r >= 1 && r <= kMacros)
        {   // la macro parte dal valore di adesso e lo porta verso l'altro estremo
            const float cur = param < 0 ? proc.slots[s].mix.load() : proc.slots[s].p[param].load();
            proc.addLink (r - 1, s, param, cur, cur < 0.5f ? juce::jmin (1.0f, cur + 0.6f) : juce::jmax (0.0f, cur - 0.6f)); macroSel = r - 1;
        }
        else if (r == 9) { for (int q = 0; q < kMacros; ++q) for (int i = proc.macros[q].n - 1; i >= 0; --i) if (proc.macros[q].links[i].slot == s && proc.macros[q].links[i].param == param) proc.removeLink (q, i); }
        else if (r == 10 && param >= 0) { const auto& sp = mod (proc.slots[s].type.load()).spec[(size_t) param]; proc.setParam (s, param, jpre::specNorm (sp, sp.def)); }
        repaint();
    });
}
// ------------------------------------------------------------------------------------------------ mouse
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; drag = D_NONE; dragMoved = false; dragY = p.y; dragX = p.x;
    const bool right = e.mods.isPopupMenu();
    if (presetR.contains (p)) { presetMenu(); return; }
    if (prevR.contains (p) || nextR.contains (p)) { const int n = (int) presets().size(); int i = proc.presetIndex < 0 ? (prevR.contains (p) ? n - 1 : 0) : (proc.presetIndex + (prevR.contains (p) ? n - 1 : 1)) % n; proc.loadPreset (i); showBrowser = false; repaint(); return; }
    if (diceR.contains (p)) { proc.randomChain(); showBrowser = false; sel = 0; repaint(); return; }
    if (initR.contains (p)) { proc.initChain(); showBrowser = false; repaint(); return; }
    if (inR.contains (p)) { drag = D_IN; dragStart = proc.apvts.getParameter ("in")->getValue(); return; }
    if (outR.contains (p)) { drag = D_OUT; dragStart = proc.apvts.getParameter ("out")->getValue(); return; }
    if (mixR.contains (p)) { drag = D_MIX; dragStart = proc.apvts.getParameter ("mix")->getValue(); return; }
    for (int k = 1; k < kSlots; ++k) if (parR[k].contains (p)) { if (proc.slots[k].type.load() > 0) proc.slots[k].par = ! proc.slots[k].par.load(); repaint(); return; }
    for (int k = 0; k < kSlots; ++k)
    {
        if (lampR[k].contains (p) && proc.slots[k].type.load() > 0) { proc.slots[k].on = ! proc.slots[k].on.load(); repaint(); return; }
        if (vialR[k].contains (p))
        {
            if (right) { sel = k; proc.scopeSlot = k; slotMenu (k); return; }
            sel = k; proc.scopeSlot = k;
            if (proc.slots[k].type.load() <= 0) { browserFor = k; showBrowser = true; }
            else { showBrowser = false; drag = D_VIAL; dragFrom = k; dropAt = k; }
            repaint(); return;
        }
    }
    if (showBrowser)
    {
        if (juce::Rectangle<float> (W - 140.0f, 340, 110, 22).contains (p)) { showBrowser = false; repaint(); return; }
        for (auto& h : modHits) if (h.r.contains (p)) { proc.setModule (browserFor, h.type); sel = browserFor; proc.scopeSlot = sel; showBrowser = false; repaint(); return; }
    }
    else if (proc.slots[sel].type.load() > 0)
    {
        if (onR.contains (p)) { proc.slots[sel].on = ! proc.slots[sel].on.load(); repaint(); return; }
        if (sDiceR.contains (p)) { proc.randomizeSlot (sel); repaint(); return; }
        if (dupR.contains (p)) { proc.duplicateSlot (sel); repaint(); return; }
        if (changeR.contains (p)) { browserFor = sel; showBrowser = true; repaint(); return; }
        if (removeR.contains (p)) { proc.clearSlot (sel); repaint(); return; }
        if (slotMixR.contains (p)) { if (right) { knobMenu (-1); return; } drag = D_SLOTMIX; const float x = (p.x - 40) / 220; proc.slots[sel].mix = juce::jlimit (0.0f, 1.0f, x); proc.dirty = true; repaint(); return; }
        for (auto& k : knobHits) if (k.r.contains (p)) { if (right) { knobMenu (k.param); return; } drag = D_KNOB; dragParam = k.param; dragStart = proc.slots[sel].p[k.param].load(); return; }
    }
    for (int m = 0; m < kMacros; ++m) if (macroR[m].contains (p)) { macroSel = m; drag = D_MACRO; dragParam = m; dragStart = proc.apvts.getParameter ("m" + juce::String (m + 1))->getValue(); repaint(); return; }
    for (auto& l : linkHits) if (l.r.contains (p)) { proc.removeLink (macroSel, l.idx); repaint(); return; }
}
void Editor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; const float dy = (dragY - p.y) / (e.mods.isShiftDown() ? 600.0f : 160.0f);
    if (std::abs (p.y - dragY) > 2 || std::abs (p.x - dragX) > 2) dragMoved = true;
    auto setHost = [&] (const char* id) { if (auto* q = proc.apvts.getParameter (id)) { if (! dragMoved) return; q->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, dragStart + dy)); } };
    switch (drag)
    {
        case D_KNOB: proc.setParam (sel, dragParam, dragStart + dy); break;
        case D_SLOTMIX: proc.slots[sel].mix = juce::jlimit (0.0f, 1.0f, (p.x - 40) / 220); proc.dirty = true; break;
        case D_MACRO: setHost (dragParam == 0 ? "m1" : dragParam == 1 ? "m2" : dragParam == 2 ? "m3" : "m4"); break;
        case D_IN: setHost ("in"); break; case D_OUT: setHost ("out"); break; case D_MIX: setHost ("mix"); break;
        case D_VIAL: { int best = dragFrom; for (int k = 0; k < kSlots; ++k) if (p.x >= vialR[k].getX() - 8 && p.x < vialR[k].getRight() + 8) best = k; dropAt = best; break; }
        default: break;
    }
    repaint();
}
void Editor::mouseUp (const juce::MouseEvent&)
{
    if (drag == D_VIAL && dragMoved && dropAt != dragFrom && dropAt >= 0) { proc.moveSlot (dragFrom, dropAt); sel = dropAt; proc.scopeSlot = sel; }
    drag = D_NONE; dragMoved = false; repaint();
}
void Editor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s;
    if (! showBrowser && proc.slots[sel].type.load() > 0)
        for (auto& k : knobHits) if (k.r.contains (p)) { const auto& sp = mod (proc.slots[sel].type.load()).spec[(size_t) k.param]; proc.setParam (sel, k.param, jpre::specNorm (sp, sp.def)); repaint(); return; }
    if (inR.contains (p)) proc.apvts.getParameter ("in")->setValueNotifyingHost (0.5f);
    if (outR.contains (p)) proc.apvts.getParameter ("out")->setValueNotifyingHost (0.5f);
    if (mixR.contains (p)) proc.apvts.getParameter ("mix")->setValueNotifyingHost (1.0f);
}
void Editor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto p = e.position / scaler.s; const float d = w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.08f);
    if (! showBrowser && proc.slots[sel].type.load() > 0) for (auto& k : knobHits) if (k.r.contains (p)) { proc.setParam (sel, k.param, proc.slots[sel].p[k.param].load() + d); repaint(); return; }
    for (int m = 0; m < kMacros; ++m) if (macroR[m].contains (p)) { auto* q = proc.apvts.getParameter ("m" + juce::String (m + 1)); q->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, q->getValue() + d)); repaint(); return; }
}
void Editor::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; int h = -1;
    if (showBrowser) for (auto& m : modHits) if (m.r.contains (p)) h = m.type;
    if (h != hoverMod) { hoverMod = h; repaint(); }
    bool hand = presetR.contains (p) || prevR.contains (p) || nextR.contains (p) || diceR.contains (p) || initR.contains (p) || h > 0;
    for (auto& r : vialR) hand |= r.contains (p); for (auto& r : macroR) hand |= r.contains (p);
    for (auto& k : knobHits) hand |= k.r.contains (p);
    setMouseCursor (hand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}
void Editor::timerCallback()
{
    phase += 1.0f / 30;
    for (int k = 0; k < kSlots; ++k) { const float lv = juce::jlimit (0.0f, 1.0f, proc.lvl[k].load() * 4); for (auto& x : bub[k]) { x += 0.004f + lv * 0.02f; if (x > 1) x -= 1; } }
    repaint();
}
}
