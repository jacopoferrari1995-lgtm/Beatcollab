#pragma once
// PEZZI PER MOOD: lo stesso pezzo (stesso giro, stessa tonalita') esiste in Guitar, Bass e Piano con lo stesso nome.
// Caricando "TRISTE | Pioggia sul vetro" nei tre plugin le parti stanno insieme.
// giro: grado 1-7, x davanti = accordo in prestito, lettera = colore, :durata in battiti (senza = una battuta)
//   t triade  s settima  n nona  a add9  d sus2  q sus4  v sesta  w 7sus4  u undicesima  z 6/9
// Guitar: A accordi, R ritmica, F frase d'arpeggio, L lead + numero, poi suono (n nylon, a acustica, p pulita, c crunch) e voicing (o b t w j)
// Bass: 8 (808), B basso, S synth + stile. Piano: A accordi, F arpeggio, D due mani, M melodia, C composizione + stile, poi suono. In coda parametro=valore (Guitar: strum, density; Piano: rit, lh, voicing, octave, roll)
#include "GtrGen.h"
#include "GiroTl.h"

namespace gtr
{
struct MoodSong { const char* name; const char* note; int key, scale, genre, mood; float swing; int bpm; const char* giro; const char* g; const char* b; const char* p; };
inline const std::vector<MoodSong>& moodSongs()
{
    static const std::vector<MoodSong> S {
        { "SCURO | Cantina", "Passi in corridoio, il quinto maggiore dura mezza battuta e chiude la porta. Do# minore, intorno ai 140.", 1, MINORE, TRAP, TESO, 0.0f, 140, "1t:6 6s:2 1t:6 x5t:2", "F29 n", "8 r40", "M21 g lh=1" },
        { "SCURO | Obitorio", "Frigia: il semitono sopra la tonica gela tutto. Mi frigio, intorno ai 130.", 4, FRIGIA, PHONK, NOTTURNO, 0.0f, 130, "1t:6 2t:2 1t 7t", "F10 p", "8 12", "F12 v" },
        { "SCURO | Veleno", "Armonica minore, note ribattute. Fa# minore armonica, intorno ai 142.", 6, ARMONICA, DRILL, TESO, 0.0f, 142, "1t 4t 6t 5s", "F5 n", "8 13", "M7 v lh=1" },
        { "SCURO | Tombino", "Il secondo grado abbassato arriva una volta sola. Re minore, intorno ai 128.", 2, MINORE, PHONK, TESO, 0.0f, 128, "1t:8 x2t 1t", "R5 c w", "8 9", "A0 l" },
        { "SCURO | Nebbia nera", "Note lunghe e basse, tanto vuoto. Do minore, intorno ai 75.", 0, MINORE, CINEMA, NOTTURNO, 0.0f, 75, "1a 6s 4a x5t", "A8 p", "S r24", "C6 f rit=3" },
        { "SCURO | Eclissi", "Un lamento lungo sopra il sesto grado, la dominante arriva tardi. Lab minore armonica, intorno ai 136.", 8, ARMONICA, TRAP, MALINCONICO, 0.0f, 136, "1t:6 4t:2 6s:4 5t:4", "L17 n", "8 r14", "F30 g" },
        { "TRISTE | Pioggia sul vetro", "Piccole cascate sopra un giro che non si risolve. La minore, intorno ai 140.", 9, MINORE, TRAP, MALINCONICO, 0.0f, 140, "1a 6s 3a 7t", "F1 n", "8 11", "F5 f" },
        { "TRISTE | Ultima chiamata", "Sale due volte e poi resta ferma. Mi minore, intorno ai 150.", 4, MINORE, EMO, MALINCONICO, 0.0f, 150, "6s 7t 1a:8", "F4 a", "8 4", "C8 v" },
        { "TRISTE | Stanza vuota", "Ballata: la melodia scende per grado. Re minore, intorno ai 72.", 2, MINORE, POP, MALINCONICO, 0.0f, 72, "1t 5s 6s 4s", "F0 a", "B 19", "C0 f rit=9" },
        { "TRISTE | Lettera", "In maggiore ma parte dal sesto: triste senza essere cupa. Sol maggiore, intorno ai 76.", 7, MAGGIORE, POP, MALINCONICO, 0.0f, 76, "6a 4a 1a 5q:2 5t:2", "F10 a", "B 19", "D0 g" },
        { "TRISTE | Senza di te", "Il quarto grado che diventa minore: il punto in cui fa male. Fa maggiore, intorno ai 80.", 5, MAGGIORE, RNB, MALINCONICO, 0.15f, 80, "4s x4v 3s 6n", "A4 p j", "B 15", "C3 r" },
        { "TRISTE | Dicembre", "Sedicesimi fermi, si muove solo la nota alta. Si minore, intorno ai 70.", 11, MINORE, CINEMA, MALINCONICO, 0.0f, 70, "1a 3t 7t 4a:2 5s:2", "F7 p", "S r30", "F7 f" },
        { "MALINCONICO | Treno delle sei", "Due accordi dorici, uno sguardo dal finestrino. Re dorico, intorno ai 82.", 2, DORICA, LOFI, CALDO, 0.25f, 82, "1n:8 4n:8", "F9 p", "B 23", "C4 f" },
        { "MALINCONICO | Viale", "Quarte che scendono, basso sotto la cassa. Sol minore, intorno ai 88.", 7, MINORE, BOOMBAP, MALINCONICO, 0.25f, 88, "1n 4s 7s 3s", "A3 p j", "B 14", "C10 r rit=1" },
        { "MALINCONICO | Cartolina", "Settime maggiori e campanelle. Mib maggiore, intorno ai 145.", 3, MAGGIORE, PLUGG, SOGNANTE, 0.1f, 145, "1s 3s 6n 4s", "L11 p", "8 8", "F10 p" },
        { "MALINCONICO | Porto", "Travis picking e basso radice-quinta. Mi minore, intorno ai 92.", 4, MINORE, FOLK, MALINCONICO, 0.0f, 92, "1a 7t 6s 7t", "F2 a", "B 2", "D11 v" },
        { "MALINCONICO | Domenica sera", "Accordi pigri che scendono gradino per gradino. Do maggiore, intorno ai 78.", 0, MAGGIORE, LOFI, MALINCONICO, 0.3f, 78, "4s 3s 2s 6n", "A4 n j", "B 10", "A5 l" },
        { "MALINCONICO | Fari spenti", "Comincia dal sesto grado: sembra gia' a meta' della storia. Fa# minore, intorno ai 142.", 6, MINORE, TRAP, MALINCONICO, 0.0f, 142, "6s 1a 7t 4a", "F3 n", "8 12", "M11 g" },
        { "SOGNANTE | Nuvole", "Una corsa verso l'alto, poi si ascolta. Fa maggiore, intorno ai 84.", 5, MAGGIORE, SHOEGAZE, SOGNANTE, 0.0f, 84, "1s:8 4s:8", "A8 p", "S r39", "F14 f" },
        { "SOGNANTE | Aquilone", "None aperte e gruppetti che arrivano sulla nota alta. Mi maggiore, intorno ai 96.", 4, MAGGIORE, MIDWEST, APERTO, 0.0f, 96, "4n 1a 3s 5w", "F4 p", "B 18", "F1 g" },
        { "SOGNANTE | Vetro soffiato", "Il plugg piu' morbido. Do# maggiore, intorno ai 150.", 1, MAGGIORE, PLUGG, SOGNANTE, 0.0f, 150, "4s 5v 3s 6n", "F7 p", "8 12", "C7 p" },
        { "SOGNANTE | Sott'acqua", "None lente e un quarto minore appena prima di ricominciare. Lab maggiore, intorno ai 74.", 8, MAGGIORE, RNB, SOGNANTE, 0.1f, 74, "1n:8 4s x4v", "F8 p", "B 16", "A3 r" },
        { "SOGNANTE | Lucciole", "Misolidia: chiara ma sospesa. La misolidio, intorno ai 80.", 9, MISOLIDIA, CINEMA, SOGNANTE, 0.0f, 80, "1d:8 7a 4a", "F0 n", "S r33", "F10 c" },
        { "SOGNANTE | Cotone", "Un'eco di tre note su accordi di nona. Sib maggiore, intorno ai 76.", 10, MAGGIORE, LOFI, SOGNANTE, 0.25f, 76, "2n 5w 1n 6n", "A4 p j", "B 23", "C4 r rit=11" },
        { "JAZZ | Fumo blu", "Due - cinque - uno con il basso che cammina. Mib maggiore, intorno ai 86.", 3, MAGGIORE, BOOMBAP, CALDO, 0.3f, 86, "2n 5w:2 5n:2 1n 6n", "A3 p j", "B 4", "C10 r" },
        { "JAZZ | Club sotterraneo", "Due - cinque minore, mani separate da pianista. Do minore, intorno ai 92.", 0, MINORE, NEOSOUL, NOTTURNO, 0.3f, 92, "1n 4n 2s x5s", "A2 p j", "B 4", "D9 v" },
        { "JAZZ | Contrabbando", "Modale: undicesime e accordi per quarte. La dorico, intorno ai 90.", 9, DORICA, BOOMBAP, CALDO, 0.25f, 90, "1u:6 2s:2 1u:6 4n:2", "L4 p", "B 14", "A14 v" },
        { "JAZZ | Ore piccole", "Il giro da fine serata, tutto in settime e none. Fa maggiore, intorno ai 80.", 5, MAGGIORE, LOFI, NOTTURNO, 0.3f, 80, "3s 6n 2n 5n", "F9 n j", "B 4", "C4 r rit=7" },
        { "JAZZ | Cravatta slacciata", "Stride leggero, accordi di sesta e nona. Sib maggiore, intorno ai 94.", 10, MAGGIORE, BOOMBAP, CALDO, 0.35f, 94, "1z 6s 2n 5w", "A2 p j", "B 4", "D3 v rit=4" },
        { "JAZZ | Modale", "Un accordo fermo e due passaggi rapidi. Sol dorico, intorno ai 98.", 7, DORICA, NEOSOUL, IPNOTICO, 0.2f, 98, "1u:6 2s:2 1u:6 7s:2", "A3 p j", "B 16", "A14 r rit=12" },
        { "SOUL | Domenica in chiesa", "Accordi che corrono verso il quinto, ottave in sinistra. Lab maggiore, intorno ai 76.", 8, MAGGIORE, GOSPEL, CALDO, 0.15f, 76, "4s 3s:2 6s:2 2n 5w", "A3 p", "B 20", "D2 g" },
        { "SOUL | Velluto", "Si scende dal quarto al primo, liscio. Mib maggiore, intorno ai 84.", 3, MAGGIORE, NEOSOUL, CALDO, 0.2f, 84, "4n 3s 2n 1n", "A3 p j", "B 16", "A3 r" },
        { "SOUL | Vinile caldo", "Il quarto minore sulla fine, come nei campioni soul. Sib maggiore, intorno ai 88.", 10, MAGGIORE, BOOMBAP, CALDO, 0.3f, 88, "1s 3s 4s x4v", "F9 p", "B 14", "C10 w" },
        { "SOUL | Mani in alto", "Accordi da mezza battuta che salgono fino al sospeso. Fa maggiore, intorno ai 104.", 5, MAGGIORE, GOSPEL, ENERGICO, 0.1f, 104, "1a:2 1s:2 4z 2s:2 3s:2 4s:2 5w:2", "A5 p", "B 13", "C5 g" },
        { "SOUL | Pranzo in famiglia", "Settime di dominante e chitarra strappata. Do misolidio, intorno ai 100.", 0, MISOLIDIA, FUNK, CALDO, 0.15f, 100, "1s 4s 1s 7a:2 4s:2", "R4 p t", "B 17", "A2 w" },
        { "SOUL | Cuore grande", "Quarte che tornano a casa. Do# maggiore, intorno ai 82.", 1, MAGGIORE, RNB, CALDO, 0.15f, 82, "6n 2n 5w 1n", "F8 p", "B 15", "C3 r rit=13" },
        { "SENSUALE | Luci basse", "Lento, none scure. Sib minore, intorno ai 70.", 10, MINORE, RNB, NOTTURNO, 0.15f, 70, "1n 3s 4n x5s", "F8 p", "8 8", "A3 r" },
        { "SENSUALE | Seta", "La melodia entra in levare e scivola. Fa# maggiore, intorno ai 74.", 6, MAGGIORE, RNB, CALDO, 0.15f, 74, "4n 5v:2 3s:2 6n 1n", "A3 p j", "B 15", "M12 r" },
        { "SENSUALE | Attico", "Stab corti e tanto spazio per la voce. Do# minore, intorno ai 128.", 1, MINORE, RNB, NOTTURNO, 0.1f, 128, "6n 3s 1n:8", "L3 p", "8 11", "A2 r" },
        { "SENSUALE | Profumo", "Dorica, colpi leggeri in levare. Fa dorico, intorno ai 112.", 5, DORICA, AMAPIANO, CALDO, 0.15f, 112, "1n 4n 1n 7s", "R6 p t", "S 11", "A7 r" },
        { "SENSUALE | Rallenta", "Accordo fermo sotto, la voce alta si muove a quarti. Si maggiore, intorno ai 68.", 11, MAGGIORE, NEOSOUL, CALDO, 0.25f, 68, "2n 3s 4n 3s", "A4 p j", "B 16", "F15 r" },
        { "SENSUALE | Lenzuola", "Trap soul: parte dal quarto. Mib minore, intorno ai 132.", 3, MINORE, TRAP, NOTTURNO, 0.0f, 132, "4n 1n 6s 5s", "F3 n", "8 12", "C1 r rit=7" },
        { "ROMANTICO | Primo ballo", "La ballata da ballare stretti. Re maggiore, intorno ai 68.", 2, MAGGIORE, POP, APERTO, 0.0f, 68, "1t 3s 4a 5q:2 5t:2", "F0 a", "B 19", "C0 g" },
        { "ROMANTICO | Sotto il balcone", "Nylon e basso albertino. Sol maggiore, intorno ai 96.", 7, MAGGIORE, LATIN, CALDO, 0.0f, 96, "1t 6s 2s 5s", "L5 n", "B 2", "F3 v" },
        { "ROMANTICO | Promessa", "Otto battute senza ripetere il giro, la melodia salta e si posa. Do maggiore, intorno ai 72.", 0, MAGGIORE, CINEMA, EPICO, 0.0f, 72, "1a 5t 6s 4a 1a 4a 2s 5w:2 5t:2", "F7 a", "S r31", "C0 g rit=5" },
        { "ROMANTICO | Due tazze", "Ninna nanna a dita. Fa maggiore, intorno ai 100.", 5, MAGGIORE, FOLK, APERTO, 0.0f, 100, "1a 4a 1a 5t", "F2 a", "B 2", "C9 f" },
        { "ROMANTICO | Lungomare", "Quattro accordi che non vogliono finire. La maggiore, intorno ai 104.", 9, MAGGIORE, POP, APERTO, 0.0f, 104, "4s 5t 3s 6s", "R0 a", "B 18", "M10 g" },
        { "ROMANTICO | Per sempre", "Una nota interna che scende per tutto il giro. Mib maggiore, intorno ai 66.", 3, MAGGIORE, POP, MALINCONICO, 0.0f, 66, "1a 1s 4a x4v", "F10 n", "B 19", "D0 g" },
        { "NOSTALGICO | Estate 98", "Corde pulite e quarto grado che torna sempre. Mi maggiore, intorno ai 120.", 4, MAGGIORE, MIDWEST, APERTO, 0.0f, 120, "1a 4a 6s 4a", "F4 p", "B 0", "F1 v" },
        { "NOSTALGICO | Cassetta", "Nastro, soffio e settime maggiori. Do# maggiore, intorno ai 80.", 1, MAGGIORE, LOFI, MALINCONICO, 0.3f, 80, "1s 6n 4s 5w", "F9 n", "B 23", "A5 l" },
        { "NOSTALGICO | Cortile", "Scende fino a casa, note ribattute. Sol maggiore, intorno ai 90.", 7, MAGGIORE, BOOMBAP, CALDO, 0.25f, 90, "6s 5v 4s 1s", "A3 p j", "B 11", "C10 w rit=4" },
        { "NOSTALGICO | Rullino", "Onde di sedicesimi sfocate. La minore, intorno ai 108.", 9, MINORE, SHOEGAZE, SOGNANTE, 0.0f, 108, "3a 7t 1a 6s", "A8 p", "B 0", "F11 f" },
        { "NOSTALGICO | Sala giochi", "Riff veloce, colori accesi. Re maggiore, intorno ai 160.", 2, MAGGIORE, HYPERPOP, ENERGICO, 0.0f, 160, "1a 3t 4t x4t", "L7 p", "S 0", "M5 p" },
        { "NOSTALGICO | Vecchi amici", "Il settimo abbassato del rock di provincia. Sol misolidio, intorno ai 112.", 7, MISOLIDIA, ROCK, APERTO, 0.0f, 112, "1t 7t 4a 1t", "R0 a", "B 1", "D1 v" },
        { "NOTTURNO | Tangenziale", "Due accordi da due battute l'uno: strada vuota. Do# minore, intorno ai 138.", 1, MINORE, TRAP, NOTTURNO, 0.0f, 138, "1a:8 6s:8", "F10 p", "8 12", "F12 f" },
        { "NOTTURNO | Insonnia", "Tre note che girano in testa. Lab minore, intorno ai 66.", 8, MINORE, CINEMA, NOTTURNO, 0.0f, 66, "1a 4n 1a 5s", "A8 n", "S r29", "C6 f rit=8" },
        { "NOTTURNO | Taxi", "Gli accordi arrivano un ottavo prima. La dorico, intorno ai 132.", 9, DORICA, GARAGE, NOTTURNO, 0.2f, 132, "1n:3.5 4n:4.5 1n:3.5 7s:4.5", "A2 p t", "S 11", "A2 r" },
        { "NOTTURNO | Neon", "Synthwave: basso in ottavi e arpeggio che rotola. Fa minore, intorno ai 108.", 5, MINORE, POP, IPNOTICO, 0.0f, 108, "1t 7t 3t 4t", "R5 p w", "S 0", "F13 p" },
        { "NOTTURNO | Tetto", "Lungo-corto, lungo-corto. Sib minore, intorno ai 72.", 10, MINORE, RNB, NOTTURNO, 0.1f, 72, "1n:6 5s:2 6s:6 7a:2", "F8 p", "8 8", "C3 r rit=11" },
        { "NOTTURNO | Ultimo metro", "Campanelle nel tunnel. Mib minore, intorno ai 144.", 3, MINORE, PLUGG, NOTTURNO, 0.0f, 144, "6s 5s 1n 4n", "F1 p", "8 11", "F10 p" },
        { "CATTIVO | Coltello", "Armonica minore e scivolate di 808. Sol minore armonica, intorno ai 142.", 7, ARMONICA, DRILL, TESO, 0.0f, 142, "1t 4t 6t:2 2s:2 5t", "F5 n", "8 13", "C2 v" },
        { "CATTIVO | Cane sciolto", "Riff frigio, distorto. Re frigio, intorno ai 158.", 2, FRIGIA, RAGE, ENERGICO, 0.0f, 158, "1t 2t 1t 7t", "R5 c w", "S 5", "M5 p" },
        { "CATTIVO | Passamontagna", "Napoletana e dominante: due spigoli in un giro. Mi minore, intorno ai 134.", 4, MINORE, PHONK, TESO, 0.0f, 134, "1t:6 x2t:2 1t x5t", "L7 c", "8 9", "F8 l" },
        { "CATTIVO | Asfalto", "Power chord e ottavi ribattuti. Re minore, intorno ai 96.", 2, MINORE, ROCK, ENERGICO, 0.0f, 96, "1t 6t:2 7t:2 1t 4t", "R5 c w", "B 1", "D1 v" },
        { "CATTIVO | Sirene", "Note ribattute e campana. Lab frigio, intorno ai 144.", 8, FRIGIA, DRILL, TESO, 0.0f, 144, "1t 2t 7t 1t", "L2 n", "8 2", "F8 c" },
        { "CATTIVO | Debito", "Pizzicati secchi, 808 che rolla. Si minore, intorno ai 136.", 11, MINORE, TRAP, TESO, 0.0f, 136, "1t:8 4t x5s", "A6 n", "8 1", "C2 g rit=2" },
        { "TESO | Ostaggio", "Un accordo sospeso contro il suo vicino. Do frigio, intorno ai 110.", 0, FRIGIA, SPERIMENTALE, TESO, 0.0f, 110, "1q:8 2t:8", "A9 p", "S r34", "F7 v" },
        { "TESO | Orologio", "Sedicesimi meccanici, scala armonica. Re minore armonica, intorno ai 120.", 2, ARMONICA, CINEMA, IPNOTICO, 0.0f, 120, "1t 4t 1t 5t", "F7 p", "S 6", "F13 v" },
        { "TESO | Filo", "La terza arriva dopo: prima non sai se e' minore. Fa# minore, intorno ai 88.", 6, MINORE, CINEMA, TESO, 0.0f, 88, "1d 1t 6s x5t", "A11 p", "S r37", "C6 g rit=3" },
        { "TESO | Interrogatorio", "Il quinto torna due volte e non molla. Mi minore armonica, intorno ai 140.", 4, ARMONICA, DRILL, TESO, 0.0f, 140, "1t 5s 6t 5s", "L2 n", "8 13", "M7 v" },
        { "TESO | Sabbie", "Frigia che cammina, percussiva. Sol frigio, intorno ai 104.", 7, FRIGIA, AFRO, IPNOTICO, 0.0f, 104, "1t 2s 3t 2s", "F11 n", "B 22", "A11 v" },
        { "TESO | Conto alla rovescia", "Stab in levare, basso d'ottava. La minore, intorno ai 126.", 9, MINORE, HOUSE, ENERGICO, 0.0f, 126, "1t:8 4t 5t", "A10 p t", "S 10", "A6 v" },
        { "IPNOTICO | Pendolo", "Gira uguale, cambia una nota. Do# minore, intorno ai 140.", 1, MINORE, TRAP, IPNOTICO, 0.0f, 140, "1a:8 4a:8", "F7 n", "8 0", "F7 f" },
        { "IPNOTICO | Spirale", "Tre contro quattro su due accordi dorici. Mi dorico, intorno ai 122.", 4, DORICA, HOUSE, IPNOTICO, 0.0f, 122, "1s:8 4s:8", "A10 p t", "S 10", "F13 r" },
        { "IPNOTICO | Mantra", "Dondola in terzine, frigia sospesa. La frigio, intorno ai 124.", 9, FRIGIA, PHONK, IPNOTICO, 0.0f, 124, "1d:8 7s:8", "F6 n", "S 2", "F6 v" },
        { "IPNOTICO | Fumo", "Colpi sempre negli stessi punti. Fa# minore, intorno ai 112.", 6, MINORE, AMAPIANO, IPNOTICO, 0.1f, 112, "1n:8 5s:8", "F3 p", "S r32", "A7 r" },
        { "IPNOTICO | Senza fine", "Tre note fuori quadro che tornano. Mib minore, intorno ai 148.", 3, MINORE, PLUGG, IPNOTICO, 0.0f, 148, "6s:8 1n:8", "F11 p", "8 12", "F13 p" },
        { "IPNOTICO | Deserto", "Tonica e dominante, scala armonica. Re minore armonica, intorno ai 98.", 2, ARMONICA, LATIN, IPNOTICO, 0.0f, 98, "1t:8 5t:8", "F11 n", "B 22", "F12 v" },
        { "ETEREO | Aurora", "Quasi ferma, note aggiunte. Re maggiore, intorno ai 72.", 2, MAGGIORE, CINEMA, SOGNANTE, 0.0f, 72, "1a:8 2n:8", "A8 p", "S r24", "F14 f" },
        { "ETEREO | Polvere di stelle", "Carillon su accordi larghi. Fa# maggiore, intorno ai 80.", 6, MAGGIORE, CINEMA, SOGNANTE, 0.0f, 80, "4s 1a 5q 6s", "F10 p", "S r30", "C6 c rit=8" },
        { "ETEREO | Cattedrale", "Sospesi e grappoli, tanta stanza. La minore, intorno ai 64.", 9, MINORE, CINEMA, NOTTURNO, 0.0f, 64, "1d 3a 7q 4a", "A0 p", "S r39", "A9 g" },
        { "ETEREO | Ghiaccio", "Cascate sottili, non tocca mai la tonica. Si maggiore, intorno ai 90.", 11, MAGGIORE, SHOEGAZE, SOGNANTE, 0.0f, 90, "4a:8 6s 5q", "F7 p", "S r33", "F5 c" },
        { "ETEREO | Respiro", "Due accordi vicini, una voce che si muove piano. Fa misolidio, intorno ai 76.", 5, MISOLIDIA, SPERIMENTALE, SOGNANTE, 0.0f, 76, "1a:8 7a:8", "A8 n", "S r31", "F15 f" },
        { "ETEREO | Luna piena", "Dorica: minore ma luminosa. Do# dorico, intorno ai 70.", 1, DORICA, CINEMA, NOTTURNO, 0.0f, 70, "1a 5s 4a 1a", "F0 p", "S r29", "C6 f" },
        { "SOLARE | Spiaggia", "Le due corde acute che si rincorrono. La maggiore, intorno ai 106.", 9, MAGGIORE, AFRO, APERTO, 0.05f, 106, "1t 4a 6s 5t", "F11 p", "B 22", "A11 v" },
        { "SOLARE | Aperitivo", "House morbida, settime. Do maggiore, intorno ai 122.", 0, MAGGIORE, HOUSE, CALDO, 0.1f, 122, "4s 3s 6n 5w", "A2 p t", "S 10", "A6 r" },
        { "SOLARE | Bicicletta", "Pennate larghe e melodia da fischiare. Sol maggiore, intorno ai 116.", 7, MAGGIORE, FOLK, APERTO, 0.0f, 116, "1a 5t 4a:8", "R8 a", "B 2", "C9 v" },
        { "SOLARE | Limonata", "Chitarra strappata e basso con le ottave. Mi maggiore, intorno ai 108.", 4, MAGGIORE, FUNK, ENERGICO, 0.1f, 108, "1s 4s 2s 5w", "R4 p t", "B 17", "A2 w" },
        { "SOLARE | Luglio", "Dembow in maggiore. Re maggiore, intorno ai 94.", 2, MAGGIORE, REGGAETON, APERTO, 0.0f, 94, "6t 4t 1t 5t", "R3 n", "B 21", "A8 g" },
        { "SOLARE | Palloncini", "Sale un gradino a battuta. Fa maggiore, intorno ai 150.", 5, MAGGIORE, PLUGG, APERTO, 0.0f, 150, "1s 2s 3s 4s", "L9 p", "8 8", "C7 p" },
        { "SPERANZA | Alba", "La melodia sale e resta su. Do maggiore, intorno ai 76.", 0, MAGGIORE, CINEMA, EPICO, 0.0f, 76, "1a 3s 4a 5t", "F0 a", "S r34", "C0 g rit=10" },
        { "SPERANZA | Ricomincio", "Accordi pieni e cadenza che si apre. Sib maggiore, intorno ai 84.", 10, MAGGIORE, GOSPEL, EPICO, 0.05f, 84, "1a 4a 6s 5w:2 5t:2", "A5 p", "B 13", "D2 g" },
        { "SPERANZA | Strada aperta", "Ottavi dritti, vento in faccia. Re maggiore, intorno ai 118.", 2, MAGGIORE, ROCK, EPICO, 0.0f, 118, "1a 5q:2 5t:2 6s 4a", "R0 a", "B 0", "D1 g" },
        { "SPERANZA | Porta socchiusa", "In minore, ma guarda sempre al terzo grado. Mi minore, intorno ai 144.", 4, MINORE, EMO, APERTO, 0.0f, 144, "6s 3a 7t 1a", "F4 a", "8 4", "C8 g rit=5" },
        { "SPERANZA | Respira", "Non chiude mai: resta la voglia di andare avanti. Lab maggiore, intorno ai 92.", 8, MAGGIORE, POP, APERTO, 0.0f, 92, "4a 5t 6s 5t", "F2 a", "B 19", "F2 g" },
        { "SPERANZA | Domani", "Leggera, con una domanda nella melodia. Mib maggiore, intorno ai 102.", 3, MAGGIORE, AFRO, APERTO, 0.05f, 102, "2s 4a 1a 5t", "F11 n", "B 22", "C3 g rit=1" },
        { "EPICO | Titoli di coda", "Il giro da finale, ottave in sinistra. Re minore, intorno ai 84.", 2, MINORE, CINEMA, EPICO, 0.0f, 84, "1t 6t 3t 7t", "A8 p", "S r37", "C6 g rit=5" },
        { "EPICO | Stendardi", "Scende compatto fino alla dominante maggiore. Do minore, intorno ai 90.", 0, MINORE, CINEMA, EPICO, 0.0f, 90, "1t 7t 6t x5t", "R1 a", "S 2", "D6 g" },
        { "EPICO | Arena", "Power chord che si inseguono e tornano a casa. Mi minore, intorno ai 128.", 4, MINORE, ROCK, EPICO, 0.0f, 128, "1t 6t 7t:2 5t:2 1t", "R5 c w", "B 1", "D1 g" },
        { "EPICO | Ultimo round", "Hook alto, 808 lunga. Sol minore, intorno ai 144.", 7, MINORE, TRAP, EPICO, 0.0f, 144, "1t 3t 6t x5t", "L11 p", "8 11", "M11 g lh=1" },
        { "EPICO | Vetta", "Onde che salgono, arriva in cima solo alla fine. Re maggiore, intorno ai 78.", 2, MAGGIORE, CINEMA, EPICO, 0.0f, 78, "4a 5t 6t 1a", "F7 a", "S r32", "F11 g" },
        { "EPICO | Draghi", "Dorica antica: il quarto grado maggiore. Re dorico, intorno ai 96.", 2, DORICA, CINEMA, EPICO, 0.0f, 96, "1t 3t 4t 7t", "R1 n", "S r24", "D6 g" },
    };
    return S;
}
inline Cells songCells (const char* s)
{
    Cells c; for (auto& t : juce::StringArray::fromTokens (s, " ", ""))
    {
        auto h = t.upToFirstOccurrenceOf (":", false, false); const double b = t.containsChar (':') ? t.fromFirstOccurrenceOf (":", false, false).getDoubleValue() : 4.0;
        const bool x = h.startsWithChar ('x'); if (x) h = h.substring (1); const int d = h.substring (0, 1).getIntValue() - 1;
        static const char* k = "tsn-dqavwuz"; const int col = h.length() > 1 ? juce::String (k).indexOfChar (h[1]) : -1; c.push_back ({ withCol (x ? 10 + d : d, col), b, ST_AUTO });
    }
    return c;
}
// parametri comuni del pezzo
inline std::vector<std::pair<const char*, float>> songBase (const MoodSong& s)
{ return { { "key", (float) s.key }, { "scale", (float) s.scale }, { "genre", (float) s.genre }, { "mood", (float) s.mood }, { "swing", s.swing }, { "bars", 3.0f }, { "human", 0.45f } }; }
inline juce::StringArray songTok (const char* s) { return juce::StringArray::fromTokens (s, " ", ""); }
}
#include "GenreSongs.h"
