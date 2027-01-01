#include "Captura.h"
#if JUCE_WINDOWS
 #define INITGUID
 #include <windows.h>
 #include <mmdeviceapi.h>
 #include <audioclient.h>
 #include <ksmedia.h>
#endif
namespace galaxia
{
#if JUCE_WINDOWS
template <class T> struct Com { T* p = nullptr; ~Com() { if (p) p->Release(); } T** operator&() { return &p; } T* operator->() const { return p; } explicit operator bool() const { return p != nullptr; } };
static const CLSID kEnum = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } }; static const IID kIEnum = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } }, kICli = { 0x1CB9AD4C, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } }, kICap = { 0xC8ADBD64, 0xE71E, 0x48A0, { 0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17 } }, kIRen = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } }; static const GUID kFlot = { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
void Captura::run()
{
    const HRESULT co = CoInitializeEx (nullptr, COINIT_MULTITHREADED);
    { WAVEFORMATEX* f = nullptr; [&]
    {
        const bool m = mic; Com<IMMDeviceEnumerator> en; Com<IMMDevice> d; if (FAILED (CoCreateInstance (kEnum, nullptr, CLSCTX_ALL, kIEnum, (void**) &en)) || FAILED (en->GetDefaultAudioEndpoint (m ? eCapture : eRender, eConsole, &d))) { err = sinAparato; return; }
        Com<IAudioClient> cl; HRESULT h = S_OK; struct Anota { HRESULT& h; std::atomic<int>& o; ~Anota() { if (FAILED (h)) o = (int) h; } } anota { h, hr }; h = d->Activate (kICli, CLSCTX_ALL, nullptr, (void**) &cl); if (h == E_ACCESSDENIED) { err = sinPermiso; return; } if (FAILED (h) || FAILED (h = cl->GetMixFormat (&f))) { err = fallo; return; } h = cl->Initialize (AUDCLNT_SHAREMODE_SHARED, m ? 0 : AUDCLNT_STREAMFLAGS_LOOPBACK, 2000000, 0, f, nullptr); if (h == E_ACCESSDENIED) { err = sinPermiso; return; } if (FAILED (h)) { err = fallo; return; } Com<IAudioCaptureClient> cap; if (FAILED (h = cl->GetService (kICap, (void**) &cap))) { err = fallo; return; }
        const int ch = f->nChannels, by = f->wBitsPerSample / 8, fr = (int) f->nSamplesPerSec; bool flot = f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT; if (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE) flot = IsEqualGUID (reinterpret_cast<WAVEFORMATEXTENSIBLE*> (f)->SubFormat, kFlot) != 0; if (ch < 1 || by < 2 || by > 4 || (flot && by != 4)) { err = fallo; return; }
        // cuando no suena nada, Windows deja de entregar audio. Un silencio propio lo mantiene despierto y el tiempo corre parejo.
        Com<IAudioClient> si; Com<IAudioRenderClient> re; UINT32 tam = 0; if (! m && SUCCEEDED (d->Activate (kICli, CLSCTX_ALL, nullptr, (void**) &si)) && SUCCEEDED (si->Initialize (AUDCLNT_SHAREMODE_SHARED, 0, 2000000, 0, f, nullptr)) && SUCCEEDED (si->GetBufferSize (&tam)) && SUCCEEDED (si->GetService (kIRen, (void**) &re))) { BYTE* q = nullptr; if (SUCCEEDED (re->GetBuffer (tam, &q))) re->ReleaseBuffer (tam, AUDCLNT_BUFFERFLAGS_SILENT); si->Start(); }
        if (FAILED (h = cl->Start())) { err = fallo; return; } frec = fr; vivo = true; std::vector<float> a, b;
        while (! threadShouldExit())
        {
            if (re) { UINT32 pad = 0; BYTE* q = nullptr; if (SUCCEEDED (si->GetCurrentPadding (&pad)) && pad < tam && SUCCEEDED (re->GetBuffer (tam - pad, &q))) re->ReleaseBuffer (tam - pad, AUDCLNT_BUFFERFLAGS_SILENT); }
            UINT32 pk = 0; h = cap->GetNextPacketSize (&pk); while (SUCCEEDED (h) && pk > 0)
            {
                BYTE* p = nullptr; UINT32 n = 0; DWORD fl = 0; h = cap->GetBuffer (&p, &n, &fl, nullptr, nullptr); if (FAILED (h)) break; a.resize (n); b.resize (n); const bool mudo = (fl & AUDCLNT_BUFFERFLAGS_SILENT) != 0 || p == nullptr; for (UINT32 i = 0; i < n; ++i) for (int k = 0; k < 2; ++k) { float v = 0; if (! mudo) { const BYTE* q = p + (i * (UINT32) ch + (UINT32) std::min (k, ch - 1)) * (UINT32) by; if (flot) std::memcpy (&v, q, 4); else if (by == 2) v = (float) *reinterpret_cast<const int16_t*> (q) / 32768.0f; else if (by == 3) v = (float) ((int32_t) ((uint32_t) q[0] << 8 | (uint32_t) q[1] << 16 | (uint32_t) q[2] << 24)) / 2147483648.0f; else v = (float) ((double) *reinterpret_cast<const int32_t*> (q) / 2147483648.0); } (k ? b : a)[i] = std::isfinite (v) ? v : 0; } cap->ReleaseBuffer (n); const float* o[2] = { a.data(), b.data() }; mete (o, 2, (int) n, fr); h = cap->GetNextPacketSize (&pk);
            }
            if (FAILED (h)) { err = fallo; break; } wait (8);          // cambiaron de audifonos o apagaron la interfaz
        }
        cl->Stop(); if (si) si->Stop();
    }(); if (f) CoTaskMemFree (f); }
    vivo = false; if (SUCCEEDED (co)) CoUninitialize();
}
#else
void Captura::run() { while (! threadShouldExit()) wait (50); }
#endif
}
