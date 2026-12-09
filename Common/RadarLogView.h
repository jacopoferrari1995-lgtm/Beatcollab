#pragma once
// Disegno del REPORT dei radar e delle schede "in calo" nella colonna dei consigli.
#include "RadarLog.h"
#include "Neo.h"
#include <functional>

namespace radarlog
{
struct View
{
    int tab = 0;                       // 0 ADESSO, 1 REPORT
    float scroll = 0, maxScroll = 0;
    juce::Rectangle<float> tabR[2], copyR, saveR, listR;
    juce::String toast; juce::uint32 toastAt = 0;
    void layout (juce::Rectangle<float> panel)   // pannello consigli intero (titolo compreso)
    {
        tabR[0] = { panel.getRight() - 186, panel.getY() + 8, 80, 20 };
        tabR[1] = { panel.getRight() - 100, panel.getY() + 8, 86, 20 };
    }
    void tabs (juce::Graphics& g, const Log& L, juce::Colour c)
    {
        using namespace neo;
        chip (g, tabR[0], juce::String::fromUTF8 ("ADESSO"), tab == 0, c, 7.5f);
        chip (g, tabR[1], juce::String::fromUTF8 ("REPORT ") + juce::String ((int) L.items.size()), tab == 1, c, 7.5f);
    }
    // scheda sbiadita per un consiglio sparito da poco: niente lampeggi
    static float fadingCard (juce::Graphics& g, const Item& i, float x, float y, float w, juce::Colour c)
    {
        using namespace neo;
        const auto r = juce::Rectangle<float> (x, y, w, 22);
        g.setColour (c.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); g.setColour (c.withAlpha (0.35f)); g.fillRect (x, y, 3.0f, 22.0f);
        g.setFont (f (9.5f, 1)); g.setColour (K::faint); g.drawText (i.title, juce::Rectangle<float> (x + 10, y + 3, w - 110, 16), juce::Justification::centredLeft);
        g.setFont (cap (6.5f)); g.drawText (juce::String::fromUTF8 ("IN CALO  -  ") + mmss (i.t1), juce::Rectangle<float> (x + w - 104, y + 5, 98, 12), juce::Justification::centredRight);
        return 26;
    }
    void paintReport (juce::Graphics& g, const Log& L, juce::Rectangle<float> area, std::function<juce::Colour (const Item&)> colOf)
    {
        using namespace neo;
        g.setFont (f (10.0f, 1)); g.setColour (K::ink);
        const juce::String head = L.items.empty() ? juce::String::fromUTF8 ("Ancora niente: il report si riempie mentre il radar ascolta.")
            : juce::String::fromUTF8 ("Ascoltati ") + mmss (L.tNow) + juce::String::fromUTF8 ("  -  visti ") + juce::String ((int) L.items.size()) + juce::String::fromUTF8 (", presenti ") + juce::String (L.present());
        g.drawText (head, juce::Rectangle<float> (area.getX() + 4, area.getY(), area.getWidth() - 8, 16), juce::Justification::centredLeft);
        g.setFont (f (8.0f)); g.setColour (K::faint);
        g.drawText (juce::String::fromUTF8 ("Resta tutto quello che il radar ha visto, fino ad AZZERA."), juce::Rectangle<float> (area.getX() + 4, area.getY() + 16, area.getWidth() - 8, 12), juce::Justification::centredLeft);
        listR = juce::Rectangle<float> (area.getX(), area.getY() + 34, area.getWidth(), area.getHeight() - 34 - 30);
        copyR = { area.getX() + 4, area.getBottom() - 24, 120, 22 }; saveR = { area.getX() + 132, area.getBottom() - 24, 150, 22 };
        auto items = L.sorted();
        float total = 0; for (auto* i : items) total += i->now ? 74.0f : 62.0f;
        maxScroll = juce::jmax (0.0f, total - listR.getHeight()); scroll = juce::jlimit (0.0f, maxScroll, scroll);
        {
            juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (listR.toNearestInt());
            float y = listR.getY() - scroll;
            for (auto* i : items)
            {
                const float h = i->now ? 74.0f : 62.0f;
                if (y + h > listR.getY() && y < listR.getBottom())
                {
                    const auto c = colOf (*i); const auto card = juce::Rectangle<float> (listR.getX(), y, listR.getWidth(), h - 6);
                    g.setColour (c.withAlpha (i->now ? 0.10f : 0.04f)); g.fillRoundedRectangle (card, 6); g.setColour (c.withAlpha (i->now ? 1.0f : 0.45f)); g.fillRect (card.getX(), y, 3.0f, h - 6);
                    g.setFont (f (10.0f, 1)); g.setColour (i->now ? K::ink : K::sub); g.drawText (i->title, juce::Rectangle<float> (card.getX() + 10, y + 3, card.getWidth() - 116, 15), juce::Justification::centredLeft);
                    g.setFont (cap (6.5f)); g.setColour (i->now ? c : K::faint); g.drawText (Log::status (*i), juce::Rectangle<float> (card.getRight() - 112, y + 5, 106, 12), juce::Justification::centredRight);
                    g.setFont (num (8.0f)); g.setColour (K::faint); g.drawText (Log::span (*i), juce::Rectangle<float> (card.getX() + 10, y + 19, card.getWidth() - 16, 11), juce::Justification::centredLeft);
                    g.setFont (f (8.5f, 1)); g.setColour (c.interpolatedWith (K::ink, 0.4f).withAlpha (i->now ? 1.0f : 0.7f));
                    g.drawFittedText (juce::String::fromUTF8 ("\xe2\x86\x92 ") + i->fix, juce::Rectangle<int> ((int) card.getX() + 10, (int) y + 32, (int) card.getWidth() - 16, i->now ? 34 : 24), juce::Justification::topLeft, i->now ? 3 : 2);
                }
                y += h;
            }
        }
        if (maxScroll > 0)
        {   // barra di scorrimento
            const float th = listR.getHeight() * listR.getHeight() / (listR.getHeight() + maxScroll), ty = listR.getY() + (listR.getHeight() - th) * scroll / maxScroll;
            g.setColour (K::hi.withAlpha (0.18f)); g.fillRoundedRectangle (listR.getRight() + 2, ty, 3, th, 1.5f);
        }
        chip (g, copyR, juce::String::fromUTF8 ("COPIA REPORT"), false, K::cyan, 7.5f);
        chip (g, saveR, juce::String::fromUTF8 ("SALVA IN MUSICA"), false, K::cyan, 7.5f);
        if (toast.isNotEmpty() && juce::Time::getMillisecondCounter() - toastAt < 4500)
        { g.setFont (f (8.0f)); g.setColour (K::mint); g.drawFittedText (toast, juce::Rectangle<int> ((int) saveR.getRight() + 6, (int) saveR.getY() - 4, (int) (area.getRight() - saveR.getRight() - 6), 30), juce::Justification::centredLeft, 2); }
    }
    bool wheel (juce::Point<float> p, float dy) { if (tab != 1 || ! listR.contains (p)) return false; scroll = juce::jlimit (0.0f, maxScroll, scroll - dy * 120.0f); return true; }
};
}
