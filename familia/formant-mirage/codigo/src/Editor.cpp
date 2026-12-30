#include "Editor.h"
#include "Marca.h"
#include "BinaryData.h"
using namespace mirage;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

static juce::String upper (juce::String t) { t = t.toUpperCase(); const char* a[][2] = { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" } }; for (auto& p : a) t = t.replace (U8 (p[0]), U8 (p[1])); return t; }
double (*mirage::testClock)() = nullptr;                                             // solo para grabar video en las pruebas
static double ahora() { return testClock != nullptr ? testClock() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
static juce::Colour hex (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
static juce::Path arcPath (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== tema ====================================================================
Theme mirage::th;
struct AccentDef { juce::uint32 dark, light; bool neon; };
static const AccentDef accents[8] = { { 0xffa9cd, 0xee6fa6, false }, { 0x74c8f7, 0x35a5e6, false }, { 0xc3adff, 0x9272ea, false }, { 0xffb48c, 0xf08146, false },
                                      { 0xff3fa4, 0xff1f8f, true },  { 0x22e4ff, 0x00b4e0, true },  { 0x5dff6e, 0x17c53a, true },  { 0xb14dff, 0x9a24ff, true } };
void Theme::apply (bool l, int a)
{
    light = l; accent = juce::jlimit (0, 7, a); const auto& d = accents[accent];
    body1 = hex (l ? 0xf1f3f3 : 0x1e2022); body2 = hex (l ? 0xe9eced : 0x191a1c); fg = hex (l ? 0x212528 : 0xf0f1f1); dim = hex (l ? 0x5f676c : 0xa2a7aa); line = hex (l ? 0xc6cbcd : 0x44494c);
    k1 = hex (l ? 0xfbfbfa : 0x34373a); k2 = hex (l ? 0xeeefee : 0x2a2d2f); kEdge = hex (l ? 0xc3c8ca : 0x4b5054); kShadow = l ? hex (0x3c464e).withAlpha (0.22f) : juce::Colours::black.withAlpha (0.36f);
    tray = hex (l ? 0xcdd2d7 : 0x26292c); on1 = hex (l ? 0xffffff : 0xeceeef); on2 = hex (l ? 0xf3f4f5 : 0xd3d7d9); off = hex (l ? 0xe3e6e9 : 0x73797e); keyShadow = l ? hex (0x404c5a).withAlpha (0.34f) : juce::Colours::black.withAlpha (0.5f);
    menu = hex (l ? 0xfbfcfc : 0x232629); frame = hex (l ? 0x3a3e42 : 0x2c2f32); acc = hex (l ? d.light : d.dark);
    const auto k = hex (d.dark), w = juce::Colours::white; keyA = k.interpolatedWith (w, d.neon ? 0.12f : 0.18f); keyB = k.interpolatedWith (w, d.neon ? 0.42f : 0.5f);
}
Fonts::Fonts()
{
    using namespace BinaryData;
    face[0] = juce::Typeface::createSystemTypefaceFor (HostGroteskRegular_ttf, HostGroteskRegular_ttfSize);
    face[1] = juce::Typeface::createSystemTypefaceFor (HostGroteskMedium_ttf, HostGroteskMedium_ttfSize);
    face[2] = juce::Typeface::createSystemTypefaceFor (HostGroteskSemiBold_ttf, HostGroteskSemiBold_ttfSize);
}
juce::Font Fonts::at (int w, float px, float sp) const { return juce::Font (face[w]).withPointHeight (px).withExtraKerningFactor (sp); }
void Look::drawCornerResizer (juce::Graphics& g, int w, int h, bool, bool) { g.setColour (th.dim.withAlpha (0.6f)); g.drawLine ((float) w - 4, (float) h - 10, (float) w - 10, (float) h - 4, 1.2f); }

static void put (juce::Graphics& g, const juce::Font& f, juce::Colour c, const juce::String& t, RF r, J j = J::centred) { g.setFont (f); g.setColour (c); g.drawText (t, r, j, true); }
static void outline (juce::Graphics& g, RF r, juce::Colour c, float w = 1, float rad = 6) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * 0.5f), rad, w); }

juce::Path mirage::iconPath (Icon i)                                                // en una caja de 18 x 18
{
    juce::Path p; auto poly = [&p] (std::initializer_list<PF> l, bool close = false) { bool f = true; for (auto q : l) { if (f) p.startNewSubPath (q); else p.lineTo (q); f = false; } if (close) p.closeSubPath(); };
    switch (i)
    {
        case Icon::prev: poly ({ { 11, 4 }, { 6, 9 }, { 11, 14 } }); break;
        case Icon::next: poly ({ { 7, 4 }, { 12, 9 }, { 7, 14 } }); break;
        case Icon::chain: p.addRoundedRectangle (2, 6, 8.6f, 6, 3); p.addRoundedRectangle (7.4f, 6, 8.6f, 6, 3); break;
        case Icon::chevDown: poly ({ { 5, 7 }, { 9, 11 }, { 13, 7 } }); break;
        case Icon::half: p.addEllipse (2.5f, 2.5f, 13, 13); break;
        case Icon::speaker: poly ({ { 3, 7 }, { 3, 11 }, { 5.5f, 11 }, { 9, 14 }, { 9, 4 }, { 5.5f, 7 } }, true); p.addCentredArc (11, 9, 3.2f, 3.2f, 0, 0.65f, 2.5f, true); break;
        default: break;
    }
    return p;
}
static void drawIcon (juce::Graphics& g, Icon i, PF c, float size, juce::Colour col, float w = 1.7f)
{
    const float s = size / 18; auto t = juce::AffineTransform::translation (-9, -9).scaled (s).translated (c.x, c.y); g.setColour (col);
    g.strokePath (iconPath (i), juce::PathStrokeType (w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t); juce::Path f;
    if (i == Icon::more) for (float x : { 4.0f, 9.0f, 14.0f }) f.addEllipse (x - 1.3f, 7.7f, 2.6f, 2.6f);
    if (i == Icon::half) f.addPieSegment (2.5f, 2.5f, 13, 13, 0, juce::MathConstants<float>::pi, 0);
    if (! f.isEmpty()) g.fillPath (f, t);
}

//==== boton ===================================================================
void Btn::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); const bool over = isMouseOver();
    if (over) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); }
    outline (g, r, on || waiting ? th.acc : over ? th.line.interpolatedWith (th.fg, 0.25f) : th.line, on || waiting ? 1.2f : 1);
    const auto c = muted && ! on && ! over ? th.dim : th.fg;
    if (waiting) { put (g, fonts.at (1, 12), th.acc, U8 ("Mueve…"), r); return; }
    if (stacked) { drawIcon (g, icon, { r.getCentreX(), r.getY() + 12 }, 15, c, 1.55f); put (g, fonts.at (1, 11.5f), c, text, r.withTrimmedTop (18).withHeight (17)); return; }
    if (text.isEmpty()) { drawIcon (g, icon, r.getCentre(), 15, c, 2); return; }
    const auto f = fonts.at (1, tail || led >= 0 ? 12.8f : 13); const float tw = f.getStringWidthFloat (text), extra = (led >= 0 ? 14.0f : 0) + (icon != Icon::none ? 15.0f : 0); float x = r.getCentreX() - (std::min (tw, r.getWidth() - 12) + extra) / 2;
    if (led >= 0) { g.setColour (th.line.interpolatedWith (th.acc, led)); g.fillEllipse (x, r.getCentreY() - 3.5f, 7, 7); x += 14; }
    if (lead) { x = r.getCentreX() - (tw + 20) / 2; drawIcon (g, icon, { x + 6, r.getCentreY() }, 14, on ? th.acc : c, 1.7f); put (g, f, c, text, { x + 20, r.getY(), tw + 2, r.getHeight() }, J::centredLeft); return; }
    put (g, f, c, text, { x, r.getY(), std::min (tw + 1, r.getRight() - x - 4), r.getHeight() }, J::centredLeft); if (icon != Icon::none) drawIcon (g, icon, { x + tw + 10, r.getCentreY() + 0.5f }, 12, c, 2.2f);
}

