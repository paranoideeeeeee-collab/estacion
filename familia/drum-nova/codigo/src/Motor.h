// Drum Nova, motor: 16 lugares que suenan, y el secuenciador que los toca. Sin JUCE y sin pedir memoria mientras suena.
#pragma once
#include "Secuencias.h"
#include "Sonidos.h"
#include <atomic>
#include <memory>

namespace nova
{
// Lo que se sabe de un sonido con solo oirlo; de aqui sale su animacion
struct Rasgos { float brillo = 1000, grave = 0, ruido = 0.5f, cola = 0.2f, tono = 100; int golpes = 1; int tipo = 0; };           // tipo: ver enum Forma
enum Forma { ESTRELLA, TAMBOR, ESTALLIDO, RACIMO, CHISPA, ABANICO, RAYOS, CINTA, ROMBO, POLVO };
struct Sonido { std::vector<float> l, r; double sr = kSR; Rasgos ras; mutable std::atomic<int> usos { 0 }; int size() const { return (int) l.size(); } };
struct Ajustes { float tono = 0, largo = 1, golpe = 0, filtro = 0, pan = 0, vol = 0, ini = 0; bool operator== (const Ajustes& o) const { return tono == o.tono && largo == o.largo && golpe == o.golpe && filtro == o.filtro && pan == o.pan && vol == o.vol && ini == o.ini; } };
inline float ganancia (float db) { return db <= -39.9f ? 0.0f : std::pow (10.0f, db / 20); }

struct Sinc                                                                          // lectura a otra velocidad sin perder agudos ni ensuciar
{
    static constexpr int T = 16, F = 128, B = 7; std::array<std::array<std::array<float, T>, F + 1>, B> t; Sinc() { for (int b = 0; b < B; ++b) { const double fc = 0.96 * std::exp2 (-b * 0.5); for (int f = 0; f <= F; ++f) { double s = 0; for (int i = 0; i < T; ++i) { const double u = i - (T / 2 - 1) - (double) f / F, w = std::abs (u) < T / 2 ? 0.42 + 0.5 * std::cos (kPi * u / (T / 2)) + 0.08 * std::cos (2 * kPi * u / (T / 2)) : 0, z = kPi * u * fc, y = w * (std::abs (z) < 1e-7 ? 1 : std::sin (z) / z); t[(size_t) b][(size_t) f][(size_t) i] = (float) y; s += y; } for (auto& y : t[(size_t) b][(size_t) f]) y = (float) (y / s); } } } static const Sinc& yo() { static const Sinc s; return s; }
    static int banda (double inc) { return inc <= 1.001 ? 0 : std::min (B - 1, (int) std::ceil (2 * std::log2 (inc))); }
};

class Voz                                                                            // un golpe sonando; lo usan igual el audio y el dibujo de la onda
{
public:
    void toca (const Sonido* s, int pad, float v, double rate) { suelta(); son = s; if (s == nullptr || s->size() < 4) { son = nullptr; return; } ++s->usos; lugar = pad; vel = std::pow (v, 1.35f); base = s->sr / rate; pos = -1; edad = 0; fin = 1; dfin = 0; cont = 0; listo = false; for (auto& q : sat) q = {}; for (auto& q : fil) q = {}; }
    void suelta() { if (son != nullptr) --son->usos; son = nullptr; } void apaga (double seg, double rate) { if (son != nullptr && dfin == 0) dfin = (float) (1 / (seg * rate)); } bool viva() const { return son != nullptr; } bool apagandose() const { return dfin > 0; } int pad() const { return lugar; } int64_t orden = 0;
    // suma n muestras en a y b. Regresa false cuando termino
    bool corre (const Ajustes& q, float* a, float* b, int n, double rate)
    {
        if (son == nullptr) return false; const int N = son->size(); if (pos < 0) pos = q.ini * N; const double inc = base * (q.tono == 0 ? 1.0 : std::exp2 (q.tono / 12.0)), S = q.ini * N, E = S + std::max (0.004, (double) q.largo) * (N - S), C = q.largo < 0.999f ? (E - S) * 0.45 : 0; const bool justo = std::abs (inc - 1) < 1e-9 && pos == std::floor (pos); const float* L = son->l.data(); const float* R = son->r.data(); const auto& tb = Sinc::yo().t[(size_t) Sinc::banda (inc)];
        const float g = ganancia (q.vol) * vel, an = (q.pan + 1) * 0.7853982f, tl = g * 1.4142136f * std::cos (an), tr = g * 1.4142136f * std::sin (an); if (! listo) { gl = tl; gr = tr; listo = true; } const float sl = (tl - gl) / (float) n, sr2 = (tr - gr) / (float) n;
        const bool filtra = std::abs (q.filtro) > 0.012f; if (filtra) { const double f = q.filtro < 0 ? 18500 * std::pow (0.0052, -q.filtro) : 22 * std::pow (380.0, q.filtro); for (auto& z : fil) z.set (std::min (f, rate * 0.45), 0.85, rate); }
        const float k = q.golpe * 5.5f, pre = 1 + k, mk = 1 / std::tanh (pre * 0.85f) * (1 - 0.12f * q.golpe), ek = (float) std::exp (-1 / (0.011 * rate));
        for (int i = 0; i < n; ++i)
        {
            if (pos >= E || pos >= N - 1) { suelta(); return false; } float x, y; if (justo) { const int p = (int) pos; x = L[p]; y = R[p]; } else { const int p = (int) pos; const double fr = (pos - p) * Sinc::F; const int j = (int) fr; const float w = (float) (fr - j); x = y = 0; const auto& t0 = tb[(size_t) j]; const auto& t1 = tb[(size_t) j + 1]; const int o = p - (Sinc::T / 2 - 1); if (o >= 0 && o + Sinc::T < N) for (int t = 0; t < Sinc::T; ++t) { const float c = t0[(size_t) t] + (t1[(size_t) t] - t0[(size_t) t]) * w; x += L[o + t] * c; y += R[o + t] * c; } else for (int t = 0; t < Sinc::T; ++t) if (o + t >= 0 && o + t < N) { const float c = t0[(size_t) t] + (t1[(size_t) t] - t0[(size_t) t]) * w; x += L[o + t] * c; y += R[o + t] * c; } }
            float e = 1; if (C > 0 && pos > E - C) { const float u = (float) ((E - pos) / C); e = u * std::sqrt (std::sqrt (std::max (0.0f, u))) ; e = std::min (1.0f, e); } if (edad < 1) { e *= q.ini > 0 ? edad : 1; edad += (float) (1 / (0.0015 * rate)); }
            if (k > 0) { cont = cont * ek; const float tr2 = 1 + 0.9f * q.golpe * (i == 0 && edad <= 1.0f ? 1 : cont); x = (float) sat[0].run (x * pre * tr2) * mk; y = (float) sat[1].run (y * pre * tr2) * mk; }
            if (filtra) { x = (float) (q.filtro < 0 ? fil[0].low (x) : fil[0].high (x)); y = (float) (q.filtro < 0 ? fil[1].low (y) : fil[1].high (y)); }
            if (dfin > 0) { fin -= dfin; if (fin <= 0) { suelta(); return false; } e *= fin; } gl += sl; gr += sr2; a[i] += x * e * gl; b[i] += y * e * gr; pos += inc;
        }
        return true;
    }
private:
    struct F2 { double a = 0, b = 0, g = 0, k = 1, h = 0; void set (double f, double q, double sr) { g = std::tan (kPi * f / sr); k = 1 / q; h = 1 / (1 + g * (g + k)); } double low (double x) { const double hi = (x - (g + k) * a - b) * h, bp = g * hi + a; a = g * hi + bp; const double lo = g * bp + b; b = g * bp + lo; return lo; } double high (double x) { const double hi = (x - (g + k) * a - b) * h, bp = g * hi + a; a = g * hi + bp; const double lo = g * bp + b; b = g * bp + lo; return hi; } };
    const Sonido* son = nullptr; int lugar = 0; float vel = 1, edad = 0, fin = 1, dfin = 0, gl = 0, gr = 0, cont = 1; bool listo = false; double pos = 0, base = 1; std::array<Sat, 2> sat; std::array<F2, 2> fil;
};

class Motor
{
public:
    Motor() { for (int i = 0; i < kPads; ++i) { nota[(size_t) i] = 36 + i; grupo[(size_t) i] = i == 4 || i == 5 ? 1 : 0; salida[(size_t) i] = 0; } for (auto& s : sonidos) s = nullptr; for (auto& g : golpes) g = 0; for (auto& g : fuerza) g = 0; for (auto& p : pasos) p = 0; for (auto& d : dedo) d = 0; Sinc::yo(); }
    void prepara (double sr) { rate = sr; for (auto& v : voces) v.suelta(); lim = 1; esperado = -1; libre = 0; }
    //==== lo que mueve la ventana (seguro mientras suena)
    std::array<std::atomic<const Sonido*>, kPads> sonidos; std::array<std::atomic<int>, kPads> nota, grupo, salida; std::array<std::atomic<uint8_t>, kPads> dedo;      // dedo: golpe con el raton, 1..127
    std::array<std::atomic<uint16_t>, kPatterns * kPads * kSteps> pasos; Paso paso (int p, int k, int s) const { const uint16_t x = pasos[(size_t) ((p * kPads + k) * kSteps + s)].load (std::memory_order_relaxed); return { (uint8_t) (x & 255), (uint8_t) std::max (1, x >> 8) }; } void pon (int p, int k, int s, Paso x) { pasos[(size_t) ((p * kPads + k) * kSteps + s)].store ((uint16_t) (x.v ? x.v | (x.n << 8) : 0), std::memory_order_relaxed); }
    bool usado (int p) const { for (int i = 0; i < kPads * kSteps; ++i) if (pasos[(size_t) (p * kPads * kSteps + i)].load (std::memory_order_relaxed)) return true; return false; }
    //==== lo que ve la ventana
    std::array<std::atomic<uint32_t>, kPads> golpes; std::array<std::atomic<float>, kPads> fuerza; std::atomic<int> pasoUI { -1 }, patronUI { 0 }; std::atomic<float> nivel { 0 }; std::atomic<int> vivas { 0 };
    //==== cada bloque
    struct Bloque { std::array<Ajustes, kPads> a; uint32_t mudo = 0, solo = 0; float volumen = 1, swing = 50; bool suena = false, cadena = false; int patron = 0; double bpm = 120; bool host = false; double ppq = 0; };           // host: el DAW esta corriendo; ppq: donde va
    struct Nota { int en; int pad; float v; }; static constexpr int kSal = kPads + 1; struct Salida { float* l = nullptr; float* r = nullptr; };
    void midi (int n, float v, int en) { for (int i = 0; i < kPads; ++i) if (nota[(size_t) i].load (std::memory_order_relaxed) == n) cola (en, i, v); }
    void cola (int en, int pad, float v) { if (nCola < (int) lista.size()) lista[(size_t) nCola++] = { en, pad, v }; }
    void corre (const Bloque& b, const std::array<Salida, kSal>& sal, int n)
    {
        for (int i = 0; i < kPads; ++i) if (const auto d = dedo[(size_t) i].exchange (0); d) { if (nCola < (int) lista.size()) lista[(size_t) nCola++] = { -1, i, d / 127.0f }; }
        const uint32_t callados = b.mudo | (b.solo != 0 ? ~b.solo : 0u); if (const uint32_t nuevos = callados & ~antes; nuevos != 0) for (auto& v : voces) if (v.viva() && ((nuevos >> v.pad()) & 1u)) v.apaga (0.02, rate); antes = callados; secuencia (b, n); std::sort (lista.begin(), lista.begin() + nCola, [] (const Nota& x, const Nota& y) { return x.en < y.en; }); int at = 0, k = 0;
        while (at < n) { while (k < nCola && lista[(size_t) k].en <= at) { const auto& q = lista[(size_t) k++]; const bool calla = q.en >= 0 && (((b.mudo >> q.pad) & 1u) || (b.solo != 0 && ! ((b.solo >> q.pad) & 1u))); if (! calla) golpea (q.pad, q.v); } const int hasta = std::min (n, k < nCola ? std::max (at + 1, lista[(size_t) k].en) : n); int viv = 0; for (auto& v : voces) if (v.viva()) { const int p = v.pad(); const int s = salida[(size_t) p].load (std::memory_order_relaxed); const auto& o = s > 0 && s < kSal && sal[(size_t) s].l != nullptr ? sal[(size_t) s] : sal[0]; for (int i = at; i < hasta; i += 64) if (! v.corre (b.a[(size_t) p], o.l + i, o.r + i, std::min (64, hasta - i), rate)) break; ++viv; } vivas = viv; at = hasta; }
        nCola = 0; const float rel = (float) std::exp (-1 / (0.09 * rate)); float pk = 0; for (int s = 0; s < kSal; ++s) if (sal[(size_t) s].l != nullptr) { const auto& o = sal[(size_t) s]; float v0 = vol; const float dv = (b.volumen - vol) / (float) n; if (s == 0) for (int i = 0; i < n; ++i) { v0 += dv; const float x = o.l[i] * v0 * 0.72f, y = o.r[i] * v0 * 0.72f, m = std::max (std::abs (x), std::abs (y)); env = m > env ? m : env * rel + m * (1 - rel); const float g = env > 0.97f ? 0.97f / env : 1; o.l[i] = x * g; o.r[i] = y * g; pk = std::max (pk, m * g); } else for (int i = 0; i < n; ++i) { v0 += dv; o.l[i] *= v0; o.r[i] *= v0; } } vol = b.volumen; nivel = std::max (pk, nivel.load (std::memory_order_relaxed) * 0.90f);
    }
    void calla() { for (auto& v : voces) v.apaga (0.01, rate); } double tiempoLibre() const { return libre; } void reinicia() { libre = 0; esperado = -1; }
private:
    void golpea (int p, float v)
    {
        const Sonido* s = sonidos[(size_t) p].load (std::memory_order_acquire); if (s == nullptr) return; const int g = grupo[(size_t) p].load (std::memory_order_relaxed); Voz* a = nullptr; for (auto& x : voces) { if (x.viva() && (x.pad() == p || (g > 0 && grupo[(size_t) x.pad()].load (std::memory_order_relaxed) == g))) x.apaga (x.pad() == p ? 0.007 : 0.012, rate); if (! x.viva()) a = &x; }
        if (a == nullptr) { a = &voces[0]; for (auto& x : voces) if (x.orden < a->orden) a = &x; } a->toca (s, p, v, rate); a->orden = ++cuenta; fuerza[(size_t) p] = v; ++golpes[(size_t) p];
    }
    void secuencia (const Bloque& b, int n)
    {
        if (! b.suena) { if (pasoUI.load (std::memory_order_relaxed) >= 0) pasoUI = -1; esperado = -1; if (! b.host) libre = 0; return; } const double por = b.bpm / 60 / rate; double b0, tol = 1e-9; if (b.host) { b0 = b.ppq; if (esperado >= 0 && std::abs (b0 - esperado) < 0.004) { b0 = esperado; } else tol = 0.002; } else { b0 = libre; } const double b1 = b0 + por * n; esperado = b1; if (! b.host) libre = b1;
        const double sw = std::clamp ((double) b.swing, 50.0, 75.0) / 100; std::array<int, kPatterns> uso {}; int nu = 0; if (b.cadena) for (int p = 0; p < kPatterns; ++p) if (usado (p)) uso[(size_t) nu++] = p; auto cual = [&] (int64_t compas) { return b.cadena && nu > 0 ? uso[(size_t) (((compas % nu) + nu) % nu)] : b.patron; };
        auto cuando = [sw] (int64_t s) { const int64_t par = s >= 0 ? s / 2 : (s - 1) / 2; return par * 0.5 + (s - par * 2) * 0.5 * sw; };
        for (int64_t s = (int64_t) std::floor (b0 / 0.25) - 2; cuando (s) < b1 && s < (int64_t) std::floor (b1 / 0.25) + 2; ++s)
        {
            const int64_t compas = s >= 0 ? s / kSteps : (s - kSteps + 1) / kSteps; const int q = (int) (s - compas * kSteps), p = cual (compas); const double t = cuando (s), largo = cuando (s + 1) - t; for (int k = 0; k < kPads; ++k) { const Paso x = paso (p, k, q); if (! x.v) continue; for (int j = 0; j < x.n; ++j) { const double u = t + largo * j / x.n; if (u >= b0 - tol && u < b1 - 1e-9) cola (std::clamp ((int) ((u - b0) / por), 0, n - 1), k, x.v / 127.0f * (x.n > 1 ? 0.62f + 0.38f * (float) (j + 1) / x.n : 1)); } }
        }
        const double mitad = b0; int64_t s = (int64_t) std::floor (mitad / 0.25); if (cuando (s) > mitad) --s; else if (cuando (s + 1) <= mitad) ++s; const int64_t compas = s >= 0 ? s / kSteps : (s - kSteps + 1) / kSteps; pasoUI = (int) (s - compas * kSteps); patronUI = cual (compas);
    }
    double rate = 48000, esperado = -1, libre = 0; float lim = 1, env = 0, vol = 1; uint32_t antes = 0; int64_t cuenta = 0; std::array<Voz, 40> voces; std::array<Nota, 512> lista; int nCola = 0;
};

// la onda tal como suena con sus ajustes: pico por columna, de 0 a 1. dur: segundos que caben a lo ancho
inline void ondaDe (const Sonido& s, const Ajustes& q, int cols, double dur, std::vector<float>& o)
{
    o.assign ((size_t) cols, 0.0f); Voz v; v.toca (&s, 0, 1, s.sr); Ajustes a = q; a.pan = 0; const int n = std::max (1, (int) (dur * s.sr / cols)); std::vector<float> l ((size_t) n), r ((size_t) n); for (int c = 0; c < cols; ++c) { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); const bool sigue = v.corre (a, l.data(), r.data(), n, s.sr); float p = 0; for (int i = 0; i < n; ++i) p = std::max (p, std::max (std::abs (l[(size_t) i]), std::abs (r[(size_t) i]))); o[(size_t) c] = p; if (! sigue) break; } v.suelta();
}
// oye el sonido y decide que forma tiene su explosion
inline Rasgos escucha (const Audio& a)
{
    Rasgos q; const int N = a.size(); if (N < 256) return q; std::vector<float> m ((size_t) N); for (int i = 0; i < N; ++i) m[(size_t) i] = 0.5f * (a.l[(size_t) i] + a.r[(size_t) i]) + 1e-9f; const int W = 220; std::vector<double> e; for (int i = 0; i + W <= N; i += W) { double s = 0; for (int j = 0; j < W; ++j) s += m[(size_t) (i + j)] * m[(size_t) (i + j)]; e.push_back (std::sqrt (s / W)); } double mx = 1e-9; size_t im = 0; for (size_t i = 0; i < e.size(); ++i) if (e[i] > mx) { mx = e[i]; im = i; } size_t f = im; for (size_t i = im; i < e.size(); ++i) if (e[i] > mx * 0.1) f = i; q.cola = (float) ((f - im + 1) * W / kSR);
    int g = 0; double lo = 0; for (size_t i = 0; i < std::min<size_t> (e.size(), 24); ++i) { if (e[i] > mx * 0.32 && (g == 0 || e[i] > lo * 1.7)) { ++g; lo = e[i]; } lo = std::min (std::max (lo, e[i] * 0.999), g ? std::max (e[i], lo * 0.80) : e[i]); if (e[i] < lo) lo = e[i]; } q.golpes = std::max (1, g);
    // espectro medio de los primeros 200 ms
    constexpr int M = 2048; std::vector<double> P (M / 2, 0.0); std::vector<double> re (M), im2 (M); int nf = 0; for (int i = std::max (0, (int) (im * W) - M / 4); i + M / 4 < N && nf < 12; i += M / 2, ++nf) { for (int j = 0; j < M; ++j) { re[(size_t) j] = i + j < N ? m[(size_t) (i + j)] * (0.5 - 0.5 * std::cos (2 * kPi * j / M)) : 0; im2[(size_t) j] = 0; } for (int x = 1, y = 0; x < M; ++x) { int b = M >> 1; for (; y & b; b >>= 1) y ^= b; y ^= b; if (x < y) std::swap (re[(size_t) x], re[(size_t) y]); } for (int len = 2; len <= M; len <<= 1) for (int k = 0; k < len / 2; ++k) { const double wr = std::cos (-2 * kPi * k / len), wi = std::sin (-2 * kPi * k / len); for (int x = k; x < M; x += len) { const size_t u = (size_t) x, v = (size_t) (x + len / 2); const double br = re[v] * wr - im2[v] * wi, bi = re[v] * wi + im2[v] * wr; re[v] = re[u] - br; im2[v] = im2[u] - bi; re[u] += br; im2[u] += bi; } } for (int k = 1; k < M / 2; ++k) P[(size_t) k] += re[(size_t) k] * re[(size_t) k] + im2[(size_t) k] * im2[(size_t) k]; }
    double tot = 1e-20, cen = 0, gr = 0, lg = 0, li = 1e-20, pm = 0; int nb = 0; for (int k = 1; k < M / 2; ++k) { const double h = k * kSR / M, w = P[(size_t) k]; tot += w; cen += w * h; if (h < 170) gr += w; if (h > 60 && h < 14000) { const double z = w * h; lg += std::log (z + 1e-14); li += z; ++nb; } if (w > pm) { pm = w; q.tono = (float) h; } } q.brillo = (float) (cen / tot); q.grave = (float) (gr / tot); q.ruido = (float) std::min (1.0, std::exp (lg / nb) / (li / nb) * 1.6);
    const bool tonal = q.ruido < 0.16f; if (q.grave > 0.55f && q.brillo < 900) q.tipo = ESTRELLA; else if (q.brillo < 700 && tonal) q.tipo = q.tono < 420 ? TAMBOR : ROMBO; else if (q.brillo > 4200) q.tipo = q.cola > 0.62f ? RAYOS : q.cola > 0.11f ? ABANICO : q.ruido > 0.62f && q.brillo < 7500 ? POLVO : CHISPA; else if (q.golpes >= 3) q.tipo = RACIMO; else if (q.cola > 0.70f && q.brillo > 2200) q.tipo = RAYOS; else if (tonal && q.cola > 0.10f && q.brillo < 3000) q.tipo = CINTA; else if (tonal || q.cola < 0.045f) q.tipo = ROMBO; else q.tipo = ESTALLIDO; return q;
}
} // namespace nova
