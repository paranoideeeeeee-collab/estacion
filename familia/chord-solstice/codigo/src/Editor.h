#pragma once
#include "Ui.h"
#include "Solsticio.h"
#include "Guia.h"

namespace csl
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (SolsticioProcessor& p, Fonts& f) : proc (p), fonts (f) {} void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); } void mouseDrag (const juce::MouseEvent& e) override { proc.dedo = juce::jlimit (0.0f, 0.999f, e.position.x / (float) std::max (1, getWidth())); } void mouseUp (const juce::MouseEvent&) override { proc.dedo = -1; } void paint (juce::Graphics&) override; void tick (double t);
private:
    void escribe(); SolsticioProcessor& proc; Fonts& fonts; Solsticio arte; Acorde visto; bool hay = false, pinta = false; int tono = 0; unsigned leido = 0; bool primera = true; juce::Image fondo, cuadro; float escala = 0;
};
class Riel : public juce::Component                                                 // riel hundido con una tapa que se desliza
{
public:
    Riel (Fonts& f, juce::StringArray t) : fonts (f), textos (std::move (t)), n (textos.size()) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && pon) pon (juce::jlimit (0, n - 1, e.x * n / std::max (1, getWidth()))); }
    void tick (bool ya = false) { const auto q = (float) lee(); if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } } std::function<int()> lee; std::function<void (int)> pon;
private:
    Fonts& fonts; juce::StringArray textos; int n; float va = 0;
};
class Teclas : public juce::Component                                               // siete acordes y cinco teclas que los transforman. Dicen lo que van a tocar
{
public:
    Teclas (SolsticioProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); return; } const int q = cual (e.position); if (q >= 7) proc.modPantalla (q - 7); else toca (q); } void mouseDrag (const juce::MouseEvent& e) override { if (puesta >= 0) if (const int q = cual (e.position); q >= 0 && q < 7) toca (q); } void mouseUp (const juce::MouseEvent&) override { toca (-1); } juce::Rectangle<float> area (int) const; int cual (juce::Point<float>) const; std::function<void (juce::Point<int>)> onRight; bool guiar = true; Guia guia;
private:
    void toca (int); SolsticioProcessor& proc; Fonts& fonts; int puesta = -1, grado = -1, mods = 0; juce::int64 hue = -1; unsigned leido = 0; bool primera = true; double callado = 0; std::array<float, 7> brillo {};
};
}

class SolsticioEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit SolsticioEditor (SolsticioProcessor&); ~SolsticioEditor() override; void paint (juce::Graphics& g) override { g.fillAll (csl::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 400, H = 464, kAbre = 350;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuAmbiente(); void menuTono(); void menuSonido(); void menuGuia (juce::Point<float>); juce::File archivoMidi(); void guardaVentana(); void sinReloj() { stopTimer(); } csl::Fonts fonts; csl::Pop pop; csl::Btn arpa, sonido, ambiente, tono, midi, saca, tema; csl::Pantalla pantalla; csl::Riel modo; csl::Teclas teclas; std::vector<std::unique_ptr<csl::Dial>> dials;
private:
    struct Aviso : juce::Component { SolsticioEditor& e; float a = 0; explicit Aviso (SolsticioEditor& x) : e (x) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; } aviso { *this }; double avisaHasta = 0; int barridos = 0;
    struct Lona : juce::Component { SolsticioEditor& e; explicit Lona (SolsticioEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); SolsticioProcessor& proc; csl::Look look; Lona lona { *this }; double sucioDesde = 0; bool sucio = false, listo = false; int aprendia = -1;
};
