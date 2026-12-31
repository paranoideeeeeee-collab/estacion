#pragma once
#include "Fft.h"
#include <juce_audio_basics/juce_audio_basics.h>

// Cambiar la nota. Un one shot se toca mas rapido o mas lento, como en cualquier sampler; un loop conserva su duracion exacta.
namespace galaxia
{
inline void relee (const float* x, int n, float* y, int m, double paso, bool vuelta)          // y[i] = x(i * paso), sin que lo agudo se cuele
{
    const double c = std::min (1.0, 1 / paso) * 0.97; const int R = (int) std::ceil (12 / c); constexpr int F = 256; std::vector<float> h ((size_t) ((F + 1) * 2 * R));          // el filtro para cada fraccion
    for (int f = 0; f <= F; ++f) { double t = 0; float* q = h.data() + (size_t) (f * 2 * R); for (int k = 0; k < 2 * R; ++k) { const double d = (double) f / F - (k - R + 1), w = 0.5 + 0.5 * std::cos (kPi * std::min (1.0, std::abs (d) / R)), v = (std::abs (d) < 1e-9 ? 1.0 : std::sin (kPi * d * c) / (kPi * d * c)) * w; q[k] = (float) v; t += v; } for (int k = 0; k < 2 * R; ++k) q[k] /= (float) t; }
    for (int i = 0; i < m; ++i) { const double p = i * paso; const int a = (int) std::floor (p), z = a - R + 1; const double fr = (p - a) * F; const int f = std::min (F - 1, (int) fr); const float u = (float) (fr - f); const float *q = h.data() + (size_t) (f * 2 * R), *q2 = q + 2 * R; float s = 0; if (z >= 0 && z + 2 * R <= n) { const float* o = x + z; for (int k = 0; k < 2 * R; ++k) s += (q[k] + (q2[k] - q[k]) * u) * o[k]; } else for (int k = 0; k < 2 * R; ++k) { int j = z + k; if (vuelta) j = ((j % n) + n) % n; if (j >= 0 && j < n) s += (q[k] + (q2[k] - q[k]) * u) * x[j]; } y[i] = s; }
}
inline juce::AudioBuffer<float> estira (const juce::AudioBuffer<float>& x, int m, double sr)                   // mismo sonido, m muestras de largo; el final se une con el principio
{
    const int N = sr > 60000 ? 8192 : 4096, O = 8, Hs = N / O, n = x.getNumSamples(), ch = x.getNumChannels(), cu = std::max (1, (int) std::lround ((double) m / Hs)); const double hs = (double) m / cu, ha = (double) n / cu; Fft f (N == 8192 ? 13 : 12); const int B = N / 2 + 1; juce::AudioBuffer<float> y (ch, m); y.clear(); std::vector<double> peso ((size_t) m); std::vector<float> v ((size_t) N); for (int i = 0; i < N; ++i) v[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * i / N));
    auto en = [n] (int i) { i %= n; return i < 0 ? i + n : i; }; auto em = [m] (int i) { i %= m; return i < 0 ? i + m : i; }; struct E { std::vector<float> re, im; }; std::vector<E> esp ((size_t) ch, { std::vector<float> ((size_t) B), std::vector<float> ((size_t) B) }); std::vector<double> fa ((size_t) B), antes ((size_t) B), sal ((size_t) B), mg ((size_t) B), mgA ((size_t) B, 0.0), giro ((size_t) B); auto prin = [] (double p) { return p - 2 * kPi * std::round (p / (2 * kPi)); };
    auto analiza = [&] (double pos) { std::vector<double> sr_ ((size_t) B), si ((size_t) B); const int a = (int) std::lround (pos) - N / 2; for (int c = 0; c < ch; ++c) { const float* q = x.getReadPointer (c); for (int i = 0; i < N; ++i) { f.re[(size_t) ((i + N / 2) % N)] = q[en (a + i)] * v[(size_t) i]; f.im[(size_t) i] = 0; } f.va(); for (int k = 0; k < B; ++k) { esp[(size_t) c].re[(size_t) k] = f.re[(size_t) k]; esp[(size_t) c].im[(size_t) k] = f.im[(size_t) k]; sr_[(size_t) k] += f.re[(size_t) k]; si[(size_t) k] += f.im[(size_t) k]; } } double fl = 0, tt = 1e-9; for (int k = 0; k < B; ++k) { double e = 0; for (auto& q : esp) e += q.re[(size_t) k] * q.re[(size_t) k] + q.im[(size_t) k] * q.im[(size_t) k]; e = std::sqrt (e); fl += std::max (0.0, e - mgA[(size_t) k] * 1.4); tt += e; mg[(size_t) k] = e; fa[(size_t) k] = std::atan2 (si[(size_t) k], sr_[(size_t) k]); } return fl / tt; };
    int desde = 9; analiza (-ha); mgA = mg; for (int q = 0; q < cu; ++q)
    {
        const double pos = q * ha; const double pasoA = std::round (pos) - std::round (pos - ha); analiza (pos - ha); antes = fa; mgA = mg; const double nuevo = analiza (pos); std::vector<int> pico; for (int k = 0; k < B; ++k) { bool p = mg[(size_t) k] > 1e-7; for (int j = std::max (0, k - 2); p && j <= std::min (B - 1, k + 2); ++j) p = mg[(size_t) j] <= mg[(size_t) k]; if (p && (pico.empty() || k - pico.back() > 2)) pico.push_back (k); }
        if (q == 0 || (nuevo > 0.42 && desde > 3)) { for (int k = 0; k < B; ++k) { sal[(size_t) k] = fa[(size_t) k]; giro[(size_t) k] = 0; } desde = 0; }                          // un golpe empieza limpio
        else { ++desde; std::vector<double> s2 ((size_t) B); for (size_t i = 0; i < pico.size(); ++i) { const int p = pico[i], a = i == 0 ? 0 : (pico[i - 1] + p) / 2 + 1, b = i + 1 == pico.size() ? B - 1 : (p + pico[i + 1]) / 2; const double w = 2 * kPi * p / N, dw = w + prin (fa[(size_t) p] - antes[(size_t) p] - w * pasoA) / pasoA, th = sal[(size_t) p] + dw * hs; const double g = th - fa[(size_t) p]; for (int k = a; k <= b; ++k) { giro[(size_t) k] = g; s2[(size_t) k] = fa[(size_t) k] + g; } } if (! pico.empty()) sal = s2; }
        const int o = (int) std::lround (q * hs) - N / 2; for (int c = 0; c < ch; ++c) { auto& e = esp[(size_t) c]; for (int k = 0; k < B; ++k) { const float cs = (float) std::cos (giro[(size_t) k]), sn = (float) std::sin (giro[(size_t) k]), r = e.re[(size_t) k] * cs - e.im[(size_t) k] * sn, i = e.re[(size_t) k] * sn + e.im[(size_t) k] * cs; f.re[(size_t) k] = r; f.im[(size_t) k] = -i; if (k > 0 && k < N / 2) { f.re[(size_t) (N - k)] = r; f.im[(size_t) (N - k)] = i; } } f.im[0] = 0; f.im[(size_t) (N / 2)] = 0; f.va(); float* s = y.getWritePointer (c); for (int i = 0; i < N; ++i) { const int j = em (o + i); s[j] += f.re[(size_t) ((i + N / 2) % N)] / N * v[(size_t) i]; if (c == 0) peso[(size_t) j] += v[(size_t) i] * v[(size_t) i]; } }
    }
    for (int c = 0; c < ch; ++c) for (int i = 0; i < m; ++i) y.getWritePointer (c)[i] /= (float) std::max (0.05, peso[(size_t) i]); return y;
}
inline juce::AudioBuffer<float> cambiaNota (const juce::AudioBuffer<float>& x, double sr, int semis, bool loop)
{
    if (semis == 0 || x.getNumSamples() < 32) return x; const double r = std::exp2 (semis / 12.0); const int n = x.getNumSamples(), ch = x.getNumChannels();
    if (! loop || n < sr * 0.4) { const int m = (int) (n / r); juce::AudioBuffer<float> y (ch, m); for (int c = 0; c < ch; ++c) relee (x.getReadPointer (c), n, y.getWritePointer (c), m, r, false); return y; }
    const int m = (int) std::lround (n * r); const auto e = estira (x, m, sr); juce::AudioBuffer<float> y (ch, n); for (int c = 0; c < ch; ++c) relee (e.getReadPointer (c), m, y.getWritePointer (c), n, (double) m / n, true); return y;
}
}
