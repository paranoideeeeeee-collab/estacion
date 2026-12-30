#include "Ventana.h"
#include "Marca.h"
#include "BinaryData.h"
using namespace firmament; using J = juce::Justification; using RF = juce::Rectangle<float>; using PF = juce::Point<float>;

//==== tarjeta =================================================================
Tarjeta::Tarjeta (Fonts& f, Ficha q) : ficha (std::move (q)), boton (f, "Instalar"), mas (f, {}, Icon::more), fonts (f) { addAndMakeVisible (boton); addChildComponent (mas); boton.onClick = [this] { if (onBoton) onBoton(); }; mas.onClick = [this] { if (onMas) onMas(); }; }
juce::Point<int> Tarjeta::medida (const Ficha& f) { return f.vista.hay() ? juce::Point<int> (f.vista.ancho, f.vista.alto) : juce::Point<int> (520, 358); }
juce::Point<float> Tarjeta::tamano (const Ficha& f, float e)                         // los completos se ven mas grandes; los sencillos, mas chicos
{
    const auto m = medida (f).toFloat(); const float alto = (f.grande ? 176.0f : 134.0f) * e, tope = (f.grande ? 330.0f : 160.0f) * e, k = std::min (alto / m.y, tope / m.x); return m * k;
}
void Tarjeta::resized()
{
    const float pie = (float) (getHeight() - PIE), k = mide.x / (float) medida (ficha).x; cuerpo = { 0, pie - mide.y, mide.x, mide.y }; const auto& v = ficha.vista; lcd = completo ? RF { (float) v.x * k, cuerpo.getY() + (float) v.y * k, (float) v.w * k, (float) v.h * k } : cuerpo.reduced (6); const int y = getHeight() - 30, w = std::min (getWidth() - 34, std::max (70, juce::roundToInt (fonts.at (1, 12).getStringWidthFloat (boton.text)) + 26)); boton.setBounds (0, y, w, 28); mas.setBounds (w + 6, y, 28, 28);
}
void Tarjeta::poner (Ficha f, Estado e, const Nucleo& n)
{
    ficha = std::move (f); estado = std::move (e); const auto a = n.ventana (ficha), b = n.vivo (ficha), p = n.pantalla (ficha); completo = ficha.vista.hay() && a.existsAsFile() && b.existsAsFile(); if (! completo) ficha.vista = {};
    const auto m = completo ? a.getLastModificationTime().toMilliseconds() ^ (b.getLastModificationTime().toMilliseconds() << 1) ^ 1 : p.getLastModificationTime().toMilliseconds(); if (m != marca || ! hoja.isValid()) { marca = m; cuadro = 0; foto = completo ? juce::ImageFileFormat::loadFrom (a).convertedToFormat (juce::Image::RGB) : juce::Image(); hoja = juce::ImageFileFormat::loadFrom (completo ? b : p).convertedToFormat (juce::Image::RGB); listaFoto = {}; listaHoja = {}; }
    cuadros = completo ? ficha.vista.cuadros : ficha.cuadros; columnas = completo ? ficha.vista.columnas : ficha.columnas; ms = completo ? ficha.vista.ms : ficha.ms;
    boton.text = ! estado.instalado ? String ("Instalar") : estado.hayNueva && ! ficha.retirado ? String ("Actualizar") : ficha.retirado ? String ("Desinstalar") : U8 ("Al día"); boton.lleno = ! ficha.retirado && (! estado.instalado || estado.hayNueva); boton.px = 12; botones(); resized(); repaint(); boton.repaint();
}
void Tarjeta::ocupar (float x, String t) { if (avance < 0) dicho = {}; avance = x; botones(); que = std::move (t); repaint(); }
void Tarjeta::libre() { avance = -1; botones(); repaint(); }
void Tarjeta::decir (String t, bool m) { dicho = std::move (t); mal = m; repaint(); }
static juce::Image encoger (const juce::Image& fuente, juce::Rectangle<int> r, int w, int h)      // promedia todos los pixeles que caen en cada uno: las letras chicas quedan nitidas
{
    const auto s = fuente.convertedToFormat (juce::Image::RGB); juce::Image o (juce::Image::RGB, w, h, false, juce::SoftwareImageType()); const juce::Image::BitmapData a (s, juce::Image::BitmapData::readOnly); juce::Image::BitmapData b (o, juce::Image::BitmapData::writeOnly); struct Paso { int i; float p; }; const auto pesos = [] (int de, int largo, int n) { std::vector<std::vector<Paso>> v ((size_t) n); const double e = (double) largo / n; for (int k = 0; k < n; ++k) { double x0 = k * e, x1 = x0 + e; if (e < 1) { const double c = (x0 + x1) / 2; x0 = std::max (0.0, c - 0.5); x1 = std::min ((double) largo, c + 0.5); } double suma = 0; for (int i = (int) x0; i < largo && i < x1; ++i) { const double q = std::min (x1, i + 1.0) - std::max (x0, (double) i); if (q > 1e-6) { v[(size_t) k].push_back ({ de + i, (float) q }); suma += q; } } for (auto& q : v[(size_t) k]) q.p /= (float) suma; } return v; };
    const auto X = pesos (r.getX(), r.getWidth(), w), Y = pesos (r.getY(), r.getHeight(), h); std::vector<float> f ((size_t) w * 3); for (int y = 0; y < h; ++y) { std::fill (f.begin(), f.end(), 0.0f); for (auto& q : Y[(size_t) y]) { const auto* l = a.getLinePointer (q.i); for (int x = 0; x < w; ++x) for (auto& m : X[(size_t) x]) { const auto* c = l + m.i * a.pixelStride; const float p = q.p * m.p; f[(size_t) x * 3] += p * c[0]; f[(size_t) x * 3 + 1] += p * c[1]; f[(size_t) x * 3 + 2] += p * c[2]; } } auto* d = b.getLinePointer (y); for (int x = 0; x < w; ++x) for (int c = 0; c < 3; ++c) d[x * b.pixelStride + c] = (juce::uint8) std::min (255.0f, f[(size_t) (x * 3 + c)] + 0.5f); } return o;
}
void Tarjeta::latir (double t) { if (! hoja.isValid() || cuadros < 2) return; const int c = (int) std::fmod (t * 1000 / ms, (double) cuadros); if (c != cuadro) { cuadro = c; repaint (lcd.getSmallestIntegerContainer()); } }
void Tarjeta::paint (juce::Graphics& g)
{
    const float px = g.getInternalContext().getPhysicalPixelScaleFactor(); const auto dibuja = [&g, px] (Lista& l, const juce::Image& i, juce::Rectangle<int> de, RF a)       // encogida una sola vez al tamano exacto de la pantalla
    {
        const int w = std::max (1, juce::roundToInt (a.getWidth() * px)), h = std::max (1, juce::roundToInt (a.getHeight() * px)); if (! l.im.isValid() || l.im.getWidth() != w || l.im.getHeight() != h || l.de != de) { l.im = encoger (i, de, w, h); l.de = de; } g.setOpacity (1.0f); g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality); g.drawImageTransformed (l.im, juce::AffineTransform::scale (a.getWidth() / (float) w, a.getHeight() / (float) h).translated (a.getPosition()));
    };
    const int cw = hoja.isValid() ? hoja.getWidth() / columnas : 1, ch = hoja.isValid() ? hoja.getHeight() / std::max (1, (cuadros + columnas - 1) / columnas) : 1; const juce::Rectangle<int> este ((cuadro % columnas) * cw, (cuadro / columnas) * ch, cw, ch);
    if (g.getClipBounds().toFloat().intersects (cuerpo))
    {
        if (completo)
        {
            g.setColour (th.kShadow.withMultipliedAlpha (0.45f)); g.fillRoundedRectangle (cuerpo.translated (0, 2), 7); { juce::Graphics::ScopedSaveState q (g); juce::Path r; r.addRoundedRectangle (cuerpo, 7); g.reduceClipRegion (r); dibuja (listaFoto, foto, foto.getBounds(), cuerpo); if (hoja.isValid()) dibuja (listaHoja, hoja, este, lcd); } g.setColour (th.line); g.drawRoundedRectangle (cuerpo.reduced (0.5f), 6.5f, 1);
        }
        else
        {
            g.setColour (th.frame); g.fillRoundedRectangle (cuerpo, 13); g.setColour (hex (0x17181a)); g.fillRoundedRectangle (cuerpo.reduced (4), 10); juce::Graphics::ScopedSaveState q (g); juce::Path r; r.addRoundedRectangle (lcd, 5); g.reduceClipRegion (r); g.setColour (hex (0xaed6c2)); g.fillAll(); if (hoja.isValid()) dibuja (listaHoja, hoja, este, lcd);
        }
    }
    if (eligiendo)                                                                 // un cuadrito para marcar
    {
        const bool o = isMouseOver(); if (elegida) { g.setColour (th.acc.withAlpha (0.13f)); g.fillRoundedRectangle (cuerpo, 7); } g.setColour (elegida ? th.acc : o ? th.dim : th.line); g.drawRoundedRectangle (cuerpo.reduced (0.8f), 6.5f, elegida ? 2.2f : 1.2f); const RF q (cuerpo.getRight() - 27, cuerpo.getY() + 7, 20, 20); g.setColour (elegida ? th.acc : th.light ? juce::Colours::white : hex (0x232629)); g.fillRoundedRectangle (q, 5); if (elegida) { juce::Path p; p.startNewSubPath (q.getX() + 5.2f, q.getY() + 10.4f); p.lineTo (q.getX() + 8.8f, q.getY() + 14); p.lineTo (q.getX() + 15, q.getY() + 6.6f); g.setColour (juce::Colours::white); g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } else { g.setColour (o ? th.fg : th.dim); g.drawRoundedRectangle (q.reduced (0.7f), 4.5f, 1.4f); }
        if (avance < 0) put (g, fonts.at (1, 12), estado.instalado ? th.fg : th.dim, estado.instalado ? (estado.hayNueva && ! ficha.retirado ? U8 ("Hay versión nueva") : String ("Instalado")) : String ("Sin instalar"), { 0, (float) getHeight() - 30, (float) getWidth(), 28 }, J::centredLeft);
    }
    const float W = (float) getWidth(), y = (float) (getHeight() - PIE); put (g, fonts.at (2, ficha.grande ? 15.0f : 13.8f), th.fg, ficha.titulo, { 0, y + 9, W + 12, 20 }, J::centredLeft);
    const bool ya = dicho.isNotEmpty(); g.setFont (fonts.at (0, 12.4f)); g.setColour (ya && mal ? hex (th.light ? 0xc23a2e : 0xff8a7d) : th.dim); g.drawFittedText (ya ? dicho : ficha.funcion, juce::Rectangle<float> (0, y + 29, W + (ya ? 0.0f : 14.0f), ya ? 26.0f : 17.0f).toNearestInt(), J::topLeft, ya ? 2 : 1, 0.85f);
    if (avance >= 0) { const float w = std::min (W, 170.0f), b = y + 56; put (g, fonts.at (1, 12), th.fg, que + (avance <= 1 && avance > 0 ? ", " + String (juce::roundToInt (avance * 100)) + " %" : String()), { 0, b, W + 10, 16 }, J::centredLeft); g.setColour (th.line); g.fillRoundedRectangle (0, b + 20, w, 4, 2); g.setColour (th.acc); if (avance > 1 || avance <= 0) g.fillRoundedRectangle ((float) (0.5 + 0.5 * std::sin (ahora() * 3)) * (w - 50), b + 20, 50, 4, 2); else g.fillRoundedRectangle (0, b + 20, std::max (4.0f, w * avance), 4, 2); }
}

