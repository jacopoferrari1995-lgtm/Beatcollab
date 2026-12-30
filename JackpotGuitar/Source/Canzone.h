#pragma once
// CANZONE: dentro ogni plugin, il rit (la parte del preset) e le sezioni ricavate da lui. Quale si vede, quali sono fissate, la forma intera.
#include "Sezioni.h"
#include <atomic>

namespace gtr
{
template <class Pr> struct Canzone
{
    Pr& p; explicit Canzone (Pr& x) : p (x) {}
    struct Pezzo { double da = 0, len = 0, giro = 0; int sez = SZ_RIT; }; struct Tutta { Part part; std::vector<Pezzo> pz; };
    std::shared_ptr<const Tutta> tutta() const { return std::atomic_load (&tp); }
    std::atomic<int> uiSez { -1 }; std::atomic<double> uiQui { -1 };   // dove sta suonando la canzone
    juce::var prop (const juce::String& k, juce::var d = {}) const { return p.apvts.state.getProperty (k, d); }
    void put (const juce::String& k, juce::var v) { p.apvts.state.setProperty (k, v, &p.undo); }
    int sez() const { return juce::jlimit (0, kSez - 1, (int) prop ("parte", (int) SZ_RIT)); }
    void vai (int s) { put ("parte", juce::jlimit (0, kSez - 1, s)); }
    int var (int s) const { const auto t = juce::StringArray::fromTokens (prop ("parteVar").toString(), ",", ""); return s < t.size() ? t[s].getIntValue() : 0; }
    void setVar (int s, int v) { juce::StringArray t; for (int i = 0; i < kSez; ++i) t.add (juce::String (i == s ? v : var (i))); put ("parteVar", t.joinIntoString (",")); }
    bool suona() const { return (bool) prop ("canzone", false); } void setSuona (bool b) { p.apvts.state.setProperty ("canzone", b, nullptr); p.allOffReq = true; }
    Forma forma() const { auto f = leggiForma (prop ("forma").toString()); return f.empty() ? formaDi (famOf (p.vi ("genre"))) : f; }
    // l'intro: quale dei dieci, uguale in tutti e tre i plugin perche' nasce dal pezzo (o dal giro)
    std::vector<int> intri() const { const auto nm = prop ("pezzo").toString(); const auto* m = pezzoDi (nm); return introOrdine (famOf (p.vi ("genre")), (juce::uint32) (nm.isNotEmpty() ? nm : casa()).hashCode() % 997u, gRado (m), pRado (m)); }
    int intro() const { const auto o = intri(); return o[(size_t) (((var (SZ_INTRO) % (int) o.size()) + (int) o.size()) % (int) o.size())]; }
    void scegliIntro (int f) { const auto o = intri(); for (int i = 0; i < (int) o.size(); ++i) if (o[(size_t) i] == f) setVar (SZ_INTRO, i); }
    static juce::String id (const char* k, int s) { return juce::String (k) + "_" + juce::String (s); }
    // il giro e la tonalita' del rit: se cambiano, le sezioni fissate e corrette non valgono piu'
    juce::String casa() const { return juce::String (p.vi ("key")) + "|" + juce::String (p.vi ("scale")) + "|" + writeTl (giroOf (p)); }
    juce::String key (int s) const { return p.settingsKey() + "#" + juce::String (s) + ":" + juce::String (var (s)) + (p.mainEdited() ? "|" + juce::String (prop ("edit").toString().hashCode()) : juce::String()); }
    bool fissa (int s) const { const auto t = prop (id ("fix", s)).toString(); return t.isNotEmpty() && t.upToFirstOccurrenceOf ("@", false, false) == casa(); }
    bool corretta (int s) const { return prop (id ("edit", s)).toString().isNotEmpty() && prop (id ("editKey", s)).toString() == key (s); }
    void fissaOno (int s) { if (fissa (s)) put (id ("fix", s), ""); else { const auto P = sezione (s, 0); put (id ("fix", s), casa() + "@" + p.testo (P)); } }
    void azzera (bool tutto) { for (int s = 0; s < kSez; ++s) for (auto* k : { "fix", "edit", "editKey" }) if (prop (id (k, s)).toString().isNotEmpty()) put (id (k, s), ""); if (prop ("parteVar").toString().isNotEmpty()) put ("parteVar", ""); if (tutto) { if (sez() != SZ_RIT) vai (SZ_RIT); if (prop ("forma").toString().isNotEmpty()) put ("forma", ""); } }
    juce::String linkKey() const { return "|" + juce::String (sez()) + "|" + (suona() ? "1" : "0") + "|" + prop ("forma").toString() + "|" + juce::String (var (SZ_INTRO)); }
    // ------------------------------------------------------------ costruzione
    void prepara() { grezza = p.mainEdited() ? *p.mainPart() : p.sezBase ({}, 0); motivo = motivoDi (grezza); }
    Part sezione (int s, int rip)
    {
        const int v = var (s), who = p.sezWho(); const Part& main = *p.mainPart();
        if (s == SZ_RIT && v == 0 && rip == 0) { Part O = main; correggi (O, s); return O; }
        const auto giro = giroOf (p); const auto g = giroSez (s, giro, p.vi ("scale"), v); const int bars = sezBars (s, main.bars); Part base;
        const bool stesso = writeTl (g) == writeTl (giro); const int fi = intro(); if (s == SZ_RIT) base = grezza; else if (s == SZ_INTRO) base = fi == IN_CODA && grezza.bars > bars ? taglia (grezza, rip > 0 ? 0 : grezza.bars - bars, bars) : rip % 2 == 1 && grezza.bars >= bars * 2 ? taglia (grezza, bars, bars) : ripeti (grezza, bars); else if (stesso) base = ripeti (grezza, bars); else { base = p.sezBase (g, bars); if (p.sezCanto() || p.mainEdited()) base = riarmonizza (grezza, base, scaleSet (p.vi ("key"), p.vi ("scale")), who == W_BASS); }
        SzIn in; in.sez = s; in.who = who; in.key = p.vi ("key"); in.scale = p.vi ("scale"); in.seed = p.seed() + (juce::uint32) (v * 101 + rip * 1009); in.rip = rip; in.motivo = motivo; p.sezRange (in.lo, in.hi); in.fam = famOf (p.vi ("genre")); in.v = v; in.bpm = p.uiBpm.load(); { const auto S = p.settings(); in.swing = S.swing; in.dritto = S.dritto; }
        juce::String r (s == SZ_RIT ? (v > 0 ? ruoloRit (who, v) : ruoloRit (who, rip)) : s == SZ_INTRO ? introOf (fi).r[juce::jlimit (0, 2, who == W_GUITAR ? 0 : who == W_BASS ? 1 : 2)][rip > 0 ? 1 : 0] : ruolo (in.fam, s, who, v)); r = turni (r, who, in.fam, v, s); if (s == SZ_RIT && v == 0) r = juce::String ("ffffffff") + (who != W_BASS && (rip % 2 == 1) != (who == W_GUITAR) ? juce::String ("ffffffff") : r.substring (8));   // nel secondo giro cambia uno solo
        Part O = lavora (base, r.toRawUTF8(), in, [this] (Ev& e) { return p.sezPlace (e); }); p.sezFeel (O); correggi (O, s); return O;
    }
    void correggi (Part& O, int s) const { if (s != SZ_RIT && corretta (s)) p.leggi (prop (id ("edit", s)).toString(), O); else if (fissa (s)) p.leggi (prop (id ("fix", s)).toString().fromFirstOccurrenceOf ("@", false, false), O); }
    void costruisciTutta()
    {
        attiva = suona(); uiVista = sez();
        if (! suona() && ! serve) { std::atomic_store (&tp, std::shared_ptr<const Tutta>()); return; }
        auto T = std::make_shared<Tutta>(); T->part.bars = 0; int rip[kSez] {}, grp = 0; double at = 0;
        for (auto& f : forma())
            for (int left = f.second; left > 0;)
            {
                const Part S = sezione (f.first, rip[f.first]++); const int b = juce::jmin (left, S.bars); const double L = b * 4.0; const int base = (int) T->part.chords.size(); T->pz.push_back ({ at, L, S.len(), f.first });
                for (size_t i = 0; i < S.chordAt.size() && i < S.chords.size(); ++i) if (S.chordAt[i] < L - 0.01) { T->part.chordAt.push_back (at + S.chordAt[i]); T->part.chords.push_back (S.chords[i]); T->part.voic.push_back (i < S.voic.size() ? S.voic[i] : Voicing()); }
                for (auto e : S.ev) { if (e.beat >= L - 0.01) continue; e.len = juce::jmin (e.len, L - e.beat - 0.004); e.beat += at; e.slot += base; if (e.grp > 0) e.grp += grp; T->part.ev.push_back (e); }
                for (auto x : S.bend) if (x.beat < L) { x.beat += at; T->part.bend.push_back (x); } for (auto x : S.chokes) if (x.beat < L) { x.beat += at; T->part.chokes.push_back (x); }
                grp += 1000000; at += L; T->part.bars += b; left -= b;
            }
        std::stable_sort (T->part.ev.begin(), T->part.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; }); std::atomic_store (&tp, std::shared_ptr<const Tutta> (T));
    }
    // dal processBlock: in che sezione siamo, e a che punto
    void dove (const Tutta* T, double t) { if (T == nullptr) { uiSez = -1; uiQui = -1; return; } for (auto& z : T->pz) if (t >= z.da && t < z.da + z.len) { uiSez = z.sez; uiQui = std::fmod (t - z.da, juce::jmax (1.0, z.giro)); return; } uiSez = -1; uiQui = -1; }
    std::atomic<bool> attiva { false }; std::atomic<int> uiVista { SZ_RIT };
    bool serve = false;   // un attimo, per esportare
private:
    std::shared_ptr<const Tutta> tp; Part grezza; std::vector<int> motivo;
};
}
