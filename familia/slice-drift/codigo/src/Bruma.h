// La pantalla: tu audio como una franja de bruma partida en tiras. Pixeles enteros, dos tintas y tramado.
#pragma once
#include "Ui.h"

namespace sdr
{
class Bruma : public juce::Component
{
public:
    static constexpr int CW = 188, CH = 96; static constexpr float C = 3; explicit Bruma (DriftProcessor& p) : proc (p) { for (int i = 0; i < 2048; ++i) for (int j = 0; j < 16; ++j) H[(size_t) i][(size_t) j] = hash01 (i, j); L.fill (0); env.fill (0); }
    std::function<void (int, juce::Point<int>, double)> onMenu; bool encima = false;
    void paint (juce::Graphics& g) override
    {
        const juce::Rectangle<float> f { 0, 0, (float) getWidth(), (float) (CH * 3 + 20) }; lcdFrame (g, f); if (encima) { g.setColour (th.acc); g.drawRoundedRectangle (f.reduced (1.5f), 13, 3); } const juce::Rectangle<float> todo { 0, 0, CW * C, CH * C }; const float sc = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); if (std::abs (sc - escala) > 0.001f) { escala = sc; fondo = juce::Image (juce::Image::ARGB, juce::roundToInt (todo.getWidth() * sc), juce::roundToInt (todo.getHeight() * sc), true, juce::SoftwareImageType()); cuadro = fondo.createCopy(); juce::Graphics b (fondo); b.addTransform (juce::AffineTransform::scale (sc)); Lcd::glass (b, todo, 0); sombraArriba (b, todo); bx.clear(); by.clear(); for (int i = 0; i <= CW; ++i) bx.push_back (std::min (fondo.getWidth(), juce::roundToInt ((float) i * C * sc))); for (int i = 0; i <= CH; ++i) by.push_back (std::min (fondo.getHeight(), juce::roundToInt ((float) i * C * sc))); }
        { juce::Image::BitmapData d (cuadro, juce::Image::BitmapData::readWrite), b (fondo, juce::Image::BitmapData::readOnly); const juce::PixelARGB tinta[3] = { {}, { 255, 112, 152, 133 }, { 255, 20, 28, 25 } }; auto baja = [] (juce::PixelARGB t, juce::PixelARGB q) { return juce::PixelARGB (255, (juce::uint8) ((t.getRed() * 220 + q.getRed() * 36) >> 8), (juce::uint8) ((t.getGreen() * 220 + q.getGreen() * 36) >> 8), (juce::uint8) ((t.getBlue() * 220 + q.getBlue() * 36) >> 8)); }; for (int y = 0; y < CH; ++y) for (int py = by[(size_t) y]; py < by[(size_t) y + 1]; ++py) { auto* o = reinterpret_cast<juce::PixelARGB*> (d.getLinePointer (py)); const auto* s = reinterpret_cast<const juce::PixelARGB*> (b.getLinePointer (py)); const bool ry = by[(size_t) y + 1] - by[(size_t) y] > 2 && py == by[(size_t) y + 1] - 1; for (int x = 0; x < CW; ++x) { const int a = bx[(size_t) x], z = bx[(size_t) x + 1]; const auto v = L[(size_t) (y * CW + x)]; if (v == 0) { for (int k = a; k < z; ++k) o[k] = s[k]; continue; } for (int k = a; k < z; ++k) o[k] = ry || (z - a > 2 && k == z - 1) ? baja (tinta[v], s[k]) : tinta[v]; } } }
        juce::Path r; r.addRoundedRectangle (todo.withPosition (10, 10), 4.5f); g.saveState(); g.reduceClipRegion (r); g.drawImageTransformed (cuadro, juce::AffineTransform::scale (1 / escala).translated (10, 10)); g.restoreState();
    }
    void tick (double t)
    {
        const bool graba = proc.grabando(); if (const int v = proc.version; v != version || graba) { mira (t, v != version, graba); version = v; } for (int i = 0; i < kMax; ++i) { const auto g = proc.motor.golpes[(size_t) i].load (std::memory_order_relaxed); const float va = proc.motor.van[(size_t) i].load (std::memory_order_relaxed); if (g != visto[(size_t) i]) { visto[(size_t) i] = g; if (i < cor.n) evs.push_back ({ i, t, va >= 0 ? -1.0 : 0.09 }); } van[(size_t) i] = va; } for (size_t k = 0; k < evs.size(); ++k) if (auto& e = evs[k]; e.dura < 0) { bool hay = false; for (size_t j = k + 1; j < evs.size(); ++j) hay = hay || evs[j].i == e.i; if (van[(size_t) e.i] < 0 || hay) e.dura = std::max (0.05, t - e.t); } evs.erase (std::remove_if (evs.begin(), evs.end(), [t] (const Ev& e) { return e.dura >= 0 && t - e.t > e.dura + 2.2; }), evs.end()); if (evs.size() > 60) evs.erase (evs.begin(), evs.end() - 60); dibuja (t); repaint (6, 6, getWidth() - 12, CH * 3 + 8);
    }
    int tiraEn (float x) const { return cor.n == 0 ? -1 : cor.cual (tiempo (x)); } float xDe (double t) const { return 10 + (float) ((t - v0) / std::max (1e-6, v1 - v0)) * CW * C; } double tiempo (float x) const { return v0 + (v1 - v0) * (x - 10) / (CW * C); }
    void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (cerca (e.position.x) > 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& e) override { if (cor.n == 0 || proc.grabando()) return; const int b = cerca (e.position.x), i = tiraEn (e.position.x); if (e.mods.isPopupMenu()) { if (onMenu) onMenu (i, e.getPosition(), tiempo (e.position.x)); return; } if (b > 0) { mano = b; return; } toca = i; proc.tecla (toca, true); }
    void mouseDrag (const juce::MouseEvent& e) override { if (mano > 0) proc.mueveCorte (mano, tiempo (e.position.x), false); }
    void mouseUp (const juce::MouseEvent& e) override { if (toca >= 0) { proc.tecla (toca, false); toca = -1; } if (mano > 0) { if (e.mouseWasDraggedSinceMouseDown()) proc.mueveCorte (mano, tiempo (e.position.x), true); mano = -1; } }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (cor.n > 0 && ! proc.grabando()) { const int b = cerca (e.position.x); if (b > 0) proc.quitaCorte (b); else proc.agregaCorte (tiempo (e.position.x)); mano = -1; } }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (cor.n == 0) return; const double d = dura, a = v1 - v0; if (std::abs (w.deltaX) > std::abs (w.deltaY) || e.mods.isShiftDown()) { const double s = -(std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY) * a * 0.5; ve (v0 + s, a); } else { const double c = tiempo (e.position.x), n = juce::jlimit (std::min (d, 0.25), d, a * std::pow (0.55, (double) w.deltaY * 2)); ve (c - (c - v0) * n / a, n); } }
    double v0 = 0, v1 = 1, dura = 0;
