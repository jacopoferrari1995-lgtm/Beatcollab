#include "PianoEditor.h"
#include <map>

namespace pno
{
static void chipBtn (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, juce::Colour c, float fs = 10.5f, bool hover = false) { jlook::button (g, r, c, on, hover, t, jkit::uf (fs * 0.92f)); }
static void panel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, const juce::String& title, const juce::String& sub)
{
    jlook::softShadow (g, r, 14); jlook::card (g, r, 14, c, true, false, false);
    g.setFont (jkit::uf (11.0f)); g.setColour (c); g.drawText (title, juce::Rectangle<float> (r.getX() + 18, r.getY() + 6, 400, 16), juce::Justification::centredLeft);
    g.setFont (jkit::mf (9.5f)); g.setColour (C::dim); g.drawText (sub, juce::Rectangle<float> (r.getRight() - 618, r.getY() + 6, 600, 16), juce::Justification::centredRight);
}
static void grp (juce::Graphics& g, float x, float y, float w, const juce::String& t)
{
    g.setColour (C::dim.withAlpha (0.4f)); g.fillRect (x, y + 12, w, 1.0f);
    g.setFont (jkit::mf (9.0f)); g.setColour (C::dim); g.drawText (t, juce::Rectangle<float> (x, y, w, 12), juce::Justification::centredLeft);
}
static jkit::Knob* knobById (juce::OwnedArray<jkit::Knob>& K, const char* id) { for (auto* k : K) if (k->getName() == id) return k; return nullptr; }
static juce::Colour modeCol (int m) { return m == P_ACCORDI ? C::amber : m == P_ARPEGGIO ? C::violet : m == P_DUEMANI ? C::red : m == P_COMPO ? C::yellow : C::green; }
static juce::Colour layerCol (int l) { return l == 0 ? C::violet : l == 1 ? C::amber : C::red; }
static bool isBlack (int n) { const int pc = ((n % 12) + 12) % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    skin::init ("piano", { 0xfff4d07a, 0xffc9b6ff, 0xffe96060, 0xff7ee0b0 }, 0xfff4d07a); C::sync();
    undoMark.p = &p; addMouseListener (&undoMark, true); setWantsKeyboardFocus (true);
    auto add = [&] (const char* id, const char* lab, juce::Colour c, std::function<juce::String (float)> f, const char* tip)
    {
        auto* prm = proc.apvts.getParameter (id);
        auto* k = knobs.add (new jkit::Knob (prm, c, lab)); k->text = [prm, f] { return f (prm->convertFrom0to1 (prm->getValue())); };
        k->setName (id); k->setHelpText (U (tip)); addAndMakeVisible (k); return k;
    };
    auto pct = [] (float v) { return v < 0.005f ? juce::String ("OFF") : juce::String (juce::roundToInt (v * 100)) + "%"; };
    add ("density", "DENSITA'", C::amber, pct, "Quanti colpi: sotto il 50% restano i piu' importanti (il battere), sopra si aggiungono colpi piu' leggeri.");
    add ("dyn", "DINAMICA", C::amber, pct, "Differenza fra battere, accenti e colpi leggeri.");
    add ("human", "UMANO", C::amber, pct, "Piccole imprecisioni di tempo e forza, come un pianista vero (dietro il battito nei generi soul).");
    add ("swing", "SWING", C::amber, pct, "Ritarda i sedicesimi in levare.");
    add ("rest", "PAUSE", C::amber, pct, "A fine frase la mano si ferma e lascia respirare.");
    add ("vary", "VARIAZIONE", C::amber, pct, "Quanto cambiano la risposta e la chiusura della frase (corse, respiri). La battuta-tipo resta sempre uguale, cosi' il giro resta in testa.");
    add ("roll", "ROLL", C::violet, pct, "L'accordo arpeggiato velocissimo dal basso all'alto, come lo suona un pianista (lo-fi, ballate). A zero tutte le note insieme.");
    add ("pedal", "PEDALE", C::violet, pct, "Pedale di risonanza: le note suonano fino al cambio d'accordo. A zero ogni nota dura solo il suo colpo.");
    add ("emb", "ABBELLIMENTI", C::violet, pct, "Acciaccature sulla nota alta, corse gospel a fine frase, note di passaggio nella melodia. Sempre nella scala.");
    add ("dbl", "DOPPIE", C::violet, pct, "Melodia: terze, seste o ottave sotto la nota (gospel, ballate).");
    add ("borrow", "INTERSCAMBIO", C::red, pct, "Accordi presi in prestito. Spento: la scala si rispetta sempre.");
    add ("inv", "RIVOLTI", C::red, pct, "Rivolti degli accordi: la sinistra prende la terza o la quinta quando cosi' il basso scende o sale per grado (Do - Sol/Si - Lam). A zero sempre la fondamentale.");
    add ("color", "COLORE BASE", C::red, [] (float v) { static const char* n[5] = { "AUTO", "TRIADI", "SETTIME", "NONE", "SUS/ADD9" }; return juce::String (n[juce::jlimit (0, 4, juce::roundToInt (v))]); }, "Colore degli accordi. AUTO: quello del genere (neo soul, gospel e lo-fi prendono le none). Ogni accordo puo' avere il suo: clic sull'accordo.");
    add ("tone", "TONO", C::phos, pct, "Quanto e' brillante il martelletto (o quanto si sporca il rhodes).");
    add ("room", "STANZA", C::phos, pct, "Il riverbero della stanza.");
    add ("body", "CORPO", C::phos, pct, "Pianoforti: cassa armonica e larghezza stereo. Rhodes e wurli: tremolo. Lo-fi: quanto ondeggia il nastro.");
    add ("vol", "VOLUME", C::text, [] (float v) { return v <= -35.9f ? juce::String ("-INF") : juce::String (v, 1) + " dB"; }, "Volume del suono interno (il MIDI non cambia).");
    addAndMakeVisible (sizeChip);
    setupBrowser();
    scaler.setup();
    startTimerHz (30);
}
void Editor::resized()
{
    const float s = scaler.update();
    for (int i = 0; i < 12; ++i) keyR[i] = { 44.0f + i * 47, 114, 43, 24 };
    for (int i = 0; i < kScales; ++i) scaleR[i] = { 44.0f + i * 94, 146, 90, 24 };
    genreR = { 44, 186, 98, 24 }; moodR = { 146, 186, 98, 24 }; halfR = { 248, 186, 46, 24 };
    for (int i = 0; i < 4; ++i) barsR[i] = { 300.0f + i * 34, 186, 31, 24 };
    for (int i = 0; i < 3; ++i) perBarR[i] = { 442.0f + i * 36, 186, 33, 24 };
    remR = { 558, 186, 28, 24 }; addR = { 590, 186, 28, 24 };
    stripR = { 44, 228, 524, 44 };
    for (int i = 0; i < 6; ++i) durR[i] = { 44.0f + i * 33, 277, 31, 18 };
    splitR = { 248, 277, 54, 18 }; mergeR = { 305, 277, 54, 18 }; delR = { 362, 277, 46, 18 }; strumR = { 414, 277, 154, 18 };
    lockR = { 576, 228, 48, 44 };
    kbR = { 664, 132, 472, 96 };
    for (int i = 0; i < 3; ++i) octR[i] = { 830.0f + i * 104, 266, 100, 24 };
    for (int i = 0; i < kPModes; ++i) modeR[i] = { 44, 344.0f + i * 44, 140, 38 };
    styleR = { 204, 344, 150, 26 }; voiceR = { 358, 344, 150, 26 }; secR = { 512, 344, 168, 26 }; secDiceR = { 684, 344, 26, 26 };
    ritR = { 716, 344, 118, 26 }; ritDiceR = { 836, 344, 24, 26 };
    rotR = { 520, 376, 96, 24 }; writeR = { 620, 376, 76, 24 }; gridBtnR = { 700, 376, 144, 24 };
    rollR = { 204, 456, 640, 180 }; sezB.place (204, 404, 640);
    dragR = { 866, 344, 206, 46 }; fmtR = { 1076, 344, 62, 46 }; for (int i = 0; i < 3; ++i) spazioR[i] = { 866.0f + i * 92, 444, 88, 20 };
    for (int i = 0; i < 4; ++i) handR[i] = { 866.0f + i * 69, 394, 65, 20 };
    genR = { 866, 418, 88, 22 }; varR = { 958, 418, 88, 22 }; rndR = { 1050, 418, 88, 22 };
    playR = { 866, 470, 134, 22 }; liveR = { 1004, 470, 134, 22 }; midiR = { 866, 496, 272, 22 }; keysR = { 866, 522, 272, 22 };
    snapR = { 866, 548, 134, 22 }; resetEditR = { 1004, 548, 134, 22 };
    followR = { 866, 574, 272, 22 }; ear.earR = { 866, 600, 272, 22 }; ear.relR = { 866, 625, 134, 20 }; ear.linkR = { 1004, 625, 134, 20 };
    auto put = [this] (const char* id, int x, int y) { if (auto* k = knobById (knobs, id)) k->setBounds (x, y, 74, 100); };
    int x = 44; for (auto* id : { "density", "dyn", "human", "swing", "rest", "vary" }) { put (id, x, 696); x += 80; }
    x += 16; for (auto* id : { "roll", "pedal", "emb", "dbl" }) { put (id, x, 696); x += 80; }
    x += 16; for (auto* id : { "borrow", "inv", "color" }) { put (id, x, 696); x += 80; }
    for (int i = 0; i < kPSounds; ++i) soundR[i] = { 44.0f + (i % 4) * 192, 822.0f + (i / 4) * 34, 186, 28 };
    x = 830; for (auto* id : { "tone", "room", "body" }) { put (id, x, 812); x += 80; }
    put ("vol", 1070, 812);
    listenR = { 44, 892, 260, 20 };
    undoR = { 700, 22, 70, 32 }; redoR = { 774, 22, 70, 32 }; themeR = { 1066, 24, 90, 28 };
    prevR = { 316, 22, 28, 32 }; presetR = { 346, 22, 316, 32 }; nextR = { 664, 22, 28, 32 };
    browser.setBounds (0, 0, W, H);
    sizeChip.setBounds (W - 76, H - 16, 58, 14);
    bg = {};
    jlook::scaleChildren (*this, s);
}
void Editor::paintStatic (juce::Graphics& g)
{
    const float Wf = (float) W, Hf = (float) H;
    jlook::backdrop (g, { 0, 0, Wf, Hf }, C::amber, C::violet);
    jlook::header (g, { 0, 0, Wf, 72 }, "PIANO", C::amber, U ("ACCORDI  ARPEGGI  DUE MANI  MELODIA"), C::violet, C::red);
    panel (g, { 24, 88, 604, 214 }, C::amber, U ("GIRO"), U ("TONALITA' / SCALA / GENERE / ACCORDI"));
    panel (g, { 644, 88, 512, 214 }, C::violet, U ("TASTIERA"), U ("LE DUE MANI SULL'ACCORDO"));
    panel (g, { 24, 318, 1132, 334 }, C::red, U ("PARTE"), U ("PIANO ROLL MODIFICABILE: GLI ACCORDI IN ALTO SI CAMBIANO E SI TRASCINANO"));
    panel (g, { 24, 668, 1132, 250 }, C::phos, U (""), U (""));
    g.setFont (jkit::mf (9.0f)); g.setColour (C::dim); g.drawText (U ("il suono serve per ascoltare e per il WAV: il MIDI esce uguale"), juce::Rectangle<float> (316, 892, 490, 20), juce::Justification::centredLeft);
    grp (g, 300, 172, 84, U ("BATTUTE")); grp (g, 442, 172, 108, U ("ACC. PER BATT.")); grp (g, 558, 172, 60, U ("ACCORDI")); grp (g, 146, 172, 98, U ("MOOD")); grp (g, 248, 172, 46, U ("TEMPO"));
    grp (g, 44, 172, 98, U ("GENERE")); grp (g, 44, 213, 580, U ("GIRO: CLIC CAMBIA, TRASCINA ANTICIPA O RITARDA, BORDO DESTRO = DURATA"));
    grp (g, 830, 252, 308, U ("OTTAVA"));
    grp (g, 44, 682, 474, U ("SUONATA")); grp (g, 540, 682, 312, U ("MANI")); grp (g, 876, 682, 234, U ("ARMONIA"));
    grp (g, 44, 798, 762, U ("PIANOFORTE")); grp (g, 830, 798, 234, U ("CARATTERE")); grp (g, 1070, 798, 74, U ("USCITA"));
}
void Editor::drawKeys (juce::Graphics& g, const Part& P, int slot)
{
    const auto r = kbR; const int lo = proc.vi ("octave") < 0 ? 24 : 36, hi = lo + 60;
    int whites = 0; for (int n = lo; n <= hi; ++n) whites += ! isBlack (n);
    const float ww = r.getWidth() / (float) whites, bw = ww * 0.62f, bh = r.getHeight() * 0.6f;
    std::map<int, int> lay;   // nota -> strato (per i colori), solo l'accordo scelto
    if (slot >= 0) for (auto& e : P.ev) if (e.slot == slot) { auto it = lay.find (e.note); if (it == lay.end() || e.layer > it->second) lay[e.note] = e.layer; }
    auto keyX = [&] (int n) { int w = 0; for (int m = lo; m < n; ++m) w += ! isBlack (m); return r.getX() + w * ww; };
    g.setColour (C::bg.withAlpha (0.6f)); g.fillRoundedRectangle (r.expanded (6), 6);
    for (int n = lo; n <= hi; ++n)
    {
        if (isBlack (n)) continue;
        const auto k = juce::Rectangle<float> (keyX (n), r.getY(), ww - 1.0f, r.getHeight());
        const bool on = proc.sounding[(size_t) n].load(); auto it = lay.find (n);
        g.setColour (on ? C::green.withAlpha (0.85f) : it != lay.end() ? layerCol (it->second).withAlpha (0.85f) : C::text.withAlpha (0.82f));
        g.fillRoundedRectangle (k, 2.0f);
        if (n % 12 == 0) { g.setFont (jkit::mf (7.5f)); g.setColour (C::bg.withAlpha (0.7f)); g.drawText ("C" + juce::String (n / 12 - 1), k.withTrimmedTop (k.getHeight() - 12), juce::Justification::centred); }
    }
    for (int n = lo; n <= hi; ++n)
    {
        if (! isBlack (n)) continue;
        const auto k = juce::Rectangle<float> (keyX (n) - bw * 0.5f, r.getY(), bw, bh);
        const bool on = proc.sounding[(size_t) n].load(); auto it = lay.find (n);
        g.setColour (on ? C::green : it != lay.end() ? layerCol (it->second) : C::bg.brighter (0.1f));
        g.fillRoundedRectangle (k, 1.5f);
        g.setColour (C::bg.withAlpha (0.8f)); g.drawRoundedRectangle (k, 1.5f, 0.8f);
    }
    // leggenda
    g.setFont (jkit::mf (8.5f));
    static const char* ln[3] = { "SINISTRA", "DESTRA", "MELODIA" };
    for (int l = 0; l < 3; ++l) { const float x = 664.0f + l * 86; g.setColour (layerCol (l)); g.fillRoundedRectangle (x, 240, 10, 10, 2); g.setColour (C::dim); g.drawText (ln[l], juce::Rectangle<float> (x + 14, 237, 70, 16), juce::Justification::centredLeft); }
}
void Editor::drawRoll (juce::Graphics& g, const Part& P)
{
    const auto r = rollR; const double L = P.len();
    g.setColour (C::bg.withAlpha (0.6f)); g.fillRoundedRectangle (r.expanded (4), 6);
    if (! editing)
    {
        int lo = 127, hi = 0; for (auto& e : P.ev) { lo = juce::jmin (lo, e.note); hi = juce::jmax (hi, e.note); }
        if (lo > hi) { lo = 48; hi = 72; }
        rollLo = lo - 2; rollHi = hi + 2; if (rollHi - rollLo < 24) { const int c = (rollLo + rollHi) / 2; rollLo = c - 12; rollHi = c + 12; }
    }
    const auto S = proc.settings(); const auto sset = scaleSet (S.key, S.scale);
    const float nh = r.getHeight() / (float) (rollHi - rollLo + 1);
    for (int n = rollLo; n <= rollHi; ++n) if (sset[(size_t) (((n % 12) + 12) % 12)]) { g.setColour (C::text.withAlpha (n % 12 == S.key ? 0.08f : 0.03f)); g.fillRect (r.getX(), ny (n), r.getWidth(), nh); }
    g.setFont (jkit::mf (8)); g.setColour (C::faint);
    for (int n = rollLo; n <= rollHi; ++n) if (n % 12 == S.key) g.drawText (juce::String (noteName (n % 12)) + juce::String (n / 12 - 1), juce::Rectangle<float> (r.getX() + 2, ny (n) - 4, 30, nh + 8), juce::Justification::centredLeft);
    const double gd = grid() > 0 ? grid() : 0.25;
    for (double b = 0; b <= L + 1e-6; b += gd) { const bool bar = std::abs (std::fmod (b, 4.0)) < 1e-6, beat = std::abs (b - std::round (b)) < 1e-6; g.setColour (C::dim.withAlpha (bar ? 0.5f : beat ? 0.2f : 0.07f)); g.fillRect (bx (b, L), r.getY(), 1.0f, r.getHeight()); }
    ear.paintRef (g, r, rollLo, rollHi, L);
    chordLabels.clear();
    if (proc.canz.sez() != gtr::SZ_RIT) gtr::accordiSez (g, P, r);
    else
    {
        const auto cells = cd.moved ? cd.prev : proc.giro(); const int nc = (int) cells.size(); Settings gs; gs.key = S.key; gs.scale = S.scale; gs.genre = S.genre; gs.color = effColor (S);
        double t = 0;
        for (int i = 0; t < L - 0.05 && i < 512; ++i)
        {
            const int k = i % nc; const auto& ce = cells[(size_t) k]; const double t2 = juce::jmin (L, t + ce.beats);
            const bool live = ! cd.moved && i < (int) P.chords.size(); const auto c = live ? P.chords[(size_t) i] : slotChord (gs, ce.code);
            const float x = bx (t, L), x2 = bx (t2, L); const juce::Rectangle<float> cr (x + 1, r.getY() - 22, juce::jmax (4.0f, x2 - x - 2), 18);
            const bool hov = cr.contains (getMouseXYRelative().toFloat() / scaler.s) || (cd.kind > 0 && cd.cell == k); const auto col = c.borrowed ? C::red : C::amber;
            g.setColour (col.withAlpha (hov ? 0.35f : selSlot == k ? 0.24f : 0.12f)); g.fillRoundedRectangle (cr, 4);
            g.setColour (col.withAlpha (0.7f)); g.fillRect (cr.getRight() - 2.5f, cr.getY() + 5, 1.5f, 8.0f);
            if (cr.getWidth() > 18) { g.setFont (jkit::uf (juce::jlimit (6.5f, 9.5f, cr.getWidth() / juce::jmax (2.0f, (float) c.name.length() * 0.7f)))); g.setColour (col); g.drawText (c.name, cr.reduced (4, 0), juce::Justification::centredLeft, false); }
            if (ce.strum != ST_AUTO && cr.getWidth() > 60) drawStrum (g, { cr.getRight() - 18, cr.getY() + 4, 12, 10 }, ce.strum, C::green);
            if (std::fmod (t, 4.0) > 0.01) { g.setColour (col.withAlpha (0.35f)); g.fillRect (x, r.getY(), 1.0f, r.getHeight()); }   // cambi fuori dal battere
            chordLabels.push_back ({ cr, k }); t = t2;
        }
    }
    resolveSel (P);
    std::vector<bool> isSel (P.ev.size(), false); for (int i : sel) if (i >= 0 && i < (int) P.ev.size()) isSel[(size_t) i] = true;
    for (size_t i = 0; i < P.ev.size(); ++i)
    {
        const auto& e = P.ev[i]; const auto nr = noteRect (e, L);
        g.setColour (layerCol (e.layer).withAlpha (0.3f + 0.65f * e.vel)); g.fillRect (nr);
        if (isSel[i]) { g.setColour (C::text); g.drawRect (nr.expanded (1), 1.5f); }
    }
    if (editMode == 3) { g.setColour (C::text.withAlpha (0.15f)); g.fillRect (marquee); g.setColour (C::text.withAlpha (0.6f)); g.drawRect (marquee, 1.0f); }
    sezB.vuota (g, r, P, "il piano");
    const double pb = proc.uiBeat.load();
    if (pb >= 0) { g.setColour (C::text); g.fillRect (bx (pb, L), r.getY() - 2, 1.5f, r.getHeight() + 4); }
}
juce::Rectangle<float> Editor::gridCell (int row, int k) const
{
    const float lx = rollR.getX() + 70, cw = (rollR.getWidth() - 74) / 16.0f, ch = (rollR.getHeight() - 20) / 5.0f;
    return { lx + k * cw, rollR.getY() + 10 + row * ch, cw - 3, ch - 4 };
}
void Editor::drawGrid (juce::Graphics& g)
{
    g.setColour (C::bg.withAlpha (0.6f)); g.fillRoundedRectangle (rollR.expanded (4), 6);
    const auto gr = proc.grid(); static const char* lab[5] = { "OTTAVA SU", "NOTA ALTA", "SECONDA", "TERZA", "BASSO" };
    for (int r = 0; r < 5; ++r)
    {
        const auto c0 = gridCell (r, 0); const auto col = r == 4 ? C::violet : C::amber;
        g.setFont (jkit::uf (9.0f)); g.setColour (col); g.drawText (lab[r], juce::Rectangle<float> (rollR.getX() + 6, c0.getY(), 64, c0.getHeight()), juce::Justification::centredLeft);
        for (int k = 0; k < 16; ++k) { const auto c = gridCell (r, k); const bool on = gr[(size_t) r] & (1 << k); g.setColour (on ? col : C::dim.withAlpha (k % 4 == 0 ? 0.25f : 0.12f)); g.fillRoundedRectangle (c, 3); }
    }
    const double pb = proc.uiBeat.load();
    if (pb >= 0) { const int k = (int) (std::fmod (pb, 4.0) * 4.0); const auto c = gridCell (0, k); g.setColour (C::text.withAlpha (0.5f)); g.fillRect (c.getX(), rollR.getY() + 4, 2.0f, rollR.getHeight() - 8); }
    g.setFont (jkit::mf (9)); g.setColour (C::dim);
    g.drawText (U ("una battuta in sedicesimi, ripetuta. Segue da sola il voicing di ogni accordo."), juce::Rectangle<float> (rollR.getX() + 70, rollR.getBottom() - 12, rollR.getWidth() - 74, 12), juce::Justification::centredLeft);
}
void Editor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scaler.s));
    const float sc = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (bg.isNull() || std::abs (bgScale - sc) > 0.01f || bgTheme != skin::cur())
    {
        bgTheme = skin::cur(); bgScale = sc; bg = juce::Image (juce::Image::RGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), false);
        juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (sc)); paintStatic (ig);
    }
    { g.saveState(); g.addTransform (juce::AffineTransform::scale (1.0f / sc)); g.drawImageAt (bg, 0, 0); g.restoreState(); }
    auto P = proc.part(); const auto S = proc.settings();
    jkit::lcd (g, presetR, 8, C::amber); jlook::glass (g, presetR, 8);
    {
        juce::String gname ("I MIEI"); if (proc.curPreset >= 0) gname = juce::String (presets()[(size_t) proc.curPreset].name).upToFirstOccurrenceOf (" | ", false, false);
        g.setFont (jkit::mf (9)); g.setColour (C::dim); g.drawText (gname, presetR.withHeight (12).translated (0, 2), juce::Justification::centred);
        glowText (g, proc.presetName.toUpperCase(), presetR.withTrimmedTop (10), C::amber, mf (12.0f), juce::Justification::centred);
    }
    g.setFont (jkit::uf (16)); g.setColour (C::amber); g.drawText ("<", prevR, juce::Justification::centred); g.drawText (">", nextR, juce::Justification::centred);
    chipBtn (g, undoR, U ("\xe2\x86\xb6 ANNULLA"), false, proc.undo.canUndo() ? C::green : C::dim, 9.5f);
    chipBtn (g, redoR, U ("RIPETI \xe2\x86\xb7"), false, proc.undo.canRedo() ? C::green : C::dim, 9.5f);
    skin::chipDraw (g, themeR, hoverId == 900);
    const bool flats = prefersFlats (S.key, S.scale);
    for (int i = 0; i < 12; ++i) chipBtn (g, keyR[i], spell (i, flats), S.key == i, C::amber, 10.5f, hoverId == 100 + i);
    for (int i = 0; i < kScales; ++i) chipBtn (g, scaleR[i], scaleName (i), S.scale == i, C::amber, 10.0f, hoverId == 120 + i);
    chipBtn (g, genreR, juce::String (genreName (S.genre)) + U (" \xe2\x96\xbe"), true, C::yellow, 9.5f, hoverId == 130);
    chipBtn (g, moodR, juce::String (moodName (S.mood)) + U (" \xe2\x96\xbe"), true, C::yellow, 9.5f, hoverId == 132);
    chipBtn (g, halfR, "HALF", proc.v ("half") > 0.5f, C::yellow, 9.5f, hoverId == 175);
    for (int i = 0; i < 4; ++i) chipBtn (g, barsR[i], juce::String (barsOf (i + 1)), proc.vi ("bars") == i + 1, C::amber, 10.5f, hoverId == 140 + i);
    { static const char* pb[3] = { "1", "2", "1/2" }; const bool tlOn = proc.hasTimeline(); for (int i = 0; i < 3; ++i) chipBtn (g, perBarR[i], pb[i], ! tlOn && proc.vi ("perBar") == i, C::amber, 10.5f, hoverId == 150 + i); }
    const auto cells = cd.moved ? cd.prev : proc.giro(); const int nc = (int) cells.size(); selSlot = juce::jlimit (0, juce::jmax (0, nc - 1), selSlot);
    chipBtn (g, remR, "-", false, nc > 1 ? C::amber : C::dim, 13, hoverId == 160); chipBtn (g, addR, "+", false, nc < 32 ? C::amber : C::dim, 13, hoverId == 161);
    chipBtn (g, lockR, proc.lockOn() ? U ("GIRO\nBLOCC.") : proc.duo.holdsGiro() ? U ("DALL'\nALTRO") : U ("BLOCCA\nGIRO"), proc.progLocked(), C::red, 8.0f, hoverId == 162);
    Settings gs; gs.key = S.key; gs.scale = S.scale; gs.genre = S.genre; gs.color = effColor (S);
    g.setColour (C::bg.withAlpha (0.6f)); g.fillRoundedRectangle (stripR.expanded (3), 6);
    { const double L = cellsLen (cells); for (double b = 0; b <= L + 1e-6; b += 1.0) { const bool bar = std::fmod (b, 4.0) < 0.01; g.setColour (C::dim.withAlpha (bar ? 0.8f : 0.3f)); g.fillRect (stripR.getX() + (float) (b / L) * stripR.getWidth() - 0.5f, stripR.getBottom() - (bar ? 1.0f : 0.0f), 1.0f, bar ? 5.0f : 3.0f); } }
    for (int i = 0; i < nc; ++i)
    {
        const auto r = cellRect (cells, i).reduced (1.0f, 0); const auto& ce = cells[(size_t) i]; const auto c = slotChord (gs, ce.code);
        const bool here = proc.uiPlaying.load() && proc.uiSlot.load() >= 0 && (proc.uiSlot.load() % nc) == i;
        const auto col = c.borrowed ? C::red : C::amber; const bool on = here || selSlot == i;
        g.setColour (col.withAlpha (here ? 0.5f : on ? 0.32f : hoverSlot == i ? 0.24f : 0.13f)); g.fillRoundedRectangle (r, 5);
        g.setColour (col.withAlpha (on ? 1.0f : 0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 5, on ? 1.5f : 1.0f);
        g.setColour (col.withAlpha (0.8f)); g.fillRoundedRectangle (r.getRight() - 4.0f, r.getY() + 14, 2.0f, 16.0f, 1.0f);   // maniglia della durata
        const float w = r.getWidth();
        if (w >= 20)
        {
            const float fs = juce::jlimit (7.0f, 13.0f, w / juce::jmax (2.2f, (float) c.name.length() * 0.68f));
            g.setFont (jkit::uf (fs)); g.setColour (on ? C::text : col); g.drawText (c.name, r.withTrimmedTop (12).withTrimmedBottom (12).withTrimmedRight (4), juce::Justification::centred, false);
            g.setFont (jkit::uf (8.0f)); g.setColour (C::dim); g.drawText (degreeRoman (ce.code, S.scale, S.key), r.withHeight (13).translated (0, 1), juce::Justification::centred, false);
            g.setFont (jkit::mf (8.0f)); g.drawText (durName (ce.beats), r.withTrimmedTop (r.getHeight() - 12).reduced (4, 0), juce::Justification::centredLeft, false);
        }
        if (ce.strum != ST_AUTO && w >= 34) drawStrum (g, { r.getRight() - 18, r.getBottom() - 12, 12, 9 }, ce.strum, C::green);
    }
    {
        static const char* dn[6] = { "1/8", "1/4", "1/2", "3/4", "1", "2" }; static const double dv[6] = { 0.5, 1, 2, 3, 4, 8 };
        const auto& ce = cells[(size_t) selSlot];
        for (int i = 0; i < 6; ++i) chipBtn (g, durR[i], dn[i], std::abs (ce.beats - dv[i]) < 0.01, C::amber, 9.0f, hoverId == 180 + i);
        chipBtn (g, splitR, "DIVIDI", false, C::amber, 8.5f, hoverId == 186); chipBtn (g, mergeR, "UNISCI", false, selSlot + 1 < nc ? C::amber : C::dim, 8.5f, hoverId == 187);
        chipBtn (g, delR, "TOGLI", false, nc > 1 ? C::red : C::dim, 8.5f, hoverId == 188);
        chipBtn (g, strumR, juce::String ("STRUM: ") + strumName (ce.strum) + U (" \xe2\x96\xbe"), ce.strum != ST_AUTO, C::green, 8.0f, hoverId == 189);
    }
    // TASTIERA
    {
        const int sl = proc.uiPlaying.load() && proc.uiSlot.load() >= 0 ? proc.uiSlot.load() : (P != nullptr ? juce::jlimit (0, juce::jmax (0, (int) P->chords.size() - 1), selSlot) : 0);
        if (P != nullptr && sl < (int) P->chords.size())
        {
            glowText (g, P->chords[(size_t) sl].name, { 760, 100, 200, 22 }, C::violet, jkit::uf (18), juce::Justification::centredLeft);
            drawKeys (g, *P, sl);
        }
        static const char* on[3] = { "-1 OTTAVA", "NORMALE", "+1 OTTAVA" };
        for (int i = 0; i < 3; ++i) chipBtn (g, octR[i], on[i], proc.vi ("octave") == i - 1, C::violet, 9, hoverId == 170 + i);
    }
    // PARTE
    {
        const int m = S.mode;
        for (int i = 0; i < kPModes; ++i) chipBtn (g, modeR[i], pmodeName (i), m == i, modeCol (i), 12.0f, hoverId == 200 + i);
        const auto& sl = pstyles (m);
        chipBtn (g, styleR, juce::String ("STILE: ") + sl[(size_t) juce::jlimit (0, (int) sl.size() - 1, proc.vi ("style"))].name + U (" \xe2\x96\xbe"), false, modeCol (m), 8.5f, hoverId == 280);
        chipBtn (g, voiceR, juce::String ("VOICING: ") + pvoiceName (S.voicing) + U (" \xe2\x96\xbe"), true, C::amber, 8.5f, hoverId == 288);
        if (m == P_ARPEGGIO)
        {
            chipBtn (g, secR, juce::String ("FIGURA: ") + pfigOf (S.fig).name + U (" \xe2\x96\xbe"), true, C::violet, 8.5f, hoverId == 281);
            chipBtn (g, secDiceR, U ("\xe2\x86\xbb"), false, C::violet, 12, hoverId == 282);
        }
        else if (m == P_ACCORDI)
        {
            chipBtn (g, secR, U ("SINISTRA: DAL VOICING"), false, C::dim, 8.5f, false);
        }
        else
        {
            chipBtn (g, secR, juce::String ("SINISTRA: ") + pleftName (S.lh) + U (" \xe2\x96\xbe"), true, C::violet, 8.5f, hoverId == 281);
            chipBtn (g, secDiceR, U ("\xe2\x86\xbb"), false, C::violet, 12, hoverId == 282);
        }
        const bool fr = m == P_ARPEGGIO && pfigFrase (S.fig);
        chipBtn (g, ritR, fr ? U ("RITMO: NELLA FRASE") : juce::String (m == P_COMPO ? "HOOK: " : m == P_MELODIA ? "" : "RITMO: ") + ritName (m, S.rit) + U (" \xe2\x96\xbe"), ! fr, fr ? C::dim : C::red, 8.5f, ! fr && hoverId == 283);
        chipBtn (g, ritDiceR, U ("\xe2\x86\xbb"), false, C::red, 12, hoverId == 284);
        g.setFont (jkit::mf (9.5f)); g.setColour (C::dim);
        juce::String desc;
        if (m == P_ARPEGGIO && pfigFrase (S.fig)) desc = U ("frase di due battute: ") + U (fraseOf (S.fig - kPFrase0).note);
        else if (m == P_ARPEGGIO) desc = S.fig == kPFigGrid ? U ("figura disegnata nella griglia") : U ("note: ") + (S.fig == kPFigLibera ? S.figSeq : juce::String (pfigOf (S.fig).seq)) + U ("  (B basso, A alternato, 1 alta, 2 3 4, U ottava su)");
        else if (m == P_ACCORDI) desc = U (pvoiceNote (S.voicing));
        else desc = U (pleftNote (S.lh));
        g.drawFittedText (desc, juce::Rectangle<float> (204, 376, m == P_ARPEGGIO ? (fr ? 410.0f : 312.0f) : 640.0f, 24).toNearestInt(), juce::Justification::centredLeft, 1);
        if (m == P_ARPEGGIO)
        {
            if (! fr) chipBtn (g, rotR, juce::String ("PARTENZA ") + juce::String (proc.vi ("rot") + 1), proc.vi ("rot") > 0, C::violet, 9, hoverId == 286);
            chipBtn (g, writeR, U ("SCRIVI"), S.fig == kPFigLibera, C::violet, 9, hoverId == 287);
            chipBtn (g, gridBtnR, gridEdit ? U ("TORNA AL PIANO ROLL") : U ("DISEGNA LA FIGURA"), gridEdit, C::violet, 9, hoverId == 285);
        }
        sezB.paint (g, C::green);
        if (gridEdit && m == P_ARPEGGIO) drawGrid (g); else if (P != nullptr) drawRoll (g, editing ? edPart : *P);
        const auto c = dragging ? C::green : C::amber;
        jlook::button (g, dragR, c, dragging, hoverId == 230, "", jkit::uf (10));
        g.setFont (jkit::uf (12.5f)); g.setColour (c); g.drawText (proc.fmtWav ? U ("TRASCINA IL WAV") : U ("TRASCINA IL MIDI"), dragR.withHeight (24).translated (0, 4), juce::Justification::centred);
        static const char* hn[4] = { "", " - mano sinistra", " - mano destra", " - solo melodia" };
        g.setFont (jkit::mf (9.0f)); g.setColour (C::dim); g.drawText ((proc.canz.sez() == gtr::SZ_RIT ? juce::String() : juce::String (gtr::sezName (proc.canz.sez())) + ", ") + juce::String (proc.part()->bars) + U (" battute") + U (hn[proc.hand + 1]), dragR.withTrimmedTop (28).withHeight (14), juce::Justification::centred);
        {
            const auto fc = proc.fmtWav ? C::green : C::violet;
            jlook::button (g, fmtR, fc, proc.fmtWav, hoverId == 238, "", jkit::uf (10));
            g.setFont (jkit::mf (7.5f)); g.setColour (C::dim); g.drawText ("FORMATO", fmtR.withHeight (14).translated (0, 3), juce::Justification::centred);
            g.setFont (jkit::uf (12)); g.setColour (fc); g.drawText (proc.fmtWav ? "WAV" : "MIDI", fmtR.withTrimmedTop (15).withHeight (24), juce::Justification::centred);
        }
        { static const char* hl[4] = { "TUTTO", "SINISTRA", "DESTRA", "MELODIA" }; for (int i = 0; i < 4; ++i) chipBtn (g, handR[i], hl[i], proc.hand == i - 1, i == 1 ? C::violet : i == 2 ? C::amber : i == 3 ? C::red : C::text, 8.0f, hoverId == 240 + i); }
        chipBtn (g, genR, U ("GENERA GIRO"), false, C::yellow, 9.5f, hoverId == 231); chipBtn (g, varR, U ("VARIA"), false, C::yellow, 9.5f, hoverId == 232); chipBtn (g, rndR, U ("A CASO"), false, C::red, 9.5f, hoverId == 237);
        { static const char* pn[3] = { "PIENA", "RADA", "RICAMATA" }; const int sp = proc.spazio(); for (int i = 0; i < 3; ++i) chipBtn (g, spazioR[i], U (pn[i]), sp == i, C::violet, 9.5f, hoverId == 320 + i); }
        chipBtn (g, playR, proc.v ("play") > 0.5f ? U ("\xe2\x96\xa0 FERMA") : U ("\xe2\x96\xb6 PROVA"), proc.v ("play") > 0.5f, C::green, 10, hoverId == 233);
        { auto KP = proc.part(); const bool kk = proc.v ("keys") > 0.5f; chipBtn (g, keysR, kk && KP != nullptr ? gtr::keyChordsText (*KP) : U ("TASTI = ACCORDI"), kk, C::amber, kk ? 9.5f : 10.0f, hoverId == 239); }
        chipBtn (g, liveR, U ("GIRO IN PLAY"), proc.v ("live") > 0.5f, C::green, 10, hoverId == 234);
        chipBtn (g, midiR, U ("MIDI OUT"), proc.v ("midiOut") > 0.5f, C::green, 10, hoverId == 235);
        { static const char* sn[4] = { "GRIGLIA 1/16", "GRIGLIA 1/8", "GRIGLIA TERZINE", "GRIGLIA LIBERA" }; chipBtn (g, snapR, sn[snapIdx], false, C::violet, 9, hoverId == 270); }
        chipBtn (g, followR, proc.following() ? U ("SEGUI GUITAR: ACCESO") : U ("SEGUI GUITAR"), proc.following(), C::green, 9.5f, hoverId == 295);
ear.paint (g);
        const bool ed = proc.edited();
        chipBtn (g, resetEditR, ed ? U ("TORNA AL GENERATO") : U ("NON MODIFICATO"), ed, ed ? C::red : C::dim, 9, hoverId == 271);
    }
    // SUONO
    for (int i = 0; i < kPSounds; ++i) chipBtn (g, soundR[i], psoundName (i), proc.vi ("sound") == i, C::phos, 10.0f, hoverId == 320 + i);
    chipBtn (g, listenR, proc.v ("listen") > 0.5f ? U ("SUONO ACCESO") : U ("SUONO SPENTO (SOLO MIDI)"), proc.v ("listen") > 0.5f, C::phos, 9.0f, hoverId == 310);
    g.setFont (jkit::mf (10)); g.setColour (C::dim);
    if (const auto dm = proc.duo.message().isNotEmpty() ? proc.duo.message() : proc.following() && info.isEmpty() ? proc.linkStatus : juce::String(); dm.isNotEmpty()) { g.setColour (C::green); g.drawText (dm, juce::Rectangle<float> (30, (float) H - 24, 1030, 14), juce::Justification::centredLeft); } else
    g.drawText (info.isNotEmpty() ? info : U ("Clic su un accordo per cambiarlo. GENERA GIRO = nuovo giro e nuovo stile, VARIA = stessa armonia suonata in un altro modo. Cmd+Z annulla."), juce::Rectangle<float> (30, (float) H - 24, 1030, 14), juce::Justification::centredLeft);
    ear.paintOver (g, (float) W, (float) H);
}
void Editor::repaintAll() { std::function<void (juce::Component*)> all = [&all] (juce::Component* c) { c->repaint(); for (auto* q : c->getChildren()) all (q); }; all (this); }

