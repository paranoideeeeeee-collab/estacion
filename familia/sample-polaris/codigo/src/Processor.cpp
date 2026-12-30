#include "Processor.h"
#include "Editor.h"
using namespace spl; using PP = PolarisProcessor;
static const char* const ids[PP::kParams] = { "start", "attack", "release", "slide", "formant", "vibrato", "choir", "space", "natural", "poly" };
juce::String PP::valor (int p, float v)
{
    switch (p) { case Attack: case Release: case Slide: return v < 999.5f ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000, 1) + " s"; case Formant: { const int n = juce::roundToInt (v * 10); return n == 0 ? juce::String ("0") : (n > 0 ? "+" : U8 ("−")) + juce::String (std::abs (n) / 10.0, n % 10 ? 1 : 0); } case Choir: return juce::String (juce::roundToInt (v)); case Natural: return v > 0.5f ? "Classic" : "Natural"; case Poly: return v > 0.5f ? "Poly" : "Mono"; default: return juce::String (juce::roundToInt (v * 100)) + " %"; }
}
static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    using R = juce::NormalisableRange<float>; juce::AudioProcessorValueTreeState::ParameterLayout l; auto id = [] (int p) { return juce::ParameterID { ids[p], 1 }; }; auto pon = [&] (int p, const char* n, R r, float d) { l.add (std::make_unique<juce::AudioParameterFloat> (id (p), n, r, d, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return PP::valor (p, v); }))); };
    pon (PP::Start, "Start", R (0, 1), 0); pon (PP::Attack, "Attack", R (0, 3000, 0, 0.35f), 5); pon (PP::Release, "Release", R (5, 6000, 0, 0.35f), 200); pon (PP::Slide, "Slide", R (0, 1000, 0, 0.4f), 0); pon (PP::Formant, "Formant", R (-12, 12), 0); pon (PP::Vibrato, "Vibrato", R (0, 1), 0.2f); pon (PP::Choir, "Choir", R (1, 5, 1), 1); pon (PP::Space, "Space", R (0, 1), 0.2f); l.add (std::make_unique<juce::AudioParameterChoice> (id (PP::Natural), "Mode", juce::StringArray { "Natural", "Classic" }, 0)); l.add (std::make_unique<juce::AudioParameterChoice> (id (PP::Poly), "Voices", juce::StringArray { "Mono", "Poly" }, 1)); return l;
}
PP::PolarisProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "SAMPLEPOLARIS", crea())
{
    for (int i = 0; i < kParams; ++i) { crudo[(size_t) i] = apvts.getRawParameterValue (ids[i]); prm[(size_t) i] = apvts.getParameter (ids[i]); } for (auto& p : pantalla) p = 0; for (auto& p : pisadas) p = false; const auto t = juce::StringArray::fromTokens (ajustes().getChildFile ("midi.txt").loadFileAsString(), " ", ""); for (int i = 0; i < kCC; ++i) { cc[(size_t) i] = t.size() == kCC ? juce::jlimit (-1, 119, t[i].getIntValue()) : 21 + i; base[(size_t) i] = cc[(size_t) i].load(); directo[(size_t) i] = false; }
    oido.llega = [this] (int a, int b, int c) { deReaper (a, b, c); }; oido.cada = [this] { const int l = aprende, c = porPista; if (l < 0) porPista = -1; else if (c >= 0 && juce::Time::getMillisecondCounter() - porPistaMs > 300) { porPista = -1; if (sirve (c)) aprendio (l, c, false); } }; startTimerHz (20);
}

