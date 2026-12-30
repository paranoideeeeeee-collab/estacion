#include "Processor.h"
#include "Editor.h"
using namespace comet;

const char* const comet::rootNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const char* const comet::scaleNames[4] = { "Menor", "Mayor", "Penta menor", "Penta mayor" };
const char* const comet::presetGroups[4] = { "Candy", "Ritmo", "Textura", "Extremo" };

const std::vector<Ref>& comet::refs() { static const std::vector<Ref> r = [] { std::vector<Ref> l; for (int i = 0; i < gCount; ++i) l.push_back ({ -1, i }); for (int f = 0; f < kFx; ++f) for (int k = 0; k < kVals; ++k) if (hasKnob (f, k)) l.push_back ({ f, k }); return l; }(); return r; }
int comet::numParams() { return (int) refs().size(); }
int comet::paramFor (int fx, int k) { static const auto t = [] { std::array<std::array<int, kVals>, kFx> a; for (auto& x : a) x.fill (-1); for (int i = gCount; i < numParams(); ++i) a[(size_t) refs()[(size_t) i].fx][(size_t) refs()[(size_t) i].k] = i; return a; }(); return t[(size_t) fx][(size_t) k]; }

//==== como se lee cada valor ==================================================
juce::String comet::showReal (const Knob& d, float v, int timing)
{
    using juce::String; const auto pct = [] (float x) { return String (juce::roundToInt (x * 100)) + " %"; };
    switch (d.unit)
    {
        case Unit::time: { if (timing == 3) { const double q = std::exp2 (-(double) v); return "1/" + String (q, q < 9.95 ? 1 : 0); } const int e = juce::roundToInt (v); return (e > 0 ? String (1 << e) + "/1" : "1/" + String (1 << -e)) + (timing == 1 ? "T" : timing == 2 ? "." : ""); }
        case Unit::percent: return pct (v); case Unit::volume: return pct (v); case Unit::bipolar: return (v > 0.004f ? "+" : "") + pct (v); case Unit::semis: return (v > 0 ? "+" : "") + String (juce::roundToInt (v)) + " st";
        case Unit::hz: return v < 999.5f ? String (juce::roundToInt (v)) + " Hz" : String (v / 1000, 1) + " kHz"; case Unit::ms: return v < 999.5f ? String (juce::roundToInt (v)) + " ms" : String (v / 1000, 1) + " s"; case Unit::bits: return String (v, 1); case Unit::db: return String (juce::roundToInt (v)) + " dB"; default: return String (juce::roundToInt (v));
    }
}
juce::String comet::showKnob (const Scene& s, int f, int k)
{
    const float v = s.get (f, k); if (k == Timing) return U8 (timingNames()[(size_t) v]); if (k == Mode) return U8 (fxDefs()[(size_t) f].modes[(size_t) v]); if (k == Filter) return U8 (filterNames()[(size_t) v]);
    if (k == Pan) return std::abs (v) < 0.01f ? juce::String ("Centro") : juce::String (juce::roundToInt (std::abs (v) * 100)) + (v < 0 ? " izq" : " der"); return showReal (knobDef (f, k), v, (int) s.get (f, Timing));
}

