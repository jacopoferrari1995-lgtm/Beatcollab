#include "AlProcessor.h"
#include "AlEditor.h"

namespace alc
{
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "in", 1 }, "Input", NormalisableRange<float> (-24, 24, 0.1f), 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output", NormalisableRange<float> (-24, 24, 0.1f), 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix", NormalisableRange<float> (0, 1, 0.001f), 1));
    for (int m = 0; m < kMacros; ++m) l.add (std::make_unique<AudioParameterFloat> (ParameterID { "m" + String (m + 1), 1 }, "Macro " + String (m + 1), NormalisableRange<float> (0, 1, 0.001f), 0));
    return l;
}
Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", layout())
{
    for (int s = 0; s < kSlots; ++s) { for (auto& x : slots[s].p) x = 0; lvl[s] = 0; needReset[s] = false; }
    initChain();
    startTimerHz (20);
}
void Processor::prepareToPlay (double s, int mb)
{
    sr = s; maxB = juce::jmax (64, mb);
    for (auto* v : { &gInL, &gInR, &accL, &accR, &wkL, &wkR, &dL, &dR, &glL, &glR, &monoR }) v->assign ((size_t) maxB, 0.0f);
    const int maxLat = (int) (sr * 0.1) + 4096;
    for (int k = 0; k < kSlots; ++k) { dryD[k].prepare (maxLat); padD[k].prepare (maxLat); vInit[k] = false; act[k] = 0; }
    globD.prepare (maxLat * kSlots);
    for (int k = 0; k < kSlots; ++k) { const juce::SpinLock::ScopedLockType l (engLock[k]); if (eng[k]) eng[k]->prepare (sr, maxB); }
}

