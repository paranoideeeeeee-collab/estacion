// La toma: guarda la voz segun su lugar en el proyecto, la separa en notas y convierte las correcciones en un Plan para el motor.
// Todo esto pasa fuera del hilo de audio. Sin JUCE.
#pragma once
#include "Engine.h"
#include <functional>
#include <map>
#include <memory>

namespace tonal
{
constexpr double kHop = Plan::kHop;
struct Frame { float midi = 0, rms = 0; bool known = false; };                      // midi 0: sin nota (aire, consonante o silencio)
struct Note
{
    int id = 0; int64_t a = 0, b = 0; float centre = 60; float dest = 60;           // cuadros [a, b); centre: donde la cantaste; dest: a donde va
    float centro = 0, deriva = 0, vibrato = 1, trans = 0.06f, formant = 0, gain = 0; bool lock = false; std::vector<float> line, print;       // gain en dB; line: tono dibujado, relativo a la nota (vacio: no hay)
    float home() const { return std::round (centre); }
    float now() const { return dest + (1 - centro) * (centre - home()); }           // donde queda su centro
    bool edited() const { return std::abs (dest - home()) > 0.001f || centro > 0.001f || deriva > 0.001f || std::abs (vibrato - 1) > 0.001f || std::abs (formant) > 0.005f || std::abs (gain) > 0.05f || lock || ! line.empty(); }
    void clear() { dest = home(); centro = deriva = 0; vibrato = 1; trans = 0.06f; formant = gain = 0; lock = false; line.clear(); }
    int64_t size() const { return b - a; }
};

class Take
{
public:
    void prepare (double rate) { if (rate == sr) return; sr = rate; pages.clear(); }
    double rate() const { return sr; }

    //==== audio ================================================================
    // pos: muestra del proyecto. Regresa true si algo cambio respecto a lo que habia.
    bool write (int64_t pos, const float* d, int n)
    {
        bool changed = false; if (pos < 0) { const int64_t skip = std::min<int64_t> (n, -pos); d += skip; n -= (int) skip; pos = 0; } while (n > 0)
        {
            const int64_t P = pageSize(), k = pos / P; const int o = (int) (pos - k * P), m = (int) std::min<int64_t> (n, P - o); auto& pg = pages[k]; if (pg.a.empty()) { pg.a.assign ((size_t) P, 0.0f); pg.have.assign ((size_t) (P / kBlock + 1), 0); }
            float dif = 0, en = 1e-9f; for (int i = 0; i < m; ++i) { const float v = std::isfinite (d[i]) ? std::clamp (d[i], -4.0f, 4.0f) : 0.0f, w = pg.a[(size_t) (o + i)] - v; dif += w * w; en += v * v + pg.a[(size_t) (o + i)] * pg.a[(size_t) (o + i)]; }
            bool fresh = false; for (int b = o / kBlock; b <= (o + m - 1) / kBlock; ++b) if (! pg.have[(size_t) b]) { fresh = true; if (o <= b * kBlock + kBlock / 2 && o + m >= std::min<int64_t> (P, b * kBlock + kBlock / 2)) pg.have[(size_t) b] = 1; }
            if (fresh || dif > en * 0.0004f) { for (int i = 0; i < m; ++i) pg.a[(size_t) (o + i)] = std::isfinite (d[i]) ? std::clamp (d[i], -4.0f, 4.0f) : 0.0f; mark ((double) pos / sr, (double) (pos + m) / sr); changed = true; } pos += m; d += m; n -= m;
        }
        return changed;
    }
    float sample (int64_t i) const { if (i < 0) return 0; const int64_t P = pageSize(); if (i / P != ck) { ck = i / P; auto it = pages.find (ck); cp = it == pages.end() ? nullptr : it->second.a.data(); } return cp ? cp[i % P] : 0.0f; }
    bool hasAudio (double a, double b) const { const int64_t P = pageSize(); for (int64_t i = (int64_t) (a * sr); i < (int64_t) (b * sr); i += kBlock) { auto it = pages.find (i / P); if (i < 0 || it == pages.end() || ! it->second.have[(size_t) ((i % P) / kBlock)]) return false; } return true; }
    bool dirty() const { return dirtyA < dirtyB; }
    double dirtyLength() const { return std::max (0.0, dirtyB - dirtyA); }

