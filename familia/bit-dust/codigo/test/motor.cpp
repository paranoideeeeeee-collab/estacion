// g++ -std=c++17 -O2 test/motor.cpp && ./a.out
#include "../src/Motor.h"
#include <chrono>
#include <cstdio>
#include <vector>
using namespace bdt; using V = std::vector<float>; static int fallas = 0; static void ve (bool ok, const char* t, double v = 0) { std::printf ("%s %s (%.3f)\n", ok ? "OK    " : "FALLA ", t, v); fallas += ! ok; }
static constexpr double PI = 3.14159265358979;
static V tono (double sr, double f, double seg, double amp = 0.5) { V x ((size_t) (sr * seg)); for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (amp * std::sin (2 * PI * f * i / sr)); return x; }
static V corre (V x, double a, bool crush, double sr = 48000) { Motor m; m.ajusta (a, crush); m.prepare (sr); for (size_t i = 0; i < x.size(); i += 128) { float* p[2] = { &x[i], &x[i] }; m.process (p, 1, (int) std::min<size_t> (128, x.size() - i)); } return x; }
static double db (const V& x, double sr, double f) { double c = 0, s = 0; const size_t a = x.size() / 2, n = x.size() - a; for (size_t i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * PI * i / n); c += x[a + i] * w * std::cos (2 * PI * f * i / sr); s += x[a + i] * w * std::sin (2 * PI * f * i / sr); } return 20 * std::log10 (4 * std::sqrt (c * c + s * s) / n + 1e-9); }
static double rms (const V& x) { double e = 0; for (size_t i = x.size() / 2; i < x.size(); ++i) e += x[i] * x[i]; return std::sqrt (e / (x.size() / 2)); }
int main()
{
    const double SR = 48000; for (bool c : { false, true }) { const auto x = tono (SR, 440, 1), y = corre (x, 0, c); double d = 0; for (size_t i = 1; i < x.size(); ++i) d = std::max (d, (double) std::abs (y[i] - x[i - 1])); ve (d < 1e-7, c ? "Crush en cero no toca nada" : "Cut en cero no toca nada", d); }
    for (double a : { 0.25, 0.5, 0.75, 1.0 }) { const double f = Curva::corte (a); const double abajo = db (corre (tono (SR, f * 0.6, 1), a, false), SR, f * 0.6) + 6.02, arriba = db (corre (tono (SR, f * 1.6, 1), a, false), SR, f * 1.6) + 6.02; std::printf ("      Cut %.0f %%: corta en %.0f Hz\n", a * 100, f); ve (std::abs (abajo) < 0.5, "abajo del corte pasa", abajo); ve (arriba < -45, "arriba ya no hay nada (dB)", arriba); }
    for (double a : { 0.25, 0.5, 0.75, 1.0 }) { const double r = Curva::ritmo (a), f = 220; const auto y = corre (tono (SR, f, 1), a, true); std::printf ("      Crush %.0f %%: %.1f bits, %.0f Hz\n", a * 100, Curva::bits (a), r); ve (std::abs (20 * std::log10 (rms (y) / 0.35355)) < 1.6, "mismo volumen (dB)", 20 * std::log10 (rms (y) / 0.35355)); const double im = db (y, SR, r - f) + 6.02; ve (im > -40 && im < 0, "se oye el espejo del muestreo (dB)", im); }
    { const auto y = corre (tono (SR, 220, 1, 0.01), 0.8, true); ve (rms (y) > 0.003, "lo quedito no desaparece", rms (y) / 0.00707); const auto z = corre (V (48000, 0.0f), 1, true); ve (rms (z) == 0, "el silencio sigue en silencio"); }
    { const auto y = corre (tono (SR, 1000, 1), 0.02 + 0.3, true), z = corre (tono (96000, 1000, 1), 0.32, true, 96000); ve (std::abs (20 * std::log10 (rms (y) / rms (z))) < 0.4, "suena igual a 48 y a 96 kHz", 20 * std::log10 (rms (y) / rms (z))); }
    {   // girar la perilla y cambiar de modo sin clics
        for (int kase = 0; kase < 2; ++kase) { auto x = tono (SR, 200, 2); Motor m; m.ajusta (0.4, false); m.prepare (SR); for (size_t i = 0; i < x.size(); i += 64) { const double t = i / SR; if (kase == 0) m.ajusta (0.5 + 0.45 * std::sin (t * 9), false); else m.ajusta (0.05, std::fmod (t, 0.2) > 0.1); float* p[1] = { &x[i] }; m.process (p, 1, 64); } double d = 0; for (size_t i = 2; i < x.size(); ++i) d = std::max (d, (double) std::abs (x[i] - 2 * x[i - 1] + x[i - 2])); ve (d < 0.02, kase == 0 ? "girar la perilla no hace clics" : "cambiar de modo no hace clics", d); } }
    { unsigned q = 5; auto u = [&q] { q = q * 1664525u + 1013904223u; return (float) (q >> 8) / 16777216.0f; }; bool mal = false; float top = 0; for (double sr : { 22050.0, 44100.0, 96000.0, 192000.0 }) { Motor m; m.prepare (sr); for (int b = 0; b < 300; ++b) { m.ajusta (u(), u() > 0.5f); float l[512], r[512]; const int n = 1 + (int) (u() * 511); for (int i = 0; i < n; ++i) { l[i] = u() * 2 - 1; r[i] = u() > 0.99f ? NAN : u() * 2 - 1; } float* p[2] = { l, r }; m.process (p, 2, n); for (int i = 0; i < n; ++i) { mal = mal || ! std::isfinite (l[i]) || ! std::isfinite (r[i]); top = std::max (top, std::abs (l[i])); } } } ve (! mal && top < 3, "maltrato", top); }
    { auto x = tono (SR, 300, 10); const auto t = std::chrono::steady_clock::now(); corre (x, 0.5, false); std::printf ("      procesador: %.2f %% de un nucleo por canal\n", 10 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count()); }
    std::printf (fallas ? "HAY FALLAS %d\n" : "TODO BIEN %d\n", fallas); return fallas;
}
