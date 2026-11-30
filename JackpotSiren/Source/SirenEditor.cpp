#include "SirenEditor.h"

namespace jsir
{
using namespace ui;
namespace
{
void text (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centred)
{ g.setFont (f); g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f); }
void glowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, float on, juce::Justification j = juce::Justification::centred)
{
    g.setFont (f);
    for (int i = 3; i >= 1 && on > 0.01f; --i) { g.setColour (c.withAlpha (0.09f * on)); for (int a = 0; a < 8; ++a) g.drawFittedText (t, r.translated (std::cos (a * 0.785f) * i * 1.4f, std::sin (a * 0.785f) * i * 1.4f).toNearestInt(), j, 1, 0.6f); }
    g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.6f);
}
void screw (juce::Graphics& g, float x, float y)
{
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (x - 3.5f, y - 2.5f, 7, 7);
    juce::ColourGradient cg (juce::Colour (0xff77737f), x - 3, y - 3, juce::Colour (0xff1c1b21), x + 3, y + 3, false); g.setGradientFill (cg); g.fillEllipse (x - 3.5f, y - 3.5f, 7, 7);
    g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawLine (x - 2.5f, y + 1, x + 2.5f, y - 1, 1.0f);
}
void stripes (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour a, juce::Colour b)
{
    g.saveState(); g.reduceClipRegion (r.toNearestInt()); g.setColour (a); g.fillRect (r); g.setColour (b);
    for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 16) { juce::Path p; p.addQuadrilateral (x, r.getBottom(), x + 8, r.getBottom(), x + 8 + r.getHeight(), r.getY(), x + r.getHeight(), r.getY()); g.fillPath (p); }
    g.restoreState();
}
const juce::Rectangle<float> DISP { 428, 72, 560, 330 }, TOWER { 1000, 72, 166, 236 }, PLAY { 1000, 318, 166, 84 }, KEYS { 320, 640, 540, 64 };
juce::Rectangle<float> typeRect (int k) { return { 16 + (k % 2) * 202.0f, 72 + (k / 2) * 84.0f, 196, 78 }; }
juce::Rectangle<float> keyRect (int k, bool& black)
{
    static const int wi[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    static const float bx[12] = { 0, 0.7f, 0, 1.7f, 0, 0, 3.7f, 0, 4.7f, 0, 5.7f, 0 };
    const float ww = KEYS.getWidth() / 7.0f;
    black = wi[k] < 0;
    if (! black) return { KEYS.getX() + wi[k] * ww, KEYS.getY(), ww - 2, KEYS.getHeight() };
    return { KEYS.getX() + bx[k] * ww, KEYS.getY(), ww * 0.6f, KEYS.getHeight() * 0.6f };
}
const char* keyName (int k) { static const char* n[] = { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" }; return n[k % 12]; }
}

// =============================================================================================== manopole: manopole da pannello d'emergenza
Knob::Knob (Editor& e, const juce::String& id, juce::String l, std::function<juce::String (float)> fm)
    : ed (e), prm (e.P (id)), label (std::move (l)), fmt (std::move (fm))
{ setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
void Knob::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), v = prm->getValue(), a0 = -2.35f, a1 = 2.35f, av = a0 + (a1 - a0) * v;
    const bool hov = isMouseOverOrDragging();
    const juce::String t = fmt ? fmt (prm->convertFrom0to1 (v)) : prm->getCurrentValueAsText();
    const float lh = 20, vh = 22, S = juce::jmin (w - 34, h - lh - vh - 18), cx = w * 0.5f, cy = lh + 9 + S * 0.5f, R = S * 0.5f;
    text (g, label, { -10, 0, w + 20, lh }, raj (16.0f, 0.14f), hov ? juce::Colours::white : INK.withAlpha (0.85f));
    // scala a tacche
    for (int i = 0; i <= 20; ++i)
    {
        const float f = i / 20.0f, a = a0 + (a1 - a0) * f; const bool lit = f <= v + 1e-4f && (v > 0.002f || steps > 1);
        const float r1 = R + 6, r2 = R + (i % 5 == 0 ? 13.0f : 10.0f);
        g.setColour (lit ? AMBER : juce::Colour (0xff35323d)); g.drawLine (cx + std::sin (a) * r1, cy - std::cos (a) * r1, cx + std::sin (a) * r2, cy - std::cos (a) * r2, i % 5 == 0 ? 2.2f : 1.4f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.65f)); g.fillEllipse (cx - R + 3, cy - R + 6, R * 2, R * 2);
    { juce::ColourGradient body (juce::Colour (0xff3a3842), cx, cy - R, juce::Colour (0xff0e0d12), cx, cy + R, false); g.setGradientFill (body); g.fillEllipse (cx - R, cy - R, R * 2, R * 2); }
    for (int i = 0; i < 18; ++i) { const float a = av + i * juce::MathConstants<float>::twoPi / 18; g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (cx + std::sin (a) * (R - 2) - 2.2f, cy - std::cos (a) * (R - 2) - 2.2f, 4.4f, 4.4f); }
    const float rc = R * 0.72f;
    { juce::ColourGradient cap (juce::Colour (0xff4a4752), cx - rc * 0.6f, cy - rc, juce::Colour (0xff151419), cx + rc * 0.5f, cy + rc, false); g.setGradientFill (cap); g.fillEllipse (cx - rc, cy - rc, rc * 2, rc * 2); }
    { const juce::Point<float> p0 (cx + std::sin (av) * rc * 0.2f, cy - std::cos (av) * rc * 0.2f), p1 (cx + std::sin (av) * (rc - 1), cy - std::cos (av) * (rc - 1));
      g.setColour (RED.withAlpha (0.4f)); g.drawLine ({ p0, p1 }, 7.0f); g.setColour (juce::Colour (0xffff7a86)); g.drawLine ({ p0, p1 }, 2.6f); }
    // valore su un piccolo display ambra
    auto vr = juce::Rectangle<float> (6, h - vh, w - 12, vh - 2);
    g.setColour (juce::Colour (0xff120c04)); g.fillRoundedRectangle (vr, 3); g.setColour (juce::Colours::black); g.drawRoundedRectangle (vr, 3, 1.0f);
    text (g, t, vr, dot (15.0f), hov ? juce::Colour (0xffffe0a0) : AMBER);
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
    juce::Random r (911);
    g.fillAll (BLACK);
    // muro di lamiera
    for (float y = 56; y < H; y += 6) { g.setColour (juce::Colour (0xff0e0d13).interpolatedWith (juce::Colour (0xff131219), r.nextFloat())); g.fillRect (0.0f, y, (float) W, 6.0f); g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawHorizontalLine ((int) y, 0, (float) W); }
    // tasti dei tipi: cornici
    for (int k = 0; k < kTypes; ++k) { auto tr = typeRect (k); g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (tr.translated (3, 5), 8); }
    // display
    {
        auto d = DISP; g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (d.translated (4, 6), 10);
        juce::ColourGradient fr (juce::Colour (0xff2a2832), d.getX(), d.getY(), juce::Colour (0xff111016), d.getX(), d.getBottom(), false); g.setGradientFill (fr); g.fillRoundedRectangle (d, 10);
        auto in = d.reduced (12); g.setColour (juce::Colour (0xff0b0702)); g.fillRoundedRectangle (in, 6);
        for (float x = in.getX() + 2; x < in.getRight(); x += 4) for (float y = in.getY() + 2; y < in.getBottom(); y += 4) { g.setColour (AMBER.withAlpha (0.035f)); g.fillRect (x, y, 2.0f, 2.0f); }
        for (auto pt : { juce::Point<float> (d.getX() + 6, d.getY() + 6), juce::Point<float> (d.getRight() - 6, d.getY() + 6), juce::Point<float> (d.getX() + 6, d.getBottom() - 6), juce::Point<float> (d.getRight() - 6, d.getBottom() - 6) }) screw (g, pt.x, pt.y);
    }
    // torretta del lampeggiante
    {
        auto t = TOWER; g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (t.translated (4, 6), 10);
        juce::ColourGradient fr (juce::Colour (0xff23212a), t.getX(), t.getY(), juce::Colour (0xff0c0b10), t.getX(), t.getBottom(), false); g.setGradientFill (fr); g.fillRoundedRectangle (t, 10);
        stripes (g, { t.getX() + 10, t.getBottom() - 30, t.getWidth() - 20, 16 }, AMBER.withAlpha (0.8f), BLACK);
        // base del lampeggiante
        g.setColour (juce::Colour (0xff3a3842)); g.fillRoundedRectangle (t.getCentreX() - 46, t.getY() + 150, 92, 22, 4);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawRoundedRectangle (t.getCentreX() - 46, t.getY() + 150, 92, 22, 4, 1.0f);
        text (g, "PERICOLO // FX", { t.getX(), t.getBottom() - 54, t.getWidth(), 18 }, raj (13.0f, 0.2f), DIM);
    }
    // pannello comandi
    {
        auto p = juce::Rectangle<float> (12, 414, W - 24, 296);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (p.translated (4, 6), 12);
        juce::ColourGradient fr (juce::Colour (0xff1f1d25), p.getX(), p.getY(), juce::Colour (0xff0d0c11), p.getX(), p.getBottom(), false); g.setGradientFill (fr); g.fillRoundedRectangle (p, 12);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawRoundedRectangle (p, 12, 1.2f);
        stripes (g, { p.getX() + 16, p.getY() + 10, 120, 10 }, AMBER.withAlpha (0.8f), BLACK);
        stripes (g, { p.getRight() - 136, p.getY() + 10, 120, 10 }, AMBER.withAlpha (0.8f), BLACK);
        for (auto pt : { juce::Point<float> (p.getX() + 10, p.getY() + 30), juce::Point<float> (p.getRight() - 10, p.getY() + 30), juce::Point<float> (p.getX() + 10, p.getBottom() - 10), juce::Point<float> (p.getRight() - 10, p.getBottom() - 10) }) screw (g, pt.x, pt.y);
        text (g, "PROVA LA NOTA", { KEYS.getX(), KEYS.getY() - 22, KEYS.getWidth(), 18 }, raj (14.0f, 0.2f), DIM);
        text (g, "da Ableton: suona una nota e l'effetto arriva su quella nota", { 20, 676, 290, 30 }, raj (13.0f, 0.04f), DIM, juce::Justification::centredLeft);
        text (g, "segue il BPM del brano", { 880, 676, 280, 30 }, raj (13.0f, 0.04f), DIM, juce::Justification::centredRight);
    }
    // barra in alto
    g.setColour (juce::Colour (0xff050407)); g.fillRect (0, 0, W, 56);
    g.setColour (RED); g.fillRect (0.0f, 54.0f, W * 0.5f, 2.0f); g.setColour (BLUE); g.fillRect (W * 0.5f, 54.0f, W * 0.5f, 2.0f);
    text (g, "SIREN", { 20, 4, 200, 38 }, bungee (32.0f), INK, juce::Justification::centredLeft);
    text (g, "JACKPOT CYBERNET  //  FX DI PASSAGGIO", { 22, 38, 320, 14 }, raj (13.0f, 0.12f), AMBER, juce::Justification::centredLeft);
    { auto pb = hotR[H_NAME].expanded (44, 4); g.setColour (juce::Colour (0xff0e0a04)); g.fillRoundedRectangle (pb, 6); g.setColour (AMBER.withAlpha (0.4f)); g.drawRoundedRectangle (pb, 6, 1.2f); }
}

void Editor::drawLive (juce::Graphics& g)
{
    const int ty = type();
    // tasti dei tipi
    for (int k = 0; k < kTypes; ++k)
    {
        auto tr = typeRect (k); const bool cur = k == ty, hv = root.hot == H_TYPE0 + k;
        juce::ColourGradient bg2 (cur ? juce::Colour (0xff3a1016) : juce::Colour (0xff24222b), tr.getX(), tr.getY(), cur ? juce::Colour (0xff1a070a) : juce::Colour (0xff121117), tr.getX(), tr.getBottom(), false);
        g.setGradientFill (bg2); g.fillRoundedRectangle (tr, 8);
        g.setColour (cur ? RED : (hv ? INK.withAlpha (0.4f) : juce::Colours::white.withAlpha (0.08f))); g.drawRoundedRectangle (tr, 8, cur ? 1.8f : 1.0f);
        // spia
        const auto lc = (k % 2 == 0) ? RED : BLUE;
        const float sx = tr.getX() + 22, sy = tr.getCentreY();
        if (cur) { juce::ColourGradient gl (lc.withAlpha (0.6f), sx, sy, lc.withAlpha (0.0f), sx + 18, sy, true); g.setGradientFill (gl); g.fillEllipse (sx - 18, sy - 18, 36, 36); }
        g.setColour (cur ? lc.interpolatedWith (juce::Colours::white, 0.3f) : lc.withAlpha (0.25f)); g.fillEllipse (sx - 7, sy - 7, 14, 14);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawEllipse (sx - 7, sy - 7, 14, 14, 1.2f);
        glowText (g, typeName (k), { tr.getX() + 40, tr.getY() + 8, tr.getWidth() - 48, 34 }, bungee (k == 7 ? 19.0f : 21.0f), cur ? INK : INK.withAlpha (0.6f), cur ? 0.4f : 0.0f, juce::Justification::centredLeft);
        g.setFont (raj (12.5f, 0.02f)); g.setColour (cur ? INK.withAlpha (0.75f) : DIM);
        g.drawFittedText (typeLine (k), juce::Rectangle<float> (tr.getX() + 40, tr.getY() + 40, tr.getWidth() - 50, 32).toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
    }
    // display: curva altezza (linea) e volume (riempimento) lungo la lunghezza
    {
        auto in = DISP.reduced (24, 20).withTrimmedTop (30).withTrimmedBottom (34);
        const int len = juce::roundToInt (proc.value ("len")); const float beats = lenBeats (len), range = juce::jmax (1.0f, proc.value ("range"));
        text (g, juce::String (typeName (ty)) + "  //  " + lenName (len) + "  //  " + juce::String (juce::roundToInt (proc.value ("range"))) + " ST", { DISP.getX() + 24, DISP.getY() + 18, DISP.getWidth() - 48, 22 }, dot (19.0f), AMBER, juce::Justification::centredLeft);
        text (g, typeLine (ty), { DISP.getX() + 24, DISP.getBottom() - 46, DISP.getWidth() - 48, 22 }, dot (14.0f), AMBER.withAlpha (0.7f), juce::Justification::centredLeft);
        // griglia a battiti
        for (int b = 0; b <= (int) beats; ++b)
        {
            const float x = in.getX() + in.getWidth() * b / beats;
            g.setColour (AMBER.withAlpha (b % 4 == 0 ? 0.28f : 0.1f)); g.drawVerticalLine ((int) x, in.getY(), in.getBottom());
            if (b % 4 == 0 && b < (int) beats && beats <= 32) text (g, juce::String (b / 4 + 1), { x + 3, in.getBottom() - 14, 24, 12 }, dot (11.0f), AMBER.withAlpha (0.5f), juce::Justification::centredLeft);
        }
        float semi, amp; float minS = 1e9, maxS = -1e9;
        for (int i = 0; i <= 200; ++i) { curve (ty, i / 200.0f, range, beats, semi, amp); minS = juce::jmin (minS, semi); maxS = juce::jmax (maxS, semi); }
        if (maxS - minS < 1) { minS -= 1; maxS += 1; }
        juce::Path ampP; ampP.startNewSubPath (in.getX(), in.getBottom());
        juce::Path pit;
        for (int i = 0; i <= 280; ++i)
        {
            const float p = i / 280.0f; curve (ty, p, range, beats, semi, amp);
            const float x = in.getX() + in.getWidth() * p;
            ampP.lineTo (x, in.getBottom() - amp * in.getHeight() * 0.9f);
            const float y = in.getBottom() - (semi - minS) / (maxS - minS) * in.getHeight() * 0.85f - in.getHeight() * 0.06f;
            if (i == 0) pit.startNewSubPath (x, y); else pit.lineTo (x, y);
        }
        ampP.lineTo (in.getRight(), in.getBottom()); ampP.closeSubPath();
        g.setColour (AMBER.withAlpha (0.12f)); g.fillPath (ampP);
        if (ty != 5) { g.setColour (AMBER.withAlpha (0.3f)); g.strokePath (pit, juce::PathStrokeType (6.0f)); g.setColour (juce::Colour (0xffffd27a)); g.strokePath (pit, juce::PathStrokeType (2.2f)); }
        text (g, ty == 5 ? "SOLO RUMORE" : "NOTA", { in.getRight() - 100, in.getY() - 2, 96, 14 }, dot (12.0f), AMBER.withAlpha (0.7f), juce::Justification::centredRight);
        if (pos >= 0 && pos <= 1)
        {
            const float x = in.getX() + in.getWidth() * pos;
            g.setColour (RED.withAlpha (0.3f)); g.fillRect (x - 4, in.getY(), 8.0f, in.getHeight()); g.setColour (RED); g.fillRect (x - 1, in.getY(), 2.0f, in.getHeight());
        }
        for (float y = DISP.getY() + 12; y < DISP.getBottom() - 12; y += 3) { g.setColour (juce::Colours::black.withAlpha (0.18f)); g.drawHorizontalLine ((int) y, DISP.getX() + 12, DISP.getRight() - 12); }
    }
    // lampeggiante: cupola con due luci che girano
    {
        const float cx = TOWER.getCentreX(), cy = TOWER.getY() + 104, R = 50;
        const float on = active ? 1.0f : 0.0f;
        if (active)
            for (int s = 0; s < 2; ++s)
            {
                const float a = spin + s * juce::MathConstants<float>::pi; const auto c = s == 0 ? RED : BLUE;
                const float side = std::sin (a);   // -1 sinistra, +1 destra
                juce::Path beam; beam.startNewSubPath (cx, cy); beam.lineTo (cx + side * 160, cy - 70); beam.lineTo (cx + side * 160, cy + 70); beam.closeSubPath();
                g.setColour (c.withAlpha (0.12f * std::abs (std::cos (a)) + 0.04f)); g.fillPath (beam);
            }
        // cupola
        juce::Path dome; dome.addRoundedRectangle (cx - R, cy - R * 1.1f, R * 2, R * 2.1f, R * 0.9f);
        { juce::ColourGradient dg (juce::Colour (0x553a3a48), cx - R, cy, juce::Colour (0x22000000), cx + R, cy, false); g.setGradientFill (dg); g.fillPath (dome); }
        g.saveState(); g.reduceClipRegion (dome);
        for (int s = 0; s < 2; ++s)
        {
            const float a = spin + s * juce::MathConstants<float>::pi; const auto c = s == 0 ? RED : BLUE;
            const float lx = cx + std::sin (a) * R * 0.55f, front = 0.5f + 0.5f * std::cos (a);
            const float al = active ? (0.25f + 0.75f * front) : 0.18f;
            juce::ColourGradient lg (c.withAlpha (al), lx, cy, c.withAlpha (0.0f), lx + R * 1.1f, cy, true); g.setGradientFill (lg); g.fillEllipse (lx - R * 1.1f, cy - R * 1.1f, R * 2.2f, R * 2.2f);
            g.setColour (c.interpolatedWith (juce::Colours::white, 0.5f * front * on).withAlpha (active ? 0.9f : 0.35f)); g.fillEllipse (lx - 10, cy - 14, 20, 28);
        }
        g.restoreState();
        g.setColour (juce::Colours::white.withAlpha (0.18f)); g.strokePath (dome, juce::PathStrokeType (1.2f));
        g.setColour (juce::Colours::white.withAlpha (0.25f)); g.fillRoundedRectangle (cx - R * 0.6f, cy - R * 0.95f, R * 0.5f, R * 0.9f, 8);
        text (g, active ? "IN ONDA" : "PRONTO", { TOWER.getX(), TOWER.getY() + 8, TOWER.getWidth(), 20 }, dot (16.0f), active ? RED : DIM);
    }
    // tasto PROVA
    {
        const bool hv = root.hot == H_PLAY;
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (PLAY.translated (3, 5), 10);
        juce::ColourGradient pg (hv ? juce::Colour (0xffff4a5a) : RED, PLAY.getX(), PLAY.getY(), RED.darker (0.7f), PLAY.getX(), PLAY.getBottom(), false); g.setGradientFill (pg); g.fillRoundedRectangle (PLAY, 10);
        g.setColour (juce::Colours::white.withAlpha (0.3f)); g.drawRoundedRectangle (PLAY.reduced (2), 9, 1.0f);
        text (g, "PROVA", PLAY.withTrimmedBottom (22), bungee (28.0f), juce::Colours::white);
        text (g, "nota " + juce::String (keyName (juce::roundToInt (proc.value ("key")))) + "3", PLAY.withTrimmedTop (52), raj (14.0f), juce::Colours::white.withAlpha (0.8f));
    }
    // tastiera di prova
    {
        const int sel = juce::roundToInt (proc.value ("key"));
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < 12; ++k)
            {
                bool black; auto kr = keyRect (k, black); if ((pass == 1) != black) continue;
                const bool on = k == sel, hv = root.hot == H_KEY0 + k;
                if (black) { g.setColour (on ? RED : (hv ? juce::Colour (0xff3a3842) : juce::Colour (0xff111015))); g.fillRoundedRectangle (kr, 3); g.setColour (juce::Colours::black); g.drawRoundedRectangle (kr, 3, 1.0f); }
                else
                {
                    juce::ColourGradient kg (on ? juce::Colour (0xffffd0d4) : (hv ? juce::Colours::white : juce::Colour (0xffdcd8e2)), kr.getX(), kr.getY(), on ? RED : juce::Colour (0xffa29eab), kr.getX(), kr.getBottom(), false);
                    g.setGradientFill (kg); g.fillRoundedRectangle (kr, 3); g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawRoundedRectangle (kr, 3, 1.0f);
                    text (g, keyName (k), kr.withTrimmedTop (kr.getHeight() - 18), raj (11.0f), juce::Colours::black.withAlpha (0.6f));
                }
            }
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
    text (g, "<", R (Editor::H_PREV), raj (26.0f), hot == Editor::H_PREV ? juce::Colours::white : AMBER);
    text (g, ">", R (Editor::H_NEXT), raj (26.0f), hot == Editor::H_NEXT ? juce::Colours::white : AMBER);
    glowText (g, ed.proc.currentName().toUpperCase(), R (Editor::H_NAME), dot (24.0f, 0.06f), hot == Editor::H_NAME ? juce::Colours::white : AMBER, 0.4f);
    text (g, "SALVA", R (Editor::H_SAVE), raj (17.0f, 0.14f), hot == Editor::H_SAVE ? juce::Colours::white : RED);
    text (g, "ANNULLA", R (Editor::H_UNDO), raj (16.0f, 0.1f), ed.proc.undo.canUndo() ? (hot == Editor::H_UNDO ? juce::Colours::white : INK) : DIM.withAlpha (0.6f));
    text (g, "RIPETI", R (Editor::H_REDO), raj (16.0f, 0.1f), ed.proc.undo.canRedo() ? (hot == Editor::H_REDO ? juce::Colours::white : INK) : DIM.withAlpha (0.6f));
    ed.drawLive (g);
}
void Root::mouseDown (const juce::MouseEvent& e)
{
    // prima i tasti neri (stanno sopra i bianchi)
    for (int k = 0; k < 12; ++k) { bool black; auto kr = keyRect (k, black); if (black && kr.contains (e.position)) { ed.click (Editor::H_KEY0 + k); return; } }
    for (int h = 0; h < Editor::H_COUNT; ++h) if (ed.hotR[h].contains (e.position)) { ed.click (h); return; }
}
void Root::mouseMove (const juce::MouseEvent& e)
{
    int h = -1;
    for (int k = 0; k < 12; ++k) { bool black; auto kr = keyRect (k, black); if (black && kr.contains (e.position)) { h = Editor::H_KEY0 + k; break; } }
    if (h < 0) for (int i = 0; i < Editor::H_COUNT; ++i) if (ed.hotR[i].contains (e.position)) { h = i; break; }
    if (h != hot) { hot = h; repaint(); setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
}

// =============================================================================================== editor
Editor::Editor (Processor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setWantsKeyboardFocus (true);
    addAndMakeVisible (root);
    auto pct = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };
    struct K { const char* id; const char* l; std::function<juce::String (float)> f; const char* tip; int steps; };
    const K ks[] = {
        { "len", "LUNGHEZZA", [] (float v) { return juce::String (lenName (juce::roundToInt (v))); }, "Quanto dura l'effetto, a tempo col BPM", 6 },
        { "range", "ESCURSIONE", [] (float v) { return juce::String (juce::roundToInt (v)) + " ST"; }, "Di quanti semitoni sale o scende", 0 },
        { "tone", "TONO", pct, "Scuro o brillante", 0 },
        { "noise", "RUMORE", pct, "Quanto rumore insieme alla nota", 0 },
        { "drive", "DRIVE", pct, "Saturazione", 0 },
        { "width", "LARGHEZZA", pct, "Quanto e' largo nello stereo", 0 },
        { "echo", "ECO", pct, "Eco a 1/8 puntato, a tempo", 0 },
        { "space", "SPAZIO", pct, "Riverbero grande", 0 },
        { "level", "VOLUME", [] (float v) { return juce::String (v, 1) + " dB"; }, "Volume d'uscita", 0 },
    };
    for (auto& k : ks)
    {
        auto kn = std::make_unique<Knob> (*this, k.id, k.l, k.f); kn->setTooltip (k.tip); kn->steps = k.steps;
        root.addAndMakeVisible (*kn); knobs.push_back (std::move (kn));
    }
    for (int j = 0; j < 9; ++j) knobs[(size_t) j]->setBounds (34 + j * 124, 440, 118, 164);
    root.addAndMakeVisible (sizeChip);
    auto userFiles = [] { auto f = Processor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.siren"); f.sort(); return f; };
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
    browser.title = "SIREN // ARSENALE"; browser.sub = "EFFETTI PRONTI";
    browser.titleFont = bungee (26.0f); browser.nameFont = raj (26.0f, 0.1f); browser.monoFont = dot (13.0f);
    browser.accent = RED; browser.accent2 = AMBER; browser.ink = INK; browser.dim = DIM;
    browser.bg0 = juce::Colour (0xf607060a); browser.bg1 = juce::Colour (0xf61a1520);
    root.addChildComponent (browser);
    hotR[H_PREV] = { 420, 12, 30, 32 }; hotR[H_NEXT] = { 766, 12, 30, 32 }; hotR[H_NAME] = { 452, 10, 312, 36 };
    hotR[H_SAVE] = { 828, 16, 70, 24 }; hotR[H_UNDO] = { 904, 16, 84, 24 }; hotR[H_REDO] = { 990, 16, 74, 24 };
    hotR[H_PLAY] = PLAY;
    for (int k = 0; k < kTypes; ++k) hotR[H_TYPE0 + k] = typeRect (k);
    for (int k = 0; k < 12; ++k) { bool black; hotR[H_KEY0 + k] = keyRect (k, black); if (! black) hotR[H_KEY0 + k] = hotR[H_KEY0 + k].withTrimmedTop (0); }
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
    if (h >= H_KEY0) { proc.setP ("key", (float) (h - H_KEY0)); proc.trigger (48 + h - H_KEY0); root.repaint(); return; }
    if (h >= H_TYPE0) { proc.undo.beginNewTransaction(); proc.setP ("type", (float) (h - H_TYPE0)); root.repaint(); return; }
    switch (h)
    {
        case H_PLAY: proc.trigger (48 + juce::roundToInt (proc.value ("key"))); break;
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
    lvl = juce::jmax (proc.eng.uiLvl.load(), lvl * 0.85f);
    pos = proc.eng.uiPos.load();
    active = pos >= 0 || lvl > 0.01f;
    if (active) spin += 0.22f;
    if (! browser.isVisible())
    {
        if (active || lastActive != active) { root.repaint (TOWER.expanded (170, 0).toNearestInt()); root.repaint (DISP.toNearestInt()); }
        else if (std::abs (pos - lastPos) > 1e-4f) root.repaint (DISP.toNearestInt());
    }
    lastActive = active; lastPos = pos;
    if (proc.preset != lastPreset || proc.userName != lastUser) { lastPreset = proc.preset; lastUser = proc.userName; root.repaint(); }
    if (tick % 8 == 0) root.repaint (hotR[H_UNDO].getUnion (hotR[H_REDO]).toNearestInt());
    for (auto& k : knobs) { const float v = k->prm->getValue(); if (v != k->last) { k->last = v; k->repaint(); root.repaint (DISP.toNearestInt()); } }
    if (type() != lastType) { lastType = type(); root.repaint(); }
}
}
