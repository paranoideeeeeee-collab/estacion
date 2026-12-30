#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// La pantalla: un atardecer donde cada nota es una ola. Nacen juntas y se abren (o se resbalan) igual que las notas; el bajo es la de enfrente
// y la melodia salta como chispas. El nombre del acorde va arriba, hecho de los mismos cuadritos.
namespace csl
{
struct Solsticio
{
    int W = 0, H = 0, C = 2; float px = 0, py = 0; std::vector<float> size, letra; float nombre = 0;        // letra: 1 donde va el nombre
    void acorde (const int* v, int n, int bajo, bool liga, float tau)
    {
        float centro = -1; for (int i = 0; i < n; ++i) centro += (float) v[i] / (float) n; std::vector<Capa*> va; for (auto& c : capas) if (c.abajo) va.push_back (&c); std::sort (va.begin(), va.end(), [] (Capa* a, Capa* b) { return a->meta < b->meta; }); std::vector<int> l { bajo }; l.insert (l.end(), v, v + n); std::vector<Capa> nuevas; tau = std::max (0.02f, tau);
        if (liga && ! va.empty()) { for (size_t i = 0; i < std::max (va.size(), l.size()); ++i) if (i < va.size() && i < l.size()) { va[i]->meta = (float) l[i]; va[i]->tau = tau; va[i]->edad = std::min (va[i]->edad, 0.5f); } else if (i < va.size()) va[i]->abajo = false; else nuevas.push_back ({ va.back()->nota, (float) l[i], 0, 0, tau, ++semilla, true, false }); }
        else { for (auto* c : va) { c->abajo = false; c->corta = true; } for (size_t i = 0; i < l.size(); ++i) nuevas.push_back ({ i == 0 ? (float) l[i] : centro, (float) l[i], 0, 0, tau, (int) l[i], true, false }); } for (auto& c : nuevas) if (capas.size() < 26) capas.push_back (c); aparece = liga ? 1.0f : 0.0f; vive = true;
    }
    void suelta() { for (auto& c : capas) c.abajo = false; vive = false; } void chispa (int nota, float f) { if (chispas.size() > 20) chispas.erase (chispas.begin()); chispas.push_back ({ nota, f, 0, ++semilla }); }
    bool dibuja (float t, float nivel, float an, float al)
    {
        if (t < antes) antes = 0; const float dt = std::min (0.12f, t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = t; const int w = std::max (4, (int) (an / (float) C)), h = std::max (4, (int) (al / (float) C)); if (w != W || h != H) { W = w; H = h; px = (an - (float) (W * C)) / 2; py = (al - (float) (H * C)) / 2; letra.clear(); } tinta.assign ((size_t) (W * H), 0.0f); size.assign (tinta.size(), 0.0f); if (letra.size() != tinta.size()) letra.assign (tinta.size(), 0.0f); if (halo.size() != tinta.size()) halo.assign (tinta.size(), 0.0f);
        niv += (nivel - niv) * std::min (1.0f, dt * (nivel > niv ? 20.0f : 5.0f)); aparece = std::min (1.0f, aparece + dt / 0.16f); nombre += ((vive ? 0.94f : 0.40f) - nombre) * std::min (1.0f, dt * (vive ? 30.0f : 2.2f)); fase += dt; if (fase > 6283.185f) fase -= 6283.185f; float suma = 0;
        for (auto& c : capas) { c.edad += dt; c.nota += (c.meta - c.nota) * (1 - std::exp (-dt / c.tau)); const float m = c.abajo ? 1 - 0.32f * std::min (1.0f, c.edad / 2) : 0.0f; c.e += (m - c.e) * (1 - std::exp (-dt / (c.abajo ? 0.045f : c.corta ? 0.10f : 0.55f))); suma += c.e; } capas.erase (std::remove_if (capas.begin(), capas.end(), [] (const Capa& c) { return ! c.abajo && c.e < 0.02f; }), capas.end()); const float en = std::min (1.0f, suma / 3.6f); ener += (en - ener) * std::min (1.0f, dt * 9);
        const float RA = (float) W / (float) H, R = 0.26f + 0.045f * ener + 0.02f * niv; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float u = ((float) x + 0.5f) / (float) H, v = ((float) y + 0.5f) / (float) H, dx = u - RA * 0.70f, dy = v - (0.50f - 0.05f * ener), d = std::sqrt (dx * dx + dy * dy); const float sol = std::clamp ((R - d) / 0.05f, 0.0f, 1.0f) * (0.16f + 0.62f * std::clamp ((v - 0.18f) / 0.55f, 0.0f, 1.0f)) * (0.52f + 0.48f * ener), aura = (0.05f + 0.16f * ener) * std::exp (-std::max (d - R, 0.0f) / 0.16f); tinta[id (x, y)] = std::max (sol, aura); }
        orden.clear(); const float calma = 1 - 0.9f * ener; for (int i = 0; i < 3 && calma > 0.12f; ++i) orden.push_back ({ 62.0f - 9.0f * (float) i, 0, 0.42f * calma, 0, 1, 11 + i * 7, true, false }); for (const auto& c : capas) if (c.e > 0.02f) orden.push_back (c); std::stable_sort (orden.begin(), orden.end(), [] (const Capa& a, const Capa& b) { return a.nota > b.nota; });
        for (const auto& c : orden) { const float p = std::clamp ((c.nota - 33) / 53, 0.0f, 1.1f), e = std::min (1.0f, c.e), base = 1.03f - 0.44f * (1 - std::exp (-2.1f * p)) / 0.878f, fr = 2.2f + 7.5f * p, am = (0.060f + 0.075f * (1 - p)) * e * (0.85f + 0.5f * niv), m = (float) (c.s % 97), fu = (1.02f - 0.32f * p) * std::pow (e, 0.6f), cae = 0.11f + 0.05f * (1 - p); for (int x = 0; x < W; ++x) { const float X = ((float) x + 0.5f) / (float) W, cr = base + 0.16f * (1 - e) - am * (std::sin (fr * X * 2 + fase * (0.5f + 0.25f * p) + m * 2.1f) + 0.55f * std::sin (fr * 3.3f * X - fase * 0.8f + m) + 0.30f * std::sin (fr * 7.1f * X + fase * 1.7f + m * 0.7f) * e) * (0.55f + 0.45f * std::sin (3.14159f * X)); for (int y = std::max (0, (int) (cr * (float) H - 0.5f)); y < H; ++y) { const float w2 = ((float) y + 0.5f) / (float) H - cr; if (w2 <= 0) continue; const float den = std::min (1.0f, w2 / 0.012f); auto& q = tinta[id (x, y)]; q = q * (1 - den) + (fu * std::exp (-w2 / cae) + 0.05f) * den; } } }
        static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float b = bay[(size_t) ((y & 3) * 4 + (x & 3))] / 16; auto q = tinta[id (x, y)]; q = q > 0.035f + 0.05f * b ? std::clamp (q + (b - 0.5f) * 0.16f, 0.0f, 1.0f) : 0.0f; tinta[id (x, y)] = q; }
        for (auto& c : chispas) { c.edad += dt; const float cx = RA * (0.14f + 0.72f * std::clamp ((float) (c.nota - 64) / 28, 0.0f, 1.0f)); for (int i = 0; i < 44; ++i) { const float x = cx + (az (c.s, i) + az (c.s, i + 100) - 1) * 0.10f * (1 + c.edad * 2.4f), y = 0.55f - az (c.s, i + 200) * 0.62f * (1 - std::exp (-c.edad * 1.5f)) + 0.04f * c.edad * c.edad, z = std::exp (-c.edad * 1.5f) * az (c.s, i + 300) * (0.5f + 0.5f * c.f); const int X = (int) (x * (float) H), Y = (int) (y * (float) H); if (z > 0.08f && X >= 0 && Y >= 0 && X < W && Y < H) tinta[id (X, Y)] = std::max (tinta[id (X, Y)], 0.35f + 0.65f * z); } } chispas.erase (std::remove_if (chispas.begin(), chispas.end(), [] (const Chispa& c) { return c.edad > 1.8f; }), chispas.end());
        for (size_t i = 0; i < tinta.size(); ++i) size[i] = tinta[i] * (1 - halo[i]); return true;
    }
    bool prende (int x, int y) const { static constexpr float bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return letra[id (x, y)] > 0.5f && bay[(size_t) ((y & 3) * 4 + (x & 3))] / 16 < aparece * 1.05f; }
    void aclara() { halo.assign (letra.size(), 0.0f); constexpr int r = 6; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (letra[id (x, y)] > 0.5f) for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) if (x + i >= 0 && y + j >= 0 && x + i < W && y + j < H) { const float d = std::sqrt ((float) (i * i + j * j)); auto& q = halo[id (x + i, y + j)]; q = std::max (q, std::clamp (1.25f - d / (float) r, 0.0f, 0.97f)); } } size_t id (int x, int y) const { return (size_t) (y * W + x); }
private:
    struct Capa { float nota = 60, meta = 60, e = 0, edad = 0, tau = 0.1f; int s = 0; bool abajo = true, corta = false; }; struct Chispa { int nota; float f, edad; int s; }; static float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    std::vector<Capa> capas, orden; std::vector<Chispa> chispas; std::vector<float> tinta, halo; float antes = 0, niv = 0, fase = 0, ener = 0, aparece = 0; int semilla = 0; bool vive = false;
};
}
