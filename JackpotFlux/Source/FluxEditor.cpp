// JACKPOT FLUX: interfaccia a passi numerati.
// In alto: 1 PARTI DA (groove, giro, tonalita', half) - 2 GENERA (casuale, nuova idea, cronologia) - 3 PORTA FUORI.
// Al centro le 12 corsie divise per gruppo (in chiaro le note che suonano davvero, in trasparenza il pattern di partenza);
// a destra 4 FALLO VIVERE (macro, variate, sezioni, memoria) e le relazioni fra corsie; sotto il suono interno.
#include "FluxEditor.h"

namespace flux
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
// titolo di un passo: numero nel cerchio + nome + sottotitolo
static void step (juce::Graphics& g, float x, float y, int n, const juce::String& t, const juce::String& sub, juce::Colour c)
{
    g.setColour (c.withAlpha (0.18f)); g.fillEllipse (x, y, 18, 18); g.setColour (c); g.drawEllipse (x, y, 18, 18, 1.2f);
    g.setFont (num (9.5f)); g.drawText (juce::String (n), juce::Rectangle<float> (x, y, 18, 18), juce::Justification::centred);
    g.setFont (cap (9.0f)); g.drawText (t, juce::Rectangle<float> (x + 26, y + 1, 300, 16), juce::Justification::centredLeft);
    if (sub.isNotEmpty()) { const float tw = juce::GlyphArrangement::getStringWidth (cap (9.0f), t); g.setFont (f (8.0f)); g.setColour (K::faint); g.drawText (sub, juce::Rectangle<float> (x + 34 + tw, y + 1, 360, 16), juce::Justification::centredLeft); }
}
// lucchetto: chiuso e acceso se bloccato, aperto e spento se libero
static void padlock (juce::Graphics& g, juce::Rectangle<float> r, bool locked, juce::Colour c)
{
    const auto b = r.withSizeKeepingCentre (9, 7).translated (0, 2);
    g.setColour (locked ? c : K::faint.withAlpha (0.7f));
    if (locked) g.fillRoundedRectangle (b, 1.5f); else g.drawRoundedRectangle (b, 1.5f, 1.0f);
    juce::Path s; const float x0 = b.getX() + 2, x1 = b.getRight() - 2, top = b.getY() - 4.5f;
    s.startNewSubPath (x0, b.getY()); s.lineTo (x0, top + 2); s.quadraticTo (x0, top, (x0 + x1) * 0.5f, top); s.quadraticTo (x1, top, x1, top + 2); s.lineTo (x1, locked ? b.getY() : top + 3.5f);
    g.strokePath (s, juce::PathStrokeType (1.2f));
}
static void title (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Colour c)
{ g.setFont (cap (9.5f)); g.setColour (c); g.drawText (t, juce::Rectangle<float> (r.getX() + 18, r.getY() + 12, 500, 14), juce::Justification::centredLeft); }
juce::Colour Editor::groupCol (int gr)
{
    static const juce::Colour* c[kGroups] = { &K::amber, &K::red, &K::violet, &K::cyan, &K::pink };
    return *c[juce::jlimit (0, kGroups - 1, gr)];
}
juce::Colour Editor::laneCol (int l)
{
    const int gr = groupOf (l); int first = 0; while (groupOf (first) != gr) ++first;
    return groupCol (gr).interpolatedWith (K::ink, 0.13f * (float) (l - first));
}
static const char* keyNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    skin::init ("flux", { 0xffe58aa0, 0xffb9a6e0, 0xffe9a260, 0xffa8bea0 }, 0xff3ee8ff);
    undoMark.p = &p; addMouseListener (&undoMark, true); setWantsKeyboardFocus (true); setLookAndFeel (&menuLook);
    const char* ids[4] = { "density", "energy", "movement", "space" };
    const char* labs[4] = { "DENSITY", "ENERGY", "MOVEMENT", "SPACE" };
    const char* tips[4] = { "Quante note: a sinistra toglie le meno importanti (gli accordi interi), a destra aggiunge ghost, hi-hat sui sedicesimi, ripetizioni.",
                            "Intensita': dinamica, accenti, roll piu' fitti, 808 che sale d'ottava.",
                            "Quanto cambia da una battuta all'altra: roll, spostamenti di cassa, ottave di melodia, contro e arpeggio, fill a fine frase.",
                            "Sottrazione: toglie corsie in ordine (perc, arpeggio, contro, chitarra, chop, hi-hat, accordi) e fa la pausa a fine frase." };
    const juce::Colour cs[4] = { K::cyan, K::amber, K::violet, K::mint };
    for (int i = 0; i < 4; ++i)
    {
        auto* prm = proc.apvts.getParameter (ids[i]); auto* k = knobs.add (new neo::Knob (prm, labs[i], cs[i], cs[i].interpolatedWith (juce::Colours::white, 0.3f)));
        k->text = [prm] { return juce::String (juce::roundToInt (prm->getValue() * 100)) + "%"; }; k->defV = prm->getDefaultValue(); k->setTooltip (U (tips[i])); addAndMakeVisible (k);
    }
    addAndMakeVisible (sizeChip);
    scaler.setup();
    startTimerHz (30);
}
void Editor::resized()
{
    const float s = scaler.update();
    // 1 parti da
    grooveR = { 40, 98, 196, 32 }; giroR = { 242, 98, 176, 32 }; keyR = { 424, 98, 84, 32 }; halfR = { 514, 98, 52, 32 };
    // 2 genera
    casR = { 598, 98, 98, 32 }; ideaR = { 700, 98, 98, 32 }; presetR = { 802, 98, 72, 32 }; prevR = { 878, 98, 22, 32 }; nextR = { 932, 98, 22, 32 };
    // 3 porta fuori
    playR = { 984, 98, 92, 32 }; fmtR = { 1080, 98, 86, 32 }; midiR = { 1170, 98, 72, 32 };
    // batteria: sequencer (8 righe), poi le altre corsie raggruppate
    seqOnR = { 62, 195, 34, 15 }; seqVarR = { 100, 195, 22, 15 }; seqRifaiR = { 126, 195, 44, 15 }; seqLockR = { 174, 195, 20, 15 };
    for (int i = 0; i < 4; ++i) seqPageR[i] = { 290.0f + i * 46, 195, 42, 15 };
    seqCopyR = { 622, 195, 64, 15 }; seqDragR = { 790, 195, 100, 15 };
    for (int r = 0; r < kDR; ++r) { const float yy = seqGridR.getY() + r * 17.0f; seqNameR[r] = { 62, yy, 74, 15 }; seqMuteR[r] = { 174, yy + 1, 20, 13 }; }
    groupR[G_DRUM] = { 36, 194, 20, seqGridR.getBottom() - 194 };
    for (int l = KICK; l <= PERC; ++l) { nameR[l] = muteR[l] = varLR[l] = diceR[l] = lockR[l] = laneR[l] = {}; }
    float y = seqGridR.getBottom() + 12; int prevG = -1; float gy0 = y;
    for (int l = BASS; l < NL; ++l)
    {
        const int gr = groupOf (l);
        if (gr != prevG) { if (prevG >= 0) { groupR[prevG] = { 36, gy0, 20, y - 3 - gy0 }; y += 10; } gy0 = y; prevG = gr; }
        nameR[l] = { 62, y, 108, 27 }; muteR[l] = { 174, y + 5, 20, 16 }; varLR[l] = { 196, y + 5, 20, 16 }; diceR[l] = { 218, y + 5, 20, 16 }; lockR[l] = { 240, y + 5, 20, 16 };
        laneR[l] = { 290, y, 600, 27 };
        y += 30;
    }
    groupR[prevG] = { 36, gy0, 20, y - 3 - gy0 };
    drumR = { 62, 636, 230, 20 }; kitR = { 298, 636, 130, 20 };
    // 4 fallo vivere
    for (int i = 0; i < 4; ++i) knobs[i]->setBounds (juce::Rectangle<int> (926 + i * 81, 182, 78, 102).expanded (Knob::pad));
    varR = { 932, 292, 118, 30 }; abR = { 1054, 292, 58, 30 }; humR = { 1116, 292, 128, 30 };
    for (int s2 = 0; s2 < NSEC; ++s2) secR[secAt (s2)] = { 932.0f + s2 * 44.6f, 350, 42, 26 };
    for (int m = 0; m < 8; ++m) memR[m] = { 932.0f + m * 39.3f, 404, 35, 26 };
    addR = { 1166, 476, 78, 20 };
    // suono
    songOnR = { 240, 684, 150, 22 }; formR = { 394, 684, 156, 22 }; secDiffR = { 554, 684, 126, 22 }; addPartR = { 684, 684, 88, 22 }; songDragR = { 776, 684, 112, 22 };
    timelineR = { 40, 716, 848, 46 };
    soundR = { 932, 704, 110, 24 }; volR = { 1048, 704, 196, 24 }; followR = { 932, 738, 180, 24 }; fxR = { 1118, 738, 126, 24 }; themeR = { 1150, 22, 86, 22 };
    sizeChip.setBounds (W - 76, H - 18, 58, 15);
    bg = {};
    jlook::scaleChildren (*this, s);
}
void Editor::paintStatic (juce::Graphics& g)
{
    if (skin::cur() != 3) { jlook::backdrop (g, { 0, 0, (float) W, (float) H }, K::cyan, K::violet); jlook::header (g, { 0, 0, (float) W, 58 }, "FLUX", K::cyan, "", K::violet, K::amber); }
    else
    {
        juce::ColourGradient base (K::bg1, 0, 0, K::bg0, 0, (float) H, false); g.setGradientFill (base); g.fillAll();
        juce::Path w; for (int i = 0; i <= 30; ++i) { const float x = 22 + i, yy = 30 + std::sin (i * 0.42f) * 8 * std::sin (i * 0.1f + 0.4f); if (i == 0) w.startNewSubPath (x, yy); else w.lineTo (x, yy); }
        g.setColour (K::cyan); g.strokePath (w, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setFont (num (15.0f)); g.setColour (K::ink); g.drawText ("JACKPOT", juce::Rectangle<float> (62, 14, 100, 20), juce::Justification::centredLeft);
        g.setFont (big (15.0f)); g.setColour (K::sub); g.drawText ("FLUX", juce::Rectangle<float> (139, 14, 160, 20), juce::Justification::centredLeft);
        g.setFont (cap (7.5f)); g.setColour (K::faint); g.drawText (U ("UN BEAT INTERO CHE REAGISCE A SE STESSO"), juce::Rectangle<float> (62, 34, 300, 12), juce::Justification::centredLeft);
    }
    // barra dei passi
    panel (g, { 24, 64, 1232, 78 }, K::cyan);
    g.setColour (K::hi.withAlpha (0.07f)); g.fillRect (582.0f, 74.0f, 1.0f, 58.0f); g.fillRect (966.0f, 74.0f, 1.0f, 58.0f);
    step (g, 40, 74, 1, "PARTI DA", U ("groove, giro, tonalita'"), K::cyan);
    step (g, 600, 74, 2, "GENERA", "", K::pink);
    step (g, 984, 74, 3, "PORTA FUORI", "", K::mint);
    // pannelli
    panel (g, { 24, 152, 880, 512 }, K::violet, true); title (g, { 24, 152, 880, 512 }, U ("CORSIE  //  le 8 battute che stanno suonando"), K::violet);
    panel (g, { 916, 152, 340, 300 }, K::amber); step (g, 932, 162, 4, "FALLO VIVERE", "", K::amber);
    panel (g, { 916, 464, 340, 200 }, K::violet); title (g, { 916, 464, 340, 200 }, "RELAZIONI FRA CORSIE", K::violet);
    panel (g, { 24, 676, 880, 108 }, K::pink); step (g, 40, 686, 5, "BRANO", "", K::pink);
    panel (g, { 916, 676, 340, 108 }, K::mint); title (g, { 916, 676, 340, 108 }, "SUONO INTERNO", K::mint);
    g.setFont (cap (6.5f)); g.setColour (K::faint);
    g.drawText ("SUONO", juce::Rectangle<float> (62, 182, 118, 10), juce::Justification::centredLeft);
    { const char* hd[5] = { "SUONA", "V", "RIFAI", "LOCK", "CH" }; const float hx[5] = { 174, 196, 218, 240, 262 }; const float hw[5] = { 20, 20, 20, 20, 26 };
      for (int i = 0; i < 5; ++i) g.drawText (hd[i], juce::Rectangle<float> (hx[i] - 4, 182, hw[i] + 8, 10), juce::Justification::centred); }
    g.drawText (U ("SEZIONI  (macro e corsie di ognuna, il brano le usa)"), juce::Rectangle<float> (932, 334, 320, 12), juce::Justification::centredLeft);
    g.drawText (U ("MEMORIA  (clic richiama, shift + clic salva)"), juce::Rectangle<float> (932, 388, 320, 12), juce::Justification::centredLeft);
    // gruppi: striscia colorata con il nome in verticale
    for (int gr = 0; gr < kGroups; ++gr)
    {
        const auto r = groupR[gr]; const auto c = groupCol (gr);
        g.setColour (c.withAlpha (0.16f)); g.fillRoundedRectangle (r, 5); g.setColour (c.withAlpha (0.7f)); g.fillRoundedRectangle (r.withWidth (3), 1.5f);
        g.saveState(); g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, r.getCentreX(), r.getCentreY()));
        g.setFont (cap (r.getHeight() < 40 ? 6.0f : 7.0f)); g.setColour (c);
        g.drawText (r.getHeight() < 40 && gr == G_LOW ? "808" : groupName (gr), juce::Rectangle<float> (r.getCentreX() - r.getHeight() / 2, r.getCentreY() - 8, r.getHeight(), 16), juce::Justification::centred);
        g.restoreState();
    }
}
void Editor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scaler.s));
    const float sc = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (bg.isNull() || std::abs (bgScale - sc) > 0.01f || bgTheme != skin::cur()) { bgTheme = skin::cur(); bgScale = sc; bg = juce::Image (juce::Image::RGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), false); juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (sc)); paintStatic (ig); }
    { g.saveState(); g.addTransform (juce::AffineTransform::scale (1.0f / sc)); g.drawImageAt (bg, 0, 0); g.restoreState(); }
    auto S = proc.snap(); const auto M = proc.macros(); auto snd = proc.sounds();
    skin::chipDraw (g, themeR, false);
    chip (g, openFileR, U ("PARTI DA UN MIDI O WAV"), proc.fixedOn, K::cyan, 7.0f);
    {
        const int cs = proc.capState.load(); const bool blink = (juce::Time::getMillisecondCounter() / 400) % 2 == 0;
        const juce::String t = cs == 1 ? U ("PRONTO: PREMI PLAY") : cs == 2 ? U ("ASCOLTO ") + juce::String (juce::jmin (8, (int) (proc.capPos.load() / 4) + 1)) + U ("/8  (clic = basta)") : U ("CATTURA IL MIDI");
        chip (g, capR, t, cs > 0 && (cs == 2 || blink), K::red, 6.5f);
    }
    // ---------------- 1 parti da
    chip (g, grooveR.withTrimmedRight (20), grooveName (proc.groove) + "  v", false, K::cyan, 8.5f);
    chip (g, giroR.withTrimmedRight (20), (proc.fixedOn && ! proc.fixed.giro.empty() ? U ("GIRO DEL TUO FILE") : proc.giro < 0 ? juce::String ("GIRO AUTO") : giroName (proc.giro).toUpperCase()) + "  v", proc.giro >= 0 || proc.fixedOn, K::cyan, 7.5f);
    chip (g, keyR.withTrimmedRight (20), juce::String (keyNames[S->key]) + (S->minor ? " min" : " magg"), false, K::cyan, 8.5f);
    padlock (g, lockOf (grooveR), proc.lockGroove, K::cyan); padlock (g, lockOf (giroR), proc.lockGiro, K::cyan); padlock (g, lockOf (keyR), proc.lockKey, K::cyan);
    chip (g, halfR, "HALF", proc.half, K::cyan, 8.0f);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (U ("famiglia: ") + famName (famOfGroove (proc.groove)) + U ("   |   lucchetto = CASUALE non lo cambia"), juce::Rectangle<float> (40, 131, 520, 10), juce::Justification::centredLeft);
    // ---------------- 2 genera
    chip (g, casR, "CASUALE", flash > 0, K::pink, 9.0f);
    chip (g, ideaR, "NUOVA IDEA", flashIdea > 0, K::pink, 8.0f);
    chip (g, presetR, "IDEE  v", proc.curPreset >= 0, K::pink, 8.0f);
    chip (g, prevR, "<", false, K::pink, 9.0f); chip (g, nextR, ">", false, K::pink, 9.0f);
    g.setFont (num (7.5f)); g.setColour (K::sub);
    g.drawText (juce::String (proc.histIdx + 1) + "/" + juce::String ((int) proc.hist.size()), juce::Rectangle<float> (900, 98, 32, 32), juce::Justification::centred);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (proc.curPreset >= 0 ? U ("idea: ") + fluxPresets()[(size_t) proc.curPreset].name : U ("casuale: tutto nuovo (shift: anche i suoni)  |  nuova idea: parti nuove"), juce::Rectangle<float> (598, 131, 362, 10), juce::Justification::centredLeft);
    // ---------------- 3 porta fuori
    chip (g, playR, proc.v ("play") > 0.5f ? "ANTEPRIMA ON" : "ANTEPRIMA", proc.v ("play") > 0.5f, K::mint, 8.0f);
    chip (g, fmtR.withWidth (fmtR.getWidth() / 2 - 1), "MIDI", ! proc.fmtWav, K::mint, 8.0f);
    chip (g, fmtR.withTrimmedLeft (fmtR.getWidth() / 2 + 1), "WAV", proc.fmtWav, K::mint, 8.0f);
    chip (g, midiR, U ("TUTTO \xe2\x87\xa2"), dragging && dragLane == -1, K::mint, 8.5f);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (proc.fmtWav ? U ("trascina TUTTO o una corsia: esce un WAV") : U ("trascina TUTTO o una corsia: esce un MIDI"), juce::Rectangle<float> (984, 131, 260, 10), juce::Justification::centredLeft);
    // ---------------- corsie
    g.setFont (f (8.0f)); g.setColour (K::faint);
    { const int nt = (int) proc.tips().size(); chip (g, tipsR, U ("CONSIGLI (") + juce::String (nt) + ")", tipsOpen, K::amber, 7.0f); }
    if (proc.secDiff) { g.setFont (cap (6.5f)); g.setColour (K::sub); g.drawText (U ("QUI: L'HOOK  |  STROFA, PRE, BRIDGE: PARTI LORO"), juce::Rectangle<float> (300, 162, 168, 14), juce::Justification::centredLeft, true); }
    if (proc.fixedOn) chip (g, fixR, U ("COSTRUITO SU: ") + proc.fixedName.toUpperCase() + U ("   \xc3\x97"), true, K::cyan, 6.5f);
    else g.drawText (U ("\xe2\x9f\xb3 = varianti  |  trascina la corsia = esporta"), juce::Rectangle<float> (600, 164, 290, 12), juce::Justification::centredRight);
    const double ppq = proc.uiPpq.load(); const int curBar = (int) std::floor (ppq / BPB), base = (curBar / BARS) * BARS;
    g.setFont (num (8.0f)); g.setColour (K::faint);
    for (int b = 0; b < BARS; ++b) g.drawText (juce::String (base + b + 1), juce::Rectangle<float> (laneR[BASS].getX() + laneR[BASS].getWidth() * b / BARS + 3, laneR[BASS].getY() - 11, 40, 10), juce::Justification::centredLeft);
    BarEvents be[BARS];
    for (int b = 0; b < BARS; ++b)
    {
        Macros mm; BarCtx bc; proc.barFor (base + b, mm, bc); juce::uint32 sd = proc.seed.load();
        if (proc.abOriginal.load()) { mm = { 0.5f, 0.5f, 0.0f, 0.0f, 0.0f }; bc = {}; sd = 1; }
        renderBar (*S, mm, sd, base + b, be[b], &bc);
    }
    const bool songOn = proc.v ("song") > 0.5f; (void) M;
    const bool drum1 = proc.v ("drum1") > 0.5f;
    for (int l = 0; l < NL; ++l)
    {
        if (l <= PERC) continue;   // la batteria e' nel sequencer
        auto r = laneR[l]; const bool mu = proc.laneOff (l); const auto c = laneCol (l).withMultipliedAlpha (mu ? 0.45f : 1.0f);
        // nome e suono (clic = menu del suono)
        const auto nr = nameR[l];
        g.setColour (c.withAlpha (0.07f)); g.fillRoundedRectangle (nr, 5);
        g.setFont (f (10.0f, 1)); g.setColour (mu ? K::faint : K::ink); g.drawText (laneName (l), nr.withTrimmedLeft (8).withTrimmedRight (34).withHeight (15).translated (0, 1), juce::Justification::centredLeft);
        for (int d = 0; d < 2; ++d)
        {   // cambia suono: freccia indietro / avanti
            const auto ar = d ? nextSndR (l) : prevSndR (l); const bool hov = ar.contains (getMouseXYRelative().toFloat() / scaler.s);
            g.setColour (c.withAlpha (hov ? 0.28f : 0.12f)); g.fillRoundedRectangle (ar, 3);
            juce::Path p; const float cx = ar.getCentreX(), cy = ar.getCentreY(), s = d ? 1.0f : -1.0f;
            p.startNewSubPath (cx - 2 * s, cy - 3.5f); p.lineTo (cx + 2 * s, cy); p.lineTo (cx - 2 * s, cy + 3.5f);
            g.setColour (hov ? K::ink : c); g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        { const auto& ls = (*snd)[(size_t) l]; g.setFont (f (7.5f)); g.setColour (c);
          g.drawText ((ls.folder.isNotEmpty() ? U ("\xe2\x96\xb8 ") : juce::String()) + soundLabel (l, ls).toUpperCase() + (std::abs (ls.gainDb) > 0.1f ? juce::String (" ") + (ls.gainDb > 0 ? "+" : "") + juce::String (juce::roundToInt (ls.gainDb)) : juce::String()), nr.withTrimmedLeft (8).withTrimmedRight (34).withTrimmedTop (15).withHeight (11), juce::Justification::centredLeft, true); }
        chip (g, muteR[l], mu ? "OFF" : "ON", ! mu, K::mint, 6.0f); chip (g, varLR[l], "V", S->var[(size_t) l], K::amber, 7.0f); chip (g, diceR[l], U ("\xe2\x9f\xb3"), false, K::pink, 7.5f);
        { const bool lk = proc.lockLane[(size_t) l]; if (lk) { g.setColour (K::cyan.withAlpha (0.15f)); g.fillRoundedRectangle (lockR[l], 4); } padlock (g, lockR[l], lk, K::cyan); }
        g.setFont (num (7.0f)); g.setColour (c); g.drawText (juce::String (drum1 && isDrum (l) ? 1 : l + 1), juce::Rectangle<float> (262, r.getY(), 26, r.getHeight()), juce::Justification::centred);
        // il rullo
        g.setColour (K::hi.withAlpha (dragging && dragLane == l ? 0.10f : 0.035f)); g.fillRoundedRectangle (r, 4);
        for (int b = 1; b < BARS * BPB; ++b) { g.setColour (K::hi.withAlpha (b % BPB == 0 ? 0.13f : 0.035f)); g.fillRect (r.getX() + r.getWidth() * b / (BARS * BPB), r.getY(), 1.0f, r.getHeight()); }
        g.saveState(); g.reduceClipRegion (r.toNearestInt());
        int lo = 127, hi = 0; for (auto& n : S->lane[(size_t) l]) { lo = juce::jmin (lo, n.note); hi = juce::jmax (hi, n.note); }
        auto yOf = [&] (int note) { return hi > lo ? r.getBottom() - 5 - (r.getHeight() - 9) * (note - lo) / (float) juce::jmax (1, hi - lo) : r.getCentreY() - 2; };
        for (auto& n : S->lane[(size_t) l]) { g.setColour (c.withAlpha (0.16f)); g.fillRect (r.getX() + r.getWidth() * n.t / (BARS * BPB), yOf (n.note), juce::jmax (2.0f, r.getWidth() * n.len / (BARS * BPB)), 3.5f); }
        if (! mu || songOn)
            for (int b = 0; b < BARS; ++b)
                for (int k = 0; k < be[b].n; ++k) if (be[b].ev[k].lane == l)
                {
                    const auto& e = be[b].ev[k]; const float x = r.getX() + r.getWidth() * (b * BPB + e.t) / (BARS * BPB);
                    g.setColour (c.withAlpha (0.35f + 0.6f * e.vel / 127.0f)); g.fillRect (x, yOf (juce::jlimit (lo, juce::jmax (lo, hi), e.note)), juce::jmax (2.0f, r.getWidth() * e.len / (BARS * BPB) - 1), 3.5f);
                }
        g.restoreState();
        if (S->lane[(size_t) l].empty()) { g.setFont (f (7.5f)); g.setColour (K::faint); g.drawText (U ("vuota: trascina un .mid o premi \xe2\x9f\xb3"), r.reduced (8, 0), juce::Justification::centredLeft); }
    }
    if (proc.uiPlaying.load()) { const float x = laneR[BASS].getX() + laneR[BASS].getWidth() * (float) std::fmod (ppq, (double) BARS * BPB) / (BARS * BPB); g.setColour (K::ink.withAlpha (0.7f)); g.fillRect (x, laneR[BASS].getY() - 4, 1.5f, laneR[NL - 1].getBottom() - laneR[BASS].getY() + 8); }
    paintSeq (g, be, base);
    if (proc.vars.open) paintVariants (g);
    else if (tipsOpen) paintTips (g);
    else if (proc.anOpen) paintAnalysis (g);
    else if (editLane >= 0) paintEditor (g);
    else
    {
    chip (g, drumR, drum1 ? "BATTERIA TUTTA SU CH 1" : "OGNI CORSIA SUL SUO CANALE", drum1, K::amber, 7.5f);
    chip (g, kitR, "KIT CASUALE", false, K::mint, 8.0f);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.setColour (info.isNotEmpty() ? K::ink : K::faint);
    g.drawText (info.isNotEmpty() ? info : U ("batteria: clic = passo, su/giu' = velocity, tasto destro = roll  |  rullo = modifica note"), juce::Rectangle<float> (436, 630, 456, 22), juce::Justification::centredLeft, true);
    }
    // ---------------- 4 fallo vivere
    chip (g, varR, "VARIATE", flash > 0, K::amber, 10.0f);
    chip (g, abR, proc.abOriginal.load() ? "ORIG." : "A / B", proc.abOriginal.load(), K::red, 8.0f);
    auto slider = [&g] (juce::Rectangle<float> r, float v01, const juce::String& t, juce::Colour c)
    {
        g.setColour (K::lo.withAlpha (0.5f)); g.fillRoundedRectangle (r, 6);
        g.setColour (c.withAlpha (0.32f)); g.fillRoundedRectangle (r.withWidth (r.getWidth() * juce::jlimit (0.0f, 1.0f, v01)), 6);
        g.setFont (f (8.5f)); g.setColour (K::ink); g.drawText (t, r, juce::Justification::centred);
    };
    slider (humR, proc.v ("human"), U ("UMANITA' ") + juce::String (juce::roundToInt (proc.v ("human") * 100)) + "%", K::amber);
    const int playPart = proc.uiPart.load(); const auto sg = proc.song();
    const int cs = songOn && playPart >= 0 && playPart < (int) sg->size() ? (*sg)[(size_t) playPart].sec : juce::roundToInt (proc.v ("section"));
    for (int s2 = 0; s2 < NSEC; ++s2) chip (g, secR[s2], secShort (s2), cs == s2, K::amber, 6.5f);
    for (int m = 0; m < 8; ++m) chip (g, memR[m], juce::String (m + 1), proc.mem[(size_t) m].used, K::amber, 8.5f);
    // ---------------- relazioni
    {
        static const juce::Colour* rc[kRuleTypes] = { &K::red, &K::cyan, &K::amber, &K::mint };
        ruleUI.clear(); float y = 500;
        for (size_t i = 0; i < S->rules.size() && i < 7; ++i)
        {
            const auto& rr = S->rules[i]; RuleUI u;
            u.on = { 928, y, 26, 18 }; u.from = { 958, y, 76, 18 }; u.to = { 1050, y, 76, 18 }; u.type = { 1130, y, 96, 18 }; u.del = { 1230, y, 16, 18 };
            chip (g, u.on, rr.on ? "ON" : "-", rr.on, K::mint, 6.5f);
            chip (g, u.from, laneName (rr.from), false, laneCol (rr.from), 6.5f);
            g.setFont (f (10.0f)); g.setColour (K::sub); g.drawText (">", juce::Rectangle<float> (1034, y, 16, 18), juce::Justification::centred);
            chip (g, u.to, laneName (rr.to), false, laneCol (rr.to), 6.5f);
            chip (g, u.type, ruleName (rr.type), true, *rc[rr.type], 6.0f);
            chip (g, u.del, "X", false, K::red, 6.5f);
            ruleUI.push_back (u); y += 22;
        }
        chip (g, addR, "+ REGOLA", false, K::violet, 7.0f);
    }
    // ---------------- suono
    chip (g, soundR, proc.v ("sound") > 0.5f ? U ("SUONO ACCESO") : U ("SUONO SPENTO"), proc.v ("sound") > 0.5f, K::mint, 8.0f);
    slider (volR, (proc.v ("vol") + 30.0f) / 36.0f, "VOL " + juce::String (proc.v ("vol"), 1) + " dB", K::mint);
    slider (fxR, proc.v ("fx"), U ("EFFETTI ") + juce::String (juce::roundToInt (proc.v ("fx") * 100)) + "%", K::mint);
    // ---------------- 5 brano
    chip (g, songOnR, songOn ? U ("SEGUE IL BRANO") : U ("SEGUI IL BRANO: NO"), songOn, K::pink, 7.5f);
    chip (g, formR, U ("FORMA: ") + (proc.songForm >= 0 && proc.songForm < (int) songForms().size() ? juce::String (songForms()[(size_t) proc.songForm].name) : U ("MIA")) + "  v", false, K::pink, 7.5f);
    chip (g, addPartR, "+ SEZIONE", false, K::pink, 7.5f);
    chip (g, songDragR, U ("BRANO \xe2\x87\xa2"), dragging && dragLane == -3, K::mint, 8.0f);
    {
        const int tot = songBars (*sg); const double bpm = juce::jmax (40.0, proc.uiBpm.load()); const int secs = (int) std::round (tot * 4 * 60.0 / bpm);
        g.setFont (num (7.5f)); g.setColour (K::faint);
        chip (g, secDiffR, proc.secDiff ? U ("SEZIONI DIVERSE") : U ("SEZIONI UGUALI"), proc.secDiff, K::pink, 7.0f);
        g.drawText (juce::String (tot) + " battute  " + juce::String (secs / 60) + ":" + juce::String (secs % 60).paddedLeft ('0', 2), juce::Rectangle<float> (790, 764, 98, 12), juce::Justification::centredRight);
        partR.clear(); float x = timelineR.getX(); const float pxb = timelineR.getWidth() / (float) juce::jmax (1, tot);
        static const juce::Colour* sc[NSEC] = { &K::cyan, &K::violet, &K::pink, &K::amber, &K::cyan, &K::mint, &K::blue };
        for (int i = 0; i < (int) sg->size(); ++i)
        {
            const auto& P = (*sg)[(size_t) i]; const float w = P.bars * pxb; juce::Rectangle<float> r (x, timelineR.getY(), w - 2, timelineR.getHeight()); partR.push_back (r); x += w;
            const auto c = *sc[P.sec]; const bool now = songOn && i == playPart;
            g.setColour (c.withAlpha (now ? 0.45f : 0.18f)); g.fillRoundedRectangle (r, 5); g.setColour (c.withAlpha (now ? 1.0f : 0.55f)); g.drawRoundedRectangle (r, 5, now ? 1.6f : 1.0f);
            g.setFont (cap (w < 40 ? 5.5f : 7.0f)); g.setColour (K::ink); g.drawText (secShort (P.sec), r.withTrimmedBottom (r.getHeight() * 0.45f), juce::Justification::centred, true);
            g.setFont (num (7.0f)); g.setColour (c); g.drawText (juce::String (P.bars), r.withTrimmedTop (r.getHeight() * 0.5f), juce::Justification::centred);
        }
        if (songOn && proc.uiPlaying.load() && tot > 0)
        {
            const double b = std::fmod (proc.uiPpq.load() / BPB, (double) tot); const float px = timelineR.getX() + (float) b * pxb;
            g.setColour (K::ink); g.fillRect (px, timelineR.getY() - 3, 1.5f, timelineR.getHeight() + 6);
        }
        g.setFont (f (7.0f)); g.setColour (K::faint);
        g.drawText (U ("clic su una sezione: tipo, lunghezza, sposta, togli  |  i passaggi (fill, salita, stop, arrivo) li fa Flux"), juce::Rectangle<float> (40, 764, 848, 12), juce::Justification::centredLeft);
    }
    {
        const int rt = proc.uiFollowRoot.load(); const bool fo = proc.v ("follow") > 0.5f;
        chip (g, followR, fo ? (rt >= 0 ? U ("SEGUE LA TASTIERA: ") + keyNames[rt] : U ("SEGUI LA TASTIERA: ACCESO")) : U ("SEGUI LA TASTIERA: SPENTO"), fo, K::violet, 8.0f);
    }
    g.setFont (f (7.0f)); g.setColour (K::faint);
    g.drawText (U ("riverbero e delay per corsia: clic sul nome"), juce::Rectangle<float> (932, 764, 312, 12), juce::Justification::centredLeft);
    if (dropHover) paintDrop (g);
}
void Editor::paintDrop (juce::Graphics& g)
{
    // trascinando un file: tutta la finestra lo accetta; sopra una corsia lo carica li', altrove Flux lo ascolta
    const auto p = dropPos / scaler.s;
    if (editLane < 0 && ! proc.anOpen && juce::Rectangle<float> (62, seqGridR.getY(), 828, seqGridR.getHeight()).contains (p))
    {
        const int row = juce::jlimit (0, kDR - 1, (int) ((p.y - seqGridR.getY()) / 17.0f)); const auto r = seqRowR (row).withLeft (60).expanded (3, 2);
        g.setColour (rowCol (row).withAlpha (0.2f)); g.fillRoundedRectangle (r, 5); g.setColour (rowCol (row)); g.drawRoundedRectangle (r, 5, 2.0f);
        g.setFont (cap (7.5f)); g.setColour (K::ink); g.drawText (U ("RILASCIA: AUDIO = SUONO DI ") + rowName (row) + U ("  |  .MID = TUTTA LA BATTERIA"), r.withTrimmedLeft (230), juce::Justification::centred);
        return;
    }
    int lane = -1; for (int l = 0; l < NL; ++l) if (laneR[l].expanded (0, 2).contains (p) || nameR[l].expanded (0, 2).contains (p)) lane = l;
    if (lane >= 0 && editLane < 0 && ! proc.anOpen)
    {
        const auto r = laneR[lane].getUnion (nameR[lane]).expanded (4, 3);
        g.setColour (laneCol (lane).withAlpha (0.18f)); g.fillRoundedRectangle (r, 6); g.setColour (laneCol (lane)); g.drawRoundedRectangle (r, 6, 2.0f);
        g.setFont (cap (8.5f)); g.setColour (K::ink); g.drawText (U ("RILASCIA: .MID = PATTERN DI ") + laneName (lane) + U ("  |  AUDIO = SUO SUONO"), r.withTrimmedLeft (240), juce::Justification::centred);
        return;
    }
    const juce::Rectangle<float> r (24, 152, 880, 512);
    g.setColour (K::bg0.withAlpha (0.86f)); g.fillRoundedRectangle (r, 14);
    juce::Path border; border.addRoundedRectangle (r.reduced (10), 12); juce::Path dashed; const float dl[2] = { 10, 7 };
    juce::PathStrokeType (2.0f).createDashedStroke (dashed, border, dl, 2); g.setColour (K::cyan); g.fillPath (dashed);
    g.setFont (big (22.0f)); g.setColour (K::cyan); g.drawText (U ("RILASCIA QUI"), r.withTrimmedBottom (60), juce::Justification::centred);
    g.setFont (f (11.0f)); g.setColour (K::ink);
    g.drawText (U ("Flux ascolta il file (MIDI o audio): tonalita', tempo, giro, batteria. Poi costruisce intorno."), r.withTrimmedTop (60), juce::Justification::centred);
    g.setFont (f (9.0f)); g.setColour (K::sub);
    g.drawText (U ("sopra una corsia invece lo carica in quella corsia"), r.withTrimmedTop (110), juce::Justification::centred);
}
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; dragging = false; auto S = proc.snap();
    if (themeR.contains (p)) { skin::cycle(); bg = {}; std::function<void (juce::Component*)> all = [&all] (juce::Component* c) { c->repaint(); for (auto* q : c->getChildren()) all (q); }; all (this); return; }
    juce::Component::SafePointer<Editor> sp0 (this);
    if (lockOf (grooveR).contains (p)) { proc.lockGroove = ! proc.lockGroove; repaint(); return; }
    if (lockOf (giroR).contains (p)) { proc.lockGiro = ! proc.lockGiro; repaint(); return; }
    if (lockOf (keyR).contains (p)) { proc.lockKey = ! proc.lockKey; repaint(); return; }
    if (presetR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub; const auto& P = fluxPresets();
        for (int i = 0; i < (int) P.size(); ++i) sub[famOfGroove (jpg::styleIndex (P[(size_t) i].groove))].addItem (1 + i, P[(size_t) i].name, true, proc.curPreset == i);
        m.addSectionHeader (U ("IDEE PRONTE  (groove, giro, macro e forma del brano)"));
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; sp0->proc.loadPreset (r - 1); sp0->repaint(); });
        return;
    }
    if (songOnR.contains (p)) { proc.setV ("song", proc.v ("song") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (formR.contains (p))
    {
        juce::PopupMenu m; const auto& F = songForms();
        for (int i = 0; i < (int) F.size(); ++i) { juce::StringArray d; for (auto& q : F[(size_t) i].parts) d.add (secShort (q.sec)); m.addItem (1 + i, juce::String (F[(size_t) i].name) + "   " + d.joinIntoString (" "), true, proc.songForm == i); }
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; sp0->proc.songForm = r - 1; sp0->proc.setSong (songForms()[(size_t) (r - 1)].parts); sp0->repaint(); });
        return;
    }
    if (addPartR.contains (p)) { auto s = *proc.song(); if (s.size() < 24) s.push_back ({ S_STROFA, 8 }); proc.setSong (s); proc.songForm = -1; repaint(); return; }
    for (int i = 0; i < (int) partR.size(); ++i) if (partR[(size_t) i].contains (p)) { partMenu (i); return; }
    if (grooveR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub;
        const auto& D = jpg::dstyles();
        for (int i = 0; i < (int) D.size(); ++i) sub[famOf (D[(size_t) i])].addItem (1 + i, juce::String (D[(size_t) i].name), true, proc.groove == i);
        m.addSectionHeader (U ("GROOVE  (per famiglia: ognuna ha il suo arrangiamento)"));
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        m.addSeparator(); m.addItem (999, "VUOTO", true, proc.groove < 0);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; auto S2 = sp0->proc.snap(); sp0->proc.loadGroove (r == 999 ? -1 : r - 1, -1, S2->key, S2->minor, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (giroR.contains (p))
    {
        juce::PopupMenu m, adatti; std::map<juce::String, juce::PopupMenu> sub; std::vector<juce::String> order;
        const auto& B = jpg::progBank(); const auto& D = jpg::dstyles();
        m.addItem (999, U ("AUTO (adatto al groove)"), true, proc.giro < 0);
        for (int i = 0; i < (int) B.size(); ++i)
        {
            const auto lab = juce::String (B[(size_t) i].name) + (B[(size_t) i].minor ? "  (min)" : "  (magg)");
            if (proc.groove >= 0 && proc.groove < (int) D.size() && giroFits (B[(size_t) i], D[(size_t) proc.groove])) adatti.addItem (1 + i, lab, true, proc.giro == i);
            const juce::String gn (B[(size_t) i].genre); if (! sub.count (gn)) order.push_back (gn); sub[gn].addItem (1 + i, lab, true, proc.giro == i);
        }
        m.addSubMenu (U ("Adatti a questo groove"), adatti); m.addSeparator(); m.addSectionHeader ("Tutti i giri");
        for (auto& gn : order) m.addSubMenu (gn, sub[gn]);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; auto S2 = sp0->proc.snap(); const int gi = r == 999 ? -1 : r - 1;
            const bool mn = gi >= 0 ? jpg::progBank()[(size_t) gi].minor : S2->minor; sp0->proc.loadGroove (sp0->proc.groove, gi, S2->key, mn, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (keyR.contains (p))
    {
        juce::PopupMenu m, mn, mj; for (int k = 0; k < 12; ++k) { mn.addItem (1 + k, juce::String (keyNames[k]) + " minore", true, S->minor && S->key == k); mj.addItem (101 + k, juce::String (keyNames[k]) + " maggiore", true, ! S->minor && S->key == k); }
        m.addSectionHeader (U ("TONALITA' (stesso groove, parti nella nuova scala)")); m.addSubMenu ("Minore", mn); m.addSubMenu ("Maggiore", mj);
        m.showMenuAsync (menuOpts(), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; sp0->proc.loadGroove (sp0->proc.groove, sp0->proc.giro, (r - 1) % 100, r < 100, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (halfR.contains (p)) { proc.loadGroove (proc.groove, proc.giro, S->key, S->minor, ! proc.half); repaint(); return; }
    if (casR.contains (p)) { proc.casuale (e.mods.isShiftDown()); flash = 8; repaint(); return; }
    if (ideaR.contains (p)) { proc.newIdea(); flashIdea = 8; repaint(); return; }
    if (prevR.contains (p)) { proc.histStep (-1); repaint(); return; }
    if (nextR.contains (p)) { proc.histStep (1); repaint(); return; }
    if (kitR.contains (p) && editLane < 0) { proc.randomKit (proc.kitSource); repaint(); return; }
    if (fmtR.contains (p)) { proc.fmtWav = p.x > fmtR.getCentreX(); info = proc.fmtWav ? U ("Trascinando esce un WAV (48 kHz, 24 bit) con i suoni di Flux.") : U ("Trascinando esce un MIDI."); repaint(); return; }
    if (playR.contains (p)) { proc.setV ("play", proc.v ("play") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (varR.contains (p)) { proc.variate(); flash = 8; repaint(); return; }
    if (humR.contains (p)) { humStart = proc.v ("human"); if (e.getNumberOfClicks() > 1) proc.setV ("human", 0.5f); return; }
    if (fxR.contains (p)) { fxStart = proc.v ("fx"); if (e.getNumberOfClicks() > 1) proc.setV ("fx", 1.0f); return; }
    if (abR.contains (p)) { proc.abOriginal = ! proc.abOriginal.load(); repaint(); return; }
    if (soundR.contains (p)) { proc.setV ("sound", proc.v ("sound") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (followR.contains (p)) { proc.setV ("follow", proc.v ("follow") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (volR.contains (p)) { volStart = proc.v ("vol"); if (e.getNumberOfClicks() > 1) proc.setV ("vol", -6); return; }
    if (drumR.contains (p) && editLane < 0) { proc.setV ("drum1", proc.v ("drum1") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    downLane = -1;
    if (proc.vars.open && edR.contains (p)) { varMouseDown (e, p); return; }
    if (tipsOpen && edR.contains (p)) { tipsMouseDown (p); return; }
    if (tipsR.contains (p)) { tipsOpen = ! tipsOpen; if (tipsOpen) tipList = proc.tips(); repaint(); return; }
    if (secDiffR.contains (p)) { proc.secDiff = ! proc.secDiff; if (proc.secDiff) proc.buildSectionPatterns(); info = proc.secDiff ? U ("Strofa, pre-hook e bridge hanno parti loro: il brano non ripete sempre le stesse 8 battute.") : U ("Tutte le sezioni usano lo stesso pattern."); repaint(); return; }
    if (proc.anOpen && edR.contains (p)) { anMouseDown (p); return; }
    if (capR.contains (p))
    {
        const int cs = proc.capState.load();
        if (cs == 0) { proc.capState = 1; info = U ("Metti la clip MIDI sulla traccia di Flux (o un'altra traccia con MIDI To = Flux) e premi play: Flux ascolta 8 battute e poi la analizza."); }
        else if (cs == 1) { proc.capState = 0; info = {}; }
        else proc.capState = 3;   // basta cosi': analizza quello che ha sentito
        repaint(); return;
    }
    if (openFileR.contains (p))
    {
        chooser = std::make_unique<juce::FileChooser> (U ("Un MIDI o un audio da cui partire"), juce::File(), "*.mid;*.midi;*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        juce::Component::SafePointer<Editor> sp (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& fc) { if (sp != nullptr && fc.getResult().existsAsFile()) sp->openAnalysis (fc.getResult()); });
        return;
    }
    if (proc.fixedOn && fixR.contains (p)) { proc.clearFixed(); info = U ("Flux non costruisce piu' sul tuo file (le parti restano finche' non generi di nuovo)."); repaint(); return; }
    if (editLane >= 0 && edR.contains (p)) { edMouseDown (e, p); return; }
    if (editLane < 0 && ! proc.anOpen && seqMouseDown (e, p)) return;
    for (int l = 0; l < NL; ++l) if (editLane < 0 && ! proc.anOpen && laneR[l].contains (p)) { downLane = l; return; }
    if (editLane < 0 && (drumR.contains (p) || kitR.contains (p))) {}
    for (int l = 0; l < NL; ++l)
    {
        if (editLane >= 0) break;
        if (prevSndR (l).contains (p) || nextSndR (l).contains (p))
        {
            proc.stepSound (l, nextSndR (l).contains (p) ? 1 : -1);
            info = juce::String (laneName (l)) + ": " + soundLabel (l, (*proc.sounds())[(size_t) l]) + ((*proc.sounds())[(size_t) l].folder.isNotEmpty() ? U ("  (dalla cartella)") : juce::String());
            repaint(); return;
        }
        if (nameR[l].contains (p)) { soundMenu (l); return; }
        if (muteR[l].contains (p))
        {
            proc.toggleLane (l);
            info = juce::String (laneName (l)) + (proc.laneOff (l) ? " spenta" : " accesa") + (proc.v ("song") > 0.5f ? U (" nella sezione ") + secName (proc.shownSection()) + U (" del brano") : U (" (anche nella sezione ") + secName (juce::roundToInt (proc.v ("section"))) + ")");
            repaint(); return;
        }
        if (varLR[l].contains (p)) { proc.edit ([l] (Snap& s) { s.var[(size_t) l] = ! s.var[(size_t) l]; }); repaint(); return; }
        if (lockR[l].contains (p)) { proc.lockLane[(size_t) l] = ! proc.lockLane[(size_t) l]; repaint(); return; }
        if (diceR[l].contains (p)) { openVariants (l); return; }
    }
    for (int s2 = 0; s2 < NSEC; ++s2) if (secR[s2].contains (p))
    {
        proc.selectSection (s2);
        juce::StringArray off; for (int l = 0; l < NL; ++l) if (proc.sections[(size_t) s2].mute[(size_t) l] && ! proc.snap()->lane[(size_t) l].empty()) off.add (laneName (l));
        info = juce::String (secName (s2)) + (off.isEmpty() ? U (": suona tutto") : U (": spente ") + off.joinIntoString (", ")) + (proc.v ("song") > 0.5f ? U ("  (il brano sceglie da solo: spegni SEGUI IL BRANO per sentirla ferma)") : juce::String());
        repaint(); return;
    }
    for (int m = 0; m < 8; ++m) if (memR[m].contains (p)) { if (e.mods.isShiftDown()) proc.storeMem (m); else proc.recallMem (m); repaint(); return; }
    if (addR.contains (p)) { proc.edit ([] (Snap& s) { if (s.rules.size() < 7) s.rules.push_back ({ MEL, ARP, DIRADA, true }); }); repaint(); return; }
    juce::Component::SafePointer<Editor> sp (this);
    for (size_t i = 0; i < ruleUI.size(); ++i)
    {
        const auto& u = ruleUI[i];
        if (u.on.contains (p)) { proc.edit ([i] (Snap& s) { s.rules[i].on = ! s.rules[i].on; }); repaint(); return; }
        if (u.del.contains (p)) { proc.edit ([i] (Snap& s) { s.rules.erase (s.rules.begin() + (long) i); }); repaint(); return; }
        if (u.from.contains (p) || u.to.contains (p))
        {
            const bool from = u.from.contains (p); juce::PopupMenu m; for (int l = 0; l < NL; ++l) m.addItem (1 + l, laneName (l));
            m.showMenuAsync (menuOpts(), [sp, i, from] (int r) { if (sp == nullptr || r <= 0) return; sp->proc.edit ([i, from, r] (Snap& s) { if (i < s.rules.size()) (from ? s.rules[i].from : s.rules[i].to) = r - 1; }); sp->repaint(); });
            return;
        }
        if (u.type.contains (p))
        {
            juce::PopupMenu m; for (int t = 0; t < kRuleTypes; ++t) m.addItem (1 + t, juce::String (ruleName (t)) + "  -  " + U (ruleDesc (t)));
            m.showMenuAsync (menuOpts(), [sp, i] (int r) { if (sp == nullptr || r <= 0) return; sp->proc.edit ([i, r] (Snap& s) { if (i < s.rules.size()) s.rules[i].type = r - 1; }); sp->repaint(); });
            return;
        }
    }
}
void Editor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = e.getMouseDownPosition().toFloat() / scaler.s;
    if (seqMode > 0) { seqMouseDrag (e.position / scaler.s); return; }
    if (proc.vars.open && varDragRow >= 0 && ! dragging && e.getDistanceFromDragStart() > 6)
    {   // trascina una variante nella DAW (come Spawn)
        proc.auditionVariant (varDragRow); const int vl = proc.vars.lane;
        auto f = proc.fmtWav ? proc.exportWav (BARS, vl) : proc.exportMidi (BARS, vl); if (! f.existsAsFile()) return;
        dragging = true; juce::Component::SafePointer<Editor> sp (this);
        performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) { sp->dragging = false; sp->varDragRow = -1; sp->repaint(); } });
        return;
    }
    if (editLane >= 0 && edR.contains (p)) { edMouseDrag (e, e.position / scaler.s); return; }
    if (volR.contains (p)) { proc.setV ("vol", juce::jlimit (-30.0f, 6.0f, volStart + e.getDistanceFromDragStartX() / scaler.s * 0.25f - e.getDistanceFromDragStartY() / scaler.s * 0.25f)); repaint(); return; }
    if (humR.contains (p)) { proc.setV ("human", juce::jlimit (0.0f, 1.0f, humStart + e.getDistanceFromDragStartX() / scaler.s / humR.getWidth())); repaint(); return; }
    if (fxR.contains (p)) { proc.setV ("fx", juce::jlimit (0.0f, 1.0f, fxStart + e.getDistanceFromDragStartX() / scaler.s / fxR.getWidth())); repaint(); return; }
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    int lane = -2; if (midiR.contains (p)) lane = -1; else if (songDragR.contains (p)) lane = -3; else if (seqDragR.contains (p) && editLane < 0) lane = -4; else if (editLane < 0) for (int l = 0; l < NL; ++l) if (laneR[l].contains (p)) lane = l;
    downLane = -1;
    if (lane < -1 && lane != -3 && lane != -4) return;
    const bool whole = lane == -3;
    auto f = proc.fmtWav ? proc.exportWav (BARS, whole ? -1 : lane, whole) : proc.exportMidi (BARS, whole ? -1 : lane, whole); if (! f.existsAsFile()) return;
    dragging = true; dragLane = lane; repaint();
    juce::Component::SafePointer<Editor> sp (this);
    performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) { sp->dragging = false; sp->dragLane = -2; sp->repaint(); } });
}
void Editor::soundMenu (int lane)
{
    auto snd = proc.sounds(); const auto& ls = (*snd)[(size_t) lane];
    juce::PopupMenu m, lv;
    m.addSectionHeader (juce::String (laneName (lane)) + U (": suono  (") + soundLabel (lane, ls) + ")");
    for (int v = 0; v < synthCount (lane); ++v) m.addItem (1 + v, U ("Synth: ") + synthName (lane, v), true, ls.kind == 0 && ls.synth == v);
    if (cyTrack (lane) >= 0) m.addItem (50, U ("Cyber casuale (motore di Overclock)"), true, ls.kind == 1);
    const auto pool = proc.userPool (lane);
    m.addItem (51, U ("Dai tuoi campioni, a caso  (") + juce::String ((int) pool.size()) + ")", ! pool.empty(), ls.kind == 2);
    m.addItem (52, U ("Scegli un file..."));
    m.addItem (53, U ("Casuale (synth, cyber o tuoi)"));
    m.addSeparator();
    for (int k = 0; k < 7; ++k) { const int db = -12 + k * 3; lv.addItem (60 + k, (db > 0 ? "+" : "") + juce::String (db) + " dB", true, std::abs (ls.gainDb - (float) db) < 0.5f); }
    m.addSubMenu ("Livello", lv);
    {
        juce::PopupMenu rv, dl; static const float am[4] = { 0.0f, 0.12f, 0.25f, 0.45f }; static const char* an[4] = { "spento", "poco", "medio", "tanto" };
        const float cr = sendRev (lane, ls), cd = sendDly (lane, ls);
        for (int k = 0; k < 4; ++k) { rv.addItem (90 + k, an[k], true, std::abs (cr - am[k]) < 0.02f); dl.addItem (95 + k, an[k], true, std::abs (cd - am[k]) < 0.02f); }
        rv.addItem (94, U ("quello della corsia"), true, ls.rev < 0); dl.addItem (99, U ("quello della corsia"), true, ls.dly < 0);
        m.addSubMenu ("Riverbero", rv); m.addSubMenu ("Delay (ottavo puntato)", dl);
    }
    m.addSeparator();
    m.addItem (54, U ("Scegli una cartella per questa corsia..."));
    if (ls.folder.isNotEmpty()) m.addItem (55, U ("Togli la cartella  (") + juce::File (ls.folder).getFileName() + ")");
    m.addSeparator();
    m.addItem (80, U ("Rifai questa parte"));
    m.addItem (84, U ("Salva questa parte"), ! proc.snap()->lane[(size_t) lane].empty());
    {
        juce::PopupMenu pm; const auto parts = proc.savedParts (lane);
        for (int i = 0; i < (int) parts.size(); ++i) pm.addItem (200 + i, parts[(size_t) i].getFileNameWithoutExtension());
        m.addSubMenu (U ("Carica una parte salvata"), pm, ! parts.empty());
    }
    m.addItem (85, proc.lockLane[(size_t) lane] ? U ("Sblocca (CASUALE e NUOVA IDEA la possono cambiare)") : U ("Blocca (CASUALE e NUOVA IDEA non la toccano)"), true, proc.lockLane[(size_t) lane]);
    m.addItem (81, U ("Modifica le note..."));
    if (! isDrum (lane)) { m.addItem (82, U ("Tutta un'ottava su")); m.addItem (83, U ("Tutta un'ottava giu'")); }
    m.addItem (86, U ("Varianti da ascoltare..."));
    if (lane == MEL) { juce::PopupMenu cm; cm.addItem (300, "AUTO (dal genere)", true, proc.melCharSel < 0); for (int k = 0; k < kMelChars; ++k) cm.addItem (301 + k, melCharName (k), true, proc.melCharSel == k); m.addSubMenu (U ("Carattere della melodia"), cm); }
    juce::PopupMenu src; static const char* sn[] = { "synth e cyber", "misto", "solo i miei campioni", "dalla cartella del kit" };
    for (int s = 0; s < 4; ++s) src.addItem (70 + s, sn[s], s < 3 || proc.kitFolder.isNotEmpty(), proc.kitSource == s);
    src.addSeparator(); src.addItem (75, proc.kitFolder.isEmpty() ? U ("Scegli la cartella del kit...") : U ("Cartella del kit: ") + juce::File (proc.kitFolder).getFileName() + U ("  (cambia...)"));
    m.addSubMenu (U ("KIT CASUALE pesca da"), src);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (laneCol (lane)), [sp, lane] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; LaneSound s = (*P.sounds())[(size_t) lane];
        if (r <= 10) { s.kind = 0; s.synth = r - 1; s.smp = nullptr; P.setSound (lane, s); }
        else if (r == 50) { for (int k = 0; k < 20; ++k) { P.randomSound (lane, 0); if ((*P.sounds())[(size_t) lane].kind == 1) break; } }
        else if (r == 51) { auto pool = P.userPool (lane); for (int k = 0; k < 6 && ! pool.empty(); ++k) if (P.loadLaneFile (lane, pool[(size_t) P.rng.nextInt ((int) pool.size())])) break; }
        else if (r == 52)
        {
            sp->chooser = std::make_unique<juce::FileChooser> ("Suono per " + juce::String (laneName (lane)), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
            sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp, lane] (const juce::FileChooser& fc) { if (sp != nullptr && fc.getResult().existsAsFile()) { sp->proc.loadLaneFile (lane, fc.getResult()); sp->repaint(); } });
        }
        else if (r == 53) P.randomSound (lane, 1);
        else if (r >= 60 && r < 67) { s.gainDb = (float) (-12 + (r - 60) * 3); P.setSound (lane, s); }
        else if (r >= 70 && r < 74) P.kitSource = r - 70;
        else if (r == 54 || r == 75)
        {
            sp->chooser = std::make_unique<juce::FileChooser> (r == 54 ? U ("Cartella di suoni per ") + laneName (lane) : U ("Cartella del kit (Flux divide i suoni per tipo)"), juce::File (s.folder));
            sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [sp, lane, r] (const juce::FileChooser& fc)
            {
                if (sp == nullptr || ! fc.getResult().isDirectory()) return; auto& Q = sp->proc;
                if (r == 54)
                {
                    LaneSound s2 = (*Q.sounds())[(size_t) lane]; s2.folder = fc.getResult().getFullPathName(); Q.setSound (lane, s2);
                    const auto v = Q.folderFiles (lane); if (! v.empty()) Q.loadLaneFile (lane, v[0]);
                    sp->info = juce::String (laneName (lane)) + ": " + juce::String ((int) v.size()) + U (" suoni nella cartella. Le frecce accanto al nome li scorrono.");
                }
                else { const int n = Q.setKitFolder (fc.getResult()); Q.kitSource = 3; sp->info = U ("Cartella del kit: ") + juce::String (n) + U (" suoni divisi per tipo. KIT CASUALE ora pesca da li'."); }
                sp->repaint();
            });
            return;
        }
        else if (r == 55) { s.folder = {}; P.setSound (lane, s); }
        else if (r == 84) { const auto f2 = P.savePart (lane); sp->info = U ("Parte salvata: ") + f2.getFileNameWithoutExtension() + U ("  (Musica > Jackpot > Flux > Parti)"); }
        else if (r >= 200 && r < 260) { const auto parts = P.savedParts (lane); if (r - 200 < (int) parts.size()) { P.remember(); P.importLane (lane, parts[(size_t) (r - 200)]); P.remember(); sp->info = U ("Parte caricata in ") + laneName (lane) + "."; } }
        else if (r == 85) { P.lockLane[(size_t) lane] = ! P.lockLane[(size_t) lane]; }
        else if (r == 86) { sp->openVariants (lane); return; }
        else if (r >= 300 && r <= 300 + kMelChars) { P.melCharSel = r - 301; sp->openVariants (MEL); return; }
        else if (r == 80) P.rerollLane (lane);
        else if (r == 81) sp->openEditor (lane);
        else if (r == 82 || r == 83) P.octave (lane, r == 82 ? 1 : -1);
        else if (r >= 90 && r <= 99)
        {
            static const float am[4] = { 0.0f, 0.12f, 0.25f, 0.45f };
            if (r < 95) s.rev = r == 94 ? -1.0f : am[r - 90]; else s.dly = r == 99 ? -1.0f : am[r - 95];
            P.setSound (lane, s);
        }
        sp->repaint();
    });
}
void Editor::partMenu (int i)
{
    auto sg = proc.song(); if (i < 0 || i >= (int) sg->size()) return;
    const auto P = (*sg)[(size_t) i];
    juce::PopupMenu m, ty, ln;
    for (int k = 0; k < NSEC; ++k) ty.addItem (1 + secAt (k), secName (secAt (k)), true, P.sec == secAt (k));
    for (int b : { 2, 4, 8, 12, 16 }) ln.addItem (100 + b, juce::String (b) + " battute", true, P.bars == b);
    m.addSectionHeader (juce::String (secName (P.sec)) + "  -  " + juce::String (P.bars) + " battute");
    m.addSubMenu ("Tipo", ty); m.addSubMenu ("Lunghezza", ln);
    m.addItem (201, U ("Duplica")); m.addItem (202, U ("Sposta a sinistra"), i > 0); m.addItem (203, U ("Sposta a destra"), i + 1 < (int) sg->size());
    m.addItem (204, U ("Togli"), sg->size() > 1);
    m.addSeparator(); m.addItem (205, U ("Ascolta questa sezione (seleziona le sue macro e corsie)"));
    { bool own = false; for (bool b : proc.secHas[(size_t) P.sec]) own |= b;
      m.addItem (206, own ? U ("Rifai le parti proprie di questa sezione") : U ("Dai a questa sezione parti proprie"));
      m.addItem (207, U ("Usa il pattern principale (nessuna parte propria)"), own); }
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts(), [sp, i] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto s = *sp->proc.song(); if (i >= (int) s.size()) return;
        if (r <= NSEC) s[(size_t) i].sec = r - 1;
        else if (r >= 100 && r < 200) s[(size_t) i].bars = r - 100;
        else if (r == 201) s.insert (s.begin() + i + 1, s[(size_t) i]);
        else if (r == 202) std::swap (s[(size_t) i], s[(size_t) i - 1]);
        else if (r == 203) std::swap (s[(size_t) i], s[(size_t) i + 1]);
        else if (r == 204) s.erase (s.begin() + i);
        else if (r == 205) { sp->proc.selectSection (s[(size_t) i].sec); sp->repaint(); return; }
        else if (r == 206) { auto& Q = sp->proc; const int sc = s[(size_t) i].sec; Q.secDiff = true; Q.rebuildSection (sc);
            bool own = false; for (bool b : Q.secHas[(size_t) sc]) own |= b;
            if (! own) { Q.secHas[(size_t) sc][MEL] = true; Q.secOv[(size_t) sc][MEL] = makeFromGroove (Q.groove, Q.giro, Q.snap()->key, Q.snap()->minor, Q.half, (juce::uint32) Q.rng.nextInt() | 1u, Q.fx(), { -1, sc }).lane[MEL]; }
            Q.rebuildSecSnaps(); sp->info = juce::String (secName (sc)) + U (": parti nuove."); sp->repaint(); return; }
        else if (r == 207) { sp->proc.clearSection (s[(size_t) i].sec); sp->repaint(); return; }
        sp->proc.setSong (s); sp->proc.songForm = -1; sp->repaint();
    });
}
void Editor::filesDropped (const juce::StringArray& files, int x, int y)
{
    dropHover = false;
    const auto p = juce::Point<float> ((float) x, (float) y) / scaler.s;
    if (editLane < 0 && ! proc.anOpen && juce::Rectangle<float> (62, seqGridR.getY(), 828, seqGridR.getHeight()).contains (p))
    {
        const int row = juce::jlimit (0, kDR - 1, (int) ((p.y - seqGridR.getY()) / 17.0f)); const juce::File fl (files[0]);
        if (fl.hasFileExtension ("mid;midi"))
        {   // un MIDI di batteria: diventa la batteria del sequencer
            auto A = analyseMidi (fl);
            if (A.ok) { proc.remember(); proc.edit ([&A] (Snap& s) { for (int l = KICK; l <= PERC; ++l) if (A.has[(size_t) l]) s.lane[(size_t) l] = A.lane[(size_t) l]; }); proc.remember(); info = U ("Batteria caricata da ") + fl.getFileName(); }
        }
        else if (proc.loadRowFile (row, fl)) info = juce::String (rowName (row)) + ": " + fl.getFileNameWithoutExtension();
        repaint(); return;
    }
    bool onLane = false; for (int l = 0; l < NL; ++l) onLane |= laneR[l].expanded (0, 2).contains (p) || nameR[l].expanded (0, 2).contains (p);
    if (! onLane || proc.anOpen || editLane >= 0) { if (! files.isEmpty()) openAnalysis (juce::File (files[0])); return; }
    for (int l = 0; l < NL; ++l) if (laneR[l].expanded (0, 2).contains (p) || nameR[l].expanded (0, 2).contains (p))
        for (auto& fn : files)
        {
            const juce::File fl (fn);
            if (fl.hasFileExtension ("mid;midi")) { if (proc.importLane (l, fl)) { info = "Pattern caricato in " + juce::String (laneName (l)) + "."; repaint(); return; } }
            else if (proc.loadLaneFile (l, fl)) { info = "Suono caricato in " + juce::String (laneName (l)) + "."; repaint(); return; }
        }
}
void Editor::timerCallback()
{
    if (bgTheme != skin::cur() && bgTheme >= 0) { skin::apply(); bg = {}; repaint(); }
    for (auto* k : knobs) if (k->animate()) k->repaint();
    if (flash > 0) --flash; if (flashIdea > 0) --flashIdea;
    // spiegazione del tipo di regola sotto il mouse
    const auto mp = getMouseXYRelative().toFloat() / scaler.s; juce::String ni;
    auto S = proc.snap();
    for (size_t i = 0; i < ruleUI.size() && i < S->rules.size(); ++i) if (ruleUI[i].type.contains (mp)) ni = juce::String (ruleName (S->rules[i].type)) + ": " + U (ruleDesc (S->rules[i].type));
    if (ni.isNotEmpty()) info = ni; else if (info.startsWith ("DIRADA") || info.startsWith ("RISPONDE") || info.startsWith ("SEGUE") || info.startsWith ("ROLL")) info = {};
    repaint();
}

// ======================================================================================== modifica delle note
static bool inScaleOf (const Snap& S, int n) { static const int mn[7] = { 0, 2, 3, 5, 7, 8, 10 }, mj[7] = { 0, 2, 4, 5, 7, 9, 11 }; const int pc = ((n - S.key) % 12 + 12) % 12; for (int x : S.minor ? mn : mj) if (x == pc) return true; return false; }
static int snapScale (const Snap& S, int n, int dir) { if (inScaleOf (S, n)) return n; for (int d = 1; d < 3; ++d) { if (inScaleOf (S, n + (dir >= 0 ? d : -d))) return n + (dir >= 0 ? d : -d); if (inScaleOf (S, n - (dir >= 0 ? d : -d))) return n - (dir >= 0 ? d : -d); } return n; }
void Editor::openEditor (int lane)
{
    editLane = lane; edNotes = proc.snap()->lane[(size_t) lane]; sel.clear(); edMode = 0; edChanged = false; edRange();
    edDnR = { 300, 162, 84, 22 }; edUpR = { 388, 162, 84, 22 }; edGridChipR = { 476, 162, 92, 22 }; edScaleR = { 572, 162, 92, 22 }; edDelR = { 668, 162, 80, 22 }; edAllR = { 752, 162, 50, 22 }; edDoneR = { 806, 162, 86, 22 };
    info = U ("Modifica: trascina per spostare, bordo destro per allungare, doppio clic per aggiungere, alt+clic per togliere, shift+trascina = di ottava");
    grabKeyboardFocus(); repaint();
}
void Editor::closeEditor() { editLane = -1; sel.clear(); info = {}; repaint(); }
void Editor::edRange()
{
    if (isDrum (editLane)) { edLo = 34; edHi = 52; return; }
    int lo = 127, hi = 0; for (auto& n : edNotes) { lo = juce::jmin (lo, n.note); hi = juce::jmax (hi, n.note); }
    if (lo > hi) { lo = editLane == BASS ? 28 : 55; hi = lo + 24; }
    lo -= 4; hi += 4; while (hi - lo < 24) { --lo; ++hi; }
    edLo = juce::jlimit (0, 100, lo); edHi = juce::jlimit (edLo + 12, 127, hi);
}
void Editor::edCommit()
{
    const int l = editLane; auto v = edNotes;
    proc.edit ([l, v] (Snap& s) { s.lane[(size_t) l] = v; });
    proc.remember(); edChanged = false;
}
int Editor::edNoteAt (juce::Point<float> p, bool& edge) const
{
    edge = false;
    for (int i = (int) edNotes.size() - 1; i >= 0; --i)
    {
        const auto& n = edNotes[(size_t) i];
        juce::Rectangle<float> r (edX (n.t), edY (n.note), juce::jmax (4.0f, edX (n.t + n.len) - edX (n.t)), edRowH());
        if (r.expanded (1, 1).contains (p)) { edge = p.x > r.getRight() - juce::jmin (6.0f, r.getWidth() * 0.4f); return i; }
    }
    return -1;
}
void Editor::paintEditor (juce::Graphics& g)
{
    auto S = proc.snap(); const auto c = laneCol (editLane);
    g.setColour (K::bg0); g.fillRoundedRectangle (edR, 14);
    panel (g, edR, c, true);
    g.setFont (cap (9.5f)); g.setColour (c); g.drawText (U ("MODIFICA  //  ") + laneName (editLane), juce::Rectangle<float> (42, 164, 250, 18), juce::Justification::centredLeft);
    chip (g, edDnR, U ("OTTAVA -"), false, c, 7.5f); chip (g, edUpR, U ("OTTAVA +"), false, c, 7.5f);
    chip (g, edGridChipR, edGrid > 0.4f ? "GRIGLIA 1/8" : edGrid > 0.2f ? "GRIGLIA 1/16" : edGrid > 0.15f ? "GRIGLIA 1/16T" : "GRIGLIA 1/32", false, K::sub, 7.0f);
    chip (g, edScaleR, edScale ? "IN SCALA" : "LIBERO", edScale, K::cyan, 7.5f);
    chip (g, edDelR, "CANCELLA", false, K::red, 7.5f); chip (g, edAllR, "TUTTE", false, K::sub, 7.0f);
    chip (g, edDoneR, "FATTO", true, K::mint, 8.5f);
    const auto G = edGridR; const float rh = edRowH();
    // tastiera e righe
    for (int p = edLo; p <= edHi; ++p)
    {
        const float y = edY (p); const int pc = p % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        const bool sc = ! isDrum (editLane) && inScaleOf (*S, p);
        g.setColour (sc ? c.withAlpha (0.07f) : K::hi.withAlpha (black ? 0.0f : 0.02f)); g.fillRect (G.getX(), y, G.getWidth(), rh);
        g.setColour (black ? K::lo.withAlpha (0.6f) : K::hi.withAlpha (0.55f)); g.fillRect (40.0f, y + 0.5f, 40.0f, rh - 1);
        if (pc == 0 || rh > 11 || (isDrum (editLane) && (p == 36 || p == 38 || p == 42 || p == 46)))
        {
            static const char* nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            juce::String lab = isDrum (editLane) ? (p == 36 ? "KICK" : p == 38 ? "SNR" : p == 37 ? "RIM" : p == 39 ? "CLAP" : p == 42 ? "HAT" : p == 46 ? "OHAT" : p == 75 ? "CLV" : juce::String (p))
                                                 : juce::String (nn[pc]) + juce::String (p / 12 - 2);
            g.setFont (num (juce::jmin (8.0f, rh * 0.8f))); g.setColour (black ? K::sub : K::bg0); g.drawText (lab, juce::Rectangle<float> (42, y, 36, rh), juce::Justification::centredRight);
        }
    }
    for (int s = 0; s <= BARS * BPB * 4; ++s)
    {
        const float x = edX (s * 0.25f); const bool bar = s % 16 == 0, beat = s % 4 == 0;
        g.setColour (K::hi.withAlpha (bar ? 0.22f : beat ? 0.09f : 0.03f)); g.fillRect (x, G.getY(), bar ? 1.4f : 1.0f, G.getHeight());
        if (bar && s < BARS * BPB * 4) { g.setFont (num (8.0f)); g.setColour (K::faint); g.drawText (juce::String (s / 16 + 1), juce::Rectangle<float> (x + 3, G.getY() - 13, 30, 11), juce::Justification::centredLeft); }
    }
    // note
    for (int i = 0; i < (int) edNotes.size(); ++i)
    {
        const auto& n = edNotes[(size_t) i]; const bool s = std::find (sel.begin(), sel.end(), i) != sel.end();
        juce::Rectangle<float> r (edX (n.t), edY (n.note) + 1, juce::jmax (3.0f, edX (n.t + n.len) - edX (n.t) - 1), juce::jmax (2.0f, rh - 2));
        g.setColour (c.withAlpha (0.35f + 0.6f * n.vel / 127.0f)); g.fillRoundedRectangle (r, 2);
        if (s) { g.setColour (K::ink); g.drawRoundedRectangle (r.expanded (0.5f), 2, 1.4f); }
        const bool out = ! isDrum (editLane) && ! inScaleOf (*S, n.note);
        if (out) { g.setColour (K::red); g.fillRect (r.getX(), r.getY(), 2.0f, r.getHeight()); }
    }
    if (edMode == 3) { g.setColour (K::ink.withAlpha (0.12f)); g.fillRect (band); g.setColour (K::ink.withAlpha (0.5f)); g.drawRect (band, 1.0f); }
    if (proc.uiPlaying.load()) { const float x = edX ((float) std::fmod (proc.uiPpq.load(), (double) BARS * BPB)); g.setColour (K::ink.withAlpha (0.7f)); g.fillRect (x, G.getY(), 1.5f, G.getHeight()); }
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (U ("trascina = sposta  |  bordo destro = allunga  |  doppio clic = aggiungi  |  alt+clic = togli  |  shift+trascina o shift+frecce = ottava  |  esc = chiudi"),
                juce::Rectangle<float> (42, 644, 850, 14), juce::Justification::centredLeft);
}
void Editor::edMouseDown (const juce::MouseEvent& e, juce::Point<float> p)
{
    auto pick = [this] (std::function<void()> fn) { proc.remember(); fn(); edRange(); edCommit(); repaint(); };
    if (edDoneR.contains (p)) { closeEditor(); return; }
    if (edDnR.contains (p) || edUpR.contains (p))
    {
        if (isDrum (editLane)) return;
        const int d = edUpR.contains (p) ? 12 : -12;
        pick ([this, d] { for (int i = 0; i < (int) edNotes.size(); ++i) if (sel.empty() || std::find (sel.begin(), sel.end(), i) != sel.end()) edNotes[(size_t) i].note = juce::jlimit (12, 115, edNotes[(size_t) i].note + d); });
        return;
    }
    if (edGridChipR.contains (p)) { edGrid = edGrid > 0.4f ? 0.25f : edGrid > 0.2f ? 1.0f / 6.0f : edGrid > 0.15f ? 0.125f : 0.5f; repaint(); return; }
    if (edScaleR.contains (p)) { edScale = ! edScale; repaint(); return; }
    if (edAllR.contains (p)) { sel.clear(); for (int i = 0; i < (int) edNotes.size(); ++i) sel.push_back (i); repaint(); return; }
    if (edDelR.contains (p))
    {
        if (sel.empty()) return;
        pick ([this] { std::vector<Note> o; for (int i = 0; i < (int) edNotes.size(); ++i) if (std::find (sel.begin(), sel.end(), i) == sel.end()) o.push_back (edNotes[(size_t) i]); edNotes = o; sel.clear(); });
        return;
    }
    if (! edGridR.expanded (0, 2).contains (p)) return;
    bool edge = false; const int hit = edNoteAt (p, edge);
    const auto S = proc.snap();
    if (hit >= 0 && (e.mods.isAltDown() || e.mods.isPopupMenu()))
    {   // togli
        pick ([this, hit] { edNotes.erase (edNotes.begin() + hit); sel.clear(); });
        return;
    }
    if (hit < 0 && e.getNumberOfClicks() > 1)
    {   // aggiungi
        const float t = juce::jlimit (0.0f, BARS * BPB - edGrid, std::floor (((p.x - edGridR.getX()) / edGridR.getWidth() * BARS * BPB) / edGrid) * edGrid);
        int n = juce::jlimit (edLo, edHi, edLo + (int) std::floor ((edGridR.getBottom() - p.y) / edRowH()));
        if (edScale && ! isDrum (editLane)) n = snapScale (*S, n, 0);
        const float len = isDrum (editLane) ? 0.2f : juce::jmax (edGrid, 0.5f);
        pick ([this, t, len, n] { edNotes.push_back ({ t, len, n, 96 }); sel = { (int) edNotes.size() - 1 }; });
        return;
    }
    if (hit >= 0)
    {
        if (std::find (sel.begin(), sel.end(), hit) == sel.end()) { if (! e.mods.isShiftDown() && ! e.mods.isCommandDown()) sel.clear(); sel.push_back (hit); }
        edMode = edge ? 2 : 1; edHit = hit; edDown = p; edOrig = edNotes; proc.remember();
        // anteprima della nota
        repaint(); return;
    }
    // area vuota: selezione a rettangolo
    if (! e.mods.isShiftDown()) sel.clear();
    edMode = 3; edDown = p; band = { p, p }; repaint();
}
void Editor::edMouseDrag (const juce::MouseEvent& e, juce::Point<float> p)
{
    if (edMode == 3)
    {
        band = juce::Rectangle<float> (edDown, p);
        sel.clear();
        for (int i = 0; i < (int) edNotes.size(); ++i) { const auto& n = edNotes[(size_t) i]; juce::Rectangle<float> r (edX (n.t), edY (n.note), juce::jmax (3.0f, edX (n.t + n.len) - edX (n.t)), edRowH()); if (band.intersects (r)) sel.push_back (i); }
        repaint(); return;
    }
    if (edMode != 1 && edMode != 2) return;
    const auto S = proc.snap(); const float beatW = edGridR.getWidth() / (BARS * BPB);
    const float dt = std::round ((p.x - edDown.x) / beatW / edGrid) * edGrid;
    int dp = (int) std::round ((edDown.y - p.y) / edRowH());
    if (e.mods.isShiftDown() && ! isDrum (editLane)) dp = (int) std::round (dp / 12.0f) * 12;   // di ottava
    edNotes = edOrig;
    for (int i : sel)
    {
        if (i < 0 || i >= (int) edNotes.size()) continue;
        auto& n = edNotes[(size_t) i]; const auto& o = edOrig[(size_t) i];
        if (edMode == 1)
        {
            n.t = juce::jlimit (0.0f, BARS * BPB - 0.05f, o.t + dt);
            int np = juce::jlimit (0, 127, o.note + dp);
            if (edScale && ! isDrum (editLane) && ! e.mods.isShiftDown() && dp != 0) np = snapScale (*S, np, dp);
            n.note = np;
            n.len = juce::jmin (o.len, BARS * BPB - n.t);
        }
        else n.len = juce::jlimit (0.03f, BARS * BPB - o.t, o.len + dt);
    }
    edChanged = true; repaint();
}
void Editor::edMouseUp (juce::Point<float>)
{
    if ((edMode == 1 || edMode == 2) && edChanged) { edCommit(); edRange(); }
    edMode = 0; repaint();
}
bool Editor::editKey (const juce::KeyPress& k)
{
    const auto S = proc.snap();
    if (k == juce::KeyPress::escapeKey) { closeEditor(); return true; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'z' || k.getKeyCode() == 'Z'))
    { proc.histStep (k.getModifiers().isShiftDown() ? 1 : -1); edNotes = proc.snap()->lane[(size_t) editLane]; sel.clear(); edRange(); repaint(); return true; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'a' || k.getKeyCode() == 'A')) { sel.clear(); for (int i = 0; i < (int) edNotes.size(); ++i) sel.push_back (i); repaint(); return true; }
    if (sel.empty()) return false;
    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey)
    {
        proc.remember(); std::vector<Note> o; for (int i = 0; i < (int) edNotes.size(); ++i) if (std::find (sel.begin(), sel.end(), i) == sel.end()) o.push_back (edNotes[(size_t) i]);
        edNotes = o; sel.clear(); edCommit(); repaint(); return true;
    }
    if ((k.getKeyCode() == juce::KeyPress::upKey || k.getKeyCode() == juce::KeyPress::downKey) && ! isDrum (editLane))
    {
        const int dir = k.getKeyCode() == juce::KeyPress::upKey ? 1 : -1; proc.remember();
        for (int i : sel)
        {
            auto& n = edNotes[(size_t) i].note;
            if (k.getModifiers().isShiftDown()) n += 12 * dir;
            else if (edScale) { int m = n + dir; while (! inScaleOf (*S, m) && std::abs (m - n) < 3) m += dir; n = m; }
            else n += dir;
            n = juce::jlimit (0, 127, n);
        }
        edRange(); edCommit(); repaint(); return true;
    }
    if (k.getKeyCode() == juce::KeyPress::leftKey || k.getKeyCode() == juce::KeyPress::rightKey)
    {
        const float d = (k.getKeyCode() == juce::KeyPress::rightKey ? 1.0f : -1.0f) * edGrid; proc.remember();
        for (int i : sel) edNotes[(size_t) i].t = juce::jlimit (0.0f, BARS * BPB - 0.05f, edNotes[(size_t) i].t + d);
        edCommit(); repaint(); return true;
    }
    return false;
}
void Editor::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s;
    if (seqMode > 0) { seqMouseUp(); return; }
    if (editLane >= 0 && edMode != 0) { edMouseUp (p); return; }
    if (downLane >= 0 && ! dragging && e.getDistanceFromDragStart() < 6) { const int l = downLane; downLane = -1; openEditor (l); return; }
    downLane = -1;
}

