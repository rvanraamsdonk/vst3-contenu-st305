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

// One-pole filter, bilinear with the cutoff pre-warped (topology-preserving form): the same response at every sample rate
// up to the top of the audio band, unlike a matched one-pole, whose response near half the sample rate moves with the rate.
struct OnePole
{
    void set (double sampleRate, double freq) { const double g = std::tan (pi * std::min (freq, 0.49 * sampleRate) / sampleRate); G = g / (1.0 + g); }
    double lowPass (double in) { const double v = (in - s) * G, y = v + s; s = y + v; return y; }
    double highPass (double in) { return in - lowPass (in); }
    void reset() { s = 0.0; }
    double G = 0.0, s = 0.0;
};

// Second-order Butterworth low-pass section (bilinear, pre-warped); four in a row make the band limit.
struct LowPass2
{
    void set (double sampleRate, double freq, double q)
    {
        const double w = 2.0 * pi * std::min (freq, 0.45 * sampleRate) / sampleRate, alpha = std::sin (w) / (2.0 * q), c = std::cos (w), a0 = 1.0 + alpha;
        b0 = b2 = (1.0 - c) * 0.5 / a0; b1 = (1.0 - c) / a0; a1 = -2.0 * c / a0; a2 = (1.0 - alpha) / a0;
    }
    double tick (double in) { const double out = b0 * in + z1; z1 = b1 * in - a1 * out + z2; z2 = b2 * in - a2 * out; return out; }
    void reset() { z1 = z2 = 0.0; }
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
};

