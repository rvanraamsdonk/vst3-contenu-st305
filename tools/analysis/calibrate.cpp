// Calibration measurements from the recordings in docs/reference/audio, and the same measurements on the engine.
// build: g++ -std=c++20 -O2 -o calibrate tools/analysis/calibrate.cpp      (run from the repo root)
//   calibrate tone       tone control: share of snare and hi-hat energy above 1 kHz / 6 kHz at soft, medium, hard (set 1)
//   calibrate hits       per-step levels of bass drum, snare and hi-hat in both long recordings: accent clusters, balance
//   calibrate choke      open hi-hat length when a closed hi-hat follows it, in the long recordings
//   calibrate model      the same figures on the engine at the reference panel settings
#include "../../dsp/StixMix.h"
#include "../../dsp/FactoryRhythms.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

using namespace stix;

struct Audio { std::vector<double> s; double sr = 44100; };

static Audio load (const std::string& path)
{
    Audio a; std::ifstream f (path, std::ios::binary);
    if (! f) { std::printf ("cannot open %s\n", path.c_str()); return a; }
    std::vector<char> d ((std::istreambuf_iterator<char> (f)), {});
    size_t p = 12; int ch = 1, bits = 16;
    auto u16 = [&d] (size_t i) { return (int) (unsigned char) d[i] | ((int) (unsigned char) d[i + 1] << 8); };
    auto u32 = [&d] (size_t i) { return (uint32_t) (unsigned char) d[i] | ((uint32_t) (unsigned char) d[i + 1] << 8) | ((uint32_t) (unsigned char) d[i + 2] << 16) | ((uint32_t) (unsigned char) d[i + 3] << 24); };
    while (p + 8 <= d.size())
    {
        const std::string id (d.data() + p, 4); const uint32_t n = u32 (p + 4);
        if (id == "fmt ") { ch = u16 (p + 10); a.sr = u32 (p + 12); bits = u16 (p + 22); }
        if (id == "data")
        {
            const size_t bs = (size_t) bits / 8, frame = bs * (size_t) ch, frames = n / frame;
            a.s.resize (frames);
            for (size_t i = 0; i < frames; ++i)
            {
                double sum = 0;
                for (int c = 0; c < ch; ++c)
                {
                    const size_t q = p + 8 + i * frame + (size_t) c * bs;
                    if (bs == 2) sum += (int16_t) u16 (q) / 32768.0;
                    else { int32_t v = (int32_t) (u32 (q) << 8) >> 8; if (bs == 3) v = ((int32_t) ((u16 (q) | ((unsigned char) d[q + 2] << 16)) << 8)) >> 8; sum += v / 8388608.0; }
                }
                a.s[i] = sum / ch;
            }
            break;
        }
        p += 8 + n + (n & 1);
    }
    return a;
}

// Power of a band, through a Hann window, over [from, from + len).
static double band (const Audio& a, size_t from, size_t len, double lo, double hi, double step = 0.0)
{
    if (step <= 0) step = std::max (5.0, (hi - lo) / 40.0);
    double e = 0;
    for (double f = lo; f <= hi; f += step)
    {
        const double c = 2 * std::cos (2 * pi * f / a.sr); double q1 = 0, q2 = 0;
        for (size_t i = 0; i < len && from + i < a.s.size(); ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) len);
            const double q0 = a.s[from + i] * w + c * q1 - q2; q2 = q1; q1 = q0;
        }
        e += std::abs (q1 * q1 + q2 * q2 - c * q1 * q2);
    }
    return e / (double) len / (double) len;
}

static size_t onset (const Audio& a)
{
    double pk = 0; for (double v : a.s) pk = std::max (pk, std::abs (v));
    for (size_t i = 0; i < a.s.size(); ++i) if (std::abs (a.s[i]) > 0.1 * pk) return i;
    return 0;
}

