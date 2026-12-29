#pragma once
// TASTI = ACCORDI: ogni tasto bianco suona un accordo del giro, a mano, dal vivo. Il primo Do e' il primo accordo, il Re il secondo, e cosi' via.
// I tasti neri risuonano l'ultimo accordo in un altro modo (chitarra: pennata in su; piano: accordo arpeggiato).
#include "GtrEngine.h"

namespace gtr
{
struct KeyChords
{
    static constexpr int MAXK = 32; std::array<int, MAXK> slot {}; int n = 0;   // un tasto per ogni accordo diverso, in ordine di apparizione
    void find (const Part& P) { n = 0; for (int i = 0; i < (int) P.chords.size() && n < MAXK; ++i) { bool had = false; for (int k = 0; k < n; ++k) if (P.chords[(size_t) slot[(size_t) k]].name == P.chords[(size_t) i].name) had = true; if (! had) slot[(size_t) n++] = i; } }
    static int white (int note) { static const int w[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 }; return w[((note % 12) + 12) % 12]; }
    // fino a 7 accordi ogni ottava ricomincia dal Do; se sono di piu' continuano nell'ottava sopra (dal Do2 = 36)
    int slotFor (int note) const { const int w = white (note); if (w < 0 || n == 0) return -1; return slot[(size_t) (n <= 7 ? w % n : (((note / 12 - 3) * 7 + w) % n + n) % n)]; }
};
struct KeyQ
{   // note in partenza nei prossimi millisecondi (la pennata dura piu' di un blocco)
    struct E { int in = 0, type = 0, note = 60, str = 0; float vel = 0.7f; }; std::array<E, 96> e {}; int n = 0; int held = -1, last = -1; std::array<int, 24> ring {}, ringStr {}; int nr = 0;
    void add (int in, int type, int note, int str, float vel) { if (n < (int) e.size()) e[(size_t) n++] = { in, type, note, str, vel }; }
    void dropOn() { for (int i = 0; i < n;) if (e[(size_t) i].type == 0) { for (int k = 0; k < nr; ++k) if (ring[(size_t) k] == e[(size_t) i].note && ringStr[(size_t) k] == e[(size_t) i].str) { ring[(size_t) k] = ring[(size_t) --nr]; ringStr[(size_t) k] = ringStr[(size_t) nr]; break; } e[(size_t) i] = e[(size_t) --n]; } else ++i; }
    // toglie le note che suonano (non ancora partite comprese)
    void release (int at) { dropOn(); for (int i = 0; i < nr; ++i) add (at, 1, ring[(size_t) i], ringStr[(size_t) i], 0); nr = 0; }
    template <class F> void run (int N, F&& f) { for (int ty : { 1, 0 }) for (int i = 0; i < n;) { auto& x = e[(size_t) i]; if (x.type == ty && x.in < N) { f (x); x = e[(size_t) --n]; } else ++i; } for (int i = 0; i < n; ++i) e[(size_t) i].in -= N; }   // prima i rilasci
};
inline juce::String keyChordsText (const Part& P)
{ KeyChords k; k.find (P); static const char* nm[7] = { "Do", "Re", "Mi", "Fa", "Sol", "La", "Si" }; juce::String s; for (int i = 0; i < juce::jmin (7, k.n); ++i) s << (i ? "   " : "") << nm[i] << " " << P.chords[(size_t) k.slot[(size_t) i]].name; if (k.n > 7) s << " ..."; return s; }
}
