#pragma once
#include "Piezas.h"
#include <atomic>

// Cuatro etapas en fila: de que esta hecho (Body), como se rompe (Break), como se mueve (Move) y donde vive (Air).
// Keep devuelve el golpe y la forma del sonido original; Mutate dice cuanto se transforma todo.
namespace muq
{
enum Body { bOff, Choir, Super, Glass, Wire, Bow, Ghost, Giant, Tiny, Gloss, kBody };
enum Break { rOff, Tape, Fuzz, Clip, Fold, Crush, Squash, Codec, Static, Shred, kBreak };
enum Move { mOff, Stutter, Chop, Wobble, Flutter, Tremor, Scatter, Reverse, Pump, Dive, kMove };
enum Air { aOff, Haze, Wall, Shimmer, Bloom, Echo, Smear, Wide, Grains, kAir };

struct Ajustes { int tipo[4] = {}; float cant[4] = {}; float mutate = 1, keep = 0.5f, tone = 0, mix = 1; };

class Motor
{
public:
    std::atomic<float> vEntra { 0 }, vSale { 0 }, vGolpe { 0 };
    void prepara (double r)
    {
        sr = r; const int seg = (int) r; for (int c = 0; c < 2; ++c) { cin[c].prepara (seg + 8192); mem[c].prepara (seg * 5); aire[c].prepara (seg * 3); chi[c].prepara (8192); } ven1.prepara (1024); arco.prepara (4096); roto.prepara (1024); for (int i = 0; i < 8; ++i) red[i].prepara ((int) (0.13 * r) + 2048); for (int c = 0; c < 2; ++c) for (int i = 0; i < 8; ++i) dif[c][i].prepara ((int) (0.09 * r) + 512); brillo.prepara (16384); limpia();
    }
    void limpia()
    {
        for (int c = 0; c < 2; ++c) { cin[c].limpia(); mem[c].limpia(); aire[c].limpia(); chi[c].limpia(); os[c].limpia(); for (auto& d : dif[c]) d.limpia(); for (auto& u : uno[c]) u.limpia(); for (auto& v : svf[c]) v.limpia(); } ven1.limpia(); arco.limpia(); roto.limpia(); for (auto& d : red) d.limpia(); brillo.limpia(); for (auto& u : amor) u.limpia(); for (auto& f : lleva) f = 0;
        eD = eW = rapD = lenD = 0; nivE = nivS = 0; ajusta = 1; for (auto& c : comp) c = 0; pone = q; iniciado = false; std::fill (std::begin (magA), std::end (magA), 0.0f); std::fill (std::begin (guarda), std::end (guarda), 0.0f); for (auto& g : granos) g = {};
    }
    void ajustaA (const Ajustes& a) { q = a; }
    void process (float* const* x, int canales, int n, double bpm, double ppq, bool va)
    {
        if (! iniciado) { iniciado = true; sigue = q; pone = q; pos = 0; } if (va) pos = ppq; const double paso = bpm / 60 / sr; seisN = (float) (0.25 / paso); float pe = 0, ps = 0, pg = 0;
        for (int i = 0; i < n; ++i)
        {
            if ((i & 15) == 0) cuadra(); float l = x[0][i], r = canales > 1 ? x[1][i] : l; if (! std::isfinite (l) || ! std::isfinite (r)) l = r = 0; const float dl = l, dr = r; mut += (sigue.mutate - mut) * 0.0008f; mez += (sigue.mix - mez) * 0.0008f; keep += (sigue.keep - keep) * 0.0008f; for (int e = 0; e < 4; ++e) can[e] += (sigue.cant[e] * sigue.mutate * cambia[e] - can[e]) * 0.0012f;
            cin[0].mete (l); cin[1].mete (r); const float in = std::max (std::abs (dl), std::abs (dr)); rapD += (in - rapD) * (in > rapD ? kRap : kSue); lenD += (in - lenD) * kLen; const float golpe = cl ((rapD - lenD * 1.15f) / (rapD + 1e-5f), 0, 1); pg = std::max (pg, golpe * rapD);

            cuerpo (l, r); rompe (l, r);
            // Keep: la forma del original (como sube y como se apaga)
            const float w = std::max (std::abs (l), std::abs (r)); eD += (in - eD) * (in > eD ? kSube : kBaja); eW += (w - eW) * (w > eW ? kSube : kBaja); const float activo = std::min (1.0f, (can[0] + can[1]) * 6); { float g = (eD + 2e-5f) / (eW + 2e-5f); g = cl (g, 0, 4); const float kk = keep * activo * (sigue.tipo[1] == Squash || sigue.tipo[0] == Gloss ? 0.45f : sigue.tipo[0] == Bow ? 0.7f : 1.0f); g = 1 + (g - 1) * kk; l *= g; r *= g; const float t = golpe * kk * 0.85f; l += (dl - l) * t; r += (dr - r) * t; }
            // que todo quede al mismo volumen que entro
            { const float a = pre (dl + dr, 0), b = pre (l + r, 1); nivE += (a * a - nivE) * kNiv; nivS += (b * b - nivS) * kNiv; if ((i & 31) == 0 && nivE > 1e-7f) meta = cl (std::sqrt (nivE / (nivS + 1e-9f)), 0.08f, 6); ajusta += (meta - ajusta) * 0.0004f; const float g = 1 + (ajusta - 1) * activo; l *= g; r *= g; }
            mueve (l, r); tono (l, r); ambiente (l, r); l = techo (l); r = techo (r);
            const float m = mez * std::min (1.0f, mut * 12); l = dl + (l - dl) * m; r = dr + (r - dr) * m; x[0][i] = l; if (canales > 1) x[1][i] = r; else x[0][i] = m > 0 ? 0.5f * (l + r) : l; pe = std::max (pe, in); ps = std::max (ps, std::max (std::abs (l), std::abs (r))); pos += paso;
        }
        vEntra = std::max (pe, vEntra.load() * 0.8f); vSale = std::max (ps, vSale.load() * 0.8f); vGolpe = std::max (pg, vGolpe.load() * 0.8f);
    }

private:
    Ajustes q, sigue, pone; double sr = 48000, pos = 0; bool iniciado = false; float mut = 1, mez = 1, keep = 0.5f, can[4] {}, cambia[4] { 1, 1, 1, 1 }, seisN = 6000, kRap = 0, kSue = 0, kLen = 0, kSube = 0, kBaja = 0, kNiv = 0, eD = 0, eW = 0, rapD = 0, lenD = 0, nivE = 0, nivS = 0, ajusta = 1, meta = 1, prz[2] {};
    Cinta cin[2], mem[2], aire[2], chi[2], red[8], dif[2][8], brillo; Ventanas ven1, arco, roto; Por4 os[2]; Uno uno[2][12], amor[8]; Svf svf[2][12]; Tono ton[2][8], tbr; float lleva[24] {}, comp[12] {}, magA[4100] {}, guarda[16] {}; Azar az1; double lfo[8] {}; struct Grano { float d = 0, r = 1, t = 0, dur = 0, pan = 0; }; std::array<Grano, 14> granos {}; int espera = 0;
    static float techo (float x) { const float a = std::abs (x); if (a < 0.8f) return x; const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f); return x < 0 ? -y : y; }
    float pre (float x, int c) { const float y = x - 0.82f * prz[c]; prz[c] = x; return y * 1.6f + x * 0.25f; }
    float coef (float ms) const { return 1 - std::exp (-1000.0f / (ms * (float) sr)); }
    void cuadra()                                                                   // cada 16 muestras: si cambia un tipo, la etapa baja, cambia y vuelve a subir
    {
        kRap = coef (0.6f); kSue = coef (28); kLen = coef (45); kSube = coef (1.5f); kBaja = coef (45); kNiv = coef (350); sigue.mutate = q.mutate; sigue.keep = q.keep; sigue.mix = q.mix; sigue.tone += (q.tone - sigue.tone) * 0.02f;
        for (int e = 0; e < 4; ++e) { sigue.cant[e] = q.cant[e]; if (q.tipo[e] != sigue.tipo[e]) { cambia[e] = 0; if (can[e] < 0.002f) { sigue.tipo[e] = q.tipo[e]; renueva (e); } } else if (calla[e] > 0) { calla[e] -= 16; cambia[e] = 0; } else cambia[e] = 1; }
        filtros();
    }
    float largoG[4] { 9000, 9000, 9000, 9000 }; int calla[4] {}; float rampa = 1; bool dormida (int e) const { return calla[e] <= 0 && sigue.cant[e] * sigue.mutate < 0.0005f; } void renueva (int e) { const int t = sigue.tipo[e]; calla[e] = e == 0 ? (t == Bow ? 6000 : t >= Giant ? 1600 : t == Choir || t == Glass ? 600 : 0) : e == 1 && (t == Codec || t == Static) ? 1600 : 0; if (e == 0) for (int k = 0; k < 4; ++k) { lleva[4 + k] = (k & 1 ? 0.5f : 0.0f) + (k > 1 ? 0.13f : 0.0f); largoG[k] = (0.16f + 0.26f * sigue.cant[0] * sigue.mutate) * (float) sr; } if (e == 2) paM = Paso(); if (e == 3) rampa = 0; for (int c = 0; c < 2; ++c) { if (e == 0) { for (int i = 0; i < 6; ++i) { svf[c][i].limpia(); uno[c][i].limpia(); } chi[c].limpia(); } if (e == 1) os[c].limpia(); if (e == 3) { aire[c].limpia(); for (auto& d : dif[c]) d.limpia(); } } if (e == 0) { ven1.limpia(); arco.limpia(); std::fill (std::begin (magA), std::end (magA), 0.0f); } if (e == 1) roto.limpia(); if (e == 3) { for (auto& d : red) d.limpia(); for (auto& u : amor) u.limpia(); brillo.limpia(); } }
    float gira (int i, float hz) { lfo[i] += hz / sr; if (lfo[i] >= 1) lfo[i] -= 1; return (float) lfo[i]; }
    static void mezcla (float& l, float& r, float wl, float wr, float a) { l += (wl - l) * a; r += (wr - r) * a; }
    float ruido() { return az1.pm(); }

