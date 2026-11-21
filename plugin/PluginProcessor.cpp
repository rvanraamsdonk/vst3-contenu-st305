// StixMaster SM305: build shell. It loads in a host and is silent; it exists to prove the local build and
// install path. The instrument itself follows once the analysis in docs/technical.md is approved.
#include <juce_audio_utils/juce_audio_utils.h>

class StixMasterProcessor : public juce::AudioProcessor
{
public:
    StixMasterProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        buffer.clear();
        midi.clear();
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "StixMaster"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

class StixMasterEditor : public juce::AudioProcessorEditor
{
public:
    explicit StixMasterEditor (StixMasterProcessor& p) : AudioProcessorEditor (p) { setSize (520, 160); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff1c1c1e));
        g.setColour (juce::Colour (0xffe8e2d4));
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText ("STIXMASTER  SM305", getLocalBounds().removeFromTop (90), juce::Justification::centred);
        g.setFont (juce::FontOptions (13.0f));
        g.setColour (juce::Colour (0xffd9772b));
        g.drawText (juce::String ("Build shell ") + STIXMASTER_COMMIT + ": no sound yet",
                    getLocalBounds().removeFromBottom (80), juce::Justification::centred);
    }
};

juce::AudioProcessorEditor* StixMasterProcessor::createEditor() { return new StixMasterEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StixMasterProcessor(); }
