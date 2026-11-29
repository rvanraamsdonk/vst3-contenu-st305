#include "PluginEditor.h"
#include "ManualData.h"
#include "Commit.h"     // STIXMASTER_COMMIT, written at every build (cmake/commit.cmake)
#include "ui/PanelParts.h"
#include "ui/SettingsSheet.h"
#include "ui/StepGrid.h"

using namespace stixui;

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
    return { "ST-305", "A drum machine after an early-1980s programmable rhythm box",
             juce::String ("Version ") + JucePlugin_VersionString + "  (" + STIXMASTER_COMMIT + ")", cn::dots::stixMaster };
}

class StixMasterEditor::Panel : public juce::Component, private juce::Timer
{
public:
    Panel (StixMasterProcessor& p, juce::LookAndFeel& look)
        : processor (p), grid (p), sheet (p),
          fillIn (*p.apvts.getParameter (ids::fillIn), 3), variation (*p.apvts.getParameter (ids::variation), 4), mode (*p.apvts.getParameter (ids::mode), 2),
          dialogLook (look)
    {
        static const char* const levelIds[7] = { ids::levelBD, ids::levelLT, ids::levelHT, ids::levelSD, ids::levelHH, ids::levelCY, ids::levelACC };
        static const char* const levelNames[7] = { "Bass drum level", "Low tom level", "High tom level", "Snare level", "Hi-hat level (closed and open)", "Cymbal level", "Accent amount" };
        for (int i = 0; i < 7; ++i) { attach (faders[i], levelIds[i], juce::Slider::LinearVertical, 0.0f, 0.0f); describe (faders[i], levelNames[i]); }
        attach (tempo, ids::tempo, juce::Slider::RotaryHorizontalVerticalDrag, 205.0f, 515.0f);
        attach (volume, ids::volume, juce::Slider::RotaryHorizontalVerticalDrag, 240.0f, 510.0f);
        attach (tone, ids::tone, juce::Slider::RotaryHorizontalVerticalDrag, 209.0f, 511.0f);
        attach (rhythm, ids::rhythm, juce::Slider::RotaryHorizontalVerticalDrag, 360.0f, 570.0f);
        attach (sound, ids::sound, juce::Slider::RotaryHorizontalVerticalDrag, 255.0f, 465.0f);
        describe (tempo, "Tempo, when not following the host");
        describe (volume, "Volume");
        describe (tone, "Tone: soft to hard");
        describe (rhythm, "Rhythm 1 to 8 (7 and 8 have 12 steps)");
        describe (sound, "Sound to write with NOTE and REST");
        for (auto* s : { &rhythm, &sound }) s->setMouseDragSensitivity (120);
        rhythm.onValueChange = [this] { grid.repaint(); };

        for (auto* c : std::initializer_list<juce::Component*> { &fillIn, &variation, &mode, &start, &stop, &clear, &gridKey, &cogKey, &menuKey, &grid,
                                                                 &undoKey, &redoKey, &prevKey, &nextKey, &saveKey, &patternName })
            addAndMakeVisible (c);
        addChildComponent (sheet);

        fillIn.setTooltip ("Fill-in: bar B every 4, 8 or 16 bars");
        variation.setTooltip ("Variation: A, B, A then B, or fill-in");
        mode.setTooltip ("Play, or write a rhythm step by step");
        start.setTooltip ("START: the rhythm plays, from the host's transport when following it. In WRITE mode: a note on this step");
        stop.setTooltip ("STOP: the rhythm stays silent, also while the host plays; MIDI notes still sound. In WRITE mode: a rest on this step");
        clear.setTooltip ("CLEAR the bar being written (WRITE mode)");
        undoKey.setTooltip ("Undo pattern edit (Ctrl+Z after clicking the panel)");
        redoKey.setTooltip ("Redo pattern edit (Ctrl+Y after clicking the panel)");
        prevKey.setTooltip ("Previous pattern set");
        nextKey.setTooltip ("Next pattern set");
        saveKey.setTooltip ("Save all eight rhythms as a pattern set");
        patternName.setTooltip ("Pattern sets");
        gridKey.setTooltip ("Step grid");
        cogKey.setTooltip ("Settings");
        menuKey.setTooltip ("Menu");

        start.onClick = [this] { if (writing()) { processor.checkpoint(); processor.pressKey (true); } else setRun (true); };
        stop.onClick = [this] { if (writing()) { processor.checkpoint(); processor.pressKey (false); } else setRun (false); };
        clear.onClick = [this]
        {
            if (! writing()) { showHint ("CLEAR WORKS IN WRITE MODE"); return; }
            processor.checkpoint(); processor.pressClear(); grid.repaint();
        };
        gridKey.onClick = [this] { if (onToggleGrid) onToggleGrid(); };
        cogKey.onClick = [this] { cogKey.setLit (! cogKey.isLit()); sheet.setVisible (cogKey.isLit()); sheet.toFront (false); };
        menuKey.onClick = [this] { if (onMenu) onMenu (menuKey); };
        undoKey.onClick = [this] { if (processor.undo()) changed(); };
        redoKey.onClick = [this] { if (processor.redo()) changed(); };
        prevKey.onClick = [this] { stepPatternSet (-1); };
        nextKey.onClick = [this] { stepPatternSet (1); };
        saveKey.onClick = [this] { promptSave(); };
        patternName.onClick = [this] { showPatternMenu(); };
        grid.onEdited = [this] { changed(); };
        sheet.onRestore = [this] { confirmRestore(); };
        sheet.setLookAndFeel (&dialogLook);          // the kit's controls and type, as in the other Contenu instruments
        addMouseListener (this, true);              // a click anywhere outside the open settings sheet closes it

        setWantsKeyboardFocus (true);
        setSize (StixMasterEditor::baseWidth, topBar + StixMasterEditor::panelHeight + StixMasterEditor::gridHeight);
        timerCallback();
        startTimerHz (30);
    }

