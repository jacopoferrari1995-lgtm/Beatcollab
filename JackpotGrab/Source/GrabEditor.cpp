#include "GrabEditor.h"

namespace jgrab
{
static void panel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, const juce::String& title, const juce::String& sub)
{
    jlook::card (g, r, 14, c, true, false, false);
    g.setFont (uf (11.0f)); g.setColour (c); g.drawText (title, juce::Rectangle<float> (r.getX() + 18, r.getY() + 6, 400, 16), juce::Justification::centredLeft);
    g.setFont (mf (9.5f)); g.setColour (C::dim); g.drawText (sub, juce::Rectangle<float> (r.getRight() - 618, r.getY() + 6, 600, 16), juce::Justification::centredRight);
}
static juce::String secT (double s) { return juce::String (s, s < 1 ? 3 : 2) + " s"; }
// minimo e massimo fra due campioni: dall'indice quando sono tanti, dai campioni veri quando si e' vicini
static juce::Range<float> peaks (const Buf& b, const std::vector<float>& lo, const std::vector<float>& hi, double a, double z)
{
    const int n = b.getNumSamples(); if (z <= 0 || a >= n) return {}; const int i0 = juce::jmax (0, (int) a), i1 = juce::jlimit (i0 + 1, n, (int) std::ceil (z)); constexpr int Q = Source::Q;
    if (i1 - i0 > Q * 3) { float l = 0, h = 0; for (int k = i0 / Q; k <= (i1 - 1) / Q && k < (int) lo.size(); ++k) { l = juce::jmin (l, lo[(size_t) k]); h = juce::jmax (h, hi[(size_t) k]); } return { l, h }; }
    auto r = b.findMinMax (0, i0, i1 - i0); if (b.getNumChannels() > 1) r = r.getUnionWith (b.findMinMax (1, i0, i1 - i0)); return r;
}
static float amp (float v) { return (v < 0 ? -1.0f : 1.0f) * std::pow (juce::jmin (1.0f, std::abs (v)), 0.72f); }   // un po' ingrandita in basso: si vedono anche consonanti e fiati

