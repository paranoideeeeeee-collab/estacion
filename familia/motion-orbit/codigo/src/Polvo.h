#pragma once
#include "Motor.h"
#include <cstdint>

// La pantalla: el sonido es polvo que llena hasta donde lo deja pasar el ritmo. Donde esta cerrado es de noche, con motas que titilan; el lugar
// por donde va hierve, y cada vez que se abre saltan granos.
namespace mob
{
struct Polvo
{
    int W = 0, H = 0, C = 2; float px = 0, py = 0; std::vector<float> size;
    template <class Curva> bool dibuja (float t, const Curva& curva, float pos, float abierto, float entra, float viento, float caida, float lejos, float an, float al)          // curva (x): que tan abierto en cada lugar, de 0 a 1
    {
        if (t < antes) antes = 0; const float dt = std::min (0.12f, t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = t; const int w = std::max (4, (int) (an / (float) C)), h = std::max (4, (int) (al / (float) C)); if (w != W || h != H) { W = w; H = h; px = (an - (float) (W * C)) / 2; py = (al - (float) (H * C)) / 2; g.assign ((size_t) W, 1.0f); granos.clear(); } size.assign ((size_t) (W * H), 0.0f); const float e = 0.35f + 0.65f * std::min (1.0f, std::pow (entra * 1.3f, 0.7f)); niv += (e - niv) * std::min (1.0f, dt * 10); fase += dt; if (fase > 6283.185f) fase -= 6283.185f;
        std::vector<float> cr ((size_t) W), come ((size_t) W); for (int x = 0; x < W; ++x) { const float m = curva (((float) x + 0.5f) / (float) W); auto& q = g[(size_t) x]; q += (m - q) * std::min (1.0f, dt * 16); } const auto ru = [] (float x, float s) { return std::sin (x * 3.1f + s) + 0.6f * std::sin (x * 7.3f - s * 1.7f) + 0.35f * std::sin (x * 15.7f + s * 2.3f); };
        for (int x = 0; x < W; ++x)
        {
            const float c = ((float) x + 0.5f) / (float) W, q = g[(size_t) x], z = c - pos, cer = std::exp (-z * z / 0.002f), atras = z <= 0 ? std::exp (z / 0.22f) : 0.0f, de = std::abs (g[(size_t) std::min (W - 1, x + 1)] - g[(size_t) std::max (0, x - 1)]) * 1.5f, cresta = 1 - (0.07f + 0.80f * q * (0.94f + 0.06f * std::sin (fase * 1.3f + c * 9))) - 0.022f * niv * ru (c * 6, fase * 2.1f) * (0.25f + q) - 0.05f * cer * niv * abierto - 0.025f * lejos * std::sin (c * 13 - fase * 2), cae = caida;
            for (int y = 0; y < H; ++y)
            {
                const float v = ((float) y + 0.5f) / (float) H, k = v - cresta + std::min (1.0f, de) * (0.05f * std::sin (v * 31 + fase * 2.2f + c * 50) + 0.035f * std::sin (v * 67 - fase * 3)), den = std::clamp (k / 0.02f, 0.0f, 1.0f); float s = den * (0.93f * std::exp (-std::max (0.0f, k) / cae) + (0.16f + 0.30f * (atras * 0.8f + cer)) * (0.75f + 0.25f * std::sin (c * 40 + v * 23 + fase * 3) * niv) + 0.10f * v);
                if (const float r = az (x * 131 + y, 5); r < 0.035f && v < 0.93f) { const float ti = std::sin (fase * 1.7f + r * 1795); s = std::max (s, (0.25f + 17 * r) * (0.35f + 0.65f * ti * ti) * (1 - std::min (1.0f, q * 1.15f)) * (1 - den)); }
                size[id (x, y)] = s;
            }
        }
        const float sube = abierto - abiertoAntes; abiertoAntes = abierto; const bool soplo = std::abs (viento - vientoAntes) > 0.5f; vientoAntes += (viento - vientoAntes) * 0.5f; const int nace = sube > 0.05f || soplo ? 12 : abierto > 0.75f && az (++semilla, 1) < 0.4f ? 2 : 0; for (int i = 0; i < nace && granos.size() < 260 && niv > 0.42f; ++i) { const int s = ++semilla; granos.push_back ({ pos * (float) W + (az (s, 2) + az (s, 3) - 1) * 7, (1 - 0.07f - 0.8f * abierto * az (s, 4)) * (float) H, (az (s, 5) + az (s, 6) - 1) * 16 + viento * 46, -6 - 24 * az (s, 7), 0, 0.5f + 0.7f * az (s, 8) }); }
        for (auto& p : granos) { p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 34 * dt; p.edad += dt; } granos.erase (std::remove_if (granos.begin(), granos.end(), [this] (const Grano& p) { return p.edad >= p.vida || p.y >= (float) H; }), granos.end());
        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float b = bay[(size_t) ((y & 3) * 4 + (x & 3))] / 16; auto& q = size[id (x, y)]; q = q > 0.04f + 0.05f * b ? std::clamp (q + (b - 0.5f) * 0.18f, 0.0f, 1.0f) : 0.0f; } for (const auto& p : granos) if (const int X = (int) p.x, Y = (int) p.y; X >= 0 && X < W && Y >= 0) size[id (X, Y)] = std::max (size[id (X, Y)], 0.15f + 0.75f * (1 - p.edad / p.vida)); return true;
    }
private:
    struct Grano { float x, y, vx, vy, edad, vida; }; size_t id (int x, int y) const { return (size_t) (y * W + x); } static float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    std::vector<float> g; std::vector<Grano> granos; float antes = 0, niv = 0.35f, fase = 0, abiertoAntes = 1, vientoAntes = 0; int semilla = 0;
};
}
