#include "Pantalla.h"
using PF = juce::Point<float>;
namespace galaxia
{
double (*relojPrueba)() = nullptr; double ahora() { return relojPrueba ? relojPrueba() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
static constexpr juce::uint32 kTinta = 0x16221e, kLuz = 0xecfff6; static constexpr float BAY[16] = { 0, 8/16.f, 2/16.f, 10/16.f, 12/16.f, 4/16.f, 14/16.f, 6/16.f, 3/16.f, 11/16.f, 1/16.f, 9/16.f, 15/16.f, 7/16.f, 13/16.f, 5/16.f };
static float rn (int i, int j) { juce::uint32 h = (juce::uint32) i * 374761393u + (juce::uint32) j * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) / 4294967296.0); }
static float vn (float x, float y) { const int i = (int) std::floor (x), j = (int) std::floor (y); const float u = x - i, v = y - j, a = u * u * (3 - 2 * u), b = v * v * (3 - 2 * v); return (rn (i, j) * (1 - a) + rn (i + 1, j) * a) * (1 - b) + (rn (i, j + 1) * (1 - a) + rn (i + 1, j + 1) * a) * b; }
static float fb (float x, float y) { return vn (x, y) * 0.53f + vn (x * 2.1f + 7, y * 2.1f) * 0.27f + vn (x * 4.3f, y * 4.3f + 3) * 0.20f; }
static double sua (double v) { v = std::clamp (v, 0.0, 1.0); return v * v * (3 - 2 * v); } static double frena (double v) { v = std::clamp (v, 0.0, 1.0); return 1 - std::pow (1 - v, 4); }

Pantalla::Pantalla (Biblioteca& b) : bib (b), meta ((size_t) (MW * MH)), ya ((size_t) (MW * MH)), hum ((size_t) (MW * MH))
{
    setOpaque (true); for (int j = 0; j < MH; ++j) for (int i = 0; i < MW; ++i) { const float u = i / (float) MW * 7.5f, v = j / (float) MH * 5.4f, q = fb (u, v), e = fb (u + 2.8f * q, v + 2.4f * fb (u + 9, v + 4)); hum[(size_t) (j * MW + i)] = std::pow (std::max (0.05f, (e - 0.28f) * 2.7f), 1.3f) * 0.86f + 0.2f; }
}
void Pantalla::resized() { C = getWidth() < 330 ? 2.0f : std::max (3.0f, getWidth() / 300.0f); W = (int) std::ceil (getWidth() / C); H = (int) std::ceil (getHeight() / C); im = {}; }
Pantalla::Ojo Pantalla::topa (Ojo v) { const double l = 0.5 / v.z; v.x = std::min (1 - l, std::max (l, v.x)); v.y = std::min (1 - l, std::max (l, v.y)); return v; }
PF Pantalla::donde (int i) const { const auto& s = *bib.todos[(size_t) i]; return { aX (s.x) * C, aY (s.y) * C }; }

