#include "FluxProcessor.h"
#include "FluxEditor.h"

namespace flux
{
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto F = [&] (const char* id, const char* nm, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm, NormalisableRange<float> (0, 1), d)); };
    F ("density", "Density", 0.5f); F ("energy", "Energy", 0.5f); F ("movement", "Movement", 0.3f); F ("space", "Space", 0.0f);
    StringArray secs; for (int s = 0; s < NSEC; ++s) secs.add (secName (s));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "section", 1 }, "Sezione", secs, 1));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "drum1", 1 }, "Batteria sul canale 1", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "play", 1 }, "Anteprima", false));
    // suono interno (per sentire subito il beat senza instradare niente) e segui accordi dalla tastiera
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "sound", 1 }, "Suono interno", true));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "vol", 1 }, "Volume suono", NormalisableRange<float> (-30, 6), -6));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "follow", 1 }, "Segui la tastiera", true));
    F ("human", "Umanita'", 0.5f); F ("fx", "Effetti", 1.0f);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "song", 1 }, "Segui il brano", false));
    return l;
}
Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, &undo, "PARAMS", layout())
{
    for (auto& h : uiHits) h = 0;
    snapPtr = std::make_shared<const Snap> (makeFromGroove (jpg::styleIndex ("Trap"), -1, 9, true, false, 1)); groove = jpg::styleIndex ("Trap");
    { auto s = std::make_shared<Sounds>(); for (int l = 0; l < NL; ++l) (*s)[(size_t) l].synth = famSynth (F_TRAP, l); eng.setSounds (s); }
    // sezioni di partenza: intro rada, strofa media, hook piena, bridge vuoto, outro che si spegne
    const Macros sm[NSEC] = { { 0.35f, 0.4f, 0.2f, 0.55f }, { 0.5f, 0.5f, 0.3f, 0.1f }, { 0.7f, 0.8f, 0.5f, 0.0f }, { 0.4f, 0.45f, 0.4f, 0.75f }, { 0.3f, 0.35f, 0.1f, 0.85f } };
    (void) sm; arrangeSections(); buildSectionPatterns();
    for (auto id : { "density", "energy", "movement", "space", "section" }) apvts.addParameterListener (id, this);
    startTimer (500);
}
Processor::~Processor() { stopTimer(); cancelPendingUpdate(); for (auto id : { "density", "energy", "movement", "space", "section" }) apvts.removeParameterListener (id, this); }
void Processor::prepareToPlay (double s, int) { sr = s; np = 0; nh = 0; cacheBar[0] = cacheBar[1] = -9999; lastEnd = -1; eng.prepare (s); inDown.fill (false); }