//==== el sonido ===============================================================
bool PP::esAudio (const juce::String& f) { return juce::File::createFileWithoutCheckingPath (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"); }
bool PP::lee (juce::AudioFormatReader& r, Sonido& s, bool& largo)
{
    if (r.sampleRate < 4000 || r.numChannels == 0) return false; largo = r.lengthInSamples > (juce::int64) (r.sampleRate * kSegundos); const int n = (int) std::min ((juce::int64) (r.sampleRate * kSegundos), r.lengthInSamples); if (n < 256) return false; juce::AudioBuffer<float> b (2, n); b.clear(); if (! r.read (&b, 0, n, 0, true, true)) return false; s.sr = r.sampleRate; float d = 0, pk = 0; for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { float& x = b.getWritePointer (c)[i]; if (! std::isfinite (x)) x = 0; pk = std::max (pk, std::abs (x)); if (c) d = std::max (d, std::abs (x - b.getSample (0, i))); } s.doble = r.numChannels > 1 && d > pk * 0.001f; s.l.assign (b.getReadPointer (0), b.getReadPointer (0) + n); if (s.doble) s.r.assign (b.getReadPointer (1), b.getReadPointer (1) + n); return pk > 1e-5f;
}
PuestaP PP::prepara (Sonido s, juce::String nombre, const juce::MemoryBlock* flac, float ganancia)
{
    auto p = std::make_shared<Puesta>(); p->nombre = std::move (nombre); p->m = Muestra::hace (std::move (s), flac != nullptr); if (p->m->vacio) return nullptr; p->raiz = p->m->nota; if (flac != nullptr) { p->flac = *flac; p->ganancia = ganancia; return p; }
    const auto& o = p->m->s; const int n = o.n(), cs = o.doble ? 2 : 1; float pk = 0; for (auto* v : { &o.l, &o.r }) for (auto x : *v) pk = std::max (pk, std::abs (x)); p->ganancia = pk > 1 ? pk * 1.0001f : 1.0f; auto* os = new juce::MemoryOutputStream (p->flac, false); std::unique_ptr<juce::AudioFormatWriter> w (juce::FlacAudioFormat().createWriterFor (os, o.sr, (unsigned) cs, 24, {}, 5)); if (w == nullptr) { delete os; return p; } juce::AudioBuffer<float> b (cs, 8192); for (int i = 0; i < n; i += 8192) { const int k = std::min (8192, n - i); for (int c = 0; c < cs; ++c) { b.copyFrom (c, 0, (c ? o.r : o.l).data() + i, k); b.applyGain (c, 0, k, 1 / p->ganancia); } w->writeFromAudioSampleBuffer (b, 0, k); } return p;
}
juce::String PP::carga (const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); Sonido s; bool largo = false; if (r == nullptr || ! lee (*r, s, largo)) return U8 ("No pude abrir ese audio"); auto p = prepara (std::move (s), f.getFileNameWithoutExtension(), nullptr, 1); if (p == nullptr) return U8 ("Ese audio está vacío"); recuerda(); instala (p); return largo ? U8 ("Usé los primeros 20 segundos") : juce::String();
}
void PP::instala (PuestaP p) { { const juce::ScopedLock l (datos); actual = p; if (p != nullptr) vivas.push_back (p); } if (p != nullptr) raizYa = p->raiz; { const juce::SpinLock::ScopedLockType l (puerta); std::swap (pasa, p); hayOtra = true; } ++version; }
bool PP::deshace() { if (atras.empty()) return false; const auto p = atras.back(); atras.pop_back(); instala (p); return true; }
void PP::ponRaiz (int n) { const juce::ScopedLock l (datos); if (actual == nullptr) return; auto q = std::make_shared<Puesta> (*actual); q->raiz = juce::jlimit (0, 127, n); vivas.push_back (q); actual = q; raizYa = q->raiz; ++version; }
void PP::timerCallback()
{
    { const juce::ScopedLock l (datos); vivas.erase (std::remove_if (vivas.begin(), vivas.end(), [] (const PuestaP& f) { return f.use_count() == 1; }), vivas.end()); } if (grab && (lleno || transporteParo.exchange (false))) { const bool l = lleno; paraGrabar(); if (l && aviso.isEmpty()) aviso = U8 ("Llegué a los 20 segundos"); }
}
//==== grabar lo que entra a la pista ==========================================
juce::String PP::graba() { if (juce::Time::getMillisecondCounter() - ultimoBloque.load() > 1000) return U8 ("No llega audio a esta pista"); cinta.setSize (2, (int) (ritmo * kSegundos), false, false, true); grabados = 0; lleno = false; transporteParo = false; corria = false; grab = true; ++version; return {}; }
void PP::paraGrabar()
{
    if (! grab.exchange (false)) return; ++version; const int n = std::min (grabados.load(), cinta.getNumSamples()); if (n < ritmo * 0.03) { aviso = U8 ("No sonó nada en la pista"); return; } Sonido s; s.sr = ritmo; float d = 0; for (int i = 0; i < n; ++i) d = std::max (d, std::abs (cinta.getSample (0, i) - cinta.getSample (1, i))); s.doble = d > 0.0005f; s.l.assign (cinta.getReadPointer (0), cinta.getReadPointer (0) + n); if (s.doble) s.r.assign (cinta.getReadPointer (1), cinta.getReadPointer (1) + n);
    int k = 1; if (const auto a = puesta(); a != nullptr && a->nombre.startsWith ("Toma ")) k = a->nombre.fromFirstOccurrenceOf ("Toma ", false, false).getIntValue() + 1; auto p = prepara (std::move (s), "Toma " + juce::String (k), nullptr, 1); if (p == nullptr) { aviso = U8 ("No sonó nada en la pista"); return; } recuerda(); instala (p);
}
float PP::picoGrabado (double a, double b) const { const int n = std::min (grabados.load(), cinta.getNumSamples()), i0 = juce::jlimit (0, n, (int) (a * ritmo)), i1 = juce::jlimit (0, n, (int) (b * ritmo)), paso = std::max (1, (i1 - i0) / 200); float m = 0; for (int i = i0; i < i1; i += paso) m = std::max (m, std::max (std::abs (cinta.getSample (0, i)), std::abs (cinta.getSample (1, i)))); return m; }

//==== MIDI Learn ==============================================================
void PP::aprendio (int l, int c, bool d) { for (int i = 0; i < kCC; ++i) if (cc[(size_t) i] == c) { cc[(size_t) i] = -1; if (! d) base[(size_t) i] = -1; } cc[(size_t) l] = c; directo[(size_t) l] = d; if (! d) base[(size_t) l] = c; aprende = -1; }
void PP::mueve (int c, float v, bool d) { for (int i = 0; i < kCC; ++i) if (cc[(size_t) i] == c && directo[(size_t) i] == d) param (i)->setValueNotifyingHost (v); }
void PP::deReaper (int a, int b, int c) { if ((a & 0xf0) != 0xb0 || ! sirve (b)) return; if (const int l = aprende; l >= 0) aprendio (l, b, true); mueve (b, (float) c / 127.0f, true); }
void PP::guardaCC() { juce::StringArray l; for (auto& c : base) l.add (juce::String (c.load())); ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (l.joinIntoString (" ")); }

//==== audio ===================================================================
bool PP::isBusesLayoutSupported (const BusesLayout& l) const { const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet(); return l.getMainOutputChannelSet() == s && (in == m || in == s || in.isDisabled()); }
void PP::prepareToPlay (double sr, int) { if (std::abs (sr - ritmo) > 0.5 && grab) grab = false; ritmo = sr; for (auto& p : pisadas) p = false; sostenida.fill (false); pedal = false; doblez = rueda = 0; motor.prepara (sr); }
void PP::suelta (int n) { if (pedal) { sostenida[(size_t) n] = true; return; } pisadas[(size_t) n] = false; motor.suelta (n); }
void PP::mensaje (const juce::MidiMessage& m)
{
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); sostenida[(size_t) n] = false; pisadas[(size_t) n] = true; motor.toca (n, m.getFloatVelocity()); } else if (m.isNoteOff()) suelta (m.getNoteNumber()); else if (m.isPitchWheel()) doblez = (float) (m.getPitchWheelValue() - 8192) / 8192 * 2; else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (auto& p : pisadas) p = false; sostenida.fill (false); if (m.isAllSoundOff()) motor.calla(); else motor.sueltaTodo(); }
    else if (m.isController())
    {
        const int c = m.getControllerNumber(); const float v = (float) m.getControllerValue() / 127; if (c == 1) { rueda = v; return; } if (c == 64) { const bool p = v >= 0.5f; if (pedal && ! p) for (int i = 0; i < 128; ++i) if (sostenida[(size_t) i]) { sostenida[(size_t) i] = false; pisadas[(size_t) i] = false; motor.suelta (i); } pedal = p; return; } if (! sirve (c)) return;
        if (const int l = aprende; l >= 0) { if (oido.vivo()) { if (porPista < 0) { porPistaMs = juce::Time::getMillisecondCounter(); porPista = c; } } else aprendio (l, c, false); } mueve (c, v, false);
    }
}
void PP::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0 || b.getNumChannels() < 2) return; ultimoBloque = juce::Time::getMillisecondCounter(); bool corre = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) corre = p->getIsPlaying(); const int ins = getTotalNumInputChannels(); if (ins == 1) b.copyFrom (1, 0, b, 0, 0, n); if (ins == 0) b.clear(); auto *L = b.getWritePointer (0), *R = b.getWritePointer (1); auto alto = [n] (const float* x) { const auto r = juce::FloatVectorOperations::findMinAndMax (x, n); return std::max (-r.getStart(), r.getEnd()); };
    if (grab) { if (corria && ! corre) transporteParo = true; corria = corre; const int g = grabados, k = std::min (n, cinta.getNumSamples() - g); if (g > 0 || std::max (alto (L), alto (R)) > 0.0008f) { if (k > 0) { cinta.copyFrom (0, g, L, k); cinta.copyFrom (1, g, R, k); grabados = g + k; } if (k < n) lleno = true; } }
    bool cambia = false; { const juce::SpinLock::ScopedTryLockType l (puerta); if (l.isLocked() && hayOtra) { cambia = true; if (! motor.suena()) { std::swap (enUso, pasa); hayOtra = false; cambia = false; motor.pon (enUso != nullptr ? enUso->m.get() : nullptr); } } }          // si algo suena, primero se apaga en este bloque y luego entra el nuevo
    if (enUso != nullptr && ! grab) { juce::FloatVectorOperations::clear (L, n); juce::FloatVectorOperations::clear (R, n); }
    Ajustes a; a.natural = dame (Natural) < 0.5f; a.poly = dame (Poly) > 0.5f; a.inicio = dame (Start); a.ataque = dame (Attack) * 0.001f; a.suelta = dame (Release) * 0.001f; a.desliza = dame (Slide) * 0.001f; a.formante = dame (Formant); a.vibrato = dame (Vibrato); a.coro = juce::roundToInt (dame (Choir)); a.espacio = dame (Space); a.raiz = raizYa; a.doblez = doblez; a.rueda = rueda; motor.ajusta (a);
    float tl[256], tr[256]; int van = 0; auto hasta = [&] (int t) { while (van < t) { const int m = std::min (256, t - van); motor.corre (tl, tr, m); if (cambia) for (int i = 0; i < m; ++i) { const float g = 1 - (float) (van + i) / (float) n; tl[i] *= g; tr[i] *= g; } juce::FloatVectorOperations::add (L + van, tl, m); juce::FloatVectorOperations::add (R + van, tr, m); van += m; } };
    if (hayTeclas.exchange (false)) for (int i = 0; i < 128; ++i) if (const int q = pantalla[(size_t) i].exchange (0); q == 1) { pisadas[(size_t) i] = true; motor.toca (i, 0.8f); } else if (q == 2) { pisadas[(size_t) i] = false; motor.suelta (i); }
    for (const auto e : midi) { hasta (juce::jlimit (0, n, e.samplePosition)); mensaje (e.getMessage()); a.doblez = doblez; a.rueda = rueda; motor.ajusta (a); } hasta (n); midi.clear(); if (cambia) motor.apaga(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
}
//==== guardar con el proyecto =================================================
void PP::getStateInformation (juce::MemoryBlock& o)
{
    auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); juce::StringArray l; bool hay = false; for (int i = 0; i < kCC; ++i) { hay = hay || directo[(size_t) i]; l.add (juce::String (cc[(size_t) i].load()) + (directo[(size_t) i] ? "d" : "p")); } if (hay) t.setProperty ("midi", l.joinIntoString (" "), nullptr); if (const auto p = puesta()) { t.setProperty ("nombre", p->nombre, nullptr); t.setProperty ("raiz", p->raiz, nullptr); t.setProperty ("ganancia", p->ganancia, nullptr); t.setProperty ("audio", p->flac, nullptr); } juce::MemoryOutputStream s (o, false); t.writeToStream (s);
}
void PP::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; PuestaP p; if (auto* mb = t["audio"].getBinaryData()) { std::unique_ptr<juce::AudioFormatReader> r (juce::FlacAudioFormat().createReaderFor (new juce::MemoryInputStream (*mb, true), true)); Sonido s; bool largo; if (r != nullptr && lee (*r, s, largo)) { const float g = juce::jlimit (1.0f, 1000.0f, (float) (double) t.getProperty ("ganancia", 1.0)); if (g > 1) for (auto* v : { &s.l, &s.r }) for (auto& x : *v) x *= g; if (auto q = prepara (std::move (s), t["nombre"].toString(), mb, g)) { auto c = std::make_shared<Puesta> (*q); c->raiz = juce::jlimit (0, 127, (int) t.getProperty ("raiz", q->raiz)); p = c; } } }
    if (p != nullptr || puesta() != nullptr) instala (p); atras.clear(); auto l = juce::StringArray::fromTokens (t["midi"].toString(), " ", ""); for (int i = 0; i < kCC; ++i) { directo[(size_t) i] = l.size() == kCC && l[i].endsWithChar ('d'); cc[(size_t) i] = directo[(size_t) i] ? juce::jlimit (-1, 119, l[i].getIntValue()) : l.size() == kCC && l[i].getIntValue() < 0 ? -1 : base[(size_t) i].load(); } for (auto* q : { "audio", "midi", "nombre", "raiz", "ganancia" }) t.removeProperty (q, nullptr); apvts.replaceState (t); ++version;
}
juce::AudioProcessorEditor* PP::createEditor() { return new PolarisEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PolarisProcessor(); }
