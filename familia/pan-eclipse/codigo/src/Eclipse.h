#pragma once
#include "Motor.h"
#include <array>
#include <cmath>
#include <vector>

// La pantalla: tu sonido, partido en listones (los agudos por fuera), gira dejando estela sobre una bruma que son los graves.
// Por atras se adelgaza y se aclara; por enfrente engorda y tapa lo de atras: un eclipse. Una sola tinta, cuadritos, tramado 4x4.
namespace pec
{
struct Eclipse
{
    static constexpr int kL = 4; struct Look { std::array<float, 32> banda {}; float t = 0, nivel = 0, ancho = 0, hondo = 0, graves = 20; int forma = 0; double fase = 0, vps = 1; };
    int W = 0, H = 0, C = 3; float px = 0, py = 0; std::vector<float> size; void olvida() { W = 0; }

    bool dibuja (const Look& k, float ancho, float alto, int base)
    {
        if (k.t < antes) antes = 0; const float dt = std::min (0.12f, k.t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = k.t; C = base; W = std::max (4, (int) (ancho / (float) C)); H = std::max (4, (int) (alto / (float) C)); px = (ancho - (float) (W * C)) / 2; py = (alto - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f); tono.assign (size.size(), -1.0f);
        nv += (k.nivel - nv) * std::min (1.0f, dt * (k.nivel > nv ? 18.0f : 5.0f)); an += (k.ancho - an) * std::min (1.0f, dt * 10); ho += (k.hondo - ho) * std::min (1.0f, dt * 10); flota += dt; if (flota > 628.31853f) flota -= 628.31853f; const float cx = ancho / 2, cy = alto / 2, R = ancho * 0.44f, incl = 0.03f + 0.72f * ho;
        float eg = 0, corte = std::log (std::max (50.0f, k.graves) / 50) / std::log (360.0f) * 32; for (int i = 0; i < 32; ++i) if ((float) i < std::max (5.0f, corte)) eg = std::max (eg, k.banda[(size_t) i]); grave += (eg * std::min (1.0f, nv * 2) - grave) * std::min (1.0f, dt * (eg > grave ? 20.0f : 6.0f));
        for (int b = 0; b < kL; ++b) { const float i0 = std::max (corte, 3.0f), a = i0 + (32 - i0) * (float) b / kL, z = i0 + (32 - i0) * (float) (b + 1) / kL; float e = 0; for (int i = (int) a; i < std::min (32, (int) std::ceil (z)); ++i) e = std::max (e, k.banda[(size_t) i]); e *= std::min (1.0f, nv * 2.2f); auto& s = ener[(size_t) b]; s += (e - s) * std::min (1.0f, dt * (e > s ? 20.0f : 6.0f)); }

        // cada liston es la estela de donde ha estado el sonido
        const double vps = std::max (0.02, k.vps); const float dura = (float) std::min (0.86 / vps, 1.5), vueltas = (float) (dura * vps); const int n = std::clamp ((int) (vueltas * 190), 24, 170); auto pinta = [&] (bool frente)
        {
            for (int b = 0; b < kL; ++b)
            {
                lim.assign (tono.size(), 2.0f); const float r = R * (0.50f + 0.50f * (float) (b + 1) / kL), e = ener[(size_t) b], rol = giro (b), co = std::cos (rol), se = std::sin (rol), sube = ((float) b - 1.5f) * -0.13f * R * (1 - ho * 0.75f); Lugar q0; for (int i = n; i >= 0; --i)
                {
                    const float u = (float) i / (float) n; const Lugar q = lugar (k.forma, k.fase - (double) (u * vueltas) - 0.045 * (kL - 1 - b)); const bool brinco = i < n && std::abs (q.x - q0.x) > 0.5f; q0 = q; if (brinco) continue; if ((q.z >= 0) != frente) continue;
                    const float X0 = q.x * an * r, Y0 = q.z * incl * r * 0.86f + 0.05f * r * std::sin (flota * 1.3f + (float) b), X = cx + X0 * co - Y0 * se, Y = cy + sube + X0 * se + Y0 * co, cola = std::pow (1 - u, 0.55f), th = std::max (0.75f * (float) C, R * 0.135f * cola * (0.30f + 0.95f * e) * (1 + 0.55f * q.z * ho)); mancha (X, Y, th, (1 - 0.72f * u) * (q.z < 0 ? 1 - 0.35f * ho : 1.0f), e);
                }
            }
        };
        bruma(); pinta (false); pinta (true);

        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float q = tono[(size_t) (y * W + x)]; if (q < 0) continue; const int l = (int) std::floor (std::min (1.0f, q) * 1.04f * 3 + (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16 * 0.96f); size[(size_t) (y * W + x)] = l <= 0 ? 0.0f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }
        // polvo que se suelta de la punta
        const float co = std::cos (giro (kL - 1)), se = std::sin (giro (kL - 1)); const Lugar p = lugar (k.forma, k.fase); const int nacen = an > 0.02f ? (int) (dt * (6 + 110 * nv) + hs (cual, 9)) : 0; for (int i = 0; i < nacen; ++i) { cual = (cual + 1) & 0xfffff; auto& m = motas[(size_t) cual % motas.size()]; const float r = R * (0.5f + 0.5f * hs (cual, 1)), X0 = p.x * an * r, Y0 = p.z * incl * r; m.x = cx + X0 * co - Y0 * se; m.y = cy + X0 * se + Y0 * co; m.vx = R * 0.5f * (hs (cual, 2) - 0.5f); m.vy = R * 0.5f * (hs (cual, 3) - 0.5f); m.vida = 0.5f + 0.9f * hs (cual, 4); }
        for (auto& m : motas) if (m.vida > 0) { m.vida -= dt; m.x += m.vx * dt; m.y += m.vy * dt; const int x = (int) std::floor ((m.x - px) / (float) C), y = (int) std::floor ((m.y - py) / (float) C); if (x >= 0 && x < W && y >= 0 && y < H) { auto& s = size[(size_t) (y * W + x)]; s = std::max (s, 0.08f + 0.35f * std::min (1.0f, m.vida)); } }
        return true;
    }

private:
    struct Mota { float x = 0, y = 0, vx = 0, vy = 0, vida = 0; }; std::array<Mota, 90> motas {}; std::array<float, kL> ener {}; std::vector<float> tono, lim; float antes = 0, nv = 0, an = 0, ho = 0, flota = 0, grave = 0; int cual = 0;
    static float hs (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    static float ns (float x, float y) { const float fx = std::floor (x), fy = std::floor (y); const int a = (int) fx, c = (int) fy; auto s = [] (float t) { return t * t * (3 - 2 * t); }; const float u = s (x - fx), v = s (y - fy), p = hs (a, c) + (hs (a + 1, c) - hs (a, c)) * u, q = hs (a, c + 1) + (hs (a + 1, c + 1) - hs (a, c + 1)) * u; return p + (q - p) * v; }
    void mancha (float X, float Y, float th, float fuerza, float e)                  // un pedazo de tubo: luz arriba a la izquierda, sombra abajo
    {
        const int x0 = std::max (0, (int) ((X - th - px) / (float) C)), x1 = std::min (W - 1, (int) ((X + th - px) / (float) C)), y0 = std::max (0, (int) ((Y - th - py) / (float) C)), y1 = std::min (H - 1, (int) ((Y + th - py) / (float) C));
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) { const float dx = (px + ((float) x + 0.5f) * (float) C - X) / th, dy = (py + ((float) y + 0.5f) * (float) C - Y) / th, d2 = dx * dx + dy * dy; if (d2 >= 1) continue; const auto i = (size_t) (y * W + x); if (d2 > lim[i] + 0.02f) continue; lim[i] = std::min (lim[i], d2); const float nz = std::sqrt (1 - d2), lam = -0.42f * dx - 0.60f * dy + 0.68f * nz; float q = 1.02f - 0.88f * std::max (0.0f, lam); if (lam > 0.94f && e > 0.12f) q = 0; tono[i] = std::clamp (q, 0.0f, 1.0f) * (0.40f + 0.60f * fuerza); }
    }
    float giro (int b) const { return -0.16f + ((float) b - 1.5f) * 0.17f * (0.4f + 0.6f * ho) + 0.06f * std::sin (flota * 0.5f + (float) b * 1.7f); }
    void bruma()                                                                     // los graves: se quedan quietos al centro y se inflan con el bombo
    {
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float dx = ((float) x + 0.5f) / (float) W - 0.5f, dy = ((float) y + 0.5f) / (float) H - 0.5f, n = ns (dx * 9 + flota * 0.35f, dy * 6.5f - flota * 0.22f) * 0.6f + ns (dx * 20 - flota * 0.3f, dy * 15 + 5) * 0.4f, m = std::exp (-(dx * dx * 7 + dy * dy * 5)), q = (n - 0.64f + 0.40f * grave) * m * 1.35f; if (q > 0.04f) tono[(size_t) (y * W + x)] = std::min (0.46f, q); }
    }
};
}
