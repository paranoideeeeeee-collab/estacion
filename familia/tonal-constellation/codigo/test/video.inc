    if (argc > 3 && juce::String (argv[3]) == "pantalla")                                                                  // la animacion para Estacion
    {
        p.applyPreset (4); p.setParam (AutoOn, 1); p.setParam (ManualOn, 0); p.setKey (6, 1); std::unique_ptr<TonalEditor> ed (dynamic_cast<TonalEditor*> (p.createEditor())); ed->stopTimerForFilm(); ed->setTheme (true, false); ed->showMenu (0); p.prepareToPlay (sr, 512); head.pos = 0; head.play = true; auto& sc = ed->sky;
        for (int k = 0; k < 124; ++k) { for (int q = 0; q < 2; ++q) { block (p, (int) (sr * 0.035)); clk += 0.035; ed->timerCallback(); } if (k >= 124 - 56) save (ed->createComponentSnapshot (ed->getLocalArea (&sc, sc.getLocalBounds()), true, 2.0f), out.getChildFile ("q" + juce::String (k - 68).paddedLeft ('0', 2) + ".png")); }
    }
