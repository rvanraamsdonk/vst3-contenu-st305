// Renders the voices to WAV files without a host:  render <output folder>
// One file per voice, plus demo.wav: four bars of factory rhythm 1 with fill-in at 112.5 bpm with the panel settings of the reference recording.
#include "../dsp/StixMix.h"
#include "../dsp/FactoryRhythms.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace stix;

static void writeWav (const std::string& path, const std::vector<double>& s, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) { std::printf ("cannot write %s\n", path.c_str()); return; }
    const uint32_t bytes = (uint32_t) s.size() * 2, riff = 36 + bytes, fmtLen = 16, rate = (uint32_t) sr, byteRate = rate * 2;
    const uint16_t pcm = 1, ch = 1, align = 2, bits = 16;
    std::fwrite ("RIFF", 1, 4, f); std::fwrite (&riff, 4, 1, f); std::fwrite ("WAVEfmt ", 1, 8, f); std::fwrite (&fmtLen, 4, 1, f);
    std::fwrite (&pcm, 2, 1, f); std::fwrite (&ch, 2, 1, f); std::fwrite (&rate, 4, 1, f); std::fwrite (&byteRate, 4, 1, f);
    std::fwrite (&align, 2, 1, f); std::fwrite (&bits, 2, 1, f); std::fwrite ("data", 1, 4, f); std::fwrite (&bytes, 4, 1, f);
    for (double v : s) { const double c = v > 1.0 ? 1.0 : (v < -1.0 ? -1.0 : v); const int16_t i = (int16_t) (c * 32767.0); std::fwrite (&i, 2, 1, f); }
    std::fclose (f);
    std::printf ("wrote %s\n", path.c_str());
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    const int sr = 48000;
    const char* names[numVoices] = { "BD", "LT", "HT", "SD", "CH", "OH", "CY" };
    const Output outs[numVoices] = { outBD, outLT, outHT, outSD, outHH, outHH, outCY };

    for (int v = 0; v < numVoices; ++v)
    {
        Voices voices; voices.prepare (sr);
        std::array<double, numOutputs> a {};
        for (int i = 0; i < 2000; ++i) voices.tick (a);
        voices.trigger ((Voice) v);
        std::vector<double> s ((size_t) (sr * (v == CY ? 1.5 : 0.6)));
        for (auto& x : s) { voices.tick (a); x = 0.8 * a[(size_t) outs[v]]; }
        writeWav (dir + "/" + names[v] + ".wav", s, sr);
    }

    // Factory rhythm 1 with FILL-IN on 4: bars A A A B, at the panel settings of the reference recording.
    Sequencer seq; loadFactoryRhythms (seq.memory); seq.rhythm = 0; seq.variation = varFillIn; seq.fillInBars = 4; seq.start();
    Voices voices; voices.prepare (sr);
    Mix mix; mix.panel.slider = { 9.5, 9.5, 9.5, 9.0, 8.0, 7.5 }; mix.panel.volume = 9.0; mix.panel.tone = 17.0; mix.prepare (sr);
    const double step = stepSeconds (tempoDialToBpm (12.5)); std::vector<double> s ((size_t) (sr * step * 66));
    std::array<double, numOutputs> a {}, sep {};
    int next = 0;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (next < 64 && i >= (size_t) (next * step * sr))
        {
            const uint8_t bits = seq.clock();
            const double level = (bits >> accentTrack) & 1 ? 1.0 : mix.plainLevel();
            for (int v = 0; v < numVoices; ++v) if ((bits >> v) & 1) voices.trigger ((Voice) v, level);
            ++next;
        }
        voices.tick (a);
        s[i] = mix.tick (a, sep);
    }
    writeWav (dir + "/demo.wav", s, sr);
    return 0;
}
