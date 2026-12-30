#include "Processor.h"
#include "Editor.h"
using namespace cloud;

const std::vector<Spec>& cloud::specs()
{
    static const std::vector<Spec> s {
    { "posicion",   "Posición",   0, 1, 0.46f, 0.5f,   Unit::percent, {} },
    { "dispersion", "Dispersión", 0, 1, 0.38f, 0.5f,   Unit::percent, {} },
    { "tamano",     "Tamaño",     5, 600, 140, 100,    Unit::ms, {} },
    { "ritmo",      "Ritmo",      0, 4, 4, 0,          Unit::choice, { "1/4", "1/8", "1/16", "1/32", "Libre" } },
    { "bombeo",     "Bombeo",     0, 1, 0, 0.5f,       Unit::percent, {} },
    { "brillo",     "Brillo",     60, 20000, 14000, 1200, Unit::hz, {} },
    { "espacio",    "Espacio",    0, 1, 0.3f, 0.5f,    Unit::percent, {} },
    { "subida",     "Subida",     0, 1, 0, 0.5f,       Unit::percent, {} },
    { "volumen",    "Volumen",    0, 1, 0.7f, 0.5f,    Unit::percent, {} },
    { "hold",       "Hold",       0, 1, 0, 0,          Unit::toggle, {} },
    { "modo",       "Teclas",     0, 1, 0, 0,          Unit::choice, { "Melodía", "Trozos" } },
    { "tonica",     "Nota de la escala", 0, 11, 0, 0,  Unit::choice, { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" } },
    { "escala",     "Escala",     0, 5, 2, 0,          Unit::choice, { "Menor", "Mayor", "Libre", "Dórica", "Frigia", "Pentatónica" } },
    { "acorde",     "Acorde",     0, 3, 0, 0,          Unit::choice, { "No", "Quinta", "Triada", "Séptima" } },
    { "densidad",   "Densidad",   1, 150, 28, 25,      Unit::perSec, {} },
    { "avance",     "Avance",    -2, 2, 0.15f, 0,      Unit::bipolarX, {} },
    { "reversa",    "Reversa",    0, 1, 0, 0.5f,       Unit::percent, {} },
    { "suavidad",   "Suavidad",   0, 1, 0.8f, 0.5f,    Unit::percent, {} },
    { "destello",   "Destello",   0, 1, 0, 0.5f,       Unit::percent, {} },
    { "apertura",   "Apertura",   0, 1, 0.6f, 0.5f,    Unit::percent, {} },
    { "golpe",      "Golpe",      0, 3, 2, 0,          Unit::choice, { "1/1", "1/2", "1/4", "1/8" } },
    { "curva",      "Curva",      0, 1, 0.5f, 0.5f,    Unit::percent, {} },
    { "tono",       "Tono",     -24, 24, 0, 0,         Unit::semis, {} },
    { "desafinar",  "Desafinar",  0, 100, 6, 25,       Unit::cents, {} },
    { "notabase",   "Nota base",  0, 127, 60, 0,       Unit::note, {} },
    { "glide",      "Glide",      0, 1, 0, 0.15f,      Unit::sec, {} },
    { "ataque",     "Ataque",     0.002f, 5, 0.01f, 0.4f, Unit::sec, {} },
    { "caida",      "Caída",      0.01f, 5, 0.5f, 0.6f,   Unit::sec, {} },
    { "sosten",     "Sostén",     0, 1, 0.85f, 0.5f,   Unit::percent, {} },
    { "soltar",     "Soltar",     0.02f, 8, 0.6f, 1,   Unit::sec, {} },
    { "unisono",    "Unísono",    1, 5, 1, 0,          Unit::voices, {} },
    { "saturar",    "Saturar",    0, 1, 0, 0.5f,       Unit::percent, {} },
    { "sub",        "Sub",        0, 1, 0, 0.5f,       Unit::percent, {} },
    { "resonancia", "Resonancia", 0, 1, 0.1f, 0.5f,    Unit::percent, {} },
    { "subritmo",   "Ritmo",      0, 1, 1, 0.5f,       Unit::percent, {} },
    { "subtono",    "Tono",     -24, 24, 12, 0,        Unit::semis, {} },
    { "subbrillo",  "Brillo",     0, 1, 0.8f, 0.5f,    Unit::percent, {} },
    { "subespacio", "Espacio",    0, 1, 0.6f, 0.5f,    Unit::percent, {} },
    { "vaivenvel",  "Velocidad",  0, 7, 3, 0,          Unit::choice, { "8 comp", "4 comp", "2 comp", "1/1", "1/2", "1/4", "1/8", "1/16" } },
    { "vaivencant", "Cantidad",   0, 1, 0, 0.5f,       Unit::percent, {} },
    { "vaivendest", "Destino",    0, 3, 2, 0,          Unit::choice, { "Posición", "Tamaño", "Brillo", "Tono" } },
    { "mono",       "Modo",       0, 1, 0, 0,          Unit::choice, { "Poli", "Mono" } } };
    return s;
}

juce::String cloud::noteName (int n) { return juce::MidiMessage::getMidiNoteName (n, true, true, 3); }

const char* const cloud::presetGroups[5] = { "Nubes", "Lluvia", "Tormenta", "Viento", "Hielo y luz" };

// Solo configuracion: ninguno trae audio, todos trabajan sobre el sample que tengas puesto
const std::vector<Preset>& cloud::presets()
{
    using V = std::vector<std::pair<int, float>>;
    static const std::vector<Preset> list {
    // ---- Nubes: colchones
    { 0, "Cúmulo", "esponjoso y redondo", V {} },
    { 0, "Cirro", "fino, alto, casi aire", V { { Size, 260 }, { Density, 22 }, { Shimmer, .45f }, { Bright, 16000 }, { Space, .62f }, { Spray, .5f }, { Advance, .1f }, { Width, 1 }, { Att, .5f }, { Rel, 2.5f }, { Tune, 12 }, { Soft, 1 } } },
    { 0, "Estrato", "capa plana que no se mueve", V { { Size, 480 }, { Density, 40 }, { Spray, .16f }, { Advance, 0 }, { Bright, 5200 }, { Space, .45f }, { Att, .8f }, { Sus, 1 }, { Rel, 2.2f }, { Detune, 8 }, { Soft, 1 }, { Width, .8f } } },
    { 0, "Nimbo", "grave, oscuro, cargado", V { { Size, 340 }, { Density, 34 }, { Tune, -12 }, { Bright, 900 }, { Reso, .28f }, { Sub, .45f }, { Space, .5f }, { Spray, .35f }, { Advance, .06f }, { Att, .4f }, { Rel, 2 }, { Sat, .25f }, { LfoRate, 1 }, { LfoAmt, .3f } } },
    { 0, "Altocúmulo", "rebaño de copitos", V { { Size, 70 }, { Density, 60 }, { Shimmer, .3f }, { Spray, .55f }, { Space, .5f }, { Bright, 9000 }, { Width, 1 }, { Soft, .7f }, { Att, .15f }, { Rel, 1.5f }, { Detune, 10 }, { Advance, .25f } } },
    { 0, "Lenticular", "quieta, girando en su lugar", V { { Size, 300 }, { Density, 30 }, { Spray, .24f }, { Advance, 0 }, { LfoDest, 0 }, { LfoRate, 1 }, { LfoAmt, .2f }, { Unison, 2 }, { Width, 1 }, { Space, .4f }, { Att, .5f }, { Sus, .5f }, { Rel, 2.5f }, { Bright, 7000 }, { Soft, 1 } } },
    { 0, "Mammatus", "bultos pesados que respiran", V { { Size, 260 }, { Density, 30 }, { Tune, -12 }, { Bright, 2200 }, { Pump, .75f }, { PumpDiv, 1 }, { PumpCurve, .9f }, { Sub, .3f }, { Space, .45f }, { Att, .2f }, { Rel, 1.4f }, { Unison, 2 } } },
    { 0, "Niebla", "todo borroso, nada se ve", V { { Size, 600 }, { Density, 26 }, { Spray, .85f }, { Bright, 2600 }, { Space, .9f }, { Advance, .05f }, { Att, 1.6f }, { Rel, 5 }, { Width, 1 }, { Soft, 1 }, { Reverse, .4f }, { Detune, 12 } } },
    // ---- Lluvia: ritmicos
    { 1, "Llovizna", "gotitas suaves al tempo", V { { Rhythm, 2 }, { Size, 60 }, { Density, 10 }, { Shimmer, .3f }, { Bright, 8000 }, { Space, .4f }, { Spray, .4f }, { Width, 1 }, { Soft, .6f }, { Rel, .8f } } },
    { 1, "Aguacero", "cae parejo y tupido", V { { Rhythm, 3 }, { Size, 85 }, { Density, 60 }, { Spray, .6f }, { Bright, 11000 }, { Space, .3f }, { Width, 1 }, { Soft, .6f }, { Pump, .35f }, { Advance, .4f } } },
    { 1, "Chubasco", "llega en ráfagas", V { { Rhythm, 3 }, { Size, 70 }, { Density, 30 }, { LfoDest, 1 }, { LfoRate, 3 }, { LfoAmt, .8f }, { Spray, .45f }, { Pump, .7f }, { PumpDiv, 0 }, { PumpCurve, 1 }, { Space, .35f }, { Bright, 9000 }, { Width, .9f } } },
    { 1, "Gotera", "una gota sola con eco", V { { Rhythm, 0 }, { Size, 90 }, { Density, 5 }, { Spray, .12f }, { Space, .8f }, { Soft, .45f }, { Bright, 6000 }, { Width, .5f }, { Detune, 0 }, { Rel, 2 }, { Shimmer, .15f } } },
    { 1, "Monzón", "denso y con bombeo fuerte", V { { Rhythm, 2 }, { Size, 210 }, { Density, 95 }, { Pump, .9f }, { PumpCurve, .6f }, { Spray, .5f }, { Unison, 3 }, { Bright, 9000 }, { Space, .4f }, { Sat, .3f }, { Width, 1 } } },
    { 1, "Virga", "se evapora antes de caer", V { { Rhythm, 2 }, { Size, 100 }, { Density, 10 }, { Sus, 0 }, { Dec, 1.7f }, { Rel, .9f }, { Bright, 5000 }, { Space, .7f }, { Spray, .3f }, { Shimmer, .35f }, { Soft, .7f }, { Width, .9f } } },
    { 1, "Petricor", "tierra mojada, cálido", V { { Rhythm, 1 }, { Size, 150 }, { Density, 20 }, { Bright, 1500 }, { Reso, .3f }, { Sat, .45f }, { Tune, -12 }, { Sub, .25f }, { Space, .22f }, { Spray, .2f }, { Soft, .55f }, { Width, .5f }, { Rel, .4f } } },
    { 1, "Arcoíris", "cada gota, otra nota de tu escala", V { { Rhythm, 2 }, { Size, 130 }, { Density, 8 }, { Shimmer, 1 }, { Spray, .3f }, { Bright, 12000 }, { Space, .5f }, { Width, 1 }, { Soft, .5f }, { Detune, 0 }, { Rel, 1.2f } } },
    // ---- Tormenta: para el drop
    { 2, "Trueno", "grave que retumba", V { { Size, 420 }, { Density, 26 }, { Tune, -24 }, { Bright, 700 }, { Reso, .2f }, { Sub, .9f }, { Sat, .7f }, { Space, .6f }, { Att, .002f }, { Dec, 1.8f }, { Sus, .25f }, { Rel, 2.5f }, { Spray, .6f } } },
    { 2, "Relámpago", "chispazos cortos", V { { Rhythm, 3 }, { Size, 16 }, { Density, 50 }, { Soft, .05f }, { Spray, .9f }, { Bright, 20000 }, { Sat, .5f }, { Width, 1 }, { Space, .3f }, { Shimmer, .4f }, { Rel, .15f }, { Reverse, .3f } } },
    { 2, "Supercelda", "enorme y girando", V { { Rhythm, 2 }, { Size, 230 }, { Density, 100 }, { Unison, 5 }, { Detune, 14 }, { Spray, .35f }, { Pump, .7f }, { Bright, 9500 }, { Space, .42f }, { Sat, .4f }, { Sub, .4f }, { Width, 1 }, { LfoDest, 0 }, { LfoRate, 2 }, { LfoAmt, .3f }, { Rel, .5f } } },
    { 2, "Tornado", "espiral hacia atrás", V { { Size, 55 }, { Density, 110 }, { Advance, -1.4f }, { Reverse, .8f }, { Spray, .3f }, { LfoDest, 3 }, { LfoRate, 4 }, { LfoAmt, .55f }, { Bright, 7000 }, { Reso, .35f }, { Width, 1 }, { Sat, .35f }, { Space, .4f }, { RisTone, 24 } } },
    { 2, "Microrráfaga", "se desploma de tono", V { { Size, 120 }, { Density, 70 }, { RisTone, -24 }, { RisBright, .3f }, { Unison, 3 }, { Sat, .55f }, { Bright, 6000 }, { Att, .002f }, { Rel, .5f }, { Space, .35f }, { Spray, .25f }, { Glide, .35f }, { Mono, 1 }, { Sub, .4f } } },
    { 2, "Granizo", "golpes duros y sueltos", V { { Rhythm, 3 }, { Size, 24 }, { Density, 6 }, { Soft, 0 }, { Spray, 1 }, { Sat, .6f }, { Bright, 13000 }, { Reso, .3f }, { Space, .18f }, { Width, 1 }, { Detune, 60 }, { Rel, .12f } } },
    { 2, "Ojo del huracán", "calma que bombea", V { { Size, 420 }, { Density, 30 }, { Spray, .12f }, { Advance, 0 }, { Pump, 1 }, { PumpCurve, .75f }, { Unison, 3 }, { Bright, 4200 }, { Space, .55f }, { Sub, .35f }, { Width, 1 }, { Soft, 1 }, { Att, .02f }, { Rel, 1 } } },
    { 2, "Frente frío", "sube hasta romper", V { { Rhythm, 0 }, { Size, 170 }, { Density, 48 }, { RisRhythm, 1 }, { RisTone, 24 }, { RisBright, 1 }, { RisSpace, .85f }, { Bright, 1800 }, { Unison, 3 }, { Sat, .3f }, { Spray, .3f }, { Space, .25f }, { Width, 1 }, { Rel, .3f } } },
    // ---- Viento: movimiento
    { 3, "Brisa", "va y viene despacito", V { { Size, 240 }, { Density, 24 }, { LfoDest, 2 }, { LfoRate, 1 }, { LfoAmt, .55f }, { Bright, 3500 }, { Spray, .4f }, { Advance, .2f }, { Space, .45f }, { Att, .3f }, { Rel, 1.6f }, { Width, .9f }, { Soft, 1 } } },
    { 3, "Céfiro", "tibio, apenas toca", V { { Size, 190 }, { Density, 18 }, { Bright, 2400 }, { Spray, .3f }, { Advance, .3f }, { Space, .4f }, { Att, .25f }, { Sus, .6f }, { Rel, 1.4f }, { LfoDest, 0 }, { LfoRate, 2 }, { LfoAmt, .25f }, { Soft, 1 }, { Shimmer, .12f } } },
    { 3, "Alisio", "avanza constante", V { { Size, 110 }, { Density, 45 }, { Advance, 1 }, { Spray, .06f }, { Bright, 12000 }, { Space, .25f }, { Soft, 1 }, { Width, .4f }, { Detune, 3 }, { Rel, .5f } } },
    { 3, "Siroco", "seco, caliente, con arena", V { { Size, 26 }, { Density, 130 }, { Spray, .5f }, { Bright, 4200 }, { Reso, .45f }, { Sat, .65f }, { Space, .12f }, { Advance, .35f }, { Soft, .4f }, { LfoRate, 2 }, { LfoAmt, .35f }, { Width, .8f }, { Rel, .4f } } },
    { 3, "Ráfaga", "empujones al tempo", V { { Rhythm, 1 }, { Size, 260 }, { Density, 50 }, { Pump, .6f }, { PumpDiv, 3 }, { LfoDest, 2 }, { LfoRate, 4 }, { LfoAmt, .6f }, { Bright, 3200 }, { Spray, .4f }, { Unison, 2 }, { Space, .35f }, { Width, 1 }, { Soft, 1 } } },
    { 3, "Remolino", "da vueltas y se marea", V { { Size, 90 }, { Density, 55 }, { LfoDest, 0 }, { LfoRate, 4 }, { LfoAmt, .9f }, { Spray, .15f }, { Reverse, .5f }, { Bright, 8000 }, { Space, .35f }, { Width, 1 }, { Advance, .5f }, { Detune, 12 } } },
    { 3, "Ventisca", "no deja ver nada", V { { Size, 45 }, { Density, 150 }, { Spray, .9f }, { Shimmer, .4f }, { Bright, 15000 }, { Space, .55f }, { Width, 1 }, { Detune, 25 }, { Reverse, .4f }, { Soft, .6f }, { Att, .1f }, { Rel, 1.2f } } },
    { 3, "Corriente en chorro", "rápido y altísimo", V { { Rhythm, 3 }, { Size, 50 }, { Density, 20 }, { Tune, 12 }, { Advance, 2 }, { Spray, .1f }, { Bright, 16000 }, { Reso, .2f }, { Space, .3f }, { Pump, .5f }, { Unison, 3 }, { Width, 1 }, { Soft, .5f }, { Rel, .3f } } },
    // ---- Hielo y luz: brillantes
    { 4, "Escarcha", "cristalitos en la orilla", V { { Size, 35 }, { Density, 30 }, { Shimmer, .5f }, { Bright, 18000 }, { Soft, .3f }, { Spray, .35f }, { Space, .5f }, { Width, 1 }, { Rel, 1 }, { Tune, 12 }, { Detune, 4 } } },
    { 4, "Nevada", "copos lentos y callados", V { { Rhythm, 1 }, { Size, 320 }, { Density, 10 }, { Shimmer, .35f }, { Bright, 5500 }, { Space, .7f }, { Spray, .6f }, { Soft, 1 }, { Att, .2f }, { Rel, 2.4f }, { Width, 1 }, { Detune, 5 } } },
    { 4, "Rocío", "gotitas limpias de mañana", V { { Rhythm, 1 }, { Size, 65 }, { Density, 5 }, { Tune, 12 }, { Shimmer, .25f }, { Bright, 13000 }, { Soft, .4f }, { Spray, .2f }, { Space, .55f }, { Width, .8f }, { Detune, 0 }, { Rel, 1.2f }, { Sus, .7f } } },
    { 4, "Carámbano", "punta fina que se quiebra", V { { Rhythm, 2 }, { Size, 40 }, { Density, 5 }, { Tune, 12 }, { Soft, .02f }, { Bright, 9000 }, { Reso, .65f }, { Spray, .12f }, { Space, .3f }, { Rel, .3f }, { Width, .6f }, { Sus, .4f }, { Dec, .4f } } },
    { 4, "Deshielo", "se derrite hacia abajo", V { { Size, 280 }, { Density, 30 }, { Advance, .08f }, { LfoDest, 3 }, { LfoRate, 0 }, { LfoAmt, .3f }, { Detune, 30 }, { Bright, 3800 }, { Space, .55f }, { Att, .1f }, { Rel, 2.5f }, { Glide, .5f }, { RisTone, -12 }, { Spray, .45f }, { Soft, 1 } } },
    { 4, "Halo", "un aro de luz alrededor", V { { Size, 360 }, { Density, 34 }, { Shimmer, .5f }, { Bright, 8500 }, { Space, .75f }, { Unison, 3 }, { Width, 1 }, { Spray, .2f }, { Advance, 0 }, { Att, .6f }, { Rel, 3.2f }, { Soft, 1 } } },
    { 4, "Aurora", "colores que ondean", V { { Size, 300 }, { Density, 36 }, { Shimmer, .85f }, { LfoDest, 2 }, { LfoRate, 0 }, { LfoAmt, .5f }, { Bright, 6000 }, { Space, .8f }, { Width, 1 }, { Spray, .5f }, { Att, .9f }, { Rel, 4 }, { Soft, 1 }, { Detune, 4 } } },
    { 4, "Cencellada", "niebla que se congela", V { { Rhythm, 3 }, { Size, 380 }, { Density, 10 }, { Shimmer, .3f }, { Bright, 10000 }, { Space, .75f }, { Spray, .7f }, { Reverse, .6f }, { Soft, 1 }, { Pump, .45f }, { Width, 1 }, { Att, .3f }, { Rel, 2.6f }, { Reso, .3f } } },
    };
    return list;
}

juce::String cloud::showValue (int p, float v)
{
    const auto& s = specs()[(size_t) p];
    switch (s.unit)
    {
        case Unit::percent:  return juce::String (juce::roundToInt (v * 100)) + " %";
        case Unit::bipolarX: return juce::String (v, 2) + "x";
        case Unit::ms:       return juce::String (juce::roundToInt (v)) + " ms";
        case Unit::perSec:   return juce::String (juce::roundToInt (v)) + " /s";
        case Unit::hz:       return v >= 1000 ? juce::String (v / 1000, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        case Unit::semis:    return (v > 0.04f ? "+" : "") + juce::String (juce::roundToInt (v)) + " st";
        case Unit::cents:    return juce::String (juce::roundToInt (v)) + " ct";
        case Unit::sec:      return v < 1 ? juce::String (juce::roundToInt (v * 1000)) + " ms" : juce::String (v, 1) + " s";
        case Unit::note:     return noteName (juce::roundToInt (v));
        case Unit::voices:   return juce::String (juce::roundToInt (v)) + (juce::roundToInt (v) == 1 ? " voz" : " voces");
        case Unit::choice:   return U8 (s.options[(size_t) juce::jlimit (0, (int) s.options.size() - 1, juce::roundToInt (v))]);
        default:             return v > 0.5f ? U8 ("Sí") : juce::String ("No");
    }
}

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    for (int p = 0; p < kParams; ++p)
    {
        const auto& s = specs()[(size_t) p]; const juce::ParameterID id { s.id, 1 }; auto name = U8 (s.name);
        if (p >= RisRhythm && p <= RisSpace) name = "Subida: " + name.toLowerCase();
        if (p >= LfoRate && p <= LfoDest)    name = U8 ("Vaivén: ") + name.toLowerCase();
        if (p == PumpDiv || p == PumpCurve)  name = "Bombeo: " + name.toLowerCase();
        if (p == Mono) name = "Voces";
        if (s.unit == Unit::choice) { juce::StringArray o; for (auto* t : s.options) o.add (U8 (t)); out.add (std::make_unique<juce::AudioParameterChoice> (id, name, o, (int) s.def)); }
        else if (s.unit == Unit::toggle) out.add (std::make_unique<juce::AudioParameterBool> (id, name, false));
        else
        {
            juce::NormalisableRange<float> r (s.lo, s.hi, s.unit == Unit::note || s.unit == Unit::voices ? 1.0f : 0.0f);
            if (s.mid > s.lo && s.mid < s.hi && s.lo >= 0 && s.unit != Unit::percent) r.setSkewForCentre (s.mid);
            out.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, s.def,
                     juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return showValue (p, v); })));
        }
    }
    return out;
}