// ======================================================================================== file dell'utente: analisi
void Editor::openAnalysis (const juce::File& f)
{
    editLane = -1;
    if (! proc.analyseFile (f)) { info = U ("Non riesco a leggere ") + f.getFileName() + ": " + proc.an.err; repaint(); return; }
    anGroove = proc.an.groove >= 0 ? proc.an.groove : proc.groove >= 0 ? proc.groove : jpg::styleIndex ("Trap");
    repaint();
}
void Editor::paintAnalysis (juce::Graphics& g)
{
    const auto& A = proc.an;
    g.setColour (K::bg0); g.fillRoundedRectangle (edR, 14);
    panel (g, edR, K::cyan, true);
    g.setFont (cap (9.5f)); g.setColour (K::cyan); g.drawText (U ("HO ASCOLTATO  //  ") + A.name.toUpperCase(), juce::Rectangle<float> (42, 164, 600, 18), juce::Justification::centredLeft);
    float y = 196;
    auto row = [&g, &y] (const juce::String& lab, const juce::String& val)
    {
        g.setFont (cap (7.5f)); g.setColour (K::faint); g.drawText (lab, juce::Rectangle<float> (42, y, 110, 24), juce::Justification::centredLeft);
        if (val.isNotEmpty()) { g.setFont (f (10.0f, 1)); g.setColour (K::ink); g.drawText (val, juce::Rectangle<float> (156, y, 720, 24), juce::Justification::centredLeft); }
    };
    row ("TIPO", U (anKindName (A.kind))); y += 30;
    row ("TEMPO", A.bpm > 0 ? juce::String (A.bpm, 1) + " BPM" + (A.bpmSure ? U ("") : U ("  (stimato)")) + U ("   |   loop di ") + juce::String (juce::roundToInt (A.loopBeats / 4)) + U (" battute") : U ("non indicato nel file: usa quello di Ableton")); y += 30;
    const bool harm = ! A.chords.empty();
    anChordR.clear();
    if (harm)
    {
        row (U ("TONALITA'"), {}); anKeyR = { 156, y, 150, 24 };
        chip (g, anKeyR, keyNameIt (A.key, A.minor) + "  v", true, K::cyan, 8.0f);
        g.setFont (f (8.5f)); g.setColour (A.keyConf < 0.5f ? K::amber : K::sub);
        g.drawText (U ("sicurezza ") + juce::String (juce::roundToInt (A.keyConf * 100)) + "%" + (A.keyConf < 0.5f ? U ("  -  oppure ") + keyNameIt (A.key2, A.minor2) : juce::String()), juce::Rectangle<float> (314, y, 400, 24), juce::Justification::centredLeft);
        y += 30;
        row ("GIRO", {});
        const float w = juce::jmin (90.0f, 720.0f / juce::jmax (1, (int) A.chords.size()) - 4);
        for (int i = 0; i < (int) A.chords.size(); ++i) { juce::Rectangle<float> r (156 + i * (w + 4), y, w, 24); anChordR.push_back (r); chip (g, r, chordName (A.key, A.chords[(size_t) i]), true, K::violet, 8.5f); }
        if (A.giroMatch >= 0) { g.setFont (f (8.0f)); g.setColour (K::sub); g.drawText (U ("= ") + jpg::progBank()[(size_t) A.giroMatch].name, juce::Rectangle<float> (156 + A.chords.size() * (w + 4) + 6, y, 200, 24), juce::Justification::centredLeft); }
        y += 30;
    }
    else anKeyR = {};
    row ("GROOVE", {}); anGrooveR = { 156, y, 200, 24 };
    chip (g, anGrooveR, grooveName (anGroove) + "  v", true, K::amber, 8.0f);
    g.setFont (f (8.0f)); g.setColour (K::sub);
    g.drawText (A.groove >= 0 ? U ("somiglianza ") + juce::String (juce::roundToInt (A.grooveScore * 100)) + U ("%  -  la batteria e l'arrangiamento di Flux vengono da qui") : U ("scegli la batteria e il genere da mettere intorno"),
                juce::Rectangle<float> (364, y, 520, 24), juce::Justification::centredLeft);
    y += 38;
    g.setFont (cap (7.5f)); g.setColour (K::faint); g.drawText ("CONSIGLI", juce::Rectangle<float> (42, y, 110, 16), juce::Justification::centredLeft); y += 18;
    g.setFont (f (9.0f)); g.setColour (K::ink);
    for (auto& s : A.advice) { g.drawFittedText (U ("-  ") + s, juce::Rectangle<int> (42, (int) y, 840, 30), juce::Justification::topLeft, 2); y += s.length() > 120 ? 30 : 18; }
    // cosa tiene
    juce::StringArray keep; for (int l = 0; l < NL; ++l) if (A.has[(size_t) l]) keep.add (laneName (l));
    g.setFont (f (8.5f)); g.setColour (K::sub);
    g.drawFittedText (A.kind == AK_AUDIO_MEL ? U ("USA IL SAMPLE NEL BEAT: il loop suona intero e a tempo in tutte le sezioni (corsia CHOP), Flux scrive batteria e 808 sul suo giro e lascia spazio. Imposta Ableton a ") + juce::String (A.bpm, 1) + U (" BPM.   PRENDI ISPIRAZIONE: tonalita', tempo e giro, il sample non suona.")
                                            : U ("COSTRUISCI INTORNO: tiene ") + keep.joinIntoString (", ") + U (" come sono (bloccate) e scrive il resto nel giro.   SOLO IL GIRO: usa tonalita' e accordi, riscrive tutto."),
                      juce::Rectangle<int> (42, 588, 840, 28), juce::Justification::topLeft, 2);
    anBuildR = { 42, 622, 220, 30 }; anGiroR = { 268, 622, 170, 30 }; anCloseR = { 790, 622, 100, 30 };
    const bool aud = A.kind == AK_AUDIO_MEL;
    chip (g, anBuildR, aud ? U ("USA IL SAMPLE NEL BEAT") : U ("COSTRUISCI INTORNO"), true, K::mint, 8.5f);
    chip (g, anGiroR, aud ? U ("PRENDI ISPIRAZIONE") : U ("SOLO IL GIRO"), false, K::cyan, 8.5f, ! harm);
    chip (g, anCloseR, "CHIUDI", false, K::sub, 8.5f);
}
bool Editor::anMouseDown (juce::Point<float> p)
{
    auto& A = proc.an; juce::Component::SafePointer<Editor> sp (this);
    if (anCloseR.contains (p)) { proc.anOpen = false; repaint(); return true; }
    if (anBuildR.contains (p)) { proc.applyAnalysis (0, anGroove); info = U ("Costruito intorno a ") + A.name + U (": le tue parti sono bloccate, il resto e' nuovo. NUOVA IDEA per altre versioni."); repaint(); return true; }
    if (anGiroR.contains (p) && ! A.chords.empty()) { proc.applyAnalysis (1, anGroove); info = U ("Giro e tonalita' presi da ") + A.name + "."; repaint(); return true; }
    if (anKeyR.contains (p))
    {
        juce::PopupMenu m, mn, mj;
        m.addItem (1000 + A.key + (A.minor ? 100 : 0), U ("Rilevata: ") + keyNameIt (A.key, A.minor), true, true);
        m.addItem (1000 + A.key2 + (A.minor2 ? 100 : 0), U ("Seconda ipotesi: ") + keyNameIt (A.key2, A.minor2));
        for (int k = 0; k < 12; ++k) { mn.addItem (1100 + k, keyNameIt (k, true)); mj.addItem (1000 + k, keyNameIt (k, false)); }
        m.addSubMenu ("Minore", mn); m.addSubMenu ("Maggiore", mj);
        m.showMenuAsync (menuOpts(), [sp] (int r)
        {
            if (sp == nullptr || r < 1000) return; auto& B = sp->proc.an; const int nk = (r - 1000) % 100; const bool nm = r >= 1100;
            for (auto& c2 : B.chords) c2.root = ((B.key + c2.root - nk) % 12 + 12) % 12;
            for (auto& al : B.alts) for (auto& c2 : al) c2.root = ((B.key + c2.root - nk) % 12 + 12) % 12;
            B.key = nk; B.minor = nm; B.giroMatch = matchGiro (B.chords, B.minor); adviseOn (B, sp->proc.groove); sp->repaint();
        });
        return true;
    }
    for (int i = 0; i < (int) anChordR.size(); ++i) if (anChordR[(size_t) i].contains (p))
    {
        juce::PopupMenu m, all; using namespace jpg::qnames; static const int qs[] = { Qm, QM, Qm7, QM7, Q7, Qdim, Qs4 };
        int id = 1; std::vector<jpg::Chd> opts;
        for (auto& c2 : A.alts[(size_t) i]) { opts.push_back (c2); m.addItem (id++, chordName (A.key, c2)); }
        for (int r0 = 0; r0 < 12; ++r0) { juce::PopupMenu sub; for (int q : qs) { const jpg::Chd c2 { ((r0 - A.key) % 12 + 12) % 12, q }; opts.push_back (c2); sub.addItem (id++, chordName (A.key, c2)); } all.addSubMenu (noteNameOf (r0), sub); }
        m.addSeparator(); m.addSubMenu ("Tutti gli accordi", all);
        m.showMenuAsync (menuOpts(), [sp, i, opts] (int r)
        { if (sp == nullptr || r <= 0 || r > (int) opts.size()) return; auto& B = sp->proc.an; B.chords[(size_t) i] = opts[(size_t) r - 1]; B.giroMatch = matchGiro (B.chords, B.minor); adviseOn (B, sp->proc.groove); sp->repaint(); });
        return true;
    }
    if (anGrooveR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub; const auto& D = jpg::dstyles();
        for (auto& ga : A.grooveAlts) m.addItem (1 + ga.first, juce::String (D[(size_t) ga.first].name) + "  (" + juce::String (juce::roundToInt (ga.second * 100)) + "%)", true, anGroove == ga.first);
        if (! A.grooveAlts.empty()) m.addSeparator();
        for (int i = 0; i < (int) D.size(); ++i) sub[famOf (D[(size_t) i])].addItem (1 + i, D[(size_t) i].name, true, anGroove == i);
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        m.showMenuAsync (menuOpts(), [sp] (int r) { if (sp == nullptr || r <= 0) return; sp->anGroove = r - 1; sp->repaint(); });
        return true;
    }
    return true;
}

