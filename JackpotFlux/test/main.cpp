#include "../Source/FluxProcessor.h"
#include "../Source/FluxEditor.h"
#include <map>
using namespace flux;
struct PH : juce::AudioPlayHead
{
    double ppq = 0, bpm = 140; bool play = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (play); p.setPpqPosition (ppq); p.setBpm (bpm); return p; }
};
struct Count { int on[17] {}, off[17] {}; int total() const { int t = 0; for (int c = 1; c <= 16; ++c) t += on[c]; return t; } };
static Count run (Processor& p, int bars, juce::uint32* hash = nullptr)
{
    PH ph; p.setPlayHead (&ph); p.prepareToPlay (48000, 512);
    Count c; juce::AudioBuffer<float> b (2, 512); juce::uint32 h = 0;
    const int blocks = (int) (bars * 4 * 60.0 / 140 * 48000 / 512);
    for (int k = 0; k < blocks; ++k)
    {
        ph.ppq = k * 512 / 48000.0 * 140 / 60; juce::MidiBuffer m; p.processBlock (b, m);
        for (auto ev : m) { auto msg = ev.getMessage(); if (msg.isNoteOn()) { c.on[msg.getChannel()]++; h = hsh (h, (juce::uint32) msg.getNoteNumber(), (juce::uint32) (k * 512 + ev.samplePosition), (juce::uint32) msg.getVelocity()); } else if (msg.isNoteOff()) c.off[msg.getChannel()]++; }
    }
    ph.play = false; { juce::MidiBuffer m; p.processBlock (b, m); for (auto ev : m) if (ev.getMessage().isNoteOff()) c.off[ev.getMessage().getChannel()]++; }
    p.setPlayHead (nullptr); if (hash) *hash = h; return c;
}
static void show (const char* t, const Count& c) { std::printf ("%-28s", t); for (int l = 0; l < NL; ++l) std::printf (" %s=%d", laneName (l), c.on[l + 1]); std::printf ("  tot %d\n", c.total()); }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gi;
    Processor p;
    juce::uint32 h1, h2;
    auto c = run (p, 8, &h1); show ("TRAP, macro di partenza", c);
    int on = 0, off = 0; for (int i = 1; i <= 16; ++i) { on += c.on[i]; off += c.off[i]; } std::printf ("note on %d, note off %d (devono pareggiare o off >= on)\n", on, off);
    run (p, 8, &h2); std::printf ("stesso seme due volte: %s\n", h1 == h2 ? "identico" : "DIVERSO");
    p.setV ("density", 0.1f); show ("DENSITY 10%", run (p, 8));
    p.setV ("density", 0.9f); show ("DENSITY 90%", run (p, 8));
    p.setV ("density", 0.5f); p.setV ("space", 0.9f); show ("SPACE 90%", run (p, 8));
    p.setV ("space", 0.0f); p.setV ("movement", 0.9f); p.setV ("energy", 0.9f); show ("MOVEMENT + ENERGY 90%", run (p, 8));
    p.variate(); juce::uint32 h3; run (p, 8, &h3); std::printf ("dopo VARIATE: %s\n", h3 != h2 ? "cambia" : "uguale");
    p.loadStarter (DRILL, 0, true); p.setV ("movement", 0.3f); p.setV ("energy", 0.5f); show ("DRILL in C minore", run (p, 8));
    // le note pitchate devono stare nella scala di Do minore
    { auto S = p.snap(); int out = 0; static const bool inS[12] = { 1,0,1,1,0,1,0,1,1,0,1,0 }; for (int l : { BASS, MEL, COUNTER }) for (auto& n : S->lane[(size_t) l]) if (! inS[n.note % 12]) ++out; std::printf ("note fuori scala nel pattern: %d\n", out); }
    p.loadStarter (BOOMBAP, 9, true); show ("BOOM BAP", run (p, 8));
    auto f = p.exportMidi (8); std::printf ("MIDI: %s (%d byte)\n", f.getFileName().toRawUTF8(), (int) f.getSize());
    std::printf ("import corsia MELODIA dal file esportato: %s\n", p.importLane (MEL, f) ? "ok" : "no");
    p.loadStarter (TRAP, 9, true);
    {   // ogni note-on ha il suo note-off dopo, mai una nota tagliata da un note-off vecchio; MIDI identico con buffer irregolari
        auto check = [&] (int blk, bool uneven, juce::uint32& h)
        {
            Processor q; q.setV ("density", 0.95f); q.setV ("energy", 0.9f); q.setV ("movement", 0.9f); PH ph; q.setPlayHead (&ph); q.prepareToPlay (48000, 4096);
            juce::Random rb (5); std::map<int, int> open; int bad = 0; juce::int64 t = 0; h = 0;
            while (t < (juce::int64) (48000 * 30))
            {
                const int n = uneven ? 1 + rb.nextInt (blk) : blk; ph.ppq = t / 48000.0 * 140 / 60;
                juce::AudioBuffer<float> b (2, n); juce::MidiBuffer m; q.processBlock (b, m);
                for (auto ev : m) { auto msg = ev.getMessage(); const int k = msg.getChannel() * 128 + msg.getNoteNumber();
                    if (msg.isNoteOn()) { if (open[k] > 0) ++bad; open[k]++; h = hsh (h, (juce::uint32) k, (juce::uint32) (t + ev.samplePosition)); }
                    else if (msg.isNoteOff() && open[k] > 0) open[k]--; }
                t += n;
            }
            q.setPlayHead (nullptr); return bad;
        };
        juce::uint32 ha, hb; const int b1 = check (512, false, ha), b2 = check (512, true, hb);
        std::printf ("note riaccese senza chiudere: %d / %d, MIDI con buffer irregolari: %s\n", b1, b2, ha == hb ? "identico" : "DIVERSO");
    }
    {   // suono interno: si sente, resta sotto 0 dB, identico con buffer irregolari, CPU; tastiera: il beat segue la nota tenuta
        auto audio = [] (int blk, bool uneven, std::vector<float>& out, int hold)
        {
            Processor q; q.setV ("density", 0.8f); q.setV ("energy", 0.8f); PH ph; q.setPlayHead (&ph); q.prepareToPlay (48000, 4096);
            juce::Random rb (9); juce::int64 t = 0; out.clear(); int notes808 = 0, sum808 = 0;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            while (t < (juce::int64) (48000 * 10))
            {
                const int n = uneven ? 1 + rb.nextInt (blk) : blk; ph.ppq = t / 48000.0 * 140 / 60;
                juce::AudioBuffer<float> b (2, n); juce::MidiBuffer m; if (t == 0 && hold >= 0) m.addEvent (juce::MidiMessage::noteOn (1, hold, (juce::uint8) 100), 0);
                q.processBlock (b, m);
                for (int i = 0; i < n; ++i) out.push_back (b.getSample (0, i));
                for (auto ev : m) { auto msg = ev.getMessage(); if (msg.isNoteOn() && msg.getChannel() == 5) { ++notes808; sum808 += msg.getNoteNumber() % 12; } }
                t += n;
            }
            q.setPlayHead (nullptr); return std::make_pair ((juce::Time::getMillisecondCounterHiRes() - t0) / 100.0, notes808 > 0 ? (double) sum808 / notes808 : -1.0);
        };
        std::vector<float> a, b2, c2; const auto ra = audio (512, false, a, -1); audio (333, true, b2, -1); const auto rc = audio (512, false, c2, 64);
        float pk = 0, d = 0; bool fin = true; for (size_t i = 0; i < std::min ({ a.size(), b2.size(), (size_t) 480000 }); ++i) { pk = std::max (pk, std::abs (a[i])); d = std::max (d, std::abs (a[i] - b2[i])); fin &= std::isfinite (a[i]); }
        { size_t fi = 0; while (fi < std::min ({ a.size(), b2.size(), (size_t) 480000 }) && std::abs (a[fi] - b2[fi]) < 1e-6f) ++fi; std::printf ("prima differenza a %zu\n", fi); }
        std::printf ("SUONO: picco %.2f, finito %s, buffer irregolari diff %.1e, cpu %.2f%%\n", pk, fin ? "si" : "NO", d, ra.first);
        std::printf ("TASTIERA: 808 senza tastiera classe media %.2f, con MI tenuto %.2f\n", ra.second, rc.second);
    }
    {   // FASE 1: niente clip a 44.1k con macro al massimo e blocchi diversi, per ogni groove e con kit casuali (synth e cyber)
        const auto& D = jpg::dstyles(); float worst = 0; int nan = 0, silent = 0;
        for (int g = 0; g < (int) D.size(); ++g)
        {
            Processor q; q.loadGroove (g, -1, g % 12, g % 3 != 0, g % 5 == 0); q.setV ("sound", 1); q.setV ("density", 1); q.setV ("energy", 1); q.setV ("movement", 1); q.setV ("vol", 6);
            q.rng.setSeed (g); q.randomKit (0);
            PH ph; ph.bpm = 150; q.setPlayHead (&ph); const int blk = g % 3 == 0 ? 128 : g % 3 == 1 ? 512 : 1024; q.prepareToPlay (44100, blk);
            juce::int64 t = 0; float pk = 0;
            while (t < 44100 * 8) { juce::AudioBuffer<float> b (2, blk); b.clear(); juce::MidiBuffer m; ph.ppq = t / 44100.0 * 150 / 60; q.processBlock (b, m);
                for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < blk; ++i) { const float x = b.getSample (ch, i); if (! std::isfinite (x)) ++nan; pk = std::max (pk, std::abs (x)); } t += blk; }
            q.setPlayHead (nullptr); worst = std::max (worst, pk); if (pk < 0.05f) { ++silent; std::printf ("  muto: %s\n", D[(size_t) g].name); }
        }
        std::printf ("CLIP: %d groove, picco peggiore %.3f (limite 0.89), NaN %d, muti %d\n", (int) D.size(), worst, nan, silent);
    }
    {   // giri: note di 808/melodia/contro dentro la scala dichiarata del giro (gli interscambi della banca vengono contati a parte)
        int out = 0, tot = 0, gi = 0, melOut = 0; const auto& D = jpg::dstyles();
        for (int g = 0; g < (int) D.size(); ++g) for (int k : { 0, 7 })
        {
            Processor q; q.loadGroove (g, -1, k, true, false); auto S = q.snap(); ++gi;
            static const int mi[7] = { 0, 2, 3, 5, 7, 8, 10 }, ma[7] = { 0, 2, 4, 5, 7, 9, 11 };
            bool in[12] {}; for (int x : S->minor ? mi : ma) in[(S->key + x) % 12] = true;
            int o0 = out; for (int l : { BASS, CHORDS, GUITAR, PAD, ARP, MEL, COUNTER, CHOP }) for (auto& n : S->lane[(size_t) l]) { ++tot; if (! in[n.note % 12]) { ++out; if (l == MEL || l == ARP || l == COUNTER || l == CHOP) ++melOut; } }
            if (out > o0 && std::getenv ("JSCALA")) std::printf ("  %s / %s: %d\n", D[(size_t) g].name, giroName (q.giro < 0 ? autoGiro (g, true, q.seed.load()) : q.giro).toRawUTF8(), out - o0);
        }
        std::printf ("SCALA: %d pattern, %d note, fuori scala %d (%.1f%%), di cui in melodia/arpeggio/contro/chop %d\n", gi, tot, out, 100.0 * out / juce::jmax (1, tot), melOut);
        // quante note per corsia e quali corsie accese, per famiglia
        for (int fm = 0; fm < kFams; ++fm)
        {
            int cnt[NL] {}, on[NL] {}, nn = 0;
            for (int g = 0; g < (int) D.size(); ++g) if (famOf (D[(size_t) g]) == fm) { Processor q; q.loadGroove (g, -1, 2, true, false); auto S = q.snap(); ++nn; for (int l = 0; l < NL; ++l) { cnt[l] += (int) S->lane[(size_t) l].size(); on[l] += ! S->mute[(size_t) l]; } }
            std::printf ("  %-18s (%2d)", famName (fm), nn); for (int l = CHORDS; l <= CHOP; ++l) std::printf (" %s %d/%d", laneName (l), nn ? cnt[l] / nn : 0, on[l]); std::printf ("\n");
        }
    }
    {   // cronologia, casuale, export per corsia
        Processor q; q.rng.setSeed (3); const auto s0 = q.snap(); q.casuale (true); const auto s1 = q.snap(); q.casuale (false); const auto s2 = q.snap();
        q.histStep (-1); const bool b1 = q.snap() == s1; q.histStep (-1); const bool b0 = q.snap() == s0; q.histStep (1); q.histStep (1); const bool f2 = q.snap() == s2;
        std::printf ("STORIA: indietro %s %s, avanti %s (%d voci)\n", b1 ? "ok" : "NO", b0 ? "ok" : "NO", f2 ? "ok" : "NO", (int) q.hist.size());
        auto m1 = q.exportMidi (8, BASS), ma = q.exportMidi (8, -1);
        juce::MidiFile mf; { juce::FileInputStream is (m1); mf.readFrom (is); } juce::MidiFile mfa; { juce::FileInputStream is (ma); mfa.readFrom (is); }
        std::printf ("MIDI corsia: %s tracce %d | tutto: tracce %d\n", m1.getFileName().toRawUTF8(), mf.getNumTracks(), mfa.getNumTracks());
        q.uiBpm = 140; auto w1 = q.exportWav (8, KICK), wa = q.exportWav (8, -1);
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        for (auto& w : { w1, wa }) { std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (w)); if (! rd) { std::printf ("WAV non leggibile\n"); continue; }
            juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples); rd->read (&b, 0, b.getNumSamples(), 0, true, true);
            std::printf ("WAV %s: %.1f s, %d bit, picco %.3f\n", w.getFileName().toRawUTF8(), rd->lengthInSamples / rd->sampleRate, (int) rd->bitsPerSample, b.getMagnitude (0, b.getNumSamples())); }
        // stato: suoni e groove sopravvivono al salvataggio
        juce::MemoryBlock mb; q.getStateInformation (mb); Processor r; r.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = r.groove == q.groove && r.giro == q.giro; for (int l = 0; l < NL; ++l) { const auto& a = (*q.sounds())[(size_t) l]; const auto& b = (*r.sounds())[(size_t) l]; same &= a.kind == b.kind && a.synth == b.synth; }
        std::printf ("STATO suoni e groove: %s\n", same ? "ok" : "DIVERSO");
    }
    {   // VOCI: dopo un minuto di play ogni corsia suona ancora (le voci riusate ripartono da zero)
        int dead = 0; juce::String deadL;
        for (int solo = 0; solo < NL; ++solo)
        {
            Processor q; q.loadGroove (jpg::styleIndex ("Trap"), -1, 9, true, false); q.edit ([solo] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = l != solo; });
            PH ph; ph.bpm = 140; q.setPlayHead (&ph); q.prepareToPlay (44100, 512); double eFirst = 0, eLast = 0; juce::int64 t = 0;
            while (t < 44100 * 70) { juce::AudioBuffer<float> b (2, 512); b.clear(); juce::MidiBuffer m; ph.ppq = t / 44100.0 * 140 / 60; q.processBlock (b, m);
                double e = 0; for (int i = 0; i < 512; ++i) e += b.getSample (0, i) * b.getSample (0, i); if (t < 44100 * 10) eFirst += e; else if (t > 44100 * 60) eLast += e; t += 512; }
            q.setPlayHead (nullptr);
            if (eLast < eFirst * 0.3) { ++dead; deadL << laneName (solo) << " "; }
        }
        std::printf ("VOCI dopo 60 s: corsie che si spengono %d %s\n", dead, deadL.toRawUTF8());
    }
    {   // SUONI: frecce, cartella della corsia, cartella del kit, parti salvate
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("fluxkit"); dir.deleteRecursively(); dir.createDirectory();
        auto mk = [&dir] (const juce::String& name, float freq, bool noise)
        {
            juce::AudioBuffer<float> b (1, 9600); juce::Random r (1); for (int i = 0; i < 9600; ++i) b.setSample (0, i, (noise ? r.nextFloat() * 2 - 1 : std::sin (i * freq * 6.2831853f / 48000)) * std::exp (-i / 2000.0f) * 0.8f);
            auto f = dir.getChildFile (name); juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
            if (auto* w = wav.createWriterFor (os.get(), 48000, 1, 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> ww (w); ww->writeFromAudioSampleBuffer (b, 0, 9600); }
        };
        mk ("Kick Hard.wav", 55, false); mk ("Kick Soft.wav", 50, false); mk ("Snare Crack.wav", 200, true); mk ("Hat Closed.wav", 8000, true); mk ("Clap Wide.wav", 1000, true);
        Processor q; const int s0 = (*q.sounds())[KICK].synth; q.stepSound (KICK, 1); const int s1 = (*q.sounds())[KICK].synth;
        LaneSound ls = (*q.sounds())[KICK]; ls.folder = dir.getFullPathName(); q.setSound (KICK, ls); const auto v = q.folderFiles (KICK);
        q.stepSound (KICK, 1); const auto p1 = (*q.sounds())[KICK].path; q.stepSound (KICK, 1); const auto p2 = (*q.sounds())[KICK].path; q.stepSound (KICK, -1); const auto p3 = (*q.sounds())[KICK].path;
        const int nk = q.setKitFolder (dir); q.kitSource = 3; q.lockLane[HATS] = false; q.randomKit (3);
        std::printf ("SUONI: frecce synth %d->%d | cartella %d file, avanti %s, ancora %s, indietro torna %s | kit %d suoni (cassa %d, rullante %d, hat %d), cassa ora %s\n", s0, s1, (int) v.size(),
                     juce::File (p1).getFileName().toRawUTF8(), juce::File (p2).getFileName().toRawUTF8(), p3 == p1 ? "si" : "NO", nk, (int) q.kitPool[KICK].size(), (int) q.kitPool[SNARE].size(), (int) q.kitPool[HATS].size(),
                     juce::File ((*q.sounds())[SNARE].path).getFileName().toRawUTF8());
        q.loadGroove (jpg::styleIndex ("Trap"), -1, 9, true, false); const auto before = q.snap()->lane[MEL]; auto pf = q.savePart (MEL); q.rerollLane (MEL); q.importLane (MEL, pf);
        bool same = q.snap()->lane[MEL].size() == before.size(); for (size_t i = 0; same && i < before.size(); ++i) same = std::abs (q.snap()->lane[MEL][i].t - before[i].t) < 0.01f && q.snap()->lane[MEL][i].note == before[i].note;
        std::printf ("PARTI: salvata %s, ricaricata uguale %s, parti in elenco %d\n", pf.getFileName().toRawUTF8(), same ? "si" : "NO", (int) q.savedParts (MEL).size()); pf.deleteFile();
        juce::MemoryBlock mb; q.getStateInformation (mb); Processor r; r.setStateInformation (mb.getData(), (int) mb.getSize());
        std::printf ("STATO cartelle: corsia %s, kit %s\n", (*r.sounds())[KICK].folder == dir.getFullPathName() ? "ok" : "PERSA", r.kitFolder == dir.getFullPathName() && ! r.kitPool[KICK].empty() ? "ok" : "PERSA");
    }
    {   // GENERAZIONE 2: caratteri della melodia, varianti, sezioni diverse, consigli
        juce::String chs; int outS = 0, tot = 0;
        for (int k = 0; k < kMelChars; ++k)
        {
            Processor q; q.melCharSel = k; q.loadGroove (jpg::styleIndex ("Trap"), -1, 4, true, false); auto S = q.snap();
            int grace = 0; for (auto& n : S->lane[MEL]) { ++tot; outS += ! inScaleKey (S->key, S->minor, n.note); grace += n.len < 0.11f; }
            float mn = 999, mx = 0; for (auto& n : S->lane[MEL]) { mn = std::min (mn, (float) n.note); mx = std::max (mx, (float) n.note); }
            chs << melCharName (k) << " " << (int) S->lane[MEL].size() << "n/" << (int) (mx - mn) << "st  ";
        }
        std::printf ("CARATTERI: %s| fuori scala %d su %d\n", chs.toRawUTF8(), outS, tot);
        Processor q; q.loadGroove (jpg::styleIndex ("R&B"), -1, 2, true, false);
        q.makeVariants (MEL, 8); int diff = 0; for (auto& v : q.vars.v) diff += v[MEL] != q.vars.orig[MEL];
        q.auditionVariant (3); const bool aud = q.snap()->lane[MEL] == q.vars.v[3][MEL]; q.cancelVariants(); const bool back = q.snap()->lane[MEL] == q.vars.orig[MEL];
        q.makeVariants (-4, 4); q.auditionVariant (1); const bool drumsOk = q.snap()->lane[KICK] == q.vars.v[1][KICK]; const auto melKeep = q.snap()->lane[MEL]; q.keepVariant();
        std::printf ("VARIANTI: %d/8 diverse, ascolto %s, annulla torna %s, batteria %s, etichette: %s | %s\n", diff, aud ? "ok" : "NO", back ? "ok" : "NO", drumsOk ? "ok" : "NO", q.vars.label[0].toRawUTF8(), q.vars.label[1].toRawUTF8());
        // sezioni diverse: strofa, pre, bridge con parti loro
        auto same = [] (const std::vector<Note>& a, const std::vector<Note>& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); ++i) if (a[i].note != b[i].note || std::abs (a[i].t - b[i].t) > 0.01f) return false; return true; };
        auto m0 = q.snap(); juce::String sd;
        for (int s = 0; s < NSEC; ++s) { auto p = q.snapForSec (s); sd << secShort (s) << (same (p->lane[MEL], m0->lane[MEL]) ? "=" : "*") << (same (p->lane[KICK], m0->lane[KICK]) ? "=" : "*") << (same (p->lane[CHORDS], m0->lane[CHORDS]) ? "=" : "*") << " "; }
        std::printf ("SEZIONI (mel/cassa/accordi, * = parte propria, = = dal pattern dell'hook): %s\n", sd.toRawUTF8());
        { q.edit ([] (Snap& s) { s.lane[KICK].push_back ({ 31.5f, 0.2f, 36, 99 }); }); auto st = q.snapForSec (S_STROFA); bool has = false; for (auto& n : st->lane[KICK]) has |= n.vel == 99 && n.t > 31.4f;
          std::printf ("MODIFICA DEL PATTERN: arriva anche nella strofa (cassa condivisa) %s\n", has ? "si" : "NO"); }
        // nel brano intero: quante battute di melodia ripetono esattamente le stesse note
        { q.setSong (songForms()[0].parts); const int tb = songBars (*q.song()); std::map<juce::String, int> seen; int rep = 0;
          for (int b = 0; b < tb; ++b) { Macros M; BarCtx bc; q.barFor (b, M, bc, true); BarEvents be; renderBar (*q.snapForSec (bc.sec), M, q.seed.load() + bc.seedAdd, b, be, &bc);
            juce::String key; for (int k = 0; k < be.n; ++k) if (be.ev[k].lane == MEL || be.ev[k].lane == KICK || be.ev[k].lane == HATS) key << be.ev[k].lane << ":" << be.ev[k].note << "@" << juce::String (be.ev[k].t, 2) << " ";
            if (key.isNotEmpty() && seen[key]++ > 0) ++rep; }
          std::printf ("BRANO: %d battute, battute identiche a una gia' sentita %d, diverse %d\n", tb, rep, (int) seen.size()); }
        auto tp = q.tips(); std::printf ("CONSIGLI: %d", (int) tp.size()); for (auto& x : tp) std::printf (" | %s", x.text.substring (0, 50).toRawUTF8()); std::printf ("\n");
        juce::MemoryBlock mb; q.getStateInformation (mb); Processor r; r.setStateInformation (mb.getData(), (int) mb.getSize());
        bool st = true; for (int s = 0; s < NSEC; ++s) st &= same (r.snapForSec (s)->lane[MEL], q.snapForSec (s)->lane[MEL]);
        std::printf ("STATO sezioni %s\n", st ? "ok" : "DIVERSO");
    }
    {   // CATTURA del MIDI in ingresso, SAMPLE come parte principale, BATTERIA da uno stile
        Processor q; q.capState = 1; PH ph; ph.bpm = 100; q.setPlayHead (&ph); q.prepareToPlay (44100, 512);
        // una clip: accordi Am F C G una battuta ciascuno, ripetuti
        const int ch[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 48, 52, 55 }, { 55, 59, 62 } };
        juce::int64 t = 0; const double spb = 44100.0 * 60 / 100;
        while (t < (juce::int64) (spb * 4 * 9))
        {
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; ph.ppq = t / spb;
            for (int i = 0; i < 512; ++i) { const double beat = (t + i) / spb; const double fr = beat - std::floor (beat);
                if (std::fmod (beat, 4.0) < 1e-9 + 1.0 / spb || (fr < 1.0 / spb && ((int) std::floor (beat)) % 4 == 0)) { const int bar = ((int) std::floor (beat) / 4) % 4; for (int n : ch[bar]) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), i); }
                if (fr < 1.0 / spb && ((int) std::floor (beat)) % 4 == 3) { const int bar = ((int) std::floor (beat) / 4) % 4; for (int n : ch[bar]) m.addEvent (juce::MidiMessage::noteOff (1, n), i); } }
            q.processBlock (b, m); t += 512;
            if (q.capState.load() == 3) break;
        }
        q.setPlayHead (nullptr); const bool done = q.capState.load() == 3; q.finishCapture();
        juce::StringArray cs; for (auto& c2 : q.an.chords) cs.add (chordName (q.an.key, c2));
        std::printf ("CATTURA: finita %s, analisi %s, %s, giro %s\n", done ? "si" : "NO", q.an.ok ? anKindName (q.an.kind) : "NO", keyNameIt (q.an.key, q.an.minor).toRawUTF8(), cs.joinIntoString (" ").toRawUTF8());
        // sample come parte principale: un loop armonico audio di Flux stesso
        Processor a; a.loadGroove (jpg::styleIndex ("Boom Bap"), -1, 2, true, false); a.uiBpm = 90; a.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = ! (l == CHORDS || l == PAD); });
        auto w = a.exportWav (4, -1); const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("mio loop 90bpm.wav"); f.deleteFile(); w.copyFileTo (f);
        a.analyseFile (f); a.applyAnalysis (0, jpg::styleIndex ("Boom Bap")); auto S = a.snap();
        a.setV ("song", 1); a.setSong (songForms()[0].parts); int heard = 0, tb = songBars (*a.song()), transp = 0; a.setV ("movement", 1); a.setV ("space", 1);
        for (int b2 = 0; b2 < tb; ++b2) { Macros M; BarCtx bc; a.barFor (b2, M, bc); BarEvents be; renderBar (*a.snapForSec (bc.sec), M, 3, b2, be, &bc); for (int k = 0; k < be.n; ++k) if (be.ev[k].lane == CHOP) { ++heard; transp += be.ev[k].note != 60; } }
        std::printf ("SAMPLE: tipo %s, loop nel beat %s, suona in %d battute su %d del brano (attacchi), trasposto %d, accordi Flux spenti %s\n", anKindName (a.an.kind), S->chopLoop ? "si" : "NO", heard, tb, transp, S->mute[CHORDS] && S->mute[MEL] ? "si" : "NO");
        // batteria da uno stile: varianti con l'808 che segue
        Processor d; d.loadGroove (jpg::styleIndex ("Trap"), -1, 9, true, false); d.makeVariants (-4, 4, false, jpg::styleIndex ("Boom Bap")); d.auditionVariant (0);
        int with = 0; auto D2 = d.snap(); for (auto& bn : D2->lane[BASS]) { bool k = false; for (auto& x : D2->lane[KICK]) k |= std::abs (x.t - bn.t) < 0.3f; with += k; }
        std::printf ("BATTERIA DA STILE: %s, 808 sulla cassa %d/%d\n", d.vars.label[0].toRawUTF8(), with, (int) D2->lane[BASS].size()); d.keepVariant();
        {   // groove del sequencer del Sampler: preset scritti e numerati, VARIA sulle battute di fine frase
            Processor e; e.loadGroove (jpg::styleIndex ("Trap"), -1, 9, true, false); const auto melB = e.snap()->lane[MEL];
            const auto P = jps::presets (jpg::styleIndex ("Boom Bap")); int written = 0; for (auto& x : P) written += x.bank >= 0;
            int wi = -1; for (int k = 0; k < (int) P.size(); ++k) if (P[(size_t) k].bank >= 0) { wi = k; break; }
            e.loadDrumPreset (jpg::styleIndex ("Boom Bap"), P[(size_t) wi].bank, P[(size_t) wi].seed, P[(size_t) wi].name);
            auto E1 = e.snap(); int kk = (int) E1->lane[KICK].size(); int w808 = 0; for (auto& bn : E1->lane[BASS]) { bool k = false; for (auto& x : E1->lane[KICK]) k |= std::abs (x.t - bn.t) < 0.3f; w808 += k; }
            float lastK = 0; for (auto& x : E1->lane[KICK]) lastK = juce::jmax (lastK, x.t);
            const auto d1 = E1->lane; const auto out = e.varyDrums (0.75f, 0);
            auto E2 = e.snap(); int changedBars[8] = {}; 
            for (int l = KICK; l <= PERC; ++l) for (int b = 0; b < 8; ++b) { std::vector<Note> a1, a2; for (auto& n : d1[(size_t) l]) if ((int) (n.t / 4) == b) a1.push_back (n); for (auto& n : E2->lane[(size_t) l]) if ((int) (n.t / 4) == b) a2.push_back (n); changedBars[b] |= ! (a1 == a2); }
            juce::String cb; for (int b = 0; b < 8; ++b) cb << (changedBars[b] ? "*" : ".");
            e.varyDrums (0.75f, 0); auto E3 = e.snap(); int again = 0; for (int l = KICK; l <= PERC; ++l) again += ! (E3->lane[(size_t) l] == E2->lane[(size_t) l]);
            std::printf ("GROOVE SAMPLER: Boom Bap preset %d (scritti %d), '%s' cassa %d colpi fino a battito %.1f, 808 sulla cassa %d/%d, melodia uguale %s | %s | battute cambiate %s | rifatto: corsie diverse %d\n",
                         (int) P.size(), written, e.drumPresetName.toRawUTF8(), kk, lastK, w808, (int) E1->lane[BASS].size(), e.snap()->lane[MEL] == melB ? "si" : "NO", out.toRawUTF8(), cb.toRawUTF8(), again);
        }
        d.drumKit (0); d.drumKit (1); std::printf ("KIT: cyber cassa tipo %d\n", (*d.sounds())[KICK].kind);
    }
    {   // FASE 3: brano, passaggi, idee pronte, umanita', lucchetti, 8 battute
        Processor q; const auto& F = songForms();
        int bad = 0; for (auto& pr : fluxPresets()) if (jpg::styleIndex (pr.groove) < 0 || giroIndex (pr.giro) < 0) { ++bad; std::printf ("  idea rotta: %s (%s / %s)\n", pr.name, pr.groove, pr.giro); }
        std::printf ("IDEE: %d, rotte %d, forme del brano %d\n", (int) fluxPresets().size(), bad, (int) F.size());
        q.loadPreset (0); auto S = q.snap(); float mx = 0; for (auto& ln : S->lane) for (auto& n : ln) mx = std::max (mx, n.t);
        std::printf ("PATTERN: ultima nota a %.2f battiti (8 battute = 32)\n", mx);
        // ruoli: nella forma CLASSICA
        q.setSong (F[0].parts); int fills = 0, builds = 0, drops = 0; const int tot = songBars (*q.song());
        for (int b = 0; b < tot; ++b) { Macros M; BarCtx c; q.barFor (b, M, c, true); fills += c.role == R_FILL; builds += c.role == R_BUILD; drops += c.role == R_DROP; }
        std::printf ("BRANO CLASSICA: %d battute, fill %d, salite %d, arrivi %d\n", tot, fills, builds, drops);
        // intro senza cassa e 808, hook con piu' corsie della strofa
        auto lanesOn = [&] (int sec) { int n = 0; for (int l = 0; l < NL; ++l) n += ! q.sections[(size_t) sec].mute[(size_t) l]; return n; };
        std::printf ("CORSIE ACCESE: intro %d strofa %d pre %d hook %d bridge %d break %d outro %d | intro cassa %s 808 %s\n", lanesOn (S_INTRO), lanesOn (S_STROFA), lanesOn (S_PRE), lanesOn (S_HOOK), lanesOn (S_BRIDGE), lanesOn (S_BREAK), lanesOn (S_OUTRO),
                     q.sections[S_INTRO].mute[KICK] ? "spenta" : "ACCESA", q.sections[S_INTRO].mute[BASS] ? "spento" : "ACCESO");
        // il salto della salita: ultimo mezzo battito vuoto
        { Macros M; BarCtx c; int bb = -1; for (int b = 0; b < tot && bb < 0; ++b) { q.barFor (b, M, c, true); if (c.role == R_BUILD) bb = b; }
          BarEvents be; q.barFor (bb, M, c, true); renderBar (*q.snap(), M, q.seed.load(), bb, be, &c); int late = 0, sn = 0; for (int k = 0; k < be.n; ++k) { late += be.ev[k].t >= 3.5f; sn += be.ev[k].lane == SNARE; }
          std::printf ("SALITA (battuta %d): rullante %d colpi, note nell'ultimo mezzo battito %d\n", bb + 1, sn, late); }
        // export del brano
        q.uiBpm = 140; auto mf = q.exportMidi (BARS, -1, true); juce::MidiFile m2; { juce::FileInputStream is (mf); m2.readFrom (is); } double last = 0; for (int t = 0; t < m2.getNumTracks(); ++t) for (auto* ev : *m2.getTrack (t)) last = std::max (last, ev->message.getTimeStamp());
        std::printf ("MIDI BRANO: %s, fine a battuta %.1f\n", mf.getFileName().toRawUTF8(), last / 960.0 / 4.0);
        auto wf = q.exportWav (BARS, -1, true); { juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (wf)); if (rd) { juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples); rd->read (&b, 0, b.getNumSamples(), 0, true, true); std::printf ("WAV BRANO: %.1f s, picco %.2f\n", rd->lengthInSamples / rd->sampleRate, b.getMagnitude (0, b.getNumSamples())); } }
        // umanita': con 0 tutto in griglia, con 1 si sposta (la cassa no)
        { Macros M; M.human = 0; BarEvents a, b; renderBar (*q.snap(), M, 7, 0, a); M.human = 1; renderBar (*q.snap(), M, 7, 0, b); double mv = 0; int kickMoved = 0;
          for (int k = 0; k < a.n && k < b.n; ++k) { mv += std::abs (a.ev[k].t - b.ev[k].t); if (a.ev[k].lane == KICK && std::abs (a.ev[k].t - b.ev[k].t) > 1e-5f) ++kickMoved; }
          std::printf ("UMANITA': spostamento medio %.4f battiti, casse spostate %d\n", mv / std::max (1, a.n), kickMoved); }
        // lucchetti
        q.lockGroove = true; q.lockLane[MEL] = true; const int g0 = q.groove; const auto mel0 = q.snap()->lane[MEL]; q.casuale (true);
        bool same = q.snap()->lane[MEL].size() == mel0.size(); for (size_t i = 0; same && i < mel0.size(); ++i) same = q.snap()->lane[MEL][i].note == mel0[i].note && q.snap()->lane[MEL][i].t == mel0[i].t;
        std::printf ("LUCCHETTI: groove %s, melodia %s\n", q.groove == g0 ? "uguale" : "CAMBIATO", same ? "uguale" : "CAMBIATA");
        // stato del brano
        juce::MemoryBlock mb; q.getStateInformation (mb); Processor r; r.setStateInformation (mb.getData(), (int) mb.getSize());
        // ON/OFF: con il brano agisce sulla sezione, senza sul pattern; ottava
        { q.setV ("song", 1); const int sec = q.shownSection(); const bool a = q.laneOff (ARP); q.toggleLane (ARP); const bool b = q.laneOff (ARP);
          q.setV ("song", 0); const bool pat = q.snap()->mute[ARP]; q.toggleLane (ARP); const bool pat2 = q.snap()->mute[ARP];
          const int n0 = q.snap()->lane[MEL].empty() ? 0 : q.snap()->lane[MEL][0].note; q.octave (MEL, 1); const int n1 = q.snap()->lane[MEL].empty() ? 0 : q.snap()->lane[MEL][0].note;
          std::printf ("ON/OFF: brano sezione %d %s->%s | pattern %s->%s | ottava %d->%d\n", sec, a ? "off" : "on", b ? "off" : "on", pat ? "off" : "on", pat2 ? "off" : "on", n0, n1); }
        std::printf ("STATO brano %s, lucchetti %s\n", songBars (*r.song()) == tot ? "ok" : "DIVERSO", r.lockLane[MEL] && r.lockGroove ? "ok" : "PERSI");
    }
    if (std::getenv ("JENG"))
    {
        for (float fxv : { 0.0f, 1.0f })
        {
            auto e = std::make_unique<Engine>(); e->prepare (48000); auto s = std::make_shared<Sounds>(); e->setSounds (s); e->master = 0.35f; e->bpm = 120; e->fx = fxv; e->begin();
            std::vector<float> L (48000 * 12), R (48000 * 12); int cur = 0;
            for (int k = 0; k < 24; ++k) { const int at = k * 24000; e->render (L.data() + cur, R.data() + cur, at - cur); cur = at; e->trigger (KICK, 36, 110, 4800); if (k % 2 == 0) std::printf ("[g %.3f] ", e->gainReduction()); }
            e->render (L.data() + cur, R.data() + cur, (int) L.size() - cur);
            std::printf ("fx %.0f:", fxv); for (int sec = 0; sec < 12; ++sec) { float m = 0; bool nan = false; for (int i = sec * 48000; i < (sec + 1) * 48000; ++i) { m = std::max (m, std::abs (L[(size_t) i])); nan |= ! std::isfinite (L[(size_t) i]); } std::printf (" %.3f%s", m, nan ? "N" : ""); } std::printf ("\n");
        }
        return 0;
    }
    if (std::getenv ("JWAVDBG"))
    {
        const int g = std::atoi (std::getenv ("JWAVDBG"));
        Processor q; q.loadGroove (g, -1, 3, true, false); q.uiBpm = 120;
        q.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = l > PERC; });
        { auto S = q.snap(); std::printf ("note per battuta:"); for (int b = 0; b < 8; ++b) { Macros M; BarCtx bc; q.barFor (b, M, bc); BarEvents be; renderBar (*S, M, q.seed.load(), b, be, &bc); std::printf (" %d", be.n); } std::printf ("\n");
          int pb[8] {}; for (int l = 0; l <= PERC; ++l) for (auto& n : S->lane[(size_t) l]) pb[juce::jlimit (0, 7, (int) (n.t / 4))]++; std::printf ("pattern:"); for (int x : pb) std::printf (" %d", x); std::printf ("\n"); }
        for (int solo : { -1, (int) KICK, (int) SNARE, (int) HATS, (int) PERC })
        {
            auto w = q.exportWav (8, solo); juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (w));
            juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples); rd->read (&b, 0, b.getNumSamples(), 0, true, true);
            std::printf ("%-6d", solo); for (int s = 0; s + 48000 <= b.getNumSamples(); s += 48000) std::printf (" %.3f", b.getMagnitude (0, s, 48000)); std::printf ("\n");
        }
        return 0;
    }
    if (std::getenv ("JMODE"))
    {   // modi: giro e melodie restano nel modo
        const auto& D = jpg::dstyles();
        for (int md = 1; md < kModes; ++md)
        {
            int out = 0, n = 0; juce::StringArray giri;
            for (int g = 0; g < (int) D.size(); g += 2)
            {
                Processor q; q.scaleMode = md; q.loadGroove (g, -1, 2, modeMinor (md, true), false); auto S = q.snap();
                const int* ms = modeSteps (S->minor, S->mode); bool in[12] {}; for (int k = 0; k < 7; ++k) in[(S->key + ms[k]) % 12] = true;
                for (int l = BASS; l < NL; ++l) if (l != CHOP) for (auto& x : S->lane[(size_t) l]) { ++n; out += ! in[x.note % 12]; }
                if (g < 8) { juce::StringArray cs; for (int k = 0; k < 4; ++k) { int lo = 127; for (auto& x : S->lane[CHORDS]) if (x.t >= k * 4.0f && x.t < k * 4.0f + 0.1f) lo = juce::jmin (lo, x.note); if (lo < 127) cs.add (juce::MidiMessage::getMidiNoteName (lo, true, false, 3)); } giri.add (cs.joinIntoString ("-")); }
            }
            std::printf ("MODO %-9s note fuori dal modo %d su %d | bassi degli accordi: %s\n", modeName (md), out, n, giri.joinIntoString ("  ").toRawUTF8());
        }
        Processor a; a.scaleMode = MO_LIDIA; a.loadGroove (3, -1, 0, false, false); juce::MemoryBlock mb; a.getStateInformation (mb);
        Processor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        std::printf ("PROGETTO: modo salvato %s, note uguali %s\n", b.scaleMode == MO_LIDIA && b.snap()->mode == MO_LIDIA ? "ok" : "NO", b.snap()->lane[MEL] == a.snap()->lane[MEL] ? "ok" : "NO"); std::printf ("  mel %d vs %d, primo t %.4f vs %.4f note %d vs %d\n", (int) a.snap()->lane[MEL].size(), (int) b.snap()->lane[MEL].size(), a.snap()->lane[MEL][0].t, b.snap()->lane[MEL][0].t, a.snap()->lane[MEL][0].note, b.snap()->lane[MEL][0].note);
        return 0;
    }
    if (std::getenv ("JMAC"))
    {   // le macro sulle parti melodiche
        const auto& D = jpg::dstyles(); const char* nm[NL] = { "KICK", "SNARE", "HATS", "PERC", "808", "ACCORDI", "CHITARRA", "PAD", "ARP", "MEL", "CONTRO", "CHOP" };
        struct St { double n = 0, vel = 0, len = 0, oct = 0; };
        auto run = [&] (Macros M) { std::array<St, NL> r {}; for (int g = 0; g < (int) D.size(); g += 3) { Processor q; q.loadGroove (g, -1, 0, true, false); auto S = q.snap(); BarEvents be;
            for (int b = 0; b < 16; ++b) { renderBar (*S, M, 77u, b, be); for (int k = 0; k < be.n; ++k) { auto& e = be.ev[k]; auto& x = r[(size_t) e.lane]; x.n += 1; x.vel += e.vel; x.len += e.len; x.oct += e.note; } } }
            for (auto& x : r) if (x.n > 0) { x.vel /= x.n; x.len /= x.n; x.oct /= x.n; } return r; };
        Macros base; base.human = 0; auto B = run (base);
        Macros d1 = base; d1.density = 1; auto Dn = run (d1); Macros d0 = base; d0.density = 0; auto Dl = run (d0);
        Macros e1 = base; e1.energy = 1; auto E1 = run (e1); Macros e0 = base; e0.energy = 0.1f; auto E0 = run (e0);
        Macros m1 = base; m1.movement = 1; auto Mv = run (m1);
        for (int l = 0; l < NL; ++l) std::printf ("%-8s note %5.0f | density0 %5.0f density1 %5.0f | energia bassa len %.2f vel %3.0f, alta len %.2f vel %3.0f note %5.0f (base len %.2f vel %3.0f) | movement altezza media %+.2f\n", nm[l],
            B[(size_t) l].n, Dl[(size_t) l].n, Dn[(size_t) l].n, E0[(size_t) l].len, E0[(size_t) l].vel, E1[(size_t) l].len, E1[(size_t) l].vel, E1[(size_t) l].n, B[(size_t) l].len, B[(size_t) l].vel, Mv[(size_t) l].oct - B[(size_t) l].oct);
        return 0;
    }
    if (std::getenv ("JCOH"))
    {   // COERENZA: quello che Flux genera intorno al file portato si appoggia davvero al file?
        const auto& D = jpg::dstyles(); juce::Random rr (11);
        auto sounding = [] (const std::vector<Note>& v, float t) { std::vector<int> pcs; for (auto& n : v) if (n.t <= t + 1e-3f && n.t + n.len > t + 1e-3f) pcs.push_back (n.note % 12); return pcs; };
        int mOn = 0, mOk = 0, mClash = 0, bDown = 0, bRootOk = 0, kN = 0, kWith808 = 0, b808 = 0, b808OnKick = 0, chUser = 0, chUserOk = 0;
        for (int g = 0; g < (int) D.size(); g += 2)
        {
            // 1) melodia MIDI dell'utente
            {
                Processor src; src.loadGroove (g, -1, rr.nextInt (12), rr.nextFloat() < 0.7f, false);
                src.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = l != MEL; }); auto f = src.exportMidi (8, MEL);
                Processor q; if (! q.analyseFile (f)) continue; q.applyAnalysis (0, q.an.groove >= 0 ? q.an.groove : g); auto S = q.snap();
                const auto& mel = S->lane[MEL]; const auto& ch = S->lane[CHORDS].empty() ? S->lane[PAD] : S->lane[CHORDS];
                for (auto& n : mel)
                {
                    if (std::fmod (n.t, 1.0f) > 0.01f || n.t >= 32) continue; const auto pcs = sounding (ch, n.t); if (pcs.empty()) continue;
                    ++mOn; const int p = n.note % 12; bool in = false, clash = false; for (int c : pcs) { in |= c == p; const int d = ((p - c) % 12 + 12) % 12; clash |= d == 1 || d == 11; }
                    mOk += in; mClash += ! in && clash;
                }
                for (int b = 0; b < 8; ++b)
                {   // il basso sul battere: e' una nota dell'accordo che suona?
                    const auto pcs = sounding (ch, b * 4.0f + 0.01f); int bn = -1; for (auto& n : S->lane[BASS]) if (std::abs (n.t - b * 4.0f) < 0.3f) { bn = n.note % 12; break; }
                    if (bn < 0 || pcs.empty()) continue; ++bDown; bRootOk += std::find (pcs.begin(), pcs.end(), bn) != pcs.end();
                }
            }
            // 2) batteria MIDI dell'utente: l'808 segue la sua cassa?
            {
                Processor src; src.loadGroove (g, -1, 0, true, false);
                src.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = ! isDrum (l); }); auto f = src.exportMidi (8, -4);
                Processor q; if (! q.analyseFile (f)) continue; q.applyAnalysis (0, q.an.groove >= 0 ? q.an.groove : g); auto S = q.snap();
                for (auto& k : S->lane[KICK]) { if (k.t >= 32) continue; ++kN; bool w = false; for (auto& b : S->lane[BASS]) w |= std::abs (b.t - k.t) < 0.13f; kWith808 += w; }
                for (auto& b : S->lane[BASS]) { if (b.t >= 32) continue; ++b808; bool on = false; for (auto& k : S->lane[KICK]) on |= std::abs (b.t - k.t) < 0.13f; b808OnKick += on; }
            }
            // 3) accordi MIDI dell'utente: la melodia generata sta nei suoi accordi?
            {
                Processor src; src.loadGroove (g, -1, rr.nextInt (12), rr.nextFloat() < 0.7f, false);
                src.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = l != CHORDS; }); auto f = src.exportMidi (8, CHORDS);
                Processor q; if (! q.analyseFile (f)) continue; q.applyAnalysis (0, q.an.groove >= 0 ? q.an.groove : g); auto S = q.snap();
                for (auto& n : S->lane[MEL]) { if (std::fmod (n.t, 1.0f) > 0.01f || n.t >= 32) continue; const auto pcs = sounding (S->lane[CHORDS], n.t); if (pcs.empty()) continue; ++chUser; chUserOk += std::find (pcs.begin(), pcs.end(), n.note % 12) != pcs.end(); }
            }
        }
        auto pc = [] (int a, int n) { return n ? 100.0 * a / n : 0.0; };
        std::printf ("TUA MELODIA: note sul battere dentro gli accordi generati %.0f%%, semitono contro l'accordo %.0f%% (%d note) | basso sul battere nell'accordo %.0f%%\n", pc (mOk, mOn), pc (mClash, mOn), mOn, pc (bRootOk, bDown));
        std::printf ("TUA BATTERIA: casse con l'808 %.0f%%, note di 808 su una cassa %.0f%%\n", pc (kWith808, kN), pc (b808OnKick, b808));
        std::printf ("TUOI ACCORDI: note della melodia generata sul battere nell'accordo %.0f%% (%d)\n", pc (chUserOk, chUser), chUser);
        return 0;
    }
    if (std::getenv ("JAN"))
    {   // ANALISI: file prodotti da Flux stesso, di cui sappiamo tonalita', accordi, groove e tempo
        const auto& D = jpg::dstyles(); const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("fluxan"); tmp.createDirectory();
        auto truth = [] (Processor& q, std::vector<jpg::Chd>& ch) { const auto& B = jpg::progBank(); int gi = q.giro >= 0 ? q.giro : autoGiro (q.groove, q.snap()->minor, q.seed.load()); ch = gi >= 0 ? B[(size_t) gi].ch : std::vector<jpg::Chd> { { 0, q.snap()->minor ? 0 : 1 } }; };
        auto chordAt = [] (const std::vector<jpg::Chd>& ch, int bar) { return ch[(size_t) ((ch.size() == 2 ? bar / 2 : bar) % (int) ch.size())]; };
        auto isMin = [] (int q) { const auto& iv = jpg::qualIv (q); return std::find (iv.begin(), iv.end(), 3) != iv.end(); };
        auto onlyLanes = [] (Processor& q, std::initializer_list<int> ls) { q.edit ([ls] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = true; for (int l : ls) s.mute[(size_t) l] = false; }); };
        int keyOk = 0, keyRel = 0, keyN = 0, chOk = 0, chRoot = 0, chN = 0, melKey = 0, melKeyRel = 0, melN = 0, melCh = 0, melChN = 0;
        int gTop1 = 0, gTop3 = 0, gFam = 0, gN = 0;
        int aKey = 0, aKeyRel = 0, aCh = 0, aChN = 0, aN = 0, aBpm = 0, aDr = 0, aDrN = 0, aDrBpm = 0, aG3 = 0, aKind = 0;
        juce::Random rr (5);
        auto trimCopy = [] (const juce::File& src, const juce::File& dst, double sec)
        {   // un loop vero: lungo esattamente le sue battute
            juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (src)); if (! rd) return;
            const int n = (int) juce::jmin<juce::int64> (rd->lengthInSamples, (juce::int64) std::lround (sec * rd->sampleRate)); juce::AudioBuffer<float> b (2, n); rd->read (&b, 0, n, 0, true, true);
            dst.deleteFile(); juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (dst.createOutputStream());
            if (auto* w = wav.createWriterFor (os.get(), rd->sampleRate, 2, 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> ww (w); ww->writeFromAudioSampleBuffer (b, 0, n); }
        };
        for (int g = 0; g < (int) D.size(); ++g)
        {
            Processor q; q.loadGroove (g, -1, rr.nextInt (12), rr.nextFloat() < 0.7f, false); q.uiBpm = 90 + rr.nextInt (60);
            q.setV ("movement", 0); q.setV ("human", 0); q.setV ("density", 0.5f); q.setV ("energy", 0.5f);
            std::vector<jpg::Chd> ch; truth (q, ch); const int K = q.snap()->key; const bool mn = q.snap()->minor;
            auto relOf = [] (int k, bool m) { return m ? (k + 3) % 12 : (k + 9) % 12; };
            // 1) MIDI accordi
            {
                onlyLanes (q, { CHORDS }); auto f = q.exportMidi (8, CHORDS); auto A = analyseMidi (f); ++keyN;
                if (A.key == K && A.minor == mn) ++keyOk; else if (A.key == relOf (K, mn) && A.minor != mn) ++keyRel;
                else if (std::getenv ("JKEY")) { juce::StringArray cs; for (auto& c2 : A.chords) cs.add (chordName (A.key, c2)); std::printf ("  KEY %s vero %s trovato %s  [%s] giro %s\n", D[(size_t) g].name, keyNameIt (K, mn).toRawUTF8(), keyNameIt (A.key, A.minor).toRawUTF8(), cs.joinIntoString (" ").toRawUTF8(), q.giro >= 0 ? jpg::progBank()[(size_t) q.giro].name : jpg::progBank()[(size_t) autoGiro (g, mn, q.seed.load())].name); }
                for (int b = 0; b < (int) A.chords.size() && b < 8; ++b) { const auto t = chordAt (ch, b); const int ar = (A.key + A.chords[(size_t) b].root) % 12, tr = (K + t.root) % 12; ++chN; chRoot += ar == tr; chOk += ar == tr && isMin (A.chords[(size_t) b].q) == isMin (t.q); }
            }
            // 2) MIDI melodia
            {
                onlyLanes (q, { MEL }); auto f = q.exportMidi (8, MEL); auto A = analyseMidi (f); ++melN;
                if (A.key == K && A.minor == mn) ++melKey; else if (A.key == relOf (K, mn) && A.minor != mn) ++melKeyRel;
                for (int b = 0; b < (int) A.chords.size() && b < 8; ++b) { const auto t = chordAt (ch, b); ++melChN; melCh += (A.key + A.chords[(size_t) b].root) % 12 == (K + t.root) % 12; }
            }
            // 3) MIDI batteria in una traccia sola (canale 10)
            {
                juce::MidiFile mf; mf.setTicksPerQuarterNote (960); juce::MidiMessageSequence sq; auto S = q.snap();
                for (int l = KICK; l <= PERC; ++l) for (auto& n : S->lane[(size_t) l]) { if (n.t >= 16) continue; sq.addEvent (juce::MidiMessage::noteOn (10, n.note, (juce::uint8) n.vel), n.t * 960); sq.addEvent (juce::MidiMessage::noteOff (10, n.note), (n.t + 0.1) * 960); }
                sq.updateMatchedPairs(); mf.addTrack (sq); auto f = tmp.getChildFile ("drums.mid"); f.deleteFile(); { juce::FileOutputStream os (f); mf.writeTo (os); }
                auto A = analyseMidi (f); ++gN;
                if (A.groove == g) ++gTop1; bool in3 = false; for (size_t i = 0; i < A.grooveAlts.size() && i < 3; ++i) in3 |= A.grooveAlts[i].first == g; gTop3 += in3;
                gFam += A.groove >= 0 && famOf (D[(size_t) A.groove]) == famOf (D[(size_t) g]);
            }
            // 4) audio accordi (accordi + pad + 808), nome senza bpm
            if (g % 2 == 0)
            {
                onlyLanes (q, { CHORDS, PAD, BASS }); auto w = q.exportWav (8, -1); auto f = tmp.getChildFile ("loop armonico.wav"); trimCopy (w, f, 32 * 60.0 / q.uiBpm.load());
                auto A = analyseAudio (f, tmp); ++aN;
                if (A.kind == AK_AUDIO_MEL) ++aKind;
                if (A.key == K && A.minor == mn) ++aKey; else if (A.key == relOf (K, mn) && A.minor != mn) ++aKeyRel;
                if (std::abs (A.bpm - q.uiBpm.load()) < 1.5) ++aBpm; else if (std::getenv ("JDBG")) std::printf ("  bpm arm %s: vero %.0f trovato %.1f tipo %d\n", D[(size_t) g].name, q.uiBpm.load(), A.bpm, A.kind);
                for (int b = 0; b < (int) A.chords.size() && b < 8; ++b) { const auto t = chordAt (ch, b); ++aChN; aCh += (A.key + A.chords[(size_t) b].root) % 12 == (K + t.root) % 12; }
            }
            // 5) audio batteria
            if (g % 2 == 1)
            {
                onlyLanes (q, { KICK, SNARE, HATS, PERC }); auto w = q.exportWav (8, -1); auto f = tmp.getChildFile ("loop batteria.wav"); trimCopy (w, f, 32 * 60.0 / q.uiBpm.load());
                auto A = analyseAudio (f, tmp); ++aDrN;
                if (std::getenv ("JDBG") && A.kind != AK_AUDIO_DRUMS) std::printf ("  non batteria: %s\n", D[(size_t) g].name);
                aDr += A.kind == AK_AUDIO_DRUMS;
                if (std::abs (A.bpm - q.uiBpm.load()) < 1.5) ++aDrBpm; else if (std::getenv ("JDBG")) std::printf ("  bpm %s: vero %.0f trovato %.1f\n", D[(size_t) g].name, q.uiBpm.load(), A.bpm);
                bool in3 = false; for (size_t i = 0; i < A.grooveAlts.size() && i < 3; ++i) in3 |= famOf (D[(size_t) A.grooveAlts[i].first]) == famOf (D[(size_t) g]); aG3 += in3;
            }
        }
        auto pc = [] (int a, int n) { return n ? 100.0 * a / n : 0.0; };
        std::printf ("MIDI ACCORDI (%d): tonalita' esatta %.0f%%, relativa %.0f%% | accordi giusti %.0f%% (fondamentale %.0f%%)\n", keyN, pc (keyOk, keyN), pc (keyRel, keyN), pc (chOk, chN), pc (chRoot, chN));
        std::printf ("MIDI MELODIA (%d): tonalita' esatta %.0f%%, relativa %.0f%% | fondamentale dell'accordo dalla sola melodia %.0f%%\n", melN, pc (melKey, melN), pc (melKeyRel, melN), pc (melCh, melChN));
        std::printf ("MIDI BATTERIA (%d): groove esatto %.0f%%, nei primi 3 %.0f%%, famiglia giusta %.0f%%\n", gN, pc (gTop1, gN), pc (gTop3, gN), pc (gFam, gN));
        std::printf ("AUDIO ARMONICO (%d): riconosciuto melodico %.0f%%, tempo %.0f%%, tonalita' esatta %.0f%% relativa %.0f%%, fondamentali %.0f%%\n", aN, pc (aKind, aN), pc (aBpm, aN), pc (aKey, aN), pc (aKeyRel, aN), pc (aCh, aChN));
        std::printf ("AUDIO BATTERIA (%d): riconosciuto batteria %.0f%%, tempo %.0f%%, famiglia nei primi 3 %.0f%%\n", aDrN, pc (aDr, aDrN), pc (aDrBpm, aDrN), pc (aG3, aDrN));
        return 0;
    }
    if (std::getenv ("JLIVE"))
    {   // il percorso del plugin (processBlock), corsia per corsia: note MIDI uscite e audio prodotto
        for (int g : { jpg::styleIndex ("Trap"), jpg::styleIndex ("R&B"), jpg::styleIndex ("House") })
        {
            std::printf ("%s\n", grooveName (g).toRawUTF8());
            for (int solo = 0; solo < NL; ++solo)
            {
                Processor q; q.loadGroove (g, -1, 9, true, false); q.edit ([solo] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = l != solo; });
                PH ph; ph.bpm = 120; q.setPlayHead (&ph); q.prepareToPlay (44100, 512);
                double e = 0; int notes = 0; juce::int64 t = 0; const int blk = 512;
                while (t < 44100 * 16) { juce::AudioBuffer<float> b (2, blk); b.clear(); juce::MidiBuffer m; ph.ppq = t / 44100.0 * 2.0; q.processBlock (b, m);
                    for (auto ev : m) notes += ev.getMessage().isNoteOn(); for (int i = 0; i < blk; ++i) e += b.getSample (0, i) * b.getSample (0, i); t += blk; }
                q.setPlayHead (nullptr);
                std::printf ("  %-9s note %4d  pattern %4d  rms %6.1f dB\n", laneName (solo), notes, (int) q.snap()->lane[(size_t) solo].size(), 10 * std::log10 (e / (44100.0 * 16) + 1e-12));
            }
        }
        return 0;
    }
    if (std::getenv ("JLEV"))
    {   // livello di ogni corsia (RMS) con ogni synth, per bilanciare
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        for (int g : { jpg::styleIndex ("Trap"), jpg::styleIndex ("R&B"), jpg::styleIndex ("House"), jpg::styleIndex ("Afrobeats") })
        {
            Processor q; q.loadGroove (g, -1, 9, true, false); q.edit ([] (Snap& s) { for (auto& m : s.mute) m = false; }); q.uiBpm = 120;
            std::printf ("%s\n", grooveName (g).toRawUTF8());
            for (int l = 0; l < NL; ++l) for (int v = 0; v < synthCount (l); ++v)
            {
                LaneSound ls; ls.synth = v; q.setSound (l, ls);
                auto w = q.exportWav (4, l); std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (w)); if (! rd) continue;
                juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples); rd->read (&b, 0, b.getNumSamples(), 0, true, true);
                const int n = (int) (rd->sampleRate * 8); double e = 0; for (int i = 0; i < n && i < b.getNumSamples(); ++i) e += b.getSample (0, i) * b.getSample (0, i);
                std::printf ("  %-9s %-18s rms %6.1f dB  picco %5.2f\n", laneName (l), synthName (l, v), 10 * std::log10 (e / n + 1e-12), b.getMagnitude (0, b.getNumSamples()));
            }
        }
        return 0;
    }
    if (argc > 1)
    {
        PH ph; ph.ppq = 5.3; p.setPlayHead (&ph); juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m);
        if (auto* t = std::getenv ("JTHEME")) skin::cur() = std::atoi (t);
        Editor ed (p); if (auto* t = std::getenv ("JTHEME")) { skin::cur() = std::atoi (t); neo::K::theme = -1; skin::apply(); } if (std::getenv ("JSEQ"))
        {   // sequencer: aggiungi, velocity, roll, riga spenta, suono proprio della riga
            ed.setStep (DR_CLAP, 6, true, 100); ed.setStep (DR_CRASH, 0, true, 110); ed.setStepVel (DR_CLAP, 6, 60);
            auto S = p.snap(); int clap = 0, crash = 0; for (auto& n : S->lane[SNARE]) if (n.note == 39 && std::abs (n.t - 1.5f) < 0.01f && n.vel == 60) ++clap; for (auto& n : S->lane[PERC]) if (n.note == 49 && n.t < 0.01f) ++crash;
            p.edit ([] (Snap& s) { s.rowMute[DR_HAT] = true; }); BarEvents be; Macros M; renderBar (*p.snap(), M, 1, 0, be); int hats = 0; for (int k = 0; k < be.n; ++k) hats += be.ev[k].lane == HATS;
            p.stepRowSound (DR_CLAP, 1); const auto cs = (*p.drumSounds())[DR_CLAP];
            std::printf ("SEQUENCER: clap aggiunto con velocity %s, crash %s, hat spenti -> note hat %d, suono clap riga: tipo %d synth %d\n", clap == 1 ? "ok" : "NO", crash == 1 ? "ok" : "NO", hats, cs.kind, cs.synth);
            p.edit ([] (Snap& s) { s.rowMute[DR_HAT] = false; });
        }
        if (std::getenv ("JVAR")) { ed.openVariants (MEL); }
        if (std::getenv ("JTIPS")) { ed.tipsOpen = true; ed.tipList = p.tips(); }
        if (std::getenv ("JDROP")) { ed.dropHover = true; ed.dropPos = { 500, 300 }; }
        if (std::getenv ("JMENU"))
        {   // anteprima del menu a tendina (disegnato con il look di Flux)
            juce::Image im (juce::Image::ARGB, 300 * 2, 400 * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
            auto& L = ed.menuLook; L.accent = Editor::laneCol (MEL); L.drawPopupMenuBackground (g, 300, 400); int y = 7;
            L.drawPopupMenuSectionHeader (g, { 0, y, 300, 22 }, "MELODIA: suono (Campanello)"); y += 22;
            struct It { const char* t; bool tick, hl, sub, sep; } its[] = { { "Synth: Campanello", true, false, false, false }, { "Synth: Lead", false, true, false, false }, { "Synth: Flauto", false, false, false, false }, { "Synth: Keys", false, false, false, false },
                { "", false, false, false, true }, { "Dai tuoi campioni, a caso (214)", false, false, false, false }, { "Scegli una cartella per questa corsia...", false, false, false, false }, { "", false, false, false, true },
                { "Livello", false, false, true, false }, { "Riverbero", false, false, true, false }, { "Rifai questa parte", false, false, false, false }, { "Salva questa parte", false, false, false, false }, { "Carica una parte salvata", false, false, true, false } };
            for (auto& it : its) { const int h = it.sep ? 11 : 26; L.drawPopupMenuItem (g, { 7, y, 286, h }, it.sep, true, it.hl, it.tick, it.sub, it.t, {}, nullptr, nullptr); y += h; }
            juce::PNGImageFormat png; juce::FileOutputStream os (juce::File ("/tmp/menu.png")); os.setPosition (0); os.truncate(); png.writeImageToStream (im, os);
        }
        if (std::getenv ("JEDIT")) { ed.selectCell (6, ed.selPart); ed.sel = { 0, 1, 2 }; }
        if (std::getenv ("JMUTE")) { const auto sg = p.song(); ed.setCell (0, 0, false); ed.setCell (6, 1, false); ed.clearCell (8, 2); p.soloMask = 1u << MEL; ed.selectCell (6, 3); p.sections[(size_t) (*sg)[3].sec].m.energy = 0.8f; }
        if (std::getenv ("JFLOW"))
        {   // la griglia: accendi, rigenera solo in una sezione, modifica nella sezione, crea da un file
            const auto sg = p.song(); int strofa = -1; for (int i = 0; i < (int) sg->size(); ++i) if ((*sg)[(size_t) i].sec == S_STROFA) { strofa = i; break; }
            ed.setCell (4, strofa, true); const bool padOn = ed.cellOn (4, strofa);
            const auto mainMel = p.snap()->lane[MEL];
            ed.regenCell (6, strofa); const bool own = p.secHas[S_STROFA][MEL]; const bool mainSame = p.snap()->lane[MEL].size() == mainMel.size();
            ed.selectCell (6, strofa); const auto before = p.secOv[S_STROFA][MEL].size();
            ed.editLanes ({ MEL }, [] (Snap& s) { s.lane[MEL].push_back ({ 1.0f, 0.5f, 72, 100 }); });
            const bool inSec = p.secOv[S_STROFA][MEL].size() == before + 1 && p.snap()->lane[MEL].size() == mainMel.size();
            ed.removeInstr (5); const bool gone = ! ed.instrOn (5);
            Processor q; q.loadGroove (jpg::styleIndex ("R&B"), -1, 2, true, false); q.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = l != CHORDS; }); auto f = q.exportMidi (8, CHORDS);
            ed.openAnalysis (f); ed.fileBuildAll = 0; ed.filePick.fill (false); ed.filePick[0] = true; ed.fCreateR = { 830, 640, 200, 36 }; ed.fileMouseDown ({ 900, 650 });
            int instr = 0; for (int i = 0; i < 9; ++i) instr += ed.instrOn (i);
            int intro = 0; for (int i = 0; i < (int) sg->size(); ++i) if ((*sg)[(size_t) i].sec == S_INTRO) { intro = i; break; }
            ed.setCell (0, intro, true); ed.markUndo(); ed.setCell (0, intro, false); const int stMute = ed.cellState (0, intro);
            ed.undoSt.push_back (std::move (*ed.pendingU)); ed.pendingU.reset();
            ed.setCell (0, intro, true); ed.clearCell (0, intro); const int stDel = ed.cellState (0, intro), stStrofa = ed.cellState (0, strofa);
            ed.doUndo (false); const int stBack = ed.cellState (0, intro);
            std::printf ("CASELLE: muta=%d (2) | tolta dall'intro=%d (0), strofa=%d (1) | annulla -> %d (2)\n", stMute, stDel, stStrofa, stBack);
            std::printf ("FLOW: pad acceso in strofa %s, melodia propria %s (hook uguale %s), modifica nella strofa %s, arpeggio tolto %s, da file scelgo io: %d strumenti (batteria + accordi), overlay %d\n",
                         padOn ? "ok" : "NO", own ? "ok" : "NO", mainSame ? "ok" : "NO", inSec ? "ok" : "NO", gone ? "ok" : "NO", instr, ed.overlay);
        }
        if (auto* o = std::getenv ("JOV")) { const int k = std::atoi (o); if (k == 1) ed.overlay = Editor::OV_START; if (k == 2) ed.openAdd(); if (k == 3) ed.openSound (MEL); }
        if (std::getenv ("JANUI")) { Processor q; q.loadGroove (jpg::styleIndex ("R&B"), -1, 2, true, false); q.edit ([] (Snap& s) { for (int l = 0; l < NL; ++l) s.mute[(size_t) l] = l != CHORDS; }); auto f = q.exportMidi (8, CHORDS); ed.openAnalysis (f); } auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        juce::File fo (argv[1]); fo.deleteFile(); juce::FileOutputStream os (fo); juce::PNGImageFormat().writeImageToStream (img, os);
        p.setPlayHead (nullptr);
    }
    return 0;
}
