// Every voice of the engine against the recorded single hits, at four sample rates: peak, decay, band shares, and the
// snare's body and noise over time. Used to fit VoiceSettings (docs/technical.md, calibration log).
// build: g++ -std=c++20 -O2 -I. -o compare_hits tools/analysis/compare_hits.cpp      (run from the repo root)
//   compare_hits                       all voices, settings as in dsp/StixVoices.h
//   compare_hits sdNoiseLevel=0.4 ...  the same with settings changed (names as in VoiceSettings)
//   compare_hits --write <folder>      also writes <voice>-recording-then-engine.wav for listening
#include "../../dsp/StixMix.h"

#include <complex>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

using namespace stix;

static std::vector<double> load (const std::string& path, double& sr)
{
    std::vector<double> s; std::ifstream f (path, std::ios::binary);
    if (! f) { std::printf ("cannot open %s\n", path.c_str()); return s; }
    std::vector<unsigned char> d ((std::istreambuf_iterator<char> (f)), {});
    auto u16 = [&d] (size_t i) { return (int) d[i] | ((int) d[i + 1] << 8); };
    auto u32 = [&d] (size_t i) { return (uint32_t) d[i] | ((uint32_t) d[i + 1] << 8) | ((uint32_t) d[i + 2] << 16) | ((uint32_t) d[i + 3] << 24); };
    size_t p = 12; int ch = 1, bits = 16;
    while (p + 8 <= d.size())
    {
        const std::string id ((const char*) d.data() + p, 4); const uint32_t n = u32 (p + 4);
        if (id == "fmt ") { ch = u16 (p + 10); sr = u32 (p + 12); bits = u16 (p + 22); }
        if (id == "data")
        {
            const size_t bs = (size_t) bits / 8, frame = bs * (size_t) ch, frames = std::min<size_t> (n, d.size() - p - 8) / frame;
            for (size_t i = 0; i < frames; ++i)
            {
                double sum = 0;
                for (int c = 0; c < ch; ++c)
                {
                    const size_t q = p + 8 + i * frame + (size_t) c * bs;
                    const int32_t v = bs == 2 ? (int32_t) ((uint32_t) u16 (q) << 16) : (int32_t) (((uint32_t) d[q] << 8) | ((uint32_t) d[q + 1] << 16) | ((uint32_t) d[q + 2] << 24));
                    sum += v / 2147483648.0;
                }
                s.push_back (sum / ch);
            }
        }
        p += 8 + n + (n & 1);
    }
    return s;
}