// ---------------------------------------------------------------------------------------------- piano roll
void Editor::storeSig (const Part& P) { selSig.clear(); for (int i : sel) if (i >= 0 && i < (int) P.ev.size()) selSig.push_back ({ P.ev[(size_t) i].beat, P.ev[(size_t) i].note }); }
void Editor::resolveSel (const Part& P)
{
    sel.clear();
    for (auto& sg : selSig) for (int i = 0; i < (int) P.ev.size(); ++i) { const auto& e = P.ev[(size_t) i]; if (std::abs (e.beat - sg.beat) < 1e-6 && e.note == sg.note) { sel.push_back (i); break; } }
}
int Editor::scaleShift (int note, int steps) const
{
    const auto S = proc.settings(); const auto ss = scaleSet (S.key, S.scale);
    int n = note; const int dir = steps > 0 ? 1 : -1;
    for (int k = 0; k < std::abs (steps); ++k) { do { n += dir; } while (n > 0 && n < 127 && ! ss[(size_t) (n % 12)]); }
    return juce::jlimit (21, 108, n);
}
int Editor::stepsBetween (int a, int b) const
{
    const auto S = proc.settings(); const auto ss = scaleSet (S.key, S.scale);
    int k = 0; const int dir = b > a ? 1 : -1; for (int n = a; n != b; n += dir) if (ss[(size_t) (((n + dir) % 12 + 12) % 12)]) k += dir;
    return k;
}
int Editor::snapScale (int n) const { const auto S = proc.settings(); const auto ss = scaleSet (S.key, S.scale); for (int k = 0; k < 12 && ! ss[(size_t) (((n % 12) + 12) % 12)]; ++k) n += (k % 2 == 0 ? k + 1 : -(k + 1)); return n; }
void Editor::commitEdit()
{
    storeSig (edPart);
    std::stable_sort (edPart.ev.begin(), edPart.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
    proc.commitEdit (edPart); if (auto P = proc.part()) resolveSel (*P); repaint();
}
void Editor::deleteSelected()
{
    auto P = proc.part(); if (P == nullptr) return;
    edPart = *P; resolveSel (edPart); if (sel.empty()) return;
    std::vector<bool> del (edPart.ev.size(), false); for (int i : sel) del[(size_t) i] = true;
    std::vector<Ev> keep; for (size_t i = 0; i < edPart.ev.size(); ++i) if (! del[i]) keep.push_back (edPart.ev[i]);
    edPart.ev = keep; sel.clear(); selSig.clear(); commitEdit();
}

// ---------------------------------------------------------------------------------------------- menu
void Editor::commitCells (Cells c)
{
    if (c.empty()) return;
    static const double bl[3] = { 4.0, 2.0, 8.0 }; const double u = bl[juce::jlimit (0, 2, proc.vi ("perBar"))];
    bool plain = c.size() <= 8; for (auto& x : c) plain &= std::abs (x.beats - u) < 1e-6 && x.strum == ST_AUTO;
    if (plain) { std::vector<int> p; for (auto& x : c) p.push_back (x.code); proc.apvts.state.setProperty ("slotOv", "", &proc.undo); proc.apvts.state.setProperty ("slotOff", "", &proc.undo); proc.setProg (p); }
    else proc.setGiro (c);
    proc.curPreset = -1; repaint();
}
void Editor::startChordDrag (juce::Point<float> p, int cell, juce::Rectangle<float> r, float ppb)
{
    cd = {}; cd.orig = cd.prev = proc.giro(); cd.cell = selSlot = cell; cd.ppb = ppb; cd.x0 = p.x; cd.at = r;
    cd.kind = p.x > r.getRight() - juce::jlimit (3.0f, 8.0f, r.getWidth() * 0.25f) ? 2 : 1;
}
void Editor::drawStrum (juce::Graphics& g, juce::Rectangle<float> r, int st, juce::Colour c)
{   // quattro stanghette: insieme, in salita o in discesa
    g.setColour (c); const bool dn = st == ST_GIU || st == ST_GIU_LENTO, flat = st == ST_INSIEME; const float sp = st == ST_SU || st == ST_GIU ? 0.6f : 1.0f;
    for (int k = 0; k < 4; ++k) { const float x = flat ? r.getCentreX() - 1 : r.getX() + (float) k * r.getWidth() * 0.27f * sp; const float y = dn ? r.getY() + (float) k * r.getHeight() * 0.27f : r.getBottom() - 2 - (float) k * r.getHeight() * 0.27f; g.fillRect (x, y, 3.0f, 2.0f); }
}
void Editor::strumMenu()
{
    const auto c = proc.giro(); if (selSlot >= (int) c.size()) return;
    juce::PopupMenu m; m.addSectionHeader (U ("COME SI SUONA QUESTO ACCORDO QUANDO ARRIVA"));
    static const char* d[kStrums] = { "segue la manopola ROLL", "tutte le note nello stesso istante", "dal basso all'alto, 14 ms a nota", "dal basso all'alto, 45 ms a nota (ballata, lo-fi)", "dall'alto al basso, 14 ms a nota", "dall'alto al basso, 45 ms a nota", "una nota ogni sedicesimo" };
    for (int i = 0; i < kStrums; ++i) m.addItem (1 + i, juce::String (strumName (i)) + "   (" + U (d[i]) + ")", true, c[(size_t) selSlot].strum == i);
    m.addSeparator(); m.addItem (50, U ("METTI QUESTO STRUM SU TUTTO IL GIRO"));
    juce::Component::SafePointer<Editor> sp (this); const int k = selSlot;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (strumR.toNearestInt()))), [sp, k] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto c2 = sp->proc.giro(); if (k >= (int) c2.size()) return;
        sp->proc.undo.beginNewTransaction(); if (r == 50) { const int st = c2[(size_t) k].strum; for (auto& x : c2) x.strum = st; } else c2[(size_t) k].strum = r - 1; sp->commitCells (c2);
    });
}
void Editor::slotMenu (int i, juce::Rectangle<float> at)
{
    const auto S = proc.settings(); const auto ce = proc.giro(); if (i < 0 || i >= (int) ce.size()) return;
    Settings gs; gs.key = S.key; gs.scale = S.scale; gs.genre = S.genre; gs.color = effColor (S);
    const int cur = ce[(size_t) i].code, curDeg = codeDeg (cur), curCol = codeCol (cur);
    juce::PopupMenu m; m.addSectionHeader (U ("ACCORDI DELLA SCALA"));
    for (int d = 0; d < 7; ++d) { const auto c = slotChord (gs, withCol (d, curCol)); m.addItem (1 + d, degreeRoman (d, S.scale, S.key) + "   " + c.name, true, curDeg == d); }
    bool any = false; for (int d = 0; d < 7; ++d) any |= canBorrow (S.scale, d);
    if (any)
    {
        m.addSectionHeader (U ("PRESI IN PRESTITO (CON CAUTELA)"));
        for (int d = 0; d < 7; ++d) if (canBorrow (S.scale, d)) { const auto c = slotChord (gs, withCol (10 + d, curCol)); m.addItem (11 + d, degreeRoman (10 + d, S.scale, S.key) + "   " + c.name, true, curDeg == 10 + d); }
    }
    m.addSectionHeader (U ("COLORE DI QUESTO ACCORDO"));
    m.addItem (99, juce::String ("AUTO (colore base)"), true, curCol < 0);
    for (int c = 0; c < kColors; ++c) if (c != 3) { const auto ch = slotChord (gs, withCol (curDeg, c)); m.addItem (100 + c, juce::String (colorName (c)) + "   " + ch.name, true, curCol == c); }
    static const double dv[11] = { 0.25, 0.5, 0.75, 1, 1.5, 2, 3, 3.5, 4, 6, 8 };
    m.addSectionHeader (U ("DURATA E MODO"));
    juce::PopupMenu md; for (int k = 0; k < 11; ++k) md.addItem (200 + k, durName (dv[k]) + (dv[k] >= 4 ? U (" battuta/e") : U ("")), true, std::abs (dv[k] - ce[(size_t) i].beats) < 0.01); m.addSubMenu (U ("Durata: ") + durName (ce[(size_t) i].beats), md);
    juce::PopupMenu ms; for (int k = 0; k < kStrums; ++k) ms.addItem (220 + k, strumName (k), true, ce[(size_t) i].strum == k); m.addSubMenu (juce::String ("Strum: ") + strumName (ce[(size_t) i].strum), ms);
    m.addItem (240, U ("Dividi in due")); m.addItem (241, U ("Unisci al prossimo"), i + 1 < (int) ce.size()); m.addItem (242, U ("Togli"), ce.size() > 1);
    if (proc.giroLen() < proc.clipLen() - 0.1) m.addItem (243, U ("Rendi indipendenti le ripetizioni del giro"));
    juce::Component::SafePointer<Editor> sp (this);
    const auto area = at.isEmpty() ? cellRect (ce, i) : at;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (area.toNearestInt()))), [sp, i] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto c = sp->proc.giro(); if (i >= (int) c.size()) return;
        sp->proc.undo.beginNewTransaction(); auto& x = c[(size_t) i];
        if (r == 240) c = splitCell (c, i); else if (r == 241) c = mergeCell (c, i); else if (r == 242) c = removeCell (c, i); else if (r == 243) c = expandCells (c, sp->proc.clipLen());
        else if (r >= 220) x.strum = r - 220; else if (r >= 200) c = setDuration (c, i, dv[r - 200], sp->proc.clipLen());
        else if (r >= 99) x.code = withCol (x.code, r == 99 ? -1 : r - 100);
        else x.code = withCol (r <= 7 ? r - 1 : 10 + (r - 11), codeCol (x.code));
        sp->selSlot = i; sp->commitCells (c);
    });
}
void Editor::genreMenu()
{
    juce::PopupMenu m; m.addSectionHeader (U ("GENERE (GIRI E STILE DEL PIANO)"));
    for (int g = 0; g < kGenres; ++g) m.addItem (1 + g, genreName (g), true, proc.vi ("genre") == g);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (genreR.toNearestInt()))), [sp] (int r)
    { if (sp == nullptr || r <= 0) return; sp->proc.undo.beginNewTransaction(); sp->proc.setV ("genre", (float) (r - 1)); sp->proc.generaGiro(); sp->repaint(); });
}
void Editor::moodMenu()
{
    juce::PopupMenu m; m.addSectionHeader (U ("MOOD"));
    for (int i = 0; i < kMoods; ++i) m.addItem (1 + i, i == 0 ? juce::String ("AUTO (dal genere: ") + moodName (moodOfGenre (proc.vi ("genre"))) + ")" : juce::String (moodName (i)), true, proc.vi ("mood") == i);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (moodR.toNearestInt()))), [sp] (int r)
    { if (sp == nullptr || r <= 0) return; sp->proc.undo.beginNewTransaction(); sp->proc.setV ("mood", (float) (r - 1)); sp->proc.curPreset = -1; sp->repaint(); });
}
void Editor::styleMenu()
{
    const int md = proc.vi ("mode"); const auto& L = pstyles (md);
    juce::PopupMenu m; m.addSectionHeader (juce::String ("STILI ") + pmodeName (md) + U (" (VOICING + RITMO + MANI)"));
    for (int i = 0; i < (int) L.size(); ++i)
    {
        const auto& s = L[(size_t) i]; juce::String d = juce::String (pvoiceName (s.voicing)) + " / " + ritName (md, s.rit);
        if (md == P_ARPEGGIO) d = juce::String (pfigOf (s.fig).name) + " / " + ritName (md, s.rit);
        if (md == P_DUEMANI || md == P_MELODIA) d = juce::String (pleftName (s.lh)) + " / " + ritName (md, s.rit);
        m.addItem (1 + i, juce::String (s.name) + "   (" + d + ")", true, proc.vi ("style") == i);
    }
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (styleR.toNearestInt()))), [sp] (int r)
    { if (sp == nullptr || r <= 0) return; sp->proc.undo.beginNewTransaction(); sp->proc.applyStyle (r - 1); sp->proc.curPreset = -1; sp->gridEdit = false; sp->repaint(); });
}
void Editor::voiceMenu()
{
    juce::PopupMenu m; m.addSectionHeader (U ("VOICING: COME SI METTONO LE MANI SULL'ACCORDO"));
    for (int i = 0; i < kPVoices; ++i) m.addItem (1 + i, juce::String (pvoiceName (i)) + "   (" + U (pvoiceNote (i)) + ")", true, proc.vi ("voicing") == i);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (voiceR.toNearestInt()))), [sp] (int r)
    { if (sp == nullptr || r <= 0) return; sp->proc.undo.beginNewTransaction(); sp->proc.setV ("voicing", (float) (r - 1)); sp->proc.curPreset = -1; sp->repaint(); });
}
void Editor::figMenu()
{
    juce::PopupMenu m; m.addSectionHeader (U ("FRASI: DUE BATTUTE SCRITTE, CON IL LORO RITMO"));
    for (int i = 0; i < kFrasi; ++i) m.addItem (1 + kPFrase0 + i, juce::String (fraseOf (i).name) + "   (" + U (fraseOf (i).note) + ")", true, proc.vi ("fig") == kPFrase0 + i);
    m.addSectionHeader (U ("FIGURE (IL RITMO LO SCEGLI TU): B BASSO, A ALTERNATO, 1 NOTA ALTA, 2 3 4 SCENDENDO, U OTTAVA SOPRA"));
    for (int i = 0; i < kPFrase0; ++i)
    {
        const juce::String d = i == kPFigGrid ? U ("   (la disegni nella griglia)") : i == kPFigLibera ? U ("   (la scrivi tu: ") + proc.settings().figSeq + ")" : juce::String ("   ") + pfigOf (i).seq;
        m.addItem (1 + i, juce::String (pfigOf (i).name) + d, true, proc.vi ("fig") == i);
    }
    m.addSeparator();
    m.addItem (900, U ("FIGURA A CASO (NUOVA)"));
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (secR.toNearestInt()))), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        if (r == 900) { sp->randomFig(); return; }
        if (r - 1 == kPFigLibera) { sp->askFigure(); return; }
        sp->proc.undo.beginNewTransaction(); sp->proc.setV ("fig", (float) (r - 1)); sp->proc.setV ("rot", 0); sp->gridEdit = r - 1 == kPFigGrid; sp->proc.curPreset = -1; sp->repaint();
    });
}
void Editor::lhMenu()
{
    juce::PopupMenu m; m.addSectionHeader (U ("MANO SINISTRA"));
    for (int i = 0; i < kPLeft; ++i) m.addItem (1 + i, juce::String (pleftName (i)) + "   (" + U (pleftNote (i)) + ")", true, proc.vi ("lh") == i);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (secR.toNearestInt()))), [sp] (int r)
    { if (sp == nullptr || r <= 0) return; sp->proc.undo.beginNewTransaction(); sp->proc.setV ("lh", (float) (r - 1)); sp->proc.curPreset = -1; sp->repaint(); });
}
void Editor::ritMenu()
{
    const int md = proc.vi ("mode");
    juce::PopupMenu m; m.addSectionHeader (md == P_COMPO ? U ("HOOK: IL MOTIVO DI DUE BATTUTE CHE RITORNA") : md == P_MELODIA ? U ("MELODIA: PRIMA GLI STILI CHE IMPROVVISANO, POI GLI HOOK SCRITTI") : md == P_ARPEGGIO ? U ("RITMO DELL'ARPEGGIO") : U ("RITMO DEGLI ACCORDI (DENSITA' TOGLIE O AGGIUNGE COLPI)"));
    for (int i = 0; i < ritCount (md); ++i) m.addItem (1 + i, ritName (md, i), true, proc.vi ("rit") == i);
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (scaler.map (ritR.toNearestInt()))), [sp] (int r)
    { if (sp == nullptr || r <= 0) return; sp->proc.undo.beginNewTransaction(); sp->proc.setV ("rit", (float) (r - 1)); sp->proc.curPreset = -1; sp->repaint(); });
}
void Editor::randomFig()
{
    auto& R = juce::Random::getSystemRandom(); proc.undo.beginNewTransaction();
    if (R.nextBool()) { int f = proc.vi ("fig"), n = f; while (n == f || pfigSpecial (n)) n = R.nextInt (kPFigs); proc.setV ("fig", (float) n); }
    else proc.setFigSeq (randomPianoFigure (R));
    proc.setV ("rot", 0); proc.curPreset = -1; gridEdit = false; repaint();
}
void Editor::askFigure()
{
    auto* w = new juce::AlertWindow (U ("Scrivi la figura"), U ("Le note del voicing nell'ordine, separate da spazi.\nB basso, A basso alternato, 1 la nota piu' alta, 2 3 4 scendendo, U la nota alta un'ottava sopra.\nDue cifre attaccate = suonate insieme. Esempi: B 3 2 1    B 1 2 1    B 23 1 23"), juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("fig", proc.settings().figSeq);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Editor> sp (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r)
    {
        if (sp == nullptr || r != 1) return;
        juce::StringArray t = juce::StringArray::fromTokens (w->getTextEditorContents ("fig").toUpperCase(), " ,", "");
        for (auto& x : t) x = x.retainCharacters ("BAU123456");
        t.removeEmptyStrings(); if (t.isEmpty()) return;
        sp->proc.undo.beginNewTransaction(); sp->proc.setFigSeq (t.joinIntoString (" ")); sp->proc.setV ("rot", 0); sp->proc.curPreset = -1; sp->gridEdit = false; sp->repaint();
    }), true);
}