void Pantalla::pon (std::vector<int> v, bool enc, bool filtro) { L = std::move (v); en.assign (bib.todos.size(), 0); for (int i : L) en[(size_t) i] = 1; nube(); hilos(); if (enc) encuadra (filtro); }
void Pantalla::encuadra (bool filtro)
{
    casa = {}; if (filtro && ! L.empty()) { std::vector<float> x, y; for (int i : L) { x.push_back (bib.todos[(size_t) i]->x); y.push_back (bib.todos[(size_t) i]->y); } std::sort (x.begin(), x.end()); std::sort (y.begin(), y.end()); auto q = [] (const std::vector<float>& k, double p) { return (double) k[(size_t) std::clamp ((int) std::lround (p * (double) (k.size() - 1)), 0, (int) k.size() - 1)]; }; const double a = q (x, 0.03), b = q (x, 0.97), c = q (y, 0.03), d = q (y, 0.97); casa = topa ({ (a + b) / 2, (c + d) / 2, std::min (3.4, std::max (1.0, 0.80 / std::max ({ b - a, d - c, 0.05 }))) }); } va = casa; inercia = {}; cursor();
}
void Pantalla::nube()                                                                // cuanto polvo hay en cada lugar
{
    std::vector<float> a ((size_t) (MW * MH)); for (int i : L) { const auto& s = *bib.todos[(size_t) i]; const float w = pasaC >= 0 ? (s.instr != pasaC ? 0.2f : 1.7f) : 1; a[(size_t) (std::clamp ((int) (s.y * MH), 0, MH - 1) * MW + std::clamp ((int) (s.x * MW), 0, MW - 1))] += w; }
    constexpr int R = 25; float g[R + 1]; for (int i = 0; i <= R; ++i) g[i] = std::exp (-i * i / 128.0f); std::vector<float> b ((size_t) (MW * MH));
    for (int j = 0; j < MH; ++j) { const float* q = a.data() + j * MW; bool hay = false; for (int i = 0; i < MW; ++i) hay |= q[i] != 0; if (! hay) continue; float* o = b.data() + j * MW; for (int i = 0; i < MW; ++i) if (const float w = q[i]; w != 0) for (int k = std::max (0, i - R); k <= std::min (MW - 1, i + R); ++k) o[k] += w * g[std::abs (k - i)]; }
    std::fill (meta.begin(), meta.end(), 0.0f); for (int j = 0; j < MH; ++j) for (int k = std::max (0, j - R); k <= std::min (MH - 1, j + R); ++k) { const float w = g[std::abs (k - j)]; const float* q = b.data() + k * MW; float* o = meta.data() + j * MW; for (int i = 0; i < MW; ++i) o[i] += w * q[i]; }
    double t = 0; int n = 0; for (int i : L) { const auto& s = *bib.todos[(size_t) i]; if (pasaC >= 0 && s.instr != pasaC) continue; t += meta[(size_t) (std::clamp ((int) (s.y * MH), 0, MH - 1) * MW + std::clamp ((int) (s.x * MW), 0, MW - 1))]; ++n; } const float k = (float) std::min (0.30, n ? 1.45 * (pasaC >= 0 ? 1.3 : 1) / (t / n) : 0.0); for (auto& q : meta) q *= k;          // siempre la misma luz, haya cien o veinte mil
}
void Pantalla::hilos() { hil.clear(); nace = 0; if (sel < 0) return; for (int i : bib.parecidos (sel, L, 7)) if (i != sel && hil.size() < 6) hil.push_back (i); }
void Pantalla::elige (int i, bool volar, bool estalla)
{
    if (nacio >= 0) nacio = std::min (nacio, ahora() - 99); sel = i; hilos(); if (i < 0) return; const auto& s = *bib.todos[(size_t) i]; if (volar && (va.z > casa.z * 1.12 || std::abs (aX (s.x) / W - 0.5f) > 0.5f || std::abs (aY (s.y) / H - 0.5f) > 0.5f)) { inercia = {}; va = topa ({ s.x, s.y, std::max (va.z, 1.0) }); }
    if (estalla) { auto& r = juce::Random::getSystemRandom(); for (int k = 0; k < 22; ++k) { const float a = r.nextFloat() * 6.28f, v = 8 + r.nextFloat() * 30; gr.push_back ({ aX (s.u), aY (s.v), std::cos (a) * v, std::sin (a) * v, 0, 0.4f + r.nextFloat() * 0.9f }); } }
}
void Pantalla::ilumina (int c) { if (c != pasaC) { pasaC = c; nube(); } }