//==== categorias ==============================================================
int Pestanas::poner (const juce::StringArray& l) { if (l != nombres) { const auto antes = nombres[cual]; nombres = l; cual = std::max (0, l.indexOf (antes)); } orilla.assign (1, 3.0f); for (auto& n : nombres) orilla.push_back (orilla.back() + std::ceil (fonts.at (1, 12.8f).getStringWidthFloat (n)) + 25); repaint(); return juce::roundToInt (orilla.back()) + 3; }
void Pestanas::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colours::white.withAlpha (th.light ? 0.9f : 0.05f)); g.fillRoundedRectangle (r.translated (0, 1), 8.5f); g.setColour (hex (th.light ? 0xdbdfe1 : 0x151718)); g.fillRoundedRectangle (r, 8.5f); outline (g, r, th.line, 1, 8.5f); for (int i = 0; i < nombres.size(); ++i) { const RF q (orilla[(size_t) i], 3, orilla[(size_t) i + 1] - orilla[(size_t) i], (float) getHeight() - 6); if (i == cual) { g.setColour (th.kShadow); g.fillRoundedRectangle (q.translated (0, 1.5f), 6.5f); g.setGradientFill ({ th.k1, 0, q.getY(), th.k2, 0, q.getBottom(), false }); g.fillRoundedRectangle (q, 6.5f); } put (g, fonts.at (1, 12.8f), i == cual ? th.acc : i == sobre ? th.fg : th.dim, nombres[i], q); }
}

