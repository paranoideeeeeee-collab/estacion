#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"
#include "Presets.h"
#include "Reaper.h"
#define U8(s) juce::String::fromUTF8 (s)

class EchoProcessor : public juce::AudioProcessor
{
public:
    // seis perillas de la reverb, seis del delay, Duck y el volumen. Time apunta a la figura o a los milisegundos
    enum P { RMix, Size, Decay, Pre, RTone, RWarm, DMix, Time, Feed, DTone, DWarm, Width, Duck, Volume, Ms, Sync, ROn, DOn, WetOnly, Other, kParams }; static constexpr int kPerillas = 13, kCC = 14;
    EchoProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Echo Horizon"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 1 + (si (ROn) ? dame (Decay) * 1.3 : 0) + (si (DOn) ? 1 + 12 * dame (Feed) : 0); }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } int entero (int p) const { return juce::roundToInt (dame (p)); } bool si (int p) const { return dame (p) > 0.5f; } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void toca (int p, float v) { auto* q = param (p); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } int detras (int p) const { return p == Time && ! si (Sync) ? (int) Ms : p; } static juce::String valor (int p, float v); static const char* nombre (int p); double segundos() const;
    void aplica (int preset); bool guarda (const juce::File&); bool abre (const juce::File&); juce::String presetNombre; juce::File misDocs() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Echo Horizon"); } juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Echo Horizon"); }
    // MIDI: cada lugar guarda su CC. "directo" es lo que se aprendio oyendo a REAPER: vale solo para este plugin y viaja en el proyecto. Lo demas llega por la pista y vale para todos
    std::array<std::atomic<int>, kCC> cc {}; std::array<std::atomic<bool>, kCC> directo {}; std::atomic<int> aprende { -1 }; void guardaCC(); void quitaCC (int i) { cc[(size_t) i] = -1; base[(size_t) i] = -1; directo[(size_t) i] = false; guardaCC(); }
    firmament::Oido oido; juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &oido; } juce::AudioProcessorValueTreeState apvts; eco::Motor motor; std::atomic<bool> hayOtra { false }; std::atomic<juce::uint32> ultimoBloque { 0 }; std::atomic<double> bpm { 120 };
private:
    std::array<std::atomic<int>, kCC> base {}; std::atomic<int> porPista { -1 }; std::atomic<juce::uint32> porPistaMs { 0 }; void aprendio (int lugar, int c, bool d); void mueve (int c, float v, bool d); void deReaper (int, int, int); std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {}; std::vector<float> a, b, k1, k2;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoProcessor)
};
