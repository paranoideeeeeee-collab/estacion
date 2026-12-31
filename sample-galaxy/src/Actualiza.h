#pragma once
#include <atomic>
#include <functional>
#include <juce_cryptography/juce_cryptography.h>
#include <juce_events/juce_events.h>

// Busca en el repositorio si hay un motor mas nuevo, lo baja y lo deja listo para la proxima vez que se abra.
namespace galaxia
{
#ifndef GALAXY_FUENTE
 #define GALAXY_FUENTE "https://raw.githubusercontent.com/paranoideeeeeee-collab/estacion/main/sample-galaxy/actualizacion/"
#endif
class Actualiza : private juce::Thread
{
public:
    explicit Actualiza (juce::File carpetaMotores) : juce::Thread ("Actualiza"), motores (std::move (carpetaMotores)) {} ~Actualiza() override { signalThreadShouldExit(); notify(); stopThread (15000); }
    void empieza() { if (motores != juce::File()) startThread (juce::Thread::Priority::low); } void busca() { pide = true; notify(); } enum Estado { quieto, buscando, bajando, lista, alDia, sinRed }; Estado estado() const { return (Estado) est.load(); } float avance() const { return va.load(); } juce::String version() const { const juce::ScopedLock l (c); return ver; } juce::String novedad() const { const juce::ScopedLock l (c); return nuevo; }
    static bool mayor (const juce::String& a, const juce::String& b) { auto p = juce::StringArray::fromTokens (a, ".", {}), q = juce::StringArray::fromTokens (b, ".", {}); for (int i = 0; i < 4; ++i) if (p[i].getIntValue() != q[i].getIntValue()) return p[i].getIntValue() > q[i].getIntValue(); return false; }
    static juce::String sha (const juce::File& f) { juce::FileInputStream i (f); return i.openedOk() ? juce::SHA256 (i).toHexString().toLowerCase() : juce::String(); }
private:
    std::unique_ptr<juce::InputStream> trae (const juce::String& n) const { int cod = 0; auto in = juce::URL (juce::String (GALAXY_FUENTE) + n).createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (9000).withNumRedirectsToFollow (3).withStatusCode (&cod)); return in && cod == 200 ? std::move (in) : nullptr; }
    void run() override { wait (3000); while (! threadShouldExit()) { pide = false; revisa(); for (int i = 0; i < 6 * 3600 && ! pide && ! threadShouldExit(); i += 60) wait (60000); } }
    void revisa()
    {
        if (est == lista) return; est = buscando; auto in = trae ("version.json?t=" + juce::String (juce::Time::currentTimeMillis() / 60000)); if (! in) { est = sinRed; return; } juce::MemoryOutputStream m; m.writeFromInputStream (*in, 20000); const auto j = juce::JSON::parse (m.toUTF8()); const juce::String v = j["version"].toString(), zip = j["archivo"].toString(), h = j["sha256"].toString().toLowerCase(), hd = j["motor_sha256"].toString().toLowerCase(); const juce::int64 peso = (juce::int64) j["peso"];
        auto sana = [] (const juce::String& s) { return s.length() == 64 && s.containsOnly ("0123456789abcdef"); }; if (v.isEmpty() || v.length() > 12 || ! v.containsOnly ("0123456789.") || ! mayor (v, GALAXY_VERSION)) { est = v.isEmpty() ? sinRed : alDia; return; } if (! zip.endsWith (".zip") || ! zip.containsOnly ("abcdefghijklmnopqrstuvwxyz0123456789.-") || ! sana (h) || ! sana (hd) || peso < 1000 || peso > 80 << 20) { est = alDia; return; }
        { const juce::ScopedLock l (c); ver = v; nuevo = j["nuevo"].toString().substring (0, 160); } const auto d = motores.getChildFile (v); if (d.getChildFile ("listo").existsAsFile()) { if (sha (d.getChildFile ("galaxia.dll")) == hd) { est = d.getChildFile ("intentos").loadFileAsString().getIntValue() >= 2 ? alDia : lista; return; } d.deleteRecursively(); }
        est = bajando; va = 0; const auto p = motores.getChildFile ("baja.zip"); motores.createDirectory(); p.deleteFile(); { auto z = trae (zip); juce::FileOutputStream o (p); if (! z || ! o.openedOk()) { est = sinRed; return; } juce::HeapBlock<char> b (65536); juce::int64 k = 0; while (k <= peso && ! threadShouldExit()) { const int n = z->read (b, 65536); if (n <= 0) break; if (! o.write (b, (size_t) n)) break; k += n; va = (float) k / (float) peso; } o.flush(); }
        if (threadShouldExit() || p.getSize() != peso || sha (p) != h) { p.deleteFile(); est = sinRed; return; } d.createDirectory(); const auto dll = d.getChildFile ("galaxia.dll"); { juce::ZipFile z (p); const int i = z.getIndexOfFileName ("galaxia.dll"); std::unique_ptr<juce::InputStream> q (i >= 0 ? z.createStreamForEntry (i) : nullptr); dll.deleteFile(); juce::FileOutputStream o (dll); if (q && o.openedOk()) o.writeFromInputStream (*q, 200 << 20); } p.deleteFile(); if (sha (dll) != hd) { d.deleteRecursively(); est = sinRed; return; } d.getChildFile ("listo").replaceWithText ("1"); est = lista;
    }
    juce::File motores; std::atomic<int> est { quieto }; std::atomic<float> va { 0 }; std::atomic<bool> pide { false }; mutable juce::CriticalSection c; juce::String ver, nuevo;
};
}
