#pragma once
// PEZZI PER GENERE: come i pezzi per mood (MoodSongs.h), stesso nome e stesso giro in Guitar, Bass e Piano. Cinque per genere: due pieni,
// uno RADO (poche note, tanto vuoto), uno RICAMO (una parte tiene, le altre fanno piccole cose nei buchi), uno a scelta.
// Le tre parti sono scritte insieme: dove il basso si muove le altre tengono, dove uno ricama gli altri lasciano il posto.
// Bass "r" + numero = linea scritta di Idioms.h
namespace gtr
{
inline const std::vector<MoodSong>& genreSongs()
{
    static const std::vector<MoodSong> S {
        // ---- TRAP
        { "TRAP | Palazzina", "Il classico: chitarra sospesa, 808 lunga. La minore, intorno ai 140.", 9, MINORE, TRAP, MALINCONICO, 0.0f, 140, "1a 6s 3a 7t", "F1 n", "8 11", "F0 g" },
        { "TRAP | Contanti", "808 che rolla sotto un hook ribattuto. Do# minore, intorno ai 144.", 1, MINORE, TRAP, TESO, 0.0f, 144, "1t:8 6t x5t", "L1 n", "8 1", "C1 v" },
        { "TRAP | Parcheggio vuoto", "Rado: una goccia ogni tanto, 808 da sola. Fa minore, intorno ai 136.", 5, MINORE, TRAP, NOTTURNO, 0.0f, 136, "1a:8 6s:8", "F12 n", "8 r29", "F19 f octave=1" },
        { "TRAP | Filo spinato", "Ricamo: gruppetti in alto a fine battuta, il centro resta alla voce. Mi minore, intorno ai 142.", 4, MINORE, TRAP, MALINCONICO, 0.0f, 142, "1a 7t 6s 7t", "F18 n", "8 12", "A18 f" },
        { "TRAP | Ascensore", "Ricamo: il piano risponde alla 808. Sol# minore, intorno ai 130.", 8, MINORE, TRAP, NOTTURNO, 0.0f, 130, "6s 1a 4a 5s", "A8 p", "8 r35", "F25 g" },
        // ---- DRILL
        { "DRILL | Brixton", "Note ribattute e 808 che scivola. Fa# armonica, intorno ai 142.", 6, ARMONICA, DRILL, TESO, 0.0f, 142, "1t 6t 4t 5t", "F5 n", "8 13", "F8 v" },
        { "DRILL | Bronx", "Ribattute strette, salti di quinta. Re minore, intorno ai 144.", 2, MINORE, DRILL, TESO, 0.0f, 144, "1t 1t 6t x5t", "L2 n", "8 5", "C2 v" },
        { "DRILL | Cortile di notte", "Rado: due tocchi e la 808 che scivola nel vuoto. Do frigio, intorno ai 140.", 0, FRIGIA, DRILL, NOTTURNO, 0.0f, 140, "1t:8 2t:8", "F13 n", "8 r37", "F20 c" },
        { "DRILL | Ago e filo", "Ricamo: biscrome di chitarra solo in coda. La minore, intorno ai 141.", 9, MINORE, DRILL, TESO, 0.0f, 141, "1t 6t 3t 5s", "F20 n", "8 2", "A16 v" },
        { "DRILL | Corale", "Accordi fermi da chiesa, sotto corre la 808. Sib minore, intorno ai 143.", 10, MINORE, DRILL, EPICO, 0.0f, 143, "1t 4t 6t x5t", "A0 n", "8 13", "A20 g" },
        // ---- EMO RAP
        { "EMO RAP | Cameretta", "Sedicesimi acustici che girano. Mi minore, intorno ai 150.", 4, MINORE, EMO, MALINCONICO, 0.0f, 150, "6s 7t 1a 3a", "F4 a", "8 4", "A1 v" },
        { "EMO RAP | Felpa nera", "Sei ottavi, dondola piano. Si minore, intorno ai 84.", 11, MINORE, EMO, MALINCONICO, 0.0f, 84, "1a 6s 3a 7t", "F6 a", "B r22", "F6 f" },
        { "EMO RAP | Messaggio cancellato", "Rado: una frase sola e poi silenzio. Sol minore, intorno ai 140.", 7, MINORE, EMO, NOTTURNO, 0.0f, 140, "6s:8 1a:8", "F14 a", "8 r30", "M14 f" },
        { "EMO RAP | Cicatrici", "Ricamo: acciaccature sulle corde alte. Do# minore, intorno ai 146.", 1, MINORE, EMO, MALINCONICO, 0.0f, 146, "4a 6s 1a 7t", "F22 a", "8 12", "A18 v octave=1" },
        { "EMO RAP | Autobus notturno", "Bicordi che scendono e poi basta. La minore, intorno ai 75.", 9, MINORE, EMO, NOTTURNO, 0.0f, 75, "1a 3a 6s 6s", "F23 p", "B r31", "F16 f" },
        // ---- R&B
        { "R&B | Dopo mezzanotte", "Accordi pennati con le stoppate, rhodes sfogliato, un passaggio cromatico in mezzo. Mib maggiore, intorno ai 74.", 3, MAGGIORE, RNB, CALDO, 0.18f, 74, "4n 3s:3 x3s:1 2n:2 5w:2 1n", "R10 p j strum=0.6 density=0.45", "B 15", "A3 r octave=1 roll=0.5" },
        { "R&B | Slow jam", "Il basso canta, gli accordi restano corti. Reb maggiore, intorno ai 66.", 1, MAGGIORE, RNB, CALDO, 0.2f, 66, "2n 5w 3s 6n", "L3 p", "B 12", "A2 r" },
        { "R&B | Lascia parlare lei", "Rado: un colpo per accordo, il resto e' della voce. Fa minore, intorno ai 70.", 5, MINORE, RNB, NOTTURNO, 0.1f, 70, "1n 4n 6n 5s", "F16 p", "B r29", "A17 r octave=1" },
        { "R&B | Pizzo", "Ricamo: hammer-on e corse nei buchi. Lab maggiore, intorno ai 78.", 8, MAGGIORE, RNB, CALDO, 0.15f, 78, "4n x4v 3s 6n", "L13 p", "B r30", "A18 r" },
        { "R&B | Velo", "Ricamo: il piano fa filigrana, la chitarra tiene. Sib minore, intorno ai 128.", 10, MINORE, RNB, NOTTURNO, 0.1f, 128, "1n:8 6n:4 5s:4", "A4 p j", "8 r32", "M18 r" },
        // ---- POP
        { "POP | Radio", "Bicordi puliti in levare, piano felt sotto, basso legato. Sol maggiore, intorno ai 100.", 7, MAGGIORE, POP, APERTO, 0.0f, 100, "1a 3s:2 6s:2 4a 6s:2 5q:2", "F3 p", "B 19", "A13 f" },
        { "POP | Ritornello alto", "Piano spinto, il basso sale per grado. Re maggiore, intorno ai 112.", 2, MAGGIORE, POP, EPICO, 0.0f, 112, "4a 5t 6s 1a", "A5 p t", "B 18", "D0 g" },
        { "POP | Strofa nuda", "Rado: basso e due corde. Do maggiore, intorno ai 88.", 0, MAGGIORE, POP, MALINCONICO, 0.0f, 88, "6a 4a 1a 5t", "F13 a", "B r31", "F18 f" },
        { "POP | Campanellini", "Ricamo: piccole risposte in alto dopo ogni frase. La maggiore, intorno ai 104.", 9, MAGGIORE, POP, APERTO, 0.0f, 104, "1a 3s 4a 5q", "F21 p", "B 19", "F29 c" },
        { "POP | Falo'", "Ballata a dita, il piano aspetta. Mi maggiore, intorno ai 76.", 4, MAGGIORE, POP, APERTO, 0.0f, 76, "1a 5t 2s 4a", "F0 a", "B r30", "M13 g" },
        // ---- REGGAETON
        { "REGGAETON | Terrazza", "Dembow pieno, nylon e basso corto. La minore, intorno ai 94.", 9, MINORE, REGGAETON, CALDO, 0.0f, 94, "1t 6t 3t 7t", "R3 n", "B 21", "A8 g" },
        { "REGGAETON | Moto d'acqua", "Lead latino sopra 808 sul dembow. Re minore, intorno ai 96.", 2, MINORE, REGGAETON, ENERGICO, 0.0f, 96, "1t 4t 6t 5s", "L5 n", "8 6", "A16 p" },
        { "REGGAETON | Ombra", "Rado: chitarra solo in levare, tanto spazio. Fa minore, intorno ai 90.", 5, MINORE, REGGAETON, NOTTURNO, 0.0f, 90, "1a:8 6s:8", "F17 n", "8 r32", "F20 r" },
        { "REGGAETON | Collana", "Ricamo: nylon svelto in coda. Sol minore, intorno ai 92.", 7, MINORE, REGGAETON, CALDO, 0.0f, 92, "4t 1t 5s 1t", "F19 n", "B 21", "A19 r" },
        { "REGGAETON | Isola", "In maggiore, il piano ricama in alto. Fa maggiore, intorno ai 98.", 5, MAGGIORE, REGGAETON, APERTO, 0.0f, 98, "6s 4a 1a 5t", "R3 n", "B 21", "F22 g" },
        // ---- AFRO
        { "AFRO | Lagos", "Due chitarre che si rincorrono, basso di tre. Do maggiore, intorno ai 106.", 0, MAGGIORE, AFRO, APERTO, 0.1f, 106, "1t 4a 6s 5t", "F11 p", "B 22", "A11 g" },
        { "AFRO | Accra", "Pennate leggere e basso sulle terze. Sol maggiore, intorno ai 110.", 7, MAGGIORE, AFRO, CALDO, 0.12f, 110, "2s 5t 1a 6s", "R6 p t", "B 7", "A7 r" },
        { "AFRO | Vento caldo", "Rado: due bicordi per battuta. Mi minore, intorno ai 102.", 4, MINORE, AFRO, SOGNANTE, 0.1f, 102, "1a 6s 7t 1a", "F16 p", "B r26", "A19 r" },
        { "AFRO | Perline", "Ricamo: la chitarra riempie solo la coda, il piano sta sotto. Re maggiore, intorno ai 104.", 2, MAGGIORE, AFRO, APERTO, 0.1f, 104, "1a 5t 4a 4a", "F18 p", "B 22", "A17 r" },
        { "AFRO | Tramonto", "Il basso canta, il resto respira. Lab maggiore, intorno ai 100.", 8, MAGGIORE, AFRO, CALDO, 0.1f, 100, "4s 3s 6n 5w", "A4 p j", "B r39", "F29 r" },
        // ---- BOOM BAP
        { "BOOM BAP | Muretto", "Accordi jazz e basso sotto la cassa. La dorico, intorno ai 90.", 9, DORICA, BOOMBAP, CALDO, 0.28f, 90, "1n 4n 1n 4n", "A3 p j", "B 14", "A10 r octave=1" },
        { "BOOM BAP | Quaderno", "Due, cinque, uno e passeggiata. Sib maggiore, intorno ai 86.", 10, MAGGIORE, BOOMBAP, CALDO, 0.3f, 86, "2n 5w 1n 6n", "F9 p", "B r25", "A14 v" },
        { "BOOM BAP | Fumo di strada", "Rado: un campione che respira, basso in primo piano. Do minore, intorno ai 88.", 0, MINORE, BOOMBAP, MALINCONICO, 0.28f, 88, "1n:8 4s:8", "F12 p", "B 11", "A17 w" },
        { "BOOM BAP | Puntina", "Ricamo: note morte e risposta alta del basso. Fa minore, intorno ai 92.", 5, MINORE, BOOMBAP, NOTTURNO, 0.25f, 92, "1n 6s 4s 5s", "A1 p j", "B r36", "F25 r" },
        { "BOOM BAP | Ultima rima", "Il piano tiene, la chitarra ricama col blues. Sol minore, intorno ai 84.", 7, MINORE, BOOMBAP, MALINCONICO, 0.3f, 84, "1n 7s 6s x5s", "L13 p", "B r26", "A20 v" },
        // ---- LO-FI
        { "LO-FI | Compiti", "Accordi pigri sul nastro. Fa maggiore, intorno ai 78.", 5, MAGGIORE, LOFI, SOGNANTE, 0.3f, 78, "2n 5n 1n 6n", "A4 p j", "B 23", "A5 l" },
        { "LO-FI | Tazza calda", "Il dorico gira su due accordi. Re dorico, intorno ai 82.", 2, DORICA, LOFI, CALDO, 0.28f, 82, "1n:8 4n:8", "F9 n", "B 10", "C4 f octave=1" },
        { "LO-FI | Neve", "Rado: poche gocce sul felt. Lab maggiore, intorno ai 70.", 8, MAGGIORE, LOFI, SOGNANTE, 0.25f, 70, "4s 3s 2s 1n", "F16 p", "B r29", "F16 f" },
        { "LO-FI | Uncinetto", "Ricamo: acciaccature lente fra un accordo e l'altro. Mib maggiore, intorno ai 76.", 3, MAGGIORE, LOFI, MALINCONICO, 0.28f, 76, "4s x4v 3s 6n", "F22 n", "B r31", "A5 l" },
        { "LO-FI | Balcone", "Basso che canta piano, chitarra lontana. Sol maggiore, intorno ai 80.", 7, MAGGIORE, LOFI, CALDO, 0.3f, 80, "1s 6n 2n 5w", "F15 p", "B r39", "D5 r" },
        // ---- ROCK
        { "ROCK | Garage", "Power chord e ottavi. Mi minore, intorno ai 124.", 4, MINORE, ROCK, ENERGICO, 0.0f, 124, "1t 6t 7t 1t", "R5 c w", "B r14", "D1 v" },
        { "ROCK | Autostrada", "Accordi aperti, basso che spinge. Re maggiore, intorno ai 116.", 2, MAGGIORE, ROCK, APERTO, 0.0f, 116, "1t 4a 5t 4a", "R0 a", "B 1", "A12 v" },
        { "ROCK | Strofa bassa", "Rado: basso solo e una corda. La minore, intorno ai 110.", 9, MINORE, ROCK, NOTTURNO, 0.0f, 110, "1t:8 4t:8", "F13 p", "B r22", "F19 v" },
        { "ROCK | Punti di sutura", "Ricamo: riff breve in fondo alla battuta. Sol minore, intorno ai 118.", 7, MINORE, ROCK, TESO, 0.0f, 118, "1t 7t 6t 7t", "F24 c", "B 1", "A18 v" },
        { "ROCK | Accendini", "Ballata: arpeggio e piano largo. Do maggiore, intorno ai 74.", 0, MAGGIORE, ROCK, EPICO, 0.0f, 74, "1a 5t 6s 4a", "F0 p", "B r27", "A1 g" },
        // ---- FUNK
        { "FUNK | Piastrelle", "Chitarra strappata, ottave di basso. Mi misolidio, intorno ai 104.", 4, MISOLIDIA, FUNK, ENERGICO, 0.12f, 104, "1s 4s 1s 4s", "R4 p t", "B 17", "A2 w" },
        { "FUNK | Pista", "Disco funk in minore. Re dorico, intorno ai 114.", 2, DORICA, FUNK, ENERGICO, 0.05f, 114, "1s 4s 1s 7s", "A2 p t", "S 4", "A6 w" },
        { "FUNK | Meno e' meglio", "Rado: basso con le note morte, colpi contati. La dorico, intorno ai 98.", 9, DORICA, FUNK, CALDO, 0.15f, 98, "1s:8 4s:8", "F17 p", "B r36", "A19 w" },
        { "FUNK | Bottoni", "Ricamo: bicordi che scendono in coda. Sol misolidio, intorno ai 102.", 7, MISOLIDIA, FUNK, CALDO, 0.12f, 102, "1s 7a 4s 1s", "F23 p", "B 9", "A16 w" },
        { "FUNK | Linea sexy", "Il basso comanda, scivola e risponde. Do minore, intorno ai 96.", 0, MINORE, FUNK, NOTTURNO, 0.15f, 96, "1n 4n 1n x5s", "R10 p t", "B r38", "A18 w" },
        // ---- FOLK
        { "FOLK | Sentiero", "Travis picking, basso a due. Sol maggiore, intorno ai 96.", 7, MAGGIORE, FOLK, APERTO, 0.0f, 96, "1a 4a 1a 5t", "F2 a", "B r27", "F2 v" },
        { "FOLK | Cucina", "Pennata e basso, si canta in compagnia. Re maggiore, intorno ai 108.", 2, MAGGIORE, FOLK, CALDO, 0.0f, 108, "1t 5t 4a 1t", "R8 a", "B 2", "A1 v" },
        { "FOLK | Neve sul tetto", "Rado: corde a vuoto lasciate suonare. La minore, intorno ai 72.", 9, MINORE, FOLK, SOGNANTE, 0.0f, 72, "1a 7t 6s 1a", "F12 a", "B r29", "F16 f" },
        { "FOLK | Merletto della nonna", "Ricamo: biscrome sottili sul nylon. Mi minore, intorno ai 84.", 4, MINORE, FOLK, MALINCONICO, 0.0f, 84, "1a 3a 7t 1a", "F20 n", "B r31", "A20 v" },
        { "FOLK | Ninna nanna", "Alberti piano, chitarra che risponde. Do maggiore, intorno ai 80.", 0, MAGGIORE, FOLK, SOGNANTE, 0.0f, 80, "1a 4a 5t 1a", "F21 n", "B r31", "F18 f" },
        // ---- LATIN
        { "LATIN | Bodeguita", "Tumbao: il basso arriva prima dell'uno. Re minore, intorno ai 100.", 2, MINORE, LATIN, CALDO, 0.0f, 100, "1s 4s 5s 1s", "R3 n", "B r15", "A11 v" },
        { "LATIN | Ipanema", "Bossa morbida, settime e none. Fa maggiore, intorno ai 126.", 5, MAGGIORE, LATIN, SOGNANTE, 0.0f, 126, "1n 6n 2n 5w", "A3 n j", "B r28", "A14 r" },
        { "LATIN | Siesta", "Rado: due bicordi e il basso che anticipa. La minore, intorno ai 88.", 9, MINORE, LATIN, NOTTURNO, 0.0f, 88, "1n:8 4n:8", "F16 n", "B r28", "A19 v" },
        { "LATIN | Ventaglio", "Ricamo: frasi flamenche in fondo. Mi frigio, intorno ai 94.", 4, FRIGIA, LATIN, TESO, 0.0f, 94, "4t 3t 2t 1t", "F19 n", "B 2", "A20 v" },
        { "LATIN | Bolero", "Lento, la melodia prende tutto. Sol minore, intorno ai 72.", 7, MINORE, LATIN, MALINCONICO, 0.0f, 72, "1n 4n x5s 1n", "L5 n", "B r27", "A18 g" },
        // ---- HOUSE
        { "HOUSE | Magazzino", "Stab in levare, basso d'ottava. La minore, intorno ai 124.", 9, MINORE, HOUSE, IPNOTICO, 0.05f, 124, "1n 4n 7s 3s", "A2 p t", "S 10", "A6 v" },
        { "HOUSE | Alba in pista", "Accordi larghi e basso che gira. Fa minore, intorno ai 122.", 5, MINORE, HOUSE, APERTO, 0.05f, 122, "6s 7a 1n 1n", "F7 p", "S 3", "A13 g" },
        { "HOUSE | Deep", "Rado: un accordo ogni tanto, basso rotondo. Do minore, intorno ai 120.", 0, MINORE, HOUSE, NOTTURNO, 0.08f, 120, "1n:8 6n:8", "F17 p", "S r31", "A19 r" },
        { "HOUSE | Paillettes", "Ricamo: chitarra che luccica nei buchi della cassa. Sol minore, intorno ai 123.", 7, MINORE, HOUSE, CALDO, 0.05f, 123, "4n 5s 1n 1n", "F18 p", "S 10", "A16 r" },
        { "HOUSE | Gospel house", "Piano pieno, il resto sta sotto. Mib maggiore, intorno ai 124.", 3, MAGGIORE, HOUSE, ENERGICO, 0.05f, 124, "4s 5w 3s 6n", "F23 p", "S 4", "A4 g" },
        // ---- NEO SOUL
        { "NEO SOUL | Candela", "Accordi sfogliati e basso con le note morte. Mib maggiore, intorno ai 82.", 3, MAGGIORE, NEOSOUL, CALDO, 0.22f, 82, "2n 5w 1n 4n", "A3 p j", "B 16", "A3 r octave=1" },
        { "NEO SOUL | Fondo di bicchiere", "Undicesime, il tempo cade indietro. Do dorico, intorno ai 86.", 0, DORICA, NEOSOUL, NOTTURNO, 0.25f, 86, "1u 4n 1u 7s", "F8 p", "B 12", "A14 r" },
        { "NEO SOUL | Spazio vuoto", "Rado: rhodes appena toccato, basso in fondo. Lab maggiore, intorno ai 74.", 8, MAGGIORE, NEOSOUL, SOGNANTE, 0.2f, 74, "4n:8 3s:4 6n:4", "F13 p", "B r30", "A17 r octave=1" },
        { "NEO SOUL | Filigrana", "Ricamo: piccole corse di chitarra, rhodes fermo. Reb maggiore, intorno ai 80.", 1, MAGGIORE, NEOSOUL, CALDO, 0.2f, 80, "4n 3s 2n 5w", "F20 p", "B r31", "A20 r" },
        { "NEO SOUL | Dialogo", "Basso e piano si rispondono in alto. Fa minore, intorno ai 88.", 5, MINORE, NEOSOUL, CALDO, 0.22f, 88, "1n 4n 3s x5s", "A1 p j", "B r35", "M17 r" },
        // ---- PLUGG
        { "PLUGG | Glassa", "Campanelle che girano, 808 morbida. Mi maggiore, intorno ai 150.", 4, MAGGIORE, PLUGG, SOGNANTE, 0.05f, 150, "4s 3s 6n 5v", "F7 p", "8 r19", "F10 p" },
        { "PLUGG | Pixel", "Hook a gradini. Lab maggiore, intorno ai 156.", 8, MAGGIORE, PLUGG, APERTO, 0.0f, 156, "1s 6n 4s 5w", "L9 p", "8 r19", "C7 p" },
        { "PLUGG | Batteria al due", "Rado: ottava alta ogni tanto. Do# minore, intorno ai 148.", 1, MINORE, PLUGG, NOTTURNO, 0.0f, 148, "6s:8 1n:8", "F16 p", "8 r29", "F29 p" },
        { "PLUGG | Zucchero filato", "Ricamo: gruppetti velocissimi in cima. Si maggiore, intorno ai 152.", 11, MAGGIORE, PLUGG, SOGNANTE, 0.0f, 152, "4s 5v 3s 6n", "F18 p", "8 8", "F24 p" },
        { "PLUGG | Nuvola rosa", "Accordi larghi, la 808 canta. Fa maggiore, intorno ai 146.", 5, MAGGIORE, PLUGG, CALDO, 0.05f, 146, "2n 3s 4s 5w", "A11 p", "8 r39", "A13 p" },
        // ---- AMAPIANO
        { "AMAPIANO | Soweto", "Log drum e accordi jazz. La minore, intorno ai 112.", 9, MINORE, AMAPIANO, IPNOTICO, 0.12f, 112, "1n 4n 6s 5s", "R10 p t", "S r17", "A7 r octave=1" },
        { "AMAPIANO | Jozi", "Shaker, stab e basso che risponde. Fa minore, intorno ai 114.", 5, MINORE, AMAPIANO, CALDO, 0.12f, 114, "1n 7s 6s 7s", "A2 p t", "S r17", "A2 r" },
        { "AMAPIANO | Privato", "Rado: solo log drum e un accordo largo. Re minore, intorno ai 111.", 2, MINORE, AMAPIANO, NOTTURNO, 0.12f, 111, "1n:8 6n:8", "F16 p", "S r17", "A17 r octave=1" },
        { "AMAPIANO | Coda di pavone", "Ricamo: rhodes a fine frase. Do minore, intorno ai 113.", 0, MINORE, AMAPIANO, SOGNANTE, 0.1f, 113, "4n 5s 1n 1n", "A8 p", "S r17", "F23 r" },
        { "AMAPIANO | Piscina", "In maggiore, tutto leggero. Sol maggiore, intorno ai 112.", 7, MAGGIORE, AMAPIANO, APERTO, 0.12f, 112, "4s 3s 2s 1n", "F11 p", "S r32", "A19 r" },
        // ---- PHONK
        { "PHONK | Drift", "Campana scura e 808 che picchia. Mi frigio, intorno ai 130.", 4, FRIGIA, PHONK, TESO, 0.0f, 130, "1t 2t 1t 7t", "L7 c", "8 r18", "F10 c" },
        { "PHONK | Memphis", "Loop breve, sempre uguale. Fa# minore, intorno ai 138.", 6, MINORE, PHONK, IPNOTICO, 0.0f, 138, "1t:8 6t x5t", "F1 p", "8 9", "F8 l" },
        { "PHONK | Sottopasso", "Rado: eco lontana, 808 bassissima. Do minore, intorno ai 126.", 0, MINORE, PHONK, NOTTURNO, 0.0f, 126, "1t:8 x2t:8", "F16 p", "8 r33", "F19 l" },
        { "PHONK | Catena", "Ricamo: piano vecchio che gira in coda. Sol minore, intorno ai 134.", 7, MINORE, PHONK, TESO, 0.0f, 134, "1t 6t 4t x5t", "A6 n", "8 r18", "F28 l" },
        { "PHONK | Retrovisore", "Accordi lunghi, malinconia. Re minore, intorno ai 128.", 2, MINORE, PHONK, MALINCONICO, 0.0f, 128, "6s 7t 1a 1a", "A8 p", "8 12", "F18 v" },
        // ---- UK GARAGE
        { "UK GARAGE | Due passi", "Basso a singhiozzo, stab corti. Sol minore, intorno ai 132.", 7, MINORE, GARAGE, ENERGICO, 0.2f, 132, "6s 5s 1n 1n", "A2 p t", "S r16", "A2 r" },
        { "UK GARAGE | Cassa dritta", "Accordi anticipati, voce tagliata. La dorico, intorno ai 134.", 9, DORICA, GARAGE, CALDO, 0.18f, 134, "1n:3.5 4n:4.5 1n:3.5 7s:4.5", "R10 p t", "S r16", "A6 r" },
        { "UK GARAGE | Pioggia su Londra", "Rado: pad e due note di basso. Fa minore, intorno ai 130.", 5, MINORE, GARAGE, NOTTURNO, 0.2f, 130, "1n:8 6s:8", "F12 p", "S r31", "A19 r" },
        { "UK GARAGE | Cerniera", "Ricamo: chitarra veloce solo fra le casse. Do minore, intorno ai 133.", 0, MINORE, GARAGE, TESO, 0.18f, 133, "4n 1n 5s 1n", "F22 p", "S r16", "A16 r" },
        { "UK GARAGE | Zucchero", "In maggiore, morbido. Reb maggiore, intorno ai 131.", 1, MAGGIORE, GARAGE, APERTO, 0.2f, 131, "4s 3s 6n 2n", "F8 p", "S r35", "A3 r octave=1" },
        // ---- GOSPEL
        { "GOSPEL | Coro", "Corse verso il quinto, ottave. Lab maggiore, intorno ai 78.", 8, MAGGIORE, GOSPEL, CALDO, 0.12f, 78, "4s 5w 3s 6n", "A3 p", "B 20", "A4 g octave=1" },
        { "GOSPEL | Battimani", "Due accordi a battuta. Sib maggiore, intorno ai 102.", 10, MAGGIORE, GOSPEL, ENERGICO, 0.1f, 102, "1a:2 4z:2 1a:2 5w:2 6s:2 2s:2 5w:4", "A5 p", "B 13", "D2 g" },
        { "GOSPEL | Panca vuota", "Rado: un accordo, un respiro. Mib maggiore, intorno ai 64.", 3, MAGGIORE, GOSPEL, MALINCONICO, 0.1f, 64, "1a 4a 6s 5w", "F13 p", "B r29", "A20 g" },
        { "GOSPEL | Vetrata", "Ricamo: cadenze di piano che scendono, il coro sopra. Fa maggiore, intorno ai 72.", 5, MAGGIORE, GOSPEL, EPICO, 0.1f, 72, "4s 3s 2n 5w", "A4 p", "B r39", "M19 g" },
        { "GOSPEL | Offertorio", "Il basso ricama in alto a fine frase. Reb maggiore, intorno ai 76.", 1, MAGGIORE, GOSPEL, CALDO, 0.12f, 76, "1n 6n 2n 5w", "A1 p j", "B r34", "A4 r octave=1" },
        // ---- CINEMATICO
        { "CINEMATICO | Prima scena", "Onde lente che crescono. Re minore, intorno ai 72.", 2, MINORE, CINEMA, EPICO, 0.0f, 72, "1a 6s 3a 7t", "F7 p", "S 2", "C6 g octave=1" },
        { "CINEMATICO | Inseguimento", "Sedicesimi e pedale basso. Do minore, intorno ai 124.", 0, MINORE, CINEMA, TESO, 0.0f, 124, "1t 6t 4t x5t", "F10 n", "S r24", "F7 g" },
        { "CINEMATICO | Orizzonte", "Rado: una nota, poi un'altra. Sol maggiore, intorno ai 60.", 7, MAGGIORE, CINEMA, SOGNANTE, 0.0f, 60, "1a 5q 4a 1a", "F15 p", "S r33", "M16 f" },
        { "CINEMATICO | Carillon rotto", "Ricamo: ottave alte che cadono. La minore, intorno ai 68.", 9, MINORE, CINEMA, MALINCONICO, 0.0f, 68, "1a 3a 7t 4a", "A8 p", "S r29", "F26 c" },
        { "CINEMATICO | Lettera dal fronte", "Pianoforte solo, la chitarra arriva alla fine. Fa minore, intorno ai 66.", 5, MINORE, CINEMA, MALINCONICO, 0.0f, 66, "1a 6s 4a x5t", "F14 n", "S r30", "C0 f" },
        // ---- HYPERPOP
        { "HYPERPOP | Glitter", "Hook acceso, basso d'ottava. Re maggiore, intorno ai 160.", 2, MAGGIORE, HYPERPOP, ENERGICO, 0.0f, 160, "4a 5t 6s 1a", "L7 p", "S r21", "C7 p" },
        { "HYPERPOP | Schermo", "Accordi spinti, distorsione dolce. Fa# maggiore, intorno ai 164.", 6, MAGGIORE, HYPERPOP, EPICO, 0.0f, 164, "6s 4a 1a 5t", "A5 c t", "S r21", "A12 p" },
        { "HYPERPOP | Notifica", "Rado: un blip ogni tanto e basso lungo. Do maggiore, intorno ai 150.", 0, MAGGIORE, HYPERPOP, SOGNANTE, 0.0f, 150, "4a:8 6s:8", "F15 p", "S r30", "F29 p" },
        { "HYPERPOP | Strass", "Ricamo: raffiche in biscrome. Mi maggiore, intorno ai 156.", 4, MAGGIORE, HYPERPOP, ENERGICO, 0.0f, 156, "1a 3s 4a 5t", "F20 p", "S r21", "F24 p" },
        { "HYPERPOP | Cuore pixel", "Ballata veloce, tutto in alto. La maggiore, intorno ai 148.", 9, MAGGIORE, HYPERPOP, MALINCONICO, 0.0f, 148, "6a 5t 4a 4a", "F1 p", "S 8", "M20 p" },
        // ---- SHOEGAZE
        { "SHOEGAZE | Muro", "Accordi che si gonfiano. Mi maggiore, intorno ai 96.", 4, MAGGIORE, SHOEGAZE, SOGNANTE, 0.0f, 96, "1a:8 4a:8", "A8 c", "B r22", "A9 g" },
        { "SHOEGAZE | Sfocato", "Pedale che canta dentro la nebbia. La minore, intorno ai 104.", 9, MINORE, SHOEGAZE, MALINCONICO, 0.0f, 104, "6s 1a 3a 7t", "F7 p", "B r22", "F11 f" },
        { "SHOEGAZE | Luce bassa", "Rado: bicordi con tanto riverbero. Sol maggiore, intorno ai 84.", 7, MAGGIORE, SHOEGAZE, SOGNANTE, 0.0f, 84, "4a 1a 4a 6s", "F16 p", "B r33", "A13 f" },
        { "SHOEGAZE | Pulviscolo", "Ricamo: scintille in alto sopra un accordo fermo. Re maggiore, intorno ai 90.", 2, MAGGIORE, SHOEGAZE, SOGNANTE, 0.0f, 90, "1a:8 2n:8", "F25 p", "B r29", "F22 c" },
        { "SHOEGAZE | Marea", "Sale per quattro battute e si ritira. Si minore, intorno ai 100.", 11, MINORE, SHOEGAZE, EPICO, 0.0f, 100, "6a 3a 1a 7t", "A8 p", "B 0", "F14 g" },
        // ---- MIDWEST EMO
        { "MIDWEST EMO | Portico", "Gruppetti che cadono sulla corda acuta. Fa maggiore, intorno ai 120.", 5, MAGGIORE, MIDWEST, APERTO, 0.0f, 120, "4n 5w 3s 6s", "F4 p", "B r23", "A15 v" },
        { "MIDWEST EMO | Trasloco", "Basso che canta contro la chitarra. Re maggiore, intorno ai 132.", 2, MAGGIORE, MIDWEST, MALINCONICO, 0.0f, 132, "1a 3s 4n 4n", "F8 p", "B r23", "F1 v" },
        { "MIDWEST EMO | Foglie", "Rado: campane alte e silenzio. Sol maggiore, intorno ai 96.", 7, MAGGIORE, MIDWEST, SOGNANTE, 0.0f, 96, "4n:8 1a:8", "F15 p", "B r30", "F16 f" },
        { "MIDWEST EMO | Nodi", "Ricamo: tapping in fondo a ogni battuta. Mi maggiore, intorno ai 126.", 4, MAGGIORE, MIDWEST, APERTO, 0.0f, 126, "1a 2s 4n 5w", "F24 p", "B r27", "A17 v" },
        { "MIDWEST EMO | Tromba lontana", "Il piano fa la voce, la chitarra tiene. Do maggiore, intorno ai 112.", 0, MAGGIORE, MIDWEST, MALINCONICO, 0.0f, 112, "6a 4n 1a 5q", "A11 p", "B 18", "M14 v" },
        // ---- RAGE
        { "RAGE | Transenne", "Riff in faccia, 808 che spinge. Mi minore, intorno ai 156.", 4, MINORE, RAGE, ENERGICO, 0.0f, 156, "1t 1t 6t 7t", "L7 c", "8 r20", "F10 p" },
        { "RAGE | Fumogeno", "Due note che non smettono. Fa# frigio, intorno ai 160.", 6, FRIGIA, RAGE, TESO, 0.0f, 160, "1t 2t 1t 2t", "R5 c w", "8 r20", "F8 p" },
        { "RAGE | Prima del salto", "Rado: 808 e un synth lontano. Do minore, intorno ai 152.", 0, MINORE, RAGE, NOTTURNO, 0.0f, 152, "1t:8 6t:8", "F13 c", "8 r33", "F20 p" },
        { "RAGE | Scintille", "Ricamo: sirena corta in coda. Sol minore, intorno ai 158.", 7, MINORE, RAGE, ENERGICO, 0.0f, 158, "1t 3t 6t 7t", "F18 p", "8 9", "F28 p" },
        { "RAGE | Volo", "In maggiore, euforico. Re maggiore, intorno ai 154.", 2, MAGGIORE, RAGE, EPICO, 0.0f, 154, "4a 5t 1a 6s", "L9 p", "8 r19", "C7 p" },
        // ---- SPERIMENTALE
        { "SPERIMENTALE | Vetri", "Quarte e silenzi storti. Do# dorico, intorno ai 108.", 1, DORICA, SPERIMENTALE, NOTTURNO, 0.0f, 108, "1u 2s 1u 7a", "A9 p", "S 9", "A14 w" },
        { "SPERIMENTALE | Tre contro quattro", "Il ritmo gira fuori quadro. Fa minore, intorno ai 118.", 5, MINORE, SPERIMENTALE, IPNOTICO, 0.0f, 118, "1n:8 6n:8", "A10 p", "S 1", "F13 w octave=1" },
        { "SPERIMENTALE | Stanza anecoica", "Rado: quasi niente, tutto conta. La minore, intorno ai 70.", 9, MINORE, SPERIMENTALE, NOTTURNO, 0.0f, 70, "1d:8 6s:8", "F15 p", "S r33", "F19 f" },
        { "SPERIMENTALE | Insetti", "Ricamo: trilli minuscoli in alto. Sol dorico, intorno ai 96.", 7, DORICA, SPERIMENTALE, TESO, 0.0f, 96, "1u 4n 1u 2s", "F22 p", "S r37", "F26 c" },
        { "SPERIMENTALE | Rovescio", "Il basso canta e gli altri accompagnano. Si minore, intorno ai 88.", 11, MINORE, SPERIMENTALE, MALINCONICO, 0.0f, 88, "6s 5s 1n 1n", "A11 p", "S r39", "A18 r" },
    };
    return S;
}
// tutti i pezzi comuni ai tre plugin, nell'ordine in cui stanno in fondo ai preset: prima i mood, poi i generi
// i pezzi tutti in terzine: gli altri sono dritti, e le terzine di uno strumento solo diventano 3+3+2
inline bool pezzoTerzinato (const juce::String& n) { return n == "EMO RAP | Felpa nera" || n == "IPNOTICO | Mantra" || n == "SPERIMENTALE | Insetti"; }
inline const MoodSong* pezzoDi (const juce::String& n);
#include "ScuroSongs.h"
inline int kSongs() { return (int) (moodSongs().size() + genreSongs().size() + scuroSongs().size()); }
inline const MoodSong& songOf (int i) { const int m = (int) moodSongs().size(); const int g = m + (int) genreSongs().size(); return i < m ? moodSongs()[(size_t) i] : i < g ? genreSongs()[(size_t) (i - m)] : scuroSongs()[(size_t) (i - g)]; }   // gli SCURO nuovi in fondo: gli indici dei preset gia' salvati non cambiano
// presets() di ogni plugin finisce con i pezzi comuni: da qui il nome del pezzo caricato e la sua scheda nel browser
inline const MoodSong* pezzoDi (const juce::String& n) { if (n.isNotEmpty()) for (int i = 0; i < kSongs(); ++i) if (n == songOf (i).name) return &songOf (i); return nullptr; }
// la chitarra o il piano di quel pezzo hanno troppo poche note per aprirlo da soli
inline bool gRado (const MoodSong* m) { if (m == nullptr) return false; const auto t = juce::String (m->g).upToFirstOccurrenceOf (" ", false, false); const int n = t.substring (1).getIntValue(); return (t[0] == 'F' && n >= 12 && n < 26) || (t[0] == 'L' && n >= 12 && n < 14); }
inline bool pRado (const MoodSong* m) { if (m == nullptr) return false; const auto t = juce::String (m->p).upToFirstOccurrenceOf (" ", false, false); const int n = t.substring (1).getIntValue(); return (t[0] == 'A' && n >= 16) || (t[0] == 'F' && n >= 16 && n < 30) || (t[0] == 'M' && n >= 13 && n < 21) || (t[0] == 'C' && n >= 12 && n < 14); }
template <class L> juce::String pieceName (const L& presets, int i) { return i >= (int) presets.size() - kSongs() && i < (int) presets.size() ? juce::String (presets[(size_t) i].name) : juce::String(); }
template <class L> int pieceIndex (const L& presets, const juce::String& name) { if (name.isNotEmpty()) for (int i = (int) presets.size() - kSongs(); i < (int) presets.size(); ++i) if (name == presets[(size_t) i].name) return i; return -1; }
template <class L> juce::String pieceTab (const L& presets, int i, const char* own) { const int k = i - ((int) presets.size() - kSongs()); return k < 0 ? juce::String (own) : k < (int) moodSongs().size() || k >= (int) (moodSongs().size() + genreSongs().size()) ? "MOOD" : "GENERE"; }
}