// =============================================================================================== onda
float WaveView::X (double t) const { return (float) ((t - ed.proc.viewA) / juce::jmax (0.001, ed.proc.viewB - ed.proc.viewA) * getWidth()); }
double WaveView::T (float x) const { return ed.proc.viewA + x / (double) getWidth() * (ed.proc.viewB - ed.proc.viewA); }
void WaveView::clampView()
{
    auto& p = ed.proc; if (ed.src == nullptr) return; const double L = ed.src->secs(), lead = ed.clip != nullptr ? juce::jmax (0.0, ed.clip->anchor / ed.clip->sr - p.selA.load()) + 0.1 : 0.0, lo = -lead, hi = L;
    double w = juce::jlimit (0.03, hi - lo, p.viewB - p.viewA); double a = juce::jlimit (lo, juce::jmax (lo, hi - w), p.viewA); p.viewA = a; p.viewB = a + w;
}
void WaveView::zoom (double c, double k) { auto& p = ed.proc; p.viewA = c - (c - p.viewA) * k; p.viewB = c + (p.viewB - c) * k; clampView(); ed.repaintAll(); }
void WaveView::pan (double dt) { auto& p = ed.proc; p.viewA += dt; p.viewB += dt; clampView(); ed.repaintAll(); }
void WaveView::paint (juce::Graphics& g)
{
    auto& p = ed.proc; const auto b = getLocalBounds().toFloat(); const float w = b.getWidth(), h = b.getHeight(), top = 20, bot = h - 18, mid = (top + bot) / 2, half = (bot - top) / 2 - 2; const auto acc = ed.acc();
    if (p.recState() > 0)
    {
        lcd (g, b, 8, C::red); const bool wait = p.recState() == 1; const float pulse = 0.6f + 0.4f * std::sin (juce::Time::getMillisecondCounter() * 0.006f);
        if (! wait) { const int n = (int) ed.live.size(), vis = (int) (w / 4); for (int i = juce::jmax (0, n - vis); i < n; ++i) { const float x = (float) (i - juce::jmax (0, n - vis)) * 4, a = juce::jmax (0.004f, amp (ed.live[(size_t) i])) * half; g.setColour (C::red.withAlpha (0.85f)); g.fillRoundedRectangle (x + 1, mid - a, 2.6f, a * 2, 1.2f); } }
        glowText (g, wait ? U ("PRONTO: PREMI PLAY IN ABLETON") : U ("REGISTRO  ") + juce::String (p.recSecs(), 1) + " s", b.withHeight (wait ? h : 34.0f), C::red.withAlpha (wait ? pulse : 1.0f), uf (wait ? 22.0f : 14.0f), juce::Justification::centred);
        if (wait) { g.setColour (C::dim); g.setFont (mf (10.5f)); g.drawText (U ("parte da solo col play o appena arriva la voce, e si ferma quando fermi la DAW (fino a 30 secondi)"), b.withTop (h * 0.58f).withHeight (20), juce::Justification::centred); }
        return;
    }
    if (ed.src == nullptr)
    {
        lcd (g, b, 8, ed.over ? C::green : acc); glowText (g, ed.over ? U ("LASCIA QUI") : U ("PREMI REC E FAI PARTIRE LA TRACCIA"), b.withTrimmedBottom (30), ed.over ? C::green : C::text, uf (20.0f), juce::Justification::centred);
        g.setColour (C::dim); g.setFont (mf (10.5f)); g.drawText (U ("registra quello che passa su questa traccia, oppure trascina qui un file audio"), b.withTop (h * 0.55f).withHeight (20), juce::Justification::centred); return;
    }
    const auto& s = *ed.src; const double A = p.selA.load(), Z = p.selB.load(), va0 = p.viewA, vb0 = p.viewB;
    const juce::String key = juce::String (va0, 5) + "/" + juce::String (vb0, 5) + "/" + juce::String (A, 5) + "/" + juce::String (Z, 5) + "/" + juce::String (ed.seen) + "/" + juce::String (skin::cur()) + "/" + juce::String (p.vi ("mode")) + (ed.curveOn ? "c" : "") + Processor::writeCurve (p.curve (p.vi ("mode")));
    layer.draw (g, getLocalBounds(), key, [&] (juce::Graphics& q)
    {
        lcd (q, b, 8, acc);
        // griglia: battute e quarti se la registrazione ha preso il tempo, altrimenti secondi
        q.setFont (mf (9.0f));
        if (s.timed)
        {
            const double bs = 60.0 / s.bpm, px = bs / (vb0 - va0) * w; const int sub = px > 180 ? 4 : px > 14 ? 1 : 0; const double st = sub == 0 ? s.num : 1.0 / sub;
            for (double k = std::ceil ((s.ppq + va0 / bs) / st) * st; ; k += st)
            {
                const double t = (k - s.ppq) * bs; if (t > vb0) break; const bool bar = std::abs (k / s.num - std::round (k / s.num)) < 1e-6, beat = std::abs (k - std::round (k)) < 1e-6; const float x = X (t);
                q.setColour (neo::K::hi.withAlpha (bar ? 0.2f : beat ? 0.08f : 0.035f)); q.fillRect (x, top, 1.0f, bot - top);
                if (bar && k >= 0) { q.setColour (C::dim); q.drawText (juce::String ((int) std::round (k / s.num) + 1), juce::Rectangle<float> (x + 4, 3, 50, 14), juce::Justification::centredLeft); }
            }
        }
        else { const double span = vb0 - va0; const double st = span > 12 ? 2 : span > 5 ? 1 : span > 2 ? 0.5 : span > 0.6 ? 0.1 : 0.02; for (double t = std::ceil (va0 / st) * st; t < vb0; t += st) { const float x = X (t); q.setColour (neo::K::hi.withAlpha (0.06f)); q.fillRect (x, top, 1.0f, bot - top); q.setColour (C::faint); if (t >= -1e-9) q.drawText (juce::String (std::abs (t), st < 0.1 ? 2 : 1), juce::Rectangle<float> (x + 4, 3, 50, 14), juce::Justification::centredLeft); } }
        const float xa = X (A), xz = X (Z);
        q.setColour (acc.withAlpha (0.13f)); q.fillRect (juce::Rectangle<float>::leftTopRightBottom (xa, top - 2, xz, bot + 2));
        // sillabe trovate: tacche in basso
        for (auto& y : s.syl) { const float x0 = X (y.a), x1 = X (y.b); if (x1 < 0 || x0 > w) continue; const bool on = std::abs (y.a - A) < 0.004; q.setColour ((on ? acc : C::text).withAlpha (on ? 0.95f : 0.28f)); q.fillRoundedRectangle (x0 + 1, h - 12, juce::jmax (2.0f, x1 - x0 - 2), 4, 2); }
        // onda
        q.setColour (neo::K::hi.withAlpha (0.1f)); q.fillRect (0.0f, mid, w, 1.0f);
        const double spp = (vb0 - va0) * s.sr / w; juce::Path in, outp; const bool fine = spp < 4;
        auto draw = [&] (const Buf& bf, const std::vector<float>& lo, const std::vector<float>& hi, double sr0, double tOff, float x0, float x1, juce::Path& path)
        {
            const double sp = (vb0 - va0) * sr0 / w; x0 = juce::jmax (0.0f, x0); x1 = juce::jmin (w, x1); if (x1 - x0 < 0.5f) return; std::vector<juce::Point<float>> up, dn;
            for (float x = x0; x <= x1; x += 0.5f) { const double a = (va0 + x / w * (vb0 - va0) - tOff) * sr0; const auto r = peaks (bf, lo, hi, a, a + juce::jmax (1.0, sp * 0.5)); up.push_back ({ x, mid - amp (r.getEnd() * ed.zoomY) * half - 0.6f }); dn.push_back ({ x, mid - amp (r.getStart() * ed.zoomY) * half + 0.6f }); }
            if (up.size() < 2) return; path.startNewSubPath (up[0]); for (auto& v : up) path.lineTo (v); for (size_t i = dn.size(); i-- > 0;) path.lineTo (dn[i]); path.closeSubPath();
        };
        juce::ignoreUnused (fine); draw (s.b, s.lo, s.hi, s.sr, 0, 0, xa, outp); draw (s.b, s.lo, s.hi, s.sr, 0, xz, w, outp); draw (s.b, s.lo, s.hi, s.sr, 0, xa, xz, in);
        q.setColour (C::text.withAlpha (0.34f)); q.fillPath (outp);
        // l'effetto, disegnato nel punto in cui cadra'
        if (ed.clip != nullptr && ed.clip->b.getNumSamples() > 0)
        {
            const auto& c = *ed.clip; const double off = A - c.anchor / c.sr; juce::Path fx; draw (c.b, ed.cLo, ed.cHi, c.sr, off, X (off), xa, fx);
            const auto fc = ed.fxCol(); juce::ColourGradient cg (fc.withAlpha (0.12f), X (off), 0, fc.withAlpha (0.62f), juce::jmax (X (off) + 1, xa), 0, false); q.setGradientFill (cg); q.fillPath (fx); q.setColour (fc.withAlpha (0.75f)); q.strokePath (fx, juce::PathStrokeType (0.8f));
            if (xa - X (off) > 60 && xa > 0) { q.setColour (fc); q.setFont (mf (9.5f)); q.drawText (p.vi ("mode") == REVERSE ? "REVERSE" : p.vi ("mode") == STUTTER ? "STUTTER" : "DELAY", juce::Rectangle<float> (juce::jmax (4.0f, X (off) + 4), bot - 14, 80, 12), juce::Justification::centredLeft); }
        }
        bloom.make (b, 4, 3, [&] (juce::Graphics& z) { z.setColour (acc); z.fillPath (in); }); bloom.draw (q, 0.55f);
        juce::ColourGradient cg (acc.interpolatedWith (juce::Colours::white, skin::cb() ? 0.0f : 0.35f), 0, mid, acc, 0, top, false); cg.isRadial = false; q.setGradientFill (cg); q.fillPath (in);
        // cursori
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? xz : xa; if (x < -10 || x > w + 10) continue; q.setColour (acc); q.fillRect (x - 1, top - 4, 2.0f, bot - top + 8);
            juce::Path t; if (k == 0) { t.addTriangle (x - 1, top - 6, x + 13, top - 6, x - 1, top + 9); t.addTriangle (x - 1, bot + 5, x + 13, bot + 5, x - 1, bot - 10); } else { t.addTriangle (x + 1, top - 6, x - 13, top - 6, x + 1, top + 9); t.addTriangle (x + 1, bot + 5, x - 13, bot + 5, x + 1, bot - 10); } q.fillPath (t);
        }
        // curva del volume
        const auto cv = p.curve (p.vi ("mode")); const auto ar = fxArea();
        if ((ed.curveOn || ! cv.empty()) && ar.getWidth() > 8)
        {
            const Curve c = cv.empty() ? Curve { { 0.0f, 1.0f }, { 1.0f, 1.0f } } : cv; juce::Path l, f; for (size_t i = 0; i < c.size(); ++i) { const auto o = ptPos (c[i]); i ? l.lineTo (o) : l.startNewSubPath (o); } f = l; f.lineTo (ar.getRight(), ar.getY()); f.lineTo (ar.getX(), ar.getY()); f.closeSubPath();
            q.saveState(); q.reduceClipRegion (getLocalBounds()); if (ed.curveOn) { q.setColour (juce::Colours::black.withAlpha (skin::cb() ? 0.12f : 0.38f)); q.fillPath (f); } q.setColour (C::text.withAlpha (ed.curveOn ? 1.0f : 0.55f)); q.strokePath (l, juce::PathStrokeType (ed.curveOn ? 2.0f : 1.2f));
            if (ed.curveOn) for (size_t i = 0; i < c.size(); ++i) { const auto o = ptPos (c[i]); const float r = (int) i == pt ? 7.0f : 5.5f; q.setColour (neo::K::bg1); q.fillEllipse (o.x - r, o.y - r, r * 2, r * 2); q.setColour ((int) i == pt ? ed.acc() : C::text); q.drawEllipse (o.x - r, o.y - r, r * 2, r * 2, 2.2f); }
            q.restoreState();
        }
        jlook::glass (q, b, 8);
    });
    if (ed.curveOn && pt >= 0) { const auto cv = p.curve (p.vi ("mode")); if (pt < (int) cv.size()) { const auto o = ptPos (cv[(size_t) pt]); const float d = 20 * std::log10 (juce::jmax (0.001f, curveGain (cv[(size_t) pt].second))); auto r = juce::Rectangle<float> (o.x + 12, o.y - 10, 62, 18); if (r.getRight() > w) r.setX (o.x - 74); g.setColour (neo::K::bg1.withAlpha (0.85f)); g.fillRoundedRectangle (r, 4); g.setColour (C::text); g.setFont (mf (10.0f)); g.drawText (d < -50 ? juce::String ("muto") : juce::String (d, 1) + " dB", r, juce::Justification::centred); } }
    const int pl = p.playing.load(); if (pl > 0) { const double t = pl == 2 ? A + p.playPos.load() : A + p.playPos.load() - (ed.clip != nullptr ? ed.clip->anchor / ed.clip->sr : 0.0); const float x = X (t); g.setColour (C::green.withAlpha (0.25f)); g.fillRect (x - 3, top, 6.0f, bot - top); g.setColour (C::green); g.fillRect (x - 0.8f, top, 1.6f, bot - top); }
    if (ed.over) { g.setColour (C::green.withAlpha (0.25f)); g.fillRoundedRectangle (b, 8); glowText (g, "LASCIA QUI", b, C::text, uf (22.0f), juce::Justification::centred); }
}
juce::Rectangle<float> WaveView::fxArea() const
{
    if (ed.clip == nullptr || ed.clip->b.getNumSamples() == 0) return {}; const double A = ed.proc.selA.load(); const float x0 = X (A - ed.clip->anchor / ed.clip->sr), x1 = X (A);
    return juce::Rectangle<float>::leftTopRightBottom (x0, 28, x1, (float) getHeight() - 26);
}
juce::Point<float> WaveView::ptPos (std::pair<float, float> c) const { const auto a = fxArea(); return { a.getX() + c.first * a.getWidth(), a.getBottom() - c.second * a.getHeight() }; }
int WaveView::pointAt (juce::Point<float> q) const { auto c = ed.proc.curve (ed.proc.vi ("mode")); if (c.empty()) c = { { 0.0f, 1.0f }, { 1.0f, 1.0f } }; int b = -1; float m = 13; for (size_t i = 0; i < c.size(); ++i) { const float d = ptPos (c[i]).getDistanceFrom (q); if (d < m) { m = d; b = (int) i; } } return b; }
void WaveView::mouseMove (const juce::MouseEvent& e) { if (ed.src == nullptr) return; if (ed.curveOn && fxArea().expanded (12).contains (e.position)) { setMouseCursor (pointAt (e.position) >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::CrosshairCursor); return; } const float a = std::abs (e.position.x - X (ed.proc.selA)), z = std::abs (e.position.x - X (ed.proc.selB)); setMouseCursor (e.position.y < 18 ? juce::MouseCursor::DraggingHandCursor : juce::jmin (a, z) < 9 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::IBeamCursor); }
void WaveView::mouseDown (const juce::MouseEvent& e)
{
    edge = 0; moved = false; pt = -1; if (ed.src == nullptr || ed.proc.recState() > 0) return;
    if (ed.curveOn && fxArea().expanded (12).contains (e.position))
    {   // curva: prendo il punto vicino, o ne metto uno nuovo dove clicco
        const int m = ed.proc.vi ("mode"); auto c = ed.proc.curve (m); if (c.empty()) c = { { 0.0f, 1.0f }, { 1.0f, 1.0f } }; ed.proc.undo.beginNewTransaction(); int k = pointAt (e.position);
        if (k < 0) { const auto a = fxArea(); const float x = juce::jlimit (0.002f, 0.998f, (e.position.x - a.getX()) / a.getWidth()), y = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight()); k = 0; while (k < (int) c.size() && c[(size_t) k].first < x) ++k; c.insert (c.begin() + k, { x, y }); ed.proc.setCurve (m, c); }
        cv0 = c; pt = k; edge = 5; ed.repaintAll(); return;
    } const float a = std::abs (e.position.x - X (ed.proc.selA)), z = std::abs (e.position.x - X (ed.proc.selB));
    t0 = T (e.position.x); va = ed.proc.viewA; vb = ed.proc.viewB; edge = e.position.y < 18 || e.mods.isMiddleButtonDown() ? 4 : juce::jmin (a, z) < 10 ? (a < z ? 1 : 2) : 3;
}
void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (edge == 5)
    {
        auto c = cv0; const auto a = fxArea(); if (pt < 0 || pt >= (int) c.size() || a.getWidth() < 4) return; auto& q = c[(size_t) pt]; const bool end = pt == 0 || pt == (int) c.size() - 1; moved = true;
        q.second = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight()); if (! end) q.first = juce::jlimit (c[(size_t) pt - 1].first + 0.001f, c[(size_t) pt + 1].first - 0.001f, (e.position.x - a.getX()) / a.getWidth());
        ed.proc.setCurve (ed.proc.vi ("mode"), c); ed.repaintAll(); return;
    }
    if (edge == 0 || (! moved && std::abs (e.getDistanceFromDragStartX()) < 3)) return; moved = true; auto& p = ed.proc; const bool snap = ! e.mods.isShiftDown();
    if (edge == 4) { p.viewA = va; p.viewB = vb; pan (-e.getDistanceFromDragStartX() / (double) getWidth() * (vb - va)); return; }
    const double t = T (juce::jlimit (0.0f, (float) getWidth(), e.position.x));
    if (edge == 3) p.select (t0, t, snap);
    else if (edge == 1) { if (t > p.selB.load()) { edge = 2; p.select (p.selB.load(), t, snap); } else p.select (t, p.selB.load(), snap); }
    else { if (t < p.selA.load()) { edge = 1; p.select (t, p.selA.load(), snap); } else p.select (p.selA.load(), t, snap); }
    ed.repaintAll();
}
void WaveView::mouseUp (const juce::MouseEvent& e)
{
    if (edge == 3 && ! moved && ed.src != nullptr) { const double t = T (e.position.x); for (auto& y : ed.src->syl) if (t >= y.a - 0.01 && t <= y.b + 0.01) { ed.proc.select (y.a, y.b, false); break; } ed.repaintAll(); }   // un clic prende la sillaba sotto
    edge = 0; if (pt >= 0) { pt = -1; ed.repaintAll(); }
}
void WaveView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (ed.curveOn && fxArea().expanded (12).contains (e.position)) { const int m = ed.proc.vi ("mode"), k = pointAt (e.position); auto c = ed.proc.curve (m); if (k > 0 && k < (int) c.size() - 1) { c.erase (c.begin() + k); ed.proc.setCurve (m, c); pt = -1; edge = 0; ed.repaintAll(); } return; }   // doppio clic toglie il punto
    ed.fitSel();
}
void WaveView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (ed.src == nullptr) return; if (std::abs (w.deltaX) > std::abs (w.deltaY)) { pan (-w.deltaX * (ed.proc.viewB - ed.proc.viewA) * 0.8); return; }
    zoom (T (e.position.x), std::pow (0.35, (double) juce::jlimit (-0.6f, 0.6f, w.deltaY)));
}
void WaveView::mouseMagnify (const juce::MouseEvent& e, float k) { if (ed.src != nullptr && k > 0.01f) zoom (T (e.position.x), 1.0 / k); }