static void fft (std::vector<std::complex<double>>& x)
{
    const size_t n = x.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (x[i], x[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const std::complex<double> wl (std::cos (-2 * pi / (double) len), std::sin (-2 * pi / (double) len));
        for (size_t i = 0; i < n; i += len) { std::complex<double> w (1); for (size_t k = 0; k < len / 2; ++k) { auto u = x[i + k], v = x[i + k + len / 2] * w; x[i + k] = u + v; x[i + k + len / 2] = u - v; w *= wl; } }
    }
}

static size_t onset (const std::vector<double>& s)
{
    double pk = 0; for (double v : s) pk = std::max (pk, std::abs (v));
    for (size_t i = 0; i < s.size(); ++i) if (std::abs (s[i]) > 0.05 * pk) return i;
    return 0;
}

static void writeWav (const std::string& path, const std::vector<double>& s)
{
    std::ofstream f (path, std::ios::binary);
    const uint32_t bytes = (uint32_t) s.size() * 2, riff = 36 + bytes, fmtLen = 16, rate = 44100, byteRate = rate * 2;
    const uint16_t pcm = 1, ch = 1, align = 2, bits = 16;
    f.write ("RIFF", 4); f.write ((const char*) &riff, 4); f.write ("WAVEfmt ", 8); f.write ((const char*) &fmtLen, 4);
    f.write ((const char*) &pcm, 2); f.write ((const char*) &ch, 2); f.write ((const char*) &rate, 4); f.write ((const char*) &byteRate, 4);
    f.write ((const char*) &align, 2); f.write ((const char*) &bits, 2); f.write ("data", 4); f.write ((const char*) &bytes, 4);
    for (double v : s) { const int16_t i = (int16_t) (std::clamp (v, -1.0, 1.0) * 32767.0); f.write ((const char*) &i, 2); }
    std::printf ("wrote %s\n", path.c_str());
}

struct Figures{ double peak, rms, share50, d20, centroid, band[6], sdHi[10], sdLo[10]; };

static Figures measure (const std::vector<double>& s, double sr)
{
    Figures m {};
    const size_t on = onset (s);
    for (double v : s) m.peak = std::max (m.peak, std::abs (v));
    { double e = 0; const size_t n50 = (size_t) (sr * 0.05); for (size_t i = on; i < on + n50 && i < s.size(); ++i) e += s[i] * s[i]; m.rms = std::sqrt (e / (double) n50); }
    const size_t hop = (size_t) (sr * 0.002); std::vector<double> env;
    for (size_t i = on; i + hop < s.size(); i += hop) { double e = 0; for (size_t k = i; k < i + hop; ++k) e += s[k] * s[k]; env.push_back (std::sqrt (e / (double) hop)); }
    double mx = 0; for (double e : env) mx = std::max (mx, e);
    size_t last = 0; for (size_t i = 0; i < env.size(); ++i) if (env[i] > mx * 0.1) last = i;
    m.d20 = (double) (last + 1) * 2.0;

    size_t n = 1; while (n < s.size() - on && n < 131072) n <<= 1;
    std::vector<std::complex<double>> x (n);
    for (size_t i = 0; i < n && on + i < s.size(); ++i) x[i] = s[on + i];
    fft (x);
    const double edges[7] = { 20, 200, 1000, 4000, 7000, 10000, 20000 }; double total = 0, cen = 0;
    for (size_t k = 1; k < n / 2; ++k)
    {
        const double f = (double) k * sr / (double) n, p = std::norm (x[k]);
        if (f < 20 || f > 20000) continue;
        total += p; cen += p * f;
        for (int b = 0; b < 6; ++b) if (f >= edges[b] && f < edges[b + 1]) m.band[b] += p;
    }
    m.centroid = cen / total; for (auto& v : m.band) v = 100 * v / total;
    { // the engine test's measure: Hann window over the first 50 ms, power above 1 kHz against all
        const size_t n50 = (size_t) (sr * 0.05); size_t nf = 1; while (nf < 2 * n50) nf <<= 1; std::vector<std::complex<double>> w (nf);
        for (size_t i = 0; i < n50 && on + i < s.size(); ++i) w[i] = s[on + i] * (0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) n50));
        fft (w); double hi = 0, all = 0;
        for (size_t k = 1; k < nf / 2; ++k) { const double fr = (double) k * sr / (double) nf; if (fr < 100 || fr > 20000) continue; all += std::norm (w[k]); if (fr >= 1000) hi += std::norm (w[k]); }
        m.share50 = hi / all; }

    // energy below and above 1 kHz in 10 ms Hann frames every 5 ms from 0 to 45 ms after the onset (dB re the peak)
    const int frames[10] = { 0, 5, 10, 15, 20, 25, 30, 35, 40, 45 }; const size_t N = (size_t) (sr * 0.01);
    for (int f = 0; f < 10; ++f)
    {
        std::vector<std::complex<double>> w (2048);
        for (size_t i = 0; i < N && i < 2048; ++i) { const size_t q = on + (size_t) (frames[f] * sr / 1000) + i; if (q < s.size()) w[i] = s[q] * (0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) N)); }
        fft (w); double lo = 0, hi = 0;
        for (size_t k = 1; k < 1024; ++k) { const double fr = (double) k * sr / 2048; if (fr > 20000) break; (fr < 1000 ? lo : hi) += std::norm (w[k]); }
        m.sdLo[f] = 10 * std::log10 (lo / (m.peak * m.peak) + 1e-15); m.sdHi[f] = 10 * std::log10 (hi / (m.peak * m.peak) + 1e-15);
    }
    return m;
}

static void row (const char* name, const Figures& m, double refPeak, double refRms)
{
    std::printf ("  %-20s peak %+5.1f dB  rms %+5.1f dB  -20dB %4.0f ms  centroid %5.0f Hz  %%: <200 %4.1f  -1k %4.1f  -4k %4.1f  -7k %4.1f  -10k %4.1f  >10k %4.1f   <1k/>1k dB every 5 ms:",
                 name, 20 * std::log10 (m.peak / refPeak), 20 * std::log10 (m.rms / refRms), m.d20, m.centroid, m.band[0], m.band[1], m.band[2], m.band[3], m.band[4], m.band[5]);
    for (int f = 0; f < 10; ++f) std::printf (" %4.0f/%4.0f", m.sdLo[f] - m.sdLo[0], m.sdHi[f] - m.sdLo[0]);
    std::printf ("   >1k in 50 ms %.3f", m.share50);
    std::printf ("\n");
}

