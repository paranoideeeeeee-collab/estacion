#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"
#define U8(s) juce::String::fromUTF8 (s)

class ZenithProcessor : public juce::AudioProcessor
{
public:
    enum P { Depth, Time, UpDown, Dirt, Input, Low, Mid, High, Output, kParams }; static constexpr int kPerillas = kParams;
    ZenithProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Comp Zenith"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } int entero (int p) const { return juce::roundToInt (dame (p)); } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void toca (int p, float v) { auto* q = param (p); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } static juce::String valor (int p, float v);
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Pressure Zenith"); } std::array<std::atomic<int>, kPerillas> cc {}; std::atomic<int> aprende { -1 }; void guardaCC();
    static constexpr int kVista = 4096; std::array<std::atomic<float>, kVista> vista {}; std::atomic<unsigned> cabeza { 0 }; double ritmo = 48000; pzn::Motor motor; juce::AudioProcessorValueTreeState apvts;
private:
    std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZenithProcessor)
};
