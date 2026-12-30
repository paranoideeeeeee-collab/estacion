#pragma once
#include "Muestra.h"
#include <array>
#include <atomic>

// Toca la muestra en cualquier nota. Natural: suelta una vuelta de la onda tras otra al paso de la nota nueva, asi cambia el tono y no la voz; el
// sostenido pasea por el pedazo firme y nunca se acaba. Classic: acelera o frena la grabacion, como los samplers de antes.
namespace spl
{
struct Reverb                                                                      // ocho lineas cruzadas, oscuras y con un poquito de vaiven
{
    std::array<std::vector<float>, 8> l; std::array<int, 8> p {}; std::array<float, 8> lp {}, cae {}; float largo0 = -1; std::array<std::vector<float>, 4> ap; std::array<int, 4> q {}; float sr = 48000, g = 0.8f, lfo = 0, hp[2] {};
    void prepara (float s) { sr = s; static constexpr float ms[8] = { 41.3f, 47.9f, 55.1f, 61.7f, 68.9f, 74.3f, 83.1f, 91.7f }, am[4] = { 7.1f, 11.3f, 5.3f, 13.7f }; for (int i = 0; i < 8; ++i) { l[(size_t) i].assign ((size_t) (ms[i] * 0.001f * s) + 64, 0.0f); p[(size_t) i] = 0; } for (int i = 0; i < 4; ++i) { ap[(size_t) i].assign ((size_t) (am[i] * 0.001f * s), 0.0f); q[(size_t) i] = 0; } lp.fill (0); largo0 = -1; hp[0] = hp[1] = 0; lfo = 0; }
    void pasa (float& L, float& R, float largo)
    {
        float in[2] = { L, R }; for (int c = 0; c < 2; ++c) { hp[c] += 0.024f * (48000 / sr) * (in[c] - hp[c]); in[c] -= hp[c]; for (int k = 0; k < 2; ++k) { auto& b = ap[(size_t) (c * 2 + k)]; auto& i = q[(size_t) (c * 2 + k)]; const float d = b[(size_t) i], v = in[c] - 0.62f * d; b[(size_t) i] = v; in[c] = d + 0.62f * v; if (++i >= (int) b.size()) i = 0; } }
        if (std::abs (largo - largo0) > 0.01f) { largo0 = largo; for (int i = 0; i < 8; ++i) cae[(size_t) i] = std::pow (0.001f, (float) l[(size_t) i].size() / sr / largo); } lfo += 6.2831853f * 0.43f / sr; if (lfo > 6.2831853f) lfo -= 6.2831853f; std::array<float, 8> o; for (int i = 0; i < 8; ++i) { auto& b = l[(size_t) i]; const int n = (int) b.size(); const float m = 24 + 14 * std::sin (lfo + (float) i * 0.785f); const int e = (int) m; const float f = m - (float) e; const int a = (p[(size_t) i] + e) % n, c = (a + 1) % n; float x = b[(size_t) a] * (1 - f) + b[(size_t) c] * f; auto& z = lp[(size_t) i]; z += (0.42f * std::min (1.0f, 48000 / sr)) * (x - z); o[(size_t) i] = z * cae[(size_t) i]; }
        auto h = o; for (int s = 1; s < 8; s *= 2) for (int i = 0; i < 8; ++i) if (! (i & s)) { const float a = h[(size_t) i], b = h[(size_t) (i | s)]; h[(size_t) i] = a + b; h[(size_t) (i | s)] = a - b; } for (int i = 0; i < 8; ++i) { l[(size_t) i][(size_t) p[(size_t) i]] = h[(size_t) i] * 0.35355f + in[i & 1] * 0.5f + 1e-18f; if (++p[(size_t) i] >= (int) l[(size_t) i].size()) p[(size_t) i] = 0; }
        L = (o[0] - o[2] + o[4] - o[6]) * 0.6f; R = (o[1] - o[3] + o[5] - o[7]) * 0.6f;
    }
};
inline float aHz (float n) { return 440 * std::exp2 ((n - 69) / 12); }
struct Ajustes { bool natural = true, poly = true; float inicio = 0, ataque = 0.005f, suelta = 0.18f, desliza = 0, formante = 0, vibrato = 0.2f, espacio = 0.2f, doblez = 0, rueda = 0; int coro = 1, raiz = 60; };

class Motor
{
public:
    static constexpr int kVoces = 16, kSuenan = 12, kCoro = 5, kGranos = 32;
    std::array<std::atomic<float>, 128> brillo {}, lugar {};                          // para la pantalla: que tan fuerte va cada nota y por donde del sonido
    void prepara (double s) { sr = (float) s; rev.prepara (sr); calla(); } void calla() { for (auto& v : voces) v.viva = false; pila.fill (-1); nPila = 0; grupo.clear(); previo.clear(); ultima = -1; reloj = 0; cuando = -1000000; for (auto& b : brillo) b = 0; } void ajusta (const Ajustes& a) { aj = a; }
    void pon (const Muestra* m) { if (m != mu) { for (auto& v : voces) v.viva = false; mu = m; } } const Muestra* puesta() const { return mu; } bool suena() const { for (auto& v : voces) if (v.viva) return true; return false; }
    void apaga() { for (auto& v : voces) v.viva = false; nPila = 0; for (auto& b : brillo) b = 0; }
    Motor() { grupo.reserve (64); previo.reserve (64); }

