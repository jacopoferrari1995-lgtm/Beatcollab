#include "HoloEditor.h"

namespace jholo
{
using namespace ui;
namespace
{
void text (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centred)
{ g.setFont (f); g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f); }
void glowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, float on, juce::Justification j = juce::Justification::centred)
{
    g.setFont (f);
    for (int i = 3; i >= 1 && on > 0.01f; --i) { g.setColour (c.withAlpha (0.08f * on)); for (int a = 0; a < 8; ++a) g.drawFittedText (t, r.translated (std::cos (a * 0.785f) * i * 1.4f, std::sin (a * 0.785f) * i * 1.4f).toNearestInt(), j, 1, 0.6f); }
    g.setColour (on > 0.01f ? c.interpolatedWith (juce::Colours::white, 0.3f * on) : c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f);
}
juce::Path chamfer (juce::Rectangle<float> r, float c)
{
    juce::Path p; p.startNewSubPath (r.getX() + c, r.getY()); p.lineTo (r.getRight(), r.getY()); p.lineTo (r.getRight(), r.getBottom() - c);
    p.lineTo (r.getRight() - c, r.getBottom()); p.lineTo (r.getX(), r.getBottom()); p.lineTo (r.getX(), r.getY() + c); p.closeSubPath(); return p;
}
void bracket (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float L)
{
    g.setColour (c);
    g.drawLine (r.getX(), r.getY(), r.getX() + L, r.getY(), 1.6f); g.drawLine (r.getX(), r.getY(), r.getX(), r.getY() + L, 1.6f);
    g.drawLine (r.getRight(), r.getY(), r.getRight() - L, r.getY(), 1.6f); g.drawLine (r.getRight(), r.getY(), r.getRight(), r.getY() + L, 1.6f);
    g.drawLine (r.getX(), r.getBottom(), r.getX() + L, r.getBottom(), 1.6f); g.drawLine (r.getX(), r.getBottom(), r.getX(), r.getBottom() - L, 1.6f);
    g.drawLine (r.getRight(), r.getBottom(), r.getRight() - L, r.getBottom(), 1.6f); g.drawLine (r.getRight(), r.getBottom(), r.getRight(), r.getBottom() - L, 1.6f);
}
const float CX = 590, CY = 318, RAD = 205, TILT = 0.42f;
const juce::Rectangle<float> STAGE { 316, 66, 548, 600 };
juce::Rectangle<float> modeRect (int k) { return { 22, 112.0f + k * 92.0f, 276, 82 }; }
}

// =============================================================================================== proiezione: la camera sta dietro e sopra di te
juce::Point<float> Editor::project (float x, float y, float z, float* depth)
{
    const float yy = y * std::cos (TILT) + z * std::sin (TILT), dd = z * std::cos (TILT) - y * std::sin (TILT);
    const float s = 1.0f / (1.0f + 0.22f * dd);
    if (depth != nullptr) *depth = dd;
    return { CX + x * RAD * s, CY - yy * RAD * s };
}
juce::Point<float> Editor::projectPolar (float azDeg, float elDeg, float r, float* depth)
{
    const float a = azDeg * juce::MathConstants<float>::pi / 180.0f, e = elDeg * juce::MathConstants<float>::pi / 180.0f;
    return project (std::sin (a) * std::cos (e) * r, std::sin (e) * r, std::cos (a) * std::cos (e) * r, depth);
}