// ------------------------------------------------------------------------------------------------ catena
void Processor::rebuildEngine (int s)
{
    const int t = slots[s].type.load();
    std::unique_ptr<Fx> e = t > 0 ? makeFx (t) : nullptr;
    if (e) e->prepare (sr, maxB);
    { const juce::SpinLock::ScopedLockType l (engLock[s]); std::swap (eng[s], e); engType[s] = t; }
    if (e) trash.push_back (std::move (e));
}
void Processor::setModule (int s, int type, bool resetParams)
{
    slots[s].type = type;
    if (resetParams)
    {
        const auto& d = mod (type); for (int i = 0; i < kP; ++i) slots[s].p[i] = i < (int) d.spec.size() && d.spec[(size_t) i].label ? jpre::specNorm (d.spec[(size_t) i], d.spec[(size_t) i].def) : 0.0f;
        slots[s].mix = d.defMix; slots[s].on = true; slots[s].chaos = 0; slots[s].chaosRate = 2;
        // il pad XY parte dai primi due comandi continui
        int a = -1, b = -1; for (int i : visibleParams (type)) { const auto& q = d.spec[(size_t) i]; if (q.fmt == jpre::F_ITEMS || q.fmt == jpre::F_BOOL) continue; if (a < 0) a = i; else if (b < 0) { b = i; break; } }
        slots[s].xP = a; slots[s].yP = b >= 0 ? b : a;
    }
    rebuildEngine (s); dirty = true;
}
void Processor::moveSlot (int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= kSlots || to >= kSlots) return;
    struct Copy { int type; bool on, par; float mix; float p[kP]; int xP, yP, cr; float ch; };
    std::vector<Copy> c (kSlots);
    for (int k = 0; k < kSlots; ++k) { c[(size_t) k] = { slots[k].type.load(), slots[k].on.load(), slots[k].par.load(), slots[k].mix.load(), {}, slots[k].xP.load(), slots[k].yP.load(), slots[k].chaosRate.load(), slots[k].chaos.load() }; for (int i = 0; i < kP; ++i) c[(size_t) k].p[i] = slots[k].p[i].load(); }
    std::vector<int> order (kSlots); for (int k = 0; k < kSlots; ++k) order[(size_t) k] = k;
    order.erase (order.begin() + from); order.insert (order.begin() + to, from);
    std::vector<std::unique_ptr<Fx>> e (kSlots); std::vector<int> et (kSlots);
    for (int k = 0; k < kSlots; ++k) { const juce::SpinLock::ScopedLockType l (engLock[k]); e[(size_t) k] = std::move (eng[k]); et[(size_t) k] = engType[k]; }
    for (int k = 0; k < kSlots; ++k)
    {
        const auto& x = c[(size_t) order[(size_t) k]];
        slots[k].type = x.type; slots[k].on = x.on; slots[k].par = x.par; slots[k].mix = x.mix; for (int i = 0; i < kP; ++i) slots[k].p[i] = x.p[i]; slots[k].xP = x.xP; slots[k].yP = x.yP; slots[k].chaosRate = x.cr; slots[k].chaos = x.ch;
        const juce::SpinLock::ScopedLockType l (engLock[k]); eng[k] = std::move (e[(size_t) order[(size_t) k]]); engType[k] = et[(size_t) order[(size_t) k]]; vInit[k] = false;
    }
    slots[0].par = false;
    { const juce::SpinLock::ScopedLockType l (macroLock);
      for (auto& m : macros) for (int i = 0; i < m.n; ++i) { auto it = std::find (order.begin(), order.end(), m.links[i].slot); m.links[i].slot = (int) (it - order.begin()); } }
    dirty = true;
}
void Processor::duplicateSlot (int s)
{
    int to = -1; for (int k = s + 1; k < kSlots; ++k) if (slots[k].type.load() == 0) { to = k; break; }
    if (to < 0) return;
    setModule (to, slots[s].type.load(), false); slots[to].on = slots[s].on.load(); slots[to].mix = slots[s].mix.load(); for (int i = 0; i < kP; ++i) slots[to].p[i] = slots[s].p[i].load(); slots[to].xP = slots[s].xP.load(); slots[to].yP = slots[s].yP.load(); slots[to].chaos = slots[s].chaos.load(); slots[to].chaosRate = slots[s].chaosRate.load();
    moveSlot (to, s + 1);
}
void Processor::initChain()
{
    for (int k = 0; k < kSlots; ++k) { slots[k].par = false; setModule (k, 0); }
    { const juce::SpinLock::ScopedLockType l (macroLock); for (int m = 0; m < kMacros; ++m) { macros[m].n = 0; macros[m].name = "MACRO " + juce::String (m + 1); } }
    for (int m = 0; m < kMacros; ++m) if (auto* p = apvts.getParameter ("m" + juce::String (m + 1))) p->setValueNotifyingHost (0);
    presetName = "INIT"; presetIndex = -1; dirty = true;
}
float Processor::effective (int s, int i) const
{
    float v = i < 0 ? slots[s].mix.load() : slots[s].p[i].load();
    for (int m = 0; m < kMacros; ++m)
    {
        const float mv = apvts.getRawParameterValue ("m" + juce::String (m + 1))->load();
        for (int j = 0; j < macros[m].n; ++j) { const auto& L = macros[m].links[j]; if (L.slot == s && L.param == i) v = L.from + (L.to - L.from) * mv; }
    }
    return v;
}
void Processor::settleMacros()
{   // le macro partono dal punto in cui il preset suona come e' stato scritto (prima partivano da zero e spegnevano i MIX)
    for (int m = 0; m < kMacros; ++m)
    {
        const auto M = macros[m]; if (M.n == 0) continue; float a = 0; int c = 0; std::vector<float> want; for (int j = 0; j < M.n; ++j) { const auto& L = M.links[j]; const float b = L.param < 0 ? slots[L.slot].mix.load() : slots[L.slot].p[L.param].load(); want.push_back (b); if (std::abs (L.to - L.from) > 0.002f) { a += juce::jlimit (0.0f, 1.0f, (b - L.from) / (L.to - L.from)); ++c; } }
        if (c) apvts.getParameter ("m" + juce::String (m + 1))->setValueNotifyingHost (a / c); for (int j = 0; j < M.n; ++j) if (macroOf (M.links[j].slot, M.links[j].param) == m) setEff (M.links[j].slot, M.links[j].param, want[(size_t) j]);
    }
}
void Processor::setEff (int s, int i, float x)
{
    x = juce::jlimit (0.0f, 1.0f, x); if (i < 0) slots[s].mix = x; else slots[s].p[i] = x; dirty = true; const int m = macroOf (s, i); if (m < 0) return;
    auto* P = apvts.getParameter ("m" + juce::String (m + 1)); float mv = P->getValue(); bool move = false;
    {
        const juce::SpinLock::ScopedLockType l (macroLock); auto& M = macros[m]; int j = -1; for (int q = 0; q < M.n; ++q) if (M.links[q].slot == s && M.links[q].param == i) j = q; if (j < 0) return; auto& L = M.links[j];
        if (M.n == 1)
        {   // la macro guida solo questo comando: si muovono insieme; se si esce dalla sua corsa, la corsa si allunga
            const bool up = L.to >= L.from; if (up ? x < L.from : x > L.from) L.from = x; if (up ? x > L.to : x < L.to) L.to = x;
            if (std::abs (L.to - L.from) < 0.002f) L.from = L.to = x; else { mv = juce::jlimit (0.0f, 1.0f, (x - L.from) / (L.to - L.from)); move = true; }
        }
        else
        {   // la macro guida anche altro: si sposta solo la corsa di questo comando
            auto a = [&] { if (mv < 0.999f) L.from = juce::jlimit (0.0f, 1.0f, (x - L.to * mv) / (1 - mv)); }; auto b = [&] { if (mv > 0.001f) L.to = juce::jlimit (0.0f, 1.0f, (x - L.from * (1 - mv)) / mv); }; if (mv < 0.5f) { a(); b(); } else { b(); a(); }
        }
    }
    if (move) P->setValueNotifyingHost (mv);
}
void Processor::addLink (int m, int s, int param, float from, float to)
{
    const juce::SpinLock::ScopedLockType l (macroLock); auto& M = macros[m];
    for (int i = 0; i < M.n; ++i) if (M.links[i].slot == s && M.links[i].param == param) { M.links[i].from = from; M.links[i].to = to; return; }
    if (M.n < kLinks) M.links[M.n++] = { s, param, from, to };
}
void Processor::removeLink (int m, int idx)
{
    const juce::SpinLock::ScopedLockType l (macroLock); auto& M = macros[m]; if (idx < 0 || idx >= M.n) return;
    for (int i = idx; i < M.n - 1; ++i) M.links[i] = M.links[i + 1]; --M.n;
}
void Processor::removeLinksOf (int s)
{
    const juce::SpinLock::ScopedLockType l (macroLock);
    for (auto& M : macros) { int w = 0; for (int i = 0; i < M.n; ++i) if (M.links[i].slot != s) M.links[w++] = M.links[i]; M.n = w; }
}

