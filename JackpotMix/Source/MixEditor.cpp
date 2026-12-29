#include "MixEditor.h"

namespace jmx
{
using namespace hw;
// colori della cornice (i frontali dei moduli restano quelli dell'hardware): cambiano col tema della serie
static juce::Colour kBg (0xff121211), kTxt (0xffe9e4d8), kDim (0xff8f897c), kLine (0xff34322e), kAmber (0xffffb347), kBlue (0xff4dabf7), kRed (0xffff5a4e), kGreen (0xff7dde5a);
static juce::Colour kBg2 (0xff1f1e1c), kHead0 (0xff2b2a27), kHead1 (0xff1a1918), kHeadInk (0xffe9e4d8), kLcd (0xff0b0b0a), kFrame0 (0xff2c2b29), kFrame1 (0xff181716), kPill0 (0xff2e2d2a), kPill1 (0xff1f1e1c), kPillLine (0xff4a4843), kRack0 (0xff1b1a19), kRack1 (0xff0e0e0d);
static juce::Colour kMeterA (0xff4f8fd6), kMeterB (0xffffc23d);
static bool kFlat = false;   // CBRPNK e HUD: forme piatte, niente metallo
// temi chiari esclusi: misure e spettro vivono su schermi scuri
static bool mixThemeOk (int t) { return t == 1 || t == 3 || t == 4 || t == 9 || t == 10; }
static void syncChrome()
{
    using namespace neo;
    const int t = K::theme;
    if (t == 1 || ! mixThemeOk (t))
    {   // SCURO: il metallo caldo originale
        kBg = juce::Colour (0xff121211); kTxt = juce::Colour (0xffe9e4d8); kDim = juce::Colour (0xff8f897c); kLine = juce::Colour (0xff34322e); kAmber = juce::Colour (0xffffb347);
        kBlue = juce::Colour (0xff4dabf7); kRed = juce::Colour (0xffff5a4e); kGreen = juce::Colour (0xff7dde5a);
        kBg2 = juce::Colour (0xff1f1e1c); kHead0 = juce::Colour (0xff2b2a27); kHead1 = juce::Colour (0xff1a1918); kHeadInk = kTxt; kLcd = juce::Colour (0xff0b0b0a);
        kFrame0 = juce::Colour (0xff2c2b29); kFrame1 = juce::Colour (0xff181716); kPill0 = juce::Colour (0xff2e2d2a); kPill1 = juce::Colour (0xff1f1e1c); kPillLine = juce::Colour (0xff4a4843);
        kRack0 = juce::Colour (0xff1b1a19); kRack1 = juce::Colour (0xff0e0e0d); kFlat = false; kMeterA = juce::Colour (0xff4f8fd6); kMeterB = juce::Colour (0xffffc23d); return;
    }
    if (t == 9)
    {   // CBRPNK: nero pesante e schede pastello
        const auto c0 = skin::card0();
        kBg = juce::Colour (0xff101010); kBg2 = juce::Colour (0xff161616); kTxt = juce::Colour (0xfff1ede4); kDim = c0.withMultipliedBrightness (0.85f); kLine = c0.withAlpha (0.55f);
        kAmber = c0; kBlue = skin::cards().size() > 1 ? skin::cards()[1] : c0; kRed = skin::CBRED; kGreen = skin::cards().size() > 2 ? skin::cards()[2] : c0;
        kHead0 = c0; kHead1 = c0; kHeadInk = skin::INK; kLcd = juce::Colour (0xff0c0c0c);
        kFrame0 = c0; kFrame1 = c0; kPill0 = juce::Colour (0xff1c1c1c); kPill1 = juce::Colour (0xff1c1c1c); kPillLine = skin::INK;
        kRack0 = juce::Colour (0xff141414); kRack1 = juce::Colour (0xff0a0a0a); kFlat = true; kMeterA = kBlue; kMeterB = c0; return;
    }
    if (t == 10)
    {   // HUD: nero, linee bianche, un colore acceso
        kBg = juce::Colour (0xff060608); kBg2 = juce::Colour (0xff0b0b0e); kTxt = juce::Colour (0xffececec); kDim = juce::Colour (0xff9a9aa0); kLine = juce::Colour (0x66ffffff);
        kAmber = K::accent; kBlue = juce::Colour (0xffdedede); kRed = K::accent; kGreen = juce::Colour (0xffe6e6e6);
        kHead0 = juce::Colour (0xff0b0b0e); kHead1 = juce::Colour (0xff060608); kHeadInk = kTxt; kLcd = juce::Colour (0xff030304);
        kFrame0 = juce::Colour (0xff0a0a0c); kFrame1 = juce::Colour (0xff0a0a0c); kPill0 = juce::Colour (0xff0d0d10); kPill1 = juce::Colour (0xff0d0d10); kPillLine = juce::Colour (0x88ffffff);
        kRack0 = juce::Colour (0xff09090b); kRack1 = juce::Colour (0xff050506); kFlat = true; kMeterA = juce::Colour (0xffbdbdc2); kMeterB = juce::Colour (0xffe6e6e6); return;
    }
    // CYBER, ROSSO: la tavolozza neon della serie
    kBg = K::bg0; kBg2 = K::bg1; kTxt = K::ink; kDim = K::sub; kLine = K::faint.withAlpha (0.7f); kAmber = K::accent; kBlue = K::cyan; kRed = K::red; kGreen = K::mint;
    kHead0 = K::bg1; kHead1 = K::bg0; kHeadInk = K::ink; kLcd = K::disp1.darker (0.6f);
    kFrame0 = K::panel0; kFrame1 = K::panel1; kPill0 = K::panel0; kPill1 = K::panel1; kPillLine = K::faint;
    kRack0 = K::bg1; kRack1 = K::bg0; kFlat = false; kMeterA = K::cyan; kMeterB = K::amber;
}
static juce::Colour bandCol (int b) { static const juce::uint32 c[kBands] = { 0xffff6b6b, 0xffffa94d, 0xffffd43b, 0xffa9e34b, 0xff51cf66, 0xff38d9a9, 0xff3bc9db, 0xff4dabf7, 0xff748ffc, 0xffb197fc, 0xfff783ac, 0xffe599f7 }; return juce::Colour (c[b % kBands]); }
static juce::String hzT (float f) { return f >= 1000 ? juce::String (f / 1000.0f, f >= 10000 ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; }
static void glassBox (juce::Graphics& g, juce::Rectangle<float> r, float rad = 6)
{   // cornice di uno strumento da misura: metallo scuro, vetro nero
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 2), rad);
    if (kFlat)
    {   // CBRPNK / HUD: scheda piatta con bordo pieno
        g.setColour (kLcd); g.fillRect (r); g.setColour (kFrame0); g.drawRect (r, neo::K::theme == 9 ? 3.0f : 1.0f);
        if (neo::K::theme == 9) { g.fillRect (r.getX(), r.getY(), 26.0f, 5.0f); g.fillRect (r.getRight() - 26, r.getBottom() - 5, 26.0f, 5.0f); }
        return;
    }
    juce::ColourGradient fr (kFrame0, r.getX(), r.getY(), kFrame1, r.getX(), r.getBottom(), false); g.setGradientFill (fr); g.fillRoundedRectangle (r, rad);
    auto in = r.reduced (5);
    g.setColour (kLcd.darker (0.4f)); g.fillRoundedRectangle (in, rad - 2);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static void pill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, juce::Colour c, float fs = 10.0f)
{
    if (kFlat)
    {
        g.setColour (on ? c : kPill0); g.fillRect (r); g.setColour (on ? c : kLine); g.drawRect (r, 1.2f);
        g.setFont (alook::serif (fs)); g.setColour (on ? (neo::K::theme == 9 ? skin::INK : juce::Colours::black) : kTxt.withAlpha (0.9f)); g.drawText (t, r, juce::Justification::centred); return;
    }
    juce::ColourGradient bg (on ? c.withAlpha (0.35f) : kPill0, r.getX(), r.getY(), on ? c.withAlpha (0.18f) : kPill1, r.getX(), r.getBottom(), false);
    g.setGradientFill (bg); g.fillRoundedRectangle (r, 4);
    g.setColour (on ? c : kPillLine); g.drawRoundedRectangle (r.reduced (0.5f), 4, on ? 1.4f : 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 3, r.getRight() - 3);
    g.setFont (alook::serif (fs)); g.setColour (on ? c.brighter (0.3f) : kTxt.withAlpha (0.85f)); g.drawText (t, r, juce::Justification::centred);
}

// ======================================================================= aspetto di ogni hardware
Design designOf (int type)
{
    Design D; const auto& m = mod (type); const juce::String n = m.name;
    D.plate = juce::Colour (m.look.plate); D.accent = juce::Colour (m.look.accent); D.meter = m.look.meter;
    auto byLabel = [] (std::function<int (const juce::String&, const PSpec&, int)> f) { return [f] (int i, const PSpec& s) { return f (juce::String (s.label), s, i); }; };
    switch (m.cat)
    {
        case C_PRE:
            D.face = FACE_PAINT; D.meter = 2;
            if (n == "73 PRE" || n == "81 PRE" || n == "1272 PRE")
                D.pick = byLabel ([] (const juce::String& l, const PSpec&, int) { return l == "GAIN" ? KS_NEVE_RED : l == "LOW CUT" ? KS_NEVE_BLUE : KS_NEVE_GREY; });
            else if (n == "SSL E PRE") { D.plate = juce::Colour (0xff3a3d40); D.pick = byLabel ([] (const juce::String& l, const PSpec&, int) { return l == "GAIN" ? KS_SSL_RED : l == "LOW CUT" ? KS_SSL_BLUE : KS_SSL_WHITE; }); }
            else if (n == "610 PRE") { D.face = FACE_BLACK; D.pick = byLabel ([] (const juce::String& l, const PSpec&, int) { return l == "GAIN" ? KS_CHICKEN : KS_DAVIES; }); }
            else if (n == "737 PRE") { D.face = FACE_BLACK; D.knob = KS_SILVER; D.ink = juce::Colour (0xffd9b45c); }
            else if (n == "TG2 PRE") { D.knob = KS_CHICKEN; }
            else if (n == "TRIDENT PRE") D.pick = byLabel ([] (const juce::String& l, const PSpec&, int) { return l == "GAIN" ? KS_SSL_RED : KS_SSL_BLUE; });
            else if (n == "API 312 PRE") { D.plate = juce::Colour (0xff2a2d31); D.knob = KS_FET; }
            else D.knob = KS_DAVIES;
            break;
        case C_EQ:
            D.face = FACE_PAINT; D.meter = 0;
            if (n == "EQP-1A" || n == "MEQ-5") { D.plate = juce::Colour (0xff3f5468); D.pick = [] (int, const PSpec& s) { return s.fmt == F_ITEMS ? KS_CHICKEN : KS_BIGBLACK; }; }
            else if (n == "PE 1C") { D.face = FACE_CREAM; D.plate = juce::Colour (0xffcfc6b0); D.pick = [] (int, const PSpec& s) { return s.fmt == F_ITEMS ? KS_CHICKEN : KS_BIGBLACK; }; }
            else if (n == "SSL E") { D.plate = juce::Colour (0xff3a3d40); D.pick = [] (int i, const PSpec&) { static const int c[4] = { KS_SSL_YELLOW, KS_SSL_BLUE, KS_SSL_GREEN, KS_SSL_RED }; return i < 8 ? c[i % 4] : KS_SSL_WHITE; }; }
            else if (n == "MAAG EQ4") { D.face = FACE_BLACK; D.knob = KS_SILVER; }
            else D.pick = [] (int i, const PSpec&) { return i < 4 ? KS_NEVE_GREY : i < 8 ? KS_NEVE_BLUE : KS_NEVE_RED; };
            break;
        case C_DEESS: D.face = FACE_BLACK; D.knob = n == "DS 902" ? KS_DAVIES : KS_SILVER; D.meter = 3; break;
        case C_SAT:
            if (n == "TUBE BOX") { D.face = FACE_PAINT; D.knob = KS_DAVIES; }
            else if (n == "MB SAT") { D.face = FACE_BLACK; D.pick = byLabel ([] (const juce::String& l, const PSpec&, int) { return l.contains ("BASSI") ? KS_SSL_YELLOW : l.contains ("MEDI") ? KS_SSL_GREEN : l.contains ("ALTI") ? KS_SSL_RED : KS_SSL_WHITE; }); }
            else { D.face = FACE_BLACK; D.knob = KS_SILVER; }
            D.meter = 2; break;
        case C_COMP:
            D.meter = 1;
            if (n == "OPTO 2A")      { D.face = FACE_BRUSHED; D.plate = juce::Colour (0xffbab9b3); D.knob = KS_BIGBLACK; }
            else if (n == "OPTO 3A") { D.face = FACE_BRUSHED; D.plate = juce::Colour (0xff9c9c97); D.knob = KS_BIGBLACK; }
            else if (n == "FET 76")  { D.face = FACE_BLACK; D.plate = juce::Colour (0xff1b1b1c); D.knob = KS_FET; }
            else if (n == "BUS VCA") { D.face = FACE_PAINT; D.plate = juce::Colour (0xff3a3d40); D.pick = byLabel ([] (const juce::String& l, const PSpec&, int i) { return i == 0 ? KS_SSL_RED : l.contains ("RATIO") ? KS_SSL_BLUE : KS_SSL_WHITE; }); }
            else if (n == "VARI-MU") { D.face = FACE_BRUSHED; D.plate = juce::Colour (0xffa4b0bb); D.pick = [] (int, const PSpec& s) { return s.fmt == F_ITEMS ? KS_CHICKEN : KS_SILVER; }; }
            else if (n == "RMS 160") { D.face = FACE_BRUSHED; D.plate = juce::Colour (0xffc4c4c0); D.knob = KS_DAVIES; }
            else if (n == "VARI 670"){ D.face = FACE_PAINT; D.plate = juce::Colour (0xff8a8d88); D.pick = [] (int, const PSpec& s) { return s.fmt == F_ITEMS ? KS_CHICKEN : KS_BIGBLACK; }; }
            else if (n == "OTT")     { D.face = FACE_BLACK; D.pick = [] (int i, const PSpec&) { return i == 0 ? KS_SSL_RED : KS_SSL_WHITE; }; D.meter = 3; }
            else { D.face = FACE_BLACK; D.knob = KS_SILVER; }
            break;
        case C_CLIP: D.face = FACE_BLACK; D.knob = KS_SILVER; D.meter = 3; break;
        case C_REV:
            D.meter = 0;
            if (n == "PLATE 140" || n == "SPRING") { D.face = FACE_CREAM; D.plate = juce::Colour (n == "SPRING" ? 0xffcbd2c0 : 0xffe2d8c0); D.knob = KS_IVORY; }
            else if (n == "HALL 480") { D.face = FACE_CREAM; D.plate = juce::Colour (0xffd8d2c2); D.knob = KS_SILVER; }
            else if (n == "ROOM") { D.face = FACE_WOOD; D.plate = juce::Colour (0xff6a4628); D.knob = KS_DAVIES; }
            else if (n == "CHAMBER") { D.face = FACE_PAINT; D.knob = KS_DAVIES; }
            else if (n == "CONVOLUTION") { D.face = FACE_BRUSHED; D.plate = juce::Colour (0xff9fa4a8); D.knob = KS_SILVER; }
            else { D.face = FACE_BLACK; D.knob = KS_SILVER; }
            break;
        case C_DLY:
            D.meter = 0;
            if (n == "TAPE ECHO") { D.face = FACE_BLACK; D.plate = juce::Colour (0xff1f2a20); D.knob = KS_DAVIES; }
            else if (n == "BBD ECHO") { D.face = FACE_PEDAL; D.pedal = true; D.plate = juce::Colour (0xffb9c0c7); D.knob = KS_PEDAL; }
            else if (n == "DUB DELAY") { D.face = FACE_PAINT; D.knob = KS_CHICKEN; }
            else if (n == "SLAPBACK") { D.face = FACE_CREAM; D.plate = juce::Colour (0xffd8c39c); D.knob = KS_IVORY; }
            else if (n == "PING PONG") { D.face = FACE_BLACK; D.knob = KS_SSL_BLUE; }
            else { D.face = FACE_BLACK; D.knob = KS_SILVER; }
            break;
        case C_DIST:
            D.meter = 0;
            if (n == "AMP CRUNCH") { D.face = FACE_BLACK; D.plate = juce::Colour (0xff1c1a18); D.knob = KS_SSL_YELLOW; D.ink = juce::Colour (0xffd9b45c); }
            else if (n == "WAVEFOLDER" || n == "HARD CLIP") { D.face = FACE_BLACK; D.knob = KS_SILVER; }
            else if (n == "LO-FI") { D.face = FACE_BRUSHED; D.plate = juce::Colour (0xffa8adb5); D.knob = KS_DAVIES; }
            else if (n == "RADIO") { D.face = FACE_CREAM; D.plate = juce::Colour (0xffd9c9a3); D.knob = KS_IVORY; }
            else { D.face = FACE_PEDAL; D.pedal = true; D.knob = KS_PEDAL; }
            break;
        case C_MOD:
            D.meter = 0;
            if (n == "CHORUS CE-1" || n == "FLANGER" || n == "PHASER 90" || n == "VIBRATO") { D.face = FACE_PEDAL; D.pedal = true; D.knob = KS_PEDAL; }
            else if (n == "DIMENSION D") { D.face = FACE_BLACK; D.knob = KS_SSL_WHITE; }
            else { D.face = FACE_BLACK; D.knob = KS_SILVER; }
            break;
        case C_TAPE: D.face = FACE_BRUSHED; D.plate = juce::Colour (0xffb9b6ad); D.knob = KS_DAVIES; D.meter = 2; break;
        case C_DYN: D.face = n == "GATE" ? FACE_PAINT : FACE_BLACK; D.knob = n == "GATE" ? KS_DAVIES : KS_SSL_WHITE; D.meter = 3; break;
        default: D.face = FACE_BLACK; D.knob = KS_SILVER; D.meter = 0; break;
    }
    // funzione dell'apparecchio (al posto del marchio) e comandi principali in grande
    switch (m.cat)
    {
        case C_PRE: D.sub = "MICROPHONE PREAMPLIFIER"; D.hero = { "GAIN" }; break;
        case C_EQ: D.sub = n == "SSL E" || n == "MAAG EQ4" ? "CHANNEL EQUALIZER" : "PROGRAM EQUALIZER"; break;
        case C_DEESS: D.sub = "DE-ESSER"; D.hero = { "SOGLIA", "FREQ" }; D.buttons = true; break;
        case C_SAT: D.sub = n == "MB SAT" ? "MULTIBAND SATURATOR" : n == "TUBE BOX" ? "HARMONIC ENHANCER" : "SATURATION UNIT"; D.hero = { "DRIVE", "PENTODE", "TRIODE" }; D.buttons = true; break;
        case C_COMP:
            D.sub = n == "FET 76" ? "LIMITING AMPLIFIER" : n.startsWith ("OPTO") ? "LEVELING AMPLIFIER" : n == "VARI-MU" || n == "VARI 670" ? "VARIABLE-MU LIMITER"
                  : n == "BUS VCA" ? "BUS COMPRESSOR" : n == "RMS 160" ? "RMS COMPRESSOR" : n == "OTT" ? "MULTIBAND DYNAMICS" : "COMPRESSOR / DISTORTION";
            D.hero = n == "FET 76" ? juce::StringArray { "INPUT", "OUTPUT" } : n.startsWith ("OPTO") ? juce::StringArray { "PEAK REDUCTION", "PEAK RED.", "GAIN", "OUTPUT" }
                   : n == "OTT" ? juce::StringArray { "DEPTH" } : juce::StringArray { "THRESH", "THRESHOLD", "INPUT" };
            D.buttons = true; break;
        case C_CLIP: D.sub = n == "LIMITER" ? "MASTERING LIMITER" : "PEAK CLIPPER"; D.hero = { "DRIVE", "GAIN" }; D.buttons = true; break;
        case C_REV: D.sub = n == "SPRING" ? "SPRING REVERB" : n == "CONVOLUTION" ? "IMPULSE REVERB" : n.contains ("PLATE") ? "PLATE REVERB" : "DIGITAL REVERB"; D.hero = { "DECAY" }; break;
        case C_DLY: D.sub = n == "TAPE ECHO" ? "TAPE ECHO" : "ECHO UNIT"; D.hero = { "TIME", "TEMPO", "FEEDBACK" }; break;
        case C_DIST: D.sub = D.pedal ? juce::String() : "DISTORTION UNIT"; D.hero = { "DRIVE", "GAIN", "FUZZ", "DISTORTION" }; break;
        case C_MOD: D.sub = D.pedal ? juce::String() : "MODULATION UNIT"; D.hero = { "RATE", "DEPTH" }; D.buttons = true; break;
        case C_WIDE: D.sub = "STEREO WIDTH"; D.hero = { "WIDTH" }; break;
        case C_TAPE: D.sub = "TAPE MACHINE"; D.hero = { "DRIVE", "INPUT" }; D.buttons = true; break;
        case C_DYN: D.sub = n == "GATE" ? "NOISE GATE" : "TRANSIENT DESIGNER"; D.hero = { "THRESH", "ATTACK" }; D.buttons = true; break;
        default: D.sub = "LINE UTILITY"; D.hero = { "GAIN" }; break;
    }
    if (D.ink == juce::Colour (0xfff0ece2) || D.ink.isTransparent())
        D.ink = D.plate.getPerceivedBrightness() > 0.5f ? juce::Colour (0xff1c1a17) : juce::Colour (0xfff0ece2);
    return D;
}

