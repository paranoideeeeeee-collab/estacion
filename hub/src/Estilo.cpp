#include "Estilo.h"
#include "BinaryData.h"
using namespace firmament;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

[[maybe_unused]] static juce::String upper (juce::String t) { t = t.toUpperCase(); const char* a[][2] = { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" } }; for (auto& p : a) t = t.replace (U8 (p[0]), U8 (p[1])); return t; }
double (*firmament::testClock)() = nullptr;                                             // solo para grabar video en las pruebas
double firmament::ahora() { return testClock != nullptr ? testClock() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
juce::Colour firmament::hex (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
[[maybe_unused]] static juce::Path arcPath (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== tema ====================================================================
Theme firmament::th;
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

void firmament::put (juce::Graphics& g, const juce::Font& f, juce::Colour c, const juce::String& t, RF r, J j) { g.setFont (f); g.setColour (c); g.drawText (t, r, j, true); }
void firmament::outline (juce::Graphics& g, RF r, juce::Colour c, float w, float rad) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * 0.5f), rad, w); }

juce::Path firmament::iconPath (Icon i)                                                // en una caja de 18 x 18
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
void firmament::drawIcon (juce::Graphics& g, Icon i, PF c, float size, juce::Colour col, float w)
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
    if (lleno) { g.setColour (over ? th.acc.brighter (0.12f) : th.acc); g.fillRoundedRectangle (r, 6); }
    const auto c = lleno ? (th.light ? juce::Colours::white : hex (0x1b1d1f)) : muted && ! on && ! over ? th.dim : th.fg;
    if (waiting) { put (g, fonts.at (1, 12), th.acc, U8 ("Mueve…"), r); return; }
    if (stacked) { drawIcon (g, icon, { r.getCentreX(), r.getY() + 12 }, 15, c, 1.55f); put (g, fonts.at (1, 11.5f), c, text, r.withTrimmedTop (18).withHeight (17)); return; }
    if (text.isEmpty()) { drawIcon (g, icon, r.getCentre(), 15, c, 2); return; }
    const auto f = fonts.at (1, px > 0 ? px : tail || led >= 0 ? 12.8f : 13); const float tw = f.getStringWidthFloat (text), extra = (led >= 0 ? 14.0f : 0) + (icon != Icon::none ? 15.0f : 0); float x = r.getCentreX() - (std::min (tw, r.getWidth() - 12) + extra) / 2;
    if (led >= 0) { g.setColour (th.line.interpolatedWith (th.acc, led)); g.fillEllipse (x, r.getCentreY() - 3.5f, 7, 7); x += 14; }
    if (lead) { x = r.getCentreX() - (tw + 20) / 2; drawIcon (g, icon, { x + 6, r.getCentreY() }, 14, on ? th.acc : c, 1.7f); put (g, f, c, text, { x + 20, r.getY(), tw + 2, r.getHeight() }, J::centredLeft); return; }
    put (g, f, c, text, { x, r.getY(), std::min (tw + 1, r.getRight() - x - 4), r.getHeight() }, J::centredLeft); if (icon != Icon::none) drawIcon (g, icon, { x + tw + 10, r.getCentreY() + 0.5f }, 12, c, 2.2f);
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
