#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"
#define U8(s) juce::String::fromUTF8 (s)

class HaloProcessor : public juce::AudioProcessor
{
public:
    HaloProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Scale Halo"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    enum P { Color, Key, Scale, Fine, Ring, Lo, Hi, kParams }; float dame (int p) const { return crudo[(size_t) p]->load (std::memory_order_relaxed); } int entero (int p) const { return juce::roundToInt (dame (p)); } juce::RangedAudioParameter* param (int p) const { return prm[(size_t) p]; } void pon (int p, float v) { param (p)->setValueNotifyingHost (param (p)->convertTo0to1 (v)); } void toca (int p, float v) { param (p)->beginChangeGesture(); pon (p, v); param (p)->endChangeGesture(); }
    // las notas: de la escala, de las que prendiste tu (Custom) o de las que tocas (MIDI). Al soltar las teclas regresa el sonido original
    std::atomic<int> custom { 1 }, ultimas { 0 }; bool esMidi() const { return entero (Scale) == hho::kMidi; } int notas() const; float cantidad() const { return notas() != 0 ? dame (Color) : 0; } int elegidas() const; void cambiaNota (int n); juce::String nombre() const; std::atomic<int> teclas { 0 };
    juce::File ajustes() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Harmonic Halo"); } void guardaCC(); std::atomic<int> cc { 21 }; std::atomic<bool> aprende { false };
    static constexpr int kVista = 4096; std::array<std::atomic<float>, kVista> vista {}; std::atomic<unsigned> cabeza { 0 }; double ritmo = 48000; hho::Motor motor;          // vista: lo que entra, para la pantalla
    juce::AudioProcessorValueTreeState apvts;
private:
    hho::Ajustes arma() const; std::array<std::atomic<float>*, kParams> crudo {}; std::array<juce::RangedAudioParameter*, kParams> prm {}; std::array<bool, 128> baja {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HaloProcessor)
};
extern const char* const kNotas[12]; juce::String hertz (float);
