#include "Editor.h"
using namespace sdr;

const std::vector<Espec>& sdr::especs() { static const std::vector<Espec> s { { "pitch", "Pitch", -24, 24, 0, 1 }, { "formant", "Formant", -12, 12, 0, 1 }, { "attack", "Attack", 0, 250, 2, 0.4f }, { "release", "Release", 3, 1000, 30, 0.35f }, { "volumen", "Volumen", 0, 1, 0.7f, 1 }, { "thru", "Thru", 0, 1, 0, 1, true }, { "reverse", "Reverse", 0, 1, 0, 1, true }, { "loop", "Loop", 0, 1, 0, 1, true }, { "sync", "Sync BPM", 0, 1, 1, 1, true } }; return s; }
juce::String sdr::valor (int p, float v) { switch (p) { case Pitch: case Formant: { const int n = juce::roundToInt (v); return (n > 0 ? "+" : n < 0 ? U8 ("−") : juce::String()) + juce::String (std::abs (n)) + " st"; } case Attack: case Release: return juce::String (juce::roundToInt (v)) + " ms"; default: return juce::String (juce::roundToInt (v * 100)) + " %"; } }
static juce::AudioProcessorValueTreeState::ParameterLayout losParametros()
{
    juce::AudioProcessorValueTreeState::ParameterLayout o; for (int p = 0; p < kParams; ++p) { const auto& e = especs()[(size_t) p]; const juce::ParameterID id { e.id, 1 }; if (e.si) { o.add (std::make_unique<juce::AudioParameterBool> (id, e.nombre, e.def > 0.5f)); continue; } juce::NormalisableRange<float> r (e.lo, e.hi, p <= Formant ? 1.0f : 0.0f, e.curva); o.add (std::make_unique<juce::AudioParameterFloat> (id, U8 (e.nombre), r, e.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return valor (p, v); }))); } return o;
}
DriftProcessor::DriftProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), juce::Thread ("Slice Drift"), apvts (*this, nullptr, "SliceDrift", losParametros())
{
    for (int p = 0; p < kParams; ++p) { crudo[(size_t) p] = apvts.getRawParameterValue (especs()[(size_t) p].id); prm[(size_t) p] = apvts.getParameter (especs()[(size_t) p].id); } for (auto& l : llego) l = -1; for (auto& t : pantalla) t = 0; for (auto& t : pisadas) t = false; midiInicial(); if (const auto f = ajustesDir().getChildFile ("midi.txt"); f.existsAsFile()) mapaDe (f.loadFileAsString()); startThread (juce::Thread::Priority::low); startTimerHz (40);
}
DriftProcessor::~DriftProcessor() { stopTimer(); cancela = true; signalThreadShouldExit(); notify(); stopThread (10000); }