// ---------------------------------------------------------------------------------------------- mouse
void Editor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s;
    auto tog = [this] (const char* id) { proc.setV (id, proc.v (id) > 0.5f ? 0.0f : 1.0f); repaint(); };
    const int md = proc.vi ("mode");
    for (int i = 0; i < 12; ++i) if (keyR[i].contains (p)) { proc.setV ("key", (float) i); proc.curPreset = -1; repaint(); return; }
    if (sezB.down (p)) return;
    for (int i = 0; i < kScales; ++i) if (scaleR[i].contains (p)) { proc.setV ("scale", (float) i); proc.curPreset = -1; repaint(); return; }
    if (halfR.contains (p)) { proc.undo.beginNewTransaction(); proc.setV ("half", proc.v ("half") > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (genreR.contains (p)) { genreMenu(); return; }
    if (moodR.contains (p)) { moodMenu(); return; }
    for (int i = 0; i < 4; ++i) if (barsR[i].contains (p)) { proc.setV ("bars", (float) (i + 1)); repaint(); return; }
    if (rndR.contains (p)) { proc.aCaso(); repaint(); return; }
    for (int i = 0; i < 3; ++i) if (perBarR[i].contains (p)) { std::vector<int> pr; for (auto& c : proc.giro()) if (pr.size() < 8) pr.push_back (c.code); proc.setV ("perBar", (float) i); proc.apvts.state.setProperty ("slotOv", "", &proc.undo); proc.apvts.state.setProperty ("slotOff", "", &proc.undo); proc.setProg (pr); proc.curPreset = -1; repaint(); return; }
    if (lockR.contains (p)) { proc.setProgLocked (! proc.lockOn()); repaint(); return; }
    if (addR.contains (p) || remR.contains (p))
    {
        auto c = proc.giro(); static const double bl[3] = { 4.0, 2.0, 8.0 };
        if (addR.contains (p) && c.size() < 32) { c.push_back ({ c.size() % 2 == 0 ? 0 : c.back().code, bl[juce::jlimit (0, 2, proc.vi ("perBar"))], ST_AUTO }); selSlot = (int) c.size() - 1; }
        else if (remR.contains (p) && c.size() > 1) c.pop_back();
        commitCells (c); return;
    }
    if (const int k = stripCell (p); k >= 0) { const auto c = proc.giro(); startChordDrag (p, k, cellRect (c, k), stripR.getWidth() / (float) cellsLen (c)); repaint(); return; }
    {
        static const double dv[6] = { 0.5, 1, 2, 3, 4, 8 }; const auto c = proc.giro();
        for (int i = 0; i < 6; ++i) if (durR[i].contains (p)) { commitCells (setDuration (c, selSlot, dv[i], proc.clipLen())); return; }
        if (splitR.contains (p)) { commitCells (splitCell (c, selSlot)); return; }
        if (mergeR.contains (p)) { commitCells (mergeCell (c, selSlot)); return; }
        if (delR.contains (p)) { commitCells (removeCell (c, selSlot)); return; }
        if (strumR.contains (p)) { strumMenu(); return; }
    }
    for (int i = 0; i < 3; ++i) if (octR[i].contains (p)) { proc.setV ("octave", (float) (i - 1)); repaint(); return; }
    for (int i = 0; i < kPModes; ++i) if (modeR[i].contains (p)) { proc.undo.beginNewTransaction(); proc.setV ("mode", (float) i); proc.applyStyle (0); proc.curPreset = -1; sel.clear(); selSig.clear(); gridEdit = false; repaint(); return; }
    if (styleR.contains (p)) { styleMenu(); return; }
    if (voiceR.contains (p)) { voiceMenu(); return; }
    if (secR.contains (p)) { if (md == P_ARPEGGIO) figMenu(); else if (md != P_ACCORDI) lhMenu(); return; }
    if (secDiceR.contains (p))
    {
        if (md == P_ARPEGGIO) randomFig();
        else if (md != P_ACCORDI) { int f = proc.vi ("lh"), n = f; while (n == f) n = juce::Random::getSystemRandom().nextInt (kPLeft - 1); proc.setV ("lh", (float) n); proc.curPreset = -1; repaint(); }
        return;
    }
    if ((ritR.contains (p) || ritDiceR.contains (p)) && md == P_ARPEGGIO && pfigFrase (proc.vi ("fig"))) return;
    if (ritR.contains (p)) { ritMenu(); return; }
    if (ritDiceR.contains (p)) { const int nr = ritCount (md); int f = proc.vi ("rit"), n = f; while (n == f && nr > 1) n = juce::Random::getSystemRandom().nextInt (nr); proc.setV ("rit", (float) n); proc.curPreset = -1; repaint(); return; }
    if (md == P_ARPEGGIO)
    {
        if (rotR.contains (p) && ! pfigFrase (proc.vi ("fig")))
        {
            const auto S = proc.settings(); const auto seq = S.fig == kPFigLibera ? S.figSeq : juce::String (pfigOf (S.fig).seq);
            const int n = juce::jlimit (1, 8, juce::StringArray::fromTokens (seq, " ", "").size());
            proc.setV ("rot", (float) ((proc.vi ("rot") + 1) % n)); proc.curPreset = -1; repaint(); return;
        }
        if (writeR.contains (p)) { askFigure(); return; }
        if (gridBtnR.contains (p)) { gridEdit = ! gridEdit; if (gridEdit) proc.setV ("fig", (float) kPFigGrid); repaint(); return; }
    }
    for (int i = 0; i < 3; ++i) if (spazioR[i].contains (p)) { proc.undo.beginNewTransaction(); proc.setSpazio (i); proc.curPreset = -1; gridEdit = false; repaint(); return; }
    if (genR.contains (p)) { proc.generaGiro(); gridEdit = false; repaint(); return; }
    if (varR.contains (p)) { proc.varia(); repaint(); return; }
    if (playR.contains (p)) { tog ("play"); return; }
    if (liveR.contains (p)) { tog ("live"); return; }
    if (keysR.contains (p)) { proc.setKeys (proc.v ("keys") < 0.5f); repaint(); return; }
    if (midiR.contains (p)) { tog ("midiOut"); return; }
    if (listenR.contains (p)) { tog ("listen"); return; }
    if (fmtR.contains (p)) { proc.fmtWav = ! proc.fmtWav; repaint(); return; }
    for (int i = 0; i < 4; ++i) if (handR[i].contains (p)) { proc.hand = i - 1; repaint(); return; }
    for (int i = 0; i < kPSounds; ++i) if (soundR[i].contains (p)) { proc.setV ("sound", (float) i); repaint(); return; }
    if (snapR.contains (p)) { snapIdx = (snapIdx + 1) % 4; repaint(); return; }
    if (ear.down (p)) return;
    if (followR.contains (p)) { proc.setFollow (! proc.following()); repaint(); return; }
    if (resetEditR.contains (p)) { if (proc.edited()) { proc.clearEdit(); sel.clear(); selSig.clear(); } repaint(); return; }
    if (undoR.contains (p)) { doUndo (false); return; }
    if (redoR.contains (p)) { doUndo (true); return; }
    if (prevR.contains (p) || nextR.contains (p)) { const int n = (int) presets().size(); proc.loadPreset ((juce::jmax (0, proc.curPreset) + (nextR.contains (p) ? 1 : n - 1)) % n); gridEdit = false; repaintAll(); return; }
    if (themeR.contains (p)) { skin::cycle(); C::sync(); bg = {}; repaintAll(); return; }
    if (presetR.contains (p)) { browser.open(); return; }
    for (auto& cl : chordLabels) if (cl.first.contains (p) && ! gridEdit) { startChordDrag (p, cl.second, cl.first, rollR.getWidth() / (float) proc.clipLen()); repaint(); return; }
    if (gridEdit && md == P_ARPEGGIO && rollR.contains (p))
    {
        auto gr = proc.grid();
        for (int r = 0; r < 5; ++r) for (int k = 0; k < 16; ++k) if (gridCell (r, k).expanded (1.5f).contains (p))
        { gridPaint = (gr[(size_t) r] & (1 << k)) ? 0 : 1; gr[(size_t) r] = (juce::uint16) (gridPaint ? gr[(size_t) r] | (1 << k) : gr[(size_t) r] & ~(1 << k)); proc.setGrid (gr); repaint(); }
        return;
    }
    if (rollR.contains (p))
    {
        auto P = proc.part(); if (P == nullptr) return;
        grabKeyboardFocus();
        edPart = *P; resolveSel (edPart); orig = edPart.ev;
        hitIdx = hitNote (edPart, p);
        if (hitIdx >= 0)
        {
            const bool isSel = std::find (sel.begin(), sel.end(), hitIdx) != sel.end();
            if (e.mods.isShiftDown()) { if (isSel) sel.erase (std::find (sel.begin(), sel.end(), hitIdx)); else sel.push_back (hitIdx); }
            else if (! isSel) sel = { hitIdx };
            const auto nr = noteRect (edPart.ev[(size_t) hitIdx], edPart.len());
            editMode = p.x > nr.getRight() - 6 ? 2 : 1;
        }
        else { if (! e.mods.isShiftDown()) sel.clear(); editMode = 3; marquee = { p, p }; }
        editing = true; storeSig (edPart); repaint();
    }
}
void Editor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s, d0 = e.getMouseDownPosition().toFloat() / scaler.s;
    if (cd.kind > 0)
    {
        if (! cd.moved && std::abs (p.x - cd.x0) < 3.0f) return;
        const double q = e.mods.isAltDown() ? 0.125 : 0.25; cd.d = std::round ((p.x - cd.x0) / cd.ppb / q) * q; cd.moved = true;
        const int n = (int) cd.orig.size(); const int at = cd.kind == 2 ? cd.cell + 1 : cd.cell;
        cd.prev = cd.kind == 2 && cd.cell == n - 1 && cd.d > 0 ? setDuration (cd.orig, cd.cell, cd.orig.back().beats + std::floor (cd.d / 4.0 + 0.5) * 4.0, proc.clipLen()) : moveStart (cd.orig, at, cd.d);
        if (cd.kind == 1 && cd.cell == 0 && cd.d > 0) info = U ("Il primo accordo parte dall'inizio: trascinalo a sinistra per farlo arrivare prima alla ripetizione.");
        else if (cd.kind == 1) info = cd.d == 0 ? U ("Al suo posto") : U (cd.d < 0 ? "Arriva prima di " : "Arriva dopo di ") + durName (std::abs (cd.d));
        else info = U ("Durata: ") + durName (cd.prev[(size_t) juce::jmin (cd.cell, (int) cd.prev.size() - 1)].beats);
        repaint(); return;
    }
    if (gridPaint >= 0)
    {
        auto gr = proc.grid(); bool ch = false;
        for (int r = 0; r < 5; ++r) for (int k = 0; k < 16; ++k) if (gridCell (r, k).contains (p))
        { const bool on = gr[(size_t) r] & (1 << k); if (on != (gridPaint == 1)) { gr[(size_t) r] = (juce::uint16) (gridPaint ? gr[(size_t) r] | (1 << k) : gr[(size_t) r] & ~(1 << k)); ch = true; } }
        if (ch) { proc.setGrid (gr); repaint(); }
        return;
    }
    if (editing)
    {
        const double L = edPart.len();
        if (editMode == 3)
        {
            marquee = juce::Rectangle<float> (d0, p);
            sel.clear(); for (int i = 0; i < (int) edPart.ev.size(); ++i) if (noteRect (edPart.ev[(size_t) i], L).intersects (marquee)) sel.push_back (i);
            storeSig (edPart); repaint(); return;
        }
        if (hitIdx < 0 || sel.empty()) return;
        const auto& a = orig[(size_t) hitIdx];
        if (editMode == 1)
        {   // sposta: tempo sulla griglia, altezza per gradi della scala
            const double nb = snapB (a.beat + xb (p.x, L) - xb (d0.x, L)), db = juce::jlimit (-a.beat, L - 0.05 - a.beat, nb - a.beat);
            const int target = snapScale (yn (p.y)); const int steps = stepsBetween (a.note, target);
            const auto S = proc.settings(); const auto ss = scaleSet (S.key, S.scale);
            for (int i : sel)
            {
                auto& ev = edPart.ev[(size_t) i]; const auto& o = orig[(size_t) i];
                ev.beat = juce::jlimit (0.0, L - 0.02, o.beat + db);
                ev.note = ss[(size_t) (o.note % 12)] ? scaleShift (o.note, steps) : juce::jlimit (21, 108, o.note + (target - a.note));
            }
        }
        else
        {
            const double end = snapB (a.beat + a.len + xb (p.x, L) - xb (d0.x, L)), dl = end - (a.beat + a.len);
            for (int i : sel) { auto& ev = edPart.ev[(size_t) i]; const auto& o = orig[(size_t) i]; ev.len = juce::jlimit (0.03, L - o.beat, o.len + dl); }
        }
        storeSig (edPart); repaint(); return;
    }
    const bool tutta = sezB.isDrag (d0); if (dragging || e.getDistanceFromDragStart() < 6 || ! (tutta || dragR.contains (d0) || fmtR.contains (d0))) return;
    auto f = tutta ? proc.exportCanzone (proc.fmtWav, proc.hand) : proc.fmtWav ? proc.exportWav (proc.hand) : proc.exportMidi (proc.hand); if (! f.existsAsFile()) return;
    dragging = true; repaint();
    juce::Component::SafePointer<Editor> sp (this);
    performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) { sp->dragging = false; sp->repaint(); } });
}
void Editor::mouseUp (const juce::MouseEvent& e)
{
    gridPaint = -1;
    if (cd.kind > 0)
    {
        const auto c = cd; cd = {};
        if (! c.moved) slotMenu (c.cell, c.at); else if (std::abs (c.d) > 1e-9) commitCells (c.prev);
        repaint(); return;
    }
    if (! editing) return;
    editing = false;
    if ((editMode == 1 || editMode == 2) && e.getDistanceFromDragStart() > 2) commitEdit();
    editMode = 0; repaint();
}
void Editor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; if (! rollR.contains (p) || gridEdit) return;
    auto P = proc.part(); if (P == nullptr) return;
    editing = false; editMode = 0;
    edPart = *P; const int h = hitNote (edPart, p);
    if (h >= 0) { sel = { h }; storeSig (edPart); deleteSelected(); return; }
    Ev ev; ev.beat = juce::jlimit (0.0, edPart.len() - 0.1, grid() > 0 ? std::floor (xb (p.x, edPart.len()) / grid()) * grid() : xb (p.x, edPart.len()));
    ev.len = grid() > 0 ? grid() * 2 : 0.5; ev.note = juce::jlimit (21, 108, snapScale (yn (p.y))); ev.vel = 0.72f;
    ev.layer = ev.note < 57 ? 0 : proc.vi ("mode") == P_MELODIA ? 2 : 1;
    int sl = 0; for (int i = 0; i < (int) edPart.chordAt.size(); ++i) if (ev.beat + 1e-6 >= edPart.chordAt[(size_t) i]) sl = i; ev.slot = sl;
    edPart.ev.push_back (ev); sel = { (int) edPart.ev.size() - 1 }; commitEdit();
}
void Editor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto p = e.position / scaler.s; if (! rollR.contains (p) || gridEdit) return;
    auto P = proc.part(); if (P == nullptr) return;
    edPart = *P; resolveSel (edPart); if (sel.empty()) return;
    for (int i : sel) edPart.ev[(size_t) i].vel = juce::jlimit (0.06f, 1.0f, edPart.ev[(size_t) i].vel + (w.deltaY > 0 ? 0.04f : -0.04f));
    commitEdit();
}
void Editor::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.position / scaler.s; int h = -1, hs = -1;
    auto chk = [&] (const juce::Rectangle<float>& r, int id) { if (r.contains (p)) h = id; };
    const int md = proc.vi ("mode");
    for (int i = 0; i < 12; ++i) chk (keyR[i], 100 + i);
    for (int i = 0; i < kScales; ++i) chk (scaleR[i], 120 + i);
    chk (genreR, 130); chk (halfR, 175); chk (moodR, 132); for (int i = 0; i < 4; ++i) chk (barsR[i], 140 + i); chk (rndR, 237); for (int i = 0; i < 3; ++i) chk (perBarR[i], 150 + i); chk (remR, 160); chk (addR, 161); chk (lockR, 162);
    for (int i = 0; i < 3; ++i) chk (octR[i], 170 + i);
    for (int i = 0; i < kPModes; ++i) chk (modeR[i], 200 + i);
    chk (styleR, 280); chk (voiceR, 288); if (md != P_ACCORDI) { chk (secR, 281); chk (secDiceR, 282); } chk (ritR, 283); chk (ritDiceR, 284);
    if (md == P_ARPEGGIO) { chk (gridBtnR, 285); chk (rotR, 286); chk (writeR, 287); }
    chk (dragR, 230); chk (fmtR, 238); for (int i = 0; i < 4; ++i) chk (handR[i], 240 + i);
    for (int i = 0; i < 3; ++i) chk (spazioR[i], 320 + i); chk (genR, 231); chk (varR, 232); chk (playR, 233); chk (liveR, 234); chk (keysR, 239); chk (midiR, 235); chk (snapR, 270); chk (resetEditR, 271); chk (followR, 295); chk (listenR, 310); chk (themeR, 900);
    for (int i = 0; i < kPSounds; ++i) chk (soundR[i], 320 + i);
    bool ech = false; const auto etip = ear.move (p, ech); if (ech) repaint();
    hs = stripCell (p); for (int i = 0; i < 6; ++i) chk (durR[i], 180 + i); chk (splitR, 186); chk (mergeR, 187); chk (delR, 188); chk (strumR, 189);
    if (h != hoverId || hs != hoverSlot) { hoverId = h; hoverSlot = hs; repaint(); }
    static const std::map<int, const char*> tips = {
        { 130, "Il genere sceglie i giri tipici e lo stile del piano. Cambiarlo genera un giro nuovo." },
        { 132, "Mood: il carattere del giro e della parte (malinconico, aperto, ipnotico...)." },
        { 150, "Un accordo per battuta (rimette tutte le durate uguali)." }, { 151, "Due accordi per battuta." }, { 152, "Un accordo ogni due battute." },
        { 160, "Toglie l'ultimo accordo del giro." }, { 161, "Aggiunge un accordo in fondo al giro." },
        { 186, "Divide l'accordo scelto in due: poi cambi il secondo." }, { 187, "Unisce l'accordo scelto a quello dopo." }, { 188, "Toglie l'accordo scelto: quello prima prende il suo tempo." }, { 189, "STRUM: come si apre l'accordo scelto (insieme, su, giu', lento, una nota alla volta)." },
        { 162, "GIRO BLOCCATO: GENERA GIRO e A CASO cambiano solo il modo di suonare, gli accordi restano questi." },
        { 175, "HALF TIME: la parte suona a meta' tempo, gli accordi cambiano come prima." },
        { 170, "Tutto un'ottava sotto." }, { 171, "Registro normale." }, { 172, "Tutto un'ottava sopra." },
        { 200, "ACCORDI: la destra sul ritmo, la sinistra sulla fondamentale (comping)." }, { 201, "ARPEGGIO: figura e ritmo sulle note del voicing, con il pedale." },
        { 202, "DUE MANI: la sinistra con il suo pattern (ottave, ballata, stride, alberti, walking) e la destra sul ritmo." }, { 203, "MELODIA: una melodia cantabile in destra con la sinistra sotto." }, { 204, "COMPOSIZIONE: hook che ritorna, voci interne che rispondono nei vuoti, sinistra che cresce nella seconda frase. Meglio su 8 battute." }, { 243, "Esporta solo la melodia." },
        { 280, "Stili pronti per il modo: voicing, ritmo, mani, roll, pedale, abbellimenti." }, { 288, "VOICING: dove vanno le note delle due mani (stretti, pop, aperti, neo soul, gospel, lo-fi, quarte, cluster)." },
        { 281, "FIGURA dell'arpeggio o pattern della mano sinistra." }, { 282, "Un'altra figura (o un'altra sinistra)." },
        { 283, "RITMO, indipendente da voicing e figura." }, { 284, "Un altro ritmo." },
        { 285, "Disegna la figura: basso, terza, seconda, nota alta e ottava su per 16 sedicesimi." },
        { 286, "PARTENZA: la stessa figura cominciata da un'altra nota." }, { 287, "Scrivi la tua figura, per esempio B 1 2 1." },
        { 230, "Trascina nella traccia: il clip e' gia' in tempo." }, { 238, "MIDI: il clip per il tuo piano. WAV: il pianoforte interno registrato (24 bit)." },
        { 240, "Esporta tutte e due le mani." }, { 241, "Esporta solo la mano sinistra." }, { 242, "Esporta solo la mano destra (accordi o melodia)." },
        { 320, "Parte piena, nello stile del genere. Il giro resta." }, { 321, "Stesso giro, poche note e tanto vuoto. Ogni clic ne propone un'altra." }, { 322, "Stesso giro, piccoli ricami nei buchi: gruppetti, risposte, code. Ogni clic ne propone un'altra." }, { 231, "Nuovo giro, nuovo stile adatto al genere, nuova suonata." }, { 237, "Tutto nuovo e a caso (genere, mood, stile, giro) tenendo tonalita', scala, lunghezza e suono." }, { 232, "Stesso giro e stesso stile, suonati in un altro modo." },
        { 239, "Un tasto, un accordo: dal Do in su i tasti bianchi suonano gli accordi del giro a due mani, i neri rifanno l'ultimo arpeggiato. Accendendolo il GIRO IN PLAY si ferma." }, { 233, "Ascolta anche a trasporto fermo." }, { 234, "Acceso: la parte suona con il play. Spento: suona solo il MIDI che arriva." },
        { 235, "Manda le note fuori dal plugin, per suonare il tuo piano o un altro strumento." },
        { 270, "Griglia del piano roll." },
        { 295, "Acceso: tonalita', scala, genere, battute e accordi arrivano da Guitar e restano aggiornati. La parte la scrive Piano, con il suo stile." }, { 271, "Le modifiche a mano restano finche' non cambi il giro o le manopole. Qui le togli." },
        { 310, "Spento: nessun suono, esce solo il MIDI." },
        { 320, "GRAN CODA: pianoforte da concerto, corde vere (battimenti, doppio decadimento, smorzatori)." }, { 321, "VERTICALE: piano di casa, piu' scuro, corde un po' scordate, colpo piu' presente." },
        { 322, "FELT: martelletti col feltro, intimo e morbido, si sente la meccanica." }, { 323, "RHODES: piano elettrico, si sporca se suoni forte; CORPO = tremolo stereo." },
        { 324, "WURLI: wurlitzer, armoniche dispari e tremolo." }, { 325, "LO-FI: gran coda su nastro che ondeggia, filtrato, con fruscio." },
        { 326, "CARILLON: lamelle di carillon, cristallino." }, { 327, "PLUGG KEYS: campana morbida, tipica di plugg e trap." } };
    juce::String ni; auto it = tips.find (h); if (it != tips.end()) ni = U (it->second);
    if (h >= 180 && h < 186) ni = U ("Durata dell'accordo scelto: se si accorcia, quello dopo arriva prima; se si allunga, copre quelli dopo.");
    if (hs >= 0) ni = U ("Clic: accordo, colore, durata, strum. Trascina: arriva prima o dopo (Alt = 1/32). Bordo destro: durata.");
    bool edge = false; if (hs >= 0) { const auto c = proc.giro(); const auto r = cellRect (c, hs); edge = p.x > r.getRight() - juce::jlimit (3.0f, 8.0f, r.getWidth() * 0.25f); }
    for (auto& cl : chordLabels) if (cl.first.contains (p)) { ni = U ("Clic: cambia l'accordo. Trascina: anticipa o ritarda. Bordo destro: durata. Vale per ogni ripetizione del giro (nel menu puoi renderle indipendenti)."); edge |= p.x > cl.first.getRight() - juce::jlimit (3.0f, 8.0f, cl.first.getWidth() * 0.25f); }
    if (const auto sz = sezB.move (p); sz.isNotEmpty()) ni = sz;
    if (rollR.contains (p) && ! gridEdit) ni = U ("Clic seleziona (Maiusc aggiunge), trascina sposta, bordo destro allunga, doppio clic aggiunge o toglie, rotella = forza, frecce = grado / griglia, Canc cancella.");
    if (etip.isNotEmpty()) ni = etip;
    if (ni != info) { info = ni; repaint(); }
    setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : ear.hid >= 0 || h >= 0 || hs >= 0 || presetR.contains (p) || prevR.contains (p) || nextR.contains (p) || undoR.contains (p) || redoR.contains (p) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

