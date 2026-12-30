// GRANULAR CLOUD - motor granular. Sin dependencias de JUCE para poder probarlo aparte.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace cloud
{
constexpr double kPi = 3.14159265358979323846;

struct Rng
{
    uint64_t s = 0x1234567;
    uint32_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t) (s >> 32); }
    float uni() { return (float) (next() >> 8) / 16777216.0f; }          // 0..1
    float bi()  { return uni() * 2.0f - 1.0f; }                          // -1..1
};

struct Sample
{
    std::vector<float> l, r;
    double rate = 44100;
    float gain = 1;                 // iguala el volumen entre samples
    float cents = 0;                // ajuste fino detectado
    std::vector<int> cuts;          // inicio de cada trozo, mas el final
    int length() const { return (int) l.size(); }
    double seconds() const { return length() / rate; }

    void finish()                   // orillas suaves y volumen parejo
    {
        const int n = length(), f = std::min (n / 2, (int) (rate * 0.003));
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            const float e = f > 0 ? std::min (1.0f, (float) std::min (i, n - 1 - i) / (float) f) : 1.0f;
            l[(size_t) i] *= e; r[(size_t) i] *= e;
            pk = std::max (pk, std::max (std::abs (l[(size_t) i]), std::abs (r[(size_t) i])));
        }
        gain = pk > 1e-4f ? 0.8f / pk : 1.0f;
    }
};

constexpr int kScales = 6;
struct Scale { int n; int d[12]; };
constexpr Scale scales[kScales] = {
    { 7, { 0, 2, 3, 5, 7, 8, 10 } }, { 7, { 0, 2, 4, 5, 7, 9, 11 } }, { 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    { 7, { 0, 2, 3, 5, 7, 9, 10 } }, { 7, { 0, 1, 3, 5, 7, 8, 10 } }, { 5, { 0, 3, 5, 7, 10 } } };
enum { Menor, Mayor, Libre, Dorica, Frigia, Penta };
inline bool inScale (int note, int root, int type)
{
    const int pc = ((note - root) % 12 + 12) % 12; const auto& s = scales[type];
    for (int i = 0; i < s.n; ++i) if (s.d[i] == pc) return true;
    return false;
}
inline int snap (int note, int root, int type)
{
    for (int o : { 0, -1, 1, -2, 2, -3, 3 }) if (inScale (note + o, root, type)) return note + o;
    return note;
}
inline int stepUp (int note, int steps, int root, int type)              // sube grados dentro de la escala
{
    if (type == Libre) { const int st[] = { 0, 2, 4, 5, 7, 9, 10, 12 }; return note + st[std::min (steps, 7)]; }
    while (steps > 0) { ++note; if (inScale (note, root, type)) --steps; }
    return note;
}

struct Settings
{
    float pos = 0.5f, spray = 0.38f, sizeMs = 90, pump = 0, cutoff = 14000, space = 0.3f, riser = 0;
    int rhythm = 2;                                                     // 0..3 = 1/4..1/32, 4 libre
    float volume = 1; bool hold = false; int mode = 0, scaleRoot = 0, scaleType = Libre, chord = 0;
    float density = 28, advance = 0.15f, reverse = 0, soft = 0.8f, shimmer = 0, width = 0.6f; int pumpDiv = 2; float pumpCurve = 0.5f;
    float tune = 0, detune = 0.06f; int root = 60; float glide = 0;
    float a = 0.01f, d = 0.5f, s = 0.85f, r = 0.8f;
    int unison = 1; float sat = 0, sub = 0, reso = 0.1f;
    float risRhythm = 1, risTone = 12, risBright = 0.8f, risSpace = 0.6f;
    int lfoRate = 3; float lfoAmt = 0; int lfoDest = 2; bool mono = false;
};
constexpr double kLfoBeats[] = { 32, 16, 8, 4, 2, 1, 0.5, 0.25 };
constexpr double kPumpBeats[] = { 4, 2, 1, 0.5 };

struct GrainEvent { float pos = 0, y = 0, sec = 0, hit = 0; };     // hit: fuerza si es el grano que abre una nota o un golpe

class Reverb
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const double ms[8] = { 31.3, 37.9, 43.1, 49.7, 57.1, 64.3, 71.9, 83.3 };
        for (int i = 0; i < 8; ++i)
        {
            len[i] = ms[i] * 0.001 * sr;
            buf[i].assign ((size_t) (len[i] + sr * 0.004) + 8, 0.0f);
            w[i] = 0; lp[i] = 0; ph[i] = i * 0.785; cur[i] = mod[i] = (float) (0.0012 * sr);
        }
    }
    void clear() { for (int i = 0; i < 8; ++i) { std::fill (buf[i].begin(), buf[i].end(), 0.0f); lp[i] = 0; } }
    void control (float amount)
    {
        const double t60 = 1.2 + 9.0 * amount * amount;
        for (int i = 0; i < 8; ++i)
        {
            fb[i] = (float) std::pow (10.0, -3.0 * len[i] / sr / t60);
            ph[i] += 2 * kPi * (0.11 + 0.07 * i) * 16.0 / sr;
            mod[i] = (float) (std::sin (ph[i]) * 0.0009 * sr + 0.0012 * sr);
        }
        damp = 1.0f - (float) std::exp (-2 * kPi * 6500.0 / sr);
    }
    void process (float inL, float inR, float& oL, float& oR)
    {
        float y[8], sum = 0;
        for (int i = 0; i < 8; ++i)
        {
            const int n = (int) buf[i].size();
            cur[i] += (mod[i] - cur[i]) * 0.001f;
            double p = w[i] - len[i] - cur[i]; if (p < 0) p += n;
            const int a = (int) p, b = a + 1 < n ? a + 1 : 0; const float f = (float) (p - a);
            const float v = buf[i][(size_t) a] + (buf[i][(size_t) b] - buf[i][(size_t) a]) * f;
            lp[i] += damp * (v - lp[i]);
            y[i] = lp[i] * fb[i]; sum += y[i];
        }
        sum *= 0.25f;
        for (int i = 0; i < 8; ++i)
        {
            buf[i][(size_t) w[i]] = ((i & 1) ? inR : inL) * 0.35f + y[i] - sum + 1e-20f;
            if (++w[i] >= (int) buf[i].size()) w[i] = 0;
        }
        oL = y[0] - y[2] + y[4] - y[6] + 0.5f * (y[1] - y[5]);
        oR = y[1] - y[3] + y[5] - y[7] + 0.5f * (y[0] - y[4]);
    }