    void toca (int n, float vel)
    {
        if (mu == nullptr || n < 0 || n > 127) return; if (reloj - cuando > (long long) (sr * 0.04f)) { previo.swap (grupo); grupo.clear(); } cuando = reloj; if (grupo.size() < 60) grupo.push_back (n); const auto& de = previo.empty() ? grupo : previo; int cerca = n; if (aj.poly) { int d = 999; for (int q : de) if (std::abs (q - n) < d) { d = std::abs (q - n); cerca = q; } } else if (ultima >= 0) cerca = ultima; ultima = n;
        if (! aj.poly) { quitaPila (n); if (nPila < 32) pila[(size_t) nPila++] = n; for (auto& v : voces) if (v.viva && v.abajo) { v.nota = n; v.meta = (float) n; v.pedida = true; return; } for (auto& v : voces) if (v.viva) v.mata = true; } else for (auto& v : voces) if (v.viva && v.nota == n) { v.abajo = false; v.mata = true; }
        int hay = 0; Voz *libre = nullptr, *vieja = nullptr, *floja = nullptr; for (auto& v : voces) { if (! v.viva) { if (libre == nullptr) libre = &v; continue; } if (! v.mata) { ++hay; const bool peor = vieja == nullptr || (v.abajo != vieja->abajo ? ! v.abajo : v.orden < vieja->orden); if (peor) vieja = &v; } if (floja == nullptr || v.env < floja->env) floja = &v; } if (hay >= kSuenan && vieja != nullptr) vieja->mata = true; auto& v = libre != nullptr ? *libre : *floja;
        v.viva = v.abajo = true; v.mata = v.pedida = false; v.nota = n; v.meta = (float) n; v.tono = aj.desliza > 0.001f ? (float) cerca : (float) n; v.env = 0; v.vel = 0.42f + 0.58f * vel; v.orden = ++cuenta; v.edad = 0; static constexpr float ce[kCoro] = { 0, -9, 8, -15, 13 }, pa[kCoro] = { 0, -0.75f, 0.75f, -0.42f, 0.42f }, fo[kCoro] = { 1, 0.955f, 1.045f, 0.975f, 1.025f }, re[kCoro] = { 0, 0.013f, 0.019f, 0.027f, 0.008f };
        for (int c = 0; c < kCoro; ++c) { auto& q = v.hilos[(size_t) c]; q.semilla = (uint32_t) (cuenta * 7919 + c * 104729 + 12345); q.cents = ce[c]; q.izq = std::cos ((pa[c] + 1) * 0.7853982f) * 1.4142136f; q.der = std::sin ((pa[c] + 1) * 0.7853982f) * 1.4142136f; q.forma = fo[c]; q.k = aj.inicio * 0.97 * (mu->afinado ? mu->a1 : (int) mu->marcas.size() - 1); q.pos = mu->marcas[(size_t) q.k].pos; q.k = (double) (int) q.k; q.paso = 1; q.fase = c == 0 ? 0.0f : azar (q) * 6.28f; q.lento = 0; q.g = c == 0 || c < aj.coro ? 1.0f : 0.0f; q.espera = re[c] * sr; q.sigue = q.espera; q.primero = true; q.fin = false; for (auto& gr : q.granos) gr.vivo = false; }
    }
    void suelta (int n) { if (! aj.poly) { quitaPila (n); if (nPila > 0) { const int q = pila[(size_t) nPila - 1]; for (auto& v : voces) if (v.viva && v.abajo && v.nota == n) { v.nota = q; v.meta = (float) q; ultima = q; } return; } } for (auto& v : voces) if (v.viva && v.nota == n) v.abajo = false; }
    void sueltaTodo() { nPila = 0; for (auto& v : voces) v.abajo = false; }

