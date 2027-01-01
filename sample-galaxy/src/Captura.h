#pragma once
#include <atomic>
#include <functional>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

// Oye lo que suena en la compu, o el microfono, y lo entrega en pedacitos. Nada se guarda ni sale de aqui hasta que se le pica a Guardar.
namespace galaxia
{
class Captura : private juce::Thread
{
public:
    Captura() : juce::Thread ("Captura") {} ~Captura() override { para(); } enum Error { nada, sinAparato, sinPermiso, fallo };
    void empieza (bool microfono) { para(); mic = microfono; err = nada; { const juce::ScopedLock l (c); cola.setSize (2, 0); } startThread (juce::Thread::Priority::high); } void para() { signalThreadShouldExit(); stopThread (4000); vivo = false; } bool andando() const { return vivo.load(); } Error error() const { return (Error) err.load(); } double sr() const { return frec.load(); } int detalle() const { return hr.load(); }
    juce::AudioBuffer<float> recoge() { const juce::ScopedLock l (c); juce::AudioBuffer<float> r (std::move (cola)); cola = juce::AudioBuffer<float> (2, 0); return r; }
    void mete (const float* const* p, int ch, int n, double f) { frec = f; vivo = true; const juce::ScopedLock l (c); const int a = cola.getNumSamples(); if (a > (int) f * 8) return; cola.setSize (2, a + n, true, false, false); for (int k = 0; k < 2; ++k) { if (p) cola.copyFrom (k, a, p[std::min (k, ch - 1)], n); else cola.clear (k, a, n); } }          // tambien por aqui entran las pruebas
private:
    void run() override; juce::AudioBuffer<float> cola { 2, 0 }; juce::CriticalSection c; std::atomic<bool> mic { false }, vivo { false }; std::atomic<int> err { nada }, hr { 0 }; std::atomic<double> frec { 48000 };
};
}
