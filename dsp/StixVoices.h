// StixMaster SM305 sound generators. Plain C++, no dependencies.
// Models of the circuits in docs/technical.md section 4 and hardware/kicad: four ringing drum cells, transistor
// noise through a gate for the snare, six square-wave oscillators through tuned collector loads for hi-hat and cymbal.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace stix
{
enum Voice { BD, LT, HT, SD, CH, OH, CY, numVoices };
enum Output { outBD, outLT, outHT, outSD, outHH, outCY, numOutputs };   // the six separate-output jacks

inline constexpr double pi = 3.14159265358979323846;

// One drum cell: a lightly damped resonator kicked by the trigger pulse (DR-55 BD and SD circuits). Frequency and ring time
// follow from its network; the pitch is a little higher while the swing is large, as the transistor leaves its linear range.
struct DrumCell
{
    double freq = 100.0, ringSeconds = 0.03, sweep = 0.0, sweepSeconds = 0.008;   // ringSeconds: time constant of the decay

    void prepare (double sampleRate) { sr = sampleRate; x = y = bend = 0.0; update(); }
    // Call after changing freq, ringSeconds or sweepSeconds.
    void update()
    {
        r = std::exp (-1.0 / (ringSeconds * sr)); bendDecay = std::exp (-1.0 / (sweepSeconds * sr));
        const double w = 2.0 * pi * freq / sr; c0 = std::cos (w) * r; s0 = std::sin (w) * r;
    }
    void trigger (double level) { y += level; bend = 1.0; }

    double tick()
    {
        double c = c0, s = s0;
        if (bend > 1.0e-4 && sweep != 0.0)          // only while the pitch is still settling
        {
            const double w = 2.0 * pi * freq * (1.0 + sweep * bend) / sr;
            c = std::cos (w) * r; s = std::sin (w) * r;
        }
        const double nx = c * x + s * y, ny = c * y - s * x;
        x = nx; y = ny;
        bend *= bendDecay;
        return x;
    }

    double sr = 44100.0, x = 0.0, y = 0.0, bend = 0.0, r = 0.0, bendDecay = 0.0, c0 = 1.0, s0 = 0.0;
};

// Envelope on a capacitor: charged at once by the trigger, discharged through a resistor.
struct Envelope
{
    double seconds = 0.02;
    void prepare (double sampleRate) { sr = sampleRate; v = 0.0; update(); }
    void update() { k = std::exp (-1.0 / (seconds * sr)); }
    void trigger (double level) { v = std::max (v, level); }
    void choke() { v = 0.0; }
    double tick() { const double out = v; v *= k; return out; }
    double sr = 44100.0, v = 0.0, k = 0.0;
};

// Tuned collector load (coil and capacitor): a band-pass.
struct Tank
{
    void set (double sampleRate, double freq, double q)
    {
        const double w = 2.0 * pi * freq / sampleRate, alpha = std::sin (w) / (2.0 * q), a0 = 1.0 + alpha;
        b0 = alpha / a0; b2 = -alpha / a0; a1 = -2.0 * std::cos (w) / a0; a2 = (1.0 - alpha) / a0;
    }
    double tick (double in)
    {
        const double out = b0 * in + z1;
        z1 = -a1 * out + z2;
        z2 = b2 * in - a2 * out;
        return out;
    }
    void reset() { z1 = z2 = 0.0; }
    double b0 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
};

// Six free-running Schmitt-trigger oscillators (TC4584), summed. Band-limited steps keep the edges clean.
struct MetalSource
{
    // Fitted to the lines in the hi-hat recordings (docs/technical.md 4.1): each frequency has harmonics on two or three of them.
    std::array<double, 6> freq { 511.0, 539.0, 622.0, 637.0, 777.5, 888.0 };
    double duty = 0.5;     // Schmitt oscillators are not exactly symmetrical, so even harmonics are present too
    double spread = 1.0;   // scales all six: unit-to-unit tolerance
    std::array<double, 6> detune { 1, 1, 1, 1, 1, 1 };   // each oscillator's own drift (unit ageing)

    void prepare (double sampleRate) { sr = sampleRate; for (int i = 0; i < 6; ++i) phase[i] = 0.137 * (i + 1); }

    double tick()
    {
        double sum = 0.0;
        for (int i = 0; i < 6; ++i)
        {
            const double dt = freq[(size_t) i] * spread * detune[(size_t) i] / sr;
            double p = phase[i] + dt;
            if (p >= 1.0) p -= 1.0;
            phase[i] = p;
            double v = p < duty ? 1.0 : -1.0;
            v += blep (p, dt);
            v -= blep (p < duty ? p + 1.0 - duty : p - duty, dt);
            sum += v;
        }
        return sum / 6.0;
    }

    static double blep (double t, double dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }

    double sr = 44100.0;
    std::array<double, 6> phase {};
};

// What the trimmers and tolerances set. Defaults are the measured values (docs/technical.md 4.1).
struct VoiceSettings
{
    double bdHz = 85.0,  bdRing = 0.034, bdSweep = 0.0;
    double ltHz = 138.0, ltRing = 0.041, ltSweep = 0.10;
    double htHz = 180.0, htRing = 0.026, htSweep = 0.14;
    double sdHz = 247.0, sdRing = 0.012, sdSweep = 0.06;
    double sdNoiseSeconds = 0.017, sdNoiseLevel = 0.95, sdNoiseCurve = 2.5, sdNoiseHighPassHz = 700.0, sdNoiseLowPassHz = 3500.0;
    double hatHz = 8800.0, hatQ = 1.6, hatHighPassHz = 7600.0, chSeconds = 0.0226, ohSeconds = 0.135;
    double cyHz = 9600.0, cyQ = 1.8, cyHighPassHz = 8500.0, cySeconds = 0.236;
    double metalSpread = 1.0;
    double ageing = 0.0;      // 0 = the unit as measured; 1 = components drifted as in a worn, older unit
    double sdLevel = 0.7, metalLevel = 0.18;   // voice balance against the bass drum, from the recordings (technical.md, calibration)
    bool closedChokesOpen = false;   // not established from the sources; off = two independent stages as on the board
};

class Voices
{
public:
    VoiceSettings settings;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto* d : { &bd, &lt, &ht, &sd }) d->prepare (sr);
        for (auto* e : { &sdNoise, &ch, &oh, &cy }) e->prepare (sr);
        metal.prepare (sr);
        chTank.reset(); ohTank.reset(); cyTank.reset();
        noiseHp = noiseLp = 0.0; noiseState = 0x2545F491u;
        for (auto& z : hp) z = 0.0;
        apply();
    }

    // Call after changing settings.
    void apply()
    {
        const auto& s = settings;
        // Ageing: capacitors and resistors drift by a few percent, each its own way (fixed offsets, so it always sounds the same).
        const double a = std::clamp (s.ageing, 0.0, 1.0);
        const auto drift = [a] (double amount) { return 1.0 + a * amount; };
        bd.freq = s.bdHz * drift (-0.03); bd.ringSeconds = s.bdRing * drift (0.12); bd.sweep = s.bdSweep;
        lt.freq = s.ltHz * drift (0.025); lt.ringSeconds = s.ltRing * drift (-0.08); lt.sweep = s.ltSweep;
        ht.freq = s.htHz * drift (-0.02); ht.ringSeconds = s.htRing * drift (0.06); ht.sweep = s.htSweep;
        sd.freq = s.sdHz * drift (0.03); sd.ringSeconds = s.sdRing * drift (-0.05); sd.sweep = s.sdSweep;
        sdNoise.seconds = s.sdNoiseSeconds * drift (0.10); ch.seconds = s.chSeconds * drift (0.08); oh.seconds = s.ohSeconds * drift (-0.07); cy.seconds = s.cySeconds * drift (0.09);
        const double osc[6] = { 0.021, -0.013, 0.008, -0.024, 0.017, -0.006 };
        for (size_t i = 0; i < 6; ++i) metal.detune[i] = drift (osc[i]);
        for (auto* d : { &bd, &lt, &ht, &sd }) d->update();
        for (auto* e : { &sdNoise, &ch, &oh, &cy }) e->update();
        metal.spread = s.metalSpread;
        chTank.set (sr, s.hatHz, s.hatQ); ohTank.set (sr, s.hatHz, s.hatQ); cyTank.set (sr, s.cyHz, s.cyQ);
        noiseHpCoeff = std::exp (-2.0 * pi * s.sdNoiseHighPassHz / sr);
        noiseLpCoeff = std::exp (-2.0 * pi * s.sdNoiseLowPassHz / sr);
        hatHpCoeff = std::exp (-2.0 * pi * s.hatHighPassHz / sr);
        cyHpCoeff = std::exp (-2.0 * pi * s.cyHighPassHz / sr);
    }

    // level: the height of the trigger pulse. 1 on an accented step; lower on a plain one (the accent stage sets it).
    void trigger (Voice v, double level = 1.0)
    {
        switch (v)
        {
            case BD: bd.trigger (level); break;
            case LT: lt.trigger (level); break;
            case HT: ht.trigger (level); break;
            case SD: sd.trigger (0.8 * level); sdNoise.trigger (std::pow (level, settings.sdNoiseCurve)); break;
            case CH: ch.trigger (level); if (settings.closedChokesOpen) oh.choke(); break;
            case OH: oh.trigger (level); break;
            case CY: cy.trigger (level); break;
            default: break;
        }
    }

    // One sample for each separate output.
    void tick (std::array<double, numOutputs>& out)
    {
        const double m = metal.tick() * 6.0;
        // small coupling capacitors ahead of each tuned stage: two high-pass sections
        const double mh = highPass (highPass (m, hp[0], hatHpCoeff), hp[1], hatHpCoeff) * 4.0;
        const double mc = highPass (highPass (m, hp[2], cyHpCoeff), hp[3], cyHpCoeff) * 5.0;
        noiseLp = noiseLpCoeff * noiseLp + (1.0 - noiseLpCoeff) * noise();
        const double n = noiseLp * 2.0;
        noiseHp = noiseHpCoeff * noiseHp + (1.0 - noiseHpCoeff) * n;
        const double hissy = n - noiseHp;

        out[outBD] = bd.tick();
        out[outLT] = lt.tick();
        out[outHT] = ht.tick();
        out[outSD] = settings.sdLevel * (sd.tick() + settings.sdNoiseLevel * 0.5 * hissy * sdNoise.tick());
        out[outHH] = settings.metalLevel * (chTank.tick (mh * ch.tick()) + ohTank.tick (mh * oh.tick()));
        out[outCY] = settings.metalLevel * cyTank.tick (mc * cy.tick());
    }

private:
    static double highPass (double in, double& state, double coeff) { state = coeff * state + (1.0 - coeff) * in; return in - state; }

    double noise()
    {
        noiseState ^= noiseState << 13; noiseState ^= noiseState >> 17; noiseState ^= noiseState << 5;
        return (double) (int32_t) noiseState / 2147483648.0;
    }

    double sr = 44100.0, noiseHp = 0.0, noiseHpCoeff = 0.0, noiseLp = 0.0, noiseLpCoeff = 0.0, hatHpCoeff = 0.0, cyHpCoeff = 0.0;
    std::array<double, 4> hp {};
    uint32_t noiseState = 0x2545F491u;
    DrumCell bd, lt, ht, sd;
    Envelope sdNoise, ch, oh, cy;
    MetalSource metal;
    Tank chTank, ohTank, cyTank;
};
}
