#include "Biblioteca.h"
#include "Modelo.h"
#include <numeric>
#include <thread>
using juce::File; using juce::String; using juce::StringArray;
namespace galaxia
{
const char* nombreInstr (int i) { static const char* n[] = { "Kick", "Snare", "Hat", "Perc", "Drums", "Bass", "Voz", "Synth", "Guitarra", "FX" }; return n[(size_t) std::clamp (i, 0, (int) kInstr - 1)]; }
String nota (int r) { static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return r < 0 ? String() : String (n[(size_t) (r % 12)]); }
String tonalidad (int r, int m) { return r < 0 ? String() : nota (r) + (m == 1 ? "m" : ""); }
String llano (String t) { return t.toLowerCase().replaceCharacters (String (juce::CharPointer_UTF8 ("áéíóúüñ")), "aeiouun"); }
bool vaCon (int r1, int m1, int r2, int m2)                                          // m2 siempre dice mayor o menor; m1 puede ser una nota suelta
{
    if (r1 < 0) return false; if (m1 < 0) { const int d = (r1 - r2 + 12) % 12; return d == 0 || d == 7 || d == (m2 == 1 ? 3 : 4); }
    auto c = [] (int r, int m) { return ((m == 1 ? r + 3 : r) * 7) % 12; }; const int d = std::abs (c (r1, m1) - c (r2, m2)); return std::min (d, 12 - d) <= 1;
}
bool Biblioteca::sirve (const File& f) { return f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3") && ! f.getFileName().startsWith ("._") && f.getSize() > 200; }

//==== un archivo ================================================================
std::unique_ptr<Sonido> Biblioteca::oye (const File& f, juce::AudioFormatManager& m, const String& raizCarpeta)
{
    auto s = std::make_unique<Sonido>(); s->ruta = f.getFullPathName(); s->nombre = f.getFileNameWithoutExtension(); s->peso = f.getSize(); s->fecha = f.getLastModificationTime().toMilliseconds(); s->semilla = (uint32_t) s->ruta.hashCode();
    StringArray c; for (auto d = f.getParentDirectory(); c.size() < 4; d = d.getParentDirectory()) { c.insert (0, d.getFileName()); if (d.getFullPathName() == raizCarpeta || d.isRoot()) break; } s->busca = llano (s->nombre + " " + c.joinIntoString (" "));
    std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); if (! r || r->lengthInSamples < 64 || r->sampleRate < 4000 || r->numChannels < 1) { s->roto = true; return s; }
    const int k = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (24 * r->sampleRate)), ch = (int) std::min (2u, r->numChannels); juce::AudioBuffer<float> b (ch, k); if (! r->read (&b, 0, k, 0, true, ch > 1)) { s->roto = true; return s; }
    Pista x ((size_t) k); for (int q = 0; q < ch; ++q) { auto* p = b.getReadPointer (q); for (int i = 0; i < k; ++i) x[(size_t) i] += std::isfinite (p[i]) ? p[i] / ch : 0; }
    const auto o = escucha (std::move (x), r->sampleRate, (double) r->lengthInSamples / r->sampleRate); auto n = leeNombre (s->nombre, c); s->dur = o.dur; s->huella = o.huella; s->picos = o.picos; s->r = o.r.v; s->brillo = o.brillo; s->oido = adivina (o.r);
    auto dato = [&r] (const char* q) { return r->metadataValues.getValue (q, {}); }; const double acB = dato ("acid beats").getDoubleValue(), acT = dato ("acid tempo").getDoubleValue(); const bool acUno = dato ("acid one shot").getIntValue() != 0; const bool ac = acB > 0 || acT > 0 || acUno;
    auto cuadra = [&o] (double b) { const double q = o.dur * b / 60; return q > 1.8 && std::abs (q - std::round (q)) < 0.06 && (int) std::lround (q) % 2 == 0; };
    s->loop = n.loop >= 0 ? n.loop == 1 && o.dur > 0.6 : ac && acUno ? false : ac && acB >= 2 && o.dur > 1 ? true : n.bpmSeguro && o.dur > 1.2 && (o.ataques >= 3 || cuadra (n.bpm)) ? true : n.bpm > 0 && o.dur > 1.4 && cuadra (n.bpm) ? true : pareceLoop (o);
    s->instr = n.instr >= 0 ? n.instr : s->oido; if (s->loop && ! n.seguro && n.instr >= 0 && n.instr <= perc && s->oido == drums) s->instr = drums;
    if (s->loop) { double b = n.bpmSeguro || (n.bpm > 0 && cuadra (n.bpm)) ? n.bpm : acT > 40 && acT < 240 ? acT : acB > 1 ? acB * 60 / o.dur : n.bpm > 0 && n.loop == 1 ? n.bpm : tempo (o); while (b > 0 && b < 50) b *= 2; while (b > 220) b /= 2; s->bpm = std::round (b * 10) / 10; }
    const bool conTono = s->instr == bass || s->instr == voz || s->instr == synth || s->instr == guitarra; if (n.raiz >= 0 && (conTono || n.modo >= 0)) { s->raiz = n.raiz; s->modo = n.modo; if (s->loop && s->modo < 0) { int a, b; if (tono (o, true, a, b) && a == n.raiz) s->modo = b; else s->modo = 1; } } else if (conTono) { int a = -1, b = -1; if (tono (o, s->loop, a, b)) { s->raiz = a; s->modo = b; } }
    return s;
}

