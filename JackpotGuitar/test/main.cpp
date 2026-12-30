#include <set>
#include <map>
#include "../Source/GtrProcessor.h"
#include "../Source/GtrEditor.h"
#include <cstdio>
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <chrono>
#include <set>
#include "../../JackpotGuitar/Source/SongCheck.h"
using namespace gtr;

struct Head : juce::AudioPlayHead
{
    double sr = 48000, bpm = 120; juce::int64 pos = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setIsPlaying (playing); p.setBpm (bpm); p.setPpqPosition (pos / sr * bpm / 60.0); p.setTimeInSamples (pos); return p;
    }
};
static std::unique_ptr<Processor> mk (int preset)
{
    auto p = std::make_unique<Processor>(); if (preset >= 0) p->loadPreset (preset); p->setPlayConfigDetails (0, 2, 48000, 512); p->prepareToPlay (48000, 512); return p;
}
struct Run { std::vector<float> L, R; std::vector<std::pair<juce::int64, juce::String>> midi; double cpu = 0; };
// suona per len secondi; ogni blocco puo' chiamare fn (per cambiare parametri a meta')
static Run run (Processor& p, double len, int blk, bool uneven = false, std::function<void (juce::int64)> fn = {}, double bpm = 120)
{
    Head h; h.bpm = bpm; p.setPlayHead (&h);
    Run r; const juce::int64 N = (juce::int64) (len * 48000); r.L.resize ((size_t) N); r.R.resize ((size_t) N);
    juce::AudioBuffer<float> b (2, 4096); juce::MidiBuffer m; juce::Random rnd (5);
    double t = 0;
    while (h.pos < N)
    {
        int n = uneven ? 1 + rnd.nextInt (blk) : blk; n = (int) juce::jmin ((juce::int64) n, N - h.pos);
        if (fn) fn (h.pos);
        b.setSize (2, n, false, false, true); m.clear();
        const auto t0 = std::chrono::high_resolution_clock::now();
        p.processBlock (b, m);
        t += std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
        for (int i = 0; i < n; ++i) { r.L[(size_t) (h.pos + i)] = b.getSample (0, i); r.R[(size_t) (h.pos + i)] = b.getSample (1, i); }
        for (const auto mm : m) { const auto& msg = mm.getMessage(); r.midi.push_back ({ h.pos + mm.samplePosition, msg.getDescription() }); }
        h.pos += n;
    }
    r.cpu = t / len * 100.0; p.setPlayHead (nullptr);
    return r;
}
static float peakOf (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return p; }
static bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
// click: picco della derivata seconda rispetto al livello del segnale vicino
static float clickScore (const std::vector<float>& x, size_t a, size_t b)
{
    float mx = 0; for (size_t i = std::max<size_t> (a, 2); i < std::min (b, x.size()); ++i) mx = std::max (mx, std::abs (x[i] - 2 * x[i - 1] + x[i - 2]));
    return mx;
}

