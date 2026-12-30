#pragma once
#include "Motor.h"
namespace mmd
{
struct Preset { int grupo; const char* nombre; bool tempo; float hz; int ritmo; float hondo, forma, prisa, deriva, vol, filtro, tono, paneo, lejos; };
constexpr int kGrupos = 5; static const char* const grupos[kGrupos] = { "Voz", "Sinte", "Texturas", "Ritmo", "Locos" };
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> l = {
        //                                 tempo  hz    rit hondo forma prisa deriva vol   filt   tono pan   lejos
        { 0, "Se va y vuelve",             false, 0.25f, 3, 0.80f, 0.00f, 0, 0.15f, 0.30f, 0.20f, 0, 0.20f, 0.90f },
        { 0, "Fantasma en el pasillo",     false, 0.12f, 1, 0.90f, 0.00f, 0, 0.40f, 0.15f, 0.40f, 0.15f, 0.50f, 1.00f },
        { 0, "Vibrato de diva",            false, 5.60f, 12, 0.60f, 0.00f, 0, 0.20f, 0.12f, 0, 0.45f, 0, 0 },
        { 0, "Voz en ventilador",          false, 11.0f, 13, 0.80f, 0.15f, 0, 0.10f, 0.70f, 0.15f, 0, 0.25f, 0 },
        { 0, "Susurro que da vueltas",     false, 0.35f, 3, 0.85f, 0.00f, 0, 0.25f, 0.10f, 0.15f, 0, 1.00f, 0.55f },
        { 0, "Llamada perdida",            false, 2.40f, 8, 0.90f, 0.75f, 0, 0.30f, 0.60f, -0.45f, 0, 0, 0.30f },
        { 0, "Desmayo",                    false, 0.50f, 4, 0.85f, 0.45f, -0.60f, 0.10f, 0.50f, 0.35f, 1.50f, 0, 0.45f },
        { 0, "Se acelera el corazón",      false, 1.20f, 7, 0.85f, 0.35f, 0.70f, 0.05f, 0.75f, 0.15f, 0, 0, 0.20f },
        { 0, "Coro lejano",                true, 0.50f, 2, 0.75f, 0.00f, 0, 0, 0.20f, 0.10f, 0.08f, 0.40f, 0.85f },
        { 0, "Picadita",                   true, 4.00f, 12, 0.90f, 0.75f, 0, 0, 0.95f, 0, 0, 0.30f, 0 },

        { 1, "Trémolo suave",              false, 4.20f, 10, 0.60f, 0.00f, 0, 0.10f, 0.55f, 0, 0, 0.15f, 0 },
        { 1, "Filtro que respira",         false, 0.30f, 3, 0.80f, 0.10f, 0, 0.15f, 0, 0.70f, 0, 0.15f, 0 },
        { 1, "Wobble",                     true, 3.00f, 11, 0.95f, 0.30f, 0, 0, 0.20f, 0.85f, 0, 0, 0 },
        { 1, "Wobble que se dispara",      false, 1.60f, 8, 0.95f, 0.30f, 0.80f, 0, 0.20f, 0.85f, 0, 0.20f, 0 },
        { 1, "Cinta mareada",              false, 0.70f, 5, 0.70f, 0.00f, 0, 0.60f, 0.08f, 0.12f, 0.60f, 0.15f, 0.10f },
        { 1, "Órgano girando",             false, 6.40f, 12, 0.70f, 0.00f, 0, 0.10f, 0.35f, 0.12f, 0.20f, 0.70f, 0 },
        { 1, "Bombeo libre",               false, 1.95f, 7, 0.85f, 0.50f, 0, 0.05f, 0.80f, 0.15f, 0, 0, 0 },
        { 1, "Lead de los 80",             false, 5.20f, 12, 0.55f, 0.25f, 0, 0.10f, 0, 0.10f, 0.35f, 0.20f, 0 },
        { 1, "Acordes que saltan",         true, 2.00f, 9, 0.85f, 0.70f, 0, 0, 0.70f, 0.30f, 0, 0.50f, 0.10f },
        { 1, "Subida que no llega",        false, 0.60f, 4, 0.90f, 0.48f, 0.90f, 0, 0.45f, -0.45f, 0, 0.20f, 0.25f },

        { 2, "Marea",                      false, 0.08f, 0, 0.85f, 0.00f, 0, 0.50f, 0.45f, 0.45f, 0, 0.35f, 0.60f },
        { 2, "Niebla que pasa",            false, 0.15f, 1, 0.80f, 0.10f, 0, 0.70f, 0.20f, 0.65f, 0.10f, 0.60f, 0.70f },
        { 2, "Hojas",                      false, 7.50f, 12, 0.80f, 1.00f, 0, 0.80f, 0.60f, 0.25f, 0, 0.70f, 0.15f },
        { 2, "Agua adentro",               false, 1.30f, 6, 0.80f, 0.20f, 0, 0.90f, 0.15f, 0.75f, 0.30f, 0.40f, 0.20f },
        { 2, "Luz que falla",              false, 9.00f, 12, 0.85f, 1.00f, -0.40f, 0.70f, 0.85f, 0, 0, 0.15f, 0.20f },
        { 2, "Respiración",                false, 0.22f, 2, 0.80f, 0.05f, 0, 0.30f, 0.65f, 0.35f, 0, 0, 0.35f },
        { 2, "Órbita lenta",               true, 0.10f, 2, 0.90f, 0.00f, 0, 0, 0.10f, 0.15f, 0, 1.00f, 0.70f },
        { 2, "Radio entre estaciones",     false, 0.45f, 4, 0.85f, 0.90f, 0, 0.90f, 0.45f, -0.50f, 0.20f, 0.30f, 0.25f },
        { 2, "Vapor",                      false, 0.18f, 1, 0.75f, 0.00f, 0, 0.60f, 0.10f, -0.55f, 0.06f, 0.50f, 0.60f },

        { 3, "Compuerta",                  true, 4.00f, 12, 1.00f, 0.75f, 0, 0, 1.00f, 0, 0, 0, 0 },
        { 3, "Compuerta chueca",           false, 5.30f, 12, 0.95f, 0.78f, 0, 0.55f, 0.95f, 0, 0, 0.25f, 0 },
        { 3, "Pelota que cae",             false, 1.50f, 7, 0.95f, 0.50f, 1.00f, 0, 0.95f, 0, 0, 0.15f, 0 },
        { 3, "Pelota al revés",            false, 1.50f, 7, 0.95f, 0.50f, -1.00f, 0, 0.95f, 0, 0, 0.15f, 0 },
        { 3, "Bombeo a tempo",             true, 2.00f, 7, 0.90f, 0.50f, 0, 0, 0.85f, 0.20f, 0, 0, 0 },
        { 3, "Hats que bailan",            true, 4.00f, 9, 0.75f, 0.35f, 0, 0, 0.50f, -0.25f, 0, 0.75f, 0 },
        { 3, "Loop partido",               true, 2.00f, 10, 0.90f, 1.00f, 0, 0, 0.75f, 0.30f, 0, 0.60f, 0.10f },
        { 3, "Fill de cada compás",        true, 1.00f, 7, 0.90f, 0.75f, 0.75f, 0, 0.85f, 0, 0, 0.35f, 0 },
        { 3, "Tresillos",                  true, 3.00f, 11, 0.85f, 0.45f, 0, 0, 0.80f, 0.15f, 0, 0.20f, 0 },

        { 4, "Tornado",                    false, 0.80f, 4, 1.00f, 0.00f, 1.00f, 0.20f, 0.25f, 0.45f, 1.00f, 1.00f, 0.50f },
        { 4, "Se descompone",              false, 6.00f, 12, 0.95f, 0.90f, -0.90f, 0.60f, 0.60f, 0.30f, 3.00f, 0.50f, 0.20f },
        { 4, "Metal",                      false, 38.0f, 13, 0.90f, 0.00f, 0, 0, 0.85f, 0, 0, 0.30f, 0 },
        { 4, "Zumbido",                    false, 24.0f, 13, 0.90f, 0.40f, 0, 0.25f, 0.70f, 0.20f, 0.30f, 0.50f, 0 },
        { 4, "Sirena triste",              false, 0.55f, 4, 0.95f, 0.20f, 0, 0.10f, 0, 0.15f, 5.00f, 0.30f, 0.45f },
        { 4, "Octavas al azar",            false, 3.20f, 10, 1.00f, 1.00f, 0, 0.20f, 0.10f, 0.10f, 12.0f, 0.60f, 0.15f },
        { 4, "Robot con hipo",             false, 2.20f, 8, 1.00f, 0.78f, 0.55f, 0.40f, 0.60f, 0, 7.00f, 0, 0 },
        { 4, "Caída al pozo",              false, 0.30f, 3, 1.00f, 0.48f, 0, 0, 0.35f, 0.55f, 6.00f, 0, 0.90f },
        { 4, "Mareo",                      false, 0.40f, 3, 0.95f, 0.00f, 0, 1.00f, 0.10f, 0.20f, 1.20f, 0.90f, 0.40f },
        { 4, "Interferencia",              false, 14.0f, 13, 1.00f, 1.00f, 0, 1.00f, 0.90f, -0.35f, 0.50f, 0.80f, 0 },
    };
    return l;
}
}