//==== panel ===================================================================
static String corta (const String& t, int n) { return t.length() <= n ? t : t.substring (0, n / 2) + U8 ("…") + t.substring (t.length() - n / 2); }
Panel::Panel (Nucleo& n, File a) : pop (fonts), todo (fonts, "Actualizar todo"), busca (fonts, "Buscar novedades"), tema (fonts, {}, Icon::half), carpeta (fonts, "Cambiar carpeta"), inicio (fonts, U8 ("Poner en el menú Inicio")), hub (fonts, "Actualizar Firmament"), elige_ (fonts, "Seleccionar"), todos (fonts, "Todos"), limpia (fonts, "Limpiar"), baja (fonts, "Descargar"), borra (fonts, "Borrar"), pestanas (fonts), nucleo (n), ajustes (std::move (a)), vista ("vista")
{
    setLookAndFeel (&look); ponerTema (! ajustes.getChildFile ("apariencia.txt").loadFileAsString().startsWith ("oscuro"), false); addAndMakeVisible (lona); { juce::Rectangle<int> area (0, 0, 1920, 1080); if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) area = d->userArea; W = juce::jlimit (760, 980, area.getWidth() * 66 / 100); alto = juce::jlimit (520, 660, area.getHeight() * 76 / 100); const auto t = juce::StringArray::fromTokens (ajustes.getChildFile ("ventana.txt").loadFileAsString(), " ", ""); if (t.size() == 2 && t[0].getIntValue() > 0) { W = juce::jlimit (760, std::max (760, area.getWidth()), t[0].getIntValue()); alto = juce::jlimit (520, std::max (520, area.getHeight() - 32), t[1].getIntValue()); } guardado = W * 10000 + alto; }
    lona.setBounds (0, 0, W, alto); auto pon = [this] (juce::Component& c, int x, int y, int w, int h) { lona.addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    pon (todo, 646, 20, 134, 32); pon (busca, 790, 20, 140, 32); pon (elige_, 700, 20, 104, 32); for (auto* q : { &todos, &limpia, &baja, &borra }) { lona.addChildComponent (*q); q->setSize (100, 28); } borra.lleno = true; pon (tema, 940, 20, 32, 32); pon (pestanas, 176, 19, 500, 34); pestanas.onCambia = [this] { vista.setViewPosition (0, 0); acomodar(); }; pon (vista, 28, 72, W - 28, 370); vista.setViewedComponent (&rejilla, false); vista.setScrollBarsShown (true, false); vista.setScrollBarThickness (8); vista.getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xff9aa3a8)); pon (carpeta, 838, 448, 134, 28); lona.addChildComponent (inicio); inicio.setBounds (648, 448, 180, 28); lona.addChildComponent (hub); hub.setBounds (648, 448, 180, 28); hub.lleno = true; todo.setVisible (false); lona.addChildComponent (pop); pop.setBounds (0, 0, W, alto);
    busca.onClick = [this] { buscar(); }; todo.onClick = [this] { std::vector<String> l; const bool nuevas = todo.text.startsWith ("Actualizar"); for (auto& t : tarjetas) if (! t->ficha.retirado && (nuevas ? t->estado.hayNueva : ! t->estado.instalado)) l.push_back (t->ficha.id); instalar (l); }; tema.onClick = [this] { ponerTema (! th.light, true); }; inicio.onClick = [this] { instalarme(); }; hub.onClick = [this] { actualizarme(); };
    carpeta.onClick = [this] { if (trabajando()) return; elige = std::make_unique<juce::FileChooser> (U8 ("¿Dónde busca tu DAW los VST3?"), nucleo.carpetaVst3()); elige->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c) { if (c.getResult().isDirectory()) { nucleo.usarCarpeta (c.getResult()); refrescar(); } }); };
    elige_.onClick = [this] { if (! trabajando()) elegir (! eligiendo); }; todos.onClick = [this] { bool faltan = false; for (auto& t : tarjetas) faltan = faltan || (t->isVisible() && ! elegidas.count (t->ficha.id)); for (auto& t : tarjetas) if (t->isVisible()) { if (faltan) elegidas.insert (t->ficha.id); else elegidas.erase (t->ficha.id); } ponerBarra(); };
    borra.onClick = [this] { const auto l = marcadas (true); if (l.empty() || trabajando()) return; const auto n = (int) l.size(); auto* c = de (l.front()); pop.list ({ (float) borra.getRight() - 262, (float) borra.getY() - 148 }, { { n == 1 && c != nullptr ? U8 ("¿Borrar ") + c->ficha.titulo + "?" : U8 ("¿Borrar ") + String (n) + " plugins?", false }, { "Tus presets y proyectos se quedan", false }, { U8 ("Sí, borrar"), true }, { "Cancelar", true } }, [this, l] (int k) { if (k == 2) borrar (l); }, 262); };
    baja.onClick = [this] { std::vector<String> l; for (auto& t : tarjetas) if (elegidas.count (t->ficha.id) && ! t->ficha.retirado) l.push_back (t->ficha.id); if (l.empty() || trabajando()) return; elegir (false); instalar (l); }; limpia.onClick = [this] { limpiar(); };
    refrescar(); setSize (W, alto); listo = true; acomodar(); startTimerHz (30);
}
Panel::~Panel() { salir = true; if (trabajo) trabajo->stopThread (20000); setLookAndFeel (nullptr); }
void Panel::ponerTema (bool c, bool g) { th.apply (c, 0); repaint(); lona.repaint(); std::function<void (juce::Component&)> todos = [&] (juce::Component& x) { x.repaint(); for (auto* y : x.getChildren()) todos (*y); }; todos (lona); if (g) { ajustes.createDirectory(); ajustes.getChildFile ("apariencia.txt").replaceWithText (c ? "claro" : "oscuro"); } }
// Cada categoria es un bloque con su titulo. Los bloques se acomodan en renglones: uno que cabe en un renglon de arriba se sube, y el que no cabe entero se parte
void Panel::acomodar()
{
    juce::StringArray cats; for (auto& t : tarjetas) if (! t->ficha.retirado) cats.addIfNotAlreadyThere (t->ficha.categoria); juce::StringArray orden { "Instrumentos", "Voz", "Transformar", U8 ("Movimiento y espacio"), U8 ("Dinámica") }, l { "Todos" }; for (auto& o : orden) if (cats.contains (o)) l.add (o); for (auto& c : cats) l.addIfNotAlreadyThere (c); const int pw = pestanas.poner (l); pestanas.setVisible (l.size() > 2);
    const float ancho = (float) W - 62, hueco = 22, entre = 58; struct Pone { size_t i; RF r; juce::Point<float> m; }; std::vector<Pone> lugar; const auto elegida = pestanas.cual > 0 ? pestanas.nombres[pestanas.cual] : String(); const int retirados = (int) std::count_if (tarjetas.begin(), tarjetas.end(), [] (auto& t) { return t->ficha.retirado; });
    const auto arma = [&] (float e)                                                 // regresa el alto que ocupa todo a ese tamano
    {
        lugar.clear(); titulos.clear(); struct Fila { float x = 0, alto = 0; std::vector<Pone> p; std::vector<std::pair<String, float>> t; }; std::vector<Fila> filas; auto secciones = l; secciones.remove (0); if (retirados > 0) secciones.add ("*");
        for (auto& s : secciones)
        {
            if (elegida.isNotEmpty() && s != elegida) continue; std::vector<std::pair<size_t, juce::Point<float>>> q; float an = 0; for (size_t i = 0; i < tarjetas.size(); ++i) { const auto& f = tarjetas[i]->ficha; if (f.retirado != (s == "*") || (! f.retirado && f.categoria != s)) continue; const auto m = Tarjeta::tamano (f, e); q.push_back ({ i, m }); an += std::max ((float) Tarjeta::MINIMO, m.x) + hueco; } if (q.empty()) continue; std::stable_partition (q.begin(), q.end(), [this] (auto& z) { return tarjetas[z.first]->ficha.grande; }); an = std::max (an - hueco, 150.0f); Fila* f = nullptr; for (auto& z : filas) if (z.x + entre + an <= ancho) { f = &z; break; } if (f == nullptr) { filas.push_back ({}); f = &filas.back(); } float x = f->x > 0 ? f->x + entre : 0; f->t.push_back ({ s == "*" ? U8 ("Ya no es de la familia") : s, x });
            for (auto& [i, m] : q) { const float c = std::max ((float) Tarjeta::MINIMO, m.x); if (x > 0 && x + c > ancho + 1) { filas.push_back ({}); f = &filas.back(); x = 0; } f->p.push_back ({ i, { x, 0, c, 0 }, m }); f->alto = std::max (f->alto, m.y); x += c + hueco; f->x = x - hueco; }
        }
        float y = 2; for (auto& f : filas) { if (! f.t.empty()) { for (auto& [t, x] : f.t) titulos.push_back ({ t, { x, y, 400, 24 } }); y += 36; } for (auto& p : f.p) lugar.push_back ({ p.i, { p.r.getX(), y, p.r.getWidth(), f.alto + (float) Tarjeta::PIE }, p.m }); y += f.alto + (float) Tarjeta::PIE + 24; } return y;
    };
    lona.setSize (W, alto); pop.setSize (W, alto); int derecha = W - 28; todo.setSize (juce::roundToInt (fonts.at (1, 13).getStringWidthFloat (todo.text)) + 30, 32); for (auto* q : std::initializer_list<juce::Component*> { &tema, &busca, &elige_, &todo }) { if (q == &todo && ! todo.isVisible()) continue; q->setTopLeftPosition (derecha - q->getWidth(), 20); derecha -= q->getWidth() + 10; } const bool juntas = 172 + pw + 14 <= derecha; const int arriba = juntas || ! pestanas.isVisible() ? 76 : 112; pestanas.setBounds (juntas ? 172 : 28, juntas ? 19 : 64, pw, 34);
    const float cabe = (float) (alto - arriba - 46); float e = elegida.isNotEmpty() ? 1.75f : 1.0f; const float menor = elegida.isNotEmpty() ? 1.2f : 0.84f; while (arma (e) > cabe && e > menor) e -= 0.02f; const float todoAlto = arma (e); for (auto& t : tarjetas) t->setVisible (false); for (auto& p : lugar) { auto& t = *tarjetas[p.i]; t.setBounds (p.r.toNearestInt()); t.medir (p.m); t.setVisible (true); }
    rejilla.setSize (W - 56, std::max (1, juce::roundToInt (todoAlto))); rejilla.repaint(); vista.setScrollBarsShown (todoAlto > cabe, false); vista.setBounds (28, arriba, W - 28, alto - arriba - 46); carpeta.setTopLeftPosition (W - 28 - carpeta.getWidth(), alto - 38); for (auto* q : { &inicio, &hub }) q->setTopLeftPosition (carpeta.getX() - 10 - q->getWidth(), alto - 38); ponerBarra(); lona.repaint();
}
void Panel::resized() { if (! listo || getWidth() < 100) return; W = getWidth(); alto = getHeight(); cambioTamano = ahora(); acomodar(); }
void Panel::paint (juce::Graphics& g) { g.fillAll (th.body2); }
void Panel::pintar (juce::Graphics& g)
{
    g.setGradientFill ({ th.body1, 0, 0, th.body2, 0, (float) alto, false }); g.fillAll(); firmament::pon (g, 28, 36.0f, 22, th.acc); put (g, fonts.at (1, 19, -0.008f), th.fg, "Firmament", { 57, 20, 200, 32 }, J::centredLeft); if (encima) { g.setColour (th.acc.withAlpha (0.12f)); g.fillAll(); } put (g, fonts.at (encima ? 1 : 0, 12.6f), encima ? th.acc : th.dim, encima ? U8 ("Suéltalo aquí para agregarlo") : eligiendo ? (elegidas.empty() ? U8 ("Pica los que quieras") : String ((int) elegidas.size()) + (elegidas.size() == 1 ? " elegido" : " elegidos")) : aviso.isNotEmpty() ? aviso : "VST3 en " + corta (nucleo.carpetaVst3().getFullPathName(), 56), { 28, (float) alto - 38, (float) (eligiendo ? limpia.isVisible() ? limpia.getX() : todos.getX() : hub.isVisible() ? hub.getX() : inicio.isVisible() ? inicio.getX() : carpeta.getX()) - 38, 28 }, J::centredLeft);
    if (tarjetas.empty()) { put (g, fonts.at (2, 17), th.fg, buscando ? U8 ("Buscando tus plugins…") : U8 ("Aún no hay plugins"), { 0, (float) alto * 0.42f, (float) W, 26 }); if (! buscando) put (g, fonts.at (0, 13.6f), th.dim, U8 ("Descarga un paquete o arrástralo a esta ventana"), { 0, (float) alto * 0.42f + 28, (float) W, 22 }); }
}
Tarjeta* Panel::de (const String& id) { for (auto& t : tarjetas) if (t->ficha.id == id) return t.get(); return nullptr; }
void Panel::refrescar()
{
    auto c = nucleo.catalogo(); for (auto& f : c.retirados) c.plugins.push_back (f); c.plugins.erase (std::remove_if (c.plugins.begin(), c.plugins.end(), [this] (const Ficha& f) { return f.retirado && ! nucleo.estado (f).instalado; }), c.plugins.end()); bool cambio = tarjetas.size() != c.plugins.size(); for (size_t i = 0; ! cambio && i < tarjetas.size(); ++i) cambio = tarjetas[i]->ficha.id != c.plugins[i].id; if (cambio) { tarjetas.clear(); for (auto& f : c.plugins) { tarjetas.push_back (std::make_unique<Tarjeta> (fonts, f)); const int i = (int) tarjetas.size() - 1; auto& t = *tarjetas.back(); rejilla.addAndMakeVisible (t); t.onBoton = [this, &t] { if (t.ficha.retirado) { auto* n = &nucleo; const auto f = t.ficha; accion (f.id, "Quitando", [n, f] { return n->quitar (f); }, "Desinstalado"); return; } if (! t.estado.instalado || t.estado.hayNueva) instalar ({ t.ficha.id }); }; t.onMas = [this, i] { menu (i); }; t.onElige = [this, id = f.id] { picar (id); }; } }
    int nuevas = 0, faltan = 0; for (size_t i = 0; i < tarjetas.size(); ++i) { const auto e = nucleo.estado (c.plugins[i]); nuevas += e.hayNueva && ! c.plugins[i].retirado; faltan += ! e.instalado && ! c.plugins[i].retirado; tarjetas[i]->poner (c.plugins[i], e, nucleo); } todo.set (todo.text, String (nuevas > 0 ? "Actualizar todo" : "Instalar todo")); todo.setVisible (! eligiendo && (nuevas > 1 || (nuevas == 0 && faltan > 1))); hub.setVisible (c.hubVersion.isNotEmpty() && compararVersion (c.hubVersion, FIRMAMENT_VERSION) > 0); inicio.setVisible (! hub.isVisible() && ! yaInstalada() && ! casa().existsAsFile()); acomodar(); lona.repaint();
}
void Panel::lanzar (std::function<void()> f) { if (trabajo) trabajo->waitForThreadToExit (100); trabajo = std::make_unique<Trabajo> (std::move (f)); trabajo->startThread(); }
void Panel::buscar()
{
    if (trabajando()) return; buscando = true; busca.set (busca.text, U8 ("Buscando…")); aviso = {}; lona.repaint(); juce::Component::SafePointer<Panel> yo (this);
    juce::StringArray antes; for (auto& f : nucleo.catalogo().plugins) antes.add (f.id);
    lanzar ([this, yo, antes] { nucleo.repasar(); juce::MessageManager::callAsync ([yo] { if (yo != nullptr && yo->buscando) yo->refrescar(); }); const auto r = nucleo.buscar(); juce::MessageManager::callAsync ([yo, r, antes] { if (yo == nullptr) return; yo->buscando = false; yo->busca.set (yo->busca.text, String ("Buscar novedades")); if (r == Res::bien) { yo->refrescar(); int n = 0, i = 0; for (auto& t : yo->tarjetas) { n += t->estado.hayNueva && ! t->ficha.retirado; i += ! t->estado.instalado; } juce::StringArray recien; for (auto& t : yo->tarjetas) if (! antes.isEmpty() && ! antes.contains (t->ficha.id)) recien.add (t->ficha.titulo); yo->aviso = ! recien.isEmpty() ? (recien.size() == 1 ? "Plugin nuevo: " : "Plugins nuevos: ") + recien.joinIntoString (", ") : n ? String (n) + (n == 1 ? U8 (" actualización lista") : " actualizaciones listas") : i ? String() : U8 ("Todo al día"); if (! yo->nucleo.servidor && yo->aviso.isEmpty()) yo->aviso = U8 ("El catálogo en línea no responde. Puedes usar paquetes."); } else yo->aviso = (r == Res::sinInternet ? U8 ("El catálogo en línea no responde. Puedes usar paquetes.") : explicar (r)); yo->lona.repaint(); }); });
}
void Panel::instalar (std::vector<String> ids)
{
    if (trabajando() || ids.empty()) return; std::vector<Ficha> l; for (auto& id : ids) if (auto* t = de (id)) { l.push_back (t->ficha); t->ocupar (0, t->estado.instalado ? "Actualizando" : "Descargando"); } aviso = {}; lona.repaint(); juce::Component::SafePointer<Panel> yo (this);
    lanzar ([this, yo, l] { std::map<String, Res> cada; nucleo.instalar (l, [this] (const String& id, float x) { const juce::ScopedLock k (candado); avances[id] = { x, x > 1 ? "Instalando" : "Descargando" }; return ! salir; }, cada);
        juce::MessageManager::callAsync ([yo, cada] { if (yo == nullptr) return; { const juce::ScopedLock k (yo->candado); yo->avances.clear(); } yo->refrescar(); bool bien = false; for (auto& [id, r] : cada) if (auto* t = yo->de (id)) { t->libre(); if (r != Res::bien) t->decir (explicar (r), true); else { bien = true; t->decir ("Listo", false); } } yo->aviso = bien ? U8 ("Vuelve a buscar plugins en tu DAW para que aparezcan") : String(); yo->lona.repaint(); }); });
}
//==== elegir y borrar =========================================================
std::vector<String> Panel::marcadas (bool puestos) const { std::vector<String> l; for (auto& t : tarjetas) if (elegidas.count (t->ficha.id) && (! puestos || t->estado.instalado)) l.push_back (t->ficha.id); return l; }
void Panel::elegir (bool si) { eligiendo = si; elegidas.clear(); aviso = {}; sobra = si ? nucleo.sobras().peso : 0; elige_.set (elige_.text, String (si ? "Listo" : "Seleccionar")); elige_.set (elige_.on, si); refrescar(); }
void Panel::picar (const String& id) { if (! eligiendo || trabajando()) return; if (! elegidas.erase (id)) elegidas.insert (id); ponerBarra(); }
void Panel::ponerBarra()                                                            // abajo, lo que se puede hacer con lo elegido
{
    for (auto& t : tarjetas) t->elegible (eligiendo, elegidas.count (t->ficha.id) > 0); carpeta.setVisible (! eligiendo); if (eligiendo) { inicio.setVisible (false); hub.setVisible (false); }
    const int puestos = (int) marcadas (true).size(); int bajan = 0; bool faltan = false; for (auto& t : tarjetas) { bajan += elegidas.count (t->ficha.id) && ! t->ficha.retirado; faltan = faltan || (t->isVisible() && ! elegidas.count (t->ficha.id)); } borra.set (borra.text, "Borrar " + String (puestos)); baja.set (baja.text, "Descargar " + String (bajan)); todos.set (todos.text, String (faltan ? "Todos" : "Ninguno")); limpia.set (limpia.text, "Limpiar copias viejas (" + String (std::max ((juce::int64) 1, sobra / 1000000)) + " MB)");
    int x = W - 28; const auto pon = [&] (Btn& b, bool si) { b.setVisible (eligiendo && si); if (! eligiendo || ! si) return; const int w = juce::roundToInt (fonts.at (1, 13).getStringWidthFloat (b.text)) + 30; b.setBounds (x - w, alto - 38, w, 28); x -= w + 10; }; pon (borra, puestos > 0); pon (baja, bajan > 0); pon (todos, true); pon (limpia, sobra > 100000 && x > 520); lona.repaint();
}
void Panel::borrar (std::vector<String> ids)
{
    if (trabajando() || ids.empty()) return; elegir (false); std::vector<Ficha> l; for (auto& id : ids) if (auto* t = de (id)) { l.push_back (t->ficha); t->ocupar (2, "Borrando"); } lona.repaint(); juce::Component::SafePointer<Panel> yo (this);
    lanzar ([this, yo, l] { std::map<String, Res> cada; nucleo.quitarVarios (l, cada); juce::MessageManager::callAsync ([yo, cada] { if (yo == nullptr) return; int n = 0; String mal; for (auto& [id, r] : cada) { if (r == Res::bien) ++n; if (auto* t = yo->de (id)) { t->libre(); if (r != Res::bien) { t->decir (explicar (r), true); mal = explicar (r); } } } yo->refrescar(); for (auto& [id, r] : cada) if (r != Res::bien) if (auto* t = yo->de (id)) t->decir (explicar (r), true); yo->aviso = mal.isNotEmpty() ? (n > 0 ? U8 ("Borré ") + String (n) + ". " : String()) + mal : n == 1 ? U8 ("Borré 1 plugin") : U8 ("Borré ") + String (n) + " plugins"; yo->lona.repaint(); }); });
}
void Panel::limpiar()                                                               // copias repetidas y versiones guardadas
{
    if (trabajando()) return; const auto s = nucleo.sobras(); pop.list ({ (float) limpia.getX(), (float) limpia.getY() - 148 }, { { s.copias.empty() ? U8 ("¿Borrar las versiones guardadas?") : U8 ("¿Borrar ") + String ((int) s.copias.size()) + (s.copias.size() == 1 ? " copia repetida?" : " copias repetidas?"), false }, { U8 ("Lo que usa tu DAW no se toca"), false }, { U8 ("Sí, limpiar"), true }, { "Cancelar", true } }, [this] (int k)
    {
        if (k != 2) return; elegir (false); aviso = "Limpiando"; lona.repaint(); juce::Component::SafePointer<Panel> yo (this); lanzar ([this, yo] { const auto r = nucleo.limpiar(); juce::MessageManager::callAsync ([yo, r] { if (yo == nullptr) return; yo->refrescar(); yo->aviso = r == Res::bien ? U8 ("Listo, solo queda lo que usas") : explicar (r); yo->lona.repaint(); }); });
    }, 262);
}
void Panel::accion (const String& id, String que, std::function<Res()> f, String fin)
{
    if (trabajando()) return; if (auto* t = de (id)) t->ocupar (2, que); juce::Component::SafePointer<Panel> yo (this); lanzar ([yo, id, f, fin] { const auto r = f(); juce::MessageManager::callAsync ([yo, id, r, fin] { if (yo == nullptr) return; yo->refrescar(); if (auto* t = yo->de (id)) { t->libre(); t->decir (r == Res::bien ? fin : explicar (r), r != Res::bien); } }); });
}
void Panel::abrir (const Ficha& f) { auto* n = &nucleo; accion (f.id, "Abriendo", [n, f] { File p; const auto r = n->abrir (f, nullptr, p); return r == Res::bien ? (p.startAsProcess() ? Res::bien : Res::error) : r; }, "Abierto en su propia ventana"); }
void Panel::menu (int i)
{
    if (trabajando()) return; auto& t = *tarjetas[(size_t) i]; const auto f = t.ficha; const auto e = t.estado; auto* n = &nucleo; const auto o = lona.getLocalPoint (&t.mas, juce::Point<int> (0, 32)).toFloat(); const auto v = e.anterior.isNotEmpty() ? U8 ("Regresar a la ") + e.anterior : U8 ("Regresar a la anterior");
    std::vector<std::pair<String, bool>> l; std::vector<int> cual; const auto pon = [&] (const String& q, int k) { l.push_back ({ q, true }); cual.push_back (k); }; if (e.version.isNotEmpty()) { l.push_back ({ U8 ("Versión ") + e.version, false }); cual.push_back (-1); } if (e.programa) pon ("Abrir", 0); if (e.tieneAnterior) pon (v, 1); pon ("Instalar de nuevo", 2); pon ("Mostrar en la carpeta", 3); pon ("Desinstalar", 4);
    pop.list ({ o.x - 150, o.y }, l, [this, f, e, n, cual] (int i2) { const int k = cual[(size_t) i2]; if (k == 0) abrir (f); if (k == 1) accion (f.id, "Regresando", [n, f] { return n->regresar (f); }, "Listo, es la anterior"); if (k == 2) instalar ({ f.id }); if (k == 3) e.lugar.revealToUser(); if (k == 4) accion (f.id, "Quitando", [n, f] { return n->quitar (f); }, "Desinstalado"); }, 184);
}
void Panel::avisar (const juce::StringArray& antes)
{
    refrescar(); juce::StringArray nuevos, mejores; for (auto& t : tarjetas) if (! antes.contains (t->ficha.id + t->ficha.version)) (t->estado.instalado ? mejores : nuevos).add (t->ficha.titulo + " " + t->ficha.version); aviso = ! mejores.isEmpty() ? U8 ("Llegó actualización: ") + mejores.joinIntoString (", ") : ! nuevos.isEmpty() ? U8 ("Llegó: ") + nuevos.joinIntoString (", ") : hub.isVisible() ? U8 ("Llegó un Firmament nuevo") : aviso; lona.repaint();
}
void Panel::revisarDescargas (bool obligado)                                       // si cambio la carpeta de Descargas, busca paquetes nuevos sin estorbar
{
    if (trabajando()) return; const auto d = Nucleo::descargasDelUsuario(); const auto m = d.getLastModificationTime().toMilliseconds(); if (! obligado && m == marcaDescargas) return; marcaDescargas = m; const auto antes = ids(); juce::Component::SafePointer<Panel> yo (this); lanzar ([this, yo, d, antes] { const int n = nucleo.mirarPaquetes (d); if (n > 0) juce::MessageManager::callAsync ([yo, antes, n] { if (yo != nullptr) yo->avisar (antes); if (yo != nullptr && n > 0) yo->siCambioFuente(); }); });
}
void Panel::siCambioFuente() { if (nucleo.fuente() == fuenteVista) return; fuenteVista = nucleo.fuente(); buscar(); }
void Panel::filesDropped (const juce::StringArray& l, int, int)
{
    encima = false; if (trabajando()) return; const auto antes = ids(); juce::Component::SafePointer<Panel> yo (this); lanzar ([this, yo, l, antes] { int n = 0; for (auto& f : l) if (f.endsWithIgnoreCase (".zip")) n += nucleo.agregarPaquete (File (f)); juce::MessageManager::callAsync ([yo, antes, n] { if (yo == nullptr) return; if (n > 0) { yo->avisar (antes); yo->siCambioFuente(); } else { yo->aviso = U8 ("Ese zip ya estaba o no es un paquete de Firmament"); yo->lona.repaint(); } }); });
}
void Panel::timerCallback()
{
    const double t = ahora(); if (cambioTamano > 0 && t - cambioTamano > 1) { cambioTamano = 0; auto* w = dynamic_cast<juce::DocumentWindow*> (getTopLevelComponent()); if (w != nullptr && ! w->isFullScreen() && ! w->isMinimised() && W * 10000 + alto != guardado) { guardado = W * 10000 + alto; ajustes.createDirectory(); ajustes.getChildFile ("ventana.txt").replaceWithText (String (W) + " " + String (alto)); } } if (t > proximaRevision) { proximaRevision = t + 3; if (isShowing()) revisarDescargas(); } for (auto& c : tarjetas) c->latir (t); const juce::ScopedLock k (candado); for (auto& [id, a] : avances) if (auto* c = de (id)) if (c->ocupada()) c->ocupar (a.first, a.second);
}

