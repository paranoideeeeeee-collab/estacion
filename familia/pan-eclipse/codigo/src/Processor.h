#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"
#define U8(s) juce::String::fromUTF8 (s)

class PanProcessor : public juce::AudioProcessor
{
public:
    enum P { Width, Rate, Depth, Low, Hz, Sync, Shape, Behind, kParams }; static constexpr int kPerillas = 4;          // Rate y Hz comparten perilla: con Sync va a tempo, sin Sync en Hz
    PanProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Pan Eclipse"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } int entero (int p) const { return juce::roundToInt (dame (p)); } bool atras() const { return dame (Behind) > 0.5f; } bool sync() const { return dame (Sync) > 0.5f; } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void toca (int p, float v) { auto* q = param (p); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } int detras (int perilla) const { return perilla == Rate && ! sync() ? (int) Hz : perilla; } static juce::String valor (int p, float v);
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Pan Eclipse"); } std::array<std::atomic<int>, kPerillas> cc {}; std::atomic<int> aprende { -1 }; void guardaCC();
    static constexpr int kVista = 4096; std::array<std::atomic<float>, kVista> vista {}; std::atomic<unsigned> cabeza { 0 }; double ritmo = 48000; pec::Motor motor; juce::AudioProcessorValueTreeState apvts;
private:
    std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {}; double bpm = 120;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanProcessor)
};
