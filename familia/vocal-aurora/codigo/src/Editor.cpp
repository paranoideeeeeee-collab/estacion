#include "Editor.h"
#include "Marca.h"
#include "BinaryData.h"
using namespace aurora;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

static juce::String upper (juce::String t) { t = t.toUpperCase(); const char* a[][2] = { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" } }; for (auto& p : a) t = t.replace (U8 (p[0]), U8 (p[1])); return t; }
double (*aurora::testClock)() = nullptr;                                             // solo para grabar video en las pruebas
static double now() { return testClock != nullptr ? testClock() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
static juce::Colour hex (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
static juce::Path arcPath (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== tema ====================================================================
Theme aurora::th;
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

juce::Path aurora::iconPath (Icon i)                                                // en una caja de 18 x 18
{
    juce::Path p; auto poly = [&p] (std::initializer_list<PF> l, bool close = false) { bool f = true; for (auto q : l) { if (f) p.startNewSubPath (q); else p.lineTo (q); f = false; } if (close) p.closeSubPath(); };
    switch (i)
    {
        case Icon::prev: poly ({ { 11, 4 }, { 6, 9 }, { 11, 14 } }); break;
        case Icon::next: poly ({ { 7, 4 }, { 12, 9 }, { 7, 14 } }); break;
        case Icon::ice: for (int k = 0; k < 3; ++k) { const float a = (float) k * 1.047198f, sx = std::sin (a), cy = std::cos (a); poly ({ { 9 - sx * 7, 9 - cy * 7 }, { 9 + sx * 7, 9 + cy * 7 } }); for (float e : { -1.0f, 1.0f }) { const PF t { 9 + e * sx * 4.4f, 9 + e * cy * 4.4f }; for (float b : { -0.75f, 0.75f }) poly ({ t, { t.x + e * std::sin (a + b) * 2.6f, t.y + e * std::cos (a + b) * 2.6f } }); } } break;
        case Icon::steps: poly ({ { 2, 13.5f }, { 5, 13.5f } }); poly ({ { 7.5f, 8.5f }, { 10.5f, 8.5f } }); poly ({ { 13, 4 }, { 16, 4 } }); break;
        case Icon::spark: p.startNewSubPath (9, 2); p.quadraticTo (9.8f, 8.2f, 16, 9); p.quadraticTo (9.8f, 9.8f, 9, 16); p.quadraticTo (8.2f, 9.8f, 2, 9); p.quadraticTo (8.2f, 8.2f, 9, 2); p.closeSubPath(); break;
        case Icon::tall: p.addRoundedRectangle (4.5f, 2, 9, 14, 2); poly ({ { 4.5f, 9.5f }, { 13.5f, 9.5f } }); break;
        case Icon::square: p.addRoundedRectangle (2.5f, 2.5f, 13, 13, 2); poly ({ { 10.5f, 2.5f }, { 10.5f, 15.5f } }); break;
        case Icon::chevDown: poly ({ { 5, 7 }, { 9, 11 }, { 13, 7 } }); break;
        case Icon::half: p.addEllipse (2.5f, 2.5f, 13, 13); break;
        case Icon::mic: p.addRoundedRectangle (6.5f, 2, 5, 8.5f, 2.5f); p.startNewSubPath (3.8f, 8.5f); p.addCentredArc (9, 8.5f, 5.2f, 5.2f, 0, 4.712389f, 1.570796f, false); poly ({ { 9, 13.7f }, { 9, 16 } }); break;
        case Icon::speaker: poly ({ { 3, 7 }, { 3, 11 }, { 5.5f, 11 }, { 9, 14 }, { 9, 4 }, { 5.5f, 7 } }, true); p.addCentredArc (11, 9, 3.2f, 3.2f, 0, 0.65f, 2.5f, true); break;
        default: break;
    }
    return p;
}
static void drawIcon (juce::Graphics& g, Icon i, PF c, float size, juce::Colour col, float w = 1.7f)
{
    const float s = size / 18; auto t = juce::AffineTransform::translation (-9, -9).scaled (s).translated (c.x, c.y); g.setColour (col);
    g.strokePath (iconPath (i), juce::PathStrokeType (w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t); juce::Path f;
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
Dial::Dial (AuroraProcessor& p, Fonts& f, int prm)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), param (prm), proc (p), fonts (f), attach (p.apvts, specs()[(size_t) prm].id, *this)
{ setDoubleClickReturnValue (true, specs()[(size_t) prm].def); setMouseDragSensitivity (200); setPopupMenuEnabled (false); }

void Dial::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), D = 34, R = D / 2, x = w / 2, y = 18 + R;
    const float v = (float) valueToProportionOfLength (getValue()), a0 = -2.35619f, a1 = 2.35619f, a = a0 + v * (a1 - a0), from = specs()[(size_t) param].lo < 0 ? 0.0f : a0; const bool over = isMouseOverOrDragging();
    auto at = [x, y] (float ang, float r) { return PF { x + std::sin (ang) * r, y - std::cos (ang) * r }; };

    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f);
    g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1);
    { const float t = 5.0f, h = 4.8f, k = 2.5f; juce::Path p; p.addRoundedRectangle (-k / 2, -R + t, k, h, k * 0.45f); g.setColour (th.acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }

    if (waiting) { juce::Path c, d; c.addEllipse (x - R - 4, y - R - 4, D + 8, D + 8); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.6f).createDashedStroke (d, c, dash, 2); g.setColour (th.acc); g.fillPath (d); }
    else if (std::abs (a - from) > 0.03f) { g.setColour (th.acc); g.strokePath (arcPath (x, y, R + 2.2f, std::min (a, from), std::max (a, from)), juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }

    const auto name = U8 (specs()[(size_t) param].name), val = waiting ? U8 ("Mueve…") : showValue (param, (float) getValue()); const int cc = proc.ccFor (param); const bool showCC = cc >= 0 && now() < ccUntil;
    const bool hot = waiting || showCC; put (g, fonts.at (1, 10, 0.02f), th.fg, upper (name), { 0, 0, w, 14 });
    put (g, fonts.at (hot ? 1 : 0, 12), hot ? th.acc : over ? th.fg : th.dim, showCC && ! waiting ? "CC " + juce::String (cc) : val, { 0, y + R + 4, w, 17 });
}

//==== pantalla ================================================================
void Lcd::rect (juce::Image::BitmapData& d, float x, float y, float w, float h, juce::Colour c, float a) const
{
    x *= scale; y *= scale; w *= scale; h *= scale; const int x0 = std::max (0, (int) x), y0 = std::max (0, (int) y), x1 = std::min (d.width, (int) std::ceil (x + w)), y1 = std::min (d.height, (int) std::ceil (y + h)); const int cr = c.getRed(), cg = c.getGreen(), cb = c.getBlue();
    for (int j = y0; j < y1; ++j)
    {
        const float fy = std::min ((float) j + 1, y + h) - std::max ((float) j, y); auto* p = reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x0, j));
        for (int i = x0; i < x1; ++i, ++p) { const int al = (int) (256 * a * fy * (std::min ((float) i + 1, x + w) - std::max ((float) i, x))); p->setARGB (255, (juce::uint8) (p->getRed() + (((cr - p->getRed()) * al) >> 8)), (juce::uint8) (p->getGreen() + (((cg - p->getGreen()) * al) >> 8)), (juce::uint8) (p->getBlue() + (((cb - p->getBlue()) * al) >> 8))); }
    }
}

Lcd::Lcd (AuroraProcessor& p) : proc (p) { C = VW / 3; R = VH / 3; floorY = VH - 58; art.resize (VW, VH - 36, 0.84f); }
void Lcd::tick (double t)
{
    auto& en = proc.engine; const bool frozen = en.uiFrozen; const float dt = (float) juce::jlimit (0.0, 0.1, t - last); last = t; auto ease = [dt] (float& v, float to, float sp) { v += (to - v) * (1 - std::exp (-dt * sp)); }; time += dt * (frozen ? 0.22f : 1.0f); clock += dt;
    const float lv = std::min (1.0f, std::pow (std::max (0.0f, en.uiVoice.load()) * 5.0f, 0.6f)), feel = frozen ? 0.72f + 0.06f * std::sin (clock * 1.3f) : lv; ease (energy, feel, feel > energy ? 20.0f : 5.0f);
    if (! frozen) for (carry += dt; carry > 0.03f; carry -= 0.03f) { head = (head + 1) & 255; past[(size_t) head] = lv < 0.03f ? 0.0f : lv; }        // congelada, la onda se queda quieta

    // cada nota es una cinta; se acomodan por altura sin encimarse
    std::array<float, 128> want {}; for (int n = 0; n < 128; ++n) { const bool held = en.uiHeld[(size_t) n] > 0.5f; want[(size_t) n] = en.uiNotes[(size_t) n]; if (held && std::none_of (bands.begin(), bands.end(), [n] (auto& b) { return b.note == n; })) bands.push_back ({ n, 0, -1, 0, 0, 0 }); }
    bands.erase (std::remove_if (bands.begin(), bands.end(), [&] (auto& b) { return b.a < 0.02f && en.uiHeld[(size_t) b.note] < 0.5f && b.x >= 0; }), bands.end()); std::sort (bands.begin(), bands.end(), [] (auto& a, auto& b) { return a.note < b.note; });
    std::vector<AuroraArt::Band*> on; for (auto& b : bands) if (en.uiHeld[(size_t) b.note] > 0.5f || b.x < 0) on.push_back (&b); const float k = (float) on.size(), gap = std::min (94.0f, (art.mid * 2 - 150) / std::max (1.0f, k - 1)); static constexpr float lift[8] = { 4, 26, 10, 38, 6, 30, 14, 34 };
    for (size_t i = 0; i < on.size(); ++i)
    {
        auto& b = *on[i]; const float x = art.mid + ((float) i - (k - 1) / 2) * gap, y = floorY - lift[i % 8] * 0.8f, w = k > 3 ? 58.0f : k > 1 ? 66.0f : 96.0f;
        if (b.x < 0) { b.x = x; b.y = y; b.w = w; } ease (b.x, x, 5); ease (b.y, y, 5); ease (b.w, w, 5); ease (b.hop, en.uiHop[(size_t) b.note] > 0.5f ? 1.0f : 0.0f, en.uiHop[(size_t) b.note] > 0.5f ? 30.0f : 6.0f);
    }
    for (auto& b : bands) { const float e = want[(size_t) b.note]; ease (b.a, e * (0.22f + 0.78f * energy), e > 0.3f ? 14.0f : 6.0f); }
    art.compute (time, bands, energy); repaint();
}

void Lcd::paint (juce::Graphics& g)
{
    const float K = (float) getWidth() / (float) VW, sc = g.getInternalContext().getPhysicalPixelScaleFactor() * K, W = (float) VW, H = (float) VH; g.addTransform (juce::AffineTransform::scale (K));
    if (std::abs (sc - scale) > 0.001f || ! back.isValid())
    {
        scale = sc; back = juce::Image (juce::Image::ARGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), true, juce::SoftwareImageType()); frame = back.createCopy(); juce::Graphics b (back); b.addTransform (juce::AffineTransform::scale (sc));
        juce::ColourGradient gr (hex (0xb9dfcd), 0, 0, hex (0xa3ccb8), W * 0.42f, H * 1.05f, false); gr.addColour (0.55, hex (0xaed6c3)); b.setGradientFill (gr); b.fillAll();
        b.setColour (hex (0x1e3c30).withAlpha (0.035f)); if (sc >= 0.7f) for (int j = 0; j < R; ++j) for (int i = 0; i < C; ++i) b.fillRect ((float) i * P, (float) j * P, P - 0.5f, P - 0.5f);
        b.setGradientFill ({ hex (0x08140f).withAlpha (0.13f), 0, 0, hex (0x08140f).withAlpha (0.0f), 0, 20, false }); b.fillRect (0.0f, 0.0f, W, 20.0f);
    }
    {
        juce::Image::BitmapData d (frame, juce::Image::BitmapData::readWrite), s (back, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), s.getLinePointer (y), (size_t) (d.width * d.pixelStride));
        const auto ink = hex (0x141d19), grey = hex (0x749685); auto px = [&] (int i, int j, juce::Colour c, float a) { rect (d, (float) i * P, (float) j * P, P - 0.3f, P - 0.3f, c, a); };
        for (int j = 0; j < art.CH; ++j) for (int i = 0; i < art.CW; ++i) if (const float v = art.size[(size_t) (j * art.CW + i)]; v > 0) { const float q = std::max (0.8f, 4.6f * v), o = (4.6f - q) / 2; rect (d, (float) i * 5 + 2 + o, (float) j * 5 + 2 + o, q, q, ink, 1); }

        const int cy = R - 10, mid = C / 4 * 2, reach = 16;                                               // la voz nace al centro y se aleja a los lados
        for (int i = 6; i < C - 6; i += 2)
        {
            const int o = std::abs (i - mid); const float q = past[(size_t) ((head - o) & 255)]; const int a = juce::roundToInt (8 * q * (0.62f + 0.38f * AuroraArt::noise ((time - (float) o * 0.03f) * 24, 7)) * (1 - 0.35f * (float) o / 60)); const bool z = o < reach;
            for (int y = -a; y <= a; ++y) px (i, cy + y, z ? ink : grey, z ? 1.0f : 0.8f); if (z && o < 13) for (int y = -a + 1; y < a; ++y) px (i + 1, cy + y, ink, 1 - (float) o / 14);
        }
        for (auto& b : bands) if (b.a > 0.12f) for (int q = 0; q < 7; ++q)          // el aliento sube de la voz a cada nota
        {
            const double sp = 0.55 + 0.35 * AuroraArt::hash (q + b.note), w = time * sp + AuroraArt::hash (q * 3 + b.note), g = std::floor (w); const float u = (float) (w - g), e = u * u * (3 - 2 * u), x0 = (float) mid + (AuroraArt::hash (g + q * 7 + b.note) - 0.5f) * 34, x1 = b.x / 3 + (AuroraArt::hash (g * 3 + q + b.note) - 0.5f) * 38;
            const int i = juce::roundToInt (x0 + (x1 - x0) * e), j = juce::roundToInt ((float) R - 20 - ((float) R - 20 - floorY / 3 - 1) * u); px (i, j, ink, 1); px (i, j + 1, ink, 1);
        }
    }
    juce::Path round; round.addRoundedRectangle (0.0f, 0.0f, W, H, 5); g.saveState(); g.reduceClipRegion (round); g.drawImageTransformed (frame, juce::AffineTransform::scale (1 / scale)); g.restoreState();
}

