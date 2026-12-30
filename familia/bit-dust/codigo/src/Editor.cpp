#include "Editor.h"
#include "Marca.h"
using namespace bdt;
using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;
static juce::Path arco (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }

//==== perilla =================================================================
void Perilla::pon (float v) { proc.param ("calidad")->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v)); }
void Perilla::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); return; } toma = true; v0 = proc.calidad(); antes = e.position; proc.param ("calidad")->beginChangeGesture(); }
void Perilla::mouseDrag (const juce::MouseEvent& e) { if (! toma) return; const auto d = e.position - antes; antes = e.position; v0 = juce::jlimit (0.0f, 1.0f, v0 + (d.x - d.y) / (e.mods.isShiftDown() || e.mods.isCommandDown() ? 1400.0f : 230.0f)); pon (v0); }
void Perilla::mouseUp (const juce::MouseEvent&) { if (toma) proc.param ("calidad")->endChangeGesture(); toma = false; }
void Perilla::mouseDoubleClick (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return; pon (1); v0 = 1; }
void Perilla::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { auto* p = proc.param ("calidad"); p->beginChangeGesture(); pon (proc.calidad() + w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.12f)); p->endChangeGesture(); }
void Perilla::tick() { const float v = proc.calidad(); const int m = proc.crush(); if (std::abs (v - ultima) > 1e-5f || m != modo) { ultima = v; modo = m; repaint(); } if (ccHasta > 0 && ahora() > ccHasta) { ccHasta = 0; repaint(); } }
void Perilla::paint (juce::Graphics& g)
{
    const float v = proc.calidad(), w = (float) getWidth(), R = D / 2, x = w / 2, y = 10 + R, a0 = -2.35619f, a = a0 + v * 4.71239f; const bool over = isMouseOverOrDragging();
    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f); g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1);
    { juce::Path p; p.addRoundedRectangle (-D * 0.018f, -R + D * 0.12f, D * 0.036f, D * 0.10f, D * 0.016f); g.setColour (th.acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }
    if (espera) { juce::Path c, d; c.addEllipse (x - R - 5, y - R - 5, D + 10, D + 10); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.8f).createDashedStroke (d, c, dash, 2); g.setColour (th.acc); g.fillPath (d); }
    else { g.setColour (th.line); g.strokePath (arco (x, y, R + 5, a0, -a0), juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); if (v > 0.004f) { g.setColour (th.acc); g.strokePath (arco (x, y, R + 5, a0, a), juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
    const bool cc = ahora() < ccHasta; put (g, fonts.at (espera || cc ? 1 : 0, D > 110 ? 14.5f : D > 90 ? 13.5f : 12.0f), espera || cc ? th.acc : over ? th.fg : th.dim, espera ? U8 ("Mueve algo…") : cc ? "CC " + juce::String (proc.cc.load()) : DustProcessor::texto (1 - v, proc.crush()), { 0, y + R * 0.86f + 10, w, 20 });
}

//==== interruptor =============================================================
void Palanca::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (1).withTrimmedBottom (2).reduced (1, 0); { const auto k = hex (th.light ? 0xdee2e4 : 0x1b1d1f), q = hex (th.light ? 0xecefef : 0x25282a); juce::Path p; p.addRoundedRectangle (r, 9); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.06f)); g.fillRoundedRectangle (r.translated (0, 1.2f), 9); g.setGradientFill ({ k, 0, r.getY(), q, 0, r.getBottom(), false }); g.fillPath (p); juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (p); for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.026f : 0.075f)); g.drawRoundedRectangle (r.translated (0.4f, 0.9f).expanded (0.5f), 9, 1.5f + (float) i * 1.7f); } g.setColour (juce::Colours::black.withAlpha (th.light ? 0.10f : 0.35f)); g.drawRoundedRectangle (r, 9, 1); }
    const float m = 4, w = (r.getWidth() - 2 * m) / 2; const RF t (r.getX() + m + w * va, r.getY() + m, w, r.getHeight() - 2 * m - 1.5f);
    { juce::Graphics::ScopedSaveState z (g); juce::Path cl; cl.addRoundedRectangle (r, 9); g.reduceClipRegion (cl); for (int i = 1; i < 5; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.022f : 0.08f)); g.fillRoundedRectangle (t.translated (0, 1.5f).expanded ((float) i * 1.3f), 6.5f + (float) i); } }
    g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (t.translated (0, 2.3f), 6.5f); g.setGradientFill ({ th.k1, 0, t.getY(), th.k2, 0, t.getBottom(), false }); g.fillRoundedRectangle (t, 6.5f); g.setColour (th.kEdge); g.drawRoundedRectangle (t, 6.5f, 1); const bool alta = r.getHeight() > 48;
    for (int i = 0; i < 2; ++i)
    {
        const float v = i ? va : 1 - va; const auto c = th.dim.withAlpha (isMouseOver() ? 1.0f : 0.75f).interpolatedWith (th.acc, v); const PF q { r.getX() + m + w * ((float) i + 0.5f), t.getCentreY() }; put (g, fonts.at (1, 11.5f), c, i ? "Crush" : "Cut", { q.x - 40, q.y - (alta ? 19.0f : 9.0f), 80, 18 }); if (! alta) continue;
        g.setColour (c); if (i == 0) { juce::Path p; p.startNewSubPath (q.x - 11, q.y + 5); p.lineTo (q.x - 1, q.y + 5); p.cubicTo (q.x + 5, q.y + 5, q.x + 5, q.y + 15, q.x + 11, q.y + 15); g.strokePath (p, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } else { juce::Path p; bool f = true; for (auto z : { PF { -11, 15 }, { -11, 10 }, { -6, 10 }, { -6, 5 }, { 0, 5 }, { 0, 12 }, { 6, 12 }, { 6, 8 }, { 11, 8 } }) { if (f) p.startNewSubPath (q + z); else p.lineTo (q + z); f = false; } g.strokePath (p, juce::PathStrokeType (1.9f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded)); }
    }
}

