// Pruebas del plugin completo. Uso: prueba voz.wav carpeta [base] [otravoz.wav: graba el video]
#include "../src/Editor.h"
#include <iostream>
using namespace aurora; using M = juce::MidiMessage;
static int fails = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "OK    " : "FALLA ") << what << std::endl; fails += ! ok; }
struct Head : juce::AudioPlayHead { bool play = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (play); return p; } };
static void save (const juce::Image& i, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out (argv[2]); const int base = argc > 3 ? juce::String (argv[3]).getIntValue() : 60; juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (argv[1]))); juce::AudioBuffer<float> v (1, (int) rd->lengthInSamples); rd->read (&v, 0, v.getNumSamples(), 0, true, false); v.applyGain (0.8f / v.getMagnitude (0, v.getNumSamples())); const double sr = rd->sampleRate;

    AuroraProcessor p; Head head; p.setPlayHead (&head); p.resetMap(); p.prepareToPlay (sr, 512); const int L = p.getLatencySamples(); check (L > 0, "latencia avisada: " + juce::String (1000.0 * L / sr, 1) + " ms");
    auto block = [&] (AuroraProcessor& q, int at, int n, juce::MidiBuffer m = {}) { juce::AudioBuffer<float> b (2, n); for (int i = 0; i < n; ++i) { const float s = at + i < v.getNumSamples() && at + i >= 0 ? v.getSample (0, at + i) : 0; b.setSample (0, i, s); b.setSample (1, i, s); } q.processBlock (b, m); return b; };
    { float d = 0; for (int a = 0; a + 512 < v.getNumSamples(); a += 512) { auto b = block (p, a, 512); for (int i = 0; i < 512; ++i) if (a + i >= L) d = std::max (d, std::abs (b.getSample (0, i) - v.getSample (0, a + i - L))); } check (d < 1e-4f, "sin notas pasa la voz intacta (" + juce::String (d, 6) + ")"); }
    p.setParam (Empty, 1); { float e = 0; for (int a = 0; a < 90000; a += 512) { auto b = block (p, a, 512); if (a > 45000) e = std::max (e, b.getMagnitude (0, 512)); } check (e < 0.001f, "opcion silencio"); }
    // la nota cae en el mismo lugar que la voz cuando corre la cancion
    { p.prepareToPlay (sr, 512); int first = -1; for (int a = 0; a < 120000 && first < 0; a += 512) { juce::MidiBuffer m; if (a == 51200) m.addEvent (M::noteOn (1, base, 0.9f), 100); auto b = block (p, a, 512, m); for (int i = 0; i < 512 && first < 0; ++i) if (std::abs (b.getSample (0, i)) > 0.0002f) first = a + i; } const double ms = 1000.0 * (first - L - 51300) / sr; check (ms > -1 && ms < 25, "la nota cae a tiempo con la voz (" + juce::String (ms, 1) + " ms)"); }
    { head.play = false; p.prepareToPlay (sr, 512); int first = -1; for (int a = 0; a < 120000 && first < 0; a += 512) { juce::MidiBuffer m; if (a == 51200) m.addEvent (M::noteOn (1, base, 0.9f), 100); auto b = block (p, a, 512, m); for (int i = 0; i < 512 && first < 0; ++i) if (std::abs (b.getSample (0, i)) > 0.0002f) first = a + i; } const double ms = 1000.0 * (first - 51300) / sr; check (ms > -1 && ms < 25, "en vivo la tecla entra de inmediato (" + juce::String (ms, 1) + " ms)"); head.play = true; }
    p.setParam (Empty, 0);
    // MIDI
    auto cc = [&] (AuroraProcessor& q, int c, int x) { juce::MidiBuffer m; m.addEvent (M::controllerEvent (1, c, x), 0); block (q, 0, 64, m); };
    { bool ok = true; for (int k = 0; k <= Volume; ++k) { p.beginWizardMemory(); p.beginLearn (k); cc (p, 40 + k, 10); ok = ok && p.ccFor (k) == 40 + k; cc (p, 40 + k, 127); ok = ok && std::abs (p.getParam (k) - specs()[(size_t) k].hi) < 0.01f * specs()[(size_t) k].hi; } check (ok, "MIDI Learn en todas las perillas"); }
    { juce::MemoryBlock mb; p.setParam (Human, 0.25f); p.getStateInformation (mb); AuroraProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); check (std::abs (q.getParam (Human) - 0.25f) < 0.001f && q.ccFor (Fix) == 41, "el proyecto se vuelve a abrir igual"); q.setStateInformation ("basura", 6); check (true, "estado corrupto no truena"); }
    // maltrato
    { juce::Random r (5); bool bad = false; float pk = 0; for (int k = 0; k < 400; ++k) { if (k % 40 == 0) { const double rs[] = { 44100, 192000, 22050, 96000, 48000 }; p.prepareToPlay (rs[(k / 40) % 5], 512); } for (int q = 0; q < Volume; ++q) if (r.nextInt (6) == 0) { const auto& s = specs()[(size_t) q]; p.setParam (q, s.lo + (s.hi - s.lo) * r.nextFloat()); }
        juce::MidiBuffer m; const int n = 1 + r.nextInt (1500); for (int j = 0; j < 4; ++j) { const int t = r.nextInt (128); if (r.nextInt (3)) m.addEvent (M::noteOn (1, t, r.nextFloat()), r.nextInt (n)); else m.addEvent (r.nextBool() ? M::noteOff (1, t) : M::allNotesOff (1), r.nextInt (n)); } if (r.nextInt (5) == 0) m.addEvent (M::pitchWheel (1, r.nextInt (16384)), 0); if (r.nextInt (9) == 0) m.addEvent (M::controllerEvent (1, 64, r.nextInt (128)), 0); head.play = r.nextBool();
        auto b = block (p, r.nextInt (v.getNumSamples()), n, m); for (int i = 0; i < n; ++i) bad = bad || ! std::isfinite (b.getSample (0, i)); pk = std::max (pk, b.getMagnitude (0, n)); } check (! bad && pk <= 1.5f, "aguanta maltrato (pico " + juce::String (pk, 2) + ")"); head.play = true; }
    { AuroraProcessor q; juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::mono()); l.outputBuses.add (juce::AudioChannelSet::mono()); check (q.setBusesLayout (l), "pista mono"); q.prepareToPlay (48000, 256); juce::AudioBuffer<float> b (1, 256); b.clear(); juce::MidiBuffer m; q.processBlock (b, m); }

    // funciones y presets
    for (int k = 0; k < kParams; ++k) p.setParam (k, specs()[(size_t) k].def); p.resetMap();
    { p.beginWizardMemory(); p.beginLearn (Freeze); cc (p, 60, 127); const bool on = p.getParam (Freeze) > 0.5f; cc (p, 60, 0); cc (p, 60, 127); check (on && p.getParam (Freeze) < 0.5f, "Congelar con un boton del controlador"); p.resetMap(); }
    { p.prepareToPlay (sr, 512); p.setParam (Freeze, 0); float e = 0; int at = 0; for (int k = 0; k < 700; ++k, at += 512) { juce::MidiBuffer m; if (k == 20) for (int x : { base, base + 4 }) m.addEvent (M::noteOn (1, x, 0.9f), 0); if (at > sr * 2.6 && at < sr * 2.62) p.setParam (Freeze, 1); auto b = block (p, k * 512 < sr * 2.9 ? at : v.getNumSamples() + 1, 512, m); if (k > 650) e = std::max (e, b.getMagnitude (0, 512)); } check (e > 0.05f && p.engine.uiFrozen, "Congelar sostiene sin voz (" + juce::String (e, 2) + ")"); p.setParam (Freeze, 0); }
    { juce::Random r (9); bool bad = false; for (int k = 0; k < 500; ++k) { if (k % 50 == 0) { const double rs[] = { 44100, 192000, 22050, 96000, 48000 }; p.prepareToPlay (rs[(k / 50) % 5], 512); } for (int q : { (int) Freeze, (int) Empty }) if (r.nextInt (12) == 0) p.setParam (q, (float) r.nextInt (2)); juce::MidiBuffer m; const int n = 1 + r.nextInt (1500); for (int j = 0; j < 3; ++j) { const int t = r.nextInt (128); if (r.nextInt (3)) m.addEvent (M::noteOn (1, t, r.nextFloat()), r.nextInt (n)); else m.addEvent (M::noteOff (1, t), r.nextInt (n)); } auto b = block (p, r.nextInt (v.getNumSamples()), n, m); for (int i = 0; i < n; ++i) bad = bad || ! std::isfinite (b.getSample (0, i)); } check (! bad, "aguanta maltrato con las funciones"); }
    for (int k = 0; k < kParams; ++k) p.setParam (k, specs()[(size_t) k].def); p.prepareToPlay (sr, 512);

    const auto cfg = p.settingsFolder().getChildFile ("tamano.txt"); cfg.deleteFile();
    { std::unique_ptr<AuroraEditor> e (dynamic_cast<AuroraEditor*> (p.createEditor())); check (e->getWidth() == 280 && e->getHeight() == 420, "abre en 280 x 420"); e->setSize (360, 540); } { std::unique_ptr<AuroraEditor> e (dynamic_cast<AuroraEditor*> (p.createEditor())); check (e->getWidth() == 360, "recuerda el tamano"); } cfg.deleteFile();
    std::unique_ptr<AuroraEditor> ed (dynamic_cast<AuroraEditor*> (p.createEditor())); ed->setTheme (true, false);
    auto play = [&] (std::vector<int> notes, int from) { for (int k = 0; k < 40; ++k) { juce::MidiBuffer m; if (k == 0) { m.addEvent (M::allNotesOff (1), 0); for (int x : notes) m.addEvent (M::noteOn (1, x, 0.9f), 1); } block (p, from + k * 1470, 1470, m); ed->timerCallback(); juce::Thread::sleep (30); } }; const int from = (int) (sr * 1.2);
    auto shot = [&] (const char* n) { save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), out.getChildFile (n)); };
    if (argc > 4)                                                                  // para la tarjeta de Firmament
    {
        static double clk; clk = 1000; testClock = [] { return clk; }; ed->stopTimerForFilm(); int at = from; for (int k = -20; k < 56; ++k) { for (int q = 0; q < 2; ++q) { juce::MidiBuffer m; if (k == -20 && q == 0) for (int x : { 0, 4, 7 }) m.addEvent (M::noteOn (1, base + x, 0.9f), 1); block (p, at, (int) (sr * 0.035), m); at += (int) (sr * 0.035); if (at > v.getNumSamples() - 9000) at = from; clk += 0.035; ed->timerCallback(); } if (k >= 0) save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.6f), out.getChildFile ("c" + juce::String (k + 1).paddedLeft ('0', 2) + ".png")); } return 0;
    }
    play ({ base, base + 4, base + 7 }, from); shot ("f0.png"); play ({ base }, from); shot ("f1.png"); ed->openEmpty(); shot ("f2.png"); ed->pop.close(); ed->startWizard(); cc (p, 33, 90); ed->timerCallback(); ed->timerCallback(); p.setParam (Freeze, 1); ed->setTheme (false, false); play ({ base, base + 4, base + 7, base + 12 }, from); shot ("f3.png");

    std::cout << (fails ? "HAY FALLAS " : "TODO BIEN ") << fails << std::endl; return fails;
}
