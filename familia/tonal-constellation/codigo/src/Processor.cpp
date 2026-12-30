#include "Processor.h"
#include "Editor.h"
using namespace tonal;
const char* const tonal::presetGroups[3] = { "Naturales", "Pop y EDM", "Efecto" };

const std::vector<Spec>& tonal::specs()
{
    static const std::vector<Spec> s { { "velocidad", "Velocidad", 0, 400, 40, Unit::ms, {} }, { "humano", "Humano", 0, 1, 0.35f, Unit::percent, {} }, { "vibrato", "Vibrato", 0, 2, 1, Unit::percent, {} }, { "tolerancia", "Tolerancia", 0, 50, 10, Unit::cents, {} }, { "formante", "Formante", -12, 12, 0, Unit::semis, {} }, { "mezcla", "Mezcla", 0, 1, 1, Unit::percent, {} }, { "volumen", "Volumen", 0, 1, 0.7f, Unit::percent, {} },
        { "auto", "Auto", 0, 1, 1, Unit::toggle, {} }, { "manual", "Manual", 0, 1, 0, Unit::toggle, {} }, { "tonica", U8 ("Tónica"), 0, 11, 0, Unit::choice, { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" } }, { "escala", "Escala", 0, 6, 0, Unit::choice, { U8 ("cromática"), "mayor", "menor", U8 ("menor armónica"), "penta mayor", "penta menor", "blues" } },
        { "voz", "Voz", 0, 2, 1, Unit::choice, { "Voz grave", "Voz media", "Voz aguda" } }, { "respuesta", "Respuesta", 0, 1, 1, Unit::choice, { "En vivo", U8 ("Más calidad") } }, { "notasmidi", "Notas MIDI", 0, 1, 0, Unit::toggle, {} } };
    return s;
}
const std::vector<Preset>& tonal::presets()
{
    //                                                                       veloc. humano vibrato toler. form. mezcla
    static const std::vector<Preset> l {
    { 0, "Polar",         "afina sin que nadie lo note",       {  70, 0.55f, 1,     15,    0,    1 } },
    { 0, "Pop natural",   "el punto de partida",               {  40, 0.35f, 1,     10,    0,    1 } },
    { 0, "Vía Láctea",    "suave, para baladas",               { 120, 0.60f, 1,     12,    0,    1 } },
    { 0, "Pulso quieto",  "calma un vibrato exagerado",        {  35, 0.20f, 0.45f, 6,     0,    1 } },
    { 1, "Vega",          "pop brillante y firme",             {  18, 0.20f, 1,     4,     0.4f, 1 } },
    { 1, "Orión",         "coro de EDM, muy derechito",        {  10, 0.10f, 0.8f,  0,     0,    1 } },
    { 1, "Sirio",         "trap: se oye, pero con gusto",      {   6, 0,     0.7f,  0,     0,    1 } },
    { 1, "Gemelos",       "tu voz y su gemela afinada",        {  12, 0.10f, 1,     0,     0.8f, 0.6f } },
    { 2, "Cuásar",        "robótico, notas en escalón",        {   0, 0,     0,     0,     0,    1 } },
    { 2, "Púlsar",        "duro y un poco más chiquito",       {   0, 0,     0,     0,     2.5f, 1 } },
    { 2, "Gigante roja",  "duro, grande y grave",              {   0, 0,     0,     0,    -3.5f, 1 } },
    { 2, "Supernova",     "vibrato al doble, bien dramático",  {  30, 0,     2,     0,     0,    1 } } };
    return l;
}
juce::String tonal::noteName (int m) { return specs()[Root].options[((m % 12) + 12) % 12] + juce::String (m / 12 - 1); }
juce::String tonal::keyName (int r, int s) { return s == 0 ? U8 ("Cromática") : specs()[Root].options[r] + " " + specs()[ScaleType].options[s]; }
uint32_t tonal::scaleMask (int root, int s) { static const std::vector<int> k[] = { { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 4, 7, 9 }, { 0, 3, 5, 7, 10 }, { 0, 3, 5, 6, 7, 10 } }; uint32_t m = 0; for (int i : k[juce::jlimit (0, 6, s)]) m |= 1u << ((root + i) % 12); return m; }
juce::String tonal::showValue (int p, float v)
{
    const auto& s = specs()[(size_t) p]; switch (s.unit) { case Unit::percent: return juce::String (juce::roundToInt (v * 100)) + " %"; case Unit::ms: return juce::String (juce::roundToInt (v)) + " ms"; case Unit::cents: return juce::String (juce::roundToInt (v)) + " cents"; case Unit::semis: { const float q = std::round (v * 10) / 10; return (q > 0 ? "+" : "") + (std::abs (q - std::round (q)) < 0.05f ? juce::String (juce::roundToInt (q)) : juce::String (q, 1)) + " st"; } case Unit::toggle: return v > 0.5f ? U8 ("Sí") : juce::String ("No"); default: return s.options[juce::jlimit (0, s.options.size() - 1, juce::roundToInt (v))]; }
}
static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out; for (int p = 0; p < kParams; ++p)
    {
        const auto& s = specs()[(size_t) p]; const juce::ParameterID id { s.id, 1 }; if (s.unit == Unit::choice) out.add (std::make_unique<juce::AudioParameterChoice> (id, s.name, s.options, (int) s.def)); else if (s.unit == Unit::toggle) out.add (std::make_unique<juce::AudioParameterBool> (id, s.name, s.def > 0.5f));
        else { const bool pc = s.unit == Unit::percent; juce::NormalisableRange<float> r (s.lo, s.hi); if (s.unit == Unit::ms) r.setSkewForCentre (60); out.add (std::make_unique<juce::AudioParameterFloat> (id, s.name, r, s.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return showValue (p, v); }).withValueFromStringFunction ([pc] (const juce::String& t) { return t.getFloatValue() * (pc ? 0.01f : 1.0f); }))); }
    }
    return out;
}
TonalProcessor::TonalProcessor() : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), juce::Thread ("Tonal Constellation"), apvts (*this, nullptr, "TONALCONSTELLATION", makeLayout())
{
    for (int p = 0; p < kParams; ++p) raw[(size_t) p] = apvts.getRawParameterValue (specs()[(size_t) p].id); resetMap(); if (const auto f = settingsFolder().getChildFile ("midi.txt"); f.existsAsFile()) mapFromString (f.loadFileAsString()); presetName = "Pop natural"; fifoData.assign (1 << 19, 0.0f); current = std::make_shared<Plan>(); live = current; startThread (juce::Thread::Priority::low); startTimer (120);
}
TonalProcessor::~TonalProcessor() { stopTimer(); cancelPendingUpdate(); stopThread (6000); }
void TonalProcessor::setParam (int p, float v) { auto* q = apvts.getParameter (specs()[(size_t) p].id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

//==== escala ==================================================================
void TonalProcessor::setKey (int r, int s) { setParam (Root, (float) r); setParam (ScaleType, (float) s); mask = scaleMask (r, s); }
void TonalProcessor::toggleNote (int pc) { const uint32_t m = mask.load() ^ (1u << (pc % 12)); if ((m & 0xfff) != 0) mask = m & 0xfff; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
bool TonalProcessor::detectKey() { std::array<float, 12> h {}; { const juce::ScopedLock l (lock); h = take.histogram(); } float tot = 0; for (float v : h) tot += v; if (tot < 2.5f) for (size_t i = 0; i < 12; ++i) h[i] += engine.histo[i].load(); int r = 0; bool m = false; if (! Take::key (h, r, m)) return false; setKey (r, m ? 2 : 1); return true; }

//==== presets =================================================================
void TonalProcessor::applyPreset (int i) { const auto& q = presets()[(size_t) juce::jlimit (0, (int) presets().size() - 1, i)]; for (int p = 0; p < kDials; ++p) setParam (p, q.v[(size_t) p]); presetName = U8 (q.name); }        // el tono de tu rola y tus correcciones no se tocan
bool TonalProcessor::saveUser (const juce::File& f) { juce::XmlElement x ("constelacion"); x.setAttribute ("version", 1); for (int p = 0; p < kDials; ++p) x.setAttribute (specs()[(size_t) p].id, (double) getParam (p)); f.getParentDirectory().createDirectory(); if (! x.writeTo (f)) return false; presetName = f.getFileNameWithoutExtension(); return true; }
bool TonalProcessor::loadUser (const juce::File& f) { auto x = juce::parseXML (f); if (x == nullptr || ! x->hasTagName ("constelacion")) return false; for (int p = 0; p < kDials; ++p) { const auto& s = specs()[(size_t) p]; const auto v = (float) x->getDoubleAttribute (s.id, s.def); setParam (p, std::isfinite (v) ? juce::jlimit (s.lo, s.hi, v) : s.def); } presetName = f.getFileNameWithoutExtension(); return true; }

//==== guardar en el proyecto ==================================================
static void writeTake (const Take& t, juce::OutputStream& o)
{
    const int64_t n = t.length(); o.writeInt (1); o.writeInt64 (n); for (int64_t i = 0; i < n;) { int64_t j = i; const bool k = t.frames[(size_t) i].known; while (j < n && t.frames[(size_t) j].known == k) ++j; o.writeCompressedInt ((int) (j - i)); o.writeBool (k); if (k) { for (int64_t q = i; q < j; ++q) o.writeShort ((short) juce::roundToInt (t.frames[(size_t) q].midi * 200)); for (int64_t q = i; q < j; ++q) o.writeByte ((char) juce::jlimit (0, 255, juce::roundToInt (std::sqrt (std::min (1.0f, t.frames[(size_t) q].rms)) * 255))); } i = j; }
    o.writeInt ((int) t.notes.size()); for (auto& a : t.notes) { o.writeInt (a.id); o.writeInt64 (a.a); o.writeCompressedInt ((int) a.size()); for (float v : { a.centre, a.dest, a.centro, a.deriva, a.vibrato, a.trans, a.formant, a.gain }) o.writeFloat (v); o.writeBool (a.lock); o.writeCompressedInt ((int) a.line.size()); for (float v : a.line) o.writeShort (std::isfinite (v) ? (short) juce::jlimit (-32000, 32000, juce::roundToInt (v * 500)) : (short) -32768); } o.writeInt (t.nextId);
}
static bool readTake (Take& t, juce::InputStream& in)
{
    if (in.readInt() != 1) return false; const auto n = in.readInt64(); if (n < 0 || n > 200 * 7300) return false; std::vector<Frame> fr ((size_t) n + 400); for (int64_t i = 0; i < n;) { if (in.isExhausted()) return false; const int m = in.readCompressedInt(); const bool k = in.readBool(); if (m <= 0 || i + m > n) return false; if (k) { for (int q = 0; q < m; ++q) { auto& f = fr[(size_t) (i + q)]; f.midi = juce::jlimit (0.0f, 130.0f, (float) in.readShort() / 200); f.known = true; } for (int q = 0; q < m; ++q) { const float v = (float) (juce::uint8) in.readByte() / 255; fr[(size_t) (i + q)].rms = v * v; } } i += m; }
    const int k = in.readInt(); if (k < 0 || k > 200000) return false; std::vector<Note> l; int64_t last = 0; for (int i = 0; i < k; ++i) { if (in.isExhausted()) return false; Note a; a.id = in.readInt(); a.a = in.readInt64(); a.b = a.a + in.readCompressedInt(); for (float* v : { &a.centre, &a.dest, &a.centro, &a.deriva, &a.vibrato, &a.trans, &a.formant, &a.gain }) { *v = in.readFloat(); if (! std::isfinite (*v)) return false; } a.lock = in.readBool(); const int m = in.readCompressedInt(); if (m < 0 || m > 200 * 7300 || a.a < last || a.b <= a.a || a.b > n + 200) return false; for (int q = 0; q < m; ++q) { const int v = in.readShort(); a.line.push_back (v == -32768 ? std::numeric_limits<float>::quiet_NaN() : (float) v / 500); } last = a.b; l.push_back (std::move (a)); } const int id = in.readInt(); t.frames = std::move (fr); t.notes = std::move (l); t.nextId = std::max (1, id); for (auto& q : t.notes) t.nextId = std::max (t.nextId, q.id + 1); ++t.version; return true;
}
void TonalProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto t = apvts.copyState(); t.setProperty ("version", 1, nullptr); t.setProperty ("preset", presetName, nullptr); t.setProperty ("cc", mapToString(), nullptr); t.setProperty ("notas", (int) mask.load(), nullptr); juce::MemoryOutputStream raw2; { const juce::ScopedLock l (lock); writeTake (take, raw2); } juce::MemoryBlock z; { juce::MemoryOutputStream zo (z, false); juce::GZIPCompressorOutputStream g (zo, 6); g.write (raw2.getData(), raw2.getDataSize()); } t.setProperty ("toma", juce::var (z), nullptr); juce::MemoryOutputStream os (out, false); t.writeToStream (os);
}
void TonalProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0) return; auto t = juce::ValueTree::readFromData (data, (size_t) size); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; presetName = t["preset"].toString(); if (t.hasProperty ("cc")) mapFromString (t["cc"].toString()); const int m = (int) t.getProperty ("notas", 0xfff) & 0xfff; mask = m != 0 ? (uint32_t) m : 0xfffu;
    if (auto* b = t["toma"].getBinaryData()) { juce::MemoryInputStream mi (*b, false); juce::GZIPDecompressorInputStream g (&mi, false); juce::MemoryOutputStream all; all.writeFromInputStream (g, 64 << 20); juce::MemoryInputStream in (all.getData(), all.getDataSize(), false); const juce::ScopedLock l (lock); Take fresh; fresh.prepare (take.rate()); if (readTake (fresh, in)) { fresh.version = take.version + 1; fresh.data = take.data + 1; take = std::move (fresh); undoList.clear(); redoList.clear(); } }
    t.removeProperty ("cc", nullptr); t.removeProperty ("toma", nullptr); apvts.replaceState (t); ++takeVersion; rebuildPlan(); readTrack();
}