    //==== analisis =============================================================
    // hasta: no analiza mas alla de este segundo (lo ultimo que llego puede estar a medias)
    bool analyse (double upTo = 1e12)
    {
        if (! dirty()) return false; const double a = std::max (0.0, dirtyA - 0.45), b = std::min (dirtyB + 0.05, upTo), from = dirtyA - 0.05; const bool all = b >= dirtyB + 0.049; if (! all && b <= dirtyA + 0.35) return false; if (all) dirtyA = dirtyB = 0; else dirtyA = b - 0.30;      // cada pedazo se encima con el anterior: da lo mismo analizar al vuelo que todo junto
        int64_t fa = (int64_t) (a / kHop), fb = (int64_t) (b / kHop) + 1; if ((int64_t) frames.size() < fb + 2) frames.resize ((size_t) (fb + 400)); for (auto& n : notes) if (n.edited() && n.print.empty() && n.b > fa - 4 && n.a < fb + 4) for (int64_t i = n.a; i < n.b; ++i) n.print.push_back (pitch (i)); track (fa, fb, (int64_t) (from / kHop)); notes_ (std::max (fa, (int64_t) (from / kHop)), fb); if (! dirty()) findLost(); ++version; ++data; return true;
    }
    bool analyseSome (double upTo, double most) { const double end = std::min (upTo, dirtyA + most); return analyse (end); }                    // de a pedazos, para no detener la ventana
    int64_t length() const { int64_t n = (int64_t) frames.size(); while (n > 0 && ! frames[(size_t) n - 1].known) --n; return n; }
    float pitch (int64_t f) const { return f >= 0 && f < (int64_t) frames.size() ? frames[(size_t) f].midi : 0.0f; }
    std::vector<Frame> frames; std::vector<Note> notes, lost; int nextId = 1; uint64_t version = 1, data = 1;