//==== perilla =================================================================
Dial::Dial (MirageProcessor& p, Fonts& f, int prm, float size) : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), param (prm), D (size), proc (p), fonts (f), attach (p.apvts, specs()[(size_t) prm].id, *this) { setDoubleClickReturnValue (true, specs()[(size_t) prm].def); setMouseDragSensitivity (param == Pitch ? 300 : 210); setPopupMenuEnabled (false); setWantsKeyboardFocus (false); }
double Dial::snapValue (double v, DragMode) { if (param == Pitch || param == Formant) return fine ? v : std::round (v); return v; }          // con Shift van las fracciones
void Dial::paint (juce::Graphics& g)
{
    const bool big = D > 60; const float w = (float) getWidth(), R = D / 2, x = w / 2, y = (big ? 24.0f : 20.0f) + R; const float v = (float) valueToProportionOfLength (getValue()), a0 = -2.35619f, a1 = 2.35619f, a = a0 + v * (a1 - a0), from = specs()[(size_t) param].lo < 0 ? 0.0f : a0; const bool over = isMouseOverOrDragging(); g.setOpacity (1.0f);
    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f);
    g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1); const auto acc = faded ? th.dim.withAlpha (0.45f) : th.acc;
    { const float t = big ? 13.0f : 6.0f, h = big ? 10.0f : 6.5f, k = big ? 4.2f : 3.0f; juce::Path p; p.addRoundedRectangle (-k / 2, -R + t, k, h, k * 0.45f); g.setColour (acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }
    if (waiting) { juce::Path c, d; c.addEllipse (x - R - 4, y - R - 4, D + 8, D + 8); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.6f).createDashedStroke (d, c, dash, 2); g.setColour (th.acc); g.fillPath (d); } else if (std::abs (a - from) > 0.03f) { g.setColour (acc); g.strokePath (arcPath (x, y, R + (big ? 3.2f : 2.2f), std::min (a, from), std::max (a, from)), juce::PathStrokeType (big ? 2.0f : 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    const int cc = proc.ccFor (param); const bool showCC = cc >= 0 && ahora() < ccUntil; put (g, fonts.at (1, big ? 12.0f : 11.0f, 0.045f), faded ? th.dim : th.fg, upper (specs()[(size_t) param].name), { 0, 0, w, 15 }); const auto val = waiting ? juce::String (big ? U8 ("Mueve algo…") : U8 ("Mueve…")) : showCC ? "CC " + juce::String (cc) : showValue (param, (float) getValue());
    put (g, fonts.at (waiting || showCC ? 1 : 0, big ? 14.0f : 12.5f), waiting || showCC ? th.acc : over ? th.fg : th.dim, val, { 0, y + R + (big ? 7.0f : 4.0f), w, 17 }); if (extra.isNotEmpty()) put (g, fonts.at (1, 11), th.acc, extra, { 0, y + R + 19, w, 14 });
}

//==== pantalla ================================================================
void Screen::rect (juce::Image::BitmapData& d, float x, float y, float w, float h, juce::Colour c, float a) const
{
    x *= scale; y *= scale; w *= scale; h *= scale; const int x0 = std::max (0, (int) x), y0 = std::max (0, (int) y), x1 = std::min (d.width, (int) std::ceil (x + w)), y1 = std::min (d.height, (int) std::ceil (y + h)); const int cr = c.getRed(), cg = c.getGreen(), cb = c.getBlue();
    for (int j = y0; j < y1; ++j)
    {
        const float fy = std::min ((float) j + 1, y + h) - std::max ((float) j, y); auto* p = reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x0, j));
        for (int i = x0; i < x1; ++i, ++p) { const int al = (int) (256 * a * fy * (std::min ((float) i + 1, x + w) - std::max ((float) i, x))); p->setARGB (255, (juce::uint8) (p->getRed() + (((cr - p->getRed()) * al) >> 8)), (juce::uint8) (p->getGreen() + (((cg - p->getGreen()) * al) >> 8)), (juce::uint8) (p->getBlue() + (((cb - p->getBlue()) * al) >> 8))); }
    }
}
void Screen::tick (double t)
{
    auto& e = proc.engine; const float dt = (float) juce::jlimit (0.0, 0.1, t - last); last = t; look.time += dt; auto ease = [dt] (float& v, float to, float sp) { v += (to - v) * (1 - std::exp (-dt * sp)); }; const float lv = std::min (1.0f, std::pow (e.uiLevel.load() * 1.5f, 0.6f)); ease (look.level, lv, lv > look.level ? 26.0f : 6.0f); std::array<float, 48> en; float top = 0; for (size_t i = 0; i < 48; ++i) top = std::max (top, en[i] = e.uiEnv[i]); const bool sound = top > 0.05f && lv > 0.05f; if (sound) for (int i = 0; i < 48; ++i) { float m = 0, n = 0; for (int k = -9; k <= 9; ++k) if (i + k >= 0 && i + k < 48) { m += en[(size_t) (i + k)]; n += 1; } const float v = juce::jlimit (0.0f, 1.0f, 0.42f * en[(size_t) i] + 2.6f * (en[(size_t) i] - m / n) + 0.10f); ease (look.env[(size_t) i], v * (0.55f + 0.45f * lv), v > look.env[(size_t) i] ? 26.0f : 9.0f); } ease (look.awake, sound ? 1.0f : 0.0f, sound ? 14.0f : 1.6f);
    const float in = e.uiPitch, out = e.uiOut; const bool sing = in > 0 && out > 0 && lv > 0.05f; const bool plain = proc.getParam (Mode) < 0.5f && proc.getParam (Melody) > 0.99f; const float want = sing && ! plain ? juce::jlimit (-24.0f, 24.0f, out - in) : proc.getParam (Pitch); ease (look.lift, want, dragging || plain ? 20.0f : 7.0f); ease (look.shift, juce::jlimit (-19.0f, 19.0f, e.uiMouth.load()), 22); const float m = proc.getParam (Mix); look.mix = m; { if (sing) { if (tune == 0) tune = in; tune += (in - tune) * (1 - std::exp (-dt * 0.5f)); } ease (look.note, sing ? in - tune : 0.0f, 9); } ease (look.drive, proc.getParam (Drive), 8); ease (look.steps, proc.getParam (Mode) > 0.5f && proc.getParam (Mode) < 1.5f ? 1.0f : 0.0f, 9); ease (look.blocks, proc.getParam (Mode) > 1.5f ? 1.0f : 0.0f, 9); if (t - drawn >= 1 / 24.0 || t < drawn) { drawn = t; art.compute (look); repaint(); }                 // a menos cuadros, tambien en el movimiento
   
}
void Screen::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); if (std::abs (sc - scale) > 0.001f) { scale = sc; back = juce::Image (juce::Image::ARGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), true, juce::SoftwareImageType()); frame = back.createCopy(); juce::Graphics b (back); b.addTransform (juce::AffineTransform::scale (sc)); juce::ColourGradient gr (hex (0xb9dfcd), 0, 0, hex (0xa3ccb8), W * 0.42f, H * 1.05f, false); gr.addColour (0.55, hex (0xaed6c3)); b.setGradientFill (gr); b.fillAll(); b.setColour (hex (0x1e3c30).withAlpha (0.03f)); if (sc >= 0.9f) for (int j = 0; j < MirageArt::CH; ++j) for (int i = 0; i < MirageArt::CW; ++i) b.fillRect ((float) i * MirageArt::C, (float) j * MirageArt::C, MirageArt::C * 0.9f, MirageArt::C * 0.9f); b.setGradientFill ({ hex (0x08140f).withAlpha (0.12f), 0, 0, hex (0x08140f).withAlpha (0.0f), 0, 16, false }); b.fillRect (0, 0, W, 16); }
    { juce::Image::BitmapData d (frame, juce::Image::BitmapData::readWrite), b (back, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const auto ink = hex (0x141d19); constexpr float C = MirageArt::C; for (int j = 0; j < MirageArt::CH; ++j) for (int i = 0; i < MirageArt::CW; ++i) if (const float v = art.size[(size_t) (j * MirageArt::CW + i)]; v > 0.03f) { const float q = C * 0.92f * std::sqrt (std::min (1.0f, v)), o = (C - q) / 2; rect (d, (float) i * C + o, (float) j * C + o, q, q, ink, 1.0f); } }
    juce::Path round; round.addRoundedRectangle (0.0f, 0.0f, (float) W, (float) H, 5); g.saveState(); g.reduceClipRegion (round); g.drawImageTransformed (frame, juce::AffineTransform::scale (1 / scale)); g.restoreState();
}
void Screen::hold (bool on) { dragging = on; for (int p : { (int) Pitch, (int) Formant }) { auto* q = proc.apvts.getParameter (specs()[(size_t) p].id); if (on) q->beginChangeGesture(); else q->endChangeGesture(); } }
void Screen::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu() || e.getNumberOfClicks() > 1) return; p0 = proc.getParam (Pitch); f0 = proc.getParam (Formant); hold (true); }
void Screen::mouseDrag (const juce::MouseEvent& e) { if (! dragging) return; const auto d = e.position - e.mouseDownPosition; const bool fine = e.mods.isShiftDown(); const float p = juce::jlimit (-24.0f, 24.0f, p0 - d.y / (fine ? 24.0f : 6.0f)), f = juce::jlimit (-12.0f, 12.0f, f0 + d.x / (fine ? 40.0f : 10.0f)); proc.setParam (Pitch, fine ? p : std::round (p)); proc.setParam (Formant, fine ? f : std::round (f)); }
void Screen::mouseUp (const juce::MouseEvent&) { if (dragging) hold (false); }

