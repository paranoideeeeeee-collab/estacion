#pragma once
#include "Motor.h"
namespace cnb
{
struct Preset { int grupo; const char* nombre; int modo, forma; bool sync; int ritmo; float hz, hondo, vuelve, densa, ancho, graves, mezcla; };
constexpr int kGrupos = 5; static const char* const grupos[kGrupos] = { "Chorus", "Flanger", "Phaser", "Ancho", "Locos" };
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> l = {
        { 0, "Guitarra de los 80", Chorus, Sine, false, 3, 0.70f, 0.45f, 0, 0.15f, 0.85f, 80, 0.50f },
        { 0, "Terciopelo", Chorus, Sine, false, 3, 0.32f, 0.40f, 0, 0.45f, 0.90f, 120, 0.45f },
        { 0, "Coro de ángeles", Chorus, Drift, false, 3, 0.45f, 0.60f, 0, 1.00f, 1.00f, 150, 0.60f },
        { 0, "Bajo post punk", Chorus, Triangle, false, 3, 0.90f, 0.42f, 0, 0.15f, 0.70f, 160, 0.48f },
        { 0, "Piano mojado", Chorus, Sine, false, 3, 0.55f, 0.50f, 0.15f, 0.30f, 0.85f, 100, 0.45f },
        { 0, "Synthpop", Chorus, Triangle, false, 3, 0.50f, 0.55f, 0, 0.45f, 1.00f, 110, 0.55f },
        { 0, "Voz doblada", Chorus, Drift, false, 3, 0.60f, 0.28f, 0, 0.30f, 0.90f, 180, 0.38f },
        { 0, "Cassette desafinado", Chorus, Drift, false, 3, 1.40f, 0.62f, 0, 0.00f, 0.50f, 20, 0.85f },
        { 0, "Doce cuerdas", Chorus, Sine, false, 3, 1.10f, 0.35f, 0, 0.60f, 0.95f, 140, 0.55f },
        { 0, "Chorus pesado", Chorus, Triangle, false, 3, 0.38f, 0.75f, 0.35f, 0.70f, 1.00f, 120, 0.60f },
        { 0, "Nostalgia", Chorus, Sine, true, 3, 0.50f, 0.55f, 0.10f, 0.30f, 0.80f, 90, 0.55f },
        { 0, "Supersaw en cualquier cosa", Chorus, Drift, false, 3, 0.25f, 0.85f, 0, 1.00f, 1.00f, 130, 0.72f },

        { 1, "Avión clásico", Flanger, Triangle, true, 1, 0.12f, 0.75f, 0.70f, 0.00f, 0.60f, 60, 0.50f },
        { 1, "Turbina", Flanger, Sine, true, 2, 0.20f, 0.95f, 0.88f, 0.00f, 0.80f, 80, 0.52f },
        { 1, "Metal líquido", Flanger, Sine, false, 3, 0.18f, 0.55f, 0.92f, 0.00f, 0.90f, 120, 0.50f },
        { 1, "Tubo hueco", Flanger, Triangle, false, 3, 0.15f, 0.60f, -0.85f, 0.00f, 0.70f, 60, 0.50f },
        { 1, "Hi hats de seda", Flanger, Sine, true, 2, 0.30f, 0.45f, 0.40f, 0.35f, 1.00f, 400, 0.45f },
        { 1, "Guitarra grunge", Flanger, Sine, false, 3, 0.35f, 0.50f, 0.55f, 0.00f, 0.75f, 100, 0.48f },
        { 1, "Subida de cabina", Flanger, Up, true, 2, 0.20f, 0.80f, 0.75f, 0.00f, 0.80f, 100, 0.55f },
        { 1, "Caída libre", Flanger, Down, true, 2, 0.20f, 0.80f, 0.75f, 0.00f, 0.80f, 100, 0.55f },
        { 1, "Robot amable", Flanger, Sine, false, 3, 0.08f, 0.18f, 0.95f, 0.00f, 0.40f, 60, 0.55f },
        { 1, "Batería espacial", Flanger, Triangle, true, 4, 0.40f, 0.65f, 0.60f, 0.00f, 1.00f, 150, 0.42f },
        { 1, "Remolino corto", Flanger, Sine, true, 6, 1.00f, 0.50f, 0.50f, 0.35f, 0.90f, 120, 0.50f },
        { 1, "Cuatro aviones", Flanger, Drift, false, 3, 0.20f, 0.85f, 0.55f, 1.00f, 1.00f, 90, 0.55f },

        { 2, "Teclas de los 70", Phaser, Sine, false, 3, 0.60f, 0.55f, 0.25f, 0.00f, 0.60f, 60, 0.50f },
        { 2, "Funk", Phaser, Triangle, true, 4, 0.90f, 0.65f, 0.45f, 0.00f, 0.40f, 80, 0.50f },
        { 2, "Psicodelia", Phaser, Sine, false, 3, 0.18f, 0.85f, 0.70f, 0.40f, 0.90f, 70, 0.52f },
        { 2, "Doce huecos", Phaser, Sine, true, 2, 0.20f, 0.75f, 0.35f, 1.00f, 0.90f, 90, 0.50f },
        { 2, "French house", Phaser, Triangle, true, 2, 0.25f, 0.90f, 0.72f, 0.20f, 0.50f, 40, 0.52f },
        { 2, "Pads que respiran", Phaser, Sine, true, 1, 0.10f, 0.80f, 0.45f, 0.50f, 1.00f, 120, 0.50f },
        { 2, "Escalera infinita", Phaser, Up, true, 3, 0.40f, 0.70f, 0.55f, 0.40f, 0.70f, 60, 0.55f },
        { 2, "Pozo sin fondo", Phaser, Down, true, 3, 0.40f, 0.70f, 0.55f, 0.40f, 0.70f, 60, 0.55f },
        { 2, "Voz de sirena", Phaser, Sine, false, 3, 0.35f, 0.60f, 0.82f, 0.20f, 0.80f, 200, 0.45f },
        { 2, "Guitarra desierto", Phaser, Sine, false, 3, 0.28f, 0.50f, 0.20f, 0.10f, 0.70f, 70, 0.48f },
        { 2, "Nasal", Phaser, Triangle, false, 3, 0.50f, 0.60f, -0.75f, 0.20f, 0.60f, 100, 0.50f },
        { 2, "Burbujas", Phaser, Drift, true, 8, 3.00f, 0.75f, 0.70f, 0.10f, 1.00f, 120, 0.52f },

        { 3, "Más ancho y ya", Chorus, Sine, false, 3, 0.25f, 0.18f, 0, 0.45f, 1.00f, 200, 0.35f },
        { 3, "Pared de sintes", Chorus, Drift, false, 3, 0.20f, 0.45f, 0, 1.00f, 1.00f, 180, 0.55f },
        { 3, "Voz abierta", Chorus, Up, false, 3, 0.30f, 0.25f, 0, 0.30f, 1.00f, 220, 0.40f },
        { 3, "Coros de k-pop", Chorus, Down, false, 3, 0.30f, 0.35f, 0, 0.70f, 1.00f, 240, 0.50f },
        { 3, "Lead gigante", Chorus, Triangle, false, 3, 0.35f, 0.50f, 0, 0.70f, 1.00f, 150, 0.58f },
        { 3, "Ambiente lento", Chorus, Drift, false, 3, 0.09f, 0.60f, 0.20f, 0.60f, 1.00f, 120, 0.55f },
        { 3, "Percusión a los lados", Flanger, Drift, false, 3, 0.15f, 0.30f, 0, 0.35f, 1.00f, 300, 0.40f },
        { 3, "Aire", Phaser, Sine, false, 3, 0.12f, 0.45f, 0, 0.30f, 1.00f, 300, 0.40f },
        { 3, "Bajo con alas", Chorus, Sine, false, 3, 0.40f, 0.40f, 0, 0.30f, 1.00f, 280, 0.50f },
        { 3, "Doblaje fino", Chorus, Up, false, 3, 0.30f, 0.12f, 0, 0.00f, 0.90f, 160, 0.42f },
        { 3, "Órgano de feria", Chorus, Sine, false, 3, 5.80f, 0.50f, 0, 0.30f, 1.00f, 120, 0.55f },
        { 3, "Nube completa", Chorus, Drift, false, 3, 0.35f, 0.70f, 0.30f, 1.00f, 1.00f, 100, 0.80f },

        { 4, "Mareo", Chorus, Drift, false, 3, 2.60f, 1.00f, 0.40f, 0.30f, 1.00f, 20, 1.00f },
        { 4, "Bajo el agua", Chorus, Sine, false, 3, 2.20f, 0.90f, 0.55f, 0.45f, 0.80f, 20, 0.95f },
        { 4, "Láser", Flanger, Down, true, 10, 4.00f, 1.00f, 0.92f, 0.00f, 0.90f, 60, 0.65f },
        { 4, "Hélice", Flanger, Triangle, true, 10, 5.00f, 0.70f, 0.80f, 0.00f, 1.00f, 80, 0.55f },
        { 4, "Ovni", Phaser, Drift, false, 3, 6.00f, 0.90f, 0.85f, 0.30f, 1.00f, 80, 0.60f },
        { 4, "Cuerda metálica", Flanger, Drift, false, 3, 0.10f, 0.10f, 0.98f, 0.35f, 0.80f, 60, 0.70f },
        { 4, "Vértigo", Phaser, Up, true, 6, 2.00f, 1.00f, 0.80f, 1.00f, 1.00f, 40, 0.60f },
        { 4, "Hyperpop líquido", Chorus, Up, false, 3, 0.80f, 1.00f, 0.60f, 0.70f, 1.00f, 120, 0.75f },
        { 4, "Mosca", Phaser, Sine, false, 3, 11.00f, 0.80f, 0.70f, 0.10f, 1.00f, 120, 0.60f },
        { 4, "Agujero negro", Flanger, Down, true, 3, 0.50f, 1.00f, -0.92f, 0.00f, 1.00f, 40, 0.70f },
        { 4, "Shoegaze", Chorus, Drift, false, 3, 0.70f, 0.95f, 0.70f, 1.00f, 1.00f, 90, 0.85f },
        { 4, "Señal perdida", Phaser, Drift, true, 12, 8.00f, 1.00f, 0.90f, 0.60f, 1.00f, 60, 0.70f },
    };
    return l;
}
}
