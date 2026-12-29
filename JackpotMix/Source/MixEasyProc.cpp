#include "MixProcessor.h"

namespace jmx
{
static juce::String T8 (const char* s) { return juce::String::fromUTF8 (s); }
std::vector<FixRec> Processor::fixes() const
{
    std::vector<FixRec> v; for (auto& t : juce::StringArray::fromTokens (apvts.state.getProperty ("fixes", "").toString(), ";", "")) { auto k = juce::StringArray::fromTokens (t, "|", ""); if (k.size() >= 5) v.push_back ({ k[0], k[1], k[2].getFloatValue(), k[3].getFloatValue(), k[4].getFloatValue() }); }
    return v;
}
void Processor::setFixes (const std::vector<FixRec>& v)
{
    juce::String s; for (auto& f : v) s << f.kind << "|" << f.key << "|" << juce::String (f.a, 2) << "|" << juce::String (f.b, 3) << "|" << juce::String (f.c, 1) << ";"; apvts.state.setProperty ("fixes", s, &undo);
}
int Processor::findSlot (const char* name) const { const int t = findMod (name); for (int s = 0; s < chainLen(); ++s) if (slotType (s) == t) return s; return -1; }
static juce::String pid (int s, int type, const char* label) { const auto& d = mod (type); for (int i = 0; i < kP; ++i) if (juce::String (d.spec[(size_t) i].label) == label) return Processor::sid (s, ("p" + juce::String (i + 1)).toRawUTF8()); return {}; }
float Processor::modReal (int s, const char* label) const { const int t = slotType (s); const auto& d = mod (t); for (int i = 0; i < kP; ++i) if (juce::String (d.spec[(size_t) i].label) == label) return specReal (d.spec[(size_t) i], valueS (sid (s, ("p" + juce::String (i + 1)).toRawUTF8()))); return 0; }
void Processor::setModReal (int s, const char* label, float v) { const int t = slotType (s); const auto& d = mod (t); for (int i = 0; i < kP; ++i) if (juce::String (d.spec[(size_t) i].label) == label) setP (pid (s, t, label), d.spec[(size_t) i].fmt == F_CUSTOM ? v : specNorm (d.spec[(size_t) i], v)); }

FixPlan Processor::planFix (const vx::Advice& A, const vx::Report& R) const
{
    FixPlan P; const float cap = value ("ezCap"); const auto F = fixes(); const auto E = eqSettings();
    auto freeBand = [&] { for (int b = kBands - 1; b >= 0; --b) if (! E.b[b].on) return b; return -1; };
    const auto ti = A.title;
    if (ti.startsWith ("Sibilanti forti"))
    {
        P.rec.kind = "ds"; P.rec.key = "sib"; const int s = findSlot ("PRO DS"); for (auto& f : F) if (f.kind == "ds") { P.why = T8 ("ci sta già lavorando il de-esser"); return P; }
        if (s < 0 && chainLen() >= kSlots) { P.why = T8 ("il rack è pieno"); return P; }
        P.rec.a = s < 0 ? -1.0f : modReal (s, "RANGE"); P.rec.b = s < 0 ? 5.0f : juce::jmin (12.0f, P.rec.a + 3); P.rec.c = juce::jlimit (3500.0f, 7500.0f, (R.sibHz > 0 ? R.sibHz : 6500.0f) * 0.78f);
        P.what = s < 0 ? T8 ("de-esser, fino a ") + ezDb (-P.rec.b) + T8 (" solo sulle S") : T8 ("de-esser più deciso, fino a ") + ezDb (-P.rec.b); P.ok = true; return P;
    }
    if (ti.startsWith ("Poca compressione"))
    {
        P.rec.kind = "comp"; P.rec.key = "comp"; for (auto& f : F) if (f.kind == "comp") { P.why = T8 ("il compressore c'è già: ora serve il volume parola per parola"); return P; }
        if (chainLen() >= kSlots) { P.why = T8 ("il rack è pieno"); return P; } P.what = T8 ("un opto lento, circa ") + ezDb (-4); P.ok = true; return P;
    }
    // da qui in poi: bande dell'EQ
    int z = A.zone; bool up = true; float g = 0, f = A.hz, q = 1; int ty = BT_BELL; juce::String key;
    if (ti.startsWith ("Risonanza")) { key = "r" + juce::String (juce::roundToInt (12 * std::log2 (juce::jmax (30.0f, f) / 100.0f))); g = -juce::jmin (cap, 0.6f * R.res.front().second); for (auto& r : R.res) if (std::abs (r.first - f) < 1) g = -juce::jmin (cap, r.second * 0.6f); q = 7; }
    else if (ti.startsWith ("Plosive") || (z == 0 && ! ti.startsWith ("Sibilanti")))
    {
        key = "low"; const float hp = R.f0lo > 0 ? juce::jlimit (60.0f, 160.0f, R.f0lo * 0.75f) : 80.0f; for (auto& b : E.b) if (b.on && b.type == BT_LCUT && b.f > hp * 0.85f) { P.why = T8 ("il taglio dei bassi c'è già: il resto è nella registrazione"); return P; }
        for (int s = 0; s < chainLen(); ++s) if (mod (slotType (s)).name == "UTILITY" && modReal (s, "LOW CUT") > hp * 0.85f) { P.why = T8 ("il taglio dei bassi c'è già: il resto è nella registrazione"); return P; }
        const int b = freeBand(); if (b < 0) { P.why = T8 ("l'EQ ha tutte le bande occupate"); return P; } P.rec = { "eq", key, (float) b, 0, hp }; P.type = BT_LCUT; P.q = 0.71f; P.slope = 1; P.what = T8 ("taglio sotto ") + ezHz (hp); P.ok = true; return P;
    }
    else if (z >= 1 && z < vx::NZ && std::abs (R.dev[z]) >= R.tol[z])
    {
        up = R.dev[z] > 0; key = "z" + juce::String (z); g = juce::jlimit (1.0f, cap, (std::abs (R.dev[z]) - R.tol[z] * 0.5f) * 0.6f) * (up ? -1.0f : 1.0f);
        static const float fd[vx::NZ] = { 80, 180, 400, 1000, 3000, 8000, 12000 }, qu[vx::NZ] = { 1, 1, 1.4f, 1.8f, 1.4f, 1.1f, 0.7f }, qd[vx::NZ] = { 1, 0.8f, 0.9f, 0.7f, 0.8f, 0.7f, 0.7f };
        if (! up || z == 6) f = fd[z]; q = up ? qu[z] : qd[z]; if (z == 6 || (z == 5 && ! up)) ty = BT_HSHELF;
    }
    else return P;   // cose che un plugin non puo' sistemare: tempo, note, respiri, rumore...
    for (auto& r : F) if (r.key == key)
    {   // gia' corretto una volta: si aggiunge, ma mai oltre il massimo scelto
        const float n = juce::jlimit (-cap, cap, r.b + g); if (std::abs (n - r.b) < 0.25f) { P.why = T8 ("sono già al massimo che hai scelto: il resto è nella registrazione"); return P; }
        P.rec = r; P.rec.b = n; P.type = (int) valueS (bid ((int) r.a, "type")); P.q = valueS (bid ((int) r.a, "q")); P.what = T8 ("arrivo a ") + ezDb (n) + " a " + ezHz (r.c); P.ok = true; return P;
    }
    const int b = freeBand(); if (b < 0) { P.why = T8 ("l'EQ ha tutte le bande occupate"); return P; }
    P.rec = { "eq", key, (float) b, g, f }; P.type = ty; P.q = q; P.what = ezDb (g) + (ty == BT_HSHELF ? " sopra " : " a ") + ezHz (f); P.ok = true; return P;
}
bool Processor::applyFix (const vx::Advice& A, const vx::Report& R)
{
    auto P = planFix (A, R); if (! P.ok) return false; auto F = fixes(); auto& r = P.rec;
    if (r.kind == "eq")
    {
        const int b = (int) r.a; setP ("eq_on", 1); setP (bid (b, "type"), (float) P.type); setP (bid (b, "f"), r.c); setP (bid (b, "g"), r.b); setP (bid (b, "q"), P.q); setP (bid (b, "slope"), (float) P.slope); setP (bid (b, "ch"), 0); setP (bid (b, "dyn"), 0); setP (bid (b, "spec"), 0); setP (bid (b, "on"), 1);
        F.erase (std::remove_if (F.begin(), F.end(), [&] (auto& x) { return x.key == r.key; }), F.end());
    }
    else
    {   // dove lo metto: dopo l'ultimo compressore (de-esser) o prima di spazio ed effetti (compressore)
        const char* nm = r.kind == "ds" ? "PRO DS" : "OPTO 2A"; int s = r.kind == "ds" ? findSlot (nm) : -1;
        if (s < 0) { int pos = 0; for (int k = 0; k < chainLen(); ++k) { const int c = mod (slotType (k)).cat; if (c == C_COMP || (r.kind == "comp" && (c == C_PRE || c == C_DEESS)) || c == C_UTIL) pos = k + 1; if (c == C_REV || c == C_DLY) break; } insertModule (pos, findMod (nm)); s = pos; }
        if (r.kind == "ds") { setModReal (s, "RANGE", r.b); if (r.a < 0) setModReal (s, "DA", r.c); } else { setP (sid (s, "p1"), 0.25f); calT = 0; calPk = 0; calOn = true; }
    }
    F.push_back (r); setFixes (F); ana.requestReset(); resetMeter = true; return true;
}
FixPlan Processor::planVolume (float lu, float pk) const
{   // al centro del livello consigliato, senza passare -1 dB di picco
    FixPlan P; const auto& T = targets()[(size_t) juce::jlimit (0, (int) targets().size() - 1, juce::roundToInt (value ("target")))]; P.rec = { "vol", "vol", value ("out"), value ("out"), 0 }; if (lu < -60 || (lu >= T.lufsLo - 0.5f && lu <= T.lufsHi + 0.5f)) return P;
    float d = juce::jlimit (-12.0f, 12.0f, 0.5f * (T.lufsLo + T.lufsHi) - lu); if (d > 0) d = juce::jmin (d, -1.0f - pk); P.rec.b = juce::jlimit (-24.0f, 24.0f, P.rec.a + d); d = P.rec.b - P.rec.a;
    if (std::abs (d) < 0.5f) { P.rec.b = P.rec.a + (lu < T.lufsLo ? 0.01f : -0.01f); P.why = T8 ("i picchi sono già in cima: prima serve compressione"); return P; } P.what = (d > 0 ? T8 ("alzo di ") : T8 ("abbasso di ")) + ezDb (std::abs (d)).substring (1); P.ok = true; return P;
}
bool Processor::applyVolume (float lu, float pk)
{
    auto P = planVolume (lu, pk); if (! P.ok) return false; auto F = fixes(); for (auto& f : F) if (f.kind == "vol") P.rec.a = f.a; F.erase (std::remove_if (F.begin(), F.end(), [] (auto& x) { return x.kind == "vol"; }), F.end());
    setP ("out", P.rec.b); F.push_back (P.rec); setFixes (F); ana.requestReset(); resetMeter = true; return true;
}
void Processor::removeFix (int i)
{
    auto F = fixes(); if (! juce::isPositiveAndBelow (i, (int) F.size())) return; const auto r = F[(size_t) i];
    resetMeter = true; if (r.kind == "vol") setP ("out", r.a); else if (r.kind == "eq") setP (bid ((int) r.a, "on"), 0); else if (r.kind == "ds") { const int s = findSlot ("PRO DS"); if (s >= 0) { if (r.a < 0) removeSlot (s); else setModReal (s, "RANGE", r.a); } } else { const int s = findSlot ("OPTO 2A"); if (s >= 0) removeSlot (s); calOn = false; }
    F.erase (F.begin() + i); setFixes (F); ana.requestReset();
}
juce::String Processor::fixText (const FixRec& r) const
{
    static const char* zn[vx::NZ] = { "rimbombo", "petto", "scatola", "naso", "presenza", "brillantezza", "aria" }; if (r.kind == "vol") return "Volume  " + ezDb (r.b - r.a); if (r.kind == "ds") return T8 ("De-esser sulle S"); if (r.kind == "comp") return calOn ? T8 ("Compressore: sto trovando la misura") : T8 ("Compressore lento");
    if (r.key == "low") return T8 ("Taglio sotto ") + ezHz (r.c); const juce::String n = r.key.startsWith ("z") ? T8 (zn[juce::jlimit (0, vx::NZ - 1, r.key.substring (1).getIntValue())]) : T8 ("risonanza"); return n.substring (0, 1).toUpperCase() + n.substring (1) + "  " + ezDb (r.b) + " a " + ezHz (r.c);
}
void Processor::easyTick()
{   // 20 volte al secondo: l'orecchio lavora solo in FACILE
    easy_ = easy(); if (! easy()) return; ana.pump();
    if (! calOn) return; const int s = findSlot ("OPTO 2A"); if (s < 0) { calOn = false; return; } auto* e = engine (s); if (e == nullptr) return;
    if (lufsM.load() > -50) { ++calT; calPk = juce::jmax (calPk, std::abs (e->gr.load())); }   // conta solo mentre la voce c'e'
    if (calT > 0 && calT % 30 == 0) { const float x = valueS (sid (s, "p1")), err = 4.0f - calPk; if (std::abs (err) < 0.8f || calT > 600) { calOn = false; ana.requestReset(); return; } setP (sid (s, "p1"), juce::jlimit (0.02f, 0.85f, x + juce::jlimit (-0.06f, 0.06f, err * 0.02f))); calPk = 0; }
}
}
