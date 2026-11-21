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

// Panel colours, from the photos: charcoal body, white legends, orange legends for what works in WRITE mode.
const juce::Colour body (0xff2a2a2c), deck (0xff1f1f21), legend (0xfff1efe8), orange (0xffe07a3a), metal (0xffc9c7c1);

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

// A legend in a thin frame, as the panel prints its control names.
void boxedLegend (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour c, float size = 11.0f)
{
    g.setColour (c);
    g.drawRect (r, 1.0f);
    g.setFont (uiFont (size, Face::bold, 0.04f));
    g.drawText (text, r, juce::Justification::centred);
}

const float dialStart = 1.25f * pi_f, dialEnd = 2.75f * pi_f;

juce::Point<float> onDial (juce::Point<float> c, float radius, float t)
{
    const float a = dialStart + t * (dialEnd - dialStart);
    return { c.x + radius * std::sin (a), c.y - radius * std::cos (a) };
}

// Tick marks and labels round a knob. labels may be shorter than count (then only ticks are drawn).
void dial (juce::Graphics& g, juce::Point<float> c, float radius, int count, const juce::StringArray& labels, juce::Colour colour, float size = 9.5f)
{
    g.setColour (colour);
    g.setFont (uiFont (size, Face::bold));
    for (int i = 0; i < count; ++i)
    {
        const float t = count > 1 ? (float) i / (float) (count - 1) : 0.0f;
        g.drawLine ({ onDial (c, radius, t), onDial (c, radius + 5.0f, t) }, 1.2f);
        if (i < labels.size())
        {
            const auto p = onDial (c, radius + 14.0f, t);
            g.drawText (labels[i], juce::Rectangle<float> (40.0f, 12.0f).withCentre (p), juce::Justification::centred);
        }
    }
}

// Vertical slide switch with two to four positions (FILL-IN, VARIATION, MODE).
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
        g.setGradientFill (juce::ColourGradient (metal.brighter (0.2f), 0.0f, 0.0f, metal.darker (0.35f), r.getWidth(), 0.0f, false));
        g.fillRoundedRectangle (r, 2.0f);
        auto slot = r.reduced (r.getWidth() * 0.28f, 5.0f);
        g.setColour (juce::Colours::black);
        g.fillRect (slot);
        const float step = positions > 1 ? (slot.getHeight() - 14.0f) / (float) (positions - 1) : 0.0f;
        auto handle = juce::Rectangle<float> (slot.getX() - 2.0f, slot.getY() + step * (float) current, slot.getWidth() + 4.0f, 14.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4d), 0.0f, handle.getY(), juce::Colour (0xff111112), 0.0f, handle.getBottom(), false));
        g.fillRoundedRectangle (handle, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        for (int i = 1; i < 4; ++i) g.fillRect (handle.getX() + 2.0f, handle.getY() + 3.0f * (float) i, handle.getWidth() - 4.0f, 0.8f);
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

// The square START and STOP keys, and the round CLEAR button.
class PanelKey : public juce::Button
{
public:
    PanelKey (bool round, juce::Colour c) : juce::Button ({}), isRound (round), colour (c) {}

    void paintButton (juce::Graphics& g, bool, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (isRound)
        {
            g.setColour (juce::Colours::black);
            g.fillEllipse (r);
            g.setGradientFill (juce::ColourGradient (colour.brighter (down ? 0.0f : 0.35f), r.getX(), r.getY(), colour.darker (0.5f), r.getRight(), r.getBottom(), false));
            g.fillEllipse (r.reduced (down ? 4.0f : 3.0f));
            return;
        }
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (r, 3.0f);
        auto top = r.reduced (down ? 8.0f : 6.0f).translated (0.0f, down ? 1.5f : 0.0f);
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.25f), 0.0f, top.getY(), colour.darker (0.3f), 0.0f, top.getBottom(), false));
        g.fillRoundedRectangle (top, 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (top, 2.0f, 1.0f);
    }

private:
    bool isRound;
    juce::Colour colour;
};

// Step grid: the memory of the selected rhythm, both bars, one row per track. A second view of the same memory.
class StepGrid : public juce::Component
{
public:
    explicit StepGrid (StixMasterProcessor& p) : processor (p) {}

