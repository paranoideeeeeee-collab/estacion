// Echo Horizon, motor: reverb de 16 lineas con coro, eco a tempo, octava suave, sidechain, florecer y congelar. Sin JUCE y sin pedir memoria mientras suena.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace eco
{
constexpr double kPi = 3.14159265358979;
struct Ajustes { float mezcla = 0.35f, cola = 2.4f, brillo = 0.6f, coro = 0.4f, eco = 0.2f, octava = 0.1f, lado = 0.5f, volumen = 1; int tipo = 0, regreso = 1; float notaEco = 0.75f; bool ladoOn = false, otraPista = false, florecer = false, congelar = false, soloReverb = false; double bpm = 120; };
enum { PLACA, ESTADIO, SUENO, CASETE, INFINITO, kTipos };

struct Linea                                                                         // retardo circular con lectura suave entre muestras
{
    std::vector<float> b; int m = 0, w = 0; void prepara (int n) { int p = 64; while (p < n + 8) p <<= 1; b.assign ((size_t) p, 0.0f); m = p - 1; w = 0; } void limpia() { std::fill (b.begin(), b.end(), 0.0f); } void mete (float x) { b[(size_t) w] = x; w = (w + 1) & m; }
    float en (int d) const { return b[(size_t) ((w - 1 - d) & m)]; } float en (float d) const { const int i = (int) d; const float f = d - (float) i; const float a = b[(size_t) ((w - i) & m)], c = b[(size_t) ((w - 1 - i) & m)], e = b[(size_t) ((w - 2 - i) & m)], h = b[(size_t) ((w - 3 - i) & m)], c1 = 0.5f * (e - a), c2 = a - 2.5f * c + 2 * e - 0.5f * h, c3 = 0.5f * (h - a) + 1.5f * (c - e); return ((c3 * f + c2) * f + c1) * f + c; }
};
struct Polo { float z = 0, a = 1; void f (double hz, double sr) { a = (float) (1 - std::exp (-2 * kPi * hz / sr)); } float lp (float x) { return z += a * (x - z); } float hp (float x) { return x - lp (x); } };
struct Filtro { float a = 0, b = 0, g = 0.1f, k = 1.4f, h = 1; void f (double hz, double sr, double q = 0.7) { g = (float) std::tan (kPi * std::min (hz, sr * 0.45) / sr); k = (float) (1 / q); h = 1 / (1 + g * (g + k)); } float lp (float x) { const float y = (x - (g + k) * a - b) * h, bp = g * y + a; a = g * y + bp; const float lo = g * bp + b; b = g * bp + lo; return lo; } float hp (float x) { const float y = (x - (g + k) * a - b) * h, bp = g * y + a; a = g * y + bp; const float lo = g * bp + b; b = g * bp + lo; return y; } void limpia() { a = b = 0; } };
struct Pasa { Linea d; int n = 1; void prepara (int k) { n = k; d.prepara (k + 2); } float run (float x, float g) { const float y = d.en (n - 1), v = x - g * y; d.mete (v); return y + g * v; } };
struct Octava                                                                        // sube una octava cruzando dos pedacitos
{
    Linea d; float G = 1, p = 0, r = 2; void prepara (double sr, double ms, float razon) { G = (float) (sr * ms / 1000); d.prepara ((int) G + 16); r = razon; } float run (float x) { d.mete (x); p += (1 - r) / G; if (p < 0) p += 1; const float q = p < 0.5f ? p + 0.5f : p - 0.5f, c = 2 * p - 1, e = 1 - c * c, e1 = e * e * (1.5f - 0.5f * e), s = 1 - e1; return d.en (p * G + 3) * e1 + d.en (q * G + 3) * s; }
};

class Motor
{
public:
    static constexpr int N = 16; struct Tipo { double tam, lp, hp; float dif, cinta, nivel; }; static const Tipo& tipo (int i) { static const Tipo t[kTipos] = { { 0.72, 11000, 170, 0.66f, 0, 1.06f }, { 1.05, 9000, 150, 0.60f, 0, 1.18f }, { 1.25, 9500, 190, 0.70f, 0, 1.27f }, { 0.85, 3800, 220, 0.62f, 1, 1.12f }, { 1.60, 8000, 140, 0.72f, 0, 1.36f } }; return t[(size_t) std::clamp (i, 0, kTipos - 1)]; }
    void prepara (double r)
    {
        sr = r; const double M = 1.6 * (0.0213 + 0.0061 * (N - 1) + 0.0013 * 4) * sr; for (auto& l : d) l.prepara ((int) M + 200); static const int ka[5] = { 211, 337, 479, 653, 901 }; for (int i = 0; i < 5; ++i) { const double e = sr / 48000; al[(size_t) i].prepara ((int) (ka[i] * e)); ar[(size_t) i].prepara ((int) ((ka[i] + 37) * e)); } for (int c = 0; c < 2; ++c) { pre[c].prepara ((int) (0.06 * sr)); cor[c].prepara ((int) (0.03 * sr)); wow[c].prepara ((int) (0.03 * sr)); ecos[c].prepara ((int) (2.2 * sr)); el[c].f (3600, sr); eh[c].f (320, sr); ol[c].f (4800, sr); oh[c].f (380, sr); } oc[0].prepara (sr, 118, 2); oc[1].prepara (sr, 97, 2); od[0].prepara (sr, 131, 2.006f); od[1].prepara (sr, 109, 1.994f); od[0].p = 0.31f; od[1].p = 0.63f; for (auto& h : hp) h.f (90, sr); llave.f (130, sr); quien = -1; limpia(); uint32_t s = 7; for (auto& x : fase) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; x = (double) (s & 0xffff) / 65535 * 6.28318; } primera = true; teco = 0;
    }
    void limpia() { for (auto& l : d) l.limpia(); for (auto& p : al) p.d.limpia(); for (auto& p : ar) p.d.limpia(); for (int c = 0; c < 2; ++c) { pre[c].limpia(); cor[c].limpia(); wow[c].limpia(); ecos[c].limpia(); oc[c].d.limpia(); od[c].d.limpia(); for (auto* f : { &h1[c], &h2[c], &el[c], &eh[c], &ol[c], &oh[c], &tl[c] }) f->limpia(); ro[c] = 0; } for (auto& p : lp) p.z = 0; for (auto& p : hp) p.z = 0; ve = vs = 0; vt = 0.05f; }
    // lo que ve la ventana
    static constexpr int kVista = 1 << 14; std::vector<float> vista = std::vector<float> ((size_t) kVista, 0.0f); std::atomic<uint32_t> donde { 0 }; std::atomic<float> nivel { 0 }, mojado { 0 }, baja { 0 };
    void corre (const Ajustes& p, const float* inL, const float* inR, const float* kL, const float* kR, float* L, float* R, int n)
    {
        for (int i = 0; i < n; i += 32) trozo (p, inL + i, inR + i, kL != nullptr ? kL + i : nullptr, kR != nullptr ? kR + i : nullptr, L + i, R + i, std::min (32, n - i));
    }
    double rate() const { return sr; }
private:
    struct Suave { float v = 0, paso = 0; void va (float meta, float k, int n, bool ya) { const float q = ya ? meta : v + (meta - v) * k; if (ya) v = q; paso = (q - v) / (float) n; } float sig() { return v += paso; } };
    void ponTipo (int t) { quien = t; const auto& T = tipo (t); for (int i = 0; i < N; ++i) largo[(size_t) i] = (float) (sr * T.tam * (0.0213 + 0.0061 * i + 0.0013 * ((i * 7) % 5))); for (int c = 0; c < 2; ++c) tl[c].f (T.lp * 1.25, sr); tpre = (int) ((0.018 + 0.02 * T.tam) * sr); }
    void trozo (const Ajustes& p, const float* xl, const float* xr, const float* kl, const float* kr, float* L, float* R, int n)
    {
        const float dt = (float) n / (float) sr; auto k = [dt] (float seg) { return 1 - std::exp (-dt / seg); }; const bool ya = primera; if (quien < 0) ponTipo (p.tipo); if (p.tipo != quien) { if (telon.v < 1e-5f && entra.v < 1e-5f && telon.paso <= 0) { ponTipo (p.tipo); for (auto& l : d) l.limpia(); for (auto& z : lp) z.z = 0; for (auto& z : hp) z.z = 0; entra.v = 0; } telon.va (0, k (0.012f), n, false); if (telon.v + telon.paso * (float) n < 0.004f) telon.va (0, 1, n, false); } else telon.va (1, k (0.05f), n, ya); { const bool cierra = p.tipo != quien; entra.va (cierra ? 0.0f : 1.0f, k (cierra ? 0.010f : 0.03f), n, ya); if (cierra && entra.v + entra.paso * (float) n < 0.004f) entra.va (0, 1, n, false); } dif.va (tipo (quien).dif, k (0.02f), n, ya);
        const auto& T = tipo (quien); { const float q = ya ? 1 : k (0.03f); fhp += ((float) T.hp - fhp) * q; flp += ((float) T.lp - flp) * q; for (int c = 0; c < 2; ++c) { h1[c].f (fhp, sr); h2[c].f (flp, sr); } } flor += ((p.florecer ? 1.0f : 0.0f) - flor) * k (p.florecer ? 0.16f : 0.35f); hielo += ((p.congelar ? 1.0f : 0.0f) - hielo) * k (0.035f); if (! p.congelar && hielo < 1e-4f) hielo = 0; if (p.congelar && hielo > 0.9995f) hielo = 1;
        cola += (p.cola - cola) * (ya ? 1 : k (0.08f)); bril += (p.brillo - bril) * (ya ? 1 : k (0.05f)); mov += (p.coro - mov) * (ya ? 1 : k (0.08f)); const float co = cola * (1 + 2.2f * flor); const double br = 1800 * std::pow (6.5, (double) bril) * (1 + 0.5 * flor); const float la = (float) (1 - std::exp (-2 * kPi * std::min (br, sr * 0.45) / sr)); for (int i = 0; i < N; ++i) { const float g = std::pow (10.0f, -3 * largo[(size_t) i] / (float) sr / co); gan[(size_t) i] = g + (0.99996f - g) * hielo; lp[(size_t) i].a = la; }
        const float m = std::clamp (p.mezcla, 0.0f, 1.0f); seco.va (p.soloReverb ? 0.0f : std::cos (m * 1.5707963f), k (0.02f), n, ya); moj.va ((p.soloReverb ? 1.0f : std::sin (m * 1.5707963f)) * 1.25f * T.nivel * std::pow (2.4f / std::max (2.0f, cola), 0.28f) * (1 - 0.12f * p.octava), k (0.02f), n, ya); vol.va (p.volumen, k (0.02f), n, ya); ecoG.va (p.eco, k (0.04f), n, ya); octG.va (p.octava * 0.55f + flor * 0.5f, k (0.05f), n, ya);
        const float te = (float) std::clamp (60 / std::max (30.0, p.bpm) * p.notaEco, 0.03, 2.1) * (float) sr; if (teco <= 0) teco = te; const float tdif = te - teco; const float tpaso = std::abs (tdif) < 0.5f ? 0.0f : std::clamp (tdif / (float) (0.12 * sr), -0.6f, 0.6f); // cambia de tempo como cinta, sin tronar
        const float A = -p.lado * 20, regr = p.regreso == 0 ? 0.10f : p.regreso == 1 ? 0.28f : 0.70f, ka = (float) std::exp (-1 / (0.006 * sr)), kc = (float) std::exp (-1 / (std::min (0.139f, regr * 0.4f) * sr)), kr1 = (float) std::exp (-1 / (0.022 * sr)), kr2 = (float) std::exp (-1 / (regr * sr)), kt = (float) std::exp (-1 / (7.0 * sr));
        std::array<float, N> pos, pp; const double t0 = tiempo, t1 = tiempo + dt; for (int i = 0; i < N; ++i) { const double w = 1.9 + 0.31 * i, am = (3 + 9 * mov) * sr / 48000; const float a = largo[(size_t) i] + 12 + (float) (am * std::sin (t0 * w + fase[(size_t) i])), b = largo[(size_t) i] + 12 + (float) (am * std::sin (t1 * w + fase[(size_t) i])); pos[(size_t) i] = movAntes > 0 ? ult[(size_t) i] : a; pp[(size_t) i] = (b - pos[(size_t) i]) / (float) n; ult[(size_t) i] = b; } if (quien != tipoAntes) { for (int i = 0; i < N; ++i) { pos[(size_t) i] = ult[(size_t) i]; pp[(size_t) i] = 0; } tipoAntes = quien; } movAntes = 1;
        auto lfo = [&] (double hz, double f, float& v, float& ps) { v = (float) std::sin (2 * kPi * hz * t0 + f); ps = ((float) std::sin (2 * kPi * hz * t1 + f) - v) / (float) n; }; float c0, c0p, c1, c1p, wb, wbp, w0, w0p, w1, w1p; lfo (0.53, 0, c0, c0p); lfo (0.53, 2.1, c1, c1p); lfo (0.9, 0, wb, wbp); { auto cin = [] (double t, double f) { return (float) (95 * std::sin (2 * kPi * 0.47 * t + f) + 26 * std::sin (2 * kPi * 2.3 * t) + 5 * std::sin (2 * kPi * 9.1 * t)); }; const float e = (float) (sr / 48000); w0 = (600 + cin (t0, 0)) * e; w0p = ((600 + cin (t1, 0)) * e - w0) / (float) n; w1 = (600 + cin (t0, 0.3)) * e; w1p = ((600 + cin (t1, 0.3)) * e - w1) / (float) n; } tiempo = t1;
        const float prof = 0.0038f * (float) sr, ce1 = 0.0135f * (float) sr, ce2 = 0.0152f * (float) sr, wam = 14 * (0.3f + mov) * (float) (sr / 48000), abre = 1 - hielo; float pk = 0, wk = 0, gmin = 1; uint32_t at = donde.load (std::memory_order_relaxed);
        for (int s = 0; s < n; ++s)
        {
            const float x[2] = { xl[s], xr[s] }, ent = entra.sig(), di = dif.sig(); float e[2]; for (int c = 0; c < 2; ++c) { pre[c].mete (h2[c].lp (h1[c].hp (x[c]))); e[c] = pre[c].en (tpre) * ent; cor[c].mete (e[c]); }
            const float q0 = e[0] * (1 - 0.3f * mov) + mov * 0.75f * cor[1].en (ce1 + prof * c0), q1 = e[1] * (1 - 0.3f * mov) + mov * 0.75f * cor[0].en (ce2 + prof * c1); c0 += c0p; c1 += c1p; teco += tpaso; if (tpaso != 0 && (tdif > 0 ? teco > te : teco < te)) teco = te; const float ea = ecos[0].en (std::max (4.0f, teco + wam * wb)), eb = ecos[1].en (std::max (4.0f, teco - wam * wb)); wb += wbp; ecos[0].mete (blando ((q0 + q1) * 0.5f + el[0].lp (eh[0].hp (eb)) * 0.46f)); ecos[1].mete (blando (el[1].lp (eh[1].hp (ea)) * 0.92f));
            const float gE = ecoG.sig(), gO = octG.sig() * abre, en = abre * (1 + 0.9f * flor), o0 = ol[0].lp (oh[0].hp (oc[0].run (ro[0]) * 0.7f + od[0].run (ro[1]) * 0.5f)), o1 = ol[1].lp (oh[1].hp (oc[1].run (ro[1]) * 0.7f + od[1].run (ro[0]) * 0.5f)); float a = (q0 + ea * gE * 0.8f) * en + o0 * gO, b = (q1 + eb * gE * 0.8f) * en + o1 * gO; for (auto& z : al) a = z.run (a, di); for (auto& z : ar) b = z.run (b, di); a *= 0.42f * ent; b *= 0.42f * ent;
            std::array<float, N> O; float su = 0; for (int i = 0; i < N; ++i) { O[(size_t) i] = d[(size_t) i].en (pos[(size_t) i]); pos[(size_t) i] += pp[(size_t) i]; su += O[(size_t) i]; } su *= 2.0f / N; float y0 = 0, y1 = 0; for (int i = 0; i < N; ++i) { const float sg = (i >> 1) & 1 ? -0.36f : 0.36f; (i & 1 ? y1 : y0) += O[(size_t) i] * sg; const float r = O[(size_t) i] - su, h = hp[(size_t) i].hp (lp[(size_t) i].lp (r)); d[(size_t) i].mete ((h + (r - h) * hielo) * gan[(size_t) i] + (i & 1 ? b : a)); } ro[0] = y0; ro[1] = y1;
            float W0 = y0 + ea * gE * 0.85f * abre, W1 = y1 + eb * gE * 0.85f * abre; if (T.cinta > 0) { wow[0].mete (blando (W0 * 2.2f) * 0.5f); wow[1].mete (blando (W1 * 2.2f) * 0.5f); W0 = tl[0].lp (wow[0].en (w0)); W1 = tl[1].lp (wow[1].en (w1)); } w0 += w0p; w1 += w1p;
            float ag = 1; { const float kx = std::abs (llave.hp (p.otraPista ? (kl != nullptr ? (kl[s] + kr[s]) * 0.5f : 0.0f) : (x[0] + x[1]) * 0.5f)); ve = kx > ve ? kx + (ve - kx) * ka : kx + (ve - kx) * kc; vt = std::max (ve, std::max (0.02f, vt * kt)); const float u = std::clamp ((ve / vt - 0.05f) / 0.30f, 0.0f, 1.0f), z = p.ladoOn ? u * u * (3 - 2 * u) : 0.0f; vs = z > vs ? z + (vs - z) * kr1 : z + (vs - z) * kr2; if (vs > 1e-4f) ag = std::exp (A * vs * 0.115129f); gmin = std::min (gmin, ag); }
            const float gs = seco.sig(), gm = moj.sig() * telon.sig() * ag, gv = vol.sig(); W0 *= gm; W1 *= gm; float l = (x[0] * gs + W0) * gv, r = (x[1] * gs + W1) * gv; wk = std::max (wk, std::abs (W0 + W1) * 0.5f); pk = std::max (pk, std::max (std::abs (l), std::abs (r))); L[s] = l; R[s] = r; vista[(size_t) (at & (kVista - 1))] = (l + r) * 0.5f; ++at;
        }
        donde.store (at, std::memory_order_relaxed); nivel = std::max (pk, nivel.load (std::memory_order_relaxed) * std::exp (-dt * 9)); mojado = std::max (wk, mojado.load (std::memory_order_relaxed) * std::exp (-dt * 5)); baja = p.ladoOn && p.lado > 0.01f ? std::clamp (std::log (gmin) / (A * 0.115129f), 0.0f, 1.0f) : 0.0f; primera = false; if (! std::isfinite (pk)) { limpia(); std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); }
    }
    static float blando (float x) { const float a = std::clamp (x, -3.0f, 3.0f), q = a * a; return a * (27 + q) / (27 + 9 * q); }
    double sr = 48000, tiempo = 0; std::array<Linea, N> d; std::array<float, N> largo {}, gan {}, ult {}; std::array<double, N> fase {}; std::array<Polo, N> lp, hp; std::array<Pasa, 5> al, ar; Linea pre[2], cor[2], ecos[2], wow[2]; Filtro h1[2], h2[2], el[2], eh[2], ol[2], oh[2], tl[2], llave; Octava oc[2], od[2]; float fhp = 170, flp = 9000, ro[2] = { 0, 0 }, flor = 0, hielo = 0, cola = 2, bril = 0.5f, mov = 0.4f, teco = 0, ve = 0, vt = 0.05f, vs = 0; Suave entra, dif, seco, moj, vol, ecoG, octG, telon; int quien = -1, tipoAntes = -1, tpre = 1, movAntes = 0; bool primera = true;
};
} // namespace eco
