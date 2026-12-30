// oye entrada.f32 (estereo 48k) salida.f32 cuerpo cant rompe cant mueve cant aire cant mutate keep tone mix bpm
#include "../src/Motor.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
int main (int c, char** v) { FILE* f = fopen (v[1], "rb"); std::vector<float> d; float b[4096]; size_t n; while ((n = fread (b, 4, 4096, f)) > 0) d.insert (d.end(), b, b + n); fclose (f); auto m = std::make_unique<muq::Motor>(); m->prepara (48000); muq::Ajustes a; for (int e = 0; e < 4; ++e) { a.tipo[e] = atoi (v[3 + e * 2]); a.cant[e] = (float) atof (v[4 + e * 2]); } a.mutate = (float) atof (v[11]); a.keep = (float) atof (v[12]); a.tone = (float) atof (v[13]); a.mix = (float) atof (v[14]); const double bpm = atof (v[15]); m->ajustaA (a); const int N = (int) d.size() / 2; std::vector<float> l ((size_t) N), r ((size_t) N); for (int i = 0; i < N; ++i) { l[(size_t) i] = d[(size_t) i * 2]; r[(size_t) i] = d[(size_t) i * 2 + 1]; }
  const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < N; i += 256) { const int k = std::min (256, N - i); float* x[2] = { &l[(size_t) i], &r[(size_t) i] }; m->process (x, 2, k, bpm, i / 48000.0 * bpm / 60, true); } const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); printf ("%.2f\n", 100 * t / (N / 48000.0)); for (int i = 0; i < N; ++i) { d[(size_t) i * 2] = l[(size_t) i]; d[(size_t) i * 2 + 1] = r[(size_t) i]; } f = fopen (v[2], "wb"); fwrite (d.data(), 4, d.size(), f); fclose (f); (void) c; }