// ======================================================================= modulo
static int visibleCount (int t) { int c = 0; for (int i = 0; i < kP; ++i) if (! hidden (mod (t).spec[(size_t) i])) ++c; return c; }
static constexpr float kTop = 58, kMeter = 90, kBottomSend = 106, kBottom = 58, kCellH = 78;
static float bottomOf (int t) { const auto& m = mod (t); return m.send || designOf (t).pedal ? kBottomSend : kBottom; }
static bool isButtons (const Design& D, const PSpec& sp) { return sp.fmt == F_ITEMS && D.buttons && sp.items.size() >= 2 && sp.items.size() <= 6; }
static constexpr float kBtnH = 34;
int SlotView::unitsFor (int t, int height)
{
    const auto D = designOf (t); const auto& m = mod (t); const float faceH = (float) height - kRail;
    float ctrlH = faceH - kTop - (D.meter > 0 ? kMeter : 0) - bottomOf (t);
    int heroes = 0, btns = 0, rest = m.send ? 0 : 1;
    for (int i = 0; i < kP; ++i)
    {
        const auto& sp = m.spec[(size_t) i]; if (hidden (sp)) continue;
        if (sp.fmt != F_BOOL && isButtons (D, sp)) ++btns;
        else if (sp.fmt != F_BOOL && D.hero.contains (juce::String (sp.label)) && heroes < 2) ++heroes;
        else ++rest;
    }
    if (heroes > 0) ctrlH -= juce::jmin (140.0f, ctrlH * (btns > 0 ? 0.34f : 0.4f)) + 2;
    ctrlH -= btns * (kBtnH + 4);
    const int rows = juce::jmax (1, (int) (ctrlH / kCellH));
    // largo abbastanza per le file di pulsanti e per i comandi che restano (le colonne vere che ci stanno)
    const int minU = btns > 0 || heroes > 1 ? 2 : 1;
    for (int u = minU; u <= 3; ++u) { const int cols = juce::jmax (1, (int) ((u * kUnit - 12) / 66.0f)); if ((rest + cols - 1) / cols <= rows) return u; }
    return 3;
}
SlotView::SlotView (Editor& e, int s) : ed (e), slot (s)
{
    type = ed.proc.slotType (s); D = designOf (type); const auto& m = mod (type);
    setTooltip (m.name + "  (ispirato a " + m.inspired + ")\n" + m.desc);
    for (int i = 0; i < kP; ++i)
    {
        const auto& sp = m.spec[(size_t) i]; if (hidden (sp)) continue;
        if (! m.send && juce::String (sp.label) == "MIX") continue;   // il MIX del modulo c'e' gia' (sotto): niente doppione
        auto* prm = ed.P (Processor::sid (s, ("p" + juce::String (i + 1)).toRawUTF8()));
        if (sp.fmt == F_BOOL)
        {
            auto sw = std::make_unique<hw::Switch> (prm, sp.label, "ON", "OFF"); sw->inkC = D.ink; sw->setComponentID (juce::String (i));
            addAndMakeVisible (*sw); ctl.push_back (std::move (sw));
        }
        else if (isButtons (D, sp))
        {   // selettore a pochi valori: pulsanti a scatto come sull'apparecchio
            auto b = std::make_unique<hw::Buttons> (prm, sp.label, sp.items); b->inkC = D.ink; b->hot = D.accent.getPerceivedBrightness() > 0.25f ? D.accent : juce::Colour (0xffff8a3d);
            b->setComponentID ("btn" + juce::String (i)); b->setTooltip (juce::String (sp.label)); addAndMakeVisible (*b); ctl.push_back (std::move (b));
        }
        else
        {
            auto k = std::make_unique<hw::Knob> (prm, sp.label, D.styleFor (i, sp));
            if (D.hero.contains (juce::String (sp.label)) && heroN < 2) { k->getProperties().set ("hero", true); k->labelSize = 11.0f; k->valueSize = 10.0f; k->labelH = 17; k->ticks = 12; ++heroN; }
            k->inkC = D.ink; k->hot = D.accent.getPerceivedBrightness() > 0.25f ? D.accent : juce::Colour (0xffff8a3d);
            const int st = type; k->text = [st, i, prm] { return paramText (st, i, prm->getValue()); };
            if (sp.fmt == F_ITEMS) { k->stepsN = sp.items.size(); k->ticks = juce::jmax (1, sp.items.size() - 1); }
            k->bipolar = sp.fmt == F_DB && sp.lo < 0 && sp.hi > 0 && std::abs (sp.lo + sp.hi) < 0.01f;
            k->setComponentID (juce::String (i)); k->setTooltip (juce::String (sp.label));
            addAndMakeVisible (*k); ctl.push_back (std::move (k));
        }
    }
    mixK = std::make_unique<hw::Knob> (ed.P (Processor::sid (s, "mix")), m.send ? "MANDATA" : "MIX", m.send ? D.knob == KS_IVORY ? KS_IVORY : KS_BIGBLACK : D.styleFor (0, m.spec[0]));
    mixK->inkC = D.ink; mixK->hot = kAmber;
    mixK->text = [this] { return juce::String (juce::roundToInt (ed.proc.valueS (Processor::sid (slot, "mix")) * 100)) + "%"; };
    if (m.send) { mixK->labelSize = 11.0f; mixK->valueSize = 10.5f; mixK->labelH = 16; }
    mixK->setTooltip (m.send ? "Quanto effetto aggiungi: il suono originale resta sempre intero (come una mandata)" : "Dry/wet del modulo: 100% = solo effetto");
    addAndMakeVisible (*mixK);
}
void SlotView::resized()
{
    const float w = (float) getWidth(), h = (float) getHeight(), fy = kRail;
    const auto& m = mod (type);
    // binario a due righe: nome (clic = cambia modulo) e menu; sotto PRESET del modulo, SOLO, DELTA, BYPASS
    nameR = { 6, 0, w - 34, 20 }; menuR = { w - 26, 1, 22, 18 };
    presetR = { 6, 21, w - 84, 15 }; soloR = { w - 74, 21, 21, 15 }; deltaR = { w - 50, 21, 21, 15 }; bypR = { w - 26, 21, 21, 15 };
    meterR = {};
    float y = fy + kTop;
    if (D.meter > 0) { const float mw = juce::jmin (w - 28, 168.0f); meterR = { (w - mw) * 0.5f, y + 2, mw, kMeter - 16 }; y += kMeter; }
    const float bottomY = h - bottomOf (type);
    std::vector<juce::Component*> cells, heroes, btns;
    for (auto& c : ctl) { if (c->getProperties()["hero"]) heroes.push_back (c.get()); else if (dynamic_cast<hw::Buttons*> (c.get())) btns.push_back (c.get()); else cells.push_back (c.get()); }
    if (! m.send) cells.push_back (mixK.get());
    // prima fila: i comandi principali grandi
    if (! heroes.empty())
    {
        const float hh = juce::jmin (140.0f, (bottomY - y) * (btns.empty() ? 0.4f : 0.34f)), hw2 = juce::jmin ((w - 12) / (float) heroes.size(), 140.0f);
        const float x0 = (w - hw2 * heroes.size()) * 0.5f;
        for (size_t k = 0; k < heroes.size(); ++k) heroes[k]->setBounds (juce::Rectangle<float> (x0 + k * hw2, y, hw2, hh).reduced (3, 2).toNearestInt());
        y += hh + 2;
    }
    // poi le file di pulsanti
    for (auto* b : btns) { b->setBounds (juce::Rectangle<float> (8, y, w - 16, kBtnH).toNearestInt()); y += kBtnH + 4; }
    const int n = (int) cells.size();
    if (n > 0)
    {
        const float ctrlH = bottomY - y;
        const int rowsMax = juce::jmax (1, (int) (ctrlH / kCellH));
        const int colsMax = juce::jmax (1, (int) (w / 66.0f));
        const int cols = juce::jlimit (1, colsMax, juce::jmax ((n + rowsMax - 1) / rowsMax, juce::jmin (n, 2)));
        const int rows = (n + cols - 1) / cols;
        const float cw = (w - 12) / cols, ch = juce::jmin (heroes.empty() ? 112.0f : 92.0f, ctrlH / rows);   // con i comandi grandi in alto, gli altri restano piu' piccoli
        const float y0 = y + (ctrlH - ch * rows) * 0.5f;
        for (int k = 0; k < n; ++k)
        {
            const int r = k / cols, c = k % cols;
            const int inRow = juce::jmin (cols, n - r * cols);
            const float x0 = 6 + (w - 12 - cw * inRow) * 0.5f;
            auto cell = juce::Rectangle<float> (x0 + c * cw, y0 + r * ch, cw, ch).reduced (2, 3);
            auto* comp = cells[(size_t) k];
            if (dynamic_cast<hw::Switch*> (comp)) comp->setBounds (cell.withSizeKeepingCentre (juce::jmin (cell.getWidth(), 60.0f), juce::jmin (cell.getHeight(), 70.0f)).toNearestInt());
            else comp->setBounds (cell.withSizeKeepingCentre (juce::jmin (cell.getWidth(), 92.0f), cell.getHeight()).toNearestInt());
        }
    }
    // in basso: tasto IN (o footswitch) e, per riverberi e delay, la MANDATA grande
    footR = {}; irR = {}; inR = {};
    if (m.send)
    {
        mixK->setBounds (juce::Rectangle<float> (w * 0.5f - 48, bottomY - 4, 96, kBottomSend - 14).toNearestInt());
        if (D.pedal) footR = { w - 50, bottomY + 30, 38, 38 }; else inR = { w - 50, bottomY + 44, 40, 22 };
        if (m.kind == K_CONV) irR = { 10, bottomY + 42, 44, 26 };
    }
    else if (D.pedal) footR = { w * 0.5f - 24, bottomY + 24, 48, 48 };
    else inR = { w * 0.5f - 22, h - 48, 44, 22 };
}
void SlotView::paintStatic (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const auto& m = mod (type);
    {
        auto rail = juce::Rectangle<float> (0, 0, w, (float) kRail - 3);
        juce::ColourGradient rg (juce::Colour (0xff3a3936), 0, 0, juce::Colour (0xff22211f), 0, rail.getBottom(), false); g.setGradientFill (rg); g.fillRoundedRectangle (rail, 3);
        g.setColour (catColour (m.cat)); g.fillRoundedRectangle (3, 4, 3, 13, 1.5f);
        g.setFont (alook::typed (8.5f)); g.setColour (kDim); g.drawText (juce::String (slot + 1), juce::Rectangle<float> (9, 0, 14, 20), juce::Justification::centredLeft);
        g.setFont (alook::serif (10.5f)); g.setColour (kTxt);
        g.drawFittedText (m.name + juce::String::fromUTF8 ("  \xe2\x96\xbe"), juce::Rectangle<int> (22, 0, (int) w - 52, 20), juce::Justification::centredLeft, 1, 0.65f);
        g.setColour (kTxt.withAlpha (0.7f)); g.setFont (alook::serif (14.0f)); g.drawText (juce::String::fromUTF8 ("\xe2\x8b\xae"), menuR, juce::Justification::centred);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.drawHorizontalLine (20, 4, w - 4);
    }
    auto face = juce::Rectangle<float> (0, (float) kRail, w, h - kRail);
    hw::faceplate (g, face, D.face, D.plate, slot * 13 + type * 7);
    const auto ink = D.ink;
    hw::silk (g, m.name, { 8, face.getY() + 14, w - 16, 22 }, alook::wide (w < 130 ? 12.5f : 16.0f), ink);
    if (D.sub.isNotEmpty()) hw::silk (g, D.sub, { 6, face.getY() + 36, w - 12, 11 }, alook::wide (7.0f), ink.withAlpha (0.72f));
    g.setColour (D.accent.withAlpha (0.8f)); g.fillRect (w * 0.5f - 18, face.getY() + 51, 36.0f, 1.5f);
    if (! D.pedal && w > 150)
    {   // targhetta: marchio e numero di modello in basso a sinistra
        auto tag = juce::Rectangle<float> (8, h - 26, 58, 14);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (tag.translated (0, 1), 2);
        juce::ColourGradient tg (juce::Colour (0xffd9d4c7), tag.getX(), tag.getY(), juce::Colour (0xff8f8a80), tag.getX(), tag.getBottom(), false); g.setGradientFill (tg); g.fillRoundedRectangle (tag, 2);
        g.setFont (alook::typed (6.5f)); g.setColour (juce::Colour (0xff1d1a16)); g.drawText ("JACKPOT  JKP-" + juce::String (type).paddedLeft ('0', 2), tag, juce::Justification::centred);
    }
}
void SlotView::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    auto& P = ed.proc;
    const bool byp = P.valueS (Processor::sid (slot, "byp")) > 0.5f;
    {   // parte fissa in cache, alla risoluzione vera dello schermo
        const float sc = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        const juce::String key = juce::String (getWidth()) + "x" + juce::String (getHeight()) + "/" + juce::String (sc, 2) + "/" + juce::String (skin::cur()) + "/" + juce::String (type) + "/" + juce::String (slot);
        const juce::String key2 = key.fromFirstOccurrenceOf ("/", false, false).fromFirstOccurrenceOf ("/", false, false);
        if (bg.isValid() && key != bgKey && ed.resizeHold > 0 && key2 == bgKey.fromFirstOccurrenceOf ("/", false, false).fromFirstOccurrenceOf ("/", false, false))
            g.drawImage (bg, juce::Rectangle<float> (0, 0, w, h));   // durante lo zoom: l'immagine vecchia stirata, si rifa' a zoom finito
        else
        {
            if (key != bgKey || ! bg.isValid())
            {
                bgKey = key; bg = juce::Image (juce::Image::ARGB, juce::jmax (1, juce::roundToInt (w * sc)), juce::jmax (1, juce::roundToInt (h * sc)), true);
                juce::Graphics ig (bg); ig.addTransform (juce::AffineTransform::scale (sc)); paintStatic (ig);
            }
            g.drawImageTransformed (bg, juce::AffineTransform::scale (1.0f / sc));
        }
    }
    {   // tasti del binario
        const bool so = P.soloSlot.load() == slot, de = P.deltaSlot.load() == slot;
        auto key = [&] (juce::Rectangle<float> r, const juce::String& t, bool on, juce::Colour c)
        {
            g.setColour (on ? c : juce::Colour (0xff17171a)); g.fillRoundedRectangle (r, 3);
            g.setColour (on ? c.brighter (0.4f) : kLine.brighter (0.4f)); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1);
            g.setFont (alook::typed (8.5f)); g.setColour (on ? juce::Colour (0xff141210) : kTxt.withAlpha (0.75f)); g.drawText (t, r, juce::Justification::centred);
        };
        key (soloR, "S", so, kAmber); key (deltaR, juce::String::fromUTF8 ("\xce\x94"), de, kBlue); key (bypR, juce::String::fromUTF8 ("\xe2\x8f\xbb"), byp, kRed);
        const auto& mp = ed.modPre[slot]; const bool hasP = mp.type == type && mp.name.isNotEmpty();
        g.setColour (juce::Colour (0xff141416)); g.fillRoundedRectangle (presetR, 3);
        g.setColour (hasP ? D.accent.withAlpha (0.6f) : kLine.brighter (0.3f)); g.drawRoundedRectangle (presetR.reduced (0.5f), 3, 1);
        g.setFont (alook::typed (8.0f)); g.setColour (hasP ? kTxt : kTxt.withAlpha (0.6f));
        g.drawFittedText ((hasP ? mp.name.toUpperCase() : juce::String ("PRESET")) + juce::String::fromUTF8 (" \xe2\x96\xbe"), presetR.reduced (5, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
    }
    auto face = juce::Rectangle<float> (0, (float) kRail, w, h - kRail);
    const auto ink = D.ink; const auto& m = mod (type);
    if (! D.pedal) hw::led (g, w - 16, face.getY() + 24, 4.0f, D.accent.getPerceivedBrightness() > 0.3f ? D.accent : kRed, ! byp);
    // strumento
    if (D.meter > 0 && ! meterR.isEmpty())
    {
        if (D.meter == 3)
        {   // fila di LED di riduzione
            auto lb = meterR.withSizeKeepingCentre (meterR.getWidth(), 22);
            g.setColour (juce::Colour (0xff0a0a0a)); g.fillRoundedRectangle (lb.expanded (3), 3);
            const int N = 12; const float cw = lb.getWidth() / N;
            for (int i = 0; i < N; ++i) { const bool on = ledV > (i + 0.5f) * 2.0f; g.setColour ((i < 6 ? juce::Colour (0xffffc23d) : kRed).withAlpha (on ? 1.0f : 0.13f)); g.fillRoundedRectangle (lb.getX() + i * cw + 1.5f, lb.getY() + 3, cw - 3, lb.getHeight() - 6, 1.5f); }
            g.setFont (alook::typed (7.5f)); g.setColour (ink.withAlpha (0.8f));
            for (int i = 0; i <= N; i += 3) g.drawText (juce::String (i * 2), juce::Rectangle<float> (lb.getX() + i * cw - 10, lb.getBottom() + 4, 20, 10), juce::Justification::centred);
            hw::silk (g, "RIDUZIONE dB", { lb.getX(), lb.getY() - 18, lb.getWidth(), 12 }, alook::serif (8.0f), ink);
        }
        else hw::vu (g, meterR, vu, D.meter == 2 ? "OUTPUT" : "GAIN REDUCTION", D.meter == 1);
    }
    if (D.pedal)
    {   // pedale: footswitch cromato e LED sopra
        auto f = footR;
        hw::led (g, f.getCentreX(), f.getY() - 10, 4.0f, kRed, ! byp);
        juce::ColourGradient fg (juce::Colour (0xfff2f1ee), f.getX(), f.getY(), juce::Colour (0xff6d6b66), f.getRight(), f.getBottom(), false);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (f.translated (1, 2));
        g.setGradientFill (fg); g.fillEllipse (f);
        g.setColour (juce::Colour (0xff8d8b85)); g.drawEllipse (f.reduced (5), 1.5f);
        juce::ColourGradient fg2 (juce::Colour (0xffd8d6d0), f.getX(), f.getBottom(), juce::Colour (0xffffffff), f.getRight(), f.getY(), false); g.setGradientFill (fg2); g.fillEllipse (f.reduced (8));
    }
    if (! inR.isEmpty())
    {   // tasto IN quadrato con la lampadina dentro (come un 500-series)
        auto r = inR; const bool on = ! byp;
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (r.expanded (2).translated (0, 1), 3);
        juce::ColourGradient bg (on ? D.accent.brighter (0.4f) : juce::Colour (0xff4a4844), r.getX(), r.getY(), on ? D.accent.darker (0.3f) : juce::Colour (0xff22211f), r.getX(), r.getBottom(), false);
        if (on && D.accent.getPerceivedBrightness() < 0.25f) bg = juce::ColourGradient (kAmber.brighter (0.3f), r.getX(), r.getY(), kAmber.darker (0.4f), r.getX(), r.getBottom(), false);
        g.setGradientFill (bg); g.fillRoundedRectangle (r, 2.5f);
        if (on) { g.setColour (D.accent.withAlpha (0.25f)); g.fillRoundedRectangle (r.expanded (5), 6); }
        g.setColour (juce::Colours::white.withAlpha (0.25f)); g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 2, r.getRight() - 2);
        g.setFont (alook::serif (9.5f)); g.setColour (on ? juce::Colour (0xff1a120a) : juce::Colour (0xffbdb6a6)); g.drawText ("IN", r, juce::Justification::centred);
    }
    if (! irR.isEmpty())
    {
        g.setColour (juce::Colour (0xff1a1a1a)); g.fillRoundedRectangle (irR, 3); g.setColour (D.accent); g.drawRoundedRectangle (irR, 3, 1);
        g.setFont (alook::serif (8.0f)); g.drawFittedText ("CARICA\nIR", irR.toNearestInt(), juce::Justification::centred, 2);
        const auto nm = P.userIrName (slot);
        if (nm.isNotEmpty()) { g.setFont (alook::typed (7.5f)); g.setColour (ink); g.drawFittedText (nm, juce::Rectangle<int> (4, (int) irR.getY() - 14, (int) w / 2, 12), juce::Justification::centredLeft, 1, 0.6f); }
    }
    if (! byp && P.soloSlot.load() >= 0 && P.soloSlot.load() != slot)
    {   // un altro modulo e' in SOLO: questo non si sente
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (face, 3);
        g.setFont (alook::serif (10.0f)); g.setColour (kAmber.withAlpha (0.8f)); g.drawText ("ESCLUSO DAL SOLO", face.withHeight (20).translated (0, 2), juce::Justification::centred);
    }
    if (byp)
    {
        g.setColour (juce::Colours::black.withAlpha (0.38f)); g.fillRoundedRectangle (face, 3);
        g.setFont (alook::serif (10.0f)); g.setColour (juce::Colours::white.withAlpha (0.7f)); g.drawText ("BYPASS", face.withHeight (20).translated (0, 2), juce::Justification::centred);
    }
}
void SlotView::tickMeters()
{
    if (auto* e = ed.proc.engine (slot))
    {
        const float gr = e->gr.load(), out = juce::Decibels::gainToDecibels (e->out.load(), -60.0f);
        const float target = D.meter == 2 ? out + 12.0f : 3.0f + gr * 1.15f;
        vu += (target - vu) * 0.3f; ledV += (-gr - ledV) * 0.4f;
    }
    if (D.meter > 0) repaint (meterR.expanded (20).toNearestInt());
}
void SlotView::mouseDown (const juce::MouseEvent& e)
{
    downAt = e.position; dragging = false;
    if (e.position.y < kRail)
    {
        if (e.mods.isPopupMenu() || menuR.contains (e.position)) { ed.slotMenu (slot, this); return; }
        auto& P = ed.proc;
        if (soloR.expanded (1).contains (e.position)) { P.deltaSlot = -1; P.soloSlot = P.soloSlot.load() == slot ? -1 : slot; ed.listenChanged(); return; }
        if (deltaR.expanded (1).contains (e.position)) { P.soloSlot = -1; P.deltaSlot = P.deltaSlot.load() == slot ? -1 : slot; ed.listenChanged(); return; }
        if (bypR.expanded (1).contains (e.position)) { auto* p = ed.P (Processor::sid (slot, "byp")); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); return; }
        if (presetR.expanded (1).contains (e.position)) { ed.openModulePresets (slot); return; }
        return;   // clic sul nome: menu al rilascio (se non trascini)
    }
    if (e.mods.isPopupMenu()) { ed.slotMenu (slot, this); return; }
    if ((D.pedal && footR.expanded (4).contains (e.position)) || (! inR.isEmpty() && inR.expanded (3).contains (e.position))) { auto* p = ed.P (Processor::sid (slot, "byp")); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (! irR.isEmpty() && irR.contains (e.position))
    {
        auto fc = std::make_shared<juce::FileChooser> ("Scegli una risposta all'impulso (WAV/AIFF)", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff");
        const int s = slot; auto* edp = &ed;
        fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [edp, fc, s] (const juce::FileChooser& c)
        { const auto f = c.getResult(); if (! f.existsAsFile()) return; edp->proc.setUserIr (s, f); edp->proc.setP (Processor::sid (s, "p1"), 9.0f); edp->repaint(); });
    }
}
void SlotView::mouseDrag (const juce::MouseEvent& e)
{
    if (downAt.y >= kRail || e.position.getDistanceFrom (downAt) < 6) return;
    if (! ed.isDragAndDropActive()) { dragging = true; ed.startDragging ("slot:" + juce::String (slot), this); }
}
void SlotView::mouseUp (const juce::MouseEvent& e)
{
    if (! dragging && downAt.y < 20 && nameR.contains (e.position) && ! e.mods.isPopupMenu()) ed.openModuleChooser (slot);
    dragging = false;
}

