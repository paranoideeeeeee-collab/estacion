#pragma once
#include "Processor.h"

namespace bdt
{
struct Theme { bool light = false; int accent = 0; juce::Colour body1, body2, fg, dim, line, k1, k2, kEdge, kShadow, tray, on1, on2, off, menu, frame, acc, keyA, keyB; void apply (bool lightOn, int accentIndex); };
extern double (*testClock)(); extern Theme th;
struct Fonts { Fonts(); juce::Font at (int weight, float px, float spacing = 0) const; juce::Typeface::Ptr face[3]; };
struct Look : juce::LookAndFeel_V4 { void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override; };
enum class Icon { none, half, chevDown, prev, next, speaker, undo, alto, cuadro, chico };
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
class Pop : public juce::Component                                                 // menu flotante hecho de piezas
{
public:
    enum Kind { Row, Cat, Preset, Chip, Swatch, Label, Line }; struct Item { Kind kind; juce::Rectangle<float> r; juce::String a, b; int id = -1; bool on = false, dim = false; juce::Colour c {}; }; explicit Pop (Fonts& f) : fonts (f) { setVisible (false); }
    void show (juce::Rectangle<float> panel, std::function<void (Pop&)> builder, std::function<void (int)> onPick, bool stay); void list (juce::Point<float> at, const std::vector<std::pair<juce::String, bool>>& rows, std::function<void (int)> onPick, float width = 0); void refresh() { items.clear(); if (build) build (*this); repaint(); } void close() { setVisible (false); }
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (onWheel) { onWheel (w.deltaY > 0 ? -1 : 1); refresh(); } } std::vector<Item> items; juce::Rectangle<float> box; std::function<void (int)> onWheel;
private:
    Fonts& fonts; std::function<void (Pop&)> build; std::function<void (int)> pick; bool sticky = false; int hover = -1;
};

void lcdFrame (juce::Graphics&, juce::Rectangle<float> outer); void sombraArriba (juce::Graphics&, juce::Rectangle<float>);
void vidrio (juce::Graphics&, juce::Rectangle<float>); void cellRect (juce::Image::BitmapData&, float x, float y, float w, float h, juce::Colour, float a); juce::String upper (juce::String);

} // namespace bdt