//==== modos ===================================================================
void Modes::tick() { const float to = proc.getParam (Mode); const auto k = juce::String (to); bool r = k != key; key = k; if (std::abs (to - slide) > 0.004f) { slide += (to - slide) * 0.38f; r = true; } else if (slide != to) { slide = to; r = true; } if (r) repaint(); }
void Modes::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } const int i = at (e.position.x); if (i == juce::roundToInt (proc.getParam (Mode))) { if (i > 0 && onOptions) onOptions (i); } else { proc.setParam (Mode, (float) i); tick(); } }
void Modes::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (1).withTrimmedBottom (2).reduced (1, 0); { const auto k = hex (th.light ? 0xdee2e4 : 0x1b1d1f), q = hex (th.light ? 0xecefef : 0x25282a); juce::Path p; p.addRoundedRectangle (r, 9); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.06f)); g.fillRoundedRectangle (r.translated (0, 1.2f), 9); g.setGradientFill ({ k, 0, r.getY(), q, 0, r.getBottom(), false }); g.fillPath (p); juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (p); for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.026f : 0.075f)); g.drawRoundedRectangle (r.translated (0.4f, 0.9f).expanded (0.5f), 9, 1.5f + (float) i * 1.7f); } g.setColour (juce::Colours::black.withAlpha (th.light ? 0.10f : 0.35f)); g.drawRoundedRectangle (r, 9, 1); }
    const float m = 4, w = (r.getWidth() - 2 * m) / 3; const RF t (r.getX() + m + w * slide, r.getY() + m, w, r.getHeight() - 2 * m - 1.5f);
    { juce::Graphics::ScopedSaveState z (g); juce::Path cl; cl.addRoundedRectangle (r, 9); g.reduceClipRegion (cl); for (int i = 1; i < 5; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.022f : 0.08f)); g.fillRoundedRectangle (t.translated (0, 1.5f).expanded ((float) i * 1.3f), 6.5f + (float) i); } }
    g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (t.translated (0, 2.3f), 6.5f); g.setGradientFill ({ th.k1, 0, t.getY(), th.k2, 0, t.getBottom(), false }); g.fillRoundedRectangle (t, 6.5f); g.setColour (th.kEdge); g.drawRoundedRectangle (t, 6.5f, 1);
    const int on = juce::roundToInt (proc.getParam (Mode)); for (int i = 0; i < 3; ++i) { const float v = juce::jlimit (0.0f, 1.0f, 1 - std::abs (slide - (float) i)); const auto c = th.dim.withAlpha (i == hover ? 1.0f : 0.80f).interpolatedWith (th.acc, v); const bool ab = i > 0 && i == on; const auto fo = fonts.at (1, 10.6f); const float tw = fo.getStringWidthFloat (specs()[Mode].options[i]), x = r.getX() + m + w * ((float) i + 0.5f) - (tw + (ab ? 9.0f : 0.0f)) / 2; put (g, fo, c, specs()[Mode].options[i], { x, t.getY(), tw + 2, t.getHeight() }, J::centredLeft); if (ab) drawIcon (g, Icon::chevDown, { x + tw + 6, t.getCentreY() + 0.5f }, 9, c, 2.4f); }
}

