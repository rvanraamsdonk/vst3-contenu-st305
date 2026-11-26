// Output level survey:  levels
// Each factory rhythm, four bars at 120 bpm and 48 kHz, at the plugin's default panel and with everything at maximum:
// sample peak (dBFS), RMS (dBFS) and integrated loudness (LUFS, BS.1770-4, as the stereo pair the plugin puts out).
#include "../dsp/StixMix.h"
#include "../dsp/FactoryRhythms.h"

#include <cstdio>
#include <vector>

using namespace stix;

struct Biquad
{
    double b0, b1, b2, a1, a2, z1 = 0.0, z2 = 0.0;
    double tick (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

// BS.1770-4 integrated loudness of a mono signal played on both channels, 48 kHz.
static double lufs (const std::vector<double>& s)
{
    Biquad shelf { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 };
    Biquad hp { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 };
    std::vector<double> k (s.size());
    for (size_t i = 0; i < s.size(); ++i) { const double y = hp.tick (shelf.tick (s[i])); k[i] = y * y; }
    const size_t block = 19200, hop = 4800;
    std::vector<double> z;
    for (size_t at = 0; at + block <= k.size(); at += hop)
    {
        double sum = 0.0;
        for (size_t i = at; i < at + block; ++i) sum += k[i];
        z.push_back (2.0 * sum / (double) block);     // two equal channels
    }
    auto gated = [&z] (double gate)
    {
        double sum = 0.0; int n = 0;
        for (double v : z) if (-0.691 + 10.0 * std::log10 (v + 1e-30) > gate) { sum += v; ++n; }
        return n > 0 ? -0.691 + 10.0 * std::log10 (sum / n) : -100.0;
    };
    return gated (gated (-70.0) - 10.0);
}

static void survey (const char* title, const PanelLevels& panel)
{
    const int sr = 48000;
    std::printf ("%s\n rhythm   peak dBFS   RMS dBFS    LUFS   samples in the knee\n", title);
    for (int r = 0; r < 8; ++r)
    {
        Sequencer seq; loadFactoryRhythms (seq.memory); seq.rhythm = r; seq.variation = varFillIn; seq.fillInBars = 4; seq.start();
        Voices voices; voices.prepare (sr);
        Mix mix; mix.panel = panel; mix.prepare (sr);
        const double step = 60.0 / 4.0 / 120.0;
        const int steps = 4 * stepsPerBar (r);
        std::vector<double> s ((size_t) (sr * step * steps));
        std::array<double, numOutputs> a {}, sep {};
        int next = 0; double peak = 0.0, sq = 0.0; size_t knee = 0;
        for (size_t i = 0; i < s.size(); ++i)
        {
            if (next < steps && i >= (size_t) (next * step * sr))
            {
                const uint8_t bits = seq.clock();
                const double level = (bits >> accentTrack) & 1 ? 1.0 : mix.plainLevel();
                for (int v = 0; v < numVoices; ++v) if ((bits >> v) & 1) voices.trigger ((Voice) v, level);
                ++next;
            }
            voices.tick (a);
            const double y = s[i] = mix.tick (a, sep);
            peak = std::max (peak, std::abs (y)); sq += y * y; if (std::abs (y) > Mix::kneeStart) ++knee;
        }
        std::printf ("   %d      %7.1f    %7.1f   %7.1f   %6.2f %%\n", r + 1, 20.0 * std::log10 (peak), 10.0 * std::log10 (sq / (double) s.size()), lufs (s), 100.0 * (double) knee / (double) s.size());
    }
}

int main()
{
    PanelLevels def; def.slider = { 8, 8, 8, 8, 8, 8 }; def.accent = 8.0; def.volume = 8.0; def.tone = 14.0;
    survey ("Default panel (sliders 8, ACC 8, VOLUME 8, TONE 14)", def);
    PanelLevels max; max.tone = 20.0; max.volume = 10.0;
    survey ("Everything at maximum", max);

    // All seven voices on one accented step, everything at maximum: the worst case for the output stage.
    Voices voices; voices.prepare (48000);
    Mix mix; mix.panel = max; mix.prepare (48000);
    std::array<double, numOutputs> a {}, sep {};
    for (int v = 0; v < numVoices; ++v) voices.trigger ((Voice) v, 1.0);
    double peak = 0.0;
    for (int i = 0; i < 48000; ++i) { voices.tick (a); peak = std::max (peak, std::abs (mix.tick (a, sep))); }
    std::printf ("All voices at once, accented, everything at maximum: peak %.1f dBFS\n", 20.0 * std::log10 (peak));
    return 0;
}
