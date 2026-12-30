#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// La pantalla: tres cielos abstractos hechos de polvo. Una sola tinta, cuadritos, tramado Bayer de 4x4.
// Cada celda pertenece a una frecuencia (u: 0 grave, 1 aguda). Cut deshace el polvo desde lo agudo; Crush agranda los pixeles y vuelve escalones el degradado.
namespace bdt
{
struct Cielo
{
    enum { Velo, Orbitas, Ocaso, kCuantos };
    struct Look { std::array<float, 32> banda {}; float t = 0, nivel = 0, a = 0; bool crush = true; };

    int W = 0, H = 0, C = 4; float px = 0, py = 0; std::vector<float> size;          // el cuadro: tamano de cada cuadrito, de 0 a 1
    int figura = Velo;

    void olvida() { W = 0; }
    void cambia (int f, bool ya = false) { if (f == figura) return; previa = figura; figura = f; paso = ya ? 1.0f : 0.0f; if (ya) for (auto& p : polvo) p.vida = 0; }

    bool dibuja (const Look& k, float ancho, float alto, int base)                  // regresa true si hay un cuadro nuevo
    {
        cr += ((k.crush ? k.a : 0.0f) - cr) * 0.35f; if (k.t < antes) antes = 0;
        const float dt = std::min (0.15f, k.t - antes), cada = 1 / (26 - 14 * cr); if (dt < cada && W > 0) return false; antes = k.t;
        C = base + (int) std::lround (std::pow (cr, 1.2f) * (float) base * 1.25f); W = std::max (4, (int) (ancho / (float) C)); H = std::max (3, (int) (alto / (float) C)); px = (ancho - (float) (W * C)) / 2; py = (alto - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f); tono.assign (size.size(), -1.0f);
        se += ((k.crush ? 0.0f : k.a) - se) * std::min (1.0f, dt * 10); paso = std::min (1.0f, paso + dt * 2.6f);
        for (size_t i = 0; i < 32; ++i) b[i] += (k.banda[i] * std::min (1.0f, k.nivel * 2) - b[i]) * std::min (1.0f, dt * (k.banda[i] > b[i] ? 18.0f : 6.0f));
        pulso += (k.nivel - pulso) * std::min (1.0f, dt * (k.nivel > pulso ? 16.0f : 5.0f)); giro += dt * (0.55f + 1.1f * pulso); if (giro > 6283.1853f) giro -= 6283.1853f;

        const float R = std::min (ancho, alto) / 2, cx = ancho / 2, cy = alto / 2, queda = se < 0.005f ? 2.0f : 1.05f - 0.98f * se;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        {
            const float X = (px + ((float) x + 0.5f) * (float) C - cx) / R, Y = (py + ((float) y + 0.5f) * (float) C - cy) / R; const int f = paso < 1 && hs (x + 31, y * 5 + 2) > paso ? previa : figura; float u = 0, q = f == Velo ? velo (X, Y, u) : f == Orbitas ? orbitas (X, Y, u) : ocaso (X, Y, u);
            if (cr > 0.02f) { const float esc = 9 - 6.6f * std::min (1.0f, cr * 1.1f); q += (std::round (q * esc) / esc - q) * std::min (1.0f, cr * 3); }          // menos bits: el degradado se hace escalones
            if (q <= 0) continue; const float ido = ss (queda - 0.10f, queda + 0.10f, u); if (ido > 0 && hs (x * 3 + 1, y * 7 + (int) (k.t * 6)) < ido) continue; tono[(size_t) (y * W + x)] = std::min (1.0f, q);
        }

        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; const int br = (int) (k.t * 9);
        for (int y = 0; y < H; ++y)
        {
            int co = 0; if (cr > 0.15f && hs (y, br) < cr * 0.24f * pulso) co = (int) std::lround ((hs (y + 99, br) - 0.5f) * 5);                              // renglones que brincan
            for (int x = 0; x < W; ++x) { const int sx = x + co; if (sx < 0 || sx >= W) continue; const float q = tono[(size_t) (y * W + sx)]; if (q < 0) continue; const int l = (int) std::floor (q * 1.04f * 3 + (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16 * 0.96f); size[(size_t) (y * W + x)] = cr > 0.45f ? (l >= 3 ? 1.0f : l == 2 ? 0.62f : l == 1 ? 0.22f : 0.0f) : l <= 0 ? 0.0f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }
        }
        vuela (dt, k.t, R, cx, cy, std::clamp (queda, 0.05f, 1.0f), br); return true;
    }

private:
    struct Mota { float x = 0, y = 0, vx = 0, vy = 0, an = 0, ro = 0, vr = 0, va = 0, vida = 0, toda = 1; bool orbita = false; };
    std::array<Mota, 200> polvo {}; std::array<float, 32> b {}; std::vector<float> tono; float antes = 0, cr = 0, se = 0, giro = 0, pulso = 0, paso = 1; int cual = 0, previa = Velo;

    static float hs (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    static float ss (float a, float c, float v) { v = std::clamp ((v - a) / (c - a), 0.0f, 1.0f); return v * v * (3 - 2 * v); }
    static float ns (float x, float y) { const float fx = std::floor (x), fy = std::floor (y); const int a = (int) fx, c = (int) fy; auto s = [] (float t) { return t * t * (3 - 2 * t); }; const float u = s (x - fx), v = s (y - fy), p = hs (a, c) + (hs (a + 1, c) - hs (a, c)) * u, q = hs (a, c + 1) + (hs (a + 1, c + 1) - hs (a, c + 1)) * u; return p + (q - p) * v; }
    static float fb (float a, float c) { return ns (a, c) * 0.55f + ns (a * 2.1f + 7, c * 2.1f - 3) * 0.29f + ns (a * 4.3f - 5, c * 4.3f + 9) * 0.16f; }
    float banda (float u) const { u = std::clamp (u, 0.0f, 0.999f) * 31; const auto i = (size_t) u; return b[i] + (b[i + 1] - b[i]) * (u - (float) i); }

    float velo (float X, float Y, float& u) const                                   // polvo que fluye y se pliega: graves a la izquierda, agudos a la derecha
    {
        const float t = giro * 0.55f, wx = fb (X * 1.3f + 11 + t * 0.45f, Y * 1.3f + 4), wy = fb (X * 1.3f - 6, Y * 1.3f + 21 - t * 0.38f); u = std::clamp (0.5f + 0.46f * X + 0.10f * (wy - 0.5f), 0.0f, 1.0f);
        const float n = fb (X * 1.05f + 2.6f * (wx - 0.5f) + 40 + t * 0.12f, Y * 1.5f + 3.0f * (wy - 0.5f) + 17), pliegue = 1 - std::abs (2 * n - 1), cu = Y * 0.9f + 0.34f * std::sin (X * 1.9f + t * 1.1f) + 0.5f * (wx - 0.5f), manto = std::exp (-cu * cu * (3.6f - 1.7f * banda (u) - 0.6f * pulso));
        const float q = (manto * (0.12f + 1.25f * std::pow (pliegue, 2.6f)) + 0.30f * manto * banda (u) - 0.10f) * (1 - ss (0.88f, 1.12f, std::abs (X))); return q < 0.04f ? 0.0f : q;
    }
    float orbitas (float X, float Y, float& u) const                                // estelas alrededor de un vacio: graves adentro, agudos afuera
    {
        const float rol = -0.42f + 0.10f * std::sin (giro * 0.19f), c = std::cos (rol), s = std::sin (rol), A = X * c - Y * s, B = X * s + Y * c, inc = 0.62f + 0.10f * std::sin (giro * 0.27f), an = std::atan2 (B / inc, A), ro = std::sqrt (A * A + B * B / (inc * inc)) * (1 + 0.035f * std::sin (an * 2 + giro) + 0.03f * std::sin (an * 3 - giro * 0.7f)); u = std::clamp ((ro - 0.24f) / 0.98f, 0.0f, 1.0f);
        const float f = u * 4.2f + an * 0.32f / 6.2831853f, k0 = std::floor (f), fr = f - k0; float suma = 0;
        for (int e = 0; e < 2; ++e) { const float n = k0 + (float) e, dd = fr - (float) e, a2 = (an - giro * 1.7f / (0.6f + 0.28f * n) + n * 2.1f) / 6.2831853f, cola = std::pow (a2 - std::floor (a2), 1.5f); suma += std::exp (-dd * dd * (7.5f - 3.5f * cr)) * (0.14f + 0.10f * cr + (0.85f + 0.85f * banda (n / 4.2f)) * cola); }
        const float q = suma * ss (0.02f, 0.14f, u) * (1 - ss (0.82f, 1.0f, u)); return q < 0.05f ? 0.0f : q;
    }
    float ocaso (float X, float Y, float& u) const                                  // el degradado del cielo: graves junto a la luz, agudos arriba
    {
        const float lx = X - 0.16f * std::sin (giro * 0.33f), ly = Y - 0.86f, onda = 0.10f * std::sin (X * 2.3f + giro * 0.7f) + 0.06f * std::sin (X * 5.1f - giro * 1.1f), d = std::sqrt (lx * lx * 0.50f + ly * ly) + onda * (0.4f + 0.6f * (0.86f - Y)); u = std::clamp ((d - 0.18f) / 1.68f, 0.0f, 1.0f);
        const float capa = 0.5f + 0.5f * std::sin (d * 10.5f - giro * 2.0f); return 0.02f + 0.78f * ss (0.06f, 1.0f, u) + (capa - 0.5f) * (0.26f + 0.62f * banda (u)) * ss (0.10f, 0.34f, u);
    }

    void vuela (float dt, float t, float R, float cx, float cy, float orilla, int br)                                                                          // polvo suelto que se desprende de la orilla
    {
        const int nacen = (se > 0.01f ? (int) (dt * (30 + 240 * pulso)) + (hs (br, 3) < 0.6f) : 0) + (hs (br, 8) < 0.25f);
        for (int i = 0; i < nacen; ++i)
        {
            cual = (cual + 1) & 0xfffff; auto& p = polvo[(size_t) cual % polvo.size()]; const float v = hs (cual, 3), w = hs (cual, 2); p = {}; p.toda = p.vida = 0.9f + 1.5f * hs (cual, 5); p.orbita = figura == Orbitas;
            if (figura == Ocaso) { const float an = 3.14159f * (0.12f + 0.76f * w), d = 0.18f + 1.68f * orilla; p.x = std::cos (an) * d * 1.3f * R; p.y = (0.86f - std::sin (an) * d) * R; p.vx = R * 0.12f * (v - 0.5f); p.vy = -R * (0.05f + 0.25f * v); }
            else if (figura == Orbitas) { p.an = 6.2831853f * w; p.ro = 0.24f + 0.98f * orilla * (0.94f + 0.12f * v); p.vr = 0.06f + 0.22f * v; p.va = 0.8f; }
            else { p.x = (orilla * 2.1f - 1.05f) * R; p.y = R * (w - 0.5f) * 1.1f; p.vx = R * (0.10f + 0.40f * v); p.vy = -R * 0.3f * (hs (cual, 4) - 0.4f); }
        }
        for (auto& p : polvo) if (p.vida > 0)
        {
            p.vida -= dt; float X, Y;
            if (p.orbita) { p.ro += p.vr * dt; p.an += p.va * dt / std::max (0.25f, p.ro); const float c = std::cos (-0.42f), s = std::sin (-0.42f), A = p.ro * std::cos (p.an), B = p.ro * std::sin (p.an) * 0.62f; X = (A * c + B * s) * R; Y = (-A * s + B * c) * R; }
            else { p.vy += R * 0.3f * std::sin (t * 2.1f + p.x * 0.05f) * dt; p.vx += R * 0.2f * std::sin (t * 1.6f + p.y * 0.05f) * dt; p.x += p.vx * dt; p.y += p.vy * dt; X = p.x; Y = p.y; }
            const int x = (int) std::floor ((X + cx - px) / (float) C), y = (int) std::floor ((Y + cy - py) / (float) C); if (x >= 0 && x < W && y >= 0 && y < H) { auto& s = size[(size_t) (y * W + x)]; s = std::max (s, 0.10f + 0.60f * std::max (0.0f, p.vida / p.toda)); }
        }
    }
};
}