    //==== Body: de que esta hecho ===============================================
    void cuerpo (float& l, float& r)
    {
        const float a = can[0]; if ((a < 0.0005f && dormida (0)) || sigue.tipo[0] == bOff) return; const float v60 = 0.06f * (float) sr; float wl = 0, wr = 0; const float llena = std::min (1.0f, a * 1.6f);
        switch (sigue.tipo[0])
        {
            case Super:                                                             // siete copias desafinadas, mas octavas
            {
                static constexpr float ce[6] = { -19, 13, -7, 8, -12, 21 }; for (int i = 0; i < 6; ++i) { const int c = i & 1; const float s = ton[c][i / 2].lee (cin[c], std::exp2 (ce[i] * (0.35f + 0.9f * a) / 1200), v60, 40 + 90 * (float) i); (c ? wr : wl) += s * 0.62f; (c ? wl : wr) += s * 0.16f; } const float oc = a * a * 0.42f; wl += ton[0][3].lee (cin[0], 2.004f, v60 * 0.6f) * oc; wr += ton[1][3].lee (cin[1], 1.996f, v60 * 0.6f) * oc; wl += l * 0.35f; wr += r * 0.35f; const float g = 1 + 2.2f * a; wl = tanhx (wl * g) / (1 + 0.8f * a); wr = tanhx (wr * g) / (1 + 0.8f * a); break;
            }
            case Glass:                                                             // la nota se vuelve campana: octavas de arriba que quedan sonando
            {
                for (int c = 0; c < 2; ++c) { float h = ton[c][0].lee (cin[c], c ? 2.003f : 1.997f, v60 * 0.55f) * 0.9f + ton[c][1].lee (cin[c], 2.9966f, v60 * 0.5f, 50) * 0.40f + ton[c][2].lee (cin[c], c ? 3.99f : 4.01f, v60 * 0.4f, 90) * 0.55f; h = uno[c][0].hp (h); float s = h; const float z = chi[c].hace ((c ? 0.0313f : 0.0291f) * (float) sr); const float fb = s + z * 0.62f; chi[c].mete (fb); s = 0.75f * s + 0.5f * z; (c ? wr : wl) = s * 1.25f + (c ? r : l) * (1 - 0.75f * a); } break;
            }
            case Wire:                                                              // el sonido se modula a si mismo: metal electrico afinado
            {
                for (int c = 0; c < 2; ++c) { const float s = c ? r : l; auto& e = lleva[c]; e += (std::abs (s) - e) * (std::abs (s) > e ? kRap : kSue); const float m = uno[c][0].lp (s / (e + 0.02f)), d = 3 + (0.00075f + 0.0011f * a) * (float) sr * a * (1.05f + cl (m, -1, 1)); float y = cin[c].fina (d); y = y + 0.55f * a * (y * cl (m, -1, 1)); const float hp = uno[c][1].hp (y); (c ? wr : wl) = y * 0.85f + hp * a * 0.9f; } break;
            }
            case Choir:                                                             // garganta: vocales que se mueven despacio
            {
                static constexpr float F[4][4] = { { 760, 1250, 2700, 3500 }, { 440, 1950, 2650, 3500 }, { 460, 830, 2700, 3400 }, { 320, 700, 2500, 3300 } }; const float t = gira (0, 0.11f) * 4 + eD * 1.5f, u = t - 4 * std::floor (t / 4); const int v = (int) u & 3, s2 = (v + 1) & 3; const float m = suave (u - (float) (int) u);
                for (int c = 0; c < 2; ++c) { float s = ton[c][0].lee (cin[c], c ? 1.0055f : 0.9945f, v60, 30) + ton[c][1].lee (cin[c], c ? 0.9915f : 1.0085f, v60, 170) + 0.8f * (c ? r : l); s = tanhx (s * 3.2f); const float br = s + ruido() * 0.10f * std::min (1.0f, eD * 5); float o = 0; for (int k = 0; k < 4; ++k) { if (((cuentaF + k) & 15) == 0) svf[c][k].pon (F[v][k] + (F[s2][k] - F[v][k]) * m + (c ? 25.0f : -25.0f), k == 0 ? 5.0f : 9.0f, sr); svf[c][k].pasa (br); o += svf[c][k].band * (k == 0 ? 0.42f : k == 1 ? 0.22f : k == 2 ? 0.10f : 0.06f); } (c ? wr : wl) = o + (c ? r : l) * 0.25f * (1 - a); } ++cuentaF; break;
            }
            case Bow:                                                               // se congela el color y sube despacio: el piano se vuelve cuerdas
            {
                wl = l; wr = r; arco.pasa (wl, wr, [&] (float* re, float* im, int N) { const float baja = 0.94f + 0.05f * a; for (int k = 0; k <= N / 2; ++k) { float ar, ai, br, bi; parte (re, im, N, k, ar, ai, br, bi); float ml = std::sqrt (ar * ar + ai * ai), mr = std::sqrt (br * br + bi * bi); auto& A = magA[(size_t) k]; auto& B = magA[(size_t) (2050 + k)]; A += (ml - A) * (ml > A ? 0.30f : 1 - baja); B += (mr - B) * (mr > B ? 0.30f : 1 - baja); const float lib = std::min (1.0f, 0.55f + a), f1 = az1() * kTau, f2 = f1 + (az1() - 0.5f) * 2.4f; ml = ml * (1 - lib) + A * lib; mr = mr * (1 - lib) + B * lib; const float br2 = 1 + 0.6f * (float) k / (float) N * 8; junta (re, im, N, k, ml * br2 * std::cos (f1), ml * br2 * std::sin (f1), mr * br2 * std::cos (f2), mr * br2 * std::sin (f2)); } }); break;
            }
            case Ghost:                                                             // granos al reves, en la misma nota
            {
                const float T = (0.16f + 0.26f * a) * (float) sr; for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) { auto& g = lleva[4 + c * 2 + k]; auto& Tg = largoG[c * 2 + k]; g += 1 / Tg; if (g >= 1) { g -= 1; Tg = T; } const float s = std::sin (kPi * g); (c ? wr : wl) += cin[c].fina (cl (2 * g * Tg + 2, 2, (float) cin[c].mask - 8)) * s * s * 1.2f; } const float sat = 1.6f; wl = tanhx (wl * sat) / 1.3f; wr = tanhx (wr * sat) / 1.3f; break;
            }
            default:                                                                // Giant, Tiny y Gloss: tocan el espectro sin mover las notas
            {
                wl = l; wr = r; const int t = sigue.tipo[0]; ven1.pasa (wl, wr, [&] (float* re, float* im, int N) { espectro (re, im, N, t, a); }); if (t == Giant) { wl += ton[0][5].lee (cin[0], 0.5f, v60 * 1.3f) * 0.75f * a; wr += ton[1][5].lee (cin[1], 0.5f, v60 * 1.3f) * 0.75f * a; } break;
            }
        }
        mezcla (l, r, wl, wr, llena);
    }
    int cuentaF = 0; float ma[1026] {}, en[1026] {}, ac[1027] {};
    void espectro (float* re, float* im, int N, int tipo, float a)
    {
        const int M = N / 2; for (int k = 0; k <= M; ++k) { float ar, ai, br, bi; parte (re, im, N, k, ar, ai, br, bi); ma[k] = std::sqrt (0.5f * (ar * ar + ai * ai + br * br + bi * bi)) + 1e-6f; } ac[0] = 0; for (int k = 0; k <= M; ++k) ac[k + 1] = ac[k] + ma[k]; for (int k = 0; k <= M; ++k) { const int w = 4 + k / 9, lo = std::max (0, k - w), hi = std::min (M, k + w); en[k] = (ac[hi + 1] - ac[lo]) / (float) (hi - lo + 1); }
        float top = 1e-6f; for (int k = 0; k <= M; ++k) top = std::max (top, en[k]); const float raz = tipo == Tiny ? std::exp2 (1.15f * a) : std::exp2 (-0.95f * a);
        for (int k = 0; k <= M; ++k) { float g; if (tipo == Gloss) { const float sub = top * 0.22f / (1 + 0.006f * (float) k); g = std::pow (cl (sub / (ma[k] + sub * 0.03f), 0.15f, 24), 0.62f * a); if (ma[k] < top * 0.0012f) g *= ma[k] / (top * 0.0012f); } else { const float f = cl ((float) k / raz, 0, (float) M); const int i = std::min (M - 1, (int) f); const float e = en[i] + (en[i + 1] - en[i]) * (f - (float) i); g = cl (e / (en[k] + top * 2e-4f), 0.02f, 40); } re[k] *= g; im[k] *= g; if (k > 0 && k < M) { re[N - k] *= g; im[N - k] *= g; } }
    }

    //==== Break: como se rompe ==================================================
    void rompe (float& l, float& r)
    {
        const float a = can[1]; if ((a < 0.0005f && dormida (1)) || sigue.tipo[1] == rOff) return; float w[2] = { l, r }; const float mz = std::min (1.0f, a * 2.2f);
        switch (sigue.tipo[1])
        {
            case Tape: { const float g = 1.5f + 7 * a; for (int c = 0; c < 2; ++c) { float s = w[c]; const float b = uno[c][6].lp (s); s = s + 0.6f * b; s = os[c].pasa (s, [g] (float x) { return tanhx (x * g + 0.18f) - 0.178f; }); s += ruido() * 0.075f * eD * a; w[c] = uno[c][7].lp (s) * 0.8f; } break; }
            case Fuzz: { const float g = 4 + 90 * a * a; for (int c = 0; c < 2; ++c) { float s = uno[c][6].hp (w[c]) + 0.3f * w[c]; s = os[c].pasa (s, [g] (float x) { float y = tanhx (x * g); y = y > 0 ? y * 0.95f : tanhx (y * 1.8f) * 0.8f; return tanhx (y * 2.5f + 0.25f) - 0.24f; }); s = uno[c][7].lp (s); w[c] = uno[c][8].hp (s) * 0.55f; } break; }
            case Clip: { const float g = 1.5f + 22 * a; for (int c = 0; c < 2; ++c) { const float s = w[c] + 0.8f * uno[c][6].hp (w[c]); w[c] = os[c].pasa (s, [g] (float x) { x *= g; const float y = cl (x, -1, 1); return 0.9f * y + 0.1f * std::sin (x * 1.3f); }) * 0.6f; } break; }
            case Fold: { const float g = 1 + 9 * a; for (int c = 0; c < 2; ++c) { auto& e = lleva[8 + c]; const float m = std::abs (w[c]); e += (m - e) * (m > e ? kRap : kSue); const float nz = 0.30f / (e + 0.05f); w[c] = os[c].pasa (w[c] * (1 + (nz - 1) * 0.6f), [g] (float x) { return std::sin (x * g * 2.2f) * 0.8f; }) * (0.12f + e) * 1.4f; w[c] = uno[c][8].hp (w[c]); } break; }
            case Crush: { const float pasoR = 1 + a * a * 22 * (float) (sr / 48000), nb = std::exp2 (11 - 8.4f * std::sqrt (a)); for (int c = 0; c < 2; ++c) { auto& f = lleva[10 + c]; f += 1 / pasoR; if (f >= 1) { f -= 1; auto& e = guarda[c + 4]; e = std::max (std::abs (w[c]), e * 0.9995f); const float n = e + 0.03f; guarda[c] = std::round (w[c] / n * nb) / nb * n; } w[c] = guarda[c]; } break; }
            case Squash:                                                            // sube lo bajito y aplasta lo fuerte, en tres zonas
            {
                for (int c = 0; c < 2; ++c) { const float b = uno[c][6].lp (w[c]), resto = w[c] - b, md = uno[c][7].lp (resto), hi = resto - md; const float z[3] = { b, md, hi }; float s = 0; for (int k = 0; k < 3; ++k) { auto& e = comp[c * 3 + k]; const float m = std::abs (z[k]); e += (m - e) * (m > e ? kRap * 0.5f : kSue * 0.45f); const float ob = k == 0 ? 0.20f : k == 1 ? 0.17f : 0.11f; const float g = cl (std::pow (ob / (e + 0.0011f), 0.78f * a), 0.1f, 30) * cl (e / 0.0004f, 0, 1); s += z[k] * g; } w[c] = tanhx (s * 1.2f) * 0.9f; } break;
            }
            case Codec:                                                             // un mp3 malisimo: se quedan pocas piezas y brincan
            {
                roto.pasa (w[0], w[1], [&] (float* re, float* im, int N) { const int M = N / 2; float top = 1e-6f; for (int k = 1; k < M; ++k) top = std::max (top, re[k] * re[k] + im[k] * im[k]); top = std::sqrt (top); const float um = top * (0.004f + 0.075f * a * a), corte = (float) M * (1 - 0.62f * a); ++vuelta; for (int k = 0; k <= M; ++k) { const float m = std::sqrt (re[k] * re[k] + im[k] * im[k]); const int zona = (int) (std::log2 ((float) k + 1) * 3.4f); float g = m < um * (0.5f + 1.2f * az (zona, vuelta / 3)) ? 0.0f : 1.0f; if ((float) k > corte) g = 0; if (k > 6 && az (zona + 40, vuelta / 2) < 0.30f * a) g = 0; const float pasoQ = top * 0.09f * a; if (g > 0 && k > 3) g = std::max (1.0f, std::round (m / (pasoQ + 1e-9f))) * pasoQ / (m + 1e-9f) * a + (1 - a); g = std::min (g, 6.0f); re[k] *= g; im[k] *= g; if (k > 0 && k < M) { re[N - k] *= g; im[N - k] *= g; } } }); break;
            }
            case Static:                                                            // el mismo acorde, pero hecho de arena
            {
                const float ol = w[0], orr = w[1]; roto.pasa (w[0], w[1], [&] (float* re, float* im, int N) { const int M = N / 2; for (int k = 0; k <= M; ++k) { float ar, ai, br, bi; parte (re, im, N, k, ar, ai, br, bi); const float hf = 1 + 5.0f * (float) k / (float) M, ml = std::sqrt (ar * ar + ai * ai) * hf, mr = std::sqrt (br * br + bi * bi) * hf, f1 = az1() * kTau, f2 = az1() * kTau; junta (re, im, N, k, ml * std::cos (f1), ml * std::sin (f1), mr * std::cos (f2), mr * std::sin (f2)); } }); const float s1 = w[0], s2 = w[1], br = std::sqrt (std::max (0.0f, 1 - a * 0.8f)); w[0] = tanhx (s1 * 2.2f) * a + ol * br; w[1] = tanhx (s2 * 2.2f) * a + orr * br; break;
            }
            case Shred:                                                             // huequitos rapidisimos, como un cable que falla
            {
                for (int c = 0; c < 2; ++c) { auto& t = guarda[8 + c]; auto& g = guarda[10 + c]; auto& m = guarda[12 + c]; if (--t <= 0) { const float u = az1(); m = az1() < 0.18f + 0.42f * a ? az1() * 0.12f : 1 + az1() * 0.5f * a; t = (float) sr * (0.0009f + 0.011f * u * u); } g += (m - g) * 0.07f; w[c] = tanhx (w[c] * g * (1 + 3 * a)) / (1 + a); } break;
            }
            default: break;
        }
        mezcla (l, r, w[0], w[1], mz);
    }
    int vuelta = 0;

    //==== Move: como se mueve ===================================================
    void mueve (float& l, float& r)
    {
        mem[0].mete (l); mem[1].mete (r); const float a = can[2]; if (a < 0.0005f || sigue.tipo[2] == mOff) return; const double d16 = pos * 4; const auto n16 = (int) std::floor (d16); const float f16 = (float) (d16 - n16); const float mx = std::min (1.0f, a * 3); auto borde = [&] (float t, float largo) { const float f = 0.0018f * (float) sr; return std::min ({ 1.0f, t / f, (largo - t) / f }); }; float wl = l, wr = r; const float fd = 0.0018f * (float) sr; auto vivo = [&] (bool antes, bool luego, float t, float largo) { float g = 1; if (antes) g = std::min (g, t / fd); if (luego) g = std::min (g, (largo - t) / fd); g = std::max (0.0f, g); wl *= g; wr *= g; };
        switch (sigue.tipo[2])
        {
            case Stutter: { const int e = (n16 & ~1), oct = e / 2; marca (oct, a, [] (int k, float x) { return az (k, 11) <= 0.20f + 0.66f * x; }); const float am = paM.a, t = ((float) (n16 - e) + f16) * seisN; if (! paM.va) { vivo (paM.antes, false, t, seisN * 2); break; } const float u = az (oct, 12) + 0.35f * am; const float largo = seisN * (u < 0.45f ? 1.0f : u < 0.85f ? 0.5f : u < 1.1f ? 0.25f : 0.125f); if (t < largo) { vivo (paM.antes, true, t, largo); break; } const int k = (int) (t / largo); const float tt = t - (float) k * largo, raz = az (oct, 13) < 0.28f * am ? 2.0f : 1.0f; const float d = std::max (2.0f, t - tt * raz), g = std::max (0.0f, borde (tt, largo)); wl = mem[0].fina (d) * g; wr = mem[1].fina (d) * g; break; }
            case Chop: { static constexpr int pat[4] = { 0b1011011010110110, 0b1101101101011011, 0b1010110110101101, 0b1011101010111010 }; const int c = (n16 >> 4) & 3; const bool on = (pat[(size_t) (a > 0.66f ? c : a > 0.33f ? (c & 1) : 0)] >> (15 - (n16 & 15))) & 1; auto& g = lleva[12]; const float meta2 = on && f16 < 0.82f ? 1.0f : 1 - std::min (1.0f, a * 1.5f); g += (meta2 - g) * coefC; const float gg = g * (1 + 0.35f * a); wl *= gg; wr *= gg; break; }
            case Wobble: { const float f = (float) (pos * 2 - std::floor (pos * 2)), tri = 0.5f - 0.5f * std::cos (kTau * f); for (int c = 0; c < 2; ++c) { if ((cuentaM & 15) == 0) svf[c][8].pon (std::min (15000.0f, 180 * std::exp2 (tri * 5.6f + (1 - a) * 2)), 0.8f + 3.4f * a, sr); const float s = c ? r : l; (c ? wr : wl) = tanhx (svf[c][8].pasa (s) * 1.3f) * (0.77f - 0.27f * a); } ++cuentaM; break; }
            case Flutter: { const float s = 0.5f + 0.5f * std::sin (kTau * gira (1, 0.63f)), u = std::sin (kTau * gira (2, 7.3f)); auto& z = lleva[13]; z += (ruido() - z) * 0.00025f; const float d = (0.002f + a * a * 0.0085f * s + a * 0.00035f * (1 + u) + a * 0.05f * std::abs (z)) * (float) sr + 4; wl = mem[0].fina (d); wr = mem[1].fina (d * 1.04f + 6); auto& h = lleva[14]; if (az1() < 0.00004f * a) h = 1; h *= 0.9997f; auto& hs = lleva[19]; hs += (h - hs) * 0.004f; const float g = 1 - 0.75f * hs * a; wl *= g; wr *= g; break; }
            case Tremor: { const float f = gira (3, 17 + 46 * a), g1 = 0.5f + 0.5f * std::sin (kTau * f), g2 = 0.5f + 0.5f * std::sin (kTau * f + 1.6f); const float p = std::min (1.0f, a * 1.2f); wl *= 1 - p * g1; wr *= 1 - p * g2; wl *= 1.3f; wr *= 1.3f; break; }
            case Scatter: { marca (n16, a, [] (int k, float x) { return az (k, 21) <= 0.15f + 0.75f * x; }); const float am = paM.a, t = f16 * seisN; if (! paM.va) { vivo (paM.antes, paM.luego, t, seisN); break; } const int atras = 1 + (int) (az (n16, 22) * (2 + 5 * am)); const float u = az (n16, 23); const float raz = u < 0.22f * am ? 2.0f : u < 0.34f * am ? 0.5f : 1.0f; const float base = (float) atras * seisN + t, d = std::max (2.0f, base - t * raz), g = std::max (0.0f, borde (t, seisN)); wl = mem[0].fina (std::min (d, (float) mem[0].mask - 8)) * g; wr = mem[1].fina (std::min (d, (float) mem[1].mask - 8)) * g; break; }
            case Reverse: { const auto nb = (int) std::floor (pos); marca (nb, a, [] (int k, float x) { return az (k, 31) <= 0.25f + 0.75f * x; }); const float t = (float) (pos - nb) * seisN * 4, L = seisN * 4; if (! paM.va) { vivo (paM.antes, paM.luego, t, L); break; } const float d = std::min (2 * t + 2, (float) mem[0].mask - 8), g = std::max (0.0f, borde (t, L)); wl = mem[0].hace (d) * g; wr = mem[1].hace (d) * g; break; }
            case Pump: { const float f = (float) (pos - std::floor (pos)), g = 1 - std::min (1.0f, a * 1.15f) * (1 - suave (f / 0.62f)) * std::min (1.0f, f * 60); const float gg = g * (1 + 0.45f * a); wl *= gg; wr *= gg; break; }
            case Dive: { const auto nb = (int) std::floor (pos * 0.5); const float t = (float) (pos * 0.5 - nb); marca (nb, a, [] (int k, float x) { return az (k, 41) <= 0.35f + 0.65f * x; }); const float am = paM.a; if (! paM.va || t < 0.5f) { vivo (paM.antes, false, t * seisN * 8, seisN * 8); break; } const float u = (t - 0.5f) * 2, L = seisN * 4, caida = 0.45f + 0.55f * am, d = std::min (u * u * 0.5f * caida * L + 2, (float) mem[0].mask - 8), g = std::min (1.0f, (1 - u) * L / (0.004f * (float) sr)); wl = mem[0].fina (d) * g; wr = mem[1].fina (d) * g; break; }
            default: break;
        }
        mezcla (l, r, wl, wr, mx);
    }
    struct Paso { int n = -1000000; bool ya = false, antes = false, va = false, luego = false; float a = 0, aL = 0; } paM;
    template <class F> void marca (int n, float a, F&& si)                           // se decide un paso antes: mover la perilla no corta a la mitad
    {
        auto& p = paM; if (n == p.n) return; if (n == p.n + 1) { p.antes = p.va; p.va = p.luego; p.a = p.aL; } else { p.antes = true; p.va = p.ya && si (n, a); p.a = a; } p.luego = si (n + 1, a); p.aL = a; p.n = n; p.ya = true;
    }
    int cuentaM = 0; float coefC = 0.012f;

    void tono (float& l, float& r) { const float t = sigue.tone; if (std::abs (t) < 0.004f) return; for (int c = 0; c < 2; ++c) { float& s = c ? r : l; if (t < 0) { uno[c][9].frec (18000 * std::exp2 (t * 5.2f), sr); s = uno[c][9].lp (s); uno[c][10].frec (220, sr); s += uno[c][10].lp (s) * -t * 0.5f; } else { uno[c][9].frec (900, sr); const float h = uno[c][9].hp (s); s = (s - h) * (1 - 0.6f * t) + h * (1 + 1.1f * t); } } }

    //==== Air: donde vive =======================================================
    static void had (float* v) { for (int s = 4; s > 0; s >>= 1) for (int i = 0; i < 8; i += 2 * s) for (int j = i; j < i + s; ++j) { const float a = v[j], b = v[j + s]; v[j] = a + b; v[j + s] = a - b; } for (int i = 0; i < 8; ++i) v[i] *= 0.35355339f; }
    void sala (float l, float r, float dura, float luz, float shim, float& ol, float& orr)
    {
        static constexpr float D[8] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.0533f, 0.0613f, 0.0719f, 0.0797f }; float v[8]; const float mo = kTau * gira (4, 0.41f); for (int i = 0; i < 8; ++i) { const float d = (D[i] + 0.0006f * std::sin (mo + (float) i * 0.8f)) * (float) sr; amor[i].frec (luz, sr); v[i] = amor[i].lp (red[i].hace (d)); } ol = v[0] - v[2] + v[4] - v[6]; orr = v[1] - v[3] + v[5] - v[7]; had (v); float sh = 0; if (shim > 0) { brillo.mete (0.25f * (ol + orr)); sh = tbr.lee (brillo, 2.0f, 0.07f * (float) sr) * shim; }
        for (int i = 0; i < 8; ++i) { const float g = std::pow (0.001f, D[i] / dura) * (shim > 0 ? 0.96f : 1.0f); red[i].mete (v[i] * g + ((i & 1) ? r : l) * 0.36f + tanhx (sh) * ((i & 3) == 1 ? -0.10f : (i & 3) == 2 ? 0.10f : 0.0f)); }
        for (int c = 0; c < 2; ++c) { float& s = c ? orr : ol; s *= 0.55f; }
    }
    void ambiente (float& l, float& r)
    {
        const float a = can[3]; if (a < 0.0005f || sigue.tipo[3] == aOff) return; float wl = 0, wr = 0, seco = 1 - 0.35f * a; rampa += (1 - rampa) * 0.0012f; const float el = l * rampa, er = r * rampa;
        switch (sigue.tipo[3])
        {
            case Haze: sala (el, er, 1.2f + 5 * a, 5200, 0, wl, wr); break;
            case Wall: { sala (el, er, 1.0f + 3 * a, 7000, 0, wl, wr); const float g = 3 + 11 * a; wl = uno[0][11].lp (tanhx (wl * g)) * 0.17f; wr = uno[1][11].lp (tanhx (wr * g)) * 0.17f; const float e = std::min (1.0f, eD * 9 + lleva[15]); lleva[15] = std::max (lleva[15] * 0.99997f, std::min (0.8f, eD * 6)); wl *= e; wr *= e; seco = 1 - 0.5f * a; break; }
            case Shimmer: sala (el, er, 2 + 4 * a, 8500, 0.5f + 0.7f * a, wl, wr); wl *= 0.85f; wr *= 0.85f; break;
            case Bloom: { sala (el, er, 1.5f + 5 * a, 6000, 0, wl, wr); auto& e = lleva[16]; const float m = std::max (std::abs (l), std::abs (r)); e += (m - e) * (m > e ? kRap : kSue * 0.15f); const float g = 1 / (1 + 14 * e); wl *= g * 2.3f; wr *= g * 2.3f; seco = 1 - 0.55f * a; break; }
            case Echo: { const float d = std::min (seisN * 3, (float) aire[0].mask - 64); const float x = aire[0].hace (d * (1 + 0.0008f * std::sin (kTau * gira (5, 0.7f)))), y = aire[1].hace (d); wl = x; wr = y; const float fb = 0.35f + 0.42f * a; uno[0][11].frec (4200, sr); uno[1][11].frec (4200, sr); aire[0].mete (tanhx (uno[0][11].lp (y) * fb * 1.15f + 0.5f * (el + er))); aire[1].mete (tanhx (uno[1][11].lp (x) * fb * 1.15f)); wl *= 0.75f * a + 0.1f; wr *= 0.75f * a + 0.1f; l = l * seco + wl; r = r * seco + wr; return; }
            case Smear: { for (int c = 0; c < 2; ++c) { static constexpr float D[8] = { 0.0047f, 0.0071f, 0.0113f, 0.0179f, 0.0263f, 0.0371f, 0.0523f, 0.0719f }; float s = c ? er : el; for (int i = 0; i < 8; ++i) { const float g = 0.62f, z = dif[c][i].hace (D[i] * (c ? 1.043f : 1) * (0.35f + 0.65f * a) * (float) sr), v = s - g * z; dif[c][i].mete (v); s = z + g * v; } (c ? wr : wl) = s; } wl *= 1.25f; wr *= 1.25f; l += (wl - l) * std::min (1.0f, a * 1.3f); r += (wr - r) * std::min (1.0f, a * 1.3f); return; }
            case Wide: { aire[0].mete (el); aire[1].mete (er); const float v = 0.045f * (float) sr; wl = ton[0][6].lee (aire[1], std::exp2 (-11 * a / 1200 - 0.002f), v, 0.007f * (float) sr); wr = ton[1][6].lee (aire[0], std::exp2 (11 * a / 1200 + 0.002f), v, 0.011f * (float) sr); const float hl = wl - 0.5f * wr, hr = wr - 0.5f * wl; l = l * (1 - 0.25f * a) + hl * 0.85f * a; r = r * (1 - 0.25f * a) + hr * 0.85f * a; return; }
            case Grains:
            {
                aire[0].mete (el + 0.30f * lleva[17]); aire[1].mete (er + 0.30f * lleva[18]); if (--espera <= 0) { espera = (int) ((0.045f - 0.028f * a + 0.03f * az1()) * (float) sr); for (auto& g : granos) if (g.dur <= 0) { g.dur = (0.05f + 0.17f * az1()) * (float) sr; g.t = 0; g.d = (0.02f + az1() * (0.10f + 0.50f * a)) * (float) sr; const float u = az1(); g.r = u < 0.32f ? 2.0f : u < 0.44f ? 0.5f : u < 0.60f ? -1.0f : 1.0f; if (g.r > 1) g.d += g.dur * 1.05f; g.pan = az1(); break; } }
                for (auto& g : granos) if (g.dur > 0) { const float s = std::sin (kPi * g.t / g.dur), d = cl (g.d + g.t * (1 - g.r), 2, (float) aire[0].mask - 8), z = s * s; wl += aire[0].fina (d) * z * (1 - 0.8f * g.pan); wr += aire[1].fina (d) * z * (0.2f + 0.8f * g.pan); if (++g.t >= g.dur) g.dur = 0; } wl *= 0.62f; wr *= 0.62f; lleva[17] = tanhx (wl); lleva[18] = tanhx (wr); seco = 1 - 0.5f * a; break;
            }
            default: break;
        }
        l = l * seco + wl * a; r = r * seco + wr * a;
    }
    void filtros() { for (int c = 0; c < 2; ++c) { const int b = sigue.tipo[0], t = sigue.tipo[1]; uno[c][0].frec (b == Glass ? 700.0f : 1500.0f, sr); uno[c][1].frec (1800, sr); if (t == Tape) { uno[c][6].frec (160, sr); uno[c][7].frec (11000 - 7000 * can[1], sr); } if (t == Fuzz) { uno[c][6].frec (240, sr); uno[c][7].frec (5200, sr); uno[c][8].frec (70, sr); } if (t == Clip) uno[c][6].frec (1400, sr); if (t == Fold) uno[c][8].frec (30, sr); if (t == Squash) { uno[c][6].frec (170, sr); uno[c][7].frec (2600, sr); } if (sigue.tipo[3] == Wall) uno[c][11].frec (4600, sr); } coefC = coef (2.2f); }
};
}
