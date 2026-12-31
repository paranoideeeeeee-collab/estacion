#include "Ventana.h"
#include "BinaryData.h"
using namespace galaxia;
struct App : juce::JUCEApplication
{
    const juce::String getApplicationName() override { return "Sample Galaxy"; } const juce::String getApplicationVersion() override { return GALAXY_VERSION; } bool moreThanOneInstanceAllowed() override { return false; }
    static juce::File casa() { return juce::File::getSpecialLocation (
       #if JUCE_WINDOWS
        juce::File::windowsLocalAppData
       #else
        juce::File::userApplicationDataDirectory
       #endif
        ).getChildFile ("Firmament").getChildFile ("Sample Galaxy"); }
    void initialise (const juce::String&) override { v = std::make_unique<V>(); } void shutdown() override { v = nullptr; } void systemRequestedQuit() override { quit(); } void anotherInstanceStarted (const juce::String&) override { if (v) { v->setMinimised (false); v->toFront (true); } }
    struct V : juce::DocumentWindow
    {
        V() : juce::DocumentWindow ("Sample Galaxy", juce::Colours::white, allButtons)
        {
            setUsingNativeTitleBar (true); p = new Panel (casa(), true); setContentOwned (p, true); if (auto* q = getPeer()) q->setIcon (juce::ImageFileFormat::loadFrom (BinaryData::icono_png, BinaryData::icono_pngSize)); setResizable (true, false); limites(); p->onMedida = [this] { cambia(); }; const auto a = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea; centreWithSize (std::min (getWidth(), a.getWidth()), std::min (getHeight(), a.getHeight() - 20));
            if (p->aj.hasProperty ("x")) { const juce::Point<int> q (p->aj["x"], p->aj["y"]); for (auto& d : juce::Desktop::getInstance().getDisplays().displays) if (d.userArea.reduced (40).contains (q + juce::Point<int> (60, 40))) setTopLeftPosition (q); } setAlwaysOnTop (p->chico); setVisible (true); p->grabKeyboardFocus();
        }
        ~V() override { p->aj.setProperty ("x", getX(), nullptr); p->aj.setProperty ("y", getY(), nullptr); }
        void limites() { if (p->chico) setResizeLimits (340, 588, 460, 900); else setResizeLimits (960, 540, 6000, 4000); }
        void cambia() { const auto c = getBounds().getTopRight(); limites(); const int bx = getWidth() - p->getWidth(), by = getHeight() - p->getHeight(); const int w = p->chico ? 340 : (int) p->aj.getProperty ("ancho", 1060), h = p->chico ? 588 : (int) p->aj.getProperty ("alto", 588); setSize (w + bx, h + by); auto b = getBounds().withRightX (c.x); const auto a = juce::Desktop::getInstance().getDisplays().getDisplayForRect (b)->userArea; setBounds (b.constrainedWithin (a)); setAlwaysOnTop (p->chico); }          // chico se queda encima de REAPER
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); } Panel* p;
    };
    std::unique_ptr<V> v;
};
START_JUCE_APPLICATION (App)
