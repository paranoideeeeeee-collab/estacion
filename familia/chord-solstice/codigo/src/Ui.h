#pragma once
#include "Processor.h"

namespace csl
{
struct Theme { bool light = false; int accent = 0; juce::Colour body1, body2, fg, dim, line, k1, k2, kEdge, kShadow, tray, on1, on2, off, menu, frame, acc, keyA, keyB; void apply (bool lightOn, int accentIndex); };
extern double (*testClock)(); extern Theme th;
struct Fonts { Fonts(); juce::Font at (int weight, float px, float spacing = 0) const; juce::Typeface::Ptr face[3]; };
struct Look : juce::LookAndFeel_V4 { void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override; };
enum class Icon { none, half, chevDown, prev, next, speaker, undo, dado, menos, mas, saca };
juce::Path iconPath (Icon);
void put (juce::Graphics&, const juce::Font&, juce::Colour, const juce::String&, juce::Rectangle<float>, juce::Justification = juce::Justification::centred);
float ancho (const juce::Font&, const juce::String&); void outline (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float w = 1, float rad = 6); void drawIcon (juce::Graphics&, Icon, juce::Point<float> centre, float size, juce::Colour, float w = 1.7f); double ahora(); juce::Colour hex (juce::uint32); juce::Colour colorDe (int acento, bool claro);

class Btn : public juce::Component
{
public:
    void mouseDrag (const juce::MouseEvent& e) override { if (onDrag && ! jalado && ! faded && e.getDistanceFromDragStart() > 5) { jalado = true; onDrag(); } } std::function<void()> onDrag; bool jalado = false;
    Btn (Fonts& f, juce::String t, Icon i = Icon::none) : text (std::move (t)), icon (i), fonts (f) {}
    void paint (juce::Graphics&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); } else if (onClick && ! faded) onClick(); } void mouseUp (const juce::MouseEvent&) override { if (onUp && ! jalado) onUp(); jalado = false; }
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
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); repaint(); } void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); repaint(); } std::function<void (juce::Point<int>)> onRight; std::function<juce::String (double)> show; std::function<int()> cual; bool waiting = false, faded = false; float baja = 0; double ccUntil = 0, zero = 0, stepTo = 0; int destino; const float D; void llama (const juce::String& t) { if (label != t) { label = t; repaint(); } }
private:
    bool fine = false; Fonts& fonts; juce::String label; std::unique_ptr<juce::SliderParameterAttachment> attach;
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

void vidrio (juce::Graphics&, juce::Rectangle<float>); void cellRect (juce::Image::BitmapData&, float x, float y, float w, float h, juce::Colour, float a);
void lcdFrame (juce::Graphics&, juce::Rectangle<float> outer); void sombraArriba (juce::Graphics&, juce::Rectangle<float>);

} // namespace csl