// ======================================================================= tessere EQ e +
void EqTile::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(); const bool on = ed.proc.value ("eq_on") > 0.5f;
    const auto ink = juce::Colour (0xff9fd4ff);
    auto rail = juce::Rectangle<float> (0, 0, w, (float) SlotView::kRail - 3);
    juce::ColourGradient rg (juce::Colour (0xff253441), 0, 0, juce::Colour (0xff17202a), 0, rail.getBottom(), false); g.setGradientFill (rg); g.fillRoundedRectangle (rail, 3);
    g.setColour (kBlue); g.fillRoundedRectangle (3, 4, 3, 13, 1.5f);
    g.setFont (alook::serif (12.0f)); g.setColour (ink); g.drawText ("EQ CENTRALE", rail.withHeight (20).withTrimmedLeft (10), juce::Justification::centredLeft);
    g.setFont (alook::typed (8.5f)); g.setColour (kDim); g.drawText ("trascina per spostarlo", rail.withTrimmedTop (20).withTrimmedLeft (10), juce::Justification::centredLeft);
    auto face = juce::Rectangle<float> (0, (float) SlotView::kRail, w, h - SlotView::kRail);
    hw::faceplate (g, face, FACE_BLACK, juce::Colour (0xff141c24), 99);
    hw::silk (g, "PRO EQ", { 8, face.getY() + 14, w - 16, 22 }, alook::wide (15.0f), ink);
    hw::silk (g, juce::String::fromUTF8 ("12 BANDE  \xc2\xb7  DINAMICO"), { 6, face.getY() + 36, w - 12, 11 }, alook::wide (7.0f), ink.withAlpha (0.7f));
    // acceso / spento
    onR = { w * 0.5f - 30, face.getY() + 58, 60, 24 };
    {
        g.setColour (on ? kBlue.withAlpha (0.9f) : juce::Colour (0xff22262c)); g.fillRoundedRectangle (onR, 4);
        g.setColour (on ? kBlue.brighter (0.4f) : kLine.brighter (0.4f)); g.drawRoundedRectangle (onR.reduced (0.5f), 4, 1);
        g.setFont (alook::serif (10.0f)); g.setColour (on ? juce::Colour (0xff0d1822) : ink.withAlpha (0.7f)); g.drawText (on ? "ACCESO" : "SPENTO", onR, juce::Justification::centred);
    }
    // curva in miniatura
    curveR = { 10, face.getY() + 96, w - 20, juce::jmin (230.0f, face.getHeight() - 200) };
    g.setColour (juce::Colour (0xff0a0d11)); g.fillRoundedRectangle (curveR.expanded (2), 5);
    g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawHorizontalLine ((int) curveR.getCentreY(), curveR.getX(), curveR.getRight());
    for (float f : { 100.0f, 1000.0f, 10000.0f }) { const float x = curveR.getX() + curveR.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); g.drawVerticalLine ((int) x, curveR.getY(), curveR.getBottom()); }
    {
        const auto E = ed.proc.eqSettings(); const double sr = juce::jmax (8000.0, ed.proc.sampleRate());
        const int N = 64; std::vector<double> sum ((size_t) N, 0.0); int nOn = 0;
        for (int kb = 0; kb < kBands; ++kb)
        {
            const auto& B = E.b[kb]; if (! B.on || (B.ch != 0 && B.ch != 1)) continue; ++nOn;
            BQ f[8]; const int n = designBand (B, sr, B.g, f);
            for (int i = 0; i < N; ++i) { const float fr = 20.0f * std::pow (1000.0f, i / (float) (N - 1)); for (int q = 0; q < n; ++q) sum[(size_t) i] += f[q].magDb (fr, sr); }
        }
        juce::Path pth; for (int i = 0; i < N; ++i) { const float x = curveR.getX() + curveR.getWidth() * i / (N - 1.0f), y = curveR.getCentreY() - (float) juce::jlimit (-15.0, 15.0, sum[(size_t) i]) / 15.0f * curveR.getHeight() * 0.48f; if (i == 0) pth.startNewSubPath (x, y); else pth.lineTo (x, y); }
        juce::Path fp = pth; fp.lineTo (curveR.getRight(), curveR.getCentreY()); fp.lineTo (curveR.getX(), curveR.getCentreY()); fp.closeSubPath();
        g.setColour (kBlue.withAlpha (on ? 0.18f : 0.06f)); g.fillPath (fp);
        g.setColour ((on ? juce::Colour (0xfffff3d6) : kDim).withAlpha (on ? 0.95f : 0.5f)); g.strokePath (pth, juce::PathStrokeType (1.6f));
        g.setFont (alook::typed (8.5f)); g.setColour (ink.withAlpha (0.8f));
        g.drawText (nOn == 0 ? juce::String ("nessuna banda") : juce::String (nOn) + (nOn == 1 ? " banda" : " bande"), curveR.withY (curveR.getBottom() + 6).withHeight (12), juce::Justification::centred);
    }
    // apri a tutto schermo
    openR = { 12, curveR.getBottom() + 28, w - 24, 40 };
    {
        juce::ColourGradient bg (kBlue.brighter (0.2f), 0, openR.getY(), kBlue.darker (0.4f), 0, openR.getBottom(), false);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (openR.translated (0, 2), 5);
        g.setGradientFill (bg); g.fillRoundedRectangle (openR, 5);
        g.setFont (alook::serif (11.5f)); g.setColour (juce::Colour (0xff0b141c)); g.drawText (juce::String::fromUTF8 ("\xe2\xa4\xa2  APRI EQ"), openR, juce::Justification::centred);
    }
    hw::silk (g, "clic sulla curva o su APRI EQ", { 6, openR.getBottom() + 10, w - 12, 12 }, alook::serif (8.0f), ink.withAlpha (0.6f));
    if (! on) { g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (face.withTrimmedTop (90), 3); }
}
void EqTile::mouseDown (const juce::MouseEvent& e)
{
    if (onR.contains (e.position)) { auto* p = ed.P ("eq_on"); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); ed.graph.repaint(); ed.nav.repaint(); }
}
void EqTile::mouseUp (const juce::MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 6 && (openR.contains (e.position) || curveR.contains (e.position))) ed.openEq (true);
}
void EqTile::mouseDrag (const juce::MouseEvent& e) { if (e.getDistanceFromDragStart() > 6 && ! ed.isDragAndDropActive()) ed.startDragging ("eq", this); }

