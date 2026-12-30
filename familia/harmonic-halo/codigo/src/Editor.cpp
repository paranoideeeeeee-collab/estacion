#include "Editor.h"
#include "Marca.h"
using namespace hho; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using H = HaloProcessor;

static void tapa (juce::Graphics& g, RF r, float radio, bool h) { g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (r.translated (0, 2.3f), radio); g.setGradientFill ({ h ? th.k1.brighter (th.light ? 0.0f : 0.06f) : th.k1, 0, r.getY(), h ? th.k1 : th.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, radio); g.setColour (h ? th.kEdge.interpolatedWith (th.fg, 0.2f) : th.kEdge); g.drawRoundedRectangle (r, radio, 1); }

//==== pantalla ================================================================
void Pantalla::oye (float dt)                                                       // 32 zonas de lo que esta saliendo, de 50 Hz a 18 kHz
{
    constexpr int N = 1024; std::array<float, N> re, im {}; const unsigned h = proc.cabeza.load (std::memory_order_acquire); float pico = 0; for (int i = 0; i < N; ++i) { const float s = proc.vista[(size_t) ((h - (unsigned) N + (unsigned) i) % (unsigned) HaloProcessor::kVista)].load (std::memory_order_relaxed); pico = std::max (pico, std::abs (s)); re[(size_t) i] = s * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N)); }
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (re[(size_t) i], re[(size_t) j]); }
    for (int len = 2; len <= N; len <<= 1) for (int k = 0; k < len / 2; ++k) { const float wr = std::cos (-6.2831853f * (float) k / (float) len), wi = std::sin (-6.2831853f * (float) k / (float) len); for (int i = k; i < N; i += len) { const auto p = (size_t) i, q = (size_t) (i + len / 2); const float br = re[q] * wr - im[q] * wi, bi = re[q] * wi + im[q] * wr; re[q] = re[p] - br; im[q] = im[p] - bi; re[p] += br; im[p] += bi; } }
    const float bin = (float) proc.ritmo / N; std::array<float, 32> e {}; float top = 0; for (int i = 0; i < 32; ++i) { const float f0 = 50 * std::pow (360.0f, (float) i / 32), f1 = 50 * std::pow (360.0f, (float) (i + 1) / 32); const int a = std::max (1, (int) (f0 / bin)), b = std::min (N / 2 - 1, std::max (a + 1, (int) std::ceil (f1 / bin))); float s = 0; for (int k = a; k < b; ++k) s = std::max (s, re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]); s = std::sqrt (s) / 256 * std::sqrt (f0 / 300); e[(size_t) i] = s; top = std::max (top, s); }
    techo = std::max ({ top, techo * std::exp (-dt * 0.5f), 0.01f }); for (int i = 0; i < 32; ++i) { const float v = std::pow (juce::jlimit (0.0f, 1.0f, e[(size_t) i] / techo), 0.55f) * std::min (1.0f, pico * 20); auto& b = look.banda[(size_t) i]; b += (v - b) * (1 - std::exp (-dt * (v > b ? 22.0f : 7.0f))); }
    const float n = std::min (1.0f, std::pow (pico * 1.3f, 0.7f)); look.nivel += (n - look.nivel) * (1 - std::exp (-dt * (n > look.nivel ? 25.0f : 6.0f)));
}
void Pantalla::tick (double t)
{
    const float dt = (float) juce::jlimit (0.0, 0.1, t - ultimo); ultimo = t; oye (dt); look.t = (float) std::fmod (t, 4000.0); const float a = proc.cantidad(); va += (a - va) * (1 - std::exp (-dt * 18)); if (std::abs (a - va) < 0.0005f) va = a; look.a = va; look.notas = proc.notas(); look.lo = std::log (proc.dame (H::Lo) / 20) / std::log (1000.0f); look.hi = std::log (proc.dame (H::Hi) / 20) / std::log (1000.0f);
    float top = 0; for (auto& b : proc.motor.brillo) top = std::max (top, b.load()); techoN = std::max ({ top, techoN * std::exp (-dt * 0.6f), 0.004f }); const float viva = std::min (1.0f, std::pow (top * 4, 0.55f)); for (size_t i = 0; i < 12; ++i) look.nota[i] = std::pow (std::min (1.0f, proc.motor.brillo[i].load() / techoN), 0.6f) * viva; if (arte.dibuja (look, (float) getWidth(), (float) getHeight(), 3, -0.66f * (float) getHeight() + va * ((float) getWidth() + 1.0f * (float) getHeight()))) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.03f) { const float z = C * 0.92f * std::sqrt (std::min (1.0f, q)), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== perilla =================================================================
static juce::Path arco (float x, float y, float r, float a, float b) { juce::Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); return p; }
void Perilla::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (onRight) onRight (e.getPosition()); return; } toma = true; v0 = proc.dame (H::Color); antes = e.position; proc.param (H::Color)->beginChangeGesture(); }
void Perilla::mouseDrag (const juce::MouseEvent& e) { if (! toma) return; const auto d = e.position - antes; antes = e.position; v0 = juce::jlimit (0.0f, 1.0f, v0 + (d.x - d.y) / (e.mods.isShiftDown() || e.mods.isCommandDown() ? 1400.0f : 230.0f)); proc.pon (H::Color, v0); }
void Perilla::mouseUp (const juce::MouseEvent&) { if (toma) proc.param (H::Color)->endChangeGesture(); toma = false; }
void Perilla::tick() { if (const float v = proc.dame (H::Color); std::abs (v - ultima) > 1e-5f) { ultima = v; repaint(); } if (ccHasta > 0 && ahora() > ccHasta) { ccHasta = 0; repaint(); } }
void Perilla::paint (juce::Graphics& g)
{
    const float v = proc.dame (H::Color), w = (float) getWidth(), R = D / 2, x = w / 2, y = 10 + R, a0 = -2.35619f, a = a0 + v * 4.71239f; const bool over = isMouseOverOrDragging();
    juce::ColourGradient sh (th.kShadow, x, y + R * 0.16f, th.kShadow.withAlpha (0.0f), x, y + R * 0.16f + R * 1.22f, true); sh.addColour (0.74, th.kShadow); g.setGradientFill (sh); g.fillEllipse (x - R * 1.22f, y - R, R * 2.44f, R * 2.4f); g.setGradientFill ({ over ? th.k1.brighter (th.light ? 0.02f : 0.07f) : th.k1, x, y - R, th.k2, x, y + R, false }); g.fillEllipse (x - R, y - R, D, D); g.setColour (th.kEdge); g.drawEllipse (x - R + 0.5f, y - R + 0.5f, D - 1, D - 1, 1);
    { juce::Path p; p.addRoundedRectangle (-D * 0.018f, -R + D * 0.12f, D * 0.036f, D * 0.10f, D * 0.016f); g.setColour (th.acc); g.fillPath (p, juce::AffineTransform::rotation (a).translated (x, y)); }
    if (espera) { juce::Path c, d; c.addEllipse (x - R - 5, y - R - 5, D + 10, D + 10); const float dash[] = { 4, 3 }; juce::PathStrokeType (1.8f).createDashedStroke (d, c, dash, 2); g.setColour (th.acc); g.fillPath (d); }
    else { g.setColour (th.line); g.strokePath (arco (x, y, R + 5, a0, -a0), juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); if (v > 0.004f) { g.setColour (th.acc); g.strokePath (arco (x, y, R + 5, a0, a), juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
    const bool cc = ahora() < ccHasta; put (g, fonts.at (espera || cc ? 1 : 0, 14.0f), espera || cc ? th.acc : over ? th.fg : th.dim, espera ? U8 ("Mueve algo…") : cc ? "CC " + juce::String (proc.cc.load()) : v < 0.005f ? juce::String ("Original") : juce::String (juce::roundToInt (v * 100)) + " %", { 0, y + R * 0.86f + 10, w, 20 });
}

//==== rango ===================================================================
int Rango::cual (float q) const { const float a = std::abs (q - x (proc.dame (H::Lo))), b = std::abs (q - x (proc.dame (H::Hi))); if (std::min (a, b) < 13) return a < b || (a == b && q < x (proc.dame (H::Lo))) ? 0 : 1; return q > x (proc.dame (H::Lo)) && q < x (proc.dame (H::Hi)) && (proc.dame (H::Lo) > 21 || proc.dame (H::Hi) < 19900) ? 2 : a < b ? 0 : 1; }
void Rango::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return; toma = cual (e.position.x); p0 = e.position.x; const float l = x (proc.dame (H::Lo)); ancho = x (proc.dame (H::Hi)) - l; dx = toma == 2 ? e.position.x - l : 0; if (toma != 1) proc.param (H::Lo)->beginChangeGesture(); if (toma != 0) proc.param (H::Hi)->beginChangeGesture(); if (toma < 2 && std::abs (e.position.x - x (proc.dame (toma ? H::Hi : H::Lo))) < 13) dx = e.position.x - x (proc.dame (toma ? H::Hi : H::Lo)); mouseDrag (e); }
void Rango::mouseDrag (const juce::MouseEvent& e)
{
    if (toma < 0) return; const float q = (e.mods.isShiftDown() || e.mods.isCommandDown() ? p0 + (e.position.x - p0) * 0.2f : e.position.x) - dx; if (toma == 0) proc.pon (H::Lo, std::min (f (q), proc.dame (H::Hi) / 1.25f)); if (toma == 1) proc.pon (H::Hi, std::max (f (q), proc.dame (H::Lo) * 1.25f)); if (toma == 2) { const float l = juce::jlimit (M, (float) getWidth() - M - ancho, q); proc.pon (H::Lo, f (l)); proc.pon (H::Hi, f (l + ancho)); } repaint();
}
void Rango::mouseUp (const juce::MouseEvent&) { if (toma < 0) return; if (toma != 1) proc.param (H::Lo)->endChangeGesture(); if (toma != 0) proc.param (H::Hi)->endChangeGesture(); toma = -1; repaint(); }
void Rango::tick() { const float a = proc.dame (H::Lo), b = proc.dame (H::Hi); if (a != lo || b != hi) { lo = a; hi = b; repaint(); } }
void Rango::paint (juce::Graphics& g)
{
    const float y = 14, a = x (proc.dame (H::Lo)), b = x (proc.dame (H::Hi)); const RF r (M, y - 3.5f, (float) getWidth() - 2 * M, 7); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.05f)); g.fillRoundedRectangle (r.translated (0, 1.1f), 3.5f); g.setColour (hex (th.light ? 0xd3d8da : 0x111213)); g.fillRoundedRectangle (r, 3.5f); g.setColour (th.acc); g.fillRoundedRectangle (a, y - 3.5f, std::max (1.0f, b - a), 7, 3.5f);
    for (int i = 0; i < 2; ++i) { const float q = i ? b : a; tapa (g, { q - 7, y - 11, 14, 21 }, 4.5f, sobre == i || toma == i || toma == 2); g.setColour (th.acc); g.fillRoundedRectangle (q - 1, y - 4.5f, 2, 8, 1); } const float w = 64, xa = juce::jlimit (0.0f, (float) getWidth() - 2 * w, std::min (a - w / 2, b - w * 1.5f > a - w / 2 ? a - w / 2 : (a + b) / 2 - w)), xb = juce::jlimit (xa + w, (float) getWidth() - w, b - w / 2); put (g, fonts.at (toma == 0 || toma == 2 ? 1 : 0, 12), toma == 0 || toma == 2 ? th.fg : th.dim, hertz (proc.dame (H::Lo)), { xa, y + 14, w, 17 }, xa <= 0 ? J::centredLeft : J::centred); put (g, fonts.at (toma > 0 ? 1 : 0, 12), toma > 0 ? th.fg : th.dim, hertz (proc.dame (H::Hi)), { xb, y + 14, w, 17 }, xb >= (float) getWidth() - w ? J::centredRight : J::centred);
}

