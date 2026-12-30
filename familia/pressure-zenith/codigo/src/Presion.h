#pragma once
#include "Motor.h"

// La pantalla: polvo que la presion jala hacia el centro desde todos lados. Sin comprimir anda suelto; mientras mas aprieta, mas denso y con mas cuerpo.
// Cada golpe avienta el de su zona (graves, medios o agudos) y la presion lo regresa.

namespace pzn
{
struct Presion
{
    struct Look { std::array<float, 32> banda {}; float t = 0, nivel = 0, hondo = 0, golpe = 0, lado = 0; std::array<float, 3> entra {}, sale {}, gana {}; };      // entra y sale de 0 a 1; gana en dB; lado de 0 a 1
    int W = 0, H = 0, C = 3; float px = 0, py = 0; std::vector<float> size; void olvida() { W = 0; }

    bool dibuja (const Look& k, float an, float al, int base)
    {
        if (k.t < antes) antes = 0;
        dt = std::min (0.12f, k.t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = k.t; C = base; W = std::max (4, (int) (an / (float) C)); H = std::max (4, (int) (al / (float) C)); px = (an - (float) (W * C)) / 2; py = (al - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f); tinta.assign (size.size(), 0.0f);
        for (size_t b = 0; b < 3; ++b) { golpeA[b] = std::max (0.0f, k.entra[b] - en[b]); va (en[b], k.entra[b], 26, 6); va (sa[b], k.sale[b], 22, 6); } for (size_t i = 0; i < 32; ++i) va (es[i], k.banda[i], 20, 6); va (ho, k.hondo, 8, 8); va (la, k.lado, 30, 9); flota += dt * (0.5f + 0.9f * k.nivel); if (flota > 1000) flota -= 1000;
        enjambre(); static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (const float q = tinta[id (x, y)]; q > 0) { const int l = (int) std::floor (std::min (1.0f, q) * 3.4f + (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16 * 0.96f - 0.4f); size[id (x, y)] = l <= 0 ? 0.09f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }
        return true;
    }

private:
    void enjambre()
    {
        const float w = (float) W, h = (float) H; constexpr int n = 2400; if (polvo.size() != (size_t) n) { polvo.resize ((size_t) n); for (int i = 0; i < n; ++i) polvo[(size_t) i] = { az (i, 1) * w, az (i, 2) * h, 0, 0, 0, 0 }; } std::vector<float> den (size.size(), 0.0f); const float jala = 14 + 75 * ho + 80 * la, roce = std::exp (-(2.4f + 3.0f * ho) * dt), giro = flota * 0.22f;
        for (int i = 0; i < n; ++i)
        {
            auto& p = polvo[(size_t) i]; const float a = az (i, 1) * 6.2831853f, u = 0.5f - 0.5f * std::cos (a), f = zona (en, u) * (0.35f + 0.65f * esp (u)), s = zona (sa, u) * (0.7f + 0.3f * esp (u)), r = std::sqrt (az (i, 2)), forma = 0.84f + 0.11f * std::sin (a * 2 + flota * 0.53f) + 0.09f * std::sin (a * 3 - flota * 0.71f) + 0.08f * std::sin (a * 5 + flota * 0.97f) + 0.05f * std::sin (a * 8 - flota * 1.3f), fuera = az (i, 4) < 0.24f ? 1.18f + (0.95f + 0.5f * s) * az (i, 3) * az (i, 3) : 1.0f, R = r * forma * fuera * ((0.62f + 0.55f * f) * (1 - ho) + (0.33f + 0.17f * s) * ho) * (1 - 0.40f * la), hx = w * 0.5f + std::cos (a + giro) * R * w * 0.60f, hy = h * 0.5f + std::sin (a + giro) * R * h * 0.72f;
            const float cx = std::sin (p.y * 0.15f + flota * 1.2f) + 0.7f * std::sin (p.y * 0.31f - flota * 0.9f), cy = std::cos (p.x * 0.13f - flota) + 0.7f * std::cos (p.x * 0.27f + flota * 0.8f); p.vx += ((hx - p.x) * jala + cx * (60 + 90 * ho)) * dt; p.vy += ((hy - p.y) * jala + cy * (60 + 90 * ho)) * dt; const float pega = golpeA[(size_t) std::min (2, (int) (u * 3))]; if (pega > 0.05f && az (i, 7) < 0.4f) { const float m = pega * h * (5.0f + 2 * ho) * az (i + (int) (flota * 9), 9); p.vx += std::cos (a + giro) * m; p.vy += std::sin (a + giro) * m; } p.vx *= roce; p.vy *= roce; p.x += p.vx * dt; p.y += p.vy * dt; const int X = (int) std::floor (p.x), Y = (int) std::floor (p.y); if (dentro (X, Y)) den[id (X, Y)] += 1;
        }
        nube (den);
    }
    void nube (const std::vector<float>& den)                                         // el polvo suelto son puntos; donde se junta mucho, se vuelve cuerpo con sombra
    {
        constexpr int R = 4; static constexpr float ge[R + 1] = { 0.200f, 0.176f, 0.121f, 0.065f, 0.027f }; paso.assign (size.size(), 0.0f); suma.assign (size.size(), 0.0f);
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { float v = 0; for (int a = -R; a <= R; ++a) if (x + a >= 0 && x + a < W) v += std::min (3.0f, den[id (x + a, y)]) * ge[std::abs (a)]; paso[id (x, y)] = v; }
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { float v = 0; for (int a = -R; a <= R; ++a) if (y + a >= 0 && y + a < H) v += paso[id (x, y + a)] * ge[std::abs (a)]; suma[id (x, y)] = v; }
        auto en2 = [&] (int x, int y) { return dentro (x, y) ? suma[id (x, y)] : 0.0f; };
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float s = suma[id (x, y)], q = den[id (x, y)]; const float luz = std::clamp (((en2 (x + 2, y) - en2 (x - 2, y)) + (en2 (x, y + 2) - en2 (x, y - 2)) * 1.2f) * 0.24f, -0.26f, 0.30f) - 0.42f * (((float) x / (float) W - 0.5f) + ((float) y / (float) H - 0.5f)), junto = suave ((s - 0.50f) / 0.45f); if (junto > 0.02f && (q > 0 || az (x * 131 + y, 12) < junto)) tinta[id (x, y)] = std::clamp (0.20f + 0.15f * std::min (2.4f, s) - luz + 0.25f * (std::min (2.0f, q) - 0.8f), 0.05f, 1.0f); else if (q > 0) size[id (x, y)] = az (x * 131 + y, 13) < 0.25f + s * 0.5f ? 0.56f : 0.24f; }
    }
    struct Mota { float x = 0, y = 0, vx = 0, vy = 0, vida = 0, g = 0; };
    std::vector<Mota> polvo; std::array<float, 3> en {}, sa {}, golpeA {}; std::array<float, 32> es {}; std::vector<float> tinta, paso, suma; float antes = 0, dt = 0, flota = 0, ho = 0, la = 0;
    void va (float& a, float b, float s, float j) const { a += (b - a) * std::min (1.0f, dt * (b > a ? s : j)); } size_t id (int x, int y) const { return (size_t) (y * W + x); } bool dentro (int x, int y) const { return x >= 0 && x < W && y >= 0 && y < H; }
    static float zona (const std::array<float, 3>& z, float u) { const float a = suave ((u - 0.14f) / 0.36f), b = suave ((u - 0.50f) / 0.36f); return z[0] * (1 - a) + z[1] * (a - b) + z[2] * b; } float esp (float u) const { const float f = std::clamp (u * 31, 0.0f, 30.99f); const auto i = (size_t) f; return es[i] + (es[i + 1] - es[i]) * (f - (float) i); }
    static float suave (float t) { t = std::clamp (t, 0.0f, 1.0f); return t * t * (3 - 2 * t); } static float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
};
}
