#include "OcEditor.h"
#include <map>

namespace joc
{
using namespace col;
namespace
{
void text (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft)
{ g.setFont (f); g.setColour (c); g.drawText (t, r, j, false); }
const int padEv[6] = { EV_IMPL, EV_ESPL, EV_VEL, EV_GLITCH, EV_SPAZIO, EV_FILL };
const char* padName[6] = { "IMPLODI", "ESPLODI", "VELOCITA'", "GLITCH", "SPAZIO", "FILL" };
juce::Rectangle<float> padR (int k) { return { 1040.0f + (k % 2) * 112.0f, 104.0f + (k / 2) * 72.0f, 104, 66 }; }
juce::Rectangle<float> slotR (int i) { return { 320.0f + i * 36.0f, 14, 32, 34 }; }
const juce::Rectangle<float> grooveR { 468, 26, 132, 26 }, gAmtR { 602, 26, 36, 26 }, genreR { 648, 26, 128, 26 }, moodR { 784, 26, 106, 26 }, diceR { 898, 24, 30, 30 },
                             mutaR { 934, 24, 52, 30 }, playR { 1056, 10, 50, 42 }, midiR { 1112, 9, 160, 20 }, intR { 1112, 33, 160, 20 },
                             kitR { 628, 74, 124, 26 }, srcR { 756, 74, 96, 26 }, scanR { 856, 74, 128, 26 }, kitMenuR { 988, 74, 26, 26 }, hudR { 372, 72, 646, 30 },
                             formaOnR { 96, 431, 60, 24 }, panelR { 372, 70, 646, 344 },
                             giroR { 1074, 429, 112, 28 }, halfR { 1190, 429, 44, 28 }, prevR { 1238, 429, 18, 28 }, nextR { 1258, 429, 18, 28 };
juce::Rectangle<float> barR (int b) { const float w = (Editor::cellX (15) + Editor::CW - Editor::X0) / kBars; return { Editor::X0 + b * w + 2, 429, w - 4, 28 }; }
float laneTopX (int i) { return 470.0f + 340.0f / 9.0f * (i + 0.5f); }
float laneBotX (int i) { return 1280.0f / 9.0f * (i + 0.5f); }
juce::String fmtDb (float v) { return v <= -59.5f ? juce::String ("-inf") : (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; }
juce::String fmtPct (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; }
juce::String fmtPan (float v) { return std::abs (v) < 0.02f ? juce::String ("C") : (v < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (v) * 100)); }
juce::String fmtSt (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " st"; }
juce::String fmtMs (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " ms"; }
void glowLine (juce::Graphics& g, juce::Line<float> l, juce::Colour c, float w)
{
    g.setColour (c.withAlpha (0.18f)); g.drawLine (l, w * 4.5f);
    g.setColour (c.withAlpha (0.35f)); g.drawLine (l, w * 2.2f);
    g.setColour (c); g.drawLine (l, w);
}
void hazard (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour a, juce::Colour b)
{
    g.saveState(); g.reduceClipRegion (r.toNearestInt()); g.setColour (b); g.fillRect (r); g.setColour (a);
    for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 14) { juce::Path p; p.addQuadrilateral (x, r.getBottom(), x + 7, r.getBottom(), x + 7 + r.getHeight(), r.getY(), x + r.getHeight(), r.getY()); g.fillPath (p); }
    g.restoreState();
}
}

// ======================================================================================= manopola
Knob::Knob (Editor& e, const juce::String& id, const juce::String& l, juce::Colour cc, std::function<juce::String (float)> f, int st)
    : prm (e.P (id)), label (l), c (cc), fmt (std::move (f)), steps (st) {}
void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float v = prm->getValue(); last = v;
    text (g, label, r.withHeight (13), mon (9.0f, 0.12f), c, juce::Justification::centred);
    const float S = juce::jmin (r.getWidth() - 6, r.getHeight() - 32);
    auto kr = juce::Rectangle<float> (S, S).withCentre ({ r.getCentreX(), r.getY() + 15 + S / 2 });
    const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
    g.setColour (P); g.fillEllipse (kr); g.setColour (K); g.drawEllipse (kr, 2);
    juce::Path bgA; bgA.addCentredArc (kr.getCentreX(), kr.getCentreY(), S * 0.42f, S * 0.42f, 0, a0, a1, true);
    g.setColour (juce::Colour (0xff2a2440)); g.strokePath (bgA, juce::PathStrokeType (3.5f));
    const float from = bipolar ? (a0 + a1) * 0.5f : a0, to = a0 + (a1 - a0) * v;
    juce::Path va; va.addCentredArc (kr.getCentreX(), kr.getCentreY(), S * 0.42f, S * 0.42f, 0, juce::jmin (from, to), juce::jmax (from, to), true);
    g.setColour (c.withAlpha (0.3f)); g.strokePath (va, juce::PathStrokeType (7.0f));
    g.setColour (c); g.strokePath (va, juce::PathStrokeType (3.5f));
    const float an = to - juce::MathConstants<float>::halfPi;
    g.setColour (W); g.drawLine (kr.getCentreX(), kr.getCentreY(), kr.getCentreX() + std::cos (an) * S * 0.36f, kr.getCentreY() + std::sin (an) * S * 0.36f, 2.6f);
    text (g, fmt (prm->convertFrom0to1 (v)), r.removeFromBottom (14), mon (9.5f), W, juce::Justification::centred);
}
void Knob::mouseDown (const juce::MouseEvent&) { start = prm->getValue(); prm->beginChangeGesture(); }
void Knob::mouseDrag (const juce::MouseEvent& e)
{
    float v = juce::jlimit (0.0f, 1.0f, start - e.getDistanceFromDragStartY() * (e.mods.isShiftDown() ? 0.0015f : 0.006f));
    if (steps > 1) v = std::round (v * (steps - 1)) / (steps - 1);
    prm->setValueNotifyingHost (v); repaint();
}
void Knob::mouseUp (const juce::MouseEvent&) { prm->endChangeGesture(); }
void Knob::mouseDoubleClick (const juce::MouseEvent&) { prm->setValueNotifyingHost (prm->getDefaultValue()); repaint(); }
void Knob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    float v = prm->getValue() + (steps > 1 ? (w.deltaY > 0 ? 1.0f : -1.0f) / (steps - 1) : w.deltaY * 0.08f);
    prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v)); repaint();
}

// ======================================================================================= radice
int Root::rowAt (float y) const { const int r = (int) std::floor ((y - Editor::GY) / Editor::RH); return y >= Editor::GY && r >= 0 && r < kTracks ? r : -1; }

