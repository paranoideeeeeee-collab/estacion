#include "Reaper.h"
JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wshadow-field-in-constructor", "-Wnon-virtual-dtor", "-Wzero-as-null-pointer-constant", "-Wunused-parameter")
#include <pluginterfaces/base/ftypes.h>
#include <pluginterfaces/base/funknown.h>
namespace reaper
{
using namespace Steinberg;
// Interfaz publica de REAPER (la misma que trae el ejemplo de JUCE)
class IReaperHostApplication : public FUnknown { public: virtual void* PLUGIN_API getReaperApi (CStringA) = 0; virtual void* PLUGIN_API getReaperParent (Steinberg::uint32) = 0; virtual void* PLUGIN_API reaperExtended (Steinberg::uint32, void*, void*, void*) = 0; static const FUID iid; };
DECLARE_CLASS_IID (IReaperHostApplication, 0x79655E36, 0x77EE4267, 0xA573FEF7, 0x4912C27C)
DEF_CLASS_IID (IReaperHostApplication)
}
JUCE_END_IGNORE_WARNINGS_GCC_LIKE
using Host = reaper::IReaperHostApplication;

ReaperTrack::~ReaperTrack() { release(); if (host != nullptr) static_cast<Host*> (host)->release(); }
void ReaperTrack::setIHostApplication (Steinberg::FUnknown* p)
{
    release(); if (host != nullptr) { static_cast<Host*> (host)->release(); host = nullptr; } if (p == nullptr) return; void* o = nullptr; if (p->queryInterface (Host::iid, &o) == Steinberg::kResultOk && o != nullptr) { host = o; load(); }
}
void* ReaperTrack::get (const char* n) { return fakeApi != nullptr ? fakeApi (n) : host != nullptr ? static_cast<Host*> (host)->getReaperApi (n) : nullptr; }
void* ReaperTrack::parent() { return fakeApi != nullptr ? fakeTrack : host != nullptr ? static_cast<Host*> (host)->getReaperParent (1) : nullptr; }
template <class F> static void bind (F& f, void* p) { f = reinterpret_cast<F> (p); }
void ReaperTrack::load() { bind (create, get ("CreateTrackAudioAccessor")); bind (destroy, get ("DestroyAudioAccessor")); bind (samples_, get ("GetAudioAccessorSamples")); bind (start, get ("GetAudioAccessorStartTime")); bind (end, get ("GetAudioAccessorEndTime")); bind (stateChanged, get ("AudioAccessorStateChanged")); bind (update, get ("AudioAccessorUpdate")); }
void ReaperTrack::release() { if (accessor != nullptr && destroy != nullptr) destroy (accessor); accessor = nullptr; onTrack = nullptr; }
bool ReaperTrack::available()
{
    if (create == nullptr || destroy == nullptr || samples_ == nullptr || end == nullptr) return false; void* t = parent(); if (t == nullptr) { release(); return false; } if (t != onTrack || accessor == nullptr) { release(); accessor = create (t); onTrack = accessor != nullptr ? t : nullptr; } return accessor != nullptr;
}
bool ReaperTrack::changed() { if (! available() || stateChanged == nullptr) return false; if (! stateChanged (accessor)) return false; if (update != nullptr) update (accessor); else release(); return true; }
double ReaperTrack::length() { return available() ? juce::jlimit (0.0, 7200.0, end (accessor)) : 0.0; }
int ReaperTrack::read (double sec, double rate, int n, float* mono)
{
    if (! available() || n <= 0) return -1; tmp.assign ((size_t) n * 2, 0.0); const int r = samples_ (accessor, juce::roundToInt (rate), 2, sec, n, tmp.data()); if (r < 0) return -1; for (int i = 0; i < n; ++i) { const double v = r == 0 ? 0.0 : 0.5 * (tmp[(size_t) i * 2] + tmp[(size_t) i * 2 + 1]); mono[i] = std::isfinite (v) ? (float) v : 0.0f; } return r;
}
