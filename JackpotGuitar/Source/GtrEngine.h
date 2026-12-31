#pragma once
// JACKPOT GUITAR: generatore di parti di chitarra suonabili davvero.
// Tutto passa dalla tastiera: ogni accordo e' un voicing cercato sulle 6 corde (una nota per corda, al massimo 4 dita,
// barre' riconosciuto, corde a vuoto), ogni nota del lead ha la sua corda e il suo tasto. Da li' nascono quattro modi:
//   ACCORDI  accordi tenuti o colpi (con abbellimenti neo soul: hammer-on e scivolate verso la nota alta)
//   RITMICA  pennate su/giu' sfalsate corda per corda, stoppate, palm mute, anticipi
//   ARPEGGIO fingerpicking (PIMA, Travis, arpeggi trap/emo, 6/8): le corde suonano finche' non vengono ripizzicate
//   LEAD     frasi con motivo e risposta, note dell'accordo sui tempi forti, bend, scivolate, legati, vibrato
// La scala dichiarata si rispetta sempre; gli accordi presi in prestito entrano solo con INTERSCAMBIO alzato.
#include "GiroCell.h"
#include "Idioms.h"
#include <juce_core/juce_core.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <functional>
#include <map>

namespace gtr
{
// ------------------------------------------------------------------------------------------------ teoria
inline const char* noteName (int pc) { static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return n[((pc % 12) + 12) % 12]; }
enum Scale { MINORE, ARMONICA, DORICA, FRIGIA, MAGGIORE, MISOLIDIA, kScales };
inline const char* scaleName (int s) { static const char* n[kScales] = { "MINORE", "ARMONICA", "DORICA", "FRIGIA", "MAGGIORE", "MISOLIDIA" }; return n[juce::jlimit (0, kScales - 1, s)]; }
inline const int* scaleSteps (int s)
{
    static const int st[kScales][7] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 } };
    return st[juce::jlimit (0, kScales - 1, s)];
}
inline bool isMinorScale (int s) { return s <= FRIGIA; }
// grafia delle note: bemolli nelle tonalita' con i bemolli in chiave (Fa, Sib, Mib, Lab, Reb e i loro modi)
inline const char* noteNameFlat (int pc) { static const char* n[12] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" }; return n[((pc % 12) + 12) % 12]; }
inline bool prefersFlats (int key, int scale)
{
    static const int parentOff[kScales] = { 3, 3, 10, 8, 0, 7 };   // tonica della maggiore "madre": minore +3, dorica -2, frigia -4, misolidia -5
    const int p = (key + parentOff[juce::jlimit (0, kScales - 1, scale)]) % 12;
    return p == 5 || p == 10 || p == 3 || p == 8 || p == 1;
}
inline const char* spell (int pc, bool flats) { return flats ? noteNameFlat (pc) : noteName (pc); }

struct Chord
{
    int deg = 0;                 // grado 0..6 nella scala (o -1 se preso in prestito)
    int root = 0;                // classe di altezza
    std::vector<int> tones;      // classi di altezza, la prima e' la fondamentale
    int third = -1, fifth = -1;  // per il controllo dei voicing
    juce::String name;
    bool borrowed = false;
};
// accordo diatonico per terze sul grado; color 0 triade, 1 settima, 2 nona (senza quinta se serve), 3 sus / add9
inline Chord diatonic (int key, int scale, int deg, int color)
{
    const int* st = scaleSteps (scale); Chord c; c.deg = deg;
    auto pcOf = [&] (int d) { return (key + st[((d % 7) + 7) % 7]) % 12; };
    c.root = pcOf (deg); const int t3 = pcOf (deg + 2), t5 = pcOf (deg + 4), t7 = pcOf (deg + 6), t9 = pcOf (deg + 1);
    c.tones = { c.root, t3, t5 }; c.third = t3; c.fifth = t5;
    const int i3 = (t3 - c.root + 12) % 12, i5 = (t5 - c.root + 12) % 12, i7 = (t7 - c.root + 12) % 12, i9 = (t9 - c.root + 12) % 12;
    juce::String q = i3 == 3 ? (i5 == 6 ? "dim" : "m") : (i5 == 8 ? "aug" : "");
    if (color == 1 || color == 2) { c.tones.push_back (t7); q = q == "m" ? (i7 == 10 ? "m7" : "m(maj7)") : q == "dim" ? (i7 == 9 ? "dim7" : "m7b5") : q == "aug" ? (i7 == 11 ? "maj7#5" : "7#5") : (i7 == 11 ? "maj7" : "7"); }
    if (color == 2 && i9 == 2)
    {
        c.tones.push_back (t9);
        if (q == "maj7" || q == "m7" || q == "7") q = q.replace ("7", "9");
        else if (q == "m(maj7)") q = "m(maj9)";
        else q += "(9)";
    }
    const int s4 = pcOf (deg + 3), t6 = pcOf (deg + 5), i4 = (s4 - c.root + 12) % 12, i6 = (t6 - c.root + 12) % 12;
    if (color == 3)
    {
        if (i9 == 2 && i5 == 7) { c.tones.push_back (t9); q = q == "m" ? "m(add9)" : q + "add9"; }
        else if (i5 == 7 && i4 == 5) { c.tones = { c.root, s4, t5 }; c.third = -1; q = "sus4"; }
    }
    // colori scelti accordo per accordo; se la nota non e' nella scala resta la triade
    if (color == 4 && i9 == 2 && i5 == 7) { c.tones = { c.root, t9, t5 }; c.third = -1; q = "sus2"; }
    if (color == 5 && i4 == 5 && i5 == 7) { c.tones = { c.root, s4, t5 }; c.third = -1; q = "sus4"; }
    if (color == 6 && i9 == 2 && i5 == 7) { c.tones.push_back (t9); q = q == "m" ? "m(add9)" : q + "add9"; }
    if (color == 7 && i6 == 9 && i5 == 7) { c.tones.push_back (t6); q += "6"; }
    if (color == 8 && i4 == 5 && i5 == 7)
    {   // 7sus4: quarta al posto della terza, settima minore (sul V e sui gradi con la b7)
        c.tones = { c.root, s4, t5 }; c.third = -1;
        if (i7 == 10) { c.tones.push_back (t7); q = "7sus4"; } else q = "sus4";
    }
    if (color == 9 && i9 == 2)
    {   // undicesima: m11 sui minori con la b7 (neo soul); sui maggiori e dominanti resta la nona (l'11 naturale stona sulla terza maggiore)
        if (i3 == 3 && i5 == 7 && i7 == 10 && i4 == 5) { c.tones = { c.root, t3, t5, t7, t9, s4 }; q = "m11"; }
        else if (i3 == 4 && i5 == 7) { c.tones = { c.root, t3, t5, t7, t9 }; q = i7 == 11 ? "maj9" : "9"; }
    }
    if (color == 10 && i9 == 2 && i5 == 7)
    {   // 6/9: sesta e nona, senza settima (maggiore; sui minori solo se la sesta e' maggiore, dorica)
        if (i6 == 9) { c.tones = { c.root, t3, t5, t6, t9 }; q = (i3 == 3 ? "m6/9" : "6/9"); }
        else { c.tones.push_back (t9); q = q == "m" ? "m(add9)" : q + "add9"; }
    }
    c.name = juce::String (spell (c.root, prefersFlats (key, scale))) + q;
    return c;
}
// accordi presi in prestito (interscambio modale), usati solo con INTERSCAMBIO > 0
inline Chord borrowedChord (int key, int scale, int deg, int color)
{
    // in minore: il V maggiore (dall'armonica) e il IV maggiore (dalla dorica); in maggiore: il iv minore e il bVII (dalla minore)
    // in minore anche il bII maggiore (napoletano, dalla frigia); in maggiore anche bIII e bVI (dalla minore)
    Chord c = isMinorScale (scale) ? diatonic (key, deg == 4 ? ARMONICA : deg == 1 ? FRIGIA : DORICA, deg, color) : diatonic (key, MINORE, deg, color);
    c.borrowed = true; c.deg = deg;
    // grafia: i gradi abbassati (bII, bIII, bVI, bVII) si scrivono con il bemolle, gli altri come la tonalita'
    static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 }; const int dd = ((c.root - key) % 12 + 12) % 12 - maj[deg % 7];
    const bool flats = (dd == -1 || dd == 11) || prefersFlats (key, scale);
    const juce::String oldRoot (noteName (c.root)), oldFlat (noteNameFlat (c.root));
    const auto q = c.name.startsWith (oldFlat) && oldFlat.length() == 2 ? c.name.substring (2) : c.name.substring (c.name.startsWith (oldRoot) ? oldRoot.length() : 1);
    c.name = juce::String (spell (c.root, flats)) + q;
    return c;
}

