#include "../Source/HackProcessor.h"
#include "../Source/HackEditor.h"
#include <cstdio>
#include <juce_audio_formats/juce_audio_formats.h>
using namespace jhack;

static void voice (juce::AudioBuffer<float>& b, double sr, double& ph, int off)
{   // voce finta: sillabe con vocali e pause
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = (off + i) / sr, syl = std::fmod (t, 0.5), env = syl < 0.35 ? std::sin (juce::MathConstants<double>::pi * syl / 0.35) : 0.0;
        ph += 2 * juce::MathConstants<double>::pi * (180 + 20 * std::sin (t * 3)) / sr;
        const float v = (float) (0.35 * env * (std::sin (ph) + 0.5 * std::sin (2 * ph) + 0.25 * std::sin (3 * ph)));
        b.setSample (0, i, v); b.setSample (1, i, v);
    }
}
static int onlyT = -1;
static void phrases (juce::AudioBuffer<float>& b, double sr, double& ph, int off)
{   // frasi da 1.6 s e pause da 0.9 s
    voice (b, sr, ph, off);
    for (int i = 0; i < b.getNumSamples(); ++i) { const double t = std::fmod ((off + i) / sr, 2.5); if (t > 1.6) { b.setSample (0, i, 0); b.setSample (1, i, 0); } }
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
        juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double ph = 0;
        for (int k = 0; k < 40; ++k) { voice (b, sr, ph, k * B); p.processBlock (b, m); }
        for (int k = 0; k < 30; ++k) { voice (b, sr, ph, k * B); p.processBlock (b, m); ed.timerCallback(); }
        ed.log ("exploit stutter su nodo 0x0C ... accesso ok"); ed.typed = 99; ed.brush = 3;
        if (std::getenv ("JBROWSE")) { ed.browser.open(); ed.browser.finishBoot(); }
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, std::getenv ("JX2") ? 2.0f : 1.0f);
        juce::File f (argc > 2 ? argv[2] : "/tmp/hack.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snap %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    if (mode == "wav")
    {   // ascolto: ogni preset su 4 secondi di voce finta
        juce::WavAudioFormat wf;
        for (int i = 1; i < (int) presets().size(); ++i)
        {
            Processor p; p.prepareToPlay (sr, B); p.loadPreset (i);
            juce::File f ("/tmp/hack_" + juce::String (i) + ".wav"); f.deleteFile();
            std::unique_ptr<juce::AudioFormatWriter> w (wf.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
            juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double ph = 0;
            for (int k = 0; k < (int) (4 * sr / B); ++k) { voice (b, sr, ph, k * B); p.processBlock (b, m); w->writeFromAudioSampleBuffer (b, 0, B); }
        }
        return 0;
    }
    int fails = 0;
    {   // partenza neutra: identico, campione per campione
        Processor p; p.prepareToPlay (sr, B); juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double ph = 0, err = 0;
        for (int k = 0; k < 60; ++k) { voice (b, sr, ph, k * B); juce::AudioBuffer<float> in; in.makeCopyOf (b); p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < B; ++i) err = std::max (err, (double) std::abs (b.getSample (c, i) - in.getSample (c, i))); }
        std::printf ("neutro: differenza max %.2g, latenza %d %s\n", err, p.getLatencySamples(), err < 1e-9 && p.getLatencySamples() == 0 ? "OK" : "ERRORE"); if (err >= 1e-9) ++fails;
    }
    for (int i = 1; i < (int) presets().size(); ++i)
    {   // ogni preset: niente NaN, niente clip, volume simile all'ingresso
        Processor p; p.prepareToPlay (sr, B); p.loadPreset (i);
        juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double ph = 0, ein = 0, eout = 0; float pk = 0; bool nan = false;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < 400; ++k)
        {
            voice (b, sr, ph, k * B); for (int q = 0; q < B; ++q) ein += b.getSample (0, q) * b.getSample (0, q);
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int q = 0; q < B; ++q) { const float v = b.getSample (c, q); if (! std::isfinite (v)) nan = true; if (k > 10) { pk = std::max (pk, std::abs (v)); eout += 0.5 * v * v; } }
        }
        const double cpu = (juce::Time::getMillisecondCounterHiRes() - t0) / (400.0 * B / sr * 1000.0) * 100.0;
        const double gain = 10 * std::log10 (eout / ein);
        const bool ok = ! nan && pk < 1.0f && gain > -8 && gain < 2;
        std::printf ("%-22s livello %+5.1f dB picco %.2f CPU %.1f%% %s\n", p.getProgramName (i).toRawUTF8(), gain, pk, cpu, ok ? "OK" : "ERRORE");
        if (! ok) ++fails;
    }
    {   // salti: ogni exploit ai bordi dei nodi non deve fare click (dissolvenze), a varie frequenze e blocchi casuali
        for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            auto run = [&] (int preset, double& jump)
            {
                Processor p; p.prepareToPlay (rate, 2048); p.loadPreset (0);
                if (preset >= 100) { for (int i = 0; i < 16; ++i) p.setP ("s" + juce::String (i), (float) (i % 2 ? preset - 100 : 0)); }
                else if (preset) { const int pat[16] = { 1, 1, 0, 2, 3, 3, 5, 0, 6, 7, 8, 8, 2, 3, 1, 6 };
                    for (int i = 0; i < 16; ++i) p.setP ("s" + juce::String (i), (float) pat[i]); }
                juce::AudioBuffer<float> b (2, 2048); juce::MidiBuffer m; double ph = 0; float prev = 0; jump = 0; juce::Random r (5); int pos = 0;
                for (int k = 0; k < 400; ++k)
                {
                    const int n = 1 + r.nextInt (2047); b.setSize (2, n, false, false, true);
                    for (int q = 0; q < n; ++q) { const double tt = (pos + q) / rate; ph += juce::MathConstants<double>::twoPi * 220.0 / rate; const float v = (float) (0.4 * std::sin (ph) * (0.6 + 0.4 * std::sin (tt * 5))); b.setSample (0, q, v); b.setSample (1, q, v); }
                    pos += n; p.processBlock (b, m);
                    for (int q = 0; q < n; ++q) { const float v = b.getSample (0, q); if (! std::isfinite (v)) jump = 99; jump = std::max (jump, (double) std::abs (v - prev)); prev = v; }
                }
            };
            double dry = 0, wild = 0; run (0, dry); run (14, wild);
            if (std::getenv ("JONLY")) for (int e = 1; e < 9; ++e) { double j = 0; run (100 + e, j); std::printf ("  %s: %.4f\n", exploitName (e), j); }
            const bool ok = wild < dry * 3.0 + 0.01;
            std::printf ("click %6.0f Hz: salto max %.4f (dritto %.4f) %s\n", rate, wild, dry, ok ? "OK" : "ERRORE"); if (! ok) ++fails;
        }
    }
    {   // brute force: densita' rispettata e pattern salvabile
        Processor p; p.prepareToPlay (sr, B); p.setP ("density", 0.4f); int tot = 0;
        for (int k = 0; k < 50; ++k) { p.bruteForce(); for (int i = 0; i < kSteps; ++i) tot += juce::roundToInt (p.value ("s" + juce::String (i))) != 0; }
        const double avg = tot / 50.0; const bool ok = avg > 3 && avg < 11 && p.tempName.startsWith ("BRUTE FORCE");
        std::printf ("brute force: in media %.1f nodi violati su 16 %s\n", avg, ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    {   // stato
        Processor p; p.prepareToPlay (sr, B); p.loadPreset (5);
        juce::MemoryBlock mb; p.getStateInformation (mb); Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = q.preset == 5 && std::abs (q.value ("s8") - p.value ("s8")) < 0.01f && std::abs (q.value ("s15") - p.value ("s15")) < 0.01f;
        std::printf ("stato ripristinato %s\n", ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    }
    std::printf (fails == 0 ? "TUTTO OK\n" : "ERRORI: %d\n", fails);
    return fails;
}
