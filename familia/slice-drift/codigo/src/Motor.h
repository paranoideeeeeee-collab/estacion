// Slice Drift, sin JUCE: donde cortar y como se tocan los pedazos. Sin cambios de tono ni de velocidad, lo que sale es identico a lo que entro.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace sdr
{
constexpr int kMax = 64;
struct Sonido { std::vector<float> l, r; double sr = 48000; int n() const { return (int) l.size(); } double dura() const { return n() / sr; } };
struct Fuente { Sonido s; double razon = 1; };                                      // el sample listo para tocar: razon = cuanto mas largo quedo que el original
using FuenteP = std::shared_ptr<const Fuente>;
struct Cortes { int n = 0; std::array<double, kMax + 1> t {}; std::array<bool, kMax> rev {}, rep {}; bool aMano = false;                        // t en segundos del original; t[n] = final
    int cual (double x) const { int i = (int) (std::upper_bound (t.begin(), t.begin() + n, x) - t.begin()) - 1; return std::clamp (i, 0, std::max (0, n - 1)); } };
bool estira (const Sonido&, double razon, double tono, double formante, Sonido& sale, const std::atomic<bool>& cancela);                       // Rubber Band, en Estira.cpp

//==== donde cortar ============================================================
class Analisis                                                                     // golpes, silabas y cambios de nota. Se calcula una vez; pedir otra cantidad de cortes es inmediato
{
public:
    Analisis() = default;
    explicit Analisis (const Sonido& s)
    {
        const int esc = s.sr > 130000 ? 4 : s.sr > 70000 ? 2 : 1, A = 1024 * esc, B = 4096 * esc; H = std::max (1, (int) std::lround (s.sr / 200)); sr = s.sr; total = s.n(); n = total / H; if (n < 8) { n = 0; return; }
        x.resize ((size_t) total); float pico = 0; for (int i = 0; i < total; ++i) { x[(size_t) i] = 0.5f * (s.l[(size_t) i] + s.r[(size_t) i]); pico = std::max (pico, std::abs (x[(size_t) i])); } if (pico < 1e-5f) for (int i = 0; i < total; ++i) { x[(size_t) i] = 0.5f * (s.l[(size_t) i] - s.r[(size_t) i]); pico = std::max (pico, std::abs (x[(size_t) i])); } if (pico > 1e-6f) for (auto& v : x) v *= 0.9f / pico;
        const int a0 = bin (140, A), a1 = bin (10300, A), b0 = bin (140, B), b1 = bin (2340, B), wa = a1 - a0, wb = b1 - b0; std::vector<float> S ((size_t) (n * wa)), L ((size_t) (n * wb)); { Fft fa (A), fb (B); for (int i = 0; i < n; ++i) { fa.corre (x, i * H - A / 2); for (int k = 0; k < wa; ++k) S[(size_t) (i * wa + k)] = std::log1p (150.0f / (float) esc * fa.modulo (a0 + k)); fb.corre (x, i * H - B / 2); float e2 = 0; for (int k = 0; k < wb; ++k) { const float v = fb.modulo (b0 + k); L[(size_t) (i * wb + k)] = v; e2 += v * v; } const float q = 1 / (std::sqrt (e2) + 1e-3f); for (int k = 0; k < wb; ++k) L[(size_t) (i * wb + k)] *= q; } }
        std::vector<float> fl ((size_t) n, 0.0f), cam ((size_t) n, 0.0f); e.assign ((size_t) n, 0.0f); const int D = 9; for (int i = 4; i < n; ++i) for (int k = 0; k < wa; ++k) fl[(size_t) i] += std::max (0.0f, S[(size_t) (i * wa + k)] - S[(size_t) ((i - 4) * wa + k)]); for (int i = D; i < n - D; ++i) { float c = 0; for (int k = 0; k < wb; ++k) c += L[(size_t) ((i + D) * wb + k)] * L[(size_t) ((i - D) * wb + k)]; cam[(size_t) i] = 1 - c; } for (int i = 0; i < n; ++i) for (int k = 0; k < H; ++k) e[(size_t) i] = std::max (e[(size_t) i], std::abs (x[(size_t) (i * H + k)]));
        suaviza (fl); suaviza (cam); suaviza (e); viva.assign ((size_t) n, 0); for (int i = 0; i < n; ++i) viva[(size_t) i] = e[(size_t) i] > 0.03f; const float mf = std::max (1e-6f, *std::max_element (fl.begin(), fl.end())), mc = std::max (1e-6f, *std::max_element (cam.begin(), cam.end())); P.assign ((size_t) n, 0.0f); for (int i = 0; i < n; ++i) if (viva[(size_t) std::min (n - 1, i + 6)]) P[(size_t) i] = fl[(size_t) i] / mf + 0.55f * cam[(size_t) i] / mc; golpes = std::move (fl);
    }
    bool sirve() const { return n > 0; }
    Cortes corta (int N, bool parejo) const
    {
        Cortes c; N = std::clamp (N, 1, kMax); const double dur = total / sr; if (parejo || n == 0) { c.n = N; for (int i = 0; i <= N; ++i) c.t[(size_t) i] = dur * i / N; return c; }
        int vivos = 0; for (auto v : viva) vivos += v; const int g = std::max (2, (int) (std::min (0.115, 0.55 * vivos * H / sr / N) * sr / H)); std::vector<int> l { 0 }; auto Q = P; for (int i = 0; i < std::min (n, g); ++i) { Q[(size_t) i] = 0; Q[(size_t) (n - 1 - i)] = 0; }
        while ((int) l.size() < N) { const int i = (int) (std::max_element (Q.begin(), Q.end()) - Q.begin()); if (Q[(size_t) i] < 0.10f) break; l.push_back (i); for (int k = std::max (0, i - g); k < std::min (n, i + g); ++k) Q[(size_t) k] = 0; }
        while ((int) l.size() < N)                                                 // ya no hay cambios claros: parte lo mas largo que suene, nunca el silencio
        {
            std::sort (l.begin(), l.end()); int k = 0, mas = -1, pa = 0, pb = 0; for (size_t i = 0; i < l.size(); ++i) { const int a = l[i], b = i + 1 < l.size() ? l[i + 1] : n; int s = 0, p = -1, q = a; for (int j = a; j < b; ++j) if (viva[(size_t) j]) { ++s; if (p < 0) p = j; q = j; } if (s > mas) { mas = s; k = (int) i; pa = p < 0 ? a : p; pb = q; } } juce_ignora (k); if (pb - pa < 4) break;
            const int m = (pa + pb) / 2, v = std::max (1, (pb - pa) / 8); int d = m; for (int j = m - v; j < m + v; ++j) if (e[(size_t) j] < e[(size_t) d]) d = j; if (std::find (l.begin(), l.end(), d) != l.end()) break; l.push_back (d);
        }
        std::sort (l.begin(), l.end()); l.erase (std::unique (l.begin(), l.end()), l.end()); int w = 0; double antes = -1; for (int i : l) { const double t = i == 0 ? 0 : afina (i * H); if (w > 0 && t <= antes + 0.004) continue; c.t[(size_t) w++] = t; antes = t; } c.n = w; c.t[(size_t) w] = dur; return c;
    }
    double afina (int donde) const { const int s = std::max (0, donde - (int) (0.0125 * sr)), m = std::min (total - s, (int) (0.0075 * sr)); int d = s; for (int i = s; i < s + m; ++i) if (std::abs (x[(size_t) i]) < std::abs (x[(size_t) d])) d = i; return d / sr; }                      // un pelito antes del ataque, donde la onda pasa por cero
    double cruce (double t) const { const int c = std::clamp ((int) (t * sr), 0, std::max (0, total - 1)), v = (int) (0.002 * sr); int d = c; for (int i = std::max (0, c - v); i < std::min (total, c + v); ++i) if (std::abs (x[(size_t) i]) < std::abs (x[(size_t) d]) - 1e-9f) d = i; return x.empty() ? t : d / sr; }
    double tempo() const                                                           // 0 si no hay un pulso claro
    {
        if (n < 800) return 0; std::vector<float> g (golpes); float m = 0; for (auto v : g) m += v; m /= (float) n; for (auto& v : g) v = std::max (0.0f, v - m); double mejor = 0, bpm = 0, suma = 0; int k = 0; for (double b = 70; b < 180; b += 0.25) { const double T = 200 * 60 / b; double s = 0; int c = 0; for (int h = 1; h <= 4; ++h) { const int d = (int) std::lround (T * h); if (d >= n / 2) break; double q = 0; for (int i = 0; i + d < n; ++i) q += g[(size_t) i] * g[(size_t) (i + d)]; s += q / (n - d); ++c; } if (c == 0) continue; s = s / c * std::exp (-0.5 * std::pow (std::log2 (b / 115) / 0.6, 2)); suma += s; ++k; if (s > mejor) { mejor = s; bpm = b; } } return k > 0 && mejor > 1.6 * suma / k ? std::round (bpm) : 0;
    }
    std::vector<float> e;
private:
    template <class T> static void juce_ignora (T&) {}
    int bin (double hz, int N) const { return std::clamp ((int) std::lround (hz * N / sr), 1, N / 2 - 1); }
    void suaviza (std::vector<float>& v) const { static const float k[7] = { 0.20f, 0.176f, 0.121f, 0.065f, 0.027f, 0.009f, 0.002f }; std::vector<float> o (v.size()); const int m = (int) v.size(); for (int i = 0; i < m; ++i) { float s = 0, p = 0; for (int j = -6; j <= 6; ++j) if (i + j >= 0 && i + j < m) { const float q = k[(size_t) std::abs (j)]; s += q * v[(size_t) (i + j)]; p += q; } o[(size_t) i] = s / p; } v.swap (o); }
    struct Fft                                                                     // simple y separada en partes, para que el compilador la haga rapida
    {
        int N; std::vector<float> v, wr, wi, re, im; std::vector<int> orden; explicit Fft (int n) : N (n), v ((size_t) n), wr ((size_t) n), wi ((size_t) n), re ((size_t) n), im ((size_t) n), orden ((size_t) n)
        { for (int k = 0; k < N; ++k) v[(size_t) k] = 0.5f - 0.5f * std::cos (6.2831853f * (float) k / (float) N); for (int h = 1; h < N; h *= 2) for (int j = 0; j < h; ++j) { wr[(size_t) (h + j)] = std::cos (3.14159265f * (float) j / (float) h); wi[(size_t) (h + j)] = -std::sin (3.14159265f * (float) j / (float) h); } for (int i = 0, j = 0; i < N; ++i) { orden[(size_t) i] = j; int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; } }
        void corre (const std::vector<float>& x, int c)
        {
            const int T = (int) x.size(); for (int i = 0; i < N; ++i) { const int k = orden[(size_t) i], q = c + k; re[(size_t) i] = q >= 0 && q < T ? x[(size_t) q] * v[(size_t) k] : 0.0f; } std::fill (im.begin(), im.end(), 0.0f);
            for (int h = 1; h < N; h *= 2) { const float *cr = wr.data() + h, *ci = wi.data() + h; for (int a = 0; a < N; a += 2 * h) { float *r0 = re.data() + a, *i0 = im.data() + a, *r1 = r0 + h, *i1 = i0 + h; for (int j = 0; j < h; ++j) { const float x1 = r1[j] * cr[j] - i1[j] * ci[j], y1 = r1[j] * ci[j] + i1[j] * cr[j]; r1[j] = r0[j] - x1; i1[j] = i0[j] - y1; r0[j] += x1; i0[j] += y1; } } }
        }
        float modulo (int k) const { return std::sqrt (re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]); }
    };
    int H = 240, n = 0, total = 0; double sr = 48000; std::vector<float> x, P, golpes; std::vector<uint8_t> viva;
};

