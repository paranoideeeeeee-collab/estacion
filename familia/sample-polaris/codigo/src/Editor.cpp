#include "Editor.h"
#include "Marca.h"
using namespace spl; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using P = PolarisProcessor;
static juce::String nombreNota (int n) { static const char* const l[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return U8 (l[n % 12]) + juce::String (n / 12 - 1); }

//==== pantalla ================================================================
void Pantalla::tick (double t)
{
    puesta = proc.puesta(); notas.clear(); const int raiz = puesta != nullptr ? puesta->raiz : 60; for (int n = 0; n < 128; ++n) { auto& l = luz[(size_t) n]; const float q = proc.motor.brillo[(size_t) n]; l = q > l ? l + (q - l) * 0.6f : l + (q - l) * 0.35f; if (l > 0.01f) notas.push_back ({ (float) (n - raiz), l, proc.motor.lugar[(size_t) n].load() }); }
    cinta.graba = proc.grabando(); if (cinta.graba) { constexpr double ven = 3; cinta.alto.assign (134, 0.0f); const double b = std::max (ven, proc.segundosGrabados()), a = b - ven; for (int i = 0; i < 134; ++i) cinta.alto[(size_t) i] = proc.picoGrabado (a + ven * i / 134, a + ven * (i + 1) / 134); }
    if (arte.dibuja ((float) std::fmod (t, 4000.0), puesta != nullptr ? puesta->m.get() : nullptr, notas, cinta, encima, (float) getWidth(), (float) getHeight())) repaint();
}
void Pantalla::paint (juce::Graphics& g)
{
    const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), W = (float) getWidth(), A = (float) getHeight(); if (std::abs (sc - escala) > 0.001f || fondo.getWidth() != juce::roundToInt (W * sc)) { escala = sc; fondo = juce::Image (juce::Image::ARGB, std::max (1, juce::roundToInt (W * sc)), std::max (1, juce::roundToInt (A * sc)), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); vidrio (b, { 0, 0, W + 1, A + 1 }); sombraArriba (b, { 0, 0, W, A }); }
    { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); for (int y = 0; y < d.height; ++y) memcpy (d.getLinePointer (y), b.getLinePointer (y), (size_t) (d.width * d.pixelStride)); const float C = (float) arte.C; for (int y = 0; y < arte.H; ++y) for (int x = 0; x < arte.W; ++x) if (const float q = arte.size[(size_t) (y * arte.W + x)]; q > 0.012f) { const float z = C * std::max (0.24f, std::round (std::sqrt (std::min (1.0f, q)) * 5) / 5), o = (C - z) / 2; cellRect (d, (arte.px + (float) x * C + o) * sc, (arte.py + (float) y * C + o) * sc, z * sc, z * sc, hex (0x16221e), 0.32f + 0.62f * q); } }
    juce::Path r; r.addRoundedRectangle (0.0f, 0.0f, W, A, 5); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala));
}