void Processor::parameterChanged (const juce::String& id, float)
{
    if (id == "section") { triggerAsyncUpdate(); return; }
    // le manopole valgono per tutto il brano; ogni sezione ha le sue macro come spostamento (sections[s].m)
}
void Processor::handleAsyncUpdate()
{
    const int s = juce::roundToInt (v ("section")); if (s == lastSection) return; lastSection = s;
    edit ([this, s] (Snap& S) { S.mute = sections[(size_t) s].mute; });
}
// ---------------------------------------------------------------------------------------------------- varianti
void Processor::makeVariants (int lane, int n, bool append, int style)
{
    const auto M = snap();
    if (! append || ! vars.open || vars.lane != lane) { remember(); vars = {}; vars.lane = lane; vars.orig = M->lane; vars.open = true; }
    vars.style = style;
    auto target = [lane] (int l) { return lane == -4 ? l <= PERC : l == lane; };
    // tutto il resto resta com'e': la contro risponde alla tua melodia, l'808 segue la tua cassa
    Fixed F = fixedOn ? fixed : Fixed();
    for (int l = 0; l < NL; ++l) if (! target (l) && ! F.has[(size_t) l]) { F.lane[(size_t) l] = vars.orig[(size_t) l]; F.has[(size_t) l] = true; }
    const int base = (int) vars.v.size();
    for (int k = 0; k < n; ++k)
    {
        GenOpts o; o.section = mainSec;
        if (lane == MEL) o.melChar = melCharSel >= 0 ? melCharSel : (base + k) % kMelChars;
        Fixed F2 = F;
        if (style >= 0 && lane == -4) F2.has[BASS] = false;   // batteria di un altro stile: l'808 la segue
        const Snap A = makeFromGroove (style >= 0 && lane == -4 ? style : groove, giro, M->key, M->minor, half, (juce::uint32) rng.nextInt() | 1u, &F2, withMode (o));
        std::array<std::vector<Note>, NL> v {}; int cnt = 0;
        if (style >= 0 && lane == -4) { v[BASS] = A.lane[BASS]; }
        for (int l = 0; l < NL; ++l) if (target (l)) { v[(size_t) l] = A.lane[(size_t) l]; cnt += (int) A.lane[(size_t) l].size(); }
        juce::String lab = lane == MEL ? juce::String (melCharName (A.melChar)) : lane == -4 ? (style >= 0 ? grooveName (style) : juce::String ("BATTERIA")) : juce::String (laneName (lane));
        lab << "  -  " << juce::String (cnt) << " note";
        vars.v.push_back (v); vars.label.add (lab);
    }
}
void Processor::auditionVariant (int i)
{
    if (! vars.open) return;
    const int lane = vars.lane; const bool withBass = lane == -4 && vars.style >= 0;
    auto target = [lane, withBass] (int l) { return lane == -4 ? (l <= PERC || (withBass && l == BASS)) : l == lane; };
    const auto src = i < 0 || i >= (int) vars.v.size() ? vars.orig : vars.v[(size_t) i];
    edit ([&] (Snap& s) { for (int l = 0; l < NL; ++l) if (target (l)) s.lane[(size_t) l] = src[(size_t) l]; });
    vars.cur = i < 0 || i >= (int) vars.v.size() ? -1 : i;
}
bool Processor::finishCapture()
{
    capState = 0;
    const int n = capN.load(); if (n <= 0) return false;
    // coppie nota accesa / spenta -> note
    std::vector<std::pair<int, std::vector<Note>>> outTracks;   // canale 10 = batteria
    juce::MidiMessageSequence mel, drm;
    for (int i = 0; i < n; ++i)
    {
        const auto& e = capBuf[(size_t) i]; auto& seq = e.ch == 10 ? drm : mel;
        seq.addEvent (e.on ? juce::MidiMessage::noteOn (e.ch, e.note, (juce::uint8) juce::jlimit (1, 127, e.vel)) : juce::MidiMessage::noteOff (e.ch, e.note), e.t * 960.0);
    }
    juce::MidiFile mf; mf.setTicksPerQuarterNote (960);
    for (auto* s : { &mel, &drm }) if (s->getNumEvents() > 0) { s->updateMatchedPairs(); s->addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (40.0, uiBpm.load()))), 0); mf.addTrack (*s); }
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Flux").getChildFile ("Catture"); dir.createDirectory();
    auto f = dir.getNonexistentChildFile ("cattura " + juce::Time::getCurrentTime().formatted ("%d-%m %H.%M"), ".mid");
    { juce::FileOutputStream os (f); if (! os.openedOk()) return false; mf.writeTo (os); }
    return analyseFile (f);
}
void Processor::drumKit (int source)
{
    auto d = std::make_shared<DrumSounds> (defaultDrumSounds()); eng.setDrumSounds (d);
    for (int l = KICK; l <= PERC; ++l)
    {
        if (lockLane[(size_t) l]) continue;
        LaneSound s = (*sounds())[(size_t) l];
        if (source == 0) { s.kind = 0; s.smp = nullptr; s.synth = rng.nextInt (synthCount (l)); s.folder = {}; setSound (l, s); }
        else if (source == 1) { for (int k = 0; k < 20; ++k) { randomSound (l, 0); if ((*sounds())[(size_t) l].kind == 1) break; } }
        else randomSound (l, source == 3 ? 3 : 2);
    }
    if (source >= 2)
        for (int r : { (int) DR_CLAP, (int) DR_OHAT, (int) DR_CRASH, (int) DR_RIM })
        { auto pool = rowPool (r); if (! pool.empty()) for (int k = 0; k < 4; ++k) if (loadRowFile (r, pool[(size_t) rng.nextInt ((int) pool.size())])) break; }
}
void Processor::keepVariant() { vars.open = false; remember(); }
void Processor::cancelVariants() { auditionVariant (-1); vars.open = false; }
// ---------------------------------------------------------------------------------------------------- consigli
std::vector<Processor::Tip> Processor::tips()
{
    std::vector<Tip> o; auto S = snap(); const auto& mu = S->mute;
    auto avgPitch = [&S] (int l) { double a = 0; int n = 0; for (auto& x : S->lane[(size_t) l]) { a += x.note; ++n; } return n ? a / n : 0.0; };
    const int fam = famOfGroove (groove);
    // registro
    if (! mu[MEL] && ! mu[COUNTER] && ! S->lane[MEL].empty() && ! S->lane[COUNTER].empty() && std::abs (avgPitch (MEL) - avgPitch (COUNTER)) < 5)
        o.push_back ({ juce::String::fromUTF8 ("Melodia e contro stanno nello stesso registro e si coprono."), 1, juce::String::fromUTF8 ("CONTRO GIU' DI UN'OTTAVA") });
    // troppe parti
    { int n = 0; for (int l = CHORDS; l <= CHOP; ++l) n += ! mu[(size_t) l] && ! S->lane[(size_t) l].empty();
      if (n > 4) o.push_back ({ juce::String (n) + juce::String::fromUTF8 (" parti melodiche insieme: rischi un muro di suono. Di solito ne bastano 3."), ! mu[ARP] ? 2 : 3, ! mu[ARP] ? juce::String ("SPEGNI ARPEGGIO") : juce::String ("SPEGNI CHITARRA") }); }
    // melodia
    if (! mu[MEL] && ! S->lane[MEL].empty())
    {
        const float per = S->lane[MEL].size() / (float) BARS;
        if (per > 7) o.push_back ({ juce::String::fromUTF8 ("Melodia fitta (") + juce::String (per, 1) + juce::String::fromUTF8 (" note a battuta): poco spazio per la voce."), 6, "VARIANTI MELODIA" });
        else if (per < 1.5f) o.push_back ({ juce::String::fromUTF8 ("Melodia molto rada: puo' sembrare vuota senza voce sopra."), 6, "VARIANTI MELODIA" });
        // tempi forti fuori dagli accordi
        std::vector<jpg::Chd> ch = fixedOn && ! fixed.giro.empty() ? fixed.giro : std::vector<jpg::Chd>();
        if (ch.empty()) { const int gi = giro >= 0 ? giro : autoGiro (groove, S->minor, seed.load()); if (gi >= 0) ch = jpg::progBank()[(size_t) gi].ch; }
        if (! ch.empty())
        {
            int strong = 0, outC = 0;
            for (auto& x : S->lane[MEL]) if (std::fmod (x.t, 1.0f) < 0.02f)
            {
                const int bar = (int) (x.t / 4); const auto& cc = ch[(size_t) ((ch.size() == 2 ? bar / 2 : bar) % (int) ch.size())]; bool in = false;
                for (int iv : jpg::qualIv (cc.q)) in |= (S->key + cc.root + iv) % 12 == x.note % 12; ++strong; outC += ! in;
            }
            if (strong > 4 && outC > strong * 0.4f) o.push_back ({ juce::String::fromUTF8 ("La melodia sta spesso fuori dagli accordi sui tempi forti: suona tesa."), 6, "VARIANTI MELODIA" });
        }
        o.push_back ({ juce::String::fromUTF8 ("Carattere della melodia: ") + melCharName (S->melChar) + juce::String::fromUTF8 (". Nelle varianti li senti tutti uno dopo l'altro."), 6, "ASCOLTA LE VARIANTI" });
    }
    // brano
    if (! secDiff) o.push_back ({ juce::String::fromUTF8 ("Ogni sezione del brano usa le stesse 8 battute: alla lunga stanca."), 4, "SEZIONI DIVERSE" });
    if (v ("song") < 0.5f) o.push_back ({ juce::String::fromUTF8 ("Per sentire il pezzo intero (intro, strofe, hook con parti diverse) accendi SEGUI IL BRANO."), 5, "SEGUI IL BRANO" });
    if (sections[S_HOOK].m.energy <= sections[S_STROFA].m.energy + 0.05f) o.push_back ({ juce::String::fromUTF8 ("L'hook non ha piu' energia della strofa: non si sente l'arrivo."), 9, "HOOK PIU' CARICO" });
    // tempo
    const double bpm = uiBpm.load();
    if (fam == F_TRAP && bpm < 110 && ! half) o.push_back ({ juce::String::fromUTF8 ("Trap a ") + juce::String (juce::roundToInt (bpm)) + juce::String::fromUTF8 (" BPM: in HALF suona piu' naturale (hat veloci, rullante sul 3)."), 7, "HALF" });
    if (fam == F_TRAP && bpm > 160 && half) o.push_back ({ juce::String::fromUTF8 ("HALF a questo tempo rallenta troppo: prova senza."), 7, "TOGLI HALF" });
    if ((fam == F_BOOM || fam == F_RNB) && bpm > 120) o.push_back ({ juce::String::fromUTF8 ("Boom bap e R&B di solito stanno tra 70 e 100 BPM: a ") + juce::String (juce::roundToInt (bpm)) + juce::String::fromUTF8 (" corrono."), 0, {} });
    // 808 e cassa
    if (! mu[BASS] && ! mu[KICK] && S->lane[BASS].size() > 4)
    {
        int with = 0; for (auto& b : S->lane[BASS]) { bool k = false; for (auto& x : S->lane[KICK]) k |= std::abs (x.t - b.t) < 0.06f; with += k; }
        if (with < (int) S->lane[BASS].size() * 0.3) o.push_back ({ juce::String::fromUTF8 ("808 e cassa quasi mai insieme: il basso suona sfasato dalla batteria."), 10, "808 SULLA CASSA" });
    }
    // umanita'
    if (v ("human") < 0.05f) o.push_back ({ juce::String::fromUTF8 ("Umanita' a zero: tutto a griglia, suona meccanico."), 8, juce::String::fromUTF8 ("UMANITA' 50%") });
    // idee in piu'
    { int on = 0; for (int l = CHORDS; l <= CHOP; ++l) on += ! mu[(size_t) l] && ! S->lane[(size_t) l].empty();
      if (on <= 3) for (int l : { (int) GUITAR, (int) CHORDS, (int) ARP, (int) PAD, (int) COUNTER })
          if (mu[(size_t) l] && ! S->lane[(size_t) l].empty()) { o.push_back ({ juce::String (laneName (l)) + juce::String::fromUTF8 (" e' spenta ma e' gia' scritta nel giro: puo' dare corpo all'hook."), 100 + l, juce::String ("ACCENDI ") + laneName (l) }); break; } }
    { const auto sg = song(); bool hasBreak = false; int hooks = 0; for (auto& p : *sg) { hasBreak |= p.sec == S_BREAK; hooks += p.sec == S_HOOK; }
      if (! hasBreak && hooks >= 2) o.push_back ({ juce::String::fromUTF8 ("Nel brano non c'e' un break: 4 battute vuote prima dell'ultimo hook lo fanno arrivare piu' forte."), 13, "AGGIUNGI BREAK" }); }
    if (S->melChar != MC_DOMANDA && fam != F_DANCE) o.push_back ({ juce::String::fromUTF8 ("Per un hook che resta in testa prova DOMANDA E RISPOSTA: una frase chiede, la seguente risponde piu' in basso."), 14, "PROVALO" });
    { bool any = false; for (int l = KICK; l <= PERC; ++l) any |= ! mu[(size_t) l]; if (! any) o.push_back ({ juce::String::fromUTF8 ("La batteria e' tutta spenta in questa sezione."), 11, "ACCENDI BATTERIA" }); }
    return o;
}
void Processor::doTip (int a)
{
    switch (a)
    {
        case 1: octave (COUNTER, -1); break;
        case 2: if (! laneOff (ARP)) toggleLane (ARP); break;
        case 3: if (! laneOff (GUITAR)) toggleLane (GUITAR); break;
        case 4: secDiff = true; buildSectionPatterns(); break;
        case 5: setV ("song", 1.0f); break;
        case 7: { auto S = snap(); loadGroove (groove, giro, S->key, S->minor, ! half); break; }
        case 8: setV ("human", 0.5f); break;
        case 9: sections[S_HOOK].m.energy = juce::jmin (1.0f, sections[S_STROFA].m.energy + 0.25f); sections[S_HOOK].m.density = juce::jmin (1.0f, sections[S_STROFA].m.density + 0.15f); break;
        case 10: rerollLane (BASS); break;
        case 11: for (int l = KICK; l <= PERC; ++l) if (laneOff (l)) toggleLane (l); break;
        case 13: { auto s = *song(); int last = -1; for (int i = 0; i < (int) s.size(); ++i) if (s[(size_t) i].sec == S_HOOK) last = i; if (last >= 0) { s.insert (s.begin() + last, { S_BREAK, 4 }); setSong (s); songForm = -1; } break; }
        case 14: { melCharSel = MC_DOMANDA; rerollLane (MEL); break; }
        default: if (a >= 100 && a < 100 + NL && laneOff (a - 100)) toggleLane (a - 100); break;
    }
}
void Processor::rebuildSecSnaps()
{
    const auto M = snap();
    for (int s = 0; s < NSEC; ++s)
    {
        bool any = false; for (bool b : secHas[(size_t) s]) any |= b;
        if (! secDiff || ! any || M == nullptr) { if (secSnap (s) != nullptr) setSecSnap (s, nullptr); continue; }
        Snap R = *M; for (int l = 0; l < NL; ++l) if (secHas[(size_t) s][(size_t) l] && ! lockLane[(size_t) l] && ! (fixedOn && fixed.has[(size_t) l])) R.lane[(size_t) l] = secOv[(size_t) s][(size_t) l];
        setSecSnap (s, std::make_shared<const Snap> (R));
    }
}
void Processor::rebuildSection (int s)
{
    // parti proprie di una sezione: la strofa lascia spazio alla voce (melodia sua, hat e perc diversi), il pre-hook sale,
    // il bridge cambia giro. Le altre sezioni usano il pattern principale (l'hook).
    secHas[(size_t) s] = {};
    const auto M = snap(); if (M == nullptr) return;
    const auto& PB = jpg::progBank(); const auto& DS = jpg::dstyles();
    const juce::uint32 sd = hsh (seed.load(), 0x51u + (juce::uint32) s * 977u + (juce::uint32) rng.nextInt (1 << 20));
    GenOpts o; o.section = s;
    auto take = [&] (const Snap& A, std::initializer_list<int> ls) { for (int l : ls) { secOv[(size_t) s][(size_t) l] = A.lane[(size_t) l]; secHas[(size_t) s][(size_t) l] = true; } };
    if (s == S_STROFA) { const Snap A = makeFromGroove (groove, giro, M->key, M->minor, half, sd, fx(), withMode (o)); take (A, { HATS, PERC, MEL, COUNTER, ARP, CHOP }); }
    else if (s == S_PRE) { o.melChar = MC_RITMICA; const Snap A = makeFromGroove (groove, giro, M->key, M->minor, half, sd, fx(), withMode (o)); take (A, { MEL, ARP }); }
    else if (s == S_BRIDGE)
    {
        const int curGiro = giro >= 0 ? giro : autoGiro (groove, M->minor, seed.load());
        std::vector<int> cand; if (groove >= 0 && groove < (int) DS.size()) for (int i = 0; i < (int) PB.size(); ++i) if (i != curGiro && PB[(size_t) i].minor == M->minor && giroFits (PB[(size_t) i], DS[(size_t) groove])) cand.push_back (i);
        if (cand.empty()) for (int i = 0; i < (int) PB.size(); ++i) if (i != curGiro && PB[(size_t) i].minor == M->minor) cand.push_back (i);
        const int alt = cand.empty() ? giro : cand[(size_t) (sd % (juce::uint32) cand.size())];
        const bool keepFix = fixedOn && ! fixed.giro.empty();
        const Snap A = makeFromGroove (groove, keepFix ? giro : alt, M->key, M->minor, half, sd, keepFix ? fx() : nullptr, withMode (o));
        take (A, { HATS, PERC, BASS, CHORDS, GUITAR, PAD, ARP, MEL, COUNTER, CHOP });
    }
}
void Processor::buildSectionPatterns()
{
    for (auto& h : secHas) h = {};
    if (secDiff) for (int s : { (int) S_STROFA, (int) S_PRE, (int) S_BRIDGE }) rebuildSection (s);
    rebuildSecSnaps();
}
void Processor::selectSection (int s) { setV ("section", (float) s); handleAsyncUpdate(); }
void Processor::loadStarter (int s, int key, bool minor)
{
    starter = s;
    static const char* nm[] = { "Trap", "Drill UK", "Boom Bap" };
    loadGroove (s >= 0 && s < 3 ? jpg::styleIndex (nm[s]) : -1, -1, key, minor, half);
}
void Processor::loadGroove (int g, int gi, int key, bool minor, bool h, bool rem)
{
    if (rem) remember();
    if (scaleMode == 0 && gi >= 0 && gi < (int) jpg::progBank().size() && jpg::progBank()[(size_t) gi].minor != minor) gi = -1;
    const bool newGroove = g != groove;
    groove = g; giro = gi; half = h;
    if (fixedOn && key != fixedKey)
    {   // le parti del file seguono la nuova tonalita' (spostamento piu' corto)
        int d = ((key - fixedKey) % 12 + 12) % 12; if (d > 6) d -= 12;
        for (int l = BASS; l < NL; ++l) if (! (l == CHOP && fixed.loopChop)) for (auto& n : fixed.lane[(size_t) l]) n.note = juce::jlimit (0, 127, n.note + d);
        fixedKey = key;
    }
    GenOpts opt; opt.melChar = melCharSel; opt.section = S_HOOK;
    auto S = std::make_shared<Snap> (makeFromGroove (g, gi, key, minor, h, seed.load(), fx(), withMode (opt)));
    // stesso groove (cambi tonalita', giro, half, nuova idea): restano i tuoi mute. Groove nuovo: l'arrangiamento del genere
    // e i suoni consigliati sulle corsie che usano i synth interni
    if (! newGroove) { auto old = snap(); S->mute = old->mute; }
    else { const int fm = famOfGroove (g); auto n = std::make_shared<Sounds> (*eng.sounds()); for (int l = CHORDS; l <= CHOP; ++l) { auto& x = (*n)[(size_t) l]; if (x.kind == 0) x.synth = famSynth (fm, l); } eng.setSounds (n); }
    publish (std::shared_ptr<const Snap> (S)); allOff = true;
    if (newGroove) arrangeSections();
    buildSectionPatterns();   // le sezioni partono dall'arrangiamento del genere
    if (rem) remember();
}
void Processor::keepLocked (const std::shared_ptr<const Snap>& old, const std::shared_ptr<const Sounds>& oldSnd)
{
    bool any = false; for (bool b : lockLane) any |= b; if (! any) return;
    edit ([this, &old] (Snap& s) { for (int l = 0; l < NL; ++l) if (lockLane[(size_t) l]) { s.lane[(size_t) l] = old->lane[(size_t) l]; s.mute[(size_t) l] = old->mute[(size_t) l]; s.var[(size_t) l] = old->var[(size_t) l]; } });
    auto n = std::make_shared<Sounds> (*eng.sounds()); for (int l = 0; l < NL; ++l) if (lockLane[(size_t) l]) (*n)[(size_t) l] = (*oldSnd)[(size_t) l]; eng.setSounds (n);
}
void Processor::casuale (bool snds)
{
    remember();
    const auto old = snap(); const auto oldSnd = sounds();
    const int n = (int) jpg::dstyles().size(); int g = groove; if (! lockGroove) while (g == groove && n > 1) g = rng.nextInt (n);
    const int oldAuto = giro >= 0 ? giro : autoGiro (groove, old->minor, seed.load());
    seed = (juce::uint32) rng.nextInt() | 1u;
    const bool keepK = lockKey || (fixedOn && ! fixed.giro.empty()) || (fixedOn && (fixed.has[MEL] || fixed.has[CHORDS] || fixed.has[CHOP]));
    const bool mn = keepK ? old->minor : lockGiro && oldAuto >= 0 ? jpg::progBank()[(size_t) oldAuto].minor : rng.nextFloat() < 0.75f;
    const int key = keepK ? old->key : rng.nextInt (12);
    loadGroove (g, lockGiro ? oldAuto : -1, key, mn, lockGroove ? half : rng.nextFloat() < 0.2f, false);
    if (snds) for (int l = 0; l < NL; ++l) if (! lockLane[(size_t) l]) randomSound (l, kitSource);
    keepLocked (old, oldSnd);
    curPreset = -1;
    remember();
}
void Processor::newIdea()
{
    remember(); const auto old = snap(); const auto oldSnd = sounds();
    seed = (juce::uint32) rng.nextInt() | 1u; loadGroove (groove, giro, old->key, old->minor, half, false);
    keepLocked (old, oldSnd);
    remember();
}
void Processor::toggleLane (int l)
{
    if (v ("song") > 0.5f) { auto& m = sections[(size_t) shownSection()].mute; m[(size_t) l] = ! m[(size_t) l]; ++snapGen; return; }
    edit ([l] (Snap& s) { s.mute[(size_t) l] = ! s.mute[(size_t) l]; });
    sections[(size_t) juce::roundToInt (v ("section"))].mute = snap()->mute;
}
void Processor::octave (int lane, int dir, const std::vector<int>* only)
{
    if (isDrum (lane)) return;
    remember();
    edit ([lane, dir, only] (Snap& s) { auto& v = s.lane[(size_t) lane]; for (int i = 0; i < (int) v.size(); ++i) if (only == nullptr || std::find (only->begin(), only->end(), i) != only->end()) v[(size_t) i].note = juce::jlimit (12, 115, v[(size_t) i].note + 12 * dir); });
    remember();
}
void Processor::rerollLane (int lane)
{
    remember();
    auto S = snap(); GenOpts opt; opt.melChar = melCharSel; opt.section = mainSec; const auto other = makeFromGroove (groove, giro, S->key, S->minor, half, (juce::uint32) rng.nextInt() | 1u, fx(), withMode (opt));
    edit ([lane, &other] (Snap& s) { s.lane[(size_t) lane] = other.lane[(size_t) lane]; });
    remember();
}
void Processor::loadPreset (int i)
{
    const auto& P = fluxPresets(); if (i < 0 || i >= (int) P.size()) return;
    const auto& p = P[(size_t) i]; remember();
    const int gi = giroIndex (p.giro); const bool mn = gi >= 0 ? jpg::progBank()[(size_t) gi].minor : true;
    seed = p.seed; groove = -2;   // forza l'arrangiamento del genere
    loadGroove (jpg::styleIndex (p.groove), gi, p.key, mn, p.half, false);
    loadingSec = true; setV ("density", p.m.density); setV ("energy", p.m.energy); setV ("movement", p.m.movement); setV ("space", p.m.space); loadingSec = false;
    songForm = p.form; setSong (songForms()[(size_t) juce::jlimit (0, (int) songForms().size() - 1, p.form)].parts);
    curPreset = i; remember();
}
void Processor::arrangeSections()
{
    auto S = snap();
    for (int s = 0; s < NSEC; ++s) { sections[(size_t) s].m = secMacros (s); sections[(size_t) s].mute = secMute (s, S->mute, *S); }
}
Macros Processor::mixMacros (int sec) const
{   // manopole generali + spostamento della sezione rispetto al centro
    Macros M = macros(); if (sec < 0 || sec >= NSEC) return M;
    const Macros D0 {}; const auto& Sm = sections[(size_t) sec].m;
    M.density = juce::jlimit (0.0f, 1.0f, M.density + Sm.density - D0.density); M.energy = juce::jlimit (0.0f, 1.0f, M.energy + Sm.energy - D0.energy);
    M.movement = juce::jlimit (0.0f, 1.0f, M.movement + Sm.movement - D0.movement); M.space = juce::jlimit (0.0f, 1.0f, M.space + Sm.space - D0.space);
    return M;
}
void Processor::barFor (int absBar, Macros& M, BarCtx& c, bool forceSong) const
{
    c = {};
    const auto sg = song();
    if ((forceSong || v ("song") > 0.5f) && sg != nullptr && ! sg->empty())
    {
        int part = 0, in = 0; songAt (*sg, absBar, part, in);
        const int sec = (*sg)[(size_t) part].sec;
        M = mixMacros (sec);
        c.mute = sections[(size_t) sec].mute; c.useMute = true; c.role = roleAt (*sg, part, in);
        c.sec = sec; c.seedAdd = (juce::uint32) part * 7919u;   // la stessa sezione ripetuta (seconda strofa) non e' identica
    }
    else M = mixMacros (juce::roundToInt (v ("section")));
    M.human = v ("human");
    if (const juce::uint32 sm = soloMask.load())
    {   // SOLO: suonano solo le corsie in solo
        if (! c.useMute) { c.mute = snap()->mute; c.useMute = true; }
        for (int l = 0; l < NL; ++l) if ((sm & (1u << l)) == 0) c.mute[(size_t) l] = true;
    }
}
void Processor::remember()
{
    Hist h { snap(), seed.load(), groove, giro, half };
    if (histIdx >= 0 && histIdx < (int) hist.size() && hist[(size_t) histIdx].s == h.s && hist[(size_t) histIdx].seed == h.seed) return;
    hist.erase (hist.begin() + (histIdx + 1), hist.end());
    hist.push_back (h); if (hist.size() > 60) hist.erase (hist.begin());
    histIdx = (int) hist.size() - 1;
}
bool Processor::histStep (int dir)
{
    remember();
    const int to = histIdx + dir; if (to < 0 || to >= (int) hist.size()) return false;
    histIdx = to; const auto& h = hist[(size_t) to];
    seed = h.seed; groove = h.groove; giro = h.giro; half = h.half; publish (h.s); allOff = true;
    return true;
}
std::vector<juce::File> Processor::userPool (int lane) const
{
    std::vector<juce::File> out;
    static const char* cats[NL][2] = { { "KICK", "" }, { "SNARE", "CLAP / SNAP" }, { "HAT", "" }, { "PERC", "OPEN HAT" }, { "808", "" },
                                       { "MELODICI", "" }, { "MELODICI", "" }, { "MELODICI", "" }, { "MELODICI", "" }, { "MELODICI", "" }, { "MELODICI", "" }, { "VOCI", "FX" } };
    static const float maxDur[NL] = { 1.6f, 1.6f, 1.2f, 1.6f, 4.0f, 4.0f, 4.0f, 8.0f, 1.5f, 3.0f, 6.0f, 3.0f };
    const auto base = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot Sampler").getChildFile ("Samples");
    for (auto* cc : cats[lane])
    {
        const juce::String cat (cc); if (cat.isEmpty()) continue;
        auto dir = base.getChildFile (juce::File::createLegalFileName (cat.replace (" / ", " e ")));
        if (dir.isDirectory()) for (auto& f : dir.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg")) out.push_back (f);
        for (auto& e : sampleIndex->entries (cat)) if (e.dur <= 0 || e.dur <= maxDur[lane]) out.push_back (juce::File (e.path));
    }
    return out;
}
bool Processor::loadLaneFile (int lane, const juce::File& f, int forceRoot)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f)); if (rd == nullptr) return false;
    const int n = (int) juce::jmin<juce::int64> (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 40)); if (n < 16) return false;
    auto s = std::make_shared<joc::SampleData>(); s->sr = rd->sampleRate; s->name = f.getFileNameWithoutExtension(); s->path = f.getFullPathName();
    s->buf.setSize (2, n); rd->read (&s->buf, 0, n, 0, true, true); if (rd->numChannels == 1) s->buf.copyFrom (1, 0, s->buf, 0, 0, n);
    // normalizzato a -6 dBFS di picco: ogni campione entra allo stesso livello
    const float pk = s->buf.getMagnitude (0, n); if (pk > 1e-4f) s->buf.applyGain (0.5f / pk);
    LaneSound ls = (*sounds())[(size_t) lane]; ls.kind = 2; ls.smp = s; ls.path = f.getFullPathName(); ls.root = 60;
    // nota del campione: dal nome (C3, A#2...) se c'e', altrimenti DO centrale
    { static const char* nn[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
      const auto up = f.getFileNameWithoutExtension().toUpperCase();
      for (int k = 11; k >= 0; --k) for (int o = 0; o <= 6; ++o) { const juce::String t = juce::String (nn[k]) + juce::String (o); if (up.contains (" " + t) || up.contains ("_" + t) || up.endsWith (t)) { ls.root = 12 * (o + 2) + k; k = -1; break; } } }
    if (forceRoot >= 0) ls.root = forceRoot;
    setSound (lane, ls); return true;
}
bool Processor::loadRowFile (int row, const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f)); if (rd == nullptr) return false;
    const int n = (int) juce::jmin<juce::int64> (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 10)); if (n < 16) return false;
    auto s = std::make_shared<joc::SampleData>(); s->sr = rd->sampleRate; s->name = f.getFileNameWithoutExtension(); s->path = f.getFullPathName();
    s->buf.setSize (2, n); rd->read (&s->buf, 0, n, 0, true, true); if (rd->numChannels == 1) s->buf.copyFrom (1, 0, s->buf, 0, 0, n);
    const float pk = s->buf.getMagnitude (0, n); if (pk > 1e-4f) s->buf.applyGain (0.5f / pk);
    LaneSound ls = (*drumSounds())[(size_t) row]; ls.kind = 2; ls.smp = s; ls.path = f.getFullPathName(); ls.root = 60;
    setDrumSound (row, ls); return true;
}
std::vector<juce::File> Processor::rowPool (int row) const
{
    // i tuoi suoni per quella riga: cartelle del Sampler, SCAN, e la cartella del kit
    static const char* cats[kDR] = { "KICK", "SNARE", "CLAP / SNAP", "PERC", "HAT", "OPEN HAT", "PERC", "CYMBAL" };
    std::vector<juce::File> out;
    const auto base = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot Sampler").getChildFile ("Samples");
    const juce::String cat (cats[row]);
    auto dir = base.getChildFile (juce::File::createLegalFileName (cat.replace (" / ", " e ")));
    if (dir.isDirectory()) for (auto& f : dir.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg")) out.push_back (f);
    for (auto& e : sampleIndex->entries (cat)) if (e.dur <= 0 || e.dur <= (row == DR_CRASH ? 6.0f : 1.6f)) out.push_back (juce::File (e.path));
    for (auto& f : kitPool[(size_t) rowLane (row)])
    {
        const auto nm = f.getFileName().toLowerCase();
        const bool fits = row == DR_CLAP ? nm.contains ("clap") || nm.contains ("snap") : row == DR_RIM ? nm.contains ("rim") || nm.contains ("stick") : row == DR_OHAT ? nm.contains ("open") || nm.contains ("oh")
                        : row == DR_CRASH ? nm.contains ("crash") || nm.contains ("cymbal") || nm.contains ("ride") : row == DR_SNARE ? ! nm.contains ("clap") : true;
        if (fits) out.push_back (f);
    }
    return out;
}
void Processor::stepRowSound (int row, int dir)
{
    LaneSound s = (*drumSounds())[(size_t) row];
    if (s.folder.isNotEmpty())
    {
        auto v = juce::File (s.folder).findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        std::sort (v.begin(), v.end(), [] (const juce::File& a, const juce::File& b) { return a.getFullPathName().compareNatural (b.getFullPathName()) < 0; });
        if (! v.isEmpty()) { int idx = v.indexOf (juce::File (s.path)); const int n = v.size(); idx = ((idx < 0 ? (dir > 0 ? -1 : 0) : idx) + dir + n) % n; if (loadRowFile (row, v[idx])) { auto t = (*drumSounds())[(size_t) row]; t.folder = s.folder; setDrumSound (row, t); } return; }
    }
    if (s.kind == 2)
    {
        auto pool = rowPool (row);
        if (! pool.empty()) { int idx = -1; for (int i = 0; i < (int) pool.size(); ++i) if (pool[(size_t) i].getFullPathName() == s.path) idx = i; const int n = (int) pool.size(); idx = ((idx < 0 ? 0 : idx) + dir + n) % n; loadRowFile (row, pool[(size_t) idx]); return; }
    }
    // synth: le varianti della sua famiglia (dal suono della corsia si parte da quella attuale)
    const int sl = rowSynthLane (row), n = synthCount (sl);
    int cur = s.kind == 0 ? s.synth : row == DR_CLAP ? 1 : row == DR_RIM ? 2 : (*sounds())[(size_t) sl].synth;
    s.kind = 0; s.smp = nullptr; s.synth = ((cur + dir) % n + n) % n; setDrumSound (row, s);
}
std::vector<jpg::Chd> Processor::currentGiro() const
{
    auto S = snap();
    if (fixedOn && ! fixed.giro.empty()) return fixed.giro;
    const int gi = giro >= 0 ? giro : autoGiro (groove, S->minor, seed.load());
    if (gi >= 0 && gi < (int) jpg::progBank().size()) return jpg::progBank()[(size_t) gi].ch;
    return {};
}
void Processor::loadDrumPreset (int style, int bank, juce::uint32 dseed, const juce::String& name)
{
    if (style < 0 || style >= (int) jpg::dstyles().size()) return;
    remember();
    const auto M = snap();
    Fixed F = fixedOn ? fixed : Fixed();
    for (int l = 0; l < NL; ++l) if (l > PERC && l != BASS && ! F.has[(size_t) l]) { F.lane[(size_t) l] = M->lane[(size_t) l]; F.has[(size_t) l] = true; }
    for (int l = KICK; l <= PERC; ++l) F.has[(size_t) l] = false;
    const bool keepBass = lockLane[BASS] || (fixedOn && fixed.has[BASS]);
    if (keepBass) { F.lane[BASS] = M->lane[BASS]; F.has[BASS] = true; } else F.has[BASS] = false;
    F.giro = currentGiro();   // stesso giro: l'808 nuovo suona le stesse note
    GenOpts o; o.section = mainSec; o.drumBank = bank; o.drumSeed = dseed != 0 ? dseed : 1u + (juce::uint32) bank;
    const Snap A = makeFromGroove (style, giro, M->key, M->minor, half, seed.load(), &F, withMode (o));
    edit ([&] (Snap& s) { for (int l = KICK; l <= PERC; ++l) if (! lockLane[(size_t) l]) s.lane[(size_t) l] = A.lane[(size_t) l]; if (! keepBass) s.lane[BASS] = A.lane[BASS]; });
    drumPresetStyle = style; drumPresetName = name; varHas = false;
    remember();
}
juce::String Processor::varyDrums (float amt, int where)
{
    const auto M = snap();
    const bool keepBass = lockLane[BASS] || (fixedOn && fixed.has[BASS]);
    std::array<std::vector<Note>, 5> cur; for (int l = KICK; l <= PERC; ++l) cur[(size_t) l] = M->lane[(size_t) l]; cur[4] = M->lane[BASS];
    if (! varHas || cur != varOut) { varBase = cur; varHas = true; }   // riparte sempre dalla batteria di base: la quantita' si dosa davvero
    static const int roleOfRow[kDR] = { jps::R_KICK, jps::R_SNARE, jps::R_CLAP, jps::R_RIM, jps::R_HAT, jps::R_OPEN, jps::R_PERC, jps::R_CYM };
    static const int rowOfRole[jps::kRoles] = { 0, 1, 2, 3, 4, 5, 6, -1, 7, -1 };
    std::vector<jps::Ev> ev;
    for (int l = KICK; l <= PERC; ++l) for (auto& n : varBase[(size_t) l]) { const int r = drumRowOf (l, n.note); if (r >= 0) ev.push_back ({ n.t * 96.0, roleOfRow[r], n.vel }); }
    auto bass = varBase[4]; std::sort (bass.begin(), bass.end(), [] (const Note& a, const Note& b) { return a.t < b.t; });
    if (! keepBass) for (size_t i = 0; i < bass.size(); ++i) ev.push_back ({ bass[i].t * 96.0, jps::R_808, 1000 + (int) i });   // l'808 si sposta con la cassa
    std::sort (ev.begin(), ev.end(), [] (const jps::Ev& a, const jps::Ev& b) { return a.tick < b.tick; });
    int changes = 0;
    const auto out = jps::vary (ev, BARS, amt, where, (juce::uint32) rng.nextInt() | 1u, &changes);
    std::array<std::vector<Note>, 5> res;
    for (auto& e : out)
    {
        const float t = (float) (e.tick / 96.0); if (t < 0 || t >= BARS * BPB) continue;
        if (e.role == jps::R_808)
        {
            if (e.vel >= 1000 && e.vel - 1000 < (int) bass.size()) { auto n = bass[(size_t) (e.vel - 1000)]; n.t = t; res[4].push_back (n); }
            else { Note n { t, 0.25f, 36, 100 }; for (auto& b : bass) if (b.t <= t) n.note = b.note; if (bass.empty() || bass.front().t > t) n.note = bass.empty() ? 36 : bass.front().note; res[4].push_back (n); }
            continue;
        }
        const int row = rowOfRole[e.role]; if (row < 0) continue;
        res[(size_t) rowLane (row)].push_back ({ t, juce::jmin (rowLen (row), BARS * BPB - t - 0.01f), rowNote (row), juce::jlimit (1, 127, e.vel) });
    }
    if (keepBass) res[4] = cur[4];
    else
    {   // ogni nota dell'808 dura fino alla successiva
        auto& b = res[4]; std::sort (b.begin(), b.end(), [] (const Note& x, const Note& y) { return x.t < y.t; });
        for (size_t i = 0; i < b.size(); ++i) { const float nx = i + 1 < b.size() ? b[i + 1].t : (float) (BARS * BPB); b[i].len = juce::jlimit (0.1f, juce::jmax (0.1f, nx - b[i].t - 0.02f), b[i].len); if (i + 1 < b.size() && b[i].len < 0.2f && nx - b[i].t > 0.3f) b[i].len = nx - b[i].t - 0.05f; }
    }
    for (int l = KICK; l <= PERC; ++l) std::sort (res[(size_t) l].begin(), res[(size_t) l].end(), [] (const Note& x, const Note& y) { return x.t < y.t; });
    remember();
    edit ([&] (Snap& s) { for (int l = KICK; l <= PERC; ++l) if (! lockLane[(size_t) l]) s.lane[(size_t) l] = res[(size_t) l]; if (! keepBass) s.lane[BASS] = res[4]; });
    { const auto N = snap(); for (int l = KICK; l <= PERC; ++l) varOut[(size_t) l] = N->lane[(size_t) l]; varOut[4] = N->lane[BASS]; }
    remember();
    static const char* wn[] = { "fine frase (4a e 8a)", "seconda meta'", "ovunque" };
    return "VARIA " + juce::String (juce::roundToInt (amt * 100)) + "% su " + wn[juce::jlimit (0, 2, where)] + ": " + juce::String (changes) + (changes == 1 ? " cambio" : " cambi") + " (rifallo per un'altra versione)";
}
void Processor::rerollDrums()
{
    remember();
    auto S = snap(); GenOpts opt; opt.melChar = melCharSel; opt.section = mainSec; const auto other = makeFromGroove (groove, giro, S->key, S->minor, half, (juce::uint32) rng.nextInt() | 1u, fx(), withMode (opt));
    edit ([&other] (Snap& s) { for (int l = KICK; l <= PERC; ++l) s.lane[(size_t) l] = other.lane[(size_t) l]; });
    remember();
}
bool Processor::analyseFile (const juce::File& f)
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Flux").getChildFile ("Fette");
    an = f.hasFileExtension ("mid;midi") ? analyseMidi (f) : analyseAudio (f, dir);
    if (an.ok) adviseOn (an, groove);
    anOpen = an.ok; return an.ok;
}
void Processor::clearFixed()
{
    for (int l = 0; l < NL; ++l) if (fixed.has[(size_t) l]) lockLane[(size_t) l] = false;
    fixed = {}; fixedOn = false; fixedName = {};
}
void Processor::applyAnalysis (int mode, int grooveChoice)
{
    if (! an.ok) return;
    scaleMode = 0;   // il file decide la sua scala
    remember();
    clearFixed();
    Fixed F;
    int gi = -1;
    if (! an.chords.empty()) { if (an.giroMatch >= 0) gi = an.giroMatch; else F.giro = an.chords; }
    if (mode == 0) for (int l = 0; l < NL; ++l) if (an.has[(size_t) l]) { F.lane[(size_t) l] = an.lane[(size_t) l]; F.has[(size_t) l] = true; lockLane[(size_t) l] = true; }
    F.loopChop = mode == 0 && an.kind == AK_AUDIO_MEL;
    fixed = F; fixedOn = fixed.any(); fixedKey = an.key; fixedName = an.name;
    const bool hasHarm = ! an.chords.empty();
    const int key = hasHarm ? an.key : snap()->key; const bool mn = hasHarm ? an.minor : snap()->minor;
    seed = (juce::uint32) rng.nextInt() | 1u;
    groove = -2;   // arrangiamento del genere scelto
    loadGroove (grooveChoice, gi, key, mn, false, false);
    if (mode == 0)
    {
        if (an.kind == AK_AUDIO_MEL) { loadLaneFile (CHOP, an.file, 60); auto s = (*sounds())[CHOP]; s.rev = 0; s.dly = 0; setSound (CHOP, s); }
        if (an.kind == AK_AUDIO_DRUMS) for (int l = KICK; l <= PERC; ++l) if (an.slices[l].isNotEmpty()) loadLaneFile (l, juce::File (an.slices[l]));
    }
    curPreset = -1; anOpen = false;
    remember();
}
std::vector<juce::File> Processor::folderFiles (int lane)
{
    const auto fo = (*sounds())[(size_t) lane].folder;
    if (fo.isEmpty()) return {};
    if (folderCacheKey[(size_t) lane] != fo)
    {
        auto v = juce::File (fo).findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        std::sort (v.begin(), v.end(), [] (const juce::File& a, const juce::File& b) { return a.getFullPathName().compareNatural (b.getFullPathName()) < 0; });
        if (v.size() > 3000) v.resize (3000);
        folderCache[(size_t) lane] = std::vector<juce::File> (v.begin(), v.end()); folderCacheKey[(size_t) lane] = fo;
    }
    return folderCache[(size_t) lane];
}
int Processor::setKitFolder (const juce::File& dir)
{
    for (auto& p : kitPool) p.clear();
    kitFolder = dir.getFullPathName(); if (! dir.isDirectory()) { kitFolder = {}; return 0; }
    auto files = dir.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
    juce::AudioFormatManager fm; fm.registerBasicFormats(); int analysed = 0, found = 0;
    for (int i = 0; i < files.size() && i < 4000; ++i)
    {
        const auto& f = files.getReference (i); bool os = false; int lp = 0;
        juce::String cat = jp::SampleIndex::classifyName (f, os, lp);
        if (cat.isEmpty() && analysed < 250) { float dur = 0; cat = jp::SampleIndex::classify (f, fm, dur); ++analysed; }
        std::vector<int> ls;
        if (cat == "KICK") ls = { KICK }; else if (cat == "SNARE" || cat.startsWith ("CLAP")) ls = { SNARE }; else if (cat == "HAT") ls = { HATS };
        else if (cat == "OPEN HAT" || cat == "PERC" || cat == "TOM" || cat == "CYMBAL") ls = { PERC }; else if (cat == "808") ls = { BASS };
        else if (cat == "MELODICI") ls = { CHORDS, GUITAR, PAD, ARP, MEL, COUNTER }; else if (cat == "VOCI" || cat == "FX") ls = { CHOP };
        for (int l : ls) kitPool[(size_t) l].push_back (f);
        found += ! ls.empty();
    }
    return found;
}
void Processor::stepSound (int lane, int dir)
{
    LaneSound s = (*sounds())[(size_t) lane];
    auto stepIn = [&] (const std::vector<juce::File>& v)
    {
        if (v.empty()) return false; const int n = (int) v.size(); int idx = -1;
        for (int i = 0; i < n; ++i) if (v[(size_t) i].getFullPathName() == s.path) { idx = i; break; }
        for (int k = 0; k < juce::jmin (n, 8); ++k) { idx = ((idx < 0 ? (dir > 0 ? -1 : 0) : idx) + dir + n) % n; if (loadLaneFile (lane, v[(size_t) idx])) return true; }
        return false;
    };
    if (s.folder.isNotEmpty() && stepIn (folderFiles (lane))) return;
    if (s.kind == 2 && stepIn (kitSource == 3 && ! kitPool[(size_t) lane].empty() ? kitPool[(size_t) lane] : userPool (lane))) return;
    if (s.kind == 1) { for (int k = 0; k < 20; ++k) { randomSound (lane, 0); if ((*sounds())[(size_t) lane].kind == 1) return; } }
    const int n = synthCount (lane); s.kind = 0; s.smp = nullptr; s.synth = ((s.synth + dir) % n + n) % n; setSound (lane, s);
}
juce::File Processor::partsDir (int lane) { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Flux").getChildFile ("Parti").getChildFile (laneName (lane)); }
juce::File Processor::savePart (int lane)
{
    auto S = snap(); const auto& v = S->lane[(size_t) lane]; if (v.empty()) return {};
    juce::MidiFile mf; mf.setTicksPerQuarterNote (960); juce::MidiMessageSequence sq;
    sq.addEvent (juce::MidiMessage::textMetaEvent (3, laneName (lane)), 0);
    const int ch = isDrum (lane) ? 10 : 1;
    for (auto& n : v) { sq.addEvent (juce::MidiMessage::noteOn (ch, n.note, (juce::uint8) juce::jlimit (1, 127, n.vel)), n.t * 960.0); sq.addEvent (juce::MidiMessage::noteOff (ch, n.note), (n.t + n.len) * 960.0); }
    sq.updateMatchedPairs(); mf.addTrack (sq);
    auto dir = partsDir (lane); dir.createDirectory();
    static const char* kn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (grooveName (groove) + " " + kn[S->key] + (S->minor ? "m" : "") + " " + juce::Time::getCurrentTime().formatted ("%d-%m %H.%M")), ".mid");
    juce::FileOutputStream os (f); if (os.openedOk()) mf.writeTo (os);
    return f;
}
std::vector<juce::File> Processor::savedParts (int lane) const
{
    auto v = partsDir (lane).findChildFiles (juce::File::findFiles, false, "*.mid");
    std::sort (v.begin(), v.end(), [] (const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
    std::vector<juce::File> o (v.begin(), v.end()); if (o.size() > 40) o.resize (40); return o;
}
void Processor::randomSound (int lane, int source)
{
    LaneSound ls = (*sounds())[(size_t) lane];
    // una cartella scelta per la corsia ha la precedenza, poi quella del kit
    if (ls.folder.isNotEmpty()) { auto v = folderFiles (lane); for (int k = 0; k < 6 && ! v.empty(); ++k) if (loadLaneFile (lane, v[(size_t) rng.nextInt ((int) v.size())])) return; }
    if (source == 3 && ! kitPool[(size_t) lane].empty()) { auto& v = kitPool[(size_t) lane]; for (int k = 0; k < 6; ++k) if (loadLaneFile (lane, v[(size_t) rng.nextInt ((int) v.size())])) return; }
    if (source > 0)
    {
        auto pool = userPool (lane);
        if (! pool.empty() && (source == 2 || rng.nextFloat() < 0.5f))
            for (int k = 0; k < 6; ++k) if (loadLaneFile (lane, pool[(size_t) rng.nextInt ((int) pool.size())])) return;
    }
    const int ct = cyTrack (lane);
    if (ct >= 0 && rng.nextFloat() < 0.5f)
    {
        ls.kind = 1; ls.desc = joc::randomDesc (ct, rng); ls.smp = joc::makeCyber (ls.desc); ls.root = 36;
        if (ls.smp) { const float pk = ls.smp->buf.getMagnitude (0, ls.smp->buf.getNumSamples()); if (pk > 1e-4f) ls.smp->buf.applyGain (0.5f / pk); }
    }
    else { ls.kind = 0; ls.synth = rng.nextInt (synthCount (lane)); ls.smp = nullptr; }
    setSound (lane, ls);
}
void Processor::storeMem (int i) { auto S = snap(); auto& m = mem[(size_t) i]; m.used = true; m.seed = seed.load(); m.m = macros(); m.rules = S->rules; m.mute = S->mute; }
void Processor::recallMem (int i)
{
    const auto& m = mem[(size_t) i]; if (! m.used) return;
    seed = m.seed; setV ("density", m.m.density); setV ("energy", m.m.energy); setV ("movement", m.m.movement); setV ("space", m.m.space);
    edit ([&m] (Snap& S) { S.rules = m.rules; S.mute = m.mute; });
}
bool Processor::importLane (int lane, const juce::File& f)
{
    juce::FileInputStream in (f); if (! in.openedOk()) return false;
    juce::MidiFile mf; if (! mf.readFrom (in)) return false;
    const double tpq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 960;
    std::vector<Note> notes;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*mf.getTrack (t)); seq.updateMatchedPairs();
        for (auto* e : seq)
            if (e->message.isNoteOn())
            {
                const float st = (float) (e->message.getTimeStamp() / tpq); if (st >= BARS * BPB) continue;
                const float en = e->noteOffObject != nullptr ? (float) (e->noteOffObject->message.getTimeStamp() / tpq) : st + 0.25f;
                notes.push_back ({ st, juce::jmax (0.05f, en - st), e->message.getNoteNumber(), e->message.getVelocity() });
            }
        if (! notes.empty()) break;
    }
    if (notes.empty()) return false;
    // pattern piu' corto di 4 battute: si ripete
    float endB = 0; for (auto& n : notes) endB = juce::jmax (endB, n.t + n.len); int bars = juce::jlimit (1, BARS, (int) std::ceil (endB / BPB - 0.01f)); bars = bars <= 1 ? 1 : bars <= 2 ? 2 : bars <= 4 ? 4 : 8;
    std::vector<Note> full; for (int rep = 0; rep * bars < BARS; ++rep) for (auto n : notes) { n.t += (float) (rep * bars * BPB); if (n.t < BARS * BPB) full.push_back (n); }
    remember(); edit ([lane, &full] (Snap& S) { S.lane[(size_t) lane] = full; }); remember();
    return true;
}
juce::File Processor::exportMidi (int bars, int only, bool whole)
{
    auto S = snap(); const double ppqT = 960;
    if (whole) bars = songBars (*song());
    juce::MidiFile mf; mf.setTicksPerQuarterNote ((int) ppqT);
    juce::MidiMessageSequence tempo; tempo.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (40.0, uiBpm.load()))), 0); mf.addTrack (tempo);
    for (int l = 0; l < NL; ++l)
    {
        if (only == -4 ? l > PERC : (only >= 0 && l != only)) continue;
        juce::MidiMessageSequence seq; auto nm = juce::MidiMessage::textMetaEvent (3, laneName (l)); seq.addEvent (nm, 0);
        BarEvents be;
        for (int b = 0; b < bars; ++b)
        {
            Macros M; BarCtx bc; barFor (b, M, bc, whole); auto SB = whole ? snapForSec (bc.sec) : S; renderBar (*SB, M, seed.load() + bc.seedAdd, b, be, &bc);
            for (int k = 0; k < be.n; ++k) if (be.ev[k].lane == l)
            {
                const double t = (b * BPB + be.ev[k].t) * ppqT;
                seq.addEvent (juce::MidiMessage::noteOn (1, be.ev[k].note, (juce::uint8) be.ev[k].vel), t);
                seq.addEvent (juce::MidiMessage::noteOff (1, be.ev[k].note), t + juce::jmax (10.0, be.ev[k].len * ppqT - 5));
            }
        }
        seq.updateMatchedPairs(); mf.addTrack (seq);
    }
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Flux"); dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName ("Flux " + grooveName (groove) + (whole ? juce::String (" BRANO") : juce::String()) + (only == -4 ? juce::String (" BATTERIA") : only >= 0 ? juce::String (" ") + laneName (only) : juce::String()) + " seme " + juce::String ((int) (seed.load() % 10000)) + ".mid"));
    f.deleteFile(); juce::FileOutputStream os (f); if (os.openedOk()) mf.writeTo (os); return f;
}