//==== el indice ===================================================================
static constexpr int kFirma = 0x53474C31;
Biblioteca::Biblioteca (File d) : juce::Thread ("Biblioteca"), casa (d) { formatos.registerBasicFormats(); casa.createDirectory(); respalda(); carga(); acomoda(); for (auto& s : todos) { s->u = s->x; s->v = s->y; } revisar(); }
Biblioteca::~Biblioteca() { signalThreadShouldExit(); notify(); stopThread (8000); recoge(); guarda(); }
void Biblioteca::respalda()                                                         // antes de abrir: una copia de tus favoritos y cambios, la de la version 1 no se toca nunca
{
    const auto r = casa.getChildFile ("respaldo"); r.createDirectory(); for (auto* n : { "tuyo.txt", "carpetas.txt" }) { const auto o = casa.getChildFile (n); if (o.getSize() > 0) { if (const auto p = r.getChildFile (String ("version 1 - ") + n); ! p.existsAsFile()) o.copyFileTo (p); o.copyFileTo (r.getChildFile (String ("ultimo - ") + n)); } }
    if (const auto o = casa.getChildFile ("ocultos.txt"); o.getSize() > 0) o.copyFileTo (r.getChildFile ("ultimo - ocultos.txt"));
    for (auto* n : { "tuyo.txt", "ocultos.txt" }) if (const auto t = casa.getChildFile (n), u = r.getChildFile (String ("ultimo - ") + n); ! t.existsAsFile() && u.existsAsFile()) u.copyFileTo (t);
}
void Biblioteca::carga()
{
    carpetas.addLines (casa.getChildFile ("carpetas.txt").loadFileAsString()); carpetas.removeEmptyStrings();
    { juce::StringArray l; l.addLines (casa.getChildFile ("tuyo.txt").loadFileAsString()); for (auto& q : l) { const auto t = StringArray::fromTokens (q, " ", ""); if (t.size() == 4) tuyo[(uint64_t) t[0].getHexValue64()] = { t[1] == "1", t[2].getIntValue(), t[3].getIntValue() }; } }
    { juce::StringArray l; l.addLines (casa.getChildFile ("ocultos.txt").loadFileAsString()); for (auto& q : l) if (const auto h = (uint64_t) q.trim().getHexValue64()) ocul.insert (h); }          // aparte de tuyo.txt, para que las versiones viejas lo sigan leyendo
    juce::FileInputStream f (casa.getChildFile ("indice.bin")); if (! f.openedOk()) return; juce::BufferedInputStream i (f, 1 << 16); if (i.readInt() != kFirma) return; const int n = i.readInt();
    for (int k = 0; k < n && ! i.isExhausted(); ++k)
    {
        auto s = std::make_unique<Sonido>(); s->ruta = i.readString(); s->nombre = i.readString(); s->busca = i.readString(); s->peso = i.readInt64(); s->fecha = i.readInt64(); s->huella = (uint64_t) i.readInt64(); s->instr = std::clamp ((int) i.readByte(), 0, (int) kInstr - 1); s->oido = i.readByte(); s->loop = i.readBool(); s->roto = i.readBool(); s->bpm = i.readFloat(); s->dur = i.readFloat(); s->raiz = i.readByte(); s->modo = i.readByte(); s->brillo = i.readFloat(); if (i.read (s->picos.data(), kPicos) != kPicos) break; if (i.read (s->r.data(), kRasgos * 4) != kRasgos * 4) break; s->semilla = (uint32_t) s->ruta.hashCode(); aplicaTuyo (*s); donde[s->ruta.toStdString()] = (int) todos.size(); todos.push_back (std::move (s));
    }
}
void Biblioteca::guarda()
{
    casa.getChildFile ("carpetas.txt").replaceWithText (carpetas.joinIntoString ("\n")); if (! sucio) return; sucio = false; juce::TemporaryFile t (casa.getChildFile ("indice.bin"));
    { juce::FileOutputStream o (t.getFile(), 1 << 16); if (! o.openedOk()) return; o.writeInt (kFirma); int n = 0; for (auto& s : todos) n += s->vivo; o.writeInt (n);
      for (auto& s : todos) if (s->vivo) { o.writeString (s->ruta); o.writeString (s->nombre); o.writeString (s->busca); o.writeInt64 (s->peso); o.writeInt64 (s->fecha); o.writeInt64 ((juce::int64) s->huella); o.writeByte ((char) s->instr); o.writeByte ((char) s->oido); o.writeBool (s->loop); o.writeBool (s->roto); o.writeFloat ((float) s->bpm); o.writeFloat ((float) s->dur); o.writeByte ((char) s->raiz); o.writeByte ((char) s->modo); o.writeFloat (s->brillo); o.write (s->picos.data(), kPicos); o.write (s->r.data(), kRasgos * 4); } o.flush(); if (o.getStatus().failed()) return; }
    t.overwriteTargetFileWithTemporary();
}
static void aLoop (Sonido& s, bool q) { s.loop = q; if (q && s.bpm <= 0 && s.dur > 0.3) { double b = 240 / s.dur; while (b < 72) b *= 2; while (b > 170) b /= 2; s.bpm = std::round (b * 10) / 10; } if (! q) s.bpm = 0; }
void Biblioteca::aplicaTuyo (Sonido& s) { s.oculto = ! s.roto && ocul.count (s.huella) > 0; if (const auto i = tuyo.find (s.huella); i != tuyo.end() && ! s.roto) { s.fav = i->second.fav; if (i->second.instr >= 0 && i->second.instr < kInstr) { s.instr = i->second.instr; s.aMano = true; } if (i->second.loop >= 0 && s.loop != (i->second.loop == 1)) aLoop (s, i->second.loop == 1); } }
void Biblioteca::escribeTuyo() { StringArray l; for (auto& t : tuyo) if (t.second.fav || t.second.instr >= 0 || t.second.loop >= 0) l.add (String::toHexString ((juce::int64) t.first) + " " + (t.second.fav ? "1" : "0") + " " + String (t.second.instr) + " " + String (t.second.loop)); casa.getChildFile ("tuyo.txt").replaceWithText (l.isEmpty() ? String ("\n") : l.joinIntoString ("\n")); }
void Biblioteca::ponFav (int i, bool f) { const auto h = todos[(size_t) i]->huella; tuyo[h].fav = f; for (auto& s : todos) if (s->huella == h) s->fav = f; escribeTuyo(); }
void Biblioteca::ponOculto (const std::vector<uint64_t>& v, bool o)                     // por huella: tambien se ocultan sus copias
{
    for (auto h : v) { if (o) ocul.insert (h); else ocul.erase (h); } for (auto& s : todos) s->oculto = ! s->roto && ocul.count (s->huella) > 0; StringArray l; for (auto h : ocul) l.add (String::toHexString ((juce::int64) h)); casa.getChildFile ("ocultos.txt").replaceWithText (l.isEmpty() ? String ("\n") : l.joinIntoString ("\n"));
}
int Biblioteca::ocultos() const { int n = 0; for (auto& s : todos) n += s->vivo && s->oculto; return n; }
void Biblioteca::ponInstr (int i, int q) { const auto h = todos[(size_t) i]->huella; tuyo[h].instr = q; for (auto& s : todos) if (s->huella == h) { s->instr = q; s->aMano = true; } escribeTuyo(); acomoda(); sucio = true; }