void Overview::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat(); if (ed.src == nullptr) { lcd (g, b, 5, ed.acc()); return; } const auto& s = *ed.src; const double L = s.secs(); auto& p = ed.proc;
    layer.draw (g, getLocalBounds(), juce::String (ed.seen) + "/" + juce::String (skin::cur()) + "/" + juce::String (p.vi ("mode")), [&] (juce::Graphics& q) { lcd (q, b, 5, ed.acc()); const float mid = b.getHeight() / 2; q.setColour (C::text.withAlpha (0.45f)); for (float x = 0; x < b.getWidth(); x += 1) { const auto r = peaks (s.b, s.lo, s.hi, x / b.getWidth() * s.b.getNumSamples(), (x + 1) / b.getWidth() * s.b.getNumSamples()); q.fillRect (x, mid - amp (r.getEnd() * ed.zoomY) * (mid - 3), 1.0f, juce::jmax (1.0f, (amp (r.getEnd() * ed.zoomY) - amp (r.getStart() * ed.zoomY)) * (mid - 3))); } });
    auto X = [&] (double t) { return (float) (juce::jlimit (0.0, 1.0, t / L) * b.getWidth()); }; g.setColour (ed.acc().withAlpha (0.45f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (X (p.selA), 2, juce::jmax (X (p.selA) + 2, X (p.selB)), b.getBottom() - 2));
    auto v = juce::Rectangle<float>::leftTopRightBottom (X (p.viewA), 1, juce::jmax (X (p.viewA) + 4, X (p.viewB)), b.getBottom() - 1); g.setColour (neo::K::hi.withAlpha (0.08f)); g.fillRect (v); g.setColour (C::text.withAlpha (0.7f)); g.drawRect (v, 1.2f);
}
void Overview::go (const juce::MouseEvent& e) { if (ed.src == nullptr) return; auto& p = ed.proc; const double w = p.viewB - p.viewA, c = e.position.x / (double) getWidth() * ed.src->secs(); p.viewA = c - w / 2; p.viewB = c + w / 2; ed.wave.clampView(); ed.repaintAll(); }

