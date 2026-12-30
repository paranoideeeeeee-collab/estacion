#include "Editor.h"
#include "Marca.h"
using namespace pxp; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = PulsarProcessor;
static void hueco (juce::Graphics& g, RF r, float radio)                             // hundido
{
    const auto k = hex (th.light ? 0xdee2e4 : 0x1b1d1f), q = hex (th.light ? 0xecefef : 0x25282a); juce::Path p; p.addRoundedRectangle (r, radio); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.06f)); g.fillRoundedRectangle (r.translated (0, 1.2f), radio); g.setGradientFill ({ k, 0, r.getY(), q, 0, r.getBottom(), false }); g.fillPath (p);
    juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (p); for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.026f : 0.075f)); g.drawRoundedRectangle (r.translated (0.4f, 0.9f).expanded (0.5f), radio, 1.5f + (float) i * 1.7f); } g.setColour (juce::Colours::black.withAlpha (th.light ? 0.10f : 0.35f)); g.drawRoundedRectangle (r, radio, 1);
}
static void tapa (juce::Graphics& g, RF r, float radio, bool h) { g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (r.translated (0, 2.3f), radio); g.setGradientFill ({ h ? th.k1.brighter (th.light ? 0.0f : 0.06f) : th.k1, 0, r.getY(), h ? th.k1 : th.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, radio); g.setColour (h ? th.kEdge.interpolatedWith (th.fg, 0.2f) : th.kEdge); g.drawRoundedRectangle (r, radio, 1); }

//==== pantalla ================================================================
void Pantalla::tick (double t)
{
    { const unsigned h = proc.motor.cabeza.load (std::memory_order_acquire); if (primera) { leido = h; primera = false; } if (h - leido > 60) leido = h - 60; for (; leido != h; ++leido) { const auto s = proc.motor.sucesos[leido % 64]; if (s.on) arte.cae (s.nota, s.fuerza, s.voces); else arte.suelta (s.nota); } } float pico = 0; const unsigned h = proc.cabeza.load (std::memory_order_acquire); for (int i = 0; i < 1024; ++i) pico = std::max (pico, std::abs (proc.vista[(size_t) ((h - 1024u + (unsigned) i) % (unsigned) P::kVista)].load (std::memory_order_relaxed)));
    if (arte.dibuja ((float) std::fmod (t, 4000.0), std::min (1.0f, std::pow (pico * 1.4f, 0.7f)), (float) getWidth(), (float) getHeight())) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.03f) { const float z = C * 0.92f * std::sqrt (std::min (1.0f, q)), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== rieles ==================================================================
void Riel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (1).withTrimmedBottom (2).reduced (1, 0); hueco (g, r, 9); const float m = 4, w = (r.getWidth() - 2 * m) / (float) n; const RF t (r.getX() + m + w * va, r.getY() + m, w, r.getHeight() - 2 * m - 1.5f); { juce::Graphics::ScopedSaveState z (g); juce::Path cl; cl.addRoundedRectangle (r, 9); g.reduceClipRegion (cl); for (int i = 1; i < 5; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.022f : 0.08f)); g.fillRoundedRectangle (t.translated (0, 1.5f).expanded ((float) i * 1.3f), 6.5f + (float) i); } } tapa (g, t, 6.5f, false);
    for (int i = 0; i < n; ++i) { const auto col = th.dim.withAlpha (isMouseOver() ? 1.0f : 0.80f).interpolatedWith (th.acc, juce::jlimit (0.0f, 1.0f, 1 - std::abs (va - (float) i))); const RF q (r.getX() + m + w * (float) i, t.getY(), w, t.getHeight()); put (g, fonts.at (1, 12), viva && ! viva (i) && std::abs (va - (float) i) > 0.5f ? col.withMultipliedAlpha (0.55f) : col, textos[i], q); }
}
//==== el dado =================================================================
void Dado::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const bool o = isMouseOver(); if (o) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, rueda > 0 ? th.acc : o ? th.line.interpolatedWith (th.fg, 0.25f) : th.line, rueda > 0 ? 1.3f : 1.0f); juce::Graphics::ScopedSaveState z (g); g.addTransform (juce::AffineTransform::rotation (rueda * rueda * 9.42f).scaled (1 + 0.18f * std::sin (rueda * 3.14159f)).translated (r.getCentreX(), r.getCentreY())); const auto c = rueda > 0 ? th.acc : th.fg; g.setColour (c); g.drawRoundedRectangle (-7.2f, -7.2f, 14.4f, 14.4f, 3, 1.6f); auto p = [&] (float x, float y) { g.fillEllipse (x * 3.6f - 1.35f, y * 3.6f - 1.35f, 2.7f, 2.7f); }; if (cara % 2) p (0, 0); if (cara > 1) { p (-1, -1); p (1, 1); } if (cara > 3) { p (1, -1); p (-1, 1); } if (cara == 6) { p (-1, 0); p (1, 0); }
}
//==== teclado =================================================================
static bool negra (int i) { const int c = i % 12; return c == 1 || c == 3 || c == 6 || c == 8 || c == 10; }
RF Teclas::area (int i) const { constexpr float pd = 4, ga = 1.8f; const float ww = ((float) getWidth() - pd * 2) / 15; int w = 0; for (int k = 0; k < i; ++k) w += ! negra (k); const int c = i % 12; if (! negra (i)) return { pd + (float) w * ww + ga / 2, pd, ww - ga, (float) getHeight() - pd * 2 }; return { pd + (float) w * ww - 5.75f + (c == 1 || c == 6 ? -1.0f : c == 3 || c == 10 ? 1.0f : 0.0f), pd, 11.5f, 20 }; }
int Teclas::cual (PF p) const { for (int v = 0; v < 2; ++v) for (int i = 0; i < 25; ++i) if (negra (i) == (v == 0) && area (i).expanded (1.0f, 5).contains (p)) return 48 + i; return -1; }
void Teclas::toca (int n) { if (n == puesta) return; if (puesta >= 0) proc.tecla (puesta, false); puesta = n; if (n >= 0) proc.tecla (n, true); }
void Teclas::tick() { bool r = false; for (int i = 0; i < 25; ++i) if (const bool l = proc.pisadas[(size_t) (48 + i)]; l != luz[(size_t) i]) { luz[(size_t) i] = l; r = true; } if (r) repaint(); }
void Teclas::paint (juce::Graphics& g)
{
    g.setColour (th.tray); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8); for (int v = 0; v < 2; ++v) for (int i = 0; i < 25; ++i)
    {
        if (negra (i) != (v == 1)) continue; const auto r = area (i); if (v) { juce::Path q; const auto e = r.expanded (1.7f, 0).withTop (0).withBottom (r.getBottom() + 1.7f); q.addRoundedRectangle (e.getX(), e.getY(), e.getWidth(), e.getHeight(), 4, 4, false, false, true, true); g.setColour (th.tray); g.fillPath (q); } juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 3.2f, 3.2f, false, false, true, true); if (luz[(size_t) i]) g.setGradientFill ({ th.keyA, 0, r.getY(), th.keyB, 0, r.getBottom(), false }); else if (v) g.setColour (th.off); else { g.setColour (th.kShadow); g.fillPath (p, juce::AffineTransform::translation (0, 1.4f)); g.setGradientFill ({ th.on2, 0, r.getY(), th.on1, 0, r.getY() + 10, false }); } g.fillPath (p);
    }
}
//==== ventana =================================================================
PulsarEditor::PulsarEditor (PulsarProcessor& p) : AudioProcessorEditor (p), pop (fonts), antesP (fonts, {}, Icon::prev), preset (fonts, {}), luegoP (fonts, {}, Icon::next), undo (fonts, {}, Icon::undo), midi (fonts, "MIDI"), tema (fonts, {}, Icon::half), prende (fonts, "On"), pantalla (p), voces (fonts, { "Pulse 1", "Pulse 2", "Noise" }), teclas (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    en (midi, 206, 14, 64, 28); en (tema, 276, 14, 28, 28); en (antesP, 16, 52, 26, 28); en (preset, 48, 52, 160, 28); en (luegoP, 214, 52, 26, 28); en (undo, 246, 52, 26, 28); en (dado, 278, 52, 26, 28); en (pantalla, 26, 100, 268, 102); en (voces, 16, 222, 216, 33); en (prende, 240, 222, 64, 30); en (teclas, 16, 425, 288, 43); midi.led = 0;
    for (int k = 0; k < P::kPerillas; ++k) { dials.push_back (std::make_unique<Dial> (fonts, P::nombre (0, k), k, 36.0f)); auto& d = *dials.back(); en (d, 52 + k % 4 * 72 - 34, 262 + k / 4 * 79, 68, 76); d.show = [this, k] (double v) { return P::valor (proc.viendo, k, (float) v); }; d.cual = [this, k] { return proc.ccDe (proc.viendo, k); }; d.onRight = [this, k, &d] (juce::Point<int> z) { menuPerilla (k, (z + d.getPosition()).toFloat()); }; } apunta();
    voces.lee = [this] { return proc.viendo.load(); }; voces.pon = [this] (int v) { proc.viendo = v; }; voces.viva = [this] (int v) { return proc.prendida (v); }; prende.onClick = [this] { const int q = P::de (proc.viendo, P::On); proc.toca (q, proc.dame (q) > 0.5f ? 0.0f : 1.0f); };
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; midi.onClick = [this] { menuMidi(); }; antesP.onClick = [this] { paso (-1); }; luegoP.onClick = [this] { paso (1); }; preset.onClick = [this] { menuPresets(); }; undo.onClick = [this] { proc.deshace(); }; dado.onPica = [this] { proc.dado (suerte); };
    setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; vistoMidi = proc.cuentaMidi; voces.tick (true); timerCallback(); startTimerHz (30);
}
void PulsarEditor::apunta()                                                         // las ocho perillas son de la voz elegida
{
    const int v = proc.viendo; if (v == apuntado) return; apuntado = v; for (int k = 0; k < P::kPerillas; ++k) { auto& d = *dials[(size_t) k]; d.llama (P::nombre (v, k)); auto* q = proc.param (P::de (v, k)); const auto r = q->getNormalisableRange(); d.apunta (q, k == P::Sweep || k == P::Tune || k == P::Fine ? 0.0 : (double) r.start, k == P::Tune ? 1 : 0); }
}
PulsarEditor::~PulsarEditor() { if (sucio) guardaVentana(); proc.aprende = -1; setLookAndFeel (nullptr); }
void PulsarEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void PulsarEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void PulsarEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void PulsarEditor::pinta (juce::Graphics& g) { const bool m = mago >= 0; g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, m ? 12.8f : 18.0f, -0.008f), m ? th.acc : th.fg, m ? juce::String ("Gira tus perillas en orden") : juce::String ("Chip Pulsar"), { 41, 13, 163, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void PulsarEditor::timerCallback()
{
    const double t = ahora(); apunta(); pantalla.tick (t); dado.tick(); voces.tick(); teclas.tick(); preset.set (preset.text, proc.presetNombre); undo.set (undo.faded, ! proc.puedeDeshacer()); { const bool o = proc.prendida (proc.viendo); prende.set (prende.on, o); prende.set (prende.text, juce::String (o ? "On" : "Off")); for (auto& d : dials) if (const float a = o ? 1.0f : 0.45f; std::abs (d->getAlpha() - a) > 0.01f) d->setAlpha (a); }
    if (const int c = proc.cuentaMidi; c != vistoMidi) { vistoMidi = c; midi.led = 1; midi.repaint(); } else if (midi.led > 0) { midi.led = std::max (0.0f, midi.led - 0.07f); midi.repaint(); }
    const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) (aprendia % P::kPerillas)]->ccUntil = t + 3; proc.guardaCC(); if (mago >= 0) { if (++mago < P::kPerillas) proc.aprende = P::kPagina + mago; else { mago = -1; lona.repaint(); } } } aprendia = proc.aprende; for (auto& d : dials) { d->waiting = aprendia >= 0 && d->destino == aprendia % P::kPerillas; d->repaint(); } midi.set (midi.on, aprendia >= 0); midi.set (midi.text, juce::String (aprendia >= 0 ? "Listo" : "MIDI")); } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void PulsarEditor::menuMidi() { if (proc.aprende >= 0) { mago = -1; proc.aprende = -1; aprendia = -1; for (auto& d : dials) { d->waiting = false; d->repaint(); } midi.set (midi.on, false); midi.set (midi.text, juce::String ("MIDI")); lona.repaint(); return; } pop.list ({ 110, 46 }, { { "Conectar mis 8 perillas", true }, { "Restablecer MIDI", true } }, [this] (int i) { if (i == 0) { mago = 0; proc.aprende = P::kPagina; lona.repaint(); } else { proc.midiInicial(); proc.guardaCC(); } }, 200); }
