#include "Editor.h"
#include "Marca.h"
#include "BinaryData.h"
using namespace cloud;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

static juce::String upper (juce::String t) { t = t.toUpperCase(); const char* a[][2] = { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" } }; for (auto& p : a) t = t.replace (U8 (p[0]), U8 (p[1])); return t; }
static double now() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
static juce::Colour hex (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
static juce::Path arcPath (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== tema ====================================================================
Theme cloud::th;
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

juce::Path cloud::iconPath (Icon i)                                                // en una caja de 18 x 18
{
    juce::Path p; auto poly = [&p] (std::initializer_list<PF> l, bool close = false) { bool f = true; for (auto q : l) { if (f) p.startNewSubPath (q); else p.lineTo (q); f = false; } if (close) p.closeSubPath(); };
    switch (i)
    {
        case Icon::prev: poly ({ { 11, 4 }, { 6, 9 }, { 11, 14 } }); break;
        case Icon::next: poly ({ { 7, 4 }, { 12, 9 }, { 7, 14 } }); break;
        case Icon::chevRight: poly ({ { 7, 4 }, { 12, 9 }, { 7, 14 } }); break;
        case Icon::chevLeft: poly ({ { 11, 4 }, { 6, 9 }, { 11, 14 } }); break;
        case Icon::chevDown: poly ({ { 5, 7 }, { 9, 11 }, { 13, 7 } }); break;
        case Icon::dice: p.addRoundedRectangle (2.5f, 2.5f, 13, 13, 3); break;
        case Icon::half: p.addEllipse (2.5f, 2.5f, 13, 13); break;
        case Icon::folder: poly ({ { 2, 14 }, { 2, 4 }, { 7, 4 }, { 9, 6 }, { 16, 6 }, { 16, 14 } }, true); poly ({ { 9, 8.2f }, { 9, 12.2f } }); poly ({ { 7, 10.2f }, { 11, 10.2f } }); break;
        case Icon::speaker: poly ({ { 3, 7 }, { 3, 11 }, { 5.5f, 11 }, { 9, 14 }, { 9, 4 }, { 5.5f, 7 } }, true); p.addCentredArc (11, 9, 3.2f, 3.2f, 0, 0.65f, 2.5f, true); break;
        case Icon::melody: poly ({ { 6, 13 }, { 6, 4 }, { 14, 2.5f }, { 14, 11.5f } }); p.addEllipse (2, 11.4f, 4, 3.2f); p.addEllipse (10, 9.9f, 4, 3.2f); break;
        case Icon::cuts: for (auto q : { PF { 0.5f, 3 }, PF { 3, 9 }, PF { 5.5f, 5 }, PF { 12.5f, 11 }, PF { 15, 7 }, PF { 17.5f, 3 } }) poly ({ { q.x, 8.5f - q.y / 2 }, { q.x, 8.5f + q.y / 2 } }); for (float y : { 1.0f, 5.0f, 9.0f, 13.0f }) poly ({ { 9, y }, { 9, y + 1.8f } }); break;
        default: break;
    }
    return p;
}
static void drawIcon (juce::Graphics& g, Icon i, PF c, float size, juce::Colour col, float w = 1.7f)
{
    const float s = size / 18; auto t = juce::AffineTransform::translation (-9, -9).scaled (s).translated (c.x, c.y); g.setColour (col);
    g.strokePath (iconPath (i), juce::PathStrokeType (w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t); juce::Path f;
    if (i == Icon::dice) { f.addEllipse (4.7f, 4.7f, 2.6f, 2.6f); f.addEllipse (10.7f, 10.7f, 2.6f, 2.6f); f.addEllipse (7.7f, 7.7f, 2.6f, 2.6f); }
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
    put (g, f, c, text, { x, r.getY(), std::min (tw + 1, r.getRight() - x - 4), r.getHeight() }, J::centredLeft); if (icon != Icon::none) drawIcon (g, icon, { x + tw + 10, r.getCentreY() + 0.5f }, 12, c, 2.2f);
}

//==== perilla =================================================================
Dial::Dial (CloudProcessor& p, Fonts& f, int prm, bool b)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), param (prm), big (b), proc (p), fonts (f), attach (p.apvts, specs()[(size_t) prm].id, *this)
{ setDoubleClickReturnValue (true, specs()[(size_t) prm].def); setMouseDragSensitivity (200); setPopupMenuEnabled (false); }

void Dial::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), D = big ? (param == Riser ? 60.0f : 56.0f) : 32.0f, R = D / 2, x = w / 2, y = big ? 57.0f : 21.0f;
    const float v = (float) valueToProportionOfLength (getValue()), a0 = -2.35619f, a1 = 2.35619f, a = a0 + v * (a1 - a0), from = specs()[(size_t) param].lo < 0 ? 0.0f : a0; const bool over = isMouseOverOrDragging();
    auto at = [x, y] (float ang, float r) { return PF { x + std::sin (ang) * r, y - std::cos (ang) * r }; };

    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f);
    g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1);
    { const float t = big ? D * 0.16f : D * 0.13f, h = big ? 6.0f : 4.5f, k = big ? 3.2f : 2.4f; juce::Path p; p.addRoundedRectangle (-k / 2, -R + t, k, h, k * 0.45f); g.setColour (th.acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }

    if (waiting) { juce::Path c, d; c.addEllipse (x - R - 6, y - R - 6, D + 12, D + 12); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.6f).createDashedStroke (d, c, dash, 2); g.setColour (th.acc); g.fillPath (d); }
    else if (param == Riser) for (int i = 0; i < 25; ++i) { const auto q = at (a0 + (float) i / 24 * (a1 - a0), R + 5); g.setColour ((float) i / 24 <= v + 0.001f && v > 0.004f ? th.acc : th.line); g.fillEllipse (q.x - 1.7f, q.y - 1.7f, 3.4f, 3.4f); }
    else if (param == Rhythm) for (int i = 0; i < 5; ++i) { const auto q = at (a0 + (float) i / 4 * (a1 - a0), 34); g.setColour (i == juce::roundToInt (getValue()) ? th.acc : th.line); g.fillEllipse (q.x - 2.5f, q.y - 2.5f, 5, 5); }
    else if (std::abs (a - from) > 0.03f) { g.setColour (th.acc); g.strokePath (arcPath (x, y, R + (big ? 2.6f : 2.0f), std::min (a, from), std::max (a, from)), juce::PathStrokeType (big ? 1.7f : 1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }

    const auto name = U8 (specs()[(size_t) param].name), val = waiting ? U8 (big ? "Mueve algo…" : "Mueve…") : showValue (param, (float) getValue()); const int cc = proc.ccFor (param); const bool showCC = cc >= 0 && now() < ccUntil;
    if (big)
    {
        put (g, fonts.at (1, 11, 0.045f), th.fg, upper (name), { 0, 0, w, 14 }); put (g, fonts.at (waiting ? 1 : 0, 12.5f), waiting ? th.acc : over ? th.fg : th.dim, val, { 0, 94, w, 17 });
        if (showCC) put (g, fonts.at (1, 11), th.acc, "CC " + juce::String (cc), { 0, 109, w, 14 });
    }
    else { put (g, fonts.at (1, 11.5f), th.fg, name, { 0, 41, w, 15 }); put (g, fonts.at (waiting || showCC ? 1 : 0, 11.5f), waiting || showCC ? th.acc : over ? th.fg : th.dim, showCC ? "CC " + juce::String (cc) : val, { 0, 55, w, 15 }); }
}

//==== pantalla ================================================================
Lcd::Lcd (CloudProcessor& p, Fonts& f) : proc (p), fonts (f) { seen = proc.engine.eventCount; last = now(); }

void Lcd::zone (float& lo, float& hi) const
{
    if (proc.getParam (Mode) > 0.5f)
    {
        lo = 0; hi = 1; auto s = proc.currentSample(); if (s == nullptr || s->audio.cuts.size() < 2) return; float h = -1; for (auto& a : proc.engine.uiHead) h = std::max (h, a.load());
        const float n = (float) s->audio.length(); if (h < 0) { hi = (float) s->audio.cuts[1] / n; return; }
        for (size_t i = 0; i + 1 < s->audio.cuts.size(); ++i) if (h * n < (float) s->audio.cuts[i + 1] || i + 2 == s->audio.cuts.size()) { lo = (float) s->audio.cuts[i] / n; hi = (float) s->audio.cuts[i + 1] / n; return; }
        return;
    }
    const float c = proc.getParam (Pos), sp = proc.getParam (Spray), h = std::max (0.022f, sp * sp * 0.5f + 0.012f); lo = std::max (0.0f, c - h); hi = std::min (1.0f, c + h);
}

// Relampago: la luz corre por dentro en tres nudos, y cada zona prende una sola vez.
// Como mucho 3 por segundo, para que nunca parpadee en grande (fotosensibilidad).
void Lcd::thunder (float x, float y, float power, double t)
{
    if (t - lastBolt < 0.36 + 0.30 * (1 - st.riser)) return; lastBolt = t; auto& r = juce::Random::getSystemRandom();
    const float side = r.nextBool() ? 1.0f : -1.0f, big = 24 + 26 * power, lim = st.half * 0.72f; const float dur = 0.42f + 0.2f * power;
    for (int i = 0; i < 3; ++i)
    {
        const float o = i == 0 ? 0.0f : (i == 1 ? side : -side) * big * (0.9f + 0.7f * r.nextFloat());
        glows.push_back ({ juce::jlimit (st.x - lim, st.x + lim, x + o), juce::jlimit (62.0f, 156.0f, y + (r.nextFloat() - 0.5f) * 46 * (i > 0)), big * (i == 0 ? 0.95f : 0.55f + 0.3f * r.nextFloat()), -(float) i * (0.05f + 0.05f * r.nextFloat()) / dur, dur, 0.7f + 0.5f * power, true });
    }
}

void Lcd::tick (double t)
{
    const float dt = (float) std::min (0.1, t - last); last = t; auto ease = [dt] (float& v, float to, float sp) { v += (to - v) * (1 - std::exp (-dt * sp)); };
    const float pos = proc.getParam (Pos), spray = proc.getParam (Spray), rise = proc.getParam (Riser), bright = std::log (proc.getParam (Bright) / 60.0f) / 5.81f, pump = proc.engine.uiPump;
    const float lv = std::min (1.0f, proc.level.load() * 1.4f); ease (st.energy, lv, lv > st.energy ? 16.0f : 3.0f); ease (st.riser, rise, 9);
    const float duck = (1 - pump) * std::min (1.0f, st.energy * 4 + (proc.engine.activeVoices() > 0 ? 0.5f : 0.0f)), size = std::sqrt (std::min (3.0f, proc.getParam (Size) / 140.0f));
    ease (st.half, (spray < 0.38f ? 100 + 100 * spray / 0.38f : 200 + 115 * (spray - 0.38f) / 0.62f) * (1 - 0.10f * duck) + 14 * st.riser, 9);
    ease (st.x, juce::jlimit (std::min (338.0f, st.half * 0.98f + 14), std::max (346.0f, 672 - st.half * 0.94f), 348 + (pos - 0.46f) * 470), 6); ease (st.tall, (0.94f + 0.06f * size) * (1 - 0.20f * duck) * (1 + 0.10f * st.riser), 16); ease (st.bump, 0.62f + 0.38f * size, 6);
    ease (st.tone, 1.26f - 0.28f * bright + 0.12f * std::min (1.0f, proc.getParam (Density) / 90.0f) - 0.04f, 8); st.time += dt * (1 + 2.2f * st.riser);

    if (taking = proc.isRecording(); taking)                                          // la onda que esta entrando: llena la pantalla en 4 segundos y luego se va juntando
    {
        const int got = (int) std::min<double> (CloudProcessor::kSlots, proc.recordedSeconds() * CloudProcessor::kSlotsPerSecond), n = std::max (160, got); for (int b = 0; b < kBars; ++b) { float m = 0; for (int i = b * n / kBars; i < std::max (b * n / kBars + 1, (b + 1) * n / kBars) && i < got; ++i) m = std::max (m, proc.live[(size_t) i].load (std::memory_order_relaxed)); bars[(size_t) b] = std::pow (std::min (1.0f, m * 1.15f), 0.6f); if (b == std::min (kBars - 1, got * kBars / n)) { bars[(size_t) b] = std::max (0.10f, std::pow (std::min (1.0f, proc.inputLevel.load() * 1.15f), 0.6f)); head = b; } } version = -1;
    }
    else if (version != proc.sampleVersion)
    {
        version = proc.sampleVersion;
        if (auto s = proc.currentSample()) { const auto& q = s->peaks; const size_t n = q.size(); for (size_t b = 0; b < kBars; ++b) { float m = 0; for (size_t i = b * n / kBars; i < (b + 1) * n / kBars; ++i) m = std::max (m, q[i]); bars[b] = std::pow (std::min (1.0f, m), 0.8f); } }
    }
    for (auto& v : lit) v *= std::exp (-dt * 9);
    float lo, hi; zone (lo, hi); const float ox = st.x, half = st.half * 0.86f; const uint32_t c = proc.engine.eventCount.load (std::memory_order_acquire); if (c - seen > 36) seen = c - 36;
    for (; seen != c; ++seen)
    {
        const auto e = proc.engine.events[seen % Engine::kEvents]; const float raw = (e.pos - (lo + hi) / 2) / std::max (0.02f, (hi - lo) / 2), u = std::abs (raw) < 1 ? raw : 1.7f * juce::Random::getSystemRandom().nextFloat() - 0.85f, h = e.y;
        const float x = ox + u * half * 0.82f + (h - 0.5f) * 24, top = 128 * (1 - 0.75f * u * u);
        const float y = 164 - (0.15f + 0.7f * h) * top * st.tall, soft = std::min (1.0f, e.sec * 3);
        glows.push_back ({ x, y, 11 + 11 * soft + 8 * e.hit, 0, 0.14f + std::min (0.45f, e.sec), 0.42f + 0.4f * e.hit, false }); if (e.hit > 0.55f || (e.hit > 0 && st.riser > 0.05f)) thunder (ox + (x - ox) * 0.75f - 0.10f * half, y, std::min (1.0f, e.hit + 0.5f * st.riser), t); { auto& r = juce::Random::getSystemRandom(); drops.push_back ({ x, xOf (e.pos), -0.55f * r.nextFloat(), 0.8f + 0.5f * r.nextFloat() }); }
        lit[(size_t) juce::jlimit (0, kBars - 1, (int) (e.pos * kBars))] = 1;
    }
    for (auto& d : drops) d.life += dt * d.speed / 0.27f; for (auto& f : glows) f.life += dt / f.dur; if (glows.size() > 60) glows.erase (glows.begin(), glows.end() - 60); auto dead = [] (auto& a) { return a.life >= 1; };
    drops.erase (std::remove_if (drops.begin(), drops.end(), dead), drops.end()); glows.erase (std::remove_if (glows.begin(), glows.end(), dead), glows.end());
    int sparks = 0; for (auto& f : glows) sparks += ! f.bolt; const float k = std::pow (std::max (1.0f, (float) sparks / 2.5f), -1.0f); flashes.clear();
    for (auto& f : glows) if (f.life > 0) { const float q = 1 - f.life; flashes.push_back ({ f.x, f.y, f.r, f.a * (f.bolt ? q * q * std::min (1.0f, f.life * 16) : k * q * std::min (1.0f, f.life * 10)) }); }
    art.compute (st, flashes); repaint();
}

void Lcd::rect (juce::Image::BitmapData& d, float x, float y, float w, float h, juce::Colour c, float a) const
{
    x *= scale; y *= scale; w *= scale; h *= scale; const int x0 = std::max (0, (int) x), y0 = std::max (0, (int) y), x1 = std::min (d.width, (int) std::ceil (x + w)), y1 = std::min (d.height, (int) std::ceil (y + h)); const int cr = c.getRed(), cg = c.getGreen(), cb = c.getBlue();
    for (int j = y0; j < y1; ++j)
    {
        const float fy = std::min ((float) j + 1, y + h) - std::max ((float) j, y); auto* p = reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x0, j));
        for (int i = x0; i < x1; ++i, ++p) { const int al = (int) (256 * a * fy * (std::min ((float) i + 1, x + w) - std::max ((float) i, x))); p->setARGB (255, (juce::uint8) (p->getRed() + (((cr - p->getRed()) * al) >> 8)), (juce::uint8) (p->getGreen() + (((cg - p->getGreen()) * al) >> 8)), (juce::uint8) (p->getBlue() + (((cb - p->getBlue()) * al) >> 8))); }
    }
}

