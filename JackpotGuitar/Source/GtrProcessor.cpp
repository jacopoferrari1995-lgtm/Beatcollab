#include <juce_audio_formats/juce_audio_formats.h>
#include "MoodSongs.h"
#include "GtrProcessor.h"
#include "GtrEditor.h"

namespace gtr
{
juce::File presetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Guitar Preset");
    d.createDirectory(); return d;
}
static const char* kGenIds[] = { "key", "scale", "genre", "mode", "pat", "vstyle", "tuning", "bars", "perBar", "color", "pos", "density", "dyn", "strum", "human", "swing", "ring", "emb", "tech", "borrow", "mood", "rest", "lyBase", "lyArp", "lyLead", "arpFig", "arpRit", "arpRot", "vary", "octave", "half", "rel", "relAmt" };

// preset: gruppo | nome. Ogni preset e' una parte completa (giro, modo, suonata, suono); il giro parte dal grado indicato
// i pezzi per mood (MoodSongs.h): stesso nome e stesso giro in Guitar, Bass e Piano
static void addSongs (std::vector<GPreset>& v)
{
    for (int si = 0; si < kSongs(); ++si)
    {
        const auto& s = songOf (si);
        auto p = songBase (s); const auto t = songTok (s.g); const char m = (char) t[0][0]; const int n = t[0].substring (1).getIntValue(); int body = NYLON, vs = V_OPEN;
        for (int i = 1; i < t.size(); ++i) if (t[i].length() == 1) switch (t[i][0]) { case 'n': body = NYLON; break; case 'a': body = ACUSTICA; break; case 'p': body = PULITA; break; case 'c': body = CRUNCH; break; case 'b': vs = V_BARRE; break; case 't': vs = V_TRIAD; break; case 'w': vs = V_POWER; break; case 'j': vs = V_JAZZ; break; default: break; }
        const bool air = s.mood == SOGNANTE || s.mood == NOTTURNO || s.genre == CINEMA || s.genre == SHOEGAZE, lead = m == 'L';
        auto add = [&p] (const char* k, float x) { p.push_back ({ k, x }); };
        add ("mode", (float) (m == 'A' ? ACCORDI : m == 'R' ? RITMICA : m == 'F' ? ARPEGGIO : LEAD)); if (m == 'F') { add ("arpFig", (float) (kFigs0 + n)); add ("pat", 1); } else add ("pat", (float) n);
        add ("body", (float) body); add ("vstyle", (float) vs); add ("pos", lead ? 5.0f : vs == V_JAZZ || vs == V_TRIAD ? 5.0f : 2.0f); add ("ring", m == 'F' ? 0.8f : air ? 0.85f : 0.65f); add ("space", air ? 0.45f : body == CRUNCH ? 0.2f : 0.3f); add ("dyn", 0.65f); if (body == CRUNCH) add ("drive", 0.55f); if (lead) add ("tech", 0.4f);
        for (int i = 1; i < t.size(); ++i) for (auto* k : { "strum", "density" }) if (t[i].startsWith (juce::String (k) + "=")) add (k, t[i].fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        v.push_back ({ s.name, s.note, p, {}, s.giro });
    }
}

const std::vector<GPreset>& presets()
{
    using V = std::vector<std::pair<const char*, float>>;
    static const std::vector<GPreset> P = [] { std::vector<GPreset> v {
        { "INIT | Giro base", "Arpeggio trap su La minore, i - VI - III - VII, nylon. Il punto di partenza neutro.", V {}, { 0, 5, 2, 6 } },
        { "COMPOSIZIONE | Trap a tre chitarre", "Accordi pizzicati a sinistra, arpeggio triste in alto a destra, melodia cantabile al centro. 8 battute.",
          V { { "key", 9 }, { "scale", MINORE }, { "genre", TRAP }, { "mood", MALINCONICO }, { "mode", COMPOSIZIONE }, { "lyBase", 7 }, { "lyArp", 2 }, { "lyLead", 1 }, { "bars", 3 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "ring", 0.75f }, { "body", NYLON }, { "space", 0.3f } }, { 0, 5, 2, 6 } },
        { "COMPOSIZIONE | R&B notte", "Neo soul a sinistra, roll morbido a destra, run al centro. Fa maggiore ii - V - I.",
          V { { "key", 5 }, { "scale", MAGGIORE }, { "genre", RNB }, { "mood", CALDO }, { "mode", COMPOSIZIONE }, { "lyBase", 4 }, { "lyArp", 7 }, { "lyLead", 4 }, { "bars", 3 }, { "vstyle", V_JAZZ }, { "pos", 3 }, { "color", 3 }, { "swing", 0.2f }, { "body", PULITA }, { "space", 0.35f } }, { 1, 4, 0, 0 } },
        { "COMPOSIZIONE | Pop acustico", "Pennata pop a sinistra, fingerpicking in alto a destra, melodia al centro. Sol maggiore.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", POP }, { "mood", APERTO }, { "mode", COMPOSIZIONE }, { "lyBase", 8 }, { "lyArp", 4 }, { "lyLead", 1 }, { "bars", 3 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "body", ACUSTICA } }, { 0, 4, 5, 3 } },
        { "MELODIA | Cantabile", "Melodia da cantare su 8 battute: domanda e risposta, il motivo torna, note d'arrivo sugli accordi, respiri. Elettrica pulita.",
          V { { "key", 9 }, { "scale", MINORE }, { "genre", POP }, { "mood", MALINCONICO }, { "mode", LEAD }, { "pat", 0 }, { "bars", 3 }, { "pos", 5 }, { "tech", 0.35f }, { "density", 0.5f }, { "rest", 0.35f }, { "body", PULITA }, { "space", 0.3f }, { "width", 0.3f } }, { 0, 5, 2, 6 } },
        { "MELODIA | Aperta in maggiore", "Linea cantabile in Sol maggiore, arco che sale nella seconda frase. Nylon.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", POP }, { "mood", APERTO }, { "mode", LEAD }, { "pat", 0 }, { "bars", 3 }, { "pos", 4 }, { "tech", 0.3f }, { "density", 0.45f }, { "body", NYLON } }, { 0, 4, 5, 3 } },
        { "MOOD | Ipnotico", "Due accordi, un arpeggio che gira sempre uguale con la nota alta ferma. Per loop trap e drill lenti.",
          V { { "key", 1 }, { "scale", MINORE }, { "genre", TRAP }, { "mood", IPNOTICO }, { "mode", ARPEGGIO }, { "pat", 1 }, { "bars", 3 }, { "vstyle", V_OPEN }, { "pos", 4 }, { "ring", 0.8f }, { "density", 0.55f }, { "body", NYLON }, { "rest", 0.0f }, { "space", 0.3f } }, { 0, 5 } },
        { "MOOD | Aperto", "Corde a vuoto, sus e add9, note comuni che restano in cima. Acustica.",
          V { { "key", 4 }, { "scale", MAGGIORE }, { "genre", FOLK }, { "mood", APERTO }, { "mode", ARPEGGIO }, { "pat", 3 }, { "bars", 3 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "ring", 0.85f }, { "body", ACUSTICA }, { "width", 0.5f } }, { 0, 4, 5, 3 } },
        { "MOOD | Sognante", "Accordi di nona sfogliati, un accordo ogni due battute, molto spazio. Elettrica pulita con plate.",
          V { { "key", 5 }, { "scale", MAGGIORE }, { "genre", LOFI }, { "mood", SOGNANTE }, { "mode", ARPEGGIO }, { "pat", 6 }, { "bars", 3 }, { "perBar", 2 }, { "vstyle", V_JAZZ }, { "pos", 5 }, { "ring", 0.9f }, { "body", PULITA }, { "rest", 0.5f }, { "space", 0.45f } }, { 3, 2, 1, 0 } },
        { "MOOD | Teso", "Ritmica stretta e bassa, stoppate a fine frase. Re frigio.",
          V { { "key", 2 }, { "scale", FRIGIA }, { "genre", DRILL }, { "mood", TESO }, { "mode", RITMICA }, { "pat", 5 }, { "bars", 2 }, { "vstyle", V_POWER }, { "pos", 5 }, { "body", CRUNCH }, { "drive", 0.45f } }, { 0, 1, 0, 6 } },
        { "TRAP | Triste in La minore", "Arpeggio lento sulle corde a vuoto, le note si lasciano suonare. Il classico loop di chitarra trap.",
          V { { "key", 9 }, { "scale", MINORE }, { "genre", TRAP }, { "mode", ARPEGGIO }, { "pat", 1 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "ring", 0.85f }, { "emb", 0.35f }, { "density", 0.55f }, { "body", NYLON }, { "space", 0.3f } }, { 0, 5, 2, 6 } },
        { "TRAP | Notte in salita", "Arpeggio in sedicesimi su e giu', Do minore con il VI e il VII: cupo e in movimento.",
          V { { "key", 0 }, { "scale", MINORE }, { "genre", TRAP }, { "mode", ARPEGGIO }, { "pat", 0 }, { "vstyle", V_BARRE }, { "pos", 3 }, { "ring", 0.6f }, { "density", 0.7f }, { "body", NYLON }, { "space", 0.35f } }, { 0, 5, 6, 4 } },
        { "TRAP | Lead scuro", "Melodia lenta con bend, pre-bend e vibrato in Mi minore, pentatonica. Da mettere sopra un loop di accordi.",
          V { { "key", 4 }, { "scale", MINORE }, { "genre", TRAP }, { "mode", LEAD }, { "pat", 1 }, { "pos", 7 }, { "tech", 0.7f }, { "density", 0.45f }, { "body", PULITA }, { "space", 0.45f }, { "width", 0.4f } }, { 0, 5, 2, 6 } },
        { "DRILL | Armonica minore", "Terzine scure in Do# armonica minore: il V maggiore e' gia' nella scala.",
          V { { "key", 1 }, { "scale", ARMONICA }, { "genre", DRILL }, { "mode", ARPEGGIO }, { "pat", 5 }, { "vstyle", V_BARRE }, { "pos", 4 }, { "ring", 0.6f }, { "density", 0.6f }, { "body", NYLON }, { "space", 0.3f } }, { 0, 5, 4, 0 } },
        { "DRILL | Lead in terzine", "Frasi in terzine con scivolate d'entrata, armonica minore. Il suono delle chitarre drill UK / NY.",
          V { { "key", 6 }, { "scale", ARMONICA }, { "genre", DRILL }, { "mode", LEAD }, { "pat", 2 }, { "pos", 5 }, { "tech", 0.6f }, { "density", 0.55f }, { "body", NYLON }, { "space", 0.3f } }, { 0, 5, 4, 0 } },
        { "EMO RAP | Ballata 6/8", "Arpeggio in 6/8 (terzine) su VI - VII - i, acustica. Il suono emo rap.",
          V { { "key", 4 }, { "scale", MINORE }, { "genre", EMO }, { "mode", ARPEGGIO }, { "pat", 4 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "ring", 0.8f }, { "color", 3 }, { "body", ACUSTICA }, { "space", 0.3f } }, { 5, 6, 0, 0 } },
        { "EMO RAP | Pop punk", "Power chord in palm mute che si aprono a fine battuta, distorsione: pop punk / emo.",
          V { { "key", 4 }, { "scale", MINORE }, { "genre", EMO }, { "mode", RITMICA }, { "pat", 5 }, { "vstyle", V_POWER }, { "pos", 2 }, { "density", 0.6f }, { "body", CRUNCH }, { "drive", 0.6f }, { "width", 0.7f } }, { 0, 5, 2, 6 } },
        { "R&B | Neo soul", "Accordi di nona sfogliati, la nota alta arriva con hammer-on e scivolate. ii - V - I in Fa.",
          V { { "key", 5 }, { "scale", MAGGIORE }, { "genre", RNB }, { "mode", ACCORDI }, { "pat", 3 }, { "vstyle", V_JAZZ }, { "color", 2 }, { "pos", 5 }, { "emb", 0.7f }, { "density", 0.6f }, { "body", PULITA }, { "tone", 0.4f }, { "space", 0.35f } }, { 1, 4, 0, 0 } },
        { "R&B | Stab", "Colpi corti di settima sulle corde alte, sincopati. Mi bemolle maggiore, IV - iii - vi - I.",
          V { { "key", 3 }, { "scale", MAGGIORE }, { "genre", RNB }, { "mode", ACCORDI }, { "pat", 2 }, { "vstyle", V_TRIAD }, { "color", 1 }, { "pos", 6 }, { "density", 0.6f }, { "swing", 0.25f }, { "body", PULITA }, { "space", 0.25f } }, { 3, 2, 5, 0 } },
        { "R&B | Arpeggio morbido", "Accordo sfogliato e note sparse, none. Re minore dorico.",
          V { { "key", 2 }, { "scale", DORICA }, { "genre", RNB }, { "mode", ARPEGGIO }, { "pat", 6 }, { "vstyle", V_JAZZ }, { "color", 2 }, { "pos", 5 }, { "ring", 0.75f }, { "swing", 0.2f }, { "body", PULITA }, { "space", 0.35f } }, { 0, 3, 0, 3 } },
        { "R&B | Run", "Lead con corse in sedicesimi, legati (hammer-on e pull-off) che finiscono sulla nota dell'accordo.",
          V { { "key", 5 }, { "scale", MAGGIORE }, { "genre", RNB }, { "mode", LEAD }, { "pat", 3 }, { "pos", 8 }, { "tech", 0.65f }, { "density", 0.55f }, { "body", PULITA }, { "space", 0.3f } }, { 1, 4, 0, 0 } },
        { "POP | Acustica", "Pennata giu' - giu' su - su giu' su su accordi aperti, Sol maggiore I - V - vi - IV.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", POP }, { "mode", RITMICA }, { "pat", 0 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "color", 3 }, { "density", 0.55f }, { "body", ACUSTICA }, { "width", 0.5f } }, { 0, 4, 5, 3 } },
        { "POP | Ballata", "Pennate larghe sulla battuta, acustica: per le strofe.",
          V { { "key", 2 }, { "scale", MAGGIORE }, { "genre", POP }, { "mode", RITMICA }, { "pat", 1 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "density", 0.45f }, { "strum", 0.5f }, { "body", ACUSTICA }, { "space", 0.3f } }, { 5, 3, 0, 4 } },
        { "REGGAETON | Dembow", "Pennate sul ritmo del dembow (3+3+2), nylon, La minore.",
          V { { "key", 9 }, { "scale", MINORE }, { "genre", REGGAETON }, { "mode", RITMICA }, { "pat", 3 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "density", 0.55f }, { "body", NYLON }, { "space", 0.25f } }, { 0, 5, 2, 6 } },
        { "REGGAETON | Lead latino", "Melodia sincopata 3-3-2 con doppie note in terza, nylon.",
          V { { "key", 9 }, { "scale", MINORE }, { "genre", REGGAETON }, { "mode", LEAD }, { "pat", 5 }, { "pos", 5 }, { "tech", 0.5f }, { "body", NYLON }, { "space", 0.3f } }, { 0, 5, 2, 6 } },
        { "AFRO | Highlife", "Arpeggio intrecciato sulle corde alte, elettrica pulita. Do maggiore I - IV - vi - V.",
          V { { "key", 0 }, { "scale", MAGGIORE }, { "genre", AFRO }, { "mode", ARPEGGIO }, { "pat", 7 }, { "vstyle", V_TRIAD }, { "pos", 5 }, { "ring", 0.35f }, { "density", 0.65f }, { "swing", 0.15f }, { "body", PULITA }, { "space", 0.25f } }, { 0, 3, 5, 4 } },
        { "AFRO | Pennate", "Pennate leggere in sedicesimi sulle corde alte, afrobeats.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", AFRO }, { "mode", RITMICA }, { "pat", 6 }, { "vstyle", V_TRIAD }, { "pos", 7 }, { "density", 0.55f }, { "swing", 0.2f }, { "body", PULITA } }, { 1, 4, 0, 0 } },
        { "BOOM BAP | Jazz", "Accordi di settima suonati su 1 e 3, voicing jazz, elettrica scura. ii - V - I - vi in Si bemolle.",
          V { { "key", 10 }, { "scale", MAGGIORE }, { "genre", BOOMBAP }, { "mode", ACCORDI }, { "pat", 1 }, { "vstyle", V_JAZZ }, { "color", 1 }, { "pos", 5 }, { "swing", 0.35f }, { "body", PULITA }, { "tone", 0.3f }, { "space", 0.3f } }, { 1, 4, 0, 5 } },
        { "LO-FI | Accordi", "Accordi di nona sfogliati lenti, swing, nylon scuro.",
          V { { "key", 5 }, { "scale", MAGGIORE }, { "genre", LOFI }, { "mode", ACCORDI }, { "pat", 4 }, { "vstyle", V_JAZZ }, { "color", 2 }, { "pos", 5 }, { "density", 0.7f }, { "swing", 0.4f }, { "body", NYLON }, { "tone", 0.35f }, { "space", 0.4f } }, { 1, 4, 0, 5 } },
        { "FUNK | Chicken scratch", "Sedicesimi stoppati con colpi secchi di triade, misolidio.",
          V { { "key", 4 }, { "scale", MISOLIDIA }, { "genre", FUNK }, { "mode", RITMICA }, { "pat", 4 }, { "vstyle", V_TRIAD }, { "color", 1 }, { "pos", 7 }, { "density", 0.6f }, { "strum", 0.15f }, { "body", PULITA }, { "tone", 0.65f } }, { 0, 3, 0, 3 } },
        { "FOLK | Travis", "Fingerpicking Travis: il pollice alterna i bassi, le dita in levare. Sol maggiore.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", FOLK }, { "mode", ARPEGGIO }, { "pat", 2 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "ring", 0.7f }, { "body", ACUSTICA }, { "space", 0.2f } }, { 0, 3, 0, 4 } },
        { "FOLK | Basso e pennata", "Basso sul tempo e pennata in levare (boom-chick), acustica.",
          V { { "key", 2 }, { "scale", MAGGIORE }, { "genre", FOLK }, { "mode", RITMICA }, { "pat", 8 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "body", ACUSTICA } }, { 0, 4, 5, 3 } },
        { "ROCK | Palm mute", "Power chord in palm mute in ottavi, crunch.",
          V { { "key", 9 }, { "scale", MINORE }, { "genre", ROCK }, { "mode", RITMICA }, { "pat", 5 }, { "vstyle", V_POWER }, { "pos", 5 }, { "density", 0.5f }, { "body", CRUNCH }, { "drive", 0.7f }, { "width", 0.7f } }, { 0, 6, 3, 0 } },
        { "BLUES | Lead", "Lead pentatonico con bend, doppie note e vibrato, La minore, crunch leggero.",
          V { { "key", 9 }, { "scale", MINORE }, { "genre", ROCK }, { "mode", LEAD }, { "pat", 4 }, { "pos", 5 }, { "tech", 0.75f }, { "body", CRUNCH }, { "drive", 0.35f }, { "space", 0.3f } }, { 0, 3, 0, 4 } },
        { "LATIN | Romanza", "Arpeggio classico su nylon, i - iv - V - i con il V preso dall'armonica (interscambio).",
          V { { "key", 4 }, { "scale", MINORE }, { "genre", LATIN }, { "mode", ARPEGGIO }, { "pat", 8 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "ring", 0.7f }, { "body", NYLON }, { "space", 0.3f } }, { 0, 3, 14, 0 } },
        { "REGGAE | Skank", "Il colpo in levare stoppato subito, elettrica pulita.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", POP }, { "mode", RITMICA }, { "pat", 2 }, { "vstyle", V_TRIAD }, { "pos", 7 }, { "density", 0.45f }, { "body", PULITA }, { "space", 0.3f } }, { 0, 3, 4, 3 } },
        { "6/8 | Pennate in terzine", "Pennate in 12/8, acustica: ballate e trap lente.",
          V { { "key", 2 }, { "scale", MINORE }, { "genre", EMO }, { "mode", RITMICA }, { "pat", 7 }, { "vstyle", V_OPEN }, { "pos", 2 }, { "body", ACUSTICA }, { "space", 0.3f } }, { 0, 5, 2, 6 } },
        // ---- nuovi: sincopi, spinte, sperimentali
        { "TRAP | Spinta e riff ribattuto", "Accordi che arrivano un sedicesimo prima, arpeggio triste, lead a riff ribattuto. Composizione di 8 battute.",
          V { { "key", 11 }, { "scale", MINORE }, { "genre", TRAP }, { "mood", MALINCONICO }, { "mode", COMPOSIZIONE }, { "lyBase", (float) lyBaseChoice (7) }, { "lyArp", 2 }, { "lyLead", 8 }, { "bars", 3 }, { "vstyle", V_OPEN }, { "pos", 3 }, { "body", NYLON }, { "space", 0.3f } }, { 0, 5, 2, 6 } },
        { "R&B | Melodia sincopata", "Melodia che entra dopo l'uno, anticipa gli accordi e usa le none. Neo soul in Re# maggiore.",
          V { { "key", 3 }, { "scale", MAGGIORE }, { "genre", NEOSOUL }, { "mode", LEAD }, { "pat", 0 }, { "bars", 3 }, { "pos", 5 }, { "tech", 0.5f }, { "swing", 0.2f }, { "body", PULITA }, { "space", 0.3f } }, { 1, 4, 0, 5 } },
        { "PLUGG | Campanella alta", "Lead in alto, ottavi rimbalzanti e note ribattute, come una campanella.",
          V { { "key", 0 }, { "scale", MAGGIORE }, { "genre", PLUGG }, { "mode", LEAD }, { "pat", 9 }, { "bars", 3 }, { "pos", 7 }, { "tech", 0.3f }, { "body", PULITA }, { "space", 0.4f } }, { 0, 5, 3, 4 } },
        { "MIDWEST EMO | Campane e none", "Campane sulle corde alte, cascata in alto, lead emo che salta. Accordi di nona.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", MIDWEST }, { "mood", APERTO }, { "mode", COMPOSIZIONE }, { "lyBase", (float) lyBaseChoice (11) }, { "lyArp", 10 }, { "lyLead", 11 }, { "bars", 3 }, { "vstyle", V_TRIAD }, { "color", 3 }, { "pos", 4 }, { "body", PULITA } }, { 3, 4, 2, 5 } },
        { "RAGE | Riff in faccia", "Riff corto che si ripete e martella, chitarra crunch.",
          V { { "key", 1 }, { "scale", MINORE }, { "genre", RAGE }, { "mode", LEAD }, { "pat", 7 }, { "bars", 2 }, { "pos", 5 }, { "tech", 0.5f }, { "body", CRUNCH }, { "drive", 0.6f } }, { 0, 0, 5, 4 } },
        { "HYPERPOP | Spinta distorta", "Power chord che spingono, distorte e in avanti.",
          V { { "key", 1 }, { "scale", MAGGIORE }, { "genre", HYPERPOP }, { "mode", ACCORDI }, { "pat", 7 }, { "bars", 2 }, { "vstyle", V_POWER }, { "pos", 3 }, { "body", CRUNCH }, { "drive", 0.7f } }, { 0, 4, 5, 3 } },
        { "SHOEGAZE | Muro che cresce", "Pennate che crescono come un volume che sale, accordi sospesi, tanto riverbero.",
          V { { "key", 4 }, { "scale", MAGGIORE }, { "genre", SHOEGAZE }, { "mode", ACCORDI }, { "pat", 8 }, { "bars", 3 }, { "perBar", 2 }, { "vstyle", V_OPEN }, { "color", 4 }, { "body", CRUNCH }, { "drive", 0.5f }, { "space", 0.7f } }, { 0, 3 } },
        { "CINEMATICO | Spazio", "Poche note lunghe che saltano di quinta e di sesta, tanto respiro.",
          V { { "key", 2 }, { "scale", MINORE }, { "genre", CINEMA }, { "mode", LEAD }, { "pat", 6 }, { "bars", 3 }, { "pos", 5 }, { "tech", 0.4f }, { "body", PULITA }, { "space", 0.7f } }, { 0, 5, 2, 6 } },
        { "AFRO | Poliritmo highlife", "Colpi ogni tre sedicesimi sopra il 4/4, triadi alte: il giro gira da solo.",
          V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", AFRO }, { "mode", ACCORDI }, { "pat", 10 }, { "bars", 2 }, { "vstyle", V_TRIAD }, { "pos", 7 }, { "body", PULITA } }, { 0, 3, 5, 4 } },
        { "SPERIMENTALE | Glitch e silenzi", "L'accordo, poi raffiche a trentaduesimi e stacchi. Giro che oscilla di un semitono.",
          V { { "key", 4 }, { "scale", FRIGIA }, { "genre", SPERIMENTALE }, { "mode", ACCORDI }, { "pat", 9 }, { "bars", 2 }, { "vstyle", V_TRIAD }, { "pos", 5 }, { "body", PULITA }, { "space", 0.5f } }, { 0, 1, 0, 1 } },
        { "SPERIMENTALE | Poliritmo dorico", "Poliritmo 3/16 su un giro dorico, nylon: ipnotico e storto.",
          V { { "key", 9 }, { "scale", DORICA }, { "genre", SPERIMENTALE }, { "mode", ACCORDI }, { "pat", 10 }, { "bars", 3 }, { "vstyle", V_OPEN }, { "pos", 3 }, { "body", NYLON } }, { 0, 4, 1, 5 } },
        { "SPERIMENTALE | Lead a gruppi dispari", "Melodia a gruppi di 3 e di 5 sedicesimi, salti larghi e tensioni.",
          V { { "key", 2 }, { "scale", FRIGIA }, { "genre", SPERIMENTALE }, { "mode", LEAD }, { "pat", 8 }, { "bars", 3 }, { "pos", 5 }, { "tech", 0.6f }, { "body", PULITA }, { "space", 0.4f } }, { 0, 1, 0, 6 } },
        { "FRASI | Trap sospesa", "Arpeggio scritto di due battute: la corda acuta si appoggia e risolve.", V { { "key", 1 }, { "genre", TRAP }, { "mode", ARPEGGIO }, { "arpFig", kFigs0 + 1 }, { "bars", 3 }, { "ring", 0.8f }, { "human", 0.45f }, { "space", 0.35f }, { "body", NYLON } }, { 0, 5, 2, 6 } },
        { "FRASI | Ballata a dita", "Ottavi a dita, la melodia sta sulla corda acuta.", V { { "key", 7 }, { "scale", MAGGIORE }, { "genre", POP }, { "mode", ARPEGGIO }, { "arpFig", kFigs0 }, { "bars", 3 }, { "ring", 0.85f }, { "human", 0.45f }, { "space", 0.3f }, { "body", ACUSTICA } }, { 0, 4, 5, 3 } },
        { "FRASI | Pedale che canta", "Sedicesimi continui, si muove solo la corda acuta.", V { { "key", 11 }, { "genre", CINEMA }, { "mode", ARPEGGIO }, { "arpFig", kFigs0 + 7 }, { "bars", 3 }, { "ring", 0.75f }, { "human", 0.4f }, { "space", 0.45f }, { "body", PULITA } }, { 0, 5, 2, 6 } },
        { "FRASI | R&B hammer-on", "Bicordi in levare e risposta con hammer-on.", V { { "key", 3 }, { "scale", MAGGIORE }, { "genre", RNB }, { "mode", ARPEGGIO }, { "arpFig", kFigs0 + 8 }, { "bars", 3 }, { "ring", 0.6f }, { "swing", 0.2f }, { "human", 0.5f }, { "body", PULITA } }, { 3, 2, 1, 0 } },
        { "MELODIA | Hook", "Un motivo di due battute che ritorna sugli accordi. VARIA cambia hook.", V { { "key", 9 }, { "genre", TRAP }, { "mode", LEAD }, { "pat", 11 }, { "bars", 3 }, { "pos", 5 }, { "tech", 0.4f }, { "human", 0.45f }, { "space", 0.35f }, { "body", NYLON } }, { 0, 5, 2, 6 } },
    }; addSongs (v); return v; }();
    return P;
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto ch = [&] (const char* id, const char* nm, StringArray items, int def) { p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, nm, items, def)); };
    auto fl = [&] (const char* id, const char* nm, float def, float lo = 0, float hi = 1) { p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm, NormalisableRange<float> (lo, hi), def)); };
    auto bo = [&] (const char* id, const char* nm, bool def) { p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, nm, def)); };
    StringArray keys; for (int i = 0; i < 12; ++i) keys.add (noteName (i));
    StringArray sc; for (int i = 0; i < kScales; ++i) sc.add (scaleName (i));
    StringArray gn; for (int i = 0; i < kGenres; ++i) gn.add (genreName (i));
    StringArray md; for (int i = 0; i < kModes; ++i) md.add (modeName (i));
    StringArray vs; for (int i = 0; i < kVStyles; ++i) vs.add (vstyleName (i));
    StringArray tu; for (int i = 0; i < kTunings; ++i) tu.add (tuningName (i));
    StringArray bd; for (int i = 0; i < kBodies; ++i) bd.add (bodyName (i));
    ch ("key", "Tonalita'", keys, 9); ch ("scale", "Scala", sc, MINORE); ch ("genre", "Genere", gn, TRAP); ch ("mode", "Modo", md, ARPEGGIO);
    { StringArray a; for (int i = 1; i <= 22; ++i) a.add (String (i)); ch ("pat", "Pattern", a, 1); }
    ch ("lyBase", "Base", lyBaseNames(), 2);
    { StringArray a { "OFF" }; for (auto& n : patternNames (ARPEGGIO)) a.add (n); ch ("lyArp", "Arpeggio", a, 2); }
    { StringArray l { "OFF" }; for (auto& n : patternNames (LEAD)) l.add (n); ch ("lyLead", "Lead", l, 1); }
    { StringArray f; for (int i = 0; i < kFigs; ++i) f.add (figOf (i).name); ch ("arpFig", "Figura", f, 6); }
    { StringArray r; for (int i = 0; i < kRits; ++i) r.add (ritOf (i).name); ch ("arpRit", "Ritmo", r, 0); }
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "arpRot", 1 }, "Partenza", 0, 7, 0));
    ch ("vstyle", "Voicing", vs, V_OPEN); ch ("tuning", "Accordatura", tu, STANDARD);
    ch ("rel", "Ascolto: relazione", { "AUTO", "INCASTRO", "RISPONDE", "SOSTIENE" }, 0); fl ("relAmt", "Ascolto: quanto", 0.7f); ch ("bars", "Battute", { "1", "2", "4", "8", "16" }, 2); ch ("perBar", "Accordi per battuta", { "1", "2", "1/2" }, 0);
    { StringArray mo; for (int i = 0; i < kMoods; ++i) mo.add (moodName (i)); ch ("mood", "Mood", mo, 0); }
    fl ("rest", "Pause", 0.3f);
    ch ("color", "Colore", { "AUTO", "TRIADI", "SETTIME", "NONE", "SUS / ADD9" }, 0);
    bo ("half", "Half time", false);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "pos", 1 }, "Posizione", 0, 12, 2));
    fl ("density", "Densita'", 0.5f); fl ("dyn", "Dinamica", 0.6f); fl ("strum", "Pennata", 0.35f); fl ("human", "Umano", 0.4f); fl ("swing", "Swing", 0.0f);
    fl ("ring", "Risuona", 0.7f); fl ("emb", "Abbellimenti", 0.3f); fl ("tech", "Tecnica", 0.5f); fl ("borrow", "Interscambio", 0.0f); fl ("vary", "Variazione", 0.45f);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Ottava", -2, 2, 0));
    ch ("body", "Suono", bd, NYLON); fl ("tone", "Tono", 0.5f); fl ("bodyAmt", "Corpo", 0.6f); fl ("drive", "Drive", 0.5f); fl ("space", "Spazio", 0.25f); fl ("width", "Larghezza", 0.3f);
    fl ("vol", "Volume", 0.0f, -36.0f, 6.0f);
    bo ("listen", "Suono acceso", true); bo ("live", "Giro in play", true); bo ("midiOut", "MIDI out", true); bo ("chStr", "Canale per corda", false); bo ("play", "Prova", false); bo ("keys", "Tasti = accordi", false);
    return { p.begin(), p.end() };
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "PARAMS", layout())
{
    for (auto* id : kGenIds) apvts.addParameterListener (id, this);
    apvts.state.setProperty ("prog", "0,5,2,6", nullptr); apvts.state.setProperty ("seed", 1, nullptr);
    apvts.state.setProperty ("seedB", 1, nullptr); apvts.state.setProperty ("seedA", 2, nullptr); apvts.state.setProperty ("seedL", 3, nullptr);
    apvts.state.addListener (this);
    inStr.fill (-1);
    regenerate();
}
Processor::~Processor() { cancelPendingUpdate(); apvts.state.removeListener (this); for (auto* id : kGenIds) apvts.removeParameterListener (id, this); }
void Processor::parameterChanged (const juce::String&, float) { triggerAsyncUpdate(); }

