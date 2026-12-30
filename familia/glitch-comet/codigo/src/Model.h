// Que tiene cada efecto, y una escena completa: su patron, su ritmo y sus perillas. Sin JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace comet
{
enum Fx { Repeat, Shuffle, Reverse, Stretch, Tape, Ring, Crush, Drive, Gate, Ice, Crystal, Echo, kFx };
// lugares dentro de los valores de un efecto: 6 perillas propias, 2 opciones y lo comun a todos
enum Slot { K0, K1, K2, K3, K4, K5, Timing, Mode, Filter, Cut, Reso, Mix, Pan, Vol, Chance, kVals };
constexpr int kOwn = 6, kScenes = 8, kMaxSteps = 64, kBars = 16;
enum class Unit { none, time, percent, bipolar, semis, hz, ms, bits, db, count, choice, volume };

struct Knob { const char* id = ""; const char* name = ""; Unit unit = Unit::none; float lo = 0, hi = 1, def = 0, rlo = 0, rhi = 1; };   // rlo..rhi: hasta donde llega el azar (valores reales)
struct FxDef { const char* id; const char* name; const char* hint; bool timed; std::vector<const char*> modes; std::array<Knob, kOwn> k; };

inline const std::array<const char*, 4>& timingNames() { static const std::array<const char*, 4> n { "Recto", "Tresillo", "Puntillo", "Libre" }; return n; }
inline const std::array<const char*, 5>& filterNames() { static const std::array<const char*, 5> n { "Sin filtro", "Graves", "Agudos", "Medios", "Hueco" }; return n; }

// los tiempos van en potencias de dos de un compas: -4 es 1/16
inline const std::array<FxDef, kFx>& fxDefs()
{
    using U = Unit; static const std::array<FxDef, kFx> d { {
    { "repetir", "Repetir", "Atrapa un pedacito y lo repite", true, { "Normal", "Al revés", "Alterna" }, { { { "ini", "Inicio", U::time, -9, -1, -4, -5, -3 }, { "fin", "Final", U::time, -9, -1, -6, -8, -3 }, { "viaje", "Viaje", U::time, -6, 1, -2, -3, 0 }, { "caida", "Caída", U::percent, 0, 1, 0, 0, 0.7f }, { "tono", "Tono", U::semis, -24, 24, 0, -12, 24 }, { "vaiven", "Vaivén", U::percent, 0, 1, 0, 0, 0.8f } } } },
    { "barajar", "Barajar", "Corta lo que ya sonó y lo toca en otro orden", true, {}, { { { "min", "Mínimo", U::time, -7, -1, -4, -5, -3 }, { "max", "Máximo", U::time, -7, -1, -3, -4, -2 }, { "alcance", "Alcance", U::time, -4, 0, -1, -2, 0 }, { "baraja", "Barajar", U::percent, 0, 1, 0.8f, 0.6f, 1 }, { "insiste", "Insistir", U::percent, 0, 1, 0.3f, 0, 0.8f }, { "reversa", "Al revés", U::percent, 0, 1, 0.2f, 0, 0.6f } } } },
    { "reversa", "Reversa", "Lo que acaba de sonar, hacia atrás", true, { "Fresca", "Ida y vuelta", "Fija" }, { { { "tiempo", "Tiempo", U::time, -9, 0, -3, -5, -1 }, { "a", "Punto A", U::percent, 0, 1, 0, 0, 0.5f }, { "b", "Punto B", U::percent, 0, 1, 1, 0.6f, 1 }, { "tono", "Tono", U::semis, -12, 12, 0, 0, 0 } } } },
    { "estirar", "Estirar", "Estira o congela el sonido en granitos", false, {}, { { { "vel", "Velocidad", U::bipolar, -1, 1, 0.25f, -0.4f, 0.6f }, { "grano", "Grano", U::ms, 4, 250, 60, 8, 140 }, { "azar", "Azar", U::percent, 0, 1, 0.15f, 0, 0.6f }, { "suave", "Suavidad", U::percent, 0, 1, 0.5f, 0.15f, 0.9f }, { "tono", "Tono", U::semis, -24, 24, 0, -12, 12 }, { "sigue", "Seguir", U::bipolar, -1, 1, 0, -0.5f, 0.5f } } } },
    { "cinta", "Cinta", "Se frena y arranca como tornamesa", true, { "Frena", "Frena y sigue", "Arranca", "Arranca y frena" }, { { { "frena", "Frenar", U::time, -5, 1, -2, -3, -1 }, { "arranca", "Arrancar", U::time, -5, 1, -3, -4, -1 }, { "curva", "Curva", U::bipolar, -1, 1, 0, -0.6f, 0.6f }, { "fondo", "Fondo", U::percent, 0, 1, 0, 0, 0.3f } } } },
    { "anillo", "Anillo", "Lo vuelve campana, robot o moneda", false, { "Libre", "En tu escala" }, { { { "frec", "Frecuencia", U::hz, 1, 8000, 440, 60, 3500 }, { "fuerza", "Fuerza", U::percent, 0, 1, 1, 0.5f, 1 }, { "osc", "Oscilador", U::percent, 0, 1, 0, 0, 0.4f }, { "ancho", "Ancho", U::percent, 0, 1, 0.3f, 0, 1 }, { "sigue", "Seguir", U::bipolar, -1, 1, 0, -0.7f, 0.7f }, { "resp", "Respuesta", U::ms, 5, 500, 80, 10, 250 } } } },
    { "triturar", "Triturar", "Lo baja a calidad de consola vieja", false, { "Limpio", "Sucio" }, { { { "bits", "Bits", U::bits, 1, 16, 6, 2, 9 }, { "frec", "Frecuencia", U::hz, 200, 44100, 6000, 900, 14000 }, { "sigue", "Seguir", U::bipolar, -1, 1, 0, -0.7f, 0.7f }, { "resp", "Respuesta", U::ms, 5, 500, 80, 10, 250 } } } },
    { "romper", "Romper", "Distorsión, de cálida a sierra", false, { "Navaja", "Suave", "Doblar", "Octava" }, { { { "fuerza", "Fuerza", U::db, 0, 48, 18, 9, 36 }, { "tono", "Brillo", U::bipolar, -1, 1, 0, -0.5f, 0.5f }, { "sucio", "Sucio", U::percent, 0, 1, 0.8f, 0.6f, 0.9f }, { "limpio", "Limpio", U::percent, 0, 1, 0, 0, 0.4f } } } },
    { "cortar", "Cortar", "Abre y cierra el volumen con tu dibujo", true, {}, { { { "paso", "Paso", U::time, -7, -2, -4, -5, -3 }, { "suave", "Suavidad", U::percent, 0, 1, 0.1f, 0, 0.5f }, { "pasos", "Pasos", U::count, 2, 16, 8, 3, 16 }, { "largo", "Largo", U::percent, 0.1f, 1, 1, 0.4f, 1 } } } },
    { "hielo", "Hielo", "Congela, revuelve o quiebra el espectro", false, {}, { { { "derretir", "Congelar", U::percent, 0, 1, 0.8f, 0, 1 }, { "revolver", "Revolver", U::percent, 0, 1, 0, 0, 0.7f }, { "quebrar", "Quebrar", U::percent, 0, 1, 0, 0, 0.6f } } } },
    { "cristal", "Cristal", "Todo resuena en las notas de tu escala", false, {}, { { { "largo", "Largo", U::ms, 60, 4000, 900, 200, 2500 }, { "brillo", "Brillo", U::percent, 0, 1, 0.5f, 0.2f, 0.9f }, { "tono", "Tono", U::semis, -24, 24, 0, 0, 12 }, { "abierto", "Abierto", U::percent, 0, 1, 0.7f, 0.2f, 1 } } } },
    { "eco", "Eco", "Ecos a tempo que siguen al acabar el bloque", true, { "Normal", "Ping-pong" }, { { { "tiempo", "Tiempo", U::time, -7, 0, -3, -5, -2 }, { "inercia", "Inercia", U::percent, 0, 1, 0.2f, 0, 0.8f }, { "ancho", "Ancho", U::bipolar, -1, 1, 0, -0.4f, 0.4f }, { "entrada", "Entrada", U::percent, 0, 1, 0.9f, 0.7f, 1 }, { "repite", "Repetir", U::percent, 0, 1.1f, 0.5f, 0.2f, 0.85f }, { "regreso", "Regreso", U::percent, 0, 1, 0.7f, 0.45f, 0.85f } } } } } };
    return d;
}
inline const Knob& knobDef (int fx, int k)
{
    static const std::array<Knob, kVals> common = [] { std::array<Knob, kVals> c; c[Filter] = { "filtro", "Filtro", Unit::choice, 0, 4, 0, 0, 0 }; c[Cut] = { "corte", "Corte", Unit::hz, 30, 18000, 1200, 250, 7000 }; c[Reso] = { "reso", "Resonancia", Unit::percent, 0, 1, 0.2f, 0, 0.6f }; c[Mix] = { "mezcla", "Mezcla", Unit::percent, 0, 1, 1, 1, 1 }; c[Pan] = { "paneo", "Paneo", Unit::bipolar, -1, 1, 0, 0, 0 }; c[Vol] = { "vol", "Volumen", Unit::volume, 0, 2, 1, 1, 1 }; c[Chance] = { "azar%", "Suerte", Unit::percent, 0, 1, 1, 1, 1 }; return c; }();
    static const std::array<std::array<Knob, 2>, kFx> pick = [] { std::array<std::array<Knob, 2>, kFx> p; for (int f = 0; f < kFx; ++f) { const auto& d = fxDefs()[(size_t) f]; if (d.timed) p[(size_t) f][0] = { "ritmo", "Ritmo", Unit::choice, 0, 3, 0, 0, 0 }; if (! d.modes.empty()) p[(size_t) f][1] = { "modo", "Modo", Unit::choice, 0, (float) d.modes.size() - 1, 0, 0, 0 }; } return p; }();
    return k < kOwn ? fxDefs()[(size_t) fx].k[(size_t) k] : k < Filter ? pick[(size_t) fx][(size_t) (k - Timing)] : common[(size_t) k];
}
inline bool hasKnob (int fx, int k) { return knobDef (fx, k).unit != Unit::none; }

// de 0..1 a valor real, y de regreso
inline float real (const Knob& d, float n)
{
    n = std::clamp (n, 0.0f, 1.0f);
    switch (d.unit) { case Unit::hz: case Unit::ms: return d.lo * std::pow (d.hi / d.lo, n); case Unit::semis: case Unit::count: case Unit::choice: return std::round (d.lo + (d.hi - d.lo) * n); default: return d.lo + (d.hi - d.lo) * n; }
}
inline float norm (const Knob& d, float r) { r = std::clamp (r, d.lo, d.hi); if (d.hi <= d.lo) return 0; return d.unit == Unit::hz || d.unit == Unit::ms ? std::log (r / d.lo) / std::log (d.hi / d.lo) : (r - d.lo) / (d.hi - d.lo); }
inline double timeOf (float e, int timing) { return timing == 3 ? std::exp2 ((double) e) : std::exp2 (std::round ((double) e)) * (timing == 1 ? 2.0 / 3 : timing == 2 ? 1.5 : 1.0); }       // en compases de 4 tiempos

struct Scene
{
    std::array<std::array<std::atomic<float>, kVals>, kFx> v {}; std::array<std::array<std::atomic<uint8_t>, kMaxSteps>, kFx> pat {}; std::array<std::atomic<float>, kBars> bars {};      // pat: 0 nada, 1 empieza, 2 continua
    std::atomic<int> beats { 4 }, div { 4 }; std::atomic<float> swing { 0 }; std::atomic<uint32_t> seed { 1 }; std::atomic<bool> vary { false };
    Scene() { reset(); }
    void resetFx (int f) { for (int k = 0; k < kVals; ++k) { const auto& d = knobDef (f, k); v[(size_t) f][(size_t) k] = d.unit == Unit::none ? 0.0f : norm (d, d.def); } if (f == Gate) { static constexpr float b[] = { 1, 0, 1, 1, 0, 1, 0, 0.5f }; for (int i = 0; i < kBars; ++i) bars[(size_t) i] = b[i % 8]; } if (f == Echo) v[Echo][Timing] = norm (knobDef (Echo, Timing), 2); }
    void clearLane (int f) { for (auto& p : pat[(size_t) f]) p = 0; }
    void clearPattern() { for (int f = 0; f < kFx; ++f) clearLane (f); }
    void reset() { for (int f = 0; f < kFx; ++f) resetFx (f); clearPattern(); beats = 4; div = 4; swing = 0; seed = 1; vary = false; }
    void copyFx (const Scene& o, int f) { for (int k = 0; k < kVals; ++k) v[(size_t) f][(size_t) k] = o.v[(size_t) f][(size_t) k].load(); if (f == Gate) for (int i = 0; i < kBars; ++i) bars[(size_t) i] = o.bars[(size_t) i].load(); }
    void copyPattern (const Scene& o) { for (int f = 0; f < kFx; ++f) for (int k = 0; k < kMaxSteps; ++k) pat[(size_t) f][(size_t) k] = o.pat[(size_t) f][(size_t) k].load(); beats = o.beats.load(); div = o.div.load(); swing = o.swing.load(); seed = o.seed.load(); vary = o.vary.load(); }
    void copy (const Scene& o) { for (int f = 0; f < kFx; ++f) copyFx (o, f); copyPattern (o); }

    int steps() const { return std::clamp (beats.load() * div.load(), 1, kMaxSteps); }
    float get (int f, int k) const { return real (knobDef (f, k), v[(size_t) f][(size_t) k].load (std::memory_order_relaxed)); }
    void put (int f, int k, float r) { v[(size_t) f][(size_t) k] = norm (knobDef (f, k), r); }
    int cell (int f, int k) const { return k < 0 || k >= kMaxSteps ? 0 : pat[(size_t) f][(size_t) k].load (std::memory_order_relaxed); }
    int startOf (int f, int k) const { while (k > 0 && cell (f, k) == 2) --k; return k; }
    int lengthAt (int f, int k) const { int n = 1; while (k + n < steps() && cell (f, k + n) == 2) ++n; return n; }
    void erase (int f, int k) { if (! cell (f, k)) return; k = startOf (f, k); pat[(size_t) f][(size_t) k] = 0; for (++k; k < kMaxSteps && cell (f, k) == 2; ++k) pat[(size_t) f][(size_t) k] = 0; }
    void place (int f, int k, int len) { const int n = steps(); k = std::clamp (k, 0, n - 1); len = std::clamp (len, 1, n - k); if (cell (f, k + len) == 2 && k + len < kMaxSteps) pat[(size_t) f][(size_t) (k + len)] = 1; for (int i = 0; i < len; ++i) pat[(size_t) f][(size_t) (k + i)] = i ? 2 : 1; }
    int blocks() const { int c = 0; for (int f = 0; f < kFx; ++f) for (int k = 0; k < steps(); ++k) c += cell (f, k) == 1; return c; }
};

struct Program
{
    std::array<Scene, kScenes> scenes; std::array<std::atomic<int>, kFx> order; std::array<std::atomic<bool>, kFx> on; std::atomic<int> solo { -1 }, scene { 0 }, root { 5 }, scale { 0 }; std::atomic<float> mix { 1 }, volume { 0.7f };
    Program() { resetOrder(); for (auto& o : on) o = true; }
    void resetOrder() { for (int f = 0; f < kFx; ++f) order[(size_t) f] = f; }
    Scene& now() { return scenes[(size_t) std::clamp (scene.load(), 0, kScenes - 1)]; }
    bool heard (int f) const { const int s = solo; return s >= 0 ? s == f : on[(size_t) f].load(); }
};

inline uint32_t hash3 (uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 374761393u + b * 668265263u + c * 2246822519u + 77u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435761u; return h ^ (h >> 15); }
struct Rng { uint32_t s = 1; float u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) / 16777216.0f; } void seed (uint32_t x) { s = x | 1; u(); u(); } float in (float a, float b) { return a + (b - a) * u(); } int pick (int n) { return std::min (n - 1, (int) (u() * (float) n)); } bool chance (float p) { return u() < p; } };