void Lcd::paint (juce::Graphics& g)
{
    const float sc = g.getInternalContext().getPhysicalPixelScaleFactor(), W = (float) getWidth(), H = (float) getHeight();
    if (std::abs (sc - scale) > 0.001f || ! back.isValid())
    {
        scale = sc; back = juce::Image (juce::Image::ARGB, juce::roundToInt (W * sc), juce::roundToInt (H * sc), true, juce::SoftwareImageType()); frame = back.createCopy(); juce::Graphics b (back); b.addTransform (juce::AffineTransform::scale (sc));
        juce::ColourGradient gr (hex (0xb9dfcd), 0, 0, hex (0xa3ccb8), W * 0.42f, H * 1.05f, false); gr.addColour (0.55, hex (0xaed6c3)); b.setGradientFill (gr); b.fillAll();
        b.setColour (hex (0x1e3c30).withAlpha (0.035f)); if (sc >= 0.9f) for (int j = 0; j < R; ++j) for (int i = 0; i < C; ++i) b.fillRect ((float) i * P, (float) j * P, P - 0.5f, P - 0.5f);
        b.setGradientFill ({ hex (0x08140f).withAlpha (0.13f), 0, 0, hex (0x08140f).withAlpha (0.0f), 0, 20, false }); b.fillRect (0.0f, 0.0f, W, 20.0f);
    }
    {
        juce::Image::BitmapData d (frame, juce::Image::BitmapData::readWrite), s (back, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), s.getLinePointer (y), (size_t) (d.width * d.pixelStride));
        const auto ink = hex (0x141d19), grey = hex (0x749685); auto px = [&] (int i, int j, juce::Colour c, float a) { rect (d, (float) i * P, (float) j * P, P - 0.3f, P - 0.3f, c, a); };
        for (int j = 0; j < CloudArt::CH; ++j) for (int i = 0; i < CloudArt::CW; ++i) if (const float v = art.size[(size_t) (j * CloudArt::CW + i)]; v > 0) { const float q = std::max (0.8f, 4.6f * v), o = (4.6f - q) / 2; rect (d, (float) i * 5 + o, (float) j * 5 + o, q, q, ink, 1); }

        for (auto& q : drops) { if (q.life < 0) continue; const float a = q.life, x = q.x0 + (q.x1 - q.x0) * a * a * (3 - 2 * a), y = 176 + 50 * a; const int i = (int) (x / P), j = (int) (y / P); px (i, j, ink, 1); px (i, j + 1, ink, 1); }

        float lo, hi; zone (lo, hi); const int cy = 89, a = (int) (xOf (lo) / P), b = (int) (xOf (hi) / P); auto smp = proc.currentSample(); const bool cutsOn = proc.getParam (Mode) > 0.5f;
        if (taking) for (int k = 0; k < kBars; ++k) { const int i = 6 + k * 2, h = k > head ? 0 : juce::roundToInt (bars[(size_t) k] * 11); for (int y = -h; y <= h; ++y) { px (i, cy + y, k > head ? grey : ink, k > head ? 0.8f : 1.0f); if (k == head) px (i + 1, cy + y, ink, 1); } }
        else for (int k = 0; k < kBars; ++k)
        {
            const int i = 6 + k * 2, h = juce::roundToInt (bars[(size_t) k] * 11); if (std::abs (i - a) < 3 || std::abs (i - b) < 3) continue; const bool in = i > a && i < b;
            for (int y = -h; y <= h; ++y) { px (i, cy + y, in ? ink : grey, in ? 1.0f : 0.8f); if (lit[(size_t) k] > 0.06f) px (i + 1, cy + y, ink, lit[(size_t) k]); }
        }
        if (! taking)
        {
        if (cutsOn && smp != nullptr) for (int c : smp->audio.cuts) px ((int) (xOf ((float) c / (float) std::max (1, smp->audio.length())) / P), cy + 14, ink, 0.8f);
        for (int e = 0; e < 2; ++e) { const int x = e ? b : a, s2 = e ? -1 : 1; for (int y = -12; y <= 12; ++y) px (x, cy + y, ink, 1); for (int y : { -12, 12 }) { px (x + s2, cy + y, ink, 1); px (x + 2 * s2, cy + y, ink, 1); } if (! cutsOn) for (int u = -1; u <= 1; u += 2) for (int y = -3; y <= 3; ++y) px (x + u, cy + y, ink, 1); }
        for (auto& v : proc.engine.uiHead) if (const float h = v.load(); h >= 0 && (h < lo || h > hi || cutsOn)) for (int y = -12; y <= 12; y += 2) px ((int) (xOf (h) / P), cy + y, ink, 0.9f);
        }
    }
    juce::Path round; round.addRoundedRectangle (0.0f, 0.0f, W, H, 5); g.saveState(); g.reduceClipRegion (round); g.drawImageTransformed (frame, juce::AffineTransform::scale (1 / scale)); if (dropping) { g.fillAll (hex (0xaed6c3).withAlpha (0.88f)); put (g, fonts.at (1, 20), hex (0x141d19), U8 ("Suelta aquí tu sample"), getLocalBounds().toFloat()); } g.restoreState();
}

