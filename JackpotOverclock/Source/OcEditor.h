#pragma once
// OVERCLOCK: il vicolo al neon e' il sequencer. Fondo e Jackpot samurai sono un'immagine; sopra si disegna tutto quello che si muove.
#include "OcProcessor.h"
#include "JackpotScale.h"
#include "NeoData.h"
#include "OcArt.h"

namespace joc
{
namespace col
{
const juce::Colour Y (0xffffe600), M (0xffff3fae), C (0xff00e5ff), W (0xfff4f1e8), K (0xff0b0b0f), P (0xff1d1a26), P2 (0xff1c1828), P3 (0xff262036),
                   D (0xff8b84a8), O (0xffff7a1a), V (0xff7a2bff), G (0xff39ff8b), R (0xffc8102e);
inline juce::Colour track (int t) { const juce::Colour c[] = { Y, O, W, M, C, C, V, W, G }; return c[juce::jlimit (0, kTracks - 1, t)]; }
}
struct Faces
{
    juce::Typeface::Ptr archivo, mono;
    Faces()
    {
        archivo = juce::Typeface::createSystemTypefaceFor (NeoData::ArchivoBlackRegular_ttf, NeoData::ArchivoBlackRegular_ttfSize);
        mono = juce::Typeface::createSystemTypefaceFor (NeoData::SpaceMonoBold_ttf, NeoData::SpaceMonoBold_ttfSize);
    }
};
inline juce::Font arc (float s, float k = 0.0f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->archivo).withHeight (s)).withExtraKerningFactor (k); }
inline juce::Font mon (float s, float k = 0.0f) { return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->mono).withHeight (s)).withExtraKerningFactor (k); }

class Editor;
// manopola al neon: cerchio scuro, arco colorato del valore, lancetta bianca
class Knob : public juce::Component, public juce::SettableTooltipClient
{
public:
    Knob (Editor&, const juce::String& id, const juce::String& label, juce::Colour c, std::function<juce::String (float)> fmt, int steps = 0);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::RangedAudioParameter* prm; juce::String label; juce::Colour c; std::function<juce::String (float)> fmt; int steps; float last = -9;
    bool bipolar = false;
private:
    float start = 0;
};

class Root : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit Root (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = {}; repaint(); }
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragMove (const juce::StringArray&, int, int y) override { dropRow = rowAt ((float) y); repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropRow = -1; repaint(); }
    int rowAt (float y) const;
    Editor& ed; juce::Image bg; juce::Point<float> hover;
    int dropRow = -1;
    // trascinamenti in corso
    enum Drag { DR_NONE, DR_CELL, DR_VOL, DR_SHIFT, DR_PAD, DR_MUTA } drag = DR_NONE;
    int dRow = -1, dStep = -1, dPad = -1; bool dWasOn = false, dMoved = false; float dStart = 0, dVal = 0;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    static constexpr int W = 1280, H = 780;
    Processor& proc;
    juce::SharedResourcePointer<Faces> faces;
    jlook::Scaler scaler { *this, "overclock", W, H };
    jlook::SizeChip sizeChip { scaler };
    Root root { *this };
    std::vector<std::unique_ptr<Knob>> macro, panelKnobs;
    juce::RangedAudioParameter* P (const juce::String& id) { return proc.apvts.getParameter (id); }
    // geometria della griglia
    static constexpr float X0 = 200, CW = 50, CH = 28, GAP = 4, GY = 474, RH = 31;
    static float cellX (int s) { return X0 + s * (CW + GAP) + (s >= 4 ? 3.0f : 0.0f) + (s >= 8 ? 3.0f : 0.0f) + (s >= 12 ? 3.0f : 0.0f); }
    static float rowY (int t) { return GY + t * RH; }
    bool panelOpen = false;
    void openPanel (int t);
    void closePanel();
    juce::String flash; int flashT = 0, tick = 0;
    // particelle della scena
    struct Part { int lane; float u, vel; juce::Colour c; };
    std::vector<Part> parts; float kickPulse = 0, ring = 0, shock = -1;
    std::unique_ptr<juce::FileChooser> chooser;
    void menuFor (int what);
    void timerCallback() override;
};
}
