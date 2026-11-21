// StixMaster editor: the settings sheet behind the cog.
#pragma once

#include "Style.h"

namespace stixui
{
// What the hardware does not have: behind the cog.
class SettingsSheet : public juce::Component
{
public:
    static constexpr int width = 330, height = 304;

    explicit SettingsSheet (StixMasterProcessor& p) : processor (p)
    {
        setComponentID ("settings");
        addAndMakeVisible (sync);
        sync.setButtonText ("Follow the host's tempo and position");
        syncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::hostSync, sync);
        row (lt, ltAttachment, ids::tuneLT, " Hz");
        row (ht, htAttachment, ids::tuneHT, " Hz");
        row (acc, accAttachment, ids::accentVelocity, {});
        row (age, ageAttachment, ids::ageing, {});
        twelve.addItemList (p.apvts.getParameter (ids::twelveStep)->getAllValueStrings(), 1);
        twelve.setColour (juce::ComboBox::backgroundColourId, cn::editorBg);
        twelve.setColour (juce::ComboBox::textColourId, cn::text);
        twelve.setColour (juce::ComboBox::outlineColourId, cn::rule);
        addAndMakeVisible (twelve);
        twelveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ids::twelveStep, twelve);
        addAndMakeVisible (factory);
        factory.setButtonText ("Restore the factory rhythms");
        factory.onClick = [this] { if (onRestore) onRestore(); };
        setSize (width, height);
    }

    std::function<void()> onRestore;   // asks first; the panel does the restore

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
        g.drawText ("Rhythms 7 and 8", 16, 168, 130, 22, juce::Justification::centredLeft);
        g.drawText ("Unit ageing", 16, 200, 130, 22, juce::Justification::centredLeft);
    }

    void resized() override
    {
        sync.setBounds (12, 34, width - 24, 24);
        lt.setBounds (148, 72, width - 164, 22);
        ht.setBounds (148, 104, width - 164, 22);
        acc.setBounds (148, 136, width - 164, 22);
        twelve.setBounds (148, 168, width - 164, 22);
        age.setBounds (148, 200, width - 164, 22);
        factory.setBounds (16, 254, width - 32, 30);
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
    juce::Slider lt, ht, acc, age;
    juce::TextButton factory;
    juce::ComboBox twelve;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> twelveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment;
    std::unique_ptr<SliderAttachment> ltAttachment, htAttachment, accAttachment, ageAttachment;
};
}