//==== leer audio ==============================================================
bool DriftProcessor::esAudio (const juce::String& f) { return juce::File::createFileWithoutCheckingPath (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"); }
double DriftProcessor::bpmDelNombre (const juce::String& n)                       // "loop 124bpm", "124_Fsm", "voz-98.5 BPM"
{
    const auto t = n.toLowerCase(); double solo = 0; int cuantos = 0; for (int i = 0; i < t.length();) { if (! juce::CharacterFunctions::isDigit (t[i])) { ++i; continue; } int j = i; while (juce::CharacterFunctions::isDigit (t[j]) || (t[j] == '.' && juce::CharacterFunctions::isDigit (t[j + 1]))) ++j; const double v = t.substring (i, j).getDoubleValue(); auto r = t.substring (j).trimCharactersAtStart (" _-"); if (v >= 40 && v <= 260) { if (r.startsWith ("bpm")) return v; const bool pegado = (i > 0 && juce::CharacterFunctions::isLetter (t[i - 1])) || juce::CharacterFunctions::isLetter (t[j]); if (! pegado && v >= 60 && v <= 200 && j - i >= 2) { solo = v; ++cuantos; } } i = j; } return cuantos == 1 && t.contains ("loop") ? solo : 0;
}
bool DriftProcessor::lee (juce::AudioFormatReader& r, Sonido& s)
{
    const int n = (int) std::min ((juce::int64) (r.sampleRate * 180), r.lengthInSamples); if (n < 64 || r.sampleRate < 4000 || r.numChannels == 0) return false; juce::AudioBuffer<float> b (2, n); b.clear(); if (! r.read (&b, 0, n, 0, true, true)) return false; if (r.numChannels < 2) b.copyFrom (1, 0, b, 0, 0, n); s.sr = r.sampleRate; s.l.assign (b.getReadPointer (0), b.getReadPointer (0) + n); s.r.assign (b.getReadPointer (1), b.getReadPointer (1) + n); for (auto* v : { &s.l, &s.r }) for (auto& x : *v) if (! std::isfinite (x)) x = 0; return true;
}
MuestraP DriftProcessor::prepara (Sonido s, juce::String nombre, const juce::MemoryBlock* flac) const
{
    auto m = std::make_shared<Muestra>(); m->original = std::move (s); m->nombre = std::move (nombre); auto& o = m->original; const int n = o.n(); m->picos.assign ((size_t) (n / 256 + 1), 0.0f); float pk = 0; for (int i = 0; i < n; ++i) { const float v = std::max (std::abs (o.l[(size_t) i]), std::abs (o.r[(size_t) i])); pk = std::max (pk, v); auto& q = m->picos[(size_t) (i / 256)]; q = std::max (q, v); }
    if (pk > 0) for (auto& q : m->picos) q /= pk; m->ganancia = pk > 1 ? pk * 1.0001f : 1.0f; if (flac != nullptr) m->flac = *flac; else { auto* os = new juce::MemoryOutputStream (m->flac, false); std::unique_ptr<juce::AudioFormatWriter> w (juce::FlacAudioFormat().createWriterFor (os, o.sr, 2, 24, {}, 5)); if (w == nullptr) delete os; else { juce::AudioBuffer<float> b (2, 8192); for (int i = 0; i < n; i += 8192) { const int k = std::min (8192, n - i); for (int c = 0; c < 2; ++c) { b.copyFrom (c, 0, (c ? o.r : o.l).data() + i, k); b.applyGain (c, 0, k, 1 / m->ganancia); } w->writeFromAudioSampleBuffer (b, 0, k); } } }
    m->analisis = Analisis (o); return m;
}
juce::String DriftProcessor::carga (const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); Sonido s; if (r == nullptr || ! lee (*r, s)) return U8 ("No pude abrir ese audio"); double b = r->metadataValues.getValue (juce::WavAudioFormat::acidTempo, "0").getDoubleValue(); if (b < 40 || b > 260) b = bpmDelNombre (f.getFileNameWithoutExtension()); const bool largo = r->lengthInSamples > (juce::int64) s.n(); recuerda(); auto m = prepara (std::move (s), f.getFileNameWithoutExtension(), nullptr); instala (m, nullptr, b > 0 ? b : bpmH.load()); if (largo) return U8 ("Es muy largo: cargué los primeros 3 minutos"); return b > 0 ? "Va a " + juce::String (b, 0) + " BPM" : "Lo puse a " + juce::String (bpmH.load(), 0) + U8 (" BPM, como tu proyecto. Clic derecho en Sync para cambiarlo");
}
void DriftProcessor::instala (MuestraP m, const Cortes* c, double bpm) { const juce::ScopedLock d (datos); const int n = vista.n > 0 ? vista.n : 24; actual = std::move (m); bpmS = juce::jlimit (30.0, 300.0, bpm); if (c != nullptr) vista = *c; else if (actual != nullptr) vista = actual->analisis.corta (n, parejo); else vista = {}; { const juce::SpinLock::ScopedLockType l (puerta); esOtra = true; debe = actual.get(); } publica(); }
void DriftProcessor::quita() { if (actual == nullptr) return; recuerda(); instala (nullptr, nullptr, bpmS); }
void DriftProcessor::publica() { const juce::ScopedLock d (datos); { const juce::SpinLock::ScopedLockType l (puerta); pasaC = vista; hayCortes = true; } ++version; }

//==== cortes ==================================================================
void DriftProcessor::recuerda() { atras.push_back ({ actual, vista, bpmS, parejo }); if (atras.size() > 80) atras.erase (atras.begin()); fotoDe = -1; }
bool DriftProcessor::deshace() { if (atras.empty()) return false; const auto f = atras.back(); atras.pop_back(); parejo = f.parejo; bpmS = f.bpm; fotoDe = -1; if (f.m != actual) instala (f.m, &f.c, f.bpm); else { vista = f.c; publica(); } return true; }
void DriftProcessor::ponCuantos (int n, bool guarda) { if (actual == nullptr) return; n = juce::jlimit (1, kMax, n); if (n == vista.n && ! vista.aMano) return; if (guarda) recuerda(); vista = actual->analisis.corta (n, parejo); publica(); }
void DriftProcessor::ponGrid (bool g) { if (g == parejo) return; if (actual != nullptr) recuerda(); parejo = g; if (actual != nullptr) { vista = actual->analisis.corta (std::max (1, vista.n), parejo); publica(); } else ++version; }
int DriftProcessor::agregaCorte (double t) { if (actual == nullptr || vista.n >= kMax) return -1; t = actual->analisis.cruce (t); const int i = vista.cual (t); if (t - vista.t[(size_t) i] < 0.01 || vista.t[(size_t) i + 1] - t < 0.01) return -1; recuerda(); for (int k = vista.n; k > i; --k) { vista.t[(size_t) k + 1] = vista.t[(size_t) k]; if (k < kMax) { vista.rev[(size_t) k] = vista.rev[(size_t) k - 1]; vista.rep[(size_t) k] = vista.rep[(size_t) k - 1]; } } vista.t[(size_t) i + 1] = t; ++vista.n; vista.aMano = true; publica(); return i + 1; }
void DriftProcessor::quitaCorte (int i) { if (i <= 0 || i >= vista.n) return; recuerda(); for (int k = i; k < vista.n; ++k) { vista.t[(size_t) k] = vista.t[(size_t) k + 1]; if (k + 1 < kMax) { vista.rev[(size_t) k] = vista.rev[(size_t) k + 1]; vista.rep[(size_t) k] = vista.rep[(size_t) k + 1]; } } --vista.n; vista.aMano = true; publica(); }
void DriftProcessor::mueveCorte (int i, double t, bool fin) { if (actual == nullptr || i <= 0 || i >= vista.n) return; if (fotoDe != i) { recuerda(); fotoDe = i; } if (fin) { t = actual->analisis.cruce (t); fotoDe = -1; } vista.t[(size_t) i] = juce::jlimit (vista.t[(size_t) i - 1] + 0.01, std::max (vista.t[(size_t) i - 1] + 0.01, vista.t[(size_t) i + 1] - 0.01), t); vista.aMano = true; publica(); }
void DriftProcessor::volteaCorte (int i, bool r) { if (! juce::isPositiveAndBelow (i, vista.n)) return; recuerda(); auto& v = r ? vista.rev[(size_t) i] : vista.rep[(size_t) i]; v = ! v; publica(); }
void DriftProcessor::ponBpm (double b) { bpmS = juce::jlimit (30.0, 300.0, b); ++version; }
double DriftProcessor::razonDe() const { if (! si (SyncP)) return 1; const double r = juce::jlimit (0.25, 4.0, bpmS / std::max (1.0, bpmH.load())); return std::abs (r - 1) < 0.0005 ? 1.0 : r; }
int DriftProcessor::exporta (const juce::File& d)
{
    FuenteP f; { const juce::ScopedLock l (candado); f = lista; } if (f == nullptr || actual == nullptr || ! d.createDirectory()) return 0; const double k = f->razon * f->s.sr; int hechos = 0; for (int i = 0; i < vista.n; ++i) { const int a = juce::jlimit (0, f->s.n(), (int) std::lround (vista.t[(size_t) i] * k)), b = juce::jlimit (a, f->s.n(), (int) std::lround (vista.t[(size_t) i + 1] * k)); if (b - a < 2) continue; const auto g = d.getChildFile (juce::File::createLegalFileName (actual->nombre) + " " + juce::String (i + 1).paddedLeft ('0', 2) + ".wav"); g.deleteFile(); auto* os = new juce::FileOutputStream (g); std::unique_ptr<juce::AudioFormatWriter> w (os->openedOk() ? juce::WavAudioFormat().createWriterFor (os, f->s.sr, 2, 24, {}, 0) : nullptr); if (w == nullptr) { delete os; return hechos; } const float* p[] = { f->s.l.data() + a, f->s.r.data() + a }; if (w->writeFromFloatArrays (p, 2, b - a)) ++hechos; } return hechos;
}

//==== cocina: pone el sample a la frecuencia, al tempo, al tono y al formante que tocan, sin estorbar al audio
DriftProcessor::Receta DriftProcessor::quiero() const { const juce::ScopedLock d (datos); Receta r; r.m = actual; r.rate = rate; r.razon = razonDe(); r.tono = std::round (dame (Pitch)); r.formante = std::round (dame (Formant)); return r; }
static void remuestrea (const Sonido& a, double hz, Sonido& o) { if (std::abs (a.sr - hz) < 0.5) { o = a; o.sr = hz; return; } const double k = a.sr / hz; const int n = std::max (1, (int) std::llround (a.n() / k)); o.sr = hz; for (int c = 0; c < 2; ++c) { const auto& x = c ? a.r : a.l; auto& y = c ? o.r : o.l; y.assign ((size_t) n, 0.0f); if (c && a.l == a.r) { y = o.l; break; } const double fc = std::min (1.0, 1 / k) * 0.98; const int L = (int) std::ceil (32 / fc); constexpr int Q = 512; std::vector<float> t ((size_t) (L * Q + 2)); for (int i = 0; i < (int) t.size(); ++i) { const double u = (double) i / Q, w = 0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * std::min (1.0, u / L)), z = juce::MathConstants<double>::pi * u * fc; t[(size_t) i] = (float) ((u < 1e-9 ? 1 : std::sin (z) / z) * w * w * fc); } const int N = (int) x.size(); for (int i = 0; i < n; ++i) { const double p = i * k; const int m = (int) std::floor (p); double s = 0, g = 0; for (int j = std::max (0, m - L + 1); j <= std::min (N - 1, m + L); ++j) { const double d = std::abs (p - j) * Q; const int e = (int) d; if (e >= L * Q) continue; const double f = d - e, h = t[(size_t) e] * (1 - f) + t[(size_t) e + 1] * f; s += h * x[(size_t) j]; g += h; } y[(size_t) i] = (float) (g > 0.5 ? s / g : s); } } }
void DriftProcessor::entrega (FuenteP f, const Muestra* de) { { const juce::ScopedLock l (candado); lista = f; if (f != nullptr) vivas.push_back (f); } const juce::SpinLock::ScopedLockType l (puerta); pasa = std::move (f); pasaDe = de; hayFuente = true; }
void DriftProcessor::run()
{
    MuestraP ultima;                                                               // mientras se cocina un sample nuevo, ya se puede tocar tal cual
    while (! threadShouldExit())
    {
        Receta q; { const juce::ScopedLock l (candado); q = pedida; } if (! pendiente || q == hecha) { pendiente = false; wait (-1); continue; } pendiente = false; trabajando = true; cancela = false; FuenteP f;
        if (q.m != nullptr) { if (enRateDe != q.m || enRateHz != q.rate) { remuestrea (q.m->original, q.rate, enRate); enRateDe = q.m; enRateHz = q.rate; } auto n = std::make_shared<Fuente>(); n->razon = q.razon; bool bien = true; const bool solo = q.razon == 1 && q.tono == 0 && q.formante == 0; if (! solo && q.m != ultima) { auto c = std::make_shared<Fuente>(); c->s = enRate; entrega (c, q.m.get()); } ultima = q.m; if (solo) n->s = enRate; else bien = estira (enRate, q.razon, q.tono, q.formante, n->s, cancela); if (! bien) { trabajando = false; continue; } f = n; }
        entrega (f, q.m.get()); { const juce::ScopedLock l (candado); hecha = q; } trabajando = false;
    }
}
void DriftProcessor::timerCallback()
{
    for (int d = 0; d < kDestinos; ++d) if (const int v = llego[(size_t) d].exchange (-1); v >= 0) param (d)->setValueNotifyingHost ((float) v / 127); const double t = juce::Time::getMillisecondCounterHiRes(); const auto q = quiero(); bool nueva = false; { const juce::ScopedLock l (candado); if (! (q == pedida)) { nueva = q.m != pedida.m || q.rate != pedida.rate; pedida = q; cambio = nueva ? 0 : t; cancela = true; } }
    if (cambio >= 0 && t - cambio > 90) { cambio = -1; bool falta; { const juce::ScopedLock l (candado); falta = ! (pedida == hecha); } if (falta) { pendiente = true; notify(); } } { const juce::ScopedLock l (candado); vivas.erase (std::remove_if (vivas.begin(), vivas.end(), [] (const FuenteP& f) { return f.use_count() == 1; }), vivas.end()); }
    if (grab && (lleno || transporteParo.exchange (false))) { const bool l = lleno; paraGrabar(); if (l) avisoPendiente = U8 ("Llegué al límite de 90 segundos"); }
}
//==== grabar ==================================================================
juce::String DriftProcessor::graba() { if (juce::Time::getMillisecondCounter() - ultimoBloque.load() > 1000) return U8 ("No llega audio a esta pista"); cinta.setSize (2, (int) (rate * kSegundos), false, false, true); grabados = 0; lleno = false; transporteParo = false; corria = false; grab = true; ++version; return {}; }
void DriftProcessor::paraGrabar()
{
    if (! grab.exchange (false)) return; const int n = std::min (grabados.load(), cinta.getNumSamples()); int fin = n; while (fin > 0 && std::abs (cinta.getSample (0, fin - 1)) < 0.0006f && std::abs (cinta.getSample (1, fin - 1)) < 0.0006f) --fin; fin = std::min (n, fin + (int) (rate * 0.05)); if (fin < rate * 0.08) { avisoPendiente = U8 ("No sonó nada en la pista"); ++version; return; }
    Sonido s; s.sr = rate; s.l.assign (cinta.getReadPointer (0), cinta.getReadPointer (0) + fin); s.r.assign (cinta.getReadPointer (1), cinta.getReadPointer (1) + fin); int k = 1; if (actual != nullptr && actual->nombre.startsWith ("Toma ")) k = actual->nombre.fromFirstOccurrenceOf ("Toma ", false, false).getIntValue() + 1; recuerda(); instala (prepara (std::move (s), "Toma " + juce::String (k), nullptr), nullptr, bpmH);
}
float DriftProcessor::picoGrabado (double a, double b) const { const int n = std::min (grabados.load(), cinta.getNumSamples()), i0 = juce::jlimit (0, n, (int) (a * rate)), i1 = juce::jlimit (0, n, (int) (b * rate)); const int paso = std::max (1, (i1 - i0) / 200); float m = 0; for (int i = i0; i < i1; i += paso) m = std::max (m, std::max (std::abs (cinta.getSample (0, i)), std::abs (cinta.getSample (1, i)))); return m; }