void Lcd::mouseMove (const juce::MouseEvent& e)
{
    float lo, hi; zone (lo, hi); const bool edge = proc.getParam (Mode) < 0.5f && e.position.y > 225 && std::min (std::abs (e.position.x - xOf (lo)), std::abs (e.position.x - xOf (hi))) < 9;
    setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}
void Lcd::mouseDown (const juce::MouseEvent& e)
{
    for (int p : { (int) Pos, (int) Spray }) proc.apvts.getParameter (specs()[(size_t) p].id)->beginChangeGesture();
    float lo, hi; zone (lo, hi); const float x = e.position.x; const bool wave = e.position.y > 225; grab = 1; grabOff = 0; startY = e.position.y; startSpray = proc.getParam (Spray);
    if (wave && proc.getParam (Mode) < 0.5f) { if (std::min (std::abs (x - xOf (lo)), std::abs (x - xOf (hi))) < 9) grab = 2; else if (x > xOf (lo) && x < xOf (hi)) grabOff = xOf (proc.getParam (Pos)) - x; else grab = 1; } else grab = 3;
    if (grab == 3) grabOff = xOf (proc.getParam (Pos)) - x;
    mouseDrag (e);
}
void Lcd::mouseDrag (const juce::MouseEvent& e)
{
    auto set = [this] (int p, float v) { proc.apvts.getParameter (specs()[(size_t) p].id)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v)); }; const float p = (e.position.x + grabOff - 18) / 648;
    if (grab == 2) set (Spray, std::sqrt (std::max (0.0f, 2 * (std::abs (p - proc.getParam (Pos)) - 0.012f))));
    else { set (Pos, p); if (grab == 3 && std::abs (e.position.y - startY) > 6) set (Spray, startSpray + (startY - e.position.y) / 200); }
}
void Lcd::mouseUp (const juce::MouseEvent&) { for (int p : { (int) Pos, (int) Spray }) proc.apvts.getParameter (specs()[(size_t) p].id)->endChangeGesture(); }

