#pragma once
#include "Biblioteca.h"
#include "Tono.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <list>

// Lo que suena. Leer y cambiar de nota pasa en otro hilo; al de audio solo le llega el sonido ya listo.
namespace galaxia
{
struct Toma { juce::AudioBuffer<float> b; double sr = 44100; bool loop = false; juce::String ruta; int semis = 0; std::vector<float> forma; bool original = true; };
class Reproductor : public juce::AudioIODeviceCallback, private juce::Thread
{
public:
    explicit Reproductor (juce::AudioFormatManager& m) : juce::Thread ("Sonido"), formatos (m) { startThread(); }
    ~Reproductor() override { aparatos.removeAudioCallback (this); aparatos.closeAudioDevice(); signalThreadShouldExit(); notify(); stopThread (6000); }
    void abre (const juce::XmlElement* x) { aparatos.initialise (0, 2, x, true); aparatos.addAudioCallback (this); }
    void toca (const juce::String& ruta, bool loop, int semis, double desde = 0) { { const std::lock_guard<std::mutex> l (c); pide = { ruta, loop, semis, desde, true, {} }; hay = true; } sonara = true; notify(); }
    void tocaToma (std::shared_ptr<const Toma> t, double desde = 0) { if (! t || t->b.getNumSamples() < 1) return; { const std::lock_guard<std::mutex> l (c); pide = { t->ruta, t->loop, 0, desde, true, t }; hay = true; } sonara = true; notify(); }          // algo que todavia no es un archivo
    void para() { sonara = false; { const std::lock_guard<std::mutex> l (c); hay = false; } ++corte; } 
    bool suena() const { return sonara.load(); } float nivel() { return pico.exchange (0); } double lugar() const { return pos.load(); }          // 0 a 1
    std::shared_ptr<const Toma> actual() const { const std::lock_guard<std::mutex> l (c); return lista; }
    std::shared_ptr<const Toma> dame (const juce::String& ruta, bool loop, int semis)          // la que ya se oyo o una nueva
    {
        { const std::lock_guard<std::mutex> l (c); for (auto& t : memoria) if (t->ruta == ruta && t->semis == semis && t->loop == loop) return t; }
        std::unique_ptr<juce::AudioFormatReader> r (formatos.createReaderFor (juce::File (ruta))); if (! r || r->lengthInSamples < 1 || r->sampleRate < 1000) return {}; auto t = std::make_shared<Toma>(); const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (240 * r->sampleRate)); juce::AudioBuffer<float> b ((int) std::clamp (r->numChannels, 1u, 2u), n); if (! r->read (&b, 0, n, 0, true, b.getNumChannels() > 1)) return {};
        t->sr = r->sampleRate; t->ruta = ruta; t->loop = loop; t->semis = semis; t->b = cambiaNota (b, t->sr, semis, loop); const int m = t->b.getNumSamples(); t->forma.resize (240); float mx = 1e-6f; for (int i = 0; i < 240; ++i) { const int a = (int) ((juce::int64) m * i / 240), z = std::max (a + 1, (int) ((juce::int64) m * (i + 1) / 240)); t->forma[(size_t) i] = t->b.getMagnitude (a, std::min (z, m) - a); mx = std::max (mx, t->forma[(size_t) i]); } for (auto& f : t->forma) f /= mx;
        const std::lock_guard<std::mutex> l (c); memoria.push_front (t); size_t p = 0; for (auto i = memoria.begin(); i != memoria.end();) { p += (size_t) (*i)->b.getNumSamples() * (size_t) (*i)->b.getNumChannels() * 4; i = p > (size_t) 160 << 20 && i != memoria.begin() ? memoria.erase (i) : std::next (i); } return t;
    }
    juce::AudioDeviceManager aparatos; std::function<void()> onListo;                          // se llama desde el hilo del sonido
    void audioDeviceIOCallbackWithContext (const float* const*, int, float* const* out, int no, int n, const juce::AudioIODeviceCallbackContext&) override { for (int i = 0; i < no; ++i) if (out[i]) juce::FloatVectorOperations::clear (out[i], n); mezcla (out, no, n); }
    void audioDeviceAboutToStart (juce::AudioIODevice* d) override { salida = d->getCurrentSampleRate(); } void audioDeviceStopped() override {}
    void mezcla (float* const* out, int no, int n)
    {
        if (const juce::SpinLock::ScopedTryLockType l (cambio); l.isLocked() && nueva) { if (v[0].t) v[1] = v[0], v[1].fin = true; std::swap (vieja, v[0].t); v[0] = { std::move (nueva), nuevaPos, 0, false }; nueva = nullptr; corteVisto = nuevoCorte; }
        if (corteVisto != corte.load() && v[0].t) v[0].fin = true; float mx = 0; bool fin = false;
        for (auto& q : v) if (q.t)
        {
            const auto& t = *q.t; const int m = t.b.getNumSamples(), ch = t.b.getNumChannels(); const double paso = t.sr / salida; const float dg = 1.0f / (float) (salida * 0.006); auto lee = [&] (const float* x, double p) { const int i = (int) p; const float f = (float) (p - i); auto g = [&] (int k) { if (t.loop) k = (k % m + m) % m; return k >= 0 && k < m ? x[k] : 0.0f; }; const float a = g (i - 1), b = g (i), c_ = g (i + 1), d = g (i + 2); return ((((d - a) * 0.5f + (b - c_) * 1.5f) * f + (a - 2.5f * b + 2 * c_ - 0.5f * d)) * f + (c_ - a) * 0.5f) * f + b; };
            for (int i = 0; i < n; ++i) { q.g = std::clamp (q.g + (q.fin ? -dg : dg * 3), 0.0f, 1.0f); if (q.fin && q.g <= 0) { q.t = nullptr; break; } if (q.p >= m) { if (t.loop) q.p -= m; else { if (&q == &v[0] && ! q.fin) fin = true; q.t = nullptr; break; } } const float a = lee (t.b.getReadPointer (0), q.p) * q.g, b = ch > 1 ? lee (t.b.getReadPointer (1), q.p) * q.g : a; if (no == 1) { if (out[0]) out[0][i] += (a + b) * 0.5f; } else { if (out[0]) out[0][i] += a; if (out[1]) out[1][i] += b; } mx = std::max (mx, std::max (std::abs (a), std::abs (b))); q.p += paso; }
            if (&q == &v[0] && q.t) pos = q.p / m;
        }
        if (fin) { sonara = false; pos = 0; } for (int c_ = 0; c_ < std::min (no, 2); ++c_) if (out[c_]) for (int i = 0; i < n; ++i) { const float a = std::abs (out[c_][i]); if (a > 0.95f) out[c_][i] = std::copysign (0.95f + 0.05f * std::tanh ((a - 0.95f) / 0.05f), out[c_][i]); } float p = pico.load(); while (mx > p && ! pico.compare_exchange_weak (p, mx)) {}
    }
private:
    struct Pide { juce::String ruta; bool loop = false; int semis = 0; double desde = 0; bool si = false; std::shared_ptr<const Toma> directa; }; struct Voz { std::shared_ptr<const Toma> t; double p = 0; float g = 0; bool fin = false; };
    void run() override
    {
        while (! threadShouldExit()) { Pide q; int k; { const std::lock_guard<std::mutex> l (c); if (hay) { q = pide; hay = false; } k = corte.load(); } if (! q.si) { wait (-1); continue; } auto t = q.directa ? q.directa : dame (q.ruta, q.loop, q.semis); { const std::lock_guard<std::mutex> l (c); if (hay) continue; if (t) lista = t; } if (! t) { sonara = false; if (onListo) onListo(); continue; } { std::shared_ptr<const Toma> basura; { const juce::SpinLock::ScopedLockType l (cambio); basura = std::move (nueva); nueva = t; nuevaPos = q.desde * t->b.getNumSamples(); nuevoCorte = k; vieja = nullptr; } } if (corte.load() == k) sonara = true; if (onListo) onListo(); }
    }
    juce::AudioFormatManager& formatos; mutable std::mutex c; Pide pide; bool hay = false; std::shared_ptr<const Toma> lista; std::list<std::shared_ptr<const Toma>> memoria; juce::SpinLock cambio; std::shared_ptr<const Toma> nueva, vieja; double nuevaPos = 0; int nuevoCorte = 0, corteVisto = 0; Voz v[2]; std::atomic<int> corte { 0 }; std::atomic<bool> sonara { false }; std::atomic<float> pico { 0 }; std::atomic<double> pos { 0 }; double salida = 48000;
};
}
