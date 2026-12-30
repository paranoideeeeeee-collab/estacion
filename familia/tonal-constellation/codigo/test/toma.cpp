#include "../src/Take.h"
#include <chrono>
#include <cstdio>
#include <string>
using namespace tonal;
int main (int c, char** v) { FILE* f = fopen (v[1], "rb"); fseek (f, 0, SEEK_END); long n = ftell (f) / 4; rewind (f); std::vector<float> a (n); fread (a.data(), 4, n, f); fclose (f); Take t; const double sr = 48000; t.prepare (sr); for (long i = 0; i < n; i += 777) t.write (i, &a[i], (int) std::min (777L, n - i)); const auto q = std::chrono::steady_clock::now(); t.analyse(); printf ("# %.0f ms para %.1f s\n", 1000 * std::chrono::duration<double> (std::chrono::steady_clock::now() - q).count(), n / sr); static const char* N[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }; for (auto& k : t.notes) printf ("%d %d %.3f %s%d\n", (int) k.a, (int) k.b, k.centre, N[((int) k.home()) % 12], (int) k.home() / 12 - 1); int r; bool mi; if (Take::key (t.histogram(), r, mi)) printf ("# tono %s %s\n", N[r], mi ? "menor" : "mayor"); if (c > 2) { f = fopen (v[2], "w"); for (auto& k : t.frames) fprintf (f, "%.3f %.5f\n", k.midi, k.rms); fclose (f); } }
