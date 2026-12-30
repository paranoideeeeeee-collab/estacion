#pragma once
#include "Processor.h"
#include "AuroraArt.h"

namespace aurora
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

enum class Icon { none, half, chevDown, prev, next, mic, speaker, ice, steps, spark, tall, square };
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

class Dial : public juce::Slider
{
public:
    Dial (AuroraProcessor&, Fonts&, int param);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); } else Slider::mouseDown (e); }
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); repaint(); }
    void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); repaint(); }
    std::function<void (juce::Point<int>)> onRight; bool waiting = false; double ccUntil = 0; const int param;
private:
    AuroraProcessor& proc; Fonts& fonts; juce::AudioProcessorValueTreeState::SliderAttachment attach;
};

class Lcd : public juce::Component
{
public:
    explicit Lcd (AuroraProcessor& p);
    void paint (juce::Graphics&) override;
    void tick (double now);
private:
    static constexpr int VW = 354, VH = 198; static constexpr float P = 3; int C = 0, R = 0; float floorY = 160;
    void rect (juce::Image::BitmapData&, float x, float y, float w, float h, juce::Colour, float a) const;
    AuroraProcessor& proc; AuroraArt art; std::vector<AuroraArt::Band> bands; std::array<float, 256> past {}; int head = 0;
    juce::Image back, frame; float scale = 0, energy = 0, time = 0, clock = 0, carry = 0; double last = 0;
};

class Keys : public juce::Component
{
public:
    explicit Keys (AuroraProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { play (noteAt (e.position)); } void mouseDrag (const juce::MouseEvent& e) override { play (noteAt (e.position)); } void mouseUp (const juce::MouseEvent&) override { play (-1); }
    void tick();
private:
    static constexpr float pd = 4, gap = 1.8f, bw = 11.5f, bh = 19; static constexpr int lo = 48, count = 25, whites = 15;
    static bool black (int i) { const int c = i % 12; return c == 1 || c == 3 || c == 6 || c == 8 || c == 10; }
    juce::Rectangle<float> area (int i) const; int noteAt (juce::Point<float>) const; void play (int);
    AuroraProcessor& proc; int held = -1; std::array<bool, 37> lit {};
};

class VolumeBar : public juce::Component
{
public:
    VolumeBar (AuroraProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.setParam (Volume, specs()[Volume].def); }
    void tick(); std::function<void()> onRight; bool waiting = false;
private:
    float len() const { return (float) getWidth() - 30; } AuroraProcessor& proc; float meter = 0; bool dragging = false; double hot = 0;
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
} // namespace aurora

class AuroraEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AuroraEditor (AuroraProcessor&);
    ~AuroraEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (aurora::th.body2); }
    void resized() override;
    bool keyStateChanged (bool) override;
    void timerCallback() override;
    // usados tambien por las pruebas
    void stopTimerForFilm() { stopTimer(); }
    void setTheme (bool light, bool save); void openEmpty(); void openKnobMenu (int param, juce::Point<float>); void startWizard();
    aurora::Pop pop; static constexpr int W = 320, H = 480, kAbre = 280;

private:
    bool dirty = false, ready = false; double dirtyAt = 0; void saveWindow();
    struct Content : juce::Component { AuroraEditor& e; explicit Content (AuroraEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.paintContent (g); } };
    void paintContent (juce::Graphics&); void message (juce::String); void midiMenu(); void learn (int);

    AuroraProcessor& proc; aurora::Fonts fonts; aurora::Look look; Content content { *this }; aurora::Lcd lcd;
    aurora::Btn midi, theme, ice, empty; aurora::VolumeBar volume; aurora::Keys keys;
    std::vector<std::unique_ptr<aurora::Dial>> dials;
    juce::String note; double noteUntil = 0; int wizard = -1, seenMidi = 0, shownEmpty = -1; bool pcKeys[17] {};
};