//==== lo que ve el DAW: siempre la escena que esta sonando ====================
struct LiveParam : juce::AudioProcessorParameterWithID
{
    LiveParam (Program& p, Ref r, const juce::String& id, const juce::String& name) : juce::AudioProcessorParameterWithID (juce::ParameterID { id, 1 }, name), prog (p), ref (r) {}
    static LiveParam* make (Program& p, Ref r) { if (r.fx < 0) { static const char* const n[][2] = { { "mezcla", "Mezcla" }, { "volumen", "Volumen" }, { "escena", "Escena" }, { "nota", "Nota" }, { "escala", "Escala" } }; if (r.k < gOn0) return new LiveParam (p, r, n[r.k][0], n[r.k][1]); const auto& d = fxDefs()[(size_t) (r.k - gOn0)]; return new LiveParam (p, r, juce::String (d.id) + ".on", U8 (d.name) + ": prendido"); } const auto& d = fxDefs()[(size_t) r.fx]; const auto& k = knobDef (r.fx, r.k); return new LiveParam (p, r, juce::String (d.id) + "." + (r.k == Chance ? "prob" : k.id), U8 (d.name) + ": " + U8 (k.name).toLowerCase()); }
    int count() const { if (ref.fx < 0) return ref.k == gScene ? kScenes : ref.k == gRoot ? 12 : ref.k == gScale ? 4 : ref.k >= gOn0 ? 2 : 0; const auto& d = knobDef (ref.fx, ref.k); return d.unit == Unit::choice || d.unit == Unit::semis || d.unit == Unit::count ? (int) (d.hi - d.lo) + 1 : 0; }
    float getValue() const override { if (ref.fx >= 0) return prog.now().v[(size_t) ref.fx][(size_t) ref.k]; switch (ref.k) { case gMix: return prog.mix; case gVolume: return prog.volume; case gScene: return (float) prog.scene / (kScenes - 1); case gRoot: return (float) prog.root / 11; case gScale: return (float) prog.scale / 3; default: return prog.on[(size_t) (ref.k - gOn0)] ? 1.0f : 0.0f; } }
    void setValue (float v) override { v = std::isfinite (v) ? juce::jlimit (0.0f, 1.0f, v) : 0.0f; if (const int c = count(); c > 1) v = std::round (v * (float) (c - 1)) / (float) (c - 1); if (ref.fx >= 0) { prog.now().v[(size_t) ref.fx][(size_t) ref.k] = v; return; } switch (ref.k) { case gMix: prog.mix = v; break; case gVolume: prog.volume = v; break; case gScene: prog.scene = juce::roundToInt (v * (kScenes - 1)); break; case gRoot: prog.root = juce::roundToInt (v * 11); break; case gScale: prog.scale = juce::roundToInt (v * 3); break; default: prog.on[(size_t) (ref.k - gOn0)] = v > 0.5f; } }
    float getDefaultValue() const override { if (ref.fx >= 0) { const auto& d = knobDef (ref.fx, ref.k); return norm (d, d.def); } return ref.k == gVolume ? 0.7f : ref.k == gRoot ? 5.0f / 11 : ref.k == gScene || ref.k == gScale ? 0.0f : 1.0f; }
    int getNumSteps() const override { return count() > 1 ? count() : juce::AudioProcessorParameter::getNumSteps(); } bool isDiscrete() const override { return count() > 1; } bool isBoolean() const override { return ref.fx < 0 && ref.k >= gOn0; }
    juce::String getText (float v, int) const override
    {
        if (ref.fx < 0) switch (ref.k) { case gScene: return juce::String::charToString ((juce::juce_wchar) ('A' + juce::roundToInt (v * (kScenes - 1)))); case gRoot: return rootNames[juce::roundToInt (v * 11)]; case gScale: return scaleNames[juce::roundToInt (v * 3)]; case gMix: case gVolume: return juce::String (juce::roundToInt (v * 100)) + " %"; default: return v > 0.5f ? U8 ("Sí") : juce::String ("No"); }
        const auto& d = knobDef (ref.fx, ref.k); const float x = real (d, v); if (ref.k == Timing) return U8 (timingNames()[(size_t) x]); if (ref.k == Mode) return U8 (fxDefs()[(size_t) ref.fx].modes[(size_t) x]); if (ref.k == Filter) return U8 (filterNames()[(size_t) x]); return showReal (d, x, (int) prog.now().get (ref.fx, Timing));
    }
    float getValueForText (const juce::String& t) const override { if (const int c = count(); c > 1) for (int i = 0; i < c; ++i) if (getText ((float) i / (float) (c - 1), 0) == t) return (float) i / (float) (c - 1); if (ref.fx < 0) return juce::jlimit (0.0f, 1.0f, t.getFloatValue() / 100); const auto& d = knobDef (ref.fx, ref.k); float v = t.getFloatValue(); switch (d.unit) { case Unit::percent: case Unit::bipolar: case Unit::volume: v /= 100; if (ref.k == Pan && t.contains ("izq")) v = -v; break; case Unit::hz: if (t.contains ("k")) v *= 1000; break; case Unit::ms: if (t.trim().endsWith (" s")) v *= 1000; break; case Unit::time: { const float a = v, b = t.fromFirstOccurrenceOf ("/", false, false).getFloatValue(); v = std::log2 (std::max (0.001f, a / std::max (0.001f, b))); break; } default: break; } return norm (d, v); }
    Program& prog; const Ref ref;
};

