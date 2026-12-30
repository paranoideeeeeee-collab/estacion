// La pantalla: un mar de puntos. Lo que suena sale al frente y se aleja hasta el horizonte; entre mas wet, mas lejos llega.
#pragma once
#include "Ui.h"
#include <complex>

namespace eco
{
class Mar : public juce::Component
{
public:
    static constexpr int CW = 141, CH = 76, HZ = 25, NL = 26, NB = 56, FN = 4096; explicit Mar (EchoProcessor& p) : proc (p) { double z = 1; for (int n = 0; n < NL; ++n, z *= 1.135) { cerca[(size_t) n] = (float) (1 / z); alto[(size_t) n] = (float) (HZ + (CH - HZ - 3) / z); } for (auto& h : hist) h.fill (0); setOpaque (false); }
    void paint (juce::Graphics& g) override { lcdFrame (g, { 0, 0, (float) getWidth(), (float) (CH * 4 + 20) }); lcd.paint (g, { 10, 10 }); }
    void tick (double t)
    {
        const float dt = (float) juce::jlimit (0.0, 0.12, t - antes); antes = t; const bool vivo = juce::Time::getMillisecondCounter() - proc.ultimoBloque.load() < 500; if (vivo) oye(); else espectro.fill (0); const float k = std::exp (-dt * 9.9f); float fuerte = 0; for (int i = 0; i <= NB; ++i) { auto& l = nivel[(size_t) i]; l = std::max (espectro[(size_t) i], l * k); if (l < 0.004f) l = 0; fuerte = std::max (fuerte, l); } auto suave = [dt] (float& v, float m, float seg) { v += (m - v) * (1 - std::exp (-dt / seg)); if (std::abs (v - m) < 0.002f) v = m; }; const float mo = vivo ? std::min (1.0f, proc.motor.mojado.load() * 3.2f) : 0.0f; suave (mojado, mo, mo > mojado ? 0.06f : 0.3f); suave (flor, proc.si (FlorecerP) ? 1.0f : 0.0f, 0.16f); suave (mez, proc.si (SoloReverb) ? 1.0f : proc.dame (Mezcla), 0.05f); const int tp = proc.entero (TipoP);
        // con silencio y todo quieto no se redibuja
        carga += dt; const bool cambia = tp != tipo || mez != mezVista || th.light != claro; quieto = fuerte > 0 || flor > 0 || cambia ? 0 : quieto + dt; tipo = tp; mezVista = mez; claro = th.light; if (quieto > 3.5 && brisa.empty()) { if (++salta % 6 != 0) return; } while (carga >= 0.0667f) { carga -= 0.0667f; for (int n = NL - 1; n > 0; --n) hist[(size_t) n] = hist[(size_t) n - 1]; hist[0] = nivel; if (carga > 0.3f) carga = 0; } for (int i = 0; i <= NB; ++i) hist[0][(size_t) i] = std::max (hist[0][(size_t) i], nivel[(size_t) i]); dibuja ((float) t, dt); repaint (6, 6, getWidth() - 12, CH * 4 + 8);
    }
private:
    void oye()
    {
        const auto& m = proc.motor; const double sr = m.rate(); const int paso = sr > 70000 ? (sr > 130000 ? 4 : 2) : 1; const uint32_t w = m.donde.load(); for (int i = 0; i < FN; ++i) { const float v = m.vista[(size_t) ((w - (uint32_t) ((FN - i) * paso)) & (eco::Motor::kVista - 1))]; x[(size_t) i] = v * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / FN)); }
        for (size_t i = 1, j = 0; i < FN; ++i) { size_t b = FN >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (x[i], x[j]); } for (size_t len = 2; len <= FN; len <<= 1) { const auto r = std::polar (1.0f, -6.2831853f / (float) len); for (size_t i = 0; i < FN; i += len) { std::complex<float> k = 1; for (size_t j = 0; j < len / 2; ++j) { const auto u = x[i + j], v = x[i + j + len / 2] * k; x[i + j] = u + v; x[i + j + len / 2] = u - v; k *= r; } } }
        const double hz = sr / paso / FN; for (int i = 0; i <= NB; ++i) { const double f0 = 75 * std::pow (133.3, (double) i / (NB + 1)), f1 = std::max (f0 * std::pow (133.3, 1.0 / (NB + 1)), f0 + 24); float p = 0; for (int q = (int) std::ceil (f0 / hz); q < f1 / hz && q < FN / 2; ++q) p = std::max (p, std::norm (x[(size_t) q])); const float db = 10 * std::log10 (p / (1024.0f * 1024.0f) + 1e-12f) + 59 - 4 + 12 * (float) i / NB; espectro[(size_t) i] = std::pow (juce::jlimit (0.0f, 1.0f, db / 50), 1.3f); }
    }
    void dibuja (float t, float dt)
    {
        auto& L = lcd; L.clear(); const float cx = CW * 0.5f; const int nE = tipo == INFINITO ? 130 : 42; for (int i = 0; i < nE; ++i) { const float X = std::fmod (hash01 (i, 1) * CW + (tipo == INFINITO ? t * 1.4f * (0.4f + hash01 (i, 5)) : 0.0f), (float) CW), y = hash01 (i, 2) * (HZ - 4), z = (0.16f + 0.40f * hash01 (i, 3)) * (0.72f + 0.28f * std::sin (t * (1 + 2.5f * hash01 (i, 4)) + 9 * hash01 (i, 6))); L.grey ((int) X, (int) y, z); if (tipo == INFINITO && i % 8 == 0) for (auto q : { juce::Point<int> (1, 0), { -1, 0 }, { 0, 1 }, { 0, -1 } }) L.grey ((int) X + q.x, (int) y + q.y, z * 0.8f); }
        std::array<float, NL> llega; for (int n = 0; n < NL; ++n) llega[(size_t) n] = std::exp (-(float) n * 0.20f * (1 - std::min (1.0f, mez * 1.25f))) * (1 + 0.35f * flor);
        if (tipo == ESTADIO) for (int i = -6; i <= 6; ++i) { float e = 0; for (int n = 2; n < 5; ++n) for (int b = std::min (NB - 2, std::abs (i) * 7 + 3); b < std::min (NB - 1, std::abs (i) * 7 + 10); ++b) e = std::max (e, hist[(size_t) n][(size_t) b] * llega[(size_t) n]); const int H = (int) ((HZ - 1) * std::min (1.0f, e * 1.5f + 0.06f)); for (int y = 0; y < H; ++y) { const int w = (int) (1 + (float) y * 0.08f); for (int q = -w; q <= w; ++q) if (((y + q + i) & 1) == 0) L.grey (juce::roundToInt (cx + (float) i * 10.5f + (float) (i * y) * 0.12f + (float) q), HZ - 1 - y, 0.95f * std::pow (1 - (float) y / (float) (H + 1), 0.6f)); } }
        if (tipo == CASETE) for (int i = 0; i < 5; ++i) { const int y = (int) std::fmod (hash01 (i, 8) * HZ + t * (1.2f + (float) i * 0.5f), (float) (HZ - 1)); for (int q = i % 2; q < CW; q += 2) L.grey (q, y, 0.16f + 0.35f * mojado); }
        for (int q = 0; q < CW; q += 2) L.grey (q, HZ, 0.6f);
        for (int n = NL - 1; n >= 0; --n)
        {
            const float z = cerca[(size_t) n], am = 22 * std::pow (z, 0.75f), an = std::pow (z, 0.35f); const int base = juce::roundToInt (alto[(size_t) n]); for (int q = 0; q < CW; ++q)
            {
                const float w = std::abs ((float) q - cx + 0.5f) / cx / an; float v = 0; if (w <= 1) { const float b = std::min (w * (NB - 1), NB - 1.001f); const int i = (int) b; const float f = b - (float) i; const auto& h = hist[(size_t) n]; v = std::min (1.0f, (h[(size_t) i] * (1 - f) + h[(size_t) i + 1] * f) * llega[(size_t) n]) * (1 - w * w * w * w * w * w); }
                const int top = juce::jlimit (0, CH - 1, juce::roundToInt (alto[(size_t) n] - am * v)); for (int y = top; y <= std::min (CH - 1, base); ++y) { L.v (q, y) = 0; L.g (q, y) = 0; } if (v > 0.05f) L.ink (q, top, std::min (1.0f, (0.35f + 0.65f * std::sqrt (z)) * (0.30f + 0.9f * v) + 0.25f)); else if ((q + n) % 3 == 0) L.grey (q, top, 0.45f); for (int y = top + 1; y <= std::min (CH - 1, base); ++y) if (((q + y) & 1) == 0) L.grey (q, y, 0.62f * v);
            }
        }
        // la octava y florecer levantan brisa
        const float nace = (proc.dame (OctavaP) * mojado * 7 + flor * 9 * std::max (0.35f, mojado)) * (tipo == SUENO ? 1.8f : 0.7f) * std::min (1.0f, mez * 1.6f) * dt * 30; int nn = (int) nace + (rnd.nextFloat() < nace - std::floor (nace) ? 1 : 0); while (nn-- > 0 && brisa.size() < 420) { const float gx = (rnd.nextFloat() + rnd.nextFloat() + rnd.nextFloat() + rnd.nextFloat() - 2) * 1.73f; brisa.push_back ({ cx + gx * (20 + 16 * flor), HZ + rnd.nextFloat() * 11 - 1, (0.12f + 0.28f * rnd.nextFloat()) * (1 + 0.9f * flor), 1.4f + 2 * rnd.nextFloat(), 0.4f + 0.6f * rnd.nextFloat(), rnd.nextFloat() * 6 }); }
        for (auto& p : brisa) { p.y -= p.v * dt * 30; p.vida -= dt; p.x += 0.2f * std::sin (t * 2 + p.f) * dt * 30; const float a = std::min (1.0f, std::max (0.0f, p.vida)) * p.a; if (p.a > 0.72f) L.ink (juce::roundToInt (p.x), juce::roundToInt (p.y), a); else L.grey (juce::roundToInt (p.x), juce::roundToInt (p.y), a); } brisa.erase (std::remove_if (brisa.begin(), brisa.end(), [] (const Mota& p) { return p.vida <= 0 || p.y <= 0; }), brisa.end());
        if (tipo == CASETE) for (int y = 0; y < CH; ++y) { const int s = juce::roundToInt (1.5f * std::sin ((float) y * 0.33f + t * 3) * std::sin (t * 1.3f) + (hash01 ((int) (t * 10) + y, 9) > 0.985f ? 2.0f : 0.0f)); if (s == 0) continue; for (auto* f : { &L.V, &L.G }) { const auto a = f->begin() + y * CW; std::rotate (a, a + ((CW - s) % CW), a + CW); } }
    }
    struct Mota { float x, y, v, vida, a, f; }; EchoProcessor& proc; Lcd lcd { CW, CH, 4 }; std::array<float, NL> cerca {}, alto {}; std::array<std::array<float, NB + 1>, NL> hist; std::array<float, NB + 1> nivel {}, espectro {}; std::vector<std::complex<float>> x = std::vector<std::complex<float>> ((size_t) FN); std::vector<Mota> brisa; juce::Random rnd { 11 }; double antes = 0; float carga = 0, mojado = 0, flor = 0, mez = 0, mezVista = -1, quieto = 0; int tipo = -1, salta = 0; bool claro = true;
};
} // namespace eco
