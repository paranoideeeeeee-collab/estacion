#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

// Motion Orbit junta LFO Meridian, Pulse Equinox y Pan Eclipse: un movimiento (onda, golpe o 16 pasos) que se le puede poner al volumen, al
// filtro, al tono, al paneo y a la distancia.
namespace mob
{
constexpr float kTau = 6.28318531f; static constexpr int kPasos = 16, kRitmos = 8, kVueltas = 14; enum Modo { Wave, Pump, Chop };
static constexpr double kBeats[kRitmos] = { 2, 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125, 1.0 / 12 }, kPulsos[kVueltas] = { 32, 16, 8, 4, 2, 4.0 / 3, 1.5, 1, 2.0 / 3, 0.75, 0.5, 1.0 / 3, 0.25, 0.125 };          // negras por paso, y negras por vuelta
struct Ajustes { int modo = Wave; bool chop = false, tempo = true, anda = false; double ppq = 0, bpm = 120; int ritmo = 4, vuelta = 7; float hz = 8, hzV = 0.6f, hondo = 0.9f, largo = 0.8f, curva = 0.5f, ancho = 0.5f, redondo = 0, swing = 0, forma = 0, prisa = 0, deriva = 0, vol = 1, filtro = 0, tono = 0, paneo = 0, lejos = 0, graves = 20; std::array<bool, kPasos> p {}; };
struct Unpolo { float z = 0; float pasa (float x, float a) { z += a * (x - z); return z; } };
struct Linea                                                                         // retraso con lectura suave entre muestras
{
    std::vector<float> d; int m = 0, w = 0; void prepara (int n) { int p = 1; while (p < n + 8) p <<= 1; d.assign ((size_t) p, 0.0f); m = p - 1; w = 0; } void mete (float x) { d[(size_t) (w & m)] = x; w = (w + 1) & m; } float a (int k) const { return d[(size_t) ((w - 1 - k) & m)]; }
    float lee (float r) const { const int k = (int) r; const float f = r - (float) k, y0 = a (std::max (0, k - 1)), y1 = a (k), y2 = a (k + 1), y3 = a (k + 2), c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * f + c2) * f + c1) * f + y1; }
};

// Cambia el tono en vivo: lee mas lento o mas rapido y, cuando se le acaba el tramo, brinca al punto que mejor empata
struct Tono
{
    Linea l, ch; double sr = 48000; float r = 1, pos = 0, pos2 = 0, cruza = 0, largo = 1, minimo = 0, tope = 0; int paso = 0; static constexpr int D = 6;
    void prepara (double s) { sr = s; l.prepara ((int) (s * 0.12)); ch.prepara ((int) (s * 0.12) / D + 8); minimo = (float) s * 0.003f; tope = (float) s * 0.046f; pos = pos2 = minimo; largo = (float) s * 0.010f; cruza = 0; }
    float empata (float desde, float a, float b) const                                 // busca entre a y b el retraso que mas se parece a lo que ya suena
    {
        const int n = (int) (sr * 0.011) / D, i0 = (int) (desde / D), ia = std::max (0, (int) (a / D)), ib = (int) (b / D); float mejor = -2; int donde = ia; float ex = 1e-9f; for (int k = 0; k < n; ++k) { const float x = ch.a (i0 + k); ex += x * x; }
        for (int q = ia; q <= ib; ++q) { float c = 0, e = 1e-9f; for (int k = 0; k < n; k += 2) { const float x = ch.a (i0 + k), y = ch.a (q + k); c += x * y; e += y * y; } const float s = c / std::sqrt (ex * e); if (s > mejor) { mejor = s; donde = q; } }
        float fino = (float) (donde * D) + std::fmod (desde, (float) D); { float mj = 1e9f; const float c0 = fino; for (int o = -D; o <= D; ++o) { float e = 0; const float p = c0 + (float) o; if (p < minimo * 0.5f) continue; for (int k = 0; k < 220; k += 5) { const float z = l.a ((int) desde + k) - l.a ((int) p + k); e += z * z; } if (e < mj) { mj = e; fino = p; } } } return fino;
    }
    Unpolo lp; bool pega = false;
    float pasa (float x)
    {
        l.mete (x); const float s = lp.pasa (x, 0.25f); if (++paso >= D) { paso = 0; ch.mete (s); } const float dr = 1 - r; pos += dr; pos2 += dr;
        if (cruza <= 0) { bool salta = false; float n = pos; if (dr > 0 && (pos > tope || (pega && pos > minimo * 3))) { n = empata (pos, minimo, minimo + (pega ? (float) sr * 0.008f : (float) sr * 0.021f)); salta = true; } if (dr < 0 && pos < minimo) { n = empata (pos, tope * 0.45f, tope); salta = true; } pega = false; if (salta) { pos2 = pos; pos = n; cruza = 1; } }
        float y = l.lee (std::max (1.0f, pos)); if (cruza > 0) { const float c = 0.5f - 0.5f * std::cos (cruza * 3.14159265f); y = y * (1 - c) + l.lee (std::max (1.0f, pos2)) * c; cruza -= 1 / largo; } return y;
    }
};