//==== volumen =================================================================
void VolumeBar::tick() { const float l = proc.level, m = juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (l, -60.0f) / 48.0f), old = meter, v = proc.getParam (Volume); if (l > 0.985f) hot = ahora() + 0.4; meter = m > meter ? m : meter + (m - meter) * 0.2f; if (l > 0.0001f) proc.level = l * 0.93f; if (std::abs (old - meter) > 0.003f || std::abs (v - shown) > 1e-4f) { shown = v; repaint(); } }
void VolumeBar::paint (juce::Graphics& g)
{
    const float v = proc.getParam (Volume), y = (float) getHeight() / 2, a = 22, w = len(); drawIcon (g, Icon::speaker, { 8, y }, 15, th.dim); g.setColour (th.line); g.fillRoundedRectangle (a, y - 2, w, 4, 2); if (meter > 0.01f) { g.setColour (ahora() < hot ? hex (0xff5a4d) : th.acc); g.fillRoundedRectangle (a, y - 2, std::max (4.0f, w * meter), 4, 2); }
    const float x = a + w * v; g.setColour (th.kShadow); g.fillEllipse (x - 6.5f, y - 5, 13, 13); g.setGradientFill ({ th.k1.brighter (th.light ? 0.0f : 0.25f), x, y - 6, th.k2.brighter (th.light ? 0.0f : 0.2f), x, y + 6, false }); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (waiting ? th.acc : th.kEdge); g.drawEllipse (x - 6, y - 6, 12, 12, waiting ? 1.6f : 1);
}
void VolumeBar::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } dragging = true; proc.apvts.getParameter (specs()[Volume].id)->beginChangeGesture(); mouseDrag (e); }
void VolumeBar::mouseDrag (const juce::MouseEvent& e) { if (dragging) { proc.apvts.getParameter (specs()[Volume].id)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - 22) / len())); repaint(); } }
void VolumeBar::mouseUp (const juce::MouseEvent&) { if (dragging) proc.apvts.getParameter (specs()[Volume].id)->endChangeGesture(); dragging = false; }

