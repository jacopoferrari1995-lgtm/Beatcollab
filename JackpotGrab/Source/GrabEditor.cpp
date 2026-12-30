#include "GrabEditor.h"

namespace jgrab
{
namespace K = neo::K; static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static void box (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float rad = 7) { g.setColour (c); if (skin::cb()) g.fillRect (r); else g.fillRoundedRectangle (r, rad); }
static juce::Colour well() { return skin::cb() ? juce::Colour (0xff111111) : K::ink.getPerceivedBrightness() < 0.5f ? juce::Colour (0xff1c1a24) : K::disp1.darker (0.35f).interpolatedWith (juce::Colours::white, 0.055f); }
static juce::Colour pageInk() { return skin::cb() ? skin::INK : K::ink; }
static juce::Colour pageAcc() { return skin::cb() ? juce::Colour (0xffa3140a) : K::accent; }
static juce::Colour onWell() { return juce::Colour (0xfff2efe8); }
static const juce::Colour kRed (0xffff6257);
static void words (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { g.setFont (f); g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.72f); }
static float wid (const juce::Font& f, const juce::String& t) { return juce::GlyphArrangement::getStringWidth (f, t); }
static const char* modeName (int m) { return m == REVERSE ? "Reverse" : m == STUTTER ? "Stutter" : "Delay"; }
static juce::String pctT (float v) { return juce::String (juce::roundToInt (v * 100)) + " %"; }
static juce::String hzT (float v) { return v < 1000 ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000, 1) + " kHz"; }
static juce::String rateText (int i) { juce::String s (rateName (i)); return s.endsWith (".") ? s.dropLastCharacters (1) + " puntato" : s.endsWithIgnoreCase ("T") ? s.dropLastCharacters (1) + " in terzina" : s; }
static juce::String lenText (int i) { return i <= 2 ? juce::String (lenName (i)) + " battuta" : juce::String (lenName (i)) + " battute"; }

static juce::Range<float> peaks (const Buf& b, const std::vector<float>& lo, const std::vector<float>& hi, double a, double z)
{
    const int n = b.getNumSamples(); if (z <= 0 || a >= n) return {}; const int i0 = juce::jmax (0, (int) a), i1 = juce::jlimit (i0 + 1, n, (int) std::ceil (z)); constexpr int Q = Source::Q;
    if (i1 - i0 > Q * 3) { float l = 0, h = 0; for (int k = i0 / Q; k <= (i1 - 1) / Q && k < (int) lo.size(); ++k) { l = juce::jmin (l, lo[(size_t) k]); h = juce::jmax (h, hi[(size_t) k]); } return { l, h }; }
    auto r = b.findMinMax (0, i0, i1 - i0); if (b.getNumChannels() > 1) r = r.getUnionWith (b.findMinMax (1, i0, i1 - i0)); return r;
}
static float amp (float v) { return (v < 0 ? -1.0f : 1.0f) * std::pow (juce::jmin (1.0f, std::abs (v)), 0.72f); }   // un po' ingrandita in basso: si vedono anche consonanti e fiati

