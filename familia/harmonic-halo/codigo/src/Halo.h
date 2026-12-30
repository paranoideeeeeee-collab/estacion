#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// La pantalla: el sonido entra por la derecha como polvo revuelto, se junta en un punto y sale separado en hilos, uno por nota. Ese punto avanza con Color.
// Una sola tinta, cuadritos, tramado de 4x4, volumen con luz y sombra.
namespace hho
{
struct Halo
{
    struct Look { std::array<float, 32> banda {}; std::array<float, 12> nota {}; int notas = 0; float t = 0, nivel = 0, a = 0, lo = 0, hi = 1; };  // lo y hi: el rango, de 0 a 1
    int W = 0, H = 0, C = 4; float px = 0, py = 0; std::vector<float> size; void olvida() { W = 0; }

    bool dibuja (const Look& k, float ancho, float alto, int base, float cristal)  // cristal: donde se junta, en pixeles; puede quedar fuera de la pantalla
    {
        if (k.t < antes) antes = 0; const float dt = std::min (0.12f, k.t - antes); if (dt < 1 / 27.0f && W > 0) return false; antes = k.t; C = base; W = std::max (4, (int) (ancho / (float) C)); H = std::max (4, (int) (alto / (float) C)); px = (ancho - (float) (W * C)) / 2; py = (alto - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f); tono.assign (size.size(), -1.0f);
        nv += (k.nivel - nv) * std::min (1.0f, dt * (k.nivel > nv ? 18.0f : 5.0f)); fase += dt * (0.5f + 1.5f * nv); if (fase > 628.31853f) fase -= 628.31853f; int cuantas = 0; for (int i = 0; i < 12; ++i) cuantas += k.notas >> i & 1; int va = 0;
        for (int i = 0; i < 12; ++i) { const auto j = (size_t) i; const bool on = k.notas >> i & 1; vive[j] += ((on ? 1.0f : 0.0f) - vive[j]) * std::min (1.0f, dt * 9); luz[j] += (k.nota[j] - luz[j]) * std::min (1.0f, dt * (k.nota[j] > luz[j] ? 20.0f : 6.0f)); const float meta = cuantas > 0 ? 1 - ((float) va + 0.5f) / (float) cuantas : 0.5f; if (on) { ++va; if (vive[j] < 0.05f) lugar[j] = meta; lugar[j] += (meta - lugar[j]) * std::min (1.0f, dt * 8); } }

        // hilos: salen juntos del cristal y se abren como un abanico; cada uno se mueve y engorda con lo que suena en su nota
        const float gordo = std::min (0.47f * alto / (float) std::max (3, cuantas), alto * 0.125f); for (int x = 0; x < W; ++x)
        {
            const float X = px + ((float) x + 0.5f) * (float) C; if (X > cristal) break; const float d = (cristal - X) / alto, abre = 0.16f + 0.84f * (1 - std::exp (-d * 2.6f)); std::array<int, 12> orden; for (int i = 0; i < 12; ++i) orden[(size_t) i] = i; std::sort (orden.begin(), orden.end(), [&] (int a, int b) { return luz[(size_t) a] < luz[(size_t) b]; });
            for (int i : orden)
            {
                const auto j = (size_t) i; if (vive[j] < 0.03f) continue; const float l = std::min (1.0f, luz[j]), s = (float) i; const float onda = std::sin (d * 3.1f - fase * 1.25f + s * 1.9f) * 0.55f + std::sin (d * 6.7f - fase * 2.1f + s * 3.3f) * 0.45f, y0 = alto * (0.5f + (lugar[j] - 0.5f) * 0.94f * abre) + onda * alto * (0.008f + 0.040f * l) * std::min (1.0f, d * 2.5f);
                const float viaja = 0.72f + 0.28f * std::sin (d * 9.0f - fase * 5.0f + s * 2.3f), th = vive[j] * gordo * (0.26f + 0.84f * std::pow (l, 0.35f) * viaja) * (0.30f + 0.70f * abre) + 0.8f; const int y1 = std::max (0, (int) ((y0 - th - py) / (float) C)), y2 = std::min (H - 1, (int) ((y0 + th - py) / (float) C)); bool alguno = false;
                for (int y = y1; y <= y2; ++y) { const float e = (py + ((float) y + 0.5f) * (float) C - y0) / th; if (std::abs (e) >= 1) continue; const float nz = std::sqrt (1 - e * e), lam = -0.66f * e + 0.70f * nz; float q = 1.02f - 0.86f * std::max (0.0f, lam) + 0.16f * std::sin (d * 14 - fase * 7 + s); if (lam > 0.925f && l > 0.15f) q = 0.0f; tono[(size_t) (y * W + x)] = std::clamp (q, 0.0f, 1.0f) * (0.55f + 0.45f * std::min (1.0f, 0.4f + l)); alguno = true; } if (! alguno) { const int y = (int) ((y0 - py) / (float) C); if (y >= 0 && y < H) tono[(size_t) (y * W + x)] = 0.30f; }
            }
        }
        // polvo: el sonido como llego, agudos arriba. Se agita y corre hacia el cristal
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        {
            const float X = px + ((float) x + 0.5f) * (float) C; if (X < cristal) continue; const float u = 1 - ((float) y + 0.5f) / (float) H, em = std::min (1.0f, 0.30f + 0.70f * (X - cristal) / (alto * 0.62f)), bi = std::clamp (0.5f + (u - 0.5f) / em, 0.0f, 0.999f) * 31; const auto b = (size_t) bi; const float e = k.banda[b] + (k.banda[std::min<size_t> (31, b + 1)] - k.banda[b]) * (bi - (float) b), f = X / 30 + fase * 3.4f, g = (float) y * (float) C / 19;
            const float n = ns (f, g + fase * 0.5f) * 0.6f + ns (f * 2.3f + 9, g * 2.2f - fase * 0.8f) * 0.4f, dentro = u > k.lo - 0.02f && u < k.hi + 0.02f ? 1.0f : 0.35f, ab = std::min (1.0f, (X - cristal) / (alto * 0.62f)), boca = 0.085f + 0.52f * ab * ab * (3 - 2 * ab), borde = ab >= 1 ? 1.0f : std::clamp ((boca - std::abs (u - 0.5f)) * 14 + (n - 0.5f) * 2.2f, 0.0f, 1.0f), q = borde * (n - 0.50f + 0.62f * std::sqrt (e) * std::min (1.0f, nv * 2.4f)) * 1.75f * dentro; if (q > 0.03f) tono[(size_t) (y * W + x)] = std::min (0.92f, q);
        }
        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float q = tono[(size_t) (y * W + x)]; if (q < 0) continue; const int l = (int) std::floor (q * 1.04f * 3 + (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16 * 0.96f); size[(size_t) (y * W + x)] = l <= 0 ? 0.0f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }
        // chispas que se escapan del cristal hacia los hilos
        const int nacen = k.a > 0.01f ? (int) (dt * (8 + 120 * nv) + hs (cual, 5)) : 0; for (int i = 0; i < nacen; ++i) { cual = (cual + 1) & 0xfffff; auto& m = motas[(size_t) cual % motas.size()]; m.x = cristal; m.y = alto * (0.42f + 0.16f * hs (cual, 1)); m.vx = -alto * (0.35f + 0.9f * hs (cual, 2)); m.vy = alto * 0.55f * (hs (cual, 3) - 0.5f); m.vida = 0.6f + hs (cual, 4); }
        for (auto& m : motas) if (m.vida > 0) { m.vida -= dt; m.x += m.vx * dt; m.y += m.vy * dt; const int x = (int) std::floor ((m.x - px) / (float) C), y = (int) std::floor ((m.y - py) / (float) C); if (m.x < cristal && x >= 0 && x < W && y >= 0 && y < H) { auto& s = size[(size_t) (y * W + x)]; s = std::max (s, 0.10f + 0.4f * std::min (1.0f, m.vida)); } }
        return true;
    }

private:
    struct Mota { float x = 0, y = 0, vx = 0, vy = 0, vida = 0; }; std::array<Mota, 80> motas {}; std::array<float, 12> vive {}, luz {}, lugar {}; std::vector<float> tono; float antes = 0, nv = 0, fase = 0; int cual = 0;
    static float hs (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    static float ns (float x, float y) { const float fx = std::floor (x), fy = std::floor (y); const int a = (int) fx, c = (int) fy; auto s = [] (float t) { return t * t * (3 - 2 * t); }; const float u = s (x - fx), v = s (y - fy), p = hs (a, c) + (hs (a + 1, c) - hs (a, c)) * u, q = hs (a, c + 1) + (hs (a + 1, c + 1) - hs (a, c + 1)) * u; return p + (q - p) * v; }
};
}