static std::map<std::string, double*> fields (VoiceSettings& s)
{
    return { { "sdNoiseSeconds", &s.sdNoiseSeconds }, { "sdNoiseLevel", &s.sdNoiseLevel }, { "sdNoiseCurve", &s.sdNoiseCurve },
             { "sdNoiseHighPassHz", &s.sdNoiseHighPassHz }, { "sdNoiseLowPassHz", &s.sdNoiseLowPassHz }, { "sdLevel", &s.sdLevel }, { "sdRing", &s.sdRing }, { "sdNoiseAttackSeconds", &s.sdNoiseAttackSeconds }, { "sdSweep", &s.sdSweep },
             { "hatHz", &s.hatHz }, { "hatQ", &s.hatQ }, { "hatHighPassHz", &s.hatHighPassHz }, { "chSeconds", &s.chSeconds }, { "ohSeconds", &s.ohSeconds },
             { "cyHz", &s.cyHz }, { "cyQ", &s.cyQ }, { "cyHighPassHz", &s.cyHighPassHz }, { "cySeconds", &s.cySeconds },
             { "metalBandHz", &s.metalBandHz }, { "metalLevel", &s.metalLevel } };
}

int main (int argc, char** argv)
{
    VoiceSettings settings;
    auto f = fields (settings);
    std::string writeDir;
    for (int i = 1; i < argc; ++i)
    {
        if (std::string (argv[i]) == "--write" && i + 1 < argc) { writeDir = argv[++i]; continue; }
        const char* eq = std::strchr (argv[i], '='); const std::string key = eq ? std::string (argv[i], (size_t) (eq - argv[i])) : std::string();
        if (eq == nullptr || f.count (key) == 0) { std::printf ("unknown setting %s\n", argv[i]); return 1; }
        *f[key] = std::atof (eq + 1);
    }
    const std::string ref = "docs/reference/audio/";
    struct V { const char* name; Voice v; Output o; const char* set1; const char* set2; double seconds; };
    const V voices[] = {
        { "BD", BD, outBD, "hits-set1/BD-hard.wav", "hits-set2/kick1.wav", 0.6 }, { "LT", LT, outLT, "hits-set1/LT-medium.wav", "hits-set2/LoTom1.wav", 0.6 },
        { "HT", HT, outHT, "hits-set1/HT-hard.wav", "hits-set2/HiTom1.wav", 0.6 }, { "SD", SD, outSD, "hits-set1/SD-hard.wav", "hits-set2/Snare1.wav", 0.5 },
        { "CH", CH, outHH, "hits-set1/CH-hard.wav", "hits-set2/CH1.wav", 0.3 }, { "OH", OH, outHH, "hits-set1/OH-medium.wav", "hits-set2/OH1.wav", 0.8 },
        { "CY", CY, outCY, nullptr, "hits-set2/Cymbal1.wav", 2.0 } };
    double bdPeak = 0;
    for (const auto& v : voices)
    {
        std::printf ("%s\n", v.name);
        for (const char* file : { v.set1, v.set2 })
        {
            if (file == nullptr) continue;
            double sr = 44100; const auto s = load (ref + file, sr);
            const auto m = measure (s, sr); row (file + 5, m, m.peak, m.rms);
        }
        if (! writeDir.empty())
        {   // listening file: the second set's recording, half a second of silence, then the engine at 44.1 kHz, both at -6 dBFS peak
            double rsr = 44100; auto rec = load (ref + v.set2, rsr);
            Voices engine; engine.settings = settings; engine.prepare (44100);
            std::array<double, numOutputs> out {};
            for (int i = 0; i < 2205; ++i) engine.tick (out);
            engine.trigger (v.v);
            std::vector<double> e ((size_t) (v.seconds * 44100)); for (auto& x : e) { engine.tick (out); x = out[(size_t) v.o]; }
            auto norm = [] (std::vector<double>& s) { double pk = 0; for (double x : s) pk = std::max (pk, std::abs (x)); for (auto& x : s) x *= 0.5 / pk; };
            norm (rec); norm (e);
            std::vector<double> all (rec.begin() + (long) onset (rec), rec.end());
            all.resize (all.size() + 22050, 0.0);
            all.insert (all.end(), e.begin(), e.end());
            writeWav (writeDir + "/" + v.name + "-recording-then-engine.wav", all);
        }
        double ref44 = 0, rms44 = 0;
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            Voices engine; engine.settings = settings; engine.prepare (sr);
            std::array<double, numOutputs> out {};
            for (int i = 0; i < (int) (sr * 0.05); ++i) engine.tick (out);
            engine.trigger (v.v);
            std::vector<double> s ((size_t) (v.seconds * sr));
            for (auto& x : s) { engine.tick (out); x = out[(size_t) v.o]; }
            const auto m = measure (s, sr);
            if (ref44 == 0) { ref44 = m.peak; rms44 = m.rms; }
            if (v.v == BD && sr == 44100.0) bdPeak = m.peak;
            char name[40]; std::snprintf (name, sizeof name, "engine %.0f", sr);
            row (name, m, ref44, rms44);
            if (sr == 44100.0 && v.v != BD) std::printf ("  %-20s level against BD: %+.1f dB\n", "", 20 * std::log10 (m.peak / bdPeak));
        }
    }
    return 0;
}
