// Cambia velocidad, tono y formante del sample completo, de una vez y en alta calidad (Rubber Band Library, GPL).
#include "Motor.h"
#include "../terceros/rubberband/rubberband/RubberBandStretcher.h"
bool sdr::estira (const Sonido& s, double razon, double tono, double formante, Sonido& o, const std::atomic<bool>& cancela)
{
    using RB = RubberBand::RubberBandStretcher; const int n = s.n(), quiere = std::max (1, (int) std::llround (n * razon)); const double k = std::pow (2.0, tono / 12); const bool mono = s.l == s.r; const size_t C = mono ? 1 : 2; RB rb ((size_t) std::lround (s.sr), C, RB::OptionProcessOffline | RB::OptionEngineFiner | RB::OptionFormantPreserved | RB::OptionPitchHighQuality | RB::OptionChannelsTogether | RB::OptionThreadingNever, (double) quiere / n, k);
    if (std::abs (formante) > 1e-6) rb.setFormantScale (std::pow (2.0, formante / 12) / k); rb.setExpectedInputDuration ((size_t) n); const int B = 4096; rb.setMaxProcessSize ((size_t) B); o.sr = s.sr; o.l.assign ((size_t) quiere, 0.0f); o.r = o.l; int w = 0; std::vector<float> a, b;
    for (int i = 0; i < n; i += B) { if (cancela) return false; const int m = std::min (B, n - i); const float* p[] = { s.l.data() + i, s.r.data() + i }; rb.study (p, (size_t) m, i + m >= n); }
    auto saca = [&] { for (int d; (d = rb.available()) > 0;) { a.resize ((size_t) d); b.resize ((size_t) d); float* p[] = { a.data(), b.data() }; const int g = (int) rb.retrieve (p, (size_t) d); const int c = std::min (g, quiere - w); if (c > 0) { std::copy_n (a.begin(), c, o.l.begin() + w); if (! mono) std::copy_n (b.begin(), c, o.r.begin() + w); w += c; } if (g <= 0) break; } };
    for (int i = 0; i < n; i += B) { if (cancela) return false; const int m = std::min (B, n - i); const float* p[] = { s.l.data() + i, s.r.data() + i }; rb.process (p, (size_t) m, i + m >= n); saca(); } saca(); if (mono) o.r = o.l; return true;
}
