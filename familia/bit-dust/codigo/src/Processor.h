#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"
#define U8(s) juce::String::fromUTF8 (s)

class DustProcessor : public juce::AudioProcessor
{
public:
    DustProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Bit Dust"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    float calidad() const { return quality->load (std::memory_order_relaxed); } float cantidad() const { return 1 - calidad(); }          // a la derecha esta el original; hacia la izquierda se rompe
    bool crush() const { return mode->load (std::memory_order_relaxed) > 0.5f; } juce::RangedAudioParameter* param (const char* id) const { return apvts.getParameter (id); } void ponModo (bool c) { auto* p = param ("modo"); p->beginChangeGesture(); p->setValueNotifyingHost (c ? 1.0f : 0.0f); p->endChangeGesture(); }
    static juce::String texto (float a, bool crush);
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Bit Dust"); } void guardaCC(); std::atomic<int> cc { 21 }; std::atomic<bool> aprende { false }; std::atomic<int> cuentaMidi { 0 };
    // cual de los tres cielos se ve: se guarda en el proyecto, y uno nuevo abre con el ultimo que se eligio
    std::atomic<int> cielo { 0 }; void ponCielo (int);
    // lo ultimo que sono, para la pantalla
    static constexpr int kVista = 4096; std::array<std::atomic<float>, kVista> vista {}; std::atomic<unsigned> cabeza { 0 }; double ritmo = 48000;
    juce::AudioProcessorValueTreeState apvts;
private:
    bdt::Motor motor; std::atomic<float>*quality = nullptr, *mode = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DustProcessor)
};