CloudProcessor::CloudProcessor()
    : AudioProcessor (BusesProperties().withInput ("Entrada", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GRANULARCLOUD", makeLayout())
{
    for (int p = 0; p < kParams; ++p) raw[(size_t) p] = apvts.getRawParameterValue (specs()[(size_t) p].id);
    formats.registerBasicFormats();
    resetMap();
    if (auto f = settingsFolder().getChildFile ("midi.txt"); f.existsAsFile()) mapFromString (f.loadFileAsString());
    presetName = U8 (presets()[0].name);
    loadFactory (0);
}
CloudProcessor::~CloudProcessor() { stopRecording(); writerThread.stopThread (2000); }

juce::File CloudProcessor::settingsFolder() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Granular Cloud"); }
juce::File CloudProcessor::documentsFolder() const { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Granular Cloud"); }

//==== MIDI ====================================================================
void CloudProcessor::resetMap()
{
    for (auto& c : ccMap) c = -1;
    for (int i = 0; i < 8; ++i) { ccMap[(size_t) (21 + i)] = i; ccMap[(size_t) (70 + i)] = i; }   // numeros comunes en controladores
    ccMap[1] = Riser; ccMap[7] = Volume;
}
juce::String CloudProcessor::mapToString() const
{
    juce::StringArray a;
    for (int c = 0; c < 128; ++c) if (const int t = ccMap[(size_t) c]; t >= 0 && t < kParams) a.add (juce::String (c) + "=" + specs()[(size_t) t].id);
    return a.joinIntoString (" ");
}
void CloudProcessor::mapFromString (const juce::String& t)
{
    for (auto& c : ccMap) c = -1;
    for (auto& tok : juce::StringArray::fromTokens (t, " \r\n", ""))
    {
        const int cc = tok.upToFirstOccurrenceOf ("=", false, false).getIntValue(); const auto id = tok.fromFirstOccurrenceOf ("=", false, false);
        if (juce::isPositiveAndBelow (cc, 128)) for (int p = 0; p < kParams; ++p) if (id == specs()[(size_t) p].id) ccMap[(size_t) cc] = p;
    }
}
void CloudProcessor::saveMapAsDefault() { settingsFolder().createDirectory(); settingsFolder().getChildFile ("midi.txt").replaceWithText (mapToString()); }

void CloudProcessor::handle (const juce::MidiMessage& m)
{
    if (m.isNoteOn())            { engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); ++midiCount; }
    else if (m.isNoteOff())      engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())   { engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f); ++midiCount; }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), val = m.getControllerValue();
        if (cc >= 120) return;
        ++midiCount;
        if (cc == 64) { engine.setPedal (val >= 64); return; }
        const int want = learnTarget.load();
        if (want >= 0 && ! used[(size_t) cc])
        {
            forget (want); ccMap[(size_t) cc] = want; used[(size_t) cc] = true;
            learnTarget = -1; learned = want;
        }
        const int p = ccMap[(size_t) cc]; if (p < 0 || p >= kParams) return;
        auto* q = apvts.getParameter (specs()[(size_t) p].id);
        if (p == Hold || p == Mode || p == Mono) { if (val >= 64) q->setValueNotifyingHost (q->getValue() > 0.5f ? 0.0f : 1.0f); }   // botones: cada toque alterna
        else q->setValueNotifyingHost ((float) val / 127.0f);
        engine.setSettings (gather());
    }
}

