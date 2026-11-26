# StixMaster SM305: technical document

Reconstruction of the Sound Master Stix Programma ST-305 drum machine. No factory schematic exists. This
document and the KiCad schematic in `hardware/kicad/` (print: `docs/schematic.pdf`) record how it was done and why.
Owner's manual: `docs/StixMaster-Manual.pdf`.

Status 2026-11-26, version 0.2.2: analysis complete as far as the sources allow; instrument built, calibrated where the
sources allow, tested, and through a final quality pass. Sections 1 to 8: the analysis. 9 to 14: the instrument as built. 15: calibration. 16: open.

## 1. Sources

All files are in `docs/reference` (index and original names: `docs/reference/README.md`; paths below are relative
to it). The tools that measured them are in `tools/analysis`.

| Source | What it gives |
|---|---|
| English manual, 8 pages (`manuals/st-305-manual-en.pdf`) | controls, write and play procedure, trigger specification |
| French manual, 10 pages, cleaner scan (`manuals/st-305-manual-fr.pdf`) | same, plus readable factory rhythms (page 7) and more detail on accent and outputs |
| 12 board photos (`photos/board/`) | component side overview (board-170952), solder side overview (board-171030), close-ups, spares list |
| 8 product photos (`photos/unit/`) | panel layout, colours, rear jacks; `panel-straight-on.jpg` is the layout reference |
| Sample set 1, 20 recordings (`audio/hits-set1/`) | BD, LT, HT, SD, CH, OH, CY struck soft, medium, hard (trigger strength, not the TONE knob: see section 15). 14 unpack; CY x3, HT-soft, LT-hard, LT-soft are damaged |
| Sample set 2, 7 single hits (`audio/hits-set2/`: `kick1`, `LoTom1`, `HiTom1`, `Snare1`, `CH1`, `OH1`, `Cymbal1`, mono, normalised) | one take per voice from another recording chain or unit, including the cymbal |
| Two long recordings (`audio/patterns/group-a-variation-a.wav`, `group-a-fill-in-4.wav`, Cubase exports, 24 bit, 66 s and 129 s) | eight rhythms played in context at 112.5 bpm (step 133.3 ms); not the factory rhythms |
| Boss DR-55 service notes, Feb 21 1980 (`dr-55/boss-dr-55-service-notes-1980.pdf`) | full schematic, parts list, board layout, voice specifications: the reference design |

Confidence marks: **A** read directly from a source. **B** inferred from the board, consistent with the
samples. **C** taken from the DR-55 and fitted to the samples.

## 2. The machine

Panel, upper deck: seven level sliders (BD, LT, HT, SD, OH/CH, CY, ACC, scale 0 to 10), TEMPO (1 to 20), DOWN
BEAT LED. Lower deck: RHYTHM SELECTION (1 to 6 = 16 step, 7 and 8 = 12 step), VOL./POWER (0 to 10), TONE (1 to
20, soft to hard), SOUND (BD LT HT SD CH OH CY ACC), CLEAR, FILL-IN (4, 8, 16), VARIATION (A, B, AB, FILL-IN),
MODE (PLAY, WRITE), START, STOP. Rear: six separate outputs (BD LT HT SD HH CY), OUT PUT, FOOT SW., TRIGGER SQ,
OUT, IN, AC adaptor 6 V. Four 1.5 V cells; they also keep the memory.

## 3. Sequencer (A)

- 8 rhythms x 2 bars (A, B) x 16 steps (12 used in positions 7 and 8) x 8 tracks (BD LT HT SD CH OH CY ACC).
- Variation A or B repeats one bar. AB plays A then B. FILL-IN plays A, with B as the last bar of every 4, 8
  or 16 bars (A A A B, 7 x A then B, 15 x A then B).
- Write: stop, choose rhythm and variation, MODE to WRITE (LED lights: step 1), choose the track with SOUND,
  then START = note, STOP = rest, one step per press. The step counter wraps at the bar end (or after two
  bars in AB) and the LED lights again. Steps already written sound while writing. CLEAR held about a second
  empties the selected bar, or both bars in AB.
- Play: START and STOP (or a push-on/push-off foot switch, which disables the keys). LED on the first step of
  each bar.
- Trigger IN and OUT: the step clock, positive pulse of 8 to 10 ms, under 6 V. SQ: the accent track.
- Factory rhythms: positions 1, 2, 3, 4 and 7. Positions 5, 6 and 8 are empty (the manual says to start
  writing at 5). Grids are in the French manual, page 7.

### 3.1 Factory rhythms (A)

Transcribed from the French manual, page 7, from 2x enlargements. `x` = note, `.` = rest, `|` every four steps
(three in position 7). Left bar is A, right bar is B.

