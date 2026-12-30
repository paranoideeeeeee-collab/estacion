#include "../src/Editor.h"
using namespace cloud;
static int fails = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "OK    " : "FALLA ") << what << std::endl; fails += ! ok; }
static float run (CloudProcessor& p, int blocks, juce::MidiBuffer first = {}) { juce::AudioBuffer<float> b (2, 512); float m = 0; for (int i = 0; i < blocks; ++i) { juce::MidiBuffer mm; if (i == 0) mm = first; p.processBlock (b, mm); m = std::max (m, b.getMagnitude (0, 512)); } return m; }
static void shot (juce::Component& c, const char* f, float scale = 2) { auto im = c.createComponentSnapshot (c.getLocalBounds(), true, scale); juce::File o (juce::File::getCurrentWorkingDirectory().getChildFile (f)); o.deleteFile(); juce::FileOutputStream s (o); juce::PNGImageFormat().writeImageToStream (im, s); }
int main (int argc, char**)
{
    juce::ScopedJuceInitialiser_GUI gui; using M = juce::MidiMessage;
    auto on = [] (int n) { juce::MidiBuffer m; m.addEvent (M::noteOn (1, n, 0.8f), 10); return m; }; auto off = [] (int n) { juce::MidiBuffer m; m.addEvent (M::noteOff (1, n), 0); return m; }; auto cc = [] (int c, int v) { juce::MidiBuffer m; m.addEvent (M::controllerEvent (1, c, v), 0); return m; };
    CloudProcessor p; p.settingsFolder().deleteRecursively(); p.resetMap(); p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    check (run (p, 20) < 1e-6f, "silencio sin notas"); check (run (p, 60, on (60)) > 0.05f, "suena"); run (p, 1200, off (60)); check (run (p, 20) < 0.002f, "se apaga");

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("cloud_prueba"); dir.createDirectory();
    juce::AudioBuffer<float> tone (1, 66150); for (int i = 0; i < 66150; ++i) { double t = i / 44100.0; tone.setSample (0, i, (float) (0.4 * std::sin (2 * kPi * 220 * t) + 0.2 * std::sin (2 * kPi * 440 * t))); }
    auto save = [&] (juce::AudioFormat& fmt, const char* n) { auto f = dir.getChildFile (U8 (n)); f.deleteFile(); std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (f), 44100, 1, 16, {}, 0)); w->writeFromAudioSampleBuffer (tone, 0, 66150); return f; };
    juce::WavAudioFormat wav; juce::AiffAudioFormat aif; juce::FlacAudioFormat fl; juce::OggVorbisAudioFormat og; std::vector<juce::File> files { save (wav, "la canción ñ.wav"), save (aif, "t.aiff"), save (fl, "t.flac"), save (og, "t.ogg") }; if (auto m = dir.getChildFile ("t.mp3"); m.existsAsFile()) files.push_back (m);
    for (auto& f : files) { auto e = p.loadFile (f); check (e.isEmpty() && (int) p.getParam (Root) == 57 && run (p, 40, on (57)) > 0.05f, "carga, afina y suena " + f.getFileExtension()); run (p, 4, off (57)); }
    dir.getChildFile ("malo.wav").replaceWithText ("hola"); auto keep = p.currentSample(); check (p.loadFile (dir.getChildFile ("malo.wav")).isNotEmpty() && p.currentSample() == keep, "archivo malo no estorba");

    // MIDI Learn en todas las perillas
    bool all = true; for (int i = 0; i < kParams; ++i) { const int c = 80 + i % 38; if (c == 64) continue; p.beginWizardMemory(); p.beginLearn (i); run (p, 1, cc (c, 127)); all = all && p.learned == i && p.ccFor (i) == c && p.learnTarget == -1; if (i != Hold && i != Mode && i != Mono) all = all && std::abs (p.getParam (i) - specs()[(size_t) i].hi) < 0.01f; } check (all, "MIDI Learn conecta y mueve las " + juce::String (kParams) + " funciones");
    p.resetMap(); p.setParam (Hold, 0); run (p, 1, cc (74, 0)); check (p.getParam (Pump) == 0, "CC 74 = Bombeo de fabrica"); run (p, 1, cc (1, 127)); check (p.getParam (Riser) > 0.99f, "rueda de modulacion = Subida"); run (p, 1, cc (1, 0));
    p.beginWizardMemory(); p.beginLearn (Hold); run (p, 1, cc (50, 127)); run (p, 1, cc (50, 0)); run (p, 1, cc (50, 127)); check (p.getParam (Hold) < 0.5f, "un boton alterna Hold"); run (p, 1, cc (50, 0)); const auto map = p.mapToString();

    // deshacer
    p.applyPreset (0); p.applyPreset (18); const float d0 = p.getParam (Density); p.surprise(); check (p.presetName == "Azar", "azar"); p.undo(); check (p.getParam (Density) == d0 && p.presetName == "Supercelda", "deshacer regresa el sonido"); p.redo(); check (p.presetName == "Azar", "rehacer");

    // grabar lo que entra: se vuelve el sample
    {
        CloudProcessor q; check (q.getMainBusNumInputChannels() == 2 && q.getTotalNumOutputChannels() == 2, "tiene entrada"); q.setPlayConfigDetails (2, 2, 48000, 512); q.prepareToPlay (48000, 512); double f = 0; auto corre = [&] (int bloques, float a, juce::MidiBuffer m0 = {}) { float sale = 0; for (int k = 0; k < bloques; ++k) { juce::AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { f += 330.0 / 48000; for (int c = 0; c < 2; ++c) b.setSample (c, i, a * (float) std::sin (2 * kPi * f)); } juce::MidiBuffer m; if (k == 0) m = m0; q.processBlock (b, m); sale = std::max (sale, b.getMagnitude (0, 512)); juce::Thread::sleep (1); } return sale; };
        const auto antes = q.currentSample(); check (corre (20, 0.5f) < 1e-6f, "lo que entra no se cuela a la salida"); check (q.startRecording().isEmpty(), "empieza a grabar"); corre (50, 0); check (q.recordedSeconds() == 0, "espera al primer sonido"); corre (100, 0.5f); check (std::abs (q.recordedSeconds() - 1.0667 - 0.06) < 0.02, "graba lo que entra (" + juce::String (q.recordedSeconds(), 3) + " s)"); corre (100, 0); const auto e = q.finishRecording(); auto s = q.currentSample(); check (e.isEmpty() && s != antes && s->name.startsWith ("Toma "), "al parar queda cargada: " + s->name); check (std::abs (s->audio.length() / 48000.0 - 1.13) < 0.03, "sin silencio en las orillas (" + juce::String (s->audio.length() / 48000.0, 3) + " s)"); check ((int) q.getParam (Root) == 64, "y afinada"); check (corre (60, 0, on (64)) > 0.03f, "y la nube la toca");
        std::unique_ptr<juce::AudioFormatReader> r (q.formats.createReaderFor (q.lastTake)); check (r != nullptr && r->bitsPerSample == 24 && r->lengthInSamples > 100000, "toma WAV completa en Tomas"); r = nullptr; q.lastTake.deleteFile(); juce::MemoryBlock st; q.getStateInformation (st); CloudProcessor z; z.setStateInformation (st.getData(), (int) st.getSize()); check (z.currentSample()->audio.length() == s->audio.length() && z.currentSample()->name == s->name, "la toma viaja dentro del proyecto aunque borres el archivo");
        q.startRecording(); corre (30, 0); check (q.finishRecording().isNotEmpty() && q.currentSample() == s, "si no entra nada, avisa y deja el sample que estaba"); q.startRecording(); corre (10, 0.3f); q.prepareToPlay (44100, 512); check (! q.isRecording(), "cambiar el audio cierra la toma"); q.lastTake.deleteFile();
        using B = juce::AudioChannelSet; for (auto in : { B::disabled(), B::mono(), B::stereo() }) { CloudProcessor w; juce::AudioProcessor::BusesLayout l; l.inputBuses.add (in); l.outputBuses.add (B::stereo()); bool ok = w.setBusesLayout (l); w.setRateAndBufferSizeDetails (48000, 512); w.prepareToPlay (48000, 512); const auto e2 = w.startRecording(); ok = ok && e2.isNotEmpty() == in.isDisabled(); for (int k = 0; k < 60; ++k) { juce::AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, c < in.size() ? 0.3f * (float) std::sin (0.03 * (k * 512 + i)) : 0.0f); juce::MidiBuffer m; w.processBlock (b, m); juce::Thread::sleep (1); } if (! in.isDisabled()) { ok = ok && w.finishRecording().isEmpty(); auto s2 = w.currentSample(); ok = ok && s2->audio.length() > 20000 && std::abs (s2->audio.l[9000] - s2->audio.r[9000]) < 1e-4f; w.lastTake.deleteFile(); } check (ok, "entrada de " + juce::String (in.size()) + " canales"); }
    }

    // presets propios y proyecto
    { p.applyPreset (5); auto f = dir.getChildFile ("mio.nube"); p.setParam (Size, 321); check (p.saveUserPreset (f), "guarda preset"); p.applyPreset (0); p.loadUserPreset (f); check (std::abs (p.getParam (Size) - 321) < 0.5f && p.presetName == "mio", "abre preset propio"); }
    p.setParam (ScaleType, Menor); p.setParam (ScaleRoot, 5); juce::MemoryBlock st; p.getStateInformation (st); auto len = p.currentSample()->audio.length(); for (auto& f : files) if (! f.hasFileExtension ("mp3")) f.deleteFile();
    { CloudProcessor q; q.setPlayConfigDetails (0, 2, 44100, 512); q.prepareToPlay (44100, 512); q.setStateInformation (st.getData(), (int) st.getSize()); check (std::abs (q.getParam (Size) - 321) < 0.5f && q.currentSample()->audio.length() == len && q.mapToString() == map && (int) q.getParam (ScaleRoot) == 5, "reabre el proyecto con todo y sample"); check (run (q, 40, on (57)) > 0.03f, "  y suena"); }
    { juce::MemoryBlock bad (300, true); p.setStateInformation (bad.getData(), 300); check (true, "estado corrupto no truena"); }

    // cada preset con dos samples distintos y en los dos modos de tocar
    p.setParam (ScaleType, Libre); p.setParam (Chord, 0); p.setParam (Volume, 0.7f); p.setParam (Pos, 0.4f); std::vector<std::vector<float>> marks; int quiet = 0, loud = 0;
    for (int i = 0; i < (int) presets().size(); ++i)
    {
        std::vector<float> mark; std::cout << "      " << juce::String (U8 (presets()[(size_t) i].name)).paddedRight (' ', 22);
        for (int smp : { 1, 2 }) for (int mode : { 0, 1 })
        {
            p.loadFactory (smp); p.setParam (Mode, (float) mode); p.applyPreset (i); p.prepareToPlay (48000, 512); double e = 0, hf = 0; float pk = 0, z = 0; juce::AudioBuffer<float> b (2, 512); const int T = mode ? 60 : 300;
            for (int k = 0; k < T; ++k) { juce::MidiBuffer m; if (k == 0) for (int n : { 48, 55, 60 }) m.addEvent (M::noteOn (1, n, 0.8f), 0); p.processBlock (b, m); for (int j = 0; j < 512; ++j) { const float x = b.getSample (0, j); e += x * x; hf += (x - z) * (x - z); z = x; } pk = std::max (pk, b.getMagnitude (0, 512)); if (k % 60 == 59) mark.push_back (b.getRMSLevel (0, 0, 512)); }
            const double db = 10 * std::log10 (e / (T * 512) + 1e-12); mark.push_back ((float) std::sqrt (hf / (e + 1e-9))); std::cout << juce::String (db, 1).paddedLeft (' ', 7); quiet += db < -36; loud += db > -8 || pk > 1;
        }
        std::cout << std::endl; marks.push_back (mark);
    }
    p.setParam (Mode, 0); check (quiet == 0 && loud == 0, "niveles de los 40 presets, melodia y trozos (" + juce::String (quiet) + " bajos, " + juce::String (loud) + " altos)"); int same = 0; for (size_t a = 0; a < marks.size(); ++a) for (size_t b = 0; b < a; ++b) { float d = 0; for (size_t k = 0; k < marks[a].size(); ++k) d += std::abs (marks[a][k] - marks[b][k]); same += d < 0.02f; } check (same == 0, "ninguno suena igual a otro");
    for (int i = 0; i < 300; ++i) { if (i % 30 == 0) p.loadFactory (i / 30 % 4); if (i % 20 == 0) p.surprise(); if (i % 45 == 0) p.setParam (Mode, (float) (i / 45 % 2)); juce::MidiBuffer m; m.addEvent (M::noteOn (1, 30 + (i * 7) % 70, 0.9f), i % 500); if (i > 5) m.addEvent (M::noteOff (1, 30 + ((i - 5) * 7) % 70), 3); juce::AudioBuffer<float> b (2, 512); p.processBlock (b, m); if (! std::isfinite (b.getRMSLevel (0, 0, 512))) check (false, "NaN"); } check (true, "aguanta cambios mientras suena");

    // pelicula del plugin real: notas suaves, un acorde fuerte, ritmo, subida y drop
    auto film = [&]
    {
        p.setParam (Mode, 0); p.loadFactory (1); p.applyPreset (0); p.setParam (Pos, 0.46f); p.prepareToPlay (48000, 1600); std::unique_ptr<CloudEditor> ed (dynamic_cast<CloudEditor*> (p.createEditor())); std::vector<juce::Image> fr; std::vector<double> bolts; double seen = 0, start = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < 420; ++k)
        {
            juce::MidiBuffer m; auto on = [&] (std::vector<int> n, float v) { for (int x : n) m.addEvent (M::noteOn (1, x, v), 0); };
            if (k == 15) on ({ 60 }, 0.35f); if (k == 40) on ({ 67 }, 0.35f); if (k == 70) on ({ 48, 63, 72 }, 1.0f); if (k == 125) m.addEvent (M::allNotesOff (1), 0);
            if (k == 135) for (int i = 0; i < (int) presets().size(); ++i) if (juce::String (U8 (presets()[(size_t) i].name)) == "Supercelda") p.applyPreset (i);
            if (k == 140) on ({ 53, 60, 68 }, 0.9f); if (k >= 230 && k < 350) p.setParam (Riser, (float) (k - 230) / 110.0f > 1 ? 1.0f : (float) (k - 230) / 110.0f); if (k == 350) { p.setParam (Riser, 0); m.addEvent (M::allNotesOff (1), 0); } if (k == 356) on ({ 41, 53, 60, 68 }, 1.0f);
            juce::AudioBuffer<float> b (2, 1600); p.processBlock (b, m); ed->timerCallback(); if (ed->lcd.lastBolt != seen) { seen = ed->lcd.lastBolt; bolts.push_back (seen); }
            if (k % 2 == 0) fr.push_back (ed->createComponentSnapshot ({ 0, 0, 760, 722 }, true, 1.0f)); while (juce::Time::getMillisecondCounterHiRes() < start + (k + 1) * 33.333) juce::Thread::sleep (1);
        }
        int worst = 0; for (size_t i = 0; i < bolts.size(); ++i) { int c = 0; for (size_t j = i; j < bolts.size() && bolts[j] < bolts[i] + 1.0; ++j) ++c; worst = std::max (worst, c); }
        std::cout << "relampagos " << bolts.size() << ", maximo en un segundo " << worst << ", tiempo " << (juce::Time::getMillisecondCounterHiRes() - start) / 1000 << " s" << std::endl; check (bolts.size() > 6 && worst <= 3, "truena sin parpadear");
        for (size_t i = 0; i < fr.size(); ++i) { juce::File f ("/tmp/peli/" + juce::String ((int) i).paddedLeft ('0', 3) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (fr[i], o); }
    };
    if (argc > 1)                                                                  // solo fotos: clara y oscura
    {
        p.setParam (Mode, 0); p.loadFactory (1); for (int i = 0; i < (int) presets().size(); ++i) if (juce::String (U8 (presets()[(size_t) i].name)) == "Supercelda") p.applyPreset (i); p.setParam (Pos, 0.46f); p.prepareToPlay (48000, 1600); std::unique_ptr<CloudEditor> ed (dynamic_cast<CloudEditor*> (p.createEditor()));
        for (int k = 0; k < 190; ++k) { juce::MidiBuffer m; if (k == 0) for (int n : { 53, 60, 69 }) m.addEvent (M::noteOn (1, n, 0.9f), 0); juce::AudioBuffer<float> b (2, 1600); p.processBlock (b, m); ed->timerCallback(); juce::Thread::sleep (28); }
        for (int l : { 1, 0 }) { ed->setTheme (l == 1, false); juce::File f (l ? "/tmp/va/gc-claro.png" : "/tmp/va/gc-oscuro.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), o); } return 0;
    }
    film();

    // imagenes
    p.setParam (Mode, 0); p.loadFactory (1); p.applyPreset (0); p.setParam (Pos, 0.46f); p.prepareToPlay (48000, 512); p.settingsFolder().getChildFile ("tamano.txt").deleteFile(); std::unique_ptr<CloudEditor> ed (dynamic_cast<CloudEditor*> (p.createEditor())); check (ed->getWidth() == 560 && ed->getHeight() == 532, "tamano de ventana");
    auto play = [&] (int frames, std::vector<int> notes) { for (int k = 0; k < frames; ++k) { juce::MidiBuffer m; if (k == 0) for (int n : notes) m.addEvent (M::noteOn (1, n, 0.8f), 0); juce::AudioBuffer<float> b (2, 1600); p.processBlock (b, m); ed->timerCallback(); juce::Thread::sleep (20); } }; auto stopAll = [&] { juce::MidiBuffer m; m.addEvent (M::allNotesOff (1), 0); juce::AudioBuffer<float> b (2, 512); p.processBlock (b, m); };
    play (40, {}); shot (*ed, "e1.png"); p.setParam (ScaleType, Menor); p.setParam (ScaleRoot, 5); p.setParam (Chord, 2); p.applyPreset (18); play (50, { 53 }); shot (*ed, "e2.png");
    double t = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 40; ++i) ed->timerCallback(); std::cout << "nube por cuadro: " << (juce::Time::getMillisecondCounterHiRes() - t) / 40 << " ms" << std::endl; t = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); std::cout << "dibujar todo: " << (juce::Time::getMillisecondCounterHiRes() - t) / 20 << " ms" << std::endl;
    ed->setPro (true); check (std::abs (ed->getWidth() - 811) < 2, "modo pro ensancha"); play (10, {}); shot (*ed, "e3.png"); ed->setPro (false); check (ed->getWidth() == 560, "y regresa"); ed->openPresets(); shot (*ed, "e4.png"); ed->pop.close(); ed->openScale(); shot (*ed, "e5.png"); ed->pop.close(); shot (*ed, "e6.png"); ed->pop.close();
    ed->openKnobMenu (Bright, { 520, 540 }); shot (*ed, "e7.png"); ed->pop.close(); p.beginWizardMemory(); p.beginLearn (Bright); ed->timerCallback(); shot (*ed, "e8.png"); run (p, 1, cc (91, 100)); ed->timerCallback(); shot (*ed, "e9.png");
    { CloudArt art; CloudArt::State st; auto t0 = juce::Time::getMillisecondCounterHiRes(); st.half = 315; for (int k = 0; k < 40; ++k) { st.time += 0.03f; art.compute (st, {}); } std::cout << "nube mas ancha: " << (juce::Time::getMillisecondCounterHiRes() - t0) / 40 << " ms" << std::endl; }
    p.setParam (Riser, 1); play (45, {}); shot (*ed, "e10.png"); p.setParam (Riser, 0); stopAll(); p.setParam (Spray, 0.05f); p.setParam (Pos, 0.85f); play (40, { 60 }); shot (*ed, "e11.png"); p.setParam (Spray, 1); p.setParam (Pos, 0.3f); play (40, {}); shot (*ed, "e12.png"); p.setParam (Mode, 1); stopAll(); play (12, { 41 }); ed->setTheme (true, false); shot (*ed, "e13.png");
    { CloudProcessor q; q.setPlayConfigDetails (2, 2, 48000, 1600); q.prepareToPlay (48000, 1600); std::unique_ptr<CloudEditor> e2 (dynamic_cast<CloudEditor*> (q.createEditor())); e2->setTheme (true, false); auto anda = [&] (int cu, float a) { static double f = 0; for (int k = 0; k < cu; ++k) { juce::AudioBuffer<float> b (2, 1600); for (int i = 0; i < 1600; ++i) { f += 220.0 / 48000; const float v = a * (float) (std::sin (2 * kPi * f) * std::exp (-3.0 * std::fmod ((k * 1600 + i) / 48000.0, 0.5))); b.setSample (0, i, v); b.setSample (1, i, v); } juce::MidiBuffer m; q.processBlock (b, m); e2->timerCallback(); juce::Thread::sleep (12); } }; e2->rec.onClick(); anda (8, 0); shot (*e2, "g1.png"); anda (75, 0.7f); shot (*e2, "g2.png"); e2->rec.onClick(); anda (6, 0); shot (*e2, "g3.png"); check (q.currentSample()->name.startsWith ("Toma "), "boton Grabar"); e2 = nullptr; q.lastTake.deleteFile(); }
    ed = nullptr; p.settingsFolder().deleteRecursively();
    std::cout << (fails ? "HAY FALLAS " : "TODO BIEN ") << fails << std::endl; return fails;
}
