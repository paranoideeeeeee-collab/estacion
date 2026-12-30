#include "Editor.h"
#include "Marca.h"
using namespace gga; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = GateProcessor;

//==== pantalla ================================================================
static float aAltura (float v) { return juce::jlimit (0.0f, 1.0f, 1 + juce::Decibels::gainToDecibels (v, -90.0f) / 60.0f); }          // de -60 a 0 dB, de 0 a 1
void Pantalla::tick (double t)
{
    look.t = (float) std::fmod (t, 4000.0); const auto& m = proc.motor; const unsigned h = (unsigned) m.cabeza.load (std::memory_order_acquire); constexpr unsigned junta = 5, K = (unsigned) gga::Motor::kHist;
    for (unsigned i = 0; i < 96; ++i) { float a = 0, b = 0; const unsigned fin = h - h % junta; for (unsigned k = i * junta + 1; k <= (i + 1) * junta; ++k) if (fin >= k) { const auto z = (size_t) ((fin - k) % K); a = std::max (a, m.hist[z].entra.load (std::memory_order_relaxed)); b = std::max (b, m.hist[z].sale.load (std::memory_order_relaxed)); } look.entra[i] = aAltura (a); look.sale[i] = aAltura (b); }
    float g = 0; for (unsigned k = 1; k <= 14 && k <= h; ++k) { const auto z = (size_t) ((h - k) % K); g = std::max (g, m.hist[z].abre.load (std::memory_order_relaxed)); } look.abre = g; look.umbral = proc.dame (P::Threshold) < -79.9f ? 0 : aAltura (juce::Decibels::decibelsToGain (proc.dame (P::Threshold), -100.0f)); if (arte.dibuja (look, (float) getWidth(), (float) getHeight(), 3)) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.03f) { const float z = C * 0.92f * std::sqrt (std::min (1.0f, q)), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== ventana =================================================================
GateEditor::GateEditor (GateProcessor& p) : AudioProcessorEditor (p), pop (fonts), lado (fonts, "Side"), tema (fonts, {}, Icon::half), pantalla (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); }; en (tema, 276, 14, 28, 28); en (lado, 218, 14, 52, 28); en (pantalla, 26, 64, 268, 192);
    static const char* const n[5] = { "Threshold", "Attack", "Hold", "Release", "Range" }; for (int i = 0; i < P::kPerillas; ++i) { dials.push_back (std::make_unique<Dial> (fonts, n[i], i, i == 0 ? 114.0f : 42.0f)); auto& d = *dials.back(); if (i == 0) en (d, 18, 288, 148, 162); else en (d, 173 + (i - 1) % 2 * 66, 284 + (i - 1) / 2 * 86, 66, 84); d.show = [i] (double v) { return P::valor (i, (float) v); }; d.cual = [this, i] { return proc.cc[(size_t) i].load(); }; d.onRight = [this, i, &d] (juce::Point<int> q) { menuPerilla (i, (q + d.getPosition()).toFloat()); }; d.apunta (proc.param (i), i == P::Threshold || i == P::Range ? -80 : 0, 0); }
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; lado.onClick = [this] { proc.toca (P::Side, proc.lado() ? 0.0f : 1.0f); }; setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; timerCallback(); startTimerHz (30);
}
GateEditor::~GateEditor() { if (sucio) guardaVentana(); proc.aprende = -1; setLookAndFeel (nullptr); }
void GateEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void GateEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void GateEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void GateEditor::pinta (juce::Graphics& g) { g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, 18, -0.008f), th.fg, "Gravity Gate", { 41, 13, 170, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void GateEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); lado.set (lado.on, proc.lado()); const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) aprendia]->ccUntil = t + 3; proc.guardaCC(); } aprendia = a; for (auto& d : dials) { d->waiting = d->destino == a; d->repaint(); } } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void GateEditor::menuPerilla (int i, PF q)
{
    const int cc = proc.cc[(size_t) i]; const bool a = proc.aprende == i; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a, i] (int k) { if (k == 0) proc.aprende = a ? -1 : i; if (k == 1) { proc.cc[(size_t) i] = -1; proc.guardaCC(); } }, 150);
}
