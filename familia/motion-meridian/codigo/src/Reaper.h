#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <functional>
#include <vector>

// En REAPER un efecto solo recibe MIDI si su pista lo recibe. Aqui el plugin le pregunta directo a REAPER que acaba de llegar de los controladores,
// asi que MIDI Learn funciona en cualquier pista. En otros DAW esto se queda callado y todo sigue por la pista. No usa nada mas de REAPER.
namespace firmament
{
class Oido : public juce::VST3ClientExtensions, private juce::Timer
{
public:
    using Reciente = int (*) (int cual, char* datos, int* largo, int* cuando, int* aparato, double* lugar, int* vuelta);      // MIDI_GetRecentInputEvent, desde REAPER 6.41
    std::function<void (int estado, int uno, int dos)> llega; std::function<void()> cada;
    ~Oido() override { stopTimer(); }
    bool vivo() const { return dame != nullptr; }
    void conecta (Reciente f) { dame = f; if (dame == nullptr) { stopTimer(); return; } char d[16]; ultimo = pide (0, d); startTimerHz (60); }          // lo que ya habia no cuenta
    void setIHostApplication (Steinberg::FUnknown* h) override
    {
        if (h == nullptr) return; void* q = nullptr; auto* f = reinterpret_cast<Base*> (h); if (f->queryInterface (quien(), &q) != 0 || q == nullptr) return;
        auto* r = static_cast<Base*> (q); auto* fn = r->getReaperApi ("MIDI_GetRecentInputEvent"); r->release(); if (fn != nullptr) conecta (reinterpret_cast<Reciente> (fn));
    }
    void lee()
    {
        if (dame == nullptr) return; char d[16]; const int nuevo = pide (0, d); if (nuevo != 0 && nuevo != ultimo) { struct Ev { int a, b, c; }; std::vector<Ev> l; for (int i = 0, s = nuevo; i < 256 && s != 0 && s != ultimo; ++i) { if (largo >= 2) l.push_back ({ (juce::uint8) d[0], (juce::uint8) d[1], largo > 2 ? (juce::uint8) d[2] : 0 }); s = pide (i + 1, d); } ultimo = nuevo; if (llega) for (size_t i = l.size(); i-- > 0;) llega (l[i].a, l[i].b, l[i].c); } if (cada) cada();
    }

private:
   #if JUCE_WINDOWS
    #define FIRMAMENT_LLAMA __stdcall
   #else
    #define FIRMAMENT_LLAMA
   #endif
    struct Base { virtual juce::int32 FIRMAMENT_LLAMA queryInterface (const char*, void**) = 0; virtual juce::uint32 FIRMAMENT_LLAMA addRef() = 0; virtual juce::uint32 FIRMAMENT_LLAMA release() = 0; virtual void* FIRMAMENT_LLAMA getReaperApi (const char*) = 0; virtual void* FIRMAMENT_LLAMA getReaperParent (juce::uint32) = 0; virtual void* FIRMAMENT_LLAMA reaperExtended (juce::uint32, void*, void*, void*) = 0; };
    static const char* quien()                                                        // IReaperHostApplication
    {
       #if JUCE_WINDOWS
        static const unsigned char u[16] = { 0x36, 0x5E, 0x65, 0x79, 0xEE, 0x77, 0x67, 0x42, 0xA5, 0x73, 0xFE, 0xF7, 0x49, 0x12, 0xC2, 0x7C };
       #else
        static const unsigned char u[16] = { 0x79, 0x65, 0x5E, 0x36, 0x77, 0xEE, 0x42, 0x67, 0xA5, 0x73, 0xFE, 0xF7, 0x49, 0x12, 0xC2, 0x7C };
       #endif
        return reinterpret_cast<const char*> (u);
    }
    int pide (int i, char* d) { largo = 16; int t = 0, a = 0, v = 0; double p = 0; return dame (i, d, &largo, &t, &a, &p, &v); }
    void timerCallback() override { lee(); } Reciente dame = nullptr; int ultimo = 0, largo = 0;
};
}