std::vector<int> Processor::prog() const
{
    std::vector<int> r; for (auto& t : juce::StringArray::fromTokens (apvts.state.getProperty ("prog", "0,5,2,6").toString(), ",", "")) if (t.trim().isNotEmpty()) r.push_back (juce::jlimit (0, 1299, t.getIntValue()));
    if (r.empty()) r = { 0, 5, 2, 6 };
    if (r.size() > 8) r.resize (8);
    return r;
}
Processor::ProgKeep Processor::keepProg() const
{
    ProgKeep k; k.key = v ("key"); k.scale = v ("scale"); k.bars = v ("bars"); k.perBar = v ("perBar"); k.borrow = v ("borrow");
    k.color = vi ("color") == 0 ? (float) (genreColor (vi ("genre")) + 1) : v ("color");   // colore AUTO: si fissa quello del genere di adesso
    k.prog = apvts.state.getProperty ("prog"); k.ov = apvts.state.getProperty ("slotOv"); k.off = apvts.state.getProperty ("slotOff"); k.tl = apvts.state.getProperty ("tl", ""); return k;
}
void Processor::putProg (const ProgKeep& k)
{
    setV ("key", k.key); setV ("scale", k.scale); setV ("bars", k.bars); setV ("perBar", k.perBar); setV ("borrow", k.borrow); setV ("color", k.color);
    apvts.state.setProperty ("prog", k.prog, &undo); apvts.state.setProperty ("slotOv", k.ov, &undo); apvts.state.setProperty ("slotOff", k.off, &undo); apvts.state.setProperty ("tl", k.tl, &undo);
}
void Processor::setProg (const std::vector<int>& p)
{
    juce::StringArray s; for (int x : p) s.add (juce::String (x));
    apvts.state.setProperty ("prog", s.joinIntoString (","), &undo); if (hasTimeline()) apvts.state.setProperty ("tl", "", &undo);
}
std::map<int, int> Processor::slotMap (const char* id) const
{
    std::map<int, int> m;
    for (auto& t : juce::StringArray::fromTokens (apvts.state.getProperty (id).toString(), ",", ""))
        if (t.contains (":")) m[t.upToFirstOccurrenceOf (":", false, false).getIntValue()] = t.fromFirstOccurrenceOf (":", false, false).getIntValue();
    return m;
}
void Processor::setSlotMap (const char* id, const std::map<int, int>& m)
{
    juce::StringArray s; for (auto& kv : m) s.add (juce::String (kv.first) + ":" + juce::String (kv.second));
    apvts.state.setProperty (id, s.joinIntoString (","), &undo);
}
void Processor::setSlotChord (int slot, int code)
{
    auto m = slotMap ("slotOv"); if (code < 0) m.erase (slot); else m[slot] = code; setSlotMap ("slotOv", m);
}
void Processor::setSlotOffset (int slot, int sixteenths)
{
    auto m = slotMap ("slotOff"); if (sixteenths == 0 || slot <= 0) m.erase (slot); else m[slot] = juce::jlimit (-8, 8, sixteenths); setSlotMap ("slotOff", m);
}
void Processor::clearSlots()
{
    if (apvts.state.getProperty ("slotOv").toString().isNotEmpty()) apvts.state.setProperty ("slotOv", "", &undo);
    if (apvts.state.getProperty ("slotOff").toString().isNotEmpty()) apvts.state.setProperty ("slotOff", "", &undo);
}
// frasi d'arpeggio adatte a ogni genere (indici in gfraseOf)
static const std::vector<int>& genreFrasi (int g)
{
    static const std::vector<int> F[kGenres] = { { 1, 10, 3 }, { 5, 7 }, { 4, 1, 6 }, { 8, 3 }, { 0, 2, 7 }, { 3, 11 }, { 11, 3 }, { 9, 8 }, { 9, 8 }, { 4, 7 }, { 11, 3 }, { 2, 0, 6 }, { 11, 6 }, { 7, 3 }, { 8, 9 }, { 1, 7 }, { 11, 8 }, { 5, 1 }, { 3, 7 }, { 8, 6 }, { 7, 6, 10 }, { 4, 7 }, { 7, 10 }, { 4, 0 }, { 5, 1 }, { 10, 3, 6 } };
    return F[juce::jlimit (0, kGenres - 1, g)];
}
void Processor::generaGiro()
{
    undo.beginNewTransaction();
    const bool lk = progLocked(); const auto keep = keepProg();
    struct Put { Processor& p; bool on; ProgKeep k; ~Put() { if (on) p.putProg (k); } } put { *this, lk, keep };
    const auto s = juce::Random::getSystemRandom().nextInt (0x7ffffff) | 1;
    const auto np = newProgression (vi ("genre"), vi ("mood"), vi ("scale"), barsOf (vi ("bars")), (juce::uint32) s);
    setProg (np.prog); setSeed ((juce::uint32) s); curPreset = -1; canz.azzera (false); clearSlots();
    setV ("perBar", np.perBar == 2 ? 1.0f : np.perBar == 0 ? 2.0f : 0.0f);
    { const auto hr = harmonicRhythm (np.prog, np.perBar, vi ("genre"), vi ("key"), vi ("scale"), (juce::uint32) s); if (! hr.empty() && cellsLen (hr) <= clipLen() + 1e-6) setGiro (hr); }
    juce::Random R ((juce::int64) s); vesti (R);
}
int Processor::spazio() const { const int m = vi ("mode"), f = vi ("arpFig") - kFigs0 - kGFrasi0; if (m == ARPEGGIO) return f < 0 || f >= kRade ? 0 : f < 6 ? 1 : 2; return m == LEAD && vi ("pat") >= 12 && vi ("pat") < 14 ? vi ("pat") - 11 : 0; }
void Processor::setSpazio (int sp)
{   // stesso giro: parte piena, rada o ricamata. Accordi, ritmica e composizione diventano un arpeggio con i vuoti
    auto& Q = juce::Random::getSystemRandom(); if (sp <= 0) { if (spazio() > 0) { setV ("pat", 0); applyArpStyle (0); } juce::Random R (Q.nextInt64()); vesti (R); return; }
    if (vi ("mode") == LEAD) { if (vi ("pat") == 11 + sp) setSeed ((juce::uint32) (Q.nextInt (0x7ffffff) | 1)); setV ("pat", (float) (11 + sp)); return; }
    setV ("mode", (float) ARPEGGIO); const int lo = kFigs0 + kGFrasi0 + (sp == 1 ? 0 : 6), n = sp == 1 ? 6 : 8, now = vi ("arpFig"); setV ("arpFig", (float) (now >= lo && now < lo + n ? lo + (now - lo + 1 + Q.nextInt (n - 1)) % n : lo + Q.nextInt (n))); setV ("arpRit", 0); setV ("arpRot", 0); if (v ("ring") < 0.7f) setV ("ring", 0.8f);
}
void Processor::vestiGenere() { apvts.state.setProperty ("pezzo", "", &undo); juce::Random R ((juce::int64) seed() * 7919 + vi ("genre")); vesti (R); }
void Processor::vesti (juce::Random& R)
{
    if (const int sp = spazio(); sp > 0) { setSpazio (sp); return; }   // rada o ricamata resta tale anche col giro nuovo
    // anche il modo di suonare: un pattern adatto al genere (e in composizione i tre strati)
    const int g = vi ("genre"), mode = vi ("mode");
    struct GP { std::vector<int> acc, rit, arp, lead; };
    static const GP gp[kGenres] = {
        { { 0, 6, 4, 7 }, { 9, 1 }, { 1, 0, 10, 9 }, { 1, 0, 7, 9 } }, // TRAP
        { { 6, 0, 7 }, { 9, 5 }, { 5, 1, 10 }, { 2, 1, 8 } },          // DRILL
        { { 0, 4, 11 }, { 7, 0, 1 }, { 4, 1, 0 }, { 0, 1, 10 } },      // EMO
        { { 3, 2, 4 }, { 10, 4 }, { 6, 11, 10 }, { 3, 0 } },           // R&B
        { { 0, 1, 5 }, { 0, 1 }, { 3, 0, 9 }, { 0 } },                 // POP
        { { 6, 2 }, { 3 }, { 7, 11 }, { 5, 0 } },                      // REGGAETON
        { { 2, 6 }, { 6, 10 }, { 7, 11 }, { 0, 5 } },                  // AFRO
        { { 1, 3 }, { 4, 10 }, { 6, 2 }, { 4, 3 } },                   // BOOM BAP
        { { 4, 3, 8 }, { 10, 1 }, { 6, 10, 3 }, { 0, 3, 6 } },         // LO-FI
        { { 1, 0 }, { 5, 0 }, { 0, 3 }, { 4, 0 } },                    // ROCK
        { { 2 }, { 4 }, { 11, 7 }, { 3, 4 } },                         // FUNK
        { { 0, 4 }, { 8, 0 }, { 2, 3 }, { 0 } },                       // FOLK
        { { 6, 0 }, { 3, 7 }, { 8, 9 }, { 5, 0 } },                    // LATIN
        { { 2, 5, 1, 10 }, { 10, 4 }, { 10, 0, 9 }, { 0, 3, 7 } },     // HOUSE: stab in levare, pedale
        { { 3, 2, 4 }, { 10, 4 }, { 6, 11 }, { 3, 4 } },               // NEO SOUL
        { { 0, 4, 6, 11 }, { 9, 1 }, { 0, 9, 1, 10 }, { 0, 1, 9 } },   // PLUGG: campanelle che salgono e cascate
        { { 2, 6 }, { 6, 10 }, { 11, 7, 10 }, { 0, 3 } },              // AMAPIANO
        { { 6, 1, 7 }, { 5, 9 }, { 5, 1, 10 }, { 1, 2, 7 } },          // PHONK
        { { 2, 5 }, { 10, 4 }, { 6, 11 }, { 3, 0 } },                  // UK GARAGE
        { { 3, 4, 1 }, { 1, 10 }, { 3, 6 }, { 3, 4 } },                // GOSPEL
        { { 0, 4, 8 }, { 1, 7 }, { 9, 0, 4, 10 }, { 0, 6 } },          // CINEMATICO
        { { 7, 0, 9 }, { 0, 9 }, { 9, 1, 0 }, { 9, 7 } },              // HYPERPOP
        { { 8, 4, 0 }, { 1, 7 }, { 9, 10, 4 }, { 6, 10 } },            // SHOEGAZE
        { { 11, 3, 6 }, { 10, 7 }, { 11, 8, 6 }, { 8, 10, 0 } },       // MIDWEST EMO
        { { 7, 6 }, { 5, 9 }, { 5, 1 }, { 7, 1 } },                    // RAGE
        { { 9, 10, 11, 8 }, { 4, 2 }, { 6, 11, 5 }, { 8, 6, 7 } } };   // SPERIMENTALE
    const auto& G = gp[juce::jlimit (0, kGenres - 1, g)];
    auto pick = [&R] (const std::vector<int>& v) { return v[(size_t) R.nextInt ((int) v.size())]; };
    if (mode == ACCORDI) setV ("pat", (float) pick (G.acc));
    else if (mode == RITMICA) setV ("pat", (float) pick (G.rit));
    else if (mode == ARPEGGIO)
    {   // meta' delle volte uno stile del genere, meta' una combinazione nuova di figura e ritmo
        const int st = pick (G.arp); setV ("pat", (float) st);
        if (R.nextFloat() < 0.5f) applyArpStyle (st);
        else { const auto ga = genreArp (vi ("genre")); auto pr = ga[(size_t) R.nextInt ((int) ga.size())]; if (R.nextFloat() < 0.65f) { const auto& gf = genreFrasi (vi ("genre")); pr.first = kFigs0 + gf[(size_t) R.nextInt ((int) gf.size())]; } setV ("arpFig", (float) pr.first); setV ("arpRit", (float) pr.second); setV ("arpRot", 0); }
    }
    else if (mode == LEAD) setV ("pat", (vi ("mood") == TESO || vi ("mood") == NOTTURNO) && R.nextFloat() < 0.5f ? 14.0f + (float) R.nextInt (8) : R.nextFloat() < 0.35f ? 11.0f : (float) pick (G.lead));
    else
    {
        setV ("lyBase", (float) lyBaseChoice (R.nextBool() ? pick (G.acc) : 100 + pick (G.rit)));
        { const int st = pick (G.arp); setV ("lyArp", (float) (1 + st)); if (R.nextFloat() < 0.5f) applyArpStyle (st); else { const auto ga = genreArp (vi ("genre")); auto pr = ga[(size_t) R.nextInt ((int) ga.size())]; if (R.nextFloat() < 0.65f) { const auto& gf = genreFrasi (vi ("genre")); pr.first = kFigs0 + gf[(size_t) R.nextInt ((int) gf.size())]; } setV ("arpFig", (float) pr.first); setV ("arpRit", (float) pr.second); } }
        setV ("lyLead", (float) (1 + pick (G.lead)));
        for (auto* k : { "seedB", "seedA", "seedL" }) apvts.state.setProperty (k, R.nextInt (0x7ffffff) | 1, &undo);
    }
}
void Processor::aCaso()
{ apvts.state.setProperty ("pezzo", "", &undo);
    auto& R = juce::Random::getSystemRandom(); undo.beginNewTransaction();
    const bool lk = progLocked(); const auto keep = keepProg();
    struct Put { Processor& p; bool on; ProgKeep k; ~Put() { if (on) p.putProg (k); } } put { *this, lk, keep };
    auto rr = [&R] (float a, float b) { return a + (b - a) * R.nextFloat(); };
    const int g = R.nextInt (kGenres); setV ("genre", (float) g); setV ("mood", (float) R.nextInt (kMoods));
    static const int modes[] = { ARPEGGIO, ARPEGGIO, ARPEGGIO, COMPOSIZIONE, COMPOSIZIONE, ACCORDI, RITMICA, RITMICA, LEAD, LEAD };
    setV ("mode", (float) modes[R.nextInt (10)]); setV ("vstyle", (float) R.nextInt (kVStyles)); setV ("pos", (float) R.nextInt (8));
    setV ("density", rr (0.3f, 0.75f)); setV ("dyn", rr (0.4f, 0.8f)); setV ("human", rr (0.25f, 0.55f)); setV ("strum", rr (0.2f, 0.6f));
    const bool swingy = g == SPERIMENTALE || g == RNB || g == LOFI || g == BOOMBAP || g == AFRO || g == FUNK || g == NEOSOUL || g == GOSPEL || g == GARAGE || g == AMAPIANO;
    setV ("swing", swingy ? rr (0.1f, 0.35f) : (R.nextFloat() < 0.15f ? rr (0.05f, 0.2f) : 0.0f));
    setV ("rest", rr (0.1f, 0.45f)); setV ("ring", rr (0.5f, 0.9f)); setV ("emb", rr (0.1f, 0.5f)); setV ("tech", rr (0.3f, 0.7f)); setV ("vary", rr (0.25f, 0.6f));
    setV ("color", (float) (R.nextFloat() < 0.5f ? 0 : 1 + R.nextInt (4))); setV ("borrow", R.nextFloat() < 0.25f ? rr (0.2f, 0.6f) : 0.0f);
    if (spazio() > 0) { setV ("pat", 0); applyArpStyle (0); } generaGiro(); if (R.nextFloat() < 0.22f) setSpazio (1 + R.nextInt (2));
    presetName = "A CASO";
}
void Processor::varia()
{ if (const int z = canz.sez(); z != SZ_RIT) { undo.beginNewTransaction(); canz.setVar (z, canz.var (z) + 1); return; }   // una sezione: un'altra lettura dello stesso rit
   
    // stesso giro e stessi pattern, nuova suonata (in composizione cambiano tutti e tre gli strati)
    undo.beginNewTransaction(); auto& R = juce::Random::getSystemRandom();
    setSeed ((juce::uint32) (R.nextInt (0x7ffffff) | 1)); canz.setVar (SZ_RIT, canz.var (SZ_RIT) + 1);
    for (auto* k : { "seedB", "seedA", "seedL" }) apvts.state.setProperty (k, R.nextInt (0x7ffffff) | 1, &undo);
}