//==== audio ===================================================================
bool CloudProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto i = l.getMainInputChannelSet(); return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (i.isDisabled() || i == juce::AudioChannelSet::mono() || i == juce::AudioChannelSet::stereo()); }

void CloudProcessor::prepareToPlay (double sr, int) { stopRecording(); before.setSize (2, juce::jmax (256, (int) (sr * 0.06))); before.clear(); beforeAt = beforeFull = 0; engine.prepare (sr); keyboard.reset(); }

Settings CloudProcessor::gather() const
{
    auto v = [this] (int p) { return raw[(size_t) p]->load (std::memory_order_relaxed); };
    auto i = [&v] (int p) { return juce::roundToInt (v (p)); };
    Settings s;
    s.pos = v (Pos); s.spray = v (Spray); s.sizeMs = v (Size); s.rhythm = i (Rhythm); s.pump = v (Pump); s.cutoff = v (Bright); s.space = v (Space); s.riser = v (Riser);
    s.volume = v (Volume) * v (Volume) * 2.04f; s.hold = v (Hold) > 0.5f; s.mode = i (Mode); s.scaleRoot = i (ScaleRoot); s.scaleType = i (ScaleType); s.chord = i (Chord);
    s.density = v (Density); s.advance = v (Advance); s.reverse = v (Reverse); s.soft = v (Soft); s.shimmer = v (Shimmer); s.width = v (Width); s.pumpDiv = i (PumpDiv); s.pumpCurve = v (PumpCurve);
    s.tune = v (Tune); s.detune = v (Detune) * 0.01f; s.root = i (Root); s.glide = v (Glide); s.a = v (Att); s.d = v (Dec); s.s = v (Sus); s.r = v (Rel);
    s.unison = i (Unison); s.sat = v (Sat); s.sub = v (Sub); s.reso = v (Reso); s.risRhythm = v (RisRhythm); s.risTone = v (RisTone); s.risBright = v (RisBright); s.risSpace = v (RisSpace);
    s.lfoRate = i (LfoRate); s.lfoAmt = v (LfoAmt); s.lfoDest = i (LfoDest); s.mono = v (Mono) > 0.5f;
    return s;
}

void CloudProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    if (n > 0) capture (buf, n);                                                   // lo que entra se graba; nunca sale directo
    buf.clear();
    if (n == 0 || buf.getNumChannels() < 2) return;
    {
        const juce::SpinLock::ScopedTryLockType l (swapLock);
        if (l.isLocked() && playing != pending) playing = pending;                 // keepAlive conserva el anterior
    }
    bool run = false; double beat = 0, bpm = 120;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm(); b.hasValue() && *b > 1) bpm = *b;
            if (auto q = pos->getPpqPosition(); q.hasValue() && pos->getIsPlaying()) { run = true; beat = *q; }
        }
    hostBpm = bpm;
    engine.setSample (playing != nullptr ? &playing->audio : nullptr);
    engine.setTransport (run, beat, bpm);
    engine.setSettings (gather());
    keyboard.processNextMidiBuffer (midi, 0, n, true);

    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1);
    int at = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (at, n, meta.samplePosition);
        if (t > at) { engine.render (L + at, R + at, t - at); at = t; }
        handle (meta.getMessage());
    }
    if (at < n) engine.render (L + at, R + at, n - at);
    midi.clear();
    level = std::max (buf.getMagnitude (0, n), level.load() * 0.9f);
}

//==== grabar ==================================================================
static constexpr float kOye = 0.004f;                                              // -48 dB: de aqui para abajo es silencio
void CloudProcessor::capture (const juce::AudioBuffer<float>& buf, int n)
{
    const int c = std::min (getMainBusNumInputChannels(), buf.getNumChannels()); if (c < 1) { inputLevel = 0; return; }
    const float* ch[] = { buf.getReadPointer (0), buf.getReadPointer (c > 1 ? 1 : 0) }; const float m = std::max (buf.getMagnitude (0, 0, n), c > 1 ? buf.getMagnitude (1, 0, n) : 0.0f); inputLevel = std::max (std::isfinite (m) ? m : 0.0f, inputLevel.load() * 0.9f);
    if (! recording || ! std::isfinite (m)) return;
    const juce::SpinLock::ScopedTryLockType l (writerLock); if (! l.isLocked() || writer == nullptr) return;
    auto put = [this] (const float* const* x, int k)
    {
        if (k <= 0 || ! writer->write (x, k)) return; const juce::int64 from = recorded; const double per = std::max (1.0, getSampleRate() / kSlotsPerSecond); juce::int64 slot = (juce::int64) ((double) from / per);
        for (int i = 0; i < k; ++i) { const auto s = (juce::int64) ((double) (from + i) / per); if (s != slot) { slot = s; slotPeak = 0; } slotPeak = std::max (slotPeak, std::max (std::abs (x[0][i]), std::abs (x[1][i]))); if (s < kSlots) live[(size_t) s].store (slotPeak, std::memory_order_relaxed); }
        recorded = from + k;
    };
    const int size = before.getNumSamples();
    if (recorded == 0 && m < kOye) { for (int i = std::max (0, n - size); i < n; ++i) { before.setSample (0, beforeAt, ch[0][i]); before.setSample (1, beforeAt, ch[1][i]); beforeAt = (beforeAt + 1) % size; } beforeFull = std::min (size, beforeFull + n); return; }
    if (recorded == 0 && beforeFull > 0) { const int start = (beforeAt - beforeFull + size) % size, first = std::min (beforeFull, size - start); const float* a[] = { before.getReadPointer (0, start), before.getReadPointer (1, start) }; put (a, first); const float* b[] = { before.getReadPointer (0), before.getReadPointer (1) }; put (b, beforeFull - first); beforeFull = 0; }
    if ((double) recorded < kMaxSeconds * getSampleRate()) put (ch, n);
}
juce::String CloudProcessor::startRecording()
{
    stopRecording(); if (! hasInput()) return U8 ("Esta pista no le manda audio al plugin");
    const auto dir = takesFolder(); dir.createDirectory();
    int k = takeNumber + 1; while (dir.getChildFile ("Toma " + juce::String (k) + ".wav").existsAsFile()) ++k;
    takeFile = dir.getChildFile ("Toma " + juce::String (k) + ".wav");
    auto os = std::make_unique<juce::FileOutputStream> (takeFile);
    if (! os->openedOk() || getSampleRate() <= 0) return U8 ("No pude grabar en Documentos");
    std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (os.get(), getSampleRate(), 2, 24, {}, 0));
    if (w == nullptr) return U8 ("No pude grabar en Documentos");
    os.release(); takeNumber = k; for (auto& v : live) v = 0; slotPeak = 0;
    if (! writerThread.isThreadRunning()) writerThread.startThread();
    auto tw = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (w.release(), writerThread, 1 << 17);
    { const juce::SpinLock::ScopedLockType l (writerLock); writer = std::move (tw); recorded = 0; beforeAt = beforeFull = 0; }
    recording = true; return {};
}
void CloudProcessor::stopRecording()
{
    if (! recording.exchange (false)) return;
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> old;
    { const juce::SpinLock::ScopedLockType l (writerLock); old = std::move (writer); }
    old.reset();                                                                   // escribe lo que falte y cierra el archivo
    if (recorded > 0) lastTake = takeFile; else { takeFile.deleteFile(); --takeNumber; }
}
juce::String CloudProcessor::finishRecording()
{
    if (! recording) return {};
    stopRecording(); if (recorded <= 0) return U8 ("No llegó ningún sonido");
    return loadFile (lastTake, true);
}