private:
    double sr = 44100, len[8] {}, ph[8] {};
    std::vector<float> buf[8]; int w[8] {}; float lp[8] {}, fb[8] {}, mod[8] {}, cur[8] {}, damp = 0.5f;
};

class Engine
{
public:
    static constexpr int kVoices = 16, kGrains = 56, kEvents = 256, kBudget = 420;

    std::array<GrainEvent, kEvents> events {};                          // granos recientes, para la pantalla
    std::atomic<uint32_t> eventCount { 0 };
    float strike = 0;
    std::array<std::atomic<float>, kVoices> uiHead {};                   // cabeza de cada voz, -1 si calla
    std::atomic<float> uiPump { 1 };
    std::array<std::atomic<uint8_t>, 128> uiNotes {};                    // notas que suenan (con acordes y escala)

    Engine()
    {
        for (int i = 0; i <= kWin; ++i) win[i] = 0.5f - 0.5f * (float) std::cos (kPi * i / kWin);
        for (auto& h : uiHead) h = -1.0f;
        for (auto& n : uiNotes) n = 0;
    }

    void prepare (double sampleRate) { sr = sampleRate; reverb.prepare (sr); reset(); }
    void reset()
    {
        for (auto& v : voices) v = {};
        std::fill (std::begin (down), std::end (down), false); std::fill (std::begin (count), std::end (count), 0); std::fill (std::begin (ref), std::end (ref), 0);
        reverb.clear(); pedal = false; bend = 0; first = true; ctl = 0; stackN = 0; lastPitch = -1; pumpG = 1; hpL[0] = hpL[1] = hpR[0] = hpR[1] = 0;
        satX[0] = satX[1] = 0; env = 0; kill = 1; killing = false; armed = false; lastStep = INT64_MIN;
    }

    void setSample (const Sample* smp)
    {
        if (smp == sample) return;
        sample = smp;
        for (auto& v : voices) { v.resL = v.lastL; v.resR = v.lastR; for (auto& g : v.grains) g.on = false; v.next = 0; v.travel = 0; v.slice = 0; if (target.mode == 1 && v.stage != Off) v.stage = Release; }
    }
    // Reloj: con el DAW andando manda su posicion; detenido, sigue uno interno
    void setTransport (bool playing, double hostBeat, double hostBpm)
    {
        bpm = std::clamp (hostBpm, 20.0, 400.0);
        if (playing) beat = hostBeat;
        if (playing != wasPlaying) { lastStep = INT64_MIN; wasPlaying = playing; }
    }

    //==== teclas ==============================================================
    void noteOn (int key, float vel)
    {
        key &= 127;
        bool any = false; for (bool k : down) any = any || k;
        if (target.hold && ! any) { for (auto& v : voices) if (v.stage != Off) v.stage = Release; stackN = 0; }
        if (! wasPlaying && activeVoices() == 0) { beat = 0; lastStep = INT64_MIN; }                          // sin DAW, el ritmo arranca con la nota
        if (down[key]) noteOff (key);
        down[key] = true; int n = 0; const auto& t = target;
        if (t.mode == 1) notes[key][n++] = (uint8_t) key;
        else
        {
            const int base = t.scaleType == Libre ? key : snap (key, t.scaleRoot, t.scaleType);
            const int deg[4] = { 0, t.chord == 1 ? 4 : 2, 4, 6 }, num = t.mono ? 1 : t.chord == 0 ? 1 : t.chord == 1 ? 2 : t.chord == 2 ? 3 : 4;
            for (int i = 0; i < num; ++i) { const int q = stepUp (base, deg[i], t.scaleRoot, t.scaleType); if (q >= 0 && q < 128) notes[key][n++] = (uint8_t) q; }
        }
        count[key] = n;
        for (int i = 0; i < n; ++i) { ++ref[notes[key][i]]; start (notes[key][i], vel); }
    }
    void noteOff (int key)
    {
        key &= 127; if (! down[key]) return;
        down[key] = false;
        for (int i = 0; i < count[key]; ++i) { const int q = notes[key][i]; if (ref[q] > 0) --ref[q]; if (! target.hold && ! pedal && ref[q] == 0) stop (q); }
        count[key] = 0;
    }
    void setPedal (bool on) { pedal = on; if (! on && ! target.hold) releaseLoose(); }
    void setBend (float semis) { bend = semis; }
    void allOff()
    {
        std::fill (std::begin (down), std::end (down), false); std::fill (std::begin (ref), std::end (ref), 0); std::fill (std::begin (count), std::end (count), 0); stackN = 0;
        for (auto& v : voices) if (v.stage != Off) v.stage = Release;
    }

    void setSettings (const Settings& t)
    {
        const bool wasHold = target.hold, wasMono = target.mono;
        target = t;
        if (first) { s = t; first = false; }
        if (wasHold && ! t.hold && ! pedal) releaseLoose();
        if (wasMono != t.mono) { stackN = 0; for (auto& v : voices) if (v.stage != Off) v.stage = Release; }
    }
    int activeVoices() const { int n = 0; for (auto& v : voices) n += v.stage != Off; return n; }