private:
    struct Ev { int i; double t, dura; };
    void ve (double a, double largo) { largo = std::min (largo, dura); a = juce::jlimit (0.0, std::max (0.0, dura - largo), a); v0 = a; v1 = a + largo; alturas(); }
    int cerca (float x) const { int m = -1; float d = 5; for (int i = 1; i < cor.n; ++i) if (const float q = std::abs (xDe (cor.t[(size_t) i]) - x); q < d) { d = q; m = i; } return m; }
    void alturas()
    {
        const auto m = proc.muestra(); env.fill (0); if (m == nullptr) return; const auto& o = m->original; const double k = (v1 - v0) / CW * o.sr; for (int x = 0; x < CW; ++x) { const double a = v0 * o.sr + x * k, b = a + k; float p = 0; if (k > 700) for (int i = (int) (a / 256); i <= (int) (b / 256) && i < (int) m->picos.size(); ++i) p = std::max (p, m->picos[(size_t) i]); else { for (int i = std::max (0, (int) a); i < (int) std::ceil (b) && i < o.n(); ++i) p = std::max (p, std::max (std::abs (o.l[(size_t) i]), std::abs (o.r[(size_t) i]))); p /= tope; } env[(size_t) x] = std::pow (std::min (1.0f, p * 1.12f), 0.8f); }
    }
    void mira (double t, bool cambio, bool graba)
    {
        if (graba) { cor = {}; dura = std::max (4.0, proc.segundosGrabados() * 1.02); v0 = 0; v1 = dura; hasta = (float) (proc.segundosGrabados() / dura * CW); float m = 0.02f; for (int x = 0; x < CW; ++x) { env[(size_t) x] = (float) x < hasta ? proc.picoGrabado (dura * x / CW, dura * (x + 1) / CW) : 0.0f; m = std::max (m, env[(size_t) x]); } for (auto& e : env) e = std::pow (std::min (1.0f, e / m), 0.8f); de = nullptr; return; }
        if (! cambio) return; hasta = CW; const auto m = proc.muestra(); const auto antes = cor; cor = proc.cortes(); if (m == nullptr) { cor = {}; env.fill (0); de = nullptr; evs.clear(); return; } if (m != de) { de = m; dura = m->original.dura(); v0 = 0; v1 = dura; tope = 1e-6f; for (int i = 0; i < m->original.n(); ++i) tope = std::max (tope, std::max (std::abs (m->original.l[(size_t) i]), std::abs (m->original.r[(size_t) i]))); evs.clear(); alturas(); for (int i = 0; i < cor.n; ++i) nace[(size_t) i] = i == 0 ? -9 : t + 0.10 + i * std::min (0.07, 1.4 / cor.n); return; }
        std::array<double, kMax> n {}; for (int i = 0; i < cor.n; ++i) { n[(size_t) i] = t; for (int j = 0; j < antes.n; ++j) if (std::abs (antes.t[(size_t) j] - cor.t[(size_t) i]) < 0.003 || (antes.n == cor.n && i == j && mano > 0)) { n[(size_t) i] = nace[(size_t) j]; break; } } if (antes.n != cor.n) evs.clear(); nace = n;
    }
    float hh (int i, int j) const { return H[(size_t) (i & 2047)][(size_t) (j & 15)]; }
    float ruido (float x, float y) const { const int i = (int) std::floor (x), j = (int) std::floor (y); float f = x - (float) i, g = y - (float) j; f = f * f * (3 - 2 * f); g = g * g * (3 - 2 * g); auto h = [this] (int a, int b) { return hh (a * 37 + b * 157, a + 3 * b); }; return (h (i, j) * (1 - f) + h (i + 1, j) * f) * (1 - g) + (h (i, j + 1) * (1 - f) + h (i + 1, j + 1) * f) * g; }
    static float resorte (float u, float d) { if (u < d) return 1 - std::exp (-u * 20) * std::cos (u * 26); const float v = u - d; return std::exp (-v * 5.5f) * std::cos (v * 13); }
    void dibuja (double ahoraT)
    {
        static const int B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; L.fill (0); const double T = std::fmod (ahoraT, 5000.0); const auto t = (float) T; const float PM = CH * 0.5f + 5, raf = (float) (std::fmod (T, 5.2) / 5.2) * (CW + 110) - 50; const int n = std::max (1, cor.n); const bool hay = hasta > 0 && (cor.n > 0 || proc.grabando()); if (! hay) { esporas (t, PM, true); return; }
        std::array<int, kMax + 1> col {}; for (int i = 0; i <= cor.n; ++i) col[(size_t) i] = juce::roundToInt ((cor.t[(size_t) i] - v0) / std::max (1e-6, v1 - v0) * CW); if (cor.n == 0) { col[0] = 0; col[1] = CW; } std::array<float, kMax> OF {};
        for (int i = 0; i < n; ++i)
        {
            const int a = std::max (0, col[(size_t) i]), b = std::min (CW, col[(size_t) i + 1]); if (b <= a) continue; const float edad = cor.n > 0 ? (float) (ahoraT - nace[(size_t) i]) : 9; const bool suelta = cor.n > 0 && edad >= 0; const float g = std::exp (-std::pow (((float) (a + b) / 2 - raf) / 17, 2.0f)); float of = 0, act = 0, esc = 1, av = -1;
            if (suelta)
            {
                of = 1.5f * std::sin (t * 1.5f + (float) i * 0.55f) + 0.9f * std::sin (t * 2.3f + (float) i * 2.1f) - 3.4f * g; for (auto& e : evs) { const int r = std::abs (i - e.i); const float u = (float) (ahoraT - e.t), d = e.dura < 0 ? 1e6f : (float) e.dura; if (r == 0) { of -= 7 * resorte (u, d); act = std::max (act, u < d ? 1.0f : std::max (0.0f, 1 - (u - d) / 0.30f)); esc += 0.28f * std::exp (-u * 9) + (u < d ? 0.08f : 0.0f); av = u < d ? std::max (0.0f, van[(size_t) i]) : 1.0f; } else if (r < 9) { const float v = u - (float) r * 0.035f; if (v > 0) of -= 4.6f * std::exp (-(float) r / 3.2f) * std::exp (-v * 4.2f) * std::sin (v * 15); } }
                if (edad < 0.6f && i > 0) { of -= 6 * std::exp (-edad * 7) * std::cos (edad * 17); act = std::max (act, std::max (0.0f, 1 - edad / 0.28f) * 0.8f); } if (i == mano || i == mano - 1) act = std::max (act, mano > 0 ? 0.55f : 0.0f);
            }
            OF[(size_t) i] = of; const bool voltea = cor.n > 0 && cor.rev[(size_t) i] != proc.si (ReverseP);
            for (int x = (suelta && i > 0 && col[(size_t) i] >= 0) ? a + 1 : a; x < b; ++x)
            {
                if ((float) x > hasta) break; const float e = env[(size_t) x], h = std::max (1.2f, e * 32 * esc * (1 + 0.13f * g) * (1 + 0.10f * std::sin (t * 2.6f - (float) x * 0.10f))), kh = juce::jlimit (0.6f, 1.0f, h / 3); float w = 1; if (act > 0 && av >= 0) { const float p = voltea ? (float) (b - x) : (float) (x - a); w = juce::jlimit (0.62f, 1.0f, (av * (float) (b - a) - p) * 0.5f + 0.75f); }
                const int y0 = std::max (0, (int) std::floor (PM + of - 1.6f * h)), y1 = std::min (CH - 1, (int) std::ceil (PM + of + 1.6f * h)); for (int y = y0; y <= y1; ++y)
                {
                    const float r = ((float) y - PM - of) / h, ar = std::abs (r); if (ar >= 1.6f) continue; const float hb = ruido ((float) x / 3.2f + std::sin ((float) y / 7 + t) * 0.4f, ((float) y + t * 7.5f) / 4.6f), nb = ruido ((float) x / 8 + t * 0.55f, ((float) y + t * 3) / 7 + 9); float q = 1.10f - ar * (r < 0 ? 0.92f : 1.04f) + (hb - 0.5f) * (juce::jlimit (0.0f, 0.9f, ar - 0.30f) + 0.05f) + (nb - 0.5f) * 0.36f; q = juce::jlimit (0.0f, 1.0f, q) * kh; const float tr = ((float) B[(y & 3) * 4 + (x & 3)] + 0.5f) / 16; juce::uint8 v = std::min (1.0f, q * 1.16f) > tr ? 1 : 0; if (act > 0) { if (q * 1.3f > tr) v = 1; if (std::min (1.0f, q * 1.2f) * w * act > tr && q > 0.04f) v = 2; } if (v) { auto& c = L[(size_t) (y * CW + x)]; c = std::max (c, v); }
                }
            }
        }
        esporas (t, PM, false); for (auto& e : evs) { const int a = col[(size_t) e.i], b = col[(size_t) e.i + 1]; if (e.i >= cor.n || b < 0 || a > CW) continue; float m = 0.1f; for (int x = std::max (0, a); x < std::min (CW, b); ++x) m = std::max (m, env[(size_t) x]); const float u = (float) (ahoraT - e.t), d = e.dura < 0 ? std::min (1.2f, u + 0.3f) : std::min (1.2f, (float) e.dura); const int nn = (int) (18 + 26 * std::min (1.0f, d / 0.4f) * m); for (int z = 0; z < nn; ++z) { const int k = z * 29 + e.i * 13; const float na = (float) z < (float) nn * 0.55f ? 0.0f : hh (k, 2) * d, v = u - na, vida = 0.55f + 1.3f * hh (k, 3); if (v < 0 || v >= vida) continue; const float f = (1 - std::exp (-v * 2.6f)) / 2.6f; punto ((float) a + hh (k, 1) * (float) (b - a) + (hh (k, 4) - 0.5f) * 30 * f + 1.6f * std::sin (v * 6 + (float) z), PM + OF[(size_t) e.i] * 0.6f - m * (6 + 13 * hh (k, 6)) - (16 + 30 * hh (k, 5)) * f, v < vida * 0.72f ? 2 : 1); } }
        if (v1 - v0 < dura * 0.999) { const int a = (int) (v0 / dura * CW), b = std::max (a + 3, (int) (v1 / dura * CW)); for (int x = a; x < std::min (CW, b); ++x) L[(size_t) ((CH - 2) * CW + x)] = 1; }
    }
    void esporas (float t, float PM, bool vacio) { for (int z = 0; z < (vacio ? 26 : 15); ++z) { const float p = hh (z, 2) + t / (5 + 3 * hh (z, 3)); const int c = (int) p; const float w = p - (float) c, X = hh (z * 37 + c * 11, 1) * CW, e = vacio ? 0.4f : env[(size_t) juce::jlimit (0, CW - 1, (int) X)]; if (e > 0.12f && w < 0.93f) punto (X + 3.2f * std::sin (t * 0.8f + (float) z * 2) + w * 6, PM - (vacio ? (hh (z + c, 9) - 0.7f) * 50 : e * 16) - w * (17 + 13 * hh (z, 5)), 1); } }
    void punto (float X, float Y, juce::uint8 v) { const int x = juce::roundToInt (X), y = juce::roundToInt (Y); if (x >= 0 && x < CW && (float) x < hasta && y >= 0 && y < CH) { auto& c = L[(size_t) (y * CW + x)]; c = std::max (c, v); } }
    DriftProcessor& proc; std::array<std::array<float, 16>, 2048> H; std::array<juce::uint8, CW * CH> L; std::array<float, CW> env; std::array<uint32_t, kMax> visto {}; std::array<float, kMax> van {}; std::array<double, kMax> nace {}; std::vector<Ev> evs; Cortes cor; MuestraP de; int version = -1, mano = -1, toca = -1; float hasta = CW, tope = 1, escala = 0; juce::Image fondo, cuadro; std::vector<int> bx, by;
};
} // namespace sdr
