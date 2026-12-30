#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace comet
{
enum Global { gMix, gVolume, gScene, gRoot, gScale, gOn0, gCount = gOn0 + kFx };
struct Ref { int fx = -1, k = 0; };                                                 // fx -1: control general
const std::vector<Ref>& refs(); int paramFor (int fx, int k); int numParams();
constexpr int kFocus = 1000;                                                        // MIDI: "la perilla n del efecto que tengas elegido"
constexpr int focusSlots[8] = { K0, K1, K2, K3, K4, K5, Cut, Mix };
juce::String showKnob (const Scene&, int fx, int k); juce::String showReal (const Knob&, float real, int timing); extern const char* const rootNames[12]; extern const char* const scaleNames[4];
struct Preset { int group; const char* name; const char* mood; int beats, div; float swing; const char* text; };
const std::vector<Preset>& presets(); extern const char* const presetGroups[4]; bool readPreset (Scene&, const char* text);
}

class CometProcessor : public juce::AudioProcessor
{
public:
    CometProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Glitch Comet"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    comet::Program program; comet::Engine engine { program }; comet::Scene& scene() { return program.now(); }

    //==== valores
    juce::AudioProcessorParameter* param (int i) const { return getParameters()[i]; }
    float value (int i) const { return param (i)->getValue(); } void setValue (int i, float n) { param (i)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, n)); }
    void setKnob (int fx, int k, float real) { setValue (comet::paramFor (fx, k), comet::norm (comet::knobDef (fx, k), real)); } void setScene (int i) { setValue (comet::gScene, (float) i / (comet::kScenes - 1)); }
    void refreshHost();                                                            // cuenta al DAW lo que cambio de golpe (escena, preset, azar)
    std::atomic<int> focus { 0 };                                                   // efecto elegido en la ventana

    //==== presets, azar y deshacer
    enum class What { all, pattern, effects }; void randomize (What); void mutate (What); void randomizeFx (int fx); void mutateFx (int fx);
    void applyPreset (int); bool saveUser (const juce::File&); bool loadUser (const juce::File&); void clearPattern(); void copyScene() { clip.copy (scene()); hasClip = true; } void pasteScene() { if (hasClip) { remember(); scene().copy (clip); } } bool hasClip = false; void copyFx (int f) { fxClip.copyFx (scene(), f); fxClipOf = f; } void pasteFx (int f) { if (fxClipOf == f) { remember(); scene().copyFx (fxClip, f); } } int fxClipOf = -1; void moveLane (int from, int to);
    void remember(); void undo(); void redo(); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); } juce::String presetName; juce::Random random;

    //==== MIDI
    void beginLearn (int target) { learned = -1; learnTarget = target; } void beginWizardMemory() { for (auto& u : used) u = false; } std::atomic<int> learnTarget { -1 }, learned { -1 }; std::array<std::atomic<bool>, 128> used {}; std::array<std::atomic<int>, 128> ccMap {};
    int ccFor (int target) const { for (int c = 0; c < 128; ++c) if (ccMap[(size_t) c] == target) return c; return -1; } void forget (int target) { for (auto& c : ccMap) if (c == target) c = -1; } void resetMap(); void saveMapAsDefault(); juce::String mapToString() const; void mapFromString (const juce::String&);
    std::atomic<int> midiCount { 0 }, notes { 0 };                                   // notes: 0 nada, 1 cambian de escena, 2 ademas solo suena mientras la tocas

    std::atomic<float> level { 0 }; juce::File documentsFolder() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Glitch Comet"); } juce::File settingsFolder() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Glitch Comet"); }
private:
    void handle (const juce::MidiMessage&); std::unique_ptr<juce::XmlElement> toXml() const; bool fromXml (const juce::XmlElement&); comet::Rng dice() { comet::Rng r; r.seed ((uint32_t) random.nextInt()); return r; }
    std::vector<float> tl, tr, sent; std::vector<juce::String> past, future; comet::Scene clip, fxClip; int heldNotes = 0; std::array<bool, 128> held {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CometProcessor)
};
