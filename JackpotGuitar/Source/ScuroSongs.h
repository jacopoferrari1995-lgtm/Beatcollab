#pragma once
// SCURO: i pezzi che contano di piu' per Lo. Frasi, hook e bassi scritti apposta (Idioms.h). Uno strumento porta il motivo, gli altri gli lasciano il buio intorno.
inline const std::vector<MoodSong>& scuroSongs()
{
    static const std::vector<MoodSong> S {
        { "SCURO | Sopraelevata", "Drill di Philly: tre su quattro, 808 che corre. Sol minore, intorno ai 146.", 7, MINORE, DRILL, TESO, 0.00f, 146, "1t:8 6t:4 1t:4", "F34 n", "8 r42", "M16 v" },
        { "SCURO | Retrobottega", "Boom bap da notte: il due diminuito al posto del quattro. Re minore, intorno ai 90.", 2, MINORE, BOOMBAP, NOTTURNO, 0.25f, 90, "1n:8 2s:4 x5s:4", "L12 p", "B r43", "A10 r" },
        { "SCURO | Montacarichi", "Memphis: un riff di nastro su una nota sola, poi il semitono. Fa frigio, intorno ai 132.", 5, FRIGIA, PHONK, TESO, 0.00f, 132, "1t:12 2t:4", "F32 p", "8 r44", "A16 l" },
        { "SCURO | Acqua ferma", "Cinematico: due accordi e una voce che si lamenta. Sib minore, intorno ai 68.", 10, MINORE, CINEMA, NOTTURNO, 0.00f, 68, "1a:8 6s:8", "F12 p", "S r30", "C14 f" },
        { "SCURO | Telecamera", "Trap frigia, la chitarra inciampa. Mib frigio, intorno ai 148.", 3, FRIGIA, TRAP, TESO, 0.00f, 148, "1t:8 2t:4 7t:4", "F28 n", "8 r14", "M27 c" },
        { "SCURO | Sangue freddo", "R&B scuro, chitarra pennata piano e quinto minore. Mi minore, intorno ai 66.", 4, MINORE, RNB, NOTTURNO, 0.10f, 66, "1n 4n 6s 5s", "R10 p j strum=0.6 density=0.3", "8 r40", "M23 r" },
        { "SCURO | Soffitta", "Lo-fi: quasi niente, la polvere e una nota che cade. La minore, intorno ai 74.", 9, MINORE, LOFI, NOTTURNO, 0.25f, 74, "1n:8 4n:4 6s:4", "F14 p", "B 23", "A5 l" },
        { "SCURO | Ferro", "Rage: power chord e allarme. Do# frigio, intorno ai 156.", 1, FRIGIA, RAGE, ENERGICO, 0.00f, 156, "1t:6 2t:2 1t:4 7t:4", "R5 c w", "S r34", "M28 p" },
        { "SCURO | Processione", "Lenta e solenne, ottave della sinistra. Do minore armonica, intorno ai 84.", 0, ARMONICA, CINEMA, TESO, 0.00f, 84, "1t:8 4t:4 5t:4", "A8 p", "S r24", "C15 f" },
        { "SCURO | Vicolo cieco", "Drill: un graffio verso l'alto e 808 che scivola. Sib minore armonica, intorno ai 142.", 10, ARMONICA, DRILL, TESO, 0.00f, 142, "1t:8 4t:2 5t:2 1t:4", "F31 n", "8 r41", "M22 v" },
        { "SCURO | Sigillo", "Otto battute prima di tornare a casa. Si minore, intorno ai 130.", 11, MINORE, TRAP, NOTTURNO, 0.00f, 130, "1t:8 6s:8 4a:8 x5t:8", "F30 n", "8 r45", "M23 g lh=1" },
        { "SCURO | Lupo", "Un accordo solo per tre battute, la lama sopra. Sol minore armonica, intorno ai 124.", 7, ARMONICA, TRAP, IPNOTICO, 0.00f, 124, "1t:12 5t:4", "L14 n", "8 r37", "F33 v" },
        { "SCURO | Cenere", "Emo rap: parte dal sesto, tesse e si ferma. Lab minore, intorno ai 140.", 8, MINORE, EMO, MALINCONICO, 0.00f, 140, "6s:4 1a:8 4a:4", "F27 a", "8 r14", "M15 f" },
        { "SCURO | Ultimo treno", "Boom bap con il pianto sul rhodes. Do minore, intorno ai 86.", 0, MINORE, BOOMBAP, MALINCONICO, 0.20f, 86, "1n:8 6s:4 5s:4", "A11 p", "B r43", "M24 r lh=1" },
    };
    return S;
}
