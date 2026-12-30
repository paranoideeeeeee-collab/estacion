#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

// Chorus Nebula: chorus, flanger y phaser con las mismas perillas. Sin retraso: el sonido directo nunca espera.
namespace cnb
{
enum Modo { Chorus, Flanger, Phaser, kModos }; enum Vaiven { Sine, Triangle, Drift, Up, Down, kVaivenes };          // Up y Down suben o bajan para siempre
constexpr float kPi = 3.14159265f, kTau = 6.28318531f; constexpr int kVoces = 8, kEtapas = 24;
constexpr int kRitmos = 14; inline double pulsos (int r) { static const double q[kRitmos] = { 32, 16, 8, 4, 2, 4 / 3.0, 1.5, 1, 2 / 3.0, 0.75, 0.5, 1 / 3.0, 0.25, 0.125 }; return q[std::clamp (r, 0, kRitmos - 1)]; }          // cuanto dura una vuelta, en negras
inline float az (int a, int c) { uint32_t h = (uint32_t) a * 374761393u + (uint32_t) c * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
inline float suave (float t) { t = std::clamp (t, 0.0f, 1.0f); return t * t * (3 - 2 * t); }
inline float tanhx (float x) { x = std::clamp (x, -4.97f, 4.97f); const float q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28))); }
inline float vaiven (int forma, double fase, int quien)                              // de -1 a 1
{
    const double f = fase - std::floor (fase); if (forma == Triangle) return (float) (f < 0.5 ? 4 * f - 1 : 3 - 4 * f); if (forma == Drift) { const double g = fase * 2; const int i = (int) std::floor (g); return -1 + 2 * (az (i, quien + 5) + (az (i + 1, quien + 5) - az (i, quien + 5)) * suave ((float) (g - i))); } return -std::cos (kTau * (float) f);
}
inline int cuantas (int modo, float d) { return modo == Chorus ? 1 + (int) std::lround (d * 7) : modo == Flanger ? 1 + (int) std::lround (d * 3) : 4 + 2 * (int) std::lround (d * 10); }
struct Ajustes { int modo = Chorus, forma = Sine, ritmo = 3; float hondo = 0.5f, vuelve = 0, densa = 0.4f, ancho = 0.8f, graves = 20, mezcla = 0.5f, hz = 0.5f; bool sync = false, corre = false; double bpm = 120, ppq = 0; };

