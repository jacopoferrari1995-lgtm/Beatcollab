#include "../Source/AlProcessor.h"
#include "../Source/AlEditor.h"
using namespace alc;
struct PH : juce::AudioPlayHead
{
    double ppq = 0, bpm = 140;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (true); p.setPpqPosition (ppq); p.setBpm (bpm); return p; }
};
static void fill (juce::AudioBuffer<float>& b, juce::int64 off, double sr)
{   // batteria + accordo finti
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = (off + i) / sr, beat = t * 140 / 60, ib = std::fmod (beat, 1.0) * 60 / 140;
        const float k = (float) (std::exp (-ib * 20) * std::sin (2 * 3.14159 * 60 * ib)) * 0.6f;
        const float ch = 0.08f * (float) (std::sin (2 * 3.14159 * 220 * t) + std::sin (2 * 3.14159 * 261.6 * t) + std::sin (2 * 3.14159 * 329.6 * t));
        b.setSample (0, i, k + ch); b.setSample (1, i, k * 0.9f + ch);
    }
}
static float runFor (Processor& p, PH& ph, double sr, int B, double secs, bool& bad)
{
    juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double e = 0; long n = 0;
    const int blocks = (int) (secs * sr / B);
    for (int k = 0; k < blocks; ++k)
    {
        fill (b, (juce::int64) k * B, sr); ph.ppq = (double) k * B / sr * 140 / 60; p.processBlock (b, m);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < B; ++i) { const float x = b.getSample (c, i); if (! std::isfinite (x) || std::abs (x) > 8) bad = true; if (k > blocks / 2) { e += x * x; ++n; } }
        if (k % 10 == 0) p.timerCallbackForTest();
    }
    return (float) (10 * std::log10 (e / juce::jmax (1L, n) + 1e-12));
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gi;
    const double sr = 48000; const int B = 512;
    std::printf ("elementi: %d, preset: %d\n", (int) mods().size() - 1, (int) presets().size());
    // ogni preset: nomi degli elementi e dei comandi validi
    int miss = 0;
    for (auto& pr : presets())
    {
        for (auto& s : pr.slots) { const int t = findMod (s.id); if (t < 0) { std::printf ("!! %s: elemento %s\n", pr.name, s.id); ++miss; continue; } for (auto& kv : s.p) if (paramIndex (t, juce::String::fromUTF8 (kv.first)) < 0) { std::printf ("!! %s: %s.%s\n", pr.name, s.id, kv.first); ++miss; } }
        for (auto& m : pr.macros) for (auto& L : m.links) { if (L.slot >= (int) pr.slots.size()) { std::printf ("!! %s: macro slot %d\n", pr.name, L.slot); ++miss; continue; } const int t = findMod (pr.slots[(size_t) L.slot].id); if (juce::String (L.label) != "MIX" && paramIndex (t, juce::String::fromUTF8 (L.label)) < 0) { std::printf ("!! %s: macro %s.%s\n", pr.name, pr.slots[(size_t) L.slot].id, L.label); ++miss; } }
    }
    std::printf ("nomi mancanti: %d\n", miss);
    {   // MIX e manopole vanno dove li porti, anche se li guida una macro; i preset partono come sono scritti
        Processor p; int stuck = 0, tot = 0, off = 0; juce::Random r (3); for (int i = 0; i < (int) presets().size(); ++i)
        {
            const auto& pr = presets()[(size_t) i]; p.loadPreset (i); for (int k = 0; k < (int) pr.slots.size(); ++k) { const int t = p.slots[k].type.load(); if (t <= 0) continue; const float want = pr.slots[(size_t) k].mix >= 0 ? pr.slots[(size_t) k].mix : mod (t).defMix; if (std::abs (p.effective (k, -1) - want) > 0.01f) { ++off; std::printf ("!! %s: carta %d mix %.2f invece di %.2f\n", pr.name, k + 1, p.effective (k, -1), want); }
                for (int q = -1; q < (int) visibleParams (t).size(); ++q) for (int z = 0; z < 5; ++z) { const int pi = q < 0 ? -1 : visibleParams (t)[(size_t) q]; const float x = z == 0 ? 0.0f : z == 1 ? 1.0f : r.nextFloat(); p.setEff (k, pi, x); ++tot; if (std::abs (p.effective (k, pi) - x) > 0.004f) { if (++stuck < 5) std::printf ("!! %s carta %d comando %d: chiesto %.3f, sta a %.3f\n", pr.name, k + 1, pi, x, p.effective (k, pi)); } } }
        }
        std::printf ("comandi trascinati: %d, bloccati %d; preset che partono diversi da come sono scritti: %d\n", tot, stuck, off);
    }
    // ogni elemento da solo: niente NaN, livello sensato, macro a fondo corsa
    Processor p; PH ph; p.setPlayHead (&ph); p.prepareToPlay (sr, B);
    bool dry = false; const float ref = runFor (p, ph, sr, B, 1.0, dry);
    std::printf ("pulito: %.1f dB\n", ref);
    for (int t = 1; t < (int) mods().size(); ++t)
    {
        p.initChain(); p.setModule (0, t); if (mod (t).send) p.slots[0].mix = 0.5f;
        bool bad = false; const auto t0 = juce::Time::getMillisecondCounterHiRes(); const float l = runFor (p, ph, sr, B, 3.0, bad); const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        p.randomizeSlot (0); bool bad2 = false; const float l2 = runFor (p, ph, sr, B, 2.0, bad2);
        std::printf ("%-16s %+6.1f dB  dado %+6.1f  cpu %4.1f%%  lat %d %s\n", mod (t).name.toRawUTF8(), l - ref, l2 - ref, ms / 30.0, p.latencyNow, bad || bad2 ? "!! NaN/esplode" : "");
    }
    // ogni preset con le macro a 0 e a 1
    int badP = 0;
    for (int i = 0; i < (int) presets().size(); ++i)
    {
        p.loadPreset (i); bool bad = false; const float a = runFor (p, ph, sr, B, 1.5, bad);
        for (int m = 0; m < kMacros; ++m) p.apvts.getParameter ("m" + juce::String (m + 1))->setValueNotifyingHost (1.0f);
        const float b = runFor (p, ph, sr, B, 1.5, bad);
        for (int m = 0; m < kMacros; ++m) p.apvts.getParameter ("m" + juce::String (m + 1))->setValueNotifyingHost (0.0f);
        if (bad || a - ref > 9 || b - ref > 12 || a - ref < -30) { std::printf ("?? %-26s macro0 %+5.1f macro1 %+5.1f %s\n", presets()[(size_t) i].name, a - ref, b - ref, bad ? "NaN" : ""); ++badP; }
    }
    std::printf ("preset da guardare: %d\n", badP);
    // dado, parallelo, spostamento, stato
    for (int i = 0; i < 20; ++i) { p.randomChain(); bool bad = false; const float l = runFor (p, ph, sr, B, 1.0, bad); if (bad || l - ref > 12) std::printf ("?? dado %d: %+.1f %s\n", i, l - ref, bad ? "NaN" : ""); }
    {   // CAOS al massimo su ogni elemento di un preset: niente esplosioni
        p.loadPreset (1); for (int k = 0; k < kSlots; ++k) p.slots[k].chaos = 1.0f; bool bad = false; const float l = runFor (p, ph, sr, B, 3.0, bad); std::printf ("caos 100%%: %+.1f dB %s\n", l - ref, bad ? "NaN" : "");
        std::printf ("preset utente: %d\n", (int) p.saveUserPreset ("prova test")); p.initChain(); auto f = Processor::userDir().getChildFile ("prova test.alch"); p.loadUserPreset (f); std::printf ("ricaricato: %s, primo %s, caos %.1f\n", p.presetName.toRawUTF8(), mod (p.slots[0].type.load()).name.toRawUTF8(), p.slots[0].chaos.load()); f.deleteFile();
        std::printf ("catene rapide: %d\n", (int) Processor::quickChains().size());
    }
    p.loadPreset (5); p.moveSlot (0, 2); { juce::MemoryBlock mb; p.getStateInformation (mb); Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); std::printf ("stato: %s -> %s, primo %s, legami m1 %d\n", p.presetName.toRawUTF8(), q.presetName.toRawUTF8(), mod (q.slots[0].type.load()).name.toRawUTF8(), q.macros[0].n); }
    {   // INIT: uscita identica all'ingresso
        p.initChain(); juce::AudioBuffer<float> b (2, B), c (2, B); juce::MidiBuffer m; fill (b, 0, sr); c.makeCopyOf (b); p.processBlock (b, m); p.processBlock (b, m); fill (b, 0, sr); c.makeCopyOf (b); p.processBlock (b, m);
        float d = 0; for (int i = 0; i < B; ++i) d = juce::jmax (d, std::abs (b.getSample (0, i) - c.getSample (0, i))); std::printf ("INIT trasparente: diff %.6f\n", d);
    }
    if (argc > 1)
    {
        p.loadPreset (juce::jmax (0, std::atoi (argv[2] ? argv[2] : "1"))); bool bad = false; runFor (p, ph, sr, B, 1.0, bad);
        Editor ed (p); ed.setSize (Editor::W, Editor::H); ed.sel = 1; p.scopeSlot = 1; runFor (p, ph, sr, B, 0.3, bad);
        if (std::getenv ("JBROWSER")) { ed.showBrowser = true; ed.browserFor = 3; ed.browserCat = 2; } p.slots[1].chaos = 0.5f; runFor (p, ph, sr, B, 0.5, bad);
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        juce::File f (argv[1]); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    p.setPlayHead (nullptr);
    return 0;
}
