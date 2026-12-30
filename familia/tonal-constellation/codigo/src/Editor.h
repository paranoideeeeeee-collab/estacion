#pragma once
#include "Processor.h"

namespace tonal
{
struct Theme { bool light = false; int accent = 0; juce::Colour body1, body2, fg, dim, line, k1, k2, kEdge, kShadow, tray, on1, on2, off, menu, frame, acc, keyA, keyB; void apply (bool lightOn, int accentIndex); };
extern double (*testClock)(); extern Theme th;
struct Fonts { Fonts(); juce::Font at (int weight, float px, float spacing = 0) const; juce::Typeface::Ptr face[3]; };
struct Look : juce::LookAndFeel_V4 { void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override; };
enum class Icon { none, half, chevDown, prev, next, speaker, mic, arrow, pencil, cut, join, undo, redo, minus, plus, pixels, curve, magnet };
juce::Path iconPath (Icon);
void put (juce::Graphics&, const juce::Font&, juce::Colour, const juce::String&, juce::Rectangle<float>, juce::Justification = juce::Justification::centred);
void outline (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float w = 1, float rad = 6); void drawIcon (juce::Graphics&, Icon, juce::Point<float> centre, float size, juce::Colour, float w = 1.7f); double ahora(); juce::Colour hex (juce::uint32);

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
// Pestana con su propio interruptor
class Tab : public juce::Component
{
public:
    Tab (TonalProcessor& p, Fonts& f, juce::String t, int param) : proc (p), fonts (f), text (std::move (t)), prm (param) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); } else if (e.position.x > (float) getWidth() - 44) { proc.setParam (prm, proc.isOn (prm) ? 0.0f : 1.0f); tick(); } else if (onSelect) onSelect(); } void tick() { const float v = proc.isOn (prm) ? 1.0f : 0.0f; if (v != shown) { shown = v; repaint(); } } bool selected = false; std::function<void()> onSelect, onRight;
private:
    TonalProcessor& proc; Fonts& fonts; juce::String text; int prm; float shown = -1;
};
// Perilla. Con parametro del plugin, o suelta (param < 0) para lo de cada nota
class Dial : public juce::Slider
{
public:
    Dial (TonalProcessor&, Fonts&, int param, float size); Dial (Fonts&, juce::String name, float lo, float hi, float def, float size); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); } else if (! faded) Slider::mouseDown (e); } void mouseDrag (const juce::MouseEvent& e) override { if (! faded) Slider::mouseDrag (e); } void mouseDoubleClick (const juce::MouseEvent& e) override { if (! faded) Slider::mouseDoubleClick (e); } double snapValue (double v, DragMode) override; void modifierKeysChanged (const juce::ModifierKeys& m) override { fine = m.isShiftDown() || m.isCommandDown(); }
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); repaint(); } void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); repaint(); } std::function<void (juce::Point<int>)> onRight; std::function<juce::String (double)> show; bool waiting = false, faded = false; double ccUntil = 0, zero = 0, stepTo = 0; const int param; const float D;
private:
    void init(); bool fine = false; TonalProcessor* proc = nullptr; Fonts& fonts; juce::String label; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};
class VolumeBar : public juce::Component
{
public:
    VolumeBar (TonalProcessor& p) : proc (p) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.setParam (Volume, 0.7f); } void tick(); std::function<void()> onRight; bool waiting = false;
private:
    float len() const { return (float) getWidth() - 28; } TonalProcessor& proc; float meter = 0, shown = -1; bool dragging = false; double hot = 0;
};
class Bar : public juce::Component                                                 // deslizador con nombre
{
public:
    Bar (Fonts& f, juce::String n, float v) : value (v), fonts (f), name (std::move (n)) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); } void mouseDrag (const juce::MouseEvent& e) override { value = juce::jlimit (0.0f, 1.0f, (e.position.x - 58) / ((float) getWidth() - 64)); repaint(); } void mouseUp (const juce::MouseEvent&) override { if (onDone) onDone(); } float value; std::function<void()> onDone;
private:
    Fonts& fonts; juce::String name;
};
class Keys : public juce::Component                                                // que notas valen
{
public:
    Keys (TonalProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { if (const int k = at (e.position); k >= 0) { proc.toggleNote (k); repaint(); } } void mouseMove (const juce::MouseEvent& e) override { const int k = at (e.position); if (k != over) { over = k; repaint(); } } void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); } void tick (int sounding) { const auto m = proc.mask.load(); if (m != shown || sounding != now) { shown = m; now = sounding; repaint(); } }
private:
    int at (juce::Point<float>) const; TonalProcessor& proc; Fonts& fonts; uint32_t shown = 0; int now = -1, over = -1;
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
    void paint (juce::Graphics&, juce::Point<float> at); static void glass (juce::Graphics&, juce::Rectangle<float>, float cell); const int W, H; const float C; std::vector<float> V, G;
private:
    juce::Image back, frame; float scale = 0;
};
void lcdFrame (juce::Graphics&, juce::Rectangle<float> outer);
float hash01 (int a, int b);

// Menu Auto: cada nota que cantas es una estrella y la melodia dibuja la constelacion
class Sky : public juce::Component
{
public:
    static constexpr int CW = 157, CH = 86; Sky (TonalProcessor& p, Fonts& f) : proc (p), fonts (f) {} void paint (juce::Graphics&) override; void tick (double now); juce::String heard, sung; int soundingNote = -1;
private:
    struct Step { float in = 0, out = 0, level = 0; int note = -1; bool first = false; }; TonalProcessor& proc; Fonts& fonts; Lcd lcd { CW, CH, 4 }; std::vector<Step> past = std::vector<Step> ((size_t) CW); double last = 0, carry = 0, quiet = 9; float centre = 57, rows = 4, level = 0; int before = -1;
};