juce::File Processor::exportWav (int bars, int only, bool whole)
{
    // stesso pattern e stesse macro del MIDI, suonato offline con i suoni interni a 48 kHz
    auto S = snap(); const double wsr = 48000, bpm = juce::jmax (40.0, uiBpm.load()), spp = wsr * 60.0 / bpm;
    if (whole) bars = songBars (*song());
    auto ep = std::make_unique<Engine>(); auto& e = *ep; e.prepare (wsr); e.setSounds (eng.sounds()); e.solo = only; e.master = juce::Decibels::decibelsToGain (v ("vol")) * 0.7f; e.bpm = (float) bpm; e.fx = v ("fx");
    const int total = (int) (bars * BPB * spp + wsr * 2.0);
    juce::AudioBuffer<float> out (2, total); out.clear();
    struct T { juce::int64 at; int lane, note, vel; double len; }; std::vector<T> ev;
    BarEvents be;
    for (int b = 0; b < bars; ++b) { Macros M; BarCtx bc; barFor (b, M, bc, whole); auto SB = whole ? snapForSec (bc.sec) : S; renderBar (*SB, M, seed.load() + bc.seedAdd, b, be, &bc); for (int k = 0; k < be.n; ++k) ev.push_back ({ (juce::int64) std::llround ((b * BPB + be.ev[k].t) * spp), be.ev[k].lane, be.ev[k].note, be.ev[k].vel, juce::jmax (0.02f, be.ev[k].len) * spp }); }
    std::stable_sort (ev.begin(), ev.end(), [] (const T& a, const T& b2) { return a.at < b2.at; });
    e.begin(); juce::int64 cur = 0; float* L = out.getWritePointer (0); float* R = out.getWritePointer (1);
    for (auto& x : ev) { const auto at = juce::jlimit ((juce::int64) 0, (juce::int64) total, x.at); if (at > cur) { e.render (L + cur, R + cur, (int) (at - cur)); cur = at; } e.trigger (x.lane, x.note, x.vel, x.len); }
    if (cur < total) e.render (L + cur, R + cur, (int) (total - cur));
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Flux"); dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName ("Flux " + grooveName (groove) + (whole ? juce::String (" BRANO") : juce::String()) + (only == -4 ? juce::String (" BATTERIA") : only >= 0 ? juce::String (" ") + laneName (only) : juce::String()) + " " + juce::String (juce::roundToInt (bpm)) + " bpm.wav"));
    f.deleteFile();
    juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
    if (os != nullptr) if (auto* w = wav.createWriterFor (os.get(), wsr, 2, 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> ww (w); ww->writeFromAudioSampleBuffer (out, 0, total); }
    return f;
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear(); const int N = buffer.getNumSamples();
    juce::MidiBuffer in; in.swapWith (midi);
    // tastiera: la nota piu' bassa tenuta diventa la tonalita' di 808, melodia, contro e chop (il beat segue gli accordi che suoni)
    for (const auto m : in) { const auto& msg = m.getMessage(); if (msg.isNoteOn()) inDown[(size_t) msg.getNoteNumber()] = true; else if (msg.isNoteOff()) inDown[(size_t) msg.getNoteNumber()] = false; else if (msg.isAllNotesOff()) inDown.fill (false); }
    int trans = 0, root = -1;
    if (v ("follow") > 0.5f) for (int k = 0; k < 128; ++k) if (inDown[(size_t) k]) { root = k % 12; int d = ((root - snap()->key) % 12 + 12) % 12; if (d > 6) d -= 12; trans = d; break; }
    uiTrans = trans; uiFollowRoot = root;
    nh = 0;
    struct RenderAtEnd { Processor& p; juce::AudioBuffer<float>& b; ~RenderAtEnd() { p.renderKit (b); } } rae { *this, buffer };
    double p0 = 0, bpm = 120; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { playing = pos->getIsPlaying(); if (auto b = pos->getBpm()) bpm = *b; if (auto q = pos->getPpqPosition()) p0 = *q; }
    const bool preview = ! playing && v ("play") > 0.5f;
    if (preview) { p0 = ownPpq; ownPpq += N * bpm / 60.0 / sr; } else if (! playing) ownPpq = 0;
    uiBpm = bpm;
    // CATTURA: il MIDI che arriva sulla traccia (la tua clip) viene registrato per 8 battute e poi analizzato
    if (playing && capState.load() == 1) { capStart = std::floor (p0 / BPB) * BPB; capN = 0; capState = 2; }
    if (capState.load() == 2)
    {
        if (! playing) capState = 3;
        else
        {
            for (const auto m : in)
            {
                const auto& msg = m.getMessage(); if (! msg.isNoteOnOrOff()) continue;
                const float t = (float) (p0 + m.samplePosition * bpm / 60.0 / sr - capStart);
                if (t < -0.1f) continue;
                const int k = capN.load(); if (k < (int) capBuf.size()) { capBuf[(size_t) k] = { juce::jmax (0.0f, t), msg.getNoteNumber(), msg.getVelocity(), msg.getChannel(), msg.isNoteOn() }; capN = k + 1; }
            }
            capPos = (float) (p0 - capStart);
            if (p0 - capStart >= BARS * BPB) capState = 3;
        }
        if (capState.load() == 2) { lastEnd = -1; return; }   // mentre ascolta, Flux sta zitto
    }
    const bool drum1 = v ("drum1") > 0.5f;
    auto chOf = [drum1] (int l) { return drum1 && isDrum (l) ? 1 : l + 1; };
    auto flushAll = [&] (int at) { for (int i = 0; i < np; ++i) midi.addEvent (juce::MidiMessage::noteOff (pend[i].ch, pend[i].note), at); np = 0; for (int c = 1; c <= 16; ++c) midi.addEvent (juce::MidiMessage::allNotesOff (c), at); };
    if (allOff.exchange (false)) { flushAll (0); cacheBar[0] = cacheBar[1] = -9999; }
    if (! playing && ! preview) { if (lastEnd >= 0) flushAll (0); lastEnd = -1; uiPlaying = false; return; }
    uiPlaying = true; uiPpq = p0;
    const double p1 = p0 + N * bpm / 60.0 / sr, spp = sr * 60.0 / bpm;   // campioni per battito
    // posizioni in campioni assoluti calcolate dal ppq: lo stesso MIDI con qualsiasi buffer
    const juce::int64 s0 = (juce::int64) std::llround (p0 * spp), s1 = s0 + N;
    auto absOf = [spp] (double t) { return (juce::int64) std::llround (t * spp); };
    if (lastEnd >= 0 && (p0 < lastEnd - 0.01 || p0 > lastEnd + 0.25)) flushAll (0);   // salto della testina
    lastEnd = p1;
    // note-off dovuti
    for (int i = 0; i < np;)
    {
        const juce::int64 a = absOf (pend[i].end);
        if (a < s1) { midi.addEvent (juce::MidiMessage::noteOff (pend[i].ch, pend[i].note), (int) juce::jlimit ((juce::int64) 0, (juce::int64) N - 1, a - s0)); pend[i] = pend[--np]; }
        else ++i;
    }
    audioSnap = snap(); const Snap* S = audioSnap.get(); juce::uint32 sd = seed.load();   // il pattern vecchio lo libera il timer
    for (int s = 0; s < NSEC; ++s) audioSec[(size_t) s] = secSnap (s);
    auto snapOf = [this, S] (int sec) -> const Snap* { if (! secDiff || sec < 0 || sec == mainSec) return S; const auto* p = audioSec[(size_t) sec].get(); return p != nullptr ? p : S; };
    const bool ab = abOriginal.load(); if (ab) sd = 1;
    const auto sgp = song(); const juce::uint32 sgk = (juce::uint32) (size_t) sgp.get();
    const int barA = juce::jmax (p0 >= 0 ? 0 : -100000, (int) std::floor (p0 / BPB - 0.01)), barB = (int) std::floor (p1 / BPB + 0.01);
    { int part = -1, in = 0; if (v ("song") > 0.5f && sgp != nullptr && ! sgp->empty()) songAt (*sgp, juce::jmax (0, (int) std::floor (p0 / BPB)), part, in); uiPart = part; }
    for (int bar = barA; bar <= barB; ++bar)
    {
        Macros M; BarCtx bc; barFor (bar, M, bc); if (ab) { M = { 0.5f, 0.5f, 0.0f, 0.0f, 0.0f }; bc = {}; }
        juce::uint32 mk = 0; for (int l = 0; l < NL; ++l) mk = mk * 2u + (bc.mute[(size_t) l] ? 1u : 0u);
        const Snap* SB = snapOf (bc.sec);
        const juce::uint32 key = hsh (hsh (snapGen.load() * 31u + secGen.load() + (juce::uint32) (bc.sec + 1) * 1000003u + bc.seedAdd, sd, (juce::uint32) (M.density * 1000) ^ ((juce::uint32) (M.energy * 1000) << 10), (juce::uint32) (M.movement * 1000) ^ ((juce::uint32) (M.space * 1000) << 10)),
                                      (juce::uint32) (M.human * 1000) + ((juce::uint32) bc.role << 12), mk + (bc.useMute ? 1u << 20 : 0u), sgk);
        const int ci = bar & 1;
        if (cacheBar[ci] != bar || cacheKey[ci] != key) { renderBar (*SB, M, sd + bc.seedAdd, bar, cache[ci], &bc); cacheBar[ci] = bar; cacheKey[ci] = key; }
        const auto& be = cache[ci];
        for (int k = 0; k < be.n; ++k)
        {
            const auto& e = be.ev[k]; const double t = bar * (double) BPB + e.t; const juce::int64 a = absOf (t);
            if (a < s0 || a >= s1) continue;
            const int off = (int) (a - s0), ch = chOf (e.lane);
            // la stessa nota ancora accesa (roll, ripetizioni): si chiude subito prima, cosi' il suo note-off non taglia quella nuova
            const int note = juce::jlimit (0, 127, e.note + (isDrum (e.lane) || (e.lane == CHOP && SB->chopLoop) ? 0 : trans));
            for (int i = 0; i < np; ++i) if (pend[i].ch == ch && pend[i].note == note) { midi.addEvent (juce::MidiMessage::noteOff (ch, note), off); pend[i] = pend[--np]; break; }
            midi.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) e.vel), off);
            if (np < 512) pend[np++] = { t + juce::jmax (0.02f, e.len), ch, note };
            if (nh < 1024) hits[nh++] = { off, e.lane, note, e.vel, juce::jmax (0.02f, e.len) * spp };
            uiHits[e.lane] = uiHits[e.lane].load() + 1;
        }
    }
}

