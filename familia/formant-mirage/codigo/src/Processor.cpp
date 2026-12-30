#include "Processor.h"
#include "Editor.h"
using namespace mirage;

const std::vector<Spec>& mirage::specs()
{
    static const std::vector<Spec> s { { "tono", "Pitch", -24, 24, 0, Unit::semis, {} }, { "formante", "Formant", -12, 12, 0, Unit::semis, {} }, { "drive", "Drive", 0, 1, 0, Unit::percent, {} }, { "mezcla", "Mix", 0, 1, 1, Unit::percent, {} }, { "volumen", "Volumen", 0, 1, 0.7f, Unit::percent, {} }, { "enlace", "Link", 0, 1, 0, Unit::toggle, {} }, { "modo", "Mode", 0, 2, 0, Unit::choice, { "Transpose", "Quantize", "Robot" } },
        { "tonica", "Key", 0, 11, 0, Unit::choice, { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" } }, { "escala", "Scale", 0, 4, 0, Unit::choice, { U8 ("Todas"), "Menor", "Mayor", "Penta menor", "Penta mayor" } }, { "nota", "Robot note", 24, 84, 48, Unit::note, {} },
        { "melodia", {}, -1, 2, 1, Unit::percent, {} }, { "susurro", {}, 0, 1, 0, Unit::percent, {} }, { "calor", {}, 0, 1, 0, Unit::percent, {} }, { "boca", {}, 0, 1, 0, Unit::percent, {} }, { "doble", {}, 0, 1, 0, Unit::percent, {} }, { "deslizar", {}, 0, 1, 0.1f, Unit::percent, {} }, { "ritmo", {}, 0, 4, 2, Unit::choice, {} } };
    return s;
}
juce::String mirage::noteName (int m) { return specs()[Root].options[((m % 12) + 12) % 12] + juce::String (m / 12 - 1); }
juce::String mirage::showValue (int p, float v)
{
    const auto& s = specs()[(size_t) p]; switch (s.unit) { case Unit::percent: return juce::String (juce::roundToInt (v * 100)) + " %"; case Unit::semis: { const float q = std::round (v * 10) / 10; return (q > 0 ? "+" : "") + (std::abs (q - std::round (q)) < 0.05f ? juce::String (juce::roundToInt (q)) : juce::String (q, 1)) + " st"; } case Unit::toggle: return v > 0.5f ? U8 ("Sí") : juce::String ("No"); case Unit::note: return noteName (juce::roundToInt (v)); default: return s.options[juce::jlimit (0, s.options.size() - 1, juce::roundToInt (v))]; }
}
static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out; for (int p = 0; p < kParams; ++p)
    {
        const auto& s = specs()[(size_t) p]; const juce::ParameterID id { s.id, 1 }; if (s.unit == Unit::choice) out.add (std::make_unique<juce::AudioParameterChoice> (id, s.name, s.options, (int) s.def)); else if (s.unit == Unit::toggle) out.add (std::make_unique<juce::AudioParameterBool> (id, s.name, false)); else if (s.unit == Unit::note) out.add (std::make_unique<juce::AudioParameterInt> (id, s.name, (int) s.lo, (int) s.hi, (int) s.def, juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return noteName (v); })));
        else { const bool pc = s.unit == Unit::percent; out.add (std::make_unique<juce::AudioParameterFloat> (id, s.name, juce::NormalisableRange<float> (s.lo, s.hi, pc ? 0.0f : 0.01f), s.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return showValue (p, v); }).withValueFromStringFunction ([pc] (const juce::String& t) { return t.getFloatValue() * (pc ? 0.01f : 1.0f); }))); }
    }
    return out;
}
MirageProcessor::MirageProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "FORMANTMIRAGE", makeLayout())
{
    for (int p = 0; p < kParams; ++p) raw[(size_t) p] = apvts.getRawParameterValue (specs()[(size_t) p].id); for (int p = kParams; p < kAll; ++p) { setOld (p, specs()[(size_t) p].def); raw[(size_t) p] = &old[(size_t) (p - kParams)]; } resetMap(); if (const auto f = settingsFolder().getChildFile ("midi.txt"); f.existsAsFile()) mapFromString (f.loadFileAsString());
}
void MirageProcessor::setParam (int p, float v) { auto* q = apvts.getParameter (specs()[(size_t) p].id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

//==== guardar con el proyecto =================================================
bool MirageProcessor::inherited() const { for (int p : { (int) Melody, (int) Whisper, (int) Heat, (int) Mouth, (int) Twin }) if (std::abs (getParam (p) - specs()[(size_t) p].def) > 0.004f) return true; return false; }
void MirageProcessor::dropInherited() { for (int p = kParams; p < kAll; ++p) setOld (p, specs()[(size_t) p].def); }
void MirageProcessor::getStateInformation (juce::MemoryBlock& out) { auto t = apvts.copyState(); t.setProperty ("version", 2, nullptr); for (int p = kParams; p < kAll; ++p) t.setProperty ("v1_" + specs()[(size_t) p].id, getParam (p), nullptr); t.setProperty ("cc", mapToString(), nullptr); juce::MemoryOutputStream os (out, false); t.writeToStream (os); }
void MirageProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0) return; auto t = juce::ValueTree::readFromData (data, (size_t) size); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; if (t.hasProperty ("cc")) mapFromString (t["cc"].toString()); t.removeProperty ("cc", nullptr);
    for (int p = kParams; p < kAll; ++p) { const auto& s = specs()[(size_t) p]; auto c = t.getChildWithProperty ("id", s.id); const juce::Identifier k ("v1_" + s.id); float v = c.isValid() ? (float) c["value"] : t.hasProperty (k) ? (float) t[k] : s.def; setOld (p, std::isfinite (v) ? juce::jlimit (s.lo, s.hi, v) : s.def); if (c.isValid()) t.removeChild (c, nullptr); }
    apvts.replaceState (t);
}

