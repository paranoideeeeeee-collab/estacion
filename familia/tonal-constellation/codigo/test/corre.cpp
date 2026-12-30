// in.f32 out.f32 sr clave=valor...  (sale ya sin retraso)
#include "../src/Engine.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
int main (int c, char** v)
{
    FILE* f = fopen (v[1], "rb"); fseek (f, 0, SEEK_END); long n = ftell (f) / 4; rewind (f); std::vector<float> a (n), l (n), r (n); fread (a.data(), 4, n, f); fclose (f); const long real = n; n += 60000; a.resize (n, 0.f); l.resize (n); r.resize (n); static tonal::Engine e; tonal::Settings s; tonal::Plan plan; const double sr = atof (v[3]); float sh = 0;
    for (int i = 4; i < c; ++i) { char* q = strchr (v[i], '='); const float x = atof (q + 1); *q = 0; const std::string k = v[i]; if (k == "speed") s.speed = x / 1000; if (k == "human") s.human = x; if (k == "vib") s.vibrato = x; if (k == "tol") s.tolerance = x / 100; if (k == "f") s.formant = x; if (k == "notes") s.notes = (uint32_t) x; if (k == "auto") s.autoOn = x > 0; if (k == "q") s.quality = x > 0; if (k == "voice") s.voice = x; if (k == "sh") sh = x; }
    if (sh != 0) { s.manualOn = true; plan.any = true; plan.cells.assign ((size_t) (n / sr / 0.005) + 400, {}); for (auto& q : plan.cells) q.shift = sh; }
    e.setSettings (s); e.setPlan (&plan); e.prepare (sr); const auto t = std::chrono::steady_clock::now(); for (long i = 0; i < n; i += 256) { e.setTime (i / sr); e.process (&a[i], &a[i], &l[i], &r[i], (int) std::min (256L, n - i)); } fprintf (stderr, "cpu %.1f%% lat %.1f ms\n", 100 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / (n / sr), 1000.0 * e.getLatency() / sr);
    f = fopen (v[2], "wb"); const int L = e.getLatency(); std::vector<float> o (n, 0.f); for (long i = 0; i + L < n; ++i) o[i] = l[i + L]; fwrite (o.data(), 4, real, f); fclose (f);
}
