// La aurora se genera en cada cuadro: una cinta de luz por nota, que ondea y crece con la voz.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace aurora
{
struct AuroraArt
{
    static constexpr float G = 2.5f; int GW = 0, CW = 0, CH = 0; float mid = 0, tall = 1;
    struct Band { int note = 0; float a = 0, x = 0, y = 0, w = 0, hop = 0; };
    std::vector<float> size;                                                        // lado de cada cuadrito, 0..1
    void resize (int w, int h, float t) { CW = w / 5; CH = h / 5; GW = CW * 2 + 2; mid = (float) w / 2; tall = t; size.assign ((size_t) (CW * CH), 0.0f); buf.assign ((size_t) (GW * CH * 2), 0.0f); }

    static float hash (double n) { const double s = std::sin (n * 127.1 + 11.7) * 43758.5453; return (float) (s - std::floor (s)); }
    static float noise (float v, double k) { const float i = std::floor (v), f = v - i, u = f * f * (3 - 2 * f); return hash (i + k * 57) * (1 - u) + hash (i + 1 + k * 57) * u; }

    void compute (float t, const std::vector<Band>& bands, float energy)
    {
        std::fill (buf.begin(), buf.end(), 0.0f); const float step = std::exp (-G / 6.5f);
        for (auto& v : bands)
        {
            if (v.a < 0.01f) continue; const int k = v.note, N = 460; const float ph = hash (k) * 6.283f, wd = v.w * (0.5f + 0.5f * v.a);
            for (int q = 0; q < N; ++q)
            {
                const float s = (float) q / (float) (N - 1) * 2 - 1, e = std::pow (std::max (0.0f, 1 - s * s), 0.8f); if (e <= 0) continue;
                // la cinta serpentea en el piso: x a lo ancho, z hacia el fondo
                const float w1 = 2.1f * s + ph + t * 0.42f, w2 = 5.2f * s + ph * 1.6f - t * 0.55f, x0 = v.x + wd * s + 11 * std::sin (w1) + 11 * std::sin (w2), z = 0.62f * std::cos (w1 + 0.5f) + 0.38f * std::cos (w2), yb = v.y - 9 - 17 * z + 3 * std::sin (9 * s - t * 0.9f + ph), far = 1 - 0.22f * z;
                const float r2 = noise (s * 46 - t * 1.1f + (float) k, 2), ray = 0.42f + 0.58f * noise (s * 13 + (float) k * 3 + t * 0.3f, 1) + 0.5f * r2 * r2 * std::sqrt (r2), ht = tall * (1 + 0.55f * v.hop) * (46 + 80 * noise (s * 2.6f + t * 0.25f + (float) k, 4) + 30 * noise (s * 24 + t * 0.7f, 5)) * far * (0.35f + 0.65f * v.a) * (0.66f + 0.42f * energy);
                const float dx = std::abs (wd + 23 * std::cos (w1) + 57 * std::cos (w2)) / wd, amp = 1.25f * std::sqrt (dx + 0.04f) * e * ray * v.a * (0.60f + 0.5f * energy) * (900.0f / (float) N);
                const int j1 = std::min (CH * 2 - 1, (int) ((yb + 6) / G - 0.5f)), j0 = std::max (0, (int) ((yb - ht) / G)); float ex = -1;
                for (int j = j1; j >= j0; --j)
                {
                    const float h = yb - ((float) j + 0.5f) * G; if (h > ht) break; float f;
                    if (h < 0) f = std::exp (-h * h / 6); else { ex = ex < 0 ? std::exp (-h / 6.5f) : ex * step; const float u = 1 - h / ht; f = 0.50f * u * std::sqrt (u) + 0.85f * ex; }
                    const float i = (x0 + (x0 - mid) * h * 0.0014f) / G - 0.5f, a = std::floor (i), b = i - a; const int c = (int) a; if (c < 0 || c >= GW - 1) continue;
                    auto* p = &buf[(size_t) (j * GW + c)]; p[0] += amp * f * (1 - b); p[1] += amp * f * b;
                }
            }
        }
        for (int j = 0; j < CH; ++j) for (int i = 0; i < CW; ++i)
        {
            const auto* p = &buf[(size_t) (j * 2 * GW + i * 2)]; const float m = (p[0] + p[1] + p[GW] + p[GW + 1]) / 4, v = m <= 0 ? 0 : 1 - std::exp (-std::pow (m * 0.31f, 1.3f)); size[(size_t) (j * CW + i)] = v < 0.012f ? 0 : std::sqrt (v);
        }
    }
private:
    std::vector<float> buf;
};
} // namespace aurora
