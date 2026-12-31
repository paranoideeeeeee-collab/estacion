#include "Ventana.h"
#include "BinaryData.h"
#if JUCE_WINDOWS
 #include <windows.h>
#endif
using namespace galaxia;
static juce::File ejecutable, motores; static int modo = 0;                             // 0 abrir, 1 instalar, 2 quitar

//==== instalar en Windows ===========================================================
#if JUCE_WINDOWS
namespace instala
{
static juce::File casa() { return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("Programs").getChildFile ("Sample Galaxy"); } static juce::File exe() { return casa().getChildFile ("Sample Galaxy.exe"); }
static juce::File inicio() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Microsoft/Windows/Start Menu/Programs/Sample Galaxy.lnk"); } static juce::File escritorio() { return juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile ("Sample Galaxy.lnk"); }
static const juce::String llave ("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Sample Galaxy\\");
static bool lanza (const juce::File& f, const juce::String& args) { return f.startAsProcess (args); }
static juce::String pon (const juce::File& dll, bool icono)                             // regresa vacio si salio bien
{
    if (casa().createDirectory().failed()) return U ("Windows no me dejó crear la carpeta del programa."); const auto x = exe(); if (x.existsAsFile()) { const auto v = x.getSiblingFile ("anterior.viejo"); v.deleteFile(); if (! x.moveFileTo (v)) return U ("Cierra Sample Galaxy y vuelve a intentar."); }          // un programa abierto no se puede pisar, pero si renombrar
    if (! ejecutable.copyFileTo (x) || x.getSize() != ejecutable.getSize()) { x.getSiblingFile ("anterior.viejo").moveFileTo (x); return U ("No se pudo copiar el programa. Revisa que haya espacio."); } const auto d = casa().getChildFile ("motor").getChildFile (GALAXY_VERSION); d.createDirectory(); if (! dll.copyFileTo (d.getChildFile ("galaxia.dll")) && ! d.getChildFile ("galaxia.dll").existsAsFile()) return U ("No se pudo copiar el motor."); d.getChildFile ("listo").replaceWithText ("1"); d.getChildFile ("intentos").deleteFile(); x.getSiblingFile ("anterior.viejo").deleteFile();
    inicio().getParentDirectory().createDirectory(); x.createShortcut ("Tus samples en una galaxia", inicio()); if (icono) x.createShortcut ("Tus samples en una galaxia", escritorio()); using R = juce::WindowsRegistry; R::setValue (llave + "DisplayName", juce::String ("Sample Galaxy")); R::setValue (llave + "DisplayVersion", juce::String (GALAXY_VERSION)); R::setValue (llave + "Publisher", juce::String ("Paranoide")); R::setValue (llave + "DisplayIcon", x.getFullPathName()); R::setValue (llave + "InstallLocation", casa().getFullPathName()); R::setValue (llave + "UninstallString", "\"" + x.getFullPathName() + "\" --quitar"); R::setValue (llave + "NoModify", (juce::uint32) 1); R::setValue (llave + "NoRepair", (juce::uint32) 1); R::setValue (llave + "EstimatedSize", (juce::uint32) ((x.getSize() + dll.getSize()) / 1024)); return {};
}
static juce::String quita()                                                          // corre desde una copia en la carpeta temporal, asi puede borrar todo lo instalado
{
    const auto x = exe(); for (int i = 0; i < 12 && x.existsAsFile() && ! x.deleteFile(); ++i) juce::Thread::sleep (250); if (x.existsAsFile()) return U ("Cierra Sample Galaxy y vuelve a intentar."); inicio().deleteFile(); escritorio().deleteFile(); juce::WindowsRegistry::deleteKey (llave.dropLastCharacters (1)); casa().deleteRecursively(); return {};          // tus favoritos viven en otra carpeta: no se tocan
}
}
#endif

