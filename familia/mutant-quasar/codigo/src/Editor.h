#pragma once
#include "Ui.h"
#include "Mutacion.h"

namespace muq
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (QuasarProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t);
private:
    void oye (float dt); QuasarProcessor& proc; Mutacion arte; Mutacion::Look look; double ultimo = 0; float techo = 0.05f; juce::Image fondo, cuadro; float escala = 0;
};
class Dado : public juce::Component                                                 // rueda cada vez que lo picas
{
public:
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPica) { rueda = 1; onPica(); repaint(); } } void tick() { if (rueda > 0) { rueda = std::max (0.0f, rueda - 0.065f); if (juce::roundToInt (rueda * 15) % 3 == 0) cara = 1 + r.nextInt (6); repaint(); } } std::function<void()> onPica;
private:
    float rueda = 0; int cara = 5; juce::Random r;
};
}

class QuasarEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit QuasarEditor (QuasarProcessor&); ~QuasarEditor() override; void paint (juce::Graphics& g) override { g.fillAll (muq::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 506, H = 462, kAbre = 400;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuTipo (int); void menuPresets(); void paso (int); void guardaVentana(); void sinReloj() { stopTimer(); } muq::Pop pop; muq::Btn antesP, preset, luegoP, undo, tema; muq::Dado dado; muq::Pantalla pantalla; std::vector<std::unique_ptr<muq::Dial>> dials; std::vector<std::unique_ptr<muq::Btn>> tipos;
private:
    struct Lona : juce::Component { QuasarEditor& e; explicit Lona (QuasarEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); juce::Array<juce::File> mios() const; QuasarProcessor& proc; muq::Fonts fonts; muq::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; juce::Random suerte; double sucioDesde = 0; bool sucio = false, listo = false; int aprendia = -1, grupo = 0, scroll = 0;
};
