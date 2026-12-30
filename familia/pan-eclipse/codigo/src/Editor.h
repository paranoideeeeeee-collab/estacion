#pragma once
#include "Ui.h"
#include "Eclipse.h"

namespace pec
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (PanProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t); void olvida() { arte.olvida(); }
private:
    void oye (float dt); PanProcessor& proc; Eclipse arte; Eclipse::Look look; double ultimo = 0; float techo = 0.05f; juce::Image fondo, cuadro; float escala = 0;
};
class Palanca : public juce::Component                                              // riel hundido con una tapa que se desliza a una de las cinco formas
{
public:
    Palanca (PanProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.toca (PanProcessor::Shape, (float) juce::jlimit (0, kFormas - 1, e.x * kFormas / std::max (1, getWidth()))); } void tick (bool ya = false) { const auto q = (float) proc.entero (PanProcessor::Shape); if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } }
private:
    PanProcessor& proc; float va = 0;
};
}

class PanEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PanEditor (PanProcessor&); ~PanEditor() override; void paint (juce::Graphics& g) override { g.fillAll (pec::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void guardaVentana(); void sinReloj() { stopTimer(); } pec::Pop pop; pec::Btn sync, atras, tema; pec::Pantalla pantalla; pec::Palanca formas; std::vector<std::unique_ptr<pec::Dial>> dials;
private:
    struct Lona : juce::Component { PanEditor& e; explicit Lona (PanEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void apuntaRate(); PanProcessor& proc; pec::Fonts fonts; pec::Look look; Lona lona { *this }; double sucioDesde = 0; bool sucio = false, listo = false; int aprendia = -1, conSync = -1;
};
