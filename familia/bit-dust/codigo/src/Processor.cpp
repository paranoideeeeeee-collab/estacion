#include "Processor.h"
#include "Editor.h"
using juce::roundToInt;

juce::String DustProcessor::texto (float a, bool crush)
{
    if (a < 0.004f) return "Original"; auto hz = [] (double f) { return f >= 9950 ? juce::String (roundToInt (f / 1000)) + " kHz" : f >= 1000 ? juce::String (f / 1000, 1) + " kHz" : juce::String (roundToInt (f / 10) * 10) + " Hz"; };
    return crush ? juce::String (roundToInt (bdt::Curva::bits (a))) + " bits  " + hz (bdt::Curva::ritmo (a)) : hz (bdt::Curva::corte (a));
}
static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "calidad", 1 }, "Quality", juce::NormalisableRange<float> (0, 1), 1.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v * 100, 1) + " %"; }).withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() * 0.01f; })));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "modo", 1 }, "Mode", juce::StringArray { "Cut", "Crush" }, 1)); return l;
}
DustProcessor::DustProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "BITDUST", crea())
{
    quality = apvts.getRawParameterValue ("calidad"); mode = apvts.getRawParameterValue ("modo"); if (const auto f = ajustes().getChildFile ("midi.txt"); f.existsAsFile()) cc = juce::jlimit (-1, 119, f.loadFileAsString().getIntValue());
    if (const auto f = ajustes().getChildFile ("cielo.txt"); f.existsAsFile()) cielo = juce::jlimit (0, 2, f.loadFileAsString().getIntValue());
}
void DustProcessor::guardaCC() { ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (juce::String (cc.load())); }
bool DustProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto a = l.getMainInputChannelSet(), b = l.getMainOutputChannelSet(); return a == b && (a == juce::AudioChannelSet::mono() || a == juce::AudioChannelSet::stereo()); }
void DustProcessor::prepareToPlay (double sr, int) { ritmo = sr; motor.ajusta (cantidad(), crush()); motor.prepare (sr); setLatencySamples (bdt::Motor::kLatencia); }
void DustProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), c = std::min (2, b.getNumChannels()); if (n == 0 || c == 0) return;
    for (const auto e : midi) { const auto m = e.getMessage(); if (! m.isController() || m.getControllerNumber() >= 120) continue; ++cuentaMidi; if (aprende.exchange (false)) cc = m.getControllerNumber(); if (m.getControllerNumber() == cc) param ("calidad")->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f); } midi.clear();
    motor.ajusta (cantidad(), crush()); motor.process (b.getArrayOfWritePointers(), c, n); for (int k = c; k < b.getNumChannels(); ++k) b.clear (k, 0, n);
    unsigned h = cabeza.load (std::memory_order_relaxed); const float *l = b.getReadPointer (0), *r = b.getReadPointer (c - 1); for (int i = 0; i < n; ++i) vista[(size_t) (h++ % kVista)].store (0.5f * (l[i] + r[i]), std::memory_order_relaxed); cabeza.store (h, std::memory_order_release);
}
void DustProcessor::getStateInformation (juce::MemoryBlock& o) { auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); t.setProperty ("cielo", cielo.load(), nullptr); juce::MemoryOutputStream s (o, false); t.writeToStream (s); }
void DustProcessor::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (t.isValid() && t.hasType (apvts.state.getType())) { cielo = juce::jlimit (0, 2, (int) t.getProperty ("cielo", cielo.load())); apvts.replaceState (t); } }
void DustProcessor::ponCielo (int c) { cielo = juce::jlimit (0, 2, c); ajustes().createDirectory(); ajustes().getChildFile ("cielo.txt").replaceWithText (juce::String (cielo.load())); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
juce::AudioProcessorEditor* DustProcessor::createEditor() { return new DustEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DustProcessor(); }
