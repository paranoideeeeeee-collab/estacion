#pragma once
#include "Ui.h"
#include "Gravedad.h"

namespace gga
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (GateProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t); void olvida() { arte.olvida(); }
private:
    GateProcessor& proc; Gravedad arte; Gravedad::Look look; juce::Image fondo, cuadro; float escala = 0;
};
}

class GateEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GateEditor (GateProcessor&); ~GateEditor() override; void paint (juce::Graphics& g) override { g.fillAll (gga::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void guardaVentana(); void sinReloj() { stopTimer(); } gga::Pop pop; gga::Btn lado, tema; gga::Pantalla pantalla; std::vector<std::unique_ptr<gga::Dial>> dials;
private:
    struct Lona : juce::Component { GateEditor& e; explicit Lona (GateEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); GateProcessor& proc; gga::Fonts fonts; gga::Look look; Lona lona { *this }; double sucioDesde = 0; bool sucio = false, listo = false; int aprendia = -1;
};
