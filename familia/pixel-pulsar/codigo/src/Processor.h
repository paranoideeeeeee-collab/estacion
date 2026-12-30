#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"
#define U8(s) juce::String::fromUTF8 (s)

class PulsarProcessor : public juce::AudioProcessor
{
public:
    // tres voces (dos pulsos y el ruido) con las mismas ocho perillas, y un boton cada una
    enum K { Width, Attack, Release, Sweep, Tune, Fine, Glide, Output, On, kPorVoz }; static constexpr int kCanales = pxp::kCanales, kPerillas = 8, kParams = kCanales * kPorVoz, kPagina = kCanales * kPerillas, kDestinos = kPagina + kPerillas;          // kPagina + i: la perilla i de la voz que se este viendo
    static int de (int voz, int k) { return voz * kPorVoz + k; } int destino (int d) const { return d < kPagina ? de (d / kPerillas, d % kPerillas) : de (viendo, d - kPagina); }
    PulsarProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} void reset() override { motor.calla(); } bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Chip Pulsar"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } bool prendida (int voz) const { return dame (de (voz, On)) > 0.5f; } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void toca (int p, float v) { auto* q = param (p); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } static juce::String valor (int voz, int k, float v); static const char* nombre (int voz, int k);
    void aplica (int preset); bool guarda (const juce::File&); bool abre (const juce::File&); void dado (juce::Random&); bool deshace(); bool puedeDeshacer() const { return ! atras.empty(); } void recuerda(); juce::String presetNombre; std::atomic<int> viendo { 0 }; juce::File misDocs() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Chip Pulsar"); }
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Pixel Pulsar"); } std::array<std::atomic<int>, kDestinos> cc {}; std::atomic<int> aprende { -1 }, cuentaMidi { 0 }; void guardaCC(); void midiInicial(); int ccDe (int voz, int k) const { const int a = cc[(size_t) (voz * kPerillas + k)]; return a >= 0 ? a : cc[(size_t) (kPagina + k)].load(); } void quitaCC (int voz, int k) { auto& a = cc[(size_t) (voz * kPerillas + k)]; if (a >= 0) a = -1; else cc[(size_t) (kPagina + k)] = -1; guardaCC(); }
    void tecla (int n, bool baja) { pantalla[(size_t) juce::jlimit (0, 127, n)] = baja ? 1 : 2; hayTeclas = true; } std::array<std::atomic<bool>, 128> pisadas {};
    static constexpr int kVista = 2048; std::array<std::atomic<float>, kVista> vista {}; std::atomic<unsigned> cabeza { 0 }; double ritmo = 48000; pxp::Motor motor; juce::AudioProcessorValueTreeState apvts;
private:
    void mensaje (const juce::MidiMessage&); void suena (int n, float v); void suelta (int n);
    struct Foto { std::array<float, kParams> v; juce::String n; }; std::vector<Foto> atras; std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {}; std::array<std::atomic<int>, 128> pantalla {}; std::atomic<bool> hayTeclas { false }; std::array<bool, 128> sostenida {}; bool pedal = false; float doblez = 0, rueda = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PulsarProcessor)
};