//==== samples =================================================================
static void makePeaks (LoadedSample& s)
{
    const int bins = 960, n = s.audio.length(); s.peaks.assign (bins, 0);
    for (int i = 0; i < n; ++i)
    {
        auto& p = s.peaks[(size_t) std::min<juce::int64> (bins - 1, (juce::int64) i * bins / n)];
        p = std::max (p, std::max (std::abs (s.audio.l[(size_t) i]), std::abs (s.audio.r[(size_t) i])) * s.audio.gain / 0.8f);
    }
}

void CloudProcessor::install (LoadedSample::Ptr s)
{
    makePeaks (*s);
    const juce::SpinLock::ScopedLockType l (swapLock);
    for (int i = keepAlive.size(); --i >= 0;)
        if (auto* o = keepAlive.getObjectPointerUnchecked (i); o->getReferenceCount() == 1) keepAlive.remove (i);
    keepAlive.add (s.get());
    pending = s;
    ++sampleVersion;
}

void CloudProcessor::loadFactory (int i)
{
    LoadedSample::Ptr s = new LoadedSample();
    s->factory = juce::jlimit (0, kFactory - 1, i); s->name = U8 (kFactoryNames[s->factory]);
    s->audio = makeFactory (s->factory);
    install (s);
    setParam (Root, 60);
}

