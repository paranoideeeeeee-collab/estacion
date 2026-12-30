#pragma once
#include "Ui.h"
#include "Escombro.h"

namespace pxp
{
class Pantalla : public juce::Component                                             // sola, sin nada encima
{
public:
    Pantalla (PulsarProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick (double t);
private:
    PulsarProcessor& proc; Escombro arte; unsigned leido = 0; bool primera = true; juce::Image fondo, cuadro; float escala = 0;
};
class Riel : public juce::Component                                                 // riel hundido con una tapa que se desliza
{
public:
    Riel (Fonts& f, juce::StringArray t) : fonts (f), textos (std::move (t)), n (textos.size()) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && pon) pon (juce::jlimit (0, n - 1, e.x * n / std::max (1, getWidth()))); }
    void tick (bool ya = false) { const auto q = (float) lee(); int m = 0; for (int i = 0; i < n; ++i) m |= (viva && viva (i) ? 1 : 0) << i; if (m != vivas) { vivas = m; repaint(); } if (ya) va = q; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.36f; repaint(); } else if (va != q) { va = q; repaint(); } } std::function<int()> lee; std::function<void (int)> pon; std::function<bool (int)> viva;
private:
    Fonts& fonts; juce::StringArray textos; int n, vivas = -1; float va = 0;
};
class Dado : public juce::Component                                                 // rueda cada vez que lo picas
{
public:
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPica) { rueda = 1; onPica(); repaint(); } } void tick() { if (rueda > 0) { rueda = std::max (0.0f, rueda - 0.065f); if (juce::roundToInt (rueda * 15) % 3 == 0) cara = 1 + r.nextInt (6); repaint(); } } std::function<void()> onPica;
private:
    float rueda = 0; int cara = 5; juce::Random r;
};
class Teclas : public juce::Component                                               // dos octavas, de C3 a C5
{
public:
    Teclas (PulsarProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent& e) override { toca (cual (e.position)); } void mouseDrag (const juce::MouseEvent& e) override { toca (cual (e.position)); } void mouseUp (const juce::MouseEvent&) override { toca (-1); } juce::Rectangle<float> area (int) const;
private:
    int cual (juce::Point<float>) const; void toca (int); PulsarProcessor& proc; int puesta = -1; std::array<bool, 25> luz {};
};
}

class PulsarEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PulsarEditor (PulsarProcessor&); ~PulsarEditor() override; void paint (juce::Graphics& g) override { g.fillAll (pxp::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 320, H = 480, kAbre = 280;
    void ponTema (bool claro, bool guarda); void menuPerilla (int, juce::Point<float>); void menuPresets(); void menuMidi(); void paso (int); void guardaVentana(); void sinReloj() { stopTimer(); } pxp::Fonts fonts; pxp::Pop pop; pxp::Btn antesP, preset, luegoP, undo, midi, tema, prende; pxp::Dado dado; pxp::Pantalla pantalla; pxp::Riel voces; pxp::Teclas teclas; std::vector<std::unique_ptr<pxp::Dial>> dials;
private:
    struct Lona : juce::Component { PulsarEditor& e; explicit Lona (PulsarEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void apunta(); juce::Array<juce::File> mios() const; PulsarProcessor& proc; pxp::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; juce::Random suerte; double sucioDesde = 0; bool sucio = false, listo = false; int aprendia = -1, apuntado = -1, vistoMidi = 0, mago = -1, grupo = 0, scroll = 0;
};