void AddTile::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(); const bool hov = isMouseOver();
    auto rail = juce::Rectangle<float> (0, 0, w, (float) SlotView::kRail - 3);
    g.setColour (juce::Colour (0xff2a2927)); g.fillRoundedRectangle (rail, 3);
    g.setFont (alook::serif (10.0f)); g.setColour (hov ? kAmber : kTxt.withAlpha (0.8f)); g.drawText (juce::String::fromUTF8 ("SELEZIONA PLUGIN \xe2\x96\xbe"), rail, juce::Justification::centred);
    auto face = juce::Rectangle<float> (2, (float) SlotView::kRail + 2, w - 4, h - SlotView::kRail - 4);
    g.setColour (juce::Colour (0xff0d0d0c).withAlpha (0.6f)); g.fillRoundedRectangle (face, 4);
    juce::Path d; d.addRoundedRectangle (face, 4); juce::Path dd; const float dash[] = { 6.0f, 5.0f };
    juce::PathStrokeType (1.3f).createDashedStroke (dd, d, dash, 2); g.setColour ((hov ? kAmber : kTxt).withAlpha (hov ? 0.8f : 0.3f)); g.fillPath (dd);
    g.setFont (alook::serif (44.0f, false)); g.drawText ("+", face.withTrimmedBottom (40), juce::Justification::centred);
    g.setFont (alook::serif (9.0f)); g.drawFittedText ("clicca o trascina qui\nun modulo", face.withTrimmedTop (face.getHeight() * 0.55f).withHeight (30).toNearestInt(), juce::Justification::centred, 2);
}
void AddTile::mouseDown (const juce::MouseEvent&) { ed.openModuleChooser (-1); }

// ======================================================================= telaio
void RackContent::rebuild()
{
    auto& P = ed.proc;
    juce::String sig; sig << P.chainLen() << "/" << juce::roundToInt (P.value ("eq_pos")) << "/" << getHeight();
    for (int s = 0; s < P.chainLen(); ++s) sig << "," << P.slotType (s);
    if (sig == signature) return;
    signature = sig;
    slots.clear(); eqTile.reset(); addTile.reset(); removeAllChildren();
    for (int s = 0; s < P.chainLen(); ++s) addAndMakeVisible (slots.add (new SlotView (ed, s)));
    eqTile = std::make_unique<EqTile> (ed); addAndMakeVisible (*eqTile);
    if (P.chainLen() < kSlots) { addTile = std::make_unique<AddTile> (ed); addAndMakeVisible (*addTile); }
    layoutTiles (getHeight());
}
void RackContent::layoutTiles (int height)
{
    auto& P = ed.proc; const int n = P.chainLen(), ep = juce::jlimit (0, n, juce::roundToInt (P.value ("eq_pos")));
    k = juce::jmax (0.5f, (height - 16) / (float) kDesignH);
    // posizioni in coordinate di progetto, poi tutto ingrandito di k
    float x = 12; const float y = 8; const int h = kDesignH;
    auto place = [this, y] (juce::Component& c, float x0, int w, int hh) { c.setBounds (0, 0, w, hh); c.setTransform (juce::AffineTransform::scale (k).translated (std::round (x0), y)); };
    for (int s = 0; s <= n; ++s)
    {
        if (s == ep && eqTile) { place (*eqTile, x, 150, h); x += 150 * k + 10; }
        if (s < n && s < slots.size()) { const int w = SlotView::unitsFor (P.slotType (s), h) * SlotView::kUnit; place (*slots[s], x, w, h); x += w * k + 10; }
    }
    if (addTile) { place (*addTile, x, SlotView::kUnit, h); x += SlotView::kUnit * k + 10; }
    setSize (juce::jmax ((int) x + 4, ed.rackView.getWidth()), height);
}
void RackContent::paint (juce::Graphics& g)
{   // telaio lunchbox: fondo scuro, guide in alto e in basso con i fori
    auto b = getLocalBounds().toFloat(); const auto clip = g.getClipBounds().toFloat();   // si disegna solo la parte visibile
    juce::ColourGradient bg (kRack0, 0, 0, kRack1, 0, b.getBottom(), false); g.setGradientFill (bg); g.fillRect (clip);
    for (float y : { 2.0f, b.getBottom() - 8 })
    {
        juce::ColourGradient rg (juce::Colour (0xff5a5853), 0, y, juce::Colour (0xff2a2926), 0, y + 6, false); g.setGradientFill (rg); g.fillRect (clip.getX(), y, clip.getWidth(), 6.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); for (float x = 10 + 18 * std::floor (juce::jmax (0.0f, clip.getX() - 10) / 18); x < juce::jmin (b.getWidth(), clip.getRight()); x += 18) g.fillEllipse (x, y + 1.5f, 3, 3);
    }
}
void RackContent::paintOverChildren (juce::Graphics& g)
{
    if (dropAt < 0) return;
    float x = 6;
    for (auto* s : slots) if (s->slot < dropAt) x = (float) s->getBoundsInParent().getRight() + 4;
    if (dropAt == 0 && eqTile && juce::roundToInt (ed.proc.value ("eq_pos")) == 0) x = 6;
    g.setColour (kAmber); g.fillRoundedRectangle (x - 2, 6, 4, getHeight() - 12.0f, 2);
}
int RackContent::insertIndex (juce::Point<float> p) const
{
    int idx = 0; for (auto* s : slots) if (p.x > s->getBoundsInParent().toFloat().getCentreX()) idx = s->slot + 1;
    return juce::jlimit (0, ed.proc.chainLen(), idx);
}
void RackContent::itemDropped (const SourceDetails& d)
{
    const juce::String s = d.description.toString(); const int at = insertIndex (d.localPosition.toFloat()); dropAt = -1;
    auto& P = ed.proc;
    if (s.startsWith ("slot:"))
    {
        const int from = s.fromFirstOccurrenceOf (":", false, false).getIntValue(); int to = at > from ? at - 1 : at;
        to = juce::jlimit (0, P.chainLen() - 1, to); if (to != from) P.moveSlot (from, to);
    }
    else if (s == "eq") P.setP ("eq_pos", (float) at);
    signature.clear(); juce::MessageManager::callAsync ([this] { rebuild(); });
}

void RackContent::mouseDown (const juce::MouseEvent& e) { panFrom = ed.rackView.getViewPositionX(); ed.rackView.target = -1; if (e.mods.isPopupMenu()) ed.openModuleChooser (-1); }
void RackContent::mouseDrag (const juce::MouseEvent& e)
{   // trascina lo sfondo del rack per scorrerlo
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    ed.rackView.scrollTo ((float) (panFrom - e.getDistanceFromDragStartX()), false);
}

// ======================================================================= striscia dei moduli
std::vector<ChainNav::Chip> ChainNav::layout() const
{
    auto& P = ed.proc; const int n = P.chainLen(), ep = juce::jlimit (0, n, juce::roundToInt (P.value ("eq_pos")));
    std::vector<Chip> v; const float addW = n < kSlots ? 92.0f : 0.0f, eqW = 44;
    const float cw = juce::jlimit (60.0f, 128.0f, ((float) getWidth() - addW - eqW - 8 - (n + 2) * 4) / juce::jmax (1, n));
    float x = 4; const float y = 3, h = (float) getHeight() - 6;
    for (int s = 0; s <= n; ++s)
    {
        if (s == ep) { v.push_back ({ { x, y, eqW, h }, {}, -1 }); x += eqW + 4; }
        if (s < n) { juce::Rectangle<float> r (x, y, cw, h); v.push_back ({ r, { r.getRight() - 17, r.getY() + 3, 14, h - 6 }, s }); x += cw + 4; }
    }
    if (addW > 0) v.push_back ({ { x, y, addW, h }, {}, -2 });
    return v;
}
void ChainNav::paint (juce::Graphics& g)
{
    auto& P = ed.proc; const auto ch = layout();
    const auto view = ed.rackView.getViewArea();
    for (size_t i = 0; i < ch.size(); ++i)
    {
        const auto& c = ch[i]; const bool h = (int) i == hov;
        if (c.slot == -2)
        {
            g.setColour ((h ? kAmber : kTxt).withAlpha (h ? 0.9f : 0.45f)); g.drawRoundedRectangle (c.r.reduced (0.5f), 5, 1);
            g.setFont (alook::serif (9.5f)); g.drawText ("+ AGGIUNGI", c.r, juce::Justification::centred); continue;
        }
        bool inView = false; juce::Colour col = kBlue; juce::String t = "EQ"; bool byp = false;
        if (c.slot == -1) { if (ed.rack.eqTile) inView = view.intersects (ed.rack.eqTile->getBoundsInParent()); byp = P.value ("eq_on") < 0.5f; }
        else
        {
            const int ty = P.slotType (c.slot); col = catColour (mod (ty).cat); t = juce::String (c.slot + 1) + "  " + mod (ty).name; byp = P.valueS (Processor::sid (c.slot, "byp")) > 0.5f;
            if (c.slot < ed.rack.slots.size()) inView = view.intersects (ed.rack.slots[c.slot]->getBoundsInParent());
        }
        g.setColour (inView ? juce::Colour (0xff2c2b28) : juce::Colour (0xff1a1a18)); g.fillRoundedRectangle (c.r, 5);
        g.setColour (inView ? col.withAlpha (0.85f) : kLine.brighter (h ? 0.6f : 0.2f)); g.drawRoundedRectangle (c.r.reduced (0.5f), 5, 1);
        g.setColour (col.withAlpha (byp ? 0.3f : 1.0f)); g.fillRoundedRectangle (c.r.getX() + 4, c.r.getY() + 5, 3, c.r.getHeight() - 10, 1.5f);
        g.setFont (alook::typed (8.5f)); g.setColour (kTxt.withAlpha (byp ? 0.4f : 0.9f));
        g.drawFittedText (t, c.r.withTrimmedLeft (11).withTrimmedRight (h && c.slot >= 0 ? 18 : 4).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
        if (h && c.slot >= 0) { g.setColour (hovX ? kRed : kTxt.withAlpha (0.6f)); g.setFont (alook::serif (12.0f)); g.drawText (juce::String::fromUTF8 ("\xc3\x97"), c.x, juce::Justification::centred); }
    }
}
void ChainNav::mouseMove (const juce::MouseEvent& e)
{
    const auto ch = layout(); int h = -1; bool hx = false;
    for (size_t i = 0; i < ch.size(); ++i) if (ch[i].r.contains (e.position)) { h = (int) i; hx = ch[i].x.contains (e.position); }
    if (h != hov || hx != hovX) { hov = h; hovX = hx; repaint(); }
    setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    setTooltip (h >= 0 && ch[(size_t) h].slot >= 0 ? juce::String ("clic: vai al modulo  \xc2\xb7  x: toglilo  \xc2\xb7  tasto destro: menu") : juce::String());
}
void ChainNav::mouseDown (const juce::MouseEvent& e)
{
    const auto ch = layout();
    for (auto& c : ch)
    {
        if (! c.r.contains (e.position)) continue;
        if (c.slot == -2) { ed.openModuleChooser (-1); return; }
        if (c.slot == -1) { if (ed.rack.eqTile) ed.rackView.scrollTo ((float) ed.rack.eqTile->getBoundsInParent().getCentreX() - ed.rackView.getViewWidth() * 0.5f); return; }
        if (e.mods.isPopupMenu()) { ed.slotMenu (c.slot, this); return; }
        if (c.x.contains (e.position)) { ed.proc.removeSlot (c.slot); ed.chainChanged(); hov = -1; repaint(); return; }
        ed.scrollToSlot (c.slot); return;
    }
}

// ======================================================================= misure
void LoudPanel::paint (juce::Graphics& g)
{
    auto& P = ed.proc; const auto& T = targets()[(size_t) juce::jlimit (0, (int) targets().size() - 1, juce::roundToInt (P.value ("target")))];
    auto b = getLocalBounds().toFloat(); glassBox (g, b);
    auto in = b.reduced (12);
    g.setFont (alook::serif (9.5f)); g.setColour (kDim); g.drawText (juce::String::fromUTF8 ("LOUDNESS  \xc2\xb7  USCITA"), in.removeFromTop (14), juce::Justification::centredLeft);
    resetR = { b.getRight() - 58, b.getY() + 10, 44, 18 }; pill (g, resetR, "RESET", false, kAmber, 8.5f);
    in.removeFromTop (4);
    targetR = in.removeFromTop (24);
    g.setColour (kLcd); g.fillRoundedRectangle (targetR, 4); g.setColour (kAmber.withAlpha (0.6f)); g.drawRoundedRectangle (targetR, 4, 1);
    g.setFont (alook::serif (10.0f)); g.setColour (kAmber); g.drawFittedText (juce::String (T.name) + juce::String::fromUTF8 ("  \xe2\x96\xbe"), targetR.reduced (8, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    in.removeFromTop (8);
    const float S = P.lufsS.load(), M = P.lufsM.load(), I = P.lufsI.load(), tp = P.tp.load(), tpH = P.tpHold.load();
    juce::Colour sc = kGreen; juce::String status = "nella zona giusta";
    if (S > -69) { if (S > T.lufsHi) { sc = kRed; status = "troppo forte: -" + juce::String (S - T.lufsHi, 1) + " dB"; } else if (S < T.lufsLo) { sc = juce::Colour (0xff7fb8ff); status = "troppo piano: +" + juce::String (T.lufsLo - S, 1) + " dB"; } }
    else { status = "nessun segnale"; sc = kDim; }
    // numero grande
    auto big = in.removeFromTop (46);
    g.setFont (alook::typed (36.0f)); g.setColour (sc); g.drawText (S <= -69 ? juce::String ("--.-") : juce::String (S, 1), big.removeFromLeft (big.getWidth() * 0.66f), juce::Justification::centredLeft);
    g.setFont (alook::serif (9.0f)); g.setColour (kDim); g.drawFittedText ("LUFS\nSHORT", big.toNearestInt(), juce::Justification::centredLeft, 2);
    g.setFont (alook::serif (9.5f)); g.setColour (sc); g.drawText (status, in.removeFromTop (14), juce::Justification::centredLeft);
    in.removeFromTop (8);
    // barre verticali: M S I e TRUE PEAK, con la zona del target
    auto bars = in.removeFromTop (in.getHeight() - 58);
    const float lo = -40, hi = 0; auto yL = [&] (float db, juce::Rectangle<float> r) { return r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, (db - lo) / (hi - lo)); };
    auto scaleR = bars.removeFromLeft (26);
    g.setFont (alook::typed (7.5f)); g.setColour (kDim);
    for (int d = -40; d <= 0; d += 5) { const float y = yL ((float) d, bars.withTrimmedBottom (14)); g.drawText (juce::String (d), juce::Rectangle<float> (scaleR.getX(), y - 5, 22, 10), juce::Justification::centredRight); }
    const float bw = (bars.getWidth() - 12) / 4;
    struct B { const char* n; float v; bool lufs; } bs[] = { { "M", M, true }, { "S", S, true }, { "I", I, true }, { "TP", tp, false } };
    for (int k = 0; k < 4; ++k)
    {
        auto r = juce::Rectangle<float> (bars.getX() + k * (bw + 4), bars.getY(), bw, bars.getHeight() - 14);
        g.setColour (kLcd); g.fillRoundedRectangle (r, 2);
        if (bs[k].lufs) { g.setColour (kGreen.withAlpha (0.12f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (r.getX(), yL (T.lufsHi, r), r.getRight(), yL (T.lufsLo, r))); }
        const int nSeg = 40; const float sh = r.getHeight() / nSeg;
        for (int i = 0; i < nSeg; ++i)
        {
            const float db = lo + (hi - lo) * (i + 0.5f) / nSeg; const bool on = bs[k].v > -69 && db <= bs[k].v;
            juce::Colour c = bs[k].lufs ? (db > T.lufsHi ? kRed : db >= T.lufsLo ? kGreen : kMeterA) : (db > T.peak ? kRed : kMeterB);
            g.setColour (c.withAlpha (on ? 0.95f : 0.07f)); g.fillRect (r.getX() + 2, r.getBottom() - (i + 1) * sh + 1, r.getWidth() - 4, sh - 1.5f);
        }
        if (! bs[k].lufs) { g.setColour (juce::Colours::white); g.fillRect (r.getX() - 2, yL (T.peak, r) - 1, r.getWidth() + 4, 2.0f); g.setColour (kRed.withAlpha (0.9f)); g.fillRect (r.getX(), yL (tpH, r) - 1, r.getWidth(), 2.0f); }
        g.setFont (alook::serif (9.0f)); g.setColour (kTxt); g.drawText (bs[k].n, juce::Rectangle<float> (r.getX(), r.getBottom() + 2, r.getWidth(), 12), juce::Justification::centred);
    }
    // righe in basso
    auto row = [&] (const juce::String& l, const juce::String& v, juce::Colour c)
    { auto r = in.removeFromTop (16); g.setFont (alook::serif (9.0f)); g.setColour (kDim); g.drawText (l, r, juce::Justification::centredLeft); g.setFont (alook::typed (10.0f)); g.setColour (c); g.drawText (v, r, juce::Justification::centredRight); };
    in.removeFromTop (4);
    row ("PICCO CONSIGLIATO", juce::String (T.peak, 1) + " dBTP", kTxt);
    row ("PICCO MASSIMO", tpH <= -69 ? juce::String ("--") : juce::String (tpH, 1) + " dBTP", tpH > T.peak ? kRed : kTxt);
    row ("TARGET", juce::String (T.lufsLo, 0) + " / " + juce::String (T.lufsHi, 0) + " LUFS", kTxt);
}
void LoudPanel::mouseDown (const juce::MouseEvent& e)
{
    if (resetR.contains (e.position)) { ed.proc.resetMeter = true; return; }
    if (targetR.contains (e.position))
    {
        juce::PopupMenu m; const int cur = juce::roundToInt (ed.proc.value ("target"));
        for (int i = 0; i < (int) targets().size(); ++i) m.addItem (i + 1, targets()[(size_t) i].name, true, i == cur);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) { if (r > 0) { ed.proc.setP ("target", (float) (r - 1)); repaint(); } });
    }
}
void ImagerPanel::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat(); glassBox (g, b);
    auto in = b.reduced (12);
    g.setFont (alook::serif (9.5f)); g.setColour (kDim); g.drawText ("IMMAGINE STEREO", in.removeFromTop (14), juce::Justification::centredLeft);
    auto bottom = in.removeFromBottom (40);
    // semicerchio polare: al centro il mono, ai lati L e R, fuori fase sotto l'orizzonte
    const float R = juce::jmin (in.getWidth() * 0.5f, in.getHeight() - 6), cx = in.getCentreX(), cy = in.getBottom() - 4;
    { juce::Path arc; arc.addCentredArc (cx, cy, R, R, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true); g.setColour (kLine); g.strokePath (arc, juce::PathStrokeType (1.0f)); }
    for (float a : { -0.785f, 0.0f, 0.785f }) { g.setColour (kLine.withAlpha (0.8f)); g.drawLine (cx, cy, cx + std::sin (a) * R, cy - std::cos (a) * R, 0.7f); }
    g.drawLine (cx - R, cy, cx + R, cy, 0.7f);
    g.setFont (alook::typed (8.0f)); g.setColour (kDim);
    g.drawText ("L", juce::Rectangle<float> (cx - R * 0.72f - 14, cy - R * 0.72f - 12, 12, 12), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (cx + R * 0.72f + 2, cy - R * 0.72f - 12, 12, 12), juce::Justification::centred);
    g.drawText ("M", juce::Rectangle<float> (cx - 6, cy - R - 12, 12, 10), juce::Justification::centred);
    ed.proc.post.read (bl, br, 2048);
    float pk = 1e-4f; for (int i = 0; i < 2048; ++i) pk = juce::jmax (pk, std::abs (bl[i]), std::abs (br[i]));
    for (int i = 0; i < 2048; i += 2)
    {
        const float l = bl[i] / pk, r = br[i] / pk; const float amp = std::sqrt (l * l + r * r) * 0.7071f;
        if (amp < 0.01f) continue;
        float M = (l + r) * 0.7071f, Sd = (l - r) * 0.7071f;
        if (M < 0) { M = -M; Sd = -Sd; }                  // il semicerchio mostra solo la meta positiva
        const float a = std::atan2 (Sd, M);                // 0 = mono, +-pi/4 = solo L o R, oltre = fuori fase
        const bool neg = std::abs (Sd) > M;
        const float rr = juce::jmin (1.0f, amp) * R;
        const float x = cx - std::sin (a) * rr, y = cy - std::cos (a) * rr;
        g.setColour ((neg ? kRed : juce::Colour (0xff9cf2a8)).withAlpha (0.4f)); g.fillRect (x, y, 1.6f, 1.6f);
    }
    const float c = ed.proc.corr.load(), w = ed.proc.width.load();
    auto cb = bottom.removeFromTop (12).reduced (4, 2);
    g.setColour (kLcd); g.fillRoundedRectangle (cb, 2);
    const float xc = cb.getCentreX() + c * cb.getWidth() * 0.5f;
    g.setColour (c < 0 ? kRed : kGreen); g.fillRect (juce::jmin (cb.getCentreX(), xc), cb.getY() + 1, std::abs (xc - cb.getCentreX()), cb.getHeight() - 2);
    g.setColour (kTxt.withAlpha (0.5f)); g.fillRect (cb.getCentreX() - 0.5f, cb.getY() - 2, 1.0f, cb.getHeight() + 4);
    bottom.removeFromTop (6);
    g.setFont (alook::serif (9.0f)); g.setColour (kDim);
    g.drawText ("CORRELAZIONE  " + juce::String (c, 2), bottom, juce::Justification::topLeft);
    g.drawText ("LARGHEZZA  " + juce::String (juce::roundToInt (w * 200)) + "%", bottom, juce::Justification::topRight);
}

