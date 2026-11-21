# StixMaster

A drum machine plugin (VST3, standalone) after the Sound Master Stix Programma ST-305, an early-1980s analog rhythm
box close to the Boss DR-55. By Contenu. Not affiliated with or endorsed by Sound Master, Boss or Roland.

No schematic of the ST-305 exists. Its voices were rebuilt from photos of its board, the DR-55 service notes and
recordings of a working unit; its sequencer follows its owner's manual. Seven voices and accent, eight rhythms of two
bars (16 or 12 steps), variation and fill-in, step writing as on the machine, and the machine's panel. Added: host
sync, MIDI notes, six separate outputs, a step grid, pattern sets, undo, tom tuning and unit ageing.

The owner's manual is [docs/StixMaster-Manual.pdf](docs/StixMaster-Manual.pdf).

## Repository

| Path | What |
|---|---|
| `dsp/` | the engine in plain C++: `StixVoices.h` (sound generators), `StixMix.h` (accent, mix, tone, output), `StixSequencer.h`, `FactoryRhythms.h` |
| `plugin/` | JUCE processor and editor; `plugin/ui/` holds the panel parts, step grid and settings |
| `contenu/` | the shared Contenu design kit |
| `tests/` | `engine_tests` (against the measured figures) and `plugin_tests` (state, buses, sync, MIDI, presets, undo) |
| `tools/` | `render` (WAVs without a host), `ui_snapshot` (editor to PNG), `kicad_gen.pl` (schematic), `build_manual.ps1`, `analysis/` (the measuring scripts) |
| `docs/` | [technical.md](docs/technical.md) (how it was rebuilt, every figure and its source), the manual, `schematic.pdf`, `reference/` (all source material), `images/` |
| `hardware/kicad/` | the reconstructed schematic (KiCad 10) |
| `third_party/fonts/` | Inter, JetBrains Mono (SIL OFL) |

## Build on your own PC

Builds are local only. Needs Git and Visual Studio Build Tools with "Desktop development with C++".

```
.\build.cmd -Setup    once, asks for admin: makes C:\Program Files\Common Files\VST3\StixMaster writable
.\build.cmd           pull main, build, test, validate, install the VST3 and the manual for Cubase
.\build.cmd -Auto     every 5 minutes: when main has changed and Cubase is closed, build and install
.\build.cmd -AutoOff  stop that
```

The first build downloads JUCE 8.0.8 and takes about ten minutes. Log of automatic builds: `build\auto-build.log`.
Validation uses pluginval from `tools\pluginval beside the repository folder` (or `PLUGINVAL`) when present.

The manual: `powershell -File tools\build_manual.ps1` (needs `-DSTIXMASTER_BUILD_SNAPSHOT=ON` and Microsoft Edge)
renders the screenshots and prints `docs\manual\manual.html` to `docs\StixMaster-Manual.pdf`. Rebuild it after
interface changes.
