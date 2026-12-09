#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/VxProcessor.h"
#include "../Source/VxEditor.h"
using namespace vx;
struct PH : juce::AudioPlayHead
{
    double ppq = 0, bpm = 140;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (true); p.setPpqPosition (ppq); p.setBpm (bpm); p.setTimeSignature (TimeSignature { 4, 4 }); return p; }
};
// voce finta: impulsi glottali su note, formanti, sillabe sui sedicesimi, S, P, una risonanza
static void run (int variant)
{
    const double sr = 48000; const int B = 512; Processor pr; pr.setV ("style", variant == 1 ? S_RAP : S_RNB);
    PH ph; pr.setPlayHead (&ph); pr.prepareToPlay (sr, B);
    juce::Random r (7 + variant);
    Biq f1, f2, f3, rs, sibF, plo; f1.set (sr, 600, 2, 3); f2.set (sr, 1400, 2, 4); f3.set (sr, 2800, 2, 5); rs.set (sr, 3600, 2, 25); sibF.set (sr, 7000, 2, 2); plo.set (sr, 70, 0);
    const int scale[] = { 57, 59, 60, 62, 64, 65, 67, 69 };   // La minore
    double phs = 0; juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m;
    const double spb = 60.0 / 140, s16 = spb / 4; const int blocks = (int) (48 * sr / B);
    // sillabe: inizio, durata, nota, volume, sibilante, plosiva
    struct Syl { double t, d; float midi, vol; bool s, p; }; std::vector<Syl> sy;
    for (double t = s16 * 4; t < 47; )
    {
        const double jit = variant == 1 ? 0.0 : (r.nextFloat() - 0.5) * 0.04;
        int n = scale[r.nextInt (8)]; float det = variant == 1 ? 0.0f : (r.nextFloat() < 0.25f ? (r.nextFloat() - 0.5f) * 0.9f : (r.nextFloat() - 0.5f) * 0.2f);
        const double d = s16 * (1 + r.nextInt (4));
        sy.push_back ({ t + jit, d * 0.85, n + det, variant == 1 ? 1.0f : 0.25f + r.nextFloat() * 1.2f, r.nextFloat() < 0.2f, r.nextFloat() < 0.08f });
        t += d; if (r.nextFloat() < 0.15f) t += s16 * 4;   // pause fra frasi
    }
    size_t si = 0;
    for (int k = 0; k < blocks; ++k)
    {
        for (int i = 0; i < B; ++i)
        {
            const double t = (k * B + i) / sr; while (si + 1 < sy.size() && t > sy[si].t + sy[si].d) ++si;
            const auto& s = sy[si]; const double u = t - s.t; float x = (r.nextFloat() - 0.5f) * 0.0006f;   // fondo
            if (u >= 0 && u < s.d)
            {
                const float env = (float) std::min (1.0, u / 0.01) * (float) std::min (1.0, (s.d - u) / 0.03);
                const double f0 = 440 * std::pow (2.0, (s.midi - 69) / 12.0); phs += f0 / sr; if (phs > 1) phs -= 1;
                const float glot = (float) (phs < 0.4 ? std::sin (phs / 0.4 * 3.14159) : 0.0) - 0.25f;
                float v = f1.p (glot) * 1.0f + f2.p (glot) * 0.5f + f3.p (glot) * 0.25f + glot * 0.15f; v += rs.p (v) * 3.0f;
                x += v * env * s.vol * 0.3f * (s.s && u < 0.09 ? 0.15f : 1.0f);
                if (s.s && u < 0.09) x += sibF.p ((r.nextFloat() - 0.5f)) * (variant == 1 ? 0.15f : 0.5f);
                if (s.p && u < 0.04) x += plo.p ((r.nextFloat() - 0.5f) * 6) * 2.5f;
            }
            if (variant == 1) x = std::tanh (x * 8) * 0.25f;   // schiacciata
            b.setSample (0, i, x); b.setSample (1, i, x);
        }
        ph.ppq = (k * B) / sr * 140 / 60; pr.processBlock (b, m);
        if (k % 8 == 0) pr.timerCallbackForTest();
    }
    auto R = pr.makeReport();
    std::printf ("\n=== VARIANTE %d (%.0f s, stile %s)\n", variant, R.seconds, styleName (R.style));
    for (int z = 0; z < NZ; ++z) std::printf ("%-9s %+5.1f  ", zoneName (z), R.dev[z]); std::printf ("\n");
    for (auto& x : R.res) std::printf ("risonanza %.0f Hz +%.1f\n", x.first, x.second);
    std::printf ("range %.1f crest %.1f comp %.2f (%d) respiri %.1f frasi %.1f | sib %.1f a %.0f Hz, plosive %d, clip %d, fondo %.0f snr %.0f side %.1f\n", R.range, R.crest, R.comp, R.compState, R.breath, R.phraseStd, R.sib, R.sibHz, R.plosives, R.clips, R.noise, R.snr, R.side);
    std::printf ("intonata %.0f%% %.0f-%.0f Hz cantato %d tight %.2f note %d fuori %d (%.0f cent) tonalita' %s conf %.2f fuori scala %d accordatura %.0f\n", R.voiced * 100, R.f0lo, R.f0hi, (int) R.sung, R.tight, R.notes, R.offNotes, R.offCents, R.key >= 0 ? keyName (R.key).toRawUTF8() : "-", R.keyConf, R.outScale, R.tuneOff);
    std::printf ("REPORT:\n%s\n", pr.reportText().toRawUTF8());
    std::printf ("tempo: sillabe %d, %.1f ms (media %+.1f), a griglia %.0f%%\n%s\n", R.onsets, R.tAbs, R.tMean, R.tTight * 100, R.summary.toRawUTF8());
    for (auto& a : R.advice) std::printf (" [%.1f] %s\n      %s\n      -> %s\n", a.sev, a.title.toRawUTF8(), a.text.toRawUTF8(), a.fix.toRawUTF8());
    if (auto* sn = std::getenv ("JSNAP"))
    {
        pr.rep = R; Editor ed (pr); ed.setSize (Editor::W, Editor::H); if (std::getenv ("JTAB")) ed.lv.tab = 1; auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        juce::File fo (juce::String (sn) + juce::String (variant) + ".png"); fo.deleteFile(); juce::FileOutputStream os (fo); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    {   // passa intatto
        juce::AudioBuffer<float> t (2, B), c (2, B); for (int i = 0; i < B; ++i) { t.setSample (0, i, r.nextFloat() - 0.5f); t.setSample (1, i, r.nextFloat() - 0.5f); } c.makeCopyOf (t); pr.processBlock (t, m);
        bool same = true; for (int i = 0; i < B; ++i) same &= t.getSample (0, i) == c.getSample (0, i); std::printf ("uscita identica: %d\n", (int) same);
    }
    pr.setPlayHead (nullptr);
}
static void runFile (const char* path)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (path))); if (! rd) { std::printf ("non leggo %s\n", path); return; }
    const double sr = rd->sampleRate; const int B = 512; Processor pr; pr.setV ("style", S_RAP); PH ph; ph.bpm = 120; pr.setPlayHead (&ph); pr.prepareToPlay (sr, B);
    juce::AudioBuffer<float> b (2, B); juce::MidiBuffer m; const juce::int64 n = rd->lengthInSamples;
    for (juce::int64 k = 0; k + B <= n; k += B) { rd->read (&b, 0, B, k, true, true); ph.ppq = k / sr * ph.bpm / 60; pr.processBlock (b, m); if ((k / B) % 8 == 0) pr.timerCallbackForTest(); }
    pr.rep = pr.makeReport(); pr.logReport();
    std::printf ("\n##### %s\n%s\n", path, pr.reportText().toRawUTF8());
    if (auto* sn = std::getenv ("JSNAP")) { Editor ed (pr); ed.setSize (Editor::W, Editor::H); if (std::getenv ("JTAB")) ed.lv.tab = 1; auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f); juce::File fo (juce::String (sn) + "file.png"); fo.deleteFile(); juce::FileOutputStream os (fo); juce::PNGImageFormat().writeImageToStream (img, os); }
    pr.setPlayHead (nullptr);
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gi;
    if (argc > 1) { for (int i = 1; i < argc; ++i) runFile (argv[i]); return 0; }
    run (0); run (1);
    return 0;
}
