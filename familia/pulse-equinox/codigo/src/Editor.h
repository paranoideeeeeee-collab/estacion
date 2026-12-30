#pragma once
#include "Ui.h"
#include "Polvo.h"

namespace peq
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (EquinoxProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t);
private:
    EquinoxProcessor& proc; Polvo arte; juce::Image fondo, cuadro; float escala = 0;
};
class Riel : public juce::Component                                                 // riel hundido con una tapa que se desliza: nombres o dibujitos
{
public:
    Riel (Fonts& f, EquinoxProcessor& p, int par, juce::StringArray t, int cuantos, float tope) : fonts (f), proc (p), cual (par), textos (std::move (t)), n (cuantos), alto (tope) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.toca (cual, (float) juce::jlimit (0, n - 1, e.x * n / std::max (1, getWidth())) * alto / (float) (n - 1)); } void tick (bool ya = false) { const auto q = (float) juce::roundToInt (proc.dame (cual) * (float) (n - 1) / alto); if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } }
private:
    Fonts& fonts; EquinoxProcessor& proc; int cual; juce::StringArray textos; int n; float alto, va = 0;
};
class Pasos : public juce::Component                                                // los 16 pasos: clic prende o apaga, y arrastrando se pintan varios
{
public:
    Pasos (EquinoxProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int i = cual (e.x); pinta = proc.dame (EquinoxProcessor::Paso + i) < 0.5f; proc.recuerda(); proc.toca (EquinoxProcessor::Paso + i, pinta ? 1.0f : 0.0f); } void mouseDrag (const juce::MouseEvent& e) override { const int i = cual (e.x); if (! e.mods.isPopupMenu() && (proc.dame (EquinoxProcessor::Paso + i) > 0.5f) != pinta) proc.toca (EquinoxProcessor::Paso + i, pinta ? 1.0f : 0.0f); } int cual (int x) const { return juce::jlimit (0, 15, (x - 3) * 16 / std::max (1, getWidth() - 6)); }
private:
    EquinoxProcessor& proc; bool pinta = true; int visto = -1; std::array<float, 16> luz {};
};
class Dado : public juce::Component                                                 // rueda cada vez que lo picas
{
public:
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPica) { rueda = 1; onPica(); repaint(); } } void tick() { if (rueda > 0) { rueda = std::max (0.0f, rueda - 0.065f); if (juce::roundToInt (rueda * 15) % 3 == 0) cara = 1 + r.nextInt (6); repaint(); } } std::function<void()> onPica;
private:
    float rueda = 0; int cara = 5; juce::Random r;
};
}

class EquinoxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EquinoxEditor (EquinoxProcessor&); ~EquinoxEditor() override; void paint (juce::Graphics& g) override { g.fillAll (peq::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuPresets(); void avisaMidi(); void paso (int); void guardaVentana(); void sinReloj() { stopTimer(); } peq::Fonts fonts; peq::Pop pop; peq::Btn antesP, preset, luegoP, undo, tema; peq::Dado dado; peq::Pantalla pantalla; peq::Riel modo, libre; peq::Pasos pasos; std::vector<std::unique_ptr<peq::Dial>> dials;
private:
    struct Lona : juce::Component { EquinoxEditor& e; explicit Lona (EquinoxEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void apuntaRate(); juce::Array<juce::File> mios() const; EquinoxProcessor& proc; peq::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; juce::Random suerte; double sucioDesde = 0, espera = 0; bool sucio = false, listo = false; int aprendia = -1, conSync = -1, grupo = 0, scroll = 0;
};
