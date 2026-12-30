#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

// Gravity Gate: compuerta sin latencia. No mira hacia adelante: cada muestra sale en el mismo instante en que entra.
// Abierta multiplica por 1 exacto, o sea que tu sonido pasa intacto.
namespace gga
{
struct Ajustes { float umbral = -40, ataque = 0.1f, espera = 20, suelta = 90, piso = -80; };   // dB, ms, ms, ms, dB. Umbral en -80: siempre abierta. Piso en -80: silencio total
class Motor
{
public:
    static constexpr int kHist = 512, kPaso = 128; struct Punto { std::atomic<float> entra { 0 }, sale { 0 }, abre { 0 }; }; std::array<Punto, kHist> hist {}; std::atomic<unsigned> cabeza { 0 }; std::atomic<bool> abierta { false };          // para la pantalla: un punto cada kPaso muestras a 48 kHz
    void prepara (double r) { sr = r; env = 0; g = piso(); fase = g; quieto = 0; abre = false; pico = picoS = 0; cuenta = 0; cada = std::max (16, (int) std::lround (kPaso * r / 48000)); }
    void ajusta (const Ajustes& a) { q = a; }
    void process (float* const* x, int canales, const float* const* llave, int canalesLlave, int n)      // llave: el sidechain, o nulo para usar el mismo sonido
    {
        const bool siempre = q.umbral <= -79.9f; const float T = std::pow (10.0f, q.umbral / 20), cierra = T * 0.60f, p = piso(), ke = std::exp (-1 / (0.010f * (float) sr)), sube = 1 / std::max (1.0f, q.ataque * 0.001f * (float) sr), baja = std::exp (-1 / (std::max (0.5f, q.suelta) * 0.001f * (float) sr * 0.32f)); const int aguanta = (int) (q.espera * 0.001f * (float) sr);
        for (int i = 0; i < n; ++i)
        {
            float v = 0, e = 0; for (int c = 0; c < canales; ++c) e = std::max (e, std::abs (x[c][i])); if (llave != nullptr) for (int c = 0; c < canalesLlave; ++c) v = std::max (v, std::abs (llave[c][i])); else v = e;
            env = v > env ? v : env * ke; if (env < 1e-12f) env = 0; if (siempre || env > T) { abre = true; quieto = 0; } else if (abre && env < cierra && ++quieto > aguanta) abre = false; else if (env >= cierra) quieto = 0;
            if (abre) { if (fase < 1) { fase = std::min (1.0f, std::max (fase, p) + sube); } } else if (fase > p) { fase = p + (fase - p) * baja; if (fase - p < 1e-4f) fase = p; }          // sube derecho en el tiempo de Attack; baja con cola natural
            g = fase; float s = 0; for (int c = 0; c < canales; ++c) { x[c][i] *= g; s = std::max (s, std::abs (x[c][i])); }
            pico = std::max (pico, e); picoS = std::max (picoS, s); if (++cuenta >= cada) { const unsigned h = cabeza.load (std::memory_order_relaxed); auto& z = hist[h % kHist]; z.entra.store (pico, std::memory_order_relaxed); z.sale.store (picoS, std::memory_order_relaxed); z.abre.store (g, std::memory_order_relaxed); cabeza.store (h + 1, std::memory_order_release); cuenta = 0; pico = picoS = 0; }
        }
        abierta.store (abre, std::memory_order_relaxed);
    }
    float ganancia() const { return g; }
private:
    float piso() const { return q.piso <= -79.9f ? 0.0f : std::pow (10.0f, q.piso / 20); }
    Ajustes q; double sr = 48000; float env = 0, g = 0, fase = 0, pico = 0, picoS = 0; bool abre = false; int quieto = 0, cuenta = 0, cada = kPaso;
};
}
