#include "Processor.h"
#include "Editor.h"
using namespace muq;
const juce::StringArray& QuasarProcessor::tipos (int e)
{
    static const juce::StringArray l[4] = { { "Off", "Choir", "Super", "Glass", "Wire", "Bow", "Ghost", "Giant", "Tiny", "Gloss" }, { "Off", "Tape", "Fuzz", "Clip", "Fold", "Crush", "Squash", "Codec", "Static", "Shred" }, { "Off", "Stutter", "Chop", "Wobble", "Flutter", "Tremor", "Scatter", "Reverse", "Pump", "Dive" }, { "Off", "Haze", "Wall", "Shimmer", "Bloom", "Echo", "Smear", "Wide", "Grains" } }; return l[(size_t) juce::jlimit (0, 3, e)];
}
const char* QuasarProcessor::cuenta (int e, int t)                                   // una linea por tipo, para el menu
{
    static const char* const l[4][10] = { { "Esta etapa no hace nada", "Lo vuelve garganta: vocales que se mueven", "Siete copias desafinadas, enorme", "Campanas y brillo de octavas", "Se modula a sí mismo: metal eléctrico", "Cuerdas: el color se queda flotando", "Granos al revés, misma nota", "Más grande y grave, misma nota", "Chiquito y nasal, misma nota", "Saca el detalle escondido, súper pulido" },
        { "Esta etapa no hace nada", "Cinta caliente y con ruidito", "Fuzz de guitarra shoegaze", "Recorte duro, agresivo", "Se dobla sobre sí mismo", "Pocos bits, consola vieja", "Aplasta y sube todo, muy pop", "Mp3 malísimo que se traba", "El mismo acorde, hecho de arena", "Cable que falla" },
        { "Esta etapa no hace nada", "Repite pedacitos a tempo", "Corta con un ritmo", "El filtro se abre y cierra", "Cinta que se tambalea", "Tiembla rapidísimo", "Revuelve lo que acaba de sonar", "Pedazos al revés", "Se agacha en cada tiempo", "Se cae como disco que frenan" }, { "Esta etapa no hace nada", "Neblina ancha", "Pared de reverb con fuzz", "Eco de octavas arriba", "Florece cuando dejas de tocar", "Repeticiones gastadas", "Se embarra, sin cola", "Se abre a los lados", "Nube de granos", "" } }; return l[(size_t) juce::jlimit (0, 3, e)][(size_t) juce::jlimit (0, 9, t)];
}
juce::String QuasarProcessor::valor (int p, float v) { if (p >= BodyT) return tipos (p - BodyT)[juce::roundToInt (v)]; if (p == Tone) { const int n = juce::roundToInt (std::abs (v) * 100); return n == 0 ? juce::String ("0") : (v < 0 ? "dark " : "bright ") + juce::String (n); } return juce::String (juce::roundToInt (v * 100)) + " %"; }
static const char* const ids[QuasarProcessor::kParams] = { "mutate", "bodyA", "breakA", "moveA", "airA", "keep", "tone", "mix", "bodyT", "breakT", "moveT", "airT" };
static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    using P = QuasarProcessor; static const char* const nom[P::kParams] = { "Mutate", "Body", "Break", "Move", "Air", "Keep", "Tone", "Mix", "Body type", "Break type", "Move type", "Air type" }; juce::AudioProcessorValueTreeState::ParameterLayout l; const float def[8] = { 0.85f, 0.70f, 0.55f, 0, 0.75f, 0.30f, -0.10f, 1 };
    for (int p = 0; p < P::kParams; ++p) { const juce::ParameterID id { ids[p], 1 }; if (p >= P::BodyT) { static const int d[4] = { Super, Fuzz, mOff, Wall }; l.add (std::make_unique<juce::AudioParameterChoice> (id, nom[p], P::tipos (p - P::BodyT), d[p - P::BodyT])); } else l.add (std::make_unique<juce::AudioParameterFloat> (id, nom[p], juce::NormalisableRange<float> (p == P::Tone ? -1.0f : 0.0f, 1), def[p], juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return P::valor (p, v); }))); } return l;
}
QuasarProcessor::QuasarProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "MUTANTQUASAR", crea())
{
    presetNombre = U8 ("Pared de sueños"); for (int i = 0; i < kParams; ++i) { crudo[(size_t) i] = apvts.getRawParameterValue (ids[i]); prm[(size_t) i] = apvts.getParameter (ids[i]); } const auto t = juce::StringArray::fromTokens (ajustes().getChildFile ("midi.txt").loadFileAsString(), " ", ""); for (int i = 0; i < kPerillas; ++i) cc[(size_t) i] = t.size() == kPerillas ? juce::jlimit (-1, 119, t[i].getIntValue()) : 21 + i;
}
void QuasarProcessor::guardaCC() { juce::StringArray l; for (auto& c : cc) l.add (juce::String (c.load())); ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (l.joinIntoString (" ")); }
bool QuasarProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto a = l.getMainInputChannelSet(), b = l.getMainOutputChannelSet(), m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); return (a == m || a == s) && (b == m || b == s) && ! (a == s && b == m); }
void QuasarProcessor::prepareToPlay (double sr, int) { ritmo = sr; motor.prepara (sr); }
void QuasarProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), en = getMainBusNumInputChannels(), sa = getMainBusNumOutputChannels(); if (n == 0 || b.getNumChannels() == 0) return; if (en == 1 && sa > 1 && b.getNumChannels() > 1) b.copyFrom (1, 0, b, 0, 0, n);
    for (const auto e : midi) { const auto m = e.getMessage(); if (! m.isController() || m.getControllerNumber() >= 120) continue; const int k = m.getControllerNumber(); if (const int d = aprende.exchange (-1); d >= 0) { for (auto& q : cc) if (q == k) q = -1; cc[(size_t) d] = k; } for (int i = 0; i < kPerillas; ++i) if (cc[(size_t) i] == k) param (i)->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f); } midi.clear();
    bool va = false; if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) { if (const auto t = p->getBpm(); t.hasValue() && *t > 5 && *t < 1000) bpm = *t; if (const auto q = p->getPpqPosition(); q.hasValue() && p->getIsPlaying() && std::isfinite (*q)) { va = true; pos = *q; } }
    Ajustes a; for (int e = 0; e < 4; ++e) { a.tipo[e] = entero (BodyT + e); a.cant[e] = dame (BodyA + e); } a.mutate = dame (Mutate); a.keep = dame (Keep); a.tone = dame (Tone); a.mix = dame (Mix); motor.ajustaA (a); float* x[2] = { b.getWritePointer (0), b.getWritePointer (std::min (1, b.getNumChannels() - 1)) }; motor.process (x, std::min (2, b.getNumChannels()), n, bpm, pos, va); pos += n / ritmo * bpm / 60; vpos = pos;
    unsigned h = cabeza.load (std::memory_order_relaxed); for (int i = 0; i < n; ++i) vista[(size_t) (h++ % (unsigned) kVista)].store (0.5f * (x[0][i] + x[1][i]), std::memory_order_relaxed); cabeza.store (h, std::memory_order_release); for (int c = std::max (2, sa); c < b.getNumChannels(); ++c) b.clear (c, 0, n);
}
//==== presets, deshacer y el dado =============================================
void QuasarProcessor::recuerda() { Foto f; for (int p = 0; p < kParams; ++p) f.v[(size_t) p] = dame (p); f.n = presetNombre; atras.push_back (f); if (atras.size() > 40) atras.erase (atras.begin()); }
bool QuasarProcessor::deshace() { if (atras.empty()) return false; const auto f = atras.back(); atras.pop_back(); for (int p = 0; p < kParams; ++p) if (std::abs (dame (p) - f.v[(size_t) p]) > 1e-6f) toca (p, f.v[(size_t) p]); presetNombre = f.n; return true; }
void QuasarProcessor::aplica (int i) { const auto& q = presets()[(size_t) juce::jlimit (0, (int) presets().size() - 1, i)]; recuerda(); for (int e = 0; e < 4; ++e) { toca (BodyT + e, (float) q.t[e]); toca (BodyA + e, q.c[e]); } toca (Mutate, q.mutate); toca (Keep, q.keep); toca (Tone, q.tone); presetNombre = U8 (q.nombre); }
bool QuasarProcessor::guarda (const juce::File& f) { juce::XmlElement x ("quasar"); x.setAttribute ("version", 1); for (int p = 0; p < kParams; ++p) x.setAttribute (ids[p], (double) dame (p)); f.getParentDirectory().createDirectory(); if (! x.writeTo (f)) return false; presetNombre = f.getFileNameWithoutExtension(); return true; }
bool QuasarProcessor::abre (const juce::File& f) { auto x = juce::parseXML (f); if (x == nullptr || ! x->hasTagName ("quasar")) return false; recuerda(); for (int p = 0; p < kParams; ++p) { const auto v = (float) x->getDoubleAttribute (ids[p], (double) dame (p)); if (std::isfinite (v)) { const auto& r = param (p)->getNormalisableRange(); toca (p, juce::jlimit (r.start, r.end, v)); } } presetNombre = f.getFileNameWithoutExtension(); return true; }
void QuasarProcessor::dado (int cual, juce::Random& r)                               // suerte con gusto. cual: una sola etapa, o -1 para todo
{
    recuerda(); auto u = [&] (float a, float b) { return a + (b - a) * r.nextFloat(); };
    for (int e = 0; e < 4; ++e) if (cual < 0 || cual == e) { static const float vacio[4] = { 0.08f, 0.15f, 0.30f, 0.18f }; const int n = tipos (e).size(); int t = 1 + r.nextInt (n - 1); if (cual >= 0 && t == entero (BodyT + e)) t = 1 + t % (n - 1); if (cual < 0 && r.nextFloat() < vacio[e]) t = 0; toca (BodyT + e, (float) t); static const float lo[4] = { 0.45f, 0.30f, 0.25f, 0.30f }, hi[4] = { 0.95f, 0.75f, 0.70f, 0.70f }; toca (BodyA + e, t == 0 ? 0.0f : u (lo[e], hi[e])); }
    if (cual < 0) { toca (Mutate, u (0.75f, 1)); toca (Keep, u (0.20f, 0.60f)); toca (Tone, r.nextFloat() < 0.5f ? 0.0f : u (-0.25f, 0.3f)); }
    static const char* const uno[] = { "Bicho", "Neón", "Humo", "Diente", "Plasma", "Chicle", "Fósil", "Ruido", "Cromo", "Moho", "Cuarzo", "Hueso", "Glitter", "Ácido" }; static const char* const dos[] = { "feliz", "lunar", "eléctrico", "en llamas", "perdido", "líquido", "sin sueño", "dulce", "al revés", "rabioso", "de goma", "invisible", "mutante", "celeste" }; presetNombre = U8 (uno[r.nextInt (14)]) + " " + U8 (dos[r.nextInt (14)]);
}
void QuasarProcessor::getStateInformation (juce::MemoryBlock& o) { auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); t.setProperty ("preset", presetNombre, nullptr); juce::MemoryOutputStream s (o, false); t.writeToStream (s); }
void QuasarProcessor::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; presetNombre = t["preset"].toString(); apvts.replaceState (t); atras.clear(); }
juce::AudioProcessorEditor* QuasarProcessor::createEditor() { return new QuasarEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new QuasarProcessor(); }
