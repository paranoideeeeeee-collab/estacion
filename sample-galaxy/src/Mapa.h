#pragma once
#include "Estilo.h"

// La pantalla: cada puntito es un sample. Se acomodan de tres formas: galaxia (cerca de los que suenan parecido), bocinas o pistas, y pasan de una a otra volando.
namespace galaxia
{
class Mapa : public juce::Component
{
public:
    explicit Mapa (Biblioteca& b, Letra& l) : bib (b), le (l) { setOpaque (true); }
    void pon (const std::vector<int>& visibles, int foco, const String& titulo); void elige (int i, bool onda); void entrada(); bool cuadro (float dt, float nivel, bool suena);          // cuadro: true si hay que repintar
    void paint (juce::Graphics&) override; void resized() override { reparte (false); } PF donde (int i) const; PF centro (int grupo) const { return { gr[(size_t) grupo].x.x, gr[(size_t) grupo].y.x }; } bool quieto() const { return ! moviendo; }
    std::function<void (int)> onToca, onMira, onMenu, onFoco; std::function<void()> onAtras; juce::Rectangle<float> globo;          // donde esta el nombre del punto que tocas
    int sel = -1, mira = -1; bool chica = false, soltando = false, aparte = false;          // aparte: viendo los ocultos, se regresa con la flecha
    bool descansa = false; float reposo() const { return rep; } int forma = 0; void ponForma (int k) { forma = k; reparte (true); }          // 0 galaxia, 1 bocinas, 2 pistas
    float bajo = 84;             // bajo: lo que tapa la barra
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { baja = false; } void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    struct Punto { float x = 0, y = 0, vx = 0, vy = 0, tx = 0, ty = 0, r = 0, tr = 0, a = 0, ta = 0, espera = 0, lugar = 0, gr = 0.5f, ga = 0; int g = -1; }; struct Grupo { std::vector<int> l; Resorte x, y, r; RF caja; float s = 6, letra = 0, tl = 0, pasa = 0; Matriz n; }; struct Onda { float x, y, e, f; };
    void reparte (bool escalona); std::vector<PF> lugares (int grupo, float x, float y, float ancho, float alto, float paso); RF limites (const std::vector<int>&, bool junto) const; bool apretado() const; std::vector<PF> regados (const std::vector<int>&, RF, bool junto, float& paso); int enNombre (PF) const; RF placa (int grupo) const; std::vector<RF> tapa; int cerca (PF) const; int grupoEn (PF) const; void apunta (PF); void punto (float x, float y, float r, juce::uint32 c, float a); void aro (float x, float y, float r, float w, juce::uint32 c, float a);
    Biblioteca& bib; Letra& le; std::vector<Punto> P; std::array<Grupo, kInstr> gr; std::vector<Onda> ondas; std::vector<int> pares; std::vector<std::pair<int, float>> brinco; int foco = -1, pasaG = -1, total = 0; double t = 0; float niv = 0, previo = 0, enNivel = 0, nace = 0, polvo = 0, vacio = 1, sopla = 0; bool suena = false, moviendo = true, baja = false, primera = true, dentro = false; PF raton { -999, -999 }; PF gira (int i, float x, float y) const; void espiral(); void hermanos(); float rep = 0, giro = 0, trazo = 1, atento = 0; int trazoDe = -2; PF par; Resorte ex, ey, ea; Matriz tit, num; String titulo_; juce::Image im; juce::Image::BitmapData* bd = nullptr; float esc = 1; double llegue = -10; int cuenta = 0;
};
}
