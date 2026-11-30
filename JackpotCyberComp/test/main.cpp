#include "CompProcessor.h"
#include "AlleyEditor.h"
#include <cstdio>
using namespace jc;
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const double sr = 48000; const int B = 512;
    auto beat = [] (juce::AudioBuffer<float>& b, double& ph, int off)
    {   // cassa e voce finta: per vedere la compressione lavorare
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (off + i) / 48000.0, kb = std::fmod (t, 0.5);
            ph += 2 * juce::MathConstants<double>::pi * 180 / 48000.0;
            const float v = (float) (0.8 * std::exp (-kb * 18) * std::sin (2 * juce::MathConstants<double>::pi * 55 * kb) + 0.25 * std::sin (ph) * (0.5 + 0.5 * std::sin (t * 3)));
            b.setSample (0, i, v); b.setSample (1, i, v);
        }
    };
    if (argc > 1 && juce::String (argv[1]) == "snap")
    {
        Processor p; p.setPlayConfigDetails (2, 2, sr, B); p.prepareToPlay (sr, B);
        if (auto* e = std::getenv ("JPRESET")) p.loadPreset (std::atoi (e));
        if (auto* m = std::getenv ("JMIX")) { auto* r = p.apvts.getParameter ("mix"); r->setValueNotifyingHost (r->convertTo0to1 ((float) std::atof (m))); }
        AlleyEditor ed (p); ed.setSize (AlleyEditor::W, AlleyEditor::H);
        juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double ph = 0;
        for (int k = 0; k < 300; ++k) { beat (b, ph, k * B); p.processBlock (b, m); if (k % 4 == 0) for (int t = 0; t < 1; ++t) { } }
        for (int k = 0; k < 40; ++k) ed.timerCallback();
        if (std::getenv ("JBROWSE")) { ed.browser.open(); ed.browser.finishBoot(); }
        if (auto* f = std::getenv ("JFOCUS")) ed.select (std::atoi (f));
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, std::getenv ("JX2") ? 2.0f : 1.0f);
        juce::File f (argc > 2 ? argv[2] : "/tmp/alley.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        return 0;
    }
    int fails = 0;
    {   // nome, stato, preset condivisi
        Processor p; const bool ok = p.getName() == "Jackpot Cybernet Studio Comp" && p.getNumPrograms() > 10;
        std::printf ("nome %s, %d preset %s\n", p.getName().toRawUTF8(), p.getNumPrograms(), ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    {   // ogni preset suona senza NaN e l'editor si apre e si aggiorna
        for (int i = 0; i < 4; ++i)
        {
            Processor p; p.setPlayConfigDetails (2, 2, sr, B); p.prepareToPlay (sr, B); p.loadPreset (i * 7 % p.getNumPrograms());
            AlleyEditor ed (p); ed.setSize (AlleyEditor::W, AlleyEditor::H);
            juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double ph = 0; bool nan = false;
            for (int k = 0; k < 200; ++k) { beat (b, ph, k * B); p.processBlock (b, m); for (int q = 0; q < B; ++q) nan |= ! std::isfinite (b.getSample (0, q)); if (k % 3 == 0) ed.timerCallback(); }
            for (int s = 0; s < kStages; ++s) { ed.select (s); ed.timerCallback(); }
            juce::Image im (juce::Image::ARGB, 1240 * 2, 800 * 2, true);
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            for (int r = 0; r < 10; ++r) { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); ed.paintEntireComponent (g, true); }
            const double ms = (juce::Time::getMillisecondCounterHiRes() - t0) / 10;
            std::printf ("%-28s nan %d  ridisegno (retina) %.1f ms %s\n", p.getProgramName (p.getCurrentProgram()).toRawUTF8(), (int) nan, ms, ! nan ? "OK" : "ERRORE"); if (nan) ++fails;
        }
    }
    std::printf (fails == 0 ? "TUTTO OK\n" : "ERRORI: %d\n", fails);
    return fails;
}
