#pragma once
// Interfaccia comune: la striscia degli accordi (durate, trascinare, strum) e il pannello ASCOLTA, uguali in Guitar, Bass e Piano.
#include "GtrDuo.h"
#include "JackpotKit.h"

namespace gtr
{
inline juce::String Uu (const char* s) { return juce::String::fromUTF8 (s); }
inline void duoChip (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, juce::Colour c, float fs, bool hov) { jlook::button (g, r, c, on, hov, t, jkit::uf (fs * 0.92f)); }

// gli accordi di una sezione, sopra il piano roll
inline void accordiSez (juce::Graphics& g, const Part& P, juce::Rectangle<float> roll)
{
    const double L = P.len(); for (int i = 0; i < (int) P.chordAt.size() && i < (int) P.chords.size(); ++i) { const double a = P.chordAt[(size_t) i], b = slotFine (P, i); const float x = roll.getX() + (float) (a / L) * roll.getWidth(), x2 = roll.getX() + (float) (b / L) * roll.getWidth(); const juce::Rectangle<float> cr (x + 1, roll.getY() - 22, juce::jmax (4.0f, x2 - x - 2), 18); const auto& ch = P.chords[(size_t) i]; g.setColour ((ch.borrowed ? jkit::C::red : jkit::C::amber).withAlpha (0.5f)); g.fillRect (cr.withTop (cr.getBottom() - 1.5f)); if (cr.getWidth() > 18) { g.setFont (jkit::uf (juce::jlimit (6.5f, 10.0f, cr.getWidth() / juce::jmax (2.0f, (float) ch.name.length() * 0.7f)))); g.setColour (ch.borrowed ? jkit::C::red : jkit::C::amber); g.drawText (ch.name, cr.reduced (3, 0), juce::Justification::centredLeft, false); } if (i > 0) { g.setColour (jkit::C::amber.withAlpha (0.2f)); g.fillRect (x, roll.getY(), 1.0f, roll.getHeight()); } }
}
// la riga delle sezioni, sopra il piano roll: quale si vede, fissarla, la forma, la canzone intera
template <class Ed> struct SezBar
{
    Ed& ed; explicit SezBar (Ed& e) : ed (e) {} juce::Rectangle<float> r, tab[kSez], fixR, formaR, songR, tuttaR; int hov = -1;
    void place (float x, float y, float w)
    {
        r = { x, y, w, 24 }; const float destra = 252, tw = (w - destra - 10) / (float) kSez; for (int i = 0; i < kSez; ++i) tab[i] = { x + (float) i * tw, y, tw, 24 };
        float q = x + w - destra; fixR = { q, y, 48, 24 }; q += 51; formaR = { q, y, 62, 24 }; q += 65; songR = { q, y, 66, 24 }; q += 69; tuttaR = { q, y, x + w - q, 24 };
    }
    int at (juce::Point<float> p) const { for (int i = 0; i < kSez; ++i) if (tab[i].contains (p)) return i; return fixR.contains (p) ? 10 : formaR.contains (p) ? 11 : songR.contains (p) ? 12 : tuttaR.contains (p) ? 13 : -1; }
    void paint (juce::Graphics& g, juce::Colour acc)
    {
        auto& cz = ed.proc.canz; const auto whole = tab[0].getUnion (tab[kSez - 1]); g.setColour (jkit::C::bg.withAlpha (0.6f)); g.fillRoundedRectangle (whole, 5); const int cur = cz.sez(), now = cz.suona() && ed.proc.uiPlaying.load() ? cz.uiSez.load() : -1;
        for (int i = 0; i < kSez; ++i)
        {
            const auto t = tab[i].reduced (1.5f); const bool on = i == cur; if (on) { g.setColour (acc); g.fillRoundedRectangle (t, 4); } else if (hov == i) { g.setColour (acc.withAlpha (0.16f)); g.fillRoundedRectangle (t, 4); }
            g.setColour (on ? jkit::C::bg : now == i ? acc : jkit::C::text.withAlpha (0.8f)); g.setFont (jkit::uf (9.5f)); g.drawText (i == SZ_INTRO && on ? Uu ("INTRO \xe2\x96\xbe") : juce::String (sezName (i)), t, juce::Justification::centred, false);
            if (cz.fissa (i)) { g.setColour (on ? jkit::C::bg : jkit::C::green); g.fillRoundedRectangle (t.getX() + 4, t.getY() + 5, 3, t.getHeight() - 10, 1.5f); }   // fissata
            else if (i != SZ_RIT ? cz.corretta (i) : ed.proc.mainEdited()) { g.setColour (on ? jkit::C::bg : jkit::C::amber); g.fillRect (t.getX() + 5, t.getCentreY() - 1, 5.0f, 2.0f); }   // corretta a mano
            if (now == i) { const auto T = cz.tutta(); double L = 32; if (T != nullptr) for (auto& z : T->pz) if (z.sez == i) L = z.giro; const float x = (float) juce::jlimit (0.0, 1.0, cz.uiQui.load() / juce::jmax (1.0, L)); g.setColour (on ? jkit::C::bg : acc); g.fillRect (t.getX() + 4, t.getBottom() - 3, (t.getWidth() - 8) * x, 2.0f); }
        }
        duoChip (g, fixR, "FISSA", cz.fissa (cur), jkit::C::green, 8.5f, hov == 10); duoChip (g, formaR, Uu ("FORMA \xe2\x96\xbe"), false, jkit::C::amber, 8.5f, hov == 11); duoChip (g, songR, "CANZONE", cz.suona(), jkit::C::red, 8.5f, hov == 12); duoChip (g, tuttaR, Uu ("\xe2\x87\xa2 TUTTA"), ed.dragging && hov == 13, jkit::C::violet, 8.5f, hov == 13);
    }
    void vuota (juce::Graphics& g, juce::Rectangle<float> roll, const Part& P, const char* chi)
    { if (ed.proc.canz.sez() == SZ_RIT || ! P.ev.empty()) return; g.setFont (jkit::uf (12.0f)); g.setColour (jkit::C::dim); g.drawText (Uu ("Qui ") + Uu (chi) + Uu (" tace, per lasciare spazio agli altri. VARIA per farlo entrare."), roll, juce::Justification::centred, false); }
    bool down (juce::Point<float> p)
    {
        auto& cz = ed.proc.canz; const int k = at (p); if (k < 0) return false; if (k < kSez) { if (k != cz.sez()) { ed.sel.clear(); ed.selSig.clear(); ed.gridEdit = false; cz.vai (k); } else if (k == SZ_INTRO) introMenu(); }
        else if (k == 10) { if (cz.sez() != SZ_RIT || cz.fissa (SZ_RIT)) { ed.proc.undo.beginNewTransaction(); cz.fissaOno (cz.sez()); } else { ed.info = Uu ("Il RIT e' il preset: per tenerlo salvalo con il browser. FISSA serve alle altre sezioni."); } } else if (k == 11) menu(); else if (k == 12) cz.setSuona (! cz.suona()); ed.repaint(); return true;
    }
    void introMenu()
    {
        juce::PopupMenu m; m.addSectionHeader (Uu ("Come comincia")); const int cur = ed.proc.canz.intro(); for (int f : ed.proc.canz.intri()) m.addItem (f + 1, Uu (introOf (f).name) + ":  " + Uu (introOf (f).tip), true, f == cur);
        juce::Component::SafePointer<Ed> sp (&ed); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&ed).withTargetScreenArea (ed.localAreaToGlobal ((tab[0] * ed.scaler.s).toNearestInt())), [sp] (int r) { if (sp != nullptr && r > 0) { sp->proc.undo.beginNewTransaction(); sp->proc.canz.scegliIntro (r - 1); sp->repaint(); } });
    }
    bool isDrag (juce::Point<float> d0) const { return tuttaR.contains (d0); }
    void menu()
    {
        const auto f = ed.proc.canz.forma(); juce::PopupMenu m; int tot = 0; for (auto& x : f) tot += x.second; m.addSectionHeader (Uu ("La canzone: ") + juce::String (tot) + " battute"); auto parti = [] (juce::PopupMenu& q, int base) { for (int s = 0; s < kSez; ++s) q.addItem (base + s, sezName (s)); };
        for (int i = 0; i < (int) f.size(); ++i) { juce::PopupMenu q; int k = 0; for (int b : { 2, 4, 8, 12, 16, 24 }) q.addItem (1000 + i * 40 + k++, juce::String (b) + " battute", true, f[(size_t) i].second == b); q.addSeparator(); juce::PopupMenu c, d; parti (c, 1000 + i * 40 + 10); parti (d, 1000 + i * 40 + 20); q.addSubMenu ("Cambia in", c); q.addSubMenu ("Aggiungi dopo", d); q.addItem (1000 + i * 40 + 30, "Togli", f.size() > 1); m.addSubMenu (juce::String (i + 1) + ".  " + sezName (f[(size_t) i].first) + "  " + juce::String (f[(size_t) i].second), q); }
        m.addSeparator(); m.addItem (900, "Torna alla forma del genere");
        juce::Component::SafePointer<Ed> sp (&ed); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&ed).withTargetScreenArea (ed.localAreaToGlobal ((formaR * ed.scaler.s).toNearestInt())), [this, sp, f] (int r) { if (sp != nullptr && r > 0) scegli (f, r); });
    }
    void scegli (Forma f, int r)
    {
        if (r == 900) ed.proc.canz.put ("forma", ""); else { const int i = (r - 1000) / 40, k = (r - 1000) % 40; if (i < 0 || i >= (int) f.size()) return; static const int bt[6] = { 2, 4, 8, 12, 16, 24 }; if (k < 6) f[(size_t) i].second = bt[k]; else if (k >= 10 && k < 10 + kSez) f[(size_t) i].first = k - 10; else if (k >= 20 && k < 20 + kSez) f.insert (f.begin() + i + 1, { k - 20, sezBars (k - 20, 8) }); else if (k == 30 && f.size() > 1) f.erase (f.begin() + i); ed.proc.canz.put ("forma", scriviForma (f)); } ed.repaint();
    }
    juce::String move (juce::Point<float> p)
    {
        const int h = at (p); if (h != hov) { hov = h; ed.repaint(); } if (h < 0) return {}; static const char* t[kSez] = { "INTRO: dieci modi di cominciare con le note del rit.", "STROFA: il giro del rit con meno note, e risposte brevi nei buchi. Lascia posto alla voce.", "PRE: il motivo si stringe e sale, poi si ferma prima del rit.", "RIT: la parte del preset. Tutte le altre sezioni nascono da queste note, anche se le correggi a mano.", "BRIDGE: gli stessi accordi in un altro ordine, il motivo girato al contrario.", "OUTRO: torna a casa e si spegne." };
        if (h == SZ_INTRO) { const auto& f = introOf (ed.proc.canz.intro()); return Uu ("INTRO, ") + Uu (f.name) + ": " + Uu (f.tip) + (h == ed.proc.canz.sez() ? Uu (".  Clic: scegline un'altra. VARIA passa alla prossima.") : juce::String (".")); }
        if (h < kSez) return Uu (t[h]) + (h == ed.proc.canz.sez() && h != SZ_RIT ? Uu ("  VARIA ne scrive un'altra.") : juce::String());
        return h == 10 ? Uu ("Tiene questa sezione com'e', anche se poi vari il rit o cambi suonata. Vale finche' il giro e la tonalita' restano gli stessi.") : h == 11 ? Uu ("In che ordine vanno le sezioni e quante battute durano. Il genere ne propone una.") : h == 12 ? Uu ("Accesa: con il play della DAW si sente la canzone intera, dalla battuta 1. Spenta: gira solo la sezione scelta.") : Uu ("Trascina nella traccia la canzone intera, tutte le sezioni in fila.");
    }
};
template <class Ed> struct ChordBar
{
    Ed& ed; bool strums; const char* const* sn; bool showNumerals = true;
    juce::Rectangle<float> stripR, durR[6], splitR, mergeR, delR, strumR; std::vector<std::pair<juce::Rectangle<float>, int>> labels;
    int sel = 0, hover = -1, hid = -1; struct Drag { int kind = 0, cell = 0; bool moved = false; float ppb = 1, x0 = 0; double d = 0; Cells orig, prev; juce::Rectangle<float> at; } cd;
    ChordBar (Ed& e, bool st, const char* const* names) : ed (e), strums (st), sn (names) {}
    void place (float x, float y, float w)
    {
        stripR = { x, y, w, 44 }; for (int i = 0; i < 6; ++i) durR[i] = { x + i * 33, y + 49, 31, 18 };
        splitR = { x + 204, y + 49, 54, 18 }; mergeR = { x + 261, y + 49, 54, 18 }; delR = { x + 318, y + 49, 46, 18 }; strumR = { x + 370, y + 49, w - 370, 18 };
    }
    Cells cells() const { return cd.moved ? cd.prev : giroOf (ed.proc); }
    juce::Rectangle<float> cellRect (const Cells& c, int k) const { const double L = juce::jmax (0.25, cellsLen (c)); return { stripR.getX() + (float) (cellStart (c, k) / L) * stripR.getWidth(), stripR.getY(), (float) (c[(size_t) k].beats / L) * stripR.getWidth(), stripR.getHeight() }; }
    int cellAt (juce::Point<float> p) const { if (! stripR.contains (p)) return -1; const auto c = giroOf (ed.proc); for (int k = 0; k < (int) c.size(); ++k) if (cellRect (c, k).contains (p)) return k; return -1; }
    static float edgeW (float w) { return juce::jlimit (3.0f, 8.0f, w * 0.25f); }
    Settings gs() const { Settings s; s.key = ed.proc.vi ("key"); s.scale = ed.proc.vi ("scale"); s.genre = ed.proc.vi ("genre"); s.color = (float) (ed.proc.vi ("color") - 1); return s; }
    static void icon (juce::Graphics& g, juce::Rectangle<float> r, int st, juce::Colour c)
    { g.setColour (c); const bool dn = st == ST_GIU || st == ST_GIU_LENTO, flat = st == ST_INSIEME; const float sp = st == ST_SU || st == ST_GIU ? 0.6f : 1.0f; for (int k = 0; k < 4; ++k) g.fillRect (flat ? r.getCentreX() - 1 : r.getX() + (float) k * r.getWidth() * 0.27f * sp, dn ? r.getY() + (float) k * r.getHeight() * 0.27f : r.getBottom() - 2 - (float) k * r.getHeight() * 0.27f, 3.0f, 2.0f); }
    void paint (juce::Graphics& g)
    {
        const auto c = cells(); const int n = (int) c.size(); if (n == 0) return; sel = juce::jlimit (0, n - 1, sel); const auto S = gs();
        g.setColour (jkit::C::bg.withAlpha (0.6f)); g.fillRoundedRectangle (stripR.expanded (3), 6);
        const double L = cellsLen (c); for (double b = 0; b <= L + 1e-6; b += 1.0) { const bool bar = std::fmod (b, 4.0) < 0.01; g.setColour (jkit::C::dim.withAlpha (bar ? 0.8f : 0.3f)); g.fillRect (stripR.getX() + (float) (b / L) * stripR.getWidth() - 0.5f, stripR.getBottom() - (bar ? 1.0f : 0.0f), 1.0f, bar ? 5.0f : 3.0f); }
        for (int i = 0; i < n; ++i)
        {
            const auto r = cellRect (c, i).reduced (1.0f, 0); const auto& ce = c[(size_t) i]; const auto ch = slotChord (S, ce.code); const bool here = ed.proc.uiPlaying.load() && ed.proc.uiSlot.load() >= 0 && ed.proc.uiSlot.load() % n == i, on = here || sel == i; const auto col = ch.borrowed ? jkit::C::red : jkit::C::amber; const float w = r.getWidth();
            g.setColour (col.withAlpha (here ? 0.5f : on ? 0.32f : hover == i ? 0.24f : 0.13f)); g.fillRoundedRectangle (r, 5); g.setColour (col.withAlpha (on ? 1.0f : 0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 5, on ? 1.5f : 1.0f); g.setColour (col.withAlpha (0.8f)); g.fillRoundedRectangle (r.getRight() - 4.0f, r.getY() + 14, 2.0f, 16.0f, 1.0f);
            if (w >= 20)
            {
                g.setFont (jkit::uf (juce::jlimit (7.0f, 13.0f, w / juce::jmax (2.2f, (float) ch.name.length() * 0.68f)))); g.setColour (on ? jkit::C::text : col); g.drawText (ch.name, r.withTrimmedTop (12).withTrimmedBottom (12).withTrimmedRight (4), juce::Justification::centred, false);
                g.setFont (jkit::uf (8.0f)); g.setColour (jkit::C::dim); g.drawText (degreeRoman (ce.code, S.scale, S.key), r.withHeight (13).translated (0, 1), juce::Justification::centred, false); g.setFont (jkit::mf (8.0f)); g.drawText (durName (ce.beats), r.withTrimmedTop (r.getHeight() - 12).reduced (4, 0), juce::Justification::centredLeft, false);
            }
            if (strums && ce.strum != ST_AUTO && w >= 34) icon (g, { r.getRight() - 18, r.getBottom() - 12, 12, 9 }, ce.strum, jkit::C::green);
        }
        static const char* dn[6] = { "1/8", "1/4", "1/2", "3/4", "1", "2" }; const auto& ce = c[(size_t) sel];
        for (int i = 0; i < 6; ++i) duoChip (g, durR[i], dn[i], std::abs (ce.beats - dv (i)) < 0.01, jkit::C::amber, 9.0f, hid == i);
        duoChip (g, splitR, "DIVIDI", false, jkit::C::amber, 8.5f, hid == 6); duoChip (g, mergeR, "UNISCI", false, sel + 1 < n ? jkit::C::amber : jkit::C::dim, 8.5f, hid == 7); duoChip (g, delR, "TOGLI", false, n > 1 ? jkit::C::red : jkit::C::dim, 8.5f, hid == 8);
        if (strums) duoChip (g, strumR, juce::String ("STRUM: ") + sn[ce.strum] + Uu (" \xe2\x96\xbe"), ce.strum != ST_AUTO, jkit::C::green, 8.0f, hid == 9);
    }
    static double dv (int i) { static const double d[6] = { 0.5, 1, 2, 3, 4, 8 }; return d[i]; }
    // sopra il piano roll
    void paintRoll (juce::Graphics& g, const Part& P, juce::Rectangle<float> roll, juce::Point<float> mouse)
    {
        if (ed.proc.canz.sez() != SZ_RIT)
        {   // in una sezione gli accordi si leggono soltanto: nascono dal giro del rit
            labels.clear(); accordiSez (g, P, roll);
            return;
        }
        labels.clear(); const auto c = cells(); const int n = (int) c.size(); if (n == 0) return; const auto S = gs(); const double L = P.len(); double t = 0; auto bx = [&] (double b) { return roll.getX() + (float) (b / L) * roll.getWidth(); };
        for (int i = 0; t < L - 0.05 && i < 512; ++i)
        {
            const int k = i % n; const auto& ce = c[(size_t) k]; const double t2 = juce::jmin (L, t + ce.beats); const auto ch = ! cd.moved && i < (int) P.chords.size() ? P.chords[(size_t) i] : slotChord (S, ce.code);
            const float x = bx (t); const juce::Rectangle<float> cr (x + 1, roll.getY() - 22, juce::jmax (4.0f, bx (t2) - x - 2), 18); const bool hov = cr.contains (mouse) || (cd.kind > 0 && cd.cell == k); const auto col = ch.borrowed ? jkit::C::red : jkit::C::amber;
            g.setColour (col.withAlpha (hov ? 0.35f : sel == k ? 0.24f : 0.12f)); g.fillRoundedRectangle (cr, 4); g.setColour (col.withAlpha (0.7f)); g.fillRect (cr.getRight() - 2.5f, cr.getY() + 5, 1.5f, 8.0f);
            if (cr.getWidth() > 18) { g.setFont (jkit::uf (juce::jlimit (6.5f, 9.5f, cr.getWidth() / juce::jmax (2.0f, (float) ch.name.length() * 0.7f)))); g.setColour (col); g.drawText (ch.name, cr.reduced (4, 0), juce::Justification::centredLeft, false); }
            if (strums && ce.strum != ST_AUTO && cr.getWidth() > 60) icon (g, { cr.getRight() - 18, cr.getY() + 4, 12, 10 }, ce.strum, jkit::C::green);
            if (std::fmod (t, 4.0) > 0.01) { g.setColour (col.withAlpha (0.35f)); g.fillRect (x, roll.getY(), 1.0f, roll.getHeight()); }
            labels.push_back ({ cr, k }); t = t2;
        }
    }
    void commit (const Cells& c) { writeGiro (ed.proc, c); ed.proc.curPreset = -1; ed.repaint(); }
    void start (juce::Point<float> p, int cell, juce::Rectangle<float> r, float ppb) { cd = {}; cd.orig = cd.prev = giroOf (ed.proc); cd.cell = sel = cell; cd.ppb = ppb; cd.x0 = p.x; cd.at = r; cd.kind = p.x > r.getRight() - edgeW (r.getWidth()) ? 2 : 1; }
    bool down (juce::Point<float> p, bool rollLabels, juce::Rectangle<float> roll)
    {
        const auto c = giroOf (ed.proc); if (const int k = cellAt (p); k >= 0) { start (p, k, cellRect (c, k), stripR.getWidth() / (float) cellsLen (c)); return true; }
        for (int i = 0; i < 6; ++i) if (durR[i].contains (p)) { commit (setDuration (c, sel, dv (i), ed.proc.clipLen())); return true; }
        if (splitR.contains (p)) { commit (splitCell (c, sel)); return true; } if (mergeR.contains (p)) { commit (mergeCell (c, sel)); return true; } if (delR.contains (p)) { commit (removeCell (c, sel)); return true; }
        if (strums && strumR.contains (p)) { strumMenu(); return true; }
        if (rollLabels) for (auto& l : labels) if (l.first.contains (p)) { start (p, l.second, l.first, roll.getWidth() / (float) ed.proc.clipLen()); return true; }
        return false;
    }
    bool drag (juce::Point<float> p, bool fine, juce::String& info)
    {
        if (cd.kind == 0) return false; if (! cd.moved && std::abs (p.x - cd.x0) < 3.0f) return true;
        const double q = fine ? 0.125 : 0.25; cd.d = std::round ((p.x - cd.x0) / cd.ppb / q) * q; cd.moved = true; const int n = (int) cd.orig.size();
        cd.prev = cd.kind == 2 && cd.cell == n - 1 && cd.d > 0 ? setDuration (cd.orig, cd.cell, cd.orig.back().beats + std::floor (cd.d / 4.0 + 0.5) * 4.0, ed.proc.clipLen()) : moveStart (cd.orig, cd.kind == 2 ? cd.cell + 1 : cd.cell, cd.d);
        info = cd.kind == 1 && cd.cell == 0 && cd.d > 0 ? Uu ("Il primo accordo parte dall'inizio: trascinalo a sinistra per farlo arrivare prima alla ripetizione.") : cd.kind == 1 ? (cd.d == 0 ? juce::String ("Al suo posto") : juce::String (cd.d < 0 ? "Arriva prima di " : "Arriva dopo di ") + durName (std::abs (cd.d))) : "Durata: " + durName (cd.prev[(size_t) juce::jmin (cd.cell, (int) cd.prev.size() - 1)].beats);
        ed.repaint(); return true;
    }
    bool up() { if (cd.kind == 0) return false; const auto c = cd; cd = {}; if (! c.moved) menu (c.cell, c.at); else if (std::abs (c.d) > 1e-9) commit (c.prev); ed.repaint(); return true; }
    // ritorna il suggerimento; edge = cursore di ridimensionamento
    juce::String move (juce::Point<float> p, bool& edge, bool& changed)
    {
        const int h = cellAt (p); int id = -1; for (int i = 0; i < 6; ++i) if (durR[i].contains (p)) id = i; if (splitR.contains (p)) id = 6; if (mergeR.contains (p)) id = 7; if (delR.contains (p)) id = 8; if (strums && strumR.contains (p)) id = 9; changed = h != hover || id != hid; hover = h; hid = id; edge = false;
        if (h >= 0) { const auto r = cellRect (giroOf (ed.proc), h); edge = p.x > r.getRight() - edgeW (r.getWidth()); return Uu (strums ? "Clic: accordo, colore, durata, strum. Trascina: arriva prima o dopo (Alt = 1/32). Bordo destro: durata." : "Clic: accordo, colore, durata. Trascina: arriva prima o dopo (Alt = 1/32). Bordo destro: durata."); }
        for (auto& l : labels) if (l.first.contains (p)) { edge = p.x > l.first.getRight() - edgeW (l.first.getWidth()); return Uu ("Clic: cambia l'accordo. Trascina: anticipa o ritarda. Bordo destro: durata. Vale per ogni ripetizione del giro (nel menu puoi renderle indipendenti)."); }
        static const char* t[4] = { "Divide l'accordo scelto in due: poi cambi il secondo.", "Unisce l'accordo scelto a quello dopo.", "Toglie l'accordo scelto: quello prima prende il suo tempo.", "STRUM: come si apre l'accordo scelto." };
        return id < 0 ? juce::String() : id < 6 ? Uu ("Durata dell'accordo scelto: se si accorcia, quello dopo arriva prima; se si allunga, copre quelli dopo.") : Uu (t[id - 6]);
    }
    void show (juce::PopupMenu& m, juce::Rectangle<float> r, std::function<void (int)> f) { juce::Component::SafePointer<Ed> sp (&ed); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&ed).withTargetScreenArea (ed.localAreaToGlobal (ed.scaler.map (r.toNearestInt()))), [sp, f] (int x) { if (sp != nullptr && x > 0) f (x); }); }
    void strumMenu()
    {
        const auto c = giroOf (ed.proc); if (sel >= (int) c.size()) return; juce::PopupMenu m; m.addSectionHeader (Uu ("COME SI SUONA QUESTO ACCORDO QUANDO ARRIVA")); for (int i = 0; i < kStrums; ++i) m.addItem (1 + i, sn[i], true, c[(size_t) sel].strum == i); m.addSeparator(); m.addItem (50, Uu ("METTI QUESTO STRUM SU TUTTO IL GIRO")); const int k = sel;
        show (m, strumR, [this, k] (int r) { auto c2 = giroOf (ed.proc); if (k >= (int) c2.size()) return; ed.proc.undo.beginNewTransaction(); if (r == 50) { const int st = c2[(size_t) k].strum; for (auto& x : c2) x.strum = st; } else c2[(size_t) k].strum = r - 1; commit (c2); });
    }
    void menu (int i, juce::Rectangle<float> at)
    {
        const auto ce = giroOf (ed.proc); if (i < 0 || i >= (int) ce.size()) return; const auto S = gs(); const int cur = ce[(size_t) i].code, cd0 = codeDeg (cur), cc = codeCol (cur);
        juce::PopupMenu m; m.addSectionHeader (Uu ("ACCORDI DELLA SCALA")); for (int d = 0; d < 7; ++d) m.addItem (1 + d, degreeRoman (d, S.scale, S.key) + "   " + slotChord (S, withCol (d, cc)).name, true, cd0 == d);
        bool any = false; for (int d = 0; d < 7; ++d) any |= canBorrow (S.scale, d);
        if (any) { m.addSectionHeader (Uu ("PRESI IN PRESTITO (CON CAUTELA)")); for (int d = 0; d < 7; ++d) if (canBorrow (S.scale, d)) m.addItem (11 + d, degreeRoman (10 + d, S.scale, S.key) + "   " + slotChord (S, withCol (10 + d, cc)).name, true, cd0 == 10 + d); }
        m.addSectionHeader (Uu ("COLORE DI QUESTO ACCORDO")); m.addItem (99, juce::String ("AUTO (colore base)"), true, cc < 0); for (int c = 0; c < kColors; ++c) if (c != 3) m.addItem (100 + c, juce::String (colorName (c)) + "   " + slotChord (S, withCol (cd0, c)).name, true, cc == c);
        static const double du[11] = { 0.25, 0.5, 0.75, 1, 1.5, 2, 3, 3.5, 4, 6, 8 }; m.addSectionHeader (Uu (strums ? "DURATA E MODO" : "DURATA"));
        juce::PopupMenu md; for (int k = 0; k < 11; ++k) md.addItem (200 + k, durName (du[k]) + (du[k] >= 4 ? " battuta/e" : ""), true, std::abs (du[k] - ce[(size_t) i].beats) < 0.01); m.addSubMenu ("Durata: " + durName (ce[(size_t) i].beats), md);
        if (strums) { juce::PopupMenu ms; for (int k = 0; k < kStrums; ++k) ms.addItem (220 + k, sn[k], true, ce[(size_t) i].strum == k); m.addSubMenu (juce::String ("Strum: ") + sn[ce[(size_t) i].strum], ms); }
        m.addItem (240, Uu ("Dividi in due")); m.addItem (241, Uu ("Unisci al prossimo"), i + 1 < (int) ce.size()); m.addItem (242, Uu ("Togli"), ce.size() > 1); if (cellsLen (ce) < ed.proc.clipLen() - 0.1) m.addItem (243, Uu ("Rendi indipendenti le ripetizioni del giro"));
        show (m, at, [this, i] (int r)
        {
            auto c = giroOf (ed.proc); if (i >= (int) c.size()) return; ed.proc.undo.beginNewTransaction(); auto& x = c[(size_t) i];
            if (r == 240) c = splitCell (c, i); else if (r == 241) c = mergeCell (c, i); else if (r == 242) c = removeCell (c, i); else if (r == 243) c = expandCells (c, ed.proc.clipLen());
            else if (r >= 220) x.strum = r - 220; else if (r >= 200) c = setDuration (c, i, du[r - 200], ed.proc.clipLen()); else if (r >= 99) x.code = withCol (x.code, r == 99 ? -1 : r - 100); else x.code = withCol (r <= 7 ? r - 1 : 10 + (r - 11), codeCol (x.code));
            sel = i; commit (c);
        });
    }
    void addRemove (bool add) { auto c = giroOf (ed.proc); if (add && c.size() < 32) { c.push_back ({ c.size() % 2 == 0 ? 0 : c.back().code, unitOf (ed.proc.vi ("perBar")), ST_AUTO }); sel = (int) c.size() - 1; } else if (! add && c.size() > 1) c.pop_back(); commit (c); }
    void uniform (int perBarIdx) { std::vector<int> pr; for (auto& c : giroOf (ed.proc)) if (pr.size() < 8) pr.push_back (c.code); ed.proc.setV ("perBar", (float) perBarIdx); Cells c; for (int x : pr) c.push_back ({ x, unitOf (perBarIdx), ST_AUTO }); commit (c); }
};