// ======================================================================= EQ centrale
EqGraph::EqGraph (Editor& e) : ed (e)
{
    win.resize (4096); buf.resize (8192); specPre.assign (2048, 0.0f); specPost.assign (2048, 0.0f);
    for (int i = 0; i < 4096; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / 4095.0f);
    addChildComponent (pop);
}
void EqGraph::resized() { updatePop(); }
float EqGraph::xOf (float f) const { auto p = plot(); return p.getX() + p.getWidth() * std::log (juce::jmax (10.0f, f) / 20.0f) / std::log (1000.0f); }
float EqGraph::fOf (float x) const { auto p = plot(); return 20.0f * std::pow (1000.0f, (x - p.getX()) / p.getWidth()); }
float EqGraph::yOf (float db) const { auto p = plot(); return p.getY() + p.getHeight() * (0.5f - db / (2.0f * span)); }
float EqGraph::dbOf (float y) const { auto p = plot(); return (0.5f - (y - p.getY()) / p.getHeight()) * 2.0f * span; }
juce::Point<float> EqGraph::nodeOf (int b) const
{
    auto& P = ed.proc; const int t = (int) P.valueS (Processor::bid (b, "type"));
    return { xOf (P.valueS (Processor::bid (b, "f"))), hasGain (t) ? yOf (P.valueS (Processor::bid (b, "g"))) : yOf (0) };
}
int EqGraph::hit (juce::Point<float> p) const
{
    int best = -1; float bd = 13;
    for (int b = 0; b < kBands; ++b) if (ed.proc.valueS (Processor::bid (b, "on")) > 0.5f) { const float d = p.getDistanceFrom (nodeOf (b)); if (d < bd) { bd = d; best = b; } }
    return best;
}
void EqGraph::tick()
{
    auto spec = [this] (const Ring& r, std::vector<float>& out)
    {
        std::vector<float> l (4096), rr (4096); r.read (l.data(), rr.data(), 4096);
        for (int i = 0; i < 4096; ++i) buf[(size_t) i] = 0.5f * (l[(size_t) i] + rr[(size_t) i]) * win[(size_t) i];
        std::fill (buf.begin() + 4096, buf.end(), 0.0f); fft.performFrequencyOnlyForwardTransform (buf.data());
        for (int i = 0; i < 2048; ++i) out[(size_t) i] = buf[(size_t) i] * buf[(size_t) i];
    };
    // spettro mediato su 1/6 di ottava per ogni colonna dello schermo, con salita veloce e discesa morbida (niente sfarfallio)
    auto disp = [this] (const std::vector<float>& pw, std::vector<float>& d)
    {
        const auto p = plot(); const int NX = juce::jmax (2, (int) (p.getWidth() / 2) + 2); const double sr = juce::jmax (8000.0, ed.proc.sampleRate());
        if ((int) d.size() != NX) d.assign ((size_t) NX, -100.0f);
        for (int i = 0; i < NX; ++i)
        {
            const float f = fOf (p.getX() + i * 2.0f); const float lo = f * 0.944f, hi = f * 1.059f;
            const int b0 = juce::jlimit (1, 2047, (int) (lo / sr * 4096)), b1 = juce::jlimit (b0, 2047, (int) (hi / sr * 4096));
            double e = 0; for (int b = b0; b <= b1; ++b) e += pw[(size_t) b]; e /= (b1 - b0 + 1);
            const float db = juce::Decibels::gainToDecibels ((float) std::sqrt (e) / 1024.0f, -100.0f) + 4.5f * std::log2 (juce::jmax (0.05f, f / 1000.0f));
            auto& v = d[(size_t) i]; v += (db - v) * (db > v ? 0.5f : 0.08f);
        }
    };
    if (ana < 2)
    {
        if (ana == 0) { spec (ed.proc.pre, specPre); disp (specPre, dispPre); }
        spec (ed.proc.post, specPost); disp (specPost, dispPost);
    }
    // la finestrella della banda segue il mouse e resta un attimo
    if (popHold > 0 && --popHold == 0 && ! pop.isMouseOver (true) && ! isMouseOver (false)) { popBand = sel; updatePop(); }
    repaint();
}
void EqGraph::updatePop()
{
    const int b = popBand >= 0 ? popBand : sel;
    if (b < 0 || ed.proc.valueS (Processor::bid (b, "on")) < 0.5f) { pop.setVisible (false); pop.band = -1; return; }
    pop.show (b);
    const auto n = nodeOf (b); const int pw = pop.getWidth(), ph = pop.getHeight();
    int x = juce::jlimit (4, getWidth() - pw - 4, (int) n.x - pw / 2);
    int y = (int) n.y + 18; if (y + ph > getHeight() - 4) y = (int) n.y - 18 - ph;
    pop.setTopLeftPosition (x, juce::jlimit (4, getHeight() - ph - 4, y));
    pop.setVisible (true); pop.repaint();
}
void EqGraph::paintGrid (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat(); glassBox (g, b);
    auto p = plot();
    g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (p.expanded (2), 4);
    g.setFont (alook::typed (8.0f));
    for (float f : { 20.f, 30.f, 40.f, 50.f, 60.f, 80.f, 100.f, 200.f, 300.f, 400.f, 500.f, 600.f, 800.f, 1000.f, 2000.f, 3000.f, 4000.f, 5000.f, 6000.f, 8000.f, 10000.f, 20000.f })
    {
        const bool major = f == 20 || f == 50 || f == 100 || f == 200 || f == 500 || f == 1000 || f == 2000 || f == 5000 || f == 10000 || f == 20000;
        g.setColour (juce::Colours::white.withAlpha (major ? 0.07f : 0.03f)); g.drawVerticalLine ((int) xOf (f), p.getY(), p.getBottom());
        if (major) { g.setColour (kDim); g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (xOf (f) - 14, p.getBottom() + 2, 28, 12), juce::Justification::centred); }
    }
    const int step = span <= 6 ? 2 : span <= 12 ? 3 : 6;
    for (int db = -(int) span; db <= (int) span; db += step)
    { g.setColour (juce::Colours::white.withAlpha (db == 0 ? 0.14f : 0.04f)); g.drawHorizontalLine ((int) yOf ((float) db), p.getX(), p.getRight()); g.setColour (kDim); g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (b.getX() + 4, yOf ((float) db) - 6, 26, 12), juce::Justification::centredRight); }
    g.setFont (alook::serif (10.0f)); g.setColour (kTxt.withAlpha (0.85f));
    g.drawText ("EQ CENTRALE", juce::Rectangle<float> (b.getX() + 14, b.getY() + 9, 110, 18), juce::Justification::centredLeft);
}
void EqGraph::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    auto p = plot();
    const double sr = juce::jmax (8000.0, ed.proc.sampleRate());
    {   // vetro, griglia e scritte fissi in cache
        const float sc = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        const juce::String key = juce::String (getWidth()) + "x" + juce::String (getHeight()) + "/" + juce::String (sc, 2) + "/" + juce::String (skin::cur()) + "/" + juce::String (span);
        if (key != gridKey || ! grid.isValid())
        { gridKey = key; grid = juce::Image (juce::Image::ARGB, juce::roundToInt (b.getWidth() * sc), juce::roundToInt (b.getHeight() * sc), true); juce::Graphics ig (grid); ig.addTransform (juce::AffineTransform::scale (sc)); paintGrid (ig); }
        g.drawImageTransformed (grid, juce::AffineTransform::scale (1.0f / sc));
    }
    const auto E = ed.proc.eqSettings(); const bool eqOn = ed.proc.value ("eq_on") > 0.5f;
    // analizzatore
    auto specPath = [&] (const std::vector<float>& d, bool fill) -> juce::Path
    {
        juce::Path path; if (d.size() < 2) return path;
        const int N = (int) d.size(); bool st = false;
        for (int i = 0; i < N; ++i)
        {
            const float x = juce::jmin (p.getRight(), p.getX() + i * 2.0f);
            const float y = juce::jlimit (p.getY(), p.getBottom(), p.getBottom() - (d[(size_t) i] + 90.0f) / 90.0f * p.getHeight());
            if (! st) { path.startNewSubPath (x, fill ? p.getBottom() : y); if (fill) path.lineTo (x, y); st = true; } else path.lineTo (x, y);
        }
        if (fill) { path.lineTo (p.getRight(), p.getBottom()); path.closeSubPath(); }
        return path;
    };
    g.saveState(); g.reduceClipRegion (p.toNearestInt());
    if (ana == 0) { g.setColour (juce::Colours::white.withAlpha (0.16f)); g.strokePath (specPath (dispPre, false), juce::PathStrokeType (1.0f)); }
    if (ana < 2) { juce::ColourGradient sg (kBlue.withAlpha (0.3f), 0, p.getY(), kBlue.withAlpha (0.04f), 0, p.getBottom(), false); g.setGradientFill (sg); g.fillPath (specPath (dispPost, true)); }
    if (ed.proc.eq.spectralOn (E))
    {
        juce::Path rp; rp.startNewSubPath (xOf (20), yOf (0));
        for (int v = 0; v < ProEq::kView; ++v) { const float f = 20.0f * std::pow (1000.0f, (float) v / (ProEq::kView - 1)); rp.lineTo (xOf (f), yOf (juce::jlimit (-span, span, ed.proc.eq.specView[v].load()))); }
        rp.lineTo (xOf (20000), yOf (0)); rp.closeSubPath(); g.setColour (kRed.withAlpha (0.3f)); g.fillPath (rp);
    }
    // curve delle bande e totale
    const int NX = (int) (p.getWidth() / 2) + 2; std::vector<double> sum ((size_t) NX, 0.0);
    for (int k = 0; k < kBands; ++k)
    {
        const auto& B = E.b[k]; if (! B.on) continue;
        const float gNow = B.g + (B.dyn ? ed.proc.eq.dynUi[k].load() : 0.0f);
        const juce::String key = juce::String (B.type) + "/" + juce::String (B.f, 2) + "/" + juce::String (B.q, 3) + "/" + juce::String (gNow, 2) + "/" + juce::String (B.slope) + "/" + juce::String (sr) + "/" + juce::String (NX) + "/" + juce::String (p.getX());
        auto& cv = bandDb[k];
        if (key != bandKey[k] || (int) cv.size() != NX)
        {
            bandKey[k] = key; cv.assign ((size_t) NX, 0.0f); BQ f[8]; const int n = designBand (B, sr, gNow, f);
            int i = 0; for (float x = p.getX(); x < p.getRight() && i < NX; x += 2, ++i) { double d = 0; const float fr = fOf (x); for (int q = 0; q < n; ++q) d += f[q].magDb (fr, sr); cv[(size_t) i] = (float) d; }
        }
        juce::Path path; path.preallocateSpace (NX * 3 + 8); int i = 0; bool st = false;
        for (float x = p.getX(); x < p.getRight() && i < NX; x += 2, ++i)
        {
            const double d = cv[(size_t) i];
            if (B.ch == 0 || B.ch == 1) sum[(size_t) i] += d;
            const float y = yOf ((float) juce::jlimit (-60.0, 60.0, d));
            if (! st) { path.startNewSubPath (x, y); st = true; } else path.lineTo (x, y);
        }
        const auto c = bandCol (k); const bool focus = k == sel || k == hover || k == popBand;
        { juce::Path fp = path; fp.lineTo (p.getRight(), yOf (0)); fp.lineTo (p.getX(), yOf (0)); fp.closeSubPath(); g.setColour (c.withAlpha (focus ? 0.2f : 0.07f)); g.fillPath (fp); }
        g.setColour (c.withAlpha (focus ? 0.95f : 0.55f)); g.strokePath (path, juce::PathStrokeType (focus ? 1.6f : 1.0f));
    }
    {
        juce::Path tot; int i = 0; bool st = false;
        for (float x = p.getX(); x < p.getRight() && i < NX; x += 2, ++i) { const float y = yOf ((float) juce::jlimit (-60.0, 60.0, sum[(size_t) i])); if (! st) { tot.startNewSubPath (x, y); st = true; } else tot.lineTo (x, y); }
        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.strokePath (tot, juce::PathStrokeType (4.0f));
        g.setColour ((eqOn ? juce::Colour (0xfffff3d6) : kDim).withAlpha (eqOn ? 1.0f : 0.5f)); g.strokePath (tot, juce::PathStrokeType (2.0f));
    }
    g.restoreState();
    for (int k = 0; k < kBands; ++k)
    {
        const auto& B = E.b[k]; if (! B.on) continue;
        auto n = nodeOf (k); n.y = juce::jlimit (p.getY(), p.getBottom(), n.y); const auto c = bandCol (k); const bool focus = k == sel || k == hover || k == popBand;
        if (B.dyn && hasGain (B.type)) { const float y1 = juce::jlimit (p.getY(), p.getBottom(), yOf (B.g + B.range)); g.setColour (c.withAlpha (0.55f)); g.drawLine (n.x, n.y, n.x, y1, 2.0f); g.fillEllipse (n.x - 3, y1 - 3, 6, 6); }
        if (focus) { g.setColour (c.withAlpha (0.25f)); g.fillEllipse (n.x - 14, n.y - 14, 28, 28); }
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (n.x - 9, n.y - 9, 18, 18);
        g.setColour (c); g.fillEllipse (n.x - 8, n.y - 8, 16, 16);
        g.setFont (alook::typed (9.0f)); g.setColour (juce::Colour (0xff111111)); g.drawText (juce::String (k + 1), juce::Rectangle<float> (n.x - 8, n.y - 8, 16, 16), juce::Justification::centred);
        juce::String tags; if (B.ch > 0) tags << juce::String ("MSLR")[B.ch - 1]; if (B.dyn) tags << " D"; if (B.spec) tags << " S"; if (B.solo) tags << " SOLO";
        if (tags.isNotEmpty()) { g.setFont (alook::typed (8.0f)); g.setColour (c); g.drawText (tags.trim(), juce::Rectangle<float> (n.x + 11, n.y - 20, 60, 11), juce::Justification::centredLeft); }
    }
    // testata: acceso, analizzatore, scala, nuova banda, azzera
    hots.clear();
    auto hot = [&] (juce::Rectangle<float> r, const juce::String& t, bool on, juce::Colour c, int id) { pill (g, r, t, on, c, 8.5f); hots.push_back ({ r, id }); };
    float x = b.getX() + 120; const float hy = b.getY() + 8;
    hot ({ x, hy, 56, 20 }, eqOn ? "ACCESO" : "SPENTO", eqOn, kBlue, 1); x += 64;
    static const char* an[] = { "SPETTRO PRIMA E DOPO", "SPETTRO DOPO", "SPETTRO SPENTO" };
    hot ({ x, hy, 128, 20 }, an[ana], ana < 2, kBlue, 2); x += 136;
    for (int k = 0; k < 3; ++k) { const float sp = k == 0 ? 6.0f : k == 1 ? 12.0f : 24.0f; hot ({ x, hy, 40, 20 }, juce::String::fromUTF8 ("\xc2\xb1") + juce::String ((int) sp), span == sp, kAmber, 10 + k); x += 44; }
    x += 8; hot ({ x, hy, 74, 20 }, "+ BANDA", false, kGreen, 3); x += 82;
    hot ({ x, hy, 60, 20 }, "AZZERA", false, kRed, 4);
    hot ({ b.getRight() - 112, hy, 100, 20 }, juce::String::fromUTF8 ("CHIUDI  \xe2\x9c\x95"), true, kAmber, 99);
    g.setFont (alook::serif (8.0f, false)); g.setColour (kDim);
    g.drawText (juce::String::fromUTF8 ("doppio clic: banda  \xc2\xb7  trascina: freq e gain  \xc2\xb7  rotella: Q  \xc2\xb7  tasto destro: tipo"), juce::Rectangle<float> (x + 70, hy, b.getRight() - x - 200, 20), juce::Justification::centredRight);
    // tessere delle bande accese, in basso
    {
        float bx = p.getX(); const float by = b.getBottom() - 32;
        int nOn = 0; for (int k = 0; k < kBands; ++k) if (E.b[k].on) ++nOn;
        if (nOn == 0) { g.setFont (alook::serif (9.0f)); g.setColour (kDim); g.drawText ("nessuna banda: doppio clic sul grafico o + BANDA", juce::Rectangle<float> (bx, by, 400, 22), juce::Justification::centredLeft); }
        const float tw = juce::jmin (128.0f, (p.getWidth() - 4) / juce::jmax (1, nOn) - 4);
        for (int k = 0; k < kBands; ++k)
        {
            const auto& B = E.b[k]; if (! B.on) continue;
            auto r = juce::Rectangle<float> (bx, by, tw, 22); bx += tw + 4;
            const bool focus = k == sel || k == popBand; const auto c = bandCol (k);
            g.setColour (focus ? c.withAlpha (0.22f) : juce::Colour (0xff17171a)); g.fillRoundedRectangle (r, 4);
            g.setColour (c.withAlpha (focus ? 0.9f : 0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
            g.setColour (c); g.fillEllipse (r.getX() + 5, r.getCentreY() - 4, 8, 8);
            juce::String t; t << (k + 1) << " " << bandTypeNames()[B.type].substring (0, 5) << "  " << hzT (B.f);
            if (hasGain (B.type)) t << "  " << (B.g > 0 ? "+" : "") << juce::String (B.g, 1);
            g.setFont (alook::typed (8.0f)); g.setColour (kTxt.withAlpha (0.9f)); g.drawFittedText (t, r.withTrimmedLeft (16).withTrimmedRight (3).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
            hots.push_back ({ r, 100 + k });
        }
    }
    if (! eqOn) { g.setFont (alook::serif (13.0f)); g.setColour (kAmber); g.drawText ("EQ SPENTO  (ACCESO in alto per riaccenderlo)", p, juce::Justification::centred); }
}
void EqGraph::addBand (float f)
{
    auto& P = ed.proc;
    for (int b = 0; b < kBands; ++b)
        if (P.valueS (Processor::bid (b, "on")) < 0.5f)
        {
            P.undo.beginNewTransaction();
            const int t = f < 40 ? BT_LCUT : f > 16000 ? BT_HCUT : BT_BELL;
            for (auto* id : { "dyn", "spec", "solo" }) P.setP (Processor::bid (b, id), 0);
            P.setP (Processor::bid (b, "type"), (float) t); P.setP (Processor::bid (b, "f"), f); P.setP (Processor::bid (b, "q"), 1); P.setP (Processor::bid (b, "g"), 0); P.setP (Processor::bid (b, "ch"), 0);
            P.setP (Processor::bid (b, "on"), 1); sel = popBand = b; updatePop(); repaint(); return;
        }
}
void EqGraph::mouseMove (const juce::MouseEvent& e)
{
    const int h = hit (e.position);
    if (h != hover) { hover = h; repaint(); }
    if (h >= 0 && h != popBand) { popBand = h; updatePop(); }
    if (h >= 0) popHold = 90;   // ~3 s alla frequenza del timer del grafico
}
void EqGraph::mouseExit (const juce::MouseEvent&) { hover = -1; repaint(); }
void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    for (auto& h : hots) if (h.r.contains (e.position))
    {
        auto& P = ed.proc;
        if (h.id == 1) { auto* q = ed.P ("eq_on"); q->setValueNotifyingHost (q->getValue() > 0.5f ? 0.0f : 1.0f); if (ed.rack.eqTile) ed.rack.eqTile->repaint(); ed.nav.repaint(); }
        else if (h.id == 2) ana = (ana + 1) % 3;
        else if (h.id >= 10 && h.id < 13) { span = h.id == 10 ? 6.0f : h.id == 11 ? 12.0f : 24.0f; updatePop(); }
        else if (h.id == 3) { float f = 1000; for (float c : { 1000.0f, 300.0f, 3000.0f, 120.0f, 8000.0f, 600.0f, 2000.0f, 60.0f, 5000.0f, 12000.0f, 450.0f, 1500.0f }) { bool used = false; for (int k = 0; k < kBands; ++k) if (P.valueS (Processor::bid (k, "on")) > 0.5f && std::abs (std::log (P.valueS (Processor::bid (k, "f")) / c)) < 0.2f) used = true; if (! used) { f = c; break; } } addBand (f); }
        else if (h.id == 99) { ed.openEq (false); return; }
        else if (h.id == 4) { P.undo.beginNewTransaction(); for (int k = 0; k < kBands; ++k) { P.setP (Processor::bid (k, "on"), 0); P.setP (Processor::bid (k, "solo"), 0); } sel = popBand = -1; updatePop(); }
        else if (h.id >= 100) { const int k = h.id - 100; if (e.mods.isPopupMenu()) bandMenu (k); else { sel = popBand = (sel == k ? -1 : k); popHold = 0; updatePop(); } }
        repaint(); return;
    }
    drag = hit (e.position);
    if (drag >= 0) { sel = drag; popBand = drag; updatePop(); if (e.mods.isPopupMenu()) { bandMenu (drag); drag = -1; } }
    if (drag >= 0)
    {   // si parte da dove sta il punto, non da dove cade il clic: niente salto quando lo prendi
        auto& P = ed.proc; dragF = P.valueS (Processor::bid (drag, "f")); dragG = P.valueS (Processor::bid (drag, "g")); lastPos = e.position;
        for (auto* id : { "f", "g" }) if (auto* q = ed.P (Processor::bid (drag, id))) q->beginChangeGesture();
    }
    else if (! e.mods.isPopupMenu()) { sel = -1; popBand = -1; updatePop(); }
}
void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (drag < 0) return;
    auto& P = ed.proc; const int t = (int) P.valueS (Processor::bid (drag, "type"));
    // movimento relativo: con SHIFT un quarto della velocita' per le regolazioni fini
    const float k = e.mods.isShiftDown() ? 0.25f : 1.0f; const auto d = (e.position - lastPos) * k; lastPos = e.position;
    const auto pr = plot();
    dragF = juce::jlimit (10.0f, 22000.0f, dragF * std::pow (1000.0f, d.x / pr.getWidth()));
    dragG = juce::jlimit (-30.0f, 30.0f, dragG - d.y / pr.getHeight() * 2.0f * span);
    P.setP (Processor::bid (drag, "f"), dragF);
    if (hasGain (t)) P.setP (Processor::bid (drag, "g"), std::abs (dragG) < 0.15f && k == 1.0f ? 0.0f : dragG);
    updatePop(); repaint();
}
void EqGraph::mouseUp (const juce::MouseEvent&)
{
    if (drag >= 0) for (auto* id : { "f", "g" }) if (auto* q = ed.P (Processor::bid (drag, id))) q->endChangeGesture();
    drag = -1;
}
void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    auto& P = ed.proc; const int h = hit (e.position);
    if (h < 0 && ! plot().contains (e.position)) return;
    if (h >= 0) { P.setP (Processor::bid (h, "on"), 0); P.setP (Processor::bid (h, "solo"), 0); sel = popBand = -1; updatePop(); return; }
    for (int b = 0; b < kBands; ++b)
        if (P.valueS (Processor::bid (b, "on")) < 0.5f)
        {
            const float f = fOf (e.position.x); const int t = f < 40 ? BT_LCUT : f > 16000 ? BT_HCUT : BT_BELL;
            for (auto* id : { "dyn", "spec", "solo" }) P.setP (Processor::bid (b, id), 0);
            P.setP (Processor::bid (b, "type"), (float) t); P.setP (Processor::bid (b, "f"), f); P.setP (Processor::bid (b, "q"), 1);
            P.setP (Processor::bid (b, "g"), t == BT_BELL ? juce::jlimit (-30.0f, 30.0f, dbOf (e.position.y)) : 0.0f); P.setP (Processor::bid (b, "ch"), 0);
            P.setP (Processor::bid (b, "on"), 1); sel = popBand = b; updatePop(); return;
        }
}
void EqGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int h = hit (e.position); if (h < 0) return;
    auto* p = ed.P (Processor::bid (h, "q")); p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + juce::jlimit (-0.04f, 0.04f, (w.isReversed ? -w.deltaY : w.deltaY) * 0.06f))); updatePop();
}
void EqGraph::bandMenu (int b)
{
    auto& P = ed.proc; juce::PopupMenu m, tm, cm, sm; const int t = (int) P.valueS (Processor::bid (b, "type")), ch = (int) P.valueS (Processor::bid (b, "ch")), sl = (int) P.valueS (Processor::bid (b, "slope"));
    for (int i = 0; i < kBandTypes; ++i) tm.addItem (100 + i, bandTypeNames()[i], true, i == t);
    for (int i = 0; i < 5; ++i) cm.addItem (200 + i, bandChNames()[i], true, i == ch);
    for (int i = 0; i < 4; ++i) sm.addItem (300 + i, slopeNames()[i] + " dB/ott", true, i == sl);
    m.addSectionHeader ("BANDA " + juce::String (b + 1));
    m.addSubMenu ("Tipo", tm); m.addSubMenu ("Canale", cm); m.addSubMenu ("Pendenza (tagli)", sm, t == BT_LCUT || t == BT_HCUT);
    m.addItem (1, "Dinamica", hasGain (t), P.valueS (Processor::bid (b, "dyn")) > 0.5f);
    m.addItem (2, "Spettrale", hasGain (t), P.valueS (Processor::bid (b, "spec")) > 0.5f);
    m.addItem (3, "Solo", true, P.valueS (Processor::bid (b, "solo")) > 0.5f);
    m.addSeparator(); m.addItem (4, "Elimina");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, b] (int r)
    {
        auto& P = ed.proc; auto tog = [&] (const char* id) { P.setP (Processor::bid (b, id), P.valueS (Processor::bid (b, id)) > 0.5f ? 0.0f : 1.0f); };
        if (r >= 300) P.setP (Processor::bid (b, "slope"), (float) (r - 300));
        else if (r >= 200) P.setP (Processor::bid (b, "ch"), (float) (r - 200));
        else if (r >= 100) P.setP (Processor::bid (b, "type"), (float) (r - 100));
        else if (r == 1) tog ("dyn"); else if (r == 2) tog ("spec");
        else if (r == 3) { const bool on = P.valueS (Processor::bid (b, "solo")) < 0.5f; for (int k = 0; k < kBands; ++k) P.setP (Processor::bid (k, "solo"), 0); P.setP (Processor::bid (b, "solo"), on ? 1.0f : 0.0f); }
        else if (r == 4) { P.setP (Processor::bid (b, "on"), 0); sel = popBand = -1; }
        updatePop(); repaint();
    });
}