```
Position 1   play with A or FILL-IN
ACC  ....|....|....|....    ....|x...|....|....
CY   ....|....|....|....    ....|x...|....|....
OH   ....|....|..x.|....    ....|....|....|....
CH   x.x.|x.x.|x.x.|x.x.    ....|....|....|....
SD   ....|x...|....|x...    ....|x...|....|....
HT   ....|....|....|....    ....|....|xxx.|....
LT   ....|....|....|....    ....|....|....|xxx.
BD   x...|..x.|x...|..x.    x...|....|....|..x.

Position 2   play with A or FILL-IN
ACC  ....|....|....|....    ..x.|....|....|...x
CY   ....|....|....|....    ....|....|....|...x
OH   ..x.|..x.|xx.x|.x..    ....|....|....|....
CH   xx..|xx..|....|....    ....|....|....|....
SD   ....|x...|....|x...    xxx.|.x..|....|....
HT   ....|....|....|....    ....|....|x..x|....
LT   ....|....|....|....    ....|....|....|.x..
BD   x.x.|.x..|.x..|xx.x    ....|....|...x|...x

Position 3   play with AB
ACC  x...|x...|.x..|x...    ....|x...|....|xx.x
CY   x...|....|....|....    ....|....|....|....
OH   ..x.|..x.|..x.|..x.    ..x.|..x.|..x.|..x.
CH   xx..|xx..|xx..|xx..    xx..|xx..|xx..|xx..
SD   ....|x...|.x..|x...    ....|x...|....|xx.x
HT   ....|x...|....|...x    ....|x...|....|x...
LT   ....|..x.|....|..x.    ....|..x.|....|..xx
BD   x..x|x..x|x..x|x..x    x..x|x..x|x..x|x..x

Position 4   play with AB
ACC  ....|x...|....|x...    ..x.|.x..|x...|..x.
CY   ....|....|....|....    ....|....|....|....
OH   ....|....|....|....    ....|....|....|....
CH   x.x.|x.x.|x.x.|x.x.    x.x.|x.x.|x.x.|x.x.
SD   ....|x...|....|x.xx    ....|....|....|..xx
HT   ....|....|....|....    ....|....|....|xx..
LT   ....|....|....|....    ....|....|....|....
BD   x..x|.x.x|x..x|.x.x    ..x.|.x..|x...|..x.

Position 7   12 step, play with AB
ACC  ...|...|...|...    ...|...|...|...
CY   ...|...|...|...    ...|...|...|...
OH   xx.|...|xx.|...    xx.|...|xx.|...
CH   ...|x.x|...|x.x    ...|x.x|...|x.x
SD   ...|...|...|...    ...|...|.x.|x.x
HT   ...|x..|...|...    ...|x..|...|...
LT   ...|...|...|x.x    ...|...|...|x.x
BD   x..|x..|x..|.x.    x..|x..|x..|.x.
```

Checked dot by dot against the scan of page 7 on 2026-11-22 (and by script against `dsp/FactoryRhythms.h`, section 10).

### 3.2 Checked against the recordings (A)

The two long recordings are of one unit playing its eight rhythm positions, first with VARIATION on A, then
on FILL-IN (fill-in switch on 4). Step clock 133.3 ms in every position (112.5 bpm).

Panel settings during the recording (video frame, `docs/reference/audio/patterns/panel-settings-variation-a.png`; readings to about
half a division): sliders BD 9.5, LT 9.5, HT 9.5, SD 9, HH 8, CY 7.5, ACC 10; TEMPO about 12.5; VOL. about 9;
TONE about 17 (towards hard); FILL-IN 4; VARIATION A; MODE PLAY. This gives one calibration point for the
tempo scale: 12.5 on the dial is 112.5 bpm. It also fixes the mix balance and tone of the recordings, so the
plugin at these settings must match them.

Second recording (`docs/reference/audio/patterns/panel-settings-fill-in-4.png`): identical sliders, tempo, volume and tone;
VARIATION in its lowest position (FILL-IN), FILL-IN switch in its top position (4). The DOWN BEAT LED is
lit in the frame.

- 16-step positions with FILL-IN: 128 steps recorded, bars 1 to 3 identical, bar 4 different (tom and snare
  rolls), then the cycle repeats. This confirms A, A, A, B.
- Positions 7 and 8 run at the same step clock with 12 steps per bar (bar 1.6 s against 2.13 s): 96 and 48
  steps recorded. The 12-step bar is a shorter bar, not a slower triplet clock.
- The rhythms in this unit are not the five printed in the manual (its memory was reprogrammed), so they do
  not confirm section 3.1.
- The automatic step detection separates bass drum, snare and hi-hat well but confuses the toms with the bass
  drum; a per-step transcription of these eight rhythms is not done.

Hardware (B): the DR-55 scheme doubled. DR-55: one TC5501P (256 x 4 bit) holds four tracks; a 4520 dual
counter gives the step address, the rhythm switch and variation switch give the upper address lines, a 4011
makes the tempo clock and the start/stop flip-flop, diode gates reset the counter after 12 or 16 steps. The
ST-305 has two TC5501P (eight tracks), one TC4520BP, one TC4011UBP, and a TC4584BP between the fill-in and
variation switches that the DR-55 lacks (bar counting for fill-in).

