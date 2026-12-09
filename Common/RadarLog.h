#pragma once
// REPORT dei radar (Mix Radar, Mix Radar Voce): tutto quello che il radar ha visto resta scritto,
// anche quando il consiglio sparisce dalla colonna. Per ogni problema: quando e' comparso, per quanto,
// in che battute, quanto era grave al massimo, se c'e' ancora. Si copia o si salva come testo.
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include <map>

namespace radarlog
{
struct Item
{
    juce::String key, title, text, fix;
    float sev = 0, sevMax = 0, hz = 0; int group = -1;
    double t0 = 0, t1 = 0; int bar0 = 0, bar1 = 0, hits = 0; bool now = false;
};

inline juce::String mmss (double s) { const int t = juce::jmax (0, juce::roundToInt (s)); return juce::String (t / 60) + ":" + juce::String (t % 60).paddedLeft ('0', 2); }

struct Log
{
    std::vector<Item> items;
    double tNow = 0;
    void clear() { items.clear(); pend.clear(); tNow = 0; }
    Item* find (const juce::String& k) { for (auto& i : items) if (i.key == k) return &i; return nullptr; }
    std::map<juce::String, int> pend;   // quante letture di fila prima di entrare nel report
    // stessa cosa vista con un nome un po' diverso: risonanza spostata di poco, salto nelle battute accanto
    Item* similar (const juce::String& k, float hz)
    {
        const auto fam = k.upToFirstOccurrenceOf (" a ", false, false);
        if (hz > 0 && k.startsWith (juce::String::fromUTF8 ("Risonanza")))
            for (auto& i : items) if (i.key.startsWith (fam) && i.hz > 0 && std::abs (std::log2 (i.hz / hz)) < 0.2f) return &i;
        return nullptr;
    }
    // A: un consiglio con key(), title, text, fix, sev, hz (Advice di entrambi i radar)
    // Un problema entra nel report solo dopo 3 letture di fila (3 secondi) e dopo i primi 10 secondi:
    // cosi' non restano scritti i falsi allarmi dell'inizio.
    template <class A, class G>
    void merge (const std::vector<A>& adv, double t, int bar, G groupOf, int need = 3, double warm = 10.0)
    {
        tNow = t;
        for (auto& i : items) i.now = false;
        std::map<juce::String, int> np;
        for (auto& a : adv)
        {
            const auto k = a.key(); Item* it = find (k); if (it == nullptr) it = similar (k, a.hz);
            if (it == nullptr)
            {
                const int c = (pend.count (k) ? pend[k] : 0) + 1; np[k] = c;
                if (c < need || t < warm) continue;
                items.push_back ({}); it = &items.back(); it->t0 = t; it->bar0 = bar;
            }
            it->key = k; it->title = a.title; it->text = a.text; it->fix = a.fix; it->sev = a.sev; it->hz = a.hz; it->group = groupOf (a);
            it->sevMax = juce::jmax (it->sevMax, a.sev); it->t1 = t; if (bar > 0) { if (it->bar0 <= 0) it->bar0 = bar; it->bar1 = juce::jmax (it->bar1, bar); }
            ++it->hits; it->now = true;
        }
        pend = np;
    }
    // ordine del report: prima quello che c'e' ancora, poi dal piu' grave
    std::vector<const Item*> sorted() const
    {
        std::vector<const Item*> v; for (auto& i : items) v.push_back (&i);
        std::stable_sort (v.begin(), v.end(), [] (const Item* a, const Item* b) { if (a->now != b->now) return a->now; return a->sevMax > b->sevMax; });
        return v;
    }
    // spariti da poco: restano in colonna, sbiaditi, per non lampeggiare
    bool fading (const Item& i, double hold = 12.0) const { return ! i.now && tNow - i.t1 < hold; }
    int present() const { int n = 0; for (auto& i : items) n += i.now ? 1 : 0; return n; }
    static juce::String span (const Item& i)
    {
        juce::String s = juce::String::fromUTF8 ("da ") + mmss (i.t0) + juce::String::fromUTF8 (" a ") + mmss (i.t1);
        if (i.bar0 > 0) s << juce::String::fromUTF8 ("  -  battute ") << i.bar0 << (i.bar1 > i.bar0 ? "-" + juce::String (i.bar1) : juce::String());
        return s;
    }
    static juce::String status (const Item& i)
    {
        return i.now ? juce::String::fromUTF8 ("ANCORA PRESENTE") : juce::String::fromUTF8 ("SPARITO DOPO ") + mmss (i.t1);
    }
    juce::String asText (const juce::String& head, const juce::String& measures) const
    {
        juce::String s; const auto nl = juce::String ("\n");
        s << head << nl << juce::String::fromUTF8 ("Ascoltati ") << mmss (tNow) << juce::String::fromUTF8 ("  -  problemi visti: ") << (int) items.size() << juce::String::fromUTF8 (", ancora presenti: ") << present() << nl << nl;
        if (measures.isNotEmpty()) s << measures << nl;
        int n = 1;
        for (auto* i : sorted())
        {
            s << n++ << ". " << i->title << "   [" << status (*i) << "]" << nl;
            s << "   " << span (*i) << juce::String::fromUTF8 ("  -  gravita' massima ") << juce::String (i->sevMax, 1) << nl;
            s << "   " << i->text << nl << "   -> " << i->fix << nl << nl;
        }
        if (items.empty()) s << juce::String::fromUTF8 ("Nessun problema importante.") << nl;
        return s;
    }
    juce::File save (const juce::String& folder, const juce::String& prefix, const juce::String& text) const
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (folder).getChildFile ("Report");
        dir.createDirectory();
        auto f = dir.getChildFile (prefix + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S") + ".txt");
        f.replaceWithText (text);
        return f;
    }
};
}
