#include "Nucleo.h"
#if JUCE_WINDOWS
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
 #include <shellapi.h>
 #include <shlobj.h>
#endif
namespace firmament
{
String explicar (Res r)
{
    switch (r)
    {
        case Res::bien: return {}; case Res::sinInternet: return U8 ("No hay conexión. Revisa tu internet."); case Res::danado: return U8 ("La descarga llegó dañada. Intenta otra vez."); case Res::abierto: return U8 ("Está en uso. Cierra tu DAW e intenta otra vez.");
        case Res::sinPermiso: return U8 ("Windows no dejó escribir en esa carpeta."); case Res::cancelado: return "Cancelado. No se movió nada."; default: return U8 ("Algo falló. Quedó como estaba.");
    }
}
int compararVersion (const String& a, const String& b) { auto x = juce::StringArray::fromTokens (a, ".", ""), y = juce::StringArray::fromTokens (b, ".", ""); for (int i = 0; i < std::max (x.size(), y.size()); ++i) if (const int d = x[i].getIntValue() - y[i].getIntValue(); d != 0) return d; return 0; }
String sha256 (const File& f) { juce::FileInputStream in (f); return in.openedOk() ? juce::SHA256 (in).toHexString().toLowerCase() : String(); }

//==== catalogo: todo lo que viene de internet se revisa =======================
static bool nombreSano (const String& n) { return n.isNotEmpty() && n.length() < 60 && File::createLegalFileName (n) == n && ! n.containsAnyOf ("/\\:.") && n.trim() == n; }
static bool shaSano (const String& s) { return s.length() == 64 && s.containsOnly ("0123456789abcdef"); }
static bool direccionSana (const String& a) { return a.isNotEmpty() && ! a.contains ("..") && ! a.contains ("\\") && (a.startsWith ("https://") || ! a.contains (":")); }
static bool leerFicha (const juce::var&, Ficha&, bool deInternet);
struct Lugar { const char *id, *funcion, *categoria; bool grande; };               // para las fichas de antes de las categorias
static const Lugar lugares[] = { { "granular-cloud", "Sampler granular", "Instrumentos", true },
    { "slice-drift", "Corta samples", "Instrumentos", true },
    { "drum-nova", "Batería y secuencias", "Instrumentos", true },
    { "pixel-pulsar", "Sinte de 8 bits", "Instrumentos", false },
    { "tonal-constellation", "Afinador de voz", "Voz", true },
    { "vocal-aurora", "Voz a las notas", "Voz", true },
    { "formant-mirage", "Tono y formante", "Voz", false },
    { "glitch-comet", "Glitch a tempo", "Transformar", true },
    { "mutant-quasar", "Deforma el sonido", "Transformar", true },
    { "harmonic-halo", "Todo a una escala", "Transformar", false },
    { "bit-dust", "Baja la calidad", "Transformar", false },
    { "echo-horizon", "Reverb y eco", "Movimiento y espacio", true },
    { "motion-meridian", "Movimiento", "Movimiento y espacio", true },
    { "chorus-nebula", "Chorus y phaser", "Movimiento y espacio", false },
    { "pan-eclipse", "Paneo", "Movimiento y espacio", false },
    { "pressure-zenith", "Compresor", "Dinámica", true },
    { "gravity-gate", "Compuerta", "Dinámica", false } };
Catalogo Catalogo::leer (const String& json)
{
    Catalogo c; const auto v = juce::JSON::parse (json); if (! v.isObject() || (int) v["formato"] != 1) return c; const auto h = v["firmament"]; c.hubVersion = h["version"].toString(); c.hubArchivo = h["archivo"].toString(); c.hubSha = h["sha256"].toString().toLowerCase(); c.hubPeso = (juce::int64) h["peso"]; if (! shaSano (c.hubSha) || ! direccionSana (c.hubArchivo)) c.hubVersion = {};
    if (auto* l = v["plugins"].getArray()) for (auto& p : *l) { Ficha f; if (leerFicha (p, f, true)) c.plugins.push_back (f); } if (auto* l = v["retirados"].getArray()) for (auto& p : *l) { Ficha f; f.id = p["id"].toString(); f.nombre = p["nombre"].toString(); f.titulo = p["titulo"].toString(); if (! nombreSano (f.titulo)) f.titulo = f.nombre; f.retirado = true; if (nombreSano (f.id) && nombreSano (f.nombre) && c.retirados.size() < 200) c.retirados.push_back (f); } c.valido = true; return c;
}
static bool leerFicha (const juce::var& p, Ficha& f, bool deInternet)
{
    {
        f = Ficha(); f.id = p["id"].toString(); f.nombre = p["nombre"].toString(); f.frase = p["frase"].toString(); f.titulo = p["titulo"].toString(); if (! nombreSano (f.titulo)) f.titulo = f.nombre; f.funcion = p["funcion"].toString().substring (0, 40); if (f.funcion.isEmpty()) f.funcion = f.frase; f.categoria = p["categoria"].toString().substring (0, 30); f.grande = p["tamano"].toString() != "chico"; if (f.categoria.isEmpty()) { f.categoria = "Otros"; for (auto& q : lugares) if (f.id == q.id) { f.funcion = U8 (q.funcion); f.categoria = U8 (q.categoria); f.grande = q.grande; } } f.version = p["version"].toString(); f.nuevo = p["nuevo"].toString(); f.archivo = p["archivo"].toString(); f.sha = p["sha256"].toString().toLowerCase(); f.pantalla = p["pantalla"].toString(); f.peso = (juce::int64) p["peso"]; f.cuadros = juce::jlimit (1, 400, (int) p["cuadros"]); f.columnas = juce::jlimit (1, 40, (int) p["columnas"]); f.ms = juce::jlimit (30, 1000, (int) p["ms"]);
        if (auto* o = p["huellas"].getDynamicObject()) for (auto& q : o->getProperties()) if (shaSano (q.value.toString().toLowerCase())) f.huellas[q.value.toString().toLowerCase()] = q.name.toString();
        if (const auto q = p["ventana"]; q.isObject())
        {
            Vista v; v.ancho = q["ancho"]; v.alto = q["alto"]; v.x = q["x"]; v.y = q["y"]; v.w = q["w"]; v.h = q["h"]; v.cuadros = q["cuadros"]; v.columnas = q["columnas"]; v.ms = juce::jlimit (30, 1000, (int) q["ms"]); v.imagen = q["imagen"].toString(); v.sha = q["sha256"].toString().toLowerCase(); v.vivo = q["vivo"].toString(); v.shaVivo = q["sha256vivo"].toString().toLowerCase();
            const auto en = [] (int a, int b, int c) { return a >= b && a <= c; }; if (en (v.ancho, 60, 4000) && en (v.alto, 60, 4000) && en (v.w, 10, v.ancho) && en (v.h, 10, v.alto) && en (v.x, 0, v.ancho - v.w) && en (v.y, 0, v.alto - v.h) && en (v.cuadros, 1, 400) && en (v.columnas, 1, 40) && (! deInternet || (direccionSana (v.imagen) && direccionSana (v.vivo) && shaSano (v.sha) && shaSano (v.shaVivo)))) f.vista = v;
        }
        if (nombreSano (f.id) && nombreSano (f.nombre) && (! deInternet || (shaSano (f.sha) && direccionSana (f.archivo) && direccionSana (f.pantalla) && f.peso > 0)) && f.version.containsOnly ("0123456789.") && f.version.isNotEmpty() && f.peso < 400 * 1024 * 1024) return true;
    }
    return false;
}

//==== mover carpetas ==========================================================
static File interior (const File& v) { return v.isDirectory() ? v.getChildFile ("Contents/x86_64-win").getChildFile (v.getFileName()) : v; }
static bool enUso (const File& f)
{
   #if JUCE_WINDOWS
    if (! f.existsAsFile()) return false; HANDLE h = CreateFileW (f.getFullPathName().toWideCharPointer(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr); if (h != INVALID_HANDLE_VALUE) { CloseHandle (h); return false; } const auto e = GetLastError(); return e == ERROR_SHARING_VIOLATION || e == ERROR_USER_MAPPED_FILE || e == ERROR_LOCK_VIOLATION;
   #else
    juce::ignoreUnused (f); return false;
   #endif
}
static bool sePuedeEscribir (const File& carpeta) { if (! carpeta.isDirectory() && carpeta.createDirectory().failed()) return false; const auto t = carpeta.getChildFile (".estacion-" + String::toHexString (juce::Random::getSystemRandom().nextInt())); if (! t.replaceWithText ("x")) return false; return t.deleteFile(); }
Res hacer (const Tarea& t)
{
    if (! t.a.hasFileExtension ("vst3") || t.a.getParentDirectory() == t.a) return Res::error; const auto carpeta = t.a.getParentDirectory(); if (! t.poner && ! t.a.exists()) return Res::bien; if (! sePuedeEscribir (carpeta)) return Res::sinPermiso; if (enUso (interior (t.a))) return Res::abierto;
    const auto nombre = t.a.getFileNameWithoutExtension(); const auto nuevo = carpeta.getChildFile (nombre + ".estacion-nuevo"), viejo = carpeta.getChildFile (nombre + ".estacion-viejo"); nuevo.deleteRecursively(); viejo.deleteRecursively();
    if (t.poner)
    {
        const bool dir = t.de.isDirectory(); if (! t.de.exists()) return Res::error; if (! (dir ? t.de.copyDirectoryTo (nuevo) : t.de.copyFileTo (nuevo))) { nuevo.deleteRecursively(); return Res::error; }
        const auto a = interior (t.de), b = dir ? nuevo.getChildFile ("Contents/x86_64-win").getChildFile (t.de.getFileName()) : nuevo; if (sha256 (a).isEmpty() || sha256 (a) != sha256 (b)) { nuevo.deleteRecursively(); return Res::error; }
    }
    if (t.a.exists() && ! t.a.moveFileTo (viejo)) { nuevo.deleteRecursively(); return Res::abierto; } if (t.poner && ! nuevo.moveFileTo (t.a)) { viejo.moveFileTo (t.a); nuevo.deleteRecursively(); return Res::error; } viejo.deleteRecursively(); return Res::bien;
}
static juce::var aVar (const std::vector<Tarea>& l) { juce::Array<juce::var> a; for (auto& t : l) { auto* o = new juce::DynamicObject(); o->setProperty ("poner", t.poner); o->setProperty ("de", t.de.getFullPathName()); o->setProperty ("a", t.a.getFullPathName()); a.add (juce::var (o)); } return a; }
int modoAyudante (const File& lista)                                               // esto corre con permiso de administrador: hace solo lo de la lista y se cierra
{
    const auto v = juce::JSON::parse (lista); juce::Array<juce::var> r; if (auto* a = v.getArray()) for (auto& t : *a) if (File::isAbsolutePath (t["a"].toString())) r.add ((int) hacer ({ (bool) t["poner"], File::isAbsolutePath (t["de"].toString()) ? File (t["de"].toString()) : File(), File (t["a"].toString()) })); return lista.withFileExtension ("listo").replaceWithText (juce::JSON::toString (juce::var (r))) ? 0 : 1;
}
static Res elevar (const std::vector<Tarea>& l, std::vector<Res>& cada)
{
   #if JUCE_WINDOWS
    const auto lista = File::createTempFile ("tareas"); lista.replaceWithText (juce::JSON::toString (aVar (l))); const auto args = "--hacer \"" + lista.getFullPathName() + "\"", yo = File::getSpecialLocation (File::currentExecutableFile).getFullPathName();
    SHELLEXECUTEINFOW s {}; s.cbSize = sizeof (s); s.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC; s.lpVerb = L"runas"; s.lpFile = yo.toWideCharPointer(); s.lpParameters = args.toWideCharPointer(); s.nShow = SW_HIDE; const auto fin = lista.withFileExtension ("listo"); if (! ShellExecuteExW (&s)) { const auto e = GetLastError(); lista.deleteFile(); return e == ERROR_CANCELLED ? Res::cancelado : Res::sinPermiso; }
    if (s.hProcess != nullptr) { WaitForSingleObject (s.hProcess, 180000); CloseHandle (s.hProcess); } const auto v = juce::JSON::parse (fin); lista.deleteFile(); fin.deleteFile(); auto* a = v.getArray(); if (a == nullptr || a->size() != (int) l.size()) return Res::error; for (size_t i = 0; i < l.size(); ++i) cada[i] = (Res) (int) a->getReference ((int) i); return Res::bien;
   #else
    juce::ignoreUnused (l, cada); return Res::sinPermiso;
   #endif
}
Res hacerTodo (const std::vector<Tarea>& l, std::vector<Res>& cada, bool permitir)
{
    cada.assign (l.size(), Res::error); bool falta = false; for (size_t i = 0; i < l.size(); ++i) { cada[i] = hacer (l[i]); falta = falta || cada[i] == Res::sinPermiso; } if (falta && permitir) { std::vector<Tarea> q; std::vector<size_t> cual; for (size_t i = 0; i < l.size(); ++i) if (cada[i] == Res::sinPermiso) { q.push_back (l[i]); cual.push_back (i); } std::vector<Res> r (q.size(), Res::error); const auto e = elevar (q, r); for (size_t i = 0; i < q.size(); ++i) cada[cual[i]] = e == Res::bien ? r[i] : e; } for (auto r : cada) if (r != Res::bien) return r; return Res::bien;
}

//==== nucleo ==================================================================
File Nucleo::vst3DeFabrica()
{
   #if JUCE_WINDOWS
    return File::getSpecialLocation (File::globalApplicationsDirectory).getChildFile ("Common Files\\VST3");
   #else
    return File::getSpecialLocation (File::userHomeDirectory).getChildFile (".vst3");
   #endif
}
Nucleo::Nucleo (String b, File d, File v) : base (std::move (b)), datos (std::move (d)), vst3 (std::move (v)) { datos.createDirectory(); const auto g = datos.getChildFile ("carpeta.txt").loadFileAsString().trim(); if (g.isNotEmpty() && File::isAbsolutePath (g)) vst3 = File (g); const auto q = datos.getChildFile ("fuente.txt").loadFileAsString().trim(); if (q.startsWith ("https://gitlab.com/paranoideeeeeee/") && base.contains ("githubusercontent")) datos.getChildFile ("fuente.txt").deleteFile(); else if (fuenteSana (q)) base = q; usarGuardado(); }          // desde la 3.1 todo sale de GitHub
bool Nucleo::fuenteSana (const String& u) { const auto r = u.fromFirstOccurrenceOf ("https://", false, false); return u.startsWith ("https://") && u.endsWith ("/") && u.length() < 300 && ! u.contains ("..") && r.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_./") && (r.startsWith ("gitlab.com/") || r.startsWith ("raw.githubusercontent.com/") || r.upToFirstOccurrenceOf ("/", false, false).endsWith (".gitlab.io") || r.upToFirstOccurrenceOf ("/", false, false).endsWith (".pages.dev")); }
void Nucleo::usarCarpeta (const File& f) { vst3 = f; datos.getChildFile ("carpeta.txt").replaceWithText (f.getFullPathName()); }
bool Nucleo::usarGuardado() { auto c = Catalogo::leer (datos.getChildFile ("catalogo.json").loadFileAsString()); if (c.valido) { const juce::ScopedLock l (candado); remoto = std::move (c); } juntar(); return true; }

Res Nucleo::descargar (const String& a, const String& sha, juce::int64 peso, const File& destino, std::function<bool (float)> avisa) const
{
    const juce::URL u (a.startsWith ("https://") ? a : fuente() + a.replace (" ", "%20")); int codigo = 0; auto in = u.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (peso > 0 ? 12000 : 6000).withNumRedirectsToFollow (5).withStatusCode (&codigo)); if (in == nullptr || codigo != 200) return Res::sinInternet;
    destino.getParentDirectory().createDirectory(); const auto parcial = destino.getSiblingFile (destino.getFileName() + ".parte"); parcial.deleteFile(); juce::int64 van = 0; { juce::FileOutputStream out (parcial); if (! out.openedOk()) return Res::error; juce::HeapBlock<char> buf (65536); const auto tope = peso > 0 ? peso + 1 : 60 * 1024 * 1024; while (van < tope) { const int n = in->read (buf, 65536); if (n <= 0) break; if (! out.write (buf, (size_t) n)) return Res::error; van += n; if (avisa && ! avisa (peso > 0 ? juce::jmin (1.0f, (float) van / (float) peso) : 0.0f)) { return Res::cancelado; } } }
    if (peso > 0 && van != peso) { parcial.deleteFile(); return van < peso ? Res::sinInternet : Res::danado; } if (sha.isNotEmpty() && sha256 (parcial) != sha) { parcial.deleteFile(); return Res::danado; } destino.deleteFile(); return parcial.moveFileTo (destino) ? Res::bien : Res::error;
}
Res Nucleo::buscar()                                                             // lo de Descargas ya lo miro la ventana; aqui se junta con internet
{
    mirarPaquetes (descargasDelUsuario()); const auto r = buscarEnInternet(); servidor = r == Res::bien; juntar(); return r == Res::bien || ! catalogo().plugins.empty() ? Res::bien : r;
}
Res Nucleo::buscarEnInternet()
{
    const auto t = datos.getChildFile ("catalogo.nuevo"); if (const auto r = descargar ("catalogo.json?t=" + String (juce::Time::currentTimeMillis() / 60000), {}, 0, t, nullptr); r != Res::bien) return r; auto c = Catalogo::leer (t.loadFileAsString()); if (! c.valido) { t.deleteFile(); return Res::danado; }
    const auto tengo = catalogo(); for (auto& f : c.plugins)
    {
        bool porPaquete = false; for (auto& q : tengo.plugins) porPaquete = porPaquete || (q.id == f.id && q.paquete != File() && compararVersion (q.version, f.version) >= 0); if (porPaquete) continue;              // sus imagenes ya vinieron en el paquete
        if (f.vista.hay()) { if (sha256 (ventana (f)) != f.vista.sha) descargar (f.vista.imagen, f.vista.sha, 0, ventana (f), nullptr); if (sha256 (vivo (f)) != f.vista.shaVivo) descargar (f.vista.vivo, f.vista.shaVivo, 0, vivo (f), nullptr); if (ventana (f).existsAsFile() && vivo (f).existsAsFile()) continue; }
        const auto marca = pantalla (f).withFileExtension ("txt"); if (! pantalla (f).existsAsFile() || marca.loadFileAsString() != f.version + f.pantalla) if (descargar (f.pantalla, {}, 0, pantalla (f), nullptr) == Res::bien) marca.replaceWithText (f.version + f.pantalla);
    }
    const auto g = datos.getChildFile ("catalogo.json"); g.deleteFile(); t.moveFileTo (g); const juce::ScopedLock l (candado); remoto = std::move (c); return Res::bien;
}
//==== paquetes que llegan por chat =============================================
File Nucleo::descargasDelUsuario()
{
    if (otrasDescargas() != File()) return otrasDescargas();
   #if JUCE_WINDOWS
    static const GUID id = { 0x374de290, 0x123f, 0x4565, { 0x91, 0x64, 0x39, 0xc4, 0x92, 0x5e, 0x46, 0x7b } }; PWSTR p = nullptr; File f; if (SUCCEEDED (SHGetKnownFolderPath (id, 0, nullptr, &p)) && p != nullptr) f = File (String (p)); CoTaskMemFree (p); if (f.isDirectory()) return f;
   #endif
    return File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Downloads");
}
static String textoDe (juce::ZipFile& z, int i) { std::unique_ptr<juce::InputStream> in (z.createStreamForEntry (i)); return in == nullptr || z.getEntry (i)->uncompressedSize > 200000 ? String() : String::fromUTF8 (in->readEntireStreamAsString().toRawUTF8()); }
static int buscarEntrada (juce::ZipFile& z, const String& nombre) { for (int i = 0; i < std::min (400, z.getNumEntries()); ++i) { const auto n = z.getEntry (i)->filename; if ((n == nombre || n.endsWith ("/" + nombre)) && n.retainCharacters ("/").length() <= 1) return i; } return -1; }
static bool sacar (juce::ZipFile& z, int i, const File& a, juce::int64 tope) { if (i < 0 || z.getEntry (i)->uncompressedSize > tope) return false; std::unique_ptr<juce::InputStream> in (z.createStreamForEntry (i)); if (in == nullptr) return false; a.getParentDirectory().createDirectory(); const auto t = a.getSiblingFile (a.getFileName() + ".parte"); t.deleteFile(); { juce::FileOutputStream out (t); if (! out.openedOk() || out.writeFromInputStream (*in, tope) != z.getEntry (i)->uncompressedSize) { t.deleteFile(); return false; } } a.deleteFile(); return t.moveFileTo (a); }
int Nucleo::mirarPaquetes (const File& carpeta)                                    // solo abre los zips que no habia visto
{
    int n = 0; if (! carpeta.isDirectory()) return 0; for (auto& f : carpeta.findChildFiles (File::findFiles, false, "*.zip")) { const auto marca = f.getLastModificationTime().toMilliseconds() ^ f.getSize(); { const juce::ScopedLock l (candado); auto it = vistos.find (f.getFullPathName()); if (it != vistos.end() && it->second == marca) continue; vistos[f.getFullPathName()] = marca; } if (f.getSize() < 600ll * 1024 * 1024) n += agregarPaquete (f); } return n;
}
int Nucleo::agregarPaquete (const File& zip)                                       // guarda una copia propia, asi se puede limpiar Descargas. Regresa cuantos entraron
{
    juce::ZipFile z (zip); const int e = buscarEntrada (z, "estacion.json"); if (e < 0) return 0; const auto v = juce::JSON::parse (textoDe (z, e)); if ((int) v["formato"] != 1) return 0; const auto tipo = v["tipo"].toString(); int n = 0;
    if (tipo == "familia") { for (int i = 0; i < std::min (400, z.getNumEntries()); ++i) if (const auto nombre = z.getEntry (i)->filename; nombre.endsWithIgnoreCase (".zip")) { const auto t = datos.getChildFile ("Listo").getChildFile ("paquete.zip"); if (sacar (z, i, t, 400ll * 1024 * 1024)) n += agregarPaquete (t); t.deleteFile(); } }
    else if (tipo == "hub") { const auto ver = v["version"].toString(); const auto a = cajon().getChildFile ("Firmament.exe"); if (ver.containsOnly ("0123456789.") && compararVersion (ver, FIRMAMENT_VERSION) > 0 && compararVersion (ver, cajon().getChildFile ("hub.version").loadFileAsString()) > 0 && sacar (z, buscarEntrada (z, "Firmament.exe"), a, 100ll * 1024 * 1024)) { cajon().getChildFile ("hub.version").replaceWithText (ver); n = 1; } }
    else if (tipo == "fuente") { const auto u = v["direccion"].toString(); if (fuenteSana (u) && u != fuente() && datos.getChildFile ("fuente.txt").replaceWithText (u)) { const juce::ScopedLock l (candado); base = u; n = 1; } }
    else if (tipo == "plugin")
    {
        Ficha f; if (! leerFicha (v["plugin"], f, false) || buscarEntrada (z, "pantalla.png") < 0) return 0; const auto ficha = cajon().getChildFile (f.id + ".json"), copia = cajon().getChildFile (f.id + ".zip"); Ficha tengo; const bool habia = copia.existsAsFile() && leerFicha (juce::JSON::parse (ficha.loadFileAsString())["plugin"], tengo, false); if (habia && compararVersion (f.version, tengo.version) <= 0) return 0;
        bool dll = false; for (int i = 0; i < std::min (400, z.getNumEntries()); ++i) dll = dll || z.getEntry (i)->filename.endsWith (f.nombre + ".vst3/Contents/x86_64-win/" + f.nombre + ".vst3"); if (! dll) return 0; cajon().createDirectory(); const auto t = copia.getSiblingFile (f.id + ".parte"); t.deleteFile(); if (! zip.copyFileTo (t)) return 0; copia.deleteFile(); if (! t.moveFileTo (copia) || ! ficha.replaceWithText (textoDe (z, e)) || ! sacar (z, buscarEntrada (z, "pantalla.png"), cajon().getChildFile (f.id + ".png"), 30ll * 1024 * 1024)) return 0; n = 1;
        for (auto [de, a] : { std::pair<const char*, const char*> { "ventana.png", "-ventana.png" }, { "vivo.jpg", "-vivo.jpg" } }) { const auto q = cajon().getChildFile (f.id + a); q.deleteFile(); if (f.vista.hay()) sacar (z, buscarEntrada (z, de), q, 30ll * 1024 * 1024); }
    }
    if (n > 0) juntar(); return n;
}
void Nucleo::juntar()                                                              // lista final: de cada plugin, la version mas nueva venga de donde venga
{
    Catalogo c; { const juce::ScopedLock l (candado); c = remoto; } std::vector<std::pair<int, Ficha>> l; for (size_t i = 0; i < c.plugins.size(); ++i) l.push_back ({ (int) (i + 1) * 10, c.plugins[i] });
    for (auto& j : cajon().findChildFiles (File::findFiles, false, "*.json"))
    {
        const auto v = juce::JSON::parse (j.loadFileAsString()); Ficha f; if (! leerFicha (v["plugin"], f, false)) continue; f.paquete = cajon().getChildFile (f.id + ".zip"); if (! f.paquete.existsAsFile() || j.getFileNameWithoutExtension() != f.id) continue; bool esta = false;
        for (auto& [o, r] : l) if (r.id == f.id) { esta = true; const auto h = r.huellas; if (const int k = compararVersion (f.version, r.version); k > 0) r = f; else if (k == 0) r.respaldo = f.paquete; for (auto& q : h) r.huellas.insert (q); for (auto& q : f.huellas) r.huellas.insert (q); } if (! esta) l.push_back ({ juce::jlimit (0, 100000, (int) v["plugin"]["orden"]), f });
    }
    std::stable_sort (l.begin(), l.end(), [] (auto& a, auto& b) { return a.first < b.first; }); c.plugins.clear(); for (auto& q : l) { if (q.second.paquete != File() || q.second.respaldo != File()) for (auto& a : { pantalla (q.second), ventana (q.second), vivo (q.second) }) { const auto p = cajon().getChildFile (a.getFileName()); if (p.existsAsFile() && (! a.existsAsFile() || a.getSize() != p.getSize())) { a.getParentDirectory().createDirectory(); p.copyFileTo (a); } } c.plugins.push_back (q.second); }
    static const char* const viejos[][2] = { { "tape-twilight", "Tape Twilight" }, { "glitch-moon", "Glitch Moon" }, { "medano", "Medano" } }; auto fuera = c.retirados; for (auto& q : viejos) { bool esta = false; for (auto& f : fuera) esta = esta || f.id == q[0]; if (! esta) { Ficha f; f.id = q[0]; f.nombre = f.titulo = q[1]; fuera.push_back (f); } }          // los que ya no son de la familia solo salen si los tienes puestos, para poder quitarlos
    c.retirados.clear(); for (auto& f : fuera) { bool esta = false; for (auto& q : c.plugins) if (q.id == f.id) { q.retirado = esta = true; } if (! esta) { f.retirado = true; f.funcion = U8 ("Lo puedes borrar"); f.version = "0"; c.retirados.push_back (f); } }
    const auto ver = cajon().getChildFile ("hub.version").loadFileAsString().trim(); if (ver.isNotEmpty() && cajon().getChildFile ("Firmament.exe").existsAsFile() && compararVersion (ver, FIRMAMENT_VERSION) > 0 && (c.hubVersion.isEmpty() || compararVersion (ver, c.hubVersion) >= 0)) { c.hubVersion = ver; c.hubPaquete = cajon().getChildFile ("Firmament.exe"); } c.valido = true; const juce::ScopedLock k (candado); cat = std::move (c);
}
File Nucleo::buscarInstalado (const Ficha& f) const { const auto n = f.nombre + ".vst3"; if (vst3.getChildFile (n).exists()) return vst3.getChildFile (n); if (vst3.isDirectory()) for (auto& s : vst3.findChildFiles (File::findDirectories, false)) if (! s.hasFileExtension ("vst3") && s.getChildFile (n).exists()) return s.getChildFile (n); return {}; }
String Nucleo::versionDe (const Ficha& f, const File& v) const
{
    const auto d = interior (v); const auto clave = d.getFullPathName(); const auto fecha = d.getLastModificationTime().toMilliseconds() + d.getSize(); String h; { const juce::ScopedLock l (candado); auto it = memoria.find (clave); if (it != memoria.end() && it->second.first == fecha) h = it->second.second; } if (h.isEmpty()) { h = sha256 (d); const juce::ScopedLock l (candado); memoria[clave] = { fecha, h }; } auto it = f.huellas.find (h); return it != f.huellas.end() ? it->second : String();
}
Estado Nucleo::estado (const Ficha& f) const { Estado e; e.lugar = buscarInstalado (f); if (f.retirado && e.lugar == File()) if (const auto l = copias (f); ! l.empty()) e.lugar = l.front(); e.instalado = e.lugar != File(); if (e.instalado) { e.version = versionDe (f, e.lugar); e.hayNueva = e.version.isEmpty() || compararVersion (f.version, e.version) > 0; } const auto a = anteriores (f); e.programa = programa (f).existsAsFile(); e.tieneAnterior = a.getChildFile (f.nombre + ".vst3").exists(); if (e.tieneAnterior) e.anterior = versionDe (f, a.getChildFile (f.nombre + ".vst3")); return e; }

Res Nucleo::traer (const Ficha& f, std::function<bool (float)> avisa, File& carpeta) const      // descarga, comprueba y desempaca
{
    const auto propio = f.paquete.existsAsFile() ? f.paquete : ! servidor && f.respaldo.existsAsFile() ? f.respaldo : File(); const bool local = propio != File(); auto z = local ? propio : datos.getChildFile ("Descargas").getChildFile (f.id + "-" + f.version + ".zip"); if (! local) if (! z.existsAsFile() || sha256 (z) != f.sha) if (const auto r = [&] { auto q = Res::error; for (int i = 0; i < 3; ++i) { if (i > 0) juce::Thread::sleep (400 * i); q = descargar (f.archivo, f.sha, f.peso, z, avisa); if (q != Res::sinInternet && q != Res::danado) break; } return q; }(); r != Res::bien) { if (r == Res::cancelado || ! f.respaldo.existsAsFile()) return r; z = f.respaldo; }
    carpeta = datos.getChildFile ("Listo").getChildFile (f.id); carpeta.deleteRecursively(); carpeta.createDirectory(); { juce::ZipFile zip (z); if (zip.getNumEntries() == 0 || zip.getNumEntries() > 400) return Res::danado; for (int i = 0; i < zip.getNumEntries(); ++i) { const auto n = zip.getEntry (i)->filename.replaceCharacter ('\\', '/'); if (n.startsWith ("/") || n.contains ("..") || n.contains (":")) return Res::danado; } if (zip.uncompressTo (carpeta).failed()) return Res::error; }
    if (! carpeta.getChildFile (f.nombre + ".vst3").exists()) for (auto& s : carpeta.findChildFiles (File::findDirectories, false)) if (s.getChildFile (f.nombre + ".vst3").exists()) { carpeta = s; break; } const auto v = carpeta.getChildFile (f.nombre + ".vst3"); return interior (v).existsAsFile() ? Res::bien : Res::danado;
}
bool Nucleo::guardarAnterior (const Ficha& f, const File& v) const { const auto a = anteriores (f), t = a.getSiblingFile (f.id + ".nuevo"); t.deleteRecursively(); t.createDirectory(); const auto d = t.getChildFile (f.nombre + ".vst3"); if (! (v.isDirectory() ? v.copyDirectoryTo (d) : v.copyFileTo (d))) { t.deleteRecursively(); return false; } if (programa (f).existsAsFile()) programa (f).copyFileTo (t.getChildFile (f.nombre + ".exe")); a.deleteRecursively(); return t.moveFileTo (a); }

Res Nucleo::instalar (const std::vector<Ficha>& l, Avance avisa, std::map<String, Res>& cada)
{
    cada.clear(); std::map<String, bool> distinta; std::vector<Tarea> tareas; std::vector<std::pair<Ficha, File>> listos; for (auto& f : l)
    {
        File c; const auto r = traer (f, [&] (float x) { return ! avisa || avisa (f.id, x); }, c); cada[f.id] = r; if (r != Res::bien) continue; const auto e = estado (f); if (e.instalado && e.version != f.version && ! guardarAnterior (f, e.lugar)) { cada[f.id] = Res::error; continue; } if (avisa) avisa (f.id, 2);          // 2: ya bajo, falta ponerlo en su lugar
        distinta[f.id] = e.version != f.version; tareas.push_back ({ true, c.getChildFile (f.nombre + ".vst3"), e.instalado ? e.lugar : vst3.getChildFile (f.nombre + ".vst3") }); listos.push_back ({ f, c });
    }
    std::vector<Res> r; hacerTodo (tareas, r); for (size_t i = 0; i < listos.size(); ++i) { auto& [f, c] = listos[i]; cada[f.id] = r[i]; if (r[i] == Res::bien) { const auto e = c.getChildFile (f.nombre + ".exe"); if (e.existsAsFile()) { programa (f).getParentDirectory().createDirectory(); programa (f).deleteFile(); e.copyFileTo (programa (f)); } else if (distinta[f.id]) programa (f).deleteFile(); datos.getChildFile ("Descargas").getChildFile (f.id + "-" + f.version + ".zip").deleteFile(); } datos.getChildFile ("Listo").getChildFile (f.id).deleteRecursively(); } for (auto& q : cada) if (q.second != Res::bien) return q.second; return Res::bien;
}
//==== borrar ==================================================================
std::vector<File>& Nucleo::otrasCarpetas()                                         // donde tambien suelen quedar plugins
{
    static std::vector<File> l = []
    {
        std::vector<File> q;
       #if JUCE_WINDOWS
        q = { vst3DeFabrica(), File::getSpecialLocation (File::windowsLocalAppData).getChildFile ("Programs\\Common\\VST3") };
       #endif
        return q;
    }(); return l;
}
std::vector<File> Nucleo::copias (const Ficha& f) const                            // todas las que haya, primero la que usa tu DAW
{
    std::vector<File> l; const auto n = f.nombre + ".vst3"; const auto pon = [&] (const File& x) { if (x.exists() && std::find (l.begin(), l.end(), x) == l.end()) l.push_back (x); }; std::function<void (const File&, int)> mira = [&] (const File& d, int hondo) { if (! d.isDirectory()) return; pon (d.getChildFile (n)); if (hondo > 0) for (auto& s : d.findChildFiles (File::findDirectories, false)) if (! s.hasFileExtension ("vst3") && ! s.isSymbolicLink()) mira (s, hondo - 1); };
    if (const auto p = buscarInstalado (f); p != File()) l.push_back (p); mira (vst3, 2); for (auto& d : otrasCarpetas()) mira (d, 2); return l;
}
Res Nucleo::quitarVarios (const std::vector<Ficha>& l, std::map<String, Res>& cada)
{
    cada.clear(); std::vector<Tarea> t; std::vector<String> de; for (auto& f : l) { cada[f.id] = Res::bien; for (auto& c : copias (f)) { t.push_back ({ false, {}, c }); de.push_back (f.id); } } std::vector<Res> r; hacerTodo (t, r); for (size_t i = 0; i < t.size(); ++i) if (r[i] != Res::bien) cada[de[i]] = r[i]; for (auto& f : l) if (cada[f.id] == Res::bien) { programa (f).getParentDirectory().deleteRecursively(); anteriores (f).deleteRecursively(); } for (auto& q : cada) if (q.second != Res::bien) return q.second; return Res::bien;
}
static juce::int64 pesa (const File& f) { if (! f.isDirectory()) return f.getSize(); juce::int64 n = 0; for (auto& x : f.findChildFiles (File::findFiles, true)) n += x.getSize(); return n; }
Sobras Nucleo::sobras() const
{
    Sobras s; const auto c = catalogo(); for (auto& f : c.plugins) if (! f.retirado && buscarInstalado (f) != File()) { auto l = copias (f); for (size_t i = 1; i < l.size(); ++i) { s.copias.push_back (l[i]); s.peso += pesa (l[i]); } } for (auto* n : { "Anteriores", "Descargas", "Listo" }) { const auto d = datos.getChildFile (n); if (const auto p = d.isDirectory() ? pesa (d) : 0; p > 0) { s.carpetas.push_back (d); s.peso += p; } } return s;
}
Res Nucleo::limpiar() { const auto s = sobras(); std::vector<Tarea> t; for (auto& f : s.copias) t.push_back ({ false, {}, f }); std::vector<Res> r; const auto q = hacerTodo (t, r); for (auto& d : s.carpetas) d.deleteRecursively(); return q; }
Res Nucleo::regresar (const Ficha& f)                                              // cambia la de ahora por la guardada; se puede ir y venir
{
    const auto e = estado (f); if (! e.tieneAnterior) return Res::error; const auto t = datos.getChildFile ("Listo").getChildFile (f.id); t.deleteRecursively(); t.getParentDirectory().createDirectory(); if (! anteriores (f).copyDirectoryTo (t)) return Res::error; std::vector<Res> r; const auto destino = e.instalado ? e.lugar : vst3.getChildFile (f.nombre + ".vst3"); const auto copia = datos.getChildFile ("Listo").getChildFile (f.id + "-ahora"); copia.deleteRecursively(); if (e.instalado) { copia.createDirectory(); const auto d = copia.getChildFile (f.nombre + ".vst3"); if (! (e.lugar.isDirectory() ? e.lugar.copyDirectoryTo (d) : e.lugar.copyFileTo (d))) return Res::error; if (programa (f).existsAsFile()) programa (f).copyFileTo (copia.getChildFile (f.nombre + ".exe")); }
    const auto q = hacerTodo ({ { true, t.getChildFile (f.nombre + ".vst3"), destino } }, r); if (q == Res::bien) { programa (f).deleteFile(); const auto x = t.getChildFile (f.nombre + ".exe"); if (x.existsAsFile()) { programa (f).getParentDirectory().createDirectory(); x.copyFileTo (programa (f)); } anteriores (f).deleteRecursively(); if (e.instalado) copia.moveFileTo (anteriores (f)); } t.deleteRecursively(); copia.deleteRecursively(); return q;
}
Res Nucleo::abrir (const Ficha& f, Avance avisa, File& p) { p = programa (f); if (p.existsAsFile()) return Res::bien; File c; if (const auto r = traer (f, [&] (float x) { return ! avisa || avisa (f.id, x); }, c); r != Res::bien) return r; const auto e = c.getChildFile (f.nombre + ".exe"); p.getParentDirectory().createDirectory(); const bool ok = e.existsAsFile() && e.copyFileTo (p); datos.getChildFile ("Listo").getChildFile (f.id).deleteRecursively(); return ok ? Res::bien : Res::error; }
} // namespace firmament
