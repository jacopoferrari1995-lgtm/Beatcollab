#pragma once
// Guitar in ascolto: la risposta resta suonabile (corda e tasto per ogni nota, una nota alla volta per corda)
#include "GtrEar.h"
namespace gtr
{
inline void listenTo (Part& P, const Settings& S)
{
    RelIn in; in.who = W_GUITAR; in.rel = S.rel; in.amt = S.relAmt; in.melodic = S.mode == LEAD; in.seed = S.seed; in.key = S.key; in.scale = S.scale; const int o = 12 * S.octave; in.lo = (S.mode == LEAD ? 60 : 55) + o; in.hi = (S.mode == LEAD ? 84 : 79) + o; in.rado = (S.mode == ARPEGGIO && S.arpFig >= kFigs0 + kGFrasi0) || (S.mode == LEAD && S.pattern >= 12);
    const auto tu = tuning (S.tuning);
    // le note di risposta: sulla chitarra che canta (in composizione il lead)
    relate (P, *S.ref, in, [&] (Ev& e)
    {
        if (e.grp >= 100000) return true;   // copia di un gesto gia' suonato: corde e tasti ci sono
        int bc = 999; const int nt = e.note - o; for (int q = 0; q < kStr; ++q) { const int f = nt - tu[(size_t) q]; if (f < 0 || f > 19) continue; const int c = std::abs (f - juce::jmax (2, S.pos + 2)) * 2 + (q < 2 ? 5 : 0); if (c < bc) { bc = c; e.str = q; e.fret = f; } }
        if (bc >= 999) return false; e.fret += o; e.layer = S.mode == COMPOSIZIONE ? 1 : 0; e.lead = S.mode == LEAD; return true;
    });
    // le corde sopra una nota di risposta non la coprono
    fixStrings (P);
}
}