//==== presets =================================================================
// carril, dibujo de pasos (x empieza, - sigue) y sus perillas. Los tiempos se escriben como 16 = 1/16.
const std::vector<Preset>& comet::presets()
{
    static const std::vector<Preset> l {
    { 0, "Halley", "brillitos que suben", 4, 4, 0, "repetir ......x-....x--- ini=16 fin=128 viaje=4 tono=12 vaiven=.7 | cristal ......x-........ largo=700 tono=12 mezcla=.7 | eco ............x--- tiempo=8 ritmo=2 regreso=.5" },
    { 0, "Azúcar", "hyperpop saltarín", 4, 4, 0, "estirar ..x-......x-.... vel=1 grano=45 tono=12 suave=.6 azar=.1 | repetir ......x-......x- ini=32 fin=64 viaje=16 tono=7 | triturar ..x-......x-.... bits=5 frec=9000 mezcla=.6 | cortar ....x-......x-.. paso=32 bars=10101010" },
    { 0, "Burbuja", "rebota y se pega", 4, 4, 0, "repetir ....x---........ ini=8 fin=64 viaje=4 caida=.55 tono=12 modo=2 vaiven=1 | estirar ............x--- vel=.5 grano=32 azar=.5 tono=12 | eco ....x---....x--- modo=1 ritmo=2 tiempo=16 repite=.6" },
    { 0, "Chispas", "todo es vidrio dulce", 4, 4, 0, "cristal x-..x-..x-..x-.. largo=600 brillo=.9 tono=12 mezcla=.75 | barajar ......x-......x- min=32 max=16 reversa=.5 baraja=1 | anillo ..x.......x..... modo=1 frec=1760 mezcla=.5 | eco ......x-......x- modo=1 ritmo=2 tiempo=8" },
    { 0, "Chicle", "se estira y truena", 4, 4, 0, "cinta ....x-......x-.. modo=2 arranca=8 curva=.3 | repetir ......x-......x- ini=16 fin=64 viaje=8 tono=24 vaiven=.6 | anillo ........x-...... modo=1 frec=660 mezcla=.6 osc=.15" },
    { 1, "Trance", "compuerta de festival", 4, 4, 0, "cortar x--------------- paso=16 pasos=16 bars=1011011010110111 suave=.08 largo=.8 | repetir ............x--- ini=8 fin=64 viaje=4 | romper ............x--- fuerza=14 modo=1 mezcla=.6" },
    { 1, "Reversa", "respira hacia atrás", 4, 4, 0, "reversa ..x-..x-..x-x--- tiempo=8 | eco ............x--- tiempo=8 ritmo=2 repite=.45 regreso=.5 | cortar ............x--- paso=32 bars=11011011" },
    { 1, "Tijeras", "otro ritmo con lo mismo", 4, 4, 0, "barajar ....x---....x--- min=16 max=8 alcance=1 baraja=.9 insiste=.4 reversa=.25 | repetir ..x-......x-.... ini=32 fin=32 | cortar ........x-...... paso=32 bars=1010" },
    { 1, "Tresillos", "se cae y se levanta", 4, 4, 0, "repetir ....x---....x--- ini=8 fin=16 ritmo=1 viaje=2 vaiven=.5 | cortar x---....x---.... ritmo=1 paso=8 bars=110110 pasos=6 | anillo ......x-........ modo=1 frec=520 mezcla=.5" },
    { 1, "Frenón", "tornamesa y redoble", 4, 4, 0, "repetir ........x---.... ini=16 fin=64 viaje=4 | cinta ............x--- frena=4 curva=-.2 | reversa ....x-.......... tiempo=8 | triturar ..........x-.... bits=4 frec=5000" },
    { 2, "Lago helado", "acordes que se quedan", 4, 4, 0, "hielo ........x------- derretir=.95 | cristal ............x--- largo=2500 mezcla=.6 | estirar ....x-.......... vel=0 grano=70 suave=.9 | eco ............x--- modo=1 tiempo=4 repite=.6" },
    { 2, "Otro idioma", "el sonido habla raro", 4, 4, 0, "hielo x---....x---.... derretir=.2 revolver=.6 | estirar ....x---........ vel=-.3 grano=50 azar=.3 suave=.7 | barajar ............x--- min=32 max=8 reversa=.6" },
    { 2, "Polvo", "granitos por todos lados", 4, 4, 0, "estirar x--------------- vel=.35 grano=22 azar=.8 suave=.8 mezcla=.75 | triturar ........x------- frec=7000 bits=8 sigue=.5 mezcla=.7 | eco x--------------- modo=1 tiempo=8 ritmo=2 repite=.55 regreso=.45" },
    { 2, "Casete", "cinta vieja que se atora", 4, 4, 0, "cinta x-------x------- modo=1 frena=2 arranca=4 fondo=.72 | triturar x--------------- bits=9 frec=12000 modo=1 mezcla=.6 | hielo ............x--- quebrar=.5 derretir=.2" },
    { 3, "Colisión", "edición imposible", 4, 4, 0, "barajar x---......x-.... min=32 max=16 baraja=1 insiste=.6 reversa=.4 | repetir ....x-x-....x--- ini=16 fin=256 viaje=4 tono=12 | cinta ........x-...... frena=8 | triturar ....x-......x--- bits=4 frec=4000 sigue=.5 | reversa ......x-........ tiempo=16 | anillo ........x-x-.... frec=900 mezcla=.8" },
    { 3, "Datos", "computadora cantando", 4, 4, 0, "repetir x-..x-....x-x--- ini=128 fin=64 viaje=8 tono=12 | triturar x-..x-x-..x-.... bits=3 frec=3000 sigue=.6 modo=1 mezcla=.8 | anillo ..x-....x-..x--- modo=1 frec=880 mezcla=.8 | hielo ......x-........ revolver=.7 derretir=.1" },
    { 3, "Sierra", "distorsión que muerde", 4, 4, 0, "romper x-..x-..x------- fuerza=30 modo=2 tono=.2 | cortar ........x------- paso=32 bars=11010110 | repetir ......x-....x--- ini=32 fin=128 viaje=4 | cinta ..x-............ modo=2 arranca=8" },
    { 3, "Agujero", "lo aspira todo", 4, 4, 0, "reversa ....x---........ tiempo=4 | estirar ........x------- vel=.1 grano=90 azar=.2 tono=-12 suave=.8 | romper ........x------- fuerza=20 modo=1 mezcla=.6 | cinta ............x--- frena=4 curva=.4 | hielo ........x---.... derretir=.7 mezcla=.6" },
    { 3, "Big Bang", "todo, todo el tiempo", 4, 8, 0, "repetir x--.....x---............x------- ini=32 fin=256 viaje=8 tono=12 vaiven=.8 | barajar ...x-.......x-----.............. min=64 max=16 baraja=1 reversa=.5 insiste=.6 | reversa .....x--..........x--........... tiempo=16 | cinta .....................x--........ frena=16 | estirar ..........................x----- vel=-.5 grano=14 tono=12 | anillo ...x-....x-....x-....x--........ frec=1200 modo=1 | triturar ........x---..........x--.x----- bits=3 frec=2500 | romper x--.........x-----......x------- fuerza=22 modo=2 mezcla=.7 | cortar ..................x-----........ paso=64 bars=1010" } };
    return l;
}
bool comet::readPreset (Scene& s, const char* text)
{
    bool ok = true; for (auto lane : juce::StringArray::fromTokens (U8 (text), "|", ""))
    {
        auto t = juce::StringArray::fromTokens (lane.trim(), " ", ""); int f = -1; for (int i = 0; i < kFx; ++i) if (t[0] == fxDefs()[(size_t) i].id) f = i; if (f < 0 || t[1].length() != s.steps()) return false;
        for (int k = 0; k < t[1].length(); ++k) s.pat[(size_t) f][(size_t) k] = t[1][k] == 'x' ? 1 : t[1][k] == '-' ? 2 : 0;
        for (int i = 2; i < t.size(); ++i) { const auto id = t[i].upToFirstOccurrenceOf ("=", false, false), v = t[i].fromFirstOccurrenceOf ("=", false, false); if (id == "bars") { for (int b = 0; b < kBars; ++b) s.bars[(size_t) b] = v[b % v.length()] == '1' ? 1.0f : 0.0f; if (! t.joinIntoString (" ").contains ("pasos=")) s.put (f, K2, (float) v.length()); continue; } bool hit = false; for (int k = 0; k < kVals && ! hit; ++k) if (hasKnob (f, k) && id == knobDef (f, k).id) { const float x = v.getFloatValue(); s.put (f, k, knobDef (f, k).unit == Unit::time ? -std::log2 (x) : x); hit = true; } ok = ok && hit; }
    }
    return ok;
}

