#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace stix;
using APVTS = juce::AudioProcessorValueTreeState;

static const char* const levelIds[numOutputs] = { ids::levelBD, ids::levelLT, ids::levelHT, ids::levelSD, ids::levelHH, ids::levelCY };
static const char* const outputNames[numOutputs] = { "BD", "LT", "HT", "SD", "HH", "CY" };

juce::AudioProcessor::BusesProperties StixMasterProcessor::buses()
{
    auto b = BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    for (auto* n : outputNames) b = b.withOutput (n, juce::AudioChannelSet::mono(), false);   // the six separate outputs
    return b;
}

StixMasterProcessor::StixMasterProcessor() : AudioProcessor (buses()), apvts (*this, nullptr, "StixMaster", layout())
{
    loadFactoryRhythms (sequencer.memory);
    setPatternSetName ("Factory");
}

APVTS::ParameterLayout StixMasterProcessor::layout()
{
    using F = juce::AudioParameterFloat; using C = juce::AudioParameterChoice; using B = juce::AudioParameterBool;
    auto id = [] (const char* s) { return juce::ParameterID { s, 1 }; };
    APVTS::ParameterLayout l;
    const char* names[] = { "BD level", "LT level", "HT level", "SD level", "HH level", "CY level" };
    for (int i = 0; i < numOutputs; ++i) l.add (std::make_unique<F> (id (levelIds[i]), names[i], juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 8.0f));
    l.add (std::make_unique<F> (id (ids::levelACC), "Accent", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 8.0f));
    l.add (std::make_unique<F> (id (ids::tempo), "Tempo", juce::NormalisableRange<float> (1.0f, 20.0f, 0.01f), 12.5f));
    l.add (std::make_unique<F> (id (ids::volume), "Volume", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 8.0f));
    l.add (std::make_unique<F> (id (ids::tone), "Tone", juce::NormalisableRange<float> (1.0f, 20.0f, 0.01f), 14.0f));
    l.add (std::make_unique<C> (id (ids::rhythm), "Rhythm", juce::StringArray { "1", "2", "3", "4", "5", "6", "7", "8" }, 0));
    l.add (std::make_unique<C> (id (ids::variation), "Variation", juce::StringArray { "A", "B", "AB", "FILL-IN" }, 0));
    l.add (std::make_unique<C> (id (ids::fillIn), "Fill-in", juce::StringArray { "4", "8", "16" }, 0));
    l.add (std::make_unique<C> (id (ids::mode), "Mode", juce::StringArray { "PLAY", "WRITE" }, 0));
    l.add (std::make_unique<C> (id (ids::sound), "Sound", juce::StringArray { "BD", "LT", "HT", "SD", "CH", "OH", "CY", "ACC" }, 0));
    l.add (std::make_unique<B> (id (ids::run), "Start/Stop", false));
    l.add (std::make_unique<B> (id (ids::rhythmOn), "Rhythm on", true));
    l.add (std::make_unique<B> (id (ids::hostSync), "Follow host", true));
    l.add (std::make_unique<F> (id (ids::tuneLT), "Low tom tuning", juce::NormalisableRange<float> (120.0f, 155.0f, 0.1f), 138.0f));
    l.add (std::make_unique<F> (id (ids::tuneHT), "High tom tuning", juce::NormalisableRange<float> (165.0f, 195.0f, 0.1f), 180.0f));
    l.add (std::make_unique<C> (id (ids::twelveStep), "12-step bars", juce::StringArray { "3/4 bars, as the unit", "Triplets in 4/4" }, 0));
    l.add (std::make_unique<F> (id (ids::ageing), "Unit ageing", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 0.0f));
    l.add (std::make_unique<F> (id (ids::accentVelocity), "Accent velocity", juce::NormalisableRange<float> (1.0f, 127.0f, 1.0f), 100.0f));
    return l;
}

bool StixMasterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < layouts.outputBuses.size(); ++i)
        if (! layouts.outputBuses[i].isDisabled() && layouts.outputBuses[i] != juce::AudioChannelSet::mono()) return false;
    return true;
}

void StixMasterProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    voices.prepare (sr);
    voicesApplied = false;
    readPanel();
    mix.prepare (sr);
    samplesToStep = 0.0; lastHostStep = -1; wasRunning = false;
}

