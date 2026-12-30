// Cuadros para la tarjeta de Firmament, con la secuencia corriendo
static double reloj = 0; static double elReloj() { return reloj; }
static int video (const juce::File& out)
{
    const double sr = 48000; testClock = elReloj; auto dueno = std::make_unique<DrumProcessor>(); auto& p = *dueno; Cabeza cab; p.setPlayHead (&cab); p.prepareToPlay (sr, 512); p.midiInicial(); p.espera(); corre (80); p.apvts.state.setProperty ("abierto", false, nullptr); p.ajustesDir().getChildFile ("tamano.txt").deleteFile(); std::unique_ptr<juce::AudioProcessorEditor> dd (p.createEditor()); auto* e = dynamic_cast<DrumEditor*> (dd.get()); e->stopTimerForFilm(); e->setTheme (true, false);
    for (int i = 0; i < (int) kits().size(); ++i) if (juce::String (U8 (kits()[(size_t) i].nombre)) == "Capella") { p.cargaKit (i); p.espera(); corre (15); } for (int i = 0; i < (int) secuencias().size(); ++i) if (juce::String (U8 (secuencias()[(size_t) i].nombre)) == "House 1") { p.cargaSec (i); cab.bpm = secuencias()[(size_t) i].bpm; }
    p.elegido = 0; p.tocar(); for (int k = -60; k < 56; ++k) { juce::MidiBuffer m; juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), (int) (sr * 0.035)); for (int q = 0; q < 2; ++q) { p.processBlock (b, m); reloj += 0.035; e->timerCallback(); } corre (1); if (k >= 0) png (e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f), out.getChildFile ("c" + juce::String (k + 1).paddedLeft ('0', 2) + ".png")); } return 0;
}
