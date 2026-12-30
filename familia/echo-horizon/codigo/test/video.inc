// El video de muestra: la ventana de verdad, con su sonido. Uso: prueba CARPETA carpeta-con-voz.wav,otra.wav,sinte.wav (48 kHz)
static double relojV = 100;
static int video (const juce::File& out, const juce::String& de)
{
    const double sr = 48000; const int fps = 30, W = 1280, H = 960, N = 1600; const float Z = 1.24f; const float ox = (W - 640 * Z) / 2, oy = 126; const juce::File d (de); auto voz = carga (d.getChildFile ("voz.wav").getFullPathName()), otra = carga (d.getChildFile ("otra.wav").getFullPathName()), sinte = carga (d.getChildFile ("sinte.wav").getFullPathName());
    testClock = [] { return relojV; }; auto dueno = std::make_unique<EchoProcessor>(); auto& p = *dueno; Cabeza cab; cab.bpm = 100; p.setPlayHead (&cab); p.prepareToPlay (sr, N); std::unique_ptr<EchoEditor> e (dynamic_cast<EchoEditor*> (p.createEditor())); e->stopTimerForFilm(); Fonts fonts; e->setTheme (true, false);
    struct Escena { const char *titulo, *sub; const juce::AudioBuffer<float>* que; double desde, largo, dura; std::function<void()> al; std::function<void (double)> cada {}; bool vueltas = false; double otraVez = 0; };
    const auto pr = [&] (const char* n) { for (int i = 0; i < (int) presets().size(); ++i) if (U8 (presets()[(size_t) i].nombre) == U8 (n)) { p.aplica (i); return; } jassertfalse; }; const auto suave = [] (double x) { x = juce::jlimit (0.0, 1.0, x); return x * x * (3 - 2 * x); };
    const std::vector<Escena> l {
        { "La voz sola", "sin efecto", &voz, 0.62, 3.96, 4.9, [&] { pr ("Puente"); p.pon (Mezcla, 0); } },
        { "Puente", "se agacha mientras cantas y crece cuando te callas", &voz, 0.62, 3.96, 7.6, [&] { pr ("Puente"); } },
        { "Dry / Wet", "de tu voz limpia a puro ambiente", &voz, 0.62, 3.96, 10.2, [&] { pr ("Coro de espejos"); p.pon (Mezcla, 0); }, [&] (double t) { p.pon (Mezcla, (float) (suave ((t - 0.8) / 5.0) - 0.62 * suave ((t - 7.2) / 1.8))); }, true },
        { "Florecer", "lo aprietas en la última palabra y se abre", &otra, 3.6, 5.5, 11.0, [&] { pr ("Plata"); }, [&] (double t) { p.pon (FlorecerP, t > 4.1 && t < 7.6 ? 1.0f : 0.0f); } },
        { "40 presets", "Voz, Sintes, Ambientes y Efecto", &sinte, 0, 3.9, 4.6, [&] { pr ("Medianoche"); p.pon (Mezcla, 0); e->menuPresets(); } },
        { "Medianoche", "sinte con eco a tempo", &sinte, 0, 3.9, 6.6, [&] { e->pop.close(); pr ("Medianoche"); } },
        { "Arpegio flotante", "cada nota deja su estela", &sinte, 0, 4.5, 8.2, [&] { e->setTheme (false, false); pr ("Arpegio flotante"); } },
        { "Congelar", "el acorde se queda sonando y encima sigues tocando", &sinte, 0, 1.25, 8.6, [&] { pr ("Infinito"); p.pon (Mezcla, 0.6f); }, [&] (double t) { if (t > 1.2) p.pon (CongelarP, 1); if (t > 7.4) p.pon (CongelarP, 0); }, false, 3.0 },
        { "Casete derretido", "la cinta ya no aguanta", &voz, 0.62, 3.96, 7.6, [&] { p.pon (CongelarP, 0); e->setTheme (true, false); pr ("Casete derretido"); } },
        { "Marea", "inunda cuando te callas", &otra, 3.6, 5.5, 11.5, [&] { pr ("Marea"); } } };
    out.getChildFile ("sonido.wav").deleteFile(); std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (new juce::FileOutputStream (out.getChildFile ("sonido.wav")), sr, 2, 24, {}, 0));
    FILE* tubo = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1280x960 -r 30 -i - -c:v libx264 -crf 19 -preset veryfast -pix_fmt yuv420p " + out.getChildFile ("mudo.mp4").getFullPathName()).toRawUTF8(), "w"); juce::Image lienzo (juce::Image::ARGB, W, H, true, juce::SoftwareImageType()); double t0 = 0;
    for (auto& s : l)
    {
        std::cout << s.titulo << " " << t0 << std::endl; s.al(); p.prepareToPlay (sr, N); const int cuadros = (int) std::lround (s.dura * fps); juce::int64 pos = 0; const auto ini = (juce::int64) (s.desde * sr), lar = (juce::int64) (s.largo * sr);
        for (int k = 0; k < cuadros; ++k)
        {
            const double t = (double) k / fps; if (s.cada) s.cada (t); juce::AudioBuffer<float> b (p.getTotalNumInputChannels(), N); b.clear(); const float fin = (float) juce::jlimit (0.0, 1.0, (s.dura - t) * 2.2), fin2 = (float) juce::jlimit (0.0, 1.0, (s.dura - t - 1.0 / fps) * 2.2);
            for (int i = 0; i < N; ++i, ++pos) { auto q = s.vueltas ? pos % (lar + 14400) : pos; auto lar2 = lar; if (s.otraVez > 0 && pos > s.otraVez * sr) { q = pos - (juce::int64) (s.otraVez * sr); lar2 = (juce::int64) (3.9 * sr); } if (q >= lar2) continue; const auto n = ini + q; const float f = (float) std::min ({ 1.0, (double) q / 240.0, (double) (lar2 - q) / 1800.0 }); for (int c = 0; c < 2; ++c) if (n < s.que->getNumSamples()) b.setSample (c, i, s.que->getSample (c, (int) n) * f); }
            juce::MidiBuffer m; p.processBlock (b, m); b.applyGainRamp (0, N, fin, fin2); w->writeFromAudioSampleBuffer (b, 0, N); relojV += 1.0 / fps; e->timerCallback();
            { juce::Graphics g (lienzo); g.setGradientFill (th.light ? juce::ColourGradient (juce::Colour (0xfffffafc), 0, 0, juce::Colour (0xfffbdde8), W * 0.4f, H, false) : juce::ColourGradient (juce::Colour (0xff141517), 0, 0, juce::Colour (0xff0b0c0d), 0, H, false)); g.fillAll(); const float al = (float) juce::jlimit (0.0, 1.0, t * 6); g.setColour ((th.light ? juce::Colour (0xff212528) : juce::Colour (0xfff0f2f3)).withAlpha (al)); g.setFont (fonts.at (2, 42)); g.drawText (U8 (s.titulo), 0, 18, W, 52, juce::Justification::centred); g.setColour ((th.light ? juce::Colour (0xff5f676c) : juce::Colour (0xffa3aab0)).withAlpha (al)); g.setFont (fonts.at (0, 24)); g.drawText (U8 (s.sub), 0, 72, W, 34, juce::Justification::centred);
              const auto im = e->createComponentSnapshot (e->getLocalBounds(), true, Z * 640.0f / (float) e->getWidth()); juce::Path r; r.addRoundedRectangle (ox, oy, (float) im.getWidth(), (float) im.getHeight(), 12); g.setOpacity (1); g.reduceClipRegion (r); g.drawImageAt (im, (int) ox, (int) oy); }
            juce::Image::BitmapData d2 (lienzo, juce::Image::BitmapData::readOnly); for (int y = 0; y < H; ++y) fwrite (d2.getLinePointer (y), 4, (size_t) W, tubo);
        }
        t0 += s.dura;
    }
    w.reset(); pclose (tubo); return 0;
}
