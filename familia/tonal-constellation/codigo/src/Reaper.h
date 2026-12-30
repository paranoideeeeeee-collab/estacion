// Si el plugin esta en REAPER, le pide el audio de su pista para no tener que darle play. En cualquier otro programa no hace nada.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class ReaperTrack : public juce::VST3ClientExtensions
{
public:
    ~ReaperTrack() override; void setIHostApplication (Steinberg::FUnknown*) override;
    // todo esto se llama desde el hilo de la ventana
    bool available(); bool changed();                                              // changed: se movio, corto o cambio algo en la pista
    double length();                                                               // en segundos del proyecto; 0 si no hay nada
    int read (double sec, double rate, int samples, float* mono);                  // 1: hay audio, 0: silencio, -1: no se pudo
    // para las pruebas
    void useForTests (void* (*api) (const char*), void* track) { fakeApi = api; fakeTrack = track; load(); }
private:
    void load(); void* get (const char*); void* parent(); void release(); void* host = nullptr; void* (*fakeApi) (const char*) = nullptr; void* fakeTrack = nullptr; void* accessor = nullptr; void* onTrack = nullptr; std::vector<double> tmp;
    void* (*create) (void*) = nullptr; void (*destroy) (void*) = nullptr; int (*samples_) (void*, int, int, double, int, double*) = nullptr; double (*start) (void*) = nullptr; double (*end) (void*) = nullptr; bool (*stateChanged) (void*) = nullptr; void (*update) (void*) = nullptr;
};
