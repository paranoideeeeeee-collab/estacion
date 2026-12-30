#include "Editor.h"
#include "Marca.h"
using namespace muq; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = QuasarProcessor;

//==== pantalla ================================================================
void Pantalla::oye (float dt)                                                       // 32 zonas de lo que esta saliendo, de 50 Hz a 18 kHz
{
    constexpr int N = 1024; std::array<float, N> re, im {}; const unsigned h = proc.cabeza.load (std::memory_order_acquire); float pico = 0; for (int i = 0; i < N; ++i) { const float s = proc.vista[(size_t) ((h - (unsigned) N + (unsigned) i) % (unsigned) QuasarProcessor::kVista)].load (std::memory_order_relaxed); pico = std::max (pico, std::abs (s)); re[(size_t) i] = s * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N)); }
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (re[(size_t) i], re[(size_t) j]); }
    for (int len = 2; len <= N; len <<= 1) for (int k = 0; k < len / 2; ++k) { const float wr = std::cos (-6.2831853f * (float) k / (float) len), wi = std::sin (-6.2831853f * (float) k / (float) len); for (int i = k; i < N; i += len) { const auto p = (size_t) i, q = (size_t) (i + len / 2); const float br = re[q] * wr - im[q] * wi, bi = re[q] * wi + im[q] * wr; re[q] = re[p] - br; im[q] = im[p] - bi; re[p] += br; im[p] += bi; } }
    const float bin = (float) proc.ritmo / N; std::array<float, 32> e {}; float top = 0; for (int i = 0; i < 32; ++i) { const float f0 = 50 * std::pow (360.0f, (float) i / 32), f1 = 50 * std::pow (360.0f, (float) (i + 1) / 32); const int a = std::max (1, (int) (f0 / bin)), b = std::min (N / 2 - 1, std::max (a + 1, (int) std::ceil (f1 / bin))); float s = 0; for (int k = a; k < b; ++k) s = std::max (s, re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]); s = std::sqrt (s) / 256 * std::sqrt (f0 / 300); e[(size_t) i] = s; top = std::max (top, s); }
    techo = std::max ({ top, techo * std::exp (-dt * 0.5f), 0.01f }); for (int i = 0; i < 32; ++i) { const float v = std::pow (juce::jlimit (0.0f, 1.0f, e[(size_t) i] / techo), 0.55f) * std::min (1.0f, pico * 20); auto& b = look.banda[(size_t) i]; b += (v - b) * (1 - std::exp (-dt * (v > b ? 22.0f : 7.0f))); }
    const float n = std::min (1.0f, std::pow (pico * 1.3f, 0.7f)); look.nivel += (n - look.nivel) * (1 - std::exp (-dt * (n > look.nivel ? 25.0f : 6.0f)));
}
void Pantalla::tick (double t)
{
    const float dt = (float) juce::jlimit (0.0, 0.1, t - ultimo); ultimo = t; oye (dt); look.t = (float) std::fmod (t, 4000.0); look.golpe = proc.motor.vGolpe; look.pos = std::fmod (proc.vpos.load(), 4096.0); const float mu = proc.dame (P::Mutate); for (int e = 0; e < 4; ++e) { look.tipo[e] = proc.entero (P::BodyT + e); look.cant[e] = std::min (1.0f, proc.dame (P::BodyA + e) * mu * 1.1f); } if (arte.dibuja (look, (float) getWidth(), (float) getHeight(), 3)) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.03f) { const float z = C * 0.92f * std::sqrt (std::min (1.0f, q)), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x141d19), 1); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== el dado =================================================================