static int genTest()
{
    int total = 0, fail = 0, out = 0, monoV = 0, span = 0, outB = 0, neg = 0; const auto t0 = std::chrono::high_resolution_clock::now();
    for (int key = 0; key < 12; ++key) for (int sc = 0; sc < kScales; ++sc) for (int g = 0; g < kGenres; ++g) for (int mode = 0; mode < kModes; ++mode)
    {
        const int np = patternNames (mode).size();
        for (int pat = 0; pat < np; ++pat)
        {
            Settings S; S.key = key; S.scale = sc; S.genre = g; S.mode = mode; S.pattern = pat; S.vstyle = (key + pat) % kVStyles; S.tuning = (g + pat) % kTunings;
            S.seed = (juce::uint32) (key * 1000 + g * 31 + pat + 1); const auto& pl = progressions (g); S.prog = pl[(size_t) ((key + sc) % (int) pl.size())];
            S.pos = (key * 3 + pat) % 11; S.density = ((key + pat) % 5) / 4.0f; S.tech = 0.8f; S.emb = 0.6f; S.swing = (pat % 3) * 0.3f; S.human = 0.6f;
            S.borrow = (key % 3 == 0) ? 0.8f : 0.0f; S.bars = (g % 2) ? 4 : 2; S.perBar = (key % 4 == 0) ? 2 : (key % 4 == 1) ? 0 : 1; S.mood = (key + g + pat) % kMoods; S.space = (pat % 4) * 0.3f; S.bars = (key % 2) ? 8 : S.bars;
            S.lyBase = (pat + key) % 3 == 0 ? -1 : (key % 2 ? 100 + pat % 11 : pat % 7); S.lyArp = (g + pat) % 4 == 0 ? -1 : (pat + g) % 12; S.lyLead = key % 5 == 0 ? -1 : pat % 6;
            S.arpFig = (key + pat + g) % kFigs; S.arpRit = (pat + sc + key) % kRits; S.grid = { (juce::uint16) (0x1111 * (key % 3)), 0x0f0f, (juce::uint16) (0x4444 >> (pat % 3)), 0, 0x2222 };
            S.half = (pat + key) % 4 == 0;
            if ((key + pat) % 3 == 1) { static const double bl[7] = { 0.25, 0.5, 1, 1.5, 2, 3.5, 4 }; juce::Random q (key * 977 + sc * 31 + g * 7 + pat); for (int c = 0; c < 3 + q.nextInt (6); ++c) S.tl.push_back ({ q.nextInt (7), bl[q.nextInt (7)], q.nextInt (kStrums) }); }
            auto P = generateAny (S); auto sset = scaleSet (key, sc); auto tun = tuning (S.tuning);
            for (size_t i = 0; i < P.voic.size(); ++i)
            {
                ++total; const auto& v = P.voic[i]; if (v.score < -1e8 || v.count() < 2) ++fail;
                int mn = 99, mx = 0; for (int f : v.fret) if (f > 0) { mn = std::min (mn, f); mx = std::max (mx, f); } if (mx > 0 && mx - mn > 3) ++span;
            }
            for (auto& e : P.ev)
            {
                bool okN = sset[(size_t) (e.note % 12)];
                if (! okN) { const auto& c = P.chords[(size_t) e.slot]; for (int t : c.tones) okN |= t == e.note % 12; if (! c.borrowed) okN = false; }
                if (! okN) { ++out; if (out < 6) std::printf ("FUORI SCALA k%d %s %s %s pat%d nota %d borrow %.1f\n", key, scaleName (sc), genreName (g), modeName (mode), pat, e.note, S.borrow); }
                if (S.borrow == 0 && ! sset[(size_t) (e.note % 12)]) ++outB;
                if (e.beat < 0 || e.beat + e.len > P.len() + 1e-6 || e.len <= 0) ++neg;
                if (e.note != tun[(size_t) e.str] + e.fret) ++neg;
            }
            for (size_t a = 0; a < P.ev.size(); ++a) for (size_t b = a + 1; b < P.ev.size(); ++b)
            {
                const auto& x = P.ev[a]; const auto& y = P.ev[b];
                if (x.str == y.str && x.layer == y.layer && y.beat > x.beat + 1e-9 && y.beat < x.beat + x.len - 0.035) { ++monoV; if (std::getenv ("JMONO") && monoV < 30) std::printf ("CORDA %s %s pat%d lyB%d half%d x %.3f+%.3f y %.3f art%d lead%d\n", genreName (g), modeName (mode), pat, S.lyBase, (int) S.half, x.beat, x.len, y.beat, y.art, (int) y.lead); }
            }
            // i bend: dentro +-2 semitoni, e sopra un bend la nota d'arrivo e' nella scala
            for (auto& b : P.bend) if (std::abs (b.semis) > 2.3f) ++neg;
        }
    }
    const double el = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
    std::printf ("GEN: voicing %d senza voicing %d apertura>4 tasti %d | note fuori scala %d (con interscambio spento %d) | corda doppia %d | errori %d | %.1f s\n", total, fail, span, out, outB, monoV, neg, el);
    return fail + span + out + outB + monoV + neg;
}