//==== panel de notas ==========================================================
static const int blancas[7] = { 0, 2, 4, 5, 7, 9, 11 }; static bool esNegra (int n) { return n == 1 || n == 3 || n == 6 || n == 8 || n == 10; }
// en horizontal: a la izquierda el tono, el teclado y las dos barras; a la derecha las escalas
RF Panel::tono (int i) const { const float w = (kIzq + 4) / 6; return { box.getX() + 12 + (float) (i % 6) * w, box.getY() + 12 + (float) (i / 6) * 31, w - 4, 26 }; }
RF Panel::escala (int i) const { const float x0 = box.getX() + 12 + kIzq + 14, w = (box.getRight() - 12 - x0 + 5) / 3; return { x0 + (float) (i % 3) * w, box.getY() + 12 + (float) (i / 3) * 35, w - 5, 30 }; }
RF Panel::tecla (int n) const { const RF t (box.getX() + 16, box.getY() + 82, kIzq - 8, 72); const float w = t.getWidth() / 7; int b = 0; while (b < 7 && blancas[b] < n) ++b; if (esNegra (n)) return { t.getX() + (float) b * w - w * 0.30f, t.getY(), w * 0.60f, 43 }; return { t.getX() + (float) b * w + 1, t.getY(), w - 2, t.getHeight() }; }
RF Panel::barra (int i) const { const float w = (kIzq - 16) / 2; return { box.getX() + 12 + (float) i * (w + 16), box.getY() + 176, w, 36 }; }
int Panel::que (PF p) const { if (! box.contains (p)) return -1; for (int i = 0; i < 12; ++i) if (tono (i).contains (p)) return i; for (int i = 0; i < kEscalas; ++i) if (escala (i).contains (p)) return 20 + i; for (int n : { 1, 3, 6, 8, 10, 0, 2, 4, 5, 7, 9, 11 }) if (tecla (n).contains (p)) return 40 + n; for (int i = 0; i < 2; ++i) if (barra (i).contains (p)) return 60 + i; return 99; }
void Panel::mouseDown (const juce::MouseEvent& e)
{
    const int q = que (e.position); toma = -1; if (q < 0) { setVisible (false); return; } if (q < 12) { if (! proc.esMidi()) proc.toca (H::Key, (float) q); } else if (q >= 20 && q < 20 + kEscalas) { proc.toca (H::Scale, (float) (q - 20)); } else if (q >= 40 && q < 52) proc.cambiaNota (q - 40); else if (q == 60 || q == 61) { toma = q - 60; proc.param (H::Fine + toma)->beginChangeGesture(); mouseDrag (e); } repaint();
}
void Panel::mouseDrag (const juce::MouseEvent& e) { if (toma < 0) return; const auto b = barra (toma); float v = juce::jlimit (0.0f, 1.0f, (e.position.x - b.getX() - 6) / (b.getWidth() - 12)); if (toma == 0 && std::abs (v - 0.5f) < 0.025f) v = 0.5f; proc.param (H::Fine + toma)->setValueNotifyingHost (v); repaint(); }
void Panel::mouseUp (const juce::MouseEvent&) { if (toma >= 0) proc.param (H::Fine + toma)->endChangeGesture(); toma = -1; }
void Panel::mouseDoubleClick (const juce::MouseEvent& e) { if (const int q = que (e.position); q == 60 || q == 61) { mouseUp (e); auto* p = proc.param (H::Fine + q - 60); p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); repaint(); } }
void Panel::tick() { if (! isVisible()) return; const std::array<float, 8> v { proc.dame (H::Key), proc.dame (H::Scale), proc.dame (H::Fine), proc.dame (H::Ring), (float) proc.notas(), 0, 0, 0 }; if (v != visto) { visto = v; repaint(); } }
void Panel::paint (juce::Graphics& g)
{
    for (int k = 6; k > 0; --k) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.018f : 0.05f)); g.fillRoundedRectangle (box.expanded ((float) k * 1.6f).translated (0, 5), 12); } g.setColour (th.menu); g.fillRoundedRectangle (box, 10); outline (g, box, th.line, 1, 10); const int key = proc.entero (H::Key), es = proc.entero (H::Scale), notas = proc.notas(); const bool midi = proc.esMidi();
    auto ficha = [&] (RF r, const juce::String& t, bool on, bool h, float px) { if (on || h) { g.setColour (on ? th.acc.withAlpha (0.18f) : th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, on ? th.acc : th.line, on ? 1.3f : 1.0f); auto fo = fonts.at (1, px); if (const float w = fo.getStringWidthFloat (t), mx = r.getWidth() - 6; w > mx) fo = fo.withPointHeight (fo.getHeightInPoints() * mx / w); put (g, fo, on || h ? th.fg : th.dim, t, r); }; for (int i = 0; i < 12; ++i) { if (midi) g.beginTransparencyLayer (0.35f); ficha (tono (i), kNotas[i], i == key && ! midi, sobre == i && ! midi, 12); if (midi) g.endTransparencyLayer(); } for (int i = 0; i < kEscalas; ++i) ficha (escala (i), escalas()[(size_t) i].nombre, i == es, sobre == 20 + i, 12);
    { g.setColour (th.tray); g.fillRoundedRectangle (tecla (0).withRight (tecla (11).getRight()).expanded (4, 3), 6); for (int vez = 0; vez < 2; ++vez) for (int n = 0; n < 12; ++n) { if (esNegra (n) != (vez == 1)) continue; const auto r = tecla (n); const bool on = notas >> n & 1, h = sobre == 40 + n; juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 4, 4, false, false, true, true); juce::Colour a, b; if (on) { a = h ? th.acc.brighter (0.1f) : th.acc; b = a; } else if (vez) { a = hex (th.light ? 0x3a3f44 : 0x17191b); b = a.darker (0.15f); if (h) a = a.brighter (0.25f); } else { a = th.on1; b = h ? th.off : th.on2; } g.setGradientFill ({ a, 0, r.getY(), b, 0, r.getBottom(), false }); g.fillPath (p); g.setColour (hex (0x3c464e).withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (0.9f)); if (n == key && ! midi) { g.setColour (on ? juce::Colours::white : th.dim); g.fillRoundedRectangle (r.getCentreX() - 3, r.getBottom() - 11, 6, 6, 1.5f); } } }
    for (int i = 0; i < 2; ++i) { const auto b = barra (i); const float v = proc.param (H::Fine + i)->getValue(), y = b.getY() + 26, x0 = b.getX() + 6, w = b.getWidth() - 12, x = x0 + w * v, c = i ? x0 : x0 + w / 2; put (g, fonts.at (1, 12), th.fg, i ? "Ring" : "Fine", b.withHeight (16), J::centredLeft); const float s = Motor::segundos (proc.dame (H::Ring)), f = proc.dame (H::Fine); put (g, fonts.at (0, 12), th.dim, i ? (s < 0.9995f ? juce::String (juce::roundToInt (s * 1000)) + " ms" : juce::String (s, 1) + " s") : (f > 0.04f ? "+" : "") + juce::String (f, 1) + " c", b.withHeight (16), J::centredRight); g.setColour (hex (th.light ? 0xd3d8da : 0x111213)); g.fillRoundedRectangle (x0, y - 2.5f, w, 5, 2.5f); g.setColour (th.acc); g.fillRoundedRectangle (std::min (x, c), y - 2.5f, std::max (2.0f, std::abs (x - c)), 5, 2.5f); tapa (g, { x - 5.5f, y - 8, 11, 16 }, 3.5f, sobre == 60 + i || toma == i); }
}