Settings Processor::settings() const
{
    Settings S;
    S.key = vi ("key"); S.scale = vi ("scale"); S.genre = vi ("genre"); S.mode = vi ("mode");
    S.pattern = juce::jlimit (0, patternNames (S.mode).size() - 1, vi ("pat"));
    S.vstyle = vi ("vstyle"); S.tuning = vi ("tuning"); S.bars = barsOf (vi ("bars")); { static const int pb[3] = { 1, 2, 0 }; S.perBar = pb[juce::jlimit (0, 2, vi ("perBar"))]; }
    S.mood = vi ("mood"); S.space = v ("rest");
    S.lyBase = lyBaseCode (vi ("lyBase"));
    S.slotOv = slotMap ("slotOv"); S.slotOff = slotMap ("slotOff"); if (hasTimeline()) { S.tl = giro(); S.slotOv.clear(); S.slotOff.clear(); }
    S.ref = duo.ref; { const auto pz = apvts.state.getProperty ("pezzo").toString(); S.dritto = pz.isNotEmpty() ? ! pezzoTerzinato (pz) : S.ref != nullptr && terzine (S.ref->n) < 0; } S.rel = vi ("rel"); S.relAmt = v ("relAmt") * (duo.samePiece() ? 0.35f : 1.0f);
    S.lyArp = vi ("lyArp") - 1; S.lyLead = vi ("lyLead") - 1;
    S.seedB = seedOf ("seedB"); S.seedA = seedOf ("seedA"); S.seedL = seedOf ("seedL");
    S.arpFig = vi ("arpFig"); S.arpRit = vi ("arpRit"); S.grid = grid(); S.arpRot = vi ("arpRot");
    S.figSeq = apvts.state.getProperty ("figSeq", "1 3 4 2").toString();
    S.color = (float) (vi ("color") - 1); S.pos = vi ("pos");
    S.density = v ("density"); S.dyn = v ("dyn"); S.strum = v ("strum"); S.human = v ("human"); S.swing = v ("swing");
    S.ring = v ("ring"); S.emb = v ("emb"); S.tech = v ("tech"); S.borrow = v ("borrow"); S.vary = v ("vary"); S.octave = vi ("octave"); S.half = v ("half") > 0.5f;
    S.prog = prog(); S.seed = seed(); S.bpm = genBpm;
    return S;
}
juce::String Processor::settingsKey() const
{
    const auto S = settings(); juce::String k;
    auto f = [] (float x) { return juce::String (juce::roundToInt (x * 1000.0f)); };   // arrotondati: annulla / ripeti ridanno lo stesso valore
    k << S.key << "|" << S.scale << "|" << S.genre << "|" << S.mode << "|" << S.pattern << "|" << S.vstyle << "|" << S.tuning << "|" << S.bars << "|" << S.perBar << "|" << f (S.color) << "|" << S.pos
      << "|" << f (S.density) << "|" << f (S.dyn) << "|" << f (S.strum) << "|" << f (S.human) << "|" << f (S.swing) << "|" << f (S.ring) << "|" << f (S.emb) << "|" << f (S.tech) << "|" << f (S.borrow) << "|" << f (S.vary) << "|" << S.octave << "|" << S.mood << "|" << f (S.space)
      << "|" << S.lyBase << "|" << S.lyArp << "|" << S.lyLead << "|" << (int) S.seed << "|" << (int) S.seedB << "|" << (int) S.seedA << "|" << (int) S.seedL << "|" << apvts.state.getProperty ("prog").toString()
      << "|" << S.arpFig << "|" << S.arpRit << "|" << apvts.state.getProperty ("grid").toString() << "|" << S.arpRot << "|" << S.figSeq << "|" << (int) S.half
      << "|" << apvts.state.getProperty ("slotOv").toString() << "|" << apvts.state.getProperty ("slotOff").toString() << "|" << apvts.state.getProperty ("tl").toString() << "|" << duo.key(); if (S.dritto) k << "|d";
    return k;
}
static juce::String serialize (const Part& P)
{
    juce::String s;
    for (auto& e : P.ev) s << "n" << e.beat << "," << e.len << "," << e.note << "," << e.vel << "," << e.str << "," << e.fret << "," << ((e.mute ? 1 : 0) | (e.pm ? 2 : 0) | (e.lead ? 4 : 0) | (e.art << 3)) << "," << e.layer << "," << e.slot << ";";
    for (auto& b : P.bend) s << "b" << b.beat << "," << b.semis << "," << b.str << ";";
    return s;
}
static void deserialize (const juce::String& s, Part& P)
{
    P.ev.clear(); P.bend.clear();
    for (auto& t : juce::StringArray::fromTokens (s, ";", ""))
    {
        if (t.isEmpty()) continue;
        const auto v = juce::StringArray::fromTokens (t.substring (1), ",", "");
        if (t[0] == 'n' && v.size() >= 9)
        {
            Ev e; e.beat = v[0].getDoubleValue(); e.len = v[1].getDoubleValue(); e.note = v[2].getIntValue(); e.vel = v[3].getFloatValue(); e.str = juce::jlimit (0, kStr - 1, v[4].getIntValue()); e.fret = v[5].getIntValue();
            const int f = v[6].getIntValue(); e.mute = f & 1; e.pm = f & 2; e.lead = f & 4; e.art = (f >> 3) & 3; e.layer = juce::jlimit (0, 2, v[7].getIntValue()); e.slot = v[8].getIntValue();
            if (e.len > 0 && e.beat >= 0) P.ev.push_back (e);
        }
        else if (t[0] == 'b' && v.size() >= 3) P.bend.push_back ({ v[0].getDoubleValue(), v[1].getFloatValue(), v[2].getIntValue() });
    }
    std::stable_sort (P.ev.begin(), P.ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat; });
}
void Processor::commitEdit (const Part& p)
{   // le note corrette a mano restano della sezione che si vede
    undo.beginNewTransaction();
    const int z = canz.sez(); const bool rit = z == SZ_RIT;
    apvts.state.setProperty (rit ? juce::String ("editKey") : canz.id ("editKey", z), rit ? settingsKey() : canz.key (z), &undo); apvts.state.setProperty (rit ? juce::String ("edit") : canz.id ("edit", z), serialize (p), &undo);
    auto np2 = std::make_shared<Part> (p); std::atomic_store (&partPtr, std::shared_ptr<const Part> (np2)); if (rit) std::atomic_store (&mainPtr, std::shared_ptr<const Part> (np2));
}
void Processor::clearEdit() { undo.beginNewTransaction(); const int z = canz.sez(); apvts.state.setProperty (z == SZ_RIT ? juce::String ("edit") : canz.id ("edit", z), "", &undo); }
juce::String Processor::testo (const Part& p) const { return serialize (p); }
void Processor::leggi (const juce::String& t, Part& p) const { deserialize (t, p); }
std::array<juce::uint16, 5> Processor::grid() const
{
    std::array<juce::uint16, 5> g { 0x4444, 0, 0x1010, 0, 0x0101 };
    const auto t = juce::StringArray::fromTokens (apvts.state.getProperty ("grid").toString(), ",", "");
    if (t.size() == 5) for (int i = 0; i < 5; ++i) g[(size_t) i] = (juce::uint16) t[i].getHexValue32();
    return g;
}
void Processor::setGrid (const std::array<juce::uint16, 5>& g)
{
    juce::StringArray t; for (auto x : g) t.add (juce::String::toHexString ((int) x));
    apvts.state.setProperty ("grid", t.joinIntoString (","), &undo);
}
void Processor::rerollLayer (int layer)
{
    static const char* k[3] = { "seedB", "seedA", "seedL" };
    undo.beginNewTransaction(); apvts.state.setProperty (k[juce::jlimit (0, 2, layer)], juce::Random::getSystemRandom().nextInt (0x7ffffff) | 1, &undo);
}
void Processor::regenerate()
{
    duo.sync();
    auto p = std::make_shared<Part> (generateAny (settings()));
    if (mainEdited()) deserialize (apvts.state.getProperty ("edit").toString(), *p);
    std::atomic_store (&mainPtr, std::shared_ptr<const Part> (p)); canz.prepara();
    if (canz.sez() == SZ_RIT && canz.var (SZ_RIT) == 0) std::atomic_store (&partPtr, std::shared_ptr<const Part> (p)); else std::atomic_store (&partPtr, std::shared_ptr<const Part> (std::make_shared<Part> (canz.sezione (canz.sez(), 0))));
    canz.costruisciTutta();
    if (linkOut)
    {   // il giro va anche a Bass (SEGUI GUITAR): solo quando cambia
        jplink::Giro g;
        g.key = vi ("key"); g.scale = vi ("scale"); g.genre = vi ("genre"); g.mood = vi ("mood"); g.bars = vi ("bars"); g.perBar = vi ("perBar"); g.color = vi ("color"); g.half = v ("half") > 0.5f ? 1 : 0;
        g.prog = apvts.state.getProperty ("prog", "0,5,2,6").toString(); g.slotOv = apvts.state.getProperty ("slotOv").toString(); g.slotOff = apvts.state.getProperty ("slotOff").toString(); g.tl = apvts.state.getProperty ("tl").toString();
        juce::StringArray cn; for (size_t i = 0; i < p->chords.size() && i < 16; ++i) cn.add (p->chords[i].name); g.chords = cn.joinIntoString (" ");
        g.from = presetName; g.piece = piece();
        if (g.sig() != lastLinkSig) { lastLinkSig = g.sig(); jplink::write (g); }
    }
    duo.regenerated();
}
void Processor::prepareToPlay (double s, int block)
{
    sr = s; maxBlock = juce::jmax (block, 512);
    for (auto& y : syn) { y.body = vi ("body"); y.prepare (sr, 4096); } acts.reserve (4096);
    np = 0; lastEnd = -1; ownPpq = 0; inStr.fill (-1);
}

