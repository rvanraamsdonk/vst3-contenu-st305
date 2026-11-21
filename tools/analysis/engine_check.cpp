// Engine checks outside the test suite: pitch at four sample rates, mix peak at full settings, CPU load.
// build: g++ -std=c++20 -O2 -o engine_check tools/analysis/engine_check.cpp
#include "../../dsp/StixMix.h"
#include "../../dsp/FactoryRhythms.h"
#include <chrono>
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace stix;
static double pitch (const std::vector<double>& s, double sr, double a, double b)
{ std::vector<double> f; double last=-1; for (size_t i=(size_t)(a*sr)+1;i<(size_t)(b*sr)&&i<s.size();++i) if(s[i-1]<0&&s[i]>=0){double t=(double)(i-1)+(-s[i-1])/(s[i]-s[i-1]); if(last>=0) f.push_back(sr/(t-last)); last=t;} if(f.empty())return 0; std::sort(f.begin(),f.end()); return f[f.size()/2]; }
int main()
{
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        std::printf ("sr %6.0f:", sr);
        for (int v : { BD, LT, HT })
        {
            Voices voices; voices.prepare (sr); std::array<double,numOutputs> o{};
            voices.trigger ((Voice) v); std::vector<double> s ((size_t)(sr*0.2)); for (auto& x : s) { voices.tick (o); x = o[(size_t) v]; }
            std::printf ("  %s %.1f Hz", v==BD?"BD":v==LT?"LT":"HT", pitch (s, sr, 0.04, 0.12));
        }
        std::printf ("\n");
    }
    // output level: fill-in demo at reference panel settings, every voice and accent firing
    { Sequencer seq; loadFactoryRhythms (seq.memory); seq.rhythm = 2; seq.variation = varAB; seq.start();
      Voices voices; voices.prepare (48000); Mix mix; mix.panel.slider = {10,10,10,10,10,10}; mix.panel.volume = 10; mix.panel.tone = 20; mix.prepare (48000);
      std::array<double,numOutputs> a{}, sep{}; double peak=0, sepPeak=0, sq=0; const double step = 48000*stepSeconds(112.5); long n=0;
      for (int k=0;k<64;++k){ const uint8_t b=seq.clock(); const double lv=(b>>accentTrack)&1?1.0:mix.plainLevel(); for(int v=0;v<numVoices;++v) if((b>>v)&1) voices.trigger((Voice)v,lv);
        for(int i=0;i<(int)step;++i){ voices.tick(a); double m=mix.tick(a,sep); peak=std::max(peak,std::abs(m)); sq+=m*m; ++n; for(double x:sep) sepPeak=std::max(sepPeak,std::abs(x)*0.5);} }
      std::printf ("rhythm 3 AB, all sliders 10, volume 10, tone 20: mix peak %.2f (%.1f dBFS), rms %.1f dBFS, separate-out peak %.2f\n", peak, 20*std::log10(peak), 10*std::log10(sq/(double)n), sepPeak); }
    // CPU: seconds of audio rendered per second, all voices retriggered every step
    { Voices voices; voices.prepare (48000); Mix mix; mix.prepare (48000); std::array<double,numOutputs> a{}, sep{}; double sink=0;
      auto t0 = std::chrono::steady_clock::now(); const int secs = 60;
      for (int i=0;i<48000*secs;++i){ if(i%6400==0) for(int v=0;v<numVoices;++v) voices.trigger((Voice)v); voices.tick(a); sink+=mix.tick(a,sep); }
      const double el = std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
      std::printf ("CPU: %d s of audio in %.3f s = %.2f %% of one core (sink %g)\n", secs, el, 100.0*el/secs, sink); }
}
