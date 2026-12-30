#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace sdr
{
enum P { Pitch, Formant, Attack, Release, Volumen, ThruP, ReverseP, LoopP, SyncP, kParams }; constexpr int kPerillas = 4, dVolumen = 4, kDestinos = 5;          // las 4 primeras tienen perilla; con MIDI se mueven esas y el volumen
struct Espec { const char *id, *nombre; float lo, hi, def, curva; bool si = false; }; const std::vector<Espec>& especs(); juce::String valor (int p, float v);
struct Muestra { Sonido original; Analisis analisis; juce::String nombre; juce::MemoryBlock flac; float ganancia = 1; std::vector<float> picos; };       // picos: 256 muestras por casilla
using MuestraP = std::shared_ptr<const Muestra>;
}

class DriftProcessor : public juce::AudioProcessor, private juce::Timer, private juce::Thread
{
public:
    DriftProcessor(); ~DriftProcessor() override; void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Slice Drift"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    //==== el sample y sus cortes (todo esto desde la ventana)
    juce::String carga (const juce::File&); void quita(); sdr::MuestraP muestra() const { const juce::ScopedLock l (datos); return actual; } sdr::Cortes cortes() const { const juce::ScopedLock l (datos); return vista; } std::atomic<int> version { 0 }; bool ocupado() const { return trabajando || pendiente; }
    int cuantos() const { return vista.n; } void ponCuantos (int n, bool recuerda = true); bool grid() const { return parejo; } void ponGrid (bool); int agregaCorte (double seg); void quitaCorte (int i); void mueveCorte (int i, double seg, bool fin); void volteaCorte (int i, bool reversa);
    double bpmSample() const { return bpmS; } void ponBpm (double); double bpmHost() const { return bpmH; } double razonDe() const; bool deshace(); bool puedeDeshacer() const { return ! atras.empty(); } int exporta (const juce::File& carpeta);
    static bool esAudio (const juce::String& f); static double bpmDelNombre (const juce::String&);
    //==== grabar lo que entra a la pista
    juce::String graba(); void paraGrabar(); bool grabando() const { return grab; } double segundosGrabados() const { return grabados / std::max (1.0, rate.load()); } float picoGrabado (double a, double b) const; static constexpr int kSegundos = 90;
    //==== teclas
    void tecla (int corte, bool baja) { pantalla[(size_t) juce::jlimit (0, sdr::kMax - 1, corte)] = baja ? 1 : 2; } int primera() const { return base; } void ponPrimera (int n) { base = juce::jlimit (0, 96, n); ++version; } std::atomic<bool> fuerza { false }, varios { false }; std::array<std::atomic<bool>, 128> pisadas {};
    float dame (int p) const { return crudo[(size_t) p]->load(); } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void pon (int p, float v) { auto* q = param (p); q->setValueNotifyingHost (q->convertTo0to1 (v)); } bool si (int p) const { return dame (p) > 0.5f; }
    //==== MIDI
    std::atomic<int> aprende { -1 }, aprendido { -1 }, cuentaMidi { 0 }; std::array<std::atomic<int>, 128> mapa {}; std::array<std::atomic<bool>, 128> usado {}; int ccDe (int d) const { for (int c = 0; c < 128; ++c) if (mapa[(size_t) c] == d) return c; return -1; } void empiezaCC (int d, bool limpia = true) { if (limpia) for (auto& u : usado) u = false; aprendido = -1; aprende = d; } void olvida (int d) { for (auto& c : mapa) if (c == d) c = -1; } void midiInicial(); void guardaMidi();
    juce::File ajustesDir() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Slice Drift"); } juce::File misDocs() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Slice Drift"); }
    juce::AudioProcessorValueTreeState apvts; sdr::Motor motor; std::atomic<juce::uint32> ultimoBloque { 0 }; juce::String avisoPendiente;
private:
    struct Foto { sdr::MuestraP m; sdr::Cortes c; double bpm; bool parejo; }; struct Receta { sdr::MuestraP m; double rate = 0, razon = 1, tono = 0, formante = 0; bool operator== (const Receta& o) const { return m == o.m && rate == o.rate && std::abs (razon - o.razon) < 1e-5 && std::abs (tono - o.tono) < 1e-3 && std::abs (formante - o.formante) < 1e-3; } };
    void timerCallback() override; void run() override; void entrega (sdr::FuenteP, const sdr::Muestra*); Receta quiero() const; void instala (sdr::MuestraP, const sdr::Cortes*, double bpm); void publica(); void recuerda(); juce::String mapaTexto() const; void mapaDe (const juce::String&); sdr::MuestraP prepara (sdr::Sonido, juce::String nombre, const juce::MemoryBlock* flac) const; static bool lee (juce::AudioFormatReader&, sdr::Sonido&);
    std::array<std::atomic<float>*, sdr::kParams> crudo {}; std::array<juce::RangedAudioParameter*, sdr::kParams> prm {}; std::array<std::atomic<int>, sdr::kDestinos> llego {}; std::array<std::atomic<int>, sdr::kMax> pantalla {}; std::atomic<int> base { 36 };
    sdr::MuestraP actual; sdr::Cortes vista; bool parejo = false; std::vector<Foto> atras; double ultimaFoto = 0; int fotoDe = -1; std::atomic<double> bpmS { 120 }, bpmH { 120 }, rate { 48000 };
    juce::CriticalSection candado, datos; Receta pedida, hecha; std::atomic<bool> trabajando { false }, pendiente { false }, cancela { false }; double cambio = 0; sdr::FuenteP lista; std::vector<sdr::FuenteP> vivas; sdr::Sonido enRate; sdr::MuestraP enRateDe; double enRateHz = 0;
    juce::SpinLock puerta; sdr::FuenteP pasa; sdr::Cortes pasaC; const sdr::Muestra *pasaDe = nullptr, *debe = nullptr; bool hayFuente = false, hayCortes = false, esOtra = false; std::vector<float> mudo;
    juce::AudioBuffer<float> cinta; std::atomic<int> grabados { 0 }; std::atomic<bool> grab { false }, lleno { false }; bool corria = false; std::atomic<bool> transporteParo { false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DriftProcessor)
};
