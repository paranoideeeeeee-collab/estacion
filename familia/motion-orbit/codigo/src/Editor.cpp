#include "Editor.h"
#include "Marca.h"
using namespace mob; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = OrbitProcessor;

//==== pantalla ================================================================
void Pantalla::tick (double t)
{
    const auto a = proc.ajustesYa(); auto& m = proc.motor; const float x = (float) std::fmod (t, 4000.0), W = (float) getWidth(), H = (float) getHeight(); bool si; const float fuerza = std::min (1.0f, std::max ({ a.vol, std::abs (a.filtro), a.paneo, a.lejos, a.tono / 4 }) * 1.4f), D = a.hondo * fuerza;          // si solo se mueve el paneo, tambien se dibuja
    if (a.modo == Wave) { const int nv = a.forma > 0.6f ? 4 : 2; const double f = m.vFase, b = std::floor (f / nv) * nv; si = arte.dibuja (x, [&] (float c) { return 1 - D * (0.5f - 0.5f * olaDibujo (b + (double) c * nv, a)); }, (float) ((f - b) / nv), m.abierto, m.entra, m.viento, 0.11f, a.lejos * a.hondo, W, H); setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    else { si = arte.dibuja (x, [&] (float c) { return 1 - D * (1 - abre (a, (double) c * 16 + 64)); }, m.vaEn / 16, m.abierto, m.entra, m.viento, a.chop ? 0.17f : 0.09f, a.lejos * a.hondo, W, H); setMouseCursor (juce::MouseCursor::NormalCursor); } if (si) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.012f) { const float z = C * std::max (0.24f, std::round (std::sqrt (std::min (1.0f, q)) * 5) / 5), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x16221e), 0.32f + 0.62f * q); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== rieles ==================================================================
