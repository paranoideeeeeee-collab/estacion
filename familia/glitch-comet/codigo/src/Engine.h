// Doce efectos en carriles. Cada bloque del patron prende el suyo; el sonido los recorre de arriba a abajo. Sin JUCE.
#pragma once
#include "Model.h"
#include <complex>

namespace comet
{
constexpr int kScaleN[4] = { 7, 7, 5, 5 };
constexpr int kScale[4][7] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 3, 5, 7, 10, 0, 0 }, { 0, 2, 4, 7, 9, 0, 0 } };
inline float inScale (float midi, int root, int scale) { float best = 1e9f, out = midi; const float base = std::floor ((midi - (float) root) / 12); for (int o = -1; o < 2; ++o) for (int i = 0; i < kScaleN[scale]; ++i) { const float n = (float) root + (base + (float) o) * 12 + (float) kScale[scale][i]; if (std::abs (n - midi) < best) { best = std::abs (n - midi); out = n; } } return out; }

class Engine
{
public:
    explicit Engine (Program& p) : prog (p) {}
    void prepare (double rate)
    {
        sr = rate; int64_t cap = 1; while (cap < (int64_t) (5.5 * sr)) cap <<= 1; mask = cap - 1; for (int f = 0; f < 4; ++f) for (auto& b : past[f]) b.assign ((size_t) cap, 0.0f); for (auto& b : line) b.assign ((size_t) cap, 0.0f); for (auto& b : grab) b.assign ((size_t) (4 * sr) + 8, 0.0f);
        N = 1024; while (sr > 50000.0 * N / 1024) N <<= 1; hop = N / 4; bins = N / 2 + 1; dMask = N * 4 - 1; for (auto* b : { &fL, &fR, &oL, &oR }) b->assign ((size_t) dMask + 1, 0.0f); win.resize ((size_t) N); tw.resize ((size_t) N / 2); z.assign ((size_t) N, {}); for (int i = 0; i < N; ++i) win[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * i / N)); for (int i = 0; i < N / 2; ++i) tw[(size_t) i] = std::polar (1.0f, (float) (-2 * kPi * i / N));
        for (auto& q : ch) { q.S.assign ((size_t) bins, 0.0f); q.ph = q.inst = q.last = q.S; q.X.assign ((size_t) bins, {}); q.H = q.Y = q.X; }
        lanes = {}; now = 0; beat = 0; lastStep = -1; lastScene = -1; echoD[0] = echoD[1] = 0; env = 0; for (auto& q : res) q = Bell {}; tuned = -1; mix = prog.mix; vol = volumeOf(); aOn = c (0.0012); aOff = c (0.0025); a30 = c (0.03); dcR = (float) std::exp (-1 / (0.0009 * sr)); rLim = (float) std::exp (-1 / (0.12 * sr)); hpC = c (1 / (2 * kPi * 160)); lpC = c (1 / (2 * kPi * 7500)); tick = 0; k5 = c (0.005); k80 = c (0.08); kTilt = c (1 / (2 * kPi * 1100));
    }
    // held: hay una tecla apretada; hold: solo suena mientras la haya
    void setTransport (bool play, double ppq, double tempo) { bpm = std::clamp (tempo, 20.0, 400.0); if (play) beat = ppq; }
    void setHold (bool only, bool held) { if (only != holdOnly || (only && held != holding)) { if (only && held) origin = beat; if (! only) origin = 0; lastStep = -1; } holdOnly = only; holding = held; }
    void restartFromHere() { origin = beat; lastStep = -1; }

    void process (const float* aL, const float* aR, float* bL, float* bR, int n)
    {
        const double inc = bpm / 60 / sr; bar = 240 / bpm * sr; const int sc = std::clamp (prog.scene.load(), 0, kScenes - 1); s = &prog.scenes[(size_t) sc]; if (sc != lastScene) { lastScene = sc; lastStep = -1; } steps = s->steps(); div = std::max (1, s->div.load()); const float swing = s->swing; const double loopBeats = (double) steps / div;
        for (int i = 0; i < n; ++i)
        {
            const float dl = clean (aL[i]), dr = clean (aR[i]); float l = dl, r = dr;
            double q = beat - origin; int64_t turn = (int64_t) std::floor (q / loopBeats + 1e-9); q = std::max (0.0, q - (double) turn * loopBeats); double at = q * div; int st = (int) (at + 1e-6);
            if (swing > 0.001f) { const int pair = st & ~1; if (pair + 1 < steps && at - pair < 1 + swing) st = pair; } st = std::min (st, steps - 1);
            if (st != lastStep || turn != lastTurn) { step (st, turn); lastStep = st; lastTurn = turn; } if (tick-- <= 0) { control(); tick = 15; }
            for (int o = 0; o < kFx; ++o) { const int f = prog.order[(size_t) o].load (std::memory_order_relaxed); lane (f, l, r); }
            mix += (prog.mix - mix) * a30; vol += (volNow - vol) * a30; l = (dl + (l - dl) * mix) * vol; r = (dr + (r - dr) * mix) * vol; const float pk = std::max (std::abs (l), std::abs (r)); env = pk > env ? pk : env * rLim + pk * (1 - rLim); const float g = env > 0.98f ? 0.98f / env : 1.0f; bL[i] = l * g; bR[i] = r * g; ++now; beat += inc;
        }
        double q = beat - origin; q -= std::floor (q / loopBeats) * loopBeats; uiPos = (float) (q / loopBeats); int bits = 0; for (int f = 0; f < kFx; ++f) if (lanes[(size_t) f].active) bits |= 1 << f; uiActive = bits;
    }
    std::atomic<float> uiPos { 0 }; std::atomic<int> uiActive { 0 };