// ------------------------------------------------------------------------------------------------ dado
void Processor::randomizeSlot (int s)
{
    const int t = slots[s].type.load(); if (t <= 0) return; juce::Random r;
    const auto& d = mod (t);
    for (int i = 0; i < (int) d.spec.size(); ++i)
    {
        const auto& q = d.spec[(size_t) i]; if (! q.label) continue;
        const juce::String lb (q.label);
        if (lb == "OUTPUT" || lb == "AUTO" || lb == "AUTO GAIN" || lb == "SYNC" || lb == "FREEZE" || lb == "FRENO") continue;   // niente salti di volume o suoni bloccati
        const float def = jpre::specNorm (q, q.def);
        if (q.fmt == jpre::F_ITEMS) slots[s].p[i] = (float) r.nextInt (q.items.size()) / juce::jmax (1, q.items.size() - 1);
        else if (q.fmt == jpre::F_BOOL) continue;
        else slots[s].p[i] = juce::jlimit (0.0f, 1.0f, def + (r.nextFloat() - 0.5f) * 0.7f);
        if (lb == "FEEDBACK") slots[s].p[i] = juce::jmin (slots[s].p[i].load(), 0.6f);
    }
    if (d.send) slots[s].mix = 0.15f + r.nextFloat() * 0.35f;
    dirty = true;
}
void Processor::randomChain()
{
    juce::Random r;
    auto pick = [&r] (std::initializer_list<int> cats) { std::vector<int> c; for (int t = 1; t < (int) mods().size(); ++t) for (int x : cats) if (mod (t).cat == x) c.push_back (t); return c.empty() ? 1 : c[(size_t) r.nextInt ((int) c.size())]; };
    initChain();
    int k = 0;
    if (r.nextFloat() < 0.75f) setModule (k++, pick ({ C_FUOCO, C_FORMA }));
    setModule (k++, pick ({ C_WARP, C_MOTO, C_FILTRI, C_RITMO }));
    if (r.nextFloat() < 0.5f) setModule (k++, pick ({ C_WARP, C_MOTO, C_FILTRI, C_RITMO, C_FUOCO }));
    if (r.nextFloat() < 0.6f) setModule (k++, pick ({ C_ECO }));
    setModule (k++, pick ({ C_SPAZIO }));
    for (int s = 0; s < k; ++s) randomizeSlot (s);
    if (k >= 3 && r.nextFloat() < 0.35f) slots[k - 1].par = true;   // spazio in parallelo all'eco
    // due macro gia' pronte: lo spazio e il carattere del primo elemento creativo
    addLink (0, k - 1, -1, slots[k - 1].mix.load(), juce::jmin (1.0f, slots[k - 1].mix.load() + 0.45f)); macros[0].name = "SPAZIO";
    { const auto vis = visibleParams (slots[1].type.load()); if (! vis.empty()) { const int i = vis[0]; const float b = slots[1].p[i].load(); addLink (1, 1, i, b, b > 0.5f ? b - 0.5f : b + 0.5f); macros[1].name = juce::String::fromUTF8 (mod (slots[1].type.load()).spec[(size_t) i].label); } }
    addLink (2, 0, -1, 0.0f, 1.0f); macros[2].name = "FUOCO"; settleMacros();
    presetName = juce::String::fromUTF8 ("DADO"); presetIndex = -1; dirty = true;
}