    //==== correcciones =========================================================
    struct Shape { std::vector<float> slow, fast; };                                // la nota partida en lo lento (deriva) y lo rapido (vibrato), respecto a su centro
    Shape shape (const Note& n) const
    {
        Shape s; const int N = (int) n.size(); s.slow.assign ((size_t) N, 0.0f); s.fast = s.slow; std::vector<float> p ((size_t) N, 0.0f); float last = n.centre; int f0 = -1; for (int i = 0; i < N; ++i) { const float m = pitch (n.a + i); if (m > 0) { if (f0 < 0) { f0 = i; for (int k = 0; k < i; ++k) p[(size_t) k] = m; } last = m; } p[(size_t) i] = last; }
        const float sg = std::min (0.075f, 0.30f * (float) (N * kHop)) / (float) kHop; const int R = std::max (1, (int) (sg * 2.6f)); for (int i = 0; i < N; ++i)
        {   // recta local con pesos: no aplasta las orillas como un promedio
            double w0 = 0, w1 = 0, w2 = 0, y0 = 0, y1 = 0; for (int k = std::max (0, i - R); k <= std::min (N - 1, i + R); ++k) { const double t = (k - i) / sg, w = std::exp (-0.5 * t * t); w0 += w; w1 += w * t; w2 += w * t * t; y0 += w * p[(size_t) k]; y1 += w * t * p[(size_t) k]; } const double den = w0 * w2 - w1 * w1; const float v = (float) (den > 1e-6 ? (w2 * y0 - w1 * y1) / den : y0 / w0); s.slow[(size_t) i] = v - n.centre; s.fast[(size_t) i] = p[(size_t) i] - v;
        }
        return s;
    }
    static float target (const Note& n, const Shape& s, int i) { if (! n.line.empty() && std::isfinite (n.line[(size_t) std::min<size_t> ((size_t) i, n.line.size() - 1)])) return n.now() + n.line[(size_t) std::min<size_t> ((size_t) i, n.line.size() - 1)]; return n.now() + s.slow[(size_t) i] * (1 - n.deriva) + s.fast[(size_t) i] * n.vibrato; }
    std::shared_ptr<Plan> plan() const
    {
        auto p = std::make_shared<Plan>(); const int64_t N = notes.empty() ? 0 : notes.back().b + 60; bool any = false; for (auto& n : notes) any = any || n.edited(); if (! any) return p; p->any = true; p->cells.assign ((size_t) N, {}); auto& c = p->cells; std::vector<float> sh ((size_t) N, 0.0f); std::vector<uint8_t> in ((size_t) N, 0);
        for (auto& n : notes) { if (! n.edited()) { for (int64_t i = n.a; i < n.b; ++i) in[(size_t) i] = 1; continue; } const auto s = shape (n); const float g = std::pow (10.0f, n.gain / 20); for (int64_t i = n.a; i < n.b; ++i) { auto& q = c[(size_t) i]; const int k = (int) (i - n.a); const float from = n.centre + s.slow[(size_t) k] + s.fast[(size_t) k]; sh[(size_t) i] = target (n, s, k) - from; q.formant = n.formant; q.gain = g; q.lock = n.lock; q.edited = 1; in[(size_t) i] = 1; } }
        // fuera de las notas la correccion de la mas cercana se sigue de largo un momento, para no brincar en la orilla
        for (size_t k = 0; k <= notes.size(); ++k) { const int64_t a = k == 0 ? 0 : notes[k - 1].b, b = k == notes.size() ? N : notes[k].a; if (b <= a) continue; const float l = k == 0 ? 0 : sh[(size_t) a - 1], r = k == notes.size() ? 0 : sh[(size_t) b]; for (int64_t i = a; i < b; ++i) { const int64_t dl = k == 0 ? 9999 : i - a, dr = k == notes.size() ? 9999 : b - 1 - i; sh[(size_t) i] = dl <= dr ? (dl < 24 ? l : 0) : (dr < 24 ? r : 0); auto& q = c[(size_t) i]; if (std::min (dl, dr) < 6) { const Note& o = dl <= dr ? notes[k - 1] : notes[k]; q.formant = o.formant; q.gain = std::pow (10.0f, o.gain / 20); } } }
        // de una nota a la siguiente se pasa con una curva suave del largo que pide Transicion
        std::vector<float> out = sh; for (size_t k = 0; k + 1 < notes.size(); ++k) { const auto &A = notes[k], &B = notes[k + 1]; if (B.a - A.b > 12 || (! A.edited() && ! B.edited())) continue; const int64_t mid = (A.b + B.a) / 2; const int h = std::min ((int) std::lround (std::max (0.004f, 0.5f * std::max (A.edited() ? A.trans : 0, B.edited() ? B.trans : 0)) / kHop), (int) std::min (A.size(), B.size()) / 2); if (h < 1) continue; const float l = sh[(size_t) std::max (A.a, A.b - 1)], r = sh[(size_t) B.a]; for (int64_t i = mid - h; i < mid + h; ++i) { if (i < 0 || i >= N) continue; const float u = ((float) (i - (mid - h)) + 0.5f) / (float) (2 * h), w = u * u * (3 - 2 * u); const float own = sh[(size_t) i], L = i < A.b ? own : l, R2 = i >= B.a ? own : r; out[(size_t) i] = L * (1 - w) + R2 * w; } }
        for (int pass = 0; pass < 2; ++pass) { float g1 = c[0].gain, f1 = c[0].formant; for (size_t i = 1; i + 1 < c.size(); ++i) { const float g0 = c[i].gain, f0 = c[i].formant; c[i].gain = 0.25f * g1 + 0.5f * g0 + 0.25f * c[i + 1].gain; c[i].formant = 0.25f * f1 + 0.5f * f0 + 0.25f * c[i + 1].formant; g1 = g0; f1 = f0; } }
        for (size_t i = 0; i < c.size(); ++i) c[i].shift = out[i]; return p;
    }
    // la nota de la escala que le toca, con el centro que se canto; notes: 12 bits
    static float snap (float p, uint32_t mask) { float best = std::round (p), d = 99; for (int n = (int) std::floor (p) - 7; n <= (int) std::ceil (p) + 7; ++n) if ((mask >> (((n % 12) + 12) % 12)) & 1u) if (std::abs ((float) n - p) < d) { d = std::abs ((float) n - p); best = (float) n; } return best; }
    void tuneAll (uint32_t mask, float centro, float deriva, const std::function<bool (const Note&)>& which) { for (auto& n : notes) if (which (n)) { n.dest = snap (n.centre, mask); n.centro = centro; n.deriva = deriva; } ++version; }
    Note* find (int id) { for (auto& n : notes) if (n.id == id) return &n; return nullptr; }
    int cut (int id, int64_t f) { auto* n = find (id); if (n == nullptr || f - n->a < 6 || n->b - f < 6) return 0; Note r = *n; r.id = nextId++; r.a = f; if (! n->line.empty()) { r.line.assign (n->line.begin() + (f - n->a), n->line.end()); n->line.resize ((size_t) (f - n->a)); } n->b = f; const float mv = n->dest - n->home(); for (auto* q : { n, &r }) { q->centre = middle (q->a, q->b, q->centre); q->dest = q->home() + mv; } const int id2 = r.id; notes.insert (notes.begin() + (n - notes.data()) + 1, r); ++version; return id2; }
    bool join (int id) { for (size_t i = 0; i + 1 < notes.size(); ++i) if (notes[i].id == id) { auto &A = notes[i], &B = notes[i + 1]; if (B.a - A.b > 40) return false; const float mv = A.dest - A.home(); A.line.clear(); A.b = B.b; A.centre = middle (A.a, A.b, A.centre); A.dest = A.home() + mv; notes.erase (notes.begin() + (long) i + 1); ++version; return true; } return false; }
    float middle (int64_t a, int64_t b, float def) const                           // el centro que se oye: mediana con mas peso a la mitad y a lo fuerte
    {
        std::vector<std::pair<float, float>> v; float tot = 0; const float L = (float) std::max<int64_t> (1, b - a); for (int64_t i = a; i < b; ++i) { const float m = pitch (i); if (m <= 0) continue; const float u = ((float) (i - a) + 0.5f) / L, w = (0.15f + std::min (1.0f, 5 * std::min (u, 1 - u))) * (0.2f + std::sqrt (frames[(size_t) i].rms)); v.push_back ({ m, w }); tot += w; } if (v.empty()) return def; std::sort (v.begin(), v.end()); float s = 0; double acc = 0, aw = 0; for (auto& q : v) { const float c = (s + q.second / 2) / tot; s += q.second; if (c > 0.3f && c < 0.7f) { acc += (double) q.first * q.second; aw += q.second; } } return aw > 0 ? (float) (acc / aw) : v[v.size() / 2].first;
    }
    // que tono es: compara lo cantado con los 24 posibles. Regresa 0..11 y si es menor
    static bool key (const std::array<float, 12>& h, int& root, bool& minor) { float tot = 0; for (float v : h) tot += v; if (tot < 0.4f) return false; static constexpr float M[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f }, m[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f }; float best = -9; for (int k = 0; k < 24; ++k) { const float* p = k < 12 ? M : m; float mp = 0, mh = tot / 12, ab = 0, a = 0, b = 0; for (int i = 0; i < 12; ++i) mp += p[i] / 12; for (int i = 0; i < 12; ++i) { const float x = p[i] - mp, y = h[(size_t) ((i + k) % 12)] - mh; ab += x * y; a += x * x; b += y * y; } const float c = ab / std::sqrt (a * b + 1e-9f); if (c > best) { best = c; root = k % 12; minor = k >= 12; } } return true; }
    std::array<float, 12> histogram() const { std::array<float, 12> h {}; for (auto& n : notes) h[(size_t) (((int) n.home() % 12 + 12) % 12)] += (float) (n.size() * kHop); return h; }
    double pageSeconds() const { return 1.0; }

private:
    static constexpr int kBlock = 256; struct Page { std::vector<float> a; std::vector<uint8_t> have; }; std::map<int64_t, Page> pages; double sr = 48000, dirtyA = 0, dirtyB = 0; mutable int64_t ck = -1; mutable const float* cp = nullptr; int64_t pageSize() const { return (int64_t) sr; }
    void mark (double a, double b) { ck = -1; if (dirtyA >= dirtyB) { dirtyA = a; dirtyB = b; } else { dirtyA = std::min (dirtyA, a); dirtyB = std::max (dirtyB, b); } }