// progressioni per genere (gradi 0..6). Sono giri tipici, tutti diatonici; il prestito si aggiunge a parte
enum Genre { TRAP, DRILL, EMO, RNB, POP, REGGAETON, AFRO, BOOMBAP, LOFI, ROCK, FUNK, FOLK, LATIN,
             HOUSE, NEOSOUL, PLUGG, AMAPIANO, PHONK, GARAGE, GOSPEL, CINEMA,
             HYPERPOP, SHOEGAZE, MIDWEST, RAGE, SPERIMENTALE, kGenres };
inline const char* genreName (int g)
{
    static const char* n[kGenres] = { "TRAP", "DRILL", "EMO RAP", "R&B", "POP", "REGGAETON", "AFRO", "BOOM BAP", "LO-FI", "ROCK", "FUNK", "FOLK", "LATIN",
                                      "HOUSE", "NEO SOUL", "PLUGG", "AMAPIANO", "PHONK", "UK GARAGE", "GOSPEL", "CINEMATICO",
                                      "HYPERPOP", "SHOEGAZE", "MIDWEST EMO", "RAGE", "SPERIMENTALE" };
    return n[juce::jlimit (0, kGenres - 1, g)];
}
// I giri di ogni genere sono in gradi della scala scelta (0 = I/i ... 6 = VII). Pensati per il modo tipico del genere
// (trap, drill, emo, reggaeton, amapiano, phonk, cinematico: minore; pop, gospel, plugg, r&b, neo soul: maggiore),
// funzionano anche nell'altro modo perche' restano diatonici. Il prestito (INTERSCAMBIO) si aggiunge a parte.
inline const std::vector<std::vector<int>>& progressions (int g)
{
    static const std::vector<std::vector<int>> P[kGenres] = {
        /* TRAP */      { { 0, 5, 2, 6 }, { 0, 6, 5, 6 }, { 0, 5 }, { 0, 3, 5, 4 }, { 0, 0, 5, 5 }, { 0, 2, 5, 6 }, { 5, 6, 0, 0 }, { 0, 3, 5, 6 }, { 0, 4, 5, 3 }, { 0, 5, 3, 4 } },
        /* DRILL */     { { 0, 5, 4, 0 }, { 0, 1, 0, 1 }, { 0, 6, 5, 4 }, { 0, 3, 4, 0 }, { 0, 5, 6, 4 }, { 0, 0, 5, 4 }, { 0, 2, 5, 4 } },
        /* EMO */       { { 5, 6, 0, 0 }, { 0, 5, 2, 6 }, { 0, 3, 5, 6 }, { 5, 2, 6, 0 }, { 0, 4, 5, 2 }, { 5, 3, 0, 6 } },
        /* R&B */       { { 1, 4, 0, 0 }, { 3, 2, 5, 0 }, { 0, 5, 1, 4 }, { 3, 4, 2, 5 }, { 0, 3, 0, 3 }, { 5, 1, 4, 0 }, { 3, 2, 1, 0 }, { 1, 2, 3, 4 } },
        /* POP */       { { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 0, 5, 3, 4 }, { 3, 0, 4, 5 }, { 0, 3, 5, 4 }, { 5, 4, 3, 4 }, { 0, 2, 5, 3 } },
        /* REGGAETON */ { { 0, 5, 2, 6 }, { 0, 3, 6, 2 }, { 0, 6, 5, 6 }, { 0, 3, 4, 0 }, { 0, 5, 6, 0 } },
        /* AFRO */      { { 0, 3, 5, 4 }, { 1, 4, 0, 0 }, { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 1, 3, 0, 4 }, { 0, 3, 1, 4 } },
        /* BOOM BAP */  { { 1, 4, 0, 5 }, { 0, 3, 0, 3 }, { 5, 1, 4, 0 }, { 0, 5, 1, 4 }, { 0, 5, 3, 4 } },
        /* LO-FI */     { { 1, 4, 0, 5 }, { 3, 2, 1, 0 }, { 0, 5, 3, 4 }, { 3, 4, 2, 5 }, { 5, 1, 2, 5 }, { 0, 2, 3, 1 } },
        /* ROCK */      { { 0, 6, 3, 0 }, { 0, 3, 4, 3 }, { 0, 5, 3, 4 }, { 0, 4, 3, 4 } },
        /* FUNK */      { { 0, 3, 0, 3 }, { 1, 4, 1, 4 }, { 0, 0, 3, 3 } },
        /* FOLK */      { { 0, 3, 0, 4 }, { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 0, 3, 4, 4 } },
        /* LATIN */     { { 0, 6, 5, 4 }, { 0, 3, 4, 0 }, { 3, 2, 1, 0 }, { 0, 5, 3, 4 } },
        /* HOUSE */     { { 0, 3, 6, 2 }, { 0, 6, 5, 6 }, { 0, 3 }, { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 0, 0, 3, 3 } },
        /* NEO SOUL */  { { 1, 4, 0, 5 }, { 3, 2, 1, 0 }, { 2, 5, 1, 4 }, { 3, 4, 2, 5 }, { 1, 2, 3, 4 }, { 0, 2, 3, 1 } },
        /* PLUGG */     { { 0, 5, 3, 4 }, { 3, 4, 2, 5 }, { 0, 2, 5, 3 }, { 5, 3, 0, 4 }, { 0, 4, 5, 2 } },
        /* AMAPIANO */  { { 0, 3, 5, 4 }, { 0, 6, 3, 4 }, { 0, 3 }, { 0, 3, 6, 2 }, { 1, 4, 0, 5 } },
        /* PHONK */     { { 0, 0, 5, 4 }, { 0, 1, 0, 6 }, { 0, 5, 4, 0 }, { 0, 3, 0, 4 }, { 0, 6, 5, 4 } },
        /* UK GARAGE */ { { 5, 3, 1, 4 }, { 0, 3, 6, 2 }, { 1, 4, 2, 5 }, { 0, 5, 3, 4 } },
        /* GOSPEL */    { { 3, 4, 2, 5 }, { 0, 3, 0, 4 }, { 1, 4, 0, 5 }, { 3, 2, 1, 0 }, { 0, 5, 1, 4 }, { 5, 1, 4, 0 } },
        /* CINEMA */    { { 0, 5, 2, 6 }, { 0, 5, 3, 4 }, { 5, 6, 0, 0 }, { 0, 2, 6, 3 }, { 0, 4, 5, 2 } },
        /* HYPERPOP */  { { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 3, 4, 5, 5 }, { 0, 5, 3, 4 }, { 3, 0, 4, 5 } },
        /* SHOEGAZE */  { { 0, 3 }, { 0, 2, 3, 0 }, { 5, 3, 0, 0 }, { 0, 0, 3, 3 }, { 3, 5, 0, 4 } },
        /* MIDWEST */   { { 3, 4, 2, 5 }, { 0, 3, 1, 4 }, { 3, 2, 5, 1 }, { 0, 2, 3, 4 }, { 5, 3, 1, 4 } },
        /* RAGE */      { { 0, 0, 5, 4 }, { 0, 5, 6, 0 }, { 0, 5 }, { 0, 6, 5, 6 }, { 0, 3, 0, 5 } },
        /* SPERIM. */   { { 0, 1, 0, 1 }, { 0, 6, 1, 5 }, { 2, 6, 3, 0 }, { 0, 4, 1, 5 }, { 5, 1, 6, 2 }, { 0, 2, 0, 5 } } };
    return P[juce::jlimit (0, kGenres - 1, g)];
}
// colore tipico del genere (0 triadi, 1 settime, 2 none, 3 sus/add9)
inline int genreColor (int g) { static const int c[kGenres] = { 0, 0, 3, 2, 3, 0, 1, 1, 2, 0, 1, 0, 0, 1, 2, 1, 2, 0, 2, 1, 3, 3, 3, 2, 0, 2 }; return c[juce::jlimit (0, kGenres - 1, g)]; }
// generi con il groove "dietro il battito" (le note in levare arrivano un filo dopo) o "davanti" (spingono)
inline int genreFeel (int g)
{
    switch (g) { case RNB: case NEOSOUL: case LOFI: case BOOMBAP: case GOSPEL: case AFRO: case AMAPIANO: case PLUGG: return 1;
                 case ROCK: case FUNK: case HOUSE: case GARAGE: case DRILL: case HYPERPOP: case RAGE: return -1;
                 case SHOEGAZE: case SPERIMENTALE: return 1; default: return 0; }
}