// ------------------------------------------------------------------------------------------------ preset
void Processor::loadPreset (int i)
{
    const auto& P = presets(); if (i < 0 || i >= (int) P.size()) return;
    const auto& pr = P[(size_t) i];
    initChain();
    for (int k = 0; k < (int) pr.slots.size() && k < kSlots; ++k)
    {
        const auto& ps = pr.slots[(size_t) k]; const int t = findMod (ps.id); if (t < 0) continue;
        setModule (k, t); slots[k].par = ps.par && k > 0; if (ps.mix >= 0) slots[k].mix = ps.mix;
        for (auto& kv : ps.p) { const int idx = paramIndex (t, juce::String::fromUTF8 (kv.first)); if (idx >= 0) slots[k].p[idx] = jpre::specNorm (mod (t).spec[(size_t) idx], kv.second); }
    }
    for (int m = 0; m < (int) pr.macros.size() && m < kMacros; ++m)
    {
        macros[m].name = juce::String::fromUTF8 (pr.macros[(size_t) m].name);
        for (auto& L : pr.macros[(size_t) m].links)
        {
            const int t = slots[L.slot].type.load(); if (t <= 0) continue;
            const juce::String lb = juce::String::fromUTF8 (L.label);
            if (lb == "MIX") addLink (m, L.slot, -1, L.from, L.to);
            else { const int idx = paramIndex (t, lb); if (idx >= 0) addLink (m, L.slot, idx, jpre::specNorm (mod (t).spec[(size_t) idx], L.from), jpre::specNorm (mod (t).spec[(size_t) idx], L.to)); }
        }
    }
    settleMacros();
    presetName = juce::String::fromUTF8 (pr.name); presetIndex = i; dirty = true;
}

