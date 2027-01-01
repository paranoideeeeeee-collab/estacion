#pragma once
#include "Mapa.h"
#include "Grabador.h"
#include "Actualiza.h"

namespace galaxia
{
class Lista : public juce::Component                                                  // solo pinta los renglones que se ven
{
public:
    static constexpr float R = 36; Lista (Biblioteca& b, Letra& l) : bib (b), le (l) {} void pon (std::vector<int> v) { V = std::move (v); y = ym = 0; nacio = ahora(); repaint(); } void quita (std::vector<int> v) { V = std::move (v); corre (ym); repaint(); } void muestra (int sonido); void paint (juce::Graphics&) override; bool cuadro (float dt, float nivel, bool suena);
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { corre (ym - w.deltaY * 240); } void mouseMove (const juce::MouseEvent& e) override; void mouseExit (const juce::MouseEvent&) override { sobre = -1; enCor = false; } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    std::vector<int> V; int sel = -1; String vacio; std::function<void (int)> onToca, onMenu, onArrastra, onFav; float y = 0;
private:
    int en (float py) const { const int k = (int) std::floor ((py + y) / R); return k >= 0 && k < (int) V.size() ? k : -1; } void corre (float a) { ym = std::clamp (a, 0.0f, std::max (0.0f, (float) V.size() * R + 10 - (float) getHeight())); } Biblioteca& bib; Letra& le; int sobre = -1, baja = -1; bool ya = false, enCor = false, suena = false; float ym = 0, niv = 0; double nacio = -9; std::map<int, float> luz;
};

class Panel : public juce::Component, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer, private juce::Timer, private juce::TextEditor::Listener
{
public:
    Panel (juce::File datos, bool conSonido, juce::File motores = {}); ~Panel() override; void paint (juce::Graphics&) override; void paintOverChildren (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; } void fileDragEnter (const juce::StringArray&, int, int) override { mapa.soltando = true; } void fileDragExit (const juce::StringArray&) override { mapa.soltando = false; } void filesDropped (const juce::StringArray&, int, int) override;
    void tic(); void paso (float dt); void toca (int i, bool mapa, double desde = 0); void filtrar (bool quieta = false); void ponChico (bool); void ponTema (bool claro); void guardaAjustes(); juce::File copiaPara (int i); int semis (const Sonido&) const; void agregaCarpeta(); void revisaSiToca(); void abre (int cual); void cierra(); void favorito (int i); void oculta (int i, bool); void mostrarTodos(); void verOcultos (bool); void deshaz(); void graba (bool); bool pendiente_() const { return pendiente.isNotEmpty(); } void guardado (const juce::File&, bool loop); void enfoca (int grupo);
    Letra le; Actualiza act; std::function<void()> onReinicia; int fingeAct = 0; Biblioteca bib; Reproductor son; Mapa mapa; Lista lis; Grabador grab { le, son }; juce::TextEditor busca; Filtro f; int sel = -1, centro = -1, fijo = -1; bool chico = false; int nOcu = 0; std::vector<int> L; juce::File casa; juce::ValueTree aj { "ajustes" }; std::function<void()> onMedida, onMin, onMax, onCierra; std::function<void (const juce::StringArray&)> pruebaArrastre; bool moverVentana = true, forzarReposo = false;
    enum Id { nada, play, anillo, cor, mas, arr, tema, mini, minz, maxz, cerrar, flota, nuevo, rec, tecla = 100 }; RF zona (int id) const; int flotando = 0;                                    // flotando: 0 nada, 1 tono, 2 tempo, 3 carpetas, 4 menu de un sonido, 5 salidas
    struct Zona { RF r; int id; };
    struct Barra : juce::Component                                                    // la barra de abajo: lo que eliges se estira y dice su nombre
    {
        enum { todo, uno, loops, favs, tono_, tempo_, forma, carp, ocu, rec_, nB }; explicit Barra (Panel& p_) : p (p_) {} Panel& p; void paint (juce::Graphics&) override; bool cuadro (float dt); void mouseMove (const juce::MouseEvent& e) override { pon (en (e.position)); } void mouseExit (const juce::MouseEvent&) override { pon (-1); } void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { baja = -1; } bool hitTest (int x, int y) override { return caja().contains ((float) x, (float) y); }
        int en (PF) const; RF zona (int k) const; RF caja() const; float an (int k) const { return k == ocu ? std::max (0.0f, w[k].x) : std::max (30.0f, w[k].x); }          // el de ocultos solo sale si hay
        bool prendido (int k) const; String dice (int k) const; void pon (int k) { if (k != sobre) { sobre = k; setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); } } Resorte w[nB], pul[nB], gira, corre; float luz[nB] {}, on[nB] {}, pop = 0; int sobre = -1, baja = -1, ult = 0; bool primera = true;
    } barra { *this };
    juce::Point<int> medida() const { return chico ? juce::Point<int> (252, 416) : juce::Point<int> ((int) aj.getProperty ("anchoC", 894), (int) aj.getProperty ("altoC", 620)); }
#ifndef GALAXY_PRUEBAS
private:
#endif
    struct Flota : juce::Component { explicit Flota (Panel& p_) : p (p_) {} Panel& p; void paint (juce::Graphics&) override; void contenido (juce::Graphics&); void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; RF caja; PF ancla; std::vector<Zona> z; int sobre = -1, agarra = 0; Resorte abre; } flo { *this };
    struct Deshacer : juce::Component { explicit Deshacer (Panel& p_) : p (p_) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } Panel& p; void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { enc = true; } void mouseExit (const juce::MouseEvent&) override { enc = false; } void mouseDown (const juce::MouseEvent&) override { p.deshaz(); } float a = 0, l = 0; double hasta = -9; bool enc = false; } des { *this }; std::vector<std::pair<std::vector<uint64_t>, bool>> hecho; int selV = -1; int primero() const; void cambiaron (bool deshacer); void ponDes();
    struct Chispa { float x, y, vx, vy, e, v, r; }; void timerCallback() override { tic(); } void textEditorTextChanged (juce::TextEditor&) override; void textEditorReturnKeyPressed (juce::TextEditor&) override; void textEditorEscapeKeyPressed (juce::TextEditor&) override; void textEditorFocusLost (juce::TextEditor&) override { repaint (0, 0, getWidth(), 54); }
    int en (PF) const; void pica (int id, PF); void armaFlota(); void picaFlota (int id); void lista (bool quieta = false); static std::vector<Zona> teclas (RF); void arrastra (int i); const Sonido* visto() const; bool vacio() const { return bib.carpetas.isEmpty(); } void pintaDisco (juce::Graphics&); void pintaTeclas (juce::Graphics&, bool apagado); void ponFondo (float e); float hov (int id) const { const auto i = luz.find (id); return i == luz.end() ? 0 : i->second; } float apr (int id) const { const auto i = hunde.find (id); return i == hunde.end() ? 0 : i->second.x; } void ventanita (juce::Graphics&); void lee_ (const Sonido*); RF cajaBusca() const;
    std::vector<Zona> z; std::map<int, float> luz; std::map<int, Resorte> hunde; int sobre = 0, baja = 0, menuDe = -1; bool yaArrastro = false, pendLoop = false; String pendiente; double pendT = 0; std::unique_ptr<juce::FileChooser> elector; juce::uint32 ultimaRev = 0; int cuadros = 0; RF rP, rC, rL, rNom, rTec, rBus; PF cD; float eD = 1; std::shared_ptr<const Toma> formaDe; std::vector<String> salidas; String leido, nomA, nomB, metaT; bool conSonido_; juce::Image fondoIm; static constexpr int kB = 96; std::array<float, kB> barraY {}, barraM {}; Matriz mIzq, mDer; String lIzq, lDer; float actA = 0; int actE = 0; float niv = 0, tocaA = 0, nomT = 1, busA = 0; double posV = 0; std::vector<Chispa> ch; Resorte latido; double antes = 0; juce::ComponentDragger jala; bool moviendoV = false; double saludo = 0, toque = 0; juce::Point<float> ultRaton;
};
}
