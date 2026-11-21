# StixMaster SM305

A drum machine plugin (VST3, standalone) after the Sound Master Stix Programma ST-305. By Contenu.
Not affiliated with or endorsed by Sound Master or Roland.

State: analysis. The plugin in this repo is a silent build shell. See [docs/technical.md](docs/technical.md)
and the schematic in `hardware/kicad/`.

## Build on your own PC

Builds are local only. Needs Git and Visual Studio Build Tools with "Desktop development with C++".

```
.\build.cmd -Setup    once, asks for admin: makes C:\Program Files\Common Files\VST3\StixMaster writable
.\build.cmd           pull main, build, test, install the VST3 for Cubase
.\build.cmd -Auto     every 5 minutes: when main has changed and Cubase is closed, build and install
.\build.cmd -AutoOff  stop that
```

The first build downloads JUCE 8.0.8 and takes about ten minutes. Log of automatic builds: `build\auto-build.log`.
