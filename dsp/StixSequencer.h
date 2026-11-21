// StixMaster SM305 sequencer: the pattern memory, step and bar counters, variation and fill-in logic and
// write mode of the ST-305 (docs/technical.md section 3). Plain C++, no dependencies.
#pragma once

#include "StixVoices.h"

#include <atomic>

namespace stix
{
inline constexpr int numRhythms = 8, numBars = 2, maxSteps = 16;
inline constexpr int accentTrack = 7;                 // tracks 0 to 6 are the voices BD LT HT SD CH OH CY
inline constexpr int numTracks = 8;

enum Variation { varA, varB, varAB, varFillIn };

// Two 256 x 4 memories: one byte per step, one bit per track. The editor and the audio thread both reach it, so every
// step is an atomic byte: edits from the interface land whole and never tear what the audio thread reads.
struct Memory
{
    static constexpr int size = numRhythms * numBars * maxSteps;

    Memory() = default;
    Memory (const Memory& other) { copyFrom (other); }
    Memory& operator= (const Memory& other) { copyFrom (other); return *this; }

    uint8_t bits (int rhythm, int bar, int s) const { return cell (rhythm, bar, s).load (std::memory_order_relaxed); }
    void setBits (int rhythm, int bar, int s, uint8_t v) { cell (rhythm, bar, s).store (v, std::memory_order_relaxed); }
    bool get (int rhythm, int bar, int s, int track) const { return (bits (rhythm, bar, s) >> track) & 1; }
    void set (int rhythm, int bar, int s, int track, bool on)
    {
        auto& b = cell (rhythm, bar, s);
        if (on) b.fetch_or ((uint8_t) (1 << track), std::memory_order_relaxed);
        else b.fetch_and ((uint8_t) ~(1 << track), std::memory_order_relaxed);
    }
    void clearBar (int rhythm, int bar) { for (int s = 0; s < maxSteps; ++s) setBits (rhythm, bar, s, 0); }
    void clearAll() { for (auto& b : step) b.store (0, std::memory_order_relaxed); }

    // The whole memory as 256 bytes, for saving with the project, and back.
    std::array<uint8_t, size> save() const { std::array<uint8_t, size> a {}; for (int i = 0; i < size; ++i) a[(size_t) i] = step[i].load (std::memory_order_relaxed); return a; }
    void restore (const uint8_t* data) { for (int i = 0; i < size; ++i) step[i].store (data[i], std::memory_order_relaxed); }

private:
    std::atomic<uint8_t>& cell (int r, int b, int s) { return step[(r * numBars + b) * maxSteps + s]; }
    const std::atomic<uint8_t>& cell (int r, int b, int s) const { return step[(r * numBars + b) * maxSteps + s]; }
    void copyFrom (const Memory& o) { for (int i = 0; i < size; ++i) step[i].store (o.step[i].load (std::memory_order_relaxed), std::memory_order_relaxed); }
    std::atomic<uint8_t> step[size] {};
};

// Rhythm positions 1 to 6 (index 0 to 5) have 16 steps a bar, 7 and 8 have 12. The step clock is the same.
inline int stepsPerBar (int rhythm) { return rhythm >= 6 ? 12 : 16; }

// TEMPO dial 1 to 20. One point is measured (12.5 = 112.5 bpm); the curve through it is an assumption.
inline double tempoDialToBpm (double dial) { return 112.5 * std::pow (1.0829, dial - 12.5); }
inline double stepSeconds (double bpm) { return 15.0 / bpm; }

class Sequencer
{
public:
    Memory memory;
    int rhythm = 0;                   // 0 to 7
    Variation variation = varA;
    int fillInBars = 4;               // 4, 8 or 16

    // ---- play ----
    void start() { running = true; stepIndex = 0; barCount = 0; }
    void stop() { running = false; }
    bool isRunning() const { return running; }
    int currentStep() const { return stepIndex; }
    bool downBeat() const { return stepIndex == 0; }

    // Which bar of the memory the current bar reads.
    int currentBar() const
    {
        switch (variation)
        {
            case varA: return 0;
            case varB: return 1;
            case varAB: return barCount & 1;
            case varFillIn: return (barCount % fillInBars) == fillInBars - 1 ? 1 : 0;
        }
        return 0;
    }

    // Host sync: jump to an absolute step count since the song start.
    void locate (long long absoluteStep)
    {
        const int n = stepsPerBar (rhythm);
        stepIndex = (int) (absoluteStep % n); barCount = (int) (absoluteStep / n); running = true;
    }

    // One clock pulse: returns the track bits of the step that now sounds, then moves on.
    uint8_t clock()
    {
        const int n = stepsPerBar (rhythm);
        if (stepIndex >= n) stepIndex = 0;
        const uint8_t bits = memory.bits (rhythm, currentBar(), stepIndex);
        if (++stepIndex >= n) { stepIndex = 0; ++barCount; }
        return bits;
    }

    // ---- write ----
    // Entering write mode puts the counter on step 1 (the LED lights).
    void beginWrite() { running = false; writeStep = 0; writeBar = variation == varB ? 1 : 0; }
    int writePosition() const { return writeStep; }
    int writeBarIndex() const { return writeBar; }
    bool writeOnDownBeat() const { return writeStep == 0; }

    // START key = note, STOP key = rest, for the track chosen with SOUND. Returns the bits of that step so the
    // caller can sound what is now stored there, then advances one step.
    uint8_t write (int track, bool note)
    {
        memory.set (rhythm, writeBar, writeStep, track, note);
        const uint8_t bits = memory.bits (rhythm, writeBar, writeStep);
        if (++writeStep >= stepsPerBar (rhythm))
        {
            writeStep = 0;
            if (variation == varAB) writeBar ^= 1;
        }
        return bits;
    }

    // CLEAR: the bar the variation switch points at, both in AB.
    void clear()
    {
        if (variation == varAB) { memory.clearBar (rhythm, 0); memory.clearBar (rhythm, 1); }
        else memory.clearBar (rhythm, variation == varB ? 1 : 0);
        writeStep = 0;
    }

private:
    bool running = false;
    int stepIndex = 0, barCount = 0, writeStep = 0, writeBar = 0;
};
}
