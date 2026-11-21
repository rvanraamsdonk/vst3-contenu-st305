#include "PluginEditor.h"
#include "FontData.h"
#include "contenu/ui/Deck.h"
#include "contenu/ui/Theme.h"

using namespace stix;
namespace cn = contenu::colours;

namespace
{
constexpr int topBar = StixMasterEditor::barHeight;
constexpr float pi_f = 3.14159265f;

// The panel is laid out in the coordinates of the straight-on reference photo (950 x 523, the unit from x 22 to 948 and
// y 8 to 515) and scaled to the window. Every position below is measured from that photo.
constexpr float K = (float) StixMasterEditor::baseWidth / 926.0f;
inline float mx (float x) { return (x - 22.0f) * K; }
inline float my (float y) { return (y - 8.0f) * K + (float) topBar; }
inline juce::Rectangle<int> box (float x, float y, float w, float h) { return juce::Rectangle<float> (mx (x), my (y), w * K, h * K).toNearestInt(); }
inline juce::AffineTransform photoSpace() { return juce::AffineTransform::translation (-22.0f, -8.0f).scaled (K).translated (0.0f, (float) topBar); }

// Colours sampled from the photos: blue-grey matte body, off-white print, brown-orange print for WRITE functions.
const juce::Colour orangeBright (0xffcf7d52);     // the WRITE colour, lifted a little where the print is small
const juce::Colour body (0xff474c52), inset (0xff42474d), legend (0xffecebe5), orange (0xffa9603f), printDark (0xff2b2d30);

enum class Face { sans, bold, display, mono, title };

struct TitleFace
{
    TitleFace() : face (juce::Typeface::createSystemTypefaceFor (FontData::MichromaRegular_ttf, FontData::MichromaRegular_ttfSize)) {}
    juce::Typeface::Ptr face;
};

juce::Font uiFont (float size, Face face = Face::bold, float kerning = 0.0f)
{
    juce::SharedResourcePointer<TitleFace> title;
    const auto tf = face == Face::sans ? contenu::brand::sans() : face == Face::display ? contenu::brand::display()
                  : face == Face::mono ? contenu::brand::mono() : face == Face::title ? title->face : contenu::brand::sansBold();
    return juce::Font (juce::FontOptions (tf).withHeight (size)).withExtraKerningFactor (kerning);
}

// Printed lettering: the panel's bold grotesque, slightly thickened as screen print is.
void print (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, float size, juce::Justification just = juce::Justification::centred, float kerning = 0.0f)
{
    juce::GlyphArrangement glyphs;
    glyphs.addFittedText (uiFont (size, Face::bold, kerning), text, r.getX(), r.getY(), r.getWidth(), r.getHeight(), just, 1, 1.0f);
    juce::Path p;
    glyphs.createPath (p);
    g.fillPath (p);
    g.strokePath (p, juce::PathStrokeType (size * 0.035f));
}

// A filled label box with lettering in another colour (white on orange = both modes, dark on orange = WRITE, dark on white = PLAY).
void label (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour fill, juce::Colour ink, float size = 11.0f)
{
    g.setColour (fill);
    g.fillRect (r);
    g.setColour (ink);
    print (g, text, r, size, juce::Justification::centred, 0.02f);
}

// Letters stacked top to bottom in a box (TEMPO, DOWN BEAT).
void stacked (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour fill, juce::Colour ink, float size)
{
    g.setColour (fill);
    g.fillRect (r);
    g.setColour (ink);
    const float h = (r.getHeight() - 4.0f) / (float) text.length();
    for (int i = 0; i < text.length(); ++i)
        print (g, text.substring (i, i + 1), { r.getX(), r.getY() + 2.0f + h * (float) i, r.getWidth(), h }, size);
}

juce::Point<float> polar (juce::Point<float> c, float radius, float degrees)
{
    const float a = degrees * pi_f / 180.0f;
    return { c.x + radius * std::sin (a), c.y - radius * std::cos (a) };
}

// Scale round a knob: ticks from r0 to r1, lettering at rText, from startDeg to endDeg clockwise from the top.
void scale (juce::Graphics& g, juce::Point<float> c, float r0, float r1, float rText, float startDeg, float endDeg, const juce::StringArray& labels, float size, float tickWidth = 1.5f)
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
juce::Image grain()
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
void patina (juce::Graphics& g, juce::Rectangle<float> unit)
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
        const float angle = (r.nextFloat() - 0.5f) * (r.nextInt (5) == 0 ? 3.0f : 0.7f), len = 5.0f + r.nextFloat() * r.nextFloat() * 90.0f;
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
void recess (juce::Graphics& g, juce::Rectangle<float> r)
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

// Slide switch: black ribbed handle in a slot (FILL-IN, VARIATION, MODE).
class SlideSwitch : public juce::Component
{
public:
    SlideSwitch (juce::RangedAudioParameter& p, int numPositions)
        : parameter (p), positions (numPositions), attachment (p, [this] (float v) { current = juce::roundToInt (v); repaint(); })
    {
        attachment.sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff101112));
        g.fillRoundedRectangle (r, 1.5f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black, 0.0f, 0.0f, juce::Colour (0xff2a2c2e), r.getWidth(), 0.0f, false));
        g.fillRect (r.reduced (2.0f));
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillRect (r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);

        const float hh = r.getHeight() * (positions == 2 ? 0.58f : 0.46f);
        const float travel = r.getHeight() - hh - 2.0f;
        auto handle = juce::Rectangle<float> (r.getX() + 1.0f, r.getY() + 1.0f + travel * (float) current / (float) (positions - 1), r.getWidth() - 2.0f, hh);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (handle.translated (0.0f, 2.5f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff36383b), handle.getX(), 0.0f, juce::Colour (0xff0b0b0c), handle.getRight(), 0.0f, false));
        g.fillRoundedRectangle (handle, 1.5f);
        const int ribs = 7;
        for (int i = 0; i < ribs; ++i)
        {
            const float y = handle.getY() + 3.0f + (handle.getHeight() - 6.0f) * (float) i / (float) (ribs - 1);
            g.setColour (juce::Colours::black.withAlpha (0.8f));
            g.fillRect (handle.getX() + 1.5f, y, handle.getWidth() - 3.0f, 1.3f);
            g.setColour (juce::Colours::white.withAlpha (0.16f));
            g.fillRect (handle.getX() + 1.5f, y - 1.0f, handle.getWidth() - 3.0f, 0.8f);
        }
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillRect (handle.getX(), handle.getY(), 1.0f, handle.getHeight());
    }

    void mouseDown (const juce::MouseEvent& e) override { pick (e); }
    void mouseDrag (const juce::MouseEvent& e) override { pick (e); }

private:
    void pick (const juce::MouseEvent& e)
    {
        const int p = juce::jlimit (0, positions - 1, (int) ((float) e.y / (float) getHeight() * (float) positions));
        if (p != current) attachment.setValueAsCompleteGesture ((float) p);
    }

    juce::RangedAudioParameter& parameter;
    int positions, current = 0;
    juce::ParameterAttachment attachment;
};

// The square START and STOP keys (a cap in a bevelled frame) and the round red CLEAR button.
class PanelKey : public juce::Button
{
public:
    explicit PanelKey (bool round) : juce::Button ({}), isRound (round) {}

