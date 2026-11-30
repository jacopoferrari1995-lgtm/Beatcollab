#include "AlleyEditor.h"
#include "CompGuide.h"

namespace jc
{
using namespace alley;
juce::Colour alley::stageCol (int s) { static const juce::Colour c[kStages] = { PK, CY, PU, YE, GN, juce::Colour (0xffff7a3d) }; return c[juce::jlimit (0, kStages - 1, s)]; }
namespace
{
const float VX = 620, VY = 420;
const juce::Rectangle<float> SCREEN { 26, 384, 372, 196 }, RATIO { 430, 196, 380, 46 }, PSIGN { 450, 252, 340, 30 }, WIN { 420, 292, 400, 240 }, BOARD { 440, 600, 320, 190 }, VEND { 1000, 612, 200, 180 };
juce::Rectangle<float> stageR (int k) { return { 1090, 40 + k * 94.0f, 128, 86 }; }
const char* kana[kStages] = { "\xe3\x82\xa8\xe3\x83\x95", "\xe3\x82\xaa\xe3\x83\x97\xe3\x83\x88", "\xe3\x83\x90\xe3\x82\xb9", "\xe3\x82\xaa\xe3\x83\xbc\xe3\x83\x86\xe3\x82\xa3", "\xe3\x83\x9f\xe3\x83\xa5\xe3\x83\xbc", "\xe3\x83\x87\xe3\x82\xa3\xe3\x82\xb9" };
}
void text (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centred)
{ g.setFont (f); g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f); }
namespace
{
void glowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, float on, juce::Justification j = juce::Justification::centred)
{
    g.setFont (f);
    for (int i = 3; i >= 1 && on > 0.02f; --i) { g.setColour (c.withAlpha (0.09f * on)); for (int a = 0; a < 8; ++a) g.drawFittedText (t, r.translated (std::cos (a * 0.785f) * i * 1.5f, std::sin (a * 0.785f) * i * 1.5f).toNearestInt(), j, 1, 0.6f); }
    g.setColour (on > 0.02f ? c.interpolatedWith (juce::Colours::white, 0.45f * on) : c.withMultipliedBrightness (0.45f)); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f);
}
void tube (juce::Graphics& g, const juce::Path& p, juce::Colour c, float on, float w)
{
    if (on > 0.02f) for (int i = 4; i >= 1; --i) { g.setColour (c.withAlpha (0.08f * on)); g.strokePath (p, juce::PathStrokeType (w + i * 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.setColour (on > 0.02f ? c.interpolatedWith (juce::Colours::white, 0.4f * on) : c.withMultipliedSaturation (0.4f).withMultipliedBrightness (0.35f));
    g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void plate (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour edge, float on, float rad = 6)
{
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (r.translated (5, 6), rad);
    juce::ColourGradient pg (juce::Colour (0xff16123a), r.getX(), r.getY(), juce::Colour (0xff0b0920), r.getX(), r.getBottom(), false); g.setGradientFill (pg); g.fillRoundedRectangle (r, rad);
    juce::Path p; p.addRoundedRectangle (r.reduced (3), rad - 1); tube (g, p, edge, on, 1.8f);
}
}

// =============================================================================================== manopola
void AKnob::paint (juce::Graphics& g)
{
    if (prm == nullptr) return;
    const float w = (float) getWidth(), h = (float) getHeight(), v = prm->getValue(), a0 = -2.36f, a1 = 2.36f, av = a0 + (a1 - a0) * v;
    const bool hov = isMouseOverOrDragging() && enabled;
    const float S = juce::jmin (w - 20, h - 42), cx = w * 0.5f, cy = 4 + S * 0.5f + 4, R = S * 0.5f;
    { juce::Path bgA; bgA.addCentredArc (cx, cy, R, R, 0, a0, a1, true); g.setColour (juce::Colour (0xff2c2456)); g.strokePath (bgA, juce::PathStrokeType (4.0f)); }
    if (enabled)
    {
        const float from = bipolar ? 0.0f : a0;
        juce::Path arc; arc.addCentredArc (cx, cy, R, R, 0, juce::jmin (from, av), juce::jmax (from, av), true);
        g.setColour (col.withAlpha (0.28f)); g.strokePath (arc, juce::PathStrokeType (10.0f)); g.setColour (col); g.strokePath (arc, juce::PathStrokeType (4.0f));
    }
    const float r2 = R * 0.72f;
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (cx - r2 + 2, cy - r2 + 4, r2 * 2, r2 * 2);
    { juce::ColourGradient kg (juce::Colour (0xffe6e2f2), cx - r2 * 0.4f, cy - r2 * 0.6f, juce::Colour (0xff3e3658), cx + r2 * 0.6f, cy + r2, true); g.setGradientFill (kg); g.fillEllipse (cx - r2, cy - r2, r2 * 2, r2 * 2); }
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillEllipse (cx - r2 * 0.55f, cy - r2 * 0.7f, r2 * 0.6f, r2 * 0.35f);
    g.setColour (enabled ? col.darker (0.2f) : juce::Colour (0xff6a6488)); g.drawLine (cx + std::sin (av) * r2 * 0.2f, cy - std::cos (av) * r2 * 0.2f, cx + std::sin (av) * r2 * 0.9f, cy - std::cos (av) * r2 * 0.9f, 3.0f);
    const juce::String t = text ? text() : prm->getCurrentValueAsText();
    glowText (g, label, { -10, h - 32, w + 20, 16 }, raj (14.0f, 0.1f), hov ? juce::Colours::white : (enabled ? WH : DIMC), 0.0f);
    jc::text (g, t, { -10, h - 17, w + 20, 16 }, raj (13.0f, 0.02f), enabled ? col.interpolatedWith (WH, 0.35f) : DIMC);
}
void AKnob::mouseDown (const juce::MouseEvent& e)
{
    if (! enabled || prm == nullptr) return;
    if (e.mods.isAltDown() || e.mods.isCommandDown()) { prm->setValueNotifyingHost (prm->getDefaultValue()); return; }
    start = prm->getValue(); drag = true; prm->beginChangeGesture();
}
void AKnob::mouseDrag (const juce::MouseEvent& e)
{
    if (! drag) return;
    float nv = start - e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 220.0f);
    if (steps > 1) nv = std::round (nv * (steps - 1)) / (steps - 1);
    prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, nv)); repaint();
}
void AKnob::mouseUp (const juce::MouseEvent&) { if (drag && prm != nullptr) prm->endChangeGesture(); drag = false; }
void AKnob::mouseDoubleClick (const juce::MouseEvent&) { if (enabled && prm != nullptr) prm->setValueNotifyingHost (prm->getDefaultValue()); }
void AKnob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wd)
{
    if (! enabled || prm == nullptr) return;
    const float dy = wd.isReversed ? -wd.deltaY : wd.deltaY;
    if (steps > 1) { const float st = 1.0f / (steps - 1); prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, prm->getValue() + (dy > 0 ? st : -st))); }
    else prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, prm->getValue() + juce::jlimit (-0.05f, 0.05f, dy * 0.08f)));
}

