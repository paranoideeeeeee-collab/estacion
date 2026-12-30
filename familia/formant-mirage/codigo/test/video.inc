    if (argc > 3 && juce::String (argv[3]) == "cuadros")                           // para la tarjeta de Firmament
    {
        ed.reset (dynamic_cast<MirageEditor*> (p.createEditor())); ed->stopTimerForFilm(); ed->setTheme (true, false); reset(); p.setParam (Pitch, 4); p.setParam (Formant, -2); p.setParam (Drive, 0.2f); pos = (juce::int64) (0.3 * sr); go (0.6); for (int k = 0; k < 56; ++k) { for (int q = 0; q < 2; ++q) { block (p, (int) (sr * 0.035)); clk += 0.035; ed->timerCallback(); } save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.3f), out.getChildFile ("c" + juce::String (k + 1).paddedLeft ('0', 2) + ".png")); } return 0;
    }