void Root::paint (juce::Graphics& g)
{
    auto& p = ed.proc;
    if (bg.isValid()) g.drawImage (bg, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    else g.fillAll (K);
    const int slot = p.slot();
    // ---------------------------------------------------------------- testata
    for (int i = 0; i < kPatterns; ++i)
    {
        auto r = slotR (i); const bool on = i == slot;
        g.setColour (on ? Y : P); g.fillRect (r); g.setColour (Y.withAlpha (on ? 1.0f : 0.5f)); g.drawRect (r, 1.2f);
        text (g, juce::String::charToString ((juce::juce_wchar) ('A' + i)), r, arc (15), on ? K : Y.withAlpha (0.8f), juce::Justification::centred);
    }
    auto lockIcon = [&g] (juce::Rectangle<float> lr, bool lk, juce::Colour c)
    {
        g.setColour (lk ? c : c.withAlpha (0.4f));
        juce::Path sh2; sh2.addCentredArc (lr.getCentreX(), lr.getY() + 6, 4.0f, 4.5f, 0, -juce::MathConstants<float>::halfPi, lk ? juce::MathConstants<float>::halfPi : 0.6f, true);
        g.strokePath (sh2, juce::PathStrokeType (1.6f)); g.fillRect (lr.getX() + 1, lr.getY() + 6.5f, lr.getWidth() - 2, 7.5f);
    };
    text (g, "GROOVE", { grooveR.getX(), 8, 130, 14 }, mon (8.5f, 0.25f), D);
    g.setColour (P); g.fillRect (grooveR); g.setColour (C); g.drawRect (grooveR, 1.2f);
    text (g, grooveName (juce::roundToInt (p.value ("groove"))), grooveR.reduced (7, 0), arc (11.5f), C);
    g.setColour (P); g.fillRect (gAmtR); g.setColour (C.withAlpha (0.5f)); g.drawRect (gAmtR, 1.0f);
    text (g, fmtPct (p.value ("grooveAmt")), gAmtR, mon (9.5f), C, juce::Justification::centred);
    text (g, p.genreLock ? "GENERE (bloccato)" : "GENERE", { genreR.getX(), 8, 130, 14 }, mon (8.5f, 0.15f), p.genreLock ? Y : D);
    g.setColour (P); g.fillRect (genreR); g.setColour (Y); g.drawRect (genreR, 1.2f);
    lockIcon ({ genreR.getX() + 6, genreR.getY() + 5, 12, 15 }, p.genreLock, Y);
    { g.setFont (arc (11.0f)); g.setColour (Y); g.drawFittedText (genName (juce::roundToInt (p.value ("genre"))), genreR.withTrimmedLeft (22).reduced (2, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f); }
    text (g, p.moodLock ? "MOOD (bloccato)" : "MOOD", { moodR.getX(), 8, 110, 14 }, mon (8.5f, 0.15f), p.moodLock ? M : D);
    g.setColour (P); g.fillRect (moodR); g.setColour (M); g.drawRect (moodR, 1.2f);
    lockIcon ({ moodR.getX() + 6, moodR.getY() + 5, 12, 15 }, p.moodLock, M);
    text (g, moodName (juce::roundToInt (p.value ("mood"))), moodR.withTrimmedLeft (22).reduced (2, 0), arc (11.0f), M);
    {   // dado
        auto d = diceR; g.setColour (hover.isFinite() && diceR.contains (hover) ? M : W); g.fillRoundedRectangle (d, 4); g.setColour (K);
        for (auto pt : { juce::Point<float> (.27f, .27f), { .73f, .73f }, { .5f, .5f }, { .73f, .27f }, { .27f, .73f } }) g.fillEllipse (d.getX() + pt.x * d.getWidth() - 2.6f, d.getY() + pt.y * d.getHeight() - 2.6f, 5.2f, 5.2f);
    }
    g.setColour (mutaR.contains (hover) ? C : P); g.fillRect (mutaR); g.setColour (C); g.drawRect (mutaR, 1.2f);
    text (g, "MUTA", mutaR, arc (11), mutaR.contains (hover) ? K : C, juce::Justification::centred);
    text (g, "MUTA " + fmtPct (p.mutaAmt.load()), { mutaR.getX() - 4, 8, 64, 14 }, mon (8.5f, 0.12f), D);
    text (g, "BPM", { 992, 8, 60, 14 }, mon (8.5f, 0.25f), D);
    text (g, juce::String (juce::roundToInt (p.uiBpm.load())), { 990, 22, 64, 32 }, arc (23), W);
    {
        const bool run = p.uiG.load() >= 0;
        g.setColour (run ? Y : M); g.fillRect (playR); g.setColour (K);
        if (run) g.fillRect (playR.getCentreX() - 8, playR.getCentreY() - 8, 16.0f, 16.0f);   // stop
        else { juce::Path tri; tri.addTriangle (playR.getCentreX() - 7, playR.getCentreY() - 10, playR.getCentreX() + 11, playR.getCentreY(), playR.getCentreX() - 7, playR.getCentreY() + 10); g.fillPath (tri); }
    }
    // HUD del kit sopra la scena
    if (! ed.panelOpen)
    {
        g.setColour (K.withAlpha (0.78f)); g.fillRect (hudR); g.setColour (O.withAlpha (0.8f)); g.drawRect (hudR, 1.0f);
        text (g, "KIT", { hudR.getX() + 8, hudR.getY() + 2, 30, 12 }, mon (8, 0.2f), D);
        { g.setFont (arc (11.5f)); g.setColour (O); g.drawFittedText (p.kitName, juce::Rectangle<float> (hudR.getX() + 8, hudR.getY() + 13, 244, 16).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f); }
        g.setColour (kitR.contains (hover) ? M : O); g.fillRect (kitR); text (g, "KIT CASUALE", kitR, arc (11), K, juce::Justification::centred);
        static const char* srcN[] = { "CYBER", "MISTO", "SOLO MIEI" };
        g.setColour (P); g.fillRect (srcR); g.setColour (C); g.drawRect (srcR, 1.0f);
        text (g, juce::String ("SORG: ") + srcN[juce::jlimit (0, 2, juce::roundToInt (p.value ("source")))], srcR, mon (9, 0.05f), C, juce::Justification::centred);
        auto& ix = *p.sampleIndex;
        g.setColour (ix.scanning() ? C : P); g.fillRect (scanR); g.setColour (C); g.drawRect (scanR, 1.0f);
        text (g, ix.scanning() ? "SCAN " + juce::String (ix.done.load()) + "/" + juce::String (ix.total.load()) : juce::String::fromUTF8 ("SCAN \xe2\x96\xbe ") + juce::String (ix.size()) + " suoni",
              scanR, mon (9), ix.scanning() ? K : C, juce::Justification::centred);
        g.setColour (P); g.fillRect (kitMenuR); g.setColour (O); g.drawRect (kitMenuR, 1.0f);
        { juce::Path tri; tri.addTriangle (kitMenuR.getCentreX() - 5, kitMenuR.getCentreY() - 3, kitMenuR.getCentreX() + 5, kitMenuR.getCentreY() - 3, kitMenuR.getCentreX(), kitMenuR.getCentreY() + 4); g.fillPath (tri); }
    }
    for (int k = 0; k < 2; ++k)
    {
        auto r = k == 0 ? midiR : intR; const bool on = p.value (k == 0 ? "midiOut" : "internal") > 0.5f; const juce::Colour cc = k == 0 ? G : C;
        g.setColour (on ? cc : P); g.fillRect (r); g.setColour (cc); g.drawRect (r, 1.0f);
        text (g, k == 0 ? "MIDI OUT > DRUM RACK" : "SUONI INTERNI", r.reduced (6, 0), mon (9, 0.08f), on ? K : cc);
    }

    // ---------------------------------------------------------------- scena: buco nero, colpi, onda acida
    {
        g.saveState(); g.reduceClipRegion (362, 64, 664, 356);
        const juce::Point<float> c0 (640, 236);
        const float impl = p.uiImpl.load(), expl = p.uiExpl.load();
        const float rr = 30 + impl * 46 + ed.kickPulse * 7;
        g.setGradientFill (juce::ColourGradient (M.withAlpha (0.75f), c0, V.withAlpha (0.0f), c0.translated (rr * 3.6f, 0), true));
        g.fillEllipse (juce::Rectangle<float> (rr * 7.2f, rr * 7.2f).withCentre (c0));
        // disco d'accrescimento che gira
        for (int k = 0; k < 3; ++k)
        {
            const float ex = rr * (1.8f + k * 0.65f), ey = ex * 0.22f;
            juce::Path el; el.addEllipse (c0.x - ex, c0.y - ey, ex * 2, ey * 2);
            juce::Path dashed; const float dl[] = { 10.0f + k * 4, 7.0f }; juce::PathStrokeType (1.4f).createDashedStroke (dashed, el, dl, 2, juce::AffineTransform());
            g.setColour ((k == 1 ? M : Y).withAlpha (0.55f - k * 0.12f));
            g.fillPath (dashed, juce::AffineTransform::rotation (ed.tick * 0.004f * (k % 2 ? -1 : 1) * 0.0f).followedBy (juce::AffineTransform::translation (std::sin (ed.tick * 0.05f + k) * 2.0f, 0)));
        }
        for (int k = 0; k < 4; ++k) { g.setColour (Y.withAlpha (0.12f + k * 0.08f)); g.drawEllipse (juce::Rectangle<float> ((rr + 6 - k * 2) * 2, (rr + 6 - k * 2) * 2).withCentre (c0), 3.0f - k * 0.5f); }
        g.setColour (K); g.fillEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c0));
        // risucchio: scie che cadono verso il centro
        if (impl > 0.01f)
        {
            juce::Random r (ed.tick / 2);
            for (int k = 0; k < 40; ++k)
            {
                const float a = r.nextFloat() * juce::MathConstants<float>::twoPi, d0 = 80 + r.nextFloat() * 330, d1 = d0 * (0.35f + 0.4f * (1 - impl));
                g.setColour ((k % 3 == 0 ? Y : (k % 3 == 1 ? M : C)).withAlpha (0.25f + 0.5f * impl));
                g.drawLine (c0.x + std::cos (a) * d0, c0.y + std::sin (a) * d0 * 0.6f, c0.x + std::cos (a) * d1, c0.y + std::sin (a) * d1 * 0.6f, 1.3f);
            }
        }
        // corsie: i colpi corrono verso di te
        for (auto& pt : ed.parts)
        {
            const float u = pt.u, y = 300 + 120 * std::pow (u, 1.6f), tt = (y - 300) / 120;
            const float x = laneTopX (pt.lane) + (laneBotX (pt.lane) - laneTopX (pt.lane)) * tt;
            const float len = (6 + 46 * tt) * (0.5f + pt.vel * 0.5f);
            glowLine (g, { x - len * 0.5f, y, x + len * 0.5f, y }, pt.c.withAlpha (juce::jlimit (0.0f, 1.0f, 1.2f - u * 0.4f)), 1.4f + 3.5f * tt);
        }
        if (p.uiSpeed.load() > 0)
        {   // velocita': scie lunghe nelle corsie
            juce::Random r (ed.tick);
            for (int k = 0; k < 14; ++k) { const int ln = r.nextInt (9); const float a = r.nextFloat(), b = juce::jmin (1.0f, a + 0.25f);
                const float y1 = 300 + 120 * a, y2 = 300 + 120 * b; const float x1 = laneTopX (ln) + (laneBotX (ln) - laneTopX (ln)) * a, x2 = laneTopX (ln) + (laneBotX (ln) - laneTopX (ln)) * b;
                g.setColour (C.withAlpha (0.5f)); g.drawLine (x1, y1, x2, y2, 1.2f + 2 * b); }
        }
        // esplosione: onda d'urto e lampo
        if (expl > 0.01f)
        {
            const float rad = rr + (1.0f - expl) * 520;
            for (int k = 0; k < 3; ++k) { g.setColour ((k == 0 ? Y : (k == 1 ? M : W)).withAlpha (expl * (0.8f - k * 0.2f))); g.drawEllipse (juce::Rectangle<float> ((rad - k * 18) * 2, (rad - k * 18) * 0.9f).withCentre (c0), 4.0f - k); }
            g.setColour (Y.withAlpha (expl * expl * 0.22f)); g.fillRect (362, 64, 664, 356);
            juce::Random r (17);
            for (int k = 0; k < 24; ++k) { const float a = r.nextFloat() * juce::MathConstants<float>::twoPi, d = rad * (0.6f + r.nextFloat() * 0.5f);
                g.setColour ((k % 2 ? Y : M).withAlpha (expl)); g.fillRect (c0.x + std::cos (a) * d, c0.y + std::sin (a) * d * 0.55f, 4.0f + r.nextFloat() * 6, 2.0f); }
        }
        // onda acida sul cartellone (in prospettiva sul palazzo)
        {
            const auto T = juce::AffineTransform (1, 0, 0, -0.2f, 1, 196);
            juce::Path w; const int wi = p.scopeW.load();
            for (int k = 0; k < 128; ++k)
            {
                const float s = p.scope[(wi - 128 + k + 256) & 255];
                const float x = 848 + 158.0f * k / 127.0f, y = 172 - juce::jlimit (-1.0f, 1.0f, s * 2.2f) * 40;
                if (k == 0) w.startNewSubPath (x, y); else w.lineTo (x, y);
            }
            w.applyTransform (T);
            g.setColour (G.withAlpha (0.25f)); g.strokePath (w, juce::PathStrokeType (6));
            g.setColour (G); g.strokePath (w, juce::PathStrokeType (2.0f));
            g.addTransform (T);
            text (g, "ACID 303", { 852, 128, 80, 12 }, mon (8), G);
            text (g, juce::String ("RES ") + fmtPct (p.value ("acRes")), { 940, 128, 64, 12 }, mon (8), G, juce::Justification::centredRight);
            text (g, juce::String (keyName (juce::roundToInt (p.value ("key")))) + " " + scaleName (juce::roundToInt (p.value ("scale"))), { 852, 204, 150, 12 }, mon (8), G);
        }
        g.restoreState();
        // glitch: fasce spostate su tutta la scena
        if (p.uiGlitch.load() > 0)
        {
            juce::Random r (ed.tick * 3);
            for (int k = 0; k < 9; ++k) { const float y = 70 + r.nextFloat() * 340, h = 2 + r.nextFloat() * 12;
                g.setColour ((k % 2 ? C : M).withAlpha (0.45f)); g.fillRect (362 + r.nextFloat() * 120, y, 200 + r.nextFloat() * 460, h); }
        }
        if (p.uiSpace.load() > 0) { g.setColour (K.withAlpha (0.55f)); g.fillRect (362, 64, 664, 356); text (g, "SPAZIO", { 362, 220, 664, 30 }, arc (24, 0.4f), W.withAlpha (0.7f), juce::Justification::centred); }
    }
    // ---------------------------------------------------------------- Jackpot reagisce: visiera sulla cassa, filtri sull'acido
    {
        const float kp = ed.kickPulse;
        if (kp > 0.02f) { g.setColour (C.withAlpha (kp * 0.45f)); g.fillEllipse (124, 172, 124, 44); g.setColour (W.withAlpha (kp * 0.5f)); g.fillRoundedRectangle (150, 188, 70, 6, 3); }
        const float ac = juce::jmin (1.0f, p.uiAcid.load() * 2.5f);
        if (ac > 0.02f) { g.setColour (M.withAlpha (ac * 0.55f)); g.fillEllipse (112, 240, 40, 44); g.setColour (C.withAlpha (ac * 0.55f)); g.fillEllipse (220, 240, 40, 44); }
    }

    // ---------------------------------------------------------------- eventi e macro
    for (int k = 0; k < 6; ++k)
    {
        auto r = padR (k); const bool on = p.live[padEv[k]].load() || (dPad == k && drag == DR_PAD);
        const juce::Colour body[] = { M, Y, C, W, P, Y };
        if (k == 5) hazard (g, r, Y, K); else { g.setColour (body[k]); g.fillRect (r); }
        if (k == 4) { g.setColour (W); g.drawRect (r, 1.2f); const float dl[] = { 4, 4 }; auto in = r.reduced (18, 18).withTrimmedBottom (4);
            g.drawDashedLine ({ in.getX(), in.getY(), in.getRight(), in.getY() }, dl, 2, 1.2f); g.drawDashedLine ({ in.getX(), in.getBottom(), in.getRight(), in.getBottom() }, dl, 2, 1.2f); }
        g.setColour (K);
        auto ic = r.withTrimmedBottom (18).reduced (14, 8);
        if (k == 0) { juce::Path a; a.addArrow ({ ic.getRight(), ic.getCentreY(), ic.getX() + 6, ic.getCentreY() }, 12, 30, 22); g.fillPath (a); }
        if (k == 1) { juce::Path s; s.addStar (ic.getCentre(), 8, 7, 22); g.fillPath (s); }
        if (k == 2) for (int q = 0; q < 3; ++q) { juce::Path t; const float x = ic.getX() + 8 + q * 22; t.addTriangle (x, ic.getY() + 2, x + 20, ic.getCentreY(), x, ic.getBottom() - 2); g.fillPath (t); }
        if (k == 3) { juce::Random r2 (3); for (int q = 0; q < 6; ++q) g.fillRect (ic.getX() + r2.nextFloat() * 50, ic.getY() + q * 6.0f, 10 + r2.nextFloat() * 26, 4.0f); }
        if (k == 5) { g.setColour (K); g.fillRect (r.getX() + 4, r.getBottom() - 20, r.getWidth() - 8, 17.0f); }
        text (g, padName[k], { r.getX() + 6, r.getBottom() - 19, r.getWidth() - 8, 16 }, arc (11.5f), k == 4 ? W : (k == 5 ? Y : K));
        if (on) { g.setColour (W.withAlpha (0.35f)); g.fillRect (r); g.setColour (W); g.drawRect (r.expanded (2), 2.0f); }
    }
    text (g, "TIENI / LASCIA", { 1150, 82, 112, 14 }, mon (8, 0.15f), D, juce::Justification::centredRight);

    // ---------------------------------------------------------------- forma
    {
        const bool on = p.value ("forma") > 0.5f;
        g.setColour (on ? Y : P); g.fillRect (formaOnR); g.setColour (Y); g.drawRect (formaOnR, 1.0f);
        text (g, on ? "ON" : "OFF", formaOnR, arc (11), on ? K : Y, juce::Justification::centred);
        // giro (808 e acid seguono gli accordi), half time, cronologia dei pattern
        {
            const int gi = juce::roundToInt (p.value ("giro")); const bool ht = p.value ("half") > 0.5f;
            g.setColour (gi > 0 ? C : P); g.fillRect (giroR); g.setColour (C); g.drawRect (giroR, 1.0f);
            { g.setFont (arc (10.0f)); g.setColour (gi > 0 ? K : C); g.drawFittedText (gi > 0 ? juce::String (giroName (gi)) : juce::String ("GIRO 808/ACID"), giroR.reduced (4, 0).toNearestInt(), juce::Justification::centred, 1, 0.6f); }
            g.setColour (ht ? Y : P); g.fillRect (halfR); g.setColour (Y); g.drawRect (halfR, 1.0f);
            text (g, "HALF", halfR, arc (10.5f), ht ? K : Y, juce::Justification::centred);
            for (auto* rr : { &prevR, &nextR }) { g.setColour (rr->contains (hover) ? M : P); g.fillRect (*rr); g.setColour (M); g.drawRect (*rr, 1.0f); }
            text (g, juce::String::fromUTF8 ("\xe2\x97\x80"), prevR, arc (9.0f), prevR.contains (hover) ? K : M, juce::Justification::centred);
            text (g, juce::String::fromUTF8 ("\xe2\x96\xb6"), nextR, arc (9.0f), nextR.contains (hover) ? K : M, juce::Justification::centred);
        }
        const int bar = p.uiBar.load(); const bool run = p.uiG.load() >= 0;
        for (int b = 0; b < kBars; ++b)
        {
            auto r = barR (b); const int ev = p.forma[b];
            g.setColour (P2); g.fillRect (r);
            const juce::Colour ec[] = { P2, W, C, M, Y, W, Y };
            if (ev == EV_IMPL) { juce::Path f; f.addQuadrilateral (r.getX(), r.getY() + 2, r.getRight(), r.getCentreY() - 3, r.getRight(), r.getCentreY() + 3, r.getX(), r.getBottom() - 2); g.setColour (M); g.fillPath (f); }
            else if (ev == EV_SPAZIO) { g.setColour (W); const float dl[] = { 3, 3 }; auto in = r.reduced (3); g.drawDashedLine ({ in.getX(), in.getY(), in.getRight(), in.getY() }, dl, 2, 1); g.drawDashedLine ({ in.getX(), in.getBottom(), in.getRight(), in.getBottom() }, dl, 2, 1); }
            else if (ev == EV_FILL) hazard (g, r.reduced (2), Y, K);
            else if (ev == EV_GLITCH) { juce::Random r2 (b); g.setColour (W); for (int q = 0; q < 7; ++q) g.fillRect (r.getX() + 4 + r2.nextFloat() * (r.getWidth() - 24), r.getY() + 4 + r2.nextFloat() * 18, 6 + r2.nextFloat() * 14, 4.0f); }
            else if (ev != EV_NONE) { g.setColour (ec[ev]); g.fillRect (r.reduced (2)); }
            if (ev != EV_NONE) text (g, evName (ev), r.reduced (6, 0), mon (8.5f, 0.05f), ev == EV_VEL || ev == EV_ESPL ? K : (ev == EV_IMPL ? K : W));
            else text (g, juce::String (b + 1), r.reduced (6, 0), mon (9), D.withAlpha (0.6f));
            if (run && b == bar && on) { g.setColour (W); g.drawRect (r.expanded (1), 2.0f); g.fillRect (r.getX() + r.getWidth() * (p.uiStep.load() / 16.0f), r.getY() - 2, 2.0f, r.getHeight() + 4); }
            if (hover.isFinite() && r.contains (hover)) { g.setColour (W.withAlpha (0.15f)); g.fillRect (r); }
        }
    }

    // ---------------------------------------------------------------- griglia
    {
        Pattern P0; { const juce::SpinLock::ScopedLockType l (p.patLock); P0 = p.pat[slot]; }
        const long long gst = p.uiG.load();
        for (int s = 0; s < 16; ++s) text (g, juce::String (s + 1), { Editor::cellX (s), Editor::GY - 12, Editor::CW, 10 }, mon (8), s % 4 == 0 ? Y : D.withAlpha (0.6f), juce::Justification::centred);
        bool anySolo = false; for (int t = 0; t < kTracks; ++t) if (p.tv (t, TP_SOLO) > 0.5f) anySolo = true;
        for (int t = 0; t < kTracks; ++t)
        {
            const float y = Editor::rowY (t); const auto c = track (t); const auto& T = P0.t[t];
            const bool dim = p.tv (t, TP_MUTE) > 0.5f || (anySolo && p.tv (t, TP_SOLO) < 0.5f);
            if (dropRow == t) { g.setColour (c.withAlpha (0.2f)); g.fillRect (8.0f, y - 1, 1260.0f, Editor::CH + 2); }
            g.setColour (c); g.fillRect (12.0f, y, 6.0f, Editor::CH);
            const bool open = ed.panelOpen && p.uiTrack == t;
            text (g, trackName (t), { 26, y, 110, 15 }, arc (12), open ? c : W);
            juce::String sub; sub << T.len << " passi";
            const float sh = p.tv (t, TP_SHIFT); if (std::abs (sh) > 0.2f) sub << "  " << fmtMs (sh);
            text (g, sub, { 26, y + 15, 120, 12 }, mon (8), D);
            // lucchetto
            {
                auto lr = juce::Rectangle<float> (146, y + 6, 14, 16); const bool lk = p.locks[t];
                g.setColour (lk ? Y : D.withAlpha (0.6f));
                juce::Path sh2; sh2.addCentredArc (lr.getCentreX(), lr.getY() + 6, 4.5f, 5, 0, -juce::MathConstants<float>::halfPi, lk ? juce::MathConstants<float>::halfPi : 0.6f, true);
                g.strokePath (sh2, juce::PathStrokeType (1.8f)); g.fillRect (lr.getX() + 1, lr.getY() + 7, 12.0f, 9.0f);
            }
            // spostamento in ms (manopolina)
            {
                const float cx = 180, cy = y + 14; g.setColour (P); g.fillEllipse (cx - 9, cy - 9, 18, 18); g.setColour (c.withAlpha (0.7f)); g.drawEllipse (cx - 9, cy - 9, 18, 18, 1.0f);
                const float a = sh / 30.0f * 2.3f; g.setColour (c); g.drawLine (cx, cy, cx + std::sin (a) * 7, cy - std::cos (a) * 7, 2.0f);
            }
            const int cur = gst >= 0 ? (int) (gst % T.len) : -1;
            for (int s = 0; s < 16; ++s)
            {
                const float x = Editor::cellX (s); juce::Rectangle<float> cr (x, y, Editor::CW, Editor::CH);
                if (s >= T.len) { g.setColour (K.withAlpha (0.6f)); g.fillRect (cr); g.setColour (P3); g.drawLine (x + 4, y + Editor::CH - 4, x + Editor::CW - 4, y + 4); continue; }
                g.setColour (s % 4 == 0 ? P3 : P2); g.fillRect (cr);
                const auto& st = T.s[s];
                if (st.on)
                {
                    const float v = st.vel / 127.0f; const float h = std::round (Editor::CH * (0.4f + 0.6f * v));
                    const float shx = juce::jlimit (-6.0f, 6.0f, sh / 4.0f);
                    auto fr = juce::Rectangle<float> (x + 3 + shx, y + Editor::CH - h, Editor::CW - 6, h);
                    g.setColour (c.withAlpha ((0.35f + 0.65f * v) * (dim ? 0.35f : 1.0f))); g.fillRect (fr);
                    if (st.acc) { g.setColour (W); g.fillRect (fr.withHeight (4)); }
                    if (st.rat > 1) { g.setColour (K); for (int k = 1; k < st.rat; ++k) g.fillRect (fr.getX() + fr.getWidth() * k / st.rat - 1, fr.getY(), 2.0f, fr.getHeight()); text (g, "x" + juce::String (st.rat), fr.withTrimmedRight (3).withHeight (11), mon (8), K, juce::Justification::centredRight); }
                    if (st.prob < 100) { g.setColour (W.withAlpha (0.5f)); for (float q = fr.getX() - fr.getHeight(); q < fr.getRight(); q += 6) g.drawLine (juce::jmax (q, fr.getX()), juce::jmin (fr.getBottom(), fr.getBottom() - (juce::jmax (q, fr.getX()) - q)), juce::jmin (fr.getRight(), q + fr.getHeight()), fr.getBottom() - (juce::jmin (fr.getRight(), q + fr.getHeight()) - q), 1.4f);
                                         text (g, juce::String (st.prob) + "%", fr.withHeight (11).withTrimmedLeft (3), mon (8), K); }
                    if (t == T_ACID || t == T_808)
                    {
                        const int key = juce::roundToInt (p.value ("key")), sc = juce::roundToInt (p.value ("scale"));
                        const int nn = key + degreeSemis (sc, st.note);
                        if (t == T_ACID || st.note != 0) text (g, juce::String (keyName (nn)) + (st.note >= (int) scaleSteps (sc).size() ? "+" : ""), fr.withTrimmedLeft (4).withTrimmedBottom (2), mon (9), K, juce::Justification::bottomLeft);
                        if (st.slide) { g.setColour (K); g.drawLine (fr.getRight() - 6, fr.getY() + 7, fr.getRight() + Editor::GAP + 4, fr.getY() - 1, 2.6f); }
                    }
                }
                if (s == cur) { g.setColour (W); g.drawRect (cr.expanded (1), 2.0f); }
            }
            // mute, solo, volume
            const float mx = Editor::cellX (15) + Editor::CW + 12;
            const bool mu = p.tv (t, TP_MUTE) > 0.5f, so = p.tv (t, TP_SOLO) > 0.5f;
            g.setColour (mu ? M : P); g.fillRect (mx, y + 2, 22.0f, 24.0f); g.setColour (M.withAlpha (0.6f)); g.drawRect (mx, y + 2, 22.0f, 24.0f, 1.0f);
            text (g, "M", { mx, y + 2, 22, 24 }, mon (10), mu ? K : M, juce::Justification::centred);
            g.setColour (so ? Y : P); g.fillRect (mx + 26, y + 2, 22.0f, 24.0f); g.setColour (Y.withAlpha (0.6f)); g.drawRect (mx + 26, y + 2, 22.0f, 24.0f, 1.0f);
            text (g, "S", { mx + 26, y + 2, 22, 24 }, mon (10), so ? K : Y, juce::Justification::centred);
            const float db = p.tv (t, TP_LEVEL), vv = juce::jlimit (0.0f, 1.0f, (db + 36) / 42.0f);
            g.setColour (P); g.fillRect (mx + 56, y + 10, 100.0f, 8.0f); g.setColour (c); g.fillRect (mx + 56, y + 10, 100 * vv, 8.0f); g.setColour (W); g.fillRect (mx + 56 + 100 * vv - 2, y + 6, 5.0f, 16.0f);
        }
    }
    // ---------------------------------------------------------------- riga di stato
    {
        juce::String s = ed.flash;
        if (s.isEmpty())
        {
            if (hover.isFinite())
            {
                if (hover.y >= Editor::GY && hover.x >= Editor::X0 && hover.x < Editor::cellX (15) + Editor::CW) s = "clic: accendi/spegni  //  trascina su/giu': velocita' (nota su ACID e 808)  //  tasto destro: raffiche, probabilita', accento, slide, nota";
                else if (hover.y >= Editor::GY && hover.x < 140) s = "clic sul nome: suono della traccia  //  clic su \"passi\": lunghezza  //  trascina un file audio sulla riga per caricarlo";
                else if (hudR.contains (hover) && ! ed.panelOpen) s = "KIT CASUALE pesca dalla SORGENTE: CYBER (fabbrica), MISTO o SOLO MIEI. SCAN: le stesse cartelle scansionate dal Sampler";
                else if (genreR.getUnion (moodR).getUnion (diceR).getUnion (mutaR).contains (hover)) s = "DADO: genere e mood nuovi a ogni lancio (il lucchetto a sinistra li tiene fermi). MUTA: piccole variazioni. Le tracce col lucchetto restano";
                else if (padR (0).getUnion (padR (5)).contains (hover)) s = "tieni premuto e lascia: IMPLODI risucchia e quando lasci esplode; VELOCITA' raddoppia hat e perc; GLITCH ripete la fetta; SPAZIO svuota; FILL chiude con la rullata";
                else if (barR (0).getUnion (barR (7)).contains (hover)) s = "la FORMA: clic su una battuta per metterci un evento (spazio, velocita', implosione, esplosione, glitch, fill)";
            }
        }
        if (s.isEmpty()) s = "OVERCLOCK // il pattern suona col play di Ableton (o col tasto play qui) // MIDI out: KICK C1, 808 C#1, SNARE D1, CLAP D#1, HAT E1, OPEN F1, PERC F#1, FX G1, ACID canale 2";
        text (g, s, { 14, 758, 1150, 16 }, mon (9), D);
    }
    // ---------------------------------------------------------------- pannello della traccia
    if (ed.panelOpen)
    {
        const int t = p.uiTrack; const auto c = track (t); auto r = panelR;
        g.setColour (K.withAlpha (0.92f)); g.fillRect (r); g.setColour (c); g.drawRect (r, 1.6f);
        hazard (g, r.withHeight (5), c, K);
        text (g, juce::String ("TRACCIA // ") + trackName (t), { r.getX() + 16, r.getY() + 14, 300, 26 }, arc (20), c);
        auto snd = p.getSnd (t);
        const juce::String nm = t == T_ACID ? juce::String ("SYNTH ACIDO 303 // ") + keyName (juce::roundToInt (p.value ("key"))) + " " + scaleName (juce::roundToInt (p.value ("scale"))) : (snd ? snd->name : juce::String ("vuoto")) + (p.fromFile[t] ? "  (sample)" : "  (cyber)");
        text (g, nm, { r.getX() + 16, r.getY() + 42, 400, 16 }, mon (10), W);
        // pulsanti: X, lucchetto, suono casuale, carica
        auto x = juce::Rectangle<float> (r.getRight() - 34, r.getY() + 12, 22, 22); g.setColour (W); g.drawLine (x.getX() + 4, x.getY() + 4, x.getRight() - 4, x.getBottom() - 4, 2.2f); g.drawLine (x.getRight() - 4, x.getY() + 4, x.getX() + 4, x.getBottom() - 4, 2.2f);
        if (t != T_ACID)
        {
            const juce::Rectangle<float> b1 (r.getX() + 16, r.getY() + 66, 150, 28), b2 (r.getX() + 174, r.getY() + 66, 150, 28), b3 (r.getX() + 332, r.getY() + 66, 120, 28);
            g.setColour (O); g.fillRect (b1); text (g, "SUONO CASUALE", b1, arc (11), K, juce::Justification::centred);
            g.setColour (P); g.fillRect (b2); g.setColour (C); g.drawRect (b2, 1.2f); text (g, "CARICA SAMPLE", b2, arc (11), C, juce::Justification::centred);
            g.setColour (p.locks[t] ? Y : P); g.fillRect (b3); g.setColour (Y); g.drawRect (b3, 1.2f); text (g, p.locks[t] ? "BLOCCATA" : "LUCCHETTO", b3, arc (11), p.locks[t] ? K : Y, juce::Justification::centred);
            const juce::Rectangle<float> b4 (r.getX() + 460, r.getY() + 66, 170, 28);
            g.setColour (P); g.fillRect (b4); g.setColour (G); g.drawRect (b4, 1.2f); text (g, juce::String::fromUTF8 ("I MIEI SUONI \xe2\x96\xbe"), b4, arc (11), G, juce::Justification::centred);
            // famiglie di suono
            text (g, "FAMIGLIA", { r.getX() + 16, r.getY() + 104, 100, 14 }, mon (8.5f, 0.2f), D);
            for (int vv = 0; vv < variantCount (t); ++vv)
            {
                auto vr = juce::Rectangle<float> (r.getX() + 16 + vv * 124, r.getY() + 120, 118, 26); const bool on = ! p.fromFile[t] && p.desc[t].variant == vv;
                g.setColour (on ? c : P); g.fillRect (vr); g.setColour (c.withAlpha (0.7f)); g.drawRect (vr, 1.0f);
                text (g, variantName (t, vv), vr, arc (10.5f), on ? K : c, juce::Justification::centred);
            }
        }
        else
        {
            text (g, "le note dell'acido restano sempre nella tonalita' e nella scala scelte: nella griglia trascina su/giu' per cambiare grado, tasto destro per slide e accento",
                  { r.getX() + 16, r.getY() + 66, r.getWidth() - 32, 30 }, mon (9), D);
        }
    }
}

