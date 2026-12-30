#pragma once
#include "Motor.h"
#include <vector>

namespace pxp
{
struct Vz { bool on; float ancho, ataque, suelta, barre, tono, fino, desliza, sale; };  // sale en dB
struct Preset { int grupo; const char* nombre; Vz a, b, r; };
constexpr int kGrupos = 6; static const char* const grupos[kGrupos] = { "Leads", "Bajos", "Acordes", "Percusión", "Efectos", "Raros" };
inline Vz pu (float w, float a, float r, float o = -6, float t = 0, float f = 0, float g = 0, float s = 0) { return { true, w, a, r, s, t, f, g, o }; } inline Vz ru (float m, float a, float r, float o = -8, float t = 0, float s = 0) { return { true, m, a, r, s, t, 0, 0, o }; }
inline const std::vector<Preset>& presets()
{
    static const Vz np { false, 0.5f, 0.002f, 0.2f, 0, 0, 0, 0, -6 }, nr { false, 0, 0.001f, 0.12f, 0, 0, 0, 0, -10 };
    static const std::vector<Preset> l {
        //                                ancho  sube    suelta  dB   tono fino desliza barre
        { 0, "Ficha dorada",       pu (0.50f, 0.002f, 0.18f, -6), pu (0.25f, 0.002f, 0.18f, -10, 0, 7), nr },
        { 0, "Aventura",           pu (0.25f, 0.002f, 0.12f, -6), np, nr },
        { 0, "Dos en uno",         pu (0.125f, 0.002f, 0.20f, -7, 0, -6), pu (0.25f, 0.002f, 0.20f, -7, 0, 6), nr },
        { 0, "Silbido",            pu (0.50f, 0.030f, 0.25f, -6, 12, 0, 0.06f), np, nr },
        { 0, "Princesa",           pu (0.50f, 0.012f, 0.35f, -7), pu (0.125f, 0.040f, 0.45f, -13, 12, 5), nr },
        { 0, "Turbo",              pu (0.25f, 0.002f, 0.10f, -6), pu (0.25f, 0.002f, 0.10f, -9, 12, -4), nr },
        { 0, "Cinta estirada",     pu (0.33f, 0.002f, 0.30f, -6, 0, -11, 0.12f), pu (0.33f, 0.002f, 0.30f, -6, 0, 11, 0.16f), nr },
        { 0, "Nasal",              pu (0.08f, 0.002f, 0.14f, -4), np, nr },
        { 0, "Himno de estadio",   pu (0.50f, 0.006f, 0.40f, -8), pu (0.50f, 0.006f, 0.40f, -10, 7), nr },
        { 0, "Con pelusa",         pu (0.25f, 0.002f, 0.16f, -7), np, { true, 0, 0.001f, 0.05f, 0, 24, 0, 0, -18 } },

        { 1, "Bajo de bolsillo",   pu (0.50f, 0.002f, 0.08f, -4, -12), np, nr },
        { 1, "Bajo gordo",         pu (0.50f, 0.002f, 0.12f, -6, -24), pu (0.25f, 0.002f, 0.12f, -8, -12, 6), nr },
        { 1, "Bajo con filo",      pu (0.125f, 0.002f, 0.10f, -5, -12), pu (0.50f, 0.002f, 0.10f, -9, -24), nr },
        { 1, "Bajo que resbala",   pu (0.50f, 0.002f, 0.14f, -5, -12, 0, 0.10f), pu (0.25f, 0.002f, 0.14f, -10, -12, 9, 0.10f), nr },
        { 1, "Bajo con golpe",     pu (0.50f, 0.002f, 0.12f, -5, -12), np, { true, 0, 0.001f, 0.035f, 0, -6, 0, 0, -12 } },
        { 1, "Subterráneo",        pu (0.50f, 0.010f, 0.30f, -4, -24), np, nr },
        { 1, "Motor viejo",        pu (0.18f, 0.002f, 0.18f, -6, -24, -14), pu (0.18f, 0.002f, 0.18f, -6, -24, 14), nr },

        { 2, "Quintas",            pu (0.50f, 0.002f, 0.25f, -9), pu (0.50f, 0.002f, 0.25f, -10, 7), nr },
        { 2, "Órgano de feria",    pu (0.50f, 0.004f, 0.10f, -9), pu (0.50f, 0.004f, 0.10f, -11, 12), nr },
        { 2, "Colchón",            pu (0.25f, 0.350f, 1.20f, -11, 0, -8), pu (0.33f, 0.450f, 1.40f, -11, 0, 8), nr },
        { 2, "Nube de pulsos",     pu (0.125f, 0.180f, 0.90f, -10, 12, -5), pu (0.50f, 0.300f, 1.10f, -11, 0, 5), nr },
        { 2, "Cuarta perdida",     pu (0.25f, 0.002f, 0.30f, -10), pu (0.25f, 0.002f, 0.30f, -11, 5, 4), nr },
        { 2, "Marea baja",         pu (0.50f, 0.600f, 2.00f, -4), np, { true, 0, 0.500f, 4.00f, 0, 6, 0, 0, -26 } },
        { 2, "Campanario",         pu (0.125f, 0.002f, 1.40f, -10, 12), pu (0.125f, 0.002f, 1.80f, -14, 19, 3), nr },

        { 3, "Bombo de pila",      pu (0.50f, 0.001f, 0.14f, -2, -12, 0, 0, -6), np, { true, 0, 0.001f, 0.012f, 0, -12, 0, 0, -10 } },
        { 3, "Tarola",             pu (0.50f, 0.001f, 0.05f, -9, -5, 0, 0, -6), np, ru (0, 0.001f, 0.16f, -3, 6) },
        { 3, "Platillo cerrado",   np, np, ru (0, 0.001f, 0.045f, 1, 24) },
        { 3, "Platillo abierto",   np, np, ru (0, 0.001f, 0.320f, -2, 24) },
        { 3, "Lata",               np, np, ru (1, 0.001f, 0.120f, -1, 12) },
        { 3, "Tom de juguete",     pu (0.50f, 0.001f, 0.22f, -3, 0, 0, 0, -3), np, nr },
        { 3, "Palmada",            np, np, ru (0.25f, 0.012f, 0.110f, 1, 12) },
        { 3, "Zapatazo",           np, np, ru (0, 0.001f, 0.090f, -1, -18, -2) },

        { 4, "Moneda",             pu (0.50f, 0.001f, 0.45f, -6, 12), pu (0.50f, 0.060f, 0.45f, -7, 17), nr },
        { 4, "Brinco",             pu (0.50f, 0.001f, 0.20f, -5, 0, 0, 0, 3), np, nr },
        { 4, "Láser",              pu (0.25f, 0.001f, 0.25f, -5, 24, 0, 0, -6), np, nr },
        { 4, "Caída libre",        pu (0.50f, 0.002f, 0.60f, -6, 12, 0, 0, -1.5f), pu (0.50f, 0.002f, 0.60f, -9, 12, 20, 0, -1.6f), nr },
        { 4, "Explosión",          np, np, ru (0, 0.001f, 1.300f, -2, -10, -1.4f) },
        { 4, "Despegue",           pu (0.125f, 0.300f, 0.50f, -9, -12, 0, 0, 1.4f), np, { true, 0, 0.600f, 4.00f, 1.0f, -12, 0, 0, -12 } },
        { 4, "Alarma",             pu (0.50f, 0.002f, 0.10f, -7, 12), pu (0.50f, 0.002f, 0.10f, -7, 18), nr },
        { 4, "Fin del juego",      pu (0.25f, 0.002f, 0.90f, -6, 0, 0, 0.30f, -0.8f), pu (0.25f, 0.002f, 0.90f, -9, -5, 0, 0.30f, -0.9f), nr },

        { 5, "Robot resfriado",    pu (0.05f, 0.002f, 0.12f, -4, -12), np, { true, 1, 0.001f, 4.00f, 0, 0, 0, 0, -14 } },
        { 5, "Metal soñado",       pu (0.125f, 0.200f, 0.90f, -12, 0, 12), np, { true, 1, 0.150f, 4.00f, 0, 12, 0, 0, -14 } },
        { 5, "Desafinado bonito",  pu (0.40f, 0.002f, 0.35f, -7, 0, -28), pu (0.60f, 0.002f, 0.35f, -7, 0, 28), nr },
        { 5, "Tritono",            pu (0.25f, 0.002f, 0.20f, -8), pu (0.125f, 0.002f, 0.20f, -9, 6), nr },
        { 5, "Módem",              pu (0.50f, 0.001f, 0.12f, -9, 19, 0, 0, 2), pu (0.50f, 0.001f, 0.12f, -9, 24, 0, 0, -2), { true, 1, 0.001f, 0.20f, 0, 24, 0, 0, -14 } },
        { 5, "Pila baja",          pu (0.50f, 0.050f, 0.70f, -7, -12, -20, 0.40f, -0.35f), np, { true, 0, 0.001f, 4.00f, 0, 12, 0, 0, -30 } },
        { 5, "Insecto",            pu (0.04f, 0.010f, 0.08f, -3, 24, 0, 0.03f), pu (0.04f, 0.010f, 0.08f, -5, 24, 35, 0.05f), nr },
        { 5, "Viento digital",     np, np, { true, 0.15f, 0.700f, 4.00f, 0, 0, 0, 0, -2 } } };
    return l;
}
}
