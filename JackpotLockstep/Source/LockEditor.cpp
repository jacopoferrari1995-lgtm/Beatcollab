#include "LockEditor.h"

namespace lk
{
namespace K = neo::K; static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static void box (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) { g.setColour (c); if (skin::cb()) g.fillRect (r); else g.fillRoundedRectangle (r, 7); }
static juce::Colour well() { return skin::cb() ? juce::Colour (0xff111111) : K::ink.getPerceivedBrightness() < 0.5f ? juce::Colour (0xff1c1a24) : K::disp1.darker (0.35f); }
static juce::Colour leadCol() { return skin::cb() ? skin::card0() : K::ink.getPerceivedBrightness() < 0.5f ? K::cyan.brighter (0.6f) : K::cyan; }
static juce::Colour wellAcc() { return K::ink.getPerceivedBrightness() < 0.5f && ! skin::cb() ? K::accent.brighter (0.5f) : K::accent; }
static juce::Colour pageInk() { return skin::cb() ? skin::INK : K::ink; }
static juce::Colour pageAcc() { return skin::cb() ? juce::Colour (0xffa3140a) : K::accent; }
static juce::Colour onWell() { return juce::Colour (0xfff2efe8); }
static void words (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { g.setFont (f); g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.72f); }
static float wid (const juce::Font& f, const juce::String& t) { return juce::GlyphArrangement::getStringWidth (f, t); }

// ================================================================= le voci
void Board::range (double& x, double& y) const { x = 0; y = 10; auto V = ed.v; if (! V || V->me->n == 0) return; const auto& H = *V->me; if (H.ph.empty()) { x = H.secOf (0); y = H.secOf (H.n); return; } x = H.secOf (H.ph.front().a) - 0.6; y = H.secOf (H.ph.back().b) + 0.6; }
void Board::fit() { double x, y; range (x, y); a = x; b = juce::jmax (x + 2, juce::jmin (y, x + 14)); fitted = true; repaint(); }
void Board::clampView() { double x, y; range (x, y); x -= 2; y += 2; double w = juce::jlimit (0.6, juce::jmax (1.0, y - x), b - a); if (a < x) a = x; b = a + w; if (b > y) { b = y; a = b - w; } }
void Board::zoom (double at, double k) { const double w = juce::jlimit (0.6, 600.0, (b - a) * k), f = (at - a) / (b - a); a = at - f * w; b = a + w; clampView(); repaint(); }
void Board::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (std::abs (w.deltaX) > std::abs (w.deltaY)) { const double d = -w.deltaX * (b - a) * 0.6; a += d; b += d; clampView(); repaint(); } else zoom (T (e.position.x), std::pow (0.25, w.deltaY)); }
void Board::mouseMagnify (const juce::MouseEvent& e, float s) { zoom (T (e.position.x), 1.0 / juce::jmax (0.2f, s)); }
int Board::phraseAt (juce::Point<float> p) const { auto V = ed.v; if (! V || V->role == LEAD || p.y < getHeight() * 0.5f || p.y > getHeight() - 26) return -1; const auto& H = *V->me; for (int i = 0; i < (int) H.ph.size(); ++i) { const float x0 = X (V->map.out (H.secOf (H.ph[(size_t) i].a))), x1 = X (V->map.out (H.secOf (H.ph[(size_t) i].b))); if (p.x >= x0 - 3 && p.x <= x1 + 3) return i; } return -1; }
void Board::mouseMove (const juce::MouseEvent& e) { const int h = phraseAt (e.position); if (h != hov) { hov = h; setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
void Board::mouseDown (const juce::MouseEvent& e) { a0 = a; b0 = b; moved = false; bar = e.position.y > getHeight() - 22; if (bar) mouseDrag (e); }
void Board::mouseDrag (const juce::MouseEvent& e) { if (bar) { double x, y; range (x, y); const double c = x + (y - x) * juce::jlimit (0.0f, 1.0f, e.position.x / getWidth()), w = b - a; a = c - w / 2; b = a + w; } else { if (std::abs (e.getDistanceFromDragStartX()) < 4 && ! moved) return; moved = true; const double d = -e.getDistanceFromDragStartX() * (b0 - a0) / getWidth(); a = a0 + d; b = b0 + d; } clampView(); repaint(); }
void Board::mouseUp (const juce::MouseEvent& e) { if (! moved && ! bar) { const int i = phraseAt (e.position); if (i >= 0) ed.proc.toggleSkip (i); } moved = bar = false; }
void Board::lane (juce::Graphics& g, const Heard& Hd, float y0, float h, bool up, juce::Colour c, const TimeMap* M, bool cuts)
{   // un'onda appoggiata alla linea di cucitura; quello che viene tagliato resta come ombra
    const int w = getWidth(); juce::Path on, off, br; const float top = std::pow (10.0f, Hd.top / 20.0f) * 1.5f;
    for (int x = 0; x < w; x += 2)
    {
        const double t0 = M ? M->src (T ((float) x)) : T ((float) x), t1 = M ? M->src (T ((float) x + 2)) : T ((float) x + 2); int f0 = Hd.frameOf ((juce::int64) (t0 * Hd.sr)), f1 = juce::jmax (f0 + 1, Hd.frameOf ((juce::int64) (t1 * Hd.sr))); if (f1 <= 0 || f0 >= Hd.n) continue; f0 = juce::jmax (0, f0); f1 = juce::jmin (Hd.n, f1);
        float l = -100; int kd = 0; for (int f = f0; f < f1; ++f) { l = juce::jmax (l, Hd.lvl[(size_t) f]); kd |= Hd.kind[(size_t) f]; } const float v = juce::jlimit (0.0f, 1.0f, std::pow (std::pow (10.0f, l / 20.0f) / top, 0.6f)) * h; if (v < 0.6f) continue; juce::Rectangle<float> r ((float) x, up ? y0 - v : y0, 1.6f, v); (kd & (K_VOICE) ? on : (kd & K_BREATH) ? br : off).addRectangle (r);
    }
    g.setColour (c.withMultipliedAlpha (cuts ? 0.22f : 0.7f)); g.fillPath (off); g.setColour (K::amber.withAlpha (0.75f)); g.fillPath (br); g.setColour (c); g.fillPath (on);
}
void Board::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), area = h - 26; box (g, getLocalBounds().toFloat(), well()); auto V = ed.v; const auto ink = onWell(); auto& p = ed.proc; const int st = p.status();
    { juce::Path c; c.addRoundedRectangle (getLocalBounds().toFloat(), skin::cb() ? 0.0f : 7.0f); g.reduceClipRegion (c); }
    if (! V || V->me->n == 0)
    {
        words (g, st == 0 ? U ("Fai partire la canzone una volta.") : U ("Sto ascoltando"), { 0, h * 0.5f - 46, w, 44 }, jlook::ui (28, 1), ink, juce::Justification::centred);
        words (g, st == 0 ? U ("Questa voce la imparo mentre passa, e poi la rimetto a posto da solo.") : U ("quando ti fermi la metto a posto"), { 0, h * 0.5f + 2, w, 26 }, jlook::ui (16, 1), ink.withAlpha (0.6f), juce::Justification::centred); return;
    }
    const auto& M = *V->me; const bool lead = V->role == LEAD || V->lead == nullptr; const bool cut = p.value ("gap") > 0.05f; const auto cA = leadCol(), cB = wellAcc();
    {   // tempo, in secondi
        const double sp = b - a, stp = sp > 90 ? 20 : sp > 40 ? 10 : sp > 16 ? 5 : sp > 7 ? 2 : 1; for (double t = std::ceil (a / stp) * stp; t < b; t += stp) { g.setColour (ink.withAlpha (0.07f)); g.fillRect (X (t), 0.0f, 1.0f, area); const int s = (int) std::round (t); words (g, juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2), { X (t) + 5, 3, 60, 16 }, jlook::mono (10.5f), ink.withAlpha (0.4f)); }
    }
    if (lead) { const float y = area * 0.52f; lane (g, M, y, area * 0.42f, true, cA, nullptr, cut); lane (g, M, y, area * 0.34f, false, cA.withMultipliedAlpha (0.45f), nullptr, cut); }
    else
    {
        const float y1 = area * 0.43f, y2 = area * 0.60f; const auto& L = *V->lead; const bool bef = p.value ("before") > 0.5f; const TimeMap none; const TimeMap* mp = bef ? &none : &V->map; lane (g, L, y1, area * 0.38f, true, cA, nullptr, cut); lane (g, M, y2, area * 0.36f, false, cB, mp, cut);
        for (int i = 0; i < (int) M.ph.size(); ++i)
        {   // le frasi che la principale non dice, o che hai lasciato stare
            const auto& q = M.ph[(size_t) i]; const float x0 = X (mp->out (M.secOf (q.a))), x1 = X (mp->out (M.secOf (q.b))); if (x1 < 0 || x0 > w) continue; if (hov == i) { g.setColour (cB.withAlpha (0.12f)); g.fillRect (x0, y2, x1 - x0, area - y2); }
            if (! q.matched || hov == i) { const auto t = q.matched ? U ("clic: lasciala stare") : hov == i ? U ("clic: cambia") : U ("libera"); const auto f = jlook::ui (13, 1); const juce::Rectangle<float> r (juce::jlimit (4.0f, juce::jmax (4.0f, w - 140), x0), area - 24, wid (f, t) + 14, 20); box (g, r, juce::Colours::black.withAlpha (0.55f)); words (g, t, r.reduced (7, 0), f, ink); }
            if (! q.matched) { g.setColour (ink.withAlpha (0.35f)); for (float x = juce::jmax (0.0f, x0); x < juce::jmin (w, x1); x += 9) g.fillRect (x, y2 - 1.5f, 5.0f, 1.5f); }
        }
        // i fili
        const double px = w / (b - a); for (auto& k : V->m.k) { if (! k.ok) continue; const float xa = X (k.target), xb = X (mp->out (k.t)); if (juce::jmax (xa, xb) < 0 || juce::jmin (xa, xb) > w) continue; const float ms = std::abs (xa - xb) / (float) px * 1000; const auto c = ms < 12 ? ink.withAlpha (0.5f) : ms < 35 ? K::amber.withAlpha (0.85f) : K::red.withAlpha (0.95f); juce::Path q; q.startNewSubPath (xa, y1 + 2); q.cubicTo (xa, y1 + (y2 - y1) * 0.45f, xb, y1 + (y2 - y1) * 0.55f, xb, y2 - 2); g.setColour (c); g.strokePath (q, juce::PathStrokeType (ms < 12 ? 1.0f : 1.6f)); if (b - a < 24) { g.fillEllipse (xa - 2, y1, 4, 4); g.fillEllipse (xb - 2, y2 - 4, 4, 4); } }
        const auto f = jlook::ui (13, 2); auto tag = [&] (const juce::String& t, float y, juce::Colour c) { const juce::Rectangle<float> r (10, y, wid (f, t) + 16, 20); box (g, r, well().withAlpha (0.9f)); words (g, t, r.reduced (8, 0), f, c.brighter (0.2f)); }; tag ("principale", y1 - area * 0.38f + 2, cA); tag (bef ? U ("questa, com'era") : U ("questa"), area - 26, cB);
    }
    if (p.playing.load()) { const float x = X (p.playPos.load() / p.rate()); g.setColour (ink.withAlpha (0.8f)); g.fillRect (x, 0.0f, 1.2f, area); }
    {   // tutta la canzone in piccolo
        double x0, x1; range (x0, x1); const juce::Rectangle<float> r (0, h - 22, w, 22); g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (r); auto xx = [&] (double t) { return (float) ((t - x0) / (x1 - x0)) * w; };
        for (auto& q : M.ph) { g.setColour ((lead ? cA : q.matched ? cB : ink.withAlpha (0.35f)).withMultipliedAlpha (0.8f)); g.fillRect (xx (M.secOf (q.a)), r.getY() + 8, juce::jmax (1.5f, xx (M.secOf (q.b)) - xx (M.secOf (q.a))), 6.0f); } g.setColour (ink.withAlpha (0.16f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (xx (a), r.getY(), xx (b), r.getBottom()));
    }
}
// ================================================================= strisce
juce::RangedAudioParameter* Strip::par() const { return ed.proc.apvts.getParameter (id); }
void Strip::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); box (g, r, well()); const float v = par()->getValue(), x = r.getWidth() * v; { juce::Graphics::ScopedSaveState s (g); juce::Path c; c.addRoundedRectangle (r, skin::cb() ? 0.0f : 7.0f); g.reduceClipRegion (c); g.setColour (wellAcc().withAlpha (isMouseOverOrDragging() ? 0.42f : 0.32f)); g.fillRect (r.withWidth (x)); g.setColour (wellAcc()); g.fillRect (juce::jlimit (0.0f, r.getWidth() - 3, x - 1.5f), 0.0f, 3.0f, r.getHeight()); }
    const auto t = words (par()->convertFrom0to1 (v)); const auto f = jlook::ui (size, 2); lk::words (g, name, r.reduced (14, 0), f, onWell()); lk::words (g, t, r.reduced (14, 0), jlook::ui (size, 1), onWell().withAlpha (0.8f), juce::Justification::centredRight);
}
void Strip::set (float x) { par()->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, x / juce::jmax (1, getWidth()))); repaint(); }
void Strip::mouseDown (const juce::MouseEvent& e) { ed.proc.undo.beginNewTransaction(); par()->beginChangeGesture(); set (e.position.x); }
void Strip::mouseDrag (const juce::MouseEvent& e) { set (e.position.x); }
void Strip::mouseUp (const juce::MouseEvent&) { par()->endChangeGesture(); repaint(); }
void Strip::mouseDoubleClick (const juce::MouseEvent&) { par()->setValueNotifyingHost (par()->getDefaultValue()); repaint(); }
// ================================================================= pagina
Editor::Editor (Processor& p) : AudioProcessorEditor (&p), proc (p)
{
    skin::init ("lockstep", { 0xff9ec9ff, 0xffffb8a0, 0xffd9e58a, 0xffc7b4ff }, 0xff4f8dff); while (skin::cur() == 8) skin::cycle(); jkit::C::sync(); setLookAndFeel (&lnf); addAndMakeVisible (board); addAndMakeVisible (sizeChip); v = proc.view();
    auto add = [this] (const char* id, const char* n, std::function<juce::String (float)> w, float fs) { strips.push_back (std::make_unique<Strip> (*this, id, U (n), std::move (w), fs)); addAndMakeVisible (*strips.back()); };
    auto pc = [] (float x) { return juce::String (juce::roundToInt (x * 100)) + " %"; };
    add ("align", "Quanto sta attaccata", [pc] (float x) { return x < 0.01f ? U ("com'è stata cantata") : x > 0.995f ? U ("incollata") : pc (x); }, 18);
    add ("gap", "Silenzi", [pc] (float x) { return x < 0.01f ? U ("restano") : x > 0.97f ? "muti" : pc (x); }, 15); add ("breath", "Respiri", [pc] (float x) { return x < 0.01f ? U ("restano") : x > 0.97f ? "via" : U ("giù ") + pc (x); }, 15);
    add ("level", "Volume", [pc] (float x) { return x < 0.01f ? U ("il suo") : U ("segue, ") + pc (x); }, 15); add ("sib", "S insieme", [] (float x) { return x < 0.01f ? U ("restano") : juce::String (juce::roundToInt (-14 * x)) + " dB"; }, 15); add ("max", "Al massimo", [] (float x) { return juce::String (juce::roundToInt (x)) + " ms"; }, 15);
    layoutRole(); scaler.setup(); startTimerHz (30);
}
void Editor::layoutRole()
{
    role = proc.vi ("role"); const bool L = role == LEAD; for (auto& s : strips) s->setVisible (! L || juce::String (s->id) == "gap" || juce::String (s->id) == "breath"); auto at = [this] (const char* id, int x, int y, int w, int h) { for (auto& s : strips) if (juce::String (s->id) == id) s->setBounds (x, y, w, h); };
    if (L) { at ("gap", 24, 566, 558, 58); at ("breath", 598, 566, 558, 58); } else { at ("align", 24, 514, 1132, 58); const int w = 217; int x = 24; for (auto* id : { "gap", "breath", "level", "sib", "max" }) { at (id, x, 586, w, 42); x += w + 12; } }
    board.setBounds (24, 130, W - 48, L ? 420 : 368); jlook::scaleChildren (*this, scaler.s); repaint();
}
void Editor::resized() { scaler.update(); sizeChip.setBounds (1066, 50, 90, 16); layoutRole(); }
juce::String Editor::info() const
{
    if (proc.wrongRate) return U ("Il progetto ha cambiato frequenza: fai ripartire la canzone."); const int s = proc.status(); if (s == 0) return {}; if (s == 1 && proc.playing) return U ("Sento qualcosa di nuovo: lo sistemo appena ti fermi."); if (s == 1) return U ("Un attimo, la sto mettendo a posto.");
    if (! v || v->me->n == 0) return {}; const int n = (int) v->me->ph.size();
    if (role == LEAD) { juce::String t; t << n << (n == 1 ? " frase" : " frasi") << U (", ") << v->me->breaths << (v->me->breaths == 1 ? " respiro. " : " respiri. "); int f = 0; float a = 0, b = 0; for (auto& m : proc.mates()) if (m.role == FOLLOW && m.ready) { ++f; a = juce::jmax (a, m.before); b = juce::jmax (b, m.after); } if (f == 0) t << U ("Metti Lockstep anche sulle doppie, stesso gruppo."); else t << (f == 1 ? U ("La segue una voce") : U ("La seguono ") + juce::String (f) + " voci") << U (": la più lontana era fuori di ") << juce::roundToInt (a) << U (" ms, adesso di ") << juce::roundToInt (b) << "."; return t; }
    if (! v->lead) return U ("In questo gruppo non c'è ancora una voce principale: mettila su Lockstep e fai ripartire la canzone."); if (v->m.matched == 0) return U ("Qui la principale dice altro: non sposto niente."); juce::String t; t << U ("Era fuori di ") << juce::roundToInt (v->before) << U (" ms, adesso di ") << juce::roundToInt (v->after) << ". " << v->m.matched << " frasi su " << v->m.phrases << U (" seguono la principale."); return t;
}
void Editor::paint (juce::Graphics& g)
{
    skin::apply(); jkit::C::sync(); g.addTransform (juce::AffineTransform::scale (scaler.s)); bg.draw (g, { 0, 0, W, H }, juce::String (skin::cur()), [] (juce::Graphics& q) { if (skin::cb()) { q.fillAll (skin::card0()); return; } jlook::backdrop (q, { 0, 0, (float) W, (float) H }, K::accent, K::cyan); });
    const auto f = jlook::ui (27, 1), fb = jlook::ui (27, 2); float x = 24; auto w = [&] (const juce::String& t) { const float ww = wid (f, t); words (g, t, { x, 20, ww + 8, 44 }, f, pageInk().withAlpha (0.68f)); x += ww + 9; };
    auto pick = [&] (const juce::String& t, int id) { const float tw = wid (fb, t); const juce::Rectangle<float> r (x, 20, tw + 22, 44); const auto c = hot == id ? pageAcc().brighter (0.25f) : pageAcc(); words (g, t, r.withWidth (tw + 6), fb, c); juce::Path q; q.addTriangle (x + tw + 8, 38, x + tw + 20, 38, x + tw + 14, 46); g.fillPath (q); g.setColour (c.withAlpha (0.5f)); g.fillRect (x, 60.0f, tw + 21, 2.0f); x += tw + 32; return r; };
    w (U ("Questa voce")); roleR = pick (role == LEAD ? U ("è la principale") : U ("segue la principale"), 0); w ("nel gruppo"); groupR = pick (juce::String (proc.vi ("group") + 1), 1);
    { const auto a = jlook::logo (12); words (g, "LOCKSTEP", { 900, 22, 150, 24 }, a, pageInk().withAlpha (0.55f), juce::Justification::centredRight); }
    skin::chipDraw (g, themeR); words (g, info(), { 24, 82, 860, 34 }, jlook::ui (17, 1), pageInk());
    auto btn = [&] (juce::Rectangle<float> r, const juce::String& t, bool on, int id) { box (g, r, on ? pageAcc() : pageInk().withAlpha (hot == id ? 0.2f : 0.1f)); words (g, t, r, jlook::ui (15, 2), on ? (pageAcc().getPerceivedBrightness() > 0.55f ? juce::Colour (0xff121212) : juce::Colours::white) : pageInk(), juce::Justification::centred); };
    beforeR = { 1016, 82, 140, 34 }; forgetR = { 906, 82, 100, 34 }; if (proc.status() > 0) { btn (beforeR, U ("Com'era"), proc.value ("before") > 0.5f, 2); btn (forgetR, U ("Riparti"), false, 3); } else beforeR = forgetR = {};
}
void Editor::mouseMove (const juce::MouseEvent& e) { const auto q = e.position / scaler.s; const int h = roleR.contains (q) ? 0 : groupR.contains (q) ? 1 : beforeR.contains (q) ? 2 : forgetR.contains (q) ? 3 : -1; setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (h != hot) { hot = h; repaint(); } }
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto q = e.position / scaler.s; if (themeR.contains (q)) { do skin::cycle(); while (skin::cur() == 8); jkit::C::sync(); layoutRole(); for (auto* c : getChildren()) c->repaint(); return; } juce::Component::SafePointer<Editor> sp (this); auto at = [this] (juce::Rectangle<float> r) { return localAreaToGlobal ((r * scaler.s).toNearestInt()); };
    if (roleR.contains (q)) { juce::PopupMenu m; m.setLookAndFeel (&lnf); m.addItem (1, U ("Segue la principale  (doppie, cori, ad-lib)"), true, role == FOLLOW); m.addItem (2, U ("È la principale"), true, role == LEAD); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (at (roleR)), [sp] (int r) { if (sp && r > 0) { sp->proc.undo.beginNewTransaction(); sp->proc.setRole (r - 1); sp->layoutRole(); } }); }
    else if (groupR.contains (q)) { juce::PopupMenu m; m.setLookAndFeel (&lnf); for (int i = 0; i < 8; ++i) m.addItem (i + 1, "Gruppo " + juce::String (i + 1), true, proc.vi ("group") == i); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (at (groupR)), [sp] (int r) { if (sp && r > 0) { sp->proc.setP ("group", (float) (r - 1)); sp->repaint(); } }); }
    else if (beforeR.contains (q)) { proc.setP ("before", proc.value ("before") > 0.5f ? 0.0f : 1.0f); board.repaint(); repaint(); } else if (forgetR.contains (q)) { proc.forget(); board.fitted = false; repaint(); }
}
void Editor::timerCallback()
{
    ++tick; if (proc.gen.load() != seen) { seen = proc.gen.load(); v = proc.view(); if (! board.fitted && v && v->me->n > 0) board.fit(); board.clampView(); board.repaint(); repaint(); } if (proc.vi ("role") != role) layoutRole();
    if (proc.playing.load()) { const double t = proc.playPos.load() / proc.rate(); if (v && (t < board.a || t > board.b - (board.b - board.a) * 0.08) && ! board.isMouseButtonDown()) { const double w = board.b - board.a; board.a = t - w * 0.08; board.b = board.a + w; } board.repaint(); } else if (tick % 10 == 0) board.repaint();
    if (tick % 10 == 0) { repaint (scaler.map ({ 0, 76, W, 46 })); for (auto& s : strips) s->repaint(); }
}
}