void Root::mouseMove (const juce::MouseEvent& e) { hover = e.position; repaint(); }

void Root::mouseDown (const juce::MouseEvent& e)
{
    auto& p = ed.proc; const auto pt = e.position; ed.flash = {};
    // pannello della traccia (sopra la scena)
    if (ed.panelOpen && panelR.contains (pt))
    {
        const int t = p.uiTrack; auto r = panelR;
        if (juce::Rectangle<float> (r.getRight() - 34, r.getY() + 12, 22, 22).contains (pt)) { ed.closePanel(); return; }
        if (t != T_ACID)
        {
            if (juce::Rectangle<float> (r.getX() + 16, r.getY() + 66, 150, 28).contains (pt)) { p.randomSound (t); ed.flash = "SUONO NUOVO: " + p.getSnd (t)->name; ed.flashT = 80; p.liveTrigger (t, 0.9f); repaint(); return; }
            if (juce::Rectangle<float> (r.getX() + 174, r.getY() + 66, 150, 28).contains (pt))
            {
                ed.chooser = std::make_unique<juce::FileChooser> ("Sample per " + juce::String (trackName (t)), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
                ed.chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, t] (const juce::FileChooser& fc)
                    { auto f = fc.getResult(); if (f.existsAsFile() && ed.proc.loadSample (t, f)) { ed.proc.liveTrigger (t, 0.9f); ed.flash = "CARICATO: " + f.getFileName(); ed.flashT = 80; } repaint(); });
                return;
            }
            if (juce::Rectangle<float> (r.getX() + 332, r.getY() + 66, 120, 28).contains (pt)) { p.locks[t] = ! p.locks[t]; repaint(); return; }
            if (juce::Rectangle<float> (r.getX() + 460, r.getY() + 66, 170, 28).contains (pt)) { ed.menuFor (10 + t); return; }
            for (int vv = 0; vv < variantCount (t); ++vv)
                if (juce::Rectangle<float> (r.getX() + 16 + vv * 124, r.getY() + 120, 118, 26).contains (pt)) { p.setVariant (t, vv); p.liveTrigger (t, 0.9f); repaint(); return; }
        }
        return;
    }
    // testata
    for (int i = 0; i < kPatterns; ++i)
        if (slotR (i).contains (pt))
        {
            if (e.mods.isPopupMenu())
            {
                juce::PopupMenu m; m.addItem (1, "Copia qui il pattern " + juce::String::charToString ((juce::juce_wchar) ('A' + p.slot())));
                m.addItem (2, "Svuota il pattern " + juce::String::charToString ((juce::juce_wchar) ('A' + i)));
                m.showMenuAsync (juce::PopupMenu::Options(), [this, i] (int r) { auto& pp = ed.proc; if (r == 1) pp.copySlot (pp.slot(), i); if (r == 2) { const int old = pp.slot(); pp.setP ("slot", (float) i); for (int t = 0; t < kTracks; ++t) pp.clearTrack (t); pp.setP ("slot", (float) old); pp.makeFill(); } repaint(); });
            }
            else { p.setP ("slot", (float) i); p.makeFill(); }
            repaint(); return;
        }
    if (grooveR.contains (pt)) { ed.menuFor (0); return; }
    if (genreR.contains (pt)) { if (pt.x < genreR.getX() + 22) { p.genreLock = ! p.genreLock; repaint(); return; } ed.menuFor (1); return; }
    if (moodR.contains (pt)) { if (pt.x < moodR.getX() + 22) { p.moodLock = ! p.moodLock; repaint(); return; } ed.menuFor (3); return; }
    if (gAmtR.contains (pt)) { drag = DR_SHIFT; dRow = -2; dStart = pt.y; dVal = p.value ("grooveAmt"); return; }
    if (diceR.contains (pt))
    {
        p.undo.beginNewTransaction(); p.dice();
        const int gg = juce::roundToInt (p.value ("genre"));
        ed.flash = juce::String ("DADO: ") + genName (gg) + " // " + moodName (juce::roundToInt (p.value ("mood"))) + " // groove " + grooveName (genGroove (gg)) + " // bpm consigliati " + juce::String (genBpm (gg))
                 + "   (blocca GENERE o MOOD col lucchetto per tenerli fermi)"; ed.flashT = 160; repaint(); return;
    }
    if (mutaR.contains (pt)) { drag = DR_MUTA; dStart = pt.y; dVal = p.mutaAmt.load(); dMoved = false; return; }   // clic = muta, trascina su/giu' = quanto
    if (giroR.contains (pt)) { ed.menuFor (4); return; }
    if (halfR.contains (pt)) { p.setP ("half", p.value ("half") > 0.5f ? 0.0f : 1.0f); ed.flash = p.value ("half") > 0.5f ? "HALF TIME: cassa, rullante, 808 e il resto a meta' tempo, hat alla loro velocita'" : "HALF TIME spento"; ed.flashT = 90; repaint(); return; }
    if (prevR.contains (pt) || nextR.contains (pt)) { const bool ok = p.patStep (prevR.contains (pt) ? -1 : 1); ed.flash = ok ? "STORIA " + juce::String (p.patIdx + 1) + "/" + juce::String ((int) p.patHist.size()) : juce::String ("STORIA: niente di piu'"); ed.flashT = 60; repaint(); return; }
    if (! ed.panelOpen && kitR.contains (pt)) { p.randomKit(); ed.flash = "KIT CASUALE: " + p.kitName + " (le tracce col lucchetto restano)"; ed.flashT = 120; repaint(); return; }
    if (! ed.panelOpen && srcR.contains (pt)) { p.setP ("source", (float) ((juce::roundToInt (p.value ("source")) + 1) % 3)); static const char* h[] = { "solo suoni cyber di fabbrica", "suoni cyber e i tuoi (cartelle del Sampler e SCAN)", "solo i tuoi campioni" };
                                                ed.flash = juce::String ("SORGENTE: ") + h[juce::roundToInt (p.value ("source"))]; ed.flashT = 90; repaint(); return; }
    if (! ed.panelOpen && scanR.contains (pt)) { ed.menuFor (4); return; }
    if (! ed.panelOpen && kitMenuR.contains (pt)) { ed.menuFor (2); return; }
    if (playR.contains (pt)) { p.togglePlay(); repaint(); return; }
    if (midiR.contains (pt)) { p.setP ("midiOut", p.value ("midiOut") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (intR.contains (pt)) { p.setP ("internal", p.value ("internal") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    // eventi
    for (int k = 0; k < 6; ++k) if (padR (k).contains (pt)) { drag = DR_PAD; dPad = k; p.live[padEv[k]].store (true); repaint(); return; }
    // forma
    if (formaOnR.contains (pt)) { p.setP ("forma", p.value ("forma") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    for (int b = 0; b < kBars; ++b)
        if (barR (b).contains (pt))
        {
            juce::PopupMenu m; for (int ev = 0; ev < kEv; ++ev) m.addItem (ev + 1, ev == 0 ? juce::String ("niente") : juce::String (evName (ev)), true, p.forma[b] == ev);
            m.showMenuAsync (juce::PopupMenu::Options(), [this, b] (int r) { if (r > 0) ed.proc.forma[b] = r - 1; repaint(); });
            return;
        }
    // griglia
    const int t = rowAt (pt.y);
    if (t >= 0)
    {
        const float y = Editor::rowY (t);
        if (pt.x >= 26 && pt.x < 140 && pt.y < y + 15) { if (ed.panelOpen && p.uiTrack == t) ed.closePanel(); else ed.openPanel (t); return; }
        if (pt.x >= 26 && pt.x < 140 && pt.y >= y + 15)
        {
            juce::PopupMenu m; const int cur = p.getLen (p.slot(), t); for (int L = 1; L <= 16; ++L) m.addItem (L, juce::String (L) + " passi", true, L == cur);
            m.showMenuAsync (juce::PopupMenu::Options(), [this, t] (int r) { if (r > 0) ed.proc.setLen (ed.proc.slot(), t, r); repaint(); });
            return;
        }
        if (pt.x >= 142 && pt.x < 164) { p.locks[t] = ! p.locks[t]; repaint(); return; }
        if (pt.x >= 168 && pt.x < 194) { if (e.getNumberOfClicks() > 1) { p.setP (tpId (t, TP_SHIFT), 0); repaint(); return; } drag = DR_SHIFT; dRow = t; dStart = pt.y; dVal = p.tv (t, TP_SHIFT); return; }
        const float mx = Editor::cellX (15) + Editor::CW + 12;
        if (pt.x >= mx && pt.x < mx + 22) { p.setP (tpId (t, TP_MUTE), p.tv (t, TP_MUTE) > 0.5f ? 0.0f : 1.0f); repaint(); return; }
        if (pt.x >= mx + 26 && pt.x < mx + 48) { p.setP (tpId (t, TP_SOLO), p.tv (t, TP_SOLO) > 0.5f ? 0.0f : 1.0f); repaint(); return; }
        if (pt.x >= mx + 52 && pt.x < mx + 162) { drag = DR_VOL; dRow = t; mouseDrag (e); return; }
        for (int s = 0; s < kSteps; ++s)
            if (pt.x >= Editor::cellX (s) && pt.x < Editor::cellX (s) + Editor::CW)
            {
                const int sl = p.slot(); if (s >= p.getLen (sl, t)) return;
                Step st = p.getStep (sl, t, s);
                if (e.mods.isPopupMenu())
                {
                    juce::PopupMenu m, rat, prob, note;
                    for (int rr : { 1, 2, 3, 4, 6, 8 }) rat.addItem (100 + rr, "x" + juce::String (rr), true, st.rat == rr);
                    for (int pp : { 100, 75, 50, 25, 10 }) prob.addItem (200 + pp, juce::String (pp) + "%", true, st.prob == pp);
                    m.addSubMenu ("Raffica (ratchet)", rat); m.addSubMenu ("Probabilita'", prob);
                    m.addItem (1, "Accento", true, st.acc);
                    if (t == T_ACID || t == T_808)
                    {
                        m.addItem (2, "Slide", true, st.slide);
                        const int key = juce::roundToInt (p.value ("key")), sc = juce::roundToInt (p.value ("scale"));
                        for (int d = 0; d < 15; ++d) note.addItem (300 + d, juce::String (keyName (key + degreeSemis (sc, d))) + "  (grado " + juce::String (d % (int) scaleSteps (sc).size() + 1) + (d >= (int) scaleSteps (sc).size() ? ", ottava su)" : ")"), true, st.note == d);
                        m.addSubMenu ("Nota (nella scala)", note);
                    }
                    m.addSeparator(); m.addItem (3, st.on ? "Spegni" : "Accendi");
                    m.showMenuAsync (juce::PopupMenu::Options(), [this, t, s, sl] (int r)
                    {
                        auto& pp = ed.proc; Step z = pp.getStep (sl, t, s);
                        if (r >= 100 && r < 200) { z.rat = r - 100; z.on = true; } else if (r >= 200 && r < 300) { z.prob = r - 200; z.on = true; } else if (r >= 300) { z.note = r - 300; z.on = true; }
                        else if (r == 1) z.acc = ! z.acc; else if (r == 2) z.slide = ! z.slide; else if (r == 3) z.on = ! z.on; else return;
                        pp.setStep (sl, t, s, z); repaint();
                    });
                    return;
                }
                drag = DR_CELL; dRow = t; dStep = s; dWasOn = st.on; dMoved = false; dStart = pt.y; dVal = (float) (t == T_ACID || t == T_808 ? st.note : st.vel);
                if (! st.on) { st.on = true; p.setStep (sl, t, s, st); }
                repaint(); return;
            }
    }
}

void Root::mouseDrag (const juce::MouseEvent& e)
{
    auto& p = ed.proc;
    if (drag == DR_CELL)
    {
        const float dy = dStart - e.position.y; if (std::abs (dy) > 3) dMoved = true;
        if (! dMoved) return;
        const int sl = p.slot(); Step st = p.getStep (sl, dRow, dStep);
        if (dRow == T_ACID || dRow == T_808) st.note = juce::jlimit (0, 14, (int) std::round (dVal + dy / 8.0f));
        else st.vel = juce::jlimit (10, 127, (int) std::round (dVal + dy * 1.2f));
        p.setStep (sl, dRow, dStep, st);
        ed.flash = dRow == T_ACID || dRow == T_808 ? juce::String ("NOTA: ") + keyName (juce::roundToInt (p.value ("key")) + degreeSemis (juce::roundToInt (p.value ("scale")), st.note)) : "VELOCITA': " + juce::String (st.vel);
        ed.flashT = 30; repaint();
    }
    else if (drag == DR_VOL)
    {
        const float mx = Editor::cellX (15) + Editor::CW + 12 + 56; const float v = juce::jlimit (0.0f, 1.0f, (e.position.x - mx) / 100.0f);
        p.setP (tpId (dRow, TP_LEVEL), v <= 0.001f ? -60.0f : v * 42 - 36); ed.flash = juce::String (trackName (dRow)) + ": " + fmtDb (p.tv (dRow, TP_LEVEL)); ed.flashT = 30; repaint();
    }
    else if (drag == DR_MUTA)
    {
        const float dy = dStart - e.position.y; if (std::abs (dy) > 3) dMoved = true;
        if (dMoved) { p.mutaAmt = juce::jlimit (0.01f, 1.0f, dVal + dy * 0.006f); ed.flash = "MUTA: " + fmtPct (p.mutaAmt.load()) + " (poco = qualche colpo, tanto = rullate, raffiche e stacchi)"; ed.flashT = 40; repaint(); }
    }
    else if (drag == DR_SHIFT)
    {
        if (dRow == -2) { p.setP ("grooveAmt", juce::jlimit (0.0f, 1.0f, dVal + (dStart - e.position.y) * 0.006f)); ed.flash = "GROOVE: " + fmtPct (p.value ("grooveAmt")); }
        else { p.setP (tpId (dRow, TP_SHIFT), juce::jlimit (-30.0f, 30.0f, dVal + (dStart - e.position.y) * 0.25f)); ed.flash = juce::String (trackName (dRow)) + " spostato di " + fmtMs (p.tv (dRow, TP_SHIFT)) + " (avanti se meno, indietro se piu')"; }
        ed.flashT = 40; repaint();
    }
}

void Root::mouseUp (const juce::MouseEvent&)
{
    auto& p = ed.proc;
    if (drag == DR_CELL && ! dMoved && dWasOn) { const int sl = p.slot(); Step st = p.getStep (sl, dRow, dStep); st.on = false; p.setStep (sl, dRow, dStep, st); }
    if (drag == DR_PAD && dPad >= 0 && padEv[dPad] != EV_ESPL) p.live[padEv[dPad]].store (false);
    if (drag == DR_MUTA && ! dMoved) { p.mutate(); ed.flash = "MUTA " + fmtPct (p.mutaAmt.load()) + ": variazioni sulle tracce senza lucchetto (STORIA per tornare indietro)"; ed.flashT = 80; }
    drag = DR_NONE; dPad = -1; repaint();
}

void Root::filesDropped (const juce::StringArray& files, int, int y)
{
    const int t = rowAt ((float) y); dropRow = -1;
    if (t >= 0 && t != T_ACID && files.size() > 0 && ed.proc.loadSample (t, juce::File (files[0]))) { ed.flash = juce::String ("CARICATO SU ") + trackName (t) + ": " + juce::File (files[0]).getFileName(); ed.flashT = 100; ed.proc.liveTrigger (t, 0.9f); }
    else { ed.flash = "trascina il file su una riga della griglia (non su ACID)"; ed.flashT = 80; }
    repaint();
}

// ======================================================================================= editor
Editor::Editor (Processor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    addAndMakeVisible (root);
    root.bg = juce::ImageCache::getFromMemory (OcArt::bg_jpg, OcArt::bg_jpgSize);
    const char* ids[] = { "energy", "density", "chaos", "space" }; const char* ln[] = { "ENERGIA", "DENSITA'", "CAOS", "SPAZIO" }; const juce::Colour cc[] = { col::Y, col::M, col::C, col::W };
    const char* tips[] = { "Spinta e saturazione del master (sopra meta') o batteria piu' morbida (sotto)", "Sopra meta' aggiunge colpi fantasma su hat e perc, sotto toglie i colpi non accentati",
                           "Tempo che sbanda, raffiche casuali sugli hat, perc e fx che cambiano altezza", "Quanto riverbero (e quanto lungo) su tutte le tracce" };
    for (int i = 0; i < 4; ++i)
    {
        auto k = std::make_unique<Knob> (*this, ids[i], ln[i], cc[i], fmtPct); k->setTooltip (tips[i]);
        root.addAndMakeVisible (*k); k->setBounds (1036 + i * 57, 322, 56, 88); macro.push_back (std::move (k));
    }
    root.addAndMakeVisible (sizeChip);
    setResizable (true, true);
    scaler.setup();
    startTimerHz (30);
}
Editor::~Editor() { stopTimer(); }

void Editor::resized()
{
    const float s = scaler.update();
    root.setTransform (juce::AffineTransform::scale (s));
    root.setBounds (0, 0, W, H);
    sizeChip.setBounds (1196, 756, 76, 20);
}

void Editor::openPanel (int t)
{
    proc.uiTrack = t; panelOpen = true;
    for (auto& k : panelKnobs) root.removeChildComponent (k.get());
    panelKnobs.clear();
    auto add = [this, t] (const juce::String& id, const char* l, std::function<juce::String (float)> f, int steps, float x, float y, bool bip = false)
    {
        auto k = std::make_unique<Knob> (*this, id, l, t == T_ACID ? G : col::track (t), std::move (f), steps); k->bipolar = bip;
        root.addAndMakeVisible (*k); k->setBounds ((int) x, (int) y, 70, 96); panelKnobs.push_back (std::move (k));
    };
    const float x0 = panelR.getX() + 16, y1 = panelR.getY() + 158, y2 = panelR.getY() + 246;
    auto nameOf = [] (const char* (*f) (int)) { return [f] (float v) { return juce::String (f (juce::roundToInt (v))); }; };
    if (t == T_ACID)
    {
        add ("acWave", "ONDA", [] (float v) { return juce::String (v < 0.5f ? "SAW" : "SQUARE"); }, 2, x0, panelR.getY() + 100);
        add ("acCut", "CUTOFF", fmtPct, 0, x0 + 78, panelR.getY() + 100); add ("acRes", "RISON.", fmtPct, 0, x0 + 156, panelR.getY() + 100);
        add ("acEnv", "ENV", fmtPct, 0, x0 + 234, panelR.getY() + 100); add ("acDec", "DECAY", fmtPct, 0, x0 + 312, panelR.getY() + 100);
        add ("acAcc", "ACCENTO", fmtPct, 0, x0 + 390, panelR.getY() + 100); add ("acDrv", "DRIVE", fmtPct, 0, x0 + 468, panelR.getY() + 100);
        add ("key", "TONALITA'", nameOf (keyName), 12, x0, y2 - 6); add ("scale", "SCALA", nameOf (scaleName), kScales, x0 + 78, y2 - 6);
        add ("acOct", "OTTAVA", [] (float v) { return juce::String (juce::roundToInt (v) + 1); }, 3, x0 + 156, y2 - 6);
        add (tpId (t, TP_LEVEL), "VOLUME", fmtDb, 0, x0 + 234, y2 - 6); add (tpId (t, TP_PAN), "PAN", fmtPan, 0, x0 + 312, y2 - 6, true);
        add (tpId (t, TP_SEND), "SPAZIO", fmtPct, 0, x0 + 390, y2 - 6); add (tpId (t, TP_SHIFT), "SPOSTA", fmtMs, 0, x0 + 468, y2 - 6, true);
        add (tpId (t, TP_TUNE), "TUNE", fmtSt, 0, x0 + 546, y2 - 6, true);
    }
    else
    {
        const char* ln[] = { "VOLUME", "PAN", "TUNE", "DECAY", "FILTRO", "DRIVE", "SPAZIO", "SPOSTA" };
        const int ps[] = { TP_LEVEL, TP_PAN, TP_TUNE, TP_DECAY, TP_CUT, TP_DRIVE, TP_SEND, TP_SHIFT };
        std::function<juce::String (float)> fs[] = { fmtDb, fmtPan, fmtSt, [] (float v) { return v >= 0.999f ? juce::String ("TUTTO") : fmtPct (v); }, [] (float v) { return v >= 0.999f ? juce::String ("APERTO") : juce::String (juce::roundToInt (120.0 * std::pow (2.0, v * 7.4))) + " Hz"; }, fmtPct, fmtPct, fmtMs };
        for (int i = 0; i < 8; ++i) add (tpId (t, ps[i]), ln[i], fs[i], 0, x0 + i * 78, y1 + 6, ps[i] == TP_PAN || ps[i] == TP_TUNE || ps[i] == TP_SHIFT);
        (void) y2;
    }
    root.repaint();
}
void Editor::closePanel() { panelOpen = false; for (auto& k : panelKnobs) root.removeChildComponent (k.get()); panelKnobs.clear(); root.repaint(); }

void Editor::menuFor (int what)
{
    juce::PopupMenu m;
    if (what == 0) { for (int g = 0; g < kGrooves; ++g) m.addItem (g + 1, grooveName (g), true, juce::roundToInt (proc.value ("groove")) == g);
        m.showMenuAsync (juce::PopupMenu::Options(), [this] (int r) { if (r > 0) proc.setP ("groove", (float) (r - 1)); root.repaint(); }); }
    if (what == 1)
    {
        for (int g = 0; g < genreCount(); ++g) m.addItem (g + 1, juce::String (genName (g)) + "  (" + juce::String (genBpm (g)) + " bpm)", true, juce::roundToInt (proc.value ("genre")) == g);
        m.addSeparator(); m.addItem (100, "Genere libero (il dado lo cambia)", true, ! proc.genreLock);
        m.showMenuAsync (juce::PopupMenu::Options(), [this] (int r)
        {
            if (r == 100) proc.genreLock = false;
            else if (r > 0) { proc.setP ("genre", (float) (r - 1)); proc.genreLock = true; flash = juce::String ("GENERE bloccato su ") + genName (r - 1) + ": premi il DADO per i pattern"; flashT = 100; }
            root.repaint();
        });
    }
    if (what == 4)
    {
        m.addSectionHeader ("GIRO: 808 e ACID cambiano accordo a ogni battuta (gradi della scala scelta)");
        for (int i = 0; i < kGiri; ++i) m.addItem (i + 1, giroName (i), true, juce::roundToInt (proc.value ("giro")) == i);
        m.showMenuAsync (juce::PopupMenu::Options(), [this] (int r) { if (r > 0) proc.setP ("giro", (float) (r - 1)); root.repaint(); });
    }
    if (what == 3)
    {
        for (int g = 0; g < kMoods; ++g) m.addItem (g + 1, moodName (g), true, juce::roundToInt (proc.value ("mood")) == g);
        m.addSeparator(); m.addItem (100, "Mood libero (il dado lo cambia)", true, ! proc.moodLock);
        m.showMenuAsync (juce::PopupMenu::Options(), [this] (int r)
        {
            if (r == 100) proc.moodLock = false;
            else if (r > 0) { proc.setP ("mood", (float) (r - 1)); proc.moodLock = true; flash = juce::String ("MOOD bloccato su ") + moodName (r - 1); flashT = 80; }
            root.repaint();
        });
    }
    if (what == 4)
    {
        auto& idx = *proc.sampleIndex; const auto roots = idx.roots();
        auto pick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Scegli una cartella di campioni da scansionare", juce::File::getSpecialLocation (juce::File::userMusicDirectory));
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
                { const auto d = fc.getResult(); if (d.isDirectory()) { proc.sampleIndex->addRoot (d); flash = "SCAN avviato: " + d.getFileName(); flashT = 90; } root.repaint(); });
        };
        juce::PopupMenu rm; m.addSectionHeader ("SCAN DEI CAMPIONI (lo stesso indice del Sampler)");
        m.addItem (1, "Aggiungi una cartella da scansionare...");
        m.addItem (2, "Aggiorna (analizza solo i file nuovi)", ! roots.isEmpty() && ! idx.scanning());
        if (idx.scanning()) m.addItem (3, "Ferma la scansione");
        for (int i = 0; i < roots.size(); ++i) rm.addItem (100 + i, roots[i]);
        m.addSubMenu ("Togli una cartella dall'indice", rm, ! roots.isEmpty());
        m.addSeparator();
        static const char* cats[] = { "KICK", "808", "SNARE", "CLAP / SNAP", "HAT", "OPEN HAT", "PERC", "TOM", "FX" };
        for (auto* c : cats) m.addItem (-1, juce::String (c) + ": " + juce::String (idx.count (c)), false);
        m.showMenuAsync (juce::PopupMenu::Options(), [this, pick, roots] (int r)
        {
            auto& ix = *proc.sampleIndex;
            if (r == 1) pick(); else if (r == 2) ix.startScan(); else if (r == 3) ix.cancel();
            else if (r >= 100 && r - 100 < roots.size()) ix.removeRoot (roots[r - 100]);
            root.repaint();
        });
    }
    if (what >= 10 && what < 10 + kTracks)
    {
        const int t = what - 10; auto pool = proc.userPool (t);
        if (pool.empty()) { flash = "nessun tuo suono per questa traccia: usa SCAN (in alto sopra la scena) o le cartelle del Sampler"; flashT = 140; root.repaint(); return; }
        std::sort (pool.begin(), pool.end(), [] (const juce::File& a, const juce::File& b) { return a.getFullPathName().compareNatural (b.getFullPathName()) < 0; });
        std::map<juce::String, juce::PopupMenu> byDir; int id = 1;
        auto files = std::make_shared<std::vector<juce::File>>();
        for (auto& f : pool) { if (id > 1500) break; byDir[f.getParentDirectory().getFileName()].addItem (id++, f.getFileNameWithoutExtension()); files->push_back (f); }
        m.addItem (5000, "A caso tra i miei");
        m.addSeparator();
        for (auto& kv : byDir) m.addSubMenu (kv.first, kv.second);
        m.showMenuAsync (juce::PopupMenu::Options(), [this, t, files] (int r)
        {
            if (r == 5000 && ! files->empty()) r = 1 + juce::Random().nextInt ((int) files->size());
            if (r >= 1 && r <= (int) files->size() && proc.loadSample (t, (*files)[(size_t) r - 1])) { proc.liveTrigger (t, 0.9f); flash = "CARICATO: " + (*files)[(size_t) r - 1].getFileName(); flashT = 80; }
            root.repaint();
        });
    }
    if (what == 2)
    {
        m.addItem (1, "Kit casuale (solo suoni cyber)"); m.addItem (2, "Salva il kit..."); m.addSeparator();
        auto kits = Processor::userFolder().findChildFiles (juce::File::findFiles, false, "*.ockit"); kits.sort();
        juce::PopupMenu load; for (int i = 0; i < kits.size(); ++i) load.addItem (100 + i, kits[i].getFileNameWithoutExtension());
        if (kits.isEmpty()) load.addItem (99, "(nessun kit salvato)", false);
        m.addSubMenu ("Carica un kit", load);
        m.showMenuAsync (juce::PopupMenu::Options(), [this, kits] (int r)
        {
            if (r == 1) proc.randomKit();
            if (r == 2)
            {
                chooser = std::make_unique<juce::FileChooser> ("Salva il kit", Processor::userFolder().getChildFile (proc.kitName + ".ockit"), "*.ockit");
                chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
                    { auto f = fc.getResult(); if (f != juce::File()) { proc.kitName = f.getFileNameWithoutExtension(); proc.saveKit (f.withFileExtension ("ockit")); flash = "KIT SALVATO"; flashT = 60; } root.repaint(); });
            }
            if (r >= 100 && r - 100 < kits.size()) { proc.loadKit (kits[r - 100]); flash = "KIT: " + proc.kitName; flashT = 60; }
            root.repaint();
        });
    }
}

void Editor::timerCallback()
{
    ++tick; if (flashT > 0 && --flashT == 0) flash = {};
    // colpi nuovi -> particelle
    int n = proc.hitFifo.getNumReady();
    if (n > 0)
    {
        auto rd = proc.hitFifo.read (n);
        auto take = [this] (int i) { const auto& h = proc.hits[i];
            if (h.track < 0) { shock = 0; return; }
            parts.push_back ({ h.track, 0.0f, h.vel, col::track (h.track) });
            if (h.track == T_KICK) kickPulse = juce::jmax (kickPulse, h.vel); };
        for (int i = 0; i < rd.blockSize1; ++i) take (rd.startIndex1 + i);
        for (int i = 0; i < rd.blockSize2; ++i) take (rd.startIndex2 + i);
    }
    const float spd = proc.uiSpeed.load() > 0 ? 0.075f : 0.045f;
    for (auto& pt : parts) pt.u += spd;
    parts.erase (std::remove_if (parts.begin(), parts.end(), [] (const Part& q) { return q.u > 1.05f; }), parts.end());
    if (parts.size() > 120) parts.erase (parts.begin(), parts.begin() + (long) (parts.size() - 120));
    kickPulse *= 0.82f;
    root.repaint();
    for (auto& k : macro) if (std::abs (k->prm->getValue() - k->last) > 1e-4f) k->repaint();
    for (auto& k : panelKnobs) if (std::abs (k->prm->getValue() - k->last) > 1e-4f) k->repaint();
}
}