    //==== audio (suma sobre lo que haya en L y R) ==============================
    void render (float* L, float* R, int n)
    {
        const bool ok = sample != nullptr && sample->length() > 8;
        for (int i = 0; i < n; ++i)
        {
            if (ctl == 0) control();
            ctl = (ctl + 1) & 15;
            float l = 0, r = 0;
            if (ok) for (auto& v : voices) if (v.stage != Off || v.resL != 0 || v.resR != 0) voice (v, l, r);
            if (satD > 1.001f) { l = saturate (l, 0); r = saturate (r, 1); } else { satX[0] = l; satX[1] = r; }
            float wl, wr; reverb.process (l * kill, r * kill, wl, wr);
            kill += (killTo - kill) * killC;
            l = l * dry + wl * wet * kill; r = r * dry + wr * wet * kill;
            if (hpG > 0) { l = highpass (l, hpL); r = highpass (r, hpR); }
            pumpG += (pumpTo - pumpG) * pumpC;
            l *= pumpG * s.volume; r *= pumpG * s.volume;
            const float pk = std::max (std::abs (l), std::abs (r));                                        // limitador suave de salida
            env = pk > env ? env + (pk - env) * limA : env * limR;
            const float g = env > 0.82f ? 0.82f / env : 1.0f;
            L[i] += clip (l * g); R[i] += clip (r * g);
        }
        for (int k = 0; k < kVoices; ++k) uiHead[(size_t) k] = voices[k].stage == Off ? -1.0f : (float) head (voices[k]);
        uint8_t on[128] {}; for (auto& v : voices) if (v.stage == Attack || v.stage == Decay) on[v.note & 127] = 1;
        for (size_t k = 0; k < 128; ++k) uiNotes[k] = on[k];
        uiPump = pumpG;
    }

private:
    enum Stage { Off, Attack, Decay, Release };
    struct Grain { bool on = false; double pos = 0, inc = 0; float age = 0, dAge = 0, gl = 0, gr = 0, eA = 1, eD = 1; };
    struct Voice
    {
        int note = -1, slice = 0; float vel = 0, env = 0; Stage stage = Off; uint64_t born = 0; bool fresh = false;
        double travel = 0, next = 0, pitch = 60, mul = 1, subPh = 0;
        float ic1[2] {}, ic2[2] {}, lastL = 0, lastR = 0, resL = 0, resR = 0;
        std::array<Grain, kGrains> grains {};
    };

    static constexpr int kWin = 1024;
    float win[kWin + 1];
    double sr = 44100; const Sample* sample = nullptr;
    Settings s, target; bool first = true, pedal = false, down[128] {};
    uint8_t notes[128][4] {}; int count[128] {}, ref[128] {};
    uint8_t stack[64] {}; int stackN = 0;
    std::array<Voice, kVoices> voices; uint64_t clock = 0;
    Reverb reverb; Rng rng;
    float bend = 0; int ctl = 0, live = 0;
    double beat = 0, bpm = 120, lastPitch = -1; bool wasPlaying = false; int64_t lastStep = INT64_MIN; int lastDiv = -1; bool stepNow = false; double stepLen = 0.25;
    float lfo = 0, g = 0.5f, k = 1, a1 = 0.5f, atk = 0.01f, dec = 0.001f, rel = 0.001f, resDecay = 0.99f, sizeNow = 100, dens = 28, tuneNow = 0;
    float dry = 1, wet = 0, satD = 1, satK = 1, hpG = 0, hpA = 0, hpL[2] {}, hpR[2] {}, pumpG = 1, pumpTo = 1, pumpC = 0.1f, env = 0, limA = 0.1f, limR = 0.999f;
    float kill = 1, killTo = 1, killC = 0.01f; bool killing = false, armed = false; double satX[2] {};

    bool synced() const { return s.rhythm < 4; }
    int slices() const { return sample != nullptr ? std::max (1, (int) sample->cuts.size() - 1) : 1; }
    double cut (int i) const { return (size_t) i >= sample->cuts.size() ? (double) std::min (i, 1) : sample->cuts.empty() ? (double) i : (double) sample->cuts[(size_t) i] / sample->length(); }

    void start (int note, float vel)
    {
        const float vl = 0.25f + 0.75f * vel * vel;
        if (target.mono && target.mode == 0)
        {
            if (stackN < 64) stack[stackN++] = (uint8_t) note;
            auto& v = voices[0];
            if (v.stage == Attack || v.stage == Decay) { v.note = note; v.vel = vl; return; }                  // ligado: se desliza sin volver a atacar
            begin (v, note, vl); return;
        }
        Voice* best = nullptr;
        for (auto& v : voices) if (v.stage != Off && v.note == note) { best = &v; break; }
        if (! best) for (auto& v : voices) if (v.stage == Off) { best = &v; break; }
        if (! best) for (auto& v : voices) if (v.stage == Release && (! best || v.env < best->env)) best = &v;
        if (! best) for (auto& v : voices) if (! best || v.born < best->born) best = &v;
        begin (*best, note, vl);
    }
    void begin (Voice& v, int note, float vel)
    {
        v.resL = v.lastL; v.resR = v.lastR;                              // sin clic al robar voz
        for (auto& q : v.grains) q.on = false;
        v.note = note; v.vel = vel; v.stage = Attack; v.env = 0; v.born = ++clock; v.travel = 0; v.next = 0; v.fresh = true; v.subPh = 0;
        v.ic1[0] = v.ic1[1] = v.ic2[0] = v.ic2[1] = 0;
        v.slice = ((note - 36) % slices() + slices()) % slices();
        v.pitch = target.glide > 0.001f && lastPitch >= 0 ? lastPitch : note; lastPitch = note; strike = std::max (strike, vel);
    }
    void stop (int note)
    {
        if (target.mono && target.mode == 0)
        {
            int m = 0; for (int i = 0; i < stackN; ++i) if (stack[i] != note) stack[m++] = stack[i];
            stackN = m;
            if (stackN > 0) voices[0].note = stack[stackN - 1]; else if (voices[0].stage != Off) voices[0].stage = Release;
            return;
        }
        for (auto& v : voices) if (v.note == note && v.stage != Off) v.stage = Release;
    }
    void releaseLoose()
    {
        int m = 0; for (int i = 0; i < stackN; ++i) if (ref[stack[i]] > 0) stack[m++] = stack[i];
        stackN = m;
        for (auto& v : voices) if (v.stage != Off && v.note >= 0 && ref[v.note & 127] == 0) v.stage = Release;
    }