//==== procesador ==============================================================
CometProcessor::CometProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true))
{
    for (auto& r : refs()) addParameter (LiveParam::make (program, r)); resetMap(); if (const auto f = settingsFolder().getChildFile ("midi.txt"); f.existsAsFile()) mapFromString (f.loadFileAsString()); applyPreset (0); past.clear();
}
void CometProcessor::refreshHost() { const auto n = (size_t) numParams(); if (sent.size() != n) { sent.assign (n, -1); for (size_t i = 0; i < n; ++i) sent[i] = value ((int) i); return; } for (size_t i = 0; i < n; ++i) if (const float v = value ((int) i); std::abs (v - sent[i]) > 1e-6f) { sent[i] = v; param ((int) i)->sendValueChangedMessageToListeners (v); } }

// El preset escribe A; de ahi salen B (variacion), C (otra frase) y D (se vuelve loco)
void CometProcessor::applyPreset (int i)
{
    if (i < 0 || i >= (int) presets().size()) return; remember(); const auto& q = presets()[(size_t) i]; Rng r; r.seed ((uint32_t) (i * 7919 + 3)); auto& s = program.scenes; for (auto& x : s) { x.reset(); x.beats = q.beats; x.div = q.div; x.swing = q.swing; x.seed = (uint32_t) (100 + i); }
    readPreset (s[0], q.text); auto uses = [] (Scene& x, int f) { for (int k = 0; k < x.steps(); ++k) if (x.cell (f, k)) return true; return false; }; for (int k = 1; k < 4; ++k) s[(size_t) k].copy (s[0]); Program some; for (int f = 0; f < kFx; ++f) some.on[(size_t) f] = uses (s[0], f);
    for (int f = 0; f < kFx; ++f) if (some.on[(size_t) f]) { comet::mutateFx (s[1], f, r); comet::mutateFx (s[2], f, r, 1.5f); } else randomFx (s[3], f, r); mutatePattern (s[1], some, r); mutatePattern (s[1], some, r); randomPattern (s[2], some, r); randomPattern (s[3], Program(), r); for (int k = 4; k < kScenes; ++k) s[(size_t) k].clearPattern();
    program.resetOrder(); program.solo = -1; for (auto& o : program.on) o = true; program.scene = 0; presetName = U8 (q.name);
}
void CometProcessor::randomize (What w) { remember(); auto r = dice(); auto& s = scene(); if (w != What::effects) randomPattern (s, program, r); if (w != What::pattern) for (int f = 0; f < kFx; ++f) if (program.on[(size_t) f]) randomFx (s, f, r); if (w == What::all) presetName = "Azar"; }
void CometProcessor::mutate (What w) { remember(); auto r = dice(); auto& s = scene(); if (w != What::effects) mutatePattern (s, program, r); if (w != What::pattern) for (int f = 0; f < kFx; ++f) if (program.on[(size_t) f]) comet::mutateFx (s, f, r); }
void CometProcessor::randomizeFx (int f) { remember(); auto r = dice(); randomFx (scene(), f, r); }
void CometProcessor::mutateFx (int f) { remember(); auto r = dice(); comet::mutateFx (scene(), f, r); }
void CometProcessor::clearPattern() { remember(); scene().clearPattern(); }
void CometProcessor::moveLane (int from, int to) { if (from == to) return; std::vector<int> o; for (auto& x : program.order) o.push_back (x); const int f = o[(size_t) from]; o.erase (o.begin() + from); o.insert (o.begin() + to, f); for (size_t i = 0; i < o.size(); ++i) program.order[i] = o[i]; }