//==== teclado =================================================================
RF Keys::area (int i) const
{
    const float ww = ((float) getWidth() - pd * 2) / 22; int w = 0; for (int k = 0; k < i; ++k) w += ! black (k); const int c = i % 12;
    if (! black (i)) return { pd + (float) w * ww + gap / 2, pd, ww - gap, (float) getHeight() - pd * 2 };
    return { pd + (float) w * ww - bw / 2 + (c == 1 || c == 6 ? -1.3f : c == 3 || c == 10 ? 1.3f : 0.0f), pd, bw, bh };
}
int Keys::noteAt (PF p) const { for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < count; ++i) if (black (i) == (pass == 0) && area (i).expanded (1.3f, 7).contains (p)) return lo + i; return -1; }
void Keys::play (int n) { if (n == held) return; if (held >= 0) proc.keyboard.noteOff (1, held, 0); held = n; if (held >= 0) proc.keyboard.noteOn (1, held, 0.8f); }
void Keys::tick()
{
    const int type = juce::roundToInt (proc.getParam (ScaleType)), root = juce::roundToInt (proc.getParam (ScaleRoot)); const bool cutMode = proc.getParam (Mode) > 0.5f; int n = 0; if (cutMode) if (auto s = proc.currentSample()) n = (int) s->audio.cuts.size() - 1;
    bool dirty = false;
    for (int i = 0; i < count; ++i)
    {
        bool l = proc.engine.uiNotes[(size_t) (lo + i)] != 0; if (cutMode) for (int ch = 1; ch <= 16 && ! l; ++ch) l = proc.keyboard.isNoteOn (ch, lo + i);
        const bool gd = cutMode ? i < n : type == Libre ? ! black (i) : inScale (lo + i, root, type); if (l != lit[(size_t) i] || gd != good[(size_t) i]) { lit[(size_t) i] = l; good[(size_t) i] = gd; dirty = true; }
    }
    if (dirty) repaint();
}
void Keys::paint (juce::Graphics& g)
{
    g.setColour (th.tray); g.fillRoundedRectangle (getLocalBounds().toFloat(), 14);
    auto key = [&] (int i)
    {
        const auto r = area (i); const bool on = lit[(size_t) i], gd = good[(size_t) i]; const float rb = i == 0 ? 8.0f : 4.0f; juce::Path p; p.startNewSubPath (r.getX() + 1.5f, r.getY()); p.lineTo (r.getRight() - 1.5f, r.getY()); p.quadraticTo (r.getRight(), r.getY(), r.getRight(), r.getY() + 1.5f);
        p.lineTo (r.getRight(), r.getBottom() - 4); p.quadraticTo (r.getRight(), r.getBottom(), r.getRight() - 4, r.getBottom()); p.lineTo (r.getX() + rb, r.getBottom()); p.quadraticTo (r.getX(), r.getBottom(), r.getX(), r.getBottom() - rb); p.lineTo (r.getX(), r.getY() + 1.5f); p.quadraticTo (r.getX(), r.getY(), r.getX() + 1.5f, r.getY()); p.closeSubPath();
        if (on) { for (int k = 3; k > 0; --k) { g.setColour (th.acc.withAlpha (0.13f)); g.strokePath (p, juce::PathStrokeType ((float) k * 1.8f)); } juce::ColourGradient c (th.keyA, 0, r.getY(), th.keyA, 0, r.getBottom(), false); c.addColour (0.55, th.keyB); g.setGradientFill (c); }
        else if (gd) { g.setColour (th.keyShadow); g.fillPath (p, juce::AffineTransform::translation (0, 1.4f)); juce::ColourGradient c (th.on2, 0, r.getY(), th.on1, 0, r.getBottom(), false); c.addColour (0.25, th.on1); g.setGradientFill (c); }
        else g.setColour (th.off);
        g.fillPath (p);
    };
    for (int i = 0; i < count; ++i) if (! black (i)) key (i);
    for (int i = 0; i < count; ++i) if (black (i)) { auto r = area (i).expanded (2.4f, 0).withTop (0).withBottom (pd + bh + 2.4f); juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 5, 5, false, false, true, true); g.setColour (th.tray); g.fillPath (p); key (i); }
}

