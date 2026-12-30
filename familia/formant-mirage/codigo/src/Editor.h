#pragma once
#include "Processor.h"
#include "MirageArt.h"

namespace mirage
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

enum class Icon { none, half, chevDown, prev, next, speaker, more, chain };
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

// Perilla: grande para Tono y Formante, chica para las demas
class Dial : public juce::Slider
{
public:
    Dial (MirageProcessor&, Fonts&, int param, float size); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); } else Slider::mouseDown (e); } double snapValue (double v, DragMode) override; void modifierKeysChanged (const juce::ModifierKeys& m) override { fine = m.isShiftDown() || m.isCommandDown(); }
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); repaint(); } void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); repaint(); }
    std::function<void (juce::Point<int>)> onRight; bool waiting = false, faded = false; double ccUntil = 0; juce::String extra; const int param; const float D;
private:
    bool fine = false; MirageProcessor& proc; Fonts& fonts; juce::AudioProcessorValueTreeState::SliderAttachment attach;
};

// La pantalla tambien se toca: arriba y abajo es el tono, a los lados el formante
class Screen : public juce::Component
{
public:
    static constexpr int W = (int) (MirageArt::CW * MirageArt::C), H = (int) (MirageArt::CH * MirageArt::C); explicit Screen (MirageProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor); }
    void paint (juce::Graphics&) override; void tick (double now); void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.setParam (Pitch, 0); proc.setParam (Formant, 0); }
private:
    void rect (juce::Image::BitmapData&, float x, float y, float w, float h, juce::Colour, float a) const; void hold (bool); MirageProcessor& proc; MirageArt art; MirageArt::Look look; juce::Image back, frame; float scale = 0, p0 = 0, f0 = 0, tune = 0; double last = 0, drawn = 0; bool dragging = false;
};

// Interruptor de tres posiciones: un riel hundido y una tapa que se desliza. La posicion elegida muestra su ajuste
class Modes : public juce::Component
{
public:
    Modes (MirageProcessor& p, Fonts& f) : proc (p), fonts (f) { slide = proc.getParam (Mode); } void paint (juce::Graphics&) override; void tick(); void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent& e) override { const int h = at (e.position.x); if (h != hover) { hover = h; repaint(); } } void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); } std::function<void (int)> onOptions; std::function<void()> onRight;
private:
    int at (float x) const { return juce::jlimit (0, 2, (int) (x / (float) getWidth() * 3)); } MirageProcessor& proc; Fonts& fonts; int hover = -1; float slide = 0; juce::String key;
};

class VolumeBar : public juce::Component
{
public:
    VolumeBar (MirageProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.setParam (Volume, 0.7f); } void tick(); std::function<void()> onRight; bool waiting = false;
private:
    float len() const { return (float) getWidth() - 30; } MirageProcessor& proc; float meter = 0, shown = -1; bool dragging = false; double hot = 0;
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
} // namespace mirage

class MirageEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MirageEditor (MirageProcessor&); ~MirageEditor() override; void paint (juce::Graphics& g) override { g.fillAll (mirage::th.body2); } void resized() override; void timerCallback() override;
    // usados tambien por las pruebas
    static constexpr int W = 320, H = 480, kAbre = 280; void stopTimerForFilm() { stopTimer(); } juce::Point<float> dialPoint (int d) const { auto& q = *dials[(size_t) d]; return q.getPosition().toFloat() + juce::Point<float> ((float) q.getWidth() / 2, 20 + q.D / 2); } juce::Point<float> at (const juce::Component& c) const { return c.getBounds().toFloat().getCentre(); } juce::Point<float> modePoint (int i) const { return modes.getPosition().toFloat() + juce::Point<float> (((float) i + 0.5f) * (float) modes.getWidth() / 3, 16); } mirage::Screen& screenForTests() { return screen; }
    void setTheme (bool light, bool save); void openMode (int); void openKnobMenu (int param, juce::Point<float>); void startWizard(); mirage::Pop pop; mirage::Btn midi, theme, link;
private:
    struct Content : juce::Component { MirageEditor& e; explicit Content (MirageEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.paintContent (g); } void mouseDown (const juce::MouseEvent& q) override { if (q.position.y < 48 && q.position.x < 205 && e.proc.inherited()) { e.proc.dropInherited(); e.message ("Listo, quitados"); } } };
    void paintContent (juce::Graphics&); void message (juce::String); void midiMenu(); void learn (int); void saveWindow();
    MirageProcessor& proc; mirage::Fonts fonts; mirage::Look look; Content content { *this }; mirage::Screen screen; mirage::Modes modes; mirage::VolumeBar volume; std::vector<std::unique_ptr<mirage::Dial>> dials; juce::String note; double noteUntil = 0, dirtyAt = 0; int wizard = -1, seenMidi = 0; bool dirty = false, ready = false, legacy = false;
};