//==== menus ===================================================================
void Pop::show (RF panel, std::function<void (Pop&)> b, std::function<void (int)> p, bool stay) { box = panel; build = std::move (b); pick = std::move (p); sticky = stay; hover = -1; onWheel = nullptr; refresh(); setVisible (true); toFront (false); }
void Pop::list (PF at, const std::vector<std::pair<juce::String, bool>>& rows, std::function<void (int)> p, float width)
{
    float w = width; for (auto& r : rows) w = std::max (w, fonts.at (2, 13).getStringWidthFloat (r.first) + 36); const float h = (float) rows.size() * 32 + 12;
    at.x = juce::jlimit (6.0f, (float) getWidth() - w - 6, at.x); at.y = juce::jlimit (6.0f, (float) getHeight() - h - 6, at.y);
    show ({ at.x, at.y, w, h }, [rows, at, w] (Pop& q) { for (size_t i = 0; i < rows.size(); ++i) q.items.push_back ({ Row, { at.x + 6, at.y + 6 + 32 * (float) i, w - 12, 32 }, rows[i].first, {}, (int) i, false, ! rows[i].second }); }, std::move (p), false);
}
void Pop::mouseMove (const juce::MouseEvent& e) { int h = -1; for (size_t i = 0; i < items.size(); ++i) if (items[i].id >= 0 && ! items[i].dim && items[i].r.contains (e.position)) h = (int) i; if (h != hover) { hover = h; repaint(); } }
void Pop::mouseDown (const juce::MouseEvent& e)
{
    if (! box.contains (e.position)) { close(); return; } mouseMove (e); if (hover < 0) return;
    const int id = items[(size_t) hover].id; auto fn = pick; if (! sticky) close(); if (fn) fn (id); if (sticky && isVisible()) refresh();
}
void Pop::paint (juce::Graphics& g)
{
    for (int k = 6; k > 0; --k) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.018f : 0.05f)); g.fillRoundedRectangle (box.expanded ((float) k * 1.6f).translated (0, 5), 12); }
    g.setColour (th.menu); g.fillRoundedRectangle (box, 10); outline (g, box, th.line, 1, 10);
    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& t = items[i]; const bool h = (int) i == hover; const auto tint = th.acc.withAlpha (0.16f);
        switch (t.kind)
        {
            case Row: { if (h) { g.setColour (th.acc); g.fillRoundedRectangle (t.r, 6); } const bool on = t.a.startsWith (U8 ("●")), choice = on || t.a.startsWith ("     "); if (on) { g.setColour (h ? hex (0x1b1d1f) : th.acc); g.fillEllipse (t.r.getX() + 12, t.r.getCentreY() - 3, 6, 6); } put (g, fonts.at (h ? 2 : 0, 13), h ? hex (0x1b1d1f) : t.dim ? th.dim.withAlpha (0.6f) : th.fg, on ? t.a.substring (1).trim() : t.a.trim(), t.r.reduced (11, 0).withTrimmedLeft (choice ? 15.0f : 0.0f), J::centredLeft); break; }
            case Cat: if (t.on || h) { g.setColour (t.on ? tint : th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (t.r, 6); } put (g, fonts.at (1, 13), t.on || h ? th.fg : th.dim, t.a, t.r.reduced (11, 0), J::centredLeft); break;
            case Preset: if (h && ! t.on) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (t.r, 6); } if (t.on) outline (g, t.r, th.acc, 1.2f); put (g, fonts.at (1, 13), th.fg, t.a, (t.b.isEmpty() ? t.r : t.r.withHeight (25).translated (0, 1)).reduced (11, 0), J::centredLeft); put (g, fonts.at (0, 11.6f), th.dim, t.b, t.r.withTrimmedTop (21).withHeight (17).reduced (11, 0), J::centredLeft); break;
            case Chip: if (t.on || h) { g.setColour (t.on ? tint : th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (t.r, 6); } outline (g, t.r, t.on ? th.acc : th.line, t.on ? 1.3f : 1); put (g, fonts.at (1, 12.5f), th.fg, t.a, t.r); break;
            case Swatch: g.setColour (t.c); g.fillEllipse (t.r); if (t.on || h) { g.setColour (t.on ? th.fg : th.dim); g.drawEllipse (t.r.expanded (3.4f), t.on ? 2.0f : 1.2f); } break;
            case Label: put (g, fonts.at (0, 12), th.dim, t.a, t.r, J::centredLeft); break;
            case Line: g.setColour (th.line); g.fillRect (t.r); break;
        }
    }
}