//==== volumen =================================================================
void VolumeBar::tick()
{
    const float l = proc.level, m = juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (l, -60.0f) / 48.0f), old = meter; if (l > 0.985f) hot = now() + 0.4; meter = m > meter ? m : meter + (m - meter) * 0.2f; if (proc.level > 0.0001f) proc.level = l * 0.93f;
    if (std::abs (old - meter) > 0.003f || dragging) repaint();
}
void VolumeBar::paint (juce::Graphics& g)
{
    const float v = proc.getParam (Volume), y = (float) getHeight() / 2, x0 = 22, w = 92; drawIcon (g, Icon::speaker, { 8, y }, 15, th.dim); g.setColour (th.line); g.fillRoundedRectangle (x0, y - 2, w, 4, 2);
    if (meter > 0.01f) { g.setColour (now() < hot ? hex (0xff5a4d) : th.acc); g.fillRoundedRectangle (x0, y - 2, std::max (4.0f, w * meter), 4, 2); }
    const float x = x0 + w * v; g.setColour (th.kShadow); g.fillEllipse (x - 6.5f, y - 5, 13, 13); g.setGradientFill ({ th.k1.brighter (th.light ? 0.0f : 0.25f), x, y - 6, th.k2.brighter (th.light ? 0.0f : 0.2f), x, y + 6, false }); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (waiting ? th.acc : th.kEdge); g.drawEllipse (x - 6, y - 6, 12, 12, waiting ? 1.6f : 1);
}
void VolumeBar::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight(); return; } dragging = true; proc.apvts.getParameter (specs()[Volume].id)->beginChangeGesture(); mouseDrag (e); }
void VolumeBar::mouseDrag (const juce::MouseEvent& e) { if (dragging) { proc.apvts.getParameter (specs()[Volume].id)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - 22) / 92)); repaint(); } }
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
CloudEditor::CloudEditor (CloudProcessor& p)
    : AudioProcessorEditor (p), pop (fonts), lcd (p, fonts), proc (p), prev (fonts, {}, Icon::prev), next (fonts, {}, Icon::next), preset (fonts, {}), dice (fonts, {}, Icon::dice), midi (fonts, "MIDI"), theme (fonts, {}, Icon::half), pro (fonts, "Pro", Icon::chevRight),
      melody (fonts, U8 ("Melodía"), Icon::melody), cuts (fonts, "Trozos", Icon::cuts), scale (fonts, "Libre", Icon::chevDown), hold (fonts, "Hold"), volume (p), keys (p)
{
    setLookAndFeel (&look);
    { setTheme (! proc.settingsFolder().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); }
    addAndMakeVisible (content);
    auto place = [this] (juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    place (prev, 282, 15, 30, 30); place (preset, 319, 15, 150, 30); place (next, 476, 15, 30, 30); place (dice, 513, 15, 30, 30); place (midi, 571, 15, 63, 30); place (theme, 641, 15, 30, 30); place (pro, 678, 15, 60, 30);
    place (lcd, 38, 119, 684, 318); place (volume, 546, 62, 124, 26); content.addAndMakeVisible (file); content.addAndMakeVisible (rec);
    place (melody, 22, 612, 75, 40); place (cuts, 105, 612, 75, 40); place (scale, 22, 660, 75, 40); place (hold, 105, 660, 75, 40); place (keys, 198, 612, 540, 88);
    melody.stacked = cuts.stacked = true; cuts.muted = melody.muted = true; scale.tail = true; midi.led = 0; hold.led = 0;

    prev.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); }; preset.onClick = [this] { openPresets(); }; dice.onClick = [this] { proc.surprise(); };
    dice.onRight = [this] { pop.list ({ 513, 50 }, { { "Deshacer", proc.canUndo() }, { "Rehacer", proc.canRedo() } }, [this] (int i) { if (i == 0) proc.undo(); else proc.redo(); }, 148); };
    midi.onClick = [this] { midiMenu(); }; theme.onClick = [this] { setTheme (! th.light, true); }; pro.onClick = [this] { setPro (! proc.proOpen); };
    melody.onClick = [this] { proc.setParam (Mode, 0); }; cuts.onClick = [this] { proc.setParam (Mode, 1); }; scale.onClick = [this] { openScale(); }; hold.onClick = [this] { proc.setParam (Hold, proc.getParam (Hold) > 0.5f ? 0.0f : 1.0f); };
    melody.onRight = cuts.onRight = [this] { openKnobMenu (Mode, { 60, 560 }); }; hold.onRight = [this] { openKnobMenu (Hold, { 140, 560 }); }; volume.onRight = [this] { openKnobMenu (Volume, { 560, 92 }); };

    file.onClick = file.onRight = [this] { sampleMenu(); };
    file.draw = [this] (juce::Graphics& g, bool over) { const bool msg = now() < noteUntil; auto r = file.getLocalBounds().toFloat(); const auto c = msg ? th.acc : th.fg; drawIcon (g, Icon::folder, { 8, r.getCentreY() }, 15, c); juce::String n = msg ? note : U8 ("Cargar sample"); if (! msg) if (auto s = proc.currentSample()) n = s->name; put (g, fonts.at (1, 13.5f), over && ! msg ? th.acc : c, n, r.withTrimmedLeft (23), J::centredLeft); };
    rec.onClick = [this] { if (proc.isRecording()) { finishTake(); return; } if (const auto e = proc.startRecording(); e.isNotEmpty()) message (e); else { recSince = now(); message (U8 ("Esperando sonido…")); } layoutInfo(); };
    rec.draw = [this] (juce::Graphics& g, bool over)
    {
        const bool on = proc.isRecording(); const float y = (float) rec.getHeight() / 2; g.setColour (on ? th.acc : over ? th.fg : th.dim); g.drawEllipse (1, y - 7, 14, 14, 1.5f); g.setColour (th.acc); if (on) g.fillRoundedRectangle (5, y - 3, 6, 6, 1.5f); else g.fillEllipse (5, y - 3, 6, 6);
        const int s = (int) proc.recordedSeconds(); put (g, fonts.at (1, 13), on ? th.acc : th.fg, on ? (s == 0 && proc.recordedSeconds() <= 0 ? juce::String ("Parar") : juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2)) : juce::String ("Grabar"), rec.getLocalBounds().toFloat().withTrimmedLeft (22), J::centredLeft);
    };

    auto dial = [this] (int prm, bool big, int x, int y, int w, int h)
    {
        dials.push_back (std::make_unique<Dial> (proc, fonts, prm, big)); auto& d = *dials.back(); content.addAndMakeVisible (d); d.setBounds (x, y, w, h);
        d.onRight = [this, prm, &d] (juce::Point<int> q) { openKnobMenu (prm, { (float) (d.getX() + q.x) + 4, (float) (d.getY() + q.y) + 4 }); };
    };
    for (int i = 0; i < 8; ++i) dial (i, true, juce::roundToInt (22 + (float) i * 89.5f), 478, 89, 124);
    const int grid[7][4] = { { Density, Advance, Reverse, Soft }, { Shimmer, Width, PumpDiv, PumpCurve }, { Tune, Detune, Root, Glide }, { Att, Dec, Sus, Rel }, { Unison, Sat, Sub, Reso }, { RisRhythm, RisTone, RisBright, RisSpace }, { LfoRate, LfoAmt, LfoDest, Mono } };
    for (int r = 0; r < 7; ++r) for (int c = 0; c < 4; ++c) dial (grid[r][c], false, 770 + juce::roundToInt ((float) c * 74.5f), 34 + r * 96 + 20, 74, 72);
    content.addChildComponent (pop); layoutInfo();

    setResizable (true, true); { const int g = proc.settingsFolder().getChildFile ("tamano.txt").loadFileAsString().getIntValue(); lastZoom = juce::jlimit (0.5, 2.0, (g > 0 ? g : kAbre) / (double) W1); } fitWindow();
    setWantsKeyboardFocus (proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone); seenMidi = proc.midiCount; timerCallback(); startTimerHz (30);
}
CloudEditor::~CloudEditor() { if (cambio) { proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("tamano.txt").replaceWithText (juce::String (ancho)); } proc.learnTarget = -1; setLookAndFeel (nullptr); }

