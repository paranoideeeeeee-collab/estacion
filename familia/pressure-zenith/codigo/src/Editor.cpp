#include "Editor.h"
#include "Marca.h"
using namespace pzn; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = ZenithProcessor;

//==== pantalla ================================================================
void Pantalla::oye (float dt)                                                       // 32 zonas de lo que esta saliendo, de 50 Hz a 18 kHz
{
    constexpr int N = 1024; std::array<float, N> re, im {}; const unsigned h = proc.cabeza.load (std::memory_order_acquire); float pico = 0; for (int i = 0; i < N; ++i) { const float s = proc.vista[(size_t) ((h - (unsigned) N + (unsigned) i) % (unsigned) ZenithProcessor::kVista)].load (std::memory_order_relaxed); pico = std::max (pico, std::abs (s)); re[(size_t) i] = s * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N)); }
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (re[(size_t) i], re[(size_t) j]); }
    for (int len = 2; len <= N; len <<= 1) for (int k = 0; k < len / 2; ++k) { const float wr = std::cos (-6.2831853f * (float) k / (float) len), wi = std::sin (-6.2831853f * (float) k / (float) len); for (int i = k; i < N; i += len) { const auto p = (size_t) i, q = (size_t) (i + len / 2); const float br = re[q] * wr - im[q] * wi, bi = re[q] * wi + im[q] * wr; re[q] = re[p] - br; im[q] = im[p] - bi; re[p] += br; im[p] += bi; } }
    const float bin = (float) proc.ritmo / N; std::array<float, 32> e {}; float top = 0; for (int i = 0; i < 32; ++i) { const float f0 = 50 * std::pow (360.0f, (float) i / 32), f1 = 50 * std::pow (360.0f, (float) (i + 1) / 32); const int a = std::max (1, (int) (f0 / bin)), b = std::min (N / 2 - 1, std::max (a + 1, (int) std::ceil (f1 / bin))); float s = 0; for (int k = a; k < b; ++k) s = std::max (s, re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]); s = std::sqrt (s) / 256 * std::sqrt (f0 / 300); e[(size_t) i] = s; top = std::max (top, s); }
    techo = std::max ({ top, techo * std::exp (-dt * 0.5f), 0.01f }); for (int i = 0; i < 32; ++i) { const float v = std::pow (juce::jlimit (0.0f, 1.0f, e[(size_t) i] / techo), 0.55f) * std::min (1.0f, pico * 20); auto& b = look.banda[(size_t) i]; b += (v - b) * (1 - std::exp (-dt * (v > b ? 22.0f : 7.0f))); }
    const float n = std::min (1.0f, std::pow (pico * 1.3f, 0.7f)); look.nivel += (n - look.nivel) * (1 - std::exp (-dt * (n > look.nivel ? 25.0f : 6.0f)));
}
void Pantalla::tick (double t)
{
    const float dt = (float) juce::jlimit (0.0, 0.1, t - ultimo); ultimo = t; oye (dt); look.t = (float) std::fmod (t, 4000.0); look.hondo = proc.dame (P::Depth); static constexpr float piso[3] = { 50, 52, 58 }; auto alto = [] (float v, float p) { return juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (v, -100.0f) / p); };
    for (size_t b = 0; b < 3; ++b) { look.entra[b] = alto (proc.motor.vEntra[b], piso[b]); look.sale[b] = alto (proc.motor.vSale[b], piso[b]); look.gana[b] = look.entra[b] > 0.02f ? proc.motor.vGana[b].load() : 0.0f; } if (arte.dibuja (look, (float) getWidth(), (float) getHeight(), 3)) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.03f) { const float z = C * 0.92f * std::sqrt (std::min (1.0f, q)), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== ventana =================================================================
ZenithEditor::ZenithEditor (ZenithProcessor& p) : AudioProcessorEditor (p), pop (fonts), tema (fonts, {}, Icon::half), pantalla (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); }; en (tema, 276, 14, 28, 28); en (pantalla, 26, 64, 268, 186);
    struct Lugar { const char* n; int x, y; float d; }; static const Lugar lu[P::kPerillas] = { { "Depth", 70, 296, 100 }, { "Time", 150, 284, 34 }, { "Up/Down", 197, 284, 34 }, { "Dirt", 244, 284, 34 }, { "In", 291, 284, 34 }, { "Low", 150, 370, 34 }, { "Mid", 197, 370, 34 }, { "High", 244, 370, 34 }, { "Out", 291, 370, 34 } };
    for (int i = 0; i < P::kPerillas; ++i) { const auto& q = lu[i]; dials.push_back (std::make_unique<Dial> (fonts, q.n, i, q.d)); auto& d = *dials.back(); if (i == 0) en (d, q.x - 66, q.y - 2, 132, 148); else en (d, q.x - 28, q.y - 2, 56, 76); d.show = [i] (double v) { return P::valor (i, (float) v); }; d.cual = [this, i] { return proc.cc[(size_t) i].load(); }; d.onRight = [this, i, &d] (juce::Point<int> z) { menuPerilla (i, (z + d.getPosition()).toFloat()); }; d.apunta (proc.param (i), i == P::Time ? 1 : 0, 0); }
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; timerCallback(); startTimerHz (30);
}
ZenithEditor::~ZenithEditor() { if (sucio) guardaVentana(); proc.aprende = -1; setLookAndFeel (nullptr); }
void ZenithEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void ZenithEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void ZenithEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void ZenithEditor::pinta (juce::Graphics& g) { g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, 18, -0.008f), th.fg, "Comp Zenith", { 41, 13, 170, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void ZenithEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) aprendia]->ccUntil = t + 3; proc.guardaCC(); } aprendia = a; for (auto& d : dials) { d->waiting = d->destino == a; d->repaint(); } } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void ZenithEditor::menuPerilla (int i, PF q)
{
    const int cc = proc.cc[(size_t) i]; const bool a = proc.aprende == i; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a, i] (int k) { if (k == 0) proc.aprende = a ? -1 : i; if (k == 1) { proc.cc[(size_t) i] = -1; proc.guardaCC(); } }, 150);
}
