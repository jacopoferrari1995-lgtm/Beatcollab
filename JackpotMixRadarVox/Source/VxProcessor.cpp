#include "VxProcessor.h"
#include "VxEditor.h"

namespace vx
{
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    StringArray st; for (int s = 0; s < kStyles; ++s) st.add (String::fromUTF8 (styleName (s)));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "style", 1 }, "Stile", st, S_RAP));
    StringArray ks { "AUTO" }; for (int k = 0; k < 24; ++k) ks.add (keyName (k));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Tonalita", ks, 0));
    StringArray so { "OFF" }; for (int z = 0; z < NZ; ++z) so.add (zoneName (z));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "solo", 1 }, "Ascolta zona", so, 0));
    return l;
}
Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", layout())
{ startTimerHz (20); }
Processor::~Processor() { stopTimer(); }
void Processor::prepareToPlay (double s, int)
{
    sr = s; ana.setRate (s); soloCur = 0; soloHzCur = 0; soloG = 0; dryG = 1; for (auto& c : sf) for (auto& b : c) b.reset();
}
void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; midi.clear();
    const int N = buffer.getNumSamples(), ch = buffer.getNumChannels(); if (ch < 1 || N < 1) return;
    const float* L = buffer.getReadPointer (0); const float* R = buffer.getReadPointer (ch > 1 ? 1 : 0);
    Analyzer::Stamp st;
    if (auto* ph = getPlayHead()) if (auto p = ph->getPosition())
    {
        st.playing = p->getIsPlaying(); if (auto q = p->getPpqPosition()) st.ppq = *q; else st.playing = false; if (auto b = p->getBpm()) st.bpm = *b;
        if (auto ts = p->getTimeSignature()) st.bpb = juce::jmax (1, ts->numerator * 4 / juce::jmax (1, ts->denominator));
    }
    playing = st.playing; if (st.playing) barNow = (int) std::floor (st.ppq / st.bpb) + 1;
    ana.push (L, R, N, st);
    double e = 0; float pk = 0; for (int i = 0; i < N; ++i) { const float m = 0.5f * (L[i] + R[i]); e += (double) m * m; pk = juce::jmax (pk, std::abs (L[i]), std::abs (R[i])); }
    lvlNow = lvlNow.load() * 0.8f + 0.2f * (float) (10 * std::log10 (e / N + 1e-12)); pkNow = juce::jmax (juce::Decibels::gainToDecibels (pk + 1e-9f), pkNow.load() - 0.3f);
    // ascolto di una zona o di una risonanza: dissolvenza, mai uno scatto
    const int want = soloNow(); const float wantHz = want == 0 ? soloHz.load() : 0.0f; const bool on = want != 0 || wantHz > 0;
    if (on || soloCur != 0 || soloHzCur > 0 || soloG > 0)
    {
        const float k = 1.0f - std::exp (-1.0f / (0.012f * (float) sr));
        for (int i = 0; i < N; ++i)
        {
            const bool same = want == soloCur && std::abs (wantHz - soloHzCur) < 0.5f;
            if (! same && (soloG < 0.002f || (soloCur == 0 && soloHzCur <= 0))) { soloCur = want; soloHzCur = wantHz; if (on) setSolo (want, wantHz); }
            const bool active = (soloCur != 0 || soloHzCur > 0);
            soloG += ((active && same && on ? 1.0f : 0.0f) - soloG) * k; dryG += ((on ? 0.0f : 1.0f) - dryG) * k;
            for (int c = 0; c < ch && c < 2; ++c)
            {
                float* W = buffer.getWritePointer (c); const float x = W[i]; float y = 0;
                if (active) { y = x; for (auto& b : sf[c]) y = b.p (y); if (soloHzCur > 0) y *= 2.0f; }
                W[i] = x * dryG + y * soloG;
            }
        }
        if (! on && soloG < 1e-4f) { soloCur = 0; soloHzCur = 0; soloG = 0; dryG = 1; }
    }
}
void Processor::setSolo (int z, float hz)
{
    for (int c = 0; c < 2; ++c)
    {
        for (auto& b : sf[c]) b = Biq();
        if (hz > 0) { sf[c][0].set (sr, hz, 2, 6.0); sf[c][1].set (sr, hz, 2, 6.0); }
        else if (z > 0)
        {
            const int fa = z - 1;
            if (fa > 0) { sf[c][0].set (sr, zoneEdge (fa), 1); sf[c][1].set (sr, zoneEdge (fa), 1); }
            if (fa < NZ - 1) { sf[c][2].set (sr, zoneEdge (fa + 1), 0); sf[c][3].set (sr, zoneEdge (fa + 1), 0); }
        }
    }
}
void Processor::timerCallback()
{
    ana.pump();
    if (++tick % 20 == 0) { rep = ana.analyse (juce::roundToInt (v ("style")), juce::roundToInt (v ("key"))); logReport(); }
}
void Processor::getStateInformation (juce::MemoryBlock& d) { if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d); }
void Processor::setStateInformation (const void* data, int size) { if (auto x = getXmlFromBinary (data, size)) { auto t = juce::ValueTree::fromXml (*x); if (t.isValid()) { apvts.replaceState (t); setV ("solo", 0); } } }
juce::String Processor::reportText() const
{
    auto U = [] (const char* x) { return juce::String::fromUTF8 (x); };
    const auto& R = rep; juce::String m;
    if (R.ready)
    {
        m << U ("Stile: ") << styleName (R.style) << "\n" << R.summary << "\n\n" << U ("ZONE (dB rispetto al riferimento, tolleranza tra parentesi)") << "\n";
        for (int z = 0; z < NZ; ++z) m << "  " << juce::String (zoneName (z)).paddedRight (' ', 10) << (R.dev[z] >= 0 ? "+" : "") << juce::String (R.dev[z], 1) << "  (" << juce::String (R.tol[z], 1) << ")  " << zoneRange (z) << "\n";
        m << "\n" << U ("Compressione: ") << (R.compState > 0 ? U ("troppa") : R.compState < 0 ? U ("poca") : U ("giusta")) << U ("  -  piano/forte ") << juce::String (R.range, 1) << U (" dB, picchi ") << juce::String (R.crest, 1) << " dB\n";
        if (R.sib > -59) m << U ("Sibilanti: ") << juce::String (R.sib, 1) << U (" dB sulle vocali") << (R.sibHz > 0 ? U (" a ") + juce::String (R.sibHz / 1000, 1) + " kHz" : juce::String()) << "\n";
        m << U ("Plosive: ") << R.plosives << U ("  -  clip: ") << R.clips << U ("  -  fondo: ") << juce::roundToInt (R.noise) << " dB\n";
        if (R.onsets >= 12) m << U ("Tempo: ") << juce::roundToInt (R.tAbs) << U (" ms dalla griglia, media ") << juce::roundToInt (R.tMean) << " ms\n";
        if (R.sung) m << U ("Intonazione: ") << juce::roundToInt (R.tight * 100) << U ("% sulla nota, ") << R.offNotes << U (" note fuori") << (R.key >= 0 ? U (", tonalita' ") + keyName (R.key) : juce::String()) << "\n";
        for (auto& r : R.res) m << U ("Risonanza: ") << juce::roundToInt (r.first) << " Hz +" << juce::String (r.second, 1) << " dB\n";
    }
    return log.asText (U ("JACKPOT MIX RADAR VOCE - report del ") + juce::Time::getCurrentTime().formatted ("%d/%m/%Y %H:%M"), m);
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new vx::Processor(); }