class Motor
{
public:
    std::atomic<double> vfase { 0 };
    void prepara (double r)
    {
        sr = r; for (auto& l : cho) l.prepara ((int) (r * 0.07) + 64); for (auto& s : fla) for (auto& l : s) l.prepara ((int) (r * 0.014) + 64); limpia(); arranca = true;
    }
    void limpia() { for (auto& l : cho) l.limpia(); for (auto& s : fla) for (auto& l : s) l.limpia(); for (auto& a : pha) for (auto& b : a) b = {}; for (auto& z : dcF) z = {}; for (auto& z : dcP) z = {}; for (auto& z : lpF) for (auto& q2 : z) q2 = 0; for (auto& z : lpC) z = 0; for (auto& z : hpC) z = 0; for (auto& z : svf) z = {}; for (auto& z : ult) z = 0; for (auto& z : ultP) for (auto& q2 : z) q2 = 0; }
    void limpiaCola() { for (auto& a : pha) for (auto& b : a) b = {}; for (auto& z : dcF) z = {}; for (auto& z : dcP) z = {}; for (auto& z : lpF) for (auto& q2 : z) q2 = 0; for (auto& z : lpC) z = 0; for (auto& z : hpC) z = 0; for (auto& z : ultP) for (auto& q2 : z) q2 = 0; }          // las cintas no se borran: siempre traen lo ultimo que sono
    void ajusta (const Ajustes& a) { q = a; }
    void process (float* L, float* R, int n)                                        // R puede ser nulo (pista mono)
    {
        if (arranca) { arranca = false; modo = q.modo; sinFin = q.forma >= Up; formaV = q.forma; hondo = q.hondo; vuelve = q.vuelve; ancho = q.ancho; mezcla = q.mezcla; graves = -1; abre = 0; for (int v = 0; v < kVoces; ++v) gV[v] = v < cuantas (Chorus, q.densa) ? 1.0f : 0.0f; for (int v = 0; v < 4; ++v) gT[v] = v < cuantas (Flanger, q.densa) ? 1.0f : 0.0f; for (int e = 0; e < kEtapas / 2; ++e) gE[e] = 2 * (e + 1) == cuantas (Phaser, q.densa) ? 1.0f : 0.0f; fase = 0; }
        const double vps = q.sync ? q.bpm / 60 / pulsos (q.ritmo) : q.hz, inc = vps / sr; if (q.sync && q.corre) { const double quiere = q.ppq / pulsos (q.ritmo); if (std::abs (quiere - fase) > 1e-4) fase = quiere; }
        if (std::abs (q.graves - graves) > 0.05f) { graves = q.graves; parte = graves > 21; g1 = std::tan (kPi * std::min (graves, (float) sr * 0.45f) / (float) sr); }
        const float ks = coef (18), kg = coef (12); const int nV = cuantas (Chorus, q.densa), nT = cuantas (Flanger, q.densa), nE = cuantas (Phaser, q.densa) / 2;
        for (int i = 0; i < n; ++i)
        {
            const bool falta = q.modo != modo || q.forma != formaV; abre += ((falta ? 0.0f : 1.0f) - abre) * (falta ? kg * 1.6f : kg); if (falta && abre < 0.004f) { modo = q.modo; sinFin = q.forma >= Up; formaV = q.forma; limpiaCola(); abre = 0; ctl = 0; }
            hondo += (q.hondo - hondo) * ks; vuelve += (q.vuelve - vuelve) * ks; ancho += (q.ancho - ancho) * ks; mezcla += (q.mezcla - mezcla) * ks; const float a = L[i], b = R != nullptr ? R[i] : a; float ea = a, eb = b, ga = 0, gb = 0; if (parte) { ga = bajo (0, a); gb = bajo (1, b); ea = a - ga; eb = b - gb; }
            float wl = 0, wr = 0; if (modo != Chorus) { cho[0].mete (ea); cho[1].mete (eb); } if (modo != Flanger) for (int v = 0; v < 4; ++v) { fla[0][(size_t) v].mete (ea); fla[1][(size_t) v].mete (eb); } if (modo == Chorus) coro (ea, eb, wl, wr, vps, nV, ks); else if (modo == Flanger) avion (ea, eb, wl, wr, nT, ks); else fases (ea, eb, wl, wr, nE, ks); fase += inc;
            const float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr) * (modo == Chorus ? 0.35f + 0.95f * ancho : 1.0f), w1 = R != nullptr ? m + s : m, w2 = m - s, z = mezcla * abre, g = z > 0 ? 1 / std::sqrt ((1 - z) * (1 - z) + z * z) : 1.0f;
            L[i] = z > 0 ? techo ((a * (1 - z) + (w1 + ga) * z) * g) : a; if (R != nullptr) R[i] = z > 0 ? techo ((b * (1 - z) + (w2 + gb) * z) * g) : b; if (! std::isfinite (L[i]) || (R != nullptr && ! std::isfinite (R[i]))) { limpia(); L[i] = a; if (R != nullptr) R[i] = b; }
        }
        vfase.store (fase, std::memory_order_relaxed);
    }

