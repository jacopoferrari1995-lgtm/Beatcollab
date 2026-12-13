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
    undoMark.p = &p; addMouseListener (&undoMark, true); setWantsKeyboardFocus (true);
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
    casR = { 600, 98, 120, 32 }; ideaR = { 726, 98, 120, 32 }; prevR = { 852, 98, 30, 32 }; nextR = { 918, 98, 30, 32 };
    // 3 porta fuori
    playR = { 984, 98, 100, 32 }; fmtR = { 1090, 98, 66, 32 }; midiR = { 1162, 98, 80, 32 };
    // corsie, raggruppate
    float y = 194; int prevG = -1; float gy0 = y;
    for (int l = 0; l < NL; ++l)
    {
        const int gr = groupOf (l);
        if (gr != prevG) { if (prevG >= 0) { groupR[prevG] = { 36, gy0, 20, y - 4 - gy0 }; y += 10; } gy0 = y; prevG = gr; }
        nameR[l] = { 62, y, 118, 28 }; muteR[l] = { 184, y + 6, 22, 16 }; varLR[l] = { 208, y + 6, 22, 16 }; diceR[l] = { 232, y + 6, 22, 16 };
        laneR[l] = { 290, y, 600, 28 };
        y += 32;
    }
    groupR[prevG] = { 36, gy0, 20, y - 4 - gy0 };
    drumR = { 62, 630, 230, 22 }; kitR = { 298, 630, 130, 22 };
    // 4 fallo vivere
    for (int i = 0; i < 4; ++i) knobs[i]->setBounds (juce::Rectangle<int> (926 + i * 81, 182, 78, 102).expanded (Knob::pad));
    varR = { 932, 292, 152, 30 }; abR = { 1090, 292, 72, 30 };
    for (int s2 = 0; s2 < NSEC; ++s2) secR[s2] = { 932.0f + s2 * 63, 350, 59, 26 };
    for (int m = 0; m < 8; ++m) memR[m] = { 932.0f + m * 39.3f, 404, 35, 26 };
    addR = { 1166, 476, 78, 20 };
    // suono
    soundR = { 40, 706, 130, 28 }; volR = { 176, 706, 160, 28 }; followR = { 342, 706, 230, 28 }; themeR = { 1150, 22, 86, 22 };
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
    panel (g, { 24, 152, 880, 512 }, K::violet, true); title (g, { 24, 152, 880, 512 }, U ("CORSIE  //  le 4 battute che stanno suonando"), K::violet);
    panel (g, { 916, 152, 340, 300 }, K::amber); step (g, 932, 162, 4, "FALLO VIVERE", "", K::amber);
    panel (g, { 916, 464, 340, 200 }, K::violet); title (g, { 916, 464, 340, 200 }, "RELAZIONI FRA CORSIE", K::violet);
    panel (g, { 24, 676, 1232, 108 }, K::mint); title (g, { 24, 676, 1232, 108 }, "SUONO INTERNO", K::mint);
    g.setFont (cap (6.5f)); g.setColour (K::faint);
    g.drawText ("SUONO", juce::Rectangle<float> (62, 182, 118, 10), juce::Justification::centredLeft);
    { const char* hd[4] = { "M", "V", "NEW", "CH" }; const float hx[4] = { 184, 208, 232, 256 }; const float hw[4] = { 22, 22, 22, 30 };
      for (int i = 0; i < 4; ++i) g.drawText (hd[i], juce::Rectangle<float> (hx[i] - 4, 182, hw[i] + 8, 10), juce::Justification::centred); }
    g.drawText (U ("SEZIONI  (ognuna ricorda macro e mute)"), juce::Rectangle<float> (932, 334, 320, 12), juce::Justification::centredLeft);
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
    // ---------------- 1 parti da
    chip (g, grooveR, grooveName (proc.groove) + "  v", false, K::cyan, 8.5f);
    chip (g, giroR, (proc.giro < 0 ? juce::String ("GIRO AUTO") : giroName (proc.giro).toUpperCase()) + "  v", proc.giro >= 0, K::cyan, 7.5f);
    chip (g, keyR, juce::String (keyNames[S->key]) + (S->minor ? " min" : " magg"), false, K::cyan, 9.0f);
    chip (g, halfR, "HALF", proc.half, K::cyan, 8.0f);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (U ("famiglia: ") + famName (famOfGroove (proc.groove)), juce::Rectangle<float> (40, 131, 380, 10), juce::Justification::centredLeft);
    // ---------------- 2 genera
    chip (g, casR, "CASUALE", flash > 0, K::pink, 9.5f);
    chip (g, ideaR, "NUOVA IDEA", flashIdea > 0, K::pink, 8.5f);
    chip (g, prevR, "<", false, K::pink, 9.0f); chip (g, nextR, ">", false, K::pink, 9.0f);
    g.setFont (num (8.0f)); g.setColour (K::sub);
    g.drawText (juce::String (proc.histIdx + 1) + "/" + juce::String ((int) proc.hist.size()), juce::Rectangle<float> (882, 98, 36, 32), juce::Justification::centred);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (U ("casuale: tutto nuovo (shift: anche i suoni)  |  nuova idea: stesse basi, parti nuove"), juce::Rectangle<float> (600, 131, 360, 10), juce::Justification::centredLeft);
    // ---------------- 3 porta fuori
    chip (g, playR, proc.v ("play") > 0.5f ? "ANTEPRIMA ON" : "ANTEPRIMA", proc.v ("play") > 0.5f, K::mint, 8.0f);
    chip (g, fmtR, proc.fmtWav ? "WAV" : "MIDI", proc.fmtWav, K::mint, 9.0f);
    chip (g, midiR, U ("TUTTO \xe2\x87\xa2"), dragging && dragLane == -1, K::mint, 8.5f);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (U ("trascina TUTTO o una corsia nella DAW"), juce::Rectangle<float> (984, 131, 260, 10), juce::Justification::centredLeft);
    // ---------------- corsie
    g.setFont (f (8.0f)); g.setColour (K::faint);
    g.drawText (U ("nome = suono  |  trascina la corsia = esporta  |  .mid o audio sulla corsia = carica"), juce::Rectangle<float> (430, 164, 460, 12), juce::Justification::centredRight);
    const double ppq = proc.uiPpq.load(); const int curBar = (int) std::floor (ppq / BPB), base = (curBar / BARS) * BARS;
    g.setFont (num (8.0f)); g.setColour (K::faint);
    for (int b = 0; b < BARS; ++b) g.drawText (juce::String (base + b + 1), juce::Rectangle<float> (laneR[0].getX() + laneR[0].getWidth() * b / BARS + 3, 182, 40, 10), juce::Justification::centredLeft);
    BarEvents be[BARS];
    for (int b = 0; b < BARS; ++b) { Macros mm = M; juce::uint32 sd = proc.seed.load(); if (proc.abOriginal.load()) { mm = { 0.5f, 0.5f, 0.0f, 0.0f }; sd = 1; } renderBar (*S, mm, sd, base + b, be[b]); }
    const bool drum1 = proc.v ("drum1") > 0.5f;
    for (int l = 0; l < NL; ++l)
    {
        auto r = laneR[l]; const bool mu = S->mute[(size_t) l]; const auto c = laneCol (l).withMultipliedAlpha (mu ? 0.45f : 1.0f);
        // nome e suono (clic = menu del suono)
        const auto nr = nameR[l];
        g.setColour (c.withAlpha (0.07f)); g.fillRoundedRectangle (nr, 5);
        g.setFont (f (10.0f, 1)); g.setColour (mu ? K::faint : K::ink); g.drawText (laneName (l), nr.withTrimmedLeft (8).withHeight (15).translated (0, 1), juce::Justification::centredLeft);
        { const auto& ls = (*snd)[(size_t) l]; g.setFont (f (7.5f)); g.setColour (c);
          g.drawText (soundLabel (l, ls).toUpperCase() + (std::abs (ls.gainDb) > 0.1f ? juce::String (" ") + (ls.gainDb > 0 ? "+" : "") + juce::String (juce::roundToInt (ls.gainDb)) : juce::String()) + "  v", nr.withTrimmedLeft (8).withTrimmedTop (15).withHeight (11), juce::Justification::centredLeft, true); }
        chip (g, muteR[l], "M", mu, K::red, 7.5f); chip (g, varLR[l], "V", S->var[(size_t) l], K::amber, 7.5f); chip (g, diceR[l], U ("\xe2\x9f\xb3"), false, K::pink, 8.0f);
        g.setFont (num (7.0f)); g.setColour (c); g.drawText (juce::String (drum1 && isDrum (l) ? 1 : l + 1), juce::Rectangle<float> (256, r.getY(), 30, r.getHeight()), juce::Justification::centred);
        // il rullo
        g.setColour (K::hi.withAlpha (dragging && dragLane == l ? 0.10f : 0.035f)); g.fillRoundedRectangle (r, 4);
        for (int b = 1; b < BARS * BPB; ++b) { g.setColour (K::hi.withAlpha (b % BPB == 0 ? 0.13f : 0.035f)); g.fillRect (r.getX() + r.getWidth() * b / (BARS * BPB), r.getY(), 1.0f, r.getHeight()); }
        g.saveState(); g.reduceClipRegion (r.toNearestInt());
        int lo = 127, hi = 0; for (auto& n : S->lane[(size_t) l]) { lo = juce::jmin (lo, n.note); hi = juce::jmax (hi, n.note); }
        auto yOf = [&] (int note) { return hi > lo ? r.getBottom() - 5 - (r.getHeight() - 9) * (note - lo) / (float) juce::jmax (1, hi - lo) : r.getCentreY() - 2; };
        for (auto& n : S->lane[(size_t) l]) { g.setColour (c.withAlpha (0.16f)); g.fillRect (r.getX() + r.getWidth() * n.t / (BARS * BPB), yOf (n.note), juce::jmax (2.0f, r.getWidth() * n.len / (BARS * BPB)), 3.5f); }
        if (! mu)
            for (int b = 0; b < BARS; ++b)
                for (int k = 0; k < be[b].n; ++k) if (be[b].ev[k].lane == l)
                {
                    const auto& e = be[b].ev[k]; const float x = r.getX() + r.getWidth() * (b * BPB + e.t) / (BARS * BPB);
                    g.setColour (c.withAlpha (0.35f + 0.6f * e.vel / 127.0f)); g.fillRect (x, yOf (juce::jlimit (lo, juce::jmax (lo, hi), e.note)), juce::jmax (2.0f, r.getWidth() * e.len / (BARS * BPB) - 1), 3.5f);
                }
        g.restoreState();
        if (S->lane[(size_t) l].empty()) { g.setFont (f (7.5f)); g.setColour (K::faint); g.drawText (U ("vuota: trascina un .mid o premi \xe2\x9f\xb3"), r.reduced (8, 0), juce::Justification::centredLeft); }
    }
    if (proc.uiPlaying.load()) { const float x = laneR[0].getX() + laneR[0].getWidth() * (float) std::fmod (ppq, (double) BARS * BPB) / (BARS * BPB); g.setColour (K::ink.withAlpha (0.7f)); g.fillRect (x, laneR[0].getY() - 4, 1.5f, laneR[NL - 1].getBottom() - laneR[0].getY() + 8); }
    chip (g, drumR, drum1 ? "BATTERIA TUTTA SU CH 1" : "OGNI CORSIA SUL SUO CANALE", drum1, K::amber, 7.5f);
    chip (g, kitR, "KIT CASUALE", false, K::mint, 8.0f);
    g.setFont (f (7.5f)); g.setColour (K::faint);
    g.drawText (U ("M muto  |  V varia con le macro  |  \xe2\x9f\xb3 parte nuova  |  CH canale MIDI (MIDI From = FLUX)"), juce::Rectangle<float> (436, 630, 456, 22), juce::Justification::centredLeft);
    // ---------------- 4 fallo vivere
    chip (g, varR, "VARIATE", flash > 0, K::amber, 11.0f);
    chip (g, abR, proc.abOriginal.load() ? "ORIG." : "A / B", proc.abOriginal.load(), K::red, 8.5f);
    g.setFont (num (7.5f)); g.setColour (K::faint); g.drawText ("seme " + juce::String ((int) (proc.seed.load() % 100000)), juce::Rectangle<float> (1166, 292, 84, 30), juce::Justification::centred);
    const int cs = juce::roundToInt (proc.v ("section"));
    for (int s2 = 0; s2 < NSEC; ++s2) chip (g, secR[s2], secName (s2), cs == s2, K::amber, 7.5f);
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
    {
        const float vv = (proc.v ("vol") + 30.0f) / 36.0f; g.setColour (K::lo.withAlpha (0.5f)); g.fillRoundedRectangle (volR, 6);
        g.setColour (K::mint.withAlpha (0.35f)); g.fillRoundedRectangle (volR.withWidth (volR.getWidth() * juce::jlimit (0.0f, 1.0f, vv)), 6);
        g.setFont (f (9.0f)); g.setColour (K::ink); g.drawText ("VOL " + juce::String (proc.v ("vol"), 1) + " dB", volR, juce::Justification::centred);
    }
    {
        const int rt = proc.uiFollowRoot.load(); const bool fo = proc.v ("follow") > 0.5f;
        chip (g, followR, fo ? (rt >= 0 ? U ("SEGUE LA TASTIERA: ") + keyNames[rt] : U ("SEGUI LA TASTIERA: ACCESO")) : U ("SEGUI LA TASTIERA: SPENTO"), fo, K::violet, 8.0f);
    }
    g.setFont (f (8.5f)); g.setColour (info.isNotEmpty() ? K::ink : K::sub);
    g.drawFittedText (info.isNotEmpty() ? info : U ("Tieni una nota sulla tastiera: 808 e parti melodiche cambiano tonalita'. Clic sul nome di una corsia per sceglierne il suono (synth, cyber, i tuoi campioni) e il livello; ") +
                      U ("il limitatore in uscita tiene tutto sotto -1 dB."), juce::Rectangle<int> (590, 702, 650, 40), juce::Justification::topLeft, 3);
}
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; dragging = false; auto S = proc.snap();
    if (themeR.contains (p)) { skin::cycle(); bg = {}; std::function<void (juce::Component*)> all = [&all] (juce::Component* c) { c->repaint(); for (auto* q : c->getChildren()) all (q); }; all (this); return; }
    juce::Component::SafePointer<Editor> sp0 (this);
    if (grooveR.contains (p))
    {
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub;
        const auto& D = jpg::dstyles();
        for (int i = 0; i < (int) D.size(); ++i) sub[famOf (D[(size_t) i])].addItem (1 + i, juce::String (D[(size_t) i].name), true, proc.groove == i);
        m.addSectionHeader (U ("GROOVE  (per famiglia: ognuna ha il suo arrangiamento)"));
        for (auto& kv : sub) m.addSubMenu (famName (kv.first), kv.second);
        m.addSeparator(); m.addItem (999, "VUOTO", true, proc.groove < 0);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; auto S2 = sp0->proc.snap(); sp0->proc.loadGroove (r == 999 ? -1 : r - 1, -1, S2->key, S2->minor, sp0->proc.half); sp0->repaint(); });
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
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; auto S2 = sp0->proc.snap(); const int gi = r == 999 ? -1 : r - 1;
            const bool mn = gi >= 0 ? jpg::progBank()[(size_t) gi].minor : S2->minor; sp0->proc.loadGroove (sp0->proc.groove, gi, S2->key, mn, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (keyR.contains (p))
    {
        juce::PopupMenu m, mn, mj; for (int k = 0; k < 12; ++k) { mn.addItem (1 + k, juce::String (keyNames[k]) + " minore", true, S->minor && S->key == k); mj.addItem (101 + k, juce::String (keyNames[k]) + " maggiore", true, ! S->minor && S->key == k); }
        m.addSectionHeader (U ("TONALITA' (stesso groove, parti nella nuova scala)")); m.addSubMenu ("Minore", mn); m.addSubMenu ("Maggiore", mj);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp0] (int r) { if (sp0 == nullptr || r <= 0) return; sp0->proc.loadGroove (sp0->proc.groove, sp0->proc.giro, (r - 1) % 100, r < 100, sp0->proc.half); sp0->repaint(); });
        return;
    }
    if (halfR.contains (p)) { proc.loadGroove (proc.groove, proc.giro, S->key, S->minor, ! proc.half); repaint(); return; }
    if (casR.contains (p)) { proc.casuale (e.mods.isShiftDown()); flash = 8; repaint(); return; }
    if (ideaR.contains (p)) { proc.newIdea(); flashIdea = 8; repaint(); return; }
    if (prevR.contains (p)) { proc.histStep (-1); repaint(); return; }
    if (nextR.contains (p)) { proc.histStep (1); repaint(); return; }
    if (kitR.contains (p)) { proc.randomKit (proc.kitSource); repaint(); return; }
    if (fmtR.contains (p)) { proc.fmtWav = ! proc.fmtWav; repaint(); return; }
    if (playR.contains (p)) { proc.setV ("play", proc.v ("play") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (varR.contains (p)) { proc.variate(); flash = 8; repaint(); return; }
    if (abR.contains (p)) { proc.abOriginal = ! proc.abOriginal.load(); repaint(); return; }
    if (soundR.contains (p)) { proc.setV ("sound", proc.v ("sound") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (followR.contains (p)) { proc.setV ("follow", proc.v ("follow") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (volR.contains (p)) { volStart = proc.v ("vol"); if (e.getNumberOfClicks() > 1) proc.setV ("vol", -6); return; }
    if (drumR.contains (p)) { proc.setV ("drum1", proc.v ("drum1") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    for (int l = 0; l < NL; ++l)
    {
        if (nameR[l].contains (p)) { soundMenu (l); return; }
        if (muteR[l].contains (p)) { proc.edit ([l] (Snap& s) { s.mute[(size_t) l] = ! s.mute[(size_t) l]; }); const int cs = juce::roundToInt (proc.v ("section")); proc.sections[(size_t) cs].mute = proc.snap()->mute; repaint(); return; }
        if (varLR[l].contains (p)) { proc.edit ([l] (Snap& s) { s.var[(size_t) l] = ! s.var[(size_t) l]; }); repaint(); return; }
        if (diceR[l].contains (p)) { proc.rerollLane (l); info = juce::String (laneName (l)) + U (": parte nuova (< per tornare indietro)."); repaint(); return; }
    }
    for (int s2 = 0; s2 < NSEC; ++s2) if (secR[s2].contains (p)) { proc.selectSection (s2); repaint(); return; }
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
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp, i, from] (int r) { if (sp == nullptr || r <= 0) return; sp->proc.edit ([i, from, r] (Snap& s) { if (i < s.rules.size()) (from ? s.rules[i].from : s.rules[i].to) = r - 1; }); sp->repaint(); });
            return;
        }
        if (u.type.contains (p))
        {
            juce::PopupMenu m; for (int t = 0; t < kRuleTypes; ++t) m.addItem (1 + t, juce::String (ruleName (t)) + "  -  " + U (ruleDesc (t)));
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp, i] (int r) { if (sp == nullptr || r <= 0) return; sp->proc.edit ([i, r] (Snap& s) { if (i < s.rules.size()) s.rules[i].type = r - 1; }); sp->repaint(); });
            return;
        }
    }
}
void Editor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = e.getMouseDownPosition().toFloat() / scaler.s;
    if (volR.contains (p)) { proc.setV ("vol", juce::jlimit (-30.0f, 6.0f, volStart + e.getDistanceFromDragStartX() / scaler.s * 0.25f - e.getDistanceFromDragStartY() / scaler.s * 0.25f)); repaint(); return; }
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    int lane = -2; if (midiR.contains (p)) lane = -1; else for (int l = 0; l < NL; ++l) if (laneR[l].contains (p)) lane = l;
    if (lane < -1) return;
    auto f = proc.fmtWav ? proc.exportWav (8, lane) : proc.exportMidi (8, lane); if (! f.existsAsFile()) return;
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
    m.addItem (80, U ("Nuova parte per questa corsia"));
    juce::PopupMenu src; static const char* sn[] = { "synth e cyber", "misto", "solo i miei campioni" };
    for (int s = 0; s < 3; ++s) src.addItem (70 + s, sn[s], true, proc.kitSource == s);
    m.addSubMenu (U ("KIT CASUALE pesca da"), src);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp, lane] (int r)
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
        else if (r >= 70 && r < 73) P.kitSource = r - 70;
        else if (r == 80) P.rerollLane (lane);
        sp->repaint();
    });
}
void Editor::filesDropped (const juce::StringArray& files, int x, int y)
{
    const auto p = juce::Point<float> ((float) x, (float) y) / scaler.s;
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
}