void CloudEditor::fitWindow()
{
    const double z = lastZoom; const int w = baseWidth(); content.setBounds (0, 0, w, H); pop.setBounds (0, 0, w, H);
    auto* c = getConstrainer(); c->setFixedAspectRatio (0); c->setSizeLimits (juce::roundToInt (w * 0.5), juce::roundToInt (H * 0.5), w * 2, H * 2); c->setFixedAspectRatio ((double) w / H);
    lastZoom = z; setSize (juce::roundToInt (w * z), juce::roundToInt (H * z)); resized();
}
void CloudEditor::resized() { if (getWidth() < 10) return; lastZoom = (double) getWidth() / baseWidth(); content.setTransform (juce::AffineTransform::scale ((float) lastZoom)); if (const int a = juce::roundToInt (W1 * lastZoom); ancho != a) { cambio = ancho > 0; ancho = a; } }
void CloudEditor::setPro (bool on) { if (on == proc.proOpen) return; const double z = lastZoom; proc.proOpen = on; lastZoom = z; pop.close(); fitWindow(); content.repaint(); }

void CloudEditor::setTheme (bool l, bool save)
{
    th.apply (l, 0); repaint(); content.repaint(); for (auto* c : content.getChildren()) c->repaint();
    if (save) { proc.settingsFolder().createDirectory(); proc.settingsFolder().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); }
}

void CloudEditor::layoutInfo() { rec.setBounds (462, 62, 68, 26); file.setBounds (22, 62, 424, 26); rec.repaint(); }
void CloudEditor::finishTake()
{
    const auto e = proc.finishRecording(); recSince = 0; if (e.isNotEmpty()) message (e); else if (auto s = proc.currentSample()) message (s->name + (s->pitched ? ", suena en " + noteName (juce::roundToInt (proc.getParam (Root))) : U8 (" quedó cargada"))); layoutInfo();
}

