#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"
#include "Reaper.h"
#define U8(s) juce::String::fromUTF8 (s)

class MeridianProcessor : public juce::AudioProcessor
{
public:
    // las siete primeras son perillas; Rate y Hz comparten la suya (Speed): en Tempo va al compas, en Free va en Hz. Rush (se acelera solo) y Drift (le quita lo perfecto) no tienen perilla: vienen dentro de cada preset
    enum P { Rate, Depth, Volume, Filter, Pitch, Pan, Space, Shape, Rush, Drift, Hz, Tempo, kParams }; static constexpr int kPerillas = 7, kCC = 7;
    MeridianProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} void reset() override { motor.prepara (ritmo); } bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "LFO Meridian"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } int entero (int p) const { return juce::roundToInt (dame (p)); } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void toca (int p, float v) { auto* q = param (p); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } bool sync() const { return dame (Tempo) > 0.5f; } int detras (int p) const { return p == Rate && ! sync() ? (int) Hz : p; } static juce::String valor (int p, float v);
    void aplica (int preset); bool guarda (const juce::File&); bool abre (const juce::File&); void dado (juce::Random&); bool deshace(); bool puedeDeshacer() const { return ! atras.empty(); } void recuerda(); juce::String presetNombre; juce::File misDocs() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Motion Meridian"); }
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Motion Meridian"); } 
    // MIDI: cada lugar guarda su CC, o 128 + nota. "directo" es lo que se aprendio oyendo a REAPER: vale solo para este plugin y viaja en el proyecto. Lo demas llega por la pista y vale para todos
    std::array<std::atomic<int>, kCC> cc {}; std::array<std::atomic<bool>, kCC> directo {}; std::atomic<int> aprende { -1 }; void guardaCC(); void quitaCC (int i) { cc[(size_t) i] = -1; base[(size_t) i] = -1; directo[(size_t) i] = false; guardaCC(); } static juce::String nombreCC (int c) { return c >= 128 ? "Nota " + juce::String (c - 128) : "CC " + juce::String (c); }
    firmament::Oido oido; juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &oido; }
    static constexpr int kVista = 4096; std::array<std::atomic<float>, kVista> vista {}; std::atomic<unsigned> cabeza { 0 }; double ritmo = 48000; mmd::Motor motor; juce::AudioProcessorValueTreeState apvts;
private:
    std::array<std::atomic<int>, kCC> base {}; std::atomic<int> porPista { -1 }; std::atomic<juce::uint32> porPistaMs { 0 }; static int codigo (int estado, int uno); static bool sirve (int lugar, int c) { return c >= 0 && (c < 128 || lugar >= kPerillas); } void aprendio (int lugar, int c, bool d); void mueve (int c, float v, bool d); void deReaper (int, int, int);
    struct Foto { std::array<float, kParams> v; juce::String n; }; std::vector<Foto> atras; std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {}; double bpm = 120;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeridianProcessor)
};
