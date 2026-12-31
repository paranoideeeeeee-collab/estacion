#pragma once
#include "Biblioteca.h"
#include <juce_gui_basics/juce_gui_basics.h>

// La galaxia: cada sonido es una estrella y el polvo que la rodea empuja y brilla con lo que suena. Todo se pinta en cuadritos.
namespace galaxia
{
extern double (*relojPrueba)(); double ahora();
class Pantalla : public juce::Component
{
public:
    explicit Pantalla (Biblioteca& b); void paint (juce::Graphics&) override; void resized() override; void cuadro (float nivel, bool suena);
    void pon (std::vector<int> visibles, bool encuadrar, bool algunFiltro); void elige (int i, bool volar, bool estallar); void ilumina (int instr); void entrada() { nacio = -1; estallo = false; } bool enEntrada() const { return nacio < 0 || ahora() - nacio < kDura; }
    std::function<void (int)> onToca, onMira, onMenu; int sel = -1, mira = -1;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    struct Ojo { double x = 0.5, y = 0.5, z = 1; }; Ojo ojo, va, casa; juce::Point<float> donde (int i) const;
private:
    static constexpr int MW = 440, MH = 324; static constexpr double kDura = 5.0; struct Grano { float x, y, a, b, e, v; }; struct Onda { float e, f; };
    float aX (float x) const { return (float) (((x - ojo.x) * ojo.z + 0.5) * W); } float aY (float y) const { return (float) (((y - ojo.y) * ojo.z + 0.5) * H); } static Ojo topa (Ojo); bool lejos() const { return va.z <= casa.z * 1.12; } int cerca (juce::Point<float>) const; void nube(); void hilos(); void cursor(); void pinta(); void cu (float x, float y, float z, float a); void caja (float x0, float y0, float x1, float y1, float a); void destello (float x, float y, float l, bool luz); void encuadra (bool algunFiltro);
    Biblioteca& bib; std::vector<int> L; std::vector<char> en; std::vector<float> meta, ya, hum; std::vector<int> hil; std::vector<Grano> gr; std::vector<Onda> ondas; juce::Image im; std::vector<juce::uint32> fondo; int W = 0, H = 0, pasaC = -1; float C = 3, esc = 1, niv = 0, golpe = 0, previo = 0, nace = 0, enNivel = 0; juce::Point<float> raton; juce::Point<double> inercia; double antes = 0, nacio = -1; bool estallo = false, suena = false, baja = false, mueve = false, movio = false; juce::Point<float> m0, mp; Ojo ojo0; double mt = 0; juce::uint32 tinta = 0; juce::Image::BitmapData* bd = nullptr;
};
}
