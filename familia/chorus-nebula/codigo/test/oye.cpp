// oye entrada.f32 salida.f32 modo forma hondo hz vuelve densa ancho graves mezcla
#include "../src/Motor.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
int main (int, char** v) { FILE* f = fopen (v[1], "rb"); std::vector<float> d; float b[4096]; size_t n; while ((n = fread (b, 4, 4096, f)) > 0) d.insert (d.end(), b, b + n); fclose (f); auto m = std::make_unique<cnb::Motor>(); m->prepara (48000); cnb::Ajustes a; a.modo = atoi (v[3]); a.forma = atoi (v[4]); a.hondo = atof (v[5]); a.hz = atof (v[6]); a.vuelve = atof (v[7]); a.densa = atof (v[8]); a.ancho = atof (v[9]); a.graves = atof (v[10]); a.mezcla = atof (v[11]); m->ajusta (a); const int N = (int) d.size() / 2; std::vector<float> l ((size_t) N), r ((size_t) N); for (int i = 0; i < N; ++i) { l[(size_t) i] = d[(size_t) i * 2]; r[(size_t) i] = d[(size_t) i * 2 + 1]; } const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < N; i += 256) m->process (&l[(size_t) i], &r[(size_t) i], std::min (256, N - i)); const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); printf ("%.2f\n", 100 * t / (N / 48000.0)); for (int i = 0; i < N; ++i) { d[(size_t) i * 2] = l[(size_t) i]; d[(size_t) i * 2 + 1] = r[(size_t) i]; } f = fopen (v[2], "wb"); fwrite (d.data(), 4, d.size(), f); fclose (f); }
