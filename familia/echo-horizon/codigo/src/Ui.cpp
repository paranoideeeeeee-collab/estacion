#include "Ui.h"
#include "BinaryData.h"
using namespace eco;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

static juce::String upper (juce::String t) { t = t.toUpperCase(); const char* a[][2] = { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" } }; for (auto& p : a) t = t.replace (U8 (p[0]), U8 (p[1])); return t; }
double (*eco::testClock)() = nullptr;                                              // solo para grabar video en las pruebas
double eco::ahora() { return testClock != nullptr ? testClock() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
juce::Colour eco::hex (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
static juce::Path arcPath (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== tema ====================================================================
Theme eco::th;
struct AccentDef { juce::uint32 dark, light; bool neon; };
static const AccentDef accents[8] = { { 0xffa9cd, 0xee6fa6, false }, { 0x74c8f7, 0x35a5e6, false }, { 0xc3adff, 0x9272ea, false }, { 0xffb48c, 0xf08146, false },
                                      { 0xff3fa4, 0xff1f8f, true },  { 0x22e4ff, 0x00b4e0, true },  { 0x5dff6e, 0x17c53a, true },  { 0xb14dff, 0x9a24ff, true } };
juce::Colour eco::colorDe (int k, bool claro) { return hex (claro ? accents[k].light : accents[k].dark); }
void Theme::apply (bool l, int a)
{
    light = l; accent = juce::jlimit (0, 7, a); const auto& d = accents[accent];
    body1 = hex (l ? 0xf1f3f3 : 0x1e2022); body2 = hex (l ? 0xe9eced : 0x191a1c); fg = hex (l ? 0x212528 : 0xf0f1f1); dim = hex (l ? 0x5f676c : 0xa2a7aa); line = hex (l ? 0xc6cbcd : 0x44494c);
    k1 = hex (l ? 0xfbfbfa : 0x34373a); k2 = hex (l ? 0xeeefee : 0x2a2d2f); kEdge = hex (l ? 0xc3c8ca : 0x4b5054); kShadow = l ? hex (0x3c464e).withAlpha (0.22f) : juce::Colours::black.withAlpha (0.36f);
    tray = hex (l ? 0xcdd2d7 : 0x26292c); on1 = hex (l ? 0xffffff : 0xeceeef); on2 = hex (l ? 0xf3f4f5 : 0xd3d7d9); off = hex (l ? 0xe3e6e9 : 0x73797e);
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

void eco::put (juce::Graphics& g, const juce::Font& f, juce::Colour c, const juce::String& t, RF r, J j) { g.setFont (f); g.setColour (c); g.drawText (t, r, j, true); }
void eco::outline (juce::Graphics& g, RF r, juce::Colour c, float w, float rad) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * 0.5f), rad, w); }

juce::Path eco::iconPath (Icon i)                                                // en una caja de 18 x 18
{
    juce::Path p; auto poly = [&p] (std::initializer_list<PF> l, bool close = false) { bool f = true; for (auto q : l) { if (f) p.startNewSubPath (q); else p.lineTo (q); f = false; } if (close) p.closeSubPath(); };
    switch (i)
    {
        case Icon::prev: poly ({ { 11, 4 }, { 6, 9 }, { 11, 14 } }); break;
        case Icon::next: poly ({ { 7, 4 }, { 12, 9 }, { 7, 14 } }); break;
        case Icon::chevDown: poly ({ { 5, 7 }, { 9, 11 }, { 13, 7 } }); break;
        case Icon::half: p.addEllipse (2.5f, 2.5f, 13, 13); break;
        case Icon::speaker: poly ({ { 3, 7 }, { 3, 11 }, { 5.5f, 11 }, { 9, 14 }, { 9, 4 }, { 5.5f, 7 } }, true); p.addCentredArc (11, 9, 3.2f, 3.2f, 0, 0.65f, 2.5f, true); break;
        default: break;
    }
    return p;
}
void eco::drawIcon (juce::Graphics& g, Icon i, PF c, float size, juce::Colour col, float w)
{
    const float s = size / 18; auto t = juce::AffineTransform::translation (-9, -9).scaled (s).translated (c.x, c.y); g.setColour (col);
    g.strokePath (iconPath (i), juce::PathStrokeType (w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t); juce::Path f;
    if (i == Icon::half) f.addPieSegment (2.5f, 2.5f, 13, 13, 0, juce::MathConstants<float>::pi, 0);
    if (! f.isEmpty()) g.fillPath (f, t);
}

//==== piezas ==================================================================
void Btn::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); const bool over = isMouseOver() && ! faded; if (solid) { g.setColour (faded ? th.line : over ? th.acc.brighter (0.08f) : th.acc); g.fillRoundedRectangle (r, 6); put (g, fonts.at (1, 13), th.light ? juce::Colours::white : hex (0x1b1d1f), text, r); return; }
    if (on && ! quiet) { g.setColour (th.acc.withAlpha (0.14f)); g.fillRoundedRectangle (r, 6); } else if (over) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, on ? th.acc : over ? th.line.interpolatedWith (th.fg, 0.25f) : th.line, on ? 1.3f : 1); const auto c = faded ? th.dim.withAlpha (0.45f) : ! on && (lead && ! tail) && ! over ? th.dim : th.fg;
    if (text.isEmpty()) { drawIcon (g, icon, r.getCentre(), 15, c, 1.9f); return; } const auto f = fonts.at (1, 12.8f); const float tw = f.getStringWidthFloat (text); if (lead) { const float w = tw + 20 + (tail ? 14 : 0); float x = r.getCentreX() - w / 2; drawIcon (g, icon, { x + 6, r.getCentreY() }, 14.5f, c, 1.8f); put (g, f, c, text, { x + 20, r.getY(), tw + 2, r.getHeight() }, J::centredLeft); if (tail) drawIcon (g, Icon::chevDown, { x + 20 + tw + 9, r.getCentreY() + 0.5f }, 12, c, 2.2f); return; }
    const float extra = (led >= 0 ? 14.0f : 0) + (icon != Icon::none ? 15.0f : 0); float x = r.getCentreX() - (std::min (tw, r.getWidth() - 12) + extra) / 2; if (led >= 0) { g.setColour (th.line.interpolatedWith (th.acc, led)); g.fillEllipse (x, r.getCentreY() - 3.5f, 7, 7); x += 14; } put (g, f, c, text, { x, r.getY(), std::min (tw + 1, r.getRight() - x - 4), r.getHeight() }, J::centredLeft); if (icon != Icon::none) drawIcon (g, icon, { x + tw + 10, r.getCentreY() + 0.5f }, 12, c, 2.2f);
}
Dial::Dial (Fonts& f, juce::String n, int dest, float size) : destino (dest), D (size), fonts (f), label (std::move (n)) { setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); setMouseDragSensitivity (210); setPopupMenuEnabled (false); setWantsKeyboardFocus (false); }
void Dial::apunta (juce::RangedAudioParameter* p, double centro, double paso) { attach.reset(); zero = centro; stepTo = paso; attach = std::make_unique<juce::SliderParameterAttachment> (*p, *this); setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); repaint(); }
void Interruptor::paint (juce::Graphics& g) { const auto r = getLocalBounds().toFloat(); const bool o = isMouseOver(); if (on || o) { g.setColour (on ? th.acc.withAlpha (0.14f) : th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, on ? th.acc : o ? th.line.interpolatedWith (th.fg, 0.25f) : th.line, on ? 1.3f : 1); const float y = r.getCentreY() - 7.5f; g.setColour (on ? th.acc : th.line); g.fillRoundedRectangle (11, y, 26, 15, 7.5f); g.setColour (th.light ? juce::Colours::white : on ? hex (0x1f2123) : hex (0xb9bdbf)); g.fillEllipse (11 + (on ? 13.1f : 2.1f), y + 2.1f, 10.8f, 10.8f); put (g, fonts.at (1, 12.8f), on ? th.fg : th.dim, text, r.withTrimmedLeft (46).withTrimmedRight (24), J::centredLeft); drawIcon (g, Icon::chevDown, { r.getRight() - 14, r.getCentreY() + 0.5f }, 12.5f, on ? th.fg : th.dim, 2.0f); }
void Aprieta::paint (juce::Graphics& g) { auto r = getLocalBounds().toFloat().reduced (12); if (brillo > 0) for (int i = 1; i < 4; ++i) { const float p = 0.75f + 0.25f * std::sin (fase * 7 - (float) i); g.setColour (th.acc.withAlpha (0.30f / (float) i * brillo * p)); g.drawRoundedRectangle (r.expanded ((float) i * 3.6f * brillo), 8 + (float) i * 3.2f, 2); } g.setColour (isMouseOver() && brillo < 0.1f ? th.acc.brighter (0.08f) : th.acc.darker (0.14f * brillo)); g.fillRoundedRectangle (r, 8); put (g, fonts.at (2, 16), th.light ? juce::Colours::white : hex (0x1b1d1f), text, r); }
double Dial::snapValue (double v, DragMode) { if (! fine && zero > getMinimum() && zero < getMaximum() && std::abs (v - zero) < 0.022 * (getMaximum() - getMinimum())) return zero; return stepTo > 0 ? std::round (v / stepTo) * stepTo : v; }
void Dial::paint (juce::Graphics& g)
{
    const bool big = D > 60; const float w = (float) getWidth(), R = D / 2, x = w / 2, y = (big ? 22.0f : 19.0f) + R; const float a0 = -2.35619f, a1 = 2.35619f, a = a0 + (float) valueToProportionOfLength (getValue()) * (a1 - a0), from = a0 + (float) valueToProportionOfLength (zero) * (a1 - a0); const bool over = isMouseOverOrDragging() && ! faded; g.setOpacity (1.0f);
    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f); g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1); const auto acc = faded ? th.line : th.acc;
    { const float t = big ? 11.0f : 5.0f, h = big ? 8.0f : 4.8f, k = big ? 3.6f : 2.5f; juce::Path p; p.addRoundedRectangle (-k / 2, -R + t, k, h, k * 0.45f); g.setColour (acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }
    if (waiting) { juce::Path c, d; c.addEllipse (x - R - 4, y - R - 4, D + 8, D + 8); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.6f).createDashedStroke (d, c, dash, 2); g.setColour (th.acc); g.fillPath (d); } else if (std::abs (a - from) > 0.03f && ! faded) { g.setColour (acc); g.strokePath (arcPath (x, y, R + (big ? 3.2f : 2.2f), std::min (a, from), std::max (a, from)), juce::PathStrokeType (big ? 2.0f : 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    if (baja > 0.02f && ! faded) { g.setColour (th.acc.withAlpha (0.5f)); g.strokePath (arcPath (x, y, R + 5.4f, a0, a0 + (a - a0) * std::min (1.0f, baja)), juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } const int cc = cual ? cual() : -1; const bool showCC = cc >= 0 && ahora() < ccUntil; put (g, fonts.at (1, big ? 12.0f : 10.0f, big ? 0.045f : 0.02f), faded ? th.dim.withAlpha (0.55f) : th.fg, upper (label), { 0, 0, w, 15 }); if (faded) { put (g, fonts.at (0, 12), th.dim.withAlpha (0.6f), "apagado", { 0, y + R + 4, w, 17 }); return; } const auto val = waiting ? juce::String (big ? U8 ("Mueve algo…") : U8 ("Mueve…")) : showCC ? "CC " + juce::String (cc) : show ? show (getValue()) : juce::String (getValue(), 1); put (g, fonts.at (waiting || showCC ? 1 : 0, big ? 14.0f : 12.0f), waiting || showCC ? th.acc : over ? th.fg : th.dim, val, { 0, y + R + (big ? 7.0f : 4.0f), w, 17 });
}
void VolumeBar::tick() { const float l = proc.motor.nivel.load(), m = juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (l, -60.0f) / 48.0f), old = meter, v = proc.dame (Volumen); if (l > 0.985f) hot = ahora() + 0.4; meter = m > meter ? m : meter + (m - meter) * 0.2f; if (std::abs (old - meter) > 0.003f || std::abs (v - shown) > 1e-4f) { shown = v; repaint(); } }
void VolumeBar::paint (juce::Graphics& g)
{
    const float v = proc.dame (Volumen), y = (float) getHeight() / 2, a = 21, w = len(); drawIcon (g, Icon::speaker, { 8, y }, 15, th.dim); g.setColour (th.line); g.fillRoundedRectangle (a, y - 2, w, 4, 2); if (meter > 0.01f) { g.setColour (ahora() < hot ? hex (0xff5a4d) : th.acc); g.fillRoundedRectangle (a, y - 2, std::max (4.0f, w * meter), 4, 2); }
    const float x = a + w * v; g.setColour (th.kShadow); g.fillEllipse (x - 6.5f, y - 5, 13, 13); g.setGradientFill ({ th.k1.brighter (th.light ? 0.0f : 0.25f), x, y - 6, th.k2.brighter (th.light ? 0.0f : 0.2f), x, y + 6, false }); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (waiting ? th.acc : th.kEdge); g.drawEllipse (x - 6, y - 6, 12, 12, waiting ? 1.6f : 1);
}
void VolumeBar::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } dragging = true; proc.param (Volumen)->beginChangeGesture(); mouseDrag (e); }
void VolumeBar::mouseDrag (const juce::MouseEvent& e) { if (dragging) { proc.param (Volumen)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - 21) / len())); repaint(); } }
void VolumeBar::mouseUp (const juce::MouseEvent&) { if (dragging) proc.param (Volumen)->endChangeGesture(); dragging = false; }
//==== cristal =================================================================
float eco::hash01 (int a, int b) { juce::uint32 h = (juce::uint32) a * 374761393u + (juce::uint32) b * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; h = (h ^ (h >> 16)) * 2246822519u; return (float) ((h ^ (h >> 15)) & 0xffff) / 65535.0f; }
void eco::lcdFrame (juce::Graphics& g, RF f) { g.setColour (th.kShadow.withMultipliedAlpha (0.5f)); g.fillRoundedRectangle (f.translated (0, 2), 14); g.setColour (th.frame); g.fillRoundedRectangle (f, 14); g.setColour (hex (0x17181a)); g.fillRoundedRectangle (f.reduced (4), 10); }
void Lcd::glass (juce::Graphics& b, RF r, float cell)
{
    juce::ColourGradient gr (hex (0xb9dfcd), r.getX(), r.getY(), hex (0xa3ccb8), r.getX() + r.getWidth() * 0.42f, r.getY() + r.getHeight() * 1.05f, false); gr.addColour (0.55, hex (0xaed6c3)); b.setGradientFill (gr); b.fillRect (r); if (cell > 0) { b.setColour (hex (0x1e3c30).withAlpha (0.03f)); const int w = juce::roundToInt (r.getWidth() / cell), h = juce::roundToInt (r.getHeight() / cell); juce::RectangleList<float> l; for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) l.addWithoutMerging ({ r.getX() + (float) i * cell, r.getY() + (float) j * cell, cell * 0.88f, cell * 0.88f }); b.fillRectList (l); }
}
static void topShade (juce::Graphics& b, RF r) { b.setGradientFill ({ hex (0x08140f).withAlpha (0.13f), 0, r.getY(), hex (0x08140f).withAlpha (0.0f), 0, r.getY() + 14, false }); b.fillRect (r.withHeight (14)); }
void Lcd::star (float fx, float fy, float z, bool inGrey) { const int x = juce::roundToInt (fx), y = juce::roundToInt (fy), n = (int) z; auto d = [&] (int a, int b, float q) { if (inGrey) grey (a, b, q); else ink (a, b, q); }; d (x, y, 1); for (int k = 1; k <= n; ++k) { const float q = k > 1 ? (1 - (float) (k - 1) / z) * 0.95f : 0.98f; d (x + k, y, q); d (x - k, y, q); d (x, y + k, q); d (x, y - k, q); } if (z >= 3) for (int a : { -1, 1 }) for (int b : { -1, 1 }) d (x + a, y + b, 0.62f); }
void Lcd::line (float x0, float y0, float x1, float y1, float a, int step, int margin) { const int n = (int) std::max (std::abs (x1 - x0), std::abs (y1 - y0)); for (int i = margin; i <= n - margin; i += step) { const float t = (float) i / (float) std::max (1, n); ink (juce::roundToInt (x0 + (x1 - x0) * t), juce::roundToInt (y0 + (y1 - y0) * t), a); } }
static void cellRect (juce::Image::BitmapData& d, float x, float y, float w, float h, juce::Colour c, float a)
{
    const int x0 = std::max (0, (int) x), y0 = std::max (0, (int) y), x1 = std::min (d.width, (int) std::ceil (x + w)), y1 = std::min (d.height, (int) std::ceil (y + h)); const int cr = c.getRed(), cg = c.getGreen(), cb = c.getBlue();
    for (int j = y0; j < y1; ++j) { const float fy = std::min ((float) j + 1, y + h) - std::max ((float) j, y); auto* p = reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x0, j)); for (int i = x0; i < x1; ++i, ++p) { const int al = (int) (256 * a * fy * (std::min ((float) i + 1, x + w) - std::max ((float) i, x))); p->setARGB (255, (juce::uint8) (p->getRed() + (((cr - p->getRed()) * al) >> 8)), (juce::uint8) (p->getGreen() + (((cg - p->getGreen()) * al) >> 8)), (juce::uint8) (p->getBlue() + (((cb - p->getBlue()) * al) >> 8))); } }
}
void Lcd::paint (juce::Graphics& g, PF at)
{
    const RF full { 0, 0, (float) W * C, (float) H * C }; const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); if (std::abs (sc - scale) > 0.001f) { scale = sc; back = juce::Image (juce::Image::ARGB, juce::roundToInt (full.getWidth() * sc), juce::roundToInt (full.getHeight() * sc), true, juce::SoftwareImageType()); frame = back.createCopy(); juce::Graphics b (back); b.addTransform (juce::AffineTransform::scale (sc)); glass (b, full, sc >= 0.9f ? C : 0); topShade (b, full); }
    { juce::Image::BitmapData d (frame, juce::Image::BitmapData::readWrite), b (back, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const auto dark = hex (0x141d19), grey2 = hex (0x6f9482); for (int pass = 0; pass < 2; ++pass) { const auto& f = pass ? V : G; for (int j = 0; j < H; ++j) for (int i = 0; i < W; ++i) if (const float a = f[(size_t) (j * W + i)]; a > 0.06f) { const float q = a >= 1.1f ? C * 0.955f : std::max (C * 0.22f, C * 0.92f * std::min (1.0f, a)), o = (C - q) / 2; cellRect (d, ((float) i * C + o) * sc, ((float) j * C + o) * sc, q * sc, q * sc, pass ? dark : grey2, pass ? 1.0f : 0.95f); } } }
    juce::Path round; round.addRoundedRectangle (full.withPosition (at), 4.5f); g.saveState(); g.reduceClipRegion (round); g.drawImageTransformed (frame, juce::AffineTransform::scale (1 / scale).translated (at.x, at.y)); g.restoreState();
}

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
            case Chip: if (t.on || h) { g.setColour (t.on ? tint : th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (t.r, 6); } outline (g, t.r, t.on ? th.acc : th.line, t.on ? 1.3f : 1); { auto f = fonts.at (1, 12.5f); if (const float w = f.getStringWidthFloat (t.a), mx = t.r.getWidth() - 12; w > mx) f = f.withPointHeight (f.getHeightInPoints() * mx / w); put (g, f, th.fg, t.a, t.r); } break;
            case Swatch: g.setColour (t.c); g.fillEllipse (t.r); if (t.on || h) { g.setColour (t.on ? th.fg : th.dim); g.drawEllipse (t.r.expanded (3.4f), t.on ? 2.0f : 1.2f); } break;
            case Label: put (g, fonts.at (0, 12), th.dim, t.a, t.r, J::centredLeft); break;
            case Line: g.setColour (th.line); g.fillRect (t.r); break;
        }
    }
}


