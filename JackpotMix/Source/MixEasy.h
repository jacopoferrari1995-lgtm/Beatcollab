#pragma once
// FACILE: Mixology ascolta la voce che esce dal rack (stesso orecchio di Mix Radar Voce), dice cosa non va e lo corregge.
// Le correzioni sono bande vere dell'EQ e moduli veri del rack: si vedono, si toccano e si tolgono da RACK.
#include "../../JackpotMixRadarVox/Source/VxAnalysis.h"

namespace jmx
{
struct FixRec { juce::String kind, key; float a = 0, b = 0, c = 0; };   // eq: banda, guadagno, frequenza - ds: range di prima (-1 = modulo aggiunto) - comp: aggiunto
struct FixPlan { bool ok = false; juce::String what, why; FixRec rec; int type = 0, slope = 1; float q = 1; };   // what: cosa faccio in due parole; why: perche' non si puo'
inline juce::String ezDb (float v) { return (v < 0 ? juce::String::fromUTF8 ("\xe2\x88\x92") : juce::String ("+")) + juce::String (std::abs (v), 1).replace (".", ",") + " dB"; }
inline juce::String ezHz (float f) { return f >= 1000 ? juce::String (f / 1000, 1).replace (".", ",") + " kHz" : juce::String (juce::roundToInt (f / 5) * 5) + " Hz"; }
}