void CloudEditor::paintContent (juce::Graphics& g)
{
    const float w = (float) baseWidth(); g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll();
    firmament::pon (g, 22, 30.0f, 18, th.acc); put (g, fonts.at (1, 17, -0.008f), th.fg, "Granular Cloud", { 47, 15, 215, 30 }, J::centredLeft);
    { const auto f = fonts.at (0, 13.5f); put (g, f, th.dim, "BPM", { 600, 62, 138, 26 }, J::centredRight); put (g, f, th.fg, juce::String (shownBpm), { 560, 62, 178 - f.getStringWidthFloat (" BPM"), 26 }, J::centredRight); }
    g.setColour (th.kShadow.withMultipliedAlpha (0.5f)); g.fillRoundedRectangle (22, 102, 716, 358, 14); g.setColour (th.frame); g.fillRoundedRectangle (22, 100, 716, 358, 14); g.setColour (hex (0x17181a)); g.fillRoundedRectangle (26, 104, 708, 350, 11); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (36.5f, 117.5f, 687, 321, 6.5f);
    g.setColour (th.line.withMultipliedAlpha (0.8f)); for (int i : { 3, 5, 7 }) g.fillRect (22 + (float) i * 89.5f - 1, 500.0f, 1.0f, 88.0f);
    if (proc.proOpen)
    {
        outline (g, { 760, 22, w - 760 - 22, 684 }, th.line, 1, 12); const auto f = fonts.at (2, 12.5f);
        const std::pair<const char*, const char*> heads[7] = { { "Granos", nullptr }, { "Aire", "Bombeo" }, { "Afinación", nullptr }, { "Envolvente", nullptr }, { "Fuerza", nullptr }, { "Subida mueve", nullptr }, { "Vaivén", "Voces" } };
        for (int r = 0; r < 7; ++r) { const float y = 34 + (float) r * 96; put (g, f, th.fg, U8 (heads[r].first), { 776, y, 140, 17 }, J::centredLeft); if (heads[r].second) put (g, f, th.fg, U8 (heads[r].second), { r == 1 ? 925.0f : 999.5f, y, 100, 17 }, J::centredLeft); }
    }
}

static juce::String scaleLabel (int root, int type) { static const char* suf[] = { "m", "", "", " dór", " frig", " pent" }; return type == Libre ? juce::String ("Libre") : U8 (specs()[ScaleRoot].options[(size_t) root]) + U8 (suf[type]); }

void CloudEditor::timerCallback()
{
    const double t = now(); lcd.tick (t); keys.tick(); volume.tick();
    if (const int l = proc.learned.exchange (-1); l >= 0)
    {
        for (auto& d : dials) if (d->param == l) d->ccUntil = t + 4;
        if (wizard >= 0) { if (++wizard < 8) proc.beginLearn (wizard); else { wizard = -1; proc.saveMapAsDefault(); message ("Tus 8 perillas quedaron listas"); } }
        else { proc.saveMapAsDefault(); if (l == Hold || l == Mode || l == Volume) message ("Conectado a CC " + juce::String (proc.ccFor (l))); }
    }
    const int want = proc.learnTarget; for (auto& d : dials) { const bool w = d->param == want; if (w != d->waiting) { d->waiting = w; d->repaint(); } else if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } }
    volume.waiting = want == Volume; hold.set (hold.waiting, want == Hold); melody.set (melody.waiting, want == Mode); cuts.set (cuts.waiting, want == Mode);

    preset.set (preset.text, proc.presetName); const bool cut = proc.getParam (Mode) > 0.5f; melody.set (melody.on, ! cut); cuts.set (cuts.on, cut); const bool h = proc.getParam (Hold) > 0.5f; hold.set (hold.on, h); hold.set (hold.led, h ? 1.0f : 0.0f);
    scale.set (scale.text, scaleLabel (juce::roundToInt (proc.getParam (ScaleRoot)), juce::roundToInt (proc.getParam (ScaleType)))); pro.set (pro.on, proc.proOpen); pro.set (pro.icon, proc.proOpen ? Icon::chevLeft : Icon::chevRight); theme.set (theme.on, false);
    if (const int c = proc.midiCount; c != seenMidi) { seenMidi = c; midi.led = 1; midi.repaint(); } else if (midi.led > 0) { midi.led = std::max (0.0f, midi.led - 0.07f); midi.repaint(); }
    midi.set (midi.text, want >= 0 ? juce::String ("Listo") : juce::String ("MIDI")); midi.set (midi.on, want >= 0);
    if (const int b = juce::roundToInt (proc.hostBpm.load()); b != shownBpm) { shownBpm = b; content.repaint (640, 60, 100, 30); }
    if (shownSample != proc.sampleVersion) { shownSample = proc.sampleVersion; file.repaint(); } if (noteUntil > 0 && t > noteUntil) { noteUntil = 0; file.repaint(); }
    if (proc.isRecording())
    {
        if (proc.recordedSeconds() >= CloudProcessor::kMaxSeconds) finishTake(); else if (proc.recordedSeconds() > 0) { if (recSince > 0) { recSince = 0; noteUntil = 0; } if (noteUntil <= 0) { note = U8 ("Grabando tu sample"); noteUntil = t + 0.4; file.repaint(); } else noteUntil = std::max (noteUntil, t + 0.4); }
        else if (recSince > 0 && t - recSince > 4) { recSince = t; message (U8 ("No llega sonido: mándale una pista a esta")); }
    }
    if (const int r = proc.isRecording() ? (int) (proc.recordedSeconds() * 4) : -1; r != shownRec) { shownRec = r; layoutInfo(); }
}
void CloudEditor::message (juce::String s) { note = std::move (s); noteUntil = now() + 4.5; file.repaint(); }

