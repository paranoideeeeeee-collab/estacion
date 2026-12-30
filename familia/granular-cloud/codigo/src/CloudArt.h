// La nube se genera en cada cuadro: copos que nacen, crecen, derivan y se deshacen.
// Nunca se estira: si es mas ancha es porque tiene mas copos. El tono y la textura son los del diseno.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "CloudData.h"

namespace cloud
{
struct CloudArt
{
    static constexpr float G = 2.5f, kCell = 5.0f, cx = 348.0f, base = 172.0f;
    static constexpr int GW = 274, GH = 72, CW = 136, CH = 34;
    struct State { float x = cx, half = 200, tall = 1, bump = 1, energy = 0, tone = 1, riser = 0, time = 0; };
    struct Flash { float x, y, r, a; };                                             // luz dentro de la nube

    std::vector<float> size = std::vector<float> ((size_t) (CW * CH), 0.0f);        // lado de cada cuadrito, 0..1

    CloudArt()
    {
        for (int j = 0; j < GH; ++j) for (int i = 0; i < GW; ++i)
        {
            const float I = ((float) i + 0.5f) * G, J = ((float) j + 0.5f) * G; const auto k = (size_t) (j * GW + i); using namespace puffdata;
            wx[k] = (lat (x1, x1W, x1H, 58, I, J) * 9 + lat (x2, x2W, x2H, 24, I, J) * 4 + lat (x3, x3W, x3H, 10, I, J) * 1.6f) * 0.5f;
            wy[k] = (lat (y1, y1W, y1H, 52, I, J) * 7 + lat (y2, y2W, y2H, 22, I, J) * 3.5f + lat (y3, y3W, y3H, 10, I, J) * 1.6f) * 0.5f;
            wb[k] = lat (b1, b1W, b1H, 80, I, J) * 2.2f + lat (b2, b2W, b2H, 22, I, J) * 1.2f; wf[k] = lat (f1, f1W, f1H, 60, I, J) * 10;
        }
    }

