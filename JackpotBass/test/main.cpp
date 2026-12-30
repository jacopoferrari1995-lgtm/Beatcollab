#include "../Source/BassProcessor.h"
#include "../Source/BassEditor.h"
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>
#include <set>
#include <chrono>
#include "../../JackpotGuitar/Source/SongCheck.h"
using namespace bss;

struct Head : juce::AudioPlayHead
{
    double sr = 48000, bpm = 140; juce::int64 pos = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (playing); p.setBpm (bpm); p.setPpqPosition (pos / sr * bpm / 60.0); p.setTimeInSamples (pos); return p; }
};
static std::unique_ptr<Processor> mk (int preset)
{
    auto p = std::make_unique<Processor>(); if (preset >= 0) p->loadPreset (preset); p->setPlayConfigDetails (0, 2, 48000, 512); p->prepareToPlay (48000, 512); return p;
}
struct Run { std::vector<float> L; std::vector<std::pair<juce::int64, juce::String>> midi; double cpu = 0; };
static Run run (Processor& p, double len, int blk, bool uneven = false)
{
    Head h; p.setPlayHead (&h); Run r; const juce::int64 N = (juce::int64) (len * 48000); r.L.resize ((size_t) N);
    juce::AudioBuffer<float> b (2, 4096); juce::MidiBuffer m; juce::Random rnd (5); double t = 0;
    while (h.pos < N)
    {
        int n = uneven ? 1 + rnd.nextInt (blk) : blk; n = (int) juce::jmin ((juce::int64) n, N - h.pos);
        b.setSize (2, n, false, false, true); m.clear();
        const auto t0 = std::chrono::high_resolution_clock::now(); p.processBlock (b, m); t += std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
        for (int i = 0; i < n; ++i) r.L[(size_t) (h.pos + i)] = b.getSample (0, i);
        for (const auto mm : m) r.midi.push_back ({ h.pos + mm.samplePosition, mm.getMessage().getDescription() });
        h.pos += n;
    }
    r.cpu = t / len * 100.0; p.setPlayHead (nullptr); return r;
}
static float peakOf (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return p; }
static bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static float d2 (const std::vector<float>& x, size_t a, size_t b) { float mx = 0; for (size_t i = std::max<size_t> (a, 2); i < std::min (b, x.size()); ++i) mx = std::max (mx, std::abs (x[i] - 2 * x[i - 1] + x[i - 2])); return mx; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gi;
    const juce::String mode = argc > 1 ? argv[1] : "all";
    int bad = 0;
    if (mode == "gen" || mode == "all")
    {   // scala, monofonia, glide, range, per tutte le combinazioni
        long n = 0, out = 0, over = 0, range = 0, glides = 0;
        for (int k = 0; k < 12; ++k) for (int sc = 0; sc < kScales; ++sc) for (int md = 0; md < kBModes; ++md) for (int f = 0; f < kBFigs; ++f) for (int r = 0; r < kBRits; r += 2)
        {
            BSettings S; S.key = k; S.scale = sc; S.mode = md; S.fig = f; S.rit = r; S.seed = (juce::uint32) (k * 131 + f * 7 + r + md); S.prog = progressions ((k + r) % kGenres)[0];
            S.approach = 0.7f; S.ghost = 0.5f; S.glide = 0.6f; S.bars = (k % 2) ? 8 : 4; S.density = (float) ((f + r) % 11) / 10.0f; S.borrow = sc == 0 && k % 3 == 0 ? 0.7f : 0.0f; S.octave = (k % 3) - 1;
            S.perBar = k % 4 == 0 ? 2 : k % 4 == 1 ? 0 : 1; if (auto* vv = std::getenv ("JVARY")) S.vary = (float) std::atof (vv); S.space = (r % 4) * 0.3f; S.mood = (k + f) % kMoods; S.figSeq = "R ~8 3 ^ L 7"; S.rot = f % 3;
            S.half = (k + f) % 3 == 0; S.genre = (k + f + r) % kGenres; S.human = 0.6f;
            if ((k + r / 2) % 3 == 1) { static const double bl[7] = { 0.25, 0.5, 1, 1.5, 2, 3.5, 4 }; juce::Random q (k * 977 + sc * 31 + f * 7 + r); for (int c = 0; c < 3 + q.nextInt (6); ++c) S.tl.push_back ({ q.nextInt (7), bl[q.nextInt (7)], 0 }); }
            auto P = generateBass (S); const auto ss = scaleSet (k, sc);
            for (size_t i = 0; i < P.ev.size(); ++i)
            {
                const auto& e = P.ev[i]; ++n;
                bool okN = ss[(size_t) (e.note % 12)]; if (! okN && P.chords[(size_t) e.slot].borrowed) for (int t : P.chords[(size_t) e.slot].tones) okN |= t == e.note % 12;
                if (! okN) { ++out; if (out < 5) std::printf ("FUORI SCALA k%d %s fig %s nota %d\n", k, scaleName (sc), bfigOf (f).name, e.note); }
                if (e.note < 12 || e.note > 84) ++range;
                if (e.art == 2) ++glides;
                if (i + 1 < P.ev.size()) { const double ov = e.beat + e.len - P.ev[i + 1].beat; if (ov > (P.ev[i + 1].art == 2 ? 0.07 : 0.001)) { ++over; if (std::getenv ("JDBG") && over < 6) std::printf ("OV %.3f+%.3f art%d -> %.3f art%d\n", e.beat, e.len, e.art, P.ev[i + 1].beat, P.ev[i + 1].art); } }
                if (e.beat < 0 || e.beat + e.len > P.len() + 1e-6) { ++over; if (std::getenv ("JDBG") && over < 6) std::printf ("FUORI %.4f+%.4f L %.1f\n", e.beat, e.len, P.len()); }
            }
        }
        std::printf ("GEN: %ld note, fuori scala %ld, sovrapposizioni non volute %ld, fuori registro %ld, glide %ld\n", n, out, over, range, glides);
        bad += (int) (out + over + range);
        for (int r : { 0, 6, 8, 10 })
        {
            std::printf ("DENSITA' %-15s", britOf (r).name);
            for (int d = 0; d <= 10; ++d) { BSettings S; S.rit = r; S.density = d / 10.0f; S.prog = { 0, 5, 2, 6 }; S.ghost = 0; S.mode = BASSO; auto P = generateBass (S); std::printf (" %3d", (int) P.ev.size()); }
            std::printf ("\n");
        }
    }
    if (mode == "preview" || mode == "all")
    {   // PROVA a trasporto fermo: deve suonare (tutti e tre i motori), anche senza playhead
        for (int md = 0; md < kBModes; ++md)
            for (int withHead = 0; withHead < 2; ++withHead)
            {
                auto p = mk (-1); p->setV ("mode", (float) md); p->setV ("play", 1); p->regenerate();
                Head h; h.playing = false; if (withHead) p->setPlayHead (&h);
                juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float pk = 0; int non = 0;
                for (int k = 0; k < 400; ++k) { m.clear(); p->processBlock (b, m); for (int i = 0; i < 512; ++i) pk = std::max (pk, std::abs (b.getSample (0, i))); for (const auto mm : m) non += mm.getMessage().isNoteOn(); }
                p->setPlayHead (nullptr);
                std::printf ("PROVA %s %s: picco %.3f note MIDI %d %s\n", bmodeName (md), withHead ? "playhead fermo" : "senza playhead", pk, non, pk > 0.02f ? "" : "  <-- !!");
                if (pk <= 0.02f) ++bad;
            }
    }
    if (mode == "render" || mode == "all")
    {
        for (int i = 0; i < (int) presets().size(); ++i)
        {
            auto r = run (*mk (i), 8.0, 512), r2 = run (*mk (i), 8.0, 300, true);
            std::sort (r.midi.begin(), r.midi.end()); std::sort (r2.midi.begin(), r2.midi.end());
            int notes = 0; for (auto& m : r.midi) notes += m.second.startsWith ("Note on");
            const bool same = r.midi == r2.midi; float diff = 0; for (size_t k = 0; k < r.L.size(); ++k) diff = std::max (diff, std::abs (r.L[k] - r2.L[k]));
            const float pk = peakOf (r.L);
            const bool ok = finite (r.L) && pk < 1.0f && pk > 0.02f && same && notes > 0 && diff < 1e-3f;
            if (! ok) ++bad;
            std::printf ("%-26s note %3d  picco %5.1f dB  cpu %5.2f%%  MIDI uguale %s  audio diff %.1e %s\n", presets()[(size_t) i].name, notes, juce::Decibels::gainToDecibels (pk), r.cpu, same ? "SI" : "NO", diff, ok ? "" : "  <-- !!");
        }
    }
    if (mode == "clicks" || mode == "all")
    {   // nota tenuta per ogni motore, salto dei parametri del suono a 1 secondo
        for (int md = 0; md < kBModes; ++md)
            for (auto* id : { "tone", "drive", "decay", "punch", "vol", "listen" })
            {
                auto hold = [&] (bool jump)
                {
                    auto p = mk (-1); p->setV ("live", 0); p->setV ("mode", (float) md); p->setV ("decay", 1.0f);
                    juce::AudioBuffer<float> b (2, 256); std::vector<float> o;
                    for (int blk = 0; blk < 2 * 48000 / 256; ++blk)
                    {
                        juce::MidiBuffer m; if (blk == 0) m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0);
                        if (jump && blk == 48000 / 256) { auto* prm = p->apvts.getParameter (id); prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f); }
                        p->processBlock (b, m); for (int i = 0; i < 256; ++i) o.push_back (b.getSample (0, i));
                    }
                    return o;
                };
                const auto r = hold (true);
                // un click e' un picco della derivata seconda nel punto del salto piu' alto del suono stabile prima e dopo
                const float c0 = d2 (r, 47900, 52000), cb = std::max (d2 (r, 30000, 46000), d2 (r, 52000, 60000));
                const bool ok = c0 <= cb * 1.15f + 1e-5f; if (! ok) ++bad;
                if (! ok && std::getenv ("JDBG")) { for (size_t w = 44000; w < 64000; w += 1000) std::printf ("   %zu %.5f\n", w, d2 (r, w, w + 1000)); }
                std::printf ("click %-6s %-7s scatto %.5f  suono %.5f %s\n", bmodeName (md), id, c0, cb, ok ? "ok" : "<-- CLICK");
            }
        // glide e note ribattute nel 808: niente salti
        auto p = mk (3); auto r = run (*p, 6.0, 256);
        float rms = 0; for (float x : r.L) rms += x * x; rms = std::sqrt (rms / (float) r.L.size());
        std::printf ("808 drill slide: picco %.1f dB, rms %.1f dB, derivata seconda massima %.4f\n", juce::Decibels::gainToDecibels (peakOf (r.L)), juce::Decibels::gainToDecibels (rms), d2 (r.L, 0, r.L.size()));
    }
    if (mode == "alias" || mode == "all")
    {   // synth con drive e risonanza su una nota acuta: energia fuori dalle armoniche
        for (int md : { B808, SYNTH })
        {
            auto p = mk (-1); p->setV ("live", 0); p->setV ("mode", (float) md); p->setV ("drive", 1.0f); p->setV ("tone", 1.0f); p->setV ("punch", 0.0f);
            juce::AudioBuffer<float> b (2, 48000); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, md == B808 ? 48 : 60, (juce::uint8) 100), 0);
            p->processBlock (b, m);
            std::vector<float> d (65536, 0); for (int i = 0; i < 32768; ++i) d[(size_t) i] = b.getSample (0, i + 9600) * (0.5f - 0.5f * std::cos (6.2831853f * i / 32767.0f));
            juce::dsp::FFT fft (15); fft.performFrequencyOnlyForwardTransform (d.data());
            const double f0 = 440 * std::pow (2.0, ((md == B808 ? 48 : 60) - 69) / 12.0) * (md == SYNTH ? 0.5 : 1.0); double harm = 0, rest = 0;
            for (int k = 4; k < 16384; ++k) { const double f = k * 48000.0 / 32768, h = f / f0, e = d[(size_t) k] * d[(size_t) k]; if (std::abs (h - std::round (h)) < 0.03) harm += e; else rest += e; }
            std::printf ("alias %s: non armonico %.1f dB sotto\n", bmodeName (md), 10 * std::log10 (harm / (rest + 1e-12)));
        }
    }
    if (mode == "edit" || mode == "all")
    {
        auto p = mk (1); auto P = *p->part(); const size_t n0 = P.ev.size();
        P.ev.erase (P.ev.begin()); p->commitEdit (P); p->regenerate();
        const bool kept = p->edited() && p->part()->ev.size() == n0 - 1;
        juce::MemoryBlock mb; p->getStateInformation (mb); auto q = mk (-1); q->setStateInformation (mb.getData(), (int) mb.getSize());
        const bool saved = q->edited() && q->part()->ev.size() == n0 - 1;
        p->undo.beginNewTransaction(); p->setProg ({ 0, 3, 4, 0 }); p->regenerate(); const bool gone = ! p->edited();
        p->undo.undo(); p->regenerate(); const bool back = p->edited();
        std::printf ("MODIFICHE: restano %s, salvate %s, via se cambi il giro %s, tornano con annulla %s\n", kept ? "si" : "NO", saved ? "si" : "NO", gone ? "si" : "NO", back ? "si" : "NO");
        if (! (kept && saved && gone && back)) ++bad;
        auto f = p->exportMidi(); juce::FileInputStream in (f); juce::MidiFile mf; const bool rd = mf.readFrom (in);
        std::printf ("MIDI: %s letto %s\n", f.getFileName().toRawUTF8(), rd ? "si" : "NO"); if (! rd) ++bad;
    }
    if (mode == "pezzi" || mode == "all")
    {   // due plugin collegati: uno carica un pezzo, l'altro prende la sua parte dello stesso pezzo; cambia il genere e l'altro si veste; nessun rimbalzo
        auto chk = [&bad] (bool ok, const char* s) { std::printf ("%s PEZZI: %s\n", ok ? "ok" : "!!", s); bad += ! ok; }; const auto dir0 = gtr::partsDir(); gtr::partsDir() = juce::File ("/tmp/jparti"); gtr::partsDir().deleteRecursively(); gtr::partsDir().createDirectory();
        {
            Processor A, B2; auto go = [] (Processor& p) { p.regenerate(); }; A.duo.open(); B2.duo.open(); go (A); go (B2); A.loadPiece ("DRILL | Brixton"); go (A); auto lp = gtr::readPart (gtr::partFile (A.duo.myId())); chk (lp.ok && lp.piece == "DRILL | Brixton", "il nome del pezzo viaggia col collegamento");
            chk (B2.duo.hearLive (lp), "ascolta"); go (B2); chk (B2.piece() == "DRILL | Brixton" && B2.vi ("key") == A.vi ("key") && B2.vi ("genre") == gtr::DRILL, "collegandosi prende la sua parte"); juce::Thread::sleep (30);
            A.loadPiece ("LO-FI | Neve"); go (A); B2.duo.tick(); chk (B2.piece() == "LO-FI | Neve" && B2.vi ("key") == 8 && B2.vi ("scale") == gtr::MAGGIORE, "cambia pezzo e lo segue"); const auto k = A.settingsKey(); A.duo.tick(); chk (A.settingsKey() == k, "chi ha scelto resta com'e'");
            const int d0 = B2.vi ("density"); B2.setV ("density", 0.8f); go (B2); juce::Thread::sleep (30); A.setV ("dyn", 0.3f); go (A); B2.duo.tick(); chk (std::abs (B2.v ("density") - 0.8f) < 0.01f, "se poi la ritocchi, i ritocchi restano"); juce::ignoreUnused (d0); juce::Thread::sleep (30);
            const auto s0 = B2.settingsKey(); A.curPreset = -1; A.setV ("genre", (float) gtr::HOUSE); A.generaGiro(); A.vestiGenere(); go (A); B2.duo.tick(); chk (B2.vi ("genre") == gtr::HOUSE && B2.settingsKey() != s0 && B2.piece().isEmpty(), "cambia genere e si veste"); chk (B2.vi ("mode") == SYNTH, "house = synth");
            for (int sp : { 1, 2, 0 }) { B2.setSpazio (sp); go (B2); chk (B2.spazio() == sp && ! B2.part()->ev.empty(), sp == 1 ? "RADA" : sp == 2 ? "RICAMATA" : "PIENA"); }
            // ogni genere, ogni spazio, ogni modo: si suona, resta in scala
            int out = 0, empty = 0; double dens[3] {}; int cnt = 0; for (int g = 0; g < gtr::kGenres; ++g) { A.setV ("genre", (float) g); A.setV ("scale", (float) (g % 6)); A.setV ("borrow", 0); A.setSpazio (0); A.generaGiro(); A.vestiGenere(); for (int sp = 0; sp < 3; ++sp) { A.setSpazio (sp); go (A); auto P = A.part(); empty += P->ev.size() < 2; std::set<int> on; const auto ss = gtr::scaleSet (A.vi ("key"), A.vi ("scale")); for (auto& e : P->ev) { if (! e.mute) { out += ! ss[(size_t) (e.note % 12)]; on.insert ((int) std::lround (e.beat * 4)); } } dens[sp] += (double) on.size() / P->bars; } ++cnt; }
            std::printf ("   attacchi a battuta: piena %.1f  rada %.1f  ricamata %.1f\n", dens[0] / cnt, dens[1] / cnt, dens[2] / cnt); chk (out == 0 && empty == 0 && dens[1] < dens[0] * 0.6 && dens[2] < dens[0], "26 generi x piena, rada, ricamata: tutto in scala");
        }
        gtr::partsDir().deleteRecursively(); gtr::partsDir() = dir0;
    }
    if (mode == "sezioni" || mode == "all") bad += gtr::sezCheck (mk, presets(), argc > 2 ? juce::String (argv[2]) : juce::String(), argc > 2);
    if (mode == "canzone" || mode == "all") bad += gtr::canzCheck (mk, presets());
    if (mode == "forma") { gtr::formaDump (mk, presets(), argv[2]); return 0; }
    if (mode == "canta") { for (int i = 0; i < (int) presets().size(); ++i) if (juce::String (presets()[(size_t) i].name) == argv[2]) { auto p = mk (i); if (argc > 5) p->canz.put ("forma", argv[5]); if (auto* e = std::getenv ("JINTRO")) { p->canz.setVar (gtr::SZ_INTRO, std::atoi (e)); std::printf ("%s\n", gtr::introOf (p->canz.intro()).name); } return gtr::cantaWav (*p, std::atof (argv[3]), juce::File (argv[4])) ? 0 : 1; } return 1; }
    if (mode == "songs" || mode == "all") bad += gtr::songCheck (mk, presets(), mode == "songs");
    if (mode == "duo")
    {   // duo <preset> <bpm> <uscita.wav> <midi da ascoltare o -> <relazione> [parametro valore]...
        auto p = mk (std::atoi (argv[2])); const double bpm = std::atof (argv[3]); p->uiBpm = bpm; for (int i = 7; i + 1 < argc; i += 2) p->setV (argv[i], (float) std::atof (argv[i + 1]));
        if (juce::String (argv[5]) != "-") { std::printf ("%s\n", p->duo.hearFile (juce::File (argv[5])) ? p->duo.status.toRawUTF8() : "NON LETTO"); p->setV ("rel", (float) std::atoi (argv[6])); p->setV ("relAmt", 0.85f); }
        p->regenerate(); p->duo.open(); juce::String cs; for (auto& c : p->part()->chords) cs << c.name << " "; std::printf ("%s| note %d | MIDI %s\n", cs.toRawUTF8(), (int) p->part()->ev.size(), p->exportMidi().getFullPathName().toRawUTF8());
        struct PH : juce::AudioPlayHead { double ppq = 0, bpm = 120; juce::Optional<PositionInfo> getPosition() const override { PositionInfo q; q.setIsPlaying (true); q.setPpqPosition (ppq); q.setBpm (bpm); return q; } } ph; ph.bpm = bpm; p->setPlayHead (&ph);
        const int N = (int) (p->part()->len() * 60.0 / bpm * 48000); juce::AudioBuffer<float> all (2, N), b (2, 512); all.clear(); juce::MidiBuffer m; for (int s = 0; s + 512 <= N; s += 512) { ph.ppq = s / 48000.0 * bpm / 60.0; b.clear(); m.clear(); p->processBlock (b, m); for (int c = 0; c < 2; ++c) all.copyFrom (c, s, b, c, 0, 512); } p->setPlayHead (nullptr);
        juce::File f (argv[4]); f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream()); std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), 48000, 2, 24, {}, 0)); os.release(); wr->writeFromAudioSampleBuffer (all, 0, N); return 0;
    }
    if (mode == "snap")
    {
        auto p = mk (std::getenv ("JPRESET") ? std::atoi (std::getenv ("JPRESET")) : 2);
        run (*p, 1.3, 512);
        if (auto* t = std::getenv ("JTHEME")) skin::cur() = std::atoi (t);
        if (std::getenv ("JFOLLOW")) { p->setFollow (true); p->regenerate(); }
        if (auto* e = std::getenv ("JEAR")) { p->duo.hearFile (juce::File (e)); p->regenerate(); }
        if (auto* e = std::getenv ("JNAME")) for (int i = 0; i < (int) presets().size(); ++i) if (juce::String (presets()[(size_t) i].name) == e) p->loadPreset (i);
        if (auto* e = std::getenv ("JSEZ")) { p->regenerate(); p->canz.vai (std::atoi (e)); p->regenerate(); if (std::getenv ("JFIX")) p->canz.fissaOno (gtr::SZ_STROFA); if (std::getenv ("JSONG")) { p->canz.setSuona (true); p->regenerate(); p->uiPlaying = true; p->canz.uiSez = gtr::SZ_RIT; p->canz.uiQui = 14.0; } }
        Editor ed (*p); if (std::getenv ("JOVER")) ed.ear.over = true; if (std::getenv ("JBROWSE")) ed.browser.open(); if (std::getenv ("JGRID")) ed.gridEdit = true;
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        juce::File f (argc > 2 ? argv[2] : "/tmp/bass.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    if (mode == "feel" || mode == "all")
    {   // carattere della linea: stile classico contro frase, per genere
        struct C { int g, md, style; const char* nm; };
        for (auto c : { C { POP, BASSO, 0, "POP OTTAVI (vecchio)" }, C { POP, BASSO, 8, "POP CANTATO" }, C { BOOMBAP, BASSO, 4, "WALKING (vecchio)" }, C { BOOMBAP, BASSO, 11, "BOOM BAP" },
                        C { BOOMBAP, BASSO, 9, "HIP HOP" }, C { LOFI, BASSO, 3, "R&B (vecchio)" }, C { LOFI, BASSO, 10, "LO-FI PIGRO" }, C { TRAP, B808, 0, "TRAP LUNGO (vecchio)" }, C { TRAP, B808, 8, "808 CANTATO" }, C { GOSPEL, BASSO, 13, "GOSPEL" } })
        {
            long n = 0, rep = 0, step = 0, leap = 0; double distinct = 0, bars = 0; int parts = 0;
            for (int k = 0; k < 12; ++k) for (int sd = 1; sd <= 3; ++sd)
            {
                BSettings S; S.genre = c.g; S.mode = c.md; const auto& st = bstyles (c.md)[(size_t) c.style]; S.fig = st.fig; S.rit = st.rit; S.glide = st.glide; S.len = st.len;
                S.key = k; S.scale = k % 2 ? MINORE : MAGGIORE; S.bars = 8; S.seed = (juce::uint32) (sd * 977 + k); S.prog = progressions (c.g)[(size_t) (sd % (int) progressions (c.g).size())]; S.human = 0;
                auto P = generateBass (S); ++parts;
                std::set<int> d; std::set<juce::String> bs;
                for (size_t i = 0; i < P.ev.size(); ++i) { if (P.ev[i].mute) continue; ++n; d.insert (P.ev[i].note); if (i == 0) continue; const int iv = std::abs (P.ev[i].note - P.ev[i - 1].note); if (iv == 0) ++rep; else if (iv <= 2) ++step; else if (iv >= 5) ++leap; }
                for (int b = 0; b < 8; ++b) { juce::String key; for (auto& e : P.ev) if ((int) (e.beat / 4) == b) key << (e.note - (int) P.chords[(size_t) e.slot].root) << "@" << juce::roundToInt ((e.beat - b * 4) * 4) << " "; bs.insert (key); }
                distinct += (double) d.size(); bars += (double) bs.size();
            }
            std::printf ("FEEL %-22s ribattute %3.0f%%  per grado %3.0f%%  salti %3.0f%%  altezze diverse %4.1f  battute diverse (rispetto all'accordo) %.1f su 8\n", c.nm,
                         100.0 * rep / std::max (1L, n), 100.0 * step / std::max (1L, n), 100.0 * leap / std::max (1L, n), distinct / parts, bars / parts);
        }
    }
    if (mode == "link" || mode == "all")
    {   // SEGUI GUITAR: il giro scritto da Guitar arriva in Bass, con l'accordo cambiato e quello spostato
        jplink::Giro g; g.key = 2; g.scale = MAGGIORE; g.genre = POP; g.mood = 0; g.bars = 3; g.perBar = 0; g.color = 0; g.half = 0;
        g.prog = "0,4,5,3"; g.slotOv = "6:1"; g.slotOff = "3:-2"; g.chords = "D A Bm G D A Em G";
        const bool w = jplink::write (g);
        Processor p; p.setFollow (true); p.regenerate(); auto P = p.part();
        const bool ok = w && p.vi ("key") == 2 && p.vi ("scale") == MAGGIORE && P->chords.size() == 8 && P->chords[6].name.startsWith ("Em") && std::abs (P->chordAt[3] - 11.5) < 0.01;
        double f3 = 1e9; for (auto& e : P->ev) if (e.slot == 3) f3 = std::min (f3, e.beat);
        const bool ok2 = ok && std::abs (f3 - 11.5) < 0.05;
        double first = 1e9; for (auto& e : P->ev) if (e.slot == 3) first = std::min (first, e.beat);
        std::printf ("SEGUI GUITAR: giro arrivato %s, accordi %s %s %s %s %s %s %s %s, accordo 4 a %.2f (prima nota %.2f), stato '%s'\n", ok ? "si" : "NO",
                     P->chords[0].name.toRawUTF8(), P->chords[1].name.toRawUTF8(), P->chords[2].name.toRawUTF8(), P->chords[3].name.toRawUTF8(), P->chords[4].name.toRawUTF8(), P->chords[5].name.toRawUTF8(), P->chords[6].name.toRawUTF8(), P->chords[7].name.toRawUTF8(),
                     P->chordAt[3], first, p.linkStatus.toRawUTF8());
        if (! ok2) ++bad;
        p.setFollow (false);
    }
    std::printf (bad ? "\nPROBLEMI: %d\n" : "\nTUTTO OK\n", bad);
    return bad ? 1 : 0;
}
