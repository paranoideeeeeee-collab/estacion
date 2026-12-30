#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// La pantalla: cada nota es un bloque de pixeles que cae, se apila y se desmorona. El primer pulso cae derecho y pesado,
// el segundo baja a escalones y se va de lado, y el ruido llueve en granos. Lo agudo va a la derecha. Una sola tinta, cuadritos, tramado 4x4.
namespace pxp
{
struct Escombro
{
    int W = 0, H = 0, C = 3; float px = 0, py = 0; std::vector<float> size;
    void cae (int nota, float fuerza, int voces) { for (int v = 0; v < 3; ++v) if (voces >> v & 1 && bloques.size() < 40) bloques.push_back ({ nota, v, fuerza, true, ++semilla }); }
    void suelta (int nota) { for (auto& b : bloques) if (b.nota == nota) b.abajo = false; }
    bool dibuja (float t, float nivel, float an, float al)
    {
        if (t < antes) antes = 0; const float dt = std::min (0.12f, t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = t; const int w = std::max (4, (int) (an / (float) C)), h = std::max (4, (int) (al / (float) C)); if (w != W || h != H) { W = w; H = h; px = (an - (float) (W * C)) / 2; py = (al - (float) (H * C)) / 2; pila.assign ((size_t) (W * H), {}); bloques.clear(); } size.assign ((size_t) (W * H), 0.0f); tinta.assign (size.size(), 0.0f); niv += (nivel - niv) * std::min (1.0f, dt * (nivel > niv ? 24.0f : 6.0f)); flota += dt; if (flota > 2000) flota -= 2000;
        for (auto& b : bloques) mueve (b, dt); bloques.erase (std::remove_if (bloques.begin(), bloques.end(), [] (const Bloque& b) { return b.fin; }), bloques.end()); arena (dt); polvo (dt);
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (const auto& c = pila[id (x, y)]; c.q > 0) tinta[id (x, y)] = std::max (tinta[id (x, y)], c.q * std::min (1.0f, c.vida * 1.1f)); for (const auto& b : bloques) pinta (b);
        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (const float q = tinta[id (x, y)]; q > 0.02f) { const int l = (int) std::floor (std::min (1.0f, q) * 3.2f + (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16 * 0.96f); size[id (x, y)] = l <= 0 ? 0.0f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }
        for (const auto& g : granos) if (const int X = (int) std::floor (g.x), Y = (int) std::floor (g.y); dentro (X, Y)) size[id (X, Y)] = std::max (size[id (X, Y)], g.t); return true;
    }
private:
    struct Bloque { int nota = 60, voz = 0; float fuerza = 1; bool abajo = false; int s = 0; float x = 0, y = -99, w = 0, h = 0, vy = 0, reloj = 0, edad = 0; bool fin = false; }; struct Celda { float q = 0, vida = 0, pega = 0, quieta = 0; }; struct Grano { float x = 0, y = 0, vx = 0, vy = 0, t = 0.24f, vida = 0; bool pesa = false; };
    void mueve (Bloque& b, float dt)
    {
        const float an = (float) W; if (b.y < -90) { const float u = std::clamp (((float) b.nota - 30) / 66, 0.0f, 1.0f); b.w = std::max (6.0f, an * (b.voz == 1 ? 0.17f : 0.21f) * (0.75f + 0.7f * az (b.s, 1)) * (1.25f - 0.5f * u)); b.h = 3 + std::round (4.6f * b.fuerza * (0.6f + 0.6f * az (b.s, 2))); b.x = std::clamp (u * an - b.w * 0.5f + (az (b.s, 3) - 0.5f) * an * 0.10f + (b.voz == 1 ? an * 0.05f : 0.0f), 0.0f, an - b.w); b.y = -b.h + 1; }
        b.edad += dt; if (b.voz == 2) { const int n = (int) ((10 + 24 * b.fuerza) * dt * 9 * std::exp (-b.edad * 7)) + (b.edad < 0.04f ? 6 : 0); for (int i = 0; i < n && granos.size() < 900; ++i) { const int k = b.s * 977 + (int) (b.edad * 997) * 31 + i; granos.push_back ({ b.x - an * 0.05f + az (k, 4) * (b.w + an * 0.10f), -az (k, 5) * 5, (az (k, 6) - 0.5f) * 9, 12 + 30 * az (k, 7), az (k, 8) < 0.22f ? 1.0f : az (k, 8) < 0.6f ? 0.56f : 0.24f, 9, true }); } if (b.edad > 0.55f) b.fin = true; return; }
        const int antesY = (int) std::floor (b.y); if (b.voz == 0) { b.vy = std::min (74.0f, b.vy + (b.abajo && b.edad < 0.5f ? 30.0f : 150.0f) * dt); b.y += b.vy * dt; } else { b.reloj += dt; const float paso = b.abajo ? 0.10f : 0.055f; while (b.reloj > paso) { b.reloj -= paso; b.y += 2; b.x = std::clamp (b.x + (b.s & 1 ? 1.0f : -1.0f), 0.0f, an - b.w); } }
        for (int y = antesY; y <= (int) std::floor (b.y); ++y) if (topa (b, y)) { b.y = (float) y; asienta (b); return; }
    }
    bool topa (const Bloque& b, int y) const { const int f = y + (int) b.h; if (f >= H) return true; if (f < 0) return false; int n = 0; for (int x = (int) b.x; x < (int) (b.x + b.w); ++x) n += dentro (x, f) && pila[id (x, f)].q > 0.05f && pila[id (x, f)].quieta > 0.20f; return n > (int) (b.w * 0.24f); }
    float tono (const Bloque& b, int i, int j) const { const float u = ((float) i + 0.5f) / b.w, v = ((float) j + 0.5f) / b.h, orilla = std::min ({ u, 1 - u }) * b.w; float q = 0.34f + 0.52f * v + 0.18f * u + 0.16f * niv; if (orilla < 1.6f && az (i * 31 + j, b.s) < 0.45f) q = 0; if (j == 0 && az (i, b.s + 9) < 0.55f) q *= 0.35f; if (az (i * 7 + j * 131, b.s + 3) < 0.05f) q *= 0.3f; return std::min (1.0f, q); }
    void pinta (const Bloque& b) { if (b.voz == 2) return; const int Y = (int) std::floor (b.y), X = (int) b.x; for (int j = 0; j < (int) b.h; ++j) for (int i = 0; i < (int) b.w; ++i) if (dentro (X + i, Y + j)) tinta[id (X + i, Y + j)] = std::max (tinta[id (X + i, Y + j)], tono (b, i, j)); }
    void asienta (Bloque& b)
    {
        b.fin = true; const int Y = (int) std::floor (b.y), X = (int) b.x; if (Y < 3) { for (int x = std::max (0, X); x < std::min (W, X + (int) b.w); ++x) for (int y = 0; y < H; ++y) { auto& c = pila[id (x, y)]; c.pega = 0; c.vida *= 0.55f; } } else for (int j = 0; j < (int) b.h; ++j) for (int i = 0; i < (int) b.w; ++i) { const int x = X + i, y = Y + j; if (! dentro (x, y) || pila[id (x, y)].q > 0.05f) continue; const float q = tono (b, i, j); if (q > 0) pila[id (x, y)] = { q, 1.5f + 2.0f * az (x * 17 + y, b.s), (0.35f + 2.4f * az (x / 2 * 5 + y / 2 * 3, b.s + 7)) * std::min (1.0f, 0.25f + 0.25f * std::min ((float) i, b.w - 1 - (float) i)), 0.3f }; }
        for (int i = 0; i < 10 + (int) (b.fuerza * 12) && granos.size() < 900; ++i) { const float l = az (i, b.s + 20) < 0.5f ? -1.0f : 1.0f; granos.push_back ({ (float) X + (l < 0 ? 0 : b.w), (float) Y + b.h - 1, l * (6 + 34 * az (i, b.s + 21)), -(6 + 26 * az (i, b.s + 22)), 0.24f + 0.32f * (float) (i % 2), 0.9f + az (i, b.s + 23), false }); }
    }
    void arena (float dt)                                                             // cada cuadrito aguanta un ratito y luego se cae; los viejos se borran
    {
        int n = 0; for (const auto& c : pila) n += c.q > 0; const float lleno = (float) n / (float) std::max (1, W * H), gasta = dt * (0.55f + 9.0f * lleno * lleno); ++cuadro;
        for (int y = H - 1; y >= 0; --y) for (int k = 0; k < W; ++k) { const int x = cuadro & 1 ? k : W - 1 - k; auto& c = pila[id (x, y)]; if (c.q <= 0) continue; c.vida -= gasta; c.quieta += dt; if (c.vida <= 0) { if (granos.size() < 700 && az (x + cuadro, y) < 0.10f) granos.push_back ({ (float) x, (float) y, (az (x, cuadro) - 0.5f) * 5, -2 - 5 * az (y, cuadro), 0.24f, 0.8f, false }); c = {}; continue; } if (y + 1 >= H) continue; if (pila[id (x, y + 1)].q > 0) { if (c.pega > 0) { c.pega -= dt * 0.5f; continue; } const int l = az (x * 3 + y, cuadro) < 0.5f ? -1 : 1; if (az (x + y * 7, cuadro + 5) < 0.22f && dentro (x + l, y + 1) && pila[id (x + l, y + 1)].q <= 0 && pila[id (x + l, y)].q <= 0) { c.quieta = 0; std::swap (pila[id (x + l, y + 1)], c); } continue; } if ((c.pega -= dt) > 0) continue; c.quieta = 0; const int b = y + 2 < H && pila[id (x, y + 2)].q <= 0 ? 2 : 1; std::swap (pila[id (x, y + b)], c); }
    }
    void polvo (float dt)
    {
        if (granos.size() < 34 && az (cuadro, 77) < 0.5f) granos.push_back ({ az (cuadro, 78) * (float) W, az (cuadro, 79) * (float) H * 0.8f, (az (cuadro, 80) - 0.5f) * 2.5f, 1 + 2.5f * az (cuadro, 81), 0.24f, 3 + 4 * az (cuadro, 82), false });          // polvito suelto, siempre hay un poco
        for (auto& g : granos) { g.vida -= dt; g.vy += (g.pesa ? 90 : g.vida < 2.9f && g.vy < 0 ? 60 : 0) * dt; g.x += g.vx * dt; g.y += g.vy * dt; const int X = (int) std::floor (g.x), Y = (int) std::floor (g.y); if (g.pesa) { if (X < 0 || X >= W) g.vida = 0; else if (Y + 1 >= H || (dentro (X, Y + 1) && pila[id (X, Y + 1)].q > 0.05f && pila[id (X, Y + 1)].quieta > 0.1f)) { if (dentro (X, Y)) pila[id (X, Y)] = { g.t > 0.8f ? 0.85f : 0.45f, 0.35f + 0.5f * az (X, Y + cuadro), 0, 0 }; g.vida = 0; } } else if (Y >= H || X < 0 || X >= W) g.vida = 0; }
        granos.erase (std::remove_if (granos.begin(), granos.end(), [] (const Grano& g) { return g.vida <= 0; }), granos.end());
    }
    size_t id (int x, int y) const { return (size_t) (y * W + x); } bool dentro (int x, int y) const { return x >= 0 && x < W && y >= 0 && y < H; } static float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    std::vector<Bloque> bloques; std::vector<Celda> pila; std::vector<Grano> granos; std::vector<float> tinta; float antes = 0, niv = 0, flota = 0; int semilla = 0, cuadro = 0;
};
}