    double head (const Voice& v) const                                   // posicion 0..1 dentro del sample
    {
        if (s.mode == 1) { const int i = std::min (v.slice, slices() - 1); return (s.advance < -1 ? cut (i + 1) : cut (i)) + v.travel; }
        double p = s.pos + v.travel;
        if (s.lfoDest == 0) p += lfo * s.lfoAmt * 0.25;
        return p >= 0 && p <= 1 ? p : p - std::floor (p);
    }
    static float clip (float x)
    {
        const float a = std::abs (x);
        return a <= 0.85f ? x : std::copysign (0.85f + 0.14f * std::tanh ((a - 0.85f) / 0.14f), x);
    }
    float saturate (float x, int c)                                      // tanh con antiderivada: menos aliasing
    {
        auto lc = [] (double z) { z = std::abs (z); return z + std::log1p (std::exp (-2 * z)) - 0.693147180559945; };
        const double x0 = x * satD, x1 = satX[c] * satD, d = x0 - x1; satX[c] = x;
        return satK * (float) (std::abs (d) < 1e-4 ? std::tanh (0.5 * (x0 + x1)) : (lc (x0) - lc (x1)) / d);
    }
    float highpass (float x, float* z)
    {
        const float v3 = x - z[1], bp = hpA * (z[0] + hpG * v3), lp = z[1] + hpG * bp;
        z[0] = 2 * bp - z[0]; z[1] = 2 * lp - z[1]; return x - 1.6f * bp - lp;
    }

    void control()                                                       // cada 16 muestras
    {
        const float c = 1.0f - std::exp (-16.0f / (float) (0.015 * sr));
        auto go = [c] (float& v, float t) { v += c * (t - v); };
        const Settings t = target; const float oldPos = s.pos; (void) oldPos;
        go (s.pos, t.pos); go (s.spray, t.spray); go (s.sizeMs, t.sizeMs); go (s.pump, t.pump); go (s.space, t.space); go (s.riser, t.riser); go (s.volume, t.volume);
        go (s.density, t.density); go (s.advance, t.advance); go (s.reverse, t.reverse); go (s.soft, t.soft); go (s.shimmer, t.shimmer); go (s.width, t.width); go (s.pumpCurve, t.pumpCurve);
        go (s.tune, t.tune); go (s.detune, t.detune); go (s.sat, t.sat); go (s.sub, t.sub); go (s.reso, t.reso); go (s.lfoAmt, t.lfoAmt);
        s.cutoff *= std::exp (c * std::log (t.cutoff / s.cutoff));
        s.rhythm = t.rhythm; s.mode = t.mode; s.scaleRoot = t.scaleRoot; s.scaleType = t.scaleType; s.pumpDiv = t.pumpDiv; s.root = t.root; s.glide = t.glide; s.a = t.a; s.d = t.d; s.s = t.s; s.r = t.r;
        s.unison = t.unison; s.risRhythm = t.risRhythm; s.risTone = t.risTone; s.risBright = t.risBright; s.risSpace = t.risSpace; s.lfoRate = t.lfoRate; s.lfoDest = t.lfoDest; s.hold = t.hold; s.mono = t.mono;

        beat += bpm / 60.0 * 16.0 / sr;
        const float up = s.riser;

        // soltar la subida corta la cola para que el drop entre limpio
        if (up > 0.35f) armed = true;
        if (armed && t.riser < 0.05f) { armed = false; killing = true; killTo = 0; killC = 1.0f - std::exp (-1.0f / (float) (0.012 * sr)); }
        if (killing && kill < 0.01f) { reverb.clear(); killing = false; killTo = 1; killC = 1.0f - std::exp (-1.0f / (float) (0.01 * sr)); }

        const double ph = beat / kLfoBeats[s.lfoRate]; lfo = (float) std::sin (2 * kPi * (ph - std::floor (ph)));
        tuneNow = s.tune + s.risTone * up + (s.lfoDest == 3 ? lfo * s.lfoAmt * 7.0f : 0.0f);

        float hz = s.cutoff; if (s.lfoDest == 2) hz *= std::exp2 (lfo * s.lfoAmt * 3.0f);
        hz *= std::pow (std::max (1.0f, 19000.0f / hz), up * s.risBright);
        hz = std::clamp (hz, 30.0f, (float) (sr * 0.45));
        g = (float) std::tan (kPi * hz / sr); k = 2.0f - 1.85f * s.reso; a1 = 1.0f / (1.0f + g * (g + k));
        if (up > 0.02f) { hpG = (float) std::tan (kPi * 20.0 * std::exp2 (up * 4.6 * std::max (s.risBright, 0.3f)) / sr); hpA = 1.0f / (1.0f + hpG * (hpG + 1.6f)); }
        else if (hpG > 0) { hpG = 0; hpL[0] = hpL[1] = hpR[0] = hpR[1] = 0; }

        sizeNow = std::clamp (s.sizeMs * (s.lfoDest == 1 ? std::exp2 (lfo * s.lfoAmt * 2.0f) : 1.0f), 4.0f, 1000.0f);
        atk = 1.0f / (float) (std::max (0.002f, s.a) * sr);
        dec = 1.0f - std::exp (-1.0f / (float) (std::max (0.005f, s.d) * 0.33 * sr));
        rel = 1.0f - std::exp (-1.0f / (float) (std::max (0.01f, s.r) * 0.25 * sr));
        resDecay = std::exp (-1.0f / (float) (0.0015 * sr));
        const float sp = std::min (1.0f, s.space + (1.0f - s.space) * s.risSpace * up);
        reverb.control (sp); wet = sp * 0.9f; dry = 1.0f - 0.55f * sp * sp;
        satD = 1.0f + s.sat * s.sat * 22.0f; satK = 1.0f / (float) std::pow (satD, 0.72); if (s.sat < 0.002f) satD = 1;
        limA = 1.0f - std::exp (-1.0f / (float) (0.0006 * sr)); limR = std::exp (-1.0f / (float) (0.09 * sr));

        // bombeo
        const double pb = beat / kPumpBeats[s.pumpDiv], pp = pb - std::floor (pb);
        const float w = 0.25f + 0.70f * s.pumpCurve, x = std::min (1.0f, (float) pp / w);
        pumpTo = 1.0f - s.pump * (1.0f - x * x * (3.0f - 2.0f * x)); pumpC = 1.0f - std::exp (-1.0f / (float) (0.0025 * sr));

        // rejilla de ritmo
        stepNow = false; dens = s.density * (1.0f + 5.0f * up * s.risRhythm);
        if (synced())
        {
            const int div = std::min (4, s.rhythm + (int) std::lround (up * s.risRhythm * (float) (4 - s.rhythm))), m = 1 << div;
            stepLen = 1.0 / m; const auto idx = (int64_t) std::floor (beat * m + 1e-6);
            if (div != lastDiv) { lastDiv = div; if (lastStep != INT64_MIN) lastStep = idx; }
            if (idx != lastStep) { stepNow = lastStep != INT64_MIN; lastStep = idx; }
        }

        live = 0;
        for (auto& v : voices)
        {
            if (v.stage == Off) continue;
            for (auto& q : v.grains) live += q.on;
            if (sample == nullptr || sample->length() <= 8) continue;
            const double gl = s.glide > 0.001f ? 1.0 - std::exp (-16.0 / (s.glide * 0.35 * sr)) : 1.0; v.pitch += (v.note - v.pitch) * gl;
            v.mul = std::exp2 ((tuneNow + bend + (s.mode == 0 ? v.pitch - s.root - sample->cents * 0.01 : 0.0)) / 12.0);
            if (s.mode == 1)
            {
                v.travel += (1.0 + s.advance) * 16.0 / sr / sample->seconds();
                const int i = std::min (v.slice, slices() - 1);
                if (sample->cuts.size() > 1 && std::abs (v.travel) >= cut (i + 1) - cut (i)) { v.travel = 0; if (! s.hold) v.stage = Release; }
            }
            else { v.travel += s.advance * 16.0 / sr / sample->seconds(); v.travel -= std::floor (v.travel); }
            if (stepNow && synced() && ! v.fresh) { if (v.next <= 0) hit (v); v.next = 0; }
        }
    }