//==== teclado =================================================================
RF Keys::area (int i) const
{
    const float ww = ((float) getWidth() - pd * 2) / (float) whites; int w = 0; for (int k = 0; k < i; ++k) w += ! black (k); const int c = i % 12;
    if (! black (i)) return { pd + (float) w * ww + gap / 2, pd, ww - gap, (float) getHeight() - pd * 2 };
    return { pd + (float) w * ww - bw / 2 + (c == 1 || c == 6 ? -1.0f : c == 3 || c == 10 ? 1.0f : 0.0f), pd, bw, bh };
}
int Keys::noteAt (PF p) const { for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < count; ++i) if (black (i) == (pass == 0) && area (i).expanded (1.3f, 7).contains (p)) return lo + i; return -1; }
void Keys::play (int n) { if (n == held) return; if (held >= 0) proc.keyboard.noteOff (1, held, 0); held = n; if (held >= 0) proc.keyboard.noteOn (1, held, 0.8f); }
void Keys::tick()
{
    bool dirty = false; for (int i = 0; i < count; ++i) { const bool l = proc.engine.uiNotes[(size_t) (lo + i)] > 0.3f; if (l != lit[(size_t) i]) { lit[(size_t) i] = l; dirty = true; } } if (dirty) repaint();
}
void Keys::paint (juce::Graphics& g)
{
    g.setColour (th.tray); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8);
    auto key = [&] (int i)
    {
        const auto r = area (i); const bool on = lit[(size_t) i], gd = ! black (i); const float rb = i == 0 ? 5.0f : 3.0f; juce::Path p; p.startNewSubPath (r.getX() + 1.5f, r.getY()); p.lineTo (r.getRight() - 1.5f, r.getY()); p.quadraticTo (r.getRight(), r.getY(), r.getRight(), r.getY() + 1.5f);
        p.lineTo (r.getRight(), r.getBottom() - 4); p.quadraticTo (r.getRight(), r.getBottom(), r.getRight() - 4, r.getBottom()); p.lineTo (r.getX() + rb, r.getBottom()); p.quadraticTo (r.getX(), r.getBottom(), r.getX(), r.getBottom() - rb); p.lineTo (r.getX(), r.getY() + 1.5f); p.quadraticTo (r.getX(), r.getY(), r.getX() + 1.5f, r.getY()); p.closeSubPath();
        if (on) { for (int k = 3; k > 0; --k) { g.setColour (th.acc.withAlpha (0.13f)); g.strokePath (p, juce::PathStrokeType ((float) k * 1.8f)); } juce::ColourGradient c (th.keyA, 0, r.getY(), th.keyA, 0, r.getBottom(), false); c.addColour (0.55, th.keyB); g.setGradientFill (c); }
        else if (gd) { g.setColour (th.keyShadow); g.fillPath (p, juce::AffineTransform::translation (0, 1.4f)); juce::ColourGradient c (th.on2, 0, r.getY(), th.on1, 0, r.getBottom(), false); c.addColour (0.25, th.on1); g.setGradientFill (c); }
        else g.setColour (th.off);
        g.fillPath (p);
    };
    for (int i = 0; i < count; ++i) if (! black (i)) key (i);
    for (int i = 0; i < count; ++i) if (black (i)) { auto r = area (i).expanded (1.7f, 0).withTop (0).withBottom (pd + bh + 1.7f); juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 4, 4, false, false, true, true); g.setColour (th.tray); g.fillPath (p); key (i); }
}

