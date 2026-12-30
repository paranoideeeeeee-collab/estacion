#pragma once
#include "Ui.h"
#include "Nebulosa.h"

namespace cnb
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (NebulaProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t);
private:
    void oye (float dt); NebulaProcessor& proc; Nebulosa arte; Nebulosa::Look look; double ultimo = 0; float techo = 0.05f; juce::Image fondo, cuadro; float escala = 0;
};
class Riel : public juce::Component                                                 // riel hundido con una tapa que se desliza: nombres o dibujitos
{
public:
    Riel (Fonts& f, NebulaProcessor& p, int par, juce::StringArray t, int cuantos) : fonts (f), proc (p), cual (par), textos (std::move (t)), n (cuantos) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.toca (cual, (float) juce::jlimit (0, n - 1, e.x * n / std::max (1, getWidth()))); } void tick (bool ya = false) { const auto q = (float) proc.entero (cual); if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } }
private:
    Fonts& fonts; NebulaProcessor& proc; int cual; juce::StringArray textos; int n; float va = 0;
};
class Dado : public juce::Component                                                 // rueda cada vez que lo picas
{
public:
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPica) { rueda = 1; onPica(); repaint(); } } void tick() { if (rueda > 0) { rueda = std::max (0.0f, rueda - 0.065f); if (juce::roundToInt (rueda * 15) % 3 == 0) cara = 1 + r.nextInt (6); repaint(); } } std::function<void()> onPica;
private:
    float rueda = 0; int cara = 5; juce::Random r;
};
}

class NebulaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NebulaEditor (NebulaProcessor&); ~NebulaEditor() override; void paint (juce::Graphics& g) override { g.fillAll (cnb::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuPresets(); void paso (int); void guardaVentana(); void sinReloj() { stopTimer(); } cnb::Fonts fonts; cnb::Pop pop; cnb::Btn antesP, preset, luegoP, undo, sync, tema; cnb::Dado dado; cnb::Pantalla pantalla; cnb::Riel modos, vaivenes; std::vector<std::unique_ptr<cnb::Dial>> dials;
private:
    struct Lona : juce::Component { NebulaEditor& e; explicit Lona (NebulaEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void apuntaRate(); juce::Array<juce::File> mios() const; NebulaProcessor& proc; cnb::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; juce::Random suerte; double sucioDesde = 0; bool sucio = false, listo = false; int aprendia = -1, conSync = -1, visto = -1, grupo = 0, scroll = 0;
};
