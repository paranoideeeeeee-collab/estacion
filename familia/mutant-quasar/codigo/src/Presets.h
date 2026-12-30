#pragma once
#include "Motor.h"
namespace muq
{
struct Preset { int grupo; const char* nombre; int t[4]; float c[4]; float mutate, keep, tone; };
constexpr int kGrupos = 6; static const char* const grupos[kGrupos] = { "Hyper", "Shoegaze", "Club", "K-pop", "Roto", "Raro" };
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> l = {
        // Hyper
        { 0, "Azúcar radioactiva", { Super, Clip, Stutter, Wide }, { 0.80f, 0.45f, 0.35f, 0.60f }, 0.85f, 0.45f, 0.20f },
        { 0, "Chicle atómico", { Tiny, Crush, mOff, Wide }, { 0.70f, 0.45f, 0, 0.70f }, 0.85f, 0.60f, 0.10f },
        { 0, "Mensaje a las 3 am", { Gloss, Codec, Scatter, Haze }, { 0.80f, 0.60f, 0.25f, 0.35f }, 0.85f, 0.45f, 0 },
        { 0, "Uñas de acrílico", { Wire, Clip, mOff, Smear }, { 0.65f, 0.50f, 0, 0.35f }, 0.80f, 0.55f, 0.25f },
        { 0, "Pantalla rota", { Super, Crush, Stutter, Echo }, { 0.60f, 0.60f, 0.50f, 0.35f }, 0.85f, 0.45f, 0 },
        { 0, "Corazón pixel", { Glass, Crush, Chop, Shimmer }, { 0.50f, 0.50f, 0.40f, 0.40f }, 0.80f, 0.50f, 0 },
        { 0, "Sobredosis de brillo", { Gloss, Fuzz, mOff, Wide }, { 1.00f, 0.40f, 0, 0.80f }, 0.85f, 0.30f, 0.15f },
        { 0, "Beso eléctrico", { Wire, Squash, Tremor, Wide }, { 0.80f, 0.70f, 0.30f, 0.60f }, 0.85f, 0.50f, 0 },
        { 0, "Turbo muñeca", { Tiny, Clip, Pump, Shimmer }, { 0.85f, 0.55f, 0.55f, 0.40f }, 0.85f, 0.45f, 0.10f },
        { 0, "Internet explota", { Super, Fuzz, Scatter, Grains }, { 0.75f, 0.60f, 0.50f, 0.45f }, 0.90f, 0.35f, 0 },
        { 0, "Llanto en autotune", { Choir, Codec, Flutter, Shimmer }, { 0.75f, 0.45f, 0.35f, 0.45f }, 0.85f, 0.45f, 0.10f },
        { 0, "Glitter y sangre", { Gloss, Shred, Stutter, Wall }, { 0.80f, 0.45f, 0.35f, 0.40f }, 0.85f, 0.40f, 0.10f },
        // Shoegaze
        { 1, "Pared de sueños", { Super, Fuzz, mOff, Wall }, { 0.70f, 0.55f, 0, 0.75f }, 0.85f, 0.30f, -0.10f },
        { 1, "Guitarra fantasma", { Ghost, Fuzz, Flutter, Haze }, { 0.65f, 0.45f, 0.40f, 0.60f }, 0.85f, 0.35f, -0.10f },
        { 1, "Censo del cielo", { Bow, Tape, Flutter, Wall }, { 0.70f, 0.60f, 0.45f, 0.60f }, 0.85f, 0.25f, -0.10f },
        { 1, "Lluvia en el cassette", { bOff, Tape, Flutter, Haze }, { 0, 0.80f, 0.65f, 0.45f }, 0.85f, 0.40f, -0.20f },
        { 1, "Verano quemado", { Gloss, Tape, Flutter, Bloom }, { 0.70f, 0.70f, 0.50f, 0.65f }, 0.85f, 0.35f, 0 },
        { 1, "Nube con distorsión", { Super, Fuzz, mOff, Bloom }, { 0.85f, 0.70f, 0, 0.75f }, 0.85f, 0.25f, 0 },
        { 1, "Coro bajo el agua", { Choir, Tape, Flutter, Haze }, { 0.80f, 0.45f, 0.40f, 0.70f }, 0.85f, 0.30f, -0.25f },
        { 1, "Neblina rosa", { Glass, Static, Flutter, Haze }, { 0.55f, 0.40f, 0.35f, 0.65f }, 0.85f, 0.35f, 0 },
        { 1, "Ampli muerto", { Wire, Fuzz, Tremor, Wall }, { 0.35f, 0.85f, 0.25f, 0.45f }, 0.85f, 0.40f, -0.15f },
        { 1, "Sol en los ojos", { Bow, Fuzz, mOff, Shimmer }, { 0.75f, 0.40f, 0, 0.65f }, 0.85f, 0.25f, 0.05f },
        { 1, "Foto movida", { Super, Tape, Flutter, Smear }, { 0.70f, 0.55f, 0.70f, 0.70f }, 0.85f, 0.35f, 0 },
        { 1, "Última cinta", { Ghost, Tape, Dive, Haze }, { 0.50f, 0.75f, 0.50f, 0.50f }, 0.85f, 0.40f, -0.15f },
        // Club
        { 2, "Festival a las 2", { Super, Squash, Pump, Wide }, { 0.95f, 0.70f, 0.75f, 0.70f }, 0.90f, 0.30f, 0.10f },
        { 2, "House de vidrio", { Glass, Squash, Pump, Echo }, { 0.60f, 0.50f, 0.55f, 0.35f }, 0.85f, 0.55f, 0 },
        { 2, "Órgano pirata", { Wire, Clip, Chop, Wide }, { 0.70f, 0.40f, 0.70f, 0.45f }, 0.85f, 0.50f, 0 },
        { 2, "Bodega sin luz", { Giant, Clip, Pump, Haze }, { 0.60f, 0.55f, 0.65f, 0.30f }, 0.85f, 0.50f, -0.10f },
        { 2, "Garage lunar", { Tiny, Squash, Chop, Echo }, { 0.55f, 0.55f, 0.80f, 0.40f }, 0.85f, 0.55f, 0 },
        { 2, "Drop de neón", { Super, Clip, Wobble, Wide }, { 0.85f, 0.65f, 0.60f, 0.65f }, 0.90f, 0.30f, 0.10f },
        { 2, "Rave de gatos", { Tiny, Fold, Stutter, Echo }, { 0.75f, 0.50f, 0.55f, 0.30f }, 0.85f, 0.50f, 0 },
        { 2, "Bajo con dientes", { Giant, Fold, Wobble, aOff }, { 0.55f, 0.65f, 0.55f, 0 }, 0.85f, 0.45f, 0 },
        { 2, "Estrobo", { Gloss, Squash, Chop, Smear }, { 0.70f, 0.60f, 1.00f, 0.30f }, 0.90f, 0.40f, 0.05f },
        { 2, "Perreo industrial", { Giant, Shred, Pump, Wall }, { 0.45f, 0.55f, 0.60f, 0.35f }, 0.85f, 0.50f, 0 },
        { 2, "Subida sin fin", { Super, Static, Tremor, Shimmer }, { 0.80f, 0.45f, 0.50f, 0.55f }, 0.85f, 0.35f, 0.15f },
        { 2, "Sótano 909", { Wire, Tape, Pump, Echo }, { 0.50f, 0.65f, 0.60f, 0.45f }, 0.85f, 0.50f, -0.10f },
        // K-pop
        { 3, "Estribillo brillante", { Super, Squash, mOff, Wide }, { 0.60f, 0.65f, 0, 0.75f }, 0.85f, 0.45f, 0.20f },
        { 3, "Coreografía", { Gloss, Clip, Chop, Wide }, { 0.75f, 0.35f, 0.50f, 0.60f }, 0.85f, 0.45f, 0.10f },
        { 3, "Lightstick", { Glass, Squash, mOff, Shimmer }, { 0.55f, 0.45f, 0, 0.45f }, 0.80f, 0.55f, 0.10f },
        { 3, "Maquillaje perfecto", { Tiny, Squash, mOff, Wide }, { 0.45f, 0.55f, 0, 0.60f }, 0.80f, 0.60f, 0.15f },
        { 3, "Puente dramático", { Bow, Squash, Reverse, Bloom }, { 0.65f, 0.35f, 0.25f, 0.55f }, 0.85f, 0.35f, 0 },
        { 3, "Rap en cromo", { Wire, Clip, Stutter, aOff }, { 0.55f, 0.45f, 0.35f, 0 }, 0.85f, 0.60f, 0.10f },
        { 3, "Final con fuegos", { Super, Clip, Pump, Shimmer }, { 0.90f, 0.45f, 0.45f, 0.50f }, 0.90f, 0.35f, 0.15f },
        { 3, "Caja de música", { Glass, Tape, Flutter, Echo }, { 0.75f, 0.35f, 0.25f, 0.35f }, 0.80f, 0.50f, 0 },
        { 3, "Idol en la luna", { Choir, Squash, mOff, Haze }, { 0.65f, 0.40f, 0, 0.45f }, 0.80f, 0.45f, 0.15f },
        { 3, "Botas plateadas", { Giant, Squash, Chop, Wide }, { 0.45f, 0.65f, 0.35f, 0.55f }, 0.85f, 0.55f, 0.10f },
        { 3, "Detrás del vidrio", { Gloss, bOff, Wobble, Smear }, { 0.70f, 0, 0.40f, 0.40f }, 0.80f, 0.45f, 0 },
        { 3, "Confeti", { Glass, Crush, Scatter, Wide }, { 0.60f, 0.25f, 0.35f, 0.60f }, 0.80f, 0.50f, 0.15f },
        // Roto
        { 4, "Mp3 de 2004", { bOff, Codec, mOff, aOff }, { 0, 0.85f, 0, 0 }, 0.90f, 0.40f, 0 },
        { 4, "Cable suelto", { bOff, Shred, Scatter, aOff }, { 0, 0.75f, 0.30f, 0 }, 0.90f, 0.40f, 0 },
        { 4, "Bocina de celular", { Tiny, Crush, bOff, aOff }, { 0.35f, 0.65f, 0, 0 }, 0.85f, 0.50f, 0.35f },
        { 4, "Disco rayado", { bOff, Tape, Stutter, aOff }, { 0, 0.55f, 0.85f, 0 }, 0.90f, 0.40f, -0.05f },
        { 4, "Consola quemada", { Wire, Crush, Stutter, Echo }, { 0.40f, 0.80f, 0.45f, 0.25f }, 0.90f, 0.40f, 0 },
        { 4, "Radio marciana", { Choir, Static, Tremor, Echo }, { 0.60f, 0.65f, 0.45f, 0.35f }, 0.90f, 0.35f, 0 },
        { 4, "Demolición", { Giant, Fuzz, Scatter, Wall }, { 0.60f, 0.95f, 0.60f, 0.40f }, 1.00f, 0.30f, 0 },
        { 4, "Archivo dañado", { Gloss, Codec, Stutter, Smear }, { 0.50f, 0.90f, 0.75f, 0.30f }, 0.95f, 0.35f, 0 },
        { 4, "Papel de lija", { bOff, Static, mOff, aOff }, { 0, 0.80f, 0, 0 }, 0.90f, 0.45f, 0.05f },
        { 4, "Doblado en ocho", { Super, Fold, Flutter, aOff }, { 0.40f, 0.85f, 0.35f, 0 }, 0.90f, 0.40f, 0 },
        { 4, "Micrófono al piso", { bOff, Clip, Dive, Haze }, { 0, 0.95f, 0.75f, 0.30f }, 0.95f, 0.35f, 0 },
        { 4, "Virus", { Tiny, Shred, Scatter, Grains }, { 0.60f, 0.65f, 0.70f, 0.50f }, 0.95f, 0.35f, 0 },
        // Raro
        { 5, "Gargantas de metal", { Choir, Fold, Flutter, Smear }, { 0.90f, 0.35f, 0.30f, 0.45f }, 0.90f, 0.35f, 0 },
        { 5, "Violines mutantes", { Bow, bOff, Flutter, Bloom }, { 1.00f, 0, 0.35f, 0.60f }, 0.90f, 0.10f, 0 },
        { 5, "Al revés del tiempo", { Ghost, bOff, Reverse, Bloom }, { 0.85f, 0, 0.60f, 0.60f }, 0.90f, 0.20f, 0 },
        { 5, "Enjambre", { Wire, Shred, Tremor, Grains }, { 0.70f, 0.40f, 0.60f, 0.70f }, 0.90f, 0.35f, 0 },
        { 5, "Gigante dormido", { Giant, Tape, Dive, Haze }, { 1.00f, 0.50f, 0.45f, 0.60f }, 0.90f, 0.35f, -0.20f },
        { 5, "Hadas con hambre", { Tiny, Fold, Scatter, Shimmer }, { 1.00f, 0.35f, 0.50f, 0.65f }, 0.90f, 0.30f, 0 },
        { 5, "Arena líquida", { Bow, Static, Wobble, Grains }, { 0.70f, 0.60f, 0.45f, 0.60f }, 0.90f, 0.20f, 0 },
        { 5, "Campanas de agua", { Glass, Fold, Dive, Haze }, { 0.90f, 0.30f, 0.45f, 0.70f }, 0.90f, 0.30f, -0.15f },
        { 5, "Teléfono del futuro", { Gloss, Fold, Tremor, Echo }, { 0.85f, 0.50f, 0.70f, 0.45f }, 0.90f, 0.35f, 0.10f },
        { 5, "Sirena química", { Choir, Crush, Wobble, Shimmer }, { 0.85f, 0.40f, 0.50f, 0.55f }, 0.90f, 0.30f, 0 },
        { 5, "Polvo de piano", { Ghost, Static, Scatter, Grains }, { 0.60f, 0.65f, 0.45f, 0.75f }, 0.90f, 0.30f, 0 },
        { 5, "Mutante total", { Gloss, Fuzz, Scatter, Wall }, { 1.00f, 0.80f, 0.80f, 0.60f }, 1.00f, 0.25f, 0 },
    };
    return l;
}
}
