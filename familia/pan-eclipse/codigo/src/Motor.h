#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

// Pan Eclipse: el sonido se mueve de lado a lado y, con Depth, tambien pasa por atras de ti: mas lejos, mas opaco y con el retraso natural entre un oido y el otro.
namespace pec
{
enum Forma { Sine, Triangle, Ramp, Square, Random, kFormas };
constexpr int kRitmos = 14; inline double pulsos (int r) { static const double q[kRitmos] = { 16, 8, 4, 2, 4 / 3.0, 1.5, 1, 2 / 3.0, 0.75, 0.5, 1 / 3.0, 0.25, 1 / 6.0, 0.125 }; return q[std::clamp (r, 0, kRitmos - 1)]; }          // cuanto dura una vuelta completa, en negras
struct Lugar { float x = 0, z = 1; };                                                // x: -1 izquierda, 1 derecha. z: 1 enfrente, -1 atras
inline float azar (long i) { uint32_t h = (uint32_t) i * 374761393u + 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 32767.5f - 1; }
inline Lugar lugar (int forma, double fase)                                          // fase en vueltas; empieza en el centro, enfrente, y sale hacia la derecha
{
    const double f = fase - std::floor (fase); const float a = (float) f * 6.2831853f; auto tri = [] (double g) { g -= std::floor (g); return (float) (g < 0.25 ? 4 * g : g < 0.75 ? 2 - 4 * g : 4 * g - 4); };
    switch (forma)
    {
        case Triangle: return { tri (f), tri (f + 0.25) };
        case Ramp: { const float x = (float) (f < 0.5 ? 2 * f : 2 * f - 2); return { x, 1 - 2 * std::abs (x) }; }                                       // cruza de izquierda a derecha y vuelve a empezar
        case Square: return { f < 0.5 ? 1.0f : -1.0f, std::cos (a) };
        case Random: { const double g = fase * 2; const long i = (long) std::floor (g); const float t = (float) (g - std::floor (g)), s = t * t * (3 - 2 * t); auto lado = [] (long k) { const float v = azar (k); return (k & 1 ? -1.0f : 1.0f) * (0.35f + 0.65f * std::abs (v)); }; return { lado (i - 1) + (lado (i) - lado (i - 1)) * s, azar (i + 900) + (azar (i + 901) - azar (i + 900)) * s }; }
        default: return { std::sin (a), std::cos (a) };
    }
}
struct Ajustes { float ancho = 1, hondo = 0, graves = 20; int forma = Sine, ritmo = 6; bool sync = true; float hz = 1; double bpm = 120, ppq = 0; bool corre = false; };

class Motor
{
public:
    std::atomic<float> vx { 0 }, vz { 1 }; std::atomic<double> vfase { 0 }, vueltas { 1 };    // para la pantalla: donde va y cuantas vueltas por segundo
    void prepara (double r) { sr = r; for (auto& b : cola) { b.assign ((size_t) (r * 0.006) + 8, 0.0f); } iw = 0; x = 0; z = 1; ancho = q.ancho; hondo = q.hondo; act = q.ancho > 0.0005f ? 1.0f : 0.0f; for (auto& f : mem) f = {}; for (auto& s : som) s = 0; corte = -1; fase = 0; }
    void ajusta (const Ajustes& a) { q = a; }
    void process (float* L, float* R, int n)                                        // R puede ser nulo (pista mono: solo se oye el alejarse)
    {
        if (std::abs (q.graves - corte) > 0.05f) { corte = q.graves; parte = corte > 21; lp = filtro (corte, false); hp = filtro (corte, true); }
        const double vps = q.sync ? q.bpm / 60 / pulsos (q.ritmo) : q.hz, inc = vps / sr; if (q.sync && q.corre) { const double quiere = q.ppq / pulsos (q.ritmo), d = quiere - fase; if (std::abs (d) > 1e-4) fase = quiere; } vueltas.store (vps, std::memory_order_relaxed);
        const float ks = 1 - std::exp (-1 / ((q.forma == Square || q.forma == Ramp ? 0.0032f : 0.0016f) * (float) sr)), kp = 1 - std::exp (-1 / (0.015f * (float) sr)), da = 1 / (0.012f * (float) sr); const int N = (int) cola[0].size(); const float ms = (float) sr / 1000; const bool prende = q.ancho > 0.0005f;
        for (int i = 0; i < n; ++i)
        {
            const Lugar l = lugar (q.forma, fase); fase += inc; ancho += (q.ancho - ancho) * kp; hondo += (q.hondo - hondo) * kp; act = std::clamp (act + (prende || ancho > 0.002f ? da : -da), 0.0f, 1.0f); x += (l.x * ancho - x) * ks; z += (l.z - z) * ks; if (std::abs (x) < 1e-12f) x = 0;
            const float a = L[i], b = R != nullptr ? R[i] : a; float ea = a, eb = b, ga = 0, gb = 0; if (parte) { ga = pasa (lp, mem[1], pasa (lp, mem[0], a)); ea = pasa (hp, mem[3], pasa (hp, mem[2], a)); gb = pasa (lp, mem[5], pasa (lp, mem[4], b)); eb = pasa (hp, mem[7], pasa (hp, mem[6], b)); }          // los graves se quedan al centro
            const float p = std::abs (x), s = std::sin (p * 1.5707963f), c = std::cos (p * 1.5707963f), k = 1 / std::sqrt (1 + s); float l1, r1; if (x >= 0) { l1 = k * c * ea; r1 = k * (eb + s * ea); } else { r1 = k * c * eb; l1 = k * (ea + s * eb); }
            const float h = hondo * std::min (1.0f, ancho * 3); if (h > 0.0005f)      // la profundidad: retraso entre oidos, sombra de la cabeza, y lo de atras mas opaco y lejano
            {
                const float atras = 0.5f - 0.5f * z, lejos = atras * h; cola[0][(size_t) iw] = l1; cola[1][(size_t) iw] = r1; const float base = lejos * 1.5f * ms + 1, dl = base + std::max (0.0f, x) * 0.62f * h * ms, dr = base + std::max (0.0f, -x) * 0.62f * h * ms; auto lee = [&] (int q2, float d) { const float w = (float) iw - d + (float) N; const int j = (int) w; const float f = w - (float) j; return cola[(size_t) q2][(size_t) (j % N)] * (1 - f) + cola[(size_t) q2][(size_t) ((j + 1) % N)] * f; }; const float yl = lee (0, dl), yr = lee (1, dr);
                auto sombra = [&] (int j, float y, float cuanto) { const float g = 1 - std::exp (-6.2831853f * std::min (0.45f * (float) sr, 20000 * std::exp2 (-3.6f * cuanto)) / (float) sr); som[j] += g * (y - som[j]); som[j + 2] += g * (som[j] - som[j + 2]); return som[j + 2]; }; const float gd = 1 - 0.42f * lejos, mz = std::min (1.0f, h * 6); l1 += (sombra (0, yl, h * (0.75f * atras + 0.45f * std::max (0.0f, x))) * gd - l1) * mz; r1 += (sombra (1, yr, h * (0.75f * atras + 0.45f * std::max (0.0f, -x))) * gd - r1) * mz;
            }
            else { cola[0][(size_t) iw] = l1; cola[1][(size_t) iw] = r1; som[0] = som[2] = l1; som[1] = som[3] = r1; } if (++iw >= N) iw = 0;
            if (R != nullptr) { if (act > 0) { L[i] += act * (l1 + ga - a); R[i] += act * (r1 + gb - b); } } else if (act > 0) L[i] += act * (0.5f * (l1 + r1) + ga - a);
        }
        vx.store (ancho > 0.001f ? x : 0, std::memory_order_relaxed); vz.store (z, std::memory_order_relaxed); vfase.store (fase, std::memory_order_relaxed);
    }
private:
    struct Biq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; }; struct Mem { float z1 = 0, z2 = 0; }; static float pasa (const Biq& c, Mem& m, float v) { const float y = c.b0 * v + m.z1; m.z1 = c.b1 * v - c.a1 * y + m.z2; m.z2 = c.b2 * v - c.a2 * y; return y; }
    Biq filtro (double f, bool alto) const { const double w = std::tan (3.14159265358979 * std::min (f, sr * 0.45) / sr), k = 1.41421356, m = 1 / (1 + k * w + w * w); Biq b; if (alto) { b.b0 = (float) m; b.b1 = (float) (-2 * m); b.b2 = (float) m; } else { b.b0 = (float) (w * w * m); b.b1 = 2 * b.b0; b.b2 = b.b0; } b.a1 = (float) (2 * (w * w - 1) * m); b.a2 = (float) ((1 - k * w + w * w) * m); return b; }
    Ajustes q; double sr = 48000, fase = 0; float x = 0, z = 1, ancho = 1, hondo = 0, act = 1, corte = -1; bool parte = false; Biq lp, hp; std::array<Mem, 8> mem {}; std::array<std::vector<float>, 2> cola; int iw = 0; float som[4] {};
};
}
