#pragma once

#include "PluginProcessor.h"
#include "contenu/ui/Brand.h"
#include "contenu/ui/Standalone.h"

// Knobs and slide pots of the panel.
class PanelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    static constexpr int thumb = 21;
    int getSliderThumbRadius (juce::Slider&) override { return thumb; }
};

class StixMasterEditor : public juce::AudioProcessorEditor
{
public:
    explicit StixMasterEditor (StixMasterProcessor&);
    ~StixMasterEditor() override;
    void resized() override;

    static constexpr int baseWidth = 1100, barHeight = 40, panelHeight = 602, gridHeight = 196;

private:
    class Panel;
    int baseHeight() const;
    void applyLayout();
    void showMenu (juce::Component& target);
    bool sizeFits (int percent) const;

    StixMasterProcessor& processor;
    PanelLookAndFeel lookAndFeel;
    struct DarkTheme { DarkTheme(); } darkTheme;   // the Contenu kit in its dark palette, before its look is built
    contenu::brand::LookAndFeel brandLook;         // menus and dialogs, as in every Contenu product
    std::unique_ptr<Panel> panel;
    contenu::standalone::Window appWindow;         // the standalone app's title bar; nothing in a host

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StixMasterEditor)
};

contenu::brand::Product stixMasterProduct();
