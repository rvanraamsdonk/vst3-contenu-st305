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
    bool playing = true, looping = false; double bpm = 120.0, ppq = 0.0, loopStart = 0.0, loopEnd = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setIsPlaying (playing); p.setBpm (bpm); p.setPpqPosition (ppq);
        p.setIsLooping (looping); if (looping) p.setLoopPoints (LoopPoints { loopStart, loopEnd });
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
    // pattern sets go to a temporary folder, never into the real %APPDATA%StixMasterPatterns
    const auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("stixmaster-tests-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
    StixMasterProcessor::patternFolderOverride() = temp;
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

    {   // Rhythm off (STOP): silent while the host plays, MIDI notes still sound; saved with the project.
        StixMasterProcessor p; FakeHost host; p.setPlayHead (&host);
        p.prepareToPlay (sr, block);
        set (p, ids::rhythmOn, 0.0f);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        host.ppq = 0.0; p.processBlock (buf, midi);
        check (p.stepsPlayed.load() == 0 && peak (buf, 0) == 0.0f, "rhythm off: nothing plays while the host plays");
        check (p.transport.load() == 4, "rhythm off: readout says OFF");
        midi.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 120), 0);
        host.ppq = 0.25; p.processBlock (buf, midi);
        check (peak (buf, 0) > 0.01f, "rhythm off: MIDI notes still sound");
        juce::MemoryBlock m; p.getStateInformation (m);
        StixMasterProcessor q; q.setStateInformation (m.getData(), (int) m.getSize());
        check (q.apvts.getRawParameterValue (ids::rhythmOn)->load() < 0.5f, "rhythm off: saved with the project");
        StixMasterProcessor fresh;
        check (fresh.apvts.getRawParameterValue (ids::rhythmOn)->load() > 0.5f, "rhythm on by default");
    }

    {   // Cycle: a block that runs over the loop end plays the loop start once, in the right bar, and nothing after it.
        StixMasterProcessor p; FakeHost host; p.setPlayHead (&host);
        host.looping = true; host.loopStart = 0.0; host.loopEnd = 8.0;   // two bars
        set (p, ids::variation, 2.0f);                                    // AB: bar A at the loop start
        p.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        host.ppq = 7.9; p.processBlock (buf, midi);     // 480 samples at 120 bpm = 0.02 beats: does not reach 8.0
        const int before = p.stepsPlayed.load();
        host.ppq = 7.99; p.processBlock (buf, midi);    // runs over the loop end
        check (p.stepsPlayed.load() == before + 1 && p.ledStep() == 0 && p.ledBar() == 0, "cycle: loop end plays the loop start, bar A");
        host.ppq = 0.01; p.processBlock (buf, midi);    // the host has jumped back
        check (p.stepsPlayed.load() == before + 1, "cycle: the loop start is not played twice");
    }

    {   // Starting between two steps: the next step plays on time; the one already under way is not played late.
        StixMasterProcessor p; FakeHost host; p.setPlayHead (&host);
        p.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        host.ppq = 0.1; p.processBlock (buf, midi);     // step 0 began 0.1 beats ago; block ends before step 1 (0.25)
        check (p.stepsPlayed.load() == 0, "late start: the running step is not played late");
        host.ppq = 0.24; p.processBlock (buf, midi);
        check (p.stepsPlayed.load() == 1 && p.ledStep() == 1, "late start: the next step plays");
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

    {   // Edited mark, undo list and state version across saving and loading a project.
        StixMasterProcessor p;
        check (! p.patternsEdited(), "edited: factory rhythms as loaded are not edited");
        p.checkpoint(); p.setStep (5, 0, 0, stix::BD, true);
        check (p.patternsEdited(), "edited: a written step marks the set");
        check (p.undo() && ! p.patternsEdited(), "edited: undone back to the set, the mark goes");
        p.checkpoint(); p.setStep (5, 0, 0, stix::BD, true);
        juce::MemoryBlock m; p.getStateInformation (m);
        p.setStateInformation (m.getData(), (int) m.getSize());
        check (! p.canUndo(), "project load: the undo list starts empty");
        check (p.patternsEdited(), "project load: an edited set stays marked");
        check (p.savePatternSet ("Mine") && ! p.patternsEdited() && p.patternSetName() == "Mine", "save: the set is no longer edited");
        auto xml = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize());
        check (xml != nullptr && xml->getIntAttribute ("stateVersion") == StixMasterProcessor::stateVersion, "state: version written");
        juce::XmlElement newer ("StixMasterPatterns"); newer.setAttribute ("version", 9); newer.setAttribute ("memory", "AAAA");
        newer.writeTo (StixMasterProcessor::patternFolder().getChildFile ("Future.stixpatterns"));
        check (! p.loadPatternSet ("Future"), "pattern set: a file from a newer version is not read");
    }

    temp.deleteRecursively();
    check (! juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("StixMaster")
                .getChildFile ("Patterns").getChildFile ("Mine.stixpatterns").existsAsFile(), "tests leave the real pattern folder alone");

    std::printf (failures ? "\n%d test(s) failed\n" : "\nall plugin tests passed\n", failures);
    return failures ? 1 : 0;
}
