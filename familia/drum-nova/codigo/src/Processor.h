#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Motor.h"

#define U8(s) juce::String::fromUTF8 (s)

namespace nova
{
enum Perilla { Tono, Largo, Golpe, Filtro, Pan, Vol, Ini, kPerillas }; constexpr int kVistas = 6;                          // Ini no tiene perilla: se jala en la onda
enum Global { Volumen, Swing, Patron1, Tocar, Cadena, kGlobales }; constexpr int kDestinos = kVistas + 3;                  // lo que se puede mover con MIDI: 6 perillas del sonido elegido, volumen, swing y tocar
struct Espec { const char* id; const char* nombre; float lo, hi, def; }; extern const Espec perillas[kPerillas]; juce::String valor (int perilla, float v, double segundos); juce::String nombreNota (int);
// Un sonido puesto en su lugar. Los de fabrica guardan su receta; los tuyos, el audio completo
struct Puesto { juce::String nombre, origen, receta, color, ruta; int meta = 0; bool falta = false; std::atomic<bool> listo { false }; juce::MemoryBlock flac; Sonido son; }; using PuestoP = std::shared_ptr<Puesto>;
}

class DrumProcessor : public juce::AudioProcessor, private juce::Timer, private juce::AsyncUpdater
{
public:
    DrumProcessor(); ~DrumProcessor() override; void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Drum Nova"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 3; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    //==== kits y sonidos
    void cargaKit (int indice); bool guardaKit (const juce::File&); bool abreKit (const juce::File&); void cargaMuestra (int pad, const juce::File&); void cargaMuestras (int pad, const juce::StringArray&); void otroSonido (int pad, int dir); bool cambiado (int pad) const; void regresaDelKit (int pad); static bool esAudio (const juce::String& ruta);
    nova::PuestoP lugar (int pad) const { const juce::ScopedLock l (candado); return lugares[(size_t) pad]; } nova::PuestoP querido (int pad) const { const juce::ScopedLock l (candado); return queridos[(size_t) pad]; } juce::String kitNombre; int kitIndice = 0; std::atomic<uint32_t> version { 1 }; bool espera (int ms = 20000) const; bool cargando() const { return pendientes.load() > 0; }
    //==== secuencias
    void cargaSec (int indice); void vaciaSec(); bool guardaSec (const juce::File&); bool abreSec (const juce::File&); juce::String secNombre; int secIndice = 0; void ponPaso (int pat, int pad, int s, nova::Paso); void limpiaFila (int pat, int pad); void copiaPatron (int de, int a); int generoKit() const;
    void tocar(); bool suena() const { return motor.pasoUI.load() >= 0; } std::atomic<bool> prueba { false }, hostToca { false }; std::atomic<double> bpmHost { 120 }; double bpm = 120; bool solita() const { return wrapperType == wrapperType_Standalone; }
    juce::File sacaMidi(); juce::File sacaAudio(); std::vector<int> compases() const;
    //==== deshacer
    void antesDe (bool secuencia); bool deshace(); bool rehace(); bool puedeDeshacer() const { return ! atras.empty(); } bool puedeRehacer() const { return ! adelante.empty(); }
    //==== parametros
    float dame (int pad, int perilla) const { return crudo[(size_t) (pad * nova::kPerillas + perilla)]->load(); } juce::RangedAudioParameter* param (int pad, int perilla) const { return prm[(size_t) (pad * nova::kPerillas + perilla)]; } void pon (int pad, int perilla, float v) { auto* p = param (pad, perilla); p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    float global (int g) const { return crudoG[(size_t) g]->load(); } juce::RangedAudioParameter* paramG (int g) const { return prmG[(size_t) g]; } void ponG (int g, float v) { auto* p = paramG (g); p->setValueNotifyingHost (p->convertTo0to1 (v)); } bool mudo (int k) const { return crudoM[(size_t) k]->load() > 0.5f; } bool solo (int k) const { return crudoS[(size_t) k]->load() > 0.5f; } void ponMudo (int k, bool on) { prmM[(size_t) k]->setValueNotifyingHost (on ? 1.0f : 0.0f); } void ponSolo (int k, bool on) { prmS[(size_t) k]->setValueNotifyingHost (on ? 1.0f : 0.0f); } nova::Ajustes ajustes (int pad) const;
    std::atomic<int> elegido { 0 }; void toca (int pad, float fuerza) { motor.dedo[(size_t) pad] = (uint8_t) juce::jlimit (1, 127, juce::roundToInt (fuerza * 127)); }
    //==== MIDI
    std::atomic<int> aprendeNota { -1 }, aprendeCC { -1 }, aprendido { -1 }, cuentaMidi { 0 }; std::array<std::atomic<int>, 128> mapaCC {}; std::array<std::atomic<bool>, 128> usadoCC {}; int ccDe (int destino) const { for (int c = 0; c < 128; ++c) if (mapaCC[(size_t) c] == destino) return c; return -1; } void empiezaCC (int destino, bool limpia = true) { if (limpia) for (auto& u : usadoCC) u = false; aprendido = -1; aprendeCC = destino; } void olvidaCC (int destino) { for (auto& c : mapaCC) if (c == destino) c = -1; } void midiInicial(); void guardaMidi();
    bool salidaPropia (int pad) const { return motor.salida[(size_t) pad] > 0; } void ponSalida (int pad, bool on) { motor.salida[(size_t) pad] = on ? pad + 1 : 0; avisa(); }
    juce::File ajustesDir() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Drum Nova"); } juce::File misDocs() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Drum Nova"); } void avisa() { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    juce::AudioProcessorValueTreeState apvts; nova::Motor motor;
private:
    struct Foto { bool sec = false; std::vector<uint16_t> pasos; float swing = 50; juce::String nombre; int indice = 0; std::array<nova::PuestoP, nova::kPads> lug; std::vector<float> val; }; Foto foto (bool sec) const; void regresa (const Foto&); std::vector<Foto> atras, adelante; double ultimaFoto = 0;
    static BusesProperties lasSalidas(); void timerCallback() override; void handleAsyncUpdate() override; nova::Motor::Bloque junta() const; void instala (int pad, const nova::PuestoP&); void prepara (nova::Puesto&) const; bool lee (nova::Puesto&, std::unique_ptr<juce::AudioFormatReader>) const; void trabaja (std::vector<std::pair<int, nova::PuestoP>>, bool todoElKit, std::vector<float> valores); static nova::PuestoP deFabrica (int kit, int pad);
    juce::ValueTree arbolDe (const nova::Puesto&, bool conAudio) const; static nova::PuestoP lugarDe (const juce::ValueTree&); juce::MemoryBlock pasosBin() const; void ponPasosBin (const juce::MemoryBlock&); juce::String mapaTexto() const; void mapaDe (const juce::String&);
    std::array<std::atomic<float>*, nova::kPads * nova::kPerillas> crudo {}; std::array<juce::RangedAudioParameter*, nova::kPads * nova::kPerillas> prm {}; std::array<std::atomic<float>*, nova::kGlobales> crudoG {}; std::array<juce::RangedAudioParameter*, nova::kGlobales> prmG {}; std::array<std::atomic<float>*, nova::kPads> crudoM {}, crudoS {}; std::array<juce::RangedAudioParameter*, nova::kPads> prmM {}, prmS {};
    juce::CriticalSection candado; std::array<nova::PuestoP, nova::kPads> lugares, queridos; /* lo que suena y lo que se pidio */ struct Viejo { nova::PuestoP l; juce::uint32 cuando; }; std::vector<Viejo> viejos; std::vector<float> porPoner; std::atomic<int> pendientes { 0 }, tanda { 0 }; std::array<std::atomic<int>, nova::kDestinos> llegoCC {}; std::atomic<int> ultimoGolpe { -1 }; std::atomic<juce::uint32> ultimoBloque { 0 }; mutable juce::AudioFormatManager formatos; double rate = 48000; bool hostAntes = false; juce::ThreadPool obrero { 1 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumProcessor)
};