//==== guardar =================================================================
std::unique_ptr<juce::XmlElement> CometProcessor::toXml() const
{
    auto x = std::make_unique<juce::XmlElement> ("cometa"); x->setAttribute ("version", 2); x->setAttribute ("preset", presetName); x->setAttribute ("escena", program.scene.load()); juce::StringArray o, on; for (int f = 0; f < kFx; ++f) { o.add (fxDefs()[(size_t) program.order[(size_t) f].load()].id); on.add (program.on[(size_t) f] ? "1" : "0"); } x->setAttribute ("orden", o.joinIntoString (" ")); x->setAttribute ("prendidos", on.joinIntoString (""));
    for (auto& s : program.scenes)
    {
        auto* e = x->createNewChildElement ("escena"); e->setAttribute ("tiempos", s.beats.load()); e->setAttribute ("division", s.div.load()); e->setAttribute ("swing", (double) s.swing.load()); e->setAttribute ("semilla", juce::String ((juce::int64) s.seed.load())); e->setAttribute ("varia", s.vary.load() ? 1 : 0); juce::StringArray b; for (auto& v : s.bars) b.add (juce::String (v.load(), 4)); e->setAttribute ("barras", b.joinIntoString (" "));
        for (int f = 0; f < kFx; ++f) { auto* q = e->createNewChildElement (fxDefs()[(size_t) f].id); juce::String p; for (int k = 0; k < kMaxSteps; ++k) p << juce::String (s.cell (f, k)); q->setAttribute ("p", p.trimCharactersAtEnd ("0")); juce::StringArray v; for (int k = 0; k < kVals; ++k) v.add (juce::String (s.v[(size_t) f][(size_t) k].load(), 6)); q->setAttribute ("v", v.joinIntoString (" ")); }
    }
    return x;
}
bool CometProcessor::fromXml (const juce::XmlElement& x)
{
    if (! x.hasTagName ("cometa") || x.getIntAttribute ("version") != 2) return false; auto num = [] (const juce::String& t, float d) { const float v = t.isEmpty() ? d : t.getFloatValue(); return std::isfinite (v) ? juce::jlimit (0.0f, 1.0f, v) : d; };
    program.resetOrder(); { std::vector<int> o; for (auto& t : juce::StringArray::fromTokens (x.getStringAttribute ("orden"), " ", "")) for (int f = 0; f < kFx; ++f) if (t == fxDefs()[(size_t) f].id && std::find (o.begin(), o.end(), f) == o.end()) o.push_back (f); if (o.size() == kFx) for (size_t i = 0; i < kFx; ++i) program.order[i] = o[i]; } const auto on = x.getStringAttribute ("prendidos"); for (int f = 0; f < kFx; ++f) program.on[(size_t) f] = f >= on.length() || on[f] != '0';
    size_t i = 0; for (auto* e : x.getChildWithTagNameIterator ("escena"))
    {
        if (i >= kScenes) break; auto& s = program.scenes[i++]; s.reset(); s.beats = juce::jlimit (1, 8, e->getIntAttribute ("tiempos", 4)); s.div = juce::jlimit (2, 8, e->getIntAttribute ("division", 4)); s.swing = juce::jlimit (0.0f, 0.75f, (float) e->getDoubleAttribute ("swing")); s.seed = (uint32_t) e->getStringAttribute ("semilla").getLargeIntValue(); s.vary = e->getBoolAttribute ("varia"); const auto b = juce::StringArray::fromTokens (e->getStringAttribute ("barras"), " ", ""); for (int k = 0; k < kBars; ++k) s.bars[(size_t) k] = num (b[k], 1);
        for (int f = 0; f < kFx; ++f) if (auto* q = e->getChildByName (fxDefs()[(size_t) f].id)) { const auto p = q->getStringAttribute ("p"); for (int k = 0; k < kMaxSteps; ++k) { const auto c = k < p.length() ? p[k] : (juce::juce_wchar) '0'; s.pat[(size_t) f][(size_t) k] = c == '1' ? 1 : c == '2' && s.cell (f, k - 1) ? 2 : 0; } const auto v = juce::StringArray::fromTokens (q->getStringAttribute ("v"), " ", ""); for (int k = 0; k < kVals; ++k) if (k < v.size()) s.v[(size_t) f][(size_t) k] = num (v[k], 0); }
    }
    program.scene = juce::jlimit (0, kScenes - 1, x.getIntAttribute ("escena")); presetName = x.getStringAttribute ("preset"); return true;
}
void CometProcessor::remember() { past.push_back (toXml()->toString()); if (past.size() > 40) past.erase (past.begin()); future.clear(); }
void CometProcessor::undo() { if (past.empty()) return; future.push_back (toXml()->toString()); if (auto x = juce::parseXML (past.back())) fromXml (*x); past.pop_back(); }
void CometProcessor::redo() { if (future.empty()) return; past.push_back (toXml()->toString()); if (auto x = juce::parseXML (future.back())) fromXml (*x); future.pop_back(); }
bool CometProcessor::saveUser (const juce::File& f) { f.getParentDirectory().createDirectory(); const auto was = presetName; presetName = f.getFileNameWithoutExtension(); if (toXml()->writeTo (f)) return true; presetName = was; return false; }
bool CometProcessor::loadUser (const juce::File& f) { auto x = juce::parseXML (f); if (x == nullptr) return false; remember(); if (! fromXml (*x)) { past.pop_back(); return false; } presetName = f.getFileNameWithoutExtension(); return true; }
void CometProcessor::getStateInformation (juce::MemoryBlock& out) { auto x = toXml(); x->setAttribute ("mezcla", (double) program.mix.load()); x->setAttribute ("volumen", (double) program.volume.load()); x->setAttribute ("nota", program.root.load()); x->setAttribute ("escala", program.scale.load()); x->setAttribute ("cc", mapToString()); x->setAttribute ("notas", notes.load()); x->setAttribute ("elegido", focus.load()); copyXmlToBinary (*x, out); }
void CometProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 8) return; auto x = getXmlFromBinary (data, size); if (x == nullptr || ! fromXml (*x)) return; program.mix = juce::jlimit (0.0f, 1.0f, (float) x->getDoubleAttribute ("mezcla", 1)); program.volume = juce::jlimit (0.0f, 1.0f, (float) x->getDoubleAttribute ("volumen", 0.7)); program.root = juce::jlimit (0, 11, x->getIntAttribute ("nota", 5)); program.scale = juce::jlimit (0, 3, x->getIntAttribute ("escala"));
    if (x->hasAttribute ("cc")) mapFromString (x->getStringAttribute ("cc")); notes = juce::jlimit (0, 2, x->getIntAttribute ("notas")); focus = juce::jlimit (0, kFx - 1, x->getIntAttribute ("elegido")); program.solo = -1; past.clear(); future.clear();
}

