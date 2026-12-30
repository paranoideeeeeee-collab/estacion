#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace aurora
{
enum P { Original, Fix, Formant, Glide, Human, Width, Volume, Empty, Freeze, kParams };
constexpr int kDials = 6;
enum class Unit { percent, semis, ms, choice };
struct Spec { const char* id; const char* name; float lo, hi, def; Unit unit; std::vector<const char*> options; };
const std::vector<Spec>& specs();
juce::String showValue (int p, float v);
}

class AuroraProcessor : public juce::AudioProcessor
{
public:
    AuroraProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { run (b, m, false); }
    void processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { run (b, m, true); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Vocal Aurora"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==== MIDI Learn: cada CC apunta a un parametro
    void beginLearn (int param) { learned = -1; learnTarget = param; }
    void beginWizardMemory() { for (auto& u : used) u = false; }
    std::atomic<int> learnTarget { -1 }, learned { -1 };
    std::array<std::atomic<bool>, 128> used {};
    std::array<std::atomic<int>, 128> ccMap {};
    int ccFor (int param) const { for (int c = 0; c < 128; ++c) if (ccMap[(size_t) c] == param) return c; return -1; }
    void forget (int param) { for (auto& c : ccMap) if (c == param) c = -1; }
    void resetMap(); void saveMapAsDefault(); juce::String mapToString() const; void mapFromString (const juce::String&);
    std::atomic<int> midiCount { 0 };

    void setParam (int p, float realValue);
    float getParam (int p) const { return raw[(size_t) p]->load(); }
    juce::File settingsFolder() const;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;
    aurora::Engine engine;
    std::atomic<float> level { 0 };

private:
    void run (juce::AudioBuffer<float>&, juce::MidiBuffer&, bool bypass);
    void handle (const juce::MidiMessage&, int later);
    aurora::Settings gather (bool bypass) const;
    std::array<std::atomic<float>*, aurora::kParams> raw {};
    std::vector<float> outL, outR;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuroraProcessor)
};
