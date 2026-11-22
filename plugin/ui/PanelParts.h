// StixMaster editor: the moving parts of the panel (slide switches, keys) and the top-bar keys.
#pragma once

#include "Style.h"

namespace stixui
{
// Slide switch: black ribbed handle in a slot (FILL-IN, VARIATION, MODE).
class SlideSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    SlideSwitch (juce::RangedAudioParameter& p, int numPositions)
        : positions (numPositions), attachment (p, [this] (float v) { current = juce::roundToInt (v); repaint(); })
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
class TopKey : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Kind { plain, menu, gear, word, undo, redo, previous, next };   // word: a key with a word and no LED
    TopKey (Kind k, juce::String t = {}) : kind (k), text (std::move (t)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    void setLit (bool on) { if (lit != on) { lit = on; repaint(); } }
    bool isLit() const { return lit; }
    void setActive (bool on) { if (active != on) { active = on; repaint(); } }   // greyed when there is nothing to do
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
        const auto ink = cn::keyText.withAlpha (active ? 1.0f : 0.35f);
        if (kind == word)
        {
            g.setColour (ink);
            g.setFont (uiFont (10.5f, Face::bold, 0.08f));
            g.drawText (text, face, juce::Justification::centred);
        }
        else if (kind == undo || kind == redo)
        {
            g.setColour (ink);
            const auto area = juce::Rectangle<float> (14.0f, 14.0f).withCentre (face.getCentre());
            g.strokePath (contenu::deck::iconPath (kind == undo ? contenu::deck::Icon::undo : contenu::deck::Icon::redo, area),
                          juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else if (kind == previous || kind == next)
        {
            const auto c = face.getCentre(); const float d = kind == previous ? -1.0f : 1.0f;
            juce::Path p; p.addTriangle (c.x + d * 4.0f, c.y, c.x - d * 3.0f, c.y - 4.5f, c.x - d * 3.0f, c.y + 4.5f);
            g.setColour (ink); g.fillPath (p);
        }
        else if (kind == plain)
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

    void mouseDown (const juce::MouseEvent&) override { if (active) { down = true; repaint(); } }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const bool was = down; down = false; repaint();
        if (was && getLocalBounds().contains (e.getPosition()) && onClick) onClick();
    }

private:
    Kind kind;
    juce::String text;
    bool lit = false, down = false, active = true;
};

// The name of the loaded pattern set, on a small dark field in the top bar; a click lists the sets.
class PatternName : public juce::Component, public juce::SettableTooltipClient
{
public:
    PatternName() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    // edited: the rhythms differ from the set as loaded or saved; a small dot after the name says so, as in any editor
    void setName (const juce::String& n, bool isEdited)
    {
        if (n != name || isEdited != edited)
        {
            name = n; edited = isEdited; repaint();
            setTooltip (edited ? "Pattern sets. The rhythms have changed since \"" + name + "\" was loaded or saved: SAVE keeps them." : juce::String ("Pattern sets"));
        }
    }
    std::function<void()> onClick;

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f, 3.0f);
        g.setColour (cn::lcdBg);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (cn::keyBorder);
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
        g.setColour (cn::text.withAlpha (0.85f));
        g.setFont (uiFont (12.0f, Face::mono));
        const auto font = uiFont (12.0f, Face::mono);
        const auto text = r.reduced (9.0f, 0.0f).withTrimmedRight (edited ? 30.0f : 16.0f);
        g.drawText (name, text, juce::Justification::centredLeft, true);
        if (edited)
        {
            const float w = juce::jmin (text.getWidth(), juce::GlyphArrangement::getStringWidth (font, name));
            g.setColour (cn::warning);
            g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ text.getX() + w + 8.0f, r.getCentreY() }));
        }
        juce::Path tri; const float x = r.getRight() - 12.0f, y = r.getCentreY();
        tri.addTriangle (x - 3.5f, y - 2.0f, x + 3.5f, y - 2.0f, x, y + 2.5f);
        g.setColour (cn::muted); g.fillPath (tri);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }

private:
    juce::String name;
    bool edited = false;
};

}
