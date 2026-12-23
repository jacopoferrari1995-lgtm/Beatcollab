#pragma once
// Una cella del giro, comune a Guitar, Bass e Piano: accordo, durata in battiti, come si apre (strum)
#include <juce_core/juce_core.h>
#include <memory>
#include <vector>
namespace gtr
{
struct Ref;   // la parte che si ascolta (GtrEar.h)
enum PStrum { ST_AUTO, ST_INSIEME, ST_SU, ST_SU_LENTO, ST_GIU, ST_GIU_LENTO, ST_ARPEGGIATO, kStrums };
inline const char* strumName (int s) { static const char* n[kStrums] = { "AUTO (ROLL)", "INSIEME", "SU VELOCE", "SU LENTO", "GIU' VELOCE", "GIU' LENTO", "UNA ALLA VOLTA" }; return n[juce::jlimit (0, kStrums - 1, s)]; }
struct PCell { int code = 0; double beats = 4; int strum = 0; };
}
