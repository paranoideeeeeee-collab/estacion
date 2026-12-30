#pragma once
#include "Ui.h"
#include "Halo.h"

namespace hho
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (HaloProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t); void olvida() { arte.olvida(); }
private:
    void oye (float dt); HaloProcessor& proc; Halo arte; Halo::Look look; double ultimo = 0; float techo = 0.05f, techoN = 0.02f, va = 0; juce::Image fondo, cuadro; float escala = 0;
};
class Perilla : public juce::Component                                              // Color: a la izquierda el original, a la derecha puras notas
{
public:
    Perilla (HaloProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.toca (HaloProcessor::Color, 0); } void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { proc.toca (HaloProcessor::Color, juce::jlimit (0.0f, 1.0f, proc.dame (HaloProcessor::Color) + w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.12f))); } void tick();
    static constexpr float D = 116; std::function<void (juce::Point<int>)> onRight; bool espera = false; double ccHasta = 0;
private:
    HaloProcessor& proc; Fonts& fonts; bool toma = false; float ultima = -1, v0 = 0; juce::Point<float> antes;
};
class Rango : public juce::Component                                                // de donde a donde actua: lo de afuera se queda como estaba
{
public:
    Rango (HaloProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.toca (HaloProcessor::Lo, 20); proc.toca (HaloProcessor::Hi, 20000); } void mouseMove (const juce::MouseEvent& e) override { const int c = cual (e.position.x); if (c != sobre) { sobre = c; repaint(); } } void mouseExit (const juce::MouseEvent&) override { sobre = -1; repaint(); }
private:
    static constexpr float M = 8; float x (float f) const { return M + ((float) getWidth() - 2 * M) * std::log (f / 20) / std::log (1000.0f); } float f (float q) const { return juce::jlimit (20.0f, 20000.0f, 20 * std::pow (1000.0f, (q - M) / ((float) getWidth() - 2 * M))); } int cual (float) const; HaloProcessor& proc; Fonts& fonts; int toma = -1, sobre = -1; float lo = 0, hi = 0, dx = 0, ancho = 0, p0 = 0;          // toma 2: mover todo el rango
};
class Panel : public juce::Component                                                // tono, escala, teclado para prender notas, Fine y Ring
{
public:
    Panel (HaloProcessor& p, Fonts& f) : proc (p), fonts (f) { setVisible (false); } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent& e) override { const int q = que (e.position); if (q != sobre) { sobre = q; repaint(); } } void mouseDoubleClick (const juce::MouseEvent&) override; void tick(); void abre() { setVisible (true); toFront (false); }
    juce::Rectangle<float> box { 10, 52, 432, 232 }; static constexpr float kIzq = 184; juce::Rectangle<float> tono (int) const, escala (int) const, tecla (int) const, barra (int) const;
private:
    int que (juce::Point<float>) const; HaloProcessor& proc; Fonts& fonts; int sobre = -1, toma = -1; std::array<float, 8> visto {};
};
}

class HaloEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HaloEditor (HaloProcessor&); ~HaloEditor() override; void paint (juce::Graphics& g) override { g.fillAll (hho::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 452, H = 312, kAbre = 395;
    void ponTema (bool claro, bool guarda); void menuColor (juce::Point<float>); void guardaVentana(); void sinReloj() { stopTimer(); } hho::Pop pop; hho::Btn escala, tema; hho::Pantalla pantalla; hho::Perilla perilla; hho::Rango rango; hho::Panel panel;
private:
    struct Lona : juce::Component { HaloEditor& e; explicit Lona (HaloEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); HaloProcessor& proc; hho::Fonts fonts; hho::Look look; Lona lona { *this }; double sucioDesde = 0; bool sucio = false, listo = false, aprendia = false;
};
