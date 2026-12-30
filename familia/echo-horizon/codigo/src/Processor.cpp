#include "Processor.h"
#include "Editor.h"
using namespace eco;

const char* const eco::grupos[4] = { "Voz", "Sintes", "Ambientes", "Efecto" }; const float eco::notas[6] = { 0.25f, 0.5f, 0.75f, 1, 1.5f, 2 };
const std::vector<Espec>& eco::especs()
{
    static const std::vector<Espec> s { { "mezcla", "Dry / Wet", 0, 1, 0.35f, {} }, { "cola", "Cola", 0.3f, 12, 2.4f, {} }, { "brillo", "Brillo", 0, 1, 0.6f, {} }, { "coro", "Coro", 0, 1, 0.45f, {} }, { "eco", "Eco", 0, 1, 0.15f, {} }, { "octava", "Octava", 0, 1, 0.1f, {} }, { "sidechain", "Sidechain", 0, 1, 0.5f, {} }, { "volumen", "Volumen", 0, 1, 0.7f, {} },
        { "tipo", "Tipo", 0, 4, 0, { "Placa", "Estadio", U8 ("Sueño"), "Casete", "Infinito" } }, { "sidechainon", "Sidechain prendido", 0, 1, 1, {}, true }, { "otrapista", "Sidechain de otra pista", 0, 1, 0, {}, true }, { "regreso", "Sidechain regreso", 0, 2, 1, { U8 ("Rápido"), "Suave", "Lento" } }, { "notaeco", "Tiempo del eco", 0, 5, 2, { "1/16", "1/8", "1/8 con puntillo", "1/4", "1/4 con puntillo", "1/2" } }, { "soloreverb", "Solo la reverb", 0, 1, 0, {}, true }, { "florecer", "Florecer", 0, 1, 0, {}, true }, { "congelar", "Congelar", 0, 1, 0, {}, true } };
    return s;
}
juce::String eco::valor (int p, float v)
{
    const auto& e = especs()[(size_t) p]; if (p == Cola) return v < 9.95f ? juce::String (v, 1) + " s" : juce::String (juce::roundToInt (v)) + " s"; if (p == Mezcla) { const int q = juce::roundToInt (v * 100); return q == 0 ? juce::String ("dry") : juce::String (q) + " % wet"; } if (e.si) return v > 0.5f ? U8 ("Sí") : juce::String ("No"); if (! e.opciones.isEmpty()) return e.opciones[juce::jlimit (0, e.opciones.size() - 1, juce::roundToInt (v))]; return juce::String (juce::roundToInt (v * 100)) + " %";
}
const std::vector<Preset>& eco::presets()
{
    //                                                                                  tipo      mez   cola  bri   coro  eco   oct   lado  on reg nota
    static const std::vector<Preset> l {
    { 0, "Cuarto azul",      "cerquita, casi seca",                  PLACA,    0.22f, 1.2f, 0.52f, 0.30f, 0.00f, 0.00f, 0.30f, 1, 1, 2 },
    { 0, "Plata",            "placa clásica de pop",                 PLACA,    0.34f, 2.2f, 0.68f, 0.35f, 0.06f, 0.00f, 0.45f, 1, 1, 1 },
    { 0, "Neón rosa",        "synthpop de noche, brilla atrás",      ESTADIO,  0.42f, 2.8f, 0.72f, 0.70f, 0.22f, 0.12f, 0.55f, 1, 1, 2 },
    { 0, "Coro de espejos",  "ancha y con coro ochentero",           ESTADIO,  0.44f, 2.0f, 0.64f, 1.00f, 0.10f, 0.08f, 0.40f, 1, 1, 1 },
    { 0, "Susurro",          "aire sin tapar la letra",              PLACA,    0.30f, 1.8f, 0.86f, 0.45f, 0.00f, 0.14f, 0.72f, 1, 1, 2 },
    { 0, "Puente",           "soñadora, para la parte alta",         SUENO,    0.55f, 4.2f, 0.62f, 0.55f, 0.30f, 0.28f, 0.62f, 1, 1, 2 },
    { 0, "Confesión",        "tibia y grabada en cinta",             CASETE,   0.36f, 1.7f, 0.42f, 0.35f, 0.18f, 0.00f, 0.45f, 1, 1, 3 },
    { 0, "Última palabra",   "se queda atrás y contesta el eco",     PLACA,    0.42f, 2.4f, 0.58f, 0.40f, 0.70f, 0.06f, 0.88f, 1, 1, 3 },
    { 0, "Estribillo",       "grande, pero la voz va al frente",     ESTADIO,  0.48f, 3.4f, 0.70f, 0.60f, 0.16f, 0.20f, 0.78f, 1, 0, 1 },
    { 0, "Lejanía",          "la voz cantando desde el horizonte",   SUENO,    0.82f, 5.5f, 0.48f, 0.60f, 0.24f, 0.22f, 0.30f, 1, 2, 4 },
    { 1, "Medianoche",       "sinte con eco a tempo",                PLACA,    0.46f, 3.4f, 0.64f, 0.75f, 0.55f, 0.20f, 0.30f, 0, 1, 2 },
    { 1, "Ochentas",         "ancho, brillante y con coro",          ESTADIO,  0.44f, 2.4f, 0.78f, 0.95f, 0.12f, 0.10f, 0.40f, 0, 1, 1 },
    { 1, "Algodón",          "colchón suave para acordes",           SUENO,    0.58f, 5.0f, 0.46f, 0.80f, 0.00f, 0.26f, 0.35f, 0, 2, 2 },
    { 1, "Arpegio flotante", "cada nota deja su estela",             SUENO,    0.50f, 3.2f, 0.72f, 0.50f, 0.62f, 0.32f, 0.35f, 0, 1, 2 },
    { 1, "Cristal tibio",    "agudos que se quedan arriba",          SUENO,    0.48f, 3.8f, 0.92f, 0.45f, 0.18f, 0.55f, 0.40f, 0, 1, 2 },
    { 1, "Teclas viejas",    "piano eléctrico en cinta",             CASETE,   0.40f, 2.0f, 0.50f, 0.60f, 0.24f, 0.00f, 0.30f, 0, 1, 1 },
    { 1, "Lead dorado",      "abre un solo sin ensuciarlo",          PLACA,    0.36f, 2.6f, 0.74f, 0.45f, 0.46f, 0.08f, 0.60f, 1, 0, 2 },
    { 1, "Bajo el agua",     "oscuro y hondo",                       INFINITO, 0.62f, 4.8f, 0.14f, 0.90f, 0.10f, 0.00f, 0.30f, 0, 2, 3 },
    { 1, "Stab de club",     "corto y gordo, con hueco",             ESTADIO,  0.46f, 1.3f, 0.66f, 0.50f, 0.34f, 0.00f, 0.70f, 1, 0, 2 },
    { 1, "Brasa",            "cálido para bajos y pads",             CASETE,   0.42f, 3.0f, 0.34f, 0.70f, 0.00f, 0.10f, 0.30f, 0, 1, 1 },
    { 2, "Infinito",         "enorme, para sostener acordes",        INFINITO, 0.76f, 8.0f, 0.56f, 0.80f, 0.00f, 0.34f, 0.20f, 0, 2, 3 },
    { 2, "Amanecer",         "abre poco a poco hacia arriba",        SUENO,    0.72f, 7.0f, 0.70f, 0.60f, 0.12f, 0.70f, 0.30f, 0, 2, 4 },
    { 2, "Niebla",           "gris, suave, sin agudos",              INFINITO, 0.80f, 6.5f, 0.18f, 0.70f, 0.00f, 0.08f, 0.20f, 0, 2, 3 },
    { 2, "Mar adentro",      "se mece despacio",                     INFINITO, 0.68f, 6.0f, 0.44f, 1.00f, 0.20f, 0.18f, 0.30f, 0, 2, 5 },
    { 2, "Planetario",       "estrellitas sobre un fondo oscuro",    INFINITO, 0.70f, 9.0f, 0.40f, 0.50f, 0.26f, 0.80f, 0.20f, 0, 2, 2 },
    { 2, "Desierto",         "seco adelante, enorme atrás",          INFINITO, 0.44f, 9.5f, 0.50f, 0.40f, 0.30f, 0.12f, 0.66f, 1, 2, 4 },
    { 2, "Catedral",         "piedra alta y luz",                    ESTADIO,  0.62f, 6.2f, 0.60f, 0.30f, 0.00f, 0.16f, 0.20f, 0, 2, 3 },
    { 2, "Sueño lúcido",     "octavas y eco que se deshacen",        SUENO,    0.74f, 6.4f, 0.60f, 0.75f, 0.50f, 0.60f, 0.35f, 0, 2, 4 },
    { 2, "Película vieja",   "ambiente gastado de cinta",            CASETE,   0.74f, 6.0f, 0.46f, 0.85f, 0.14f, 0.20f, 0.20f, 0, 2, 4 },
    { 2, "Eterno",           "doce segundos de cola",                INFINITO, 0.84f, 12.f, 0.58f, 0.65f, 0.00f, 0.45f, 0.20f, 0, 2, 3 },
    { 3, "Bombeo",           "respira a tempo con el kick",          ESTADIO,  0.66f, 5.0f, 0.74f, 0.80f, 0.10f, 0.30f, 0.90f, 1, 0, 1 },
    { 3, "Eco perdido",      "más eco que reverb",                   CASETE,   0.50f, 1.0f, 0.52f, 0.40f, 1.00f, 0.00f, 0.55f, 1, 1, 4 },
    { 3, "Casete derretido", "la cinta ya no aguanta",               CASETE,   0.70f, 3.4f, 0.60f, 1.00f, 0.44f, 0.24f, 0.30f, 0, 1, 2 },
    { 3, "Vuelo",            "todo sube una octava",                 SUENO,    0.66f, 4.6f, 0.84f, 0.40f, 0.16f, 1.00f, 0.50f, 1, 1, 1 },
    { 3, "Fantasma",         "solo el rastro de la voz",             INFINITO, 0.94f, 3.6f, 0.38f, 0.90f, 0.20f, 0.30f, 0.20f, 0, 1, 2 },
    { 3, "Satélite",         "rebota rapidito y se va",              PLACA,    0.48f, 1.6f, 0.80f, 0.60f, 0.90f, 0.22f, 0.50f, 1, 0, 0 },
    { 3, "Marea",            "inunda cuando te callas",              INFINITO, 0.78f, 8.5f, 0.54f, 0.70f, 0.24f, 0.30f, 1.00f, 1, 2, 3 },
    { 3, "Túnel",            "oscuro, con eco que persigue",         ESTADIO,  0.64f, 3.2f, 0.10f, 0.50f, 0.72f, 0.00f, 0.40f, 1, 1, 1 },
    { 3, "Láser rosa",       "brillo al tope para subidas",          ESTADIO,  0.72f, 6.8f, 1.00f, 0.90f, 0.34f, 0.76f, 0.40f, 0, 1, 0 },
    { 3, "Caída libre",      "húmedo total, para cortes",            SUENO,    1.00f, 5.8f, 0.56f, 1.00f, 0.40f, 0.40f, 0.20f, 0, 2, 2 } };
    return l;
}
static juce::AudioProcessorValueTreeState::ParameterLayout losParametros()
{
    juce::AudioProcessorValueTreeState::ParameterLayout o; for (int p = 0; p < kParams; ++p) { const auto& e = especs()[(size_t) p]; const juce::ParameterID id { e.id, 1 }; if (e.si) o.add (std::make_unique<juce::AudioParameterBool> (id, e.nombre, e.def > 0.5f)); else if (! e.opciones.isEmpty()) o.add (std::make_unique<juce::AudioParameterChoice> (id, U8 (e.nombre), e.opciones, (int) e.def)); else { juce::NormalisableRange<float> r (e.lo, e.hi); if (p == Cola) r.setSkewForCentre (3); o.add (std::make_unique<juce::AudioParameterFloat> (id, U8 (e.nombre), r, e.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return valor (p, v); }).withValueFromStringFunction ([p] (const juce::String& t) { return t.getFloatValue() * (p == Cola ? 1.0f : 0.01f); }))); } } return o;
}
EchoProcessor::EchoProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withInput ("Sidechain", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "ECHOHORIZON", losParametros())
{
    for (int p = 0; p < kParams; ++p) { crudo[(size_t) p] = apvts.getRawParameterValue (especs()[(size_t) p].id); prm[(size_t) p] = apvts.getParameter (especs()[(size_t) p].id); } for (auto& l : llego) l = -1; midiInicial(); if (const auto f = ajustesDir().getChildFile ("midi.txt"); f.existsAsFile()) mapaDe (f.loadFileAsString()); aplica (1); startTimerHz (40);
}
//==== presets =================================================================
void EchoProcessor::aplica (int i) { const auto& q = presets()[(size_t) juce::jlimit (0, (int) presets().size() - 1, i)]; const float v[] = { q.mezcla, q.cola, q.brillo, q.coro, q.eco, q.octava, q.lado }; for (int p = 0; p < kPerillas; ++p) pon (p, v[p]); pon (TipoP, (float) q.tipo); pon (LadoOn, (float) q.ladoOn); pon (Regreso, (float) q.regreso); pon (NotaEco, (float) q.nota); presetNombre = U8 (q.nombre); }        // ni el volumen ni a quien escucha el sidechain se tocan
static const int guardables[] = { Mezcla, Cola, Brillo, Coro, Eco, OctavaP, Lado, TipoP, LadoOn, Regreso, NotaEco };
bool EchoProcessor::guarda (const juce::File& f) { juce::XmlElement x ("horizonte"); x.setAttribute ("version", 1); for (int p : guardables) x.setAttribute (especs()[(size_t) p].id, (double) dame (p)); f.getParentDirectory().createDirectory(); if (! x.writeTo (f)) return false; presetNombre = f.getFileNameWithoutExtension(); return true; }
bool EchoProcessor::abre (const juce::File& f) { auto x = juce::parseXML (f); if (x == nullptr || ! x->hasTagName ("horizonte")) return false; for (int p : guardables) { const auto& e = especs()[(size_t) p]; const auto v = (float) x->getDoubleAttribute (e.id, e.def); pon (p, std::isfinite (v) ? juce::jlimit (e.lo, e.hi, v) : e.def); } presetNombre = f.getFileNameWithoutExtension(); return true; }
void EchoProcessor::getStateInformation (juce::MemoryBlock& out) { auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); t.setProperty ("preset", presetNombre, nullptr); t.setProperty ("cc", mapaTexto(), nullptr); juce::MemoryOutputStream o (out, false); t.writeToStream (o); }
void EchoProcessor::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; presetNombre = t["preset"].toString(); if (t.hasProperty ("cc")) mapaDe (t["cc"].toString()); apvts.replaceState (t); }
//==== MIDI ====================================================================
static const char* const destinos[kDestinos] = { "mezcla", "cola", "brillo", "coro", "eco", "octava", "sidechain", "volumen", "florecer", "congelar", "sidechainon" };
int EchoProcessor::paramDe (int d) { return d < kPerillas ? d : d == dVolumen ? Volumen : d == dFlorecer ? FlorecerP : d == dCongelar ? CongelarP : LadoOn; }
void EchoProcessor::midiInicial() { for (auto& c : mapa) c = -1; for (int i = 0; i < kPerillas; ++i) { mapa[(size_t) (21 + i)] = i; mapa[(size_t) (70 + i)] = i; } mapa[7] = dVolumen; mapa[1] = Mezcla; mapa[64] = dFlorecer; }
juce::String EchoProcessor::mapaTexto() const { juce::StringArray l; for (int c = 0; c < 128; ++c) if (const int d = mapa[(size_t) c]; juce::isPositiveAndBelow (d, (int) kDestinos)) l.add (juce::String (c) + "=" + destinos[d]); return l.joinIntoString (" "); }
void EchoProcessor::mapaDe (const juce::String& t) { for (auto& c : mapa) c = -1; for (auto& q : juce::StringArray::fromTokens (t, " \r\n", "")) { const int c = q.upToFirstOccurrenceOf ("=", false, false).getIntValue(); const auto id = q.fromFirstOccurrenceOf ("=", false, false); if (juce::isPositiveAndBelow (c, 128)) for (int d = 0; d < kDestinos; ++d) if (id == destinos[d]) mapa[(size_t) c] = d; } }
void EchoProcessor::guardaMidi() { ajustesDir().createDirectory(); ajustesDir().getChildFile ("midi.txt").replaceWithText (mapaTexto()); }
void EchoProcessor::timerCallback() { for (int d = 0; d < kDestinos; ++d) if (const int v = llego[(size_t) d].exchange (-1); v >= 0) param (paramDe (d))->setValueNotifyingHost (d >= dFlorecer ? (v > 63 ? 1.0f : 0.0f) : (float) v / 127); }
//==== audio ===================================================================
bool EchoProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet(); if (! ((in == m || in == s) && (out == s || (out == m && in == m)))) return false; if (l.inputBuses.size() > 1) { const auto k = l.getChannelSet (true, 1); return k.isDisabled() || k == m || k == s; } return true; }
void EchoProcessor::prepareToPlay (double sr, int n) { motor.prepara (sr); const auto t = (size_t) std::max (n, 4096); a.assign (t, 0); b = a; k1 = a; k2 = a; }
void EchoProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (n == 0 || buf.getNumChannels() == 0) return; ultimoBloque = juce::Time::getMillisecondCounter(); if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) if (auto t = p->getBpm(); t.hasValue() && *t > 1) bpm = *t;
    for (const auto m : midi) { const auto x = m.getMessage(); if (! x.isController() || x.getControllerNumber() >= 120) continue; ++cuentaMidi; const int c = x.getControllerNumber(); if (const int d = aprende.load(); d >= 0 && ! usado[(size_t) c]) { olvida (d); mapa[(size_t) c] = d; usado[(size_t) c] = true; aprende = -1; aprendido = d; } if (const int d = mapa[(size_t) c]; juce::isPositiveAndBelow (d, (int) kDestinos)) llego[(size_t) d] = x.getControllerValue(); } midi.clear();
    Ajustes q; q.mezcla = dame (Mezcla); q.cola = dame (Cola); q.brillo = dame (Brillo); q.coro = dame (Coro); q.eco = dame (Eco); q.octava = dame (OctavaP); q.lado = dame (Lado); const float v = dame (Volumen); q.volumen = v * v * 2.0408163f; q.tipo = entero (TipoP); q.ladoOn = si (LadoOn); q.otraPista = si (OtraPista); q.regreso = entero (Regreso); q.notaEco = notas[(size_t) juce::jlimit (0, 5, entero (NotaEco))]; q.soloReverb = si (SoloReverb); q.florecer = si (FlorecerP); q.congelar = si (CongelarP); q.bpm = bpm;
    const int ins = getMainBusNumInputChannels(), outs = getMainBusNumOutputChannels(); auto* lado = getBus (true, 1); const int ck = lado != nullptr && lado->isEnabled() ? lado->getNumberOfChannels() : 0; const int k0 = ck > 0 ? getChannelIndexInProcessBlockBuffer (true, 1, 0) : 0; bool oye = false;
    for (int i = 0; i < n;) { const int m = std::min (n - i, (int) a.size()); const float *l = buf.getReadPointer (0, i), *r = ins > 1 ? buf.getReadPointer (1, i) : l; const float *kl = nullptr, *kr = nullptr; if (ck > 0 && k0 + ck <= buf.getNumChannels()) { std::copy_n (buf.getReadPointer (k0, i), m, k1.begin()); std::copy_n (buf.getReadPointer (k0 + (ck > 1 ? 1 : 0), i), m, k2.begin()); kl = k1.data(); kr = k2.data(); if (q.otraPista) oye = oye || juce::FloatVectorOperations::findMaximum (kl, m) > 1e-4f; } motor.corre (q, l, r, kl, kr, a.data(), b.data(), m); if (outs > 1) { buf.copyFrom (0, i, a.data(), m); buf.copyFrom (1, i, b.data(), m); } else for (int j = 0; j < m; ++j) buf.setSample (0, i + j, 0.5f * (a[(size_t) j] + b[(size_t) j])); i += m; } if (oye) hayOtra = true; for (int c = std::max (1, outs); c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
}
juce::AudioProcessorEditor* EchoProcessor::createEditor() { return new EchoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EchoProcessor(); }
