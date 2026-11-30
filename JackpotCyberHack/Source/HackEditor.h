#pragma once
// CYBER HACK: un vecchio terminale. Sullo schermo i 16 nodi del suono collegati in rete: il cursore li scorre a tempo.
// A destra la lista degli exploit: ne scegli uno e clicchi (o trascini) sui nodi per violarli. BRUTE FORCE li viola a caso.
#include "HackProcessor.h"
#include "JackpotScale.h"
#include "NeoData.h"
#include "HackArt.h"
#include "CyberBrowser.h"

namespace jhack
{
namespace ui
{
const juce::Colour BG (0xff020604), GREEN (0xff39ff8a), GREEN2 (0xff1d9a52), MAG (0xffff2e88), AMBER (0xffffc23a), CYAN (0xff3ae6ff), INK (0xffd6ffe6), DIM (0xff3f6b52);
struct Faces
{
    juce::Typeface::Ptr vt, mono, chakra;
    Faces()
    {
        vt = juce::Typeface::createSystemTypefaceFor (HackArt::VT323Regular_ttf, HackArt::VT323Regular_ttfSize);
        mono = juce::Typeface::createSystemTypefaceFor (HackArt::ShareTechMonoRegular_ttf, HackArt::ShareTechMonoRegular_ttfSize);
        chakra = juce::Typeface::createSystemTypefaceFor (HackArt::ChakraPetchSemiBold_ttf, HackArt::ChakraPetchSemiBold_ttfSize);
    }
};
inline juce::Font vt (float s) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->vt).withHeight (s)); }
inline juce::Font mono (float s) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->mono).withHeight (s)); }
inline juce::Font chakra (float s, float k = 0.08f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->chakra).withHeight (s)).withExtraKerningFactor (k); }
juce::Colour exColour (int e);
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
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { painting = -1; }
    int painting = -1;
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
    jlook::Scaler scaler { *this, "cyberhack", W, H };
    jlook::SizeChip sizeChip { scaler };
    Root root { *this };
    std::vector<std::unique_ptr<Knob>> knobs;
    jcyber::Browser browser;
    juce::RangedAudioParameter* P (const juce::String& id) { return proc.apvts.getParameter (id); }
    enum Hot { H_PREV, H_NEXT, H_NAME, H_SAVE, H_UNDO, H_REDO, H_BRUTE, H_CLEAR, H_GRID, H_EX0, H_NODE0 = H_EX0 + kExploits, H_COUNT = H_NODE0 + kSteps };
    juce::Rectangle<float> hotR[H_COUNT];
    void click (int);
    void askSave();
    void drawStatic (juce::Graphics&);
    void drawLive (juce::Graphics&);
    void paintNode (int node, int exploit);
    void log (const juce::String&);
    int node (int i) const { return juce::roundToInt (proc.value ("s" + juce::String (i))); }
    int tick = 0, brush = 1, step = -1, lastHits = 0; float lvl = 0; std::array<float, kSteps> hitFlash {};
    juce::StringArray lines; int typed = 0;
    void timerCallback() override;
private:
    int lastPreset = -2; juce::String lastUser;
};
}
