#pragma once
#include "Analisis.h"
namespace galaxia
{
static constexpr double kPi = 3.14159265358979;
class Fft
{
public:
    explicit Fft (int o) : n (1 << o), re ((size_t) n), im ((size_t) n), wr ((size_t) n), wi ((size_t) n), rev ((size_t) n)
    { for (int m = 1; m < n; m *= 2) for (int j = 0; j < m; ++j) { wr[(size_t) (m + j)] = (float) std::cos (-kPi * j / m); wi[(size_t) (m + j)] = (float) std::sin (-kPi * j / m); } for (int i = 0; i < n; ++i) { int r = 0; for (int b = 0; b < o; ++b) r |= ((i >> b) & 1) << (o - 1 - b); rev[(size_t) i] = r; } }
    void va()
    {
        for (int i = 0; i < n; ++i) if (const int j = rev[(size_t) i]; j > i) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
        for (int m = 1; m < n; m *= 2) for (int k = 0; k < n; k += 2 * m) pasa (re.data() + k, im.data() + k, re.data() + k + m, im.data() + k + m, wr.data() + m, wi.data() + m, m);
    }
    const int n; Pista re, im;
private:
    static void pasa (float* __restrict ar, float* __restrict ai, float* __restrict br, float* __restrict bi, const float* __restrict c, const float* __restrict s, int m) { for (int j = 0; j < m; ++j) { const float x = br[j] * c[j] - bi[j] * s[j], y = br[j] * s[j] + bi[j] * c[j], p = ar[j], q = ai[j]; ar[j] = p + x; ai[j] = q + y; br[j] = p - x; bi[j] = q - y; } }
    Pista wr, wi; std::vector<int> rev;
};
}