//==== ventana =================================================================
MirageEditor::MirageEditor (MirageProcessor& p) : AudioProcessorEditor (p), pop (fonts), midi (fonts, "MIDI"), theme (fonts, {}, Icon::half), link (fonts, {}, Icon::chain), proc (p), screen (p), modes (p, fonts), volume (p)
{
    setLookAndFeel (&look); setTheme (! proc.settingsFolder().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (content); auto place = [this] (juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    place (midi, 206, 14, 64, 28); place (theme, 276, 14, 28, 28); midi.led = 0; place (volume, 212, 262, 94, 24); place (screen, 26, 64, Screen::W, Screen::H); place (link, 113, 358, 26, 26); place (modes, 16, 257, 188, 34);
    for (int i = 0; i < kDials; ++i) { dials.push_back (std::make_unique<Dial> (proc, fonts, i, i < 2 ? 88.0f : 40.0f)); auto& d = *dials.back(); if (i < 2) place (d, i ? 127 : 7, 302, 118, 140); else place (d, 241, i == 2 ? 298 : 380, 70, 84); d.onRight = [this, i, &d] (juce::Point<int> q) { openKnobMenu (i, { (float) (d.getX() + q.x) + 4, (float) (d.getY() + q.y) + 4 }); }; }
    link.toFront (false); volume.onRight = [this] { openKnobMenu (Volume, { 170, 290 }); }; link.onRight = [this] { openKnobMenu (Link, { 126, 380 }); }; modes.onRight = [this] { openKnobMenu (Mode, { 60, 290 }); }; midi.onClick = [this] { midiMenu(); }; theme.onClick = [this] { setTheme (! th.light, true); }; link.onClick = [this] { proc.setParam (Link, proc.getParam (Link) > 0.5f ? 0.0f : 1.0f); }; modes.onOptions = [this] (int i) { openMode (i); };
    content.addChildComponent (pop); content.setBounds (0, 0, W, H); pop.setBounds (0, 0, W, H); setResizable (true, true); auto* c = getConstrainer(); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); c->setFixedAspectRatio ((double) W / H); const int g = proc.settingsFolder().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); ready = true; seenMidi = proc.midiCount; timerCallback(); startTimerHz (30);
}
MirageEditor::~MirageEditor() { if (dirty) saveWindow(); proc.learnTarget = -1; setLookAndFeel (nullptr); }
void MirageEditor::saveWindow() { dirty = false; proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void MirageEditor::resized() { if (getWidth() < 10) return; content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (ready) { dirty = true; dirtyAt = ahora(); } }
void MirageEditor::setTheme (bool l, bool save) { th.apply (l, 0); repaint(); content.repaint(); for (auto* c : content.getChildren()) c->repaint(); if (save) { proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void MirageEditor::paintContent (juce::Graphics& g)
{
    g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); const bool msg = ahora() < noteUntil, old = ! msg && legacy; firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, msg || old ? 12.8f : 18.0f, -0.008f), msg || old ? th.acc : th.fg, msg ? note : old ? juce::String ("Efectos v1: clic y se van") : juce::String ("Formant Mirage"), { 41, 13, 163, 30 }, J::centredLeft);
    const auto f = screen.getBounds().toFloat().expanded (10); g.setColour (th.kShadow.withMultipliedAlpha (0.5f)); g.fillRoundedRectangle (f.translated (0, 2), 13); g.setColour (th.frame); g.fillRoundedRectangle (f, 13); g.setColour (hex (0x17181a)); g.fillRoundedRectangle (f.reduced (4), 10); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (screen.getBounds().toFloat().expanded (1.5f), 6.5f);
}
void MirageEditor::timerCallback()
{
    const double t = ahora(); screen.tick (t); modes.tick(); volume.tick(); if (const int l = proc.learned.exchange (-1); l >= 0) { for (auto& d : dials) if (d->param == l) d->ccUntil = t + 4; if (wizard >= 0) { if (++wizard < kDials) proc.beginLearn (wizard); else { wizard = -1; proc.saveMapAsDefault(); message ("Tus 4 perillas quedaron listas"); } } else { proc.saveMapAsDefault(); if (l >= kDials) message ("Conectado a CC " + juce::String (proc.ccFor (l))); } }
    const int want = proc.learnTarget; if (const bool l = proc.inherited(); l != legacy) { legacy = l; content.repaint (0, 0, 205, 48); } for (auto& d : dials) { const bool w = d->param == want; if (w != d->waiting) { d->waiting = w; d->repaint(); } else if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } } volume.waiting = want == Volume;
    if (const int c = proc.midiCount; c != seenMidi) { seenMidi = c; midi.led = 1; midi.repaint(); } else if (midi.led > 0) { midi.led = std::max (0.0f, midi.led - 0.07f); midi.repaint(); } midi.set (midi.text, want >= 0 ? juce::String ("Listo") : juce::String ("MIDI")); midi.set (midi.on, want >= 0); link.set (link.on, proc.getParam (Link) > 0.5f); if (noteUntil > 0 && t > noteUntil) { noteUntil = 0; content.repaint (0, 0, 205, 48); } if (dirty && t - dirtyAt > 1) saveWindow();
}
void MirageEditor::message (juce::String s) { note = std::move (s); noteUntil = ahora() + 4.5; content.repaint (0, 0, 205, 48); }