private:
    static constexpr double kPi = 3.14159265358979;
    struct Svf { float a1 = 0, a2 = 0, a3 = 0, k = 1, s1[2] {}, s2[2] {}; float run (float x, int c, int type) { const float v3 = x - s2[c], v1 = a1 * s1[c] + a2 * v3, v2 = s2[c] + a2 * s1[c] + a3 * v3; s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c]; return type == 1 ? v2 : type == 2 ? x - k * v1 - v2 : type == 3 ? v1 * k : x - k * v1; } };
    struct Lane
    {
        bool active = false, skip = false; float w = 0, mix = 1, gl = 1, gr = 1; int filter = 0; Svf svf; Rng rng; std::array<float, kOwn> p {}; int timing = 0, mode = 0; double t = 0; // t: muestras desde que empezo el bloque
        float dcL = 0, dcR = 0, hL = 0, hR = 0, follow = 0, lvIn = 0, lvOut = 0; bool jump = false;      // dc: borra el clic cuando la lectura brinca
        int64_t tail = 0; double a = 0, b = 0, ph = 0, rate = 1, len = 1; int64_t src = 0; int k = 0; bool rev = false, live = true;
    };
    struct Grain { double pos = 0, age = 0, len = 0, fade = 1; bool on = false; };
    struct Channel { std::vector<float> S, ph, inst, last; std::vector<std::complex<float>> X, H, Y; };
    struct Bell { float b = 0, r = 0, g = 0, l1 = 0, l2 = 0, r1 = 0, r2 = 0, pl = 1, pr = 1; };

    static float clean (float v) { return std::isfinite (v) ? std::clamp (v, -8.0f, 8.0f) : 0.0f; }
    float c (double sec) const { return (float) (1 - std::exp (-1.0 / (sec * sr))); }
    float volumeOf() const { const float v = prog.volume; return v * v * 2.0408163f; }
    double span (const Lane& q, int k, double lo = 24) const { return std::max (lo, timeOf (q.p[(size_t) k], q.timing) * bar); }
    float read (int f, int c, double pos) const { pos = std::clamp (pos, (double) (now - mask + 4), (double) now); const auto i = (int64_t) std::floor (pos); return cubic (past[f][c], i, (float) (pos - (double) i), i + 2 <= now); }
    float cubic (const std::vector<float>& b, int64_t i, float x, bool full) const { auto g = [&] (int64_t k) { return b[(size_t) (k & mask)]; }; const float y1 = g (i), y2 = i + 1 <= now ? g (i + 1) : y1; if (! full || x == 0) return y1 + (y2 - y1) * x; const float y0 = g (i - 1), y3 = g (i + 2), c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * x + c2) * x + c1) * x + y1; }

    void step (int k, int64_t turn)
    {
        const bool resumed = lastStep < 0 || k != (lastStep + 1) % steps;
        for (int f = 0; f < kFx; ++f)
        {
            auto& q = lanes[(size_t) f]; const int c = s->cell (f, k); const bool may = prog.heard (f) && (! holdOnly || holding);
            if (c == 0 || ! may) { q.active = false; q.skip = false; continue; }
            if (c == 1 || resumed || (! q.active && ! q.skip)) { const auto h = hash3 (s->seed, (uint32_t) (f * 64 + s->startOf (f, k)), s->vary ? (uint32_t) turn : 0); q.rng.seed (h); q.skip = q.rng.u() >= s->get (f, Chance) && s->get (f, Chance) < 0.999f; q.active = ! q.skip; if (q.active) start (f); }
        }
    }
    void control()
    {
        volNow = volumeOf();
        for (int f = 0; f < kFx; ++f)
        {
            auto& q = lanes[(size_t) f]; if (! q.active && q.w < 1e-4f && ! (f >= Crystal && q.tail > 0)) continue; if (! prog.heard (f)) q.active = false;
            for (int k = 0; k < kOwn; ++k) if (fxDefs()[(size_t) f].k[(size_t) k].unit != Unit::none) q.p[(size_t) k] = s->get (f, k); q.timing = (int) s->get (f, Timing); q.mode = (int) s->get (f, Mode); q.mix = s->get (f, Mix); const float v = s->get (f, Vol), p = s->get (f, Pan); q.gl = v * std::min (1.0f, 1 - p); q.gr = v * std::min (1.0f, 1 + p);
            q.filter = (int) s->get (f, Filter); if (q.filter) { const float g = (float) std::tan (kPi * std::min (0.45, s->get (f, Cut) / sr)), res01 = s->get (f, Reso); auto& v2 = q.svf; v2.k = 1.4f * std::pow (0.045f, res01); v2.a1 = 1 / (1 + g * (g + v2.k)); v2.a2 = g * v2.a1; v2.a3 = g * v2.a2; }
            if (f == Crystal) tune (q);
        }
    }
    void start (int f)
    {
        auto& q = lanes[(size_t) f]; tick = 0; control(); q.t = 0; q.ph = 0; q.k = 0; q.live = true; q.rev = false; q.rate = 1; q.jump = q.w > 0.02f;
        switch (f)
        {
            case Repeat: grabbed = 0; q.len = span (q, 0); break;
            case Shuffle: q.src = INT64_MIN; slice (q); break;
            case Reverse: aim (q); break;
            case Stretch: q.a = (double) now; for (auto& g : grains) g.on = false; nextGrain = 0; break;
            case Tape: q.a = (double) now; break;
            case Ice: std::fill (oL.begin(), oL.end(), 0.0f); std::fill (oR.begin(), oR.end(), 0.0f); for (auto& p : perm) p = 0; permAt = 0; holdFrames = 0; for (auto& c2 : ch) std::fill (c2.S.begin(), c2.S.end(), 0.0f); for (int j = 4; j >= 0; --j) { spectral (now - 1 - j * hop); if (j == 4) for (auto& c2 : ch) std::fill (c2.S.begin(), c2.S.end(), 0.0f); } hopIn = hop; break;      // arranca con lo que ya sono, sin hueco
            case Echo: if (q.tail <= 0) { born = now; echoD[0] = echoD[1] = 0; for (int k = 0; k < 2; ++k) eHp[k] = eLp[k] = 0; } break;
            case Crystal: if (q.tail <= 0) for (auto& e : res) e.l1 = e.l2 = e.r1 = e.r2 = 0; break;
            default: break;
        }
    }
    void slice (Lane& q)
    {
        const float a = q.p[0], b = std::max (q.p[0], q.p[1]); const double L = std::max (64.0, timeOf (a + (b - a) * q.rng.u(), q.timing) * bar); const double oldLen = q.len; q.jump = q.jump || ! q.live; q.len = L; q.ph = 0; const bool had = q.src != INT64_MIN;
        if (q.rng.chance (q.p[3])) { if (! (had && ! q.live && oldLen >= L * 0.99 && q.rng.chance (q.p[4]))) { const int n = std::max (1, (int) (span (q, 2) / L + 0.01)); q.src = now - (int64_t) (L * (1 + q.rng.pick (n))); } q.live = false; q.rev = q.rng.chance (q.p[5]); q.jump = true; } else { q.live = true; q.rev = false; q.src = now; }
    }
    void aim (Lane& q) { q.len = span (q, 0, 90); q.a = (double) now - 1 - q.len; q.rate = std::exp2 (q.p[3] / 12.0); q.ph = std::max (0.0, (double) q.p[2] * q.len - 1); q.rev = q.p[2] >= q.p[1]; }

    //==== un carril ===============================================================
    void lane (int f, float& l, float& r)
    {
        auto& q = lanes[(size_t) f]; const auto w = (size_t) (now & mask); if (f == Repeat) { if (q.active && grabbed < (int64_t) grab[0].size() - 4) { grab[0][(size_t) grabbed] = l; grab[1][(size_t) grabbed] = r; ++grabbed; } } else if (f <= Tape) { past[f - 1][0][w] = l; past[f - 1][1][w] = r; } else if (f == Ice) { fL[(size_t) (now & dMask)] = l; fR[(size_t) (now & dMask)] = r; }
        const float to = q.active ? 1.0f : 0.0f; q.w += (to - q.w) * (q.active ? aOn : aOff); if (! q.active && q.w < 1e-4f) { q.w = 0; if (f < Crystal || q.tail <= 0) return; }
        float a = l, b = r, dry = 1; const bool jumps = f <= Tape;
        switch (f)
        {
            case Repeat: repeat (q, a, b); break; case Shuffle: shuffle (q, a, b); break; case Reverse: reverse (q, a, b); break; case Stretch: stretch (q, a, b); break; case Tape: tape (q, a, b); break; case Ring: ring (q, a, b); break;
            case Crush: crush (q, a, b); break; case Drive: drive (q, a, b); break; case Gate: gate (q, a, b); break; case Ice: ice (a, b); break; case Crystal: crystal (q, a, b); dry = q.w; break; default: echo (q, a, b); dry = 0; break;
        }
        if (jumps) { if (q.jump) { q.dcL = q.hL - a; q.dcR = q.hR - b; q.jump = false; } a += q.dcL; b += q.dcR; q.dcL *= dcR; q.dcR *= dcR; q.hL = a; q.hR = b; }
        if (q.filter) { a = q.svf.run (a, 0, q.filter); b = q.svf.run (b, 1, q.filter); } q.t += 1; a *= q.gl; b *= q.gr;
        if (f >= Crystal) { l = l * (1 - q.mix * dry) + a * q.mix; r = r * (1 - q.mix * dry) + b * q.mix; } else { const float m = q.mix * q.w; l += (a - l) * m; r += (b - r) * m; }
    }
    void repeat (Lane& q, float& a, float& b)
    {
        if (q.ph >= q.len) { q.ph -= q.len; ++q.k; const float u = (float) std::min (1.0, q.t / span (q, 2)); const double t0 = timeOf (q.p[0], q.timing), t1 = timeOf (q.p[1], q.timing); q.len = std::max (24.0, t0 * std::pow (t1 / t0, (double) u) * bar); q.rate = std::exp2 (std::round (q.p[4] * u) / 12.0); q.jump = true; }
        const bool back = q.k > 0 && (q.mode == 1 || (q.mode == 2 && (q.k & 1))); double pos = (back ? q.len - 1 - q.ph : q.ph) * q.rate; const double have = std::max (1.0, (double) grabbed - 2); pos = std::max (0.0, pos); if (q.k > 0 && pos > have) pos = std::fmod (pos, have); if (q.k > 0) { const auto i = (size_t) std::min (pos, (double) grab[0].size() - 6); const float x = (float) (pos - std::floor (pos)); a = grab[0][i] + (grab[0][i + 1] - grab[0][i]) * x; b = grab[1][i] + (grab[1][i + 1] - grab[1][i]) * x; }
        const float u = (float) (q.ph / q.len), fade = q.p[3] > 0.001f ? std::pow (std::max (0.0f, 1 - u), 6 * q.p[3] * q.p[3] + q.p[3]) : 1.0f; a *= fade; b *= fade; if (q.k > 0 && q.p[5] > 0) { const float g = 1 - q.p[5]; if (q.k & 1) { a *= g; b *= 1 + 0.25f * q.p[5]; } else { b *= g; a *= 1 + 0.25f * q.p[5]; } } q.ph += 1;
    }
    void shuffle (Lane& q, float& a, float& b) { if (q.ph >= q.len) slice (q); if (! q.live) { const double pos = (double) q.src + (q.rev ? q.len - 1 - q.ph : q.ph); a = read (0, 0, pos); b = read (0, 1, pos); } q.ph += 1; }
    void reverse (Lane& q, float& a, float& b)
    {
        const double lo = std::min (q.p[1], q.p[2]) * q.len, hi = std::max ((double) std::max (q.p[1], q.p[2]) * q.len, lo + 64); a = read (1, 0, q.a + q.ph); b = read (1, 1, q.a + q.ph); q.ph += q.rev ? -q.rate : q.rate;
        if (q.rev ? q.ph < lo : q.ph > hi) { if (q.mode == 1) { q.rev = ! q.rev; q.ph = q.rev ? hi : lo; } else { if (q.mode == 0) aim (q); q.ph = q.rev ? hi - 1 : lo; q.jump = true; } }
    }
    void stretch (Lane& q, float& a, float& b)
    {
        const float in = std::max (std::abs (a), std::abs (b)); q.follow += (in - q.follow) * (in > q.follow ? c5() : c80()); q.a += q.p[0]; q.a = std::clamp (q.a, (double) (now - mask + 4096), (double) now); const double rate = std::exp2 (q.p[4] / 12.0);
        if (nextGrain <= 0) { Grain* g = &grains[0]; for (auto& x : grains) { if (! x.on) { g = &x; break; } if (x.age > g->age) g = &x; } double L = q.p[1] * 0.001 * sr * std::exp2 (q.p[5] * 3 * std::min (1.0f, q.follow * 3)) * std::exp2 ((q.rng.u() * 2 - 1) * q.p[2] * 1.3); L = std::clamp (L, 0.002 * sr, 0.6 * sr); g->fade = std::max (0.0007 * sr, L * 0.5 * q.p[3]); g->len = L; g->age = 0; g->on = true; double from = q.a + (q.rng.u() - 0.5) * q.p[2] * L; g->pos = std::min (from, (double) now + std::min (0.0, (1 - rate) * L) - 2); if (q.t < 1) g->age = g->fade; nextGrain = L - g->fade; }        // el primer grano entra completo, para no perder el golpe
        nextGrain -= 1; a = b = 0; for (auto& g : grains) if (g.on) { const float v = (float) std::min ({ 1.0, g.age / g.fade, (g.len - g.age) / g.fade }), e = std::sin (std::max (0.0f, v) * 1.5707963f), e2 = v * (1 - q.p[3] * 0.5f) + e * q.p[3] * 0.5f; const double x = g.pos + g.age * rate; a += read (2, 0, x) * e2; b += read (2, 1, x) * e2; g.age += 1; if (g.age >= g.len) g.on = false; }
    }
    void tape (Lane& q, float& a, float& b)
    {
        const double T1 = span (q, 0), T2 = span (q, 1), cyc = T1 + T2; double t = q.t; const bool loops = q.mode == 1 || q.mode == 3; if (loops) { const int k = (int) (t / cyc); t -= k * cyc; if (k != q.k) { q.k = k; q.a = (double) now; q.jump = true; } } const bool upFirst = q.mode >= 2; const float cv = std::exp2 (q.p[2] * 2), lo = q.p[3]; float v;
        auto down = [&] (double x) { return std::pow (std::max (0.0f, 1 - (float) x), cv); }; if (upFirst) v = t < T2 ? 1 - down (t / T2) : loops ? down ((t - T2) / T1) : 1; else v = t < T1 ? down (t / T1) : loops ? 1 - down ((t - T1) / T2) : 0; v = lo + (1 - lo) * v; const float g = std::min (1.0f, v * 5); a = read (3, 0, q.a) * g; b = read (3, 1, q.a) * g; q.a = std::min ((double) now, q.a + v); q.a = std::max (q.a, (double) (now - mask + 4));
    }
    void ring (Lane& q, float& a, float& b)
    {
        const float in = std::max (std::abs (a), std::abs (b)); q.follow += (in - q.follow) * (in > q.follow ? c5() : c (q.p[5] * 0.001)); float f = q.p[0]; if ((((int64_t) q.t) & 15) == 0) { if (q.mode == 1) f = 440 * std::exp2 ((inScale (69 + 12 * std::log2 (std::max (20.0f, f) / 440), prog.root, prog.scale) - 69) / 12); f *= std::exp2 (q.p[4] * 3 * std::min (1.0f, q.follow * 3)); q.rate = std::min (0.45, f / sr); }
        q.ph += q.rate; if (q.ph >= 1) q.ph -= 1; const float x = (float) std::sin (2 * kPi * q.ph), y = (float) std::sin (2 * kPi * (q.ph + 0.5 * q.p[3])), d = q.p[1], o = q.p[2] * std::min (1.0f, q.follow * 1.3f); a = a * (1 - d + d * x * 1.35f) + x * o; b = b * (1 - d + d * y * 1.35f) + y * o;
    }
    void crush (Lane& q, float& a, float& b)
    {
        const float in = std::max (std::abs (a), std::abs (b)); q.follow += (in - q.follow) * (in > q.follow ? c5() : c (q.p[3] * 0.001)); q.lvIn += (in - q.lvIn) * (in > q.lvIn ? 0.05f : c80() * 0.3f); q.ph += std::min (1.0, q.p[1] * std::exp2 (q.p[2] * 3 * std::min (1.0f, q.follow * 3)) / sr); if (q.ph >= 1 || q.t < 1) { q.ph -= std::floor (q.ph); q.a = a; q.b = b; }
        const float ref = std::max (q.lvIn, 1e-5f), L = std::exp2 (q.p[0] - 1); auto z1 = [&] (double v) { const float x = std::clamp ((float) v / ref, -1.2f, 1.2f); return (q.mode == 0 ? std::trunc (x * L + (x >= 0 ? 0.4f : -0.4f)) / L : (std::floor (x * L) + 0.5f) / L) * ref; }; const float g = q.mode ? 0.8f : 1.0f; a = z1 (q.a) * g; b = z1 (q.b) * g;
    }
    float bend (float x, int m) const { switch (m) { case 0: return std::clamp (x, -1.0f, 1.0f); case 1: return std::tanh (x); case 2: return std::sin (x * 1.5707963f); default: { const float y = std::tanh (std::abs (x) * 1.4f) * 2 - 1; return y * std::min (1.0f, std::abs (x) * 8); } } }
    void drive (Lane& q, float& a, float& b)
    {
        const float g = std::pow (10.0f, q.p[0] / 20) * 1.4f, dl = a, dr = b, in = std::abs (a) + std::abs (b); float o[2]; const float x[2] = { a * g, b * g }; float* prev[2] = { &q.hL, &q.hR }; for (int k = 0; k < 2; ++k) { o[k] = 0.5f * (bend (0.5f * (x[k] + *prev[k]), q.mode) + bend (x[k], q.mode)); *prev[k] = x[k]; }
        auto& st = driveLp; for (int k = 0; k < 2; ++k) { st[k] += (o[k] - st[k]) * tiltC(); o[k] = st[k] * (1 - std::max (0.0f, q.p[1]) * 0.85f) + (o[k] - st[k]) * (1 + q.p[1]); if (q.mode == 3) { st[k + 2] += (o[k] - st[k + 2]) * a30 * 0.25f; o[k] -= st[k + 2]; } }
        q.lvIn += (in - q.lvIn) * c80(); q.lvOut += (std::abs (o[0]) + std::abs (o[1]) - q.lvOut) * c80(); if (q.t < 1) { q.lvIn = in + 0.02f; q.lvOut = q.lvIn * std::min (g, 1 / (q.lvIn + 0.1f)); } const float k = std::min (1.0f, 1.12f * (q.lvIn + 1e-6f) / (q.lvOut + 1e-5f)) * 1.25f * q.p[2]; a = o[0] * k + dl * q.p[3]; b = o[1] * k + dr * q.p[3];
    }
    void gate (Lane& q, float& a, float& b)
    {
        const double L = span (q, 0); const int n = std::clamp ((int) q.p[2], 2, kBars), k = (int) (q.t / L); const double u = q.t / L - k; const float to = u < q.p[3] ? s->bars[(size_t) (k % n)].load (std::memory_order_relaxed) : 0.0f; if (q.t < 1) q.a = q.w > 0.02f ? q.a : 1; q.a += (to - q.a) * (1 - std::exp (-1 / (0.0007 * sr + q.p[1] * q.p[1] * L * 0.5))); a *= (float) q.a; b *= (float) q.a;
    }
    void echo (Lane& q, float& a, float& b)
    {
        const double base = std::min (span (q, 0), (double) mask - 9) , wide = std::exp2 (std::abs (q.p[2]) * 0.6); const double want[2] = { std::min ((double) mask - 9, base * (q.p[2] < 0 ? wide : 1)), std::min ((double) mask - 9, base * (q.p[2] > 0 ? wide : 1)) }; float y[2]; const double sl = 1 - std::exp (-1 / (sr * (0.004 + 0.9 * q.p[1] * q.p[1])));
        for (int k = 0; k < 2; ++k) { if (echoD[k] < 1) echoD[k] = want[k]; echoD[k] += (want[k] - echoD[k]) * sl; const double pos = (double) now - echoD[k]; const auto i = (int64_t) std::floor (pos); y[k] = i - 1 < born ? 0.0f : cubic (line[k], i, (float) (pos - (double) i), true); }
        const float in = q.p[3] * q.w, fb = q.p[4], sl2 = a * in, sr2 = b * in; const bool pp = q.mode == 1; float w0 = pp ? 0.5f * (sl2 + sr2) + y[1] * fb : sl2 + y[0] * fb, w1 = pp ? y[0] * fb : sr2 + y[1] * fb; float* v[2] = { &w0, &w1 }; for (int k = 0; k < 2; ++k) { eHp[k] += (*v[k] - eHp[k]) * hpC; float x = *v[k] - eHp[k]; eLp[k] += (x - eLp[k]) * lpC; x = eLp[k]; if (std::abs (x) > 0.8f) x = std::copysign (0.8f + 0.4f * std::tanh ((std::abs (x) - 0.8f) * 2.5f), x); line[k][(size_t) (now & mask)] = x; }
        a = y[0] * q.p[5]; b = y[1] * q.p[5]; const float e = std::abs (y[0]) + std::abs (y[1]) + std::abs (w0) + std::abs (w1); if (q.active || e > 1e-4f) q.tail = (int64_t) (echoD[0] + echoD[1]); else --q.tail;
    }
    void crystal (Lane& q, float& l, float& r)
    {
        const float xl = l * q.w, xr = r * q.w; float a = 0, b = 0; for (auto& e : res) { const float x = xl * e.g + e.b * e.l1 + e.r * e.l2 + 1e-20f; e.l2 = e.l1; e.l1 = x; const float y = xr * e.g + e.b * e.r1 + e.r * e.r2 + 1e-20f; e.r2 = e.r1; e.r1 = y; a += (x * 0.75f + y * 0.25f) * e.pl; b += (y * 0.75f + x * 0.25f) * e.pr; }
        if (q.active) { const float v = std::abs (l) + std::abs (r); q.lvIn += (v - q.lvIn) * a30 * (v > q.lvIn ? 0.35f : 0.06f); q.lvOut += (std::abs (a) + std::abs (b) - q.lvOut) * a30 * 0.35f; q.follow = std::clamp (0.72f * (q.lvIn + 1e-6f) / (q.lvOut + 1e-5f), 0.004f, 2.0f); } l = a * q.follow; r = b * q.follow; if (q.active || std::abs (l) + std::abs (r) > 1e-4f) q.tail = (int64_t) (0.05 * sr); else --q.tail;
    }
    void tune (Lane& q)
    {
        const int want = prog.root * 10 + prog.scale; const std::array<float, 4> k { q.p[0], q.p[1], q.p[2], q.p[3] }; if (tuned == want && k == tunedK) return; tuned = want; tunedK = k; static constexpr int deg[4][4] = { { 0, 3, 7, 10 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 4, 7, 9 } }; int n = 0;
        for (int o = 0; o < 4; ++o) for (int d : deg[prog.scale]) { auto& e = res[(size_t) n]; const double f = std::min (sr * 0.4, 440 * std::exp2 ((prog.root + 48 + o * 12 + d + k[2] - 69) / 12.0)), dcy = k[0] * 0.001 / 2.2 / (1 + o * 0.5), R = std::exp (-1 / (dcy * sr)); e.b = (float) (2 * R * std::cos (2 * kPi * f / sr)); e.r = (float) (-R * R); e.g = (float) ((1 - R) * 9 * std::exp2 ((k[1] - 0.5) * 2.4 * (o - 1.5))); const float p = 0.785398f + (((n * 5) % 16) / 15.0f - 0.5f) * 1.5708f * k[3]; e.pl = std::cos (p) * 1.4142f; e.pr = std::sin (p) * 1.4142f; ++n; }
    }

    //==== hielo: trabaja sobre el espectro ========================================
    void ice (float& a, float& b) { const auto o = (size_t) (now & dMask); a = oL[o]; b = oR[o]; oL[o] = oR[o] = 0; if (--hopIn <= 0) { hopIn = hop; spectral (now); } }
    float fr() { rng2 = rng2 * 1664525u + 1013904223u; return (float) (rng2 >> 8) / 16777216.0f; }
    static float wrap (float p) { return p - 6.2831853f * std::round (p / 6.2831853f); }
    void fft (std::vector<std::complex<float>>& x) const { for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (x[(size_t) i], x[(size_t) j]); } for (int len = 2; len <= N; len <<= 1) { const int h = len / 2, st = N / len; for (int i = 0; i < N; i += len) for (int k = 0; k < h; ++k) { const auto a = x[(size_t) (i + k)], w = tw[(size_t) (k * st)], y = x[(size_t) (i + k + h)]; const std::complex<float> b (y.real() * w.real() - y.imag() * w.imag(), y.real() * w.imag() + y.imag() * w.real()); x[(size_t) (i + k)] = a + b; x[(size_t) (i + k + h)] = a - b; } } }
    static std::complex<float> quarter (std::complex<float> v, int t) { t &= 3; return t == 0 ? v : t == 1 ? std::complex<float> (-v.imag(), v.real()) : t == 2 ? -v : std::complex<float> (v.imag(), -v.real()); }
    void spectral (int64_t at)
    {
        const auto& p = lanes[Ice].p; const float melt = p[0], scr = p[1], rot = p[2]; ++frame; for (int i = 0; i < N; ++i) { const auto k = (size_t) ((at - N + 1 + i) & dMask); z[(size_t) i] = { fL[k] * win[(size_t) i], fR[k] * win[(size_t) i] }; }
        fft (z); for (int k = 0; k < bins; ++k) { const auto a = z[(size_t) k], b = std::conj (z[(size_t) ((N - k) & (N - 1))]); ch[0].X[(size_t) k] = 0.5f * (a + b); const auto d = 0.5f * (a - b); ch[1].X[(size_t) k] = { d.imag(), -d.real() }; }
        if (rot > 0.001f) { if (holdFrames > 0) --holdFrames; else if (fr() < rot * 0.30f) holdFrames = 1 + (int) (fr() * (2 + 9 * rot)); } else holdFrames = 0;
        if (scr > 0.001f && at >= permAt) { permAt = at + (int64_t) (bar / 16 * (fr() < 0.35f ? 0.5 : 1.0)); for (auto& m : perm) m = fr() < 0.25f + 0.75f * scr ? (int) std::lround ((fr() * 2 - 1) * (1 + 7 * scr)) : 0; }
        const float dec = std::exp (-(float) hop / (float) (sr * (0.03 + 14.0 * melt * melt * melt))), wet = std::min (1.0f, melt * 2.2f), base = (float) (2 * kPi * hop / N);
        for (auto& q : ch)
        {
            if (holdFrames > 0) { for (int k = 0; k < bins; ++k) q.X[(size_t) k] = quarter (q.H[(size_t) k], k * frame); } else if (rot > 0.001f) for (int k = 0; k < bins; ++k) q.H[(size_t) k] = quarter (q.X[(size_t) k], -(k * frame));
            if (rot > 0.001f) { float pk = 1e-9f; for (int k = 0; k < bins; ++k) pk = std::max (pk, std::norm (q.X[(size_t) k])); const float th = pk * std::pow (rot, 2.4f) * 0.05f, top = (float) bins * (1.05f - 0.72f * rot * rot); for (int k = 0; k < bins; ++k) { auto& x = q.X[(size_t) k]; const float m = std::norm (x); if (m < th * (0.25f + 1.5f * (float) (hash3 ((uint32_t) k, (uint32_t) frame / 3, 5) & 255) / 255.0f) || (float) k > top) x = 0; else if (rot > 0.25f) { const float lg = std::log2 (m + 1e-12f), g = 1 + 5 * rot; x *= std::exp2 (0.5f * (std::round (lg / g) * g - lg)); } } }
            if (scr > 0.001f) { std::fill (q.Y.begin(), q.Y.end(), std::complex<float> (0, 0)); int b = 0, k0 = 1; while (k0 < bins) { const int k1 = std::min (bins, std::max (k0 + 3, (int) (k0 * 1.26f) + 1)), sh = perm[(size_t) (b++ % 32)] * std::max (1, (k1 - k0) / 2); for (int k = k0; k < k1; ++k) { const int f = k - sh; if (f > 0 && f < bins) q.Y[(size_t) k] = quarter (q.X[(size_t) f], sh * frame); } k0 = k1; } std::swap (q.X, q.Y); }
            if (melt > 0.001f) for (int k = 0; k < bins; ++k) { auto& x = q.X[(size_t) k]; const float m = std::abs (x), ph = std::arg (x); auto& S = q.S[(size_t) k]; auto& P = q.ph[(size_t) k]; const float adv = base * (float) k, fresh = wrap (ph - q.last[(size_t) k] - adv); q.last[(size_t) k] = ph; S *= dec; if (m >= S * (0.8f + 1.2f * melt)) { S = std::max (S, m); P = ph; q.inst[(size_t) k] = adv + fresh; } else P = wrap (P + q.inst[(size_t) k] + (fr() - 0.5f) * 0.5f * melt); x += (std::polar (S * (1 - 0.35f * melt), P) - x) * wet; } else for (int k = 0; k < bins; ++k) q.last[(size_t) k] = std::arg (q.X[(size_t) k]);
        }
        for (int k = 0; k < bins; ++k) { const auto a = ch[0].X[(size_t) k], b = ch[1].X[(size_t) k]; const std::complex<float> ib (-b.imag(), b.real()); z[(size_t) k] = std::conj (a + ib); if (k > 0 && k < N / 2) { const auto ca = std::conj (a), cb = std::conj (b); z[(size_t) (N - k)] = std::conj (ca + std::complex<float> (-cb.imag(), cb.real())); } }
        fft (z); const float g = 1 / (1.5f * (float) N); for (int i = 0; i < N; ++i) { const int64_t to = at + 1 + i; if (to < now) continue; const auto k = (size_t) (to & dMask); oL[k] += z[(size_t) i].real() * win[(size_t) i] * g; oR[k] -= z[(size_t) i].imag() * win[(size_t) i] * g; }
    }
    float c5() const { return k5; } float c80() const { return k80; } float tiltC() const { return kTilt; }

    Program& prog; Scene* s = nullptr; double sr = 48000, bpm = 120, beat = 0, origin = 0, bar = 96000, nextGrain = 0, echoD[2] {}; int64_t now = 0, mask = 0, lastTurn = 0, born = 0, permAt = 0, grabbed = 0; int steps = 16, div = 4, lastStep = -1, lastScene = -1, tick = 0, N = 1024, hop = 256, bins = 513, dMask = 4095, frame = 0, holdFrames = 0, hopIn = 0, tuned = -1; bool holdOnly = false, holding = false;
    std::array<Lane, kFx> lanes; std::array<Grain, 4> grains; std::vector<float> past[4][2], line[2], grab[2], fL, fR, oL, oR, win; std::vector<std::complex<float>> tw, z; Channel ch[2]; std::array<int, 32> perm {}; std::array<Bell, 16> res; std::array<float, 4> tunedK {}; uint32_t rng2 = 77;
    float mix = 1, vol = 1, volNow = 1, env = 0, aOn = 0, aOff = 0, a30 = 0, dcR = 0, rLim = 0, hpC = 0, lpC = 0, eHp[2] {}, eLp[2] {}, driveLp[4] {}, k5 = 0.01f, k80 = 0.0005f, kTilt = 0.1f;
};
} // namespace comet
