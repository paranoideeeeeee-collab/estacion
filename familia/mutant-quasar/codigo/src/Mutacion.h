#pragma once
#include "Motor.h"

// La pantalla: tu sonido es una gota de liquido suspendida. Cada golpe la rompe y se vuelve a juntar, siempre es la misma materia.
// Body dice de que esta hecha, Break la lastima, Move la desacomoda y Air la rodea. Una sola tinta: el volumen sale del tamano de cada cuadrito.
namespace muq
{
struct Mutacion
{
    struct Look { std::array<float, 32> banda {}; float t = 0, nivel = 0, golpe = 0; int tipo[4] {}; float cant[4] {}; double pos = 0; };      // cant ya trae Mutate
    int W = 0, H = 0, C = 3; float px = 0, py = 0; std::vector<float> size; void olvida() { W = 0; }

    bool dibuja (const Look& k, float ancho, float alto, int base)
    {
        if (k.t < antes) antes = 0; const float dt = std::min (0.12f, k.t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = k.t; C = base; W = std::max (4, (int) (ancho / (float) C)); H = std::max (4, (int) (alto / (float) C)); px = (ancho - (float) (W * C)) / 2; py = (alto - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f); tono.assign (size.size(), -1.0f);
        for (int e = 0; e < 4; ++e) { if (tipo[e] != k.tipo[e]) { am[e] -= am[e] * std::min (1.0f, dt * 16); if (am[e] < 0.06f) tipo[e] = k.tipo[e]; } else am[e] += ((k.tipo[e] ? k.cant[e] : 0) - am[e]) * std::min (1.0f, dt * 7); } flota += dt; if (flota > 1000) flota -= 1000;
        const float a = am[0], b = am[1], c = am[2], d = am[3], U = (float) std::min (W, H); const int B = tipo[0], R = tipo[1], M = tipo[2], A = tipo[3]; mueve (k, dt, U);
        const float latido = (float) (k.pos - std::floor (k.pos)), medio2 = (float) (k.pos * 0.5 - std::floor (k.pos * 0.5)); const int paso = (int) std::floor (k.pos * 4);
        const float inc = B == Bow ? 0.30f * a : -0.25f * std::sin (flota * 0.23f), ci = std::cos (inc), si = std::sin (inc), kx = B == Bow ? 1 - 0.50f * a : 1.0f, ky = B == Bow ? 1 + 0.65f * a : R == Squash ? 1 + 0.75f * b : 1.0f, kx2 = R == Squash ? kx * (1 - 0.30f * b) : kx; const float pot = R == Clip ? 2 + 3.4f * b : R == Codec ? 2 + 1.5f * b : 2.0f;
        std::array<float, kGotas> lomo {}; float s0, g0, g1; for (int i = 0; i < kGotas; ++i) if (got[(size_t) i].r > 0.5f) { campo (got[(size_t) i].x, got[(size_t) i].y, ci, si, kx2, ky, pot, 0, nullptr, s0, g0, g1); lomo[(size_t) i] = std::max (0.9f, std::log (s0 + 1e-6f)); }
        const float cx = (float) W / 2, cy = (float) H / 2; const int bl = R == Crush ? 1 + (int) std::lround (b * 5) : 1;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        {
            float X = (float) x + 0.5f, Y = (float) y + 0.5f; if (bl > 1) { X = std::floor (X / (float) bl) * (float) bl + (float) bl * 0.5f; Y = std::floor (Y / (float) bl) * (float) bl + (float) bl * 0.5f; }
            if (c > 0.01f) switch (M)                                                 // Move
            {
                case Stutter: { const float an = U * (0.20f - 0.12f * c), q = std::floor (X / an); if (az ((int) q, paso / 2) < 0.75f * c) { X = (std::floor ((q + 2) / 3) * 3 - 1) * an + X - q * an; } break; }
                case Scatter: { const int q = (int) (Y / U * 11); if (az (q, paso) < 0.3f + 0.6f * c) X += (az (q, paso + 40) - 0.5f) * U * 0.55f * c; break; }
                case Chop: { const float f = X / U * 9 - (float) k.pos * 2, u = f - std::floor (f); if (u < 0.52f * c) continue; break; }
                case Wobble: X += U * 0.12f * c * std::sin (Y / U * 6 + (float) (k.pos - std::floor (k.pos / 64) * 64) * kTau * 0.5f); break;
                case Flutter: X += U * 0.030f * c * (std::sin (Y * 0.42f + flota * 9) + std::sin (Y * 0.19f - flota * 5)); break;
                case Tremor: Y += ((x + (int) (flota * 24)) & 3) < 2 ? U * 0.035f * c : -U * 0.035f * c; break;
                case Reverse: { const int q = (int) (X / U * 6); if (az (q, paso / 4) < 0.25f + 0.6f * c) Y = (float) H - Y; break; }
                case Pump: { const float z = 1 + 0.75f * c * (1 - suave (latido / 0.62f)); X = cx + (X - cx) * z; Y = cy + (Y - cy) * z; break; }
                case Dive: { const float f = suave (medio2 * 2 - 1) * c, z = 1 + 1.4f * f * std::max (0.0f, (Y - cy * 0.6f) / U); Y = cy + (Y - cy) / z - f * U * 0.10f; X = cx + (X - cx) * (1 + 0.8f * f * (Y / U)); break; }
                default: break;
            }
            if (R == Codec && b > 0.01f) { const int bx = x / 7, by = y / 7; const float h = az (bx * 31 + by, (int) (flota * 5)); if (h < 0.42f * b) { X += (az (bx, by + 3) - 0.5f) * 22 * b; Y += (az (by, bx + 9) - 0.5f) * 14 * b; } if (h > 1 - 0.22f * b) continue; }
            if (B == Choir) { const float q = std::atan2 (Y - cy, X - cx), rr = 1 + 0.10f * a * std::sin (q * 5 + flota * 1.4f); X = cx + (X - cx) * rr; Y = cy + (Y - cy) * rr; }
            float s, gx, gy; campo (X, Y, ci, si, kx2, ky, pot, B == Wire ? a : 0, &k, s, gx, gy); if (s < 0.05f) continue;
            if (R == Fuzz) s *= 1 + 1.5f * b * (ns (X * 0.52f, Y * 0.52f + flota * 7) - 0.52f) + 0.5f * b * (az (x + y * 131, (int) (flota * 18)) - 0.5f); if (s < 0.52f) continue;
            float la = 0, lb = 1e-9f; for (int i = 0; i < kGotas; ++i) if (const auto& q = got[(size_t) i]; q.r > 0.5f) { const float dx = X - q.x, dy = Y - q.y, w = std::exp (-0.9f * (dx * dx + dy * dy) / (q.r * q.r)) * q.r; la += w * lomo[(size_t) i]; lb += w; } const float hi = std::max (0.9f, la / lb), dd = cl ((hi - std::log (s)) / (hi + 0.654f), 0, 1), g = 1 / std::sqrt (gx * gx + gy * gy + 1e-9f), rad = std::sqrt (dd), nx = gx * g * rad, ny = gy * g * rad, nz = std::sqrt (1 - dd);
            float lam = -0.50f * nx - 0.62f * ny + 0.60f * nz; const float br = -0.29f * nx - 0.36f * ny + 0.89f * nz; if (R == Clip) lam += (std::round (lam * 2.4f) / 2.4f - lam) * std::min (1.0f, b * 1.4f); float q = lam > 0 ? 0.98f - 0.88f * std::pow (lam, 1.05f) : 0.98f - 0.30f * lam; q -= 0.50f * suave ((dd - 0.55f) / 0.43f) * suave ((0.45f * nx + 0.89f * ny - 0.35f) / 0.6f); q = std::max (q, 0.42f * suave ((dd - 0.72f) / 0.23f) * (lam > 0 ? 1.0f : 0.0f));
            const float gl = B == Gloss ? 0.075f * a : 0; if (br > 0.968f - gl) q = 0; else if (br > 0.93f - gl * 2) q *= 0.45f; if (B == Gloss) q = cl ((q - 0.44f) * (1 + 1.1f * a) + 0.5f, 0, 1);
            if (B == Glass) { const float ori = suave ((dd - 0.50f) / 0.4f), adentro = 0.55f * suave (1 - std::abs (dd - 0.34f) / 0.06f); q += (std::max (q * ori, adentro * (ny > -0.2f ? 1.0f : 0.3f)) - q) * std::min (1.0f, a * 1.3f); }
            if (B == Ghost) { const float z = 0.30f + 0.62f * (1 - q) * suave ((float) y / (float) H * 1.6f); q += (z - q) * a; if (az (x, y) < 0.30f * a * (1 - dd)) continue; }
            if (R == Fold) q += (0.5f + 0.5f * std::sin (dd * (10 + 22 * b) - flota * 3) - q) * std::min (1.0f, b * 1.3f); if (R == Tape) q += 0.75f * b * (ns (X * 0.10f - flota * 4, Y * 1.0f) - 0.45f); if (R == Static) q += 1.7f * b * (az (x + y * 97, (int) (flota * 15)) - 0.5f); if (R == Shred && az ((int) std::floor (X * 0.55f + Y * 0.20f), (int) (flota * 11)) < 0.55f * b) continue;
            tono[(size_t) (y * W + x)] = cl (q, 0, 1);
        }
        auto fuera = [&] (int x, int y) { return x < 0 || x >= W || y < 0 || y >= H || tono[(size_t) (y * W + x)] < 0; };
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float q = tono[(size_t) (y * W + x)]; if (q < 0) continue; float v = trama (q, x, y); if (bl == 1 && ! (R == Codec && b > 0.2f && q < 0.3f) && (fuera (x - 1, y) || fuera (x + 1, y) || fuera (x, y - 1) || fuera (x, y + 1))) v = std::max (v, q > 0.62f ? 1.0f : 0.34f); size[(size_t) (y * W + x)] = v; }
        aire (k, dt, d, A, U); for (auto& p : chispa) if (p.vida > 0) { p.vida -= dt; p.vy += 34 * dt; p.x += p.vx * dt; p.y += p.vy * dt; const int x = (int) p.x, y = (int) p.y; if (x >= 0 && x < W && y >= 0 && y < H && fuera (x, y)) { auto& t = size[(size_t) (y * W + x)]; t = std::max (t, p.vida > 0.3f ? 0.56f : 0.2f); } }
        return true;
    }

private:
    static constexpr int kGotas = 9; struct Gota { float x = 0, y = 0, vx = 0, vy = 0, r = 0; }; struct Mota { float x = 0, y = 0, vx = 0, vy = 0, vida = 0; }; std::array<Gota, kGotas> got {}; std::array<Mota, 80> chispa {}; std::array<Mota, 420> polvo {}; std::vector<float> tono; float antes = 0, flota = 0, am[4] {}, lento = 0, abre = 0, ang = 0, espera = 0, nace = 0; int tipo[4] {}, cual = 0, golpes = 0, vivas = 1; bool listo = false;
    static float ns (float x, float y) { const float fx = std::floor (x), fy = std::floor (y); const int a = (int) fx, c = (int) fy; const float u = suave (x - fx), v = suave (y - fy), p = az (a, c) + (az (a + 1, c) - az (a, c)) * u, q = az (a, c + 1) + (az (a + 1, c + 1) - az (a, c + 1)) * u; return p + (q - p) * v; }
    static float trama (float v, int x, int y) { static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; const int l = (int) std::floor (cl (v * 1.04f, 0, 1) * 3 + (bay[(size_t) ((y & 3) * 4 + (x & 3))] + 0.5f) / 16 * 0.96f); return l <= 0 ? 0.0f : l == 1 ? 0.24f : l == 2 ? 0.56f : 1.0f; }
    void campo (float X, float Y, float ci, float si, float kx, float ky, float pot, float hilos, const Look*, float& s, float& gx, float& gy) const          // suma de gotas y hacia donde baja
    {
        s = gx = gy = 0; for (const auto& q : got) if (q.r > 0.5f) { const float dx = X - q.x, dy = Y - q.y, u = (dx * ci + dy * si) * kx, v = (-dx * si + dy * ci) * ky, r2 = 1 / (q.r * q.r); float m, mu, mv; if (pot < 2.05f) { m = (u * u + v * v) * r2; mu = 2 * u * r2; mv = 2 * v * r2; } else { const float au = std::abs (u), av = std::abs (v), p = std::pow (au, pot) + std::pow (av, pot) + 1e-6f, z = std::pow (p, 2 / pot); m = z * r2; mu = 2 * z / p * std::pow (au, pot - 1) * (u < 0 ? -1.0f : 1.0f) * r2; mv = 2 * z / p * std::pow (av, pot - 1) * (v < 0 ? -1.0f : 1.0f) * r2; } if (m > 6) continue; const float e = std::exp (0.9f - 1.55f * m), f = e * 1.55f; s += e; gx += f * (mu * kx * ci - mv * ky * si); gy += f * (mu * kx * si + mv * ky * ci); }
        if (hilos > 0.02f) for (int i = 0; i < vivas; ++i) { const auto& p = got[(size_t) i]; const auto& q = got[(size_t) ((i + 2) % vivas)]; const float ax = q.x - p.x, ay = q.y - p.y, l2 = ax * ax + ay * ay + 1e-3f, t = cl (((X - p.x) * ax + (Y - p.y) * ay) / l2, 0, 1), dx = X - p.x - ax * t, dy = Y - p.y - ay * t, r2 = 1 / (0.4f + 1.5f * hilos * hilos), m = (dx * dx + dy * dy) * r2; if (m > 6) continue; const float e = std::exp (0.9f - 1.55f * m), f = e * 3.1f * r2; s += e; gx += f * dx; gy += f * dy; }
    }
    void mueve (const Look& k, float dt, float U)
    {
        struct Forma { int n; float R, abre, igual; }; static constexpr Forma F[kBody] = { { 3, 0.30f, 0.7f, 0 }, { 4, 0.31f, 0.8f, 0.5f }, { 9, 0.31f, 1.25f, 1 }, { 6, 0.31f, 1.0f, 0.4f }, { 8, 0.20f, 1.7f, 0.8f }, { 4, 0.28f, 1.05f, 0.6f }, { 5, 0.30f, 1.0f, 0.5f }, { 2, 0.38f, 0.55f, 0 }, { 9, 0.22f, 1.35f, 0.7f }, { 5, 0.30f, 0.95f, 0.3f } };
        const auto& f = F[tipo[0]]; const float a = am[0], R = U * (F[0].R + (f.R - F[0].R) * a), ab = F[0].abre + (f.abre - F[0].abre) * a, ig = f.igual * a; const int n = std::max (3, tipo[0] == Giant ? 2 : (int) std::lround (3 + (float) (f.n - 3) * std::min (1.0f, a * 1.4f))); vivas = n; const float rudo = am[1], mv = am[2];
        const bool g = k.nivel > lento * 1.30f + 0.07f && espera <= 0; lento += (k.nivel - lento) * std::min (1.0f, dt * 5); espera -= dt; if (g) { espera = 0.12f; ++golpes; } const float meta = cl (0.10f + (0.95f + 0.45f * rudo + 0.3f * mv) * k.nivel, 0, 1.35f); abre += (meta - abre) * std::min (1.0f, dt * 7); ang += dt * (0.25f + 0.9f * k.nivel);
        const float cx = (float) W * 0.5f + U * 0.03f * std::sin (flota * 0.31f), cy = (float) H * 0.5f + U * 0.025f * std::sin (flota * 0.43f); auto parte2 = [&] (int i) { return i >= n ? 0.0f : 1.0f * ig + (1 - ig) * (i == 0 ? 1.9f : 0.50f + 0.55f * az (i, 4)); }; float sum = 0; for (int i = 0; i < kGotas; ++i) sum += parte2 (i);
        for (int i = 0; i < kGotas; ++i)
        {
            auto& q = got[(size_t) i]; if (! listo) { q.x = cx; q.y = cy; q.r = i < 3 ? R * 0.6f : 0; } float e = 0; for (int j = 0; j < 4; ++j) e += k.banda[(size_t) std::min (31, 1 + i * 3 + j)] / 4; const float an = ang * (i & 1 ? 1.0f : -0.8f) + (float) i * 2.4f + 0.6f * std::sin (flota * 0.5f + (float) i * 1.7f), lejos = (i == 0 ? 0.35f + 0.5f * ig : (0.75f + 1.1f * e) * (0.75f + 0.5f * az (i + golpes / 3, 6))) * abre * ab;
            float tx = cx + std::cos (an) * R * 1.75f * lejos, ty = cy + std::sin (an) * R * 1.35f * lejos; const float quiere = R * std::sqrt (parte2 (i) / sum) * (1 + 0.32f * e) * (0.98f + 0.16f * (1 - std::min (1.0f, abre * 1.6f))); q.r += (quiere - q.r) * std::min (1.0f, dt * 6);
            tx = cl (tx, q.r * 1.1f + 2, (float) W - q.r * 1.1f - 2); ty = cl (ty, q.r * 1.1f + 2, (float) H - q.r * 1.1f - 2); const float du = 46, am2 = 2 * std::sqrt (du) * 0.42f; if (g) { const float z = U * 0.22f * (0.5f + k.nivel) * (i == 0 ? 0.35f : 1.0f); q.vx += std::cos (an) * z * 1.6f; q.vy += std::sin (an) * z * 1.1f; } for (int s = 0; s < 3; ++s) { const float h = dt / 3; q.vx += ((tx - q.x) * du - q.vx * am2) * h; q.vy += ((ty - q.y) * du - q.vy * am2) * h; q.x += q.vx * h; q.y += q.vy * h; } q.x = cl (q.x, 1, (float) W - 1); q.y = cl (q.y, 1, (float) H - 1);
        }
        listo = true; const int nuevas = g ? (int) (2 + 16 * rudo) : 0; for (int j = 0; j < nuevas; ++j) { cual = (cual + 1) & 0xfffff; auto& p = chispa[(size_t) cual % chispa.size()]; const auto& q = got[(size_t) (cual % n)]; const float an = kTau * az (cual, 1), v = U * (0.12f + 0.45f * az (cual, 2) * (0.4f + rudo)); p = { q.x + std::cos (an) * q.r, q.y + std::sin (an) * q.r, std::cos (an) * v + q.vx * 0.3f, std::sin (an) * v - U * 0.08f, 0.4f + 0.7f * az (cual, 3) }; }
    }
    void aire (const Look& k, float dt, float d, int A, float U)                      // Air: lo que lo rodea
    {
        if (d < 0.01f) { for (auto& m : polvo) m.vida = 0; return; } auto pon = [&] (int x, int y, float v) { if (x >= 0 && x < W && y >= 0 && y < H && tono[(size_t) (y * W + x)] < 0) { auto& t = size[(size_t) (y * W + x)]; t = std::max (t, v); } };
        if (A == Echo || A == Wide) { for (int s = 1; s <= (A == Echo ? 3 : 1); ++s) for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (tono[(size_t) (y * W + x)] >= 0 && ((x + y) & 1) == 0 && (s < 2 || (y & 1) == 0) && (s < 3 || (x & 3) == 0)) { if (A == Echo) pon (x + s * (int) (3 + 5 * d), y - s * (int) (2 + 4 * d), 0.24f); else { const int z = (int) (3 + 9 * d); pon (x + z, y, 0.24f); pon (x - z, y, 0.24f); } } return; }
        nace += dt * (120 + 900 * k.nivel) * d; const int n = std::min (70, (int) nace); nace = std::min (nace - (float) n, 1.0f); const float cx = (float) W / 2, cy = (float) H / 2;
        for (int i = 0; i < n; ++i) { cual = (cual + 1) & 0xfffff; const auto& q = got[(size_t) (cual % vivas)]; const float an = kTau * az (cual, 1), x = q.x + std::cos (an) * q.r * 1.05f, y = q.y + std::sin (an) * q.r * 1.05f; auto& m = polvo[(size_t) cual % polvo.size()]; const float v = U * (0.05f + 0.16f * az (cual, 3)); m.x = x; m.y = y; m.vida = 1; m.vx = std::cos (an) * v; m.vy = std::sin (an) * v; if (A == Shimmer) { m.vx *= 0.5f; m.vy = -U * (0.12f + 0.35f * az (cual, 5)); } if (A == Smear) { m.vx = U * (0.15f + 0.5f * az (cual, 5)); m.vy *= 0.15f; } if (A == Bloom) { m.x = cx + (x - cx) * (1.9f + az (cual, 6)); m.y = cy + (y - cy) * (1.9f + az (cual, 7)); m.vx = (cx - m.x) * 0.5f; m.vy = (cy - m.y) * 0.5f; } if (A == Grains) { m.vx *= 2.6f; m.vy *= 2.6f; } if (A == Wall) { m.x += (az (cual, 8) - 0.5f) * U * 0.3f; m.y += (az (cual, 9) - 0.5f) * U * 0.3f; } }
        for (auto& m : polvo) if (m.vida > 0) { m.vida -= dt * (A == Grains ? 1.7f : 0.7f); m.x += m.vx * dt; m.y += m.vy * dt; const float v = A == Wall ? (m.vida > 0.45f ? 0.56f : 0.24f) : A == Grains ? (m.vida > 0.5f ? 1.0f : 0.56f) : m.vida > 0.7f ? 0.56f : m.vida > 0.25f ? 0.22f : 0.08f; pon ((int) m.x, (int) m.y, v); if (A == Grains) { pon ((int) m.x + 1, (int) m.y, v); pon ((int) m.x, (int) m.y + 1, v); pon ((int) m.x + 1, (int) m.y + 1, v); } }
    }
};
}
