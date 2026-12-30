// La voz es un liquido que flota sobre su reflejo. Una sola tinta: el volumen sale del tamano de cada cuadrito. Sin JUCE.
//  Callada es una sola gota. Cada silaba la rompe, y cada pedazo sigue una zona de la voz: se separan, chocan y se vuelven a unir.
//  Formant: que tan grandes.  Pitch: arriba flotan y se parten en mas, abajo caen y se juntan pesadas.  Drive: salpican.
//  Quantize: se forman en fila y brincan de lugar en lugar.  Robot: se vuelven bloques.  Mix: cuanta tinta.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mirage
{
struct MirageArt
{
    static constexpr int CW = 89, CH = 57, kDrops = 9, FloorRow = 43; static constexpr float C = 3, S = 150.0f / CW, VW = CW * S, Floor = FloorRow * S;                   // el mundo de las gotas mide 150 x 88; S lo pasa a cuadritos
    std::vector<float> size = std::vector<float> ((size_t) (CW * CH), 0.0f);          // lado de cada cuadrito, 0..1
    struct Look { std::array<float, 48> env {}; float time = 0, level = 0, lift = 0, shift = 0, note = 0, drive = 0, mix = 1, steps = 0, blocks = 0, awake = 0; };
    static float hs (int a, int b) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) b * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    static float ns (float x, float y) { const int a = (int) std::floor (x), b = (int) std::floor (y); auto s = [] (float t) { return t * t * (3 - 2 * t); }; const float u = s (x - (float) a), v = s (y - (float) b), p = hs (a, b) + (hs (a + 1, b) - hs (a, b)) * u, q = hs (a, b + 1) + (hs (a + 1, b + 1) - hs (a, b + 1)) * u; return p + (q - p) * v; }
    static float ss (float a, float b, float v) { v = std::clamp ((v - a) / (b - a), 0.0f, 1.0f); return v * v * (3 - 2 * v); }

    void compute (const Look& k)
    {
        move (k); const float pw = 2 + 5 * k.blocks, flat = 1 - 0.22f * ss (0, 14, -k.lift); const float t = k.time;
        auto field = [&] (float x, float y) { float s = 0; for (auto& q : drops) if (q.r > 0.4f) { const float dx = std::abs (x - q.x) * (0.94f * std::sqrt (flat)), dy = std::abs (y - q.y) / flat, m = pw < 2.05f ? dx * dx + dy * dy : std::pow (std::pow (dx, pw) + std::pow (dy, pw), 2 / pw), d = m / (q.r * q.r); if (d < 6) s += std::exp (0.9f - 1.55f * d); } return s; };
        std::array<float, kDrops> top {}; for (int i = 0; i < kDrops; ++i) if (const auto& q = drops[(size_t) i]; q.r > 0.4f) top[(size_t) i] = std::max (0.9f, std::log (field (q.x, q.y) + 1e-6f));             // lomo de cada una: juntas siguen siendo redondas, no planas
        auto ridge = [&] (float x, float y) { float a = 0, b = 1e-9f; for (int i = 0; i < kDrops; ++i) if (const auto& q = drops[(size_t) i]; q.r > 0.4f) { const float dx = x - q.x, dy = y - q.y, w = std::exp (-0.9f * (dx * dx + dy * dy) / (q.r * q.r)) * q.r; a += w * top[(size_t) i]; b += w; } return a / b; };
        // cada gota se ilumina como una esfera: brillo, medios tonos, sombra propia y la luz que le rebota del piso. -1: nada, 0: luz pura, 1: sombra pura
        auto tone = [&] (float x, float y) -> float
        {
            const float v = field (x, y); if (v < 0.52f) return -1; const float hi = ridge (x, y), d = std::clamp ((hi - std::log (v)) / (hi + 0.654f), 0.0f, 1.0f), e = 0.7f; float gx = field (x - e, y) - field (x + e, y), gy = field (x, y - e) - field (x, y + e); const float g = 1 / std::sqrt (gx * gx + gy * gy + 1e-9f), rad = std::sqrt (d), nx = gx * g * rad, ny = gy * g * rad, nz = std::sqrt (1 - d);
            const float lam = -0.50f * nx - 0.62f * ny + 0.60f * nz, sp = -0.29f * nx - 0.36f * ny + 0.89f * nz; float q = lam > 0 ? 0.98f - 0.88f * std::pow (lam, 1.05f) : 0.98f - 0.30f * lam;
            q -= 0.50f * ss (0.55f, 0.98f, d) * ss (0.35f, 0.95f, 0.45f * nx + 0.89f * ny);                                // rebote del piso en la orilla de abajo
            q = std::max (q, 0.42f * ss (0.72f, 0.95f, d) * (lam > 0 ? 1.0f : 0.0f)); if (sp > 0.968f) q = 0; else if (sp > 0.93f) q *= 0.45f;       // contorno finito del lado de la luz, y el brillo
            return std::clamp (q, 0.0f, 1.0f);
        };
        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; auto weave = [] (float v, int x, int y) { const float m = (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16; const int l = (int) std::floor (std::clamp (v * 1.04f, 0.0f, 1.0f) * 3 + m * 0.96f); return l <= 0 ? 0.0f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; };          // tramado con tres tamanos de cuadrito
        const float ink = 0.40f + 0.60f * k.mix;
        std::fill (tones.begin(), tones.end(), -1.0f); for (int y = 0; y < FloorRow; ++y) for (int x = 0; x < CW; ++x) tones[(size_t) (y * CW + x)] = tone (((float) x + 0.5f) * S, ((float) y + 0.5f) * S);
        auto out = [&] (int x, int y) { return x < 0 || x >= CW || y < 0 || y >= FloorRow || tones[(size_t) (y * CW + x)] < 0; };
        for (int y = 0; y < CH; ++y) for (int x = 0; x < CW; ++x)
        {
            const float fx = ((float) x + 0.5f) * S, fy = ((float) y + 0.5f) * S; float v = 0;
            // el contorno hace que la forma se lea aunque sea chiquita
            if (fy < Floor) { v = tones[(size_t) (y * CW + x)]; if (v < 0) v = 0; else if (out (x - 1, y) || out (x + 1, y) || out (x, y - 1) || out (x, y + 1)) v = std::max (weave (v * ink, x, y), v > 0.62f ? ink : 0.34f * ink); else v = weave (v * ink, x, y); }
            else
            {
                const float d = fy - Floor, wob = (0.3f + 0.13f * d + 1.5f * k.level) * std::sin (d * 0.95f + t * 2.6f); const float q = tone (fx + wob, Floor - d * 1.9f - 0.5f), fade = 1 - d / 26; if (q >= 0) v = weave ((0.24f + 0.62f * q) * fade * ink, x, y);
                float sh = 0; for (auto& b : drops) if (b.r > 0.4f) { const float up = std::max (0.0f, Floor - b.y - b.r * 0.9f), w = b.r * (1.15f + 0.03f * up), sx = (fx - b.x - 0.22f * (Floor - b.y)) / w, sy = (d - 1.2f) / (0.16f * w + 0.6f); sh = std::max (sh, (1 - ss (0.35f, 1.1f, sx * sx + sy * sy)) * std::exp (-up / 19)); } v = std::max (v, weave (sh * 0.80f * ink, x, y));                             // sombra en el piso, mas fuerte mientras mas cerca
                if (y == FloorRow && (x & 1) == 0) v = std::max (v, 0.24f);
            }
            size[(size_t) (y * CW + x)] = v;
        }
        for (auto& p : spray) if (p.life > 0) { const int a = (int) (p.x / S), b = (int) (p.y / S); if (a >= 0 && a < CW && b >= 0 && b < FloorRow) { auto& c = size[(size_t) (b * CW + a)]; if (c == 0) c = 0.45f + 0.5f * std::min (1.0f, p.life * 1.5f); } }
    }
private:
    std::vector<float> tones = std::vector<float> ((size_t) (CW * CH), -1.0f);
    struct Drop { float x = VW * 0.5f, y = 38, vx = 0, vy = 0, r = 3, hop = 0, tx = 0, ty = 0; }; struct Spray { float x = 0, y = 0, vx = 0, vy = 0, life = 0; };
    std::array<Drop, kDrops> drops {}; std::array<Spray, 90> spray {}; float last = -1, slow = 0, ang = 0, open = 0, wait = 0; int beat = 0, nextSpray = 0;

    void move (const Look& k)
    {
        const float dt = last < 0 || k.time < last ? 0.0f : std::min (0.1f, k.time - last); last = k.time; const float up = std::clamp (k.lift / 12, -1.6f, 1.6f), hi = std::max (0.0f, up), lo = std::max (0.0f, -up), R = std::clamp (18.5f * std::exp2 (-k.shift / 13), 9.0f, 29.0f), fast = std::exp2 (up * 0.45f);
        const bool hit = k.level > slow * 1.35f + 0.10f && wait <= 0; slow += (k.level - slow) * std::min (1.0f, dt * 5); wait -= dt; if (hit) { wait = 0.13f; ++beat; } open += (std::clamp (0.08f + 1.15f * k.level * k.awake + 0.28f * hi - 0.22f * lo, 0.0f, 1.25f) - open) * std::min (1.0f, dt * 7); ang += dt * (0.25f + 0.9f * k.level) * fast;
        const float cx = VW * 0.5f + 7 * std::sin (k.time * 0.31f), cy = 40.0f - 11.0f * std::tanh (hi * 1.1f) * std::min (1.0f, 17 / R) + (Floor - 39.0f - 0.62f * R) * std::tanh (lo * 1.5f) - std::clamp (k.note, -9.0f, 9.0f) * 0.9f;
        const int alive = std::clamp (5 + (int) std::lround (3 * hi - 2 * lo), 3, kDrops); float sum = 0; auto share = [&] (int i) { return i >= alive ? 0.0f : (i == 0 ? 1.7f + 1.2f * lo : 0.55f + 0.55f * hs (i, 4)); }; for (int i = 0; i < kDrops; ++i) sum += share (i);
        for (int i = 0; i < kDrops; ++i)
        {
            auto& q = drops[(size_t) i]; const int b = 3 + i * 5; float e = 0; for (int j = 0; j < 5; ++j) e += k.env[(size_t) std::min (47, b + j)] / 5; const float a = ang * (i & 1 ? 1.0f : -0.8f) + (float) i * 2.4f + 0.6f * std::sin (k.time * 0.5f * fast + (float) i * 1.7f), far = i == 0 ? 0.30f * open : open * (0.75f + 1.5f * e * k.awake) * (0.75f + 0.5f * hs (i + beat / 3, 6));
            float tx = cx + std::cos (a) * (R * 1.75f + 10) * far, ty = cy + std::sin (a) * (R * 1.05f + 6) * far;
            if (k.steps > 0.5f) { const float gap = 1.9f * R * std::sqrt (1 / std::max (3.0f, (float) alive)) * 1.35f + 3; if (hit || q.hop == 0) { q.hop = 1; const int sl = (i * 2 + beat) % alive; q.tx = ((float) sl - (float) (alive - 1) * 0.5f); q.ty = (float) ((int) (hs (i, beat) * 3) - 1); } tx = cx + q.tx * gap * (0.35f + 0.95f * std::min (1.0f, open * 1.6f)); ty = cy + q.ty * 10.0f * std::min (1.0f, open * 1.5f); } else q.hop = 0;
            const float want = R * std::sqrt (share (i) / sum) * (1.0f + 0.30f * e * k.awake) * (0.96f + 0.16f * (1 - std::min (1.0f, open * 1.6f))); q.r += (want - q.r) * std::min (1.0f, dt * 6);
            tx = std::clamp (tx, q.r * 1.2f + 2, VW - q.r * 1.2f - 2); ty = std::clamp (ty, q.r * 1.15f + 2, Floor - 1 - q.r * 0.55f); const float stiff = (k.steps > 0.5f || k.blocks > 0.5f ? 150.0f : 46.0f) * fast, damp = 2 * std::sqrt (stiff) * (k.steps > 0.5f ? 0.8f : 0.42f);
            if (hit && k.steps < 0.5f) { const float n = 32 * (0.5f + k.level) * (i == 0 ? 0.35f : 1.0f); q.vx += std::cos (a) * n * 1.7f; q.vy += std::sin (a) * n * 1.0f - 6 * hs (i, beat); }
            for (int s = 0; s < 3; ++s) { const float h = dt / 3; q.vx += ((tx - q.x) * stiff - q.vx * damp) * h; q.vy += ((ty - q.y) * stiff - q.vy * damp) * h; q.x += q.vx * h; q.y += q.vy * h; }
            q.x = std::clamp (q.x, q.r + 1, VW - q.r - 1); q.y = std::clamp (q.y, q.r + 1.5f, Floor - 0.5f * q.r);
        }
        const int born = (int) ((hit ? 3.0f + 14 * k.drive : 0.0f) + (hs ((int) (k.time * 30), 9) < k.drive * k.level * 1.6f ? 2.0f : 0.0f)); for (int n = 0; n < born; ++n) { auto& p = spray[(size_t) (nextSpray++ % (int) spray.size())]; const auto& q = drops[(size_t) (nextSpray % alive)]; const float a = 6.28f * hs (nextSpray, 1), v = 14 + 34 * hs (nextSpray, 2) * (0.5f + k.drive); p = { q.x + std::cos (a) * q.r, q.y + std::sin (a) * q.r * 0.9f, std::cos (a) * v * 1.4f + q.vx * 0.3f, std::sin (a) * v - 10, 0.5f + 0.7f * hs (nextSpray, 3) }; }
        for (auto& p : spray) if (p.life > 0) { p.life -= dt; p.vy += 60 * dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.y > Floor) p.life = 0; }
    }
};
} // namespace mirage
