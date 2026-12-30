// Echo Horizon, motor: una reverb y un delay, cada uno con sus perillas y su calidez de cinta, y Duck para que la voz quede al frente. Sin JUCE y sin pedir memoria mientras suena.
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
struct Ajustes { bool ron = true, don = true, otraPista = false, soloEfecto = false; float rmix = 0.35f, tam = 0.45f, cola = 2, pre = 0.02f, rtono = 0.55f, rcal = 0.35f, dmix = 0.25f, rep = 0.35f, dtono = 0.45f, dcal = 0.5f, ancho = 0.5f, duck = 0.4f, volumen = 1; double seg = 0.375; };          // seg: cuanto tarda cada repeticion

struct Linea                                                                         // retardo circular con lectura suave entre muestras
{
    std::vector<float> b; int m = 0, w = 0; void prepara (int n) { int p = 64; while (p < n + 8) p <<= 1; b.assign ((size_t) p, 0.0f); m = p - 1; w = 0; } void limpia() { std::fill (b.begin(), b.end(), 0.0f); } void mete (float x) { b[(size_t) w] = x; w = (w + 1) & m; }
    float en (int d) const { return b[(size_t) ((w - 1 - d) & m)]; } float en (float d) const { const int i = (int) d; const float f = d - (float) i; const float a = b[(size_t) ((w - i) & m)], c = b[(size_t) ((w - 1 - i) & m)], e = b[(size_t) ((w - 2 - i) & m)], h = b[(size_t) ((w - 3 - i) & m)], c1 = 0.5f * (e - a), c2 = a - 2.5f * c + 2 * e - 0.5f * h, c3 = 0.5f * (h - a) + 1.5f * (c - e); return ((c3 * f + c2) * f + c1) * f + c; }
};
struct Polo { float z = 0, a = 1; void f (double hz, double sr) { a = (float) (1 - std::exp (-2 * kPi * hz / sr)); } float lp (float x) { return z += a * (x - z); } float hp (float x) { return x - lp (x); } };
struct Filtro { float a = 0, b = 0, g = 0.1f, k = 1.4f, h = 1; void f (double hz, double sr, double q = 0.7) { g = (float) std::tan (kPi * std::min (hz, sr * 0.45) / sr); k = (float) (1 / q); h = 1 / (1 + g * (g + k)); } float lp (float x) { const float y = (x - (g + k) * a - b) * h, bp = g * y + a; a = g * y + bp; const float lo = g * bp + b; b = g * bp + lo; return lo; } float hp (float x) { const float y = (x - (g + k) * a - b) * h, bp = g * y + a; a = g * y + bp; const float lo = g * bp + b; b = g * bp + lo; return y; } void limpia() { a = b = 0; } };
struct Pasa { Linea d; int n = 1; void prepara (int k) { n = k; d.prepara (k + 2); } float run (float x, float g) { const float y = d.en (n - 1), v = x - g * y; d.mete (v); return y + g * v; } };
struct Cinta                                                                         // aprieta suave, mas de un lado que del otro, y se come lo agudo
{
    Filtro lp, hp; Polo grave; float d = 1, b = 0, t0 = 0, n = 1, g = 0; static float tan (float x) { const float a = std::clamp (x, -3.0f, 3.0f), q = a * a; return a * (27 + q) / (27 + 9 * q); }
    void ajusta (float calor, double corte, double bajo, double sr) { d = 1 + 2.2f * calor; b = 0.16f * calor; t0 = tan (b); n = 1 / (d * (1 - t0 * t0)); g = 0.22f * calor; lp.f (corte, sr, 0.62); hp.f (bajo, sr, 0.6); grave.f (210, sr); }
    float run (float x) { x += g * grave.lp (x); return hp.hp (lp.lp ((tan (x * d + b) - t0) * n)); } void limpia() { lp.limpia(); hp.limpia(); grave.z = 0; }
};

