#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// La pantalla: una nube de polvo que se va lejos y regresa con el LFO. Cada grano va un poco mas atrasado que otro, asi que deja estela:
// lento viaja completa, rapido se estira por todo el camino, y si lo frenas se queda flotando. Se puede agarrar con el raton para moverla a mano.
namespace mmd
{
struct Marea
{
    static constexpr int kPuntos = 512; struct Look { std::array<float, 32> banda {}; std::array<float, kPuntos> hist {}; float t = 0, nivel = 0, hondo = 0, forma = 0, paneo = 0, lejos = 0, ahora = 0; bool mano = false; };      // hist[0] es lo mas nuevo, 120 por segundo
    int W = 0, H = 0, C = 3; float px = 0, py = 0; std::vector<float> size;
    bool dibuja (const Look& k, float an, float al, int base)
    {
        if (k.t < antes) antes = 0;
        dt = std::min (0.12f, k.t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = k.t; C = base; W = std::max (4, (int) (an / (float) C)); H = std::max (4, (int) (al / (float) C)); px = (an - (float) (W * C)) / 2; py = (al - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f); tinta.assign (size.size(), 0.0f); std::vector<float> den (size.size(), 0.0f);
        const float golpe = std::max (0.0f, k.nivel - niv); va (niv, k.nivel, 22, 5); va (ho, k.hondo, 8, 8); va (pa, k.paneo * k.hondo, 8, 8); flota += dt * (0.5f + 0.9f * niv); if (flota > 1000) flota -= 1000; for (size_t i = 0; i < 32; ++i) va (es[i], k.banda[i], 20, 6);
        const float w = (float) W, h = (float) H, gi = 0.45f * std::sin (flota * 0.13f), cx = w * 0.5f, cy = h * 0.52f, rx = std::cos (gi), ry = std::sin (gi); constexpr int n = 2500; const bool nuevo = polvo.size() != (size_t) n; if (nuevo) polvo.assign ((size_t) n, {}); const float f = std::exp (-34 * dt / 3);
        for (int i = 0; i < n; ++i)
        {
            auto& p = polvo[(size_t) i]; const float a0 = az (i, 1) * 6.2831853f, r = std::sqrt (az (i, 2)), u = 0.5f - 0.5f * std::cos (a0), b = u * 31, tau = az (i, 3) * az (i, 3) * 75, q = tau - std::floor (tau); const auto bi = (size_t) std::min (30.0f, b); const float e = es[bi] + (es[bi + 1] - es[bi]) * (b - (float) bi); const auto j = (size_t) tau; const float L = k.hist[j] + (k.hist[j + 1] - k.hist[j]) * q, P = k.hist[std::min<size_t> (kPuntos - 1, j + 30)];
            const float cerca = 0.5f + 0.5f * L * ho + 0.28f * (1 - ho), s = 0.27f + 0.62f * std::pow (std::clamp (cerca, 0.0f, 1.0f), 1.25f), a = a0 + flota * 0.10f, forma = 0.84f + 0.12f * std::sin (a0 * 2 + flota * 0.5f) + 0.10f * std::sin (a0 * 3 - flota * 0.7f) + 0.08f * std::sin (a0 * 5 + flota), sue = az (i, 4) < 0.20f ? 1.15f + 0.9f * az (i, 5) : 1.0f, R = r * forma * sue * (0.62f + 0.55f * niv * (0.4f + 0.6f * e));
            const float viaje = (0.46f - cerca) * w * 0.50f, tx = cx + viaje * rx + pa * P * w * 0.26f + std::cos (a) * R * w * 0.42f * s, ty = cy - viaje * (0.34f + ry * 0.5f) + std::sin (a) * R * h * 0.56f * s; if (nuevo) { p.x = tx; p.y = ty; }
            const float gx = std::sin (p.y * 0.15f + flota * 1.2f) + 0.7f * std::sin (p.y * 0.31f - flota * 0.9f), gy = std::cos (p.x * 0.13f - flota) + 0.7f * std::cos (p.x * 0.27f + flota * 0.8f); if (golpe > 0.08f && az (i, 6) < 0.35f) { const float m = golpe * h * 9.0f * az (i + (int) (flota * 9), 7); p.vx += std::cos (a) * m; p.vy += std::sin (a) * m; } for (int z = 0; z < 3; ++z) { const float d = dt / 3; p.vx += ((tx - p.x) * 1100 + gx * 170) * d; p.vy += ((ty - p.y) * 1100 + gy * 170) * d; p.vx *= f; p.vy *= f; p.x += p.vx * d; p.y += p.vy * d; } const int X = (int) std::floor (p.x), Y = (int) std::floor (p.y); if (dentro (X, Y)) den[id (X, Y)] += 1;
        }
        nube (den); static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (const float q = tinta[id (x, y)]; q > 0) { const int l = (int) std::floor (std::min (1.0f, q) * 3.4f + (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16 * 0.96f - 0.4f); size[id (x, y)] = l <= 0 ? 0.09f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }
        return true;
    }

private:
    void nube (const std::vector<float>& den)                                         // el polvo suelto son puntos; donde se junta mucho, se vuelve cuerpo con sombra
    {
        constexpr int R = 4; static constexpr float ge[R + 1] = { 0.200f, 0.176f, 0.121f, 0.065f, 0.027f }; paso.assign (size.size(), 0.0f); suma.assign (size.size(), 0.0f);
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { float v = 0; for (int a = -R; a <= R; ++a) if (x + a >= 0 && x + a < W) v += std::min (3.0f, den[id (x + a, y)]) * ge[std::abs (a)]; paso[id (x, y)] = v; }
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { float v = 0; for (int a = -R; a <= R; ++a) if (y + a >= 0 && y + a < H) v += paso[id (x, y + a)] * ge[std::abs (a)]; suma[id (x, y)] = v; }
        auto en2 = [&] (int x, int y) { return dentro (x, y) ? suma[id (x, y)] : 0.0f; };
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float s = suma[id (x, y)], q = den[id (x, y)]; const float luz = std::clamp (((en2 (x + 2, y) - en2 (x - 2, y)) + (en2 (x, y + 2) - en2 (x, y - 2)) * 1.2f) * 0.24f, -0.26f, 0.30f) - 0.42f * (((float) x / (float) W - 0.5f) + ((float) y / (float) H - 0.5f)), junto = suave ((s - 0.50f) / 0.45f); if (junto > 0.02f && (q > 0 || az (x * 131 + y, 12) < junto)) tinta[id (x, y)] = std::clamp (0.20f + 0.15f * std::min (2.4f, s) - luz + 0.25f * (std::min (2.0f, q) - 0.8f), 0.05f, 1.0f); else if (q > 0) size[id (x, y)] = az (x * 131 + y, 13) < 0.25f + s * 0.5f ? 0.56f : 0.24f; }
    }
    struct Mota { float x = 0, y = 0, vx = 0, vy = 0; }; std::vector<Mota> polvo; std::vector<float> tinta, paso, suma; std::array<float, 32> es {}; float antes = 0, dt = 0, flota = 0, niv = 0, ho = 0, pa = 0;
    size_t id (int x, int y) const { return (size_t) (y * W + x); } bool dentro (int x, int y) const { return x >= 0 && x < W && y >= 0 && y < H; }
    void va (float& a, float b, float s, float j) const { a += (b - a) * std::min (1.0f, dt * (b > a ? s : j)); } static float suave (float t) { t = std::clamp (t, 0.0f, 1.0f); return t * t * (3 - 2 * t); } static float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
};
}
