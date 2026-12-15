#pragma once
// CONSIGLI SUONO: con che chitarra (o strumento) far suonare la parte e che effetti darle, in base a genere, modo e pattern.
// Prima i dispositivi di Ableton, poi i plugin che hai (FabFilter, Baby Audio, Valhalla, Klanghelm, Kazrog, Arturia, soothe2).
#include "GtrEngine.h"

namespace gtr
{
struct Tip { juce::String title, instrument; juce::StringArray chain; };

inline Tip genreTip (int g)
{
    Tip t;
    switch (g)
    {
        case TRAP: case PLUGG:
            t.instrument = "Nylon o elettrica pulita, poi ovattata: deve sembrare un campione, non una chitarra in faccia";
            t.chain = { "EQ Eight: passa-alto 150 Hz, passa-basso 6-7 kHz",
                        "Saturazione morbida: Saturator Soft Sine 20%, oppure Baby Audio Super VHS (poco)",
                        "Riverbero lungo e scuro: Valhalla VintageVerb o Room, 2-3 s, hi cut 5 kHz, mandata 20%",
                        "Delay 1/4 col punto con ducking (Echo, o Comeback Kid)",
                        "Sidechain leggero dalla cassa: 2-3 dB" };
            break;
        case DRILL:
            t.instrument = "Nylon scura o elettrica pulita con tremolo";
            t.chain = { "Auto Pan in modalita' tremolo a 1/8 in terzina, profondita' 30-50%",
                        "EQ Eight: passa-alto 200 Hz, -3 dB a 3 kHz (meno pizzico)",
                        "Riverbero scuro e lungo (Valhalla Room/VintageVerb), predelay 30 ms",
                        "Un filo di Vinyl Distortion o Super VHS per la polvere" };
            break;
        case EMO: case MIDWEST:
            t.instrument = "Elettrica pulita brillante (single coil) o acustica in acciaio; midwest: pulita con un po' di compressione e corde alte";
            t.chain = { "Compressor 3-4 dB (o Klanghelm MJUC) per tenere le pennate uguali",
                        "Chorus-Ensemble leggero 15% per allargare",
                        "Riverbero plate medio (Valhalla Plate, 1,5 s)",
                        "Delay 1/8 col punto basso, 15%" };
            break;
        case RNB: case NEOSOUL: case GOSPEL:
            t.instrument = "Elettrica jazz o pulita suonata col pollice, tono chiuso";
            t.chain = { "EQ Eight: taglio a 250 Hz -2 dB, shelf alto -2 dB (piu' rotonda)",
                        "Saturazione calda: Kazrog True Iron o Klanghelm IVGI, poco",
                        "Chorus o phaser lento (Arturia Phaser BI-TRON / Chorus JUN-6) 20%",
                        "Riverbero room corto (Valhalla Room 0,8-1,2 s)" };
            break;
        case LOFI: case BOOMBAP:
            t.instrument = "Ovattata da cassetta: qualsiasi chitarra, poi 'rovinata' come un campione da vinile";
            t.chain = { "EQ Eight: passa-alto 200 Hz, passa-basso 4-5 kHz",
                        "Baby Audio Super VHS o Vinyl Distortion + Erosion leggera",
                        "Wow e flutter: Chorus-Ensemble in vibrato lento, oppure Arturia Tape MELLO-FI",
                        "Mono o quasi (Utility, Width 30%), riverbero corto e scuro" };
            break;
        case POP: case FOLK:
            t.instrument = "Acustica in acciaio (pop) o nylon (folk intimo)";
            t.chain = { "EQ Eight: passa-alto 90 Hz, -2 dB a 250 Hz, shelf +2 dB da 10 kHz (aria)",
                        "Compressor 3-5 dB, attacco medio (le pennate restano vive)",
                        "Riverbero room o plate corto, mandata 12-15%",
                        "Doppia: la stessa parte suonata due volte, pan sinistra e destra" };
            break;
        case REGGAETON: case LATIN: case AFRO: case AMAPIANO:
            t.instrument = "Nylon (latin, reggaeton) o elettrica pulita in palm mute (afro, highlife)";
            t.chain = { "EQ Eight: passa-alto 180 Hz, presenza +2 dB a 3 kHz",
                        "Delay 1/8 o 1/8 col punto, feedback basso, filtro passa-banda",
                        "Chorus leggero, pan un po' di lato",
                        "Sidechain dalla cassa 2-4 dB: il groove respira" };
            break;
        case ROCK:
            t.instrument = "Elettrica distorta (humbucker): crunch per gli accordi, piu' gain per il lead";
            t.chain = { "Amp (Lead o Heavy) + Cabinet 4x12, oppure Roar in modalita' Drive",
                        "EQ Eight dopo l'ampli: passa-alto 90 Hz, passa-basso 8 kHz, -2 dB a 400 Hz",
                        "Doppia traccia L/R per gli accordi",
                        "Riverbero room corto, quasi asciutto" };
            break;
        case FUNK:
            t.instrument = "Elettrica pulita, single coil, tono brillante e corto";
            t.chain = { "Compressor veloce 4-6 dB (o Pro-C 2 Punch)",
                        "Auto Filter in envelope follower come un wah",
                        "Chorus leggero, niente riverbero lungo" };
            break;
        case HOUSE: case GARAGE:
            t.instrument = "Elettrica pulita, stab corti";
            t.chain = { "Gate o volume corto: gli stab devono finire secchi",
                        "Chorus-Ensemble 20% + delay 1/8 col punto",
                        "Sidechain dalla cassa 4-6 dB, pompa a tempo" };
            break;
        case PHONK: case RAGE: case HYPERPOP:
            t.instrument = g == PHONK ? "Pulita o nylon, poi sporcata e lontana" : "Elettrica distorta e sintetica: piu' synth che chitarra";
            t.chain = { "Roar o FabFilter Saturn 2 (modalita' Heavy), poi EQ per togliere il fango a 300 Hz",
                        "Pedal (Fuzz) per il ronzio, oppure Redux per il bitcrush",
                        "Shifter a +12 mescolato al 20% (hyperpop) o Chorus largo (rage)",
                        "OTT (Multiband Dynamics preset) per farla stare in faccia",
                        "Sidechain forte dalla cassa e dall'808" };
            break;
        case SHOEGAZE:
            t.instrument = "Muro di chitarre: elettrica con fuzz e riverbero enorme";
            t.chain = { "Pedal Fuzz o Roar, gain alto, tono scuro",
                        "Hybrid Reverb o Valhalla Shimmer: 6-10 s, mix 40-60%",
                        "Chorus profondo e delay lungo con modulazione",
                        "Reverse reverb sulle entrate (bounce, gira la clip, riverbero, rigira)" };
            break;
        case CINEMA:
            t.instrument = "Elettrica pulita con attacco sfumato (volume swell) o acustica lontana";
            t.chain = { "Swell: Auto Filter/Utility con inviluppo lento, o Compressor con attacco lungo",
                        "Valhalla Shimmer o Hybrid Reverb lungo (4-8 s)",
                        "Delay 1/4 col punto ping-pong, 25%" };
            break;
        default:   // SPERIMENTALE
            t.instrument = "Chitarra preparata o glitch: pulita, poi fatta a pezzi dagli effetti";
            t.chain = { "Beat Repeat (interval 1/2, grid 1/16-1/32, chance 30%)",
                        "Grain Delay o Spectral Time (freeze) sulle note lunghe",
                        "Reverse e pitch: Shifter con automazione",
                        "Riverbero dentro un gate: code che si interrompono" };
            break;
    }
    return t;
}

// aggiustamenti per il modo e il pattern (si sommano al consiglio del genere)
inline juce::StringArray partTips (int mode, int pattern, int layer)
{
    juce::StringArray a;
    if (mode == LEAD || layer == 2)
    {
        a.add ("Lead: un po' di drive (Saturator Medium Curve o Saturn 2 Tube) per farla cantare sopra il resto");
        a.add ("Lead: delay 1/4 col punto con ducking + riverbero piu' lungo degli accordi, pan al centro");
        if (pattern == 6) a.add ("SPAZIO: volume swell in entrata e riverbero lungo, poche note");
        if (pattern == 7) a.add ("RIFF: tienila piu' asciutta e corta, il riff deve stare a tempo col beat");
        if (pattern == 8) a.add ("SPERIMENTALE: Beat Repeat o Grain Delay a tratti, automatizzali");
        if (pattern == 9) a.add ("PLUGG: registro alto, passa-alto a 400 Hz, un riverbero chiaro: suona come una campanella");
        if (pattern == 10) a.add ("EMO: elettrica pulita con un filo di chorus, lasciala suonare");
    }
    else if (mode == ARPEGGIO || layer == 1)
    {
        a.add ("Arpeggio: pan a destra 30-50%, passa-alto piu' alto della base (250 Hz) per non pestarsi");
        a.add ("Arpeggio: un chorus leggero e il delay 1/8 lo fanno sembrare fingerstyle registrato");
    }
    else if (mode == ACCORDI || mode == RITMICA || layer == 0)
    {
        if (layer == 0) a.add ("Base: pan a sinistra, e' lei che tiene l'armonia: meno effetti delle altre");
        if (mode == ACCORDI && pattern == 8) a.add ("SWELL: riverbero lungo e compressore lento, diventa un pad");
        if (mode == ACCORDI && pattern == 9) a.add ("GLITCH: Beat Repeat sopra, o lascia le raffiche e aggiungi un gate a 1/16");
        if (mode == ACCORDI && pattern == 10) a.add ("POLIRITMO: delay 1/8 col punto per rendere il gioco ancora piu' ipnotico");
        if (mode == ACCORDI && pattern == 11) a.add ("CAMPANE ALTE: elettrica pulita, chorus e riverbero chiaro, passa-alto 300 Hz");
        if (mode == RITMICA && pattern == 5) a.add ("PALM MUTE: va con la chitarra distorta (Amp + Cabinet o Roar)");
    }
    return a;
}
}
