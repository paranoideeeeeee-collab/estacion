#include "Editor.h"
#include "Marca.h"
using namespace pec; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = PanProcessor;

static void hueco (juce::Graphics& g, RF r, float radio)                             // hundido
{
    const auto k = hex (th.light ? 0xdee2e4 : 0x1b1d1f), q = hex (th.light ? 0xecefef : 0x25282a); juce::Path p; p.addRoundedRectangle (r, radio); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.06f)); g.fillRoundedRectangle (r.translated (0, 1.2f), radio); g.setGradientFill ({ k, 0, r.getY(), q, 0, r.getBottom(), false }); g.fillPath (p);
    juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (p); for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.026f : 0.075f)); g.drawRoundedRectangle (r.translated (0.4f, 0.9f).expanded (0.5f), radio, 1.5f + (float) i * 1.7f); } g.setColour (juce::Colours::black.withAlpha (th.light ? 0.10f : 0.35f)); g.drawRoundedRectangle (r, radio, 1);
}
static void tapa (juce::Graphics& g, RF r, float radio, bool h) { g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (r.translated (0, 2.3f), radio); g.setGradientFill ({ h ? th.k1.brighter (th.light ? 0.0f : 0.06f) : th.k1, 0, r.getY(), h ? th.k1 : th.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, radio); g.setColour (h ? th.kEdge.interpolatedWith (th.fg, 0.2f) : th.kEdge); g.drawRoundedRectangle (r, radio, 1); }

//==== pantalla ================================================================
void Pantalla::oye (float dt)                                                       // 32 zonas de lo que esta saliendo, de 50 Hz a 18 kHz
{
    constexpr int N = 1024; std::array<float, N> re, im {}; const unsigned h = proc.cabeza.load (std::memory_order_acquire); float pico = 0; for (int i = 0; i < N; ++i) { const float s = proc.vista[(size_t) ((h - (unsigned) N + (unsigned) i) % (unsigned) PanProcessor::kVista)].load (std::memory_order_relaxed); pico = std::max (pico, std::abs (s)); re[(size_t) i] = s * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N)); }
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (re[(size_t) i], re[(size_t) j]); }
    for (int len = 2; len <= N; len <<= 1) for (int k = 0; k < len / 2; ++k) { const float wr = std::cos (-6.2831853f * (float) k / (float) len), wi = std::sin (-6.2831853f * (float) k / (float) len); for (int i = k; i < N; i += len) { const auto p = (size_t) i, q = (size_t) (i + len / 2); const float br = re[q] * wr - im[q] * wi, bi = re[q] * wi + im[q] * wr; re[q] = re[p] - br; im[q] = im[p] - bi; re[p] += br; im[p] += bi; } }
    const float bin = (float) proc.ritmo / N; std::array<float, 32> e {}; float top = 0; for (int i = 0; i < 32; ++i) { const float f0 = 50 * std::pow (360.0f, (float) i / 32), f1 = 50 * std::pow (360.0f, (float) (i + 1) / 32); const int a = std::max (1, (int) (f0 / bin)), b = std::min (N / 2 - 1, std::max (a + 1, (int) std::ceil (f1 / bin))); float s = 0; for (int k = a; k < b; ++k) s = std::max (s, re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]); s = std::sqrt (s) / 256 * std::sqrt (f0 / 300); e[(size_t) i] = s; top = std::max (top, s); }
    techo = std::max ({ top, techo * std::exp (-dt * 0.5f), 0.01f }); for (int i = 0; i < 32; ++i) { const float v = std::pow (juce::jlimit (0.0f, 1.0f, e[(size_t) i] / techo), 0.55f) * std::min (1.0f, pico * 20); auto& b = look.banda[(size_t) i]; b += (v - b) * (1 - std::exp (-dt * (v > b ? 22.0f : 7.0f))); }
    const float n = std::min (1.0f, std::pow (pico * 1.3f, 0.7f)); look.nivel += (n - look.nivel) * (1 - std::exp (-dt * (n > look.nivel ? 25.0f : 6.0f)));
}
void Pantalla::tick (double t)
{
    const float dt = (float) juce::jlimit (0.0, 0.1, t - ultimo); ultimo = t; oye (dt); look.t = (float) std::fmod (t, 4000.0); look.ancho = proc.dame (P::Width); look.hondo = proc.atras() ? proc.dame (P::Depth) : 0.0f; look.graves = proc.dame (P::Low); look.forma = proc.entero (P::Shape); look.fase = proc.motor.vfase; look.vps = proc.motor.vueltas; if (arte.dibuja (look, (float) getWidth(), (float) getHeight(), 3)) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.03f) { const float z = C * 0.92f * std::sqrt (std::min (1.0f, q)), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== las cinco formas ========================================================
static void dibujito (juce::Graphics& g, int f, PF c, juce::Colour col)
{
    juce::Path p; auto l = [&] (std::initializer_list<PF> q) { bool a = true; for (auto z : q) { if (a) p.startNewSubPath (c + z); else p.lineTo (c + z); a = false; } }; bool redondo = false; if (f == Sine) { for (int i = 0; i <= 24; ++i) { const PF z (-11 + 22 * (float) i / 24, -6 * std::sin (6.2831853f * (float) i / 24)); if (i == 0) p.startNewSubPath (c + z); else p.lineTo (c + z); } redondo = true; } if (f == Triangle) l ({ { -11, 0 }, { -5.5f, -6 }, { 5.5f, 6 }, { 11, 0 } }); if (f == Ramp) l ({ { -11, 6 }, { 0, -6 }, { 0, 6 }, { 11, -6 }, { 11, 6 } }); if (f == Square) l ({ { -11, 0 }, { -11, -6 }, { 0, -6 }, { 0, 6 }, { 11, 6 }, { 11, 0 } }); if (f == Random) l ({ { -11, 2 }, { -6.5f, -6 }, { -2.5f, 5 }, { 1.5f, -2 }, { 6, 6 }, { 11, -5 } });
    g.setColour (col); g.strokePath (p, juce::PathStrokeType (1.9f, redondo ? juce::PathStrokeType::curved : juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}
void Palanca::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (1).withTrimmedBottom (2).reduced (1, 0); hueco (g, r, 9); const float m = 4, w = (r.getWidth() - 2 * m) / kFormas; const RF t (r.getX() + m + w * va, r.getY() + m, w, r.getHeight() - 2 * m - 1.5f); { juce::Graphics::ScopedSaveState z (g); juce::Path cl; cl.addRoundedRectangle (r, 9); g.reduceClipRegion (cl); for (int i = 1; i < 5; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.022f : 0.08f)); g.fillRoundedRectangle (t.translated (0, 1.5f).expanded ((float) i * 1.3f), 6.5f + (float) i); } } tapa (g, t, 6.5f, false);
    for (int i = 0; i < kFormas; ++i) dibujito (g, i, { r.getX() + m + w * ((float) i + 0.5f), t.getCentreY() }, th.dim.withAlpha (isMouseOver() ? 1.0f : 0.75f).interpolatedWith (th.acc, juce::jlimit (0.0f, 1.0f, 1 - std::abs (va - (float) i))));
}

