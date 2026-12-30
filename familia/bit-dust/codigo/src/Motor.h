// Bit Dust: una sola perilla y dos maneras de romper el sonido. Sin JUCE.
//  Cut:   quita frecuencias de lo agudo hacia abajo, con un corte casi de pared ("bajo el agua")
//  Crush: baja la frecuencia de muestreo y los bits a la vez, como un sampler viejo
// En cero el audio pasa intacto en los dos.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

namespace bdt
{
struct Curva                                                                       // que hace la perilla en cada punto (0..1)
{
    static double corte (double a) { return 20000 * std::pow (0.0095, a); }          // 20 kHz -> 190 Hz
    static double ritmo (double a) { return 32000 * std::pow (0.031, std::pow (a, 0.92)); }          // 32 kHz -> 1 kHz
    static double bits (double a) { return 14 - 10.6 * std::pow (a, 0.82); }          // 14 -> 3.4
};

class Motor
{
public:
    static constexpr int kLatencia = 1;                                             // el escalon sin aliasing propio necesita ver una muestra adelante
    void prepare (double rate) { sr = rate; suave = 1 - std::exp (-1 / (0.018 * sr)); pasa = 1 - std::exp (-1 / (0.008 * sr)); a = destino; m = modo ? 1 : 0; cuenta = 0; for (auto& c : can) c = Canal(); fase = 0; cocina(); }
    void ajusta (double cantidad, bool crush) { destino = std::clamp (cantidad, 0.0, 1.0); modo = crush; }

    void process (float* const* ch, int canales, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            a += (destino - a) * suave; if (std::abs (destino - a) < 1e-6) a = destino; m += ((modo ? 1.0 : 0.0) - m) * pasa; if (m < 1e-5) m = 0; if (m > 1 - 1e-5) m = 1;
            if ((cuenta++ & 15) == 0) cocina();
            const bool nueva = (fase += paso) >= 1; double t = 0; if (nueva) { fase -= std::floor (fase); t = std::min (0.999999, fase / paso); }          // t: hace cuanto (en muestras) cayo el escalon
            for (int k = 0; k < canales; ++k)
            {
                auto& c = can[(size_t) k]; float in = ch[k][i]; if (! std::isfinite (in)) in = 0; const double x = std::clamp ((double) in, -8.0, 8.0), seco = c.x1; double cut = 0, cru = 0;
                if (m < 1) cut = filtra (c, seco);
                { double v = c.valor, antes = c.pend; if (nueva) { const double q = redondea (seco * t + x * (1 - t)), d = q - c.valor; antes += d * t * t * 0.5; v = q - d * (1 - t) * (1 - t) * 0.5; c.valor = q; } c.pend = v; cru = antes; }
                c.x1 = x; const double y = cut + (cru - cut) * m; ch[k][i] = (float) (seco + (y - seco) * mojado);
            }
        }
    }
    double ahora() const { return a; }

private:
    struct Canal { std::array<double, 12> z {}; double x1 = 0, valor = 0, pend = 0; };
    static constexpr double PI = 3.14159265358979;
    void cocina()
    {
        mojado = std::min (1.0, a / 0.02); g = std::tan (PI * std::min (Curva::corte (a), 0.455 * sr) / sr); static constexpr double Q[6] = { 0.50431, 0.54120, 0.63024, 0.82134, 1.30656, 3.83065 };
        for (size_t i = 0; i < 6; ++i) { k[i] = 1 / Q[i]; a1[i] = 1 / (1 + g * (g + k[i])); } paso = std::min (1.0, Curva::ritmo (a) / sr); nivel = std::exp2 (Curva::bits (a) - 1);
    }
    double filtra (Canal& c, double v) const                                        // Butterworth de 12 polos, estable aunque la perilla vuele
    {
        for (size_t i = 0; i < 6; ++i) { double &s1 = c.z[i * 2], &s2 = c.z[i * 2 + 1]; const double v3 = v - s2, v1 = a1[i] * (s1 + g * v3), v2 = s2 + g * v1; s1 = 2 * v1 - s1 + 1e-20; s2 = 2 * v2 - s2; v = v2; } return v;
    }
    double redondea (double v) const                                                // escalones mas finos en lo quedito, como los samplers de 8 y 12 bits: no se come las colas
    {
        static constexpr double mu = 40, ln = 3.713572066704308; const double y = std::log1p (mu * std::abs (v)) / ln, q = std::round (y * nivel) / nivel, o = std::expm1 (q * ln) / mu; return v < 0 ? -o : o;
    }
    double sr = 48000, destino = 0, a = 0, m = 0, suave = 0.001, pasa = 0.002, fase = 0, paso = 1, nivel = 8192, mojado = 0, g = 1; std::array<double, 6> k {}, a1 {}; std::array<Canal, 2> can {}; bool modo = true; unsigned cuenta = 0;
};
} // namespace bdt