void Biblioteca::ponLoop (int i, bool q) { const auto h = todos[(size_t) i]->huella; tuyo[h].loop = q; for (auto& s : todos) if (s->huella == h) aLoop (*s, q); escribeTuyo(); acomoda(); sucio = true; }

//==== leer carpetas ===============================================================
static bool dentro (const String& ruta, const String& carpeta) { return ruta.startsWith (carpeta.trimCharactersAtEnd ("/\\") + File::getSeparatorString()); }
void Biblioteca::agregar (const File& f) { const auto p = f.getFullPathName(); if (! f.isDirectory() || carpetas.contains (p)) return; for (auto& c : carpetas) if (dentro (p, c)) return; for (int i = carpetas.size(); --i >= 0;) if (dentro (carpetas[i], p)) carpetas.remove (i); carpetas.add (p); guarda(); revisar(); }
void Biblioteca::quitar (const String& c) { carpetas.removeString (c); for (auto& s : todos) if (s->vivo && dentro (s->ruta, c)) { bool otraC = false; for (auto& q : carpetas) otraC |= dentro (s->ruta, q); s->vivo = otraC; } sucio = true; acomoda(); guarda(); revisar(); }
int Biblioteca::cuantos (const String& c) const { int n = 0; for (auto& s : todos) n += s->vivo && ! s->roto && dentro (s->ruta, c); return n; }
void Biblioteca::revisar() { recoge(); { const std::lock_guard<std::mutex> l (cerrojo); pedidas = carpetas; conocidos.clear(); for (auto& s : todos) if (s->vivo) conocidos[s->ruta.toStdString()] = { s->peso, s->fecha }; } otra = true; if (! isThreadRunning()) startThread (juce::Thread::Priority::low); notify(); }
void Biblioteca::run()
{
    while (! threadShouldExit())
    {
        if (! otra.exchange (false)) { wait (-1); continue; } ocupado = true; StringArray cs; std::unordered_map<std::string, std::pair<juce::int64, juce::int64>> ya; { const std::lock_guard<std::mutex> l (cerrojo); cs = pedidas; ya = conocidos; } listos = 0; total = 0;
        std::vector<std::pair<File, String>> cola; bool completo = true; for (auto& c : cs)
        {
            if (! File (c).isDirectory()) { for (auto i = ya.begin(); i != ya.end();) i = dentro (String (i->first), c) ? ya.erase (i) : std::next (i); continue; }                                  // un disco desconectado no borra nada
            for (const auto& e : juce::RangedDirectoryIterator (File (c), true, "*", File::findFiles | File::ignoreHiddenFiles)) { if (threadShouldExit() || otra) { completo = false; break; } const auto f = e.getFile(); if (! f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3") || ! sirve (f) || f.getFullPathName().contains ("__MACOSX")) continue; const auto k = f.getFullPathName().toStdString(); const auto i = ya.find (k); if (i != ya.end() && i->second.first == e.getFileSize() && std::abs (i->second.second - e.getModificationTime().toMilliseconds()) < 2500) { ya.erase (i); continue; } if (i != ya.end()) ya.erase (i); cola.push_back ({ f, c }); total = (int) cola.size(); }
        }
        if (completo && ! ya.empty()) { const std::lock_guard<std::mutex> l (cerrojo); for (auto& q : ya) idos.add (String (q.first)); }
        std::atomic<size_t> sig { 0 }; auto trabajo = [&] { juce::AudioFormatManager m; m.registerBasicFormats(); for (;;) { const size_t i = sig++; if (i >= cola.size() || threadShouldExit() || otra) return; auto s = oye (cola[i].first, m, cola[i].second); { const std::lock_guard<std::mutex> l (cerrojo); nuevos.push_back (std::move (s)); } ++listos; } };
        std::vector<std::thread> h; const int nh = std::clamp ((int) std::thread::hardware_concurrency() / 2, 1, 6); for (int i = 1; i < nh; ++i) h.emplace_back (trabajo); trabajo(); for (auto& t : h) t.join(); ocupado = false;
    }
}
bool Biblioteca::recoge()
{
    std::vector<std::unique_ptr<Sonido>> n; StringArray q; { const std::lock_guard<std::mutex> l (cerrojo); std::swap (n, nuevos); std::swap (q, idos); } if (n.empty() && q.isEmpty()) return false;
    for (auto& r : q) if (const auto i = donde.find (r.toStdString()); i != donde.end()) todos[(size_t) i->second]->vivo = false;
    for (auto& s : n) { bool en = false; for (auto& c : carpetas) en |= dentro (s->ruta, c); if (! en) continue; aplicaTuyo (*s); s->u = 0.5f; s->v = 0.5f; const auto k = s->ruta.toStdString(); if (const auto i = donde.find (k); i != donde.end()) { auto& a = todos[(size_t) i->second]; s->u = a->u; s->v = a->v; s->al = a->al; a = std::move (s); } else { donde[k] = (int) todos.size(); todos.push_back (std::move (s)); } }
    sucio = true; acomoda(); const auto t = juce::Time::getMillisecondCounter(); if (! leyendo() || t - ultima > 20000) { ultima = t; guarda(); } return true;
}

//==== su lugar en la galaxia ========================================================
static double normal (double p)                                                      // de un puesto parejo a una campana
{ p = std::clamp (p, 0.004, 0.996); const double t = std::sqrt (-2 * std::log (std::min (p, 1 - p))), x = t - (2.515517 + 0.802853 * t + 0.010328 * t * t) / (1 + 1.432788 * t + 0.189269 * t * t + 0.001308 * t * t * t); return p < 0.5 ? -x : x; }
static float azar (uint32_t h, uint32_t k) { h = (h ^ (k * 668265263u)) * 1274126177u; h ^= h >> 13; h *= 1274126177u; h ^= h >> 16; return (float) (h & 0xffffff) / 16777216.0f; }
void Biblioteca::acomoda()
{
    static const float cx[kInstr] = { 0.14f, 0.43f, 0.85f, 0.66f, 0.30f, 0.13f, 0.51f, 0.75f, 0.32f, 0.91f }, cy[kInstr] = { 0.17f, 0.17f, 0.16f, 0.35f, 0.45f, 0.65f, 0.71f, 0.64f, 0.87f, 0.86f };
    std::array<std::vector<Sonido*>, kInstr> g; std::unordered_map<uint64_t, int> h; nRep = 0; std::vector<Sonido*> orden; for (auto& s : todos) if (s->vivo && ! s->roto) orden.push_back (s.get()); std::sort (orden.begin(), orden.end(), [] (auto* a, auto* b) { return a->ruta.length() != b->ruta.length() ? a->ruta.length() < b->ruta.length() : a->ruta < b->ruta; }); for (auto* s : orden) { s->repetido = h[s->huella]++ > 0; nRep += s->repetido; g[(size_t) s->instr].push_back (s); }
    for (int c = 0; c < kInstr; ++c)
    {
        auto& l = g[(size_t) c]; if (l.empty()) continue; const double n = (double) l.size(), e = std::clamp (std::pow (n / 144, 0.16), 0.45, 1.25); std::sort (l.begin(), l.end(), [] (auto* a, auto* b) { return a->brillo != b->brillo ? a->brillo < b->brillo : a->ruta < b->ruta; }); for (size_t i = 0; i < l.size(); ++i) { l[i]->claro = (float) ((i + 0.5) / n); l[i]->x = cx[c] + (float) (normal ((i + 0.5) / n) * 0.066 * e + (azar (l[i]->semilla, 1) - 0.5) * 0.018); }
        std::sort (l.begin(), l.end(), [] (auto* a, auto* b) { const float p = a->r[3] + a->r[45] * 2 + a->loop * 1.5f, q = b->r[3] + b->r[45] * 2 + b->loop * 1.5f; return p != q ? p < q : a->ruta < b->ruta; }); for (size_t i = 0; i < l.size(); ++i) { l[i]->y = cy[c] + (float) (normal ((i + 0.5) / n) * 0.068 * e + (azar (l[i]->semilla, 2) - 0.5) * 0.018); auto dentroDe = [] (float v, float a, float b) { return v < a ? std::min (b, 2 * a - v) : v > b ? std::max (a, 2 * b - v) : v; }; l[i]->x = dentroDe (l[i]->x, 0.02f, 0.98f); l[i]->y = dentroDe (l[i]->y, 0.03f, 0.97f); }
    }
}

//==== buscar =====================================================================
float Biblioteca::distancia (const Sonido& a, const Sonido& b) const
{
    double d = 0; for (int i = 0; i < kRasgos; ++i) { const double w = i == 0 || i == 3 ? 1.4 : i >= 26 && i < 38 ? 1.0 : i == 16 || i == 19 ? 1.6 : i == 23 ? 0.4 : 0.6, q = std::clamp ((a.r[(size_t) i] - b.r[(size_t) i]) / modelo::desv[i], -4.0f, 4.0f); d += w * q * q; } return (float) (std::sqrt (d / 38) + (a.instr != b.instr) * 0.55 + (a.loop != b.loop) * 0.8);
}
std::vector<int> Biblioteca::parecidos (int de, const std::vector<int>& l, int n) const
{
    std::vector<std::pair<float, int>> d; d.reserve (l.size()); if (de < 0) { for (int i : l) { if ((int) d.size() >= n) break; d.push_back ({ 0, i }); } } else { const auto& o = *todos[(size_t) de]; for (int i : l) d.push_back ({ i == de ? -1.0f : distancia (*todos[(size_t) i], o), i }); const auto k = d.begin() + std::min (n, (int) d.size()); std::partial_sort (d.begin(), k, d.end()); d.erase (k, d.end()); } std::vector<int> r; for (auto& q : d) r.push_back (q.second); return r;
}
std::vector<int> Biblioteca::filtra (const Filtro& f) const
{
    static const std::map<String, int> sin = { { "bombo", kick }, { "kick", kick }, { "kicks", kick }, { "tarola", snare }, { "caja", snare }, { "snare", snare }, { "snares", snare }, { "clap", snare }, { "hat", hat }, { "hats", hat }, { "hihat", hat }, { "perc", perc }, { "percusion", perc }, { "drums", drums }, { "bateria", drums }, { "bajo", bass }, { "bajos", bass }, { "bass", bass }, { "voz", voz }, { "voces", voz }, { "vocal", voz }, { "vocals", voz }, { "synth", synth }, { "sinte", synth }, { "guitarra", guitarra }, { "guitar", guitarra }, { "fx", fx }, { "efecto", fx }, { "efectos", fx } };
    struct P { int t; String s; int a = 0, b = 0; }; std::vector<P> ps; auto pals = StringArray::fromTokens (f.texto, " ,", ""); for (auto& crudo : pals)                                           // t: 0 texto, 1 instrumento, 2 loop, 3 oscuro, 4 brillante, 5 corto, 6 largo, 7 tono, 8 tempo, 9 one shot
    {
        const auto t = llano (crudo.trim()); if (t.isEmpty() || t == "y" || t == "de" || t == "en" || t == "con" || t == "bpm" || t == "shot" || t == "shots") continue; if (sin.count (t)) { ps.push_back ({ 1, t, sin.at (t) }); continue; } if (t == "loop" || t == "loops") { ps.push_back ({ 2, t }); continue; } if (t == "one" || t == "oneshot" || t == "oneshots") { ps.push_back ({ 9, t }); continue; } if (t == "oscuro" || t == "oscura" || t == "oscuros" || t == "dark") { ps.push_back ({ 3, t }); continue; } if (t == "brillante" || t == "brillantes" || t == "bright") { ps.push_back ({ 4, t }); continue; } if (t == "corto" || t == "corta" || t == "short") { ps.push_back ({ 5, t }); continue; } if (t == "largo" || t == "larga" || t == "long") { ps.push_back ({ 6, t }); continue; }
        if (t.length() <= 3 && t[0] >= 'a' && t[0] <= 'g') { static const int ba[7] = { 9, 11, 0, 2, 4, 5, 7 }; int r = ba[t[0] - 'a']; String q = t.substring (1); if (q.startsWithChar ('#')) { ++r; q = q.substring (1); } else if (q.startsWithChar ('b')) { --r; q = q.substring (1); } if (q.isEmpty() || q == "m") { ps.push_back ({ 7, t, (r + 12) % 12, q == "m" ? 1 : 0 }); continue; } }
        if (t.containsOnly ("0123456789") && t.getIntValue() >= 50 && t.getIntValue() <= 220) { ps.push_back ({ 8, t, t.getIntValue() }); continue; } ps.push_back ({ 0, t });
    }
    std::vector<int> r; for (int i = 0; i < (int) todos.size(); ++i)
    {
        const auto& s = *todos[(size_t) i]; if (! s.vivo || s.roto || s.oculto != f.ocultos || (f.sinRepetir && s.repetido) || (f.tipo == 1 && s.loop) || (f.tipo == 2 && ! s.loop) || (f.instr >= 0 && s.instr != f.instr) || (f.fav && ! s.fav) || (f.raiz >= 0 && ! vaCon (s.raiz, s.modo, f.raiz, f.modo)) || (f.b1 > 0 && ! (s.bpm >= f.b0 - 0.5 && s.bpm <= f.b1 + 0.5))) continue;
        bool ok = true; for (auto& p : ps) { switch (p.t) { case 0: ok = s.busca.contains (p.s); break; case 1: ok = s.instr == p.a || s.nombre.containsIgnoreCase (p.s); break; case 2: ok = s.loop; break; case 9: ok = ! s.loop; break; case 3: ok = s.claro < 0.4f; break; case 4: ok = s.claro > 0.6f; break; case 5: ok = s.dur < 0.5; break; case 6: ok = s.dur > 1.5; break; case 7: ok = vaCon (s.raiz, s.modo, p.a, p.b); break; case 8: ok = (s.bpm > 0 && std::abs (s.bpm - p.a) <= 4) || (s.bpm == 0 && s.busca.contains (p.s)); break; default: break; } if (! ok) break; } if (ok) r.push_back (i);
    }
    return r;
}
std::array<int, kInstr> Biblioteca::conteo (const Filtro& f) const { auto q = f; q.instr = -1; std::array<int, kInstr> n {}; for (int i : filtra (q)) ++n[(size_t) todos[(size_t) i]->instr]; return n; }
}
