#include "Processor.h"
#include "Editor.h"
juce::String ZenithProcessor::valor (int p, float v)
{
    const auto pc = [] (float x) { return juce::String (juce::roundToInt (x * 100)) + " %"; }; switch (p) { case Input: case Output: case Low: case Mid: case High: { const float q = std::round (v * 10) / 10; return (q > 0 ? "+" : "") + juce::String (q, 1) + " dB"; } case UpDown: return std::abs (v) < 0.005f ? juce::String ("even") : (v < 0 ? "up " : "dn ") + juce::String (juce::roundToInt (std::abs (v) * 100)); default: return pc (v); }
}
static juce::AudioProcessorValueTreeState::ParameterLayout crea()
{
    using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; using P = ZenithProcessor; juce::AudioProcessorValueTreeState::ParameterLayout l; auto id = [] (const char* n) { return juce::ParameterID { n, 1 }; }; auto tx = [] (int p) { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return P::valor (p, v); }); }; auto lg = [] (float a, float b) { return R (a, b, [] (float x, float y, float t) { return x * std::pow (y / x, t); }, [] (float x, float y, float v) { return std::log (v / x) / std::log (y / x); }, [] (float x, float y, float v) { return juce::jlimit (x, y, v); }); };
    auto dB = [&] (const char* n, const char* t, int p, float r) { l.add (std::make_unique<F> (id (n), t, R (-r, r), 0.0f, tx (p))); };
    l.add (std::make_unique<F> (id ("depth"), "Depth", R (0, 1), 1.0f, tx (P::Depth))); l.add (std::make_unique<F> (id ("time"), "Time", lg (0.1f, 10), 1.0f, tx (P::Time))); l.add (std::make_unique<F> (id ("updown"), "Up/Down", R (-1, 1), 0.0f, tx (P::UpDown))); l.add (std::make_unique<F> (id ("dirt"), "Dirt", R (0, 1), 0.0f, tx (P::Dirt))); dB ("input", "In", P::Input, 24); dB ("low", "Low", P::Low, 12); dB ("mid", "Mid", P::Mid, 12); dB ("high", "High", P::High, 12); dB ("output", "Out", P::Output, 24); return l;
}
ZenithProcessor::ZenithProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "PRESSUREZENITH", crea())
{
    static const char* const ids[kParams] = { "depth", "time", "updown", "dirt", "input", "low", "mid", "high", "output" }; for (int i = 0; i < kParams; ++i) { crudo[(size_t) i] = apvts.getRawParameterValue (ids[i]); prm[(size_t) i] = apvts.getParameter (ids[i]); } const auto t = juce::StringArray::fromTokens (ajustes().getChildFile ("midi.txt").loadFileAsString(), " ", ""); for (int i = 0; i < kPerillas; ++i) cc[(size_t) i] = t.size() == kPerillas ? juce::jlimit (-1, 119, t[i].getIntValue()) : 21 + i;
}
void ZenithProcessor::guardaCC() { juce::StringArray l; for (auto& c : cc) l.add (juce::String (c.load())); ajustes().createDirectory(); ajustes().getChildFile ("midi.txt").replaceWithText (l.joinIntoString (" ")); }
bool ZenithProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto a = l.getMainInputChannelSet(), b = l.getMainOutputChannelSet(), m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); return a == b && (a == m || a == s); }
void ZenithProcessor::prepareToPlay (double sr, int) { ritmo = sr; motor.prepara (sr); setLatencySamples (0); }
void ZenithProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), c = std::min ({ 2, b.getNumChannels(), getMainBusNumInputChannels() }); if (n == 0 || c == 0) return;
    for (const auto e : midi) { const auto m = e.getMessage(); if (! m.isController() || m.getControllerNumber() >= 120) continue; const int k = m.getControllerNumber(); if (const int d = aprende.exchange (-1); d >= 0) { for (auto& q : cc) if (q == k) q = -1; cc[(size_t) d] = k; } for (int i = 0; i < kPerillas; ++i) if (cc[(size_t) i] == k) param (i)->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f); } midi.clear();
    pzn::Ajustes a; a.hondo = dame (Depth); a.tiempo = dame (Time); a.entra = dame (Input); a.inclina = dame (UpDown); a.mugre = dame (Dirt); a.salida = dame (Output); a.zona[0] = dame (Low); a.zona[1] = dame (Mid); a.zona[2] = dame (High); motor.ajusta (a); float* x[2] = { b.getWritePointer (0), b.getWritePointer (c - 1) };
    motor.process (x, c, n); { unsigned h = cabeza.load (std::memory_order_relaxed); for (int i = 0; i < n; ++i) vista[(size_t) (h++ % (unsigned) kVista)].store (0.5f * (x[0][i] + x[1][i]), std::memory_order_relaxed); cabeza.store (h, std::memory_order_release); } for (int i = getMainBusNumOutputChannels(); i < b.getNumChannels(); ++i) b.clear (i, 0, n);
}
void ZenithProcessor::getStateInformation (juce::MemoryBlock& o) { auto t = apvts.copyState(); t.setProperty ("version", 2, nullptr); juce::MemoryOutputStream s (o, false); t.writeToStream (s); }
void ZenithProcessor::setStateInformation (const void* d, int n) { if (d == nullptr || n <= 0) return; auto t = juce::ValueTree::readFromData (d, (size_t) n); if (t.isValid() && t.hasType (apvts.state.getType())) apvts.replaceState (t); }
juce::AudioProcessorEditor* ZenithProcessor::createEditor() { return new ZenithEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ZenithProcessor(); }
