// ======================================================================= FACILE: una pagina che si legge, incluso da MixEditor.cpp
static juce::String U8 (const char* s) { return juce::String::fromUTF8 (s); }
static juce::String ezPlain (const vx::Advice& A, const vx::Report& R)
{   // cosa si sente, in parole
    const auto t = A.title; const bool up = A.zone >= 0 && A.zone < vx::NZ && R.dev[A.zone] > 0;
    if (t.startsWith ("Risonanza")) return U8 ("una nota fissa che fischia su ogni parola");
    if (t.startsWith ("Sibilanti forti")) return U8 ("le S pungono");
    if (t.startsWith ("Plosive")) return U8 ("colpi d'aria su P e B");
    if (t.startsWith ("Poca compressione")) return U8 ("alcune parole spariscono, altre saltano fuori");
    if (t.startsWith ("Troppo compressa")) return U8 ("è schiacciata: togli compressione nel rack o prima di Mixology");
    if (t.startsWith ("Clipping")) return U8 ("tocca lo zero: abbassa la traccia o rifai la ripresa a \xe2\x88\x92\x36 dB");
    if (t.startsWith ("Rumore")) return U8 ("fra le frasi si sente il fondo: gate leggero, o microfono più vicino");
    static const char* a[vx::NZ] = { "rumore sotto la voce, mangia spazio all'808", "è gonfia e si impasta con cassa e 808", "suona chiusa, da stanza piccola", "suona di naso, da telefono", "è dura, stanca l'orecchio", "punge in alto", "troppo soffio in cima" };
    static const char* b[vx::NZ] = { "", "è sottile, manca il petto", "è vuota, manca il corpo", "sui telefoni sparisce", "le parole non escono dal beat", "è spenta, consonanti chiuse", "non respira in alto" };
    return A.zone >= 0 && A.zone < vx::NZ ? U8 (up ? a[A.zone] : b[A.zone]) : juce::String();
}
EasyView::EasyView (Editor& e) : ed (e) { setMouseCursor (juce::MouseCursor::NormalCursor); }
void EasyView::restart() { shown = {}; gone.clear(); issues.clear(); lu = -100; ed.proc.ana.requestReset(); ed.proc.resetMeter = true; repaint(); }
void EasyView::collect()
{
    auto& p = ed.proc; issues.clear(); if (! shown.ready) return;
    for (auto& A : shown.advice)
    {
        static const char* ok[] = { "Risonanza", "Sibilanti forti", "Plosive", "Poca compressione", "Troppo compressa", "Clipping", "Rumore" };
        bool take = A.zone >= 0; for (auto* o : ok) if (A.title.startsWith (o)) take = true;
        if (! take || gone.contains (A.key() + juce::String ((int) A.hz))) continue;
        Issue I; I.A = A; I.plan = p.planFix (A, shown); I.name = A.key(); I.say = ezPlain (A, shown); issues.push_back (I);
    }
    if (lu > -60 && ! gone.contains ("vol")) { Issue I; I.vol = true; I.plan = p.planVolume (lu, tpk); if (I.plan.what.isNotEmpty() || I.plan.why.isNotEmpty()) { I.name = "Volume"; I.say = U8 ("è a ") + juce::String (lu, 0).replace ("-", U8 ("\xe2\x88\x92")) + " LUFS" + (I.plan.rec.b > I.plan.rec.a ? U8 (", bassa per una voce davanti") : U8 (", troppo alta: ruba spazio al beat")); issues.push_back (I); } }
    std::stable_partition (issues.begin(), issues.end(), [] (const Issue& i) { return i.plan.ok; });
    if (issues.size() > 5) issues.resize (5);
}
void EasyView::tick()
{
    if (++n % 30 == 0)
    {
        auto& p = ed.proc; auto R = p.listen(); const float sec = R.ready ? R.seconds : 0.0f; prog = juce::jlimit (0.0f, 1.0f, R.seconds / kNeed);
        if (sec >= kNeed && ! p.calibrating()) { shown = R; gone.clear(); lu = p.lufsI.load(); tpk = p.tpHold.load(); }
        collect(); repaint();
    }
    else if (n % 6 == 0) repaint (amtR.getSmallestIntegerContainer().expanded (4));
}
void EasyView::fix (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) issues.size()) || ! issues[(size_t) i].plan.ok) return; const Issue I = issues[(size_t) i];
    if (I.vol) ed.proc.applyVolume (lu, tpk); else ed.proc.applyFix (I.A, shown);
    gone.add (I.vol ? juce::String ("vol") : I.A.key() + juce::String ((int) I.A.hz)); prog = 0; collect(); ed.chainChanged(); repaint();
}
void EasyView::fixAll() { for (int guard = 0; guard < 8; ++guard) { int k = -1; for (int i = 0; i < (int) issues.size(); ++i) if (issues[(size_t) i].plan.ok) { k = i; break; } if (k < 0) break; fix (k); } }
float EasyView::xOf (float f) const { return graphR.getX() + graphR.getWidth() * std::log (f / 50.0f) / std::log (16000.0f / 50.0f); }
void EasyView::paint (juce::Graphics& g)
{
    auto& p = ed.proc; hots.clear(); const float w = (float) getWidth();
    const bool cb = neo::K::theme == 9; const auto ink = kTxt, soft = kTxt.withAlpha (0.62f), okc = kGreen, bad = kAmber, low = kBlue;
    auto text = [&g] (const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { g.setFont (f); g.setColour (c); g.drawFittedText (t, r.toNearestInt(), j, 1, 0.75f); };
    auto wide = [] (const juce::Font& f, const juce::String& t) { return juce::GlyphArrangement::getStringWidth (f, t); };
    auto button = [&] (juce::Rectangle<float> r, const juce::String& t, int id, bool full)
    {
        const bool h = hover == id; g.setColour (full ? (h ? kAmber.brighter (0.2f) : kAmber) : kTxt.withAlpha (h ? 0.16f : 0.07f)); if (kFlat) g.fillRect (r); else g.fillRoundedRectangle (r, 5);
        if (! full) { g.setColour (kTxt.withAlpha (0.35f)); if (kFlat) g.drawRect (r, 1.0f); else g.drawRoundedRectangle (r.reduced (0.5f), 5, 1); }
        text (t, r.reduced (8, 0), jlook::ui (14, 2), full ? juce::Colour (0xff141210) : ink, juce::Justification::centred); hots.push_back ({ r, id });
    };
    // ---------------- la frase: cosa sto trattando e come lo voglio
    {
        static const char* st[] = { "rap", "trap melodica", "drill", "R&B o pop", "boom bap", "parlato" };
        const auto f = jlook::ui (27, 1), fb = jlook::ui (27, 2); float x = 8; const float y = 6, hh = 46;
        const juce::String pn = p.presetName; const juce::String snd = p.preset == 0 && ! pn.startsWith ("MIO") ? U8 ("così com'è") : pn.fromLastOccurrenceOf ("| ", false, false).toLowerCase();
        auto word = [&] (const juce::String& t) { const float ww = wide (f, t); text (t, { x, y, ww + 6, hh }, f, soft); x += ww + 9; };
        auto pick = [&] (const juce::String& t, int id) { const float tw = juce::jmin (420.0f, wide (fb, t)), ww = tw + 22; text (t, { x, y, tw + 6, hh }, fb, hover == id ? kAmber.brighter (0.25f) : kAmber); juce::Path v; v.addTriangle (x + tw + 8, y + 20, x + tw + 20, y + 20, x + tw + 14, y + 28); g.fillPath (v); g.setColour (kAmber.withAlpha (hover == id ? 0.9f : 0.4f)); g.fillRect (x, y + hh - 5, ww, 2.0f); hots.push_back ({ { x, y, ww, hh }, id }); x += ww + 12; };
        word (U8 ("Questa voce è")); pick (st[juce::jlimit (0, 5, juce::roundToInt (p.value ("ezStyle")))], H_STYLE); word (U8 ("e la voglio")); pick (snd, H_SOUND);
        button ({ w - 170, 12, 162, 34 }, "Apri il rack", H_RACK, false);
    }
    // ---------------- la voce contro come dovrebbe stare
    graphR = { 8, 62, w - 16, 330 }; const float my = graphR.getY() + 172, px = 11.0f;
    auto yOf = [&] (float d) { return my - juce::jlimit (-20.0f, 20.0f, d) * px; };
    g.setColour (kLcd); if (kFlat) g.fillRect (graphR); else g.fillRoundedRectangle (graphR, 8);
    {   // la striscia di quello che va bene, larga quanto la tolleranza
        juce::Path b; const int N = 160; auto tolAt = [] (float f) { float x = std::log2 (f), xs[vx::NZ]; for (int i = 0; i < vx::NZ; ++i) xs[i] = std::log2 (std::sqrt (vx::zoneEdge (i) * vx::zoneEdge (i + 1))); if (x <= xs[0]) return vx::zoneTol (0); for (int i = 0; i < vx::NZ - 1; ++i) if (x < xs[i + 1]) return juce::jmap ((x - xs[i]) / (xs[i + 1] - xs[i]), vx::zoneTol (i), vx::zoneTol (i + 1)); return vx::zoneTol (vx::NZ - 1); };
        for (int s = 0; s < 2; ++s) for (int k = 0; k <= N; ++k) { const float t = (s ? N - k : k) / (float) N, f = 50.0f * std::pow (320.0f, t), y = yOf ((s ? -1 : 1) * tolAt (f)); if (s == 0 && k == 0) b.startNewSubPath (xOf (f), y); else b.lineTo (xOf (f), y); }
        b.closeSubPath(); g.setColour (okc.withAlpha (0.13f)); g.fillPath (b);
        text (U8 ("qui dentro va bene"), { graphR.getX() + 14, my - 46, 176, 20 }, jlook::ui (13.5f, 1), okc.withAlpha (0.8f));
    }
    static const char* zn[vx::NZ] = { "rimbombo", "petto", "scatola", "naso", "presenza", "consonanti", "aria" };
    for (int z = 0; z < vx::NZ; ++z)
    {
        const float a = xOf (juce::jmax (50.0f, vx::zoneEdge (z))), b = xOf (juce::jmin (16000.0f, vx::zoneEdge (z + 1)));
        if (z > 0) { g.setColour (kTxt.withAlpha (0.08f)); g.fillRect (a, graphR.getY() + 12, 1.0f, graphR.getHeight() - 42); }
        text (zn[z], { a, graphR.getBottom() - 27, b - a, 20 }, jlook::ui (14, 1), soft, juce::Justification::centred);
    }
    if (shown.ready && shown.disp.size() > 4)
    {
        std::vector<float> dv (shown.disp.size()); for (int i = 0; i < (int) dv.size(); ++i) { float a = 0, ws = 0; for (int k = -3; k <= 3; ++k) { const int j = juce::jlimit (0, (int) dv.size() - 1, i + k); const float ww = 4.0f - std::abs (k); a += ww * (shown.disp[(size_t) j] - shown.ref[(size_t) j]); ws += ww; } dv[(size_t) i] = a / ws; }
        const auto inner = graphR.withTrimmedBottom (32); juce::Path c; bool first = true; for (size_t i = 0; i < shown.disp.size(); ++i) { const float f = shown.dispHz[i]; if (f < 50 || f > 16000) continue; const float y = yOf (dv[i]); if (first) c.startNewSubPath (xOf (f), y); else c.lineTo (xOf (f), y); first = false; }
        juce::Path fl (c); fl.lineTo (graphR.getRight(), my); fl.lineTo (graphR.getX(), my); fl.closeSubPath();
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (inner.withBottom (my).toNearestInt()); g.setColour (bad.withAlpha (0.16f)); g.fillPath (fl); }
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (inner.withTop (my).toNearestInt()); g.setColour (low.withAlpha (0.16f)); g.fillPath (fl); }
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (inner.toNearestInt()); g.setColour (ink); g.strokePath (c, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved)); }
        // i problemi scritti sul punto dove stanno
        std::vector<juce::Rectangle<float>> used;
        for (int k = 0; k < (int) issues.size(); ++k)
        {
            const auto& I = issues[(size_t) k]; if (I.vol || I.A.hz <= 0) continue; const float x = xOf (juce::jlimit (55.0f, 15000.0f, I.A.hz));
            size_t bi = 0; for (size_t i = 0; i < shown.dispHz.size(); ++i) if (std::abs (std::log (shown.dispHz[i] / I.A.hz)) < std::abs (std::log (shown.dispHz[bi] / I.A.hz))) bi = i;
            const float d = dv[bi], y = juce::jlimit (inner.getY() + 5, inner.getBottom() - 5, yOf (d)); const bool up = d >= 0; const auto col = up ? bad : low; const auto fo = jlook::ui (15, 2); const float tw = wide (fo, I.name) + 14;
            juce::Rectangle<float> r (juce::jlimit (graphR.getX() + 6, graphR.getRight() - tw - 6, x - tw / 2), up ? graphR.getY() + 10 : graphR.getBottom() - 58, tw, 22);
            for (int tr = 0; tr < 4; ++tr) { bool hit = false; for (auto& q : used) hit |= q.expanded (4, 1).intersects (r); if (! hit) break; r.translate (0, up ? 24.0f : -24.0f); } used.push_back (r);
            g.setColour (col.withAlpha (0.55f)); g.drawLine (x, up ? r.getBottom() : r.getY(), x, y, 1.2f); g.setColour (col); g.fillEllipse (x - 4, y - 4, 8, 8);
            g.setColour (kLcd.withAlpha (0.85f)); g.fillRect (r); text (I.name, r, fo, hover == k ? ink : col, juce::Justification::centred);
        }
    }
    else
    {
        text (prog > 0.02f ? U8 ("Sto ascoltando") : U8 ("Fai partire la voce, da sola o nel beat"), { graphR.getX(), my - 58, graphR.getWidth(), 34 }, jlook::ui (24, 1), ink, juce::Justification::centred);
        g.setColour (kTxt.withAlpha (0.14f)); g.fillRect (graphR.getCentreX() - 150, my + 60, 300.0f, 3.0f); g.setColour (kAmber); g.fillRect (graphR.getCentreX() - 150, my + 60, 300.0f * prog, 3.0f);
    }
    // ---------------- cosa farei / cosa ho fatto
    const float ly = graphR.getBottom() + 14, colW = 850, rowH = 50; const auto F = p.fixes(); int nOk = 0; for (auto& i : issues) nOk += i.plan.ok;
    {
        juce::String t = ! shown.ready ? U8 ("Qui sotto scrivo cosa sistemerei.") : issues.empty() ? U8 ("Niente da sistemare. Se ti piace, hai finito.") : nOk == 0 ? U8 ("Da qui in poi non è lavoro da plugin") : nOk == 1 ? U8 ("Sistemerei una cosa") : U8 ("Sistemerei ") + juce::String (nOk) + " cose";
        if (shown.ready && prog < 1.0f && ! F.empty()) t << U8 ("  (sto riascoltando)");
        text (t, { 8, ly, 480, 30 }, jlook::ui (19, 2), ink);
        const auto cf = jlook::ui (14, 1); text (U8 ("al massimo"), { colW - 372, ly, 90, 30 }, cf, soft, juce::Justification::centredRight);
        for (int c = 1; c <= 4; ++c) { juce::Rectangle<float> r (colW - 274 + (c - 1) * 30.0f, ly + 3, 28, 24); const bool on = juce::roundToInt (p.value ("ezCap")) == c; if (on) { g.setColour (kAmber.withAlpha (0.22f)); g.fillRect (r); } text (juce::String (c), r, jlook::ui (15, 2), on ? kAmber : hover == H_CAP + c ? ink : soft, juce::Justification::centred); hots.push_back ({ r, H_CAP + c }); }
        text ("dB", { colW - 152, ly, 26, 30 }, cf, soft); if (nOk > 1) button ({ colW - 114, ly, 122, 30 }, "Correggi tutto", H_ALL, true);
    }
    for (int k = 0; k < (int) issues.size(); ++k)
    {
        const auto& I = issues[(size_t) k]; juce::Rectangle<float> r (8, ly + 38 + k * rowH, colW, rowH - 6);
        if (hover == k || hover == H_FIX + k) { g.setColour (kTxt.withAlpha (0.05f)); g.fillRect (r); } hots.push_back ({ r, k }); g.setColour (kTxt.withAlpha (0.12f)); g.fillRect (r.getX(), r.getBottom() + 2, r.getWidth(), 1.0f);
        text (I.name, { r.getX() + 4, r.getY(), 210, r.getHeight() }, jlook::ui (17, 2), I.plan.ok ? ink : soft); text (I.say, { r.getX() + 218, r.getY() + (I.plan.what.isEmpty() && I.plan.why.isEmpty() ? 0 : 3), 500, I.plan.what.isEmpty() && I.plan.why.isEmpty() ? r.getHeight() : 20 }, jlook::ui (15, 1), soft);
        if (I.plan.what.isNotEmpty() || I.plan.why.isNotEmpty()) text (I.plan.ok ? I.plan.what : I.plan.why, { r.getX() + 218, r.getY() + 22, 500, 20 }, jlook::ui (15, 2), I.plan.ok ? kAmber : soft);
        if (I.plan.ok) button ({ r.getRight() - 114, r.getY() + 7, 114, 30 }, "Correggi", H_FIX + k, false);
    }
    {
        const float x = colW + 44, ww = w - x - 8; text (F.empty() ? U8 ("Le correzioni fatte finiscono qui") : U8 ("Ho corretto"), { x, ly, ww, 30 }, jlook::ui (19, 2), F.empty() ? soft.withAlpha (0.45f) : ink);
        for (int k = 0; k < juce::jmin (7, (int) F.size()); ++k) { juce::Rectangle<float> r (x, ly + 38 + k * 34.0f, ww, 30); text (p.fixText (F[(size_t) k]), r.withTrimmedRight (74), jlook::ui (15.5f, 1), ink); button ({ r.getRight() - 64, r.getY() + 3, 64, 24 }, "Togli", H_UNDO + k, false); }
    }
    // ---------------- quanto: dalla voce com'era alla voce finita
    amtR = { 8, (float) getHeight() - 62, w - 16, 54 };
    {
        const float a = p.value ("amt"), x = amtR.getX() + amtR.getWidth() * a; g.setColour (kLcd); if (kFlat) g.fillRect (amtR); else g.fillRoundedRectangle (amtR, 8);
        { juce::Graphics::ScopedSaveState ss (g); juce::Path c; c.addRoundedRectangle (amtR, kFlat ? 0.0f : 8.0f); g.reduceClipRegion (c); g.setColour (kAmber.withAlpha (cb ? 0.4f : 0.24f)); g.fillRect (amtR.withRight (x)); }
        g.setColour (kAmber); g.fillRect (juce::jlimit (amtR.getX(), amtR.getRight() - 4, x - 2), amtR.getY(), 4.0f, amtR.getHeight());
        text (U8 ("com'era"), amtR.reduced (18, 0), jlook::ui (18, 1), ink); text ("finita", amtR.reduced (18, 0), jlook::ui (18, 1), ink, juce::Justification::centredRight);
        text (a < 0.005f ? U8 ("la voce passa intatta") : juce::String (juce::roundToInt (a * 100)) + " % del lavoro", amtR, jlook::ui (18, 2), ink, juce::Justification::centred);
    }
}
int EasyView::hitAt (juce::Point<float> q) const { for (int i = (int) hots.size(); --i >= 0;) if (hots[(size_t) i].r.contains (q)) return hots[(size_t) i].id; return -1; }
void EasyView::mouseMove (const juce::MouseEvent& e) { const int h = hitAt (e.position); setMouseCursor (h >= 100 || amtR.contains (e.position) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (h != hover) { hover = h; repaint(); } }
void EasyView::mouseExit (const juce::MouseEvent&) { hover = -1; repaint(); }
void EasyView::setAmt (float x) { ed.P ("amt")->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (x - amtR.getX()) / juce::jmax (1.0f, amtR.getWidth()))); repaint(); }
void EasyView::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return; dragAmt = amtR.contains (e.position); if (dragAmt) { ed.P ("amt")->beginChangeGesture(); setAmt (e.position.x); return; }
    const int h = hitAt (e.position); auto& p = ed.proc; juce::Component::SafePointer<EasyView> sp (this);
    auto at = [&] { for (auto& q : hots) if (q.id == h) return localAreaToGlobal (q.r.toNearestInt()); return getScreenBounds(); };
    if (h == H_RACK) { ed.setEasyMode (false); return; }
    if (h == H_ALL) { fixAll(); return; }
    if (h > H_CAP && h <= H_CAP + 4) { p.setP ("ezCap", (float) (h - H_CAP)); collect(); repaint(); return; }
    if (h >= H_UNDO && h < H_UNDO + 40) { p.removeFix (h - H_UNDO); prog = 0; collect(); ed.chainChanged(); repaint(); return; }
    if (h >= H_FIX && h < H_FIX + 40) { fix (h - H_FIX); return; }
    if (h == H_STYLE)
    {
        juce::PopupMenu m; m.setLookAndFeel (&ed.lnf); static const char* st[] = { "Rap", "Trap melodica", "Drill", "R&B o pop", "Boom bap", "Parlato" }; for (int i = 0; i < 6; ++i) m.addItem (i + 1, st[i], true, juce::roundToInt (p.value ("ezStyle")) == i);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (at()), [sp] (int r) { if (sp && r > 0) { sp->ed.proc.setP ("ezStyle", (float) (r - 1)); sp->restart(); } }); return;
    }
    if (h == H_SOUND)
    {
        juce::PopupMenu m; m.setLookAndFeel (&ed.lnf); m.addItem (1, U8 ("Così com'è: solo le correzioni"), true, p.preset == 0); m.addSeparator(); const auto& P = factoryPresets();
        for (int i = 0; i < (int) P.size(); ++i) if (P[(size_t) i].cat == "VOCE") m.addItem (i + 1, P[(size_t) i].name.fromLastOccurrenceOf ("| ", false, false) + "   (" + P[(size_t) i].name.upToFirstOccurrenceOf (" |", false, false) + ")", true, p.preset == i);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (at()), [sp] (int r) { if (sp && r > 0) { sp->ed.proc.loadPreset (r - 1); sp->ed.graph.sel = sp->ed.graph.popBand = -1; sp->ed.graph.updatePop(); sp->restart(); sp->ed.chainChanged(); } });
    }
}
void EasyView::mouseDrag (const juce::MouseEvent& e) { if (dragAmt) setAmt (e.position.x); }
void EasyView::mouseUp (const juce::MouseEvent&) { if (dragAmt) ed.P ("amt")->endChangeGesture(); dragAmt = false; }
void EasyView::mouseDoubleClick (const juce::MouseEvent& e) { if (amtR.contains (e.position)) { ed.P ("amt")->setValueNotifyingHost (1.0f); repaint(); } }
void Editor::setEasyMode (bool b)
{
    if (b) openEq (false); proc.setEasy (b); easy.setVisible (b); for (auto* c : std::initializer_list<juce::Component*> { &rackView, &nav, &loud, &imager, &backBtn }) c->setVisible (! b);
    if (b) { easy.restart(); } else { rack.signature.clear(); rack.rebuild(); } browser.toFront (false); modBrowser.toFront (false); repaint();
}
void BackBtn::paint (juce::Graphics& g) { pill (g, getLocalBounds().toFloat().reduced (1), "Torna a FACILE", isMouseOver(), kAmber, 11.0f); }
void BackBtn::mouseUp (const juce::MouseEvent&) { ed.setEasyMode (true); }