    void paintButton (juce::Graphics& g, bool, bool down) override
    {
        auto r = getLocalBounds().toFloat();
        if (isRound)
        {
            const auto c = r.getCentre(); const float R = r.getWidth() * 0.5f;
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillEllipse (juce::Rectangle<float> (R * 2.1f, R * 2.1f).withCentre (c.translated (1.0f, 2.0f)));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2d2f), c.x, c.y - R, juce::Colour (0xff050505), c.x, c.y + R, false));
            g.fillEllipse (juce::Rectangle<float> (R * 2.0f, R * 2.0f).withCentre (c));
            const float d = R * (down ? 0.66f : 0.72f);
            juce::ColourGradient dome (juce::Colour (down ? 0xffd9402c : 0xffff6a4c), c.x - d * 0.3f, c.y - d * 0.35f, juce::Colour (0xff7d1409), c.x + d, c.y + d, true);
            g.setGradientFill (dome);
            g.fillEllipse (juce::Rectangle<float> (d * 2.0f, d * 2.0f).withCentre (c));
            g.setColour (juce::Colours::white.withAlpha (down ? 0.2f : 0.45f));
            g.fillEllipse (juce::Rectangle<float> (d * 0.5f, d * 0.34f).withCentre (c.translated (-d * 0.3f, -d * 0.4f)));
            return;
        }

        // The key: a black cap with sloping sides and a glossy smoked lens set into its top, as on the unit.
        juce::ColourGradient drop (juce::Colours::black.withAlpha (0.55f), r.getCentreX() + 2.0f, r.getCentreY() + 3.5f, juce::Colours::transparentBlack, r.getRight() + 9.0f, r.getCentreY() + 3.5f, true);
        g.setGradientFill (drop);
        g.fillRect (r.expanded (9.0f).translated (2.0f, 3.5f));
        r = r.reduced (4.0f);
        g.setColour (juce::Colour (0xff050506));
        g.fillRoundedRectangle (r.expanded (1.5f), 2.5f);

        const float travel = down ? 1.6f : 0.0f;
        const auto top = r.reduced (r.getWidth() * (down ? 0.10f : 0.12f)).translated (0.0f, travel);
        auto side = [&g] (juce::Point<float> a, juce::Point<float> b2, juce::Point<float> c, juce::Point<float> d, juce::Colour from, juce::Colour to, juce::Point<float> g0, juce::Point<float> g1)
        {
            juce::Path p; p.startNewSubPath (a); p.lineTo (b2); p.lineTo (c); p.lineTo (d); p.closeSubPath();
            g.setGradientFill (juce::ColourGradient (from, g0.x, g0.y, to, g1.x, g1.y, false)); g.fillPath (p);
        };
        side (r.getTopLeft(), r.getTopRight(), top.getTopRight(), top.getTopLeft(), juce::Colour (0xff2c2e31), juce::Colour (0xff53575c), { 0.0f, r.getY() }, { 0.0f, top.getY() });
        side (r.getTopLeft(), top.getTopLeft(), top.getBottomLeft(), r.getBottomLeft(), juce::Colour (0xff202224), juce::Colour (0xff3a3d41), { r.getX(), 0.0f }, { top.getX(), 0.0f });
        side (r.getTopRight(), r.getBottomRight(), top.getBottomRight(), top.getTopRight(), juce::Colour (0xff0b0b0c), juce::Colour (0xff1b1c1e), { r.getRight(), 0.0f }, { top.getRight(), 0.0f });
        side (r.getBottomLeft(), top.getBottomLeft(), top.getBottomRight(), r.getBottomRight(), juce::Colour (0xff050505), juce::Colour (0xff141516), { 0.0f, r.getBottom() }, { 0.0f, top.getBottom() });
        g.setColour (juce::Colours::white.withAlpha (0.20f));     // the ridge catches the light
        g.drawLine ({ top.getTopLeft(), top.getTopRight() }, 1.0f);
        g.drawLine ({ top.getTopLeft(), top.getBottomLeft() }, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawLine ({ r.getTopLeft(), top.getTopLeft() }, 1.0f);
        g.drawLine ({ r.getTopRight(), top.getTopRight() }, 1.0f);

        g.setColour (juce::Colour (0xff0d0e0f));
        g.fillRoundedRectangle (top, 1.5f);
        const auto lens = top.reduced (top.getWidth() * 0.055f);
        juce::ColourGradient glass (juce::Colour (down ? 0xff3b4248 : 0xff59636b), lens.getX(), lens.getY(), juce::Colour (0xff1b1f23), lens.getRight(), lens.getBottom(), false);
        glass.addColour (0.55, juce::Colour (down ? 0xff23282c : 0xff2f363b));
        g.setGradientFill (glass);
        g.fillRoundedRectangle (lens, 2.0f);
        {
            juce::Graphics::ScopedSaveState state (g);
            juce::Path clip; clip.addRoundedRectangle (lens, 2.0f);
            g.reduceClipRegion (clip);
            juce::Path band;                                      // a soft reflection across the lens
            band.startNewSubPath (lens.getX() - 2.0f, lens.getY() + lens.getHeight() * 0.62f);
            band.lineTo (lens.getX() + lens.getWidth() * 0.62f, lens.getY() - 2.0f);
            band.lineTo (lens.getX() + lens.getWidth() * 0.92f, lens.getY() - 2.0f);
            band.lineTo (lens.getX() - 2.0f, lens.getY() + lens.getHeight() * 0.95f);
            band.closeSubPath();
            g.setColour (juce::Colours::white.withAlpha (down ? 0.05f : 0.10f));
            g.fillPath (band);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (down ? 0.10f : 0.22f), lens.getX() + lens.getWidth() * 0.22f, lens.getY() + lens.getHeight() * 0.18f,
                                                     juce::Colours::transparentWhite, lens.getX() + lens.getWidth() * 0.75f, lens.getY() + lens.getHeight() * 0.18f, true));
            g.fillRect (lens);
            g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 0.0f, lens.getCentreY(), juce::Colours::black.withAlpha (0.35f), 0.0f, lens.getBottom(), false));
            g.fillRect (lens);
        }
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawRoundedRectangle (lens, 2.0f, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.drawLine (lens.getX() + 2.0f, lens.getBottom() + 0.8f, lens.getRight() - 1.0f, lens.getBottom() + 0.8f, 0.8f);
        g.drawLine (lens.getRight() + 0.8f, lens.getY() + 2.0f, lens.getRight() + 0.8f, lens.getBottom() - 1.0f, 0.8f);
    }

private:
    bool isRound;
};

// Keys of the Contenu top bar, as in the other Contenu instruments: a small key with a word, the settings cog,
// and the menu as three short bars straight on the bar.
class TopKey : public juce::Component
{
public:
    enum Kind { plain, menu, gear };
    TopKey (Kind k, juce::String t = {}) : kind (k), text (std::move (t)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    void setLit (bool on) { if (lit != on) { lit = on; repaint(); } }
    bool isLit() const { return lit; }
    std::function<void()> onClick;

    void paint (juce::Graphics& g) override
    {
        if (kind == menu)
        {
            g.setColour (cn::text.withAlpha (down ? 0.9f : 0.6f));
            for (int i = 0; i < 3; ++i)
                g.fillRoundedRectangle (5.0f, 5.0f + (float) i * 5.5f, (float) getWidth() - 10.0f, 2.2f, 1.0f);
            return;
        }
        auto face = getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (2.0f);
        g.setColour (cn::keyShadow);
        g.fillRoundedRectangle (face.translated (0.0f, 2.0f), 5.0f);
        if (down) face = face.translated (0.0f, 1.0f);
        g.setGradientFill (juce::ColourGradient (cn::keyTop, 0.0f, face.getY(), cn::keyBottom, 0.0f, face.getBottom(), false));
        g.fillRoundedRectangle (face, 5.0f);
        g.setColour (cn::keyBorder);
        g.drawRoundedRectangle (face, 5.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawLine (face.getX() + 5.0f, face.getY() + 1.2f, face.getRight() - 5.0f, face.getY() + 1.2f, 1.0f);
        if (kind == plain)
        {
            const auto led = juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ face.getX() + 11.0f, face.getCentreY() });
            if (lit) { g.setColour (cn::accent.withAlpha (0.3f)); g.fillEllipse (led.expanded (3.0f)); }
            g.setColour (lit ? cn::accent : cn::ledOff);
            g.fillEllipse (led);
            g.setColour (cn::keyText);
            g.setFont (uiFont (10.5f, Face::bold, 0.08f));
            g.drawText (text, face.withTrimmedLeft (18.0f), juce::Justification::centred);
        }
        else
        {
            const auto c = face.getCentre();
            juce::Path cog;
            const int teeth = 8;
            for (int i = 0; i < teeth * 4; ++i)
            {
                const float a = (float) i / (float) (teeth * 4) * juce::MathConstants<float>::twoPi - 0.2f;
                const float radius = (i % 4) < 2 ? 7.2f : 5.2f;
                const juce::Point<float> pt (c.x + radius * std::sin (a), c.y - radius * std::cos (a));
                if (i == 0) cog.startNewSubPath (pt); else cog.lineTo (pt);
            }
            cog.closeSubPath();
            cog.addEllipse (c.x - 2.4f, c.y - 2.4f, 4.8f, 4.8f);
            cog.setUsingNonZeroWinding (false);
            g.setColour (lit ? cn::accent : cn::keyText);
            g.fillPath (cog);
        }
    }

    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        down = false; repaint();
        if (getLocalBounds().contains (e.getPosition()) && onClick) onClick();
    }

private:
    Kind kind;
    juce::String text;
    bool lit = false, down = false;
};

// Step grid, in the Contenu look: the memory of the selected rhythm, both bars, one row per track.
// Steps are small keys; a written step is lit amber, the playing step carries an amber frame.
class StepGrid : public juce::Component
{
public:
    explicit StepGrid (StixMasterProcessor& p) : processor (p) {}

