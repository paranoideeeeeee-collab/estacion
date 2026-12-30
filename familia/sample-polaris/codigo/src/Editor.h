#pragma once
#include "Ui.h"
#include "Retrato.h"

namespace spl
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (PolarisProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t); bool encima = false;
private:
    PolarisProcessor& proc; Retrato arte; std::vector<Retrato::Nota> notas; Retrato::Cinta cinta; std::array<float, 128> luz {}; PuestaP puesta; juce::Image fondo, cuadro; float escala = 0;
};
class Riel : public juce::Component                                                 // riel hundido con una tapa que se desliza
{
public:
    Riel (Fonts& f, PolarisProcessor& p, int par, juce::StringArray t) : fonts (f), proc (p), cual (par), textos (std::move (t)) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.toca (cual, e.x * 2 >= getWidth() ? 1.0f : 0.0f); } void tick (bool ya = false) { const float q = proc.dame (cual) > 0.5f ? 1.0f : 0.0f; if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } }
private:
    Fonts& fonts; PolarisProcessor& proc; int cual; juce::StringArray textos; float va = 0;
};
class Rec : public juce::Component                                                  // el punto rosa
{
public:
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPica) onPica(); } void tick (bool g, double t) { const float q = g ? 1.0f : 0.0f; if (std::abs (q - va) > 0.01f || g) { va += (q - va) * 0.35f; late = (float) (0.5 + 0.5 * std::sin (t * 5)); repaint(); } else va = q; } std::function<void()> onPica;
private:
    float va = 0, late = 0;
};
class Teclas : public juce::Component                                               // tres octavas, de C2 a C5; lo que cae fuera se ve en la octava mas cercana
{
public:
    static constexpr int kDe = 36, kN = 37; Teclas (PolarisProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent& e) override { toca (cual (e.position)); } void mouseDrag (const juce::MouseEvent& e) override { toca (cual (e.position)); } void mouseUp (const juce::MouseEvent&) override { toca (-1); } juce::Rectangle<float> area (int) const; int cual (juce::Point<float>) const;
private:
    void toca (int); PolarisProcessor& proc; int puesta = -1; std::array<bool, kN> luz {};
};
}

class PolarisEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit PolarisEditor (PolarisProcessor&); ~PolarisEditor() override; void paint (juce::Graphics& g) override { g.fillAll (spl::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    bool isInterestedInFileDrag (const juce::StringArray&) override; void fileDragEnter (const juce::StringArray&, int, int) override { pantalla.encima = true; } void fileDragExit (const juce::StringArray&) override { pantalla.encima = false; } void filesDropped (const juce::StringArray&, int, int) override;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuSonido(); void menuNota(); void abre(); void avisa (const juce::String&); void avisaMidi(); void guardaVentana(); void sinReloj() { stopTimer(); } spl::Fonts fonts; spl::Pop pop; spl::Rec rec; spl::Btn caja, nota, tema; spl::Pantalla pantalla; spl::Riel modo, voces; spl::Teclas teclas; std::vector<std::unique_ptr<spl::Dial>> dials; juce::String texto;
private:
    struct Lona : juce::Component { PolarisEditor& e; explicit Lona (PolarisEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); PolarisProcessor& proc; spl::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; double sucioDesde = 0, espera = 0, avisoHasta = 0; bool sucio = false, listo = false; int aprendia = -1;
};