void Processor::renderKit (juce::AudioBuffer<float>& b)
{
    const int N = b.getNumSamples(); if (N <= 0 || b.getNumChannels() < 2) return;
    eng.master = juce::Decibels::decibelsToGain (v ("vol")) * 0.7f; eng.bpm = (float) uiBpm.load(); eng.fx = v ("fx"); eng.begin();
    const bool on = v ("sound") > 0.5f;
    float* L = b.getWritePointer (0); float* R = b.getWritePointer (1);
    std::stable_sort (hits, hits + nh, [] (const Hit& a, const Hit& c) { return a.at < c.at; });
    int cur = 0;
    for (int i = 0; i < nh; ++i)
    {
        const int at = juce::jlimit (0, N, hits[i].at);
        if (at > cur) { eng.render (L + cur, R + cur, at - cur); cur = at; }
        if (on) eng.trigger (hits[i].lane, hits[i].note, hits[i].vel, hits[i].len);
    }
    if (cur < N) eng.render (L + cur, R + cur, N - cur);
    nh = 0;
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto st = apvts.copyState(); auto S = snap();
    juce::ValueTree fl ("FLUX"); fl.setProperty ("seed", (int) seed.load(), nullptr); fl.setProperty ("key", S->key, nullptr); fl.setProperty ("minor", S->minor, nullptr); fl.setProperty ("mode", scaleMode, nullptr); fl.setProperty ("starter", starter, nullptr); fl.setProperty ("lv", 3, nullptr);
    fl.setProperty ("groove", groove, nullptr); fl.setProperty ("giro", giro, nullptr); fl.setProperty ("half", half, nullptr); fl.setProperty ("kitSrc", kitSource, nullptr); fl.setProperty ("fmtWav", fmtWav, nullptr); fl.setProperty ("kitFolder", kitFolder, nullptr);
    { auto snd = sounds(); for (int l = 0; l < NL; ++l) { const auto& s = (*snd)[(size_t) l]; juce::ValueTree t ("SND");
        t.setProperty ("kind", s.kind, nullptr); t.setProperty ("synth", s.synth, nullptr); t.setProperty ("desc", joc::descToString (s.desc), nullptr); t.setProperty ("path", s.path, nullptr);
        t.setProperty ("root", s.root, nullptr); t.setProperty ("gain", s.gainDb, nullptr); t.setProperty ("rev", s.rev, nullptr); t.setProperty ("dly", s.dly, nullptr); t.setProperty ("folder", s.folder, nullptr); fl.appendChild (t, nullptr); } }
    { juce::StringArray sp; for (auto& p : *song()) sp.add (juce::String (p.sec) + ":" + juce::String (p.bars)); fl.setProperty ("song", sp.joinIntoString (","), nullptr); fl.setProperty ("songForm", songForm, nullptr); }
    if (fixedOn)
    {
        juce::ValueTree fx ("FIX"); fx.setProperty ("key", fixedKey, nullptr); fx.setProperty ("name", fixedName, nullptr);
        juce::StringArray gs; for (auto& c2 : fixed.giro) gs.add (juce::String (c2.root) + ":" + juce::String (c2.q)); fx.setProperty ("giro", gs.joinIntoString (","), nullptr);
        for (int l = 0; l < NL; ++l) if (fixed.has[(size_t) l])
        {
            juce::StringArray ns; for (auto& n : fixed.lane[(size_t) l]) ns.add (juce::String (n.t, 4) + ":" + juce::String (n.len, 4) + ":" + juce::String (n.note) + ":" + juce::String (n.vel));
            fx.setProperty ("l" + juce::String (l), ns.joinIntoString (";"), nullptr);
        }
        fl.appendChild (fx, nullptr);
    }
    {
        auto ds = drumSounds();
        for (int r = 0; r < kDR; ++r) { const auto& s = (*ds)[(size_t) r]; juce::ValueTree t ("DSND"); t.setProperty ("kind", s.kind, nullptr); t.setProperty ("synth", s.synth, nullptr); t.setProperty ("path", s.path, nullptr); t.setProperty ("gain", s.gainDb, nullptr); t.setProperty ("folder", s.folder, nullptr); fl.appendChild (t, nullptr); }
        juce::String rm; for (bool b : snap()->rowMute) rm << (b ? "1" : "0"); fl.setProperty ("rowMute", rm, nullptr);
    }
    { juce::String lk; for (bool b : lockLane) lk << (b ? "1" : "0"); fl.setProperty ("lockLane", lk, nullptr); fl.setProperty ("locks", (lockGroove ? 1 : 0) + (lockGiro ? 2 : 0) + (lockKey ? 4 : 0), nullptr); fl.setProperty ("preset", curPreset, nullptr); }
    for (int l = 0; l < NL; ++l)
    {
        juce::ValueTree ln ("LANE"); ln.setProperty ("var", S->var[(size_t) l], nullptr); ln.setProperty ("mute", S->mute[(size_t) l], nullptr);
        juce::StringArray ns; for (auto& n : S->lane[(size_t) l]) ns.add (juce::String (n.t, 4) + ":" + juce::String (n.len, 4) + ":" + juce::String (n.note) + ":" + juce::String (n.vel));
        ln.setProperty ("notes", ns.joinIntoString (";"), nullptr); fl.appendChild (ln, nullptr);
    }
    fl.setProperty ("secDiff", secDiff, nullptr); fl.setProperty ("melChar", melCharSel, nullptr);
    for (int s = 0; s < NSEC; ++s)
    {
        bool any = false; for (bool b : secHas[(size_t) s]) any |= b; if (! any) continue;
        juce::ValueTree sp ("SECP"); sp.setProperty ("s", s, nullptr);
        for (int l = 0; l < NL; ++l) if (secHas[(size_t) s][(size_t) l]) { juce::StringArray ns; for (auto& n : secOv[(size_t) s][(size_t) l]) ns.add (juce::String (n.t, 4) + ":" + juce::String (n.len, 4) + ":" + juce::String (n.note) + ":" + juce::String (n.vel)); sp.setProperty ("l" + juce::String (l), ns.joinIntoString (";"), nullptr); }
        fl.appendChild (sp, nullptr);
    }
    for (auto& r : S->rules) { juce::ValueTree rt ("RULE"); rt.setProperty ("f", r.from, nullptr); rt.setProperty ("t", r.to, nullptr); rt.setProperty ("y", r.type, nullptr); rt.setProperty ("on", r.on, nullptr); fl.appendChild (rt, nullptr); }
    for (int s = 0; s < NSEC; ++s)
    {
        juce::ValueTree sc ("SEC"); const auto& m = sections[(size_t) s].m; sc.setProperty ("m", juce::String (m.density) + ";" + juce::String (m.energy) + ";" + juce::String (m.movement) + ";" + juce::String (m.space), nullptr);
        juce::String mu; for (bool b : sections[(size_t) s].mute) mu << (b ? "1" : "0"); sc.setProperty ("mu", mu, nullptr); fl.appendChild (sc, nullptr);
    }
    st.appendChild (fl, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    restored = true;
    auto x = getXmlFromBinary (data, size); if (! x) return;
    auto t = juce::ValueTree::fromXml (*x); if (! t.isValid()) return;
    auto fl = t.getChildWithName ("FLUX"); if (fl.isValid()) t.removeChild (fl, nullptr);
    apvts.replaceState (t);
    if (! fl.isValid()) return;
    seed = (juce::uint32) (int) fl.getProperty ("seed", 1); starter = fl.getProperty ("starter", 0);
    { static const char* nm[] = { "Trap", "Drill UK", "Boom Bap" }; groove = fl.getProperty ("groove", starter >= 0 && starter < 3 ? jpg::styleIndex (nm[starter]) : -1); }
    giro = fl.getProperty ("giro", -1); half = fl.getProperty ("half", false); kitSource = fl.getProperty ("kitSrc", 1); fmtWav = fl.getProperty ("fmtWav", false);
    { const juce::String kf = fl.getProperty ("kitFolder").toString(); if (kf.isNotEmpty() && kf != kitFolder) setKitFolder (juce::File (kf)); else if (kf.isEmpty()) { kitFolder = {}; for (auto& p : kitPool) p.clear(); } }
    const bool old8 = (int) fl.getProperty ("lv", 1) < 2;   // sessione con le vecchie 8 corsie
    auto mapL = [old8] (int l) { return old8 ? fromOldLane (l) : l; };
    { auto snd = std::make_shared<Sounds>(); int li = 0;
      for (auto c2 : fl) if (c2.hasType ("SND") && li < (old8 ? 8 : NL))
      {
          auto& s = (*snd)[(size_t) mapL (li)]; s.kind = c2.getProperty ("kind", 0); s.synth = c2.getProperty ("synth", 0); joc::descFromString (c2.getProperty ("desc").toString(), s.desc);
          s.path = c2.getProperty ("path").toString(); s.root = c2.getProperty ("root", 60); s.gainDb = (float) (double) c2.getProperty ("gain", 0.0);
          s.rev = (float) (double) c2.getProperty ("rev", -1.0); s.dly = (float) (double) c2.getProperty ("dly", -1.0); s.folder = c2.getProperty ("folder").toString();
          if (s.kind == 1) { s.smp = joc::makeCyber (s.desc); if (s.smp) { const float pk = s.smp->buf.getMagnitude (0, s.smp->buf.getNumSamples()); if (pk > 1e-4f) s.smp->buf.applyGain (0.5f / pk); } }
          ++li;
      }
      eng.setSounds (snd);
      for (int l = 0; l < NL; ++l) if ((*snd)[(size_t) l].kind == 2) { const auto g = (*snd)[(size_t) l].gainDb; if (! loadLaneFile (l, juce::File ((*snd)[(size_t) l].path), (*snd)[(size_t) l].root)) { auto n = (*sounds())[(size_t) l]; n.kind = 0; n.smp = nullptr; setSound (l, n); } else { auto n = (*sounds())[(size_t) l]; n.gainDb = g; n.rev = (*snd)[(size_t) l].rev; n.dly = (*snd)[(size_t) l].dly; n.folder = (*snd)[(size_t) l].folder; setSound (l, n); } } }
    auto S = std::make_shared<Snap>(); S->key = fl.getProperty ("key", 9); S->minor = fl.getProperty ("minor", true); scaleMode = fl.getProperty ("mode", 0); S->mode = scaleMode;
    int l = 0, s = 0, secMuteSaved = 0;
    for (int k = 0; k < NSEC; ++k) sections[(size_t) k].m = secMacros (k);
    for (auto c : fl)
    {
        if (c.hasType ("LANE") && l < (old8 ? 8 : NL))
        {
            const int L = mapL (l);
            S->var[(size_t) L] = c.getProperty ("var", true); S->mute[(size_t) L] = c.getProperty ("mute", false);
            for (auto& tok : juce::StringArray::fromTokens (c.getProperty ("notes").toString(), ";", "")) { auto p = juce::StringArray::fromTokens (tok, ":", ""); if (p.size() == 4) S->lane[(size_t) L].push_back ({ p[0].getFloatValue(), p[1].getFloatValue(), p[2].getIntValue(), p[3].getIntValue() }); }
            ++l;
        }
        else if (c.hasType ("RULE")) S->rules.push_back ({ mapL ((int) c.getProperty ("f")), mapL ((int) c.getProperty ("t")), (int) c.getProperty ("y"), (bool) c.getProperty ("on") });
        else if (c.hasType ("SEC") && s < NSEC)
        {
            auto p = juce::StringArray::fromTokens (c.getProperty ("m").toString(), ";", ""); if (p.size() == 4) sections[(size_t) s].m = { p[0].getFloatValue(), p[1].getFloatValue(), p[2].getFloatValue(), p[3].getFloatValue() };
            const juce::String mu = c.getProperty ("mu").toString(); if (mu.length() == NL) { for (int i = 0; i < NL; ++i) sections[(size_t) s].mute[(size_t) i] = mu[i] == '1'; secMuteSaved |= 1 << s; }
            ++s;
        }
    }
    if (old8) for (int L : { CHORDS, GUITAR, PAD, ARP }) S->mute[(size_t) L] = true;
    // sessioni con il pattern da 4 battute: la seconda meta' ripete la prima
    if ((int) fl.getProperty ("lv", 1) < 3) for (auto& ln : S->lane) { const auto n0 = ln.size(); for (size_t i = 0; i < n0; ++i) { auto n = ln[i]; if (n.t < 16) { n.t += 16; ln.push_back (n); } } }
    S->fam = famOfGroove (groove);
    {
        Song sg; for (auto& tok : juce::StringArray::fromTokens (fl.getProperty ("song").toString(), ",", "")) { auto p = juce::StringArray::fromTokens (tok, ":", ""); if (p.size() == 2) sg.push_back ({ juce::jlimit (0, NSEC - 1, p[0].getIntValue()), juce::jlimit (1, 64, p[1].getIntValue()) }); }
        if (sg.empty()) sg = songForms()[0].parts; setSong (sg); songForm = fl.getProperty ("songForm", 0);
        const juce::String lk = fl.getProperty ("lockLane").toString(); for (int i = 0; i < NL && i < lk.length(); ++i) lockLane[(size_t) i] = lk[i] == '1';
        {
            auto d = std::make_shared<DrumSounds> (defaultDrumSounds()); int r = 0;
            for (auto c2 : fl) if (c2.hasType ("DSND") && r < kDR)
            {
                auto& s = (*d)[(size_t) r]; s.kind = c2.getProperty ("kind", -1); s.synth = c2.getProperty ("synth", 0); s.path = c2.getProperty ("path").toString(); s.gainDb = (float) (double) c2.getProperty ("gain", 0.0); s.folder = c2.getProperty ("folder").toString();
                ++r;
            }
            eng.setDrumSounds (d);
            for (int k = 0; k < kDR; ++k) if ((*d)[(size_t) k].kind == 2) { const auto keep = (*d)[(size_t) k]; if (loadRowFile (k, juce::File (keep.path))) { auto t = (*drumSounds())[(size_t) k]; t.gainDb = keep.gainDb; t.folder = keep.folder; setDrumSound (k, t); } else { auto t = keep; t.kind = -1; setDrumSound (k, t); } }
            const juce::String rm = fl.getProperty ("rowMute").toString();
            if (rm.length() == kDR) edit ([rm] (Snap& s) { for (int k = 0; k < kDR; ++k) s.rowMute[(size_t) k] = rm[k] == '1'; });
        }
        clearFixed();
        auto fxv = fl.getChildWithName ("FIX");
        if (fxv.isValid())
        {
            fixedKey = fxv.getProperty ("key", 0); fixedName = fxv.getProperty ("name").toString();
            for (auto& tok : juce::StringArray::fromTokens (fxv.getProperty ("giro").toString(), ",", "")) { auto p = juce::StringArray::fromTokens (tok, ":", ""); if (p.size() == 2) fixed.giro.push_back ({ p[0].getIntValue(), p[1].getIntValue() }); }
            for (int l = 0; l < NL; ++l) if (fxv.hasProperty ("l" + juce::String (l)))
            {
                fixed.has[(size_t) l] = true;
                for (auto& tok : juce::StringArray::fromTokens (fxv.getProperty ("l" + juce::String (l)).toString(), ";", "")) { auto p = juce::StringArray::fromTokens (tok, ":", ""); if (p.size() == 4) fixed.lane[(size_t) l].push_back ({ p[0].getFloatValue(), p[1].getFloatValue(), p[2].getIntValue(), p[3].getIntValue() }); }
            }
            fixedOn = fixed.any();
        }
        const int lks = fl.getProperty ("locks", 0); lockGroove = lks & 1; lockGiro = lks & 2; lockKey = lks & 4; curPreset = fl.getProperty ("preset", -1);
    }
    publish (std::shared_ptr<const Snap> (S)); lastSection = juce::roundToInt (v ("section"));
    for (int k = 0; k < NSEC; ++k) if (! (secMuteSaved & (1 << k))) sections[(size_t) k].mute = secMute (k, S->mute, *S);
    secDiff = fl.getProperty ("secDiff", true); melCharSel = fl.getProperty ("melChar", -1);
    {
        bool anySec = false; for (auto& hh : secHas) hh = {};
        for (auto c2 : fl) if (c2.hasType ("SECP"))
        {
            const int s2 = c2.getProperty ("s", -1); if (s2 < 0 || s2 >= NSEC) continue;
            for (int l = 0; l < NL; ++l) if (c2.hasProperty ("l" + juce::String (l)))
            {
                auto& v2 = secOv[(size_t) s2][(size_t) l]; v2.clear(); secHas[(size_t) s2][(size_t) l] = true; anySec = true;
                for (auto& tok : juce::StringArray::fromTokens (c2.getProperty ("l" + juce::String (l)).toString(), ";", "")) { auto p = juce::StringArray::fromTokens (tok, ":", ""); if (p.size() == 4) v2.push_back ({ p[0].getFloatValue(), p[1].getFloatValue(), p[2].getIntValue(), p[3].getIntValue() }); }
            }
        }
        if (! anySec && secDiff) buildSectionPatterns(); else rebuildSecSnaps();
    }
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new flux::Processor(); }