// come respira la melodia nel genere: sincopi, anticipi sulla battuta, entrata dopo l'uno, note di tensione sui tempi forti,
// salti (terze, quarte, quinte invece di soli gradi), note ribattute. Il pop resta cantabile, r&b e neo soul sincopano e usano le tensioni,
// trap e phonk ribattono, emo e cinematico saltano.
struct LeadFeel { float sync, push, rest1, tension, leap, rep; };
inline LeadFeel leadFeel (int g)
{
    static const LeadFeel F[kGenres] = {
        { 0.35f, 0.30f, 0.30f, 0.25f, 0.30f, 0.45f },   // TRAP
        { 0.40f, 0.35f, 0.35f, 0.30f, 0.35f, 0.35f },   // DRILL
        { 0.25f, 0.25f, 0.20f, 0.35f, 0.45f, 0.20f },   // EMO
        { 0.50f, 0.40f, 0.35f, 0.50f, 0.30f, 0.15f },   // R&B
        { 0.20f, 0.20f, 0.15f, 0.20f, 0.25f, 0.20f },   // POP
        { 0.45f, 0.35f, 0.30f, 0.25f, 0.30f, 0.35f },   // REGGAETON
        { 0.55f, 0.40f, 0.40f, 0.30f, 0.30f, 0.30f },   // AFRO
        { 0.40f, 0.30f, 0.35f, 0.40f, 0.30f, 0.25f },   // BOOM BAP
        { 0.35f, 0.30f, 0.30f, 0.55f, 0.35f, 0.15f },   // LO-FI
        { 0.20f, 0.25f, 0.10f, 0.15f, 0.30f, 0.30f },   // ROCK
        { 0.60f, 0.40f, 0.40f, 0.30f, 0.30f, 0.40f },   // FUNK
        { 0.10f, 0.10f, 0.10f, 0.20f, 0.25f, 0.15f },   // FOLK
        { 0.50f, 0.35f, 0.25f, 0.30f, 0.30f, 0.30f },   // LATIN
        { 0.45f, 0.40f, 0.30f, 0.35f, 0.30f, 0.40f },   // HOUSE
        { 0.55f, 0.40f, 0.40f, 0.60f, 0.35f, 0.10f },   // NEO SOUL
        { 0.30f, 0.25f, 0.25f, 0.40f, 0.45f, 0.40f },   // PLUGG
        { 0.50f, 0.40f, 0.40f, 0.40f, 0.30f, 0.35f },   // AMAPIANO
        { 0.35f, 0.30f, 0.30f, 0.30f, 0.35f, 0.45f },   // PHONK
        { 0.55f, 0.45f, 0.40f, 0.40f, 0.30f, 0.30f },   // UK GARAGE
        { 0.30f, 0.30f, 0.20f, 0.55f, 0.35f, 0.10f },   // GOSPEL
        { 0.10f, 0.15f, 0.20f, 0.45f, 0.45f, 0.10f },   // CINEMATICO
        { 0.40f, 0.35f, 0.20f, 0.30f, 0.55f, 0.40f },   // HYPERPOP
        { 0.15f, 0.20f, 0.30f, 0.55f, 0.35f, 0.20f },   // SHOEGAZE
        { 0.45f, 0.30f, 0.30f, 0.50f, 0.50f, 0.15f },   // MIDWEST EMO
        { 0.35f, 0.30f, 0.25f, 0.20f, 0.40f, 0.55f },   // RAGE
        { 0.60f, 0.40f, 0.50f, 0.60f, 0.60f, 0.30f } }; // SPERIMENTALE
    return F[juce::jlimit (0, kGenres - 1, g)];
}