// =============================================================================================== scena fissa (cielo, palazzi, muri, strada)
void AlleyEditor::drawStatic (juce::Graphics& g, float night)
{
    juce::Random r (31);
    // cielo: col MIX va dall'alba (rosa-arancio) alla notte (blu-viola)
    const juce::Colour top = juce::Colour (0xffff8a6a).interpolatedWith (juce::Colour (0xff1e1e78), night), bot = juce::Colour (0xffffc2a0).interpolatedWith (juce::Colour (0xff5a32c8), night);
    { juce::ColourGradient sky (top, 0, 0, bot, 0, 480, false); g.setGradientFill (sky); g.fillRect (0, 0, W, 480); }
    // luna di notte, sole all'alba
    {
        const float mx = 640, my = 80;
        if (night > 0.35f) { const float a = (night - 0.35f) / 0.65f; g.setColour (juce::Colours::white.withAlpha (0.9f * a)); g.fillEllipse (mx - 40, my - 40, 80, 80); g.setColour (top.withAlpha (a)); g.fillEllipse (mx - 22, my - 50, 80, 80);
                              juce::ColourGradient hl (juce::Colour (0x55c8c8ff).withMultipliedAlpha (a), mx, my, juce::Colour (0x00c8c8ff), mx + 90, my, true); g.setGradientFill (hl); g.fillEllipse (mx - 90, my - 90, 180, 180); }
        if (night < 0.65f) { const float a = (0.65f - night) / 0.65f; juce::ColourGradient sun (juce::Colour (0xffffe8b0).withAlpha (a), VX, 420, juce::Colour (0x00ff9060), VX, 300, true); g.setGradientFill (sun); g.fillEllipse (VX - 140, 300, 280, 240); }
    }
    // palazzi in fondo al vicolo
    for (int k = 0; k < 32; ++k)
    {
        const float x = 380 + r.nextFloat() * 460, w = 30 + r.nextFloat() * 40, hh = 80 + r.nextFloat() * 180;
        g.setColour (juce::Colour (0xff24206e).interpolatedWith (juce::Colour (0xff6a3a70), 1 - night)); g.fillRect (x, VY + 60 - hh, w, hh);
        for (float wy = VY + 66 - hh; wy < VY + 56; wy += 7)
            for (float wx = x + 3; wx < x + w - 3; wx += 6)
                if (r.nextFloat() < 0.12f) { const float p = r.nextFloat(); g.setColour ((p < 0.4f ? PK : p < 0.7f ? CY : juce::Colour (0xffffdc96)).withAlpha (0.7f * (0.4f + 0.6f * night))); g.fillRect (wx, wy, 2.0f, 3.0f); }
    }
    { juce::ColourGradient hz (juce::Colour (0x00788cff), VX, 300, juce::Colour (0x44788cff), VX, 440, false); g.setGradientFill (hz); g.fillRect (300.0f, 300.0f, 620.0f, 220.0f); }
    // cavi
    for (int k = 0; k < 10; ++k)
    {
        const float y0 = 60 + r.nextFloat() * 200; juce::Path c; c.startNewSubPath (0, y0);
        for (int t = 1; t <= 40; ++t) c.lineTo (t * 31.0f, y0 + 30 * std::sin (t / 40.0f * juce::MathConstants<float>::pi) + k);
        g.setColour (juce::Colour (0xff08061a)); g.strokePath (c, juce::PathStrokeType (1.4f + r.nextFloat() * 1.6f));
    }
    // muri del vicolo e mattoni in prospettiva
    juce::Path lw; lw.addQuadrilateral (0, 0, 420, 230, 420, 520, 0, 800);
    juce::Path rw; rw.addQuadrilateral ((float) W, 0, 800, 230, 800, 520, (float) W, 800);
    g.setColour (juce::Colour (0xff1a185a).interpolatedWith (juce::Colour (0xff3a2040), 1 - night)); g.fillPath (lw);
    g.setColour (juce::Colour (0xff16124c).interpolatedWith (juce::Colour (0xff321a36), 1 - night)); g.fillPath (rw);
    for (int k = 0; k < 14; ++k)
    {
        const float t = k / 14.0f;
        g.setColour (juce::Colour (0x40282478)); g.drawLine (0, 800 * t, 420, 230 + 290 * t, 1.0f); g.drawLine ((float) W, 800 * t, 800, 230 + 290 * t, 1.0f);
    }
    for (int k = 0; k < 9; ++k) { const float x = 40.0f + k * 42; g.setColour (juce::Colour (0x22000000)); g.drawLine (x, x * 0.55f, x, 800 - x * 0.67f, 1.0f); }
    // tubi sul muro destro
    { g.setColour (juce::Colour (0xff0e0c30)); juce::Path p; p.startNewSubPath (980, 0); p.lineTo (980, 760); g.strokePath (p, juce::PathStrokeType (7.0f)); g.setColour (juce::Colour (0x30ffffff)); g.drawLine (978, 0, 978, 760, 1.0f); }
    // strada bagnata
    juce::Path st; st.addQuadrilateral (0, 800, 420, 520, 800, 520, (float) W, 800);
    { juce::ColourGradient sg (juce::Colour (0xff14124a), VX, 520, juce::Colour (0xff07061c), VX, 800, false); g.setGradientFill (sg); g.fillPath (st); }
    for (int k = 0; k < 8; ++k) { const float t = std::pow (k / 8.0f, 1.6f); const float y = 520 + 280 * t; g.setColour (juce::Colour (0x18a0a0ff)); g.drawHorizontalLine ((int) y, VX - 190 - 430 * t, VX + 190 + 430 * t); }
    // pozzanghere (le riempie la luce delle insegne, dal vivo)
    for (int k = 0; k < 5; ++k) { const float px = 300 + k * 160 + r.nextFloat() * 40, py = 640 + r.nextFloat() * 120; g.setColour (juce::Colour (0x3018184a)); g.fillEllipse (px - 60, py - 10, 120, 20); }
    // insegna verticale スタジオコンプ (cornice; i caratteri li accende il disegno dal vivo)
    { const juce::Rectangle<float> vs (1010, 30, 60, 470); for (int d = 8; d > 0; --d) { g.setColour (juce::Colour::fromRGB ((juce::uint8) (30 + d * 2), 20, 70)); g.fillRoundedRectangle (vs.translated ((float) d, (float) d), 6); } g.setColour (juce::Colour (0xff100c28)); g.fillRoundedRectangle (vs, 6); }
    // vetrina in fondo e bracci delle insegne degli stadi
    for (int k = 0; k < kStages; ++k) { auto sr = stageR (k); g.setColour (juce::Colour (0xff50467a)); g.drawLine (sr.getRight(), sr.getCentreY(), sr.getRight() + 20, sr.getCentreY(), 3.0f); }
    { for (int d = 6; d > 0; --d) { g.setColour (juce::Colour (0xff140e3c)); g.fillRoundedRectangle (WIN.translated ((float) d, (float) d), 6); } }
    // lavagnetta sul marciapiede
    { juce::Path b; b.addQuadrilateral (BOARD.getX(), BOARD.getBottom(), BOARD.getX() + 40, BOARD.getY(), BOARD.getRight() - 40, BOARD.getY(), BOARD.getRight(), BOARD.getBottom()); g.setColour (juce::Colour (0xff1a1216)); g.fillPath (b);
      juce::Path b2; b2.addQuadrilateral (BOARD.getX() + 16, BOARD.getBottom() - 14, BOARD.getX() + 50, BOARD.getY() + 14, BOARD.getRight() - 50, BOARD.getY() + 14, BOARD.getRight() - 16, BOARD.getBottom() - 14);
      g.setColour (juce::Colour (0xff182224)); g.fillPath (b2); g.setColour (juce::Colour (0x22ffffff)); for (int i = 0; i < 30; ++i) { const float x = BOARD.getX() + 60 + r.nextFloat() * 200, y = BOARD.getY() + 30 + r.nextFloat() * 140; g.drawLine (x, y, x + r.nextFloat() * 30, y + r.nextFloat() * 4, 0.6f); } }
    // distributore automatico
    { g.setColour (juce::Colour (0xff080614)); g.fillRoundedRectangle (VEND.translated (-10, 6), 6);
      juce::ColourGradient vg (juce::Colour (0xffd23c82), VEND.getX(), VEND.getY(), juce::Colour (0xff8a1e5a), VEND.getRight(), VEND.getBottom(), false); g.setGradientFill (vg); g.fillRoundedRectangle (VEND, 6);
      g.setColour (juce::Colour (0xff140e28)); g.fillRoundedRectangle (VEND.getX() + 10, VEND.getY() + 10, 112, 160, 4);
      g.setColour (juce::Colour (0x40ffffff)); g.drawRoundedRectangle (VEND, 6, 1.0f); }
    // barra in alto (vetro scuro)
    { juce::ColourGradient tb (juce::Colour (0xc0060418), 0, 0, juce::Colour (0x00060418), 0, 48, false); g.setGradientFill (tb); g.fillRect (0, 0, W, 48); }
    text (g, "JACKPOT CYBERNET  //  STUDIO COMP", { 18, 10, 360, 18 }, raj (15.0f, 0.18f), CY.withAlpha (0.9f), juce::Justification::centredLeft);
    text (g, "stesso motore di Studio Comp, nel vicolo", { 18, 26, 360, 14 }, raj (11.0f, 0.06f), DIMC, juce::Justification::centredLeft);
}