//==== MIDI ====================================================================
void TonalProcessor::resetMap() { for (auto& c : ccMap) c = -1; for (int i = 0; i < kDials; ++i) { ccMap[(size_t) (21 + i)] = i; ccMap[(size_t) (70 + i)] = i; } ccMap[7] = Volume; }
juce::String TonalProcessor::mapToString() const { juce::StringArray a; for (int c = 0; c < 128; ++c) if (const int t = ccMap[(size_t) c]; t >= 0 && t < kParams) a.add (juce::String (c) + "=" + specs()[(size_t) t].id); return a.joinIntoString (" "); }
void TonalProcessor::mapFromString (const juce::String& t) { for (auto& c : ccMap) c = -1; for (auto& tok : juce::StringArray::fromTokens (t, " \r\n", "")) { const int cc = tok.upToFirstOccurrenceOf ("=", false, false).getIntValue(); const auto id = tok.fromFirstOccurrenceOf ("=", false, false); if (juce::isPositiveAndBelow (cc, 128)) for (int p = 0; p < kParams; ++p) if (id == specs()[(size_t) p].id) ccMap[(size_t) cc] = p; } }
void TonalProcessor::saveMapAsDefault() { settingsFolder().createDirectory(); settingsFolder().getChildFile ("midi.txt").replaceWithText (mapToString()); }
void TonalProcessor::handle (const juce::MidiMessage& m, bool pl)
{
    const int later = pl ? std::max (0, engine.getLatency() - (int) (rate * 0.15)) : 0; if (m.isNoteOn()) { ++midiCount; engine.noteOn (m.getNoteNumber(), later); } else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber(), later); else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    else if (m.isController()) { const int cc = m.getControllerNumber(), val = m.getControllerValue(); if (cc >= 120) return; ++midiCount; if (const int want = learnTarget.load(); want >= 0 && ! used[(size_t) cc]) { forget (want); ccMap[(size_t) cc] = want; used[(size_t) cc] = true; learnTarget = -1; learned = want; } const int p = ccMap[(size_t) cc]; if (p < 0 || p >= kParams) return; float v = (float) val / 127.0f; if (p == Formant) v = (juce::jlimit (-12.0f, 12.0f, std::round ((float) (val - 64) / 63.5f * 12)) + 12) / 24; apvts.getParameter (specs()[(size_t) p].id)->setValueNotifyingHost (v); }
}

