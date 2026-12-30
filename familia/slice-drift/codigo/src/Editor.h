#pragma once
#include "Bruma.h"

namespace sdr
{
enum class Signo { transient, grid, single, thru, reverse, loop, poly }; void signo (juce::Graphics&, Signo, juce::Point<float> centro, juce::Colour);
class Pad : public juce::Component                                                 // tecla fisica, como los botones de Drum Nova: blanca con su cantito, y en rosa la que esta puesta
{
public:
    Pad (Fonts& f, juce::String t, int s) : text (std::move (t)), dibujo (s), fonts (f) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } hundido = true; inicio = valor; repaint(); if (onJala == nullptr && onPica) onPica(); } void mouseUp (const juce::MouseEvent& e) override { const bool mio = hundido; hundido = false; repaint(); if (mio && onJala != nullptr && ! e.mouseWasDraggedSinceMouseDown() && onPica) onPica(); } void mouseDrag (const juce::MouseEvent& e) override { if (hundido && onJala && e.mouseWasDraggedSinceMouseDown()) onJala (inicio - e.getDistanceFromDragStartY() * (e.mods.isShiftDown() ? 0.05 : 0.5)); }
    template <class T> void set (T& c, T v) { if (c != v) { c = v; repaint(); } } juce::String text, abajo; bool on = false, apagado = false; double valor = 0; std::function<void()> onPica, onRight; std::function<void (double)> onJala; int dibujo;
private:
    Fonts& fonts; bool hundido = false; double inicio = 0;
};
class Palanca : public juce::Component                                             // interruptor cuadrado: un riel hundido y una tapa que se desliza al lado elegido
{
public:
    Palanca (Fonts& f, juce::String a, int da, juce::String b, int db) : fonts (f), text { std::move (a), std::move (b) }, dibujo { da, db } {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (onPica) onPica (e.x > getWidth() / 2); }
    void tick (bool l) { const float q = l ? 1.0f : 0.0f; if (std::abs (q - va) > 0.004f) { va += (q - va) * 0.38f; repaint(); } else if (va != q) { va = q; repaint(); } } std::function<void (bool)> onPica;
private:
    Fonts& fonts; juce::String text[2]; int dibujo[2]; float va = 0;
};
class Caja : public juce::Component                                                // el audio que esta puesto
{
public:
    Caja (Fonts& f) : fonts (f) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent&) override { if (onPica) onPica(); } template <class T> void set (T& c, T v) { if (c != v) { c = v; repaint(); } } juce::String text; bool vacia = true; std::function<void()> onPica;
private:
    Fonts& fonts;
};
class Grabar : public juce::Component { public: void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent&) override { if (onPica) onPica(); } bool on = false; float fase = 0; std::function<void()> onPica; };
class Teclas : public juce::Component                                              // el teclado, y encima la orilla que se jala para decidir cuantos slices
{
public:
    static constexpr int ARRIBA = 26; Teclas (Fonts& f, DriftProcessor& p) : fonts (f), proc (p) {} void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { if (sobre) { sobre = false; repaint(); } } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void tick();
private:
    struct Tecla { int nota; bool negra; juce::Rectangle<float> r; }; void acomoda(); float orilla() const; bool enOrilla (juce::Point<float>) const; int notaEn (juce::Point<float>) const; Fonts& fonts; DriftProcessor& proc; std::vector<Tecla> teclas; int n = 0, base = -1, desde = 0, toca = -1; bool sobre = false, jala = false; float ancho = 10, x0 = 0, rueda = 0; std::array<float, 128> brillo {};
};
}
class DriftEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer, private juce::TextEditor::Listener
{
public:
    explicit DriftEditor (DriftProcessor&); ~DriftEditor() override; void paint (juce::Graphics& g) override { g.fillAll (sdr::th.body2); } void resized() override; void timerCallback() override; bool isInterestedInFileDrag (const juce::StringArray&) override; void fileDragEnter (const juce::StringArray&, int, int) override { bruma.encima = true; } void fileDragExit (const juce::StringArray&) override { bruma.encima = false; } void filesDropped (const juce::StringArray&, int, int) override;
    // usados tambien por las pruebas
    static constexpr int W = 640, H = 640, kAbre = 450; void stopTimerForFilm() { stopTimer(); } void setTheme (bool light, bool save); void menuAudio(); void menuTira (int i, juce::Point<int>, double t); void menuBpm(); void menuPerilla (int destino, juce::Point<float>); void menuMidi(); void abre(); void escribeBpm();
    sdr::Pop pop; sdr::Grabar grabar; sdr::Caja caja; sdr::VolumeBar volumen; sdr::Btn midi, undo, tema; sdr::Bruma bruma; std::vector<std::unique_ptr<sdr::Dial>> dials; sdr::Palanca corte, modo; sdr::Pad reversa, repite, poly, sincro; sdr::Teclas teclas;
private:
    struct Content : juce::Component { DriftEditor& e; explicit Content (DriftEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void aviso (juce::String, double seg = 4.5); void guardaVentana(); void textEditorReturnKeyPressed (juce::TextEditor&) override; void textEditorEscapeKeyPressed (juce::TextEditor&) override { letras.setVisible (false); } void textEditorFocusLost (juce::TextEditor&) override { letras.setVisible (false); }
    DriftProcessor& proc; sdr::Fonts fonts; sdr::Look look; Content content { *this }; juce::TextEditor letras; std::unique_ptr<juce::FileChooser> chooser; juce::String texto; double avisoHasta = 0, sucioDesde = 0; int mago = -1, vistoMidi = 0; bool sucio = false, listo = false;
};
