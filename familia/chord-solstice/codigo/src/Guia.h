#pragma once
#include "Acordes.h"

// La guia: con cual empezar y hacia donde seguir. Conoce el camino de cada ambiente, evita regresarse por donde vino y cada tanto invita a volver a casa.
namespace csl
{
struct Guia
{
    std::array<float, 7> peso {}; int pasos = 0, antes = -1, antes2 = -1, ambiente = -1;          // peso: 1 la mejor, menos las otras, 0 nada
    void empieza (int amb) { ambiente = amb; pasos = 0; antes = antes2 = -1; static constexpr int e[kAmbientes][3] = { { 5, 0, 3 }, { 0, 3, 1 }, { 0, 5, 3 }, { 0, 5, 3 }, { 0, 3, 5 }, { 0, 5, 3 }, { 5, 3, 0 }, { 0, 4, 2 } }; peso.fill (0); for (int g : e[std::clamp (amb, 0, kAmbientes - 1)]) peso[(size_t) g] = 0.8f; }
    void sigue (int amb, int g, int mods)
    {
        static constexpr int s[kAmbientes][7][3] = {
            { { 3, 5, 2 }, { 4, 3, 2 }, { 5, 3, 1 }, { 0, 4, 2 }, { 0, 5, 2 }, { 3, 1, 4 }, { 3, 0, 5 } },
            { { 1, 3, 5 }, { 0, 6, 3 }, { 3, 5, 0 }, { 0, 4, 2 }, { 5, 3, 0 }, { 3, 1, 2 }, { 2, 5, 0 } },
            { { 5, 3, 2 }, { 0, 2, 5 }, { 5, 6, 3 }, { 0, 6, 1 }, { 0, 5, 3 }, { 6, 2, 1 }, { 2, 0, 5 } },
            { { 2, 3, 6 }, { 3, 0, 4 }, { 5, 3, 0 }, { 4, 0, 6 }, { 0, 5, 2 }, { 3, 6, 1 }, { 3, 0, 5 } },
            { { 1, 3, 2 }, { 3, 0, 6 }, { 3, 5, 0 }, { 0, 4, 1 }, { 0, 3, 6 }, { 3, 1, 4 }, { 0, 3, 5 } },
            { { 5, 2, 3 }, { 4, 6, 0 }, { 5, 3, 1 }, { 6, 4, 0 }, { 0, 5, 3 }, { 1, 3, 4 }, { 0, 4, 2 } },
            { { 4, 5, 3 }, { 4, 3, 5 }, { 5, 3, 1 }, { 4, 0, 5 }, { 5, 0, 3 }, { 3, 4, 1 }, { 3, 0, 4 } },
            { { 4, 1, 5 }, { 5, 4, 0 }, { 0, 5, 6 }, { 4, 0, 2 }, { 5, 1, 6 }, { 1, 0, 4 }, { 0, 4, 2 } } };
        amb = std::clamp (amb, 0, kAmbientes - 1); g = std::clamp (g, 0, 6); if (amb != ambiente) { empieza (amb); } if (g != ultimo || pasos == 0) { antes2 = antes; antes = pasos > 0 ? ultimo : -1; ultimo = g; ++pasos; }
        std::array<float, 7> v {}; for (int i = 0; i < 3; ++i) v[(size_t) s[amb][g][i]] = 1.0f - 0.16f * (float) i; const int r = kAmb[amb][g].r;
        if (mods & Dark) for (int i = 0; i < 7; ++i) { const int d = ((kAmb[amb][i].r - r) % 12 + 12) % 12; if (d == 5) v[(size_t) i] = 1.5f; else if (d == 11) v[(size_t) i] = 1.3f; } if (mods & Flip && g != 0) v[0] += 0.7f; if (pasos >= 4 && v[0] > 0) v[0] += 0.24f; if (antes >= 0) v[(size_t) antes] -= 0.30f; if (antes2 >= 0) v[(size_t) antes2] -= 0.10f; v[(size_t) g] = 0; if (g == 0) pasos = 1;
        peso.fill (0); for (int k = 0; k < 3; ++k) { const auto m = std::max_element (v.begin(), v.end()); if (*m <= 0.05f) break; peso[(size_t) (m - v.begin())] = k == 0 ? 1.0f : k == 1 ? 0.55f : 0.40f; *m = 0; }
    }
private:
    int ultimo = -1;
};
}
