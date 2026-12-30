#include "Processor.h"
#include "Editor.h"
const char* const kNotas[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
juce::String hertz (float f) { return f >= 9950 ? juce::String (juce::roundToInt (f / 1000)) + " kHz" : f >= 1000 ? juce::String (f / 1000, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; }

static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    using F = juce::AudioParameterFloat; using A = juce::AudioParameterFloatAttributes; using R = juce::NormalisableRange<float>; juce::AudioProcessorValueTreeState::ParameterLayout l; auto cien = A().withStringFromValueFunction ([] (float v, int) { return juce::String (v * 100, 1) + " %"; }).withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() * 0.01f; });
    juce::StringArray k, e; for (auto* n : kNotas) k.add (n); for (auto& s : hho::escalas()) e.add (s.nombre); auto rango = [] { return R (20, 20000, [] (float a, float b, float t) { return a * std::pow (b / a, t); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); }, [] (float a, float b, float v) { return juce::jlimit (a, b, v); }); }; auto hz = A().withStringFromValueFunction ([] (float v, int) { return hertz (v); }).withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() * (t.containsIgnoreCase ("k") ? 1000.0f : 1.0f); });
    auto id = [] (const char* n) { return juce::ParameterID { n, 1 }; }; l.add (std::make_unique<F> (id ("color"), "Color", R (0, 1), 0.0f, cien)); l.add (std::make_unique<juce::AudioParameterChoice> (id ("key"), "Key", k, 0)); l.add (std::make_unique<juce::AudioParameterChoice> (id ("scale"), "Scale", e, 1)); l.add (std::make_unique<F> (id ("fine"), "Fine", R (-50, 50), 0.0f, A().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " c"; })));
    l.add (std::make_unique<F> (id ("ring"), "Ring", R (0, 1), 0.45f, cien)); l.add (std::make_unique<F> (id ("low"), "Range low", rango(), 20.0f, hz)); l.add (std::make_unique<F> (id ("high"), "Range high", rango(), 20000.0f, hz)); return l;
}
HaloProcessor::HaloProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "HARMONICHALO", crea())
{
    static const char* const ids[kParams] = { "color", "key", "scale", "fine", "ring", "low", "high" }; for (int i = 0; i < kParams; ++i) { crudo[(size_t) i] = apvts.getRawParameterValue (ids[i]); prm[(size_t) i] = apvts.getParameter (ids[i]); } custom = hho::escalas()[1].notas; if (const auto f = ajustes().getChildFile ("midi.txt"); f.existsAsFile()) cc = juce::jlimit (-1, 119, f.loadFileAsString().getIntValue());
}
void HaloProcessor::guardaCC() { ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (juce::String (cc.load())); }
int HaloProcessor::elegidas() const { const int e = juce::jlimit (0, hho::kEscalas - 1, entero (Scale)); if (e == hho::kMidi) return teclas; return hho::gira (e == hho::kCustom ? custom.load() : hho::escalas()[(size_t) e].notas, entero (Key)); }
int HaloProcessor::notas() const { return elegidas(); }
void HaloProcessor::cambiaNota (int n) { const int k = entero (Key), nueva = hho::gira (elegidas(), 12 - k) ^ (1 << ((n - k + 12) % 12)); if (nueva == 0) return; custom = nueva; if (entero (Scale) != hho::kCustom) toca (Scale, (float) hho::kCustom); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
juce::String HaloProcessor::nombre() const { if (esMidi()) { const int m = notas(); juce::StringArray l; for (int k = 0; k < 12; ++k) if (m >> k & 1) l.add (kNotas[k]); return l.isEmpty() ? juce::String ("MIDI: toca algo") : l.size() > 4 ? "MIDI: " + juce::String (l.size()) + " notas" : "MIDI: " + l.joinIntoString (" "); } const auto e = juce::String (hho::escalas()[(size_t) juce::jlimit (0, hho::kEscalas - 1, entero (Scale))].nombre); return juce::String (kNotas[juce::jlimit (0, 11, entero (Key))]) + " " + e.toLowerCase(); }
hho::Ajustes HaloProcessor::arma() const { hho::Ajustes a; a.cantidad = cantidad(); a.fino = dame (Fine); a.ring = dame (Ring); a.lo = std::min (dame (Lo), dame (Hi)); a.hi = std::max (dame (Lo), dame (Hi)); a.notas = notas(); if (a.notas == 0) a.notas = ultimas; return a; }
bool HaloProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto a = l.getMainInputChannelSet(), b = l.getMainOutputChannelSet(); return a == b && (a == juce::AudioChannelSet::mono() || a == juce::AudioChannelSet::stereo()); }
void HaloProcessor::prepareToPlay (double sr, int) { ritmo = sr; baja = {}; teclas = 0; motor.ajusta (arma()); motor.prepara (sr); setLatencySamples (0); }
void HaloProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), c = std::min (2, b.getNumChannels()); if (n == 0 || c == 0) return;
    { unsigned h = cabeza.load (std::memory_order_relaxed); const float *l = b.getReadPointer (0), *r = b.getReadPointer (c - 1); for (int i = 0; i < n; ++i) vista[(size_t) (h++ % kVista)].store (0.5f * (l[i] + r[i]), std::memory_order_relaxed); cabeza.store (h, std::memory_order_release); }
    int va = 0; auto hasta = [&] (int t) { if (t <= va) return; motor.ajusta (arma()); float* x[2] = { b.getWritePointer (0) + va, b.getWritePointer (c - 1) + va }; motor.process (x, c, t - va); va = t; };
    for (const auto e : midi)
    {
        const auto m = e.getMessage(); if (m.isNoteOnOrOff() || m.isAllNotesOff() || m.isAllSoundOff()) { hasta (juce::jlimit (0, n, e.samplePosition)); if (m.isNoteOnOrOff()) baja[(size_t) m.getNoteNumber()] = m.isNoteOn(); else baja = {}; int t = 0; for (int k = 0; k < 128; ++k) if (baja[(size_t) k]) t |= 1 << (k % 12); teclas = t; if (m.isNoteOn()) ultimas = t; }
        else if (m.isController() && m.getControllerNumber() < 120) { if (aprende.exchange (false)) cc = m.getControllerNumber(); if (m.getControllerNumber() == cc) param (Color)->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f); }
    }
    midi.clear(); hasta (n); for (int k = c; k < b.getNumChannels(); ++k) b.clear (k, 0, n);
}
void HaloProcessor::getStateInformation (juce::MemoryBlock& o) { auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); t.setProperty ("custom", custom.load(), nullptr); juce::MemoryOutputStream s (o, false); t.writeToStream (s); }
void HaloProcessor::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (t.isValid() && t.hasType (apvts.state.getType())) { const int c = (int) t.getProperty ("custom", 1) & 0xfff; custom = c != 0 ? c : 1; apvts.replaceState (t); } }
juce::AudioProcessorEditor* HaloProcessor::createEditor() { return new HaloEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HaloProcessor(); }