## 4. Sound generators

### 4.1 Measurements from the recordings

| Voice | Pitch | Decay to -10 / -20 / -40 dB | Notes |
|---|---|---|---|
| BD | 85 Hz (78 Hz in the first cycle) | 46 / 76 / 154 ms | pure tone, no change with TONE |
| LT | 127 Hz | 46 / 82 / 150 ms | |
| HT | 174 Hz, 187 Hz at onset | 16 / 42 / 122 ms | |
| SD | 247 Hz body + noise | 12 to 16 / 30 to 34 / 112 to 146 ms | noise band 1 to 18 kHz |
| CH | lines between 6.2 and 9.4 kHz | 32 / 46 ms | |
| OH | same lines | 132 / 166 ms | |
| CY | see set 2 | | |

Second set (single hits):

| Voice | Pitch | Decay to -10 / -20 / -40 dB | Notes |
|---|---|---|---|
| BD | 82 to 86 Hz | 40 / 82 / 120 ms | agrees with set 1 |
| LT | 147 to 151 Hz | 44 / 108 / 230 ms | set 1: 127 Hz |
| HT | 185 Hz, 216 Hz at onset | 22 / 78 / 178 ms | set 1: 174 Hz |
| SD | 247 Hz body + noise | 16 / 24 / 80 ms | agrees with set 1 |
| CH | lines 6.3 to 9.6 kHz | 30 / 58 ms | |
| OH | same band | 288 / 310 ms | set 1 files end at about 260 ms, so its 166 ms is cut short |
| CY | band centred near 9 kHz (lines 8.5 to 9.6 kHz), brighter than the hi-hat | 360 / 544 / 854 ms | only cymbal reference |

The bass drum and snare agree between the sets; the toms differ by 6 and 16 percent. That fits tuning
trimmers on the toms (the board has five single-turn trimmers) (C). The hi-hat lines differ slightly between
the sets, as free-running oscillators would between units or over time.

Hi-hat lines, present in all five CH and OH recordings within 30 Hz: 6930, 7005, 7155, 7335, 7785, 7995,
8100, 8175, 8295, 9150, 9330 Hz. The snare's high-frequency lines differ from take to take (noise).

### 4.2 DR-55 reference circuits (A, from the service notes)

- **BD**: Q7 with a three-section network C2, C3, C4 = 68n and R7, R8, R9 = 22k to ground, C5 = 68n from
  the far end back to the collector, R5 = 2.2M collector to base, R4 = 10k to supply, R12 = 820 in the
  emitter (a 1.8k trimmer on early units: decay). Trigger through R11 = 680k. Buffer Q1 (C1 = 47n in,
  220k collector to base, R6 = 22k, R1 = 1k), out through R10 = 150k and C26 = 27n. Specification: 62 Hz.
- **SD body**: Q10 with C15, C16, C17 = 6.8n, 22k and 22k to ground, 2.2M collector to base, R25 = 10k,
  R27 = 330, trigger through R30 = 470k, out through R26 = 180k and C18 = 4.7n. Specification: 320 Hz.
- **RS** (rim shot, not in the ST-305): same cell with 1.5n and 2.2n. 1330 Hz.
- **Noise**: Q8 (reverse-biased junction) into Q9, trimmer VR7.
- **SD noise gate**: Q11; the trigger charges C19 = 27n through D3 and R32 = 120k; noise enters through
  C23 = 2.2n.
- **HH**: Q12 turns the trigger into an envelope on C37 = 18n; Q7 amplifies noise with L1 = 45 mH and
  C35 = 6.8n as collector load (9.1 kHz); out through R52 = 10k and C27 = 2.2n. Specification: 50 ms.
- **Accent**: FET Q3 (2SK30A) with VR4 = 500k raises the gain on accented steps.
- **Output**: VR2 = 10k volume, Q4 with TONE VR1 = 1M and C10 = 1.8n in its feedback.

### 4.3 ST-305 voices

| Voice | Board evidence | Model | Fitted values |
|---|---|---|---|
| BD | jack 1 column: two transistors, four white and four red film capacitors, multi-turn trimmer | DR-55 BD (B) | network capacitors ~47n for 85 Hz (C) |
| LT | jack 2 column: one transistor, electrolytic, film capacitors, trimmer | DR-55 SD cell (B) | ~15n for 138 Hz, the middle of the two units (127 and 147 to 151 Hz) (C) |
| HT | jack 3 column: same | DR-55 SD cell (B) | ~12n for 180 Hz (174 and 185 Hz measured) (C) |
| SD | jack 4 column: same, plus noise | DR-55 SD cell and noise gate (C) | ~8.2n for 247 Hz (C) |
| CH, OH | TC4584BP with six film capacitors and a resistor row; row of green capacitors; centre coil | six oscillators into the DR-55 HH stage (B) | tank ~7.5n with 45 mH (8.6 kHz); envelope capacitor 18n (CH), ~68n (OH) (C) |
| CY | second coil under the CY jack | same source, tuned stage at 9.1 kHz, envelope 544 ms to -20 dB (C) | tank ~6.8n with 45 mH, envelope ~220n (C) |

