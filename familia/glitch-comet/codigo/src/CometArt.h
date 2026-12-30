// El cometa de cuadritos que recorre los carriles, y la textura con la que se dibuja cada bloque. Sin JUCE.
#pragma once
#include "Model.h"

namespace comet
{
struct CometArt
{
    static constexpr int CW = 112, CH = 60; std::vector<float> size = std::vector<float> ((size_t) (CW * CH), 0.0f);
    struct Spark { float x = 0, y = 0, vx = 0, vy = 0, age = 0, life = 0.4f; }; std::vector<Spark> sparks;
    static float hash (int a, int b) { return (float) (hash3 ((uint32_t) a, (uint32_t) b, 9) & 0xffff) / 65535.0f; }
    static float noise (float x, float y) { const int a = (int) std::floor (x), b = (int) std::floor (y); auto s = [] (float t) { return t * t * (3 - 2 * t); }; const float u = s (x - (float) a), v = s (y - (float) b), p = hash (a, b) + (hash (a + 1, b) - hash (a, b)) * u, q = hash (a, b + 1) + (hash (a + 1, b + 1) - hash (a, b + 1)) * u; return p + (q - p) * v; }

    void compute (float t, float hx, float hy, float level, float broken)
    {
        std::fill (size.begin(), size.end(), 0.0f); const float L = 20 + 20 * level, amp = 1 - 0.25f * broken; const int beatT = (int) (t * 14);
        for (int turn = 0; turn < 2; ++turn)                                       // al dar la vuelta, la estela termina de salir por la derecha
        {
            const float cx = hx + (float) (turn * CW); const int x0 = std::max (0, (int) (cx - 66)), x1 = std::min (CW - 1, (int) (cx + 6));
            for (int i = x0; i <= x1; ++i)
            {
                const float u = cx - (float) i, w = 1.6f + std::max (0.0f, u) * 0.15f; const int reach = (int) (w * 1.8f + 5 + std::max (0.0f, u) * 0.09f); float lift = 0; if (broken > 0.05f && hash (i / 5, beatT) < 0.45f * broken) lift = (hash (i / 5 + 40, beatT) - 0.5f) * 6 * broken;
                for (int j = std::max (0, (int) hy - reach - 4); j <= std::min (CH - 1, (int) hy + reach + 4); ++j)
                {
                    const float y = (float) j + lift, dy = y - hy, r2 = u * u + dy * dy * 1.6f; float v = 2.2f * std::exp (-r2 / 7) + 0.62f * std::exp (-r2 / 30);
                    if (u > -3) { const float ax = hy + u * 0.06f + 1.2f * std::sin (u * 0.12f - t * 0.9f) * std::min (1.0f, u * 0.05f), q = (y - ax) / w, n = 0.62f * noise (u * 0.14f - t * 1.9f, q * 2.2f + 9) + 0.38f * noise (u * 0.4f - t * 4.1f, q * 4.4f + 3); v += std::exp (-q * q * 1.25f) * std::exp (-std::max (0.0f, u) / L) * (0.16f + 2.5f * n * n) * (0.8f + 0.6f * level); const float q2 = (y - (hy - u * 0.08f)) / (0.7f + u * 0.022f); v += 0.42f * std::exp (-q2 * q2) * std::exp (-std::max (0.0f, u) / 26) * (0.5f + 0.7f * noise (u * 0.3f - t * 5, 40)); }
                    v = std::exp (-std::max (0.0f, u - 48) / 6) * v * amp; if (v > 0.02f) { v = std::sqrt (1 - std::exp (-std::pow (v * 1.15f, 1.25f))); auto& c = size[(size_t) (j * CW + i)]; if (v > 0.1f) c = std::max (c, v); }
                }
            }
        }
        for (auto& s : sparks) { const float u = s.age / s.life; if (u < 0 || u >= 1) continue; const float sp = std::hypot (s.vx, s.vy) + 1e-3f; for (int q = 0; q < 4; ++q) { const int i = (int) (s.x + s.vx * s.age - s.vx / sp * (float) q), j = (int) (s.y + s.vy * s.age - s.vy / sp * (float) q); if (i >= 0 && i < CW && j >= 0 && j < CH) { auto& c = size[(size_t) (j * CW + i)]; c = std::max (c, (1 - u) * (1 - 0.23f * (float) q)); } } }
    }
    void step (float dt) { for (auto& s : sparks) s.age += dt; sparks.erase (std::remove_if (sparks.begin(), sparks.end(), [] (const Spark& s) { return s.age >= s.life; }), sparks.end()); }
    void burst (float x, float y, int n) { for (int k = 0; k < n; ++k) { const float a = hash (++seed, 1) * 6.283f, v = 14 + 40 * hash (seed, 2); sparks.push_back ({ x, y, std::cos (a) * v, std::sin (a) * v * 0.8f, 0, 0.18f + 0.35f * hash (seed, 3) }); } } int seed = 0;

