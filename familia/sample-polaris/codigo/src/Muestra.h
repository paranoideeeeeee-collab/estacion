#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

// El sonido que se toca y todo lo que se sabe de el: que nota es, donde empieza cada vuelta de la onda (las marcas) y que pedazo se puede sostener.
namespace spl
{
using Pista = std::vector<float>; static constexpr double kPi = 3.14159265358979;
struct Sonido { Pista l, r; double sr = 48000; bool doble = false; int n() const { return (int) l.size(); } double dura() const { return n() / sr; } };
struct Marca { double pos, largo; float gana; bool voz; float desvio = 0; };                           // largo: cuanto mide la vuelta; gana: para que el sostenido no suba y baje
inline float curva (const float* x, int n, double p)                                 // lectura suave entre muestras
{
    const int i = (int) std::floor (p); if (i < 1 || i + 2 >= n) return i >= 0 && i < n ? x[i] : 0.0f; const float f = (float) (p - i), a = x[i - 1], b = x[i], c = x[i + 1], d = x[i + 2]; return ((((d - a) * 0.5f + (b - c) * 1.5f) * f + (a - 2.5f * b + 2 * c - 0.5f * d)) * f + (c - a) * 0.5f) * f + b;
}

class Fft                                                                          // chica, solo para analizar
{
public:
    explicit Fft (int o) : n (1 << o), re ((size_t) n), im ((size_t) n), wr ((size_t) n), wi ((size_t) n), rev ((size_t) n) { for (int m = 1; m < n; m *= 2) for (int j = 0; j < m; ++j) { wr[(size_t) (m + j)] = (float) std::cos (-kPi * j / m); wi[(size_t) (m + j)] = (float) std::sin (-kPi * j / m); } for (int i = 0; i < n; ++i) { int r = 0; for (int b = 0; b < o; ++b) r |= ((i >> b) & 1) << (o - 1 - b); rev[(size_t) i] = r; } }
    void va()
    {
        for (int i = 0; i < n; ++i) if (const int j = rev[(size_t) i]; j > i) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
        for (int m = 1; m < n; m *= 2) for (int k = 0; k < n; k += 2 * m) mariposa (re.data() + k, im.data() + k, re.data() + k + m, im.data() + k + m, wr.data() + m, wi.data() + m, m);
    }
    const int n; Pista re, im;
private:
    static void mariposa (float* __restrict ar, float* __restrict ai, float* __restrict br, float* __restrict bi, const float* __restrict c, const float* __restrict s, int m) { for (int j = 0; j < m; ++j) { const float x = br[j] * c[j] - bi[j] * s[j], y = br[j] * s[j] + bi[j] * c[j], p = ar[j], q = ai[j]; ar[j] = p + x; ai[j] = q + y; br[j] = p - x; bi[j] = q - y; } }
    Pista wr, wi; std::vector<int> rev;
};

inline Pista mitad (const Pista& x)                                                  // la mitad de muestras, sin que lo agudo se cuele
{
    static const std::vector<float> h = [] { std::vector<float> v (48); double s = 0; for (int i = 0; i < 48; ++i) { const double t = i - 23.5, a = kPi * t * 0.46, u = (i + 0.5) / 48; v[(size_t) i] = (float) (std::sin (a) / a * (0.42 - 0.5 * std::cos (2 * kPi * u) + 0.08 * std::cos (4 * kPi * u))); s += v[(size_t) i]; } for (auto& q : v) q /= (float) s; return v; }();
    const int n = (int) x.size(), m = n / 2; Pista y ((size_t) m); for (int i = 0; i < m; ++i) { float s = 0; for (int k = 0; k < 48; ++k) { const int j = 2 * i + k - 23; if (j >= 0 && j < n) s += h[(size_t) k] * x[(size_t) j]; } y[(size_t) i] = s; } return y;          // la muestra i cae en 2i + 0.5
}

struct Muestra
{
    static constexpr int kNiveles = 5, kAlto = 120, kAncho = 220, kTabla = 73; static constexpr double kMin = 48, kMax = 1500, kGrave = 90, kAgudo = 7000;
    Sonido s; Pista ml[kNiveles], mr[kNiveles]; std::vector<Marca> marcas; double raiz = 261.6256; int nota = 60; bool afinado = false, sostiene = false; int a0 = 0, a1 = 0; double la = 0, lb = 0, cruce = 1; float nivel = 1, tabla[kTabla] {}; std::vector<float> retrato; double masLargo = 1; float arrastra = 0.13f; bool vacio = false;
    double octavas() const { return std::log2 (kAgudo / kGrave); }