// =============================================================================================== insegne vive
void AlleyEditor::drawArch (juce::Graphics& g, float on)
{
    // insegna ad arco sul muro sinistro, inclinata col muro; ON scende con la compressione
    g.saveState();
    g.addTransform (juce::AffineTransform::shear (0, 0.32f).translated (0, -20));
    const float cx = 230, cy = 300;
    const juce::Colour cols[3] = { PK, CY, PU };
    for (int i = 0; i < 3; ++i) { juce::Path a; const float rr = 190 - i * 28.0f; a.addCentredArc (cx, cy, rr, rr, 0, -1.25f, 1.25f, true); tube (g, a, cols[i], on * (i == 1 ? 1.0f : 0.85f), 3.2f); }
    const juce::String w = "STUDIO";
    for (int i = 0; i < w.length(); ++i)
    {
        const float a = -1.05f + i * 0.42f, x = cx + std::sin (a) * 118, y = cy - std::cos (a) * 118;
        g.saveState(); g.addTransform (juce::AffineTransform::rotation (a, x, y));
        glowText (g, w.substring (i, i + 1), { x - 26, y - 26, 52, 52 }, neon (44.0f), PK, on);
        g.restoreState();
    }
    glowText (g, "COMP", { cx - 110, cy - 46, 220, 56 }, neon (52.0f), CY, on);
    glowText (g, "JACKPOT DYNAMICS", { cx - 120, cy + 4, 240, 20 }, raj (16.0f, 0.2f), PK, on * 0.8f);
    g.restoreState();
}
void AlleyEditor::drawScreen (juce::Graphics& g)
{
    // vetrina-schermo sul muro sinistro: ingresso (riempito), uscita e riduzione dello stadio scelto
    g.saveState();
    g.addTransform (juce::AffineTransform::shear (0, 0.14f).translated (0, -4));
    const auto r = SCREEN; const auto c = stageCol (focus);
    g.setColour (juce::Colour (0xff3c3290)); g.fillRect (r.expanded (8));
    { juce::ColourGradient sg (juce::Colour (0xff14204a), r.getX(), r.getY(), juce::Colour (0xff080a1e), r.getX(), r.getBottom(), false); g.setGradientFill (sg); g.fillRect (r); }
    const int m = model (focus);
    text (g, "STADIO 0" + juce::String (focus + 1) + " // " + info (m).name, { r.getX() + 12, r.getY() + 6, 260, 22 }, dot (20.0f), CY, juce::Justification::centredLeft);
    const float gr = proc.gr[focus].load();
    glowText (g, juce::String (-gr, 1) + " dB", { r.getRight() - 120, r.getY() + 6, 110, 22 }, bung (18.0f), PK, 0.6f, juce::Justification::centredRight);
    auto in = r.reduced (10).withTrimmedTop (28);
    g.setColour (CY.withAlpha (0.08f)); for (int k = 1; k < 10; ++k) g.drawVerticalLine ((int) (in.getX() + in.getWidth() * k / 10), in.getY(), in.getBottom());
    const int NH = Processor::kHist, w0 = proc.hW.load(); auto at = [w0, NH] (int k) { return (w0 + k) % NH; };
    const float dx = in.getWidth() / (NH - 1);
    auto yLev = [&] (float db) { return in.getBottom() - juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f) * in.getHeight() * 0.8f; };
    juce::Path pin; pin.startNewSubPath (in.getX(), in.getBottom());
    for (int k = 0; k < NH; k += 2) pin.lineTo (in.getX() + k * dx, yLev (proc.hIn[at (k)].load()));
    pin.lineTo (in.getRight(), in.getBottom()); pin.closeSubPath(); g.setColour (juce::Colour (0x5a2840ff)); g.fillPath (pin);
    juce::Path po; for (int k = 0; k < NH; k += 2) { const float y = yLev (proc.hOut[at (k)].load()); if (k == 0) po.startNewSubPath (in.getX(), y); else po.lineTo (in.getX() + k * dx, y); }
    g.setColour (CY.withAlpha (0.3f)); g.strokePath (po, juce::PathStrokeType (5.0f)); g.setColour (CY); g.strokePath (po, juce::PathStrokeType (1.8f));
    juce::Path pg; for (int k = 0; k < NH; k += 2) { const float y = in.getY() + 4 + juce::jmin (30.0f, proc.hGr[focus][at (k)].load()) * 3.0f; if (k == 0) pg.startNewSubPath (in.getX(), y); else pg.lineTo (in.getX() + k * dx, y); }
    g.setColour (c.withAlpha (0.35f)); g.strokePath (pg, juce::PathStrokeType (5.0f)); g.setColour (c); g.strokePath (pg, juce::PathStrokeType (1.8f));
    for (float y = r.getY(); y < r.getBottom(); y += 3) { g.setColour (juce::Colours::black.withAlpha (0.2f)); g.drawHorizontalLine ((int) y, r.getX(), r.getRight()); }
    { juce::Path fr; fr.addRectangle (r.expanded (4)); tube (g, fr, CY, 0.7f, 2.0f); }
    g.restoreState();
}
void AlleyEditor::drawStageSign (juce::Graphics& g, int s)
{
    auto r = stageR (s); const auto c = stageCol (s);
    const bool on = sv (s, "on") > 0.5f, solo = sv (s, "solo") > 0.5f, sel = s == focus;
    // il neon cala con la riduzione e sfarfalla quando lo stadio schiaccia forte
    const float lit = on ? juce::jlimit (0.15f, 1.0f, 1.0f - grS[s] / 22.0f) * (flick[s] > 0 ? 0.25f : 1.0f) : 0.0f;
    plate (g, r, c, lit);
    if (sel) { g.setColour (juce::Colours::white.withAlpha (0.8f)); g.fillRect (r.getX() - 8, r.getY() + 10, 3.0f, r.getHeight() - 20); }
    text (g, "0" + juce::String (s + 1) + "  " + juce::String::fromUTF8 (kana[s]), { r.getX() + 12, r.getY() + 7, 100, 18 }, dot (14.0f), on ? c : DIMC, juce::Justification::centredLeft);
    glowText (g, on ? info (model (s)).name : "CHIUSO", { r.getX() + 12, r.getY() + 26, r.getWidth() - 20, 24 }, bung (on ? 15.0f : 14.0f), on ? c : DIMC, lit * 0.8f, juce::Justification::centredLeft);
    for (int j = 0; j < 8; ++j)
    {
        const bool l = on && grS[s] > j * 1.5f + 0.3f;
        g.setColour (l ? c : juce::Colour (0xff28244a)); g.fillRect (r.getX() + 12 + j * 13.0f, r.getY() + 56, 10.0f, 12.0f);
    }
    // solo
    auto so = hotR[H_SOLO0 + s];
    g.setColour (solo ? YE : juce::Colour (0xff28244a)); g.fillRoundedRectangle (so, 3); text (g, "S", so, bung (11.0f), solo ? juce::Colours::black : DIMC);
    // serranda: abbassata quando lo stadio e' spento
    if (! on)
    {
        auto sh = r.reduced (2);
        juce::ColourGradient mg (juce::Colour (0xff6a6680), sh.getX(), sh.getY(), juce::Colour (0xff2e2a40), sh.getX(), sh.getBottom(), false); g.setGradientFill (mg); g.fillRoundedRectangle (sh, 5);
        for (float y = sh.getY() + 5; y < sh.getBottom(); y += 6) { g.setColour (juce::Colours::black.withAlpha (0.35f)); g.drawHorizontalLine ((int) y, sh.getX() + 2, sh.getRight() - 2); g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawHorizontalLine ((int) y + 1, sh.getX() + 2, sh.getRight() - 2); }
        g.setColour (juce::Colour (0xff1a1828)); g.fillRoundedRectangle (sh.getCentreX() - 14, sh.getBottom() - 10, 28, 6, 2);
        text (g, "0" + juce::String (s + 1) + "  CHIUSO", sh.withTrimmedBottom (14), raj (13.0f, 0.2f), juce::Colours::white.withAlpha (0.55f));
        text (g, "clic per aprire", sh.withTrimmedTop (sh.getHeight() - 26).withTrimmedBottom (10), raj (10.0f), juce::Colours::white.withAlpha (0.4f));
    }
    else
    {   // maniglia per abbassare la serranda
        auto hs = hotR[H_SHUT0 + s]; g.setColour (juce::Colour (0xff3a3456)); g.fillRoundedRectangle (hs, 3);
        g.setColour (juce::Colours::white.withAlpha (0.6f)); g.drawLine (hs.getX() + 5, hs.getCentreY(), hs.getRight() - 5, hs.getCentreY(), 1.5f); g.drawArrow ({ hs.getCentreX(), hs.getY() + 3, hs.getCentreX(), hs.getBottom() - 2 }, 1.0f, 5, 4);
    }
}
void AlleyEditor::drawWindow (juce::Graphics& g)
{
    const int m = model (focus); const auto& I = info (m); const auto c = stageCol (focus);
    const bool on = sv (focus, "on") > 0.5f;
    // insegna del ratio
    plate (g, RATIO, CY, 0.8f);
    text (g, I.ratioLabel[0] ? juce::String (I.ratioLabel) : juce::String ("RATIO"), { RATIO.getX() + 14, RATIO.getY(), 120, RATIO.getHeight() }, raj (14.0f, 0.14f), CY, juce::Justification::centredLeft);
    const int nr = (m == RMS160) ? 0 : I.ratios.size(); const int curR = juce::roundToInt (sv (focus, m == SSLCH ? "mode" : "ratio"));
    if (nr == 0) text (g, "COMPRESSION sulla manopola", RATIO.withTrimmedLeft (120), raj (14.0f), DIMC);
    for (int k = 0; k < nr && k < 8; ++k)
    {
        auto rr = hotR[H_RATIO0 + k]; const bool cur = k == curR;
        if (cur) glowText (g, I.ratios[k], rr, bung (nr > 5 ? 13.0f : 18.0f), PK, 1.0f);
        else text (g, I.ratios[k], rr, bung (nr > 5 ? 12.0f : 16.0f), root.hot == H_RATIO0 + k ? WH : juce::Colour (0xff7a6eb0));
    }
    // insegna del preset
    plate (g, PSIGN, PK, 0.9f, 4);
    text (g, "<", hotR[H_PREV], raj (20.0f), root.hot == H_PREV ? juce::Colours::white : PK);
    text (g, ">", hotR[H_NEXT], raj (20.0f), root.hot == H_NEXT ? juce::Colours::white : PK);
    glowText (g, (proc.userName.isNotEmpty() ? proc.userName : proc.currentName()).toUpperCase(), hotR[H_NAME], raj (15.0f, 0.1f), PK, root.hot == H_NAME ? 0.9f : 0.5f);
    // vetrina
    { juce::ColourGradient wg (juce::Colour (0xff2a1e6e), WIN.getX(), WIN.getY(), juce::Colour (0xff100c2e), WIN.getX(), WIN.getBottom(), false); g.setGradientFill (wg); g.fillRoundedRectangle (WIN, 6); }
    { juce::Path p; p.addRoundedRectangle (WIN, 6); tube (g, p, PU, 0.9f, 2.0f); }
    text (g, "STADIO 0" + juce::String (focus + 1), { WIN.getX() + 12, WIN.getY() + 4, 110, 26 }, bung (14.0f), c, juce::Justification::centredLeft);
    { auto mr = hotR[H_MODEL]; g.setColour (c.withAlpha (root.hot == H_MODEL ? 0.35f : 0.2f)); g.fillRoundedRectangle (mr, 4); g.setColour (c); g.drawRoundedRectangle (mr, 4, 1.2f);
      text (g, juce::String (I.name) + juce::String::fromUTF8 ("  \xe2\x96\xbe"), mr, raj (15.0f, 0.1f), WH); }
    { auto pr = hotR[H_ON]; g.setColour (on ? GN.withAlpha (0.25f) : juce::Colour (0xff28244a)); g.fillRoundedRectangle (pr, 4); g.setColour (on ? GN : DIMC); g.drawRoundedRectangle (pr, 4, 1.2f); text (g, on ? "ON" : "OFF", pr, raj (13.0f), on ? GN : DIMC); }
    { auto so = hotR[H_SOLOW]; const bool s = sv (focus, "solo") > 0.5f; g.setColour (s ? YE : juce::Colour (0xff28244a)); g.fillRoundedRectangle (so, 4); text (g, "SOLO", so, raj (12.0f), s ? juce::Colours::black : DIMC); }
    if (! on)
    {
        auto in = WIN.withTrimmedTop (34).reduced (12);
        for (float y = in.getY(); y < in.getBottom(); y += 7) { g.setColour (juce::Colour (0xff3a3650)); g.fillRect (in.getX(), y, in.getWidth(), 5.0f); }
        text (g, "SERRANDA GIU': clicca ON per aprire lo stadio", in, raj (16.0f), WH.withAlpha (0.75f));
    }
    if (m == DISTRESS && on)
    {
        static const char* dn[] = { "PULITO", "D2", "D3", "2+3" }; const int md = juce::roundToInt (sv (focus, "mode"));
        for (int k = 0; k < 4; ++k) { auto rr = hotR[H_DIST0 + k]; g.setColour (k == md ? c.withAlpha (0.35f) : juce::Colour (0xff28244a)); g.fillRoundedRectangle (rr, 3); text (g, dn[k], rr, raj (12.0f), k == md ? WH : DIMC); }
        auto hp = hotR[H_HP]; const bool h = sv (focus, "hp") > 0.5f; g.setColour (h ? c.withAlpha (0.35f) : juce::Colour (0xff28244a)); g.fillRoundedRectangle (hp, 3); text (g, "HP DETECTOR", hp, raj (12.0f), h ? WH : DIMC);
    }
    if (m == MULTI && on) text (g, "le singole bande si regolano nello Studio Comp classico", { WIN.getX(), WIN.getBottom() - 18, WIN.getWidth(), 14 }, raj (11.0f), DIMC);
    if (m == VC670 && on && sv (focus, "link") < 0.5f) text (g, "canali separati: il destro si regola nello Studio Comp classico", { WIN.getX(), WIN.getBottom() - 18, WIN.getWidth(), 14 }, raj (11.0f), DIMC);
}
void AlleyEditor::drawRain (juce::Graphics& g)
{
    for (auto& d : drops) { g.setColour (juce::Colour (0xffc8d2ff).withAlpha (d.a)); g.drawLine (d.x, d.y, d.x - d.len * 0.12f, d.y + d.len, 1.0f); }
    for (auto& s : splashes) { g.setColour (juce::Colour (0xffc8d2ff).withAlpha (s.a)); g.drawEllipse (s.x - s.r, s.y - s.r * 0.3f, s.r * 2, s.r * 0.6f, 1.0f); }
}
void AlleyEditor::drawLive (juce::Graphics& g)
{
    float tot = 0; for (int s = 0; s < kStages; ++s) tot += grS[s];
    {
        const float on = std::round (juce::jlimit (0.1f, 1.0f, 1.0f - tot / 30.0f) * (archFlick > 0 ? 0.2f : 1.0f) * 10.0f) / 10.0f;
        cached (g, archL, { 0, 40, 440, 380 }, juce::String (on), [this, on] (juce::Graphics& gg) { drawArch (gg, on); });
    }
    drawScreen (g);
    // insegna verticale
    {
        const juce::Rectangle<float> vs (1010, 30, 60, 470); const float on = std::round (juce::jlimit (0.2f, 1.0f, 1.0f - tot / 40.0f) * 10.0f) / 10.0f;
        cached (g, vertL, vs.expanded (20), juce::String (on), [vs, on] (juce::Graphics& gg)
        {
            juce::Path p; p.addRoundedRectangle (vs.reduced (5), 4); tube (gg, p, PK, on, 2.0f);
            const char* ch[] = { "\xe3\x82\xb9", "\xe3\x82\xbf", "\xe3\x82\xb8", "\xe3\x82\xaa", "\xe3\x82\xb3", "\xe3\x83\xb3", "\xe3\x83\x97" };
            for (int j = 0; j < 7; ++j) glowText (gg, juce::String::fromUTF8 (ch[j]), { vs.getX(), vs.getY() + 14 + j * 62.0f, vs.getWidth(), 56 }, dot (42.0f), PK, on);
        });
    }
    for (int s = 0; s < kStages; ++s)
    {
        juce::String k; k << (int) (sv (s, "on") > 0.5f) << (int) (sv (s, "solo") > 0.5f) << model (s) << (int) (s == focus) << "/" << juce::roundToInt (grS[s] / 1.5f) << "/" << (int) (flick[s] > 0);
        cached (g, stageL[s], stageR (s).expanded (12).withTrimmedLeft (-4), k, [this, s] (juce::Graphics& gg) { drawStageSign (gg, s); });
    }
    {
        juce::String k; k << focus << "/" << model (focus) << (int) (sv (focus, "on") > 0.5f) << (int) (sv (focus, "solo") > 0.5f) << juce::roundToInt (sv (focus, "ratio")) << juce::roundToInt (sv (focus, "mode"))
          << (int) (sv (focus, "hp") > 0.5f) << (int) (sv (focus, "link") > 0.5f) << "/" << juce::roundToInt (proc.value ("route")) << juce::roundToInt (proc.value ("scSrc")) << (int) proc.hasExtSidechain() << "/" << proc.currentName() << proc.userName << "/" << root.hot;
        cached (g, winL, { 418, 188, 564, 604 }, k, [this] (juce::Graphics& gg)
        {
drawWindow (gg);
    // routing: insegne tonde
    text (gg, "ROUTING", { 856, 294, 110, 16 }, raj (13.0f, 0.2f), CY);
    {
        const bool par = juce::roundToInt (proc.value ("route")) == 2, ext = juce::roundToInt (proc.value ("scSrc")) == 1;
        struct R { int h; const char* t; bool on; juce::Colour c; };
        const R rs[] = { { H_SERIE, "SERIE", ! par, CY }, { H_PAR, "PARALL.", par, CY }, { H_SCINT, "SC INT", ! ext, PK }, { H_SCEXT, "SC EST", ext, PK } };
        for (auto& r : rs)
        {
            auto rr = hotR[r.h]; gg.setColour (juce::Colour (0xff0e0a24)); gg.fillEllipse (rr);
            juce::Path p; p.addEllipse (rr.reduced (3)); tube (gg, p, r.c, r.on ? 1.0f : 0.0f, 1.8f);
            text (gg, r.t, rr, raj (12.0f), r.on ? WH : juce::Colour (0xff7a6eb0));
        }
        if (ext && ! proc.hasExtSidechain()) text (gg, "esterno non collegato", { 846, 470, 130, 14 }, raj (10.5f), DIMC);
    }
    // lavagnetta: la guida del modello
    {
        const auto& G = guide (model (focus));
        auto in = juce::Rectangle<float> (BOARD.getX() + 58, BOARD.getY() + 22, BOARD.getWidth() - 116, BOARD.getHeight() - 40);
        text (gg, juce::String ("GUIDA // ") + info (model (focus)).name, in.removeFromTop (22), raj (16.0f, 0.12f), YE);
        auto first = [] (const char* s) { juce::String t (s); const int p = t.indexOf (". "); return p > 0 ? t.substring (0, p + 1) : t; };
        gg.setFont (raj (13.0f, 0.02f)); gg.setColour (juce::Colour (0xffe6ece6));
        gg.drawFittedText (first (G.carattere), in.removeFromTop (44).toNearestInt(), juce::Justification::centredTop, 3, 0.9f);
        gg.setColour (YE.withAlpha (0.85f)); gg.drawText ("COME PARTIRE", in.removeFromTop (16), juce::Justification::centred);
        gg.setColour (juce::Colour (0xffe6ece6)); gg.drawFittedText (first (G.partenza), in.toNearestInt(), juce::Justification::centredTop, 4, 0.85f);
    }
        });
    }
    // distributore: uscita
    {
        text (g, "USCITA", { VEND.getX() + 10, VEND.getY() + 14, 112, 18 }, raj (15.0f, 0.14f), YE);
        const float pk[4] = { proc.inPk[0].load(), proc.inPk[1].load(), proc.outPk[0].load(), proc.outPk[1].load() };
        for (int k = 0; k < 4; ++k)
        {
            const float db = juce::Decibels::gainToDecibels (pk[k], -60.0f); const int lit = juce::roundToInt (juce::jlimit (0.0f, 16.0f, (db + 48.0f) / 48.0f * 16.0f));
            for (int t = 0; t < 16; ++t)
            {
                const juce::Colour cc = t > 13 ? RD : t > 10 ? YE : GN;
                g.setColour (cc.withAlpha (t < lit ? 1.0f : 0.15f)); g.fillRect (VEND.getX() + 20 + k * 24.0f + (k >= 2 ? 6.0f : 0.0f), VEND.getY() + 156 - t * 7.0f, 18.0f, 4.0f);
            }
        }
        text (g, "IN", { VEND.getX() + 18, VEND.getY() + 160, 48, 12 }, raj (10.0f), DIMC); text (g, "OUT", { VEND.getX() + 72, VEND.getY() + 160, 48, 12 }, raj (10.0f), DIMC);
        auto ar = hotR[H_AUTO]; const bool a = proc.value ("auto") > 0.5f;
        g.setColour (a ? YE : juce::Colour (0xff3a0c28)); g.fillRoundedRectangle (ar, 4); text (g, "AUTO GAIN", ar, raj (12.0f, 0.1f), a ? juce::Colours::black : juce::Colour (0xffffb0d0));
    }
    // riflessi nella strada bagnata: l'uscita capovolta
    {
        g.saveState(); juce::Path st; st.addQuadrilateral (300, 800, 440, 540, 800, 540, 940, 800); g.reduceClipRegion (st);
        const int NH = Processor::kHist, w0 = proc.hW.load(); auto at = [w0, NH] (int k) { return (w0 + k) % NH; };
        juce::Path po; for (int k = 0; k < NH; k += 3) { const float x = 440 + 360.0f * k / NH, y = 560 + juce::jlimit (0.0f, 1.0f, (proc.hOut[at (k)].load() + 48.0f) / 48.0f) * 46.0f + std::sin (tick * 0.15f + k * 0.2f) * 1.5f; if (k == 0) po.startNewSubPath (x, y); else po.lineTo (x, y); }
        g.setColour (CY.withAlpha (0.25f)); g.strokePath (po, juce::PathStrokeType (4.0f)); g.setColour (CY.withAlpha (0.5f)); g.strokePath (po, juce::PathStrokeType (1.2f));
        for (int s = 0; s < kStages; ++s) if (sv (s, "on") > 0.5f) { g.setColour (stageCol (s).withAlpha (0.12f * juce::jlimit (0.2f, 1.0f, 1.0f - grS[s] / 22.0f))); g.fillRect (860.0f + s * 14, 620.0f, 10.0f, 160.0f); }
        g.restoreState();
    }
    drawRain (g);
    // allarme VHS: uscita che clippa o compressione esagerata
    if (glitch > 0.05f)
    {
        const bool clip = juce::jmax (proc.outPk[0].load(), proc.outPk[1].load()) > 0.99f;
        juce::Random rr (tick);
        for (int i = 0; i < 6; ++i) { const float y = rr.nextFloat() * H, hh = 3 + rr.nextFloat() * 14; g.setColour ((i % 2 ? CY : PK).withAlpha (0.18f * glitch)); g.fillRect (0.0f, y, (float) W, hh); }
        g.setColour (juce::Colours::black.withAlpha (0.55f * glitch)); g.fillRect (VX - 220, 150.0f, 440.0f, 36.0f);
        glowText (g, clip ? "!! USCITA IN CLIP: ABBASSA OUTPUT" : "!! TROPPA COMPRESSIONE", { VX - 220, 150, 440, 36 }, bung (18.0f), RD, glitch);
    }
    // barra in alto
    auto btn = [&] (int h, const juce::String& t, bool on, juce::Colour c) { auto r = hotR[h]; g.setColour (on ? c.withAlpha (0.3f) : juce::Colour (0x8010082a)); g.fillRoundedRectangle (r, 5); g.setColour (on || root.hot == h ? c : c.withAlpha (0.5f)); g.drawRoundedRectangle (r, 5, 1.2f); text (g, t, r, raj (14.0f, 0.12f), on || root.hot == h ? WH : c); };
    btn (H_AB, "MEMORIA " + proc.ab.label(), proc.ab.cur == 1, CY);
    btn (H_DELTA, proc.anySolo() ? "TOGLI SOLO" : "DELTA", proc.deltaOn() || proc.anySolo(), YE);
    btn (H_SAVE, "SALVA", false, PK);
}

