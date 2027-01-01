#pragma once
#include "Fft.h"
#include <juce_audio_basics/juce_audio_basics.h>

// Escucha una grabacion y propone por donde cortarla: cada golpe suelto, y los pedazos que dan la vuelta sin que se note.
namespace galaxia
{
struct Corte { int a = 0, b = 0, compases = 0; float nota = 0; double bpm = 0; };                // de la muestra a hasta la b, sin incluirla
struct Estudio { std::vector<int> golpes; std::vector<float> fuerza; double bpm = 0; float seguro = 0; std::vector<Corte> solos, loops; int solo = 0, loop = -1; bool esLoop = false; float lleno = 0; std::vector<float> forma; };       // forma: el volumen, 2000 pedacitos
Estudio estudia (const juce::AudioBuffer<float>&, double sr);
int afina (const juce::AudioBuffer<float>&, double sr, int donde);                          // el principio exacto de un golpe que anda cerca, en un cruce por cero
juce::AudioBuffer<float> saca (const juce::AudioBuffer<float>&, double sr, const Corte&, bool loop, bool parejo = true);          // ya con las orillas limpias
}