static LoadedSample::Ptr decode (juce::AudioFormatReader& rd)
{
    LoadedSample::Ptr s = new LoadedSample();
    const auto maxLen = (juce::int64) (rd.sampleRate * 180.0);
    const int n = (int) std::min (rd.lengthInSamples, maxLen);
    if (n < 64 || rd.sampleRate <= 0) return nullptr;
    s->trimmed = rd.lengthInSamples > maxLen;
    juce::AudioBuffer<float> b (2, n); b.clear();
    if (! rd.read (&b, 0, n, 0, true, true)) return nullptr;
    if (rd.numChannels < 2) b.copyFrom (1, 0, b, 0, 0, n);
    s->audio.rate = rd.sampleRate;
    s->audio.l.assign (b.getReadPointer (0), b.getReadPointer (0) + n); s->audio.r.assign (b.getReadPointer (1), b.getReadPointer (1) + n);
    for (auto* ch : { &s->audio.l, &s->audio.r }) for (auto& v : *ch) if (! std::isfinite (v)) v = 0;
    return s;
}

static void trimEnds (Sample& a)                                                    // quita el silencio de las orillas de una toma
{
    const int n = a.length(); auto loud = [&a] (int i) { return std::abs (a.l[(size_t) i]) > kOye || std::abs (a.r[(size_t) i]) > kOye; }; int s = 0, e = n - 1; while (s < n && ! loud (s)) ++s; if (s >= n) return; while (e > s && ! loud (e)) --e;
    s = std::max (0, s - (int) (a.rate * 0.004)); e = std::min (n, e + (int) (a.rate * 0.06)); if (e - s < 64 || e - s >= n) return; for (auto* c : { &a.l, &a.r }) { c->erase (c->begin() + e, c->end()); c->erase (c->begin(), c->begin() + s); const int k = e - s, f = std::min (k / 4, (int) (a.rate * 0.003)); for (int i = 0; i < f; ++i) { (*c)[(size_t) i] *= (float) i / (float) f; (*c)[(size_t) (k - 1 - i)] *= (float) i / (float) f; } }
}

