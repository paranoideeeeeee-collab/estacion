#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"
#include "Reaper.h"
#define U8(s) juce::String::fromUTF8 (s)

namespace spl { struct Puesta { MuestraP m; juce::String nombre; juce::MemoryBlock flac; float ganancia = 1; int raiz = 60; }; using PuestaP = std::shared_ptr<const Puesta>; }

class PolarisProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    enum P { Start, Attack, Release, Slide, Formant, Vibrato, Choir, Space, Natural, Poly, kParams }; static constexpr int kPerillas = 8, kCC = 8, kSegundos = 20;
    PolarisProcessor(); ~PolarisProcessor() override { stopTimer(); } void prepareToPlay (double, int) override; void releaseResources() override {} void reset() override { motor.calla(); } bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Sample Polaris"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 6; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void toca (int p, float v) { auto* q = param (p); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } static juce::String valor (int p, float v);
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Sample Polaris"); }
    //==== el sonido (desde la ventana)
    spl::PuestaP puesta() const { const juce::ScopedLock l (datos); return actual; } juce::String carga (const juce::File&); void quita() { if (puesta() != nullptr) { recuerda(); instala (nullptr); } } bool deshace(); bool puedeDeshacer() const { return ! atras.empty(); } void ponRaiz (int); void detecta() { if (const auto p = puesta()) ponRaiz (p->m->nota); } std::atomic<int> version { 0 }; juce::String aviso; static bool esAudio (const juce::String&);
    juce::String graba(); void paraGrabar(); bool grabando() const { return grab; } double segundosGrabados() const { return grabados / std::max (1.0, ritmo.load()); } float picoGrabado (double a, double b) const;
    //==== teclas y MIDI
    void tecla (int n, bool baja) { pantalla[(size_t) juce::jlimit (0, 127, n)] = baja ? 1 : 2; hayTeclas = true; } std::array<std::atomic<bool>, 128> pisadas {};
    std::array<std::atomic<int>, kCC> cc {}; std::array<std::atomic<bool>, kCC> directo {}; std::atomic<int> aprende { -1 }; void guardaCC(); void quitaCC (int i) { cc[(size_t) i] = -1; base[(size_t) i] = -1; directo[(size_t) i] = false; guardaCC(); }
    firmament::Oido oido; juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &oido; } std::atomic<double> ritmo { 48000 }; std::atomic<juce::uint32> ultimoBloque { 0 }; spl::Motor motor; juce::AudioProcessorValueTreeState apvts;
private:
    void timerCallback() override; void instala (spl::PuestaP); void recuerda() { if (puesta() == nullptr) return; atras.push_back (puesta()); if (atras.size() > 12) atras.erase (atras.begin()); } static spl::PuestaP prepara (spl::Sonido, juce::String nombre, const juce::MemoryBlock* flac, float ganancia); static bool lee (juce::AudioFormatReader&, spl::Sonido&, bool& largo);
    std::array<std::atomic<int>, kCC> base {}; std::atomic<int> porPista { -1 }; std::atomic<juce::uint32> porPistaMs { 0 }; void aprendio (int lugar, int c, bool d); void mueve (int c, float v, bool d); void deReaper (int, int, int); static bool sirve (int c) { return c >= 0 && c < 120 && (c < 98 || c > 101) && c != 1 && c != 64; }
    void mensaje (const juce::MidiMessage&); void suelta (int n); std::array<std::atomic<int>, 128> pantalla {}; std::atomic<bool> hayTeclas { false }; std::array<bool, 128> sostenida {}; bool pedal = false; float doblez = 0, rueda = 0;
    std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {}; juce::CriticalSection datos; spl::PuestaP actual; std::vector<spl::PuestaP> atras, vivas; juce::SpinLock puerta; spl::PuestaP pasa; bool hayOtra = false; spl::PuestaP enUso; std::atomic<int> raizYa { 60 };
    juce::AudioBuffer<float> cinta; std::atomic<int> grabados { 0 }; std::atomic<bool> grab { false }, lleno { false }, transporteParo { false }; bool corria = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolarisProcessor)
};