    void paint (juce::Graphics& g) override
    {
        g.fillAll (cn::background);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRect (0, 0, getWidth(), 1);
        const int rhythm = currentRhythm(), n = stepsPerBar (rhythm), group = n == 12 ? 3 : 4;
        static const char* const names[numTracks] = { "ACC", "CY", "OH", "CH", "SD", "HT", "LT", "BD" };

        // group label with a hairline, as every Contenu group has
        g.setColour (cn::muted);
        g.setFont (uiFont (10.0f, Face::bold, 0.14f));
        const juce::String title = "STEP GRID   RHYTHM " + juce::String (rhythm + 1) + "   " + juce::String (n) + " STEPS";
        g.drawText (title, juce::Rectangle<float> (16.0f, 8.0f, 300.0f, 12.0f), juce::Justification::centredLeft);
        g.setColour (cn::rule);
        g.fillRect (16.0f + 250.0f, 14.0f, (float) getWidth() - 282.0f, 1.0f);

        for (int bar = 0; bar < numBars; ++bar)
        {
            const bool barPlaying = processor.ledStep() >= 0 && processor.ledBar() == bar;
            const auto first = cell (bar, 0, n, 0);
            contenu::deck::drawLed (g, { first.getX() + 4.0f, 33.0f }, 6.0f, barPlaying);
            g.setColour (barPlaying ? cn::accent : cn::muted);
            g.setFont (uiFont (10.5f, Face::bold, 0.12f));
            g.drawText (bar == 0 ? "BAR A" : "BAR B", juce::Rectangle<float> (first.getX() + 13.0f, 27.0f, 60.0f, 12.0f), juce::Justification::centredLeft);
            g.setFont (uiFont (9.0f, Face::mono));
            for (int s = 0; s < n; ++s)
            {
                const auto c = cell (bar, s, n, 0);
                const bool playing = barPlaying && processor.ledStep() == s;
                g.setColour (playing ? cn::accent : (s % group == 0 ? cn::muted : cn::faint));
                if (s > 0 || true) g.drawText (juce::String (s + 1), juce::Rectangle<float> (c.getX(), 40.0f, c.getWidth(), 10.0f), juce::Justification::centred);
            }
        }

        for (int row = 0; row < numTracks; ++row)
        {
            g.setColour (row == 0 ? cn::accent : cn::text.withAlpha (0.8f));
            g.setFont (uiFont (10.5f, Face::bold, 0.10f));
            g.drawText (names[row], juce::Rectangle<float> (16.0f, top + rowH * (float) row, 40.0f, rowH), juce::Justification::centredLeft);
            for (int bar = 0; bar < numBars; ++bar)
                for (int s = 0; s < n; ++s)
                {
                    auto c = cell (bar, s, n, row).reduced (1.5f, 2.0f);
                    const bool on = processor.stepAt (rhythm, bar, s, trackOf (row));
                    const bool playing = processor.ledStep() == s && processor.ledBar() == bar;
                    g.setColour (cn::keyShadow);
                    g.fillRoundedRectangle (c.translated (0.0f, 1.2f), 3.0f);
                    if (on)
                    {
                        g.setColour (cn::accent.withAlpha (0.22f));
                        g.fillRoundedRectangle (c.expanded (1.5f), 4.0f);
                        g.setGradientFill (juce::ColourGradient (cn::accent.brighter (0.25f), 0.0f, c.getY(), cn::accent.darker (0.12f), 0.0f, c.getBottom(), false));
                    }
                    else
                        g.setGradientFill (juce::ColourGradient (cn::keyTop.withMultipliedBrightness (s % group == 0 ? 1.12f : 0.9f), 0.0f, c.getY(),
                                                                 cn::keyBottom.withMultipliedBrightness (s % group == 0 ? 1.12f : 0.9f), 0.0f, c.getBottom(), false));
                    g.fillRoundedRectangle (c, 3.0f);
                    g.setColour (on ? cn::accent.darker (0.5f) : cn::keyBorder);
                    g.drawRoundedRectangle (c, 3.0f, 1.0f);
                    g.setColour (juce::Colours::white.withAlpha (on ? 0.35f : 0.07f));
                    g.fillRect (c.getX() + 3.0f, c.getY() + 1.0f, c.getWidth() - 6.0f, 1.0f);
                    if (playing) { g.setColour (on ? juce::Colours::white.withAlpha (0.9f) : cn::accent.withAlpha (0.8f)); g.drawRoundedRectangle (c.reduced (0.5f), 3.0f, 1.4f); }
                }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override { paintTo = -1; touch (e); }
    void mouseDrag (const juce::MouseEvent& e) override { touch (e); }   // drag to write or clear a run of steps

private:
    static int trackOf (int row) { static const int tracks[numTracks] = { accentTrack, CY, OH, CH, SD, HT, LT, BD }; return tracks[row]; }
    int currentRhythm() const { return (int) processor.apvts.getRawParameterValue (ids::rhythm)->load(); }

    void touch (const juce::MouseEvent& e)
    {
        const int rhythm = currentRhythm(), n = stepsPerBar (rhythm);
        for (int row = 0; row < numTracks; ++row)
            for (int bar = 0; bar < numBars; ++bar)
                for (int s = 0; s < n; ++s)
                    if (cell (bar, s, n, row).contains (e.position))
                    {
                        if (paintTo < 0) paintTo = processor.stepAt (rhythm, bar, s, trackOf (row)) ? 0 : 1;
                        processor.setStep (rhythm, bar, s, trackOf (row), paintTo == 1);
                        repaint();
                        return;
                    }
    }

    // Steps sit in groups of four (three in the 12-step rhythms), the two bars side by side.
    juce::Rectangle<float> cell (int bar, int s, int n, int row) const
    {
        const int group = n == 12 ? 3 : 4;
        const float barGap = 22.0f, groupGap = 5.0f;
        const float barW = ((float) getWidth() - left - 16.0f - barGap) / 2.0f;
        const float w = (barW - groupGap * 3.0f) / (float) n;
        return { left + (float) bar * (barW + barGap) + (float) s * w + groupGap * (float) (s / group), top + rowH * (float) row, w, rowH };
    }

    StixMasterProcessor& processor;
    int paintTo = -1;
    const float left = 62.0f, top = 54.0f, rowH = 19.0f;
};

// What the hardware does not have: behind the cog.
class SettingsSheet : public juce::Component
{
public:
    static constexpr int width = 330, height = 236;

    explicit SettingsSheet (StixMasterProcessor& p) : processor (p)
    {
        setComponentID ("settings");
        addAndMakeVisible (sync);
        sync.setButtonText ("Follow the host's tempo and position");
        syncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::hostSync, sync);
        row (lt, ltAttachment, ids::tuneLT, " Hz");
        row (ht, htAttachment, ids::tuneHT, " Hz");
        row (acc, accAttachment, ids::accentVelocity, {});
        addAndMakeVisible (factory);
        factory.setButtonText ("Restore the factory rhythms");
        factory.onClick = [this] { processor.loadFactory(); if (onChanged) onChanged(); };
        setSize (width, height);
    }

    std::function<void()> onChanged;

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (cn::panel);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (cn::rule);
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (cn::muted);
        g.setFont (uiFont (10.5f, Face::bold, 0.12f));
        g.drawText ("INSTRUMENT", 16, 10, 200, 14, juce::Justification::centredLeft);
        g.setFont (uiFont (12.5f, Face::sans));
        g.setColour (cn::text);
        g.drawText ("Low tom tuning", 16, 72, 130, 22, juce::Justification::centredLeft);
        g.drawText ("High tom tuning", 16, 104, 130, 22, juce::Justification::centredLeft);
        g.drawText ("Accent from velocity", 16, 136, 130, 22, juce::Justification::centredLeft);
    }

    void resized() override
    {
        sync.setBounds (12, 34, width - 24, 24);
        lt.setBounds (148, 72, width - 164, 22);
        ht.setBounds (148, 104, width - 164, 22);
        acc.setBounds (148, 136, width - 164, 22);
        factory.setBounds (16, 186, width - 32, 30);
    }

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void row (juce::Slider& s, std::unique_ptr<SliderAttachment>& a, const char* id, const juce::String& suffix)
    {
        s.setSliderStyle (juce::Slider::LinearBar);
        s.setTextValueSuffix (suffix);
        s.setColour (juce::Slider::trackColourId, cn::accent.withAlpha (0.55f));
        s.setColour (juce::Slider::textBoxTextColourId, cn::text);
        s.setColour (juce::Slider::textBoxOutlineColourId, cn::rule);
        addAndMakeVisible (s);
        a = std::make_unique<SliderAttachment> (processor.apvts, id, s);
    }

    StixMasterProcessor& processor;
    juce::ToggleButton sync;
    juce::Slider lt, ht, acc;
    juce::TextButton factory;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment;
    std::unique_ptr<SliderAttachment> ltAttachment, htAttachment, accAttachment;
};
}