// ------------------------------------------------------------------------------------------------ mood
// il mood cambia il carattere della parte: giri, colore, registro, quanto si ripete, quanto respira, come va la melodia
enum Mood { M_AUTO, MALINCONICO, APERTO, IPNOTICO, SOGNANTE, TESO, CALDO, ENERGICO, NOTTURNO, EPICO, kMoods };
inline const char* moodName (int m) { static const char* n[kMoods] = { "AUTO", "MALINCONICO", "APERTO", "IPNOTICO", "SOGNANTE", "TESO", "CALDO", "ENERGICO", "NOTTURNO", "EPICO" }; return n[juce::jlimit (0, kMoods - 1, m)]; }
inline int moodOfGenre (int g) { static const int m[kGenres] = { MALINCONICO, TESO, MALINCONICO, CALDO, APERTO, CALDO, APERTO, CALDO, SOGNANTE, ENERGICO, ENERGICO, APERTO, CALDO,
                                                                    IPNOTICO, CALDO, SOGNANTE, IPNOTICO, TESO, ENERGICO, CALDO, MALINCONICO,
                                                                    ENERGICO, SOGNANTE, APERTO, TESO, NOTTURNO }; return m[juce::jlimit (0, kGenres - 1, g)]; }
struct MoodK
{
    float dens = 0, space = 0, ring = 0;  // si sommano alle manopole
    int color = -1;                       // colore degli accordi quando COLORE e' AUTO (-1 = quello del genere)
    float repeat = 0.5f;                  // quanto si ripete il motivo (ostinato)
    float pedal = 0.2f;                   // nota comune tenuta in cima agli accordi
    float lift = 0.5f;                    // quanto sale la seconda meta' del giro di 8
    int contour = 0;                      // 0 arco, 1 scende, 2 sale, 3 stretto (attorno a una nota)
    float longN = 0.5f;                   // note lunghe nella melodia
    int reg = 0;                          // registro (tasti in piu' o in meno)
};
inline MoodK moodK (int mood)
{
    MoodK k;
    switch (mood)
    {
        case MALINCONICO: k.dens = -0.08f; k.space = 0.15f; k.ring = 0.1f; k.repeat = 0.6f; k.pedal = 0.3f; k.contour = 1; k.longN = 0.65f; break;
        case APERTO:      k.space = 0.1f; k.ring = 0.2f; k.color = 3; k.repeat = 0.5f; k.pedal = 0.65f; k.contour = 0; k.longN = 0.6f; k.lift = 0.8f; break;
        case IPNOTICO:    k.space = 0.0f; k.ring = 0.15f; k.repeat = 0.92f; k.pedal = 0.85f; k.contour = 3; k.longN = 0.4f; k.lift = 0.15f; break;
        case SOGNANTE:    k.dens = -0.12f; k.space = 0.2f; k.ring = 0.25f; k.color = 2; k.repeat = 0.55f; k.pedal = 0.45f; k.contour = 0; k.longN = 0.75f; k.reg = 3; break;
        case TESO:        k.dens = 0.05f; k.space = 0.1f; k.ring = -0.3f; k.color = 0; k.repeat = 0.75f; k.pedal = 0.5f; k.contour = 3; k.longN = 0.3f; k.reg = -1; break;
        case CALDO:       k.color = 1; k.repeat = 0.5f; k.pedal = 0.25f; k.contour = 0; k.longN = 0.5f; break;
        case ENERGICO:    k.dens = 0.15f; k.space = -0.15f; k.ring = -0.1f; k.repeat = 0.6f; k.pedal = 0.2f; k.contour = 2; k.longN = 0.3f; k.lift = 0.7f; break;
        case NOTTURNO:    k.dens = -0.18f; k.space = 0.3f; k.ring = 0.3f; k.color = 2; k.repeat = 0.8f; k.pedal = 0.6f; k.contour = 3; k.longN = 0.8f; k.reg = -2; k.lift = 0.2f; break;   // poche note, lunghe, basse
        case EPICO:       k.dens = 0.08f; k.space = 0.0f; k.ring = 0.2f; k.color = 3; k.repeat = 0.55f; k.pedal = 0.4f; k.contour = 2; k.longN = 0.55f; k.reg = 3; k.lift = 0.95f; break;    // sale, si apre nella seconda meta'
        default: break;
    }
    return k;
}