// cantabilita' del lead: intervalli, estensione, respiri, chiusure
static int singTest (bool verbose)
{
    long notes = 0, steps = 0, big = 0, trit = 0, rangeBad = 0, noBreath = 0, endBad = 0, parts = 0; double rangeSum = 0;
    for (int style = 0; style < 6; ++style) for (int mood = 0; mood < kMoods; ++mood) for (int key = 0; key < 12; key += 1) for (int sd = 1; sd <= 3; ++sd)
    {
        Settings S; S.mode = LEAD; S.pattern = style; S.mood = mood; S.key = key; S.scale = key % 3 == 0 ? MAGGIORE : MINORE; S.genre = POP; S.bars = 8; S.seed = (juce::uint32) (sd * 7919 + key * 13 + mood); S.pos = 5; S.tech = 0.0f;
        S.prog = progressions (S.genre)[(size_t) (sd % 4)]; S.human = 0;
        auto P = generate (S); ++parts;
        std::vector<Ev> mel; for (auto& e : P.ev) if (e.lead) { if (! mel.empty() && std::abs (mel.back().beat - e.beat) < 0.02) continue; mel.push_back (e); }   // solo la voce alta (niente doppie note)
        if (mel.size() < 4) continue;
        int lo = 999, hi = 0; for (auto& e : mel) { lo = std::min (lo, e.note); hi = std::max (hi, e.note); }
        rangeSum += hi - lo; if (hi - lo > 17) ++rangeBad;
        for (size_t k = 1; k < mel.size(); ++k) { const int iv = std::abs (mel[k].note - mel[k - 1].note); ++notes; if (iv <= 2) ++steps; if (iv > 9) ++big; if (iv == 6) ++trit; }
        // respiro: in ogni frase di 4 battute almeno una pausa di mezzo battito o una nota di 2 battiti
        for (int ph = 0; ph < 2; ++ph) { bool br = false; for (size_t k = 0; k < mel.size(); ++k) { if (mel[k].beat < ph * 16 || mel[k].beat >= ph * 16 + 16) continue; const double nx = k + 1 < mel.size() ? mel[k + 1].beat : P.len(); if (nx - (mel[k].beat + mel[k].len) >= 0.45 || mel[k].len >= 1.9) br = true; } if (! br) ++noBreath; }
        // chiusura: l'ultima nota e' la fondamentale dell'accordo
        const auto& lastE = mel.back(); { const auto& c = P.chords[(size_t) lastE.slot]; if (lastE.note % 12 != c.root && lastE.note % 12 != c.third && lastE.note % 12 != c.fifth) ++endBad; }
        if (verbose && style == 0 && key == 9 && sd == 1)
        {
            std::printf ("%-12s ", moodName (mood)); for (auto& e : mel) std::printf ("%s%d%s ", noteName (e.note % 12), e.note / 12 - 1, e.len >= 1.4 ? "-" : ""); std::printf ("\n");
        }
    }
    std::printf ("CANTABILE: %ld intervalli, per grado congiunto %.0f%%, salti oltre la sesta %ld, tritoni %ld, estensione media %.1f semitoni (oltre 17: %ld), frasi senza respiro %ld, finali fuori dall'accordo %ld su %ld\n",
                 notes, 100.0 * steps / std::max (1L, notes), big, trit, rangeSum / std::max (1L, parts), rangeBad, noBreath, endBad, parts);
    return (int) (big + trit + rangeBad + noBreath + endBad);
}
// variazione: in un giro di 8 quante battute sono identiche alla prima
// densita' dell'arpeggio: quante note a ogni tacca, per qualche ritmo
static void densTest()
{
    for (int rit : { 0, 2, 4, 6, 8 })
    {
        std::printf ("DENSITA' %-18s", ritOf (rit).name);
        for (int d = 0; d <= 10; ++d)
        {
            Settings S; S.mode = ARPEGGIO; S.arpFig = 6; S.arpRit = rit; S.density = d / 10.0f; S.bars = 4; S.prog = { 0, 5, 2, 6 }; S.human = 0;
            auto P = generate (S); std::printf (" %3d", (int) P.ev.size());
        }
        std::printf ("\n");
    }
    // figure diverse sullo stesso accordo: ordine delle corde della prima battuta
    for (int f = 0; f < kFigs; ++f) if (f != kFigGrid)
    {
        Settings S; S.mode = ARPEGGIO; S.arpFig = f; S.arpRit = 0; S.density = 0.5f; S.bars = 4; S.prog = { 0 }; S.human = 0; S.emb = 0;
        auto P = generate (S); std::printf ("FIGURA %-12s corde:", figOf (f).name); for (auto& e : P.ev) if (e.beat < 4) std::printf (" %d", 6 - e.str); std::printf ("\n");
    }
}
static void varTest()
{
    for (int mood = 0; mood < kMoods; ++mood)
    {
        int same = 0, tot = 0;
        for (int pat = 0; pat < 9; ++pat) for (int mode : { ARPEGGIO, RITMICA })
        {
            if (pat >= patternNames (mode).size()) continue;
            Settings S; S.mode = mode; S.pattern = pat; S.mood = mood; S.bars = 8; S.prog = { 0, 0, 0, 0 }; S.seed = 5 + pat; S.human = 0; S.swing = 0; if (auto* vv = std::getenv ("JVARY")) S.vary = (float) std::atof (vv);
            auto P = generateAny (S);
            auto bar = [&] (int b) { std::vector<std::pair<int, int>> v; for (auto& e : P.ev) if (e.beat >= b * 4 && e.beat < b * 4 + 4) v.push_back ({ (int) std::floor ((e.beat - b * 4) * 12 + 0.25), e.note }); std::sort (v.begin(), v.end()); return v; };
            const auto b0 = bar (0); int sm = 0; for (int b = 1; b < 8; ++b) { ++tot; sm += bar (b) == b0; } same += sm;
            if (std::getenv ("JVAR") && mood == std::atoi (std::getenv ("JVAR"))) { std::printf ("  %s %s: %d", modeName (mode), patternNames (mode)[pat].toRawUTF8(), sm); for (int b = 0; b < 8; ++b) std::printf (" [%zu]", bar (b).size()); std::printf ("\n"); }
        }
        std::printf ("VARIAZIONE %-12s battute uguali alla prima: %d su %d\n", moodName (mood), same, tot);
    }
}