// ---------------------------------------------------------------------------------------------------------------
// The black moulded knob: a knurled skirt, a smooth cap and a white pointer block.
void PanelLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos, float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto c = area.getCentre();
    const float R = (float) s.getProperties().getWithDefault ("radius", juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 6.0f);

    // shadow on the panel, light from the upper left
    juce::ColourGradient shadow (juce::Colours::black.withAlpha (0.55f), c.x + R * 0.10f, c.y + R * 0.16f, juce::Colours::transparentBlack, c.x + R * 0.10f + R * 1.22f, c.y + R * 0.16f, true);
    shadow.addColour (0.82, juce::Colours::black.withAlpha (0.45f));
    g.setGradientFill (shadow);
    g.fillEllipse (juce::Rectangle<float> (R * 2.5f, R * 2.5f).withCentre (c.translated (R * 0.10f, R * 0.16f)));

    // skirt
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e3032), c.x - R * 0.5f, c.y - R, juce::Colour (0xff040404), c.x + R * 0.4f, c.y + R, false));
    g.fillEllipse (juce::Rectangle<float> (R * 2.0f, R * 2.0f).withCentre (c));
    for (int i = 0; i < 60; ++i)
    {
        const float a = (float) i * pi_f / 30.0f;
        const float lit = 0.5f + 0.5f * std::cos (a + 0.8f);          // brighter towards the upper left
        g.setColour (juce::Colours::white.withAlpha (0.03f + 0.20f * lit * lit));
        g.drawLine (c.x + R * 0.84f * std::sin (a), c.y - R * 0.84f * std::cos (a), c.x + R * 0.985f * std::sin (a), c.y - R * 0.985f * std::cos (a), R * 0.035f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (juce::Rectangle<float> (R * 2.0f, R * 2.0f).withCentre (c), 1.2f);

    // cap
    const float r = R * 0.80f;
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.fillEllipse (juce::Rectangle<float> (r * 2.08f, r * 2.08f).withCentre (c.translated (0.0f, r * 0.03f)));
    // Glossy black plastic: a deep black dome, a soft window reflection, a crisp glint and reflected light at the far edge.
    const auto capArea = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    juce::ColourGradient cap (juce::Colour (0xff232527), c.x - r * 0.30f, c.y - r * 0.40f, juce::Colour (0xff020202), c.x + r * 0.95f, c.y + r * 0.95f, true);
    cap.addColour (0.35, juce::Colour (0xff0d0e0f));
    g.setGradientFill (cap);
    g.fillEllipse (capArea);
    {
        juce::Graphics::ScopedSaveState state (g);
        juce::Path clip; clip.addEllipse (capArea);
        g.reduceClipRegion (clip);
        // the room's light, mirrored as a broad soft band across the upper left
        juce::Path band; band.addEllipse (juce::Rectangle<float> (r * 1.9f, r * 1.05f).withCentre ({ 0.0f, -r * 0.62f }));
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.30f), c.x - r * 0.45f, c.y - r * 0.85f, juce::Colours::transparentWhite, c.x - r * 0.1f, c.y - r * 0.05f, false));
        g.fillPath (band, juce::AffineTransform::rotation (-0.55f).translated (c.x, c.y));
        // a crisp glint
        juce::Path glint; glint.addEllipse (juce::Rectangle<float> (r * 0.62f, r * 0.20f).withCentre ({ 0.0f, -r * 0.70f }));
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillPath (glint, juce::AffineTransform::rotation (-0.62f).translated (c.x, c.y));
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillPath (glint, juce::AffineTransform::scale (0.45f, 0.5f, 0.0f, -r * 0.70f).rotated (-0.62f).translated (c.x, c.y));
        // light bounced back from the panel on the shadow side
        juce::Path back; back.addCentredArc (c.x, c.y, r * 0.90f, r * 0.90f, 0.0f, 1.55f, 2.75f, true);
        g.setColour (juce::Colour (0xff9fb0c0).withAlpha (0.13f));
        g.strokePath (back, juce::PathStrokeType (r * 0.10f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::Path rim;
    rim.addCentredArc (c.x, c.y, r - 0.6f, r - 0.6f, 0.0f, -2.3f, -0.1f, true);
    g.setColour (juce::Colours::white.withAlpha (0.42f));
    g.strokePath (rim, juce::PathStrokeType (1.1f));
    // the skirt shines too: a highlight running round its upper left shoulder
    juce::Path shoulder;
    shoulder.addCentredArc (c.x, c.y, R * 0.925f, R * 0.925f, 0.0f, -1.9f, -0.35f, true);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.strokePath (shoulder, juce::PathStrokeType (R * 0.07f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.strokePath (shoulder, juce::PathStrokeType (R * 0.02f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // pointer block
    const float a = startAngle + pos * (endAngle - startAngle);
    juce::Path pointer;
    pointer.addRoundedRectangle (-r * 0.11f, -r * 0.86f, r * 0.22f, r * 0.40f, r * 0.03f);
    const auto t = juce::AffineTransform::rotation (a).translated (c.x, c.y);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillPath (pointer, t.translated (0.8f, 1.2f));
    g.setColour (juce::Colour (0xfff3f1ea));
    g.fillPath (pointer, t);
}

// The slide pot: a grey metal bezel round a dark slot, and the black pointed cap.
void PanelLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float, float, juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearVertical) { juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0.0f, 0.0f, style, s); return; }
    const float cx = (float) x + (float) width * 0.5f, top = (float) y - 16.0f * K, bottom = (float) y + (float) height + 12.7f * K;
    const float bw = 15.0f * K;
    auto bezel = juce::Rectangle<float> (cx - bw * 0.5f, top, bw, bottom - top);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (bezel.translated (1.0f, 1.5f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffa3a6a4), bezel.getX(), 0.0f, juce::Colour (0xff626564), bezel.getRight(), 0.0f, false));
    g.fillRect (bezel);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillRect (bezel.getX(), bezel.getY(), bezel.getWidth(), 1.0f);
    auto slot = bezel.reduced (bw * 0.32f, 3.0f * K);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff050505), slot.getX(), 0.0f, juce::Colour (0xff2b2d2e), slot.getRight(), 0.0f, false));
    g.fillRect (slot);

    const float hw = 5.6f * K, hh = 17.0f * K, flat = 5.0f * K;
    juce::Path cap;
    cap.startNewSubPath (cx, sliderPos - hh);
    cap.lineTo (cx + hw, sliderPos - flat); cap.lineTo (cx + hw, sliderPos + flat);
    cap.lineTo (cx, sliderPos + hh);
    cap.lineTo (cx - hw, sliderPos + flat); cap.lineTo (cx - hw, sliderPos - flat);
    cap.closeSubPath();
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillPath (cap, juce::AffineTransform::translation (1.5f, 2.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3c3e), cx - hw, 0.0f, juce::Colour (0xff060606), cx + hw, 0.0f, false));
    g.fillPath (cap);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawLine (cx - hw, sliderPos - flat, cx, sliderPos - hh, 1.0f);
    g.drawLine (cx - hw, sliderPos - flat, cx - hw, sliderPos + flat, 1.0f);
    for (int i = -1; i <= 1; ++i)
    {
        g.setColour (juce::Colours::black);
        g.fillRect (cx - hw + 1.5f, sliderPos + 3.0f * K * (float) i, hw * 2.0f - 3.0f, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.2f));
        g.fillRect (cx - hw + 1.5f, sliderPos + 3.0f * K * (float) i - 1.0f, hw * 2.0f - 3.0f, 0.8f);
    }
}

// ---------------------------------------------------------------------------------------------------------------
contenu::brand::Product stixMasterProduct()
{
    return { "StixMaster", "A drum machine after an early-1980s programmable rhythm box",
             juce::String ("Version ") + JucePlugin_VersionString + "  (" + STIXMASTER_COMMIT + ")", cn::dots::stixMaster };
}

class StixMasterEditor::Panel : public juce::Component, private juce::Timer
{
public:
    Panel (StixMasterProcessor& p)
        : processor (p), grid (p), sheet (p),
          fillIn (*p.apvts.getParameter (ids::fillIn), 3), variation (*p.apvts.getParameter (ids::variation), 4), mode (*p.apvts.getParameter (ids::mode), 2)
    {
        static const char* const levelIds[7] = { ids::levelBD, ids::levelLT, ids::levelHT, ids::levelSD, ids::levelHH, ids::levelCY, ids::levelACC };
        for (int i = 0; i < 7; ++i) attach (faders[i], levelIds[i], juce::Slider::LinearVertical, 0.0f, 0.0f);
        attach (tempo, ids::tempo, juce::Slider::RotaryHorizontalVerticalDrag, 205.0f, 515.0f);
        attach (volume, ids::volume, juce::Slider::RotaryHorizontalVerticalDrag, 240.0f, 510.0f);
        attach (tone, ids::tone, juce::Slider::RotaryHorizontalVerticalDrag, 209.0f, 511.0f);
        attach (rhythm, ids::rhythm, juce::Slider::RotaryHorizontalVerticalDrag, 360.0f, 570.0f);
        attach (sound, ids::sound, juce::Slider::RotaryHorizontalVerticalDrag, 255.0f, 465.0f);
        for (auto* s : { &rhythm, &sound }) s->setMouseDragSensitivity (120);
        rhythm.onValueChange = [this] { grid.repaint(); };

        for (auto* c : std::initializer_list<juce::Component*> { &fillIn, &variation, &mode, &start, &stop, &clear, &gridKey, &cogKey, &menuKey, &grid })
            addAndMakeVisible (c);
        addChildComponent (sheet);

        start.onClick = [this] { if (writing()) processor.pressKey (true); else setRun (true); };
        stop.onClick = [this] { if (writing()) processor.pressKey (false); else setRun (false); };
        clear.onClick = [this] { processor.pressClear(); grid.repaint(); };
        gridKey.onClick = [this] { if (onToggleGrid) onToggleGrid(); };
        cogKey.onClick = [this] { cogKey.setLit (! cogKey.isLit()); sheet.setVisible (cogKey.isLit()); sheet.toFront (false); };
        menuKey.onClick = [this] { if (onMenu) onMenu (menuKey); };
        sheet.onChanged = [this] { grid.repaint(); };

        setSize (StixMasterEditor::baseWidth, topBar + StixMasterEditor::panelHeight + StixMasterEditor::gridHeight);
        timerCallback();
        startTimerHz (30);
    }

