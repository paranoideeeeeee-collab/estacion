#pragma once
#include "Acordes.h"
#include <atomic>
#include <cstdint>
#include <vector>

// El sonido: una onda cuadrada por lado, separadas unos cents, por un filtro con pico. Las notas nacen juntas y se abren (Bloom)
// o se resbalan desde el acorde anterior (Glide).
namespace csl
{
static constexpr float kPi2 = 6.28318530718f;
struct Filtro                                                                      // pasa bajos de dos polos con resonancia (TPT)
{
    float g = 0.1f, k = 1, banda[2] {}, a1 = 1, a2 = 0, a3 = 0, z1[2] {}, z2[2] {}; void ajusta (float f, float q, float sr) { g = std::tan (3.14159265f * std::min (f, sr * 0.45f) / sr); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    float pasa (float x, int c) { const float v3 = x - z2[c], v1 = a1 * z1[c] + a2 * v3, v2 = z2[c] + a2 * z1[c] + a3 * v3; z1[c] = 2 * v1 - z1[c]; z2[c] = 2 * v2 - z2[c]; banda[c] = k * v1; return v2; } void limpia() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
};
// Los ocho sonidos. onda: 0 cuadrada, 1 cuadrada con triangular, 2 sierra, 3 puras (los parciales de abajo)
struct Sonido { const char* nombre; int onda; float corte, q, cents, entra, sale, apaga, vaiven, vaivenHz, aire, voz, cola, sube; std::array<float, 6> par; std::array<int, 6> num; };
static constexpr int kSonidos = 8; static const Sonido kSon[kSonidos] = {
    { "Sunset",    0, 2700, 4.4f, 4.3f, 0.012f, 0.16f, 0,     0,  0,    0,     0, 1.00f, 1.00f, {}, {} },
    { "Dusk",      1, 2100, 1.9f, 8,    0.090f, 0.38f, 0,     4,  0.6f, 0,     0, 1.45f, 1.70f, {}, {} },
    { "Velvet",    0, 1150, 0.9f, 6,    0.045f, 0.24f, 0,     0,  0,    0,     0, 1.20f, 1.35f, {}, {} },
    { "Tape",      2, 1500, 0.8f, 7,    0.120f, 0.44f, 0,     13, 0.8f, 0.012f, 0, 1.45f, 2.45f, {}, {} },
    { "Breath",    2, 3200, 0.7f, 8,    0.140f, 0.46f, 0,     6,  4.6f, 0.030f, 1, 1.75f, 3.20f, {}, {} },
    { "Chapel",    3, 5000, 0.7f, 3,    0.030f, 0.20f, 0,     5,  5.4f, 0,     0, 1.75f, 1.45f, { 1, 0.55f, 0.32f, 0.22f, 0.10f, 0.06f }, { 1, 2, 3, 4, 6, 8 } },
    { "Glass",     3, 9000, 0.7f, 3,    0.010f, 0.70f, 0.42f, 0,  0,    0,     0, 1.90f, 2.30f, { 1, 0.10f, 0.20f, 0.05f, 0, 0 }, { 1, 3, 4, 7, 0, 0 } },
    { "Music box", 3, 7000, 0.7f, 2,    0.005f, 0.50f, 1.10f, 0,  0,    0,     0, 1.75f, 3.50f, { 1, 0.22f, 0.12f, 0.10f, 0, 0 }, { 1, 2, 3, 5, 0, 0 } } };
struct Seno { std::array<float, 1025> t {}; Seno() { for (int i = 0; i < 1025; ++i) t[(size_t) i] = std::sin (kPi2 * (float) i / 1024); } float operator() (double f) const { const auto x = (float) (f - std::floor (f)) * 1024; const int i = std::min (1023, (int) x); return t[(size_t) i] + (t[(size_t) i + 1] - t[(size_t) i]) * (x - (float) i); } };
struct Voz
{
    float hz = 261, meta = 60, metaHz = 261, fuerza = 0, env = 0, sube = 0.01f, baja = 0.001f, tau = 0; double fase[2] { 0, 0.37 }; std::array<float, 6> par {}, cae {}; float giro = 0; bool abajo = false, viva = false, pulsada = false; int id = -1; void pon (float m) { meta = m; metaHz = 440 * std::exp2 ((m - 69) / 12); }
    static float blep (double t, double dt) { if (t < dt) { const auto x = (float) (t / dt); return x + x - x * x - 1; } if (t > 1 - dt) { const auto x = (float) ((t - 1) / dt); return x * x + x + x + 1; } return 0; }
    static float cuadrada (double& f, double dt) { f += dt; if (f >= 1) f -= 1; double m = f + 0.5; if (m >= 1) m -= 1; return (f < 0.5 ? 1.0f : -1.0f) + blep (f, dt) - blep (m, dt); } static float sierra (double& f, double dt) { f += dt; if (f >= 1) f -= 1; return (float) (1 - 2 * f) + blep (f, dt); }
};
struct Reverb                                                                      // ocho lineas cruzadas, oscuras y con un poquito de vaiven
{
    std::array<std::vector<float>, 8> l; std::array<int, 8> p {}; std::array<float, 8> lp {}, cae {}; float largo0 = -1; std::array<std::vector<float>, 4> ap; std::array<int, 4> q {}; float sr = 48000, g = 0.8f, lfo = 0, hp[2] {};
    void prepara (float s) { sr = s; static constexpr float ms[8] = { 41.3f, 47.9f, 55.1f, 61.7f, 68.9f, 74.3f, 83.1f, 91.7f }, am[4] = { 7.1f, 11.3f, 5.3f, 13.7f }; for (int i = 0; i < 8; ++i) { l[(size_t) i].assign ((size_t) (ms[i] * 0.001f * s) + 64, 0.0f); p[(size_t) i] = 0; } for (int i = 0; i < 4; ++i) { ap[(size_t) i].assign ((size_t) (am[i] * 0.001f * s), 0.0f); q[(size_t) i] = 0; } lp.fill (0); largo0 = -1; hp[0] = hp[1] = 0; lfo = 0; }
    void pasa (float& L, float& R, float largo)
    {
        float in[2] = { L, R }; for (int c = 0; c < 2; ++c) { hp[c] += 0.024f * (48000 / sr) * (in[c] - hp[c]); in[c] -= hp[c]; for (int k = 0; k < 2; ++k) { auto& b = ap[(size_t) (c * 2 + k)]; auto& i = q[(size_t) (c * 2 + k)]; const float d = b[(size_t) i], v = in[c] - 0.62f * d; b[(size_t) i] = v; in[c] = d + 0.62f * v; if (++i >= (int) b.size()) i = 0; } }
        if (std::abs (largo - largo0) > 0.01f) { largo0 = largo; for (int i = 0; i < 8; ++i) cae[(size_t) i] = std::pow (0.001f, (float) l[(size_t) i].size() / sr / largo); } lfo += kPi2 * 0.43f / sr; if (lfo > kPi2) lfo -= kPi2; std::array<float, 8> o; for (int i = 0; i < 8; ++i) { auto& b = l[(size_t) i]; const int n = (int) b.size(); const float m = 24 + 14 * std::sin (lfo + (float) i * 0.785f); const int e = (int) m; const float f = m - (float) e; const int a = (p[(size_t) i] + e) % n, c = (a + 1) % n; float x = b[(size_t) a] * (1 - f) + b[(size_t) c] * f; auto& z = lp[(size_t) i]; z += (0.42f * std::min (1.0f, 48000 / sr)) * (x - z); o[(size_t) i] = z * cae[(size_t) i]; }
        auto h = o; for (int s = 1; s < 8; s *= 2) for (int i = 0; i < 8; ++i) if (! (i & s)) { const float a = h[(size_t) i], b = h[(size_t) (i | s)]; h[(size_t) i] = a + b; h[(size_t) (i | s)] = a - b; } for (int i = 0; i < 8; ++i) { l[(size_t) i][(size_t) p[(size_t) i]] = h[(size_t) i] * 0.35355f + in[i & 1] * 0.5f + 1e-18f; if (++p[(size_t) i] >= (int) l[(size_t) i].size()) p[(size_t) i] = 0; }
        L = (o[0] - o[2] + o[4] - o[6]) * 0.6f; R = (o[1] - o[3] + o[5] - o[7]) * 0.6f;
    }
};
inline float aHz (float n) { return 440 * std::exp2 ((n - 69) / 12); }
struct Ajustes { float desliza = 0.09f, tono = 2700, bajo = 0.4f, espacio = 0.3f, doblez = 0, vibra = 0; bool glide = false; int sonido = 0; };

class Motor
{
public:
    void prepara (double s) { sr = (float) s; rev.prepara (sr); calla(); gB = -1; listo = false; } void ajusta (const Ajustes& a) { aj = a; }
    void calla() { puesto = false; duck = 1;  for (auto& v : voces) v = {}; for (auto& v : mel) v = {}; bajo = {}; for (auto* f : { &fA, &fM, &fB, &fN, &vA[0], &vA[1], &vA[2], &vM[0], &vM[1], &vM[2] }) f->limpia(); rev.prepara (sr); }
    // suave: solo cambia lo que tiene que cambiar, sin volver a atacar (Glide, o transformar un acorde que ya suena)
    void acorde (const Notas& n, float fuerza, bool suave)
    {
        ult = n; ultF = fuerza; puesto = true;        float centro = 0; for (int i = 0; i < n.n; ++i) centro += (float) n.v[(size_t) i] / (float) n.n; centro -= 1; std::array<Voz*, 7> viejas {}; int k = 0; for (auto& v : voces) if (v.viva && v.abajo && k < 7) viejas[(size_t) k++] = &v; std::sort (viejas.begin(), viejas.begin() + k, [] (Voz* a, Voz* b) { return a->meta < b->meta; }); const float ta = std::max (0.0f, aj.desliza);
        if (suave && k > 0 && so->apaga > 0)                                       // los que se apagan solos se vuelven a picar, resbalando desde donde estaban
        {
            const float t2 = aj.glide ? ta : std::min (ta, 0.07f); std::array<float, 7> de {}; for (int i = 0; i < k; ++i) { de[(size_t) i] = viejas[(size_t) i]->hz; suelta (*viejas[(size_t) i], 0.03f); } for (int i = 0; i < n.n; ++i) if (auto* v = libre()) nace (*v, de[(size_t) std::min (i, k - 1)], (float) n.v[(size_t) i], fuerza, t2, so->entra);
        }
        else if (suave && k > 0)
        {
            const float t2 = aj.glide ? ta : std::min (ta, 0.07f); for (int i = 0; i < std::max (k, n.n); ++i) { if (i < k && i < n.n) { auto& v = *viejas[(size_t) i]; v.pon ((float) n.v[(size_t) i]); v.tau = t2; v.fuerza = fuerza; } else if (i < k) suelta (*viejas[(size_t) i], 0.06f); else if (auto* v = libre()) nace (*v, viejas[(size_t) (k - 1)]->hz, (float) n.v[(size_t) i], fuerza, t2, std::max (0.03f, so->entra)); }
        }
        else { for (int i = 0; i < k; ++i) suelta (*viejas[(size_t) i], 0.022f); for (int i = 0; i < n.n; ++i) if (auto* v = libre()) nace (*v, aHz (ta < 0.002f ? (float) n.v[(size_t) i] : centro), (float) n.v[(size_t) i], fuerza, ta, so->entra); }
        if (bajo.viva && bajo.abajo) { bajo.pon ((float) n.bajo); bajo.tau = suave || aj.glide ? ta : ta * 0.5f; bajo.fuerza = fuerza; if (! suave) bajo.env *= 0.6f; } else nace (bajo, aHz ((float) n.bajo), (float) n.bajo, fuerza, 0, 0.012f);
    }
    void sueltaAcorde() { puesto = false; for (auto& v : voces) if (v.abajo) suelta (v, so->sale); if (bajo.abajo) suelta (bajo, 0.10f); }
    void canta (int id, int nota, float fuerza) { Voz* v = nullptr; for (auto& m : mel) if (! m.viva) { v = &m; break; } if (v == nullptr) { v = &mel[0]; for (auto& m : mel) if (m.env < v->env) v = &m; } nace (*v, aHz (ultima > 0 && aj.desliza > 0.002f ? ultima : (float) nota), (float) nota, fuerza, std::min (aj.desliza, 0.045f), std::max (0.006f, so->entra * 0.35f)); v->id = id; ultima = (float) nota; } void yaNo (int id) { for (auto& m : mel) if (m.abajo && m.id == id) suelta (m, std::max (0.30f, so->sale)); }
    void pulsa (int nota, float f) { Voz* v = nullptr; for (auto& m : mel) if (! m.viva) { v = &m; break; } if (v == nullptr) { v = &mel[0]; for (auto& m : mel) if (! m.abajo && (v->abajo || m.env < v->env)) v = &m; } nace (*v, aHz ((float) nota), (float) nota, f, 0, 0.007f); v->pulsada = true; v->id = -2; }          // una cuerda del arpa: se toca y se va sola
    void corre (float* L, float* R, int n)
    {
        const float s = 1 - std::exp (-1 / (0.012f * sr)); for (int i = 0; i < n; ++i)
        {
            if (! listo) { cual = aj.sonido; so = &kSon[std::clamp (cual, 0, kSonidos - 1)]; tono = aj.tono; gB = aj.bajo; gE = aj.espacio; dob = aj.doblez; listo = true; cada = 0; } tono += (aj.tono - tono) * s; gB += (aj.bajo - gB) * s; gE += (aj.espacio - gE) * s; dob += (aj.doblez - dob) * s * 2; vib += (aj.vibra - vib) * s; lfo += kPi2 * 5.1f / sr; if (lfo > kPi2) lfo -= kPi2;
            if (cual != aj.sonido) { if ((duck -= 1 / (0.018f * sr)) <= 0) { cual = aj.sonido; so = &kSon[std::clamp (cual, 0, kSonidos - 1)]; for (auto& v : voces) v = {}; for (auto& v : mel) v = {}; duck = 0; cada = 0; if (puesto) { const auto u = ult; acorde (u, ultF, false); } } } else if (duck < 1) duck = std::min (1.0f, duck + 1 / (0.018f * sr));
            if (--cada < 0) { cada = 7; const float r = tono / 2700, fc = std::clamp (so->corte * r, 120.0f, 14000.0f), q = std::max (0.7f, so->q * std::clamp (std::pow (r, 0.35f), 0.35f, 1.0f)); fA.ajusta (fc, q, sr); fM.ajusta (std::min (14000.0f, fc * 1.25f), std::min (1.1f, q), sr); if (so->voz > 0) { static constexpr float fo[3] = { 640, 1080, 2500 }, fq[3] = { 2.4f, 3.6f, 5 }; for (int k = 0; k < 3; ++k) { vA[(size_t) k].ajusta (fo[k], fq[k], sr); vM[(size_t) k].ajusta (fo[k], fq[k], sr); } } if (so->aire > 0) fN.ajusta (1250, 0.7f, sr); fB.ajusta (std::min (950.0f, tono), 0.9f, sr); }
            const float se = dob + vib * 0.35f * std::sin (lfo), mueve = se == 0 ? 1.0f : std::exp2 (se / 12); float a[2] {}, m[2] {}, b[2] {}; for (auto& v : voces) if (v.viva) una (v, mueve, a); for (auto& v : mel) if (v.viva) una (v, mueve, m); if (bajo.viva) una (bajo, mueve, b, true); float sal[2], man[2]; const float vol = 0.070f * so->sube * duck, volM = 0.115f * (cual == 0 ? 1.0f : so->sube * 0.62f) * duck; float hay = 0; if (so->aire > 0) for (auto& v : voces) hay = std::max (hay, v.env * v.fuerza); for (int c = 0; c < 2; ++c) { float x = fA.pasa (a[c], c), y = fM.pasa (m[c], c); if (so->voz > 0) { float h = x * 0.34f, j = y * 0.24f; static constexpr float am[3] = { 1.0f, 0.62f, 0.12f }; for (int k = 0; k < 3; ++k) { vA[(size_t) k].pasa (x, c); vM[(size_t) k].pasa (y, c); h += vA[(size_t) k].banda[c] * am[k]; j += vM[(size_t) k].banda[c] * am[k]; } x = h; y = j; } if (hay > 0) { ruido = ruido * 1664525u + 1013904223u; fN.pasa ((float) (int32_t) ruido / 2147483648.0f, c); x += fN.banda[c] * hay * so->aire * 9; } x *= vol; y *= volM; const float z = fB.pasa (b[c], c) * 0.34f * gB; sal[c] = x + y + z; man[c] = (x + y * 1.35f) * gE * 1.15f * so->cola; }
            if (gE > 0.0005f || cola > 0) { cola = gE > 0.0005f ? (int) (sr * 6) : cola - 1; rev.pasa (man[0], man[1], 1.6f + 4.4f * gE * gE); sal[0] += man[0]; sal[1] += man[1]; } sal[0] *= 0.8f; sal[1] *= 0.8f; L[i] = tope (sal[0]); if (R != nullptr) R[i] = tope (sal[1]); else L[i] = tope ((sal[0] + sal[1]) * 0.5f);
        }
    }
    bool suena() const { for (auto& v : voces) if (v.abajo) return true; return false; }
private:
    static float tope (float x) { const float a = std::abs (x); return a < 0.6f ? x : std::copysign (0.6f + 0.38f * std::tanh ((a - 0.6f) / 0.38f), x); }
    void nace (Voz& v, float de, float a, float f, float tau, float at) { const double f0 = v.fase[0], f1 = v.fase[1]; v = {}; v.fase[0] = std::fmod (f0 + 0.291 + (double) a * 0.137, 1.0); v.fase[1] = std::fmod (f1 + 0.613 + (double) a * 0.071, 1.0); v.hz = de; v.pon (a); v.fuerza = 0.35f + 0.65f * f; v.tau = tau; v.sube = 1 - std::exp (-1 / (at * 0.45f * sr)); v.abajo = v.viva = true; v.giro = std::fmod (a * 1.7f, kPi2); if (so->onda == 3) for (size_t i = 0; i < 6; ++i) { v.par[i] = so->par[i]; v.cae[i] = so->apaga > 0 && so->num[i] > 0 ? std::exp (-so->apaga * (1 + 0.9f * std::pow ((float) (so->num[i] - 1), 0.8f)) / sr) : 1.0f; } } void suelta (Voz& v, float t) { v.abajo = false; v.baja = std::exp (-1 / (t * sr)); }
    Voz* libre() { Voz* w = nullptr; for (auto& v : voces) if (! v.viva) return &v; for (auto& v : voces) if (! v.abajo && (w == nullptr || v.env < w->env)) w = &v; return w; }
    void una (Voz& v, float mueve, float* o, bool grave = false)
    {
        // se desliza en frecuencia, no en semitonos: arranca rapido y llega suave, como el del video
        if (v.hz != v.metaHz) { const float d = v.metaHz - v.hz; if (v.tau < 0.001f || std::abs (d) < 0.01f) v.hz = v.metaHz; else v.hz += d * std::min (1.0f, 1 / (v.tau * sr)); } if (v.abajo) { v.env += (1 - v.env) * v.sube; if (v.pulsada && v.env > 0.95f) suelta (v, 0.55f); } else if ((v.env *= v.baja) < 0.0004f) { v.viva = false; return; }
        float hz = v.hz * mueve; const float g = v.env * v.fuerza; if (grave || so->onda == 0) { const float d = grave ? 0.00249f : so->cents * 0.000578f; o[0] += g * Voz::cuadrada (v.fase[0], (double) (hz * (1 - d) / sr)); o[1] += g * Voz::cuadrada (v.fase[1], (double) (hz * (1 + d) / sr)); return; }
        if (so->vaiven > 0) { v.giro += kPi2 * so->vaivenHz / sr; if (v.giro > kPi2) v.giro -= kPi2; hz *= 1 + so->vaiven * 0.000578f * seno (v.giro / kPi2); } for (int c = 0; c < 2; ++c)
        {
            auto& f = v.fase[c]; const double dt = (double) (hz * (1 + (c ? 1.0f : -1.0f) * so->cents * 0.000578f) / sr); if (so->onda == 1) { const float q = Voz::cuadrada (f, dt); o[c] += g * (q * 0.55f + (f < 0.5 ? (float) (4 * f - 1) : (float) (3 - 4 * f)) * 0.75f); } else if (so->onda == 2) o[c] += g * Voz::sierra (f, dt) * 0.9f;
            else { f += dt; if (f >= 64) f -= 64; float x = 0; for (size_t i = 0; i < 6; ++i) if (so->num[i] > 0 && dt * so->num[i] < 0.42) x += v.par[i] * seno (f * so->num[i]); o[c] += g * x; }
        } if (so->onda == 3 && so->apaga > 0) for (size_t i = 0; i < 6; ++i) v.par[i] *= v.cae[i];
    }
    std::array<Voz, 16> voces; std::array<Voz, 18> mel; Voz bajo; Filtro fA, fM, fB, fN; std::array<Filtro, 3> vA, vM; const Sonido* so = &kSon[0]; Seno seno; Notas ult; float ultF = 0.8f, duck = 1; bool puesto = false; int cual = 0; uint32_t ruido = 22222; Reverb rev; Ajustes aj; float sr = 48000, tono = 2700, gB = 0.4f, gE = 0.3f, dob = 0, vib = 0, lfo = 0, ultima = 0; int cada = 0, cola = 0; bool listo = false;
};
}
