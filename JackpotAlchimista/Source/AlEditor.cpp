// JACKPOT ALCHIMISTA: il banco moderno.
// In alto la faccia dell'elemento scelto (comandi grandi, MIX, CAOS) e il pad XY; in mezzo la catena di carte
// (trascinabili, in serie o in parallelo); in basso le macro e le catene rapide. Ogni famiglia ha il suo colore e il suo sigillo.
#include "AlEditor.h"

namespace alc
{
namespace col
{
    const juce::Colour bg0 (0xff07080c), bg1 (0xff0d0f16), panel (0xff12141c), panel2 (0xff171a24), line (0xff262a38), ink (0xfff3f1ec), sub (0xffa3a6b4), faint (0xff5d6172), gold (0xffffcf5a);
}
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static juce::Font fW (float s) { return juce::Font (juce::FontOptions (neo::tf (8)).withHeight (s)); }                                   // titoli larghi
static juce::Font fN (float s) { return juce::Font (juce::FontOptions (neo::tf (3)).withHeight (s)); }                                   // numeri
static juce::Font fL (float s) { return juce::Font (juce::FontOptions (neo::tf (1)).withHeight (s)).withExtraKerningFactor (0.1f); }     // etichette
static juce::Font fB (float s) { return juce::Font (juce::FontOptions (neo::tf (0)).withHeight (s)); }                                   // testo
static float pv01 (Processor& p, const char* id) { return p.apvts.getParameter (id)->getValue(); }
// i sigilli delle famiglie (forme geometriche semplici)
static void glyph (juce::Graphics& g, int cat, juce::Rectangle<float> r, juce::Colour c, float th = 2.0f)
{
    const float cx = r.getCentreX(), cy = r.getCentreY(), s = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    juce::Path p; g.setColour (c);
    switch (cat)
    {
        case C_SPAZIO: p.addEllipse (cx - s * 0.8f, cy - s * 0.8f, s * 1.6f, s * 1.6f); p.startNewSubPath (cx - s, cy); p.lineTo (cx + s, cy); g.fillEllipse (cx + s * 0.45f - 2.5f, cy - s * 0.45f - 2.5f, 5, 5); break;
        case C_ECO: for (int i = 1; i <= 3; ++i) { const float rr = s * 0.32f * i; p.addCentredArc (cx - s * 0.5f, cy, rr, rr, 0, 0.6f, 2.55f, true); } g.fillEllipse (cx - s * 0.5f - 2.5f, cy - 2.5f, 5, 5); break;
        case C_WARP: p.startNewSubPath (cx - s * 0.7f, cy - s * 0.8f); p.lineTo (cx + s * 0.7f, cy - s * 0.8f); p.lineTo (cx - s * 0.7f, cy + s * 0.8f); p.lineTo (cx + s * 0.7f, cy + s * 0.8f); p.closeSubPath(); break;
        case C_RITMO: { const float h[] = { 0.5f, 1.0f, 0.7f, 1.4f }; for (int i = 0; i < 4; ++i) { const float x = cx - s * 0.75f + i * s * 0.5f; p.startNewSubPath (x, cy + s * 0.7f); p.lineTo (x, cy + s * 0.7f - h[i] * s); } break; }
        case C_FUOCO: p.startNewSubPath (cx, cy - s * 0.85f); p.lineTo (cx + s * 0.8f, cy + s * 0.65f); p.lineTo (cx - s * 0.8f, cy + s * 0.65f); p.closeSubPath(); break;
        case C_MOTO: for (int i = 0; i <= 40; ++i) { const float t = i / 40.0f; const float x = cx - s + t * 2 * s, y = cy - std::sin (t * juce::MathConstants<float>::twoPi * 1.5f) * s * 0.55f; if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); } break;
        case C_FILTRI: p.startNewSubPath (cx, cy + s * 0.85f); p.lineTo (cx + s * 0.8f, cy - s * 0.65f); p.lineTo (cx - s * 0.8f, cy - s * 0.65f); p.closeSubPath(); p.startNewSubPath (cx - s * 0.45f, cy - s * 0.1f); p.lineTo (cx + s * 0.45f, cy - s * 0.1f); break;
        default: p.addRectangle (cx - s * 0.7f, cy - s * 0.7f, s * 1.4f, s * 1.4f); p.startNewSubPath (cx - s * 0.7f, cy + s * 0.7f); p.lineTo (cx + s * 0.7f, cy - s * 0.7f); break;
    }
    g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
static void btn (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, juce::Colour c, float fs = 9.0f)
{
    g.setColour (on ? c.withAlpha (0.9f) : col::panel2); g.fillRoundedRectangle (r, 6);
    g.setColour (on ? c : col::line.brighter (0.25f)); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1.0f);
    g.setFont (fL (fs)); g.setColour (on ? juce::Colours::black : col::ink); g.drawText (t, r, juce::Justification::centred);
}
static void bar (juce::Graphics& g, juce::Rectangle<float> r, float v, juce::Colour c, float base = -1)
{
    g.setColour (col::bg0); g.fillRoundedRectangle (r, r.getHeight() / 2);
    juce::ColourGradient gr (c.darker (0.4f), r.getX(), 0, c, r.getRight(), 0, false); g.setGradientFill (gr);
    g.fillRoundedRectangle (r.withWidth (juce::jmax (r.getHeight(), r.getWidth() * juce::jlimit (0.0f, 1.0f, v))), r.getHeight() / 2);
    if (base >= 0 && std::abs (base - v) > 0.01f) { g.setColour (col::ink); g.fillRect (r.getX() + r.getWidth() * base - 1, r.getY() - 3, 2.0f, r.getHeight() + 6); }
}

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    addAndMakeVisible (sizeChip);
    scaler.setup();
    startTimerHz (30);
}
void Editor::resized()
{
    const float s = scaler.update();
    for (int k = 0; k < kSlots; ++k) { const float x = 32.0f + k * 143; cardR[k] = { x, 506, 127, 126 }; lampR[k] = { x + 104, 512, 18, 18 }; parR[k] = { x - 15, 552, 14, 34 }; }
    prevR = { 372, 14, 30, 34 }; presetR = { 406, 14, 300, 34 }; nextR = { 710, 14, 30, 34 }; saveR = { 750, 14, 62, 34 }; diceR = { 818, 14, 62, 34 }; initR = { 886, 14, 50, 34 };
    inR = { 960, 8, 44, 48 }; mixR = { 1018, 8, 44, 48 }; outR = { 1076, 8, 44, 48 };
    onR = { 560, 86, 70, 26 }; sDiceR = { 636, 86, 70, 26 }; changeR = { 712, 86, 70, 26 }; dupR = { 636, 118, 70, 24 }; removeR = { 712, 118, 70, 24 };
    slotMixR = { 92, 150, 350, 26 }; chaosR = { 456, 150, 200, 26 }; chaosRateR = { 662, 150, 60, 26 };
    padR = { 830, 98, 330, 322 }; xSelR = { 830, 432, 160, 24 }; ySelR = { 1000, 432, 160, 24 };
    for (int m = 0; m < kMacros; ++m) { macroR[m] = { 28.0f + m * 190, 676, 66, 90 }; macroNameR[m] = { 98.0f + m * 190, 680, 114, 76 }; }
    for (int i = 0; i < 8; ++i) quickR[i] = { 802.0f + (i % 4) * 95, 694.0f + (i / 4) * 37, 89, 32 };
    for (int c = 0; c < kCats; ++c) catR[c] = { 34, 104.0f + c * 42, 170, 36 };
    closeR = { 1100, 80, 70, 24 };
    sizeChip.setBounds (W - 76, H - 18, 58, 15);
    bg = {};
    jlook::scaleChildren (*this, s);
}
// ------------------------------------------------------------------------------------------------ sfondo fisso
void Editor::paintStatic (juce::Graphics& g)
{
    juce::ColourGradient base (col::bg1, 0, 0, col::bg0, 0, (float) H, false); g.setGradientFill (base); g.fillAll();
    // aloni colorati delle famiglie, morbidi
    const juce::Colour glow[] = { catColour (C_WARP), catColour (C_SPAZIO), catColour (C_FUOCO) };
    const float gx[] = { 200, 1000, 620 }, gy[] = { 260, 180, 720 };
    for (int i = 0; i < 3; ++i) { juce::ColourGradient rg (glow[i].withAlpha (0.07f), gx[i], gy[i], glow[i].withAlpha (0.0f), gx[i] + 420, gy[i], true); g.setGradientFill (rg); g.fillRect (0, 0, W, H); }
    juce::Random r (5); for (int i = 0; i < 3000; ++i) { g.setColour (juce::Colours::white.withAlpha (r.nextFloat() * 0.02f)); g.fillRect (r.nextFloat() * W, r.nextFloat() * H, 1.0f, 1.0f); }
    // barra in alto
    g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRect (0.0f, 0.0f, (float) W, 62.0f); g.setColour (col::line); g.fillRect (0.0f, 62.0f, (float) W, 1.0f);
    {
        const float cx = 34, cy = 31;
        for (int c = 0; c < 6; ++c) { const float a = c * juce::MathConstants<float>::twoPi / 6 - 1.5708f; g.setColour (catColour (c).withAlpha (0.9f)); g.fillEllipse (cx + std::cos (a) * 13 - 3, cy + std::sin (a) * 13 - 3, 6, 6); }
        glyph (g, C_FUOCO, { cx - 9, cy - 9, 18, 18 }, col::ink, 1.8f);
        g.setFont (fW (20.0f)); g.setColour (col::ink); g.drawText ("ALCHIMISTA", juce::Rectangle<float> (60, 14, 300, 24), juce::Justification::centredLeft);
        g.setFont (fL (7.5f)); g.setColour (col::sub); g.drawText ("JACKPOT  -  CATENA DI EFFETTI", juce::Rectangle<float> (61, 38, 300, 12), juce::Justification::centredLeft);
    }
    auto panel = [&g] (juce::Rectangle<float> r)
    {
        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (r.translated (0, 4), 16);
        juce::ColourGradient gr (col::panel2, 0, r.getY(), col::panel, 0, r.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (r, 16);
        g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 16, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.04f)); g.drawLine (r.getX() + 16, r.getY() + 1, r.getRight() - 16, r.getY() + 1, 1.0f);
    };
    panel ({ 16, 72, 784, 396 }); panel ({ 810, 72, 374, 396 }); panel ({ 16, 478, 1168, 166 }); panel ({ 16, 654, 1168, 116 });
    g.setFont (fL (8.0f)); g.setColour (col::sub);
    g.drawText ("CATENA", juce::Rectangle<float> (32, 486, 200, 14), juce::Justification::centredLeft);
    g.drawText ("XY", juce::Rectangle<float> (830, 80, 100, 14), juce::Justification::centredLeft);
    g.drawText ("MACRO: una manopola muove i comandi scritti accanto", juce::Rectangle<float> (32, 659, 500, 12), juce::Justification::centredLeft);
    g.drawText ("CATENE PRONTE: un clic cambia tutta la catena qui sopra", juce::Rectangle<float> (802, 668, 372, 14), juce::Justification::centredLeft);
    g.setColour (col::line); g.fillRect (786.0f, 668.0f, 1.0f, 92.0f);
}
// ------------------------------------------------------------------------------------------------ manopola
void Editor::knob (juce::Graphics& g, juce::Rectangle<float> r, float v, const juce::String& label, const juce::String& val, juce::Colour c, bool linked, float chaosOff)
{
    const float d = juce::jmin (r.getWidth() - 8, r.getHeight() - 34); const float cx = r.getCentreX(), cy = r.getY() + d / 2 + 2, rad = d / 2;
    const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, av = a0 + (a1 - a0) * juce::jlimit (0.0f, 1.0f, v);
    g.setColour (col::bg0); g.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2);
    juce::Path tr; tr.addCentredArc (cx, cy, rad - 4, rad - 4, 0, a0, a1, true); g.setColour (col::line); g.strokePath (tr, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path ar; ar.addCentredArc (cx, cy, rad - 4, rad - 4, 0, a0, av, true);
    g.setColour (c.withAlpha (0.25f)); g.strokePath (ar, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (c); g.strokePath (ar, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (chaosOff) > 0.005f) { const float ab = av - (a1 - a0) * chaosOff; g.setColour (col::ink.withAlpha (0.5f)); g.fillEllipse (cx + std::cos (ab - 1.5708f) * (rad - 4) - 2, cy + std::sin (ab - 1.5708f) * (rad - 4) - 2, 4, 4); }
    juce::ColourGradient body (col::panel2.brighter (0.25f), cx, cy - rad * 0.6f, col::bg0, cx, cy + rad * 0.7f, false); g.setGradientFill (body);
    g.fillEllipse (cx - rad * 0.62f, cy - rad * 0.62f, rad * 1.24f, rad * 1.24f);
    g.setColour (linked ? col::gold : col::ink); g.drawLine (cx + std::cos (av - 1.5708f) * rad * 0.22f, cy + std::sin (av - 1.5708f) * rad * 0.22f, cx + std::cos (av - 1.5708f) * rad * 0.55f, cy + std::sin (av - 1.5708f) * rad * 0.55f, 2.4f);
    if (linked) { g.setColour (col::gold); g.fillEllipse (cx + rad * 0.62f, cy - rad - 1, 6, 6); }
    g.setFont (fL (8.0f)); g.setColour (col::sub); g.drawText (label, juce::Rectangle<float> (r.getX() - 8, cy + rad + 4, r.getWidth() + 16, 11), juce::Justification::centred);
    g.setFont (fN (10.5f)); g.setColour (col::ink); g.drawText (val, juce::Rectangle<float> (r.getX() - 10, cy + rad + 16, r.getWidth() + 20, 13), juce::Justification::centred);
}
// ------------------------------------------------------------------------------------------------ carta della catena
void Editor::paintCard (juce::Graphics& g, int k)
{
    const auto r = cardR[k]; const int t = proc.slots[k].type.load(); const bool empty = t <= 0, on = proc.slots[k].on.load(), isSel = k == sel && ! showBrowser;
    if (drag == D_CARD && dragMoved && dragFrom == k) g.setOpacity (0.35f);
    if (empty)
    {
        g.setColour (k == hoverCard ? col::panel2.brighter (0.1f) : col::bg0.withAlpha (0.5f)); g.fillRoundedRectangle (r, 12);
        juce::Path d; d.addRoundedRectangle (r.reduced (1), 12); juce::Path ds; const float dl[] = { 5, 5 }; juce::PathStrokeType (1.0f).createDashedStroke (ds, d, dl, 2);
        g.setColour (isSel || browserFor == k ? col::ink : col::line.brighter (0.3f)); g.fillPath (ds);
        g.setFont (fW (22.0f)); g.setColour (col::faint); g.drawText ("+", r, juce::Justification::centred);
        g.setFont (fL (7.0f)); g.drawText (juce::String (k + 1), r.withTrimmedLeft (10).withTrimmedTop (8).withHeight (12), juce::Justification::centredLeft);
    }
    else
    {
        const auto c = catColour (mod (t).cat); const float lv = juce::jlimit (0.0f, 1.0f, proc.lvl[k].load() * 4);
        if (isSel) { g.setColour (c.withAlpha (0.35f)); g.fillRoundedRectangle (r.expanded (3), 14); }
        juce::ColourGradient gr (c.withMultipliedBrightness (on ? 0.95f : 0.35f).withMultipliedSaturation (on ? 1.0f : 0.3f), r.getX(), r.getY(), c.darker (on ? 1.6f : 2.6f), r.getRight(), r.getBottom(), false);
        g.setGradientFill (gr); g.fillRoundedRectangle (r, 12);
        // luce che segue l'audio
        g.setColour (juce::Colours::white.withAlpha (0.05f + lv * 0.15f)); g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.45f), 12);
        glyph (g, mod (t).cat, { r.getRight() - 64, r.getY() + 22, 52, 52 }, juce::Colours::black.withAlpha (0.28f), 3.0f);
        g.setFont (fL (7.5f)); g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawText (juce::String (k + 1) + "  " + catName (mod (t).cat), r.withTrimmedLeft (10).withTrimmedTop (9).withHeight (12), juce::Justification::centredLeft);
        g.setFont (fW (11.5f)); g.setColour (on ? juce::Colours::black : col::ink.withAlpha (0.6f)); g.drawFittedText (mod (t).name, juce::Rectangle<int> ((int) r.getX() + 10, (int) r.getY() + 68, (int) r.getWidth() - 20, 28), juce::Justification::bottomLeft, 2, 0.75f);
        // spia acceso
        const auto lr = lampR[k]; g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillEllipse (lr);
        g.setColour (on ? juce::Colours::white : col::faint); g.fillEllipse (lr.reduced (5));
        // mix
        const auto mb = cardMixR (k); const float me = juce::jlimit (0.0f, 1.0f, proc.effective (k, -1)); g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (mb, 4);
        { juce::Graphics::ScopedSaveState ss (g); juce::Path cp; cp.addRoundedRectangle (mb, 4); g.reduceClipRegion (cp); g.setColour (juce::Colours::white.withAlpha (on ? 0.38f : 0.15f)); g.fillRect (mb.withWidth (mb.getWidth() * me)); g.setColour (juce::Colours::white.withAlpha (on ? 1.0f : 0.5f)); g.fillRect (juce::jlimit (mb.getX(), mb.getRight() - 2, mb.getX() + mb.getWidth() * me - 1), mb.getY(), 2.0f, mb.getHeight()); }
        g.setFont (fL (7.5f)); g.setColour (juce::Colours::white); g.drawText ("MIX", mb.reduced (7, 0), juce::Justification::centredLeft); g.drawText (juce::String (juce::roundToInt (me * 100)) + "%", mb.reduced (7, 0), juce::Justification::centredRight);
        if (proc.slots[k].chaos.load() > 0.001f) { g.setFont (fL (7.0f)); g.setColour (juce::Colours::black.withAlpha (0.75f)); g.drawText (U ("CAOS"), juce::Rectangle<float> (r.getRight() - 50, r.getY() + 34, 40, 10), juce::Justification::centredRight); }
    }
    // collegamento con la precedente: serie (freccia) o parallelo (staffa)
    if (k > 0)
    {
        const auto pr = parR[k]; const bool par = proc.slots[k].par.load() && ! empty;
        if (par)
        {
            const float x0 = cardR[k - 1].getCentreX(), x1 = r.getCentreX(), y = r.getBottom() + 6;
            g.setColour (col::gold); g.drawLine (x0, y, x1, y, 2.0f); g.drawLine (x0, y - 4, x0, y, 2.0f); g.drawLine (x1, y - 4, x1, y, 2.0f);
        }
        g.setColour (par ? col::gold : col::panel2); g.fillRoundedRectangle (pr, 4); g.setColour (par ? col::gold : col::line.brighter (0.3f)); g.drawRoundedRectangle (pr.reduced (0.5f), 4, 1.0f);
        g.setColour (par ? juce::Colours::black : col::sub);
        if (par) { g.fillRect (pr.getCentreX() - 3.5f, pr.getY() + 9, 1.6f, 16.0f); g.fillRect (pr.getCentreX() + 1.9f, pr.getY() + 9, 1.6f, 16.0f); }
        else { juce::Path a; a.addTriangle (pr.getCentreX() - 3, pr.getCentreY() - 5, pr.getCentreX() + 4, pr.getCentreY(), pr.getCentreX() - 3, pr.getCentreY() + 5); g.fillPath (a); }
    }
    if (drag == D_CARD && dragMoved && dropAt == k && dragFrom != k) { g.setColour (col::ink); g.fillRoundedRectangle (r.getX() + (dropAt > dragFrom ? r.getWidth() + 5 : -8), r.getY(), 3, r.getHeight(), 1.5f); }
    g.setOpacity (1.0f);
}
// ------------------------------------------------------------------------------------------------ faccia dell'elemento
void Editor::paintFace (juce::Graphics& g)
{
    knobHits.clear();
    const int t = proc.slots[sel].type.load();
    if (t <= 0)
    {
        g.setFont (fW (20.0f)); g.setColour (col::sub); g.drawText (U ("CARTA ") + juce::String (sel + 1) + U (" VUOTA"), juce::Rectangle<float> (16, 230, 784, 30), juce::Justification::centred);
        g.setFont (fB (12.0f)); g.setColour (col::faint); g.drawText (U ("Clicca la carta per scegliere un elemento, carica un preset o una catena rapida, o tira il DADO."), juce::Rectangle<float> (16, 264, 784, 20), juce::Justification::centred);
        return;
    }
    const auto& d = mod (t); const auto c = catColour (d.cat); const auto& S = proc.slots[sel];
    { auto gr = juce::Rectangle<float> (32, 86, 48, 48); g.setColour (c.withAlpha (0.15f)); g.fillRoundedRectangle (gr, 10); glyph (g, d.cat, gr.reduced (10), c, 2.2f); }
    g.setFont (fW (22.0f)); g.setColour (col::ink); g.drawFittedText (d.name, juce::Rectangle<int> (92, 84, 440, 28), juce::Justification::centredLeft, 1, 0.8f);
    { const juce::String cn = juce::String (sel + 1) + "  " + catName (d.cat); g.setFont (fL (8.0f)); const float w = (float) juce::GlyphArrangement::getStringWidthInt (fL (8.0f), cn) + 18;
      auto cr = juce::Rectangle<float> (92, 114, w, 18); g.setColour (c); g.fillRoundedRectangle (cr, 9); g.setColour (juce::Colours::black); g.drawText (cn, cr, juce::Justification::centred);
      g.setFont (fB (10.5f)); g.setColour (col::sub); g.drawFittedText (d.desc, juce::Rectangle<int> ((int) (92 + w + 10), 112, (int) (450 - w), 32), juce::Justification::topLeft, 2, 0.9f); }
    btn (g, onR, S.on.load() ? U ("ACCESO") : U ("SPENTO"), S.on.load(), c); btn (g, sDiceR, U ("DADO"), false, c); btn (g, changeR, U ("CAMBIA"), false, c);
    btn (g, dupR, U ("DUPLICA"), false, c, 8.0f); btn (g, removeR, U ("TOGLI"), false, c, 8.0f);
    {   // MIX e CAOS
        auto strip = [&] (juce::Rectangle<float> r, float v, const juce::String& a, const juce::String& b, juce::Colour cc)
        {
            g.setColour (col::bg0); g.fillRoundedRectangle (r, 6); { juce::Graphics::ScopedSaveState ss (g); juce::Path cp; cp.addRoundedRectangle (r, 6); g.reduceClipRegion (cp); g.setColour (cc.withAlpha (0.38f)); g.fillRect (r.withWidth (r.getWidth() * v)); g.setColour (cc); g.fillRect (juce::jlimit (r.getX(), r.getRight() - 3, r.getX() + r.getWidth() * v - 1.5f), r.getY(), 3.0f, r.getHeight()); }
            g.setColour (col::line.brighter (0.3f)); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1.0f); g.setFont (fL (9.0f)); g.setColour (col::ink); g.drawText (a, r.reduced (12, 0), juce::Justification::centredLeft); g.setFont (fN (11.5f)); g.drawText (b, r.reduced (12, 0), juce::Justification::centredRight);
        };
        const float me = juce::jlimit (0.0f, 1.0f, proc.effective (sel, -1)); const int mm = proc.macroOf (sel, -1); strip (slotMixR, me, (d.send ? U ("QUANTO EFFETTO") : U ("MIX")) + (mm >= 0 ? U ("   si muove con M") + juce::String (mm + 1) : juce::String()), juce::String (juce::roundToInt (me * 100)) + "%", c);
        const float ch = S.chaos.load(); static const char* rates[] = { "1/16", "1/8", "1/4", "1/2", "1 BAT" };
        strip (chaosR, ch, U ("CAOS"), juce::String (juce::roundToInt (ch * 100)) + "%", col::gold); btn (g, chaosRateR, rates[juce::jlimit (0, 4, S.chaosRate.load())], false, col::gold, 8.0f);
    }
    g.setColour (col::line); g.fillRect (32.0f, 182.0f, 752.0f, 1.0f);
    // comandi
    const auto vis = visibleParams (t); const int nv = (int) vis.size(); const int perRow = nv <= 6 ? nv : (nv + 1) / 2;
    const float cw = juce::jmin (120.0f, 748.0f / juce::jmax (1, perRow)), chH = nv <= 6 ? 150.0f : 136.0f;
    for (int q = 0; q < nv; ++q)
    {
        const int row = nv <= 6 ? 0 : q / perRow, ci = nv <= 6 ? q : q % perRow, inRow = nv <= 6 ? nv : (row == 0 ? perRow : nv - perRow);
        const float x0 = 32 + (752 - inRow * cw) / 2 + ci * cw, y0 = (nv <= 6 ? 236.0f : 194.0f) + row * chH;
        auto r = juce::Rectangle<float> (x0 + 12, y0, cw - 24, chH - 14);
        const int i = vis[(size_t) q]; const float ve = proc.effective (sel, i), vc = juce::jlimit (0.0f, 1.0f, ve + proc.chaosOff[sel][i]);
        bool linked = false; for (int m = 0; m < kMacros; ++m) for (int j = 0; j < proc.macros[m].n; ++j) if (proc.macros[m].links[j].slot == sel && proc.macros[m].links[j].param == i) linked = true;
        const bool onPad = i == S.xP.load() || i == S.yP.load();
        knob (g, r, vc, juce::String::fromUTF8 (d.spec[(size_t) i].label) + (onPad ? (i == S.xP.load() ? " X" : " Y") : ""), paramText (t, i, vc), c, linked, proc.chaosOff[sel][i]);
        knobHits.push_back ({ r, i });
    }
}
// ------------------------------------------------------------------------------------------------ pad XY
void Editor::paintPad (juce::Graphics& g)
{
    const int t = proc.slots[sel].type.load(); const auto c = t > 0 ? catColour (mod (t).cat) : col::faint;
    g.setColour (col::bg0); g.fillRoundedRectangle (padR, 12);
    g.saveState(); g.reduceClipRegion (padR.toNearestInt());
    for (int i = 1; i < 6; ++i) { g.setColour (col::line.withAlpha (0.6f)); g.fillRect (padR.getX() + padR.getWidth() * i / 6, padR.getY(), 1.0f, padR.getHeight()); g.fillRect (padR.getX(), padR.getY() + padR.getHeight() * i / 6, padR.getWidth(), 1.0f); }
    {   // l'uscita dell'elemento, sullo sfondo
        const int w = proc.scopeW.load(); float pk = 0.05f; for (int i = 0; i < 512; ++i) pk = juce::jmax (pk, std::abs (proc.scope[(w - 1 - i * 2) & (Processor::kScope - 1)]));
        juce::Path p; for (int i = 0; i <= 256; ++i) { const float s = proc.scope[(w - 1024 + i * 4) & (Processor::kScope - 1)] / pk; const float x = padR.getX() + padR.getWidth() * i / 256, y = padR.getCentreY() - s * padR.getHeight() * 0.32f; if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
        g.setColour (c.withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (1.4f));
    }
    if (t > 0)
    {
        const int xi = proc.slots[sel].xP.load(), yi = proc.slots[sel].yP.load();
        if (xi >= 0 && yi >= 0)
        {
            const float vx = juce::jlimit (0.0f, 1.0f, proc.effective (sel, xi) + proc.chaosOff[sel][xi]), vy = juce::jlimit (0.0f, 1.0f, proc.effective (sel, yi) + proc.chaosOff[sel][yi]);
            const juce::Point<float> pt (padR.getX() + vx * padR.getWidth(), padR.getBottom() - vy * padR.getHeight());
            trail.push_back (pt); if (trail.size() > 40) trail.erase (trail.begin());
            for (size_t i = 1; i < trail.size(); ++i) { g.setColour (c.withAlpha ((float) i / trail.size() * 0.5f)); g.drawLine (trail[i - 1].x, trail[i - 1].y, trail[i].x, trail[i].y, 2.0f); }
            g.setColour (c.withAlpha (0.18f)); g.fillRect (padR.getX(), pt.y, padR.getWidth(), 1.0f); g.fillRect (pt.x, padR.getY(), 1.0f, padR.getHeight());
            const float lv = juce::jlimit (0.0f, 1.0f, proc.lvl[sel].load() * 4);
            juce::ColourGradient rg (c.withAlpha (0.55f), pt.x, pt.y, c.withAlpha (0.0f), pt.x + 34 + lv * 20, pt.y, true); g.setGradientFill (rg); g.fillEllipse (pt.x - 60, pt.y - 60, 120, 120);
            g.setColour (c); g.fillEllipse (pt.x - 9, pt.y - 9, 18, 18); g.setColour (juce::Colours::white); g.fillEllipse (pt.x - 4, pt.y - 4, 8, 8);
        }
    }
    g.restoreState();
    g.setColour (col::line); g.drawRoundedRectangle (padR, 12, 1.0f);
    auto axis = [&] (juce::Rectangle<float> r, const char* a, int i)
    {
        const juce::String nm = t > 0 && i >= 0 ? juce::String::fromUTF8 (mod (t).spec[(size_t) i].label) : juce::String ("--");
        g.setColour (col::panel2); g.fillRoundedRectangle (r, 6); g.setColour (col::line.brighter (0.3f)); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1.0f);
        g.setFont (fL (8.0f)); g.setColour (c); g.drawText (a, r.withWidth (26), juce::Justification::centred);
        g.setColour (col::ink); g.drawFittedText (nm + U ("  \xe2\x96\xbe"), r.withTrimmedLeft (26).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    };
    axis (xSelR, "X", t > 0 ? proc.slots[sel].xP.load() : -1); axis (ySelR, "Y", t > 0 ? proc.slots[sel].yP.load() : -1);
}
// ------------------------------------------------------------------------------------------------ scelta dell'elemento
void Editor::paintBrowser (juce::Graphics& g)
{
    modHits.clear();
    auto r = juce::Rectangle<float> (16, 72, 1168, 396);
    g.setColour (col::panel.withAlpha (0.98f)); g.fillRoundedRectangle (r, 16); g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 16, 1.0f);
    g.setFont (fL (8.5f)); g.setColour (col::sub); g.drawText (U ("SCEGLI L'ELEMENTO PER LA CARTA ") + juce::String (browserFor + 1), juce::Rectangle<float> (34, 82, 600, 14), juce::Justification::centredLeft);
    btn (g, closeR, U ("CHIUDI"), false, col::ink, 8.0f);
    for (int c = 0; c < kCats; ++c)
    {
        const auto cc = catColour (c); const bool on = c == browserCat; auto cr = catR[c];
        g.setColour (on ? cc.withAlpha (0.18f) : juce::Colours::transparentBlack); g.fillRoundedRectangle (cr, 8);
        if (on) { g.setColour (cc); g.fillRoundedRectangle (cr.withWidth (3), 1.5f); }
        glyph (g, c, { cr.getX() + 12, cr.getY() + 9, 18, 18 }, cc, 1.6f);
        g.setFont (fL (9.5f)); g.setColour (on ? col::ink : col::sub); g.drawText (catName (c), cr.withTrimmedLeft (40), juce::Justification::centredLeft);
    }
    std::vector<int> list; for (int t = 1; t < (int) mods().size(); ++t) if (mod (t).cat == browserCat) list.push_back (t);
    const auto cc = catColour (browserCat);
    g.setFont (fB (11.0f)); g.setColour (col::faint); g.drawText (catDesc (browserCat), juce::Rectangle<float> (230, 104, 700, 16), juce::Justification::centredLeft);
    for (size_t i = 0; i < list.size(); ++i)
    {
        const int t = list[i]; auto cr = juce::Rectangle<float> (230 + (float) (i % 3) * 312, 128 + (float) (i / 3) * 80, 300, 70);
        const bool h = t == hoverMod, cur = t == proc.slots[browserFor].type.load();
        juce::ColourGradient gr (cc.withAlpha (h ? 0.55f : 0.28f), cr.getX(), cr.getY(), cc.withAlpha (0.05f), cr.getRight(), cr.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (cr, 10);
        g.setColour (cur ? cc : col::line); g.drawRoundedRectangle (cr.reduced (0.5f), 10, cur ? 1.6f : 1.0f);
        g.setFont (fW (11.0f)); g.setColour (col::ink); g.drawText (mod (t).name, cr.reduced (12, 8).withHeight (16), juce::Justification::centredLeft);
        g.setFont (fB (10.0f)); g.setColour (col::sub); g.drawFittedText (mod (t).desc, cr.reduced (12, 8).withTrimmedTop (20).toNearestInt(), juce::Justification::topLeft, 2, 0.85f);
        modHits.push_back ({ cr, t });
    }
}
// ------------------------------------------------------------------------------------------------ macro e catene rapide
juce::String Editor::linkText (int m) const
{
    const auto& M = proc.macros[m]; if (M.n == 0) return U ("Tasto destro su una manopola o sul MIX per darle qualcosa da muovere"); juce::StringArray a;
    for (int i = 0; i < juce::jmin (2, M.n); ++i) { const auto& L = M.links[i]; const int t = proc.slots[L.slot].type.load(); if (t <= 0) continue; auto v = [&] (float x) { return L.param < 0 ? juce::String (juce::roundToInt (x * 100)) + "%" : paramText (t, L.param, x); }; a.add ((L.param < 0 ? juce::String ("MIX") : juce::String::fromUTF8 (mod (t).spec[(size_t) L.param].label)) + " di " + mod (t).name + ": " + v (L.from) + U (" \xe2\x86\x92 ") + v (L.to)); }
    if (M.n > 2) a.add ("e altri " + juce::String (M.n - 2)); return a.joinIntoString ("\n");
}
// una riga in basso che dice cosa fa la cosa sotto il mouse
juce::String Editor::helpAt (juce::Point<float> p) const
{
    if (presetR.contains (p) || prevR.contains (p) || nextR.contains (p)) return U ("Preset: catene gia' pronte, divise per strumento."); if (saveR.contains (p)) return U ("Salva la catena di adesso fra i tuoi preset."); if (diceR.contains (p)) return U ("Dado: inventa una catena nuova da zero. Cambia tutte le carte."); if (initR.contains (p)) return U ("Init: toglie tutto, il suono passa intatto.");
    if (inR.contains (p)) return U ("Volume in entrata. Trascina su e giu', doppio clic = 0."); if (mixR.contains (p)) return U ("Mix generale: 0% = suono originale, 100% = tutta la catena. Trascina su e giu'."); if (outR.contains (p)) return U ("Volume in uscita. Trascina su e giu', doppio clic = 0.");
    for (int k = 1; k < kSlots; ++k) if (parR[k].contains (p)) return proc.slots[k].par.load() ? U ("In parallelo: questa carta riceve lo stesso suono di quella prima e si sommano. Clic = torna in fila.") : U ("In fila: il suono esce dalla carta prima ed entra in questa. Clic = in parallelo.");
    for (int k = 0; k < kSlots; ++k) if (cardR[k].contains (p)) { const int t = proc.slots[k].type.load(); if (t <= 0) return U ("Posto libero: clic per scegliere un effetto."); if (lampR[k].contains (p)) return U ("Accende e spegne ") + mod (t).name + "."; if (cardMixR (k).contains (p)) return U ("Mix di ") + mod (t).name + U (": trascina a destra e a sinistra. Doppio clic = valore iniziale."); return mod (t).name + ": " + mod (t).desc + U ("  Trascinala per spostarla."); }
    for (int i = 0; i < 8 && i < (int) Processor::quickChains().size(); ++i) if (quickR[i].contains (p)) { const auto& q = presets()[(size_t) Processor::quickChains()[(size_t) i]]; return U ("Catena pronta ") + U (q.name) + ": " + U (q.desc) + U ("  Un clic sostituisce le carte che ci sono."); }
    for (int m = 0; m < kMacros; ++m) { if (macroR[m].contains (p)) return proc.macros[m].n > 0 ? U ("Macro ") + juce::String (m + 1) + U (": girala e si muovono insieme i comandi scritti accanto. In Ableton la puoi automatizzare.") : U ("Macro libera: tasto destro su una manopola o sul MIX, poi Collega alla macro ") + juce::String (m + 1) + "."; if (macroNameR[m].contains (p)) return U ("Cosa muove la macro ") + juce::String (m + 1) + U (": clic per vedere o togliere i collegamenti."); }
    if (showBrowser || proc.slots[sel].type.load() <= 0) return {};
    if (onR.contains (p)) return U ("Accende e spegne solo questo effetto."); if (sDiceR.contains (p)) return U ("Dado: cambia a caso le manopole di questo effetto."); if (changeR.contains (p)) return U ("Mette un altro effetto in questa carta."); if (dupR.contains (p)) return U ("Aggiunge una copia di questo effetto subito dopo."); if (removeR.contains (p)) return U ("Toglie questo effetto dalla catena.");
    if (slotMixR.contains (p)) { const int m = proc.macroOf (sel, -1); return U ("Quanto si sente questo effetto: trascina. Doppio clic = valore iniziale, tasto destro = collega a una macro.") + (m >= 0 ? U (" Adesso si muove insieme alla macro ") + juce::String (m + 1) + "." : juce::String()); }
    if (chaosR.contains (p)) return U ("Caos: le manopole di questo effetto si spostano da sole a tempo. 0% = ferme."); if (chaosRateR.contains (p)) return U ("Ogni quanto il caos cambia: clic per scegliere.");
    if (padR.contains (p)) return U ("Pad: trascina il punto e muovi due comandi insieme (sceglili qui sotto)."); if (xSelR.contains (p) || ySelR.contains (p)) return U ("Quale comando muove questo lato del pad.");
    for (auto& k : knobHits) if (k.r.contains (p)) return U ("Trascina su e giu' (Shift = piano), doppio clic = valore iniziale, tasto destro = macro o pad."); return {};
}
void Editor::doMix (int k, float x) { proc.setEff (k, -1, x); repaint(); }
void Editor::paintBottom (juce::Graphics& g)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (0.0f, 778.0f, (float) W, 34.0f); g.setFont (fB (12.0f)); g.setColour (help.isEmpty() ? col::faint : col::ink); g.drawFittedText (help.isEmpty() ? U ("Passa il mouse su qualsiasi cosa: qui leggi cosa fa.") : help, juce::Rectangle<int> (24, 778, W - 120, 32), juce::Justification::centredLeft, 1, 0.75f);
    for (int m = 0; m < kMacros; ++m)
    {
        const char* id = m == 0 ? "m1" : m == 1 ? "m2" : m == 2 ? "m3" : "m4";
        knob (g, macroR[m], pv01 (proc, id), juce::String ("M") + juce::String (m + 1), juce::String (juce::roundToInt (pv01 (proc, id) * 100)) + "%", col::gold, false);
        auto nr = macroNameR[m];
        g.setFont (fW (10.0f)); g.setColour (proc.macros[m].n > 0 ? col::ink : col::faint); g.drawFittedText (proc.macros[m].n > 0 ? proc.macros[m].name : U ("LIBERA"), nr.withHeight (20).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        g.setFont (fB (9.5f)); g.setColour (col::sub); g.drawFittedText (linkText (m), nr.withTrimmedTop (21).withHeight (52).toNearestInt(), juce::Justification::topLeft, 4, 0.85f);
    }
    const auto& Q = Processor::quickChains();
    for (int i = 0; i < 8 && i < (int) Q.size(); ++i)
    {
        const auto& pr = presets()[(size_t) Q[(size_t) i]]; const bool cur = proc.presetIndex == Q[(size_t) i];
        const int cat = pr.slots.empty() ? 0 : mod (juce::jmax (0, findMod (pr.slots.back().id))).cat; const auto c = catColour (cat);
        auto r = quickR[i]; g.setColour (cur ? c.withAlpha (0.3f) : col::panel2); g.fillRoundedRectangle (r, 6); g.setColour (cur ? c : col::line.brighter (0.2f)); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1.0f);
        g.setColour (c); g.fillRoundedRectangle (r.getX() + 6, r.getY() + 8, 3, r.getHeight() - 16, 1.5f);
        g.setFont (fL (7.5f)); g.setColour (col::ink); g.drawFittedText (juce::String::fromUTF8 (pr.name), r.withTrimmedLeft (14).reduced (2, 0).toNearestInt(), juce::Justification::centredLeft, 2, 0.75f);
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
    {   // barra in alto
        g.setColour (col::panel2); g.fillRoundedRectangle (presetR, 8); g.setColour (col::line.brighter (0.2f)); g.drawRoundedRectangle (presetR.reduced (0.5f), 8, 1.0f);
        const int pi = proc.presetIndex; const juce::String cat = pi >= 0 ? juce::String (pcatName (presets()[(size_t) pi].cat)) : juce::String ("PRESET");
        g.setFont (fL (7.0f)); g.setColour (col::sub); g.drawText (cat, presetR.withTrimmedLeft (12).withHeight (13).translated (0, 3), juce::Justification::centredLeft);
        g.setFont (fW (12.0f)); g.setColour (col::ink); g.drawFittedText (proc.presetName, presetR.withTrimmedLeft (12).withTrimmedRight (24).withTrimmedTop (13).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour (col::sub); g.setFont (fB (11.0f)); g.drawText (U ("\xe2\x96\xbe"), presetR.withTrimmedRight (10), juce::Justification::centredRight);
        btn (g, prevR, "<", false, col::ink, 11.0f); btn (g, nextR, ">", false, col::ink, 11.0f);
        btn (g, saveR, U ("SALVA"), false, col::ink, 8.5f); btn (g, diceR, U ("DADO"), true, col::gold, 8.5f); btn (g, initR, U ("INIT"), false, col::ink, 8.5f);
        auto mini = [&] (juce::Rectangle<float> r, const char* lab, float v01, const juce::String& val)
        {
            const float cx = r.getCentreX(), cy = r.getY() + 16, rad = 13; const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, av = a0 + (a1 - a0) * v01;
            juce::Path tr; tr.addCentredArc (cx, cy, rad, rad, 0, a0, a1, true); g.setColour (col::line); g.strokePath (tr, juce::PathStrokeType (3.0f));
            juce::Path ar; ar.addCentredArc (cx, cy, rad, rad, 0, a0, av, true); g.setColour (col::ink); g.strokePath (ar, juce::PathStrokeType (3.0f));
            g.setFont (fL (6.5f)); g.setColour (col::sub); g.drawText (lab, juce::Rectangle<float> (cx - 20, cy - 5, 40, 10), juce::Justification::centred);
            g.setFont (fN (8.5f)); g.setColour (col::ink); g.drawText (val, juce::Rectangle<float> (r.getX() - 10, cy + rad + 4, r.getWidth() + 20, 11), juce::Justification::centred);
        };
        const float vi = proc.pv ("in"), vo = proc.pv ("out"), vm = proc.pv ("mix");
        mini (inR, "IN", (vi + 24) / 48, (vi > 0 ? "+" : "") + juce::String (vi, 1)); mini (mixR, "MIX", vm, juce::String (juce::roundToInt (vm * 100)) + "%"); mini (outR, "OUT", (vo + 24) / 48, (vo > 0 ? "+" : "") + juce::String (vo, 1));
        const float ol = juce::Decibels::gainToDecibels (proc.outLvl.load() * 1.414f + 1e-6f); const float t = juce::jlimit (0.0f, 1.0f, (ol + 48) / 48);
        g.setColour (col::bg0); g.fillRoundedRectangle (1140, 12, 6, 40, 3); g.setColour (ol > -1 ? juce::Colour (0xffff5a5a) : catColour (C_FILTRI)); g.fillRoundedRectangle (1140, 12 + 40 * (1 - t), 6, 40 * t, 3);
        const float il = juce::Decibels::gainToDecibels (proc.inLvl.load() * 1.414f + 1e-6f); const float ti = juce::jlimit (0.0f, 1.0f, (il + 48) / 48);
        g.setColour (col::bg0); g.fillRoundedRectangle (1150, 12, 6, 40, 3); g.setColour (col::sub); g.fillRoundedRectangle (1150, 12 + 40 * (1 - ti), 6, 40 * ti, 3);
    }
    if (showBrowser && browserFor >= 0) paintBrowser (g); else { paintFace (g); paintPad (g); }
    for (int k = 0; k < kSlots; ++k) paintCard (g, k);
    paintBottom (g);
    if (proc.latencyNow > 0) { g.setFont (fB (9.0f)); g.setColour (col::faint); g.drawText (U ("latenza ") + juce::String (proc.latencyNow) + U (" campioni"), juce::Rectangle<float> (W - 300.0f, 486, 280, 12), juce::Justification::centredRight); }
}
// ------------------------------------------------------------------------------------------------ menu
void Editor::presetMenu()
{
    juce::PopupMenu m; juce::PopupMenu sub[kPCats], mine;
    const auto& P = presets(); for (int i = 0; i < (int) P.size(); ++i) sub[P[(size_t) i].cat].addItem (i + 1, juce::String::fromUTF8 (P[(size_t) i].name), true, i == proc.presetIndex);
    for (int c = 0; c < kPCats; ++c) m.addSubMenu (pcatName (c), sub[c]);
    const auto files = proc.userPresets(); for (int i = 0; i < files.size(); ++i) mine.addItem (20000 + i, files[i].getFileNameWithoutExtension());
    m.addSeparator(); m.addSubMenu (U ("I MIEI"), mine, files.size() > 0);
    m.addSeparator(); m.addItem (10000, U ("INIT (catena vuota)")); m.addItem (10001, U ("DADO: catena casuale")); m.addItem (10002, U ("Salva la catena come preset..."));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal ((presetR * scaler.s).toNearestInt())), [this, files] (int r)
    {
        if (r == 10000) proc.initChain(); else if (r == 10001) proc.randomChain(); else if (r == 10002) { savePreset(); return; }
        else if (r >= 20000) proc.loadUserPreset (files[r - 20000]); else if (r > 0) proc.loadPreset (r - 1);
        showBrowser = false; trail.clear(); repaint();
    });
}
void Editor::savePreset()
{
    askName = std::make_unique<juce::AlertWindow> (U ("Salva preset"), U ("Nome della catena:"), juce::MessageBoxIconType::NoIcon, this);
    askName->addTextEditor ("n", proc.presetName == "INIT" || proc.presetName == "DADO" ? juce::String() : proc.presetName);
    askName->addButton (U ("Salva"), 1, juce::KeyPress (juce::KeyPress::returnKey)); askName->addButton (U ("Annulla"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    askName->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int r) { if (r == 1 && askName) proc.saveUserPreset (askName->getTextEditorContents ("n")); askName.reset(); repaint(); }), false);
}
void Editor::cardMenu (int k)
{
    juce::PopupMenu m; const bool empty = proc.slots[k].type.load() <= 0;
    m.addItem (1, U ("Scegli / cambia elemento")); m.addItem (2, U ("Dado su questo elemento"), ! empty); m.addItem (3, U ("Duplica"), ! empty); m.addItem (4, U ("Acceso"), ! empty, proc.slots[k].on.load());
    m.addItem (5, U ("In parallelo con la precedente"), k > 0 && ! empty, proc.slots[k].par.load()); m.addSeparator(); m.addItem (6, U ("Togli"), ! empty);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, k] (int r)
    {
        if (r == 1) { browserFor = k; showBrowser = true; if (proc.slots[k].type.load() > 0) browserCat = mod (proc.slots[k].type.load()).cat; } else if (r == 2) proc.randomizeSlot (k); else if (r == 3) proc.duplicateSlot (k);
        else if (r == 4) proc.slots[k].on = ! proc.slots[k].on.load(); else if (r == 5) proc.slots[k].par = ! proc.slots[k].par.load(); else if (r == 6) proc.clearSlot (k);
        repaint();
    });
}
void Editor::knobMenu (int param)
{
    juce::PopupMenu m; const int s = sel;
    for (int q = 0; q < kMacros; ++q) m.addItem (1 + q, U ("Collega alla macro ") + juce::String (q + 1) + " (" + proc.macros[q].name + ")");
    m.addItem (9, U ("Scollega dalle macro")); m.addSeparator();
    if (param >= 0) { m.addItem (11, U ("Sull'asse X del pad")); m.addItem (12, U ("Sull'asse Y del pad")); m.addItem (10, U ("Valore iniziale")); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, s, param] (int r)
    {
        if (r >= 1 && r <= kMacros)
        {
            const float cur = proc.effective (s, param);
            proc.addLink (r - 1, s, param, cur, cur < 0.5f ? juce::jmin (1.0f, cur + 0.6f) : juce::jmax (0.0f, cur - 0.6f)); if (proc.macros[r - 1].n == 1) if (auto* q = proc.apvts.getParameter ("m" + juce::String (r))) q->setValueNotifyingHost (0.0f);   // parte da dove sta il comando
            if (proc.macros[r - 1].n > 1) proc.setEff (s, param, cur);
            if (proc.macros[r - 1].name.startsWith ("MACRO")) proc.macros[r - 1].name = param < 0 ? mod (proc.slots[s].type.load()).name : juce::String::fromUTF8 (mod (proc.slots[s].type.load()).spec[(size_t) param].label);
        }
        else if (r == 9) { for (int q = 0; q < kMacros; ++q) for (int i = proc.macros[q].n - 1; i >= 0; --i) if (proc.macros[q].links[i].slot == s && proc.macros[q].links[i].param == param) proc.removeLink (q, i); }
        else if (r == 10 && param >= 0) { const auto& sp = mod (proc.slots[s].type.load()).spec[(size_t) param]; proc.setEff (s, param, jpre::specNorm (sp, sp.def)); }
        else if (r == 11) proc.slots[s].xP = param; else if (r == 12) proc.slots[s].yP = param;
        trail.clear(); repaint();
    });
}
void Editor::axisMenu (bool x)
{
    const int t = proc.slots[sel].type.load(); if (t <= 0) return;
    juce::PopupMenu m; const int cur = x ? proc.slots[sel].xP.load() : proc.slots[sel].yP.load();
    for (int i : visibleParams (t)) { const auto& q = mod (t).spec[(size_t) i]; if (q.fmt == jpre::F_BOOL) continue; m.addItem (i + 1, juce::String::fromUTF8 (q.label), true, i == cur); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, x] (int r) { if (r > 0) { if (x) proc.slots[sel].xP = r - 1; else proc.slots[sel].yP = r - 1; trail.clear(); repaint(); } });
}
void Editor::linksMenu (int mi)
{
    juce::PopupMenu m; const auto& M = proc.macros[mi];
    if (M.n == 0) m.addItem (-1, U ("Nessun legame: tasto destro su un comando per collegarlo"), false);
    for (int i = 0; i < M.n; ++i)
    {
        const auto& L = M.links[i]; const int t = proc.slots[L.slot].type.load();
        const juce::String pn = L.param < 0 ? U ("MIX") : (t > 0 ? juce::String::fromUTF8 (mod (t).spec[(size_t) L.param].label) : juce::String());
        const juce::String a = L.param < 0 ? juce::String (juce::roundToInt (L.from * 100)) + "%" : paramText (t, L.param, L.from), b = L.param < 0 ? juce::String (juce::roundToInt (L.to * 100)) + "%" : paramText (t, L.param, L.to);
        m.addItem (1 + i, U ("Togli: ") + juce::String (L.slot + 1) + " " + (t > 0 ? mod (t).name : juce::String ("--")) + "  " + pn + "  " + a + U (" \xe2\x86\x92 ") + b);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, mi] (int r) { if (r > 0) proc.removeLink (mi, r - 1); repaint(); });
}
void Editor::setPad (juce::Point<float> p)
{
    const int xi = proc.slots[sel].xP.load(), yi = proc.slots[sel].yP.load(); if (xi < 0 || yi < 0) return;
    proc.setEff (sel, xi, (p.x - padR.getX()) / padR.getWidth()); proc.setEff (sel, yi, (padR.getBottom() - p.y) / padR.getHeight());
}
// ------------------------------------------------------------------------------------------------ mouse
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; drag = D_NONE; dragMoved = false; dragY = p.y; dragX = p.x;
    const bool right = e.mods.isPopupMenu();
    if (presetR.contains (p)) { presetMenu(); return; }
    if (prevR.contains (p) || nextR.contains (p)) { const int n = (int) presets().size(); const int i = proc.presetIndex < 0 ? (prevR.contains (p) ? n - 1 : 0) : (proc.presetIndex + (prevR.contains (p) ? n - 1 : 1)) % n; proc.loadPreset (i); showBrowser = false; trail.clear(); repaint(); return; }
    if (diceR.contains (p)) { proc.randomChain(); showBrowser = false; sel = 0; proc.scopeSlot = 0; trail.clear(); repaint(); return; }
    if (initR.contains (p)) { proc.initChain(); showBrowser = false; repaint(); return; }
    if (saveR.contains (p)) { savePreset(); return; }
    if (inR.contains (p)) { drag = D_IN; dragStart = pv01 (proc, "in"); return; }
    if (outR.contains (p)) { drag = D_OUT; dragStart = pv01 (proc, "out"); return; }
    if (mixR.contains (p)) { drag = D_MIX; dragStart = pv01 (proc, "mix"); return; }
    for (int k = 1; k < kSlots; ++k) if (parR[k].contains (p)) { if (proc.slots[k].type.load() > 0) proc.slots[k].par = ! proc.slots[k].par.load(); repaint(); return; }
    for (int k = 0; k < kSlots; ++k)
    {
        if (lampR[k].contains (p) && proc.slots[k].type.load() > 0) { proc.slots[k].on = ! proc.slots[k].on.load(); repaint(); return; }
        if (cardR[k].contains (p))
        {
            sel = k; proc.scopeSlot = k; trail.clear();
            if (right) { cardMenu (k); return; }
            if (proc.slots[k].type.load() <= 0) { browserFor = k; showBrowser = true; }
            else if (cardMixR (k).expanded (6, 3).contains (p)) { showBrowser = false; drag = D_CARDMIX; dragFrom = k; const auto mr = cardMixR (k); doMix (k, (p.x - mr.getX()) / mr.getWidth()); }
            else { showBrowser = false; drag = D_CARD; dragFrom = k; dropAt = k; }
            repaint(); return;
        }
    }
    for (int i = 0; i < 8 && i < (int) Processor::quickChains().size(); ++i) if (quickR[i].contains (p)) { proc.loadPreset (Processor::quickChains()[(size_t) i]); showBrowser = false; sel = 0; proc.scopeSlot = 0; trail.clear(); repaint(); return; }
    for (int m = 0; m < kMacros; ++m)
    {
        if (macroNameR[m].contains (p)) { linksMenu (m); return; }
        if (macroR[m].contains (p)) { drag = D_MACRO; dragParam = m; dragStart = pv01 (proc, m == 0 ? "m1" : m == 1 ? "m2" : m == 2 ? "m3" : "m4"); return; }
    }
    if (showBrowser)
    {
        if (closeR.contains (p)) { showBrowser = false; repaint(); return; }
        for (int c = 0; c < kCats; ++c) if (catR[c].contains (p)) { browserCat = c; repaint(); return; }
        for (auto& h : modHits) if (h.r.contains (p)) { proc.setModule (browserFor, h.type); sel = browserFor; proc.scopeSlot = sel; showBrowser = false; trail.clear(); repaint(); return; }
        return;
    }
    if (proc.slots[sel].type.load() > 0)
    {
        auto& S = proc.slots[sel];
        if (onR.contains (p)) { S.on = ! S.on.load(); repaint(); return; }
        if (sDiceR.contains (p)) { proc.randomizeSlot (sel); repaint(); return; }
        if (changeR.contains (p)) { browserFor = sel; browserCat = mod (S.type.load()).cat; showBrowser = true; repaint(); return; }
        if (dupR.contains (p)) { proc.duplicateSlot (sel); repaint(); return; }
        if (removeR.contains (p)) { proc.clearSlot (sel); repaint(); return; }
        if (chaosRateR.contains (p)) { S.chaosRate = (S.chaosRate.load() + 1) % 5; repaint(); return; }
        if (slotMixR.expanded (6, 5).contains (p)) { if (right) { knobMenu (-1); return; } drag = D_SLOTMIX; doMix (sel, (p.x - slotMixR.getX()) / slotMixR.getWidth()); return; }
        if (chaosR.expanded (3, 5).contains (p)) { drag = D_CHAOS; S.chaos = juce::jlimit (0.0f, 1.0f, (p.x - chaosR.getX()) / chaosR.getWidth()); repaint(); return; }
        if (xSelR.contains (p)) { axisMenu (true); return; }
        if (ySelR.contains (p)) { axisMenu (false); return; }
        if (padR.contains (p)) { drag = D_PAD; setPad (p); repaint(); return; }
        for (auto& k : knobHits) if (k.r.contains (p)) { if (right) { knobMenu (k.param); return; } drag = D_KNOB; dragParam = k.param; dragStart = proc.effective (sel, k.param); return; }
    }
}
void Editor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; const float dy = (dragY - p.y) / (e.mods.isShiftDown() ? 600.0f : 160.0f);
    if (std::abs (p.y - dragY) > 2 || std::abs (p.x - dragX) > 2) dragMoved = true;
    auto setHost = [&] (const char* id) { if (! dragMoved) return; proc.apvts.getParameter (id)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, dragStart + dy)); };
    auto& S = proc.slots[sel];
    switch (drag)
    {
        case D_KNOB: if (dragMoved) proc.setEff (sel, dragParam, dragStart + dy); break;
        case D_SLOTMIX: doMix (sel, (p.x - slotMixR.getX()) / slotMixR.getWidth()); break;
        case D_CARDMIX: { const auto m = cardMixR (dragFrom); doMix (dragFrom, (p.x - m.getX()) / m.getWidth()); break; }
        case D_CHAOS: S.chaos = juce::jlimit (0.0f, 1.0f, (p.x - chaosR.getX()) / chaosR.getWidth()); break;
        case D_PAD: setPad (p); break;
        case D_MACRO: setHost (dragParam == 0 ? "m1" : dragParam == 1 ? "m2" : dragParam == 2 ? "m3" : "m4"); break;
        case D_IN: setHost ("in"); break; case D_OUT: setHost ("out"); break; case D_MIX: setHost ("mix"); break;
        case D_CARD: { int best = dragFrom; for (int k = 0; k < kSlots; ++k) if (p.x >= cardR[k].getX() - 8 && p.x < cardR[k].getRight() + 8) best = k; dropAt = best; break; }
        default: break;
    }
    repaint();
}
void Editor::mouseUp (const juce::MouseEvent&)
{
    if (drag == D_CARD && dragMoved && dropAt != dragFrom && dropAt >= 0) { proc.moveSlot (dragFrom, dropAt); sel = dropAt; proc.scopeSlot = sel; }
    drag = D_NONE; dragMoved = false; repaint();
}
void Editor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s;
    if (! showBrowser && proc.slots[sel].type.load() > 0)
        for (auto& k : knobHits) if (k.r.contains (p)) { const auto& sp = mod (proc.slots[sel].type.load()).spec[(size_t) k.param]; proc.setEff (sel, k.param, jpre::specNorm (sp, sp.def)); repaint(); return; }
    for (int k = 0; k < kSlots; ++k) if (proc.slots[k].type.load() > 0 && (cardMixR (k).contains (p) || (k == sel && ! showBrowser && slotMixR.contains (p)))) { doMix (k, mod (proc.slots[k].type.load()).defMix); return; }
    if (! showBrowser && proc.slots[sel].type.load() > 0 && chaosR.contains (p)) { proc.slots[sel].chaos = 0; repaint(); return; }
    if (inR.contains (p)) proc.apvts.getParameter ("in")->setValueNotifyingHost (0.5f);
    if (outR.contains (p)) proc.apvts.getParameter ("out")->setValueNotifyingHost (0.5f);
    if (mixR.contains (p)) proc.apvts.getParameter ("mix")->setValueNotifyingHost (1.0f);
}
void Editor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto p = e.position / scaler.s; const float d = w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.08f);
    if (! showBrowser && proc.slots[sel].type.load() > 0) for (auto& k : knobHits) if (k.r.contains (p)) { proc.setEff (sel, k.param, proc.effective (sel, k.param) + d); repaint(); return; }
    if (! showBrowser && proc.slots[sel].type.load() > 0 && slotMixR.contains (p)) { doMix (sel, proc.effective (sel, -1) + d); return; } for (int k = 0; k < kSlots; ++k) if (proc.slots[k].type.load() > 0 && cardMixR (k).contains (p)) { doMix (k, proc.effective (k, -1) + d); return; }
    if (mixR.contains (p)) { auto* q = proc.apvts.getParameter ("mix"); q->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, q->getValue() + d)); repaint(); return; }
    for (int m = 0; m < kMacros; ++m) if (macroR[m].contains (p)) { auto* q = proc.apvts.getParameter ("m" + juce::String (m + 1)); q->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, q->getValue() + d)); repaint(); return; }
}
void Editor::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; int h = -1, hc = -1;
    if (showBrowser) for (auto& m : modHits) if (m.r.contains (p)) h = m.type;
    for (int k = 0; k < kSlots; ++k) if (cardR[k].contains (p)) hc = k;
    if (h != hoverMod || hc != hoverCard) { hoverMod = h; hoverCard = hc; repaint(); }
    bool hand = presetR.contains (p) || prevR.contains (p) || nextR.contains (p) || diceR.contains (p) || initR.contains (p) || saveR.contains (p) || h > 0 || hc >= 0 || padR.contains (p);
    for (auto& r : macroR) hand |= r.contains (p); for (auto& r : macroNameR) hand |= r.contains (p); for (auto& r : quickR) hand |= r.contains (p);
    for (auto& k : knobHits) hand |= k.r.contains (p);
    { const auto h2 = helpAt (p); if (h2 != help) { help = h2; repaint(); } } bool bar1 = ! showBrowser && proc.slots[sel].type.load() > 0 && (slotMixR.contains (p) || chaosR.contains (p)); for (int k = 0; k < kSlots; ++k) bar1 |= proc.slots[k].type.load() > 0 && cardMixR (k).contains (p); if (bar1) { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); return; }
    setMouseCursor (hand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}
void Editor::timerCallback() { phase += 1.0f / 30; repaint(); }
}