class Motor
{
public:
    static constexpr int N = 16;
    void prepara (double r)
    {
        sr = r; for (auto& l : d) l.prepara ((int) (kMax * 0.120 * sr) + 300); static const int ka[5] = { 211, 337, 479, 653, 901 }; for (int i = 0; i < 5; ++i) { const double e = sr / 48000; al[(size_t) i].prepara ((int) (ka[i] * e)); ar[(size_t) i].prepara ((int) ((ka[i] + 37) * e)); } for (int c = 0; c < 2; ++c) { pre[c].prepara ((int) (0.36 * sr)); wow[c].prepara ((int) (0.03 * sr)); ecos[c].prepara ((int) (4.2 * sr)); suelto[c][0].prepara ((int) (0.0041 * sr) + c * 13); suelto[c][1].prepara ((int) (0.0067 * sr) + c * 19); }
        for (auto& h : hp) h.f (80, sr); llave.f (130, sr); limpia(); uint32_t s = 7; for (auto& x : fase) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; x = (double) (s & 0xffff) / 65535 * 6.28318; } primera = true; teco = 0; tpre = -1;
    }
    void limpia() { limpiaR(); limpiaD(); ve = vs = 0; vt = 0.05f; llave.limpia(); }
    // lo que ve la ventana
    static constexpr int kVista = 1 << 14; std::vector<float> vista = std::vector<float> ((size_t) kVista, 0.0f); std::atomic<uint32_t> donde { 0 }; std::atomic<float> nivel { 0 }, mojado { 0 }, baja { 0 };
    void corre (const Ajustes& p, const float* inL, const float* inR, const float* kL, const float* kR, float* L, float* R, int n) { for (int i = 0; i < n; i += 32) trozo (p, inL + i, inR + i, kL != nullptr ? kL + i : nullptr, kR != nullptr ? kR + i : nullptr, L + i, R + i, std::min (32, n - i)); }
    double rate() const { return sr; }
