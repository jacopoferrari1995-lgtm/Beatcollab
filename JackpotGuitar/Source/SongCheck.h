#pragma once
// solo test: i pezzi per mood, una riga per pezzo da confrontare fra i tre plugin
#include "MoodSongs.h"
#include "Canzone.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>
#include <cstdlib>
#include <set>
namespace gtr
{
template <class Mk, class PresetList> int songCheck (Mk mk, const PresetList& L, bool print)
{
    int bad = 0; std::vector<std::set<int>> rh; std::vector<std::string> nm; int k0 = (int) L.size() - kSongs();
    for (int i = k0; i < (int) L.size(); ++i)
    {
        const auto& s = songOf (i - k0); auto p = mk (i); auto P = p->part(); const auto ss = scaleSet (s.key, s.scale); const auto want = songCells (s.giro);
        int out = 0, lo = 127, hi = 0; std::set<int> on; std::set<int> bars; double tot = 0; for (auto& c : want) tot += c.beats;
        for (auto& e : P->ev) { if (e.mute) continue; lo = juce::jmin (lo, e.note); hi = juce::jmax (hi, e.note); on.insert ((int) std::lround (e.beat * 4)); bars.insert ((int) (e.beat / 4 + 0.02));
            bool ok = ss[(size_t) (e.note % 12)]; if (! ok) for (auto& c : P->chords) if (c.borrowed) for (int t : c.tones) ok |= t % 12 == e.note % 12; out += ! ok; }
        if (auto* df = std::getenv ("JDUMP")) { static std::FILE* f = std::fopen (df, "w"); for (auto& e : P->ev) std::fprintf (f, "%s\t%d\t%.4f\t%.4f\t%d\t%.3f\t%d\t%d\n", s.name, s.bpm, e.beat, e.len, e.note, e.vel, (int) e.mute, e.layer); std::fflush (f); }
        for (auto& c : want) if (codeDeg (c.code) >= 10 && ! canBorrow (s.scale, codeDeg (c.code) - 10)) { std::printf ("PRESTITO NON AMMESSO %s\n", s.name); ++bad; }
        const auto got = giroOf (*p); juce::String a, b; for (auto& c : want) a << c.code << ":" << c.beats << " "; for (auto& c : got) b << c.code << ":" << c.beats << " ";
        const bool err = out || P->error.isNotEmpty() || a != b || (int) bars.size() < juce::jmin (3, P->bars / 2) || std::fmod (32.0, tot) != 0 || p->vi ("key") != s.key || p->vi ("scale") != s.scale;
        bad += err; juce::String cs; double last = -1; for (size_t c = 0; c < P->chords.size(); ++c) { if (c < P->chordAt.size()) last = P->chordAt[c]; juce::ignoreUnused (last); cs << P->chords[c].name << " "; }
        if (print || err) std::printf ("%s%-38s %3d note %2d attacchi/8bt %3d-%3d fuori %d | %s%s\n", err ? "!! " : "", s.name, (int) P->ev.size(), (int) on.size(), lo, hi, out, cs.toRawUTF8(), a != b ? (" GIRO " + a + "/ " + b).toRawUTF8() : "");
        rh.push_back (on); nm.push_back (s.name);
    }
    int twins = 0; for (size_t i = 0; i < rh.size(); ++i) for (size_t j = i + 1; j < rh.size(); ++j) { std::vector<int> x; std::set_intersection (rh[i].begin(), rh[i].end(), rh[j].begin(), rh[j].end(), std::back_inserter (x)); const double u = (double) (rh[i].size() + rh[j].size() - x.size()); if (u > 0 && x.size() / u > 0.97) { ++twins; if (print && nm[i].substr (0, 5) == nm[j].substr (0, 5)) std::printf ("  stesso ritmo nello stesso mood: %s = %s\n", nm[i].c_str(), nm[j].c_str()); } }
    std::printf ("PEZZI PER MOOD E GENERE: %d, problemi %d, coppie con lo stesso ritmo %d\n", (int) rh.size(), bad, twins); return bad;
}
// CANZONE: ogni sezione di un pezzo, quanto suona e quanto somiglia al rit
template <class Pr> double somiglia (const Part& a, const Part& b)
{   // quanti intervalli della linea alta di a si ritrovano, nello stesso ordine, in b (coppie di note vicine)
    auto top = [] (const Part& p) { std::vector<int> t; for (auto& g : gesti (p)) if (g.top > 0) t.push_back (g.top); return t; }; const auto x = top (a), y = top (b); if (x.size() < 2 || y.size() < 2) return 0; auto coppie = [] (const std::vector<int>& v) { std::map<int, int> m; for (size_t i = 1; i < v.size(); ++i) ++m[v[i] - v[i - 1]]; return m; }; auto A = coppie (x), B = coppie (y); double hit = 0, tot = 0; for (auto& k : B) { tot += k.second; if (A.count (k.first)) hit += k.second; } return hit / tot;
}
template <class Mk, class PresetList> int sezCheck (Mk mk, const PresetList& L, const juce::String& only, bool print)
{
    int bad = 0, n = 0; double dens[kSez] {}, som[kSez] {}; int ns[kSez] {}, vuote = 0;
    for (int i = 0; i < (int) L.size(); ++i)
    {
        if (only.isNotEmpty() && ! juce::String (L[(size_t) i].name).contains (only)) continue; auto p = mk (i); ++n; const auto ss = scaleSet (p->vi ("key"), p->vi ("scale")); const Part rit = *p->mainPart();
        for (int v = 0; v < (only.isNotEmpty() ? 1 : 3); ++v) for (int z = 0; z < kSez; ++z)
        {
            p->canz.vai (z); p->canz.setVar (z, z == SZ_RIT ? v * 3 : v); p->regenerate(); auto P = p->part(); int out = 0; std::set<int> on; double fine = 0; bool ord = true; for (size_t k = 0; k < P->ev.size(); ++k) { const auto& e = P->ev[k]; if (k > 0 && e.beat < P->ev[k - 1].beat - 1e-6) ord = false; fine = juce::jmax (fine, e.beat + e.len); if (e.mute) continue; on.insert ((int) std::lround (e.beat * 4)); bool ok = ss[(size_t) (((e.note % 12) + 12) % 12)]; if (! ok) for (auto& c : P->chords) if (c.borrowed) for (int t : c.tones) ok |= t % 12 == e.note % 12; out += ! ok; if (e.len < 0.01 || e.beat < 0) ++out; }
            double tot = 0; for (auto& c : giroSez (z, giroOf (*p), p->vi ("scale"), p->canz.var (z))) tot += c.beats; const bool err = out || ! ord || fine > P->len() + 0.01 || P->bars != sezBars (z, rit.bars) || std::fmod (P->len(), 4.0) != 0; bad += err;
            dens[z] += (double) on.size() / P->bars; som[z] += somiglia<int> (rit, *P); ++ns[z]; vuote += P->ev.empty(); if (P->ev.empty() && std::getenv ("JVUOTE")) std::printf ("VUOTA %s %s v%d [%s]\n", L[(size_t) i].name, sezName (z), v, z == SZ_INTRO ? introOf (p->canz.intro()).name : ruolo (famOf (p->vi ("genre")), z, p->sezWho(), p->canz.var (z)));
            if (print || err) { juce::String cs; for (size_t c = 0; c < P->chords.size(); ++c) cs << P->chords[c].name << " "; std::printf ("%s%-30s %-7s v%d %2d bt  %4.1f attacchi/bt  somiglia %.0f%%  fuori %d | %s\n", err ? "!! " : "", L[(size_t) i].name, sezName (z), v, P->bars, (double) on.size() / P->bars, 100 * somiglia<int> (rit, *P), out, cs.toRawUTF8()); }
        }
    }
    for (int z = 0; z < kSez; ++z) std::printf ("  %-7s in media %.1f attacchi a battuta, somiglianza col rit %.0f%%\n", sezName (z), dens[z] / juce::jmax (1, ns[z]), 100 * som[z] / juce::jmax (1, ns[z])); std::printf ("SEZIONI: %d preset, problemi %d, parti vuote %d\n", n, bad, vuote); return bad;
}
// fissare, correggere, variare, annullare, salvare, suonare tutta la forma, seguirsi
template <class Mk, class PresetList> int canzCheck (Mk mk, const PresetList& L)
{
    int bad = 0; auto chk = [&] (bool ok, const char* w) { if (! ok) ++bad; std::printf ("  %s %s\n", ok ? "ok" : "NO", w); };
    auto idx = [&] (const char* n) { for (int i = 0; i < (int) L.size(); ++i) if (juce::String (L[(size_t) i].name) == n) return i; return 0; }; auto fp = [] (const Part& P) { juce::String s; for (auto& e : P.ev) s << e.note << "@" << juce::String (e.beat, 2) << "/" << juce::String (e.len, 2) << " "; return s; };
    auto p = mk (idx ("SCURO | Veleno")); auto go = [&] { p->regenerate(); }; auto now = [&] { return fp (*p->part()); }; const auto rit = now(); chk (rit == fp (*p->mainPart()), "senza toccare niente il preset e' quello di prima");
    p->canz.vai (SZ_STROFA); go(); const auto st = now(); chk (st != rit && fp (*p->mainPart()) == rit, "la strofa e' un'altra parte e il rit resta"); go(); chk (now() == st, "rifatta, e' identica");
    int div = 0, tot = 0; for (int i = 0; i < (int) L.size(); i += 7) { auto q = mk (i); for (int z = 0; z < kSez; ++z) { q->canz.vai (z); q->regenerate(); const auto a = fp (*q->part()); q->varia(); q->regenerate(); ++tot; div += fp (*q->part()) != a; } } std::printf ("  VARIA cambia la sezione %d volte su %d\n", div, tot); chk (div > tot * 0.95, "VARIA cambia davvero");
    p->varia(); go(); const auto st2 = now(); chk (st2 != st && fp (*p->mainPart()) == rit, "VARIA su una sezione lascia stare il rit"); p->undo.undo(); go(); chk (now() == st, "annulla torna alla strofa di prima"); p->undo.redo(); go(); chk (now() == st2, "ripeti");
    p->undo.beginNewTransaction(); p->canz.fissaOno (SZ_STROFA); go(); chk (p->canz.fissa (SZ_STROFA) && now() == st2, "fissata"); p->canz.vai (SZ_RIT); go(); p->varia(); go(); const auto rit2 = now(); chk (rit2 != rit, "VARIA sul rit lo cambia"); p->canz.vai (SZ_STROFA); go(); chk (now() == st2, "la strofa fissata resta");
    p->canz.vai (SZ_BRIDGE); go(); Part e = *p->part(); if (! e.ev.empty()) e.ev[0].len *= 0.5; e.ev.resize (e.ev.size() / 2 + 1); p->commitEdit (e); go(); const auto br = now(); chk (p->edited() && (int) p->part()->ev.size() == (int) e.ev.size(), "le correzioni a mano restano nella sezione"); p->canz.vai (SZ_RIT); go(); chk (! p->edited() && now() == rit2, "e non toccano il rit"); p->canz.vai (SZ_BRIDGE); go(); chk (now() == br, "tornando, ci sono ancora");
    { juce::MemoryBlock mb; p->getStateInformation (mb); auto q = mk (0); q->setStateInformation (mb.getData(), (int) mb.getSize()); q->regenerate(); chk (q->canz.sez() == SZ_BRIDGE && fp (*q->part()) == br && q->canz.fissa (SZ_STROFA), "salvato e riaperto"); }
    p->clearEdit(); go(); chk (now() != br, "togliere le correzioni"); p->canz.vai (SZ_RIT); go(); Part m = *p->part(); for (auto& x : m.ev) x.note += 12; p->commitEdit (m); go(); p->canz.vai (SZ_OUTRO); go(); double a = 0, b = 0; for (auto& x : p->part()->ev) a += x.note; a /= juce::jmax ((size_t) 1, p->part()->ev.size()); p->canz.vai (SZ_RIT); p->clearEdit(); go(); p->canz.vai (SZ_OUTRO); go(); for (auto& x : p->part()->ev) b += x.note; b /= juce::jmax ((size_t) 1, p->part()->ev.size()); std::printf ("  altezza media dell'outro: %.1f contro %.1f\n", a, b); chk (a > b + 3, "un rit corretto a mano si porta dietro le sezioni");
    p->loadPreset (idx ("POP | Radio")); go(); chk (p->canz.sez() == SZ_RIT && ! p->canz.fissa (SZ_STROFA), "un altro preset riparte pulito");
    // la canzone intera
    bool ok = true, dentro = true; for (int i = 0; i < (int) L.size(); i += 5) { auto q = mk (i); q->canz.setSuona (true); q->regenerate(); const auto T = q->canz.tutta(); if (T == nullptr) { ok = false; continue; } int bt = 0; for (auto& f : q->canz.forma()) bt += f.second; ok &= T->part.bars == bt && T->part.chords.size() == T->part.chordAt.size(); double at = 0; for (auto& z : T->pz) { ok &= std::abs (z.da - at) < 0.001; at += z.len; } for (auto& x : T->part.ev) dentro &= x.slot >= 0 && x.slot < (int) T->part.chords.size() && x.beat >= 0 && x.beat + x.len <= T->part.len() + 0.01; } chk (ok, "la forma ha le battute giuste"); chk (dentro, "nessuna nota fuori dalla canzone");
    { p->canz.setSuona (false); go(); const int n = p->part()->bars; const auto f1 = p->exportMidi(), f2 = p->exportCanzone (false); juce::MidiFile a1, a2; juce::FileInputStream i1 (f1), i2 (f2); a1.readFrom (i1); a2.readFrom (i2); auto conta = [] (juce::MidiFile& mf) { int k = 0; for (int t = 0; t < mf.getNumTracks(); ++t) for (auto* h : *mf.getTrack (t)) k += h->message.isNoteOn(); return k; }; const int c1 = conta (a1), c2 = conta (a2); std::printf ("  %s: %d note, %s: %d note\n", f1.getFileName().toRawUTF8(), c1, f2.getFileName().toRawUTF8(), c2); chk (c2 > c1 * 3 && f1 != f2 && n > 0 && p->canz.tutta() == nullptr, "si trascina la canzone intera in un file"); }
    // collegati: vanno insieme nella stessa sezione, senza rimbalzi
    { auto A = mk (0), B = mk (0); A->duo.open(); B->duo.open(); A->loadPiece ("SCURO | Veleno"); A->regenerate(); auto lp = readPart (partFile (A->duo.myId())); B->duo.hearLive (lp); B->regenerate(); juce::Thread::sleep (30); A->canz.vai (SZ_STROFA); A->regenerate(); B->duo.tick(); B->regenerate(); std::printf ("  sezione %d, pezzo %s\n", B->canz.sez(), B->piece().toRawUTF8()); chk (B->canz.sez() == SZ_STROFA && B->piece() == "SCURO | Veleno", "chi e' collegato va nella stessa sezione"); const auto k = fp (*B->part()); juce::Thread::sleep (30); A->duo.tick(); chk (A->canz.sez() == SZ_STROFA, "chi ha scelto resta"); A->canz.setSuona (true); A->canz.put ("forma", "0:4 1:8 3:8"); A->regenerate(); B->duo.tick(); B->regenerate(); chk (B->canz.suona() && B->canz.tutta() != nullptr && B->canz.tutta()->part.bars == 20, "e nella stessa canzone"); juce::ignoreUnused (k); juce::Thread::sleep (30); A->canz.vai (SZ_RIT); A->regenerate(); B->duo.tick(); B->regenerate(); chk (B->canz.sez() == SZ_RIT, "torna al rit"); }
    return bad;
}
template <class Mk, class PresetList> void formaDump (Mk mk, const PresetList& L, const char* f)
{
    if (auto* o = std::fopen (f, "w")) { for (int i = 0; i < (int) L.size(); ++i) { auto p = mk (i); if (p->piece().isEmpty()) continue; p->canz.setSuona (true); p->regenerate(); const auto T = p->canz.tutta(); if (T == nullptr) continue; for (auto& z : T->pz) std::fprintf (o, "S\t%s\t%d\t%.2f\t%.2f\t%d\n", L[(size_t) i].name, z.sez, z.da, z.len, 0); for (auto& e : T->part.ev) if (! e.mute) std::fprintf (o, "N\t%s\t%d\t%.3f\t%.3f\t%.2f\n", L[(size_t) i].name, e.note, e.beat, e.len, e.vel); } std::fclose (o); }
}
// la canzone intera in audio, dal suono interno
template <class Pr> bool cantaWav (Pr& p, double bpm, const juce::File& f)
{
    struct PH : juce::AudioPlayHead { double ppq = 0, bpm = 120; juce::Optional<PositionInfo> getPosition() const override { PositionInfo q; q.setIsPlaying (true); q.setPpqPosition (ppq); q.setBpm (bpm); return q; } } ph; ph.bpm = bpm; p.setPlayHead (&ph); p.uiBpm = bpm; p.apvts.state.setProperty ("canzone", true, nullptr); p.setV ("live", 1); p.setV ("listen", 1); p.regenerate(); const auto T = p.canz.tutta(); if (T == nullptr) return false; const double L = T->part.len(), sr = 48000; p.prepareToPlay (sr, 512); const int N = (int) ((L * 60 / bpm + 2) * sr); juce::AudioBuffer<float> o (2, N), b (2, 512); o.clear(); juce::MidiBuffer m; for (int s = 0; s + 512 <= N; s += 512) { ph.ppq = s / sr * bpm / 60; b.clear(); m.clear(); p.processBlock (b, m); for (int c = 0; c < 2; ++c) o.copyFrom (c, s, b, c, 0, 512); }
    p.setPlayHead (nullptr); f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream()); if (os == nullptr) return false; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), sr, 2, 24, {}, 0)); os.release(); wr->writeFromAudioSampleBuffer (o, 0, N); juce::String z; for (auto& x : T->pz) z << sezName (x.sez) << " " << (int) (x.len / 4) << " | "; std::printf ("%s\n%s %d battute, picco %.2f\n", f.getFullPathName().toRawUTF8(), z.toRawUTF8(), (int) (L / 4), o.getMagnitude (0, N)); return true;
}
}
