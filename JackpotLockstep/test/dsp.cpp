#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/LockDsp.h"
using namespace lk;
static juce::AudioBuffer<float> rd (const char* p, double& sr) { juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (p))); if (! r) { std::printf ("manca %s\n", p); exit (2); } sr = r->sampleRate; juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true); return b; }
static void fill (Take& t, const std::function<float (juce::int64)>& f, juce::int64 a, juce::int64 n) { for (juce::int64 p = a; p < a + n; ++p) { const float v = f (p); if (v == 0 && ! t.at ((int) (p >> CB))) continue; if (! t.at ((int) (p >> CB))) t.put ((int) (p >> CB), new Chunk()); t.at ((int) (p >> CB))->d[0][p & (CS - 1)] = v; t.at ((int) (p >> CB))->d[1][p & (CS - 1)] = v; } }
static void wr (const char* p, double sr, juce::int64 a, int n, const std::function<float (juce::int64, int)>& f) { juce::File o (p); o.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> ww (w.createWriterFor (new juce::FileOutputStream (o), sr, 2, 24, {}, 0)); juce::AudioBuffer<float> b (2, n); for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, f (a + i, c)); ww->writeFromAudioSampleBuffer (b, 0, n); }
static float q (std::vector<float> v, float p) { if (v.empty()) return -1; std::sort (v.begin(), v.end()); return v[(size_t) juce::jlimit (0.0f, (float) v.size() - 1, p * v.size())]; }
int main (int argc, char** argv)
{   // principale.wav doppia_altra_nota.wav [cartella]
    double sr; auto A = rd (argv[1], sr); double s2; auto B = rd (argv[2], s2); const int n = juce::jmin (A.getNumSamples(), B.getNumSamples()); const juce::int64 off = 200000;
    Take L; fill (L, [&] (juce::int64 p) { return A.getSample (0, (int) (p - off)); }, off, n); auto t0 = juce::Time::getMillisecondCounterHiRes(); auto HL = listen (L, sr);
    std::printf ("ascolto %.0f s in %.0f ms: %d frasi, %d sillabe, %d respiri, fondo %.0f voce %.0f\n", n / sr, juce::Time::getMillisecondCounterHiRes() - t0, (int) HL.ph.size(), (int) HL.onsets.size(), HL.breaths, HL.noise, HL.top);
    if (std::getenv ("JDUMP")) for (int f = 0; f < HL.n;) { int e = f; while (e < HL.n && HL.kind[(size_t) e] == HL.kind[(size_t) f]) ++e; if (e - f > 4 && HL.kind[(size_t) f] != K_VOICE && HL.kind[(size_t) f]) std::printf ("%s %.2f-%.2f\n", HL.kind[(size_t) f] == K_BREATH ? "respiro" : "S", f * 0.005 + (HL.start - off) / sr, e * 0.005 + (HL.start - off) / sr); f = e; }
    int bad = 0;
    for (int cs = 0; cs < 6; ++cs)
    {
        juce::Random r (cs + 5); const float amp = cs == 0 ? 0.0f : cs == 5 ? 0.12f : 0.03f + 0.015f * cs, glob = cs == 3 ? 0.12f : 0; TimeMap W; double o = (off / sr) - 1, s = o; double d = 0; while (o < (off + n) / sr + 1) { const double g = 0.25 + r.nextFloat() * 0.3; o += g; d = 0.6 * d + 0.8 * amp * (r.nextFloat() * 2 - 1); const double t = juce::jmax (s + g * 0.6, juce::jmin (s + g * 1.6, o + d + glob)); s = t; W.p.push_back ({ o, s }); }
        Take P; fill (P, [&] (juce::int64 p) { return B.getSample (0, (int) (p - off)) * 0.5f + (r.nextFloat() - 0.5f) * 0.0012f; }, off, n); Heard hp; hp.sr = sr; auto dbl = move (P, hp, W, {}); Take D; fill (D, [&] (juce::int64 p) { return dbl->get (p, 0); }, dbl->start, dbl->len);
        t0 = juce::Time::getMillisecondCounterHiRes(); auto HD = listen (D, sr); const double t1 = juce::Time::getMillisecondCounterHiRes(); auto h2 = HD; auto M = compare (HD, h2, HL, 250); const double t2 = juce::Time::getMillisecondCounterHiRes(); auto T = makeMap (HD, M, 1.0f); auto O = lk::move (D, HD, T, {}); const double t3 = juce::Time::getMillisecondCounterHiRes();
        // verita': quello che sta a t nella doppia veniva da W.src(t) della principale. Solo dove c'e' voce.
        std::vector<float> e0, e1, e2; for (auto& k : M.k) if (k.ok) e1.push_back ((float) std::abs (k.target - W.src (k.t)) * 1000);
        for (auto& g : O->grains) { const int f = HD.frameOf ((juce::int64) (g.second * sr)); if (f < 0 || f >= HD.n || ! (HD.kind[(size_t) f] & K_VOICE)) continue; e2.push_back ((float) std::abs (W.src (g.second) - g.first) * 1000); e0.push_back ((float) std::abs (W.src (g.second) - g.second) * 1000); }
        std::printf ("prova %d: frasi %d/%d  prima %.0f ms (90%%: %.0f)  sillabe +-%.1f (90%%: %.1f)  dopo %.1f ms (90%%: %.1f)  detto: %.0f -> %.1f   tempi %.0f %.0f %.0f ms\n", cs, M.matched, M.phrases, q (e0, .5f), q (e0, .9f), q (e1, .5f), q (e1, .9f), q (e2, .5f), q (e2, .9f), M.beforeMs, afterMs (M, O.get(), T), t1 - t0, t2 - t1, t3 - t2);
        if (q (e2, .5f) > 8) ++bad; if (argc > 3 && cs == 4) { const juce::String dir (argv[3]); auto g = gains (HD, &HL, T, { 1, 1, 0.3f, 0.6f }); auto G = [&] (juce::int64 p) { const double x = (double) (p - HD.start) / HD.hop + 200; const int i = (int) std::floor (x); if (i < 0 || i + 1 >= (int) g.size()) return 0.0f; return g[(size_t) i] + (g[(size_t) i + 1] - g[(size_t) i]) * (float) (x - i); }; const int m = juce::jmin (n, (int) (sr * 40)); wr ((dir + "/doppia_prima.wav").toRawUTF8(), sr, off, m, [&] (juce::int64 p, int c) { return c ? D.get (p, 0) * 2 : L.get (p, 0); }); wr ((dir + "/doppia_dopo.wav").toRawUTF8(), sr, off, m, [&] (juce::int64 p, int c) { return c ? O->get (p, 0) * 2 * G (p) : L.get (p, 0); }); }
    }
    {   // una voce che non c'entra non si tocca: la stessa canzone girata al contrario di 20 secondi
        Take D; fill (D, [&] (juce::int64 p) { const int i = (int) (p - off) + (int) (sr * 21.3); return i < n ? B.getSample (0, i) : 0.0f; }, off, n - (int) (sr * 22)); auto HD = listen (D, sr); auto h2 = HD; auto M = compare (HD, h2, HL, 250); std::printf ("voce diversa: frasi prese per doppie %d/%d  costi", M.matched, M.phrases); for (auto& p : h2.ph) std::printf (" %.2f", p.cost); std::printf ("\n");
    }
    std::printf ("%s\n", bad ? "NO" : "TUTTO OK"); return bad;
}