// finestrella della banda (stile Pro-Q): tipo, canale, SOLO, DINAMICA, SPETTRALE e i valori trascinabili
enum PopId { PI_TYPE = 1, PI_CH, PI_SLOPE, PI_SOLO, PI_DYN, PI_SPEC, PI_DEL, PI_F = 20, PI_G, PI_Q, PI_THR, PI_RANGE };
void BandPop::show (int b)
{
    band = b; auto& P = graph.ed.proc;
    const bool dynLike = P.valueS (Processor::bid (b, "dyn")) > 0.5f || P.valueS (Processor::bid (b, "spec")) > 0.5f;
    setSize (dynLike ? 486 : 356, 64);
}
void BandPop::paint (juce::Graphics& g)
{
    if (band < 0) return;
    auto& P = graph.ed.proc; const int b = band; auto v = [&P, b] (const char* id) { return P.valueS (Processor::bid (b, id)); };
    const auto c = bandCol (b); auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (0, 3), 7);
    g.setColour (juce::Colour (0xf01b1c1f)); g.fillRoundedRectangle (r, 7); g.setColour (c.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 7, 1.2f);
    hots.clear();
    const int t = (int) v ("type");
    auto btn = [&] (juce::Rectangle<float> rr, const juce::String& s, bool on, juce::Colour col, int id) { pill (g, rr, s, on, col, 9.0f); hots.push_back ({ rr, id }); };
    float x = 8;
    g.setFont (alook::typed (11.0f)); g.setColour (c); g.drawText (juce::String (b + 1), juce::Rectangle<float> (x, 6, 16, 22), juce::Justification::centred); x += 20;
    btn ({ x, 6, 92, 22 }, bandTypeNames()[t] + juce::String::fromUTF8 (" \xe2\x96\xbe"), true, c, PI_TYPE); x += 96;
    btn ({ x, 6, 70, 22 }, bandChNames()[(int) v ("ch")] + juce::String::fromUTF8 (" \xe2\x96\xbe"), v ("ch") > 0.5f, c, PI_CH); x += 74;
    btn ({ x, 6, 46, 22 }, "SOLO", v ("solo") > 0.5f, juce::Colour (0xffffd43b), PI_SOLO); x += 50;
    btn ({ x, 6, 54, 22 }, "DINAMICA", v ("dyn") > 0.5f, kAmber, PI_DYN); x += 58;
    if (r.getWidth() > 400) { btn ({ x, 6, 62, 22 }, "SPETTRALE", v ("spec") > 0.5f, kRed, PI_SPEC); x += 66; }
    else { btn ({ x, 6, 26, 22 }, "SP", v ("spec") > 0.5f, kRed, PI_SPEC); x += 30; }
    btn ({ r.getRight() - 30, 6, 22, 22 }, juce::String::fromUTF8 ("\xc3\x97"), false, kRed, PI_DEL);
    // valori: trascina in su/giu, rotella, doppio clic = default
    x = 8; const float y = 34;
    auto val = [&] (float w, const juce::String& lab, const juce::String& s, bool en, int id)
    {
        auto rr = juce::Rectangle<float> (x, y, w, 24); x += w + 4;
        g.setColour (kLcd); g.fillRoundedRectangle (rr, 4); g.setColour (en ? c.withAlpha (0.4f) : kLine); g.drawRoundedRectangle (rr, 4, 1);
        g.setFont (alook::serif (7.5f)); g.setColour (kDim); g.drawText (lab, rr.withTrimmedLeft (6).withHeight (10).translated (0, 1), juce::Justification::centredLeft);
        g.setFont (alook::typed (10.0f)); g.setColour (en ? kTxt : kDim); g.drawText (s, rr.withTrimmedTop (9).withTrimmedRight (6), juce::Justification::centredRight);
        if (en) hots.push_back ({ rr, id });
    };
    val (92, "FREQ", hzT (v ("f")), true, PI_F);
    val (80, "GAIN", hasGain (t) ? (v ("g") > 0 ? "+" : "") + juce::String (v ("g"), 1) + " dB" : juce::String ("--"), hasGain (t), PI_G);
    val (64, "Q", juce::String (v ("q"), 2), true, PI_Q);
    if (t == BT_LCUT || t == BT_HCUT) btn ({ x, y, 76, 24 }, slopeNames()[(int) v ("slope")] + " dB/OTT", false, c, PI_SLOPE);
    if (r.getWidth() > 400)
    {
        x = 270;
        val (100, "SOGLIA", juce::String (v ("thr"), 1) + " dB", true, PI_THR);
        val (100, "RANGE", (v ("range") > 0 ? "+" : "") + juce::String (v ("range"), 1) + " dB", true, PI_RANGE);
    }
}
int BandPop::hit (juce::Point<float> p) const { for (auto& h : hots) if (h.r.contains (p)) return h.id; return 0; }
static const char* popParam (int id) { switch (id) { case PI_F: return "f"; case PI_G: return "g"; case PI_Q: return "q"; case PI_THR: return "thr"; case PI_RANGE: return "range"; default: return nullptr; } }
void BandPop::mouseDown (const juce::MouseEvent& e)
{
    if (band < 0) return;
    auto& ed = graph.ed; auto& P = ed.proc; const int b = band; const int id = hit (e.position);
    auto tog = [&] (const char* p) { P.setP (Processor::bid (b, p), P.valueS (Processor::bid (b, p)) > 0.5f ? 0.0f : 1.0f); };
    auto menu = [&] (const juce::StringArray& items, const char* p)
    {
        juce::PopupMenu m; const int cur = (int) P.valueS (Processor::bid (b, p)); for (int i = 0; i < items.size(); ++i) m.addItem (i + 1, items[i], true, i == cur);
        juce::Component::SafePointer<EqGraph> sg (&graph);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sg, b, p] (int x) { if (x > 0 && sg) { sg->ed.proc.setP (Processor::bid (b, p), (float) (x - 1)); sg->updatePop(); } });
    };
    graph.popHold = 60;
    switch (id)
    {
        case PI_TYPE: menu (bandTypeNames(), "type"); break;
        case PI_CH: menu (bandChNames(), "ch"); break;
        case PI_SLOPE: menu (slopeNames(), "slope"); break;
        case PI_SOLO: { const bool on = P.valueS (Processor::bid (b, "solo")) < 0.5f; for (int k = 0; k < kBands; ++k) P.setP (Processor::bid (k, "solo"), 0); P.setP (Processor::bid (b, "solo"), on ? 1.0f : 0.0f); break; }
        case PI_DYN: tog ("dyn"); break;
        case PI_SPEC: tog ("spec"); break;
        case PI_DEL: P.setP (Processor::bid (b, "on"), 0); P.setP (Processor::bid (b, "solo"), 0); graph.sel = graph.popBand = -1; break;
        default:
            if (auto* pid = popParam (id)) { dragK = id; auto* prm = ed.P (Processor::bid (b, pid)); dragStart = prm->getValue(); if (e.getNumberOfClicks() > 1) prm->setValueNotifyingHost (prm->getDefaultValue()); }
            break;
    }
    graph.updatePop(); graph.repaint();
}
void BandPop::mouseDrag (const juce::MouseEvent& e)
{
    if (band < 0 || dragK < 0) return;
    if (auto* pid = popParam (dragK)) { auto* prm = graph.ed.P (Processor::bid (band, pid)); prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, dragStart - e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1600.0f : 400.0f))); }
    graph.popHold = 60; repaint(); graph.repaint();
}
void BandPop::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (band < 0) return;
    if (auto* pid = popParam (hit (e.position))) { auto* prm = graph.ed.P (Processor::bid (band, pid)); prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, prm->getValue() + juce::jlimit (-0.04f, 0.04f, (w.isReversed ? -w.deltaY : w.deltaY) * 0.06f))); }
    graph.popHold = 60; repaint(); graph.repaint();
}

