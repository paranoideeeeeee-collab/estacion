#pragma once
#include "Ui.h"
#include "Polvo.h"

namespace mob
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (OrbitProcessor& p) : proc (p) {} void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu() || ! proc.onda()) return; xDesde = e.position.x; manoDesde = proc.motor.mano; proc.motor.agarra = true; } void mouseDrag (const juce::MouseEvent& e) override { if (proc.motor.agarra) proc.motor.mano = manoDesde + (e.position.x - xDesde) / (float) std::max (1, getWidth()) * 2; } void mouseUp (const juce::MouseEvent&) override { proc.motor.agarra = false; } void paint (juce::Graphics&) override; void tick (double t);
private:
    OrbitProcessor& proc; Polvo arte; float manoDesde = 0, xDesde = 0; juce::Image fondo, cuadro; float escala = 0;
};
class Riel : public juce::Component                                                 // riel hundido con una tapa que se desliza: nombres o dibujitos
{
public:
    Riel (Fonts& f, OrbitProcessor& p, int par, juce::StringArray t, int cuantos, float tope) : fonts (f), proc (p), cual (par), textos (std::move (t)), n (cuantos), alto (tope) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.toca (cual, (float) juce::jlimit (0, n - 1, e.x * n / std::max (1, getWidth())) * alto / (float) (n - 1)); } void tick (bool ya = false) { const auto q = (float) juce::roundToInt (proc.dame (cual) * (float) (n - 1) / alto); if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } }
private:
    Fonts& fonts; OrbitProcessor& proc; int cual; juce::StringArray textos; int n; float alto, va = 0;
};
class Pasos : public juce::Component                                                // los 16 pasos: clic prende o apaga, y arrastrando se pintan varios
{
public:
    Pasos (OrbitProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int i = cual (e.x); pinta = proc.dame (OrbitProcessor::Paso + i) < 0.5f; proc.recuerda(); proc.toca (OrbitProcessor::Paso + i, pinta ? 1.0f : 0.0f); } void mouseDrag (const juce::MouseEvent& e) override { const int i = cual (e.x); if (! e.mods.isPopupMenu() && (proc.dame (OrbitProcessor::Paso + i) > 0.5f) != pinta) proc.toca (OrbitProcessor::Paso + i, pinta ? 1.0f : 0.0f); } int cual (int x) const { return juce::jlimit (0, 15, (x - 3) * 16 / std::max (1, getWidth() - 6)); }
private:
    OrbitProcessor& proc; bool pinta = true; int visto = -1; std::array<float, 16> luz {};
};
class Dado : public juce::Component                                                 // rueda cada vez que lo picas
{
public:
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPica) { rueda = 1; onPica(); repaint(); } } void tick() { if (rueda > 0) { rueda = std::max (0.0f, rueda - 0.065f); if (juce::roundToInt (rueda * 15) % 3 == 0) cara = 1 + r.nextInt (6); repaint(); } } std::function<void()> onPica;
private:
    float rueda = 0; int cara = 5; juce::Random r;
};
}

class OrbitEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OrbitEditor (OrbitProcessor&); ~OrbitEditor() override; void paint (juce::Graphics& g) override { g.fillAll (mob::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuPresets(); void avisaMidi(); void paso (int); void guardaVentana(); void sinReloj() { stopTimer(); } mob::Fonts fonts; mob::Pop pop; mob::Btn antesP, preset, luegoP, undo, tema; mob::Dado dado; mob::Pantalla pantalla; mob::Riel modo, libre, formas; mob::Pasos pasos; std::vector<std::unique_ptr<mob::Dial>> dials;
private:
    struct Lona : juce::Component { OrbitEditor& e; explicit Lona (OrbitEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void apunta(); juce::Array<juce::File> mios() const; OrbitProcessor& proc; mob::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; juce::Random suerte; double sucioDesde = 0, espera = 0; bool sucio = false, listo = false; int aprendia = -1, apuntado = -1, grupo = 0, scroll = 0;
};