void Dado::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const bool o = isMouseOver(); if (o) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, rueda > 0 ? th.acc : o ? th.line.interpolatedWith (th.fg, 0.25f) : th.line, rueda > 0 ? 1.3f : 1.0f); juce::Graphics::ScopedSaveState z (g); g.addTransform (juce::AffineTransform::rotation (rueda * rueda * 9.42f).scaled (1 + 0.18f * std::sin (rueda * 3.14159f)).translated (r.getCentreX(), r.getCentreY())); const auto c = rueda > 0 ? th.acc : th.fg; g.setColour (c); g.drawRoundedRectangle (-7.2f, -7.2f, 14.4f, 14.4f, 3, 1.6f); auto p = [&] (float x, float y) { g.fillEllipse (x * 3.6f - 1.35f, y * 3.6f - 1.35f, 2.7f, 2.7f); }; if (cara % 2) p (0, 0); if (cara > 1) { p (-1, -1); p (1, 1); } if (cara > 3) { p (1, -1); p (-1, 1); } if (cara == 6) { p (-1, 0); p (1, 0); }
}
//==== ventana =================================================================
QuasarEditor::QuasarEditor (QuasarProcessor& p) : AudioProcessorEditor (p), pop (fonts), antesP (fonts, {}, Icon::prev), preset (fonts, {}), luegoP (fonts, {}, Icon::next), undo (fonts, {}, Icon::undo), tema (fonts, {}, Icon::half), pantalla (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    en (antesP, 184, 16, 26, 30); en (preset, 215, 16, 130, 30); en (luegoP, 350, 16, 26, 30); en (undo, 384, 16, 30, 30); en (dado, 420, 16, 30, 30); en (tema, 456, 16, 30, 30); en (pantalla, 30, 66, 252, 232);
    struct Lugar { const char* n; int x, y, w, h; float d; }; static const Lugar lu[P::kPerillas] = { { "Mutate", 306, 60, 180, 150, 104 }, { "Body", 16, 316, 112, 94, 50 }, { "Break", 134, 316, 112, 94, 50 }, { "Move", 258, 316, 112, 94, 50 }, { "Air", 376, 316, 112, 94, 50 }, { "Keep", 300, 218, 64, 88, 44 }, { "Tone", 364, 218, 64, 88, 44 }, { "Mix", 428, 218, 64, 88, 44 } };
    for (int i = 0; i < P::kPerillas; ++i) { const auto& q = lu[i]; dials.push_back (std::make_unique<Dial> (fonts, q.n, i, q.d)); auto& d = *dials.back(); en (d, q.x, q.y, q.w, q.h); d.show = [i] (double v) { return P::valor (i, (float) v); }; d.cual = [this, i] { return proc.cc[(size_t) i].load(); }; d.onRight = [this, i, &d] (juce::Point<int> z) { menuPerilla (i, (z + d.getPosition()).toFloat()); }; d.apunta (proc.param (i), 0, 0); }
    for (int e = 0; e < 4; ++e) { tipos.push_back (std::make_unique<Btn> (fonts, juce::String(), Icon::chevDown)); auto& b = *tipos.back(); en (b, 26 + e * 120 + (e > 1 ? 2 : 0), 414, 92, 30); b.onClick = [this, e] { menuTipo (e); }; b.onRight = [this, e] { proc.dado (e, suerte); }; }
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; antesP.onClick = [this] { paso (-1); }; luegoP.onClick = [this] { paso (1); }; preset.onClick = [this] { menuPresets(); }; undo.onClick = [this] { proc.deshace(); }; dado.onPica = [this] { proc.dado (-1, suerte); };
    setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; timerCallback(); startTimerHz (30);
}
QuasarEditor::~QuasarEditor() { if (sucio) guardaVentana(); proc.aprende = -1; setLookAndFeel (nullptr); }
void QuasarEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void QuasarEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void QuasarEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void QuasarEditor::pinta (juce::Graphics& g) { g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 20, 31.0f, 19, th.acc); put (g, fonts.at (1, 18, -0.008f), th.fg, "Destroy Quasar", { 46, 16, 136, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void QuasarEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); dado.tick(); preset.set (preset.text, proc.presetNombre); undo.set (undo.faded, ! proc.puedeDeshacer()); for (int e = 0; e < 4; ++e) { const int q = proc.entero (P::BodyT + e); auto& b = *tipos[(size_t) e]; b.set (b.text, P::tipos (e)[q]); auto& d = *dials[(size_t) (P::BodyA + e)]; if (d.faded != (q == 0)) { d.faded = q == 0; d.repaint(); } }
    const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) aprendia]->ccUntil = t + 3; proc.guardaCC(); } aprendia = a; for (auto& d : dials) { d->waiting = d->destino == a; d->repaint(); } } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void QuasarEditor::menuPerilla (int i, PF q)
{
    const int cc = proc.cc[(size_t) i]; const bool a = proc.aprende == i; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a, i] (int k) { if (k == 0) proc.aprende = a ? -1 : i; if (k == 1) { proc.cc[(size_t) i] = -1; proc.guardaCC(); } }, 150);
}
void QuasarEditor::menuTipo (int e)                                                 // se queda abierto para ir probando mientras suena
{
    const float an = 262, al = 178; const RF b { juce::jlimit (12.0f, (float) W - an - 12, 26.0f + (float) e * 120 + 46 - an / 2), 408 - al, an, al }; pop.show (b, [this, b, e] (Pop& q)
    {
        const auto& l = P::tipos (e); const int en = proc.entero (P::BodyT + e); const float x = b.getX() + 12, y = b.getY() + 12, w = 76; for (int i = 1; i < l.size(); ++i) q.items.push_back ({ Pop::Chip, { x + (float) ((i - 1) % 3) * (w + 5), y + (float) ((i - 1) / 3) * 33, w, 28 }, l[i], {}, i, i == en }); const float y2 = y + 3 * 33 + 3; if (l.size() < 10) q.items.push_back ({ Pop::Chip, { x + 2 * (w + 5), y + 66, w, 28 }, "Off", {}, 0, en == 0 }); else q.items.push_back ({ Pop::Chip, { x + 2 * (w + 5), y2 + 24, w, 28 }, "Off", {}, 0, en == 0 }); q.items.push_back ({ Pop::Label, { x + 2, y2, 236, 18 }, U8 (P::cuenta (e, en)), {} });
    }, [this, e] (int id) { proc.recuerda(); proc.toca (P::BodyT + e, (float) id); if (id > 0 && proc.dame (P::BodyA + e) < 0.02f) proc.toca (P::BodyA + e, 0.6f); }, true);
}
void QuasarEditor::paso (int d) { const auto& l = presets(); int en = d > 0 ? -1 : 0; for (int i = 0; i < (int) l.size(); ++i) if (U8 (l[(size_t) i].nombre) == proc.presetNombre) en = i; const int n = (int) l.size(); proc.aplica ((en + d + n) % n); }
juce::Array<juce::File> QuasarEditor::mios() const { auto l = proc.misDocs().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.quasar"); l.sort(); return l; }
void QuasarEditor::menuPresets()
{
    const RF b { 100, 52, 336, 398 }; scroll = 0; for (auto& q : presets()) if (U8 (q.nombre) == proc.presetNombre) grupo = q.grupo;
    pop.show (b, [this, b] (Pop& q)
    {
        const float x = b.getX() + 8, y = b.getY() + 8; for (int i = 0; i < kGrupos + 2; ++i) q.items.push_back ({ Pop::Cat, { x, y + (float) i * 32 + (i >= kGrupos ? 13.0f : 0.0f), 96, 30 }, i < kGrupos ? juce::String (grupos[i]) : i == kGrupos ? U8 ("Míos") : juce::String ("Guardar"), {}, 1000 + i, i == grupo }); q.items.push_back ({ Pop::Line, { x + 4, y + 32 * kGrupos + 5, 88, 1 }, {}, {} }); q.items.push_back ({ Pop::Line, { x + 103, b.getY() + 1, 1, b.getHeight() - 2 }, {}, {} }); const float lx = x + 110, lw = b.getRight() - lx - 14; constexpr int ven = 12;
        std::vector<Pop::Item> l; if (grupo < kGrupos) { for (int i = 0; i < (int) presets().size(); ++i) if (const auto& r = presets()[(size_t) i]; r.grupo == grupo) l.push_back ({ Pop::Preset, {}, U8 (r.nombre), {}, i, U8 (r.nombre) == proc.presetNombre }); } else { const auto m = mios(); for (int i = 0; i < m.size(); ++i) { const auto n = m[i].getFileNameWithoutExtension(); l.push_back ({ Pop::Preset, {}, n, {}, 2000 + i, n == proc.presetNombre }); } if (l.empty()) q.items.push_back ({ Pop::Label, { lx + 11, y + 8, lw, 20 }, U8 ("Aquí aparecen los tuyos"), {} }); }
        scroll = juce::jlimit (0, std::max (0, (int) l.size() - ven), scroll); for (int i = scroll; i < std::min ((int) l.size(), scroll + ven); ++i) { auto it = l[(size_t) i]; it.r = { lx, y + (float) (i - scroll) * 32, lw, 30 }; q.items.push_back (it); } if ((int) l.size() > ven) { const float H2 = b.getHeight() - 16, h = H2 * ven / (float) l.size(); q.items.push_back ({ Pop::Line, { b.getRight() - 8, y + (H2 - h) * (float) scroll / (float) ((int) l.size() - ven), 3, h }, {}, {} }); }
    }, [this] (int id)
    {
        if (id == 1000 + kGrupos + 1) { pop.close(); const auto d = proc.misDocs().getChildFile ("Presets"); d.createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Guardar preset", d.getChildFile ("Mi mutante.quasar"), "*.quasar"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) proc.guarda (f.withFileExtension ("quasar")); }); }
        else if (id >= 2000) { const auto l = mios(); if (id - 2000 < l.size()) proc.abre (l[id - 2000]); } else if (id >= 1000) { grupo = id - 1000; scroll = 0; } else proc.aplica (id);
    }, true); pop.onWheel = [this] (int d) { scroll += d; };
}