// arpeggi: quante sedicesime di fila senza un vuoto (prima: tutta la battuta, e la battuta dopo uguale)
static void arpFeel()
{
    int worst = 0; double avgRun = 0; int nRuns = 0, bars = 0, emptyBeats = 0;
    for (int rit = 0; rit < kRits; ++rit) for (int sd = 1; sd <= 6; ++sd)
    {
        Settings S; S.mode = ARPEGGIO; S.arpRit = rit; S.seed = (juce::uint32) sd * 31u; S.bars = 8; S.density = 0.6f;
        auto P = generateAny (S); if (! P.error.isEmpty()) continue;
        std::vector<int> on (P.bars * 16, 0); for (auto& e : P.ev) { const int k = (int) std::round (e.beat * 4); if (k >= 0 && k < (int) on.size()) on[(size_t) k] = 1; }
        int run = 0; for (int k = 0; k < (int) on.size(); ++k) { if (on[(size_t) k]) ++run; else { if (run > 0) { worst = std::max (worst, run); avgRun += run; ++nRuns; } run = 0; } }
        for (int b = 0; b < P.bars * 4; ++b) { int c = 0; for (int q = 0; q < 4; ++q) c += on[(size_t) (b * 4 + q)]; emptyBeats += c <= 1; }
        bars += P.bars;
    }
    std::printf ("ARPEGGI: sedicesime di fila al massimo %d, in media %.1f; battiti con al massimo una nota %.0f%%\n", worst, avgRun / std::max (1, nRuns), 100.0 * emptyBeats / (bars * 4));
}
// carattere del lead per genere: quante note cadono fuori dal battito, quante per grado, ribattute, altezze diverse
static void leadFeelTest()
{
    for (int g : { POP, TRAP, RNB, NEOSOUL, AFRO, EMO, PLUGG, SPERIMENTALE, MIDWEST, RAGE })
        for (int style : { 0, -1 })
        {
            long n = 0, off = 0, step = 0, rep = 0, leap = 0; std::set<int> pcs; double distinct = 0; int parts = 0;
            for (int key = 0; key < 12; ++key) for (int sd = 1; sd <= 3; ++sd)
            {
                Settings S; S.mode = LEAD; S.genre = g; S.key = key; S.scale = isMinorScale (key % 2 ? MINORE : MAGGIORE) ? MINORE : MAGGIORE; S.bars = 8; S.seed = (juce::uint32) (sd * 7919 + key * 13 + g);
                S.pattern = style >= 0 ? style : 6 + (key + sd) % 5; S.pos = 5; S.prog = progressions (g)[(size_t) (sd % (int) progressions (g).size())]; S.human = 0;
                auto P = generate (S); ++parts;
                std::vector<Ev> mel; for (auto& e : P.ev) if (e.lead) { if (! mel.empty() && std::abs (mel.back().beat - e.beat) < 0.02) continue; mel.push_back (e); }
                std::set<int> d; for (auto& e : mel) d.insert (e.note); distinct += (double) d.size();
                for (size_t k = 0; k < mel.size(); ++k)
                {
                    ++n; const double fr = mel[k].beat - std::floor (mel[k].beat); if (fr > 0.05 && fr < 0.95) ++off;
                    if (k == 0) continue; const int iv = std::abs (mel[k].note - mel[k - 1].note);
                    if (iv == 0) ++rep; else if (iv <= 2) ++step; else if (iv >= 4) ++leap;
                }
            }
            std::printf ("FEEL %-13s %-12s note in levare %3.0f%%  per grado %3.0f%%  salti %3.0f%%  ribattute %3.0f%%  altezze diverse %.1f\n", genreName (g), style >= 0 ? "MELODIA" : "STILI NUOVI",
                         100.0 * off / std::max (1L, n), 100.0 * step / std::max (1L, n), 100.0 * leap / std::max (1L, n), 100.0 * rep / std::max (1L, n), distinct / std::max (1, parts));
        }
}
// arpeggio: quante battute diverse su 8, note fuori dall'accordo (sospensioni, bassi che camminano)
static void arpVarTest()
{
    for (int g : { POP, TRAP, FOLK, RNB, LOFI, EMO })
    {
        double distinct = 0; long n = 0, nonChord = 0; int parts = 0;
        for (int key = 0; key < 12; ++key) for (int pat = 0; pat < 12; ++pat)
        {
            Settings S; S.mode = ARPEGGIO; S.genre = g; S.key = key; S.scale = key % 2 ? MINORE : MAGGIORE; S.bars = 8; S.seed = (juce::uint32) (key * 31 + pat * 7 + 1);
            S.pattern = pat; const auto fr = arpStyle (pat); S.arpFig = fr.first; S.arpRit = fr.second; S.prog = progressions (g)[(size_t) (key % (int) progressions (g).size())]; S.human = 0; S.vary = 0;
            auto P = generate (S); ++parts;
            std::set<juce::String> bars;
            for (int b = 0; b < 8; ++b) { juce::String k; for (auto& e : P.ev) if ((int) (e.beat / 4) == b) k << e.note << "@" << juce::roundToInt ((e.beat - b * 4) * 8) << " "; bars.insert (k); }
            distinct += (double) bars.size();
            for (auto& e : P.ev) { ++n; bool ct = false; for (int t : P.chords[(size_t) e.slot].tones) ct |= t == e.note % 12; nonChord += ! ct; }
        }
        std::printf ("ARPEGGIO %-10s battute diverse su 8: %.1f   note fuori dall'accordo (sospensioni, passaggi) %.1f%%\n", genreName (g), distinct / parts, 100.0 * nonChord / std::max (1L, n));
    }
}
// accordi del piano roll: cambiato e spostato solo quello slot; MIDI intero in una traccia
static int slotTest()
{
    int bad = 0;
    auto p = mk (-1); p->setV ("mode", (float) ACCORDI); p->setV ("bars", 3.0f); p->setProg ({ 0, 5, 2, 6 }); p->regenerate();
    auto P0 = p->part(); const auto n0 = P0->chords[1].name, n4 = P0->chords[5].name;
    p->setSlotChord (5, 3); p->regenerate(); auto P1 = p->part();
    const bool only = P1->chords[1].name == n0 && P1->chords[5].name != n4;
    p->setSlotOffset (5, -2); p->regenerate(); auto P2 = p->part();
    const double at = P2->chordAt[5]; double first = 1e9; for (auto& e : P2->ev) if (e.slot == 5) first = std::min (first, e.beat);
    p->setV ("mode", (float) COMPOSIZIONE); p->regenerate();
    auto f = p->exportMidi (-2); juce::MidiFile mf; juce::FileInputStream in (f); const bool rd = mf.readFrom (in);
    int notes = 0; for (int t = 0; t < mf.getNumTracks(); ++t) for (auto* ev : *mf.getTrack (t)) notes += ev->message.isNoteOn();
    int evs = 0; for (auto& e : p->part()->ev) (void) e, ++evs;
    std::printf ("ACCORDI A MANO: solo quello slot %s (%s -> %s, l'altro %s resta), spostato a %.2f (prima nota %.2f) | MIDI INTERO: tracce %d, note %d su %d\n",
                 only ? "si" : "NO", n4.toRawUTF8(), P1->chords[5].name.toRawUTF8(), n0.toRawUTF8(), at, first, rd ? mf.getNumTracks() : -1, notes, evs);
    if (! only) ++bad; if (std::abs (at - 19.5) > 0.01 || std::abs (first - at) > 0.1) ++bad; if (! rd || mf.getNumTracks() != 2 || notes != evs) ++bad;
    return bad;
}
int main (int argc, char** argv)
{
    if (std::getenv ("JTHEORY"))
    {   // teoria: nomi e note di tutti gli accordi, in scala; prestiti
        int bad = 0, tot = 0;
        for (int sc = 0; sc < kScales; ++sc) for (int key = 0; key < 12; ++key)
        {
            const auto set = scaleSet (key, sc);
            for (int d = 0; d < 7; ++d) for (int col = 0; col < kColors; ++col)
            {
                const auto c = diatonic (key, sc, d, col); ++tot;
                for (int x : c.tones) if (! set[(size_t) x]) { ++bad; std::printf ("FUORI SCALA %s %s grado %d colore %s: %s\n", noteName (key), scaleName (sc), d, colorName (col), c.name.toRawUTF8()); }
                // il nome deve corrispondere agli intervalli
                std::set<int> iv; for (int x : c.tones) iv.insert ((x - c.root + 12) % 12);
                auto has = [&] (int a) { return iv.count (a) > 0; };
                const auto n = c.name.substring (juce::String (noteName (c.root)).length());
                bool ok = true;
                if (n.startsWith ("m") && ! n.startsWith ("maj")) ok &= has (3);
                if (n.contains ("dim") || n.contains ("b5")) ok &= has (6);
                if (n.contains ("#5") || n.contains ("aug")) ok &= has (8);
                if (n.contains ("maj7") || n.contains ("maj9") || n.contains ("(maj")) ok &= has (11);
                if ((n.contains ("7") || n == "9" || n == "m9" || n == "m11") && ! n.contains ("maj") && ! n.contains ("dim7")) ok &= has (10);
                if (n.contains ("9")) ok &= has (2);
                if (n.contains ("sus4") || n.contains ("11")) ok &= has (5);
                if (n.contains ("sus2")) ok &= has (2) && ! has (3) && ! has (4);
                if (n.contains ("6")) ok &= has (9);
                if (! n.startsWith ("m") && ! n.contains ("sus") && ! n.contains ("dim")) ok &= has (4);
                if (! ok) { ++bad; std::printf ("NOME SBAGLIATO %s %s grado %d colore %s: %s\n", noteName (key), scaleName (sc), d, colorName (col), c.name.toRawUTF8()); }
            }
        }
        for (int sc : { (int) MINORE, (int) MAGGIORE, (int) DORICA })
        {
            std::printf ("%s di %s:", scaleName (sc), noteName (sc == MAGGIORE ? 0 : 9));
            for (int d = 0; d < 7; ++d) std::printf ("  %s %s", degreeRoman (d, sc, sc == MAGGIORE ? 0 : 9).toRawUTF8(), diatonic (sc == MAGGIORE ? 0 : 9, sc, d, 1).name.toRawUTF8());
            std::printf ("\n   prestiti:"); for (int d = 0; d < 7; ++d) if (canBorrow (sc, d)) std::printf ("  %s %s", degreeRoman (10 + d, sc, sc == MAGGIORE ? 0 : 9).toRawUTF8(), borrowedChord (sc == MAGGIORE ? 0 : 9, sc, d, 0).name.toRawUTF8());
            std::printf ("\n   colori sul I:"); for (int col = 0; col < kColors; ++col) std::printf ("  %s", diatonic (sc == MAGGIORE ? 0 : 9, sc, 0, col).name.toRawUTF8());
            std::printf ("\n   colori sul V:"); for (int col = 0; col < kColors; ++col) std::printf ("  %s", diatonic (sc == MAGGIORE ? 0 : 9, sc, 4, col).name.toRawUTF8());
            std::printf ("\n");
        }
        std::printf ("TEORIA: %d accordi, %d errori\n", tot, bad);
        return 0;
    }

    if (argc > 1 && juce::String (argv[1]) == "feel") { juce::ScopedJuceInitialiser_GUI g0; arpFeel(); return 0; }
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
    if (mode == "gen" || mode == "all") bad += genTest();
    if (mode == "sing" || mode == "all") bad += singTest (mode == "sing");
    if (mode == "var" || mode == "all") varTest();
    if (mode == "lead" || mode == "all") leadFeelTest();
    if (mode == "arpvar" || mode == "all") arpVarTest();
    if (mode == "slot" || mode == "all") bad += slotTest();
    if (mode == "dens" || mode == "all") densTest();
    if (mode == "render" || mode == "all")
    {
        for (int i = 0; i < (int) presets().size(); ++i)
        {
            auto p = mk (i); auto r = run (*p, 8.0, 512);
            auto r2 = run (*mk (i), 8.0, 300, true);
            std::sort (r.midi.begin(), r.midi.end()); std::sort (r2.midi.begin(), r2.midi.end());
            int notes = 0; for (auto& m : r.midi) notes += m.second.startsWith ("Note on");
            bool same = r.midi.size() == r2.midi.size(); if (same) for (size_t k = 0; k < r.midi.size(); ++k) same &= r.midi[k] == r2.midi[k];
            if (! same && std::getenv ("JDBG")) { for (size_t k = 0; k < std::min (r.midi.size(), r2.midi.size()); ++k) if (r.midi[k] != r2.midi[k]) { for (size_t q = k > 2 ? k - 2 : 0; q < k + 3 && q < r.midi.size(); ++q) std::printf ("  A %lld %s | B %lld %s\n", (long long) r.midi[q].first, r.midi[q].second.toRawUTF8(), (long long) r2.midi[q].first, r2.midi[q].second.toRawUTF8()); break; } std::printf ("  sizes %zu %zu\n", r.midi.size(), r2.midi.size()); }
            float diff = 0; for (size_t k = 0; k < r.L.size(); ++k) diff = std::max (diff, std::abs (r.L[k] - r2.L[k]));
            const float pk = std::max (peakOf (r.L), peakOf (r.R));
            const bool ok = finite (r.L) && finite (r.R) && pk < 1.0f && pk > 0.02f && same && notes > 0;
            if (! ok) ++bad;
            std::printf ("%-34s note %4d  picco %5.1f dB  cpu %5.2f%%  MIDI uguale a blocchi diversi %s  audio diff %.1e %s\n", presets()[(size_t) i].name, notes, juce::Decibels::gainToDecibels (pk), r.cpu, same ? "SI" : "NO", diff, ok ? "" : "  <-- !!");
        }
    }
    if (mode == "clicks" || mode == "all")
    {
        // salti dei parametri del suono a meta' di una nota tenuta
        const char* ids[] = { "tone", "bodyAmt", "drive", "space", "width", "vol", "body", "listen" };
        // un accordo tenuto (niente nuove pizzicate), il parametro salta a 1 secondo: la differenza con la corsa senza salto non deve avere scatti
        auto hold = [] (const char* id, bool jump)
        {
            auto p = mk (-1); p->setV ("live", 0); p->setV ("body", CRUNCH);
            juce::AudioBuffer<float> b (2, 256); std::vector<float> out;
            for (int blk = 0; blk < 3 * 48000 / 256; ++blk)
            {
                juce::MidiBuffer m; if (blk == 0) for (int n : { 45, 52, 57, 60, 64 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                if (jump && blk == 48000 / 256) { auto* prm = p->apvts.getParameter (id); prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f); }
                p->processBlock (b, m); for (int i = 0; i < 256; ++i) out.push_back (b.getSample (0, i));
            }
            return out;
        };
        for (auto* id : ids)
        {
            const auto base = hold (id, false), r = hold (id, true);
            std::vector<float> d (r.size()); for (size_t q = 0; q < d.size(); ++q) d[q] = r[q] - base[q];
            float rms = 0; for (size_t q = 44000; q < 48000; ++q) rms += base[q] * base[q]; rms = std::sqrt (rms / 4000);
            const float c0 = clickScore (d, 47900, 70000), cb = clickScore (base, 47900, 70000), cr = clickScore (r, 47900, 70000);
            // un cambio morbido non puo' avere una derivata seconda piu' ripida del suono stesso (prima o dopo il cambio)
            const bool ok = c0 <= std::max (cb, cr) * 1.1f + 1e-5f;
            if (! ok) ++bad;
            std::printf ("click %-8s  scatto nella differenza %.5f  (suono prima %.5f, dopo %.5f)  %s\n", id, c0, cb, cr, ok ? "ok" : "<-- CLICK");
        }
        {   // cambio di giro, di modo e di accordo mentre suona
            auto p = mk (1); auto r = run (*p, 6.0, 512, false, [&] (juce::int64 pos) { if (pos == 512 * 150) { p->setV ("mode", RITMICA); p->regenerate(); } if (pos == 512 * 300) { p->generaGiro(); p->regenerate(); } if (pos == 512 * 420) { p->setV ("key", 2); p->regenerate(); } });
            std::printf ("cambi in corsa: picco %.1f dB, finito %s\n", juce::Decibels::gainToDecibels (std::max (peakOf (r.L), peakOf (r.R))), finite (r.L) ? "si" : "NO");
        }
    }
    if (mode == "midi" || mode == "all")
    {
        auto p = mk (3); p->uiBpm = 140; auto f = p->exportMidi();
        juce::FileInputStream in (f); juce::MidiFile mf; const bool rd = mf.readFrom (in);
        int on = 0, pw = 0; double last = 0;
        if (rd) for (int t = 0; t < mf.getNumTracks(); ++t) for (auto* e : *mf.getTrack (t)) { on += e->message.isNoteOn(); pw += e->message.isPitchWheel(); last = std::max (last, e->message.getTimeStamp()); }
        std::printf ("MIDI: %s letto %s, note %d, pitch bend %d, fine a %.2f battiti\n", f.getFileName().toRawUTF8(), rd ? "si" : "NO", on, pw, last / 960.0);
        if (! rd || on == 0) ++bad;
        // WAV: tutto e un solo strato in composizione
        auto wavInfo = [&] (const juce::File& w) { juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (w)); if (! r) return std::make_pair (0.0, 0.0f);
            juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true); return std::make_pair (r->lengthInSamples / r->sampleRate, b.getMagnitude (0, b.getNumSamples())); };
        auto w = wavInfo (p->exportWav()); std::printf ("WAV clip: %.1f s, picco %.2f\n", w.first, w.second); if (w.second < 0.02f) ++bad;
        p->setV ("mode", (float) COMPOSIZIONE); p->regenerate();
        auto wa = wavInfo (p->exportWav (-1)); std::printf ("WAV composizione tutto: %.1f s, picco %.2f\n", wa.first, wa.second);
        for (int ly = 0; ly < 3; ++ly) { auto wl = wavInfo (p->exportWav (ly)); std::printf ("WAV strato %d: %.1f s, picco %.2f\n", ly, wl.first, wl.second); if (wl.second < 0.01f) ++bad; }
    }
    if (mode == "cpu" || mode == "all")
    {
        for (int body = 0; body < kBodies; ++body)
        {
            auto p = mk (13); p->setV ("body", (float) body); p->setV ("density", 1.0f); p->regenerate();
            auto r = run (*p, 10.0, 128); std::printf ("cpu %-9s %5.2f%% (blocchi da 128, pop acustica piena)\n", bodyName (body), r.cpu);
        }
    }
    if (mode == "alias")
    {   // CRUNCH: nota acuta, energia non armonica
        auto p = mk (-1); p->setV ("body", CRUNCH); p->setV ("drive", 1.0f); p->setV ("live", 0); p->setV ("space", 0); p->setV ("width", 0);
        juce::AudioBuffer<float> b (2, 48000 * 2); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 88, (juce::uint8) 120), 0);
        p->processBlock (b, m);
        std::vector<float> x ((size_t) 32768); for (size_t i = 0; i < x.size(); ++i) x[i] = b.getSample (0, (int) i + 4800) * (0.5f - 0.5f * std::cos (6.2831853f * i / 32767.0f));
        juce::dsp::FFT fft (15); std::vector<float> d (65536, 0); std::copy (x.begin(), x.end(), d.begin()); fft.performFrequencyOnlyForwardTransform (d.data());
        const double f0 = 440 * std::pow (2.0, (88 - 69) / 12.0); double harm = 0, rest = 0;
        for (int k = 4; k < 16384; ++k) { const double f = k * 48000.0 / 32768; const double h = f / f0; const double e = d[(size_t) k] * d[(size_t) k]; if (std::abs (h - std::round (h)) < 0.03) harm += e; else rest += e; }
        std::printf ("alias CRUNCH nota %d: non armonico %.1f dB sotto le armoniche\n", 88, 10 * std::log10 (harm / (rest + 1e-12)));
    }
    if (mode == "edit" || mode == "all")
    {   // modifica a mano: resta dopo la rigenerazione e nel salvataggio, sparisce se cambi il giro, torna con annulla
        auto p = mk (1); auto P = *p->part(); const size_t n0 = P.ev.size();
        P.ev.erase (P.ev.begin()); P.ev[0].note += 2; p->commitEdit (P); p->regenerate();
        const bool kept = p->edited() && p->part()->ev.size() == n0 - 1;
        juce::MemoryBlock mb; p->getStateInformation (mb); auto q = mk (-1); q->setStateInformation (mb.getData(), (int) mb.getSize());
        const bool saved = q->edited() && q->part()->ev.size() == n0 - 1;
        p->undo.beginNewTransaction(); p->setProg ({ 0, 3, 4, 0 }); p->regenerate(); const bool gone = ! p->edited();
        const auto k1 = p->settingsKey(); p->undo.undo(); p->regenerate(); const bool back = p->edited();
        if (! back) std::printf ("  chiave dopo annulla %s\n  chiave salvata      %s\n  prima del cambio    %s\n", p->settingsKey().toRawUTF8(), p->apvts.state.getProperty ("editKey").toString().toRawUTF8(), k1.toRawUTF8());
        std::printf ("MODIFICHE: restano %s, salvate %s, via se cambi il giro %s, tornano con annulla %s\n", kept ? "si" : "NO", saved ? "si" : "NO", gone ? "si" : "NO", back ? "si" : "NO");
        if (! (kept && saved && gone && back)) ++bad;
    }
    if (mode == "lock")
    {   // cambiare modo o VARIA non cambia gli accordi; GIRO BLOCCATO resiste ad A CASO e ai preset
        auto p = mk (1); p->setV ("borrow", 0.7f); p->setV ("mode", (float) RITMICA); p->regenerate();
        auto names = [&] { juce::StringArray s; for (auto& c : p->part()->chords) s.add (c.name); return s.joinIntoString (" "); };
        const auto a = names(); p->setV ("mode", (float) ARPEGGIO); p->regenerate(); const auto b = names(); p->varia(); p->regenerate(); const auto c = names();
        p->setProgLocked (true); const auto pr = p->prog(); const float k = p->v ("key"), sc = p->v ("scale");
        p->aCaso(); p->regenerate(); const bool keep1 = p->prog() == pr && p->v ("key") == k && p->v ("scale") == sc; const auto d = names();
        p->loadPreset (5); const bool keep2 = p->prog() == pr && p->v ("key") == k; p->generaGiro(); const bool keep3 = p->prog() == pr;
        std::printf ("ACCORDI ritmica [%s] arpeggio [%s] varia [%s] -> %s | bloccato: a caso %s [%s], preset %s, genera giro %s\n", a.toRawUTF8(), b.toRawUTF8(), c.toRawUTF8(), a == b && b == c ? "uguali" : "DIVERSI",
                     keep1 ? "ok" : "NO", d.toRawUTF8(), keep2 ? "ok" : "NO", keep3 ? "ok" : "NO");
        if (! (a == b && b == c && keep1 && keep2 && keep3)) ++bad;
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
    if (mode == "snap")
    {
        auto p = mk (std::getenv ("JPRESET") ? std::atoi (std::getenv ("JPRESET")) : 1);
        run (*p, 1.3, 512);
        if (auto* t = std::getenv ("JTHEME")) skin::cur() = std::atoi (t);
        if (std::getenv ("JGRID")) p->setV ("arpFig", (float) kFigGrid);
        if (std::getenv ("JSLOT")) { p->setSlotChord (5, 3); p->setSlotOffset (2, -2); p->regenerate(); }
        if (auto* e = std::getenv ("JEAR")) { p->duo.hearFile (juce::File (e)); p->regenerate(); }
        if (auto* e = std::getenv ("JNAME")) for (int i = 0; i < (int) presets().size(); ++i) if (juce::String (presets()[(size_t) i].name) == e) p->loadPreset (i);
        if (auto* e = std::getenv ("JSEZ")) { p->regenerate(); p->canz.vai (std::atoi (e)); p->regenerate(); if (std::getenv ("JFIX")) p->canz.fissaOno (gtr::SZ_STROFA); if (std::getenv ("JSONG")) { p->canz.setSuona (true); p->regenerate(); p->uiPlaying = true; p->canz.uiSez = gtr::SZ_RIT; p->canz.uiQui = 14.0; } }
        Editor ed (*p); if (std::getenv ("JOVER")) ed.ear.over = true; if (std::getenv ("JBROWSE")) ed.browser.open(); if (std::getenv ("JGRID")) ed.gridEdit = true;
        auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, std::getenv ("JX2") ? 2.0f : 1.0f);
        juce::File f (argc > 2 ? argv[2] : "/tmp/gtr.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snap %s\n", f.getFullPathName().toRawUTF8());
    }
    if (mode == "wav")
    {   // ascolto: un preset su file
        const int pi = argc > 2 ? std::atoi (argv[2]) : 1; auto p = mk (pi); auto r = run (*p, 8.0, 512, false, {}, argc > 4 ? std::atof (argv[4]) : 120.0);
        juce::File f (argc > 3 ? argv[3] : "/tmp/gtr.wav"); f.deleteFile();
        juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), 48000, 2, 24, {}, 0));
        juce::AudioBuffer<float> b (2, (int) r.L.size()); for (size_t i = 0; i < r.L.size(); ++i) { b.setSample (0, (int) i, r.L[i]); b.setSample (1, (int) i, r.R[i]); }
        wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
    std::printf (bad ? "\nPROBLEMI: %d\n" : "\nTUTTO OK\n", bad);
    return bad ? 1 : 0;
}
