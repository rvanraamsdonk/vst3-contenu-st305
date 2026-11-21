# StixMaster SM305: circuit notes

How the Sound Master Stix Programma ST-305 is reconstructed. There is no schematic. Sources: the owner's manuals
(English and French), 12 board photos (single-sided board BPB-62x, hand-marked 71126TA00), 14 usable sample
recordings, and the Boss DR-55 service notes (Feb 21, 1980) as the reference design.

Confidence: **A** read directly from a source, **B** inferred from the board and consistent with the samples,
**C** taken from the DR-55 and tuned to the samples.

## Parts read from the board

| Part | Where | Role |
|---|---|---|
| TC5501P x2 (256 x 4 RAM) | bottom left | pattern memory, 8 bits per step |
| TC4520BP dual counter | bottom centre | step counter (DR-55 IC2) |
| TC4011UBP | right edge | tempo clock and start/stop flip-flop (DR-55 IC3) |
| TC4584BP hex Schmitt | by fill-in and variation switches | fill-in bar counting, switch clean-up |
| TC4584BP hex Schmitt | top right, six film capacitors and a resistor row around it | six square-wave oscillators |
| TA75558P dual op-amp | between volume and tone | mix and tone stage |
| 2SC1815, one per drum jack | under the jacks | one-transistor drum generators |
| 2SK30A | spares list | accent gain element (DR-55 Q3) |
| two coils | centre and under the cymbal jack | hi-hat and cymbal filters |
| trimmers: 1 multi-turn, 5 single-turn | bass drum corner, voice area | per-voice tuning or decay |
| 15 nF film (marked 153K 50) | at the tone pot | tone control capacitor |
| 470k resistors | at the memories | data-line pull-downs (DR-55 R61 to R64) |

## Sequencer (A)

From the manuals. 8 rhythms, each with bars A and B. Positions 1 to 6 have 16 steps per bar, 7 and 8 have 12.
Tracks: BD, LT, HT, SD, CH, OH, CY, ACC. Variation: A, B, AB (A then B), FILL-IN. Fill-in plays B as the last bar
of every 4, 8 or 16 bars. Write mode: choose the track with SOUND, then START enters a note and STOP a rest, one
step per press; the LED lights on step 1; CLEAR empties the selected bar or bars. Hardware: the DR-55 scheme
(TC5501 addressed by a TC4520, 4011 clock) with a second memory for four more tracks. Factory rhythms 1, 2, 3, 4
and 7 are printed in the French manual, page 7. Trigger out is the step clock (8 to 10 ms, positive); SQ out is
the accent track.

## Voices

Measured from the samples (44.1 kHz recordings at tone soft, medium and hard):

| Voice | Pitch | Decay to -20 dB | Model | Confidence |
|---|---|---|---|---|
| BD | 85 Hz | 76 ms | bridged-T, one transistor, as DR-55 BD (four equal capacitors; DR-55 is 62 Hz) | B |
| LT | 127 Hz | 82 ms | same circuit, smaller capacitors | B |
| HT | 174 Hz, 187 Hz at the onset | 42 ms | same circuit | B |
| SD | 247 Hz body plus noise | 30 ms | bridged-T body plus transistor noise through a high-pass and envelope, as DR-55 SD | C |
| CH | band 6.2 to 9.4 kHz | 46 ms | six oscillators, band-pass (coil), short envelope | B |
| OH | same spectrum | 166 ms | same source, long envelope; shares slider and jack with CH | B |
| CY | no usable recording yet | | same source, second coil filter, longest envelope | C |

Why six oscillators and not the DR-55's noise hi-hat: all five hi-hat recordings show the same narrow lines
(6930, 7005, 7155, 7335, 7785, 7995, 8100, 8175, 8295, 9150, 9330 Hz). Noise gives different lines every time;
the snare recordings do. The band centre matches a coil filter like the DR-55's (45 mH with 6.8 nF is 9.1 kHz).
The six oscillator frequencies themselves are not readable from the photos; they are fitted to those lines.

## Accent, mix, tone, outputs

- Accent (C): a FET stage raises the level of every voice on steps where ACC is written; the ACC slider sets
  how much. The manual states it acts on all instruments.
- Level sliders and separate outputs (A): each voice goes to its jack, then its slider, then the mix. A plug in a
  jack removes that voice from the mix.
- Tone (B): treble cut on the mix. In the samples the snare has 78% of its energy below 1 kHz at soft and 36% at
  hard; the bass drum does not change.
- Supply 6 V (four cells or adaptor).

## Not known

- Most resistor values under the jacks (photos too soft); decay and tuning are fitted to the samples instead.
- What each trimmer adjusts.
- The cymbal's sound, until its three recordings can be unpacked.