//==== MIDI ====================================================================
void MirageProcessor::resetMap() { for (auto& c : ccMap) c = -1; for (int i = 0; i < kDials; ++i) { ccMap[(size_t) (21 + i)] = i; ccMap[(size_t) (70 + i)] = i; } ccMap[7] = Volume; }
juce::String MirageProcessor::mapToString() const { juce::StringArray a; for (int c = 0; c < 128; ++c) if (const int t = ccMap[(size_t) c]; t >= 0 && t < kParams) a.add (juce::String (c) + "=" + specs()[(size_t) t].id); return a.joinIntoString (" "); }
void MirageProcessor::mapFromString (const juce::String& t) { for (auto& c : ccMap) c = -1; for (auto& tok : juce::StringArray::fromTokens (t, " \r\n", "")) { const int cc = tok.upToFirstOccurrenceOf ("=", false, false).getIntValue(); const auto id = tok.fromFirstOccurrenceOf ("=", false, false); if (juce::isPositiveAndBelow (cc, 128)) for (int p = 0; p < kParams; ++p) if (id == specs()[(size_t) p].id) ccMap[(size_t) cc] = p; } }
void MirageProcessor::saveMapAsDefault() { settingsFolder().createDirectory(); settingsFolder().getChildFile ("midi.txt").replaceWithText (mapToString()); }
void MirageProcessor::handle (const juce::MidiMessage& m, bool playing)
{
    const int later = playing ? engine.getLatency() : 0; if (m.isNoteOn()) { ++midiCount; engine.noteOn (m.getNoteNumber(), later); } else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber(), later); else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff(); else if (m.isPitchWheel()) { ++midiCount; engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2); }
    else if (m.isController()) { const int cc = m.getControllerNumber(), val = m.getControllerValue(); if (cc >= 120) return; ++midiCount; if (const int want = learnTarget.load(); want >= 0 && ! used[(size_t) cc]) { forget (want); ccMap[(size_t) cc] = want; used[(size_t) cc] = true; learnTarget = -1; learned = want; } const int p = ccMap[(size_t) cc]; if (p < 0 || p >= kParams) return; float v = (float) val / 127.0f; if (p == Pitch || p == Formant) { const auto& s = specs()[(size_t) p]; const float st = std::round ((float) (val - 64) / 63.5f * s.hi); v = (juce::jlimit (s.lo, s.hi, st) - s.lo) / (s.hi - s.lo); } apvts.getParameter (specs()[(size_t) p].id)->setValueNotifyingHost (v); }       // en 64 cae justo en cero
}

