#pragma once
#include "Dibujos.h"

class DrumEditor;
namespace nova
{
// La pantallita: la onda del sonido elegido con sus recortes, la explosion de cada golpe y la nebulosa cuando corre la secuencia
class Pantalla : public juce::Component
{
public:
    Pantalla (DrumProcessor& p, Fonts& f) : proc (p), fonts (f) { for (auto& v : vistos) v = 0; } void paint (juce::Graphics&) override; void tick (double now); void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { sobre = 0; repaint (0, 0, getWidth(), 22); } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void miraOnda (double seg) { ondaHasta = ahora() + seg; } void aviso (juce::String t, double seg = 4); std::function<void()> onMenu; std::array<float, kPads> luz {};
private:
    void calcula(); int asa (juce::Point<float>) const; float frac (float x) const { return juce::jlimit (0.0f, 1.0f, ((x - 11) / lcd.C - 3) / (float) (lcd.W - 6)); } DrumProcessor& proc; Fonts& fonts; Lcd lcd { 95, 30, 2.8f }; Nebulosa neb; std::vector<float> fantasma, onda; Ajustes hechos; const Sonido* deQuien = nullptr; int cols = 0, sobre = 0, jala = 0; float finJala = 1, neblina = 0, techo = 1; double antes = 0, ondaHasta = 0, avisoHasta = 0; juce::String texto; std::array<uint32_t, kPads> vistos; struct { Rasgos q; float z = 0; double t = -9; int s = 0; } golpe; bool ensucia = true; juce::String nombre, nota;
};
// Los 16 botones, siempre a la izquierda, y a su lado los 16 pasos de cada uno
class Tablero : public juce::Component
{
public:
    Tablero (DrumProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void tick (const std::array<float, kPads>& luz); void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { quita(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static constexpr int W0 = 850; static constexpr float X = 336, YS = 66, PIT = 22.6f, FH = 19, X0 = X + 104, PX = 25.6f, CW = 23; float abre = 0; int patron = 0, encima = -1; bool hitTest (int, int) override; std::function<void (int, juce::Point<float>)> onPad; std::function<void (int, int, juce::Point<float>)> onPaso; std::function<void (juce::String)> onTexto; juce::Rectangle<float> deBoton (int k) const; juce::Rectangle<float> deFila (int k) const; int cual (juce::Point<float>) const; juce::Rectangle<float> dePaso (int k, int s) const { return { X0 + (float) s * PX, YS + (float) (15 - k) * PIT, CW, FH }; }
private:
    enum Que { Nada, Boton, Fila, Celda, M, S }; struct Donde { Que q = Nada; int k = -1, s = -1; bool operator== (const Donde& o) const { return q == o.q && k == o.k && s == o.s; } }; Donde donde (juce::Point<float>) const; juce::Rectangle<float> area (const Donde&) const; void quita() { if (hover.q != Nada) { const auto a = area (hover); hover = {}; repaint (a.expanded (3).toNearestInt()); } } void celda (juce::Graphics&, int k, int s, float alfa); int en (float x) const; void fuerza (int k, int s, int v);
    DrumProcessor& proc; Fonts& fonts; Donde hover; std::array<float, kPads> luz {}; int paso = -1; uint32_t version = 0, mudos = 0, solos = 0; int elegido = -1; enum Gesto { Libre, Duda, Pinta, Fuerza } gesto = Libre; int gk = 0, gs = 0, ult = 0, base = 0; bool borra = false, estaba = false; Paso pincel; juce::Point<float> desde;
};
class Barra : public juce::Component                                                // Swing: un deslizador delgadito con su nombre y su valor
{
public:
    Barra (DrumProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } jala = true; proc.paramG (Swing)->beginChangeGesture(); mouseDrag (e); } void mouseDrag (const juce::MouseEvent& e) override { if (jala) { proc.paramG (Swing)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - A) / B)); repaint(); } } void mouseUp (const juce::MouseEvent&) override { if (jala) proc.paramG (Swing)->endChangeGesture(); jala = false; } void mouseDoubleClick (const juce::MouseEvent&) override { proc.ponG (Swing, 50); } void tick() { if (const float v = proc.global (Swing); v != visto) { visto = v; repaint(); } } std::function<void()> onRight; bool waiting = false;
private:
    static constexpr float A = 48, B = 84; DrumProcessor& proc; Fonts& fonts; bool jala = false; float visto = -1;
};
} // namespace nova

class DrumEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit DrumEditor (DrumProcessor&); ~DrumEditor() override; void paint (juce::Graphics& g) override { g.fillAll (nova::th.body2); } void resized() override; void timerCallback() override; bool isInterestedInFileDrag (const juce::StringArray&) override; void fileDragEnter (const juce::StringArray& f, int x, int y) override { fileDragMove (f, x, y); } void fileDragMove (const juce::StringArray&, int, int) override; void fileDragExit (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override;
    // usados tambien por las pruebas
    static constexpr int WC = 320, WA = 864, H = 480, kAbre = 280; void stopTimerForFilm() { stopTimer(); } void setTheme (bool light, bool save); void secuenciar (bool abrir, bool animado); bool abierto() const { return meta > 0.5f; } void menuKits(); void menuSecs(); void menuPad (int, juce::Point<float>); void menuPaso (int, int, juce::Point<float>); void menuPerilla (int, juce::Point<float>); void menuMidi(); void menuSaca(); nova::Pop pop; nova::Btn midi, tema, antesK, kit, luegoK, tocar, cadena, antesS, sec, luegoS, undo, redo, abrir; std::array<std::unique_ptr<nova::Btn>, 4> pats; nova::Saca saca; nova::Pantalla lcd; nova::Tablero tab; std::vector<std::unique_ptr<nova::Dial>> dials; nova::VolumeBar volumen; nova::Barra swing;
private:
    struct Content : juce::Component { DrumEditor& e; explicit Content (DrumEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void acomoda(); void tamano(); void apunta(); void guardaVentana(); void pasoKit (int); void pasoSec (int); std::vector<int> ordenSecs() const; void menuGeneros (bool sec); void elige (const juce::String& titulo, const juce::File& dir, const juce::String& patron, bool guardar, std::function<void (juce::File)>); juce::Array<juce::File> mios (bool sec) const; void jala(); void asistente (int paso);
    DrumProcessor& proc; nova::Fonts fonts; nova::Look look; Content content { *this }; std::unique_ptr<juce::FileChooser> chooser; float m = 0, meta = 0; double antes = 0, sucioDesde = 0; int apuntado = -1, vistoMidi = 0, genero = 0, scroll = 0, mago = -1; bool sucio = false, listo = false; uint32_t vistaVersion = 0; float vistoTono = 0; juce::Point<int> puesto;
};