private:
    struct Linea { std::vector<float> b; int mask = 0, w = 0; void prepara (int n) { int p = 1; while (p < n) p <<= 1; b.assign ((size_t) p, 0.0f); mask = p - 1; w = 0; } void limpia() { std::fill (b.begin(), b.end(), 0.0f); } void mete (float x) { b[(size_t) w] = x; w = (w + 1) & mask; } float saca (float d) const { const float e = std::floor (d), t = d - e; const int i = w - 1 - (int) e; const float y0 = b[(size_t) ((i + 1) & mask)], y1 = b[(size_t) (i & mask)], y2 = b[(size_t) ((i - 1) & mask)], y3 = b[(size_t) ((i - 2) & mask)], c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * t + c2) * t + c1) * t + y1; } };
    struct Dc { float x = 0, y = 0; float pasa (float v) { y = v - x + 0.9985f * y; x = v; return y; } }; struct Dos { float a = 0, b = 0; }; struct Cadena { std::array<float, kEtapas> x {}, y {}; };
    Ajustes q; double sr = 48000, fase = 0; int modo = Chorus, formaV = Sine, ctl = 0; bool sinFin = false, arranca = true, parte = false; float hondo = 0.5f, vuelve = 0, ancho = 0.8f, mezcla = 0.5f, abre = 1, graves = -1, g1 = 0, ampS = 1;
    std::array<Linea, 2> cho; std::array<std::array<Linea, 4>, 2> fla; std::array<std::array<Cadena, 3>, 2> pha; std::array<Dc, 8> dcF; std::array<Dc, 6> dcP; float lpF[2][4] {}, lpC[2] {}, hpC[2] {}, ult[8] {}, ultP[2][3] {}, gV[kVoces] {}, gT[4] {}, gE[kEtapas / 2] {}, cap[2][3] {}, capD[2][3] {}, pesoP[2][3] {}, giro[2][kVoces] {}; std::array<Dos, 2> svf;
    float coef (float ms) const { return 1 - std::exp (-1000.0f / (ms * (float) sr)); } static float techo (float x) { const float a = std::abs (x); if (a < 0.9f) return x; const float y = 0.9f + 0.3f * std::tanh ((a - 0.9f) / 0.3f); return x < 0 ? -y : y; }
    float bajo (int c, float x) { auto& s = svf[(size_t) c]; const float k = 1.41421356f, d = 1 / (1 + g1 * (g1 + k)), v3 = x - s.b, v1 = d * (s.a + g1 * v3), v2 = s.b + g1 * v1; s.a = 2 * v1 - s.a; s.b = 2 * v2 - s.b; return v2; }

    // varias copias que respiran cada una por su lado
    void coro (float a, float b, float& wl, float& wr, double vps, int nV, float ks)
    {
        const float ms = (float) sr / 1000, fb = vuelve * 0.88f; float pot = 0; for (int v = 0; v < kVoces; ++v) { gV[v] += ((v < nV ? 1.0f : 0.0f) - gV[v]) * ks * 0.6f; pot += gV[v] * gV[v]; }
        const float cents = hondo * (6 + 40 * hondo), ampQ = std::min ((float) (cents * 0.000578f / (kTau * std::max (0.02, vps)) * 1000), 8.0f * std::sqrt (hondo)); ampS += (ampQ - ampS) * ks * 0.35f; const float amp = ampS, nor = 1 / std::sqrt (std::max (0.5f, pot)), rf = fb * nor; for (int c = 0; c < 2; ++c) { hpC[c] += 0.02f * (lpC[c] - hpC[c]); cho[(size_t) c].mete ((c ? b : a) + tanhx (rf * (lpC[c] - hpC[c]))); } float o[2] = {};
        for (int c = 0; c < 2; ++c) for (int v = 0; v < kVoces; ++v)
        {
            if (gV[v] < 0.001f) continue; const float base = 6.5f + 17 * std::fmod ((float) v * 0.618f + (float) c * 0.37f, 1.0f); float s;
            if (sinFin) { const float w = 46 * ms, r = std::exp2 ((formaV == Up ? 1 : -1) * hondo * (5 + 26 * hondo) * (0.45f + 0.75f * az (v + c * 8, 3)) / 1200); auto& f = giro[c][v]; f += (1 - r) / w; f -= std::floor (f); float ph = f + (float) v * 0.29f + (float) c * 0.13f; ph -= std::floor (ph); const float p2 = ph < 0.5f ? ph + 0.5f : ph - 0.5f, s1 = std::sin (kPi * ph), s2 = std::sin (kPi * p2); s = cho[(size_t) c].saca (base * ms * 0.35f + 2 + ph * w * 0.9f) * s1 * s1 + cho[(size_t) c].saca (base * ms * 0.35f + 2 + p2 * w * 0.9f) * s2 * s2; }
            else { const double ph = fase + v * 0.381966 + c * 0.25; const float d = base + amp * (1 + vaiven (formaV, ph, v + c * 8)); s = cho[(size_t) c].saca (d * ms + 2); } o[c] += s * gV[v];
        }
        for (int c = 0; c < 2; ++c) { o[c] *= nor; lpC[c] += 0.62f * (o[c] - lpC[c]); o[c] = 0.25f * o[c] + 0.75f * lpC[c]; } const float baja = std::sqrt (1 - 0.45f * fb * fb); wl = o[0] * baja; wr = o[1] * baja;
    }
    // retrasos cortitos que barren: el avion
    void avion (float a, float b, float& wl, float& wr, int nT, float ks)
    {
        const float ms = (float) sr / 1000, fb = std::clamp (vuelve, -1.0f, 1.0f) * 0.94f, okt = 0.35f + 2.85f * hondo; const float in[2] = { a, b }; float o[2] = {}; float pot = 0; for (int v = 0; v < 4; ++v) { const float mt = sinFin ? 1.0f : v < nT ? 1.0f : 0.0f; gT[v] += (mt - gT[v]) * ks * 0.6f; pot += gT[v] * gT[v]; }
        for (int c = 0; c < 2; ++c)
        {
            for (int v = 0; v < 4; ++v)
            {
                auto& l = fla[(size_t) c][(size_t) v]; if (gT[v] < 0.001f) { l.mete (in[c]); continue; } float d, peso = gT[v]; if (sinFin) { double p = fase * 0.25 + v * 0.25 + (c ? 0.125 * ancho : 0.0); p -= std::floor (p); if (formaV == Up) p = 1 - p; const float s = std::sin (kPi * (float) p); peso = s * s * 1.15f; d = 0.16f * std::exp2 ((float) p * (3.2f + 2.6f * hondo)); } else { const float s = vaiven (formaV, fase + v * 0.17 + (c ? 0.27 * ancho : 0.0), v + c * 4); d = 1.25f * std::exp2 (s * okt + (float) v * 0.21f - 0.2f) ; }
                const float y = l.saca (std::clamp (d * ms, 1.0f, (float) l.mask - 8)); float r = dcF[(size_t) (c * 4 + v)].pasa (y); lpF[c][v] += 0.80f * (r - lpF[c][v]); r = lpF[c][v]; l.mete (in[c] + tanhx (r * fb * 1.05f)); o[c] += y * peso;
            }
        }
        const float nor = (sinFin ? 0.80f : 1 / std::sqrt (std::max (0.5f, pot))) * std::sqrt (1 - 0.74f * fb * fb); wl = o[0] * nor; wr = o[1] * nor;
    }
    // filtros que giran la fase: huecos que se mueven
    void fases (float a, float b, float& wl, float& wr, int nE, float ks)
    {
        const float in[2] = { a, b }; const int K = sinFin ? 3 : 1; if (--ctl <= 0)
        {
            ctl = 16; for (int c = 0; c < 2; ++c) for (int k = 0; k < K; ++k) { float f, p2 = 1; if (sinFin) { double p = fase / 3 + k / 3.0 + (c ? 0.16 * ancho : 0.0); p -= std::floor (p); if (formaV == Down) p = 1 - p; const float s = std::sin (kPi * (float) p); p2 = s * s * 0.95f; f = 90 * std::exp2 ((float) p * (4 + 2.6f * hondo)); } else f = 720 * std::exp2 (vaiven (formaV, fase + (c ? 0.25 * ancho : 0.0), c) * (0.3f + 2.7f * hondo)); const float t = std::tan (kPi * std::min (f, (float) sr * 0.40f) / (float) sr), m = (t - 1) / (t + 1); pesoP[c][k] = p2; if (cap[c][k] == 0) cap[c][k] = m; capD[c][k] = std::abs (m - cap[c][k]) > 0.6f ? 0 : (m - cap[c][k]) / 16; if (capD[c][k] == 0) cap[c][k] = m; }
        }
        for (int e = 0; e < kEtapas / 2; ++e) gE[e] += ((e == nE - 1 ? 1.0f : 0.0f) - gE[e]) * ks; const float fb = std::clamp (vuelve, -1.0f, 1.0f) * 0.90f; float o[2] = {};
        for (int c = 0; c < 2; ++c) for (int k = 0; k < K; ++k)
        {
            cap[c][k] += capD[c][k]; const float m0 = cap[c][k]; auto& z = pha[(size_t) c][(size_t) k]; float x = in[c] + tanhx (dcP[(size_t) (c * 3 + k)].pasa (ultP[c][k]) * fb), y = 0; for (int e = 0; e < kEtapas / 2; ++e) { bool sigue = false; for (int j = e; j < kEtapas / 2 && ! sigue; ++j) sigue = gE[j] > 0.0005f; if (! sigue) break; const float d = 0.045f * (float) (e % 4) - 0.07f, m = std::clamp (m0 + d * (1 - m0 * m0), -0.999f, 0.999f); for (int j = 2 * e; j < 2 * e + 2; ++j) { const float r = m * x + z.x[(size_t) j] - m * z.y[(size_t) j]; z.x[(size_t) j] = x; z.y[(size_t) j] = r; x = r; } y += x * gE[e]; } ultP[c][k] = y; o[c] += y * pesoP[c][k];
        }
        const float nor = std::sqrt (1 - 0.60f * fb * fb); wl = o[0] * nor; wr = o[1] * nor;
    }
};
}