// Tuned collector load (coil and capacitor): a band-pass, matched to the analog response instead of a bilinear design. A
// bilinear band-pass falls to nothing at half the sample rate, so at 44.1 kHz its upper skirt above 9 kHz would be much
// steeper than at 96 kHz, and the hi-hat would change with the rate. Here the poles are the analog poles (impulse
// invariant), the numerator keeps the zero at DC and is solved so the gain equals the analog gain at the centre (1) and
// at half the sample rate.
struct Tank
{
    void set (double sampleRate, double freq, double q)
    {
        const double w = 2.0 * pi * freq / sampleRate, zeta = 1.0 / (2.0 * q);
        a1 = zeta <= 1.0 ? -2.0 * std::exp (-zeta * w) * std::cos (std::sqrt (1.0 - zeta * zeta) * w)
                         : -2.0 * std::exp (-zeta * w) * std::cosh (std::sqrt (zeta * zeta - 1.0) * w);
        a2 = std::exp (-2.0 * zeta * w);
        // analog gain at half the sample rate
        const double r = pi / w, analogNyquist = (r / q) / std::sqrt ((1.0 - r * r) * (1.0 - r * r) + (r / q) * (r / q));
        // numerator (1 - z^-1)(c0 + c1 z^-1): c0 - c1 from the Nyquist gain, then c0 from the gain at the centre
        const double d = analogNyquist * (1.0 - a1 + a2) * 0.5;
        const double cw = std::cos (w), sw = std::sin (w);
        const double denAtCentre = (1.0 + a1 * cw + a2 * std::cos (2.0 * w)) * (1.0 + a1 * cw + a2 * std::cos (2.0 * w))
                                 + (a1 * sw + a2 * std::sin (2.0 * w)) * (a1 * sw + a2 * std::sin (2.0 * w));
        const double s2 = std::sin (w * 0.5), P = denAtCentre / (4.0 * s2 * s2), k = 1.0 + cw;
        const double c0 = (d * k + std::sqrt (std::max (0.0, d * d * k * k - 2.0 * k * (d * d - P)))) / (2.0 * k), c1 = c0 - d;
        b0 = c0; b1 = c1 - c0; b2 = -c1;
    }
    double tick (double in)
    {
        const double out = b0 * in + z1;
        z1 = b1 * in - a1 * out + z2;
        z2 = b2 * in - a2 * out;
        return out;
    }
    void reset() { z1 = z2 = 0.0; }
    double b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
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
    double sdHz = 247.0, sdRing = 0.0085, sdSweep = 0.06;
    double sdNoiseSeconds = 0.06, sdNoiseLevel = 0.13, sdNoiseCurve = 2.5, sdNoiseAttackSeconds = 0.0032, sdNoiseHighPassHz = 700.0, sdNoiseLowPassHz = 6000.0;
    double hatHz = 8600.0, hatQ = 2.0, hatHighPassHz = 7600.0, chSeconds = 0.0226, ohSeconds = 0.135;
    double cyHz = 9100.0, cyQ = 3.5, cyHighPassHz = 8500.0, cySeconds = 0.236;
    double metalBandHz = 11500.0;   // top of the metal source's band: op-amp and coil losses (C); keeps every sample rate alike
    double metalSpread = 1.0;
    double ageing = 0.0;      // 0 = the unit as measured; 1 = components drifted as in a worn, older unit
    double sdLevel = 0.7, metalLevel = 0.068;   // voice balance against the bass drum, from the recordings (technical.md, calibration)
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
        // The metal source runs at about 176 kHz or more whatever the host rate, so its square waves keep the same edges and
        // the same top end at every rate; the band limit below then takes it down to the host rate.
        metalSteps = std::max (1, (int) std::lround (176400.0 / sr));
        metal.prepare (sr * metalSteps);
        chTank.reset(); ohTank.reset(); cyTank.reset();
        noiseState = 0x2545F491u;
        noiseGate = 0.0;
        for (auto* f : { &noiseLp, &noiseHp, &hatHp1, &hatHp2, &cyHp1, &cyHp2 }) f->reset();
        for (auto& b : band) b.reset();
        // White noise has the same power per sample at every rate, so less per hertz at a higher rate: scale it to 44.1 kHz.
        noiseGain = std::sqrt (sr / 44100.0);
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
        noiseLp.set (sr, s.sdNoiseLowPassHz); noiseHp.set (sr, s.sdNoiseHighPassHz);
        // the gate capacitor charges through a resistor (DR-55: R32 120k, C19 27n = 3.2 ms), so the noise rises, then dies away
        noiseAttackK = 1.0 - std::exp (-1.0 / (std::max (1.0e-4, s.sdNoiseAttackSeconds) * sr));
        hatHp1.set (sr, s.hatHighPassHz); hatHp2.set (sr, s.hatHighPassHz);
        cyHp1.set (sr, s.cyHighPassHz); cyHp2.set (sr, s.cyHighPassHz);
        const double q[4] = { 0.5098, 0.6013, 0.9000, 2.5629 };   // eighth-order Butterworth
        for (size_t i = 0; i < 4; ++i) band[i].set (sr * metalSteps, s.metalBandHz, q[i]);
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
        // The square waves have harmonics far above the audio band; how many depends on the sample rate. The band limit
        // removes them, so the hi-hat and cymbal sound the same at every rate.
        double m = 0.0;
        for (int k = 0; k < metalSteps; ++k) { m = metal.tick() * 6.0; for (auto& b : band) m = b.tick (m); }
        // small coupling capacitors ahead of each tuned stage: two high-pass sections
        const double mh = hatHp2.highPass (hatHp1.highPass (m)) * 4.0;
        const double mc = cyHp2.highPass (cyHp1.highPass (m)) * 5.0;
        const double n = noiseLp.lowPass (noise() * noiseGain) * 2.0;
        const double hissy = noiseHp.highPass (n);

        out[outBD] = bd.tick();
        out[outLT] = lt.tick();
        out[outHT] = ht.tick();
        noiseGate += (sdNoise.tick() - noiseGate) * noiseAttackK;
        out[outSD] = settings.sdLevel * (sd.tick() + settings.sdNoiseLevel * 0.5 * hissy * noiseGate);
        out[outHH] = settings.metalLevel * (chTank.tick (mh * ch.tick()) + ohTank.tick (mh * oh.tick()));
        out[outCY] = settings.metalLevel * cyTank.tick (mc * cy.tick());
    }

private:
    double noise()
    {
        noiseState ^= noiseState << 13; noiseState ^= noiseState >> 17; noiseState ^= noiseState << 5;
        return (double) (int32_t) noiseState / 2147483648.0;
    }

    double sr = 44100.0, noiseGain = 1.0, noiseGate = 0.0, noiseAttackK = 1.0;
    int metalSteps = 1;
    OnePole noiseLp, noiseHp, hatHp1, hatHp2, cyHp1, cyHp2;
    std::array<LowPass2, 4> band;
    uint32_t noiseState = 0x2545F491u;
    DrumCell bd, lt, ht, sd;
    Envelope sdNoise, ch, oh, cy;
    MetalSource metal;
    Tank chTank, ohTank, cyTank;
};
}
