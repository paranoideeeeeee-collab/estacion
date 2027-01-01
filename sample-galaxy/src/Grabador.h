#pragma once
#include "Captura.h"
#include "Biblioteca.h"
#include "Estilo.h"
#include "Recorte.h"
#include "Reproductor.h"

// La grabadora. Vive en la pantalla negra: oye, graba, propone el recorte y lo deja listo.
namespace galaxia
{
class Grabador : public juce::Component, private juce::Thread, private juce::TextEditor::Listener
{
public:
    Grabador (Letra& l, Reproductor& s); ~Grabador() override; void abre(); void cierra(); void cuadro (float dt); bool principal(); bool grabando() const { return est == graba || est == espera; } bool chica = false, conAparato = true; juce::File carpeta;
    void paint (juce::Graphics&) override; void resized() override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { sobre = 0; } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    std::function<void()> onCierra; std::function<void (juce::File, bool loop, double bpm)> onGuarda; Captura cap; enum Estado { listo, espera, graba, piensa, edita }; Estado est = listo; enum Id { nada, equis, boton, compu, micro, solo, lazo, menos, mas, com1, com2, com4, com8, otra, oir, guarda, asaA, asaB, onda, tira }; RF zona (int id) const; int toca_() const { return sobre; } Corte cor; bool loop = false; Estudio es; juce::AudioBuffer<float> toma; double sr = 48000; juce::TextEditor nombre; void acaba(); juce::String sugiere() const;
private:
    void run() override; void toca (double desde = 0); void pon (const Corte&, bool suena); void elige (int paso); void pica (int id); void encuadra(); void renombra(); int en (PF) const; void textEditorReturnKeyPressed (juce::TextEditor&) override { pica (guarda); } void textEditorTextChanged (juce::TextEditor&) override { tuyo = true; } float X (double m) const { return rO.getX() + (float) ((m - v0) / (v1 - v0)) * rO.getWidth(); } int M (float x) const { return (int) (v0 + (v1 - v0) * (x - rO.getX()) / std::max (1.0f, rO.getWidth())); } void icono (juce::Graphics&, int id, const char* dibujo, float paso, Colour, float reposo); std::vector<int> compases() const; juce::String minuto (double) const;
    Letra& le; Reproductor& son; struct Z { RF r; int id; }; std::vector<Z> z; RF rO, rT; int sobre = 0, baja = 0, cual = 0, agarre = 0; std::map<int, float> luz; std::map<int, Resorte> hunde; std::vector<juce::AudioBuffer<float>> trozos; juce::AudioBuffer<float> antes; double largo = 0, callado = 0, v0 = 0, v1 = 1, ve0 = 0, ve1 = 1, t = 0; float niv = 0, ruido = 0.0f, pasa = 0; std::vector<float> cola; float parte = 0, pico_ = 0, tope = 1; Corte inicio; bool mic = false, tuyo = false, suena = false; Matriz tit, reloj; Resorte thumb; std::atomic<bool> hecho { false }; juce::String aviso; float vista = 0; std::vector<float> picos; double pv0 = -1;
};
}