// ======================================================================================== sequencer della batteria
juce::Colour Editor::rowCol (int r)
{
    static const juce::Colour* c[kDR] = { &K::amber, &K::red, &K::pink, &K::violet, &K::cyan, &K::blue, &K::mint, &K::sub };
    return *c[juce::jlimit (0, kDR - 1, r)];
}
std::vector<int> Editor::stepNotes (const Snap& S, int row, int st) const
{
    std::vector<int> o; const int l = rowLane (row); const float t0 = st * 0.25f;
    const auto& v = S.lane[(size_t) l];
    for (int i = 0; i < (int) v.size(); ++i) if (drumRowOf (l, v[(size_t) i].note) == row && v[(size_t) i].t >= t0 - 0.06f && v[(size_t) i].t < t0 + 0.19f) o.push_back (i);
    return o;
}
void Editor::setStep (int row, int st, bool on, int vel)
{
    const int l = rowLane (row), note = rowNote (row); const float t0 = st * 0.25f, len = juce::jmin (rowLen (row), BARS * BPB - t0 - 0.01f);
    proc.edit ([=] (Snap& s)
    {
        auto& v = s.lane[(size_t) l];
        v.erase (std::remove_if (v.begin(), v.end(), [&] (const Note& n) { return drumRowOf (l, n.note) == row && n.t >= t0 - 0.06f && n.t < t0 + 0.19f; }), v.end());
        if (on) v.push_back ({ t0, len, note, juce::jlimit (1, 127, vel) });
    });
    seqChanged = true;
}
void Editor::setStepVel (int row, int st, int vel)
{
    const int l = rowLane (row); const float t0 = st * 0.25f;
    proc.edit ([=] (Snap& s) { for (auto& n : s.lane[(size_t) l]) if (drumRowOf (l, n.note) == row && n.t >= t0 - 0.06f && n.t < t0 + 0.19f) n.vel = juce::jlimit (1, 127, vel); });
    seqChanged = true;
}
void Editor::paintSeq (juce::Graphics& g, const BarEvents* be, int base)
{
    auto S = proc.snap(); auto ds = proc.drumSounds(); auto snd = proc.sounds();
    bool anyOn = false, allVar = true, allLock = true; for (int l = KICK; l <= PERC; ++l) { anyOn |= ! proc.laneOff (l); allVar &= S->var[(size_t) l]; allLock &= proc.lockLane[(size_t) l]; }
    // testata: tutta la batteria
    chip (g, seqOnR, anyOn ? "ON" : "OFF", anyOn, K::mint, 6.0f);
    chip (g, seqVarR, "V", allVar, K::amber, 6.5f);
    chip (g, seqRifaiR, U ("\xe2\x9f\xb3 RIFAI"), false, K::pink, 6.0f);
    { if (allLock) { g.setColour (K::cyan.withAlpha (0.15f)); g.fillRoundedRectangle (seqLockR, 4); } padlock (g, seqLockR, allLock, K::cyan); }
    for (int i = 0; i < 4; ++i) chip (g, seqPageR[i], juce::String (i * 2 + 1) + "-" + juce::String (i * 2 + 2), seqPage == i, K::amber, 6.5f);
    chip (g, seqGrooveR, U ("GROOVE  v"), false, K::amber, 6.0f);
    chip (g, seqVariaR, U ("VARIA  v"), proc.varHas, K::amber, 6.0f);
    chip (g, seqCopyR, U ("COPIA TUTTE"), false, K::amber, 5.5f);
    chip (g, seqGenR, U ("8 PER GENERE  v"), false, K::amber, 6.0f);
    chip (g, seqKitR, U ("KIT  v"), false, K::mint, 6.0f);
    chip (g, seqDragR, proc.fmtWav ? U ("BATTERIA WAV \xe2\x87\xa2") : U ("BATTERIA MIDI \xe2\x87\xa2"), dragging && dragLane == -4, K::mint, 6.0f);
    { // la pagina che sta suonando
        const double ppq = proc.uiPpq.load(); const int pb = (int) std::floor (std::fmod (ppq / BPB, (double) BARS)) / 2;
        if (proc.uiPlaying.load()) { g.setColour (K::ink); g.fillEllipse (seqPageR[pb].getRight() - 6, seqPageR[pb].getY() + 2, 3, 3); }
    }
    const float sw = seqGridR.getWidth() / 32.0f;
    const double ppq = proc.uiPpq.load(); const int curStep = (int) std::floor (std::fmod (ppq, (double) BARS * BPB) * 4);
    for (int r = 0; r < kDR; ++r)
    {
        const int l = rowLane (r); const bool laneOff = proc.laneOff (l), off = laneOff || S->rowMute[(size_t) r];
        const auto c = rowCol (r).withMultipliedAlpha (off ? 0.45f : 1.0f);
        const auto nr = seqNameR[r];
        g.setColour (c.withAlpha (0.08f)); g.fillRoundedRectangle (nr, 4);
        const bool own = (*ds)[(size_t) r].kind >= 0;
        g.setFont (cap (7.0f)); g.setColour (off ? K::faint : K::ink); g.drawText (rowName (r), nr.withTrimmedLeft (6), juce::Justification::centredLeft);
        if (own) { g.setColour (c); g.fillEllipse (nr.getRight() - 7, nr.getCentreY() - 2, 4, 4); }
        for (int d = 0; d < 2; ++d)
        {
            const auto ar = d ? seqNextR (r) : seqPrevR (r); const bool hov = ar.contains (getMouseXYRelative().toFloat() / scaler.s);
            g.setColour (c.withAlpha (hov ? 0.28f : 0.12f)); g.fillRoundedRectangle (ar, 3);
            juce::Path p; const float cx = ar.getCentreX(), cy = ar.getCentreY(), s2 = d ? 1.0f : -1.0f;
            p.startNewSubPath (cx - 2 * s2, cy - 3); p.lineTo (cx + 2 * s2, cy); p.lineTo (cx - 2 * s2, cy + 3);
            g.setColour (hov ? K::ink : c); g.strokePath (p, juce::PathStrokeType (1.3f));
        }
        chip (g, seqMuteR[r], off ? "OFF" : "ON", ! off, K::mint, 5.5f);
        g.setFont (num (6.5f)); g.setColour (c); g.drawText (juce::String (proc.v ("drum1") > 0.5f ? 1 : l + 1), juce::Rectangle<float> (262, seqNameR[r].getY(), 26, 15), juce::Justification::centred);
        for (int i = 0; i < 32; ++i)
        {
            const int st = seqPage * 32 + i; const auto sr = seqStepR (r, i);
            const bool beat = (i / 4) % 2 == 0;
            g.setColour (K::hi.withAlpha (beat ? 0.06f : 0.035f)); g.fillRoundedRectangle (sr, 2.5f);
            const auto idx = stepNotes (*S, r, st);
            if (! idx.empty())
            {
                int vel = 0; for (int k : idx) vel = juce::jmax (vel, S->lane[(size_t) l][(size_t) k].vel);
                const float h = sr.getHeight() * (0.35f + 0.65f * vel / 127.0f);
                g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (sr, 2.5f);
                g.setColour (c.withAlpha (off ? 0.5f : 0.95f)); g.fillRoundedRectangle (sr.withTrimmedTop (sr.getHeight() - h), 2.5f);
                if (idx.size() > 1) for (int k = 0; k < (int) idx.size() && k < 4; ++k) { g.setColour (K::bg0); g.fillEllipse (sr.getX() + 2 + k * 4, sr.getY() + 2, 2.5f, 2.5f); }   // roll
            }
            if (proc.uiPlaying.load() && st == curStep) { g.setColour (K::ink.withAlpha (0.35f)); g.drawRoundedRectangle (sr.expanded (0.5f), 2.5f, 1.2f); }
        }
    }
    // quello che suona davvero (macro, regole, umanita'): puntini sotto i passi
    for (int b = 0; b < BARS; ++b)
    {
        const int pbar = (base + b) % BARS; if (pbar / 2 != seqPage) continue;
        for (int k = 0; k < be[b].n; ++k)
        {
            const auto& e = be[b].ev[k]; if (e.lane > PERC) continue; const int r = drumRowOf (e.lane, e.note); if (r < 0) continue;
            const float x = seqGridR.getX() + ((pbar % 2) * 16 + e.t * 4) * sw;
            g.setColour (K::ink.withAlpha (0.55f)); g.fillEllipse (x + sw * 0.5f - 1.2f, seqRowR (r).getBottom() - 3, 2.4f, 2.4f);
        }
    }
    for (int bl = 1; bl < 2; ++bl) { g.setColour (K::hi.withAlpha (0.18f)); g.fillRect (seqGridR.getX() + 16 * sw - 0.5f, seqGridR.getY(), 1.0f, seqGridR.getHeight()); }
}
bool Editor::seqMouseDown (const juce::MouseEvent& e, juce::Point<float> p)
{
    auto S = proc.snap();
    if (seqOnR.contains (p)) { bool anyOn = false; for (int l = KICK; l <= PERC; ++l) anyOn |= ! proc.laneOff (l); for (int l = KICK; l <= PERC; ++l) if (proc.laneOff (l) == anyOn) proc.toggleLane (l); repaint(); return true; }
    if (seqVarR.contains (p)) { bool all = true; for (int l = KICK; l <= PERC; ++l) all &= S->var[(size_t) l]; proc.edit ([all] (Snap& s) { for (int l = KICK; l <= PERC; ++l) s.var[(size_t) l] = ! all; }); repaint(); return true; }
    if (seqRifaiR.contains (p)) { openVariants (-4); return true; }
    if (seqLockR.contains (p)) { bool all = true; for (int l = KICK; l <= PERC; ++l) all &= proc.lockLane[(size_t) l]; for (int l = KICK; l <= PERC; ++l) proc.lockLane[(size_t) l] = ! all; repaint(); return true; }
    for (int i = 0; i < 4; ++i) if (seqPageR[i].contains (p)) { seqPage = i; repaint(); return true; }
    if (seqCopyR.contains (p))
    {
        const int pg = seqPage; proc.remember();
        proc.edit ([pg] (Snap& s)
        {
            for (int l = KICK; l <= PERC; ++l)
            {
                auto& v = s.lane[(size_t) l]; std::vector<Note> src; for (auto& n : v) if (n.t >= pg * 8.0f && n.t < pg * 8.0f + 8.0f) src.push_back (n);
                std::vector<Note> o; for (int q = 0; q < 4; ++q) for (auto n : src) { n.t += (q - pg) * 8.0f; o.push_back (n); }
                v = o;
            }
        });
        proc.remember(); info = U ("Battute ") + juce::String (pg * 2 + 1) + "-" + juce::String (pg * 2 + 2) + U (" copiate su tutto il pattern."); repaint(); return true;
    }
    if (seqDragR.contains (p)) return false;   // trascinamento: export
    if (seqGenR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub; const auto& D = jpg::dstyles();
        for (int i = 0; i < (int) D.size(); ++i) sub[famOf (D[(size_t) i])].addItem (1 + i, D[(size_t) i].name, true, proc.groove == i);
        m.addSectionHeader (U ("BATTERIA NUOVA DA UNO STILE  (8 varianti da ascoltare)"));
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        juce::Component::SafePointer<Editor> sp (this);
        m.showMenuAsync (menuOpts (K::amber), [sp] (int r) { if (sp == nullptr || r <= 0) return; sp->editLane = -1; sp->tipsOpen = false; sp->proc.makeVariants (-4, 8, false, r - 1); sp->proc.auditionVariant (0); sp->repaint(); });
        return true;
    }
    if (seqGrooveR.contains (p))
    {
        // i groove del sequencer del Sampler: per ogni stile i loop scritti a mano e i 24 preset numerati
        juce::PopupMenu m; std::map<int, juce::PopupMenu> fam; const auto& D = jpg::dstyles();
        m.addSectionHeader (U ("GROOVE DEL SEQUENCER DEL SAMPLER  (cambia batteria e 808)"));
        if (proc.drumPresetStyle >= 0) m.addItem (-1, U ("Adesso: ") + D[(size_t) proc.drumPresetStyle].name + "  " + proc.drumPresetName, false);
        for (int i = 0; i < (int) D.size(); ++i)
        {
            juce::PopupMenu st; const auto P = jps::presets (i);
            st.addItem ((i + 1) * 1000 + 999, U ("GENERA (casuale in questo stile)"));
            st.addSeparator();
            for (int k = 0; k < (int) P.size(); ++k) st.addItem ((i + 1) * 1000 + k, P[(size_t) k].name, true, proc.drumPresetStyle == i && proc.drumPresetName == P[(size_t) k].name);
            fam[famOf (D[(size_t) i])].addSubMenu (D[(size_t) i].name, st, true, nullptr, proc.drumPresetStyle == i);
        }
        for (auto& kv : fam) m.addSubMenu (famName (kv.first), kv.second);
        juce::Component::SafePointer<Editor> sp (this);
        m.showMenuAsync (menuOpts (K::amber), [sp] (int r)
        {
            if (sp == nullptr || r < 1000) return;
            const int st = r / 1000 - 1, k = r % 1000; const auto P = jps::presets (st);
            if (k == 999) { sp->proc.loadDrumPreset (st, -1, (juce::uint32) sp->proc.rng.nextInt() | 1u, U ("generato")); }
            else if (k < (int) P.size()) sp->proc.loadDrumPreset (st, P[(size_t) k].bank, P[(size_t) k].seed, P[(size_t) k].name);
            sp->info = U ("Batteria: ") + jpg::dstyles()[(size_t) st].name + "  " + sp->proc.drumPresetName + U (". L'808 segue la nuova cassa, il resto e' rimasto com'era.");
            sp->repaint();
        });
        return true;
    }
    if (seqVariaR.contains (p))
    {
        juce::PopupMenu m; m.addSectionHeader (U ("VARIA  (riparte sempre dalla batteria di base)"));
        static const char* wn[] = { "Fine frase (4a e 8a battuta)", "Seconda meta' (battute 5-8)", "Ovunque" };
        for (int w = 0; w < 3; ++w) { juce::PopupMenu sm; for (int a = 0; a < 4; ++a) sm.addItem (w * 10 + a + 1, juce::String ((a + 1) * 25) + "%"); m.addSubMenu (U (wn[w]), sm); }
        if (proc.varHas) { m.addSeparator(); m.addItem (99, U ("Torna alla batteria di base")); }
        juce::Component::SafePointer<Editor> sp (this);
        m.showMenuAsync (menuOpts (K::amber), [sp] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            if (r == 99)
            {
                auto base = sp->proc.varBase; sp->proc.remember();
                sp->proc.edit ([&base] (Snap& s) { for (int l = KICK; l <= PERC; ++l) s.lane[(size_t) l] = base[(size_t) l]; s.lane[BASS] = base[4]; });
                sp->proc.varHas = false; sp->proc.remember(); sp->info = U ("Batteria di base."); sp->repaint(); return;
            }
            const int w = (r - 1) / 10, a = (r - 1) % 10;
            sp->info = sp->proc.varyDrums ((a + 1) * 0.25f, w); sp->repaint();
        });
        return true;
    }
    if (seqKitR.contains (p))
    {
        juce::PopupMenu m; m.addSectionHeader (U ("SUONI DELLA BATTERIA"));
        m.addItem (1, U ("Synth interni")); m.addItem (2, U ("Cyber (motore di Overclock)")); m.addItem (3, U ("Dalla tua libreria (cartelle del Sampler e SCAN)"));
        m.addItem (4, proc.kitFolder.isEmpty() ? U ("Dalla cartella del kit (scegline una)") : U ("Dalla cartella del kit: ") + juce::File (proc.kitFolder).getFileName(), proc.kitFolder.isNotEmpty());
        m.addItem (5, U ("Scegli la cartella del kit..."));
        juce::Component::SafePointer<Editor> sp (this);
        m.showMenuAsync (menuOpts (K::mint), [sp] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            if (r == 5)
            {
                sp->chooser = std::make_unique<juce::FileChooser> (U ("Cartella del kit"), juce::File (sp->proc.kitFolder));
                sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [sp] (const juce::FileChooser& fc)
                { if (sp == nullptr || ! fc.getResult().isDirectory()) return; const int n = sp->proc.setKitFolder (fc.getResult()); sp->proc.kitSource = 3; sp->proc.drumKit (3); sp->info = U ("Kit dalla cartella: ") + juce::String (n) + U (" suoni divisi per tipo."); sp->repaint(); });
                return;
            }
            sp->proc.drumKit (r - 1); sp->repaint();
        });
        return true;
    }
    for (int r = 0; r < kDR; ++r)
    {
        if (seqPrevR (r).contains (p) || seqNextR (r).contains (p))
        {
            proc.stepRowSound (r, seqNextR (r).contains (p) ? 1 : -1);
            const auto& s = (*proc.drumSounds())[(size_t) r];
            info = juce::String (rowName (r)) + ": " + (s.kind == 0 ? juce::String (synthName (rowSynthLane (r), s.synth)) : s.kind == 1 ? U ("cyber") : juce::File (s.path).getFileNameWithoutExtension());
            repaint(); return true;
        }
        if (seqNameR[r].contains (p)) { rowSoundMenu (r); return true; }
        if (seqMuteR[r].contains (p))
        {
            if (proc.laneOff (rowLane (r))) { proc.toggleLane (rowLane (r)); }
            else { proc.remember(); proc.edit ([r] (Snap& s) { s.rowMute[(size_t) r] = ! s.rowMute[(size_t) r]; }); proc.remember(); }
            repaint(); return true;
        }
    }
    if (! seqGridR.contains (p)) return false;
    const int r = juce::jlimit (0, kDR - 1, (int) ((p.y - seqGridR.getY()) / 17.0f));
    const int i = juce::jlimit (0, 31, (int) ((p.x - seqGridR.getX()) / (seqGridR.getWidth() / 32.0f)));
    const int st = seqPage * 32 + i;
    if (e.mods.isPopupMenu()) { stepMenu (r, st); return true; }
    const auto idx = stepNotes (*S, r, st);
    proc.remember(); seqChanged = false; seqRow = r; seqStepI = i; seqLast = i; seqDown = p;
    if (idx.empty()) { setStep (r, st, true, e.mods.isShiftDown() ? 55 : e.mods.isAltDown() ? 125 : 100); seqMode = 1; }
    else { int vel = 0; for (int k : idx) vel = juce::jmax (vel, S->lane[(size_t) rowLane (r)][(size_t) k].vel); seqStartVel = vel; seqMode = 2; }
    repaint(); return true;
}
void Editor::seqMouseDrag (juce::Point<float> p)
{
    const int i = juce::jlimit (0, 31, (int) ((p.x - seqGridR.getX()) / (seqGridR.getWidth() / 32.0f)));
    if (seqMode == 2)
    {
        if (std::abs (p.y - seqDown.y) > 4 && i == seqStepI) seqMode = 3;
        else if (i != seqStepI) { setStep (seqRow, seqPage * 32 + seqStepI, false, 0); seqMode = 4; }
    }
    if (seqMode == 3) { const int vel = juce::jlimit (1, 127, seqStartVel + (int) ((seqDown.y - p.y) * 2.0f)); setStepVel (seqRow, seqPage * 32 + seqStepI, vel); info = U ("Velocity ") + juce::String (vel); }
    else if ((seqMode == 1 || seqMode == 4) && i != seqLast)
    {
        const int a = juce::jmin (i, seqLast), b = juce::jmax (i, seqLast);
        for (int k = a; k <= b; ++k) { const auto idx = stepNotes (*proc.snap(), seqRow, seqPage * 32 + k); if (seqMode == 1 && idx.empty()) setStep (seqRow, seqPage * 32 + k, true, 100); if (seqMode == 4 && ! idx.empty()) setStep (seqRow, seqPage * 32 + k, false, 0); }
        seqLast = i;
    }
    repaint();
}
void Editor::seqMouseUp()
{
    if (seqMode == 2) setStep (seqRow, seqPage * 32 + seqStepI, false, 0);
    if (seqChanged) proc.remember();
    seqMode = 0; seqRow = -1; repaint();
}
void Editor::stepMenu (int row, int st)
{
    juce::PopupMenu m; m.addSectionHeader (juce::String (rowName (row)) + U ("  -  battuta ") + juce::String (st / 16 + 1) + U (", passo ") + juce::String (st % 16 + 1));
    m.addItem (1, U ("Fantasma (piano)")); m.addItem (2, U ("Normale")); m.addItem (3, U ("Accento (forte)")); m.addSeparator();
    m.addItem (10, U ("Roll da 2 (1/32)")); m.addItem (11, U ("Roll da 3 (terzine)")); m.addItem (12, U ("Roll da 4 (1/64)")); m.addItem (13, U ("Roll da 6 (terzine veloci)")); m.addSeparator();
    m.addItem (20, U ("Togli"));
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (rowCol (row)), [sp, row, st] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; P.remember();
        if (r <= 3) { if (sp->stepNotes (*P.snap(), row, st).empty()) sp->setStep (row, st, true, 100); sp->setStepVel (row, st, r == 1 ? 50 : r == 2 ? 100 : 125); }
        else if (r >= 10 && r <= 13)
        {
            const int k = r == 10 ? 2 : r == 11 ? 3 : r == 12 ? 4 : 6; const int l = rowLane (row), note = rowNote (row); const float t0 = st * 0.25f;
            sp->setStep (row, st, false, 0);
            P.edit ([=] (Snap& s) { for (int j = 0; j < k; ++j) s.lane[(size_t) l].push_back ({ t0 + j * 0.25f / k, 0.2f / k, note, juce::jlimit (1, 127, 60 + j * (60 / k)) }); });
        }
        else if (r == 20) sp->setStep (row, st, false, 0);
        P.remember(); sp->repaint();
    });
}
void Editor::rowSoundMenu (int row)
{
    const auto ds = proc.drumSounds(); const auto& s = (*ds)[(size_t) row]; const int sl = rowSynthLane (row);
    juce::PopupMenu m, lv;
    m.addSectionHeader (juce::String (rowName (row)) + U (": suono"));
    m.addItem (30, U ("Suono della corsia ") + laneName (rowLane (row)) + U (" (come prima)"), true, s.kind < 0);
    for (int v = 0; v < synthCount (sl); ++v) m.addItem (1 + v, U ("Synth: ") + synthName (sl, v), true, s.kind == 0 && s.synth == v);
    if (cyTrack (sl) >= 0) m.addItem (31, U ("Cyber casuale (motore di Overclock)"), true, s.kind == 1);
    const auto pool = proc.rowPool (row);
    m.addItem (32, U ("Dai tuoi campioni, a caso  (") + juce::String ((int) pool.size()) + ")", ! pool.empty(), s.kind == 2 && s.folder.isEmpty());
    m.addItem (33, U ("Scegli un file..."));
    m.addItem (34, U ("Scegli una cartella per questa riga..."));
    if (s.folder.isNotEmpty()) m.addItem (35, U ("Togli la cartella  (") + juce::File (s.folder).getFileName() + ")");
    m.addSeparator();
    for (int k = 0; k < 7; ++k) { const int db = -12 + k * 3; lv.addItem (60 + k, (db > 0 ? "+" : "") + juce::String (db) + " dB", true, std::abs (s.gainDb - (float) db) < 0.5f); }
    m.addSubMenu ("Livello", lv);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (menuOpts (rowCol (row)), [sp, row] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& P = sp->proc; LaneSound s2 = (*P.drumSounds())[(size_t) row]; const int sl2 = rowSynthLane (row);
        if (r <= 10) { s2.kind = 0; s2.synth = r - 1; s2.smp = nullptr; P.setDrumSound (row, s2); }
        else if (r == 30) { s2.kind = -1; s2.smp = nullptr; s2.folder = {}; P.setDrumSound (row, s2); }
        else if (r == 31)
        {
            s2.kind = 1; s2.desc = joc::randomDesc (cyTrack (sl2), P.rng); s2.smp = joc::makeCyber (s2.desc);
            if (s2.smp) { const float pk = s2.smp->buf.getMagnitude (0, s2.smp->buf.getNumSamples()); if (pk > 1e-4f) s2.smp->buf.applyGain (0.5f / pk); }
            P.setDrumSound (row, s2);
        }
        else if (r == 32) { auto pool2 = P.rowPool (row); for (int k = 0; k < 6 && ! pool2.empty(); ++k) if (P.loadRowFile (row, pool2[(size_t) P.rng.nextInt ((int) pool2.size())])) break; }
        else if (r == 33 || r == 34)
        {
            sp->chooser = std::make_unique<juce::FileChooser> (juce::String (rowName (row)), juce::File (s2.folder), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
            const int flags = juce::FileBrowserComponent::openMode | (r == 33 ? juce::FileBrowserComponent::canSelectFiles : juce::FileBrowserComponent::canSelectDirectories);
            sp->chooser->launchAsync (flags, [sp, row, r] (const juce::FileChooser& fc)
            {
                if (sp == nullptr) return; auto& Q = sp->proc; const auto f = fc.getResult();
                if (r == 33 && f.existsAsFile()) Q.loadRowFile (row, f);
                if (r == 34 && f.isDirectory())
                {
                    LaneSound t = (*Q.drumSounds())[(size_t) row]; t.folder = f.getFullPathName(); Q.setDrumSound (row, t);
                    auto v = f.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
                    std::sort (v.begin(), v.end(), [] (const juce::File& a, const juce::File& b) { return a.getFullPathName().compareNatural (b.getFullPathName()) < 0; });
                    if (! v.isEmpty() && Q.loadRowFile (row, v[0])) { auto t2 = (*Q.drumSounds())[(size_t) row]; t2.folder = f.getFullPathName(); Q.setDrumSound (row, t2); }
                    sp->info = juce::String (rowName (row)) + ": " + juce::String (v.size()) + U (" suoni nella cartella, le frecce li scorrono.");
                }
                sp->repaint();
            });
            return;
        }
        else if (r == 35) { s2.folder = {}; P.setDrumSound (row, s2); }
        else if (r >= 60 && r < 67) { s2.gainDb = (float) (-12 + (r - 60) * 3); if (s2.kind < 0) { s2 = (*P.sounds())[(size_t) rowLane (row)]; s2.gainDb = (float) (-12 + (r - 60) * 3); } P.setDrumSound (row, s2); }
        sp->repaint();
    });
}

