// StixMaster editor: the step grid.
#pragma once

#include "Style.h"

namespace stixui
{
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
                g.drawText (juce::String (s + 1), juce::Rectangle<float> (c.getX(), 40.0f, c.getWidth(), 10.0f), juce::Justification::centred);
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

    void mouseDown (const juce::MouseEvent& e) override { processor.checkpoint(); paintTo = -1; touch (e); if (onEdited) onEdited(); }
    std::function<void()> onEdited;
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

}
