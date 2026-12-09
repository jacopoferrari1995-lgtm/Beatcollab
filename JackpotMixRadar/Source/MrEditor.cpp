// JACKPOT MIX RADAR: grafica scura come FX e Master.
// RADAR: tracce collegate, i loro spettri sovrapposti, le battute con i problemi, la lista "chi e dove" con cosa fare.
// SENSORE: il ruolo della traccia e lo stato del collegamento.
#include "MrEditor.h"

namespace mr
{
using namespace neo;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static void panel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour edge, bool display = false)
{
    if (skin::cur() != 3) { jlook::softShadow (g, r, 14); jlook::card (g, r, 14, edge, true, false, false); if (display) { g.setColour (K::lo.withAlpha (skin::light() ? 0.06f : 0.25f)); g.fillRoundedRectangle (r.reduced (6), 10); } return; }
    const float rad = 16;
    g.setColour (K::lo.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    juce::ColourGradient bgc (display ? K::disp0 : K::panel0, 0, r.getY(), display ? K::disp1 : K::panel1, 0, r.getBottom(), false); g.setGradientFill (bgc); g.fillRoundedRectangle (r, rad);
    juce::ColourGradient tint (edge.withAlpha (0.10f), 0, r.getY(), edge.withAlpha (0.0f), 0, r.getY() + juce::jmin (140.0f, r.getHeight()), false); g.setGradientFill (tint); g.fillRoundedRectangle (r, rad);
    g.setColour (K::hi.withAlpha (0.07f)); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static void title (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Colour c)
{ g.setFont (cap (9.5f)); g.setColour (c); g.drawText (t, juce::Rectangle<float> (r.getX() + 18, r.getY() + 12, 400, 14), juce::Justification::centredLeft); }
juce::Colour Editor::roleCol (int r)
{
    switch (r) { case KICK: return K::amber; case BASS: return K::red; case VOICE: return K::pink; case MELODY: return K::cyan; case PAD: return K::violet; case HATS: return K::mint; case FXR: return K::blue; default: return K::sub; }
}
static juce::Colour typeCol (int t) { static const juce::Colour* c[kTypes] = { &K::amber, &K::pink, &K::red, &K::violet, &K::cyan, &K::mint }; return *c[juce::jlimit (0, kTypes - 1, t)]; }

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    skin::init ("mixradar", { 0xffe58aa0, 0xffb9a6e0, 0xffe9a260, 0xffa8bea0 }, 0xff3ee8ff);
    for (auto& r : smB) for (auto& x : r) x = -120; for (auto& x : smM) x = -120;
    addAndMakeVisible (sizeChip);
    scaler.setup();
    startTimerHz (20);
}
void Editor::resized()
{
    const float s = scaler.update();
    modeR[0] = { 760, 18, 130, 34 }; modeR[1] = { 896, 18, 130, 34 };
    for (int r = 0; r < kRoles; ++r) roleR[r] = { 48.0f + (r % 4) * 268, 214.0f + (r / 4) * 64, 256, 54 };
    clearR = { 1036, 18, 120, 34 }; themeR = { 636, 21, 110, 28 };
    viewR[0] = { 340, 21, 136, 28 }; viewR[1] = { 482, 21, 140, 28 };
    for (int r = 0; r < kRefs; ++r) refR[r] = { 800.0f + (r % 4) * 88, 754.0f + (r / 4) * 26, 84, 22 };
    trackR = { 800, 808, 168, 24 }; loadR = { 972, 808, 56, 24 }; abR = { 1032, 808, 58, 24 }; monoR = { 1094, 808, 58, 24 };
    spanR[0] = { 562, 84, 96, 18 }; spanR[1] = { 662, 84, 108, 18 };
    timeR = { 60, 632, 700, 58 };
    for (int f = 0; f < NF; ++f) fasciaR[f] = { 40.0f + f * 106, 416, 100, 170 };
    chartR = { 70, 112, 696, 236 };
    sizeChip.setBounds (W - 76, H - 18, 58, 15);
    lv.layout ({ 796, 76, 360, 636 });
    bg = {};
    jlook::scaleChildren (*this, s);
}
void Editor::paintStatic (juce::Graphics& g)
{
    if (skin::cur() != 3)
    {
        jlook::backdrop (g, { 0, 0, (float) W, (float) H }, K::cyan, K::amber);
        jlook::header (g, { 0, 0, (float) W, 66 }, "MIX", K::cyan, "RADAR", K::amber, K::pink);
    }
    else
    {
    juce::ColourGradient base (K::bg1, 0, 0, K::bg0, 0, (float) H, false); g.setGradientFill (base); g.fillAll();
    for (int i = 0; i < 3; ++i) { const float r = 6.0f + i * 6; g.setColour (K::cyan.withAlpha (0.8f - i * 0.2f)); g.drawEllipse (36 - r, 34 - r, r * 2, r * 2, 1.6f); }
    g.setColour (K::amber); g.fillEllipse (41, 25, 5, 5); g.setColour (K::pink); g.fillEllipse (27, 38, 5, 5);
    g.setFont (num (15.0f)); g.setColour (K::ink); g.drawText ("JACKPOT", juce::Rectangle<float> (62, 18, 100, 20), juce::Justification::centredLeft);
    g.setFont (big (15.0f)); g.setColour (K::sub); g.drawText ("MIX RADAR", juce::Rectangle<float> (139, 18, 160, 20), juce::Justification::centredLeft);
    g.setFont (cap (7.5f)); g.setColour (K::faint); g.drawText (U ("CHI CREA IL PROBLEMA, E IN QUALE BATTUTA"), juce::Rectangle<float> (62, 38, 300, 12), juce::Justification::centredLeft);
    }
    if (proc.radar() && view == 0)
    {
        panel (g, { 24, 76, 760, 300 }, K::cyan, true); title (g, { 24, 76, 760, 300 }, "EQUILIBRIO TONALE", K::cyan);
        panel (g, { 24, 388, 760, 208 }, K::amber); title (g, { 24, 388, 760, 208 }, "ENERGIA NELLE FASCE", K::amber);
        panel (g, { 24, 608, 760, 104 }, K::mint, true); title (g, { 24, 608, 760, 104 }, U ("IL BRANO, BATTUTA PER BATTUTA"), K::mint);
        panel (g, { 796, 76, 360, 636 }, K::red); title (g, { 796, 76, 360, 636 }, "CONSIGLI", K::red);
        panel (g, { 24, 724, 1132, 124 }, K::violet); title (g, { 24, 724, 1132, 124 }, "MASTER", K::violet);
    }
    else if (proc.radar())
    {
        panel (g, { 24, 76, 300, 636 }, K::cyan); title (g, { 24, 76, 300, 636 }, "TRACCE COLLEGATE", K::cyan);
        panel (g, { 336, 76, 500, 340 }, K::cyan, true); title (g, { 336, 76, 500, 340 }, "SPETTRI SOVRAPPOSTI", K::cyan);
        panel (g, { 336, 428, 500, 284 }, K::amber, true); title (g, { 336, 428, 500, 284 }, "BATTUTE CON PROBLEMI", K::amber);
        panel (g, { 848, 76, 308, 636 }, K::red); title (g, { 848, 76, 308, 636 }, "PROBLEMI: CHI E DOVE", K::red);
        panel (g, { 24, 724, 1132, 124 }, K::violet); title (g, { 24, 724, 1132, 124 }, "MASTER", K::violet);
    }
    else
    {
        panel (g, { 24, 76, 1132, 104 }, K::cyan); title (g, { 24, 76, 1132, 104 }, "SENSORE", K::cyan);
        panel (g, { 24, 192, 1132, 150 }, K::amber); title (g, { 24, 192, 1132, 150 }, "CHE COSA C'E' SU QUESTA TRACCIA", K::amber);
        panel (g, { 24, 354, 1132, 494 }, K::violet, true); title (g, { 24, 354, 1132, 494 }, "QUELLO CHE MANDA AL RADAR", K::violet);
    }
}
void Editor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scaler.s));
    const float sc = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int mode = proc.radar() ? 1 + view : 0;
    if (bg.isNull() || std::abs (bgScale - sc) > 0.01f || bgMode != mode || bgTheme != skin::cur())
    { bgTheme = skin::cur(); bgScale = sc; bgMode = mode; bg = juce::Image (juce::Image::RGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), false); juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (sc)); paintStatic (ig); }
    { g.saveState(); g.addTransform (juce::AffineTransform::scale (1.0f / sc)); g.drawImageAt (bg, 0, 0); g.restoreState(); }
    skin::chipDraw (g, themeR, hoverTheme);
    chip (g, modeR[0], "SENSORE (TRACCIA)", mode == 0, K::cyan, 8.5f); chip (g, modeR[1], "RADAR (MASTER)", mode > 0, K::amber, 8.5f);
    if (mode > 0)
    {
        int n = 0; for (int i = 0; i < MAXS; ++i) n += hub().s[i].alive();
        chip (g, viewR[0], U ("ANALISI MASTER"), view == 0, K::cyan, 8.5f); chip (g, viewR[1], "TRACCE (" + juce::String (n) + ")", view == 1, K::amber, 8.5f);
    }
    if (mode == 1) paintMaster (g); else if (mode == 2) paintRadar (g); else paintSensor (g);
    if (dragOver)
    {
        g.setColour (K::bg0.withAlpha (0.8f)); g.fillRect (0, 0, W, H);
        g.setColour (K::amber); g.drawRoundedRectangle (juce::Rectangle<float> (40, 90, W - 80, H - 130), 18, 2.0f);
        g.setFont (f (18.0f, 1)); g.drawText (U ("Rilascia: diventa la traccia di riferimento"), juce::Rectangle<float> (0, H / 2 - 30, W, 30), juce::Justification::centred);
        g.setFont (f (11.0f)); g.setColour (K::sub); g.drawText (U ("Mix Radar la analizza e confronta il tuo master con lei: fasce, stereo, punch, loudness. Con A/B la ascolti allo stesso volume."), juce::Rectangle<float> (0, H / 2 + 6, W, 20), juce::Justification::centred);
    }
}
void Editor::paintSensor (juce::Graphics& g)
{
    const bool rOk = radarAlive();
    g.setFont (f (14.0f, 1)); g.setColour (K::ink);
    g.drawText (proc.trackName.isNotEmpty() ? proc.trackName : U ("(nome della traccia non ricevuto)"), juce::Rectangle<float> (44, 104, 600, 20), juce::Justification::centredLeft);
    g.setFont (f (10.5f)); g.setColour (rOk ? K::mint : K::red);
    g.drawText (rOk ? U ("collegato al RADAR: questa traccia compare nella lista") : U ("nessun RADAR: metti una copia di Mix Radar sul Master e scegli RADAR"), juce::Rectangle<float> (44, 128, 700, 16), juce::Justification::centredLeft);
    g.setFont (f (9.5f)); g.setColour (K::faint);
    g.drawText (U ("Il sensore non cambia il suono. Copie tutte dello stesso tipo (tutte AU o tutte VST3)."), juce::Rectangle<float> (44, 148, 700, 14), juce::Justification::centredLeft);
    const int role = juce::roundToInt (proc.v ("role"));
    for (int r = 0; r < kRoles; ++r)
    {
        const auto c = roleCol (r); const bool on = r == role; auto rr = roleR[r];
        g.setColour (on ? c.withAlpha (0.18f) : K::lo.withAlpha (0.25f)); g.fillRoundedRectangle (rr, 10);
        g.setColour (on ? c : K::hi.withAlpha (0.1f)); g.drawRoundedRectangle (rr.reduced (0.5f), 10, on ? 1.6f : 1.0f);
        g.setFont (f (13.0f, 1)); g.setColour (on ? K::ink : K::sub); g.drawText (roleName (r), rr, juce::Justification::centred);
    }
    auto sp = juce::Rectangle<float> (60, 400, 1076, 400);
    auto xOf = [&] (int b) { return sp.getX() + sp.getWidth() * b / (NB - 1); };
    auto yOf = [&] (float db) { return sp.getBottom() - sp.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 84) / 78); };
    for (int b = 0; b < NB; b += 3) { g.setColour (K::hi.withAlpha (0.05f)); g.fillRect (xOf (b), sp.getY(), 1.0f, sp.getHeight()); g.setFont (num (8.5f)); g.setColour (K::faint); const float hz = bandHz (b); g.drawText (hz >= 1000 ? juce::String (hz / 1000, 1) + "k" : juce::String ((int) hz), juce::Rectangle<float> (xOf (b) - 20, sp.getBottom() + 4, 40, 11), juce::Justification::centred); }
    juce::Path p; for (int b = 0; b < NB; ++b) { const float y = yOf (smM[b]); if (b == 0) p.startNewSubPath (xOf (b), y); else p.lineTo (xOf (b), y); }
    juce::Path fl = p; fl.lineTo (sp.getRight(), sp.getBottom()); fl.lineTo (sp.getX(), sp.getBottom()); fl.closeSubPath();
    const auto c = roleCol (role); g.setColour (c.withAlpha (0.2f)); g.fillPath (fl); g.setColour (c); g.strokePath (p, juce::PathStrokeType (2.0f));
}
static juce::Colour fasciaCol (int f) { static const juce::Colour* c[NF] = { &K::red, &K::amber, &K::violet, &K::blue, &K::pink, &K::cyan, &K::mint }; return *c[juce::jlimit (0, NF - 1, f)]; }
void Editor::paintMaster (juce::Graphics& g)
{
    chip (g, clearR, "AZZERA", false, K::red, 8.5f);
    const auto& R = proc.rep; const int ref = juce::roundToInt (proc.v ("ref")), solo = proc.soloNow();
    const int rs = proc.refState.load(); const bool trackOn = proc.useTrack.load() && rs == 2;
    auto tolOf = [&] (int f) { return R.ready ? R.tol[f] : refTol (f); };
    // ---------------- equilibrio tonale: la curva del mix e la fascia del riferimento
    auto cr = chartR; const float lo = -18, hi = 18;
    auto xOf = [&] (float hz) { return cr.getX() + cr.getWidth() * std::log (hz / 25.0f) / std::log (18000.0f / 25.0f); };
    auto yOf = [&] (float db) { return cr.getBottom() - cr.getHeight() * juce::jlimit (0.0f, 1.0f, (db - lo) / (hi - lo)); };
    g.setFont (cap (7.5f)); g.setColour (trackOn ? K::amber : K::cyan);
    g.drawText (U ("RIFERIMENTO: ") + (R.ready ? R.refLabel : (trackOn ? juce::String ("TRACCIA") : juce::String (refName (ref)))), juce::Rectangle<float> (200, 88, 354, 12), juce::Justification::centredRight);
    const int sp = juce::roundToInt (proc.v ("span"));
    chip (g, spanR[0], U ("ULTIMI SECONDI"), sp == 0, K::cyan, 6.5f); chip (g, spanR[1], U ("TUTTO IL BRANO"), sp == 1, K::cyan, 6.5f);
    for (int f = 0; f < NF; ++f)
    {
        const float x0 = xOf (juce::jmax (25.0f, fasciaEdge (f))), x1 = xOf (juce::jmin (18000.0f, fasciaEdge (f + 1)));
        const bool on = solo == f + 1;
        g.setColour (on ? fasciaCol (f).withAlpha (0.16f) : (f % 2 ? K::hi.withAlpha (0.025f) : juce::Colours::transparentBlack)); g.fillRect (x0, cr.getY(), x1 - x0, cr.getHeight());
        g.setFont (cap (7.0f)); g.setColour (fasciaCol (f).withAlpha (on ? 1.0f : 0.75f)); g.drawText (fasciaName (f), juce::Rectangle<float> (x0, cr.getY() + 2, x1 - x0, 10), juce::Justification::centred);
    }
    for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    { g.setFont (num (8.0f)); g.setColour (K::faint); g.drawText (hz >= 1000 ? juce::String ((int) (hz / 1000)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (xOf (hz) - 18, cr.getBottom() + 3, 36, 10), juce::Justification::centred); }
    for (int db = -12; db <= 12; db += 6) { g.setColour (K::hi.withAlpha (db == 0 ? 0.08f : 0.035f)); g.drawHorizontalLine ((int) yOf ((float) db), cr.getX(), cr.getRight()); g.setFont (num (7.5f)); g.setColour (K::faint); g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (cr.getX() - 32, yOf ((float) db) - 5, 28, 10), juce::Justification::centredRight); }
    if (R.ready && ! R.dispHz.empty())
    {
        juce::Path band, line; const size_t N = R.dispHz.size();
        auto tolAt = [&] (float hz) { for (int f = 0; f < NF; ++f) if (hz < fasciaEdge (f + 1)) return R.tol[f]; return R.tol[NF - 1]; };
        const auto rcol = R.track ? K::amber : K::mint;
        for (size_t i = 0; i < N; ++i) { const float x = xOf (R.dispHz[i]), y = yOf (R.ref[i] + tolAt (R.dispHz[i])); if (i == 0) band.startNewSubPath (x, y); else band.lineTo (x, y); }
        for (size_t i = N; i-- > 0;) band.lineTo (xOf (R.dispHz[i]), yOf (R.ref[i] - tolAt (R.dispHz[i])));
        band.closeSubPath(); g.setColour (rcol.withAlpha (0.10f)); g.fillPath (band);
        for (size_t i = 0; i < N; ++i) { const float x = xOf (R.dispHz[i]), y = yOf (R.ref[i]); if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y); }
        { juce::Path d; const float dl[] = { 4, 4 }; juce::PathStrokeType (1.0f).createDashedStroke (d, line, dl, 2); g.setColour (rcol.withAlpha (0.6f)); g.fillPath (d); }
        for (size_t i = 1; i < N; ++i)
        {
            const float d = R.disp[i] - R.ref[i], t = tolAt (R.dispHz[i]);
            const auto c = std::abs (d) <= t ? K::ink : (d > 0 ? K::red : K::blue);
            g.setColour (c.withAlpha (0.95f)); g.drawLine (xOf (R.dispHz[i - 1]), yOf (R.disp[i - 1]), xOf (R.dispHz[i]), yOf (R.disp[i]), 2.2f);
        }
        for (auto& rr : R.res) { const float x = xOf (rr.first); float y = cr.getY() + 14; for (size_t i = 0; i < N; ++i) if (R.dispHz[i] >= rr.first) { y = yOf (R.disp[i]); break; } g.setColour (K::amber); g.drawEllipse (x - 6, y - 6, 12, 12, 1.6f); g.setFont (num (8.0f)); g.drawText (juce::String (rr.first >= 1000 ? juce::String (rr.first / 1000, 1) + "k" : juce::String ((int) rr.first)), juce::Rectangle<float> (x - 20, y - 20, 40, 10), juce::Justification::centred); }
        if (selHz > 0)
        {   // il punto del consiglio selezionato
            const float x = xOf (juce::jlimit (25.0f, 18000.0f, selHz));
            g.setColour (K::amber.withAlpha (0.8f)); for (float y = cr.getY() + 14; y < cr.getBottom(); y += 6) g.fillRect (x - 0.5f, y, 1.0f, 3.0f);
            g.setFont (num (8.0f)); g.drawText (selHz >= 1000 ? juce::String (selHz / 1000, 1) + " kHz" : juce::String (juce::roundToInt (selHz)) + " Hz", juce::Rectangle<float> (x + 4, cr.getBottom() - 14, 60, 10), juce::Justification::centredLeft);
        }
    }
    else
    {
        g.setFont (f (12.0f)); g.setColour (K::sub);
        g.drawText (proc.playing.load() || proc.scan.seconds() > 0 ? U ("Ascolto in corso: servono un paio di secondi di musica...") : U ("Fai partire il pezzo: Mix Radar sul Master ascolta tutto il mix, anche senza sensori."), cr, juce::Justification::centred);
    }
    g.setFont (f (8.5f)); g.setColour (K::faint);
    g.drawText (trackOn ? U ("tratteggio e fascia gialla: la tua traccia di riferimento  -  bianco: dentro  -  rosso: troppo  -  blu: poco  -  cerchi: risonanze  -  clic su una zona: la ascolti da sola")
                        : U ("tratteggio e fascia verde: il riferimento del genere  -  bianco: dentro  -  rosso: troppo  -  blu: poco  -  cerchi: risonanze  -  clic su una zona: la ascolti da sola"), juce::Rectangle<float> (40, 362, 740, 12), juce::Justification::centredLeft);
    // ---------------- fasce
    for (int fa = 0; fa < NF; ++fa)
    {
        const auto r = fasciaR[fa]; const auto c = fasciaCol (fa); const bool on = solo == fa + 1;
        g.setColour (on ? c.withAlpha (0.16f) : K::lo.withAlpha (0.25f)); g.fillRoundedRectangle (r, 8);
        g.setColour (on ? c : K::hi.withAlpha (0.08f)); g.drawRoundedRectangle (r.reduced (0.5f), 8, on ? 1.6f : 1.0f);
        g.setFont (f (11.5f, 1)); g.setColour (c); g.drawText (fasciaName (fa), juce::Rectangle<float> (r.getX(), r.getY() + 6, r.getWidth(), 16), juce::Justification::centred);
        g.setFont (num (8.0f)); g.setColour (K::faint); g.drawText (fasciaRange (fa), juce::Rectangle<float> (r.getX(), r.getY() + 22, r.getWidth(), 11), juce::Justification::centred);
        auto m = juce::Rectangle<float> (r.getCentreX() - 9, r.getY() + 40, 18, 74); const float tol = tolOf (fa), sc = m.getHeight() / 16;
        g.setColour (K::hi.withAlpha (0.05f)); g.fillRoundedRectangle (m, 4);
        g.setColour ((R.track ? K::amber : K::mint).withAlpha (0.16f)); g.fillRect (m.getX(), m.getCentreY() - tol * sc, m.getWidth(), tol * 2 * sc);
        g.setColour (K::hi.withAlpha (0.3f)); g.fillRect (m.getX() - 3, m.getCentreY(), m.getWidth() + 6, 1.0f);
        if (R.ready)
        {
            const float d = juce::jlimit (-8.0f, 8.0f, R.dev[fa]); const bool ok = std::abs (R.dev[fa]) <= tol;
            const auto col = ok ? K::mint : (R.dev[fa] > 0 ? K::red : K::blue);
            const float y0 = m.getCentreY(), y1 = y0 - d * sc; g.setColour (col); g.fillRoundedRectangle (m.getX() + 3, juce::jmin (y0, y1), m.getWidth() - 6, juce::jmax (2.0f, std::abs (y1 - y0)), 2);
            g.setFont (num (12.0f)); g.drawText ((R.dev[fa] > 0 ? "+" : "") + juce::String (R.dev[fa], 1), juce::Rectangle<float> (r.getX(), r.getY() + 118, r.getWidth(), 16), juce::Justification::centred);
            g.setFont (cap (6.5f)); g.setColour (K::faint); g.drawText (ok ? U ("IN LINEA") : (R.dev[fa] > 0 ? U ("TROPPO") : U ("POCO")), juce::Rectangle<float> (r.getX(), r.getY() + 133, r.getWidth(), 10), juce::Justification::centred);
            // stereo della fascia (tacca bianca: il riferimento) e quanto perde in mono
            const float bw = r.getWidth() - 24, sw = juce::jlimit (0.0f, 1.0f, R.side[fa] / 50.0f);
            g.setColour (K::hi.withAlpha (0.06f)); g.fillRoundedRectangle (r.getX() + 12, r.getY() + 148, bw, 5, 2.5f);
            g.setColour (c.withAlpha (0.8f)); g.fillRoundedRectangle (r.getCentreX() - bw * sw * 0.5f, r.getY() + 148, juce::jmax (2.0f, bw * sw), 5, 2.5f);
            if (R.track) { const float rw = juce::jlimit (0.0f, 1.0f, R.refSide[fa] / 50.0f) * bw * 0.5f; g.setColour (K::ink.withAlpha (0.8f)); g.fillRect (r.getCentreX() - rw - 0.5f, r.getY() + 146, 1.0f, 9.0f); g.fillRect (r.getCentreX() + rw - 0.5f, r.getY() + 146, 1.0f, 9.0f); }
            const float ml = R.mono[fa];
            g.setFont (num (7.0f)); g.setColour (ml < -2.0f ? K::red : K::faint);
            g.drawText ("side " + juce::String (juce::roundToInt (R.side[fa])) + "%  mono " + (ml > -0.05f ? juce::String ("0") : juce::String (ml, 1)), juce::Rectangle<float> (r.getX(), r.getY() + 155, r.getWidth(), 10), juce::Justification::centred);
        }
        if (on) { g.setFont (cap (6.5f)); g.setColour (c); g.drawText (U ("IN ASCOLTO"), juce::Rectangle<float> (r.getX(), r.getY() + 33, r.getWidth(), 9), juce::Justification::centred); }
    }
    // ---------------- il brano battuta per battuta
    {
        auto tr = timeR;
        if (R.barLoud.size() < 2)
        {
            g.setFont (f (10.0f)); g.setColour (K::sub);
            g.drawText (U ("Fai suonare il brano: qui compare il volume di ogni battuta e dove il mix cambia colore."), tr, juce::Justification::centred);
        }
        else
        {
            int b0 = R.barLoud.front().first, b1 = R.barLoud.back().first; if (b1 - b0 + 1 > 256) b0 = b1 - 255;
            const int n = b1 - b0 + 1; const float cw = tr.getWidth() / n;
            std::vector<float> v; for (auto& b : R.barLoud) v.push_back (b.second); std::sort (v.begin(), v.end()); const float med = v[v.size() / 2];
            auto yL = [&] (float l) { return tr.getBottom() - tr.getHeight() * juce::jlimit (0.0f, 1.0f, (l - (med - 12)) / 17.0f); };
            for (auto& b : R.barLoud)
            {
                if (b.first < b0) continue;
                const float x = tr.getX() + (b.first - b0) * cw; auto it = R.barJump.find (b.first);
                const auto c = it != R.barJump.end() ? fasciaCol (it->second) : K::cyan;
                g.setColour (c.withAlpha (it != R.barJump.end() ? 0.9f : (b.first == hoverBar ? 0.8f : 0.45f)));
                const float y = yL (b.second); g.fillRect (x + (cw > 4 ? 0.6f : 0.0f), y, juce::jmax (1.0f, cw - (cw > 4 ? 1.2f : 0.0f)), tr.getBottom() - y);
                if (proc.playing.load() && b.first == proc.lastBar) { g.setColour (K::ink); g.drawRect (x, tr.getY(), juce::jmax (1.0f, cw), tr.getHeight(), 1.0f); }
            }
            { juce::Path ln; ln.startNewSubPath (tr.getX(), yL (med)); ln.lineTo (tr.getRight(), yL (med)); juce::Path d; const float dl[] = { 3, 4 }; juce::PathStrokeType (1.0f).createDashedStroke (d, ln, dl, 2); g.setColour (K::ink.withAlpha (0.35f)); g.fillPath (d); }
            g.setFont (num (7.5f)); g.setColour (K::faint);
            const int stepB = n > 128 ? 32 : n > 48 ? 16 : n > 16 ? 8 : 4;
            for (int bar = ((b0 + stepB - 1) / stepB) * stepB; bar <= b1; bar += stepB) if (bar >= b0) g.drawText (juce::String (bar), juce::Rectangle<float> (tr.getX() + (bar - b0) * cw - 2, tr.getBottom() + 2, 30, 10), juce::Justification::centredLeft);
            juce::String info = U ("contrasto fra le parti ") + juce::String (R.contrast, 1) + " dB  -  " + U ("colorate: battute dove una fascia cambia");
            if (hoverBar >= b0 && hoverBar <= b1)
                for (auto& b : R.barLoud) if (b.first == hoverBar)
                {
                    info = U ("battuta ") + juce::String (hoverBar) + ": " + juce::String (b.second, 1) + U (" LUFS (") + (b.second >= med ? "+" : "") + juce::String (b.second - med, 1) + U (" sulla media)");
                    auto it = R.barJump.find (hoverBar); if (it != R.barJump.end()) info += U ("  -  sale ") + fasciaName (it->second);
                }
            g.setFont (f (8.5f)); g.setColour (K::sub); g.drawText (info, juce::Rectangle<float> (300, 614, 470, 12), juce::Justification::centredRight);
        }
    }
    // ---------------- consigli (ADESSO) o report (tutto quello che il radar ha visto)
    advHits.clear(); showR = {};
    lv.tabs (g, proc.log, K::red);
    if (lv.tab == 1)
        lv.paintReport (g, proc.log, { 810, 104, 334, 604 }, [] (const radarlog::Item& i) { return i.sevMax > 2 ? K::red : i.sevMax > 1.3f ? K::amber : (i.group >= 0 ? fasciaCol (i.group) : K::cyan); });
    else {
    float yy = 104;
    g.setFont (f (10.5f, 1)); g.setColour (K::ink);
    const juce::String sum = R.ready ? R.summary : U ("Il radar ascolta il master: equilibrio per fasce, risonanze, stereo e mono, punch dei bassi, dinamica e loudness rispetto al genere o a una tua traccia di riferimento.");
    g.drawFittedText (sum, juce::Rectangle<int> (814, (int) yy, 326, 30), juce::Justification::topLeft, 2); yy += 38;
    int shown = 0, hidden = 0;
    for (auto& a : R.advice)
    {
        const bool dis = proc.dismissed.count (a.key()) > 0; if (dis) ++hidden;
        if (dis && ! showHidden) continue;
        const auto c = a.sev > 2 ? K::red : a.sev > 1.3f ? K::amber : (a.fascia >= 0 ? fasciaCol (a.fascia) : K::cyan);
        const int h2 = a.text.length() > 58 ? (a.text.length() > 116 ? 36 : 25) : 13, h3 = a.fix.length() > 54 ? (a.fix.length() > 108 ? 36 : 25) : 13;
        const float h = dis ? 26.0f : 20.0f + h2 + h3 + 12;
        if (yy + h > 690) break;
        const bool sel = a.key() == selKey; auto card = juce::Rectangle<float> (810, yy, 334, h - 6);
        g.setColour (c.withAlpha (dis ? 0.04f : sel ? 0.2f : 0.09f)); g.fillRoundedRectangle (card, 6); g.setColour (c.withAlpha (dis ? 0.4f : 1.0f)); g.fillRect (810.0f, yy, 3.0f, h - 6);
        if (sel) { g.setColour (c.withAlpha (0.7f)); g.drawRoundedRectangle (card.reduced (0.5f), 6, 1.2f); }
        const auto close = juce::Rectangle<float> (card.getRight() - 20, yy + 3, 16, 14);
        g.setFont (cap (6.5f)); g.setColour (K::faint); g.drawText (dis ? U ("RIPRISTINA") : U ("FATTO"), juce::Rectangle<float> (card.getRight() - 64, yy + 4, 58, 12), juce::Justification::centredRight);
        g.setFont (f (10.5f, 1)); g.setColour (dis ? K::faint : K::ink); g.drawText (a.title, juce::Rectangle<float> (820, yy + 3, 256, 15), juce::Justification::centredLeft);
        if (! dis)
        {
            g.setFont (f (9.0f)); g.setColour (K::sub); g.drawFittedText (a.text, juce::Rectangle<int> (820, (int) yy + 19, 318, h2), juce::Justification::topLeft, 3);
            g.setFont (f (9.0f, 1)); g.setColour (c.interpolatedWith (K::ink, 0.35f)); g.drawFittedText (juce::String::fromUTF8 ("\xe2\x86\x92 ") + a.fix, juce::Rectangle<int> (820, (int) yy + 21 + h2, 318, h3), juce::Justification::topLeft, 3);
        }
        advHits.push_back ({ card, juce::Rectangle<float> (card.getRight() - 64, yy, 64, 18), a.key(), a.fascia, a.hz });
        yy += h; ++shown;
    }
    for (auto& i : proc.log.items)
        if (proc.log.fading (i) && proc.dismissed.count (i.key) == 0 && yy + 26 <= 690)
            yy += radarlog::View::fadingCard (g, i, 810, yy, 334, i.group >= 0 ? fasciaCol (i.group) : K::cyan);
    juce::String foot;
    const int notShown = (int) R.advice.size() - shown - (showHidden ? 0 : hidden);
    if (notShown > 0) foot << "+ " << notShown << U (" consigli minori   ");
    if (hidden > 0) { foot << hidden << U (" segnati fatti  -  ") << (showHidden ? U ("nascondi") : U ("mostra")); showR = { 814, 692, 326, 14 }; }
    if (foot.isNotEmpty()) { g.setFont (f (9.0f)); g.setColour (K::faint); g.drawText (foot, juce::Rectangle<float> (814, 692, 326, 14), juce::Justification::centredLeft); }
    }
    // ---------------- master: misure
    auto meter = [&] (float x, const juce::String& lab, const juce::String& val, juce::Colour c, const juce::String& note)
    {
        g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (lab, juce::Rectangle<float> (x, 752, 82, 12), juce::Justification::centredLeft);
        g.setFont (num (17.0f)); g.setColour (c); g.drawText (val, juce::Rectangle<float> (x, 766, 82, 24), juce::Justification::centredLeft);
        g.setFont (f (7.5f)); g.setColour (K::faint); g.drawFittedText (note, juce::Rectangle<int> ((int) x, 794, 80, 26), juce::Justification::topLeft, 3);
    };
    const float ls = proc.lufsS.load(), co = proc.corr.load(), tl = R.ready ? R.refL : refLufs (ref), tpS = proc.tpSong.load(), tpN = proc.tpNow.load();
    const juce::String rl = trackOn ? U ("rif. ") : U ("genere ");
    meter (48, "LUFS BREVE", ls < -60 ? "--" : juce::String (ls, 1), K::ink, U ("adesso, ultimi 3 secondi"));
    meter (132, "LUFS BRANO", R.lufsI < -60 ? "--" : juce::String (R.lufsI, 1), R.lufsI > tl + 2 ? K::red : K::mint, rl + juce::String (tl, trackOn ? 1 : 0) + U (", Spotify -14"));
    meter (216, "TRUE PEAK", tpS < -100 ? "--" : juce::String (tpS, 1), tpS > -1.0f ? K::red : K::ink, U ("massimo del brano, adesso ") + (tpN < -100 ? juce::String ("--") : juce::String (tpN, 1)));
    meter (300, "PLR", R.plr <= 0 ? "--" : juce::String (R.plr, 1), R.plr > 0 && R.plr < 7 ? K::red : K::ink, U ("picco vero meno loudness") + (R.track && R.refPlr > 0 ? U (", rif. ") + juce::String (R.refPlr, 1) : U (": sotto 7 schiacciato")));
    meter (384, "LRA", R.lra <= 0 ? "--" : juce::String (R.lra, 1), K::ink, U ("differenza fra parti piano e forti") + (R.track && R.refLra > 0 ? U (", rif. ") + juce::String (R.refLra, 1) : juce::String()));
    meter (468, "PUNCH BASSI", R.punch <= 0 ? "--" : juce::String (R.punch, 1), R.punch > 0 && R.punch < 6.5f ? K::red : K::ink, U ("colpi sopra il sostegno 40-150 Hz") + (R.track && R.refPunch > 0 ? U (", rif. ") + juce::String (R.refPunch, 1) : juce::String()));
    meter (552, "CORRELAZIONE", juce::String (co, 2), co < 0.1f ? K::red : K::ink, U ("sotto 0: il mono perde pezzi"));
    // piattaforme: di quanto abbassano (o alzano) il brano
    g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("SULLE PIATTAFORME"), juce::Rectangle<float> (640, 752, 150, 12), juce::Justification::centredLeft);
    struct Pl { const char* n; float t; bool up; } pls[] = { { "Spotify", -14, true }, { "Apple Music", -16, true }, { "YouTube", -14, false }, { "Tidal", -14, false } };
    for (int i = 0; i < 4; ++i)
    {
        const float y = 768.0f + i * 15; g.setFont (f (8.5f)); g.setColour (K::sub); g.drawText (pls[i].n, juce::Rectangle<float> (640, y, 80, 13), juce::Justification::centredLeft);
        juce::String t = "--"; juce::Colour c = K::faint;
        if (R.lufsI > -60)
        {
            float gdb = pls[i].t - R.lufsI;
            if (gdb > 0) gdb = pls[i].up ? juce::jmax (0.0f, juce::jmin (gdb, -1.0f - juce::jmax (-60.0f, tpS))) : 0.0f;
            t = std::abs (gdb) < 0.05f ? U ("invariato") : (gdb > 0 ? "+" : "") + juce::String (gdb, 1) + " dB"; c = gdb < -4 ? K::amber : K::ink;
        }
        g.setFont (num (8.5f)); g.setColour (c); g.drawText (t, juce::Rectangle<float> (712, y, 72, 13), juce::Justification::centredRight);
    }
    g.setFont (f (7.0f)); g.setColour (K::faint); g.drawText (U ("il volume in piu' si perde, la dinamica resta"), juce::Rectangle<float> (640, 830, 150, 10), juce::Justification::centredLeft);
    // riferimento: genere o traccia
    g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("RIFERIMENTO: UN GENERE O UNA TUA TRACCIA"), juce::Rectangle<float> (800, 738, 352, 12), juce::Justification::centredLeft);
    for (int r = 0; r < kRefs; ++r) chip (g, refR[r], refName (r), ! trackOn && r == ref, K::violet, 7.5f);
    juce::String tt = rs == 2 ? U ("TRACCIA: ") + proc.trackCopy().name : rs == 1 ? U ("ANALISI DELLA TRACCIA...") : rs == 3 ? U ("ERRORE: ") + proc.refErr : U ("+ TRACCIA DI RIFERIMENTO");
    if (tt.length() > 30) tt = tt.substring (0, 28) + "...";
    chip (g, trackR, tt, trackOn, rs == 3 ? K::red : K::amber, 7.0f);
    chip (g, loadR, rs == 2 ? U ("TOGLI") : U ("CARICA"), false, K::amber, 7.0f);
    chip (g, abR, "A/B", proc.abOn.load(), K::amber, 7.5f);
    if (rs != 2) { g.setColour (K::bg0.withAlpha (0.55f)); g.fillRoundedRectangle (abR, 6); }
    chip (g, monoR, "MONO", proc.monoOn.load(), K::cyan, 7.5f);
    g.setFont (f (7.5f)); g.setColour (K::faint); g.drawText (U ("trascina qui un brano finito (WAV, AIFF, MP3): confronto e A/B allo stesso volume"), juce::Rectangle<float> (800, 834, 352, 10), juce::Justification::centredLeft);
    // ---------------- avvisi di ascolto
    juce::StringArray lis; juce::Colour bc = K::amber;
    if (proc.abOn.load() && rs == 2) lis.add (U ("STAI ASCOLTANDO IL RIFERIMENTO (stesso volume)"));
    if (proc.monoOn.load()) { lis.add (U ("MONO")); if (lis.size() == 1) bc = K::cyan; }
    if (solo > 0) { lis.add (U ("SOLO ") + fasciaName (solo - 1) + " (" + fasciaRange (solo - 1) + ")"); if (lis.size() == 1) bc = fasciaCol (solo - 1); }
    if (! lis.isEmpty())
    {
        auto w = juce::Rectangle<float> (300, 52, 500, 20);
        g.setColour (bc.withAlpha (0.9f)); g.fillRoundedRectangle (w, 6);
        g.setFont (f (9.5f, 1)); g.setColour (juce::Colours::black); g.drawText (lis.joinIntoString ("  +  ") + U ("  -  clic di nuovo per tornare"), w, juce::Justification::centred);
    }
}
void Editor::paintRadar (juce::Graphics& g)
{
    auto& H = hub();
    chip (g, clearR, "AZZERA", false, K::red, 8.5f);
    // ---------------- tracce
    float y = 108; int n = 0;
    for (int i = 0; i < MAXS; ++i)
    {
        auto& S = H.s[i]; if (! S.alive()) continue; ++n;
        if (y > 686) continue;
        const int role = S.role.load(); const auto c = roleCol (role); juce::String nm = S.getName(); if (nm.isEmpty()) nm = roleName (role);
        g.setColour (c); g.fillEllipse (42, y + 5, 8, 8);
        g.setFont (f (11.5f, 1)); g.setColour (K::ink); g.drawText (nm, juce::Rectangle<float> (58, y, 150, 18), juce::Justification::centredLeft);
        g.setFont (cap (7.0f)); g.setColour (c); g.drawText (roleName (role), juce::Rectangle<float> (58, y + 17, 150, 10), juce::Justification::centredLeft);
        const float t = juce::jlimit (0.0f, 1.0f, (S.lvl.load() + 60) / 60);
        g.setColour (K::hi.withAlpha (0.06f)); g.fillRoundedRectangle (210, y + 7, 96, 6, 3); g.setColour (c); g.fillRoundedRectangle (210, y + 7, 96 * t, 6, 3);
        y += 36;
    }
    if (n == 0)
    {
        g.setFont (f (11.0f)); g.setColour (K::sub);
        g.drawFittedText (U ("Nessuna traccia collegata.\n\nMetti Mix Radar sulle tracce importanti (cassa, 808, voce, melodie...), scegli SENSORE e il ruolo della traccia.\n\nQuesta copia sul Master resta su RADAR."), juce::Rectangle<int> (42, 110, 270, 200), juce::Justification::topLeft, 12);
    }
    // ---------------- spettri
    auto sp = juce::Rectangle<float> (356, 108, 460, 280);
    auto xOf = [&] (int b) { return sp.getX() + sp.getWidth() * b / (NB - 1); };
    auto yOf = [&] (float db) { return sp.getBottom() - sp.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 84) / 78); };
    for (int b = 0; b < NB; b += 3) { g.setColour (K::hi.withAlpha (0.05f)); g.fillRect (xOf (b), sp.getY(), 1.0f, sp.getHeight()); g.setFont (num (8.0f)); g.setColour (K::faint); const float hz = bandHz (b); g.drawText (hz >= 1000 ? juce::String (hz / 1000, 1) + "k" : juce::String ((int) hz), juce::Rectangle<float> (xOf (b) - 18, sp.getBottom() + 3, 36, 10), juce::Justification::centred); }
    for (int i = 0; i < MAXS; ++i)
    {
        auto& S = H.s[i]; if (! S.alive()) continue;
        juce::Path p; for (int b = 0; b < NB; ++b) { const float yy = yOf (smB[i][b]); if (b == 0) p.startNewSubPath (xOf (b), yy); else p.lineTo (xOf (b), yy); }
        g.setColour (roleCol (S.role.load()).withAlpha (0.85f)); g.strokePath (p, juce::PathStrokeType (1.6f));
    }
    { juce::Path p; for (int b = 0; b < NB; ++b) { const float yy = yOf (smM[b]); if (b == 0) p.startNewSubPath (xOf (b), yy); else p.lineTo (xOf (b), yy); } g.setColour (K::ink.withAlpha (0.5f)); g.strokePath (p, juce::PathStrokeType (3.0f)); }
    g.setFont (cap (7.5f)); g.setColour (K::ink.withAlpha (0.6f)); g.drawText (U ("BIANCO = MASTER"), juce::Rectangle<float> (sp.getRight() - 120, sp.getY() - 14, 120, 10), juce::Justification::centredRight);
    // ---------------- battute
    std::map<int, int> flags; std::vector<Issue> list;
    { const juce::ScopedLock l (proc.issueLock); flags = proc.barFlags; for (auto& kv : proc.issues) list.push_back (kv.second); }
    auto tl = juce::Rectangle<float> (440, 464, 380, 220);
    const int lastBar = juce::jmax (32, proc.lastBar), first = lastBar - 31;
    const float cw = tl.getWidth() / 32, rh = tl.getHeight() / kTypes;
    for (int t = 0; t < kTypes; ++t)
    {
        g.setFont (cap (7.0f)); g.setColour (typeCol (t)); g.drawText (typeName (t), juce::Rectangle<float> (350, tl.getY() + t * rh, 88, rh), juce::Justification::centredLeft);
        for (int k = 0; k < 32; ++k)
        {
            const int bar = first + k; auto it = flags.find (bar); const bool on = it != flags.end() && (it->second & (1 << t));
            auto r = juce::Rectangle<float> (tl.getX() + k * cw, tl.getY() + t * rh, cw, rh).reduced (1);
            g.setColour (on ? typeCol (t).withAlpha (0.85f) : K::hi.withAlpha (0.04f)); g.fillRoundedRectangle (r, 2);
        }
    }
    g.setFont (num (8.0f)); g.setColour (K::faint);
    for (int k = 0; k < 32; k += 4) g.drawText (juce::String (first + k), juce::Rectangle<float> (tl.getX() + k * cw, tl.getBottom() + 2, 30, 10), juce::Justification::centredLeft);
    g.drawText ("battuta", juce::Rectangle<float> (350, tl.getBottom() + 2, 80, 10), juce::Justification::centredLeft);
    // ---------------- problemi
    std::sort (list.begin(), list.end(), [] (const Issue& a, const Issue& b) { return a.sev * std::log1p ((float) a.count) > b.sev * std::log1p ((float) b.count); });
    float yy = 108;
    if (list.empty()) { g.setFont (f (11.0f)); g.setColour (K::sub); g.drawFittedText (proc.playing.load() ? U ("Per ora niente da segnalare.") : U ("Fai partire il pezzo: il radar ascolta mentre suona."), juce::Rectangle<int> (866, 110, 274, 60), juce::Justification::topLeft, 3); }
    for (auto& is : list)
    {
        juce::StringArray bs; for (size_t k = 0; k < is.bars.size() && k < 8; ++k) bs.add (juce::String (is.bars[k])); if (is.bars.size() > 8) bs.add ("...");
        const auto c = typeCol (is.type);
        const juce::String l1 = is.who + " " + is.what, l2 = "battute " + bs.joinIntoString (", ") + "  (" + juce::String (is.count) + " volte)";
        const int h1 = l1.length() > 44 ? 30 : 16, h3 = is.fix.length() > 48 ? 26 : 13; const float h = 18.0f + h1 + 14 + h3 + 10;
        if (yy + h > 704) break;
        g.setColour (c.withAlpha (0.10f)); g.fillRoundedRectangle (862, yy, 280, h - 6, 6); g.setColour (c); g.fillRect (862.0f, yy, 3.0f, h - 6);
        g.setFont (cap (8.0f)); g.drawText (typeName (is.type), juce::Rectangle<float> (872, yy + 4, 260, 12), juce::Justification::centredLeft);
        g.setFont (f (10.5f, 1)); g.setColour (K::ink); g.drawFittedText (l1, juce::Rectangle<int> (872, (int) yy + 17, 262, h1), juce::Justification::topLeft, 2);
        g.setFont (num (8.5f)); g.setColour (K::sub); g.drawText (l2, juce::Rectangle<float> (872, yy + 18 + h1, 262, 12), juce::Justification::centredLeft);
        g.setFont (f (9.5f)); g.setColour (K::faint); g.drawFittedText (is.fix, juce::Rectangle<int> (872, (int) yy + 32 + h1, 262, h3), juce::Justification::topLeft, 2);
        yy += h;
    }
    // ---------------- master
    auto meter = [&] (float x, const juce::String& lab, const juce::String& val, juce::Colour c, const juce::String& note)
    {
        g.setFont (cap (7.5f)); g.setColour (K::faint); g.drawText (lab, juce::Rectangle<float> (x, 756, 200, 12), juce::Justification::centredLeft);
        g.setFont (num (20.0f)); g.setColour (c); g.drawText (val, juce::Rectangle<float> (x, 770, 200, 26), juce::Justification::centredLeft);
        g.setFont (f (9.0f)); g.setColour (K::faint); g.drawText (note, juce::Rectangle<float> (x, 800, 210, 12), juce::Justification::centredLeft);
    };
    const float ls = proc.lufsS.load(), lm = proc.lufsM.load(), pk = proc.mPeak.load(), co = proc.corr.load(), lmid = proc.lowMid.load();
    meter (48, "LUFS BREVE (3 s)", ls < -60 ? "--" : juce::String (ls, 1), ls > -7 ? K::red : K::mint, U ("Spotify -14, beat da vendere -9/-8"));
    meter (268, "LUFS ISTANTANEO", lm < -60 ? "--" : juce::String (lm, 1), K::ink, "");
    meter (488, "PICCO", pk < -100 ? "--" : juce::String (pk, 1) + " dB", pk > -0.3f ? K::red : K::ink, U ("sopra -1 dB rischi il clipping"));
    meter (708, "CORRELAZIONE", juce::String (co, 2), co < 0 ? K::red : K::ink, U ("sotto 0: problemi in mono"));
    meter (928, "BASSI / MEDI", juce::String (lmid, 1) + " dB", lmid > 8 ? K::red : K::ink, U ("sopra +8: troppi bassi"));
}
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s;
    if (themeR.contains (p)) { skin::cycle(); bg = {}; repaint(); return; }
    if (modeR[0].contains (p)) { proc.setV ("mode", 0); bg = {}; repaint(); return; }
    if (modeR[1].contains (p)) { proc.setV ("mode", 1); bg = {}; repaint(); return; }
    if (proc.radar())
    {
        if (clearR.contains (p)) { proc.clearIssues(); repaint(); return; }
        for (int i = 0; i < 2; ++i) if (viewR[i].contains (p)) { view = i; bg = {}; repaint(); return; }
        if (view == 0)
        {
            for (int t = 0; t < 2; ++t) if (lv.tabR[t].contains (p)) { lv.tab = t; repaint(); return; }
            if (lv.tab == 1)
            {
                if (lv.copyR.contains (p)) { juce::SystemClipboard::copyTextToClipboard (proc.reportText()); lv.toast = U ("Copiato: incollalo dove vuoi."); lv.toastAt = juce::Time::getMillisecondCounter(); repaint(); return; }
                if (lv.saveR.contains (p)) { const auto fl = proc.log.save ("Jackpot Mix Radar", "Mix Radar", proc.reportText()); lv.toast = U ("Salvato in Musica/Jackpot Mix Radar/Report: ") + fl.getFileName(); lv.toastAt = juce::Time::getMillisecondCounter(); repaint(); return; }
            }
            for (int r = 0; r < kRefs; ++r) if (refR[r].contains (p)) { proc.setV ("ref", (float) r); proc.useTrack = false; repaint(); return; }
            const int rs = proc.refState.load();
            if (trackR.contains (p)) { if (rs == 2) proc.useTrack = true; else if (rs != 1) chooseReference(); repaint(); return; }
            if (loadR.contains (p)) { if (rs == 2) proc.unloadReference(); else chooseReference(); repaint(); return; }
            if (abR.contains (p)) { if (rs == 2) proc.abOn = ! proc.abOn.load(); repaint(); return; }
            if (monoR.contains (p)) { proc.monoOn = ! proc.monoOn.load(); repaint(); return; }
            if (showR.contains (p)) { showHidden = ! showHidden; repaint(); return; }
            for (auto& a : advHits)
            {
                if (a.close.contains (p)) { if (proc.dismissed.count (a.key)) proc.dismissed.erase (a.key); else { proc.dismissed.insert (a.key); if (selKey == a.key) { selKey = {}; selHz = 0; } } repaint(); return; }
                if (a.card.contains (p))
                {   // clic su un consiglio: lo segna sul grafico e fa ascoltare la sua fascia
                    if (selKey == a.key) { selKey = {}; selHz = 0; proc.setV ("solo", 0); repaint(); return; }
                    selKey = a.key; selHz = a.hz; int fa = a.fascia;
                    if (fa < 0 && a.hz > 0) for (int f = 0; f < NF; ++f) if (a.hz >= fasciaEdge (f) && a.hz < fasciaEdge (f + 1)) fa = f;
                    proc.setV ("solo", fa >= 0 ? (float) (fa + 1) : 0.0f); repaint(); return;
                }
            }
            for (int i = 0; i < 2; ++i) if (spanR[i].contains (p)) { proc.setV ("span", (float) i); repaint(); return; }
            // ascolta una fascia: clic sulla colonna o sulla sua zona del grafico, di nuovo per tornare al mix
            auto solo = [this] (int f) { proc.setV ("solo", proc.soloNow() == f + 1 ? 0.0f : (float) (f + 1)); selKey = {}; selHz = 0; repaint(); };
            for (int f = 0; f < NF; ++f) if (fasciaR[f].contains (p)) { solo (f); return; }
            if (chartR.contains (p)) { const float hz = 25.0f * std::pow (18000.0f / 25.0f, (p.x - chartR.getX()) / chartR.getWidth()); for (int f = 0; f < NF; ++f) if (hz >= fasciaEdge (f) && hz < fasciaEdge (f + 1)) { solo (f); return; } }
        }
        return;
    }
    for (int r = 0; r < kRoles; ++r) if (roleR[r].contains (p)) { proc.setV ("role", (float) r); repaint(); return; }
}
void Editor::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; const bool h = themeR.contains (p);
    if (h != hoverTheme) { hoverTheme = h; repaint(); }
    bool hand = h || modeR[0].contains (p) || modeR[1].contains (p) || (proc.radar() && (clearR.contains (p) || viewR[0].contains (p) || viewR[1].contains (p)));
    if (proc.radar() && view == 0)
    {
        for (auto& r : refR) hand |= r.contains (p); for (auto& r : spanR) hand |= r.contains (p); for (auto& r : fasciaR) hand |= r.contains (p);
        hand |= chartR.contains (p) || trackR.contains (p) || loadR.contains (p) || abR.contains (p) || monoR.contains (p) || showR.contains (p);
        for (auto& a : advHits) hand |= a.card.contains (p);
        hand |= lv.tabR[0].contains (p) || lv.tabR[1].contains (p) || (lv.tab == 1 && (lv.copyR.contains (p) || lv.saveR.contains (p)));
        int hb = -1; const auto& R = proc.rep;
        if (timeR.expanded (0, 4).contains (p) && R.barLoud.size() >= 2)
        { int b0 = R.barLoud.front().first, b1 = R.barLoud.back().first; if (b1 - b0 + 1 > 256) b0 = b1 - 255; hb = b0 + (int) ((p.x - timeR.getX()) / timeR.getWidth() * (b1 - b0 + 1)); }
        hoverBar = hb;
    }
    if (! proc.radar()) for (auto& r : roleR) hand |= r.contains (p);
    setMouseCursor (hand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}
