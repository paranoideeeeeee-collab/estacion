// Vocal Aurora: clava una voz en las notas que se tocan. Una copia de la voz por nota, sin osciladores.
//  1. escucha: periodo de la voz cada 4 ms y una marca en cada ciclo de la garganta
//  2. canta: repite esos mismos ciclos al paso de la nota pedida; el timbre no se mueve
//  3. consonantes y aire pasan tal cual, una sola vez
// Congelar: guarda una vocal y la sigue cantando. Silabas: cada silaba cae en otra nota del acorde. Chispa: a veces una voz brinca una octava.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aurora
{
struct Settings { float original = 0, fix = 0.92f, formant = 0, glide = 0.04f, human = 0.5f, width = 0.7f, volume = 1; bool passThrough = true, freeze = false, syllables = false, spark = false; };

class Engine
{
public:
    static constexpr int kVoices = 8;
    static constexpr double kPi = 3.14159265358979;

    void prepare (double rate)
    {
        sr = rate; latency = (int) std::lround (sr * 0.036); mira = std::clamp ((int) std::lround (sr * 0.0015), 8, kMira); for (auto* b : { &retL, &retR, &retG, &retM }) b->fill (0.0f); retG.fill (1.0f); retM.fill (1.0f); sumG = mira; gRel = 1; nRet = 0; colaL.assign (kCola, 0.0f); colaR.assign (kCola, 0.0f); hold = rare = 0; heard = false; loud = ample = 0; lastT = 0; lastSung = 0; ahead = (int) std::lround (sr * 0.0135); hop = std::max (16, (int) std::lround (sr * 0.004)); D = std::max (1, (int) std::lround (sr / 12000.0));
        for (auto* b : { &dl, &dr, &x, &lp, &vm, &sm }) b->assign (kRing, 0.0f); dec.assign (kDec, 0.0f);
        for (auto& v : voices) { v = Voice(); v.buf.assign (kOut, 0.0f); }
        fx.assign (kRing, 0.0f); nf = 0; frozen = false; fz = 0; fRms = 0; twin = 0; turnNote = -1; sweep = 1; tHead = tTail = 0; lastOn = 0; dip = 1; soft = 0; pend = 0; sylMidi = -1; moved = 0; onsets = lastSpark = 0; lastHop = 0;
        for (int i = 0; i < 2; ++i) low[i].lowpass (1500 / sr, i == 0 ? 0.541 : 1.307); high.highpass (55 / sr, 0.707); lpDelay = (int) std::lround (0.000235 * sr);
        now = 0; nMarks = 0; seg = 0; inSeg = false; T = 0; odd = 0; box = 0; gate = 0; norm = 1; cur = target; volume = target.volume; original = target.original; qHead = qTail = 0; lastTime = 0; bend = 0; pedal = false; slow = 0; lastPitch = -1; lastPitchTime = 0; rng = 1234567; for (auto& d : down) d = false;
        half = (int) std::lround (0.006 * sr); aGate = c (0.006); rGate = c (0.030); aEnv = c (0.004); rEnv = c (0.035); aPan = c (0.05); aLev = c (0.04); aTurn = c (0.005); aFz = c (0.012); rLim = (float) std::exp (-1.0 / (0.12 * sr));
        for (auto* a : { &uiNotes, &uiHeld, &uiHop }) for (auto& u : *a) u = 0.0f; uiFrozen = false; uiArmed = false; uiMidi = -1; uiVoice = 0;
    }
    int getLatency() const { return latency + mira; }
    int getNoteDelay() const { return latency; }                        // lo que esperan las notas para caer junto con la voz
    void setSettings (const Settings& s) { target = s; }

    //==== notas. later: muestras que se espera la nota (para que caiga junto con la voz ya retrasada)
    void noteOn (int n, float vel, int later = 0)  { push ({ 0, 1, n & 127, vel }, later); }
    void noteOff (int n, int later = 0)            { push ({ 0, 0, n & 127, 0 }, later); }
    void setPedal (bool p, int later = 0)          { push ({ 0, 2, p ? 1 : 0, 0 }, later); }
    void allOff()                                  { qHead = qTail; lastTime = now; pedal = false; for (auto& d : down) d = false; for (auto& v : voices) v.on = false; }
    void setBend (float semis)                     { bend = semis; }
    int activeVoices() const                       { int k = 0; for (int i = 0; i < kVoices; ++i) k += voices[(size_t) i].on; return k; }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if ((now & 15) == 0) control();
            float a = inL[i], b = inR[i]; if (! std::isfinite (a)) a = 0; if (! std::isfinite (b)) b = 0; a = std::clamp (a, -8.0f, 8.0f); b = std::clamp (b, -8.0f, 8.0f);
            const auto w = (size_t) (now & kMask); dl[w] = a; dr[w] = b; const float mono = 0.5f * (a + b); x[w] = mono; vm[w] = 0;
            const float f = low[1].run (low[0].run (high.run (mono))); lp[w] = f; if (now % D == 0) dec[(size_t) ((now / D) & (kDec - 1))] = f;
            level += (std::abs (mono) - level) * (std::abs (mono) > level ? aGate : rLevel());
            if (now % hop == hop - 1) analyse();

            const int64_t to = now - latency; ++now;
            // cuanto de este instante es voz con nota (1) y cuanto es aire o consonante (0)
            box += vm[at (to + half)] - vm[at (to - half - 1)]; const float m = std::clamp (box / (float) (2 * half + 1), 0.0f, 1.0f); const float mm = m * m * (3 - 2 * m); sm[at (to)] = mm;
            float l = 0, r = 0, top = 0;
            fz += ((frozen ? 1.0f : 0.0f) - fz) * aFz;
            for (size_t vi = 0; vi < voices.size(); ++vi)
            {
                auto& v = voices[vi]; if (v.env <= 0 && ! v.on) continue; const bool second = vi >= kVoices; if (second && twin < 0.001f) { if (v.env > 0) { v.env = 0; clear (v); } continue; }
                v.env += ((v.on ? 1.0f : 0.0f) - v.env) * (v.on ? aEnv : rEnv); if (! v.on && v.env < 0.0005f) { v.env = 0; clear (v); continue; }
                auto& slot = v.buf[(size_t) (to & (kOut - 1))]; const int64_t src = to - (int64_t) v.delay; const float ms0 = sm[at (src)], ms = ms0 + (1 - ms0) * fz, raw = slot * ms, ref = frozen ? fRms : x[at (src)] * ms; slot = 0;
                v.pIn += (ref * ref - v.pIn) * aLev; v.pOut += (raw * raw - v.pOut) * aLev; v.turn += (v.turnTo - v.turn) * aTurn; const float s = raw * v.env * v.gain * v.level * v.turn * (second ? twin : 1.0f);
                v.pan += (v.panTo - v.pan) * aPan; l += s * v.gl; r += s * v.gr; top = std::max (top, v.env);
            }
            gate += (top - gate) * (top > gate ? aGate : rGate); norm += (normTo - norm) * aPan * 2; volume += (cur.volume - volume) * aPan; original += (cur.original - original) * aPan;
            const float dry = std::max (original, cur.passThrough ? 1 - gate : 0.0f), cons = std::max (0.0f, gate * (1 - mm) * 0.85f * (1 - fz)), d = std::min (1.0f, dry + cons); const float xl = dl[at (to)], xr = dr[at (to)];
            l = (l * norm + xl * d) * volume; r = (r * norm + xr * d) * volume;
            { auto& ql = colaL[(size_t) (to & (kCola - 1))]; auto& qr = colaR[(size_t) (to & (kCola - 1))]; l += ql * volume; r += qr * volume; ql = qr = 0; }
            limit (l, r, outL[i], outR[i]);
        }
    }

    // para la pantalla
    std::array<std::atomic<float>, 128> uiNotes {}, uiHeld {}, uiHop {}; std::atomic<bool> uiFrozen { false }, uiArmed { false }; std::atomic<float> uiMidi { -1 }, uiVoice { 0 };

