// Pruebas del plugin completo. Uso: prueba musica.wav carpeta [fotos | cuadros | video]
#include "../src/Editor.h"
#include <iostream>
using namespace hho; using M = juce::MidiMessage; using H = HaloProcessor; static int fallas = 0; static void ve (bool ok, const juce::String& t) { std::cout << (ok ? "OK    " : "FALLA ") << t << std::endl; fallas += ! ok; } static double reloj = 100;
static void png (const juce::Image& i, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }
static juce::AudioBuffer<float> lee (const juce::File& f) { juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); juce::AudioBuffer<float> v (2, (int) ((double) r->lengthInSamples * 48000 / r->sampleRate)); juce::AudioBuffer<float> c (2, (int) r->lengthInSamples + 8); c.clear(); r->read (&c, 0, (int) r->lengthInSamples, 0, true, true); for (int k = 0; k < 2; ++k) { juce::LagrangeInterpolator li; li.process (r->sampleRate / 48000, c.getReadPointer (k), v.getWritePointer (k), v.getNumSamples()); } v.applyGain (0.6f / v.getMagnitude (0, v.getNumSamples())); return v; }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out (argv[2]); const juce::String modo (argc > 3 ? argv[3] : ""); testClock = [] { return reloj; }; const double sr = 48000; auto v = lee (juce::File (argv[1])); auto dueno = std::make_unique<HaloProcessor>(); auto& p = *dueno; p.cc = 21; p.prepareToPlay (sr, 512); juce::int64 pos = 0; const int N = 1600;
    auto bloque = [&] (int n, juce::MidiBuffer m = {}) { juce::AudioBuffer<float> b (2, n); for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, v.getSample (c, (int) ((pos + i) % v.getNumSamples()))); p.processBlock (b, m); pos += n; return b; };
    std::unique_ptr<HaloEditor> e; auto abre = [&] { e.reset (dynamic_cast<HaloEditor*> (p.createEditor())); e->sinReloj(); e->ponTema (true, false); }; auto anda = [&] (double s) { for (int i = 0; i < (int) (s * 30); ++i) { bloque (N); reloj += 1 / 30.0; e->timerCallback(); } }; auto foto = [&] (const juce::String& n, float z = 2) { png (e->createComponentSnapshot (e->getLocalBounds(), true, z), out.getChildFile (n + ".png")); };
    if (modo == "fotos") { abre(); p.pon (H::Color, 0); anda (1.5); foto ("f0"); p.pon (H::Color, 0.55f); anda (2); foto ("f1"); p.pon (H::Color, 1); p.pon (H::Lo, 180); p.pon (H::Hi, 6200); anda (2); foto ("f2"); p.pon (H::Color, 0.72f); p.pon (H::Key, 9); p.pon (H::Scale, 11); e->ponTema (false, false); anda (2); foto ("f3"); e->ponTema (true, false); e->panel.abre(); anda (0.1); foto ("m0"); p.pon (H::Scale, kMidi); { juce::MidiBuffer m; for (int n : { 53, 57, 60, 64 }) m.addEvent (M::noteOn (1, n, 0.8f), 0); bloque (256, m); } e->panel.setVisible (false); anda (1.5); foto ("n0"); e->panel.abre(); e->ponTema (false, false); anda (0.1); foto ("m1"); return 0; }
    using PF = juce::Point<float>;
#include "video.inc"
#include "revisa.inc"
    e.reset(); std::cout << (fallas ? "HAY FALLAS " : "TODO BIEN ") << fallas << std::endl; return fallas;
}
