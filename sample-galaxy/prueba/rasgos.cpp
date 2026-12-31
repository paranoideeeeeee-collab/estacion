// lee rutas por la entrada y escribe los rasgos de cada una
#include <iostream>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../src/Analisis.h"
using namespace galaxia;
int main()
{
    juce::AudioFormatManager m; m.registerBasicFormats(); std::string l; double ms = 0, seg = 0; int n = 0;
    while (std::getline (std::cin, l))
    {
        std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (juce::File (juce::String::fromUTF8 (l.c_str())))); if (! r || r->lengthInSamples < 64) { std::cout << "\n"; continue; }
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); const int k = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (30 * r->sampleRate)); juce::AudioBuffer<float> b ((int) std::max (1u, r->numChannels), k); r->read (&b, 0, k, 0, true, true); Pista x ((size_t) k); for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < k; ++i) x[(size_t) i] += b.getSample (c, i) / b.getNumChannels();
        const auto o = escucha (std::move (x), r->sampleRate, r->lengthInSamples / r->sampleRate); ms += juce::Time::getMillisecondCounterHiRes() - t0; seg += o.dur; ++n; int ra = -1, mo = -1; const bool lp = pareceLoop (o); if (! tono (o, lp, ra, mo)) ra = -1; float c; const int g = adivina (o.r, &c);
        for (auto v : o.r.v) std::cout << v << " "; std::cout << "| " << lp << " " << (lp ? tempo (o) : 0) << " " << ra << " " << mo << " " << o.dur << " " << o.ataques << " " << o.cola << " " << o.f0 << " " << o.claridad << " " << g << " " << c << "\n";
    }
    std::cerr << n << " archivos, " << ms / std::max (1, n) << " ms cada uno, " << seg / std::max (1, n) << " s de media\n";
}