//==== MIDI ====================================================================
void CometProcessor::resetMap() { for (auto& c : ccMap) c = -1; for (int i = 0; i < 8; ++i) { ccMap[(size_t) (21 + i)] = kFocus + i; ccMap[(size_t) (70 + i)] = kFocus + i; } ccMap[7] = gVolume; }
static juce::String targetId (int t) { return t >= kFocus ? "elegido" + juce::String (t - kFocus) : t < gOn0 ? juce::String (t == gMix ? "mezcla" : t == gVolume ? "volumen" : t == gScene ? "escena" : t == gRoot ? "nota" : "escala") : t < gCount ? juce::String (fxDefs()[(size_t) (t - gOn0)].id) + ".on" : juce::String (fxDefs()[(size_t) refs()[(size_t) t].fx].id) + "." + (refs()[(size_t) t].k == Chance ? "prob" : knobDef (refs()[(size_t) t].fx, refs()[(size_t) t].k).id); }
juce::String CometProcessor::mapToString() const { juce::StringArray a; for (int c = 0; c < 128; ++c) if (const int t = ccMap[(size_t) c]; t >= 0) a.add (juce::String (c) + "=" + targetId (t)); return a.joinIntoString (" "); }
void CometProcessor::mapFromString (const juce::String& t) { for (auto& c : ccMap) c = -1; for (auto& tok : juce::StringArray::fromTokens (t, " \r\n", "")) { const int cc = tok.upToFirstOccurrenceOf ("=", false, false).getIntValue(); const auto id = tok.fromFirstOccurrenceOf ("=", false, false); if (! juce::isPositiveAndBelow (cc, 128) || id.isEmpty()) continue; for (int i = 0; i < 8; ++i) if (id == targetId (kFocus + i)) ccMap[(size_t) cc] = kFocus + i; for (int p = 0; p < numParams(); ++p) if (id == targetId (p)) ccMap[(size_t) cc] = p; } }
void CometProcessor::saveMapAsDefault() { settingsFolder().createDirectory(); settingsFolder().getChildFile ("midi.txt").replaceWithText (mapToString()); }
void CometProcessor::handle (const juce::MidiMessage& m)
{
    if (m.isNoteOnOrOff()) { const auto n = (size_t) m.getNoteNumber(); if (m.isNoteOn()) { ++midiCount; if (n % 12 < kScenes && notes > 0) { if (! held[n]) { held[n] = true; ++heldNotes; } setScene ((int) (n % 12)); if (notes == 2) { engine.setHold (true, true); engine.restartFromHere(); } } } else if (held[n]) { held[n] = false; --heldNotes; } }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { held.fill (false); heldNotes = 0; }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), val = m.getControllerValue(); if (cc >= 120) return; ++midiCount; if (const int want = learnTarget.load(); want >= 0 && ! used[(size_t) cc]) { forget (want); ccMap[(size_t) cc] = want; used[(size_t) cc] = true; learnTarget = -1; learned = want; }
        int p = ccMap[(size_t) cc]; if (p >= kFocus) { const int f = focus, k = focusSlots[p - kFocus]; p = hasKnob (f, k) ? paramFor (f, k) : -1; } if (p >= 0 && p < numParams()) param (p)->setValueNotifyingHost ((float) val / 127.0f);
    }
}