    // Un golpe del ritmo: uno o varios granos juntos
    void hit (Voice& v)
    {
        const int n = 1 + (int) (s.density / 45.0f); const double nearBeat = std::abs (beat - std::round (beat)); strike = std::max (strike, v.vel * (nearBeat < 0.02 ? 0.9f : 0.4f));
        const float overlap = (float) (sizeNow * 0.001 / (stepLen * 60.0 / bpm)) * n * 0.55f;
        const float amp = 0.72f / std::sqrt (std::max (1.0f, overlap)) / std::sqrt ((float) n * 0.7f + 0.3f);
        for (int i = 0; i < n; ++i) unison (v, 0, amp, true);
    }
    void unison (Voice& v, float age, float amp, bool tight)
    {
        const int u = std::clamp (s.unison, 1, 7); const float a = amp / std::sqrt ((float) u);
        for (int i = 0; i < u; ++i) { const float o = u > 1 ? (float) i / (float) (u - 1) * 2.0f - 1.0f : 0.0f; spawn (v, age, a, o * 0.17f, o * 0.6f, tight); }
    }

    void spawn (Voice& v, float startAge, float amp, float det, float side, bool tight)
    {
        if (live >= kBudget) return;
        Grain* fr = nullptr; for (auto& x : v.grains) if (! x.on) { fr = &x; break; }
        if (! fr) return;
        auto& q = *fr; ++live;
        const double n = sample->length(), len = sizeNow * 0.001 * sr;    // largo en muestras de salida
        double semi = det + rng.bi() * s.detune; float up = 0;
        if (rng.uni() < std::min (1.0f, s.shimmer * 1.25f))
        {
            up = 1;
            if (s.shimmer > 0.5f && rng.uni() < (s.shimmer - 0.5f) * 1.8f)  // destello alto: otras notas de la escala
            { const int ty = s.scaleType == Libre ? (int) Penta : s.scaleType, rt = s.scaleType == Libre ? v.note : s.scaleRoot; semi += stepUp (v.note, 1 + (int) (rng.uni() * 7.0f), rt, ty) - v.note; }
            else semi += 12;
        }
        const double base = std::exp2 (semi / 12.0) * sample->rate / sr, span = base * v.mul * len;
        double lo = 0, hi = 1, reach = s.spray * s.spray * 0.5;
        if (s.mode == 1 && sample->cuts.size() > 1) { const int i = std::min (v.slice, slices() - 1); lo = cut (i); hi = cut (i + 1); reach = s.spray * s.spray * 0.25 * (hi - lo); }
        double p = std::clamp (head (v) + rng.bi() * reach, lo, hi) * n;
        p = std::max (0.0, std::min (p, n - 2.0 - span));                 // que el grano quepa completo
        const bool back = rng.uni() < s.reverse;
        q.inc = back ? -base : base;
        q.pos = (back ? std::min (p + span, n - 2.0) : p) + q.inc * v.mul * startAge * len;
        q.dAge = (float) (1.0 / len); q.age = startAge;
        const float fl = std::min (0.5f, (float) (0.0015 * sr / len));
        q.eA = 1.0f / std::max (fl, 0.5f * s.soft * (tight ? 0.16f : 1.0f)); q.eD = 1.0f / std::max (fl * 2, tight ? 0.15f + 0.75f * s.soft : 0.5f * s.soft);
        const float pan = std::clamp (0.5f + 0.5f * s.width * (s.unison > 1 ? side + 0.4f * rng.bi() : rng.bi()), 0.0f, 1.0f);
        const float am = amp * sample->gain * (up > 0 ? 0.65f : 1.0f);
        q.gl = am * std::sqrt (1.0f - pan) * 1.41421356f; q.gr = am * std::sqrt (pan) * 1.41421356f; q.on = true;

        const uint32_t c = eventCount.load (std::memory_order_relaxed);
        events[c % kEvents] = { (float) (p / n), rng.uni(), (float) (len / sr), strike }; strike = 0;
        eventCount.store (c + 1, std::memory_order_release);
    }

