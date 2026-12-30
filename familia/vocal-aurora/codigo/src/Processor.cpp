#include "Processor.h"
#include "Editor.h"
using namespace aurora;

const std::vector<Spec>& aurora::specs()
{
    static const std::vector<Spec> s {
    { "original", "Dry", 0, 1, 0,       Unit::percent, {} },
    { "fijeza",   "Lock",   0, 1, 0.92f,   Unit::percent, {} },
    { "timbre",   "Timbre",  -7, 7, 0,       Unit::semis, {} },
    { "deslizar", "Glide", 0, 500, 40,    Unit::ms, {} },
    { "humano",   "Human",   0, 1, 0.5f,    Unit::percent, {} },
    { "ancho",    "Width",    0, 1, 0.7f,    Unit::percent, {} },
    { "volumen",  "Volume",  0, 1, 0.7f,    Unit::percent, {} },
    { "sinnotas", "No notes", 0, 1, 0,      Unit::choice, { "Your voice", "Silence" } },
    { "congelar", "Freeze", 0, 1, 0,       Unit::choice, { "Off", "On" } } };
    return s;
}

juce::String aurora::showValue (int p, float v)
{
    const auto& s = specs()[(size_t) p];
    switch (s.unit)
    {
        case Unit::percent: return juce::String (juce::roundToInt (v * 100)) + " %";
        case Unit::semis:   return std::abs (v) < 0.05f ? juce::String ("0") : (v > 0 ? "+" : "") + juce::String (v, 1);
        case Unit::ms:      return juce::String (juce::roundToInt (v)) + " ms";
        default:            return U8 (s.options[(size_t) juce::jlimit (0, (int) s.options.size() - 1, juce::roundToInt (v))]);
    }
}

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    for (int p = 0; p < kParams; ++p)
    {
        const auto& s = specs()[(size_t) p]; const juce::ParameterID id { s.id, 1 }; const auto name = U8 (s.name);
        if (s.unit == Unit::choice) { juce::StringArray o; for (auto* t : s.options) o.add (U8 (t)); out.add (std::make_unique<juce::AudioParameterChoice> (id, name, o, (int) s.def)); continue; }
        juce::NormalisableRange<float> r (s.lo, s.hi); if (p == Glide) r.setSkewForCentre (120);
        out.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, s.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return showValue (p, v); })));
    }
    return out;
}

