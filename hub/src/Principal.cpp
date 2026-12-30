#include "Ventana.h"
#include "BinaryData.h"
#ifndef FIRMAMENT_FUENTE
 #define FIRMAMENT_FUENTE "https://raw.githubusercontent.com/paranoideeeeeee-collab/estacion/main/"
#endif
using namespace firmament;
static File datos()
{
   #if JUCE_WINDOWS
    const auto d = File::getSpecialLocation (File::windowsLocalAppData);
   #else
    const auto d = File::getSpecialLocation (File::userApplicationDataDirectory);
   #endif
    const auto f = d.getChildFile ("Firmament"), antes = d.getChildFile ("Estacion"); static bool ya = false; if (! ya) { ya = true; if (! f.exists() && antes.isDirectory()) if (! antes.moveFileTo (f)) antes.copyDirectoryTo (f); } return f;       // antes se llamaba Estacion: conserva lo que ya sabia
}
struct App : juce::JUCEApplication
{
    const String getApplicationName() override { return "Firmament"; } const String getApplicationVersion() override { return FIRMAMENT_VERSION; } bool moreThanOneInstanceAllowed() override { return getCommandLineParameters().contains ("--hacer"); }
    void initialise (const String&) override
    {
        const auto a = getCommandLineParameterArray(); if (const int i = a.indexOf ("--hacer"); i >= 0) { setApplicationReturnValue (i + 1 < a.size() && File::isAbsolutePath (a[i + 1].unquoted()) ? modoAyudante (File (a[i + 1].unquoted())) : 1); quit(); return; }
        File::getSpecialLocation (File::currentExecutableFile).getSiblingFile ("Firmament.viejo").deleteFile(); nucleo = std::make_unique<Nucleo> (FIRMAMENT_FUENTE, datos(), Nucleo::vst3DeFabrica()); ventana = std::make_unique<V> (*nucleo);
    }
    void shutdown() override { ventana = nullptr; nucleo = nullptr; } void systemRequestedQuit() override { quit(); } void anotherInstanceStarted (const String&) override { if (ventana) ventana->toFront (true); }
    struct V : juce::DocumentWindow
    {
        explicit V (Nucleo& n) : juce::DocumentWindow ("Firmament", juce::Colours::white, allButtons)
        { setUsingNativeTitleBar (true); auto* p = new Panel (n, datos()); setContentOwned (p, true); if (auto* peer = getPeer()) peer->setIcon (juce::ImageFileFormat::loadFrom (BinaryData::icono_png, BinaryData::icono_pngSize)); setResizable (true, false); setResizeLimits (760, 520, 6000, 4000); centreWithSize (getWidth(), getHeight()); setVisible (true); centreWithSize (getWidth(), getHeight()); if (Panel::yaInstalada()) Panel::quitarEstacion(); else if (Panel::veniaDeEstacion() || Panel::casa().existsAsFile()) p->instalarme(); p->buscar(); }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<Nucleo> nucleo; std::unique_ptr<V> ventana;
};
START_JUCE_APPLICATION (App)