//==== azar con buen gusto =====================================================
inline void randomFx (Scene& s, int f, Rng& r)
{
    for (int k = 0; k < kOwn; ++k) if (hasKnob (f, k)) { const auto& d = knobDef (f, k); s.v[(size_t) f][(size_t) k] = norm (d, real (d, norm (d, d.rlo) + (norm (d, d.rhi) - norm (d, d.rlo)) * r.u())); }
    if (hasKnob (f, Timing)) { const float q = r.u(); s.put (f, Timing, q < 0.68f ? 0.0f : q < 0.88f ? 1.0f : q < 0.97f ? 2.0f : 3.0f); }
    if (hasKnob (f, Mode)) s.put (f, Mode, (float) r.pick ((int) fxDefs()[(size_t) f].modes.size()));
    auto sweet = [&r] { static constexpr float t[] = { 0, 0, 0, 0, 12, 12, 7, 5, -12, 24, -5 }; return t[r.pick (11)]; };
    if (f == Repeat) s.put (f, K4, sweet()); if (f == Stretch) s.put (f, K4, sweet()); if (f == Reverse) s.put (f, K3, r.chance (0.2f) ? 12.0f : 0.0f); if (f == Crystal) s.put (f, K2, r.chance (0.4f) ? 12.0f : 0.0f);
    if (f == Repeat && r.chance (0.45f)) s.put (f, K3, 0); if (f == Repeat && r.chance (0.5f)) s.put (f, K5, 0);
    if (f == Shuffle && s.get (f, K0) > s.get (f, K1)) { const float a = s.v[(size_t) f][K0]; s.v[(size_t) f][K0] = s.v[(size_t) f][K1].load(); s.v[(size_t) f][K1] = a; }
    if (f == Ice) { const int m = r.pick (3); for (int k = 0; k < 3; ++k) s.put (f, k, k == m ? r.in (0.45f, 0.95f) : r.chance (0.3f) ? r.in (0.1f, 0.4f) : 0.0f); }
    if (f == Gate) { for (int i = 0; i < kBars; ++i) s.bars[(size_t) i] = r.chance (0.42f) ? 0.0f : r.chance (0.7f) ? 1.0f : r.in (0.3f, 0.8f); s.bars[0] = 1; }
    if (f == Ring) s.put (f, Mode, r.chance (0.7f) ? 1.0f : 0.0f);
    const bool filt = r.chance (0.28f) && f != Drive; s.put (f, Filter, filt ? (float) (1 + r.pick (3)) : 0.0f); s.put (f, Cut, std::exp (r.in (std::log (300.0f), std::log (6000.0f)))); s.put (f, Reso, r.in (0.05f, 0.55f)); s.put (f, Pan, 0); s.put (f, Vol, filt ? 1.3f : 1.0f); s.put (f, Chance, 1);
    s.put (f, Mix, f == Ring || f == Ice || f == Crystal || f == Crush ? r.in (0.55f, 1) : 1.0f);
}
inline void mutateFx (Scene& s, int f, Rng& r, float amount = 1)
{
    for (int k = 0; k < kOwn; ++k) if (hasKnob (f, k) && r.chance (0.6f)) { const auto& d = knobDef (f, k); auto& v = s.v[(size_t) f][(size_t) k]; if (d.unit == Unit::time) v = norm (d, real (d, v) + (r.chance (0.5f) ? 1.0f : -1.0f)); else if (d.unit == Unit::semis) { if (r.chance (0.35f)) v = norm (d, real (d, v) + (r.chance (0.5f) ? 7.0f : -5.0f)); } else v = std::clamp (v + (r.u() * 2 - 1) * 0.16f * amount, 0.0f, 1.0f); }
    if (f == Gate) for (auto& b : s.bars) if (r.chance (0.15f)) b = r.chance (0.5f) ? 0.0f : r.in (0.5f, 1);
    if (r.chance (0.12f) && hasKnob (f, Mode)) s.put (f, Mode, (float) r.pick ((int) fxDefs()[(size_t) f].modes.size()));
}
inline bool isTime (int f) { return f <= Tape; }
inline void randomPattern (Scene& s, const Program& p, Rng& r)
{
    std::vector<int> time, tint; for (int f = 0; f < kFx; ++f) if (p.on[(size_t) f]) (isTime (f) || f == Ice ? time : tint).push_back (f); auto some = [&r] (std::vector<int>& l, size_t n) { while (l.size() > n) l.erase (l.begin() + r.pick ((int) l.size())); }; some (time, (size_t) (3 + r.pick (3))); some (tint, (size_t) (2 + r.pick (3)));
    s.clearPattern(); s.seed = r.s; const int n = s.steps(), d = std::max (1, s.div.load()); const float busy = r.in (0.45f, 0.9f); int k = r.chance (0.3f) ? 0 : r.chance (0.6f) ? d / 2 : d;
    auto len = [&] (int left) { const int q[] = { 1, 1, std::max (1, d / 2), std::max (1, d / 2), std::max (1, d / 2), d, d + d / 2 }; return std::min (left, q[r.pick (7)]); };
    while (k < n)                                                                   // una linea principal que cambia de efecto, con aire entre golpe y golpe
    {
        if (! r.chance (busy)) { k += std::max (1, d / (r.chance (0.5f) ? 2 : 4)); continue; }
        const int L = len (n - k); auto& a = ! time.empty() && (tint.empty() || r.chance (0.68f)) ? time : tint; if (a.empty()) return; s.place (a[(size_t) r.pick ((int) a.size())], k, L);
        if (! tint.empty() && r.chance (0.35f)) { const int o = r.chance (0.6f) ? 0 : L / 2; s.place (tint[(size_t) r.pick ((int) tint.size())], k + o, L - o); } k += L;
    }
    if (! time.empty() && n > d && r.chance (0.8f)) { const int L = r.chance (0.65f) ? d : std::max (1, d / 2); s.place (time[(size_t) r.pick ((int) time.size())], n - L, L); }                // y algo grande para cerrar la vuelta
}
inline void mutatePattern (Scene& s, const Program& p, Rng& r)
{
    const int n = s.steps(); struct B { int f, k, l; }; std::vector<B> all; for (int f = 0; f < kFx; ++f) for (int k = 0; k < n; ++k) if (s.cell (f, k) == 1) all.push_back ({ f, k, s.lengthAt (f, k) });
    for (auto& b : all) if (r.chance (0.4f)) { s.erase (b.f, b.k); const float q = r.u(); if (q < 0.35f) b.k = std::clamp (b.k + (r.chance (0.5f) ? 1 : -1), 0, n - 1); else if (q < 0.65f) b.l = std::max (1, b.l + (r.chance (0.5f) ? 1 : -1)); else if (q < 0.85f) { int f = r.pick (kFx); for (int t = 0; t < 12 && ! p.on[(size_t) f]; ++t) f = r.pick (kFx); if (p.on[(size_t) f]) b.f = f; } s.place (b.f, b.k, b.l); }
    s.seed = r.s;
}
} // namespace comet