// Reverb de ocho lineas, densa desde el principio
struct Cuarto
{
    std::array<Linea, 8> l; std::array<Linea, 6> ap; std::array<Unpolo, 8> lp {}, hp {}; std::array<float, 8> t {}; float fase = 0; double sr = 48000;
    void prepara (double s) { sr = s; static constexpr float ms[8] = { 31.7f, 37.3f, 41.9f, 47.1f, 53.3f, 59.9f, 67.1f, 73.7f }, am[6] = { 4.7f, 7.9f, 12.7f, 5.3f, 8.9f, 13.9f }; for (size_t i = 0; i < 8; ++i) { t[i] = ms[i] * (float) s / 1000; l[i].prepara ((int) t[i] + 80); lp[i] = hp[i] = {}; } for (size_t i = 0; i < 6; ++i) { ap[i].prepara ((int) (am[i] * (float) s / 1000) + 4); at[i] = (int) (am[i] * (float) s / 1000); } }
    std::array<int, 6> at {}; void calla() { for (auto& q : l) std::fill (q.d.begin(), q.d.end(), 0.0f); for (auto& q : ap) std::fill (q.d.begin(), q.d.end(), 0.0f); lp = hp = {}; }
    void pasa (float a, float b, float dura, float oscuro, float& L, float& R)
    {
        auto dif = [this] (size_t i, float x) { const float d = ap[i].a (at[i] - 1), y = d - 0.62f * x; ap[i].mete (x + 0.62f * y); return y; }; a = dif (2, dif (1, dif (0, a))); b = dif (5, dif (4, dif (3, b))); fase += 0.6f / (float) sr; if (fase >= 1) fase -= 1; float v[8], s = 0;
        for (size_t i = 0; i < 8; ++i) { const float mo = 7 * std::sin (kTau * (fase * (1 + 0.13f * (float) i) + (float) i * 0.19f)); float y = l[i].lee (t[i] - 10 + mo); y = lp[i].pasa (y, oscuro); y -= hp[i].pasa (y, 0.012f); v[i] = y * std::pow (10.0f, -3 * t[i] / (float) sr / dura); s += v[i]; } s *= 0.25f; for (size_t i = 0; i < 8; ++i) l[i].mete ((i & 1 ? b : a) + v[i] - s);
        L = (v[0] - v[2] + v[4] - v[6]) * 0.6f; R = (v[1] - v[3] + v[5] - v[7]) * 0.6f;
    }
};


inline float azar (int a) { uint32_t h = (uint32_t) a * 374761393u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 32767.5f - 1; }
// de curva a pico, a rampa, a escalon y a saltos al azar, sin cortes entre una y otra. Empieza arriba
inline float onda (double fase, float forma)
{
    const double v = std::floor (fase); const float p = (float) (fase - v), s = std::clamp (forma, 0.0f, 1.0f) * 4; auto tri = [p] (float k) { return p < k ? 1 - 2 * p / k : -1 + 2 * (p - k) / (1 - k); };
    if (s <= 1) return std::cos (kTau * p) * (1 - s) + tri (0.5f) * s; if (s <= 2) return tri (0.5f + 0.47f * (s - 1)); const float cu = tri (0.97f), g = std::pow (60.0f, std::min (1.0f, s - 2)), q = std::clamp (cu * g, -1.0f, 1.0f); if (s <= 3) return q;
    const int paso = (int) std::fmod (std::floor (fase * 2), 1.0e6); return q + (azar (paso) - q) * (s - 3);
}