// ------------------------------------------------------------------------------------------------ tastiera
constexpr int kStr = 6;
enum Tuning { STANDARD, DROPD, MEZZOTONO, kTunings };
inline const char* tuningName (int t) { static const char* n[kTunings] = { "STANDARD", "DROP D", "-1/2 TONO" }; return n[juce::jlimit (0, kTunings - 1, t)]; }
inline std::array<int, kStr> tuning (int t)
{
    switch (t) { case DROPD: return { 38, 45, 50, 55, 59, 64 }; case MEZZOTONO: return { 39, 44, 49, 54, 58, 63 }; default: return { 40, 45, 50, 55, 59, 64 }; }
}
constexpr int kFrets = 17;
struct Voicing { std::array<int, kStr> fret { -1, -1, -1, -1, -1, -1 }; float score = -1e9f; int lo = 0, hi = 0; bool barre = false; int count() const { int n = 0; for (int f : fret) n += f >= 0; return n; } };
enum VStyle { V_OPEN, V_BARRE, V_TRIAD, V_POWER, V_JAZZ, kVStyles };
inline const char* vstyleName (int v) { static const char* n[kVStyles] = { "APERTI", "BARRE'", "TRIADI ALTE", "POWER", "JAZZ" }; return n[juce::jlimit (0, kVStyles - 1, v)]; }

// cerca il voicing migliore: una nota per corda, al massimo 4 dita (il barre' conta uno), apertura di 4 tasti al massimo
inline Voicing findVoicing (const Chord& ch, const std::array<int, kStr>& tun, int style, int pos, const Voicing* prev, juce::Random& rnd, float rndAmt = 0.0f, int topTarget = -1)
{
    Voicing best;
    const bool power = style == V_POWER, triad = style == V_TRIAD, jazz = style == V_JAZZ, open = style == V_OPEN;
    std::vector<int> want = ch.tones; if (power) want = { ch.root, ch.fifth >= 0 ? ch.fifth : (ch.root + 7) % 12 };
    auto inChord = [&] (int pc) { for (int t : want) if (t == pc) return true; return false; };
    const int wLo = power ? juce::jmax (0, pos - 3) : 0, wHi = juce::jmin (kFrets - 4, pos + 5);
    for (int w = wLo; w <= wHi; ++w)
    {
        // per ogni corda le scelte possibili in questa finestra: muta, a vuoto (se e' nota dell'accordo), tasti w..w+3
        std::array<std::vector<int>, kStr> opt;
        for (int s = 0; s < kStr; ++s)
        {
            opt[(size_t) s].push_back (-1);
            if (inChord (tun[(size_t) s] % 12) && ! jazz) opt[(size_t) s].push_back (0);
            for (int f = juce::jmax (1, w); f <= w + 3; ++f) if (inChord ((tun[(size_t) s] + f) % 12)) opt[(size_t) s].push_back (f);
        }
        std::array<int, kStr> cur {};
        std::function<void (int)> rec = [&] (int s)
        {
            if (s == kStr)
            {
                // corde che suonano: per gli accordi pennati devono essere vicine (niente corda muta in mezzo, tranne il jazz)
                int first = -1, last = -1, n = 0, holes = 0;
                for (int i = 0; i < kStr; ++i) if (cur[(size_t) i] >= 0) { if (first < 0) first = i; last = i; ++n; }
                if (n < (power ? 2 : triad ? 3 : 3)) return;
                for (int i = first; i <= last; ++i) if (cur[(size_t) i] < 0) ++holes;
                if (holes > (jazz ? 1 : 0)) return;
                if (power && (n > 3 || first > 2)) return;
                if ((open || style == V_BARRE) && n < 4) return;
                if (triad && (n != 3 && n != 4)) return;
                if (triad && first < 2) return;
                // dita: tasti premuti distinti (barre' = la stessa nota piu' bassa su piu' corde, dalla corda piu' bassa)
                int minF = 99, maxF = 0; for (int i = 0; i < kStr; ++i) if (cur[(size_t) i] > 0) { minF = juce::jmin (minF, cur[(size_t) i]); maxF = juce::jmax (maxF, cur[(size_t) i]); }
                if (maxF > 0 && maxF - minF > 3) return;
                // dita: una per nota premuta; se servono piu' di 4 dita, il barre' (indice steso sul tasto piu' basso) ne copre piu' d'una,
                // ma allora dalla corda del barre' in su non ci possono essere corde a vuoto
                int pressed = 0, atMin = 0; for (int i = 0; i < kStr; ++i) if (cur[(size_t) i] > 0) { ++pressed; if (cur[(size_t) i] == minF) ++atMin; }
                bool barre = false;
                if (pressed > 4)
                {
                    if (atMin < 2 || pressed - atMin + 1 > 4) return;
                    int firstMin = -1; for (int i = 0; i < kStr; ++i) if (cur[(size_t) i] == minF) { firstMin = i; break; }
                    for (int i = firstMin; i < kStr; ++i) if (cur[(size_t) i] == 0) return;
                    barre = true;
                }
                // note: la piu' bassa deve essere la fondamentale (rivolti solo nel jazz e nelle triadi alte)
                int lowPc = -1; for (int i = 0; i < kStr; ++i) if (cur[(size_t) i] >= 0) { lowPc = (tun[(size_t) i] + cur[(size_t) i]) % 12; break; }
                if (! jazz && ! triad && lowPc != ch.root) return;
                std::array<bool, 12> has {}; for (int i = 0; i < kStr; ++i) if (cur[(size_t) i] >= 0) has[(size_t) ((tun[(size_t) i] + cur[(size_t) i]) % 12)] = true;
                if (! has[(size_t) ch.root] && ! (jazz || triad)) return;
                if (ch.third >= 0 && ! power && ! has[(size_t) ch.third]) return;
                int cover = 0; for (int t : want) cover += has[(size_t) t];
                if (jazz && want.size() >= 4 && cover < 3) return;
                // punteggio
                float sc = (float) cover * 3.0f + (float) n * (triad ? 0.0f : jazz ? 0.3f : 0.55f);
                sc -= (float) (barre ? pressed - atMin + 1 : pressed) * 0.4f;   // meno dita = piu' facile
                if (cover < (int) want.size()) sc -= (float) ((int) want.size() - cover) * (jazz ? 1.0f : 2.5f);
                const float centre = maxF > 0 ? 0.5f * (minF + maxF) : 0.0f;
                { const float d = std::abs (centre - (float) pos); sc -= d * (open ? 0.6f : 0.9f) + juce::jmax (0.0f, d - 3.0f) * juce::jmax (0.0f, d - 3.0f) * 0.35f; }
                int opens = 0; for (int i = 0; i < kStr; ++i) opens += cur[(size_t) i] == 0;
                sc += open ? opens * 1.2f : -opens * (style == V_BARRE ? 1.0f : 0.6f);
                if (style == V_BARRE) sc += barre ? 3.0f : -1.0f;
                if (jazz && lowPc == ch.root) sc += 2.0f;
                if (maxF > 0) { const int sp = maxF - minF; sc -= sp == 3 ? 3.0f : sp == 2 ? 0.6f : 0.0f; }
                if (prev != nullptr && prev->count() > 0)
                {   // condotta delle voci: poco movimento della mano e della nota alta
                    float mv = 0; int k = 0; for (int i = 0; i < kStr; ++i) if (cur[(size_t) i] >= 0 && prev->fret[(size_t) i] >= 0) { mv += (float) std::abs (cur[(size_t) i] - prev->fret[(size_t) i]); ++k; }
                    sc -= (k ? mv / (float) k : 3.0f) * 0.8f;
                    int topA = -1, topB = -1; for (int i = kStr - 1; i >= 0; --i) { if (topA < 0 && cur[(size_t) i] >= 0) topA = tun[(size_t) i] + cur[(size_t) i]; if (topB < 0 && prev->fret[(size_t) i] >= 0) topB = tun[(size_t) i] + prev->fret[(size_t) i]; }
                    if (topA >= 0 && topB >= 0) sc -= (float) std::abs (topA - topB) * 0.25f;
                }
                if (topTarget >= 0)
                {   // la nota alta canta la linea: si premia il voicing che la mette in cima
                    int top = -1; for (int i = kStr - 1; i >= 0; --i) if (cur[(size_t) i] >= 0) { top = tun[(size_t) i] + cur[(size_t) i]; break; }
                    if (top == topTarget) sc += 1.8f; else if (top % 12 == topTarget % 12) sc += 0.5f; else sc -= (float) juce::jmin (6, std::abs (top - topTarget)) * 0.12f;
                }
                if (rndAmt > 0) sc += rnd.nextFloat() * rndAmt;
                if (sc > best.score) { best.fret = cur; best.score = sc; best.lo = minF == 99 ? 0 : minF; best.hi = maxF; best.barre = barre; }
                return;
            }
            for (int f : opt[(size_t) s]) { cur[(size_t) s] = f; rec (s + 1); }
        };
        rec (0);
    }
    return best;
}

