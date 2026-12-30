#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

// De una tecla a un acorde: cada ambiente da siete, las teclas negras los transforman y Color decide que tan cargados van.
namespace csl
{
struct Acorde                                                                      // todo en semitonos sobre la raiz; 0 = no lleva
{
    int raiz = 0, tercera = 4, quinta = 7, septima = 0, novena = 0, oncena = 0, trecena = 0, bajo = 0;
    bool operator== (const Acorde& o) const { return raiz == o.raiz && tercera == o.tercera && quinta == o.quinta && septima == o.septima && novena == o.novena && oncena == o.oncena && trecena == o.trecena && bajo == o.bajo; }
};
enum Mod { Flip = 1, Sus = 2, Lush = 4, Dark = 8, Slash = 16 }; static const char* const kMods[5] = { "Flip", "Sus", "Lush", "Dark", "Slash" };
static constexpr int kAmbientes = 8, kGrados = 7; static const char* const kNombres[kAmbientes] = { "Nostalgic", "Dream", "Night", "Alt", "Lost", "Vintage", "Pop", "Blue" }; static constexpr int kOrden[kAmbientes] = { 0, 5, 6, 1, 7, 2, 3, 4 };          // el orden en que se ven; el numero de cada uno no cambia nunca
struct Tipo { int t, q, s, n, o; }; static constexpr Tipo maj7 { 4, 7, 11, 0, 0 }, maj9 { 4, 7, 11, 14, 0 }, seis9 { 4, 7, 9, 14, 0 }, add9 { 4, 7, 0, 14, 0 }, m7 { 3, 7, 10, 0, 0 }, m9 { 3, 7, 10, 14, 0 }, m11 { 3, 7, 10, 14, 17 }, m6 { 3, 7, 9, 0, 0 }, mad9 { 3, 7, 0, 14, 0 }, sus9 { 5, 7, 10, 14, 0 }, dom { 4, 7, 10, 0, 0 }, dom9 { 4, 7, 10, 14, 0 };
struct Grado { int r; Tipo t; };
static constexpr Grado kAmb[kAmbientes][kGrados] = {
    { { 0, maj7 }, { 2, m9 }, { 4, m7 }, { 5, maj9 }, { 7, sus9 }, { 9, m9 }, { 10, maj7 } },
    { { 0, maj9 }, { 2, seis9 }, { 4, m11 }, { 5, maj9 }, { 7, add9 }, { 9, m11 }, { 11, m7 } },
    { { 0, m9 }, { 1, maj7 }, { 3, maj9 }, { 5, m9 }, { 7, m7 }, { 8, maj9 }, { 10, sus9 } },
    { { 0, add9 }, { 2, m7 }, { 4, dom }, { 5, maj7 }, { 5, m6 }, { 9, m7 }, { 10, add9 } },
    { { 0, maj9 }, { 3, maj7 }, { 4, m9 }, { 8, maj9 }, { 5, m9 }, { 9, mad9 }, { 1, maj7 } },
    { { 0, seis9 }, { 2, m7 }, { 4, dom }, { 5, maj7 }, { 7, dom9 }, { 9, m7 }, { 5, m6 } },
    { { 0, add9 }, { 2, m7 }, { 4, m7 }, { 5, maj7 }, { 7, add9 }, { 9, m7 }, { 10, add9 } },
    { { 0, mad9 }, { 3, maj7 }, { 5, m7 }, { 7, m7 }, { 8, maj7 }, { 10, add9 }, { 7, dom } } };

inline Acorde arma (int tono, int ambiente, int grado, int color, int mods)
{
    const auto& g = kAmb[std::clamp (ambiente, 0, kAmbientes - 1)][std::clamp (grado, 0, kGrados - 1)]; Acorde a; a.raiz = (tono + g.r) % 12; a.tercera = g.t.t; a.quinta = g.t.q; a.septima = g.t.s; a.novena = g.t.n; a.oncena = g.t.o; if (mods & Lush) color = std::max (3, color + 1);
    if (color <= 0) a.septima = a.novena = a.oncena = 0; else if (color == 1) { a.oncena = 0; if (a.septima == 9 && a.novena != 0) a.septima = 0; else if (a.septima != 0) a.novena = 0; }
    if (color >= 3)                                                                // rico: una tension mas; al tope, todas
    {
        const bool menor = a.tercera == 3, sus = a.tercera == 5; if (a.septima == 0 || (a.septima == 9 && ! menor)) a.septima = menor ? 10 : 11; auto once = [&] { if (menor) a.oncena = 17; else a.trecena = 21; };          // en los mayores suma la trece, que es dulce; el #11 solo al tope
        if (a.novena == 0) a.novena = 14; else if (a.oncena == 0 && a.trecena == 0) once(); else a.trecena = 21; if (color >= 4) { a.trecena = 21; if (menor) a.oncena = 17; else if (! sus && a.septima != 10) a.oncena = 18; } if (a.septima == 9) a.trecena = 0;
    }
    if (mods & Flip)
    {
        if (a.tercera == 5) a.tercera = 4; else if (a.tercera == 4) { a.tercera = 3; if (a.septima == 11) a.septima = 10; if (a.oncena == 18) a.oncena = 17; } else { a.tercera = 4; if (a.septima == 10) a.septima = 11; if (a.oncena == 17) a.oncena = 18; }
    }
    if (mods & Dark) { a.septima = a.quinta == 6 ? 9 : 10; a.tercera = 3; a.quinta = 6; a.novena = a.trecena = 0; if (a.oncena == 18) a.oncena = 17; }
    if (mods & Sus) { a.oncena = 0; if (a.quinta == 6) a.quinta = 7; if (a.septima == 11 || a.tercera == 5) { a.tercera = 2; a.novena = 0; } else a.tercera = 5; }
    if (mods & Slash) a.bajo = a.tercera == 3 || a.tercera == 4 ? a.tercera : a.quinta; return a;
}

inline bool conSostenidos (int tono) { return tono == 2 || tono == 4 || tono == 7 || tono == 9 || tono == 11; }
inline std::string nota (int pc, int tono) { static const char* const b[12] = { "C", "D♭", "D", "E♭", "E", "F", "G♭", "G", "A♭", "A", "B♭", "B" }; static const char* const s[12] = { "C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B" }; pc = ((pc % 12) + 12) % 12; return conSostenidos (tono) ? s[pc] : b[pc]; }
inline std::string apellido (const Acorde& a)                                      // lo que va despues de la raiz
{
    const bool n = a.novena != 0, o = a.oncena == 17, t = a.trecena != 0; const std::string alto = t ? "13" : o ? "11" : n ? "9" : "7", once = a.oncena == 18 ? "♯11" : "";
    if (a.tercera == 3 && a.quinta == 6) return a.septima == 0 ? "dim" : a.septima == 9 ? "dim7" : o ? "m11♭5" : "m7♭5";
    if (a.tercera == 3) return a.septima == 10 ? "m" + alto : a.septima == 11 ? "m(maj" + alto + ")" : a.septima == 9 ? (n ? "m6/9" : "m6") : n ? "m(add9)" : "m";
    if (a.tercera == 4) return (a.septima == 11 ? "maj" + alto : a.septima == 10 ? alto : a.septima == 9 ? std::string (n ? "6/9" : "6") : std::string (n ? "add9" : "")) + once;
    const std::string s = a.tercera == 5 ? "sus4" : "sus2"; return (a.septima == 11 ? "maj" + alto : a.septima == 10 ? alto : a.septima == 9 ? std::string ("6") : std::string()) + s;
}
inline std::string barra (const Acorde& a, int tono) { return a.bajo != 0 ? "/" + nota (a.raiz + a.bajo, tono) : std::string(); }

//==== acomodo: siempre lleva su raiz, y cada nota se mueve lo menos posible desde el acorde anterior ====
struct Notas { int n = 0; std::array<int, 7> v {}; int bajo = 0; bool operator== (const Notas& o) const { return n == o.n && bajo == o.bajo && std::equal (v.begin(), v.begin() + n, o.v.begin()); } };
inline Notas acomoda (const Acorde& a, const Notas* antes, int voicing, int spread)
{
    std::array<int, 7> pc {}; int n = 0; auto mete = [&] (int x) { pc[(size_t) n++] = (a.raiz + x) % 12; }; mete (0); mete (a.tercera); const int resto = (a.septima != 0) + (a.novena != 0) + (a.oncena != 0) + (a.trecena != 0); if (! (a.quinta == 7 && resto >= 3)) mete (a.quinta); if (a.septima) mete (a.septima); if (a.novena) mete (a.novena); if (a.oncena) mete (a.oncena); if (a.trecena) mete (a.trecena);
    const float centro = 62.5f + 3.1f * (float) voicing + 1.5f * (float) std::max (0, spread - 1); Notas mejor; float menor = 1e9f;
    for (int base = 40; base < 79; ++base)
    {
        bool es = false; for (int i = 0; i < n; ++i) es = es || pc[(size_t) i] == base % 12; if (! es) continue; std::array<int, 7> v {}; for (int i = 0; i < n; ++i) v[(size_t) i] = base + ((pc[(size_t) i] - base) % 12 + 12) % 12; std::sort (v.begin(), v.begin() + n);
        if (spread >= 1 && n > 3) v[1] += 12; if (spread >= 2 && n > 3) v[(size_t) (n > 4 ? 3 : 2)] += 12; if (spread >= 3) v[0] -= 12; std::sort (v.begin(), v.begin() + n); float c = 0, med = 0; bool mal = false; for (int i = 0; i < n; ++i) { med += (float) v[(size_t) i] / (float) n; if (i > 0) { const int d = v[(size_t) i] - v[(size_t) i - 1]; if (d == 0) mal = true; if (d == 1) c += (i == n - 1 ? 14.0f : 7.0f) + (v[(size_t) i] < 60 ? 6.0f : 0.0f); for (int j = 0; j < i; ++j) if (v[(size_t) i] - v[(size_t) j] == 13) c += 9; if (d == 2 && v[(size_t) i] < 52) c += 3; } } if (mal || v[0] < 34 || v[(size_t) n - 1] > 98) continue;
        c += std::abs (med - centro) * (antes != nullptr && antes->n > 0 ? 1.5f : 3.0f); if (antes != nullptr && antes->n > 0) { float m = 0; for (int i = 0; i < n; ++i) { int d = 99; for (int j = 0; j < antes->n; ++j) d = std::min (d, std::abs (v[(size_t) i] - antes->v[(size_t) j])); m += (float) d; } c += m * 0.7f; }
        if (c < menor) { menor = c; mejor.n = n; mejor.v = v; }
    }
    mejor.bajo = 33 + ((a.raiz + a.bajo - 33) % 12 + 12) % 12; return mejor;
}
static constexpr int kCuerdas = 15;
inline int cuerda (const Acorde& a, int i)                                         // el arpa: quince cuerdas, todas del acorde
{
    std::array<int, 7> pc {}; int n = 0; auto mete = [&] (int x) { pc[(size_t) n++] = (a.raiz + x) % 12; }; mete (0); mete (a.tercera); mete (a.quinta); if (a.septima) mete (a.septima); if (a.novena) mete (a.novena); int k = -1; for (int m = 55; m < 120; ++m) for (int j = 0; j < n; ++j) if (pc[(size_t) j] == m % 12) { if (++k == i) return m; break; } return 96;
}
inline int melodia (const Acorde& a, int tecla)                                    // desde el do de en medio: las blancas suben por las notas del acorde, las negras brincan una octava
{
    std::array<int, 7> pc {}; int n = 0; auto mete = [&] (int x) { pc[(size_t) n++] = (a.raiz + x) % 12; }; mete (0); mete (a.tercera); mete (a.quinta); if (a.septima) mete (a.septima); if (a.novena) mete (a.novena); std::array<int, 64> l {}; int t = 0; for (int m = 64; m < 125; ++m) for (int i = 0; i < n; ++i) if (pc[(size_t) i] == m % 12) { l[(size_t) t++] = m; break; }
    static const int blanca[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }; static const bool negra[12] = { false, true, false, true, false, false, true, false, true, false, true, false }; const int d = std::max (0, tecla - 60), k = blanca[d % 12] + 7 * (d / 12) + (negra[d % 12] ? n : 0); return l[(size_t) std::min (k, t - 1)];
}
}
