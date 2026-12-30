// Tonal Constellation, motor de voz. Una sola pasada: escucha, decide la nota y canta.
//  1. escucha: el periodo de la voz y una marca, con fraccion de muestra, en cada golpe de las cuerdas
//  2. decide: primero las correcciones a mano (Plan) y encima el automatico; de ahi sale la nota de cada golpe
//  3. canta: separa la boca de las cuerdas, repite los golpes al paso nuevo y los vuelve a pasar por la misma boca
// Donde no hay nada que corregir (nota ya afinada, consonantes, aire) sale el audio original, muestra por muestra. Sin JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace tonal
{
// Correcciones a mano ya calculadas, cada 5 ms sobre el tiempo del proyecto. No cambia mientras suena: se hace otro y se reemplaza.
struct Plan
{
    static constexpr double kHop = 0.005; int64_t first = 0; struct Cell { float shift = 0, formant = 0, gain = 1; uint8_t lock = 0, edited = 0; }; std::vector<Cell> cells; bool any = false;
    Cell at (double sec) const { const double f = sec / kHop - (double) first; const int64_t i = (int64_t) std::floor (f); if (i < 0 || i + 1 >= (int64_t) cells.size()) return {}; const auto &a = cells[(size_t) i], &b = cells[(size_t) i + 1]; const float w = (float) (f - (double) i); Cell c; c.shift = a.shift + (b.shift - a.shift) * w; c.formant = a.formant + (b.formant - a.formant) * w; c.gain = a.gain + (b.gain - a.gain) * w; c.lock = w < 0.5f ? a.lock : b.lock; c.edited = a.edited | b.edited; return c; }
};
struct Settings
{
    bool autoOn = true, manualOn = false, midi = false, quality = true; float speed = 0.04f, human = 0.35f, vibrato = 1, tolerance = 0.1f, formant = 0, mix = 1, volume = 1; uint32_t notes = 0xfff; int voice = 1;          // speed en segundos; tolerance en semitonos; notes: que teclas valen; voice: 0 grave, 1 media, 2 aguda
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
        const int m = std::max (1, (int) std::lround (rate / 48000.0)); for (auto& r : down) r.prepare (m); for (auto& r : up) r.prepare (m); host = rate; sr = rate / m; M = m; phase = 0; low0 = target.voice == 0 ? 62.0 : target.voice == 1 ? 78.0 : 125.0; core = (int) std::lround (sr * (0.0142 + 1.92 / low0 + (target.quality ? 0.480 : 0.0))); latency = core * M + down[0].delay() * 2; order = std::clamp ((int) (sr / 1000) + 6, 12, kMaxOrder);
        for (auto* b : { &dl, &dr, &x, &s, &lp }) b->assign (kRing, 0.0f); dec.assign (kDec, 0.0f); v0 = Stream(); v0.l.assign (kRing, 0.0f); v0.r.assign (kRing, 0.0f); dry.assign (kRing, 1.0f); D = std::max (1, (int) std::lround (sr / 12000.0)); hop = (int) std::lround (sr * 0.004); ahead = (int) std::lround (sr * 0.0135);
        for (int i = 0; i < 2; ++i) low[i].lowpass (1500 / sr, i == 0 ? 0.541 : 1.307); high.highpass (50 / sr, 0.707); now = 0; lastUi = 0; nMarks = nDone = 0; T = 0; lastFound = 0; calm = 0; inSeg = false; odd = quiet = 0; corr = 0; noteNow = -1; since = 0; fresh = true; inEnv = 0; nDec = 0; lastNote = -1; env = 0; side = 0; flat = 1; mix = target.mix; vol = target.volume; nZones = 0; zones.fill ({}); gainNow = 1; midiNote = -1; qHead = qTail = 0; for (auto& d : held) d = false; nHeld = 0;
        if (tw.empty()) { tw.resize (kN / 2); for (int i = 0; i < kN / 2; ++i) tw[(size_t) i] = std::polar (1.0, -2 * kPi * i / kN); for (int f = 0; f < kPhase; ++f) for (int t = 0; t < kTaps; ++t) { const double u = t - (kTaps / 2 - 1) - (double) f / kPhase, w = std::abs (u) < kTaps / 2 ? 0.5 + 0.5 * std::cos (kPi * u / (kTaps / 2)) : 0.0; sinc[(size_t) f][(size_t) t] = (float) ((std::abs (u) < 1e-9 ? 1.0 : std::sin (kPi * u) / (kPi * u)) * w); } }
        for (auto& e : envs) e.fill (-20.0f); for (auto& mo : mouths) mo.id = -1; { double t = 0; for (int i = 0; i < kAir; ++i) { const double u = i - kAir / 2, fc = 5200 / sr, w = 0.5 + 0.5 * std::cos (2 * kPi * u / (kAir + 1)); airH[(size_t) i] = (u == 0 ? 2 * fc : std::sin (2 * kPi * fc * u) / (kPi * u)) * w; t += airH[(size_t) i]; } for (auto& h : airH) h /= t; } uiPitch = -1; uiOut = -1; uiNote = -1; uiLevel = 0; for (auto& h : histo) h = 0.0f; control();
    }
    int getLatency() const { return latency; }
    void setSettings (const Settings& t) { target = t; }
    // en que segundo del proyecto cae la siguiente muestra que entra; sec < 0: detenido (sin correcciones a mano)
    void setTime (double sec) { const Zone& last = zones[(size_t) ((nZones + 7) % 8)]; const double off = sec < 0 ? -1e9 : sec - (double) now / sr; if (nZones == 0 || std::abs (off - last.off) > 0.0004) { zones[(size_t) (nZones % 8)] = { now, off }; ++nZones; } }
    void setPlan (const Plan* p) { plan = p; }                                      // quien llama se encarga de que siga vivo durante process
    // later: muestras que espera la nota, para caer junto con la voz ya retrasada
    void noteOn (int n, int later = 0) { push (1, n, later); } void noteOff (int n, int later = 0) { push (0, n, later); } void allOff() { qHead = qTail; for (auto& h : held) h = false; nHeld = 0; }

    void process (const float* a, const float* b, float* c, float* d, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float l = a[i], r = b[i]; if (! std::isfinite (l)) l = 0; if (! std::isfinite (r)) r = 0; l = std::clamp (l, -8.0f, 8.0f); r = std::clamp (r, -8.0f, 8.0f); const float l0 = l, r0 = r;
            if (M == 1) { one (l, r); c[i] = l; d[i] = r; } else { down[0].push (l); down[1].push (r); float pl = 0, pr = 0; if (phase == 0) { pl = down[0].out(); pr = down[1].out(); one (pl, pr); pl *= (float) M; pr *= (float) M; } up[0].push (pl); up[1].push (pr); c[i] = up[0].out(); d[i] = up[1].out(); if (++phase == M) phase = 0; }
            const float pk = std::max (std::abs (c[i]), std::abs (d[i])); env = pk > env ? pk : env * rLim() + pk * (1 - rLim()); const float ip = std::max (std::abs (l0), std::abs (r0)); inEnv = ip > inEnv ? ip : inEnv * (0.99999f) ; const float top = std::max (0.98f, inEnv * 1.15f) * std::max (1.0f, vol * gainNow); if (env > top) { c[i] *= top / env; d[i] *= top / env; }
        }
    }
    // para la pantalla: la forma de la boca (48 bandas, 0..1), nota que entra y que sale
    std::atomic<float> uiPitch { -1 }, uiIn { -1 }, uiOut { -1 }, uiNote { -1 }, uiLevel { 0 }; std::array<std::atomic<float>, 12> histo {};     // histo: cuanto se ha cantado de cada nota, para detectar el tono
    int method = 1;      // method 0: sin separar (solo para comparar en las pruebas)