// ------------------------------------------------------------------------------------------------ uscita: note e bend
struct Ev
{
    double beat = 0, len = 0.25;    // in battiti (semiminime)
    int note = 60; float vel = 0.7f; int str = 0, fret = 0;
    bool mute = false;              // stoppata (nota morta, cortissima)
    bool pm = false;                // palm mute
    int art = 0;                    // 0 pizzicata, 1 legato (hammer-on / pull-off), 2 scivolata
    bool lead = false; int slot = 0, grp = 0;
    int layer = 0;                  // composizione: 0 base, 1 arpeggio, 2 lead
};
struct Bend { double beat = 0; float semis = 0; int str = 0; };   // curva di pitch bend del lead (canale unico)
struct Part
{
    std::vector<Ev> ev; std::vector<Bend> bend; std::vector<Chord> chords; std::vector<Voicing> voic;
    std::vector<double> chordAt;    // battito d'inizio di ogni accordo
    struct Choke { double beat; };  std::vector<Choke> chokes;
    int bars = 4; double beatsPerBar = 4; double len() const { return bars * beatsPerBar; }
    juce::String error;
};

// ------------------------------------------------------------------------------------------------ impostazioni
enum Mode { ACCORDI, RITMICA, ARPEGGIO, LEAD, COMPOSIZIONE, kModes };
inline const char* modeName (int m) { static const char* n[kModes] = { "ACCORDI", "RITMICA", "ARPEGGIO", "LEAD", "COMPOSIZIONE" }; return n[juce::jlimit (0, kModes - 1, m)]; }
// ------------------------------------------------------------------------------------------------ arpeggio: figura e ritmo
// figura = l'ordine in cui la mano prende le voci dell'accordo. 1 = la voce piu' acuta, 2 la seconda dall'alto, 3, 4; B = basso, A = basso alternato.
// Due cifre insieme = pizzicate insieme. La figura segue qualsiasi voicing e ricomincia a ogni cambio d'accordo.
struct Fig { const char* name; const char* seq; };
constexpr int kFigs0 = 26, kFigs = kFigs0 + kGFrasi;   // dopo le figure vengono le FRASI di due battute, con il loro ritmo
inline bool figFrase (int i) { return i >= kFigs0; }
inline const Fig& figOf (int i)
{
    if (i >= kFigs0) { static std::vector<std::string> q = [] { std::vector<std::string> v; for (int k = 0; k < kGFrasi; ++k) v.push_back (std::string (gfraseOf (k).a) + " | " + gfraseOf (k).b); return v; }(); static std::vector<Fig> X = [] { std::vector<Fig> v; for (int k = 0; k < kGFrasi; ++k) v.push_back ({ gfraseOf (k).name, q[(size_t) k].c_str() }); return v; }(); return X[(size_t) juce::jmin (kGFrasi - 1, i - kFigs0)]; }
    static const Fig F[kFigs0] = {
        { "SALITA", "B 3 2 1" }, { "DISCESA", "1 2 3 B" }, { "SU E GIU'", "B 3 2 1 2 3" }, { "PEDALE ALTO", "B 1 3 1 2 1 3 1" },
        { "1-3-1-B", "1 3 1 B" }, { "1-2-4-1", "1 2 4 1" }, { "SALTI", "B 1 3 2" }, { "TRAVIS", "B 2 A 1" },
        { "ROLL A TRE", "B 2 1" }, { "PINZA", "B1 3 2 3" }, { "DIADI", "B 12 3 12" }, { "CASCATA", "1 2 3 4 B" },
        { "ALTERNATO", "B 1 A 1" }, { "INTRECCIO", "B 2 1 2 A 2 1 3" },
        { "1-3-4-2", "1 3 4 2" }, { "3-1-2-4", "3 1 2 4" }, { "2-1-3-B", "2 1 3 B" }, { "4-2-3-1", "4 2 3 1" }, { "2-4-1-3", "2 4 1 3" },
        { "LIBERA", "" }, { "GRIGLIA", "" },
        // dalle canzoni: T = accordo intero arpeggiato a pennata (dal basso all'acuto, veloce come PENNATA)
        { "PENNATA E ARPEGGIO", "T 1 2 1" }, { "OSTINATO", "B 3 1 3 2 3 1 3" }, { "PEDALE BASSO", "B 1 B 2 B 3 B 2" },
        { "R&B SPEZZATO", "B 23 1 23" }, { "DISCESA LUNGA", "1 2 3 4 3 2" } };
    return F[juce::jlimit (0, kFigs0 - 1, i)];
}
constexpr int kFigLibera = 19, kFigGrid = 20;   // le due figure speciali (le nuove si aggiungono dopo, per non cambiare i progetti salvati)
inline bool figSpecial (int i) { return i == kFigLibera || i == kFigGrid; }
inline int randomFigIdx (juce::Random& r) { int i; do i = r.nextInt (kFigs); while (figSpecial (i)); return i; }
// figura casuale ma suonabile: 3-8 note, mai la stessa voce due volte di fila, il basso al massimo due volte
inline juce::String randomFigure (juce::Random& r)
{
    static const char* v[6] = { "1", "2", "3", "4", "B", "A" };
    const int n = 3 + r.nextInt (6); juce::StringArray t; int bass = 0; juce::String prev;
    for (int i = 0; i < n; ++i)
    {
        juce::String x;
        for (int g = 0; g < 20; ++g) { x = v[r.nextInt (i == 0 ? 5 : 6)]; if (x == prev) continue; if ((x == "B" || x == "A") && bass >= 2) continue; break; }
        if (x == "B" || x == "A") ++bass;
        t.add (x); prev = x;
    }
    return t.joinIntoString (" ");
}
// ritmo: x nota, X nota accentata, - niente. 16 passi (sedicesimi) o 12 (terzine)
struct Rit { const char* name; const char* steps; };
constexpr int kRits = 14;
inline const Rit& ritOf (int i)
{
    static const Rit R[kRits] = {
        { "OTTAVI", "X-x-x-x-X-x-x-x-" }, { "SEDICESIMI", "Xxxxxxxxxxxxxxxx" }, { "PUNTATO 3+3+2", "X--x--x-X--x--x-" }, { "OTTAVO + 2 SEDIC.", "X-xxx-xxX-xxx-xx" },
        { "TERZINE", "XxxxxxXxxxxx" }, { "SINCOPATO", "X-x--x-xX-x--x-x" }, { "SEMIMINIME", "X---x---X---x---" }, { "LUNGA E CORSA", "X---x---X-xxxxx-" },
        { "TRAP SPARSO", "X--x--x---x-x---" }, { "SHUFFLE", "X-xx-xX-xx-x" },
        { "3+3+3+3+4", "X--x--x--x--x---" }, { "ARIOSO", "X-------X-----x-" }, { "GALOPPO", "Xxx-Xxx-Xxx-Xxx-" }, { "SPINTA IN LEVARE", "X--x-x--X--x-x-x" } };
    return R[juce::jlimit (0, kRits - 1, i)];
}
// gli stili dell'arpeggio sono combinazioni pronte di figura e ritmo
inline std::pair<int, int> arpStyle (int style)
{
    static const std::pair<int, int> M[12] = { { 2, 1 }, { 6, 0 }, { 7, 0 }, { 0, 1 }, { 2, 4 }, { 3, 4 }, { 11, 5 }, { 13, 5 }, { 12, 1 }, { 11, 1 }, { 3, 1 }, { 10, 0 } };
    return M[juce::jlimit (0, 11, style)];
}

