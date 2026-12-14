#include "PadProcessor.h"

// Banca loop: 2 battute (32 caratteri per corsia) o 4 battute (64 caratteri).
// X = 127, x = 100, o = 72 (ghost), - = 48, . = vuoto. Il numero è il pad (1-16) secondo la disposizione dei kit di fabbrica.
namespace jp
{
juce::StringArray patternGenres()
{
    juce::StringArray g;
    for (auto& p : patternBank()) g.addIfNotAlreadyThere (p.genre);
    return g;
}
}