void StixMasterProcessor::readPanel()
{
    for (int i = 0; i < numOutputs; ++i) mix.panel.slider[(size_t) i] = value (levelIds[i]);
    mix.panel.accent = value (ids::levelACC);
    mix.panel.volume = value (ids::volume);
    mix.panel.tone = value (ids::tone);
    // the voices' filters are worked out again only when a setting that shapes them moves
    const double lt = value (ids::tuneLT), ht = value (ids::tuneHT), age = value (ids::ageing) * 0.1;
    if (lt != voices.settings.ltHz || ht != voices.settings.htHz || age != voices.settings.ageing || ! voicesApplied)
    {
        voices.settings.ltHz = lt; voices.settings.htHz = ht; voices.settings.ageing = age;
        voices.apply();
        voicesApplied = true;
    }
    sequencer.rhythm = (int) value (ids::rhythm);
    sequencer.variation = (Variation) (int) value (ids::variation);
    sequencer.fillInBars = 4 << (int) value (ids::fillIn);
}

void StixMasterProcessor::fire (uint8_t bits)
{
    const double level = (bits >> accentTrack) & 1 ? 1.0 : mix.plainLevel();
    for (int v = 0; v < numVoices; ++v) if ((bits >> v) & 1) voices.trigger ((Voice) v, level);
}

// General MIDI drum notes to voices.
static int voiceForNote (int note)
{
    switch (note)
    {
        case 35: case 36: return BD;
        case 38: case 40: case 37: return SD;
        case 41: case 43: case 45: return LT;
        case 47: case 48: case 50: return HT;
        case 42: case 44: return CH;
        case 46: return OH;
        case 49: case 51: case 52: case 55: case 57: return CY;
        default: return -1;
    }
}

void StixMasterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    readPanel();

    for (int i = 0; i < numOutputs; ++i)
    {
        auto* bus = getBus (false, i + 1);
        mix.panel.separate[(size_t) i] = bus != nullptr && bus->isEnabled();
    }

    // Host position.
    bool hostPlaying = false, hostLooping = false; double hostBpm = 120.0, hostPpq = 0.0, loopStart = 0.0, loopEnd = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostPlaying = pos->getIsPlaying();
            if (auto b = pos->getBpm()) hostBpm = *b;
            if (auto q = pos->getPpqPosition()) hostPpq = *q;
            if (auto loop = pos->getLoopPoints(); loop && pos->getIsLooping() && loop->ppqEnd > loop->ppqStart)
            {
                hostLooping = true; loopStart = loop->ppqStart; loopEnd = loop->ppqEnd;
            }
        }

    const bool writing = (int) value (ids::mode) == 1;
    const bool sync = value (ids::hostSync) > 0.5f && ! writing;
    const bool run = value (ids::run) > 0.5f && ! writing;
    const bool rhythmOn = value (ids::rhythmOn) > 0.5f;   // off: the host's transport does not start the rhythm
    const int soundTrack = (int) value (ids::sound);
    const int accentAt = (int) value (ids::accentVelocity);

    if (writing && ! wasWriting) sequencer.beginWrite();
    wasWriting = writing;
    if (pendingClear.exchange (false) && writing) sequencer.clear();

    if (run && ! wasRunning) { sequencer.start(); samplesToStep = 0.0; }
    wasRunning = run;
    if (! (sync && hostPlaying)) lastHostStep = -1;

    // 12-step rhythms as triplets: twelve steps fill one 4/4 bar, so each step is a third of a beat
    const bool triplets = stepsPerBar (sequencer.rhythm) == 12 && (int) value (ids::twelveStep) == 1;
    const double stepsPerBeat = triplets ? 3.0 : 4.0;
    const double hostSamplesPerStep = sr * 60.0 / stepsPerBeat / juce::jmax (20.0, hostBpm);
    const double freeSamplesPerStep = sr * stepSeconds (tempoDialToBpm (value (ids::tempo))) * (triplets ? 4.0 / 3.0 : 1.0);
    transport.store (writing ? 3 : (sync && hostPlaying) ? (rhythmOn ? 2 : 4) : run ? 1 : 0);
    shownBpm.store ((float) ((sync && hostPlaying) ? hostBpm : tempoDialToBpm (value (ids::tempo))));

    auto midiIt = midi.begin();
    std::array<double, numOutputs> v {}, sep {};
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    float* aux[numOutputs] {};
    for (int i = 0; i < numOutputs; ++i)
        if (mix.panel.separate[(size_t) i]) { auto b = getBusBuffer (buffer, false, i + 1); if (b.getNumChannels() > 0) aux[i] = b.getWritePointer (0); }

    for (int i = 0; i < n; ++i)
    {
        for (; midiIt != midi.end() && (*midiIt).samplePosition <= i; ++midiIt)
        {
            const auto m = (*midiIt).getMessage();
            midiActivity.store (4);
            if (m.isNoteOn())
            {
                const int voice = voiceForNote (m.getNoteNumber());
                if (voice >= 0) voices.trigger ((Voice) voice, m.getVelocity() >= accentAt ? 1.0 : mix.plainLevel());
            }
        }

        if (writing)
        {
            if (const int key = pendingKey.exchange (0)) fire (sequencer.write (soundTrack, key == 1));
            shownStep.store (sequencer.writePosition()); shownBar.store (sequencer.writeBarIndex());
        }
        else if (sync && hostPlaying && ! rhythmOn) shownStep.store (-1);
        else if (sync && hostPlaying)
        {
            // Where the host is at this sample: the block's position moved on, folded back into the cycle when the
            // host loops, so the bar after the loop end never sounds and the loop start is not played twice.
            double beat = hostPpq + (double) i / hostSamplesPerStep / stepsPerBeat;
            if (hostLooping && hostPpq < loopEnd && beat >= loopEnd) beat = loopStart + std::fmod (beat - loopStart, loopEnd - loopStart);
            const double exact = beat * stepsPerBeat;
            const long long step = (long long) std::floor (exact + 1.0e-9);
            // Started or relocated between two steps: wait for the next step instead of sounding this one late.
            if (lastHostStep < 0 && (exact - (double) step) * hostSamplesPerStep > 1.0) lastHostStep = step;
            if (step != lastHostStep && step >= 0)
            {
                lastHostStep = step;
                sequencer.locate (step);
                shownStep.store (sequencer.currentStep()); shownBar.store (sequencer.currentBar());
                fire (sequencer.clock());
                ++stepsPlayed;
            }
        }
        else if (run)
        {
            samplesToStep -= 1.0;
            if (samplesToStep <= 0.0)
            {
                samplesToStep += freeSamplesPerStep;
                shownStep.store (sequencer.currentStep()); shownBar.store (sequencer.currentBar());
                fire (sequencer.clock());
                ++stepsPlayed;
            }
        }
        else shownStep.store (-1);

        voices.tick (v);
        const float out = (float) mix.tick (v, sep);
        left[i] = out;
        if (right != nullptr) right[i] = out;
        for (int k = 0; k < numOutputs; ++k) if (aux[k] != nullptr) aux[k][i] = (float) (sep[(size_t) k] * 0.5);
    }
}

void StixMasterProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    state.setProperty ("showGrid", showGrid.load(), nullptr);
    state.setProperty ("stateVersion", stateVersion, nullptr);
    state.setProperty ("patternSet", patternSetName(), nullptr);
    state.setProperty ("patternsEdited", patternsEdited(), nullptr);
    const auto bytes = sequencer.memory.save();
    state.setProperty ("memory", juce::MemoryBlock (bytes.data(), bytes.size()).toBase64Encoding(), nullptr);
    // START/STOP is not part of the project: a project never opens already running
    for (int i = state.getNumChildren(); --i >= 0;)
        if (state.getChild (i).getProperty ("id").toString() == ids::run) state.removeChild (i, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void StixMasterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.isValid()) return;
        juce::MemoryBlock mem;
        if (mem.fromBase64Encoding (state.getProperty ("memory").toString()) && mem.getSize() == (size_t) Memory::size)
            sequencer.memory.restore (static_cast<const uint8_t*> (mem.getData()));
        editorWidth.store (juce::jlimit (600, 2200, (int) state.getProperty ("editorWidth", 880)));
        showGrid.store ((bool) state.getProperty ("showGrid", false));
        // "stateVersion" (absent before 0.2.0): nothing needs converting yet; a newer project loads what this version knows
        setPatternSetName (state.getProperty ("patternSet", "Factory").toString());
        { const juce::ScopedLock l (nameLock); editedAtLoad = (bool) state.getProperty ("patternsEdited", false); }
        historyStale.store (true);   // the undo list belonged to the project that was open before
        apvts.replaceState (state);
        if (auto* p = apvts.getParameter (ids::run); p != nullptr && p->getValue() > 0.5f) p->setValueNotifyingHost (0.0f);
    }
}

