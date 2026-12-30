// aplica correcciones a mano a una voz real y revisa que salga justo lo pedido
#include "../src/Take.h"
#include <cstdio>
#include <string>
using namespace tonal; using V = std::vector<float>; static constexpr double SR = 48000;
static V lee (const char* p) { FILE* f = fopen (p, "rb"); fseek (f, 0, SEEK_END); long n = ftell (f) / 4; rewind (f); V a (n); fread (a.data(), 4, n, f); fclose (f); return a; } static void escribe (const char* p, const V& v) { FILE* f = fopen (p, "wb"); fwrite (v.data(), 4, v.size(), f); fclose (f); }
static Engine E; static V canta (const V& a, const Plan* pl, Settings s) { V l (a.size()), r (a.size()); E.setSettings (s); E.setPlan (pl); E.prepare (SR); for (size_t i = 0; i < a.size(); i += 512) { E.setTime (i / SR); E.process (&a[i], &a[i], &l[i], &r[i], (int) std::min<size_t> (512, a.size() - i)); } const int L = E.getLatency(); V o (a.size(), 0.f); for (size_t i = 0; i + L < a.size(); ++i) o[i] = l[i + L]; return o; }
int main (int c, char** v)
{
    const auto a = lee (v[1]); const std::string out = v[2]; Take t; t.prepare (SR); t.write (0, a.data(), (int) a.size()); t.analyse(); Settings s; s.autoOn = false; s.manualOn = true; printf ("notas %d\n", (int) t.notes.size());
    { const auto p = t.plan(); const auto o = canta (a, p.get(), s); double d = 0; for (size_t i = 0; i < a.size() - 4000; ++i) d = std::max (d, (double) std::abs (o[i] - a[i])); printf ("sin correcciones, diferencia %.7f\n", d); }
    { auto k = t; auto& n = k.notes[k.notes.size() / 2]; n.dest += 2; n.centro = 1; const auto p = k.plan(); const auto o = canta (a, p.get(), s); double lejos = 0; for (size_t i = 0; i < a.size() - 4000; ++i) { const double tt = i / SR; if (tt < n.a * kHop - 0.35 || tt > n.b * kHop + 0.6) lejos = std::max (lejos, (double) std::abs (o[i] - a[i])); } printf ("mover una nota: lo demas cambia %.7f\n", lejos); escribe ((out + "-una.f32").c_str(), o); }
    auto pide = [&] (Take& k, const char* nom, Settings q) { const auto p = k.plan(); const auto o = canta (a, p.get(), q); escribe ((out + "-" + nom + ".f32").c_str(), o); FILE* f = fopen ((out + "-" + nom + ".txt").c_str(), "w"); for (auto& n : k.notes) { const auto sh = k.shape (n); for (int64_t i = n.a; i < n.b; ++i) fprintf (f, "%d %.4f %.4f\n", (int) i, k.pitch (i), Take::target (n, sh, (int) (i - n.a))); } fclose (f); };
    uint32_t mask = c > 3 ? (uint32_t) atoi (v[3]) : 0xfff; { auto k = t; k.tuneAll (mask, 1, 0.3f, [] (const Note&) { return true; }); pide (k, "todas", s); auto q = s; q.autoOn = true; q.speed = 0.02f; q.notes = mask; pide (k, "ambas", q); } { auto k = t; k.tuneAll (mask, 1, 1, [] (const Note&) { return true; }); for (auto& n : k.notes) { n.vibrato = 0; n.trans = 0.02f; } pide (k, "planas", s); }
}