The fitted capacitor values scale the DR-55 values by frequency (f is proportional to 1/C with the resistors
unchanged). They are estimates until a capacitor marking can be read. Code, this table and the schematic carry the
same values; section 9.1 lists them side by side.

## 5. Accent, mix, tone, outputs

- Each voice: generator, separate-output jack, level slider, mix (A). A plug in the jack takes the voice out
  of the mix and bypasses the slider.
- Accent (C): raises the trigger pulse of every voice on an accented step; amount set by the ACC slider; FET as
  in the DR-55. A harder trigger also opens the snare noise gate disproportionately (sample set 1: the snare has
  1.7 % of its energy above 1 kHz when struck soft and 13.7 % when struck hard).
- Mix and tone (B): TA75558P dual op-amp; TONE with a 15 nF film capacitor (marked 153K 50): a treble cut on the
  mix. No recording varies the TONE knob, so its range is an estimate (C).
- Output (B): the op-amp runs from 6 V and rounds off towards its rails instead of clipping.

## 6. Parts read from the board (A)

TC5501P x2, TC4520BP, TC4011UBP, TC4584BP x2, TA75558P, 2SC1815 (many), 2SK30A, two coils, one multi-turn and
five single-turn trimmers, six 1/4 inch output jacks plus OUT PUT and FOOT SW., three mini jacks, three slide
switches, two rotary switches, START and STOP key switches, CLEAR push button, LED. Resistors read so far:
470k (yellow violet yellow) at the memories. Capacitor read so far: 15 nF at TONE.

### 6.1 Board observations

- Single-sided board, ground as wide copper areas with the signal tracks isolated between them.
- A bundle of eight parallel tracks runs from the logic area to the voice area (photo 171100): the eight
  track outputs of the two memories, one trigger line per voice plus accent (B).
- This unit has been repaired or modified on the solder side: a modern gold electrolytic across the pads at
  the bass drum corner, a blue electrolytic at the battery-lead corner, and a green wire linking pads at
  three jacks to a point near the board centre. None of these are original.
- Limit of the photos: the solder-side overview is 1484 pixels for the whole board (about 0.2 mm per pixel)
  and the close-ups are oblique views of corners. Tracks can be followed in bundles, but not reliably pad to
  pad, and most resistor bands under the jacks cannot be read. A pad-to-pad netlist needs straight-on photos
  of each board quarter, both sides, at roughly 3000 pixels or more per quarter.

## 7. Schematic

`hardware/kicad/stixmaster.kicad_sch`, written by `tools/kicad_gen.pl`; edit the script, not the file. One A0
sheet with three areas. A PDF print is in `docs/schematic.pdf`. Checked with KiCad 10.0.8 : the electrical rules check reports 0 violations. Values without a mark are DR-55 values; values with `~` are fitted.

| Sheet | Content | State |
|---|---|---|
| 1 | Sound generators: BD, LT, HT, SD body, metal source, CH, OH, CY | component level |
| 2 | Supply, noise, snare noise gate (component level, DR-55); separate outputs, sliders, accent, mix, tone, volume (blocks: parts known, wiring not traced) | drawn |
| 3 | Sequencer: memories, step and bar counters, step length, rhythm and variation select, clock, write logic (blocks with pin functions) | drawn |

## 8. Method

Photos were enlarged tile by tile; the solder side was mirrored to lie over the component side. Recordings
were analysed for pitch (zero crossings), decay (2 ms RMS envelope) and spectrum (15 Hz steps, 3 to 13 kHz).

## 9. Engine model

Code: `dsp/StixVoices.h`, `dsp/StixMix.h`. Tests: `tests/engine_tests.cpp`. Renders: `tools/render.cpp`
(`build\Release\render.exe out` writes one WAV per voice and `demo.wav`). Comparison with the recordings:
`tools/analysis/compare_hits.cpp` (section 15).