Part Processor::sezBase (const Cells& g, int bars) const { auto S = settings(); S.ref = nullptr; if (bars > 0) { S.tl = g; S.slotOv.clear(); S.slotOff.clear(); S.bars = bars; } return generateAny (S, false); }
void Processor::sezFeel (Part& p) const { auto S = settings(); S.ref = nullptr; guitarFeel (p, S); }
bool Processor::sezPlace (Ev& e) const
{   // la corda e il tasto piu' comodi vicino alla mano
    const auto tu = tuning (vi ("tuning")); const int o = 12 * vi ("octave"), nt = e.note - o, near = juce::jmax (2, vi ("pos") + 2); int bc = 999; for (int q = 0; q < kStr; ++q) { const int f = nt - tu[(size_t) q]; if (f < 0 || f > 19) continue; const int c = std::abs (f - near) * 2 + (q < 2 && nt > 55 ? 5 : 0); if (c < bc) { bc = c; e.str = q; e.fret = f; } } if (bc >= 999) return false; e.fret += o; if (vi ("mode") == LEAD) e.lead = true; return true;
}
bool Processor::sezCanto() const { return vi ("mode") == LEAD; }
int Processor::sezWho() const { return W_GUITAR; }
void Processor::sezRange (int& lo, int& hi) const { const int o = 12 * vi ("octave"); lo = (sezCanto() ? 57 : 52) + o; hi = (sezCanto() ? 86 : 81) + o; }
juce::String Processor::clipName() const
{
    const auto S = settings();
    const juce::String sz = expo != nullptr ? "CANZONE " : canz.sez() == SZ_RIT && canz.var (SZ_RIT) == 0 ? "" : juce::String (sezName (canz.sez())) + " "; return sz + juce::String ("Guitar ") + juce::String (noteName (S.key)).replace ("#", " diesis") + (isMinorScale (S.scale) ? " min " : " ") + genreName (S.genre) + " " + modeName (S.mode) + (S.mode == COMPOSIZIONE ? juce::String() : " " + (S.mode == ARPEGGIO ? juce::String (figOf (S.arpFig).name) : patternNames (S.mode)[S.pattern]));
}
juce::File Processor::exportCanzone (bool wav, int cosa)
{
    canz.serve = true; canz.costruisciTutta(); const auto T = canz.tutta(); expo = T != nullptr ? std::shared_ptr<const Part> (T, &T->part) : nullptr;
    const auto f = expo == nullptr ? juce::File() : wav ? exportWav (cosa == -2 ? -1 : cosa) : exportMidi (cosa); expo.reset(); canz.serve = false; canz.costruisciTutta(); return f;
}
juce::File Processor::exportMidi (int layer)
{
    auto P = outPart(); const double T = 960; const bool comp = vi ("mode") == COMPOSIZIONE, cs = v ("chStr") > 0.5f && ! comp;
    juce::MidiFile mf; mf.setTicksPerQuarterNote ((int) T);
    juce::MidiMessageSequence meta;
    meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (40.0, uiBpm.load()))), 0);
    meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0); meta.addEvent (duo.midiMeta(), 0); mf.addTrack (meta);
    static const char* ln[3] = { "Base", "Arpeggio", "Lead" };
    // in composizione ogni strato e' una traccia (trascinato in Arrangement diventa tre tracce); un solo strato se richiesto
    // layer -2: tutta la composizione in una traccia sola (un clip, un solo strumento)
    const bool merged = comp && layer == -2;
    std::vector<Ev> evs = P->ev;
    if (merged)
    {   // stessa nota da due chitarre: nel clip unico la prima si chiude prima che parta la seconda
        std::stable_sort (evs.begin(), evs.end(), [] (const Ev& x, const Ev& y) { return x.beat < y.beat; });
        std::array<Ev*, 128> last {};
        for (auto& e : evs) { auto*& pv = last[(size_t) juce::jlimit (0, 127, e.note)]; if (pv != nullptr && pv->beat + pv->len > e.beat - 0.004) pv->len = juce::jmax (0.01, e.beat - pv->beat - 0.004); pv = &e; }
    }
    const int l0 = comp && ! merged ? (layer >= 0 ? layer : 0) : 0, l1 = comp && ! merged ? (layer >= 0 ? layer : 2) : 0;
    for (int ly = l0; ly <= l1; ++ly)
    {
        juce::MidiMessageSequence seq; seq.addEvent (juce::MidiMessage::textMetaEvent (3, comp && ! merged ? juce::String ("Guitar ") + ln[ly] : clipName()), 0);
        int n = 0;
        for (auto& e : evs)
        {
            if (comp && ! merged && e.layer != ly) continue;
            const int c = merged ? 1 : comp ? 1 + ly : cs ? 2 + e.str : 1, vel = juce::jlimit (1, 127, juce::roundToInt (e.vel * 127));
            seq.addEvent (juce::MidiMessage::noteOn (c, e.note, (juce::uint8) vel), e.beat * T);
            seq.addEvent (juce::MidiMessage::noteOff (c, e.note), juce::jmax (e.beat * T + 6, (e.beat + e.len) * T)); ++n;
        }
        if ((! comp || ly == 2) && ! merged)
            for (auto& b : P->bend)
            {
                const int pw = juce::jlimit (0, 16383, 8192 + juce::roundToInt (b.semis / 2.0f * 8191.0f));
                seq.addEvent (juce::MidiMessage::pitchWheel (comp ? 3 : cs ? 2 + b.str : 1, pw), b.beat * T);
            }
        if (n == 0 && comp && layer < 0) continue;
        seq.addEvent (juce::MidiMessage::endOfTrack(), P->len() * T);
        seq.updateMatchedPairs(); seq.sort(); mf.addTrack (seq);
    }
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Guitar"); dir.createDirectory();
    const juce::String suffix = merged ? juce::String (" intero") : comp && layer >= 0 ? juce::String (" ") + ln[layer] : juce::String();
    auto f = dir.getChildFile (juce::File::createLegalFileName (clipName() + suffix + " " + juce::String ((int) (seed() % 1000)) + ".mid"));
    f.deleteFile(); juce::FileOutputStream os (f); if (os.openedOk()) { mf.writeTo (os); os.flush(); }
    return f;
}

