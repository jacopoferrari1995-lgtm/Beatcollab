#include <set>
#include "../Source/DnaProcessor.h"
#include "../Source/DnaEditor.h"
using namespace dna;
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gi;
    const double sr = 44100, bpm = 90; const double spb = 60 / bpm; const int n = (int) (16 * spb * sr);
    juce::AudioBuffer<float> b (2, n); b.clear();
    // 4 battute: La minore, Fa, Do, Sol (accordi); cassa su 1 e 3, rullante su 2 e 4, hi-hat sugli ottavi
    const int chords[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 48, 52, 55 }, { 55, 59, 62 } };
    juce::Random r (3);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr, beat = t / spb; const int bar = (int) (beat / 4) % 4; const double inBeat = std::fmod (beat, 1.0) * spb, in8 = std::fmod (beat * 2, 1.0) * spb / 2;
        float x = 0;
        for (int k = 0; k < 3; ++k) x += 0.08f * (float) std::sin (2 * 3.14159 * 440 * std::pow (2.0, (chords[bar][k] - 69) / 12.0) * t);
        const int bi = (int) beat % 4;
        if (bi == 0 || bi == 2) x += 0.7f * (float) (std::exp (-inBeat * 18) * std::sin (2 * 3.14159 * (50 + 80 * std::exp (-inBeat * 30)) * inBeat));
        if (bi == 1 || bi == 3) x += 0.4f * (float) std::exp (-inBeat * 25) * (r.nextFloat() * 2 - 1);
        x += 0.08f * (float) std::exp (-in8 * 80) * (r.nextFloat() * 2 - 1);
        b.setSample (0, i, x); b.setSample (1, i, x);
    }
    Processor p; p.prepareToPlay (48000, 512);
    p.loadBuffer (std::move (b), sr, "Test Loop");
    for (int i = 0; i < 500 && (p.busy.load() || p.analysis() == nullptr); ++i) juce::Thread::sleep (20);
    p.rechop();
    auto a = p.analysis();
    std::printf ("durata %.2f s, BPM %.2f (grezzo %.2f, loop %d da %d battiti), tonalita' %s %s conf %.2f\n", a->dur, a->bpm, a->bpmRaw, (int) a->loopFit, a->beats, pcName (a->key), a->minor ? "minore" : "maggiore", a->keyConf);
    for (size_t i = 0; i < a->onsets.size() && i < 12; ++i) std::printf ("  colpo %.2f beat forza %.2f\n", a->onsetSmp[i] / sr / spb, a->onsetStr[i]);
    std::printf ("colpi %d, cambi d'armonia %d:", (int) a->onsets.size(), (int) a->changes.size()); for (int c : a->changes) std::printf (" %.2fs", a->fSec (c)); std::printf ("\n");
    for (int m = 0; m < kModes; ++m)
    {
        p.setV ("chop", (float) m); p.rechop(); auto k = p.kit();
        std::printf ("%-11s %2d slice:", modeName (m), (int) k->starts.size()); for (int s : k->starts) std::printf (" %.2f", s / sr / spb); std::printf ("  (in battiti)\n");
    }
    if (argc > 1 && juce::String (argv[1]) == "idea")
    {
        int bad = 0; auto ok = [&bad] (bool c, const juce::String& t) { std::printf ("%s %s\n", c ? "ok  " : "NO  ", t.toRawUTF8()); bad += ! c; }; p.setV ("chop", 0); auto k = p.kit(); auto I = p.idea(); ok (I != nullptr && I->n == 32 && I->div == 2, "loop di 16 battiti = " + juce::String (I ? I->n : 0) + " pezzi");
        auto rd = [&] (const juce::File& f) { juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r (w.createReaderFor (new juce::FileInputStream (f), true)); juce::AudioBuffer<float> x (2, (int) r->lengthInSamples); r->read (&x, 0, x.getNumSamples(), 0, true, true); return x; };
        { auto f = p.writeLoop(); auto x = rd (f); f.deleteFile(); double e = 0; for (int i = 100; i < x.getNumSamples() - 300; ++i) e = juce::jmax (e, (double) std::abs (x.getSample (0, i) - k->audio.getSample (0, i))); ok (e < 1e-4 && std::abs (x.getNumSamples() - 16 * spb * sr) < 2, "nell'ordine giusto = originale (" + juce::String (e, 6) + "), durata " + juce::String (x.getNumSamples() / sr / spb, 4) + " battiti"); }
        for (int st = 0; st < 3; ++st) { p.setV ("istyle", (float) st); for (float am : { 0.2f, 0.5f, 1.0f }) { p.setV ("iamt", am); double ch = 0, onGrid = 0, cnt = 0, eb = 0; float pk = 0, jump = 0; std::set<juce::String> uniq; for (int q = 0; q < 25; ++q) { p.newIdea(); I = p.idea(); ch += I->changed(); uniq.insert (ideaText (*I)); for (int i = 0; i < I->n; ++i) if (I->t[(size_t) i].src != i) { ++cnt; onGrid += I->t[(size_t) i].src % 2 == i % 2; } auto f = p.writeLoop(); auto x = rd (f); f.deleteFile(); pk = juce::jmax (pk, x.getMagnitude (0, x.getNumSamples())); double e = 0; for (int i = 1; i < x.getNumSamples(); ++i) { jump = juce::jmax (jump, std::abs (x.getSample (0, i) - x.getSample (0, i - 1))); e += x.getSample (0, i) * x.getSample (0, i); } eb += 10 * std::log10 (e / x.getNumSamples()); } ok (uniq.size() >= (st == 1 ? 8u : 22u) && pk < 1.2f && (st == 2 || onGrid == cnt), juce::String (st == 0 ? "SIMILI" : st == 1 ? "ACCORDI" : "FOLLE") + " " + juce::String (am, 1) + ": cambiati " + juce::String (ch / 25, 1) + "/32, idee diverse " + juce::String ((int) uniq.size()) + "/25, stesso punto del battito " + juce::String (cnt > 0 ? 100 * onGrid / cnt : 0, 0) + " %, picco " + juce::String (pk, 2) + ", salto " + juce::String (jump, 2) + ", volume " + juce::String (eb / 25, 1)); } }
        { p.setV ("istyle", 2); p.setV ("iamt", 1); for (int i : { 0, 1, 2, 3, 8, 9 }) p.toggleLock (i); auto a0 = p.idea(); bool same = true; for (int q = 0; q < 20; ++q) { p.newIdea(); auto b1 = p.idea(); for (int i : { 0, 1, 2, 3, 8, 9 }) same &= b1->t[(size_t) i].src == a0->t[(size_t) i].src && b1->t[(size_t) i].fx == a0->t[(size_t) i].fx && b1->t[(size_t) i].lock; } ok (same, "i pezzi bloccati non si muovono in 20 idee"); const auto t1 = ideaText (*p.idea()); p.newIdea(); p.backIdea(); ok (ideaText (*p.idea()) == t1, "indietro torna all'idea di prima"); }
        {   // a tempo con la DAW: 90 bpm (uguale al file) e 100 bpm; blocchi diversi, stesso suono
            struct H : juce::AudioPlayHead { double q = 0, b = 90; bool on = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setPpqPosition (q); i.setBpm (b); i.setIsPlaying (on); return i; } } h; p.setPlayHead (&h); p.setV ("ion", 1); auto run = [&] (double bp, int bl) { p.prepareToPlay (44100, 1024); h.b = bp; h.q = 0; std::vector<float> o; juce::AudioBuffer<float> x (2, bl); juce::MidiBuffer m; while (o.size() < 44100 * 8) { p.processBlock (x, m); for (int i = 0; i < bl; ++i) o.push_back (x.getSample (0, i)); h.q += bl * bp / 60 / 44100; } return o; };
            auto f = p.writeLoop(); auto x = rd (f); f.deleteFile(); auto a1 = run (90, 512), b1 = run (90, 333), c1 = run (100, 256); double e = 0, e2 = 0; float pk = 0; for (int i = 400; i < 44100 * 8; ++i) { e = juce::jmax (e, (double) std::abs (a1[(size_t) i] - x.getSample (0, i % x.getNumSamples()))); e2 = juce::jmax (e2, (double) std::abs (a1[(size_t) i] - b1[(size_t) i])); pk = juce::jmax (pk, std::abs (c1[(size_t) i])); } ok (e < 0.02 && e2 < 0.02 && pk > 0.2f && pk < 1.2f, "segue Ableton: uguale al WAV (" + juce::String (e, 4) + "), buffer diversi (" + juce::String (e2, 4) + "), a 100 bpm picco " + juce::String (pk, 2)); p.setV ("ion", 0); p.setPlayHead (nullptr);
        }
        { auto f = p.writeLoop(); Processor q1; q1.prepareToPlay (44100, 512); q1.loadFile (f); for (int i = 0; i < 300 && (q1.busy.load() || q1.idea() == nullptr); ++i) { juce::Thread::sleep (20); if (! q1.busy.load()) q1.rechop(); } q1.newIdea(); const auto t = ideaText (*q1.idea()); juce::MemoryBlock mb; q1.getStateInformation (mb); Processor q2; q2.prepareToPlay (44100, 512); q2.setStateInformation (mb.getData(), (int) mb.getSize()); for (int i = 0; i < 300 && (q2.busy.load() || q2.idea() == nullptr); ++i) { juce::Thread::sleep (20); if (! q2.busy.load()) q2.rechop(); } ok (ideaText (*q2.idea()) == t, "l'idea torna col progetto"); f.deleteFile(); }
        if (argc > 2) for (int th : { 3, 1, 9, 2 }) { skin::cur() = th; p.setV ("istyle", 2); p.setV ("iamt", 0.6f); Editor ed (p); skin::cur() = th; neo::K::theme = -1; skin::apply(); auto im = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f); juce::File f (juce::String (argv[2]) + "/dna" + juce::String (th) + ".png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (im, os); }
        std::printf ("%s\n", bad ? "CI SONO ERRORI" : "TUTTO OK"); return bad;
    }
    p.setV ("chop", 0); p.rechop();
    auto mf = p.writeMidi(); std::printf ("MIDI: %s (%d byte)\n", mf.getFileName().toRawUTF8(), (int) mf.getSize());
    // suona slice 0..3 via MIDI
    juce::AudioBuffer<float> out (2, 512); juce::MidiBuffer mb; mb.addEvent (juce::MidiMessage::noteOn (1, 37, (juce::uint8) 100), 0); float pk = 0;
    for (int k = 0; k < 40; ++k) { p.processBlock (out, mb); mb.clear(); pk = std::max (pk, out.getMagnitude (0, 512)); }
    std::printf ("slice 2 suonata: picco %.2f\n", pk);
    {   // note fitte su 16 slice con choke spento (voci rubate) e volume che si muove: salti?
        p.setV ("choke", 0); std::vector<float> o; juce::Random rr (9);
        for (int k = 0; k < 600; ++k) { juce::MidiBuffer mm; if (k % 3 == 0) mm.addEvent (juce::MidiMessage::noteOn (1, 36 + rr.nextInt (16), (juce::uint8) 110), rr.nextInt (512)); if (k == 300) p.setV ("gain", -12); p.processBlock (out, mm); for (int i = 0; i < 512; ++i) o.push_back (out.getSample (0, i)); }
        bool bad = false; float mx = 0; for (float x : o) { if (! std::isfinite (x)) bad = true; mx = std::max (mx, std::abs (x)); } std::printf ("voci rubate e volume: nan %d, picco %.2f\n", (int) bad, mx);
        p.setV ("choke", 1); p.setV ("gain", 0);
        // ricambio del kit mentre suona: la memoria vecchia si libera fuori dall'audio
        for (int k = 0; k < 20; ++k) { p.setV ("count", (float) (4 + k)); p.rechop(); juce::MidiBuffer mm; mm.addEvent (juce::MidiMessage::noteOn (1, 37, (juce::uint8) 100), 0); p.processBlock (out, mm); }
        std::printf ("kit sostituiti 20 volte mentre suona: ok\n");
    }
    {   // datamosh: a zero identico, acceso diverso ma senza esplosioni ne' salti
        auto render = [&] (float mosh) {
            p.setV ("mosh", mosh); p.setV ("mchaos", 0.8f); p.setV ("choke", 1); std::vector<float> o; juce::Random rr (4);
            p.prepareToPlay (48000, 512);
            for (int k = 0; k < 400; ++k) { juce::MidiBuffer mm; if (k % 6 == 0) mm.addEvent (juce::MidiMessage::noteOn (1, 36 + rr.nextInt (16), (juce::uint8) 110), 0); p.processBlock (out, mm); for (int i = 0; i < 512; ++i) o.push_back (out.getSample (0, i)); }
            return o; };
        const auto a0 = render (0), a0b = render (0), a1 = render (1);
        double diff0 = 0, diff1 = 0; float pk = 0, j0 = 0, j1 = 0; bool nan = false;
        for (size_t i = 1; i < a0.size(); ++i) { diff0 = std::max (diff0, (double) std::abs (a0[i] - a0b[i])); diff1 = std::max (diff1, (double) std::abs (a0[i] - a1[i])); nan |= ! std::isfinite (a1[i]); pk = std::max (pk, std::abs (a1[i]));
                                                 j0 = std::max (j0, std::abs (a0[i] - a0[i - 1])); j1 = std::max (j1, std::abs (a1[i] - a1[i - 1])); }
        std::printf ("datamosh: spento ripetibile %.2g, acceso cambia %.2f, picco %.2f, salto max %.3f (spento %.3f) %s\n", diff0, diff1, pk, j1, j0,
                     (! nan && diff0 < 1e-6 && diff1 > 0.05 && pk < 1.5f && j1 < j0 * 2.5f + 0.05f) ? "OK" : "ERRORE");
        p.setV ("mosh", 0);
    }
    if (argc > 1)
    {
        if (auto* t = std::getenv ("JTHEME")) skin::cur() = std::atoi (t);
        Editor ed (p); if (auto* t = std::getenv ("JTHEME")) { skin::cur() = std::atoi (t); neo::K::theme = -1; skin::apply(); } p.preview = 5; p.processBlock (out, mb);
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        juce::File f (argv[1]); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    return 0;
}