//==== menus ===================================================================
void MirageEditor::learn (int p) { wizard = -1; proc.beginWizardMemory(); proc.beginLearn (p); }
void MirageEditor::startWizard() { proc.beginWizardMemory(); wizard = 0; proc.beginLearn (0); message ("Gira tus perillas en orden"); }
void MirageEditor::openKnobMenu (int p, PF at)
{
    const int cc = proc.ccFor (p); const bool w = proc.learnTarget == p; std::vector<std::pair<juce::String, bool>> rows { { w ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } };
    pop.list (at, rows, [this, p, w] (int i) { if (i == 0) { if (w) proc.learnTarget = -1; else learn (p); } if (i == 1) { proc.forget (p); proc.saveMapAsDefault(); } }, 150);
}
void MirageEditor::midiMenu() { if (proc.learnTarget >= 0) { proc.learnTarget = -1; if (wizard >= 0) proc.saveMapAsDefault(); wizard = -1; return; } pop.list ({ 110, 46 }, { { "Conectar mis 4 perillas", true }, { "Restablecer MIDI", true } }, [this] (int i) { if (i == 0) startWizard(); else { proc.resetMap(); proc.saveMapAsDefault(); message ("MIDI restablecido"); } }, 200); }
void MirageEditor::openMode (int m)
{
    const bool tune = m == 1; const float h = tune ? 206.0f : 138.0f; const RF b { 8, 252 - h, 304, h }; pop.show (b, [this, b, tune] (Pop& q)
    {
        const float x = b.getX() + 14; float y = b.getY() + 12; auto chips = [&] (const char* t, const juce::StringArray& o, int on, int cols, int id0) { q.items.push_back ({ Pop::Label, { x, y, 260, 15 }, U8 (t), {} }); y += 21; const float w = (276.0f - (float) (cols - 1) * 6) / (float) cols; for (int i = 0; i < o.size(); ++i) q.items.push_back ({ Pop::Chip, { x + (float) (i % cols) * (w + 6), y + (float) (i / cols) * 32, w, 27 }, o[i], {}, id0 + i, on == i }); y += (float) ((o.size() + cols - 1) / cols) * 32 + 6; };
        const int n = juce::roundToInt (proc.getParam (Note)); if (tune) { chips ("Nota de tu rola", specs()[Root].options, juce::roundToInt (proc.getParam (Root)), 6, 0); chips ("Escala", specs()[ScaleType].options, juce::roundToInt (proc.getParam (ScaleType)), 3, 100); } else { chips ("Nota", specs()[Root].options, n % 12, 6, 200); y -= 4; q.items.push_back ({ Pop::Label, { x, y + 6, 60, 15 }, "Octava", {} }); for (int i = 0; i < 4; ++i) q.items.push_back ({ Pop::Chip, { x + 56 + (float) i * 56, y, 50, 27 }, juce::String (i + 2), {}, 300 + i, n / 12 - 1 == i + 2 }); y += 37; }
    }, [this] (int id) { const int n = juce::roundToInt (proc.getParam (Note)); if (id >= 300) proc.setParam (Note, (float) ((id - 300 + 3) * 12 + n % 12)); else if (id >= 200) proc.setParam (Note, (float) (n / 12 * 12 + id - 200)); else if (id >= 100) proc.setParam (ScaleType, (float) (id - 100)); else proc.setParam (Root, (float) id); }, true);
}
