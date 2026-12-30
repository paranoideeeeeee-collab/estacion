#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"
#define U8(s) juce::String::fromUTF8 (s)

class NebulaProcessor : public juce::AudioProcessor
{
public:
    // las siete primeras son perillas; Rate y Hz comparten la suya: con Sync va a tempo, sin Sync en Hz
    enum P { Depth, Rate, Feedback, Voices, Width, Low, Mix, Hz, Sync, Motion, Mode, kParams }; static constexpr int kPerillas = 7;
    NebulaProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} void reset() override { motor.limpia(); } bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Chorus Nebula"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } int entero (int p) const { return juce::roundToInt (dame (p)); } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void toca (int p, float v) { auto* q = param (p); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } bool sync() const { return dame (Sync) > 0.5f; } int detras (int perilla) const { return perilla == Rate && ! sync() ? (int) Hz : perilla; } static juce::String valor (int p, float v, int modo = -1);
    void aplica (int preset); bool guarda (const juce::File&); bool abre (const juce::File&); void dado (juce::Random&); bool deshace(); bool puedeDeshacer() const { return ! atras.empty(); } void recuerda(); juce::String presetNombre; juce::File misDocs() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Chorus Nebula"); }
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Chorus Nebula"); } std::array<std::atomic<int>, kPerillas> cc {}; std::atomic<int> aprende { -1 }; void guardaCC();
    static constexpr int kVista = 4096; std::array<std::atomic<float>, kVista> vista {}; std::atomic<unsigned> cabeza { 0 }; double ritmo = 48000; cnb::Motor motor; juce::AudioProcessorValueTreeState apvts;
private:
    struct Foto { std::array<float, kParams> v; juce::String n; }; std::vector<Foto> atras; std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {}; double bpm = 120;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NebulaProcessor)
};
