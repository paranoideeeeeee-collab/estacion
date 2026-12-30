#include "../src/Engine.h"
#include <chrono>
#include <cstdio>
#include <memory>
using namespace cloud;
static int fails = 0; static void ok (bool b, const char* w) { printf ("%s %s\n", b ? "OK   " : "FALLA", w); fails += ! b; }
int main()
{
    std::vector<Sample> fx; for (int i = 0; i < kFactory; ++i) { fx.push_back (makeFactory (i)); printf ("%s: %d trozos\n", kFactoryNames[i], (int) fx.back().cuts.size() - 1); }
    auto e = std::make_unique<Engine>(); const int R = 48000;
    auto run = [&] (std::vector<float>& L, int n, double bpm, bool play, double beat0) { L.assign ((size_t) n, 0); std::vector<float> Q (L); for (int o = 0; o < n; o += 480) { e->setTransport (play, beat0 + o * bpm / 60 / R, bpm); e->render (&L[(size_t) o], &Q[(size_t) o], 480); } };
    auto rms = [] (const std::vector<float>& x, int a, int b) { double s = 0; for (int i = a; i < b; ++i) s += x[(size_t) i] * x[(size_t) i]; return std::sqrt (s / (b - a)); };
    // sample de prueba: seno
    Sample sn; sn.rate = 44100; for (int i = 0; i < 132300; ++i) { float v = (float) std::sin (2 * kPi * 261.6256 * i / 44100.0); sn.l.push_back (v); sn.r.push_back (v); } sn.finish(); findCuts (sn);
    Settings b; b.space = 0; b.detune = 0; b.width = 0; b.cutoff = 20000; b.spray = 0.3f;
    // 1. ritmo: contar golpes
    for (int rh = 0; rh < 4; ++rh)
    {
        Settings s = b; s.rhythm = rh; s.sizeMs = 25; s.density = 10; e->prepare (R); e->setSettings (s); e->setSample (&sn); e->setTransport (true, 0, 120); e->noteOn (60, 1); std::vector<float> L; run (L, R * 2, 120, true, 0);
        int hits = 0; bool on = false; std::vector<int> at; float q = 0; for (int i = 0; i < (int) L.size(); ++i) { q = std::max (std::abs (L[(size_t) i]), q * 0.996f); if (! on && q > 0.08f) { on = true; ++hits; at.push_back (i); } if (on && q < 0.03f) on = false; }
        double worst = 0; const double step = R * 0.5 / (1 << rh); for (int a : at) { double d = std::fmod (a, step); d = std::min (d, step - d); worst = std::max (worst, d); }
        printf ("1/%d: %d golpes en 2 s (esperado %d), desfase max %.1f ms\n", 4 << rh, hits, 4 << rh, worst / 48); ok (std::abs (hits - (4 << rh)) <= 1 && worst / 48 < 6, "ritmo al tempo");
    }
    // 2. bombeo
    { Settings s = b; s.rhythm = 4; s.sizeMs = 200; s.density = 60; s.pump = 1; e->prepare (R); e->setSettings (s); e->setSample (&sn); e->noteOn (60, 1); std::vector<float> L; run (L, R * 4, 120, true, 0);
      double lo = 0, hi = 0; for (int k = 2; k < 8; ++k) { lo += rms (L, k * 24000 + 480, k * 24000 + 1900); hi += rms (L, k * 24000 + 20000, k * 24000 + 23500); } printf ("bombeo: al golpe %.3f, al final %.3f\n", lo / 6, hi / 6); ok (hi > lo * 5, "bombeo"); }
    // 3. escala y acordes
    ok (snap (61, 0, Mayor) == 60 && snap (66, 5, Menor) == 65 && snap (63, 5, Menor) == 63, "escala fija"); ok (stepUp (65, 2, 5, Menor) == 68 && stepUp (65, 4, 5, Menor) == 72 && stepUp (60, 2, 0, Mayor) == 64, "triada en la escala");
    { Settings s = b; s.scaleType = Menor; s.scaleRoot = 5; s.chord = 3; e->prepare (R); e->setSettings (s); e->setSample (&sn); e->noteOn (65, 1); std::vector<float> L; run (L, 4800, 120, false, 0); ok (e->activeVoices() == 4 && e->uiNotes[65] && e->uiNotes[68] && e->uiNotes[72] && e->uiNotes[75], "septima con un dedo"); e->noteOff (65); run (L, R * 6, 120, false, 0); ok (e->activeVoices() == 0, "se suelta completa"); }
    // 4. mono y glide
    { Settings s = b; s.mono = true; s.glide = 0.1f; e->prepare (R); e->setSettings (s); e->setSample (&sn); e->noteOn (60, 1); e->noteOn (67, 1); std::vector<float> L; run (L, 4800, 120, false, 0); ok (e->activeVoices() == 1 && e->uiNotes[67], "mono ligado"); e->noteOff (67); run (L, 4800, 120, false, 0); ok (e->uiNotes[60], "mono regresa a la nota anterior"); e->noteOff (60); run (L, R * 6, 120, false, 0); ok (e->activeVoices() == 0, "mono se apaga"); }
    // 5. hold
    { Settings s = b; s.hold = true; e->prepare (R); e->setSettings (s); e->setSample (&sn); e->noteOn (60, 1); e->noteOff (60); std::vector<float> L; run (L, R, 120, false, 0); ok (e->activeVoices() == 1, "hold sostiene"); s.hold = false; e->setSettings (s); run (L, R * 6, 120, false, 0); ok (e->activeVoices() == 0, "hold suelta"); }
    // 6. subida: mas golpes y mas agudo; al soltar corta la cola
    { Settings s = b; s.space = 0.6f; s.rhythm = 0; s.riser = 1; e->prepare (R); e->setSettings (s); e->setSample (&sn); e->noteOn (60, 1); std::vector<float> L; const uint32_t c0 = e->eventCount; run (L, R * 2, 120, true, 0); const int n = (int) (e->eventCount - c0); printf ("subida: %d granos en 2 s (sin subida 4)\n", n); ok (n > 55, "subida acelera");
      e->noteOff (60); s.r = 0.02f; s.riser = 0; e->setSettings (s); run (L, R, 120, true, 4); printf ("cola tras soltar: %.5f\n", rms (L, 9600, 24000)); ok (rms (L, 9600, 24000) < 0.003, "drop limpio"); }
    // 7. trozos: golpes sinteticos
    { Sample d; d.rate = 48000; Rng q; for (int i = 0; i < 96000; ++i) { const int p = i % 12000; const float v = (float) (std::exp (-p / 1500.0) * (q.bi() * 0.5 + 0.5 * std::sin (p * 0.05 * (1 + i / 12000)))); d.l.push_back (v); d.r.push_back (v); } d.finish(); findCuts (d); printf ("bateria sintetica de 8 golpes: %d trozos en", (int) d.cuts.size() - 1); for (int c : d.cuts) printf (" %d", c); printf ("\n"); ok (d.cuts.size() == 9, "encuentra los golpes");
      Settings s = b; s.mode = 1; s.advance = 0; s.rhythm = 4; e->prepare (R); e->setSettings (s); e->setSample (&d); e->noteOn (39, 1); std::vector<float> L; run (L, 480, 120, false, 0); ok (std::abs (e->uiHead[0] - 0.375f) < 0.02f, "la tecla 4 toca el trozo 4"); run (L, R * 6, 120, false, 0); ok (e->activeVoices() == 0, "el trozo termina solo"); }
    // 8. extremos
    { Rng q; bool bad = false; float pk = 0; double worst = 0; for (int t = 0; t < 120; ++t) { const double rs[] = { 192000, 44100, 96000, 22050, 48000 }; e->prepare (rs[t % 5]); Settings s; s.pos = q.uni(); s.spray = q.uni(); s.advance = 2 * q.bi(); s.sizeMs = 5 + 595 * q.uni(); s.density = 1 + 149 * q.uni(); s.shimmer = q.uni(); s.reverse = q.uni(); s.cutoff = 60 + 19940 * q.uni(); s.reso = q.uni(); s.space = q.uni(); s.tune = 24 * q.bi(); s.lfoAmt = q.uni(); s.lfoDest = t % 4; s.mode = t & 1; s.lfoRate = t % 8; s.rhythm = t % 5; s.pump = q.uni(); s.riser = q.uni(); s.unison = 1 + t % 5; s.sat = q.uni(); s.sub = q.uni(); s.glide = q.uni(); s.scaleType = t % 6; s.chord = t % 4; s.mono = t % 7 == 0; s.soft = q.uni(); s.width = 1; s.risTone = 24 * q.bi();
        e->setSettings (s); for (int k = 0; k < 6; ++k) { e->setSample (k == 5 ? &sn : &fx[(size_t) (k % 4)]); e->noteOn ((int) (127 * q.uni()), 1); std::vector<float> L (4000), Q (L); e->setTransport (t & 1, t * 3.3, 60 + t); e->render (L.data(), Q.data(), 4000); for (float v : L) { bad = bad || ! std::isfinite (v); pk = std::max (pk, std::abs (v)); } } } (void) worst;
      printf ("pico maximo %.3f\n", pk); ok (! bad && pk <= 1.0f, "parametros extremos"); }
    { Settings s; s.rhythm = 4; s.density = 150; s.sizeMs = 600; s.unison = 5; s.spray = 1; e->prepare (R); e->setSettings (s); e->setSample (&fx[0]); for (int i = 0; i < 16; ++i) e->noteOn (48 + i, 1); std::vector<float> L; auto t0 = std::chrono::steady_clock::now(); run (L, R * 2, 120, false, 0); printf ("peor caso: cpu %.0f%%\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 20); }
    printf ("%s\n", fails ? "HAY FALLAS" : "TODO BIEN"); return fails;
}
