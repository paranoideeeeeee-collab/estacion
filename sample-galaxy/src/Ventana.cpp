#include "Ventana.h"
#include "Marca.h"
#include "BinaryData.h"
#define U(x) juce::String (juce::CharPointer_UTF8 (x))
using juce::String; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using J = juce::Justification;
namespace galaxia
{
Tema tm; static juce::Colour hx (juce::uint32 c) { return juce::Colour (0xff000000u | c); }
void Tema::pon (bool l)
{
    claro = l; b1 = hx (l ? 0xf1f3f3 : 0x1e2022); b2 = hx (l ? 0xe9eced : 0x191a1c); fg = hx (l ? 0x212528 : 0xf0f1f1); dim = hx (l ? 0x5f676c : 0xa2a7aa); line = hx (l ? 0xc6cbcd : 0x44494c); k1 = hx (l ? 0xfdfdfc : 0x383c3f); k2 = hx (l ? 0xeef0f0 : 0x2c3032); riel = hx (l ? 0xd9dddf : 0x141617); tray = hx (l ? 0xcdd2d7 : 0x26292c); off = hx (l ? 0xdfe3e6 : 0x73797e); acc = hx (l ? 0xee6fa6 : 0xffa9cd); accT = hx (l ? 0xc93f7c : 0xffa9cd); menu = hx (l ? 0xfbfcfc : 0x232629); marco = hx (l ? 0x3a3e42 : 0x2c2f32); sombra = l ? hx (0x3c464e).withAlpha (0.22f) : juce::Colours::black.withAlpha (0.6f); hundo = juce::Colours::black.withAlpha (l ? 0.11f : 0.45f);
}
Letra::Letra() { using namespace BinaryData; cara[0] = juce::Typeface::createSystemTypefaceFor (HostGroteskRegular_ttf, HostGroteskRegular_ttfSize); cara[1] = juce::Typeface::createSystemTypefaceFor (HostGroteskMedium_ttf, HostGroteskMedium_ttfSize); cara[2] = juce::Typeface::createSystemTypefaceFor (HostGroteskSemiBold_ttf, HostGroteskSemiBold_ttfSize); }
juce::Font Letra::de (int p, float px) const { return juce::Font (cara[p]).withPointHeight (px); }
static void letrero (juce::Graphics& g, const juce::Font& f, juce::Colour c, const String& t, RF r, J j = J::centred) { g.setFont (f); g.setColour (c); g.drawText (t, r, j, true); }
static void borde (juce::Graphics& g, RF r, juce::Colour c, float rad = 7, float w = 1) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * 0.5f), rad, w); }
static void hundido (juce::Graphics& g, RF r, float rad) { g.setColour (tm.riel); g.fillRoundedRectangle (r, rad); juce::Graphics::ScopedSaveState s (g); juce::Path p; p.addRoundedRectangle (r, rad); g.reduceClipRegion (p); for (int i = 0; i < 3; ++i) { g.setColour (tm.hundo.withMultipliedAlpha (0.42f - i * 0.12f)); g.drawRoundedRectangle (r.translated (0, (float) i).expanded (1, 0.5f), rad, 1.4f); } }
static void traza (juce::Graphics& g, const char* svg, RF r, juce::Colour c, float w = 1.7f, bool lleno = false) { auto p = juce::Drawable::parseSVGPath (svg); const float k = r.getWidth() / 16; const auto t = juce::AffineTransform::scale (k).translated (r.getX(), r.getY()); g.setColour (c); if (lleno) g.fillPath (p, t); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t); }
static const char* kCorazon = "M8 13.5C3.5 10.5 2 8.3 2 6a3 3 0 0 1 6-1 3 3 0 0 1 6 1c0 2.3-1.5 4.5-6 7.5z";
static float ancho (const juce::Font& f, const String& t) { return f.getStringWidthFloat (t); }

//==== la lista =====================================================================
void Lista::paint (juce::Graphics& g)
{
    if (V.empty()) { g.setFont (le.de (0, 13)); g.setColour (tm.dim); g.drawFittedText (vacio, getLocalBounds().reduced (8, 14), J::topLeft, 4); return; } const float w = (float) getWidth();
    for (int k = std::max (0, (int) (y / 32)); k < (int) V.size() && k * 32 - y < getHeight(); ++k)
    {
        const auto& s = *bib.todos[(size_t) V[(size_t) k]]; RF r (0, k * 32 - y, w, 32); if (V[(size_t) k] == sel) { g.setColour (tm.acc.withAlpha (0.17f)); g.fillRoundedRectangle (r, 7); } else if (k == sobre) { g.setColour (tm.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 7); }
        g.setColour (tm.fg.withAlpha (0.55f)); for (int i = 0; i < 6; ++i) { int m = 0; for (int q = kPicos * i / 6; q < kPicos * (i + 1) / 6; ++q) m = std::max (m, (int) s.picos[(size_t) q]); const float h = std::max (2.0f, m / 255.0f * 16); g.fillRoundedRectangle (8 + i * 3.6f, r.getCentreY() - h / 2, 2, h, 1); }
        float x = w - 8; if (s.loop && s.bpm > 0) letrero (g, le.de (0, 12), tm.dim, String (juce::roundToInt (s.bpm)), { x - 30, r.getY(), 30, 32 }, J::centredRight); x -= 40; if (s.raiz >= 0) letrero (g, le.de (0, 12), tm.dim, tonalidad (s.raiz, s.modo), { x - 32, r.getY(), 32, 32 }, J::centredRight); x -= s.raiz >= 0 ? 38 : (s.loop ? 0 : -30); letrero (g, le.de (1, 13), tm.fg, s.nombre, { 40, r.getY(), x - 40, 32 }, J::centredLeft);
    }
    { const float h = (float) getHeight(), t = V.size() * 32.0f; if (y + h < t) { const auto c = tm.b2; g.setGradientFill ({ c.withAlpha (0.0f), 0, h - 26, c, 0, h, false }); g.fillRect (0.0f, h - 26, w, 26.0f); } if (t > h && sobre >= 0) { const float a = std::max (24.0f, h * h / t); g.setColour (tm.fg.withAlpha (0.20f)); g.fillRoundedRectangle (w - 3, (h - a) * y / std::max (1.0f, t + 14 - h), 3, a, 1.5f); } }
}
void Lista::muestra (int s) { sel = s; for (size_t k = 0; k < V.size(); ++k) if (V[k] == s) { const float a = k * 32.0f; if (a < y) corre (a); else if (a + 32 > y + getHeight() - 14) corre (a + 46 - getHeight()); } repaint(); }
void Lista::mouseDown (const juce::MouseEvent& e) { baja = en (e.position.y); ya = false; if (auto* p = getParentComponent()) p->grabKeyboardFocus(); if (baja >= 0 && e.mods.isPopupMenu()) { if (onMenu) onMenu (V[(size_t) baja]); baja = -1; } }
void Lista::mouseDrag (const juce::MouseEvent& e) { if (baja >= 0 && ! ya && e.getDistanceFromDragStart() > 6) { ya = true; if (onArrastra) onArrastra (V[(size_t) baja]); } }
void Lista::mouseUp (const juce::MouseEvent&) { if (baja >= 0 && baja < (int) V.size() && ! ya && onToca) onToca (V[(size_t) baja]); baja = -1; }