// =============================================================================================== trascina
void DragZone::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (1.5f); const bool ok = ed.clip != nullptr && ed.clip->b.getNumSamples() > 0 && ed.proc.recState() == 0; const auto c = ok ? ed.acc() : C::faint; const bool hov = isMouseOver() && ok;
    layer.draw (g, getLocalBounds(), juce::String (ed.seen) + (ok ? "k" : "n") + (hov ? "h" : "") + juce::String (skin::cur()) + "/" + juce::String (ed.proc.vi ("mode")), [&] (juce::Graphics& q)
    {
        lcd (q, b, 10, c); q.setColour (c.withAlpha (hov ? 0.16f : 0.05f)); q.fillRoundedRectangle (b, 10);
        if (ok)
        {
            const auto r = b.reduced (12, 9).withTrimmedRight (252); const auto& k = *ed.clip; const float mid = r.getCentreY(), hh = r.getHeight() / 2; const int n = k.b.getNumSamples(); juce::Path p; std::vector<juce::Point<float>> dn;
            for (float x = 0; x <= r.getWidth(); x += 1) { const auto v = peaks (k.b, ed.cLo, ed.cHi, x / r.getWidth() * n, (x + 1) / r.getWidth() * n); const juce::Point<float> u { r.getX() + x, mid - amp (v.getEnd() * ed.zoomY) * hh - 0.5f }; x == 0 ? p.startNewSubPath (u) : p.lineTo (u); dn.push_back ({ r.getX() + x, mid - amp (v.getStart() * ed.zoomY) * hh + 0.5f }); }
            for (size_t i = dn.size(); i-- > 0;) p.lineTo (dn[i]); p.closeSubPath(); q.setColour (c.withAlpha (0.9f)); q.fillPath (p);
            if (k.s.after) { const float x = r.getX() + r.getWidth() * k.anchor / (float) n; q.setColour (C::text); q.fillRect (x, r.getY(), 1.5f, r.getHeight()); }
        }
        const float dash[] = { 7, 5 }; juce::Path o, d; o.addRoundedRectangle (b.reduced (2), 9); juce::PathStrokeType (1.6f).createDashedStroke (d, o, dash, 2); q.setColour (c.withAlpha (hov ? 1.0f : 0.7f)); q.fillPath (d);
    });
    const auto t = b.withLeft (b.getRight() - 246).withTrimmedRight (10); glowText (g, ok ? U ("TRASCINA IN ABLETON") : U ("QUI ESCE LA CLIP"), t.withHeight (t.getHeight() * 0.5f).translated (0, 4), c, uf (15.5f), juce::Justification::centredBottom);
    g.setFont (mf (10.0f)); g.setColour (ok ? C::text : C::dim); juce::String s;
    if (ok) { const auto pl = ed.proc.place (*ed.clip); s = ed.proc.vi ("align") > 0 && pl.ok ? U ("lasciala all'inizio della battuta ") + juce::String (pl.bar) : U ("la fine va dove entra la voce"); if (ed.clip->s.after && ! (ed.proc.vi ("align") > 0 && pl.ok)) s = U ("dentro c'e' anche la voce"); }
    g.drawText (s, t.withTop (t.getCentreY() + 7).withHeight (15), juce::Justification::centred);
}
void DragZone::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || ed.src == nullptr || ed.proc.recState() > 0) return; dragging = true; const auto f = ed.proc.exportClip();
    juce::Component::SafePointer<DragZone> sp (this); if (! f.existsAsFile() || ! juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) sp->dragging = false; })) dragging = false;
}
void DragZone::mouseUp (const juce::MouseEvent&) { dragging = false; }