void AlleyEditor::cached (juce::Graphics& g, Layer& L, juce::Rectangle<float> a, const juce::String& key, std::function<void (juce::Graphics&)> fn)
{
    const float sc = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (L.img.isNull() || L.key != key || std::abs (L.sc - sc) > 0.01f)
    {
        L.key = key; L.sc = sc; L.img = juce::Image (juce::Image::ARGB, juce::jmax (1, juce::roundToInt (a.getWidth() * sc)), juce::jmax (1, juce::roundToInt (a.getHeight() * sc)), true);
        juce::Graphics ig (L.img); ig.addTransform (juce::AffineTransform::translation (-a.getX(), -a.getY()).scaled (sc)); fn (ig);
    }
    g.drawImage (L.img, a);
}

// =============================================================================================== radice
void AlleyRoot::paint (juce::Graphics& g)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor();
    const float night = juce::jlimit (0.0f, 1.0f, std::round (ed.proc.value ("mix") * 12.0f) / 12.0f);
    const juce::String key = juce::String (s, 2) + "/" + juce::String (night, 2);
    if (bg.isNull() || key != bgKey)
    {
        bgKey = key; bgScale = s; bg = juce::Image (juce::Image::RGB, juce::jmax (1, juce::roundToInt (AlleyEditor::W * s)), juce::jmax (1, juce::roundToInt (AlleyEditor::H * s)), true);
        juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (s)); ed.drawStatic (ig, night);
    }
    g.drawImage (bg, getLocalBounds().toFloat());
    ed.drawLive (g);
}
void AlleyRoot::mouseDown (const juce::MouseEvent& e)
{
    for (int h = 0; h < AlleyEditor::H_COUNT; ++h) if (! ed.hotR[h].isEmpty() && ed.hotR[h].contains (e.position)) { ed.click (h); return; }
}
void AlleyRoot::mouseMove (const juce::MouseEvent& e)
{
    int h = -1; for (int i = 0; i < AlleyEditor::H_COUNT; ++i) if (! ed.hotR[i].isEmpty() && ed.hotR[i].contains (e.position)) { h = i; break; }
    if (h != hot) { hot = h; setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
}

// =============================================================================================== editor
AlleyEditor::AlleyEditor (Processor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    addAndMakeVisible (root);
    for (int i = 0; i < 7; ++i) { auto k = std::make_unique<AKnob> (*this); root.addAndMakeVisible (*k); knobs.push_back (std::move (k)); }
    gMix = std::make_unique<AKnob> (*this); gMix->prm = P ("mix"); gMix->label = "MIX"; gMix->col = YE; gMix->text = [this] { return juce::String (juce::roundToInt (proc.value ("mix") * 100)) + "%"; };
    gMix->setTooltip ("Mix di tutto il compressore. Il cielo va dall'alba (asciutto) alla notte (tutto compresso).");
    gOut = std::make_unique<AKnob> (*this); gOut->prm = P ("out"); gOut->label = "OUT"; gOut->col = YE; gOut->bipolar = true; gOut->text = [this] { return fmtDb (proc.value ("out")); };
    scHpf = std::make_unique<AKnob> (*this); scHpf->prm = P ("scHpf"); scHpf->label = "SC HPF"; scHpf->col = PK; scHpf->text = [this] { const float f = proc.value ("scHpf"); return f < 21 ? juce::String ("OFF") : juce::String (juce::roundToInt (f)) + " Hz"; };
    scHpf->setTooltip ("Il rilevatore ignora i bassi: la cassa non fa pompare tutto.");
    for (auto* k : { gMix.get(), gOut.get(), scHpf.get() }) root.addAndMakeVisible (*k);
    root.addAndMakeVisible (sizeChip);
    // archivio preset (gli stessi di Studio Comp, anche i tuoi)
    auto userFiles = [] { auto f = Processor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.jcomp"); f.sort(); return f; };
    browser.entries = [userFiles]
    {
        std::vector<jcyber::Entry> v;
        for (int i = 0; i < (int) presets().size(); ++i)
        {
            const juce::String n (presets()[(size_t) i].name);
            v.push_back ({ n.contains (" | ") ? n.upToFirstOccurrenceOf (" | ", false, false) : juce::String ("BASE"), n.contains (" | ") ? n.fromFirstOccurrenceOf (" | ", false, false) : n, presets()[(size_t) i].note, i, false });
        }
        auto fs = userFiles(); for (int i = 0; i < fs.size(); ++i) v.push_back ({ "I MIEI", fs[i].getFileNameWithoutExtension(), "preset tuo (vale anche nello Studio Comp classico)", 100000 + i, true });
        return v;
    };
    browser.current = [this, userFiles] { if (proc.userName.isEmpty()) return proc.preset; auto fs = userFiles(); for (int i = 0; i < fs.size(); ++i) if (fs[i].getFileNameWithoutExtension() == proc.userName) return 100000 + i; return -1; };
    browser.load = [this, userFiles] (const jcyber::Entry& e)
    {
        if (e.user) { auto fs = userFiles(); if (juce::isPositiveAndBelow (e.id - 100000, fs.size())) proc.loadUserPreset (fs[e.id - 100000]); }
        else proc.loadPreset (e.id);
        bind(); root.repaint();
    };
    browser.save = [this] { askSave(); };
    browser.canOverwrite = [this] { return proc.userName.isNotEmpty(); };
    browser.overwrite = [this] { proc.saveUserPreset (proc.userName); };
    browser.folder = [] { Processor::presetFolder().revealToUser(); };
    browser.remove = [this] (const jcyber::Entry& e) { Processor::presetFolder().getChildFile (e.name + ".jcomp").moveToTrash(); if (proc.userName == e.name) proc.userName = {}; };
    browser.onClose = [this] { root.repaint(); };
    browser.title = "STUDIO COMP // CATENE"; browser.sub = "PRESET DEL VICOLO";
    browser.titleFont = bung (26.0f); browser.nameFont = raj (26.0f, 0.08f); browser.monoFont = dot (13.0f);
    browser.accent = PK; browser.accent2 = CY; browser.ink = WH; browser.dim = DIMC;
    browser.bg0 = juce::Colour (0xf6080620); browser.bg1 = juce::Colour (0xf61a1048);
    root.addChildComponent (browser);
    // zone fisse
    hotR[H_PREV] = { PSIGN.getX() + 4, PSIGN.getY(), 26, PSIGN.getHeight() }; hotR[H_NEXT] = { PSIGN.getRight() - 30, PSIGN.getY(), 26, PSIGN.getHeight() };
    hotR[H_NAME] = PSIGN.reduced (32, 0);
    hotR[H_AB] = { 846, 8, 112, 28 }; hotR[H_DELTA] = { 964, 8, 96, 28 }; hotR[H_SAVE] = { 1066, 8, 62, 28 };
    hotR[H_MODEL] = { WIN.getX() + 128, WIN.getY() + 6, 170, 24 }; hotR[H_ON] = { WIN.getRight() - 96, WIN.getY() + 6, 40, 24 }; hotR[H_SOLOW] = { WIN.getRight() - 52, WIN.getY() + 6, 44, 24 };
    hotR[H_SERIE] = { 842, 314, 56, 56 }; hotR[H_PAR] = { 912, 314, 56, 56 }; hotR[H_SCINT] = { 842, 380, 56, 56 }; hotR[H_SCEXT] = { 912, 380, 56, 56 };
    hotR[H_AUTO] = { VEND.getX() + 16, VEND.getY() + 34, 100, 22 };
    for (int s = 0; s < kStages; ++s) { auto r = stageR (s); hotR[H_STAGE0 + s] = r; hotR[H_SHUT0 + s] = { r.getRight() - 30, r.getY() + 6, 22, 16 }; hotR[H_SOLO0 + s] = { r.getRight() - 30, r.getBottom() - 22, 22, 16 }; }
    browser.setBounds (0, 0, W, H);
    for (int i = 0; i < 60; ++i) drops.push_back ({ rnd.nextFloat() * W, rnd.nextFloat() * H, 10 + rnd.nextFloat() * 14, 14 + rnd.nextFloat() * 10, 0.1f + rnd.nextFloat() * 0.25f });
    select (0);
    for (int s = 0; s < kStages; ++s) if (sv (s, "on") > 0.5f) { select (s); break; }
    scaler.setup();
    startTimerHz (30);
}
void AlleyEditor::resized()
{
    const float s = scaler.update();
    root.setBounds (0, 0, W, H); root.setTransform (juce::AffineTransform::scale (s));
    sizeChip.setBounds (1136, 15, 58, 15);
    gMix->setBounds ((int) VEND.getRight() - 74, (int) VEND.getY() + 6, 68, 84); gOut->setBounds ((int) VEND.getRight() - 74, (int) VEND.getY() + 92, 68, 84);
    scHpf->setBounds (866, 486, 80, 84);
    layoutWindow();
}
void AlleyEditor::select (int s) { focus = juce::jlimit (0, kStages - 1, s); bind(); root.repaint(); }
void AlleyEditor::bind()
{
    const int s = focus, m = model (s); const auto& I = info (m); const juce::String pfx = stagePfx (s); const auto c = stageCol (s);
    for (auto& k : knobs) { k->col = c; k->enabled = true; k->steps = 0; k->bipolar = false; k->setTooltip ({}); }
    auto& drive = *knobs[0]; auto& att = *knobs[1]; auto& rel = *knobs[2]; auto& out = *knobs[3]; auto& color = *knobs[4]; auto& mix = *knobs[5]; auto& thr = *knobs[6];
    drive.prm = P (pfx + "drive"); drive.label = m == MULTI ? "SOGLIE +/-" : I.driveLabel; drive.text = [this, s] { return fmtDrive (model (s), sv (s, "drive")); };
    att.prm = P (pfx + (m == VC670 ? "thr" : (m == RMS160 || m == SSLCH) ? "cratio" : "att"));
    att.label = m == VC670 ? "THRESHOLD" : m == RMS160 ? "COMPRESSION" : m == SSLCH ? "RATIO" : "ATTACK";
    att.enabled = I.attKnob || m == RMS160 || m == VC670; att.steps = m == VCABUS ? 6 : 0;
    att.text = [this, s]
    {
        const int mm = model (s); const float a = sv (s, "att");
        if (mm == VC670) return juce::String (t670Thr (sv (s, "thr")), 1) + " dB";
        if (mm == RMS160 || mm == SSLCH) return fmtRatio (sv (s, "cratio"));
        if (mm == FET76) return juce::String (1 + a * 6, 1) + "  " + fmtTime (attMs (mm, a));
        if (mm == DISTRESS) return juce::String (a * 10, 1) + "  " + fmtTime (attMs (mm, a));
        return info (mm).attKnob ? fmtTime (attMs (mm, a)) : juce::String (mm <= OPTO3A ? "OTTICO" : "AUTO");
    };
    rel.prm = P (pfx + "rel"); rel.label = m == VC670 ? "STEREO" : m == VARIMU ? "RECOVERY" : "RELEASE"; rel.enabled = I.relKnob || m == VC670;
    rel.steps = m == VCABUS ? 5 : m == VC670 ? 2 : m == VARIMU ? 5 : 0;
    rel.text = [this, s]
    {
        const int mm = model (s); const float r = sv (s, "rel");
        if (mm == VC670) return juce::String (r > 0.5f ? "LAT/VERT" : "L/R");
        if (mm == FET76) return juce::String (1 + r * 6, 1) + "  " + fmtTime (relMs (mm, r));
        if (mm == DISTRESS) return juce::String (r * 10, 1) + "  " + fmtTime (relMs (mm, r));
        return info (mm).relKnob ? fmtTime (relMs (mm, r)) : juce::String (mm <= OPTO3A ? "OTTICO" : "120 dB/s");
    };
    out.prm = P (pfx + "out"); out.label = m <= OPTO3A ? "GAIN" : (m == VCABUS || m == SSLCH) ? "MAKE-UP" : "OUTPUT"; out.bipolar = true; out.text = [this, s] { return fmtDb (sv (s, "out")); };
    color.prm = P (pfx + "color"); color.label = m == MULTI ? "WARM" : m == FET76 ? "GRINTA" : (m <= OPTO3A || m == VARIMU || m == VC670) ? "VALVOLA" : "COLOR";
    color.text = [this, s] { const float cc = sv (s, "color"); return cc < 0.01f ? juce::String ("PULITO") : juce::String (juce::roundToInt (cc * 100)) + "%"; };
    mix.prm = P (pfx + "mix"); mix.label = "MIX"; mix.text = [this, s] { return juce::String (juce::roundToInt (sv (s, "mix") * 100)) + "%"; };
    thr.prm = P (pfx + "thr"); thr.label = "THRESHOLD"; thr.text = [this, s] { return juce::String (tMuThr (sv (s, "thr")), 1) + " dB"; };
    drive.setTooltip (m == FET76 || m == DISTRESS ? "Spinge il segnale dentro la soglia fissa: piu' compressione e piu' volume. Il volume lo riporti con OUTPUT." : "Dove comincia la compressione (trascina per avere 3-6 dB sulle parti forti).");
    // ratio e pulsanti di distorsione
    const int nr = m == RMS160 ? 0 : juce::jmin (8, I.ratios.size());
    const float rw = (RATIO.getWidth() - 130) / juce::jmax (1, nr);
    for (int k = 0; k < 8; ++k) hotR[H_RATIO0 + k] = k < nr ? juce::Rectangle<float> (RATIO.getX() + 120 + k * rw, RATIO.getY() + 4, rw, RATIO.getHeight() - 8) : juce::Rectangle<float>();
    for (int k = 0; k < 4; ++k) hotR[H_DIST0 + k] = {}; hotR[H_HP] = {};
    layoutWindow();
    for (auto& k : knobs) k->repaint();
}
void AlleyEditor::layoutWindow()
{
    const int m = model (focus); const bool on = sv (focus, "on") > 0.5f;
    for (auto& k : knobs) k->setVisible (on);
    knobs[6]->setVisible (on && m == VARIMU);
    knobs[4]->setVisible (on && m != DISTRESS);
    const auto in = WIN.withTrimmedTop (36).reduced (10, 4);
    if (m == VARIMU)
    {
        const int order1[4] = { 0, 6, 1, 2 }, order2[3] = { 3, 4, 5 }; const float cw4 = in.getWidth() / 4, cw3 = in.getWidth() / 3;
        for (int j = 0; j < 4; ++j) knobs[(size_t) order1[j]]->setBounds (juce::Rectangle<float> (in.getX() + j * cw4, in.getY(), cw4, 98).toNearestInt());
        for (int j = 0; j < 3; ++j) knobs[(size_t) order2[j]]->setBounds (juce::Rectangle<float> (in.getX() + j * cw3, in.getY() + 100, cw3, 92).toNearestInt());
    }
    else
    {
        const float cw = in.getWidth() / 3;
        for (int j = 0; j < 6; ++j) knobs[(size_t) j]->setBounds (juce::Rectangle<float> (in.getX() + (j % 3) * cw, in.getY() + (j / 3) * 98, cw, 96).toNearestInt());
    }
    if (m == DISTRESS && on)
    {   // al posto del COLOR: distorsione e HP del rilevatore, come sull'originale
        const auto cr = juce::Rectangle<float> (in.getX() + in.getWidth() / 3, in.getY() + 104, in.getWidth() / 3, 88);
        for (int k = 0; k < 4; ++k) hotR[H_DIST0 + k] = { cr.getX() + 4 + (k % 2) * (cr.getWidth() / 2), cr.getY() + 4 + (k / 2) * 26, cr.getWidth() / 2 - 8, 22 };
        hotR[H_HP] = { cr.getX() + 4, cr.getY() + 58, cr.getWidth() - 8, 22 };
    }
}
void AlleyEditor::modelMenu()
{
    juce::PopupMenu menu;
    for (int i = 0; i < kNumModels; ++i) menu.addItem (i + 1, juce::String (info (i).name) + "   -   " + info (i).inspired, true, i == model (focus));
    juce::Component::SafePointer<AlleyEditor> sp (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&root).withTargetScreenArea (root.localAreaToGlobal (hotR[H_MODEL].toNearestInt())), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        sp->setSv (sp->focus, "model", (float) (r - 1)); sp->bind(); sp->root.repaint();
    });
}
void AlleyEditor::click (int h)
{
    const int n = (int) presets().size();
    if (h >= H_STAGE0 && h < H_SHUT0) { const int s = h - H_STAGE0; if (sv (s, "on") < 0.5f) setSv (s, "on", 1); select (s); return; }
    if (h >= H_SHUT0 && h < H_SOLO0) { const int s = h - H_SHUT0; setSv (s, "on", 0); select (s); return; }
    if (h >= H_SOLO0 && h < H_DIST0) { const int s = h - H_SOLO0; setSv (s, "solo", sv (s, "solo") > 0.5f ? 0.0f : 1.0f); root.repaint(); return; }
    if (h >= H_DIST0 && h < H_HP) { setSv (focus, "mode", (float) (h - H_DIST0)); root.repaint(); return; }
    if (h == H_HP) { setSv (focus, "hp", sv (focus, "hp") > 0.5f ? 0.0f : 1.0f); root.repaint(); return; }
    if (h >= H_RATIO0 && h < H_STAGE0) { setSv (focus, model (focus) == SSLCH ? "mode" : "ratio", (float) (h - H_RATIO0)); root.repaint(); return; }
    auto setG = [this] (const char* id, float v) { if (auto* p = P (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    switch (h)
    {
        case H_PREV: proc.loadPreset ((juce::jmax (0, proc.preset) + n - 1) % n); bind(); break;
        case H_NEXT: proc.loadPreset ((juce::jmax (0, proc.preset) + 1) % n); bind(); break;
        case H_NAME: browser.open(); break;
        case H_AB: proc.ab.toggle (proc); bind(); break;
        case H_DELTA:
            if (proc.anySolo()) { for (int s = 0; s < kStages; ++s) setSv (s, "solo", 0); }
            else setG ("delta", proc.deltaOn() ? 0.0f : 1.0f);
            break;
        case H_SAVE: askSave(); break;
        case H_MODEL: modelMenu(); break;
        case H_ON: setSv (focus, "on", sv (focus, "on") > 0.5f ? 0.0f : 1.0f); bind(); break;
        case H_SOLOW: setSv (focus, "solo", sv (focus, "solo") > 0.5f ? 0.0f : 1.0f); break;
        case H_SERIE: setG ("route", 0); break;
        case H_PAR: setG ("route", 2); break;
        case H_SCINT: setG ("scSrc", 0); break;
        case H_SCEXT: setG ("scSrc", 1); break;
        case H_AUTO: setG ("auto", proc.value ("auto") > 0.5f ? 0.0f : 1.0f); break;
        default: break;
    }
    root.repaint();
}
void AlleyEditor::askSave()
{
    auto* w = new juce::AlertWindow ("SALVA LA CATENA", "Nome del preset", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("n", proc.currentName()); w->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<AlleyEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe != nullptr && r == 1) { const auto nm = w->getTextEditorContents ("n").trim(); if (nm.isNotEmpty()) safe->proc.saveUserPreset (nm); safe->root.repaint(); safe->browser.refresh(); }
    }), true);
}
void AlleyEditor::timerCallback()
{
    ++tick;
    float maxGr = 0;
    for (int s = 0; s < kStages; ++s)
    {
        const float g = proc.gr[s].load(); grS[s] += (g - grS[s]) * (g > grS[s] ? 0.5f : 0.15f); maxGr = juce::jmax (maxGr, grS[s]);
        if (flick[s] > 0) --flick[s]; else if (grS[s] > 6 && rnd.nextFloat() < 0.02f + grS[s] * 0.004f) flick[s] = 1 + rnd.nextInt (3);
    }
    if (archFlick > 0) --archFlick; else if (maxGr > 8 && rnd.nextFloat() < 0.03f) archFlick = 2;
    // pioggia e schizzi sui colpi
    for (auto& d : drops) { d.y += d.sp; d.x -= d.sp * 0.12f; if (d.y > H) { d.y = -d.len; d.x = rnd.nextFloat() * (W + 80); } }
    const float in = juce::jmax (proc.inPk[0].load(), proc.inPk[1].load());
    if (in > lastIn * 1.6f + 0.05f) for (int i = 0; i < 2 + (int) (in * 6); ++i) splashes.push_back ({ 320 + rnd.nextFloat() * 600, 600 + rnd.nextFloat() * 180, 2.0f, 0.8f });
    lastIn = in;
    for (auto& s : splashes) { s.r += 1.2f; s.a *= 0.88f; }
    splashes.erase (std::remove_if (splashes.begin(), splashes.end(), [] (const Splash& s) { return s.a < 0.04f; }), splashes.end());
    if (splashes.size() > 60) splashes.erase (splashes.begin(), splashes.begin() + (long) (splashes.size() - 60));
    // VHS: clip in uscita o piu' di 15 dB di riduzione
    const bool bad = juce::jmax (proc.outPk[0].load(), proc.outPk[1].load()) > 0.99f || maxGr > 15.0f;
    glitch = bad ? 1.0f : glitch * 0.85f;
    if (! browser.isVisible()) root.repaint();
    for (auto& k : knobs) if (k->isVisible() && k->prm != nullptr) { const auto t = k->text ? k->text() : juce::String(); const float v = k->prm->getValue(); if (t != k->lastT || v != k->last) { k->lastT = t; k->last = v; k->repaint(); } }
    // cambi dall'automazione/DAW: modello o stadio acceso
    int sig = model (focus) * 3 + (sv (focus, "on") > 0.5f ? 1 : 0);
    if (sig != lastSig) { lastSig = sig; bind(); }
}
}