| Block | Model | Set by |
| --- | --- | --- |
| BD, LT, HT, SD body | resonator kicked by the trigger; frequency and ring time are the cell's network; pitch a little higher while the swing is large | `VoiceSettings` (Hz, ring time constant, sweep) |
| SD noise | white noise, 700 Hz to 6 kHz band, through a gate that rises in 3.2 ms and dies away with a 60 ms time constant | noise seconds, attack, level, band |
| Metal source | six band-limited square oscillators, summed, run at about 176 kHz whatever the host rate, then an eighth-order low-pass at 11.5 kHz | six frequencies, spread, band |
| CH, OH | source through two high-pass sections at 7.6 kHz (coupling capacitors) and a tuned stage at 8.6 kHz, Q 2, envelope 22.6 ms and 135 ms | hat Hz, Q, seconds |
| CY | same source, high-pass at 8.5 kHz, tuned stage at 9.1 kHz, Q 3.5, envelope 236 ms | cymbal Hz, Q, seconds |
| Accent | the trigger height: 1 on an accented step, lower on a plain one; the snare noise follows it with a power of 2.5 | `Mix::accentDepthDb`, `sdNoiseCurve` |
| Mix | sliders and volume smoothed over 20 ms, separate outputs remove a voice from the mix, tone as one-pole treble cut, soft-knee output stage | `PanelLevels`, `outputGain` |

Every filter gives the same response at every sample rate: one-poles are bilinear with the cutoff pre-warped, the
tuned stages are matched to the analog band-pass (analog poles; numerator solved for the analog gain at the centre
and at half the sample rate), and the snare noise is scaled to 44.1 kHz. Each voice's level stays within 0.4 dB and
its decay within one 2 ms measuring step from 44.1 to 192 kHz (engine tests).

Test results (48 kHz), with the measured range each must fall in:

| Figure | Model | Measured range |
| --- | --- | --- |
| BD pitch | 85 Hz | 82 to 88 |
| BD decay to -20 dB | 80 ms | 76 to 82 |
| LT pitch | 138 Hz | 127 to 151 |
| LT decay to -20 dB | 100 ms | 82 to 108 |
| HT pitch, onset pitch | 180 Hz, 190 Hz | 174 to 185, 187 to 216 |
| HT decay to -20 dB | 62 ms | 42 to 78 |
| SD body | 250 Hz | 247 |
| SD decay to -20 dB | 22 ms | 24 to 30 |
| SD share above 1 kHz, whole hit | 2.9 % | 1.8 to 2.8 % |
| CH decay to -20 dB | 50 ms | 46 to 58 |
| CH share 7 to 10 kHz / above 10 kHz | 63 / 19 % | 57 to 64 / 15 to 21 % |
| OH decay to -20 dB | 310 ms | 310 |
| CY decay to -20 dB | 542 ms | 544 |
| CY share 7 to 10 kHz / above 10 kHz | 68 / 23 % | 68 / 23 % |
| Accent at ACC 10 | 6 dB | not measurable from the sources (section 15) |

### 9.1 Fitted values in one place

Every value that is fitted rather than read from a source, as the code, section 4.3 and the schematic carry it.

| Value | Code (`VoiceSettings`) | Schematic part | Source |
| --- | --- | --- | --- |
| BD pitch, ring | 85 Hz, 34 ms | network ~47n | both sample sets |
| LT pitch, ring | 138 Hz (trimmer 120 to 155), 41 ms | ~15n | sets 1 and 2 (127, 147 to 151 Hz) |
| HT pitch, ring | 180 Hz (trimmer 165 to 195), 26 ms | ~12n | sets 1 and 2 (174, 185 Hz) |
| SD body pitch, ring | 247 Hz, 8.5 ms | ~8.2n | both sets, frame by frame |
| SD noise gate | rise 3.2 ms, fall 60 ms, level 0.13, band 0.7 to 6 kHz | 27n, 120k (DR-55) | both sets |
| Metal oscillators | 511, 539, 622, 637, 777.5, 888 Hz | six RC pairs on the TC4584BP | hi-hat lines (section 15) |
| Metal band limit | 11.5 kHz | (losses, not a part) | hi-hat and cymbal band shares |
| Hi-hat stage | high-pass 7.6 kHz, tank 8.6 kHz Q 2 | ~7.5n, 45 mH | hi-hat band shares |
| CH, OH envelopes | 22.6 ms, 135 ms | 18n, ~68n | both sets |
| Cymbal stage | high-pass 8.5 kHz, tank 9.1 kHz Q 3.5, envelope 236 ms | ~6.8n, 45 mH, ~220n | set 2 |
| Balance | snare 0.7, metal 0.068 | (resistor values, not traced) | long recordings |

Calibration since: section 15.

## 10. Sequencer model

Code: `dsp/StixSequencer.h` (memory of 8 x 2 x 16 bytes, one bit per track; step and bar counters; variation and
fill-in; write mode; CLEAR) and `dsp/FactoryRhythms.h` (the five printed rhythms, compared row by row with
section 3.1 by script: 40 rows, 0 differences). Tests in `tests/engine_tests.cpp`: rhythm 1 plays as printed;
fill-in 4 gives A A A B and fill-in 8 gives seven A then B; AB alternates; the 12-step bar wraps after 12
clocks; dial 12.5 gives a 133.3 ms step; write mode enters one step per press, wraps to step 1, keeps other
tracks, continues into bar B in AB; CLEAR empties the bar.

