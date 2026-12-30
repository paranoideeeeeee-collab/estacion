#include "Editor.h"
#include "Marca.h"
#include "BinaryData.h"
using namespace comet;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

static juce::String upper (juce::String t) { t = t.toUpperCase(); const char* a[][2] = { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" } }; for (auto& p : a) t = t.replace (U8 (p[0]), U8 (p[1])); return t; }
double (*comet::testClock)() = nullptr;                                             // solo para grabar video en las pruebas
static double now() { return testClock != nullptr ? testClock() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
static juce::Colour hex (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
static juce::Path arcPath (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== tema ====================================================================
Theme comet::th;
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

juce::Path comet::iconPath (Icon i)                                                // en una caja de 18 x 18
{
    juce::Path p; auto poly = [&p] (std::initializer_list<PF> l, bool close = false) { bool f = true; for (auto q : l) { if (f) p.startNewSubPath (q); else p.lineTo (q); f = false; } if (close) p.closeSubPath(); };
    switch (i)
    {
        case Icon::prev: poly ({ { 11, 4 }, { 6, 9 }, { 11, 14 } }); break;
        case Icon::next: poly ({ { 7, 4 }, { 12, 9 }, { 7, 14 } }); break;
        case Icon::undo: poly ({ { 6.5f, 4 }, { 3, 7.5f }, { 6.5f, 11 } }); poly ({ { 3, 7.5f }, { 11, 7.5f } }); p.addCentredArc (11, 10.7f, 3.2f, 3.2f, 0, 0, 3.14f, true); p.lineTo (7.5f, 13.9f); break;
        case Icon::redo: poly ({ { 11.5f, 4 }, { 15, 7.5f }, { 11.5f, 11 } }); poly ({ { 15, 7.5f }, { 7, 7.5f } }); p.addCentredArc (7, 10.7f, 3.2f, 3.2f, 0, 0, -3.14f, true); p.lineTo (10.5f, 13.9f); break;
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
static int fractionSteps (const Knob& d, int timing) { return d.unit == Unit::time && timing != 3 ? (int) (d.hi - d.lo) : d.unit == Unit::semis || d.unit == Unit::count ? (int) (d.hi - d.lo) : 0; }
void Dial::aim (int f, int k) { fx = f; slot = k; shown = -1; ccUntil = 0; tick (now()); repaint(); }
void Dial::tick (double t)
{
    if (fx < 0) return; const float v = proc.value (param()); const auto s = showKnob (proc.scene(), fx, slot); const int want = proc.learnTarget; const bool w = want >= 0 && (want == param() || (want >= kFocus && focusSlots[want - kFocus] == slot && fx == proc.focus)); if (std::abs (v - shown) > 1e-5f || s != text || w != waiting || (ccUntil > 0 && t > ccUntil)) { shown = v; text = s; waiting = w; if (t > ccUntil) ccUntil = 0; repaint(); }
}
void Dial::mouseDown (const juce::MouseEvent& e) { if (fx < 0) return; if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); return; } proc.remember(); dragging = true; proc.param (param())->beginChangeGesture(); start = proc.value (param()); lastY = e.position.y - e.position.x; }
void Dial::mouseDrag (const juce::MouseEvent& e) { if (! dragging) return; const float y = e.position.y - e.position.x; start = juce::jlimit (0.0f, 1.0f, start + (lastY - y) / (e.mods.isShiftDown() ? 1100.0f : 190.0f)); lastY = y; float v = start; if (const int n = fractionSteps (knobDef (fx, slot), (int) proc.scene().get (fx, Timing)); n > 0) v = std::round (v * (float) n) / (float) n; if (knobDef (fx, slot).unit == Unit::bipolar && std::abs (v - 0.5f) < 0.012f) v = 0.5f; proc.setValue (param(), v); tick (now()); }
void Dial::mouseUp (const juce::MouseEvent&) { if (dragging) proc.param (param())->endChangeGesture(); dragging = false; repaint(); }
void Dial::reset() { if (fx >= 0) { proc.setValue (param(), proc.param (param())->getDefaultValue()); start = proc.value (param()); } }
void Dial::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { if (fx < 0 || w.deltaY == 0) return; const int n = fractionSteps (knobDef (fx, slot), (int) proc.scene().get (fx, Timing)); proc.setValue (param(), proc.value (param()) + (w.deltaY > 0 ? 1.0f : -1.0f) * (n > 0 ? 1.0f / (float) n : 0.02f)); }
void Dial::paint (juce::Graphics& g)
{
    if (fx < 0) return; const auto& d = knobDef (fx, slot); const float w = (float) getWidth(), D = 45, R = D / 2, x = w / 2, y = 41; float v = shown; if (const int n = fractionSteps (d, (int) proc.scene().get (fx, Timing)); n > 0) v = std::round (v * (float) n) / (float) n;
    const float a0 = -2.35619f, a1 = 2.35619f, a = a0 + v * (a1 - a0), from = d.lo < 0 && (d.unit == Unit::bipolar || d.unit == Unit::semis) ? 0.0f : a0; const bool over = isMouseOverOrDragging();
    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f);
    g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1);
    { juce::Path p; p.addRoundedRectangle (-1.4f, -R + 6.5f, 2.8f, 5.4f, 1.2f); g.setColour (th.acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }
    if (waiting) { juce::Path c, q; c.addEllipse (x - R - 4, y - R - 4, D + 8, D + 8); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.6f).createDashedStroke (q, c, dash, 2); g.setColour (th.acc); g.fillPath (q); } else if (std::abs (a - from) > 0.03f) { g.setColour (th.acc); g.strokePath (arcPath (x, y, R + 2.3f, std::min (a, from), std::max (a, from)), juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    const int cc = std::max (proc.ccFor (param()), fx == proc.focus && focusIndex() >= 0 ? proc.ccFor (kFocus + focusIndex()) : -1); const bool showCC = cc >= 0 && now() < ccUntil; put (g, fonts.at (1, 10.6f, 0.04f), th.fg, upper (U8 (d.name)), { 0, 0, w, 14 }); put (g, fonts.at (waiting || showCC ? 1 : 0, 12.3f), waiting || showCC ? th.acc : over ? th.fg : th.dim, waiting ? U8 ("Mueve algo…") : showCC ? "CC " + juce::String (cc) : text, { 0, 67, w, 16 });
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
PF Screen::cellPoint (int fx, float step) const { return { step * (float) W / (float) proc.scene().steps(), ((float) rowOf (fx) + 0.5f) * Row }; }
void Screen::tick (double t)
{
    const float dt = (float) juce::jlimit (0.0, 0.1, t - last); last = t; time += dt; const int now2 = proc.engine.uiActive; pos = proc.engine.uiPos; const float lv = std::min (1.0f, std::pow (proc.level.load() * 1.3f, 0.7f)); level += (lv - level) * (1 - std::exp (-dt * (lv > level ? 24 : 6))); broken += ((now2 ? 1.0f : 0.0f) - broken) * (1 - std::exp (-dt * (now2 ? 26.0f : 6.0f)));
    for (int f = kFx - 1; f >= 0; --f) if ((now2 & ~bits) >> f & 1) chase = f; if (! (now2 >> chase & 1)) for (int f = kFx - 1; f >= 0; --f) if (now2 >> f & 1) chase = f; const float want = now2 ? (float) rowOf (chase) * 5 + 1.5f : 29 + 9 * std::sin ((float) time * 0.5f); hy += (want - hy) * (1 - std::exp (-dt * (now2 ? 18.0f : 1.8f))); hx = pos * CometArt::CW;
    for (int f = 0; f < kFx; ++f) if ((now2 & ~bits) >> f & 1) art.burst (hx, (float) rowOf (f) * 5 + 1.5f, 9); bits = now2; art.step (dt); art.compute ((float) time, hx, hy, level, broken); repaint();
}
void Screen::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); auto& s = proc.scene(); const int n = s.steps(), div = std::max (1, s.div.load()); const float sw = (float) W / (float) n;
    if (std::abs (sc - scale) > 0.001f) { scale = sc; back = juce::Image (juce::Image::ARGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), true, juce::SoftwareImageType()); frame = back.createCopy(); juce::Graphics b (back); b.addTransform (juce::AffineTransform::scale (sc)); juce::ColourGradient gr (hex (0xb9dfcd), 0, 0, hex (0xa3ccb8), W * 0.42f, H * 1.05f, false); gr.addColour (0.55, hex (0xaed6c3)); b.setGradientFill (gr); b.fillAll(); b.setGradientFill ({ hex (0x08140f).withAlpha (0.12f), 0, 0, hex (0x08140f).withAlpha (0.0f), 0, 16, false }); b.fillRect (0, 0, W, 16); }
    {
        juce::Image::BitmapData d (frame, juce::Image::BitmapData::readWrite), b (back, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const auto ink = hex (0x141d19), grey = hex (0x6f9482);
        for (int r = 0; r < kFx; ++r) for (int k = 0; k < n; ++k) rect (d, ((float) k + 0.5f) * sw - (k % div == 0 ? 1.6f : 0.9f), (float) r * Row + 8 - (k % div == 0 ? 1.6f : 0.9f), k % div == 0 ? 3.2f : 1.8f, k % div == 0 ? 3.2f : 1.8f, grey, 0.5f);      // un puntito por paso; mas gordo en cada tiempo
        for (int j = 0; j < CometArt::CH; ++j) for (int i = 0; i < CometArt::CW; ++i) if (const float v = art.size[(size_t) (j * CometArt::CW + i)]; v > 0) { const float q = std::max (0.7f, 3.7f * v), o = (3.8f - q) / 2; rect (d, (float) i * 4 + o, (float) j * 4 + o, q, q, v > 0.9f ? ink : grey, v > 0.9f ? 0.85f : 0.88f); }
        const int foc = proc.focus; for (int r = 0; r < kFx; ++r)
        {
            const int f = proc.program.order[(size_t) r]; const bool heard = proc.program.heard (f), playing = bits >> f & 1; for (int k = 0; k < n; ++k)
            {
                if (s.cell (f, k) != 1) continue; const int len = s.lengthAt (f, k); const float x0 = (float) k * sw + 1, y0 = (float) r * Row + 1.5f; const int cols = std::max (1, (int) (((float) len * sw - 2.2f) / 4 + 0.35f)); const bool here = playing && pos * (float) n >= (float) k && pos * (float) n < (float) (k + len); CometArt::block (s, f, cols, 4 / sw / (float) div / 4, (float) time, here, tex); const float alpha = ! heard ? 0.22f : f == foc || here ? 1.0f : 0.72f;
                const float head = (pos * W - x0) / 4; for (int i = 0; i < cols; ++i) for (int j = 0; j < 4; ++j) { float v = tex[(size_t) (i * 4 + j)], ox = 0, oy = 0; if (here) { const float q = std::exp (-std::abs ((float) i - head) / 2.2f); v = std::min (1.0f, v + 0.55f * q); ox = (CometArt::hash (i * 4 + j, (int) (time * 24)) - 0.5f) * 5 * q; oy = (CometArt::hash (i * 4 + j, (int) (time * 24) + 77) - 0.5f) * 6 * q; } const float z = std::max (0.9f, 3.7f * v), o = (3.8f - z) / 2; rect (d, x0 + (float) i * 4 + o + ox, y0 + (float) j * 4 + o + oy, z, z, ink, alpha); }
            }
        }
        if (hoverRow >= 0 && grab == Grab::none && ! s.cell (proc.program.order[(size_t) hoverRow], hoverStep)) { const float x = (float) hoverStep * sw + 1, y = (float) hoverRow * Row + 1.5f, w = sw - 2.5f; for (float a = 0; a < w; a += 4) { rect (d, x + a, y, 2, 2, ink, 0.45f); rect (d, x + a, y + 14, 2, 2, ink, 0.45f); } for (float a = 4; a < 14; a += 4) { rect (d, x, y + a, 2, 2, ink, 0.45f); rect (d, x + w - 2, y + a, 2, 2, ink, 0.45f); } }
    }
    juce::Path round; round.addRoundedRectangle (0.0f, 0.0f, (float) W, (float) H, 5); g.saveState(); g.reduceClipRegion (round); g.drawImageTransformed (frame, juce::AffineTransform::scale (1 / scale)); g.restoreState();
}
void Screen::mouseMove (const juce::MouseEvent& e) { hoverRow = juce::jlimit (0, kFx - 1, (int) (e.position.y / Row)); hoverStep = stepAt (e.position.x); auto& s = proc.scene(); const int f = laneAt (e.position.y), c = s.cell (f, hoverStep); bool edge = false; if (c) { const int a = s.startOf (f, hoverStep), l = s.lengthAt (f, a); edge = (float) (a + l) * W / (float) s.steps() - e.position.x < std::min (7.0f, (float) W / (float) s.steps() * 0.3f); } setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : c ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
void Screen::mouseDown (const juce::MouseEvent& e)
{
    auto& s = proc.scene(); mouseMove (e); gFx = laneAt (e.position.y); const int k = stepAt (e.position.x); moved = false; if (onPick) onPick (gFx); if (e.mods.isPopupMenu()) { proc.remember(); grab = Grab::wipe; s.erase (gFx, k); return; } if (e.getNumberOfClicks() > 1) return; proc.remember();
    if (s.cell (gFx, k)) { gStep = s.startOf (gFx, k); gLen = s.lengthAt (gFx, gStep); gOff = k - gStep; grab = (float) (gStep + gLen) * W / (float) s.steps() - e.position.x < std::min (7.0f, (float) W / (float) s.steps() * 0.3f) ? Grab::edge : Grab::move; } else { gStep = k; gLen = 1; s.place (gFx, k, 1); grab = Grab::grow; }
}
void Screen::mouseDrag (const juce::MouseEvent& e)
{
    auto& s = proc.scene(); const int k = stepAt (e.position.x); if (grab == Grab::wipe) { s.erase (laneAt (e.position.y), k); return; } if (grab == Grab::none || (! moved && e.getDistanceFromDragStart() < 4)) return; moved = true;
    if (grab == Grab::move) { const int f = laneAt (e.position.y), to = juce::jlimit (0, s.steps() - gLen, k - gOff); if (f == gFx && to == gStep) return; s.erase (gFx, gStep); if (f != gFx && onPick) onPick (f); gFx = f; gStep = to; s.place (gFx, gStep, gLen); return; }
    const int len = std::max (1, k - gStep + 1); if (len != gLen) { s.erase (gFx, gStep); gLen = len; s.place (gFx, gStep, gLen); }
}
void Screen::mouseUp (const juce::MouseEvent&) { grab = Grab::none; }
void Screen::mouseDoubleClick (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return; auto& s = proc.scene(); const int f = laneAt (e.position.y), k = stepAt (e.position.x); proc.remember(); if (s.cell (f, k)) s.erase (f, k); else s.place (f, k, 1); grab = Grab::none; }

//==== carriles ================================================================
void Lanes::tick()
{
    bool d = moving; const int a = proc.engine.uiActive; for (int f = 0; f < kFx; ++f) { auto& v = glow[(size_t) f]; const float to = a >> f & 1 ? 1.0f : 0.0f, was = v; v = to > v ? 1.0f : v * 0.78f; if (v < 0.02f) v = 0; d = d || std::abs (was - v) > 0.01f; }
    juce::String k; k << proc.focus.load() << ' ' << proc.program.solo.load(); for (int r = 0; r < kFx; ++r) { const int f = proc.program.order[(size_t) r]; k << ' ' << f << (proc.program.on[(size_t) f] ? '+' : '-'); if (mixer) k << juce::roundToInt (100 * proc.scene().v[(size_t) f][Mix].load()); } if (k != key) { key = k; d = true; } if (d) repaint();
}
void Lanes::paint (juce::Graphics& g)
{
    const float R = Screen::Row, w = (float) getWidth(); const int foc = proc.focus, solo = proc.program.solo; for (int r = 0; r < kFx; ++r)
    {
        const int f = proc.program.order[(size_t) r]; const bool on = proc.program.heard (f), sel = f == foc, over = hover == r; RF q { 0, (float) r * R, w, R }; if (moving && r == drag) q = q.translated (0, dy); const auto text = sel ? th.fg : on ? (over ? th.fg : th.dim) : th.dim.withAlpha (0.45f);
        if (! mixer)
        {
            if (sel) { g.setColour (th.acc.withAlpha (th.light ? 0.20f : 0.24f)); g.fillRoundedRectangle (q.reduced (0, 1), 5); } else if (over) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (q.reduced (0, 1), 5); }
            const PF c { 11, q.getCentreY() }; const float gl = glow[(size_t) f]; if (proc.program.on[(size_t) f]) { g.setColour (th.acc.withAlpha (0.45f + 0.55f * gl)); g.fillEllipse (RF (7 + 1.6f * gl, 7 + 1.6f * gl).withCentre (c)); } else { g.setColour (th.dim.withAlpha (0.6f)); g.drawEllipse (RF (6, 6).withCentre (c), 1.1f); } put (g, fonts.at (sel ? 2 : 1, 12.4f), text, U8 (fxDefs()[(size_t) f].name), { 22, q.getY(), w - 22, R }, J::centredLeft);
        }
        else
        {
            const float v = proc.scene().v[(size_t) f][Mix], x0 = 6, len = w - 38; g.setColour (th.line); g.fillRoundedRectangle (x0, q.getCentreY() - 1.5f, len, 3, 1.5f); g.setColour (on ? th.acc.withAlpha (sel || over ? 1.0f : 0.7f) : th.dim.withAlpha (0.35f)); g.fillRoundedRectangle (x0, q.getCentreY() - 1.5f, std::max (3.0f, len * v), 3, 1.5f); if (over || sel) { g.setColour (th.k1); g.fillEllipse (RF (8, 8).withCentre ({ x0 + len * v, q.getCentreY() })); g.setColour (th.acc); g.drawEllipse (RF (8, 8).withCentre ({ x0 + len * v, q.getCentreY() }), 1.3f); }
            const RF b { w - 21, q.getY() + 2.5f, 19, R - 5 }; if (solo == f) { g.setColour (th.acc); g.fillRoundedRectangle (b, 4); } else outline (g, b, over ? th.dim : th.line, 1, 4); put (g, fonts.at (1, 10.8f), solo == f ? hex (0x1b1d1f) : text, "S", b);
        }
    }
}
void Lanes::mouseDown (const juce::MouseEvent& e)
{
    const int r = juce::jlimit (0, kFx - 1, (int) e.position.y / Screen::Row), f = proc.program.order[(size_t) r]; from = -1; moving = false; if (e.mods.isPopupMenu()) { if (onPick) onPick (f); if (onMenu) onMenu (f, e.position); return; }
    if (mixer) { if (e.position.x > (float) getWidth() - 25) { proc.program.solo = proc.program.solo == f ? -1 : f; } else { if (onPick) onPick (f); proc.remember(); from = f; proc.param (paramFor (f, Mix))->beginChangeGesture(); mouseDrag (e); } } else if (e.position.x < 20) proc.setValue (gOn0 + f, proc.program.on[(size_t) f] ? 0.0f : 1.0f); else { if (onPick) onPick (f); from = drag = r; } tick(); repaint();
}
void Lanes::mouseDrag (const juce::MouseEvent& e)
{
    if (from < 0) return; if (mixer) { proc.setValue (paramFor (from, Mix), (e.position.x - 6) / ((float) getWidth() - 38)); repaint(); return; } if (! moving && e.getDistanceFromDragStart() < 6) return; if (! moving) { proc.remember(); moving = true; } const int to = juce::jlimit (0, kFx - 1, (int) std::floor (e.position.y / Screen::Row)); if (to != drag) { proc.moveLane (drag, to); drag = to; } dy = juce::jlimit (-9.0f, 9.0f, e.position.y - ((float) drag + 0.5f) * Screen::Row); repaint();
}
void Lanes::mouseUp (const juce::MouseEvent&) { if (mixer && from >= 0) proc.param (paramFor (from, Mix))->endChangeGesture(); from = -1; moving = false; repaint(); }

void Bars::paint (juce::Graphics& g)
{
    const int n = (int) proc.scene().get (Gate, K2); const float w = (float) getWidth() / kBars, h = (float) getHeight() - 20; put (g, fonts.at (0, 11.5f), th.dim, U8 ("Dibuja el volumen de cada paso"), { 0, h + 4, (float) getWidth(), 16 });
    for (int i = 0; i < kBars; ++i) { const float v = proc.scene().bars[(size_t) i]; const RF r { (float) i * w + 1.5f, 0, w - 3, h }; g.setColour (th.fg.withAlpha (i < n ? 0.07f : 0.03f)); g.fillRoundedRectangle (r, 3); if (v > 0.01f) { g.setColour (th.acc.withAlpha (i < n ? 1.0f : 0.22f)); g.fillRoundedRectangle (r.withTop (h - std::max (4.0f, h * v)), 3); } }
}
void Bars::mouseDrag (const juce::MouseEvent& e) { const int i = juce::jlimit (0, kBars - 1, (int) (e.position.x / (float) getWidth() * kBars)); const float h = (float) getHeight() - 20, v = juce::jlimit (0.0f, 1.0f, 1 - e.position.y / h); proc.scene().bars[(size_t) i] = v < 0.06f ? 0.0f : v > 0.94f ? 1.0f : v; repaint(); }

//==== barras de mezcla y volumen ==============================================
void VolumeBar::tick()
{
    const float v = proc.value (param), old = meter; if (param == gVolume) { const float l = proc.level, m = juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (l, -60.0f) / 48.0f); if (l > 0.985f) hot = now() + 0.4; meter = m > meter ? m : meter + (m - meter) * 0.2f; if (l > 0.0001f) proc.level = l * 0.93f; } if (std::abs (old - meter) > 0.003f || std::abs (v - shown) > 1e-4f) { shown = v; repaint(); }
}
void VolumeBar::paint (juce::Graphics& g)
{
    const bool vol = param == gVolume; const float v = proc.value (param), y = (float) getHeight() / 2, a = x0(), w = len(); if (vol) drawIcon (g, Icon::speaker, { 8, y }, 15, th.dim); else put (g, fonts.at (1, 12.6f), th.fg, "Mezcla", { 0, 0, 52, (float) getHeight() }, J::centredLeft); g.setColour (th.line); g.fillRoundedRectangle (a, y - 2, w, 4, 2);
    if (const float m = vol ? meter : v; m > 0.01f) { g.setColour (vol && now() < hot ? hex (0xff5a4d) : th.acc); g.fillRoundedRectangle (a, y - 2, std::max (4.0f, w * m), 4, 2); }
    const float x = a + w * v; g.setColour (th.kShadow); g.fillEllipse (x - 6.5f, y - 5, 13, 13); g.setGradientFill ({ th.k1.brighter (th.light ? 0.0f : 0.25f), x, y - 6, th.k2.brighter (th.light ? 0.0f : 0.2f), x, y + 6, false }); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (waiting ? th.acc : th.kEdge); g.drawEllipse (x - 6, y - 6, 12, 12, waiting ? 1.6f : 1);
}
void VolumeBar::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } dragging = true; proc.param (param)->beginChangeGesture(); mouseDrag (e); }
void VolumeBar::mouseDrag (const juce::MouseEvent& e) { if (dragging) { proc.setValue (param, (e.position.x - x0()) / len()); repaint(); } }
void VolumeBar::mouseUp (const juce::MouseEvent&) { if (dragging) proc.param (param)->endChangeGesture(); dragging = false; }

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
            case Preset: if (h && ! t.on) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (t.r, 6); } if (t.on) outline (g, t.r, th.acc, 1.2f); put (g, fonts.at (1, 13), th.fg, t.a, t.r.reduced (11, 0), J::centredLeft); put (g, fonts.at (0, 12.5f), th.dim, t.b, t.r.reduced (11, 0), J::centredRight); break;
            case Chip: if (t.on || h) { g.setColour (t.on ? tint : th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (t.r, 6); } outline (g, t.r, t.on ? th.acc : th.line, t.on ? 1.3f : 1); put (g, fonts.at (1, 12.5f), th.fg, t.a, t.r); break;
            case Swatch: g.setColour (t.c); g.fillEllipse (t.r); if (t.on || h) { g.setColour (t.on ? th.fg : th.dim); g.drawEllipse (t.r.expanded (3.4f), t.on ? 2.0f : 1.2f); } break;
            case Label: put (g, fonts.at (0, 12), th.dim, t.a, t.r, J::centredLeft); break;
            case Line: g.setColour (th.line); g.fillRect (t.r); break;
        }
    }
}

