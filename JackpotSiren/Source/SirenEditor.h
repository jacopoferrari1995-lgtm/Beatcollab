#pragma once
// SIREN: notte, lampeggiante rosso/blu sulla torretta. A sinistra gli otto tipi come tasti d'emergenza,
// al centro il display a punti con la curva (altezza e volume) lungo la lunghezza e la testina che la percorre,
// sotto i comandi e una piccola tastiera per provare l'effetto su ogni nota.
#include "SirenProcessor.h"
#include "JackpotScale.h"
#include "NeoData.h"
#include "SirenArt.h"
#include "CyberBrowser.h"

namespace jsir
{
namespace ui
{
const juce::Colour BLACK (0xff07060a), PANEL (0xff15141b), RED (0xffff2a3d), BLUE (0xff2f74ff), AMBER (0xffffb21f), INK (0xffeceaf2), DIM (0xff6f6b7c);
struct Faces
{
    juce::Typeface::Ptr bungee, dot, raj;
    Faces()
    {
        bungee = juce::Typeface::createSystemTypefaceFor (SirenArt::BungeeRegular_ttf, SirenArt::BungeeRegular_ttfSize);
        dot = juce::Typeface::createSystemTypefaceFor (SirenArt::DotGothic16Regular_ttf, SirenArt::DotGothic16Regular_ttfSize);
        raj = juce::Typeface::createSystemTypefaceFor (SirenArt::RajdhaniBold_ttf, SirenArt::RajdhaniBold_ttfSize);
    }
};
inline juce::Font bungee (float s, float k = 0.02f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->bungee).withHeight (s)).withExtraKerningFactor (k); }
inline juce::Font dot (float s, float k = 0.04f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->dot).withHeight (s)).withExtraKerningFactor (k); }
inline juce::Font raj (float s, float k = 0.08f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->raj).withHeight (s)).withExtraKerningFactor (k); }
}

class Editor;
class Knob : public juce::Component, public juce::SettableTooltipClient
{
public:
    Knob (Editor&, const juce::String& id, juce::String label, std::function<juce::String (float)> fmt);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    Editor& ed; juce::RangedAudioParameter* prm; juce::String label; std::function<juce::String (float)> fmt;
    int steps = 0; bool bipolar = false; float last = -1;
private:
    float start = 0; bool drag = false;
};
class Root : public juce::Component
{
public:
    explicit Root (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); }
    Editor& ed; juce::Image bg; float bgScale = 0; int hot = -1;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override { stopTimer(); }
    void paint (juce::Graphics&) override {}
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    static constexpr int W = 1180, H = 720;
    Processor& proc;
    juce::SharedResourcePointer<ui::Faces> faces;
    jlook::Scaler scaler { *this, "siren", W, H };
    jlook::SizeChip sizeChip { scaler };
    Root root { *this };
    std::vector<std::unique_ptr<Knob>> knobs;
    jcyber::Browser browser;
    juce::RangedAudioParameter* P (const juce::String& id) { return proc.apvts.getParameter (id); }
    enum Hot { H_PREV, H_NEXT, H_NAME, H_SAVE, H_UNDO, H_REDO, H_PLAY, H_TYPE0, H_KEY0 = H_TYPE0 + kTypes, H_COUNT = H_KEY0 + 12 };
    juce::Rectangle<float> hotR[H_COUNT];
    void click (int);
    void askSave();
    void drawStatic (juce::Graphics&);
    void drawLive (juce::Graphics&);
    int type() const { return juce::jlimit (0, kTypes - 1, juce::roundToInt (proc.value ("type"))); }
    int tick = 0; float spin = 0, lvl = 0, pos = -1; bool active = false, lastActive = false; float lastPos = -2;
    void timerCallback() override;
private:
    int lastPreset = -2, lastType = -1; juce::String lastUser;
};
}
