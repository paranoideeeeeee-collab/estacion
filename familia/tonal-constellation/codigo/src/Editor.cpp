#include "Editor.h"
#include "Marca.h"
#include "BinaryData.h"
using namespace tonal;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

static juce::String upper (juce::String t) { t = t.toUpperCase(); const char* a[][2] = { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" } }; for (auto& p : a) t = t.replace (U8 (p[0]), U8 (p[1])); return t; }
double (*tonal::testClock)() = nullptr;                                              // solo para grabar video en las pruebas
double tonal::ahora() { return testClock != nullptr ? testClock() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
juce::Colour tonal::hex (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
static juce::Path arcPath (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== tema ====================================================================
Theme tonal::th;
struct AccentDef { juce::uint32 dark, light; bool neon; };
static const AccentDef accents[8] = { { 0xffa9cd, 0xee6fa6, false }, { 0x74c8f7, 0x35a5e6, false }, { 0xc3adff, 0x9272ea, false }, { 0xffb48c, 0xf08146, false },
                                      { 0xff3fa4, 0xff1f8f, true },  { 0x22e4ff, 0x00b4e0, true },  { 0x5dff6e, 0x17c53a, true },  { 0xb14dff, 0x9a24ff, true } };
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

void tonal::put (juce::Graphics& g, const juce::Font& f, juce::Colour c, const juce::String& t, RF r, J j) { g.setFont (f); g.setColour (c); g.drawText (t, r, j, true); }
void tonal::outline (juce::Graphics& g, RF r, juce::Colour c, float w, float rad) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * 0.5f), rad, w); }

juce::Path tonal::iconPath (Icon i)                                                // en una caja de 18 x 18
{
    juce::Path p; auto poly = [&p] (std::initializer_list<PF> l, bool close = false) { bool f = true; for (auto q : l) { if (f) p.startNewSubPath (q); else p.lineTo (q); f = false; } if (close) p.closeSubPath(); };
    switch (i)
    {
        case Icon::prev: poly ({ { 11, 4 }, { 6, 9 }, { 11, 14 } }); break;
        case Icon::next: poly ({ { 7, 4 }, { 12, 9 }, { 7, 14 } }); break;
        case Icon::mic: p.addRoundedRectangle (6.4f, 2, 5.2f, 9, 2.6f); p.addCentredArc (9, 8.6f, 5, 5, 0, 1.5708f, 4.7124f, true); poly ({ { 9, 13.6f }, { 9, 16.2f } }); break;
        case Icon::arrow: poly ({ { 4, 3 }, { 4, 14 }, { 7.2f, 11.2f }, { 9.3f, 15.2f }, { 11.2f, 14.2f }, { 9.2f, 10.4f }, { 13.2f, 10.2f } }, true); break;
        case Icon::pencil: poly ({ { 3.5f, 14.5f }, { 4.3f, 11.2f }, { 12, 3.5f }, { 14.5f, 6 }, { 6.8f, 13.7f } }, true); break;
        case Icon::cut: poly ({ { 9, 2.5f }, { 9, 15.5f } }); poly ({ { 5.5f, 6 }, { 2.5f, 9 }, { 5.5f, 12 } }); poly ({ { 12.5f, 6 }, { 15.5f, 9 }, { 12.5f, 12 } }); break;
        case Icon::join: poly ({ { 2.5f, 9 }, { 15.5f, 9 } }); poly ({ { 4.5f, 5.5f }, { 8, 9 }, { 4.5f, 12.5f } }); poly ({ { 13.5f, 5.5f }, { 10, 9 }, { 13.5f, 12.5f } }); break;
        case Icon::undo: case Icon::redo: { const bool u = i == Icon::undo; auto F = [u] (float x) { return u ? x : 18 - x; }; poly ({ { F (6.5f), 3.5f }, { F (3.5f), 6.5f }, { F (6.5f), 9.5f } }); p.startNewSubPath (F (3.5f), 6.5f); p.lineTo (F (10.5f), 6.5f); p.cubicTo (F (15.3f), 6.5f, F (15.3f), 13.3f, F (10.5f), 13.3f); p.lineTo (F (7), 13.3f); break; }
        case Icon::minus: poly ({ { 4.5f, 9 }, { 13.5f, 9 } }); break;
        case Icon::plus: poly ({ { 4.5f, 9 }, { 13.5f, 9 } }); poly ({ { 9, 4.5f }, { 9, 13.5f } }); break;
        case Icon::curve: p.startNewSubPath (2.5f, 12.5f); p.cubicTo (5, 3, 7.5f, 3.5f, 9.5f, 9); p.cubicTo (11, 13.5f, 13, 13, 15.5f, 7.5f); break;
        case Icon::magnet: p.startNewSubPath (4.5f, 6.5f); p.lineTo (4.5f, 9.5f); p.cubicTo (4.5f, 15.6f, 13.5f, 15.6f, 13.5f, 9.5f); p.lineTo (13.5f, 6.5f); break;
        case Icon::chevDown: poly ({ { 5, 7 }, { 9, 11 }, { 13, 7 } }); break;
        case Icon::half: p.addEllipse (2.5f, 2.5f, 13, 13); break;
        case Icon::speaker: poly ({ { 3, 7 }, { 3, 11 }, { 5.5f, 11 }, { 9, 14 }, { 9, 4 }, { 5.5f, 7 } }, true); p.addCentredArc (11, 9, 3.2f, 3.2f, 0, 0.65f, 2.5f, true); break;
        default: break;
    }
    return p;
}
void tonal::drawIcon (juce::Graphics& g, Icon i, PF c, float size, juce::Colour col, float w)
{
    const float s = size / 18; auto t = juce::AffineTransform::translation (-9, -9).scaled (s).translated (c.x, c.y); g.setColour (col);
    g.strokePath (iconPath (i), juce::PathStrokeType (w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t); juce::Path f;
    if (i == Icon::pixels) for (auto q : { PF (0, 2), PF (1, 1), PF (1, 2), PF (2, 0), PF (2, 1), PF (3, 1), PF (3, 2) }) f.addRectangle (1.2f + q.x * 4.3f, 3.2f + q.y * 4.3f, 3.4f, 3.4f);
    if (i == Icon::magnet) { g.setColour (th.acc); g.fillPath ([] { juce::Path m2; m2.addRectangle (3.2f, 2.8f, 2.6f, 2.6f); m2.addRectangle (12.2f, 2.8f, 2.6f, 2.6f); return m2; }(), t); g.setColour (col); }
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
void Tab::paint (juce::Graphics& g)
{
    const RF r = getLocalBounds().toFloat(); if (selected) { g.setColour (th.acc.withAlpha (0.14f)); g.fillRoundedRectangle (r, 6); } outline (g, r, selected ? th.acc : th.line, selected ? 1.3f : 1); put (g, fonts.at (1, 13), selected ? th.fg : th.dim, text, r.withTrimmedLeft (14), J::centredLeft);
    const float x = r.getRight() - 36, y = r.getCentreY() - 7.5f; const bool on = shown > 0.5f; g.setColour (on ? th.acc : th.line); g.fillRoundedRectangle (x, y, 26, 15, 7.5f); g.setColour (th.light ? juce::Colours::white : on ? hex (0x1f2123) : hex (0xb9bdbf)); g.fillEllipse (x + (on ? 13.1f : 2.1f), y + 2.1f, 10.8f, 10.8f);
}
void Dial::init() { setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); setMouseDragSensitivity (210); setPopupMenuEnabled (false); setWantsKeyboardFocus (false); }
Dial::Dial (TonalProcessor& p, Fonts& f, int prm, float size) : param (prm), D (size), proc (&p), fonts (f), label (specs()[(size_t) prm].name) { init(); attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, specs()[(size_t) prm].id, *this); setDoubleClickReturnValue (true, specs()[(size_t) prm].def); zero = prm == Vibrato ? 1 : prm == Formant ? 0 : specs()[(size_t) prm].lo; show = [prm] (double v) { return showValue (prm, (float) v); }; if (prm == Formant) stepTo = 0.1; if (prm == Speed || prm == Tolerance) stepTo = 1; }
Dial::Dial (Fonts& f, juce::String n, float lo, float hi, float def, float size) : param (-1), D (size), fonts (f), label (std::move (n)) { init(); setRange (lo, hi); setDoubleClickReturnValue (true, def); zero = def; setValue (def, juce::dontSendNotification); }
double Dial::snapValue (double v, DragMode) { if (! fine && zero > getMinimum() && zero < getMaximum() && std::abs (v - zero) < 0.022 * (getMaximum() - getMinimum())) return zero; return stepTo > 0 ? std::round (v / stepTo) * stepTo : v; }
void Dial::paint (juce::Graphics& g)
{
    const bool big = D > 60; const float w = (float) getWidth(), R = D / 2, x = w / 2, y = (big ? 22.0f : 19.0f) + R; const float a0 = -2.35619f, a1 = 2.35619f, a = a0 + (float) valueToProportionOfLength (getValue()) * (a1 - a0), from = a0 + (float) valueToProportionOfLength (zero) * (a1 - a0); const bool over = isMouseOverOrDragging() && ! faded; g.setOpacity (1.0f);
    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f); g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1); const auto acc = faded ? th.line : th.acc;
    { const float t = big ? 11.0f : 5.0f, h = big ? 8.0f : 4.8f, k = big ? 3.6f : 2.5f; juce::Path p; p.addRoundedRectangle (-k / 2, -R + t, k, h, k * 0.45f); g.setColour (acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }
    if (waiting) { juce::Path c, d; c.addEllipse (x - R - 4, y - R - 4, D + 8, D + 8); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.6f).createDashedStroke (d, c, dash, 2); g.setColour (th.acc); g.fillPath (d); } else if (std::abs (a - from) > 0.03f && ! faded) { g.setColour (acc); g.strokePath (arcPath (x, y, R + (big ? 3.2f : 2.2f), std::min (a, from), std::max (a, from)), juce::PathStrokeType (big ? 2.0f : 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    const int cc = proc != nullptr ? proc->ccFor (param) : -1; const bool showCC = cc >= 0 && ahora() < ccUntil; put (g, fonts.at (1, big ? 12.0f : 10.0f, big ? 0.045f : 0.02f), faded ? th.dim.withAlpha (0.55f) : th.fg, upper (label), { 0, 0, w, 15 }); if (faded) return; const auto val = waiting ? juce::String (big ? U8 ("Mueve algo…") : U8 ("Mueve…")) : showCC ? "CC " + juce::String (cc) : show ? show (getValue()) : juce::String (getValue(), 1); put (g, fonts.at (waiting || showCC ? 1 : 0, big ? 14.0f : 12.0f), waiting || showCC ? th.acc : over ? th.fg : th.dim, val, { 0, y + R + (big ? 7.0f : 4.0f), w, 17 });
}
void VolumeBar::tick() { const float l = proc.engine.uiLevel.load(), m = juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (l, -60.0f) / 48.0f), old = meter, v = proc.getParam (Volume); if (l > 0.985f) hot = ahora() + 0.4; meter = m > meter ? m : meter + (m - meter) * 0.2f; if (std::abs (old - meter) > 0.003f || std::abs (v - shown) > 1e-4f) { shown = v; repaint(); } }
void VolumeBar::paint (juce::Graphics& g)
{
    const float v = proc.getParam (Volume), y = (float) getHeight() / 2, a = 21, w = len(); drawIcon (g, Icon::speaker, { 8, y }, 15, th.dim); g.setColour (th.line); g.fillRoundedRectangle (a, y - 2, w, 4, 2); if (meter > 0.01f) { g.setColour (ahora() < hot ? hex (0xff5a4d) : th.acc); g.fillRoundedRectangle (a, y - 2, std::max (4.0f, w * meter), 4, 2); }
    const float x = a + w * v; g.setColour (th.kShadow); g.fillEllipse (x - 6.5f, y - 5, 13, 13); g.setGradientFill ({ th.k1.brighter (th.light ? 0.0f : 0.25f), x, y - 6, th.k2.brighter (th.light ? 0.0f : 0.2f), x, y + 6, false }); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (waiting ? th.acc : th.kEdge); g.drawEllipse (x - 6, y - 6, 12, 12, waiting ? 1.6f : 1);
}
void VolumeBar::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } dragging = true; proc.apvts.getParameter (specs()[Volume].id)->beginChangeGesture(); mouseDrag (e); }
void VolumeBar::mouseDrag (const juce::MouseEvent& e) { if (dragging) { proc.apvts.getParameter (specs()[Volume].id)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - 21) / len())); repaint(); } }
void VolumeBar::mouseUp (const juce::MouseEvent&) { if (dragging) proc.apvts.getParameter (specs()[Volume].id)->endChangeGesture(); dragging = false; }
void Bar::paint (juce::Graphics& g) { const float y = (float) getHeight() / 2, a = 58, w = (float) getWidth() - 64, x = a + w * value; put (g, fonts.at (0, 12), isMouseOverOrDragging() ? th.fg : th.dim, isMouseButtonDown() ? juce::String (juce::roundToInt (value * 100)) + " %" : name, { 0, 0, 56, (float) getHeight() }, J::centredLeft); g.setColour (th.line); g.fillRoundedRectangle (a, y - 2, w, 4, 2); g.setColour (th.acc); g.fillRoundedRectangle (a, y - 2, std::max (4.0f, w * value), 4, 2); g.setColour (th.kShadow); g.fillEllipse (x - 6.5f, y - 5, 13, 13); g.setGradientFill ({ th.k1.brighter (th.light ? 0.0f : 0.25f), x, y - 6, th.k2.brighter (th.light ? 0.0f : 0.2f), x, y + 6, false }); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (th.kEdge); g.drawEllipse (x - 6, y - 6, 12, 12, 1); }
static constexpr int whites[7] = { 0, 2, 4, 5, 7, 9, 11 }, blackAt[5] = { 1, 2, 4, 5, 6 }, blackPc[5] = { 1, 3, 6, 8, 10 };
int Keys::at (PF p) const { const float w = ((float) getWidth() - 10) / 7; if (p.y > 3 && p.y < 5 + ((float) getHeight() - 10) * 0.58f) for (int i = 0; i < 5; ++i) if (std::abs (p.x - (5 + (float) blackAt[i] * w)) < w * 0.31f) return blackPc[i]; const int k = (int) ((p.x - 5) / w); return p.x > 5 && k < 7 && p.y > 3 ? whites[k] : -1; }
void Keys::paint (juce::Graphics& g)
{
    const float w = ((float) getWidth() - 10) / 7, h = (float) getHeight(); const auto m = proc.mask.load(); g.setColour (th.tray); g.fillRoundedRectangle (getLocalBounds().toFloat(), 9);
    for (int i = 0; i < 7; ++i) { const int k = whites[i]; const bool o = (m >> k) & 1u, s = k == now; const RF r { 6 + (float) i * w, 5, w - 2, h - 10 }; g.setGradientFill (s ? juce::ColourGradient (th.acc, 0, 5, th.acc, 0, h, false) : juce::ColourGradient (o ? th.keyB : th.on2, 0, 5, o ? th.keyA : th.on1, 0, h, false)); g.fillRoundedRectangle (r, 4); if (k == over) { g.setColour (juce::Colours::black.withAlpha (0.05f)); g.fillRoundedRectangle (r, 4); } put (g, fonts.at (1, 10), o ? hex (0x212528) : hex (0x8b9398), specs()[Root].options[k], { r.getX(), h - 24, r.getWidth(), 14 }); }
    for (int i = 0; i < 5; ++i) { const int k = blackPc[i]; const bool o = (m >> k) & 1u, s = k == now; const RF r { 5 + (float) blackAt[i] * w - w * 0.29f, 5, w * 0.58f, (h - 10) * 0.57f }; g.setColour (th.tray); g.fillRoundedRectangle (r.expanded (2, 2), 5); g.setColour (s ? th.acc : o ? th.keyA : th.off); g.fillRoundedRectangle (r, 4); if (k == over) { g.setColour (juce::Colours::black.withAlpha (0.08f)); g.fillRoundedRectangle (r, 4); } }
}