    std::function<void()> onToggleGrid;
    std::function<void (juce::Component&)> onMenu;
    void setGridShown (bool shown) { grid.setVisible (shown); gridKey.setLit (shown); }

    void resized() override
    {
        const int thumb = PanelLookAndFeel::thumb;
        for (int i = 0; i < 7; ++i)
            faders[i].setBounds (juce::roundToInt (mx (faderX (i))) - 16, juce::roundToInt (my (91.0f)) - thumb, 32, juce::roundToInt (72.0f * K) + 2 * thumb);
        knob (tempo, 769.5f, 121.0f, 44.0f);
        knob (rhythm, 156.7f, 356.7f, 41.7f);
        knob (volume, 299.3f, 356.0f, 35.0f);
        knob (tone, 426.0f, 356.0f, 35.0f);
        knob (sound, 547.3f, 356.7f, 41.0f);
        clear.setBounds (box (535.2f, 436.2f, 23.0f, 23.0f));
        fillIn.setBounds (box (686.7f, 281.7f, 21.6f, 61.6f));
        variation.setBounds (box (750.0f, 278.3f, 21.7f, 68.4f));
        mode.setBounds (box (814.3f, 291.7f, 21.4f, 41.6f));
        start.setBounds (box (686.0f, 379.3f, 66.7f, 65.7f).expanded (4));
        stop.setBounds (box (770.7f, 379.3f, 66.7f, 65.7f).expanded (4));
        menuKey.setBounds (StixMasterEditor::baseWidth - 40, 9, 28, 22);     // top right
        cogKey.setBounds (StixMasterEditor::baseWidth - 82, 8, 30, 24);
        gridKey.setBounds (StixMasterEditor::baseWidth - 152, 8, 62, 24);
        sheet.setTopLeftPosition (StixMasterEditor::baseWidth - 12 - SettingsSheet::width, topBar + 6);
        grid.setBounds (0, topBar + StixMasterEditor::panelHeight, StixMasterEditor::baseWidth, StixMasterEditor::gridHeight);
    }

