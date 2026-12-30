#include <set>
#include <map>
#include "../Source/PianoProcessor.h"
#include "../Source/PianoEditor.h"
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>
#include <set>
#include <chrono>
#include "../../JackpotBass/Source/BassGen.h"
#include "GtrListen.h"   // listenTo
#include "../../JackpotGuitar/Source/SongCheck.h"
using namespace pno;

struct Head : juce::AudioPlayHead
{
    double sr = 48000, bpm = 120; juce::int64 pos = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (playing); p.setBpm (bpm); p.setPpqPosition (pos / sr * bpm / 60.0); p.setTimeInSamples (pos); return p; }
};
static std::unique_ptr<Processor> mk (int preset)
{
    auto p = std::make_unique<Processor>(); if (preset >= 0) p->loadPreset (preset); p->setPlayConfigDetails (0, 2, 48000, 512); p->prepareToPlay (48000, 512); return p;
}
struct Run { std::vector<float> L, R; int ons = 0; double cpu = 0; };
static Run run (Processor& p, double len, int blk, bool uneven = false)
{
    Head h; p.setPlayHead (&h); Run r; const juce::int64 N = (juce::int64) (len * 48000); r.L.resize ((size_t) N); r.R.resize ((size_t) N);
    juce::AudioBuffer<float> b (2, 4096); juce::MidiBuffer m; juce::Random rnd (5); double t = 0;
    while (h.pos < N)
    {
        int n = uneven ? 1 + rnd.nextInt (blk) : blk; n = (int) juce::jmin ((juce::int64) n, N - h.pos);
        b.setSize (2, n, false, false, true); m.clear();
        const auto t0 = std::chrono::high_resolution_clock::now(); p.processBlock (b, m); t += std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
        for (int i = 0; i < n; ++i) { r.L[(size_t) (h.pos + i)] = b.getSample (0, i); r.R[(size_t) (h.pos + i)] = b.getSample (1, i); }
        for (const auto mm : m) r.ons += mm.getMessage().isNoteOn();
        h.pos += n;
    }
    r.cpu = t / len * 100.0; p.setPlayHead (nullptr); return r;
}
static float peakOf (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return p; }
static bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static void writeWav (const juce::File& f, const Run& r)
{
    f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream()); if (os == nullptr) return;
    std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), 48000, 2, 24, {}, 0)); if (wr == nullptr) return; os.release();
    juce::AudioBuffer<float> b (2, (int) r.L.size()); for (int i = 0; i < (int) r.L.size(); ++i) { b.setSample (0, i, r.L[(size_t) i]); b.setSample (1, i, r.R[(size_t) i]); }
    wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gi;
    const juce::String mode = argc > 1 ? argv[1] : "all";
    int bad = 0;
    if (mode == "keys")
    {   // un tasto, un accordo: tutte le note nell'accordo giusto, nessuna nota appesa, blocchi diversi stesso MIDI
        int err = 0, tot = 0; std::map<juce::String, int> kinds;
        for (int pr = 0; pr < (int) presets().size(); ++pr)
        {
            auto p = mk (pr); if (p == nullptr) continue; p->regenerate(); p->setKeys (true); auto P = p->part(); gtr::KeyChords K; K.find (*P); if (K.n == 0) { ++err; std::printf ("%s: nessun accordo\n", presets()[(size_t) pr].name); continue; }
            static const int wh[7] = { 0, 2, 4, 5, 7, 9, 11 }; juce::AudioBuffer<float> b (2, 512); std::array<int, 128> on {}; float pk = 0;
            for (int k = 0; k < juce::jmin (7, K.n) + 1; ++k)
            {
                const bool blk = k == juce::jmin (7, K.n); const int note = blk ? 61 : 60 + wh[k]; const int sl = blk ? K.slot[(size_t) k - 1] : K.slot[(size_t) k]; std::set<int> pcs; int cnt = 0; int first = -1, lastAt = 0;
                for (int q = 0; q < 24; ++q) { juce::MidiBuffer m; if (q == 0) m.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 100); if (q == 20) m.addEvent (juce::MidiMessage::noteOff (1, note), 50); b.clear(); p->processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, 512)); for (const auto e : m) { const auto g = e.getMessage(); if (g.isNoteOn()) { ++on[(size_t) g.getNoteNumber()]; pcs.insert (g.getNoteNumber() % 12); ++cnt; if (first < 0) first = q * 512 + e.samplePosition; lastAt = q * 512 + e.samplePosition; } else if (g.isNoteOff()) --on[(size_t) g.getNoteNumber()]; } if (q == 1 && p->uiKeySlot.load() != sl) ++err; }
                const auto& C = P->chords[(size_t) sl]; std::set<int> ct; for (int t : C.tones) ct.insert (((t % 12) + 12) % 12); bool in = cnt >= 2; for (int pc : pcs) in &= ct.count (pc) > 0; int hang = 0; for (int x : on) hang += x != 0; ++tot; if (! in || hang) { ++err; std::printf ("%s: accordo %s, note %d fuori o poche, appese %d:", presets()[(size_t) pr].name, C.name.toRawUTF8(), cnt, hang); for (int pc : pcs) std::printf (" %d", pc); std::printf (" /"); for (int pc : ct) std::printf (" %d", pc); std::printf ("\n"); } kinds[juce::String (cnt) + " note"]++; juce::ignoreUnused (lastAt);
            }
            if (pk < 0.005f || pk > 1.5f) { ++err; std::printf ("%s: picco %.3f\n", presets()[(size_t) pr].name, pk); }
        }
        std::printf ("tasti provati %d, errori %d  (", tot, err); for (auto& k : kinds) std::printf ("%s: %d  ", k.first.toRawUTF8(), k.second); std::printf (")\n");
        {   // tasti veloci con blocchi diversi: stesse note agli stessi campioni
            auto go = [&] (int bl) { auto p = mk (4); p->regenerate(); p->setKeys (true); std::vector<std::array<int, 3>> r; juce::AudioBuffer<float> b (2, bl); for (int pos = 0; pos < 96000; pos += bl) { juce::MidiBuffer m; for (int k = 0; k < 40; ++k) { const int t = k * 2300 + 77, nn = 48 + (k * 5) % 24; if (t >= pos && t < pos + bl) m.addEvent (juce::MidiMessage::noteOn (1, nn, 0.7f), t - pos); if (t + 1900 >= pos && t + 1900 < pos + bl) m.addEvent (juce::MidiMessage::noteOff (1, nn), t + 1900 - pos); } p->processBlock (b, m); for (const auto e : m) if (e.getMessage().isNoteOnOrOff()) r.push_back ({ pos + e.samplePosition, e.getMessage().isNoteOn() ? 1 : 0, e.getMessage().getNoteNumber() }); } std::sort (r.begin(), r.end()); return r; };
            const auto a = go (512), c = go (64); bool same = a.size() == c.size(); for (size_t i = 0; same && i < a.size(); ++i) same = std::abs (a[i][0] - c[i][0]) <= 1 && a[i][1] == c[i][1] && a[i][2] == c[i][2]; if (! same) ++err; std::printf ("blocchi 512 e 64: %s (%d eventi)\n", same ? "uguali" : "DIVERSI", (int) a.size());
        }
        if (argc > 2) { auto p = mk (4); p->regenerate(); p->setKeys (true); if (auto* t = std::getenv ("JTHEME")) skin::cur() = std::atoi (t); Editor ed (*p); auto im = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f); juce::File f (argv[2]); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (im, os); }
        std::printf (err ? "ERRORI %d\n" : "TUTTO OK\n", err); return err;
    }
    if (mode == "gen" || mode == "all")
    {   // scala, registro, stessa nota sovrapposta, dentro il giro, quante note insieme
        long n = 0, out = 0, over = 0, range = 0, poly = 0, empty = 0, parts = 0;
        for (int k = 0; k < 12; ++k) for (int sc = 0; sc < kScales; ++sc) for (int md = 0; md < kPModes; ++md) for (int vc = 0; vc < kPVoices; ++vc) for (int r = 0; r < ritCount (md); r += 3)
        {
            PSettings S; S.key = k; S.scale = sc; S.mode = md; S.voicing = vc; S.rit = r; S.lh = (k + vc + r) % kPLeft; S.fig = (k + r + vc) % kPFigs;
            S.seed = (juce::uint32) (k * 131 + vc * 7 + r + md); S.genre = (k + vc + r) % kGenres; S.prog = progressions (S.genre)[(size_t) (r % (int) progressions (S.genre).size())];
            S.bars = (k % 2) ? 8 : 4; S.density = (float) ((vc + r) % 11) / 10.0f; S.borrow = sc == 0 && k % 3 == 0 ? 0.7f : 0.0f; S.octave = (k % 3) - 1;
            S.perBar = k % 4 == 0 ? 2 : k % 4 == 1 ? 0 : 1; S.space = (r % 4) * 0.3f; S.mood = (k + vc) % kMoods; S.figSeq = "B 23 1 U A 2"; S.rot = vc % 3;
            S.half = (k + vc) % 3 == 0; S.human = 0.6f; S.emb = (float) (vc % 3) * 0.4f; S.dbl = (float) (r % 3) * 0.45f; S.roll = (float) (k % 3) * 0.4f; S.pedal = (float) (vc % 2);
            S.color = (float) ((k + r) % 6) - 1.0f; S.vary = (float) (k % 4) * 0.25f;
            if ((k + r) % 2) { static const double bl[7] = { 0.25, 0.5, 1, 1.5, 2, 3.5, 4 }; juce::Random q (k * 977 + sc * 31 + r * 7 + vc); for (int c = 0; c < 3 + q.nextInt (6); ++c) S.tl.push_back ({ q.nextInt (7), bl[q.nextInt (7)], q.nextInt (kStrums) }); }
            auto P = generatePiano (S); const auto ss = scaleSet (k, sc); ++parts;
            if (P.ev.empty()) { ++empty; if (empty < 4) std::printf ("VUOTA k%d %s %s %s rit %d\n", k, scaleName (sc), pmodeName (md), pvoiceName (vc), r); }
            std::map<int, double> endOf;
            for (size_t i = 0; i < P.ev.size(); ++i)
            {
                const auto& e = P.ev[i]; ++n;
                bool okN = ss[(size_t) (e.note % 12)];
                if (! okN && e.slot < (int) P.chords.size() && P.chords[(size_t) e.slot].borrowed) for (int t : P.chords[(size_t) e.slot].tones) okN |= t == e.note % 12;
                if (! okN) { ++out; if (out < 6) std::printf ("FUORI SCALA k%d %s %s %s nota %d\n", k, scaleName (sc), pmodeName (md), pvoiceName (vc), e.note); }
                if (e.note < 21 || e.note > 108) ++range;
                auto it = endOf.find (e.note);
                if (it != endOf.end() && it->second > e.beat + 1e-6) { ++over; if (over < 4) std::printf ("SOVRAPPOSTA nota %d a %.3f (finiva %.3f) %s\n", e.note, e.beat, it->second, pmodeName (md)); }
                endOf[e.note] = e.beat + e.len;
                if (e.beat < 0 || e.beat + e.len > P.len() + 1e-6) { ++over; if (over < 4) std::printf ("FUORI GIRO %.3f+%.3f L %.1f\n", e.beat, e.len, P.len()); }
                int sim = 0; for (auto& f : P.ev) if (f.beat <= e.beat + 1e-6 && f.beat + f.len > e.beat + 1e-6) ++sim;
                if (sim > 16) ++poly;
            }
        }
        std::printf ("GEN: %ld parti, %ld note, fuori scala %ld, stessa nota sovrapposta o fuori giro %ld, fuori registro %ld, >16 note insieme %ld, parti vuote %ld\n", parts, n, out, over, range, poly, empty);
        bad += (int) (out + over + range + empty);
        for (int md = 0; md < kPModes; ++md)
        {
            std::printf ("DENSITA' %-9s", pmodeName (md));
            for (int d = 0; d <= 10; d += 2) { PSettings S; S.mode = md; S.density = d / 10.0f; S.prog = { 0, 5, 2, 6 }; S.rit = md == P_ACCORDI ? 3 : 0; S.lh = LH_BALLATA; S.fig = kPFrase0 + 5; auto P = generatePiano (S); std::printf (" %4d", (int) P.ev.size()); }
            std::printf ("\n");
        }
    }
    if (mode == "giro" || mode == "all")
    {   // timeline: durata totale costante, stato salvato e ricaricato, trascinamento vero col mouse, strum misurato
        auto chkB = [&] (bool c, const char* t) { std::printf ("GIRO %-58s %s\n", t, c ? "ok" : "<-- !!"); if (! c) ++bad; };
        juce::Random r (4); bool len = true, mn = true;
        for (int it = 0; it < 4000; ++it)
        {
            Cells c; for (int k = 0; k < 2 + r.nextInt (6); ++k) c.push_back ({ r.nextInt (7), 0.25 * (1 + r.nextInt (32)), 0 }); const double L = cellsLen (c); const int k = r.nextInt ((int) c.size());
            Cells o; switch (r.nextInt (5)) { case 0: o = moveStart (c, k, 0.25 * (r.nextInt (40) - 20)); break; case 1: o = setDuration (c, k, 0.25 * (1 + r.nextInt (24)), L); break; case 2: o = splitCell (c, k); break; case 3: o = mergeCell (c, k); break; default: o = removeCell (c, k); }
            len &= std::abs (cellsLen (o) - L) < 1e-6; for (auto& x : o) mn &= x.beats > 0.2;
        }
        chkB (len, "4000 operazioni: lunghezza del giro invariata"); chkB (mn, "nessuna cella sotto 1/16");
        auto p = mk (17); std::unique_ptr<juce::AudioProcessorEditor> ae (p->createEditor()); auto* ed = dynamic_cast<Editor*> (ae.get()); ed->setSize (Editor::W, Editor::H);
        ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
        auto drag = [&] (juce::Point<float> a, juce::Point<float> b)
        {
            auto me = [&] (juce::Point<float> q, bool moved) { return juce::MouseEvent (src, q, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), 0, 0, 0, 0, 0, ed, ed, now, a, now, 1, moved); };
            p->undo.beginNewTransaction(); ed->mouseDown (me (a, false)); ed->mouseDrag (me (b, true)); ed->mouseUp (me (b, true));
        };
        const auto c0 = p->giro(); const float ppb = ed->stripR.getWidth() / (float) cellsLen (c0); auto r1 = ed->cellRect (c0, 1);
        drag (r1.getCentre(), r1.getCentre().translated (-ppb * 0.5f, 0)); auto c1 = p->giro();
        chkB (std::abs (c1[0].beats - 3.5) < 1e-6 && std::abs (c1[1].beats - 4.5) < 1e-6, "trascino il secondo accordo: arriva un ottavo prima");
        p->regenerate(); chkB (std::abs (p->part()->chordAt[1] - 3.5) < 1e-6 && std::abs (p->part()->chordAt[5 < (int) p->part()->chordAt.size() ? 5 : 1] - (p->part()->chordAt.size() > 5 ? 19.5 : 3.5)) < 1e-6, "la parte lo segue");
        auto r2 = ed->cellRect (p->giro(), 2); drag ({ r2.getRight() - 2, r2.getCentreY() }, { r2.getRight() - 2 - ppb * 2, r2.getCentreY() }); auto c2 = p->giro();
        chkB (std::abs (c2[2].beats - 2.0) < 1e-6 && std::abs (c2[3].beats - 6.0) < 1e-6, "bordo destro: il terzo dura mezza battuta");
        drag (ed->cellRect (c2, 0).getCentre(), ed->cellRect (c2, 0).getCentre().translated (-ppb * 0.5f, 0)); auto c3 = p->giro();
        chkB (c3.size() == 5 && std::abs (c3.back().beats - 0.5) < 1e-6 && c3.back().code == c3.front().code, "primo accordo a sinistra: anticipa la ripetizione");
        ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        if (ed->chordLabels.size() > 1) { const auto lr = ed->chordLabels[1].first; const float pb = ed->rollR.getWidth() / (float) p->clipLen(); drag (lr.getCentre(), lr.getCentre().translated (pb * 0.5f, 0)); chkB (std::abs (p->giro()[0].beats - 4.0) < 1e-6, "anche sopra il piano roll"); }
        p->undo.undo(); chkB (std::abs (p->giro()[0].beats - 3.5) < 1e-6, "annulla");
        juce::MemoryBlock mb; p->getStateInformation (mb); auto q = mk (-1); q->setStateInformation (mb.getData(), (int) mb.getSize()); chkB (q->giro().size() == p->giro().size() && std::abs (q->giro()[0].beats - 3.5) < 1e-6, "salvato e ricaricato col progetto");
        for (int st : { (int) ST_INSIEME, (int) ST_SU, (int) ST_SU_LENTO, (int) ST_GIU_LENTO, (int) ST_ARPEGGIATO })
        {
            PSettings S; S.mode = P_ACCORDI; S.rit = 0; S.human = 0; S.emb = 0; S.bpm = 120; S.key = 0; S.scale = MAGGIORE; S.tl = { { 0, 4, st }, { 3, 4, 0 } }; auto P = generatePiano (S);
            std::vector<std::pair<int, double>> n; for (auto& e : P.ev) if (e.slot == 0 && e.beat < 3) n.push_back ({ e.note, e.beat }); std::sort (n.begin(), n.end());
            bool up = true, dn = true; for (size_t i = 1; i < n.size(); ++i) { up &= n[i].second > n[i - 1].second; dn &= n[i].second < n[i - 1].second; }
            const double ms = std::abs (n.back().second - n.front().second) * 500.0; std::printf ("  strum %-16s %d note in %4.0f ms\n", strumName (st), (int) n.size(), ms);
            chkB (st == ST_INSIEME ? ms < 1 : st == ST_GIU_LENTO ? dn : up, "  ordine delle note");
        }
    }
    if (mode == "ear" || mode == "all")
    {   // ascoltare: riconoscere un MIDI qualsiasi, rispondere, seguirsi senza rimbalzi
        auto chk = [&] (bool c, const char* t) { std::printf ("ASCOLTO %-66s %s\n", t, c ? "ok" : "<-- !!"); if (! c) ++bad; };
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("jpear"); tmp.deleteRecursively(); tmp.createDirectory(); partsDir() = tmp.getChildFile ("parti");
        auto write = [&] (const std::vector<RN>& n, double L, const char* nm) { juce::MidiFile mf; mf.setTicksPerQuarterNote (480); juce::MidiMessageSequence q; for (auto& e : n) { q.addEvent (juce::MidiMessage::noteOn (1, e.note, e.vel), e.beat * 480); q.addEvent (juce::MidiMessage::noteOff (1, e.note), (e.beat + e.len) * 480); } q.addEvent (juce::MidiMessage::endOfTrack(), L * 480); q.sort(); q.updateMatchedPairs(); mf.addTrack (q); auto f = tmp.getChildFile (nm); f.deleteFile(); { juce::FileOutputStream o (f); mf.writeTo (o); } return f; };
        auto parts = [&] (int src, int k, int sc, int g, const std::vector<PCell>& tl, juce::uint32 seed) -> Part
        {
            if (src < 5) { PSettings S; S.mode = src; const auto& st = pstyles (src)[seed % pstyles (src).size()]; S.voicing = st.voicing; S.rit = st.rit; S.fig = st.fig; S.lh = st.lh; S.roll = st.roll; S.pedal = st.pedal; S.emb = st.emb; S.inv = 0.3f; S.key = k; S.scale = sc; S.genre = g; S.tl = tl; S.seed = seed; S.bars = 4; return generatePiano (S); }
            if (src < 8) { Settings S; S.mode = src == 5 ? gtr::ACCORDI : src == 6 ? gtr::ARPEGGIO : gtr::LEAD; S.pattern = (int) seed % 11; S.arpFig = kFigs0 + (int) seed % kGFrasi; S.key = k; S.scale = sc; S.genre = g; S.tl = tl; S.seed = seed; S.bars = 4; return generateAny (S); }
            bss::BSettings S; S.mode = (int) seed % 3; S.fig = bss::kBFigs0 + (int) seed % kBFrasi; S.key = k; S.scale = sc; S.genre = g; S.tl = tl; S.seed = seed; S.bars = 4; return bss::generateBass (S);
        };
        static const char* sn[9] = { "piano accordi", "piano arpeggio", "piano due mani", "piano melodia", "piano compos.", "chit. accordi", "chit. arpeggio", "chit. lead", "basso" };
        static const std::vector<std::vector<PCell>> tls = { { { 0, 4 }, { 5, 4 }, { 2, 4 }, { 6, 4 } }, { { 0, 4 }, { 4, 4 }, { 5, 4 }, { 3, 4 } }, { { 0, 6 }, { 3, 2 }, { 5, 4 }, { 4, 4 } }, { { 0, 4 }, { 5, 2 }, { 4, 2 }, { 3, 4 }, { 4, 4 } }, { { 0, 3.5 }, { 3, 4.5 }, { 5, 4 }, { 4, 4 } } };
        double all = 0; int an = 0;
        for (int src = 0; src < 9; ++src)
        {
            double good = 0; int keyOk = 0, tot = 0;
            for (int t = 0; t < 30; ++t)
            {
                const int k = (t * 5) % 12, sc = t % 2 ? MAGGIORE : MINORE; const auto& tl = tls[(size_t) t % tls.size()]; auto P = parts (src, k, sc, (int[]) { TRAP, POP, RNB, HOUSE, LOFI }[t % 5], tl, 11u + (juce::uint32) t * 3u);
                auto h = readMidi (write (notesOf (P), 16, "a.mid")); if (! h.ok || ! h.giro.ok) continue; ++tot; keyOk += scaleSet (h.giro.key, h.giro.scale) == scaleSet (k, sc);
                Settings gs; gs.key = h.giro.key; gs.scale = h.giro.scale; gs.color = 0; std::vector<double> b; std::vector<int> c, s; layGiro (parseTl (h.giro.tl), 16, b, c, s); int m = 0; for (int q = 0; q < 32; ++q) { const double x = q * 0.5 + 0.25; int i = 0; while (i + 1 < (int) c.size() && x >= b[(size_t) i + 1]) ++i; int j = 0; while (j + 1 < (int) P.chordAt.size() && x >= P.chordAt[(size_t) j + 1]) ++j; const int r1 = slotChord (gs, codeDeg (c[(size_t) i])).root, r2 = P.chords[(size_t) j].root; m += r1 == r2; } good += m / 32.0;
            }
            std::printf ("  MIDI senza etichette da %-14s scala giusta %2d/%d, accordi giusti %3.0f%% del tempo\n", sn[src], keyOk, tot, good / tot * 100); if (src != 3 && src != 7) { all += good / tot; ++an; }
        }
        chk (all / an > 0.75, "accordi riconosciuti (media delle parti con armonia) > 75%");
        // rispondere
        auto toRef = [&] (const Part& P) { auto r = std::make_shared<Ref>(); r->n = notesOf (P); r->len = P.len(); r->kind = guessKind (r->n); r->analyse(); return r; };
        long outS = 0, poly = 0, strB = 0, notes = 0; double ovB[4] {}, ovA[4] {}, buB[4] {}, buA[4] {}, clB = 0, clA = 0, gap = 0; int cn[4] {}, ecs = 0, cc = 0;
        for (int me = 0; me < 9; ++me) for (int src = 0; src < 9; ++src) for (int rel = 1; rel < kRels; ++rel) for (int t = 0; t < 4; ++t)
        {
            const int k = (t * 7 + me) % 12, sc = (t + src) % kScales, g = (int[]) { TRAP, POP, RNB, LOFI }[t]; const auto& tl = tls[(size_t) (t + src) % tls.size()]; auto R = toRef (parts (src, k, sc, g, tl, 5u + (juce::uint32) t)); const juce::uint32 sd = 40u + (juce::uint32) t;
            auto gen = [&] (bool on) -> Part
            {
                if (me < 5) { PSettings S; S.mode = me; const auto& st = pstyles (me)[sd % pstyles (me).size()]; S.voicing = st.voicing; S.rit = st.rit; S.fig = st.fig; S.lh = st.lh; S.pedal = 0; S.key = k; S.scale = sc; S.genre = g; S.tl = tl; S.seed = sd; if (on) { S.ref = R; S.rel = rel; S.relAmt = 1.0f; } return generatePiano (S); }
                if (me < 8) { Settings S; S.mode = me == 5 ? gtr::ACCORDI : me == 6 ? gtr::ARPEGGIO : gtr::LEAD; S.pattern = (int) sd % 11; S.arpFig = kFigs0 + (int) sd % kGFrasi; S.key = k; S.scale = sc; S.genre = g; S.tl = tl; S.seed = sd; if (on) { S.ref = R; S.rel = rel; S.relAmt = 1.0f; } return generateAny (S); }
                bss::BSettings S; S.mode = (int) sd % 3; S.fig = bss::kBFigs0 + (int) sd % kBFrasi; S.key = k; S.scale = sc; S.genre = g; S.tl = tl; S.seed = sd; if (on) { S.ref = R; S.rel = rel; S.relAmt = 1.0f; } return bss::generateBass (S);
            };
            auto stat = [&] (const Part& P, double& ov, double& bu, double& cl)
            {
                std::set<int> on; for (auto& e : P.ev) if (! e.mute && e.len > 0.1) on.insert ((int) std::lround (e.beat * 4)); int hit = 0, b = 0; for (int x : on) { hit += R->strength (x) > 0.05f; b += R->onsets (std::floor (x / 4.0), std::floor (x / 4.0) + 1) >= 2; } ov += on.empty() ? 0 : (double) hit / (double) on.size(); bu += on.empty() ? 0 : (double) b / (double) on.size();
                if (R->kind == EK_MELODIA && me < 7 && me != 3 && me != 4) for (auto& e : P.ev) if (e.layer < 2 && e.note > 47) for (auto& r : R->n) if (std::abs (r.note - e.note) == 1 && r.beat < e.beat + 0.3 && r.beat + r.len > e.beat + 0.15) { cl += 1; break; }
            };
            auto A = gen (false), B = gen (true); double x = 0; stat (A, ovB[rel], buB[rel], clB); stat (B, ovA[rel], buA[rel], clA); (void) x; ++cn[rel];
            const auto ss = scaleSet (k, sc); for (size_t i = 0; i < B.ev.size(); ++i) { const auto& e = B.ev[i]; ++notes; if (! ss[(size_t) (e.note % 12)]) { ++outS; if (outS < 6) std::printf ("  fuori scala: chi %s ascolta %s rel %s nota %d t %.2f\n", sn[me], sn[src], relName (rel), e.note, e.beat); } if (e.beat < 0 || e.beat + e.len > B.len() + 1e-6) ++poly;
                if (me == 8 && i + 1 < B.ev.size() && e.beat + e.len > B.ev[i + 1].beat + 0.08) ++poly; if (me >= 5 && me < 8) { const auto tu = tuning (STANDARD); if (tu[(size_t) e.str] + e.fret != e.note) ++strB; for (size_t j = i + 1; j < B.ev.size() && B.ev[j].beat < e.beat + e.len - 0.02; ++j) if (B.ev[j].str == e.str && B.ev[j].layer == e.layer) { ++strB; break; } } }
            if (B.ev.empty()) ++ecs; if (rel == R_RISPONDE && R->kind == EK_MELODIA) { ++cc; for (size_t i = 0; i < R->top.size(); ++i) { const double a = R->top[i].beat, n = i + 1 < R->top.size() ? R->top[i + 1].beat : 16; if (n - a >= 2.2) for (auto& e : B.ev) if (e.beat > a + 0.5 && e.beat < n - 0.1) { gap += 1; break; } } }
        }
        std::printf ("  colpi sugli attacchi dell'altro: INCASTRO %.0f%% -> %.0f%%  |  colpi dove l'altro e' fitto: RISPONDE %.0f%% -> %.0f%%, SOSTIENE %.0f%% -> %.0f%%\n", ovB[1] / cn[1] * 100, ovA[1] / cn[1] * 100, buB[2] / cn[2] * 100, buA[2] / cn[2] * 100, buB[3] / cn[3] * 100, buA[3] / cn[3] * 100);
        std::printf ("  semitoni contro la melodia ascoltata: %.0f -> %.0f  |  %ld note\n", clB, clA, notes);
        chk (outS == 0, "risposte sempre nella scala"); chk (poly == 0 && strB == 0, "basso a una voce, chitarra suonabile (corda e tasto giusti)"); chk (ecs == 0, "mai una parte vuota"); chk (ovA[1] / cn[1] > ovB[1] / cn[1] + 0.12, "INCASTRO aumenta gli attacchi insieme"); chk (buA[2] < buB[2] * 0.85, "RISPONDE si dirada dove l'altro suona"); chk (clA < clB * 0.35 + 1, "le seconde minori contro la melodia spariscono");
        // MIDI Jackpot: giro esatto, poi collegamento dal vivo
        auto a = mk (40), b = mk (7); a->duo.open(); b->duo.open(); auto f = a->exportMidi(); const auto ga = a->duo.meta(); chk (b->duo.hearFile (f), "trascino il MIDI di A in B"); b->regenerate(); chk (b->duo.meta().sig() == ga.sig() && b->duo.linked(), "B ha lo stesso giro (durate comprese) ed e' collegato");
        juce::Thread::sleep (20); auto settle = [&] { for (int i = 0; i < 12; ++i) { a->duo.tick(); a->regenerate(); b->duo.tick(); b->regenerate(); juce::Thread::sleep (4); } };
        settle(); const auto ka = a->settingsKey(); a->undo.beginNewTransaction(); a->setGiro (setDuration (a->giro(), 1, 2.0, a->clipLen())); a->regenerate(); juce::Thread::sleep (20); settle(); chk (b->duo.meta().tl == a->duo.meta().tl && a->settingsKey() != ka, "cambio una durata in A: B si adatta da solo");
        chk (a->duo.partnerFollowsMe == false && a->duo.waitingId == b->duo.myId(), "A vede che B lo ascolta e propone di seguirsi"); chk (a->duo.hearLive (readPart (partFile (a->duo.waitingId))), "A segue B"); a->regenerate(); juce::Thread::sleep (20); settle(); chk (a->duo.mutual() && b->duo.mutual(), "si seguono a vicenda"); 
        const auto s1 = a->settingsKey(), s2 = b->settingsKey(); const auto e1 = a->duo.epoch, e2 = b->duo.epoch; settle(); settle(); chk (s1 == a->settingsKey() && s2 == b->settingsKey() && e1 == a->duo.epoch && e2 == b->duo.epoch, "fermi: nessun rimbalzo");
        juce::Thread::sleep (20); b->undo.beginNewTransaction(); b->setV ("key", 2); b->varia(); b->regenerate(); const auto kb = b->settingsKey(); juce::Thread::sleep (20); settle(); chk (a->vi ("key") == 2 && b->settingsKey() == kb, "cambio B: A lo segue, B resta come l'ho fatto");
        b->generaGiro(); b->regenerate(); juce::Thread::sleep (20); settle(); chk (a->duo.meta().tl == b->duo.meta().tl, "GENERA GIRO in uno: l'altro prende il giro nuovo");
        juce::MemoryBlock mb; b->getStateInformation (mb); auto c = mk (-1); c->setStateInformation (mb.getData(), (int) mb.getSize()); c->regenerate(); chk (c->duo.active() && c->duo.ref->n.size() == b->duo.ref->n.size(), "progetto riaperto: ascolta ancora"); c->duo.open(); chk (c->duo.myId() != b->duo.myId(), "traccia duplicata: nome suo");
        { std::vector<RN> d; for (int q = 0; q < 4; ++q) for (double x : { 0.0, 1.5, 2.5 }) d.push_back ({ q * 4 + x, 0.1, 36, 0.9f, 1 }); for (int q = 0; q < 4; ++q) for (double x : { 1.0, 3.0 }) d.push_back ({ q * 4 + x, 0.1, 38, 0.8f, 1 }); for (int q = 0; q < 32; ++q) d.push_back ({ q * 0.5, 0.1, 42, 0.5f, 1 }); auto h = readMidi (write (d, 16, "d.mid")); chk (h.ok && h.ref.kind == EK_BATTERIA && ! h.giro.ok, "batteria riconosciuta: solo ritmo");
          bss::BSettings S; S.fig = bss::kBFigs0; S.prog = { 0, 5, 2, 6 }; S.ref = std::make_shared<Ref> (h.ref); S.relAmt = 1; auto P = bss::generateBass (S); int on = 0, k = 0; for (auto& e : P.ev) { const int q = ((int) std::lround (e.beat * 4)) % 16; ++on; k += q == 0 || q == 6 || q == 10; } std::printf ("  basso con la batteria: %d note su %d insieme alla cassa\n", k, on); chk (k >= on * 0.7, "il basso va con la cassa"); }
        chk (! readMidi (tmp.getChildFile ("nonesiste.mid")).ok, "file mancante o vuoto: errore gestito"); tmp.deleteRecursively();
    }
    if (mode == "music")
    {   // musicalita': la battuta-tipo si ripete (giro che resta), ampiezza della velocity, rivolti, nota alta che canta
        double repSum = 0, vrSum = 0; int nP = 0, inv = 0, slots = 0, repOk = 0; float vmin = 1, vmax = 0;
        for (int md = 0; md < kPModes; ++md) for (int st = 0; st < (int) pstyles (md).size(); ++st) for (int g : { (int) TRAP, (int) RNB, (int) POP, (int) GOSPEL, (int) LOFI })
        {
            const auto& sty = pstyles (md)[(size_t) st];
            PSettings S; S.mode = md; S.voicing = sty.voicing; S.rit = sty.rit; S.fig = sty.fig; S.lh = sty.lh; S.roll = sty.roll; S.pedal = sty.pedal; S.emb = sty.emb; S.dbl = sty.dbl; S.inv = sty.inv;
            S.genre = g; S.bars = 8; S.prog = progressions (g).front(); S.seed = 3 + (juce::uint32) st; S.human = 0.3f;
            auto P = generatePiano (S, false);
            // ritmo di ogni battuta (sedicesimi con attacco), confronto battuta b con b+4
            std::vector<std::set<int>> on (8);
            for (auto& e : P.ev) { if (e.len < 0.1) continue; const int b = (int) (e.beat / 4); if (b < 8) on[(size_t) b].insert ((int) std::round ((e.beat - b * 4) * 4)); }
            int same = 0; for (int b = 0; b < 3; ++b) { std::set<int> a = on[(size_t) b], c = on[(size_t) b + 4]; a.erase (16); c.erase (16); a.erase (0); c.erase (0); int in = 0; for (int x : a) in += c.count (x); const size_t un = a.size() + c.size() - (size_t) in; same += un == 0 || in >= 0.8 * (double) un; }
            repSum += same / 3.0; repOk += same >= 2;
            if (same < 2 && juce::SystemStats::getEnvironmentVariable ("JV", "0") == "1") { std::printf ("  diversa: modo %d stile %s genere %d (%d/3)\n", md, sty.name, g, same);
              if (juce::SystemStats::getEnvironmentVariable ("JD", "0") == "1") for (int b = 0; b < 8; ++b) { std::printf ("    b%d:", b); for (int x : on[(size_t) b]) std::printf (" %d", x); std::printf ("\n"); } }
            float lo = 1, hi = 0; for (auto& e : P.ev) { lo = std::min (lo, e.vel); hi = std::max (hi, e.vel); }
            vrSum += hi - lo; vmin = std::min (vmin, lo); vmax = std::max (vmax, hi);
            for (auto& c : P.chords) { ++slots; inv += c.name.contains ("/"); }
            ++nP;
        }
        std::printf ("MUSIC: %d parti, battute 1-3 uguali a 5-7: %.0f%% (parti con giro che torna %d%%), escursione velocity media %.2f (min %.2f max %.2f), accordi rivoltati %.0f%%\n",
                     nP, repSum / nP * 100, repOk * 100 / nP, vrSum / nP, vmin, vmax, inv * 100.0 / slots);
    }
    if (mode == "show")
    {   // stampa una parte: JMODE, JSTYLE, JGEN
        PSettings S; S.mode = juce::SystemStats::getEnvironmentVariable ("JMODE", "0").getIntValue(); const int st = juce::SystemStats::getEnvironmentVariable ("JSTYLE", "0").getIntValue();
        const auto& sty = pstyles (S.mode)[(size_t) st];
        S.voicing = sty.voicing; S.rit = sty.rit; S.fig = sty.fig; S.lh = sty.lh; S.roll = sty.roll; S.pedal = sty.pedal; S.emb = sty.emb; S.dbl = sty.dbl; S.inv = sty.inv;
        if (const auto tl = juce::SystemStats::getEnvironmentVariable ("JTL", ""); tl.isNotEmpty()) for (auto& t : juce::StringArray::fromTokens (tl, ";", "")) { const auto v = juce::StringArray::fromTokens (t, ":", ""); S.tl.push_back ({ v[0].getIntValue(), v[1].getDoubleValue(), v[2].getIntValue() }); }
        S.genre = juce::SystemStats::getEnvironmentVariable ("JGEN", "0").getIntValue(); S.bars = juce::SystemStats::getEnvironmentVariable ("JBARS", "4").getIntValue(); S.key = 0; S.scale = MAGGIORE; S.prog = { 0, 4, 5, 3 }; S.seed = (juce::uint32) juce::SystemStats::getEnvironmentVariable ("JSEED", "3").getIntValue(); S.human = 0;
        auto P = generatePiano (S, false);
        for (auto& c : P.chords) std::printf ("%s  ", c.name.toRawUTF8()); std::printf ("\n");
        static const char* nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        for (auto& e : P.ev) std::printf ("%6.3f %5.2f %-3s%d v%.2f L%d\n", e.beat, e.len, nn[e.note % 12], e.note / 12 - 1, e.vel, e.layer);
    }
    if (mode == "voicing" || mode == "all")
    {   // i voicing di ogni stile su i - VI - III - VII in La minore (con le none dove servono) e ii - V - I in Do
        for (int vc = 0; vc < kPVoices; ++vc)
            for (int pass = 0; pass < 2; ++pass)
            {
                PSettings S; S.voicing = vc; S.mode = P_ACCORDI; S.rit = 0; S.human = 0; S.vary = 0; S.roll = 0; S.emb = 0; S.density = 0.5f;
                if (pass == 0) { S.key = 9; S.scale = MINORE; S.prog = { 0, 5, 2, 6 }; } else { S.key = 0; S.scale = MAGGIORE; S.prog = { 1, 4, 0, 0 }; }
                auto P = generatePiano (S);
                std::printf ("%-9s", pass == 0 ? pvoiceName (vc) : "");
                for (size_t c = 0; c < P.chords.size(); ++c)
                {
                    std::vector<int> nn; for (auto& e : P.ev) if (e.slot == (int) c && e.beat < P.chordAt[c] + 0.1) nn.push_back (e.note);
                    std::sort (nn.begin(), nn.end()); nn.erase (std::unique (nn.begin(), nn.end()), nn.end());
                    juce::String s; for (int x : nn) s << noteName (x % 12) << (x / 12 - 1) << " ";
                    std::printf (" | %-6s %-26s", P.chords[c].name.toRawUTF8(), s.toRawUTF8());
                }
                std::printf ("\n");
            }
    }
    if (mode == "preview" || mode == "all")
    {   // PROVA a trasporto fermo: ogni suono deve suonare
        for (int sd = 0; sd < kPSounds; ++sd)
        {
            auto p = mk (-1); p->setV ("sound", (float) sd); p->setV ("play", 1); p->regenerate();
            Head h; h.playing = false; p->setPlayHead (&h);
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float pk = 0; int non = 0;
            for (int k = 0; k < 500; ++k) { m.clear(); p->processBlock (b, m); for (int i = 0; i < 512; ++i) pk = std::max (pk, std::abs (b.getSample (0, i))); for (const auto mm : m) non += mm.getMessage().isNoteOn(); }
            p->setPlayHead (nullptr);
            std::printf ("PROVA %-11s picco %.3f note MIDI %d %s\n", psoundName (sd), pk, non, pk > 0.02f && pk < 0.99f ? "" : "  <-- !!");
            if (pk <= 0.02f) ++bad;
        }
    }
    if (mode == "render" || mode == "all")
    {   // tutti i preset: picco, numeri finiti, CPU; blocchi irregolari uguali ai blocchi fissi
        double worst = 0;
        for (int i = 0; i < (int) presets().size(); ++i)
        {
            auto p = mk (i); auto r = run (*p, 10.0, 512);
            const float pk = juce::jmax (peakOf (r.L), peakOf (r.R)); worst = juce::jmax (worst, r.cpu);
            float rms = 0; for (float x : r.L) rms += x * x; rms = std::sqrt (rms / (float) r.L.size());
            std::printf ("%-34s picco %.3f rms %.3f note %4d cpu %5.2f%% voci %d %s\n", presets()[(size_t) i].name, pk, rms, r.ons, r.cpu, p->syn.active(), finite (r.L) && pk > 0.02f ? "" : "  <-- !!");
            if (! finite (r.L) || pk <= 0.02f) ++bad;
            if (std::getenv ("JWAV")) writeWav (juce::File (juce::String ("/tmp/piano_") + juce::String (i) + ".wav"), r);
        }
        auto a = mk (7), b2 = mk (7); auto ra = run (*a, 4.0, 512), rb = run (*b2, 4.0, 300, true);
        float d = 0; for (size_t i = 0; i < ra.L.size(); ++i) d = juce::jmax (d, std::abs (ra.L[i] - rb.L[i]));
        std::printf ("BLOCCHI IRREGOLARI: differenza massima %.6f   CPU peggiore %.2f%%\n", d, worst);
    }
    if (mode == "pezzi" || mode == "all")
    {   // due plugin collegati: uno carica un pezzo, l'altro prende la sua parte dello stesso pezzo; cambia il genere e l'altro si veste; nessun rimbalzo
        auto chk = [&bad] (bool ok, const char* s) { std::printf ("%s PEZZI: %s\n", ok ? "ok" : "!!", s); bad += ! ok; }; const auto dir0 = gtr::partsDir(); gtr::partsDir() = juce::File ("/tmp/jparti"); gtr::partsDir().deleteRecursively(); gtr::partsDir().createDirectory();
        {
            Processor A, B2; auto go = [] (Processor& p) { p.regenerate(); }; A.duo.open(); B2.duo.open(); go (A); go (B2); A.loadPiece ("DRILL | Brixton"); go (A); auto lp = gtr::readPart (gtr::partFile (A.duo.myId())); chk (lp.ok && lp.piece == "DRILL | Brixton", "il nome del pezzo viaggia col collegamento");
            chk (B2.duo.hearLive (lp), "ascolta"); go (B2); chk (B2.piece() == "DRILL | Brixton" && B2.vi ("key") == A.vi ("key") && B2.vi ("genre") == gtr::DRILL, "collegandosi prende la sua parte"); juce::Thread::sleep (30);
            A.loadPiece ("LO-FI | Neve"); go (A); B2.duo.tick(); chk (B2.piece() == "LO-FI | Neve" && B2.vi ("key") == 8 && B2.vi ("scale") == gtr::MAGGIORE, "cambia pezzo e lo segue"); const auto k = A.settingsKey(); A.duo.tick(); chk (A.settingsKey() == k, "chi ha scelto resta com'e'");
            const int d0 = B2.vi ("density"); B2.setV ("density", 0.8f); go (B2); juce::Thread::sleep (30); A.setV ("dyn", 0.3f); go (A); B2.duo.tick(); chk (std::abs (B2.v ("density") - 0.8f) < 0.01f, "se poi la ritocchi, i ritocchi restano"); juce::ignoreUnused (d0); juce::Thread::sleep (30);
            const auto s0 = B2.settingsKey(); A.curPreset = -1; A.setV ("genre", (float) gtr::HOUSE); A.generaGiro(); A.vestiGenere(); go (A); B2.duo.tick(); chk (B2.vi ("genre") == gtr::HOUSE && B2.settingsKey() != s0 && B2.piece().isEmpty(), "cambia genere e si veste");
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
    if (mode == "export") { auto p = mk (std::atoi (argv[2])); p->duo.open(); std::printf ("%s\n", p->exportMidi().getFullPathName().toRawUTF8()); return 0; }
    if (mode == "demo")
    {   // un preset al suo tempo: demo <preset> <bpm> <secondi>
        const int i = std::atoi (argv[2]); const double bpm = std::atof (argv[3]), len = std::atof (argv[4]); auto p = mk (i);
        Head h; h.bpm = bpm; p->uiBpm = bpm; p->regenerate(); p->setPlayHead (&h); Run r; const int N = (int) (len * 48000); r.L.resize ((size_t) N); r.R.resize ((size_t) N); juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        while (h.pos + 512 <= N) { m.clear(); p->processBlock (b, m); for (int k = 0; k < 512; ++k) { r.L[(size_t) (h.pos + k)] = b.getSample (0, k); r.R[(size_t) (h.pos + k)] = b.getSample (1, k); } h.pos += 512; }
        p->setPlayHead (nullptr); writeWav (juce::File ("/tmp/pdemo_" + juce::String (i) + ".wav"), r);
    }
    if (mode == "sounds")
    {   // ogni suono: una scala di note tenute e un accordo, per ascoltare e misurare
        for (int sd = 0; sd < kPSounds; ++sd)
        {
            PianoSynth s; s.prepare (48000); s.sound = sd; s.room = 0.15f;
            const int N = 48000 * 7; Run r; r.L.resize ((size_t) N); r.R.resize ((size_t) N);
            const int notes[6] = { 36, 48, 60, 72, 84, 96 }; int at = 0;
            std::vector<float> L (512), R (512);
            for (int pos = 0; pos < N; pos += 512)
            {
                const int t = pos / 24000;
                if (pos % 24000 < 512 && t < 6) { s.noteOn (notes[t], 0.3f + 0.12f * t); at = notes[t]; }
                if (pos % 24000 >= 18000 && pos % 24000 < 18512 && t < 6) s.noteOff (at);
                if (pos == 48000 * 3) { s.noteOn (57, 0.8f); s.noteOn (60, 0.7f); s.noteOn (64, 0.75f); s.noteOn (45, 0.8f); }
                if (pos == 48000 * 5) { s.noteOff (57); s.noteOff (60); s.noteOff (64); s.noteOff (45); }
                const int n = juce::jmin (512, N - pos); s.render (L.data(), R.data(), n);
                for (int i = 0; i < n; ++i) { r.L[(size_t) (pos + i)] = L[(size_t) i]; r.R[(size_t) (pos + i)] = R[(size_t) i]; }
            }
            std::printf ("SUONO %-11s picco %.3f\n", psoundName (sd), peakOf (r.L));
            writeWav (juce::File (juce::String ("/tmp/pianosound_") + juce::String (sd) + ".wav"), r);
        }
    }
    if (mode == "cal")
    {   // livelli: nota singola Do4 e accordo di 5 note a velocity 0.7 (primo secondo), per suono
        for (int sd = 0; sd < kPSounds; ++sd)
        {
            for (int kind = 0; kind < 2; ++kind)
            {
                PianoSynth s; s.prepare (48000); s.sound = sd; s.room = 0.0f; s.body = 0.5f;
                if (kind == 0) s.noteOn (60, 0.7f); else for (int n : { 45, 57, 60, 64, 69 }) s.noteOn (n, 0.7f);
                std::vector<float> L (48000), R (48000); s.render (L.data(), R.data(), 48000);
                float pk = 0, e = 0; for (int i = 0; i < 48000; ++i) { pk = juce::jmax (pk, std::abs (L[(size_t) i]), std::abs (R[(size_t) i])); e += 0.5f * (L[(size_t) i] * L[(size_t) i] + R[(size_t) i] * R[(size_t) i]); }
                std::printf ("%-11s %-7s picco %6.3f (%5.1f dB)  rms %5.1f dB\n", psoundName (sd), kind ? "accordo" : "nota", pk, 20 * std::log10 (pk + 1e-9f), 10 * std::log10 (e / 48000 + 1e-12f));
            }
        }
    }
    if (mode == "ui")
    {
        auto p = mk (std::getenv ("JPRE") ? std::atoi (std::getenv ("JPRE")) : 7);
        if (auto* e = std::getenv ("JEAR")) { p->duo.hearFile (juce::File (e)); p->regenerate(); }
        if (auto* e = std::getenv ("JNAME")) for (int i = 0; i < (int) presets().size(); ++i) if (juce::String (presets()[(size_t) i].name) == e) p->loadPreset (i);
        if (auto* e = std::getenv ("JSEZ")) { p->regenerate(); p->canz.vai (std::atoi (e)); p->regenerate(); if (std::getenv ("JFIX")) p->canz.fissaOno (gtr::SZ_STROFA); if (std::getenv ("JSONG")) { p->canz.setSuona (true); p->regenerate(); p->uiPlaying = true; p->canz.uiSez = gtr::SZ_RIT; p->canz.uiQui = 14.0; } }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor()); ed->setSize (Editor::W, Editor::H); if (std::getenv ("JOVER")) dynamic_cast<Editor*> (ed.get())->ear.over = true;
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f ("/tmp/piano_ui.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
        std::printf ("UI salvata\n");
    }
    std::printf (bad == 0 ? "TUTTO OK\n" : "PROBLEMI: %d\n", bad);
    return bad == 0 ? 0 : 1;
}