//==== volumen =================================================================
void VolumeBar::tick()
{
    const float l = proc.level, m = juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (l, -60.0f) / 48.0f), old = meter; if (l > 0.985f) hot = now() + 0.4; meter = m > meter ? m : meter + (m - meter) * 0.2f; if (proc.level > 0.0001f) proc.level = l * 0.93f;
    if (std::abs (old - meter) > 0.003f || dragging) repaint();
}
void VolumeBar::paint (juce::Graphics& g)
{
    const float v = proc.getParam (Volume), y = (float) getHeight() / 2, a = 22, w = len(); drawIcon (g, Icon::speaker, { 8, y }, 15, th.dim); g.setColour (th.line); g.fillRoundedRectangle (a, y - 2, w, 4, 2); if (meter > 0.01f) { g.setColour (now() < hot ? hex (0xff5a4d) : th.acc); g.fillRoundedRectangle (a, y - 2, std::max (4.0f, w * meter), 4, 2); }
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
            case Row: if (h) { g.setColour (th.acc); g.fillRoundedRectangle (t.r, 6); } put (g, fonts.at (h ? 2 : 0, 13), h ? hex (0x1b1d1f) : t.dim ? th.dim.withAlpha (0.6f) : th.fg, t.a, t.r.reduced (11, 0), J::centredLeft); break;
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
AuroraEditor::AuroraEditor (AuroraProcessor& p) : AudioProcessorEditor (p), pop (fonts), proc (p), lcd (p), midi (fonts, "MIDI"), theme (fonts, {}, Icon::half), ice (fonts, "Freeze", Icon::ice), empty (fonts, {}, Icon::chevDown), volume (p), keys (p)
{
    setLookAndFeel (&look); setTheme (! proc.settingsFolder().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (content); content.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    en (midi, 206, 14, 64, 28); en (theme, 276, 14, 28, 28); en (lcd, 26, 64, 268, 150); en (ice, 16, 235, 78, 28); en (empty, 102, 235, 102, 28); en (volume, 212, 237, 94, 24); en (keys, 16, 428, 288, 40); midi.led = 0; ice.lead = true; empty.tail = true;
    ice.onClick = [this] { proc.setParam (Freeze, proc.getParam (Freeze) > 0.5f ? 0.0f : 1.0f); }; ice.onRight = [this] { openKnobMenu (Freeze, { 26, 267 }); }; empty.onClick = [this] { openEmpty(); }; empty.onRight = [this] { openKnobMenu (Empty, { 112, 267 }); }; volume.onRight = [this] { openKnobMenu (Volume, { 160, 267 }); }; midi.onClick = [this] { midiMenu(); }; theme.onClick = [this] { setTheme (! th.light, true); };
    for (int i = 0; i < kDials; ++i) { dials.push_back (std::make_unique<Dial> (proc, fonts, i)); auto& d = *dials.back(); en (d, 62 + i % 3 * 98 - 40, 274 + i / 3 * 75, 80, 74); d.onRight = [this, i, &d] (juce::Point<int> q) { openKnobMenu (i, { (float) (d.getX() + q.x) + 4, (float) (d.getY() + q.y) + 4 }); }; }
    content.addChildComponent (pop); pop.setBounds (0, 0, W, H); setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.settingsFolder().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); ready = true;
    setWantsKeyboardFocus (proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone); seenMidi = proc.midiCount; timerCallback(); startTimerHz (30);
}
AuroraEditor::~AuroraEditor() { if (dirty) saveWindow(); proc.learnTarget = -1; setLookAndFeel (nullptr); }

void AuroraEditor::saveWindow() { dirty = false; proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void AuroraEditor::resized() { if (getWidth() < 10) return; content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (ready) { dirty = true; dirtyAt = now(); } }
void AuroraEditor::setTheme (bool l, bool save) { th.apply (l, 0); repaint(); content.repaint(); for (auto* c : content.getChildren()) c->repaint(); if (save) { proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void AuroraEditor::paintContent (juce::Graphics& g)
{
    const bool msg = now() < noteUntil; g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, msg ? 12.8f : 18.0f, -0.008f), msg ? th.acc : th.fg, msg ? note : juce::String ("Vocal Aurora"), { 41, 13, 163, 30 }, J::centredLeft);
    const auto f = lcd.getBounds().toFloat().expanded (10); g.setColour (th.kShadow.withMultipliedAlpha (0.5f)); g.fillRoundedRectangle (f.translated (0, 2), 14); g.setColour (th.frame); g.fillRoundedRectangle (f, 14); g.setColour (hex (0x17181a)); g.fillRoundedRectangle (f.reduced (4), 10); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (lcd.getBounds().toFloat().expanded (1.5f), 6.5f);
}

void AuroraEditor::timerCallback()
{
    const double t = now(); lcd.tick (t); keys.tick(); volume.tick();
    if (const int l = proc.learned.exchange (-1); l >= 0)
    {
        for (auto& d : dials) if (d->param == l) d->ccUntil = t + 4;
        if (wizard >= 0) { if (++wizard < kDials) proc.beginLearn (wizard); else { wizard = -1; proc.saveMapAsDefault(); message ("Tus 6 perillas quedaron listas"); } } else { proc.saveMapAsDefault(); if (l >= kDials) message ("Conectado a CC " + juce::String (proc.ccFor (l))); }
    }
    const int want = proc.learnTarget; for (auto& d : dials) { const bool w = d->param == want; if (w != d->waiting) { d->waiting = w; d->repaint(); } else if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } } volume.waiting = want == Volume;
    if (const int c = proc.midiCount; c != seenMidi) { seenMidi = c; midi.led = 1; midi.repaint(); } else if (midi.led > 0) { midi.led = std::max (0.0f, midi.led - 0.07f); midi.repaint(); }
    midi.set (midi.text, want >= 0 ? juce::String ("Listo") : juce::String ("MIDI")); midi.set (midi.on, want >= 0);
    const bool waitIce = proc.engine.uiArmed && std::fmod (t, 0.7) < 0.35; ice.set (ice.on, proc.getParam (Freeze) > 0.5f && ! waitIce); ice.set (ice.waiting, want == Freeze);
    if (dirty && t - dirtyAt > 1) saveWindow(); if (const int e = juce::roundToInt (proc.getParam (Empty)); e != shownEmpty) { shownEmpty = e; empty.set (empty.text, U8 (specs()[Empty].options[(size_t) e])); }
    if (noteUntil > 0 && t > noteUntil) { noteUntil = 0; content.repaint (0, 0, 205, 48); }
}
void AuroraEditor::message (juce::String s) { note = std::move (s); noteUntil = now() + 4.5; content.repaint (0, 0, 205, 48); }

//==== MIDI Learn ==============================================================
void AuroraEditor::learn (int p) { wizard = -1; proc.beginWizardMemory(); proc.beginLearn (p); }
void AuroraEditor::startWizard() { proc.beginWizardMemory(); wizard = 0; proc.beginLearn (0); message ("Gira tus perillas en orden"); }
void AuroraEditor::openKnobMenu (int p, PF at)
{
    const int cc = proc.ccFor (p); const bool w = proc.learnTarget == p;
    pop.list (at, { { w ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, p, w] (int i)
    { if (i == 0) { if (w) proc.learnTarget = -1; else learn (p); } if (i == 1) { proc.forget (p); proc.saveMapAsDefault(); } }, 160);
}
void AuroraEditor::midiMenu()
{
    if (proc.learnTarget >= 0) { proc.learnTarget = -1; if (wizard >= 0) proc.saveMapAsDefault(); wizard = -1; return; }
    pop.list ({ 110, 46 }, { { "Conectar mis 6 perillas", true }, { "Restablecer MIDI", true } }, [this] (int i) { if (i == 0) startWizard(); else { proc.resetMap(); proc.saveMapAsDefault(); message ("MIDI restablecido"); } });
}

void AuroraEditor::openEmpty() { pop.list ({ 102, 266 }, { { "Your voice", true }, { "Silence", true } }, [this] (int i) { proc.setParam (Empty, (float) i); }, 120); }

bool AuroraEditor::keyStateChanged (bool)
{
    if (proc.wrapperType != juce::AudioProcessor::wrapperType_Standalone) return false; const char* row = "awsedftgyhujkolp"; bool any = false;
    for (int i = 0; row[i] != 0; ++i) { const bool d = juce::KeyPress::isKeyCurrentlyDown (row[i]) || juce::KeyPress::isKeyCurrentlyDown (row[i] - 32); if (d != pcKeys[i]) { pcKeys[i] = d; if (d) proc.keyboard.noteOn (1, 48 + i, 0.8f); else proc.keyboard.noteOff (1, 48 + i, 0); any = true; } }
    return any;
}