    float cloudAmp (const Voice& v) const                                // granos coherentes suman mas fuerte que los dispersos
    {
        const double overlap = std::min ((double) kGrains, (double) dens * sizeNow * 0.001) * (1.0 - 0.4 * s.soft);
        const double spread = std::abs ((s.mode == 1 ? 1.0 + s.advance : (double) s.advance) - v.mul) * sizeNow * 0.001 * 0.3 + s.spray * s.spray * sample->seconds() * 0.3;
        const double coh = std::exp (-spread / 0.002);
        return (overlap <= 1 ? 1.0f : (float) std::pow (overlap, -(0.5 + 0.5 * coh))) * (float) std::pow (std::clamp (s.unison, 1, 7), -0.5 * coh);
    }

    void voice (Voice& v, float& outL, float& outR)
    {
        float l = 0, r = 0;
        if (v.stage != Off)
        {
            if (v.stage == Attack)       { v.env += atk; if (v.env >= 1) { v.env = 1; v.stage = Decay; } }
            else if (v.stage == Decay)   v.env += dec * (s.s - v.env);
            else                         { v.env += rel * (-0.001f - v.env); if (v.env <= 0) { v.env = 0; v.stage = Off; } }

            if (v.fresh)
            {
                v.fresh = false; v.pitch = s.glide > 0.001f ? v.pitch : v.note;
                v.mul = std::exp2 ((tuneNow + bend + (s.mode == 0 ? v.pitch - s.root - sample->cents * 0.01 : 0.0)) / 12.0);
                if (synced())                                             // suena ya, y se salta el siguiente golpe si esta encima
                {
                    hit (v); const double m = 1.0 / stepLen, left = std::ceil (beat * m - 1e-6) / m - beat;
                    v.next = left < stepLen * 0.4 ? 1 : 0;
                }
                else
                {
                    const float a = cloudAmp (v); const int m = std::min (kGrains / std::max (1, s.unison) - 2, (int) (dens * sizeNow * 0.001f));
                    for (int i = 0; i < m; ++i) unison (v, std::min (0.98f, ((float) i + rng.uni()) / (float) m), a, false);
                    if (m <= 0) unison (v, 0, a, false);
                    v.next = sr / dens * (m <= 0 ? 1.0 : rng.uni());
                }
            }
            if (! synced())
            {
                v.next -= 1;
                if (v.next <= 0) { unison (v, 0, cloudAmp (v), false); v.next = std::max (1.0, v.next + sr / dens * (1.0 + 0.6 * rng.bi())); }
            }

            const float* sl = sample->l.data(); const float* sr_ = sample->r.data(); const int n = sample->length(); const double mul = v.mul;
            for (auto& q : v.grains)
            {
                if (! q.on) continue;
                const int i = (int) q.pos;
                if (q.pos >= 1 && i < n - 2)
                {
                    const float f = (float) (q.pos - i), e = std::min (1.0f, std::min (q.age * q.eA, (1.0f - q.age) * q.eD));
                    const float w = win[(int) (std::max (0.0f, e) * kWin)];
                    auto h = [f, i] (const float* d)
                    {
                        const float y0 = d[i - 1], y1 = d[i], y2 = d[i + 1], y3 = d[i + 2];
                        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
                        return ((c3 * f + c2) * f + c1) * f + y1;
                    };
                    l += h (sl) * w * q.gl; r += h (sr_) * w * q.gr;
                }
                q.pos += q.inc * mul; q.age += q.dAge;
                if (q.age >= 1) q.on = false;
            }
            auto filt = [&] (float x, int c)
            {
                const float v3 = x - v.ic2[c], bp = a1 * (v.ic1[c] + g * v3), lp = v.ic2[c] + g * bp;
                v.ic1[c] = 2 * bp - v.ic1[c]; v.ic2[c] = 2 * lp - v.ic2[c];
                return lp;
            };
            l = filt (l, 0); r = filt (r, 1);
            if (s.sub > 0.001f && s.mode == 0)
            {
                v.subPh += 440.0 * std::exp2 ((v.pitch + bend + tuneNow - 69.0 - 12.0) / 12.0) / sr; v.subPh -= std::floor (v.subPh);
                const float sb = (float) std::sin (2 * kPi * v.subPh) * s.sub * 0.42f; l += sb; r += sb;
            }
            const float amp = v.env * v.vel * 1.35f; l *= amp; r *= amp;
            if (! std::isfinite (l + r)) { l = r = 0; v = {}; }
        }
        l += v.resL; r += v.resR;
        v.resL *= resDecay; v.resR *= resDecay;
        if (std::abs (v.resL) + std::abs (v.resR) < 1e-6f) v.resL = v.resR = 0;
        v.lastL = l; v.lastR = r;
        outL += l; outR += r;
    }
};