//==== el panel =====================================================================
Panel::Panel (juce::File d, bool cs) : bib (d), son (bib.formatos), gal (bib), lis (bib, le), casa (d), conSonido_ (cs)
{
    { if (auto x = juce::parseXML (casa.getChildFile ("ajustes.xml"))) { auto t = juce::ValueTree::fromXml (*x); if (t.hasType ("ajustes")) aj = t; } } tm.pon ((bool) aj.getProperty ("claro", true)); chico = aj.getProperty ("chico", false); f.sinRepetir = aj.getProperty ("sinRepetir", false);
    setOpaque (true); setWantsKeyboardFocus (true); for (auto* c : std::initializer_list<juce::Component*> { &gal, &lis, &busca }) addAndMakeVisible (c); addChildComponent (flo);
    gal.onToca = [this] (int i) { toca (i, true); }; gal.onMira = [this] (int) { repaint (rNom.getSmallestIntegerContainer()); }; gal.onMenu = lis.onMenu = [this] (int i) { menuDe = i; abre (4); }; lis.onToca = [this] (int i) { toca (i, false); }; lis.onArrastra = [this] (int i) { arrastra (i); };
    busca.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); busca.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); busca.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); busca.setBorder ({}); busca.setIndents (0, 0); busca.setJustification (J::centredLeft); busca.addListener (this); busca.setSelectAllWhenFocused (true);
    if (conSonido_) { std::unique_ptr<juce::XmlElement> x; if (aj.hasProperty ("salida")) x = juce::parseXML (aj["salida"].toString()); son.abre (x.get()); }
    for (size_t i = 0; i < bib.todos.size(); ++i) if (bib.todos[i]->ruta == aj["ultimo"].toString() && bib.todos[i]->vivo) sel = centro = (int) i; if (sel < 0) for (size_t i = 0; i < bib.todos.size() && sel < 0; ++i) if (bib.todos[i]->vivo && ! bib.todos[i]->roto && bib.todos[i]->instr == voz) sel = centro = (int) i; for (size_t i = 0; i < bib.todos.size() && sel < 0; ++i) if (bib.todos[i]->vivo && ! bib.todos[i]->roto) sel = centro = (int) i; gal.sel = sel; filtrar();
    ponTema (tm.claro); if (chico) setSize (340, 588); else setSize (std::clamp ((int) aj.getProperty ("ancho", 1060), 960, 4000), std::clamp ((int) aj.getProperty ("alto", 588), 500, 3000)); startTimerHz (30);
}
Panel::~Panel() { stopTimer(); guardaAjustes(); }
void Panel::guardaAjustes()
{
    aj.setProperty ("claro", tm.claro, nullptr); aj.setProperty ("chico", chico, nullptr); aj.setProperty ("sinRepetir", f.sinRepetir, nullptr); if (! chico && getWidth() >= 860) { aj.setProperty ("ancho", getWidth(), nullptr); aj.setProperty ("alto", getHeight(), nullptr); } if (sel >= 0) aj.setProperty ("ultimo", bib.todos[(size_t) sel]->ruta, nullptr); if (conSonido_) if (auto x = son.aparatos.createStateXml()) aj.setProperty ("salida", x->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()), nullptr); if (auto x = aj.createXml()) x->writeTo (casa.getChildFile ("ajustes.xml"));
}
void Panel::ponTema (bool c)
{
    tm.pon (c); busca.setFont (le.de (1, 13)); busca.applyFontToAllText (le.de (1, 13)); busca.setColour (juce::TextEditor::textColourId, tm.fg); busca.applyColourToAllText (tm.fg); busca.setColour (juce::CaretComponent::caretColourId, tm.acc); busca.setColour (juce::TextEditor::highlightColourId, tm.acc.withAlpha (0.35f)); busca.setColour (juce::TextEditor::highlightedTextColourId, tm.fg); busca.setTextToShowWhenEmpty (U ("kick oscuro, voz Am 90…"), tm.dim); repaint(); lis.repaint();
}
void Panel::ponChico (bool c) { if (c == chico) return; cierra(); if (! chico) guardaAjustes(); chico = c; f = c ? f : f; if (onMedida) onMedida(); else if (chico) setSize (340, 588); else setSize (aj.getProperty ("ancho", 1060), aj.getProperty ("alto", 588)); resized(); repaint(); }
String Panel::abrevia (int n) const { if (n >= 10000) return String (n / 1000) + "k"; if (n >= 1000) return String (n / 1000) + "," + String (n % 1000).paddedLeft ('0', 3); return String (n); }