    void paint (juce::Graphics& g) override
    {
        if (background.isNull()) renderBackground();
        g.drawImage (background, juce::Rectangle<float> (0.0f, 0.0f, (float) StixMasterEditor::baseWidth, (float) (topBar + StixMasterEditor::panelHeight)));

        // readout
        const auto lcd = lcdArea();
        {   // MIDI-in LED: lights on every incoming message
            const juce::Point<float> c (220.0f, (float) topBar * 0.5f - 0.5f);
            if (midiLevel > 0.03f) { g.setColour (cn::accent.withAlpha (0.35f * midiLevel)); g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c)); }
            g.setColour (cn::ledOff.interpolatedWith (cn::accent, midiLevel));
            g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (c));
        }
        g.setColour (cn::accent);
        g.setFont (uiFont (13.0f, Face::mono));
        g.drawText (readout, lcd.reduced (12.0f, 0.0f), juce::Justification::centredLeft);
        g.setColour (cn::muted);
        g.drawText (readoutRight, lcd.reduced (12.0f, 0.0f), juce::Justification::centredRight);

        // green LEDs at the active position of FILL-IN, VARIATION and MODE
        {
            static const char* const params[3] = { ids::fillIn, ids::variation, ids::mode };
            for (int sw = 0; sw < 3; ++sw)
            {
                const int active = (int) processor.apvts.getRawParameterValue (params[sw])->load();
                for (int p = 0; p < switchPositions (sw); ++p)
                {
                    const juce::Point<float> c (mx (switchLedX (sw)), my (switchLedY (sw, p)));
                    const float rr = 1.9f * K;
                    const bool on = p == active;
                    if (on) { g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4dff7a).withAlpha (0.45f), c.x, c.y, juce::Colours::transparentBlack, c.x + rr * 3.4f, c.y, true)); g.fillEllipse (juce::Rectangle<float> (rr * 6.8f, rr * 6.8f).withCentre (c)); }
                    g.setGradientFill (juce::ColourGradient (juce::Colour (on ? 0xffb6ffc4 : 0xff2f4a36), c.x - rr * 0.3f, c.y - rr * 0.3f, juce::Colour (on ? 0xff1fbf4c : 0xff14231a), c.x + rr, c.y + rr, true));
                    g.fillEllipse (juce::Rectangle<float> (rr * 2.0f, rr * 2.0f).withCentre (c));
                }
            }
        }

        // DOWN BEAT LED: a red dome, glowing on the first step
        const juce::Point<float> led (mx (841.7f), my (123.0f));
        const float r = 4.6f * K;
        if (ledLevel > 0.03f)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff3a24).withAlpha (0.55f * ledLevel), led.x, led.y, juce::Colours::transparentBlack, led.x + r * 3.6f, led.y, true));
            g.fillEllipse (juce::Rectangle<float> (r * 7.2f, r * 7.2f).withCentre (led));
        }
        juce::ColourGradient dome (juce::Colour (0xff5a130c).interpolatedWith (juce::Colour (0xffff5a3c), ledLevel), led.x - r * 0.3f, led.y - r * 0.3f,
                                   juce::Colour (0xff2a0705).interpolatedWith (juce::Colour (0xffc01a0c), ledLevel), led.x + r, led.y + r, true);
        g.setGradientFill (dome);
        g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (led));
        g.setColour (juce::Colours::white.withAlpha (0.25f + 0.45f * ledLevel));
        g.fillEllipse (juce::Rectangle<float> (r * 0.6f, r * 0.45f).withCentre (led.translated (-r * 0.3f, -r * 0.35f)));
    }

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    static juce::Rectangle<float> lcdArea() { return { 244.0f, 6.0f, (float) StixMasterEditor::baseWidth - 244.0f - 252.0f, 28.0f }; }
    // LEDs beside the three slide switches: 0 FILL-IN, 1 VARIATION, 2 MODE (photo coordinates).
    static int switchPositions (int sw) { return sw == 0 ? 3 : sw == 1 ? 4 : 2; }
    static float switchLedX (int sw) { return sw == 0 ? 714.5f : sw == 1 ? 777.5f : 841.5f; }
    static float switchLedY (int sw, int p)
    {
        static const float y[3][4] = { { 298.5f, 311.5f, 324.5f, 0.0f }, { 288.5f, 301.0f, 313.5f, 327.5f }, { 300.0f, 317.0f, 0.0f, 0.0f } };
        return y[sw][p];
    }
    static float faderX (int i) { static const float x[7] = { 206.7f, 269.3f, 331.7f, 395.0f, 458.3f, 521.7f, 585.0f }; return x[i]; }
    bool writing() const { return (int) processor.apvts.getRawParameterValue (ids::mode)->load() == 1; }
    void setRun (bool on) { if (auto* p = processor.apvts.getParameter (ids::run)) p->setValueNotifyingHost (on ? 1.0f : 0.0f); }

    void knob (juce::Slider& s, float cx, float cy, float skirtRadius)
    {
        const int half = juce::roundToInt (skirtRadius * K) + 6 + juce::roundToInt (skirtRadius * K * 0.3f);
        s.setBounds (juce::roundToInt (mx (cx)) - half, juce::roundToInt (my (cy)) - half, half * 2, half * 2);
        s.getProperties().set ("radius", skirtRadius * K);
    }

    void attach (juce::Slider& s, const char* id, juce::Slider::SliderStyle style, float startDeg, float endDeg)
    {
        s.setSliderStyle (style);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        if (style != juce::Slider::LinearVertical) s.setRotaryParameters (startDeg * pi_f / 180.0f, endDeg * pi_f / 180.0f, true);
        addAndMakeVisible (s);
        attachments.add (new SliderAttachment (processor.apvts, id, s));
    }

    // Everything printed or moulded, drawn once at twice the size.
    void renderBackground()
    {
        const int w = StixMasterEditor::baseWidth, h = topBar + StixMasterEditor::panelHeight;
        background = juce::Image (juce::Image::ARGB, w * 2, h * 2, true);
        juce::Graphics g (background);
        g.addTransform (juce::AffineTransform::scale (2.0f));

        // ---- top bar (Contenu) ----
        g.setGradientFill (juce::ColourGradient (cn::panel, 0.0f, 0.0f, cn::background, 0.0f, (float) topBar, false));
        g.fillRect (0, 0, w, topBar);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (0, topBar - 1, w, 1);
        contenu::brand::drawBadge (g, { 16, 0, 160, topBar }, stixMasterProduct(), cn::text);
        g.setColour (cn::muted);
        g.setFont (uiFont (9.5f, Face::bold, 0.12f));
        g.drawText ("MIDI", juce::Rectangle<float> (176.0f, 0.0f, 34.0f, (float) topBar - 1.0f), juce::Justification::centredRight);
        {
            const auto lcd = lcdArea();
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillRoundedRectangle (lcd.translated (0.0f, 1.0f), 7.0f);
            g.setColour (cn::lcdBg);
            g.fillRoundedRectangle (lcd, 7.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.45f), 0.0f, lcd.getY(), juce::Colours::transparentBlack, 0.0f, lcd.getY() + 6.0f, false));
            g.fillRoundedRectangle (lcd, 7.0f);
            g.setColour (cn::keyBorder);
            g.drawRoundedRectangle (lcd, 7.0f, 1.0f);
        }
        {   // the maker, quiet, to the left of the keys
            const auto quiet = cn::text.withAlpha (0.38f);
            const float right = (float) (w - 162);
            contenu::brand::drawMark (g, { right - 76.0f, 11.0f, 18.0f, 18.0f }, quiet, quiet);
            g.setColour (quiet);
            g.setFont (uiFont (13.0f, Face::display, 0.02f));
            g.drawText ("contenu", juce::Rectangle<float> (right - 55.0f, 0.0f, 56.0f, (float) topBar - 1.0f), juce::Justification::centredLeft);
        }

        g.addTransform (photoSpace());   // from here on: photo coordinates

        // ---- the moulded case ----
        const juce::Rectangle<float> unit (22.0f, 8.0f, 926.0f, 507.0f);
        g.setColour (body);
        g.fillRect (unit);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.07f), 22.0f, 8.0f, juce::Colours::black.withAlpha (0.10f), 948.0f, 515.0f, false));
        g.fillRect (unit);
        const auto texture = grain();
        for (float size : { 0.42f, 1.7f })      // fine moulding grain, then a coarser unevenness
        {
            g.saveState();
            g.setTiledImageFill (texture, 0, 0, size < 1.0f ? 1.0f : 0.7f);
            g.addTransform (juce::AffineTransform::scale (size));
            g.fillRect (unit.transformedBy (juce::AffineTransform::scale (1.0f / size)));
            g.restoreState();
        }

        // the raised rear section meets the front section in a step
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.10f), 0.0f, 196.0f, juce::Colours::transparentWhite, 0.0f, 201.0f, false));
        g.fillRect (22.0f, 196.0f, 926.0f, 5.0f);
        g.setColour (juce::Colour (0xff1c1e21));
        g.fillRect (22.0f, 201.0f, 926.0f, 1.6f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.38f), 0.0f, 202.6f, juce::Colours::transparentBlack, 0.0f, 214.0f, false));
        g.fillRect (22.0f, 202.6f, 926.0f, 12.0f);
        // case edges
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillRect (22.0f, 8.0f, 926.0f, 1.2f); g.fillRect (22.0f, 8.0f, 1.2f, 507.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (22.0f, 513.6f, 926.0f, 1.4f); g.fillRect (946.6f, 8.0f, 1.4f, 507.0f);

        recess (g, { 43.0f, 35.0f, 855.0f, 155.0f });
        recess (g, { 43.0f, 233.0f, 865.0f, 244.0f });
        for (auto field : { juce::Rectangle<float> (43.0f, 35.0f, 855.0f, 155.0f), juce::Rectangle<float> (43.0f, 233.0f, 865.0f, 244.0f) })
        {
            g.saveState();
            g.setTiledImageFill (texture, 31, 17, 0.9f);
            g.addTransform (juce::AffineTransform::scale (0.5f));
            g.fillRect (field.reduced (1.5f).transformedBy (juce::AffineTransform::scale (2.0f)));
            g.restoreState();
        }
        patina (g, unit);

        // ---- rear panel markings ----
        g.setColour (legend);
        for (int i = 0; i < 6; ++i)
        {
            const float x = 172.0f + 63.3f * (float) i;
            juce::Path p; p.startNewSubPath (x, 14.0f); p.lineTo (x, 21.5f); p.lineTo (x + 33.0f, 21.5f); p.lineTo (x + 33.0f, 28.0f);
            g.strokePath (p, juce::PathStrokeType (1.3f));
        }
        const auto arrow = [&g] (float x, float y) { juce::Path t; t.addTriangle (x - 3.2f, y + 2.8f, x + 3.2f, y + 2.8f, x, y - 2.8f); g.fillPath (t); };
        arrow (626.5f, 16.0f); print (g, "OUT PUT", { 600.0f, 20.5f, 54.0f, 8.0f }, 7.2f);
        arrow (690.0f, 16.0f); print (g, "FOOT SW.", { 662.0f, 20.5f, 56.0f, 8.0f }, 7.2f);
        arrow (745.5f, 16.5f); print (g, "SQ", { 750.0f, 13.0f, 14.0f, 8.0f }, 7.0f);
        arrow (784.0f, 16.5f); print (g, "OUT", { 789.0f, 13.0f, 18.0f, 8.0f }, 7.0f);
        arrow (823.5f, 16.5f); print (g, "IN", { 828.0f, 13.0f, 12.0f, 8.0f }, 7.0f);
        print (g, "TRIGGER", { 765.0f, 22.0f, 40.0f, 8.0f }, 6.6f);
        { juce::Path p; p.startNewSubPath (745.5f, 20.5f); p.lineTo (745.5f, 26.0f); p.lineTo (765.0f, 26.0f); g.strokePath (p, juce::PathStrokeType (1.1f)); }
        { juce::Path p; p.startNewSubPath (823.5f, 20.5f); p.lineTo (823.5f, 26.0f); p.lineTo (805.0f, 26.0f); g.strokePath (p, juce::PathStrokeType (1.1f)); }
        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (pi_f * 0.5f, 913.0f, 116.0f));
        print (g, "AC ADAPTOR", { 883.0f, 112.0f, 54.0f, 8.0f }, 6.6f);
        g.restoreState();
        { juce::Path t; t.addTriangle (920.0f, 113.0f, 920.0f, 121.0f, 926.5f, 117.0f); g.fillPath (t); }

        // ---- name, where the original carries its own ----
        // Three lines set to one width and one left edge, then slanted together.
        g.saveState();
        g.addTransform (juce::AffineTransform::shear (-0.22f, 0.0f).translated (118.0f * 0.22f, 0.0f));
        const auto line = [&g] (const juce::String& text, juce::Rectangle<float> r, float weight)
        {
            juce::GlyphArrangement ga;
            ga.addLineOfText (uiFont (40.0f, Face::display, 0.0f), text, 0.0f, 0.0f);
            juce::Path p; ga.createPath (p);
            p.applyTransform (p.getTransformToScaleToFit (r, false));
            g.fillPath (p); g.strokePath (p, juce::PathStrokeType (weight));
        };
        line ("STIX", { 68.0f, 83.0f, 82.0f, 30.0f }, 2.2f);
        line ("MASTER", { 68.0f, 120.0f, 82.0f, 11.5f }, 1.0f);
        line ("SM-305", { 68.0f, 138.0f, 82.0f, 14.0f }, 1.2f);
        g.restoreState();

        // ---- slide pots: names and scales ----
        static const char* const names[7] = { "BD", "LT", "HT", "SD", "OH", "CY", "ACC" };
        for (int i = 0; i < 7; ++i)
        {
            const float cx = faderX (i);
            g.setColour (legend);
            print (g, names[i], { cx - 22.0f, 55.5f, 44.0f, 13.0f }, 12.5f);
            if (i == 4) print (g, "CH", { cx - 22.0f, 43.5f, 44.0f, 13.0f }, 12.5f);
            for (int t = 0; t <= 10; ++t)
            {
                const float y = 163.0f - 7.2f * (float) t;
                g.setColour (t == 8 ? orange : legend);
                g.fillRect (cx - 27.5f, y - 0.9f, 18.5f, 1.8f);
                g.fillRect (cx + 8.5f, y - 0.9f, 17.5f, 1.8f);
                g.setColour (legend);
                print (g, juce::String (t), { cx - 40.0f, y - 3.6f, 11.0f, 7.2f }, 6.4f, juce::Justification::centredRight);
                if (i == 6) print (g, juce::String (t), { cx + 28.0f, y - 3.6f, 11.0f, 7.2f }, 6.4f, juce::Justification::centredLeft);
            }
        }

        // ---- tempo ----
        juce::StringArray twenty; for (int i = 1; i <= 20; ++i) twenty.add (juce::String (i));
        g.setColour (legend);
        scale (g, { 769.5f, 121.0f }, 47.0f, 54.0f, 60.0f, -155.0f, 155.0f, twenty, 7.2f);
        stacked (g, "TEMPO", { 691.5f, 93.0f, 15.0f, 63.0f }, legend, printDark, 11.5f);
        stacked (g, "DOWNBEAT", { 852.0f, 93.0f, 11.0f, 63.0f }, orange, legend, 7.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ 841.7f, 123.0f }));

        // ---- front section ----
        g.setColour (legend);
        {   // the maker's name sits here on the original
            juce::GlyphArrangement ga;
            ga.addFittedText (uiFont (27.0f, Face::display, -0.01f), "Stix Master", 366.0f, 245.0f, 182.0f, 30.0f, juce::Justification::centred, 1, 0.7f);
            juce::Path p; ga.createPath (p);
            g.fillPath (p); g.strokePath (p, juce::PathStrokeType (1.7f));
        }

        // rhythm selection: numbered fields wired to the switch positions
        const float boxY[6] = { 287.3f, 312.7f, 337.7f, 363.0f, 388.0f, 412.3f };
        for (int i = 0; i < 6; ++i) label (g, juce::String (i + 1), { 212.7f, boxY[i] - 8.3f, 26.6f, 16.6f }, orange, legend, 15.5f);
        label (g, "8", { 80.0f, 389.7f, 27.3f, 16.6f }, orange, legend, 15.5f);
        label (g, "7", { 80.0f, 414.4f, 27.3f, 16.6f }, orange, legend, 15.5f);
        g.setColour (legend);
        print (g, "16STEP", { 206.0f, 262.5f, 40.0f, 8.0f }, 7.0f);
        print (g, "12STEP", { 73.0f, 373.0f, 40.0f, 8.0f }, 7.0f);
        g.fillRect (225.5f, 271.5f, 1.2f, 7.0f);
        for (int i = 0; i < 5; ++i) g.fillRect (225.5f, boxY[i] + 8.3f, 1.2f, boxY[i + 1] - boxY[i] - 16.6f);
        g.fillRect (93.0f, 382.0f, 1.2f, 7.5f); g.fillRect (93.0f, 406.3f, 1.2f, 8.1f);
        const auto wire = [&g] (std::initializer_list<juce::Point<float>> pts)
        {
            juce::Path p; bool first = true;
            for (auto pt : pts) { if (first) p.startNewSubPath (pt); else p.lineTo (pt); first = false; }
            g.strokePath (p, juce::PathStrokeType (1.2f));
        };
        wire ({ { 163.0f, 318.0f }, { 163.0f, 287.3f }, { 212.7f, 287.3f } });
        wire ({ { 184.0f, 322.0f }, { 191.0f, 312.7f }, { 212.7f, 312.7f } });
        wire ({ { 198.0f, 338.5f }, { 201.0f, 337.7f }, { 212.7f, 337.7f } });
        wire ({ { 200.0f, 361.5f }, { 212.7f, 363.0f } });
        wire ({ { 193.0f, 381.0f }, { 201.0f, 388.0f }, { 212.7f, 388.0f } });
        wire ({ { 178.0f, 394.0f }, { 188.0f, 412.3f }, { 212.7f, 412.3f } });
        wire ({ { 133.0f, 391.0f }, { 127.0f, 398.0f }, { 107.3f, 398.0f } });
        wire ({ { 155.0f, 400.0f }, { 155.0f, 422.7f }, { 107.3f, 422.7f } });
        label (g, "RHYTHM", { 85.7f, 437.0f, 61.0f, 15.0f }, orange, legend, 12.0f);
        label (g, "SELECTION", { 153.0f, 437.0f, 82.0f, 15.0f }, orange, legend, 12.0f);

        // volume
        g.setColour (legend);
        scale (g, { 299.3f, 356.0f }, 38.0f, 45.0f, 51.0f, -120.0f, 150.0f, { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" }, 6.6f);
        print (g, "OFF", { 252.0f, 395.5f, 30.0f, 10.0f }, 9.0f);
        label (g, "VOL./POWER", { 253.0f, 437.0f, 97.0f, 15.0f }, orange, legend, 12.0f);

        // tone
        g.setColour (legend);
        scale (g, { 426.0f, 356.0f }, 37.5f, 44.0f, 49.5f, -151.0f, 151.0f, twenty, 5.8f);
        print (g, "SOFT", { 372.0f, 404.5f, 36.0f, 10.0f }, 9.0f);
        print (g, "HARD", { 441.0f, 404.5f, 36.0f, 10.0f }, 9.0f);
        label (g, "TONE", { 401.7f, 437.0f, 45.0f, 15.0f }, orange, legend, 12.0f);

        // sound (WRITE)
        g.setColour (orange);
        static const char* const sounds[8] = { "BD", "LT", "HT", "SD", "CH", "OH", "CY", "ACC" };
        for (int i = 0; i < 8; ++i)
        {
            const float a = -105.0f + 30.0f * (float) i;
            g.setColour (legend);
            g.drawLine ({ polar ({ 547.3f, 356.7f }, 44.0f, a), polar ({ 547.3f, 356.7f }, 52.0f, a) }, 1.5f);
            g.setColour (orange);
            print (g, sounds[i], juce::Rectangle<float> (30.0f, 10.0f).withCentre (polar ({ 547.3f, 356.7f }, 60.5f, a)), 8.6f);
        }
        label (g, "SOUND", { 521.7f, 406.7f, 51.6f, 15.0f }, orange, printDark, 12.0f);
        label (g, "CLEAR", { 565.0f, 440.0f, 51.7f, 15.0f }, orange, printDark, 12.0f);

        // switches. The position legends are a little larger and clearer than on the unit, and each position has a
        // small green LED (drawn in paint) where the unit prints a square mark.
        label (g, "FILL-IN", { 674.0f, 261.7f, 53.3f, 11.6f }, legend, printDark, 9.0f);
        label (g, "VARIATION", { 730.0f, 261.7f, 68.3f, 11.6f }, legend, printDark, 9.0f);
        label (g, "MODE", { 801.0f, 261.7f, 53.3f, 11.6f }, legend, printDark, 9.0f);
        const auto left = juce::Justification::centredLeft;
        const float size = 9.8f;
        g.setColour (legend);
        print (g, "4", { 719.5f, switchLedY (0, 0) - 5.0f, 10.0f, 10.0f }, size, left);
        print (g, "8", { 719.5f, switchLedY (0, 1) - 5.0f, 10.0f, 10.0f }, size, left);
        print (g, "16", { 719.5f, switchLedY (0, 2) - 5.0f, 14.0f, 10.0f }, size, left);
        wire ({ { 727.5f, 298.5f }, { 736.0f, 298.5f }, { 736.0f, 327.5f }, { 744.0f, 327.5f } });
        wire ({ { 727.5f, 311.5f }, { 736.0f, 311.5f } });
        wire ({ { 732.5f, 324.5f }, { 736.0f, 324.5f } });
        g.fillRect (745.2f, 326.2f, 2.6f, 2.6f);
        print (g, "FILL-IN", { 782.5f, switchLedY (1, 3) - 5.0f, 40.0f, 10.0f }, size, left);
        print (g, "PLAY", { 846.5f, switchLedY (2, 0) - 5.0f, 28.0f, 10.0f }, size, left);
        g.setColour (orangeBright);
        print (g, "A", { 782.5f, switchLedY (1, 0) - 5.0f, 12.0f, 10.0f }, size, left);
        print (g, "B", { 782.5f, switchLedY (1, 1) - 5.0f, 12.0f, 10.0f }, size, left);
        print (g, "AB", { 782.5f, switchLedY (1, 2) - 5.0f, 18.0f, 10.0f }, size, left);
        print (g, "WRITE", { 846.5f, switchLedY (2, 1) - 5.0f, 34.0f, 10.0f }, size, left);
        g.setColour (juce::Colours::black.withAlpha (0.55f));     // LED seats
        for (int sw = 0; sw < 3; ++sw)
            for (int p = 0; p < switchPositions (sw); ++p)
                g.fillEllipse (juce::Rectangle<float> (5.2f, 5.2f).withCentre ({ switchLedX (sw), switchLedY (sw, p) }));

        // what the two keys enter in WRITE: a note, a rest
        g.setColour (orange);
        g.fillRect (691.7f, 355.0f, 60.0f, 16.7f);
        g.fillRect (776.0f, 355.0f, 60.7f, 16.7f);
        wire ({ { 751.7f, 363.3f }, { 776.0f, 363.3f } });
        wire ({ { 836.7f, 363.3f }, { 864.0f, 363.3f }, { 864.0f, 325.0f } });
        g.setColour (printDark);
        {   // sixteenth note
            g.fillEllipse (717.0f, 364.0f, 5.0f, 3.8f);
            g.fillRect (721.2f, 357.0f, 1.0f, 8.6f);
            juce::Path f; f.startNewSubPath (721.6f, 357.0f); f.quadraticTo (726.0f, 358.5f, 725.0f, 362.0f);
            f.startNewSubPath (721.6f, 359.6f); f.quadraticTo (726.0f, 361.1f, 725.0f, 364.6f);
            g.strokePath (f, juce::PathStrokeType (1.0f));
        }
        {   // sixteenth rest
            juce::Path r; r.startNewSubPath (808.5f, 357.5f); r.lineTo (805.0f, 369.5f);
            g.strokePath (r, juce::PathStrokeType (1.1f));
            g.fillEllipse (803.6f, 358.6f, 2.6f, 2.6f); g.fillEllipse (802.6f, 362.4f, 2.6f, 2.6f);
            juce::Path h; h.startNewSubPath (805.0f, 360.6f); h.quadraticTo (807.0f, 361.2f, 808.0f, 359.2f);
            h.startNewSubPath (804.0f, 364.4f); h.quadraticTo (806.0f, 365.0f, 807.0f, 363.0f);
            g.strokePath (h, juce::PathStrokeType (0.9f));
        }
        label (g, "START", { 691.0f, 451.0f, 61.3f, 16.7f }, legend, printDark, 12.5f);
        label (g, "STOP", { 775.7f, 451.0f, 61.0f, 16.7f }, legend, printDark, 12.5f);
        g.setColour (legend);
        wire ({ { 752.3f, 459.3f }, { 775.7f, 459.3f } });
        wire ({ { 836.7f, 459.3f }, { 886.0f, 459.3f }, { 886.0f, 300.0f }, { 874.0f, 300.0f } });

        // the Contenu mark, quiet, in the corner of the front field
        contenu::brand::drawMark (g, { 52.0f, 455.0f, 13.0f, 13.0f }, legend.withAlpha (0.55f), cn::dots::stixMaster);
    }

    void timerCallback() override
    {
        const int step = processor.ledStep();
        const float target = step == 0 ? 1.0f : 0.0f;
        const float next = target > ledLevel ? 1.0f : ledLevel * 0.82f;
        const auto& v = processor.apvts;
        const int r = (int) v.getRawParameterValue (ids::rhythm)->load(), n = stepsPerBar (r);
        static const char* const vars[4] = { "A", "B", "AB", "FILL-IN" };
        juce::String text = "RHYTHM " + juce::String (r + 1) + "  " + vars[(int) v.getRawParameterValue (ids::variation)->load()];
        if (writing()) text = "WRITE " + juce::String (r + 1) + (processor.ledBar() == 0 ? " A" : " B");
        if (step >= 0) text += "  STEP " + juce::String (step + 1).paddedLeft ('0', 2) + "/" + juce::String (n);
        const bool sync = v.getRawParameterValue (ids::hostSync)->load() > 0.5f;
        const juce::String right = sync ? "HOST SYNC" : juce::String (tempoDialToBpm (v.getRawParameterValue (ids::tempo)->load()), 1) + " BPM";
        float midi = midiLevel * 0.75f;
        if (processor.midiActivity.load() > 0) { --processor.midiActivity; midi = 1.0f; }
        if (std::abs (next - ledLevel) > 0.01f || std::abs (midi - midiLevel) > 0.01f || text != readout || right != readoutRight)
        {
            ledLevel = next; midiLevel = midi; readout = text; readoutRight = right;
            repaint (0, 0, getWidth(), topBar);
            repaint (juce::Rectangle<float> (60.0f, 60.0f).withCentre ({ mx (841.7f), my (123.0f) }).toNearestInt());
        }
        const int switches = (int) v.getRawParameterValue (ids::fillIn)->load() * 100 + (int) v.getRawParameterValue (ids::variation)->load() * 10 + (int) v.getRawParameterValue (ids::mode)->load();
        if (switches != lastSwitches) { lastSwitches = switches; repaint (box (700.0f, 280.0f, 160.0f, 60.0f)); }
        if (step != lastStep) { lastStep = step; if (grid.isVisible()) grid.repaint(); }
    }

    StixMasterProcessor& processor;
    juce::Slider faders[7], tempo, volume, tone, rhythm, sound;
    juce::OwnedArray<SliderAttachment> attachments;
    StepGrid grid;
    SettingsSheet sheet;
    SlideSwitch fillIn, variation, mode;
    PanelKey start { false }, stop { false }, clear { true };
    TopKey gridKey { TopKey::plain, "GRID" }, cogKey { TopKey::gear }, menuKey { TopKey::menu };
    float midiLevel = 0.0f;
    juce::Image background;
    float ledLevel = 0.0f;
    int lastStep = -2, lastSwitches = -1;
    juce::String readout, readoutRight;
};