void Editor::chooseReference()
{
    chooser = std::make_unique<juce::FileChooser> (U ("Traccia di riferimento"), juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.m4a;*.ogg");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    { const auto f = fc.getResult(); if (f.existsAsFile()) { proc.loadReference (f); view = 0; bg = {}; repaint(); } });
}
static bool isAudio (const juce::String& path) { return juce::File (path).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg;caf"); }
bool Editor::isInterestedInFileDrag (const juce::StringArray& files) { if (! proc.radar()) return false; for (auto& x : files) if (isAudio (x)) return true; return false; }
void Editor::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (auto& x : files) if (isAudio (x)) { proc.loadReference (juce::File (x)); view = 0; bg = {}; break; }
    repaint();
}
void Editor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (proc.radar() && view == 0 && lv.wheel (e.position / scaler.s, w.deltaY)) repaint(); }
void Editor::timerCallback()
{
    if (bgTheme != skin::cur() && bgTheme >= 0) { skin::apply(); bg = {}; }
    auto& H = hub();
    for (int i = 0; i < MAXS; ++i) for (int b = 0; b < NB; ++b) smB[i][b] += 0.4f * (H.s[i].bands[b].load() - smB[i][b]);
    for (int b = 0; b < NB; ++b) smM[b] += 0.4f * ((proc.radar() ? proc.mBands[b].load() : proc.sBands[b].load()) - smM[b]);
    repaint();
}
}
