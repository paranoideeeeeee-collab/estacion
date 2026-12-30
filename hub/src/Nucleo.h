// Lo que hace el hub, sin ventana: leer el catalogo, descargar, comprobar, instalar, regresar y quitar.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_cryptography/juce_cryptography.h>
#include <functional>
#include <map>
#define U8(s) juce::String::fromUTF8 (s)

namespace firmament
{
using juce::String; using juce::File;
struct Vista                                                                       // el plugin completo: una foto de su ventana y su pantalla cuadro por cuadro
{
    int ancho = 0, alto = 0, x = 0, y = 0, w = 0, h = 0, cuadros = 1, columnas = 1, ms = 70; String imagen, sha, vivo, shaVivo; bool hay() const { return ancho > 0; }
};
struct Ficha                                                                       // un plugin del catalogo. nombre: el del archivo .vst3, que no cambia nunca; titulo: el que se lee
{
    String id, nombre, titulo, funcion, categoria, frase, version, nuevo, archivo, sha, pantalla; bool grande = true, retirado = false; juce::int64 peso = 0; int cuadros = 1, columnas = 1, ms = 70; std::map<String, String> huellas;       // huella del archivo -> version
    Vista vista;
    File respaldo;                                                                 // la misma version, guardada aqui por si no hay internet
    File paquete;                                                                  // si llego por chat: el zip guardado aqui, en vez de una descarga
};
struct Catalogo { std::vector<Ficha> plugins, retirados; String hubVersion, hubArchivo, hubSha; juce::int64 hubPeso = 0; File hubPaquete; bool valido = false; static Catalogo leer (const String& json); };
struct Sobras { std::vector<File> copias, carpetas; juce::int64 peso = 0; };                        // copias repetidas en otras carpetas, y lo que se fue guardando de versiones viejas
struct Estado { bool instalado = false; String version; File lugar; bool hayNueva = false; bool tieneAnterior = false; String anterior; bool programa = false; };
enum class Res { bien, sinInternet, danado, abierto, sinPermiso, cancelado, error }; String explicar (Res);
struct Tarea { bool poner = true; File de, a; };

int compararVersion (const String& a, const String& b); String sha256 (const File&);
Res hacer (const Tarea&);                                                          // poner o quitar una carpeta .vst3, con vuelta atras si algo falla
Res hacerTodo (const std::vector<Tarea>&, std::vector<Res>& cada, bool permitirElevar = true); int modoAyudante (const File& lista);

class Nucleo
{
public:
    Nucleo (String base, File datos, File vst3); using Avance = std::function<bool (const String& id, float cuanto)>;        // regresa false para cancelar

    // paquetes: zips con su propia ficha (estacion.json), que llegan a Descargas o se arrastran a la ventana
    int mirarPaquetes (const File& carpeta); void repasar() { mirarPaquetes (descargasDelUsuario()); juntar(); } int agregarPaquete (const File& zip); static File descargasDelUsuario(); static File& otrasDescargas() { static File f; return f; }       // solo para las pruebas
    std::atomic<bool> servidor { false };
    String fuente() const { const juce::ScopedLock l (candado); return base; } static bool fuenteSana (const String&);       // la direccion se puede cambiar con un paquete, sin otro .exe
    Res buscar(); Catalogo catalogo() const { const juce::ScopedLock l (candado); return cat; } bool usarGuardado();
    Estado estado (const Ficha&) const; File pantalla (const Ficha& f) const { return datos.getChildFile ("Pantallas").getChildFile (f.id + ".png"); } File ventana (const Ficha& f) const { return datos.getChildFile ("Pantallas").getChildFile (f.id + "-ventana.png"); } File vivo (const Ficha& f) const { return datos.getChildFile ("Pantallas").getChildFile (f.id + "-vivo.jpg"); } File programa (const Ficha& f) const { return datos.getChildFile ("Programas").getChildFile (f.nombre).getChildFile (f.nombre + ".exe"); }
    Res instalar (const std::vector<Ficha>&, Avance, std::map<String, Res>& cada); Res quitar (const Ficha& f) { std::map<String, Res> c; return quitarVarios ({ f }, c); } Res quitarVarios (const std::vector<Ficha>&, std::map<String, Res>& cada); std::vector<File> copias (const Ficha&) const; static std::vector<File>& otrasCarpetas(); Sobras sobras() const; Res limpiar(); Res regresar (const Ficha&); Res abrir (const Ficha&, Avance, File& programa);
    Res descargar (const String& archivo, const String& sha, juce::int64 peso, const File& destino, std::function<bool (float)>) const;
    File carpetaVst3() const { return vst3; } void usarCarpeta (const File&); File carpetaDatos() const { return datos; } static File vst3DeFabrica();
private:
    Res buscarEnInternet(); void juntar(); File cajon() const { return datos.getChildFile ("Paquetes"); } std::map<String, juce::int64> vistos;
    File anteriores (const Ficha& f) const { return datos.getChildFile ("Anteriores").getChildFile (f.id); } File buscarInstalado (const Ficha&) const; String versionDe (const Ficha&, const File& vst3) const; Res traer (const Ficha&, std::function<bool (float)>, File& carpeta) const; bool guardarAnterior (const Ficha&, const File& instalado) const;
    String base; const File datos; File vst3; Catalogo cat, remoto; juce::CriticalSection candado; mutable std::map<String, std::pair<juce::int64, String>> memoria;
};
}
