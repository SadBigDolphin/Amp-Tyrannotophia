#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"

namespace tyr
{
using Block = juce::dsp::AudioBlock<float>;
inline float mix(float a, float b, float amount) { return a + (b-a)*amount; }
inline float pole(float hz, float rate) { return -std::expm1(-6.2831853f * hz / rate); }
struct Pole
{
    float z = 0;
    float low(float x, float k) { return z += (x-z)*k; }
    float high(float x, float k) { return x-low(x,k); }
};

// Keep every FIR path aligned, including the host dry path.
struct Delay
{
    juce::AudioBuffer<float> memory;
    int pos = 0;
    void prepare(int n) { memory.setSize(2,n); reset(); }
    void reset() { memory.clear(); pos = 0; }
    void run(Block b)
    {
        const int n = memory.getNumSamples();
        if (!n) return;
        for (size_t i=0; i<b.getNumSamples(); ++i)
        {
            for (size_t c=0; c<b.getNumChannels(); ++c)
                std::swap(b.getChannelPointer(c)[i],memory.getWritePointer((int)c)[pos]);
            if (++pos == n) pos=0;
        }
    }
};

struct Gate
{
    float env = 0, gainReduction = 0;
    int remaining = 0;
    bool open = false;
    float follow(float x, const Values& v, float rate)
    {
        const float peak = std::abs(x);
        env = std::max(peak,env*(1.f-180.f/rate));
        if (env > v[threshold]*(open ? .53f : 1.f))
        {
            open = true;
            remaining = (int) (v[hold]*.001f*rate);
        }
        else if (remaining > 0) --remaining;
        else open = false;
        const float change = open ? v[attack] : v[release]*(1+3*v[mode]);
        gainReduction += ((open ? 1.f : 0.f)-gainReduction)*change;
        return mix(1.f,gainReduction,v[gate]);
    }
};

class Head
{
    using OS = juce::dsp::Oversampling<float>;
    OS os;
    int ratio;
    Delay delay;
    struct Stages
    {
        Pole floor, push, boostTone, bright, coupling, bias, blocking, roll, dc;
        Pole bassSplit, midSplit, grindSplit, current, air, outputDC;
        float low = 0, band = 0;
    } stages[2];
    struct Coefficients
    {
        float floor, push, bright, coupling, bias, blocking, roll, dc;
        float bassSplit, midSplit, grindSplit, attack, recovery, air, resonance;
    } k{};
    static float tube(float x) { return x/std::sqrt(1+x*x); }

    static float shape(float x, float bias)
    {
        // Separate headroom on each half-cycle, with unity slope at zero.
        const float slope = 1 + std::copysign(bias,x);
        return x/std::sqrt(1+x*x*slope*slope);
    }

    float tick(Stages& s, float in, const Values& v) const
    {
        const float bite = .1f*v[grind], weight = .1f*v[mass];
        const float d = v[drive]*.1f;
        const float clean = s.floor.high(in,k.floor);
        const float lean = clean - (.52f+.045f*v[tight])*s.push.low(clean,k.push*(.2f+.11f*v[tight]+.013f*v[tight]*v[tight]));
        const float pushed = s.boostTone.low(tube(lean*(1.2f+7*d)),k.roll)
                           * (.35f+.34f*v[level])/(1.2f+2*d);
        const float pedal = mix(in,pushed,v[boost]);
        // Five AC-coupled stages. A slow bias shift after hard transients
        // changes the next stage's available headroom.
        const float g = v[gain]*.1f;
        float a = shape(pedal*2.1f,.10f);
        const float bright = s.bright.high(a,k.bright);
        a = shape((a + .53f*bright)*(.42f+g*5.5f),.17f);
        const float offset = s.bias.low(std::max(0.f,a-.48f),k.bias);
        a = shape((s.coupling.high(a,k.coupling)-offset*.38f)*(1.3f+4*g),.16f+.62f*bite);
        a = tube(s.blocking.high(a,k.blocking)*(.85f+g*2.9f));
        a = shape(s.roll.low(a,k.roll)*1.48f,.095f);
        a = s.dc.high(a,k.dc);

        // Three overlapping tone bands before the power stage.
        const float lo = s.bassSplit.low(a,k.bassSplit);
        const float hi = s.midSplit.high(a,k.midSplit);
        const float edge = s.grindSplit.low(hi,k.grindSplit);
        float tone = (.39f+.105f*v[bass])*lo + (.16f+.102f*v[mid])*(a-lo-hi)
                   + (.35f+.116f*v[treble])*hi + (.7f*bite-.25f)*edge;

        // Damped state variable resonance models a closed back load.
        s.low += k.resonance*s.band;
        const float damping = 1.15f-.62f*weight;
        s.band += k.resonance*(tone-s.low-damping*s.band);
        tone += (.03f+.62f*weight)*s.band + (.083f*v[presence]-.31f)*s.air.high(tone,k.air);
        const float pushedPower = tone*v[master]*.22f;
        const float draw = std::abs(pushedPower);
        const float supply = s.current.low(draw,draw > s.current.z ? k.attack : k.recovery*(1.55f-.1f*v[sag]));
        const float rail = 1.f/(1.f+.14f*v[sag]*supply);
        const float power = rail*tube(pushedPower/rail);
        return mix(pedal,.47f*s.outputDC.high(power,k.dc),v[amp]);
    }
public:
    juce::AudioBuffer<float> result;
    explicit Head(int power) : os(2,power,OS::filterHalfBandFIREquiripple,true,true), ratio(1<<power) {}
    int prepare(float sr, int n)
    {
        os.initProcessing((size_t)n);
        result.setSize(2,n);
        const float r = sr*ratio;
        auto f = [r](float hz){ return pole(hz,r); };
        k = {f(24),f(100),f(1100),f(88),f(7),f(55),f(7800),f(18),
             f(230),f(1370),f(3500),f(21),f(1.65f),f(3400),2*std::sin(3.14159265f*97/r)};
        return juce::roundToInt(os.getLatencyInSamples());
    }
    void pad(int n) { delay.prepare(n); }
    void reset()
    {
        for (auto& s:stages) s={};
        os.reset();
        delay.reset();
    }
    void run(Block b, const Values* curves)
    {
        auto up = os.processSamplesUp(b);
        for (size_t c=0; c<b.getNumChannels(); ++c)
        {
            auto* x = up.getChannelPointer(c);
            for (size_t i=0; i<b.getNumSamples(); ++i)
                for (int j=0; j<ratio; ++j,++x)
                    *x = tick(stages[c],*x,curves[i]);
        }
        auto out = Block(result).getSubsetChannelBlock(0,b.getNumChannels()).getSubBlock(0,b.getNumSamples());
        os.processSamplesDown(out);
        delay.run(out);
    }
};
}
