#include "Analisis.h"
#include "Modelo.h"
#include "Fft.h"
using juce::String; using juce::StringArray;
namespace galaxia
{
Pista mitad (const Pista& x)
{
    static const std::vector<float> h = [] { std::vector<float> v (32); double s = 0; for (int i = 0; i < 32; ++i) { const double t = i - 15.5, a = kPi * t * 0.46, u = (i + 0.5) / 32; v[(size_t) i] = (float) (std::sin (a) / a * (0.5 - 0.5 * std::cos (2 * kPi * u))); s += v[(size_t) i]; } for (auto& q : v) q /= (float) s; return v; }();
    const int n = (int) x.size(), m = n / 2; Pista y ((size_t) m);
    for (int i = 0; i < m; ++i) { float s = 0; const int a = 2 * i - 15; if (a >= 0 && a + 32 <= n) { const float* q = x.data() + a; for (int k = 0; k < 32; ++k) s += h[(size_t) k] * q[k]; } else for (int k = 0; k < 32; ++k) if (const int j = a + k; j >= 0 && j < n) s += h[(size_t) k] * x[(size_t) j]; y[(size_t) i] = s; }
    return y;
}

//==== escuchar =================================================================
Oido escucha (Pista x, double sr, double durReal)
{
    Oido o; o.dur = durReal; float pk = 0; for (auto v : x) pk = std::max (pk, std::abs (v));
    { uint64_t h = 1469598103934665603ull; auto mete = [&h] (uint64_t v) { h = (h ^ v) * 1099511628211ull; }; mete ((uint64_t) std::llround (durReal * 1000)); if (pk > 1e-5f) for (size_t i = 0; i < x.size(); i += 7) mete ((uint64_t) (int64_t) std::lround (x[i] / pk * 200)); o.huella = h; }   // iguales aunque cambie el volumen
    for (int i = 0; i < kPicos; ++i) { float m = 0; for (size_t j = x.size() * (size_t) i / kPicos; j < x.size() * (size_t) (i + 1) / kPicos; ++j) m = std::max (m, std::abs (x[j])); o.picos[(size_t) i] = (uint8_t) std::lround (255 * (pk > 0 ? m / pk : 0)); }
    while (sr > 33000) { x = mitad (x); sr /= 2; }
    if (pk < 1e-5f || x.size() < 64) return o; for (auto& v : x) v /= pk;
    { size_t a = 0; while (a < x.size() && std::abs (x[a]) < 0.01f) ++a; if (a > 40) x.erase (x.begin(), x.begin() + (long) (a - 40)); }          // sin el silencio de antes
    const int n = (int) x.size(); constexpr int N = 1024, H = 256; auto& v = o.r.v;
    // el contorno, cada 5 ms
    const int he = std::max (1, (int) (sr * 0.005)); std::vector<float> e; float mx = 0; int im = 0; for (int i = 0; i < n; i += he) { double t = 0; int c = 0; for (int k = i; k < std::min (n, i + he); ++k, ++c) t += x[(size_t) k] * x[(size_t) k]; e.push_back ((float) std::sqrt (t / c)); if (e.back() > mx) { mx = e.back(); im = (int) e.size() - 1; } }
    double st = 0, s1 = 0; int vivo = 0; for (size_t i = 0; i < e.size(); ++i) { st += e[i] * e[i]; s1 += e[i] * e[i] * (double) i; if (e[i] > mx * 0.1f) ++vivo; } const double cen = s1 / (st + 1e-12); { double t = 0, m = 0; const size_t a = e.size() * 88 / 100; for (size_t i = a; i < e.size(); ++i) { t += e[i]; ++m; } o.cola = (float) (m > 0 ? t / m / mx : 0); }
    // el espectro
    Fft f (10); const double bin = sr / N; static const double lim[11] = { 0, 60, 120, 250, 500, 1000, 2000, 4000, 6000, 8000, 11000 }; double banda[10] = {}, primera[10] = {}; std::vector<float> ven (N); for (int i = 0; i < N; ++i) ven[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * i / N));
    constexpr int kMel = 24; std::vector<std::array<float, kMel>> mel; std::array<double, kMel + 2> cm; { auto a = [] (double q) { return 2595 * std::log10 (1 + q / 700); }; auto b = [] (double q) { return 700 * (std::pow (10, q / 2595) - 1); }; const double lo = a (40), hi = a (10500); for (int i = 0; i < kMel + 2; ++i) cm[(size_t) i] = b (lo + (hi - lo) * i / (kMel + 1)) / bin; }
    double sc = 0, sc2 = 0, sf = 0, sw = 0, cz = 0, wz = 0, flu = 0; std::vector<float> antes (N / 2), ahora (N / 2); std::vector<float> nov; const int cuadros = std::max (1, (n - N / 2) / H + 1);
    std::vector<double> fuerza;
    for (int q = 0; q < cuadros; ++q)
    {
        const int a = q * H - (q == 0 ? 0 : 0); for (int i = 0; i < N; ++i) { f.re[(size_t) i] = a + i < n ? x[(size_t) (a + i)] * (q == 0 && i < N / 2 ? 1.0f : ven[(size_t) i]) : 0.0f; f.im[(size_t) i] = 0; } f.va();
        double E = 0, c = 0, lg = 0, d = 0; for (int k = 1; k < N / 2; ++k) { const double p = f.re[(size_t) k] * f.re[(size_t) k] + f.im[(size_t) k] * f.im[(size_t) k] + 1e-9; E += p; c += p * k; lg += std::log (p); ahora[(size_t) k] = (float) std::log1p (std::sqrt (p) * 2); if (k * bin > 30) d += std::max (0.0f, ahora[(size_t) k] - antes[(size_t) k]); }
        std::swap (antes, ahora); nov.push_back ((float) (q == 0 ? 0 : d / (N / 2))); c = c / E * bin; const double fl = std::exp (lg / (N / 2 - 1)) / (E / (N / 2 - 1)), w = std::sqrt (E); fuerza.push_back (w); sw += w; sc += w * std::log2 (c + 20); sc2 += w * std::log2 (c + 20) * std::log2 (c + 20); sf += w * fl; if (q < 4) { cz += w * std::log2 (c + 20); wz += w; } if (q) flu += d / (N / 2);
        for (int b = 0; b < 10; ++b) { double t = 0; for (int k = std::max (1, (int) std::ceil (lim[b] / bin)); k < std::min (N / 2, (int) std::ceil (lim[b + 1] / bin)); ++k) t += f.re[(size_t) k] * f.re[(size_t) k] + f.im[(size_t) k] * f.im[(size_t) k]; banda[b] += t; if (q < 5) primera[b] += t; }
        if (E > 1e-3) { std::array<float, kMel> m; for (int b = 0; b < kMel; ++b) { const double l = cm[(size_t) b], c0 = cm[(size_t) b + 1], r = cm[(size_t) b + 2]; double t = 0; for (int k = std::max (1, (int) l); k <= std::min (N / 2 - 1, (int) r + 1); ++k) { const double g = k < c0 ? (k - l) / (c0 - l) : (r - k) / (r - c0); if (g > 0) t += g * (f.re[(size_t) k] * f.re[(size_t) k] + f.im[(size_t) k] * f.im[(size_t) k]); } m[(size_t) b] = (float) std::log (t + 1e-4); } mel.push_back (m); }
    }
    // los ataques
    { std::vector<float> l (nov); const int w = 24; int ult = -100; float top = 0; for (auto q : nov) top = std::max (top, q); for (int i = 0; i < (int) nov.size(); ++i) { double t = 0; int c = 0; for (int k = std::max (0, i - w); k < std::min ((int) nov.size(), i + w); ++k, ++c) t += nov[(size_t) k]; l[(size_t) i] = std::max (0.0f, nov[(size_t) i] - (float) (t / c) * 1.15f); } l[0] = std::max (l[0], top * 0.8f); o.golpes = l; o.paso = H / sr;
      for (int i = 0; i < (int) l.size(); ++i) { bool m = l[(size_t) i] > top * 0.16f && l[(size_t) i] > 0.012f; for (int k = std::max (0, i - 4); m && k <= std::min ((int) l.size() - 1, i + 4); ++k) m = l[(size_t) k] <= l[(size_t) i]; if (m && i - ult > 5) { ++o.ataques; ult = i; } } o.ataques = std::max (1, o.ataques); }
    // la nota: que tan seguido se repite la onda
    { constexpr int M = 4096; Fft g (12); const int W = M / 2, tn = std::max (2, (int) (sr / 1400)), tx = std::min (W - 2, (int) (sr / 38)); struct C { double f, r, w; }; std::vector<C> l; const int salto = std::max (W / 2, (n - W) / 60); double ma = 0;
      for (int a = std::min (n / 8, (int) (sr * 0.02)); a < n - 200; a += salto)
      {
          double E = 0; for (int i = 0; i < M; ++i) { const float q = i < W && a + i < n ? x[(size_t) (a + i)] : 0; g.re[(size_t) i] = q; g.im[(size_t) i] = 0; E += q * q; } if (E < 1e-4) continue; std::vector<double> m2 ((size_t) W + 1); { std::vector<double> ac ((size_t) W + 1); for (int i = 0; i < W; ++i) ac[(size_t) i + 1] = ac[(size_t) i] + g.re[(size_t) i] * g.re[(size_t) i]; for (int t = 0; t < W; ++t) m2[(size_t) t] = ac[(size_t) (W - t)] + ac[(size_t) W] - ac[(size_t) t]; }
          g.va(); for (int i = 0; i < M; ++i) { g.re[(size_t) i] = g.re[(size_t) i] * g.re[(size_t) i] + g.im[(size_t) i] * g.im[(size_t) i]; g.im[(size_t) i] = 0; } g.va(); auto r = [&] (int t) { return 2 * g.re[(size_t) t] / M / (m2[(size_t) t] + 1e-9); };
          int t = 1; while (t < tx && r (t) > 0) ++t; double mejor = 0; for (int k = std::max (t, tn); k < tx; ++k) mejor = std::max (mejor, r (k)); if (mejor < 0.2) { l.push_back ({ 0, mejor, std::sqrt (E) }); continue; }
          for (int k = std::max (t, tn); k < tx; ++k) if (r (k) > mejor * 0.88 && r (k) >= r (k - 1) && r (k) >= r (k + 1)) { const double p = r (k - 1), q = r (k), u = r (k + 1), d = p - 2 * q + u; l.push_back ({ sr / (k + (std::abs (d) > 1e-9 ? 0.5 * (p - u) / d : 0)), q, std::sqrt (E) }); break; }
      }
      for (auto& c : l) ma = std::max (ma, c.w); double tw = 0, tr = 0, vz = 0; std::vector<std::pair<double, double>> p; for (auto& c : l) if (c.w > ma * 0.08) { tw += c.w; tr += c.w * c.r; if (c.f > 0 && c.r > 0.75) { vz += c.w; p.push_back ({ std::log2 (c.f), c.w }); } } std::sort (p.begin(), p.end()); double md = 0, ds = 0; if (! p.empty()) { double t = 0; for (auto& c : p) { t += c.second; if (t >= vz / 2) { md = c.first; break; } } for (auto& c : p) ds += c.second * std::min (2.0, std::abs (c.first - md)); ds /= vz; }
      o.claridad = tw > 0 ? tr / tw : 0; o.f0 = p.empty() ? 0 : std::exp2 (md); v[22] = (float) o.claridad; v[23] = (float) (p.empty() ? 5 : md); v[24] = (float) ds; v[25] = (float) (tw > 0 ? vz / tw : 0); }
    // las doce notas
    { constexpr int M = 8192; Fft g (13); std::array<double, 12> c {}; const int salto = std::max (M / 2, (n - M) / 40); for (int a = 0; a < std::max (1, n - M / 4); a += salto) { for (int i = 0; i < M; ++i) { g.re[(size_t) i] = a + i < n ? (float) (x[(size_t) (a + i)] * (0.5 - 0.5 * std::cos (2 * kPi * i / M))) : 0; g.im[(size_t) i] = 0; } g.va(); auto p = [&] (int k) { return std::sqrt (g.re[(size_t) k] * g.re[(size_t) k] + g.im[(size_t) k] * g.im[(size_t) k]); }; for (int k = std::max (3, (int) (55 * M / sr)); k < (int) (1800 * M / sr); ++k) { const float b = p (k), l = p (k - 1), r = p (k + 1); if (b > l && b >= r) { const double d = 0.5 * (l - r) / (l - 2 * b + r - 1e-12), fr = (k + d) * sr / M, nota = 12 * std::log2 (fr / 440) + 69, ce = nota - std::round (nota); c[(size_t) (((int) std::lround (nota) % 12 + 12) % 12)] += std::pow (b, 0.7) * std::exp (-ce * ce * 9); } } }
      double t = 0, m = 0; for (auto q : c) { t += q; m = std::max (m, q); } for (int i = 0; i < 12; ++i) o.croma[(size_t) i] = (float) (t > 0 ? c[(size_t) i] / t : 0); v[44] = (float) (t > 0 ? m / t : 0); }
    v[0] = (float) std::log2 (std::clamp (durReal, 0.02, 60.0)); v[1] = (float) std::log2 (0.005 * (im + 1)); v[2] = (float) (cen / std::max (1.0, (double) e.size())); v[3] = (float) std::log2 (0.005 * (vivo + 1)); v[4] = (float) std::min (20.0, o.ataques / std::max (0.15, durReal)); v[5] = (float) std::log2 (1.0 + o.ataques);
    double tb = 1e-12, tp = 1e-12; for (int b = 0; b < 10; ++b) { tb += banda[b]; tp += primera[b]; } for (int b = 0; b < 10; ++b) v[(size_t) (6 + b)] = (float) std::max (-6.0, std::log10 (banda[b] / tb + 1e-7));
    v[16] = (float) (sc / sw); v[17] = (float) std::sqrt (std::max (0.0, sc2 / sw - sc / sw * (sc / sw))); v[18] = (float) std::log10 (sf / sw + 1e-6); v[19] = (float) (cz / std::max (1e-9, wz)); { int z = 0; for (int i = 1; i < n; ++i) z += (x[(size_t) i] > 0) != (x[(size_t) i - 1] > 0); v[20] = (float) std::log2 (1 + z * sr / 1000.0 / n); } v[21] = (float) (flu / cuadros);
    if (! mel.empty()) for (int k = 1; k <= 12; ++k) { double s = 0, s2 = 0; for (auto& m : mel) { double t = 0; for (int b = 0; b < kMel; ++b) t += m[(size_t) b] * std::cos (kPi * k * (b + 0.5) / kMel); t /= kMel; s += t; s2 += t * t; } s /= (double) mel.size(); v[(size_t) (25 + k)] = (float) s; if (k <= 6) v[(size_t) (37 + k)] = (float) std::sqrt (std::max (0.0, s2 / (double) mel.size() - s * s)); }
    v[45] = o.cola; v[46] = (float) std::log10 ((primera[0] + primera[1] + primera[2]) / tp + 1e-5); v[47] = (float) std::log10 ((primera[7] + primera[8] + primera[9]) / tp + 1e-5);
    o.brillo = v[16]; for (auto& q : v) if (! std::isfinite (q)) q = 0; return o;
}