// =============================================================================================== editor
Knob* Editor::knob (const char* id, const char* label, int group, bool big, bool bip, std::function<juce::String (float)> f)
{
    auto* pr = P (id); auto k = std::make_unique<Knob> (pr, C::phos, U (label)); k->big = big; k->bipolar = bip; if (! f) f = [] (float v) { return pctT (v); }; k->text = [pr, f] { return f (pr->convertFrom0to1 (pr->getValue())); };
    k->onTouch = [this] { proc.undo.beginNewTransaction(); }; addAndMakeVisible (*k); auto* r = k.get(); knobs.push_back ({ std::move (k), group, id }); return r;
}
Editor::Editor (Processor& p) : AudioProcessorEditor (&p), proc (p)
{
    skin::init ("grab", { 0xffc9b6ff, 0xfff4d07a, 0xff8fd8d0, 0xffe98a7a }, 0xff9d7bff); C::sync(); setLookAndFeel (&lnf);
    addAndMakeVisible (wave); addAndMakeVisible (over1); addAndMakeVisible (drag);
    auto b = [&] (std::function<juce::String()> t, std::function<juce::Colour()> c, std::function<void()> k, std::function<bool()> l = {}, float fs = 11.5f) { btn.push_back (std::make_unique<Btn> (std::move (t), std::move (c), std::move (k), std::move (l), fs)); addAndMakeVisible (*btn.back()); };
    b ([] { return U ("REVERSE"); }, [] { return C::violet; }, [this] { proc.undo.beginNewTransaction(); proc.setP ("mode", 0); layoutMode(); }, [this] { return proc.vi ("mode") == REVERSE; }, 17);
    b ([] { return U ("STUTTER"); }, [] { return C::amber; }, [this] { proc.undo.beginNewTransaction(); proc.setP ("mode", 1); layoutMode(); }, [this] { return proc.vi ("mode") == STUTTER; }, 17);
    b ([] { return U ("DELAY"); }, [] { return C::green; }, [this] { proc.undo.beginNewTransaction(); proc.setP ("mode", 2); layoutMode(); }, [this] { return proc.vi ("mode") == DELAY; }, 17);
    b ([this] { return proc.recState() == 0 ? U ("\xe2\x97\x8f  REC") : proc.recState() == 1 ? U ("ANNULLA") : U ("\xe2\x96\xa0  FERMA"); }, [] { return C::red; }, [this] { live.clear(); proc.recButton(); repaintAll(); }, [] { return true; }, 17);
    b ([this] { return proc.playing.load() == 1 ? U ("\xe2\x96\xa0  STOP") : U ("\xe2\x96\xb6  PREVIEW"); }, [] { return C::green; }, [this] { proc.play (proc.playing.load() == 1 ? -1 : 1); }, [this] { return proc.playing.load() == 1; }, 15);
    b ([] { return U ("SOLO IL PEZZO"); }, [] { return C::phos; }, [this] { proc.play (proc.playing.load() == 2 ? -1 : 2); }, [this] { return proc.playing.load() == 2; }, 9.5f);
    b ([] { return U ("LOOP"); }, [] { return C::phos; }, [this] { proc.setP ("loop", proc.vi ("loop") ? 0.0f : 1.0f); }, [this] { return proc.vi ("loop") > 0; }, 9.5f);
    b ([] { return U ("\xe2\x80\xb9 SILLABA"); }, [this] { return acc(); }, [this] { stepSyl (-1); }, {}, 9.5f);
    b ([] { return U ("SILLABA \xe2\x80\xba"); }, [this] { return acc(); }, [this] { stepSyl (1); }, {}, 9.5f);
    b ([] { return U ("ZOOM SUL PEZZO"); }, [] { return C::phos; }, [this] { fitSel(); }, {}, 9.5f);
    b ([] { return U ("VEDI TUTTO"); }, [] { return C::phos; }, [this] { fitAll(); }, {}, 9.5f);
    b ([] { return U ("CURVA"); }, [] { return C::text; }, [this] { toggleCurve(); }, [this] { return curveOn; }, 9.5f);
    for (auto* t : { "PIATTA", "SALE", "SCENDE", "ONDE", "STACCA" }) { const int i = (int) btn.size() - 12; const juce::String n (t); b ([n] { return n; }, [this] { return acc(); }, [this, i] { shape (i); }, {}, 9.0f); }
    { juce::StringArray a; for (int i = 0; i < kLens; ++i) a.add (lenName (i)); segLen = std::make_unique<Segs> (P ("len"), C::violet, a); segLen->font = 13; juce::StringArray r; for (int i = 0; i < kRates; ++i) r.add (rateName (i)); segRate = std::make_unique<Segs> (P ("rate"), C::amber, r); segRate->rows = 3; segRate->font = 11; segDRate = std::make_unique<Segs> (P ("dRate"), C::green, r); segDRate->rows = 3; segDRate->font = 11; segPan = std::make_unique<Segs> (P ("panMode"), C::amber, juce::StringArray { "ALTERNA", "VIAGGIA", "FISSO" }); segPan->rows = 3; segPan->font = 9; }
    addAndMakeVisible (*segLen); addAndMakeVisible (*segRate); addAndMakeVisible (*segPan); addAndMakeVisible (*segDRate);
    auto off = [] (float v) { return v < 0.005f ? juce::String ("OFF") : pctT (v); };
    knob ("size", "SIZE", 0, true); knob ("tone", "TONE", 0, true, true, [] (float v) { return std::abs (v - 0.5f) < 0.01f ? juce::String ("PIATTO") : v < 0.5f ? U ("SCURO ") + juce::String (juce::roundToInt ((0.5f - v) * 200)) : "CHIARO " + juce::String (juce::roundToInt ((v - 0.5f) * 200)); });
    knob ("smooth", "SMOOTHNESS", 0, true); knob ("thr", "THRESHOLD", 0, true, false, [] (float v) { return v <= -59.5f ? juce::String ("OFF") : juce::String (v, 1) + " dB"; }); knob ("low", "LOW CUT", 0, true, false, [] (float v) { return v < 21 ? juce::String ("OFF") : hzT (v); });
    knob ("rep", "REPEAT", 1, true, false, [] (float v) { return juce::String (juce::roundToInt (v)) + U ("x"); }); knob ("fade", "FADE IN", 1, true, false, off);
    knob ("pan", "PAN", 1, true, true, [this] (float v) { return std::abs (v) < 0.01f ? juce::String ("CENTRO") : proc.vi ("panMode") == 2 ? (v < 0 ? "SX " : "DX ") + juce::String (juce::roundToInt (std::abs (v) * 100)) : juce::String (juce::roundToInt (v * 100)) + "%"; });
    knob ("gate", "GATE", 1, true); knob ("pitch", "PITCH", 1, true, true, [] (float v) { return std::abs (v) < 0.05f ? juce::String ("OFF") : (v > 0 ? "+" : "") + juce::String (v, 1) + " st"; }); knob ("filt", "FILTRO", 1, true, true, [] (float v) { return std::abs (v) < 0.01f ? juce::String ("OFF") : (v > 0 ? "APRE " : "CHIUDE ") + juce::String (juce::roundToInt (std::abs (v) * 100)); });
    knob ("dRep", "REPEAT", 6, true, false, [] (float v) { return juce::String (juce::roundToInt (v)) + U ("x"); }); knob ("dFb", "FEEDBACK", 6, true); knob ("dDark", "SCURISCE", 6, true, false, off); knob ("dPing", "PING PONG", 6, true, false, off); knob ("dLow", "LOW CUT", 6, true, false, [] (float v) { return v < 21 ? juce::String ("OFF") : hzT (v); });
    knob ("trRate", "RATE", 7, false, false, [] (float v) { return juce::String (rateName (juce::roundToInt (v))); }); knob ("trDepth", "DEPTH", 7);
    knob ("chDepth", "DEPTH", 3); knob ("chMix", "MIX", 3); knob ("phTone", "TONO", 4); knob ("phMix", "MIX", 4); knob ("bvSize", "SIZE", 5); knob ("bvMix", "MIX", 5); knob ("out", "OUTPUT", 2, true, true, [] (float v) { return dbT (v); });
    auto s = [&] (const char* id, const char* l) { sw.push_back (std::make_unique<Switch> (P (id), C::phos, U (l))); addAndMakeVisible (*sw.back()); };
    s ("chOn", "CORO"); s ("phOn", "TELEFONO"); s ("bvOn", "REV. VERB"); s ("after", "VOCE ATTACCATA IN FONDO"); s ("inplace", "SENTI NEL PEZZO COL PLAY"); s ("align", "PARTE DALLA BATTUTA"); s ("trOn", "TREMOLO"); s ("dRev", "PAROLE AL CONTRARIO");
    addAndMakeVisible (sizeChip); setupBrowser(); pull(); scaler.setup(); timerCallback(); startTimerHz (30);
}
void Editor::pull()
{
    const int g = proc.gen.load(); if (g == seen) return; seen = g; src = proc.source(); clip = proc.clip(); zoomY = src != nullptr ? juce::jlimit (1.0f, 8.0f, 0.9f / juce::jmax (0.01f, src->peak)) : 1.0f; cLo.clear(); cHi.clear();
    if (clip != nullptr) { const int n = clip->b.getNumSamples(), Q = Source::Q; for (int a = 0; a < n; a += Q) { const auto r = clip->b.findMinMax (0, a, juce::jmin (Q, n - a)).getUnionWith (clip->b.findMinMax (1, a, juce::jmin (Q, n - a))); cLo.push_back (r.getStart()); cHi.push_back (r.getEnd()); } }
}
void Editor::repaintAll() { wave.repaint(); over1.repaint(); drag.repaint(); repaint (scaler.map ({ 24, 612, 1132, 254 })); }
int Editor::curSyl() const { if (src == nullptr) return -1; int best = -1; const double a = proc.selA.load() + 0.004; for (size_t i = 0; i < src->syl.size(); ++i) if (src->syl[i].a <= a) best = (int) i; return best; }
void Editor::stepSyl (int d)
{
    if (src == nullptr || src->syl.empty()) return; const int i = juce::jlimit (0, (int) src->syl.size() - 1, curSyl() + d); const auto& y = src->syl[(size_t) i]; proc.select (y.a, y.b, false);
    if (y.a < proc.viewA || y.b > proc.viewB) { const double w = juce::jmax (proc.viewB - proc.viewA, (y.b - y.a) * 1.5); proc.viewA = (y.a + y.b - w) / 2; proc.viewB = proc.viewA + w; wave.clampView(); } repaintAll();
}
void Editor::fitSel() { const double a = proc.selA, b = proc.selB, m = (b - a) * 0.35; if (src == nullptr) return; proc.viewA = a - m; proc.viewB = b + m; wave.clampView(); repaintAll(); }
void Editor::fitAll() { if (src == nullptr) return; proc.viewA = -1000; proc.viewB = 1000 + src->secs(); wave.clampView(); repaintAll(); }