    ~Panel() override { removeMouseListener (this); sheet.setLookAndFeel (nullptr); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! sheet.isVisible() || e.eventComponent == nullptr) return;
        if (e.eventComponent == &sheet || sheet.isParentOf (e.eventComponent) || e.eventComponent == &cogKey) return;
        if (juce::Component::getCurrentlyModalComponent() != nullptr) return;   // a question the sheet asked
        cogKey.setLit (false); sheet.setVisible (false);
    }

    std::function<void()> onToggleGrid;
    std::function<void (juce::Component&)> onMenu;
    void setGridShown (bool shown) { grid.setVisible (shown); gridKey.setLit (shown); }

    // Ctrl+Z undoes a pattern edit, Ctrl+Y or Ctrl+Shift+Z redoes it.
    bool keyPressed (const juce::KeyPress& key) override
    {
        const auto mods = key.getModifiers();
        if (! mods.isCommandDown()) return false;
        const int k = key.getKeyCode();
        if ((k == 'Z' && ! mods.isShiftDown()) || k == 'z') { if (processor.undo()) changed(); return true; }
        if (k == 'Y' || k == 'y' || (k == 'Z' && mods.isShiftDown())) { if (processor.redo()) changed(); return true; }
        return false;
    }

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
        // top bar, left to right after the badge and the MIDI LED: undo, redo, pattern set, readout ... grid, cog, menu
        undoKey.setBounds (238, 8, 30, 24);
        redoKey.setBounds (270, 8, 30, 24);
        prevKey.setBounds (312, 8, 24, 24);
        patternName.setBounds (338, 4, 140, 32);
        nextKey.setBounds (480, 8, 24, 24);
        saveKey.setBounds (508, 8, 44, 24);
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
        g.setFont (uiFont (12.0f, Face::mono));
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
    static juce::Rectangle<float> lcdArea() { return { 560.0f, 6.0f, (float) StixMasterEditor::baseWidth - 560.0f - 252.0f, 28.0f }; }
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
    // START arms the rhythm and runs the clock; STOP stops both, so the rhythm stays silent even while the host plays
    void setRun (bool on)
    {
        for (auto* id : { ids::run, ids::rhythmOn })
            if (auto* p = processor.apvts.getParameter (id)) p->setValueNotifyingHost (on ? 1.0f : 0.0f);
    }

    // Name for screen readers and hosts, a tooltip, and double-click back to the default.
    void describe (juce::Slider& s, const juce::String& name)
    {
        s.setTitle (name);
        s.setTooltip (name);
    }

    void changed()
    {
        grid.repaint();
        timerCallback();
    }

    void showHint (const juce::String& text)
    {
        hint = text;
        hintUntil = juce::Time::getMillisecondCounter() + 2500;
        timerCallback();
    }

    void stepPatternSet (int direction)
    {
        const auto names = processor.patternSetNames();
        const int at = names.indexOf (processor.patternSetName());
        const int next = ((at < 0 ? 0 : at) + direction + names.size()) % names.size();
        if (processor.loadPatternSet (names[next])) changed();
    }

    void showPatternMenu()
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&dialogLook);
        const auto names = processor.patternSetNames();
        for (const auto& n : names)
            menu.addItem (n, true, n == processor.patternSetName(), [this, n] { if (processor.loadPatternSet (n)) changed(); });
        menu.addSeparator();
        menu.addItem ("Save as...", [this] { promptSave(); });
        const auto current = processor.patternSetName();
        menu.addItem ("Delete \"" + current + "\"...", ! StixMasterProcessor::isBuiltIn (current) && names.contains (current), false, [this, current]
        {
            juce::Component::SafePointer<Panel> safe (this);
            juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Delete pattern set",
                                                "Delete the pattern set \"" + current + "\"? The rhythms now loaded stay as they are.",
                                                "Delete", "Cancel", this,
                                                juce::ModalCallbackFunction::create ([safe, current] (int ok)
            {
                if (ok == 1 && safe != nullptr && safe->processor.deletePatternSet (current)) { safe->processor.setPatternSetName ("Unsaved"); safe->changed(); }
            }));
        });
        menu.addItem ("Open the pattern sets folder", [] { StixMasterProcessor::patternFolder().createDirectory(); StixMasterProcessor::patternFolder().revealToUser(); });
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&patternName));
    }

    void promptSave()
    {
        auto* box = new juce::AlertWindow ("Save pattern set", "Name for these eight rhythms:", juce::MessageBoxIconType::NoIcon, this);
        box->setLookAndFeel (&dialogLook);
        const auto current = processor.patternSetName();
        box->addTextEditor ("name", StixMasterProcessor::isBuiltIn (current) ? juce::String ("My rhythms") : current);
        box->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Panel> safe (this);
        box->enterModalState (true, juce::ModalCallbackFunction::create ([safe, box] (int result)
        {
            if (result != 1 || safe == nullptr) return;
            if (safe->processor.savePatternSet (box->getTextEditorContents ("name"))) safe->changed();
            else safe->showHint ("NOT SAVED: CHOOSE ANOTHER NAME");
        }), true);
    }

    void confirmRestore()
    {
        juce::Component::SafePointer<Panel> safe (this);
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Restore the factory rhythms",
                                            "This replaces all eight rhythms with the five printed factory rhythms. You can undo it with Ctrl+Z.",
                                            "Restore", "Cancel", this,
                                            juce::ModalCallbackFunction::create ([safe] (int ok)
        {
            if (ok == 1 && safe != nullptr) { safe->processor.checkpoint(); safe->processor.loadFactory(); safe->changed(); }
        }));
    }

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
        if (auto* param = processor.apvts.getParameter (id)) s.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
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
        line ("ST-305", { 68.0f, 108.0f, 82.0f, 18.0f }, 1.2f);   // the type number only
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
        stacked (g, "DOWN BEAT", { 852.0f, 93.0f, 11.0f, 63.0f }, orange, legend, 6.6f);   // two words, as printed on the unit
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ 841.7f, 123.0f }));

        // ---- front section ----
        g.setColour (legend);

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
        juce::String text = "RHYTHM " + juce::String (r + 1) + " " + vars[(int) v.getRawParameterValue (ids::variation)->load()];
        if (writing()) text = "WRITE " + juce::String (r + 1) + (processor.ledBar() == 0 ? " A" : " B");
        if (step >= 0) text += " " + juce::String (step + 1).paddedLeft ('0', 2) + "/" + juce::String (n);
        if (juce::Time::getMillisecondCounter() < hintUntil) text = hint;
        // where the clock comes from, and the tempo it runs at
        const int transport = processor.transport.load();
        const juce::String bpm = juce::String (processor.shownBpm.load(), 1) + " BPM";
        const juce::String right = transport == 2 ? "HOST " + bpm : transport == 4 ? "OFF  HOST " + bpm : transport == 1 ? "FREE " + bpm
                                 : transport == 3 ? juce::String() : "STOP " + bpm;
        undoKey.setActive (processor.canUndo()); redoKey.setActive (processor.canRedo());
        patternName.setName (processor.patternSetName(), processor.patternsEdited());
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
    TopKey undoKey { TopKey::undo }, redoKey { TopKey::redo }, prevKey { TopKey::previous }, nextKey { TopKey::next }, saveKey { TopKey::word, "SAVE" };
    PatternName patternName;
    juce::LookAndFeel& dialogLook;
    juce::TooltipWindow tooltips { this, 700 };
    juce::String hint;
    juce::uint32 hintUntil = 0;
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
    panel = std::make_unique<Panel> (p, brandLook);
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
    const auto text = juce::String ("The Contenu ST-305 uses the following third-party components.\n\n"
                                    "JUCE (audio plugin framework)\n"
                                    "VST is a registered trademark of Steinberg Media Technologies GmbH.\n\n"
                                    "Stix, Sound Master, Boss and Roland are trademarks of their owners. The Contenu ST-305 is not affiliated with or endorsed by them.\n\n"
                                    "------------------------------------------------------------\n")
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