    // tono cada 5 ms: varios candidatos por cuadro y el camino completo mas creible entre todos
    void track (int64_t fa, int64_t fb, int64_t keep)
    {
        ck = -1; const int D = std::max (1, (int) std::lround (sr / 12000)); const double fs = sr / D; const int hi = (int) (fs / 58), lo = std::max (4, (int) (fs / 1150)), W = (int) (fs * 0.024), pad = hi + W + 40; const int64_t d0 = (int64_t) ((double) fa * kHop * fs) - pad, d1 = (int64_t) ((double) fb * kHop * fs) + pad; const int nd = (int) (d1 - d0); if (nd <= 0) return;
        std::vector<float> h; { const int H = 6 * D; double s = 0; for (int i = -H; i <= H; ++i) { const double fc = 1500 / sr, x = 2 * 3.14159265358979 * fc * i, w = 0.54 + 0.46 * std::cos (3.14159265358979 * i / (H + 1)); h.push_back ((float) ((i == 0 ? 2 * fc : std::sin (x) / (3.14159265358979 * i)) * w)); s += h.back(); } for (auto& v : h) v = (float) (v / s); }
        std::vector<float> d ((size_t) nd); const int H = (int) h.size() / 2; for (int i = 0; i < nd; ++i) { const int64_t c = (d0 + i) * D; float y = 0; for (int k = -H; k <= H; ++k) y += h[(size_t) (k + H)] * sample (c + k); d[(size_t) i] = y; }
        { float y = 0, x1 = 0; const float r = (float) std::exp (-2 * 3.14159265 * 45 / fs); for (auto& v : d) { const float x = v; y = r * (y + x - x1); x1 = x; v = y; } } std::vector<double> cum ((size_t) nd + 1, 0.0); for (int i = 0; i < nd; ++i) cum[(size_t) i + 1] = cum[(size_t) i] + (double) d[(size_t) i] * d[(size_t) i];
        struct Cand { float midi, cost; }; constexpr int K = 6; const int n = (int) (fb - fa); std::vector<std::array<Cand, K + 1>> cs ((size_t) n); std::vector<std::array<int8_t, K + 1>> from ((size_t) n); std::vector<int> count ((size_t) n, 0); std::vector<float> rm ((size_t) n), r ((size_t) hi + 2);
        for (int f = 0; f < n; ++f)
        {
            const int c = (int) std::lround ((double) (fa + f) * kHop * fs - (double) d0); { const int a = c - W / 2, b = c + W / 2; rm[(size_t) f] = (float) std::sqrt (std::max (0.0, cum[(size_t) b] - cum[(size_t) a]) / W); } auto& cc = cs[(size_t) f]; int k = 0; if (rm[(size_t) f] > 0.0008f)
            {
                float best = 0; for (int t = lo - 1; t <= hi + 1; ++t) { const int o = c - (W + t) / 2; float ab = 0; const float *a = d.data() + o, *b = a + t; for (int i = 0; i < W; ++i) ab += a[i] * b[i]; const double e = cum[(size_t) (o + W)] - cum[(size_t) o] + cum[(size_t) (o + t + W)] - cum[(size_t) (o + t)]; r[(size_t) t] = (float) (2 * ab / (e + 1e-9)); }
                std::array<Cand, 40> all; int m = 0; bool dip = false; for (int t = lo; t <= hi && m < 40; ++t) { dip = dip || r[(size_t) t] < 0.3f; const float a = r[(size_t) t - 1], b = r[(size_t) t], g = r[(size_t) t + 1]; if (dip && b > 0.25f && b > a && b >= g) { const float den = a - 2 * b + g, off = den < -1e-9f ? 0.5f * (a - g) / den : 0, v = std::min (1.0f, b - 0.25f * (a - g) * off); all[(size_t) m++] = { (float) (69 + 12 * std::log2 (fs / (t + off) / 440)), v }; best = std::max (best, v); } }
                std::sort (all.begin(), all.begin() + m, [] (const Cand& a, const Cand& b) { return a.cost + 0.0022f * a.midi > b.cost + 0.0022f * b.midi; }); for (int i = 0; i < m && k < K; ++i) if (all[(size_t) i].cost > best - 0.35f) cc[(size_t) k++] = { all[(size_t) i].midi, (1 - all[(size_t) i].cost) + 0.0030f * (90 - all[(size_t) i].midi) };
                if (k > 0) { const int64_t mid = (int64_t) ((double) (fa + f) * kHop * sr); const int hh = (int) (sr * 0.007), st = std::max (1, (int) std::lround (sr / 44100)); float e = 1e-9f, q = 0; for (int64_t i = mid - hh; i < mid + hh; i += st) { const float a = sample (i), b = sample (i - st); e += a * a; q += (a - b) * (a - b); } if (q / e > 0.32f) k = 0; }
            }
            cc[(size_t) k] = { 0, k == 0 ? 0.0f : 0.46f }; count[(size_t) f] = k;
        }
        std::array<float, K + 1> acc {}; for (int i = 0; i <= count[0]; ++i) acc[(size_t) i] = cs[0][(size_t) i].cost;
        for (int f = 1; f < n; ++f) { std::array<float, K + 1> na {}; for (int i = 0; i <= count[(size_t) f]; ++i) { float b = 1e9f; int bi = 0; for (int j = 0; j <= count[(size_t) f - 1]; ++j) { const bool u = i == count[(size_t) f], v = j == count[(size_t) f - 1]; const float df = std::abs (cs[(size_t) f][(size_t) i].midi - cs[(size_t) f - 1][(size_t) j].midi), t = u && v ? 0 : u != v ? 0.42f : std::min (1.4f, 0.012f * df + (df > 1.2f ? 0.16f * (df - 1.2f) : 0)); if (acc[(size_t) j] + t < b) { b = acc[(size_t) j] + t; bi = j; } } na[(size_t) i] = b + cs[(size_t) f][(size_t) i].cost; from[(size_t) f][(size_t) i] = (int8_t) bi; } acc = na; }
        const std::vector<Frame> old (frames.begin() + (long) fa, frames.begin() + (long) fb); int s = 0; for (int i = 1; i <= count[(size_t) n - 1]; ++i) if (acc[(size_t) i] < acc[(size_t) s]) s = i; for (int f = n - 1; f >= 0; --f) { auto& q = frames[(size_t) (fa + f)]; q.midi = cs[(size_t) f][(size_t) s].midi; q.rms = rm[(size_t) f]; q.known = true; s = from[(size_t) f][(size_t) s]; }
        for (int f = 0; f < n && fa + f < keep; ++f) if (old[(size_t) f].known) frames[(size_t) (fa + f)] = old[(size_t) f];
        std::vector<float> m2 ((size_t) n); for (int f = 0; f < n; ++f) { const float m = frames[(size_t) (fa + f)].midi; float y = m; if (m > 0 && f > 0 && f + 1 < n) { const float a = frames[(size_t) (fa + f - 1)].midi, b = frames[(size_t) (fa + f + 1)].midi; if (a > 0 && b > 0) y = std::max (std::min (a, m), std::min (std::max (a, m), b)); } m2[(size_t) f] = y; } for (int f = 0; f < n; ++f) frames[(size_t) (fa + f)].midi = m2[(size_t) f];
        for (int f = 0; f < n;) { int g = f; while (g < n && (frames[(size_t) (fa + g)].midi > 0) == (frames[(size_t) (fa + f)].midi > 0)) ++g; if (frames[(size_t) (fa + f)].midi > 0 && g - f < 5 && f > 0 && g < n) for (int i = f; i < g; ++i) frames[(size_t) (fa + i)].midi = 0; f = g; }
    }