// ------------------------------------------------------------------------------------------------ audio
void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; midi.clear();
    const int N = buffer.getNumSamples(), ch = buffer.getNumChannels(); if (N <= 0 || ch < 1) return;
    float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (ch > 1 ? 1 : 0);
    jmx::Ctx ctx;
    if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { ctx.playing = p->getIsPlaying(); if (auto q = p->getPpqPosition()) ctx.ppq = *q; else ctx.playing = false; if (auto b = p->getBpm()) ctx.bpm = *b; }
    { const juce::SpinLock::ScopedTryLockType tl (macroLock); if (tl.isLocked()) for (int m = 0; m < kMacros; ++m) { macroCopy[m].n = macros[m].n; for (int i = 0; i < macros[m].n; ++i) macroCopy[m].l[i] = macros[m].links[i]; } }
    for (int o = 0; o < N; o += maxB)
    {
        const int n = juce::jmin (maxB, N - o);
        jmx::Ctx c2 = ctx; c2.ppq += o / sr * ctx.bpm / 60.0;
        if (ch == 1) { std::copy (L + o, L + o + n, monoR.begin()); processChain (L + o, monoR.data(), n, c2); }
        else processChain (L + o, R + o, n, c2);
    }
}
void Processor::processChain (float* l, float* r, int n, const jmx::Ctx& ctx)
{
    const float tIn = juce::Decibels::decibelsToGain (pv ("in")), tOut = juce::Decibels::decibelsToGain (pv ("out")), tMix = pv ("mix");
    const float kS = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));
    float eIn = 0;
    for (int i = 0; i < n; ++i) { gIn += (tIn - gIn) * kS; l[i] *= gIn; r[i] *= gIn; eIn += l[i] * l[i] + r[i] * r[i]; glL[(size_t) i] = l[i]; glR[(size_t) i] = r[i]; }
    inLvl = inLvl.load() * 0.8f + 0.2f * std::sqrt (eIn / (2 * n));
    float mv[kMacros]; for (int m = 0; m < kMacros; ++m) mv[m] = apvts.getRawParameterValue (m == 0 ? "m1" : m == 1 ? "m2" : m == 2 ? "m3" : "m4")->load();
    const float step = 1.0f / (0.015f * (float) sr), k32 = (float) (1.0 - std::exp (-32.0 / (0.03 * sr)));
    int total = 0;
    for (int k = 0; k < kSlots;)
    {
        // gruppo: k e i seguenti marcati in parallelo
        int g1 = k + 1; while (g1 < kSlots && slots[g1].par.load() && slots[g1].type.load() > 0) ++g1;
        int gmax = 0; for (int j = k; j < g1; ++j) gmax = juce::jmax (gmax, latS[j]);
        const bool group = g1 - k > 1;
        if (group) { std::copy (l, l + n, gInL.begin()); std::copy (r, r + n, gInR.begin()); std::fill (accL.begin(), accL.begin() + n, 0.0f); std::fill (accR.begin(), accR.begin() + n, 0.0f); }
        int branches = 0;
        for (int j = k; j < g1; ++j)
        {
            float* a = l; float* b = r;
            if (group) { std::copy (gInL.begin(), gInL.begin() + n, dL.begin()); std::copy (gInR.begin(), gInR.begin() + n, dR.begin()); a = dL.data(); b = dR.data(); }
            const juce::SpinLock::ScopedTryLockType tl (engLock[j]);
            Fx* e = tl.isLocked() ? eng[j].get() : nullptr; const int et = tl.isLocked() ? engType[j] : 0;
            float e2 = 0;
            if (e == nullptr || et == 0)
            {   // vuoto: passa intatto (con la latenza del gruppo)
                latS[j] = 0;
                if (group) { for (int i = 0; i < n; ++i) { float x = a[i], y = b[i]; padD[j].run (x, y, gmax); accL[(size_t) i] += x; accR[(size_t) i] += y; } ++branches; }
                lvl[j] = 0; continue;
            }
            if (needReset[j].exchange (false)) e->prepare (sr, maxB);
            // comandi: base + macro, poi scivolano (30 ms)
            float tv[kP]; for (int i = 0; i < kP; ++i) tv[i] = slots[j].p[i].load();
            float mixT = slots[j].mix.load();
            for (int m = 0; m < kMacros; ++m) for (int q = 0; q < macroCopy[m].n; ++q) { const auto& Lk = macroCopy[m].l[q]; if (Lk.slot != j) continue; const float v = Lk.from + (Lk.to - Lk.from) * mv[m]; if (Lk.param < 0) mixT = v; else if (Lk.param < kP) tv[Lk.param] = v; }
            const auto& spec = mod (et).spec;
            {   // CAOS: ogni passo a tempo i comandi continui si spostano a caso intorno al loro valore
                const float chs = slots[j].chaos.load();
                if (chs > 0.001f)
                {
                    static const double cr[] = { 0.25, 0.5, 1, 2, 4 };
                    const double st = std::floor ((ctx.playing ? ctx.ppq : intBeat) / cr[juce::jlimit (0, 4, slots[j].chaosRate.load())]);
                    if (st != chStep[j]) { chStep[j] = st; for (int i = 0; i < kP; ++i) chT[j][i] = chRnd.nextFloat() * 2 - 1; }
                    for (int i = 0; i < kP; ++i)
                    {
                        const auto& q = spec[(size_t) i]; chaosOff[j][i] = 0;
                        if (! q.label || q.fmt == jpre::F_ITEMS || q.fmt == jpre::F_BOOL) continue;
                        const juce::String lb (q.label); if (lb == "OUTPUT" || lb == "AUTO GAIN" || lb == "CEILING" || lb == "FRENO" || lb == "INPUT") continue;
                        float o = chs * 0.35f * chT[j][i]; if (lb == "FEEDBACK" && o > 0) o *= 0.3f;
                        const float nv = juce::jlimit (0.0f, 1.0f, tv[i] + o); chaosOff[j][i] = nv - tv[i]; tv[i] = nv;
                    }
                }
                else for (int i = 0; i < kP; ++i) chaosOff[j][i] = 0;
            }
            if (! vInit[j] || lastType[j] != et) { for (int i = 0; i < kP; ++i) vS[j][i] = tv[i]; vInit[j] = true; if (lastType[j] != et) { act[j] = 0; mixS[j] = mixT; } lastType[j] = et; }
            const int Lk = e->latency (vS[j]); latS[j] = Lk;
            for (int i = 0; i < n; ++i) { float x = a[i], y = b[i]; dryD[j].run (x, y, Lk); wkL[(size_t) i] = x; wkR[(size_t) i] = y; }
            // dry ritardato in wk, il modulo lavora su a/b
            bool moving = false;
            for (int i = 0; i < kP; ++i) { const auto& q = spec[(size_t) i]; if (! q.label || q.fmt == jpre::F_ITEMS || q.fmt == jpre::F_BOOL) vS[j][i] = tv[i]; else if (vS[j][i] != tv[i]) moving = true; }
            if (! moving) e->process (a, b, n, vS[j], ctx);
            else for (int o = 0, mm = 0; o < n; o += mm)
            {
                mm = juce::jmin ((int) (32u - ((vPh + (unsigned) o) & 31u)), n - o);
                const float kk = mm == 32 ? k32 : (float) (1.0 - std::exp (-(double) mm / (0.03 * sr)));
                for (int i = 0; i < kP; ++i) { float& x = vS[j][i]; if (x != tv[i]) { x += (tv[i] - x) * kk; if (std::abs (tv[i] - x) < 1e-5f) x = tv[i]; } }
                jmx::Ctx c3 = ctx; c3.ppq += o / sr * ctx.bpm / 60.0;
                e->process (a + o, b + o, mm, vS[j], c3);
            }
            const bool on = slots[j].on.load(); const bool send = mod (et).send; float ac = act[j], mx = mixS[j]; bool bad = false;
            for (int i = 0; i < n; ++i)
            {
                ac = on ? juce::jmin (1.0f, ac + step) : juce::jmax (0.0f, ac - step);
                mx += (mixT - mx) * kS;
                const float d0 = wkL[(size_t) i], d1 = wkR[(size_t) i]; float x = a[i], y = b[i];
                if (! std::isfinite (x) || ! std::isfinite (y) || std::abs (x) > 64 || std::abs (y) > 64) { x = y = 0; bad = true; }
                if (send) { const float g = mx * ac; x = d0 + x * g; y = d1 + y * g; }
                else { const float g = mx * ac; x = d0 + (x - d0) * g; y = d1 + (y - d1) * g; }
                if (group) { padD[j].run (x, y, gmax - Lk); accL[(size_t) i] += x; accR[(size_t) i] += y; }
                else { a[i] = x; b[i] = y; }
                e2 += x * x + y * y;
            }
            if (bad) needReset[j] = true;
            act[j] = ac; mixS[j] = mx; ++branches;
            lvl[j] = lvl[j].load() * 0.7f + 0.3f * std::sqrt (e2 / (2 * n));
            if (scopeSlot.load() == j) { int w = scopeW.load(); for (int i = 0; i < n; ++i) { scope[w] = group ? 0.5f * (wkL[(size_t) i] + wkR[(size_t) i]) : 0.5f * (a[i] + b[i]); w = (w + 1) & (kScope - 1); } scopeW = w; }
        }
        if (group && branches > 0) { const float gN = 1.0f / branches; for (int i = 0; i < n; ++i) { l[i] = accL[(size_t) i] * gN; r[i] = accR[(size_t) i] * gN; } }
        total += gmax; k = g1;
    }
    vPh += (unsigned) n; intBeat += n / sr * ctx.bpm / 60.0;
    totalLat = total;
    // mix globale (pulito ritardato come la catena) e uscita
    float eOut = 0;
    for (int i = 0; i < n; ++i)
    {
        float x = glL[(size_t) i], y = glR[(size_t) i]; globD.run (x, y, total);
        gMix += (tMix - gMix) * kS; gOut += (tOut - gOut) * kS;
        l[i] = (x + (l[i] - x) * gMix) * gOut; r[i] = (y + (r[i] - y) * gMix) * gOut;
        eOut += l[i] * l[i] + r[i] * r[i];
    }
    outLvl = outLvl.load() * 0.8f + 0.2f * std::sqrt (eOut / (2 * n));
}
void Processor::timerCallback()
{
    trash.clear();
    if (totalLat.load() != latencyNow) { latencyNow = totalLat.load(); setLatencySamples (latencyNow); }
}

