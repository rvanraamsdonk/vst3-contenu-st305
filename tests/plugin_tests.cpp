// Plugin-level tests: state, buses, host sync, triplets, MIDI notes, separate outputs. Run by ctest.
#include "../plugin/PluginProcessor.h"

#include <cstdio>

static int failures = 0;
static void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (! ok) ++failures;
}

struct FakeHost : juce::AudioPlayHead
{
    bool playing = true; double bpm = 120.0, ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setIsPlaying (playing); p.setBpm (bpm); p.setPpqPosition (ppq);
        return p;
    }
};

static void set (StixMasterProcessor& p, const char* id, float plain)
{
    auto* param = p.apvts.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (plain));
}

static float peak (const juce::AudioBuffer<float>& b, int channel) { return b.getMagnitude (channel, 0, b.getNumSamples()); }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    constexpr double sr = 48000.0; constexpr int block = 480;

    {   // State: parameters and patterns come back; START/STOP does not.
        StixMasterProcessor a;
        set (a, ids::tempo, 7.0f); set (a, ids::rhythm, 4.0f); set (a, ids::run, 1.0f);
        a.setStep (4, 1, 9, stix::SD, true);
        juce::MemoryBlock m; a.getStateInformation (m);
        StixMasterProcessor b;
        b.setStateInformation (m.getData(), (int) m.getSize());
        check (std::abs (b.apvts.getRawParameterValue (ids::tempo)->load() - 7.0f) < 0.01f, "state: tempo restored");
        check ((int) b.apvts.getRawParameterValue (ids::rhythm)->load() == 4, "state: rhythm restored");
        check (b.stepAt (4, 1, 9, stix::SD), "state: a written step restored");
        check (b.stepAt (0, 0, 0, stix::BD), "state: factory rhythm 1 still in memory");
        check (b.apvts.getRawParameterValue (ids::run)->load() < 0.5f, "state: a project never opens running");
    }

    {   // Undo and pattern sets.
        StixMasterProcessor p;
        p.checkpoint(); p.setStep (4, 0, 3, stix::CY, true);
        p.checkpoint(); p.setStep (4, 0, 5, stix::CY, true);
        check (p.undo() && ! p.stepAt (4, 0, 5, stix::CY) && p.stepAt (4, 0, 3, stix::CY), "undo: last edit undone, the one before kept");
        check (p.redo() && p.stepAt (4, 0, 5, stix::CY), "redo: edit back");
        const juce::String name = "plugin-test-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000));
        check (p.savePatternSet (name) && p.patternSetNames().contains (name), "pattern set: saved and listed");
        check (p.loadPatternSet ("Empty") && ! p.stepAt (0, 0, 0, stix::BD), "pattern set: Empty clears all rhythms");
        check (p.loadPatternSet (name) && p.stepAt (4, 0, 5, stix::CY) && p.stepAt (0, 0, 0, stix::BD), "pattern set: loads back whole");
        check (p.undo() && ! p.stepAt (0, 0, 0, stix::BD), "pattern set: loading is undoable");
        check (p.deletePatternSet (name) && ! p.patternSetNames().contains (name), "pattern set: deleted");
        check (! p.savePatternSet ("Factory"), "pattern set: built-in names are refused");
    }

    {   // Buses: stereo main with up to six mono outputs; nothing else.
        StixMasterProcessor p;
        auto layout = p.getBusesLayout();
        for (int i = 1; i < layout.outputBuses.size(); ++i) layout.outputBuses.getReference (i) = juce::AudioChannelSet::mono();
        check (p.checkBusesLayoutSupported (layout), "buses: all six separate outputs on");
        layout.outputBuses.getReference (0) = juce::AudioChannelSet::mono();
        check (! p.checkBusesLayoutSupported (layout), "buses: mono main refused");
    }

    {   // Host sync: the step follows the song position; 12-step rhythms as triplets when chosen.
        StixMasterProcessor p; FakeHost host; p.setPlayHead (&host);
        p.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        host.ppq = 1.0; p.processBlock (buf, midi);
        check (p.ledStep() == 4, "host sync: beat 2 is step 5");
        check (peak (buf, 0) > 0.0f, "host sync: playing makes sound");
        host.ppq = 4.0 + 0.5; p.processBlock (buf, midi);
        check (p.ledStep() == 2, "host sync: bar 2, half a beat in, is step 3");
        check (p.transport.load() == 2, "host sync: readout says HOST");
        set (p, ids::rhythm, 6.0f);
        host.ppq = 1.0; p.processBlock (buf, midi);
        check (p.ledStep() == 4, "12 steps as the unit: beat 2 is step 5");
        set (p, ids::twelveStep, 1.0f);
        p.processBlock (buf, midi);
        check (p.ledStep() == 3, "12 steps as triplets: beat 2 is step 4");
        host.playing = false; p.processBlock (buf, midi);
        check (p.transport.load() == 0 && p.ledStep() == -1, "host stopped: transport stopped");
    }

    {   // MIDI notes play voices; other notes do nothing. A separate output takes its voice out of the mix.
        StixMasterProcessor p; FakeHost host; host.playing = false; p.setPlayHead (&host);
        p.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (10, 60, (juce::uint8) 120), 0);
        p.processBlock (buf, midi);
        check (peak (buf, 0) == 0.0f, "MIDI: note 60 plays nothing");
        midi.clear(); midi.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 120), 0);
        p.processBlock (buf, midi);
        check (peak (buf, 0) > 0.01f, "MIDI: note 36 plays the bass drum");

        StixMasterProcessor q; q.setPlayHead (&host);
        auto layout = q.getBusesLayout(); layout.outputBuses.getReference (1) = juce::AudioChannelSet::mono();   // BD out
        q.setBusesLayout (layout);
        q.prepareToPlay (sr, block);
        juce::AudioBuffer<float> all (q.getTotalNumOutputChannels(), block);
        midi.clear(); midi.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 120), 0);
        q.processBlock (all, midi);
        auto bdOut = q.getBusBuffer (all, false, 1);
        check (peak (all, 0) < 1.0e-6f, "separate out: BD leaves the mix");
        check (bdOut.getMagnitude (0, 0, block) > 0.01f, "separate out: BD on its own output");
    }

    std::printf (failures ? "\n%d test(s) failed\n" : "\nall plugin tests passed\n", failures);
    return failures ? 1 : 0;
}
