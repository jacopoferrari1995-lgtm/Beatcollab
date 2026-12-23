#pragma once
// FRASI scritte per Guitar, Bass e Piano: arpeggi e linee di due battute, hook di melodia. Sono materiale musicale, non regole: il generatore le mette
// sugli accordi del giro, le ripete, e cambia solo la risposta e la chiusura.
#include <vector>
#include <cstdlib>

namespace gtr
{
// Frase d'arpeggio: due battute (a | b), 16 o 12 passi l'una, note separate da spazi, "." = silenzio.
// Sinistra: B basso, A quinta, O ottava, T decima. Destra: 1 nota alta, 2 3 4 scendendo, U ottava sopra,
// n = grado sopra la nota alta (la tensione), l = grado sotto. Piu' lettere insieme = suonate insieme.
struct PFrase { const char* name; const char* a; const char* b; const char* note; };
constexpr int kFrasi = 16;
inline const PFrase& fraseOf (int i)
{
    static const PFrase F[kFrasi] = {
        { "NOTTURNO",     "B . A . O . T . 1 . T . O . A .",   "B . A . O . T . n . 1 . T . A .",   "ottavi larghi della sinistra, la nota alta canta sul tre" },
        { "TRAP SOSPESO", "B1 . . 3 . . 2 . 1 . . 3 . . 2 .",  "B1 . . 3 . . 2 . n . . 1 . . 2 .",  "3+3+2, la nota alta si appoggia e risolve" },
        { "PIOGGIA",      "B1 2 3 . 1 2 3 . U . 1 . 2 . 3 .",  "B1 2 3 . 1 2 3 . n . 1 . . . . .",  "piccole cascate, poi respira" },
        { "SOSPESO",      "B . 3 . n . 1 . 2 . 3 . 1 . . .",   "B . 3 . n . 1 . 2 . . . l . 1 .",   "ottavi: la tensione sul due si scioglie subito" },
        { "CARILLON",     "B1 . U . 2 . U . 1 . U . 3 . U .",  "B1 . U . 2 . U . n . 1 . . . . .",  "l'ottava alta che gira, come un carillon" },
        { "EMO",          "B . 3 2 1 . 2 . 3 . 2 1 n . 1 .",   "B . 3 2 1 . 2 . 3 . . . 2 . . .",   "gruppetti di sedicesimi che arrivano sulla nota alta" },
        { "DRILL",        "B1 . . 1 . . 2 . . 2 . . 3 . 2 .",  "B1 . . 1 . . n . . 1 . . 2 . . .",  "3+3+3+3+2+2 sulle note ribattute" },
        { "SEI OTTAVI",   "B 3 2 1 2 3 A 3 2 1 2 3",           "B 3 2 1 n 1 A 3 2 1 . .",           "terzine che ondeggiano" },
        { "MINIMALE",     "B1 3 2 3 1 3 2 3 n 3 2 3 1 3 2 3",  "B1 3 2 3 1 3 2 3 l 3 2 3 1 3 2 3",  "sedicesimi continui, si muove solo la nota alta" },
        { "R&B",          "B . . 23 . . 1 . . 23 . n 1 . . .", "B . . 23 . . 1 . . . 23 . . . l 1", "bicordi in levare e nota alta che risponde" },
        { "GOSPEL 6/8",   "B 3 2 1 . 2 A 3 2 n 1 2",           "B 3 2 1 . 2 A . 23 1 . .",          "dondola in sei con l'appoggio alto" },
        { "LO-FI",        "B . . . 23 . 1 . . . A . 23 . n 1", "B . . . 23 . 1 . . . . . 2 . 3 .",  "rado, bicordi pigri e una nota che cade" },
        { "ROTOLO",       "B1 . 2 3 . 1 . 2 . 3 1 . 2 . 3 .",  "B1 . 2 3 . 1 . 2 . n 1 . . . . .",  "le tre note girano fuori quadro e tornano" },
        { "SALITA",       "B A O T 3 2 1 . . . . . n . 1 .",   "B A O T 3 2 1 . . . . . . . . .",   "una corsa sola dal basso all'alto, poi si ascolta" },
        { "ONDE",         "B A 3 2 1 2 3 A B A 3 2 n 1 2 3",   "B A 3 2 1 2 3 A B A 3 2 1 . . .",   "sedicesimi larghi, sale e scende" },
        { "CONTROCANTO",  "B23 . . . 1 . . . n . . . 1 . 2 .", "B23 . . . 1 . . . l . . . 1 . . .", "accordo fermo sotto, la voce alta si muove a quarti" } };
    return F[i < 0 ? 0 : i >= kFrasi ? kFrasi - 1 : i];
}

// Hook: motivo di due battute. pos/durata in battiti, grado = passi di scala dalla nota di partenza.
struct PHook { const char* name; const char* seq; };
constexpr int kHooks = 14;
inline const PHook& hookOf (int i)
{
    static const PHook H[kHooks] = {
        { "CANTO",     "0/1.5/0 1.5/.5/1 2/1/2 3/1/1 4/1.5/0 5.5/.5/-1 6/2/0" },
        { "DOMANDA",   ".5/.5/0 1/.5/1 1.5/1/2 2.5/.5/1 3/1/0 4.5/.5/0 5/.5/1 5.5/2/-1" },
        { "TRAP",      "0/.75/0 .75/.75/0 1.5/.5/2 2/1.5/1 3.5/.5/0 4/.75/0 4.75/.75/0 5.5/.5/-1 6/1.75/-2" },
        { "SOSPIRO",   "0/3/2 3/.5/1 3.5/.5/0 4/3/1" },
        { "RIBATTUTA", "0/.5/0 .5/.5/0 1/.5/0 1.5/1/2 2.5/.5/1 3/1/0 4/.5/0 4.5/.5/0 5/.5/0 5.5/2/-1" },
        { "SALTO",     "0/.5/0 .5/1.5/4 2/.5/3 2.5/1.5/2 4/.5/0 4.5/1.5/3 6/1.75/1" },
        { "DRILL",     "0/.75/0 .75/.75/1 1.5/.5/0 2/.75/-1 2.75/.75/0 3.5/.5/1 4/.75/0 4.75/.75/1 5.5/.5/0 6/1.5/-1" },
        { "R&B",       ".75/.25/0 1/.5/2 1.5/.25/1 1.75/1.25/0 3.25/.25/-1 3.5/.5/0 4.75/.25/0 5/.5/2 5.5/.25/3 5.75/1.75/1" },
        { "NINNA",     "0/1/0 1/1/2 2/2/1 4/1/0 5/1/2 6/2/-1" },
        { "DISCESA",   "0/1/4 1/1/3 2/1/2 3/1/1 4/3/0" },
        { "SALITA",    "0/.5/-2 .5/.5/-1 1/1/0 2/.5/-1 2.5/.5/0 3/1/1 4/.5/0 4.5/.5/1 5/2.5/2" },
        { "ECO",       "1/.5/0 1.5/.5/1 2/1/0 5/.5/0 5.5/.5/1 6/1.5/2" },
        { "PLUGG",     "0/.5/2 .5/.5/0 1/.5/1 1.5/.5/0 2/.5/2 2.5/1/4 4/.5/2 4.5/.5/0 5/.5/1 5.5/2/0" },
        { "GOSPEL",    "0/.5/0 .5/.5/1 1/.5/2 1.5/1.5/4 3/.5/2 3.5/.5/1 4/2.5/0 7/.5/-1 7.5/.5/0" } };
    return H[i < 0 ? 0 : i >= kHooks ? kHooks - 1 : i];
}
struct HNote { double pos, len; int st; };
inline std::vector<HNote> parseHook (const char* s)
{
    std::vector<HNote> v; char* e = nullptr;
    while (*s) { HNote h; h.pos = std::strtod (s, &e); s = e + 1; h.len = std::strtod (s, &e); s = e + 1; h.st = (int) std::strtol (s, &e, 10); s = e; while (*s == ' ') ++s; v.push_back (h); }
    return v;
}

// arpeggi di chitarra: 1 = corda acuta dell'accordo, 2 3 4 scendendo, B basso, A basso alternato, n / l = grado sopra / sotto sulla corda acuta
constexpr int kGFrasi = 12;
inline const PFrase& gfraseOf (int i)
{
    static const PFrase F[kGFrasi] = {
        { "BALLATA A DITA",  "B . 3 . 2 . 1 . 2 . 3 . 2 . 1 .",       "B . 3 . 2 . 1 . n . 1 . 2 . 3 .",       "ottavi a dita, la corda acuta risponde" },
        { "TRAP SOSPESA",    "B1 . . 3 . . 2 . 1 . . 3 . . 2 .",      "B1 . . 3 . . 2 . n . . 1 . . 2 .",      "3+3+2 con l'appoggio che risolve" },
        { "TRAVIS",          "B1 . 2 . A . 1 . B . 2 . A 1 . .",      "B . 2 1 A . 2 . B . 1 . A . 2 .",       "pollice alternato fisso, le acute sincopate" },
        { "DUE CORDE",       "B . 12 . . 12 . . A . 12 . . . 1 .",    "B . 12 . . 12 . . A . n . 1 . . .",     "bicordi in levare" },
        { "MIDWEST",         "B . 3 2 1 . 2 . 3 . 2 1 n . 1 .",       "B . 3 2 1 . 2 . 3 . . . 2 . l .",       "gruppetti che arrivano sulla corda acuta" },
        { "DRILL",           "B1 . . 1 . . 2 . . 2 . . 3 . 2 .",      "B1 . . 1 . . n . . 1 . . 2 . . .",      "ribattute 3+3+3+3+2+2" },
        { "SEI OTTAVI",      "B 3 2 1 2 3 A 3 2 1 2 3",               "B 3 2 1 n 1 A 3 2 1 . .",               "terzine che ondeggiano" },
        { "PEDALE CHE CANTA","B1 3 2 3 1 3 2 3 n 3 2 3 1 3 2 3",      "B1 3 2 3 1 3 2 3 l 3 2 3 1 . . .",      "sedicesimi, si muove solo la corda acuta" },
        { "R&B",             "B . . 23 . . 1 . . 23 . n 1 . . .",     "B . . 23 . . 1 . . . 23 . . . l 1",     "bicordi e risposta con hammer-on" },
        { "LO-FI",           "B . . . 23 . 1 . . . A . 23 . n 1",     "B . . . 23 . 1 . . . . . 2 . 3 .",      "rado e pigro" },
        { "SALITA E SILENZIO","B A 3 2 1 . . . . . n . 1 . . .",      "B A 3 2 1 . . . . . . . . . . .",       "una passata sola, poi si ascolta" },
        { "HIGHLIFE",        "B . 1 2 . 1 . 2 1 . 2 . A . 1 2",       "B . 1 2 . 1 . 2 n . 1 . 2 . 3 .",       "le due acute che si rincorrono" } };
    return F[i < 0 ? 0 : i >= kGFrasi ? kGFrasi - 1 : i];
}
// linee di basso: stessi token delle figure (R 5 3 7 2 8 L ^, ~ = glide), x = nota morta
constexpr int kBFrasi = 14;
inline const PFrase& bfraseOf (int i)
{
    static const PFrase F[kBFrasi] = {
        { "TRAP RISPOSTA", "R . . . . . . R . . R . . . . .", "R . . . . . . R . . R . ~8 . R .", "lunga, richiamo sul tre, scivolata nella risposta" },
        { "TRAP SOSPESA",  "R . . . . . R . . . . R . . . .", "R . . . . . R . . . 5 . . . ^ .", "colpi in levare e passaggio all'accordo dopo" },
        { "DRILL SCIVOLO", "R . . R . . . ~8 . . R . ~5 . . .", "R . . R . . . ~8 . . ~R . . . ^ .", "sale di ottava scivolando e torna" },
        { "BOOM BAP",      "R . . . . . R R . . 5 . . . . .", "R . . . . . R R . . 8 . 7 . 5 .", "sotto la cassa, poi scende" },
        { "R&B CANTATA",   "R . . . . . 5 . 8 . . 7 . . 5 .", "R . . . . . 2 3 . . 5 . . . ^ .", "quinta, ottava, settima: una melodia" },
        { "NEO SOUL",      "R . . x R . . 8 . . 7 . 5 . x .", "R . . x R . . 3 . . 5 . . 7 8 ^", "note morte e settime" },
        { "FUNK",          "R . x 8 . R x . R . 7 8 . x 5 .", "R . x 8 . R x . 5 . 7 . 8 . ^ ^", "ottave e ghost" },
        { "MOTOWN",        "R . . R . 3 . 5 . . 5 . 3 . 2 .", "R . . R . 3 . 5 . 8 . 7 . 5 . ^", "sale e scende l'accordo cantando" },
        { "POP LEGATA",    "R . . . . . R . R . . . 5 . . .", "R . . . . . R . R . 2 . 3 . ^ .", "semplice, porta sempre all'accordo dopo" },
        { "GOSPEL",        "R . . R . . 5 . 8 . 7 . 5 . 3 2", "R . . R . . 5 . 8 . 5 . 3 . 2 ^", "corse che scendono per grado" },
        { "REGGAETON",     "R . . . R . . R . . . . R . . 5", "R . . . R . . R . . 8 . R . . ^", "sul dembow" },
        { "AFRO",          "R . . 5 . . 8 . . . 5 . R . . .", "R . . 5 . . 8 . . . 7 . 5 . ^ .", "incrocio di tre sull'accordo" },
        { "HOUSE",         "R . R . . . 8 . R . R . . 5 8 .", "R . R . . . 8 . R . 3 . 5 . ^ .", "corta, ottava in levare" },
        { "LO-FI",         "R . . . . . . . 5 . . . . . 3 .", "R . . . . . . . 8 . . 7 . . ^ .", "pochissime note, tenute" } };
    return F[i < 0 ? 0 : i >= kBFrasi ? kBFrasi - 1 : i];
}
}