    void corre (float* L, float* R, int n) { while (n > 0) { const int m = std::min (n, 64); pedazo (L, R, m); L += m; R += m; n -= m; } }
private:
    struct Grano { bool vivo = false; double pos = 0, t = 0, paso = 1; float L = 1, g = 1; };
    struct Hilo { double k = 0, pos = 0, sigue = 0, espera = 0; float cents = 0, izq = 1, der = 1, forma = 1, fase = 0, lento = 0, g = 1; int paso = 1; bool primero = true, fin = false; uint32_t semilla = 1; std::array<Grano, kGranos> granos; };
    struct Voz { bool viva = false, abajo = false, mata = false, pedida = false; int nota = 0; float meta = 60, tono = 60, env = 0, vel = 1; long long orden = 0, edad = 0; std::array<Hilo, kCoro> hilos; };
    static float azar (Hilo& h) { h.semilla = h.semilla * 1664525u + 1013904223u; return (float) (h.semilla >> 8) / 16777216.0f; } static float campana (Hilo& h) { return (azar (h) + azar (h) + azar (h) + azar (h) - 2) * 1.73f; }
    void quitaPila (int n) { int j = 0; for (int i = 0; i < nPila; ++i) if (pila[(size_t) i] != n) pila[(size_t) j++] = pila[(size_t) i]; nPila = j; }
    float tabla (float semis) const { const float x = std::clamp (semis + 36, 0.0f, (float) Muestra::kTabla - 1.001f); const int i = (int) x; return mu->tabla[i] + (mu->tabla[i + 1] - mu->tabla[i]) * (x - (float) i); }