Tempo dial law: `bpm = 112.5 x 1.0829^(dial - 12.5)`, about 45 bpm at 1 and 204 bpm at 20. Only the point at
12.5 is measured; the rest is an assumption until a second point is known.

## 11. Plugin

Code: `plugin/PluginProcessor.h/.cpp`. Validated with pluginval at strictness 5.

- Parameters: the seven sliders, tempo, volume, tone, rhythm, variation, fill-in, mode, sound, start/stop, rhythm on;
  in settings: follow host, low and high tom tuning, accent velocity, 12-step bars, unit ageing.
- Host sync (default): while the host plays, the step is taken from the song position (sixteenth notes), so the
  rhythm always sits on the bar and follows tempo changes, locating and cycle loops (a block that runs over the
  loop end is folded back to the loop start). Starting between two steps waits for the next step. When the host is
  stopped, or with follow host off, START/STOP and the TEMPO dial run it.
- Rhythm on (`rhythmOn`, saved with the project, on by default): START sets it, STOP clears it. Off, the rhythm
  stays silent while the host plays and only MIDI notes sound; the readout shows OFF.
- WRITE mode: the START and STOP keys enter a note or a rest for the track chosen with SOUND; the step sounds
  with what is stored; CLEAR empties the bar.
- MIDI: General MIDI drum notes play the voices (35/36 BD, 37/38/40 SD, 41/43/45 LT, 47/48/50 HT, 42/44 CH,
  46 OH, 49/51/52/55/57 CY); velocity at or above the accent velocity (default 100) plays accented.
- Outputs: stereo mix, plus six mono outputs BD LT HT SD HH CY, off by default. Activating one in the host
  removes that voice from the mix, as a plug in the jack does.
- State: all parameters except START/STOP, the pattern memory, the pattern set's name and whether it was edited,
  the window size and the grid, with `stateVersion` 2 (absent in 0.1.0 projects, which load unchanged).

## 12. Interface

Code: `plugin/PluginEditor.h/.cpp` and `plugin/ui/`, the Contenu kit in `contenu/` (copied from Scoundrel; the
shared registry of product dots in `contenu/ui/Tokens.h` gives StixMaster lime). The panel's colours are sampled
from the photos and live in `plugin/ui/Style.h` and the drawing code: the one place where raw colour values stand
in for kit tokens, because the panel copies hardware, not the Contenu look.
Fonts in `third_party/fonts` (SIL OFL). Check without a host: `ui_snapshot <out.png> [default|grid|settings|about]`
(configure with `-DSTIXMASTER_BUILD_SNAPSHOT=ON`). Current pictures: `docs/images/ui-panel.png`, `ui-grid.png`, `ui-settings.png`.

- Window drawn at 1100 x 642 (860 with the step grid) and scaled as a whole. It opens at 80 percent (880 x 514); Size 70 to 200 percent in the menu.
- The panel is laid out in the coordinates of the straight-on reference photo: every knob, slider, switch, key,
  label box, scale and connecting line sits where it does on the unit, with the same colours (blue-grey matte
  case, off-white print, brown-orange print for WRITE functions). Knobs, slide pots, slide switches, keys, the
  CLEAR button and the LED are drawn with light from the upper left and their own shadows. The static artwork
  is rendered once at twice the size. Reference picture: `docs/images/ui-panel.png`.
- The two names on the panel (upper left and centre of the front field) are StixMaster lettering in the place
  and manner of the original names, not copies of the original logotypes.
- Panel: the unit's two decks. Upper: name, seven sliders with their 0 to 10 scales, TEMPO 1 to 20, DOWN BEAT
  LED (legend in two words, as printed). Lower: RHYTHM SELECTION, VOLUME, TONE, SOUND, CLEAR, the FILL-IN, VARIATION and MODE slide switches,
  START and STOP keys with NOTE and REST above them. White legends for PLAY, orange for what works in WRITE.
- Top bar (Contenu): section 14.
- GRID (Contenu look: key-style steps, amber when written, amber frame on the playing step, drag to write or clear a run): the selected rhythm's memory, bars A and B, one row per track; click a step to set or clear it; the
  playing step is outlined. It edits the same memory as WRITE mode.
