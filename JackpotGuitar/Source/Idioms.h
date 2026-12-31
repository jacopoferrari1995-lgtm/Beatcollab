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
// RADE e RICAMI, uguali per Guitar e Piano: poche note, per lasciare posto alla voce o a un altro strumento. "-" all'inizio = libera: non mette
// il basso a ogni accordo (lo tiene qualcun altro). 32 passi = biscrome.
constexpr int kRade = 14;
inline const PFrase& radaOf (int i)
{
    static const PFrase F[kRade] = {
        { "GOCCE",             "B . . . . . 1 . . . . . . . . .", "B . . . . . . . . . 2 . 1 . . .", "rada: una nota ogni tanto" },
        { "DUE TOCCHI",        "B23 . . . . . . . . . 1 . . . . .", "B23 . . . . . . . . . . . . . . .", "rada: un colpo e una risposta" },
        { "SOLO IN CODA",      "B . . . . . . . . . . . . . . .", "B . . . . . . . . . 3 2 1 . n 1", "rada: tace, poi una frase in fondo" },
        { "SOPRA IL VUOTO",    "- . . . 1 . . . . . . 2 . . . .", "- . . . 1 . . n . . . 1 . . . .", "rada, senza basso: solo la nota alta" },
        { "ECO LONTANA",       "- . . . . . 12 . . . . . . . 12 .", "- . . . . . 12 . . . . . . . . .", "rada, senza basso: bicordi in levare" },
        { "SOLO LEVARE",       "- . 123 . . . . . . . 123 . . . . .", "- . 123 . . . . . . . . . . . . .", "rada, senza basso: l'accordo solo in levare" },
        { "RICAMO ALTO",       "- . . . . . . . . . 1 n 1 . 2 .", "- . . . . . . . n 1 2 . 3 . . .", "ricamo: un gruppetto a fine battuta" },
        { "RICAMO IN TERZINE", "- . . . . . . . . 1 n 1", "- . . . . . n 1 2 3 . .", "ricamo: terzine in fondo" },
        { "MERLETTO",          "B . . . . . . . . . . . . . . . . . . . 1 n 1 . 2 . . . 3 . . .", "B . . . . . . . . . . . n 1 2 . 3 . . . . . . . . . . . . . . .", "ricamo: biscrome sottili, poi si ferma" },
        { "RISPOSTA",          "B1 . . . . . . . . . . . . . . .", "- . . . 3 . 2 . 1 . n 1 . . 2 .", "ricamo: una battuta tace, l'altra risponde" },
        { "ACCIACCATURE",      "B1 . . . . . . . . . . . n 1 . . . . . . . . . . 2 . . . . . . .", "B . . . . . . . . . . . n 1 . . 2 . . . n 1 . . . . . . . . . .", "ricamo: la nota alta con l'appoggio veloce" },
        { "BICORDI CHE SCENDONO", "- . . . . . . . 12 . 23 . 34 . . .", "- . . . . . . . 23 . . . 12 . . .", "ricamo: due voci che scendono in fondo" },
        { "PEDALE E RICAMO",   "B . . . A . . . . . 1 2 1 . n 1", "B . . . A . . . . . . . 3 2 1 .", "ricamo: il basso tiene, le dita rispondono" },
        { "CAMPANELLA",        "- . . . U . . . . . U . 1 . . .", "- . . . U . . . . . . . 2 . . .", "ricamo: l'ottava alta, come una campanella" } };
    return F[i < 0 ? 0 : i >= kRade ? kRade - 1 : i];
}
// FRASI SCURE (guitar e piano): si appoggiano sul semitono della scala, con il buio intorno
constexpr int kScure = 9;
inline const PFrase& scuraOf (int i)
{
    static const PFrase F[kScure] = {
        { "LAMA", "B1 . . n . . 1 . . . 3 . 2 . . .", "B1 . . n . . 1 . . . l . 1 . . .", "scura: la nota alta si taglia col grado vicino" },
        { "RAGNATELA", "B . 3 . 1 . . n 1 . . 3 . . 2 .", "B . 3 . 1 . . n 1 . . . . . . .", "scura: tesse intorno a una nota, poi si ferma" },
        { "SINGHIOZZO", "B1 . . 1 . . n . 1 . . . . . 3 2", "B1 . . 1 . . n . 1 . . . . . . .", "scura: ribatte e inciampa" },
        { "PASSI", "B . . . 3 . . . 2 . . . l . 1 .", "B . . . 3 . . . 2 . . . . . . .", "scura: quarti lenti, come passi in corridoio" },
        { "BUIO E CAMPANA", "B . . . . . U . . . 1 . . . n .", "B . . . . . U . . . 1 . . . . .", "scura: basso fermo e una campana lontana" },
        { "ARTIGLIO", "B . 3 2 1 . . n . . 1 . . . . .", "B . 3 2 1 . . l . . 1 . . . 2 .", "scura: graffia verso l'alto e resta li'" },
        { "CASSETTA", "B1 . 1 . . . n . 1 . . . 3 . 2 .", "B1 . 1 . . . n . 1 . . 3 . . . .", "scura: riff da nastro di Memphis" },
        { "SOTTOPASSO", "B . . A . . B . . . 3 . A . . .", "B . . A . . B . . . 1 . n . 1 .", "scura: tutta in basso, la melodia arriva dopo" },
        { "SOPRAELEVATA", "B1 . . 2 . . 1 . . n . . 1 . . 3", "B1 . . 2 . . 1 . . . . . n . 1 .", "scura: tre su quattro, Philly" } };
    return F[i < 0 ? 0 : i >= kScure ? kScure - 1 : i];
}
inline bool libera (const PFrase& f) { return f.a[0] == '-' || f.b[0] == '-'; }
constexpr int kFrasi0 = 16, kFrasi = kFrasi0 + kRade + kScure;
inline const PFrase& fraseOf (int i)
{
    if (i >= kFrasi0 + kRade) return scuraOf (i - kFrasi0 - kRade);
    if (i >= kFrasi0) return radaOf (i - kFrasi0);
    static const PFrase F[kFrasi0] = {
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
    return F[i < 0 ? 0 : i];
}

// Hook: motivo di due battute. pos/durata in battiti, grado = passi di scala dalla nota di partenza.
struct PHook { const char* name; const char* seq; };
constexpr int kHooks0 = 14, kHScuri = 22, kHooks = 30;   // dal 14 in poi: radi (14..17), ricami (18..21), scuri (22..29)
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
        { "GOSPEL",    "0/.5/0 .5/.5/1 1/.5/2 1.5/1.5/4 3/.5/2 3.5/.5/1 4/2.5/0 7/.5/-1 7.5/.5/0" },
        { "GOCCE",     "1.5/2/2 6.5/1.5/1" },
        { "UNA FRASE", "4.5/.5/0 5/.5/1 5.5/2.5/2" },
        { "DUE NOTE",  "0/.5/0 .5/3/2 4.5/.5/1 5/2.5/0" },
        { "LONTANO",   "2/2/4 6/2/2" },
        { "RICAMO",    "2.5/.25/1 2.75/.25/2 3/1/1 6.5/.25/2 6.75/.25/1 7/1/0" },
        { "FILIGRANA", "0/1.5/2 3/.25/2 3.25/.25/3 3.5/.25/2 3.75/1.25/1 7/.25/1 7.25/.25/2 7.5/.5/1" },
        { "CADENZA",   "5/.25/4 5.25/.25/3 5.5/.25/2 5.75/.25/1 6/1.5/0" },
        { "TRILLO",    "1/.25/0 1.25/.25/1 1.5/.25/0 1.75/1.5/2 5/.25/2 5.25/.25/3 5.5/.25/2 5.75/1.75/0" },
        { "LAMA", "0/1.5/0 1.5/.5/1 2/1.5/0 3.5/.5/-2 4/1.5/0 5.5/.5/1 6/2/-1" },
        { "SINGHIOZZO", "0/.5/0 .75/.5/0 1.5/1/1 2.75/.25/0 3/1/-1 4/.5/0 4.75/.5/0 5.5/2/1" },
        { "SOTTO PELLE", "0/2.5/2 2.5/.5/1 3/1/0 4/2.5/1 6.5/.5/0 7/1/-1" },
        { "LAMENTO", "0/3/4 3/1/3 4/1.5/1 5.5/.5/0 6/2/1" },
        { "SOPRAELEVATA", "0/.75/0 .75/.75/1 1.5/.5/0 2.25/.75/-1 3/.5/0 3.5/.5/1 4.75/.75/0 5.5/.5/-1 6/1.5/0" },
        { "CASSETTA", "0/.5/0 .5/.5/0 1.5/.5/1 2/.5/0 3/.5/-2 3.5/.5/-1 4/.5/0 4.5/.5/0 5.5/.5/1 6/1.5/0" },
        { "BISBIGLIO", ".5/.25/1 .75/1.25/0 2.5/.5/-1 3/.75/0 4.5/.25/1 4.75/1.25/0 6.5/1/-2" },
        { "ALLARME", "0/1/4 1/1/5 2/1/4 3/1/1 4/1/4 5/1/5 6/2/0" } };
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
constexpr int kGFrasi0 = 12, kGFrasi = kGFrasi0 + kRade + kScure;
inline const PFrase& gfraseOf (int i)
{
    if (i >= kGFrasi0 + kRade) return scuraOf (i - kGFrasi0 - kRade);
    if (i >= kGFrasi0) return radaOf (i - kGFrasi0);
    static const PFrase F[kGFrasi0] = {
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
    return F[i < 0 ? 0 : i];
}
// linee di basso: stessi token delle figure (R 5 3 7 2 8 L ^, ~ = glide), x = nota morta, N = la fondamentale dell'accordo che arriva, suonata
// prima e tenuta sopra la stanghetta
constexpr int kBFrasi0 = 14, kBRade = 29, kBScure = 40, kBFrasi = 46;   // da kBRade in poi: rade e ricami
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
        { "LO-FI",         "R . . . . . . . 5 . . . . . 3 .", "R . . . . . . . 8 . . 7 . . ^ .", "pochissime note, tenute" },
        { "ROCK",          "R . R . R . R . R . R . R . R .", "R . R . R . R . R . 5 . 7 . ^ .", "ottavi dritti, porta all'accordo dopo" },
        { "TUMBAO",        "R . . . . . 5 . . . . . N . . .", ". . . . . . 5 . . . 8 . N . . .", "arriva sempre prima dell'uno" },
        { "2-STEP",        "R . . . . . R . . . 5 . . . . 8", "R . . . . . R . . . 5 . . 7 . ^", "a singhiozzo fra le casse" },
        { "LOG DRUM",      "R . . R . . 5 . . . R . . 8 . .", "R . . R . . 5 . . . 8 . ~5 . R .", "log drum con la caduta" },
        { "PHONK",         "R . R . . . R . . R . . 8 . . .", "R . R . . . R . . R . . 5 . 7 8", "picchia e risale" },
        { "PLUGG",         "R . . . . . . 5 . . 8 . . . . .", "R . . . . . . 5 . . 8 . 7 . ^ .", "salti morbidi, quinta e ottava" },
        { "RAGE",          "R . . R . . R . R . . R . . 8 .", "R . . R . . R . 8 . ~R . . . ^ .", "tre su quattro, spinge" },
        { "HYPER",         "R . 8 . R . 8 . R . 8 . 5 . 8 .", "R . 8 . R . 8 . 7 . 8 . 5 . ^ .", "ottave senza sosta" },
        { "SHOEGAZE",      "R . . . R . . . R . . . R . . .", "R . . . R . . . 5 . . . ^ . . .", "quarti larghi" },
        { "MIDWEST",       "R . . 5 . 8 . . 7 . 5 . 3 . . .", "R . . 5 . 8 . . 2 . 3 . 5 . ^ .", "canta contro la chitarra" },
        { "PEDALE",        "R . . . . . . . . . . . . . . .", "L . . . . . . . R . . . . . ^ .", "una nota ferma, l'ottava sotto" },
        { "WALKING JAZZ",  "R . . . 3 . . . 5 . . . 7 . . .", "8 . . . 7 . . . 5 . . . ^ . . .", "sale una battuta, scende l'altra" },
        { "DUB",           "R . . . . . R . 5 . . 3 . . . .", "R . . . . . R . 5 . . 3 . R . .", "rotondo, dietro il battito" },
        { "FOLK",          "R . . . . . . . 5 . . . . . . .", "R . . . . . . . 5 . . . 3 . ^ .", "radice e quinta, con il passaggio" },
        { "BOSSA",         "R . . . . . 5 . 5 . . . . . N .", "R . . . . . 5 . 5 . . . 3 . N .", "radice e quinta, l'accordo dopo in anticipo" },
        { "UNA E BASTA",   "R . . . . . . . . . . . . . . .", "R . . . . . . . . . . . . . . .", "rada: la nota dell'accordo, tenuta" },
        { "RESPIRO",       "R . . . . . . . . . . . . . . .", "R . . . . . . . . . . . 5 . . .", "rada: tiene, poi un cenno" },
        { "DUE COLPI",     "R . . . . . . . . . R . . . . .", "R . . . . . . . . . . . . . ^ .", "rada: un colpo e un richiamo" },
        { "CENNO IN LEVARE", "R . . . . . . . . . . . . . 5 .", "R . . . . . 8 . . . . . . . . .", "rada: una nota in levare e basta" },
        { "SOTTO ZERO",    "L . . . . . . . . . . . . . . .", "L . . . . . . . . . . . R . . .", "rada: l'ottava piu' bassa" },
        { "CODA IN ALTO",  "R . . . . . . . . . . . . . . .", "R . . . . . . . . . 8 7 5 . 3 ^", "ricamo: tiene, poi una discesa in alto" },
        { "RISPOSTA ALTA", "R . . . . . . . . . . 8 . 7 8 .", "R . . . . . . . . . . 5 . 3 ^ .", "ricamo: risponde nell'ottava sopra" },
        { "GHOST FINI",    "R . . . . . x . . x . . 8 . x 7", "R . . . . . x . . . 5 x 3 . ^ .", "ricamo: note morte e punte" },
        { "SCIVOLI",       "R . . . . . . . . . ~8 . . ~7 . .", "R . . . . . . . . . ~5 . ~3 . ^ .", "ricamo: scivola su e giu' in coda" },
        { "DOPPIA OTTAVA", "R . . 8 . . . . . . . . . 5 8 .", "R . . 8 . . . . . . 7 . 5 . ^ .", "ricamo: l'ottava subito dopo la fondamentale" },
        { "CANTO BASSO",   "R . . . . . . . 5 . 7 8 . . . .", "R . . . . . . . 8 . 7 5 3 . ^ .", "ricamo: mezza battuta di melodia" },
        { "SOTTERRANEO", "R . . . . . . . . . R . . . ^ .", "R . . . . . . . . ~8 . . ~R . . .", "scura: tiene, e ogni due battute si alza e ricade" },
        { "DRILL NERO", "R . . R . . . . . . ~8 . . ~5 . .", "R . . R . . . . . . R . ~8 . ^ .", "scura: due colpi e una scivolata lunga" },
        { "SOPRAELEVATA", "R . . . R . . R . . . . R . ~8 .", "R . . . R . . R . . 5 . . . ^ .", "scura: 808 Philly, corre sotto la cassa" },
        { "BOOM BAP NERO", "R . . . . . . R . . R . . . L .", "R . . . . . . R . . 3 . 2 . ^ .", "scura: dietro la cassa, scende di ottava" },
        { "CASSETTA", "R . . R . . R . . . . . 8 . R .", "R . . R . . R . . . 5 . . . ^ .", "scura: 808 da nastro di Memphis" },
        { "AGGUATO", "R . . . . . . . . . . . . . ~8 ~R", "R . . . . . . . . . . . 5 . ^ .", "scura: silenzio, poi un morso in coda" } };
    return F[i < 0 ? 0 : i >= kBFrasi ? kBFrasi - 1 : i];
}
}