void Editor::toggleCurve() { curveOn = ! curveOn; if (curveOn && src != nullptr && clip != nullptr) { const double L = clip->anchor / clip->sr, a = proc.selA; proc.viewA = a - L * 1.03; proc.viewB = juce::jmax (a + L * 0.12, proc.selB.load()); wave.clampView(); } layoutMode(); }
void Editor::shape (int i)
{
    Curve c; proc.undo.beginNewTransaction(); if (i == 1) c = { { 0.0f, 0.0f }, { 0.5f, 0.4f }, { 1.0f, 1.0f } }; if (i == 2) c = { { 0.0f, 1.0f }, { 0.6f, 0.75f }, { 1.0f, 0.2f } }; if (i == 3) for (int k = 0; k <= 8; ++k) c.push_back ({ k / 8.0f, k & 1 ? 0.35f : 1.0f }); if (i == 4) c = { { 0.0f, 1.0f }, { 0.9f, 1.0f }, { 0.915f, 0.0f }, { 1.0f, 0.0f } };
    proc.setCurve (proc.vi ("mode"), c); repaintAll();
}
void Editor::layoutMode()
{
    const int m = proc.vi ("mode"); shownMode = m; auto on = [m] (int g) { return g == 2 || g == 3 || g == 4 || (g == 0 || g == 7 ? m == REVERSE : g == 1 ? m == STUTTER : g == 6 ? m == DELAY : m != REVERSE); };
    for (auto& k : knobs) k.k->setVisible (on (k.group)); segLen->setVisible (m == REVERSE); segRate->setVisible (m == STUTTER); segPan->setVisible (m == STUTTER); segDRate->setVisible (m == DELAY); sw[2]->setVisible (m != REVERSE); sw[6]->setVisible (m == REVERSE); sw[7]->setVisible (m == DELAY);
    for (size_t i = 12; i < btn.size(); ++i) btn[i]->setVisible (curveOn);
    wave.clampView(); repaint(); for (auto* c : getChildren()) c->repaint();
}
void Editor::resized()
{
    const float sc = scaler.update(); const int by = 516;
    for (int i = 0; i < 3; ++i) btn[(size_t) i]->setBounds (24 + i * 380, 84, 372, 42);
    wave.setBounds (40, 164, 1100, 284); over1.setBounds (40, 454, 1100, 40);
    btn[3]->setBounds (24, by, 170, 84); btn[4]->setBounds (202, by, 190, 52); btn[5]->setBounds (202, by + 56, 112, 28); btn[6]->setBounds (318, by + 56, 74, 28); drag.setBounds (400, by, 756, 84);
    btn[7]->setBounds (150, 139, 82, 21); btn[8]->setBounds (236, 139, 82, 21); btn[9]->setBounds (326, 139, 116, 21); btn[10]->setBounds (446, 139, 90, 21); btn[11]->setBounds (560, 139, 74, 21); for (int i = 0; i < 5; ++i) btn[(size_t) (12 + i)]->setBounds (640 + i * 68, 139, 64, 21);
    segLen->setBounds (44, 660, 330, 42); segRate->setBounds (146, 646, 250, 78); segDRate->setBounds (146, 646, 250, 78); segPan->setBounds (606, 650, 90, 70);
    auto put = [&] (const char* id, int x, int y, int w, int h) { for (auto& k : knobs) if (k.id == id) k.k->setBounds (x, y, w, h); };
    int x = 440; for (auto* id : { "size", "smooth", "tone", "thr", "low" }) { put (id, x, 638, 84, 112); x += 146; }
    put ("rep", 50, 638, 78, 108); put ("fade", 416, 638, 78, 108); put ("pan", 516, 638, 78, 108); put ("gate", 730, 638, 78, 108); put ("pitch", 856, 638, 78, 108); put ("filt", 982, 638, 78, 108);
    put ("dRep", 50, 638, 78, 108); x = 440; for (auto* id : { "dFb", "dDark", "dPing", "dLow" }) { put (id, x, 638, 78, 108); x += 122; } sw[7]->setBounds (940, 676, 200, 20);
    put ("out", 548, 752, 84, 112); const int cx[4] = { 44, 292, 650, 650 }; const char* ids[4][2] = { { "chDepth", "chMix" }, { "phTone", "phMix" }, { "bvSize", "bvMix" }, { "trRate", "trDepth" } };
    for (int i = 0; i < 4; ++i) { sw[(size_t) (i < 3 ? i : 6)]->setBounds (cx[i] + 12, 766, 110, 20); put (ids[i][0], cx[i] + 124, 770, 52, 79); put (ids[i][1], cx[i] + 182, 770, 52, 79); }
    for (int i = 3; i < 6; ++i) sw[(size_t) i]->setBounds (912, 764 + (i - 3) * 30, 226, 20);
    browser.setBounds (0, 0, W, H); sizeChip.setBounds (W - 76, H - 16, 58, 14); layoutMode(); jlook::scaleChildren (*this, sc);
}
void Editor::drawStatic (juce::Graphics& g)
{
    const auto a = acc(); const int m = proc.vi ("mode"); jlook::backdrop (g, { 0, 0, (float) W, (float) H }, a, C::phos); jlook::header (g, { 0, 0, (float) W, 72 }, "GRAB", a, U ("REVERSE  STUTTER  DELAY"), a, C::phos);
    panel (g, { 24, 134, 1132, 372 }, a, U ("LA VOCE"), curveOn ? juce::String() : U ("TRASCINA PER SCEGLIERE   CLIC = SILLABA   ROTELLA = ZOOM   SHIFT = LIBERO"));
    panel (g, { 24, 612, 1132, 254 }, a, m == REVERSE ? U ("REVERSE") : m == STUTTER ? U ("STUTTER") : U ("DELAY"), "");
    g.setFont (mf (9.0f)); g.setColour (C::dim); if (m == REVERSE) g.drawText (U ("DURATA IN BATTUTE"), juce::Rectangle<int> (46, 642, 300, 14), juce::Justification::centredLeft);
    g.setColour (neo::K::hi.withAlpha (0.05f)); for (int x : { 44, 292, 650 }) g.fillRoundedRectangle ((float) x, 756, 238, 98, 8); g.setColour (neo::K::hi.withAlpha (0.12f)); for (int x : { 44, 292, 650 }) g.drawRoundedRectangle ((float) x, 756, 238, 98, 8, 1);
}
void Editor::paint (juce::Graphics& g)
{
    skin::apply(); C::sync(); g.addTransform (juce::AffineTransform::scale (scaler.s));
    bg.draw (g, { 0, 0, W, H }, juce::String (skin::cur()) + "/" + juce::String (proc.vi ("mode")) + (curveOn ? "c" : ""), [this] (juce::Graphics& q) { drawStatic (q); });
    const auto a = acc(); lcd (g, presetR.toFloat(), 8, a); glowText (g, proc.presetName.toUpperCase(), presetR.toFloat(), a, mf (12.5f), juce::Justification::centred); g.setColour (a); g.setFont (uf (20)); g.drawText (U ("\xe2\x80\xb9"), prevR, juce::Justification::centred); g.drawText (U ("\xe2\x80\xba"), nextR, juce::Justification::centred);
    jlook::button (g, undoR.toFloat(), C::phos, false, false, "ANNULLA", uf (9.5f)); jlook::button (g, redoR.toFloat(), C::phos, false, false, "RIPETI", uf (9.5f)); skin::chipDraw (g, themeR.toFloat());
    g.setFont (mf (10.5f)); g.setColour (C::text);
    // in parole: cosa esce adesso
    const auto S = proc.settings(); const double be = S.beats(); juce::String t; auto q4 = [] (double v) { return (std::abs (v - std::round (v)) < 0.01 ? juce::String ((int) std::round (v)) : juce::String (v, 2)) + (std::abs (v - 1) < 0.01 ? " quarto" : " quarti"); };
    if (S.mode == REVERSE) t << U ("cresce per ") << lenName (S.len) << (S.len <= 2 ? " battuta" : " battute"); else t << (S.mode == STUTTER ? S.rep : S.dRep) << (S.mode == STUTTER ? U (" colpi da ") : U (" echi da ")) << rateName (S.mode == STUTTER ? S.rate : S.dRate) << ", " << q4 (be);
    t << " (" << secT (be * 60 / S.bpm) << U (") e finisce sulla voce") << (S.env.empty() ? "" : ", con la tua curva"); const juce::Rectangle<float> r (430, 617, 540, 16); g.drawText (t, r, juce::Justification::centredRight);
    g.setColour (proc.bpmSeen ? C::dim : C::red); g.drawText (juce::String (S.bpm, 1) + (proc.bpmSeen ? U (" BPM da Ableton") : U (" BPM non rilevati")), juce::Rectangle<float> (976, 617, 162, 16), juce::Justification::centredRight);
}
void Editor::mouseDown (const juce::MouseEvent& e0)
{
    const auto q = (e0.position / scaler.s).toInt(); const int n = (int) presets().size();
    if (themeR.contains (q)) { skin::cycle(); C::sync(); layoutMode(); return; } if (prevR.contains (q)) proc.loadPreset ((juce::jmax (0, proc.preset) + n - 1) % n); else if (nextR.contains (q)) proc.loadPreset ((proc.preset + 1) % n); else if (presetR.contains (q)) { browser.accent = acc(); browser.open(); return; }
    else if (undoR.contains (q)) proc.undo.undo(); else if (redoR.contains (q)) proc.undo.redo(); else return; layoutMode();
}
void Editor::timerCallback()
{
    ++tick; const int g0 = seen; pull(); if (seen != g0) { wave.clampView(); repaintAll(); } if (proc.vi ("mode") != shownMode) layoutMode();
    // i colori seguono tema e modo
    const auto a = acc(); for (auto& k : knobs) k.k->col = k.group < 2 || k.group == 6 ? a : k.group == 2 ? C::text : C::phos; segLen->col = segRate->col = segPan->col = segDRate->col = a; for (size_t i = 0; i < sw.size(); ++i) sw[i]->col = i < 3 || i == 6 ? C::phos : a;
    for (int i = 0; i < 4; ++i) { const bool on = sw[(size_t) (i < 3 ? i : 6)]->param->getValue() > 0.5f; for (auto& k : knobs) if (k.group == (i < 3 ? 3 + i : 7) && k.k->lit != on) { k.k->lit = on; k.k->repaint(); } }
    const int rs = proc.recState(); if (rs == 2) live.push_back (proc.recLevel()); if (rs > 0 || proc.playing.load() > 0) wave.repaint(); if (tick % 3 == 0) for (auto& b : btn) b->repaint();
    juce::uint32 sig = 7; for (auto* p : proc.getParameters()) sig = sig * 31 + (juce::uint32) juce::roundToInt (p->getValue() * 10000); sig = sig * 31 + (juce::uint32) juce::roundToInt (proc.bpm() * 100) + (juce::uint32) proc.presetName.hashCode() + (proc.bpmSeen ? 1u : 0u);
    if (sig != parSig) { parSig = sig; for (auto& k : knobs) k.k->repaint(); segLen->repaint(); segRate->repaint(); segPan->repaint(); segDRate->repaint(); for (auto& s : sw) s->repaint(); drag.repaint(); repaint (scaler.map ({ 24, 612, 1132, 254 })); repaint (scaler.map (presetR)); }
    static int wasRec = 0; if (rs != wasRec) { wasRec = rs; repaintAll(); }
}
void Editor::setupBrowser()
{
    addChildComponent (browser); browser.title = "Preset"; browser.hint = U ("cambiano solo l'effetto: la voce registrata e il pezzo scelto restano"); auto files = [] { auto f = Processor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.jgrab"); f.sort(); return f; };
    browser.entries = [files] { std::vector<jbrowse::Entry> v; for (int i = 0; i < (int) presets().size(); ++i) { const juce::String n (presets()[(size_t) i].name); jbrowse::Entry e; e.id = i; e.group = n.contains (" | ") ? n.upToFirstOccurrenceOf (" | ", false, false) : "INIT"; e.name = n.contains (" | ") ? n.fromFirstOccurrenceOf (" | ", false, false) : "Init"; e.note = U (presets()[(size_t) i].note); v.push_back (e); }
        const auto fs = files(); for (int i = 0; i < fs.size(); ++i) { jbrowse::Entry e; e.id = 100000 + i; e.user = true; e.group = "I MIEI"; e.name = fs[i].getFileNameWithoutExtension(); e.note = "Preset tuo, in Musica / Jackpot / Grab / Preset."; v.push_back (e); } return v; };
    browser.current = [this, files] { if (proc.preset >= 0) return proc.preset; const auto fs = files(); for (int i = 0; i < fs.size(); ++i) if (fs[i].getFileNameWithoutExtension() == proc.presetName) return 100000 + i; return -1; };
    browser.load = [this] (const jbrowse::Entry& e) { if (e.user) proc.loadPresetFile (Processor::presetFolder().getChildFile (e.name + ".jgrab")); else proc.loadPreset (e.id); layoutMode(); };
    browser.save = [this] { askName(); }; browser.canOverwrite = [this] { return proc.preset < 0 && Processor::presetFolder().getChildFile (proc.presetName + ".jgrab").existsAsFile(); }; browser.overwrite = [this] { proc.savePresetFile (Processor::presetFolder().getChildFile (proc.presetName + ".jgrab")); };
    browser.folder = [] { Processor::presetFolder().startAsProcess(); }; browser.remove = [] (const jbrowse::Entry& e) { Processor::presetFolder().getChildFile (e.name + ".jgrab").moveToTrash(); }; browser.onClose = [this] { repaint(); };
}
void Editor::askName()
{
    auto* w = new juce::AlertWindow ("Salva preset", "Nome del preset:", juce::MessageBoxIconType::NoIcon, this); w->addTextEditor ("name", proc.presetName); w->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey)); juce::Component::SafePointer<Editor> sp (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r) { if (sp == nullptr || r != 1) return; const auto n = juce::File::createLegalFileName (w->getTextEditorContents ("name").trim()); if (n.isNotEmpty()) { sp->proc.savePresetFile (Processor::presetFolder().getChildFile (n + ".jgrab")); sp->browser.refresh(); sp->repaint(); } }), true);
}
}