// ================================================================= onda
float WaveView::X (double t) const { return (float) ((t - ed.proc.viewA) / juce::jmax (0.001, ed.proc.viewB - ed.proc.viewA) * getWidth()); }
double WaveView::T (float x) const { return ed.proc.viewA + x / (double) getWidth() * (ed.proc.viewB - ed.proc.viewA); }
void WaveView::range (double& lo, double& hi) const { lo = 0; hi = ed.src != nullptr ? ed.src->secs() : 1; for (auto& d : ed.dr) { lo = juce::jmin (lo, d.from - 0.1); hi = juce::jmax (hi, d.to + 0.1); } }
void WaveView::clampView()
{
    auto& p = ed.proc; if (ed.src == nullptr) return; double lo, hi; range (lo, hi); const double w = juce::jlimit (0.03, hi - lo, p.viewB - p.viewA), a = juce::jlimit (lo, juce::jmax (lo, hi - w), p.viewA); p.viewA = a; p.viewB = a + w;
}
void WaveView::zoom (double c, double k) { auto& p = ed.proc; p.viewA = c - (c - p.viewA) * k; p.viewB = c + (p.viewB - c) * k; clampView(); repaint(); }
void WaveView::pan (double dt) { auto& p = ed.proc; p.viewA += dt; p.viewB += dt; clampView(); repaint(); }
juce::Rectangle<float> WaveView::block (int i) const { const auto& d = ed.dr[(size_t) i]; const float x0 = X (d.from), x1 = X (d.to); return { x0, waveBot() + 14 + d.lane * (kLane + 3), juce::jmax (30.0f, x1 - x0), kLane }; }
int WaveView::blockAt (juce::Point<float> q) const { for (int i = (int) ed.dr.size(); --i >= 0;) if (block (i).contains (q)) return i; return -1; }
int WaveView::wordAt (double t) const { if (ed.src != nullptr) for (int i = 0; i < (int) ed.src->syl.size(); ++i) { const auto& y = ed.src->syl[(size_t) i]; if (t >= y.a - 0.01 && t <= y.b + 0.01) return i; } return -1; }
void WaveView::paint (juce::Graphics& g)
{
    auto& p = ed.proc; const auto b = getLocalBounds().toFloat(); const float w = b.getWidth(), h = b.getHeight(), bot = waveBot(), mid = (kTop + bot) / 2, half = (bot - kTop) / 2 - 2; const auto ink = onWell();
    { juce::Path c; c.addRoundedRectangle (b, skin::cb() ? 0.0f : 7.0f); g.reduceClipRegion (c); }
    if (p.recState() > 0)
    {
        g.fillAll (well()); const bool wait = p.recState() == 1;
        if (! wait) { const int n = (int) ed.live.size(), vis = (int) (w / 4); for (int i = juce::jmax (0, n - vis); i < n; ++i) { const float x = (float) (i - juce::jmax (0, n - vis)) * 4, a = juce::jmax (0.004f, amp (ed.live[(size_t) i])) * h * 0.4f; g.setColour (kRed); g.fillRect (x + 1, h / 2 - a, 2.6f, a * 2); } words (g, U ("Registro, ") + juce::String (p.recSecs(), 1) + " s", { 16, 10, 300, 26 }, jlook::ui (18, 2), kRed); return; }
        words (g, U ("Pronto. Fai partire la canzone."), { 0, h * 0.5f - 44, w, 44 }, jlook::ui (28, 1), ink, juce::Justification::centred); words (g, U ("registro la voce che passa di qui e mi fermo quando ti fermi, fino a un minuto"), { 0, h * 0.5f + 4, w, 26 }, jlook::ui (16, 1), ink.withAlpha (0.6f), juce::Justification::centred); return;
    }
    if (ed.src == nullptr)
    {
        g.fillAll (well()); words (g, ed.over ? U ("Lascia qui") : U ("Premi Registra e fai partire la canzone."), { 0, h * 0.5f - 44, w, 44 }, jlook::ui (28, 1), ink, juce::Justification::centred); if (! ed.over) words (g, U ("poi clicchi le parole che vuoi e su ognuna metti un effetto diverso"), { 0, h * 0.5f + 4, w, 26 }, jlook::ui (16, 1), ink.withAlpha (0.6f), juce::Justification::centred); return;
    }
    const auto& s = *ed.src; const double va0 = p.viewA, vb0 = p.viewB; const int cur = p.current(); juce::String key; key << juce::String (va0, 5) << "/" << juce::String (vb0, 5) << "/" << ed.seen << "/" << skin::cur() << "/" << cur << (ed.curveOn ? "c" : "") << juce::String (p.selA.load(), 5) << "/" << juce::String (p.selB.load(), 5) << Processor::writeCurve (p.curve (p.vi ("mode")));
    layer.draw (g, getLocalBounds(), key, [&] (juce::Graphics& q)
    {
        q.fillAll (well());
        if (s.timed)
        {   // battute e quarti
            const double bs = 60.0 / s.bpm, px = bs / (vb0 - va0) * w; const double st = px > 180 ? 0.25 : px > 14 ? 1.0 : s.num;
            for (double k = std::ceil ((s.ppq + va0 / bs) / st - 1e-9) * st; ; k += st)
            {
                const double t = (k - s.ppq) * bs; if (t > vb0) break; const bool bar = std::abs (k / s.num - std::round (k / s.num)) < 1e-6, beat = std::abs (k - std::round (k)) < 1e-6; const float x = X (t); q.setColour (ink.withAlpha (bar ? 0.2f : beat ? 0.08f : 0.035f)); q.fillRect (x, bar ? 0.0f : kTop, 1.0f, h - kBar - (bar ? 0.0f : kTop));
                if (bar && k > -1e-6 && px * s.num > 40) words (q, "battuta " + juce::String ((int) std::round (k / s.num) + 1), { x + 6, 3, 90, 16 }, jlook::ui (12.5f, 1), ink.withAlpha (0.55f));
            }
        }
        else { const double span = vb0 - va0, st = span > 12 ? 2 : span > 5 ? 1 : span > 2 ? 0.5 : span > 0.6 ? 0.1 : 0.02; for (double t = std::ceil (va0 / st) * st; t < vb0; t += st) { const float x = X (t); q.setColour (ink.withAlpha (0.06f)); q.fillRect (x, kTop, 1.0f, h - kBar - kTop); if (t >= -1e-9) words (q, juce::String (std::abs (t), st < 0.1 ? 2 : 1) + " s", { x + 6, 3, 60, 16 }, jlook::ui (12.5f, 1), ink.withAlpha (0.45f)); } }
        q.setColour (juce::Colours::black.withAlpha (0.22f)); q.fillRect (0.0f, bot + 10, w, h - bot - 10);
        auto draw = [&] (const Buf& bf, const std::vector<float>& lo, const std::vector<float>& hi, double sr0, double tOff, float x0, float x1)
        {
            juce::Path path; const double sp = (vb0 - va0) * sr0 / w; x0 = juce::jmax (0.0f, x0); x1 = juce::jmin (w, x1); if (x1 - x0 < 0.5f) return path; std::vector<juce::Point<float>> up, dn;
            for (float x = x0; x <= x1; x += 0.5f) { const double a = (va0 + x / w * (vb0 - va0) - tOff) * sr0; const auto r = peaks (bf, lo, hi, a, a + juce::jmax (1.0, sp * 0.5)); up.push_back ({ x, mid - amp (r.getEnd() * ed.zoomY) * half - 0.6f }); dn.push_back ({ x, mid - amp (r.getStart() * ed.zoomY) * half + 0.6f }); }
            if (up.size() < 2) return path; path.startNewSubPath (up[0]); for (auto& v : up) path.lineTo (v); for (size_t i = dn.size(); i-- > 0;) path.lineTo (dn[i]); path.closeSubPath(); return path;
        };
        q.setColour (ink.withAlpha (0.1f)); q.fillRect (0.0f, mid, w, 1.0f);
        q.setColour (ink.withAlpha (0.42f)); q.fillPath (draw (s.b, s.lo, s.hi, s.sr, 0, X (0), X (s.secs())));
        // effetti: il suono dietro, la parola colorata davanti
        for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < (int) ed.dr.size(); ++i)
        {
            const auto& d = ed.dr[(size_t) i]; const bool me = i == cur; if (d.p.clip == nullptr || (pass == 1) != me) continue; const auto c = ed.modeCol (d.p.mode); const float off = d.p.on ? 1.0f : 0.35f;
            const auto fx = draw (d.p.clip->b, d.lo, d.hi, d.p.clip->sr, d.from, X (d.from), X (d.to)); q.setColour (c.withAlpha ((me ? 0.42f : 0.2f) * off)); q.fillPath (fx); if (me) { q.setColour (c.withAlpha (0.8f)); q.strokePath (fx, juce::PathStrokeType (0.8f)); }
            const double A = me ? p.selA.load() : d.p.a, Z = me ? p.selB.load() : d.p.b; q.setColour (c.withAlpha (me ? 0.16f : 0.08f)); q.fillRect (juce::Rectangle<float>::leftTopRightBottom (X (A), kTop, X (Z), bot)); q.setColour (c.withAlpha ((me ? 1.0f : 0.75f) * off)); q.fillPath (draw (s.b, s.lo, s.hi, s.sr, 0, X (A), X (Z)));
        }
        for (auto& y : s.syl) { const float x0 = X (y.a), x1 = X (y.b); if (x1 < 0 || x0 > w) continue; q.setColour (ink.withAlpha (0.35f)); q.fillRect (x0 + 1, bot + 3, juce::jmax (2.0f, x1 - x0 - 2), 3.0f); }
        if (juce::isPositiveAndBelow (cur, (int) ed.dr.size()))
        {   // bordi del pezzo scelto
            const auto c = ed.acc(); for (int k = 0; k < 2; ++k) { const float x = X (k ? p.selB.load() : p.selA.load()); q.setColour (c); q.fillRect (x - 1, kTop, 2.0f, bot - kTop); q.fillRect (k ? x - 7 : x + 1, mid - 16, 6.0f, 32.0f); q.setColour (well()); q.fillRect (k ? x - 4.5f : x + 3.5f, mid - 9, 1.2f, 18.0f); }
        }
        for (int i = 0; i < (int) ed.dr.size(); ++i)
        {   // le clip
            const auto& d = ed.dr[(size_t) i]; const auto r = block (i); if (r.getRight() < 0 || r.getX() > w) continue; const auto c = ed.modeCol (d.p.mode); const bool me = i == cur; box (q, r, me ? c : c.withAlpha (d.p.on ? 0.34f : 0.12f), 4); const auto tc = me ? juce::Colour (0xff14121a) : ink.withAlpha (d.p.on ? 1.0f : 0.5f);
            const auto tr = r.withLeft (juce::jmax (4.0f, r.getX() + 8)).withRight (r.getRight() - (me ? 22 : 4)); juce::String t = modeName (d.p.mode); if (! d.p.on) t << ", spento"; if (tr.getWidth() > 26) words (q, t, tr, jlook::ui (14, 2), tc); if (me) words (q, U ("\xc3\x97"), cross (r), jlook::ui (18, 2), tc, juce::Justification::centred);
        }
        const auto cv = p.curve (p.vi ("mode")); const auto ar = fxArea();
        if ((ed.curveOn || ! cv.empty()) && ar.getWidth() > 8)
        {
            const Curve c = cv.empty() ? Curve { { 0.0f, 1.0f }, { 1.0f, 1.0f } } : cv; juce::Path l, f; for (size_t i = 0; i < c.size(); ++i) { const auto o = ptPos (c[i]); i ? l.lineTo (o) : l.startNewSubPath (o); } f = l; f.lineTo (ar.getRight(), ar.getY()); f.lineTo (ar.getX(), ar.getY()); f.closeSubPath();
            if (ed.curveOn) { q.setColour (juce::Colours::black.withAlpha (0.4f)); q.fillPath (f); } q.setColour (ink.withAlpha (ed.curveOn ? 1.0f : 0.5f)); q.strokePath (l, juce::PathStrokeType (ed.curveOn ? 2.0f : 1.2f));
            if (ed.curveOn) for (size_t i = 0; i < c.size(); ++i) { const auto o = ptPos (c[i]); q.setColour (ink); q.fillEllipse (o.x - 5.5f, o.y - 5.5f, 11, 11); q.setColour (well()); q.fillEllipse (o.x - 3, o.y - 3, 6, 6); }
        }
        // tutta la registrazione in piccolo
        double x0, x1; range (x0, x1); const juce::Rectangle<float> r (0, h - kBar, w, kBar); q.setColour (juce::Colours::black.withAlpha (0.35f)); q.fillRect (r); auto xx = [&] (double t) { return (float) ((t - x0) / (x1 - x0)) * w; };
        for (auto& y : s.syl) { q.setColour (ink.withAlpha (0.4f)); q.fillRect (xx (y.a), r.getY() + 8, juce::jmax (1.5f, xx (y.b) - xx (y.a)), 4.0f); } for (auto& d : ed.dr) { q.setColour (ed.modeCol (d.p.mode).withAlpha (d.p.on ? 0.9f : 0.3f)); q.fillRect (xx (d.from), r.getY() + 6, juce::jmax (2.0f, xx (d.to) - xx (d.from)), 8.0f); }
        q.setColour (ink.withAlpha (0.16f)); q.fillRect (juce::Rectangle<float>::leftTopRightBottom (xx (va0), r.getY(), xx (vb0), r.getBottom()));
    });
    const auto c = ed.acc();
    if (what == NEW && moved) { g.setColour (c.withAlpha (0.3f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (X (juce::jmin (t0, t1)), kTop, X (juce::jmax (t0, t1)), bot)); }
    else if (what == NONE && hovW >= 0 && hovW < (int) s.syl.size())
    {   // cosa succede se clicchi qui
        const auto& y = s.syl[(size_t) hovW]; const float xa = X (y.a), xb = X (y.b); int has = -1; for (int i = 0; i < (int) ed.dr.size(); ++i) if (y.a < ed.dr[(size_t) i].p.b - 0.01 && y.b > ed.dr[(size_t) i].p.a + 0.01) has = i;
        const auto hc = has >= 0 ? ed.modeCol (ed.dr[(size_t) has].p.mode) : c; if (has != p.current() || has < 0) { g.setColour (hc.withAlpha (0.16f)); g.fillRect (xa, kTop, xb - xa, bot - kTop); const juce::String t = has >= 0 ? juce::String ("scegli ") + modeName (ed.dr[(size_t) has].p.mode) : juce::String ("+ ") + modeName (p.vi ("mode")); const auto f = jlook::ui (14, 2); const float tw = wid (f, t) + 16; const juce::Rectangle<float> r (juce::jlimit (2.0f, w - tw - 2, (xa + xb - tw) / 2), kTop + 4, tw, 22); box (g, r, hc, 4); words (g, t, r, f, juce::Colour (0xff14121a), juce::Justification::centred); }
    }
    if (hovB >= 0 && hovB < (int) ed.dr.size() && hovB != p.current()) { g.setColour (ink.withAlpha (0.7f)); g.drawRoundedRectangle (block (hovB).reduced (0.5f), skin::cb() ? 0.0f : 4.0f, 1.2f); }
    const double t = p.playing.load() > 0 ? p.playPos.load() : p.songPos.load(); if (t > va0 && t < vb0) { g.setColour (ink.withAlpha (0.9f)); g.fillRect (X (t) - 0.7f, 0.0f, 1.4f, h - kBar); }
    if (ed.over) { g.setColour (well().withAlpha (0.8f)); g.fillAll(); words (g, U ("Lascia qui: sostituisce la registrazione"), b, jlook::ui (26, 1), ink, juce::Justification::centred); }
}
juce::Rectangle<float> WaveView::fxArea() const
{
    const int c = ed.proc.current(); if (! juce::isPositiveAndBelow (c, (int) ed.dr.size())) return {}; const auto& d = ed.dr[(size_t) c]; if (d.p.clip == nullptr || d.p.clip->b.getNumSamples() == 0) return {}; const float x0 = X (d.from), x1 = X (d.from + d.p.clip->body / d.p.clip->sr); return juce::Rectangle<float>::leftTopRightBottom (x0, kTop + 8, x1, waveBot() - 8);
}
juce::Point<float> WaveView::ptPos (std::pair<float, float> c) const { const auto a = fxArea(); return { a.getX() + c.first * a.getWidth(), a.getBottom() - c.second * a.getHeight() }; }
int WaveView::pointAt (juce::Point<float> q) const { auto c = ed.proc.curve (ed.proc.vi ("mode")); if (c.empty()) c = { { 0.0f, 1.0f }, { 1.0f, 1.0f } }; int b = -1; float m = 13; for (size_t i = 0; i < c.size(); ++i) { const float d = ptPos (c[i]).getDistanceFrom (q); if (d < m) { m = d; b = (int) i; } } return b; }
void WaveView::mouseExit (const juce::MouseEvent&) { hovW = hovB = -1; repaint(); }
void WaveView::mouseMove (const juce::MouseEvent& e)
{
    if (ed.src == nullptr || ed.proc.recState() > 0) { setMouseCursor (juce::MouseCursor::NormalCursor); return; } const auto q = e.position; int hw = -1, hb = blockAt (q); auto cu = juce::MouseCursor::NormalCursor; auto& p = ed.proc;
    if (hb >= 0) cu = juce::MouseCursor::PointingHandCursor; else if (q.y > getHeight() - kBar || q.y < kTop) cu = juce::MouseCursor::DraggingHandCursor; else if (ed.curveOn && fxArea().expanded (12).contains (q)) cu = pointAt (q) >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::CrosshairCursor;
    else if (q.y < waveBot() + 10) { const bool edge = p.hasSel() && juce::jmin (std::abs (q.x - X (p.selA)), std::abs (q.x - X (p.selB))) < 8; if (edge) cu = juce::MouseCursor::LeftRightResizeCursor; else { hw = wordAt (T (q.x)); cu = hw >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::IBeamCursor; } }
    setMouseCursor (cu); if (hw != hovW || hb != hovB) { hovW = hw; hovB = hb; repaint(); }
}
void WaveView::menu (int i)
{
    juce::PopupMenu m; m.setLookAndFeel (&ed.lnf); const bool on = ed.dr[(size_t) i].p.on; m.addItem (1, on ? U ("Spegni") : U ("Accendi")); m.addItem (2, U ("Un altro effetto sulla stessa parola")); m.addItem (3, U ("Togli"));
    juce::Component::SafePointer<WaveView> sp (this); m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [sp, i, on] (int r) { if (sp == nullptr || r == 0) return; auto& p = sp->ed.proc; if (r == 1) p.setOn (i, ! on); if (r == 2) { const auto v = p.pieces(); if (i < (int) v.size() && p.addPiece (v[(size_t) i].a, v[(size_t) i].b, false) >= 0) p.setP ("mode", (float) ((v[(size_t) i].mode + 1) % 3)); } if (r == 3) p.removePiece (i); sp->ed.repaintAll(); });
}
void WaveView::mouseDown (const juce::MouseEvent& e)
{
    what = NONE; moved = false; pt = blk = -1; if (ed.src == nullptr || ed.proc.recState() > 0) return; auto& p = ed.proc; const auto q = e.position; va = p.viewA; vb = p.viewB; t0 = t1 = T (q.x);
    if (const int b = blockAt (q); b >= 0) { if (e.mods.isPopupMenu()) { menu (b); return; } if (b == p.current() && cross (block (b)).contains (q)) { p.removePiece (b); hovB = -1; ed.repaintAll(); return; } p.choosePiece (b); what = BLOCK; blk = b; ed.repaintAll(); return; }
    if (q.y > getHeight() - kBar) { what = BAR; mouseDrag (e); return; } if (q.y < kTop || e.mods.isMiddleButtonDown()) { what = PAN; return; }
    if (ed.curveOn && fxArea().expanded (12).contains (q))
    {   // curva: prendo il punto vicino, o ne metto uno nuovo dove clicco
        const int m = p.vi ("mode"); auto c = p.curve (m); if (c.empty()) c = { { 0.0f, 1.0f }, { 1.0f, 1.0f } }; int k = pointAt (q);
        if (k < 0) { const auto a = fxArea(); const float x = juce::jlimit (0.002f, 0.998f, (q.x - a.getX()) / a.getWidth()), y = juce::jlimit (0.0f, 1.0f, (a.getBottom() - q.y) / a.getHeight()); k = 0; while (k < (int) c.size() && c[(size_t) k].first < x) ++k; c.insert (c.begin() + k, { x, y }); p.setCurve (m, c); }
        cv0 = c; pt = k; what = CURVE; repaint(); return;
    }
    if (q.y > waveBot() + 12) { what = PAN; return; } const float a = std::abs (q.x - X (p.selA)), z = std::abs (q.x - X (p.selB)); what = p.hasSel() && juce::jmin (a, z) < 8 ? (a < z ? EDGE_A : EDGE_B) : NEW;
}
void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    auto& p = ed.proc; if (what == NONE) return;
    if (what == BAR) { double x, y; range (x, y); const double c = x + (y - x) * juce::jlimit (0.0f, 1.0f, e.position.x / getWidth()), w = vb - va; p.viewA = c - w / 2; p.viewB = c + w / 2; clampView(); repaint(); return; }
    if (what == CURVE)
    {
        auto c = cv0; const auto a = fxArea(); if (pt < 0 || pt >= (int) c.size() || a.getWidth() < 4) return; auto& q = c[(size_t) pt]; const bool end = pt == 0 || pt == (int) c.size() - 1; moved = true;
        q.second = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight()); if (! end) q.first = juce::jlimit (c[(size_t) pt - 1].first + 0.001f, c[(size_t) pt + 1].first - 0.001f, (e.position.x - a.getX()) / a.getWidth()); p.setCurve (p.vi ("mode"), c); repaint(); return;
    }
    if (! moved && std::abs (e.getDistanceFromDragStartX()) + (what == BLOCK ? std::abs (e.getDistanceFromDragStartY()) : 0) < (what == NEW ? 6 : what == BLOCK ? 8 : 2)) return;
    if (what == BLOCK) { if (! moved && ! dragging) { moved = true; ed.sendOut (blk, *this); } return; }
    moved = true; if (what == PAN) { p.viewA = va; p.viewB = vb; pan (-e.getDistanceFromDragStartX() / (double) getWidth() * (vb - va)); return; }
    const double t = T (juce::jlimit (0.0f, (float) getWidth(), e.position.x)); const bool snap = ! e.mods.isShiftDown(); if (what == NEW) t1 = juce::jlimit (0.0, ed.src->secs(), t);
    else if (what == EDGE_A) { if (t > p.selB.load()) { what = EDGE_B; p.select (p.selB.load(), t, snap); } else p.select (t, p.selB.load(), snap); } else { if (t < p.selA.load()) { what = EDGE_A; p.select (t, p.selA.load(), snap); } else p.select (p.selA.load(), t, snap); }
    repaint();
}
void WaveView::mouseUp (const juce::MouseEvent& e)
{
    auto& p = ed.proc; double a = -1, b = -1;
    if (what == NEW && moved && std::abs (t1 - t0) > 0.01) { a = juce::jmin (t0, t1); b = juce::jmax (t0, t1); }
    else if (what == NEW && ! moved)
    {   // clic: se la parola ha gia' un effetto lo scelgo (altri clic passano al successivo), se no ce lo metto
        const double t = T (e.position.x); std::vector<int> in; for (int i = 0; i < (int) ed.dr.size(); ++i) if (t >= ed.dr[(size_t) i].p.a - 0.005 && t <= ed.dr[(size_t) i].p.b + 0.005) in.push_back (i);
        if (! in.empty()) { int n = in[0]; for (size_t k = 0; k < in.size(); ++k) if (in[k] == p.current()) n = in[(k + 1) % in.size()]; p.choosePiece (n); } else if (const int k = wordAt (t); k >= 0) { a = ed.src->syl[(size_t) k].a; b = ed.src->syl[(size_t) k].b; } else p.choosePiece (-1);
    }
    if (b > a) { if (p.addPiece (a, b, moved) < 0) ed.say (U ("Sono dodici, il massimo per una registrazione: togline uno o usa un altro Grab.")); }
    what = NONE; pt = -1; hovW = -1; ed.repaintAll();
}
void WaveView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (ed.curveOn && fxArea().expanded (12).contains (e.position)) { const int m = ed.proc.vi ("mode"), k = pointAt (e.position); auto c = ed.proc.curve (m); if (k > 0 && k < (int) c.size() - 1) { c.erase (c.begin() + k); ed.proc.setCurve (m, c); pt = -1; what = NONE; repaint(); } return; }   // doppio clic toglie il punto
    if (e.position.y > getHeight() - kBar || e.position.y < kTop) ed.fitAll();
}
void WaveView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (ed.src == nullptr) return; if (std::abs (w.deltaX) > std::abs (w.deltaY)) { pan (-w.deltaX * (ed.proc.viewB - ed.proc.viewA) * 0.8); return; } zoom (T (e.position.x), std::pow (0.35, (double) juce::jlimit (-0.6f, 0.6f, w.deltaY)));
}
void WaveView::mouseMagnify (const juce::MouseEvent& e, float k) { if (ed.src != nullptr && k > 0.01f) zoom (T (e.position.x), 1.0 / k); }

