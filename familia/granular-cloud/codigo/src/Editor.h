#pragma once
#include "Processor.h"
#include "CloudArt.h"

namespace cloud
{
struct Theme
{
    bool light = false; int accent = 0;
    juce::Colour body1, body2, fg, dim, line, k1, k2, kEdge, kShadow, tray, on1, on2, off, keyShadow, menu, frame, acc, keyA, keyB;
    void apply (bool lightOn, int accentIndex);
};
extern Theme th;                                                                   // tema activo

struct Fonts
{
    Fonts(); juce::Font at (int weight, float px, float spacing = 0) const;
    juce::Typeface::Ptr face[3];
};
struct Look : juce::LookAndFeel_V4 { void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override; };

enum class Icon { none, prev, next, dice, half, chevRight, chevLeft, chevDown, folder, melody, cuts, speaker };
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
    juce::String text; Icon icon; bool on = false, stacked = false, tail = false, muted = false, waiting = false; float led = -1;
    std::function<void()> onClick, onRight;
private:
    Fonts& fonts;
};

class Dial : public juce::Slider
{
public:
    Dial (CloudProcessor&, Fonts&, int param, bool big);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); } else Slider::mouseDown (e); }
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); repaint(); }
    void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); repaint(); }
    std::function<void (juce::Point<int>)> onRight; bool waiting = false; double ccUntil = 0; const int param; const bool big;
private:
    CloudProcessor& proc; Fonts& fonts; juce::AudioProcessorValueTreeState::SliderAttachment attach;
};

class Lcd : public juce::Component
{
public:
    Lcd (CloudProcessor&, Fonts&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    void tick (double now);
    bool dropping = false;
private:
    static constexpr int C = 228, R = 106, kBars = 109; static constexpr float P = 3;
    void rect (juce::Image::BitmapData&, float x, float y, float w, float h, juce::Colour, float a) const;
    void zone (float& lo, float& hi) const;                                        // parte del sample que suena, 0..1
    static float xOf (float p) { return 18 + p * 648; }
    CloudProcessor& proc; Fonts& fonts; CloudArt art; CloudArt::State st;
    juce::Image back, frame; float scale = 0;
    struct Drop { float x0, x1, life, speed; }; std::vector<Drop> drops; struct Glow { float x, y, r, life, dur, a; bool bolt; }; public: double lastBolt = 0; private: void thunder (float x, float y, float power, double t); std::vector<Glow> glows; std::vector<CloudArt::Flash> flashes;
    std::array<float, kBars> bars {}, lit {}; int version = -1, head = 0; bool taking = false; uint32_t seen = 0; double last = 0; int grab = 0; float grabOff = 0, startY = 0, startSpray = 0;
};

class Keys : public juce::Component
{
public:
    explicit Keys (CloudProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { play (noteAt (e.position)); } void mouseDrag (const juce::MouseEvent& e) override { play (noteAt (e.position)); } void mouseUp (const juce::MouseEvent&) override { play (-1); }
    void tick();
private:
    static constexpr int lo = 36, count = 37; static constexpr float pd = 7, gap = 2.4f, bw = 12.6f, bh = 45;
    static bool black (int i) { const int c = i % 12; return c == 1 || c == 3 || c == 6 || c == 8 || c == 10; }
    juce::Rectangle<float> area (int i) const; int noteAt (juce::Point<float>) const; void play (int);
    CloudProcessor& proc; int held = -1; std::array<bool, count> lit {}, good {};
};

class VolumeBar : public juce::Component
{
public:
    VolumeBar (CloudProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.setParam (Volume, specs()[Volume].def); }
    void tick(); std::function<void()> onRight; bool waiting = false;
private:
    CloudProcessor& proc; float meter = 0; bool dragging = false; double hot = 0;
};

// Renglon de texto que se puede pulsar o arrastrar
class Tag : public juce::Component
{
public:
    std::function<void (juce::Graphics&, bool)> draw; std::function<void()> onClick, onRight, onDrag;
    void paint (juce::Graphics& g) override { if (draw) draw (g, isMouseOver()); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { dragged = false; if (e.mods.isPopupMenu() && onRight) { dragged = true; onRight(); } }
    void mouseDrag (const juce::MouseEvent& e) override { if (! dragged && onDrag && e.getDistanceFromDragStart() > 5) { dragged = true; onDrag(); } }
    void mouseUp (const juce::MouseEvent&) override { if (! dragged && onClick && isMouseOver()) onClick(); }
private:
    bool dragged = false;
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
} // namespace cloud

class CloudEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit CloudEditor (CloudProcessor&);
    ~CloudEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (cloud::th.body2); }
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void fileDragEnter (const juce::StringArray&, int, int) override { lcd.dropping = true; }
    void fileDragExit (const juce::StringArray&) override { lcd.dropping = false; }
    void filesDropped (const juce::StringArray&, int, int) override;
    bool keyStateChanged (bool) override;
    void timerCallback() override;
    // usados tambien por las pruebas
    void setPro (bool); void setTheme (bool light, bool save); void openPresets(); void openScale(); void openKnobMenu (int param, juce::Point<float>); void startWizard();
    cloud::Pop pop; cloud::Lcd lcd; cloud::Tag file, rec;

private:
    static constexpr int W1 = 760, W2 = 1100, H = 722, kAbre = 560; int ancho = 0; bool cambio = false;
    struct Content : juce::Component { CloudEditor& e; explicit Content (CloudEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.paintContent (g); } };
    void paintContent (juce::Graphics&); int baseWidth() const { return proc.proOpen ? W2 : W1; } void fitWindow();
    void message (juce::String); void finishTake(); void load (const juce::File&); void chooseSample(); void sampleMenu(); void midiMenu(); void learn (int); void stepPreset (int); juce::Array<juce::File> userPresets() const; void layoutInfo();

    CloudProcessor& proc; cloud::Fonts fonts; cloud::Look look; Content content { *this };
    cloud::Btn prev, next, preset, dice, midi, theme, pro, melody, cuts, scale, hold;
    cloud::VolumeBar volume; cloud::Keys keys;
    std::vector<std::unique_ptr<cloud::Dial>> dials;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String note; double noteUntil = 0, recSince = 0; int wizard = -1, seenMidi = 0, shownSample = -1, shownBpm = 0, shownRec = -1, group = 0, scroll = 0; double lastZoom = 1; bool pcKeys[17] {};
};