// ------------------------------------------------------------------------------------------------ stato
juce::ValueTree Processor::chainTree()
{
    juce::ValueTree ch ("CHAIN"); ch.setProperty ("preset", presetName, nullptr); ch.setProperty ("pi", presetIndex, nullptr);
    for (int k = 0; k < kSlots; ++k)
    {
        juce::ValueTree s ("S"); s.setProperty ("id", mod (slots[k].type.load()).id, nullptr); s.setProperty ("on", slots[k].on.load(), nullptr); s.setProperty ("par", slots[k].par.load(), nullptr); s.setProperty ("mix", slots[k].mix.load(), nullptr);
        s.setProperty ("x", slots[k].xP.load(), nullptr); s.setProperty ("y", slots[k].yP.load(), nullptr); s.setProperty ("ch", slots[k].chaos.load(), nullptr); s.setProperty ("cr", slots[k].chaosRate.load(), nullptr);
        juce::String pp; for (int i = 0; i < kP; ++i) pp << juce::String (slots[k].p[i].load(), 5) << " "; s.setProperty ("p", pp.trim(), nullptr);
        ch.appendChild (s, nullptr);
    }
    juce::ValueTree ms ("MACROS");
    { const juce::SpinLock::ScopedLockType l (macroLock);
      for (int m = 0; m < kMacros; ++m) { juce::ValueTree x ("M"); x.setProperty ("name", macros[m].name, nullptr); for (int i = 0; i < macros[m].n; ++i) { juce::ValueTree k ("L"); k.setProperty ("s", macros[m].links[i].slot, nullptr); k.setProperty ("p", macros[m].links[i].param, nullptr); k.setProperty ("f", macros[m].links[i].from, nullptr); k.setProperty ("t", macros[m].links[i].to, nullptr); x.appendChild (k, nullptr); } ms.appendChild (x, nullptr); } }
    juce::ValueTree all ("ALCH"); all.appendChild (ch, nullptr); all.appendChild (ms, nullptr); return all;
}
void Processor::applyChainTree (const juce::ValueTree& ch, const juce::ValueTree& ms)
{
    if (ch.isValid())
    {
        initChain();
        for (int k = 0; k < kSlots && k < ch.getNumChildren(); ++k)
        {
            auto s = ch.getChild (k); const int ty = juce::jmax (0, findMod (s.getProperty ("id").toString()));
            setModule (k, ty, true); slots[k].on = (bool) s.getProperty ("on", true); slots[k].par = (bool) s.getProperty ("par", false); slots[k].mix = (float) s.getProperty ("mix", 1.0);
            if (s.hasProperty ("x")) { slots[k].xP = (int) s.getProperty ("x"); slots[k].yP = (int) s.getProperty ("y"); }
            slots[k].chaos = (float) s.getProperty ("ch", 0.0); slots[k].chaosRate = (int) s.getProperty ("cr", 2);
            auto pp = juce::StringArray::fromTokens (s.getProperty ("p").toString(), " ", ""); for (int i = 0; i < kP && i < pp.size(); ++i) slots[k].p[i] = pp[i].getFloatValue();
        }
        presetName = ch.getProperty ("preset", "INIT").toString(); presetIndex = ch.getProperty ("pi", -1);
    }
    if (ms.isValid())
    {
        const juce::SpinLock::ScopedLockType l (macroLock);
        for (int m = 0; m < kMacros && m < ms.getNumChildren(); ++m)
        {
            auto mm = ms.getChild (m); macros[m].name = mm.getProperty ("name").toString(); macros[m].n = 0;
            for (int i = 0; i < mm.getNumChildren() && i < kLinks; ++i) { auto k = mm.getChild (i); macros[m].links[macros[m].n++] = { (int) k.getProperty ("s"), (int) k.getProperty ("p"), (float) k.getProperty ("f"), (float) k.getProperty ("t") }; }
        }
    }
    dirty = true;
}
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    auto st = apvts.copyState(); st.removeChild (st.getChildWithName ("CHAIN"), nullptr); st.removeChild (st.getChildWithName ("MACROS"), nullptr);
    auto all = chainTree(); auto ch = all.getChildWithName ("CHAIN").createCopy(), ms = all.getChildWithName ("MACROS").createCopy();
    st.appendChild (ch, nullptr); st.appendChild (ms, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary (*x, d);
}
void Processor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (! x) return;
    auto t = juce::ValueTree::fromXml (*x); if (! t.isValid()) return;
    auto ch = t.getChildWithName ("CHAIN").createCopy(), ms = t.getChildWithName ("MACROS").createCopy();
    apvts.replaceState (t);
    applyChainTree (ch, ms);
}
// ------------------------------------------------------------------------------------------------ preset dell'utente e catene rapide
juce::File Processor::userDir() { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Jackpot Alchimista").getChildFile ("Preset"); }
juce::Array<juce::File> Processor::userPresets() const { auto a = userDir().findChildFiles (juce::File::findFiles, false, "*.alch"); a.sort(); return a; }
bool Processor::saveUserPreset (const juce::String& name)
{
    const auto nm = juce::File::createLegalFileName (name.trim()); if (nm.isEmpty()) return false;
    userDir().createDirectory(); presetName = name.trim().toUpperCase(); presetIndex = -1;
    auto all = chainTree(); if (auto x = all.createXml()) return x->writeTo (userDir().getChildFile (nm + ".alch"));
    return false;
}
void Processor::loadUserPreset (const juce::File& f)
{
    if (auto x = juce::XmlDocument::parse (f)) { auto t = juce::ValueTree::fromXml (*x); applyChainTree (t.getChildWithName ("CHAIN"), t.getChildWithName ("MACROS")); presetName = f.getFileNameWithoutExtension().toUpperCase(); presetIndex = -1; }
}
const std::vector<int>& Processor::quickChains()
{
    static std::vector<int> q = []
    {
        std::vector<int> v; const char* names[] = { "VOCE TRAP LUCIDA", "808 CHE MORDE", "BATTERIA SPACCA", "LO-FI CHILL", "LOOP MEZZA VELOCITA'", "CATTEDRALE", "GLITCH CASUALE", "BUILD UP" };
        for (auto* n : names) for (int i = 0; i < (int) presets().size(); ++i) if (juce::String::fromUTF8 (presets()[(size_t) i].name) == juce::String::fromUTF8 (n)) { v.push_back (i); break; }
        return v;
    }();
    return q;
}
Processor::~Processor() { stopTimer(); }
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new alc::Processor(); }
