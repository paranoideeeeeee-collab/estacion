#pragma once
#include "Pantalla.h"
#include "Reproductor.h"

namespace galaxia
{
struct Tema { bool claro = true; juce::Colour b1, b2, fg, dim, line, k1, k2, riel, tray, off, acc, accT, menu, marco, sombra, hundo; void pon (bool); };
extern Tema tm;
struct Letra { Letra(); juce::Font de (int peso, float px) const; juce::Typeface::Ptr cara[3]; };

class Lista : public juce::Component                                                  // solo pinta los renglones que se ven
{
public:
    Lista (Biblioteca& b, Letra& l) : bib (b), le (l) {} void pon (std::vector<int> v) { V = std::move (v); y = 0; repaint(); } void muestra (int sonido); void paint (juce::Graphics&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { corre (y - w.deltaY * 210); } void mouseMove (const juce::MouseEvent& e) override { const int k = en (e.position.y); if (k != sobre) { sobre = k; repaint(); } } void mouseExit (const juce::MouseEvent&) override { sobre = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; std::vector<int> V; int sel = -1; juce::String vacio; std::function<void (int)> onToca, onMenu, onArrastra; float y = 0;
private:
    int en (float py) const { const int k = (int) std::floor ((py + y) / 32); return k >= 0 && k < (int) V.size() ? k : -1; } void corre (float a) { y = std::clamp (a, 0.0f, std::max (0.0f, V.size() * 32.0f + 14 - getHeight())); repaint(); } Biblioteca& bib; Letra& le; int sobre = -1, baja = -1; bool ya = false;
};

class Panel : public juce::Component, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer, private juce::Timer, private juce::TextEditor::Listener
{
public:
    Panel (juce::File datos, bool conSonido); ~Panel() override; void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; } void filesDropped (const juce::StringArray&, int, int) override;
    void tic(); void toca (int i, bool mapa, double desde = 0); void filtrar (bool encuadrar = true); void ponChico (bool); void ponTema (bool claro); void guardaAjustes(); juce::File copiaPara (int i); int semis (const Sonido&) const; void agregaCarpeta(); void revisaSiToca(); void abre (int cual);
    Letra le; Biblioteca bib; Reproductor son; Pantalla gal; Lista lis; juce::TextEditor busca; Filtro f; int sel = -1, centro = -1, fijo = -1; bool chico = false; std::vector<int> L; juce::File casa; juce::ValueTree aj { "ajustes" }; std::function<void()> onMedida; std::function<void (const juce::StringArray&)> pruebaArrastre;
    enum Id { nada, todo, uno, loops, tono_, tempo_, favs, carp, mini, tema, cor, play, onda, arr, tecla = 100, etiqueta = 200, flota = 1000 }; juce::Rectangle<float> zona (int id) const; int flotando = 0;          // flotando: 0 nada, 1 tono, 2 tempo, 3 carpetas, 4 menu de un sonido, 5 salidas
private:
    struct Zona { juce::Rectangle<float> r; int id; }; struct Flota : juce::Component { explicit Flota (Panel& p_) : p (p_) {} Panel& p; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; juce::Rectangle<float> caja; std::vector<Zona> z; int sobre = -1, agarra = 0; };
    void timerCallback() override { tic(); } void textEditorTextChanged (juce::TextEditor&) override; void textEditorReturnKeyPressed (juce::TextEditor&) override; void textEditorEscapeKeyPressed (juce::TextEditor&) override;
    int en (juce::Point<float>) const; void pica (int id, juce::Point<float>); void armaFlota(); void picaFlota (int id); void cierra(); void lista(); void teclado (juce::Graphics&, juce::Rectangle<float>, int marcada, int punto, bool apagado); static std::vector<Zona> teclas (juce::Rectangle<float>); void arrastra (int i); void boton (juce::Graphics&, int id, const juce::String&, bool on, bool flecha); void icono (juce::Graphics&, int id, bool on); const Sonido* visto() const; bool vacio() const { return bib.carpetas.isEmpty(); } void pintaOnda (juce::Graphics&); juce::String abrevia (int) const; void miraCarpetas(); void ponCursor (int id);
    std::vector<Zona> z; Flota flo { *this }; int sobre = 0, baja = 0, menuDe = -1; bool yaArrastro = false; std::array<int, kInstr> cuantos {}; std::unique_ptr<juce::FileChooser> elector; juce::uint32 ultimaRev = 0; bool sonaba = false; int cuadros = 0; juce::Rectangle<float> rLcd, rOnda, rNom; std::unique_ptr<juce::TooltipWindow> globo; bool conSonido_; std::shared_ptr<const Toma> formaDe; std::vector<juce::String> salidas; juce::String leido;
};
}