    // parte la voz en notas dentro de [fa, fb), abierto hasta el silencio mas cercano
    void notes_ (int64_t fa, int64_t fb)
    {
        const int64_t N = (int64_t) frames.size(); auto on = [&] (int64_t i) { return i >= 0 && i < N && frames[(size_t) i].midi > 0; }; while (fa > 0 && on (fa - 1)) --fa; while (fb < N && on (fb)) ++fb; std::vector<Note> fresh; float top = 0; for (int64_t i = std::max<int64_t> (0, fa - 400); i < std::min (N, fb + 400); ++i) top = std::max (top, frames[(size_t) i].rms);
        for (int64_t i = fa; i < fb;) { if (! on (i)) { ++i; continue; } int64_t j = i; float loud = 0; while (on (j)) { loud = std::max (loud, frames[(size_t) j].rms); ++j; } if (j - i >= 8 && loud > 0.03f * top) split (i, j, fresh); i = j; }
        // lo corregido no se pierde: si ahi se sigue cantando lo mismo, la nota se queda; si el audio se movio, la nota se va con el
        std::vector<Note> keep; for (auto& o : notes) { if (o.b <= fa || o.a >= fb) { keep.push_back (o); continue; } if (! o.edited()) continue; }
        std::vector<Note> edited; for (auto& o : notes) if (o.b > fa && o.a < fb && o.edited()) edited.push_back (o);
        for (auto& o : edited)
        {
            Note* best = nullptr; float score = 0.45f; for (auto& n : fresh) { const float over = (float) std::max<int64_t> (0, std::min (o.b, n.b) - std::max (o.a, n.a)), u = over / (float) std::max (o.size(), n.size()); if (std::abs (n.centre - o.centre) < 0.4f && u > score) { score = u; best = &n; } }
            if (best) { adopt (*best, o); continue; }
            if (std::none_of (lost.begin(), lost.end(), [&o] (const Note& q) { return q.id == o.id; })) { lost.push_back (o); if (lost.size() > 400) lost.erase (lost.begin()); }
        }
        for (auto& n : fresh) if (! n.edited()) for (auto& o : notes) if (! o.edited() && std::abs (n.a - o.a) < 6 && std::abs (n.b - o.b) < 6) { n.id = o.id; break; }
        for (auto& n : fresh) keep.push_back (std::move (n)); std::sort (keep.begin(), keep.end(), [] (const Note& a, const Note& b) { return a.a < b.a; }); notes = std::move (keep);
    }
    // si moviste el audio, cada correccion busca su nota por la huella de su tono y se va con ella
    void findLost()
    {
        for (size_t k = 0; k < lost.size();) { const Note& o = lost[k]; Note* best = nullptr; int64_t bd = std::numeric_limits<int64_t>::max(); const int L = (int) o.print.size(); for (auto& n : notes) { if (n.edited() || std::abs (n.centre - o.centre) > 0.25f || std::abs ((int) n.size() - L) > 6 + L / 12) continue; float e = 9; for (int lag = -6; lag <= 6; ++lag) { float d = 0; int c = 0; for (int i = 4; i + 4 < L; ++i) { const float p = pitch (n.a + i + lag), q = o.print[(size_t) i]; if (p > 0 && q > 0) { d += std::min (1.0f, std::abs (p - q)); ++c; } } if (c > L / 2 && c > 5) e = std::min (e, d / (float) c); } if (e < 0.07f && std::abs (n.a - o.a) < bd) { bd = std::abs (n.a - o.a); best = &n; } } if (best) { adopt (*best, o); lost.erase (lost.begin() + (long) k); } else ++k; }
    }
    static void adopt (Note& n, const Note& o) { n.print.clear(); const float mv = o.dest - o.home(); n.id = o.id; n.dest = n.home() + mv; n.centro = o.centro; n.deriva = o.deriva; n.vibrato = o.vibrato; n.trans = o.trans; n.formant = o.formant; n.gain = o.gain; n.lock = o.lock; n.line = o.line; if (! n.line.empty()) { n.line.resize ((size_t) n.size(), std::numeric_limits<float>::quiet_NaN()); } }
    void split (int64_t a, int64_t b, std::vector<Note>& out)
    {
        const int n = (int) (b - a); std::vector<float> p ((size_t) n), l ((size_t) n); float lo = 999, hi = 0; for (int i = 0; i < n; ++i) { p[(size_t) i] = frames[(size_t) (a + i)].midi; lo = std::min (lo, p[(size_t) i]); hi = std::max (hi, p[(size_t) i]); l[(size_t) i] = 20 * std::log10 (frames[(size_t) (a + i)].rms + 1e-5f); }
        std::vector<float> dip ((size_t) n, 0.0f); for (int i = 0; i < n; ++i) { float x = -200, y = -200; for (int k = 3; k <= 16; ++k) { if (i - k >= 0) x = std::max (x, l[(size_t) (i - k)]); if (i + k < n) y = std::max (y, l[(size_t) (i + k)]); } dip[(size_t) i] = std::clamp ((std::min (x, y) - l[(size_t) i] - 4) / 8, 0.0f, 1.0f); }             // un hueco de volumen marca silaba nueva
        // cada nota es un escalon; cambiar de escalon cuesta, para que un vibrato no se vuelva muchas notas
        constexpr float st = 0.25f; const int S = (int) ((hi - lo) / st) + 1; std::vector<float> acc ((size_t) S), na ((size_t) S); std::vector<int16_t> from ((size_t) (n * S)); for (int s = 0; s < S; ++s) acc[(size_t) s] = 0; for (int i = 0; i < n; ++i)
        {
            float bv = 1e9f; int bs = 0; for (int s = 0; s < S; ++s) if (acc[(size_t) s] < bv) { bv = acc[(size_t) s]; bs = s; } const float change = 7.0f - 3.5f * dip[(size_t) i]; for (int s = 0; s < S; ++s) { const float stay = acc[(size_t) s], mv = bv + change + (std::abs (bs - s) * st < 0.6f ? 4.0f : 0.0f), d = std::abs (p[(size_t) i] - (lo + (float) s * st)), e = std::min (2.2f, 0.55f * std::max (0.0f, d - 0.12f) * std::max (0.0f, d - 0.12f) / 0.36f); from[(size_t) (i * S + s)] = (int16_t) (stay <= mv ? s : bs); na[(size_t) s] = std::min (stay, mv) + e; } acc.swap (na);
        }
        int s = (int) (std::min_element (acc.begin(), acc.end()) - acc.begin()); std::vector<int> path ((size_t) n); for (int i = n - 1; i >= 0; --i) { path[(size_t) i] = s; s = from[(size_t) (i * S + s)]; }
        std::vector<int> cuts { 0 }; for (int i = 1; i < n; ++i) if (path[(size_t) i] != path[(size_t) i - 1]) cuts.push_back (i); cuts.push_back (n);
        for (size_t k = 1; k + 1 < cuts.size(); ++k) { int& c = cuts[k]; const float A = lo + (float) path[(size_t) c - 1] * st, B = lo + (float) path[(size_t) c] * st, h = 0.5f * (A + B); int best = c; float bd = 99; for (int i = std::max (cuts[k - 1] + 3, c - 12); i < std::min (cuts[k + 1] - 3, c + 12); ++i) if (std::abs (p[(size_t) i] - h) + 0.02f * (float) std::abs (i - c) < bd) { bd = std::abs (p[(size_t) i] - h) + 0.02f * (float) std::abs (i - c); best = i; } c = best; }
        std::vector<int> more; for (size_t k = 0; k + 1 < cuts.size(); ++k) { int c0 = cuts[k]; for (int i = c0 + 14; i < cuts[k + 1] - 14; ++i) if (dip[(size_t) i] > 0.45f && l[(size_t) i] <= *std::min_element (l.begin() + std::max (c0, i - 14), l.begin() + std::min (cuts[k + 1], i + 15))) { more.push_back (i); i += 14; } } cuts.insert (cuts.end(), more.begin(), more.end()); std::sort (cuts.begin(), cuts.end());
        for (bool again = true; again && cuts.size() > 2;) { again = false; for (size_t k = 0; k + 1 < cuts.size(); ++k) if (cuts[k + 1] - cuts[k] < 11) { const float me = middle (a + cuts[k], a + cuts[k + 1], 0); size_t kill; if (k == 0) kill = 1; else if (k + 2 == cuts.size()) kill = k; else kill = std::abs (middle (a + cuts[k - 1], a + cuts[k], 0) - me) < std::abs (middle (a + cuts[k + 1], a + cuts[k + 2], 0) - me) ? k : k + 1; cuts.erase (cuts.begin() + (long) kill); again = true; break; } }
        // una entrada o salida resbalada es parte de su nota, no una nota aparte
        for (bool again = true; again && cuts.size() > 2;) { again = false; for (size_t k = 0; k + 1 < cuts.size(); ++k) { const int c0 = cuts[k], c1 = cuts[k + 1], L = c1 - c0; if (L >= 26) continue; float run = 0; for (int i = c0 + 1; i < c1; ++i) run += p[(size_t) i] - p[(size_t) i - 1]; if (std::abs (run) / (float) L < 0.045f) continue; const int lp = k > 0 ? c0 - cuts[k - 1] : 0, rp = k + 2 < cuts.size() ? cuts[k + 2] - c1 : 0; if (std::max (lp, rp) < 14) continue; cuts.erase (cuts.begin() + (long) (rp * 1.6f >= (float) lp ? k + 1 : k)); again = true; break; } }
        for (size_t k = 0; k + 1 < cuts.size(); ++k) { Note q; q.id = nextId++; q.a = a + cuts[k]; q.b = a + cuts[k + 1]; q.centre = middle (q.a, q.b, p[(size_t) cuts[k]]); q.dest = q.home(); out.push_back (q); }
    }
};
} // namespace tonal
