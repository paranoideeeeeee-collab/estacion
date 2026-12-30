#pragma once
#include "Estilo.h"
#include <set>

namespace firmament
{
// Un plugin: su ventana completa con la pantalla en movimiento, que hace, y un solo boton que siempre dice lo que sigue
class Tarjeta : public juce::Component
{
public:
    static constexpr int PIE = 89, MINIMO = 118; Tarjeta (Fonts&, Ficha); void paint (juce::Graphics&) override; void resized() override; void poner (Ficha, Estado, const Nucleo&); static juce::Point<int> medida (const Ficha&); static juce::Point<float> tamano (const Ficha&, float e); void medir (juce::Point<float> m) { mide = m; resized(); } void latir (double ahora);
    void ocupar (float cuanto, String que); void libre(); void decir (String t, bool mal); bool ocupada() const { return avance >= 0; } void elegible (bool si, bool puesta) { if (eligiendo == si && elegida == puesta) return; eligiendo = si; elegida = puesta; if (si) dicho = {}; botones(); repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (eligiendo && ! e.mods.isPopupMenu() && onElige) onElige(); } void mouseEnter (const juce::MouseEvent&) override { if (eligiendo) repaint(); } void mouseExit (const juce::MouseEvent&) override { if (eligiendo) repaint(); } Ficha ficha; Estado estado; Btn boton, mas; std::function<void()> onBoton, onMas, onElige;
private:
    void botones() { const bool v = avance < 0 && ! eligiendo; boton.setVisible (v); mas.setVisible (v && estado.instalado && ! ficha.retirado); } bool eligiendo = false, elegida = false; Fonts& fonts; juce::Image foto, hoja; struct Lista { juce::Image im; juce::Rectangle<int> de; } listaFoto, listaHoja; juce::Rectangle<float> cuerpo, lcd; juce::Point<float> mide;  int cuadro = 0, cuadros = 1, columnas = 1, ms = 70; bool completo = false; float avance = -1; String que, dicho; bool mal = false; juce::int64 marca = 0;
};

class Pestanas : public juce::Component                                            // riel hundido con las categorias
{
public:
    explicit Pestanas (Fonts& f) : fonts (f) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { const int i = en (e.position.x); if (i >= 0 && i != cual) { cual = i; repaint(); if (onCambia) onCambia(); } } void mouseMove (const juce::MouseEvent& e) override { const int i = en (e.position.x); if (i != sobre) { sobre = i; repaint(); } } void mouseExit (const juce::MouseEvent&) override { sobre = -1; repaint(); } int poner (const juce::StringArray&); juce::StringArray nombres; int cual = 0, sobre = -1; std::function<void()> onCambia;
private:
    int en (float x) const { for (int i = 0; i < (int) orilla.size() - 1; ++i) if (x >= orilla[(size_t) i] && x < orilla[(size_t) i + 1]) return i; return -1; } Fonts& fonts; std::vector<float> orilla;
};

class Panel : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    Panel (Nucleo&, File ajustes); ~Panel() override; void paint (juce::Graphics&) override; void resized() override; void timerCallback() override; bool trabajando() const { return trabajo != nullptr && trabajo->isThreadRunning(); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& x : f) if (x.endsWithIgnoreCase (".zip")) return ! trabajando(); return false; } void fileDragEnter (const juce::StringArray&, int, int) override { encima = true; lona.repaint(); } void fileDragExit (const juce::StringArray&) override { encima = false; lona.repaint(); } void filesDropped (const juce::StringArray&, int, int) override; void revisarDescargas (bool obligado = false);
    void buscar(); void instalar (std::vector<String> ids); void borrar (std::vector<String> ids); void elegir (bool); void picar (const String& id); void ponerBarra(); void limpiar(); bool eligiendo = false; std::set<String> elegidas; void menu (int i); void ponerTema (bool claro, bool guardar); void pararReloj() { stopTimer(); } std::vector<std::unique_ptr<Tarjeta>> tarjetas; Pop pop; Btn todo, busca, tema, carpeta, inicio, hub, elige_, todos, limpia, baja, borra; Pestanas pestanas; std::vector<std::pair<String, juce::Rectangle<float>>> titulos; String aviso;
    std::function<void (std::function<void()>)> enFila; static bool yaInstalada(); static File casa(); static void quitarEstacion(); static bool veniaDeEstacion(); void instalarme(); void actualizarme(); void acomodar();
private:
    struct Trabajo : juce::Thread { std::function<void()> f; explicit Trabajo (std::function<void()> x) : juce::Thread ("trabajo"), f (std::move (x)) {} void run() override { f(); } };
    void lanzar (std::function<void()>); void refrescar(); void abrir (const Ficha&); void accion (const String& id, String que, std::function<Res()>, String alFinal); Tarjeta* de (const String& id);
    Nucleo& nucleo; File ajustes; Fonts fonts; Look look; struct Lona : juce::Component { Panel& p; explicit Lona (Panel& x) : p (x) {} void paint (juce::Graphics& g) override { p.pintar (g); } } lona { *this }; void pintar (juce::Graphics&); juce::Viewport vista; struct Rejilla : juce::Component { Panel& p; explicit Rejilla (Panel& x) : p (x) {} void paint (juce::Graphics& g) override { for (auto& t : p.titulos) if (g.getClipBounds().toFloat().intersects (t.second)) put (g, p.fonts.at (2, 17), th.fg, t.first, t.second, juce::Justification::centredLeft); } } rejilla { *this };
    std::unique_ptr<Trabajo> trabajo; juce::CriticalSection candado; std::map<String, std::pair<float, String>> avances; std::atomic<bool> salir { false }; std::unique_ptr<juce::FileChooser> elige; bool buscando = false, encima = false; double proximaRevision = 0; juce::int64 marcaDescargas = 0; String fuenteVista { nucleo.fuente() }; void siCambioFuente(); void avisar (const juce::StringArray& antes); juce::StringArray ids() const { juce::StringArray l; for (auto& f : nucleo.catalogo().plugins) l.add (f.id + f.version); return l; } int W = 980, alto = 640, guardado = 0; double cambioTamano = 0; bool listo = false; juce::int64 sobra = 0; std::vector<String> marcadas (bool puestos) const;
};
} // namespace firmament
