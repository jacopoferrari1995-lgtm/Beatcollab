#pragma once
// JACKPOT ALCHIMIA: il catalogo degli elementi (moduli) e delle loro famiglie.
#include "AlDsp.h"

namespace alc
{
constexpr int kSlots = 8, kP = jmx::kP, kMacros = 4;
enum Cat { C_SPAZIO, C_ECO, C_WARP, C_RITMO, C_FUOCO, C_MOTO, C_FILTRI, C_FORMA, kCats };
inline const char* catName (int c) { static const char* n[kCats] = { "SPAZIO", "ECO", "WARP", "RITMO", "FUOCO", "MOTO", "FILTRI", "FORMA" }; return n[juce::jlimit (0, kCats - 1, c)]; }
inline const char* catDesc (int c)
{
    static const char* n[kCats] = { "riverberi: stanze, lastre, abissi", "eco e ripetizioni", "pitch, grani, tempo piegato", "gate, pompa, stutter, frenate", "saturazione, distorsione, lo-fi", "chorus, phaser, movimento", "filtri vivi e risonanze", "dinamica, colpo e larghezza" };
    return n[juce::jlimit (0, kCats - 1, c)];
}
inline juce::Colour catColour (int c)
{
    static const juce::uint32 k[kCats] = { 0xff6fd3ff, 0xff4be3b4, 0xffb58cff, 0xffffd34a, 0xffff6a3d, 0xffff6fb5, 0xff8fe36a, 0xffe8e2d0 };
    return juce::Colour (k[juce::jlimit (0, kCats - 1, c)]);
}
struct AMod
{
    juce::String id, name, desc; int cat = 0;
    std::vector<PSpec> spec; int jmxType = -1;
    std::function<std::unique_ptr<Fx>()> make;
    bool send = false; float defMix = 1;
    std::function<juce::String (int, float)> custom;
};
const std::vector<AMod>& mods();
inline const AMod& mod (int t) { return mods()[(size_t) juce::jlimit (0, (int) mods().size() - 1, t)]; }
int findMod (const juce::String& id);
int paramIndex (int type, const juce::String& label);
juce::String paramText (int type, int i, float v);
std::unique_ptr<Fx> makeFx (int type);
inline std::vector<int> visibleParams (int t) { std::vector<int> v; const auto& s = mod (t).spec; for (int i = 0; i < (int) s.size(); ++i) if (s[(size_t) i].label != nullptr) v.push_back (i); return v; }
}
