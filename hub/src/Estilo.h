// Los mismos acabados que los plugins: colores, letra, botones y menus.
#pragma once
#include "Nucleo.h"

namespace firmament
{
struct Theme
{
    bool light = false; int accent = 0;
    juce::Colour body1, body2, fg, dim, line, k1, k2, kEdge, kShadow, tray, on1, on2, off, keyShadow, menu, frame, acc, keyA, keyB;
    void apply (bool lightOn, int accentIndex);
};
extern double (*testClock)(); double ahora();
extern Theme th;                                                                   // tema activo

struct Fonts
{
    Fonts(); juce::Font at (int weight, float px, float spacing = 0) const;
    juce::Typeface::Ptr face[3];
};
struct Look : juce::LookAndFeel_V4 { void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override; };

enum class Icon { none, half, chevDown, prev, next, speaker, more, undo, redo };
juce::Path iconPath (Icon);

// Boton de contorno
class Btn : public juce::Component
{
public:
    Btn (Fonts& f, juce::String t, Icon i = Icon::none) : text (std::move (t)), icon (i), fonts (f) {}
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); } else if (onClick) onClick(); }
    template <class T> void set (T& field, T v) { if (field != v) { field = v; repaint(); } }
    juce::String text; Icon icon; bool on = false, stacked = false, tail = false, muted = false, waiting = false, lead = false, lleno = false; float led = -1, px = 0;
    std::function<void()> onClick, onRight;
private:
    Fonts& fonts;
};

// Menu flotante hecho de piezas
class Pop : public juce::Component
{
public:
    enum Kind { Row, Cat, Preset, Chip, Swatch, Label, Line };
    struct Item { Kind kind; juce::Rectangle<float> r; juce::String a, b; int id = -1; bool on = false, dim = false; juce::Colour c {}; };
    explicit Pop (Fonts& f) : fonts (f) { setVisible (false); }
    void show (juce::Rectangle<float> panel, std::function<void (Pop&)> builder, std::function<void (int)> onPick, bool stay);
    void list (juce::Point<float> at, const std::vector<std::pair<juce::String, bool>>& rows, std::function<void (int)> onPick, float width = 0);
    void refresh() { items.clear(); if (build) build (*this); repaint(); }
    void close() { setVisible (false); }
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (onWheel) { onWheel (w.deltaY > 0 ? -1 : 1); refresh(); } }
    std::vector<Item> items; juce::Rectangle<float> box; std::function<void (int)> onWheel;
private:
    Fonts& fonts; std::function<void (Pop&)> build; std::function<void (int)> pick; bool sticky = false; int hover = -1;
};
juce::Colour hex (juce::uint32); void put (juce::Graphics&, const juce::Font&, juce::Colour, const juce::String&, juce::Rectangle<float>, juce::Justification = juce::Justification::centred); void outline (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float w = 1, float rad = 6); void drawIcon (juce::Graphics&, Icon, juce::Point<float>, float size, juce::Colour, float w = 1.7f);
} // namespace firmament
