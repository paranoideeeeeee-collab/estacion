#pragma once
#include "Mar.h"

class EchoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EchoEditor (EchoProcessor&); ~EchoEditor() override; void paint (juce::Graphics& g) override { g.fillAll (eco::th.body2); } void resized() override; void timerCallback() override; static constexpr int W = 640, H = 640, kAbre = 450;
    void sinReloj() { stopTimer(); } void ponTema (bool claro, bool guarda); void menuPresets(); void menuPerilla (int, juce::Point<float>); void avisaMidi(); void paso (int); void guardaVentana(); eco::Fonts fonts; eco::Pop pop; eco::Btn antesP, preset, luegoP, tema, sync, wet; eco::Prende reverb, delay; eco::Mar mar; std::vector<std::unique_ptr<eco::Dial>> dials; eco::VolumeBar volumen;
private:
    struct Lona : juce::Component { EchoEditor& e; explicit Lona (EchoEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.pinta (g); } }; void pinta (juce::Graphics&); juce::Array<juce::File> mios() const; EchoProcessor& proc; eco::Look look; Lona lona { *this }; std::unique_ptr<juce::FileChooser> chooser; double sucioDesde = 0, espera = 0; bool sucio = false, listo = false; int aprendia = -1, apuntado = -1, grupo = 0, scroll = 0;
};
