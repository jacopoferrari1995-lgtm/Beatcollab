#include "../Source/OcProcessor.h"
#include "../Source/OcEditor.h"
#include <cstdio>
#include <set>
using namespace joc;
static bool bad (const juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return true; return false; }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String mode = argc > 1 ? argv[1] : "test";
    const double sr = 48000; const int B = 512; int fails = 0;
    Processor p; p.prepareToPlay (sr, B);
    if (mode == "snap")
    {
        p.runInternal = true; juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m;
        if (auto* e = std::getenv ("JIMPL")) p.forma[0] = EV_IMPL;
        for (int k = 0; k < std::atoi (std::getenv ("JBLOCKS") ? std::getenv ("JBLOCKS") : "70"); ++k) { b.clear(); m.clear(); p.processBlock (b, m); }
        Editor ed (p); ed.setSize (Editor::W, Editor::H);
        if (auto* e = std::getenv ("JPANEL")) ed.openPanel (std::atoi (e));
        for (int k = 0; k < 6; ++k) ed.timerCallback();
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, std::getenv ("JX2") ? 2.0f : 1.0f);
        juce::File f (argc > 2 ? argv[2] : "/tmp/oc.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
        std::printf ("snap %s\n", f.getFullPathName().toRawUTF8()); return 0;
    }
    // 1) ogni suono cyber di ogni famiglia si genera e non e' vuoto
    for (int t = 0; t < T_ACID; ++t) for (int v = 0; v < variantCount (t); ++v)
    {
        CyDesc d = defaultDesc (t); d.variant = v; auto s = makeCyber (d);
        float pk = s->buf.getMagnitude (0, s->buf.getNumSamples());
        if (! (pk > 0.05f && pk <= 1.0f) || bad (s->buf)) { std::printf ("suono %s %s: picco %.3f ERRORE\n", trackName (t), variantName (t, v), pk); ++fails; }
    }
    std::printf ("suoni cyber: %s\n", fails ? "ERRORE" : "OK");
    // 2) 8 battute con il sequencer interno, con forma (velocita' + implosione -> esplosione) e glitch
    p.runInternal = true; p.forma[1] = EV_GLITCH; p.forma[2] = EV_SPAZIO; p.forma[5] = EV_FILL;
    juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; double rms = 0; int notes = 0, offs = 0; float pk = 0; int blocks = (int) (sr * 60.0 / 140.0 * 4 * 8 / B) + 10;
    bool sawImpl = false, sawExpl = false, sawGlitch = false;
    for (int k = 0; k < blocks; ++k)
    {
        b.clear(); m.clear(); p.processBlock (b, m);
        if (bad (b)) { std::printf ("NaN al blocco %d\n", k); ++fails; break; }
        rms += b.getRMSLevel (0, 0, B); pk = juce::jmax (pk, b.getMagnitude (0, B));
        for (const auto x : m) { if (x.getMessage().isNoteOn()) ++notes; if (x.getMessage().isNoteOff()) ++offs; }
        sawImpl |= p.uiImpl.load() > 0.5f; sawExpl |= p.uiExpl.load() > 0.5f; sawGlitch |= p.uiGlitch.load() > 0;
    }
    rms /= blocks;
    const bool ok = rms > 0.01 && pk < 1.0f && notes > 50 && offs > 40;
    std::printf ("8 battute: rms %.3f picco %.3f, note MIDI %d (off %d) %s\n", rms, pk, notes, offs, ok ? "OK" : "ERRORE"); if (! ok) ++fails;
    std::printf ("forma: implosione %s, esplosione %s, glitch %s\n", sawImpl ? "OK" : "ERRORE", sawExpl ? "OK" : "ERRORE", sawGlitch ? "OK" : "ERRORE"); if (! (sawImpl && sawExpl && sawGlitch)) ++fails;
    // 3) eventi dal vivo
    p.live[EV_VEL] = true; p.live[EV_GLITCH] = true; for (int k = 0; k < 40; ++k) { b.clear(); m.clear(); p.processBlock (b, m); if (bad (b)) { ++fails; break; } }
    p.live[EV_VEL] = false; p.live[EV_GLITCH] = false; p.live[EV_IMPL] = true; for (int k = 0; k < 80; ++k) { b.clear(); m.clear(); p.processBlock (b, m); }
    p.live[EV_IMPL] = false; bool ex = false; for (int k = 0; k < 20; ++k) { b.clear(); m.clear(); p.processBlock (b, m); ex |= p.uiExpl.load() > 0.5f; if (bad (b)) { ++fails; break; } }
    std::printf ("dal vivo: implodi e lascia -> esplosione %s\n", ex ? "OK" : "ERRORE"); if (! ex) ++fails;
    // 4) dado e kit casuale con lucchetti
    p.locks[T_KICK] = true; const auto before = p.getStep (p.slot(), T_KICK, 0).on; const auto kd = descToString (p.desc[T_KICK]);
    for (int k = 0; k < 10; ++k) { p.dice(); p.randomKit(); p.mutate(); }
    const bool lk = descToString (p.desc[T_KICK]) == kd && p.getStep (p.slot(), T_KICK, 0).on == before;
    std::printf ("lucchetti: %s\n", lk ? "OK" : "ERRORE"); if (! lk) ++fails;
    // 5) le note dell'acido restano nella scala
    {
        bool inScale = true; const int key = 9; const auto& st = scaleSteps (0);
        for (int d = 0; d < 15; ++d) { const int semi = degreeSemis (0, d) % 12; if (std::find (st.begin(), st.end(), semi) == st.end()) inScale = false; }
        std::printf ("acido nella scala: %s\n", inScale ? "OK" : "ERRORE"); if (! inScale) ++fails; (void) key;
    }
    // 5b) il dado cambia genere e mood; stop vero
    { std::set<int> gs, ms; for (int k = 0; k < 40; ++k) { p.dice(); gs.insert (juce::roundToInt (p.value ("genre"))); ms.insert (juce::roundToInt (p.value ("mood"))); }
      const bool ok2 = gs.size() >= 12 && ms.size() >= 5; std::printf ("dado: %d generi, %d mood %s\n", (int) gs.size(), (int) ms.size(), ok2 ? "OK" : "ERRORE"); if (! ok2) ++fails;
      p.genreLock = true; const int g0 = juce::roundToInt (p.value ("genre")); for (int k = 0; k < 10; ++k) p.dice(); const bool ok3 = juce::roundToInt (p.value ("genre")) == g0; p.genreLock = false;
      std::printf ("genere bloccato: %s\n", ok3 ? "OK" : "ERRORE"); if (! ok3) ++fails; }
    { p.togglePlay(); juce::AudioBuffer<float> bb (2, B); juce::MidiBuffer mm; int on = 0; float tail = 0;
      for (int k = 0; k < 400; ++k) { bb.clear(); mm.clear(); p.processBlock (bb, mm); for (const auto x : mm) if (x.getMessage().isNoteOn()) ++on; if (k > 300) tail = juce::jmax (tail, bb.getMagnitude (0, B)); }
      const bool ok4 = ! p.runInternal.load() && p.uiG.load() < 0 && on == 0 && tail < 0.001f;
      std::printf ("stop: note dopo lo stop %d, coda %.4f %s\n", on, tail, ok4 ? "OK" : "ERRORE"); if (! ok4) ++fails; }
    // 6) stato: salva e ricarica
    { juce::MemoryBlock mb; p.getStateInformation (mb); Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
      bool same = true; for (int t = 0; t < kTracks; ++t) for (int s = 0; s < kSteps; ++s) if (q.getStep (0, t, s).on != p.getStep (0, t, s).on) same = false;
      std::printf ("stato: %s\n", same ? "OK" : "ERRORE"); if (! same) ++fails; }
    std::printf (fails ? "ERRORI: %d\n" : "TUTTO OK\n", fails);
    return fails ? 1 : 0;
}
