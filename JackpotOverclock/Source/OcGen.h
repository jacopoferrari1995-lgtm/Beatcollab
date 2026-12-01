#pragma once
// OVERCLOCK: generatore di pattern per genere e mood. Ogni genere ha piu' scheletri per strumento, il mood li deforma.
#include "OcDsp.h"

namespace joc
{
struct Step { bool on = false; int vel = 100, rat = 1, prob = 100, note = 0; bool slide = false, acc = false; };
struct TrackPat { int len = 16; Step s[kSteps]; };
struct Pattern { TrackPat t[kTracks]; };

constexpr int kGenreCount = 20, kMoods = 7;
const char* genName (int g);
int genBpm (int g);
int genGroove (int g);
int genScale (int g);      // scala consigliata per l'acido
const char* moodName (int m);

// crea la traccia t per genere e mood
TrackPat genTrack (int t, int genre, int mood, juce::Random&);
// variazione leggera di una traccia (2-4 cambi)
void mutateTrack (TrackPat&, int t, juce::Random&);
}