    // out[4 * i + j]: tamano (0..1) de cada cuadrito de un bloque de n columnas y 4 renglones. wholes: compases que mide cada columna
    static void block (const Scene& s, int f, int n, float wholes, float t, bool playing, std::vector<float>& out)
    {
        out.assign ((size_t) (n * 4), 0.0f); std::vector<float> amp ((size_t) n, 0.0f); const int tm = (int) s.get (f, Timing), mode = (int) s.get (f, Mode); auto len = [&] (int k) { return (float) timeOf (s.get (f, k), tm); }; const int beatT = playing ? (int) (t * 12) : 0; bool rows = true;
        switch (f)
        {
            case Repeat: { const float a = len (K0), b = len (K1), T = len (K2), d = s.get (f, K3); float at = 0; int k = 0; for (int i = 0; i < n; ++i) { const float x = (float) i * wholes; while (k < 4000) { const float L = a * std::pow (b / a, std::min (1.0f, at / T)); if (x < at + L - wholes * 0.4f || L < wholes * 1.2f) { const float q = std::clamp ((x - at) / L, 0.0f, 1.0f); amp[(size_t) i] = L < wholes * 1.9f ? ((i & 1) ? 0.25f : 0.95f) : mode == 1 || (mode == 2 && (k & 1)) ? 0.2f + 0.8f * q * q : 1 - (0.62f + 0.38f * d) * std::pow (q, 0.7f); if (L < wholes * 1.2f) at = x + wholes; break; } at += L; ++k; } } break; }
            case Shuffle: { const float a = len (K0), b = std::max (a, len (K1)); int i = 0, k = 0; while (i < n) { const int w = std::max (2, (int) std::lround (std::exp (std::log (a) + (std::log (b) - std::log (a)) * hash (k, 71)) / wholes)); const bool rev = hash (k, 72) < s.get (f, K5); const float top = 0.45f + 0.55f * hash (k + beatT, 73); for (int q = 0; q < w - 1 && i + q < n; ++q) { const float u = (float) q / (float) std::max (1, w - 1); amp[(size_t) (i + q)] = top * (rev ? 0.25f + 0.75f * u : 1 - 0.65f * u); } i += w; ++k; } break; }
            case Reverse: { const float T = std::max (wholes * 3, len (K0)); for (int i = 0; i < n; ++i) { float u = std::fmod ((float) i * wholes / T + 1e-4f, mode == 1 ? 2.0f : 1.0f); if (u > 1) u = 2 - u; amp[(size_t) i] = 0.12f + 0.88f * u * u; } break; }
            case Stretch: { const float g = 2.5f + 6 * std::log (s.get (f, K1) / 4) / std::log (62.0f), z = s.get (f, K2), sp = s.get (f, K0); for (int i = 0; i < n; ++i) { const float x = (float) i / g + (hash (i / 4, 81) - 0.5f) * z - (playing ? t * sp * 3 : 0); amp[(size_t) i] = 0.18f + 0.8f * std::pow (std::abs (std::sin (3.1416f * x)), 1.4f - s.get (f, K3)); } break; }
            case Tape: { const float a = len (K0), b = len (K1), c = std::exp2 (s.get (f, K2) * 2), lo = s.get (f, K3); float ph = 0; for (int i = 0; i < n; ++i) { float x = (float) i * wholes; if (mode == 1 || mode == 3) x = std::fmod (x, a + b); auto dn = [c] (float u) { return std::pow (std::max (0.0f, 1 - u), c); }; float v = mode < 2 ? (x < a ? dn (x / a) : mode == 1 ? 1 - dn ((x - a) / b) : 0) : (x < b ? 1 - dn (x / b) : mode == 3 ? dn ((x - b) / a) : 1); v = lo + (1 - lo) * v; ph += 0.12f + v; const bool hit = ph >= 1; if (hit) ph -= 1; amp[(size_t) i] = v < 0.03f ? 0.12f : (hit ? 0.35f + 0.65f * v : 0.16f + 0.2f * v); } break; }
            case Ring: { rows = false; const float w = 0.5f + 2.2f * s.v[Ring][K0]; for (int i = 0; i < n; ++i) for (int j = 0; j < 4; ++j) out[(size_t) (i * 4 + j)] = std::clamp (0.5f + 0.5f * std::sin ((float) i * w - (playing ? t * 16 : 0) + (float) ((j & 1) * 3.1416f)), 0.12f, 1.0f); break; }
            case Crush: { rows = false; const int w = 2; const float lv = std::round (2 + s.get (f, K0) / 4); for (int i = 0; i < n; ++i) for (int j = 0; j < 4; ++j) out[(size_t) (i * 4 + j)] = 0.25f + 0.75f * std::round (hash (i / w + beatT * 7, 90 + j / w) * lv) / lv; break; }
            case Drive: { rows = false; const float h = 0.10f + 0.35f * s.v[Drive][K0]; for (int i = 0; i < n; ++i) { const float e = 0.5f + 0.5f * std::sin ((float) i * 1.35f); for (int j = 0; j < 4; ++j) out[(size_t) (i * 4 + j)] = j == 1 || j == 2 ? (hash (i + beatT, j) < h * 0.5f ? 0.35f : 1.0f) : e > 0.5f - h * 0.5f ? 0.95f : 0.22f; } break; }
            case Gate: { const float L = len (K0), dut = s.get (f, K3); const int m = std::clamp ((int) s.get (f, K2), 2, kBars); for (int i = 0; i < n; ++i) { const float q = ((float) i + 0.3f) * wholes / L; const int k = (int) q; amp[(size_t) i] = q - (float) k < dut ? std::max (0.1f, s.bars[(size_t) (k % m)].load()) : 0.1f; } break; }
            case Ice: { rows = false; for (int i = 0; i < n; ++i) for (int j = 0; j < 4; ++j) { const float sh = s.get (f, K1) > 0.05f ? std::floor (hash (i / 5, 95) * 4) : 0; out[(size_t) (i * 4 + j)] = 0.15f + 0.85f * std::pow (noise ((float) i * (0.11f + 0.4f * s.get (f, K2)) - (playing ? t * 1.5f : 0), ((float) j + sh) * 3.7f + 50), 1.2f); } break; }
            case Crystal: { rows = false; for (int i = 0; i < n; ++i) for (int j = 0; j < 4; ++j) { const int c = i / 4, m = 1 + (int) (hash (c, 97) * 2), d = std::abs (i % 4 - 1) + std::abs (j - m); const float tw = 0.7f + 0.3f * std::sin (t * (playing ? 9.0f : 1.5f) + (float) c * 2); out[(size_t) (i * 4 + j)] = d == 0 ? 1.0f : d == 1 ? 0.62f * tw : 0.13f; } break; }
            default: { const float T = std::max (wholes * 2, len (K0)), fb = std::max (0.25f, s.get (f, K4)); for (int i = 0; i < n; ++i) { const float x = (float) i * wholes / T; const int k = (int) (x + 1e-3f); const float u = x - (float) k; amp[(size_t) i] = std::max (0.1f, std::pow (fb, (float) k * 0.7f) * std::max (0.0f, 1 - u * 2.4f)); } }
        }
        if (rows) for (int i = 0; i < n; ++i) for (int j = 0; j < 4; ++j) { const float a = amp[(size_t) i], o = j == 0 || j == 3 ? (a - 0.42f) / 0.5f : (a + 0.05f) / 0.52f; out[(size_t) (i * 4 + j)] = std::clamp (o, j == 0 || j == 3 ? 0.0f : 0.12f, 1.0f); }
    }
};
} // namespace comet
