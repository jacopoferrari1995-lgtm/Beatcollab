#pragma once
// OVERCLOCK: generatore di pattern per genere e mood. Ogni genere ha piu' scheletri per strumento, il mood li deforma.
#include "OcDsp.h"

namespace joc
{
struct Step { bool on = false; int vel = 100, rat = 1, prob = 100, note = 0; bool slide = false, acc = false; };
struct TrackPat { int len = 16; Step s[kSteps]; };
struct Pattern { TrackPat t[kTracks]; };

constexpr int kMoods = 7;
int genreCount();          // 20 generi Overclock + i groove della banca comune (Sampler)
const char* genName (int g);
int genBpm (int g);
int genGroove (int g);
int genScale (int g);      // scala consigliata per l'acido
const char* moodName (int m);

// crea la traccia t per genere e mood
TrackPat genTrack (int t, int genre, int mood, juce::Random&);
// variazione leggera di una traccia (2-4 cambi)
void mutateTrack (TrackPat&, int t, juce::Random&, float amount = 0.35f);   // amount 0..1: da 1 a 9 cambi, con rulli e fill sopra meta'
// giri (in gradi della scala scelta, uno per battuta della forma): 808 e ACID li seguono
constexpr int kGiri = 12;
const char* giroName (int i);
int giroDeg (int giro, int bar);
}
