#include "../Source/SirenProcessor.h"
#include "../Source/SirenEditor.h"
#include <cstdio>
#include <juce_audio_formats/juce_audio_formats.h>
using namespace jsir;

static void runFor (Processor& p, juce::AudioBuffer<float>& b, int blocks, std::function<void (int)> each = {})
{
    juce::MidiBuffer m;
    for (int k = 0; k < blocks; ++k) { m.clear(); p.processBlock (b, m); if (each) each (k); }
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String mode = argc > 1 ? argv[1] : "test";
    const double sr = 48000; const int B = 512;
    if (mode == "snap")
    {
        Processor p; p.prepareToPlay (sr, B);
        if (auto* e = std::getenv ("JPRESET")) p.loadPreset (std::atoi (e));
        Editor ed (p); ed.setSize (Editor::W, Editor::H);
        juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0); p.processBlock (b, m);
        runFor (p, b, (int) (2.6 * sr / B));
        ed.timerCallback(); ed.spin = 0.8f;
        if (std::getenv ("JBROWSE")) { ed.browser.open(); ed.browser.finishBoot(); }
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, std::getenv ("JX2") ? 2.0f : 1.0f);
        juce::File f (argc > 2 ? argv[2] : "/tmp/siren.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        return 0;
    }
    if (mode == "wav")
    {
        juce::WavAudioFormat wf;
        for (int i = 1; i < (int) presets().size(); ++i)
        {
            Processor p; p.prepareToPlay (sr, B); p.loadPreset (i);
            juce::File f ("/tmp/siren_" + juce::String (i) + ".wav"); f.deleteFile();
            std::unique_ptr<juce::AudioFormatWriter> w (wf.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
            juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0); p.processBlock (b, m); w->writeFromAudioSampleBuffer (b, 0, B);
            runFor (p, b, (int) (10 * sr / B), [&] (int) { w->writeFromAudioSampleBuffer (b, 0, B); });
        }
        return 0;
    }
    int fails = 0;
    {   // partenza: senza note e' silenzio
        Processor p; p.prepareToPlay (sr, B); juce::AudioBuffer<float> b (2, B); float pk = 0;
        runFor (p, b, 100, [&] (int) { pk = std::max (pk, b.getMagnitude (0, B)); });
        std::printf ("senza note: picco %.2g %s\n", pk, pk == 0 ? "OK" : "ERRORE"); if (pk != 0) ++fails;
    }
    for (int i = 0; i < (int) presets().size(); ++i)
    {   // ogni preset: suona, niente NaN, niente clip, finisce
        Processor p; p.prepareToPlay (sr, B); p.loadPreset (i);
        const double T = lenBeats (juce::roundToInt (p.value ("len"))) * 60.0 / 120.0;
        juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, 1.0f), 0); p.processBlock (b, m);
        float pk = 0; bool nan = false; double e = 0, tail = 0; const int total = (int) ((T + 12) * sr / B);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        runFor (p, b, total, [&] (int k) { for (int c = 0; c < 2; ++c) for (int q = 0; q < B; ++q) { const float v = b.getSample (c, q); nan |= ! std::isfinite (v); pk = std::max (pk, std::abs (v)); e += v * v; } if (k > total - 20) tail = std::max (tail, (double) b.getMagnitude (0, B)); });
        const double cpu = (juce::Time::getMillisecondCounterHiRes() - t0) / (total * B / sr * 1000.0) * 100.0;
        const bool ok = ! nan && pk < 1.25f && pk > 0.1f && tail < 1e-3;
        std::printf ("%-18s %5.1f s  picco %.2f  coda %.5f  CPU %.1f%% %s\n", p.getProgramName (i).toRawUTF8(), T, pk, tail, cpu, ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    {   // il riser finisce in tempo: forte prima della fine, zitto subito dopo (senza eco e stanza)
        Processor p; p.prepareToPlay (sr, B); p.setP ("type", 0); p.setP ("len", 1); p.setP ("space", 0); p.setP ("echo", 0);
        juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0); p.processBlock (b, m);
        const double T = 2.0; double before = 0, after = 0; int k0 = 1;
        runFor (p, b, (int) (3 * sr / B), [&] (int k) { const double t = (k + k0) * B / sr; const double v = b.getRMSLevel (0, 0, B); if (t > T - 0.15 && t < T - 0.02) before = std::max (before, v); if (t > T + 0.06 && t < T + 0.5) after = std::max (after, v); });
        const bool ok = before > 0.05 && after < 0.002;
        std::printf ("riser a tempo: prima della fine %.3f, dopo %.5f %s\n", before, after, ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    {   // intonazione: il drop 808 finisce sulla nota giusta (do 48 - 12 = do 36 = 65.4 Hz)
        Processor p; p.prepareToPlay (sr, B); p.setP ("type", 7); p.setP ("len", 1); p.setP ("range", 12); p.setP ("drive", 0); p.setP ("space", 0); p.setP ("echo", 0); p.setP ("width", 0);
        juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, 1.0f), 0); p.processBlock (b, m);
        std::vector<float> rec; runFor (p, b, (int) (2.0 * sr / B), [&] (int) { for (int q = 0; q < B; ++q) rec.push_back (b.getSample (0, q)); });
        int zc = 0; const size_t a = (size_t) (1.80 * sr), z = (size_t) (1.90 * sr); for (size_t i = a + 1; i < z; ++i) if (rec[i - 1] < 0 && rec[i] >= 0) ++zc;
        const double f = zc / 0.10; const bool ok = std::abs (f - 65.4) < 6;
        std::printf ("drop 808: alla fine %.1f Hz (atteso ~65 Hz) %s\n", f, ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    {   // tante note di fila, blocchi casuali: niente NaN, niente esplosioni, niente salti quando una voce si chiude
        Processor p; p.prepareToPlay (sr, 2048); p.loadPreset (17); p.setP ("space", 0); p.setP ("echo", 0);
        juce::AudioBuffer<float> b (2, 2048); juce::MidiBuffer m; juce::Random r (4); float pk = 0, jump = 0, prev = 0; bool nan = false;
        for (int k = 0; k < 400; ++k)
        {
            const int n = 1 + r.nextInt (2047); b.setSize (2, n, false, false, true); m.clear();
            if (k % 9 == 0) m.addEvent (juce::MidiMessage::noteOn (1, 36 + r.nextInt (24), 1.0f), r.nextInt (n));
            p.processBlock (b, m);
            for (int q = 0; q < n; ++q) { const float v = b.getSample (0, q); nan |= ! std::isfinite (v); pk = std::max (pk, std::abs (v)); jump = std::max (jump, std::abs (v - prev)); prev = v; }
        }
        const bool ok = ! nan && pk < 1.4f && jump < 0.5f;
        std::printf ("note a raffica: picco %.2f, salto max %.3f %s\n", pk, jump, ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    {   // stato
        Processor p; p.prepareToPlay (sr, B); p.loadPreset (5);
        juce::MemoryBlock mb; p.getStateInformation (mb); Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = q.preset == 5 && std::abs (q.value ("type") - p.value ("type")) < 0.01f && std::abs (q.value ("len") - p.value ("len")) < 0.01f;
        std::printf ("stato ripristinato %s\n", ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    std::printf (fails == 0 ? "TUTTO OK\n" : "ERRORI: %d\n", fails);
    return fails;
}
