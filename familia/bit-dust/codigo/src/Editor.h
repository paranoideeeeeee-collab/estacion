#pragma once
#include "Ui.h"
#include "Cielo.h"

namespace bdt
{
class Perilla : public juce::Component                                              // la unica
{
public:
    Perilla (DustProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void tick();
    std::function<void (juce::Point<int>)> onRight; float D = 128; bool espera = false; double ccHasta = 0;
private:
    void pon (float); DustProcessor& proc; Fonts& fonts; bool toma = false; float ultima = -1, v0 = 0; int modo = -1; juce::Point<float> antes;
};
class Palanca : public juce::Component                                             // interruptor cuadrado: un riel hundido y una tapa que se desliza al lado elegido
{
public:
    Palanca (Fonts& f) : fonts (f) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (onPica) onPica (e.x > getWidth() / 2); }
    void tick (bool l, bool ya = false) { const float q = l ? 1.0f : 0.0f; if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.38f; repaint(); } else if (va != q) { va = q; repaint(); } } std::function<void (bool)> onPica;
private:
    Fonts& fonts; float va = 1;
};
class Pantalla : public juce::Component
{
public:
    Pantalla (DustProcessor& p) : proc (p) { arte.cambia (p.cielo, true); setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paint (juce::Graphics&) override; void tick (double t); int figura() const { return arte.figura; }
    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.ponCielo ((proc.cielo + 1) % Cielo::kCuantos); }          // clic: el siguiente cielo
    void olvida() { arte.olvida(); } int base = 4;
private:
    void oye (float dt); DustProcessor& proc; Cielo arte; Cielo::Look look; double ultimo = 0; float techo = 0.05f; juce::Image fondo, cuadro; float escala = 0;
};
}

class DustEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DustEditor (DustProcessor&); ~DustEditor() override; void paint (juce::Graphics& g) override { g.fillAll (bdt::th.body2); } void resized() override; void timerCallback() override;
    static constexpr int W = 452, H = 312, kAbre = 395; void ponTema (bool claro, bool guarda); void menuPerilla (juce::Point<float>); void sinReloj() { stopTimer(); } bdt::Pop pop; bdt::Btn btnTema; bdt::Perilla perilla; bdt::Palanca palanca; bdt::Pantalla pantalla;
private:
    struct Lona : juce::Component { DustEditor& e; explicit Lona (DustEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void acomoda(); void guardaVentana();
    DustProcessor& proc; bdt::Fonts fonts; bdt::Look look; Lona lona { *this }; juce::String nota; double notaHasta = 0, sucioDesde = 0; bool sucio = false, listo = false, aprendia = false; juce::Rectangle<float> marco;
};