// una vuelta mas larga y la siguiente mas corta
inline double conSwing (double f, float sw) { if (sw < 0.001f) return f; const double k = std::floor (f / 2), x = f - 2 * k, b = 1 + 0.9 * sw; return 2 * k + (x < b ? x / b : 1 + (x - b) / (2 - b)); }
inline float ola (double fase, const Ajustes& a, float forma)                        // la onda con su ancho y, si es la suave, su redondez
{
    const double f = conSwing (fase, a.swing), v = std::floor (f); double p = f - v; const double w = std::clamp ((double) a.ancho, 0.04, 0.96); if (std::abs (w - 0.5) > 0.002) p = p < w ? 0.5 * p / w : 0.5 + 0.5 * (p - w) / (1 - w); float y = onda (v + p, forma); if (forma < 0.25f && a.redondo > 0.002f) { const float k = 0.05f + 5 * a.redondo * (1 - 4 * forma); y = std::tanh (k * y) / std::tanh (k); } return y;
}
inline float olaDibujo (double fase, const Ajustes& a) { if (a.forma < 0.2f || a.redondo < 0.01f) return ola (fase, a, a.forma); float s = 0, w = 0; for (int i = 0; i < 24; ++i) { const float k = std::exp (-(float) i / 6); s += k * ola (fase - (double) i / 6 * 0.13 * a.redondo, a, a.forma); w += k; } return s / w; }
inline int cuantos (const Ajustes& a) { int n = 0; for (bool b : a.p) n += b; return n; }
inline float lado (const Ajustes& a, long k)                                         // cada paso prendido se va al lado contrario del anterior
{
    const int n = cuantos (a); if (n == 0) return 0; long c = (long) std::floor ((double) k / kPasos), r = k - c * kPasos, t = c * n; for (long i = 0; i <= r; ++i) t += a.p[(size_t) i]; return ((t % 2) + 2) % 2 ? -1.0f : 1.0f;
}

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
    std::atomic<float> vaEn { 0 }, abierto { 1 }, entra { 0 }, viento { 0 }, vHz { 1 }; std::atomic<double> vFase { 0 };                    // para la pantalla
    std::atomic<float> mano { 0 }; std::atomic<bool> agarra { false };              // la mano sobre la pantalla empuja la onda, en vueltas
    void prepara (double s) { sr = s; for (auto& t : tono) t.prepara (s); cu.prepara (s); fase = frase = des = s0 = 0; em = em2 = der = dq = 0; pan = pan2 = ps = 0; suave = suave2 = 1; for (auto& p : po) p = {}; mez = 0; manoA = mano; arranca = true; habia = false; cada = 0; }
    void ajusta (const Ajustes& a) { q = a; }
    void process (float* const* x, int canales, int n)
    {
        const double lv = kPulsos[(size_t) std::clamp (q.vuelta, 0, kVueltas - 1)], beats = kBeats[(size_t) std::clamp (q.ritmo, 0, kRitmos - 1)]; const float hzQ = q.tempo ? (float) (q.bpm / 60 / lv) : q.hzV; if (arranca) { v = q; lf = std::log2 (hzQ); cuad = q.modo == Wave ? 1.0f : 0.0f; } const float ks = co (18), ke = co (130), kv = co (110); float pe = 0; const bool rejilla = q.tempo && q.anda; const double dg = q.bpm / 60 / sr / lv; double red = q.ppq / lv;
        const double pasoD = (q.tempo ? q.bpm / 60 / beats : (double) q.hz) / sr; if (rejilla) { const double r = q.ppq / beats; if (std::abs (std::remainder (r - s0, (double) kPasos * 2)) > pasoD * 3 || arranca) s0 = r; else s0 += std::remainder (r - s0, (double) kPasos * 2); }          // pegado al proyecto; si brincas, brinca contigo
        const float kp = 1 - std::exp (-1 / (0.0016f * (float) sr)), klo = 1 - std::exp (-kTau * std::max (20.0f, q.graves) / (float) sr); const bool parte = q.graves > 25; if (arranca) { arranca = false; paso (true); suave = suave2 = q.modo == Wave ? ola (fase, q, q.forma) : 2 * meta - 1; }
        for (int i = 0; i < n; ++i)
        {
            v.hondo += (q.hondo - v.hondo) * ks; v.forma += (q.forma - v.forma) * ks; v.prisa += (q.prisa - v.prisa) * ks; v.deriva += (q.deriva - v.deriva) * ks; v.vol += (q.vol - v.vol) * ks; v.filtro += (q.filtro - v.filtro) * ks; v.tono += (q.tono - v.tono) * ks; v.paneo += (q.paneo - v.paneo) * ks; v.lejos += (q.lejos - v.lejos) * ks; v.ancho += (q.ancho - v.ancho) * ks; v.redondo += (q.redondo - v.redondo) * ks; v.swing += (q.swing - v.swing) * ks; cuad += ((q.modo == Wave ? 1.0f : 0.0f) - cuad) * ks;
            float L, lad, sube;                                                       // L: 1 arriba, -1 abajo. lad: de que lado. sube: hacia donde va el tono
            {   // la onda sigue contando aunque no se use, para que cambiar de modo no la pierda
                lf += (std::log2 (hzQ) - lf) * kv; const float mt = agarra.load (std::memory_order_relaxed) ? -9.0f : 0.0f; em += (mt - em) * ke; em2 += (em - em2) * ke; if (--sorteo <= 0) { sorteo = (int) (sr * 0.30 / std::max (0.4f, std::min (4.0f, hzQ))); dq = azar (++semilla); } der += (dq - der) * co (260); const float emp = em2 + 1.7f * v.deriva * der, m = mano.load (std::memory_order_relaxed), dm = (m - manoA) * co (14); manoA += dm; const float a = 0.69314718f * 3.2f * std::abs (v.prisa); double f; float hzA;
                if (rejilla)
                {
                    const double t = red / 4, k = t - std::floor (t), g = std::floor (t) * 4, w = a < 0.02f ? 4 * k : v.prisa > 0 ? 4 * (std::exp (a * k) - 1) / a : 4 * (std::exp ((double) a) - std::exp (a * (1 - k))) / a, mult = a < 0.02f ? 1 : std::exp (v.prisa > 0 ? a * k : a * (1 - k)); red += dg;
                    des += (std::exp2 ((double) emp) - 1) * mult * dg + dm; if (std::abs (em2) < 0.12f && ! agarra.load (std::memory_order_relaxed)) des -= (des - std::round (des)) * co (420); f = g + w + des; hzA = (float) (dg * mult * sr) * std::exp2 (emp); fase = f; frase = 0;
                }
                else { const float c = (float) (frase / 8), mu = a < 0.02f ? 0.0f : 3.2f * std::abs (v.prisa) * (v.prisa > 0 ? c : 1 - c); hzA = std::min (400.0f, std::exp2 (lf + emp + mu)); const double d = hzA / sr; fase += d + dm; frase += d; if (frase >= 8) frase -= 8; des = 0; f = fase; }
                if (q.modo == Wave) { const float red2 = v.forma >= 0.2f ? 130 * v.redondo / std::max (0.03f, hzA) : 0.0f, kl = co (std::min (1.6f, 120 / std::max (20.0f, hzA)) + red2); suave += (ola (f, v, v.forma) - suave) * kl; suave2 += (suave - suave2) * kl; pan += (ola (f + 0.25, v, v.forma) - pan) * kl; pan2 += (pan - pan2) * kl; if (--cada < 0) { cada = 31; vHz.store (hzA, std::memory_order_relaxed); } }
            }
            if (q.modo != Wave) { if (--cada < 0) { cada = 3; paso (false); } suave += (2 * meta - 1 - suave) * kp; suave2 += (suave - suave2) * kp; const float kk = co (q.modo == Chop ? 5.0f : 9.0f); pan += (ladoYa - pan) * kk; pan2 += (pan - pan2) * kk; }
            s0 += pasoD; if (s0 >= 1048576) s0 -= 1048576; L = suave2; lad = pan2; const float u = 0.5f - 0.5f * L, D = v.hondo; sube = q.modo == Wave ? L : q.modo == Pump ? -u : lad; ps += (sube - ps) * co (3);

            float s[2]; for (int c = 0; c < 2; ++c) { s[c] = x[std::min (c, canales - 1)][i]; if (! std::isfinite (s[c])) s[c] = 0; } pe = std::max (pe, std::max (std::abs (s[0]), std::abs (s[1])));
            const float st = v.tono * D; const bool hay = st > 0.005f; if (hay || mez > 0) { mez += ((hay ? 1.0f : 0.0f) - mez) * co (12); if (mez < 1e-4f) mez = 0; const float r = std::exp2 (st * (q.modo == Wave ? L : ps) / 12); for (int c = 0; c < 2; ++c) { if (c == 1 && canales < 2) { s[1] = s[0]; break; } tono[(size_t) c].r = r; const float y = tono[(size_t) c].pasa (s[c]); s[c] += (y - s[c]) * mez; } }
            const float af = v.filtro * D; if (std::abs (af) > 0.002f) { const float fc = af > 0 ? 18500 * std::exp2 (-7.8f * af * u) : 22 * std::exp2 (7.4f * -af * u), g = std::tan (3.14159265f * std::min (fc, (float) sr * 0.42f) / (float) sr), R = 1.25f - 0.55f * std::min (1.0f, std::abs (af) * 1.5f), ent = std::min (1.0f, std::abs (af) * 25); for (int c = 0; c < 2; ++c) { auto& p = po[(size_t) c]; const float d = 1 / (1 + g * (g + R)), v3 = s[c] - p.b, v1 = d * (p.a + g * v3), v2 = p.b + g * v1; p.a = 2 * v1 - p.a; p.b = 2 * v2 - p.b; const float y = af > 0 ? v2 : s[c] - R * v1 - v2; s[c] += (y - s[c]) * ent; } }
            const float al = v.lejos * D; if (al > 0.002f) { if (! habia) { habia = true; cu.calla(); } const float far = al * u, kf = w (16000 * std::exp2 (-4.4f * far)), en = std::min (1.0f, al * 20); wL = s[0]; wR = s[1]; float l, r; cu.pasa (wL, wR, 2.4f, w (5200), l, r); for (int c = 0; c < 2; ++c) { auto& p = po[(size_t) c]; const float y = p.e.pasa (p.d.pasa (s[c], kf), kf); s[c] += (y - s[c]) * en; s[c] *= 1 - 0.86f * far; } cola[0] = l * (0.44f * far + 0.05f * al); cola[1] = r * (0.44f * far + 0.05f * al); } else { habia = false; cola[0] = cola[1] = 0; }
            const float av = v.vol * D, gv = 1 - av * u, g2 = gv * (1 + (gv - 1) * cuad); for (int c = 0; c < 2; ++c) { s[c] = s[c] * g2 + cola[c] * (cuad * g2 + (1 - cuad)); }
            const float an = v.paneo * D * lad; if (canales > 1 && std::abs (an) > 1e-5f) { float gr_[2] = { 0, 0 }; if (parte) for (int c = 0; c < 2; ++c) { auto& p = po[(size_t) c]; gr_[c] = p.g2.pasa (p.g1.pasa (s[c], klo), klo); s[c] -= gr_[c]; } const float gl = 1 - std::max (0.0f, an), gr = 1 + std::min (0.0f, an), cr = 0.35f * std::abs (an), a0 = s[0], b0 = s[1]; s[0] = a0 * gl * (1 + 0.25f * std::max (0.0f, -an)) + (an < 0 ? b0 * cr : 0) + gr_[0]; s[1] = b0 * gr * (1 + 0.25f * std::max (0.0f, an)) + (an > 0 ? a0 * cr : 0) + gr_[1]; }
            for (int c = 0; c < canales; ++c) { float y = s[c]; const float z = std::abs (y); if (z > 0.9f) y = std::copysign (0.9f + 0.095f * std::tanh ((z - 0.9f) / 0.095f), y); x[c][i] = v.hondo < 1e-5f ? s[c] : y; }
        }
        vaEn = (float) (s0 - 16 * std::floor (s0 / 16)); vFase.store (fase, std::memory_order_relaxed); abierto = 0.5f + 0.5f * suave2; viento = pan2 * v.paneo * v.hondo; entra = std::max (pe, entra.load() * std::pow (0.02f, (float) (n / sr)));
    }
private:
    struct Polos { float a = 0, b = 0; Unpolo d, e, g1, g2; }; std::array<Polos, 2> po {}; std::array<Tono, 2> tono; Cuarto cu; Ajustes q, v; double sr = 48000, fase = 0, frase = 0, des = 0, s0 = 0; float lf = 0, em = 0, em2 = 0, der = 0, dq = 0, suave = 1, suave2 = 1, pan = 0, pan2 = 0, mez = 0, manoA = 0, cuad = 1, meta = 1, ladoYa = 0, ps = 0, wL = 0, wR = 0, cola[2] {}; int sorteo = 0, semilla = 0, cada = 0; bool arranca = true, habia = false;
    void paso (bool) { meta = abre (q, s0); long k = (long) std::floor (s0); if (k % 2 != 0 && s0 - (double) k < (double) q.swing) --k; ladoYa = lado (q, k); }
    float co (float ms) const { return 1 - std::exp (-1000.0f / (ms * (float) sr)); } float w (float hz) const { return 1 - std::exp (-kTau * std::min (hz, (float) sr * 0.45f) / (float) sr); }
};
}