// The owner's manual: beside the plugin (build.cmd, build.sh), in a build tree's docs, or else the copy built into the
// plugin, written out to the data folder.
static juce::File findManual()
{
    const juce::String name ("StixMaster-Manual.pdf");
    auto folder = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    for (int level = 0; level < 6 && folder.isDirectory(); ++level)
    {
        for (const auto& candidate : { folder.getChildFile (name), folder.getChildFile ("docs").getChildFile (name) })
            if (candidate.existsAsFile())
                return candidate;
        if (folder.isRoot()) break;
        folder = folder.getParentDirectory();
    }
    const auto file = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("StixMaster").getChildFile (name);
    if (file.getSize() != (juce::int64) ManualData::StixMasterManual_pdfSize)
    {
        file.getParentDirectory().createDirectory();
        file.replaceWithData (ManualData::StixMasterManual_pdf, (size_t) ManualData::StixMasterManual_pdfSize);
    }
    return file;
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
    menu.addItem ("Owner's manual", [safe]
    {
        if (const auto manual = findManual(); manual.existsAsFile()) manual.startAsProcess();
        else if (safe != nullptr)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Owner's manual",
                                                    "The owner's manual could not be opened.", "OK", safe.getComponent());
    });
    menu.addItem ("About ST-305", [safe]
    {
        if (safe != nullptr) contenu::brand::showAbout (stixMasterProduct(), safe.getComponent(), [safe] { showLicences (safe.getComponent()); });
    });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target));
}