//==== cristal =================================================================
float tonal::hash01 (int a, int b) { juce::uint32 h = (juce::uint32) a * 374761393u + (juce::uint32) b * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; h = (h ^ (h >> 16)) * 2246822519u; return (float) ((h ^ (h >> 15)) & 0xffff) / 65535.0f; }
void tonal::lcdFrame (juce::Graphics& g, RF f) { g.setColour (th.kShadow.withMultipliedAlpha (0.5f)); g.fillRoundedRectangle (f.translated (0, 2), 14); g.setColour (th.frame); g.fillRoundedRectangle (f, 14); g.setColour (hex (0x17181a)); g.fillRoundedRectangle (f.reduced (4), 10); }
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

//==== Auto: la constelacion ===================================================
void Sky::tick (double t)
{
    const float dt = (float) juce::jlimit (0.0, 0.25, t - last); last = t; auto& e = proc.engine; const float lv = std::min (1.0f, std::pow (e.uiLevel.load() * 1.6f, 0.6f)); level += (lv - level) * (lv > level ? 0.6f : 0.25f); const float in = e.uiIn.load(), out = e.uiOut.load(); const bool sing = in > 0 && out > 0 && lv > 0.05f; const int nt = sing ? juce::roundToInt (out) : -1; const int nn = sing ? (e.uiNote.load() > 0 ? juce::roundToInt (e.uiNote.load()) : nt) : -1; soundingNote = sing ? ((nn % 12) + 12) % 12 : -1;
    if (sing) { const int a = juce::roundToInt (in), c = juce::roundToInt ((in - (float) a) * 100); heard = noteName (a) + (c == 0 ? juce::String() : (c > 0 ? " +" : U8 (" −")) + juce::String (std::abs (c))); sung = noteName (nn); quiet = 0; } else { quiet += dt; if (quiet > 1.2) { heard = {}; sung = {}; } }
    // solo avanza mientras hay voz: al terminar, la constelacion se queda dibujada
    if (quiet < 0.5) { carry += dt / 0.0333; while (carry >= 1) { carry -= 1; past.erase (past.begin()); past.push_back ({ sing ? in : 0, sing ? out : 0, level, nn, sing && nn != before }); if (sing) before = nn; else if (quiet > 0.08) before = -1; } }
    float lo = 999, hi = -999; for (auto& s : past) if (s.out > 0) { lo = std::min ({ lo, s.out, s.in }); hi = std::max ({ hi, s.out, s.in }); } if (hi > lo - 1 && hi > 0) { const float want = 0.5f * (lo + hi), need = (float) (CH - 16) / std::max (6.0f, hi - lo + 3); const float r = need >= 4 ? 4.0f : need >= 3 ? 3.0f : 2.0f; if (std::abs (want - centre) > 2.5f || r != rows) centre += (want - centre) * std::min (1.0f, dt * 2.2f); if (r < rows || (r > rows && quiet > 0.3)) rows = r; }
    repaint();
}
void Sky::paint (juce::Graphics& g)
{
    auto& L = lcd; L.clear(); const auto mask = proc.mask.load(); const int root = juce::roundToInt (proc.getParam (Root)); const float t = (float) last; const float R = rows; const int span = (int) ((float) CH / R); auto y = [&] (float m) { return (float) (CH - 6) * 0.5f - (m - centre) * R; };
    const int m0 = (int) std::floor (centre) - span / 2 - 1, m1 = m0 + span + 3; for (int m = m0; m <= m1; ++m) { const int pc = ((m % 12) + 12) % 12; if ((mask >> pc) & 1u) { const int r = juce::roundToInt (y ((float) m)); for (int i = 2; i < CW; i += 4) L.grey (i, r, pc == root ? 0.36f : 0.24f); } }
    for (int k = 0; k < 200; ++k) { const int x = (int) (hash01 (k, 1) * CW), r = (int) (hash01 (k, 2) * CH); L.grey (x, r, 0.18f + 0.3f * hash01 (k, 3)); } for (int k = 0; k < 17; ++k) { const int x = (int) (hash01 (k, 7) * CW), r = (int) (hash01 (k, 8) * (CH - 14)); const float z = (0.40f + 0.35f * hash01 (k, 9)) * (0.75f + 0.35f * std::sin (t * (0.7f + hash01 (k, 10)) + 9 * hash01 (k, 11))); L.grey (x, r, z); for (auto q : { juce::Point<int> (1, 0), { -1, 0 }, { 0, 1 }, { 0, -1 } }) L.grey (x + q.x, r + q.y, z * 0.42f); }
    const int fin = CW - 16; auto col = [&] (int i) { return (float) (fin - (int) past.size() + 1 + i); }; for (int i = 0; i < (int) past.size(); ++i) { const auto& s = past[(size_t) i]; const int x = (int) col (i); if (x < 0) continue; const int n = (int) (s.level * 7); for (int k = 0; k <= n; ++k) L.grey (x, CH - 2 - k, k < n ? 0.42f : 0.2f); if (s.in > 0) { const int r = juce::roundToInt (y (s.in)); L.grey (x, r, 0.80f); L.grey (x, r + 1, 0.42f); } }
    float px = -1, py = 0; int pn = -1; auto join = [&] (int i) { const auto& s = past[(size_t) i]; if (pn >= 0 && col (i) - px < 26) L.line (px, py, col (i), y ((float) s.note), 0.55f, 2, 1); }; for (int i = 0; i < (int) past.size(); ++i)
    {
        const auto& s = past[(size_t) i]; if (s.out <= 0) continue; int len = 0; if (s.first) while (i + len < (int) past.size() && len < 4 && past[(size_t) (i + len)].note == s.note) ++len; const bool isStar = s.first && (len >= 4 || i + len >= (int) past.size()); if (isStar) join (i); const int x = (int) col (i), r = juce::roundToInt (y (s.out)); if (i > 0 && past[(size_t) i - 1].out > 0) { const int r0 = juce::roundToInt (y (past[(size_t) i - 1].out)); if (std::abs (r0 - r) > 1) for (int q = std::min (r, r0) + 1; q < std::max (r, r0); ++q) L.ink (x, q, 0.8f); } L.ink (x, r, 1.1f); L.ink (x, r + 1, 0.25f + 0.7f * s.level); L.ink (x, r - 1, 0.12f + 0.6f * s.level); if (isStar) { float top = 0; for (int k = i; k < std::min ((int) past.size(), i + 8); ++k) top = std::max (top, past[(size_t) k].level); L.star ((float) x, y ((float) s.note), 3 + std::round (4 * top)); } px = col (i); py = r; if (isStar || pn < 0 || ! s.first) pn = s.note;
    }
    if (const auto& s = past.back(); s.out > 0) L.star (col ((int) past.size() - 1), y (s.out), 6 + 2 * std::sin (t * 5));
    const RF f { 36, 0, (float) CW * 4 + 20, (float) CH * 4 + 20 }; lcdFrame (g, f); L.paint (g, { f.getX() + 10, 10 }); const auto lit = soundingNote; for (int m = m0; m <= m1; ++m) { const float ly = 10 + y ((float) m) * 4 + 2; if (ly < 14 || ly > (float) CH * 4 + 6) continue; const int pc = ((m % 12) + 12) % 12; const bool k = (mask >> pc) & 1u, on = pc == lit && past.back().out > 0 && std::abs (past.back().out - (float) m) < 1.5f; if (R < 4 && ! (k && (pc == root || R > 2.5f)) && ! on) continue; put (g, fonts.at (on ? 2 : k ? 1 : 0, k ? 10.0f : 9.0f), on ? th.acc : k ? th.fg : th.dim.withAlpha (0.55f), pc == root || on || R < 3 ? noteName (m) : specs()[Root].options[pc], { 0, ly - 7, 31, 14 }, J::centredRight); }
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
            case Chip: if (t.on || h) { g.setColour (t.on ? tint : th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (t.r, 6); } outline (g, t.r, t.on ? th.acc : th.line, t.on ? 1.3f : 1); put (g, fonts.at (1, 12.5f), th.fg, t.a, t.r); break;
            case Swatch: g.setColour (t.c); g.fillEllipse (t.r); if (t.on || h) { g.setColour (t.on ? th.fg : th.dim); g.drawEllipse (t.r.expanded (3.4f), t.on ? 2.0f : 1.2f); } break;
            case Label: put (g, fonts.at (0, 12), th.dim, t.a, t.r, J::centredLeft); break;
            case Line: g.setColour (th.line); g.fillRect (t.r); break;
        }
    }
}