// ======================================================================================== varianti (ascolta, scegli, trascina) e consigli
void Editor::openVariants (int lane)
{
    editLane = -1; tipsOpen = false; proc.anOpen = false;
    proc.makeVariants (lane, 8); proc.auditionVariant (0);
    info = {}; repaint();
}
void Editor::paintVariants (juce::Graphics& g)
{
    auto& V = proc.vars; const int lane = V.lane; const auto c = lane == -4 ? groupCol (G_DRUM) : laneCol (lane);
    g.setColour (K::bg0); g.fillRoundedRectangle (edR, 14); panel (g, edR, c, true);
    g.setFont (cap (9.5f)); g.setColour (c);
    g.drawText (U ("VARIANTI  //  ") + (lane == -4 ? U ("BATTERIA") : juce::String (laneName (lane))), juce::Rectangle<float> (42, 164, 300, 18), juce::Justification::centredLeft);
    g.setFont (f (8.0f)); g.setColour (K::sub);
    g.drawText (U ("clic = ascolta (suona subito nel beat)  |  frecce su/giu' = la prossima  |  trascina una riga = nella DAW  |  invio = tieni"), juce::Rectangle<float> (300, 164, 590, 18), juce::Justification::centredRight);
    // carattere della melodia
    charR.clear(); float y = 190;
    if (lane == MEL)
    {
        g.setFont (cap (7.0f)); g.setColour (K::faint); g.drawText (U ("CARATTERE"), juce::Rectangle<float> (42, y, 70, 20), juce::Justification::centredLeft);
        for (int k = -1; k < kMelChars; ++k) { juce::Rectangle<float> r (112 + (k + 1) * 97.0f, y, 93, 20); charR.push_back (r); chip (g, r, melCharName (k), proc.melCharSel == k, c, 6.5f); }
        y += 28;
    }
    // righe: originale + varianti
    varRowR.clear(); const int n = (int) V.v.size(); const float rh = juce::jmin (40.0f, (604.0f - y) / (n + 1));
    auto drawRow = [&] (int i, juce::Rectangle<float> r)
    {
        const bool cur = V.cur == i; const auto& lanes = i < 0 ? V.orig : V.v[(size_t) i];
        g.setColour (cur ? c.withAlpha (0.18f) : K::hi.withAlpha (0.035f)); g.fillRoundedRectangle (r, 6);
        if (cur) { g.setColour (c); g.fillRoundedRectangle (r.withWidth (3).reduced (0, 4), 1.5f); }
        g.setFont (num (9.0f)); g.setColour (cur ? K::ink : K::sub); g.drawText (i < 0 ? U ("0") : juce::String (i + 1), r.withWidth (30), juce::Justification::centred);
        g.setFont (f (9.0f, cur ? 1 : 0)); g.setColour (cur ? K::ink : K::sub);
        g.drawText (i < 0 ? U ("ORIGINALE") : V.label[i], juce::Rectangle<float> (r.getX() + 32, r.getY(), 200, r.getHeight()), juce::Justification::centredLeft, true);
        // anteprima delle note
        const auto pr = juce::Rectangle<float> (r.getX() + 240, r.getY() + 4, r.getWidth() - 250, r.getHeight() - 8);
        g.setColour (K::lo.withAlpha (0.35f)); g.fillRoundedRectangle (pr, 4);
        int lo = 127, hi = 0; for (int l = 0; l < NL; ++l) if (lane == -4 ? l <= PERC : l == lane) for (auto& x : lanes[(size_t) l]) { lo = juce::jmin (lo, x.note); hi = juce::jmax (hi, x.note); }
        for (int l = 0; l < NL; ++l) if (lane == -4 ? l <= PERC : l == lane)
            for (auto& x : lanes[(size_t) l])
            {
                const float xx = pr.getX() + pr.getWidth() * x.t / (BARS * BPB), w = juce::jmax (1.5f, pr.getWidth() * x.len / (BARS * BPB));
                const float yy = lane == -4 ? pr.getY() + (pr.getHeight() - 3) * (1.0f - (PERC - l) / 3.0f) : (hi > lo ? pr.getBottom() - 3 - (pr.getHeight() - 5) * (x.note - lo) / (float) (hi - lo) : pr.getCentreY());
                g.setColour ((lane == -4 ? laneCol (l) : c).withAlpha (0.35f + 0.6f * x.vel / 127.0f)); g.fillRect (xx, yy, w, 2.5f);
            }
        for (int b = 1; b < BARS; ++b) { g.setColour (K::hi.withAlpha (b % 4 == 0 ? 0.16f : 0.06f)); g.fillRect (pr.getX() + pr.getWidth() * b / BARS, pr.getY(), 1.0f, pr.getHeight()); }
    };
    for (int i = -1; i < n; ++i) { juce::Rectangle<float> r (42, y, 846, rh - 3); varRowR.push_back (r); drawRow (i, r); y += rh; }
    varKeepR = { 42, 622, 180, 30 }; varMoreR = { 228, 622, 150, 30 }; varCancelR = { 790, 622, 100, 30 };
    chip (g, varKeepR, U ("TIENI QUESTA"), true, K::mint, 9.0f);
    chip (g, varMoreR, U ("ALTRE 8"), false, c, 8.5f);
    chip (g, varCancelR, U ("ANNULLA"), false, K::sub, 8.5f);
}
bool Editor::varMouseDown (const juce::MouseEvent&, juce::Point<float> p)
{
    auto& V = proc.vars; varDragRow = -1;
    if (varKeepR.contains (p)) { proc.keepVariant(); info = U ("Variante tenuta (< per tornare indietro)."); repaint(); return true; }
    if (varCancelR.contains (p)) { proc.cancelVariants(); repaint(); return true; }
    if (varMoreR.contains (p)) { const int lane = V.lane; proc.makeVariants (lane, 8, false); proc.auditionVariant (0); repaint(); return true; }
    for (int k = 0; k < (int) charR.size(); ++k) if (charR[(size_t) k].contains (p)) { proc.melCharSel = k - 1; proc.makeVariants (MEL, 8, false); proc.auditionVariant (0); repaint(); return true; }
    for (int i = 0; i < (int) varRowR.size(); ++i) if (varRowR[(size_t) i].contains (p)) { proc.auditionVariant (i - 1); varDragRow = i - 1; repaint(); return true; }
    return true;
}
void Editor::paintTips (juce::Graphics& g)
{
    g.setColour (K::bg0); g.fillRoundedRectangle (edR, 14); panel (g, edR, K::amber, true);
    g.setFont (cap (9.5f)); g.setColour (K::amber); g.drawText (U ("CONSIGLI  //  su quello che sta suonando"), juce::Rectangle<float> (42, 164, 500, 18), juce::Justification::centredLeft);
    tipBtnR.clear(); float y = 196;
    if (tipList.empty()) { g.setFont (f (10.0f)); g.setColour (K::sub); g.drawText (U ("Niente da segnalare: suona equilibrato."), juce::Rectangle<float> (42, y, 800, 24), juce::Justification::centredLeft); }
    for (auto& t : tipList)
    {
        if (y > 600) break;
        juce::Rectangle<float> r (42, y, 846, 38);
        g.setColour (K::hi.withAlpha (0.04f)); g.fillRoundedRectangle (r, 6);
        g.setColour (K::amber); g.fillEllipse (r.getX() + 10, r.getCentreY() - 3, 6, 6);
        g.setFont (f (9.5f)); g.setColour (K::ink); g.drawFittedText (t.text, juce::Rectangle<int> ((int) r.getX() + 26, (int) r.getY(), 620, (int) r.getHeight()), juce::Justification::centredLeft, 2);
        juce::Rectangle<float> b (r.getRight() - 196, r.getY() + 6, 188, 26);
        if (t.action != 0) chip (g, b, t.button, false, K::amber, 7.5f);
        tipBtnR.push_back (t.action != 0 ? b : juce::Rectangle<float>());
        y += 44;
    }
    varCancelR = { 790, 622, 100, 30 }; chip (g, varCancelR, "CHIUDI", false, K::sub, 8.5f);
}
bool Editor::tipsMouseDown (juce::Point<float> p)
{
    if (varCancelR.contains (p)) { tipsOpen = false; repaint(); return true; }
    for (int i = 0; i < (int) tipBtnR.size() && i < (int) tipList.size(); ++i)
        if (tipBtnR[(size_t) i].contains (p))
        {
            const int a = tipList[(size_t) i].action;
            if (a == 6) { tipsOpen = false; openVariants (MEL); return true; }
            proc.doTip (a); tipList = proc.tips(); repaint(); return true;
        }
    return true;
}
}
