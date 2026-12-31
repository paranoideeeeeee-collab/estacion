#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <juce_core/juce_core.h>

// Lo que se sabe de un sonido con solo oirlo, y lo que dice su nombre.
namespace galaxia
{
using Pista = std::vector<float>;
enum Instr { kick, snare, hat, perc, drums, bass, voz, synth, guitarra, fx, kInstr };
static constexpr int kRasgos = 48, kPicos = 64;
struct Rasgos { std::array<float, kRasgos> v {}; };
struct Oido                                                                         // resultado de escuchar
{
    Rasgos r; std::array<uint8_t, kPicos> picos {}; double dur = 0; uint64_t huella = 0; int ataques = 0; float cola = 0; double f0 = 0, claridad = 0; std::array<float, 12> croma {}; float brillo = 0; std::vector<float> golpes; double paso = 0;      // golpes: cuanto empieza en cada pasito
};
struct Nombre { int instr = -1; bool seguro = false; int loop = -1; double bpm = 0; bool bpmSeguro = false; int raiz = -1, modo = -1; };   // modo: 0 mayor, 1 menor, -1 no dice

Pista mitad (const Pista&);
Oido escucha (Pista mono, double sr, double durReal);
Nombre leeNombre (const juce::String& archivo, const juce::StringArray& carpetas);
int adivina (const Rasgos&, float* confianza = nullptr);
double tempo (const Oido&, double pista = 0);                                         // solo tiene sentido en un loop
bool tono (const Oido&, bool loop, int& raiz, int& modo);
bool pareceLoop (const Oido&);
}