static void hueco (juce::Graphics& g, RF r, float radio)                             // hundido
{
    const auto k = hex (th.light ? 0xdee2e4 : 0x1b1d1f), q = hex (th.light ? 0xecefef : 0x25282a); juce::Path p; p.addRoundedRectangle (r, radio); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.06f)); g.fillRoundedRectangle (r.translated (0, 1.2f), radio); g.setGradientFill ({ k, 0, r.getY(), q, 0, r.getBottom(), false }); g.fillPath (p);
    juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (p); for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.026f : 0.075f)); g.drawRoundedRectangle (r.translated (0.4f, 0.9f).expanded (0.5f), radio, 1.5f + (float) i * 1.7f); } g.setColour (juce::Colours::black.withAlpha (th.light ? 0.10f : 0.35f)); g.drawRoundedRectangle (r, radio, 1);
}
static void tapa (juce::Graphics& g, RF r, float radio, bool h) { g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (r.translated (0, 2.3f), radio); g.setGradientFill ({ h ? th.k1.brighter (th.light ? 0.0f : 0.06f) : th.k1, 0, r.getY(), h ? th.k1 : th.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, radio); g.setColour (h ? th.kEdge.interpolatedWith (th.fg, 0.2f) : th.kEdge); g.drawRoundedRectangle (r, radio, 1); }
static void dibujito (juce::Graphics& g, int f, PF c, juce::Colour col, bool chico)          // 0 a 4 las formas; 5 Pump, 6 Chop
{
    juce::Path p; auto l = [&] (std::initializer_list<PF> q) { bool a = true; for (auto z : q) { if (a) p.startNewSubPath (c + z); else p.lineTo (c + z); a = false; } }; if (f == 0) for (int i = 0; i <= 24; ++i) { const float x = (float) i / 24, k = chico ? 6.5f : 7.5f; const PF z (-k + 2 * k * x, -4.2f * std::sin (6.2831853f * x)); if (i == 0) p.startNewSubPath (c + z); else p.lineTo (c + z); } if (f == 1) l ({ { -7.5f, 0 }, { -3.75f, -4.4f }, { 3.75f, 4.4f }, { 7.5f, 0 } }); if (f == 2) l ({ { -7.5f, 4 }, { 0, -4 }, { 0, 4 }, { 7.5f, -4 }, { 7.5f, 4 } }); if (f == 3) l ({ { -7.5f, 4 }, { -7.5f, -4 }, { 0, -4 }, { 0, 4 }, { 7.5f, 4 }, { 7.5f, -4 } }); if (f == 4) l ({ { -7.5f, 1 }, { -4.5f, 1 }, { -4.5f, -4 }, { -1, -4 }, { -1, 4 }, { 2.5f, 4 }, { 2.5f, -1.5f }, { 5, -1.5f }, { 5, 2 }, { 7.5f, 2 } });
    if (f == 5) { p.startNewSubPath (c.x - 6.5f, c.y - 3.2f); p.lineTo (c.x - 6.5f, c.y + 3.2f); p.cubicTo (c.x - 3, c.y + 3.2f, c.x - 2, c.y - 2.8f, c.x + 6.5f, c.y - 3.2f); } if (f == 6) l ({ { -6.5f, 3.4f }, { -6.5f, -3.4f }, { -2.5f, -3.4f }, { -2.5f, 3.4f }, { 1.8f, 3.4f }, { 1.8f, -3.4f }, { 6.5f, -3.4f } }); g.setColour (col); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void Riel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (1).withTrimmedBottom (2).reduced (1, 0); hueco (g, r, 9); const float m = 4, w = (r.getWidth() - 2 * m) / (float) n; const RF t (r.getX() + m + w * va, r.getY() + m, w, r.getHeight() - 2 * m - 1.5f); { juce::Graphics::ScopedSaveState z (g); juce::Path cl; cl.addRoundedRectangle (r, 9); g.reduceClipRegion (cl); for (int i = 1; i < 5; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.022f : 0.08f)); g.fillRoundedRectangle (t.translated (0, 1.5f).expanded ((float) i * 1.3f), 6.5f + (float) i); } } tapa (g, t, 6.5f, false);
    for (int i = 0; i < n; ++i) { const auto col = th.dim.withAlpha (isMouseOver() ? 1.0f : 0.80f).interpolatedWith (th.acc, juce::jlimit (0.0f, 1.0f, 1 - std::abs (va - (float) i))); const RF q (r.getX() + m + w * (float) i, t.getY(), w, t.getHeight()); if (cual == P::Mode) { const float an = fonts.at (1, 11.4f).getStringWidthFloat (textos[i]), x = q.getCentreX() - (an + 18) / 2; dibujito (g, i == 0 ? 0 : 4 + i, { x + 6.5f, q.getCentreY() }, col, true); put (g, fonts.at (1, 11.4f), col, textos[i], q.withLeft (x + 18), J::centredLeft); } else if (textos.isEmpty()) dibujito (g, i, q.getCentre(), col, false); else put (g, fonts.at (1, 11.2f), col, textos[i], q); }
}
void Pasos::tick() { const int v = proc.motor.entra > 0.0005f || proc.sync() ? juce::jlimit (0, 15, (int) proc.motor.vaEn.load()) : -1; bool r = v != visto; visto = v; for (int i = 0; i < 16; ++i) { const float q = proc.dame (P::Paso + i) > 0.5f ? 1.0f : 0.0f; auto& l = luz[(size_t) i]; if (std::abs (q - l) > 0.02f) { l += (q - l) * 0.45f; r = true; } else l = q; } if (r) repaint(); }
void Pasos::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.setColour (th.tray); g.fillRoundedRectangle (r, 8); const float w = (r.getWidth() - 6) / 16; for (int i = 0; i < 16; ++i)
    {
        const RF q (3 + (float) i * w + 1, 3.5f, w - 2, r.getHeight() - 7); const float l = luz[(size_t) i]; g.setColour (th.kShadow.withMultipliedAlpha (0.7f)); g.fillRoundedRectangle (q.translated (0, 1.2f), 3.6f); const bool f = i % 4 == 0; const auto a = th.light ? hex (f ? 0xf1f4f4 : 0xffffff) : hex (f ? 0x4d5357 : 0x3d4246), b = th.light ? hex (f ? 0xe4e8ea : 0xf3f5f5) : hex (f ? 0x44494d : 0x353a3d); g.setGradientFill ({ a.interpolatedWith (th.acc, l), 0, q.getY(), b.interpolatedWith (th.acc, l), 0, q.getBottom(), false }); g.fillRoundedRectangle (q, 3.6f); if (i == visto) { g.setColour (th.fg); g.drawRoundedRectangle (q.reduced (0.2f), 3.6f, 1.7f); }
    }
}
//==== el dado =================================================================
void Dado::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const bool o = isMouseOver(); if (o) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, rueda > 0 ? th.acc : o ? th.line.interpolatedWith (th.fg, 0.25f) : th.line, rueda > 0 ? 1.3f : 1.0f); juce::Graphics::ScopedSaveState z (g); g.addTransform (juce::AffineTransform::rotation (rueda * rueda * 9.42f).scaled (1 + 0.18f * std::sin (rueda * 3.14159f)).translated (r.getCentreX(), r.getCentreY())); const auto c = rueda > 0 ? th.acc : th.fg; g.setColour (c); g.drawRoundedRectangle (-7.2f, -7.2f, 14.4f, 14.4f, 3, 1.6f); auto p = [&] (float x, float y) { g.fillEllipse (x * 3.6f - 1.35f, y * 3.6f - 1.35f, 2.7f, 2.7f); }; if (cara % 2) p (0, 0); if (cara > 1) { p (-1, -1); p (1, 1); } if (cara > 3) { p (1, -1); p (-1, 1); } if (cara == 6) { p (-1, 0); p (1, 0); }
}
//==== ventana =================================================================
OrbitEditor::OrbitEditor (OrbitProcessor& p) : AudioProcessorEditor (p), pop (fonts), antesP (fonts, {}, Icon::prev), preset (fonts, {}), luegoP (fonts, {}, Icon::next), undo (fonts, {}, Icon::undo), tema (fonts, {}, Icon::half), pantalla (p), modo (fonts, p, P::Mode, { "Wave", "Pump", "Chop" }, 3, 2), libre (fonts, p, P::Tempo, { "Free", "Tempo" }, 2, 1), formas (fonts, p, P::Shape, {}, 5, 1), pasos (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    en (tema, 276, 14, 28, 28); en (antesP, 16, 52, 26, 28); en (preset, 48, 52, 160, 28); en (luegoP, 214, 52, 26, 28); en (undo, 246, 52, 26, 28); en (dado, 278, 52, 26, 28); en (pantalla, 26, 100, 268, 116); en (modo, 16, 235, 186, 33); en (libre, 208, 235, 96, 33); en (pasos, 16, 275, 288, 28); en (formas, 16, 274, 288, 31);
    static const char* const nom[P::kPerillas] = { "Rate", "Depth", "Length", "Curve", "Swing", "Volume", "Filter", "Pitch", "Pan", "Space" };
    for (int i = 0; i < P::kPerillas; ++i) { dials.push_back (std::make_unique<Dial> (fonts, nom[i], i, 36.0f)); auto& d = *dials.back(); en (d, juce::roundToInt (45 + (i % 5) * 57.5f - 29), 312 + i / 5 * 79, 58, 76); d.show = [this, i] (double v) { return P::valor (proc.detras (i), (float) v); }; d.cual = [this, i] { return proc.cc[(size_t) i].load(); }; d.onRight = [this, i, &d] (juce::Point<int> z) { menuPerilla (i, (z + d.getPosition()).toFloat()); }; if (proc.detras (i) == i && i != P::Rate && i != P::Length && i != P::Curve) d.apunta (proc.param (i), 0, 0); } apunta();
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; antesP.onClick = [this] { paso (-1); }; luegoP.onClick = [this] { paso (1); }; preset.onClick = [this] { menuPresets(); }; undo.onClick = [this] { proc.deshace(); }; dado.onPica = [this] { proc.dado (suerte); };
    setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; modo.tick (true); libre.tick (true); formas.tick (true); timerCallback(); startTimerHz (30);
}
void OrbitEditor::apunta()                                                         // tres perillas cambian de valor con el modo
{
    const int k = proc.entero (P::Mode) * 2 + (proc.sync() ? 1 : 0); if (k == apuntado) return; apuntado = k; const bool w = proc.onda(), s = proc.sync(); const int q = proc.detras (P::Rate); dials[P::Rate]->apunta (proc.param (q), q == P::Hz ? 0.25 : q == P::LapHz ? 0.03 : 0, s ? 1 : 0); dials[P::Length]->apunta (proc.param (proc.detras (P::Length)), w ? 0.5 : 0.05, 0); dials[P::Length]->llama (w ? "Width" : "Length"); dials[P::Curve]->apunta (proc.param (proc.detras (P::Curve)), 0, 0); formas.setVisible (w); pasos.setVisible (! w); if (! w) proc.motor.agarra = false;
}
OrbitEditor::~OrbitEditor() { if (sucio) guardaVentana(); proc.aprende = -1; proc.motor.agarra = false; setLookAndFeel (nullptr); }
void OrbitEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void OrbitEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void OrbitEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void OrbitEditor::pinta (juce::Graphics& g) { g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, 18, -0.008f), th.fg, "Motion Orbit", { 41, 13, 170, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void OrbitEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); dado.tick(); preset.set (preset.text, proc.presetNombre); undo.set (undo.faded, ! proc.puedeDeshacer()); apunta(); modo.tick(); libre.tick(); formas.tick(); pasos.tick();
    if (aprendia >= 0 && espera > 0 && t - espera > 6) { espera = 0; avisaMidi(); }
    const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) aprendia]->ccUntil = t + 3; proc.guardaCC(); } aprendia = a; espera = t; for (auto& d : dials) { d->waiting = d->destino == a; d->repaint(); } } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void OrbitEditor::avisaMidi()                                                    // llevas rato moviendo y no llega nada
{
    const bool r = proc.oido.vivo(); const RF b { 8, 112, 304, r ? 112.0f : 90.0f }; pop.show (b, [b, r] (Pop& q) { const char* const a[4] = { "No me llega nada de tu controlador.", "En REAPER abre Preferences > MIDI Inputs,", "dale clic derecho al tuyo y prende", "Enable input. Luego mueve la perilla." }; const char* const c[3] = { "No me llega nada de tu controlador.", "Aquí el MIDI llega por la pista:", "manda tu controlador a esta pista." }; for (int i = 0; i < (r ? 4 : 3); ++i) q.items.push_back ({ Pop::Label, { b.getX() + 14, b.getY() + 12 + (float) i * 22, b.getWidth() - 28, 20 }, U8 (r ? a[i] : c[i]), {} }); }, [] (int) {}, true);
}
void OrbitEditor::menuPerilla (int i, PF q)
{
    const int cc = proc.cc[(size_t) i]; const bool a = proc.aprende == i, bajo = proc.dame (P::Low) > 25; std::vector<std::pair<juce::String, bool>> l { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar " + OrbitProcessor::nombreCC (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }; if (i == P::Pan) l.push_back ({ bajo ? U8 ("● Graves al centro") : juce::String ("     Graves al centro"), true });
    pop.list (q, l, [this, a, i, bajo] (int k) { if (k == 0) proc.aprende = a ? -1 : i; if (k == 1) proc.quitaCC (i); if (k == 2) proc.toca (P::Low, bajo ? 20.0f : 120.0f); }, 150);
}
void OrbitEditor::paso (int d) { const auto& l = presets(); int en = d > 0 ? -1 : 0; for (int i = 0; i < (int) l.size(); ++i) if (U8 (l[(size_t) i].nombre) == proc.presetNombre) en = i; const int n = (int) l.size(); proc.aplica ((en + d + n) % n); }
juce::Array<juce::File> OrbitEditor::mios() const { auto l = proc.misDocs().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.orbit"); l.sort(); return l; }
void OrbitEditor::menuPresets()
{
    const RF b { 8, 84, 304, 384 }; scroll = 0; for (auto& q : presets()) if (U8 (q.nombre) == proc.presetNombre) grupo = q.grupo;
    pop.show (b, [this, b] (Pop& q)
    {
        const float x = b.getX() + 8, y = b.getY() + 8; for (int i = 0; i < kGrupos + 2; ++i) q.items.push_back ({ Pop::Cat, { x, y + (float) i * 32 + (i >= kGrupos ? 12.0f : 0.0f), 90, 30 }, i < kGrupos ? juce::String (grupos[i]) : i == kGrupos ? U8 ("Míos") : juce::String ("Guardar"), {}, 1000 + i, i == grupo }); q.items.push_back ({ Pop::Line, { x + 4, y + 32 * kGrupos + 5, 82, 1 }, {}, {} }); q.items.push_back ({ Pop::Line, { x + 95, b.getY() + 1, 1, b.getHeight() - 2 }, {}, {} }); const float lx = x + 101, lw = b.getRight() - lx - 14; constexpr int ven = 11;
        std::vector<Pop::Item> l; if (grupo < kGrupos) { for (int i = 0; i < (int) presets().size(); ++i) if (const auto& r = presets()[(size_t) i]; r.grupo == grupo) l.push_back ({ Pop::Preset, {}, U8 (r.nombre), {}, i, U8 (r.nombre) == proc.presetNombre }); } else { const auto m = mios(); for (int i = 0; i < m.size(); ++i) { const auto n = m[i].getFileNameWithoutExtension(); l.push_back ({ Pop::Preset, {}, n, {}, 2000 + i, n == proc.presetNombre }); } if (l.empty()) q.items.push_back ({ Pop::Label, { lx + 11, y + 8, lw, 20 }, U8 ("Aquí aparecen los tuyos"), {} }); }
        scroll = juce::jlimit (0, std::max (0, (int) l.size() - ven), scroll); for (int i = scroll; i < std::min ((int) l.size(), scroll + ven); ++i) { auto it = l[(size_t) i]; it.r = { lx, y + (float) (i - scroll) * 32, lw, 30 }; q.items.push_back (it); } if ((int) l.size() > ven) { const float H2 = b.getHeight() - 16, h = H2 * ven / (float) l.size(); q.items.push_back ({ Pop::Line, { b.getRight() - 8, y + (H2 - h) * (float) scroll / (float) ((int) l.size() - ven), 3, h }, {}, {} }); }
    }, [this] (int id)
    {
        if (id == 1000 + kGrupos + 1) { pop.close(); const auto d = proc.misDocs().getChildFile ("Presets"); d.createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Guardar preset", d.getChildFile ("Mi movimiento.orbit"), "*.orbit"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) proc.guarda (f.withFileExtension ("orbit")); }); }
        else if (id >= 2000) { const auto l = mios(); if (id - 2000 < l.size()) proc.abre (l[id - 2000]); } else if (id >= 1000) { grupo = id - 1000; scroll = 0; } else proc.aplica (id);
    }, true); pop.onWheel = [this] (int d) { scroll += d; };
}
