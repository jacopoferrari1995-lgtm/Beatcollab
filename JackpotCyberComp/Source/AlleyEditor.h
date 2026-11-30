#pragma once
// JACKPOT CYBERNET STUDIO COMP: lo stesso motore di Studio Comp, dentro un vicolo al neon sotto la pioggia.
//  - muro sinistro: l'insegna ad arco STUDIO COMP (si spegne e sfarfalla con la compressione) e la vetrina-schermo con la dinamica
//  - fondo del vicolo: l'insegna del RATIO, l'insegna del preset e la vetrina con le manopole dello stadio scelto
//  - muro destro: l'insegna verticale e i sei stadi come vetrine (serranda giu' = spento, S = solo), il neon cala con la riduzione
//  - le insegne tonde del routing, la lavagnetta con la guida, il distributore automatico con l'uscita
//  - pioggia sempre, schizzi sulle pozzanghere sui colpi, l'onda riflessa nella strada bagnata,
//    glitch VHS quando l'uscita clippa o comprimi troppo, il cielo che va dall'alba alla notte col MIX
#include "CompProcessor.h"
#include "JackpotScale.h"
#include "CyberBrowser.h"
#include "AlleyArt.h"

namespace jc
{
namespace alley
{
const juce::Colour PK (0xffff46c8), CY (0xff3cdcff), PU (0xff9646ff), YE (0xffffc850), WH (0xfff0ecff), DIMC (0xff8c82c8), RD (0xffff3b5c), GN (0xff50ffa0);
juce::Colour stageCol (int s);
struct Faces
{
    juce::Typeface::Ptr neon, bung, raj, dot;
    Faces()
    {
        neon = juce::Typeface::createSystemTypefaceFor (AlleyArt::MonotonRegular_ttf, AlleyArt::MonotonRegular_ttfSize);
        bung = juce::Typeface::createSystemTypefaceFor (AlleyArt::BungeeRegular_ttf, AlleyArt::BungeeRegular_ttfSize);
        raj = juce::Typeface::createSystemTypefaceFor (AlleyArt::RajdhaniBold_ttf, AlleyArt::RajdhaniBold_ttfSize);
        dot = juce::Typeface::createSystemTypefaceFor (AlleyArt::DotGothic16Regular_ttf, AlleyArt::DotGothic16Regular_ttfSize);
    }
};
inline juce::Font neon (float s) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->neon).withHeight (s)); }
inline juce::Font bung (float s) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->bung).withHeight (s)); }
inline juce::Font raj (float s, float k = 0.06f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->raj).withHeight (s)).withExtraKerningFactor (k); }
inline juce::Font dot (float s) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->dot).withHeight (s)); }
}

class AlleyEditor;
// manopola della vetrina: pomello chiaro con l'arco al neon
class AKnob : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit AKnob (AlleyEditor& e) : ed (e) { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    AlleyEditor& ed; juce::RangedAudioParameter* prm = nullptr; juce::String label; std::function<juce::String()> text; juce::Colour col { 0xffff46c8 };
    int steps = 0; bool enabled = true, bipolar = false; float last = -2; juce::String lastT;
private:
    float start = 0; bool drag = false;
};

class AlleyRoot : public juce::Component
{
public:
    explicit AlleyRoot (AlleyEditor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hot = -1; }
    AlleyEditor& ed; juce::Image bg; float bgScale = 0; juce::String bgKey; int hot = -1;
};

class AlleyEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AlleyEditor (Processor&);
    ~AlleyEditor() override { stopTimer(); }
    void paint (juce::Graphics&) override {}
    void resized() override;
    static constexpr int W = 1240, H = 800;
    Processor& proc;
    juce::SharedResourcePointer<alley::Faces> faces;
    jlook::Scaler scaler { *this, "cybercomp", W, H };
    jlook::SizeChip sizeChip { scaler };
    AlleyRoot root { *this };
    jcyber::Browser browser;
    // manopole: 0 drive, 1 att, 2 rel, 3 out, 4 color, 5 mix, 6 thr (vari-mu) + uscita globale e HPF del sidechain
    std::vector<std::unique_ptr<AKnob>> knobs; std::unique_ptr<AKnob> gMix, gOut, scHpf;
    int focus = 0;
    juce::RangedAudioParameter* P (const juce::String& id) { return proc.apvts.getParameter (id); }
    float sv (int s, const char* k) const { return proc.value ((juce::String (stagePfx (s)) + k).toRawUTF8()); }
    void setSv (int s, const char* k, float v) { if (auto* p = P (juce::String (stagePfx (s)) + k)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    int model (int s) const { return juce::roundToInt (sv (s, "model")); }
    void select (int s);
    void bind();
    void layoutWindow();
    void askSave();
    void modelMenu();
    // zone cliccabili
    enum Hot { H_PREV, H_NEXT, H_NAME, H_AB, H_DELTA, H_SAVE, H_MODEL, H_ON, H_SOLOW, H_SERIE, H_PAR, H_SCINT, H_SCEXT, H_AUTO,
               H_RATIO0, H_STAGE0 = H_RATIO0 + 8, H_SHUT0 = H_STAGE0 + kStages, H_SOLO0 = H_SHUT0 + kStages, H_DIST0 = H_SOLO0 + kStages, H_HP = H_DIST0 + 4, H_COUNT };
    juce::Rectangle<float> hotR[H_COUNT];
    void click (int);
    // disegno
    void drawStatic (juce::Graphics&, float night);
    void drawLive (juce::Graphics&);
    void drawArch (juce::Graphics&, float on);
    void drawScreen (juce::Graphics&);
    void drawStageSign (juce::Graphics&, int s);
    void drawWindow (juce::Graphics&);
    void drawRain (juce::Graphics&);
    // stato animato
    int tick = 0; float grS[kStages] {}, flick[kStages] {}, archFlick = 0, glitch = 0, inLvl = 0, lastIn = 0;
    struct Drop { float x, y, len, sp, a; }; std::vector<Drop> drops;
    struct Splash { float x, y, r, a; }; std::vector<Splash> splashes;
    juce::Random rnd; int lastSig = -1;
    // strati in cache: le insegne si ridisegnano solo quando cambia la loro luce (la scena gira a 30 fps)
    struct Layer { juce::Image img; juce::String key; float sc = 0; };
    Layer archL, vertL, stageL[kStages], winL;
    void cached (juce::Graphics&, Layer&, juce::Rectangle<float> area, const juce::String& key, std::function<void (juce::Graphics&)> fn);
    void timerCallback() override;
};
}