// ---------------------------------------------------------------------------------------------------------------
StixMasterEditor::DarkTheme::DarkTheme() { contenu::colours::applyTheme (true); }

StixMasterEditor::StixMasterEditor (StixMasterProcessor& p)
    : AudioProcessorEditor (p), processor (p), appWindow (*this, stixMasterProduct())
{
    setLookAndFeel (&lookAndFeel);
    panel = std::make_unique<Panel> (p);
    panel->onToggleGrid = [this] { processor.showGrid.store (! processor.showGrid.load()); applyLayout(); };
    panel->onMenu = [this] (juce::Component& target) { showMenu (target); };
    addAndMakeVisible (*panel);
    setResizable (false, false);   // sizes come in fixed steps from the menu
    applyLayout();
}

StixMasterEditor::~StixMasterEditor()
{
    panel.reset();
    setLookAndFeel (nullptr);
}

int StixMasterEditor::baseHeight() const { return barHeight + panelHeight + (processor.showGrid.load() ? gridHeight : 0); }

void StixMasterEditor::applyLayout()
{
    const int h = baseHeight(), w = processor.editorWidth.load();
    panel->setGridShown (processor.showGrid.load());
    setSize (w, juce::roundToInt ((double) w * h / baseWidth));
    resized();
}

void StixMasterEditor::resized()
{
    if (panel == nullptr) return;
    panel->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseWidth));
    panel->setBounds (0, 0, baseWidth, barHeight + panelHeight + gridHeight);
}