//==== ventana =================================================================
static const char* const magnetNames[3] = { "Escala", "Semitono", "Libre" };
TonalEditor::TonalEditor (TonalProcessor& p) : AudioProcessorEditor (p), pop (fonts), tabAuto (p, fonts, "Auto", AutoOn), tabManual (p, fonts, "Manual", ManualOn), prev (fonts, {}, Icon::prev), next (fonts, {}, Icon::next), preset (fonts, {}), midi (fonts, "MIDI"), theme (fonts, {}, Icon::half), key (fonts, {}, Icon::chevDown), detect (fonts, "Detectar"), notesMidi (fonts, "Notas MIDI"), voice (fonts, {}, Icon::chevDown), live (fonts, "En vivo"), better (fonts, U8 ("Más calidad")), move (fonts, "Mover", Icon::arrow), draw (fonts, "Dibujar", Icon::pencil), cut (fonts, "Cortar", Icon::cut), join (fonts, "Unir", Icon::join), undo (fonts, {}, Icon::undo), redo (fonts, {}, Icon::redo), original (fonts, "Original"), less (fonts, {}, Icon::minus), more (fonts, {}, Icon::plus), view (fonts, {}, Icon::pixels), magnet (fonts, "Escala", Icon::magnet), key2 (fonts, {}, Icon::chevDown), tune (fonts, "Afinar todas"), sky (p, fonts), notes (p, fonts), allCentre (fonts, "Centro", 1.0f), allDrift (fonts, "Deriva", 0.3f), proc (p), volume (p), keys (p, fonts)
{
    setLookAndFeel (&look); { setTheme (! proc.settingsFolder().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); auto v = juce::StringArray::fromTokens (proc.settingsFolder().getChildFile ("vista.txt").loadFileAsString(), " ", ""); notes.fine = v[0] == "fina"; notes.magnet = juce::jlimit (0, 2, v[1].getIntValue()); }
    addAndMakeVisible (content); auto place = [this] (juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible (c); c.setBounds (x, y, w, h); }; place (tabAuto, 28, 64, 128, 30); place (tabManual, 164, 64, 128, 30); place (prev, 340, 21, 30, 30); place (preset, 376, 21, 188, 30); place (next, 570, 21, 30, 30); place (midi, 614, 21, 62, 30); place (theme, 682, 21, 30, 30); midi.led = 0; place (volume, 597, 67, 116, 24);
    place (sky, 28, 112, 684, 366); for (int i = 0; i < kDials; ++i) { dials.push_back (std::make_unique<Dial> (proc, fonts, i, i == 0 ? 84.0f : 54.0f)); auto& d = *dials.back(); if (i == 0) place (d, 8, 496, 140, 132); else place (d, 144 + (i - 1) * 119, 514, 116, 100); d.onRight = [this, i, &d] (juce::Point<int> q) { openKnobMenu (i, { (float) (d.getX() + q.x) + 4, (float) (d.getY() + q.y) + 4 }); }; }
    place (voice, 28, 702, 112, 30); place (live, 146, 702, 76, 30); place (better, 222, 702, 94, 30); place (key, 28, 650, 112, 30); place (detect, 146, 650, 78, 30); place (notesMidi, 230, 650, 86, 30); place (keys, 338, 643, 374, 96);
    place (move, 28, 104, 82, 30); place (draw, 116, 104, 92, 30); place (cut, 214, 104, 86, 30); place (join, 306, 104, 74, 30); place (undo, 398, 104, 30, 30); place (redo, 434, 104, 30, 30); place (original, 500, 64, 78, 30); place (less, 488, 104, 30, 30); place (more, 524, 104, 30, 30); place (view, 572, 104, 30, 30); place (magnet, 610, 104, 102, 30); for (auto* b : { &move, &draw, &cut, &join, &magnet }) b->lead = true; magnet.tail = true;
    place (notes, 28, 146, 684, NoteView::GY + (NoteView::CH + NoteView::SP + NoteView::SH + 1) * 3 + 10); struct D { const char* n; float lo, hi, def; }; static const D nd[6] = { { "Centro", 0, 1, 0 }, { "Deriva", 0, 1, 0 }, { "Vibrato", 0, 2, 1 }, { "Transición", 0, 0.3f, 0.06f }, { "Formante", -12, 12, 0 }, { "Volumen", -24, 12, 0 } };
    for (int i = 0; i < 6; ++i) { noteDials.push_back (std::make_unique<Dial> (fonts, U8 (nd[i].n), nd[i].lo, nd[i].hi, nd[i].def, 48.0f)); auto& d = *noteDials.back(); place (d, 106 + i * 104, 597, 104, 96); if (i == 5) d.setSkewFactorFromMidPoint (0); if (i == 3) d.zero = 0; d.show = [i] (double v) { return i < 3 ? juce::String (juce::roundToInt (v * 100)) + " %" : i == 3 ? juce::String (juce::roundToInt (v * 1000)) + " ms" : i == 4 ? showValue (Formant, (float) v) : (v > 0.04 ? "+" : "") + juce::String (v, 1) + " dB"; }; d.stepTo = i == 3 ? 0.005 : i == 4 ? 0.1 : i == 5 ? 0.1 : 0; d.onDragStart = [this] { undoForDial = false; }; d.onValueChange = [this, i, &d] { if (! syncing) applyNote (i, d.getValue()); }; d.onDragEnd = [this] { if (undoForDial) proc.notesChanged(); undoForDial = false; }; }
    place (key2, 28, 706, 112, 30); place (tune, 578, 706, 134, 30); tune.solid = true; place (allCentre, 164, 710, 190, 22); place (allDrift, 372, 710, 190, 22);
    tabAuto.onSelect = [this] { showMenu (0); }; tabManual.onSelect = [this] { showMenu (1); }; tabAuto.onRight = [this] { openKnobMenu (AutoOn, { 32, 97 }); }; tabManual.onRight = [this] { openKnobMenu (ManualOn, { 168, 97 }); }; volume.onRight = [this] { openKnobMenu (Volume, { 562, 93 }); }; prev.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); }; preset.onClick = [this] { openPresets(); }; midi.onClick = [this] { midiMenu(); }; theme.onClick = [this] { setTheme (! th.light, true); };
    auto find = [this] { message (proc.detectKey() ? "Suena a " + keyName (juce::roundToInt (proc.getParam (Root)), juce::roundToInt (proc.getParam (ScaleType))) : U8 ("Canta un poco más y vuelvo a intentar")); }; detect.onClick = find; key.onClick = [this] { openKey (key.getBounds().toFloat()); }; key2.onClick = [this] { openKey (key2.getBounds().toFloat()); }; notesMidi.onClick = [this] { proc.setParam (MidiNotes, proc.isOn (MidiNotes) ? 0.0f : 1.0f); }; voice.onClick = [this] { openVoice(); }; live.onClick = [this] { proc.setParam (Quality, 0); }; better.onClick = [this] { proc.setParam (Quality, 1); };
    auto pick = [this] (NoteView::Tool t) { notes.tool = t; notes.repaint(); timerCallback(); }; move.onClick = [pick] { pick (NoteView::Move); }; draw.onClick = [pick] { pick (NoteView::Draw); }; cut.onClick = [pick] { pick (NoteView::Cut); }; join.onClick = [pick] { pick (NoteView::Join); }; undo.onClick = [this] { proc.undo(); }; redo.onClick = [this] { proc.redo(); }; original.onClick = [this] { proc.hearOriginal = ! proc.hearOriginal.load(); }; less.onClick = [this] { notes.zoomTime (1.35f); }; more.onClick = [this] { notes.zoomTime (1 / 1.35f); }; view.onClick = [this] { notes.fine = ! notes.fine; notes.repaint(); saveView(); }; magnet.onClick = [this] { openMagnet(); };
    tune.onClick = [this] { proc.pushUndo(); const auto l = notes.chosen; { const juce::ScopedLock s (proc.lock); proc.take.tuneAll (proc.mask.load(), allCentre.value, allDrift.value, [&l] (const Note& n) { return ! n.lock && (l.size() < 2 || std::find (l.begin(), l.end(), n.id) != l.end()); }); } if (! proc.isOn (ManualOn)) proc.setParam (ManualOn, 1); proc.notesChanged(); };
    notes.onNoteMenu = [this] (PF q, int id) { noteMenu (q + notes.getPosition().toFloat(), id); }; notes.onChange = [this] { syncNote(); }; pop.setAlwaysOnTop (true);
    content.addChildComponent (pop); content.setBounds (0, 0, W, H); pop.setBounds (0, 0, W, H); setResizable (true, true); auto* c = getConstrainer(); c->setSizeLimits (W * 5 / 10, H * 5 / 10, W * 2, H * 2); c->setFixedAspectRatio ((double) W / H); const int g = proc.settingsFolder().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 5 / 10, W * 2, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); ready = true; seenMidi = proc.midiCount; showMenu (juce::jlimit (0, 1, (int) proc.apvts.state.getProperty ("menu", 0))); syncNote(); timerCallback(); startTimerHz (30);
}
TonalEditor::~TonalEditor() { if (dirty) saveWindow(); proc.learnTarget = -1; proc.hearOriginal = false; proc.stopAudition(); setLookAndFeel (nullptr); }
void TonalEditor::saveWindow() { dirty = false; proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void TonalEditor::saveView() { proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("vista.txt").replaceWithText ((notes.fine ? "fina " : "pixeles ") + juce::String (notes.magnet)); }
void TonalEditor::resized() { if (getWidth() < 10) return; content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (ready) { dirty = true; dirtyAt = ahora(); } }
void TonalEditor::setTheme (bool l, bool save) { th.apply (l, 0); repaint(); content.repaint(); for (auto* c : content.getChildren()) c->repaint(); if (save) { proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void TonalEditor::showMenu (int m)
{
    which = m; proc.apvts.state.setProperty ("menu", m, nullptr); pop.close(); const bool a = m == 0; for (juce::Component* c : std::initializer_list<juce::Component*> { &sky, &voice, &live, &better, &key, &detect, &notesMidi, &keys }) c->setVisible (a); for (auto& d : dials) d->setVisible (a); for (juce::Component* c : std::initializer_list<juce::Component*> { &notes, &move, &draw, &cut, &join, &undo, &redo, &original, &less, &more, &view, &magnet, &key2, &tune, &allCentre, &allDrift }) c->setVisible (! a); for (auto& d : noteDials) d->setVisible (! a); tabAuto.selected = a; tabManual.selected = ! a; tabAuto.repaint(); tabManual.repaint(); content.repaint(); if (! a) notes.refresh();
}
void TonalEditor::paintContent (juce::Graphics& g)
{
    g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); const bool msg = ahora() < noteUntil; firmament::pon (g, 28, 36.0f, 20, th.acc); put (g, fonts.at (1, msg ? 13.0f : 19.0f, -0.008f), msg ? th.acc : th.fg, msg ? note : juce::String ("Tune Constellation"), { 55, 21, 277, 30 }, J::centredLeft);
    if (which == 0) { drawIcon (g, Icon::mic, { 325, 79 }, 16.5f, th.fg, 1.6f); put (g, fonts.at (1, 13), th.fg, "Tu voz", { 338, 69, 50, 20 }, J::centredLeft); if (sky.heard.isNotEmpty()) { const auto f = fonts.at (0, 13); const float w = f.getStringWidthFloat (sky.heard); put (g, f, th.dim, sky.heard, { 386, 69, w + 4, 20 }, J::centredLeft); if (proc.isOn (AutoOn) || proc.isOn (ManualOn)) { const float x = 386 + w + 10; juce::Path p; p.startNewSubPath (x, 79); p.lineTo (x + 10, 79); p.startNewSubPath (x + 6.5f, 75.5f); p.lineTo (x + 10, 79); p.lineTo (x + 6.5f, 82.5f); g.setColour (th.dim); g.strokePath (p, { 1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }); put (g, fonts.at (2, 13), th.acc, sky.sung, { x + 18, 69, 60, 20 }, J::centredLeft); } } }
    else { put (g, fonts.at (bigShift == "?" ? 0 : 1, bigNote.length() > 4 ? (bigShift == "?" ? 12.5f : 18.0f) : 31.0f), bigShift == "?" ? th.dim : th.fg, bigNote, { 28, 614, 88, 40 }, J::centredLeft); if (bigShift != "?") put (g, fonts.at (1, 13), th.acc, bigShift, { 30, 655, 84, 18 }, J::centredLeft); }
}
void TonalEditor::syncNote()
{
    juce::String a, b; const auto& c = notes.chosen; Note* n = c.empty() ? nullptr : notes.one (c.front()); if (n != nullptr && c.size() == 1) { a = noteName (juce::roundToInt (n->now())); const float d = n->now() - n->centre; if (std::abs (d) >= 0.95f) b = showValue (Formant, d); else if (std::abs (d) > 0.015f) b = (d > 0 ? "+" : U8 ("−")) + juce::String (juce::roundToInt (std::abs (d) * 100)) + " cents"; } else if (n != nullptr) { a = juce::String ((int) c.size()) + " notas"; } else { a = notes.all().empty() ? U8 ("Dale play") : juce::String(); b = "?"; }
    syncing = true; for (int i = 0; i < 6; ++i) { auto& d = *noteDials[(size_t) i]; const bool f = n == nullptr; if (d.faded != f) { d.faded = f; d.repaint(); } if (n != nullptr) { const float v[6] = { n->centro, n->deriva, n->vibrato, n->trans, n->formant, n->gain }; if (std::abs (d.getValue() - v[i]) > 1e-4) d.setValue (v[i], juce::dontSendNotification); } } syncing = false; tune.set (tune.text, juce::String (c.size() > 1 ? "Afinar elegidas" : "Afinar todas")); if (a != bigNote || b != bigShift) { bigNote = a; bigShift = b; content.repaint (24, 606, 96, 72); }
}
void TonalEditor::applyNote (int i, double v)
{
    if (notes.chosen.empty()) return; if (! undoForDial) { proc.pushUndo(); undoForDial = true; } { const juce::ScopedLock l (proc.lock); for (int id : notes.chosen) if (auto* n = proc.take.find (id)) { const auto f = (float) v; if (i == 0) { if (n->centro < 0.001f && std::abs (n->dest - n->home()) < 0.001f) n->dest = Take::snap (n->centre, proc.mask.load()); n->centro = f; } if (i == 1) n->deriva = f; if (i == 2) n->vibrato = f; if (i == 3) n->trans = f; if (i == 4) n->formant = std::abs (f) < 0.05f ? 0.0f : f; if (i == 5) n->gain = std::abs (f) < 0.05f ? 0.0f : f; } ++proc.take.version; } if (! proc.isOn (ManualOn)) proc.setParam (ManualOn, 1); proc.notesChanged (false); notes.refresh(); if (! noteDials[(size_t) i]->isMouseButtonDown()) { proc.notesChanged(); undoForDial = false; }
}
void TonalEditor::timerCallback()
{
    const double t = ahora(); tabAuto.tick(); tabManual.tick(); volume.tick(); if (which == 0) { const auto a = sky.heard + sky.sung; sky.tick (t); keys.tick (sky.soundingNote); if (a != sky.heard + sky.sung) content.repaint (300, 62, 290, 34); } else notes.tick (t);
    if (const int l = proc.learned.exchange (-1); l >= 0) { for (auto& d : dials) if (d->param == l) d->ccUntil = t + 4; if (wizard >= 0) { if (++wizard < kDials) proc.beginLearn (wizard); else { wizard = -1; proc.saveMapAsDefault(); message ("Tus 6 perillas quedaron listas"); } } else { proc.saveMapAsDefault(); message ("Conectado a CC " + juce::String (proc.ccFor (l))); } }
    const int want = proc.learnTarget; for (auto& d : dials) { const bool w = d->param == want; if (w != d->waiting) { d->waiting = w; d->repaint(); } else if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } } volume.waiting = want == Volume; if (const int c = proc.midiCount; c != seenMidi) { seenMidi = c; midi.led = 1; midi.repaint(); } else if (midi.led > 0) { midi.led = std::max (0.0f, midi.led - 0.07f); midi.repaint(); } midi.set (midi.text, want >= 0 ? juce::String ("Listo") : juce::String ("MIDI")); midi.set (midi.on, want >= 0); preset.set (preset.text, proc.presetName);
    { const int r = juce::roundToInt (proc.getParam (Root)), s = juce::roundToInt (proc.getParam (ScaleType)); const auto k = keyName (r, s) + (proc.mask.load() != scaleMask (r, s) ? "*" : ""); key.set (key.text, k); key2.set (key2.text, k); const bool q = proc.isOn (Quality); live.set (live.on, ! q); better.set (better.on, q); live.set (live.lead, q); better.set (better.lead, ! q); notesMidi.set (notesMidi.on, proc.isOn (MidiNotes)); voice.set (voice.text, specs()[Voice].options[juce::roundToInt (proc.getParam (Voice))]); live.lead = better.lead = false; }
    move.set (move.on, notes.tool == NoteView::Move); draw.set (draw.on, notes.tool == NoteView::Draw); cut.set (cut.on, notes.tool == NoteView::Cut); join.set (join.on, notes.tool == NoteView::Join); undo.set (undo.faded, ! proc.canUndo()); redo.set (redo.faded, ! proc.canRedo()); original.set (original.on, proc.hearOriginal.load()); view.set (view.icon, notes.fine ? Icon::curve : Icon::pixels); magnet.set (magnet.text, juce::String (magnetNames[notes.magnet])); magnet.set (magnet.on, notes.magnet != 2); if (noteUntil > 0 && t > noteUntil) { noteUntil = 0; content.repaint (0, 0, 336, 56); } if (dirty && t - dirtyAt > 1) saveWindow();
}
void TonalEditor::message (juce::String s) { note = std::move (s); noteUntil = ahora() + 4.5; content.repaint (0, 0, 336, 56); }

//==== menus ===================================================================
void TonalEditor::learn (int p) { wizard = -1; proc.beginWizardMemory(); proc.beginLearn (p); }
void TonalEditor::startWizard() { proc.beginWizardMemory(); wizard = 0; proc.beginLearn (0); message ("Gira tus perillas en orden"); }
void TonalEditor::openKnobMenu (int p, PF at) { const int cc = proc.ccFor (p); const bool w = proc.learnTarget == p; pop.list (at, { { w ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, p, w] (int i) { if (i == 0) { if (w) proc.learnTarget = -1; else learn (p); } if (i == 1) { proc.forget (p); proc.saveMapAsDefault(); } }, 150); }
void TonalEditor::midiMenu() { if (proc.learnTarget >= 0) { proc.learnTarget = -1; if (wizard >= 0) proc.saveMapAsDefault(); wizard = -1; return; } pop.list ({ 506, 56 }, { { "Conectar mis 6 perillas", true }, { "Restablecer MIDI", true } }, [this] (int i) { if (i == 0) { showMenu (0); startWizard(); } else { proc.resetMap(); proc.saveMapAsDefault(); message ("MIDI restablecido"); } }, 200); }
void TonalEditor::openMagnet() { std::vector<std::pair<juce::String, bool>> r; for (int i = 0; i < 3; ++i) r.push_back ({ (notes.magnet == i ? U8 ("●  ") : juce::String ("     ")) + magnetNames[i], true }); pop.list ({ 582, 138 }, r, [this] (int i) { notes.magnet = i; saveView(); timerCallback(); }, 130); }
void TonalEditor::openVoice() { std::vector<std::pair<juce::String, bool>> r; const int v = juce::roundToInt (proc.getParam (Voice)); for (int i = 0; i < 3; ++i) r.push_back ({ (v == i ? U8 ("●  ") : juce::String ("     ")) + specs()[Voice].options[i], true }); pop.list ({ 28, 588 }, r, [this] (int i) { proc.setParam (Voice, (float) i); }, 140); }
void TonalEditor::openKey (RF u)
{
    const float h = 226, w = 358; const RF b { std::min (u.getX(), (float) W - w - 20), u.getY() - h - 6, w, h }; pop.show (b, [this, b] (Pop& q)
    {
        const float x = b.getX() + 14; float y = b.getY() + 12; auto chips = [&] (const juce::String& t, const juce::StringArray& o, int on, int cols, int id0) { q.items.push_back ({ Pop::Label, { x, y, 260, 15 }, t, {} }); y += 21; const float cw = (330.0f - (float) (cols - 1) * 6) / (float) cols; for (int i = 0; i < o.size(); ++i) q.items.push_back ({ Pop::Chip, { x + (float) (i % cols) * (cw + 6), y + (float) (i / cols) * 32, cw, 27 }, o[i], {}, id0 + i, on == i }); y += (float) ((o.size() + cols - 1) / cols) * 32 + 4; };
        chips ("Nota de tu rola", specs()[Root].options, juce::roundToInt (proc.getParam (Root)), 6, 0); auto s = specs()[ScaleType].options; for (auto& t : s) t = t.substring (0, 1).toUpperCase() + t.substring (1); chips ("Escala", s, juce::roundToInt (proc.getParam (ScaleType)), 3, 100); q.items.push_back ({ Pop::Chip, { x + 224, y - 36, 106, 27 }, "Detectar", {}, 200 });
    }, [this] (int id) { if (id == 200) { detect.onClick(); return; } const int r = juce::roundToInt (proc.getParam (Root)), s = juce::roundToInt (proc.getParam (ScaleType)); if (id >= 100) proc.setKey (r, id - 100); else proc.setKey (id, s); }, true);
}
void TonalEditor::noteMenu (PF at, int id)
{
    auto* n = notes.one (id); if (n == nullptr) return; const bool many = notes.chosen.size() > 1, lk = n->lock, ed = n->edited(), ln = ! n->line.empty(); pop.list (at, { { lk ? "Que Auto la vuelva a tocar" : (many ? "Que Auto no las toque" : "Que Auto no la toque"), true }, { many ? "Afinar elegidas" : "Afinar esta nota", true }, { "Borrar lo dibujado", ln }, { many ? "Dejarlas como las cantaste" : "Dejarla como la cantaste", ed || many } }, [this, lk] (int i)
    {
        proc.pushUndo(); { const juce::ScopedLock l (proc.lock); for (int q : notes.chosen) if (auto* k = proc.take.find (q)) { if (i == 0) k->lock = ! lk; if (i == 1) { k->dest = Take::snap (k->centre, proc.mask.load()); k->centro = allCentre.value; k->deriva = allDrift.value; } if (i == 2) k->line.clear(); if (i == 3) k->clear(); } ++proc.take.version; } if (! proc.isOn (ManualOn)) proc.setParam (ManualOn, 1); proc.notesChanged();
    }, 210);
}
juce::Array<juce::File> TonalEditor::userPresets() const { auto l = proc.documentsFolder().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.constelacion"); l.sort(); return l; }
void TonalEditor::stepPreset (int d) { const auto& l = presets(); int at = d > 0 ? -1 : 0; for (int i = 0; i < (int) l.size(); ++i) if (U8 (l[(size_t) i].name) == proc.presetName) at = i; const int n = (int) l.size(); proc.applyPreset ((at + d + n) % n); }
void TonalEditor::openPresets()
{
    const RF b { 348, 57, 340, 196 }; scroll = 0; for (auto& q : presets()) if (U8 (q.name) == proc.presetName) group = q.group; pop.show (b, [this, b] (Pop& q)
    {
        const float x = b.getX() + 8, y = b.getY() + 8; const char* cats[5] = { presetGroups[0], presetGroups[1], presetGroups[2], "Míos", "Guardar" }; for (int i = 0; i < 5; ++i) q.items.push_back ({ Pop::Cat, { x, y + (float) i * 34 + (i > 2 ? 12.0f : 0.0f), 92, 32 }, U8 (cats[i]), {}, 1000 + i, i == group }); q.items.push_back ({ Pop::Line, { x + 4, y + 107, 84, 1 }, {}, {} }); q.items.push_back ({ Pop::Line, { x + 98, b.getY() + 1, 1, b.getHeight() - 2 }, {}, {} }); const float lx = x + 105, lw = b.getRight() - lx - 8; int row = 0; if (group < 3) { for (int i = 0; i < (int) presets().size(); ++i) if (presets()[(size_t) i].group == group) { const auto& r = presets()[(size_t) i]; q.items.push_back ({ Pop::Preset, { lx, y + (float) row++ * 36, lw, 34 }, U8 (r.name), {}, i, U8 (r.name) == proc.presetName }); } }
        else { const auto l = userPresets(); scroll = juce::jlimit (0, std::max (0, l.size() - 4), scroll); if (l.isEmpty()) q.items.push_back ({ Pop::Label, { lx + 11, y + 8, lw, 20 }, U8 ("Aquí aparecen los que guardes"), {} }); for (int i = scroll; i < std::min (l.size(), scroll + 4); ++i) { const auto n = l[i].getFileNameWithoutExtension(); q.items.push_back ({ Pop::Preset, { lx, y + (float) row++ * 36, lw, 34 }, n, {}, 2000 + i, n == proc.presetName }); } }
    }, [this] (int id)
    {
        if (id == 1004) { pop.close(); const auto dir = proc.documentsFolder().getChildFile ("Presets"); dir.createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Guardar preset", dir.getChildFile ("Mi voz.constelacion"), "*.constelacion"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) message (proc.saveUser (f.withFileExtension ("constelacion")) ? U8 ("Guardado en Míos") : U8 ("No pude guardar ahí")); }); }
        else if (id >= 2000) { const auto l = userPresets(); if (id - 2000 < l.size()) proc.loadUser (l[id - 2000]); } else if (id >= 1000) { group = id - 1000; scroll = 0; } else proc.applyPreset (id);
    }, true); pop.onWheel = [this] (int d) { scroll += d; };
}