    void compute (const State& s, const std::vector<Flash>& flashes)
    {
        const float t = s.time;
        for (int j = 0; j < GH; ++j) for (int i = 0; i < GW; ++i)
        {
            const auto k = (size_t) (j * GW + i); const float I = ((float) i + 0.5f) * G, J = ((float) j + 0.5f) * G;
            X[k] = I + wx[k] + std::sin (J * 0.045f + t * 0.5f) * 1.6f + std::sin (I * 0.03f - t * 0.37f) * 1.3f; Y[k] = J - base + wy[k] + std::sin (I * 0.05f + t * 0.42f) * 1.3f;
            big[k] = fin[k] = m[k] = 0;
        }

        // Columnas de copos ancladas al cielo, no a la nube: al moverse o crecer aparecen copos distintos
        const float drift = t * 1.7f; const int a = (int) std::floor ((s.x - s.half - drift) / kStep) - 1, b = (int) std::ceil ((s.x + s.half - drift) / kStep) + 1;
        for (int n = a; n <= b; ++n)
        {
            const float x = ((float) n + (rnd (n, 1) - 0.5f) * 0.55f) * kStep + drift, u = (x - s.x) / s.half; if (std::abs (u) >= 1) continue;
            const float dome = std::pow (1 - u * u, 0.72f), tower = ((n & 1) ? 0.58f + 0.22f * rnd (n, 2) : 0.88f + 0.20f * rnd (n, 2)) + 0.08f * wave (t, 0.21f, n, 3), born = ss (0, 0.16f, 1 - std::abs (u));
            const float top = std::min (138.0f, 134.0f * dome * tower * s.tall * std::min (1.0f, 0.55f + s.half / 380.0f)) * born + 9 * born; if (top < 4) continue;
            const float ry = std::min (50.0f, std::max (7.0f, top * 0.39f)), rx = ry * (0.98f + 0.20f * rnd (n, 4)), y = -(top - ry);
            puff (x, y, rx, ry, 0); puff (x + (rnd (n, 5) - 0.5f) * 24, -top * 0.20f, 22 + ry * 0.42f, top * 0.25f + 6, 0);
            for (int k = 0; k < 9; ++k)
            {
                const float an = -2.95f + 2.75f * ((float) k + 0.8f * (rnd (n, 10 + k) - 0.5f)) / 8 + 0.10f * wave (t, 0.17f, n, 20 + k), d = 0.72f + 0.20f * rnd (n, 30 + k), px = x + std::cos (an) * rx * d, py = y + std::sin (an) * ry * d;
                float swell = 0; for (auto& f : flashes) { const float e = ((px - f.x) * (px - f.x) + (py + base - f.y) * (py + base - f.y)) / 1300; if (e < 5) swell += f.a * std::exp (-e); }
                const float q = ry * (0.24f + 0.24f * rnd (n, 40 + k)) * s.bump * (1 + 0.24f * wave (t, 0.33f, n, 50 + k) + 0.10f * s.energy + std::min (0.45f, 0.35f * swell)); if (q < 1.5f) continue;
                puff (px, py, q * (1.0f + 0.25f * rnd (n, 60 + k)), q, 1);
                for (int c = 0; c < 2; ++c) { const float bn = an + 1.9f * (rnd (n, 100 + k * 3 + c) - 0.5f) + 0.2f * wave (t, 0.29f, n, 150 + k * 3 + c), r2 = q * (0.30f + 0.22f * rnd (n, 200 + k * 3 + c)) * (1 + 0.35f * wave (t, 0.47f, n, 250 + k * 3 + c)); puff (px + std::cos (bn) * q * 0.86f, py + std::sin (bn) * q * 0.80f, r2 * 1.12f, r2, 2); }
            }
        }
        const float kLeft = s.x - s.half * 0.97f, kRight = s.x + s.half * 0.97f, floorH = std::min (30.0f, s.half * 0.13f);
        for (int j = 0; j < GH; ++j) for (int i = 0; i < GW; ++i)
        {
            const auto k = (size_t) (j * GW + i); const float J = ((float) j + 0.5f) * G;
            if (Y[k] > -floorH && X[k] > kLeft + 16 && X[k] < kRight - 16) m[k] = 1;
            const float u = std::max (0.0f, std::max (kLeft + 22 - X[k], X[k] - kRight + 22)) / 20; if (J >= base + wb[k] - u * u * 7) m[k] = 0;
            big[k] = 6 * std::log (big[k] + 1); fin[k] = 3 * std::log (fin[k] + 1);
        }
        blur (big, 3.0f / G); blur (fin, 1.7f / G); em = m; blur (em, 5.0f / G);
        const float gamma = 1.7f * (1 - 0.45f * s.riser);
        for (int cj = 0; cj < CH; ++cj) for (int ci = 0; ci < CW; ++ci)
        {
            float mm = 0, tt = 0, ll = 0;
            for (int b = 0; b < 2; ++b) for (int a = 0; a < 2; ++a)
            {
                const int i = ci * 2 + a, j = cj * 2 + b; const auto k = (size_t) (j * GW + i); mm += m[k]; if (m[k] == 0) continue;
                const float I = ((float) i + 0.5f) * G, J = ((float) j + 0.5f) * G;
                float l = 0.5f * light (big, i, j) + 0.5f * light (fin, i, j); l = cl ((l - puffdata::kLo) / (puffdata::kHi - puffdata::kLo)); ll += l;
                float v = (0.20f + 0.80f * l) * 0.80f + 0.20f * cl ((base - J) / 150); const float low = ss (base - 58, base - 4, J); v = v * (1 - 0.35f * low) + 0.26f * low;
                v *= 1 - (0.96f - 0.25f * s.riser) * ss (0.15f * s.half, 1.10f * s.half, I - s.x + (J - 110) * 0.25f + wf[k]);
                v = std::pow (cl ((v - 0.10f) / 0.90f), gamma) * 0.86f * s.tone * (1 + 0.35f * s.riser); v *= 0.62f + 0.38f * ss (0.45f, 0.95f, em[k]);
                tt += std::min (1.0f, std::max (0.026f, v) * 1.2f);
            }
            float v = mm > 2 ? tt / mm : 0;
            if (v > 0 && ! flashes.empty())
            {
                // Trueno: por dentro los cuadritos se abren y se asoma el relieve; alrededor se oscurece un poco
                const float x = ((float) ci + 0.5f) * kCell, y = ((float) cj + 0.5f) * kCell, rel = ll / mm; const auto w = (size_t) ((cj * 2) * GW + ci * 2); const float rough = 1 + 0.10f * (wx[w] - wy[w]) + 1.1f * (0.42f - rel);
                float in = 0, out = 0;
                for (auto& q : flashes) { const float d = ((x - q.x) * (x - q.x) + 1.5f * (y - q.y) * (y - q.y)) / (q.r * q.r) * std::max (0.3f, rough); if (d > 7) continue; in += q.a * std::exp (-d * d * 0.7f); const float e = std::sqrt (d) - 1.65f; out += q.a * std::exp (-e * e * 7); }
                in = 1 - std::exp (-2.6f * in); out = (1 - std::exp (-out)) * (1 - in);
                v = std::min (1.0f, v + 0.30f * out); v += in * (std::min (v, 0.022f + 1.5f * std::max (0.0f, 0.66f - rel) * std::max (0.0f, 0.66f - rel)) - v);
            }
            size[(size_t) (cj * CW + ci)] = v > 0.012f ? std::sqrt (v) : 0;
        }
    }

private:
    using Grid = std::vector<float>; static constexpr size_t N = (size_t) (GW * GH);
    Grid wx = Grid (N), wy = Grid (N), wb = Grid (N), wf = Grid (N), X = Grid (N), Y = Grid (N), big = Grid (N), fin = Grid (N), m = Grid (N), em = Grid (N), tmp = Grid (N);
    static float cl (float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
    static float ss (float a, float b, float v) { v = cl ((v - a) / (b - a)); return v * v * (3 - 2 * v); }
    static int clampi (float v, int n) { return std::max (0, std::min (n, (int) std::floor (v))); }
    static float lat (const signed char* d, int w, int h, float cell, float I, float J)
    {
        const float y = J / cell + 1.5f, x = I / cell + 1.5f; const int j = (int) y, i = (int) x; const float fy = y - (float) j, fx = x - (float) i;
        auto c = [] (float f, int k) { const float f2 = f * f, f3 = f2 * f; return k == 0 ? -0.5f * f3 + f2 - 0.5f * f : k == 1 ? 1.5f * f3 - 2.5f * f2 + 1 : k == 2 ? -1.5f * f3 + 2 * f2 + 0.5f * f : 0.5f * f3 - 0.5f * f2; };
        float s = 0; for (int b = 0; b < 4; ++b) for (int a = 0; a < 4; ++a) s += (float) d[std::max (0, std::min (h - 1, j - 1 + b)) * w + std::max (0, std::min (w - 1, i - 1 + a))] / 127.0f * c (fy, b) * c (fx, a);
        return s;
    }
    static constexpr float kStep = 56;
    static float rnd (int n, int k) { unsigned h = (unsigned) n * 374761393u + (unsigned) k * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    static float wave (float t, float w, int n, int k) { return std::sin (t * w * (0.7f + 0.6f * rnd (n, k + 500)) + 6.283f * rnd (n, k)); }
    void puff (float x, float y, float rx, float ry, int gen)
    {
        const float mn = std::min (rx, ry), off = gen == 0 ? 0.0f : gen == 1 ? 16.0f : 20.0f, irx = 1 / rx, iry = 1 / ry;
        const int i0 = clampi ((x - rx - 13) / G, GW), i1 = clampi ((x + rx + 13) / G + 1, GW), j0 = clampi ((base + y - ry - 11) / G, GH), j1 = clampi ((base + y + ry + 11) / G + 1, GH);
        for (int j = j0; j < j1; ++j) for (int i = i0; i < i1; ++i)
        {
            const auto k = (size_t) (j * GW + i); const float a = (X[k] - x) * irx, b = (Y[k] - y) * iry, q = a * a + b * b; if (q >= 1) continue;
            m[k] = 1; const float z = std::sqrt (1 - q) * mn; if (gen < 2) big[k] += std::exp (std::min (z / 6, 40.0f)); fin[k] += std::exp (std::min ((z + off) / 3, 60.0f));
        }
    }
    void blur (Grid& g, float sigma)
    {
        float w[4]; float sum = 0; for (int i = 0; i < 4; ++i) { w[i] = std::exp (-(float) (i * i) / (2 * sigma * sigma)); sum += i ? 2 * w[i] : w[i]; } for (auto& v : w) v /= sum;
        for (int j = 0; j < GH; ++j) for (int i = 0; i < GW; ++i) { float s = w[0] * g[(size_t) (j * GW + i)]; for (int k = 1; k < 4; ++k) s += w[k] * (g[(size_t) (j * GW + std::max (0, i - k))] + g[(size_t) (j * GW + std::min (GW - 1, i + k))]); tmp[(size_t) (j * GW + i)] = s; }
        for (int j = 0; j < GH; ++j) for (int i = 0; i < GW; ++i) { float s = w[0] * tmp[(size_t) (j * GW + i)]; for (int k = 1; k < 4; ++k) s += w[k] * (tmp[(size_t) (std::max (0, j - k) * GW + i)] + tmp[(size_t) (std::min (GH - 1, j + k) * GW + i)]); g[(size_t) (j * GW + i)] = s; }
    }
    static float light (const Grid& g, int i, int j)
    {
        const float gx = (g[(size_t) (j * GW + std::min (GW - 1, i + 1))] - g[(size_t) (j * GW + std::max (0, i - 1))]) / (2 * G), gy = (g[(size_t) (std::min (GH - 1, j + 1) * GW + i)] - g[(size_t) (std::max (0, j - 1) * GW + i)]) / (2 * G);
        return (gx * 0.46f + gy * 0.86f + 0.42f) / std::sqrt (1 + gx * gx + gy * gy);
    }
};
} // namespace cloud
