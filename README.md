# Contenu ST-305

A drum machine plugin by Contenu (VST3 and standalone, Windows and macOS), modelled on the Sound Master Stix
Programma ST-305, an early-1980s analog rhythm box close to the Boss DR-55. Not affiliated with or endorsed by
Sound Master, Boss or Roland.

No schematic of the ST-305 was ever published, and no faithful emulation of it was available. Its voices were rebuilt from photos
of its board, the DR-55 service notes and recordings of working units; its sequencer follows its owner's manual.
Seven voices and accent, eight rhythms of two bars (16 or 12 steps), variation and fill-in, step writing as on the
machine, and the machine's panel. Added: host sync, MIDI notes, six separate outputs, a step grid, pattern sets,
undo, tom tuning and unit ageing.

Website: https://rvanraamsdonk.github.io/vst3-contenu-st305/ · Downloads: [Releases](https://github.com/rvanraamsdonk/vst3-contenu-st305/releases)

The owner's manual ([docs/StixMaster-Manual.pdf](docs/StixMaster-Manual.pdf)) is built into the plugin and opens
from its menu. The plugin's file name is StixMaster.

## Repository

| Path | What |
|---|---|
| `dsp/` | the engine in plain C++: `StixVoices.h` (sound generators), `StixMix.h` (accent, mix, tone, output), `StixSequencer.h`, `FactoryRhythms.h` |
| `plugin/` | JUCE processor and editor; `plugin/ui/` holds the panel parts, step grid and settings |
| `contenu/` | the shared Contenu design kit |
| `tests/` | `engine_tests` (against the measured figures) and `plugin_tests` (state, buses, sync, MIDI, presets, undo) |
| `tools/` | `render` (WAVs without a host), `ui_snapshot` (editor to PNG), `kicad_gen.pl` (schematic), `build_manual.ps1`, `analysis/` (the measuring scripts) |
| `docs/` | [technical.md](docs/technical.md) (how it was rebuilt, every figure and its source), the manual, `schematic.pdf`, `reference/` (manuals and service notes), `images/`, the website |
| `hardware/kicad/` | the reconstructed schematic (KiCad 10) |
| `third_party/fonts/` | Inter, JetBrains Mono (SIL OFL) |

## Build

Windows needs Git and Visual Studio Build Tools with "Desktop development with C++":

```
.\build.cmd -Setup    once, asks for admin: makes C:\Program Files\Common Files\VST3\StixMaster writable
.\build.cmd           pull main, build, test, validate, install the VST3 and the manual for Cubase
.\build.cmd -Auto     every 5 minutes: when main has changed and Cubase is closed, build and install
.\build.cmd -AutoOff  stop that
```

macOS needs Xcode command line tools and CMake (`brew install cmake ninja`): `./build.sh` builds, tests and
installs the VST3 (`--universal` for Apple silicon and Intel).

The first build downloads JUCE 8.0.8. Validation uses pluginval from `PLUGINVAL` or `tools\pluginval` beside the
repository folder when present.

The manual: `powershell -File tools\build_manual.ps1` (needs `-DSTIXMASTER_BUILD_SNAPSHOT=ON` and Microsoft Edge)
renders the screenshots and prints `docs\manual\manual.html` to `docs\StixMaster-Manual.pdf`.

## Licence

GNU AGPLv3 (see `LICENSE`), as JUCE 8 is used under the AGPLv3. The fonts are under the SIL Open Font License.
The reference documents in `docs/reference` belong to their owners.
