#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Reaper.h"
#include "Take.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace tonal
{
enum P { Speed, Human, Vibrato, Tolerance, Formant, Mix, Volume, AutoOn, ManualOn, Root, ScaleType, Voice, Quality, MidiNotes, kParams };
constexpr int kDials = 6; enum class Unit { percent, semis, ms, cents, choice, toggle };
struct Spec { juce::String id, name; float lo, hi, def; Unit unit; juce::StringArray options; };
const std::vector<Spec>& specs(); juce::String showValue (int p, float v); juce::String noteName (int midi); juce::String keyName (int root, int scale); uint32_t scaleMask (int root, int scale);
struct Preset { int group; const char* name; const char* mood; std::array<float, kDials> v; }; const std::vector<Preset>& presets(); extern const char* const presetGroups[3];
struct NoteLook { std::vector<Note> notes; };                                      // para deshacer
}

class TonalProcessor : public juce::AudioProcessor, private juce::Thread, private juce::AsyncUpdater, private juce::Timer
{
public:
    TonalProcessor(); ~TonalProcessor() override; void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Tune Constellation"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.6; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override; juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &reaper; }

    void applyPreset (int); bool saveUser (const juce::File&); bool loadUser (const juce::File&); juce::String presetName;
    //==== escala
    std::atomic<uint32_t> mask { 0xfff }; void setKey (int root, int scale); void toggleNote (int pc); bool detectKey();
    //==== la toma y sus correcciones (siempre con el candado)
    juce::CriticalSection lock; tonal::Take take; std::atomic<uint64_t> takeVersion { 1 }; void notesChanged (bool tellHost = true); void pushUndo(); bool undo(); bool redo(); bool canUndo() const { return ! undoList.empty(); } bool canRedo() const { return ! redoList.empty(); }
    std::atomic<bool> hearOriginal { false }; std::atomic<double> playSec { -1 }; std::atomic<bool> playing { false }; std::atomic<double> bpm { 120 }, beatSec { 0 }; std::atomic<int> beats { 4 }; double sampleRateNow() const { return rate; }
    void audition (int noteId, float dest); void stopAudition();                    // oir una nota en su lugar nuevo, con el transporte parado
    bool settle (int ms = 4000);                                                    // espera a que termine de analizar (pruebas)
    ReaperTrack reaper; void readTrack() { trackAt = 0; trackReading = true; } bool readingTrack() const { return trackReading; }
    //==== MIDI
    void beginLearn (int param) { learned = -1; learnTarget = param; } void beginWizardMemory() { for (auto& u : used) u = false; } std::atomic<int> learnTarget { -1 }, learned { -1 }; std::array<std::atomic<bool>, 128> used {}; std::array<std::atomic<int>, 128> ccMap {};
    int ccFor (int param) const { for (int c = 0; c < 128; ++c) if (ccMap[(size_t) c] == param) return c; return -1; } void forget (int param) { for (auto& c : ccMap) if (c == param) c = -1; } void resetMap(); void saveMapAsDefault(); juce::String mapToString() const; void mapFromString (const juce::String&); std::atomic<int> midiCount { 0 };
    void setParam (int p, float realValue); float getParam (int p) const { return raw[(size_t) p]->load(); } bool isOn (int p) const { return getParam (p) > 0.5f; }
    juce::File settingsFolder() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Tonal Constellation"); } juce::File documentsFolder() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Tonal Constellation"); }
    juce::AudioProcessorValueTreeState apvts; tonal::Engine engine;
private:
    void run() override; void handleAsyncUpdate() override; void timerCallback() override; void handle (const juce::MidiMessage&, bool playing); tonal::Settings gather() const; void capture (const float* a, const float* b, int n, int64_t pos); void rebuildPlan(); void renderAudition();
    std::array<std::atomic<float>*, tonal::kParams> raw {}; std::vector<float> tl, tr; double rate = 48000; int blockNow = 512, latencyFor = -1; std::atomic<bool> ready { false };
    // audio -> analisis
    juce::AbstractFifo fifo { 1 << 19 }; std::vector<float> fifoData; struct Chunk { int64_t pos; int n; }; juce::AbstractFifo chunkFifo { 4096 }; std::array<Chunk, 4096> chunks {}; int64_t lastPos = -1; std::atomic<int> generation { 0 };
    // correcciones -> audio
    std::shared_ptr<const tonal::Plan> current; std::vector<std::shared_ptr<const tonal::Plan>> retired; juce::SpinLock planLock; std::shared_ptr<const tonal::Plan> live;
    std::vector<std::vector<tonal::Note>> undoList, redoList; double trackAt = 0; std::atomic<bool> trackReading { false }; int trackTick = 0; std::vector<float> trackBuf;
    std::unique_ptr<tonal::Engine> second; std::atomic<int> wantNote { 0 }; std::atomic<float> wantDest { 0 }; std::atomic<bool> wantAudition { false }; juce::SpinLock audLock; std::vector<float> audNext, audNow; int audAt = 0; float audGain = 0; std::atomic<bool> audFresh { false }, audStop { false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonalProcessor)
};