// =============================================================================================== manopole: anello olografico
Knob::Knob (Editor& e, const juce::String& id, juce::String l, std::function<juce::String (float)> fm)
    : ed (e), prm (e.P (id)), label (std::move (l)), fmt (std::move (fm))
{ setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
void Knob::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), v = prm->getValue(), a0 = -2.4f, a1 = 2.4f, av = a0 + (a1 - a0) * v;
    const bool hov = isMouseOverOrDragging();
    const juce::String t = fmt ? fmt (prm->convertFrom0to1 (v)) : prm->getCurrentValueAsText();
    const float lh = big ? 22.0f : 18.0f, vh = big ? 24.0f : 18.0f, S = juce::jmin (w - 30, h - lh - vh - 14), cx = w * 0.5f, cy = lh + 7 + S * 0.5f, R = S * 0.5f;
    const auto col = big ? HOT : CYAN;
    text (g, label, { -10, 0, w + 20, lh }, chakra (big ? 18.0f : 14.0f, 0.14f), hov ? juce::Colours::white : INK.withAlpha (0.85f));
    // anello a trattini come una proiezione
    for (int i = 0; i < 40; ++i)
    {
        const float f = i / 39.0f, a = a0 + (a1 - a0) * f;
        const bool lit = bipolar ? (f >= juce::jmin (0.5f, v) - 1e-4f && f <= juce::jmax (0.5f, v) + 1e-4f && std::abs (v - 0.5f) > 0.004f) : (f <= v + 1e-4f && v > 0.002f);
        juce::Path seg; seg.addCentredArc (cx, cy, R + 6, R + 6, 0, a - 0.035f, a + 0.035f, true);
        if (lit) { g.setColour (col.withAlpha (0.25f)); g.strokePath (seg, juce::PathStrokeType (9.0f)); }
        g.setColour (lit ? col : juce::Colour (0xff102236)); g.strokePath (seg, juce::PathStrokeType (3.5f));
    }
    // disco di vetro
    { juce::ColourGradient body (juce::Colour (0x5535e8ff), cx, cy - R, juce::Colour (0x1102060e), cx, cy + R, false); g.setGradientFill (body); g.fillEllipse (cx - R, cy - R, R * 2, R * 2); }
    g.setColour (CYAN.withAlpha (0.45f)); g.drawEllipse (cx - R, cy - R, R * 2, R * 2, 1.0f);
    g.setColour (CYAN.withAlpha (0.18f)); g.drawEllipse (cx - R * 0.66f, cy - R * 0.66f, R * 1.32f, R * 1.32f, 1.0f);
    for (float y = cy - R; y < cy + R; y += 3) { g.setColour (BG.withAlpha (0.3f)); const float dx = std::sqrt (juce::jmax (0.0f, R * R - (y - cy) * (y - cy))); g.drawHorizontalLine ((int) y, cx - dx, cx + dx); }
    { const juce::Point<float> p0 (cx, cy), p1 (cx + std::sin (av) * (R - 2), cy - std::cos (av) * (R - 2));
      g.setColour (col.withAlpha (0.35f)); g.drawLine ({ p0, p1 }, 6.0f); g.setColour (juce::Colours::white.interpolatedWith (col, 0.3f)); g.drawLine ({ p0, p1 }, 2.0f); g.fillEllipse (cx - 3, cy - 3, 6, 6); }
    text (g, t, { -10, h - vh, w + 20, vh }, mono (big ? 20.0f : 15.0f), hov ? juce::Colours::white : (v > 0.002f || bipolar ? col.interpolatedWith (INK, 0.3f) : DIM));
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
    if (steps > 1) { const float st = 1.0f / (steps - 1); prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, prm->getValue() + (dy > 0 ? st : -st))); }
    else prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, prm->getValue() + juce::jlimit (-0.05f, 0.05f, dy * 0.08f)));
}

