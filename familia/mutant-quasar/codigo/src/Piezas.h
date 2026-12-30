#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Piezas chicas con las que se arma todo: filtros, sobremuestreo, transformada, linea de retardo, cambio de tono
namespace muq
{
constexpr float kPi = 3.14159265f, kTau = 6.28318531f;
inline float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
inline float cl (float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float suave (float t) { t = cl (t, 0, 1); return t * t * (3 - 2 * t); }
inline float tanhx (float x) { x = cl (x, -4.97f, 4.97f); const float q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28))); }
struct Azar { uint32_t s = 1234567u; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xffffff) / 16777215.0f; } float pm() { return 2 * (*this)() - 1; } };

struct Uno { float z = 0, a = 0; void frec (float f, double sr) { a = 1 - std::exp (-kTau * f / (float) sr); } float lp (float x) { return z += a * (x - z); } float hp (float x) { return x - lp (x); } void limpia() { z = 0; } };
struct Svf
{
    float a = 0, b = 0, g = 0, k = 1, d = 0, low = 0, band = 0; void pon (float f, float q, double sr) { g = std::tan (kPi * cl (f, 10, (float) sr * 0.46f) / (float) sr); k = 1 / q; d = 1 / (1 + g * (g + k)); }
    float pasa (float x) { const float v3 = x - b; band = d * (a + g * v3); low = b + g * band; a = 2 * band - a; b = 2 * low - b; return low; } float alto (float x) const { return x - k * band - low; } void limpia() { a = b = 0; }
};
struct Medio                                                                        // filtro de media banda, para sobremuestrear por 2
{
    static constexpr float A[4] = { 0.07711507983241622f, 0.4820706250610472f, 0.7968204713315797f, 0.9412514277740471f }, B[4] = { 0.2659685265210946f, 0.6651041532634957f, 0.8841015085506159f, 0.9820054141886075f }; float xa[4] {}, xb[4] {};
    void sube (float x, float& p, float& q) { p = cadenaS (A, xa, ya, x); q = cadenaS (B, xb, yb, x); } float baja (float p, float q) { const float u = cadenaS (A, xa, ya, q), v = cadenaS (B, xb, yb, p); return 0.5f * (u + v); }
    float ya[4] {}, yb[4] {}; static float cadenaS (const float* c, float* x1, float* y1, float x) { for (int i = 0; i < 4; ++i) { const float y = x1[i] + c[i] * (x - y1[i]); x1[i] = x; y1[i] = y; x = y; } return x; } void limpia() { *this = Medio(); }
};
struct Por4 { Medio u1, u2, d1, d2; template <class F> float pasa (float x, F&& f) { float a[2]; u1.sube (x, a[0], a[1]); float r[2]; for (int i = 0; i < 2; ++i) { float p, q; u2.sube (a[i], p, q); p = f (p); q = f (q); r[i] = d2.baja (p, q); } return d1.baja (r[0], r[1]); } void limpia() { *this = Por4(); } };