// pannello ASCOLTA: chi ascolto, come rispondo, collegamento
template <class Ed> struct EarBar
{
    Ed& ed; juce::Rectangle<float> earR, relR, linkR; int hid = -1; bool over = false; std::unique_ptr<juce::FileChooser> fc;
    explicit EarBar (Ed& e) : ed (e) {}
    static bool isMidi (const juce::StringArray& f) { for (auto& x : f) if (x.endsWithIgnoreCase (".mid") || x.endsWithIgnoreCase (".midi")) return true; return false; }
    void paint (juce::Graphics& g)
    {
        auto& d = ed.proc.duo; const bool on = d.active(); const auto gr = jkit::C::green;
        duoChip (g, earR, on ? Uu ("\xe2\x86\xb3 ") + d.ref->name.toUpperCase().substring (0, earR.getWidth() > 180 ? 34 : 20) : Uu ("ASCOLTA UN MIDI \xe2\x96\xbe"), on, gr, on ? 8.0f : 9.0f, hid == 0);
        if (on) { RelIn ri; ri.rel = ed.proc.vi ("rel"); ri.who = ed.who(); const juce::String rn = ed.proc.vi ("rel") == 0 ? juce::String ("AUTO: ") + relName (relAuto (*d.ref, ri)) : juce::String (relName (ed.proc.vi ("rel"))); duoChip (g, relR, rn + " " + juce::String (juce::roundToInt (ed.proc.v ("relAmt") * 100)) + "%" + Uu (" \xe2\x96\xbe"), true, jkit::C::yellow, 8.2f, hid == 1); }
        if (on && d.prop ("refId").isNotEmpty()) duoChip (g, linkR, d.mutual() ? Uu ("\xe2\x87\x84 VI SEGUITE") : d.linked() ? Uu ("\xe2\x86\x90 COLLEGATO") : Uu ("SCOLLEGATO"), d.linked(), gr, 8.2f, hid == 2);
        else if (! on && d.waitingId.isNotEmpty()) duoChip (g, linkR.getUnion (relR), d.waitingName + " TI ASCOLTA: SEGUILO ANCHE TU", true, jkit::C::yellow, 8.2f, hid == 2);
    }
    void paintOver (juce::Graphics& g, float W, float H)
    {
        if (! over) return; g.setColour (jkit::C::bg.withAlpha (0.82f)); g.fillRect (0.0f, 0.0f, W, H); const juce::Rectangle<float> r (W * 0.5f - 300, H * 0.5f - 80, 600, 160);
        g.setColour (jkit::C::green.withAlpha (0.12f)); g.fillRoundedRectangle (r, 16); g.setColour (jkit::C::green); g.drawRoundedRectangle (r, 16, 2.0f); g.setFont (jkit::uf (22)); g.drawText ("LASCIA QUI IL MIDI", r.withHeight (90), juce::Justification::centred); g.setFont (jkit::mf (11)); g.setColour (jkit::C::text);
        g.drawText (Uu ("prendo tonalita', accordi e durate, e scrivo una parte che risponde"), r.withTrimmedTop (76).withHeight (40), juce::Justification::centred);
    }
    // le note dell'altro dietro alle mie, e i suoi attacchi in basso
    void paintRef (juce::Graphics& g, juce::Rectangle<float> r, int lo, int hi, double L)
    {
        auto& d = ed.proc.duo; if (! d.active()) return; const auto& R = *d.ref; const float nh = r.getHeight() / (float) (hi - lo + 1); juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.toNearestInt());
        for (double base = 0; base < L - 0.01; base += R.len) for (auto& e : R.n)
        {
            const double t = base + e.beat; if (t >= L) continue; const float x = r.getX() + (float) (t / L) * r.getWidth(), w = juce::jmax (2.0f, (float) (e.len / L) * r.getWidth()); g.setColour (jkit::C::green.withAlpha (0.55f * e.vel)); g.fillRect (x, r.getBottom() - 5.0f, 1.5f, 5.0f);
            if (R.kind == EK_BATTERIA || e.note < lo || e.note > hi) continue; const juce::Rectangle<float> nr (x, r.getBottom() - (float) (e.note - lo + 1) * nh, w, juce::jmax (1.5f, nh - 0.5f)); g.setColour (jkit::C::green.withAlpha (0.10f)); g.fillRect (nr); g.setColour (jkit::C::green.withAlpha (0.35f)); g.drawRect (nr, 0.8f);
        }
    }
    bool down (juce::Point<float> p)
    {
        auto& d = ed.proc.duo;
        if (! d.active() && d.waitingId.isNotEmpty() && linkR.getUnion (relR).contains (p)) { d.hearLive (readPart (partFile (d.waitingId))); d.waitingId = {}; ed.repaint(); return true; }
        if (earR.contains (p)) { earMenu(); return true; } if (d.active() && relR.contains (p)) { relMenu(); return true; } if (d.active() && d.prop ("refId").isNotEmpty() && linkR.contains (p)) { d.setLive (! d.linked()); ed.repaint(); return true; } return false;
    }
    juce::String move (juce::Point<float> p, bool& changed)
    {
        const int h = earR.contains (p) ? 0 : relR.contains (p) ? 1 : linkR.contains (p) ? 2 : -1; changed = h != hid; hid = h; auto& d = ed.proc.duo;
        if (h == 0) return Uu ("Trascina qui un MIDI (da un altro Jackpot, dal Finder o dal browser di Live), oppure clic per scegliere fra i Jackpot aperti: la parte si scrive in risposta a quella.");
        if (h == 1 && d.active()) return Uu ("Come rispondo. INCASTRO: stessi accenti. RISPONDE: mi dirado dove suona e nei vuoti riprendo il suo motivo. SOSTIENE: solo i cambi d'accordo.");
        if (h == 2 && d.active()) return Uu ("COLLEGATO: quando l'altro cambia, mi adatto da solo. Se anche lui ascolta te vi seguite a vicenda: chi tocchi resta com'e', l'altro risponde."); return {};
    }
    void show (juce::PopupMenu& m, juce::Rectangle<float> r, std::function<void (int)> f) { juce::Component::SafePointer<Ed> sp (&ed); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&ed).withTargetScreenArea (ed.localAreaToGlobal (ed.scaler.map (r.toNearestInt()))), [sp, f] (int x) { if (sp != nullptr && x > 0) f (x); }); }
    void earMenu()
    {
        auto& d = ed.proc.duo; auto L = std::make_shared<std::vector<LivePart>> (std::remove_reference_t<decltype (d)>::others (d.myId())); juce::PopupMenu m; m.addSectionHeader (Uu ("JACKPOT APERTI (SI RESTA COLLEGATI)"));
        if (L->empty()) m.addItem (-1, Uu ("Nessuno: apri la finestra di Guitar, Bass o Piano"), false); for (int i = 0; i < (int) L->size(); ++i) m.addItem (1 + i, (*L)[(size_t) i].ref.name + "     " + (*L)[(size_t) i].giro.chords.substring (0, 40), true, d.active() && d.prop ("refId") == (*L)[(size_t) i].id);
        m.addSeparator(); m.addItem (100, Uu ("Scegli un file MIDI..."));
        if (d.active()) { juce::PopupMenu k; for (int i = 0; i < kEarKinds; ++i) k.addItem (120 + i, earKindName (i), true, d.ref->kind == i); m.addSubMenu (Uu ("E' una parte di: ") + earKindName (d.ref->kind), k); m.addSeparator(); m.addItem (101, Uu ("SMETTI DI ASCOLTARE")); }
        show (m, earR, [this, L] (int r)
        {
            auto& q = ed.proc.duo;
            if (r == 101) q.drop(); else if (r >= 120) { ed.proc.undo.beginNewTransaction(); ed.proc.apvts.state.setProperty ("refKind", r - 120, &ed.proc.undo); q.sync(); }
            else if (r == 100) { fc = std::make_unique<juce::FileChooser> ("MIDI da ascoltare", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot"), "*.mid;*.midi"); juce::Component::SafePointer<Ed> sp (&ed); fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& c) { if (sp != nullptr && c.getResult().existsAsFile()) { sp->proc.duo.hearFile (c.getResult()); sp->repaint(); } }); }
            else if (r <= (int) L->size()) q.hearLive (readPart (partFile ((*L)[(size_t) r - 1].id)));
            ed.repaint();
        });
    }
    void relMenu()
    {
        juce::PopupMenu m; m.addSectionHeader (Uu ("COME RISPONDO")); static const char* dsc[kRels] = { "scelgo io in base a cosa ascolto", "suono sui suoi accenti (basso con cassa, accordi con basso)", "mi dirado dove suona, nei vuoti riprendo il suo motivo", "tappeto: solo i cambi d'accordo, note lunghe" };
        for (int i = 0; i < kRels; ++i) m.addItem (1 + i, juce::String (relName (i)) + "   (" + Uu (dsc[i]) + ")", true, ed.proc.vi ("rel") == i);
        m.addSectionHeader (Uu ("QUANTO")); static const int q[5] = { 25, 50, 70, 85, 100 }; for (int x : q) m.addItem (100 + x, juce::String (x) + "%", true, std::abs (ed.proc.v ("relAmt") * 100 - (float) x) < 1);
        show (m, relR, [this] (int r) { ed.proc.undo.beginNewTransaction(); if (r > 100) ed.proc.setV ("relAmt", (float) (r - 100) / 100.0f); else ed.proc.setV ("rel", (float) (r - 1)); ed.repaint(); });
    }
};
}
