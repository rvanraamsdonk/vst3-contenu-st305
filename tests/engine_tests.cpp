// Engine tests against the figures measured from the recordings (docs/technical.md 4.1).
#include "../dsp/StixMix.h"

#include <algorithm>
#include <cstdio>
#include <vector>

using namespace stix;

static int failures = 0;

static void check (bool ok, const char* what, double got, double lo, double hi)
{
    std::printf ("%s  %-34s %9.2f  (%.2f to %.2f)\n", ok ? "ok  " : "FAIL", what, got, lo, hi);
    if (! ok) ++failures;
}
static void within (const char* what, double got, double lo, double hi) { check (got >= lo && got <= hi, what, got, lo, hi); }

static std::vector<double> hit (Voice v, Output o, double seconds, double sr = 48000.0)
{
    Voices voices; voices.prepare (sr);
    std::array<double, numOutputs> out {};
    for (int i = 0; i < 2000; ++i) voices.tick (out);     // let the oscillators run in
    voices.trigger (v);
    std::vector<double> s ((size_t) (seconds * sr));
    for (auto& x : s) { voices.tick (out); x = out[(size_t) o]; }
    return s;
}

// Median frequency from positive-going zero crossings between two times.
static double pitch (const std::vector<double>& s, double sr, double from, double to)
{
    std::vector<double> f; double last = -1.0;
    for (size_t i = (size_t) (from * sr) + 1; i < (size_t) (to * sr) && i < s.size(); ++i)
        if (s[i - 1] < 0.0 && s[i] >= 0.0)
        {
            const double t = (double) (i - 1) + (-s[i - 1]) / (s[i] - s[i - 1]);
            if (last >= 0.0) f.push_back (sr / (t - last));
            last = t;
        }
    if (f.empty()) return 0.0;
    std::sort (f.begin(), f.end());
    return f[f.size() / 2];
}

// Time in ms until the 2 ms RMS envelope has fallen below the peak by the given dB for the last time.
static double decayMs (const std::vector<double>& s, double sr, double db)
{
    const size_t hop = (size_t) (sr * 0.002);
    std::vector<double> env;
    for (size_t i = 0; i + hop < s.size(); i += hop) { double e = 0; for (size_t k = i; k < i + hop; ++k) e += s[k] * s[k]; env.push_back (std::sqrt (e / (double) hop)); }
    double mx = 0; for (double e : env) mx = std::max (mx, e);
    const double th = mx * std::pow (10.0, -db / 20.0);
    size_t last = 0; for (size_t i = 0; i < env.size(); ++i) if (env[i] > th) last = i;
    return (double) (last + 1) * 2.0;
}

// Share of the signal's power between two frequencies (single-bin scan, 50 Hz steps).
static double bandShare (const std::vector<double>& s, double sr, double lo, double hi)
{
    double in = 0, all = 0; const size_t n = std::min (s.size(), (size_t) (sr * 0.05));
    for (double f = 100.0; f < 20000.0; f += 50.0)
    {
        double re = 0, im = 0;
        for (size_t i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) n); re += s[i] * w * std::cos (2 * pi * f * (double) i / sr); im += s[i] * w * std::sin (2 * pi * f * (double) i / sr); }
        const double p = re * re + im * im; all += p; if (f >= lo && f <= hi) in += p;
    }
    return all > 0 ? in / all : 0.0;
}

int main()
{
    const double sr = 48000.0;

    auto bd = hit (BD, outBD, 0.5);
    within ("BD pitch Hz", pitch (bd, sr, 0.02, 0.08), 82.0, 88.0);
    within ("BD decay to -20 dB ms", decayMs (bd, sr, 20), 66.0, 94.0);

    auto lt = hit (LT, outLT, 0.5);
    within ("LT pitch Hz", pitch (lt, sr, 0.04, 0.12), 127.0, 151.0);
    within ("LT decay to -20 dB ms", decayMs (lt, sr, 20), 70.0, 124.0);

    auto ht = hit (HT, outHT, 0.5);
    within ("HT pitch Hz", pitch (ht, sr, 0.04, 0.10), 174.0, 185.0);
    within ("HT onset pitch Hz (higher)", pitch (ht, sr, 0.0, 0.012), 186.0, 216.0);
    within ("HT decay to -20 dB ms", decayMs (ht, sr, 20), 36.0, 90.0);

    auto sd = hit (SD, outSD, 0.5);
    { double best = 0, bestF = 0; for (double f = 150.0; f <= 400.0; f += 1.0) { double re = 0, im = 0; for (size_t i = 0; i < (size_t) (sr * 0.04); ++i) { re += sd[i] * std::cos (2 * pi * f * (double) i / sr); im += sd[i] * std::sin (2 * pi * f * (double) i / sr); } const double p = re * re + im * im; if (p > best) { best = p; bestF = f; } }
      within ("SD body pitch Hz", bestF, 242.0, 252.0); }
    within ("SD decay to -20 dB ms", decayMs (sd, sr, 20), 20.0, 40.0);
    within ("SD share of power above 1 kHz", bandShare (sd, sr, 1000.0, 20000.0), 0.30, 0.60);

    auto ch = hit (CH, outHH, 0.5);
    within ("CH decay to -20 dB ms", decayMs (ch, sr, 20), 39.0, 67.0);
    within ("CH share of power 4 to 12 kHz", bandShare (ch, sr, 4000.0, 12000.0), 0.6, 1.0);

    auto oh = hit (OH, outHH, 1.0);
    within ("OH decay to -20 dB ms", decayMs (oh, sr, 20), 263.0, 357.0);

    auto cy = hit (CY, outCY, 2.0);
    within ("CY decay to -20 dB ms", decayMs (cy, sr, 20), 462.0, 626.0);
    within ("CY share of power 6 to 14 kHz", bandShare (cy, sr, 6000.0, 14000.0), 0.6, 1.0);

    // Mix: a separate-output plug removes the voice from the mix; accent raises the level; tone soft is darker than hard.
    {
        auto level = [sr] (bool separate, bool accent, double tone, Voice v, Output o)
        {
            Voices voices; voices.prepare (sr); Mix mix; mix.panel.tone = tone; mix.panel.separate[(size_t) o] = separate; mix.prepare (sr); mix.setAccent (accent);
            std::array<double, numOutputs> a {}, sep {}; double e = 0;
            for (int i = 0; i < 4800; ++i) { voices.tick (a); mix.tick (a, sep); }
            voices.trigger (v);
            for (int i = 0; i < 9600; ++i) { voices.tick (a); const double m = mix.tick (a, sep); e += m * m; }
            return std::sqrt (e / 9600.0);
        };
        within ("mix: BD with plug in its jack (rms)", level (true, true, 10, BD, outBD), 0.0, 1e-9);
        const double plain = level (false, false, 10, BD, outBD), acc = level (false, true, 10, BD, outBD);
        within ("mix: accent gain dB at ACC 10", 20.0 * std::log10 (acc / plain), 5.0, 7.0);
        const double soft = level (false, true, 1, CH, outHH), hard = level (false, true, 20, CH, outHH);
        within ("mix: hi-hat loss at tone soft, dB", 20.0 * std::log10 (hard / soft), 6.0, 40.0);
    }

    std::printf (failures ? "\n%d test(s) failed\n" : "\nall tests passed\n", failures);
    return failures ? 1 : 0;
}