//==== ventana =================================================================
PanEditor::PanEditor (PanProcessor& p) : AudioProcessorEditor (p), pop (fonts), sync (fonts, "Sync"), atras (fonts, "Behind"), tema (fonts, {}, Icon::half), pantalla (p), formas (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); }; en (tema, 276, 14, 28, 28); en (sync, 218, 14, 52, 28); en (pantalla, 26, 64, 268, 176); en (formas, 16, 262, 288, 34); en (atras, 188, 410, 80, 30);
    static const char* const n[4] = { "Width", "Rate", "Depth", "Low" }; static const int lx[4] = { 78, 174, 228, 282 }; for (int i = 0; i < P::kPerillas; ++i) { dials.push_back (std::make_unique<Dial> (fonts, n[i], i, i == 0 ? 96.0f : 38.0f)); auto& d = *dials.back(); if (i == 0) en (d, lx[i] - 62, 308, 124, 144); else en (d, lx[i] - 27, 312, 54, 80); d.show = [this, i] (double v) { return P::valor (proc.detras (i), (float) v); }; d.cual = [this, i] { return proc.cc[(size_t) i].load(); }; d.onRight = [this, i, &d] (juce::Point<int> q) { menuPerilla (i, (q + d.getPosition()).toFloat()); }; if (i != P::Rate) d.apunta (proc.param (i), i == P::Low ? 20 : 0, 0); } apuntaRate();
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; sync.onClick = [this] { proc.toca (P::Sync, proc.sync() ? 0.0f : 1.0f); }; atras.onClick = [this] { proc.toca (P::Behind, proc.atras() ? 0.0f : 1.0f); }; setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; formas.tick (true); timerCallback(); startTimerHz (30);
}
PanEditor::~PanEditor() { if (sucio) guardaVentana(); proc.aprende = -1; setLookAndFeel (nullptr); }
void PanEditor::apuntaRate() { const bool s = proc.sync(); if ((int) s == conSync) return; conSync = s; dials[P::Rate]->apunta (proc.param (s ? P::Rate : P::Hz), s ? 0 : 0.05, s ? 1 : 0); }
void PanEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void PanEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void PanEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void PanEditor::pinta (juce::Graphics& g) { g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, 18, -0.008f), th.fg, "Pan Eclipse", { 41, 13, 170, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void PanEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); formas.tick(); apuntaRate(); sync.set (sync.on, proc.sync()); { const bool a = proc.atras(); atras.set (atras.on, a); if (auto& d = *dials[P::Depth]; d.faded == a) { d.faded = ! a; d.repaint(); } } const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) aprendia]->ccUntil = t + 3; proc.guardaCC(); } aprendia = a; for (auto& d : dials) { d->waiting = d->destino == a; d->repaint(); } } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void PanEditor::menuPerilla (int i, PF q)
{
    const int cc = proc.cc[(size_t) i]; const bool a = proc.aprende == i; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a, i] (int k) { if (k == 0) proc.aprende = a ? -1 : i; if (k == 1) { proc.cc[(size_t) i] = -1; proc.guardaCC(); } }, 150);
}
