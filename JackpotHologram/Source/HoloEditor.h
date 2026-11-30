#pragma once
// HOLOGRAM: una sala buia con un proiettore a terra. Il fascio disegna una sfera di fili intorno a una testa:
// il punto luminoso e' il tuo ad-lib, con la scia del suo volo. A sinistra i sei modi di volo, a destra i comandi.
#include "HoloProcessor.h"
#include "JackpotScale.h"
#include "NeoData.h"
#include "HoloArt.h"
#include "CyberBrowser.h"

namespace jholo
{
namespace ui
{
const juce::Colour BG (0xff02060e), CYAN (0xff35e8ff), ICE (0xffc8faff), BLUE (0xff1a5cff), VIOLET (0xff8a5cff), HOT (0xffff3da6), INK (0xffe6f4ff), DIM (0xff5d7290);
struct Faces
{
    juce::Typeface::Ptr title, chakra, mono;
    Faces()
    {
        title = juce::Typeface::createSystemTypefaceFor (HoloArt::MichromaRegular_ttf, HoloArt::MichromaRegular_ttfSize);
        chakra = juce::Typeface::createSystemTypefaceFor (HoloArt::ChakraPetchSemiBold_ttf, HoloArt::ChakraPetchSemiBold_ttfSize);
        mono = juce::Typeface::createSystemTypefaceFor (HoloArt::ShareTechMonoRegular_ttf, HoloArt::ShareTechMonoRegular_ttfSize);
    }
};
inline juce::Font title (float s, float k = 0.1f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->title).withHeight (s)).withExtraKerningFactor (k); }
inline juce::Font chakra (float s, float k = 0.08f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->chakra).withHeight (s)).withExtraKerningFactor (k); }
inline juce::Font mono (float s) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->mono).withHeight (s)); }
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
    int steps = 0; bool bipolar = false, big = false; float last = -1;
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
    jlook::Scaler scaler { *this, "hologram", W, H };
    jlook::SizeChip sizeChip { scaler };
    Root root { *this };
    std::vector<std::unique_ptr<Knob>> knobs;
    jcyber::Browser browser;
    juce::RangedAudioParameter* P (const juce::String& id) { return proc.apvts.getParameter (id); }
    enum Hot { H_PREV, H_NEXT, H_NAME, H_SAVE, H_UNDO, H_REDO, H_MODE0, H_COUNT = H_MODE0 + kModes };
    juce::Rectangle<float> hotR[H_COUNT];
    void click (int);
    void askSave();
    void drawStatic (juce::Graphics&);
    void drawLive (juce::Graphics&);
    static juce::Point<float> project (float x, float y, float z, float* depth = nullptr);
    static juce::Point<float> projectPolar (float azDeg, float elDeg, float r, float* depth = nullptr);
    int mode() const { return juce::jlimit (0, kModes - 1, juce::roundToInt (proc.value ("mode"))); }
    int tick = 0; float az = 0, el = 0, dist = 0.3f, lvl = 0, flash = 0; int lastJumps = 0;
    std::vector<juce::Point<float>> trail; std::vector<float> trailDepth;
    void timerCallback() override;
private:
    int lastPreset = -2, lastMode = -1; juce::String lastUser;
};
}