- Settings (behind the cog, in the kit's look; a click outside closes it): follow host, low and high tom tuning,
  accent velocity, rhythms 7 and 8, unit ageing, restore the factory rhythms.
- START and STOP: in PLAY they start and stop the internal clock and switch the rhythm on and off (with follow
  host on, the host's transport runs the rhythm while it is on); in WRITE they enter a note or a rest.

## 13. Robustness and tests

- Pattern memory: one atomic byte per step, so the editor (grid, restore) and project loading never tear what the
  audio thread reads.
- START/STOP is not saved with the project. The readout names the clock: HOST with the host's tempo, OFF HOST when
  the rhythm is switched off while the host plays, FREE or STOP with the TEMPO dial's tempo, or nothing in WRITE.
- The project's pattern-set name is guarded by a lock, and loading a project from any thread starts a fresh undo list
  (cleared on the editor's next use of it).
- About names the commit that was built: `cmake/commit.cmake` writes `build/generated/Commit.h` at every build
  (a `+` marks uncommitted changes).
- 12-step rhythms (7 and 8), setting "Rhythms 7 and 8": "3/4 bars, as the unit" (12 sixteenths a bar) or
  "Triplets in 4/4" (12 steps fill one 4/4 bar, a third of a beat each), in host sync and free run.
- Editor sources: `plugin/PluginEditor.cpp` (knobs, slide pots, panel, window) with `plugin/ui/Style.h`
  (photo coordinates, colours, printed artwork), `PanelParts.h` (slide switches, keys, top-bar keys), `StepGrid.h`,
  `SettingsSheet.h`. The unused Michroma face is gone.
- Tests: `engine_tests` (voices against the recordings, every voice at five sample rates, mix, sequencer) and
  `plugin_tests` (state with patterns and version, START/STOP not restored, rhythm off, cycle loops, late start,
  edited mark, undo after loading, bus layouts, host-sync stepping, triplets, MIDI notes, separate outputs; pattern
  sets in a temporary folder), both in ctest. `build.ps1` then runs
  pluginval at strictness 5 when it finds it (`PLUGINVAL` or `tools\pluginval beside the repository folder`); a failure stops the install.

## 14. Product and UX

- Top bar, left to right: badge, MIDI LED, UNDO and REDO, pattern sets (arrows, name list, SAVE), readout, maker,
  GRID, settings cog, menu.
- One undo list (200 steps) for every pattern edit: grid clicks and drags, NOTE and REST in WRITE mode, CLEAR,
  restoring the factory rhythms, loading a pattern set. Ctrl+Z undoes, Ctrl+Y or Ctrl+Shift+Z redoes (once the
  panel has keyboard focus: click it first); the keys
  grey out when there is nothing to undo or redo. Panel controls are host parameters and follow the host's undo.
- Pattern sets: all eight rhythms, both bars, saved as `%APPDATA%\StixMaster\Patterns\<name>.stixpatterns`.
  Built in: "Factory" (the five printed rhythms) and "Empty". The name list also saves, deletes and opens the folder.
  The loaded set's name is saved with the project. A dot after the name marks rhythms that differ from the set as
  loaded or saved. Files from a newer StixMaster (`version` above 1) are not read.
- Restoring the factory rhythms asks first, and can be undone.
- Unit ageing (settings, 0 to 10, default 0 = the unit as measured): each part drifts by its own fixed amount, up to
  3 % in drum tuning, 5 to 12 % in decay times and 0.6 to 2.4 % in each metal oscillator.
- Every panel control has a name for screen readers and hosts, a tooltip, and double-click back to its default.
- CLEAR pressed in PLAY mode says "CLEAR WORKS IN WRITE MODE" in the readout.

## 15. Calibration log

- 2026-11-21, metal source. Searched for base frequencies whose odd harmonics fall on the recorded hi-hat lines
  with none missing inside the band. Result: 539 Hz (7005, 8100, 9150), 622 Hz (6855, 8100, 9330), 637 Hz
  (7005, 8295), 777.5 Hz (7005, 8565), 888 Hz (6225, 7995); 511 Hz is a weaker sixth candidate (7155, 8175 as
  even harmonics). The engine now uses these six. Its closed hi-hat shows lines at 6210, 6840, 6990, 7995,
  8085, 8280 and 8550 Hz against the recorded 6225, 6855, 7005, 7995, 8100, 8295 and 8565 Hz. Still unexplained
  in the recording: 6930, 7335 and 7785 Hz.
- 2026-11-21, remediation package 2. Tool: `tools/analysis/calibrate.cpp` (modes tone, sets, hits, choke, model).
  - Sample set 1 is not a TONE series: the hi-hat keeps 76 to 80 % of its energy above 6 kHz in all three takes,
    while the snare gets brighter from soft to hard. Soft, medium and hard are trigger strengths. The tone curve
    therefore has no reference; it stays an estimate (1.5 to 16 kHz).
  - Snare: noise level lowered and made to follow the trigger with a power of 2.5. Share above 1 kHz: model 0.019
    plain and 0.131 accented, recordings 0.017 soft and 0.137 hard; set 2 snare 0.112.
  - Balance: step levels in each voice's own band in the long recordings (sliders BD 9.5, SD 9, HH 8): BD 0.080,
    SD 0.026, HH 0.0011, so the hi-hat sits about 37 dB below the bass drum in this measure. The model was at 20 dB;
    hi-hat and cymbal are now 15 dB lower (`metalLevel` 0.18) and the snare 3 dB lower (`sdLevel` 0.7). Model now:
    BD 0.068, SD 0.034, HH 0.0009.
  - Hi-hat band: coupling high-pass 7.6 kHz, tuned stage 8.8 kHz. Share above 6 kHz: model 0.77, set 1 0.76 to 0.80,
    set 2 0.88.
  - Accent depth: the eight rhythms in the recordings have almost no accented steps (no second cluster of levels in
    any voice), so the depth cannot be measured. It stays at 6 dB with ACC at 10 (C).
  - Hi-hat choke: of the hat onsets that fall while an earlier hat still rings, 52 and 78 cut the tail and 217 and
    424 let it ring on. A closed hi-hat does not cut an open one; the model keeps them independent.
  - Headroom: output stage linear to 0.7 (-3.1 dBFS), soft knee above towards a ceiling of 0.95 (-0.45 dBFS), never
    reached. `outputGain` 1.7 (0.3 until 0.2.0: rhythm 1 peaked at -16.5 dBFS; 0.85 in 0.2.1: -7.4 dBFS, still
    quiet in Cubase). `tools/levels` at the default panel (sliders, ACC, VOLUME 8): accented bass drum -2.0 dBFS,
    factory rhythms peak -1.8 to -0.5 dBFS, -21 to -16 LUFS, 0.02 to 0.7 % of samples in the knee. Everything at
    maximum: 0.5 to 3.6 % in the knee (the bass drum is rounded off there), all voices on one accented step
    -0.4 dBFS. The voices and their balance are untouched; the separate outputs are unchanged. Both figures are
    engine tests.
  - CPU: coefficients are now computed when settings change; 0.3 % of one core with all voices retriggered every step.

- 2026-11-22, final QC, sound package. Tool: `tools/analysis/compare_hits.cpp` (every voice against both sample sets at
  44.1, 48, 96 and 192 kHz: peak, 50 ms level, decay, band shares, snare body and noise every 5 ms; `--write` makes
  recording-then-engine files for listening).
  - Sample rate. The hi-hat was 8.3 dB louder at 96 kHz and 13.7 dB at 192 kHz than at 44.1 kHz, the cymbal 9 and 13 dB;
    the snare's noise share fell from 19 % to 4 %. Causes: square-wave harmonics above 20 kHz that only a high rate
    carries, matched one-pole and bilinear band-pass filters whose response near half the sample rate moves with the
    rate, and white noise whose power per hertz falls as the rate rises. Fixed as in section 9; now within 0.4 dB.
  - Snare. The earlier fit used one 60 ms window and left the noise 12 dB too loud at the onset, dying 5 dB per 10 ms
    against 2.3 recorded. Frame by frame (every 5 ms) the recordings show the body falling about 11 dB in its first
    10 ms and the noise holding level for 20 ms, then falling. Refit: body ring 8.5 ms, noise gate with a 3.2 ms rise
    (DR-55 R32 and C19) and 60 ms fall, level 0.13, band to 6 kHz. Whole-hit share above 1 kHz: model 2.9 %, recordings
    1.8 and 2.8 %; 60 ms window: model 0.120 accented and 0.017 plain, recordings 0.137 hard and 0.017 soft. Snare step
    level against the bass drum in the long recording: model -9.7 dB, recording -9.7 dB.
  - Hi-hat and cymbal. Band limit 11.5 kHz, hat tank 8.6 kHz Q 2, cymbal tank 9.1 kHz Q 3.5. Shares 7 to 10 kHz / above
    10 kHz: hi-hat 63 / 19 % (recordings 57 to 64 / 15 to 21 %), cymbal 68 / 23 % (recording 68 / 23 %).
  - Balance. In the long recordings the hi-hat steps sit 36.5 dB below the bass drum steps (6.5 to 9.5 kHz against the
    bass drum's band); `metalLevel` 0.068 puts the model at 36.6 dB.
  - Still not matched: the recordings have 19 to 23 % of the snare's energy below 200 Hz, the model 12 %.
  - CPU: 0.7 % of one core with every voice retriggered on every step (the metal source runs four times over at 44.1 kHz).

## 16. Open

The analysis is complete as far as the sources allow. What would still improve it:

1. Sharper, straight-on photos of each board quarter, both sides: they would turn the voice circuits from DR-55
   topology fitted to recordings (B, C) into a traced netlist, and sheets 2 and 3 of the schematic from blocks into
   components. Without them, no further trace is possible (section 6.1).
2. A recording of the TONE knob at two or more positions: its range is an estimate (section 15).
3. A recording with accented and plain steps on the same voice: the accent depth is an estimate (section 15).
4. A second point on the TEMPO dial (dial position with its tempo): the dial law is an assumption (section 10).

5. The snare's energy below 200 Hz: 19 to 23 % in the recordings, 12 % in the model (section 15). Its source on the
   board (a low thump from the trigger pulse, or the body cell's own skirt) is not identified.

Still to check in Cubase (not testable outside a host): the MIDI LED on incoming notes, the green switch LEDs, a
separate output taking its voice out of the mix, saving and switching pattern sets, a cycle over one bar, Ctrl+Z
inside the plugin window.
