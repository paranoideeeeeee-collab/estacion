#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

// Chip Pulsar: tres voces como las de una consola portatil vieja: dos de pulso y una de ruido. Cada tecla toca las que esten prendidas.
// El volumen baja a escaloncitos de 16 niveles y el barrido avanza 128 veces por segundo, como en el chip.
namespace pxp
{
constexpr int kCanales = 3, kNotas = 10; enum Canal { Pulso1, Pulso2, Ruido };
struct Canales { bool on = false; float ancho = 0.5f, ataque = 0.002f, suelta = 0.2f, barre = 0, tono = 0, fino = 0, desliza = 0, sale = 0.5f; };          // ancho: del pulso; en el ruido, que tan metalico. barre de -7 a 7; tono en semitonos; fino en centavos; desliza en segundos; sale en ganancia
constexpr float kSigue = 3.95f;                                                      // ruido: con la suelta hasta arriba suena mientras dejes la tecla
struct Ajustes { std::array<Canales, kCanales> c; float doblez = 0, vibra = 0; };
struct Suceso { int nota = 0; float fuerza = 0; int voces = 0; bool on = false; };   // para la pantalla

class Motor
{
public:
    std::array<Suceso, 64> sucesos {}; std::atomic<unsigned> cabeza { 0 }; std::atomic<int> vivas { 0 };
    void prepara (double r) { sr = r; for (auto& n : notas) n = {}; dc = dcy = 0; ultima = -1; turno = 0; lfo = 0; vib = q.vibra; dob = q.doblez; for (int c = 0; c < kCanales; ++c) sal[c] = q.c[(size_t) c].sale; }
    void ajusta (const Ajustes& a) { q = a; }
    void toca (int nota, float fuerza)
    {
        int v = -1; for (int i = 0; i < kNotas; ++i) if (notas[(size_t) i].nota == nota && notas[(size_t) i].viva) v = i; if (v < 0) for (int i = 0; i < kNotas; ++i) if (! notas[(size_t) i].viva) { v = i; break; }
        if (v < 0) { int peor = 0; for (int i = 0; i < kNotas; ++i) { const auto& a = notas[(size_t) i]; const auto& b = notas[(size_t) peor]; if (a.abajo < b.abajo || (a.abajo == b.abajo && a.turno < b.turno)) peor = i; } v = peor; }
        auto& n = notas[(size_t) v]; n.viva = n.abajo = true; n.nota = nota; n.fuerza = fuerza; n.turno = ++turno; for (int c = 0; c < kCanales; ++c) { auto& x = n.c[(size_t) c]; const auto& p = q.c[(size_t) c]; const float meta = (float) nota; x.alt = p.desliza > 0.001f && ultima >= 0 ? (float) ultima : meta; x.fase = Fase::sube; x.barrido = 0; x.pasoB = 0; x.fuera = false; if (x.vol < 0.001f) { x.env = 0; x.f = 0; } else x.env = std::min (x.env, 0.3f); if (c == Ruido && x.lfsr == 0) x.lfsr = 0x7fff; if (x.corto == 0) x.corto = 0x7f; } ultima = nota; avisa (nota, fuerza, true);
    }
    void suelta (int nota) { for (auto& n : notas) if (n.viva && n.abajo && n.nota == nota) { n.abajo = false; avisa (nota, n.fuerza, false); } }
    void sueltaTodo() { for (auto& n : notas) if (n.abajo) { n.abajo = false; avisa (n.nota, n.fuerza, false); } } void calla() { for (auto& n : notas) n = {}; }
    void corre (float* L, float* R, int n)
    {
        const float ks = co (8), kv = co (1.3f); int vivos = 0; for (int i = 0; i < n; ++i)
        {
            dob += (q.doblez - dob) * ks; vib += (q.vibra - vib) * ks; lfo += 5.6f / (float) sr; lfo -= std::floor (lfo); const float mueve = dob + vib * 0.55f * std::sin (6.2831853f * lfo); for (int c = 0; c < kCanales; ++c) sal[c] += ((q.c[(size_t) c].on ? q.c[(size_t) c].sale : 0.0f) - sal[c]) * ks;
            float s = 0; for (auto& nt : notas) if (nt.viva) { bool sigue = false; const float fz = 0.35f + 0.65f * nt.fuerza; for (int c = 0; c < kCanales; ++c) { auto& x = nt.c[(size_t) c]; s += voz (x, q.c[(size_t) c], c, nt, mueve, kv) * sal[c] * fz; sigue = sigue || x.fase != Fase::fin || x.vol > 0.0004f; } if (! sigue) { nt.viva = nt.abajo = false; } }
            const float y = s - dc + 0.9975f * dcy; dc = s; dcy = std::abs (y) < 1e-15f ? 0.0f : y; const float o = techo (y * 0.78f); L[i] = o; if (R != nullptr) R[i] = o;
        }
        for (auto& nt : notas) vivos += nt.viva; vivas.store (vivos, std::memory_order_relaxed);
    }
private:
    enum class Fase { sube, sostiene, baja, fin }; struct Oye { Fase fase = Fase::fin; float env = 0, vol = 0, alt = 60, barrido = 0, pasoB = 0; double f = 0; uint32_t lfsr = 0x7fff, corto = 0x7f; float largo = 1, met = 1; bool fuera = false; };
    struct Nota { bool viva = false, abajo = false; int nota = 60; float fuerza = 1; unsigned turno = 0; std::array<Oye, kCanales> c; };
    float voz (Oye& x, const Canales& p, int c, const Nota& nt, float mueve, float kv)
    {
        if (! p.on && x.vol < 0.0004f) { x.fase = Fase::fin; x.vol = 0; return 0; } const float r = (float) sr; const bool golpe = c == Ruido && p.suelta < kSigue;          // el ruido es un golpe: cae solo aunque no sueltes
        switch (x.fase) { case Fase::sube: x.env += 1 / (std::max (0.0005f, p.ataque) * r); if (x.env >= 1) { x.env = 1; x.fase = golpe || ! nt.abajo ? Fase::baja : Fase::sostiene; } else if (! nt.abajo && ! golpe) x.fase = Fase::baja; break; case Fase::sostiene: if (! nt.abajo || golpe) x.fase = Fase::baja; break; case Fase::baja: x.env -= 1 / (std::max (0.002f, p.suelta) * r); if (x.env <= 0) { x.env = 0; x.fase = Fase::fin; } break; default: break; }
        if (p.desliza > 0.001f) { const float d = (float) nt.nota - x.alt; x.alt += d * (1 - std::exp (-4.0f / (p.desliza * r))); if (std::abs (d) < 0.002f) x.alt = (float) nt.nota; } else x.alt = (float) nt.nota;
        if (p.barre != 0) { x.pasoB += 128 / r; if (x.pasoB >= 1) { x.pasoB -= 1; x.barrido += (p.barre > 0 ? 1.0f : -1.0f) * std::pow (std::abs (p.barre), 1.5f) * 8 / 128; } } else x.barrido = 0;
        const float alt = x.alt + p.tono + p.fino * 0.01f + mueve + x.barrido; if (alt < 9 || alt > 138) x.fuera = true; else x.fuera = false; const float meta = x.fuera ? 0.0f : std::ceil (x.env * 15 - 0.001f) / 15; x.vol += (meta - x.vol) * kv; if (x.vol < 0.0003f && meta == 0) { x.vol = 0; if (x.fase == Fase::fin) return 0; } const double hz = 440.0 * std::exp2 ((std::clamp (alt, 0.0f, 140.0f) - 69) / 12.0);
        if (c != Ruido)
        {
            const double d = std::min (0.45, hz / sr); x.f += d; if (x.f >= 1) x.f -= 1; const double w = std::clamp ((double) p.ancho, 0.03, 0.97); auto borde = [d] (double t) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0.0; }; double t2 = x.f - w; if (t2 < 0) t2 += 1; const double y = (x.f < w ? 1.0 : -1.0) + borde (x.f) - borde (t2) - (2 * w - 1); return (float) y * x.vol * 0.5f;
        }
        double quedan = std::min (64.0, hz * 64 / sr); float a = 0, b = 0; const double todo = quedan; while (quedan > 1e-9) { const double falta = 1 - x.f, u = std::min (quedan, falta); a += (float) u * x.largo; b += (float) u * x.met; x.f += u; quedan -= u; if (x.f >= 1 - 1e-9) { x.f = 0; const uint32_t e = (x.lfsr ^ (x.lfsr >> 1)) & 1; x.lfsr = (x.lfsr >> 1) | (e << 14); x.largo = x.lfsr & 1 ? 1.0f : -1.0f; const uint32_t g = (x.corto ^ (x.corto >> 1)) & 1; x.corto = (x.corto >> 1) | (g << 6); x.met = x.corto & 1 ? 1.0f : -1.0f; } }
        return ((a * (1 - p.ancho) + b * p.ancho) / (float) todo) * x.vol * 0.5f;
    }
    void avisa (int nota, float f, bool on) { int m = 0; for (int c = 0; c < kCanales; ++c) if (q.c[(size_t) c].on) m |= 1 << c; const unsigned h = cabeza.load (std::memory_order_relaxed); sucesos[h % 64] = { nota, f, m, on }; cabeza.store (h + 1, std::memory_order_release); }
    float co (float ms) const { return 1 - std::exp (-1000.0f / (ms * (float) sr)); } static float techo (float x) { const float a = std::abs (x); constexpr float u = 0.75f; if (a <= u) return x; const float y = u + (0.99f - u) * std::tanh ((a - u) / (0.99f - u)); return x < 0 ? -y : y; }
    Ajustes q; double sr = 48000; std::array<Nota, kNotas> notas; float dc = 0, dcy = 0, lfo = 0, vib = 0, dob = 0, sal[kCanales] {}; int ultima = -1; unsigned turno = 0;
};
}
