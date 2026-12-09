// JACKPOT MIX RADAR VOCE: stessa grafica di Mix Radar.
// Timbro e zone in alto, dinamica e umanizzazione in basso, consigli e battute a destra.
#include "VxEditor.h"

namespace vx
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
static juce::Colour zoneCol (int z) { static const juce::Colour* c[NZ] = { &K::red, &K::amber, &K::violet, &K::blue, &K::pink, &K::cyan, &K::mint }; return *c[juce::jlimit (0, NZ - 1, z)]; }
static juce::Colour flagCol (int f) { static const juce::Colour* c[kFlags] = { &K::violet, &K::amber, &K::cyan, &K::red, &K::pink }; return *c[juce::jlimit (0, kFlags - 1, f)]; }

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    skin::init ("mixradarvoce", { 0xffe58aa0, 0xffb9a6e0, 0xffe9a260, 0xffa8bea0 }, 0xffff5fa2);
    addAndMakeVisible (sizeChip);
    scaler.setup();
    startTimerHz (15);
}
void Editor::resized()
{
    const float s = scaler.update();
    for (int i = 0; i < kStyles; ++i) styleR[i] = { 300.0f + i * 100, 21, 96, 28 };
    themeR = { 908, 21, 110, 28 }; clearR = { 1036, 18, 120, 34 };
    for (int z = 0; z < NZ; ++z) zoneR[z] = { 40.0f + z * 106, 414, 100, 162 };
    chartR = { 70, 112, 696, 236 }; keyR = { 424, 782, 344, 16 };
    sizeChip.setBounds (W - 76, H - 18, 58, 15);
    lv.layout ({ 796, 76, 360, 560 });
    bg = {};
    jlook::scaleChildren (*this, s);
}
void Editor::paintStatic (juce::Graphics& g)
{
    if (skin::cur() != 3)
    {
        jlook::backdrop (g, { 0, 0, (float) W, (float) H }, K::pink, K::cyan);
        jlook::header (g, { 0, 0, (float) W, 66 }, "MIX RADAR", K::pink, "VOCE", K::cyan, K::amber);
    }
    else
    {
        juce::ColourGradient base (K::bg1, 0, 0, K::bg0, 0, (float) H, false); g.setGradientFill (base); g.fillAll();
        for (int i = 0; i < 3; ++i) { const float r = 6.0f + i * 6; g.setColour (K::pink.withAlpha (0.8f - i * 0.2f)); g.drawEllipse (36 - r, 34 - r, r * 2, r * 2, 1.6f); }
        g.setColour (K::cyan); g.fillEllipse (41, 25, 5, 5); g.setColour (K::amber); g.fillEllipse (27, 38, 5, 5);
        g.setFont (num (15.0f)); g.setColour (K::ink); g.drawText ("JACKPOT", juce::Rectangle<float> (62, 18, 100, 20), juce::Justification::centredLeft);
        g.setFont (big (15.0f)); g.setColour (K::sub); g.drawText ("MIX RADAR VOCE", juce::Rectangle<float> (139, 18, 160, 20), juce::Justification::centredLeft);
        g.setFont (cap (7.5f)); g.setColour (K::faint); g.drawText (U ("LA VOCE AL MICROSCOPIO"), juce::Rectangle<float> (62, 38, 300, 12), juce::Justification::centredLeft);
    }
    panel (g, { 24, 76, 760, 300 }, K::pink, true); title (g, { 24, 76, 760, 300 }, "TIMBRO DELLA VOCE", K::pink);
    panel (g, { 24, 388, 760, 200 }, K::amber); title (g, { 24, 388, 760, 200 }, "LE ZONE DELLA VOCE", K::amber);
    panel (g, { 24, 600, 372, 248 }, K::cyan); title (g, { 24, 600, 372, 248 }, "DINAMICA E COMPRESSIONE", K::cyan);
    panel (g, { 408, 600, 376, 248 }, K::violet); title (g, { 408, 600, 376, 248 }, "UMANIZZAZIONE", K::violet);
    panel (g, { 796, 76, 360, 560 }, K::red); title (g, { 796, 76, 360, 560 }, "CONSIGLI", K::red);
    panel (g, { 796, 648, 360, 200 }, K::mint, true); title (g, { 796, 648, 360, 200 }, "BATTUTE CON PROBLEMI", K::mint);
}
void Editor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scaler.s));
    const float sc = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (bg.isNull() || std::abs (bgScale - sc) > 0.01f || bgTheme != skin::cur())
    { bgTheme = skin::cur(); bgScale = sc; bg = juce::Image (juce::Image::RGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), false); juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (sc)); paintStatic (ig); }
    { g.saveState(); g.addTransform (juce::AffineTransform::scale (1.0f / sc)); g.drawImageAt (bg, 0, 0); g.restoreState(); }
    skin::chipDraw (g, themeR, hoverTheme);
    chip (g, clearR, "AZZERA", false, K::red, 8.5f);
    const int style = juce::roundToInt (proc.v ("style")), solo = proc.soloNow();
    for (int s = 0; s < kStyles; ++s) chip (g, styleR[s], U (styleName (s)), s == style, K::pink, 7.5f);
    const auto& R = proc.rep;
    // ---------------- timbro
    auto cr = chartR; const float lo = -24, hi = 12;
    auto xOf = [&] (float hz) { return cr.getX() + cr.getWidth() * std::log (hz / 40.0f) / std::log (17000.0f / 40.0f); };
    auto yOf = [&] (float db) { return cr.getBottom() - cr.getHeight() * juce::jlimit (0.0f, 1.0f, (db - lo) / (hi - lo)); };
    g.setFont (cap (7.5f)); g.setColour (K::pink); g.drawText (U ("RIFERIMENTO: VOCE ") + styleName (style) + U ("  -  TUTTA LA TRACCIA"), juce::Rectangle<float> (300, 88, 470, 12), juce::Justification::centredRight);
    for (int z = 0; z < NZ; ++z)
    {
        const float x0 = xOf (juce::jmax (40.0f, zoneEdge (z))), x1 = xOf (juce::jmin (17000.0f, zoneEdge (z + 1))); const bool on = solo == z + 1;
        g.setColour (on ? zoneCol (z).withAlpha (0.16f) : (z % 2 ? K::hi.withAlpha (0.025f) : juce::Colours::transparentBlack)); g.fillRect (x0, cr.getY(), x1 - x0, cr.getHeight());
        g.setFont (cap (6.5f)); g.setColour (zoneCol (z).withAlpha (on ? 1.0f : 0.75f)); g.drawText (zoneName (z), juce::Rectangle<float> (x0, cr.getY() + 2, x1 - x0, 10), juce::Justification::centred);
    }
    for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    { g.setFont (num (8.0f)); g.setColour (K::faint); g.drawText (hz >= 1000 ? juce::String ((int) (hz / 1000)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (xOf (hz) - 18, cr.getBottom() + 3, 36, 10), juce::Justification::centred); }
    for (int db = -18; db <= 6; db += 6) { g.setColour (K::hi.withAlpha (db == 0 ? 0.08f : 0.035f)); g.drawHorizontalLine ((int) yOf ((float) db), cr.getX(), cr.getRight()); g.setFont (num (7.5f)); g.setColour (K::faint); g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (cr.getX() - 32, yOf ((float) db) - 5, 28, 10), juce::Justification::centredRight); }
    resHits.clear();
    if (R.ready && ! R.dispHz.empty())
    {
        const size_t N = R.dispHz.size();
        auto tolAt = [&] (float hz) { for (int z = 0; z < NZ; ++z) if (hz < zoneEdge (z + 1)) return R.tol[z]; return R.tol[NZ - 1]; };
        juce::Path band, line;
        for (size_t i = 0; i < N; ++i) { const float x = xOf (R.dispHz[i]), y = yOf (R.ref[i] + tolAt (R.dispHz[i])); if (i == 0) band.startNewSubPath (x, y); else band.lineTo (x, y); }
        for (size_t i = N; i-- > 0;) band.lineTo (xOf (R.dispHz[i]), yOf (R.ref[i] - tolAt (R.dispHz[i])));
        band.closeSubPath(); g.setColour (K::mint.withAlpha (0.10f)); g.fillPath (band);
        for (size_t i = 0; i < N; ++i) { const float x = xOf (R.dispHz[i]), y = yOf (R.ref[i]); if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y); }
        { juce::Path d; const float dl[] = { 4, 4 }; juce::PathStrokeType (1.0f).createDashedStroke (d, line, dl, 2); g.setColour (K::mint.withAlpha (0.6f)); g.fillPath (d); }
        if (R.recent.size() == N && R.recent[N / 2] > -90)
        { juce::Path rp; for (size_t i = 0; i < N; ++i) { const float x = xOf (R.dispHz[i]), y = yOf (R.recent[i]); if (i == 0) rp.startNewSubPath (x, y); else rp.lineTo (x, y); } g.setColour (K::amber.withAlpha (0.45f)); g.strokePath (rp, juce::PathStrokeType (1.0f)); }
        for (size_t i = 1; i < N; ++i)
        {
            const float d = R.disp[i] - R.ref[i], t = tolAt (R.dispHz[i]); const bool low = R.dispHz[i] < zoneEdge (1);
            const auto c = std::abs (d) <= t || (low && d < 0) ? K::ink : (d > 0 ? K::red : K::blue);
            g.setColour (c.withAlpha (0.95f)); g.drawLine (xOf (R.dispHz[i - 1]), yOf (R.disp[i - 1]), xOf (R.dispHz[i]), yOf (R.disp[i]), 2.2f);
        }
        for (auto& rr : R.res)
        {
            const float x = xOf (rr.first); float y = cr.getY() + 14; for (size_t i = 0; i < N; ++i) if (R.dispHz[i] >= rr.first) { y = yOf (R.disp[i]); break; }
            const bool on = std::abs (proc.soloHz.load() - rr.first) < 0.5f;
            g.setColour (on ? K::amber.withAlpha (0.35f) : juce::Colours::transparentBlack); g.fillEllipse (x - 7, y - 7, 14, 14);
            g.setColour (K::amber); g.drawEllipse (x - 7, y - 7, 14, 14, 1.6f); g.setFont (num (8.0f));
            g.drawText (rr.first >= 1000 ? juce::String (rr.first / 1000, 1) + "k" : juce::String ((int) rr.first), juce::Rectangle<float> (x - 20, y - 21, 40, 10), juce::Justification::centred);
            resHits.push_back ({ juce::Rectangle<float> (x - 11, y - 22, 22, 33), rr.first });
        }
        if (selHz > 0)
        {
            const float x = xOf (juce::jlimit (40.0f, 17000.0f, selHz));
            g.setColour (K::amber.withAlpha (0.8f)); for (float y = cr.getY() + 14; y < cr.getBottom(); y += 6) g.fillRect (x - 0.5f, y, 1.0f, 3.0f);
            g.setFont (num (8.0f)); g.drawText (selHz >= 1000 ? juce::String (selHz / 1000, 1) + " kHz" : juce::String (juce::roundToInt (selHz)) + " Hz", juce::Rectangle<float> (x + 4, cr.getBottom() - 14, 60, 10), juce::Justification::centredLeft);
        }
    }
    else
    {
        g.setFont (f (12.0f)); g.setColour (K::sub);
        g.drawText (proc.ana.seconds() > 0 ? U ("Ascolto in corso: servono qualche secondo di voce...") : U ("Metti Mix Radar Voce sulla traccia della voce e fai suonare il pezzo (o registra)."), cr, juce::Justification::centred);
    }
    g.setFont (f (8.5f)); g.setColour (K::faint);
    g.drawText (U ("tratteggio e fascia verde: voce di riferimento  -  giallo sottile: ultimi secondi  -  rosso troppo, blu poco  -  cerchi: risonanze (clic: le ascolti)  -  clic su una zona: la ascolti da sola"), juce::Rectangle<float> (40, 362, 740, 12), juce::Justification::centredLeft);
    // ---------------- zone
    for (int z = 0; z < NZ; ++z)
    {
        const auto r = zoneR[z]; const auto c = zoneCol (z); const bool on = solo == z + 1;
        g.setColour (on ? c.withAlpha (0.16f) : K::lo.withAlpha (0.25f)); g.fillRoundedRectangle (r, 8);
        g.setColour (on ? c : K::hi.withAlpha (0.08f)); g.drawRoundedRectangle (r.reduced (0.5f), 8, on ? 1.6f : 1.0f);
        g.setFont (f (10.5f, 1)); g.setColour (c); g.drawText (zoneName (z), juce::Rectangle<float> (r.getX(), r.getY() + 6, r.getWidth(), 16), juce::Justification::centred);
        g.setFont (num (8.0f)); g.setColour (K::faint); g.drawText (zoneRange (z), juce::Rectangle<float> (r.getX(), r.getY() + 22, r.getWidth(), 11), juce::Justification::centred);
        auto m = juce::Rectangle<float> (r.getCentreX() - 9, r.getY() + 42, 18, 74); const float tol = R.ready ? R.tol[z] : zoneTol (z), scl = m.getHeight() / 20;
        g.setColour (K::hi.withAlpha (0.05f)); g.fillRoundedRectangle (m, 4);
        g.setColour (K::mint.withAlpha (0.16f)); g.fillRect (m.getX(), m.getCentreY() - juce::jmin (10.0f, tol) * scl, m.getWidth(), juce::jmin (10.0f, tol) * 2 * scl);
        g.setColour (K::hi.withAlpha (0.3f)); g.fillRect (m.getX() - 3, m.getCentreY(), m.getWidth() + 6, 1.0f);
        if (R.ready)
        {
            const float dv = R.dev[z]; const bool ok = std::abs (dv) <= tol || (z == 0 && dv < 0);
            const auto col = ok ? K::mint : (dv > 0 ? K::red : K::blue); const float d = juce::jlimit (-10.0f, 10.0f, dv);
            const float y0 = m.getCentreY(), y1 = y0 - d * scl; g.setColour (col); g.fillRoundedRectangle (m.getX() + 3, juce::jmin (y0, y1), m.getWidth() - 6, juce::jmax (2.0f, std::abs (y1 - y0)), 2);
            g.setFont (num (12.0f)); g.drawText ((dv > 0 ? "+" : "") + juce::String (dv, 1), juce::Rectangle<float> (r.getX(), r.getY() + 122, r.getWidth(), 16), juce::Justification::centred);
            g.setFont (cap (6.5f)); g.setColour (K::faint); g.drawText (ok ? U ("IN LINEA") : (dv > 0 ? U ("TROPPO") : U ("POCO")), juce::Rectangle<float> (r.getX(), r.getY() + 138, r.getWidth(), 10), juce::Justification::centred);
        }
        if (on) { g.setFont (cap (6.5f)); g.setColour (c); g.drawText (U ("IN ASCOLTO"), juce::Rectangle<float> (r.getX(), r.getY() + 33, r.getWidth(), 9), juce::Justification::centred); }
    }
    // ---------------- gauge
    auto gauge = [&] (float x, float y, float w, const juce::String& lab, const char* l, const char* m, const char* rgt, float b1, float b2, float pos, const juce::String& val, bool en)
    {
        g.setFont (cap (7.5f)); g.setColour (en ? K::sub : K::faint); g.drawText (lab, juce::Rectangle<float> (x, y, w * 0.6f, 12), juce::Justification::centredLeft);
        g.setFont (num (9.5f)); g.setColour (en ? K::ink : K::faint); g.drawText (val, juce::Rectangle<float> (x + w * 0.3f, y, w * 0.7f, 12), juce::Justification::centredRight);
        const auto t = juce::Rectangle<float> (x, y + 17, w, 9);
        g.setColour (K::blue.withAlpha (en ? 0.35f : 0.1f)); g.fillRect (t.withWidth (w * b1));
        g.setColour (K::mint.withAlpha (en ? 0.35f : 0.1f)); g.fillRect (t.withX (x + w * b1).withWidth (w * (b2 - b1)));
        g.setColour (K::red.withAlpha (en ? 0.35f : 0.1f)); g.fillRect (t.withX (x + w * b2).withWidth (w * (1 - b2)));
        if (en) { const float px = x + w * juce::jlimit (0.0f, 1.0f, pos); const auto mc = pos < b1 ? K::blue : pos > b2 ? K::red : K::mint; g.setColour (K::bg0); g.fillEllipse (px - 7, y + 14.5f, 14, 14); g.setColour (mc); g.fillEllipse (px - 5, y + 16.5f, 10, 10); }
        g.setFont (cap (6.5f)); g.setColour (K::faint);
        g.drawText (U (l), juce::Rectangle<float> (x, y + 29, w / 3, 10), juce::Justification::centredLeft); g.drawText (U (m), juce::Rectangle<float> (x + w / 3, y + 29, w / 3, 10), juce::Justification::centred); g.drawText (U (rgt), juce::Rectangle<float> (x + w * 2 / 3, y + 29, w / 3, 10), juce::Justification::centredRight);
    };
    const bool dynOk = R.ready && R.range > 0;
    gauge (40, 628, 340, U ("COMPRESSIONE"), "POCA", "GIUSTA", "TROPPA", 0.33f, 0.72f, R.comp, dynOk ? (R.compState == 1 ? U ("TROPPA") : R.compState == -1 ? U ("POCA") : U ("GIUSTA")) : juce::String ("--"), dynOk);
    auto row = [&] (int i, const juce::String& lab, const juce::String& val, bool bad)
    {
        const float y = 676.0f + i * 19;
        g.setFont (f (9.0f)); g.setColour (K::sub); g.drawText (lab, juce::Rectangle<float> (40, y, 200, 14), juce::Justification::centredLeft);
        g.setFont (num (9.5f)); g.setColour (bad ? K::red : K::ink); g.drawText (val, juce::Rectangle<float> (200, y, 180, 14), juce::Justification::centredRight);
        g.setColour (K::hi.withAlpha (0.04f)); g.fillRect (40.0f, y + 16, 340.0f, 1.0f);
    };
    auto dbs = [] (float v, int dec = 1) { return (v >= 0 ? "+" : "") + juce::String (v, dec) + " dB"; };
    row (0, U ("Differenza piano / forte"), dynOk ? juce::String (R.range, 1) + " dB" : "--", dynOk && (R.range < 5 || R.range > 16));
    row (1, U ("Picchi sopra il corpo"), dynOk ? juce::String (R.crest, 1) + " dB" : "--", dynOk && (R.crest < 9 || R.crest > 19));
    row (2, U ("Respiri e rumori nelle pause"), R.ready && R.breath > -100 && R.breath > -59 ? dbs (R.breath) : "--", R.ready && R.breath > -12);
    row (3, U ("Sibilanti rispetto alle vocali"), R.ready && R.sib > -59 ? dbs (R.sib) + (R.sibHz > 0 ? "  a " + juce::String (R.sibHz / 1000, 1) + " kHz" : juce::String()) : "--", R.ready && R.sib > 0.5f);
    row (4, U ("Plosive (P, B)"), R.ready ? juce::String (R.plosives) : "--", R.ready && R.plosives >= 2);
    row (5, U ("Clip a 0 dB"), R.ready ? juce::String (R.clips) : "--", R.ready && R.clips > 0);
    row (6, U ("Rumore di fondo"), R.ready ? juce::String (juce::roundToInt (R.noise)) + " dB  (voce +" + juce::String (juce::roundToInt (R.snr)) + ")" : "--", R.ready && R.noise > -60 && R.snr < 36);
    { const float l = proc.lvlNow.load(), p = proc.pkNow.load(); row (7, U ("Livello adesso / picco"), (l < -90 ? juce::String ("--") : juce::String (l, 1)) + "  /  " + (p < -100 ? juce::String ("--") : juce::String (p, 1)) + " dB", p > -0.5f); }
    // ---------------- umanizzazione
    const bool tOk = R.ready && R.onsets >= 12, pOk = R.ready && R.sung, dOk = R.ready && R.phraseStd > 0;
    gauge (424, 628, 344, U ("TEMPO"), "A GRIGLIA", "NATURALE", "FUORI TEMPO", 0.17f, 0.8f, R.timePos,
           tOk ? juce::String (juce::roundToInt (R.tAbs)) + U (" ms dalla griglia") + (std::abs (R.tMean) > 8 ? (R.tMean > 0 ? U (", indietro ") : U (", avanti ")) + juce::String (juce::roundToInt (std::abs (R.tMean))) + " ms" : juce::String()) : (R.ready && proc.playing.load() ? U ("poche sillabe") : U ("serve il pezzo in play")), tOk);
    gauge (424, 680, 344, U ("INTONAZIONE"), "ROBOTICA", "NATURALE", "STONATA", 0.2f, 0.8f, R.pitchPos,
           pOk ? juce::String (juce::roundToInt (R.tight * 100)) + U ("% sulla nota, ") + juce::String (R.offNotes) + U (" note fuori") : (R.ready ? U ("rap / parlato: non valutata") : juce::String ("--")), pOk);
    gauge (424, 732, 344, U ("DINAMICA FRA LE FRASI"), "PIATTA", "NATURALE", "SBALZI", 0.2f, 0.8f, R.dyn, dOk ? U ("le frasi cambiano di ") + juce::String (R.phraseStd, 1) + " dB" : juce::String ("--"), dOk);
    {
        g.setFont (f (9.0f)); g.setColour (K::sub);
        juce::String k = U ("Tonalita': ") + (R.key >= 0 ? keyName (R.key) + (R.keyAuto ? U (" (stimata)") : U (" (scelta)")) : (juce::roundToInt (proc.v ("key")) > 0 ? keyName (juce::roundToInt (proc.v ("key")) - 1) : U ("servono note cantate"))) + U ("   -  clic per sceglierla");
        g.drawText (k, keyR, juce::Justification::centredLeft);
        juce::String ext = R.ready && R.f0lo > 0 ? U ("Estensione: ") + noteName (juce::roundToInt (69 + 12 * std::log2 (R.f0lo / 440))) + " - " + noteName (juce::roundToInt (69 + 12 * std::log2 (R.f0hi / 440))) + U ("   -  intonata ") + juce::String (juce::roundToInt (R.voiced * 100)) + "%" + (R.sung ? U ("   -  fuori scala: ") + juce::String (R.outScale) : juce::String()) : U ("Estensione: --");
        g.setColour (K::faint); g.drawText (ext, juce::Rectangle<float> (424, 802, 344, 14), juce::Justification::centredLeft);
        g.drawText (R.ready && R.sung && std::abs (R.tuneOff) > 8 ? U ("Accordatura della voce: ") + (R.tuneOff > 0 ? "+" : "") + juce::String (juce::roundToInt (R.tuneOff)) + U (" cent dal La 440") : juce::String(), juce::Rectangle<float> (424, 818, 344, 14), juce::Justification::centredLeft);
    }
    // ---------------- consigli (ADESSO) o report (tutto quello che il radar ha visto)
    advHits.clear(); showR = {};
    lv.tabs (g, proc.log, K::red);
    if (lv.tab == 1)
        lv.paintReport (g, proc.log, { 810, 104, 334, 526 }, [] (const radarlog::Item& i) { return i.sevMax > 2 ? K::red : i.sevMax > 1.3f ? K::amber : (i.group >= 0 ? zoneCol (i.group) : K::cyan); });
    else {
    float yy = 104;
    g.setFont (f (10.5f, 1)); g.setColour (K::ink);
    g.drawFittedText (R.ready ? R.summary : U ("Mix Radar Voce ascolta la traccia: timbro, risonanze, compressione, sibilanti, plosive, intonazione e tempo, rispetto allo stile scelto."), juce::Rectangle<int> (814, (int) yy, 326, 30), juce::Justification::topLeft, 2); yy += 38;
    int shown = 0, hidden = 0;
    for (auto& a : R.advice)
    {
        const bool dis = proc.dismissed.count (a.key()) > 0; if (dis) ++hidden;
        if (dis && ! showHidden) continue;
        const auto c = a.sev > 2 ? K::red : a.sev > 1.3f ? K::amber : (a.zone >= 0 ? zoneCol (a.zone) : K::cyan);
        const int h2 = a.text.length() > 58 ? (a.text.length() > 116 ? 36 : 25) : 13, h3 = a.fix.length() > 54 ? (a.fix.length() > 108 ? 36 : 25) : 13;
        const float h = dis ? 26.0f : 20.0f + h2 + h3 + 12;
        if (yy + h > 614) break;
        const bool sel = a.key() == selKey; auto card = juce::Rectangle<float> (810, yy, 334, h - 6);
        g.setColour (c.withAlpha (dis ? 0.04f : sel ? 0.2f : 0.09f)); g.fillRoundedRectangle (card, 6); g.setColour (c.withAlpha (dis ? 0.4f : 1.0f)); g.fillRect (810.0f, yy, 3.0f, h - 6);
        if (sel) { g.setColour (c.withAlpha (0.7f)); g.drawRoundedRectangle (card.reduced (0.5f), 6, 1.2f); }
        g.setFont (cap (6.5f)); g.setColour (K::faint); g.drawText (dis ? U ("RIPRISTINA") : U ("FATTO"), juce::Rectangle<float> (card.getRight() - 64, yy + 4, 58, 12), juce::Justification::centredRight);
        g.setFont (f (10.5f, 1)); g.setColour (dis ? K::faint : K::ink); g.drawText (a.title, juce::Rectangle<float> (820, yy + 3, 256, 15), juce::Justification::centredLeft);
        if (! dis)
        {
            g.setFont (f (9.0f)); g.setColour (K::sub); g.drawFittedText (a.text, juce::Rectangle<int> (820, (int) yy + 19, 318, h2), juce::Justification::topLeft, 3);
            g.setFont (f (9.0f, 1)); g.setColour (c.interpolatedWith (K::ink, 0.35f)); g.drawFittedText (juce::String::fromUTF8 ("\xe2\x86\x92 ") + a.fix, juce::Rectangle<int> (820, (int) yy + 21 + h2, 318, h3), juce::Justification::topLeft, 3);
        }
        advHits.push_back ({ card, juce::Rectangle<float> (card.getRight() - 64, yy, 64, 18), a.key(), a.zone, a.hz, a.title.startsWith (U ("Risonanza")) });
        yy += h; ++shown;
    }
    for (auto& i : proc.log.items)
        if (proc.log.fading (i) && proc.dismissed.count (i.key) == 0 && yy + 26 <= 614)
            yy += radarlog::View::fadingCard (g, i, 810, yy, 334, i.group >= 0 ? zoneCol (i.group) : K::cyan);
    juce::String foot; const int notShown = (int) R.advice.size() - shown - (showHidden ? 0 : hidden);
    if (notShown > 0) foot << "+ " << notShown << U (" consigli minori   ");
    if (hidden > 0) { foot << hidden << U (" segnati fatti  -  ") << (showHidden ? U ("nascondi") : U ("mostra")); showR = { 814, 616, 326, 14 }; }
    if (foot.isNotEmpty()) { g.setFont (f (9.0f)); g.setColour (K::faint); g.drawText (foot, juce::Rectangle<float> (814, 616, 326, 14), juce::Justification::centredLeft); }
    }
    // ---------------- battute
    {
        auto tl = juce::Rectangle<float> (892, 676, 252, 130);
        const int last = juce::jmax (32, juce::jmax (R.lastBar, proc.playing.load() ? proc.barNow.load() : 0)), first = last - 31;
        const float cw = tl.getWidth() / 32, rh = tl.getHeight() / kFlags;
        for (int t = 0; t < kFlags; ++t)
        {
            g.setFont (cap (6.5f)); g.setColour (flagCol (t)); g.drawText (flagName (t), juce::Rectangle<float> (812, tl.getY() + t * rh, 80, rh), juce::Justification::centredLeft);
            for (int k = 0; k < 32; ++k)
            {
                const int bar = first + k; auto it = R.barFlags.find (bar); const bool on = it != R.barFlags.end() && (it->second & (1 << t));
                g.setColour (on ? flagCol (t).withAlpha (0.85f) : K::hi.withAlpha (0.04f)); g.fillRoundedRectangle (juce::Rectangle<float> (tl.getX() + k * cw, tl.getY() + t * rh, cw, rh).reduced (1), 2);
            }
        }
        if (proc.playing.load()) { const int b = proc.barNow.load(); if (b >= first && b <= last) { g.setColour (K::ink.withAlpha (0.7f)); g.drawRect (tl.getX() + (b - first) * cw, tl.getY(), cw, tl.getHeight(), 1.0f); } }
        g.setFont (num (7.5f)); g.setColour (K::faint);
        for (int k = 0; k < 32; k += 4) g.drawText (juce::String (first + k), juce::Rectangle<float> (tl.getX() + k * cw, tl.getBottom() + 3, 30, 10), juce::Justification::centredLeft);
        g.drawText ("battuta", juce::Rectangle<float> (812, tl.getBottom() + 3, 70, 10), juce::Justification::centredLeft);
        g.setFont (f (7.5f)); g.drawText (U ("le battute servono al pezzo in play (o in registrazione)"), juce::Rectangle<float> (812, 830, 330, 10), juce::Justification::centredLeft);
    }
    // ---------------- ascolto
    juce::String lis; juce::Colour bc = K::amber;
    if (solo > 0) { lis = U ("STAI ASCOLTANDO SOLO ") + zoneName (solo - 1) + " (" + zoneRange (solo - 1) + ")"; bc = zoneCol (solo - 1); }
    else if (proc.soloHz.load() > 0) { const float hz = proc.soloHz.load(); lis = U ("STAI ASCOLTANDO SOLO ") + (hz >= 1000 ? juce::String (hz / 1000, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"); }
    if (lis.isNotEmpty())
    {
        auto w = juce::Rectangle<float> (300, 52, 500, 20);
        g.setColour (bc.withAlpha (0.9f)); g.fillRoundedRectangle (w, 6);
        g.setFont (f (9.5f, 1)); g.setColour (juce::Colours::black); g.drawText (lis + U ("  -  clic di nuovo per tornare"), w, juce::Justification::centred);
    }
}
void Editor::listenZone (int z) { proc.soloHz = 0; proc.setV ("solo", proc.soloNow() == z + 1 ? 0.0f : (float) (z + 1)); }
void Editor::listenHz (float hz) { proc.setV ("solo", 0); proc.soloHz = std::abs (proc.soloHz.load() - hz) < 0.5f ? 0.0f : hz; }
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s;
    if (themeR.contains (p)) { skin::cycle(); bg = {}; repaint(); return; }
    for (int t = 0; t < 2; ++t) if (lv.tabR[t].contains (p)) { lv.tab = t; repaint(); return; }
    if (lv.tab == 1)
    {
        if (lv.copyR.contains (p)) { juce::SystemClipboard::copyTextToClipboard (proc.reportText()); lv.toast = U ("Copiato: incollalo dove vuoi."); lv.toastAt = juce::Time::getMillisecondCounter(); repaint(); return; }
        if (lv.saveR.contains (p)) { const auto fl = proc.log.save ("Jackpot Mix Radar", "Mix Radar Voce", proc.reportText()); lv.toast = U ("Salvato in Musica/Jackpot Mix Radar/Report: ") + fl.getFileName(); lv.toastAt = juce::Time::getMillisecondCounter(); repaint(); return; }
    }
    if (clearR.contains (p)) { proc.clearAll(); selKey = {}; selHz = 0; proc.soloHz = 0; proc.setV ("solo", 0); repaint(); return; }
    for (int s = 0; s < kStyles; ++s) if (styleR[s].contains (p)) { proc.setV ("style", (float) s); proc.rep = proc.makeReport(); repaint(); return; }
    if (keyR.contains (p))
    {
        juce::PopupMenu m; const int cur = juce::roundToInt (proc.v ("key"));
        m.addItem (1, U ("AUTO (stimata dalla voce)"), true, cur == 0); m.addSeparator();
        juce::PopupMenu ma, mi; for (int k = 0; k < 12; ++k) { ma.addItem (2 + k, keyName (k), true, cur == k + 1); mi.addItem (14 + k, keyName (k + 12), true, cur == k + 13); }
        m.addSubMenu (U ("Maggiore"), ma); m.addSubMenu (U ("Minore"), mi);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this] (int r) { if (r > 0) { proc.setV ("key", (float) (r - 1)); proc.rep = proc.makeReport(); repaint(); } });
        return;
    }
    if (showR.contains (p)) { showHidden = ! showHidden; repaint(); return; }
    for (auto& r : resHits) if (r.first.contains (p)) { selHz = r.second; selKey = {}; listenHz (r.second); repaint(); return; }
    for (auto& a : advHits)
    {
        if (a.close.contains (p)) { if (proc.dismissed.count (a.key)) proc.dismissed.erase (a.key); else { proc.dismissed.insert (a.key); if (selKey == a.key) { selKey = {}; selHz = 0; } } repaint(); return; }
        if (a.card.contains (p))
        {
            if (selKey == a.key) { selKey = {}; selHz = 0; proc.soloHz = 0; proc.setV ("solo", 0); repaint(); return; }
            selKey = a.key; selHz = a.hz;
            if (a.res && a.hz > 0) { proc.setV ("solo", 0); proc.soloHz = a.hz; }
            else { int z = a.zone; if (z < 0 && a.hz > 0) for (int k = 0; k < NZ; ++k) if (a.hz >= zoneEdge (k) && a.hz < zoneEdge (k + 1)) z = k; proc.soloHz = 0; proc.setV ("solo", z >= 0 ? (float) (z + 1) : 0.0f); }
            repaint(); return;
        }
    }
    for (int z = 0; z < NZ; ++z) if (zoneR[z].contains (p)) { selKey = {}; selHz = 0; listenZone (z); repaint(); return; }
    if (chartR.contains (p)) { const float hz = 40.0f * std::pow (17000.0f / 40.0f, (p.x - chartR.getX()) / chartR.getWidth()); for (int z = 0; z < NZ; ++z) if (hz >= zoneEdge (z) && hz < zoneEdge (z + 1)) { selKey = {}; selHz = 0; listenZone (z); repaint(); return; } }
}
void Editor::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; const bool h = themeR.contains (p);
    if (h != hoverTheme) { hoverTheme = h; repaint(); }
    bool hand = h || clearR.contains (p) || keyR.contains (p) || showR.contains (p) || chartR.contains (p) || lv.tabR[0].contains (p) || lv.tabR[1].contains (p) || (lv.tab == 1 && (lv.copyR.contains (p) || lv.saveR.contains (p)));
    for (auto& r : styleR) hand |= r.contains (p); for (auto& r : zoneR) hand |= r.contains (p); for (auto& a : advHits) hand |= a.card.contains (p);
    setMouseCursor (hand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}
void Editor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (lv.wheel (e.position / scaler.s, w.deltaY)) repaint(); }
void Editor::timerCallback()
{
    if (bgTheme != skin::cur() && bgTheme >= 0) { skin::apply(); bg = {}; }
    repaint();
}
}
