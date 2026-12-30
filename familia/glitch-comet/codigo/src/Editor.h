#pragma once
#include "Processor.h"
#include "CometArt.h"

namespace comet
{
struct Theme
{
    bool light = false; int accent = 0;
    juce::Colour body1, body2, fg, dim, line, k1, k2, kEdge, kShadow, tray, on1, on2, off, keyShadow, menu, frame, acc, keyA, keyB;
    void apply (bool lightOn, int accentIndex);
};
extern double (*testClock)();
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
    juce::String text; Icon icon; bool on = false, stacked = false, tail = false, muted = false, waiting = false, lead = false; float led = -1;
    std::function<void()> onClick, onRight;
private:
    Fonts& fonts;
};

// Perilla que puede cambiar de dueno: apunta al efecto elegido
class Dial : public juce::Component
{
public:
    Dial (CometProcessor& p, Fonts& f) : proc (p), fonts (f) {}
    void aim (int f, int k); void tick (double now); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void reset(); void mouseDoubleClick (const juce::MouseEvent&) override { reset(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
    std::function<void (juce::Point<int>)> onRight; int fx = -1, slot = 0; double ccUntil = 0; bool waiting = false; int param() const { return fx < 0 ? -1 : paramFor (fx, slot); } int focusIndex() const { for (int i = 0; i < 8; ++i) if (focusSlots[i] == slot) return i; return -1; }
private:
    CometProcessor& proc; Fonts& fonts; float shown = -1, start = 0, lastY = 0; juce::String text; bool dragging = false;
};

// La pantalla es el secuenciador: 12 carriles de cuadritos y el cometa que los recorre
class Screen : public juce::Component
{
public:
    static constexpr int W = 448, H = 240, Row = 20;
    explicit Screen (CometProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override; void tick (double now); void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hoverRow = -1; }
    std::function<void (int)> onPick; juce::Point<float> cellPoint (int fx, float step) const; int rowOf (int fx) const { for (int r = 0; r < kFx; ++r) if (proc.program.order[(size_t) r] == fx) return r; return 0; }
private:
    void rect (juce::Image::BitmapData&, float x, float y, float w, float h, juce::Colour, float a) const; int laneAt (float y) const { return proc.program.order[(size_t) juce::jlimit (0, kFx - 1, (int) (y / Row))]; } int stepAt (float x) const { const int n = proc.scene().steps(); return juce::jlimit (0, n - 1, (int) (x / W * (float) n)); }
    CometProcessor& proc; CometArt art; juce::Image back, frame; float scale = 0, level = 0, broken = 0, hx = 0, hy = 30, pos = 0; double last = 0, time = 0; int bits = 0, chase = 0, hoverRow = -1, hoverStep = 0; std::vector<float> tex;
    enum class Grab { none, grow, move, edge, wipe } grab = Grab::none; int gFx = 0, gStep = 0, gLen = 1, gOff = 0; bool moved = false;
};

// Nombres de los carriles (izquierda) y su mezcla y solo (derecha)
class Lanes : public juce::Component
{
public:
    Lanes (CometProcessor& p, Fonts& f, bool right) : proc (p), fonts (f), mixer (right) {}
    void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent& e) override { const int r = (int) e.position.y / Screen::Row; if (r != hover) { hover = r; repaint(); } } void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    std::function<void (int)> onPick; std::function<void (int, juce::Point<float>)> onMenu;
private:
    CometProcessor& proc; Fonts& fonts; const bool mixer; int hover = -1, from = -1, drag = 0; float dy = 0; bool moving = false; std::array<float, kFx> glow {}; juce::String key;
};

class Bars : public juce::Component                                                 // el dibujo de Cortar
{
public:
    Bars (CometProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { proc.remember(); mouseDrag (e); } void mouseDrag (const juce::MouseEvent&) override;
private:
    CometProcessor& proc; Fonts& fonts;
};

class VolumeBar : public juce::Component
{
public:
    VolumeBar (CometProcessor& p, Fonts& f, int prm) : param (prm), proc (p), fonts (f) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.setValue (param, param == gVolume ? 0.7f : 1.0f); }
    void tick(); std::function<void()> onRight; bool waiting = false; const int param;
private:
    float x0() const { return param == gVolume ? 22.0f : 58.0f; } float len() const { return (float) getWidth() - x0() - 8; } CometProcessor& proc; Fonts& fonts; float shown = -1, meter = 0; bool dragging = false; double hot = 0;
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
} // namespace comet

class CometEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CometEditor (CometProcessor&); ~CometEditor() override; void paint (juce::Graphics& g) override { g.fillAll (comet::th.body2); } void resized() override; void timerCallback() override;
    // usados tambien por las pruebas
    void stopTimerForFilm() { stopTimer(); } juce::Point<float> cellPoint (int fx, float step) const { return screen.getPosition().toFloat() + screen.cellPoint (fx, step); } juce::Point<float> dialPoint (int slot) const { for (auto& d : dials) if (d->isVisible() && d->slot == slot) return d->getPosition().toFloat() + juce::Point<float> ((float) d->getWidth() / 2, 42); return {}; } juce::Point<float> namePoint (int fx) const { return { 330, 80 + 20.0f * (float) screen.rowOf (fx) }; } juce::Point<float> at (const juce::Component& c) const { return c.getBounds().toFloat().getCentre(); }
    void select (int fx); void setTheme (bool light, bool save); void openPresets(); void openMore(); void openScale(); void openRhythm(); void openChoice (int slot); void openLane (int fx, juce::Point<float>); void openKnobMenu (int target, int focusTarget, juce::Point<float>, std::function<void()> init); void startWizard();
    comet::Screen& screenForTests() { return screen; }
    comet::Pop pop; comet::Btn slots[8], undo, redo, prev, next, preset, random, mutate, more, midi, theme, rhythm, key, timing, mode, filter, fxRandom, fxMutate;
private:
    static constexpr int W = 1240, H = 384, kAbre = 980; struct Content : juce::Component { CometEditor& e; explicit Content (CometEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.paintContent (g); } };
    void paintContent (juce::Graphics&); void message (juce::String); void midiMenu(); void learn (int); juce::Array<juce::File> userPresets() const; void stepPreset (int); void saveWindow(); void layoutFx();
    CometProcessor& proc; comet::Fonts fonts; comet::Look look; Content content { *this }; comet::Screen screen; comet::Lanes names, mixer; comet::Bars bars; comet::VolumeBar volume, dry; std::vector<std::unique_ptr<comet::Dial>> dials; std::unique_ptr<juce::FileChooser> chooser;
    juce::String note; double noteUntil = 0, dirtyAt = 0; int wizard = -1, seenMidi = 0, group = 0, scroll = 0, shownFx = -1; bool dirty = false, ready = false;
};