// ---------------------------------------------------------------------------------------------- preset, tasti
void Editor::setupBrowser()
{
    addChildComponent (browser);
    browser.accent = C::amber; browser.title = "Preset";
    auto userFiles = [] { auto f = presetFolder().findChildFiles (juce::File::findFiles, false, "*.jpno"); f.sort(); return f; };
    browser.hint = U ("MOOD e GENERE: gli stessi pezzi in Guitar, Bass e Piano, fatti per stare insieme");
    browser.entries = [userFiles]
    {
        std::vector<jbrowse::Entry> v;
        for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < (int) presets().size(); ++i)   // prima i mood, poi generi e stili
        {
            if ((i >= (int) presets().size() - kSongs()) != (pass == 0)) continue;
            const juce::String nm (presets()[(size_t) i].name); jbrowse::Entry e; e.id = i;
            e.group = nm.upToFirstOccurrenceOf (" | ", false, false); e.name = nm.fromFirstOccurrenceOf (" | ", false, false); e.note = U (presets()[(size_t) i].note); e.tab = pieceTab (presets(), i, "SOLO PIANO"); v.push_back (e);
        }
        const auto fs = userFiles();
        for (int i = 0; i < fs.size(); ++i) { jbrowse::Entry e; e.id = 100000 + i; e.user = true; e.group = "I MIEI"; e.name = fs[i].getFileNameWithoutExtension(); e.note = "Preset tuo, in Musica / Jackpot / Piano Preset."; v.push_back (e); }
        return v;
    };
    browser.current = [this, userFiles]
    {
        if (proc.curPreset >= 0) return proc.curPreset;
        const auto fs = userFiles(); for (int i = 0; i < fs.size(); ++i) if (fs[i].getFileNameWithoutExtension() == proc.presetName) return 100000 + i;
        return -1;
    };
    browser.load = [this] (const jbrowse::Entry& e) { if (e.user) proc.loadPresetFile (presetFolder().getChildFile (e.name + ".jpno")); else proc.loadPreset (e.id); gridEdit = false; repaintAll(); };
    browser.save = [this] { askPresetName(); };
    browser.canOverwrite = [this] { return proc.curPreset < 0 && presetFolder().getChildFile (proc.presetName + ".jpno").existsAsFile(); };
    browser.overwrite = [this] { proc.savePresetFile (presetFolder().getChildFile (proc.presetName + ".jpno")); repaint(); };
    browser.folder = [] { presetFolder().startAsProcess(); };
    browser.remove = [] (const jbrowse::Entry& e) { presetFolder().getChildFile (e.name + ".jpno").moveToTrash(); };
    browser.onClose = [this] { repaint(); };
}
void Editor::askPresetName()
{
    auto* w = new juce::AlertWindow ("Salva preset", "Nome del preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.presetName);
    w->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Editor> sp (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r)
    {
        if (sp == nullptr || r != 1) return;
        const auto nm = juce::File::createLegalFileName (w->getTextEditorContents ("name").trim());
        if (nm.isNotEmpty()) { sp->proc.savePresetFile (presetFolder().getChildFile (nm + ".jpno")); sp->browser.refresh(); sp->repaint(); }
    }), true);
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z')) { doUndo (k.getModifiers().isShiftDown()); return true; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Y' || k.getKeyCode() == 'y')) { doUndo (true); return true; }
    if (k.getKeyCode() == juce::KeyPress::deleteKey || k.getKeyCode() == juce::KeyPress::backspaceKey) { if (! selSig.empty()) { deleteSelected(); return true; } return false; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'A' || k.getKeyCode() == 'a')) { if (auto P = proc.part()) { sel.clear(); for (int i = 0; i < (int) P->ev.size(); ++i) sel.push_back (i); storeSig (*P); repaint(); } return true; }
    const int kc = k.getKeyCode();
    if (! selSig.empty() && (kc == juce::KeyPress::upKey || kc == juce::KeyPress::downKey || kc == juce::KeyPress::leftKey || kc == juce::KeyPress::rightKey))
    {
        auto P = proc.part(); if (P == nullptr) return false;
        edPart = *P; resolveSel (edPart);
        const double g = grid() > 0 ? grid() : 0.25;
        for (int i : sel)
        {
            auto& ev = edPart.ev[(size_t) i];
            if (kc == juce::KeyPress::upKey || kc == juce::KeyPress::downKey) ev.note = scaleShift (ev.note, kc == juce::KeyPress::upKey ? 1 : -1);
            else ev.beat = juce::jlimit (0.0, edPart.len() - 0.02, ev.beat + (kc == juce::KeyPress::rightKey ? g : -g));
        }
        commitEdit(); return true;
    }
    return false;
}
void Editor::doUndo (bool redo) { proc.undo.beginNewTransaction(); if (redo ? proc.undo.redo() : proc.undo.undo()) repaintAll(); repaint(); }
void Editor::timerCallback()
{
    if (browser.isVisible()) return;
    if (bgTheme != skin::cur() && bgTheme >= 0) { skin::apply(); C::sync(); bg = {}; repaintAll(); }
    for (auto* k : knobs) if (k->isMouseOverOrDragging()) { if (info != k->getHelpText()) info = k->getHelpText(); }
    repaint();
}
}
