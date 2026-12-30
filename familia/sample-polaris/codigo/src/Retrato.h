#pragma once
#include "Motor.h"

// La pantalla: el retrato de tu sonido, hecho con lo que suena de grave a agudo. Cada nota que tocas levanta otra copia, mas arriba o mas abajo, y
// por donde va sonando se prende.
namespace spl
{
struct Retrato
{
    struct Nota { float sube = 0, fuerza = 0, donde = 0; }; struct Cinta { bool graba = false; std::vector<float> alto; };
    int W = 0, H = 0, C = 2; float px = 0, py = 0; std::vector<float> size;
    bool dibuja (float t, const Muestra* m, const std::vector<Nota>& notas, const Cinta& cinta, bool encima, float an, float al)
    {
        if (t < antes) antes = 0; const float dt = std::min (0.12f, t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = t; const int w = std::max (4, (int) (an / (float) C)), h = std::max (4, (int) (al / (float) C)); if (w != W || h != H) { W = w; H = h; px = (an - (float) (W * C)) / 2; py = (al - (float) (H * C)) / 2; granos.clear(); } size.assign ((size_t) (W * H), 0.0f); fase += dt; if (fase > 6283.185f) fase -= 6283.185f; if (m != visto) { visto = m; nace = 0; } nace = std::min (1.0f, nace + dt * 1.5f); jala += ((encima ? 1.0f : 0.0f) - jala) * std::min (1.0f, dt * 9);
        if (cinta.graba) graba (cinta); else if (m == nullptr) vacio(); else
        {
            float mucho = 0; for (auto& n : notas) mucho = std::max (mucho, n.fuerza); quieto += (mucho - quieto) * std::min (1.0f, dt * 8); capa (*m, 0, 0.56f - 0.20f * quieto, -9, 0); for (auto& n : notas) if (n.fuerza > 0.01f) { const float oct = std::clamp (n.sube / 12 / (float) m->octavas(), -0.62f, 0.62f); capa (*m, oct, n.fuerza * (notas.size() > 2 ? 0.62f : 0.9f), n.donde, 0.7f * n.sube); }
            for (auto& n : notas) if (n.fuerza > 0.3f && granos.size() < 240 && az (++semilla, 1) < 0.16f) { const float o = n.sube / 12 / (float) m->octavas(); granos.push_back ({ (n.donde + (az (semilla, 2) - 0.5f) * 0.08f) * (float) W, (1 - (0.2f + o + az (semilla, 3) * 0.3f)) * (float) H, (az (semilla, 4) - 0.5f) * 11, -3 - 11 * az (semilla, 5), 0, 0.6f + 0.8f * az (semilla, 6) }); }
        }
        for (auto& p : granos) { p.x += p.vx * dt; p.y += p.vy * dt; p.edad += dt; } granos.erase (std::remove_if (granos.begin(), granos.end(), [] (const Grano& p) { return p.edad >= p.vida || p.y < 0; }), granos.end());
        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float b = bay[(size_t) ((y & 3) * 4 + (x & 3))] / 16; auto& q = size[id (x, y)]; if (jala > 0.01f) q = std::max (q, jala * (0.10f + 0.10f * std::sin ((float) x * 0.13f + (float) y * 0.21f - fase * 5))); q = q > 0.05f + 0.05f * b ? std::clamp (q + (b - 0.5f) * 0.18f, 0.0f, 1.0f) : 0.0f; }
        for (const auto& p : granos) if (const int X = (int) p.x, Y = (int) p.y; X >= 0 && X < W && Y >= 0 && Y < H) size[id (X, Y)] = std::max (size[id (X, Y)], 0.12f + 0.7f * (1 - p.edad / p.vida)); return true;
    }
private:
    struct Grano { float x, y, vx, vy, edad, vida; }; size_t id (int x, int y) const { return (size_t) (y * W + x); } static float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    void capa (const Muestra& m, float sube, float fuerza, float donde, float tuerce)
    {
        constexpr int F = Muestra::kAlto, N = Muestra::kAncho; const auto& r = m.retrato; dx.resize ((size_t) H); dy.resize ((size_t) W); br.resize ((size_t) W); for (int y = 0; y < H; ++y) { const float v = ((float) y + 0.5f) / (float) H; dx[(size_t) y] = 0.012f * std::sin (v * 7 + fase * 1.1f + tuerce) + 0.006f * std::sin (v * 17 - fase * 1.9f); } for (int x = 0; x < W; ++x) { const float u = ((float) x + 0.5f) / (float) W, z = (u - donde) / 0.09f; dy[(size_t) x] = 0.016f * std::sin (u * 6.5f + fase * 0.9f + tuerce * 0.7f) + 0.008f * std::sin (u * 15 - fase * 1.6f) - sube; br[(size_t) x] = fuerza * (donde < -1 ? 1.0f : 0.70f + 0.55f * std::exp (-z * z)) * std::clamp ((nace * 1.25f - u) * 6, 0.0f, 1.0f); }
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float a = (1 - ((float) y + 0.5f) / (float) H + dy[(size_t) x]) * F - 0.5f, b = std::clamp ((((float) x + 0.5f) / (float) W + dx[(size_t) y]) * N - 0.5f, 0.0f, (float) N - 1.001f); if (a < 0 || a >= F - 1) continue; const int i = (int) a, j = (int) b; const float p = a - (float) i, q = b - (float) j; const auto* e = r.data() + i * N + j; const float s = (e[0] * (1 - q) + e[1] * q) * (1 - p) + (e[N] * (1 - q) + e[N + 1] * q) * p; auto& o = size[id (x, y)]; o = 1 - (1 - o) * (1 - std::clamp (s * br[(size_t) x], 0.0f, 1.0f)); }
    }
    void vacio() { for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float u = (float) x / (float) W, v = (float) y / (float) H, a = std::sin (u * 5.1f + fase * 0.31f + 1.7f * std::sin (v * 3.3f - fase * 0.23f)) + std::sin (v * 6.7f - fase * 0.27f + 1.3f * std::sin (u * 7.9f + fase * 0.19f)); size[id (x, y)] = std::max (0.0f, a * 0.22f - 0.06f) * (0.6f + 0.4f * std::sin (u * 3.14159f)); } }
    void graba (const Cinta& c) { const int n = (int) c.alto.size(); for (int x = 0; x < W; ++x) { const float a = n > 0 ? std::pow (std::min (1.0f, c.alto[(size_t) (x * n / W)] * 1.4f), 0.6f) : 0.0f, k = (float) H * (0.02f + 0.46f * a); for (int y = 0; y < H; ++y) { const float d = std::abs ((float) y + 0.5f - (float) H / 2); if (d < k) size[id (x, y)] = 0.25f + 0.75f * (1 - d / k) * std::min (1.0f, 0.3f + a); } } }
    std::vector<float> dx, dy, br; std::vector<Grano> granos; const Muestra* visto = nullptr; float antes = 0, fase = 0, nace = 0, quieto = 0, jala = 0; int semilla = 0;
};
}
