#include "../Source/GrabEditor.h"
#include <cstdio>
using namespace jgrab;
struct Head : juce::AudioPlayHead { double ppq = 0, bpm = 140; bool on = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (on); p.setTimeSignature (TimeSignature { 4, 4 }); return p; } };
// voce finta: sillabe con consonante rumorosa e vocale, nei tempi dati (secondi)
static Buf voice (double sr, double secs, std::vector<std::array<double, 3>> syl)
{
    Buf b (2, (int) (secs * sr)); b.clear(); juce::Random r (5); double ph = 0; for (int i = 0; i < b.getNumSamples(); ++i) { const float v = (r.nextFloat() - 0.5f) * 0.0006f; b.setSample (0, i, v); b.setSample (1, i, v); }
    for (auto& s : syl) for (int i = 0; i < (int) (s[1] * sr); ++i) { const double t = i / sr, e = juce::jmin (1.0, t / 0.012) * juce::jmin (1.0, (s[1] - t) / 0.05) * (0.7 + 0.3 * std::exp (-t * 8)); ph += juce::MathConstants<double>::twoPi * s[2] * (1 + 0.01 * std::sin (30 * t)) / sr; double v = 0; for (int k = 1; k < 16; ++k) v += std::sin (k * ph) / k * (std::exp (-std::pow ((k * s[2] - 700) / 500, 2)) + 0.6 * std::exp (-std::pow ((k * s[2] - 1500) / 400, 2)) + 0.25); v = v * 0.28 * e + (t < 0.03 ? (r.nextFloat() - 0.5) * 0.35 * e : 0); const int k = (int) (s[0] * sr) + i; if (k < b.getNumSamples()) { b.addSample (0, k, (float) v); b.addSample (1, k, (float) v); } }
    return b;
}
static const std::vector<std::array<double, 3>> SY { { 1.72, 0.16, 180 }, { 1.95, 0.14, 180 }, { 2.14, 0.30, 200 }, { 2.62, 0.12, 170 }, { 2.80, 0.45, 160 }, { 3.7, 0.2, 200 }, { 3.95, 0.5, 220 } };
static int fails = 0; static void chk (bool ok, const juce::String& s) { std::printf ("%s %s\n", ok ? "ok    " : "ERRORE", s.toRawUTF8()); if (! ok) ++fails; }
static double db (double x) { return 20 * std::log10 (x + 1e-9); }
static void save (const juce::File& f, const Buf& b, double sr) { f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> x (w.createWriterFor (new juce::FileOutputStream (f), sr, (unsigned) b.getNumChannels(), 24, {}, 0)); x->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::String mode = argc > 1 ? argv[1] : "test"; const double sr = 48000; const int B = 512; auto env = [] (const char* n, const char* d) { auto* e = std::getenv (n); return juce::String (e ? e : d); };
    if (mode == "snap")
    {
        Processor p; p.prepareToPlay (sr, B); if (env ("JFILE", "").isNotEmpty()) p.loadFile (juce::File (env ("JFILE", ""))); else if (env ("JEMPTY", "").isEmpty()) p.setSource (voice (sr, 5, SY), sr, true, 62.9, 92, 4);
        skin::cur() = env ("JTHEME", "3").getIntValue(); p.loadPreset (env ("JPRESET", "1").getIntValue()); if (env ("JREC", "").isNotEmpty()) p.recButton(); p.renderNow(); Editor ed (p); ed.setSize (Editor::W, Editor::H); if (env ("JFIT", "").isNotEmpty()) ed.fitAll(); if (env ("JCURVE", "").isNotEmpty()) { ed.toggleCurve(); ed.shape (env ("JCURVE", "0").getIntValue()); p.renderNow(); ed.pull(); } if (env ("JBROWSE", "").isNotEmpty()) ed.browser.open();
        if (env ("JREC", "").isEmpty()) ed.pull(); auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f); juce::File f (argc > 2 ? argv[2] : "/tmp/grab.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os); return 0;
    }
    if (mode == "render")
    {   // render <wav> <preset> <selA> <selB> <bpm> <out>
        Processor p; p.prepareToPlay (sr, B); p.loadFile (juce::File (argv[2])); p.loadPreset (std::atoi (argv[3])); Head h; h.bpm = std::atof (argv[6]); p.setPlayHead (&h); Buf b (2, B); juce::MidiBuffer m; b.clear(); p.processBlock (b, m); if (std::atof (argv[5]) > 0) p.select (std::atof (argv[4]), std::atof (argv[5])); p.renderNow(); auto c = p.clip(); save (juce::File (argv[7]), c->b, c->sr); std::printf ("%s %.3fs anchor %.3f sel %.3f-%.3f\n", presets()[(size_t) std::atoi (argv[3])].name, c->b.getNumSamples() / sr, c->anchor / sr, p.selA.load(), p.selB.load()); p.setPlayHead (nullptr); return 0;
    }
    {   // la traccia passa intatta
        Processor p; p.prepareToPlay (sr, B); p.setSource (voice (sr, 5, SY), sr, false, 0, 120, 4); juce::Random r (1); Buf b (2, B); juce::MidiBuffer m; double e = 0; for (int k = 0; k < 40; ++k) { for (int c = 0; c < 2; ++c) for (int i = 0; i < B; ++i) b.setSample (c, i, r.nextFloat() - 0.5f); Buf in; in.makeCopyOf (b); p.processBlock (b, m); for (int i = 0; i < B; ++i) e = juce::jmax (e, (double) std::abs (b.getSample (0, i) - in.getSample (0, i))); } chk (e == 0, "la traccia passa intatta");
    }
    {   // sillabe
        const auto y = syllables (voice (sr, 5, SY), sr); juce::String s; int hit = 0; for (auto& q : y) s << juce::String (q.a, 3) << "-" << juce::String (q.b, 3) << " "; for (auto& t : SY) for (auto& q : y) if (std::abs (q.a - t[0]) < 0.02) { ++hit; break; } chk (hit == (int) SY.size() && y.size() == SY.size(), "sillabe " + juce::String (hit) + "/" + juce::String ((int) SY.size()) + " (trovate " + juce::String ((int) y.size()) + "): " + s);
    }
    {   // rec col play della DAW: posizione nel pezzo, stop da solo, clip allineata
        Processor p; Head h; h.bpm = 92; p.setPlayHead (&h); p.prepareToPlay (sr, B); auto v = voice (sr, 5, SY); Buf b (2, B); juce::MidiBuffer m; b.clear(); p.recButton(); for (int k = 0; k < 20; ++k) { b.clear(); p.processBlock (b, m); } chk (p.recState() == 1, "rec aspetta il play");
        const double start = 61.3; h.on = true; int pos = 0; while (pos + B <= v.getNumSamples()) { h.ppq = start + pos / sr * h.bpm / 60; for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, v, c, pos, B); p.processBlock (b, m); pos += B; } h.on = false; b.clear(); p.processBlock (b, m); for (int k = 0; k < 100 && p.source() == nullptr; ++k) juce::Thread::sleep (20);
        auto s = p.source(); chk (s != nullptr && s->timed && std::abs (s->ppq - start) < 0.02 && p.recState() == 0, "rec si ferma con la DAW e sa dov'era"); if (s == nullptr) return 1; chk (std::abs (p.selA.load() - 1.72) < 0.02, "sceglie la prima sillaba: " + juce::String (p.selA.load(), 3));
        p.renderNow(); auto c = p.clip(); const double entry = start + p.selA * 92 / 60; const auto pl = p.place (*c); chk (std::abs (c->anchor / sr - 4 * 60 / 92.0) < 0.001, "una battuta esatta"); const double at = (pl.bar - 1) * 4 + (pl.pad + c->anchor / sr) * 92 / 60; chk (pl.ok && std::abs (at - entry) < 0.002, "lasciata a battuta " + juce::String (pl.bar) + " la voce entra a " + juce::String (at, 3) + " (vera " + juce::String (entry, 3) + ")");
        auto f = p.exportClip(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r (w.createReaderFor (new juce::FileInputStream (f), true)); chk (r != nullptr && std::abs ((double) r->lengthInSamples - 8 * 60 / 92.0 * sr) < 2, "wav: " + f.getFileName()); r.reset(); f.deleteFile();
        // SENTI NEL PEZZO: la clip esce al posto giusto e non clicca
        p.setP ("inplace", 1); h.on = true; Buf out (2, (int) (6 * sr)); out.clear(); const double t00 = entry - 5 * 92 / 60.0; for (int q = 0; q + B <= out.getNumSamples(); q += B) { h.ppq = t00 + q / sr * h.bpm / 60; b.clear(); p.processBlock (b, m); for (int k = 0; k < 2; ++k) out.copyFrom (k, q, b, k, 0, B); }
        double err = 0; const int o0 = (int) std::lround (5 * sr) - c->anchor; for (int i = 400; i < c->b.getNumSamples() - 400; ++i) err = juce::jmax (err, (double) std::abs (out.getSample (0, o0 + i) - c->b.getSample (0, i))); chk (err < 0.03, "nel pezzo: scarto massimo " + juce::String (err, 4)); chk (out.getMagnitude (0, o0 - 200) == 0.0f, "nel pezzo: silenzio prima");
        // stato
        juce::MemoryBlock mb; p.getStateInformation (mb); Processor q; q.prepareToPlay (sr, B); q.setStateInformation (mb.getData(), (int) mb.getSize()); auto s2 = q.source(); double d = 0; if (s2 != nullptr) for (int i = 0; i < s2->b.getNumSamples(); ++i) d = juce::jmax (d, (double) std::abs (s2->b.getSample (0, i) - s->b.getSample (0, i))); chk (s2 != nullptr && d < 1e-6 && std::abs (q.selA - p.selA) < 1e-6 && s2->timed && std::abs (s2->ppq - s->ppq) < 1e-6, "progetto salvato e riaperto (" + juce::String ((int) mb.getSize() / 1024) + " KB)"); p.setPlayHead (nullptr);
    }
    {   // quello che esce e' quello che si sente: PREVIEW e file campione per campione, e durata che il warp non tocca
        juce::Random r (3); int bad = 0, n = 0; double worst = 0; int hist[7] {};
        for (int k = 0; k < 60; ++k)
        {
            Processor p; Head h; h.bpm = 60 + r.nextInt (1100) / 10.0; h.ppq = 0; p.setPlayHead (&h); p.prepareToPlay (sr, B); Buf b (2, B); juce::MidiBuffer m; b.clear(); p.processBlock (b, m); p.setSource (voice (sr, 5, SY), sr, k % 4 != 0, 40 + r.nextDouble() * 9, h.bpm, 4); p.loadPreset (1 + r.nextInt (p.getNumPrograms() - 1)); if (k % 5 == 0) p.setP ("align", 0); if (k % 3 == 0) { p.setP ("mode", 1); p.setP ("rep", (float) (1 + r.nextInt (13))); p.setP ("rate", (float) r.nextInt (8)); } p.renderNow(); auto c = p.clip(); auto f = p.exportClip(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> rd (w.createReaderFor (new juce::FileInputStream (f), true)); Buf e (2, (int) rd->lengthInSamples); rd->read (&e, 0, e.getNumSamples(), 0, true, true); rd.reset(); f.deleteFile();
            const double beats = e.getNumSamples() / sr * h.bpm / 60, l2 = std::log2 (beats); if (std::abs (l2 - std::round (l2)) > 1e-4 || beats < 3.99) { ++bad; std::printf ("durata %.4f quarti\n", beats); } ++hist[juce::jlimit (0, 6, (int) std::lround (l2))];
            const auto pl = p.place (*c); const bool al = p.vi ("align") > 0 && pl.ok; const int front = al ? (int) std::lround (pl.pad * sr) : c->s.after ? 0 : e.getNumSamples() - c->b.getNumSamples(); Buf o (2, c->b.getNumSamples() + B); o.clear(); p.play (1); for (int q = 0; q + B <= o.getNumSamples(); q += B) { b.clear(); p.processBlock (b, m); for (int x = 0; x < 2; ++x) o.copyFrom (x, q, b, x, 0, B); } for (int i = 0; i < c->b.getNumSamples() - B; ++i) worst = juce::jmax (worst, (double) std::abs (o.getSample (0, i) - e.getSample (0, front + i))); ++n; p.setPlayHead (nullptr);
        }
        chk (bad == 0, "file lunghi 4/8/16/32 quarti esatti: " + juce::String (n - bad) + "/" + juce::String (n) + " (" + juce::String (hist[2]) + " " + juce::String (hist[3]) + " " + juce::String (hist[4]) + " " + juce::String (hist[5]) + " " + juce::String (hist[6]) + ")"); chk (worst < 2e-6, "PREVIEW e file identici, scarto massimo " + juce::String (worst, 8));
    }
    {   // curva: applicata giusta, annullabile, salvata, e senza rifare l'effetto
        Processor p; p.prepareToPlay (sr, B); p.setSource (voice (sr, 5, SY), sr, true, 62.9, 92, 4); p.loadPreset (1); p.renderNow(); auto a = p.clip(); p.undo.beginNewTransaction(); p.setCurve (0, { { 0.0f, 1.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f } }); const double t0 = juce::Time::getMillisecondCounterHiRes(); p.renderNow(); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; auto b = p.clip();
        const int m = a->anchor / 2; const float g = b->b.getRMSLevel (0, m - 1000, 2000) / a->b.getRMSLevel (0, m - 1000, 2000); chk (std::abs (g - 0.25f) < 0.02f, "curva a meta' altezza = " + juce::String (db (g), 1) + " dB, in " + juce::String (ms, 1) + " ms"); juce::MemoryBlock mb; p.getStateInformation (mb); Processor q; q.prepareToPlay (sr, B); q.setStateInformation (mb.getData(), (int) mb.getSize()); chk (q.curve (0).size() == 3, "curva salvata nel progetto"); p.undo.undo(); chk (p.curve (0).empty(), "curva annullata"); p.setCurve (0, { { 0.0f, 1.0f }, { 1.0f, 0.0f } }); p.setP ("mode", 2); chk (p.settings().env.empty(), "ogni modo ha la sua curva"); p.setP ("mode", 0); p.loadPreset (2); chk (p.curve (0).empty(), "un preset riparte dalla sua curva");
    }
    {   // DELAY: gli echi cadono a tempo prima della voce e crescono
        Processor p; Head h; h.bpm = 120; p.setPlayHead (&h); p.prepareToPlay (sr, B); Buf b (2, B); juce::MidiBuffer m; b.clear(); p.processBlock (b, m); Buf v (2, (int) sr); v.clear(); for (int i = 0; i < 2400; ++i) for (int c = 0; c < 2; ++c) v.setSample (c, 4800 + i, 0.5f * (float) (std::sin (i * 0.15) * std::exp (-i / 600.0))); p.setSource (std::move (v), sr, false, 0, 120, 4); p.select (0.1, 0.15, false); p.setP ("mode", 2); p.setP ("dRep", 4); p.setP ("dRate", 1); p.setP ("dPing", 0); p.setP ("dDark", 0); p.renderNow(); auto c = p.clip(); juce::String s; bool ok = c->anchor == 48000; float last = 0;
        for (int k = 0; k < 4; ++k) { const float e = c->b.getMagnitude (0, k * 12000, 600), z = c->b.getMagnitude (0, k * 12000 + 6000, 4000); s << juce::String (db (e), 1) << " "; ok &= e > last * 1.1f && z < 0.01f; last = e; } chk (ok, "echi a tempo e crescenti: " + s); p.setPlayHead (nullptr);
    }
    // ogni preset, piu' valori a caso
    auto one = [&] (Processor& p, const juce::String& n, bool print)
    {
        const double t0 = juce::Time::getMillisecondCounterHiRes(); p.renderNow(); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; auto c = p.clip(); const auto S = c->s; bool nan = false; float jump = 0; const int N = c->b.getNumSamples(), want = (int) std::lround (S.beats() * 60 / S.bpm * sr);
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < N; ++i) { const float v = c->b.getSample (ch, i); nan |= ! std::isfinite (v); if (i) jump = juce::jmax (jump, std::abs (v - c->b.getSample (ch, i - 1))); }
        const float pk = N ? c->b.getMagnitude (0, N) : 0; const float edge = N ? juce::jmax (std::abs (c->b.getSample (0, 0)), std::abs (c->b.getSample (0, N - 1))) : 1; const bool ok = ! nan && pk > 0.01f && pk < 0.99f && std::abs (c->anchor - want) <= 1 && edge < 0.01f; 
        if (print || ! ok) { const int q = c->anchor / 4; std::printf ("%-34s %.2fs picco %.2f salto %.2f quarti %4.0f %4.0f %4.0f %4.0f dB  %.0f ms %s\n", n.toRawUTF8(), N / sr, pk, jump, db (c->b.getRMSLevel (0, 0, q)), db (c->b.getRMSLevel (0, q, q)), db (c->b.getRMSLevel (0, 2 * q, q)), db (c->b.getRMSLevel (0, 3 * q, q)), ms, ok ? "" : "ERRORE"); } if (! ok) ++fails;
    };
    Processor p; p.prepareToPlay (sr, B); p.setSource (voice (sr, 5, SY), sr, true, 62.9, 92, 4); for (int i = 0; i < p.getNumPrograms(); ++i) { p.loadPreset (i); one (p, presets()[(size_t) i].name, true); }
    juce::Random r (99); for (int k = 0; k < 150; ++k) { for (auto* q : p.getParameters()) if (auto* z = dynamic_cast<juce::RangedAudioParameter*> (q)) if (z->paramID != "out" && z->paramID != "thr") z->setValueNotifyingHost (r.nextFloat()); const auto& y = SY[(size_t) r.nextInt ((int) SY.size())]; p.select (y[0], y[0] + y[1] * (0.3 + 0.7 * r.nextDouble())); one (p, "a caso " + juce::String (k), false); }
    {   Processor q; Head h; h.bpm = 60; q.setPlayHead (&h); q.prepareToPlay (96000, B); Buf b (2, B); juce::MidiBuffer m; b.clear(); q.processBlock (b, m); q.setSource (voice (44100, 5, SY), 44100, false, 0, 60, 4); q.setP ("len", 5); const double t0 = juce::Time::getMillisecondCounterHiRes(); q.renderNow(); chk (q.clip()->b.getNumSamples() == 16 * 96000, "4 battute a 60 BPM, 96 kHz, voce a 44.1: " + juce::String (juce::Time::getMillisecondCounterHiRes() - t0, 0) + " ms"); q.setPlayHead (nullptr); }
    std::printf (fails ? "ERRORI: %d\n" : "TUTTO OK\n", fails); return fails;
}