//==== rieles y botones ========================================================
static void hueco (juce::Graphics& g, RF r, float radio)                             // hundido
{
    const auto k = hex (th.light ? 0xdee2e4 : 0x1b1d1f), q = hex (th.light ? 0xecefef : 0x25282a); juce::Path p; p.addRoundedRectangle (r, radio); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.06f)); g.fillRoundedRectangle (r.translated (0, 1.2f), radio); g.setGradientFill ({ k, 0, r.getY(), q, 0, r.getBottom(), false }); g.fillPath (p);
    juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (p); for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.026f : 0.075f)); g.drawRoundedRectangle (r.translated (0.4f, 0.9f).expanded (0.5f), radio, 1.5f + (float) i * 1.7f); } g.setColour (juce::Colours::black.withAlpha (th.light ? 0.10f : 0.35f)); g.drawRoundedRectangle (r, radio, 1);
}
static void tapa (juce::Graphics& g, RF r, float radio, bool h) { g.setColour (th.kShadow.withMultipliedAlpha (0.8f)); g.fillRoundedRectangle (r.translated (0, 2.3f), radio); g.setGradientFill ({ h ? th.k1.brighter (th.light ? 0.0f : 0.06f) : th.k1, 0, r.getY(), h ? th.k1 : th.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, radio); g.setColour (h ? th.kEdge.interpolatedWith (th.fg, 0.2f) : th.kEdge); g.drawRoundedRectangle (r, radio, 1); }
void Riel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (1).withTrimmedBottom (2).reduced (1, 0); hueco (g, r, 9); const float m = 4, w = (r.getWidth() - 2 * m) / 2; const RF t (r.getX() + m + w * va, r.getY() + m, w, r.getHeight() - 2 * m - 1.5f); { juce::Graphics::ScopedSaveState z (g); juce::Path cl; cl.addRoundedRectangle (r, 9); g.reduceClipRegion (cl); for (int i = 1; i < 5; ++i) { g.setColour (juce::Colours::black.withAlpha (th.light ? 0.022f : 0.08f)); g.fillRoundedRectangle (t.translated (0, 1.5f).expanded ((float) i * 1.3f), 6.5f + (float) i); } } tapa (g, t, 6.5f, false);
    for (int i = 0; i < 2; ++i) put (g, fonts.at (1, 12), th.dim.withAlpha (isMouseOver() ? 1.0f : 0.80f).interpolatedWith (th.acc, juce::jlimit (0.0f, 1.0f, 1 - std::abs (va - (float) i))), textos[i], { r.getX() + m + w * (float) i, t.getY(), w, t.getHeight() });
}
void Rec::paint (juce::Graphics& g)                                                  // circulo cuando espera, cuadrito cuando graba
{
    const auto r = getLocalBounds().toFloat(); const bool o = isMouseOver(); if (va > 0.01f) { g.setColour (th.acc.withAlpha ((0.08f + 0.12f * late) * va)); g.fillRoundedRectangle (r, 6); } else if (o) { g.setColour (th.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 6); } outline (g, r, (o ? th.line.interpolatedWith (th.fg, 0.25f) : th.line).interpolatedWith (th.acc, va), 1 + 0.3f * va); const float d = 11 - va, k = d / 2 * (1 - 0.6f * va); g.setColour (th.acc); g.fillRoundedRectangle (r.withSizeKeepingCentre (d, d), k);
}
//==== teclado =================================================================
static bool negra (int i) { const int c = i % 12; return c == 1 || c == 3 || c == 6 || c == 8 || c == 10; }
RF Teclas::area (int i) const { constexpr float pd = 4, ga = 1.4f; const float ww = ((float) getWidth() - pd * 2) / 22; int w = 0; for (int k = 0; k < i; ++k) w += ! negra (k); const int c = i % 12; if (! negra (i)) return { pd + (float) w * ww + ga / 2, pd, ww - ga, (float) getHeight() - pd * 2 }; return { pd + (float) w * ww - 4 + (c == 1 || c == 6 ? -0.7f : c == 3 || c == 10 ? 0.7f : 0.0f), pd, 8, 20 }; }
int Teclas::cual (PF p) const { for (int v = 0; v < 2; ++v) for (int i = 0; i < kN; ++i) if (negra (i) == (v == 0) && area (i).expanded (0.9f, 5).contains (p)) return kDe + i; return -1; }
void Teclas::toca (int n) { if (n == puesta) return; if (puesta >= 0) proc.tecla (puesta, false); puesta = n; if (n >= 0) proc.tecla (n, true); }
void Teclas::tick() { std::array<bool, kN> q {}; for (int n = 0; n < 128; ++n) if (proc.pisadas[(size_t) n]) { int k = n; while (k < kDe) k += 12; while (k >= kDe + kN) k -= 12; q[(size_t) (k - kDe)] = true; } if (q != luz) { luz = q; repaint(); } }
void Teclas::paint (juce::Graphics& g)
{
    g.setColour (th.tray); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8); for (int v = 0; v < 2; ++v) for (int i = 0; i < kN; ++i)
    {
        if (negra (i) != (v == 1)) continue; const auto r = area (i); if (v) { juce::Path q; const auto e = r.expanded (1.3f, 0).withTop (0).withBottom (r.getBottom() + 1.3f); q.addRoundedRectangle (e.getX(), e.getY(), e.getWidth(), e.getHeight(), 3, 3, false, false, true, true); g.setColour (th.tray); g.fillPath (q); } juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 2.4f, 2.4f, false, false, true, true); if (luz[(size_t) i]) g.setGradientFill ({ th.keyA, 0, r.getY(), th.keyB, 0, r.getBottom(), false }); else if (v) g.setColour (th.off); else { g.setColour (th.kShadow); g.fillPath (p, juce::AffineTransform::translation (0, 1.4f)); g.setGradientFill ({ th.on2, 0, r.getY(), th.on1, 0, r.getY() + 10, false }); } g.fillPath (p);
    }
}
//==== ventana =================================================================
PolarisEditor::PolarisEditor (PolarisProcessor& p) : AudioProcessorEditor (p), pop (fonts), caja (fonts, {}, Icon::chevDown), nota (fonts, {}, Icon::chevDown), tema (fonts, {}, Icon::half), pantalla (p), modo (fonts, p, P::Natural, { "Natural", "Classic" }), voces (fonts, p, P::Poly, { "Mono", "Poly" }), teclas (p), proc (p)
{
    setLookAndFeel (&look); ponTema (! proc.ajustes().getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); lona.setBounds (0, 0, W, H); auto en = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    en (tema, 276, 14, 28, 28); en (rec, 16, 52, 28, 28); en (caja, 50, 52, 190, 28); en (nota, 246, 52, 58, 28); en (pantalla, 26, 100, 268, 102); en (modo, 16, 222, 172, 33); en (voces, 196, 222, 108, 33); en (teclas, 16, 425, 288, 43); static const char* const nom[P::kPerillas] = { "Start", "Attack", "Release", "Slide", "Formant", "Vibrato", "Choir", "Space" };
    for (int k = 0; k < P::kPerillas; ++k) { dials.push_back (std::make_unique<Dial> (fonts, nom[k], k, 36.0f)); auto& d = *dials.back(); en (d, 52 + k % 4 * 72 - 34, 262 + k / 4 * 79, 68, 76); d.show = [k] (double v) { return P::valor (k, (float) v); }; d.cual = [this, k] { return proc.cc[(size_t) k].load(); }; d.onRight = [this, k, &d] (juce::Point<int> z) { menuPerilla (k, (z + d.getPosition()).toFloat()); }; d.apunta (proc.param (k), k == P::Choir ? 1 : k == P::Release ? 5 : 0, k == P::Choir ? 1 : 0); }
    lona.addChildComponent (pop); pop.setBounds (0, 0, W, H); tema.onClick = [this] { ponTema (! th.light, true); }; rec.onPica = [this] { if (proc.grabando()) proc.paraGrabar(); else if (const auto e = proc.graba(); e.isNotEmpty()) avisa (e); }; caja.onClick = [this] { if (proc.grabando()) proc.paraGrabar(); else if (proc.puesta() == nullptr && ! proc.puedeDeshacer()) abre(); else menuSonido(); }; nota.onClick = [this] { menuNota(); };
    setResizable (true, true); auto* c = getConstrainer(); c->setFixedAspectRatio ((double) W / H); c->setSizeLimits (W * 6 / 10, H * 6 / 10, W * 22 / 10, H * 22 / 10); const int g = proc.ajustes().getChildFile ("tamano.txt").loadFileAsString().getIntValue(), an = juce::jlimit (W * 6 / 10, W * 22 / 10, g > 0 ? g : kAbre); setSize (an, juce::roundToInt ((double) an * H / W)); listo = true; modo.tick (true); voces.tick (true); timerCallback(); startTimerHz (30);
}
PolarisEditor::~PolarisEditor() { if (sucio) guardaVentana(); proc.aprende = -1; setLookAndFeel (nullptr); }
void PolarisEditor::guardaVentana() { sucio = false; proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("tamano.txt").replaceWithText (juce::String (getWidth())); }
void PolarisEditor::resized() { if (getWidth() < 10) return; lona.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); if (listo) { sucio = true; sucioDesde = ahora(); } }
void PolarisEditor::ponTema (bool l, bool guarda) { th.apply (l, 0); repaint(); lona.repaint(); for (auto* c : lona.getChildren()) c->repaint(); if (guarda) { proc.ajustes().createDirectory(); proc.ajustes().getChildFile ("apariencia.txt").replaceWithText (l ? "claro" : "oscuro"); } }
void PolarisEditor::pinta (juce::Graphics& g) { const bool a = texto.isNotEmpty(); g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) H, false }); g.fillAll(); firmament::pon (g, 16, 28.0f, 19, th.acc); put (g, fonts.at (1, a ? 12.8f : 18.0f, -0.008f), a ? th.acc : th.fg, a ? texto : juce::String ("Sample Polaris"), { 41, 13, 228, 30 }, J::centredLeft); lcdFrame (g, pantalla.getBounds().toFloat().expanded (10)); g.setColour (hex (0x0a0b0b)); g.fillRoundedRectangle (pantalla.getBounds().toFloat().expanded (1.5f), 6.5f); }
void PolarisEditor::avisa (const juce::String& t) { texto = t; avisoHasta = ahora() + 4; lona.repaint(); }
void PolarisEditor::timerCallback()
{
    const double t = ahora(); pantalla.tick (t); modo.tick(); voces.tick(); teclas.tick(); const auto p = proc.puesta(); const bool gr = proc.grabando(); rec.tick (gr, t); if (proc.aviso.isNotEmpty()) { avisa (proc.aviso); proc.aviso.clear(); } if (texto.isNotEmpty() && t > avisoHasta) { texto.clear(); lona.repaint(); }
    caja.set (caja.text, gr ? (proc.segundosGrabados() > 0 ? juce::String (proc.segundosGrabados(), 1) + " s" : U8 ("Te escucho…")) : p != nullptr ? p->nombre : U8 ("Arrastra un sonido")); caja.set (caja.icon, gr ? Icon::none : Icon::chevDown); nota.set (nota.text, p != nullptr ? nombreNota (p->raiz) : U8 ("–")); nota.set (nota.icon, p != nullptr ? Icon::chevDown : Icon::none); nota.set (nota.faded, p == nullptr); { auto& f = *dials[P::Formant]; const bool sin = p != nullptr && (proc.dame (P::Natural) > 0.5f || ! p->m->afinado); if (f.faded != sin) { f.faded = sin; f.repaint(); } }
    if (aprendia >= 0 && espera > 0 && t - espera > 6) { espera = 0; avisaMidi(); }
    const int a = proc.aprende; if (a != aprendia) { if (aprendia >= 0 && a < 0) { dials[(size_t) aprendia]->ccUntil = t + 3; proc.guardaCC(); } aprendia = a; espera = t; for (auto& d : dials) { d->waiting = d->destino == a; d->repaint(); } } for (auto& d : dials) if (d->ccUntil > 0 && t > d->ccUntil) { d->ccUntil = 0; d->repaint(); } if (sucio && t - sucioDesde > 1) guardaVentana();
}
void PolarisEditor::avisaMidi()                                                    // llevas rato moviendo y no llega nada
{
    const bool r = proc.oido.vivo(); const RF b { 8, 112, 304, r ? 112.0f : 90.0f }; pop.show (b, [b, r] (Pop& q) { const char* const a[4] = { "No me llega nada de tu controlador.", "En REAPER abre Preferences > MIDI Inputs,", "dale clic derecho al tuyo y prende", "Enable input. Luego mueve la perilla." }; const char* const c[3] = { "No me llega nada de tu controlador.", "Aquí el MIDI llega por la pista:", "manda tu controlador a esta pista." }; for (int i = 0; i < (r ? 4 : 3); ++i) q.items.push_back ({ Pop::Label, { b.getX() + 14, b.getY() + 12 + (float) i * 22, b.getWidth() - 28, 20 }, U8 (r ? a[i] : c[i]), {} }); }, [] (int) {}, true);
}
void PolarisEditor::menuPerilla (int i, PF q)
{
    const int cc = proc.cc[(size_t) i]; const bool a = proc.aprende == i; pop.list (q, { { a ? "Cancelar" : "MIDI Learn", true }, { cc >= 0 ? "Quitar CC " + juce::String (cc) : juce::String ("Quitar MIDI"), cc >= 0 } }, [this, a, i] (int k) { if (k == 0) proc.aprende = a ? -1 : i; if (k == 1) proc.quitaCC (i); }, 150);
}
//==== el sonido ===============================================================
bool PolarisEditor::isInterestedInFileDrag (const juce::StringArray& f) { for (auto& r : f) if (P::esAudio (r)) return true; return false; }
void PolarisEditor::filesDropped (const juce::StringArray& f, int, int) { pantalla.encima = false; for (auto& r : f) if (P::esAudio (r)) { if (proc.grabando()) proc.paraGrabar(); if (const auto e = proc.carga (juce::File (r)); e.isNotEmpty()) avisa (e); return; } }
void PolarisEditor::abre() { const auto u = proc.ajustes().getChildFile ("carpeta.txt"); juce::File d (u.loadFileAsString().trim()); if (! d.isDirectory()) d = juce::File::getSpecialLocation (juce::File::userMusicDirectory); chooser = std::make_unique<juce::FileChooser> ("Elige un sonido", d, "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, u] (const juce::FileChooser& c) { const auto f = c.getResult(); if (! f.existsAsFile()) return; u.getParentDirectory().createDirectory(); u.replaceWithText (f.getParentDirectory().getFullPathName()); if (const auto e = proc.carga (f); e.isNotEmpty()) avisa (e); }); }
void PolarisEditor::menuSonido() { pop.list ({ 50, 84 }, { { U8 ("Abrir sonido…"), true }, { "Regresar al anterior", proc.puedeDeshacer() }, { "Quitar", proc.puesta() != nullptr } }, [this] (int k) { if (k == 0) abre(); if (k == 1) proc.deshace(); if (k == 2) proc.quita(); }, 190); }
void PolarisEditor::menuNota()                                                      // que nota es tu sonido: la detecta sola, y aqui se corrige
{
    const RF b { 134, 84, 170, 184 }; pop.show (b, [this, b] (Pop& q)
    {
        const auto p = proc.puesta(); if (p == nullptr) return; const float x = b.getX() + 10, y = b.getY() + 10, w = 34, sep = 38.6f; static const char* const l[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; for (int i = 0; i < 12; ++i) q.items.push_back ({ Pop::Chip, { x + (float) (i % 4) * sep, y + (float) (i / 4) * 32, w, 27 }, U8 (l[i]), {}, i, p->raiz % 12 == i });
        const float z = y + 100; q.items.push_back ({ Pop::Chip, { x, z, w, 27 }, U8 ("−"), {}, 20, false, p->raiz < 12 }); q.items.push_back ({ Pop::Label, { x + sep + 6, z, 2 * sep - 8, 27 }, "Octava " + juce::String (p->raiz / 12 - 1), {} }); q.items.push_back ({ Pop::Chip, { x + 3 * sep, z, w, 27 }, "+", {}, 21, false, p->raiz > 115 }); q.items.push_back ({ Pop::Chip, { x, z + 36, 3 * sep + w, 27 }, "Detectar", {}, 22 });
    }, [this] (int k) { const auto p = proc.puesta(); if (p == nullptr) return; if (k < 12) proc.ponRaiz (std::min (127, p->raiz / 12 * 12 + k)); if (k == 20) proc.ponRaiz (p->raiz - 12); if (k == 21) proc.ponRaiz (p->raiz + 12); if (k == 22) proc.detecta(); }, true);
}
