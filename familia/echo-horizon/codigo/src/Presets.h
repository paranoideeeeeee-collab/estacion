#pragma once
namespace eco
{
struct Preset { int grupo; const char* nombre; bool ron; float rmix, tam, cola, pre, rtono, rcal; bool don; float dmix; int nota; float rep, dtono, dcal, ancho, duck; };
static constexpr int kGrupos = 3; static const char* const grupos[kGrupos] = { "Reverb", "Delay", "Juntos" };
inline const std::vector<Preset>& presets()
{
    //      nombre                      mix    size   decay  pre  tone   warm            mix   nota  feed   tone   warm   width  duck
    static const std::vector<Preset> l {
    { 0, "Cuarto tibio",       true,  0.26f, 0.12f, 0.6f,   8, 0.50f, 0.55f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.15f },
    { 0, "Voz al frente",      true,  0.30f, 0.38f, 1.6f,  45, 0.62f, 0.30f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.45f },
    { 0, "Pop clásico",        true,  0.36f, 0.45f, 2.1f,  30, 0.72f, 0.25f,   false, 0.25f, 4, 0.35f, 0.45f, 0.50f, 0.4f, 0.35f },
    { 0, "Balada",             true,  0.42f, 0.66f, 3.2f,  55, 0.55f, 0.40f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.45f },
    { 0, "Bolero viejo",       true,  0.38f, 0.42f, 1.9f,  20, 0.26f, 0.85f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.20f },
    { 0, "Coros atrás",        true,  0.55f, 0.72f, 2.8f,  15, 0.48f, 0.45f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.10f },
    { 0, "Aire",               true,  0.30f, 0.56f, 2.4f,  60, 0.95f, 0.08f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.60f },
    { 0, "Salón grande",       true,  0.44f, 0.84f, 4.2f,  40, 0.58f, 0.30f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.30f },
    { 0, "Baño de azulejo",    true,  0.40f, 0.06f, 1.3f,   0, 0.88f, 0.10f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.00f },
    { 0, "Terciopelo",         true,  0.46f, 0.60f, 3.6f,  35, 0.18f, 1.00f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.35f },
    { 0, "Catedral",           true,  0.56f, 1.00f, 7.5f,  70, 0.52f, 0.25f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.20f },
    { 0, "Horizonte",          true,  0.72f, 0.92f, 10.f,  90, 0.44f, 0.55f,   false, 0.25f, 5, 0.35f, 0.45f, 0.50f, 0.4f, 0.55f },
    { 1, "Una y ya",           false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.30f, 5, 0.04f, 0.50f, 0.50f, 0.0f, 0.55f },
    { 1, "Cinta de siempre",   false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.32f, 5, 0.40f, 0.42f, 0.70f, 0.3f, 0.45f },
    { 1, "Pegadito",           false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.34f, 0, 0.12f, 0.55f, 0.65f, 0.0f, 0.00f },
    { 1, "De lado a lado",     false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.34f, 2, 0.46f, 0.50f, 0.45f, 1.0f, 0.45f },
    { 1, "Con puntillo",       false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.36f, 4, 0.48f, 0.56f, 0.40f, 0.7f, 0.50f },
    { 1, "Teléfono lejano",    false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.38f, 5, 0.50f, 0.12f, 0.90f, 0.5f, 0.55f },
    { 1, "Dub de azotea",      false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.46f, 6, 0.76f, 0.24f, 0.85f, 0.8f, 0.40f },
    { 1, "Contesta",           false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.44f, 7, 0.34f, 0.46f, 0.55f, 0.6f, 0.90f },
    { 1, "Galope",             false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.34f, 1, 0.55f, 0.60f, 0.40f, 0.9f, 0.30f },
    { 1, "Casete derretido",   false, 0.30f, 0.45f, 2.0f,  20, 0.55f, 0.35f,   true,  0.50f, 5, 0.66f, 0.30f, 1.00f, 0.5f, 0.25f },
    { 2, "Lista para cantar",  true,  0.28f, 0.42f, 1.8f,  35, 0.60f, 0.35f,   true,  0.16f, 5, 0.28f, 0.42f, 0.55f, 0.5f, 0.55f },
    { 2, "Estribillo",         true,  0.40f, 0.64f, 2.8f,  40, 0.70f, 0.30f,   true,  0.24f, 4, 0.40f, 0.52f, 0.45f, 0.9f, 0.60f },
    { 2, "Última palabra",     true,  0.34f, 0.55f, 2.6f,  30, 0.52f, 0.45f,   true,  0.38f, 5, 0.58f, 0.40f, 0.60f, 0.7f, 0.95f },
    { 2, "Neón rosa",          true,  0.42f, 0.62f, 2.9f,  25, 0.78f, 0.30f,   true,  0.26f, 4, 0.44f, 0.62f, 0.35f, 1.0f, 0.50f },
    { 2, "Madrugada",          true,  0.46f, 0.70f, 4.4f,  50, 0.34f, 0.75f,   true,  0.30f, 6, 0.46f, 0.28f, 0.80f, 0.6f, 0.45f },
    { 2, "Rap con espacio",    true,  0.20f, 0.18f, 0.8f,  12, 0.58f, 0.40f,   true,  0.18f, 2, 0.22f, 0.46f, 0.50f, 0.8f, 0.65f },
    { 2, "Corrido en cinta",   true,  0.30f, 0.30f, 1.3f,  18, 0.40f, 0.70f,   true,  0.22f, 3, 0.26f, 0.36f, 0.75f, 0.2f, 0.35f },
    { 2, "Guitarra soñada",    true,  0.50f, 0.78f, 5.0f,  30, 0.56f, 0.45f,   true,  0.32f, 4, 0.50f, 0.54f, 0.50f, 0.8f, 0.10f },
    { 2, "Pad infinito",       true,  0.68f, 0.96f, 11.f,  20, 0.46f, 0.55f,   true,  0.34f, 7, 0.68f, 0.36f, 0.65f, 1.0f, 0.00f },
    { 2, "Marea",              true,  0.62f, 0.88f, 8.0f,  60, 0.50f, 0.50f,   true,  0.40f, 6, 0.62f, 0.40f, 0.60f, 0.9f, 1.00f } };
    return l;
}
}