// =============================================================================================== sfondo
void Editor::drawStatic (juce::Graphics& g)
{
    g.fillAll (BG);
    juce::Random r (2049);
    // pavimento a griglia in prospettiva
    {
        const float hy = 470, vx = CX;
        for (int i = -14; i <= 14; ++i) { g.setColour (BLUE.withAlpha (0.16f)); g.drawLine (vx + i * 18.0f, hy, vx + i * 140.0f, (float) H, 1.0f); }
        for (int i = 0; i < 12; ++i) { const float t = std::pow (i / 11.0f, 1.8f); const float y = hy + (H - hy) * t; g.setColour (BLUE.withAlpha (0.08f + 0.14f * t)); g.drawHorizontalLine ((int) y, 0, (float) W); }
        juce::ColourGradient fade (BG, 0, hy, BG.withAlpha (0.0f), 0, hy + 60, false); g.setGradientFill (fade); g.fillRect (0.0f, hy, (float) W, 60.0f);
    }
    // polvere nel buio
    for (int i = 0; i < 160; ++i) { g.setColour (CYAN.withAlpha (r.nextFloat() * 0.18f)); const float s = 1 + r.nextFloat() * 1.5f; g.fillEllipse (r.nextFloat() * W, 60 + r.nextFloat() * (H - 60), s, s); }
    // fascio del proiettore
    {
        juce::Path beam; beam.startNewSubPath (CX - 40, 640); beam.lineTo (CX + 40, 640); beam.lineTo (CX + RAD * 1.08f, CY + 40); beam.lineTo (CX - RAD * 1.08f, CY + 40); beam.closeSubPath();
        juce::ColourGradient bg2 (CYAN.withAlpha (0.16f), CX, 640, CYAN.withAlpha (0.0f), CX, CY, false); g.setGradientFill (bg2); g.fillPath (beam);
        juce::ColourGradient halo (CYAN.withAlpha (0.12f), CX, CY, CYAN.withAlpha (0.0f), CX, CY - RAD * 1.2f, true); g.setGradientFill (halo); g.fillEllipse (CX - RAD * 1.25f, CY - RAD * 1.25f, RAD * 2.5f, RAD * 2.5f);
    }
    // proiettore a terra
    {
        auto base = juce::Rectangle<float> (CX - 110, 628, 220, 40);
        juce::ColourGradient bg2 (juce::Colour (0xff1b2638), 0, base.getY(), juce::Colour (0xff070b14), 0, base.getBottom(), false); g.setGradientFill (bg2); g.fillEllipse (base);
        g.setColour (CYAN.withAlpha (0.5f)); g.drawEllipse (base, 1.2f);
        g.setColour (CYAN.withAlpha (0.25f)); g.fillEllipse (CX - 60, 634, 120, 18); g.setColour (ICE); g.fillEllipse (CX - 26, 638, 52, 8);
        for (int i = 0; i < 12; ++i) { const float a = i / 12.0f * juce::MathConstants<float>::twoPi; g.setColour (CYAN.withAlpha (0.6f)); g.fillEllipse (CX + std::cos (a) * 96 - 2, 648 + std::sin (a) * 14 - 2, 4, 4); }
    }
    // sfera di fili: paralleli e meridiani (dietro piu' tenui)
    auto strokePoly = [&] (std::function<void (int, float&, float&)> f, int N)
    {
        for (int i = 0; i < N; ++i)
        {
            float a0, e0, a1, e1; f (i, a0, e0); f (i + 1, a1, e1);
            float d0, d1; const auto p0 = projectPolar (a0, e0, 1.0f, &d0), p1 = projectPolar (a1, e1, 1.0f, &d1);
            const float back = juce::jlimit (0.0f, 1.0f, (d0 + d1) * 0.5f * 0.5f + 0.5f);
            g.setColour (CYAN.withAlpha (0.42f - 0.32f * back)); g.drawLine ({ p0, p1 }, 1.0f);
        }
    };
    for (int e = -30; e <= 60; e += 30) strokePoly ([e] (int i, float& a, float& el) { a = i * 5.0f - 180; el = (float) e; }, 72);
    for (int m = -180; m < 180; m += 30) strokePoly ([m] (int i, float& a, float& el) { a = (float) m; el = -45.0f + i * 5.0f; }, 27);
    // anello dell'orizzonte piu' marcato, con le tacche dei gradi
    for (int i = 0; i < 72; ++i) { float d; const auto p0 = projectPolar (i * 5.0f, 0, 1.0f, &d), p1 = projectPolar ((i + 1) * 5.0f, 0, 1.0f); g.setColour (CYAN.withAlpha (0.75f - 0.45f * juce::jlimit (0.0f, 1.0f, d * 0.5f + 0.5f))); g.drawLine ({ p0, p1 }, 1.8f); }
    for (int a = -150; a <= 180; a += 30)
    {
        const auto p = projectPolar ((float) a, 0, 1.12f);
        text (g, a == 0 ? "AVANTI" : a == 180 ? "DIETRO" : a == -90 ? "SX" : a == 90 ? "DX" : juce::String (a), { p.x - 30, p.y - 8, 60, 16 }, mono (a % 90 == 0 ? 13.0f : 10.0f), a % 90 == 0 ? ICE : DIM);
    }
    // la testa (vista da dietro e da sopra): nuca, orecchie, il naso indica avanti
    {
        const auto c = project (0, 0, 0);
        g.setColour (CYAN.withAlpha (0.12f)); g.fillEllipse (c.x - 34, c.y - 40, 68, 76);
        g.setColour (ICE.withAlpha (0.75f)); g.drawEllipse (c.x - 34, c.y - 40, 68, 76, 1.4f);
        for (float yy = c.y - 36; yy < c.y + 34; yy += 7) { const float dx = 34 * std::sqrt (juce::jmax (0.0f, 1 - std::pow ((yy - c.y + 2) / 38, 2.0f))); g.setColour (CYAN.withAlpha (0.25f)); g.drawHorizontalLine ((int) yy, c.x - dx, c.x + dx); }
        g.setColour (ICE.withAlpha (0.75f)); g.drawEllipse (c.x - 44, c.y - 8, 12, 22, 1.2f); g.drawEllipse (c.x + 32, c.y - 8, 12, 22, 1.2f);
        juce::Path nose; nose.addTriangle (c.x - 7, c.y - 40, c.x + 7, c.y - 40, c.x, c.y - 54); g.setColour (HOT.withAlpha (0.8f)); g.fillPath (nose);
        // collo e spalle
        juce::Path sh; sh.startNewSubPath (c.x - 90, c.y + 92); sh.quadraticTo (c.x - 80, c.y + 44, c.x - 20, c.y + 38); sh.lineTo (c.x + 20, c.y + 38); sh.quadraticTo (c.x + 80, c.y + 44, c.x + 90, c.y + 92);
        g.setColour (CYAN.withAlpha (0.35f)); g.strokePath (sh, juce::PathStrokeType (1.2f));
    }
    // pannelli laterali di vetro
    auto panel = [&] (juce::Rectangle<float> pr, const juce::String& t)
    {
        auto p = chamfer (pr, 14);
        { juce::ColourGradient pg (juce::Colour (0xcc07121f), pr.getX(), pr.getY(), juce::Colour (0xdd03070e), pr.getX(), pr.getBottom(), false); g.setGradientFill (pg); g.fillPath (p); }
        g.setColour (CYAN.withAlpha (0.4f)); g.strokePath (p, juce::PathStrokeType (1.1f));
        bracket (g, pr.reduced (5), ICE.withAlpha (0.7f), 12);
        text (g, t, { pr.getX() + 18, pr.getY() + 12, pr.getWidth() - 36, 18 }, chakra (15.0f, 0.2f), CYAN, juce::Justification::centredLeft);
        g.setColour (CYAN.withAlpha (0.25f)); g.drawHorizontalLine ((int) pr.getY() + 36, pr.getX() + 16, pr.getRight() - 16);
    };
    panel ({ 12, 66, 296, 640 }, "MODO DI VOLO");
    panel ({ 872, 66, 296, 640 }, "PROIETTORE");
    // barra in alto
    { juce::ColourGradient bar (juce::Colour (0xff030913), 0, 0, juce::Colour (0xff061426), 0, 56, false); g.setGradientFill (bar); g.fillRect (0, 0, W, 56); }
    g.setColour (CYAN.withAlpha (0.8f)); g.fillRect (0.0f, 55.0f, (float) W, 1.5f);
    glowText (g, "HOLOGRAM", { 20, 8, 300, 30 }, title (24.0f, 0.14f), ICE, 0.7f, juce::Justification::centredLeft);
    text (g, "JACKPOT CYBERNET  //  AD-LIB IN 3D", { 22, 38, 320, 14 }, mono (11.0f), CYAN, juce::Justification::centredLeft);
    { auto pb = hotR[H_NAME].expanded (44, 4); auto p = chamfer (pb, 9); g.setColour (juce::Colour (0xff040a14)); g.fillPath (p); g.setColour (CYAN.withAlpha (0.5f)); g.strokePath (p, juce::PathStrokeType (1.1f)); }
    text (g, "in cuffia si sente meglio: il 3D e' fatto per le orecchie", { STAGE.getX(), 690, STAGE.getWidth(), 14 }, mono (11.0f), DIM);
    for (float y = 56; y < H; y += 3) { g.setColour (juce::Colours::black.withAlpha (0.12f)); g.drawHorizontalLine ((int) y, 0, (float) W); }
}