void Panel::resized()
{
    z.clear(); const float W = (float) getWidth(), H = (float) getHeight(); auto mete = [this] (RF r, int id) { z.push_back ({ r, id }); return r; }; const auto m = le.de (1, 13); float x = W - 18;
    auto der = [&] (float w, int id) { x -= w; mete ({ x, 16, w, 32 }, id); x -= 8; }; der (32, tema); der (32, mini); const float tit = 18 + 29 + ancho (le.de (1, 18), "Sample Galaxy") + 16;
    if (! chico)
    {
        der (32, carp); der (32, favs); der (ancho (m, f.b1 > 0 ? "180 a 180" : "Tempo") + 40, tempo_); der (ancho (m, f.raiz >= 0 ? "Va con G#m" : "Tono") + 40, tono_);
        const float a = ancho (m, "Todos") + 24, b = ancho (m, "One shots") + 24, c = ancho (m, "Loops") + 24; x -= a + b + c + 6; mete ({ x + 3, 19, a, 26 }, todo); mete ({ x + 3 + a, 19, b, 26 }, uno); mete ({ x + 3 + a + b, 19, c, 26 }, loops); x -= 8; mete ({ tit, 16, x - tit, 32 }, flota);
        const float dx = W - 18 - 300, y0 = 62; rLcd = { 18, y0, dx - 18 - 18, H - y0 - 18 - 28 - 12 };
        { const auto t = le.de (1, 12), n = le.de (0, 11.5f); float s = 0; std::array<float, kInstr> w {}; for (int i = 0; i < kInstr; ++i) s += w[(size_t) i] = ancho (t, nombreInstr (i)) + 5 + ancho (n, abrevia (cuantos[(size_t) i])); const float hueco = 5, pad = (rLcd.getWidth() - s - hueco * (kInstr - 1)) / kInstr; float q = 18; for (int i = 0; i < kInstr; ++i) { mete ({ q, H - 18 - 28, w[(size_t) i] + pad, 28 }, etiqueta + i); q += w[(size_t) i] + pad + hueco; } }
        float y = y0; rNom = { dx, y, 300, 50 }; mete ({ dx + 268, y - 2, 32, 32 }, cor); y += 62; mete ({ dx, y, 52, 52 }, play); rOnda = mete ({ dx + 66, y - 3, 234, 58 }, onda); y += 65; for (auto& k : teclas ({ dx, y, 300, 50 })) z.push_back (k); y += 63; mete ({ dx, vacio() ? y0 + 82 : y, 300, 42 }, arr); y += 58; lis.setBounds ((int) dx - 8, (int) y + 22, 316, std::max (0, (int) (H - 12 - y - 22))); lis.setVisible (! vacio());
    }
    else
    {
        const float w = W - 36; mete ({ 18, 56, w, 32 }, flota); float y = 102; rLcd = { 18, y, w, std::max (120.0f, H - y - 18 - 42 - 14 - 50 - 14 - 58 - 12 - 50 - 14) }; y = rLcd.getBottom() + 14; rNom = { 18, y, w, 50 }; mete ({ W - 18 - 32, y - 2, 32, 32 }, cor); y += 62; mete ({ 18, y, 52, 52 }, play); rOnda = mete ({ 84, y - 3, w - 66, 58 }, onda); y += 65; for (auto& k : teclas ({ 18, y, w, 50 })) z.push_back (k); y += 63; mete ({ 18, y, w, 42 }, arr); lis.setVisible (false);
    }
    gal.setBounds (rLcd.reduced (10).toNearestInt()); const auto b = zona (flota); busca.setBounds (b.withTrimmedLeft (33).withTrimmedRight (10).toNearestInt()); flo.setBounds (getLocalBounds()); if (flotando) armaFlota();
}
RF Panel::zona (int id) const { for (auto& q : z) if (q.id == id) return q.r; return {}; }
int Panel::en (PF p) const { int r = nada; for (auto& q : z) if (q.r.contains (p) && q.id != flota) r = q.id; return r; }          // las teclas negras van al final
std::vector<Panel::Zona> Panel::teclas (RF r) { std::vector<Zona> v; const float w = (r.getWidth() - 8) / 7; static const bool ng[12] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 }; for (int k = 0; k < 2; ++k) { int j = 0; for (int i = 0; i < 12; ++i) { if (ng[i]) { if (k == 1) v.push_back ({ { r.getX() + 4 + j * w - w * 0.31f, r.getY() + 4, w * 0.62f, 25 }, tecla + i }); } else { if (k == 0) v.push_back ({ { r.getX() + 4 + w * j + 0.8f, r.getY() + 4, w - 1.6f, 42 }, tecla + i }); ++j; } } } return v; }

