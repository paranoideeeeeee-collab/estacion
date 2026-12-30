#pragma once
#include "Motor.h"
#include <cstdint>
#include <vector>

// La pantalla: abajo gira una orbita aplanada de polvo. Lo que pasa por la compuerta escapa hacia arriba girando y abriendose: si esta abierta sale un chorro,
// si solo deja pasar golpes sale una tanda por golpe. Lo que no alcanza da un brinquito y vuelve a caer a la orbita. Una sola tinta, cuadritos.
namespace gga
{
struct Gravedad
{
    struct Look { std::array<float, 96> entra {}, sale {}; float t = 0, abre = 0, umbral = 0; };          // [0] es lo mas nuevo; todo de 0 a 1 en la misma escala
    int W = 0, H = 0, C = 3; float px = 0, py = 0; std::vector<float> size; void olvida() { W = 0; }

    bool dibuja (const Look& k, float ancho, float alto, int base)
    {
        if (k.t < antes) antes = 0; const float dt = std::min (0.12f, k.t - antes); if (dt < 1 / 29.0f && W > 0) return false; antes = k.t; C = base; W = std::max (4, (int) (ancho / (float) C)); H = std::max (4, (int) (alto / (float) C)); px = (ancho - (float) (W * C)) / 2; py = (alto - (float) (H * C)) / 2; size.assign ((size_t) (W * H), 0.0f);
        float in = 0, out = 0; for (size_t i = 0; i < 3; ++i) { in = std::max (in, k.entra[i]); out = std::max (out, k.sale[i]); } auto sigue = [dt] (float& a, float b, float sube, float baja) { a += (b - a) * std::min (1.0f, dt * (b > a ? sube : baja)); }; const float golpe = std::max (0.0f, out - lento); sigue (lento, out, 9, 5); sigue (nivel, in, 30, 6); sigue (ab, k.abre, 30, 15);
        const float cx = ancho * 0.5f, cy = alto * 0.82f, R = std::min (ancho * 0.27f, alto * 0.46f) * (1 + 0.14f * ab), plano = 0.23f, ladeo = -0.13f; giro += dt * (0.55f + 0.5f * nivel); if (giro > 6283.1853f) giro -= 6283.1853f;

        // la orbita: polvo en tres carriles, los de adentro giran mas rapido. Adelante mas grande, atras mas chico
        for (int i = 0; i < 560; ++i)
        {
            const int carril = i % 10 < 5 ? 0 : i % 10 < 8 ? 1 : 2; const float r = (carril == 0 ? 0.80f : carril == 1 ? 0.56f : 1.0f) + (hs (i, 1) + hs (i, 2) - 1) * (carril == 0 ? 0.085f : 0.045f), a = hs (i, 3) * 6.2831853f + giro * std::pow (r, -1.5f), s = std::sin (a), hondo = 0.5f + 0.5f * s;
            const float grumo = std::max (0.0f, 0.42f + 0.68f * std::sin (a * (carril == 2 ? 1.0f : 2.0f) - giro * 0.7f + (float) carril * 2)), brinco = nivel * (1 + 4 * hs (i, 4)) * std::abs (std::sin (giro * 5 + hs (i, 5) * 6.28f)); punto (cx + R * r * std::cos (a), cy + R * r * (plano * s + ladeo * std::cos (a)) - brinco, (0.17f + 0.85f * hondo * hondo) * (0.28f + 0.80f * grumo) * (carril == 0 ? 1.0f : 0.72f));
        }

        // lo que escapa sube en siete hebras que se tuercen y se abren hacia los lados; lo que no pasa brinca y se cae
        if (golpe > 0.12f && ! subiendo) ++tanda; subiendo = golpe > 0.12f;          // cada golpe sale distinto: otras hebras, otras alturas
        debe += dt * 2100 * out * out * (0.12f + 0.88f * ab) + 330 * golpe * golpe; const int n = std::min (220, (int) debe); debe = std::min (debe - (float) n, 1.0f); const float preso = std::max (0.0f, in - out); debe2 += dt * 170 * std::sqrt (preso) * (preso > 0.03f); const int n2 = std::min (24, (int) debe2); debe2 -= (float) n2;
        for (int i = 0; i < n + n2; ++i)
        {
            const bool libre = i < n; cual = (cual + 1) & 0xfffff; auto& m = motas[(size_t) cual % motas.size()]; const float lado = hs (cual, 7) + hs (cual, 8) - 1; m.libre = libre; m.vida = 1; m.r = 0.80f;
            if (libre) { const int brazo = tanda * 7 + cual % 7; m.a = (float) (cual % 7) * 0.8975979f + 6.2831853f * hs (tanda, 21) + 0.75f * (hs (brazo, 22) - 0.5f) + giro * 1.9f + lado * (0.20f + 0.24f * hs (brazo, 23)); m.vy = alto * (0.62f + 0.34f * out) * (0.80f + 0.42f * hs (brazo, 24)) * (1 + 0.05f * (hs (cual, 3) - 0.5f)); m.y = -hs (cual, 9) * m.vy * dt; m.vr = 1 + 0.22f * (hs (cual, 4) - 0.5f) + 0.10f * (float) (cual % 7 % 3 - 1); m.peso = 0.22f + 0.62f * (1 - std::abs (lado)) * (0.55f + 0.45f * hs (cual, 5)); }
            else { m.a = hs (cual, 1) * 6.2831853f; m.y = 0; m.r = 0.70f + 0.25f * hs (cual, 2); m.vr = 0; m.vy = alto * (0.26f + 0.36f * std::min (1.0f, in / std::max (0.12f, k.umbral))) * (0.6f + 0.4f * hs (cual, 3)); m.peso = 0.20f + 0.25f * hs (cual, 5); }
        }
        for (auto& m : motas) if (m.vida > 0)
        {
            m.y += m.vy * dt; if (m.libre) { m.a += dt * 1.15f; if (m.y > alto) { m.vida = 0; continue; } } else { m.a += dt * 1.4f; m.vy -= alto * 1.7f * dt; if (m.y < 0) { m.vida = 0; continue; } }
            const float h = std::max (0.0f, m.y / (alto * 0.82f)), abierta = m.libre ? m.r + 1.55f * h * std::sqrt (h) * m.vr : m.r, s = std::sin (m.a), X = cx + R * abierta * std::cos (m.a), Y = cy + R * abierta * (plano * s * (1 - 0.3f * h) + ladeo * std::cos (m.a) * (1 - 0.8f * std::min (1.0f, h * 2))) - m.y, hondo = 0.5f + 0.5f * s, luz = m.peso * (0.30f + 0.70f * hondo) * (1 - 0.62f * h * h) * (m.libre ? std::min (1.0f, h * 2.8f) : 1.0f); punto (X, Y, luz); if (m.libre && hondo > 0.35f) { punto (X, Y + (float) C, luz * 0.62f * (1 - 0.6f * h)); if (hondo > 0.6f) punto (X + (float) C, Y, luz * 0.40f * (1 - h)); }
        }
        for (auto& s : size) s = s < 0.07f ? 0.0f : s < 0.34f ? 0.20f : s < 0.74f ? 0.52f : 1.0f; return true;
    }

private:
    struct Mota { float a = 0, r = 0, y = 0, vy = 0, vr = 0, vida = 0, peso = 0; bool libre = false; }; std::array<Mota, 2600> motas {}; float antes = 0, giro = 0, ab = 0, nivel = 0, lento = 0, debe = 0, debe2 = 0; int cual = 0, tanda = 0; bool subiendo = false;
    void punto (float X, float Y, float q) { const int x = (int) std::floor ((X - px) / (float) C), y = (int) std::floor ((Y - py) / (float) C); if (x >= 0 && x < W && y >= 0 && y < H) { auto& s = size[(size_t) (y * W + x)]; s = std::min (1.2f, s + q); } }
    static float hs (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
};
}