//==== el propio hub ===========================================================
File Panel::casa()
{
   #if JUCE_WINDOWS
    return File::getSpecialLocation (File::windowsLocalAppData).getChildFile ("Programs\\Firmament\\Firmament.exe");
   #else
    return File::getSpecialLocation (File::currentExecutableFile);
   #endif
}
bool Panel::yaInstalada() { return File::getSpecialLocation (File::currentExecutableFile) == casa(); }
#if JUCE_WINDOWS                                                                   // antes esta aplicacion se llamaba Estacion
static File atajoViejo() { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Microsoft\\Windows\\Start Menu\\Programs").getChildFile (U8 ("Estación.lnk")); }
bool Panel::veniaDeEstacion() { return atajoViejo().existsAsFile(); }
void Panel::quitarEstacion() { atajoViejo().deleteFile(); File::getSpecialLocation (File::windowsLocalAppData).getChildFile ("Programs\\Estacion").deleteRecursively(); }
#else
bool Panel::veniaDeEstacion() { return false; }
void Panel::quitarEstacion() {}
#endif
void Panel::instalarme()
{
   #if JUCE_WINDOWS
    const auto yo = File::getSpecialLocation (File::currentExecutableFile), c = casa(); c.getParentDirectory().createDirectory(); c.deleteFile(); const bool ok = yo.copyFileTo (c); const auto menu = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Microsoft\\Windows\\Start Menu\\Programs"); menu.createDirectory(); const bool l = ok && c.createShortcut (U8 ("Tus plugins, siempre al día"), menu.getChildFile ("Firmament.lnk")); if (l) quitarEstacion(); aviso = l ? U8 ("Listo. Búscalo como Firmament en el menú Inicio") : U8 ("No pude copiarlo al menú Inicio"); if (l) inicio.setVisible (false); lona.repaint();
   #endif
}
void Panel::actualizarme()
{
    if (trabajando()) return; const auto c = nucleo.catalogo(); hub.set (hub.text, U8 ("Descargando…")); juce::Component::SafePointer<Panel> yo (this);
    lanzar ([this, yo, c] { const auto exe = File::getSpecialLocation (File::currentExecutableFile), nuevo = nucleo.carpetaDatos().getChildFile ("Descargas/Firmament.exe"), viejo = exe.getSiblingFile ("Firmament.viejo"); nuevo.getParentDirectory().createDirectory(); auto r = c.hubPaquete.existsAsFile() ? (nuevo.deleteFile(), c.hubPaquete.copyFileTo (nuevo) ? Res::bien : Res::error) : nucleo.descargar (c.hubArchivo, c.hubSha, c.hubPeso, nuevo, nullptr); if (r == Res::bien) { viejo.deleteFile(); if (! exe.moveFileTo (viejo)) r = Res::sinPermiso; else if (! nuevo.copyFileTo (exe)) { viejo.moveFileTo (exe); r = Res::error; } }
        juce::MessageManager::callAsync ([yo, r, exe] { if (yo == nullptr) return; if (r == Res::bien) { exe.startAsProcess(); if (auto* a = juce::JUCEApplicationBase::getInstance()) a->systemRequestedQuit(); return; } yo->hub.set (yo->hub.text, String ("Actualizar Firmament")); yo->aviso = explicar (r); yo->lona.repaint(); }); });
}