private:
    static constexpr int kRing = 1 << 16, kMask = kRing - 1, kDec = 1 << 12, kOut = 1 << 14, kMarks = 512, kQueue = 512;
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void lowpass (double f, double q)  { f = std::min (f, 0.45); const double w = 2 * kPi * f, k = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al; b1 = (1 - k) / a0; b0 = b2 = b1 / 2; a1 = -2 * k / a0; a2 = (1 - al) / a0; z1 = z2 = 0; }
        void highpass (double f, double q) { const double w = 2 * kPi * f, k = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al; b1 = -(1 + k) / a0; b0 = b2 = -b1 / 2; a1 = -2 * k / a0; a2 = (1 - al) / a0; z1 = z2 = 0; }
        float run (float in) { const double y = b0 * in + z1; z1 = b1 * in - a1 * y + z2 + 1e-20; z2 = b2 * in - a2 * y; return (float) y; }
    };
    struct Mark { int64_t pos = 0; float T = 0, dev = 0; int seg = 0; };
    struct Voice
    {
        bool on = false, held = false, singing = false; int note = 60, seg = -1; float vel = 1, env = 0, gain = 1, pan = 0, panTo = 0, gl = 1, gr = 1, pitch = 60, pIn = 0, pOut = 0, level = 1, drift = 0, driftTo = 0, delay = 0; float turn = 1, turnTo = 1, hop = 0, fpos = 0, fdir = 1; double next = 0; int64_t born = 0, ended = 0, hopEnd = 0;
        std::vector<float> buf;
    };
    struct Event { int64_t time; int kind; int a; float v; };

    size_t at (int64_t t) const { return (size_t) (t & kMask); }
    float c (double sec) const { return (float) (1 - std::exp (-1.0 / (sec * sr))); }
    float rLevel() const { return rGate * 0.5f; }
    float bi() { rng = rng * 1664525u + 1013904223u; return (float) (int32_t) rng / 2147483648.0f; }
    // Tope de volumen que ve 1.5 ms adelante: baja antes del pico y sin escalones
    void limit (float l, float r, float& ol, float& o2)
    {
        const auto k = (size_t) (nRet % mira); ++nRet; const float pk = std::max (std::abs (l), std::abs (r)), need = pk > 0.98f ? 0.98f / pk : 1.0f; retM[k] = need;
        float g = 1; if (need < 1 || lowest < 1) { for (int j = 0; j < mira; ++j) g = std::min (g, retM[(size_t) j]); } lowest = g; gRel = g < gRel ? g : gRel + (g - gRel) * (1 - rLim); if (gRel > 0.99999f) gRel = 1;
        sumG += gRel - retG[k]; retG[k] = gRel; if (nRet % 4096 == 0) { sumG = 0; for (int j = 0; j < mira; ++j) sumG += retG[(size_t) j]; }
        const float a = retL[k], b = retR[k], m = (float) (sumG / mira); retL[k] = l; retR[k] = r; ol = std::clamp (a * m, -1.0f, 1.0f); o2 = std::clamp (b * m, -1.0f, 1.0f);
    }
    // La voz que cede su lugar a otra nota se apaga en 7 ms en vez de cortarse
    void despide (const Voice& v)
    {
        const float e = v.env * v.gain * v.level * v.turn * (&v - voices.data() >= kVoices ? twin : 1.0f) * norm; if (e < 0.0005f) return; const int64_t to = now - latency; const int n = std::min (kCola - 2, (int) (0.007 * sr)); const float ms0 = sm[at (to - 1 - (int64_t) v.delay)], ms = ms0 + (1 - ms0) * fz;
        for (int i = 0; i < n; ++i) { const float w = 0.5f + 0.5f * (float) std::cos (kPi * (i + 1) / (n + 1)), q = v.buf[(size_t) ((to + i) & (kOut - 1))] * ms * e * w; colaL[(size_t) ((to + i) & (kCola - 1))] += q * v.gl; colaR[(size_t) ((to + i) & (kCola - 1))] += q * v.gr; }
    }
    void clear (Voice& v) { std::fill (v.buf.begin(), v.buf.end(), 0.0f); v.singing = false; v.pIn = v.pOut = 0; v.level = 1; }

    //==== notas ================================================================
    void push (Event e, int later)
    {
        e.time = std::max (lastTime, now + std::max (0, later)); lastTime = e.time;
        if (qHead == qTail && e.time <= now) { apply (e); return; }
        if (qTail - qHead >= kQueue) { apply (queue[(size_t) (qHead % kQueue)]); ++qHead; }
        queue[(size_t) (qTail++ % kQueue)] = e;
    }
    void apply (const Event& e)
    {
        if (e.kind == 2) { pedal = e.a != 0; if (! pedal) for (auto& v : voices) if (v.on && ! down[(size_t) v.note]) release (v); return; }
        down[(size_t) e.a] = e.kind == 1;
        if (e.kind == 0) { if (! pedal) for (auto& v : voices) if (v.on && v.note == e.a) release (v); return; }
        Voice* f = nullptr; for (int i = 0; i < kVoices; ++i) { auto& v = voices[(size_t) i]; if (v.note == e.a && (v.on || v.env > 0)) f = &v; }                 // la misma nota sigue en su voz
        if (f == nullptr)
        {
            for (int i = 0; i < kVoices && f == nullptr; ++i) if (auto& v = voices[(size_t) i]; ! v.on && v.env <= 0) f = &v;
            if (f == nullptr) for (int i = 0; i < kVoices; ++i) if (auto& v = voices[(size_t) i]; ! v.on && (f == nullptr || v.env < f->env)) f = &v;
            if (f == nullptr) { f = &voices[0]; for (int i = 0; i < kVoices; ++i) if (voices[(size_t) i].born < f->born) f = &voices[(size_t) i]; }
            // se desliza desde la voz mas cercana que este sonando o acabe de soltarse
            float from = -1; const int64_t recent = (int64_t) (0.15 * sr); for (auto& v : voices) if ((v.on || (v.ended > 0 && now - v.ended < recent)) && (from < 0 || std::abs (v.pitch - (float) e.a) < std::abs (from - (float) e.a))) from = v.pitch;
            if (f->env > 0) { despide (*f); clear (*f); f->env = 0; } f->pitch = from >= 0 ? from : (float) e.a; f->note = e.a; f->pan = f->panTo; const int i = (int) (f - voices.data()); f->delay = wantDelay (i); f->driftTo = bi(); f->drift = f->driftTo; f->hop = 0; f->turn = f->turnTo = cur.syllables && turnNote >= 0 ? 0.0f : 1.0f;
            auto& t = voices[(size_t) (i + kVoices)]; if (t.env > 0) despide (t); clear (t); t.env = 0; t.pitch = f->pitch; t.note = f->note; t.delay = wantDelay (i + kVoices); t.driftTo = bi(); t.drift = t.driftTo; t.turn = f->turn;
        }
        f->on = true; f->vel = 0.45f + 0.55f * std::clamp (e.v, 0.0f, 1.0f); f->born = now + 1; { auto& t = voices[(size_t) (f - voices.data() + kVoices)]; t.on = true; t.note = f->note; t.vel = f->vel; t.born = f->born; } layout();
    }
    void release (Voice& v) { v.on = false; v.ended = now; layout(); }
    float wantDelay (int i) const { static constexpr float ms[kVoices * 2] = { 0, 20, 30, 12, 36, 26, 16, 40, 33, 45, 14, 38, 22, 48, 28, 50 }; return (float) std::floor (ms[i] * 0.001f * cur.human * (float) sr); }

    void layout()                                                       // reparte las voces de lado a lado; la mas grave al centro
    {
        std::array<Voice*, kVoices> l {}; int k = 0; for (int i = 0; i < kVoices; ++i) if (voices[(size_t) i].on) l[(size_t) k++] = &voices[(size_t) i]; count = k; if (k == 0) return;
        std::sort (l.begin(), l.begin() + k, [] (Voice* a, Voice* b) { return a->note < b->note; }); 
        const int first = k >= 3 ? 1 : 0, m = k - first;
        for (int i = 0; i < k; ++i) l[(size_t) i]->panTo = i < first || m < 2 ? 0.0f : (float) (i - first) / (float) (m - 1) * 2 - 1;
        if (k == 2) { l[0]->panTo *= 0.7f; l[1]->panTo *= 0.7f; }
        for (int i = 0; i < k; ++i) { auto& t = *(l[(size_t) i] + kVoices); const float p = l[(size_t) i]->panTo; t.panTo = p > 0.3f ? p - 1.1f : p < -0.3f ? p + 1.1f : 0.6f; }
    }

    void control()                                                      // cada 16 muestras
    {
        cur = target; while (qHead != qTail && queue[(size_t) (qHead % kQueue)].time <= now) { apply (queue[(size_t) (qHead % kQueue)]); ++qHead; }
        twin += (std::clamp ((cur.human - 0.7f) / 0.3f, 0.0f, 1.0f) - twin) * 0.02f; if (twin < 0.001f && cur.human <= 0.7f) twin = 0; normTo = (float) std::pow ((double) std::max (1, cur.syllables ? 1 : count), -0.55) / std::sqrt (1 + twin * twin * 0.9f);
        ice(); turns();
        for (size_t vi = 0; vi < voices.size(); ++vi)
        {
            auto& v = voices[vi]; if ((v.env <= 0 && ! v.on) || (vi >= kVoices && twin < 0.001f)) continue;
            const float p = std::clamp ((vi < kVoices && twin > 0 && std::abs (v.panTo) < 0.3f ? v.pan - 0.6f * twin : v.pan) * cur.width * 0.95f, -1.0f, 1.0f), ang = (p + 1) * 0.785398f; v.gl = std::cos (ang) * 1.41421f; v.gr = std::sin (ang) * 1.41421f; v.gain += (v.vel - v.gain) * 0.05f; v.level += (std::clamp (std::sqrt ((v.pIn + 1e-7f) / (v.pOut + 1e-7f)), 0.5f, 2.2f) - v.level) * 0.03f;   // la copia suena tan fuerte como la voz
            if (v.hop != 0 && now >= v.hopEnd) v.hop = 0;
            sing (v);
        }
        if ((now & 255) == 0) { std::array<float, 128> q {}, o {}, z {}; for (int i = 0; i < kVoices; ++i) { auto& v = voices[(size_t) i]; const auto n = (size_t) v.note; q[n] = std::max (q[n], (v.on ? std::max (0.05f, v.env) : v.env) * v.turn); if (v.on) o[n] = 1; if (v.hop != 0) z[n] = 1; } for (size_t i = 0; i < 128; ++i) { uiNotes[i] = q[i]; uiHeld[i] = o[i]; uiHop[i] = z[i]; } uiVoice = level; uiFrozen = frozen; uiArmed = cur.freeze && ! frozen; }
    }

    //==== escuchar =============================================================
    float nsdf (int64_t mid, int tau, int W) const                      // que tanto se parece la voz a si misma tau despues
    {
        const int64_t s = mid - (tau + W) / 2; float ab = 0, e = 1e-9f; for (int j = 0; j < W; ++j) { const float a = dec[(size_t) ((s + j) & (kDec - 1))], b = dec[(size_t) ((s + j + tau) & (kDec - 1))]; ab += a * b; e += a * a + b * b; } return 2 * ab / e;
    }
    void analyse()
    {
        const int64_t mid = now - ahead; const double fs = sr / D; const int W = (int) (fs * 0.012), lo = std::max (3, (int) (fs / 1000)), hi = std::min (kMaxLag - 2, (int) (fs / 75)); const int64_t dm = mid / D;
        float rms = 0; for (int j = -W; j < W; ++j) { const float a = dec[(size_t) ((dm + j) & (kDec - 1))]; rms += a * a; } rms = std::sqrt (rms / (float) (2 * W));
        double found = 0; float clarity = 0; bool hiss = false;
        if (rms > 0.0012f && now > latency)
        {
            for (int t = lo - 1; t <= hi + 1; ++t) nd[(size_t) t] = nsdf (dm, t, W);
            struct Peak { double t; float v; }; std::array<Peak, 48> pk; int n = 0; float best = 0; bool neg = false;
            for (int t = lo; t <= hi && n < 48; ++t) { const float a = nd[(size_t) t - 1], b = nd[(size_t) t], d = nd[(size_t) t + 1]; neg = neg || b < 0.2f || t > lo + 4; if (neg && b > a && b >= d && b > 0.3f) { const float den = a - 2 * b + d, o = den < -1e-9f ? 0.5f * (a - d) / den : 0; pk[(size_t) n++] = { t + (double) o, b - 0.25f * (a - d) * o }; best = std::max (best, pk[(size_t) n - 1].v); } }
            int pick = -1, near = -1; for (int i = 0; i < n; ++i) { if (pick < 0 && pk[(size_t) i].v >= 0.90f * best) pick = i; if (T > 0 && std::abs (std::log2 (pk[(size_t) i].t * D / T)) < 0.2 && pk[(size_t) i].v >= 0.80f * best) near = i; }
            if (pick >= 0) { if (near >= 0 && near != pick && ++odd < (pk[(size_t) pick].t * 1.4 < pk[(size_t) near].t ? 12 : 4)) pick = near; else if (near == pick || near < 0 || odd >= 4) odd = 0; found = pk[(size_t) pick].t * D; clarity = pk[(size_t) pick].v; }
        }
        // una "s" o una "ch" tienen casi toda su fuerza arriba: esas no se afinan
        if (found > 0) { const int h = (int) (sr * 0.006), k = std::max (1, (int) std::lround (sr / 44100)); float e = 1e-9f, d = 0; for (int64_t t = mid - h; t < mid + h; t += k) { const float a = x[at (t)], b = x[at (t - k)]; e += a * a; d += (a - b) * (a - b); } if (d / e > 0.22f) { found = 0; hiss = true; } }
        bool voiced = found > 0 && clarity > (heard ? 0.50f : 0.68f); syllable (mid, voiced, voiced ? (float) (69 + 12 * std::log2 (sr / found / 440)) : -1.0f, rms); heard = voiced;
        // entre nota y nota la voz se vuelve borrosa unos milisegundos: si sigue sonando y no es una consonante, se sostiene lo que venia
        ample = std::max (rms, ample * 0.9992f); if (voiced && ! inSeg && rms < 0.05f * ample && clarity < 0.88f) voiced = false;       // el ruido del cuarto no es una nota
        if (voiced) loud = std::max (rms, loud * 0.97f); const double oct = found > 0 && T > 0 ? std::abs (std::log2 (found / T)) : 0; const bool leap = voiced && inSeg && oct > 0.2; const int wait = found > T && clarity > 0.85f ? 1 : oct > 0.75 ? 9 : 4; const bool held = leap;
        if (inSeg && T > 0 && ! hiss && rms > std::max (0.0015f, 0.16f * loud) && ((! voiced && ++hold <= 11) || (leap && ++rare <= wait))) { voiced = true; found = T; }
        else if (leap && oct > 0.75 && clarity < 0.85f) voiced = false;      // un ruido que parece nota: mejor pasa tal cual
        else if (voiced) { hold = rare = 0; if (! inSeg && lastT > 0 && now - lastSung < (int64_t) (0.4 * sr) && std::abs (std::log2 (found / lastT)) > 1.0 && clarity < 0.88f) voiced = false; }
        if (voiced && held && found != T && inSeg) inSeg = false;             // cambio de verdad: vuelve a marcar los ciclos desde un poco antes
        if (voiced) { lastT = found; lastSung = now; }
        if (! voiced) { hold = rare = 0; if (inSeg) { inSeg = false; ++seg; } T = 0; odd = 0; if (++quiet > 25) uiMidi = -1; return; }
        quiet = 0; const bool jump = T > 0 && std::abs (std::log2 (found / T)) > 0.2; T = found; const float midi = (float) (69 + 12 * std::log2 (sr / T / 440)); uiMidi = midi;
        if (inSeg && ! jump) slow += (midi - slow) * 0.022f; else slow = midi;
        if (! inSeg)
        {
            inSeg = true; ++seg; const int h = (int) (T * 0.5); float up = 0, dn = 0; int64_t pu = mid, pd = mid; for (int64_t t = mid - h; t <= mid + h; ++t) { const float a = lp[at (t)]; if (a > up) { up = a; pu = t; } if (-a > dn) { dn = -a; pd = t; } }
            int64_t p = up >= dn ? pu : pd; const int64_t oldest = now - (int64_t) (0.027 * sr); std::array<int64_t, 6> back {}; int k = 0; back[(size_t) k++] = p;
            while (k < 6) { float q = 0; const int64_t b = align (p, -T, q); if (q < 0.65f || b < oldest || b - h < now - latency + half) break; back[(size_t) k++] = p = b; }
            while (nMarks > 0 && marks[(size_t) ((nMarks - 1) % kMarks)].pos > back[(size_t) k - 1] - (int64_t) (T * 0.4) && marks[(size_t) ((nMarks - 1) % kMarks)].pos > now - latency + half) --nMarks;
            if (nMarks > 0) for (int64_t t = std::max (marks[(size_t) ((nMarks - 1) % kMarks)].pos, now - latency); t < back[(size_t) k - 1]; ++t) if (back[(size_t) k - 1] - marks[(size_t) ((nMarks - 1) % kMarks)].pos < (int64_t) (T * 1.6 + 0.004 * sr)) vm[at (t)] = 1;
            while (k > 0) add (back[(size_t) --k], midi);
        }
        for (;;)                                                        // camina ciclo por ciclo hasta el presente
        {
            const auto last = marks[(size_t) ((nMarks - 1) % kMarks)].pos; if ((double) last + T * 1.66 > (double) now - 2) break;
            float q = 0; const int64_t p = align (last, T, q); add (p <= last ? last + (int64_t) T : p, midi);
        }
    }
    // Una silaba empieza cuando vuelve la voz, cuando se levanta despues de un bajon o cuando la melodia cambia de nota
    void syllable (int64_t mid, bool voiced, float midi, float rms)
    {
        soft += (rms - soft) * 0.5f; dip = std::min (dip * 1.03f + 1e-6f, soft); const double gap = (double) (mid - lastOn) / sr; bool on = false; int64_t t = mid;
        if (voiced && ! heard && gap > 0.09) on = true; else if (voiced && soft > 1.6f * dip && soft > 0.004f && gap > 0.13) on = true;
        if (voiced && sylMidi > 0 && pend == 0 && std::abs (midi - sylMidi) > 1.3f) { if (++moved >= 6 && gap > 0.13) { on = true; t = mid - 5 * hop; } } else moved = 0;
        if (on) { lastOn = mid; dip = soft; moved = 0; pend = 4; pendAt = t; pendMidi = sylMidi; }
        if (pend > 0 && --pend == 0)
        {
            const float d = pendMidi > 0 && midi > 0 ? midi - pendMidi : 0.0f; if (midi > 0) sylMidi = midi;
            if (tTail - tHead < kTurns) turnQ[(size_t) (tTail++ % kTurns)] = { pendAt, d > 0.7f ? 1 : d < -0.7f ? -1 : 0 };
        }
    }
    int64_t align (int64_t from, double step, float& quality) const     // el ciclo vecino que mejor encaja con este
    {
        const int h = (int) (T * 0.5), r = std::max (1, (int) (T * 0.13)), inc = std::max (1, (int) (T / 120)); const int64_t g = from + (int64_t) std::lround (step); float best = -9; int64_t bp = g;
        auto score = [&] (int64_t p, int jump) { float ab = 0, a2 = 1e-9f, b2 = 1e-9f; for (int j = -h; j < h; j += jump) { const float a = lp[at (from + j)], b = lp[at (p + j)]; ab += a * b; a2 += a * a; b2 += b * b; } return ab / std::sqrt (a2 * b2); };
        for (int k = -r; k <= r; k += inc) { const float s = score (g + k, inc) - 0.02f * (float) std::abs (k) / (float) r; if (s > best) { best = s; bp = g + k; } }
        if (inc > 1) { const int64_t c0 = bp; best = -9; for (int k = -inc; k <= inc; ++k) { const float s = score (c0 + k, inc); if (s > best) { best = s; bp = c0 + k; } } }
        quality = best; return bp;
    }
    void add (int64_t p, float midi)
    {
        const auto* last = nMarks > 0 ? &marks[(size_t) ((nMarks - 1) % kMarks)] : nullptr; float per = (float) T;
        if (last != nullptr && last->seg == seg) { for (int64_t t = std::max (last->pos, now - kRing / 2); t < p; ++t) vm[at (t)] = 1; const float d = (float) (p - last->pos); per = 0.5f * (d + (float) T); auto& l = marks[(size_t) ((nMarks - 1) % kMarks)]; l.T = std::clamp (l.T, 0.85f * d, std::max (1.6f * d, 0.85f * d)); }
        marks[(size_t) (nMarks % kMarks)] = { p, per, std::clamp (midi - slow, -1.5f, 1.5f), seg }; ++nMarks;
    }

    //==== congelar, silabas y chispa ============================================
    void ice()
    {
        if (! cur.freeze) { if (frozen) { frozen = false; for (auto& v : voices) v.singing = false; } return; }
        if (frozen) return; const int64_t to = now - latency, first = std::max<int64_t> (0, nMarks - kMarks + 8); int64_t e = nMarks - 1; while (e >= first && marks[(size_t) (e % kMarks)].pos > to) --e;
        if (e < first || to - marks[(size_t) (e % kMarks)].pos > std::min (0.8 * sr, kRing * 0.55)) return;                                   // todavia no hay voz que guardar
        const int sg = marks[(size_t) (e % kMarks)].seg; if (to - marks[(size_t) (e % kMarks)].pos > (int64_t) (0.03 * sr)) { const int64_t back = marks[(size_t) (e % kMarks)].pos - (int64_t) (0.05 * sr); while (e > first && marks[(size_t) (e % kMarks)].pos > back && marks[(size_t) ((e - 1) % kMarks)].seg == sg) --e; }
        int64_t b = e; while (b - 1 >= first && e - b < (int64_t) fm.size() - 1 && marks[(size_t) ((b - 1) % kMarks)].seg == sg && marks[(size_t) (e % kMarks)].pos - marks[(size_t) ((b - 1) % kMarks)].pos < (int64_t) (0.16 * sr)) --b;
        const auto &mb = marks[(size_t) (b % kMarks)], &me = marks[(size_t) (e % kMarks)]; if (e - b < 5 || (double) (me.pos - mb.pos) < 0.045 * sr) return;
        const int64_t o = mb.pos - (int64_t) (mb.T * 1.3f) - 4, z = std::min (now - 1, me.pos + (int64_t) (me.T * 1.3f) + 4); double sum = 0; std::fill (fx.begin(), fx.end(), 0.0f); for (int64_t t = o; t <= z; ++t) { const float a = x[at (t)]; fx[(size_t) (t - o)] = a; sum += a * a; }
        fRms = (float) std::sqrt (sum / (double) (z - o + 1)); if (fRms < 0.002f) return; nf = 0; for (int64_t j = b; j <= e; ++j) { auto m = marks[(size_t) (j % kMarks)]; m.pos -= o; fm[(size_t) nf++] = m; }
        frozen = true; for (auto& v : voices) { v.fpos = (float) (nf - 1) * (0.5f + 0.45f * bi()); v.fdir = bi() > 0 ? 1.0f : -1.0f; if (! v.singing) v.next = (double) to - v.delay + fm[0].T; v.singing = true; }
    }
    void turns()
    {
        std::array<Voice*, kVoices> l {}; int k = 0; for (int i = 0; i < kVoices; ++i) if (voices[(size_t) i].on) l[(size_t) k++] = &voices[(size_t) i]; std::sort (l.begin(), l.begin() + k, [] (Voice* a, Voice* b) { return a->note < b->note; });
        int at0 = -1; for (int i = 0; i < k; ++i) if (l[(size_t) i]->note == turnNote) at0 = i;
        if (k > 0 && at0 < 0) { at0 = 0; if (turnNote >= 0) for (int i = 0; i < k; ++i) if (std::abs (l[(size_t) i]->note - turnNote) < std::abs (l[(size_t) at0]->note - turnNote)) at0 = i; turnNote = l[(size_t) at0]->note; } if (k == 0) turnNote = -1;
        while (tHead != tTail && turnQ[(size_t) (tHead % kTurns)].time <= now - latency)
        {
            const int dir = turnQ[(size_t) (tHead++ % kTurns)].dir; ++onsets; if (k == 0) continue;
            if (cur.syllables && k > 1) { if (dir != 0) sweep = dir; int n = at0 + sweep; if (n < 0 || n >= k) { sweep = -sweep; n = at0 + sweep; } auto *a = l[(size_t) at0], *b = l[(size_t) n]; for (int q : { 0, (int) kVoices }) b[q].pitch = a[q].pitch; at0 = n; turnNote = b->note; }
            if (cur.spark && onsets - lastSpark >= 2 && bi() > 0.25f) jump (cur.syllables ? *l[(size_t) at0] : *l[(size_t) ((rng >> 8) % (unsigned) k)]);
        }
        if (cur.spark && k > 0 && now - std::max (lastHop, lastOn) > (int64_t) (1.3 * sr)) jump (cur.syllables ? *l[(size_t) at0] : *l[(size_t) ((rng >> 8) % (unsigned) k)]);
        for (int i = 0; i < kVoices; ++i) { auto& v = voices[(size_t) i]; if (v.on) v.turnTo = ! cur.syllables || v.note == turnNote ? 1.0f : 0.0f; voices[(size_t) (i + kVoices)].turnTo = v.turnTo; }
    }
    void jump (Voice& v) { lastSpark = onsets; lastHop = now; const bool down12 = v.note + 12 > 84 || (bi() > 0.7f && v.note - 12 >= 43); v.hop = down12 ? -12.0f : 12.0f; v.hopEnd = now + (int64_t) ((0.17 + 0.07 * bi()) * sr); }

    //==== cantar ===============================================================
    void sing (Voice& v)
    {
        const double u = (double) (now - latency) - v.delay;                                                         // instante de la voz que suena ahora
        if (frozen)
        {
            if (! v.singing || v.next < u - 0.05 * sr) { v.next = u + fm[0].T; v.singing = true; }
            for (int guard = 0; guard < 24; ++guard)
            {
                const int j = std::clamp ((int) v.fpos, 0, nf - 2); const auto &a = fm[(size_t) j], &b = fm[(size_t) j + 1]; const float w = std::clamp (v.fpos - (float) j, 0.0f, 1.0f); if (v.next - std::max (a.T, b.T) > u + 17) return;
                const double Ts = one (v, a, b, w, u, fx.data()); v.fpos += v.fdir * (float) (Ts / a.T) * (0.35f + 0.15f * v.drift); if (v.fpos <= 0) { v.fpos = 0; v.fdir = 1; } if (v.fpos >= (float) (nf - 1)) { v.fpos = (float) (nf - 1); v.fdir = -1; }
            }
            return;
        }
        for (int guard = 0; guard < 24; ++guard)
        {
            int64_t j = nMarks - 1; const int64_t first = std::max<int64_t> (0, nMarks - kMarks + 8);
            if (! v.singing)
            {
                int64_t f = -1; for (; j >= first; --j) { const auto& m = marks[(size_t) (j % kMarks)]; if ((double) m.pos <= u) break; if ((double) m.pos > u + std::min (0.0025 * sr, 0.9 * m.T)) f = j; } if (f < 0) return;
                const auto& m = marks[(size_t) (f % kMarks)]; if ((double) m.pos - m.T > u + 17) return; v.next = (double) m.pos; v.seg = m.seg; v.singing = true;
            }
            for (; j > first && (double) marks[(size_t) (j % kMarks)].pos > v.next; --j) {}
            const auto a = marks[(size_t) (j % kMarks)]; if (a.seg != v.seg && (double) a.pos <= v.next) { const bool ahead2 = a.seg > v.seg; if (ahead2) v.seg = a.seg; else { v.singing = false; return; } }
            const bool follows = j + 1 < nMarks && marks[(size_t) ((j + 1) % kMarks)].seg == a.seg;                                 // entre dos marcas de la misma voz nunca se suelta
            if ((v.next - a.pos > a.T * 1.6 && ! follows) || (double) a.pos > v.next + 1) { v.singing = false; return; }
            if (v.next - a.T > u + 17) return;
            Mark b = a; float w = 0; if (j + 1 < nMarks) { b = marks[(size_t) ((j + 1) % kMarks)]; if (b.seg == a.seg && b.pos > a.pos) w = std::clamp ((float) ((v.next - a.pos) / (double) (b.pos - a.pos)), 0.0f, 1.0f); else b = a; }

            one (v, a, b, w, u, x.data());
        }
    }
    double one (Voice& v, const Mark& a, const Mark& b, float w, double u, const float* from)          // un ciclo mas de esta voz
    {
        v.drift += (v.driftTo - v.drift) * 0.02f; if (std::abs (v.driftTo - v.drift) < 0.05f) v.driftTo = bi();
        static constexpr float ct[kVoices * 2] = { 0, -10, 9, 5, -7, 12, -12, 7, 11, 8, -11, -8, 10, -9, 7, -13 }; const int i = (int) (&v - voices.data());
        const float dev = a.dev + (b.dev - a.dev) * w, note = v.pitch + bend + v.hop + (1 - cur.fix) * dev + 0.01f * cur.human * (ct[i] + 9 * v.drift); const double Ts = sr / (440.0 * std::exp2 ((note - 69) / 12.0)); const float per = a.T + (b.T - a.T) * w;
        const float gain = std::sqrt (std::clamp ((float) Ts / per, 0.25f, 2.5f)), phi = std::exp2 (cur.formant / 12.0f); const double room = v.next - u;
        // una nota mucho mas grave que la voz deja silencio entre ciclo y ciclo y se oye "tac, tac": ahi van ciclos suaves en medio, como en una voz grave de verdad
        const float rel = (float) Ts / per, fill = std::clamp ((rel - 2.0f) / 1.0f, 0.0f, 1.0f) * 0.30f; const int parts = fill > 0 ? std::clamp ((int) (rel / 1.25f), 2, 8) : 1; const float g0 = gain / std::sqrt (1 + (float) (parts - 1) * fill * fill);
        for (int q = 0; q < parts; ++q) { const double off = Ts * q / parts; const float g1 = q == 0 ? g0 : g0 * fill; if (w < 0.98f) grain (v, a, v.next + off, g1 * (1 - w), phi, room + off, from); if (w > 0.02f) grain (v, b, v.next + off, g1 * w, phi, room + off, from); }

        v.pitch = cur.glide < 0.003f ? (float) v.note : v.pitch + ((float) v.note - v.pitch) * (float) (1 - std::exp (-Ts / (cur.glide * 0.33 * sr)));
        const float want = wantDelay (i), lim = (float) (Ts * 0.01), step = std::floor (std::clamp (want - v.delay, -lim, lim)); v.delay = std::max (0.0f, v.delay + step); v.next += Ts; return Ts;
    }
    void grain (Voice& v, const Mark& m, double s, float g, float phi, double room, const float* from)
    {
        // la ventana sube en lo que haya de espacio y baja en un ciclo entero: asi nunca queda un pico angosto ni un escalon
        const double centre = s + v.delay; const int hw = (int) std::min ((double) m.T / phi, kOut * 0.45), hl = (int) std::min ((double) hw, room); if (hw < 4 || hl < 4) return;
        const int64_t o = (int64_t) std::floor (centre); const double fr = centre - (double) o;
        for (int side = 0; side < 2; ++side)
        {
            const int wd = side == 0 ? hl : hw, i0 = side == 0 ? -hl : 1, i1 = side == 0 ? 0 : hw + 1; const double k = kPi / wd, dr0 = std::cos (k), di0 = std::sin (k); double cr = std::cos (k * (i0 - fr)), ci = std::sin (k * (i0 - fr));
            for (int i = i0; i <= i1; ++i)
            {
                const double off = i - fr;
                if (std::abs (off) < wd)
                {
                    const double p = (double) m.pos + off * phi; const int64_t q = (int64_t) std::floor (p); const float f = (float) (p - (double) q), a = from[at (q - 1)], b = from[at (q)], cc = from[at (q + 1)], d = from[at (q + 2)];
                    const float y = b + 0.5f * f * (cc - a + f * (2 * a - 5 * b + 4 * cc - d + f * (3 * (b - cc) + d - a))); v.buf[(size_t) ((o + i) & (kOut - 1))] += y * g * (float) (0.5 + 0.5 * cr);
                }
                const double t = cr * dr0 - ci * di0; ci = cr * di0 + ci * dr0; cr = t;
            }
        }
    }

    static constexpr int kMaxLag = 400;
    static constexpr int kMira = 512, kCola = 1 << 12; int mira = 72, hold = 0, rare = 0; float ample = 0; double lastT = 0; int64_t lastSung = 0; bool heard = false; float loud = 0, gRel = 1, lowest = 1; double sumG = 0; int64_t nRet = 0; std::array<float, kMira> retL {}, retR {}, retG {}, retM {}; std::vector<float> colaL, colaR;
    double sr = 48000, T = 0; int latency = 1728, ahead = 648, hop = 192, D = 4, half = 288, lpDelay = 11, odd = 0, quiet = 0, seg = 0; int64_t now = 0, nMarks = 0, lastTime = 0, lastPitchTime = 0; bool inSeg = false, pedal = false;
    std::vector<float> dl, dr, x, lp, vm, sm, dec; std::array<float, kMaxLag + 2> nd {}; std::array<Mark, kMarks> marks; std::array<Voice, kVoices * 2> voices;          // la segunda mitad son las segundas personas de Humano alto
    struct Turn { int64_t time; int dir; }; static constexpr int kTurns = 32; std::array<Turn, kTurns> turnQ {}; int tHead = 0, tTail = 0, turnNote = -1, sweep = 1, pend = 0, moved = 0, count = 0; int64_t lastOn = 0, pendAt = 0, lastHop = 0; long onsets = 0, lastSpark = 0; float dip = 1, soft = 0, sylMidi = -1, pendMidi = -1;
    std::vector<float> fx; std::array<Mark, 72> fm {}; int nf = 0; bool frozen = false; float fz = 0, fRms = 0, twin = 0, aTurn = 0, aFz = 0; std::array<bool, 128> down {}; std::array<Event, kQueue> queue; int qHead = 0, qTail = 0;
    Biquad low[2], high; Settings target, cur; float slow = 0, box = 0, gate = 0, norm = 1, normTo = 1, volume = 1, original = 0, level = 0, bend = 0, lastPitch = -1, aGate = 0, rGate = 0, aEnv = 0, rEnv = 0, aPan = 0, aLev = 0, rLim = 0; uint32_t rng = 1;
};
} // namespace aurora