//==== ventana =================================================================
HaloEditor::HaloEditor (HaloProcessor& p) : AudioProcessorEditor (p), pop (fonts), escala (fonts, "C minor", Icon::chevDown), tema (fonts, {}, Icon::half), pantalla (p), perilla (p, fonts), rango (p, fonts), panel (p, fonts), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); for (juce::Component* q : std::initializer_list<juce::Component*> { &tema, &escala, &pantalla, &perilla, &rango }) lona.addAndMakeVisible (q); lona.addChildComponent (panel); lona.addChildComponent (pop);
    tema.onClick = [this] { ponTema (! th.light, true); }; escala.onClick = [this] { panel.abre(); }; perilla.onRight = [this] (juce::Point<int> q) { menuColor ((q + perilla.getPosition()).toFloat()); }; lona.setBounds (0, 0, W, H); panel.setBounds (0, 0, W, H); pop.setBounds (0, 0, W, H); tema.setBounds (W - 50, 16, 30, 30); pantalla.setBounds (30, 70, 212, 212); perilla.setBounds (266, 58, 172, 150); escala.setBounds (276, 217, 152, 30); rango.setBounds (272, 254, 160, 48);
    setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; timerCallback(); startTimerHz (30);
}
HaloEditor::~HaloEditor() { if (sucio) guardaVentana(); proc.aprende = false; setLookAndFeel (nullptr); }
void HaloEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void HaloEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void HaloEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void HaloEditor::pinta (juce::Graphics& g)
{
    g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 22.0f, 31.0f, 19, th.acc); put (g, fonts.at (1, 18.0f, -0.008f), th.fg, "Scale Halo", { 48, 16, 150, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f);
}
void HaloEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); perilla.tick(); rango.tick(); panel.tick(); escala.set (escala.text, proc.nombre()); escala.set (escala.on, proc.esMidi() && proc.teclas != 0); if (const bool a = proc.aprende; a != aprendia) { aprendia = a; perilla.espera = a; if (! a) { perilla.ccHasta = t + 3; proc.guardaCC(); } perilla.repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void HaloEditor::menuColor (PF q)
{
    const int cc = proc.cc; const bool a = proc.aprende; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a] (int i) { if (i == 0) proc.aprende = ! a; if (i == 1) { proc.cc = -1; proc.guardaCC(); } }, 150);
}
