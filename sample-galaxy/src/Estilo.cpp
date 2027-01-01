#include "Estilo.h"
#include "BinaryData.h"
namespace galaxia
{
double (*relojPrueba)() = nullptr; Tema tm; static Colour hx (juce::uint32 c) { return Colour (0xff000000u | c); }
void Tema::pon (bool l)
{
    claro = l; fondo = hx (l ? 0xe8e8e6 : 0x2b2b2d); fondo2 = hx (l ? 0xdfdfdc : 0x242426); tarjeta = hx (l ? 0xf6f6f4 : 0x3b3b3e); tarjeta2 = hx (l ? 0xefefec : 0x333336); tinta = hx (l ? 0x171717 : 0xf0efec); gris = hx (l ? 0x70706b : 0xaeada8); linea = hx (l ? 0xcbcbc6 : 0x57575b); naranja = hx (l ? 0xff5a1f : 0xff6d35); hueco = hx (l ? 0xe2e2de : 0x1a1a1b);
}
Letra::Letra() { using namespace BinaryData; cara[0] = juce::Typeface::createSystemTypefaceFor (DMSansRegular_ttf, DMSansRegular_ttfSize); cara[1] = juce::Typeface::createSystemTypefaceFor (DMSansMedium_ttf, DMSansMedium_ttfSize); cara[2] = juce::Typeface::createSystemTypefaceFor (DMSansSemiBold_ttf, DMSansSemiBold_ttfSize); }
juce::Font Letra::de (int p, float px) const { return juce::Font (cara[p]).withPointHeight (px); }
void letrero (juce::Graphics& g, const juce::Font& f, Colour c, const String& t, RF r, J j) { g.setFont (f); g.setColour (c); g.drawText (t, r, j, true); }
void borde (juce::Graphics& g, RF r, Colour c, float rad, float w) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * 0.5f), rad, w); }
void sombra (juce::Graphics& g, RF r, float rad, float alto, float fuerza) { const float k = fuerza * (tm.claro ? 1.0f : 2.2f); constexpr int n = 7; for (int i = n; i >= 1; --i) { const float q = (float) i / n; g.setColour (juce::Colours::black.withAlpha (std::min (0.5f, k * (1.15f - q) / n * 1.9f))); g.fillRoundedRectangle (r.translated (0, alto * 0.55f).expanded (alto * q * 0.8f - alto * 0.15f), rad + alto * q * 0.7f); } }
void relieve (juce::Graphics& g, RF r, float rad, float ap)
{
    sombra (g, r, rad, 7 * (1 - ap * 0.8f) * std::min (1.0f, r.getHeight() / 40), 0.16f); const auto a = tm.claro ? juce::Colours::white : hx (0x55555a), b = tm.claro ? hx (0xeaeae7) : hx (0x3d3d41); g.setGradientFill ({ a.interpolatedWith (b, ap), 0, r.getY(), b.interpolatedWith (a, ap * 0.4f), 0, r.getBottom(), false }); g.fillRoundedRectangle (r, rad); g.setColour (tm.claro ? juce::Colours::black.withAlpha (0.10f) : juce::Colours::white.withAlpha (0.10f)); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1);
}
void traza (juce::Graphics& g, const char* svg, RF r, Colour c, float w, float lleno) { auto p = juce::Drawable::parseSVGPath (svg); const float k = r.getWidth() / 16; const auto t = juce::AffineTransform::scale (k).translated (r.getX(), r.getY()); g.setColour (c); if (lleno > 0.01f) { g.setColour (c.withMultipliedAlpha (lleno)); g.fillPath (p, t); g.setColour (c); } g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t); }
const char* const kCorazon = "M8 13.5C3.5 10.5 2 8.3 2 6a3 3 0 0 1 6-1 3 3 0 0 1 6 1c0 2.3-1.5 4.5-6 7.5z";