// Menu Manual: el editor de notas, en vista de cuadritos o fina
class NoteView : public juce::Component
{
public:
    enum Tool { Move, Draw, Cut, Join }; NoteView (TonalProcessor& p, Fonts& f) : proc (p), fonts (f) { setWantsKeyboardFocus (false); }
    static constexpr int CW = 210, CH = 120, SP = 5, SH = 9, TX = 16, GX = 46, GY = 24; static constexpr float C = 3; Tool tool = Move; int magnet = 0; bool fine = false; std::vector<int> chosen; std::function<void (juce::Point<float>, int)> onNoteMenu; std::function<void()> onChange;
    void paint (juce::Graphics&) override; void tick (double now); void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hoverX = -1; repaint(); } void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void zoomTime (float factor); void fit(); void refresh(); const std::vector<Note>& all() const { return notes; } Note* one (int id) { for (auto& n : notes) if (n.id == id) return &n; return nullptr; } bool isChosen (int id) const { return std::find (chosen.begin(), chosen.end(), id) != chosen.end(); } bool offKey (const Note&) const; juce::Point<float> spot (const Note&) const; float laneHeight() const { return (float) K * C; }
private:
    struct Curve { int64_t a = 0, b = 0; uint64_t data = 0; Take::Shape shape; }; const Curve& curve (const Note&); float target (const Note&, double frame); float drawn (const Note&, double frame, bool raw); double frameAt (float x) const { return (t0 + ((double) x - TX) * spc) / kHop; } float xOf (double sec) const { return (float) (TX + (sec - t0) / spc); } float yOf (float m) const { return (128 - m) * (float) K + (float) K * 0.5f - 0.5f - (float) top; } float pitchAt (float y) const { return 128 - (y + 0.5f + (float) top - (float) K * 0.5f) / (float) K; } float loud (int64_t f) const { return f >= 0 && f < (int64_t) frames.size() ? std::min (1.0f, frames[(size_t) f].rms / peak) : 0.0f; }
    juce::Point<float> cell (juce::Point<float> p) const { return { (p.x - GX) / C, (p.y - GY) / C }; } Note* hit (juce::Point<float> cell); void pixels(); void vectors (juce::Graphics&); void clampView(); std::vector<float> slots() const; bool outside (bool up) const; void drawTo (juce::Point<float> cell); void commit (bool done);
    TonalProcessor& proc; Fonts& fonts; Lcd lcd { CW, CH + SP + SH + 1, C }; std::vector<Note> notes; std::vector<Frame> frames; std::map<int, Curve> curves; uint64_t seen = 0, data = 0; double t0 = 0, spc = 0.0168, total = 8, play = -1, shownPlay = -2; int K = 7, top = 400; float peak = 0.1f, hoverX = -1, hoverY = 0; bool placed = false, handZoom = false, wasPlaying = false;
    enum Drag { None, Notes, Box, Line, Map, Pan } drag = None; std::vector<std::pair<int, float>> from; int grabbed = 0; juce::Point<float> down, now, lastDraw; float lastDest = -999; bool undoSaved = false; uint32_t shownMask = 0; int blink = 0;
};
} // namespace tonal

class TonalEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TonalEditor (TonalProcessor&); ~TonalEditor() override; void paint (juce::Graphics& g) override { g.fillAll (tonal::th.body2); } void resized() override; void timerCallback() override;
    // usados tambien por las pruebas
    static constexpr int W = 740, H = 760, kAbre = 510; void stopTimerForFilm() { stopTimer(); } juce::Point<float> at (const juce::Component& c) const { return c.getBounds().toFloat().getCentre(); } void setTheme (bool light, bool save); void openPresets(); void openKey (juce::Rectangle<float> under); void openKnobMenu (int param, juce::Point<float>); void openMagnet(); void openVoice(); void startWizard(); void showMenu (int); void noteMenu (juce::Point<float>, int); int menu() const { return which; }
    tonal::Pop pop; tonal::Tab tabAuto, tabManual; tonal::Btn prev, next, preset, midi, theme, key, detect, notesMidi, voice, live, better, move, draw, cut, join, undo, redo, original, less, more, view, magnet, key2, tune; tonal::Sky sky; tonal::NoteView notes; std::vector<std::unique_ptr<tonal::Dial>> dials, noteDials; tonal::Bar allCentre, allDrift;
private:
    struct Content : juce::Component { TonalEditor& e; explicit Content (TonalEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.paintContent (g); } }; void paintContent (juce::Graphics&); void message (juce::String); void midiMenu(); void learn (int); juce::Array<juce::File> userPresets() const; void stepPreset (int); void saveWindow(); void syncNote(); void applyNote (int dial, double v); void saveView();
    TonalProcessor& proc; tonal::Fonts fonts; tonal::Look look; Content content { *this }; tonal::VolumeBar volume; tonal::Keys keys; std::unique_ptr<juce::FileChooser> chooser; juce::String note, bigNote, bigShift, info; double noteUntil = 0, dirtyAt = 0; int wizard = -1, seenMidi = 0, group = 0, scroll = 0, which = 0; bool dirty = false, ready = false, syncing = false, undoForDial = false;
};
