#pragma once
#include "Biblioteca.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Colores, letra, resortes y numeros de puntitos. Todo lo que comparten las partes de la ventana.
#define U(x) juce::String (juce::CharPointer_UTF8 (x))
namespace galaxia
{
using String = juce::String; using RF = juce::Rectangle<float>; using PF = juce::Point<float>; using J = juce::Justification; using juce::Colour;

extern double (*relojPrueba)(); inline double ahora() { return relojPrueba ? relojPrueba() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
inline float azar (uint32_t h, uint32_t k) { h = (h ^ (k * 668265263u)) * 1274126177u; h ^= h >> 13; h *= 1274126177u; h ^= h >> 16; return (float) (h & 0xffffff) / 16777216.0f; }
inline float hacia (float a, float b, float dt, float vel) { return a + (b - a) * (1 - std::exp (-dt * vel)); }

struct Tema { bool claro = true; Colour fondo, fondo2, tarjeta, tarjeta2, tinta, gris, linea, naranja, hueco; void pon (bool); };
extern Tema tm;

struct Letra { Letra(); juce::Font de (int peso, float px) const; juce::Typeface::Ptr cara[3]; };
inline float ancho (const juce::Font& f, const String& t) { return f.getStringWidthFloat (t); }

struct Resorte                                                                        // va a su meta, se pasa tantito y regresa
{
    float x = 0, v = 0, meta = 0; void ya (float a) { x = meta = a; v = 0; }
    bool paso (float dt, float k = 260, float c = 22) { while (dt > 0) { const float h = std::min (dt, 0.008f); v += ((meta - x) * k - v * c) * h; x += v * h; dt -= h; } if (std::abs (meta - x) < 0.001f && std::abs (v) < 0.01f) { x = meta; v = 0; return false; } return true; }
};

class Matriz                                                                          // texto de puntitos; cada punto crece o se encoge al cambiar
{
public:
    void pon (const String& t, int letras, bool izq = false) { if (t == texto && letras == n) return; texto = t; if (n != letras) luz.clear(); n = letras; meta.assign ((size_t) (columnas() * 7), 0.0f); luz.resize (meta.size(), 0.0f); const auto s = izq ? t.paddedRight (' ', letras) : t.paddedLeft (' ', letras); for (int k = 0; k < letras; ++k) { const auto* d = letra (s[izq ? k : s.length() - letras + k]); for (int j = 0; j < 7; ++j) for (int i = 0; i < 5; ++i) if (d[j] >> (4 - i) & 1) meta[(size_t) (j * columnas() + k * 6 + i)] = 1; } }
    bool paso (float dt) { bool mueve = false; for (size_t i = 0; i < luz.size(); ++i) { const float a = luz[i]; luz[i] = hacia (a, meta[i], dt, 9 + 14 * azar ((uint32_t) i, 3)); if (std::abs (luz[i] - meta[i]) < 0.01f) luz[i] = meta[i]; mueve |= luz[i] != a; } return mueve; }
    float ancho (float paso_) const { return (float) (columnas() - 1) * paso_ + paso_ * 0.8f; } int columnas() const { return std::max (1, n * 6 - 1); } const String& dice() const { return texto; }
    void pinta (juce::Graphics& g, float x, float y, float p, Colour c, float apagado = 0.0f) const { const int m = columnas(); for (int j = 0; j < 7; ++j) for (int i = 0; i < m; ++i) { const float l = luz.empty() ? 0 : luz[(size_t) (j * m + i)]; const bool hueco = i % 6 == 5; if (l < 0.02f && (apagado <= 0 || hueco)) continue; const float d = p * (0.34f + 0.50f * l), cx = x + (float) i * p + p * 0.4f, cy = y + (float) j * p + p * 0.4f; g.setColour (c.withMultipliedAlpha (hueco ? l : apagado + (1 - apagado) * l)); g.fillRoundedRectangle (cx - d / 2, cy - d / 2, d, d, d * 0.28f); } }
    static void escribe (juce::Graphics&, const String&, float x, float y, float paso, Colour); static float mide (const String& t, float p) { return (float) (t.length() * 6 - 1) * p; }          // de una vez, sin animar
private:
    static const uint8_t* letra (juce::juce_wchar);
    String texto; int n = 0; std::vector<float> luz, meta;
};

void puntitos (juce::Graphics&, const char* dibujo, PF centro, float paso, Colour, float tam = 0.84f);          // un icono hecho de puntos: renglones separados por espacio
void letrero (juce::Graphics&, const juce::Font&, Colour, const String&, RF, J = J::centred);
void borde (juce::Graphics&, RF, Colour, float rad, float w = 1);
void sombra (juce::Graphics&, RF, float rad, float alto, float fuerza);                 // suave, como pieza apoyada en la mesa
void relieve (juce::Graphics&, RF, float rad, float apretado = 0);                    // boton blanco con volumen
void traza (juce::Graphics&, const char* svg, RF, Colour, float w = 1.6f, float lleno = 0);
extern const char* const kCorazon;
}