//==== cortar en trozos: busca golpes y silabas ================================
inline void findCuts (Sample& smp)
{
    const int n = smp.length(), hop = std::max (32, (int) (smp.rate * 0.005)); smp.cuts.clear(); if (n < hop * 20) { smp.cuts = { 0, n }; return; }
    std::vector<float> e; e.reserve ((size_t) (n / hop));
    float pl = 0, pr = 0;
    for (int i = 0; i + hop <= n; i += hop)
    {
        double a = 0, h = 0; for (int j = i; j < i + hop; ++j) { const float x = smp.l[(size_t) j], y = smp.r[(size_t) j]; a += x * x + y * y; h += (x - pl) * (x - pl) + (y - pr) * (y - pr); pl = x; pr = y; }
        e.push_back ((float) std::log10 ((a + 4 * h) / hop * smp.gain * smp.gain + 1e-5));
    }
    const int m = (int) e.size(); std::vector<float> on ((size_t) m, 0.0f);
    for (int i = 4; i < m; ++i) { const float before = (e[(size_t) i - 4] + e[(size_t) i - 3] + e[(size_t) i - 2]) / 3; const float now = (e[(size_t) i] + e[(size_t) std::min (m - 1, i + 1)]) / 2; on[(size_t) i] = std::max (0.0f, now - before); }
    struct C { int i; float s; }; std::vector<C> pk; const int gap = std::max (1, (int) (0.07 * smp.rate / hop));
    for (int i = 1; i < m - 1; ++i) if (on[(size_t) i] > 0.32f)
    {
        bool top = true; for (int j = std::max (0, i - gap); j <= std::min (m - 1, i + gap) && top; ++j) if (on[(size_t) j] > on[(size_t) i] || (on[(size_t) j] == on[(size_t) i] && j < i)) top = false;
        if (top) pk.push_back ({ i, on[(size_t) i] });
    }
    std::sort (pk.begin(), pk.end(), [] (C a, C b) { return a.s > b.s; }); if (pk.size() > 31) pk.resize (31);
    smp.cuts.push_back (0);
    if (pk.size() >= 2)
    {
        std::vector<int> c; for (auto& p : pk) c.push_back (std::max (0, (p.i - 2) * hop)); std::sort (c.begin(), c.end());
        for (int x : c) if (x - smp.cuts.back() > (int) (smp.rate * 0.05)) smp.cuts.push_back (x);
    }
    else for (int i = 1; i < 8; ++i) smp.cuts.push_back ((int) ((int64_t) n * i / 8));   // sin golpes claros: ocho partes iguales
    smp.cuts.push_back (n);
}

//==== detectar la nota del sample (YIN) ======================================
struct Pitch { bool ok = false; int note = 60; float cents = 0; };
inline Pitch detectPitch (const Sample& smp)
{
    const int dec = std::max (1, (int) (smp.rate / 11025.0)); const double rate = smp.rate / dec;
    std::vector<float> m ((size_t) (smp.length() / dec));
    for (size_t i = 0; i < m.size(); ++i)
    { float a = 0; for (int j = 0; j < dec; ++j) a += smp.l[i * (size_t) dec + (size_t) j] + smp.r[i * (size_t) dec + (size_t) j]; m[i] = a / (2.0f * (float) dec); }
    const int W = 1024, T = (int) (rate / 50.0);
    if ((int) m.size() < W + T + 1) return {};
    struct Hit { double midi; double weight; }; std::vector<Hit> hits;
    const int frames = 24; double total = 0;
    for (int f = 0; f < frames; ++f)
    {
        const size_t o = (size_t) ((double) (m.size() - (size_t) (W + T + 1)) * f / (frames - 1));
        double e = 0; for (int i = 0; i < W; ++i) e += m[o + (size_t) i] * m[o + (size_t) i];
        total += e;
        std::vector<double> d ((size_t) T + 1, 1.0); double run = 0;
        for (int t = 1; t <= T; ++t)
        {
            double a = 0; for (int i = 0; i < W; ++i) { const double x = m[o + (size_t) i] - m[o + (size_t) (i + t)]; a += x * x; }
            run += a; d[(size_t) t] = run > 0 ? a * t / run : 1.0;
        }
        for (int t = 5; t < T; ++t)
            if (d[(size_t) t] < 0.12)
            {
                while (t + 1 < T && d[(size_t) t + 1] < d[(size_t) t]) ++t;
                const double a = d[(size_t) t - 1], b = d[(size_t) t], c = d[(size_t) t + 1], den = a - 2 * b + c;
                const double tt = t + (den > 1e-12 ? 0.5 * (a - c) / den : 0.0);
                hits.push_back ({ 69.0 + 12.0 * std::log2 (rate / tt / 440.0), e });
                break;
            }
    }
    double best = 0, bw = 0;
    for (auto& h : hits)
    {
        double w = 0, sum = 0;
        for (auto& o : hits) if (std::abs (o.midi - h.midi) < 0.6) { w += o.weight; sum += o.weight * o.midi; }
        if (w > bw) { bw = w; best = sum / w; }
    }
    if (total <= 0 || bw < 0.5 * total || best < 12 || best > 115) return {};
    const int note = (int) std::lround (best);
    return { true, note, (float) ((best - note) * 100.0) };
}