//==== audio ===================================================================
bool CometProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet(); const auto mono = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo(); return (in == mono || in == st) && (out == st || (out == mono && in == mono)); }
void CometProcessor::prepareToPlay (double sr, int block) { engine.prepare (sr); held.fill (false); heldNotes = 0; tl.assign ((size_t) std::max (block, 8192), 0); tr = tl; }
void CometProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels(); if (n == 0 || buf.getNumChannels() == 0) return;
    bool play = false; double ppq = 0, bpm = 120; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm(); b.hasValue() && *b > 1) bpm = *b; if (auto q = pos->getPpqPosition(); q.hasValue() && pos->getIsPlaying()) { play = true; ppq = *q; } }
    engine.setTransport (play, ppq, bpm); auto it = midi.cbegin(); int at = 0; if (ins == 0) buf.clear();
    while (at < n)
    {
        while (it != midi.cend() && (*it).samplePosition <= at) { handle ((*it).getMessage()); ++it; } engine.setHold (notes == 2, heldNotes > 0);
        int to = std::min (n, at + (int) tl.size()); if (it != midi.cend()) to = std::min (to, std::max (at + 1, (*it).samplePosition)); const float* a = buf.getReadPointer (0, at); const float* b = ins > 1 ? buf.getReadPointer (1, at) : a; engine.process (a, b, tl.data(), tr.data(), to - at);
        if (outs > 1) { buf.copyFrom (0, at, tl.data(), to - at); buf.copyFrom (1, at, tr.data(), to - at); } else for (int i = 0; i < to - at; ++i) buf.setSample (0, at + i, 0.5f * (tl[(size_t) i] + tr[(size_t) i])); at = to;
    }
    for (; it != midi.cend(); ++it) handle ((*it).getMessage()); for (int c = std::max (1, outs); c < buf.getNumChannels(); ++c) buf.clear (c, 0, n); midi.clear(); level = std::max (buf.getMagnitude (0, n), level.load() * 0.9f);
}
juce::AudioProcessorEditor* CometProcessor::createEditor() { return new CometEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CometProcessor(); }