juce::File Processor::exportWav (int layer)
{
    struct PH : juce::AudioPlayHead { double ppq = 0, bpm = 120; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (true); p.setPpqPosition (ppq); p.setBpm (bpm); return p; } };
    juce::MemoryBlock st; getStateInformation (st);
    Processor q; q.linkOut = false; q.duo.linkOut = false; q.setStateInformation (st.getData(), (int) st.getSize());
    q.apvts.state.setProperty ("canzone", false, nullptr); q.canz.costruisciTutta(); std::atomic_store (&q.partPtr, outPart()); q.genBpm = uiBpm.load();
    const bool comp = vi ("mode") == COMPOSIZIONE; q.soloLayer = comp ? layer : -1;
    for (auto id : { "listen", "live" }) if (auto* p = q.apvts.getParameter (id)) p->setValueNotifyingHost (1.0f); q.setV ("keys", 0);
    if (auto* p = q.apvts.getParameter ("midiOut")) p->setValueNotifyingHost (0.0f);
    const double wsr = 48000; const int blk = 1024; PH ph; ph.bpm = juce::jmax (40.0, uiBpm.load()); q.setPlayHead (&ph); q.prepareToPlay (wsr, blk);
    const double L = outPart()->len(); const int total = (int) (L * 60.0 / ph.bpm * wsr + wsr * 2.5);
    juce::AudioBuffer<float> out (2, total); out.clear(); juce::AudioBuffer<float> b (2, blk);
    for (int s = 0; s < total; s += blk)
    {
        const int n = juce::jmin (blk, total - s); ph.ppq = s / wsr * ph.bpm / 60.0;
        // dopo la fine del giro solo le code: si sposta la testina lontano senza note
        juce::AudioBuffer<float> bb (b.getArrayOfWritePointers(), 2, n); juce::MidiBuffer m;
        if (ph.ppq >= L) { ph.ppq = L - 1e-6; if (auto* p = q.apvts.getParameter ("live")) p->setValueNotifyingHost (0.0f); }
        q.processBlock (bb, m);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, s, bb, ch, 0, n);
    }
    q.setPlayHead (nullptr);
    const float pk = out.getMagnitude (0, total); if (pk > 0.98f) out.applyGain (0.98f / pk);
    static const char* ln[3] = { "Base", "Arpeggio", "Lead" };
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Guitar"); dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (clipName() + (comp && layer >= 0 ? juce::String (" ") + ln[layer] : juce::String()) + " " + juce::String (juce::roundToInt (ph.bpm)) + " bpm.wav"));
    f.deleteFile();
    juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
    if (os != nullptr) if (auto* w = wav.createWriterFor (os.get(), wsr, 2, 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> ww (w); ww->writeFromAudioSampleBuffer (out, 0, total); }
    return f;
}