//==== audio ===================================================================
bool TonalProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet(); const auto mono = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo(); return (in == mono || in == st) && (out == st || (out == mono && in == mono)); }
void TonalProcessor::prepareToPlay (double sr, int block)
{
    ready = false; rate = sr; blockNow = std::max (block, 64); { const juce::ScopedLock l (lock); if (take.rate() != sr) { take.prepare (sr); } } engine.setSettings (gather()); engine.prepare (sr); latencyFor = juce::roundToInt (getParam (Voice)) * 2 + (isOn (Quality) ? 1 : 0); setLatencySamples (engine.getLatency()); tl.assign ((size_t) std::max (block, 8192), 0); tr = tl; lastPos = -1; ++generation; ready = true; readTrack();
}
Settings TonalProcessor::gather() const { auto v = [this] (int p) { return raw[(size_t) p]->load (std::memory_order_relaxed); }; Settings s; const bool org = hearOriginal.load(); s.autoOn = v (AutoOn) > 0.5f && ! org; s.manualOn = v (ManualOn) > 0.5f && ! org; s.midi = v (MidiNotes) > 0.5f; s.quality = v (Quality) > 0.5f; s.speed = v (Speed) < 0.5f ? 0.0f : v (Speed) * 0.001f; s.human = v (Human); s.vibrato = v (Vibrato); s.tolerance = v (Tolerance) * 0.01f; s.formant = std::abs (v (Formant)) < 0.005f || org ? 0.0f : v (Formant); s.mix = v (Mix); s.volume = v (Volume) * v (Volume) * 2.0408163f; s.notes = mask.load(); s.voice = juce::roundToInt (v (Voice)); return s; }
void TonalProcessor::capture (const float* a, const float* b, int n, int64_t pos)
{
    if (n <= 0 || pos < 0 || fifo.getFreeSpace() < n || chunkFifo.getFreeSpace() < 2) return; int s1, n1, s2, n2; fifo.prepareToWrite (n, s1, n1, s2, n2); for (int i = 0; i < n1; ++i) fifoData[(size_t) (s1 + i)] = 0.5f * (a[i] + b[i]); for (int i = 0; i < n2; ++i) fifoData[(size_t) (s2 + i)] = 0.5f * (a[n1 + i] + b[n1 + i]); fifo.finishedWrite (n1 + n2); chunkFifo.prepareToWrite (1, s1, n1, s2, n2); chunks[(size_t) (n1 > 0 ? s1 : s2)] = { pos, n }; chunkFifo.finishedWrite (1);
}
void TonalProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels(); if (n == 0 || buf.getNumChannels() == 0) return; if (! ready) { buf.clear(); midi.clear(); return; } bool play = false; double sec = -1; int64_t pos = -1;
    if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto b = p->getBpm(); b.hasValue() && *b > 1) bpm = *b; if (auto ts = p->getTimeSignature(); ts.hasValue()) beats = juce::jlimit (1, 16, ts->numerator); play = p->getIsPlaying(); if (auto t = p->getTimeInSamples(); t.hasValue() && play) { pos = *t; sec = (double) pos / rate; if (auto q = p->getPpqPosition(); q.hasValue() && *q >= 0) beatSec = sec - *q * 60 / bpm.load(); } } playing = play; playSec = play ? sec : -1.0;
    if (ins == 0) buf.clear(); { const juce::SpinLock::ScopedTryLockType l (planLock); if (l.isLocked() && live != current) { retired.push_back (live); live = current; } } engine.setPlan (live.get()); if (play && pos >= 0 && ! isNonRealtime()) capture (buf.getReadPointer (0), buf.getReadPointer (ins > 1 ? 1 : 0), n, pos);
    auto it = midi.cbegin(); int at = 0; while (at < n)
    {
        while (it != midi.cend() && (*it).samplePosition <= at) { handle ((*it).getMessage(), play); ++it; } int to = std::min (n, at + (int) tl.size()); if (it != midi.cend()) to = std::min (to, std::max (at + 1, (*it).samplePosition)); engine.setSettings (gather()); engine.setTime (play && sec >= 0 ? sec + at / rate : -1.0); const float* a = buf.getReadPointer (0, at); const float* b = ins > 1 ? buf.getReadPointer (1, at) : a; engine.process (a, b, tl.data(), tr.data(), to - at);
        if (outs > 1) { buf.copyFrom (0, at, tl.data(), to - at); buf.copyFrom (1, at, tr.data(), to - at); } else for (int i = 0; i < to - at; ++i) buf.setSample (0, at + i, 0.5f * (tl[(size_t) i] + tr[(size_t) i])); at = to;
    }
    for (; it != midi.cend(); ++it) handle ((*it).getMessage(), play); for (int c = std::max (1, outs); c < buf.getNumChannels(); ++c) buf.clear (c, 0, n); midi.clear();
    if (audFresh.load() && (audGain <= 0 || audAt >= (int) audNow.size())) { const juce::SpinLock::ScopedTryLockType l (audLock); if (l.isLocked()) { audNow.swap (audNext); audAt = 0; audGain = 0; audFresh = false; } } if (audAt < (int) audNow.size()) { const bool off = play || audStop.load() || audFresh.load();     /* lo que sonaba se apaga antes de que entre lo nuevo */ const float st = (float) (1 / (0.008 * rate)), vol = raw[Volume]->load() * raw[Volume]->load() * 2.04f; for (int i = 0; i < n && audAt < (int) audNow.size(); ++i, ++audAt) { const bool end = off || audAt > (int) audNow.size() - (int) (0.012 * rate); audGain = juce::jlimit (0.0f, 1.0f, audGain + (end ? -st : st)); const float v = audNow[(size_t) audAt] * audGain * vol; for (int c = 0; c < outs; ++c) buf.addSample (c, i, v); if (end && audGain <= 0) { audAt = (int) audNow.size(); break; } } }
}

