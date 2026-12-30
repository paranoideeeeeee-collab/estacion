#include "Editor.h"
#include "Marca.h"
using namespace mmd; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = MeridianProcessor;

//==== pantalla ================================================================
void Pantalla::oye (float dt)                                                       // 32 zonas de lo que esta saliendo, de 50 Hz a 18 kHz
{
    constexpr int N = 1024; std::array<float, N> re, im {}; const unsigned h = proc.cabeza.load (std::memory_order_acquire); float pico = 0; for (int i = 0; i < N; ++i) { const float s = proc.vista[(size_t) ((h - (unsigned) N + (unsigned) i) % (unsigned) MeridianProcessor::kVista)].load (std::memory_order_relaxed); pico = std::max (pico, std::abs (s)); re[(size_t) i] = s * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N)); }
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (re[(size_t) i], re[(size_t) j]); }
    for (int len = 2; len <= N; len <<= 1) for (int k = 0; k < len / 2; ++k) { const float wr = std::cos (-6.2831853f * (float) k / (float) len), wi = std::sin (-6.2831853f * (float) k / (float) len); for (int i = k; i < N; i += len) { const auto p = (size_t) i, q = (size_t) (i + len / 2); const float br = re[q] * wr - im[q] * wi, bi = re[q] * wi + im[q] * wr; re[q] = re[p] - br; im[q] = im[p] - bi; re[p] += br; im[p] += bi; } }
    const float bin = (float) proc.ritmo / N; std::array<float, 32> e {}; float top = 0; for (int i = 0; i < 32; ++i) { const float f0 = 50 * std::pow (360.0f, (float) i / 32), f1 = 50 * std::pow (360.0f, (float) (i + 1) / 32); const int a = std::max (1, (int) (f0 / bin)), b = std::min (N / 2 - 1, std::max (a + 1, (int) std::ceil (f1 / bin))); float s = 0; for (int k = a; k < b; ++k) s = std::max (s, re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]); s = std::sqrt (s) / 256 * std::sqrt (f0 / 300); e[(size_t) i] = s; top = std::max (top, s); }
    techo = std::max ({ top, techo * std::exp (-dt * 0.5f), 0.01f }); for (int i = 0; i < 32; ++i) { const float v = std::pow (juce::jlimit (0.0f, 1.0f, e[(size_t) i] / techo), 0.55f) * std::min (1.0f, pico * 20); auto& b = look.banda[(size_t) i]; b += (v - b) * (1 - std::exp (-dt * (v > b ? 22.0f : 7.0f))); }
    const float n = std::min (1.0f, std::pow (pico * 1.3f, 0.7f)); look.nivel += (n - look.nivel) * (1 - std::exp (-dt * (n > look.nivel ? 25.0f : 6.0f)));
}
void Pantalla::tick (double t)
{
    const float dt = (float) juce::jlimit (0.0, 0.1, t - ultimo); ultimo = t; oye (dt); look.t = (float) std::fmod (t, 4000.0); { const unsigned h = proc.motor.cabeza.load (std::memory_order_acquire); for (int i = 0; i < Marea::kPuntos; ++i) look.hist[(size_t) i] = proc.motor.hist[(size_t) ((h - 1u - (unsigned) i) % (unsigned) Motor::kHist)].load (std::memory_order_relaxed); } look.ahora = look.hist[0]; look.hondo = proc.dame (P::Depth); look.paneo = proc.dame (P::Pan); if (arte.dibuja (look, (float) getWidth(), (float) getHeight(), 3)) repaint();
}
// agarrar el LFO: mientras lo tienes, tu mano es la que lo mueve; al soltar vuelve a tomar vuelo
void Pantalla::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return; xDesde = e.position.x; manoDesde = proc.motor.mano; proc.motor.agarra = true; look.mano = true; }
void Pantalla::mouseDrag (const juce::MouseEvent& e) { if (look.mano) proc.motor.mano = manoDesde + (e.position.x - xDesde) / (float) std::max (1, getWidth()) * 1.6f; }
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.03f) { const float z = C * 0.92f * std::sqrt (std::min (1.0f, q)), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== rieles ==================================================================
static void hueco (juce::Graphics& g, RF r, float radio)                             // hundido
{
    const auto k = hex (th.light ? 0xdee2e4 : 0x1b1d1f), q = hex (th.light ? 0xecefef : 0x25282a); juce::Path p; p.addRoundedRectangle (r, radio); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.06f)); g.fillRoundedRectangle (r.translated (0, 1.2f), radio); g.setGradientFill ({ k, 0, r.getY(), q, 0, r.getBottom(), false }); g.fillPath (p);
    juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (p); for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.026f : 0.075f)); g.drawRoundedRectangle (r.translated (0.4f, 0.9f).expanded (0.5f), radio, 1.5f + (float) i * 1.7f); } g.setColour (juce::Colours::black.withAlpha (th.light ? 0.10f : 0.35f)); g.drawRoundedRectangle (r, radio, 1);
}
static void tapa (juce::Graphics& g, RF r, float radio, bool h) { g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (r.translated (0, 2.3f), radio); g.setGradientFill ({ h ? th.k1.brighter (th.light ? 0.0f : 0.06f) : th.k1, 0, r.getY(), h ? th.k1 : th.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, radio); g.setColour (h ? th.kEdge.interpolatedWith (th.fg, 0.2f) : th.kEdge); g.drawRoundedRectangle (r, radio, 1); }
static void dibujito (juce::Graphics& g, int f, PF c, juce::Colour col)
{
    juce::Path p; auto l = [&] (std::initializer_list<PF> q) { bool a = true; for (auto z : q) { if (a) p.startNewSubPath (c + z); else p.lineTo (c + z); a = false; } }; if (f == 0) for (int i = 0; i <= 24; ++i) { const float x = (float) i / 24; const PF z (-7.5f + 15 * x, -4.4f * std::sin (6.2831853f * x)); if (i == 0) p.startNewSubPath (c + z); else p.lineTo (c + z); } if (f == 1) l ({ { -7.5f, 0 }, { -3.75f, -4.4f }, { 3.75f, 4.4f }, { 7.5f, 0 } }); if (f == 2) l ({ { -7.5f, 4 }, { 0, -4 }, { 0, 4 }, { 7.5f, -4 }, { 7.5f, 4 } }); if (f == 3) l ({ { -7.5f, 4 }, { -7.5f, -4 }, { 0, -4 }, { 0, 4 }, { 7.5f, 4 }, { 7.5f, -4 } }); if (f == 4) l ({ { -7.5f, 1 }, { -4.5f, 1 }, { -4.5f, -4 }, { -1, -4 }, { -1, 4 }, { 2.5f, 4 }, { 2.5f, -1.5f }, { 5, -1.5f }, { 5, 2 }, { 7.5f, 2 } });
    g.setColour (col); g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void Riel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (1).withTrimmedBottom (2).reduced (1, 0); hueco (g, r, 9); const float m = 4, w = (r.getWidth() - 2 * m) / (float) n; const RF t (r.getX() + m + w * va, r.getY() + m, w, r.getHeight() - 2 * m - 1.5f); { juce::Graphics::ScopedSaveState z (g); juce::Path cl; cl.addRoundedRectangle (r, 9); g.reduceClipRegion (cl); for (int i = 1; i < 5; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.022f : 0.08f)); g.fillRoundedRectangle (t.translated (0, 1.5f).expanded ((float) i * 1.3f), 6.5f + (float) i); } } tapa (g, t, 6.5f, false);
    for (int i = 0; i < n; ++i) { const auto col = th.dim.withAlpha (isMouseOver() ? 1.0f : 0.80f).interpolatedWith (th.acc, juce::jlimit (0.0f, 1.0f, 1 - std::abs (va - (float) i))); const RF q (r.getX() + m + w * (float) i, t.getY(), w, t.getHeight()); if (textos.isEmpty()) dibujito (g, i, q.getCentre(), col); else put (g, fonts.at (1, 11.2f), col, textos[i], q); }
}
//==== el dado =================================================================
void Dado::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const bool o = isMouseOver(); if (o) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, rueda > 0 ? th.acc : o ? th.line.interpolatedWith (th.fg, 0.25f) : th.line, rueda > 0 ? 1.3f : 1.0f); juce::Graphics::ScopedSaveState z (g); g.addTransform (juce::AffineTransform::rotation (rueda * rueda * 9.42f).scaled (1 + 0.18f * std::sin (rueda * 3.14159f)).translated (r.getCentreX(), r.getCentreY())); const auto c = rueda > 0 ? th.acc : th.fg; g.setColour (c); g.drawRoundedRectangle (-7.2f, -7.2f, 14.4f, 14.4f, 3, 1.6f); auto p = [&] (float x, float y) { g.fillEllipse (x * 3.6f - 1.35f, y * 3.6f - 1.35f, 2.7f, 2.7f); }; if (cara % 2) p (0, 0); if (cara > 1) { p (-1, -1); p (1, 1); } if (cara > 3) { p (1, -1); p (-1, 1); } if (cara == 6) { p (-1, 0); p (1, 0); }
}
//==== ventana =================================================================
MeridianEditor::MeridianEditor (MeridianProcessor& p) : AudioProcessorEditor (p), pop (fonts), antesP (fonts, {}, Icon::prev), preset (fonts, {}), luegoP (fonts, {}, Icon::next), undo (fonts, {}, Icon::undo), tema (fonts, {}, Icon::half), pantalla (p), formas (fonts, p, P::Shape, {}, 5, 1), modo (fonts, p, P::Tempo, { "Free", "Tempo" }, 2, 1), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    en (tema, 276, 14, 28, 28); en (antesP, 16, 52, 26, 28); en (preset, 48, 52, 160, 28); en (luegoP, 214, 52, 26, 28); en (undo, 246, 52, 26, 28); en (dado, 278, 52, 26, 28); en (pantalla, 26, 100, 268, 130); en (formas, 16, 252, 170, 33); en (modo, 194, 252, 110, 33);
    static const char* const nom[P::kPerillas] = { "Speed", "Depth", "Volume", "Filter", "Pitch", "Pan", "Space" };
    for (int i = 0; i < P::kPerillas; ++i) { const bool g = i == 0; dials.push_back (std::make_unique<Dial> (fonts, nom[i], i, g ? 96.0f : 38.0f)); auto& d = *dials.back(); if (g) en (d, 16, 306, 124, 144); else en (d, 144 + (i - 1) % 3 * 54, 298 + (i - 1) / 3 * 84, 56, 80); d.show = [this, i] (double v) { return P::valor (proc.detras (i), (float) v); }; d.cual = [this, i] { return proc.cc[(size_t) i].load(); }; d.onRight = [this, i, &d] (juce::Point<int> z) { menuPerilla (i, (z + d.getPosition()).toFloat()); }; if (i != P::Rate) d.apunta (proc.param (i), 0, 0); } apuntaRate();
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; antesP.onClick = [this] { paso (-1); }; luegoP.onClick = [this] { paso (1); }; preset.onClick = [this] { menuPresets(); }; undo.onClick = [this] { proc.deshace(); }; dado.onPica = [this] { proc.dado (suerte); };
    setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; formas.tick (true); modo.tick (true); timerCallback(); startTimerHz (30);
}
void MeridianEditor::apuntaRate() { const bool s = proc.sync(); if ((int) s == conSync) return; conSync = s; dials[P::Rate]->apunta (proc.param (s ? P::Rate : P::Hz), s ? 0 : 0.02, s ? 1 : 0); }
MeridianEditor::~MeridianEditor() { if (sucio) guardaVentana(); proc.aprende = -1; pantalla.suelta(); setLookAndFeel (nullptr); }
void MeridianEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void MeridianEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void MeridianEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void MeridianEditor::pinta (juce::Graphics& g) { g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, 18, -0.008f), th.fg, "LFO Meridian", { 41, 13, 170, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void MeridianEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); dado.tick(); preset.set (preset.text, proc.presetNombre); undo.set (undo.faded, ! proc.puedeDeshacer()); apuntaRate(); formas.tick(); modo.tick();
    if (aprendia >= 0 && espera > 0 && t - espera > 6) { espera = 0; avisaMidi(); }
    const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) aprendia]->ccUntil = t + 3; proc.guardaCC(); } aprendia = a; espera = t; for (auto& d : dials) { d->waiting = d->destino == a; d->repaint(); } } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void MeridianEditor::avisaMidi()                                                    // llevas rato moviendo y no llega nada
{
    const bool r = proc.oido.vivo(); const RF b { 8, 112, 304, r ? 112.0f : 90.0f }; pop.show (b, [b, r] (Pop& q) { const char* const a[4] = { "No me llega nada de tu controlador.", "En REAPER abre Preferences > MIDI Inputs,", "dale clic derecho al tuyo y prende", "Enable input. Luego mueve la perilla." }; const char* const c[3] = { "No me llega nada de tu controlador.", "Aquí el MIDI llega por la pista:", "manda tu controlador a esta pista." }; for (int i = 0; i < (r ? 4 : 3); ++i) q.items.push_back ({ Pop::Label, { b.getX() + 14, b.getY() + 12 + (float) i * 22, b.getWidth() - 28, 20 }, U8 (r ? a[i] : c[i]), {} }); }, [] (int) {}, true);
}
void MeridianEditor::menuPerilla (int i, PF q)
{
    const int cc = proc.cc[(size_t) i]; const bool a = proc.aprende == i; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar " + MeridianProcessor::nombreCC (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a, i] (int k) { if (k == 0) proc.aprende = a ? -1 : i; if (k == 1) proc.quitaCC (i); }, 150);
}
void MeridianEditor::paso (int d) { const auto& l = presets(); int en = d > 0 ? -1 : 0; for (int i = 0; i < (int) l.size(); ++i) if (U8 (l[(size_t) i].nombre) == proc.presetNombre) en = i; const int n = (int) l.size(); proc.aplica ((en + d + n) % n); }
juce::Array<juce::File> MeridianEditor::mios() const { auto l = proc.misDocs().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.meridian"); l.sort(); return l; }
void MeridianEditor::menuPresets()
{
    const RF b { 8, 84, 304, 372 }; scroll = 0; for (auto& q : presets()) if (U8 (q.nombre) == proc.presetNombre) grupo = q.grupo;
    pop.show (b, [this, b] (Pop& q)
    {
        const float x = b.getX() + 8, y = b.getY() + 8; for (int i = 0; i < kGrupos + 2; ++i) q.items.push_back ({ Pop::Cat, { x, y + (float) i * 32 + (i >= kGrupos ? 13.0f : 0.0f), 90, 30 }, i < kGrupos ? juce::String (grupos[i]) : i == kGrupos ? U8 ("Míos") : juce::String ("Guardar"), {}, 1000 + i, i == grupo }); q.items.push_back ({ Pop::Line, { x + 4, y + 32 * kGrupos + 5, 82, 1 }, {}, {} }); q.items.push_back ({ Pop::Line, { x + 95, b.getY() + 1, 1, b.getHeight() - 2 }, {}, {} }); const float lx = x + 101, lw = b.getRight() - lx - 14; constexpr int ven = 11;
        std::vector<Pop::Item> l; if (grupo < kGrupos) { for (int i = 0; i < (int) presets().size(); ++i) if (const auto& r = presets()[(size_t) i]; r.grupo == grupo) l.push_back ({ Pop::Preset, {}, U8 (r.nombre), {}, i, U8 (r.nombre) == proc.presetNombre }); } else { const auto m = mios(); for (int i = 0; i < m.size(); ++i) { const auto n = m[i].getFileNameWithoutExtension(); l.push_back ({ Pop::Preset, {}, n, {}, 2000 + i, n == proc.presetNombre }); } if (l.empty()) q.items.push_back ({ Pop::Label, { lx + 11, y + 8, lw, 20 }, U8 ("Aquí aparecen los tuyos"), {} }); }
        scroll = juce::jlimit (0, std::max (0, (int) l.size() - ven), scroll); for (int i = scroll; i < std::min ((int) l.size(), scroll + ven); ++i) { auto it = l[(size_t) i]; it.r = { lx, y + (float) (i - scroll) * 32, lw, 30 }; q.items.push_back (it); } if ((int) l.size() > ven) { const float H2 = b.getHeight() - 16, h = H2 * ven / (float) l.size(); q.items.push_back ({ Pop::Line, { b.getRight() - 8, y + (H2 - h) * (float) scroll / (float) ((int) l.size() - ven), 3, h }, {}, {} }); }
    }, [this] (int id)
    {
        if (id == 1000 + kGrupos + 1) { pop.close(); const auto d = proc.misDocs().getChildFile ("Presets"); d.createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Guardar preset", d.getChildFile ("Mi marea.meridian"), "*.meridian"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) proc.guarda (f.withFileExtension ("meridian")); }); }
        else if (id >= 2000) { const auto l = mios(); if (id - 2000 < l.size()) proc.abre (l[id - 2000]); } else if (id >= 1000) { grupo = id - 1000; scroll = 0; } else proc.aplica (id);
    }, true); pop.onWheel = [this] (int d) { scroll += d; };
}
