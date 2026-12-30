#pragma once
#include "Mar.h"

class EchoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EchoEditor (EchoProcessor&); ~EchoEditor() override; void paint (juce::Graphics& g) override { g.fillAll (eco::th.body2); } void resized() override; void timerCallback() override;
    // usados tambien por las pruebas
    static constexpr int W = 640, H = 656, kAbre = 450; void stopTimerForFilm() { stopTimer(); } void setTheme (bool light, bool save); void menuPresets(); void menuLado(); void menuPerilla (int destino, juce::Point<float>); void menuMidi();
    eco::Pop pop; eco::Btn antesP, preset, luegoP, midi, tema, congelar; std::array<std::unique_ptr<eco::Btn>, 5> tipos; eco::Mar mar; std::vector<std::unique_ptr<eco::Dial>> dials; eco::VolumeBar volumen; eco::Interruptor lado; eco::Aprieta florecer;
private:
    struct Content : juce::Component { EchoEditor& e; explicit Content (EchoEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); void aviso (juce::String, double seg = 4.5); void guardaVentana(); juce::Array<juce::File> mios() const; void paso (int);
    EchoProcessor& proc; eco::Fonts fonts; eco::Look look; Content content { *this }; std::unique_ptr<juce::FileChooser> chooser; juce::String texto; double avisoHasta = 0, sucioDesde = 0; int mago = -1, vistoMidi = 0, grupo = 0, scroll = 0; bool sucio = false, listo = false;
};