juce::String CloudProcessor::loadFile (const juce::File& f, bool trimSilence)
{
    std::unique_ptr<juce::AudioFormatReader> rd (formats.createReaderFor (f));
    if (rd == nullptr) return U8 ("Ese formato no se puede abrir");
    auto s = decode (*rd);
    if (s == nullptr) return U8 ("Archivo vacío o dañado");
    if (trimSilence) trimEnds (s->audio);
    s->name = f.getFileNameWithoutExtension(); s->path = f.getFullPathName();
    {
        auto* mem = new juce::MemoryOutputStream (s->packed, false);
        float pk = 0; for (size_t i = 0; i < s->audio.l.size(); ++i) pk = std::max (pk, std::max (std::abs (s->audio.l[i]), std::abs (s->audio.r[i])));
        const float g = pk > 1.0f ? 1.0f / pk : 1.0f; const int n = s->audio.length();
        juce::AudioBuffer<float> b (2, n);
        for (int i = 0; i < n; ++i) { b.setSample (0, i, s->audio.l[(size_t) i] * g); b.setSample (1, i, s->audio.r[(size_t) i] * g); }
        std::unique_ptr<juce::AudioFormatWriter> w (juce::FlacAudioFormat().createWriterFor (mem, s->audio.rate, 2, 24, {}, 5));
        if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, n); else delete mem;
    }
    s->audio.finish(); findCuts (s->audio);
    const auto pitch = detectPitch (s->audio);
    s->pitched = pitch.ok; s->audio.cents = pitch.ok ? pitch.cents : 0;
    const bool cut = s->trimmed;
    install (s);
    setParam (Root, (float) (pitch.ok ? pitch.note : 60));
    return cut ? U8 ("Es largo: cargué 3 minutos") : juce::String();
}

//==== parametros, presets y deshacer ==========================================
void CloudProcessor::setParam (int p, float v)
{
    auto* q = apvts.getParameter (specs()[(size_t) p].id); const float n = q->convertTo0to1 (v);
    if (std::abs (q->getValue() - n) < 1e-7f) return;
    q->beginChangeGesture(); q->setValueNotifyingHost (n); q->endChangeGesture();
}

// Lo que un preset nunca toca: volumen, afinacion del sample, escala y modo de tocar
static bool personal (int p) { return p == Volume || p == Root || p == Hold || p == Mode || p == ScaleRoot || p == ScaleType || p == Chord || p == Riser; }

CloudProcessor::Snapshot CloudProcessor::snapshot() const { Snapshot s; for (int p = 0; p < kParams; ++p) s.v[(size_t) p] = getParam (p); s.name = presetName; return s; }
void CloudProcessor::restore (const Snapshot& s) { for (int p = 0; p < kParams; ++p) if (! personal (p)) setParam (p, s.v[(size_t) p]); presetName = s.name; }
void CloudProcessor::remember() { past.push_back (snapshot()); if (past.size() > 60) past.erase (past.begin()); future.clear(); }
void CloudProcessor::undo() { if (past.empty()) return; future.push_back (snapshot()); const auto s = past.back(); past.pop_back(); restore (s); }
void CloudProcessor::redo() { if (future.empty()) return; past.push_back (snapshot()); const auto s = future.back(); future.pop_back(); restore (s); }