//==== decidir ===================================================================
int adivina (const Rasgos& r, float* conf)
{
    std::array<double, kInstr> t {}; for (int m = 0; m < modelo::kRedes; ++m) { std::array<double, modelo::kOcultas> h; for (int j = 0; j < modelo::kOcultas; ++j) { double s = modelo::b1[m][j]; for (int i = 0; i < kRasgos; ++i) s += modelo::w1[m][i][j] * std::clamp ((r.v[(size_t) i] - modelo::media[i]) / modelo::desv[i], -4.0f, 4.0f); h[(size_t) j] = std::max (0.0, s); } std::array<double, kInstr> z; double mx = -1e9, st = 0; for (int k = 0; k < kInstr; ++k) { double s = modelo::b2[m][k]; for (int j = 0; j < modelo::kOcultas; ++j) s += modelo::w2[m][j][k] * h[(size_t) j]; z[(size_t) k] = s; mx = std::max (mx, s); } for (auto& q : z) st += q = std::exp (q - mx); for (int k = 0; k < kInstr; ++k) t[(size_t) k] += z[(size_t) k] / st / modelo::kRedes; }
    const int k = (int) (std::max_element (t.begin(), t.end()) - t.begin()); if (conf) *conf = (float) t[(size_t) k]; return k;
}
bool pareceLoop (const Oido& o) { return o.dur > 1.3 && o.ataques >= 4 && (o.cola > 0.10f || o.ataques / o.dur > 1.6) && o.ataques / o.dur > 0.9; }

