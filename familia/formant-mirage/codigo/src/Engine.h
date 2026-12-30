// Formant Mirage: cambia el tono y el tamano de la boca de una voz, cada uno por su lado.
//  1. escucha: el periodo de la voz y una marca, con fraccion de muestra, en cada golpe de las cuerdas
//  2. separa: la forma de la boca (envolvente) se quita del sonido y quedan solo las cuerdas (residuo)
//  3. canta: repite los golpes de las cuerdas a otro paso y los vuelve a pasar por una boca del tamano pedido
// Consonantes y aire pasan por el mismo camino sin cambiar de paso. Sin JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace mirage
{
constexpr int kScaleN[5] = { 12, 7, 7, 5, 5 };
constexpr int kScale[5][12] = { { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 3, 5, 7, 10 }, { 0, 2, 4, 7, 9 } };
struct Settings
{
    float pitch = 0, formant = 0, melody = 1, whisper = 0, heat = 0, mouth = 0, twin = 0, mix = 1, volume = 1, glide = 0.1f, drive = 0; bool link = false; int mode = 0, root = 0, scale = 0, note = 48, rate = 2;          // mode: 0 libre, 1 afinada, 2 fija
};

// Baja la frecuencia de trabajo en 88/96/176/192 kHz y la regresa, sin tocar la voz
class Rate
{
public:
    void prepare (int m) { M = m; if (M == 1) return; L = 48 * M + 1; h.resize ((size_t) L); double s = 0; const double fc = 0.455 / M; for (int i = 0; i < L; ++i) { const double t = i - (L - 1) / 2.0, x = 2 * 3.141592653589793 * fc * t, w = 0.42 - 0.5 * std::cos (2 * 3.141592653589793 * i / (L - 1)) + 0.08 * std::cos (4 * 3.141592653589793 * i / (L - 1)); h[(size_t) i] = (float) ((std::abs (t) < 1e-9 ? 2 * fc : std::sin (x) / (3.141592653589793 * t)) * w); s += h[(size_t) i]; } for (auto& v : h) v = (float) (v / s); z.assign ((size_t) L, 0.0f); p = 0; }
    int delay() const { return M == 1 ? 0 : (L - 1) / 2; }
    void push (float v) { z[(size_t) p] = v; if (++p == L) p = 0; }
    float out (float gain = 1) const { float y = 0; int k = p; for (int i = 0; i < L; ++i) { y += z[(size_t) k] * h[(size_t) i]; if (++k == L) k = 0; } return y * gain; }
    int M = 1;
private:
    int L = 1, p = 0; std::vector<float> h, z;
};

class Engine
{
public:
    static constexpr int kBins = 1025, kN = 2048;
    void prepare (double rate)
    {
        const int m = std::max (1, (int) std::lround (rate / 48000.0)); for (auto& r : down) r.prepare (m); for (auto& r : up) r.prepare (m); host = rate; sr = rate / m; M = m; phase = 0; core = (int) std::lround (sr * 0.0415); latency = core * M + down[0].delay() * 2; order = std::clamp ((int) (sr / 1000) + 6, 12, kMaxOrder);
        for (auto* b : { &dl, &dr, &x, &s, &lp }) b->assign (kRing, 0.0f); dec.assign (kDec, 0.0f); for (auto& v : streams) { v = Stream(); v.l.assign (kRing, 0.0f); v.r.assign (kRing, 0.0f); } D = std::max (1, (int) std::lround (sr / 12000.0)); hop = (int) std::lround (sr * 0.004); ahead = (int) std::lround (sr * 0.0135);
        for (int i = 0; i < 2; ++i) low[i].lowpass (1500 / sr, i == 0 ? 0.541 : 1.307); high.highpass (50 / sr, 0.707); now = 0; lastUi = 0; nMarks = nDone = 0; T = 0; inSeg = false; odd = quiet = 0; ref = 0; nRef = 0; shown = -1; quant = -1; glided = 0; hasGlide = false; rng = 12345; env = 0; side = 0; flat = 1; mix = target.mix; vol = target.volume; beat = 0; tz = {}; drv = target.drive; for (auto& h2 : heatV) h2 = 0; midiNote = -1; qHead = qTail = 0; for (auto& d : held) d = false; nHeld = 0; bend = 0;
        if (tw.empty()) { tw.resize (kN / 2); for (int i = 0; i < kN / 2; ++i) tw[(size_t) i] = std::polar (1.0, -2 * kPi * i / kN); for (int f = 0; f < kPhase; ++f) for (int t = 0; t < kTaps; ++t) { const double u = t - (kTaps / 2 - 1) - (double) f / kPhase, w = std::abs (u) < kTaps / 2 ? 0.5 + 0.5 * std::cos (kPi * u / (kTaps / 2)) : 0.0; sinc[(size_t) f][(size_t) t] = (float) ((std::abs (u) < 1e-9 ? 1.0 : std::sin (kPi * u) / (kPi * u)) * w); } }
        for (auto& e : envs) e.fill (-20.0f); for (auto& mo : mouths) mo.id = -1; { double t = 0; for (int i = 0; i < kAir; ++i) { const double u = i - kAir / 2, fc = 5200 / sr, w = 0.5 + 0.5 * std::cos (2 * kPi * u / (kAir + 1)); airH[(size_t) i] = (u == 0 ? 2 * fc : std::sin (2 * kPi * fc * u) / (kPi * u)) * w; t += airH[(size_t) i]; } for (auto& h : airH) h /= t; } for (auto& u : uiEnv) u = 0.0f; uiPitch = -1; uiOut = -1; uiLevel = 0; uiMouth = 0; outZ = {}; feed = 0; airZ = 0; control();
    }
    int getLatency() const { return latency; }
    void setSettings (const Settings& t) { target = t; }
    void setTransport (bool play, double ppq, double bpm) { tempo = std::clamp (bpm, 20.0, 400.0); if (play) beat = ppq; }
    // later: muestras que espera la nota, para caer junto con la voz ya retrasada
    void noteOn (int n, int later = 0) { push (1, n, later); } void noteOff (int n, int later = 0) { push (0, n, later); } void allOff() { qHead = qTail; for (auto& h : held) h = false; nHeld = 0; } void setBend (float b) { bend = b; }

    void process (const float* a, const float* b, float* c, float* d, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float l = a[i], r = b[i]; if (! std::isfinite (l)) l = 0; if (! std::isfinite (r)) r = 0; l = std::clamp (l, -8.0f, 8.0f); r = std::clamp (r, -8.0f, 8.0f);
            if (M == 1) { one (l, r); c[i] = l; d[i] = r; } else { down[0].push (l); down[1].push (r); float pl = 0, pr = 0; if (phase == 0) { pl = down[0].out(); pr = down[1].out(); one (pl, pr); pl *= (float) M; pr *= (float) M; } up[0].push (pl); up[1].push (pr); c[i] = up[0].out(); d[i] = up[1].out(); if (++phase == M) phase = 0; }
            const float pk = std::max (std::abs (c[i]), std::abs (d[i])); env = pk > env ? pk : env * rLim() + pk * (1 - rLim()); if (env > 0.98f) { c[i] *= 0.98f / env; d[i] *= 0.98f / env; }
        }
    }
    // para la pantalla: la forma de la boca (48 bandas, 0..1), nota que entra y que sale
    std::array<std::atomic<float>, 48> uiEnv {}; std::atomic<float> uiPitch { -1 }, uiOut { -1 }, uiLevel { 0 }, uiMouth { 0 }; int method = 1;      // method 0: sin separar (solo para comparar en las pruebas)

private:
    void push (int kind, int n, int later) { if (qTail - qHead >= 256) { note (queue[(size_t) (qHead % 256)]); ++qHead; } queue[(size_t) (qTail++ % 256)] = { now + later / M, kind, n & 127 }; }
    struct Ev { int64_t t; int kind, n; }; void note (const Ev& e) { auto& h = held[(size_t) e.n]; if (e.kind) { if (! h) { h = true; ++nHeld; } midiNote = e.n; return; } if (h) { h = false; --nHeld; } if (midiNote == e.n && nHeld > 0) for (int i = 127; i >= 0; --i) if (held[(size_t) i]) { midiNote = i; break; } }
    static constexpr double kPi = 3.14159265358979;
   #ifndef MIRAGE_SMOOTH
    #define MIRAGE_SMOOTH 0.010
   #endif
    static constexpr double kSmooth = MIRAGE_SMOOTH; static constexpr int kRing = 1 << 15, kMask = kRing - 1, kDec = 1 << 12, kMarks = 256, kMaxOrder = 60, kPhase = 64, kTaps = 16, kMaxLag = 400, kGrain = 4096, kAir = 33;
    using C = std::complex<double>;
    struct Biquad { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; void lowpass (double f, double q) { const double w = 2 * kPi * f, k = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al; b1 = (1 - k) / a0; b0 = b2 = b1 / 2; a1 = -2 * k / a0; a2 = (1 - al) / a0; z1 = z2 = 0; } void highpass (double f, double q) { const double w = 2 * kPi * f, k = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al; b1 = -(1 + k) / a0; b0 = b2 = -b1 / 2; a1 = -2 * k / a0; a2 = (1 - al) / a0; z1 = z2 = 0; } float run (float in) { const double y = b0 * in + z1; z1 = b1 * in - a1 * y + z2 + 1e-20; z2 = b2 * in - a2 * y; return (float) y; } };
    struct Mark { double pos = 0, c = 0; float T = 0, midi = 0, rms = 0; bool voiced = false, first = false; };             // pos: cadena de correlacion; c: centro real del golpe
    struct Mouth { int64_t id = -1; std::array<double, kMaxOrder + 1> a {}; double g = 1; }; struct Stream { double next = 0; bool on = false; std::vector<float> l, r; double lastTs = 0; int64_t lastMark = -1; float pIn = 0, pOut = 0, level = 1; };
    size_t at (int64_t t) const { return (size_t) (t & kMask); }
    float rLim() const { return lim; }
    float u01() { rng = rng * 1664525u + 1013904223u; return (float) (rng >> 8) / 16777216.0f; } float airy() { const float g = gauss(), y = g - 0.93f * airZ; airZ = g; return y * 5.0f; } float gauss() { return (u01() + u01() + u01() + u01() - 2) * 1.732f; }
    const Mark& mk (int64_t i) const { return marks[(size_t) (i % kMarks)]; }

    void one (float& l, float& r)
    {
        const auto w = (size_t) (now & kMask); dl[w] = l; dr[w] = r; const float m = 0.5f * (l + r), sd = 0.5f * (l - r); x[w] = m; s[w] = sd; side += (std::abs (sd) - side) * 0.0005f; const float f = low[1].run (low[0].run (high.run (m))); lp[w] = f; if (now % D == 0) dec[(size_t) ((now / D) & (kDec - 1))] = f;
        if (now % hop == hop - 1) { analyse(); while (nDone < nMarks && (double) now >= mk (nDone).pos + 1.35 * mk (nDone).T + 1) finish (nDone++); } if ((now & 15) == 0) control();
        const int64_t t = now - core; ++now; const auto q = at (t); float a = 0, b = 0; for (int k = 0; k < 3; ++k) { auto& v = streams[(size_t) k]; if (k == 0 || twin > 0.001f) { const float in = x[q]; v.pIn += (in * in - v.pIn) * aPow; v.pOut += (v.l[q] * v.l[q] - v.pOut) * aPow; v.level += ((v.pIn > 1e-9f ? std::clamp (std::sqrt ((v.pIn + 1e-9f) / (v.pOut + 1e-9f)), 0.55f, 1.7f) : 1.0f) - v.level) * aPow; v.l[q] *= v.level; v.r[q] *= v.level; } if (k == 0) { a += v.l[q] * (1 - 0.35f * twin); b += v.r[q] * (1 - 0.35f * twin); } else if (twin > 0.001f) { const float g = twin * 0.72f, y = v.l[q]; a += y * g * (k == 1 ? 1.0f : 0.12f); b += y * g * (k == 1 ? 0.12f : 1.0f); } v.l[q] = v.r[q] = 0; }
        const float xl = dl[q], xr = dr[q]; a += (xl - a) * flat; b += (xr - b) * flat; if (drv > 0.0005f || target.drive > 0) { drv += (target.drive - drv) * 0.0008f; a = tubo (0, a); b = tubo (1, b); } l = (xl + (a - xl) * mix) * vol; r = (xr + (b - xr) * mix) * vol; uiLevel.store (std::max (std::abs (l), uiLevel.load (std::memory_order_relaxed) * 0.9997f), std::memory_order_relaxed);
    }

    // Drive: bulbo asimetrico sin aliasing (integra la curva entre muestra y muestra), y sale igual de fuerte que como entro
    float tubo (int c, float in)
    {
        auto& z = tz[(size_t) c]; const double d = drv, bias = 0.22 * d, u = in * (1 + 17 * d * d) * 1.6 + bias; auto F = [] (double v) { v = std::abs (v); return v + std::log1p (std::exp (-2 * v)) - 0.6931471805599453; }; const double Fu = F (u), du = u - z.u; double y = std::abs (du) > 1e-5 ? (Fu - z.F) / du : std::tanh (0.5 * (u + z.u)); z.u = u; z.F = Fu;
        const double dc = y - z.x1 + 0.9985 * z.y1; z.x1 = y; z.y1 = dc + 1e-20; z.lp += (dc - z.lp) * (1 - 0.42 * d); const float w = (float) z.lp; z.pi += (in * in - z.pi) * aPow; z.po += (w * w - z.po) * aPow; const float g = std::sqrt ((z.pi + 1e-8f) / (z.po + 1e-8f)); z.g += (std::clamp (g, 0.02f, 4.0f) - z.g) * 0.01f; const float k = std::min (1.0f, drv * 5); return in + (w * z.g - in) * k;
    }
    struct Tubo { double u = 0, F = 0, x1 = 0, y1 = 0, lp = 0; float pi = 0, po = 0, g = 0.6f; }; std::array<Tubo, 2> tz {}; float drv = 0;

    //==== escuchar =============================================================
    float nsdf (int64_t mid, int tau, int W) const { const int64_t o = mid - (tau + W) / 2; float ab = 0, e = 1e-9f; for (int j = 0; j < W; ++j) { const float a = dec[(size_t) ((o + j) & (kDec - 1))], b = dec[(size_t) ((o + j + tau) & (kDec - 1))]; ab += a * b; e += a * a + b * b; } return 2 * ab / e; }
    void analyse()
    {
        const int64_t mid = now - ahead; const double fs = sr / D; const int W = (int) (fs * 0.012), lo = std::max (3, (int) (fs / 1100)), hi = std::min (kMaxLag - 2, (int) (fs / 68)); const int64_t dm = mid / D; float rms = 0; for (int j = -W; j < W; ++j) { const float a = dec[(size_t) ((dm + j) & (kDec - 1))]; rms += a * a; } rms = std::sqrt (rms / (float) (2 * W)); double found = 0; float clarity = 0;
        if (rms > 0.0006f && now > core)
        {
            for (int t = lo - 1; t <= hi + 1; ++t) nd[(size_t) t] = nsdf (dm, t, W); struct Peak { double t; float v; }; std::array<Peak, 48> pk; int n = 0; float best = 0; bool neg = false;
            for (int t = lo; t <= hi && n < 48; ++t) { const float a = nd[(size_t) t - 1], b = nd[(size_t) t], d = nd[(size_t) t + 1]; neg = neg || b < 0.2f || t > lo + 4; if (neg && b > a && b >= d && b > 0.3f) { const float den = a - 2 * b + d, o = den < -1e-9f ? 0.5f * (a - d) / den : 0; pk[(size_t) n++] = { t + (double) o, b - 0.25f * (a - d) * o }; best = std::max (best, pk[(size_t) n - 1].v); } }
            int pick = -1, near = -1; for (int i = 0; i < n; ++i) { if (pick < 0 && pk[(size_t) i].v >= 0.90f * best) pick = i; if (T > 0 && std::abs (std::log2 (pk[(size_t) i].t * D / T)) < 0.2 && pk[(size_t) i].v >= 0.80f * best) near = i; }
            if (pick >= 0) { if (near >= 0 && near != pick && ++odd < 5) pick = near; else if (near == pick || near < 0 || odd >= 5) odd = 0; found = pk[(size_t) pick].t * D; clarity = pk[(size_t) pick].v; }
        }
        if (found > 0) { const int h = (int) (sr * 0.006), k = std::max (1, (int) std::lround (sr / 44100)); float e = 1e-9f, d = 0; for (int64_t t = mid - h; t < mid + h; t += k) { const float a = x[at (t)], b = x[at (t - k)]; e += a * a; d += (a - b) * (a - b); } if (d / e > 0.30f) found = 0; }     // una "s" casi solo tiene agudos
        const bool voiced = found > 0 && clarity > (inSeg ? 0.45f : 0.68f); const double air = 0.005 * sr;
        if (! voiced) { if (inSeg) inSeg = false; T = 0; odd = 0; if (++quiet > 25) { uiPitch = -1; uiOut = -1; } while (nMarks == 0 || mk (nMarks - 1).pos + air < (double) (now - ahead)) add ({ nMarks == 0 ? (double) (now - ahead) : mk (nMarks - 1).pos + air, 0, (float) air, 0, 0, false, false }); return; }
        quiet = 0; T = found; const float midi = (float) (69 + 12 * std::log2 (sr / T / 440)); uiPitch = midi;
        if (! inSeg)
        {
            inSeg = true; const int h = (int) (T * 0.5); float top = 0; int64_t p = mid; for (int64_t t = mid - h; t <= mid + h; ++t) if (std::abs (lp[at (t)]) > top) { top = std::abs (lp[at (t)]); p = t; }
            std::array<double, 6> back {}; int k = 0; double q0 = (double) p; back[(size_t) k++] = q0; const double oldest = nMarks > 0 && nDone > 0 ? mk (nDone - 1).pos + 0.5 * T : (double) (now - core); while (k < 6) { float q = 0; const double b = align (q0, -T, q); if (q < 0.65f || b < oldest) break; back[(size_t) k++] = q0 = b; } while (nMarks > nDone && mk (nMarks - 1).pos > back[(size_t) k - 1] - 0.55 * T) --nMarks; bool f = true; while (k > 0) { add ({ back[(size_t) --k], 0, (float) T, midi, 0, true, f }); f = false; }
        }
        for (;;) { const double last = mk (nMarks - 1).pos; if (last + T * 1.66 > (double) now - 3) break; float q = 0; const double p = align (last, T, q); add ({ p <= last + 0.3 * T ? last + T : p, 0, (float) T, midi, 0, true, false }); }
    }
    double align (double from, double st, float& quality) const                     // el ciclo vecino que mejor encaja, con fraccion de muestra
    {
        const int h = (int) (T * 0.55), r = std::max (2, (int) (T * 0.13)), inc = std::max (1, (int) (T / 120)); const int64_t f0 = (int64_t) std::floor (from), g = (int64_t) std::llround (from + st); const double fr = from - (double) f0;
        auto score = [&] (int64_t p, int jump) { float ab = 0, a2 = 1e-9f, b2 = 1e-9f; for (int j = -h; j < h; j += jump) { const float a = lp[at (f0 + j)] + (lp[at (f0 + j + 1)] - lp[at (f0 + j)]) * (float) fr, b = lp[at (p + j)]; ab += a * b; a2 += a * a; b2 += b * b; } return ab / std::sqrt (a2 * b2); };
        float best = -9; int64_t bp = g; for (int k = -r; k <= r; k += inc) { const float v = score (g + k, inc) - 0.02f * (float) std::abs (k) / (float) r; if (v > best) { best = v; bp = g + k; } } if (inc > 1) { const int64_t c0 = bp; best = -9; for (int k = -inc; k <= inc; ++k) { const float v = score (c0 + k, 1); if (v > best) { best = v; bp = c0 + k; } } }
        quality = best; const float a = score (bp - 1, 1), b = score (bp, 1), c = score (bp + 1, 1), den = a - 2 * b + c; return (double) bp + (den < -1e-12f ? std::clamp (0.5 * (double) (a - c) / den, -0.6, 0.6) : 0.0);
    }
    void add (Mark m) { m.c = m.pos; marks[(size_t) (nMarks % kMarks)] = m; ++nMarks; }

    //==== separar la boca de las cuerdas =======================================
    void fft (std::array<C, kN>& v, int n = kN) const { C* const z = v.data(); for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (z[i], z[j]); } for (int len = 2; len <= n; len <<= 1) { const int h = len / 2, st = kN / len; for (int k = 0; k < h; ++k) { const double wr = tw[(size_t) (k * st)].real(), wi = tw[(size_t) (k * st)].imag(); for (int i = k; i < n; i += len) { double* const p = reinterpret_cast<double*> (z + i); double* const q = reinterpret_cast<double*> (z + i + h); const double br = q[0] * wr - q[1] * wi, bi = q[0] * wi + q[1] * wr, ar = p[0], ai = p[1]; p[0] = ar + br; p[1] = ai + bi; q[0] = ar - br; q[1] = ai - bi; } } } }
    void finish (int64_t id)
    {
        auto& m = marks[(size_t) (id % kMarks)]; auto& E = envs[(size_t) (id % kMarks)]; if (m.voiced)                                                             // la nota de cada golpe sale de los propios golpes: una recta por sus vecinos
        {
            int64_t a = id, b = id; while (b + 1 < nMarks && b < id + 3 && mk (b + 1).voiced && ! mk (b + 1).first) ++b; while (a > 0 && a > id - 3 && nMarks - a < kMarks - 2 && ! mk (a).first && mk (a - 1).voiced) --a; const int side2 = (int) std::min (b - id, id - a), lo = side2 > 0 ? side2 : (int) (id - a), hi = side2 > 0 ? side2 : (int) (b - id);
            if (lo + hi > 0) { double num = 0, den = 0, mi = 0.5 * (hi - lo), mp = 0; for (int k = -lo; k <= hi; ++k) mp += mk (id + k).pos - m.pos; mp /= lo + hi + 1; for (int k = -lo; k <= hi; ++k) { num += (k - mi) * (mk (id + k).pos - m.pos - mp); den += (k - mi) * (k - mi); } const double t = num / den; if (std::abs (std::log2 (t / m.T)) < 0.12) m.T = (float) t; } m.midi = (float) (69 + 12 * std::log2 (sr / m.T / 440));
        }
        // espectro de tres ciclos, alisado al ancho exacto de su nota: queda la boca sin el dibujo de los armonicos
        const double per = m.voiced ? m.T : 0.005 * sr, f0 = sr / per; const int h = (int) std::min (1.5 * per, kN / 2 - 2.0), h2 = std::min<int> (h, (int) ((double) now - 1 - m.pos)); double sw = 1e-12, e = 0; const int64_t p = (int64_t) std::llround (m.pos); z.fill (C()); for (int i = -h; i <= h2; ++i) { const double w = 0.5 + 0.5 * std::cos (kPi * i / (i < 0 ? h : h2)), v = x[at (p + i)] * w; sw += w * w; e += v * v; z[(size_t) ((i + kN) & (kN - 1))] = v; } m.rms = (float) std::sqrt (e / sw); fft (z);
        std::array<double, kBins> P; for (int k = 0; k < kBins; ++k) P[(size_t) k] = std::norm (z[(size_t) k]) / sw; const double bin = f0 * kN / sr; if (m.voiced) { const int nb = (int) bin; for (int k = 0; k <= nb / 2; ++k) { const double a = P[(size_t) k] + P[(size_t) std::min (kBins - 1, nb - k)]; P[(size_t) k] = a; } for (int k = nb / 2 + 1; k <= nb; ++k) P[(size_t) k] = std::max (P[(size_t) k], P[(size_t) (nb - k)] * 0.5); }
        std::array<double, kBins * 2 + 2> cum; const int pad = kBins / 2; auto PP = [&] (int k) { k = std::abs (k); if (k >= kBins) k = 2 * (kBins - 1) - k; return P[(size_t) std::clamp (k, 0, kBins - 1)]; }; cum[0] = 0; for (int k = 0; k < kBins * 2 + 1; ++k) cum[(size_t) k + 1] = cum[(size_t) k] + PP (k - pad); auto I = [&] (double k) { k += pad + 0.5; k = std::clamp (k, 0.0, kBins * 2.0); const int j = (int) k; return cum[(size_t) j] + (cum[(size_t) j + 1] - cum[(size_t) j]) * (k - j); };
        const double wd = std::max (1.0, bin * 2 / 3), floorP = 1e-13 + m.rms * m.rms * 1e-9; for (int k = 0; k < kBins; ++k) { const double v = std::log ((I (k + wd / 2) - I (k - wd / 2)) / wd + floorP); z[(size_t) k] = v; if (k > 0 && k < kN / 2) z[(size_t) (kN - k)] = v; } fft (z);
        for (int k = 0; k <= kN / 2; ++k) { const double q = k / sr, a = kPi * f0 * q, li = (k == 0 ? 1.0 : std::sin (a) / a) * (1.18 - 0.18 * std::cos (2 * kPi * f0 * q)); const double v = z[(size_t) k].real() * li / kN; z[(size_t) k] = v; if (k > 0 && k < kN / 2) z[(size_t) (kN - k)] = v; } fft (z); const bool same = id > 0 && nMarks - id < kMarks - 2 && mk (id - 1).voiced == m.voiced && ! m.first; const float keep = same ? (float) std::exp (-(m.pos - mk (id - 1).pos) / (kSmooth * sr)) : 0.0f; const auto& E0 = envs[(size_t) ((id + kMarks - 1) % kMarks)]; for (int k = 0; k < kBins; ++k) E[(size_t) k] = (float) z[(size_t) k].real() * (1 - keep) + (keep > 0 ? E0[(size_t) k] * keep : 0.0f);
        // el centro del golpe es donde el residuo tiene mas fuerza
        if (m.voiced) { std::array<double, kMaxOrder + 1> a; double g = 0; lpc (E, E, 0, 1, a, g); { auto& mo = mouths[(size_t) (id % 8)]; mo.id = id; mo.a = a; mo.g = g; } const int H = (int) (per * 0.5), sm = std::max (2, (int) (sr * 0.0004)); double acc = 0, best = -1; int bi = 0; std::array<float, 2048> pw; const int n = std::min (2 * H + 1, 2047); for (int i = 0; i < n; ++i) { double v = 0; for (int k = 0; k <= order; ++k) v += a[(size_t) k] * x[at (p - H + i - k)]; pw[(size_t) i] = (float) (v * v); } for (int i = 0; i < n + sm; ++i) { acc += pw[(size_t) (i % n)]; acc -= pw[(size_t) ((i - sm + n * 2) % n)]; if (i >= sm && acc > best) { best = acc; bi = i - sm / 2; } } double o = bi % n - H; if (m.first) off = o; else { double d = o - off; d -= per * std::round (d / per); off += std::clamp (d * 0.1, -0.004 * per, 0.004 * per); } off = std::clamp (off, -0.9 * per, 0.9 * per); m.c = m.pos + off; } else m.c = m.pos;
       #if MIRAGE_DIAG
        fprintf (diag, "%lld %d %d %.3f %.3f %.4f %.4f\n", (long long) id, m.voiced, m.first, m.pos, m.c, m.T, m.midi);
       #endif
        if (id > 0 && m.c <= mk (id - 1).c + 4) m.c = mk (id - 1).c + 4;
    }
    // filtro de la boca a partir de dos envolventes mezcladas y estiradas
    void lpc (const std::array<float, kBins>& A, const std::array<float, kBins>& B, float w, double phi, std::array<double, kMaxOrder + 1>& a, double& gain)
    {
        constexpr int n = kN / 2; const bool two = w > 0.001f; for (int k = 0; k <= n / 2; ++k) { const double q = 2 * k / phi; const int j = std::min (kBins - 2, (int) q); const float f = (float) std::min (1.0, q - j); float v = A[(size_t) j] + (A[(size_t) j + 1] - A[(size_t) j]) * f; if (two) v += (B[(size_t) j] + (B[(size_t) j + 1] - B[(size_t) j]) * f - v) * w; const double e = std::exp (v); z[(size_t) k] = e; if (k > 0 && k < n / 2) z[(size_t) (n - k)] = e; }
        fft (z, n); std::array<double, kMaxOrder + 1> r {}; for (int k = 0; k <= order; ++k) { const double q = 2 * kPi * 20 * k / sr; r[(size_t) k] = z[(size_t) k].real() * std::exp (-0.5 * q * q); } r[0] = r[0] * (1 + 3e-7) + 1e-14; double err = r[0]; a.fill (0); a[0] = 1; for (int i = 1; i <= order; ++i) { double v = r[(size_t) i]; for (int j = 1; j < i; ++j) v += a[(size_t) j] * r[(size_t) (i - j)]; const double k = -v / err; std::array<double, kMaxOrder + 1> t = a; for (int j = 1; j < i; ++j) a[(size_t) j] = t[(size_t) j] + k * t[(size_t) (i - j)]; a[(size_t) i] = k; err *= 1 - k * k; if (err <= 0) { err = 1e-20; break; } } gain = std::sqrt (err);
    }

    //==== que nota va a salir ==================================================
    float snap (float m, int root, int scale) const { float best = 99, out = m; const int o = (int) std::floor ((m - (float) root) / 12); for (int k = -1; k < 2; ++k) for (int i = 0; i < kScaleN[scale]; ++i) { const float n = (float) (root + (o + k) * 12 + kScale[scale][i]); if (std::abs (n - m) < best) { best = std::abs (n - m); out = n; } } return out; }
    float wish (const Mark& m, double Ts)                                          // de la nota que entra a la que sale
    {
        const auto& t = target; ref += (m.midi - ref) * (nRef < 120 ? 1.0f / (float) ++nRef : 0.0004f); float o = ref + (m.midi - ref) * t.melody;       // Melodia: 100 % tal cual, 0 % en una sola nota, -100 % al reves
        if (t.mode == 0) { hasGlide = false; quant = -1; if (nHeld > 0) o += (float) (midiNote - 60); }
        else
        {
            if (t.mode == 1) { if (quant < 0 || std::abs (o - quant) > 0.62f || std::abs (snap (quant, t.root, t.scale) - quant) > 0.01f) quant = snap (o, t.root, t.scale); o = quant; } else o = (float) (midiNote >= 0 ? midiNote : t.note);
            if (! hasGlide) glided = o; hasGlide = true; glided += (o - glided) * (float) (1 - std::exp (-Ts / ((0.002 + 0.25 * t.glide * t.glide) * sr))); o = glided;
        }
        return std::clamp (o + t.pitch + bend + heatV[0] * 0.9f, 22.0f, 100.0f);
    }
    void control()
    {
        while (qHead != qTail && queue[(size_t) (qHead % 256)].t <= now) note (queue[(size_t) (qHead++ % 256)]); const auto& t = target; auto ease = [&] (float& v, float to, double sec) { v += (to - v) * (float) (1 - std::exp (-16 / (sec * sr))); }; ease (mix, t.mix, 0.03); ease (vol, t.volume, 0.03); ease (twin, t.twin, 0.03); lim = (float) std::exp (-1 / (0.12 * host)); aPow = (float) (1 - std::exp (-1 / (0.09 * sr)));
        const bool still = t.pitch == 0 && t.formant == 0 && t.mode == 0 && t.melody == 1 && t.whisper == 0 && t.heat < 0.001f && t.mouth == 0 && t.twin == 0 && bend == 0 && nHeld == 0; ease (flat, still ? 1.0f : 0.0f, 0.02); if (flat > 0.9999f) flat = 1; if (flat < 1e-4f) flat = 0;
        beat += 16 / sr * tempo / 60; static constexpr double per[] = { 2, 1, 0.5, 1.0 / 3, 0.25 }; const double ph = (beat - core / sr * tempo / 60) / per[std::clamp (t.rate, 0, 4)]; const float lfo = (float) (-std::cos (2 * kPi * (ph - std::floor (ph)))); for (int k = 0; k < 3; ++k) { heatT[(size_t) k] -= 16; if (heatT[(size_t) k] <= 0) { heatT[(size_t) k] = (float) ((0.10 + 0.28 * u01()) * sr); heatG[(size_t) k] = u01() * 2 - 1; } heatV[(size_t) k] += (heatG[(size_t) k] * t.heat - heatV[(size_t) k]) * (float) (1 - std::exp (-16 / (0.11 * sr))); }
        mouthNow = t.formant + (t.link ? t.pitch : 0) + t.mouth * lfo * 7 + heatV[1] * 3.5f; uiMouth = mouthNow; const double u = (double) (now - core); for (int k = 0; k < 3; ++k) if (k == 0 || t.twin > 0 || twin > 0.001f) sing (streams[(size_t) k], k, u);
        if (now - lastUi > sr / 40 && nDone > 0) { lastUi = now; const auto& E = envs[(size_t) ((nDone - 1) % kMarks)]; const float rm = mk (nDone - 1).rms; for (int i = 0; i < 48; ++i) { const double f = 120 * std::pow (60.0, i / 47.0); const float v = E[(size_t) std::min (kBins - 1, (int) (f * kN / sr))]; const float db = 4.343f * v + 3.0f * (float) std::log2 (f / 500); uiEnv[(size_t) i] = rm < 0.002f ? 0.0f : std::clamp ((db + 62) / 60, 0.0f, 1.0f); } }
    }

    //==== cantar ===============================================================
    void sing (Stream& v, int k, double u)
    {
        if (nDone < 3) return; const double late = k == 0 ? 0 : (k == 1 ? 0.013 : 0.021) * sr;
        for (int guard = 0; guard < 40; ++guard)
        {
            if (! v.on || v.next < u - 0.03 * sr) { v.next = u + 0.012 * sr; v.on = true; v.lastMark = -1; v.lastTs = 0; } int64_t j = nDone - 1; const int64_t first = std::max<int64_t> (0, nDone - kMarks + 16); const double at0 = v.next - late; while (j > first && mk (j).c > at0) --j; if (j + 1 >= nDone && at0 > mk (j).c + 0.5 * mk (j).T) return;       // falta oir un poco mas
            const Mark a = mk (j), b = j + 1 < nDone ? mk (j + 1) : a; const float w = b.c > a.c ? (float) std::clamp ((at0 - a.c) / (b.c - a.c), 0.0, 1.0) : 0.0f; int64_t pick = w > 0.5f ? j + 1 : j; Mark m = w > 0.5f ? b : a;
            if (v.next - std::max (a.T, b.T) * 1.1 > u + 17) return; double Ts = m.T;
            if (! m.voiced) { if (pick == v.lastMark && pick + 1 < nDone) { ++pick; m = mk (pick); } else if (pick == v.lastMark) return; if (! m.voiced) { v.next = std::max (v.next, m.c + late); const double nx = pick + 1 < nDone ? mk (pick + 1).c + late : v.next + m.T; Ts = std::max (8.0, nx - v.next); } }
            float out = 0; if (m.voiced) { if (a.voiced && b.voiced && ! b.first) m.midi = a.midi + (b.midi - a.midi) * w; out = k == 0 ? wish (m, Ts) : lastOut + (k == 1 ? 0.09f : -0.11f) + heatV[2] * 0.12f * (k == 1 ? 1.0f : -1.0f); if (k == 0) { lastOut = out; uiOut = out; } Ts = sr / (440 * std::exp2 ((out - 69) / 12.0)); }
            const double mo = std::clamp ((double) (mouthNow + (k == 1 ? 1.6f : k == 2 ? -1.6f : 0.0f) * std::min (1.0f, target.twin * 1.5f)), -18.0, 18.0) * (m.voiced ? 1.0 : 0.6);
            // mas de una octava abajo queda silencio entre golpe y golpe y suena "tac, tac": ahi van golpes suaves en medio
            const double rel = m.voiced ? Ts / m.T : 1, fill = std::clamp (rel - 2.0, 0.0, 1.0) * 0.30; const int parts = fill > 0 ? std::clamp ((int) (rel / 1.25), 2, 6) : 1; for (int q = 0; q < parts; ++q) grain (v, k, pick, j, w, m, v.next + Ts * q / parts, Ts, std::exp2 (mo / 12), (q == 0 ? 1.0 : fill) / std::sqrt (1 + (parts - 1) * fill * fill), q > 0); v.lastMark = pick; v.lastTs = Ts; v.next += Ts;
        }
    }
    float read (const std::vector<float>& b, int64_t p, int f) const { const auto& t = sinc[(size_t) f]; float y = 0; for (int i = 0; i < kTaps; ++i) y += b[at (p + i - (kTaps / 2 - 1))] * t[(size_t) i]; return y; }
    void grain (Stream& v, int k, int64_t id, int64_t j, float w, const Mark& m, double when, double Ts, double phi, double much = 1, bool extra = false)
    {
        const double prev = id > 0 && mk (id - 1).c < m.c ? std::clamp (m.c - mk (id - 1).c, 0.5 * m.T, 1.5 * m.T) : m.T, nxt = id + 1 < nDone ? std::clamp (mk (id + 1).c - m.c, 0.5 * m.T, 1.5 * m.T) : m.T; const bool plain = method == 0; const int64_t o = (int64_t) std::floor (when); const double fr = when - (double) o, src = m.c - fr; const int64_t p0 = (int64_t) std::floor (src); const int ph = (int) std::lround ((src - (double) p0) * kPhase); const int64_t p = ph == kPhase ? p0 + 1 : p0; const int fi = ph == kPhase ? 0 : ph;
        const int L = std::min ((int) prev, kGrain / 4), R = std::min ((int) nxt, kGrain / 4), n = L + R + 1; std::array<double, kMaxOrder + 1> A, B; double ga = 1, gb = 1; if (! plain) { const auto &Em = envs[(size_t) (id % kMarks)], &E0 = envs[(size_t) (j % kMarks)], &E1 = envs[(size_t) (std::min (j + 1, nDone - 1) % kMarks)]; { auto& mo = mouths[(size_t) (id % 8)]; if (mo.id != id) { lpc (Em, Em, 0, 1, mo.a, mo.g); mo.id = id; } A = mo.a; ga = mo.g; } lpc (E0, E1, w, phi, B, gb); }
        const int order2 = order; const float wh = m.voiced ? target.whisper : 0.0f; const bool st = side > 1e-5f; for (int c = 0; c < (st ? 2 : 1); ++c)
        {
            const auto& in = c == 0 ? x : s; for (int i = -order2; i < n; ++i) raw[(size_t) (i + order2)] = read (in, p - L + i, fi); const double g0 = much * std::sqrt (std::clamp (Ts / m.T, 0.2, 4.0)); double er = 0;
            for (int i = 0; i < n; ++i) { double e = 0; if (plain) e = raw[(size_t) (i + order2)]; else { const double* const h = raw.data() + i + order2; for (int q = 0; q <= order2; ++q) e += A[(size_t) q] * h[-q]; } const double t = i - L - fr * 0, wn = t < 0 ? 0.5 + 0.5 * std::cos (kPi * t / (L + 1)) : 0.5 + 0.5 * std::cos (kPi * t / (R + 1)); er += e * e; exc[(size_t) i] = e * wn * g0; }
            const double gain = plain ? 1 : gb / ga; // al bajar la nota quedan huecos entre golpe y golpe; el aire de la voz (arriba de unos 5 kHz) los cruza sin cortarse
            int len = n, shift = 0; const float air = plain || extra || ! m.voiced ? 0.0f : (float) std::clamp ((Ts / m.T - 1.02) * 7.0, 0.0, 1.0) * (1 - wh);
            if (air > 0)
            {
                const int W = std::clamp ((int) std::min (Ts, (double) (now - 24) - m.c), n / 2, kGrain / 2 - 100), wl = 2 * W + 1, F = kAir / 2; for (int i = -order2 - F; i < wl + F; ++i) big[(size_t) (i + order2 + F)] = read (in, p - W + i, fi); for (int i = -F; i < wl + F; ++i) { double e = 0; const double* const h = big.data() + i + order2 + F; for (int q = 0; q <= order2; ++q) e += A[(size_t) q] * h[-q]; res[(size_t) (i + F)] = e; }
                shift = std::max (0, W - L); const int tot = std::max (n + shift, wl + std::max (0, L - W)); for (int i = tot - 1; i >= 0; --i) { const int o2 = i - shift; double e = o2 >= 0 && o2 < n ? exc[(size_t) o2] : 0.0; const int t = i - shift - L; if (std::abs (t) <= W) { double low2 = 0; const double* const h = res.data() + t + W; for (int q = 0; q < kAir; ++q) low2 += airH[(size_t) q] * h[q]; const double hi = h[F] - low2, wn = t < 0 ? (t >= -L ? 0.5 + 0.5 * std::cos (kPi * t / (L + 1)) : 0.0) : (t <= R ? 0.5 + 0.5 * std::cos (kPi * t / (R + 1)) : 0.0); e += air * hi * (std::cos (0.5 * kPi * t / (W + 1)) - wn * g0); } tmp[(size_t) i] = e; } std::copy (tmp.begin(), tmp.begin() + tot, exc.begin()); len = tot;
            }
 if (wh > 0)                       // susurro: el golpe de las cuerdas se cambia por aire, con ventanas que se cruzan sin latir
            {
                const double nr = std::sqrt (er / n) * 0.9; shift = 0; const int nL = std::clamp ((int) std::ceil (Ts), 8, kGrain / 4), left2 = std::max (L, nL), tot = left2 + std::max (R, nL) + 1; shift = left2 - L; for (int i = tot - 1; i >= 0; --i) { const int o2 = i - shift; const double t = i - left2, e = o2 >= 0 && o2 < n ? exc[(size_t) o2] * (1 - wh) : 0.0; exc[(size_t) i] = e + (std::abs (t) < nL ? airy() * nr * std::cos (0.5 * kPi * t / nL) * wh * (c == 0 ? 1.0 : 0.3) : 0.0); } len = tot;
            }
            if (plain) { for (int i = 0; i < n; ++i) v.l[at (o - L + i)] += (float) exc[(size_t) i]; continue; }
            const int nn = len, ring = std::min (kGrain - nn - 1, (int) (0.022 * sr)); len = nn + ring; double tail = 0; double* const yo = raw.data() + kMaxOrder; std::fill (raw.begin(), raw.begin() + kMaxOrder, 0.0); std::array<double, kMaxOrder> rev; for (int q = 0; q < order2; ++q) rev[(size_t) q] = B[(size_t) (order2 - q)]; auto& L1 = v.l; auto& R1 = v.r;
            for (int i = 0; i < len; ++i) { double y = i < nn ? exc[(size_t) i] * gain : 0.0; { const double* const h = yo + i - order2; double t = 0, u = 0; int q = 0; for (; q + 1 < order2; q += 2) { t += rev[(size_t) q] * h[q]; u += rev[(size_t) q + 1] * h[q + 1]; } if (q < order2) t += rev[(size_t) q] * h[q]; y -= t + u; } yo[i] = y; double f = y; if (i >= nn) { f *= 0.5 + 0.5 * std::cos (kPi * (i - nn) / ring); tail = std::max (tail * 0.98, std::abs (y)); if (tail < 1e-7) break; } const auto q2 = at (o - L - shift + i); if (c == 0) { L1[q2] += (float) f; if (k == 0) R1[q2] += (float) f; } else { L1[q2] += (float) f; R1[q2] -= (float) f; } }
        }
    }

    double host = 48000, sr = 48000, T = 0, off = 0, beat = 0, tempo = 120; int M = 1, phase = 0, latency = 0, core = 0, order = 54, D = 4, hop = 192, ahead = 648, odd = 0, quiet = 0, midiNote = -1, nHeld = 0, feed = 0; int64_t now = 0, nMarks = 0, nDone = 0, lastUi = 0; bool inSeg = false, hasGlide = false; std::array<bool, 128> held {}; std::array<Ev, 256> queue {}; int qHead = 0, qTail = 0;
    std::vector<float> dl, dr, x, s, lp, dec; std::array<float, kMaxLag + 2> nd {}; std::array<Mark, kMarks> marks; std::array<std::array<float, kBins>, kMarks> envs; std::array<Stream, 3> streams; std::array<Mouth, 8> mouths; Biquad low[2], high; Rate down[2], up[2]; std::vector<C> tw; std::array<C, kN> z; std::array<std::array<float, kTaps>, kPhase> sinc; std::array<double, kGrain + 200> raw, exc, big, res, tmp; std::array<double, kAir> airH {}; std::array<float, 4> outZ {};
    Settings target; int nRef = 0; float airZ = 0, aPow = 0.0002f, ref = 0, shown = -1, quant = -1, glided = 0, env = 0, side = 0, flat = 1, mix = 1, vol = 1, twin = 0, bend = 0, mouthNow = 0, lastOut = 60, lim = 0.999f; std::array<float, 3> heatV {}, heatG {}, heatT {}; uint32_t rng = 1;
};
} // namespace mirage
