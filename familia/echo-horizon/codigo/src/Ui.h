#pragma once
#include "Processor.h"

namespace eco
{
struct Theme { bool light = false; int accent = 0; juce::Colour body1, body2, fg, dim, line, k1, k2, kEdge, kShadow, tray, on1, on2, off, menu, frame, acc, keyA, keyB; void apply (bool lightOn, int accentIndex); };
extern double (*testClock)(); extern Theme th;
struct Fonts { Fonts(); juce::Font at (int weight, float px, float spacing = 0) const; juce::Typeface::Ptr face[3]; };
struct Look : juce::LookAndFeel_V4 { void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override; };
enum class Icon { none, half, chevDown, prev, next, speaker };
juce::Path iconPath (Icon);
void put (juce::Graphics&, const juce::Font&, juce::Colour, const juce::String&, juce::Rectangle<float>, juce::Justification = juce::Justification::centred);
void outline (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float w = 1, float rad = 6); void drawIcon (juce::Graphics&, Icon, juce::Point<float> centre, float size, juce::Colour, float w = 1.7f); double ahora(); juce::Colour hex (juce::uint32); juce::Colour colorDe (int acento, bool claro);

class Btn : public juce::Component
{
public:
    Btn (Fonts& f, juce::String t, Icon i = Icon::none) : text (std::move (t)), icon (i), fonts (f) {}
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); } else if (onClick && ! faded) onClick(); } void mouseUp (const juce::MouseEvent&) override { if (onUp) onUp(); }
    template <class T> void set (T& field, T v) { if (field != v) { field = v; repaint(); } }
    juce::String text; Icon icon; bool on = false, tail = false, lead = false, solid = false, faded = false, quiet = false; float led = -1; std::function<void()> onClick, onRight, onUp;
private:
    Fonts& fonts;
};
// Perilla: se apunta al parametro que toque (cambia con el sonido elegido)
class Dial : public juce::Slider
{
public:
    Dial (Fonts& f, juce::String nombre, int dest, float size); void apunta (juce::RangedAudioParameter*, double centro, double paso); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); } else if (! faded) Slider::mouseDown (e); } void mouseDrag (const juce::MouseEvent& e) override { if (! faded) Slider::mouseDrag (e); } void mouseDoubleClick (const juce::MouseEvent& e) override { if (! faded) Slider::mouseDoubleClick (e); } double snapValue (double v, DragMode) override; void modifierKeysChanged (const juce::ModifierKeys& m) override { fine = m.isShiftDown() || m.isCommandDown(); }
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); repaint(); } void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); repaint(); } std::function<void (juce::Point<int>)> onRight; std::function<juce::String (double)> show; std::function<int()> cual; bool waiting = false, faded = false; float baja = 0; double ccUntil = 0, zero = 0, stepTo = 0; const int destino; const float D;
private:
    bool fine = false; Fonts& fonts; juce::String label; std::unique_ptr<juce::SliderParameterAttachment> attach;
};
class VolumeBar : public juce::Component
{
public:
    VolumeBar (EchoProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.pon (Volumen, 0.7f); } void tick(); std::function<void()> onRight; bool waiting = false;
private:
    float len() const { return (float) getWidth() - 28; } EchoProcessor& proc; float meter = 0, shown = -1; bool dragging = false; double hot = 0;
};
// Sidechain: interruptor a la izquierda, y el resto abre su menu
class Interruptor : public juce::Component
{
public:
    Interruptor (Fonts& f) : fonts (f) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); } else if (e.position.x < 44) { if (onCambia) onCambia(); } else if (onMenu) onMenu(); } template <class T> void set (T& c, T v) { if (c != v) { c = v; repaint(); } } juce::String text; bool on = false; std::function<void()> onCambia, onMenu, onRight;
private:
    Fonts& fonts;
};
// Florecer: solo mientras lo tienes apretado
class Aprieta : public juce::Component
{
public:
    Aprieta (Fonts& f, juce::String t) : fonts (f), text (std::move (t)) {} void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } mio = true; if (onAprieta) onAprieta (true); } void mouseUp (const juce::MouseEvent&) override { if (mio && onAprieta) onAprieta (false); mio = false; } void tick (bool puesto, double t) { const float m = puesto ? 1.0f : 0.0f, k = brillo + (m - brillo) * 0.22f; const float q = std::abs (m - k) < 0.01f ? m : k; if (q != brillo || q > 0) { brillo = q; fase = (float) t; repaint(); } } std::function<void (bool)> onAprieta; std::function<void()> onRight; float brillo = 0;
private:
    Fonts& fonts; juce::String text; float fase = 0; bool mio = false;
};
class Pop : public juce::Component                                                 // menu flotante hecho de piezas
{
public:
    enum Kind { Row, Cat, Preset, Chip, Swatch, Label, Line }; struct Item { Kind kind; juce::Rectangle<float> r; juce::String a, b; int id = -1; bool on = false, dim = false; juce::Colour c {}; }; explicit Pop (Fonts& f) : fonts (f) { setVisible (false); }
    void show (juce::Rectangle<float> panel, std::function<void (Pop&)> builder, std::function<void (int)> onPick, bool stay); void list (juce::Point<float> at, const std::vector<std::pair<juce::String, bool>>& rows, std::function<void (int)> onPick, float width = 0); void refresh() { items.clear(); if (build) build (*this); repaint(); } void close() { setVisible (false); }
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (onWheel) { onWheel (w.deltaY > 0 ? -1 : 1); refresh(); } } std::vector<Item> items; juce::Rectangle<float> box; std::function<void (int)> onWheel;
private:
    Fonts& fonts; std::function<void (Pop&)> build; std::function<void (int)> pick; bool sticky = false; int hover = -1;
};

// Cristal de cuadritos: guarda cuanto mide cada cuadro y lo pinta con una tinta oscura (V) y una gris (G)
class Lcd
{
public:
    Lcd (int w, int h, float cell) : W (w), H (h), C (cell), V ((size_t) (w * h), 0.0f), G ((size_t) (w * h), 0.0f) {} void clear() { std::fill (V.begin(), V.end(), 0.0f); std::fill (G.begin(), G.end(), 0.0f); } bool in (int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; } float& v (int x, int y) { return V[(size_t) (y * W + x)]; } float& g (int x, int y) { return G[(size_t) (y * W + x)]; }
    void ink (int x, int y, float a) { if (in (x, y)) v (x, y) = std::max (v (x, y), a); } void grey (int x, int y, float a) { if (in (x, y)) g (x, y) = std::max (g (x, y), a); } void star (float x, float y, float size, bool inGrey = false); void line (float x0, float y0, float x1, float y1, float a, int step, int margin);
    void paint (juce::Graphics&, juce::Point<float> at); static void glass (juce::Graphics&, juce::Rectangle<float>, float cell); int W, H; const float C; void ancho (int w) { if (w != W) { W = w; V.assign ((size_t) (W * H), 0.0f); G = V; scale = 0; } } std::vector<float> V, G;
private:
    juce::Image back, frame; float scale = 0;
};
void lcdFrame (juce::Graphics&, juce::Rectangle<float> outer);
float hash01 (int a, int b);

} // namespace eco