//==== tocar ===================================================================
struct Ajustes { double ataque = 0.002, suelta = 0.03; float volumen = 1; bool thru = false, reversa = false, repite = false, varios = false; };
class Motor
{
public:
    static constexpr int kVoces = 32; std::array<std::atomic<uint32_t>, kMax> golpes {}; std::array<std::atomic<float>, kMax> van {}; std::atomic<float> nivel { 0 };       // para dibujar: cuantas veces sono cada corte y por donde va (-1: callado)
    Motor() { for (auto& v : van) v = -1; } void prepara (double r) { sr = r; calla(); } void calla() { for (auto& v : voces) v = {}; for (auto& v : van) v = -1; } bool suena() const { for (auto& v : voces) if (v.viva) return true; return false; }
    void ponFuente (FuenteP f) { if (f == fuente) return; const auto vieja = fuente; fuente = std::move (f); for (int i = 0; i < kVoces; ++i) { auto& v = voces[(size_t) i]; if (! v.viva || v.fantasma) continue; if (fuente == nullptr || otra) { corta (v, 0.006); continue; } espectro (v, 0.012); const double k = fuente->razon / v.f->razon; v.f = fuente; v.pos = (int) std::lround (v.pos * k); v.a = (int) std::lround (v.a * k); v.b = (int) std::lround (v.b * k); v.mez = 0; v.pasoMez = (float) (1 / (0.012 * sr)); } otra = false; }
    void otraMuestra() { otra = true; }                                             // lo siguiente que llegue ya no es la misma grabacion
    Cortes cortes; Ajustes aj;
    void toca (int i, int tecla, float fuerza)
    {
        if (fuente == nullptr || i < 0 || i >= cortes.n) return; for (auto& v : voces) if (v.viva && ! v.fantasma && (v.tecla == tecla || ! aj.varios)) corta (v, 0.006); auto* v = libre(); if (v == nullptr) return; const double k = fuente->razon * sr; const int fin = fuente->s.n(); auto en = [&] (double t) { return std::clamp ((int) std::lround (t * k), 0, fin); }; *v = {}; v->viva = true; v->tecla = tecla; v->gan = fuerza; v->f = fuente; v->rev = aj.reversa != cortes.rev[(size_t) i]; v->rep = aj.repite != cortes.rep[(size_t) i]; v->thru = aj.thru; v->a = v->thru ? 0 : en (cortes.t[(size_t) i]); v->b = v->thru ? fin : en (cortes.t[(size_t) i + 1]); if (v->b - v->a < 2) { *v = {}; return; } v->pos = v->rev ? en (cortes.t[(size_t) i + 1]) - 1 : en (cortes.t[(size_t) i]); v->env = 0; v->paso = (float) (1 / std::max (1.0, aj.ataque * sr)); if (aj.ataque <= 0 ) v->env = 1; v->corte = -1; marca (*v);
    }
    void suelta (int tecla) { for (auto& v : voces) if (v.viva && ! v.fantasma && v.fase != 2 && v.tecla == tecla) corta (v, std::max (0.003, aj.suelta)); }
    void sueltaTodo() { for (auto& v : voces) if (v.viva && ! v.fantasma && v.fase != 2) corta (v, std::max (0.003, aj.suelta)); }
    void corre (float* L, float* R, int n)                                         // suma a lo que haya
    {
        for (auto& v : voces) if (v.viva) una (v, L, R, n); std::array<float, kMax> d; d.fill (-1); for (auto& v : voces) if (v.viva && ! v.fantasma && v.fase != 2) { marca (v); if (v.corte >= 0) d[(size_t) v.corte] = std::max (d[(size_t) v.corte], v.va); } for (size_t i = 0; i < kMax; ++i) van[i].store (d[i], std::memory_order_relaxed);
    }
private:
    struct Voz { bool viva = false, fantasma = false, rev = false, rep = false, thru = false; int tecla = -1, corte = -1, fase = 0, pos = 0, a = 0, b = 0; float gan = 1, env = 0, paso = 1, mez = 1, pasoMez = 0, va = 0; FuenteP f; };
    void corta (Voz& v, double seg) { v.fase = 2; v.paso = v.env / (float) std::max (1.0, seg * sr); if (v.env <= 0) v = {}; }
    Voz* libre() { for (auto& v : voces) if (! v.viva) return &v; Voz* m = nullptr; for (auto& v : voces) if (v.fantasma && (m == nullptr || v.env * v.mez < m->env * m->mez)) m = &v; if (m == nullptr) m = &voces[0]; return m; }
    void espectro (const Voz& v, double seg) { auto* g = libre(); if (g == nullptr || g == &v) return; *g = v; g->fantasma = true; g->fase = 2; g->paso = g->env / (float) std::max (1.0, seg * sr); g->env *= 1; if (g->env <= 0) *g = {}; }
    void marca (Voz& v) { const double t = v.pos / (v.f->razon * sr); const int c = cortes.cual (t); if (c < cortes.n) { v.va = (float) std::clamp ((t - cortes.t[(size_t) c]) / std::max (1e-6, cortes.t[(size_t) c + 1] - cortes.t[(size_t) c]), 0.0, 1.0); if (v.rev) v.va = 1 - v.va; } if (c != v.corte) { v.corte = c; golpes[(size_t) c].fetch_add (1, std::memory_order_relaxed); } }
    void una (Voz& v, float* L, float* R, int n)
    {
        const auto *l = v.f->s.l.data(), *r = v.f->s.r.data(); const int d = v.rev ? -1 : 1, fin = v.f->s.n(), largo = v.b - v.a, x = std::max (1, std::min ((int) (0.005 * sr), largo / 4)), q = std::max (1, std::min ((int) (0.003 * sr), largo / 4));
        for (int i = 0; i < n; ++i)
        {
            if (v.pos < 0 || v.pos >= fin) { v = {}; return; }
            if (! v.fantasma && v.fase != 2) { const int falta = v.rev ? v.pos - v.a : v.b - 1 - v.pos; if (v.rep && falta < x) { espectro (v, x / sr); v.pos = v.rev ? v.b - 1 : v.a; v.mez = 0; v.pasoMez = 1.0f / (float) x; if (v.thru) v.corte = -1; else golpes[(size_t) v.corte].fetch_add (1, std::memory_order_relaxed); } else if (! v.rep && falta < q) { v.fase = 2; v.paso = v.env / (float) q; } }
            const float g = v.gan * v.env * v.mez; L[i] += l[v.pos] * g; R[i] += r[v.pos] * g; v.pos += d; if (v.mez < 1) v.mez = std::min (1.0f, v.mez + v.pasoMez); if (v.fase == 0) { v.env += v.paso; if (v.env >= 1) { v.env = 1; v.fase = 1; } } else if (v.fase == 2) { v.env -= v.paso; if (v.env <= 1e-5f) { v = {}; return; } }
        }
    }
    std::array<Voz, kVoces> voces; FuenteP fuente; double sr = 48000; bool otra = false;
};
} // namespace sdr
