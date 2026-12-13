#pragma once
// FLUX: idee pronte. Ognuna e' groove + giro + tonalita' + macro + forma del brano: un punto di partenza da cui
// premere NUOVA IDEA o cambiare suoni.
#include "FluxSong.h"

namespace flux
{
struct FPreset { const char* name; const char* groove; const char* giro; int key; bool half; juce::uint32 seed; Macros m; int form; };
inline const std::vector<FPreset>& fluxPresets()
{
    static const std::vector<FPreset> P = {
        // trap / drill
        { "Notte a Milano",        "Trap",            "Trap Scura",          9, false, 11, { 0.55f, 0.6f, 0.35f, 0.05f }, 0 },
        { "Campane sul tetto",     "Plugg",           "Plugg Campane",       2, false, 23, { 0.5f, 0.5f, 0.3f, 0.1f }, 1 },
        { "Periferia",             "Drill UK",        "Drill Armonica",      6, false, 37, { 0.6f, 0.7f, 0.45f, 0.0f }, 0 },
        { "Asfalto bagnato",       "Drill NY",        "Drill Cupa (frigia)", 4, false, 41, { 0.55f, 0.65f, 0.4f, 0.05f }, 2 },
        { "Trap lenta",            "Trap Half Time",  "Trap Sospesa",        1, true,  53, { 0.45f, 0.5f, 0.3f, 0.15f }, 0 },
        { "Rabbia",                "Rage",            "Rage Minore",         7, false, 61, { 0.7f, 0.85f, 0.5f, 0.0f }, 1 },
        { "Nuvole",                "Cloud",           "Cloud",               11, false, 73, { 0.4f, 0.45f, 0.25f, 0.25f }, 4 },
        // boom bap / lo-fi
        { "Vinile e polvere",      "Boom Bap",        "Boom Bap Soul",       2, false, 83, { 0.5f, 0.5f, 0.3f, 0.1f }, 2 },
        { "Era d'oro",             "Golden Era",      "Boom Bap Jazz",       5, false, 97, { 0.55f, 0.55f, 0.35f, 0.05f }, 0 },
        { "Pioggia alla finestra", "Lo-fi",           "Lo-fi Pioggia",       0, false, 101, { 0.45f, 0.4f, 0.25f, 0.2f }, 5 },
        { "Dilla",                 "Dilla Swing",     "Lo-fi Jazz",          8, false, 113, { 0.5f, 0.5f, 0.35f, 0.1f }, 5 },
        // r&b
        { "Slow jam",              "R&B",             "Slow Jam",            3, false, 127, { 0.5f, 0.5f, 0.3f, 0.1f }, 0 },
        { "Neo soul di domenica",  "Neo Soul",        "Neo Soul 3",          10, false, 131, { 0.5f, 0.5f, 0.35f, 0.05f }, 3 },
        { "R&B moderno",           "R&B Moderno",     "R&B Moderno",         6, false, 139, { 0.55f, 0.55f, 0.3f, 0.05f }, 1 },
        // club
        { "Deep house di notte",   "House",           "Deep House",          9, false, 149, { 0.6f, 0.6f, 0.4f, 0.0f }, 3 },
        { "Garage",                "UK Garage",       "UK Garage",           2, false, 151, { 0.6f, 0.65f, 0.45f, 0.0f }, 0 },
        // afro / latin
        { "Lagos",                 "Afrobeats",       "Afrobeats",           7, false, 163, { 0.55f, 0.6f, 0.35f, 0.05f }, 1 },
        { "Amapiano al tramonto",  "Amapiano",        "Amapiano",            5, false, 173, { 0.55f, 0.55f, 0.3f, 0.05f }, 3 },
        { "Perreo",                "Reggaeton",       "Reggaeton",           9, false, 179, { 0.6f, 0.7f, 0.35f, 0.0f }, 2 },
        // ambient / cyber / pop
        { "Neon",                  "Cyberpunk Soffuso", "Cyber Neon",        1, false, 191, { 0.45f, 0.45f, 0.35f, 0.2f }, 3 },
        { "Notte frigia",          "Cyber Glitch",    "Cyber Notte (frigia)", 4, false, 193, { 0.5f, 0.6f, 0.5f, 0.1f }, 0 },
        { "Viaggio notturno",      "Trip Hop Notturno", "Cinematica",        2, true,  197, { 0.4f, 0.45f, 0.3f, 0.25f }, 4 },
        { "Indie",                 "Indie",           "Pop Malinconico",     0, false, 199, { 0.55f, 0.55f, 0.3f, 0.05f }, 0 },
    };
    return P;
}
inline int giroIndex (const char* name)
{
    const auto& B = jpg::progBank(); for (int i = 0; i < (int) B.size(); ++i) if (juce::String (B[(size_t) i].name) == name) return i;
    return -1;
}
}
