#include "Processor.h"
#include "Editor.h"
static juce::String tiempo (float ms) { return ms < 1 ? juce::String (ms, 2) + " ms" : ms < 10 ? juce::String (ms, 1) + " ms" : ms < 999.5f ? juce::String (juce::roundToInt (ms)) + " ms" : juce::String (ms / 1000, 1) + " s"; }
juce::String GateProcessor::valor (int p, float v) { switch (p) { case Threshold: return v < -79.9f ? juce::String ("off") : juce::String (v, 1) + " dB"; case Range: return v < -79.9f ? juce::String ("mute") : juce::String (juce::roundToInt (v)) + " dB"; case Side: return v > 0.5f ? "On" : "Off"; default: return tiempo (v); } }
static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; using P = GateProcessor; juce::AudioProcessorValueTreeState::ParameterLayout l; auto id = [] (const char* n) { return juce::ParameterID { n, 1 }; }; auto tx = [] (int p) { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return P::valor (p, v); }); }; auto lg = [] (float a, float b) { return R (a, b, [] (float x, float y, float t) { return x * std::pow (y / x, t); }, [] (float x, float y, float v) { return std::log (v / x) / std::log (y / x); }, [] (float x, float y, float v) { return juce::jlimit (x, y, v); }); };
    l.add (std::make_unique<F> (id ("threshold"), "Threshold", R (-80, 0), -40.0f, tx (P::Threshold))); l.add (std::make_unique<F> (id ("attack"), "Attack", lg (0.02f, 50), 0.1f, tx (P::Attack))); l.add (std::make_unique<F> (id ("hold"), "Hold", R (0, 500, 0, 0.4f), 20.0f, tx (P::Hold))); l.add (std::make_unique<F> (id ("release"), "Release", lg (5, 1500), 90.0f, tx (P::Release))); l.add (std::make_unique<F> (id ("range"), "Range", R (-80, 0), -80.0f, tx (P::Range))); l.add (std::make_unique<juce::AudioParameterBool> (id ("side"), "Sidechain", false)); return l;
}
GateProcessor::GateProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true).withInput ("Sidechain", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "GRAVITYGATE", crea())
{
    static const char* const ids[kParams] = { "threshold", "attack", "hold", "release", "range", "side" }; for (int i = 0; i < kParams; ++i) { crudo[(size_t) i] = apvts.getRawParameterValue (ids[i]); prm[(size_t) i] = apvts.getParameter (ids[i]); } const auto t = juce::StringArray::fromTokens (ajustes().getChildFile ("midi.txt").loadFileAsString(), " ", ""); for (int i = 0; i < kPerillas; ++i) cc[(size_t) i] = t.size() == kPerillas ? juce::jlimit (-1, 119, t[i].getIntValue()) : 21 + i;
}
void GateProcessor::guardaCC() { juce::StringArray l; for (auto& c : cc) l.add (juce::String (c.load())); ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (l.joinIntoString (" ")); }
bool GateProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto a = l.getMainInputChannelSet(), b = l.getMainOutputChannelSet(), m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); if (a != b || (a != m && a != s)) return false; if (l.inputBuses.size() > 1) { const auto k = l.getChannelSet (true, 1); return k.isDisabled() || k == m || k == s; } return true; }
void GateProcessor::prepareToPlay (double sr, int) { ritmo = sr; motor.prepara (sr); setLatencySamples (0); }
void GateProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), c = std::min ({ 2, b.getNumChannels(), getMainBusNumInputChannels() }); if (n == 0 || c == 0) return;
    for (const auto e : midi) { const auto m = e.getMessage(); if (! m.isController() || m.getControllerNumber() >= 120) continue; const int k = m.getControllerNumber(); if (const int d = aprende.exchange (-1); d >= 0) { for (auto& q : cc) if (q == k) q = -1; cc[(size_t) d] = k; } for (int i = 0; i < kPerillas; ++i) if (cc[(size_t) i] == k) param (i)->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f); } midi.clear();
    gga::Ajustes a; a.umbral = dame (Threshold); a.ataque = dame (Attack); a.espera = dame (Hold); a.suelta = dame (Release); a.piso = dame (Range); motor.ajusta (a); float* x[2] = { b.getWritePointer (0), b.getWritePointer (c - 1) }; const float* k[2] = { nullptr, nullptr }; int kc = 0;
    if (auto* bus = getBus (true, 1); bus != nullptr && bus->isEnabled()) { kc = std::min (2, bus->getNumberOfChannels()); for (int i = 0; i < kc; ++i) { const int q = getChannelIndexInProcessBlockBuffer (true, 1, i); if (q >= b.getNumChannels()) { kc = 0; break; } k[i] = b.getReadPointer (q); } } llega = kc > 0;
    motor.process (x, c, lado() && kc > 0 ? k : nullptr, kc, n); for (int i = getMainBusNumOutputChannels(); i < b.getNumChannels(); ++i) b.clear (i, 0, n);
}
void GateProcessor::getStateInformation (juce::MemoryBlock& o) { auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); juce::MemoryOutputStream s (o, false); t.writeToStream (s); }
void GateProcessor::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (t.isValid() && t.hasType (apvts.state.getType())) apvts.replaceState (t); }
juce::AudioProcessorEditor* GateProcessor::createEditor() { return new GateEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GateProcessor(); }