void Panel::teclado (juce::Graphics& g, RF r, int marcada, int punto, bool apagado)
{
    if (apagado) g.beginTransparencyLayer (0.4f); g.setColour (tm.tray); g.fillRoundedRectangle (r, 9); for (auto& k : teclas (r)) { const int i = k.id - tecla; const bool n = k.r.getHeight() < 30, on = i == marcada; juce::Path p; p.addRoundedRectangle (k.r.getX(), k.r.getY(), k.r.getWidth(), k.r.getHeight(), 4, 4, false, false, true, true); if (n) { g.setColour (tm.tray); g.strokePath (p, juce::PathStrokeType (3)); } else { g.setColour (juce::Colours::black.withAlpha (0.13f)); g.fillPath (p, juce::AffineTransform::translation (0, 1)); } if (on) g.setColour (tm.acc); else if (n) g.setColour (tm.off); else g.setGradientFill (tm.claro ? juce::ColourGradient (tm.k2, 0, k.r.getY(), tm.k1, 0, k.r.getBottom(), false) : juce::ColourGradient (hx (0xd3d7d9), 0, k.r.getY(), hx (0xeceeef), 0, k.r.getBottom(), false)); g.fillPath (p); if (i == punto) { g.setColour (on ? juce::Colours::white : tm.acc); g.fillRoundedRectangle (k.r.getCentreX() - 3, k.r.getBottom() - 11, 6, 6, 2); } } if (apagado) g.endTransparencyLayer();
}
void Panel::boton (juce::Graphics& g, int id, const String& t, bool on, bool flecha)
{
    const auto r = zona (id); if (on) { g.setColour (tm.acc.withAlpha (0.15f)); g.fillRoundedRectangle (r, 7); } else if (sobre == id) { g.setColour (tm.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 7); } borde (g, r, on ? tm.acc : tm.line); letrero (g, le.de (1, 13), tm.fg, t, flecha ? r.withTrimmedRight (16) : r); if (flecha) { juce::Path p; const float x = r.getRight() - 17, y = r.getCentreY(); p.startNewSubPath (x - 3, y - 1.5f); p.lineTo (x, y + 1.5f); p.lineTo (x + 3, y - 1.5f); g.setColour (tm.fg); g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
void Panel::icono (juce::Graphics& g, int id, bool on)
{
    boton (g, id, {}, on, false); const auto r = zona (id).withSizeKeepingCentre (16, 16); if (id == favs) traza (g, kCorazon, r, tm.fg); if (id == carp) traza (g, "M2 12.5v-9h4.2l1.5 2H14v7z", r, tm.fg); if (id == mini) traza (g, chico ? "M9.5 2.3h4.2v4.2M6.5 13.7H2.3V9.5M13.7 2.3l-4.2 4.2M2.3 13.7l4.2-4.2" : "M9.5 2.5v4h4M6.5 13.5v-4h-4M9.5 6.5l4.2-4.2M6.5 9.5l-4.2 4.2", r, tm.fg);
    if (id == tema) { g.setColour (tm.fg); g.drawEllipse (r.reduced (2), 1.7f); juce::Path p; p.addPieSegment (r.reduced (2), 0, juce::MathConstants<float>::pi, 0); g.fillPath (p); }
}
const Sonido* Panel::visto() const { const int i = gal.mira >= 0 && ! son.suena() ? gal.mira : sel; return i >= 0 && i < (int) bib.todos.size() ? bib.todos[(size_t) i].get() : nullptr; }
int Panel::semis (const Sonido& s) const { if (fijo < 0 || s.raiz < 0) return 0; int d = (fijo - s.raiz + 12) % 12; return d > 6 ? d - 12 : d; }

void Panel::paint (juce::Graphics& g)
{
    g.setGradientFill ({ tm.b1, 0, 0, tm.b2, 0, (float) getHeight(), false }); g.fillAll(); firmament::pon (g, 18, 32, 20, tm.acc); letrero (g, le.de (1, 18), tm.fg, "Sample Galaxy", { 47, 16, 160, 32 }, J::centredLeft);
    { const auto r = zona (flota); hundido (g, r, 9); if (busca.hasKeyboardFocus (true)) borde (g, r, tm.acc, 9, 1.5f); const RF q (r.getX() + 11, r.getY() + 8, 16, 16); g.setColour (tm.dim); g.drawEllipse (q.getX() + 2.4f, q.getY() + 2.4f, 9.2f, 9.2f, 1.7f); g.drawLine (q.getX() + 10.5f, q.getY() + 10.5f, q.getX() + 13.8f, q.getY() + 13.8f, 1.7f); }
    icono (g, mini, chico); icono (g, tema, false);
    if (! chico)
    {
        icono (g, favs, f.fav); icono (g, carp, flotando == 3); boton (g, tono_, f.raiz >= 0 ? "Va con " + tonalidad (f.raiz, f.modo) : String ("Tono"), f.raiz >= 0, true); boton (g, tempo_, f.b1 > 0 ? String ((int) f.b0) + " a " + String ((int) f.b1) : String ("Tempo"), f.b1 > 0, true);
        const auto a = zona (todo), c = zona (loops); hundido (g, a.getUnion (c).expanded (3), 9); static const char* n[] = { "Todos", "One shots", "Loops" }; for (int i = 0; i < 3; ++i) { const auto r = zona (todo + i); const bool on = f.tipo == i; if (on) { g.setColour (juce::Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (r.translated (0, 1.2f), 6.5f); g.setGradientFill ({ tm.k1, 0, r.getY(), tm.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, 6.5f); } letrero (g, le.de (1, 13), on ? tm.accT : tm.dim, n[i], r); }
        for (int i = 0; i < kInstr; ++i) { const auto r = zona (etiqueta + i); const bool on = f.instr == i, si = cuantos[(size_t) i] > 0; if (on) { g.setColour (tm.acc.withAlpha (0.15f)); g.fillRoundedRectangle (r, 7); } else if (sobre == etiqueta + i) { g.setColour (tm.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 7); } borde (g, r, on ? tm.acc : tm.line); const auto t = le.de (1, 12), q = le.de (0, 11.5f); const String s = nombreInstr (i), k = abrevia (cuantos[(size_t) i]); const float w1 = ancho (t, s), w2 = ancho (q, k), x = r.getCentreX() - (w1 + 5 + w2) / 2; letrero (g, t, si ? tm.fg : tm.dim, s, { x, r.getY(), w1 + 4, r.getHeight() }, J::centredLeft); letrero (g, q, tm.dim, k, { x + w1 + 5, r.getY(), w2 + 4, r.getHeight() }, J::centredLeft); }
    }
    g.setColour (juce::Colours::black.withAlpha (0.14f)); g.fillRoundedRectangle (rLcd.translated (0, 2), 15); g.setColour (hx (0x17181a)); g.fillRoundedRectangle (rLcd, 15); borde (g, rLcd, tm.marco, 13, 4);
    const bool nadaDe = vacio(); const auto* s = visto(); const float dx = rNom.getX(), dw = rNom.getWidth();
    if (nadaDe || ! s) { letrero (g, le.de (1, 23), tm.fg, nadaDe ? U ("Sin samples todavía") : bib.leyendo() ? U ("Escuchando…") : String ("Nada por aquí"), rNom.withHeight (28), J::centredLeft); g.setFont (le.de (0, 13)); g.setColour (tm.dim); g.drawFittedText (nadaDe ? U ("Elige la carpeta donde los guardas.\nSolo los lee: nada se mueve ni cambia de nombre.") : bib.leyendo() ? "Tus sonidos van apareciendo en la pantalla." : "Esa carpeta no tiene audios.", rNom.withTrimmedTop (31).withHeight (40).toNearestInt(), J::topLeft, 2, 1.0f); }
    else
    {
        letrero (g, le.de (1, 23), tm.fg, s->nombre, { dx, rNom.getY(), dw - 40, 28 }, J::centredLeft); traza (g, kCorazon, zona (cor).withSizeKeepingCentre (19, 19), s->fav ? tm.acc : sobre == cor ? tm.fg : tm.dim, 1.9f, s->fav); String t (nombreInstr (s->instr)); const String p = U ("  ·  "); t << p << (s->loop ? (s->bpm > 0 ? String (juce::roundToInt (s->bpm)) + " BPM" : String ("Loop")) : String (s->dur, 1) + " s"); if (s->raiz >= 0) { t << p << tonalidad (s->raiz, s->modo); if (semis (*s)) t << U (" → ") << tonalidad (fijo, s->modo); } letrero (g, le.de (0, 13), tm.dim, t, { dx, rNom.getY() + 30, dw, 18 }, J::centredLeft);
        const auto b = zona (play); for (float q : { 3.0f, 1.5f, 0.0f }) { g.setColour (tm.sombra.withMultipliedAlpha (0.28f)); g.fillEllipse (b.translated (0, 2.5f).expanded (q)); } g.setGradientFill ({ tm.k1, 0, b.getY(), tm.k2, 0, b.getBottom(), false }); g.fillEllipse (b); g.setColour (sobre == play ? tm.line.interpolatedWith (tm.fg, 0.25f) : tm.line); g.drawEllipse (b.reduced (0.5f), 1); const auto q = b.withSizeKeepingCentre (18, 18); if (son.suena()) { g.setColour (tm.accT); g.fillRoundedRectangle (q.getX() + 4.5f, q.getY() + 3, 3, 12, 1.5f); g.fillRoundedRectangle (q.getX() + 10.5f, q.getY() + 3, 3, 12, 1.5f); } else { juce::Path v; v.addTriangle (q.getX() + 6, q.getY() + 3.5f, q.getX() + 6, q.getY() + 14.5f, q.getX() + 14.5f, q.getY() + 9); g.setColour (tm.accT); g.fillPath (v); g.strokePath (v, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        pintaOnda (g); const auto k = zona (tecla); teclado (g, { k.getX() - 4.8f, k.getY() - 4, dw, 50 }, s->raiz >= 0 ? (fijo >= 0 ? fijo : -1) : -1, s->raiz, s->raiz < 0);
    }
    { const auto r = zona (arr); const bool on = nadaDe || s; g.setColour (tm.acc.withAlpha (0.25f)); if (on) g.fillRoundedRectangle (r.translated (0, 2).expanded (0.5f), 9); g.setColour (tm.acc.withMultipliedAlpha (on ? 1.0f : 0.4f).brighter (sobre == arr ? 0.08f : 0.0f)); g.fillRoundedRectangle (r, 9); const auto c = tm.claro ? juce::Colours::white : hx (0x1b1d1f); const String t = nadaDe ? "Elegir carpeta" : "Arrastrar"; const auto fo = le.de (1, 14); const float w = ancho (fo, t), x = r.getCentreX() - (w + (nadaDe ? 0 : 19)) / 2; g.setColour (c); if (! nadaDe) for (int i = 0; i < 6; ++i) g.fillEllipse (x + (i % 2) * 5, r.getCentreY() - 6.5f + (i / 2) * 5, 3, 3); letrero (g, fo, c, t, { x + (nadaDe ? 0 : 19), r.getY(), w + 6, r.getHeight() }, J::centredLeft); }
    if (! chico && ! nadaDe) { const float y = zona (arr).getBottom() + 14; const bool ce = centro >= 0 && std::find (lis.V.begin(), lis.V.end(), centro) != lis.V.end(); const String n = bib.leyendo() && bib.porHacer() > 0 ? "Escuchando " + abrevia (bib.hechos()) + " de " + abrevia (bib.porHacer()) : abrevia ((int) L.size()); const auto fd = le.de (0, 12.5f); const float w = ancho (fd, n) + 4; letrero (g, fd, tm.dim, n, { dx + dw - w, y, w, 18 }, J::centredRight); letrero (g, le.de (1, 12.5f), tm.fg, ce ? "Parecidos a " + bib.todos[(size_t) centro]->nombre : String ("Resultados"), { dx, y, dw - w - 10, 18 }, J::centredLeft); }
}
void Panel::pintaOnda (juce::Graphics& g)
{
    const auto* s = visto(); if (! s) return; const int n = (int) (rOnda.getWidth() / 4); const bool mia = sel >= 0 && s == bib.todos[(size_t) sel].get(); const auto t = son.actual(); const bool fina = mia && t && t->ruta == s->ruta && ! t->forma.empty(); const double pos = mia && son.suena() && fina ? son.lugar() : -1;
    for (int i = 0; i < n; ++i) { float v = 0; if (fina) { const int m = (int) t->forma.size(); for (int k = m * i / n; k < std::max (m * i / n + 1, m * (i + 1) / n); ++k) v = std::max (v, t->forma[(size_t) std::min (k, m - 1)]); } else v = s->picos[(size_t) (kPicos * i / n)] / 255.0f; const float h = std::max (2.6f, v * (rOnda.getHeight() - 2)); g.setColour (pos >= 0 && (double) i / n <= pos ? tm.acc : tm.line); g.fillRoundedRectangle (rOnda.getX() + i * 4, rOnda.getCentreY() - h / 2, 2.6f, h, 1.3f); }
}

//==== lo que pasa ===================================================================
void Panel::tic()
{
    ++cuadros; const bool cambio = bib.recoge(); if (cambio) { if (sel >= 0 && ! bib.todos[(size_t) sel]->vivo) sel = centro = -1; if (sel < 0) for (size_t i = 0; i < bib.todos.size(); ++i) if (bib.todos[i]->vivo && ! bib.todos[i]->roto) { sel = centro = (int) i; gal.sel = sel; break; } filtrar (false); }
    const String l = bib.leyendo() ? String (bib.hechos()) + "/" + String (bib.porHacer()) : String(); if (l != leido && (cuadros % 6 == 0 || l.isEmpty())) { leido = l; repaint(); if (flotando == 3) armaFlota(); }
    const bool s = son.suena(); if (s != sonaba) { sonaba = s; repaint(); } const auto t = son.actual(); if (t != formaDe) { formaDe = t; repaint (rOnda.getSmallestIntegerContainer()); } if (s) repaint (rOnda.expanded (2).getSmallestIntegerContainer());
    const float n = son.nivel(); const auto* p = getPeer(); if (p && p->isMinimised()) return; const bool enfrente = juce::Process::isForegroundProcess(); if (enfrente || s || gal.enEntrada() || cambio || cuadros % 3 == 0) gal.cuadro (n, s);          // detras de REAPER se mueve menos y casi no gasta
    if (cuadros % 15 == 0) revisaSiToca();
}
void Panel::revisaSiToca() { const auto t = juce::Time::getMillisecondCounter(); if (ultimaRev == 0) ultimaRev = t; const bool e = juce::Process::isForegroundProcess(); static bool antes = true; if (e && ! antes && t - ultimaRev > 20000 && ! bib.leyendo() && ! bib.carpetas.isEmpty()) { ultimaRev = t; bib.revisar(); } antes = e; }          // al volver a la ventana busca lo nuevo
void Panel::filtrar (bool enc) { L = bib.filtra (f); cuantos = bib.conteo (f); gal.sel = sel; gal.pon (L, enc, f.algo()); lista(); resized(); repaint(); }
void Panel::lista() { const bool en_ = centro >= 0 && centro < (int) bib.todos.size() && bib.todos[(size_t) centro]->vivo; const float y = lis.y; auto v = bib.parecidos (en_ ? centro : -1, L, 300); const bool igual = v == lis.V; lis.vacio = vacio() ? String() : bib.leyendo() && L.empty() && ! f.algo() ? String() : U ("Nada con eso. Quita algún filtro."); if (! igual) lis.pon (std::move (v)); else lis.y = y; lis.sel = sel; lis.repaint(); }
void Panel::toca (int i, bool mapa, double desde)
{
    if (i < 0 || i >= (int) bib.todos.size()) return; const bool otro = i != sel; sel = i; const auto& s = *bib.todos[(size_t) i]; if (conSonido_ && ! son.aparatos.getCurrentAudioDevice()) { son.aparatos.initialiseWithDefaultDevices (0, 2); if (! son.aparatos.getCurrentAudioDevice() && flotando != 5) abre (5); } if (conSonido_ && son.aparatos.getCurrentAudioDevice()) son.toca (s.ruta, s.loop, semis (s), desde); if (mapa) { centro = i; lista(); lis.muestra (i); } else lis.muestra (i); if (otro || desde == 0) gal.elige (i, ! mapa, desde == 0); repaint();
}
void Panel::pica (int id, PF p)
{
    if (id >= todo && id <= loops) { f.tipo = id - todo; filtrar(); } else if (id == favs) { f.fav = ! f.fav; filtrar(); } else if (id == tema) { ponTema (! tm.claro); guardaAjustes(); } else if (id == mini) ponChico (! chico); else if (id == tono_) abre (1); else if (id == tempo_) abre (2); else if (id == carp) abre (3);
    else if (id >= etiqueta && id < etiqueta + kInstr) { const int c = id - etiqueta; f.instr = f.instr == c ? -1 : c; gal.ilumina (-1); filtrar(); } else if (id == arr && vacio()) agregaCarpeta(); else if (sel < 0) return; else if (id == play) { if (son.suena()) { son.para(); repaint(); } else toca (sel, false); } else if (id == onda) toca (sel, false, std::clamp ((p.x - rOnda.getX()) / rOnda.getWidth(), 0.0f, 0.999f)); else if (id == cor) { bib.ponFav (sel, ! bib.todos[(size_t) sel]->fav); if (f.fav) filtrar (false); repaint(); }
    else if (id >= tecla && id < tecla + 12) { const auto& s = *bib.todos[(size_t) sel]; if (s.raiz < 0) return; const int r = id - tecla; fijo = fijo == r || r == s.raiz ? -1 : r; toca (sel, false); }
}
void Panel::mouseDown (const juce::MouseEvent& e) { grabKeyboardFocus(); baja = en (e.position); yaArrastro = false; if (e.mods.isPopupMenu()) { if (sel >= 0 && (rNom.contains (e.position) || baja == onda || baja == arr)) { menuDe = sel; abre (4); } baja = 0; return; } if (baja && ! (baja == arr && ! vacio())) pica (baja, e.position); }
void Panel::mouseDrag (const juce::MouseEvent& e) { if (baja == arr && ! vacio() && sel >= 0 && ! yaArrastro && e.getDistanceFromDragStart() > 5) { yaArrastro = true; arrastra (sel); } }
void Panel::mouseUp (const juce::MouseEvent&) { baja = 0; }
void Panel::mouseMove (const juce::MouseEvent& e) { const int k = en (e.position); if (k == sobre) return; sobre = k; gal.ilumina (f.instr < 0 && k >= etiqueta && k < etiqueta + kInstr ? k - etiqueta : -1); setMouseCursor (k == arr && ! vacio() ? juce::MouseCursor::DraggingHandCursor : k ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); }
void Panel::mouseExit (const juce::MouseEvent&) { sobre = 0; gal.ilumina (-1); repaint(); }
void Panel::textEditorTextChanged (juce::TextEditor&) { f.texto = busca.getText(); filtrar(); }
void Panel::textEditorReturnKeyPressed (juce::TextEditor&) { if (! lis.V.empty()) toca (lis.V[0], true); } void Panel::textEditorEscapeKeyPressed (juce::TextEditor&) { busca.setText ({}, true); grabKeyboardFocus(); }
bool Panel::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { if (flotando) cierra(); else if (f.instr >= 0) { f.instr = -1; filtrar(); } return true; } if (k == juce::KeyPress::spaceKey) { pica (play, {}); return true; } if (k == juce::KeyPress ('f', juce::ModifierKeys::commandModifier, 0)) { if (busca.isShowing()) busca.grabKeyboardFocus(); return true; }
    if ((k == juce::KeyPress::downKey || k == juce::KeyPress::upKey) && ! lis.V.empty()) { const auto i = std::find (lis.V.begin(), lis.V.end(), sel); int q = i == lis.V.end() ? (k == juce::KeyPress::downKey ? -1 : 1) : (int) (i - lis.V.begin()); q = std::clamp (q + (k == juce::KeyPress::downKey ? 1 : -1), 0, (int) lis.V.size() - 1); if (lis.V[(size_t) q] != sel || i == lis.V.end()) toca (lis.V[(size_t) q], false); return true; } return false;
}

//==== llevarlo a REAPER ==============================================================
juce::File Panel::copiaPara (int i)                                                    // el original, o una copia con la nota cambiada
{
    const auto& s = *bib.todos[(size_t) i]; const int d = semis (s); const juce::File o (s.ruta); if (d == 0) return o; auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Sample Galaxy"); if (conSonido_ ? dir.createDirectory().failed() : true) { dir = casa.getChildFile ("copias"); dir.createDirectory(); } const auto t = son.dame (s.ruta, s.loop, d); if (! t) return o; juce::TemporaryFile tf (dir.getChildFile ("copia.wav")); { std::unique_ptr<juce::FileOutputStream> os (tf.getFile().createOutputStream()); if (! os) return o; juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> e (w.createWriterFor (os.get(), t->sr, (unsigned) t->b.getNumChannels(), 24, {}, 0)); if (! e) return o; os.release(); if (! e->writeFromAudioSampleBuffer (t->b, 0, t->b.getNumSamples())) return o; }
    for (int k = 1; k < 50; ++k) { const auto r = dir.getChildFile (juce::File::createLegalFileName (s.nombre + U (" en ") + tonalidad (fijo, s.modo) + (k > 1 ? " " + String (k) : String()) + ".wav")); if (r.existsAsFile()) { if (r.hasIdenticalContentTo (tf.getFile())) return r; continue; } return tf.getFile().moveFileTo (r) ? r : o; } return o;
}
void Panel::arrastra (int i) { const auto a = copiaPara (i); if (! a.existsAsFile()) return; const juce::StringArray l { a.getFullPathName() }; if (pruebaArrastre) pruebaArrastre (l); else juce::DragAndDropContainer::performExternalDragDropOfFiles (l, false, this); }
void Panel::filesDropped (const juce::StringArray& l, int, int) { for (auto& q : l) { const juce::File a (q); bib.agregar (a.isDirectory() ? a : a.getParentDirectory()); } filtrar(); }
void Panel::agregaCarpeta() { cierra(); elector = std::make_unique<juce::FileChooser> ("Elige la carpeta de tus samples", juce::File::getSpecialLocation (juce::File::userMusicDirectory)); elector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c) { if (c.getResult().isDirectory()) { bib.agregar (c.getResult()); filtrar(); } }); }

//==== lo que flota ==================================================================
void Panel::abre (int c) { if (flotando == c && c != 4) { cierra(); return; } flotando = c; flo.sobre = -1; armaFlota(); flo.setVisible (true); flo.toFront (false); repaint(); }
void Panel::cierra() { if (! flotando) return; flotando = 0; flo.setVisible (false); repaint(); }
void Panel::armaFlota()
{
    flo.z.clear(); float w = 290, h = 0; PF at; if (flotando == 1) { w = 290; h = 146; at = { zona (tono_).getX(), 55 }; } if (flotando == 2) { w = 264; h = 138; at = { zona (tempo_).getX(), 55 }; } if (flotando == 3) { w = 360; h = 12 + 24 + bib.carpetas.size() * 30 + 6 + 32 + 10 + 30 + 30 + 12; at = { zona (carp).getX(), 55 }; } if (flotando == 4) { w = 300; h = 12 + 22 + 3 * 34 + 8 + 34 + 34 + 12 - 6; at = getMouseXYRelative().toFloat().translated (6, 6); } if (flotando == 5) { salidas.clear(); if (auto* t = son.aparatos.getCurrentDeviceTypeObject()) for (auto& q : t->getDeviceNames (false)) salidas.push_back (q); w = 340; h = 12 + 24 + std::max (1, (int) salidas.size()) * 32 + 10; at = { zona (carp).getX(), 55 }; }
    flo.caja = { std::clamp (at.x, 12.0f, std::max (12.0f, getWidth() - w - 12)), std::clamp (at.y, 8.0f, std::max (8.0f, getHeight() - h - 8)), std::min (w, getWidth() - 24.0f), h }; const auto b = flo.caja; auto mete = [this] (RF r, int id) { flo.z.push_back ({ r, id }); }; const float x = b.getX() + 12; float y = b.getY() + 12;
    if (flotando == 1) { for (auto& k : teclas ({ x, y + 24, 266, 50 })) flo.z.push_back (k); y += 84; mete ({ x + 3, y + 3, 64, 26 }, 1); mete ({ x + 67, y + 3, 64, 26 }, 2); mete ({ b.getRight() - 12 - 92, y, 92, 32 }, 3); }
    if (flotando == 2) { mete ({ x, y + 18, 240, 20 }, 1); mete ({ x, y + 58, 240, 20 }, 2); mete ({ x, y + 84, 92, 32 }, 3); }
    if (flotando == 3) { y += 24; for (int i = 0; i < bib.carpetas.size(); ++i) { mete ({ b.getRight() - 12 - 24, y + 2, 24, 26 }, 100 + i); y += 30; } y += 6; mete ({ x, y, 132, 32 }, 1); y += 42; mete ({ x, y, b.getWidth() - 24, 30 }, 2); y += 30; mete ({ x, y, b.getWidth() - 24, 30 }, 3); }
    if (flotando == 4) { y += 22; const float cw = (b.getWidth() - 24 - 18) / 4; for (int i = 0; i < kInstr; ++i) mete ({ x + (i % 4) * (cw + 6), y + (i / 4) * 34.0f, cw, 28 }, 200 + i); y += 3 * 34 + 8; mete ({ x + 3, y + 3, 80, 26 }, 1); mete ({ x + 83, y + 3, 60, 26 }, 2); y += 38; mete ({ x, y, b.getWidth() - 24, 30 }, 3); }
    if (flotando == 5) { y += 24; for (size_t i = 0; i < salidas.size(); ++i) { mete ({ x - 4, y, b.getWidth() - 16, 30 }, 300 + (int) i); y += 32; } } flo.repaint();
}
void Panel::Flota::paint (juce::Graphics& g)
{
    juce::DropShadow (juce::Colours::black.withAlpha (tm.claro ? 0.22f : 0.6f), 26, { 0, 10 }).drawForRectangle (g, caja.toNearestInt()); g.setColour (tm.menu); g.fillRoundedRectangle (caja, 12); borde (g, caja, tm.line, 12); auto& le = p.le; const float x = caja.getX() + 12, y = caja.getY() + 12, w = caja.getWidth() - 24; auto zo = [this] (int id) { for (auto& q : z) if (q.id == id) return q.r; return RF(); }; auto nota_ = [&] (const String& t, float yy) { letrero (g, le.de (0, 12.5f), tm.dim, t, { x + 2, yy, w, 16 }, J::centredLeft); };
    auto bot = [&] (int id, const String& t, bool on = false, bool puede = true) { const auto r = zo (id); if (on) { g.setColour (tm.acc.withAlpha (0.15f)); g.fillRoundedRectangle (r, 7); } else if (sobre == id && puede) { g.setColour (tm.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 7); } borde (g, r, on ? tm.acc : tm.line); letrero (g, le.de (1, r.getHeight() < 30 ? 12.0f : 13.0f), tm.fg, t, r); };
    auto riel = [&] (std::initializer_list<std::pair<int, const char*>> l, int on) { RF u; for (auto& q : l) u = u.isEmpty() ? zo (q.first) : u.getUnion (zo (q.first)); hundido (g, u.expanded (3), 9); for (auto& q : l) { const auto r = zo (q.first); if (q.first == on) { g.setColour (juce::Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (r.translated (0, 1.2f), 6.5f); g.setGradientFill ({ tm.k1, 0, r.getY(), tm.k2, 0, r.getBottom(), false }); g.fillRoundedRectangle (r, 6.5f); } letrero (g, le.de (1, 13), q.first == on ? tm.accT : tm.dim, q.second, r); } };
    auto palanca = [&] (RF r, const String& t, bool on) { letrero (g, le.de (1, 13), tm.fg, t, r.withTrimmedLeft (2), J::centredLeft); const RF q (r.getRight() - 34, r.getCentreY() - 9, 34, 18); if (on) { g.setColour (tm.acc); g.fillRoundedRectangle (q, 9); } else hundido (g, q, 9); g.setColour (tm.claro || on ? juce::Colours::white : hx (0xb5babd)); g.fillEllipse (on ? q.getRight() - 16 : q.getX() + 2, q.getY() + 2, 14, 14); };
    if (p.flotando == 1) { nota_ (U ("Busca lo que va con tu canción"), y); p.teclado (g, { x, y + 24, 266, 50 }, p.f.raiz, -1, false); riel ({ { 1, "Menor" }, { 2, "Mayor" } }, p.f.modo == 1 ? 1 : 2); bot (3, "Cualquiera"); }
    if (p.flotando == 2) { const double a = p.f.b1 > 0 ? p.f.b0 : 85, b = p.f.b1 > 0 ? p.f.b1 : 105; int k = 1; for (double v : { a, b }) { const auto r = zo (k); letrero (g, le.de (1, 13), tm.fg, (k == 1 ? "De " : "A ") + String ((int) v), r.translated (0, -19), J::centredLeft); const float q = r.getX() + 8 + (r.getWidth() - 16) * (float) ((v - 60) / 120); hundido (g, r.withSizeKeepingCentre (r.getWidth(), 6), 3); g.setColour (tm.acc); g.fillRoundedRectangle (r.withSizeKeepingCentre (r.getWidth(), 6).withRight (q), 3); g.setColour (juce::Colours::black.withAlpha (0.2f)); g.fillEllipse (q - 8, r.getCentreY() - 7, 16, 16); g.setColour (juce::Colours::white); g.fillEllipse (q - 8, r.getCentreY() - 8, 16, 16); borde (g, { q - 8, r.getCentreY() - 8, 16, 16 }, tm.line, 8); ++k; } bot (3, "Cualquiera"); }
    if (p.flotando == 3)
    {
        nota_ ("Nada se mueve ni cambia de nombre. Solo los lee.", y); float q = y + 24; for (int i = 0; i < p.bib.carpetas.size(); ++i, q += 30) { const auto c = p.bib.carpetas[i]; const String n = p.abrevia (p.bib.cuantos (c)); const auto f0 = le.de (0, 13); const float a = ancho (f0, n) + 6; auto fo = le.de (1, 13); String t = c; const float sitio = w - a - 40; if (ancho (fo, t) > sitio) { while (t.length() > 8 && ancho (fo, U ("…") + t) > sitio) t = t.substring (1); t = U ("…") + t; } letrero (g, fo, juce::File (c).isDirectory() ? tm.fg : tm.dim, t, { x + 2, q, sitio, 30 }, J::centredLeft); letrero (g, f0, tm.dim, n, { x + w - a - 30, q, a, 30 }, J::centredRight); traza (g, "M5 5l6 6M11 5l-6 6", zo (100 + i).withSizeKeepingCentre (15, 15), sobre == 100 + i ? tm.fg : tm.dim); }
        bot (1, "Agregar carpeta"); palanca (zo (2), p.bib.repetidos() ? "Ocultar repetidos (" + p.abrevia (p.bib.repetidos()) + ")" : String ("Ocultar repetidos"), p.f.sinRepetir); { const auto r = zo (3); if (sobre == 3) { g.setColour (tm.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r.expanded (4, 0), 7); } auto* d = p.son.aparatos.getCurrentAudioDevice(); letrero (g, le.de (1, 13), tm.fg, "Suena por", r.withTrimmedLeft (2), J::centredLeft); letrero (g, le.de (0, 13), d ? tm.dim : tm.accT, d ? d->getName() : String ("elige una salida"), r.withTrimmedLeft (84), J::centredRight); }
    }
    if (p.flotando == 4 && p.menuDe >= 0) { const auto& s = *p.bib.todos[(size_t) p.menuDe]; nota_ (s.nombre + " es", y); for (int i = 0; i < kInstr; ++i) bot (200 + i, nombreInstr (i), s.instr == i); riel ({ { 1, "One shot" }, { 2, "Loop" } }, s.loop ? 2 : 1); const auto r = zo (3); if (sobre == 3) { g.setColour (tm.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r.expanded (4, 0), 7); } letrero (g, le.de (1, 13), tm.fg, "Mostrar en su carpeta", r.withTrimmedLeft (2), J::centredLeft); }
    if (p.flotando == 5) { nota_ ("Por donde suena", y); auto* d = p.son.aparatos.getCurrentAudioDevice(); if (p.salidas.empty()) nota_ (U ("No encontré ninguna salida de audio."), y + 28); for (size_t i = 0; i < p.salidas.size(); ++i) { const auto r = zo (300 + (int) i); const bool on = d && d->getName() == p.salidas[i]; if (on || sobre == 300 + (int) i) { g.setColour (on ? tm.acc.withAlpha (0.17f) : tm.fg.withAlpha (0.05f)); g.fillRoundedRectangle (r, 7); } letrero (g, le.de (1, 13), tm.fg, p.salidas[i], r.reduced (8, 0), J::centredLeft); } }
}
void Panel::Flota::mouseMove (const juce::MouseEvent& e) { int k = -1; for (auto& q : z) if (q.r.contains (e.position)) k = q.id; if (k != sobre) { sobre = k; setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
void Panel::Flota::mouseDown (const juce::MouseEvent& e) { agarra = 0; if (! caja.contains (e.position)) { p.cierra(); return; } int k = -1; for (auto& q : z) if (q.r.contains (e.position)) k = q.id; if (p.flotando == 2 && (k == 1 || k == 2)) { agarra = k; mouseDrag (e); return; } if (k >= 0) p.picaFlota (k); }
void Panel::Flota::mouseDrag (const juce::MouseEvent& e) { if (! agarra) return; RF r; for (auto& q : z) if (q.id == agarra) r = q.r; const double v = std::round (60 + 120 * std::clamp ((e.position.x - r.getX() - 8) / (r.getWidth() - 16), 0.0f, 1.0f)); if (p.f.b1 <= 0) { p.f.b0 = 85; p.f.b1 = 105; } (agarra == 1 ? p.f.b0 : p.f.b1) = v; if (p.f.b0 > p.f.b1) { std::swap (p.f.b0, p.f.b1); agarra = 3 - agarra; } p.filtrar(); }
void Panel::picaFlota (int k)
{
    if (flotando == 1) { if (k >= tecla) f.raiz = k - tecla; else if (k == 3) { f.raiz = -1; cierra(); } else { f.modo = k == 1; if (f.raiz < 0) f.raiz = 9; } filtrar(); } else if (flotando == 2) { if (k == 3) { f.b0 = f.b1 = 0; cierra(); filtrar(); } }
    else if (flotando == 3) { if (k == 1) agregaCarpeta(); else if (k == 2) { f.sinRepetir = ! f.sinRepetir; filtrar(); guardaAjustes(); } else if (k == 3) { flotando = 0; abre (5); } else if (k >= 100) { bib.quitar (bib.carpetas[k - 100]); if (sel >= 0 && ! bib.todos[(size_t) sel]->vivo) { son.para(); sel = centro = -1; for (size_t i = 0; i < bib.todos.size() && sel < 0; ++i) if (bib.todos[i]->vivo && ! bib.todos[i]->roto) sel = centro = (int) i; } filtrar(); armaFlota(); } }
    else if (flotando == 4) { if (k >= 200) { bib.ponInstr (menuDe, k - 200); cierra(); filtrar (false); } else if (k == 3) { juce::File (bib.todos[(size_t) menuDe]->ruta).revealToUser(); cierra(); } else { bib.ponLoop (menuDe, k == 2); filtrar (false); armaFlota(); } }
    else if (flotando == 5) { auto s = son.aparatos.getAudioDeviceSetup(); s.outputDeviceName = salidas[(size_t) (k - 300)]; s.useDefaultOutputChannels = true; son.aparatos.setAudioDeviceSetup (s, true); guardaAjustes(); cierra(); } flo.repaint();
}
}
