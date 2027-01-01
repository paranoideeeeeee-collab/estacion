#pragma once
#include "Analisis.h"
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>

namespace galaxia
{
const char* nombreInstr (int); juce::String nota (int raiz); juce::String tonalidad (int raiz, int modo); bool vaCon (int r1, int m1, int r2, int m2); juce::String llano (juce::String);
struct Sonido
{
    juce::String ruta, nombre, busca; juce::int64 peso = 0, fecha = 0; uint64_t huella = 0; int instr = fx, oido = fx; bool aMano = false, loop = false, fav = false, oculto = false, repetido = false, roto = false, vivo = true; double bpm = 0, dur = 0; int raiz = -1, modo = -1; float brillo = 0, claro = 0.5f;                       // claro: 0 oscuro, 1 brillante, entre los de su instrumento
    std::array<uint8_t, kPicos> picos {}; std::array<float, kRasgos> r {}; float x = 0.5f, y = 0.5f, u = 0.5f, v = 0.5f, al = 0, mx = 0.5f, my = 0.5f; uint32_t semilla = 0;                                                        // x, y: su lugar. u, v: donde va ahora
};
struct Filtro { juce::String texto; int tipo = 0, instr = -1, raiz = -1, modo = 1; double b0 = 0, b1 = 0; bool fav = false, sinRepetir = false, ocultos = false; bool algo() const { return texto.isNotEmpty() || ocultos || tipo || instr >= 0 || raiz >= 0 || b1 > 0 || fav; } };          // tipo: 0 todos, 1 one shots, 2 loops

class Biblioteca : private juce::Thread
{
public:
    explicit Biblioteca (juce::File datos); ~Biblioteca() override;
    juce::StringArray carpetas; std::vector<std::unique_ptr<Sonido>> todos;                    // solo los toca el hilo de la ventana
    void agregar (const juce::File&); void quitar (const juce::String&); void revisar(); int cuantos (const juce::String& carpeta) const;
    bool recoge();                                                                  // pasa a la lista lo que ya se escucho; true si algo cambio
    bool leyendo() const { return ocupado.load(); } int hechos() const { return listos.load(); } int porHacer() const { return total.load(); }
    std::vector<int> filtra (const Filtro&) const; std::vector<int> parecidos (int de, const std::vector<int>& entre, int cuantos) const; float distancia (const Sonido&, const Sonido&) const;
    void ponInstr (int i, int instr); void ponLoop (int i, bool); void ponFav (int i, bool); void ponOculto (const std::vector<uint64_t>& huellas, bool); int ocultos() const; std::vector<uint64_t> huellasOcultas() const { return { ocul.begin(), ocul.end() }; } int repetidos() const { return nRep; } std::array<int, kInstr> conteo (const Filtro&) const;
    void guarda(); static bool sirve (const juce::File&); static std::unique_ptr<Sonido> oye (const juce::File&, juce::AudioFormatManager&, const juce::String& raizCarpeta);
    juce::File casa; juce::AudioFormatManager formatos;
private:
    void run() override; void respalda(); void carga(); void acomoda(); void aplicaTuyo (Sonido&); void escribeTuyo();
    std::vector<std::unique_ptr<Sonido>> nuevos; juce::StringArray idos; std::mutex cerrojo; std::unordered_map<std::string, std::pair<juce::int64, juce::int64>> conocidos; juce::StringArray pedidas; std::atomic<bool> ocupado { false }, otra { false }; std::atomic<int> listos { 0 }, total { 0 }; std::unordered_map<std::string, int> donde; struct Tuyo { bool fav = false; int instr = -1, loop = -1; }; std::map<uint64_t, Tuyo> tuyo; std::set<uint64_t> ocul; int nRep = 0; bool sucio = false; juce::uint32 ultima = 0;
};
}