void PulsarEditor::menuPerilla (int k, PF q)
{
    const int v = proc.viendo, cc = proc.ccDe (v, k), yo = v * P::kPerillas + k; const bool a = proc.aprende == yo; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a, v, k, yo] (int i) { mago = -1; if (i == 0) proc.aprende = a ? -1 : yo; if (i == 1) proc.quitaCC (v, k); }, 150);
}
void PulsarEditor::paso (int d) { const auto& l = presets(); int en = d > 0 ? -1 : 0; for (int i = 0; i < (int) l.size(); ++i) if (U8 (l[(size_t) i].nombre) == proc.presetNombre) en = i; const int n = (int) l.size(); proc.aplica ((en + d + n) % n); }
juce::Array<juce::File> PulsarEditor::mios() const { auto l = proc.misDocs().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.chip"); l.sort(); return l; }
void PulsarEditor::menuPresets()
{
    const RF b { 8, 84, 304, 372 }; scroll = 0; for (auto& q : presets()) if (U8 (q.nombre) == proc.presetNombre) grupo = q.grupo;
    pop.show (b, [this, b] (Pop& q)
    {
        const float x = b.getX() + 8, y = b.getY() + 8; for (int i = 0; i < kGrupos + 2; ++i) q.items.push_back ({ Pop::Cat, { x, y + (float) i * 32 + (i >= kGrupos ? 13.0f : 0.0f), 90, 30 }, i < kGrupos ? U8 (grupos[i]) : i == kGrupos ? U8 ("Míos") : juce::String ("Guardar"), {}, 1000 + i, i == grupo }); q.items.push_back ({ Pop::Line, { x + 4, y + 32 * kGrupos + 5, 82, 1 }, {}, {} }); q.items.push_back ({ Pop::Line, { x + 95, b.getY() + 1, 1, b.getHeight() - 2 }, {}, {} }); const float lx = x + 101, lw = b.getRight() - lx - 14; constexpr int ven = 11;
        std::vector<Pop::Item> l; if (grupo < kGrupos) { for (int i = 0; i < (int) presets().size(); ++i) if (const auto& r = presets()[(size_t) i]; r.grupo == grupo) l.push_back ({ Pop::Preset, {}, U8 (r.nombre), {}, i, U8 (r.nombre) == proc.presetNombre }); } else { const auto m = mios(); for (int i = 0; i < m.size(); ++i) { const auto n = m[i].getFileNameWithoutExtension(); l.push_back ({ Pop::Preset, {}, n, {}, 2000 + i, n == proc.presetNombre }); } if (l.empty()) q.items.push_back ({ Pop::Label, { lx + 11, y + 8, lw, 20 }, U8 ("Aquí aparecen los tuyos"), {} }); }
        scroll = juce::jlimit (0, std::max (0, (int) l.size() - ven), scroll); for (int i = scroll; i < std::min ((int) l.size(), scroll + ven); ++i) { auto it = l[(size_t) i]; it.r = { lx, y + (float) (i - scroll) * 32, lw, 30 }; q.items.push_back (it); } if ((int) l.size() > ven) { const float H2 = b.getHeight() - 16, h = H2 * ven / (float) l.size(); q.items.push_back ({ Pop::Line, { b.getRight() - 8, y + (H2 - h) * (float) scroll / (float) ((int) l.size() - ven), 3, h }, {}, {} }); }
    }, [this] (int id)
    {
        if (id == 1000 + kGrupos + 1) { pop.close(); const auto d = proc.misDocs().getChildFile ("Presets"); d.createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Guardar preset", d.getChildFile ("Mi cartucho.chip"), "*.chip"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) proc.guarda (f.withFileExtension ("chip")); }); }
        else if (id >= 2000) { const auto l = mios(); if (id - 2000 < l.size()) proc.abre (l[id - 2000]); } else if (id >= 1000) { grupo = id - 1000; scroll = 0; } else proc.aplica (id);
    }, true); pop.onWheel = [this] (int d) { scroll += d; };
}