double tempo (const Oido& o, double pista)
{
    if (o.golpes.size() < 40) return 0; const auto& g = o.golpes; const int n = (int) g.size(); auto en = [&] (double p) { const int i = (int) std::floor (p); if (i < 0 || i + 1 >= n) return 0.0; const double f = p - i; double m = g[(size_t) i] * (1 - f) + g[(size_t) i + 1] * f; return m; };
    auto cerca = [&] (double p) { return std::max ({ en (p - 1), en (p), en (p + 1) }); }; double media = 0; for (auto q : g) media += q; media /= n; if (media <= 0) return 0;
    auto nota = [&] (double bpm) { const double b = 60 / bpm / o.paso; double s = 0, w = 0; for (double p = 0; p < n; p += b / 4) { const int k = (int) std::lround (p / (b / 4)) % 4; const double q = k == 0 ? 1.0 : k == 2 ? 0.55 : 0.28; s += q * cerca (p); w += q; } double ac = 0, na = 1e-9, nb = 1e-9; for (int m : { 1, 2, 4 }) { const double d = b * m; if (d < n * 0.75) { double u = 0, x = 1e-9, y = 1e-9; for (int i = 0; i + (int) d + 1 < n; ++i) { const double a = g[(size_t) i], c = cerca (i + d); u += a * c; x += a * a; y += c * c; } ac += u; na += x; nb += y; } } const double pr = std::exp (-0.5 * std::pow (std::log2 (bpm / 115) / 0.62, 2)); return (0.45 * s / w / (media * 4) + ac / std::sqrt (na * nb)) * (0.55 + 0.45 * pr); };
    if (pista > 0) return pista; double mejor = 0, cual = 0;
    for (int bt : { 2, 4, 8, 16, 32, 64, 12, 24, 6, 3 }) { const double b = bt * 60 / o.dur; if (b < 62 || b > 184) continue; const double ent = std::abs (b - std::round (b)), t = nota (b) * (ent < 0.06 ? 1.22 : ent < 0.15 ? 1.08 : 1) * (bt % 12 == 0 || bt == 6 || bt == 3 ? 0.80 : 1); if (t > mejor) { mejor = t; cual = b; } }                    // un loop casi siempre mide compases enteros
    double libre = 0, cl = 0; for (double b = 64; b <= 184; b *= 1.006) { const double t = nota (b); if (t > libre) { libre = t; cl = b; } } if (cual == 0 || (libre > mejor * 1.45 && libre - mejor > 0.2)) { cual = cl; double d = 0.03; for (int bt = 2; bt <= 64; ++bt) { const double b = bt * 60 / o.dur; if (b > 60 && b < 188 && std::abs (b / cl - 1) < d) { d = std::abs (b / cl - 1); cual = b; } } } const double e = std::round (cual); return std::abs (cual - e) < 0.35 ? e : std::round (cual * 10) / 10;
}
bool tono (const Oido& o, bool loop, int& raiz, int& modo)
{
    if (! loop) { if (o.f0 > 0 && o.claridad > 0.72 && o.r.v[25] > 0.45f && o.r.v[24] < 0.35f) { raiz = ((int) std::lround (12 * std::log2 (o.f0 / 440) + 69) % 12 + 12) % 12; modo = -1; return true; } }
    static const double my[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 }, mn[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    double mejor = -2, seg = -2; auto cor = [&] (const double* p, int r) { double a = 0, b = 0, m = 0; for (int i = 0; i < 12; ++i) m += p[i] / 12; for (int i = 0; i < 12; ++i) { const double u = o.croma[(size_t) ((i + r) % 12)] - 1.0 / 12, w = p[i] - m; a += u * w; b += w * w; } double c = 0; for (auto q : o.croma) c += (q - 1.0 / 12) * (q - 1.0 / 12); return a / std::sqrt (b * c + 1e-12); };
    for (int r = 0; r < 12; ++r) for (int k = 0; k < 2; ++k) { const double c = cor (k ? mn : my, r); if (c > mejor) { seg = mejor; mejor = c; raiz = r; modo = k; } else seg = std::max (seg, c); } return mejor > 0.58 && mejor - seg > 0.008;
}

//==== el nombre =================================================================
static StringArray trozos (const String& t)
{
    StringArray r; String a; auto clase = [] (juce::juce_wchar c) { return juce::CharacterFunctions::isDigit (c) ? 1 : juce::CharacterFunctions::isLetter (c) || c == '#' ? 2 : 0; }; juce::juce_wchar p = 0; auto echa = [&] { if (a.isNotEmpty()) r.add (a); a = {}; };
    for (auto q = t.getCharPointer(); ! q.isEmpty();) { const auto c = q.getAndAdvance(); const int k = clase (c); if (k == 0) echa(); else { if (a.isNotEmpty() && (clase (p) != k || (juce::CharacterFunctions::isLowerCase (p) && juce::CharacterFunctions::isUpperCase (c)))) echa(); a += c; } p = c; } echa(); return r;
}
static String llano (String t) { t = t.toLowerCase(); return t.replaceCharacters (String (juce::CharPointer_UTF8 ("áéíóúüñ")), "aeiouun"); }
static int palabra (const String& t, bool archivo)
{
    static const std::vector<std::pair<int, const char*>> d = {
        { kick, " kick kicks kik kck kickdrum bombo bombos " }, { snare, " snare snares snr tarola tarolas caja redoblante clap claps clp palmada palmadas rim rims rimshot rimshots sidestick snap snaps fingersnap chasquido " },
        { hat, " hat hats hihat hihats shaker shakers shk maraca maracas cymbal cymbals cym crash crashes ride rides splash platillo platillos openhat closedhat contratiempo hhats " },
        { perc, " perc percs percussion percussions percusion percusiones conga congas bongo bongos tom toms timbal timbales guiro guira cowbell cowbells cencerro clave claves tambourine tamb pandero pandereta triangle triangulo woodblock tabla djembe cajon agogo cabasa quinto tumbadora udu darbuka taiko castanets bloque " },
        { drums, " drum drums drumloop drumloops drumbeat break breaks breakbeat breakbeats bateria baterias toploop toploops tops fill fills dembow groove grooves amen beat beats " },
        { bass, " bass basses bajo bajos sub subs subbass bassline basslines reese tumbao " },
        { voz, " vocal vocals vocalloop vox voxes voice voices voz voces coro coros choir chant chants adlib adlibs acapella acappella acapellas shout shouts singer sung singing rap speech spoken talk frase frases " },
        { guitarra, " guitar guitars gtr gtrs guit guitarra guitarras requinto nylon strum strums ukulele uke charango mandolin banjo rasgueo bajoquinto " },
        { synth, " synth synths syn lead leads pad pads pluck plucks arp arps arpeggio key keys piano pianos rhodes organ organo epiano chord chords acorde acordes stab stabs melody melodies melodic melodia melodias string strings cuerda cuerdas brass flute flutes flauta bell bells campana marimba sax saxophone trumpet trompeta horn horns keyboard teclado sinte violin cello orchestra orchestral mallet kalimba wurli wurlitzer sequence seq acordeon accordion harp arpa clavinet mellotron " },
        { fx, " fx sfx riser risers uplifter uplifters downlifter downlifters impact impacts sweep sweeps noise whoosh whooshes transition transitions effect effects efecto efectos foley ambience atmosphere atmospheres atmos atmo texture textures boom booms explosion reverse reversed siren laser zap glitch glitches vinyl crackle drone drones subdrop drop drops ruido subida bajada " } };
    static const std::vector<std::pair<int, const char*>> corto = { { kick, " bd kd " }, { snare, " sd cp sn rs " }, { hat, " hh oh ch cy ohh chh " }, { perc, " cb lt mt ht " } };
    const String q = " " + t + " "; for (auto& p : d) if (String (p.second).contains (q)) return p.first; if (archivo) for (auto& p : corto) if (String (p.second).contains (q)) return p.first; return -1;
}
Nombre leeNombre (const String& archivo, const StringArray& carpetas)
{
    Nombre r; auto clasifica = [&r] (const StringArray& t, bool arch)
    {
        std::array<int, kInstr> c {}; int n = 0; bool o8 = false; for (int i = 0; i < t.size(); ++i) { const auto a = llano (t[i]), b = i + 1 < t.size() ? llano (t[i + 1]) : String(); if ((a == "bass" || a == "kick") && b == "drum") { ++c[kick]; ++n; ++i; continue; } if (a == "hi" && b.startsWith ("hat")) { ++c[hat]; ++n; ++i; continue; } if (a == "top" && (b.startsWith ("loop") || b == "drum")) { ++c[drums]; ++n; continue; } if (a == "wood" && b == "block") { ++c[perc]; ++n; ++i; continue; } if (a == "drum" && (b == "hit" || b == "hits" || b == "shot" || b == "shots" || b == "one" || b == "kit" || b == "kits") && ! arch) continue; if (a == "808" || a == "808s") { o8 = true; continue; } if (const int k = palabra (a, arch); k >= 0) { ++c[(size_t) k]; ++n; } }
        if (n == 0) return o8 && arch ? (int) bass : -1; if (c[voz]) return (int) voz; const int tambores = (c[kick] > 0) + (c[snare] > 0) + (c[hat] > 0) + (c[perc] > 0); if (tambores >= 2 && arch) return (int) drums; if (tambores == 1) for (int k : { kick, snare, hat, perc }) if (c[(size_t) k]) return k; if (c[bass]) return (int) bass; if (c[guitarra]) return (int) guitarra; if (c[drums]) return (int) drums; if (c[fx] && ! c[synth]) return (int) fx; if (c[synth]) return (int) synth; return (int) fx;
    };
    const auto t = trozos (archivo); r.instr = clasifica (t, true); if (r.instr >= 0) r.seguro = true; else for (int i = carpetas.size(); --i >= 0 && r.instr < 0;) r.instr = clasifica (trozos (carpetas[i]), false);
    auto suelto = [] (const StringArray& q) { for (int i = 0; i < q.size(); ++i) { const auto a = llano (q[i]), b = i + 1 < q.size() ? llano (q[i + 1]) : String(); if (a == "loop" || a == "loops" || a == "lp" || a == "drumloop" || a == "drumloops" || a == "toploop" || a == "toploops" || a == "bassline") return 1; if (a == "oneshot" || a == "oneshots" || (a == "one" && b.startsWith ("shot"))) return 0; } return -1; };
    r.loop = suelto (t); for (int i = carpetas.size(); --i >= 0 && r.loop < 0;) r.loop = suelto (trozos (carpetas[i]));
    auto bpm = [&r] (const StringArray& q, bool arch) { for (int i = 0; i < q.size(); ++i) { const int v = q[i].containsOnly ("0123456789") && q[i].length() <= 3 ? q[i].getIntValue() : 0; if (v < 50 || v > 220) continue; const bool s = (i + 1 < q.size() && q[i + 1].equalsIgnoreCase ("bpm")) || (i > 0 && q[i - 1].equalsIgnoreCase ("bpm")); if (s) { r.bpm = v; r.bpmSeguro = true; return; } if (arch && r.bpm == 0 && v >= 60 && v <= 190 && q[i].length() == (v < 100 ? 2 : 3)) r.bpm = v; } };
    bpm (t, true); for (int i = carpetas.size(); --i >= 0 && ! r.bpmSeguro;) { const double g = r.bpm; bpm (trozos (carpetas[i]), false); if (! r.bpmSeguro) r.bpm = g; }
    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };                             // la tonalidad: Am, F#min, Bb maj...
    for (int i = t.size(); --i >= 0;)
    {
        const String a = t[i]; const auto c = a[0]; if (c < 'A' || c > 'G' || a.length() > 8) continue; int n = base[c - 'A']; String q = a.substring (1); bool alt = false; if (q.startsWithChar ('#')) { ++n; q = q.substring (1); alt = true; } else if (q.startsWithIgnoreCase ("sharp")) { ++n; q = q.substring (5); alt = true; } else if (q.startsWithIgnoreCase ("flat")) { --n; q = q.substring (4); alt = true; } else if (q.startsWithChar ('b')) { --n; q = q.substring (1); alt = true; }
        int m = -2; const String l = q.toLowerCase(), s = i + 1 < t.size() ? t[i + 1].toLowerCase() : String(); if (q == "m" || l == "min" || l == "minor" || l == "menor") m = 1; else if (q == "M" || l == "maj" || l == "major" || l == "mayor") m = 0; else if (q.isEmpty()) { if (s == "min" || s == "minor" || s == "menor" || s == "m") m = 1; else if (s == "maj" || s == "major" || s == "mayor") m = 0; else if (alt || i == t.size() - 1 || (i > 0 && t[i - 1].containsOnly ("0123456789")) || (s.length() == 1 && s.containsOnly ("0123456789")) || (i > 0 && (t[i - 1].equalsIgnoreCase ("bpm") || t[i - 1].equalsIgnoreCase ("key")))) m = -1; } if (m == -2) continue; r.raiz = (n + 12) % 12; r.modo = m; break;
    }
    return r;
}
}