struct Fft
{
    int N = 0; std::vector<float> c, s; std::vector<int> rev; void prepara (int n) { N = n; c.resize ((size_t) n / 2); s.resize ((size_t) n / 2); rev.resize ((size_t) n); for (int i = 0; i < n / 2; ++i) { c[(size_t) i] = (float) std::cos (-2 * 3.14159265358979 * i / n); s[(size_t) i] = (float) std::sin (-2 * 3.14159265358979 * i / n); } for (int i = 0, j = 0; i < n; ++i) { rev[(size_t) i] = j; int b = n >> 1; for (; b > 0 && (j & b); b >>= 1) j ^= b; j ^= b; } }
    void pasa (float* re, float* im, bool inv) const { for (int i = 0; i < N; ++i) if (const int j = rev[(size_t) i]; i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); } for (int len = 2; len <= N; len <<= 1) { const int h = len / 2, paso = N / len; for (int i = 0; i < N; i += len) for (int k = 0; k < h; ++k) { const float wr = c[(size_t) (k * paso)], wi = inv ? -s[(size_t) (k * paso)] : s[(size_t) (k * paso)]; const int p = i + k, q = p + h; const float br = re[q] * wr - im[q] * wi, bi = re[q] * wi + im[q] * wr; re[q] = re[p] - br; im[q] = im[p] - bi; re[p] += br; im[p] += bi; } } if (inv) { const float g = 1.0f / (float) N; for (int i = 0; i < N; ++i) { re[i] *= g; im[i] *= g; } } }
};
// Ventanas encimadas (4 a la vez). Los dos canales viajan juntos: izquierda en la parte real y derecha en la imaginaria.
struct Ventanas
{
    Fft f; int N = 0, H = 0, w = 0, cuenta = 0; std::vector<float> in[2], out[2], win, re, im; void prepara (int n) { N = n; H = n / 4; f.prepara (n); for (auto& v : in) v.assign ((size_t) n, 0); for (auto& v : out) v.assign ((size_t) n, 0); win.resize ((size_t) n); re.resize ((size_t) n); im.resize ((size_t) n); for (int i = 0; i < n; ++i) win[(size_t) i] = std::sqrt (0.5f - 0.5f * std::cos (kTau * (float) i / (float) n)); w = cuenta = 0; }
    void limpia() { for (auto& v : in) std::fill (v.begin(), v.end(), 0.0f); for (auto& v : out) std::fill (v.begin(), v.end(), 0.0f); w = cuenta = 0; }
    template <class F> void pasa (float& l, float& r, F&& haz)                        // haz (re, im, N): puede tocar todo el espectro
    {
        in[0][(size_t) w] = l; in[1][(size_t) w] = r; l = out[0][(size_t) w]; r = out[1][(size_t) w]; out[0][(size_t) w] = out[1][(size_t) w] = 0; if (++w == N) w = 0;
        if (++cuenta >= H) { cuenta = 0; for (int i = 0; i < N; ++i) { const auto j = (size_t) ((w + i) % N); re[(size_t) i] = in[0][j] * win[(size_t) i]; im[(size_t) i] = in[1][j] * win[(size_t) i]; } f.pasa (re.data(), im.data(), false); haz (re.data(), im.data(), N); f.pasa (re.data(), im.data(), true); for (int i = 0; i < N; ++i) { const auto j = (size_t) ((w + i) % N); out[0][j] += re[(size_t) i] * win[(size_t) i] * 0.5f; out[1][j] += im[(size_t) i] * win[(size_t) i] * 0.5f; } }
    }
};
// separa y junta los dos canales de un espectro doble
inline void parte (const float* re, const float* im, int N, int k, float& ar, float& ai, float& br, float& bi) { const int m = (N - k) & (N - 1); ar = 0.5f * (re[k] + re[m]); ai = 0.5f * (im[k] - im[m]); br = 0.5f * (im[k] + im[m]); bi = 0.5f * (re[m] - re[k]); }
inline void junta (float* re, float* im, int N, int k, float ar, float ai, float br, float bi) { const int m = (N - k) & (N - 1); re[k] = ar - bi; im[k] = ai + br; if (m != k) { re[m] = ar + bi; im[m] = br - ai; } }

struct Cinta                                                                        // memoria circular
{
    std::vector<float> b; int mask = 0, w = 0; void prepara (int n) { int p = 1; while (p < n) p <<= 1; b.assign ((size_t) p, 0); mask = p - 1; w = 0; } void limpia() { std::fill (b.begin(), b.end(), 0.0f); } void mete (float x) { b[(size_t) w] = x; w = (w + 1) & mask; }
    float hace (float d) const { const float e = std::floor (d), f = d - e; const int i = w - 1 - (int) e; const float a = b[(size_t) (i & mask)], c = b[(size_t) ((i - 1) & mask)]; return a + (c - a) * f; }
    float fina (float d) const { const float e = std::floor (d), t = d - e; const int i = w - 1 - (int) e; const float y0 = b[(size_t) ((i + 1) & mask)], y1 = b[(size_t) (i & mask)], y2 = b[(size_t) ((i - 1) & mask)], y3 = b[(size_t) ((i - 2) & mask)], c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * t + c2) * t + c1) * t + y1; }
};
struct Tono                                                                         // cambia el tono leyendo la cinta con dos cabezas que se turnan
{
    float f = 0; float lee (const Cinta& c, float razon, float vent, float extra = 2) { f += (1 - razon) / vent; f -= std::floor (f); const float g = f < 0.5f ? f + 0.5f : f - 0.5f; const float a = std::sin (kPi * f), b = std::sin (kPi * g); return c.fina (extra + f * vent) * a * a + c.fina (extra + g * vent) * b * b; }
};
}
