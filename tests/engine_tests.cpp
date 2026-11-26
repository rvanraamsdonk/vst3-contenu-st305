// Engine tests against the figures measured from the recordings (docs/technical.md 4.1).
#include "../dsp/StixMix.h"
#include "../dsp/FactoryRhythms.h"

#include <algorithm>
#include <complex>
#include <cstdio>
#include <string>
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
    for (int i = 0; i < (int) (sr * 0.0417); ++i) voices.tick (out);     // let the oscillators run in, the same time at every rate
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

// Share of the whole hit's power between two frequencies (FFT of the full length, 20 Hz to 20 kHz).
static double fullShare (const std::vector<double>& s, double sr, double lo, double hi)
{
    size_t n = 1; while (n < s.size()) n <<= 1;
    std::vector<std::complex<double>> x (n);
    for (size_t i = 0; i < s.size(); ++i) x[i] = s[i];
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (x[i], x[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const std::complex<double> wl (std::cos (-2 * pi / (double) len), std::sin (-2 * pi / (double) len));
        for (size_t i = 0; i < n; i += len) { std::complex<double> w (1); for (size_t k = 0; k < len / 2; ++k) { auto u = x[i + k], v = x[i + k + len / 2] * w; x[i + k] = u + v; x[i + k + len / 2] = u - v; w *= wl; } }
    }
    double in = 0, all = 0;
    for (size_t k = 1; k < n / 2; ++k)
    {
        const double f = (double) k * sr / (double) n, p = std::norm (x[k]);
        if (f < 20.0 || f > 20000.0) continue;
        all += p; if (f >= lo && f < hi) in += p;
    }
    return all > 0 ? in / all : 0.0;
}

static double rms50 (const std::vector<double>& s, double sr)
{
    const size_t n = std::min (s.size(), (size_t) (sr * 0.05)); double e = 0;
    for (size_t i = 0; i < n; ++i) e += s[i] * s[i];
    return std::sqrt (e / (double) n);
}

int main()
{
    const double sr = 48000.0;

    auto bd = hit (BD, outBD, 0.5);
    within ("BD peak below the output stage knee", *std::max_element (bd.begin(), bd.end()), 0.2, 1.2);
    within ("BD pitch Hz", pitch (bd, sr, 0.02, 0.08), 82.0, 88.0);
    within ("BD decay to -20 dB ms", decayMs (bd, sr, 20), 66.0, 94.0);
    {   // Unit ageing at full: the bass drum drifts 3 % flat; at zero nothing changes.
        Voices aged; aged.settings.ageing = 1.0; aged.prepare (sr);
        std::array<double, numOutputs> out {};
        aged.trigger (BD);
        std::vector<double> s ((size_t) (0.5 * sr));
        for (auto& x : s) { aged.tick (out); x = out[outBD]; }
        within ("BD pitch Hz, unit ageing 10", pitch (s, sr, 0.02, 0.08), 81.5, 83.5);
    }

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
    // Accented snare, first 50 ms: the recordings put 0.112 and 0.137 of their energy above 1 kHz (calibrate sets); this
    // measure reads the model's 0.120 as about 0.14.
    within ("SD share above 1 kHz, accented", bandShare (sd, sr, 1000.0, 20000.0), 0.11, 0.20);
    // The whole hit: almost all of it is the body. Recordings 0.018 and 0.028 (compare_hits).
    within ("SD share above 1 kHz, whole hit", fullShare (sd, sr, 1000.0, 20000.0), 0.012, 0.040);
    {   // A plain step is much darker: the noise gate follows the trigger height steeply (recordings: 0.017 soft, 0.137 hard).
        Voices voices; voices.prepare (sr); Mix mix; mix.prepare (sr);
        std::array<double, numOutputs> out {};
        for (int i = 0; i < 2000; ++i) voices.tick (out);
        voices.trigger (SD, mix.plainLevel());
        std::vector<double> plain ((size_t) (0.5 * sr));
        for (auto& x : plain) { voices.tick (out); x = out[outSD]; }
        within ("SD brightness, plain against accented", bandShare (plain, sr, 1000.0, 20000.0) / bandShare (sd, sr, 1000.0, 20000.0), 0.0, 0.33);
    }

    auto ch = hit (CH, outHH, 0.5);
    within ("CH decay to -20 dB ms", decayMs (ch, sr, 20), 39.0, 67.0);
    within ("CH share of power 4 to 12 kHz", bandShare (ch, sr, 4000.0, 12000.0), 0.6, 1.0);

    auto oh = hit (OH, outHH, 1.0);
    within ("OH decay to -20 dB ms", decayMs (oh, sr, 20), 263.0, 357.0);

    auto cy = hit (CY, outCY, 2.0);
    within ("CY decay to -20 dB ms", decayMs (cy, sr, 20), 462.0, 626.0);
    within ("CY share of power 6 to 14 kHz", bandShare (cy, sr, 6000.0, 14000.0), 0.6, 1.0);
    // Where the metal voices put their energy (compare_hits, whole hit). Recordings: hi-hat 7 to 10 kHz 0.57 and 0.64,
    // above 10 kHz 0.15 and 0.21; cymbal 0.68 and 0.23.
    within ("CH share 7 to 10 kHz", fullShare (ch, sr, 7000.0, 10000.0), 0.52, 0.70);
    within ("CH share above 10 kHz", fullShare (ch, sr, 10000.0, 20000.0), 0.12, 0.26);
    within ("CY share 7 to 10 kHz", fullShare (cy, sr, 7000.0, 10000.0), 0.60, 0.76);
    within ("CY share above 10 kHz", fullShare (cy, sr, 10000.0, 20000.0), 0.16, 0.30);

    // Every voice the same at every sample rate: level of the first 50 ms within 1 dB of 44.1 kHz, decay within 5 % (at least one 2 ms step).
    {
        struct V { Voice v; Output o; double seconds; const char* name; };
        const V all[] = { { BD, outBD, 0.5, "BD" }, { LT, outLT, 0.5, "LT" }, { HT, outHT, 0.5, "HT" }, { SD, outSD, 0.5, "SD" },
                          { CH, outHH, 0.5, "CH" }, { OH, outHH, 1.0, "OH" }, { CY, outCY, 2.0, "CY" } };
        for (const auto& v : all)
        {
            const auto base = hit (v.v, v.o, v.seconds, 44100.0);
            const double baseLevel = rms50 (base, 44100.0), baseDecay = decayMs (base, 44100.0, 20);
            double worstDb = 0.0, worstDecay = 0.0;
            for (double rate : { 48000.0, 88200.0, 96000.0, 192000.0 })
            {
                const auto s = hit (v.v, v.o, v.seconds, rate);
                const double db = 20.0 * std::log10 (rms50 (s, rate) / baseLevel), dd = decayMs (s, rate, 20) - baseDecay;
                if (std::abs (db) > std::abs (worstDb)) worstDb = db;
                if (std::abs (dd) > std::abs (worstDecay)) worstDecay = dd;
            }
            const std::string a = std::string (v.name) + " level, worst rate against 44.1 kHz, dB";
            const std::string b = std::string (v.name) + " decay, worst rate against 44.1 kHz, ms";
            within (a.c_str(), worstDb, -1.0, 1.0);
            const double allow = std::max (2.0, 0.05 * baseDecay);   // the decay is read in 2 ms steps
            within (b.c_str(), worstDecay, -allow, allow);
        }
        // Snare noise share must hold too: it used to fall from 0.19 to 0.04 between 44.1 and 192 kHz.
        const double s44 = fullShare (hit (SD, outSD, 0.5, 44100.0), 44100.0, 1000.0, 20000.0);
        const double s192 = fullShare (hit (SD, outSD, 0.5, 192000.0), 192000.0, 1000.0, 20000.0);
        within ("SD share above 1 kHz, 192 against 44.1 kHz", s192 / s44, 0.8, 1.25);
    }
    // Balance: the hi-hat sits far below the bass drum (recordings, step levels in their own bands: about 37 dB; set 1 peaks: 18 to 25 dB).
    within ("CH peak against BD peak, dB", 20.0 * std::log10 (*std::max_element (ch.begin(), ch.end()) / *std::max_element (bd.begin(), bd.end())), -26.0, -14.0);

    // Mix: a separate-output plug removes the voice from the mix; accent raises the level; tone soft is darker than hard.
    {
        auto level = [sr] (bool separate, bool accent, double tone, Voice v, Output o)
        {
            Voices voices; voices.prepare (sr); Mix mix; mix.panel.volume = 4.0; mix.panel.tone = tone; mix.panel.separate[(size_t) o] = separate; mix.prepare (sr);   // volume low: the linear part of the output stage
            std::array<double, numOutputs> a {}, sep {}; double e = 0;
            for (int i = 0; i < 4800; ++i) { voices.tick (a); mix.tick (a, sep); }
            voices.trigger (v, accent ? 1.0 : mix.plainLevel());
            for (int i = 0; i < 9600; ++i) { voices.tick (a); const double m = mix.tick (a, sep); e += m * m; }
            return std::sqrt (e / 9600.0);
        };
        within ("mix: BD with plug in its jack (rms)", level (true, true, 10, BD, outBD), 0.0, 1e-9);
        const double plain = level (false, false, 10, BD, outBD), acc = level (false, true, 10, BD, outBD);   // through the linear part of the output stage
        within ("mix: accent gain dB at ACC 10", 20.0 * std::log10 (acc / plain), 5.0, 7.0);
        const double soft = level (false, true, 1, CH, outHH), hard = level (false, true, 20, CH, outHH);
        within ("mix: hi-hat loss at tone soft, dB", 20.0 * std::log10 (hard / soft), 6.0, 40.0);
        within ("mix: output stage stays below its ceiling (-0.45 dBFS)", Mix::saturate (50.0), 0.9, 0.95);
        within ("mix: output stage is linear below 0.6", Mix::saturate (0.5), 0.5, 0.5);

        // Output level at the default panel (sliders, ACC and VOLUME at 8): in line with other instruments, and no
        // overs with every voice accented on one step and everything at maximum.
        auto peakDb = [sr] (const PanelLevels& panel, bool allVoices)
        {
            Voices voices; voices.prepare (sr);
            Mix mix; mix.panel = panel; mix.prepare (sr);
            std::array<double, numOutputs> a {}, sep {};
            if (allVoices) for (int v = 0; v < numVoices; ++v) voices.trigger ((Voice) v, 1.0); else voices.trigger (BD, 1.0);
            double peak = 0.0;
            for (int i = 0; i < 24000; ++i) { voices.tick (a); peak = std::max (peak, std::abs (mix.tick (a, sep))); }
            return 20.0 * std::log10 (peak);
        };
        PanelLevels def; def.slider = { 8, 8, 8, 8, 8, 8 }; def.accent = 8.0; def.volume = 8.0; def.tone = 14.0;
        PanelLevels top; top.volume = 10.0; top.tone = 20.0;
        within ("level: accented BD at the default panel, peak dBFS", peakDb (def, false), -3.5, -1.0);
        within ("level: all voices accented, everything at maximum, peak dBFS", peakDb (top, true), -2.0, -0.45);
    }

    // ---- sequencer ----
    {
        auto same = [] (const char* what, bool ok) { check (ok, what, ok ? 1.0 : 0.0, 1.0, 1.0); };

        Sequencer seq; loadFactoryRhythms (seq.memory);
        // Factory rhythm 1, bar A: bass drum on steps 1, 7, 9, 15; snare on 5 and 13; closed hi-hat on the odd steps.
        seq.rhythm = 0; seq.variation = varA; seq.start();
        std::string bdRow, sdRow, chRow;
        for (int i = 0; i < 16; ++i) { const uint8_t b = seq.clock(); bdRow += (b >> BD) & 1 ? 'x' : '.'; sdRow += (b >> SD) & 1 ? 'x' : '.'; chRow += (b >> CH) & 1 ? 'x' : '.'; }
        same ("seq: rhythm 1 A bass drum", bdRow == "x.....x.x.....x.");
        same ("seq: rhythm 1 A snare", sdRow == "....x.......x...");
        same ("seq: rhythm 1 A closed hi-hat", chRow == "x.x.x.x.x.x.x.x.");

        // Fill-in on 4: bars A A A B, repeating. Bar B of rhythm 1 has the cymbal on step 5, bar A has none.
        seq.variation = varFillIn; seq.fillInBars = 4; seq.start();
        std::string bars;
        for (int bar = 0; bar < 8; ++bar) { bool cymbal = false; for (int i = 0; i < 16; ++i) cymbal |= (seq.clock() >> CY) & 1; bars += cymbal ? 'B' : 'A'; }
        same ("seq: fill-in 4 gives AAABAAAB", bars == "AAABAAAB");
        seq.fillInBars = 8; seq.start(); bars.clear();
        for (int bar = 0; bar < 16; ++bar) { bool cymbal = false; for (int i = 0; i < 16; ++i) cymbal |= (seq.clock() >> CY) & 1; bars += cymbal ? 'B' : 'A'; }
        same ("seq: fill-in 8 gives 7 x A then B", bars == "AAAAAAABAAAAAAAB");

        // AB alternates; rhythm 3 has the cymbal only in bar A.
        seq.rhythm = 2; seq.variation = varAB; seq.start(); bars.clear();
        for (int bar = 0; bar < 4; ++bar) { bool cymbal = false; for (int i = 0; i < 16; ++i) cymbal |= (seq.clock() >> CY) & 1; bars += cymbal ? 'A' : 'B'; }
        same ("seq: AB alternates", bars == "ABAB");

        // Position 7 has 12 steps: the down beat returns after 12 clocks.
        seq.rhythm = 6; seq.variation = varA; seq.start();
        for (int i = 0; i < 12; ++i) seq.clock();
        same ("seq: 12-step bar wraps after 12", seq.downBeat());
        within ("seq: step length at dial 12.5, ms", stepSeconds (tempoDialToBpm (12.5)) * 1000.0, 133.2, 133.5);

        // Write mode: an empty position, notes and rests one per press, wraps to step 1, CLEAR empties the bar.
        seq.rhythm = 4; seq.variation = varA; seq.beginWrite();
        for (int i = 0; i < 16; ++i) seq.write (BD, i % 4 == 0);
        same ("seq: write wraps to step 1 after 16", seq.writeOnDownBeat());
        for (int i = 0; i < 16; ++i) seq.write (SD, i == 4 || i == 12);
        std::string w; for (int i = 0; i < 16; ++i) w += seq.memory.get (4, 0, i, BD) ? 'x' : '.';
        same ("seq: written bass drum", w == "x...x...x...x...");
        same ("seq: second track keeps the first", seq.memory.get (4, 0, 4, BD) && seq.memory.get (4, 0, 4, SD));
        seq.clear();
        bool empty = true; for (int i = 0; i < 16; ++i) empty &= seq.memory.bits (4, 0, i) == 0;
        same ("seq: CLEAR empties the bar", empty);
        seq.variation = varAB; seq.beginWrite();
        for (int i = 0; i < 16; ++i) seq.write (CY, i == 0);
        seq.write (CY, true);
        same ("seq: AB write continues into bar B", seq.memory.get (4, 1, 0, CY) && seq.writeBarIndex() == 1);
    }

    std::printf (failures ? "\n%d test(s) failed\n" : "\nall tests passed\n", failures);
    return failures ? 1 : 0;
}
