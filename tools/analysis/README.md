# Analysis tools

The scripts used to read the sources and measure the recordings (Perl from Git for Windows; no other dependencies).
Inputs were the manuals in `docs/reference` and recordings that are not in this repository (see `docs/reference/README.md`);
the tools that read recordings need your own under `docs/reference/audio`. Results are recorded in `docs/technical.md`.

| Tool | What |
| --- | --- |
| `pdf_images.pl` | page images out of the manual and service-note PDFs |
| `measure_hits.pl` | decay, pitch over time, spectrum peaks and band energy of single hits |
| `spectral_lines.pl` | narrow spectral lines of the hi-hat and cymbal |
| `oscillator_search.pl` | base frequencies of the six metal oscillators, fitted to those lines |
| `segments.pl` | the eight rhythms in a long recording, with onset intervals |
| `transcribe_steps.pl` | per-step voice detection in a long recording |
| `compare_hits.cpp` | every voice against both sample sets at four sample rates; `--write` makes listening files |
| `calibrate.cpp` | tone, trigger-strength, step-level balance and hi-hat choke measurements on the recordings and the engine |
| `engine_check.cpp` | engine pitch at four sample rates, mix peak, CPU |
| `../kicad_gen.pl` | writes the KiCad schematic |

Example: `perl tools/analysis/measure_hits.pl my-recording.wav`