void Processor::keyPress (const Part& P, int note, float vel, int at, bool comp)
{
    KeyChords K; K.find (P); const bool black = KeyChords::white (note) < 0; int s = black ? kq.last : K.slotFor (note); if (black && s < 0 && K.n > 0) s = K.slot[0]; if (s < 0 || s >= (int) P.voic.size()) return;
    kq.release (at); kq.held = note; kq.last = s; uiKeySlot = s; const auto& V = P.voic[(size_t) s]; const auto tun = tuning (vi ("tuning")); int st[kStr], m = 0; for (int i = 0; i < kStr; ++i) if (V.fret[(size_t) i] >= 0) st[m++] = i;
    if (m == 0) return; const bool hiFirst = tun[(size_t) st[0]] > tun[(size_t) st[m - 1]]; if (hiFirst) std::reverse (st, st + m); if (black) { std::reverse (st, st + m); m = juce::jmin (m, 4); }   // giu': dal basso all'acuto; su': dall'acuto, solo le corde alte
    const float ms = (7 + v ("strum") * 34) * (1.35f - 0.7f * vel) * (black ? 0.7f : 1.0f); juce::ignoreUnused (comp);
    for (int i = 0; i < m; ++i) { const int nn = tun[(size_t) st[i]] + V.fret[(size_t) st[i]]; const float u = m > 1 ? (float) i / (m - 1) : 0.0f; const int in = at + (int) (ms * 0.001f * sr * u); kq.add (in, 0, nn, st[i], juce::jlimit (0.05f, 1.0f, vel * (black ? 0.8f : 1.0f) * (1.0f - 0.14f * u) + (((note * 7 + i * 13) % 9) - 4) * 0.006f)); if (kq.nr < (int) kq.ring.size()) { kq.ring[(size_t) kq.nr] = nn; kq.ringStr[(size_t) kq.nr++] = st[i]; } }
}
void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear(); const int N = buffer.getNumSamples(); if (N <= 0) return;
    // suono
    const bool comp = vi ("mode") == COMPOSIZIONE;
    for (int y = 0; y < 3; ++y)
    {
        auto& sy = syn[(size_t) y];
        sy.body = vi ("body"); sy.tone = v ("tone"); sy.bodyAmt = v ("bodyAmt"); sy.drive = v ("drive"); sy.space = v ("space");
        sy.width = comp ? v ("width") * 0.4f : v ("width");
        sy.pan = comp ? (y == 0 ? -0.55f : y == 1 ? 0.55f : 0.0f) : 0.0f;   // doppia traccia
        sy.vol = v ("listen") > 0.5f ? juce::Decibels::decibelsToGain (v ("vol"), -36.0f) * (comp ? 0.8f : 1.0f) : 0.0f;
    }
    const bool midiOn = v ("midiOut") > 0.5f, live = v ("live") > 0.5f, cs = v ("chStr") > 0.5f;
    const auto tun = tuning (vi ("tuning")); const int pos = vi ("pos");
    acts.clear(); out.clear(); const bool keys = v ("keys") > 0.5f; const int kl = comp ? 2 : 0; if (! keys && kq.nr > 0) { kq.release (0); kq.held = -1; uiKeySlot = -1; }
    const auto kPart = keys ? part() : nullptr;

    // ingresso MIDI: la chitarra suona anche le note che arrivano (tastiera o il clip trascinato)
    for (const auto m : midi)
    {
        const auto& msg = m.getMessage(); const int at = juce::jlimit (0, N - 1, m.samplePosition), c = msg.getChannel();
        if (keys && kPart != nullptr && (msg.isNoteOnOrOff()))
        {
            if (msg.isNoteOn()) keyPress (*kPart, msg.getNoteNumber(), msg.getFloatVelocity(), at, comp); else if (msg.getNoteNumber() == kq.held) { kq.release (at); kq.held = -1; uiKeySlot = -1; }
        }
        else if (msg.isNoteOn())
        {
            const int s = ! comp && c >= 2 && c <= 7 ? c - 2 : syn[0].pickString (msg.getNoteNumber(), tun, pos);
            inStr[(size_t) msg.getNoteNumber()] = s; Hit h; h.str = s; h.note = msg.getNoteNumber(); h.vel = msg.getFloatVelocity();
            acts.push_back ({ at, 0, h, comp && c <= 3 ? c - 1 : 0, 0 });
        }
        else if (msg.isNoteOff()) { const int s = inStr[(size_t) msg.getNoteNumber()]; if (s >= 0) { Hit h; h.str = s; h.note = msg.getNoteNumber(); acts.push_back ({ at, 1, h, comp && c <= 3 ? c - 1 : 0, 0 }); inStr[(size_t) msg.getNoteNumber()] = -1; } }
        else if (msg.isPitchWheel()) { const float b = (msg.getPitchWheelValue() - 8192) / 8192.0f * 2.0f; Hit h; h.str = comp ? -1 : c >= 2 && c <= 7 ? c - 2 : -1; acts.push_back ({ at, 2, h, comp && c <= 3 ? c - 1 : 0, b }); }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { Hit h; h.str = -1; acts.push_back ({ at, 3, h, 0, 0 }); }
    }
    midi.clear();
    kq.run (N, [&] (KeyQ::E& x) { Hit h; h.str = x.str; h.note = x.note; h.vel = x.vel; acts.push_back ({ x.in, x.type, h, kl, 0 }); const int c = comp ? 3 : cs ? 2 + x.str : 1; if (x.type == 0) out.addEvent (juce::MidiMessage::noteOn (c, x.note, x.vel), x.in); else out.addEvent (juce::MidiMessage::noteOff (c, x.note), x.in); });

    double p0 = 0, bpm = 120; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto ps = ph->getPosition()) { playing = ps->getIsPlaying(); if (auto b = ps->getBpm()) bpm = *b; if (auto q = ps->getPpqPosition()) p0 = *q; }
    const bool preview = ! playing && v ("play") > 0.5f;
    if (preview) { p0 = ownPpq; ownPpq += N * bpm / 60.0 / sr; } else if (! playing) ownPpq = 0;
    uiBpm = bpm;
    if (std::abs (bpm - genBpm) > 1.0) { genBpm = bpm; triggerAsyncUpdate(); }   // il vibrato e' in Hz: si rifa' con il nuovo tempo
    const double spp = sr * 60.0 / bpm, p1 = p0 + N / spp;
    // posizioni al campione calcolate dal tempo assoluto: lo stesso evento cade sempre sullo stesso campione, qualunque sia il blocco
    const juce::int64 s0 = (juce::int64) std::llround (p0 * spp);
    auto smp = [&] (double t) { return (juce::int64) std::llround (t * spp); };
    auto inBlk = [&] (double t) { const auto a = smp (t); return a >= s0 && a < s0 + N; };
    auto atOf = [&] (double t) { return (int) juce::jlimit ((juce::int64) 0, (juce::int64) N - 1, smp (t) - s0); };
    auto flushAll = [&] (int at)
    {
        for (int i = 0; i < np; ++i) { out.addEvent (juce::MidiMessage::noteOff (pend[(size_t) i].ch, pend[(size_t) i].note), at); }
        np = 0;
        for (int c = 1; c <= 7; ++c) { out.addEvent (juce::MidiMessage::pitchWheel (c, 8192), at); out.addEvent (juce::MidiMessage::allNotesOff (c), at); }
        Hit h; h.str = -1; acts.push_back ({ at, 3, h, 0, 0 });
    };
    if (allOffReq.exchange (false)) flushAll (0);
    const bool run = (playing || preview) && live;
    if (! run)
    {
        if (lastEnd >= 0) flushAll (0);
        lastEnd = -1; uiPlaying = false; uiBeat = -1; uiSlot = -1;
    }
    else
    {
        if (lastEnd >= 0 && (p0 < lastEnd - 0.01 || p0 > lastEnd + 0.25)) flushAll (0);   // salto della testina
        lastEnd = p1;
        const auto TT = canz.attiva.load() ? canz.tutta() : nullptr; const bool cz = TT != nullptr && TT->part.bars > 0; auto P = cz ? std::shared_ptr<const Part> (TT, &TT->part) : part(); const double L = P->len();
        uiPlaying = true; uiBeat = std::fmod (juce::jmax (0.0, p0), L);
        uiSlot = P->chordAt.empty() ? -1 : juce::jlimit (0, (int) P->chordAt.size() - 1, (int) std::floor (uiBeat.load() / (L / (double) P->chordAt.size())));
        // tutto si ricava dal tempo assoluto, senza stato fra un blocco e l'altro: note-off prima, poi bend, poi note-on (stesso campione = ordine giusto)
        const long k0 = cz ? 0 : (long) std::floor (p0 / L) - 1, k1 = cz ? 0 : (long) std::floor (p1 / L) + 1; canz.dove (TT.get(), juce::jmax (0.0, p0)); if (cz) { uiBeat = canz.uiSez.load() == canz.uiVista.load() ? canz.uiQui.load() : -1.0; uiSlot = -1; }
        auto vel7 = [] (float v) { return (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (v * 127)); };
        for (int pass = 0; pass < 3; ++pass)
            for (long k = k0; k <= k1; ++k)
            {
                const double off = (double) k * L;
                if (pass == 0)
                    for (auto& e : P->ev)
                    {
                        if (soloLayer >= 0 && e.layer != soloLayer) continue;
                        const double t = off + e.beat + e.len; if (! inBlk (t)) continue;
                        const int at = atOf (t), c = comp ? 1 + e.layer : cs ? 2 + e.str : 1;
                        out.addEvent (juce::MidiMessage::noteOff (c, e.note), at);
                        Hit h; h.str = e.str; h.note = e.note; acts.push_back ({ at, 1, h, e.layer, 0 });
                        for (int i = 0; i < np; ++i) if (pend[(size_t) i].ch == c && pend[(size_t) i].note == e.note) { pend[(size_t) i] = pend[(size_t) --np]; break; }
                    }
                else if (pass == 1)
                    for (auto& b : P->bend)
                    {
                        const double t = off + b.beat; if (! inBlk (t)) continue;
                        const int at = atOf (t);
                        out.addEvent (juce::MidiMessage::pitchWheel (comp ? 3 : cs ? 2 + b.str : 1, juce::jlimit (0, 16383, 8192 + juce::roundToInt (b.semis / 2.0f * 8191.0f))), at);
                        Hit h; h.str = cs ? b.str : -1; acts.push_back ({ at, 2, h, comp ? 2 : 0, b.semis });
                    }
                else
                    for (auto& e : P->ev)
                    {
                        if (soloLayer >= 0 && e.layer != soloLayer) continue;
                        const double t = off + e.beat; if (! inBlk (t)) continue;
                        const int at = atOf (t), c = comp ? 1 + e.layer : cs ? 2 + e.str : 1;
                        out.addEvent (juce::MidiMessage::noteOn (c, e.note, vel7 (e.vel)), at);
                        Hit h; h.str = e.str; h.note = e.note; h.vel = e.vel; h.mute = e.mute; h.pm = e.pm; h.art = e.art; acts.push_back ({ at, 0, h, e.layer, 0 });
                        if (np < (int) pend.size()) pend[(size_t) np++] = { t + e.len, c, e.note, e.str };   // solo per chiudere tutto se il trasporto salta
                    }
            }
    }
    // la chitarra interna: a pezzi fra un evento e l'altro (tempo preciso al campione)
    std::stable_sort (acts.begin(), acts.end(), [] (const Act& a, const Act& b) { static const int pr[4] = { 3, 0, 2, 1 }; return a.at != b.at ? a.at < b.at : pr[a.type] < pr[b.type]; });   // prima i rilasci, poi i bend, poi le nuove note
    float* L = buffer.getWritePointer (0); float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    int cur = 0;
    auto renderTo = [&] (int to) { while (cur < to) { const int n = juce::jmin (to - cur, 4096); for (int y = 0; y < (comp ? 3 : 1); ++y) syn[(size_t) y].render (L + cur, R + cur, n); cur += n; } };
    for (auto& a : acts)
    {
        renderTo (a.at);
        auto& sy = syn[(size_t) juce::jlimit (0, comp ? 2 : 0, a.ch)];
        switch (a.type)
        {
            case 0: sy.hit (a.h); break;
            case 1: sy.off (a.h.str, a.h.note); break;
            case 2: if (a.h.str >= 0) sy.bend (a.h.str, a.bend); else sy.bendAll (a.bend); break;
            default: for (auto& y : syn) { y.allOff(); y.bendAll (0); } break;
        }
    }
    renderTo (N);
    if (buffer.getNumChannels() == 1) {}
    if (midiOn) midi.swapWith (out);
}