//==== pantalla ================================================================
void Pantalla::oye (float dt)                                                       // 32 zonas de lo que esta saliendo, de 50 Hz a 18 kHz
{
    constexpr int N = 1024; std::array<float, N> re, im {}; const unsigned h = proc.cabeza.load (std::memory_order_acquire); float pico = 0; for (int i = 0; i < N; ++i) { const float s = proc.vista[(size_t) ((h - (unsigned) N + (unsigned) i) % (unsigned) DustProcessor::kVista)].load (std::memory_order_relaxed); pico = std::max (pico, std::abs (s)); re[(size_t) i] = s * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N)); }
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (re[(size_t) i], re[(size_t) j]); }
    for (int len = 2; len <= N; len <<= 1) for (int k = 0; k < len / 2; ++k) { const float wr = std::cos (-6.2831853f * (float) k / (float) len), wi = std::sin (-6.2831853f * (float) k / (float) len); for (int i = k; i < N; i += len) { const auto p = (size_t) i, q = (size_t) (i + len / 2); const float br = re[q] * wr - im[q] * wi, bi = re[q] * wi + im[q] * wr; re[q] = re[p] - br; im[q] = im[p] - bi; re[p] += br; im[p] += bi; } }
    const float bin = (float) proc.ritmo / N; std::array<float, 32> e {}; float top = 0; for (int i = 0; i < 32; ++i) { const float f0 = 50 * std::pow (360.0f, (float) i / 32), f1 = 50 * std::pow (360.0f, (float) (i + 1) / 32); const int a = std::max (1, (int) (f0 / bin)), b = std::min (N / 2 - 1, std::max (a + 1, (int) std::ceil (f1 / bin))); float s = 0; for (int k = a; k < b; ++k) s = std::max (s, re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]); s = std::sqrt (s) / 256 * std::sqrt (f0 / 300); e[(size_t) i] = s; top = std::max (top, s); }
    techo = std::max ({ top, techo * std::exp (-dt * 0.5f), 0.01f }); for (int i = 0; i < 32; ++i) { const float v = std::pow (juce::jlimit (0.0f, 1.0f, e[(size_t) i] / techo), 0.55f) * std::min (1.0f, pico * 20); auto& b = look.banda[(size_t) i]; b += (v - b) * (1 - std::exp (-dt * (v > b ? 22.0f : 7.0f))); }
    const float n = std::min (1.0f, std::pow (pico * 1.3f, 0.7f)); look.nivel += (n - look.nivel) * (1 - std::exp (-dt * (n > look.nivel ? 25.0f : 6.0f)));
}
void Pantalla::tick (double t) { const float dt = (float) juce::jlimit (0.0, 0.1, t - ultimo); ultimo = t; oye (dt); look.t = (float) std::fmod (t, 4000.0); look.a += (proc.cantidad() - look.a) * (1 - std::exp (-dt * 14)); look.crush = proc.crush(); arte.cambia (proc.cielo); if (arte.dibuja (look, (float) getWidth(), (float) getHeight(), base)) repaint(); }
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), H = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc) || fondo.getHeight() != juce::roundToInt (H * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (H * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, H + 1 }); sombraArriba (b, { 0, 0, W, H }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float v = arte.size[(size_t) (y * arte.W + x)]; v > 0.03f) { const float q = C * 0.92f * std::sqrt (std::min (1.0f, v)), o = (C - q) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, q * sc, q * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, H, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== ventana =================================================================
DustEditor::DustEditor (DustProcessor& p) : AudioProcessorEditor (p), pop (fonts), btnTema (fonts, {}, Icon::half), perilla (p, fonts), palanca (fonts), pantalla (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); for (juce::Component* c : std::initializer_list<juce::Component*> { &pantalla, &perilla, &palanca, &btnTema }) lona.addAndMakeVisible (c); lona.addChildComponent (pop); palanca.tick (proc.crush(), true);
    btnTema.onClick = [this] { ponTema (! th.light, true); }; palanca.onPica = [this] (bool c) { proc.ponModo (c); }; perilla.onRight = [this] (juce::Point<int> q) { menuPerilla ((q + perilla.getPosition()).toFloat()); }; acomoda();
    setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; sucio = false; timerCallback(); startTimerHz (30);
}
DustEditor::~DustEditor() { if (sucio) guardaVentana(); proc.aprende = false; setLookAndFeel (nullptr); }
void DustEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void DustEditor::acomoda()
{
    lona.setBounds (0, 0, W, H); pop.setBounds (0, 0, W, H); btnTema.setBounds (W - 50, 16, 30, 30); pantalla.base = 4; marco = { 20, 60, 232, 232 }; perilla.D = 116; perilla.setBounds (266, 58, 172, 150); palanca.setBounds (272, 230, 160, 58); pantalla.setBounds (marco.reduced (10).toNearestInt()); pantalla.olvida(); pantalla.tick (ahora());
}
void DustEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void DustEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void DustEditor::pinta (juce::Graphics& g)
{
    g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 22.0f, 31.0f, 19, th.acc); put (g, fonts.at (1, 18.0f, -0.008f), th.fg, "Bit Dust", { 48, 16, 104, 30 }, J::centredLeft); lcdFrame (g, marco); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f);
}
void DustEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); perilla.tick(); palanca.tick (proc.crush()); const bool a = proc.aprende; if (a != aprendia) { aprendia = a; perilla.espera = a; if (! a) { perilla.ccHasta = t + 3; proc.guardaCC(); } perilla.repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void DustEditor::menuPerilla (PF q)
{
    const int cc = proc.cc; const bool a = proc.aprende; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 }}, [this, a] (int i) { if (i == 0) proc.aprende = ! a; if (i == 1) { proc.cc = -1; proc.guardaCC(); } }, 150);
}
