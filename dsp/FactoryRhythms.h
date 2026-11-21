// The five rhythms printed in the ST-305 manual (French edition, page 7); docs/technical.md 3.1.
// Positions 5, 6 and 8 ship empty. Rows: ACC CY OH CH SD HT LT BD; 'x' = note; bar A then bar B.
#pragma once

#include "StixSequencer.h"

namespace stix
{
struct FactoryRhythm { int position; const char* rows[8]; };   // position 1 to 8; each row is bar A + bar B

inline constexpr FactoryRhythm factoryRhythms[] = {
    { 1, { "................" "....x...........",      // ACC
           "................" "....x...........",      // CY
           "..........x....." "................",      // OH
           "x.x.x.x.x.x.x.x." "................",      // CH
           "....x.......x..." "....x...........",      // SD
           "................" "........xxx.....",      // HT
           "................" "............xxx.",      // LT
           "x.....x.x.....x." "x.............x." } },  // BD
    { 2, { "................" "..x............x",
           "................" "...............x",
           "..x...x.xx.x.x.." "................",
           "xx..xx.........." "................",
           "....x.......x..." "xxx..x..........",
           "................" "........x..x....",
           "................" ".............x..",
           "x.x..x...x..xx.x" "...........x...x" } },
    { 3, { "x...x....x..x..." "....x.......xx.x",
           "x..............." "................",
           "..x...x...x...x." "..x...x...x...x.",
           "xx..xx..xx..xx.." "xx..xx..xx..xx..",
           "....x....x..x..." "....x.......xx.x",
           "....x..........x" "....x.......x...",
           "......x.......x." "......x.......xx",
           "x..xx..xx..xx..x" "x..xx..xx..xx..x" } },
    { 4, { "....x.......x..." "..x..x..x.....x.",
           "................" "................",
           "................" "................",
           "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x.",
           "....x.......x.xx" "..............xx",
           "................" "............xx..",
           "................" "................",
           "x..x.x.xx..x.x.x" "..x..x..x.....x." } },
    { 7, { "............" "............",
           "............" "............",
           "xx....xx...." "xx....xx....",
           "...x.x...x.x" "...x.x...x.x",
           "............" ".......x.x.x",
           "...x........" "...x........",
           ".........x.x" ".........x.x",
           "x..x..x...x." "x..x..x...x." } },
};

// Track index for each printed row.
inline constexpr int factoryRowTrack[8] = { accentTrack, CY, OH, CH, SD, HT, LT, BD };

inline void loadFactoryRhythms (Memory& m)
{
    m = Memory {};
    for (const auto& r : factoryRhythms)
    {
        const int rhythm = r.position - 1, n = stepsPerBar (rhythm);
        for (int row = 0; row < 8; ++row)
            for (int bar = 0; bar < numBars; ++bar)
                for (int s = 0; s < n; ++s)
                    if (r.rows[row][bar * n + s] == 'x') m.set (rhythm, bar, s, factoryRowTrack[row], true);
    }
}
}
