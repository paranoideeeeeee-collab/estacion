#include "Processor.h"
#include "Editor.h"
using namespace csl; using P = SolsticioProcessor;
static constexpr int kMelodia = 60;                                                 // desde este do: melodia. Abajo: acordes
const char* P::nombre (int k) { static const char* const n[kPerillas] = { "Slide", "Color", "Voicing", "Spread", "Tone", "Bass", "Space" }; return n[k]; }
juce::String P::valor (int k, float v)
{
    static const char* const co[5] = { "triad", "7th", "mood", "rich", "wild" }; static const char* const sp[4] = { "close", "open", "wide", "huge" }; const int i = juce::roundToInt (v);
    switch (k) { case Slide: return v < 1.5f ? juce::String ("off") : v < 999.5f ? juce::String (i) + " ms" : juce::String ("1 s"); case Color: return co[juce::jlimit (0, 4, i)]; case Voicing: return i == 0 ? juce::String ("smooth") : (i > 0 ? "+" : U8 ("\xe2\x88\x92")) + juce::String (std::abs (i)); case Spread: return sp[juce::jlimit (0, 3, i)]; case Tone: return v < 1000 ? juce::String (i) + " Hz" : juce::String (v / 1000, 1) + " k"; default: return i <= 0 ? juce::String ("off") : juce::String (i) + " %"; }
}
static const char* const kIds[P::kParams] = { "slide", "color", "voicing", "spread", "tone", "bass", "space", "mood", "key", "mode", "midiout", "sound", "harp" };
static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; juce::AudioProcessorValueTreeState::ParameterLayout l; auto pon = [&] (int k, R r, float d) { l.add (std::make_unique<F> (juce::ParameterID { kIds[k], 1 }, P::nombre (k), r, d, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([k] (float v, int) { return P::valor (k, v); }))); };
    R s (0, 1000); s.setSkewForCentre (180); R t (250, 9000, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); }, [] (float a, float b, float v) { return juce::jlimit (a, b, v); });
    pon (P::Slide, s, 90); pon (P::Color, R (0, 4, 1), 2); pon (P::Voicing, R (-5, 5, 1), 0); pon (P::Spread, R (0, 3, 1), 1); pon (P::Tone, t, 2700); pon (P::Bass, R (0, 100), 40); pon (P::Space, R (0, 100), 30);
    juce::StringArray m, n; for (auto* q : kNombres) m.add (q); for (int i = 0; i < 12; ++i) n.add (U8 (nota (i, i).c_str())); l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { kIds[P::Mood], 1 }, "Mood", m, 0)); l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { kIds[P::Key], 1 }, "Key", n, 0)); l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { kIds[P::Mode], 1 }, "Slide mode", juce::StringArray { "Bloom", "Glide" }, 0)); l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { kIds[P::MidiOut], 1 }, "MIDI out", false)); juce::StringArray q; for (auto& x : kSon) q.add (x.nombre); l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { kIds[P::Sound], 1 }, "Sound", q, 0)); l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { kIds[P::Harp], 1 }, "Harp", true)); return l;
}
P::SolsticioProcessor() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "CHORDSOLSTICE", crea())
{
    for (int i = 0; i < kParams; ++i) { crudo[(size_t) i] = apvts.getRawParameterValue (kIds[i]); prm[(size_t) i] = apvts.getParameter (kIds[i]); } cantada.fill (-1); midiInicial(); if (const auto t = juce::StringArray::fromTokens (ajustes().getChildFile ("midi.txt").loadFileAsString(), " ", ""); t.size() == kPerillas) for (int i = 0; i < kPerillas; ++i) cc[(size_t) i] = juce::jlimit (-1, 119, t[i].getIntValue());
}
void P::midiInicial() { for (int i = 0; i < kPerillas; ++i) cc[(size_t) i] = 21 + i; }
void P::guardaCC() { juce::StringArray l; for (auto& c : cc) l.add (juce::String (c.load())); ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (l.joinIntoString (" ")); }
bool P::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return l.getMainInputChannelSet().isDisabled() && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()); }
void P::prepareToPlay (double sr, int) { ritmo = sr; motor.prepara (sr); np = 0; modTeclas = 0; cuantos.fill (0); actual = regreso = -1; pedal = colgado = false; doblez = rueda = 0; notas = {}; hayNotas = false; cantada.fill (-1); afuera.fill (0); tiras.fill ({}); luego.fill ({}); muestra = 0; antesDedo = -1; grado = -1; mods = 0; }
juce::int64 P::huella() const { return entero (Color) + 10 * (entero (Voicing) + 9) + 200 * entero (Spread) + 1000 * entero (Mood) + 10000 * entero (Key) + (juce::int64) 1000000 * modsYa() + (soloMidi() && dame (Bass) >= 0.5f ? 100000000 : 0); }