//==== MIDI Learn ==============================================================
void CloudEditor::learn (int p) { wizard = -1; proc.beginWizardMemory(); proc.beginLearn (p); }
void CloudEditor::startWizard() { proc.beginWizardMemory(); wizard = 0; proc.beginLearn (0); message ("Gira tus perillas en orden"); }
void CloudEditor::openKnobMenu (int p, PF at)
{
    const int cc = proc.ccFor (p); const bool w = proc.learnTarget == p;
    pop.list (at, { { w ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, p, w] (int i)
    { if (i == 0) { if (w) proc.learnTarget = -1; else learn (p); } if (i == 1) { proc.forget (p); proc.saveMapAsDefault(); } }, 160);
}
void CloudEditor::midiMenu()
{
    if (proc.learnTarget >= 0) { proc.learnTarget = -1; if (wizard >= 0) proc.saveMapAsDefault(); wizard = -1; return; }
    pop.list ({ 571, 50 }, { { "Conectar mis 8 perillas", true }, { "Restablecer MIDI", true } }, [this] (int i) { if (i == 0) startWizard(); else { proc.resetMap(); proc.saveMapAsDefault(); message ("MIDI restablecido"); } });
}

//==== menus grandes ===========================================================
juce::Array<juce::File> CloudEditor::userPresets() const { auto l = proc.documentsFolder().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.nube"); l.sort(); return l; }
void CloudEditor::stepPreset (int d)
{
    const auto& l = presets(); int at = -1; for (int i = 0; i < (int) l.size(); ++i) if (proc.presetName == U8 (l[(size_t) i].name)) at = i;
    const int n = (int) l.size(); at = at < 0 ? (d > 0 ? 0 : n - 1) : (at + d + n) % n; group = l[(size_t) at].group; proc.applyPreset (at);
}
void CloudEditor::openPresets()
{
    for (auto& p : presets()) if (proc.presetName == U8 (p.name)) group = p.group; scroll = 0; const RF b { 260, 52, 478, 312 };
    pop.show (b, [this, b] (Pop& q)
    {
        float y = b.getY() + 8; for (int i = 0; i < 5; ++i, y += 34) q.items.push_back ({ Pop::Cat, { b.getX() + 8, y, 116, 34 }, U8 (presetGroups[i]), {}, 1000 + i, group == i });
        q.items.push_back ({ Pop::Line, { b.getX() + 11, y + 9, 109, 1 } }); y += 19; q.items.push_back ({ Pop::Cat, { b.getX() + 8, y, 116, 34 }, U8 ("Míos"), {}, 1005, group == 5 }); q.items.push_back ({ Pop::Cat, { b.getX() + 8, y + 34, 116, 34 }, "Guardar", {}, 1006 });
        q.items.push_back ({ Pop::Line, { b.getX() + 131, b.getY(), 1, b.getHeight() } }); const float x = b.getX() + 140, w = b.getWidth() - 148; float yy = b.getY() + 8;
        if (group < 5) { const auto& l = presets(); for (int i = 0; i < (int) l.size(); ++i) if (l[(size_t) i].group == group) { q.items.push_back ({ Pop::Preset, { x, yy, w, 37 }, U8 (l[(size_t) i].name), {}, i, proc.presetName == U8 (l[(size_t) i].name) }); yy += 37; } }
        else { const auto l = userPresets(); if (l.isEmpty()) q.items.push_back ({ Pop::Label, { x + 11, yy, w, 37 }, U8 ("Aquí aparecen los que guardes") }); scroll = juce::jlimit (0, std::max (0, l.size() - 8), scroll); for (int i = scroll; i < std::min (l.size(), scroll + 8); ++i) { const auto n = l[i].getFileNameWithoutExtension(); q.items.push_back ({ Pop::Preset, { x, yy, w, 37 }, n, {}, 500 + i, proc.presetName == n }); yy += 37; } }
    }, [this] (int id)
    {
        if (id == 1006)
        {
            pop.close(); const auto dir = proc.documentsFolder().getChildFile ("Presets"); dir.createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Guardar preset", dir.getChildFile ("Mi nube.nube"), "*.nube");
            chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { auto f = c.getResult(); if (f != juce::File()) message (proc.saveUserPreset (f.withFileExtension ("nube")) ? U8 ("Guardado en Míos") : U8 ("No pude guardar ahí")); });
        }
        else if (id >= 1000) { group = id - 1000; scroll = 0; } else if (id >= 500) { const auto l = userPresets(); if (juce::isPositiveAndBelow (id - 500, l.size())) proc.loadUserPreset (l[id - 500]); } else proc.applyPreset (id);
    }, true);
    pop.onWheel = [this] (int d) { scroll = std::max (0, scroll + d); };
}
void CloudEditor::openScale()
{
    const RF b { 22, 361, 292, 285 };
    pop.show (b, [this, b] (Pop& q)
    {
        float y = b.getY() + 14; const float x = b.getX() + 14, w = b.getWidth() - 28;
        auto grid = [&] (const char* title, int prm, int cols, int id0) { q.items.push_back ({ Pop::Label, { x, y, w, 16 }, U8 (title) }); y += 24; const auto& o = specs()[(size_t) prm].options; const float cw = (w - 6 * (float) (cols - 1)) / (float) cols; for (int i = 0; i < (int) o.size(); ++i) q.items.push_back ({ Pop::Chip, { x + (float) (i % cols) * (cw + 6), y + (float) (i / cols) * 35, cw, 29 }, U8 (o[(size_t) i]), {}, id0 + i, juce::roundToInt (proc.getParam (prm)) == i }); y += (float) (((int) o.size() + cols - 1) / cols) * 35 + 8; };
        grid ("Nota", ScaleRoot, 6, 0); grid ("Escala", ScaleType, 3, 100); grid ("Acorde con un dedo", Chord, 4, 200);
    }, [this] (int id) { if (id >= 200) proc.setParam (Chord, (float) (id - 200)); else if (id >= 100) proc.setParam (ScaleType, (float) (id - 100)); else { proc.setParam (ScaleRoot, (float) id); if (juce::roundToInt (proc.getParam (ScaleType)) == Libre) proc.setParam (ScaleType, Menor); } }, true);
}

//==== samples =================================================================
void CloudEditor::load (const juce::File& f)
{
    const auto err = proc.loadFile (f); if (err.isNotEmpty()) message (err); else if (auto s = proc.currentSample()) message (s->pitched ? "Suena en " + noteName (juce::roundToInt (proc.getParam (Root))) + U8 (", ya está afinado") : U8 ("Cargado, sin una nota clara"));
}
void CloudEditor::filesDropped (const juce::StringArray& f, int, int) { lcd.dropping = false; if (! f.isEmpty()) load (juce::File (f[0])); }
void CloudEditor::chooseSample()
{
    auto s = proc.currentSample(); juce::File dir (s != nullptr && s->path.isNotEmpty() ? juce::File (s->path).getParentDirectory() : juce::File::getSpecialLocation (juce::File::userMusicDirectory));
    chooser = std::make_unique<juce::FileChooser> ("Elige un sample", dir, "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) load (c.getResult()); });
}
void CloudEditor::sampleMenu()
{
    std::vector<std::pair<juce::String, bool>> r { { "Cargar sample...", true } }; for (auto* n : kFactoryNames) r.push_back ({ "Ejemplo: " + U8 (n), true }); const int last = (int) r.size(); if (proc.takesFolder().isDirectory()) r.push_back ({ "Abrir mis tomas", true });
    pop.list ({ 22, 92 }, r, [this, last] (int i) { if (i == 0) chooseSample(); else if (i == last) proc.takesFolder().revealToUser(); else proc.loadFactory (i - 1); });
}
bool CloudEditor::keyStateChanged (bool)
{
    if (proc.wrapperType != juce::AudioProcessor::wrapperType_Standalone) return false; const char* row = "awsedftgyhujkolp"; bool any = false;
    for (int i = 0; row[i] != 0; ++i) { const bool d = juce::KeyPress::isKeyCurrentlyDown (row[i]) || juce::KeyPress::isKeyCurrentlyDown (row[i] - 32); if (d != pcKeys[i]) { pcKeys[i] = d; if (d) proc.keyboard.noteOn (1, 48 + i, 0.8f); else proc.keyboard.noteOff (1, 48 + i, 0); any = true; } }
    return any;
}