    static std::shared_ptr<Muestra> hace (Sonido q, bool lista = false)
    {
        auto m = std::make_shared<Muestra>(); while (! lista && q.sr > 56000) { q.l = mitad (q.l); if (q.doble) q.r = mitad (q.r); q.sr /= 2; } if (! lista) recorta (q); m->s = std::move (q); m->analiza(); return m;
    }
    float en (int nv, int c, double p) const { const auto& v = c && s.doble ? mr[nv] : ml[nv]; if (nv > 0) p = (p - ((1 << nv) - 1) * 0.5) / (1 << nv); return curva (v.data(), (int) v.size(), p); }

private:
    static void recorta (Sonido& q)                                                  // fuera el silencio de los lados
    {
        const int n = q.n(), h = std::max (1, (int) (q.sr * 0.002)); if (n < 64) return; std::vector<float> e; float mx = 0; for (int i = 0; i < n; i += h) { float a = 0; for (int k = i; k < std::min (n, i + h); ++k) a = std::max (a, std::max (std::abs (q.l[(size_t) k]), q.doble ? std::abs (q.r[(size_t) k]) : 0.0f)); e.push_back (a); mx = std::max (mx, a); } if (mx < 1e-6f) return; int a = 0, b = (int) e.size() - 1; while (a < b && e[(size_t) a] < mx * 0.018f) ++a; while (b > a && e[(size_t) b] < mx * 0.004f) --b; const int i0 = std::max (0, (a - 2) * h), i1 = std::min (n, (b + 6) * h); if (i1 - i0 < 64) return;
        for (auto* v : { &q.l, &q.r }) if (! v->empty()) { *v = Pista (v->begin() + i0, v->begin() + i1); const int f = std::min (i1 - i0, (int) (q.sr * 0.004)), en = std::min (f, (int) (q.sr * 0.0015)); for (int i = 0; i < en; ++i) (*v)[(size_t) i] *= (float) i / (float) en; for (int i = 0; i < f; ++i) (*v)[v->size() - 1 - (size_t) i] *= (float) i / (float) f; }
    }
    struct Cuadro { double f = 0; float r = 0, e = 0; };
    void analiza()
    {
        ml[0] = s.l; if (s.doble) mr[0] = s.r; for (int k = 1; k < kNiveles; ++k) { ml[k] = mitad (ml[k - 1]); if (s.doble) mr[k] = mitad (mr[k - 1]); }
        const int n = s.n(); Pista x (s.l); if (s.doble) for (int i = 0; i < n; ++i) x[(size_t) i] = (x[(size_t) i] + s.r[(size_t) i]) * 0.5f; const double sr = s.sr; { float pk = 0; for (auto v : x) pk = std::max (pk, std::abs (v)); vacio = pk < 1e-5f; }
        // el tono, por parecido consigo mismo
        const Pista x2 = mitad (x); const double s2 = sr / 2; const int n2 = (int) x2.size(), h = std::max (2, (int) (sr * 0.008)), W = (int) (s2 / kMin * 2.05); int o = 1; while ((1 << o) < W * 2) ++o; Fft fft (o); const int tMin = std::max (4, (int) (s2 / kMax)), tMax = (int) (s2 / kMin); std::vector<Cuadro> cu; auto &z = fft.re, &zi = fft.im; std::vector<double> ac ((size_t) W + 1, 0.0); std::vector<float> r ((size_t) tMax + 2); float eMax = 0;
        auto parecido = [&] (int c) { std::fill (z.begin(), z.end(), 0.0f); std::fill (zi.begin(), zi.end(), 0.0f); const int a = c / 2 - W / 2; double E = 0; for (int i = 0; i < W; ++i) { const int j = a + i; const float v = j >= 0 && j < n2 ? x2[(size_t) j] : 0.0f; z[(size_t) i] = v; E += (double) v * v; ac[(size_t) i + 1] = E; } fft.va(); for (size_t i = 0; i < z.size(); ++i) { z[i] = z[i] * z[i] + zi[i] * zi[i]; zi[i] = 0; } fft.va(); for (int t = 0; t <= tMax + 1; ++t) { const double m = ac[(size_t) (W - t)] + (E - ac[(size_t) t]); r[(size_t) t] = m > 1e-9 ? (float) (2.0 * z[(size_t) t] / fft.n / m) : 0.0f; } return (float) std::sqrt (E / W); };
        auto fino = [&] (int t) { const float a = r[(size_t) t - 1], b = r[(size_t) t], c = r[(size_t) t + 1], d = a - 2 * b + c; return t + (std::abs (d) > 1e-9f ? 0.5 * (a - c) / d : 0.0); };
        for (int c = h / 2; c < n; c += h) { Cuadro q; q.e = parecido (c); eMax = std::max (eMax, q.e); int t = 1; while (t < tMax && r[(size_t) t] > 0) ++t; t = std::max (t, tMin); float mejor = 0; for (int k = t; k <= tMax; ++k) mejor = std::max (mejor, r[(size_t) k]); for (int k = std::max (t, 2); k <= tMax; ++k) if (r[(size_t) k] >= mejor * 0.92f && r[(size_t) k] >= r[(size_t) k - 1] && r[(size_t) k] >= r[(size_t) k + 1]) { q.f = s2 / fino (k); q.r = r[(size_t) k]; break; } cu.push_back (q); }
        auto hayVoz = [&] (const Cuadro& q, float u) { return q.r > u && q.f > 0 && q.e > eMax * 0.03f; }; std::vector<std::pair<double, double>> pesos; auto mediana = [&pesos] { std::sort (pesos.begin(), pesos.end()); double t = 0, a = 0; for (auto& p : pesos) t += p.second; for (auto& p : pesos) { a += p.second; if (a >= t / 2) return p.first; } return 0.0; }; int voces = 0; for (auto& q : cu) if (hayVoz (q, 0.8f)) { pesos.push_back ({ std::log2 (q.f), (double) q.e * q.r }); ++voces; } const bool tono = ! vacio && ! golpe (x) && voces * h > sr * 0.05 && voces > (int) cu.size() / 12;
        if (tono)
        {
            { double me = -1, f0 = 0; for (double c = std::log2 (kMin); c < std::log2 (kMax); c += 1 / 48.0) { double t = 0; for (auto& p : pesos) if (const double d = std::abs (p.first - c) * 12; d < 0.7) t += p.second * (1 - d / 0.7 * 0.5); if (t > me) { me = t; f0 = c; } } double a = 0, b = 0; for (auto& p : pesos) if (std::abs (p.first - f0) * 12 < 0.7) { a += p.first * p.second; b += p.second; } raiz = std::exp2 (b > 0 ? a / b : f0); } int k = 0; for (int c = h / 2; c < n; c += h, ++k) { auto& q = cu[(size_t) k]; if (! hayVoz (q, 0.8f)) continue; const double d = std::log2 (q.f / raiz); if (std::abs (std::abs (d) - 1) > 0.12) continue; parecido (c); const int t0 = (int) (s2 / raiz); int b = t0; for (int t = std::max (2, (int) (t0 * 0.9)); t <= std::min (tMax, (int) (t0 * 1.1)); ++t) if (r[(size_t) t] > r[(size_t) b]) b = t; if (b >= 2 && b <= tMax && r[(size_t) b] > q.r * 0.86f) { q.f = s2 / fino (b); q.r = r[(size_t) b]; } }
            auto f = cu; for (int i = 2; i + 2 < (int) cu.size(); ++i) if (hayVoz (cu[(size_t) i], 0.8f)) { double v[5]; int m = 0; for (int j = -2; j <= 2; ++j) if (hayVoz (f[(size_t) (i + j)], 0.8f)) v[m++] = f[(size_t) (i + j)].f; if (m == 5) { std::sort (v, v + 5); cu[(size_t) i].f = v[2]; } }
        }
        // una marca por vuelta de la onda, siempre en el mismo lugar del dibujo
        auto cual = [&] (double p) -> const Cuadro& { return cu[(size_t) std::clamp ((int) (p / h), 0, (int) cu.size() - 1)]; }; double p = 0; bool antes = false; while (p < n - 2)
        {
            const auto& q = cual (p); if (! tono || ! hayVoz (q, 0.72f)) { const double L = sr * 0.005; marcas.push_back ({ p, L, 1, false }); p += L; antes = false; continue; } const double L = sr / q.f; double en = p; if (! antes) { float mx = -1; for (int i = (int) p; i < std::min ((double) n, p + L); ++i) if (std::abs (x[(size_t) i]) > mx) { mx = std::abs (x[(size_t) i]); en = i; } } marcas.push_back ({ en, L, 1, true }); antes = true;
            const int m = std::max (4, (int) (L * 0.5)); const double base = marcas.back().pos; double mejor = -2, d0 = L; std::vector<double> v; const int a = (int) (L * 0.84), b = (int) (L * 1.16) + 1; const int ce = (int) std::lround (base); for (int d = a; d <= b; ++d) { double sxy = 0, sx = 1e-12, sy = 1e-12; for (int i = -m; i <= m; ++i) { const int u = ce + i, z2 = u + d; if (u < 0 || z2 >= n) continue; const double A = x[(size_t) u], B = x[(size_t) z2]; sxy += A * B; sx += A * A; sy += B * B; } v.push_back (sxy / std::sqrt (sx * sy) - 0.12 * std::abs (d - L) / L); if (v.back() > mejor) { mejor = v.back(); d0 = d; } } const int k = (int) d0 - a; if (k > 0 && k + 1 < (int) v.size()) { const double y0 = v[(size_t) k - 1], y1 = v[(size_t) k], y2 = v[(size_t) k + 1], c = y0 - 2 * y1 + y2; if (std::abs (c) > 1e-12) d0 += 0.5 * (y0 - y2) / c; } p = std::max (base + L * 0.5, base + d0); marcas.back().largo = std::min (p - base, L * 1.2);
        }
        if (marcas.empty()) marcas.push_back ({ 0, sr * 0.005, 1, false }); for (auto& m : marcas) masLargo = std::max (masLargo, m.largo); auto fuerza = [&] (double c, double R) { double t = 0; int k = 0; for (int i = std::max (0, (int) (c - R)); i < std::min (n, (int) (c + R)); ++i, ++k) t += (double) x[(size_t) i] * x[(size_t) i]; return std::sqrt (t / std::max (1, k)); }; std::vector<double> e; for (auto& m : marcas) e.push_back (fuerza (m.pos, std::max (m.largo, sr * 0.008))); const int M = (int) marcas.size();
        if (tono)                                                                     // el pedazo mas largo que se queda en su nota
        {
            auto o2 = e; std::sort (o2.begin(), o2.end()); const double alto = o2[(size_t) (o2.size() * 0.95)]; for (float limpio : { 0.93f, 0.8f, 0.0f }) for (double u : { 0.4, 0.15 }) for (double semis : { 0.5, 1.0, 48.0 }) { if (afinado) break; int ini = -1, ba = 0, bb = -1, hoyo = 0; for (int i = 0; i <= M; ++i) { const bool ok = i < M && marcas[(size_t) i].voz && e[(size_t) i] > alto * u && cual (marcas[(size_t) i].pos).r > limpio && std::abs (std::log2 (sr / cual (marcas[(size_t) i].pos).f / (sr / raiz))) * 12 < semis; if (ok) { if (ini < 0) ini = i; hoyo = 0; } else if (ini >= 0 && (i == M || ! marcas[(size_t) i].voz || ++hoyo > 2)) { const int f = i - hoyo - 1; if (f - ini > bb - ba) { ba = ini; bb = f; } ini = -1; hoyo = 0; } } const int q = std::min (4, (bb - ba) / 6); ba += q; bb -= q; if (bb - ba >= 5 && marcas[(size_t) bb].pos - marcas[(size_t) ba].pos > sr * 0.045) { a0 = ba; a1 = bb; afinado = sostiene = true; } }
            if (afinado) { pesos.clear(); for (int i = a0; i <= a1; ++i) pesos.push_back ({ std::log2 (cual (marcas[(size_t) i].pos).f), e[(size_t) i] }); raiz = std::exp2 (mediana()); std::vector<double> d; for (auto& m : marcas) d.push_back (m.voz ? std::log2 (cual (m.pos).f / raiz) * 12 : 0.0); const int w = std::max (3, (int) (0.13 * raiz)); for (int i = 0; i < M; ++i) { double t = 0; if (i >= a0 && i <= a1) { int k = 0; const int q = std::min ({ w, i - a0, a1 - i }); for (int j = i - q; j <= i + q; ++j, ++k) t += d[(size_t) j]; t /= k; } marcas[(size_t) i].desvio = (float) std::clamp ((d[(size_t) i] - t) * 0.4, -0.35, 0.35); } }
        }
        if (! afinado) { for (auto& m : marcas) m.voz = false; float mejor = 0.55f; double f = 0; for (auto& q : cu) if (q.e > eMax * 0.3f && q.r > mejor && q.f > 60) { mejor = q.r; f = q.f; } raiz = f > 0 ? f : 261.6256; a0 = 0; a1 = M - 1; sostenido (x, e); }
        nota = std::clamp ((int) std::lround (69 + 12 * std::log2 (raiz / 440)), 0, 127); double suma = 0; int k = 0; float pico = 0; for (auto v : x) pico = std::max (pico, std::abs (v)); const int i0 = sostiene ? a0 : 0, i1 = sostiene ? a1 : M - 1; for (int i = i0; i <= i1; ++i, ++k) suma += e[(size_t) i] * e[(size_t) i]; const double med = std::sqrt (suma / std::max (1, k)); nivel = (float) (sostiene ? std::min (0.17 / std::max (1e-6, med), 1.6 / std::max (1e-6f, pico)) : std::min (0.26 / std::max (1e-6, med), 0.85 / std::max (1e-6f, pico)));
        if (afinado) { for (int i = a0; i <= a1; ++i) { const double g = std::clamp (med / std::max (1e-9, e[(size_t) i]), 0.4, 2.5), b = std::min (1.0, (i - a0) / 10.0); marcas[(size_t) i].gana = (float) std::pow (g, b); } const auto& A = marcas[(size_t) a0]; const auto& B = marcas[(size_t) a1]; la = A.pos; lb = B.pos; auto cr = [&] { cruce = std::max (A.largo, std::min ((lb - la) * 0.35, sr * 0.09)); }; cr(); for (int i = a0 + 1; i < a1 - 4 && la < cruce + 2; ++i) { la = marcas[(size_t) i].pos; cr(); } }
        mide (x); dibuja (x);
    }
    void sostenido (const Pista& x, const std::vector<double>& e)                       // un acorde o una cuerda tambien se pueden sostener; un golpe suena una vez
    {
        const int n = (int) x.size(), M = (int) marcas.size(); const double sr = s.sr; if (n < sr * 0.35) return; double mx = 0; for (auto v : e) mx = std::max (mx, v); int a = M * 35 / 100, b = M * 85 / 100; double lo = 1e9, hi = 0; for (int i = a; i < b; ++i) { lo = std::min (lo, e[(size_t) i]); hi = std::max (hi, e[(size_t) i]); } if (hi < mx * 0.3 || lo < hi * 0.35) return; const int A = (int) marcas[(size_t) a].pos, B0 = (int) marcas[(size_t) b].pos, v = (int) std::min (sr * 0.05, (double) A), R = (int) std::min (sr * 0.06, (B0 - A) * 0.4); double me = -2; int bb = B0; for (int B = B0 - R; B < std::min (n, B0 + R); B += 2) { double sxy = 0, sx = 1e-12, sy = 1e-12; for (int i = -v; i < 0; i += 3) { const double p = x[(size_t) (A + i)], q = x[(size_t) (B + i)]; sxy += p * q; sx += p * p; sy += q * q; } const double c = sxy / std::sqrt (sx * sy); if (c > me) { me = c; bb = B; } } la = A; lb = bb; cruce = std::min ((lb - la) * 0.3, std::min (sr * 0.12, la * 0.9)); sostiene = cruce > 32;
    }
    bool golpe (const Pista& x) const                                                 // un tambor: pega y se cae enseguida
    {
        const int h = std::max (1, (int) (s.sr * 0.012)), n = (int) x.size(); std::vector<double> e; double mx = 0; int im = 0; for (int i = 0; i + h <= n; i += h) { double t = 0; for (int k = i; k < i + h; ++k) t += (double) x[(size_t) k] * x[(size_t) k]; e.push_back (std::sqrt (t / h)); if (e.back() > mx) { mx = e.back(); im = (int) e.size() - 1; } } if (e.size() < 3 || im > 4) return false; int f = im; while (f < (int) e.size() && e[(size_t) f] > mx * 0.1) ++f; return (f - im) * h < s.sr * 0.3 && e[(size_t) std::min ((int) e.size() - 1, (im + f) / 2)] < mx * 0.5;
    }
    void mide (const Pista& x)                                                        // al subir o bajar la nota cambia la fuerza: aqui se mide cuanto
    {
        for (auto& t : tabla) t = 1; if (! afinado) return; const double sr = s.sr; const int n = (int) x.size(), T = (int) (sr * 0.07); double ref = 0; { int k = 0; for (int i = (int) la; i < (int) lb; ++i, ++k) ref += (double) x[(size_t) i] * x[(size_t) i]; ref = std::max (1e-9, std::sqrt (ref / std::max (1, k))); } Pista y ((size_t) T); auto prueba = [&] (double semis, double fo) { const double f = raiz * std::exp2 (semis / 12); std::fill (y.begin(), y.end(), 0.0f); double c = 0; int k = 0; const int R = std::max (1, a1 - a0), por = std::max (1, (int) (T * f / sr / 5)); while (c < T + masLargo) { const auto& m = marcas[(size_t) (a0 + ((k % por + k / por * (R / 5)) % R))]; const double P = sr / f, L = std::min (m.largo / fo, 6 * P); ++k; for (int i = std::max (0, (int) std::ceil (c - L)); i < std::min ((double) T, c + L); ++i) { const double t = i - c; y[(size_t) i] += m.gana * curva (x.data(), n, m.pos + t * fo) * (float) (0.5 + 0.5 * std::cos (kPi * t / L)); } c += P; } double t = 0; for (auto v : y) t += (double) v * v; return std::max (1e-9, std::sqrt (t / T)) / ref; };
        const double cae = -20 * std::log10 (std::max (prueba (12, 1), prueba (19, 1))); arrastra = (float) (0.13 + 0.87 * std::clamp ((cae - 8) / 8, 0.0, 1.0)); for (int q = 0; q < kTabla; ++q) tabla[q] = (float) std::pow (prueba (q - 36, std::exp2 ((q - 36) * arrastra / 12)), -0.88);          // una flauta casi no tiene voz propia: ahi el cuerpo sube con la nota
    }
    void dibuja (const Pista& x)                                                       // tiempo a lo ancho, de grave a agudo hacia arriba: cada sonido tiene su propia cara
    {
        constexpr int N = 4096; Fft fft (12); auto& z = fft.re; const int n = (int) x.size(), v = std::min (N, (int) (s.sr * 0.0625)); std::vector<float> a ((size_t) (kAlto * kAncho)); float mx = 1e-9f; for (int i = 0; i < kAncho; ++i) { const int c = (int) ((i + 0.5) / kAncho * n); for (int k = 0; k < N; ++k) { const int j = c - v / 2 + k; z[(size_t) k] = k < v && j >= 0 && j < n ? x[(size_t) j] * (float) (0.5 - 0.5 * std::cos (2 * kPi * k / v)) : 0.0f; } std::fill (fft.im.begin(), fft.im.end(), 0.0f); fft.va(); auto mg = [&] (int j) { return std::hypot (fft.re[(size_t) j], fft.im[(size_t) j]); }; for (int f = 0; f < kAlto; ++f) { const double hz = kGrave * std::pow (kAgudo / kGrave, (f + 0.5) / kAlto), b = hz / s.sr * N; const int j = std::min (N / 2 - 2, (int) b); const double q = b - j; const float m = (float) ((mg (j) * (1 - q) + mg (j + 1) * q) * std::pow (hz / 300, 0.45)); a[(size_t) (f * kAncho + i)] = m; mx = std::max (mx, m); } }
        for (auto& q : a) q = std::pow (std::clamp ((20 * std::log10 (q / mx + 1e-6f) + 48) / 48, 0.0f, 1.0f), 1.1f); retrato.assign (a.size(), 0.0f); for (int f = 0; f < kAlto; ++f) for (int i = 0; i < kAncho; ++i) { float t = 0, w = 0; for (int df = -1; df <= 1; ++df) for (int di = -2; di <= 2; ++di) { const int F = f + df, I = i + di; if (F < 0 || F >= kAlto || I < 0 || I >= kAncho) continue; const float g = std::exp (-(float) (df * df) - (float) (di * di) * 0.35f); t += g * a[(size_t) (F * kAncho + I)]; w += g; } retrato[(size_t) (f * kAncho + i)] = t / w; }
    }
};
using MuestraP = std::shared_ptr<const Muestra>;
}
