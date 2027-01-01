// graba DATOS SEGUNDOS [mic]: la ventana completa grabando de verdad en Windows: abre, graba, recorta y guarda
#include "../src/Ventana.h"
#include <iostream>
using namespace galaxia;
int main (int n, char** a)
{
    juce::ScopedJuceInitialiser_GUI gui; Panel p { juce::File (a[1]), true }; p.setSize (894, 620); p.setVisible (true); auto& G = p.grab; juce::MouseInputSource ms = juce::Desktop::getInstance().getMainMouseSource();
    auto ev = [&] (juce::Point<float> q, bool c) { return juce::MouseEvent (ms, q, c ? juce::ModifierKeys::leftButtonModifier : juce::ModifierKeys(), 0, 0, 0, 0, 0, &G, &G, juce::Time(), q, juce::Time(), 1, false); };
    auto clic = [&] (int id) { const auto q = G.zona (id).getCentre(); G.mouseMove (ev (q, false)); G.mouseDown (ev (q, true)); G.mouseUp (ev (q, true)); };
    auto pasa = [&] (double s) { const auto t0 = juce::Time::getMillisecondCounterHiRes(); auto t = t0; while (t - t0 < s * 1000) { juce::MessageManager::getInstance()->runDispatchLoopUntil (15); const auto u = juce::Time::getMillisecondCounterHiRes(); p.paso ((float) ((u - t) / 1000)); t = u; } };
    auto di = [&] (const char* q) { std::cout << q << " est " << (int) G.est << " error " << G.cap.error() << " " << juce::String::toHexString (G.cap.detalle()) << std::endl; };
    pasa (1); p.graba (true); pasa (1); if (n > 3) { clic (Grabador::micro); pasa (1); } di ("abierta"); clic (Grabador::boton); pasa (atof (a[2])); di ("sonando"); pasa (6); di ("despues"); if (G.est == Grabador::graba) { clic (Grabador::boton); pasa (2); }
    if (G.est != Grabador::edita) { di ("NO LLEGO A RECORTAR"); return 1; } std::cout << (G.loop ? "loop " : "one shot ") << G.cor.bpm << " " << (G.cor.b - G.cor.a) / G.sr << " s, toma " << G.toma.getNumSamples() / G.sr << std::endl; clic (Grabador::guarda); di ("guardando"); std::cout << G.carpeta.getFullPathName() << " " << G.carpeta.isDirectory() << " " << G.isVisible() << std::endl; double es = 0; while (p.pendiente_() && es < 15) { pasa (0.25); es += 0.25; } pasa (0.5); std::cout << "espera " << es << " sonidos " << p.bib.todos.size() << " elegido " << p.sel << " carpetas " << p.bib.carpetas.joinIntoString (", ") << std::endl; if (p.sel < 0) return 1; const auto& s = *p.bib.todos[(size_t) p.sel]; std::cout << "guardado " << s.nombre << " " << s.loop << " " << s.bpm << " " << s.ruta << std::endl; p.graba (true); pasa (0.5); p.graba (false); return 0;
}