static double shareAbove (const Audio& a, double split)
{
    const size_t o = onset (a), len = (size_t) (a.sr * 0.06);
    const double hi = band (a, o, len, split, 16000.0, 25.0), lo = band (a, o, len, 60.0, split, 10.0);
    return hi / (hi + lo);
}

// ---- engine renders measured the same way ----
static Audio renderHit (Voice v, double tone, double sr = 44100.0)
{
    Voices voices; voices.prepare (sr);
    Mix mix; mix.panel.tone = tone; mix.panel.volume = 10; mix.outputGain = 0.3; mix.prepare (sr);   // gain of the fit: clear of the output stage
    std::array<double, numOutputs> a {}, sep {};
    for (int i = 0; i < 2000; ++i) { voices.tick (a); mix.tick (a, sep); }
    voices.trigger (v);
    Audio out; out.sr = sr; out.s.resize ((size_t) (sr * 0.3));
    for (auto& x : out.s) { voices.tick (a); x = mix.tick (a, sep); }
    return out;
}

// ---- long recordings: per-step levels ----
struct StepLevel { double t, bd, sd, hh; };

static std::vector<StepLevel> steps (const Audio& a)
{
    // the step clock is 133.33 ms in every rhythm; find each segment's first onset, then read every step from there
    const size_t hop = (size_t) (a.sr * 0.002);
    std::vector<double> env; for (size_t i = 0; i + hop < a.s.size(); i += hop) { double e = 0; for (size_t k = i; k < i + hop; ++k) e += a.s[k] * a.s[k]; env.push_back (std::sqrt (e / (double) hop)); }
    double mx = 0; for (double e : env) mx = std::max (mx, e);
    std::vector<StepLevel> out; const double stepS = 15.0 / 112.5;
    size_t i = 0;
    while (i < env.size())
    {
        while (i < env.size() && env[i] < mx / 30) ++i;            // segment start
        if (i >= env.size()) break;
        size_t quiet = 0, j = i, last = i;
        while (j < env.size() && quiet < 300) { if (env[j] > mx / 300) { quiet = 0; last = j; } else ++quiet; ++j; }
        const double t0 = (double) (i * hop) / a.sr - 0.004, t1 = (double) (last * hop) / a.sr;
        for (double t = t0; t < t1 - 0.05; t += stepS)
        {
            const size_t at = (size_t) (t * a.sr), len = (size_t) (a.sr * 0.045), pre = (size_t) (a.sr * 0.03);
            StepLevel s { t, 0, 0, 0 };
            s.bd = std::sqrt (band (a, at, len, 70, 100, 5));
            s.sd = std::sqrt (band (a, at, len, 230, 265, 5));
            const double hhNow = std::sqrt (band (a, at, len / 2, 6500, 9500, 150)), hhBefore = at > pre ? std::sqrt (band (a, at - pre, len / 2, 6500, 9500, 150)) : 0;
            s.hh = hhNow > 1.6 * hhBefore ? hhNow : 0;
            out.push_back (s);
        }
        i = j;
    }
    return out;
}

static void clusters (const char* name, std::vector<double> v)
{
    std::sort (v.begin(), v.end());
    if (v.size() < 6) { std::printf ("  %-3s too few hits\n", name); return; }
    // largest gap in dB between neighbours (upper 90 % of hits): splits plain from accented
    double bestGap = 0; size_t split = 0;
    for (size_t k = v.size() / 10 + 1; k < v.size(); ++k) { const double g = 20 * std::log10 (v[k] / v[k - 1]); if (g > bestGap) { bestGap = g; split = k; } }
    auto med = [] (std::vector<double>::iterator a, std::vector<double>::iterator b) { std::vector<double> t (a, b); std::sort (t.begin(), t.end()); return t[t.size() / 2]; };
    const double low = med (v.begin() + (long) (v.size() / 10), v.begin() + (long) split), high = split < v.size() ? med (v.begin() + (long) split, v.end()) : low;
    std::printf ("  %-3s %3zu hits  median %.4f  lower group %.4f (%zu)  upper group %.4f (%zu)  difference %.1f dB  widest gap %.1f dB\n",
                 name, v.size(), med (v.begin(), v.end()), low, split - v.size() / 10, high, v.size() - split, 20 * std::log10 (high / low), bestGap);
}