    void pedazo (float* L, float* R, int n)
    {
        std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); reloj += n; const bool hay = mu != nullptr; if (hay) for (auto& v : voces) if (v.viva) voz (v, L, R, n); for (int k = 0; k < 128; ++k) if (const float b = brillo[(size_t) k].load (std::memory_order_relaxed); b > 0) brillo[(size_t) k].store (0, std::memory_order_relaxed); if (hay) for (auto& v : voces) if (v.viva) { auto& b = brillo[(size_t) v.nota]; if (v.env >= b.load (std::memory_order_relaxed)) { b.store (std::max (0.004f, v.env), std::memory_order_relaxed); lugar[(size_t) v.nota].store ((float) (v.hilos[0].pos / std::max (1, mu->s.n())), std::memory_order_relaxed); } }
        const float k = 1 - std::exp (-(float) n / (0.02f * sr)); esp += (aj.espacio - esp) * k; const float w = esp * esp * 0.55f + esp * 0.45f; float pico = 0; for (int i = 0; i < n; ++i) pico = std::max (pico, std::abs (L[i]) + std::abs (R[i])); if (pico > 1e-6f && w > 0.0005f) cola = (int) (sr * 7); if (cola > 0) { cola -= n; const float largo = 1.3f + 3.2f * esp; for (int i = 0; i < n; ++i) { float a = L[i] * w, b = R[i] * w; rev.pasa (a, b, largo); L[i] += a; R[i] += b; } }
        auto tope = [] (float x) { const float a = std::abs (x); if (a < 0.7f) return x; const float y = 0.7f + 0.29f * std::tanh ((a - 0.7f) / 0.29f); return x < 0 ? -y : y; }; for (int i = 0; i < n; ++i) { L[i] = tope (L[i]); R[i] = tope (R[i]); }
    }
    void voz (Voz& v, float* L, float* R, int n)
    {
        const bool nat = aj.natural && mu->afinado; const float dt = (float) n / sr; if (aj.desliza > 0.001f) v.tono += (v.meta - v.tono) * (1 - std::exp (-dt / (aj.desliza * 0.38f))); else v.tono += (v.meta - v.tono) * (1 - std::exp (-dt / 0.004f)); v.edad += n; const float seg = (float) v.edad / sr, hondo = (aj.vibrato * 0.62f + aj.rueda * 0.6f) * std::clamp ((seg - 0.3f) / 0.5f, aj.rueda * 0.5f, 1.0f);
        std::array<float, 64> a {}, b {}; bool quedan = false; const float corr = (float) (mu->nota - aj.raiz); const int nc = std::clamp (aj.coro, 1, kCoro); const float gc = std::pow ((float) nc, -0.42f);
        for (int c = 0; c < kCoro; ++c)
        {
            auto& h = v.hilos[(size_t) c]; const float meta = c < nc ? 1.0f : 0.0f; if (meta == 0 && h.g < 0.001f) continue; const float g0 = h.g; h.g += (meta - h.g) * (1 - std::exp (-dt / 0.03f)); h.fase += dt * 6.2831853f * (5.1f + 0.13f * (float) c); if (h.fase > 6.2831853f) h.fase -= 6.2831853f; const float nota = v.tono + aj.doblez + corr + h.cents * 0.01f + hondo * std::sin (h.fase); std::array<float, 64> x {}, y {}; if (nat) natural (h, v, nota, x.data(), y.data(), n); else clasico (h, nota, x.data(), y.data(), n);
            if (! h.fin) quedan = true; for (int i = 0; i < n; ++i) { const float g = (g0 + (h.g - g0) * (float) i / (float) n) * gc; a[(size_t) i] += x[(size_t) i] * h.izq * g; b[(size_t) i] += y[(size_t) i] * h.der * g; }
        }
        const float sube = 1 / (std::max (0.002f, aj.ataque) * sr), baja = std::exp (-6.0f / ((v.mata ? 0.008f : std::max (0.008f, aj.suelta)) * sr)), G = mu->nivel * v.vel * 0.72f; const bool cae = v.mata || ! v.abajo; for (int i = 0; i < n; ++i) { if (cae) v.env *= baja; else v.env = std::min (1.0f, v.env + sube); const float e = cae ? v.env : v.env * (2 - v.env), g = e * G; L[i] += a[(size_t) i] * g; R[i] += b[(size_t) i] * g; }
        if ((cae && v.env < 0.0006f) || ! quedan) v.viva = false;
    }
    void natural (Hilo& h, Voz&, float nota, float* x, float* y, int n)
    {
        const double rs = mu->s.sr / sr; const auto& M = mu->marcas; const float semis = nota - (float) (69 + 12 * std::log2 (mu->raiz / 440)), f = std::clamp (aHz (nota), 16.0f, std::min (4500.0f, sr * 0.2f)), forma = std::clamp (h.forma * std::exp2 ((aj.formante + semis * mu->arrastra) / 12), 0.25f, 6.0f), tb = tabla (semis); const double mas = mu->masLargo / rs / forma + 1; const double firme = (M[(size_t) mu->a1].pos - M[(size_t) mu->a0].pos) / mu->s.sr, vel = std::clamp (0.35 + firme * 0.5, 0.55, 1.0);
        while (h.sigue - mas < n)
        {
            const int k = std::clamp ((int) std::lround (h.k), 0, (int) M.size() - 1); const auto& m = M[(size_t) k]; double P = m.largo / rs; if (m.voz) { h.lento += (campana (h) * 0.35f - h.lento) * 0.02f; P = sr / (f * std::exp2 ((h.lento * 0.35f + m.desvio) / 12)) * (1 + campana (h) * 0.0022f); } const float Lo = (float) std::min (m.largo / rs / forma, m.voz ? 6 * P : 1e9);
            if (h.primero) { h.sigue += Lo * 0.5f; h.primero = false; } for (auto& g : h.granos) if (! g.vivo) { g.vivo = true; g.pos = m.pos; g.t = -h.sigue; g.paso = forma * rs; g.L = Lo; g.g = m.gana * (m.voz ? tb * std::exp2 (aj.formante / 24) : 1.0f); break; } h.pos = m.pos; h.sigue += P; const double av = m.voz ? P / (m.largo / rs) : 1.0; const int a0 = mu->a0, a1 = mu->a1; h.k += h.paso * av * (h.k < a0 + 6 ? 1.0 : vel); if (h.k > a1 - 1) { h.k = a1 - 1; h.paso = -1; } else if (h.k < a0 + 3 && h.paso < 0) { h.k = a0 + 3; h.paso = 1; } else if (h.k > a0 + 12 && h.k < a1 - 6 && firme < 1.5 && azar (h) < 0.006f) h.paso = -h.paso;
        }
        h.sigue -= n; const float* l = mu->ml[0].data(); const float* r = mu->s.doble ? mu->mr[0].data() : nullptr; const int N = mu->s.n(); static const std::vector<float> ven = [] { std::vector<float> v (1026); for (int i = 0; i < 1026; ++i) v[(size_t) i] = (float) (0.5 + 0.5 * std::cos (kPi * std::min (1.0, i / 1024.0))); return v; }();
        for (auto& g : h.granos) if (g.vivo) { const int i0 = std::max (0, (int) std::ceil (-g.L - g.t)), i1 = std::min (n, (int) std::ceil (g.L - g.t)); const float iL = 1024 / g.L; for (int i = i0; i < i1; ++i) { const double t = g.t + i; const float u = std::min (1024.0f, (float) std::abs (t) * iL); const int j = (int) u; const float w = (ven[(size_t) j] + (ven[(size_t) j + 1] - ven[(size_t) j]) * (u - (float) j)) * g.g; const double p = g.pos + t * g.paso; const float q = curva (l, N, p) * w; x[i] += q; y[i] += r != nullptr ? curva (r, N, p) * w : q; } g.t += n; if (g.t >= g.L) g.vivo = false; }
    }
    void clasico (Hilo& h, float nota, float* x, float* y, int n)
    {
        if (h.fin) return; const double paso = std::clamp (aHz (nota) / mu->raiz, 0.01, 40.0) * mu->s.sr / sr; const int nv = std::clamp ((int) std::ceil (std::log2 (paso) - 0.35), 0, Muestra::kNiveles - 1), N = mu->s.n(); const bool doble = mu->s.doble, da = mu->sostiene; const double A = mu->la, B = mu->lb, X = mu->cruce, V = B - A;
        for (int i = 0; i < n; ++i) { if (h.espera > 0) { h.espera -= 1; continue; } if (da) while (h.pos >= B) h.pos -= V; else if (h.pos >= N - 1) { h.fin = true; return; } float a = mu->en (nv, 0, h.pos), b = doble ? mu->en (nv, 1, h.pos) : a; if (da && h.pos > B - X) { const float w = (float) ((h.pos - (B - X)) / X), u = mu->afinado ? 1 - w : std::cos (w * 1.5707963f), z = mu->afinado ? w : std::sin (w * 1.5707963f), c = mu->en (nv, 0, h.pos - V), d = doble ? mu->en (nv, 1, h.pos - V) : c; a = a * u + c * z; b = b * u + d * z; } x[i] = a; y[i] = b; h.pos += paso; }
    }
    std::array<Voz, kVoces> voces; std::array<int, 32> pila {}; int nPila = 0; std::vector<int> grupo, previo; int ultima = -1; long long reloj = 0, cuando = 0, cuenta = 0; const Muestra* mu = nullptr; Reverb rev; Ajustes aj; float sr = 48000, esp = 0; int cola = 0;
};
}
