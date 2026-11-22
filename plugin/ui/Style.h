// StixMaster editor: panel geometry (photo coordinates), colours, type and printed-artwork helpers.
#pragma once

#include "../PluginEditor.h"
#include "FontData.h"
#include "contenu/ui/Deck.h"
#include "contenu/ui/Theme.h"

namespace stixui
{
using namespace stix;
namespace cn = contenu::colours;

inline constexpr int topBar = StixMasterEditor::barHeight;
inline constexpr float pi_f = 3.14159265f;

// The panel is laid out in the coordinates of the straight-on reference photo (950 x 523, the unit from x 22 to 948 and
// y 8 to 515) and scaled to the window. Every position below is measured from that photo.
inline constexpr float K = (float) StixMasterEditor::baseWidth / 926.0f;
inline float mx (float x) { return (x - 22.0f) * K; }
inline float my (float y) { return (y - 8.0f) * K + (float) topBar; }
inline juce::Rectangle<int> box (float x, float y, float w, float h) { return juce::Rectangle<float> (mx (x), my (y), w * K, h * K).toNearestInt(); }
inline juce::AffineTransform photoSpace() { return juce::AffineTransform::translation (-22.0f, -8.0f).scaled (K).translated (0.0f, (float) topBar); }

// Colours sampled from the photos: blue-grey matte body, off-white print, brown-orange print for WRITE functions.
inline const juce::Colour orangeBright (0xffcf7d52);     // the WRITE colour, lifted a little where the print is small
inline const juce::Colour body (0xff474c52), inset (0xff42474d), legend (0xffecebe5), orange (0xffa9603f), printDark (0xff2b2d30);

enum class Face { sans, bold, display, mono };

inline juce::Font uiFont (float size, Face face = Face::bold, float kerning = 0.0f)
{
    const auto tf = face == Face::sans ? contenu::brand::sans() : face == Face::display ? contenu::brand::display()
                  : face == Face::mono ? contenu::brand::mono() : contenu::brand::sansBold();
    return juce::Font (juce::FontOptions (tf).withHeight (size)).withExtraKerningFactor (kerning);
}

// Printed lettering: the panel's bold grotesque, slightly thickened as screen print is.
inline void print (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, float size, juce::Justification just = juce::Justification::centred, float kerning = 0.0f)
{
    juce::GlyphArrangement glyphs;
    glyphs.addFittedText (uiFont (size, Face::bold, kerning), text, r.getX(), r.getY(), r.getWidth(), r.getHeight(), just, 1, 1.0f);
    juce::Path p;
    glyphs.createPath (p);
    g.fillPath (p);
    g.strokePath (p, juce::PathStrokeType (size * 0.035f));
}

// A filled label box with lettering in another colour (white on orange = both modes, dark on orange = WRITE, dark on white = PLAY).
inline void label (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour fill, juce::Colour ink, float size = 11.0f)
{
    g.setColour (fill);
    g.fillRect (r);
    g.setColour (ink);
    print (g, text, r, size, juce::Justification::centred, 0.02f);
}

// Letters stacked top to bottom in a box (TEMPO, DOWN BEAT).
inline void stacked (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour fill, juce::Colour ink, float size)
{
    g.setColour (fill);
    g.fillRect (r);
    g.setColour (ink);
    const float h = (r.getHeight() - 4.0f) / (float) text.length();
    for (int i = 0; i < text.length(); ++i)
        print (g, text.substring (i, i + 1), { r.getX(), r.getY() + 2.0f + h * (float) i, r.getWidth(), h }, size);
}

inline juce::Point<float> polar (juce::Point<float> c, float radius, float degrees)
{
    const float a = degrees * pi_f / 180.0f;
    return { c.x + radius * std::sin (a), c.y - radius * std::cos (a) };
}

// Scale round a knob: ticks from r0 to r1, lettering at rText, from startDeg to endDeg clockwise from the top.
inline void scale (juce::Graphics& g, juce::Point<float> c, float r0, float r1, float rText, float startDeg, float endDeg, const juce::StringArray& labels, float size, float tickWidth = 1.5f)
{
    const int n = labels.size();
    for (int i = 0; i < n; ++i)
    {
        const float a = startDeg + (endDeg - startDeg) * (n > 1 ? (float) i / (float) (n - 1) : 0.0f);
        g.drawLine ({ polar (c, r0, a), polar (c, r1, a) }, tickWidth);
        print (g, labels[i], juce::Rectangle<float> (30.0f, size * 1.2f).withCentre (polar (c, rText, a)), size);
    }
}

// Matte moulded plastic: fine speckle, made once.
inline juce::Image grain()
{
    juce::Image img (juce::Image::ARGB, 256, 256, true);
    juce::Random r (305);
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
        {
            const float v = r.nextFloat();
            img.setPixelAt (x, y, v > 0.5f ? juce::Colours::white.withAlpha ((v - 0.5f) * 0.17f) : juce::Colours::black.withAlpha ((0.5f - v) * 0.26f));
        }
    return img;
}

// Forty years of use: uneven fading, fine scuffs, dust, and edges rubbed lighter. Always the same marks.
inline void patina (juce::Graphics& g, juce::Rectangle<float> unit)
{
    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (unit.toNearestInt());
    juce::Random r (1981);
    for (int i = 0; i < 80; ++i)
    {
        const juce::Point<float> c (unit.getX() + r.nextFloat() * unit.getWidth(), unit.getY() + r.nextFloat() * unit.getHeight());
        const float radius = 30.0f + r.nextFloat() * 110.0f;
        const auto col = r.nextBool() ? juce::Colours::white.withAlpha (0.030f + r.nextFloat() * 0.025f) : juce::Colours::black.withAlpha (0.045f + r.nextFloat() * 0.035f);
        g.setGradientFill (juce::ColourGradient (col, c.x, c.y, col.withAlpha (0.0f), c.x + radius, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 1.4f).withCentre (c));
    }
    for (int i = 0; i < 130; ++i)
    {
        const juce::Point<float> a (unit.getX() + r.nextFloat() * unit.getWidth(), unit.getY() + r.nextFloat() * unit.getHeight());
        const float angle = (r.nextFloat() - 0.5f) * (r.nextInt (5) == 0 ? 3.0f : 0.7f), len = 4.0f + r.nextFloat() * r.nextFloat() * 34.0f;   // short: a long straight scuff reads as a print line
        g.setColour (juce::Colours::white.withAlpha (0.025f + r.nextFloat() * 0.07f));
        g.drawLine (a.x, a.y, a.x + len * std::cos (angle), a.y + len * std::sin (angle), 0.3f + r.nextFloat() * 0.6f);
    }
    for (int i = 0; i < 700; ++i)
    {
        const float x = unit.getX() + r.nextFloat() * unit.getWidth(), y = unit.getY() + r.nextFloat() * unit.getHeight(), d = 0.4f + r.nextFloat() * 1.1f;
        g.setColour (i % 4 == 0 ? juce::Colours::black.withAlpha (0.10f + r.nextFloat() * 0.15f) : juce::Colours::white.withAlpha (0.04f + r.nextFloat() * 0.13f));
        g.fillEllipse (x, y, d, d);
    }
    // rubbed edges and corners
    for (auto edge : { juce::Rectangle<float> (unit.getX(), unit.getY(), unit.getWidth(), 5.0f), juce::Rectangle<float> (unit.getX(), 196.0f, unit.getWidth(), 5.0f),
                       juce::Rectangle<float> (unit.getX(), unit.getBottom() - 6.0f, unit.getWidth(), 6.0f) })
        for (int i = 0; i < 60; ++i)
        {
            const float x = edge.getX() + r.nextFloat() * edge.getWidth(), w = 4.0f + r.nextFloat() * 40.0f;
            g.setColour (juce::Colours::white.withAlpha (0.02f + r.nextFloat() * 0.06f));
            g.fillRect (x, edge.getY() + r.nextFloat() * edge.getHeight(), w, 0.6f + r.nextFloat() * 1.2f);
        }
}

// A recessed field in the panel: dark edge above and left, light edge below and right, and the fine inner frame line.
inline void recess (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (inset);
    g.fillRect (r);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.22f), 0.0f, r.getY(), juce::Colours::transparentBlack, 0.0f, r.getY() + 7.0f, false));
    g.fillRect (r.withHeight (7.0f));
    g.setColour (juce::Colour (0xff24272b));
    g.fillRect (r.getX(), r.getY(), r.getWidth(), 1.2f);
    g.fillRect (r.getX(), r.getY(), 1.2f, r.getHeight());
    g.setColour (juce::Colour (0xff6b7077));
    g.fillRect (r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);
    g.fillRect (r.getRight() - 1.0f, r.getY(), 1.0f, r.getHeight());
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.drawRect (r.reduced (3.2f), 0.7f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRect (r.reduced (4.0f), 0.6f);
}

}
