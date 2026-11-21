// StixMaster SM305 level sliders, accent, mix, tone, volume and output stage (docs/technical.md section 5).
#pragma once

#include "StixVoices.h"

namespace stix
{
struct PanelLevels
{
    std::array<double, numOutputs> slider { 10, 10, 10, 10, 10, 10 };   // BD LT HT SD HH CY, 0 to 10
    double accent = 10.0;    // ACC slider, 0 to 10
    double volume = 8.0;     // 0 to 10
    double tone = 10.0;      // 1 (soft) to 20 (hard)
    std::array<bool, numOutputs> separate {};   // a plug in the separate-output jack: the voice leaves the mix
};

class Mix
{
public:
    PanelLevels panel;
    double accentDepthDb = 6.0;                    // level difference between a plain and an accented step with ACC at 10
    double toneSoftHz = 1500.0, toneHardHz = 16000.0;
    double outputGain = 0.3;                       // into the output stage; sets the headroom

    void prepare (double sampleRate)
    {
        sr = sampleRate; lp = 0.0;
        smoothK = 1.0 - std::exp (-1.0 / (0.02 * sr));          // controls move over about 20 ms
        level = panel.slider; volume = panel.volume; tone = panel.tone;
        updateTone();
    }

    // The trigger height of a plain (not accented) step. The ACC slider sets how far below an accented step it sits.
    double plainLevel() const { return std::pow (10.0, -accentDepthDb * (panel.accent * 0.1) / 20.0); }

    // in: the six voice signals. Returns the mix output; sep receives the separate outputs (before the sliders).
    double tick (const std::array<double, numOutputs>& in, std::array<double, numOutputs>& sep)
    {
        double sum = 0.0;
        for (int i = 0; i < numOutputs; ++i)
        {
            const size_t k = (size_t) i;
            level[k] += (panel.slider[k] - level[k]) * smoothK;
            sep[k] = in[k];
            if (! panel.separate[k]) sum += in[k] * level[k] * 0.1;
        }
        volume += (panel.volume - volume) * smoothK;
        if (std::abs (panel.tone - tone) > 1.0e-4) { tone += (panel.tone - tone) * smoothK; updateTone(); }
        lp = toneK * lp + (1.0 - toneK) * sum;
        const double vol = volume * 0.1;
        return saturate (lp * vol * vol * outputGain);
    }

    // The output op-amp runs from 6 V: it rounds off gently towards its rails instead of clipping hard.
    static double saturate (double x)
    {
        const double a = std::abs (x);
        if (a < 0.6) return x;
        const double over = (a - 0.6) / 0.4;                 // above 0.6: a smooth knee that reaches 1.0 only at infinity
        return std::copysign (0.6 + 0.4 * over / std::sqrt (1.0 + over * over), x);
    }

private:
    void updateTone()
    {
        const double t = (tone - 1.0) / 19.0;
        const double fc = toneSoftHz * std::pow (toneHardHz / toneSoftHz, t);
        toneK = std::exp (-2.0 * pi * fc / sr);
    }

    double sr = 44100.0, lp = 0.0, smoothK = 1.0, toneK = 0.0, volume = 8.0, tone = 10.0;
    std::array<double, numOutputs> level {};
};
}