    void paint (juce::Graphics& g) override
    {
        g.fillAll (cn::editorBg);
        const int rhythm = currentRhythm(), n = stepsPerBar (rhythm);
        static const char* const names[numTracks] = { "ACC", "CY", "OH", "CH", "SD", "HT", "LT", "BD" };
        static const int tracks[numTracks] = { accentTrack, CY, OH, CH, SD, HT, LT, BD };
        g.setFont (uiFont (11.0f, Face::bold, 0.04f));
        for (int bar = 0; bar < numBars; ++bar)
        {
            g.setColour (cn::muted);
            g.drawText (bar == 0 ? "A" : "B", cell (bar, 0, n, -1).withWidth (cellW (n) * (float) n), juce::Justification::centred);
        }
        for (int row = 0; row < numTracks; ++row)
        {
            g.setColour (row == 0 ? orange : cn::muted);
            g.drawText (names[row], juce::Rectangle<float> (12.0f, top + rowH * (float) row, 40.0f, rowH), juce::Justification::centredLeft);
            for (int bar = 0; bar < numBars; ++bar)
                for (int s = 0; s < n; ++s)
                {
                    auto c = cell (bar, s, n, row).reduced (1.5f);
                    const bool on = processor.stepAt (rhythm, bar, s, tracks[row]);
                    const bool beat = s % (n == 12 ? 3 : 4) == 0;
                    const bool playing = processor.ledStep() == s && processor.ledBar() == bar;
                    g.setColour (on ? (row == 0 ? orange : cn::accent) : (beat ? cn::rule.brighter (0.15f) : cn::rule));
                    g.fillRoundedRectangle (c, 2.5f);
                    if (playing) { g.setColour (juce::Colours::white.withAlpha (on ? 0.9f : 0.35f)); g.drawRoundedRectangle (c, 2.5f, 1.4f); }
                }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int rhythm = currentRhythm(), n = stepsPerBar (rhythm);
        static const int tracks[numTracks] = { accentTrack, CY, OH, CH, SD, HT, LT, BD };
        for (int row = 0; row < numTracks; ++row)
            for (int bar = 0; bar < numBars; ++bar)
                for (int s = 0; s < n; ++s)
                    if (cell (bar, s, n, row).contains (e.position))
                    {
                        processor.setStep (rhythm, bar, s, tracks[row], ! processor.stepAt (rhythm, bar, s, tracks[row]));
                        repaint();
                        return;
                    }
    }

private:
    int currentRhythm() const { return (int) processor.apvts.getRawParameterValue (ids::rhythm)->load(); }
    float cellW (int n) const { return (((float) getWidth() - left - 24.0f) / 2.0f - 8.0f) / (float) n; }
    juce::Rectangle<float> cell (int bar, int s, int n, int row) const
    {
        const float barW = ((float) getWidth() - left - 24.0f) / 2.0f;
        return { left + (float) bar * (barW + 8.0f) + (float) s * cellW (n), row < 0 ? 4.0f : top + rowH * (float) row, cellW (n), row < 0 ? 16.0f : rowH };
    }

    StixMasterProcessor& processor;
    const float left = 56.0f, top = 24.0f, rowH = 20.0f;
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
void PanelLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos, float startAngle, float endAngle, juce::Slider&)
{
    const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f;
    const auto c = area.getCentre();
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (juce::Rectangle<float> (r * 2.2f, r * 2.2f).withCentre (c.translated (0.0f, 3.0f)));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d3d40), c.x, c.y - r, juce::Colour (0xff0c0c0d), c.x, c.y + r, false));
    g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a2c), c.x, c.y - r * 0.7f, juce::Colour (0xff18181a), c.x, c.y + r * 0.7f, false));
    g.fillEllipse (juce::Rectangle<float> (r * 1.5f, r * 1.5f).withCentre (c));
    const float a = startAngle + pos * (endAngle - startAngle);
    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -r + 3.0f, 4.0f, r * 0.42f, 1.5f);
    g.setColour (legend);
    g.fillPath (pointer, juce::AffineTransform::rotation (a).translated (c.x, c.y));
}

void PanelLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float, float, juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearVertical) { juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0.0f, 0.0f, style, s); return; }
    const float cx = (float) x + (float) width * 0.5f;
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (cx - 3.5f, (float) y - 4.0f, 7.0f, (float) height + 8.0f, 2.0f);
    g.setColour (legend.withAlpha (0.9f));
    g.fillRect (cx - 5.5f, (float) y - 6.0f, 1.2f, (float) height + 12.0f);
    g.fillRect (cx + 4.3f, (float) y - 6.0f, 1.2f, (float) height + 12.0f);
    auto cap = juce::Rectangle<float> (22.0f, 16.0f).withCentre ({ cx, sliderPos });
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3e3e41), 0.0f, cap.getY(), juce::Colour (0xff0e0e0f), 0.0f, cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.3f));
    for (int i = -1; i <= 1; ++i) g.fillRect (cap.getX() + 3.0f, cap.getCentreY() + 3.5f * (float) i - 0.4f, cap.getWidth() - 6.0f, 0.8f);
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
        for (int i = 0; i < 7; ++i) attach (faders[i], levelIds[i], juce::Slider::LinearVertical);
        attach (tempo, ids::tempo, juce::Slider::RotaryHorizontalVerticalDrag);
        attach (volume, ids::volume, juce::Slider::RotaryHorizontalVerticalDrag);
        attach (tone, ids::tone, juce::Slider::RotaryHorizontalVerticalDrag);
        attach (rhythm, ids::rhythm, juce::Slider::RotaryHorizontalVerticalDrag);
        attach (sound, ids::sound, juce::Slider::RotaryHorizontalVerticalDrag);
        for (auto* s : { &rhythm, &sound }) s->setMouseDragSensitivity (120);
        rhythm.onValueChange = [this] { grid.repaint(); };

        for (auto* c : std::initializer_list<juce::Component*> { &fillIn, &variation, &mode, &start, &stop, &clear, &gridKey, &cogKey, &menuKey, &grid })
            addAndMakeVisible (c);
        addChildComponent (sheet);

        start.onClick = [this] { if (writing()) processor.pressKey (true); else setRun (true); };
        stop.onClick = [this] { if (writing()) processor.pressKey (false); else setRun (false); };
        clear.onClick = [this] { processor.pressClear(); grid.repaint(); };
        gridKey.setClickingTogglesState (true);
        gridKey.onClick = [this] { if (onToggleGrid) onToggleGrid(); };
        cogKey.setIcon (contenu::deck::Icon::gear);
        cogKey.setClickingTogglesState (true);
        cogKey.onClick = [this] { sheet.setVisible (cogKey.getToggleState()); sheet.toFront (false); };
        menuKey.onClick = [this] { if (onMenu) onMenu (menuKey); };
        sheet.onChanged = [this] { grid.repaint(); };

        setSize (StixMasterEditor::baseWidth, topBar + StixMasterEditor::panelHeight + StixMasterEditor::gridHeight);
        timerCallback();
        startTimerHz (30);
    }

    std::function<void()> onToggleGrid;
    std::function<void (juce::Component&)> onMenu;
    void setGridShown (bool shown) { grid.setVisible (shown); gridKey.setToggleState (shown, juce::dontSendNotification); }

    void resized() override
    {
        const int py = topBar;
        for (int i = 0; i < 7; ++i) faders[i].setBounds (faderX (i) - 16, py + 62, 32, 116);
        tempo.setBounds (818, py + 70, 76, 76);
        rhythm.setBounds (96, py + 268, 84, 84);
        volume.setBounds (262, py + 276, 68, 68);
        tone.setBounds (412, py + 276, 68, 68);
        sound.setBounds (566, py + 268, 84, 84);
        clear.setBounds (592, py + 388, 30, 30);
        fillIn.setBounds (742, py + 250, 22, 62);
        variation.setBounds (812, py + 250, 22, 62);
        mode.setBounds (888, py + 250, 22, 44);
        start.setBounds (740, py + 352, 74, 66);
        stop.setBounds (838, py + 352, 74, 66);
        gridKey.setBounds (StixMasterEditor::baseWidth - 210, 6, 56, 28);
        cogKey.setBounds (StixMasterEditor::baseWidth - 148, 6, 32, 28);
        menuKey.setBounds (StixMasterEditor::baseWidth - 44, 6, 32, 28);
        sheet.setTopLeftPosition (StixMasterEditor::baseWidth - 12 - SettingsSheet::width, topBar + 6);
        grid.setBounds (0, topBar + StixMasterEditor::panelHeight, StixMasterEditor::baseWidth, StixMasterEditor::gridHeight);
    }

    void paint (juce::Graphics& g) override
    {
        const int w = StixMasterEditor::baseWidth;
        const float py = (float) topBar;

        // ---- top bar: badge, readout, quiet maker ----
        g.setGradientFill (juce::ColourGradient (cn::panel, 0.0f, 0.0f, cn::background, 0.0f, py, false));
        g.fillRect (0, 0, w, topBar);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (0, topBar - 1, w, 1);
        contenu::brand::drawBadge (g, { 16, 0, 220, topBar }, stixMasterProduct(), cn::text);
        auto lcd = juce::Rectangle<float> (250.0f, 6.0f, 420.0f, 28.0f);
        g.setColour (cn::lcdBg);
        g.fillRoundedRectangle (lcd, 4.0f);
        g.setColour (cn::accent);
        g.setFont (uiFont (13.0f, Face::mono));
        g.drawText (readout, lcd.reduced (12.0f, 0.0f), juce::Justification::centredLeft);
        g.setColour (cn::muted);
        g.drawText (readoutRight, lcd.reduced (12.0f, 0.0f), juce::Justification::centredRight);
        contenu::brand::drawMaker (g, { w - 136, 11, 84, 18 }, cn::muted);

        // ---- body and the two decks ----
        g.setColour (body);
        g.fillRect (0.0f, py, (float) w, (float) StixMasterEditor::panelHeight);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), 0.0f, py, juce::Colours::transparentWhite, 0.0f, py + 120.0f, false));
        g.fillRect (0.0f, py, (float) w, 120.0f);
        const auto upper = juce::Rectangle<float> (14.0f, py + 14.0f, (float) w - 28.0f, 190.0f);
        const auto lower = juce::Rectangle<float> (14.0f, py + 216.0f, (float) w - 28.0f, 220.0f);
        for (auto d : { upper, lower })
        {
            g.setColour (deck);
            g.fillRoundedRectangle (d, 3.0f);
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.drawRoundedRectangle (d, 3.0f, 1.5f);
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.drawRoundedRectangle (d.reduced (2.0f), 2.0f, 1.0f);
        }

        // ---- upper deck: name, sliders, tempo, down beat ----
        g.setColour (legend);
        g.setFont (uiFont (30.0f, Face::title, 0.02f));
        g.drawText ("STIX", 34, topBar + 66, 180, 34, juce::Justification::centredLeft);
        g.setFont (uiFont (13.0f, Face::title, 0.04f));
        g.drawText ("MASTER", 36, topBar + 100, 180, 16, juce::Justification::centredLeft);
        g.drawText ("SM305", 36, topBar + 118, 180, 16, juce::Justification::centredLeft);
        contenu::brand::drawMark (g, { 150.0f, py + 100.0f, 30.0f, 30.0f }, legend, cn::dots::stixMaster);

        static const char* const faderNames[7] = { "BD", "LT", "HT", "SD", "HH", "CY", "ACC" };
        for (int i = 0; i < 7; ++i)
        {
            const float x = (float) faderX (i);
            g.setColour (legend);
            g.setFont (uiFont (12.0f, Face::bold, 0.04f));
            g.drawText (faderNames[i], juce::Rectangle<float> (x - 30.0f, py + 30.0f, 60.0f, 14.0f), juce::Justification::centred);
            g.setFont (uiFont (7.5f, Face::bold));
            for (int t = 0; t <= 10; ++t)
            {
                const float y = py + 70.0f + 100.0f * (1.0f - (float) t / 10.0f);
                g.fillRect (x - 26.0f, y - 0.5f, 14.0f, 1.0f);
                g.fillRect (x + 12.0f, y - 0.5f, 14.0f, 1.0f);
                g.drawText (juce::String (t), juce::Rectangle<float> (x - 38.0f, y - 5.0f, 10.0f, 10.0f), juce::Justification::centredRight);
            }
        }

        juce::StringArray twenty; for (int i = 1; i <= 20; ++i) twenty.add (juce::String (i));
        dial (g, { 856.0f, py + 108.0f }, 40.0f, 20, twenty, legend, 8.0f);
        boxedLegend (g, "TEMPO", { 762.0f, py + 150.0f, 52.0f, 16.0f }, legend);
        const auto led = juce::Point<float> (928.0f, py + 108.0f);
        g.setColour (juce::Colours::black);
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (led));
        g.setColour (juce::Colour (0xffff3b30).withAlpha (0.15f + 0.85f * ledLevel));
        g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (led));
        if (ledLevel > 0.05f) { g.setColour (juce::Colour (0xffff3b30).withAlpha (0.25f * ledLevel)); g.fillEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (led)); }
        boxedLegend (g, "DOWN BEAT", { 892.0f, py + 150.0f, 72.0f, 16.0f }, orange, 9.5f);

        // ---- lower deck: rhythm, volume, tone, sound, clear, switches, keys ----
        g.setColour (legend);
        g.setFont (uiFont (17.0f, Face::title, 0.02f));
        g.drawText ("StixMaster", juce::Rectangle<float> (300.0f, py + 226.0f, 240.0f, 22.0f), juce::Justification::centred);

        dial (g, { 138.0f, py + 310.0f }, 44.0f, 8, { "1", "2", "3", "4", "5", "6", "7", "8" }, legend, 11.0f);
        g.setFont (uiFont (8.0f, Face::bold, 0.04f));
        g.setColour (legend);
        g.drawText ("16 STEP: 1 TO 6", juce::Rectangle<float> (78.0f, py + 366.0f, 120.0f, 10.0f), juce::Justification::centred);
        g.setColour (orange);
        g.drawText ("12 STEP: 7, 8", juce::Rectangle<float> (78.0f, py + 377.0f, 120.0f, 10.0f), juce::Justification::centred);
        boxedLegend (g, "RHYTHM SELECTION", { 72.0f, py + 394.0f, 132.0f, 18.0f }, legend);

        dial (g, { 296.0f, py + 310.0f }, 36.0f, 11, { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" }, legend, 8.5f);
        boxedLegend (g, "VOLUME", { 262.0f, py + 394.0f, 68.0f, 18.0f }, legend);

        dial (g, { 446.0f, py + 310.0f }, 36.0f, 20, twenty, legend, 7.5f);
        g.setFont (uiFont (9.0f, Face::bold, 0.04f));
        g.setColour (legend);
        g.drawText ("SOFT", juce::Rectangle<float> (392.0f, py + 362.0f, 40.0f, 10.0f), juce::Justification::centred);
        g.drawText ("HARD", juce::Rectangle<float> (462.0f, py + 362.0f, 40.0f, 10.0f), juce::Justification::centred);
        boxedLegend (g, "TONE", { 420.0f, py + 394.0f, 52.0f, 18.0f }, legend);

        dial (g, { 608.0f, py + 310.0f }, 44.0f, 8, { "BD", "LT", "HT", "SD", "CH", "OH", "CY", "ACC" }, orange, 10.0f);
        boxedLegend (g, "SOUND", { 540.0f, py + 394.0f, 46.0f, 18.0f }, orange);
        boxedLegend (g, "CLEAR", { 628.0f, py + 394.0f, 50.0f, 18.0f }, orange);

        const auto sw = [&] (const char* name, float x, juce::Colour c, std::initializer_list<const char*> positions, float top, float height)
        {
            boxedLegend (g, name, { x - 34.0f, py + 224.0f, 68.0f, 15.0f }, c, 9.0f);
            g.setFont (uiFont (8.5f, Face::bold, 0.03f));
            g.setColour (c);
            int i = 0; const float n = (float) positions.size();
            for (auto* p : positions) { g.drawText (p, juce::Rectangle<float> (x + 16.0f, top + 5.0f + (height - 24.0f) * (float) i / juce::jmax (1.0f, n - 1.0f), 44.0f, 14.0f), juce::Justification::centredLeft); ++i; }
        };
        sw ("FILL-IN", 753.0f, legend, { "4", "8", "16" }, py + 250.0f, 62.0f);
        sw ("VARIATION", 823.0f, legend, { "A", "B", "AB", "FILL-IN" }, py + 250.0f, 62.0f);
        sw ("MODE", 899.0f, legend, { "PLAY", "WRITE" }, py + 250.0f, 44.0f);

        // note and rest above the keys: what they enter in WRITE mode
        g.setColour (orange);
        g.drawRect (juce::Rectangle<float> (750.0f, py + 326.0f, 54.0f, 18.0f), 1.0f);
        g.drawRect (juce::Rectangle<float> (848.0f, py + 326.0f, 54.0f, 18.0f), 1.0f);
        g.setFont (uiFont (10.0f, Face::bold, 0.04f));
        g.drawText ("NOTE", juce::Rectangle<float> (750.0f, py + 326.0f, 54.0f, 18.0f), juce::Justification::centred);
        g.drawText ("REST", juce::Rectangle<float> (848.0f, py + 326.0f, 54.0f, 18.0f), juce::Justification::centred);
        boxedLegend (g, "START", { 748.0f, py + 422.0f, 58.0f, 12.0f }, legend, 9.5f);
        boxedLegend (g, "STOP", { 846.0f, py + 422.0f, 58.0f, 12.0f }, legend, 9.5f);
    }

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    static int faderX (int i) { return 262 + i * 76; }
    bool writing() const { return (int) processor.apvts.getRawParameterValue (ids::mode)->load() == 1; }
    void setRun (bool on) { if (auto* p = processor.apvts.getParameter (ids::run)) p->setValueNotifyingHost (on ? 1.0f : 0.0f); }

    void attach (juce::Slider& s, const char* id, juce::Slider::SliderStyle style)
    {
        s.setSliderStyle (style);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (dialStart, dialEnd, true);
        addAndMakeVisible (s);
        attachments.add (new SliderAttachment (processor.apvts, id, s));
    }

    void timerCallback() override
    {
        const int step = processor.ledStep();
        const bool lit = writing() ? step == 0 : (step == 0);
        const float target = lit ? 1.0f : 0.0f;
        const float next = target > ledLevel ? 1.0f : ledLevel * 0.82f;
        const auto& v = processor.apvts;
        const int r = (int) v.getRawParameterValue (ids::rhythm)->load(), n = stepsPerBar (r);
        static const char* const vars[4] = { "A", "B", "AB", "FILL-IN" };
        juce::String text = "RHYTHM " + juce::String (r + 1) + "  " + vars[(int) v.getRawParameterValue (ids::variation)->load()];
        if (writing()) text = "WRITE " + juce::String (r + 1) + (processor.ledBar() == 0 ? " A" : " B");
        if (step >= 0) text += "  STEP " + juce::String (step + 1).paddedLeft ('0', 2) + "/" + juce::String (n);
        const bool sync = v.getRawParameterValue (ids::hostSync)->load() > 0.5f;
        const juce::String right = sync ? "HOST SYNC" : juce::String (tempoDialToBpm (v.getRawParameterValue (ids::tempo)->load()), 1) + " BPM";
        if (std::abs (next - ledLevel) > 0.01f || text != readout || right != readoutRight)
        {
            ledLevel = next; readout = text; readoutRight = right;
            repaint (0, 0, getWidth(), topBar);
            repaint (900, topBar + 90, 60, 40);
        }
        if (step != lastStep) { lastStep = step; if (grid.isVisible()) grid.repaint(); }
    }

    StixMasterProcessor& processor;
    juce::Slider faders[7], tempo, volume, tone, rhythm, sound;
    juce::OwnedArray<SliderAttachment> attachments;
    StepGrid grid;
    SettingsSheet sheet;
    SlideSwitch fillIn, variation, mode;
    PanelKey start { false, juce::Colour (0xff2c2f36) }, stop { false, juce::Colour (0xff2c2f36) }, clear { true, juce::Colour (0xffd0352b) };
    contenu::deck::Key gridKey { "GRID", {}, contenu::deck::Key::Style::small }, cogKey { {}, {}, contenu::deck::Key::Style::small }, menuKey { "...", {}, contenu::deck::Key::Style::small };
    float ledLevel = 0.0f;
    int lastStep = -2;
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
    for (int percent : { 75, 100, 125, 150, 175, 200 })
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
