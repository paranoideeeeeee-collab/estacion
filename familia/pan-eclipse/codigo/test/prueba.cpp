// Pruebas del plugin completo. Uso: prueba musica.wav carpeta [fotos | cuadros | video]
#include "../src/Editor.h"
#include <iostream>
using namespace pec; using M = juce::MidiMessage; using P = PanProcessor; static int fallas = 0; static void ve (bool ok, const juce::String& t) { std::cout << (ok ? "OK    " : "FALLA ") << t << std::endl; fallas += ! ok; } static double reloj = 100;
static void png (const juce::Image& i, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }
static juce::AudioBuffer<float> lee (const juce::File& f) { juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); juce::AudioBuffer<float> v (2, (int) ((double) r->lengthInSamples * 48000 / r->sampleRate)); juce::AudioBuffer<float> c (2, (int) r->lengthInSamples + 8); c.clear(); r->read (&c, 0, (int) r->lengthInSamples, 0, true, true); for (int k = 0; k < 2; ++k) { juce::LagrangeInterpolator li; li.process (r->sampleRate / 48000, c.getReadPointer (k), v.getWritePointer (k), v.getNumSamples()); } v.applyGain (0.6f / v.getMagnitude (0, v.getNumSamples())); return v; }
struct Tempo : juce::AudioPlayHead { double bpm = 120, ppq = 0; bool va = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo q; q.setBpm (bpm); q.setPpqPosition (ppq); q.setIsPlaying (va); return q; } };
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out (argv[2]); const juce::String modo (argc > 3 ? argv[3] : ""); testClock = [] { return reloj; }; const double sr = 48000; auto v = lee (juce::File (argv[1])); Tempo tempo; auto dueno = std::make_unique<PanProcessor>(); auto& p = *dueno; p.setPlayHead (&tempo); p.prepareToPlay (sr, 512); juce::int64 pos = 0; const int N = 1600;
    auto bloque = [&] (int n, juce::MidiBuffer m = {}) { juce::AudioBuffer<float> b (2, n); for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, v.getSample (c, (int) ((pos + i) % v.getNumSamples()))); p.processBlock (b, m); pos += n; tempo.ppq += n / sr * tempo.bpm / 60; return b; };
    std::unique_ptr<PanEditor> e; auto abre = [&] { e.reset (dynamic_cast<PanEditor*> (p.createEditor())); e->sinReloj(); e->ponTema (true, false); }; auto anda = [&] (double s) { for (int i = 0; i < (int) (s * 30); ++i) { bloque (N); reloj += 1 / 30.0; e->timerCallback(); } }; auto foto = [&] (const juce::String& n, float z = 2) { png (e->createComponentSnapshot (e->getLocalBounds(), true, z), out.getChildFile (n + ".png")); };
    if (modo == "fotos")
    {
        p.toca (P::Behind, 1);         tempo.va = true; tempo.bpm = 100; abre(); auto pon = [&] (int f, float w, int r, float d, float l) { p.toca (P::Shape, (float) f); p.toca (P::Width, w); p.toca (P::Rate, (float) r); p.toca (P::Depth, d); p.toca (P::Low, l); }; pon (0, 0.9f, 3, 0.7f, 20); tempo.ppq = 0; anda (2.35); foto ("f0"); pon (3, 1, 6, 0.8f, 120); anda (2); foto ("f1"); pon (2, 1, 3, 0.35f, 120); e->ponTema (false, false); anda (2.1); foto ("f2"); e->ponTema (true, false); p.toca (P::Behind, 0); p.toca (P::Sync, 0); pon (0, 0.8f, 3, 0, 20); anda (1.6); foto ("f3"); for (int k = 0; k < 5; ++k) { p.toca (P::Sync, 1); pon (k, 1, 3, 0.65f, 20); anda (k == 4 ? 3.1 : 2.7); foto ("s" + juce::String (k)); } return 0;
    }
    using PF = juce::Point<float>;
#include "video.inc"
#include "revisa.inc"
    e.reset(); std::cout << (fallas ? "HAY FALLAS " : "TODO BIEN ") << fallas << std::endl; return fallas;
}