int main (int argc, char** argv)
{
    const std::string mode = argc > 1 ? argv[1] : "tone";
    const std::string set1 = "docs/reference/audio/hits-set1/", pat = "docs/reference/audio/patterns/";

    if (mode == "tone")
    {
        for (const char* t : { "soft", "medium", "hard" })
            std::printf ("recording %-6s  SD above 1 kHz %.3f   CH above 6 kHz %.3f\n", t,
                         shareAbove (load (set1 + "SD-" + t + ".wav"), 1000.0), shareAbove (load (set1 + "CH-" + t + ".wav"), 6000.0));
        for (double tone : { 1.0, 5.0, 10.0, 15.0, 20.0 })
            std::printf ("model tone %4.1f   SD above 1 kHz %.3f   CH above 6 kHz %.3f\n", tone, shareAbove (renderHit (SD, tone), 1000.0), shareAbove (renderHit (CH, tone), 6000.0));
    }
    else if (mode == "hits")
    {
        for (const char* f : { "group-a-variation-a.wav", "group-a-fill-in-4.wav" })
        {
            const auto a = load (pat + f); const auto st = steps (a);
            std::vector<double> bd, sd, hh;
            for (auto& s : st) { if (s.bd > 0.002) bd.push_back (s.bd); if (s.sd > 0.002 && s.bd < 0.5 * s.sd) sd.push_back (s.sd); if (s.hh > 0) hh.push_back (s.hh); }
            std::printf ("%s: %zu steps\n", f, st.size());
            clusters ("BD", bd); clusters ("SD", sd); clusters ("HH", hh);
        }
    }
    else if (mode == "sets")
    {
        // body level (the voice's own frequency) and share of energy above a split, per recorded hit and per engine hit
        struct V { const char* file; double lo, hi, split; Voice v; };
        const V vs[] = { { "BD", 70, 100, 1000, BD }, { "LT", 120, 160, 1000, LT }, { "HT", 170, 200, 1000, HT }, { "SD", 230, 265, 1000, SD }, { "CH", 6500, 9500, 6000, CH }, { "OH", 6500, 9500, 6000, OH } };
        for (auto& x : vs)
        {
            for (const char* t : { "soft", "medium", "hard" })
            {
                const auto a = load (set1 + x.file + "-" + t + ".wav"); if (a.s.empty()) continue;
                const size_t o = onset (a), len = (size_t) (a.sr * 0.045);
                double pk = 0; for (double v : a.s) pk = std::max (pk, std::abs (v));
                std::printf ("set1 %-2s %-6s peak %.3f  body %.4f  share above %5.0f Hz %.3f\n", x.file, t, pk, std::sqrt (band (a, o, len, x.lo, x.hi, 5)), x.split, shareAbove (a, x.split));
            }
            for (double level : { 0.5, 1.0 })
            {
                Voices voices; voices.prepare (44100); std::array<double, numOutputs> o {};
                for (int i = 0; i < 2000; ++i) voices.tick (o);
                voices.trigger (x.v, level);
                Audio a; a.sr = 44100; a.s.resize (13000);
                const Output out = x.v == CH || x.v == OH ? outHH : (Output) x.v;
                for (auto& s : a.s) { voices.tick (o); s = o[(size_t) out]; }
                const size_t on = onset (a), len = (size_t) (a.sr * 0.045);
                double pk = 0; for (double v : a.s) pk = std::max (pk, std::abs (v));
                std::printf ("model %-2s level %.1f peak %.3f  body %.4f  share above %5.0f Hz %.3f\n", x.file, level, pk, std::sqrt (band (a, on, len, x.lo, x.hi, 5)), x.split, shareAbove (a, x.split));
            }
        }
        for (const char* f : { "Snare1", "CH1", "OH1", "Cymbal1" })
        {
            const auto a = load (std::string ("docs/reference/audio/hits-set2/") + f + ".wav");
            std::printf ("set2 %-7s share above 1 kHz %.3f  above 6 kHz %.3f\n", f, shareAbove (a, 1000), shareAbove (a, 6000));
        }
    }
    else if (mode == "model")
    {
        // the engine with the panel as in the recordings: BD/LT/HT 9.5, SD 9, HH 8, CY 7.5, ACC 10, volume 9, tone 17
        Sequencer seq; loadFactoryRhythms (seq.memory); seq.rhythm = 2; seq.variation = varAB; seq.start();
        Voices voices; voices.prepare (44100); Mix mix; mix.panel.slider = { 9.5, 9.5, 9.5, 9, 8, 7.5 }; mix.panel.accent = 10; mix.panel.volume = 9; mix.panel.tone = 17; mix.outputGain = 0.3; mix.prepare (44100);
        Audio a; a.sr = 44100; std::array<double, numOutputs> o {}, sep {};
        const double stepN = 44100 * 15.0 / 112.5; size_t n = 0;
        for (int rep = 0; rep < 4; ++rep) for (int k = 0; k < 32; ++k)
        {
            const uint8_t b = seq.clock(); const bool acc = (b >> accentTrack) & 1;
            for (int v = 0; v < numVoices; ++v) if ((b >> v) & 1) voices.trigger ((Voice) v, acc ? 1.0 : mix.plainLevel());
            for (; n < (size_t) ((double) (rep * 32 + k + 1) * stepN); ++n) { voices.tick (o); a.s.push_back (mix.tick (o, sep)); }
        }
        a.s.insert (a.s.begin(), 4410, 0.0);
        const auto st = steps (a);
        std::vector<double> bd, sd, hh;
        for (auto& s : st) { if (s.bd > 0.002) bd.push_back (s.bd); if (s.sd > 0.002 && s.bd < 0.5 * s.sd) sd.push_back (s.sd); if (s.hh > 0) hh.push_back (s.hh); }
        std::printf ("model, factory rhythm 3 AB at the reference settings: %zu steps\n", st.size());
        clusters ("BD", bd); clusters ("SD", sd); clusters ("HH", hh);
        double pk = 0; for (double v : a.s) pk = std::max (pk, std::abs (v));
        std::printf ("  peak %.3f (%.1f dBFS)\n", pk, 20 * std::log10 (pk));
    }
    else if (mode == "choke")
    {
        for (const char* f : { "group-a-variation-a.wav", "group-a-fill-in-4.wav" })
        {
            const auto a = load (pat + f);
            // hi-hat energy every 2 ms; an open hat rings > 100 ms; report how its tail ends when another hat onset follows
            const size_t hop = (size_t) (a.sr * 0.002); std::vector<double> hh;
            for (size_t i = 0; i + 4 * hop < a.s.size(); i += hop) hh.push_back (std::sqrt (band (a, i, 4 * hop, 6500, 9500, 300)));
            int cut = 0, through = 0;
            for (size_t k = 60; k + 40 < hh.size(); ++k)
            {
                // a hat onset at k with sustained energy 60 ms before it (an open hat still ringing)
                if (! (hh[k] > 2.0 * hh[k - 2] && hh[k - 30] > 0.25 * hh[k])) continue;
                const double before = hh[k - 30], after = hh[k + 30];      // 60 ms before and after the new onset
                if (after < 0.35 * before) ++cut; else ++through;
                k += 20;
            }
            std::printf ("%s: hat onsets while a hat rings: tail cut %d, tail continues %d\n", f, cut, through);
        }
    }
    return 0;
}