//==== lo que pasa por detras ==================================================
void TonalProcessor::rebuildPlan() { std::shared_ptr<const Plan> p; { const juce::ScopedLock l (lock); p = take.plan(); } std::vector<std::shared_ptr<const Plan>> old; { const juce::SpinLock::ScopedLockType l (planLock); current = p; old.swap (retired); } }
void TonalProcessor::notesChanged (bool tell) { ++takeVersion; rebuildPlan(); if (tell) updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
void TonalProcessor::pushUndo() { const juce::ScopedLock l (lock); undoList.push_back (take.notes); if (undoList.size() > 80) undoList.erase (undoList.begin()); redoList.clear(); }
bool TonalProcessor::undo() { { const juce::ScopedLock l (lock); if (undoList.empty()) return false; redoList.push_back (take.notes); take.notes = undoList.back(); undoList.pop_back(); ++take.version; } notesChanged(); return true; }
bool TonalProcessor::redo() { { const juce::ScopedLock l (lock); if (redoList.empty()) return false; undoList.push_back (take.notes); take.notes = redoList.back(); redoList.pop_back(); ++take.version; } notesChanged(); return true; }
void TonalProcessor::audition (int id, float dest) { wantNote = id; wantDest = dest; audStop = false; wantAudition = true; notify(); }
void TonalProcessor::stopAudition() { audStop = true; wantAudition = false; }
void TonalProcessor::renderAudition()
{
    std::vector<float> in; Plan pl; int skip = 0; const double sr = rate; { const juce::ScopedLock l (lock); auto* q = take.find (wantNote); if (q == nullptr) return; Note k = *q; k.dest = wantDest; const double a = std::max (0.0, k.a * kHop - 0.12), b = std::min (k.b * kHop + 0.05, k.a * kHop + 1.8); if (! take.hasAudio (a + 0.06, b - 0.05)) return; const int64_t s0 = (int64_t) (a * sr); in.resize ((size_t) ((b - a) * sr)); for (size_t i = 0; i < in.size(); ++i) in[i] = take.sample (s0 + (int64_t) i); skip = (int) ((k.a * kHop - 0.02 - a) * sr); const auto sh = take.shape (k); pl.any = true; pl.first = (int64_t) std::floor (a / kHop) - 2; pl.cells.assign ((size_t) ((b - a) / kHop) + 80, {}); for (size_t i = 0; i < pl.cells.size(); ++i) { const int o = juce::jlimit (0, (int) k.size() - 1, (int) (pl.first + (int64_t) i - k.a)); auto& c = pl.cells[i]; c.shift = Take::target (k, sh, o) - (k.centre + sh.slow[(size_t) o] + sh.fast[(size_t) o]); c.formant = k.formant; c.gain = std::pow (10.0f, k.gain / 20); c.edited = 1; } }
    if (second == nullptr) second = std::make_unique<Engine>(); Settings s; s.autoOn = false; s.manualOn = true; s.quality = false; s.voice = 0; second->setSettings (s); second->setPlan (&pl); second->prepare (sr); const int L = second->getLatency(); const double t0 = std::max (0.0, (double) (int64_t) (std::max (0.0, (double) (pl.first + 2) * kHop) * sr) / sr); in.resize (in.size() + (size_t) L, 0.0f); std::vector<float> o (in.size()), o2 (in.size()); for (size_t i = 0; i < in.size(); i += 256) { second->setTime (t0 + (double) i / sr); second->process (&in[i], &in[i], &o[i], &o2[i], (int) std::min<size_t> (256, in.size() - i)); }
    std::vector<float> res (o.begin() + std::min<long> ((long) o.size(), L + std::max (0, skip)), o.end()); if (! wantAudition.load() && audStop.load()) return; { const juce::SpinLock::ScopedLockType l (audLock); audNext.swap (res); } audFresh = true;
}
void TonalProcessor::run()
{
    int gen = -1; std::vector<float> tmp; while (! threadShouldExit())
    {
        bool worked = false; if (gen != generation.load()) { gen = generation.load(); } if (wantAudition.exchange (false)) { renderAudition(); worked = true; }
        while (chunkFifo.getNumReady() > 0) { int s1, n1, s2, n2; chunkFifo.prepareToRead (1, s1, n1, s2, n2); const Chunk c = chunks[(size_t) (n1 > 0 ? s1 : s2)]; chunkFifo.finishedRead (1); tmp.resize ((size_t) c.n); fifo.prepareToRead (c.n, s1, n1, s2, n2); std::copy_n (fifoData.begin() + s1, n1, tmp.begin()); std::copy_n (fifoData.begin() + s2, n2, tmp.begin() + n1); fifo.finishedRead (n1 + n2); const juce::ScopedLock l (lock); take.write (c.pos, tmp.data(), c.n); if (threadShouldExit()) return; }
        bool did = false, edits = false; { const juce::ScopedLock l (lock); if (take.dirty() && (take.dirtyLength() > 0.4 || ! playing.load())) { const double most = playing.load() && playSec.load() >= 0 ? playSec.load() - 0.10 : 1e12; did = take.analyseSome (most, 3.0); if (did) for (auto& q : take.notes) edits = edits || q.edited(); } } if (did) { ++takeVersion; if (edits) rebuildPlan(); worked = true; }
        if (! worked) wait (25); else if (did) wait (1);
    }
}
bool TonalProcessor::settle (int ms) { for (int i = 0; i < ms / 10; ++i) { bool busy = chunkFifo.getNumReady() > 0 || trackReading; if (! busy) { const juce::ScopedLock l (lock); busy = take.dirty(); } if (! busy) return true; juce::Thread::sleep (10); } return false; }
void TonalProcessor::handleAsyncUpdate() {}
void TonalProcessor::timerCallback()
{
    const int want = juce::roundToInt (getParam (Voice)) * 2 + (isOn (Quality) ? 1 : 0); if (ready && want != latencyFor) { suspendProcessing (true); { const juce::ScopedLock l (getCallbackLock()); engine.setSettings (gather()); engine.prepare (rate); latencyFor = want; } setLatencySamples (engine.getLatency()); suspendProcessing (false); }
    // en REAPER: lee la pista de a poquito, y otra vez cuando algo cambia en ella
    if (trackReading && ready) { if (! reaper.available()) { trackReading = false; return; } const double len = reaper.length(); if (trackAt >= len) { trackReading = false; return; } const int n = (int) (rate * 2); trackBuf.assign ((size_t) n, 0.0f); for (int k = 0; k < 4 && trackAt < len; ++k) { const auto pos = (int64_t) std::llround (trackAt * rate); const int m = (int) std::min<double> (n, (len - trackAt) * rate); if (m <= 0) { trackAt = len; break; } const int r = reaper.read ((double) pos / rate, rate, m, trackBuf.data()); if (r < 0) { trackReading = false; return; } const juce::ScopedLock l (lock); take.write (pos, trackBuf.data(), m); trackAt += (double) m / rate; } notify(); }
    else if (++trackTick >= 8) { trackTick = 0; if (ready && ! playing.load() && reaper.changed()) readTrack(); }
}
juce::AudioProcessorEditor* TonalProcessor::createEditor() { return new TonalEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TonalProcessor(); }