//==== tocar la pantalla =============================================================
int Pantalla::cerca (PF p) const { const float x = p.x / C, y = p.y / C; float m = 200; int k = -1; for (int i : L) { const auto& s = *bib.todos[(size_t) i]; const float a = aX (s.u) - x, b = aY (s.v) - y, d = a * a + b * b; if (d < m) { m = d; k = i; } } return k; }
void Pantalla::cursor() { setMouseCursor (mueve && movio ? juce::MouseCursor::DraggingHandCursor : lejos() ? juce::MouseCursor::CrosshairCursor : mira >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::DraggingHandCursor); }
void Pantalla::mouseDown (const juce::MouseEvent& e) { if (enEntrada()) nacio = ahora() - 99; if (auto* p = getParentComponent()) p->grabKeyboardFocus(); const int k = cerca (e.position); if (e.mods.isPopupMenu()) { if (k >= 0 && onMenu) onMenu (k); return; } inercia = {}; m0 = mp = e.position; mt = ahora(); movio = false; if (! lejos()) { mueve = true; ojo0 = ojo; return; } baja = true; if (k >= 0 && onToca) onToca (k); }
void Pantalla::mouseDrag (const juce::MouseEvent& e)
{
    raton = { e.position.x / std::max (1, getWidth()) - 0.5f, e.position.y / std::max (1, getHeight()) - 0.5f }; if (mueve) { if (! movio && e.position.getDistanceFrom (m0) < 5) return; movio = true; mira = -1; const double w = getWidth(), h = getHeight(); va = topa ({ ojo0.x - (e.position.x - m0.x) / w / va.z, ojo0.y - (e.position.y - m0.y) / h / va.z, va.z }); ojo.x = va.x; ojo.y = va.y; const double s = std::max (0.008, ahora() - mt); inercia = { inercia.x * 0.5 - 0.5 * (e.position.x - mp.x) / w / va.z / s, inercia.y * 0.5 - 0.5 * (e.position.y - mp.y) / h / va.z / s }; mt = ahora(); mp = e.position; cursor(); return; }
    if (baja) if (const int k = cerca (e.position); k >= 0 && k != sel && onToca) { mira = k; onToca (k); }
}
void Pantalla::mouseUp (const juce::MouseEvent& e) { const bool m = mueve; mueve = false; baja = false; if (m) { if (! movio) { if (const int k = cerca (e.position); k >= 0 && onToca) onToca (k); } else if (ahora() - mt > 0.09) inercia = {}; } cursor(); }
void Pantalla::mouseMove (const juce::MouseEvent& e) { raton = { e.position.x / std::max (1, getWidth()) - 0.5f, e.position.y / std::max (1, getHeight()) - 0.5f }; const int k = cerca (e.position); if (k != mira) { mira = k; if (onMira) onMira (k); } cursor(); }
void Pantalla::mouseExit (const juce::MouseEvent&) { if (mira >= 0) { mira = -1; if (onMira) onMira (-1); } }
void Pantalla::mouseDoubleClick (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return; if (va.z > casa.z * 1.12) va = casa; else if (sel >= 0) { const auto& s = *bib.todos[(size_t) sel]; va = topa ({ s.x, s.y, std::max (4.5, casa.z * 1.8) }); } baja = mueve = false; cursor(); }
void Pantalla::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (w.deltaY == 0) return; const double u = e.position.x / getWidth() - 0.5, v = e.position.y / getHeight() - 0.5, z = std::min (12.0, std::max (1.0, va.z * std::exp2 (std::clamp ((double) w.deltaY * 1.3, -0.5, 0.5)))); inercia = {}; va = topa ({ va.x + u / va.z - u / z, va.y + v / va.z - v / z, z }); cursor(); }

