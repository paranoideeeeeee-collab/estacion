#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace cloud
{
enum P { Pos, Spray, Size, Rhythm, Pump, Bright, Space, Riser,                     // las 8 de enfrente
         Volume, Hold, Mode, ScaleRoot, ScaleType, Chord,
         Density, Advance, Reverse, Soft, Shimmer, Width, PumpDiv, PumpCurve,      // modo pro, en el orden del panel
         Tune, Detune, Root, Glide, Att, Dec, Sus, Rel, Unison, Sat, Sub, Reso,
         RisRhythm, RisTone, RisBright, RisSpace, LfoRate, LfoAmt, LfoDest, Mono, kParams };

enum class Unit { percent, bipolarX, ms, perSec, hz, semis, cents, sec, choice, toggle, note, voices };
struct Spec { const char* id; const char* name; float lo, hi, def, mid; Unit unit; std::vector<const char*> options; };
const std::vector<Spec>& specs();
juce::String showValue (int p, float v);
juce::String noteName (int n);

struct Preset { int group; const char* name; const char* mood; std::vector<std::pair<int, float>> values; };
const std::vector<Preset>& presets();
extern const char* const presetGroups[5];

struct LoadedSample : juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<LoadedSample>;
    Sample audio;
    juce::String name, path;
    int factory = -1;                                                              // >= 0: sonido de ejemplo
    juce::MemoryBlock packed;                                                      // copia para guardar dentro del proyecto
    std::vector<float> peaks;                                                      // para el dibujo
    bool pitched = false, trimmed = false;
};
} // namespace cloud

class CloudProcessor : public juce::AudioProcessor
{
public:
    CloudProcessor();
    ~CloudProcessor() override;
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Granular Cloud"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==== samples
    juce::String loadFile (const juce::File&, bool trimSilence = false);                                     // devuelve un aviso, o vacio
    void loadFactory (int);
    cloud::LoadedSample::Ptr currentSample() const { const juce::SpinLock::ScopedLockType l (swapLock); return pending; }
    std::atomic<int> sampleVersion { 0 };

    //==== presets y deshacer
    void applyPreset (int);
    bool loadUserPreset (const juce::File&);
    bool saveUserPreset (const juce::File&);
    void surprise();
    bool canUndo() const { return ! past.empty(); }
    bool canRedo() const { return ! future.empty(); }
    void undo(); void redo();
    juce::String presetName;

    //==== MIDI Learn: cada CC apunta a un parametro
    void beginLearn (int param) { learned = -1; learnTarget = param; }
    void beginWizardMemory() { for (auto& u : used) u = false; }
    std::atomic<int> learnTarget { -1 }, learned { -1 };
    std::array<std::atomic<bool>, 128> used {};
    std::array<std::atomic<int>, 128> ccMap {};
    int ccFor (int param) const { for (int c = 0; c < 128; ++c) if (ccMap[(size_t) c] == param) return c; return -1; }
    void forget (int param) { for (auto& c : ccMap) if (c == param) c = -1; }
    void resetMap();
    void saveMapAsDefault();
    juce::String mapToString() const;
    void mapFromString (const juce::String&);
    std::atomic<int> midiCount { 0 };

    //==== grabar: lo que entra a la pista se vuelve el sample
    juce::String startRecording();                                                 // aviso si no se pudo
    void stopRecording();                                                          // cierra el archivo y nada mas
    juce::String finishRecording();                                                // cierra y carga la toma; aviso si algo salio mal
    bool hasInput() const { return getMainBusNumInputChannels() > 0; }
    bool isRecording() const { return recording; }
    double recordedSeconds() const { return (double) recorded / std::max (1.0, getSampleRate()); }
    juce::File takesFolder() const { return documentsFolder().getChildFile ("Tomas"); }
    static constexpr int kSlots = 7200, kSlotsPerSecond = 40; static constexpr double kMaxSeconds = 180;      // la onda que se va dibujando
    std::array<std::atomic<float>, kSlots> live {}; std::atomic<float> inputLevel { 0 };
    juce::File lastTake; int takeNumber = 0;

    void setParam (int p, float realValue);
    float getParam (int p) const { return raw[(size_t) p]->load(); }
    juce::File settingsFolder() const, documentsFolder() const;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;
    cloud::Engine engine;
    juce::AudioFormatManager formats;
    std::atomic<float> level { 0 }; std::atomic<double> hostBpm { 120 };
    bool proOpen = false;

private:
    struct Snapshot { std::array<float, cloud::kParams> v; juce::String name; };
    Snapshot snapshot() const; void restore (const Snapshot&); void remember();
    std::vector<Snapshot> past, future;

    void install (cloud::LoadedSample::Ptr);
    void handle (const juce::MidiMessage&);
    cloud::Settings gather() const;

    std::array<std::atomic<float>*, cloud::kParams> raw {};
    mutable juce::SpinLock swapLock;
    cloud::LoadedSample::Ptr pending, playing;
    juce::ReferenceCountedArray<cloud::LoadedSample> keepAlive;                    // nunca se libera memoria en el hilo de audio

    juce::TimeSliceThread writerThread { "Granular Cloud grabar" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> writer; juce::SpinLock writerLock;
    void capture (const juce::AudioBuffer<float>&, int n); juce::AudioBuffer<float> before; int beforeAt = 0, beforeFull = 0; float slotPeak = 0;      // lo que sono justo antes, para no perder el ataque
    std::atomic<bool> recording { false }; std::atomic<juce::int64> recorded { 0 }; juce::File takeFile;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CloudProcessor)
};