void CloudProcessor::applyPreset (int i)
{
    remember(); const auto& pr = presets()[(size_t) i];
    for (int p = 0; p < kParams; ++p)
    {
        if (personal (p) || p == Pos) continue;                                    // la posicion depende de tu sample
        float v = specs()[(size_t) p].def;
        for (auto& kv : pr.values) if (kv.first == p) v = kv.second;
        setParam (p, v);
    }
    presetName = U8 (pr.name);
}
bool CloudProcessor::saveUserPreset (const juce::File& f)
{
    juce::XmlElement x ("nube"); for (int p = 0; p < kParams; ++p) if (! personal (p)) x.setAttribute (specs()[(size_t) p].id, (double) getParam (p));
    f.getParentDirectory().createDirectory(); if (! x.writeTo (f)) return false;
    presetName = f.getFileNameWithoutExtension(); return true;
}
bool CloudProcessor::loadUserPreset (const juce::File& f)
{
    auto x = juce::parseXML (f); if (x == nullptr || ! x->hasTagName ("nube")) return false;
    remember();
    for (int p = 0; p < kParams; ++p) if (! personal (p)) { const auto& s = specs()[(size_t) p]; setParam (p, juce::jlimit (s.lo, s.hi, (float) x->getDoubleAttribute (s.id, s.def))); }
    presetName = f.getFileNameWithoutExtension(); return true;
}

void CloudProcessor::surprise()
{
    remember(); auto& r = juce::Random::getSystemRandom();
    auto f = [&r] (float a, float b) { return a + (b - a) * r.nextFloat(); };
    auto e = [&f] (float a, float b) { return std::exp (f (std::log (a), std::log (b))); };
    auto chance = [&r] (float p) { return r.nextFloat() < p; };
    const bool sync = chance (0.6f); const float size = e (20, sync ? 300.0f : 480.0f);
    setParam (Pos, f (0.02f, 0.92f)); setParam (Spray, f (0, 1) * f (0.3f, 1)); setParam (Size, size); setParam (Rhythm, sync ? (float) r.nextInt (4) : 4.0f);
    setParam (Density, sync ? e (5, 120) : juce::jlimit (5.0f, 140.0f, 1000.0f / size * e (0.8f, 9)));
    setParam (Pump, chance (0.5f) ? f (0.3f, 0.95f) : 0.0f); setParam (PumpDiv, chance (0.75f) ? 2.0f : (float) r.nextInt (4)); setParam (PumpCurve, f (0.3f, 0.9f));
    setParam (Bright, e (1000, 18000)); setParam (Space, f (0.08f, 0.75f)); setParam (Advance, chance (0.3f) ? 0.0f : f (-1, 1.5f));
    setParam (Reverse, chance (0.6f) ? 0.0f : f (0, 1)); setParam (Soft, chance (0.7f) ? f (0.6f, 1) : f (0, 0.6f)); setParam (Shimmer, chance (0.5f) ? 0.0f : f (0.1f, 1)); setParam (Width, f (0.4f, 1));
    setParam (Tune, chance (0.65f) ? 0.0f : chance (0.5f) ? -12.0f : 12.0f); setParam (Detune, chance (0.8f) ? f (0, 15) : f (15, 70)); setParam (Glide, 0); setParam (Mono, 0);
    setParam (Att, chance (0.6f) ? 0.005f : e (0.02f, 0.8f)); setParam (Dec, e (0.1f, 2)); setParam (Sus, f (0.55f, 1)); setParam (Rel, e (0.15f, 3));
    setParam (Unison, chance (0.5f) ? 1.0f : (float) (2 + r.nextInt (4))); setParam (Sat, chance (0.5f) ? 0.0f : f (0.1f, 0.6f)); setParam (Sub, chance (0.6f) ? 0.0f : f (0.15f, 0.6f)); setParam (Reso, f (0, 0.45f));
    setParam (RisRhythm, 1); setParam (RisTone, chance (0.8f) ? (chance (0.5f) ? 12.0f : 24.0f) : -12.0f); setParam (RisBright, f (0.6f, 1)); setParam (RisSpace, f (0.4f, 0.9f));
    setParam (LfoRate, (float) r.nextInt (7)); setParam (LfoDest, (float) r.nextInt (3)); setParam (LfoAmt, chance (0.4f) ? 0.0f : f (0.1f, 0.7f));
    presetName = "Azar";
}

//==== guardar con el proyecto =================================================
void CloudProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto t = apvts.copyState();
    t.setProperty ("version", 2, nullptr); t.setProperty ("preset", presetName, nullptr); t.setProperty ("cc", mapToString(), nullptr);
    t.setProperty ("pro", proOpen, nullptr);
    if (auto s = currentSample())
    {
        t.setProperty ("sonido", s->factory, nullptr); t.setProperty ("nombre", s->name, nullptr); t.setProperty ("ruta", s->path, nullptr);
        t.setProperty ("cents", s->audio.cents, nullptr); t.setProperty ("afinado", s->pitched, nullptr);
        if (s->factory < 0) t.setProperty ("audio", s->packed, nullptr);
    }
    juce::MemoryOutputStream os (out, false); t.writeToStream (os);
}

void CloudProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0) return;
    auto t = juce::ValueTree::readFromData (data, (size_t) size);
    if (! t.isValid() || ! t.hasType (apvts.state.getType()) || (int) t.getProperty ("version", 0) != 2) return;
    presetName = t.getProperty ("preset").toString(); proOpen = t.getProperty ("pro", false);
    if (t.hasProperty ("cc")) mapFromString (t["cc"].toString());

    const int fac = t.getProperty ("sonido", 0);
    if (fac >= 0) { if (auto c = currentSample(); c == nullptr || c->factory != fac) loadFactory (fac); }
    else if (auto* mb = t["audio"].getBinaryData())
    {
        std::unique_ptr<juce::AudioFormatReader> rd (juce::FlacAudioFormat().createReaderFor (new juce::MemoryInputStream (*mb, true), true));
        if (rd != nullptr)
            if (auto s = decode (*rd))
            {
                s->packed = *mb; s->name = t["nombre"].toString(); s->path = t["ruta"].toString();
                s->audio.finish(); findCuts (s->audio); s->audio.cents = (float) (double) t.getProperty ("cents", 0.0); s->pitched = t.getProperty ("afinado", false);
                install (s);
            }
    }
    for (auto* prop : { "audio", "cc", "ruta" }) t.removeProperty (prop, nullptr);
    apvts.replaceState (t); past.clear(); future.clear();
}

juce::AudioProcessorEditor* CloudProcessor::createEditor() { return new CloudEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CloudProcessor(); }
