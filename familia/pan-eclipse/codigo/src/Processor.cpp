#include "Processor.h"
#include "Editor.h"
static const char* const ritmos[pec::kRitmos] = { "4 bars", "2 bars", "1 bar", "1/2", "1/2 T", "1/4 .", "1/4", "1/4 T", "1/8 .", "1/8", "1/8 T", "1/16", "1/16 T", "1/32" };
juce::String PanProcessor::valor (int p, float v)
{
    switch (p) { case Rate: return ritmos[juce::jlimit (0, pec::kRitmos - 1, juce::roundToInt (v))]; case Hz: return juce::String (v, v < 1 ? 2 : 1) + " Hz"; case Low: return v < 21 ? juce::String ("off") : v >= 999.5f ? juce::String ("1 kHz") : juce::String (juce::roundToInt (v)) + " Hz"; case Sync: case Behind: return v > 0.5f ? "On" : "Off"; default: return juce::String (juce::roundToInt (v * 100)) + " %"; }
}
static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    using F = juce::AudioParameterFloat; using A = juce::AudioParameterFloatAttributes; using R = juce::NormalisableRange<float>; using P = PanProcessor; juce::AudioProcessorValueTreeState::ParameterLayout l; auto id = [] (const char* n) { return juce::ParameterID { n, 1 }; }; auto lg = [] (float a, float b) { return R (a, b, [] (float x, float y, float t) { return x * std::pow (y / x, t); }, [] (float x, float y, float v) { return std::log (v / x) / std::log (y / x); }, [] (float x, float y, float v) { return juce::jlimit (x, y, v); }); };
    auto cien = A().withStringFromValueFunction ([] (float v, int) { return juce::String (v * 100, 1) + " %"; }).withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() * 0.01f; }); juce::StringArray r; for (auto* n : ritmos) r.add (n); l.add (std::make_unique<F> (id ("width"), "Width", R (0, 1), 0.7f, cien)); l.add (std::make_unique<juce::AudioParameterChoice> (id ("rate"), "Rate", r, 3)); l.add (std::make_unique<F> (id ("depth"), "Depth", R (0, 1), 0.3f, cien)); l.add (std::make_unique<F> (id ("low"), "Low", lg (20, 1000), 20.0f, A().withStringFromValueFunction ([] (float v, int) { return P::valor (P::Low, v); })));
    l.add (std::make_unique<F> (id ("hz"), "Rate Hz", lg (0.05f, 20), 1.0f, A().withStringFromValueFunction ([] (float v, int) { return P::valor (P::Hz, v); }))); l.add (std::make_unique<juce::AudioParameterBool> (id ("sync"), "Sync", true)); l.add (std::make_unique<juce::AudioParameterChoice> (id ("shape"), "Shape", juce::StringArray { "Sine", "Triangle", "Ramp", "Square", "Random" }, 0)); l.add (std::make_unique<juce::AudioParameterBool> (id ("behind"), "Behind", false)); return l;
}
PanProcessor::PanProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "PANECLIPSE", crea())
{
    static const char* const ids[kParams] = { "width", "rate", "depth", "low", "hz", "sync", "shape", "behind" }; for (int i = 0; i < kParams; ++i) { crudo[(size_t) i] = apvts.getRawParameterValue (ids[i]); prm[(size_t) i] = apvts.getParameter (ids[i]); } const auto t = juce::StringArray::fromTokens (ajustes().getChildFile ("midi.txt").loadFileAsString(), " ", ""); for (int i = 0; i < kPerillas; ++i) cc[(size_t) i] = t.size() == kPerillas ? juce::jlimit (-1, 119, t[i].getIntValue()) : 21 + i;
}
void PanProcessor::guardaCC() { juce::StringArray l; for (auto& c : cc) l.add (juce::String (c.load())); ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (l.joinIntoString (" ")); }
bool PanProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto a = l.getMainInputChannelSet(), b = l.getMainOutputChannelSet(), m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); return (a == m || a == s) && (b == s || (b == m && a == m)); }
void PanProcessor::prepareToPlay (double sr, int) { ritmo = sr; motor.prepara (sr); }
void PanProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), en = getMainBusNumInputChannels(), sal = getMainBusNumOutputChannels(); if (n == 0 || b.getNumChannels() == 0) return; if (en == 1 && sal > 1 && b.getNumChannels() > 1) b.copyFrom (1, 0, b, 0, 0, n);
    for (const auto e : midi) { const auto m = e.getMessage(); if (! m.isController() || m.getControllerNumber() >= 120) continue; const int c = m.getControllerNumber(); if (const int d = aprende.exchange (-1); d >= 0) { for (auto& q : cc) if (q == c) q = -1; cc[(size_t) d] = c; } for (int i = 0; i < kPerillas; ++i) if (cc[(size_t) i] == c) param (detras (i))->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f); } midi.clear();
    pec::Ajustes a; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto t = p->getBpm(); t.hasValue() && *t > 1) bpm = *t; if (auto q = p->getPpqPosition(); q.hasValue() && p->getIsPlaying()) { a.corre = true; a.ppq = *q; } } a.bpm = bpm; a.ancho = dame (Width); a.hondo = atras() ? dame (Depth) : 0.0f; a.graves = dame (Low); a.forma = entero (Shape); a.ritmo = entero (Rate); a.hz = dame (Hz); a.sync = sync();
    const int c = std::min (2, b.getNumChannels()); { unsigned h = cabeza.load (std::memory_order_relaxed); const float *l = b.getReadPointer (0), *r = b.getReadPointer (c - 1); for (int i = 0; i < n; ++i) vista[(size_t) (h++ % kVista)].store (0.5f * (l[i] + r[i]), std::memory_order_relaxed); cabeza.store (h, std::memory_order_release); }
    motor.ajusta (a); motor.process (b.getWritePointer (0), c > 1 ? b.getWritePointer (1) : nullptr, n); for (int k = 2; k < b.getNumChannels(); ++k) b.clear (k, 0, n);
}
void PanProcessor::getStateInformation (juce::MemoryBlock& o) { auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); juce::MemoryOutputStream s (o, false); t.writeToStream (s); }
void PanProcessor::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; const bool viejo = ! t.getChildWithProperty ("id", "behind").isValid(); apvts.replaceState (t); if (viejo) param (Behind)->setValueNotifyingHost (1); }          // los proyectos de antes siguen pasando por atras
juce::AudioProcessorEditor* PanProcessor::createEditor() { return new PanEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PanProcessor(); }