struct Asistente : juce::Component, private juce::Timer                                 // la ventanita de instalar o quitar
{
    explicit Asistente (bool quitar) : q (quitar) { setSize (440, q ? 300 : 420); setOpaque (true); startTimerHz (60); }
    void timerCallback() override { const float dt = 1 / 60.0f; t += dt; prog = hacia (prog, meta, dt, 3.2f); h = hacia (h, sobre == 1 ? 1.0f : 0.0f, dt, 14); a = hacia (a, abajo == 1 ? 1.0f : 0.0f, dt, 26); pal = hacia (pal, icono ? 1.0f : 0.0f, dt, 14); if (est == 1 && prog > 0.90f && ! hecho) { hecho = true; error = onHaz ? onHaz (icono) : juce::String(); est = error.isEmpty() ? 2 : 3; meta = error.isEmpty() ? 1.0f : 0.0f; } repaint(); }
    RF boton() const { return RF (180, 46).withCentre ({ 220, (float) getHeight() - 52 }); } RF marca() const { return { 120, 298, 200, 30 }; } RF tacha() const { return { 398, 10, 32, 32 }; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (galaxia::tm.fondo); g.setColour (juce::Colours::black.withAlpha (0.16f)); g.drawRect (getLocalBounds(), 1); traza (g, "M4 4l8 8M12 4l-8 8", tacha().withSizeKeepingCentre (15, 15), galaxia::tm.tinta.withAlpha (sobre == 2 ? 1.0f : 0.55f), 1.4f); const char* const tit = q ? "¿Quitar Sample Galaxy?" : est == 2 ? "¡Listo!" : "Sample Galaxy";
        if (! q) { const RF p (24, 48, 392, 178); g.setColour (Colour (0xff101011)); g.fillRoundedRectangle (p, 20); juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (p.toNearestInt()); for (int k = 0; k < 420; ++k) { const auto z = (uint32_t) k; const float u = std::pow (azar (z, 2), 0.8f), r = 0.10f + 0.9f * u, an = (float) (k & 1) * 3.14159f + std::log (r / 0.10f) * 2.0f + (azar (z, 3) + azar (z, 4) - 1) * 0.55f + (float) t * 0.12f, X = std::cos (an) * r * 170, Y = std::sin (an) * r * 78; const PF c (220 + X * 0.96f - Y * 0.25f, 137 + X * -0.20f + Y * 0.96f); const bool on = est >= 1 && u <= prog; const float d = 1.5f + 2.6f * std::pow (azar (z, 5), 3.0f); g.setColour ((on ? Colour (0xffff6326) : Colour (0xfff3f0ea)).withAlpha (1.0f - 0.65f * r)); g.fillEllipse (RF (d, d).withCentre (c)); } }
        const float y = q ? 58.0f : 240.0f; letrero (g, le.de (2, 21), galaxia::tm.tinta, U (tit), { 20, y, 400, 28 }); juce::String s = q && est == 3 ? error : q ? U ("Tus favoritos y tus cambios se quedan guardados,\npor si lo vuelves a instalar. Tus samples no se tocan.") : est == 2 ? U ("Ya está en tu menú Inicio.") : est == 3 ? error : est == 1 ? U ("Instalando…") : hayOtra ? U ("Se actualiza a la ") + GALAXY_VERSION + U (" y conserva tus favoritos.") : U ("Versión ") + GALAXY_VERSION; if (q && est == 2) s = U ("Ya se quitó."); g.setFont (le.de (0, 13)); g.setColour (est == 3 ? galaxia::tm.naranja.darker (0.2f) : galaxia::tm.gris); g.drawFittedText (s, RF (20, y + 32, 400, q ? 44.0f : 20.0f).toNearestInt(), J::centred, 3, 1.0f);
        if (! q && est == 0) { const auto m = marca(); letrero (g, le.de (1, 13), galaxia::tm.tinta, U ("Ícono en el escritorio"), m, J::centredLeft); const RF k (m.getRight() - 40, m.getCentreY() - 11, 40, 22); g.setColour (galaxia::tm.tinta.withAlpha (0.16f + 0.84f * pal)); g.fillRoundedRectangle (k, 11); g.setColour (juce::Colours::white.interpolatedWith (galaxia::tm.naranja, pal)); g.fillEllipse (k.getX() + 2 + 18 * pal, k.getY() + 2, 18, 18); }
        if (est != 1) { const auto b = boton().translated (0, -2 * h + 2.5f * a).reduced (a, a); sombra (g, b, 16, 7 + 5 * h, 0.2f); g.setGradientFill ({ galaxia::tm.naranja.brighter (0.12f + 0.08f * h), 0, b.getY(), galaxia::tm.naranja, 0, b.getBottom(), false }); g.fillRoundedRectangle (b, 16); letrero (g, le.de (2, 14.5f), Colour (0xff171717), q ? (est == 2 ? "Cerrar" : est == 3 ? "Reintentar" : "Quitar") : est == 2 ? "Abrir" : est == 3 ? "Reintentar" : hayOtra ? "Actualizar" : "Instalar", b); }
    }
    int en (PF p) const { return est != 1 && boton().contains (p) ? 1 : tacha().contains (p) ? 2 : ! q && est == 0 && marca().expanded (8, 4).contains (p) ? 3 : 0; } void mouseMove (const juce::MouseEvent& e) override { sobre = en (e.position); setMouseCursor (sobre ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& e) override { abajo = en (e.position); if (abajo == 3) icono = ! icono; if (! abajo) jala.startDraggingComponent (getTopLevelComponent(), e.getEventRelativeTo (getTopLevelComponent())); } void mouseDrag (const juce::MouseEvent& e) override { if (! abajo) jala.dragComponent (getTopLevelComponent(), e.getEventRelativeTo (getTopLevelComponent()), nullptr); }
    void mouseUp (const juce::MouseEvent& e) override { const int b = abajo; abajo = 0; if (b != en (e.position)) return; if (b == 2) { if (onFin) onFin (false); } else if (b == 1) { if (est == 2) { if (onFin) onFin (! q); } else if (q) { error = onHaz ? onHaz (false) : juce::String(); est = error.isEmpty() ? 2 : 3; } else { est = 1; meta = 1; prog = 0; hecho = false; } } }
    std::function<juce::String (bool)> onHaz; std::function<void (bool)> onFin; Letra le; bool q, icono = true, hecho = false, hayOtra = false; double t = 0; float prog = 0, meta = 0, h = 0, a = 0, pal = 1; int est = 0, sobre = 0, abajo = 0; juce::String error; juce::ComponentDragger jala;          // est: 0 pregunta, 1 trabaja, 2 listo, 3 fallo
};

struct SinMarco : juce::LookAndFeel_V4 { void drawResizableFrame (juce::Graphics&, int, int, const juce::BorderSize<int>&) override {} void drawResizableWindowBorder (juce::Graphics&, int, int, const juce::BorderSize<int>&, juce::ResizableWindow&) override {} };
struct App : juce::JUCEApplication
{
    const juce::String getApplicationName() override { return "Sample Galaxy"; } const juce::String getApplicationVersion() override { return GALAXY_VERSION; } bool moreThanOneInstanceAllowed() override { return modo != 0; }
    static juce::File casa() { return juce::File::getSpecialLocation (
       #if JUCE_WINDOWS
        juce::File::windowsLocalAppData
       #else
        juce::File::userApplicationDataDirectory
       #endif
        ).getChildFile ("Firmament").getChildFile ("Sample Galaxy"); }          // la misma carpeta de siempre: aqui viven tus favoritos y tus cambios
    void initialise (const juce::String&) override
    {
       #if JUCE_WINDOWS
        if (modo != 0) { galaxia::tm.pon (true); auto* s = new Asistente (modo == 2); s->hayOtra = instala::exe().existsAsFile(); s->onHaz = [] (bool i) { if (modo == 2) return instala::quita(); return instala::pon (motores, i); }; s->onFin = [] (bool abre) { if (abre) instala::lanza (instala::exe(), {}); quit(); }; a = std::make_unique<A> (s); return; }
       #endif
        v = std::make_unique<V>();
    }
    SinMarco marco; App() { juce::LookAndFeel::setDefaultLookAndFeel (&marco); } ~App() override { juce::LookAndFeel::setDefaultLookAndFeel (nullptr); }
    void shutdown() override { v = nullptr; a = nullptr; } void systemRequestedQuit() override { quit(); } void anotherInstanceStarted (const juce::String&) override { if (v) { v->setMinimised (false); v->toFront (true); } }
    struct A : juce::DocumentWindow { explicit A (Asistente* s) : juce::DocumentWindow ("Sample Galaxy", juce::Colours::white, 0) { setUsingNativeTitleBar (false); setTitleBarHeight (0); setContentOwned (s, true); if (auto* q = getPeer()) q->setIcon (juce::ImageFileFormat::loadFrom (BinaryData::icono_png, BinaryData::icono_pngSize)); centreWithSize (getWidth(), getHeight()); setVisible (true); toFront (true); } juce::BorderSize<int> getBorderThickness() override { return {}; } juce::BorderSize<int> getContentComponentBorder() override { return {}; } void closeButtonPressed() override { quit(); } };
    struct V : juce::DocumentWindow, private juce::Timer
    {
        V() : juce::DocumentWindow ("Sample Galaxy", juce::Colours::white, allButtons)
        {
            setUsingNativeTitleBar (false); setTitleBarHeight (0); p = new Panel (casa(), true, motores.getParentDirectory().getParentDirectory()); setContentOwned (p, true); if (auto* q = getPeer()) q->setIcon (juce::ImageFileFormat::loadFrom (BinaryData::icono_png, BinaryData::icono_pngSize)); setResizable (true, false); limites(); p->onMedida = [this] { cambia(); }; p->onMin = [this] { setMinimised (true); }; p->onMax = [this] { grande (! grande_); }; p->onCierra = [] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }; p->onReinicia = [] { ejecutable.startAsProcess ("--espera " + juce::String (pid())); juce::JUCEApplication::getInstance()->systemRequestedQuit(); };
            const auto a = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea; centreWithSize (std::min (getWidth(), a.getWidth()), std::min (getHeight(), a.getHeight() - 10)); if (p->aj.hasProperty ("x2")) { const juce::Point<int> q (p->aj["x2"], p->aj["y2"]); for (auto& d : juce::Desktop::getInstance().getDisplays().displays) if (d.userArea.reduced (20).contains (q + juce::Point<int> (60, 20))) setTopLeftPosition (q); }
            const bool g = p->aj.getProperty ("grande", false); p->aj.setProperty ("grande", false, nullptr); setAlwaysOnTop (p->chico); setVisible (true); if (g && ! p->chico) grande (true); p->grabKeyboardFocus(); startTimer (6000);
        }
        ~V() override { stopTimer(); const auto b = grande_ ? antes : getBounds(); p->aj.setProperty ("x2", b.getX(), nullptr); p->aj.setProperty ("y2", b.getY(), nullptr); clearContentComponent(); }
        void timerCallback() override { stopTimer(); motores.getSiblingFile ("intentos").deleteFile(); for (auto& d : juce::File::getSpecialLocation (juce::File::tempDirectory).findChildFiles (juce::File::findDirectories, false, "Sample Galaxy *")) if (d.getChildFile ("galaxia.dll").existsAsFile()) d.deleteRecursively();          // lo que dejo el instalador
           #if JUCE_WINDOWS
            if (juce::WindowsRegistry::valueExists (instala::llave + "DisplayVersion")) juce::WindowsRegistry::setValue (instala::llave + "DisplayVersion", juce::String (GALAXY_VERSION));
           #endif
            for (auto& d : motores.getParentDirectory().getParentDirectory().findChildFiles (juce::File::findDirectories, false)) if (d.getFileName().containsOnly ("0123456789.") && Actualiza::mayor (GALAXY_VERSION, d.getFileName())) d.deleteRecursively(); }          // ya abrio bien: se da por buena y se borran los motores viejos
        static int pid() {
           #if JUCE_WINDOWS
            return (int) GetCurrentProcessId();
           #else
            return 0;
           #endif
        }
        juce::BorderSize<int> getBorderThickness() override { return juce::BorderSize<int> (grande_ ? 0 : 5); } juce::BorderSize<int> getContentComponentBorder() override { return getBorderThickness(); }
        void paint (juce::Graphics& g) override { g.fillAll (galaxia::tm.fondo); g.setColour (galaxia::tm.claro ? juce::Colours::black.withAlpha (0.16f) : juce::Colours::white.withAlpha (0.12f)); if (! grande_) g.drawRect (getLocalBounds(), 1); } void paintOverChildren (juce::Graphics&) override {}
        void limites() { if (p->chico) setResizeLimits (250, 400, 460, 700); else setResizeLimits (904, 630, 6000, 4000); }
        void grande (bool s) { if (s == grande_ || p->chico) return; if (s) { antes = getBounds(); p->guardaAjustes(); } grande_ = s; p->aj.setProperty ("grande", s, nullptr); setBounds (s ? juce::Desktop::getInstance().getDisplays().getDisplayForRect (antes)->userArea : antes); resized(); }
        void cambia() { if (grande_) { grande_ = false; p->aj.setProperty ("grande", false, nullptr); setBounds (antes); } const auto c = getBounds().getTopRight(); limites(); const auto m = p->medida(); auto b = juce::Rectangle<int> (c.x - m.x - 10, c.y, m.x + 10, m.y + 10); const auto a = juce::Desktop::getInstance().getDisplays().getDisplayForRect (b)->userArea; setBounds (b.constrainedWithin (a)); setAlwaysOnTop (p->chico); }          // chico se queda encima de REAPER
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); } Panel* p; bool grande_ = false; juce::Rectangle<int> antes;
    };
    std::unique_ptr<V> v; std::unique_ptr<A> a;
};
#if GALAXY_MOTOR
static juce::JUCEApplicationBase* crea() { return new App(); }
extern "C" __declspec (dllexport) int __cdecl galaxia_corre (const wchar_t* exe, const wchar_t* dll, int m)
{
    HMODULE h = nullptr; GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR> (&crea), &h); juce::Process::setCurrentModuleInstanceHandle (h); ejecutable = juce::File (juce::String (exe)); motores = juce::File (juce::String (dll)); modo = m; juce::JUCEApplicationBase::createInstance = &crea; return juce::JUCEApplicationBase::main();
}
BOOL WINAPI DllMain (HINSTANCE, DWORD, LPVOID) { return TRUE; }
#else
START_JUCE_APPLICATION (App)
#endif