void puntitos (juce::Graphics& g, const char* d, PF c, float p, Colour col, float tam)
{
    int w = 0, h = 1, x = 0; for (const char* q = d; *q; ++q) { if (*q == ' ') { ++h; x = 0; } else w = std::max (w, ++x); } const float x0 = c.x - (float) w * p / 2, y0 = c.y - (float) h * p / 2, t = p * tam; int i = 0, j = 0; g.setColour (col); for (const char* q = d; *q; ++q) { if (*q == ' ') { ++j; i = 0; continue; } if (*q == '#') g.fillRoundedRectangle (x0 + ((float) i + 0.5f) * p - t / 2, y0 + ((float) j + 0.5f) * p - t / 2, t, t, t * 0.28f); ++i; }
}
void Matriz::escribe (juce::Graphics& g, const String& s, float x, float y, float p, Colour c) { g.setColour (c); const float t = p * 0.84f; for (int k = 0; k < s.length(); ++k) { const auto* d = letra (s[k]); for (int j = 0; j < 7; ++j) for (int i = 0; i < 5; ++i) if (d[j] >> (4 - i) & 1) g.fillRoundedRectangle (x + (float) (k * 6 + i) * p, y + (float) j * p, t, t, t * 0.28f); } }

const uint8_t* Matriz::letra (juce::juce_wchar c)                                    // 5 x 7
{
    static const uint8_t nada[7] = {}, num[10][7] = { { 14, 17, 17, 17, 17, 17, 14 }, { 4, 12, 4, 4, 4, 4, 14 }, { 14, 17, 1, 6, 8, 16, 31 }, { 30, 1, 1, 14, 1, 1, 30 }, { 2, 6, 10, 18, 31, 2, 2 }, { 31, 16, 30, 1, 1, 17, 14 }, { 14, 16, 16, 30, 17, 17, 14 }, { 31, 1, 2, 4, 4, 4, 4 }, { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 1, 14 } },
        abc[26][7] = { { 14, 17, 17, 31, 17, 17, 17 }, { 30, 17, 17, 30, 17, 17, 30 }, { 14, 17, 16, 16, 16, 17, 14 }, { 30, 17, 17, 17, 17, 17, 30 }, { 31, 16, 16, 30, 16, 16, 31 }, { 31, 16, 16, 30, 16, 16, 16 }, { 14, 17, 16, 23, 17, 17, 14 }, { 17, 17, 17, 31, 17, 17, 17 }, { 14, 4, 4, 4, 4, 4, 14 }, { 1, 1, 1, 1, 1, 17, 14 }, { 17, 18, 20, 24, 20, 18, 17 }, { 16, 16, 16, 16, 16, 16, 31 }, { 17, 27, 21, 21, 17, 17, 17 }, { 17, 25, 21, 21, 19, 17, 17 }, { 14, 17, 17, 17, 17, 17, 14 }, { 30, 17, 17, 30, 16, 16, 16 }, { 14, 17, 17, 17, 21, 18, 13 }, { 30, 17, 17, 30, 20, 18, 17 }, { 15, 16, 16, 14, 1, 1, 30 }, { 31, 4, 4, 4, 4, 4, 4 }, { 17, 17, 17, 17, 17, 17, 14 }, { 17, 17, 17, 17, 17, 10, 4 }, { 17, 17, 17, 21, 21, 27, 17 }, { 17, 17, 10, 4, 10, 17, 17 }, { 17, 17, 10, 4, 4, 4, 4 }, { 31, 1, 2, 4, 8, 16, 31 } },
        sos[7] = { 0, 10, 31, 10, 31, 10, 0 }, eme[7] = { 0, 0, 26, 21, 21, 21, 21 }, punto[7] = { 0, 0, 0, 0, 0, 0, 4 }, raya[7] = { 0, 0, 0, 14, 0, 0, 0 }, ka[7] = { 16, 16, 18, 20, 24, 20, 18 }, coma[7] = { 0, 0, 0, 0, 0, 4, 8 }, dos[7] = { 0, 0, 4, 0, 4, 0, 0 }, diag[7] = { 1, 1, 2, 4, 8, 16, 16 };
    if (c >= '0' && c <= '9') return num[c - '0']; if (c >= 'A' && c <= 'Z') return abc[c - 'A']; return c == '#' ? sos : c == 'm' ? eme : c == '.' ? punto : c == ',' ? coma : c == '-' ? raya : c == 'k' ? ka : c == ':' ? dos : c == '/' ? diag : nada;
}
}