bool Processor::loadPiece (const juce::String& n) { const int i = pieceIndex (presets(), n); if (i < 0) return false; loadPreset (i); return true; }
void Processor::loadPreset (int i)
{
    const auto& P = presets(); i = juce::jlimit (0, (int) P.size() - 1, i);
    undo.beginNewTransaction();
    const bool lk = progLocked(); const auto keepP = keepProg();
    static const juce::StringArray keep { "vol", "listen", "live", "keys", "midiOut", "chStr", "play", "tuning", "rel", "relAmt" };
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (! keep.contains (rp->getParameterID())) rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& kv : P[(size_t) i].p) if (auto* rp = apvts.getParameter (kv.first)) rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));
    clearSlots();
    {   // arpeggio: se il preset non dice figura e ritmo, vengono dallo stile
        bool hasFig = false; float md = -1, pt = 1, la = 2;
        for (auto& kv : P[(size_t) i].p) { const juce::String k (kv.first); if (k == "arpFig") hasFig = true; if (k == "mode") md = kv.second; if (k == "pat") pt = kv.second; if (k == "lyArp") la = kv.second; }
        if (! hasFig) applyArpStyle ((int) md == COMPOSIZIONE ? juce::jmax (0, (int) la - 1) : (int) md == ARPEGGIO ? (int) pt : 1);
    }
    if (! P[(size_t) i].prog.empty()) setProg (P[(size_t) i].prog); if (*P[(size_t) i].tl) setGiro (P[(size_t) i].prog.empty() ? songCells (P[(size_t) i].tl) : parseTl (P[(size_t) i].tl)); setSeed (P[(size_t) i].prog.empty() ? i * 37 + 11 : 1);
    if (lk) putProg (keepP);
    canz.azzera (true); curPreset = i; apvts.state.setProperty ("pezzo", pieceName (P, i), &undo); presetName = juce::String (P[(size_t) i].name).fromFirstOccurrenceOf (" | ", false, false);
    regenerate();
}
bool Processor::savePresetFile (const juce::File& f)
{
    auto s = apvts.copyState();
    if (auto x = s.createXml()) { const bool ok = x->writeTo (f); if (ok) { presetName = f.getFileNameWithoutExtension(); curPreset = -1; } return ok; }
    return false;
}
bool Processor::loadPresetFile (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr) return false;
    auto t = juce::ValueTree::fromXml (*x); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return false;
    undo.beginNewTransaction();
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            if (rp->getParameterID() == "vol" || rp->getParameterID() == "play") continue;
            for (auto c : t) if (c.getProperty ("id").toString() == rp->getParameterID()) rp->setValueNotifyingHost (rp->convertTo0to1 ((float) c.getProperty ("value")));
        }
    for (auto* k : { "prog", "tl", "slotOv", "slotOff", "figSeq", "grid" }) if (t.hasProperty (k) || juce::String (k) == "tl") apvts.state.setProperty (k, t.getProperty (k, ""), &undo);
    if (t.hasProperty ("seed")) apvts.state.setProperty ("seed", t.getProperty ("seed"), &undo);
    presetName = f.getFileNameWithoutExtension(); curPreset = -1; regenerate();
    return true;
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto st = apvts.copyState(); st.setProperty ("presetName", presetName, nullptr); st.setProperty ("curPreset", curPreset, nullptr); st.setProperty ("fmtWav", fmtWav, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (! x) return;
    auto t = juce::ValueTree::fromXml (*x); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return;
    apvts.state.removeListener (this);
    apvts.replaceState (t);
    if (! apvts.state.hasProperty ("prog")) apvts.state.setProperty ("prog", "0,5,2,6", nullptr);
    if (! apvts.state.hasProperty ("seed")) apvts.state.setProperty ("seed", 1, nullptr);
    presetName = apvts.state.getProperty ("presetName", "Init").toString(); curPreset = apvts.state.getProperty ("curPreset", -1); fmtWav = apvts.state.getProperty ("fmtWav", false);
    apvts.state.addListener (this);
    undo.clearUndoHistory(); duo.reloaded();
    regenerate();
}
juce::AudioProcessorEditor* Processor::createEditor() { duo.open(); return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new gtr::Processor(); }
