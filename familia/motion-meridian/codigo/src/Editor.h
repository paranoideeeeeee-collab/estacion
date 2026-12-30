#pragma once
#include "Ui.h"
#include "Marea.h"

namespace mmd
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (MeridianProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); } void mouseDown (const juce::MouseEvent& e) override; void mouseDrag (const juce::MouseEvent& e) override; void mouseUp (const juce::MouseEvent&) override { suelta(); } void suelta() { proc.motor.agarra = false; look.mano = false; } void paint (juce::Graphics&) override; void tick (double t);
private:
    void oye (float dt); MeridianProcessor& proc; Marea arte; Marea::Look look; double ultimo = 0; float manoDesde = 0, xDesde = 0; float techo = 0.05f; juce::Image fondo, cuadro; float escala = 0;
};
class Riel : public juce::Component                                                 // riel hundido con una tapa que se desliza: nombres o dibujitos
{
public:
    Riel (Fonts& f, MeridianProcessor& p, int par, juce::StringArray t, int cuantos, float tope) : fonts (f), proc (p), cual (par), textos (std::move (t)), n (cuantos), alto (tope) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.toca (cual, (float) juce::jlimit (0, n - 1, e.x * n / std::max (1, getWidth())) * alto / (float) (n - 1)); } void tick (bool ya = false) { const auto q = (float) juce::roundToInt (proc.dame (cual) * (float) (n - 1) / alto); if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } }
private:
    Fonts& fonts; MeridianProcessor& proc; int cual; juce::StringArray textos; int n; float alto, va = 0;
};
class Dado : public juce::Component                                                 // rueda cada vez que lo picas
{
public:
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPica) { rueda = 1; onPica(); repaint(); } } void tick() { if (rueda > 0) { rueda = std::max (0.0f, rueda - 0.065f); if (juce::roundToInt (rueda * 15) % 3 == 0) cara = 1 + r.nextInt (6); repaint(); } } std::function<void()> onPica;
private:
    float rueda = 0; int cara = 5; juce::Random r;
};
}

class MeridianEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MeridianEditor (MeridianProcessor&); ~MeridianEditor() override; void paint (juce::Graphics& g) override { g.fillAll (mmd::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuPresets(); void avisaMidi(); void paso (int); void guardaVentana(); void sinReloj() { stopTimer(); } mmd::Fonts fonts; mmd::Pop pop; mmd::Btn antesP, preset, luegoP, undo, tema; mmd::Dado dado; mmd::Pantalla pantalla; mmd::Riel formas, modo; std::vector<std::unique_ptr<mmd::Dial>> dials;
private:
    struct Lona : juce::Component { MeridianEditor& e; explicit Lona (MeridianEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void apuntaRate(); juce::Array<juce::File> mios() const; MeridianProcessor& proc; mmd::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; juce::Random suerte; double sucioDesde = 0, espera = 0; bool sucio = false, listo = false; int aprendia = -1, conSync = -1, grupo = 0, scroll = 0;
};
