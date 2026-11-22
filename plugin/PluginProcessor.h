#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "../dsp/FactoryRhythms.h"
#include "../dsp/StixMix.h"

namespace ids
{
    // level sliders, 0 to 10
    inline constexpr const char* levelBD = "levelBD";
    inline constexpr const char* levelLT = "levelLT";
    inline constexpr const char* levelHT = "levelHT";
    inline constexpr const char* levelSD = "levelSD";
    inline constexpr const char* levelHH = "levelHH";
    inline constexpr const char* levelCY = "levelCY";
    inline constexpr const char* levelACC = "levelACC";
    // panel
    inline constexpr const char* tempo = "tempo";           // 1 to 20
    inline constexpr const char* volume = "volume";         // 0 to 10
    inline constexpr const char* tone = "tone";             // 1 to 20
    inline constexpr const char* rhythm = "rhythm";         // 1 to 8
    inline constexpr const char* variation = "variation";   // A, B, AB, FILL-IN
    inline constexpr const char* fillIn = "fillIn";         // 4, 8, 16
    inline constexpr const char* mode = "mode";             // PLAY, WRITE
    inline constexpr const char* sound = "sound";           // BD LT HT SD CH OH CY ACC
    inline constexpr const char* run = "run";               // START / STOP when not following the host
    inline constexpr const char* rhythmOn = "rhythmOn";     // START arms, STOP disarms: off = silent while the host plays (MIDI only)
    // settings sheet (not on the hardware)
    inline constexpr const char* hostSync = "hostSync";
    inline constexpr const char* tuneLT = "tuneLT";         // Hz
    inline constexpr const char* tuneHT = "tuneHT";         // Hz
    inline constexpr const char* accentVelocity = "accentVelocity";
    inline constexpr const char* twelveStep = "twelveStep";   // 12-step rhythms: 3/4 bars as the unit, or triplets in 4/4
    inline constexpr const char* ageing = "ageing";           // 0 (as measured) to 10: component drift of an older unit
}

class StixMasterProcessor : public juce::AudioProcessor
{
public:
    StixMasterProcessor();
    ~StixMasterProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "StixMaster"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- for the editor ----
    juce::AudioProcessorValueTreeState apvts;
    void pressKey (bool note) { pendingKey.store (note ? 1 : 2); }     // START / STOP keys in WRITE mode
    void pressClear() { pendingClear.store (true); }
    int ledStep() const { return shownStep.load(); }                   // step now sounding, -1 when stopped
    int ledBar() const { return shownBar.load(); }
    bool stepAt (int rhythm, int bar, int step, int track) const { return sequencer.memory.get (rhythm, bar, step, track); }
    void setStep (int rhythm, int bar, int step, int track, bool on) { sequencer.memory.set (rhythm, bar, step, track, on); }
    void loadFactory() { stix::loadFactoryRhythms (sequencer.memory); setPatternSetName ("Factory"); }

    // ---- pattern sets (all eight rhythms, both bars) and one undo list for pattern edits; message thread only ----
    static juce::File patternFolder();                   // %APPDATA%\StixMaster\Patterns, files *.stixpatterns
    static juce::File& patternFolderOverride();          // tests point this at a temporary folder
    juce::StringArray patternSetNames() const;           // "Factory", "Empty", then your sets
    bool loadPatternSet (const juce::String& name);      // undoable
    bool savePatternSet (const juce::String& name);
    bool deletePatternSet (const juce::String& name);
    static bool isBuiltIn (const juce::String& name) { return name == "Factory" || name == "Empty"; }
    // The loaded set's name. The host may load a project from another thread, so the name is guarded.
    juce::String patternSetName() const { const juce::ScopedLock l (nameLock); return currentPatternSet; }
    // True when the rhythms differ from the set as it was loaded or saved (the top bar marks the name).
    bool patternsEdited() const;

    void checkpoint();                                   // call before every pattern edit: one step on the undo list
    bool undo();
    bool redo();
    bool canUndo() const { dropStaleHistory(); return ! undoList.empty(); }
    bool canRedo() const { dropStaleHistory(); return ! redoList.empty(); }
    std::atomic<int> editorWidth { 880 };      // 80 percent: the size the panel opens at
    std::atomic<bool> showGrid { false };
    std::atomic<int> midiActivity { 0 };      // set on incoming MIDI, counted down by the editor (the MIDI LED)
    std::atomic<int> transport { 0 };          // 0 stopped, 1 free run, 2 following the host, 3 write mode, 4 host plays, rhythm off
    std::atomic<int> stepsPlayed { 0 };        // count of sequencer steps sounded (tests)
    std::atomic<float> shownBpm { 112.5f };

    static constexpr int stateVersion = 2;     // 1: version 0.1.0 (no version written); 2: rhythm on, from 0.2.0

    void setPatternSetName (const juce::String& name);   // also takes the rhythms now in memory as the unedited set

private:
    void dropStaleHistory() const;                       // a project was loaded since: its undo list starts empty
    mutable std::vector<std::array<uint8_t, stix::Memory::size>> undoList, redoList;
    mutable std::atomic<bool> historyStale { false };
    juce::CriticalSection nameLock;
    juce::String currentPatternSet { "Factory" };
    std::array<uint8_t, stix::Memory::size> baseline {};   // guarded by nameLock, like the name
    bool editedAtLoad = false;                              // the project was saved with edited rhythms (nameLock)

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static BusesProperties buses();
    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void fire (uint8_t bits);
    void readPanel();

    stix::Voices voices;
    stix::Mix mix;
    stix::Sequencer sequencer;

    double sr = 44100.0, samplesToStep = 0.0;
    long long lastHostStep = -1;
    bool wasRunning = false, wasWriting = false, voicesApplied = false;
    std::atomic<int> pendingKey { 0 }, shownStep { -1 }, shownBar { 0 };
    std::atomic<bool> pendingClear { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StixMasterProcessor)
};