void Editor::drawLive (juce::Graphics& g)
{
    const float amount = proc.value ("amount");
    const bool on = amount > 0.001f;
    // modi di volo
    for (int k = 0; k < kModes; ++k)
    {
        auto rr = modeRect (k); const bool cur = k == mode(); const bool hv = root.hot == H_MODE0 + k;
        auto p = chamfer (rr, 10);
        g.setColour (cur ? CYAN.withAlpha (0.14f) : (hv ? CYAN.withAlpha (0.06f) : juce::Colour (0x00000000))); g.fillPath (p);
        g.setColour (cur ? CYAN : CYAN.withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (cur ? 1.6f : 1.0f));
        // icona
        auto ic = juce::Rectangle<float> (rr.getX() + 12, rr.getY() + 14, 54, 54); const auto c = ic.getCentre();
        g.setColour (cur ? ICE : DIM);
        juce::Path ip;
        switch (k)
        {
            case 0: g.fillEllipse (c.x - 5, c.y - 5, 10, 10); g.drawEllipse (c.x - 14, c.y - 14, 28, 28, 1.0f); break;
            case 1: ip.addCentredArc (c.x, c.y, 22, 12, 0, 0.3f, 5.9f, true); g.strokePath (ip, juce::PathStrokeType (1.6f)); g.fillEllipse (c.x + 20, c.y - 6, 7, 7); break;
            case 2: g.drawArrow ({ c.x - 24, c.y + 8, c.x + 24, c.y - 4 }, 1.6f, 8, 8); break;
            case 3: { juce::Random q (5); for (int i = 0; i < 5; ++i) g.fillEllipse (c.x - 22 + q.nextFloat() * 44, c.y - 20 + q.nextFloat() * 40, 6, 6); break; }
            case 4: { ip.startNewSubPath (c.x, c.y); for (int i = 0; i < 60; ++i) { const float a = i * 0.2f, rd = i * 0.42f; ip.lineTo (c.x + std::cos (a) * rd, c.y + std::sin (a) * rd * 0.7f); } g.strokePath (ip, juce::PathStrokeType (1.3f)); break; }
            default: ip.addCentredArc (c.x, c.y - 10, 26, 26, 0, juce::MathConstants<float>::pi - 0.9f, juce::MathConstants<float>::pi + 0.9f, true); g.strokePath (ip, juce::PathStrokeType (1.6f)); g.fillEllipse (c.x - 4, c.y + 12, 8, 8); break;
        }
        glowText (g, modeName (k), { rr.getX() + 76, rr.getY() + 14, rr.getWidth() - 84, 24 }, chakra (20.0f, 0.12f), cur ? ICE : INK.withAlpha (0.7f), cur ? 0.5f : 0.0f, juce::Justification::centredLeft);
        g.setFont (mono (11.0f)); g.setColour (cur ? CYAN : DIM);
        g.drawFittedText (modeLine (k), juce::Rectangle<float> (rr.getX() + 76, rr.getY() + 40, rr.getWidth() - 84, 32).toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
    }
    // il suono: punto luminoso con la scia
    {
        g.saveState(); g.reduceClipRegion (STAGE.toNearestInt());
        const float r = 0.35f + 0.65f * dist;
        float d; const auto p = projectPolar (az, el, r, &d);
        const auto floor = projectPolar (az, 0, r);
        // linea verticale fino all'orizzonte + punto a terra: si capisce l'altezza
        g.setColour (HOT.withAlpha (on ? 0.5f : 0.2f)); { juce::Path dl; dl.startNewSubPath (p); dl.lineTo (floor); juce::Path dd; juce::PathStrokeType (1.0f).createDashedStroke (dd, dl, std::array<float, 2> { 3.0f, 4.0f }.data(), 2); g.fillPath (dd); }
        g.drawEllipse (floor.x - 8, floor.y - 3, 16, 6, 1.0f);
        // raggio dalla testa
        g.setColour (HOT.withAlpha (on ? 0.25f : 0.1f)); g.drawLine ({ project (0, 0, 0), p }, 1.0f);
        for (size_t i = 1; i < trail.size(); ++i)
        {
            const float f = (float) i / (float) trail.size();
            g.setColour (HOT.withAlpha ((on ? 0.6f : 0.2f) * f * f)); g.drawLine ({ trail[i - 1], trail[i] }, 1.0f + 3.0f * f);
        }
        const float s = (1.0f - 0.25f * d) * (10.0f + 14.0f * juce::jlimit (0.0f, 1.0f, std::sqrt (lvl) * 1.4f)) * (on ? 1.0f : 0.7f);
        { juce::ColourGradient orb (juce::Colours::white.withAlpha (on ? 0.95f : 0.4f), p.x, p.y, HOT.withAlpha (0.0f), p.x + s * 2.2f, p.y, true); g.setGradientFill (orb); g.fillEllipse (p.x - s * 2.2f, p.y - s * 2.2f, s * 4.4f, s * 4.4f); }
        g.setColour ((on ? HOT : DIM).interpolatedWith (juce::Colours::white, 0.4f)); g.fillEllipse (p.x - s * 0.45f, p.y - s * 0.45f, s * 0.9f, s * 0.9f);
        if (flash > 0.05f) { g.setColour (HOT.withAlpha (0.6f * flash)); g.drawEllipse (p.x - s * 3 * (2 - flash), p.y - s * 3 * (2 - flash), s * 6 * (2 - flash), s * 6 * (2 - flash), 1.5f); }
        g.restoreState();
        // lettura in basso
        auto ro = juce::Rectangle<float> (STAGE.getX() + 20, 664, STAGE.getWidth() - 40, 22);
        auto cell = [&] (int i, const juce::String& k, const juce::String& v) { auto c = ro.withWidth (ro.getWidth() / 4).translated (i * ro.getWidth() / 4, 0); text (g, k, c.withWidth (64), mono (12.0f), DIM, juce::Justification::centredRight); text (g, v, c.withTrimmedLeft (70), mono (16.0f), on ? ICE : DIM, juce::Justification::centredLeft); };
        cell (0, "AZ", juce::String (juce::roundToInt (az)) + juce::String::fromUTF8 ("\xc2\xb0"));
        cell (1, "EL", juce::String (juce::roundToInt (el)) + juce::String::fromUTF8 ("\xc2\xb0"));
        cell (2, "DIST", juce::String (juce::roundToInt (dist * 100)) + "%");
        cell (3, "STATO", on ? "PROIETTA" : "SPENTO");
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
    text (g, "<", R (Editor::H_PREV), chakra (24.0f), hot == Editor::H_PREV ? juce::Colours::white : CYAN);
    text (g, ">", R (Editor::H_NEXT), chakra (24.0f), hot == Editor::H_NEXT ? juce::Colours::white : CYAN);
    glowText (g, ed.proc.currentName().toUpperCase(), R (Editor::H_NAME), chakra (22.0f, 0.14f), hot == Editor::H_NAME ? juce::Colours::white : ICE, 0.4f);
    text (g, "SALVA", R (Editor::H_SAVE), chakra (16.0f, 0.14f), hot == Editor::H_SAVE ? juce::Colours::white : HOT);
    text (g, "ANNULLA", R (Editor::H_UNDO), chakra (15.0f, 0.1f), ed.proc.undo.canUndo() ? (hot == Editor::H_UNDO ? juce::Colours::white : INK) : DIM.withAlpha (0.6f));
    text (g, "RIPETI", R (Editor::H_REDO), chakra (15.0f, 0.1f), ed.proc.undo.canRedo() ? (hot == Editor::H_REDO ? juce::Colours::white : INK) : DIM.withAlpha (0.6f));
    ed.drawLive (g);
}
void Root::mouseDown (const juce::MouseEvent& e) { for (int h = 0; h < Editor::H_COUNT; ++h) if (ed.hotR[h].contains (e.position)) { ed.click (h); return; } }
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
    const juce::String deg = juce::String::fromUTF8 ("\xc2\xb0");
    auto pct = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };
    struct K { const char* id; const char* l; std::function<juce::String (float)> f; const char* tip; bool bip; int steps; };
    const K ks[] = {
        { "amount", "OLOGRAMMA", [] (float v) { return v < 0.002f ? juce::String ("SPENTO") : juce::String (juce::roundToInt (v * 100)) + "%"; }, "Quanto l'ad-lib entra nello spazio 3D. A zero passa identico.", false, 0 },
        { "azim", "AZIMUT", [deg] (float v) { return juce::String (juce::roundToInt (v)) + deg; }, "Dove sta intorno a te: 0 davanti, 90 a destra, -90 a sinistra, 180 dietro", true, 0 },
        { "elev", "ALTEZZA", [deg] (float v) { return juce::String (juce::roundToInt (v)) + deg; }, "Sotto o sopra la testa", false, 0 },
        { "dist", "DISTANZA", pct, "Quanto e' lontano (piu' basso, piu' scuro, piu' stanza)", false, 0 },
        { "size", "AMPIEZZA", pct, "Quanto e' grande il movimento (al massimo l'orbita fa il giro completo)", false, 0 },
        { "speed", "VELOCITA'", [] (float v) { return juce::String (speedName (juce::roundToInt (v))); }, "Quanto dura un giro, a tempo col BPM", false, 6 },
        { "doppler", "DOPPLER", pct, "Il suono si stira quando si avvicina o si allontana", false, 0 },
        { "room", "STANZA", pct, "Le pareti intorno: aiuta a sentirlo fuori dalla testa", false, 0 },
        { "out", "USCITA", [] (float v) { return juce::String (v, 1) + " dB"; }, "Volume della parte proiettata", false, 0 },
    };
    for (auto& k : ks)
    {
        auto kn = std::make_unique<Knob> (*this, k.id, k.l, k.f); kn->setTooltip (k.tip); kn->bipolar = k.bip; kn->steps = k.steps;
        root.addAndMakeVisible (*kn); knobs.push_back (std::move (kn));
    }
    knobs[0]->big = true; knobs[0]->setBounds (930, 108, 180, 176);
    for (int j = 0; j < 8; ++j) knobs[(size_t) (1 + j)]->setBounds (890 + (j % 2) * 132, 300 + (j / 2) * 100, 128, 98);
    root.addAndMakeVisible (sizeChip);
    auto userFiles = [] { auto f = Processor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.hologram"); f.sort(); return f; };
    browser.entries = [userFiles]
    {
        std::vector<jcyber::Entry> v;
        for (int i = 0; i < (int) presets().size(); ++i) v.push_back ({ presets()[(size_t) i].cat, presets()[(size_t) i].name, presets()[(size_t) i].note, i, false });
        auto files = userFiles(); for (int i = 0; i < files.size(); ++i) v.push_back ({ "I MIEI", files[i].getFileNameWithoutExtension(), "preset salvato da te", 1000 + i, true });
        return v;
    };
    browser.current = [this, userFiles] { if (proc.userName.isEmpty()) return proc.preset; auto files = userFiles(); for (int i = 0; i < files.size(); ++i) if (files[i].getFileNameWithoutExtension() == juce::File::createLegalFileName (proc.userName)) return 1000 + i; return -1; };
    browser.load = [this, userFiles] (const jcyber::Entry& e)
    {
        if (e.user) { auto files = userFiles(); if (juce::isPositiveAndBelow (e.id - 1000, files.size())) proc.loadUserPreset (files[e.id - 1000]); }
        else proc.loadPreset (e.id);
        root.repaint();
    };
    browser.save = [this] { askSave(); };
    browser.canOverwrite = [this] { return proc.userName.isNotEmpty(); };
    browser.overwrite = [this] { proc.saveUserPreset (proc.userName); };
    browser.folder = [] { Processor::presetFolder().revealToUser(); };
    browser.remove = [userFiles] (const jcyber::Entry& e) { auto files = userFiles(); if (juce::isPositiveAndBelow (e.id - 1000, files.size())) files[e.id - 1000].moveToTrash(); };
    browser.onClose = [this] { root.repaint(); };
    browser.title = "HOLOGRAM // TRAIETTORIE"; browser.sub = "VOLI SALVATI";
    browser.titleFont = title (22.0f, 0.12f); browser.nameFont = chakra (24.0f, 0.08f); browser.monoFont = mono (12.0f);
    browser.accent = CYAN; browser.accent2 = HOT; browser.ink = INK; browser.dim = DIM;
    browser.bg0 = juce::Colour (0xf5020610); browser.bg1 = juce::Colour (0xf5071628);
    root.addChildComponent (browser);
    hotR[H_PREV] = { 420, 12, 30, 32 }; hotR[H_NEXT] = { 766, 12, 30, 32 }; hotR[H_NAME] = { 452, 10, 312, 36 };
    hotR[H_SAVE] = { 828, 16, 70, 24 }; hotR[H_UNDO] = { 904, 16, 84, 24 }; hotR[H_REDO] = { 990, 16, 74, 24 };
    for (int k = 0; k < kModes; ++k) hotR[H_MODE0 + k] = modeRect (k);
    sizeChip.setBounds (1104, 20, 58, 15);
    browser.setBounds (0, 0, W, H);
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
void Editor::click (int h)
{
    if (h >= H_MODE0) { proc.undo.beginNewTransaction(); proc.setP ("mode", (float) (h - H_MODE0)); root.repaint(); return; }
    switch (h)
    {
        case H_PREV: case H_NEXT: { const int n = (int) presets().size(); proc.loadPreset ((juce::jmax (0, proc.preset) + (h == H_NEXT ? 1 : n - 1)) % n); break; }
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
    auto* w = new juce::AlertWindow ("SALVA IL PRESET", "Nome del preset", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("n", proc.currentName()); w->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Editor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe != nullptr && r == 1) { const auto n = w->getTextEditorContents ("n").trim(); if (n.isNotEmpty()) safe->proc.saveUserPreset (n); safe->root.repaint(); safe->browser.refresh(); }
    }), true);
}
void Editor::timerCallback()
{
    ++tick;
    const bool on = proc.value ("amount") > 0.001f;
    // se il proiettore e' spento il punto mostra dove andrebbe (posizione manuale)
    const float tAz = on ? proc.eng.uiAz.load() : proc.value ("azim"), tEl = on ? proc.eng.uiEl.load() : proc.value ("elev"), tD = on ? proc.eng.uiD.load() : proc.value ("dist");
    float dAz = tAz - az; while (dAz > 180) dAz -= 360; while (dAz < -180) dAz += 360;
    az += dAz * 0.6f; if (az > 180) az -= 360; if (az < -180) az += 360; el += (tEl - el) * 0.6f; dist += (tD - dist) * 0.6f;
    lvl = juce::jmax (proc.eng.uiLvl.load(), lvl * 0.85f);
    const int j = proc.eng.uiJumps.load(); if (j != lastJumps) { lastJumps = j; flash = 1; } else flash *= 0.85f;
    trail.push_back (projectPolar (az, el, 0.35f + 0.65f * dist)); if (trail.size() > 36) trail.erase (trail.begin());
    if (! browser.isVisible()) { root.repaint (STAGE.toNearestInt()); }
    if (proc.preset != lastPreset || proc.userName != lastUser) { lastPreset = proc.preset; lastUser = proc.userName; root.repaint (0, 0, W, 56); root.repaint (0, 60, 312, 660); }
    if (tick % 8 == 0) root.repaint (hotR[H_UNDO].getUnion (hotR[H_REDO]).toNearestInt());
    for (auto& k : knobs) { const float v = k->prm->getValue(); if (v != k->last) { k->last = v; k->repaint(); } }
    if (mode() != lastMode) { lastMode = mode(); root.repaint (0, 60, 312, 660); }
}
}