//==== ventana =================================================================
CometEditor::CometEditor (CometProcessor& p) : AudioProcessorEditor (p), pop (fonts), slots { { fonts, "A" }, { fonts, "B" }, { fonts, "C" }, { fonts, "D" }, { fonts, "E" }, { fonts, "F" }, { fonts, "G" }, { fonts, "H" } }, undo (fonts, {}, Icon::undo), redo (fonts, {}, Icon::redo), prev (fonts, {}, Icon::prev), next (fonts, {}, Icon::next), preset (fonts, {}), random (fonts, "Azar"), mutate (fonts, "Mutar"), more (fonts, {}, Icon::more), midi (fonts, "MIDI"), theme (fonts, {}, Icon::half), rhythm (fonts, {}, Icon::chevDown), key (fonts, "Fm", Icon::chevDown), timing (fonts, {}, Icon::chevDown), mode (fonts, {}, Icon::chevDown), filter (fonts, {}, Icon::chevDown), fxRandom (fonts, "Azar"), fxMutate (fonts, "Mutar"),
    proc (p), screen (p), names (p, fonts, false), mixer (p, fonts, true), bars (p, fonts), volume (p, fonts, gVolume), dry (p, fonts, gMix)
{
    setLookAndFeel (&look); { setTheme (! proc.settingsFolder().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); }
    addAndMakeVisible (content); auto place = [this] (juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    place (prev, 386, 14, 30, 30); place (preset, 422, 14, 172, 30); place (next, 600, 14, 30, 30); place (random, 648, 14, 76, 30); place (mutate, 730, 14, 82, 30); place (more, 818, 14, 36, 30); place (volume, 966, 14, 124, 30); place (midi, 1104, 14, 74, 30); place (theme, 1188, 14, 30, 30); midi.led = 0;
    place (names, 292, 70, 86, Screen::H); place (screen, 396, 70, Screen::W, Screen::H); place (mixer, 862, 70, 86, Screen::H); for (auto* t : { &timing, &mode, &filter }) { place (*t, 22, 100, 122, 27); t->tail = true; } filter.setBounds (966, 100, 252, 27); place (bars, 22, 230, 252, 84);
    for (int i = 0; i < 12; ++i) { dials.push_back (std::make_unique<Dial> (proc, fonts)); auto& d = *dials.back(); content.addChildComponent (d); d.onRight = [this, &d] (juce::Point<int> q) { openKnobMenu (d.param(), d.focusIndex() >= 0 ? kFocus + d.focusIndex() : -1, { (float) (d.getX() + q.x) + 4, (float) (d.getY() + q.y) + 4 }, [&d] { d.reset(); }); }; }
    static constexpr int right[6] = { Cut, Reso, Chance, Mix, Pan, Vol }; for (int i = 0; i < 6; ++i) { auto& d = *dials[(size_t) (6 + i)]; d.setBounds (966 + (i % 3) * 84, 138 + (i / 3) * 92, 84, 84); d.slot = right[i]; d.setVisible (true); }
    place (fxRandom, 22, 338, 122, 28); place (fxMutate, 152, 338, 122, 28); place (undo, 292, 338, 40, 28); place (redo, 338, 338, 40, 28); for (int i = 0; i < 8; ++i) { place (slots[i], 386 + i * 34, 338, 29, 28); slots[i].muted = true; slots[i].onClick = [this, i] { proc.setScene (i); }; slots[i].onRight = [this, i] { openKnobMenu (gScene, -1, { 386.0f + (float) i * 34, 230 }, nullptr); }; } place (rhythm, 666, 338, 188, 28); rhythm.tail = true; place (key, 862, 338, 86, 28); key.tail = true; place (dry, 966, 338, 252, 28);
    screen.onPick = names.onPick = mixer.onPick = [this] (int f) { select (f); }; names.onMenu = [this] (int f, PF q) { openLane (f, q + names.getPosition().toFloat()); }; mixer.onMenu = [this] (int f, PF q) { openLane (f, q + mixer.getPosition().toFloat()); };
    volume.onRight = [this] { openKnobMenu (gVolume, -1, { 966, 46 }, [this] { proc.setValue (gVolume, 0.7f); }); }; dry.onRight = [this] { openKnobMenu (gMix, -1, { 1000, 230 }, [this] { proc.setValue (gMix, 1); }); }; prev.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); }; preset.onClick = [this] { openPresets(); }; using What = CometProcessor::What; random.onClick = [this] { proc.randomize (What::all); }; mutate.onClick = [this] { proc.mutate (What::all); }; more.onClick = random.onRight = mutate.onRight = [this] { openMore(); };
    undo.onClick = [this] { proc.undo(); }; redo.onClick = [this] { proc.redo(); }; fxRandom.onClick = [this] { proc.randomizeFx (proc.focus); }; fxMutate.onClick = [this] { proc.mutateFx (proc.focus); }; midi.onClick = [this] { midiMenu(); }; theme.onClick = [this] { setTheme (! th.light, true); }; key.onClick = [this] { openScale(); }; rhythm.onClick = [this] { openRhythm(); }; timing.onClick = [this] { openChoice (Timing); }; mode.onClick = [this] { openChoice (Mode); }; filter.onClick = [this] { openChoice (Filter); };
    content.addChildComponent (pop); content.setBounds (0, 0, W, H); pop.setBounds (0, 0, W, H); layoutFx(); setResizable (true, true); auto* c = getConstrainer(); c->setSizeLimits (W * 5 / 10, H * 5 / 10, W * 2, H * 2); c->setFixedAspectRatio ((double) W / H);
    const int g = proc.settingsFolder().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 5 / 10, W * 2, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); ready = true; seenMidi = proc.midiCount; timerCallback(); startTimerHz (30);
}
CometEditor::~CometEditor() { if (dirty) saveWindow(); proc.learnTarget = -1; setLookAndFeel (nullptr); }
void CometEditor::saveWindow() { dirty = false; proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void CometEditor::resized() { if (getWidth() < 10) return; content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (ready) { dirty = true; dirtyAt = now(); } }
void CometEditor::setTheme (bool l, bool save) { th.apply (l, 0); repaint(); content.repaint(); for (auto* c : content.getChildren()) c->repaint(); if (save) { proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }

void CometEditor::select (int f) { if (f != proc.focus) { proc.focus = f; layoutFx(); } }
void CometEditor::layoutFx()                                                       // las perillas del efecto elegido, siempre en el mismo lugar
{
    const int f = proc.focus; shownFx = f; const auto& d = fxDefs()[(size_t) f]; std::vector<int> k; for (int i = 0; i < kOwn; ++i) if (hasKnob (f, i)) k.push_back (i); const int n = (int) k.size(); for (int i = 0; i < 6; ++i) { auto& q = *dials[(size_t) i]; q.setVisible (i < n); if (i >= n) { q.fx = -1; continue; } const int col = f == Gate ? 4 : n == 4 ? 2 : 3, cw = 252 / col; q.setBounds (22 + (i % col) * cw, 138 + (i / col) * 92, cw, 84); q.aim (f, k[(size_t) i]); }
    for (int i = 6; i < 12; ++i) dials[(size_t) i]->aim (f, dials[(size_t) i]->slot); const bool t = d.timed, m = ! d.modes.empty(); timing.setVisible (t); mode.setVisible (m); timing.setBounds (22, 100, m ? 122 : 252, 27); mode.setBounds (t ? 152 : 22, 100, t ? 122 : 252, 27); bars.setVisible (f == Gate); content.repaint();
}
void CometEditor::paintContent (juce::Graphics& g)
{
    g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 22, 29.0f, 18, th.acc); put (g, fonts.at (1, 17, -0.008f), th.fg, "Glitch Comet", { 47, 14, 130, 30 }, J::centredLeft); if (now() < noteUntil) put (g, fonts.at (1, 12.6f), th.acc, note, { 140, 14, 238, 30 }, J::centredRight);
    const auto& d = fxDefs()[(size_t) proc.focus.load()]; put (g, fonts.at (2, 15.5f), th.fg, U8 (d.name), { 22, 66, 200, 20 }, J::centredLeft); put (g, fonts.at (2, 15.5f), th.fg, "Salida", { 966, 66, 200, 20 }, J::centredLeft);
    const RF f { 386, 60, 468, 260 }; g.setColour (th.kShadow.withMultipliedAlpha (0.5f)); g.fillRoundedRectangle (f.translated (0, 2), 13); g.setColour (th.frame); g.fillRoundedRectangle (f, 13); g.setColour (hex (0x17181a)); g.fillRoundedRectangle (f.reduced (4), 10); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (screen.getBounds().toFloat().expanded (1.5f), 6.5f);
}
void CometEditor::timerCallback()
{
    const double t = now(); if (shownFx != proc.focus) layoutFx(); proc.refreshHost(); screen.tick (t); names.tick(); mixer.tick(); volume.tick(); dry.tick(); if (bars.isVisible()) bars.repaint();
    if (const int l = proc.learned.exchange (-1); l >= 0)
    {
        for (auto& d : dials) if (d->isVisible() && (d->param() == l || (l >= kFocus && d->slot == focusSlots[l - kFocus]))) d->ccUntil = t + 4;
        if (wizard >= 0) { do ++wizard; while (wizard < 8 && ! hasKnob (proc.focus, focusSlots[wizard])); if (wizard < 8) proc.beginLearn (kFocus + wizard); else { wizard = -1; proc.saveMapAsDefault(); message ("Tus perillas quedaron listas"); } } else { proc.saveMapAsDefault(); if (l < gCount) message ("Conectado a CC " + juce::String (proc.ccFor (l))); }
    }
    for (auto& d : dials) if (d->isVisible()) d->tick (t); const int want = proc.learnTarget; volume.waiting = want == gVolume; dry.waiting = want == gMix; for (int i = 0; i < 8; ++i) { slots[i].set (slots[i].on, i == proc.program.scene || (want == gScene && (int) (t * 3) % 2 == 0)); slots[i].set (slots[i].muted, proc.program.scenes[(size_t) i].blocks() == 0); }
    if (const int c = proc.midiCount; c != seenMidi) { seenMidi = c; midi.led = 1; midi.repaint(); } else if (midi.led > 0) { midi.led = std::max (0.0f, midi.led - 0.07f); midi.repaint(); } midi.set (midi.text, want >= 0 ? juce::String ("Listo") : juce::String ("MIDI")); midi.set (midi.on, want >= 0);
    auto& s = proc.scene(); const int f = proc.focus, b = s.beats, dv = s.div; static const char* suf[] = { "m", "", " pm", " pM" }; static const char* const dn[] = { "", "", "1/8", "1/8T", "1/16", "1/20", "1/16T", "1/28", "1/32" }; preset.set (preset.text, proc.presetName); rhythm.set (rhythm.text, juce::String (b) + U8 (b == 1 ? " tiempo · " : " tiempos · ") + dn[juce::jlimit (2, 8, dv)] + (s.swing > 0.01f ? U8 (" · swing") : juce::String())); key.set (key.text, juce::String (rootNames[proc.program.root]) + suf[proc.program.scale]); undo.set (undo.muted, ! proc.canUndo()); redo.set (redo.muted, ! proc.canRedo());
    if (hasKnob (f, Timing)) timing.set (timing.text, showKnob (s, f, Timing)); if (hasKnob (f, Mode)) mode.set (mode.text, showKnob (s, f, Mode)); filter.set (filter.text, showKnob (s, f, Filter)); if (noteUntil > 0 && t > noteUntil) { noteUntil = 0; content.repaint (0, 0, 384, 56); } if (dirty && t - dirtyAt > 1) saveWindow();
}
void CometEditor::message (juce::String s) { note = std::move (s); noteUntil = now() + 4.5; content.repaint (0, 0, 384, 56); }

//==== menus ===================================================================
void CometEditor::learn (int p) { wizard = -1; proc.beginWizardMemory(); proc.beginLearn (p); }
void CometEditor::startWizard() { proc.beginWizardMemory(); wizard = 0; proc.beginLearn (kFocus); message ("Gira tus perillas en orden"); }
void CometEditor::openKnobMenu (int p, int foc, PF at, std::function<void()> init)
{
    const int cc = std::max (proc.ccFor (p), foc >= 0 && proc.ccFor (p) < 0 ? proc.ccFor (foc) : -1); const bool w = proc.learnTarget == p; std::vector<std::pair<juce::String, bool>> rows { { w ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }; juce::ignoreUnused (init);
    pop.list (at, rows, [this, p, foc, w, init] (int i) { if (i == 0) { if (w) proc.learnTarget = -1; else learn (p); } if (i == 1) { if (proc.ccFor (p) >= 0) proc.forget (p); else if (foc >= 0) proc.forget (foc); proc.saveMapAsDefault(); } if (i == 2 && init) init(); }, 160);
}
void CometEditor::midiMenu()
{
    if (proc.learnTarget >= 0) { proc.learnTarget = -1; if (wizard >= 0) proc.saveMapAsDefault(); wizard = -1; return; } const int n = proc.notes; auto dot = [n] (int i) { return n == i ? U8 ("●  ") : juce::String ("     "); };
    pop.list ({ 940, 50 }, { { "Conectar mis 8 perillas", true }, { dot (0) + "Las notas no hacen nada", true }, { dot (1) + "Do a Sol: cambian de escena", true }, { dot (2) + "Solo suena al tocar una nota", true }, { "Restablecer MIDI", true } }, [this] (int i) { if (i == 0) startWizard(); else if (i == 4) { proc.resetMap(); proc.saveMapAsDefault(); message ("MIDI restablecido"); } else proc.notes = i - 1; });
}
void CometEditor::openMore()
{
    using What = CometProcessor::What; const bool v = proc.scene().vary; pop.list ({ 640, 50 }, { { U8 ("Azar: solo los bloques"), true }, { "Azar: solo las perillas", true }, { "Mutar: solo los bloques", true }, { "Mutar: solo las perillas", true }, { v ? U8 ("El azar cambia en cada vuelta: sí") : juce::String ("El azar cambia en cada vuelta: no"), true }, { "Copiar escena", true }, { "Pegar escena", proc.hasClip }, { "Vaciar escena", true } }, [this] (int i)
    { if (i == 0) proc.randomize (What::pattern); if (i == 1) proc.randomize (What::effects); if (i == 2) proc.mutate (What::pattern); if (i == 3) proc.mutate (What::effects); if (i == 4) proc.scene().vary = ! proc.scene().vary; if (i == 5) { proc.copyScene(); message ("Escena copiada"); } if (i == 6) proc.pasteScene(); if (i == 7) proc.clearPattern(); }, 236);
}
void CometEditor::openLane (int f, PF at)
{
    const bool on = proc.program.on[(size_t) f], solo = proc.program.solo == f; pop.list (at, { { on ? "Apagar" : "Prender", true }, { solo ? "Quitar solo" : "Solo", true }, { "Azar", true }, { "Mutar", true }, { "Copiar perillas", true }, { "Pegar perillas", proc.fxClipOf == f }, { "Valores iniciales", true }, { "Vaciar carril", true } }, [this, f, on, solo] (int i)
    { if (i == 0) proc.setValue (gOn0 + f, on ? 0.0f : 1.0f); if (i == 1) proc.program.solo = solo ? -1 : f; if (i == 2) proc.randomizeFx (f); if (i == 3) proc.mutateFx (f); if (i == 4) proc.copyFx (f); if (i == 5) proc.pasteFx (f); if (i == 6) { proc.remember(); proc.scene().resetFx (f); } if (i == 7) { proc.remember(); proc.scene().clearLane (f); } }, 160);
}
void CometEditor::openChoice (int k)
{
    const int f = proc.focus; auto& b = k == Timing ? timing : k == Mode ? mode : filter; std::vector<std::pair<juce::String, bool>> r; const int n = (int) knobDef (f, k).hi + 1, cur = (int) proc.scene().get (f, k); for (int i = 0; i < n; ++i) r.push_back ({ (i == cur ? U8 ("●  ") : juce::String ("     ")) + U8 (k == Timing ? timingNames()[(size_t) i] : k == Mode ? fxDefs()[(size_t) f].modes[(size_t) i] : filterNames()[(size_t) i]), true }); pop.list (b.getPosition().toFloat() + PF { 0, 30 }, r, [this, f, k] (int i) { proc.remember(); proc.setKnob (f, k, (float) i); }, (float) std::max (122, b.getWidth()));
}
void CometEditor::openRhythm()
{
    const RF b { 596, 146, 258, 184 }; pop.show (b, [this, b] (Pop& q)
    {
        auto& s = proc.scene(); const float x = b.getX() + 14; float y = b.getY() + 10; auto row = [&] (const char* t, std::vector<juce::String> o, int id0, int on, float w) { q.items.push_back ({ Pop::Label, { x, y, 220, 15 }, U8 (t), {} }); y += 20; for (int i = 0; i < (int) o.size(); ++i) q.items.push_back ({ Pop::Chip, { x + (float) i * (w + 4), y, w, 27 }, o[(size_t) i], {}, id0 + i, i == on }); y += 36; };
        row ("Tiempos por vuelta", { "1", "2", "3", "4", "5", "6", "7", "8" }, 1, s.beats - 1, 25.2f); static const int dv[] = { 2, 3, 4, 6, 8 }; int on = -1; for (int i = 0; i < 5; ++i) if (dv[i] == s.div) on = i; row ("Cada paso", { "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 100, on, 42.8f); row ("Swing", { "0", "15", "30", "45", "60" }, 200, juce::roundToInt (s.swing.load() / 0.15f), 42.8f);
    }, [this] (int id)
    {
        proc.remember(); auto& s = proc.scene(); if (id >= 200) s.swing = (float) (id - 200) * 0.15f; else if (id >= 100) { static const int dv[] = { 2, 3, 4, 6, 8 }; const int was = s.div, to = dv[id - 100]; if (was == to) return; Scene old; old.copyPattern (s); s.clearPattern(); s.div = to; for (int f = 0; f < kFx; ++f) for (int k = 0; k < old.steps(); ++k) if (old.cell (f, k) == 1) s.place (f, juce::roundToInt ((float) (k * to) / (float) was), std::max (1, juce::roundToInt ((float) (old.lengthAt (f, k) * to) / (float) was))); }
        else { const int was = s.steps(); s.beats = id; for (int f = 0; f < kFx; ++f) { if (s.steps() < was) { for (int k = s.steps(); k < kMaxSteps; ++k) s.pat[(size_t) f][(size_t) k] = 0; } else for (int k = was; k < s.steps(); ++k) s.pat[(size_t) f][(size_t) k] = (uint8_t) s.cell (f, k % was); } }
    }, true);
}
void CometEditor::openScale()
{
    const RF b { 656, 122, 292, 208 }; pop.show (b, [this, b] (Pop& q) { const float x = b.getX() + 14; float y = b.getY() + 12; auto chips = [&] (const char* t, const char* const* o, int n, int on, int cols, int id0) { q.items.push_back ({ Pop::Label, { x, y, 200, 15 }, t, {} }); y += 21; const float w = (264.0f - (float) (cols - 1) * 6) / (float) cols; for (int i = 0; i < n; ++i) q.items.push_back ({ Pop::Chip, { x + (float) (i % cols) * (w + 6), y + (float) (i / cols) * 33, w, 28 }, o[i], {}, id0 + i, on == i }); y += (float) ((n + cols - 1) / cols) * 33 + 6; }; chips ("Nota de tu rola", rootNames, 12, proc.program.root, 6, 0); chips ("Escala", scaleNames, 4, proc.program.scale, 2, 100); }, [this] (int id) { if (id >= 100) proc.setValue (gScale, (float) (id - 100) / 3); else proc.setValue (gRoot, (float) id / 11); }, true);
}
juce::Array<juce::File> CometEditor::userPresets() const { auto l = proc.documentsFolder().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.cometa"); l.sort(); return l; }
void CometEditor::stepPreset (int d) { const auto& l = presets(); int at = -1; for (int i = 0; i < (int) l.size(); ++i) if (U8 (l[(size_t) i].name) == proc.presetName) at = i; const int n = (int) l.size(); proc.applyPreset (at < 0 ? 0 : (at + d + n) % n); }
void CometEditor::openPresets()
{
    const RF b { 386, 50, 420, 236 }; scroll = 0; for (auto& q : presets()) if (U8 (q.name) == proc.presetName) group = q.group;
    pop.show (b, [this, b] (Pop& q)
    {
        const float x = b.getX() + 8, y = b.getY() + 8; const char* cats[6] = { presetGroups[0], presetGroups[1], presetGroups[2], presetGroups[3], "Míos", "Guardar" }; for (int i = 0; i < 6; ++i) q.items.push_back ({ Pop::Cat, { x, y + (float) i * 34 + (i > 3 ? 14.0f : 0.0f), 108, 32 }, U8 (cats[i]), {}, 1000 + i, i == group }); q.items.push_back ({ Pop::Line, { x + 4, y + 142, 100, 1 }, {}, {} }); q.items.push_back ({ Pop::Line, { x + 116, b.getY() + 1, 1, b.getHeight() - 2 }, {}, {} });
        const float lx = x + 124, lw = b.getRight() - lx - 8; int row = 0; if (group < 4) { for (int i = 0; i < (int) presets().size(); ++i) if (presets()[(size_t) i].group == group) { const auto& r = presets()[(size_t) i]; q.items.push_back ({ Pop::Preset, { lx, y + (float) row++ * 35, lw, 33 }, U8 (r.name), {}, i, U8 (r.name) == proc.presetName }); } }
        else { const auto l = userPresets(); scroll = juce::jlimit (0, std::max (0, l.size() - 5), scroll); if (l.isEmpty()) q.items.push_back ({ Pop::Label, { lx + 11, y + 8, lw, 20 }, U8 ("Aquí aparecen los que guardes"), {} }); for (int i = scroll; i < std::min (l.size(), scroll + 5); ++i) { const auto n = l[i].getFileNameWithoutExtension(); q.items.push_back ({ Pop::Preset, { lx, y + (float) row++ * 35, lw, 33 }, n, {}, 2000 + i, n == proc.presetName }); } }
    }, [this] (int id)
    {
        if (id == 1005) { pop.close(); const auto dir = proc.documentsFolder().getChildFile ("Presets"); dir.createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Guardar preset", dir.getChildFile ("Mi cometa.cometa"), "*.cometa"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) message (proc.saveUser (f.withFileExtension ("cometa")) ? U8 ("Guardado en Míos") : U8 ("No pude guardar ahí")); }); }
        else if (id >= 2000) { const auto l = userPresets(); if (id - 2000 < l.size() && ! proc.loadUser (l[id - 2000])) message (U8 ("Es de la versión anterior")); } else if (id >= 1000) { group = id - 1000; scroll = 0; } else proc.applyPreset (id);
    }, true); pop.onWheel = [this] (int d) { scroll += d; };
}
