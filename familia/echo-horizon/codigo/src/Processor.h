#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace eco
{
enum P { Mezcla, Cola, Brillo, Coro, Eco, OctavaP, Lado, Volumen, TipoP, LadoOn, OtraPista, Regreso, NotaEco, SoloReverb, FlorecerP, CongelarP, kParams }; constexpr int kPerillas = 7;          // las 7 primeras tienen perilla
enum Destino { dVolumen = kPerillas, dFlorecer, dCongelar, dLado, kDestinos };                                                                                                  // lo que se puede mover con MIDI
struct Espec { const char *id, *nombre; float lo, hi, def; juce::StringArray opciones; bool si = false; }; const std::vector<Espec>& especs(); juce::String valor (int p, float v);
struct Preset { int grupo; const char *nombre, *aire; int tipo; float mezcla, cola, brillo, coro, eco, octava, lado; int ladoOn, regreso, nota; }; const std::vector<Preset>& presets(); extern const char* const grupos[4]; extern const float notas[6];
}

class EchoProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    EchoProcessor(); ~EchoProcessor() override { stopTimer(); } void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Echo Horizon"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return dame (eco::CongelarP) > 0.5f ? 600.0 : 1 + dame (eco::Cola) * 1.6; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    void aplica (int preset); bool guarda (const juce::File&); bool abre (const juce::File&); juce::String presetNombre;
    float dame (int p) const { return crudo[(size_t) p]->load(); } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void pon (int p, float v) { auto* q = param (p); q->setValueNotifyingHost (q->convertTo0to1 (v)); } bool si (int p) const { return dame (p) > 0.5f; } int entero (int p) const { return juce::roundToInt (dame (p)); }
    //==== MIDI
    std::atomic<int> aprende { -1 }, aprendido { -1 }, cuentaMidi { 0 }; std::array<std::atomic<int>, 128> mapa {}; std::array<std::atomic<bool>, 128> usado {}; int ccDe (int d) const { for (int c = 0; c < 128; ++c) if (mapa[(size_t) c] == d) return c; return -1; } void empiezaCC (int d, bool limpia = true) { if (limpia) for (auto& u : usado) u = false; aprendido = -1; aprende = d; } void olvida (int d) { for (auto& c : mapa) if (c == d) c = -1; } void midiInicial(); void guardaMidi(); static int paramDe (int destino);
    juce::File ajustesDir() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Echo Horizon"); } juce::File misDocs() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Echo Horizon"); }
    juce::AudioProcessorValueTreeState apvts; eco::Motor motor; std::atomic<bool> hayOtra { false }; std::atomic<juce::uint32> ultimoBloque { 0 };
private:
    void timerCallback() override; juce::String mapaTexto() const; void mapaDe (const juce::String&); std::array<std::atomic<float>*, eco::kParams> crudo {}; std::array<juce::RangedAudioParameter*, eco::kParams> prm {}; std::array<std::atomic<int>, eco::kDestinos> llego {}; std::vector<float> a, b, k1, k2; double bpm = 120;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoProcessor)
};
