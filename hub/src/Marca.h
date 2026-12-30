#pragma once
// El pictograma de Firmament: una boveda con una estrella que cae. Es el mismo en todos los plugins y en la aplicacion.
namespace firmament
{
inline juce::Path marca()                                                           // dibujada en un cuadro de 100 x 100
{
    juce::Path arco, p; arco.addCentredArc (50, 50, 40, 40, 0, juce::degreesToRadians (-122.0f), juce::degreesToRadians (122.0f), true); juce::PathStrokeType (11, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (p, arco, juce::AffineTransform(), 4.0f);
    juce::Path e, orilla; const float x = 50, y = 61, rx = 18, ry = 30, k = 0.21f; e.startNewSubPath (x, y - ry); e.quadraticTo (x + rx * k, y - ry * k, x + rx, y); e.quadraticTo (x + rx * k, y + ry * k, x, y + ry); e.quadraticTo (x - rx * k, y + ry * k, x - rx, y); e.quadraticTo (x - rx * k, y - ry * k, x, y - ry); e.closeSubPath(); juce::PathStrokeType (6, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (orilla, e, juce::AffineTransform(), 4.0f); p.addPath (e); p.addPath (orilla); p.setUsingNonZeroWinding (true); return p;
}
inline void pon (juce::Graphics& g, float x, float centroY, float lado, juce::Colour c) { g.setColour (c); g.fillPath (marca(), juce::AffineTransform::translation (-50, -50.5f).scaled (lado / 91).translated (x + lado / 2, centroY)); }
}