// figura e ritmo che stanno bene a ogni genere (come lo suonano nei pezzi veri)
inline std::vector<std::pair<int, int>> genreArp (int g)
{
    switch (g)
    {
        case TRAP: return { { 6, 8 }, { 3, 10 }, { 22, 0 }, { 0, 10 }, { 1, 13 } };
        case DRILL: return { { 12, 4 }, { 6, 4 }, { 2, 4 }, { 22, 4 } };
        case EMO: case MIDWEST: case SHOEGAZE: return { { 22, 1 }, { 22, 0 }, { 13, 5 }, { 25, 1 }, { 11, 1 } };
        case RNB: case NEOSOUL: case GOSPEL: return { { 24, 5 }, { 24, 0 }, { 21, 11 }, { 5, 0 }, { 7, 5 } };
        case POP: return { { 21, 0 }, { 21, 11 }, { 0, 0 }, { 2, 0 }, { 23, 0 } };
        case FOLK: case CINEMA: return { { 7, 0 }, { 23, 0 }, { 2, 4 }, { 8, 4 }, { 21, 11 } };
        case LOFI: case BOOMBAP: return { { 24, 0 }, { 10, 9 }, { 4, 6 }, { 21, 11 }, { 5, 9 } };
        case REGGAETON: case LATIN: case AFRO: case AMAPIANO: return { { 6, 13 }, { 1, 12 }, { 24, 13 }, { 12, 2 } };
        case ROCK: case FUNK: return { { 12, 12 }, { 3, 1 }, { 7, 0 }, { 23, 12 } };
        case HOUSE: case GARAGE: return { { 1, 13 }, { 6, 1 }, { 3, 10 } };
        default: return { { 3, 1 }, { 22, 1 }, { 25, 10 }, { 15, 8 }, { 6, 8 } };   // plugg, phonk, rage, hyperpop, sperimentale
    }
}
// colori dell'accordo (nel menu di ogni accordo)
constexpr int kColors = 11;
inline const char* colorName (int c) { static const char* n[kColors] = { "TRIADE", "SETTIMA", "NONA", "SUS / ADD9", "SUS2", "SUS4", "ADD9", "SESTA", "7SUS4", "UNDICESIMA", "6/9" }; return n[juce::jlimit (0, kColors - 1, c)]; }
struct Settings
{
    bool dritto = false;                 // niente terzine: gli altri strumenti del pezzo suonano dritto
    std::vector<PCell> tl;               // il giro con le durate (se c'e' vince su prog, perBar, slotOv, slotOff)
    std::shared_ptr<const Ref> ref; int rel = 0; float relAmt = 0.7f;   // la parte che si ascolta e come si risponde
    int key = 9, scale = MINORE, genre = TRAP, mode = ARPEGGIO, pattern = 0, vstyle = V_OPEN, tuning = STANDARD;
    int bars = 4, perBar = 1;            // battute del giro; accordi per battuta: 1, 2, oppure 0 = un accordo ogni 2 battute
    float density = 0.5f, color = -1.0f; // color < 0 = quello del genere
    int pos = 3;                         // tasto di riferimento per la mano
    float human = 0.35f, swing = 0.0f, strum = 0.35f, dyn = 0.6f, borrow = 0.0f, ring = 0.7f, emb = 0.3f, tech = 0.5f;
    double bpm = 120;
    int mood = 0;                        // 0 = dal genere
    int arpFig = 6, arpRit = 0;              // arpeggio: figura delle corde e ritmo (separati)
    int arpRot = 0;                          // da quale nota della figura si parte
    juce::String figSeq { "1 3 4 2" };       // figura scritta a mano (LIBERA)
    std::array<juce::uint16, 5> grid { 0x4444, 0, 0x1010, 0, 0x0101 };   // figura disegnata: righe 1 (acuta), 2, 3, 4, BASSO; un bit per sedicesimo
    int lyBase = 1, lyArp = 1, lyLead = 0;   // composizione: pattern di ogni strato (-1 spento; base: 0..5 accordi, 100+ ritmica)
    juce::uint32 seedB = 1, seedA = 2, seedL = 3;
    float space = 0.3f;                  // pause: quanto respira la parte
    std::vector<int> prog;               // gradi scelti a mano (vuoto = dal genere)
    juce::uint32 seed = 1;
    float vary = 0.45f;                  // VARIAZIONE: quanto cambia ogni battuta rispetto alla prima della frase
    int octave = 0;                      // OTTAVA: tutta la parte su o giu'
    bool half = false;                   // HALF TIME: tutto suona a meta' tempo (le figure durano il doppio), gli accordi cambiano come prima
    std::map<int, int> slotOv;           // accordi cambiati nel piano roll: solo quello slot (il giro sopra resta il riferimento)
    std::map<int, int> slotOff;          // accordi spostati nel piano roll: sedicesimi prima (-) o dopo (+)
};
// nomi dei pattern di ogni modo
inline const juce::StringArray& patternNames (int mode)
{
    static const juce::StringArray P[kModes] = {
        { "TENUTI", "COLPI 1 E 3", "STAB R&B", "NEO SOUL", "ROLL LENTO", "SPINTE", "PIZZICATI", "SPINTA TRAP", "SWELL", "GLITCH", "POLIRITMO 3/16", "CAMPANE ALTE" },
        { "POP 8", "BALLATA", "REGGAE", "REGGAETON", "FUNK 16", "PALM MUTE", "AFRO", "6/8", "FOLK", "TRAP STRUM", "R&B 16" },
        { "SALITA", "TRAP TRISTE", "TRAVIS", "PIMA", "6/8 EMO", "TERZINE DRILL", "R&B ROLL", "HIGHLIFE", "CLASSICO", "CASCATA", "PEDALE", "DIADI" },
        { "MELODIA", "TRAP SCURO", "DRILL", "R&B RUN", "BLUES", "LATIN", "SPAZIO", "RIFF", "SPERIMENTALE", "PLUGG", "EMO", "HOOK", "RADO", "RICAMO",
          "SCURO: LAMA", "SCURO: SINGHIOZZO", "SCURO: SOTTO PELLE", "SCURO: LAMENTO", "SCURO: SOPRAELEVATA", "SCURO: CASSETTA", "SCURO: BISBIGLIO", "SCURO: ALLARME" },
        { "-" } };
    return P[juce::jlimit (0, kModes - 1, mode)];
}
// BASE in composizione: la scelta del parametro (0 spento, poi gli accordi storici, le ritmiche, gli accordi nuovi in fondo
// cosi' le sessioni salvate restano uguali) <-> codice (0.. accordi, 100+ ritmica)
constexpr int kAccOld = 7;
inline int lyBaseCode (int choice)
{
    const int na = patternNames (ACCORDI).size(), nr = patternNames (RITMICA).size();
    if (choice <= 0) return -1;
    if (choice <= kAccOld) return choice - 1;
    if (choice <= kAccOld + nr) return 100 + (choice - 1 - kAccOld);
    return juce::jlimit (0, na - 1, kAccOld + (choice - 1 - kAccOld - nr));
}
inline int lyBaseChoice (int code)
{
    const int nr = patternNames (RITMICA).size();
    if (code < 0) return 0;
    if (code >= 100) return 1 + kAccOld + (code - 100);
    if (code < kAccOld) return 1 + code;
    return 1 + kAccOld + nr + (code - kAccOld);
}
inline juce::StringArray lyBaseNames()
{
    juce::StringArray b { "OFF" }; const auto& A = patternNames (ACCORDI); const auto& R = patternNames (RITMICA);
    for (int i = 0; i < kAccOld; ++i) b.add ("ACCORDI " + A[i]);
    for (auto& n : R) b.add ("RITMICA " + n);
    for (int i = kAccOld; i < A.size(); ++i) b.add ("ACCORDI " + A[i]);
    return b;
}
}