//==== tocar ===================================================================
void P::avisa (const Suceso& s) { const unsigned h = cabeza.load (std::memory_order_relaxed); sucesos[h % 64] = s; cabeza.store (h + 1, std::memory_order_release); }
void P::recuerda (int n, int vel, int en) { const unsigned h = escrito.load (std::memory_order_relaxed); memoria[h % kMemoria] = { beat + en / ritmo * bpm.load() / 60, reloj + en / ritmo, (unsigned char) n, (unsigned char) vel, corre }; escrito.store (h + 1, std::memory_order_release); }
void P::manda (int n, float v, int en, juce::MidiBuffer& sal)                       // v = 0 apaga. Cuenta cuantas veces esta puesta cada nota, para no cortarla antes de tiempo
{
    n = juce::jlimit (0, 127, n); auto& c = afuera[(size_t) n]; const int vel = juce::jlimit (1, 127, juce::roundToInt (v * 127)); if (v > 0) { if (c > 0) { recuerda (n, 0, en); if (soloMidi()) sal.addEvent (juce::MidiMessage::noteOff (1, n), en); } ++c; recuerda (n, vel, en); if (soloMidi()) sal.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) vel), en); }
    else if (c > 0 && --c == 0) { recuerda (n, 0, en); if (soloMidi()) sal.addEvent (juce::MidiMessage::noteOff (1, n), en); }
}
void P::suena (bool suave, int en, juce::MidiBuffer& sal)
{
    if (actual < 0) return; const int m = modsYa(); const auto a = acordeDe (actual, m); const auto casa = acomoda (acordeDe (0, 0), nullptr, entero (Voicing), entero (Spread)); const auto n = acomoda (a, &casa, entero (Voicing), entero (Spread));          // cada uno queda cerca del primer acorde: se mueven poquito, y la misma tecla da siempre las mismas notas
    const bool glide = dame (Mode) > 0.5f, liga = hayNotas && (suave || glide), bajo = dame (Bass) >= 0.5f;
    if (hayNotas) { for (int i = 0; i < notas.n; ++i) { bool sigue = false; for (int j = 0; liga && j < n.n; ++j) sigue = sigue || n.v[(size_t) j] == notas.v[(size_t) i]; if (! sigue) manda (notas.v[(size_t) i], 0, en, sal); } if (bajoPuesto >= 0 && ! (liga && bajo && bajoPuesto == n.bajo)) { manda (bajoPuesto, 0, en, sal); bajoPuesto = -1; } }
    for (int j = 0; j < n.n; ++j) { bool ya = false; for (int i = 0; liga && i < notas.n; ++i) ya = ya || n.v[(size_t) j] == notas.v[(size_t) i]; if (! ya) manda (n.v[(size_t) j], fuerza, en, sal); } if (bajo && bajoPuesto < 0) { bajoPuesto = n.bajo; manda (n.bajo, fuerza, en, sal); }
    if (! soloMidi()) motor.acorde (n, fuerza, liga); notas = n; acorde = a; hayNotas = true; hue = huella(); grado = actual; mods = m; Suceso s; s.tipo = 1; s.n = n.n; s.v = n.v; s.bajo = n.bajo; s.raiz = a.raiz; s.grado = actual; s.mods = m; s.fuerza = fuerza; s.glide = liga; s.tau = dame (Slide) * 0.001f; s.a = a; avisa (s);
}
void P::calla (int en, juce::MidiBuffer& sal) { if (! hayNotas) return; for (int i = 0; i < notas.n; ++i) manda (notas.v[(size_t) i], 0, en, sal); if (bajoPuesto >= 0) manda (bajoPuesto, 0, en, sal); bajoPuesto = -1; hayNotas = false; actual = -1; colgado = false; motor.sueltaAcorde(); grado = -1; avisa ({}); }
void P::apaga (int en, juce::MidiBuffer& sal) { np = 0; modTeclas = 0; cuantos.fill (0); pedal = false; regreso = -1; calla (en, sal); for (int i = 0; i < 128; ++i) if (cantada[(size_t) i] >= 0) yaNo (i, en, sal); for (int i = 0; i < 128; ++i) while (afuera[(size_t) i] > 0) manda (i, 0, en, sal); luego.fill ({}); mods = modsYa(); }
void P::pisa (int g, float v, int en, juce::MidiBuffer& sal) { for (int i = 0; i < np; ++i) if (pila[(size_t) i] == g) { std::copy (pila.begin() + i + 1, pila.begin() + np, pila.begin() + i); --np; break; } if (np < 16) pila[(size_t) np++] = g; fuerza = v; actual = g; colgado = false; regreso = -1; suena (false, en, sal); }
void P::levanta (int g, int en, juce::MidiBuffer& sal)                              // manda la ultima que sigue pisada
{
    for (int i = 0; i < np; ++i) if (pila[(size_t) i] == g) { std::copy (pila.begin() + i + 1, pila.begin() + np, pila.begin() + i); --np; break; } if (g != actual) return; if (np > 0) { actual = pila[(size_t) np - 1]; suena (false, en, sal); } else if (pedal) colgado = true; else calla (en, sal);
}
void P::canta (int k, float v, int en, juce::MidiBuffer& sal) { if (cantada[(size_t) k] >= 0) yaNo (k, en, sal); const int n = melodia (hayNotas || notas.n > 0 ? acorde : acordeDe (0, 0), k); cantada[(size_t) k] = n; manda (n, v, en, sal); if (! soloMidi()) motor.canta (k, n, v); Suceso s; s.tipo = 2; s.n = 1; s.v[0] = n; s.fuerza = v; avisa (s); }
void P::yaNo (int k, int en, juce::MidiBuffer& sal) { if (const int n = std::exchange (cantada[(size_t) k], -1); n >= 0) { manda (n, 0, en, sal); motor.yaNo (k); } }
//==== el arpa =================================================================
void P::despues (int faltan, int que, float v) { for (auto& l : luego) if (l.faltan < 0) { l = { std::max (0, faltan), que, v }; return; } }
void P::pulsa (int i, float v, int en, juce::MidiBuffer& sal) { const int n = cuerda (notas.n > 0 ? acorde : acordeDe (0, 0), i); manda (n, v, en, sal); despues ((int) (ritmo * 0.35), 1000 + n, 0); if (! soloMidi()) motor.pulsa (n, v); Suceso s; s.tipo = 2; s.n = 1; s.v[0] = n; s.fuerza = v; avisa (s); ++rasgueos; }
// Tira: 0 pitch, 1 modulacion, 2 raton. Las tiras touch no brincan a donde pones el dedo: corren desde el centro (o desde donde estaban) y al soltar
// regresan igual. Por eso se espera a que el dedo caiga, y luego una aguja lo sigue cuerda por cuerda, sin amontonarse nunca. pos < 0: solto
void P::barre (int t, float pos, int en)
{
    auto& q = tiras[(size_t) t]; const auto ya = muestra + en; const auto ms = [this] (double x) { return (juce::int64) (ritmo * x * 0.001); };
    if (pos < 0) { if (q.estado == Tira::Cae) q.estado = ya - q.desde < ms (12) && q.nva > 1 ? Tira::Libre : Tira::Cae; if (q.estado == Tira::Sigue) { q.estado = Tira::Termina; if (q.frena < 0) { q.meta = q.dedo; float lejos = std::abs (q.pos - 0.5f) + 0.1f; for (int k = 0; t == 0 && k < q.nva; ++k) if (ya - q.va[(size_t) k].first < ms (32)) if (const float d = std::abs (q.va[(size_t) k].second - 0.5f); d > lejos) { lejos = d; q.meta = juce::jlimit (0, kCuerdas - 1, (int) (q.va[(size_t) k].second * kCuerdas)); } } } else if (q.estado == Tira::Cae) q.meta = -1; q.ultimo = ya; return; }
    const int i = juce::jlimit (0, kCuerdas - 1, (int) (pos * kCuerdas)); const bool cerca = std::abs (pos - q.pos) * kCuerdas < 2.0f; if (q.estado == Tira::Termina && cerca && ya - q.ultimo < ms (40)) q.estado = Tira::Sigue;          // paso por el centro sin levantar el dedo
    if (q.estado == Tira::Libre || q.estado == Tira::Termina || (t == 1 && q.estado == Tira::Sigue && ya - q.ultimo > ms (75))) { q.estado = Tira::Cae; q.desde = ya; q.nva = 0; q.meta = i; q.cero = t == 1 && pos <= 0; q.frena = -1; }
    if (q.nva == 40) { std::copy (q.va.begin() + 1, q.va.end(), q.va.begin()); --q.nva; } q.va[(size_t) q.nva++] = { ya, pos }; q.dedo = i; q.pos = pos; q.ultimo = ya; if (q.estado == Tira::Cae) { q.meta = i; q.cero = t == 1 && pos <= 0; }
}
void P::sigueTira (int t, int en, juce::MidiBuffer& sal)
{
    auto& q = tiras[(size_t) t]; const auto ya = muestra + en; const auto ms = [this] (double x) { return (juce::int64) (ritmo * x * 0.001); };
    if (q.estado == Tira::Cae)
    {
        if (! (t == 2 || ya - q.ultimo >= ms (9) || ya - q.desde >= ms (28))) return; q.frena = -1; q.turno = ya + ms (9); if (q.meta < 0) { pulsa (q.dedo, 0.62f, en, sal); q.estado = Tira::Libre; return; } q.estado = Tira::Sigue; if (q.cero) { q.aguja = -1; q.meta = 0; q.dedo = 0; q.turno = ya; q.cero = false; q.desde = -1; return; } q.aguja = q.dedo; pulsa (q.aguja, 0.62f, en, sal); return;
    }
    if (q.estado == Tira::Sigue)
    {
        if (q.aguja < 0 && q.dedo == 0) return; if (t == 0)                         // regresa al centro demasiado rapido para ser un dedo: se espera a ver si solto
        {
            float v = 0; for (int k = q.nva - 1; k >= 0; --k) if (ya - q.va[(size_t) k].first < ms (16)) v = std::max (v, std::abs (q.va[(size_t) k].second - 0.5f) - std::abs (q.pos - 0.5f)); if (v > 0.24f && std::abs (q.pos - 0.5f) < 0.49f) { if (q.frena < 0) { q.frena = ya; float lejos = 0; for (int k = 0; k < q.nva; ++k) if (ya - q.va[(size_t) k].first < ms (30)) if (const float d = std::abs (q.va[(size_t) k].second - 0.5f); d > lejos) { lejos = d; q.meta = juce::jlimit (0, kCuerdas - 1, (int) (q.va[(size_t) k].second * kCuerdas)); } } } else if (q.frena >= 0 && ya - q.frena > ms (22)) q.frena = -1;
            if (q.frena >= 0 && ya - q.frena > ms (45)) q.frena = -1;
        }
        if (q.frena < 0) { q.meta = q.dedo; if (t == 0) { float antes = q.pos; for (int k = q.nva - 1; k >= 0 && ya - q.va[(size_t) k].first < ms (19); --k) if (const float a = q.va[(size_t) k].second; (a - 0.5f) * (q.pos - 0.5f) >= 0 && std::abs (a - 0.5f) > std::abs (antes - 0.5f)) antes = a; q.meta = juce::jlimit (0, kCuerdas - 1, (int) (antes * kCuerdas)); } }          // hacia el centro va tantito atrasada, por si en realidad ya soltaste
    }
    if (q.estado == Tira::Libre) return; if (q.aguja == q.meta) { if (q.estado == Tira::Termina) q.estado = Tira::Libre; return; } if (ya < q.turno) return;
    const int falta = std::abs (q.meta - q.aguja); q.aguja += q.meta > q.aguja ? 1 : -1; q.turno = ya + ms (9); pulsa (q.aguja, juce::jlimit (0.5f, 0.85f, 0.52f + 0.06f * (float) falta), en, sal);
}
void P::mensaje (const juce::MidiMessage& m, int en, juce::MidiBuffer& sal)
{
    static constexpr int blanca[12] = { 0, -1, 1, -2, 2, 3, -3, 4, -4, 5, -5, 6 }; if (m.isNoteOn() || m.isNoteOff())
    {
        const int k = m.getNoteNumber(), q = blanca[k % 12]; const bool on = m.isNoteOn(); if (on) ++cuentaMidi; if (k >= kMelodia) { if (on) canta (k, m.getFloatVelocity(), en, sal); else yaNo (k, en, sal); return; } if (q >= 0) { if (on) pisa (q, m.getFloatVelocity(), en, sal); else levanta (q, en, sal); return; }
        const int i = -1 - q; cuantos[(size_t) i] = std::max (0, cuantos[(size_t) i] + (on ? 1 : -1)); const int antes = modTeclas; if (cuantos[(size_t) i] > 0) modTeclas |= 1 << i; else modTeclas &= ~(1 << i); if (modTeclas == antes) return; if (on) { regreso = -1; if (hayNotas) suena (true, en, sal); else mods = modsYa(); } else if (hayNotas) regreso = (int) (ritmo * 0.07); else mods = modsYa(); return;          // al soltarla espera un pelito: si tambien sueltas el acorde, no brinca de regreso
    }
    if (m.isPitchWheel() && arpa()) { ++cuentaMidi; const int v = m.getPitchWheelValue(); barre (0, v == 8192 ? -1.0f : (float) v / 16384.0f, en); return; } if (m.isPitchWheel()) { doblez = (float) (m.getPitchWheelValue() - 8192) / 8192 * 2; ++cuentaMidi; if (soloMidi()) sal.addEvent (juce::MidiMessage::pitchWheel (1, m.getPitchWheelValue()), en); return; } if (m.isAllNotesOff() || m.isAllSoundOff()) { apaga (en, sal); if (m.isAllSoundOff()) motor.calla(); return; }
    if (m.isController() && m.getControllerNumber() < 120)
    {
        const int k = m.getControllerNumber(), v = m.getControllerValue(); ++cuentaMidi; if (k == 64) { pedal = v >= 64; if (! pedal && colgado) calla (en, sal); return; } if (k == 1 && aprende < 0 && arpa()) { barre (1, (float) v / 128.0f, en); return; } if (k == 1 && aprende < 0) { rueda = (float) v / 127; if (soloMidi()) sal.addEvent (juce::MidiMessage::controllerEvent (1, 1, v), en); return; }
        if (const int d = aprende.exchange (-1); d >= 0) { for (auto& q : cc) if (q == k) q = -1; cc[(size_t) d] = k; } bool mio = false; for (int i = 0; i < kPerillas; ++i) if (cc[(size_t) i] == k) { mio = true; param (i)->setValueNotifyingHost ((float) v / 127.0f); } if (! mio && soloMidi()) sal.addEvent (juce::MidiMessage::controllerEvent (1, k, v), en); return;
    }
    if (soloMidi() && (m.isAftertouch() || m.isChannelPressure())) sal.addEvent (juce::MidiMessage::channelPressureChange (1, m.isChannelPressure() ? m.getChannelPressureValue() : m.getAfterTouchValue()), en);
}
void P::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); juce::MidiBuffer& sal = salida; sal.clear(); corre = false; if (auto* ph = getPlayHead()) if (const auto pos = ph->getPosition()) { if (const auto q = pos->getBpm(); q && *q > 5) bpm = *q; corre = pos->getIsPlaying(); if (const auto q = pos->getPpqPosition(); q && corre) beat = *q; }
    if (corta.exchange (false)) { apaga (0, sal); motor.calla(); } const bool sm = soloMidi(); if (sm != antesMidi) { antesMidi = sm; if (sm) { motor.sueltaAcorde(); for (int k = 0; k < 128; ++k) motor.yaNo (k); } else for (int k = 0; k < 128; ++k) if (afuera[(size_t) k] > 0) sal.addEvent (juce::MidiMessage::noteOff (1, k), 0); if (sm) { for (int k = 0; k < 128; ++k) if (afuera[(size_t) k] > 0) sal.addEvent (juce::MidiMessage::noteOn (1, k, (juce::uint8) 100), 0); } else if (hayNotas) motor.acorde (notas, fuerza, false); }
    if (const int r = raton.load(); r != puestoRaton) { if (puestoRaton >= 0) { const int v = puestoRaton; puestoRaton = r; if (r >= 0) pisa (r, 0.8f, 0, sal); levanta (v, 0, sal); } else { puestoRaton = r; pisa (r, 0.8f, 0, sal); } } if (! hayNotas) mods = modsYa(); if (const float d = dedo.load(); d != antesDedo) { antesDedo = d; barre (2, d, 0); } if (arpa()) doblez = rueda = 0;
    if (hayNotas && regreso < 0 && huella() != hue) suena (true, 0, sal);           // moviste una perilla o la tonalidad con el acorde puesto
    float* L = b.getNumChannels() > 0 ? b.getWritePointer (0) : nullptr; float* R = b.getNumChannels() > 1 ? b.getWritePointer (1) : nullptr; int at = 0; Ajustes a; a.desliza = dame (Slide) * 0.001f; a.tono = dame (Tone); a.bajo = dame (Bass) * 0.01f; a.bajo *= 0.4f + 1.5f * a.bajo; a.espacio = dame (Space) * 0.01f; a.glide = dame (Mode) > 0.5f; a.sonido = entero (Sound);
    auto va = [&] (int hasta) { while (hasta > at) { int c = hasta - at; if (regreso >= 0) c = std::min (c, regreso + 1); for (auto& l : luego) if (l.faltan >= 0) c = std::min (c, l.faltan + 1); for (auto& q : tiras) if (q.estado != Tira::Libre) c = std::min (c, 48); a.doblez = doblez; a.vibra = rueda; motor.ajusta (a); if (L != nullptr) motor.corre (L + at, R != nullptr ? R + at : nullptr, c); at += c; for (auto& l : luego) if (l.faltan >= 0 && (l.faltan -= c) < 0) { const auto x = l; l = {}; const int donde = std::min (at, n - 1); if (x.que >= 1000) manda (x.que - 1000, 0, donde, sal); else pulsa (x.que, x.v, donde, sal); } for (int t = 0; t < 3; ++t) if (tiras[(size_t) t].estado != Tira::Libre) sigueTira (t, std::min (at, n - 1), sal); if (regreso >= 0 && (regreso -= c) < 0) { regreso = -1; if (hayNotas) suena (true, std::min (at, n - 1), sal); } } }; a.doblez = doblez; a.vibra = rueda; motor.ajusta (a);
    for (const auto e : midi) { const int s = juce::jlimit (0, std::max (0, n - 1), e.samplePosition); va (s); motor.ajusta (a); mensaje (e.getMessage(), s, sal); } va (n); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n); midi.swapWith (sal); beat += n / ritmo * bpm.load() / 60; reloj += n / ritmo; muestra += n; float pk = nivel.load() * std::pow (0.05f, (float) (n / ritmo)); if (L != nullptr) for (int i = 0; i < n; i += 4) pk = std::max (pk, std::abs (L[i])); if (soloMidi() && hayNotas) pk = std::max (pk, 0.4f); nivel = pk;
}
//==== lo que tocaste, como MIDI ===============================================
juce::MidiFile P::loTocado() const                                                  // desde la ultima pausa larga. Si REAPER iba corriendo, conserva su lugar dentro del compas
{
    std::vector<Tecla> l; const unsigned h = escrito.load (std::memory_order_acquire); for (unsigned i = h > kMemoria - 64 ? h - (kMemoria - 64) : 0; i < h; ++i) l.push_back (memoria[i % kMemoria]); size_t de = 0; int puestas = 0; for (size_t i = 0; i < l.size(); ++i) { if (i > 0 && puestas <= 0 && (l[i].seg - l[i - 1].seg > 5 || l[i].corre != l[i - 1].corre || l[i].beat < l[i - 1].beat - 0.01)) { de = i; puestas = 0; } puestas = std::max (0, puestas + (l[i].vel > 0 ? 1 : -1)); }
    juce::MidiFile f; f.setTicksPerQuarterNote (960); juce::MidiMessageSequence s; const double q = bpm.load(); if (de < l.size()) { double cero = l[de].corre ? std::floor (l[de].beat / 4) * 4 : l[de].beat, mas = 0, antes = l[de].beat, fin = 0; std::array<int, 128> on {}; for (size_t i = de; i < l.size(); ++i) { if (l[i].beat < antes - 0.01) mas += antes - l[i].beat; antes = l[i].beat; const double t = std::max (0.0, l[i].beat + mas - cero) * 960; fin = std::max (fin, t); auto& c = on[l[i].nota]; if (l[i].vel > 0) { s.addEvent (juce::MidiMessage::noteOn (1, l[i].nota, l[i].vel), t); ++c; } else if (c > 0) { s.addEvent (juce::MidiMessage::noteOff (1, l[i].nota), t); --c; } } for (int k = 0; k < 128; ++k) while (on[(size_t) k]-- > 0) s.addEvent (juce::MidiMessage::noteOff (1, k), fin + 480); }
    juce::MidiMessageSequence t; t.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000 / q)), 0); f.addTrack (t); s.updateMatchedPairs(); f.addTrack (s); return f;
}
void P::getStateInformation (juce::MemoryBlock& o) { auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); juce::MemoryOutputStream s (o, false); t.writeToStream (s); }
void P::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (t.isValid() && t.hasType (apvts.state.getType())) apvts.replaceState (t); }
juce::AudioProcessorEditor* P::createEditor() { return new SolsticioEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SolsticioProcessor(); }
