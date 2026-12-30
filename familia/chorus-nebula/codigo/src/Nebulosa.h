#pragma once
#include "Motor.h"

// La pantalla: una nebulosa de polvo con volumen. Chorus: varias copias de la misma nube que respiran cada una por su lado.
// Flanger: ondas apretadas que la barren y se abren o se cierran. Phaser: la nube gira y se le abren huecos. Una sola tinta, cuadritos, tramado 4x4.
namespace cnb
{
struct Nebulosa
{
    struct Look { std::array<float, 32> banda {}; float t = 0, nivel = 0, hondo = 0, vuelve = 0, densa = 0, ancho = 0, mezcla = 0; int modo = 0, forma = 0; double fase = 0; };
    int W = 0, H = 0, C = 3; float px = 0, py = 0; std::vector<float> size; void olvida() { W = 0; }

    bool dibuja (const Look& k, float an, float al, int base)
    {
        if (k.t < antes) antes = 0; const float dt = std::min (0.12f, k.t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = k.t; C = base; W = std::max (4, (int) (an / (float) C)); H = std::max (4, (int) (al / (float) C)); px = (an - (float) (W * C)) / 2; py = (al - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f); den.assign (size.size(), 0.0f); som.assign (size.size(), 0.0f);
        auto va = [dt] (float& a, float b, float v) { a += (b - a) * std::min (1.0f, dt * v); }; for (int m = 0; m < 3; ++m) va (mo[m], m == k.modo ? 1.0f : 0.0f, 6); va (ho, k.hondo, 8); va (vu, k.vuelve, 8); va (an2, k.ancho, 8); va (mz, std::min (1.0f, k.mezcla * 2), 8); const int nv = cuantas (Chorus, k.densa); for (int v = 0; v < 6; ++v) va (cop[v], v < std::min (6, 1 + (nv * 5 + 4) / 8) ? 1.0f : 0.0f, 7); va (den2, k.densa, 6); flota += dt * (0.10f + 0.10f * k.nivel); if (flota > 500) flota -= 500;
        const float asp = (float) W / (float) H; const bool fin = k.forma >= Up; const float sube = k.forma == Down ? -1.0f : 1.0f; const double fs = std::fmod (k.fase, 4096.0); const float br = 0.55f + 0.75f * std::min (1.0f, k.nivel * 1.2f), sw = fin ? 0.0f : vaiven (k.forma, fs, 0) * ho * mz;
        struct Copia { float x, y, e, g, z; }; std::array<Copia, 6> co {}; for (int v = 0; v < 6; ++v) { const float a = (float) v * 2.4f + 0.7f, lat = fin ? std::sin (kTau * (float) std::fmod (fs * 0.5 + v * 0.17, 1.0)) : vaiven (k.forma, fs + v * 0.381966, v), ab = (0.10f + 0.34f * ho) * mz * (0.30f + 0.70f * (0.5f + 0.5f * lat)) * (v ? 1.0f : 0.35f); co[(size_t) v] = { std::cos (a) * ab * (0.6f + 0.9f * an2) * asp * 0.95f, std::sin (a) * ab * 0.95f - (fin ? sube * 0.05f * lat : 0), 1 + 0.10f * lat * ho, cop[v], 1 - 0.09f * (float) v }; }
        const float wc = mo[0], wf = mo[1], wp = mo[2]; const float giro = (float) std::fmod (fs, 64.0) * kTau;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        {
            const float u = (((float) x + 0.5f) / (float) W * 2 - 1) * asp, v = ((float) y + 0.5f) / (float) H * 2 - 1; float d = 0, luz = 0;
            if (wc > 0.02f)                                                         // chorus: cada voz es un juego de hilos; donde coinciden se aprietan y donde no, se deshacen
            {
                float n = nube (u, v, br * 1.10f, k, 0); if (n > 0.01f)
                {
                    const float ola = v * 1.0f + 0.28f * std::sin (u * 1.9f + flota * 5) + 0.30f * (ns (u * 1.2f + 4, v * 1.2f + flota * 2) - 0.5f) + 0.05f * std::sin (u * 5.1f - flota * 9); float su = 0, sg = 1e-4f; for (int i = 0; i < 6; ++i) { const auto& c = co[(size_t) i]; if (c.g < 0.02f) continue; su += c.g * std::cos (kTau * (ola * (3.6f + 0.35f * (float) i * ho * mz) + c.x * 1.5f + c.y * 2.6f + u * (c.y * 1.9f + 0.10f * (float) i * ho * mz * (i & 1 ? 1.0f : -1.0f)))); sg += c.g; }
                    const float on = 0.5f + 0.5f * std::clamp (su / std::pow (sg, 0.72f), -1.0f, 1.0f); n *= 1 - (0.30f + 0.62f * std::max (ho * mz, 0.25f)) * std::pow (1 - on, 1.15f); if (n * wc > d) { d = n * wc; luz = 1; }
                }
            }
            if (wf > 0.02f)                                                         // las ondas del flanger
            {
                float n = nube (u, v, br * 1.08f, k, 1); if (n > 0.01f) { const float cur = u * 0.92f + v * 0.38f + 0.16f * std::sin (v * 2.6f + flota * 3) + 0.10f * ns (u * 1.6f + 9, v * 1.6f + flota); const float ap = fin ? 4.2f + 3 * ho : (3.6f + 2.2f * den2) * std::exp2 (-sw * 0.95f), on = 0.5f + 0.5f * std::cos (kTau * (std::log2 (1.9f + cur) * ap * 1.25f + (fin ? -sube * (float) std::fmod (fs, 64.0) : 0.0f))); const float filo = 0.9f + 2.2f * std::abs (vu); n *= 1 - mz * (0.35f + 0.60f * ho) * std::pow (1 - on, 1 / filo) ; if (n * wf > d) { d = n * wf; luz = 1; } }
            }
            if (wp > 0.02f)                                                         // el giro del phaser
            {
                const float r = std::sqrt (u * u * 0.62f + v * v * 1.25f + 0.0006f), th = std::atan2 (v * 1.15f, u * 0.78f), tor = (1.1f + 2.2f * ho) * mz * (0.75f + 0.45f * (fin ? sube : sw)) , g = th + tor * std::log (r + 0.10f) * 1.7f + flota * 1.2f; float n = nube (std::cos (g) * r * 1.25f, std::sin (g) * r * 0.90f, br * 1.10f, k, 2); if (n > 0.01f) { const float bra = 2 + std::round (den2 * 3), on = 0.5f + 0.5f * std::cos (bra * g + (fin ? sube * giro : sw * 2.4f) + 2.2f * r); n *= 1 - mz * (0.40f + 0.55f * ho) * std::pow (1 - on, 1.7f - 0.9f * std::abs (vu)); if (n * wp > d) { d = n * wp; luz = 1; } }
            }
            den[(size_t) (y * W + x)] = d; som[(size_t) (y * W + x)] = luz;
        }
        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; auto D = [&] (int x, int y) { return den[(size_t) (std::clamp (y, 0, H - 1) * W + std::clamp (x, 0, W - 1))]; };
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)                      // luz desde arriba a la izquierda: lo que mira para alla queda claro, lo de abajo oscuro
        {
            const float d = D (x, y); const float m = (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16; float& s = size[(size_t) (y * W + x)]; auto trama = [m] (float q) { const int l = (int) std::floor (std::clamp (q * 1.05f, 0.0f, 1.0f) * 3 + m * 0.96f); return l <= 0 ? 0.0f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }; if (d < 0.10f) { if (d > 0.015f && az (x * 3 + 1, y) < d * 3.2f) s = 0.16f; continue; }
            const float gx = D (x + 1, y) - D (x - 1, y) + 0.5f * (D (x + 2, y) - D (x - 2, y)), gy = D (x, y + 1) - D (x, y - 1) + 0.5f * (D (x, y + 2) - D (x, y - 2)), e = std::sqrt (gx * gx + gy * gy + 0.018f), lam = (0.55f * gx + 0.80f * gy) / e, orilla = suave ((d - 0.10f) / 0.22f); float q = 0.44f - 0.52f * lam + 0.10f * (1 - som[(size_t) (y * W + x)]) * 3; q = std::clamp (q, 0.05f, 1.0f) * (0.45f + 0.55f * orilla) + 0.10f * suave ((d - 0.75f) * 3); s = trama (q);
        }
        return true;
    }

private:
    std::vector<float> den, som; float antes = 0, flota = 0, mo[3] { 1, 0, 0 }, ho = 0, vu = 0, an2 = 0, mz = 0, den2 = 0, cop[6] { 1 };
    static float ns (float x, float y) { const float fx = std::floor (x), fy = std::floor (y); const int a = (int) fx, c = (int) fy; const float u = suave (x - fx), v = suave (y - fy), p = az (a, c) + (az (a + 1, c) - az (a, c)) * u, q = az (a, c + 1) + (az (a + 1, c + 1) - az (a, c + 1)) * u; return p + (q - p) * v; }
    float nube (float x, float y, float tam, const Look& k, int cual) const          // polvo con grumos; cada zona del sonido infla una parte
    {
        const float rx = x / (1.12f * tam), ry = y / (0.80f * tam), r2 = rx * rx + ry * ry; if (r2 > 1.7f) return 0; const float a = std::atan2 (ry, rx) / kTau + 0.5f, b = k.banda[(size_t) std::clamp ((int) (a * 24), 0, 31)]; const float w1 = ns (x * 1.7f + flota * 1.4f + 5, y * 1.7f + (float) cual * 13), w2 = ns (x * 1.7f + 31, y * 1.7f - flota * 1.1f + (float) cual * 7); const float n = 0.62f * ns (x * 2.3f + w1 * 1.9f + 3, y * 2.6f + w2 * 1.9f - flota) + 0.27f * ns (x * 5.2f + w2 * 2.2f, y * 5.2f + w1 * 2.2f + 17) + 0.11f * ns (x * 11 + 7, y * 11 - flota * 2);
        return std::clamp ((1.02f - r2 * 0.85f + 0.22f * b) * 0.95f + (n - 0.52f) * 1.75f - 0.18f, 0.0f, 1.2f);
    }
};
}
