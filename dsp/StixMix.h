// StixMaster SM305 level sliders, accent, mix, tone and volume (docs/technical.md section 5).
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

    void prepare (double sampleRate) { sr = sampleRate; lp = 0.0; gain = target = plainGain(); }

    // Called by the sequencer at each step.
    void setAccent (bool accented) { target = accented ? 1.0 : plainGain(); }

    // in: the six voice signals. Returns the mix output; sep receives the separate outputs (before the sliders).
    double tick (const std::array<double, numOutputs>& in, std::array<double, numOutputs>& sep)
    {
        gain += (target - gain) * 0.02;            // the accent FET does not switch instantly
        double sum = 0.0;
        for (int i = 0; i < numOutputs; ++i)
        {
            const double v = in[(size_t) i] * gain;
            sep[(size_t) i] = v;
            if (! panel.separate[(size_t) i]) sum += v * panel.slider[(size_t) i] * 0.1;
        }
        const double t = (panel.tone - 1.0) / 19.0;
        const double fc = toneSoftHz * std::pow (toneHardHz / toneSoftHz, t);
        const double k = std::exp (-2.0 * pi * fc / sr);
        lp = k * lp + (1.0 - k) * sum;
        const double vol = panel.volume * 0.1;
        return lp * vol * vol * 0.5;
    }

private:
    double plainGain() const { return std::pow (10.0, -accentDepthDb * (panel.accent * 0.1) / 20.0); }
    double sr = 44100.0, lp = 0.0, gain = 1.0, target = 1.0;
};
}