//==== guardar con el proyecto =================================================
void DriftProcessor::getStateInformation (juce::MemoryBlock& out)
{
    const juce::ScopedLock d (datos); auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); t.setProperty ("cc", mapaTexto(), nullptr); t.setProperty ("base", base.load(), nullptr); t.setProperty ("fuerza", fuerza.load(), nullptr); t.setProperty ("varios", varios.load(), nullptr); t.setProperty ("grid", parejo, nullptr); t.setProperty ("bpm", bpmS.load(), nullptr);
    if (actual != nullptr) { t.setProperty ("nombre", actual->nombre, nullptr); t.setProperty ("ganancia", actual->ganancia, nullptr); t.setProperty ("audio", actual->flac, nullptr); juce::StringArray c; for (int i = 0; i < vista.n; ++i) c.add (juce::String (vista.t[(size_t) i], 7) + (vista.rev[(size_t) i] ? "r" : "") + (vista.rep[(size_t) i] ? "l" : "")); t.setProperty ("cortes", c.joinIntoString (" "), nullptr); t.setProperty ("amano", vista.aMano, nullptr); } juce::MemoryOutputStream o (out, false); t.writeToStream (o);
}
void DriftProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; if (t.hasProperty ("cc")) mapaDe (t["cc"].toString()); base = juce::jlimit (0, 96, (int) t.getProperty ("base", 36)); fuerza = (bool) t.getProperty ("fuerza", false); varios = (bool) t.getProperty ("varios", false); parejo = (bool) t.getProperty ("grid", false); const double b = t.getProperty ("bpm", 120.0);
    if (auto* mb = t["audio"].getBinaryData())
    {
        std::unique_ptr<juce::AudioFormatReader> r (juce::FlacAudioFormat().createReaderFor (new juce::MemoryInputStream (*mb, true), true)); Sonido s; if (r != nullptr && lee (*r, s)) { const float g = juce::jlimit (1.0f, 1000.0f, (float) (double) t.getProperty ("ganancia", 1.0)); if (g > 1) for (auto* v : { &s.l, &s.r }) for (auto& x : *v) x *= g; const double dur = s.dura(); auto m = prepara (std::move (s), t["nombre"].toString(), mb); Cortes c; double antes = -1; for (auto& q : juce::StringArray::fromTokens (t["cortes"].toString(), " ", "")) { const double v = q.getDoubleValue(); if (c.n < kMax && v > antes && v < dur && (c.n > 0 || v == 0)) { c.t[(size_t) c.n] = v; c.rev[(size_t) c.n] = q.containsChar ('r'); c.rep[(size_t) c.n] = q.containsChar ('l'); ++c.n; antes = v; } } c.t[(size_t) c.n] = dur; c.aMano = (bool) t.getProperty ("amano", false); instala (m, c.n > 0 ? &c : nullptr, b); }
    }
    else { bpmS = juce::jlimit (30.0, 300.0, b); if (actual != nullptr) instala (nullptr, nullptr, b); } atras.clear(); for (auto* q : { "audio", "cc", "cortes", "nombre" }) t.removeProperty (q, nullptr); apvts.replaceState (t); ++version;
}
//==== MIDI ====================================================================
static const char* const destinos[kDestinos] = { "pitch", "formant", "attack", "release", "volumen" };
void DriftProcessor::midiInicial() { for (auto& c : mapa) c = -1; for (int i = 0; i < kPerillas; ++i) { mapa[(size_t) (21 + i)] = i; mapa[(size_t) (70 + i)] = i; } mapa[7] = dVolumen; }
juce::String DriftProcessor::mapaTexto() const { juce::StringArray l; for (int c = 0; c < 128; ++c) if (const int d = mapa[(size_t) c]; juce::isPositiveAndBelow (d, kDestinos)) l.add (juce::String (c) + "=" + destinos[d]); return l.joinIntoString (" "); }
void DriftProcessor::mapaDe (const juce::String& t) { for (auto& c : mapa) c = -1; for (auto& q : juce::StringArray::fromTokens (t, " \r\n", "")) { const int c = q.upToFirstOccurrenceOf ("=", false, false).getIntValue(); const auto id = q.fromFirstOccurrenceOf ("=", false, false); if (juce::isPositiveAndBelow (c, 128)) for (int d = 0; d < kDestinos; ++d) if (id == destinos[d]) mapa[(size_t) c] = d; } }
void DriftProcessor::guardaMidi() { ajustesDir().createDirectory(); ajustesDir().getChildFile ("midi.txt").replaceWithText (mapaTexto()); }
//==== audio ===================================================================
bool DriftProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet(); return out == s && (in == m || in == s || in.isDisabled()); }
void DriftProcessor::prepareToPlay (double sr, int n) { if (std::abs (sr - rate) > 0.5 && grab) grab = false; rate = sr; motor.prepara (sr); mudo.assign ((size_t) std::max (n, 4096), 0.0f); }
void DriftProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (n == 0 || buf.getNumChannels() < 2) return; ultimoBloque = juce::Time::getMillisecondCounter(); bool corre = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto t = p->getBpm(); t.hasValue() && *t > 1) bpmH = *t; corre = p->getIsPlaying(); }
    { const juce::SpinLock::ScopedTryLockType l (puerta); if (l.isLocked()) { if (hayFuente) { if (pasaDe == debe) { if (esOtra) { motor.otraMuestra(); esOtra = false; } motor.ponFuente (pasa); } hayFuente = false; } if (hayCortes && ! esOtra) { motor.cortes = pasaC; hayCortes = false; } } }
    const int ins = getTotalNumInputChannels(); if (ins == 1) buf.copyFrom (1, 0, buf, 0, 0, n); if (ins == 0) buf.clear(); auto *L = buf.getWritePointer (0), *R = buf.getWritePointer (1);
    if (grab) { if (corria && ! corre) transporteParo = true; corria = corre; int g = grabados; const int k = std::min (n, cinta.getNumSamples() - g); if (g > 0 || std::max (juce::FloatVectorOperations::findMaximum (L, n), -juce::FloatVectorOperations::findMinimum (L, n)) > 0.0008f || std::max (juce::FloatVectorOperations::findMaximum (R, n), -juce::FloatVectorOperations::findMinimum (R, n)) > 0.0008f) { if (k > 0) { cinta.copyFrom (0, g, L, k); cinta.copyFrom (1, g, R, k); grabados = g + k; } if (k < n) lleno = true; } }
    const float v = dame (Volumen), vol = v * v * 2.0408163f; const bool pasaEntrada = motor.cortes.n == 0 || grab;                                                           // con un sample puesto, la pista original se calla para que no suene doble
    if (! pasaEntrada) { juce::FloatVectorOperations::clear (L, n); juce::FloatVectorOperations::clear (R, n); } motor.aj.ataque = dame (Attack) * 0.001; motor.aj.suelta = dame (Release) * 0.001; motor.aj.thru = si (ThruP); motor.aj.reversa = si (ReverseP); motor.aj.repite = si (LoopP); motor.aj.varios = varios;
    for (int i = 0; i < kMax; ++i) if (const int q = pantalla[(size_t) i].exchange (0); q == 1) motor.toca (i, 1000 + i, 1); else if (q == 2) motor.suelta (1000 + i);
    int van = 0; auto hasta = [&] (int t) { if (t > van) { motor.corre (L + van, R + van, t - van); van = t; } }; const int b0 = base; for (const auto m : midi)
    {
        const auto x = m.getMessage(); hasta (juce::jlimit (0, n, m.samplePosition)); if (x.isNoteOn()) { ++cuentaMidi; pisadas[(size_t) x.getNoteNumber()] = true; motor.toca (x.getNoteNumber() - b0, x.getNoteNumber(), fuerza ? x.getFloatVelocity() * (0.4f + 0.6f * x.getFloatVelocity()) : 1.0f); } else if (x.isNoteOff()) { pisadas[(size_t) x.getNoteNumber()] = false; motor.suelta (x.getNoteNumber()); } else if (x.isAllNotesOff() || x.isAllSoundOff()) { for (auto& p : pisadas) p = false; motor.sueltaTodo(); }
        else if (x.isController() && x.getControllerNumber() < 120) { ++cuentaMidi; const int c = x.getControllerNumber(); if (const int d = aprende.load(); d >= 0 && ! usado[(size_t) c]) { olvida (d); mapa[(size_t) c] = d; usado[(size_t) c] = true; aprende = -1; aprendido = d; } if (const int d = mapa[(size_t) c]; juce::isPositiveAndBelow (d, kDestinos)) llego[(size_t) d] = x.getControllerValue(); }
    }
    hasta (n); midi.clear(); if (! pasaEntrada && vol != 1.0f) { if (std::abs (vol - 1) > 1e-4f) { juce::FloatVectorOperations::multiply (L, vol, n); juce::FloatVectorOperations::multiply (R, vol, n); } } for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n); motor.nivel = std::max (buf.getMagnitude (0, n), motor.nivel.load() * 0.9f);
}
juce::AudioProcessorEditor* DriftProcessor::createEditor() { return new DriftEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DriftProcessor(); }