void GainChip::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (kLcd); g.fillRoundedRectangle (b, 4); g.setColour (kLine.brighter (0.3f)); g.drawRoundedRectangle (b.reduced (0.5f), 4, 1);
    const float v = param->convertFrom0to1 (param->getValue());
    g.setFont (alook::serif (8.0f)); g.setColour (kDim); g.drawText (label, b.withHeight (13).translated (0, 2), juce::Justification::centred);
    g.setFont (alook::typed (11.0f)); g.setColour (std::abs (v) > 0.05f ? kAmber : kTxt); g.drawText ((v > 0 ? "+" : "") + juce::String (v, 1) + " dB", b.withTrimmedTop (13), juce::Justification::centred);
}

// ======================================================================= editor
#include "MixEasyView.inl"
Editor::Editor (Processor& p) : AudioProcessorEditor (&p), proc (p)
{
    undoMark.p = &p; addMouseListener (&undoMark, true); setWantsKeyboardFocus (true);
    skin::init ("mixology", { 0xffe9a260, 0xff8fc9c0, 0xffe3d3a8, 0xffd6a0c8 }, 0xffff3b30);
    if (! mixThemeOk (skin::cur())) { skin::cur() = 1; neo::K::theme = -1; skin::apply(); }
    syncChrome();
    setLookAndFeel (&lnf);
    lnf.setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xff5d5b56));
    rackView.setViewedComponent (&rack, false); rackView.setScrollBarsShown (false, true); rackView.setScrollBarThickness (9);
    addAndMakeVisible (rackView); addAndMakeVisible (nav);
    for (auto* c : std::initializer_list<juce::Component*> { &graph, &loud, &imager }) addAndMakeVisible (c);
    inChip = std::make_unique<GainChip> (P ("in"), "INPUT"); outChip = std::make_unique<GainChip> (P ("out"), "OUTPUT");
    addAndMakeVisible (*inChip); addAndMakeVisible (*outChip);
    addAndMakeVisible (sizeChip);
    addChildComponent (easy); addChildComponent (backBtn);
    setupBrowser(); addChildComponent (modBrowser); modBrowser.accent = juce::Colour (0xffd9a441);
    { const bool ez = proc.easy(); easy.setVisible (ez); for (auto* c : std::initializer_list<juce::Component*> { &rackView, &nav, &loud, &imager, &backBtn }) c->setVisible (! ez); }
    scaler.setup();
    startTimerHz (60);
}
void Editor::resized()
{
    scaler.update();
    nav.setBounds (10, 58, 1012, 28); backBtn.setBounds (1028, 59, 112, 26); easy.setBounds (10, 58, 1380, 794);
    rackView.setBounds (10, 88, 1130, 762);
    rack.signature.clear(); rack.setSize (rack.getWidth(), 762 - 14); rack.rebuild();
    graph.setBounds (10, 58, 1130, 792); graph.setVisible (eqOpen); graph.toFront (false);
    if (getWidth() != lastW) { if (lastW > 0) resizeHold = 15; lastW = getWidth(); }
    loud.setBounds (1148, 60, 242, 480); imager.setBounds (1148, 548, 242, 302);
    browser.toFront (false); modBrowser.toFront (false);
    browser.setBounds (0, 0, W, H); modBrowser.setBounds (0, 0, W, H);
    inChip->setBounds (1072, 12, 66, 34); outChip->setBounds (1144, 12, 66, 34);
    sizeChip.setBounds (1330, 22, 58, 16);
    jlook::scaleChildren (*this, scaler.s);
}
void Editor::paint (juce::Graphics& g)
{
    {   // fondo e testata fissi: in cache alla risoluzione dello schermo
        const float sc = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()) * scaler.s;
        const juce::String key = juce::String (sc, 3) + "/" + juce::String (skin::cur());
        if (bgImg.isValid() && key != bgKey && resizeHold > 0 && key.fromFirstOccurrenceOf ("/", false, false) == bgKey.fromFirstOccurrenceOf ("/", false, false))
            g.drawImage (bgImg, juce::Rectangle<float> (0, 0, W * scaler.s, H * scaler.s));
        else if (key != bgKey || ! bgImg.isValid())
        {
            bgKey = key; bgImg = juce::Image (juce::Image::RGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), false);
            juce::Graphics ig (bgImg); ig.addTransform (juce::AffineTransform::scale (sc));
            juce::ColourGradient bg (kBg2, 0, 0, kBg, 0, (float) H, false); ig.setGradientFill (bg); ig.fillRect (0, 0, W, H);
            jlook::grain (ig, { 0, 0, W, H }, 0.03f);
            { juce::ColourGradient hg (kHead0, 0, 0, kHead1, 0, 54, false); ig.setGradientFill (hg); ig.fillRect (0, 0, W, 54); ig.setColour (juce::Colours::black.withAlpha (0.6f)); ig.drawHorizontalLine (54, 0, (float) W); }
            alook::engrave (ig, "JACKPOT", { 18, 7, 160, 20 }, alook::wide (15.0f), juce::Justification::centredLeft, neo::K::theme == 9 ? skin::INK : kAmber);
            alook::engrave (ig, "MIXOLOGY", { 18, 26, 300, 24 }, alook::wide (21.0f), juce::Justification::centredLeft, kHeadInk);
        }
        if (key == bgKey) g.drawImageTransformed (bgImg, juce::AffineTransform::scale (scaler.s / sc));
    }
    g.addTransform (juce::AffineTransform::scale (scaler.s));
    skin::chipDraw (g, themeR);
    {
        auto r = presetR; g.setColour (kLcd); g.fillRoundedRectangle (r, 5); g.setColour (kLine.brighter (0.3f)); g.drawRoundedRectangle (r, 5, 1);
        g.setFont (alook::typed (12.5f)); g.setColour (kTxt); g.drawFittedText (proc.presetName.toUpperCase() + juce::String::fromUTF8 ("  \xe2\x96\xbe"), r.reduced (10, 0).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        for (auto bb : { prevR, nextR }) { pill (g, bb, bb == prevR ? juce::String::fromUTF8 ("\xe2\x80\xb9") : juce::String::fromUTF8 ("\xe2\x80\xba"), false, kTxt, 16.0f); }
        pill (g, abA, "A", proc.ab.cur == 0, kAmber, 11.0f); pill (g, abB, "B", proc.ab.cur == 1, kAmber, 11.0f);
    }
    {   // annulla / ripeti
        const bool cu = proc.undo.canUndo(), cr = proc.undo.canRedo();
        pill (g, undoR, juce::String::fromUTF8 ("\xe2\x86\xb6 ANNULLA"), false, cu ? kTxt : kDim, 8.5f);
        pill (g, redoR, juce::String::fromUTF8 ("RIPETI \xe2\x86\xb7"), false, cr ? kTxt : kDim, 8.5f);
    }
    pill (g, liveR, "LIVE", proc.value ("live") > 0.5f, kRed);
    pill (g, cmpR, "CONFRONTA", proc.value ("cmp") > 0.5f, kBlue);
    {
        const bool sc = proc.scConnected.load();
        g.setColour (kLcd); g.fillRoundedRectangle (scR, 4); g.setColour (kLine); g.drawRoundedRectangle (scR, 4, 1);
        hw::led (g, scR.getX() + 12, scR.getCentreY(), 4, kGreen, sc);
        g.setFont (alook::serif (8.5f)); g.setColour (sc ? kTxt : kDim); g.drawFittedText (sc ? "SIDECHAIN\nCOLLEGATO" : "SIDECHAIN\nNON COLLEGATO", scR.withTrimmedLeft (22).toNearestInt(), juce::Justification::centredLeft, 2, 0.8f);
    }
}
void Editor::presetMenu() { browser.open(); }
// menu dei preset: browser con gruppi, ricerca e note (come Master, FX, Space, Tube Box)
void Editor::setupBrowser()
{
    addChildComponent (browser);
    browser.accent = juce::Colour (0xffd9a441); browser.title = "Preset";
    auto userFiles = [] { auto f = Processor::userPresetDir().findChildFiles (juce::File::findFiles, false, "*.xml"); f.sort(); return f; };
    browser.entries = [userFiles]
    {
        std::vector<jbrowse::Entry> v; const auto& F = factoryPresets();
        for (int i = 0; i < (int) F.size(); ++i) { jbrowse::Entry e; e.id = i; e.group = F[(size_t) i].cat; e.name = F[(size_t) i].name; e.note = F[(size_t) i].note; v.push_back (e); }
        const auto fs = userFiles();
        for (int i = 0; i < fs.size(); ++i) { jbrowse::Entry e; e.id = 100000 + i; e.user = true; e.group = "I MIEI"; e.name = fs[i].getFileNameWithoutExtension(); e.note = "Preset tuo, salvato in Musica / Jackpot Mixology / Preset."; v.push_back (e); }
        return v;
    };
    browser.current = [this, userFiles]
    {
        if (proc.presetName.startsWith ("MIO | ")) { const auto nm = proc.presetName.fromFirstOccurrenceOf ("MIO | ", false, false); const auto fs = userFiles(); for (int i = 0; i < fs.size(); ++i) if (fs[i].getFileNameWithoutExtension() == nm) return 100000 + i; return -1; }
        return proc.preset;
    };
    browser.load = [this, userFiles] (const jbrowse::Entry& e)
    {
        if (e.user) proc.loadUserPreset (Processor::userPresetDir().getChildFile (e.name + ".xml")); else proc.loadPreset (e.id);
        graph.sel = graph.popBand = -1; graph.updatePop(); chainChanged(); if (easy.isVisible()) easy.restart(); repaint();
    };
    browser.save = [this]
    {
        auto* aw = new juce::AlertWindow ("Salva preset", "Nome del preset (finisce in Musica / Jackpot Mixology / Preset):", juce::MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("n", proc.presetName.fromFirstOccurrenceOf ("| ", false, false)); aw->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); aw->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Editor> sp (this);
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([sp, aw] (int res) { if (sp != nullptr && res == 1) { sp->proc.saveUserPreset (aw->getTextEditorContents ("n")); sp->browser.refresh(); sp->repaint(); } }), true);
    };
    browser.canOverwrite = [this] { return proc.presetName.startsWith ("MIO | "); };
    browser.overwrite = [this] { proc.saveUserPreset (proc.presetName.fromFirstOccurrenceOf ("MIO | ", false, false)); repaint(); };
    browser.folder = [] { Processor::userPresetDir().startAsProcess(); };
    browser.remove = [] (const jbrowse::Entry& e) { Processor::userPresetDir().getChildFile (e.name + ".xml").moveToTrash(); };
    browser.onClose = [this] { repaint(); };
}
juce::PopupMenu Editor::moduleMenu (int base, int cur)
{
    juce::PopupMenu m;
    for (int c = 0; c < kCats; ++c)
    {
        juce::PopupMenu sub; bool any = false;
        for (int t = 1; t < (int) mods().size(); ++t) if (mod (t).cat == c) { sub.addItem (base + t, mod (t).name + "   -   " + mod (t).inspired, true, t == cur); any = true; }
        if (any) m.addSubMenu (catName (c), sub);
    }
    return m;
}
void Editor::pickModule (int s, juce::Component* target)
{
    auto m = moduleMenu (1, s >= 0 ? proc.slotType (s) : -1);
    juce::Component::SafePointer<Editor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [safe, s] (int r)
    {
        if (r <= 0 || ! safe) return;
        if (s < 0) { if (safe->proc.chainLen() < kSlots) safe->proc.insertModule (safe->proc.chainLen(), r - 1); }
        else safe->proc.setModule (s, r - 1);
        juce::MessageManager::callAsync ([safe] { if (safe) { safe->rack.signature.clear(); safe->rack.rebuild(); safe->rackView.setViewPosition (safe->rack.getWidth(), 0); } });
    });
}
// ----------------------------------------------------------------------- scelta del modulo: scheda grande con categorie e descrizioni
void Editor::openModuleChooser (int s)
{
    auto& B = modBrowser;
    B.title = s >= 0 ? "Cambia modulo " + juce::String (s + 1) : juce::String ("Aggiungi modulo");
    B.hint = s >= 0 ? juce::String::fromUTF8 ("clic per sostituire  \xc2\xb7  clic fuori per chiudere") : juce::String::fromUTF8 ("clic per metterlo in fondo alla catena  \xc2\xb7  clic fuori per chiudere");
    B.buttons = false; B.userGroup = false;
    B.entries = []
    {
        std::vector<jbrowse::Entry> v;
        for (int c = 0; c < kCats; ++c) for (int t = 1; t < (int) mods().size(); ++t) if (mod (t).cat == c)
        { jbrowse::Entry e; e.id = t; e.group = catName (c); e.name = mod (t).name + juce::String::fromUTF8 ("   \xc2\xb7   ") + mod (t).inspired; e.note = mod (t).desc; v.push_back (e); }
        return v;
    };
    B.current = [this, s] { return s >= 0 && s < proc.chainLen() ? proc.slotType (s) : -1; };
    B.load = [this, s] (const jbrowse::Entry& e)
    {
        if (s < 0) { if (proc.chainLen() >= kSlots) return; proc.undo.beginNewTransaction(); proc.insertModule (proc.chainLen(), e.id); }
        else if (s < proc.chainLen()) { proc.undo.beginNewTransaction(); proc.setModule (s, e.id); modPre[s] = {}; }
        rack.signature.clear(); rack.rebuild();
        if (s < 0) rackView.scrollTo ((float) rack.getWidth()); else scrollToSlot (s);
        repaint();
    };
    B.save = nullptr; B.overwrite = nullptr; B.folder = nullptr; B.remove = nullptr; B.canOverwrite = nullptr;
    B.onClose = [this] { repaint(); };
    B.open();
}
// ----------------------------------------------------------------------- preset del singolo modulo
static juce::File modPresetDir (int type)
{
    auto d = Processor::userPresetDir().getParentDirectory().getChildFile ("Preset moduli").getChildFile (juce::File::createLegalFileName (mod (type).name));
    d.createDirectory(); return d;
}
struct ModPreset { juce::String group, name, note; float v[kP + 1] {}; };
static std::vector<ModPreset> factoryModPresets (int type)
{   // il punto di partenza del modulo, poi come e' regolato in ognuno dei preset di fabbrica che lo usano
    std::vector<ModPreset> out; const auto& d = mod (type);
    ModPreset base; base.group = "BASE"; base.name = "Di partenza"; base.note = "Le regolazioni di fabbrica del modulo (ispirato a " + d.inspired + ").";
    base.v[0] = d.defMix; for (int i = 0; i < kP; ++i) { const auto& sp = d.spec[(size_t) i]; base.v[1 + i] = hidden (sp) ? 0.0f : specNorm (sp, sp.def); }
    out.push_back (base);
    for (const auto& P : factoryPresets())
    {
        std::map<juce::String, float> m; for (auto& [id, v] : P.v) m[id] = v;
        for (int s = 0; s < kSlots; ++s)
        {
            auto it = m.find (Processor::sid (s, "type")); if (it == m.end() || juce::roundToInt (it->second) != type) continue;
            ModPreset q; q.group = P.cat; q.name = P.name; q.note = "Come nel preset " + P.cat + " | " + P.name + ".  " + P.note;
            q.v[0] = m[Processor::sid (s, "mix")]; for (int k = 0; k < kP; ++k) q.v[1 + k] = m[Processor::sid (s, ("p" + juce::String (k + 1)).toRawUTF8())];
            bool dup = false; for (auto& o : out) { bool same = true; for (int k = 0; k <= kP; ++k) if (std::abs (o.v[k] - q.v[k]) > 1e-4f) { same = false; break; } if (same) { dup = true; break; } }
            if (! dup) out.push_back (q);
        }
    }
    return out;
}
void Editor::openModulePresets (int s)
{
    if (s < 0 || s >= proc.chainLen()) return;
    const int t = proc.slotType (s); auto& B = modBrowser;
    auto fac = std::make_shared<std::vector<ModPreset>> (factoryModPresets (t));
    auto files = [t] { auto f = modPresetDir (t).findChildFiles (juce::File::findFiles, false, "*.xml"); f.sort(); return f; };
    B.title = mod (t).name; B.buttons = true; B.userGroup = true;
    B.hint = juce::String::fromUTF8 ("preset del modulo ") + juce::String (s + 1) + juce::String::fromUTF8 ("  \xc2\xb7  cambia solo questo modulo, il resto della catena resta com'e'");
    B.entries = [fac, files]
    {
        std::vector<jbrowse::Entry> v;
        for (int i = 0; i < (int) fac->size(); ++i) { const auto& q = (*fac)[(size_t) i]; jbrowse::Entry e; e.id = i; e.group = q.group; e.name = q.name; e.note = q.note; v.push_back (e); }
        const auto fs = files();
        for (int i = 0; i < fs.size(); ++i) { jbrowse::Entry e; e.id = 100000 + i; e.user = true; e.group = "I MIEI"; e.name = fs[i].getFileNameWithoutExtension(); e.note = "Preset tuo del modulo, in Musica / Jackpot Mixology / Preset moduli."; v.push_back (e); }
        return v;
    };
    B.current = [this, s, t, files]
    {
        const auto& mp = modPre[s]; if (mp.type != t) return -1;
        if (mp.id >= 100000) { const auto fs = files(); for (int i = 0; i < fs.size(); ++i) if (fs[i].getFileNameWithoutExtension() == mp.name) return 100000 + i; return -1; }
        return mp.id;
    };
    B.load = [this, s, t, fac] (const jbrowse::Entry& e)
    {
        if (s >= proc.chainLen() || proc.slotType (s) != t) return;
        float v[kP + 1] {};
        if (e.user)
        {
            auto x = juce::XmlDocument::parse (modPresetDir (t).getChildFile (e.name + ".xml")); if (! x) return;
            v[0] = (float) x->getDoubleAttribute ("mix", mod (t).defMix); for (int k = 0; k < kP; ++k) v[1 + k] = (float) x->getDoubleAttribute ("p" + juce::String (k + 1), 0.0);
        }
        else if (juce::isPositiveAndBelow (e.id, (int) fac->size())) std::copy (std::begin ((*fac)[(size_t) e.id].v), std::end ((*fac)[(size_t) e.id].v), v);
        proc.undo.beginNewTransaction();
        proc.setP (Processor::sid (s, "mix"), v[0]); for (int k = 0; k < kP; ++k) proc.setP (Processor::sid (s, ("p" + juce::String (k + 1)).toRawUTF8()), v[1 + k]);
        modPre[s] = { t, e.id, e.name };
        if (s < rack.slots.size()) { auto* sv = rack.slots[s]; sv->repaint(); for (auto& c : sv->ctl) c->repaint(); if (sv->mixK) sv->mixK->repaint(); }
        nav.repaint();
    };
    auto write = [this, s, t] (const juce::String& name)
    {
        juce::XmlElement x ("MIXOLOGY_MODULE"); x.setAttribute ("module", mod (t).name); x.setAttribute ("mix", proc.valueS (Processor::sid (s, "mix")));
        for (int k = 0; k < kP; ++k) x.setAttribute ("p" + juce::String (k + 1), proc.valueS (Processor::sid (s, ("p" + juce::String (k + 1)).toRawUTF8())));
        x.writeTo (modPresetDir (t).getChildFile (juce::File::createLegalFileName (name) + ".xml"));
        modPre[s] = { t, 100000, juce::File::createLegalFileName (name) };
    };
    B.save = [this, write]
    {
        auto* aw = new juce::AlertWindow ("Salva preset del modulo", "Nome (finisce in Musica / Jackpot Mixology / Preset moduli):", juce::MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("n", ""); aw->addButton ("SALVA", 1, juce::KeyPress (juce::KeyPress::returnKey)); aw->addButton ("ANNULLA", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Editor> sp (this);
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([sp, aw, write] (int res)
        { if (sp != nullptr && res == 1 && aw->getTextEditorContents ("n").trim().isNotEmpty()) { write (aw->getTextEditorContents ("n").trim()); sp->modBrowser.refresh(); sp->repaint(); } }), true);
    };
    B.canOverwrite = [this, s, t] { return modPre[s].type == t && modPre[s].id >= 100000; };
    B.overwrite = [this, s, write] { write (modPre[s].name); };
    B.folder = [t] { modPresetDir (t).startAsProcess(); };
    B.remove = [t] (const jbrowse::Entry& e) { modPresetDir (t).getChildFile (e.name + ".xml").moveToTrash(); };
    B.onClose = [this] { repaint(); };
    B.open();
}
void Editor::scrollToSlot (int s)
{
    if (s < 0 || s >= rack.slots.size()) return;
    const auto r = rack.slots[s]->getBoundsInParent();
    const int vx = rackView.getViewPositionX(), vw = rackView.getViewWidth();
    if (r.getX() >= vx && r.getRight() <= vx + vw) { rack.slots[s]->repaint(); return; }   // gia' tutto in vista
    rackView.scrollTo (r.getWidth() > vw ? (float) r.getX() - 8 : (float) r.getCentreX() - vw * 0.5f);
}
void Editor::slotMenu (int s, juce::Component* target)
{
    juce::PopupMenu m; const bool byp = proc.valueS (Processor::sid (s, "byp")) > 0.5f;
    m.addSectionHeader (juce::String (s + 1) + "  " + mod (proc.slotType (s)).name);
    m.addItem (8, "Preset del modulo...");
    m.addItem (9, "Cambia modulo...");
    m.addSubMenu ("Sostituisci con (elenco rapido)", moduleMenu (1000, proc.slotType (s)));
    m.addItem (1, byp ? "Riattiva" : "Bypass"); m.addItem (2, "Copia modulo"); m.addItem (3, "Incolla qui", proc.hasClip()); m.addItem (4, "Duplica", proc.chainLen() < kSlots);
    m.addItem (6, "Sposta a sinistra", s > 0); m.addItem (7, "Sposta a destra", s < proc.chainLen() - 1);
    m.addSeparator(); m.addItem (5, "Rimuovi");
    juce::Component::SafePointer<Editor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [safe, s] (int r)
    {
        if (r <= 0 || ! safe) return;
        auto& P = safe->proc; P.undo.beginNewTransaction();
        if (r == 1) { auto* p = safe->P (Processor::sid (s, "byp")); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); }
        else if (r == 2) P.copySlot (s);
        else if (r == 3) P.pasteSlot (s);
        else if (r == 4) { P.copySlot (s); P.insertModule (s + 1, P.slotType (s)); P.pasteSlot (s + 1); }
        else if (r == 5) P.removeSlot (s);
        else if (r == 6) P.moveSlot (s, s - 1);
        else if (r == 7) P.moveSlot (s, s + 1);
        else if (r == 8) { safe->openModulePresets (s); return; }
        else if (r == 9) { safe->openModuleChooser (s); return; }
        else if (r >= 1000) P.setModule (s, r - 1000);
        juce::MessageManager::callAsync ([safe] { if (safe) { safe->rack.signature.clear(); safe->rack.rebuild(); safe->repaint(); } });
    });
}
void Editor::mouseDown (const juce::MouseEvent& e0)
{
    const auto e = e0.withNewPosition (e0.position / scaler.s);
    const int n = (int) factoryPresets().size();
    auto after = [this] { graph.sel = graph.popBand = -1; graph.updatePop(); chainChanged(); if (easy.isVisible()) easy.restart(); };
    if (prevR.contains (e.position)) { proc.loadPreset ((proc.preset + n - 1) % n); after(); return; }
    if (nextR.contains (e.position)) { proc.loadPreset ((proc.preset + 1) % n); after(); return; }
    if (presetR.contains (e.position)) { presetMenu(); return; }
    if (undoR.contains (e.position)) { doUndo (false); return; }
    if (redoR.contains (e.position)) { doUndo (true); return; }
    if (abA.contains (e.position)) { if (proc.ab.cur != 0) proc.ab.toggle (proc); after(); return; }
    if (abB.contains (e.position)) { if (proc.ab.cur != 1) proc.ab.toggle (proc); after(); return; }
    if (liveR.contains (e.position)) { auto* p = P ("live"); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (cmpR.contains (e.position)) { auto* p = P ("cmp"); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); repaint(); return; }
    if (themeR.contains (e.position))
    {   // tema della serie (solo quelli scuri: misure e spettro stanno su schermi neri)
        do skin::cur() = skin::next (skin::cur()); while (! mixThemeOk (skin::cur()));
        skin::save (skin::plug(), skin::cur()); neo::K::theme = -1; skin::apply(); syncChrome();
        std::function<void (juce::Component*)> all = [&all] (juce::Component* c) { c->repaint(); for (auto* k : c->getChildren()) all (k); };
        all (this); return;
    }
}
void Editor::openEq (bool o)
{
    eqOpen = o; graph.setVisible (o);
    if (o) { graph.toFront (true); browser.toFront (false); modBrowser.toFront (false); }
    if (rack.eqTile) rack.eqTile->repaint();
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    if (eqOpen && k == juce::KeyPress::escapeKey) { openEq (false); return true; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z')) { doUndo (k.getModifiers().isShiftDown()); return true; }
    if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Y' || k.getKeyCode() == 'y')) { doUndo (true); return true; }
    return false;
}
void Editor::doUndo (bool redo)
{
    proc.undo.beginNewTransaction();
    if (redo ? proc.undo.redo() : proc.undo.undo())
    {
        proc.clearListen(); graph.sel = graph.popBand = -1; graph.updatePop(); if (easy.isVisible()) easy.restart();
        rack.signature.clear(); rack.rebuild();
        std::function<void (juce::Component*)> all = [&all] (juce::Component* c) { c->repaint(); for (auto* q : c->getChildren()) all (q); };
        all (this);
    }
    repaint (scaler.map (undoR.getUnion (redoR).expanded (2).getSmallestIntegerContainer()));
}
void Editor::timerCallback()
{
    if (resizeHold > 0 && --resizeHold == 0) repaint();   // zoom finito: tutto ridisegnato nitido alla nuova misura
    if (browser.isVisible() || modBrowser.isVisible()) return;
    ++tick;
    if (easy.isVisible() != proc.easy()) setEasyMode (proc.easy());   // progetto ricaricato con l'altra vista
    if (easy.isVisible()) { if (tick % 2 == 0) easy.tick(); if (tick % 30 == 0) repaint (scaler.map ({ 200, 0, 1200, 54 })); return; }
    const int vx = rackView.getViewPositionX(); rackView.step();
    if (rackView.getViewPositionX() != vx || tick % 8 == 0) nav.repaint();
    if (eqOpen) graph.tick();   // 60 fotogrammi al secondo, solo quando l'EQ e' aperto
    if (tick % 2 == 0)
    {   // misure e manopole a 30 al secondo
        loud.repaint(); imager.repaint();
        rack.rebuild();   // ricostruisce solo se la catena e' cambiata
        for (auto* s : rack.slots) s->tickMeters();
    }
    if (tick % 8 == 0)
    {   // automazioni: si ridisegna solo il modulo i cui valori sono cambiati
        for (auto* s : rack.slots)
        {
            const juce::String pre = "s" + juce::String (s->slot + 1) + "_"; double sig = 0; int i = 1;
            for (auto* pa : proc.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (pa)) if (rp->paramID.startsWith (pre)) sig += (++i) * 1.618 * rp->getValue();
            if (sig != s->paramSig) { s->paramSig = sig; for (auto& c : s->ctl) c->repaint(); if (s->mixK) s->mixK->repaint(); }
        }
        {   // la curva in miniatura del modulo EQ
            double sig = 0; int i = 1;
            for (auto* pa : proc.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (pa)) if (rp->paramID.startsWith ("e") && rp->paramID.containsChar ('_')) sig += (++i) * 1.618 * rp->getValue();
            if (sig != lastEqSig) { lastEqSig = sig; if (rack.eqTile) rack.eqTile->repaint(); }
        }
        const float eo = proc.value ("eq_on"), io = proc.value ("in") * 3.1f + proc.value ("out");
        if (eo != lastEqOn) { lastEqOn = eo; if (rack.eqTile) rack.eqTile->repaint(); }
        if (io != lastIo) { lastIo = io; inChip->repaint(); outChip->repaint(); }
    }
    if (tick % 30 == 0) repaint (scaler.map ({ 200, 0, 1200, 54 }));
}
}