private:
    void push (int kind, int n, int later) { if (qTail - qHead >= 256) { note (queue[(size_t) (qHead % 256)]); ++qHead; } queue[(size_t) (qTail++ % 256)] = { now + later / M, kind, n & 127 }; }
    struct Ev { int64_t t; int kind, n; }; void note (const Ev& e) { auto& h = held[(size_t) e.n]; if (e.kind) { if (! h) { h = true; ++nHeld; } midiNote = e.n; return; } if (h) { h = false; --nHeld; } if (midiNote == e.n && nHeld > 0) for (int i = 127; i >= 0; --i) if (held[(size_t) i]) { midiNote = i; break; } }
    static constexpr double kPi = 3.14159265358979;
   #ifndef TONAL_SMOOTH
    #define TONAL_SMOOTH 0.010
   #endif
    static constexpr double kSmooth = TONAL_SMOOTH; static constexpr int kRing = 1 << 16, kMask = kRing - 1, kDec = 1 << 13, kMarks = 1024, kMaxOrder = 60, kPhase = 64, kTaps = 16, kMaxLag = 400, kGrain = 4096, kAir = 33;
    using C = std::complex<double>;
    struct Biquad { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; void lowpass (double f, double q) { const double w = 2 * kPi * f, k = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al; b1 = (1 - k) / a0; b0 = b2 = b1 / 2; a1 = -2 * k / a0; a2 = (1 - al) / a0; z1 = z2 = 0; } void highpass (double f, double q) { const double w = 2 * kPi * f, k = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al; b1 = -(1 + k) / a0; b0 = b2 = -b1 / 2; a1 = -2 * k / a0; a2 = (1 - al) / a0; z1 = z2 = 0; } float run (float in) { const double y = b0 * in + z1; z1 = b1 * in - a1 * y + z2 + 1e-20; z2 = b2 * in - a2 * y; return (float) y; } };
    struct Mark { double pos = 0, c = 0; float T = 0, midi = 0, rms = 0; bool voiced = false, first = false; float in = 0; int note = -1; bool lock = false; };             // pos: cadena de correlacion; c: centro real del golpe
    struct Zone { int64_t from = 0; double off = -1e9; }; struct Mouth { int64_t id = -1; std::array<double, kMaxOrder + 1> a {}; double g = 1; }; struct Stream { double next = 0; bool on = false; std::vector<float> l, r; double lastTs = 0; int64_t lastMark = -1; float pIn = 0, pOut = 0, level = 1; };
    size_t at (int64_t t) const { return (size_t) (t & kMask); }
    float rLim() const { return lim; }
    const Mark& mk (int64_t i) const { return marks[(size_t) (i % kMarks)]; }

    void one (float& l, float& r)
    {
        const auto w = (size_t) (now & kMask); dl[w] = l; dr[w] = r; const float m = 0.5f * (l + r), sd = 0.5f * (l - r); x[w] = m; s[w] = sd; side += (std::abs (sd) - side) * 0.0005f; const float f = low[1].run (low[0].run (high.run (m))); lp[w] = f; if (now % D == 0) dec[(size_t) ((now / D) & (kDec - 1))] = f;
        if (now % hop == hop - 1) { analyse(); while (nDone < nMarks && (double) now >= mk (nDone).pos + 1.35 * mk (nDone).T + 1) finish (nDone++); } if ((now & 15) == 0) control();
        const int64_t t = now - core; ++now; const auto q = at (t); auto& v = v0; { const float in = x[q]; v.pIn += (in * in - v.pIn) * aPow; v.pOut += (v.l[q] * v.l[q] - v.pOut) * aPow; v.level += ((v.pIn > 1e-9f ? std::clamp (std::sqrt ((v.pIn + 1e-9f) / (v.pOut + 1e-9f)), 0.55f, 1.7f) : 1.0f) - v.level) * aPow; } const float a = v.l[q] * v.level, b = v.r[q] * v.level; v.l[q] = v.r[q] = 0;
        const float want = t < 0 ? 1.0f : dry[q]; flat += std::clamp (want - flat, -slewWet, slewDry); dry[q] = 1; const float xl = dl[q], xr = dr[q], f01 = 0.5f - 0.5f * fastCos (flat), wet = mix * (1 - f01), g = vol * gainNow; l = (xl + (a - xl) * wet) * g; r = (xr + (b - xr) * wet) * g; uiLevel.store (std::max (std::abs (l), uiLevel.load (std::memory_order_relaxed) * 0.9997f), std::memory_order_relaxed);
    }
    static float fastCos (float u) { const float p = u * 2 - 1; return -(p * (1.5f - 0.5f * p * p)); }                  // de 1 a -1, suave en las orillas

    //==== escuchar =============================================================
    float nsdf (int64_t mid, int tau, int W) const { const int64_t o = mid - (tau + W) / 2; float ab = 0, e = 1e-9f; for (int j = 0; j < W; ++j) { const float a = dec[(size_t) ((o + j) & (kDec - 1))], b = dec[(size_t) ((o + j + tau) & (kDec - 1))]; ab += a * b; e += a * a + b * b; } return 2 * ab / e; }
    void analyse()
    {
        const int64_t mid = now - ahead; const double fs = sr / D; const int W = (int) (fs * 0.012), lo = std::max (3, (int) (fs / 1100)), hi = std::min (kMaxLag - 2, (int) (fs / low0)); const int64_t dm = mid / D; float rms = 0; for (int j = -W; j < W; ++j) { const float a = dec[(size_t) ((dm + j) & (kDec - 1))]; rms += a * a; } rms = std::sqrt (rms / (float) (2 * W)); double found = 0; float clarity = 0;
        if (rms > 0.0006f && now > core)
        {
            for (int t = lo - 1; t <= hi + 1; ++t) nd[(size_t) t] = nsdf (dm, t, W); struct Peak { double t; float v; }; std::array<Peak, 48> pk; int n = 0; float best = 0; bool neg = false;
            for (int t = lo; t <= hi && n < 48; ++t) { const float a = nd[(size_t) t - 1], b = nd[(size_t) t], d = nd[(size_t) t + 1]; neg = neg || b < 0.2f || t > lo + 4; if (neg && b > a && b >= d && b > 0.3f) { const float den = a - 2 * b + d, o = den < -1e-9f ? 0.5f * (a - d) / den : 0; pk[(size_t) n++] = { t + (double) o, b - 0.25f * (a - d) * o }; best = std::max (best, pk[(size_t) n - 1].v); } }
            int pick = -1, near = -1; for (int i = 0; i < n; ++i) { if (pick < 0 && pk[(size_t) i].v >= 0.90f * best) pick = i; if (T > 0 && std::abs (std::log2 (pk[(size_t) i].t * D / T)) < 0.2 && pk[(size_t) i].v >= 0.80f * best) near = i; }
            if (pick >= 0) { if (near >= 0 && near != pick && ++odd < 5) pick = near; else if (near == pick || near < 0 || odd >= 5) odd = 0; found = pk[(size_t) pick].t * D; clarity = pk[(size_t) pick].v; }
        }
        if (found > 0) { const int h = (int) (sr * 0.006), k = std::max (1, (int) std::lround (sr / 44100)); float e = 1e-9f, d = 0; for (int64_t t = mid - h; t < mid + h; t += k) { const float a = x[at (t)], b = x[at (t - k)]; e += a * a; d += (a - b) * (a - b); } if (d / e > 0.30f) found = 0; }     // una "s" casi solo tiene agudos
        // una consonante puede parecer una nota lejisima por un instante: para creerle tiene que repetirse, y dentro de una nota no se vale brincar asi
        const double before2 = lastFound; lastFound = found; const bool steady = found > 0 && before2 > 0 && std::abs (std::log2 (found / before2)) < 0.17; const bool voiced = found > 0 && clarity > (inSeg ? 0.45f : 0.68f) && (inSeg ? T <= 0 || std::abs (std::log2 (found / T)) < 0.45 : steady); const double air = 0.005 * sr;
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
       #if TONAL_DIAG
        fprintf (diag, "%lld %d %d %.3f %.3f %.4f %.4f\n", (long long) id, m.voiced, m.first, m.pos, m.c, m.T, m.midi);
       #endif
        if (id > 0 && m.c <= mk (id - 1).c + 4) m.c = mk (id - 1).c + 4;
        // un pedacito con tono de menos de 35 ms entre dos consonantes no es una nota: se deja como lo cantaste
        if (target.quality && id > 0 && (! m.voiced || m.first) && mk (id - 1).voiced) { int64_t k = id - 1; const double end = mk (k).c; while (k > 0 && k > nDone - kMarks + 16 && ! mk (k).first && mk (k - 1).voiced && end - mk (k).c < 0.05 * sr) --k; if (end - mk (k).c < 0.035 * sr) for (int64_t q = std::max (k, nDec); q < id; ++q) marks[(size_t) (q % kMarks)].voiced = false; }
    }
    // filtro de la boca a partir de dos envolventes mezcladas y estiradas
    void lpc (const std::array<float, kBins>& A, const std::array<float, kBins>& B, float w, double phi, std::array<double, kMaxOrder + 1>& a, double& gain)
    {
        constexpr int n = kN / 2; const bool two = w > 0.001f; for (int k = 0; k <= n / 2; ++k) { const double q = 2 * k / phi; const int j = std::min (kBins - 2, (int) q); const float f = (float) std::min (1.0, q - j); float v = A[(size_t) j] + (A[(size_t) j + 1] - A[(size_t) j]) * f; if (two) v += (B[(size_t) j] + (B[(size_t) j + 1] - B[(size_t) j]) * f - v) * w; const double e = std::exp (v); z[(size_t) k] = e; if (k > 0 && k < n / 2) z[(size_t) (n - k)] = e; }
        fft (z, n); std::array<double, kMaxOrder + 1> r {}; for (int k = 0; k <= order; ++k) { const double q = 2 * kPi * 20 * k / sr; r[(size_t) k] = z[(size_t) k].real() * std::exp (-0.5 * q * q); } r[0] = r[0] * (1 + 3e-7) + 1e-14; double err = r[0]; a.fill (0); a[0] = 1; for (int i = 1; i <= order; ++i) { double v = r[(size_t) i]; for (int j = 1; j < i; ++j) v += a[(size_t) j] * r[(size_t) (i - j)]; const double k = -v / err; std::array<double, kMaxOrder + 1> t = a; for (int j = 1; j < i; ++j) a[(size_t) j] = t[(size_t) j] + k * t[(size_t) (i - j)]; a[(size_t) i] = k; err *= 1 - k * k; if (err <= 0) { err = 1e-20; break; } } gain = std::sqrt (err);
    }

    //==== decidir la nota =====================================================
    double timeOf (double pos) const { for (int k = 1; k <= std::min (nZones, 8); ++k) { const auto& z2 = zones[(size_t) ((nZones - k) % 8)]; if (pos >= (double) z2.from || k == std::min (nZones, 8)) return z2.off < -1e8 ? -1.0 : pos / sr + z2.off; } return -1.0; }
    Plan::Cell cell (double pos) const { if (plan == nullptr || ! target.manualOn || ! plan->any) return {}; const double s2 = timeOf (pos); return s2 < 0 ? Plan::Cell() : plan->at (s2); }
    bool allowed (int n) const { const int c = ((n % 12) + 12) % 12; if (target.midi) { if (nHeld == 0) return false; for (int i = c; i < 128; i += 12) if (held[(size_t) i]) return true; return false; } return (target.notes >> c) & 1u; }
    int nearest (float p) const { int best = -1; float d = 99; const int c = (int) std::lround (p); for (int n = c - 7; n <= c + 7; ++n) if (allowed (n) && std::abs ((float) n - p) < d) { d = std::abs ((float) n - p); best = n; } return best; }
    // Primero se decide que nota es cada golpe, oyendo lo que ya paso y lo que viene. Un vibrato o un brinco corto no cambian de nota.
    void decide()
    {
        auto& m = marks[(size_t) (nDec % kMarks)]; const int64_t j = nDec++; m.note = -1; if (! m.voiced) { noteNow = -1; return; } const auto h = cell (m.c); m.in = m.midi + h.shift; m.lock = h.lock != 0; const bool start = m.first || j == 0 || ! mk (j - 1).voiced; if (start) noteNow = -1;
        auto med = [&] (double from, double to) { int n = 0; for (int64_t k = j; k >= 0 && k > nDone - kMarks + 8; --k) { const Mark& q = mk (k); if (! q.voiced || q.c - m.c < from) break; if (n < 200) pool[(size_t) n++] = k == j ? m.in : q.in; if (q.first) break; } for (int64_t k = j + 1; k < nDone; ++k) { const Mark& q = mk (k); if (! q.voiced || q.first || q.c - m.c > to) break; if (n < 200) pool[(size_t) n++] = q.midi + h.shift; } std::nth_element (pool.begin(), pool.begin() + n / 2, pool.begin() + n); return pool[(size_t) (n / 2)]; };
        const bool far = target.quality; const float aim = med (start ? 0 : (far ? -0.055 : -0.030) * sr, (far ? (start ? 0.140 : 0.055) : 0.030) * sr); const int best = nearest (aim); if (best < 0) { noteNow = -1; return; }
        if (noteNow < 0 || ! allowed (noteNow)) noteNow = best; else if (best != noteNow) { const float a = std::abs (aim - (float) noteNow), b = std::abs (aim - (float) best); if (a > b + 0.22f) { if (! far || a > 1.6f) noteNow = best; else { const float later = med (0, 0.130 * sr); if (std::abs (later - (float) noteNow) > std::abs (later - (float) best) + 0.10f) noteNow = best; } } } m.note = noteNow;
    }
    // La nota completa a la que pertenece un golpe: donde esta su centro y cuanto dura
    struct Run { int note = -1; float centre = 0, swing = 0; double length = 0; int64_t a = 0, b = 0; };
    Run run (int64_t j)
    {
        Run q; const Mark& m = mk (j); q.note = m.note; q.a = q.b = j; const double most = 0.55 * sr; while (q.a > 0 && q.a > nDone - kMarks + 8 && ! mk (q.a).first && mk (q.a - 1).voiced && mk (q.a - 1).note == m.note && m.c - mk (q.a - 1).c < most) --q.a; while (q.b + 1 < nDec && mk (q.b + 1).voiced && ! mk (q.b + 1).first && mk (q.b + 1).note == m.note) ++q.b;
        const double A = mk (q.a).c, B = mk (q.b).c; q.length = (B - A) / sr; const double cut = std::min (0.045 * sr, 0.22 * (B - A)); int n = 0; const int64_t st = 1 + (q.b - q.a) / 190; for (int64_t k = q.a; k <= q.b; k += st) { const Mark& w = mk (k); if (w.c >= A + cut && w.c <= B - cut) pool[(size_t) n++] = w.in; } if (n == 0) { q.centre = m.in; return q; }
        std::sort (pool.begin(), pool.begin() + n); const int l = n * 3 / 10, h = std::max (l + 1, n * 7 / 10); float s2 = 0; for (int i = l; i < h; ++i) s2 += pool[(size_t) i]; q.centre = s2 / (float) (h - l); q.swing = 0.5f * (pool[(size_t) std::min (n - 1, n * 17 / 20)] - pool[(size_t) (n * 3 / 20)]); return q;
    }
    float tuned (const Mark& m, int64_t j, double Ts, float in, bool lock)          // in: la nota ya con la correccion a mano
    {
        const bool start = fresh; fresh = false; const double dt = Ts / sr; while (nDec <= j && nDec < nDone) decide(); const Mark& me = mk (j); if (me.note < 0) { if (start) corr = 0; corr *= (float) std::exp (-dt / 0.03); uiNote = -1; return in + corr; }
        const Run q = run (j); uiNote = (float) me.note; if (me.note != lastNote || start) since = 0; since += (float) dt; lastNote = me.note;
        float slow = 0, sw = 0; const double sg = 0.050 * sr; auto add2 = [&] (const Mark& w) { const double d = (w.c - m.c) / sg; const float g = (float) std::exp (-0.5 * d * d); slow += (w.voiced && w.in > 0 ? w.in : w.midi) * g; sw += g; }; for (int64_t k = j; k >= q.a && m.c - mk (k).c < 2.4 * sg; --k) add2 (mk (k)); for (int64_t k = j + 1; k <= q.b && mk (k).c - m.c < 2.4 * sg; ++k) add2 (mk (k)); slow = slow / sw + (in - me.in);
        const float centre = q.centre + (in - me.in), drift = slow - centre, fast = in - slow, N = (float) me.note; const float sp = target.speed, hs = std::clamp ((since - 0.08f) / 0.2f, 0.0f, 1.0f) * target.human;
        // Velocidad: en 0 aplana todo; al subir deja pasar primero el vibrato y luego el movimiento lento. El centro se corrige siempre.
        const float fF = std::exp (-std::pow (sp / 0.016f, 1.4f)) * (1 - 0.6f * hs), dF = std::exp (-std::pow (sp / 0.110f, 1.1f)) * (1 - 0.7f * hs); const float keepV = (1 - fF) * (1 + (target.vibrato - 1) * std::clamp ((since - 0.06f) / 0.12f, 0.0f, 1.0f)); float out = N + drift * (1 - dF) + fast * keepV, quick = fast * (keepV - 1);
        const float k0 = std::clamp ((sp - 0.006f) / 0.030f, 0.0f, 1.0f); if (target.tolerance > 0.004f) { const float e = std::max (std::abs (N - centre), 0.35f * q.swing), u = std::clamp ((e - target.tolerance * 0.75f) / (target.tolerance * 0.5f), 0.0f, 1.0f), w = u * u * (3 - 2 * u), w2 = 1 - (1 - w) * k0; out = in + (out - in) * w2; quick *= w2; } if (lock) { out = in; quick = 0; }
        float want = out - in; if (! lock && k0 > 0) { const float own = std::clamp (((float) q.length - 0.055f) / 0.075f, 0.0f, 1.0f); if (own < 1) { float from = corr; if (start || from == 0) { from = 0; if (q.b + 1 < nDec && mk (q.b + 1).voiced && mk (q.b + 1).note >= 0 && ! mk (q.b + 1).first) { const Run nx = run (q.b + 1); from = (float) nx.note - nx.centre; } } want = from + (want - from) * (1 - k0 * (1 - own)); quick *= 1 - k0 * (1 - own); } }     // una nota de paso no se jala: sigue a sus vecinas
        const double tau = lock ? 0.02 : std::min (0.045, 0.55 * sp); { const float edge = (float) std::clamp (std::min (m.c - mk (q.a).c, mk (q.b).c - m.c) / (0.035 * sr), 0.0, 1.0); quick *= edge * edge * (3 - 2 * edge); } want -= quick; if (start) corr = want; else corr += (want - corr) * (float) (tau < 0.0008 ? 1.0 : 1 - std::exp (-dt / tau)); return in + corr + quick;     // el vibrato se calma o crece a tiempo; lo que se suaviza es el cambio de nota
    }
    void control()
    {
        while (qHead != qTail && queue[(size_t) (qHead % 256)].t <= now) note (queue[(size_t) (qHead++ % 256)]); const auto& t = target; auto ease = [&] (float& v, float to, double sec) { v += (to - v) * (float) (1 - std::exp (-16 / (sec * sr))); }; ease (mix, t.mix, 0.03); ease (vol, t.volume, 0.03); lim = (float) std::exp (-1 / (0.12 * host)); aPow = (float) (1 - std::exp (-1 / (0.09 * sr))); slewDry = (float) (1 / (0.012 * sr)); slewWet = (float) (1 / (0.006 * sr));
        while (nDec < nDone && nDone > 0 && (mk (nDec).c + 0.15 * sr < mk (nDone - 1).c || nDone - nDec > 400)) decide(); ease (gainNow, cell ((double) (now - core)).gain, 0.006); sing (v0, (double) (now - core));
    }

    //==== cantar ===============================================================
    void sing (Stream& v, double u)
    {
        if (nDone < 3) return;
        for (int guard = 0; guard < 40; ++guard)
        {
            if (! v.on || v.next < u - 0.03 * sr) { v.next = u + 0.012 * sr; for (int64_t k = nDone - 1; k > 0 && k > nDone - kMarks + 16; --k) if (mk (k - 1).c < v.next) { v.next = mk (k).c; break; } v.on = true; v.lastMark = -1; v.lastTs = 0; } int64_t j = nDone - 1; const int64_t first = std::max<int64_t> (0, nDone - kMarks + 16); const double at0 = v.next; while (j > first && mk (j).c > at0) --j; if (j + 1 >= nDone && at0 > mk (j).c + 0.5 * mk (j).T) return;       // falta oir un poco mas
            const Mark a = mk (j), b = j + 1 < nDone ? mk (j + 1) : a; const float w = b.c > a.c ? (float) std::clamp ((at0 - a.c) / (b.c - a.c), 0.0, 1.0) : 0.0f; int64_t pick = w > 0.5f ? j + 1 : j; Mark m = w > 0.5f ? b : a;
            if (v.next - std::max (a.T, b.T) * 1.1 > u + 17) return; double Ts = m.T;
            if (! m.voiced) { if (pick == v.lastMark && pick + 1 < nDone) { ++pick; m = mk (pick); } else if (pick == v.lastMark) return; if (! m.voiced) { v.next = std::max (v.next, m.c); const double nx = pick + 1 < nDone ? mk (pick + 1).c : v.next + m.T; Ts = std::max (8.0, nx - v.next); } }
            const auto hand = cell (v.next); const float mouth = std::clamp (target.formant + hand.formant, -18.0f, 18.0f); const bool idle = ! target.autoOn && (plan == nullptr || ! target.manualOn || ! plan->any); bool same = std::abs (mouth) < 0.02f;
            if (m.voiced)
            {
                if (a.voiced && b.voiced && ! b.first) m.midi = a.midi + (b.midi - a.midi) * w; const float in = m.midi + hand.shift; float out = in; if (target.autoOn) out = tuned (m, pick, Ts, in, hand.lock != 0); else { corr = 0; noteNow = -1; uiNote = -1; } out = std::clamp (out, 22.0f, 103.0f); uiOut = out; uiIn = m.midi;
                { const int c = ((int) std::lround (m.midi) % 12 + 12) % 12; histo[(size_t) c].store (histo[(size_t) c].load (std::memory_order_relaxed) * 0.99985f + (float) (Ts / sr) * std::min (1.0f, m.rms * 12), std::memory_order_relaxed); }
                Ts = sr / (440 * std::exp2 ((out - 69) / 12.0));
                // si casi no hay nada que mover, los golpes se van acomodando encima de los originales y sale el audio tal cual
                const float gap = out - m.midi; if (std::abs (gap) < 0.05f) { const double e = (w > 0.5f ? b.c : a.c) - v.next, T1 = m.T; const bool near = std::abs (gap) < 0.004f && std::abs (e) < 0.10 * T1; calm += Ts; const bool settle = ! moved || calm > 0.07 * sr; const double most = T1 * (moved ? 0.0035 : 0.010 + 0.25 * std::min (0.12, (double) std::abs (b.midi - a.midi))); if (settle) { v.next += near ? e : std::clamp (e, -most, most); if (near || std::abs (e) < 0.06 * T1) moved = false; }          /* solo si de veras ya no hay que corregir: si no, cada vibrato que cruza la nota la haria temblar */ same = same && std::abs (gap) < 0.03f && (idle || ! moved); if (std::abs (gap) >= 0.03f) moved = true; } else { same = false; moved = true; calm = 0; }
            }
            else { fresh = true; moved = false; calm = 0; uiOut = -1; }
            { const int64_t p0 = (int64_t) (v.next - 0.5 * (v.lastTs > 0 ? std::min (v.lastTs, 0.02 * sr) : Ts)), p1 = (int64_t) (v.next + Ts); for (int64_t p = std::max (p0, now - core); p < std::min<int64_t> (p1, now - core + kRing / 2); ++p) dry[at (p)] = same ? 1.0f : 0.0f; }
            grain (v, pick, j, w, m, v.next, Ts, std::exp2 ((double) mouth * (m.voiced ? 1.0 : 0.6) / 12)); v.lastMark = pick; v.lastTs = Ts; v.next += Ts;
        }
    }
    float read (const std::vector<float>& b, int64_t p, int f) const { const auto& t = sinc[(size_t) f]; float y = 0; for (int i = 0; i < kTaps; ++i) y += b[at (p + i - (kTaps / 2 - 1))] * t[(size_t) i]; return y; }
    void grain (Stream& v, int64_t id, int64_t j, float w, const Mark& m, double when, double Ts, double phi)
    {
        const double prev = id > 0 && mk (id - 1).c < m.c ? std::clamp (m.c - mk (id - 1).c, 0.5 * m.T, 1.5 * m.T) : m.T, nxt = id + 1 < nDone ? std::clamp (mk (id + 1).c - m.c, 0.5 * m.T, 1.5 * m.T) : m.T; const bool plain = method == 0; const int64_t o = (int64_t) std::floor (when); const double fr = when - (double) o, src = m.c - fr; const int64_t p0 = (int64_t) std::floor (src); const int ph = (int) std::lround ((src - (double) p0) * kPhase); const int64_t p = ph == kPhase ? p0 + 1 : p0; const int fi = ph == kPhase ? 0 : ph;
        const int L = std::min ((int) prev, kGrain / 4), R = std::min ((int) nxt, kGrain / 4), n = L + R + 1; std::array<double, kMaxOrder + 1> A, B; double ga = 1, gb = 1; if (! plain) { const auto &Em = envs[(size_t) (id % kMarks)], &E0 = envs[(size_t) (j % kMarks)], &E1 = envs[(size_t) (std::min (j + 1, nDone - 1) % kMarks)]; { auto& mo = mouths[(size_t) (id % 8)]; if (mo.id != id) { lpc (Em, Em, 0, 1, mo.a, mo.g); mo.id = id; } A = mo.a; ga = mo.g; } lpc (E0, E1, w, phi, B, gb); }
        const int order2 = order; float wide = 0; for (int i = 0; i < n; i += 3) wide = std::max (wide, std::abs (s[at (p - L + i)])); const bool st = wide > 1e-6f; for (int c = 0; c < (st ? 2 : 1); ++c)
        {
            const auto& in = c == 0 ? x : s; for (int i = -order2; i < n; ++i) raw[(size_t) (i + order2)] = read (in, p - L + i, fi); const double g0 = std::sqrt (std::clamp (Ts / m.T, 0.2, 4.0)); 
            for (int i = 0; i < n; ++i) { double e = 0; if (plain) e = raw[(size_t) (i + order2)]; else { const double* const h = raw.data() + i + order2; for (int q = 0; q <= order2; ++q) e += A[(size_t) q] * h[-q]; } const double t = i - L - fr * 0, wn = t < 0 ? 0.5 + 0.5 * std::cos (kPi * t / (L + 1)) : 0.5 + 0.5 * std::cos (kPi * t / (R + 1)); exc[(size_t) i] = e * wn * g0; }
            const double gain = plain ? 1 : gb / ga; // al bajar la nota quedan huecos entre golpe y golpe; el aire de la voz (arriba de unos 5 kHz) los cruza sin cortarse
            int len = n, shift = 0; const float air = plain || ! m.voiced ? 0.0f : (float) std::clamp ((Ts / m.T - 1.02) * 7.0, 0.0, 1.0);
            if (air > 0)
            {
                const int W = std::clamp ((int) std::min (Ts, (double) (now - 24) - m.c), n / 2, kGrain / 2 - 100), wl = 2 * W + 1, F = kAir / 2; for (int i = -order2 - F; i < wl + F; ++i) big[(size_t) (i + order2 + F)] = read (in, p - W + i, fi); for (int i = -F; i < wl + F; ++i) { double e = 0; const double* const h = big.data() + i + order2 + F; for (int q = 0; q <= order2; ++q) e += A[(size_t) q] * h[-q]; res[(size_t) (i + F)] = e; }
                shift = std::max (0, W - L); const int tot = std::max (n + shift, wl + std::max (0, L - W)); for (int i = tot - 1; i >= 0; --i) { const int o2 = i - shift; double e = o2 >= 0 && o2 < n ? exc[(size_t) o2] : 0.0; const int t = i - shift - L; if (std::abs (t) <= W) { double low2 = 0; const double* const h = res.data() + t + W; for (int q = 0; q < kAir; ++q) low2 += airH[(size_t) q] * h[q]; const double hi = h[F] - low2, wn = t < 0 ? (t >= -L ? 0.5 + 0.5 * std::cos (kPi * t / (L + 1)) : 0.0) : (t <= R ? 0.5 + 0.5 * std::cos (kPi * t / (R + 1)) : 0.0); e += air * hi * (std::cos (0.5 * kPi * t / (W + 1)) - wn * g0); } tmp[(size_t) i] = e; } std::copy (tmp.begin(), tmp.begin() + tot, exc.begin()); len = tot;
            }

            if (plain) { for (int i = 0; i < n; ++i) v.l[at (o - L + i)] += (float) exc[(size_t) i]; continue; }
            const int nn = len, ring = std::min (kGrain - nn - 1, (int) (0.022 * sr)); len = nn + ring; double tail = 0; double* const yo = raw.data() + kMaxOrder; std::fill (raw.begin(), raw.begin() + kMaxOrder, 0.0); std::array<double, kMaxOrder> rev; for (int q = 0; q < order2; ++q) rev[(size_t) q] = B[(size_t) (order2 - q)]; auto& L1 = v.l; auto& R1 = v.r;
            for (int i = 0; i < len; ++i) { double y = i < nn ? exc[(size_t) i] * gain : 0.0; { const double* const h = yo + i - order2; double t = 0, u = 0; int q = 0; for (; q + 1 < order2; q += 2) { t += rev[(size_t) q] * h[q]; u += rev[(size_t) q + 1] * h[q + 1]; } if (q < order2) t += rev[(size_t) q] * h[q]; y -= t + u; } yo[i] = y; double f = y; if (i >= nn) { f *= 0.5 + 0.5 * std::cos (kPi * (i - nn) / ring); tail = std::max (tail * 0.98, std::abs (y)); if (tail < 1e-7) break; } const auto q2 = at (o - L - shift + i); if (c == 0) { L1[q2] += (float) f; R1[q2] += (float) f; } else { L1[q2] += (float) f; R1[q2] -= (float) f; } }
        }
    }

    double host = 48000, sr = 48000, calm = 0, lastFound = 0, T = 0, off = 0, low0 = 78; int M = 1, phase = 0, latency = 0, core = 0, order = 54, D = 4, hop = 192, ahead = 648, odd = 0, quiet = 0, midiNote = -1, nHeld = 0, noteNow = -1, nZones = 0; int64_t now = 0, nMarks = 0, nDone = 0, nDec = 0; int lastNote = -1; std::array<float, 256> pool {}; int64_t  lastUi = 0; bool inSeg = false, fresh = true, moved = false; std::array<bool, 128> held {}; std::array<Ev, 256> queue {}; int qHead = 0, qTail = 0; std::array<Zone, 8> zones {}; const Plan* plan = nullptr;
    std::vector<float> dl, dr, x, s, lp, dec, dry; std::array<float, kMaxLag + 2> nd {}; std::array<Mark, kMarks> marks; std::array<std::array<float, kBins>, kMarks> envs; Stream v0; std::array<Mouth, 8> mouths; Biquad low[2], high; Rate down[2], up[2]; std::vector<C> tw; std::array<C, kN> z; std::array<std::array<float, kTaps>, kPhase> sinc; std::array<double, kGrain + 200> raw, exc, big, res, tmp; std::array<double, kAir> airH {};
    Settings target; float aPow = 0.0002f, env = 0, side = 0, flat = 1, mix = 1, vol = 1, lim = 0.999f, corr = 0, since = 0, inEnv = 0, gainNow = 1, slewDry = 0.002f, slewWet = 0.004f;
};
} // namespace tonal