//==== audio ===================================================================
bool MirageProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet(); const auto mono = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo(); return (in == mono || in == st) && (out == st || (out == mono && in == mono)); }
void MirageProcessor::prepareToPlay (double sr, int block) { engine.setSettings (gather()); engine.prepare (sr); setLatencySamples (engine.getLatency()); tl.assign ((size_t) std::max (block, 8192), 0); tr = tl; }
Settings MirageProcessor::gather() const { auto v = [this] (int p) { return raw[(size_t) p]->load (std::memory_order_relaxed); }; auto i = [&] (int p) { return juce::roundToInt (v (p)); }; Settings s; s.pitch = std::abs (v (Pitch)) < 0.005f ? 0.0f : v (Pitch); s.formant = std::abs (v (Formant)) < 0.005f ? 0.0f : v (Formant); s.melody = std::abs (v (Melody) - 1) < 0.004f ? 1.0f : v (Melody); s.whisper = v (Whisper); s.heat = v (Heat); s.mouth = v (Mouth); s.twin = v (Twin); s.mix = v (Mix); s.volume = v (Volume) * v (Volume) * 2.0408163f; s.glide = v (Glide); s.drive = v (Drive) < 0.004f ? 0.0f : v (Drive); s.link = v (Link) > 0.5f; s.mode = i (Mode); s.root = i (Root); s.scale = i (ScaleType); s.note = i (Note); s.rate = i (Rate); return s; }
void MirageProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels(); if (n == 0 || buf.getNumChannels() == 0) return; bool play = false; double ppq = 0, bpm = 120; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm(); b.hasValue() && *b > 1) bpm = *b; if (auto q = pos->getPpqPosition(); q.hasValue() && pos->getIsPlaying()) { play = true; ppq = *q; } }
    engine.setTransport (play, ppq, bpm); auto it = midi.cbegin(); int at = 0; if (ins == 0) buf.clear();
    while (at < n)
    {
        while (it != midi.cend() && (*it).samplePosition <= at) { handle ((*it).getMessage(), play); ++it; } int to = std::min (n, at + (int) tl.size()); if (it != midi.cend()) to = std::min (to, std::max (at + 1, (*it).samplePosition)); engine.setSettings (gather()); const float* a = buf.getReadPointer (0, at); const float* b = ins > 1 ? buf.getReadPointer (1, at) : a; engine.process (a, b, tl.data(), tr.data(), to - at);
        if (outs > 1) { buf.copyFrom (0, at, tl.data(), to - at); buf.copyFrom (1, at, tr.data(), to - at); } else for (int i = 0; i < to - at; ++i) buf.setSample (0, at + i, 0.5f * (tl[(size_t) i] + tr[(size_t) i])); at = to;
    }
    for (; it != midi.cend(); ++it) handle ((*it).getMessage(), play); for (int c = std::max (1, outs); c < buf.getNumChannels(); ++c) buf.clear (c, 0, n); midi.clear(); level = std::max (buf.getMagnitude (0, n), level.load() * 0.9f);
}
juce::AudioProcessorEditor* MirageProcessor::createEditor() { return new MirageEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MirageProcessor(); }
