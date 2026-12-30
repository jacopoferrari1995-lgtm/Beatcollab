#pragma once
// solo test: i pezzi per mood, una riga per pezzo da confrontare fra i tre plugin
#include "MoodSongs.h"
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
}