// ================================================================= strisce e tasti
juce::RangedAudioParameter* Strip::par (const char* w) const { return ed.proc.apvts.getParameter (w); }
bool Strip::lit() const { if (dep != nullptr && par (dep)->getValue() < 0.5f) return false; return onP == nullptr || par (onP)->getValue() > 0.5f; }
void Strip::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const auto c = ed.acc(); box (g, r, well()); const bool on = lit(), hv = isMouseOverOrDragging(); const float v = par (id)->getValue(), x = r.getWidth() * v; const auto ink = onWell().withAlpha (on ? 1.0f : 0.55f);
    { juce::Graphics::ScopedSaveState s (g); juce::Path k; k.addRoundedRectangle (r, skin::cb() ? 0.0f : 7.0f); g.reduceClipRegion (k); if (kind == SWITCH) { if (v > 0.5f) { g.setColour (c.withAlpha (0.36f)); g.fillRect (r); } } else if (kind == FILL && on) { const auto nr = par (id)->getNormalisableRange(); if (nr.start < 0 && nr.end > 0 && nr.end + nr.start == 0) { const float m = r.getWidth() / 2; g.setColour (c.withAlpha (hv ? 0.42f : 0.32f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (m, x), 0, juce::jmax (m, x), r.getHeight())); } else { g.setColour (c.withAlpha (hv ? 0.42f : 0.32f)); g.fillRect (r.withWidth (x)); } g.setColour (c); g.fillRect (juce::jlimit (0.0f, r.getWidth() - 3, x - 1.5f), 0.0f, 3.0f, r.getHeight()); } else if (hv) { g.setColour (onWell().withAlpha (0.05f)); g.fillRect (r); } }
    const auto t = on ? words (par (id)->convertFrom0to1 (v)) : dep != nullptr ? juce::String() : juce::String ("spento"); const auto in = r.reduced (12, 0); const float tw = juce::jmin (in.getWidth() * 0.55f, wid (jlook::ui (size, 1), t) + 4); jgrab::words (g, name, in.withTrimmedRight (tw + 6), jlook::ui (size, 2), ink); jgrab::words (g, t, in.withLeft (in.getRight() - tw), jlook::ui (size, 1), ink.withMultipliedAlpha (0.8f), juce::Justification::centredRight);
}
void Strip::set (float x) { const float v = juce::jlimit (0.0f, 1.0f, x / juce::jmax (1, getWidth())); if (onP != nullptr) par (onP)->setValueNotifyingHost (v > 0.02f ? 1.0f : 0.0f); if (onP == nullptr || v > 0.02f) par (id)->setValueNotifyingHost (v); repaint(); }
void Strip::mouseDown (const juce::MouseEvent& e)
{
    auto* p = par (id); if (kind == SWITCH) { p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); return; } if (kind == CHOICE) { const int n = p->getNumSteps(), i = juce::roundToInt (p->getValue() * (n - 1)); p->setValueNotifyingHost ((float) ((i + 1) % n) / (float) (n - 1)); repaint(); return; }
    if (dep != nullptr) par (dep)->setValueNotifyingHost (1.0f); p->beginChangeGesture(); set (e.position.x);
}
void Strip::mouseDrag (const juce::MouseEvent& e) { if (kind == FILL) set (e.position.x); }
void Strip::mouseUp (const juce::MouseEvent&) { if (kind == FILL) par (id)->endChangeGesture(); repaint(); }
void Strip::mouseDoubleClick (const juce::MouseEvent&) { if (kind == FILL) { par (id)->setValueNotifyingHost (par (id)->getDefaultValue()); if (onP != nullptr) par (onP)->setValueNotifyingHost (0); repaint(); } }
void Btn::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const bool on = lit && lit(), hv = isMouseOver() && isEnabled(); const auto c = col ? col() : pageAcc(); const float al = isEnabled() ? 1.0f : 0.35f;
    if (on) box (g, r, c.withMultipliedAlpha (al)); else if (col) { box (g, r, well()); g.setColour (c.withAlpha ((hv ? 0.28f : 0.0f) * al)); if (skin::cb()) g.fillRect (r); else g.fillRoundedRectangle (r, 7); } else box (g, r, pageInk().withAlpha ((hv ? 0.2f : 0.1f) * al));
    words (g, text(), r.reduced (8, 0), jlook::ui (size, 2), (on ? (c.getPerceivedBrightness() > 0.55f ? juce::Colour (0xff14121a) : juce::Colours::white) : col ? c : pageInk()).withMultipliedAlpha (al), juce::Justification::centred);
}
// ================================================================= colpi, echi, salita
const char* Pattern::countId() const { const int m = ed.proc.vi ("mode"); return m == REVERSE ? "len" : m == STUTTER ? "rep" : "dRep"; }
int Pattern::count() const { return ed.proc.vi (countId()); }
void Pattern::setCount (int n) { const int m = ed.proc.vi ("mode"); n = m == REVERSE ? juce::jlimit (0, kLens - 1, n) : juce::jlimit (1, m == STUTTER ? 32 : 16, n); if (n != count()) { ed.proc.setP (countId(), (float) n); ed.repaint(); repaint(); } }
juce::Rectangle<float> Pattern::area() const { return { 158, 8, (float) getWidth() - 158 - 414, (float) getHeight() - 16 }; }
juce::Rectangle<float> Pattern::sign (int k) const { return ed.proc.vi ("mode") == REVERSE ? juce::Rectangle<float> (12.0f + k * 67, 64, 63, (float) getHeight() - 74) : juce::Rectangle<float> (74.0f + k * 34, 10, 31, 48); }
juce::Rectangle<float> Pattern::side (int k) const { return { 12.0f + k * 67, 70, 63, (float) getHeight() - 80 }; }
juce::Rectangle<float> Pattern::cell (int i) const
{   // colonne: 1/2 1/4 1/8 1/16 1/32 1/64. righe: dritto, puntato, terzina
    const float x0 = (float) getWidth() - 402, w = 54, h = ((float) getHeight() - 24) / 3; if (ed.proc.vi ("mode") == REVERSE) { const float ww = 390.0f / 3, hh = ((float) getHeight() - 20) / 2; return { x0 + (float) (i % 3) * ww, 8 + (float) (i / 3) * (hh + 4), ww - 4, hh }; }
    static const int col[kRates] = { 1, 2, 2, 3, 3, 4, 4, 5, 0, 1, 2, 3 }, row[kRates] = { 0, 0, 2, 0, 2, 0, 2, 0, 0, 1, 1, 1 }; return { x0 + 66 + (float) col[i] * w, 8 + (float) row[i] * (h + 4), w - 4, h };
}
float Pattern::wave (double t) const
{   // quanto e' forte la parola dopo t secondi
    if (ed.src == nullptr || ! ed.proc.hasSel()) return (float) (std::exp (-t * 7) * juce::jmin (1.0, t / 0.01 + 0.2)); const auto& s = *ed.src; const double a = ed.proc.selA.load() + t; if (a > ed.proc.selB.load()) return 0; const auto r = peaks (s.b, s.lo, s.hi, a * s.sr, a * s.sr + 160); return juce::jmin (1.0f, amp (juce::jmax (r.getEnd(), -r.getStart()) * ed.zoomY));
}
int Pattern::hit (juce::Point<float> p) const
{
    const int m = ed.proc.vi ("mode"); for (int i = 0; i < (m == REVERSE ? kLens : kRates); ++i) if (cell (i).contains (p)) return i; for (int k = 0; k < 2; ++k) { if (sign (k).contains (p)) return MENO + k; if (m != REVERSE && side (k).contains (p)) return PRIMA + k; } if (m != REVERSE && wordR.expanded (4).contains (p)) return PAROLA; return area().contains (p) ? QUADRO : -1;
}
juce::String Pattern::help() const
{
    const int m = ed.proc.vi ("mode"); if (hov < 0) return {}; if (hov < 100) return m == REVERSE ? U ("Quanto dura la salita prima della parola.") : U ("Ogni quanto cade un colpo. Dritto, puntato o in terzina."); if (hov == MENO || hov == PIU) return m == REVERSE ? U ("Salita pi\xc3\xb9 corta o pi\xc3\xb9 lunga.") : U ("Un colpo in meno o in pi\xc3\xb9.");
    if (hov == PRIMA || hov == PRIMA + 1) return hov == PRIMA ? U ("L'effetto porta alla parola.") : U ("L'effetto parte dalla parola e va avanti."); if (hov == PAROLA) return U ("Clic: sposta l'effetto prima o dopo la parola."); return m == REVERSE ? U ("Trascina di lato per allungare o accorciare la salita.") : U ("Trascina di lato per aggiungere o togliere colpi. Va bene anche la rotella.");
}
void Pattern::mouseMove (const juce::MouseEvent& e) { const int h = hit (e.position); if (h != hov) { hov = h; setMouseCursor (h == QUADRO ? juce::MouseCursor::LeftRightResizeCursor : h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
void Pattern::mouseDown (const juce::MouseEvent& e)
{
    const int h = hit (e.position), m = ed.proc.vi ("mode"); drag = false; if (h < 0) return; if (h < 100) { ed.proc.setP (m == REVERSE ? "len" : m == STUTTER ? "rate" : "dRate", (float) h); ed.repaint(); } else if (h == MENO) setCount (count() - 1); else if (h == PIU) setCount (count() + 1);
    else if (h == PRIMA || h == PRIMA + 1) { ed.proc.setP (m == STUTTER ? "sAft" : "dAft", (float) (h - PRIMA)); ed.repaint(); } else if (h == PAROLA) { const char* id = m == STUTTER ? "sAft" : "dAft"; ed.proc.setP (id, ed.proc.vi (id) ? 0.0f : 1.0f); ed.repaint(); } else { drag = true; n0 = count(); } repaint();
}
void Pattern::mouseDrag (const juce::MouseEvent& e) { if (! drag) return; const int m = ed.proc.vi ("mode"); const bool aft = m == STUTTER ? ed.proc.vi ("sAft") > 0 : m == DELAY && ed.proc.vi ("dAft") > 0; setCount (n0 + juce::roundToInt ((aft ? 1 : -1) * e.getDistanceFromDragStartX() / (m == REVERSE ? 90.0f : 26.0f))); }
void Pattern::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { acc += w.deltaY * 8; const int k = (int) acc; if (k != 0) { acc -= k; setCount (count() + k); } }
void Pattern::paint (juce::Graphics& g)
{
    auto& p = ed.proc; const int m = p.vi ("mode"); const auto c = ed.acc(), ink = onWell(); box (g, getLocalBounds().toFloat(), well()); const auto S = p.settings(); const bool aft = S.aft(); const double bs = 60.0 / S.bpm, step = m == REVERSE ? S.beats() * bs : rateBeats (m == STUTTER ? S.rate : S.dRate) * bs; const int n = m == REVERSE ? 1 : m == STUTTER ? S.rep : S.dRep;
    // quanti
    words (g, m == REVERSE ? juce::String (lenName (S.len)) : juce::String (n), m == REVERSE ? juce::Rectangle<float> (12, 2, 130, 44) : juce::Rectangle<float> (12, 4, 58, 42), jlook::ui (40, 2), c, juce::Justification::centred); words (g, m == REVERSE ? (S.len <= 2 ? "battuta" : "battute") : m == STUTTER ? (n == 1 ? "colpo" : "colpi") : (n == 1 ? "eco" : "echi"), m == REVERSE ? juce::Rectangle<float> (12, 41, 130, 17) : juce::Rectangle<float> (12, 44, 58, 16), jlook::ui (14, 1), ink.withAlpha (0.75f), juce::Justification::centred);
    for (int k = 0; k < 2; ++k) { const auto r = sign (k); box (g, r, ink.withAlpha (hov == MENO + k ? 0.24f : 0.11f), 5); g.setColour (ink); g.fillRect (r.getCentreX() - 8, r.getCentreY() - 1.5f, 16.0f, 3.0f); if (k) g.fillRect (r.getCentreX() - 1.5f, r.getCentreY() - 8, 3.0f, 16.0f); }
    if (m != REVERSE) for (int k = 0; k < 2; ++k) { const bool on = aft == (k == 1); box (g, side (k), on ? c : ink.withAlpha (hov == PRIMA + k ? 0.24f : 0.11f), 5); words (g, k ? "dopo" : "prima", side (k), jlook::ui (15, 2), on ? juce::Colour (0xff14121a) : ink, juce::Justification::centred); }
    // rateo o durata
    if (m != REVERSE) { static const char* rn[3] = { "dritto", "puntato", "terzina" }; for (int r = 0; r < 3; ++r) { const auto q = cell (r == 0 ? 0 : r == 1 ? 9 : 2); words (g, rn[r], { (float) getWidth() - 402, q.getY(), 60, q.getHeight() }, jlook::ui (13.5f, 1), ink.withAlpha (0.6f)); } }
    for (int i = 0; i < (m == REVERSE ? kLens : kRates); ++i)
    {
        const bool on = i == (m == REVERSE ? S.len : m == STUTTER ? S.rate : S.dRate); const auto r = cell (i); box (g, r, on ? c : ink.withAlpha (hov == i ? 0.24f : 0.1f), 5); juce::String t = m == REVERSE ? lenText (i) : juce::String (rateName (i)).retainCharacters ("0123456789/"); words (g, t, r.reduced (3, 0), jlook::ui (m == REVERSE ? 16.0f : 15.0f, 2), on ? juce::Colour (0xff14121a) : ink, juce::Justification::centred);
    }
    // il disegno: a sinistra il tempo che viene prima, la parola bianca, i colpi del colore dell'effetto
    const auto A = area(); { juce::Graphics::ScopedSaveState sv (g); g.reduceClipRegion (A.toNearestInt()); box (g, A, juce::Colours::black.withAlpha (0.25f), 5);
    const double wl = p.hasSel() ? juce::jlimit (0.06, 4.0, p.selB.load() - p.selA.load()) : 0.3, body = m == REVERSE ? step : step * n, gap0 = aft && m == STUTTER ? wl : 0.0, total = m == REVERSE || ! aft ? body + juce::jmin (wl, body * 0.5 + 0.1) : juce::jmax (wl, gap0 + body + (m == DELAY ? juce::jmin (wl, step) : 0.0));
    const float px = (A.getWidth() - 20) / (float) total, x0 = A.getX() + 10, mid = A.getCentreY(), hh = A.getHeight() / 2 - 8; const double word = aft ? 0.0 : body;   // secondi
    for (double t = std::fmod (word, bs); t < total; t += bs) { g.setColour (ink.withAlpha (0.09f)); g.fillRect (x0 + (float) t * px, A.getY(), 1.0f, A.getHeight()); }
    const double now = p.playing.load() == 1 || p.playing.load() == 3 ? p.playPos.load() : p.vi ("inplace") ? p.songPos.load() : -1e9; const double nt = p.hasSel() && now > -1e8 ? now - p.selA.load() + word : -1;
    auto blob = [&] (double at, double len, float h, float dy, juce::Colour col, bool rev)
    {   // la parola, lunga len, col suo profilo
        const float xa = x0 + (float) at * px, w = juce::jmax (2.0f, (float) len * px - 2); juce::Path q; std::vector<juce::Point<float>> dn; const int K = juce::jlimit (3, 90, (int) (w / 2)); for (int k = 0; k <= K; ++k) { const double u = (double) k / K; float v = juce::jmax (0.05f, wave ((rev ? 1 - u : u) * len)); v *= juce::jmin (1.0f, (float) juce::jmin (k + 1, K - k + 1) / 2.0f); const juce::Point<float> a (xa + (float) u * w, mid + dy - v * h * hh); k ? q.lineTo (a) : q.startNewSubPath (a); dn.push_back ({ a.x, mid + dy + v * h * hh }); } for (size_t k = dn.size(); k-- > 0;) q.lineTo (dn[k]); q.closeSubPath(); g.setColour (col); g.fillPath (q);
    };
    if (m == REVERSE)
    {
        juce::Path q; const float xa = x0, xb = x0 + (float) body * px; const float sh = 1.2f + S.smooth * 1.6f; q.startNewSubPath (xa, mid); const int K = 80; auto lv = [&] (int k) { const float u = (float) k / K; float v = std::pow (u, sh); if (S.tr) v *= 1 - S.trDepth * (0.5f + 0.5f * std::cos (6.28318f * (float) ((1 - u) * S.beats() / rateBeats (S.trRate)))); if (! S.env.empty()) v *= curveAt (S.env, u); return v * hh * (0.75f + 0.25f * S.size); };
        for (int k = 0; k <= K; ++k) q.lineTo (xa + (xb - xa) * k / K, mid - lv (k)); for (int k = K; k >= 0; --k) q.lineTo (xa + (xb - xa) * k / K, mid + lv (k)); q.closeSubPath(); juce::ColourGradient cg (c.withAlpha (0.25f), xa, 0, c, xb, 0, false); g.setGradientFill (cg); g.fillPath (q);
    }
    else for (int k = 0; k < n; ++k)
    {
        const float t = n > 1 ? (float) k / (n - 1) : 1.0f; const double at = m == STUTTER ? gap0 + k * step : aft ? (k + 1) * step : k * step; const double len = juce::jmin (m == STUTTER ? juce::jmin (wl, step * S.gate) : juce::jmin (step, wl) * 0.94, step * 0.97);
        float h = m == STUTTER ? std::pow (10.0f, -36.0f * S.fade * (1 - t) / 40.0f) : std::sqrt (std::pow (S.dFb, (float) (aft ? k + 0.7f : n - 1 - k))); if (! S.env.empty()) h *= curveAt (S.env, juce::jlimit (0.0f, 1.0f, (float) ((at - gap0) / juce::jmax (0.01, body)))); const float dy = m == STUTTER ? -S.pitch * t / 12.0f * hh * 0.45f : (k & 1 ? 1 : -1) * S.dPing * hh * 0.3f;
        const bool live = nt >= at && nt < at + step; auto col = c; if (m == DELAY) col = c.interpolatedWith (juce::Colour (0xff3c4a55), S.dDark * (aft ? t : 1 - t) * 0.75f); if (m == STUTTER && std::abs (S.filt) > 0.01f) col = c.interpolatedWith (juce::Colour (0xff4a4038), std::abs (S.filt) * (S.filt > 0 ? 1 - t : t) * 0.75f);
        blob (at, len, juce::jmax (0.08f, h) * (std::abs (dy) > 1 ? 0.72f : 1.0f), dy, live ? juce::Colours::white : col, m == DELAY && S.dRev); if ((float) step * px > 26) words (g, juce::String (k + 1), { x0 + (float) at * px, A.getBottom() - 15, juce::jmin (30.0f, (float) step * px), 13 }, jlook::ui (11.5f, 1), ink.withAlpha (0.5f));
    }
    const double wd = juce::jmin (wl, total - word); wordR = { x0 + (float) word * px, A.getY() + 3, juce::jmax (12.0f, (float) wd * px), A.getHeight() - 6 }; if (m != REVERSE && hov == PAROLA) box (g, wordR, ink.withAlpha (0.14f), 4); blob (word, wd, 0.95f, 0, ink.withAlpha (aft && m == DELAY ? 0.75f : 0.92f), false); if (wordR.getWidth() > 44) words (g, "parola", wordR.withHeight (16).translated (4, 0), jlook::ui (12.5f, 2), ink);
    if (nt >= 0 && nt <= total) { g.setColour (ink); g.fillRect (x0 + (float) nt * px - 0.7f, A.getY(), 1.4f, A.getHeight()); } }
}
// ================================================================= trascina
void DragZone::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat(); int n = 0; for (auto& d : ed.dr) n += d.p.on && d.p.clip != nullptr; const bool ok = n > 0 && ed.proc.recState() == 0; box (g, b, well()); if (isMouseOver() && ok) { g.setColour (onWell().withAlpha (0.08f)); if (skin::cb()) g.fillRect (b); else g.fillRoundedRectangle (b, 7); } const auto ink = onWell().withAlpha (ok ? 1.0f : 0.4f);
    for (int i = 0; i < 6; ++i) { g.setColour (ink.withMultipliedAlpha (0.55f)); g.fillEllipse (12.0f + (i % 2) * 6, b.getCentreY() - 8 + (i / 2) * 6, 3, 3); }
    const auto pl = ed.proc.placeOf (-1); juce::String s; if (ok) s = pl.ok ? U ("lascialo a battuta ") + juce::String (pl.bar) : pl.lead == 0 ? U ("comincia con la registrazione") : U ("comincia ") + juce::String (pl.lead) + U (" quarti prima della registrazione"); shown = s;
    const auto r = b.withTrimmedLeft (32).withTrimmedRight (12); const auto f = jlook::ui (15, 2); const juce::String t = n == 1 ? U ("Trascina il WAV in Ableton") : U ("Trascina tutto in un WAV"); words (g, t, r, f, ink); words (g, s, r.withTrimmedLeft (wid (f, t) + 14), jlook::ui (15, 1), ink.withMultipliedAlpha (0.75f), juce::Justification::centredRight);
}
void DragZone::mouseDrag (const juce::MouseEvent& e) { if (! ed.wave.dragging && e.getDistanceFromDragStart() > 6) ed.sendOut (-1, *this); }
bool Editor::sendOut (int which, juce::Component& from)
{
    if (src == nullptr || proc.recState() > 0) return false; const auto f = proc.exportClip (which); if (! f.existsAsFile()) return false; wave.dragging = true; const auto pl = proc.placeOf (which); int id = 0; { const auto v = proc.pieces(); if (juce::isPositiveAndBelow (which, (int) v.size())) id = v[(size_t) which].id; } juce::Component::SafePointer<Editor> sp (this);
    auto end = [sp, which, id, pl]
    {   // lasciato fuori da Grab: quello che adesso suona dal file non deve suonare anche da qui
        if (sp == nullptr) return; sp->wave.dragging = false; auto* top = sp->getTopLevelComponent(); if (top != nullptr && top->getScreenBounds().contains (juce::Desktop::getInstance().getMainMouseSource().getScreenPosition().toInt())) return;
        auto& p = sp->proc; const juce::String at = pl.ok ? U (" Il WAV va all'inizio della battuta ") + juce::String (pl.bar) + "." : juce::String(); if (which < 0 && p.vi ("inplace") > 0) { p.setP ("inplace", 0); sp->say (U ("Ho spento Suona nel pezzo, se no li sentivi doppi.") + at, 14); }
        else if (which >= 0) { const auto v = p.pieces(); for (int i = 0; i < (int) v.size(); ++i) if (v[(size_t) i].id == id) p.setOn (i, false); sp->say (U ("Ho spento quell'effetto qui dentro, se no lo sentivi doppio.") + at, 14); } sp->repaintAll();
    };
    if (! juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &from, end)) wave.dragging = false; return true;
}
// ================================================================= pagina
Editor::Editor (Processor& p) : AudioProcessorEditor (&p), proc (p)
{
    skin::init ("grab", { 0xffc9b6ff, 0xfff4d07a, 0xff8fd8d0, 0xffe98a7a }, 0xff9d7bff); while (skin::cur() == 8) skin::cycle(); jkit::C::sync(); setLookAndFeel (&lnf); addAndMakeVisible (wave); addAndMakeVisible (drag); addAndMakeVisible (pattern);
    auto b = [this] (std::function<juce::String()> t, const char* h, std::function<void()> k, std::function<bool()> l = {}, std::function<juce::Colour()> c = {}, float fs = 15) { btn.push_back (std::make_unique<Btn> (*this, std::move (t), U (h), std::move (k), std::move (l), std::move (c), fs)); addAndMakeVisible (*btn.back()); };
    auto T = [] (const char* s) { return [s] { return U (s); }; };
    b ([this] { return proc.recState() == 0 ? U ("Registra") : proc.recState() == 1 ? U ("Annulla") : U ("Ferma"); }, "Registra la voce che passa da questa traccia, dal play fino a quando ti fermi. Se rifai lo stesso punto, gli effetti restano sulle loro parole.", [this] { live.clear(); proc.recButton(); repaintAll(); }, [] { return true; }, [] { return kRed; }, 17);   // 0
    b ([this] { return proc.playing.load() == 3 ? U ("Ferma") : U ("Ascolta"); }, "Senti la voce con gli effetti senza far partire Ableton. Con un effetto scelto parte da l\xc3\xac.", [this] { proc.play (proc.playing.load() == 3 ? -1 : 3); }, [this] { return proc.playing.load() == 3; });   // 1
    b ([this] { return proc.playing.load() == 1 ? U ("Ferma") : U ("Solo l'effetto"); }, "Solo l'effetto scelto, senza la voce.", [this] { proc.play (proc.playing.load() == 1 ? -1 : 1); }, [this] { return proc.playing.load() == 1; });   // 2
    b (T ("In loop"), "L'ascolto ricomincia da capo finch\xc3\xa9 non lo fermi.", [this] { proc.setP ("loop", proc.vi ("loop") ? 0.0f : 1.0f); }, [this] { return proc.vi ("loop") > 0; });   // 3
    b ([this] { return proc.vi ("inplace") ? U ("Suona nel pezzo: acceso") : U ("Suona nel pezzo: spento"); }, "Acceso: quando premi play in Ableton gli effetti suonano gi\xc3\xa0 al loro posto, anche nell'export. Non serve trascinare niente.", [this] { proc.setP ("inplace", proc.vi ("inplace") ? 0.0f : 1.0f); repaint(); }, [this] { return proc.vi ("inplace") > 0; });   // 4
    static const char* mh[] = { "La parola girata dentro un riverbero che cresce fino a lei.", "La parola che si ripete a colpi.", "Gli echi della parola, dopo o prima." };
    for (int m = 0; m < 3; ++m) b ([m] { return juce::String (modeName (m)); }, mh[m], [this, m] { proc.setP ("mode", (float) m); layoutMode(); repaintAll(); }, [this, m] { return proc.vi ("mode") == m; }, [m] { return modeCol (m); }, 17);   // 5 6 7
    b (T ("Altro effetto qui"), "Aggiunge un secondo effetto sulla stessa parola, per esempio reverse prima e delay dopo.", [this] { const double a = proc.selA, z = proc.selB; const int m = proc.vi ("mode"); if (proc.hasSel()) { if (proc.addPiece (a, z, false) >= 0) proc.setP ("mode", (float) (m == 0 ? 2 : m == 1 ? 0 : 1)); layoutMode(); repaintAll(); } });   // 8
    b ([this] { const auto v = proc.pieces(); const int c = proc.current(); return c >= 0 && c < (int) v.size() && ! v[(size_t) c].on ? U ("Accendi") : U ("Spegni"); }, "Spegne l'effetto scelto senza toglierlo.", [this] { const auto v = proc.pieces(); const int c = proc.current(); if (c >= 0 && c < (int) v.size()) { proc.setOn (c, ! v[(size_t) c].on); repaintAll(); } });   // 9
    b (T ("Togli"), "Toglie l'effetto scelto. La voce resta com'era.", [this] { proc.removePiece (proc.current()); repaintAll(); });   // 10
    b (T ("Annulla"), "Torna indietro di un passo. Vale anche per una registrazione sostituita.", [this] { proc.undo(); layoutMode(); repaintAll(); }, {}, {}, 14); b (T ("Ripeti"), "Rifai quello che hai annullato.", [this] { proc.redo(); layoutMode(); repaintAll(); }, {}, {}, 14);   // 11 12
    b ([this] { return curveOn ? U ("Curva: fatto") : U ("Curva"); }, "Disegna sull'onda come cambia il volume dell'effetto. Clic aggiunge un punto, doppio clic lo toglie.", [this] { setCurveOn (! curveOn); }, [this] { return curveOn; });   // 13
    { static const char* sh[] = { "Piatta", "Sale", "Scende", "Onde", "Vuoto in fondo" }; for (int i = 0; i < 5; ++i) b (T (sh[i]), "Una forma gi\xc3\xa0 pronta, poi la sposti come vuoi.", [this, i] { shape (i); }, {}, {}, 14); }   // 14..18
    b (T ("Vedi tutto"), "Tutta la registrazione. La rotella fa lo zoom.", [this] { fitAll(); }, {}, {}, 14); b (T ("Vedi l'effetto"), "Zoom sull'effetto scelto.", [this] { fitSel(); }, {}, {}, 14);   // 19 20

    auto add = [this] (const char* id, const char* n, const char* h, std::function<juce::String (float)> w, Strip::Kind k = Strip::FILL, const char* on = nullptr, float fs = 15) { strips.push_back (std::make_unique<Strip> (*this, id, U (n), U (h), std::move (w), k, on, fs)); addChildComponent (*strips.back()); };
    auto pc = [] (float v) { return pctT (v); }; auto low = [] (float v) { return v < 21 ? juce::String ("restano") : U ("via sotto ") + hzT (v); }; auto si = [] (float v) { return v > 0.5f ? U ("s\xc3\xac") : juce::String ("no"); };
    add ("size", "Riverbero", "Quanto \xc3\xa8 grande lo spazio da cui arriva la salita.", pc); add ("smooth", "Liscio", "A zero dentro la salita si riconosce la voce, al massimo \xc3\xa8 una curva perfetta.", pc);
    add ("tone", "Tono", "A sinistra scuro, a destra chiaro.", [] (float v) { return std::abs (v - 0.5f) < 0.01f ? juce::String ("naturale") : (v < 0.5f ? U ("scuro ") : U ("chiaro ")) + juce::String (juce::roundToInt (std::abs (v - 0.5f) * 200)) + " %"; });
    add ("thr", "Taglia l'inizio", "Toglie la parte troppo piano: la salita parte pi\xc3\xb9 tardi e pi\xc3\xb9 pulita.", [] (float v) { return v <= -59.5f ? juce::String ("no") : "sotto " + juce::String (juce::roundToInt (v)) + " dB"; }); add ("low", "Bassi", "Toglie i bassi dall'effetto, cos\xc3\xac non copre cassa e 808.", low);
    add ("gate", "Lunghezza colpi", "Corti e staccati, oppure pieni fino al colpo dopo.", [] (float v) { return v > 0.99f ? juce::String ("pieni") : pctT (v); }); add ("fade", "Cresce", "I primi colpi partono piano.", [] (float v) { return v < 0.005f ? juce::String ("no") : pctT (v); });
    add ("pitch", "Intonazione", "I colpi salgono o scendono di nota uno dopo l'altro.", [] (float v) { return std::abs (v) < 0.05f ? juce::String ("ferma") : (v > 0 ? "sale di " : "scende di ") + juce::String (std::abs (v), 1); }); add ("filt", "Filtro", "A destra si apre colpo dopo colpo, a sinistra si chiude.", [] (float v) { return std::abs (v) < 0.01f ? juce::String ("no") : (v > 0 ? "si apre " : "si chiude ") + juce::String (juce::roundToInt (std::abs (v) * 100)) + " %"; });
    add ("pan", "Ai lati", "Quanto si allontana dal centro.", [] (float v) { return std::abs (v) < 0.01f ? juce::String ("centro") : pctT (std::abs (v)); }); add ("panMode", "Come si muove", "Alterna: un colpo per lato. Viaggia: da un lato all'altro. Fisso: resta dove lo metti.", [] (float v) { return juce::String (v < 0.5f ? "alterna" : v < 1.5f ? "viaggia" : "fisso"); }, Strip::CHOICE);
    add ("dFb", "Quanto resistono", "Basso: gli echi spariscono subito. Alto: restano forti.", pc); add ("dDark", "Si scuriscono", "Ogni eco perde un po' di alte.", [] (float v) { return v < 0.005f ? juce::String ("no") : pctT (v); }); add ("dPing", "Da un lato all'altro", "Gli echi rimbalzano fra sinistra e destra.", [] (float v) { return v < 0.005f ? juce::String ("al centro") : pctT (v); }); add ("dLow", "Bassi", "Toglie i bassi dagli echi.", low); add ("dRev", "Parole al contrario", "Ogni eco \xc3\xa8 la parola girata.", si, Strip::SWITCH);
    add ("out", "Volume", "Il volume di questo effetto.", [] (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; });
    add ("phMix", "Telefono", "Come da una chiamata. Trascina tutto a sinistra per spegnerlo.", pc, Strip::FILL, "phOn"); add ("trDepth", "Tremolo", "Il volume batte a tempo. Trascina tutto a sinistra per spegnerlo.", pc, Strip::FILL, "trOn"); add ("chMix", "Coro", "Largo e doppiato. Trascina tutto a sinistra per spegnerlo.", pc, Strip::FILL, "chOn"); add ("bvMix", "Riverbero al contrario", "Una scia che risucchia dentro ogni colpo. Trascina tutto a sinistra per spegnerlo.", pc, Strip::FILL, "bvOn");
    add ("phTone", "tono", "Dal citofono alla radiolina.", pc, Strip::FILL, nullptr, 13); add ("trRate", "ogni", "Ogni quanto batte il tremolo.", [] (float v) { return rateText (juce::roundToInt (v)); }, Strip::FILL, nullptr, 13); add ("chDepth", "larghezza", "Quanto ondeggia il coro.", pc, Strip::FILL, nullptr, 13); add ("bvSize", "grandezza", "Quanto \xc3\xa8 lunga la scia.", pc, Strip::FILL, nullptr, 13);
    { const char* own[] = { "phOn", "trOn", "chOn", "bvOn" }; for (int i = 0; i < 4; ++i) strips[strips.size() - 4 + (size_t) i]->dep = own[i]; }
    addAndMakeVisible (sizeChip); setupBrowser(); pull(); scaler.setup(); timerCallback(); startTimerHz (30);
}
void Editor::pull()
{
    const int g = proc.gen.load(); if (g == seen) return; seen = g; const auto was = src; src = proc.source(); zoomY = src != nullptr ? juce::jlimit (1.0f, 8.0f, 0.9f / juce::jmax (0.01f, src->peak)) : 1.0f; auto old = std::move (dr); dr.clear();
    for (auto& p : proc.pieces())
    {
        Drawn d; d.p = p; for (auto& o : old) if (o.p.clip == p.clip && p.clip != nullptr) { d.lo = std::move (o.lo); d.hi = std::move (o.hi); o.p.clip = nullptr; break; }
        if (p.clip != nullptr) { if (d.lo.empty()) { const auto& b = p.clip->b; const int n = b.getNumSamples(), Q = Source::Q; for (int a = 0; a < n; a += Q) { const auto r = b.findMinMax (0, a, juce::jmin (Q, n - a)).getUnionWith (b.findMinMax (1, a, juce::jmin (Q, n - a))); d.lo.push_back (r.getStart()); d.hi.push_back (r.getEnd()); } } d.from = p.clip->from (p.a); d.to = d.from + p.clip->secs(); } else { d.from = p.a; d.to = p.b; }
        dr.push_back (std::move (d));
    }
    std::vector<int> o ((size_t) dr.size()); for (size_t i = 0; i < o.size(); ++i) o[i] = (int) i; std::stable_sort (o.begin(), o.end(), [this] (int a, int b) { return dr[(size_t) a].from < dr[(size_t) b].from; }); double end[WaveView::kLanes]; for (auto& e : end) e = -1e9;
    for (int i : o) { auto& d = dr[(size_t) i]; int l = 0; while (l < WaveView::kLanes - 1 && end[l] > d.from + 0.005) ++l; d.lane = l; end[l] = juce::jmax (end[l], d.to); }
}
void Editor::repaintAll() { pull(); wave.repaint(); pattern.repaint(); drag.repaint(); repaint(); for (auto& b : btn) b->repaint(); }
void Editor::fitAll() { if (src == nullptr) return; wave.range (proc.viewA, proc.viewB); wave.clampView(); wave.repaint(); }
void Editor::fitSel() { const int c = proc.current(); if (! juce::isPositiveAndBelow (c, (int) dr.size())) return; const auto& d = dr[(size_t) c]; const double a = juce::jmin (d.from, d.p.a), z = juce::jmax (d.to, d.p.b), m = (z - a) * 0.08; proc.viewA = a - m; proc.viewB = z + m; wave.clampView(); wave.repaint(); }
void Editor::setCurveOn (bool on) { curveOn = on && proc.hasSel(); if (curveOn) fitSel(); layoutMode(); repaintAll(); }
void Editor::shape (int i)
{
    Curve c; if (i == 1) c = { { 0.0f, 0.0f }, { 0.5f, 0.4f }, { 1.0f, 1.0f } }; if (i == 2) c = { { 0.0f, 1.0f }, { 0.6f, 0.75f }, { 1.0f, 0.2f } }; if (i == 3) for (int k = 0; k <= 8; ++k) c.push_back ({ k / 8.0f, k & 1 ? 0.35f : 1.0f }); if (i == 4) c = { { 0.0f, 1.0f }, { 0.9f, 1.0f }, { 0.915f, 0.0f }, { 1.0f, 0.0f } };
    proc.setCurve (proc.vi ("mode"), c); repaintAll();
}
void Editor::layoutMode()
{
    const int m = proc.vi ("mode"); shownMode = m; lastPieces = proc.current(); const float sc = scaler.s; auto B = [this] (int i, int x, int y, int w, int h) { btn[(size_t) i]->setBounds (x, y, w, h); }; const bool sel = proc.hasSel(), rec = src != nullptr;
    B (11, 966, 78, 92, 28); B (12, 1064, 78, 92, 28); wave.setBounds (24, 116, W - 48, 352);
    int x = 24; const int y1 = 478; B (0, x, y1, 128, 42); B (1, x + 136, y1, 104, 42); B (2, x + 248, y1, 124, 42); B (3, x + 380, y1, 78, 42); B (4, x + 474, y1, 220, 42); drag.setBounds (x + 702, y1, 430, 42); pattern.setBounds (24, 580, W - 48, 118);
    const int y2 = 534; for (int i = 0; i < 3; ++i) B (5 + i, 24 + i * 116, y2, 110, 38); presetR = { 380, (float) y2, 236, 38 }; B (8, 632, y2, 146, 38); B (9, 784, y2, 84, 38); B (10, 874, y2, 70, 38); B (13, 960, y2, 96, 38); B (20, 1062, y2, 94, 38); btn[19]->setBounds (0, 0, 0, 0);
    for (int i : { 8, 9, 10, 13, 20 }) btn[(size_t) i]->setVisible (sel); for (int i : { 1, 2, 3, 4 }) btn[(size_t) i]->setEnabled (i == 4 || (rec && proc.recState() == 0 && (i != 2 || sel))); if (! sel) curveOn = false;
    for (int i = 0; i < 5; ++i) { B (14 + i, 380 + i * 116, y2, 110, 38); btn[(size_t) (14 + i)]->setVisible (curveOn); } for (int i : { 8, 9, 10 }) btn[(size_t) i]->setVisible (sel && ! curveOn); btn[20]->setVisible (sel); if (curveOn) presetR = {};
    for (auto& s : strips) s->setVisible (false); auto row = [this] (std::vector<const char*> ids, int y, int h, int cols) { const float w = (W - 48 - (cols - 1) * 8) / (float) cols; const int n = (int) ids.size(); for (int i = 0; i < n; ++i) for (auto& s : strips) if (juce::String (s->id) == ids[(size_t) i]) { const int c = i % cols; const bool last = i == n - 1; const float xx = 24 + c * (w + 8), ww = last ? W - 24 - xx : w; s->setBounds (juce::Rectangle<float> (xx, (float) (y + i / cols * (h + 6)), ww, (float) h).toNearestInt()); s->setVisible (true); } };
    if (m == REVERSE) row ({ "size", "smooth", "tone", "thr", "low", "out" }, 706, 38, 3); else if (m == STUTTER) row ({ "gate", "fade", "pitch", "filt", "pan", "panMode", "out" }, 706, 38, 4); else row ({ "dFb", "dDark", "dPing", "dLow", "dRev", "out" }, 706, 38, 3);
    if (m == REVERSE) { row ({ "trDepth", "phMix", "chMix" }, 802, 36, 3); row ({ "trRate", "phTone", "chDepth" }, 841, 22, 3); } else { row ({ "trDepth", "phMix", "chMix", "bvMix" }, 802, 36, 4); row ({ "trRate", "phTone", "chDepth", "bvSize" }, 841, 22, 4); }
    wave.clampView(); browser.setBounds (0, 0, W, H); sizeChip.setBounds (1066, 50, 90, 16); jlook::scaleChildren (*this, sc); repaint(); for (auto* c : getChildren()) c->repaint();
}
void Editor::resized() { scaler.update(); layoutMode(); }
juce::String Editor::info() const
{
    if (tick < noteTill) return note; const int rs = proc.recState(); if (rs == 1) return U ("Aspetto il play."); if (rs == 2) return U ("Quando hai le parole che ti servono, ferma Ableton."); if (src == nullptr) return U ("Puoi anche trascinare qui un file audio.");
    int n = 0; for (auto& d : dr) n += d.p.on; if (dr.empty()) return U ("Clicca una parola e ci metto questo effetto. Poi un'altra, con un effetto diverso. Se vuoi un pezzo preciso, trascina sull'onda.");
    if (! src->timed) return U ("Questo audio non sa dove sta nella canzone. Per sentire gli effetti col play di Ableton, registralo dalla traccia."); if (! proc.bpmSeen) return U ("Non sento il tempo di Ableton: uso ") + juce::String (proc.bpm(), 1) + " BPM.";
    if (std::abs (proc.bpm() - src->bpm) > 0.3) return U ("La voce l'ho presa a ") + juce::String (src->bpm, 1) + U (" BPM e adesso sei a ") + juce::String (proc.bpm(), 1) + U (": registra di nuovo, gli effetti li rimetti in un attimo.");
    const juce::String c = n == 1 ? U ("Un effetto") : juce::String (n) + " effetti"; if (n == 0) return U ("Gli effetti sono tutti spenti."); return proc.vi ("inplace") > 0 ? c + (n == 1 ? U (": premi play in Ableton e suona gi\xc3\xa0 al suo posto. Non serve trascinare.") : U (": premi play in Ableton e suonano gi\xc3\xa0 al loro posto. Non serve trascinare.")) : c + U (", ma nella canzone non si sente finch\xc3\xa9 Suona nel pezzo \xc3\xa8 spento.");
}
juce::String Editor::helpText() const
{
    if (hot >= 0 && hot < (int) toks.size()) return U ("Clicca per cambiare."); if (hot == 100) return U ("Suoni gi\xc3\xa0 pronti. Cambiano solo l'effetto scelto, non gli altri.");
    if (pattern.isMouseOverOrDragging()) return pattern.help(); for (auto& s : strips) if (s->isVisible() && s->isMouseOverOrDragging()) return s->help; for (auto& b : btn) if (b->isVisible() && b->isMouseOver()) return b->help;
    if (drag.isMouseOver()) return U ("Un file solo, che parte dall'inizio di una battuta e ha la lunghezza giusta. Per averne uno solo, trascina la sua clip colorata.");
    if (wave.isMouseOver() && src != nullptr) { if (wave.hovB >= 0) return U ("Clic: lo scegli. Trascina: esce come WAV. Tasto destro: spegni, togli, aggiungi."); return curveOn ? U ("Clic: nuovo punto. Doppio clic: lo toglie.") : U ("Clic su una parola: ci va l'effetto. Trascina: scegli tu il pezzo. Rotella: zoom. I bordi colorati si spostano."); } return {};
}
void Editor::paint (juce::Graphics& g)
{
    skin::apply(); jkit::C::sync(); g.addTransform (juce::AffineTransform::scale (scaler.s)); bg.draw (g, { 0, 0, W, H }, juce::String (skin::cur()), [] (juce::Graphics& q) { if (skin::cb()) { q.fillAll (skin::card0()); return; } jlook::backdrop (q, { 0, 0, (float) W, (float) H }, K::accent, K::cyan); });
    const auto f = jlook::ui (27, 1), fb = jlook::ui (27, 2); float x = 24; toks.clear(); const int m = proc.vi ("mode");
    auto w = [&] (const juce::String& t) { const float ww = wid (f, t); words (g, t, { x, 20, ww + 8, 44 }, f, pageInk().withAlpha (0.68f)); x += ww + 9; };
    auto pick = [&] (const juce::String& t, const char* id) { const float tw = wid (fb, t); const juce::Rectangle<float> r (x, 20, tw + 22, 44); const auto c = hot == (int) toks.size() ? pageAcc().brighter (0.25f) : pageAcc(); words (g, t, r.withWidth (tw + 6), fb, c); juce::Path q; q.addTriangle (x + tw + 8, 38, x + tw + 20, 38, x + tw + 14, 46); g.fillPath (q); g.setColour (c.withAlpha (0.5f)); g.fillRect (x, 60.0f, tw + 21, 2.0f); x += tw + 32; toks.push_back ({ r, id }); };
    pick (modeName (m), "mode");
    if (m == REVERSE) { w ("che cresce per"); pick (lenText (proc.vi ("len")), "len"); w (U ("e finisce quando entra la parola")); }
    else { w ("di"); const int n = proc.vi (m == STUTTER ? "rep" : "dRep"); pick (juce::String (n) + (m == STUTTER ? (n == 1 ? " colpo" : " colpi") : (n == 1 ? " eco" : " echi")), m == STUTTER ? "rep" : "dRep"); w ("da"); pick (rateText (proc.vi (m == STUTTER ? "rate" : "dRate")), m == STUTTER ? "rate" : "dRate"); pick (proc.vi (m == STUTTER ? "sAft" : "dAft") ? "dopo la parola" : "prima della parola", m == STUTTER ? "sAft" : "dAft"); }
    words (g, "GRAB", { 950, 22, 100, 24 }, jlook::logo (12), pageInk().withAlpha (0.55f), juce::Justification::centredRight); skin::chipDraw (g, themeR); words (g, info(), { 24, 76, 930, 32 }, jlook::ui (17, 1), pageInk());
    if (! presetR.isEmpty()) { box (g, presetR, pageInk().withAlpha (hot == 100 ? 0.2f : 0.1f)); words (g, proc.presetName == "Init" ? U ("Suoni pronti") : proc.presetName, presetR.withTrimmedLeft (14).withTrimmedRight (30), jlook::ui (15, 2), pageInk()); juce::Path q; const float px = presetR.getRight() - 24, py = presetR.getCentreY() - 3; q.addTriangle (px, py, px + 12, py, px + 6, py + 8); g.setColour (pageInk()); g.fillPath (q); }
    words (g, helpText(), { 24, 867, 1040, 26 }, jlook::ui (15, 1), pageInk().withAlpha (0.8f));
}
void Editor::mouseMove (const juce::MouseEvent& e) { const auto q = e.position / scaler.s; int h = -1; for (int i = 0; i < (int) toks.size(); ++i) if (toks[(size_t) i].r.contains (q)) h = i; if (presetR.contains (q)) h = 100; setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (h != hot) { hot = h; repaint(); } }
void Editor::tokMenu (const Tok& t)
{
    juce::PopupMenu m; m.setLookAndFeel (&lnf); const int v = proc.vi (t.id.toRawUTF8()); const auto id = t.id; if (id == "mode") for (int i = 0; i < 3; ++i) m.addItem (i + 1, modeName (i), true, v == i); else if (id == "len") for (int i = 0; i < kLens; ++i) m.addItem (i + 1, lenText (i), true, v == i); else if (id == "rate" || id == "dRate") for (int i = 0; i < kRates; ++i) m.addItem (i + 1, rateText (i), true, v == i);
    else if (id == "rep") for (int i : { 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 16, 20, 24, 32 }) m.addItem (i + 1, juce::String (i), true, v == i); else if (id == "dRep") for (int i = 1; i <= 16; ++i) m.addItem (i + 1, juce::String (i), true, v == i); else { m.addItem (1, "prima della parola", true, v == 0); m.addItem (2, "dopo la parola", true, v == 1); }
    juce::Component::SafePointer<Editor> sp (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal ((t.r * scaler.s).toNearestInt())), [sp, id] (int r) { if (sp && r > 0) { sp->proc.setP (id.toRawUTF8(), (float) (r - 1)); sp->layoutMode(); sp->repaintAll(); } });
}
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto q = e.position / scaler.s; if (themeR.contains (q)) { do skin::cycle(); while (skin::cur() == 8); jkit::C::sync(); layoutMode(); return; } if (presetR.contains (q)) { browser.accent = pageAcc(); browser.open(); return; } for (auto& t : toks) if (t.r.contains (q)) { const auto k = t; tokMenu (k); return; }
}
void Editor::timerCallback()
{
    ++tick; const int g0 = seen; pull(); const int rs = proc.recState(); if (seen != g0) { wave.clampView(); wave.repaint(); pattern.repaint(); drag.repaint(); repaint(); } if (proc.vi ("mode") != shownMode || proc.current() != lastPieces || rs != lastRec) { lastRec = rs; layoutMode(); }
    if (rs == 2) live.push_back (proc.recLevel()); const bool run = proc.playing.load() > 0 || proc.songPos.load() > -1e8; if (rs > 0 || run) wave.repaint(); if (run && proc.hasSel()) pattern.repaint(); if (tick % 4 == 0) { for (int i = 0; i < 5; ++i) btn[(size_t) i]->repaint(); btn[11]->setEnabled (proc.canUndo()); btn[12]->setEnabled (proc.canRedo()); }
    if (rs == 0 && ! juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown() && tick % 8 == 0) proc.mark();
    juce::uint32 sig = 7; for (auto* p : proc.getParameters()) sig = sig * 31 + (juce::uint32) juce::roundToInt (p->getValue() * 10000); sig = sig * 31 + (juce::uint32) juce::roundToInt (proc.bpm() * 100) + (juce::uint32) proc.presetName.hashCode() + (proc.bpmSeen ? 1u : 0u);
    if (sig != parSig) { parSig = sig; for (auto& s : strips) s->repaint(); for (auto& b : btn) b->repaint(); drag.repaint(); wave.repaint(); pattern.repaint(); repaint(); }
    const auto h = helpText(); if (h != lastHelp || tick == noteTill) { lastHelp = h; repaint(); }
}
void Editor::setupBrowser()
{
    addChildComponent (browser); browser.title = "Suoni pronti"; browser.hint = U ("cambiano solo l'effetto scelto: la voce, la parola e gli altri effetti restano"); auto files = [] { auto f = Processor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.jgrab"); f.sort(); return f; };
    browser.entries = [files] { std::vector<jbrowse::Entry> v; for (int i = 0; i < (int) presets().size(); ++i) { const juce::String n (presets()[(size_t) i].name); jbrowse::Entry e; e.id = i; e.group = n.contains (" | ") ? n.upToFirstOccurrenceOf (" | ", false, false) : "INIT"; e.name = n.contains (" | ") ? n.fromFirstOccurrenceOf (" | ", false, false) : "Init"; e.note = U (presets()[(size_t) i].note); v.push_back (e); }
        const auto fs = files(); for (int i = 0; i < fs.size(); ++i) { jbrowse::Entry e; e.id = 100000 + i; e.user = true; e.group = "I MIEI"; e.name = fs[i].getFileNameWithoutExtension(); e.note = "Preset tuo, in Musica / Jackpot / Grab / Preset."; v.push_back (e); } return v; };
    browser.current = [this, files] { if (proc.preset >= 0) return proc.preset; const auto fs = files(); for (int i = 0; i < fs.size(); ++i) if (fs[i].getFileNameWithoutExtension() == proc.presetName) return 100000 + i; return -1; };
    browser.load = [this] (const jbrowse::Entry& e) { if (e.user) proc.loadPresetFile (Processor::presetFolder().getChildFile (e.name + ".jgrab")); else proc.loadPreset (e.id); layoutMode(); repaintAll(); };
    browser.save = [this] { askName(); }; browser.canOverwrite = [this] { return proc.preset < 0 && Processor::presetFolder().getChildFile (proc.presetName + ".jgrab").existsAsFile(); }; browser.overwrite = [this] { proc.savePresetFile (Processor::presetFolder().getChildFile (proc.presetName + ".jgrab")); };
    browser.folder = [] { Processor::presetFolder().startAsProcess(); }; browser.remove = [] (const jbrowse::Entry& e) { Processor::presetFolder().getChildFile (e.name + ".jgrab").moveToTrash(); }; browser.onClose = [this] { repaint(); };
}
void Editor::askName()
{
    auto* w = new juce::AlertWindow ("Salva preset", "Nome del preset:", juce::MessageBoxIconType::NoIcon, this); w->addTextEditor ("name", proc.presetName); w->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey)); juce::Component::SafePointer<Editor> sp (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r) { if (sp == nullptr || r != 1) return; const auto n = juce::File::createLegalFileName (w->getTextEditorContents ("name").trim()); if (n.isNotEmpty()) { sp->proc.savePresetFile (Processor::presetFolder().getChildFile (n + ".jgrab")); sp->browser.refresh(); sp->repaint(); } }), true);
}
}