AuroraProcessor::AuroraProcessor()
    : AudioProcessor (BusesProperties().withInput ("Voz", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VOCALAURORA", makeLayout())
{
    for (int p = 0; p < kParams; ++p) raw[(size_t) p] = apvts.getRawParameterValue (specs()[(size_t) p].id);
    resetMap();
    if (auto f = settingsFolder().getChildFile ("midi.txt"); f.existsAsFile()) mapFromString (f.loadFileAsString());
}
juce::File AuroraProcessor::settingsFolder() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Vocal Aurora"); }
void AuroraProcessor::setParam (int p, float v) { auto* q = apvts.getParameter (specs()[(size_t) p].id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

//==== MIDI ====================================================================
void AuroraProcessor::resetMap()
{
    for (auto& c : ccMap) c = -1;
    for (int i = 0; i < kDials; ++i) { ccMap[(size_t) (21 + i)] = i; ccMap[(size_t) (70 + i)] = i; }     // numeros comunes en controladores
    ccMap[7] = Volume;
}
juce::String AuroraProcessor::mapToString() const
{
    juce::StringArray a; for (int c = 0; c < 128; ++c) if (const int t = ccMap[(size_t) c]; t >= 0 && t < kParams) a.add (juce::String (c) + "=" + specs()[(size_t) t].id); return a.joinIntoString (" ");
}
void AuroraProcessor::mapFromString (const juce::String& t)
{
    for (auto& c : ccMap) c = -1;
    for (auto& tok : juce::StringArray::fromTokens (t, " \r\n", ""))
    {
        const int cc = tok.upToFirstOccurrenceOf ("=", false, false).getIntValue(); const auto id = tok.fromFirstOccurrenceOf ("=", false, false);
        if (juce::isPositiveAndBelow (cc, 128)) for (int p = 0; p < kParams; ++p) if (id == specs()[(size_t) p].id) ccMap[(size_t) cc] = p;
    }
}
void AuroraProcessor::saveMapAsDefault() { settingsFolder().createDirectory(); settingsFolder().getChildFile ("midi.txt").replaceWithText (mapToString()); }

void AuroraProcessor::handle (const juce::MidiMessage& m, int later)
{
    if (m.isNoteOn())            { engine.noteOn (m.getNoteNumber(), m.getFloatVelocity(), later); ++midiCount; }
    else if (m.isNoteOff())      engine.noteOff (m.getNoteNumber(), later);
    else if (m.isPitchWheel())   { engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f); ++midiCount; }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), val = m.getControllerValue(); if (cc >= 120) return;
        ++midiCount; if (cc == 64) { engine.setPedal (val >= 64, later); return; }
        if (const int want = learnTarget.load(); want >= 0 && ! used[(size_t) cc]) { forget (want); ccMap[(size_t) cc] = want; used[(size_t) cc] = true; learnTarget = -1; learned = want; }
        const int p = ccMap[(size_t) cc]; if (p < 0 || p >= kParams) return;
        auto* q = apvts.getParameter (specs()[(size_t) p].id); if (p >= Empty) { if (val >= 64) q->setValueNotifyingHost (q->getValue() > 0.5f ? 0.0f : 1.0f); } else q->setValueNotifyingHost ((float) val / 127.0f);
    }
}

//==== audio ===================================================================
bool AuroraProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet(); const auto mono = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo();
    return (in == mono || in == st) && (out == st || (out == mono && in == mono));
}
void AuroraProcessor::prepareToPlay (double sr, int block)
{
    engine.setSettings (gather (false)); engine.prepare (sr); keyboard.reset(); setLatencySamples (engine.getLatency()); outL.assign ((size_t) std::max (block, 8192), 0); outR = outL;
}
Settings AuroraProcessor::gather (bool bypass) const
{
    auto v = [this] (int p) { return raw[(size_t) p]->load (std::memory_order_relaxed); }; Settings s; if (bypass) { s.original = 1; return s; }
    s.original = v (Original); s.fix = v (Fix); s.formant = v (Formant); s.glide = v (Glide) * 0.001f; s.human = v (Human); s.width = v (Width); s.volume = v (Volume) * v (Volume) * 2.0408f; s.passThrough = v (Empty) < 0.5f; s.freeze = v (Freeze) > 0.5f; return s;
}

void AuroraProcessor::run (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi, bool bypass)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels(); if (n == 0 || buf.getNumChannels() == 0) return;
    // con la cancion corriendo, las notas esperan lo mismo que la voz y todo cae en su lugar; en vivo entran de inmediato
    int later = 0; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (pos->getIsPlaying()) later = engine.getNoteDelay();
    engine.setSettings (gather (bypass)); keyboard.processNextMidiBuffer (midi, 0, n, true); if (bypass) engine.allOff();

    auto it = midi.cbegin(); int at = 0;
    while (at < n)
    {
        while (it != midi.cend() && (*it).samplePosition <= at) { if (! bypass) handle ((*it).getMessage(), later); ++it; }
        int to = std::min (n, at + (int) outL.size()); if (it != midi.cend()) to = std::min (to, std::max (at + 1, (*it).samplePosition));
        const float* a = ins > 0 ? buf.getReadPointer (0, at) : outL.data(); const float* b = ins > 1 ? buf.getReadPointer (1, at) : a; if (ins == 0) std::fill (outL.begin(), outL.end(), 0.0f);
        engine.process (a, b, outL.data(), outR.data(), to - at);
        if (outs > 1) { buf.copyFrom (0, at, outL.data(), to - at); buf.copyFrom (1, at, outR.data(), to - at); } else for (int i = 0; i < to - at; ++i) buf.setSample (0, at + i, 0.5f * (outL[(size_t) i] + outR[(size_t) i]));
        at = to;
    }
    for (; it != midi.cend(); ++it) if (! bypass) handle ((*it).getMessage(), later);
    for (int c = std::max (1, outs); c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    midi.clear(); level = std::max (buf.getMagnitude (0, n), level.load() * 0.9f);
}

//==== guardar con el proyecto =================================================
void AuroraProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); t.setProperty ("cc", mapToString(), nullptr); juce::MemoryOutputStream os (out, false); t.writeToStream (os);
}
void AuroraProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0) return;
    auto t = juce::ValueTree::readFromData (data, (size_t) size); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return;
    if (t.hasProperty ("cc")) mapFromString (t["cc"].toString());
    t.removeProperty ("cc", nullptr); apvts.replaceState (t);
}

juce::AudioProcessorEditor* AuroraProcessor::createEditor() { return new AuroraEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AuroraProcessor(); }
