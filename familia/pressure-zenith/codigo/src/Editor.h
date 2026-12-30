#pragma once
#include "Ui.h"
#include "Presion.h"

namespace pzn
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (ZenithProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t); void olvida() { arte.olvida(); }
private:
    void oye (float dt); ZenithProcessor& proc; Presion arte; Presion::Look look; double ultimo = 0; float techo = 0.05f; juce::Image fondo, cuadro; float escala = 0;
};
}

class ZenithEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ZenithEditor (ZenithProcessor&); ~ZenithEditor() override; void paint (juce::Graphics& g) override { g.fillAll (pzn::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void guardaVentana(); void sinReloj() { stopTimer(); } pzn::Pop pop; pzn::Btn tema; pzn::Pantalla pantalla; std::vector<std::unique_ptr<pzn::Dial>> dials;
private:
    struct Lona : juce::Component { ZenithEditor& e; explicit Lona (ZenithEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); ZenithProcessor& proc; pzn::Fonts fonts; pzn::Look look; Lona lona { *this }; double sucioDesde = 0; bool sucio = false, listo = false; int aprendia = -1;
};