//==== pintar =======================================================================
void Pantalla::caja (float x0, float y0, float x1, float y1, float a)
{
    if (a <= 0.004f) return; const int w = bd->width, h = bd->height; const int i0 = std::max (0, (int) std::floor (x0)), i1 = std::min (w - 1, (int) std::ceil (x1) - 1), j0 = std::max (0, (int) std::floor (y0)), j1 = std::min (h - 1, (int) std::ceil (y1) - 1); const int R = (tinta >> 16) & 255, G = (tinta >> 8) & 255, B = tinta & 255; a = std::min (1.0f, a);
    for (int j = j0; j <= j1; ++j) { const float cy = std::min (y1, j + 1.0f) - std::max (y0, (float) j); auto* p = reinterpret_cast<juce::uint32*> (bd->getLinePointer (j)) + i0; for (int i = i0; i <= i1; ++i, ++p) { const float cx = std::min (x1, i + 1.0f) - std::max (x0, (float) i); const int k = (int) (a * cx * cy * 256 + 0.5f); if (k <= 0) continue; const juce::uint32 q = *p; const int r = (q >> 16) & 255, g = (q >> 8) & 255, b = q & 255; *p = 0xff000000u | ((juce::uint32) (r + (((R - r) * k) >> 8)) << 16) | ((juce::uint32) (g + (((G - g) * k) >> 8)) << 8) | (juce::uint32) (b + (((B - b) * k) >> 8)); } }
}
void Pantalla::cu (float x, float y, float z, float a) { const float c = C * esc, l = z * c, X = x * c + (c - l) / 2, Y = y * c + (c - l) / 2; caja (X, Y, X + l, Y + l, a); }          // z: cuanto del cuadrito llena
void Pantalla::destello (float x, float y, float l, bool luz)
{
    x = std::trunc (x); y = std::trunc (y); tinta = kTinta; static const int d4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }, dx[4][2] = { { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } };
    for (int q = 1; q <= l + 1; ++q) { const float z = std::max (0.35f, 1.25f - q / (l + 1) * 0.95f), a = 1 - 0.55f * q / (l + 1); for (auto& d : d4) cu (x + d[0] * q, y + d[1] * q, z, a); if (q <= l * 0.34f) for (auto& d : dx) cu (x + d[0] * q, y + d[1] * q, 0.7f, 0.8f); }
    for (auto& d : d4) cu (x + d[0], y + d[1], 1.02f, 1); if (luz) for (auto& d : dx) cu (x + d[0], y + d[1], 1.02f, 1); cu (x, y, 1.02f, 1); if (luz) { tinta = kLuz; cu (x, y, 1.5f, 1); } tinta = kTinta;
}
void Pantalla::cuadro (float nivel, bool s) { enNivel = std::max (enNivel, nivel); suena = s; repaint(); }
void Pantalla::paint (juce::Graphics& g)
{
    const float e = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int w = std::max (1, juce::roundToInt (getWidth() * e)), h = std::max (1, juce::roundToInt (getHeight() * e)); esc = e;
    if (im.getWidth() != w || im.getHeight() != h) { im = juce::Image (juce::Image::RGB, 1, 1, false); im = juce::Image (juce::Image::ARGB, w, h, false, juce::SoftwareImageType()); fondo.resize ((size_t) (w * h)); const double dx = w * 0.4, dy = h, q = dx * dx + dy * dy; for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { const double t = std::clamp ((i * dx + j * dy) / q, 0.0, 1.0) + (BAY[(j & 3) * 4 + (i & 3)] - 0.5) * 0.012; auto m = [t] (int a, int b) { return (juce::uint32) std::clamp ((int) std::lround (a + (b - a) * t), 0, 255); }; fondo[(size_t) (j * w + i)] = 0xff000000u | (m (0xb9, 0xa3) << 16) | (m (0xdf, 0xcc) << 8) | m (0xcd, 0xb8); } }
    { juce::Image::BitmapData b (im, juce::Image::BitmapData::readWrite); bd = &b; for (int j = 0; j < h; ++j) std::memcpy (b.getLinePointer (j), fondo.data() + (size_t) (j * w), (size_t) w * 4); pinta(); bd = nullptr; } g.setOpacity (1); g.drawImageTransformed (im, juce::AffineTransform::scale ((float) getWidth() / w, (float) getHeight() / h));
}
void Pantalla::pinta()
{
    const double t = ahora(), dt = std::clamp (t - antes, 0.0, 0.1); antes = t; if (nacio < 0) nacio = t; const double ti = (t - nacio) * 0.72; const bool I = ti < 3.6; const float cx = W / 2.0f, cy = H / 2.0f, T0 = (float) std::fmod (t, 100000.0), fdt = (float) dt; const double su = 1 - std::exp (-dt * 5); nace = std::min (1.0f, nace + fdt * 2.6f);
    if (! mueve && std::hypot (inercia.x, inercia.y) > 0.004) { va = topa ({ va.x + inercia.x * dt, va.y + inercia.y * dt, va.z }); inercia *= std::exp (-dt * 4.5); }
    if (I) ojo = { 0.5, 0.5, 1 + 1.5 * (1 - frena ((ti - 0.9) / 2.5)) }; else { ojo.x += (va.x - ojo.x) * su; ojo.y += (va.y - ojo.y) * su; ojo.z += (va.z - ojo.z) * su; } for (size_t n = 0; n < ya.size(); ++n) ya[n] += (meta[n] - ya[n]) * std::min (1.0f, fdt * 6.5f);
    float p = std::min (1.0f, enNivel * 1.2f); enNivel = 0; if (! suena) p = 0; niv += (p - niv) * (p > niv ? 0.65f : 0.16f); golpe = std::max (0.0f, p - previo * 1.05f - 0.05f); previo += (p - previo) * 0.4f; if (golpe > 0.10f && (ondas.empty() || ondas.back().e > 0.11f)) ondas.push_back ({ 0, std::min (1.0f, golpe * 2.2f) }); for (auto& o : ondas) o.e += fdt; ondas.erase (std::remove_if (ondas.begin(), ondas.end(), [] (auto& o) { return o.e >= 1.1f; }), ondas.end());
    { const float k = 1 - std::exp (-fdt * 6), ka = 1 - std::exp (-fdt * 9); for (size_t i = 0; i < bib.todos.size(); ++i) { auto& s = *bib.todos[i]; const float q = std::min (1.0f, k * (0.65f + 0.7f * (s.semilla % 97) / 97.0f)); s.u += (s.x - s.u) * q; s.v += (s.y - s.v) * q; s.al += ((i < en.size() && en[i] ? 1.0f : 0.0f) - s.al) * ka; } }
    const bool hayS = sel >= 0 && sel < (int) bib.todos.size(); const float sx = hayS ? aX (bib.todos[(size_t) sel]->u) : cx, sy = hayS ? aY (bib.todos[(size_t) sel]->v) : cy, A = (2 + niv * 9) * (suena || niv > 0.02f ? 1.0f : 0.25f) * (hayS ? 1 : 0), RA = 15 + niv * 16; const bool ond = ! ondas.empty();
    auto empuja = [&] (float x, float y, float& ex, float& ey) { const float dx = x - sx, dy = y - sy, d2 = dx * dx + dy * dy; ex = ey = 0; if (! ond && d2 > RA * RA * 7) return 0.0f; const float d = std::sqrt (d2) + 0.001f; float f = A * std::exp (-d2 / (RA * RA)); for (auto& o : ondas) { const float c = d - o.e * 105, w = 13 + o.e * 18, q = c * c / (w * w); if (q < 7) f += o.f * 9 * (1 - o.e / 1.1f) * std::exp (-q); } ex = dx / d * f; ey = dy / d * f; return f; };
    tinta = kTinta; for (int c = 0; c < 3; ++c) { const float pr = 0.25f + c * 0.22f; for (int i = 0; i < 46; ++i) { auto v1 = [] (double q) { return (float) (q - std::floor (q)); }; const float x = v1 (rn (i, c * 7 + 5) - (ojo.x - 0.5) * pr * ojo.z - raton.x * 0.012 * (c + 1)) * W, y = v1 (rn (i, c * 7 + 9) - (ojo.y - 0.5) * pr * ojo.z - raton.y * 0.012 * (c + 1)) * H, s = std::sin (T0 * (0.4f + rn (i, 2)) + i); cu (std::trunc (x), std::trunc (y), 0.45f + c * 0.17f, 0.12f + 0.3f * s * s); } }          // polvo lejano, en tres planos
    // las nubes
    { const double ix = MW / (double) W / ojo.z, iy = MH / (double) H / ojo.z, ox = (ojo.x - 0.5 / ojo.z) * MW, oy = (ojo.y - 0.5 / ojo.z) * MH; const float fu = (float) std::pow (ojo.z, -0.3), fi = (float) std::min (0.72, std::max (0.0, (ojo.z - 1.3) * 0.4)), px = raton.x * 5 + T0 * 1.1f, py = raton.y * 4; auto esp = [] (float v, float m) { v = std::fmod (std::abs (v), 2 * m); return v > m ? 2 * m - v : v; }; auto lee = [] (const std::vector<float>& T, float x, float y) { if (x < 0 || y < 0 || x >= MW - 1 || y >= MH - 1) return 0.0f; const int i = (int) x, j = (int) y; const float u = x - i, v = y - j; const float* q = T.data() + j * MW + i; return (q[0] * (1 - u) + q[1] * u) * (1 - v) + (q[MW] * (1 - u) + q[MW + 1] * u) * v; };
      std::vector<float> on ((size_t) MH); for (int j = 0; j < MH; ++j) on[(size_t) j] = 3 * std::sin (T0 * 0.4f + j * 0.05f);
      for (int j = 0; j < H; ++j) for (int i = 0; i < W; ++i)
      {
          float ex, ey; const float f = empuja ((float) i, (float) j, ex, ey), x = (float) (ox + (i + 0.5 - ex) * ix), y = (float) (oy + (j + 0.5 - ey) * iy), d2 = (i - sx) * (i - sx) + (j - sy) * (j - sy), de = lee (ya, x, y) * (hayS && ! I && d2 < 500 ? 1 - 0.78f * std::exp (-d2 / 70) : 1); if (de < 0.012f) continue; float ap = 1; if (I) { const float dy = (j - cy) * 1.2f, d = std::sqrt ((i - cx) * (i - cx) + dy * dy); ap = (float) sua ((frena ((ti - 1) / 2.6) * W * 0.98 - d + (lee (hum, std::fmod (i * 2.3f + 40, (float) MW - 2), std::fmod (j * 2.3f + 20, (float) MH - 2)) - 0.5f) * 30) / 62); if (ap <= 0.01f) continue; }
          float h = lee (hum, esp (x + px, MW - 2), std::clamp (y + py + on[(size_t) ((int) x % MH)], 0.0f, (float) MH - 2)); if (fi > 0) h *= 1 - fi * 0.75f + fi * 2.1f * lee (hum, esp (x * 4.7f + y * 1.3f + 31, MW - 2), esp (y * 4.7f + x * 0.9f + 17, MH - 2)); float q = (1 - std::exp (-de * (h + f * 0.045f) * 2.3f * fu)) * ap; const float b = BAY[(j & 3) * 4 + (i & 3)]; q *= 0.95f; if (q <= 0.05f + 0.075f * b) continue; q = std::clamp (q + (b - 0.5f) * 0.24f, 0.0f, 1.0f); cu ((float) i, (float) j, std::max (0.3f, std::sqrt (q)), 0.24f + 0.58f * q);
      } }
    // las estrellas
    const float de = (float) std::clamp ((ojo.z - 2.4) / 1.4, 0.0, 1.0), pe = (W < 140 ? 0.75f : 1.0f) * (L.size() > 5000 ? 0.86f : 1.0f); const float al0 = L.size() > 8000 ? 0.72f : 1.0f;
    auto carita = [&] (const Sonido& s, float x, float y, float ap) { const int n = s.loop ? 9 : s.dur < 0.35 ? 5 : 7; const float al = 2 + 4.2f * std::min (1.3f, (float) ojo.z / 4.5f); for (int q = 0; q < n; ++q) { int m = 0; for (int k = kPicos * q / n; k < kPicos * (q + 1) / n; ++k) m = std::max (m, (int) s.picos[(size_t) k]); const int h = (int) std::lround (std::max (0.12f, m / 255.0f) * al * de); for (int r = -h; r <= h; ++r) cu (x + q - (n >> 1), y + r, 0.86f - 0.3f * std::abs (r) / (h + 1), ap * (0.95f - 0.35f * std::abs (r) / (h + 1))); } };          // de cerca, cada estrella es su propia onda
    for (size_t i = 0; i < bib.todos.size(); ++i)
    {
        const auto& s = *bib.todos[i]; if (s.al < 0.02f || (int) i == sel) continue; float x = aX (s.u), y = aY (s.v); if (x < -9 || y < -6 || x >= W + 9 || y >= H + 6) continue; const float g1 = rn ((int) s.semilla, 1); if (I) { const double k = frena ((ti - 0.95 - rn ((int) s.semilla, 3) * 0.55) / 1.75); if (k <= 0) continue; x = cx + (x - cx) * (float) k; y = cy + (y - cy) * (float) k; }
        float ex, ey; empuja (x, y, ex, ey); x = std::trunc (x + ex); y = std::trunc (y + ey); const float ap = s.al * (pasaC >= 0 && s.instr != pasaC ? 0.16f : 1.0f) * al0, sn = std::sin (T0 * (0.6f + g1 * 1.6f) + (float) (s.semilla & 1023)), tw = 0.62f + 0.38f * sn * sn;
        if (de > 0) carita (s, x, y, ap); else { cu (x, y, (s.loop ? 1.25f : 0.8f) * (g1 > 0.9f ? 1.4f : 1.0f) * pe, ap * tw); if ((s.fav || g1 > 0.955f) && ap > 0.6f) { cu (x + 1, y, 0.55f, tw * 0.8f); cu (x - 1, y, 0.55f, tw * 0.8f); cu (x, y + 1, 0.55f, tw * 0.8f); cu (x, y - 1, 0.55f, tw * 0.8f); } }
    }
    if (! I && hayS && bib.todos[(size_t) sel]->al > 0.5f) for (size_t k = 0; k < hil.size(); ++k) { if (hil[k] >= (int) bib.todos.size()) continue; const auto& s = *bib.todos[(size_t) hil[k]]; const float x = aX (s.u), y = aY (s.v), d = std::hypot (x - sx, y - sy), h = std::clamp (nace * 1.7f - k * 0.12f, 0.0f, 1.0f); for (float q = 5 + std::fmod (T0 * 5, 3.0f); q < d * h - 2; q += 3) cu (std::trunc (sx + (x - sx) * q / d), std::trunc (sy + (y - sy) * q / d), 0.62f, 0.8f); if (h >= 1 && de <= 0) destello (x, y, 1, false); }
    for (auto& q : gr) { q.x += q.a * fdt; q.y += q.b * fdt; q.a *= 0.95f; q.b *= 0.95f; q.e += fdt; cu (std::trunc (q.x), std::trunc (q.y), 1, std::max (0.0f, 0.9f * (1 - q.e / q.v))); } gr.erase (std::remove_if (gr.begin(), gr.end(), [] (auto& q) { return q.e >= q.v; }), gr.end());
    if (! I && mira >= 0 && mira != sel && mira < (int) bib.todos.size()) destello (aX (bib.todos[(size_t) mira]->u), aY (bib.todos[(size_t) mira]->v), 2, true);
    if (I) { const float v = (float) sua ((ti - 2.55) / 0.95); double l = ti < 1 ? 18 * sua (ti / 0.9) * (1 + 0.12 * std::sin (ti * 26)) : ti < 1.25 ? 18 + 22 * (1 - std::abs (ti - 1.12) / 0.13) : 18 * (1 - sua ((ti - 1.25) / 1.5)) + 3.5; if (! hayS) l *= 1 - sua ((ti - 1.6) / 1.4); if (ti > 1 && ! estallo) { estallo = true; auto& r = juce::Random::getSystemRandom(); for (int k = 0; k < 90; ++k) { const float a = r.nextFloat() * 6.28f, q = 20 + r.nextFloat() * 95; gr.push_back ({ cx, cy, std::cos (a) * q, std::sin (a) * q, 0, 0.5f + r.nextFloat() * 1.3f }); } } if (l > 0.4) destello (cx + (sx - cx) * v, cy + (sy - cy) * v, (float) l * pe, true); }
    else if (hayS && bib.todos[(size_t) sel]->al > 0.05f) destello (sx, sy, (suena ? 4 + niv * 11 : 3.5f + 0.8f * std::sin (T0 * 1.6f)) * pe, true);
}
}
