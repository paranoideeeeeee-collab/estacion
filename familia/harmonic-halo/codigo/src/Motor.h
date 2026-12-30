#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

// Harmonic Halo: el sonido excita un resonador por cada nota de la escala, en todas las octavas. A la izquierda pasa intacto; a la derecha solo quedan las notas.
namespace hho
{
constexpr int kEscalas = 17, kCustom = 15, kMidi = 16;                              // Custom: las que prendes tu. MIDI: las que tocas
struct Escala { const char* nombre; int notas; };                                   // bit 0 = la tonica
inline const std::array<Escala, kEscalas>& escalas()
{
    auto m = [] (std::initializer_list<int> l) { int b = 0; for (int n : l) b |= 1 << n; return b; };
    static const std::array<Escala, kEscalas> e { { { "Major", m ({ 0, 2, 4, 5, 7, 9, 11 }) }, { "Minor", m ({ 0, 2, 3, 5, 7, 8, 10 }) }, { "Harmonic", m ({ 0, 2, 3, 5, 7, 8, 11 }) }, { "Melodic", m ({ 0, 2, 3, 5, 7, 9, 11 }) }, { "Dorian", m ({ 0, 2, 3, 5, 7, 9, 10 }) }, { "Phrygian", m ({ 0, 1, 3, 5, 7, 8, 10 }) }, { "Maj penta", m ({ 0, 2, 4, 7, 9 }) }, { "Min penta", m ({ 0, 3, 5, 7, 10 }) }, { "Blues", m ({ 0, 3, 5, 6, 7, 10 }) }, { "Whole", m ({ 0, 2, 4, 6, 8, 10 }) }, { "Maj triad", m ({ 0, 4, 7 }) }, { "Min triad", m ({ 0, 3, 7 }) }, { "Seventh", m ({ 0, 3, 7, 10 }) }, { "Fifths", m ({ 0, 7 }) }, { "Octaves", m ({ 0 }) }, { "Custom", 0 }, { "MIDI", 0 } } }; return e;
}
inline int gira (int mascara, int tonica) { int o = 0; for (int i = 0; i < 12; ++i) if (mascara >> i & 1) o |= 1 << ((i + tonica) % 12); return o; }

struct Ajustes { float cantidad = 0, fino = 0, ring = 0.45f, lo = 20, hi = 20000; int notas = 0xfff; };   // notas: bit 0 = C

class Motor
{
public:
    static constexpr int kPrimera = 21, kN = 112; std::array<std::atomic<float>, 12> brillo {}; std::atomic<float> entra { 0 };
    static float segundos (float ring) { return 0.05f * std::pow (60.0f, ring); }

    void prepara (double r) { sr = r; for (auto& c : ch) c = {}; peso.fill (0); meta.fill (0); vaCant = q.cantidad; activa = q.cantidad > 0.0005f ? 1.0f : 0.0f; eSeco = eMojado = 0; gana = 1; ultF = ultR = -99; ultLo = ultHi = -1; ultN = -1; cambia(); peso = meta; }
    void ajusta (const Ajustes& a) { q = a; }
    void process (float* const* x, int canales, int n)
    {
        for (int i = 0; i < n; i += 32) { const int m = std::min (32, n - i); float* y[2] = { x[0] + i, x[canales > 1 ? 1 : 0] + i }; trozo (y, canales, m); }
    }
    float ganancia() const { return gana; }

private:
    struct Biq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; }; struct Mem { float z1 = 0, z2 = 0; }; static float pasa (const Biq& c, Mem& m, float x) { const float y = c.b0 * x + m.z1; m.z1 = c.b1 * x - c.a1 * y + m.z2; m.z2 = c.b2 * x - c.a2 * y; return y; }
    struct Canal { alignas (32) std::array<float, kN> ar {}, ai {}, br {}, bi {}; std::array<Mem, 12> f {}; float dc = 0, h1 = 0, h2 = 0; };
    Ajustes q; double sr = 48000; std::array<Canal, 2> ch; alignas (32) std::array<float, kN> cr {}, ci {}, dr {}, di {}, ga {}, gb {}, peso {}, meta {}; int usan = kN; float vaCant = 0, activa = 0, gana = 1, ultF = -99, ultR = -99, ultLo = -1, ultHi = -1; int ultN = -1; double eSeco = 0, eMojado = 0, eRapido = 0; Biq lpL, hpL, lpH, hpH; bool parte = false; std::array<float, 12> luz {};