private:
    static constexpr double kMax = 1.75; struct Suave { float v = 0, paso = 0; void va (float meta, float k, int n, bool ya) { const float q = ya ? meta : v + (meta - v) * k; if (ya) v = q; paso = (q - v) / (float) n; } float sig() { return v += paso; } };
    void limpiaR() { for (auto& l : d) l.limpia(); for (auto& p : al) p.d.limpia(); for (auto& p : ar) p.d.limpia(); for (int c = 0; c < 2; ++c) { pre[c].limpia(); wow[c].limpia(); h1[c].limpia(); h2[c].limpia(); rc[c].limpia(); } for (auto& p : lp) p.z = 0; for (auto& p : hp) p.z = 0; sinR = true; } void limpiaD() { for (int c = 0; c < 2; ++c) { ecos[c].limpia(); dc[c].limpia(); for (auto& q : suelto[c]) q.d.limpia(); } sinD = true; }
    void trozo (const Ajustes& p, const float* xl, const float* xr, const float* kl, const float* kr, float* L, float* R, int n)
    {
        const float dt = (float) n / (float) sr; auto k = [dt] (float seg) { return 1 - std::exp (-dt / seg); }; const bool ya = primera; auto sigue = [&] (float& v, float m, float seg) { v += (m - v) * (ya ? 1.0f : k (seg)); };
        sigue (tam, p.tam, 0.22f); sigue (cola, p.cola, 0.08f); sigue (rton, p.rtono, 0.05f); sigue (rcal, p.rcal, 0.06f); sigue (dton, p.dtono, 0.05f); sigue (dcal, p.dcal, 0.06f);
        // cuanto de cada cosa: hasta la mitad la voz se queda entera, de ahi al tope se va
        const float rm = p.ron ? std::clamp (p.rmix, 0.0f, 1.0f) : 0, dm = p.don ? std::clamp (p.dmix, 0.0f, 1.0f) : 0, mm = std::max (rm, dm); seco.va (p.soloEfecto ? 0.0f : mm <= 0.5f ? 1.0f : std::cos ((mm - 0.5f) * 3.1415927f), k (0.02f), n, ya); auto cuanto = [] (float m) { return std::sin (m * 1.5707963f) * (0.35f + 0.65f * std::min (1.0f, m * 2)); };
        rG.va (cuanto (rm) * 1.42f * std::pow (10.0f, 0.05f * (-5.2f + 8.4f * tam)) * std::pow (2.2f / std::max (0.5f, cola), 0.20f), k (0.02f), n, ya); dG.va (cuanto (dm) * 1.0f, k (0.02f), n, ya); vol.va (p.volumen, k (0.02f), n, ya); rE.va (p.ron ? 1.0f : 0.0f, k (0.02f), n, ya); dE.va (p.don ? 1.0f : 0.0f, k (0.02f), n, ya); fb.va (p.rep * 1.02f, k (0.03f), n, ya); an.va (p.ancho, k (0.05f), n, ya);
        const bool conR = p.ron || rG.v > 1e-5f, conD = p.don || dG.v > 1e-5f; if (! conR && ! sinR) limpiaR(); if (! conD && ! sinD) limpiaD(); if (conR) sinR = false; if (conD) sinD = false;
        // reverb: el tamano estira todo el lugar
        const double e48 = sr / 48000, T = 0.30 * std::pow (kMax / 0.30, (double) tam); const float mov = 0.30f + 0.30f * rcal; { const double br = 1500 * std::pow (7.4, (double) rton) * (1 - 0.38 * rcal); const float a = (float) (1 - std::exp (-2 * kPi * std::min (br, sr * 0.45) / sr)); const double fm = std::sqrt (80 * br), paso = 1 / std::sqrt ((1 + fm * fm / (br * br)) * (1 + 6400 / (fm * fm))); for (int i = 0; i < N; ++i) {          // lo que se comen los filtros no acorta la cola
            largo[(size_t) i] = (float) (sr * T * (0.0213 + 0.0061 * i + 0.0013 * ((i * 7) % 5))); gan[(size_t) i] = std::min (0.9996f, std::pow (10.0f, -3 * largo[(size_t) i] / (float) sr / cola) / (float) paso * 0.9995f); lp[(size_t) i].a = a; } for (int c = 0; c < 2; ++c) { h1[c].f (150 - 30 * rcal, sr); h2[c].f (std::min (sr * 0.45, 5200 * std::pow (2.6, (double) rton)), sr, 0.6); rc[c].ajusta (rcal, std::min (sr * 0.45, (4200 + 13000 * (double) rton) * (1 - 0.45 * rcal)), 95, sr); } }
        const float dif = 0.56f + 0.14f * std::min (1.0f, tam * 1.6f), cerca = 0.85f * std::pow (1 - tam, 1.4f) * std::min (1.0f, 0.4f + cola);
        const float tp = (float) std::clamp ((double) p.pre, 0.0, 0.25) * (float) sr + 4; if (tpre < 0) tpre = tp; const float pdif = tp - tpre, ppaso = std::abs (pdif) < 0.5f ? 0.0f : std::clamp (pdif / (float) (0.10 * sr), -0.5f, 0.5f);
        // delay: cambiar el tiempo jala la cinta, no truena
        const float te = (float) (std::clamp (p.seg, 0.02, 4.1) * sr); if (teco <= 0) teco = te; const float tdif = te - teco, tpaso = std::abs (tdif) < 0.5f ? 0.0f : std::clamp (tdif / (float) (0.12 * sr), -0.6f, 0.6f); for (int c = 0; c < 2; ++c) dc[c].ajusta (0.15f + 0.85f * dcal, std::min (sr * 0.45, 1100 * std::pow (8.5, (double) dton) * (1 - 0.30 * dcal)), 90 + 50 * dcal, sr);
        const float A = -p.duck * 22, regr = 0.30f, ka = (float) std::exp (-1 / (0.006 * sr)), kc = (float) std::exp (-1 / (0.12 * sr)), kr1 = (float) std::exp (-1 / (0.022 * sr)), kr2 = (float) std::exp (-1 / (regr * sr)), kt = (float) std::exp (-1 / (7.0 * sr));
        const double t0 = tiempo, t1 = tiempo + dt; tiempo = t1; std::array<float, N> pos, pp; for (int i = 0; i < N; ++i) { const double w = 1.9 + 0.31 * i, am = (3 + 9 * mov) * e48 * std::min (1.0, 0.45 + T); const float a = largo[(size_t) i] + 14 + (float) (am * std::sin (t0 * w + fase[(size_t) i])), b = largo[(size_t) i] + 14 + (float) (am * std::sin (t1 * w + fase[(size_t) i])); pos[(size_t) i] = movAntes ? ult[(size_t) i] : a; pp[(size_t) i] = (b - pos[(size_t) i]) / (float) n; ult[(size_t) i] = b; } movAntes = true;
        auto tramo = [&] (auto f, float& v, float& ps) { v = (float) f (t0); ps = ((float) f (t1) - v) / (float) n; }; float w0, w0p, w1, w1p, f0, f0p, f1, f1p; auto cinR = [&] (double f) { return [this, f, e48] (double t) { return (420 + rcal * (70 * std::sin (2 * kPi * 0.47 * t + f) + 16 * std::sin (2 * kPi * 2.3 * t + f) + 3.5 * std::sin (2 * kPi * 7.9 * t))) * e48; }; }; tramo (cinR (0), w0, w0p); tramo (cinR (0.9), w1, w1p); auto cinD = [&] (double f) { return [this, f] (double t) { return dcal * dcal * sr * (0.00078 * std::sin (2 * kPi * 0.43 * t + f) + 0.00021 * std::sin (2 * kPi * 1.7 * t + 2 * f) + 0.000035 * std::sin (2 * kPi * 6.3 * t)); }; }; tramo (cinD (0), f0, f0p); tramo (cinD (1.3), f1, f1p);
        const float es = (float) (sr * (0.35 + 0.65 * T)), sg = 0.10f + 0.30f * dcal; static const float tl[5] = { 0.0043f, 0.0112f, 0.0189f, 0.0271f, 0.0397f }, tr[5] = { 0.0059f, 0.0097f, 0.0213f, 0.0302f, 0.0371f }, tg[5] = { 0.75f, 0.62f, -0.5f, 0.40f, -0.30f };
        float pk = 0, wk = 0, gmin = 1; uint32_t at = donde.load (std::memory_order_relaxed);
        for (int s = 0; s < n; ++s)
        {
            const float x[2] = { xl[s], xr[s] }; float D0 = 0, D1 = 0, W0 = 0, W1 = 0; const float re = rE.sig(), de = dE.sig(), fr = fb.sig(), w = an.sig(), gr = rG.sig(), gd = dG.sig();
            if (conD)
            {
                teco += tpaso; if (tpaso != 0 && (tdif > 0 ? teco > te : teco < te)) teco = te; float a = ecos[0].en (std::max (4.0f, teco + f0)), b = ecos[1].en (std::max (4.0f, teco + f1)); f0 += f0p; f1 += f1p; a = suelto[0][1].run (suelto[0][0].run (dc[0].run (a), sg), sg); b = suelto[1][1].run (suelto[1][0].run (dc[1].run (b), sg), sg); D0 = a; D1 = b; const float m = (x[0] + x[1]) * 0.5f;          // centrado: cada lado lo suyo. A lo ancho: rebota de lado a lado
                ecos[0].mete (Cinta::tan ((x[0] + (m * 1.15f - x[0]) * w) * de + (a + (b - a) * w) * fr)); ecos[1].mete (Cinta::tan (x[1] * (1 - w) * de + (b + (a - b) * w) * fr));
            }
            if (conR)
            {
                const float send = 0.30f * gd; for (int c = 0; c < 2; ++c) pre[c].mete (h2[c].lp (h1[c].hp ((x[c] + (c ? D1 : D0) * send) * re))); tpre += ppaso; if (ppaso != 0 && (pdif > 0 ? tpre > tp : tpre < tp)) tpre = tp; float a = pre[0].en (tpre), b = pre[1].en (tpre), e0 = 0, e1 = 0; if (cerca > 0.004f) for (int i = 0; i < 5; ++i) { e0 += tg[i] * (i & 1 ? pre[1] : pre[0]).en ((int) (tpre + tl[i] * es)); e1 += tg[i] * (i & 1 ? pre[0] : pre[1]).en ((int) (tpre + tr[i] * es)); }
                for (auto& z : al) a = z.run (a, dif); for (auto& z : ar) b = z.run (b, dif); a *= 0.42f; b *= 0.42f; std::array<float, N> O; float su = 0; for (int i = 0; i < N; ++i) { O[(size_t) i] = d[(size_t) i].en (pos[(size_t) i]); pos[(size_t) i] += pp[(size_t) i]; su += O[(size_t) i]; } su *= 2.0f / N; float y0 = 0, y1 = 0; for (int i = 0; i < N; ++i) { const float q = (i >> 1) & 1 ? -0.36f : 0.36f; (i & 1 ? y1 : y0) += O[(size_t) i] * q; d[(size_t) i].mete (hp[(size_t) i].hp (lp[(size_t) i].lp (O[(size_t) i] - su)) * gan[(size_t) i] + (i & 1 ? b : a)); }
                wow[0].mete (y0 + e0 * cerca * 0.45f); wow[1].mete (y1 + e1 * cerca * 0.45f); W0 = rc[0].run (wow[0].en (w0)); W1 = rc[1].run (wow[1].en (w1)); w0 += w0p; w1 += w1p;
            }
            float gz = 1, gy = 1; { const float kx = std::abs (llave.hp (p.otraPista ? (kl != nullptr ? (kl[s] + kr[s]) * 0.5f : 0.0f) : (x[0] + x[1]) * 0.5f)); ve = kx > ve ? kx + (ve - kx) * ka : kx + (ve - kx) * kc; vt = std::max (ve, std::max (0.02f, vt * kt)); const float u = std::clamp ((ve / vt - 0.05f) / 0.30f, 0.0f, 1.0f), z = p.duck > 0.005f ? u * u * (3 - 2 * u) : 0.0f; vs = z > vs ? z + (vs - z) * kr1 : z + (vs - z) * kr2; if (vs > 1e-4f) { gy = std::exp (A * vs * 0.115129f); gz = std::exp (A * vs * 0.0806f); } gmin = std::min (gmin, gy); }          // el delay se quita mas que la reverb, asi no estorba la letra
            const float gs = seco.sig(), gv = vol.sig(), q0 = W0 * gr * gz + D0 * gd * gy, q1 = W1 * gr * gz + D1 * gd * gy, l = (x[0] * gs + q0) * gv, r = (x[1] * gs + q1) * gv; wk = std::max (wk, std::abs (q0 + q1) * 0.5f); pk = std::max (pk, std::max (std::abs (l), std::abs (r))); L[s] = l; R[s] = r; vista[(size_t) (at & (kVista - 1))] = (l + r) * 0.5f; ++at;
        }
        donde.store (at, std::memory_order_relaxed); nivel = std::max (pk, nivel.load (std::memory_order_relaxed) * std::exp (-dt * 9)); mojado = std::max (wk, mojado.load (std::memory_order_relaxed) * std::exp (-dt * 5)); baja = p.duck > 0.01f ? std::clamp (std::log (gmin) / (A * 0.115129f), 0.0f, 1.0f) : 0.0f; primera = false; if (! std::isfinite (pk)) { limpia(); std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); }
    }
    double sr = 48000, tiempo = 0; std::array<Linea, N> d; std::array<float, N> largo {}, gan {}, ult {}; std::array<double, N> fase {}; std::array<Polo, N> lp, hp; std::array<Pasa, 5> al, ar; Pasa suelto[2][2]; Linea pre[2], wow[2], ecos[2]; Filtro h1[2], h2[2], llave; Cinta rc[2], dc[2]; float tam = 0.4f, cola = 2, rton = 0.5f, rcal = 0.3f, dton = 0.5f, dcal = 0.5f, teco = 0, tpre = -1, ve = 0, vt = 0.05f, vs = 0; Suave seco, rG, dG, vol, rE, dE, fb, an; bool primera = true, movAntes = false, sinR = true, sinD = true;
};
} // namespace eco