juce::AudioProcessorEditor* StixMasterProcessor::createEditor() { return new StixMasterEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StixMasterProcessor(); }

// ---- pattern sets ----------------------------------------------------------------------------------------------
juce::File& StixMasterProcessor::patternFolderOverride() { static juce::File folder; return folder; }

juce::File StixMasterProcessor::patternFolder()
{
    if (patternFolderOverride() != juce::File()) return patternFolderOverride();
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("StixMaster").getChildFile ("Patterns");
}

juce::StringArray StixMasterProcessor::patternSetNames() const
{
    juce::StringArray names { "Factory", "Empty" }, user;
    for (const auto& f : patternFolder().findChildFiles (juce::File::findFiles, false, "*.stixpatterns"))
        user.add (f.getFileNameWithoutExtension());
    user.sortNatural();
    names.addArray (user);
    return names;
}

bool StixMasterProcessor::loadPatternSet (const juce::String& name)
{
    if (name == "Factory") { checkpoint(); loadFactory(); return true; }
    if (name == "Empty") { checkpoint(); sequencer.memory.clearAll(); setPatternSetName (name); return true; }
    const auto xml = juce::parseXML (patternFolder().getChildFile (name + ".stixpatterns"));
    juce::MemoryBlock mem;
    if (xml == nullptr || xml->getIntAttribute ("version", 1) > 1      // a set from a newer StixMaster: not read
        || ! mem.fromBase64Encoding (xml->getStringAttribute ("memory")) || mem.getSize() != (size_t) Memory::size) return false;
    checkpoint();
    sequencer.memory.restore (static_cast<const uint8_t*> (mem.getData()));
    setPatternSetName (name);
    return true;
}

bool StixMasterProcessor::savePatternSet (const juce::String& name)
{
    const auto safe = juce::File::createLegalFileName (name.trim());
    if (safe.isEmpty() || isBuiltIn (safe) || ! patternFolder().createDirectory()) return false;
    juce::XmlElement xml ("StixMasterPatterns");
    xml.setAttribute ("version", 1);
    const auto bytes = sequencer.memory.save();
    xml.setAttribute ("memory", juce::MemoryBlock (bytes.data(), bytes.size()).toBase64Encoding());
    if (! xml.writeTo (patternFolder().getChildFile (safe + ".stixpatterns"))) return false;
    setPatternSetName (safe);
    return true;
}

bool StixMasterProcessor::deletePatternSet (const juce::String& name)
{
    if (isBuiltIn (name)) return false;
    return patternFolder().getChildFile (name + ".stixpatterns").deleteFile();
}

void StixMasterProcessor::setPatternSetName (const juce::String& name)
{
    const auto now = sequencer.memory.save();
    const juce::ScopedLock l (nameLock);
    currentPatternSet = name; baseline = now; editedAtLoad = false;
}

bool StixMasterProcessor::patternsEdited() const
{
    const auto now = sequencer.memory.save();
    const juce::ScopedLock l (nameLock);
    return editedAtLoad || now != baseline;
}

// ---- undo --------------------------------------------------------------------------------------------------------
void StixMasterProcessor::dropStaleHistory() const
{
    if (historyStale.exchange (false)) { undoList.clear(); redoList.clear(); }
}

void StixMasterProcessor::checkpoint()
{
    dropStaleHistory();
    undoList.push_back (sequencer.memory.save());
    if (undoList.size() > 200) undoList.erase (undoList.begin());
    redoList.clear();
}

bool StixMasterProcessor::undo()
{
    dropStaleHistory();
    if (undoList.empty()) return false;
    redoList.push_back (sequencer.memory.save());
    sequencer.memory.restore (undoList.back().data());
    undoList.pop_back();
    return true;
}

bool StixMasterProcessor::redo()
{
    dropStaleHistory();
    if (redoList.empty()) return false;
    undoList.push_back (sequencer.memory.save());
    sequencer.memory.restore (redoList.back().data());
    redoList.pop_back();
    return true;
}