bool StixMasterEditor::sizeFits (int percent) const
{
    if (auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        return baseWidth * percent / 100 <= display->userArea.getWidth() && baseHeight() * percent / 100 <= display->userArea.getHeight();
    return true;
}

static void showLicences (juce::Component* centreAround)
{
    const auto text = juce::String ("StixMaster uses the following third-party components.\n\n"
                                    "JUCE (audio plugin framework)\n"
                                    "VST is a registered trademark of Steinberg Media Technologies GmbH.\n\n"
                                    "Stix, Sound Master, Boss and Roland are trademarks of their owners. StixMaster is not affiliated with or endorsed by them.\n\n"
                                    "------------------------------------------------------------\n"
                                    "Michroma (SIL Open Font License 1.1)\n\n")
                      + juce::String::createStringFromData (FontData::MichromaOFL_txt, FontData::MichromaOFL_txtSize).trim()
                      + "\n\n------------------------------------------------------------\n"
                      + contenu::brand::fontLicences();
    auto* view = new juce::TextEditor();
    view->setMultiLine (true);
    view->setReadOnly (true);
    view->setScrollbarsShown (true);
    view->setFont (juce::FontOptions (contenu::brand::sans()).withHeight (13.0f));
    view->setColour (juce::TextEditor::backgroundColourId, cn::editorBg);
    view->setColour (juce::TextEditor::textColourId, cn::text);
    view->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    view->setText (text, false);
    view->setSize (640, 520);
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (view);
    options.dialogTitle = "Third-party licences";
    options.dialogBackgroundColour = cn::editorBg;
    options.componentToCentreAround = centreAround;
    options.useNativeTitleBar = true;
    options.resizable = true;
    options.launchAsync();
}

void StixMasterEditor::showMenu (juce::Component& target)
{
    juce::Component::SafePointer<StixMasterEditor> safe (this);
    juce::PopupMenu size;
    for (int percent : { 70, 80, 90, 100, 125, 150, 200 })
        size.addItem (juce::String (percent) + "%", sizeFits (percent), std::abs (getWidth() - baseWidth * percent / 100) < 4,
                      [safe, percent] { if (safe != nullptr) { safe->processor.editorWidth.store (baseWidth * percent / 100); safe->applyLayout(); } });
    juce::PopupMenu menu;
    menu.setLookAndFeel (&brandLook);
    menu.addSubMenu ("Size", size);
    menu.addSeparator();
    contenu::standalone::addMenuItems (menu, stixMasterProduct(), this);   // the standalone app only
    menu.addItem ("About StixMaster", [safe]
    {
        if (safe != nullptr) contenu::brand::showAbout (stixMasterProduct(), safe.getComponent(), [safe] { showLicences (safe.getComponent()); });
    });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target));
}
