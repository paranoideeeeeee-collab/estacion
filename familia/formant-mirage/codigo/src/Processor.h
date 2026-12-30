#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace mirage
{
// Las que se ven. Las de abajo eran de la version 1: ya no estan en la ventana ni en el DAW, pero un proyecto viejo las trae y debe sonar igual
enum P { Pitch, Formant, Drive, Mix, Volume, Link, Mode, Root, ScaleType, Note, kParams, Melody = kParams, Whisper, Heat, Mouth, Twin, Glide, Rate, kAll };
constexpr int kDials = 4; enum class Unit { percent, semis, choice, toggle, note };
struct Spec { juce::String id, name; float lo, hi, def; Unit unit; juce::StringArray options; };
const std::vector<Spec>& specs(); juce::String showValue (int p, float v); juce::String noteName (int midi);
}

class MirageProcessor : public juce::AudioProcessor
{
public:
    MirageProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Formant Mirage"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    bool inherited() const; void dropInherited(); void setOld (int p, float v) { old[(size_t) (p - mirage::kParams)] = v; }              // efectos que venian de un proyecto de la version 1
    //==== MIDI
    void beginLearn (int param) { learned = -1; learnTarget = param; } void beginWizardMemory() { for (auto& u : used) u = false; } std::atomic<int> learnTarget { -1 }, learned { -1 }; std::array<std::atomic<bool>, 128> used {}; std::array<std::atomic<int>, 128> ccMap {};
    int ccFor (int param) const { for (int c = 0; c < 128; ++c) if (ccMap[(size_t) c] == param) return c; return -1; } void forget (int param) { for (auto& c : ccMap) if (c == param) c = -1; } void resetMap(); void saveMapAsDefault(); juce::String mapToString() const; void mapFromString (const juce::String&); std::atomic<int> midiCount { 0 };
    void setParam (int p, float realValue); float getParam (int p) const { return raw[(size_t) p]->load(); }
    juce::File settingsFolder() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Formant Mirage"); }
    juce::AudioProcessorValueTreeState apvts; mirage::Engine engine; std::atomic<float> level { 0 };
private:
    void handle (const juce::MidiMessage&, bool playing); mirage::Settings gather() const; std::array<std::atomic<float>*, mirage::kAll> raw {}; std::array<std::atomic<float>, mirage::kAll - mirage::kParams> old {}; std::vector<float> tl, tr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MirageProcessor)
};