    static Biq filtro (double f, double sr, bool alto) { const double w = std::tan (3.14159265358979 * std::min (f, sr * 0.45) / sr), k = 1.41421356, n = 1 / (1 + k * w + w * w); Biq b; if (alto) { b.b0 = (float) n; b.b1 = (float) (-2 * n); b.b2 = (float) n; } else { b.b0 = (float) (w * w * n); b.b1 = 2 * b.b0; b.b2 = b.b0; } b.a1 = (float) (2 * (w * w - 1) * n); b.a2 = (float) ((1 - k * w + w * w) * n); return b; }
    static float hz (int i, float fino) { return 440 * std::exp2 (((float) (kPrimera + i - 69) + fino / 100) / 12); }

    void cambia()                                                                   // solo cuando algo se movio
    {
        const bool tono = std::abs (q.fino - ultF) > 0.01f || std::abs (q.ring - ultR) > 0.0005f, rango = std::abs (q.lo - ultLo) > 0.01f || std::abs (q.hi - ultHi) > 0.1f, notas = q.notas != ultN; if (! tono && ! rango && ! notas) return; ultF = q.fino; ultR = q.ring; ultLo = q.lo; ultHi = q.hi; ultN = q.notas;
        if (tono) for (int i = 0; i < kN; ++i)
        {
            const float f = std::min (hz (i, q.fino), (float) sr * 0.46f), T = segundos (q.ring) * std::clamp (std::pow (f / 440, -0.6f), 0.14f, 2.6f), w = 6.2831853f * f / (float) sr, r2 = std::exp (-6.91f / (T * (float) sr)), r1 = std::exp (-6.91f * 1.8f / (T * (float) sr)); const auto k = (size_t) i;          // dos polos: uno rapido que limpia y uno que se queda sonando
            cr[k] = r1 * std::cos (w); ci[k] = r1 * std::sin (w); ga[k] = 1 - r1; dr[k] = r2 * std::cos (w); di[k] = r2 * std::sin (w); gb[k] = 1 - r2;
        }
        if (rango) { parte = q.lo > 21 || q.hi < 19500; lpL = filtro (q.lo, sr, false); hpL = filtro (q.lo, sr, true); lpH = filtro (q.hi, sr, false); hpH = filtro (q.hi, sr, true); }
        int cuantas = 0; for (int i = 0; i < 12; ++i) cuantas += q.notas >> i & 1; const float junta = 12.0f / (float) std::max (1, cuantas); usan = 0;
        for (int i = 0; i < kN; ++i)
        {
            const float f = hz (i, q.fino), B = gb[(size_t) i] * (float) sr / 6.2831853f, sitio = f * 0.0595f * junta, sube = std::pow (std::max (1.0f, sitio / (B * 1.4f)), 0.46f); const bool on = (q.notas >> ((kPrimera + i) % 12) & 1) && f < (float) sr * 0.42f && f < 13500; const float filo = std::clamp ((std::log2 (f / q.lo) + 0.04f) * 12, 0.0f, 1.0f) * std::clamp ((std::log2 (q.hi / f) + 0.04f) * 12, 0.0f, 1.0f);
            meta[(size_t) i] = on ? 2 * sube * filo * (f > 9000 ? 9000 / f : 1) : 0; if (f < (float) sr * 0.42f) usan = i + 1;
        }
        usan = (usan + 7) / 8 * 8;
    }
    void trozo (float** x, int canales, int n)
    {
        cambia(); const float dt = (float) n / (float) sr, sv = 1 - std::exp (-dt / 0.018f); for (int i = 0; i < usan; ++i) { const auto k = (size_t) i; peso[k] += (meta[k] - peso[k]) * sv; if (peso[k] < 1e-5f && meta[k] == 0) peso[k] = 0; }
        const float c0 = vaCant, quiere = q.cantidad; vaCant += (quiere - vaCant) * sv; if (std::abs (vaCant - quiere) < 1e-4f) vaCant = quiere; const float act0 = activa, actM = vaCant > 0.0005f ? 1.0f : 0.0f; activa = std::clamp (activa + std::clamp (actM - activa, -dt / 0.02f, dt / 0.02f), 0.0f, 1.0f); const float g0 = gana;
        const float oido = 1 - std::exp (-6.2831853f * 180 / (float) sr); double sSeco = 0, sMoj = 0; float mojado[2][32], seco[2][32], resto[2][32]; const float fuerza = (float) std::sqrt (eSeco), inv = 1 / (3 * fuerza + 1e-4f), pone = 3 * fuerza;
        for (int c = 0; c < canales; ++c)
        {
            auto& s = ch[(size_t) c]; for (int i = 0; i < n; ++i)
            {
                float m = x[c][i], fuera = 0; if (parte) { auto& f = s.f; const float lo = pasa (lpL, f[1], pasa (lpL, f[0], m)), arriba = pasa (hpL, f[3], pasa (hpL, f[2], m)); const float hi = pasa (hpH, f[5], pasa (hpH, f[4], arriba)), en = pasa (lpH, f[7], pasa (lpH, f[6], arriba)); const float lo2 = pasa (lpH, f[9], pasa (lpH, f[8], lo)) + pasa (hpH, f[11], pasa (hpH, f[10], lo)); fuera = lo2 + hi; m = en; }          // lo que queda fuera del rango no se toca
                seco[c][i] = m; resto[c][i] = fuera; s.h1 += oido * (m - s.h1); sSeco += (m - s.h1) * (m - s.h1); const float u = m * inv, a = std::abs (u); s.dc += 0.002f * (a - s.dc); const float e = m + pone * (0.16f * u / (1 + a) + 0.10f * (a - s.dc));          // un poco de armonicos, para que tambien prendan las notas que el sonido no traia
                float y = 0; auto* __restrict ar = s.ar.data(); auto* __restrict ai = s.ai.data(); auto* __restrict br = s.br.data(); auto* __restrict bi = s.bi.data(); const float *pr = cr.data(), *pi = ci.data(), *qr = dr.data(), *qi = di.data(), *g1 = ga.data(), *g2 = gb.data(), *w = peso.data(); const int U = usan;
                for (int k = 0; k < U; ++k) { const float r1 = ar[k] * pr[k] - ai[k] * pi[k] + g1[k] * e, i1 = ar[k] * pi[k] + ai[k] * pr[k], r2 = br[k] * qr[k] - bi[k] * qi[k] + g2[k] * r1, i2 = br[k] * qi[k] + bi[k] * qr[k] + g2[k] * i1; ar[k] = r1; ai[k] = i1; br[k] = r2; bi[k] = i2; y += w[k] * r2; }
                mojado[c][i] = y; s.h2 += oido * (y - s.h2); sMoj += (y - s.h2) * (y - s.h2);
            }
        }
        // mismo volumen con y sin efecto: compara lo que entra con lo que resuena, despacio, y se espera cuando hay silencio
        const double es = sSeco / (n * canales), em = sMoj / (n * canales), kl = 1 - std::exp (-dt / 0.35f), kr = 1 - std::exp (-dt / 0.03f); eRapido += (es - eRapido) * kr; if (eRapido > 1e-8 && eRapido > eSeco * 0.02) { const double kk = eSeco < es * 0.05 ? kr : kl; eSeco += (es - eSeco) * kk; eMojado += (em - eMojado) * kk; const float quiero = (float) std::clamp (0.9 * std::sqrt ((eSeco + 1e-10) / (eMojado + 1e-10)), 0.12, 5.6); gana += (quiero - gana) * (1 - std::exp (-dt / 0.06f)); }
        for (int c = 0; c < canales; ++c) for (int i = 0; i < n; ++i) { const float t = (float) (i + 1) / (float) n, a = c0 + (vaCant - c0) * t, ac = act0 + (activa - act0) * t, g = g0 + (gana - g0) * t; if (ac <= 0) continue; const float an = a * 1.5707963f, y = resto[c][i] + (seco[c][i] * std::cos (an) + mojado[c][i] * g * std::sin (an)) / (1 + 0.2f * std::sin (2 * an)); x[c][i] += ac * (techo (y) - x[c][i]); }
        { std::array<float, 12> e {}; for (int i = 0; i < usan; ++i) { const auto k = (size_t) i; if (peso[k] > 0) e[(size_t) ((kPrimera + i) % 12)] += peso[k] * peso[k] * (ch[0].br[k] * ch[0].br[k] + ch[0].bi[k] * ch[0].bi[k]); } for (size_t i = 0; i < 12; ++i) { const float v = std::sqrt (e[i]) * gana; luz[i] = v > luz[i] ? v : luz[i] + (v - luz[i]) * (1 - std::exp (-dt / 0.08f)); brillo[i].store (luz[i], std::memory_order_relaxed); } entra.store ((float) std::sqrt (eRapido), std::memory_order_relaxed); }
    }
    static float techo (float y) { const float z = std::abs (y); return z < 0.92f ? y : std::copysign (0.92f + 0.5f * std::tanh ((z - 0.92f) / 0.5f), y); }          // solo por si una nota se dispara
};
}
