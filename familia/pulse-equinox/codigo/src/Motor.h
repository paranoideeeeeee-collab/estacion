#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

// Un compas de 16 pasos que mueve el volumen (y, si quieres, el brillo). Pump: cada paso prendido es un golpe, el sonido se agacha y vuelve.
// Chop: cada paso prendido es donde si suena. Sin retraso.
namespace peq
{
static constexpr int kPasos = 16, kRitmos = 8; static constexpr double kBeats[kRitmos] = { 2, 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125, 1.0 / 12 };
struct Ajustes { bool chop = false, tempo = true, anda = false; double ppq = 0, bpm = 120; int ritmo = 4; float hz = 8, hondo = 0.9f, largo = 0.8f, curva = 0.5f, swing = 0, filtro = 0, mezcla = 1; std::array<bool, kPasos> p {}; };

inline double inicio (const Ajustes& a, long k) { return (double) k + (((k % 2) + 2) % 2 == 1 ? (double) a.swing : 0.0); }
inline bool puesto (const Ajustes& a, long k) { return a.p[(size_t) (((k % kPasos) + kPasos) % kPasos)]; }
inline float abre (const Ajustes& a, double s)                                      // que tan abierto esta en el paso s: 0 cerrado, 1 abierto
{
    const long k = (long) std::floor (s); if (! a.chop)
    {
        for (long q = 0; q <= kPasos; ++q) { if (! puesto (a, k - q)) continue; const double d = s - inicio (a, k - q); if (d < 0) continue; const float x = (float) (d / (4.0 * std::max (0.02f, a.largo))); return x >= 1 ? 1.0f : std::pow (x, 0.7f + 2.6f * a.curva); } return 1;
    }
    float g = 0; const bool liga = a.largo >= 0.98f; for (long q = 0; q < 3; ++q)
    {
        const long j = k - q; if (! puesto (a, j)) continue; const double d = s - inicio (a, j); if (d < 0) continue; const float at = 0.02f + 0.34f * a.curva, re = 0.03f + 0.42f * a.curva, L = std::max (0.05f, a.largo) + re * 0.35f, x = (float) d; const bool antes = liga && puesto (a, j - 1), sigue = liga && puesto (a, j + 1); float e = antes ? 1.0f : std::min (1.0f, x / std::min (at, L * 0.6f)); if (sigue) { if (s >= inicio (a, j + 1)) continue; } else e *= std::clamp ((L - x) / std::min (re, L * 0.7f), 0.0f, 1.0f); g = std::max (g, e);
    }
    return g * g * (3 - 2 * g);
}

class Motor
{
public:
    void prepara (double s) { sr = s; s0 = 0; primera = true; for (auto& f : lp) f = {}; } void ajusta (const Ajustes& a) { aj = a; }
    std::atomic<float> vaEn { 0 }, abierto { 1 }, entra { 0 };                      // para la pantalla: en que paso va (0 a 16), que tan abierto y cuanto sonido llega
    void process (float* const* x, int cs, int n)
    {
        const double beats = kBeats[(size_t) std::clamp (aj.ritmo, 0, kRitmos - 1)], paso = (aj.tempo ? aj.bpm / 60 / beats : (double) aj.hz) / sr; if (aj.tempo && aj.anda) { const double q = aj.ppq / beats; if (std::abs (std::remainder (q - s0, (double) kPasos)) > paso * 3 || primera) s0 = q; else s0 += std::remainder (q - s0, (double) kPasos); }          // pegado al proyecto; si brincas, brinca contigo
        const float k = 1 - std::exp (-1 / (0.010f * (float) sr)), kg = 1 - std::exp (-1 / (0.0016f * (float) sr)); float pico = 0; for (int i = 0; i < n; ++i)
        {
            if (primera) { ho = aj.hondo; fi = aj.filtro; mx = aj.mezcla; ga = gb = abre (aj, s0); primera = false; cada = 0; } ho += (aj.hondo - ho) * k; fi += (aj.filtro - fi) * k; mx += (aj.mezcla - mx) * k; if (--cada < 0) { cada = 3; meta = abre (aj, s0); const float ce = 1 - gb, fc = std::min (20000.0f, (float) sr * 0.45f) * std::pow (240.0f / 20000.0f, fi * ce), g = std::tan (3.14159265f * fc / (float) sr); a1 = 1 / (1 + g * (g + 1.25f)); a2 = g * a1; a3 = g * a2; }
            ga += (meta - ga) * kg; gb += (ga - gb) * kg; const float vol = 1 - ho * (1 - gb), cu = std::min (1.0f, fi * 25); for (int c = 0; c < cs; ++c) { const float seco = x[c][i]; pico = std::max (pico, std::abs (seco)); auto& f = lp[(size_t) c]; const float v3 = seco - f.b, v1 = a1 * f.a + a2 * v3, v2 = f.b + a2 * f.a + a3 * v3; f.a = 2 * v1 - f.a; f.b = 2 * v2 - f.b; const float m = seco + (v2 - seco) * cu; x[c][i] = seco + (m * vol - seco) * mx; }
            s0 += paso; if (s0 >= 1048576) s0 -= 1048576;
        }
        vaEn = (float) (s0 - 16 * std::floor (s0 / 16)); abierto = gb; entra = std::max (pico, entra.load() * std::pow (0.02f, (float) (n / sr)));
    }
private:
    struct Dos { float a = 0, b = 0; }; std::array<Dos, 2> lp; Ajustes aj; double sr = 48000, s0 = 0; float ho = 0, fi = 0, mx = 1, ga = 1, gb = 1, meta = 1, a1 = 1, a2 = 0, a3 = 0; int cada = 0; bool primera = true;
};
}