//==== sonidos incluidos, sintetizados aqui mismo =============================
constexpr int kFactory = 4;
constexpr const char* kFactoryNames[kFactory] = { "Vidrio", "Coro", "Arpa", "Río" };
inline Sample makeFactory (int which)
{
    Sample out; out.rate = 44100; const int n = (int) (out.rate * 6.0);
    out.l.assign ((size_t) n, 0); out.r.assign ((size_t) n, 0);
    Rng rng; rng.s = 77 + (uint64_t) which * 1313;
    const double sr = out.rate, c3 = 261.625565;
    auto add = [&] (double t0, double hz, double amp, double tau, double pan, double atk)
    {
        const int a = (int) (t0 * sr); const double ph0 = rng.uni() * 6.28;
        for (int i = a; i < n; ++i)
        {
            const double t = (i - a) / sr, e = std::exp (-t / tau) * std::min (1.0, t / atk);
            if (t > tau * 9) break;
            const double v = amp * e * std::sin (ph0 + 2 * kPi * hz * t);
            out.l[(size_t) i] += (float) (v * std::sqrt (1 - pan)); out.r[(size_t) i] += (float) (v * std::sqrt (pan));
        }
    };
    if (which == 0)       // campanitas de vidrio alrededor de do
    {
        const double seq[] = { 1, 2, 1.5, 1, 3, 2, 1, 1.5, 4, 2, 1, 3 };
        for (int j = 0; j < 12; ++j)
        {
            const double f = c3 * seq[j], t = j * 0.45, p = rng.uni();
            add (t, f, 0.5, 0.9, 0.5, 0.002); add (t, f * 2.0, 0.2, 0.6, p, 0.002); add (t, f * 2.76, 0.16, 0.35, 1 - p, 0.001);
            add (t, f * 5.4, 0.1, 0.18, p, 0.001); add (t, f * 8.93, 0.05, 0.08, 1 - p, 0.001);
        }
    }
    else if (which == 1)  // coro: armonicos con vocales que cambian
    {
        const double vow[4][3] = { { 700, 1150, 2700 }, { 450, 800, 2650 }, { 320, 2200, 2950 }, { 700, 1150, 2700 } };
        for (int vx = 0; vx < 6; ++vx)
        {
            const double det = std::exp2 (rng.bi() * 0.10 / 12.0), vib = 4.6 + rng.uni(), pan = (vx + 0.5) / 6, vp = rng.uni() * 6.28;
            double ph = rng.uni();
            for (int i = 0; i < n; ++i)
            {
                const double t = i / sr, u = t / 6.0 * 3.0; const int seg = std::min (2, (int) u); double m = u - seg; m = m * m * (3 - 2 * m);
                ph += c3 * det * (1 + 0.004 * std::sin (vp + 2 * kPi * vib * t)) / sr;
                if ((i & 0) == 0)
                {
                    double v = 0; const double x = 2 * kPi * (ph - std::floor (ph));
                    double s0 = 0, s1 = std::sin (x); const double c2 = 2 * std::cos (x);
                    static thread_local double amp[25];
                    if ((i & 255) == 0) for (int h = 1; h <= 24; ++h)
                    {
                        double a = 0; const double fh = h * c3;
                        for (int q = 0; q < 3; ++q) { const double fc = vow[seg][q] + m * (vow[seg + 1][q] - vow[seg][q]), bw = 90 + 50 * q; a += (q == 0 ? 1.0 : 0.55 / q) / (1 + (fh - fc) * (fh - fc) / (bw * bw)); }
                        amp[h] = (a + 0.02) / std::sqrt ((double) h);
                    }
                    for (int h = 1; h <= 24; ++h) { v += amp[h] * s1; const double s2 = c2 * s1 - s0; s0 = s1; s1 = s2; }
                    v += 0.015 * rng.bi();
                    out.l[(size_t) i] += (float) (0.2 * v * std::sqrt (1 - pan)); out.r[(size_t) i] += (float) (0.2 * v * std::sqrt (pan));
                }
            }
        }
    }
    else if (which == 2)  // arpa: cuerdas pulsadas en do
    {
        const double semi[] = { -12, 0, 7, 12, 16, 19, 24, 19, 14, 12, 7, 4, 0, -5, -12, 0 };
        for (int j = 0; j < 16; ++j)
        {
            const int a = (int) (j * 0.33 * sr); const double f = c3 * std::exp2 (semi[j] / 12.0), per = sr / f;
            const int N = (int) (per - 0.7); const double fr = per - 0.5 - N; std::vector<float> b ((size_t) N + 2);
            float z = 0; for (auto& x : b) { z += 0.55f * (rng.bi() - z); x = z; }
            const double pan = 0.25 + 0.5 * rng.uni(), ga = (1 - fr) / (1 + fr); double ap = 0, px = 0; size_t p = 0; float last = 0;
            const float keep = (float) std::pow (0.001, 1.0 / (f * 3.2));
            const size_t M = (size_t) N;
            for (int i = a; i < n; ++i)
            {
                const float y = b[p], avg = 0.5f * (y + last) * keep; last = y;
                ap = ga * avg + px - ga * ap; px = avg; b[p] = (float) ap; if (++p >= M) p = 0;
                out.l[(size_t) i] += (float) (0.6 * y * std::sqrt (1 - pan)); out.r[(size_t) i] += (float) (0.6 * y * std::sqrt (pan));
            }
        }
    }
    else                  // rio: ruido filtrado y gotas
    {
        float zl = 0, zr = 0, hl = 0, hr = 0;
        for (int i = 0; i < n; ++i)
        {
            const double t = i / sr; const float c = (float) (0.08 + 0.06 * std::sin (t * 2.1) + 0.03 * std::sin (t * 5.3));
            zl += c * (rng.bi() - zl); zr += c * (rng.bi() - zr); hl += 0.01f * (zl - hl); hr += 0.01f * (zr - hr);
            out.l[(size_t) i] = 3.0f * std::tanh (1.6f * (zl - hl)); out.r[(size_t) i] = 3.0f * std::tanh (1.6f * (zr - hr));
        }
        for (int j = 0; j < 150; ++j) add (rng.uni() * 5.9, 500 * std::exp2 (rng.uni() * 2.6), 0.16 * rng.uni(), 0.012 + 0.03 * rng.uni(), rng.uni(), 0.001);
    }
    out.finish(); findCuts (out);
    return out;
}
} // namespace cloud
