#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

// Comp Zenith (antes Pressure Zenith): compresor de tres zonas que aplasta lo fuerte y sube lo bajito a la vez, sin freno. Sin retraso: no espera a ver lo que viene.
// Dirt ensucia solo mientras aprieta; si no aplasta nada, el sonido queda limpio.
// Las zonas se separan de verdad (24 dB por octava): lo que se sube en una no se cuela a la otra. En reposo el sonido pasa exactamente igual.
namespace pzn
{
struct Ajustes { float hondo = 1, tiempo = 1, entra = 0, inclina = 0, mugre = 0, salida = 0, zona[3] = { 0, 0, 0 }; };          // tiempo multiplica ataque y suelta; entrada, salida y zonas en dB; inclina: -1 solo sube lo bajito, 1 solo aplasta lo fuerte
class Motor
{
public:
    std::array<std::atomic<float>, 3> vEntra {}, vSale {}, vGana {};          // para la pantalla: nivel de cada zona en dB y cuanto la mueve
    void prepara (double r) { sr = r; g1 = std::tan (kPi * 130 / (float) r); g2 = std::tan (kPi * std::min (2600.0f, (float) r * 0.4f) / (float) r); limpia(); arranca = true; }
    void limpia() { for (auto& c : det) for (auto& s : c) s = {}; for (int b = 0; b < 3; ++b) { env[b] = -90; gan[b] = pot[b] = 0; } for (auto& s : sucio) s = {}; aprieta = 0; }
    void ajusta (const Ajustes& a) { q = a; }
    void process (float* const* x, int canales, int n)
    {
        if (arranca) { arranca = false; entro = q.hondo > 0 ? 1.0f : 0.0f; hondo = q.hondo; ent = q.entra; inc = q.inclina; mug = q.mugre; sal = q.salida; for (int b = 0; b < 3; ++b) zo[b] = q.zona[b]; }
        static constexpr float kAt[3] = { 32, 14, 7 }, kSu[3] = { 210, 170, 110 }, kAlto[3] = { -36, -34, -39 }, kBajo[3] = { -40, -41, -42 }, kSube[3] = { 21, 18, 21 }, kTope[3] = { 24, 30, 32 }; float at[3], su[3]; for (int b = 0; b < 3; ++b) { at[b] = coef (kAt[b] * q.tiempo); su[b] = coef (kSu[b] * q.tiempo); }
        const float ks = coef (15), kg = coef (1.2f), kq = coef (6), kf = coef (8); float pe[3] = { 0, 0, 0 }, ps[3] = { 0, 0, 0 };
        for (int i = 0; i < n; ++i)
        {
            hondo += (q.hondo - hondo) * ks; ent += (q.entra - ent) * ks; inc += (q.inclina - inc) * ks; mug += (q.mugre - mug) * ks; sal += (q.salida - sal) * ks; for (int b = 0; b < 3; ++b) zo[b] += (q.zona[b] - zo[b]) * ks; float niv[3] = { 0, 0, 0 }, z[2][3]; const float ge = lin (ent), arriba = 1 - std::max (0.0f, inc), abajo = 1 + std::min (0.0f, inc);
            for (int c = 0; c < canales; ++c) { if (! std::isfinite (x[c][i])) x[c][i] = 0; x[c][i] *= ge; parte (det[(size_t) c], x[c][i], z[c]); for (int b = 0; b < 3; ++b) niv[b] = std::max (niv[b], std::abs (z[c][b])); }
            float fuerza = 0; for (int b = 0; b < 3; ++b)
            {
                const float v = niv[b]; pe[b] = std::max (pe[b], v); pot[b] += (v * v - pot[b]) * kg; const float d = 10 * std::log10 (pot[b] * 2 + 1e-10f); env[b] += (d - env[b]) * (d > env[b] ? at[b] : su[b]);
                const float corta = env[b] > kAlto[b] ? (kAlto[b] - env[b]) * 0.985f : 0.0f, sube = env[b] < kBajo[b] ? std::min (kTope[b], (kBajo[b] - env[b]) * 0.76f) : 0.0f, vivo = std::clamp ((env[b] + (b == 0 ? 74 : 86)) / 18, 0.0f, 1.0f); fuerza = std::max (fuerza, -corta);          // lo que ya es silencio no se sube
                gan[b] += (((kSube[b] + corta) * abajo + sube * arriba) * vivo * hondo - gan[b]) * kg;
            }
            aprieta += (std::min (1.0f, fuerza * abajo * hondo / 24) - aprieta) * kq; const bool trabaja = hondo > 1e-4f || std::abs (zo[0]) + std::abs (zo[1]) + std::abs (zo[2]) > 1e-3f; entro += ((trabaja ? 1.0f : 0.0f) - entro) * kf; if (! trabaja && entro < 1e-4f) entro = 0; const float gs = lin (sal), mu = mug * aprieta, k = 1 + 13 * mu * mu + 4 * mu, ko = 0.20f + 1 / (1.6f * k), me = std::min (1.0f, mu * 14); const float g[3] = { lin (gan[0] + zo[0]), lin (gan[1] + zo[1]), lin (gan[2] + zo[2]) }; for (int b = 0; b < 3; ++b) ps[b] = std::max (ps[b], niv[b] * g[b]);
            for (int c = 0; c < canales; ++c)
            {
                const float todo = z[c][0] * g[0] + z[c][1] * g[1] + z[c][2] * g[2]; float y = x[c][i] + (todo - x[c][i]) * entro; auto& s = sucio[(size_t) c]; const float e = y * k * 1.6f, w = recorta (e + 0.22f * mu, s.antes) - std::tanh (0.22f * mu); s.dc += (w - s.dc) * 0.0012f; y += ((w - s.dc) * ko - y) * me; x[c][i] = techo (y * gs, hondo + mu);
            }
        }
        for (int b = 0; b < 3; ++b) { auto baja = [] (std::atomic<float>& a, float v) { a.store (std::max (v, a.load (std::memory_order_relaxed) * 0.80f), std::memory_order_relaxed); }; baja (vEntra[(size_t) b], pe[b]); baja (vSale[(size_t) b], ps[b]); vGana[(size_t) b].store (gan[b], std::memory_order_relaxed); }
    }

private:
    static constexpr float kPi = 3.14159265f, kK = 1.41421356f; struct Svf { float a = 0, b = 0; void pasa (float x, float g, float& l, float& m, float& h) { const float d = 1 / (1 + g * (g + kK)), v3 = x - b, v1 = d * (a + g * v3), v2 = b + g * v1; a = 2 * v1 - a; b = 2 * v2 - b; l = v2; m = kK * v1; h = x - m - l; } };
    Ajustes q; double sr = 48000; bool arranca = true; float g1 = 0.01f, g2 = 0.17f, hondo = 1, ent = 0, inc = 0, mug = 0, sal = 0, zo[3] {}, env[3] { -90, -90, -90 }, pot[3] {}, gan[3] {}, aprieta = 0, entro = 0; struct Sucio { float antes = 0, dc = 0; }; std::array<Sucio, 2> sucio {}; std::array<std::array<Svf, 7>, 2> det {};
    float coef (float ms) const { return 1 - std::exp (-1000.0f / (std::max (0.05f, ms) * (float) sr)); } static float lin (float d) { return std::exp (d * 0.11512925f); }
    static float ln (float x) { x = std::abs (x); return x + std::log1p (std::exp (-2 * x)) - 0.69314718f; } static float recorta (float x, float& a) { const float d = x - a, r = std::abs (d) > 1e-3f ? (ln (x) - ln (a)) / d : std::tanh ((x + a) * 0.5f); a = x; return r; }          // sin zumbidos raros
    static float techo (float x, float h) { const float a = std::abs (x); constexpr float u = 0.80f; if (a <= u) return x; const float y = u + (0.99f - u) * std::tanh ((a - u) / (0.99f - u)); const float z = a + (y - a) * std::min (1.0f, h * 20); return x < 0 ? -z : z; }
    void parte (std::array<Svf, 7>& s, float x, float* z) { float l, m, h, l2, m2, h2; s[0].pasa (x, g1, l, m, h); s[1].pasa (l, g1, l2, m2, h2); { float a, b, d; s[6].pasa (l2, g2, a, b, d); z[0] = l2 - 2 * b; } s[2].pasa (h, g1, l2, m2, h2); const float r = h2; s[3].pasa (r, g2, l, m, h); s[4].pasa (l, g2, l2, m2, h2); z[1] = l2; s[5].pasa (h, g2, l2, m2, h2); z[2] = h2; }
};
}
