#pragma once
// COLLEGAMENTO tra i plugin Jackpot: Guitar scrive il suo giro (tonalita', scala, genere, mood, battute, accordi, accordi cambiati
// o spostati a mano) in un file condiviso; Bass con SEGUI GUITAR lo legge e lo tiene aggiornato. Funziona fra plugin separati
// nella stessa DAW (o anche in due progetti aperti): l'ultimo Guitar che cambia il giro e' quello che si segue.
#include <juce_core/juce_core.h>

namespace jplink
{
inline juce::File giroFile() { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot").getChildFile ("Link").getChildFile ("giro.xml"); }

struct Giro
{
    int key = 9, scale = 0, genre = 0, mood = 0, bars = 2, perBar = 0, color = 0, half = 0;
    juce::String prog, slotOv, slotOff, tl, chords, from, piece;   // piece = pezzo comune caricato; tl = accordi con la loro durata
    juce::int64 stamp = 0;
    juce::String sig() const { return juce::String (key) + "|" + juce::String (scale) + "|" + juce::String (genre) + "|" + juce::String (mood) + "|" + juce::String (bars) + "|" + juce::String (perBar) + "|" + juce::String (color) + "|" + juce::String (half) + "|" + prog + "|" + slotOv + "|" + slotOff + "|" + tl; }
};

inline bool write (const Giro& g)
{
    juce::XmlElement x ("JACKPOTGIRO");
    x.setAttribute ("key", g.key); x.setAttribute ("scale", g.scale); x.setAttribute ("genre", g.genre); x.setAttribute ("mood", g.mood);
    x.setAttribute ("bars", g.bars); x.setAttribute ("perBar", g.perBar); x.setAttribute ("color", g.color); x.setAttribute ("half", g.half);
    x.setAttribute ("prog", g.prog); x.setAttribute ("slotOv", g.slotOv); x.setAttribute ("slotOff", g.slotOff); x.setAttribute ("tl", g.tl); x.setAttribute ("chords", g.chords); x.setAttribute ("from", g.from); x.setAttribute ("piece", g.piece);
    x.setAttribute ("stamp", juce::String (juce::Time::currentTimeMillis()));
    auto f = giroFile(); f.getParentDirectory().createDirectory();
    auto tmp = f.getSiblingFile ("giro.tmp");
    if (! x.writeTo (tmp)) return false;
    return tmp.moveFileTo (f);
}
inline bool read (Giro& g)
{
    auto f = giroFile(); if (! f.existsAsFile()) return false;
    auto x = juce::XmlDocument::parse (f); if (x == nullptr || ! x->hasTagName ("JACKPOTGIRO")) return false;
    g.key = x->getIntAttribute ("key", 9); g.scale = x->getIntAttribute ("scale"); g.genre = x->getIntAttribute ("genre"); g.mood = x->getIntAttribute ("mood");
    g.bars = x->getIntAttribute ("bars", 2); g.perBar = x->getIntAttribute ("perBar"); g.color = x->getIntAttribute ("color"); g.half = x->getIntAttribute ("half");
    g.prog = x->getStringAttribute ("prog"); g.slotOv = x->getStringAttribute ("slotOv"); g.slotOff = x->getStringAttribute ("slotOff"); g.tl = x->getStringAttribute ("tl");
    g.chords = x->getStringAttribute ("chords"); g.from = x->getStringAttribute ("from"); g.piece = x->getStringAttribute ("piece");
    g.stamp = x->getStringAttribute ("stamp").getLargeIntValue();
    return g.prog.isNotEmpty();
}
}
