// oye entrada salida hondo tiempo entra inclina mugre salida low mid high
#include "../src/Motor.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
static std::vector<float> lee (const char* p) { FILE* f = fopen (p, "rb"); std::vector<float> d; float b[4096]; size_t n; while ((n = fread (b, 4, 4096, f)) > 0) d.insert (d.end(), b, b + n); fclose (f); return d; }
int main (int, char** v)
{
    auto d = lee (v[1]); auto m = std::make_unique<pzn::Motor>(); m->prepara (48000); pzn::Ajustes a; float* const p[9] = { &a.hondo, &a.tiempo, &a.entra, &a.inclina, &a.mugre, &a.salida, &a.zona[0], &a.zona[1], &a.zona[2] }; for (int i = 0; i < 9; ++i) *p[i] = (float) atof (v[3 + i]); m->ajusta (a); const size_t N = d.size() / 2; std::vector<float> l (N), r (N); for (size_t i = 0; i < N; ++i) { l[i] = d[i * 2]; r[i] = d[i * 2 + 1]; }
    const auto t0 = std::chrono::steady_clock::now(); for (size_t i = 0; i < N; i += 256) { float* x[2] = { &l[i], &r[i] }; m->process (x, 2, (int) std::min ((size_t) 256, N - i)); } printf ("%.2f\n", 100 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / ((double) N / 48000.0)); for (size_t i = 0; i < N; ++i) { d[i * 2] = l[i]; d[i * 2 + 1] = r[i]; } FILE* f = fopen (v[2], "wb"); fwrite (d.data(), 4, d.size(), f); fclose (f);
}
